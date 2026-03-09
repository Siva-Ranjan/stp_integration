/*
 * FileName:         -sw_port.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           King Zhu,  Date: 2018-03-20
 * 
 */
#include <app_types.h>
#include <port_parse.h>
#include <log.h>

#include <bcm/types.h>
#include <bcm/error.h>
#include <bcm/vlan.h>
#include <bcm/mcast.h>
#include <soc/types.h>
#include <bcm/tx.h>
#include <bcm/link.h>
#include <bcm/port.h>
#include <bcm/switch.h>
#include <bcm/stat.h>
#include <bcm/cosq.h>

#include <appl/diag/dport.h>
#include <appl/diag/shell.h>

#include <app_global.h>
#include <switch.h>
#include <switch_err.h>
#include <err.h>
#include <snmp/net_snmp_public.h>
#include <soc/types.h>
#include <soc/drv.h>

#define MAX_TRANSLATION_ENTRIES SW_VLAN_ID_MAX
#define MAX_FIELDS 12

int Dscp_mod_en = 0;

#if defined(GPON_16_SUPPORT)
    const char *port[SYS_PORT_MAX] = {
        "PON01", "PON02", "PON03", "PON04", "PON05",
        "PON06", "PON07", "PON08", "PON09", "PON10",
        "PON11", "PON12", "PON13", "PON14", "PON15",
        "PON16", "GE1", "GE2", "GE3", "GE4", "XGE1",
        "XGE2"
    };

#elif defined(GPON_8_SUPPORT)
    const char *port[SYS_PORT_MAX] = {
        "PON01", "PON02", "PON03", "PON04", "PON05",
        "PON06", "PON07", "PON08", "GE1", "GE2",
        "GE3", "GE4", "XGE1", "XGE2"
    };
#elif defined(PON_4_SUPPORT)
    const char *port[SYS_PORT_MAX] = {
        "PON01", "PON02", "PON03", "PON04",
        "GE1", "GE2", "GE3", "GE4", "XGE1", "XGE2"
    };
#endif

vlan_translation_entry vlan_translation_db[MAX_TRANSLATION_ENTRIES] = {0};
int ACTIVE_TRANSLATION_COUNT = 0;

sw_queue_schedule_t g_queue_schedule = {0};

extern switch_mng g_switch_data;

extern int g_sw_license_expired;

//extern nt    g_prev_link_status[];
extern time_t g_last_up_ts[MAX_PORTS_ALL+1] ;
extern int g_prev_link_status[MAX_PORTS_ALL +1] ;
extern int port_flap_count[SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MAX+1];


static pon_port_stat prev[MAX_PORTS_ALL + 1];
static int prev_init = 0;
port_octet* octp  = NULL;
static pthread_mutex_t octet_mutex = PTHREAD_MUTEX_INITIALIZER;

void sw_port_param_init()
{
    int port = 0;
    int port_id = 1;
    int vlan = 0;
#if 0
    /*Modified by King Zhu@20180712, default VLAN(1) has been created by SDK*/
    rv = sw_adaptor_vlan_create(DEFAULT_PVID);
#endif
    
    ForeachAllPort(port_id){
	port = port_id - 1;
	g_switch_data.port_tab[port].attr.auto_neg = TRUE;
	g_switch_data.port_tab[port].attr.state = TRUE;		
	//PRINT_LOG(PRINT_VAL, "port=%d attr.state=%d", port, g_switch_data.port_tab[port].attr.state);
	g_switch_data.port_tab[port].attr.duplex = TRUE;
	//g_switch_data.port_tab[port].attr.flags
	g_switch_data.port_tab[port].attr.learn = 0;
	//g_switch_data.port_tab[port].attr.medium_mode
	g_switch_data.port_tab[port].attr.rx_flow_ctrl = TRUE;
	g_switch_data.port_tab[port].attr.tx_flow_ctrl = TRUE;
	g_switch_data.port_tab[port].attr.medium_mode = 0;
        if(SYS_PON_PORT_MIN<=port_id && port_id<=SYS_PON_PORT_MAX){
              g_switch_data.port_tab[port].attr.iso_enable = TRUE;
        } else {
              g_switch_data.port_tab[port].attr.iso_enable = FALSE;
        }
	g_switch_data.port_tab[port].mac_learn_limit_count = 0;
	//g_switch_data.port_tab[port].mirror
	g_switch_data.port_tab[port].port_id = port;
	g_switch_data.port_tab[port].priority = 0;

	g_switch_data.port_tab[port].storm_ctrl[SW_PORT_BCAST_STORM_CTRL].type 	= STORM_CTRL_PPS;
	g_switch_data.port_tab[port].storm_ctrl[SW_PORT_MCAST_STORM_CTRL].type 	= STORM_CTRL_PPS;
	g_switch_data.port_tab[port].storm_ctrl[SW_PORT_DLF_STORM_CTRL].type 	= STORM_CTRL_PPS;
	g_switch_data.port_tab[port].storm_ctrl[SW_PORT_BCAST_STORM_CTRL].pps 	= 0;
	g_switch_data.port_tab[port].storm_ctrl[SW_PORT_MCAST_STORM_CTRL].pps 	= 0;
	g_switch_data.port_tab[port].storm_ctrl[SW_PORT_DLF_STORM_CTRL].pps 	= 0;

	g_switch_data.port_tab[port].vlan.pvid = DEFAULT_PVID;
	g_switch_data.port_tab[port].vlan.type = PORT_TYPE_HYBRID;
	//PRINT_LOG(PRINT_VAL, "port=%d vlan.type=%d", port, g_switch_data.port_tab[port].vlan.type);
	
	sw_oltport_set_rate_limit_default(port);

	g_switch_data.port_tab[port].mirror.type = SW_MIRROR_TYPE_NONE;
	g_switch_data.port_tab[port].mirror.dst	 = 0;		
	g_switch_data.port_tab[port].mirror.src	 = 0;
    }
    
    g_switch_data.mac_tab.age_time = 300;
    
    g_switch_data.vlan.vlan_tab[VLAN_ID_MIN-1].state	= TRUE;
    g_switch_data.vlan.vlan_tab[VLAN_ID_MIN-1].vlan_id	= 1;
    
#if defined(GPON_16_SUPPORT)
     g_switch_data.vlan.vlan_tab[VLAN_ID_MIN-1].tagged_pbmp.pbmp[0] = 0x7ffffe;
     g_switch_data.vlan.vlan_tab[VLAN_ID_MIN-1].tagged_pbmp.pbmp[1] = 0x1ff;
     g_switch_data.vlan.vlan_tab[VLAN_ID_MIN-1].untagged_pbmp.pbmp[0]  = 0x7ffffe;
     g_switch_data.vlan.vlan_tab[VLAN_ID_MIN-1].untagged_pbmp.pbmp[1]  = 0x1ff;
 #elif defined(GPON_8_SUPPORT)
    g_switch_data.vlan.vlan_tab[VLAN_ID_MIN-1].tagged_pbmp.pbmp[0]	= 0x7FFE;
    g_switch_data.vlan.vlan_tab[VLAN_ID_MIN-1].tagged_pbmp.pbmp[1]	= 0x00000000;
    g_switch_data.vlan.vlan_tab[VLAN_ID_MIN-1].untagged_pbmp.pbmp[0]	= 0x7FFE;
    g_switch_data.vlan.vlan_tab[VLAN_ID_MIN-1].untagged_pbmp.pbmp[1]	= 0x00000000;
#elif defined(PON_4_SUPPORT)
     g_switch_data.vlan.vlan_tab[VLAN_ID_MIN-1].tagged_pbmp.pbmp[0] = 0x000007FE;
     g_switch_data.vlan.vlan_tab[VLAN_ID_MIN-1].tagged_pbmp.pbmp[1] = 0x00000000;
     g_switch_data.vlan.vlan_tab[VLAN_ID_MIN-1].untagged_pbmp.pbmp[0]  = 0x000007FE;
     g_switch_data.vlan.vlan_tab[VLAN_ID_MIN-1].untagged_pbmp.pbmp[1]  = 0x00000000;
#endif

    //PRINT_LOG(PRINT_VAL, "pbmp[0]=0x%x%x", g_switch_data.vlan.vlan_tab[VLAN_ID_MIN-1].tagged_pbmp.pbmp[1], g_switch_data.vlan.vlan_tab[VLAN_ID_MIN-1].tagged_pbmp.pbmp[0]);
    //g_switch_data.vlan.vlan_tab[VLAN_ID_MIN-1].vlan_type
    
    for(vlan=VLAN_ID_MIN+1;vlan < VLAN_ID_MAX;vlan++)
    {
	memset(&g_switch_data.vlan.vlan_tab[vlan-1], 0x00, sizeof(vlan_table));
    }	
}

void sw_oltport_set_rate_limit_default(u32_t port )
{
    if( port < SYS_PON_PORT_MAX )
    {
        g_switch_data.port_tab[port].rate[SW_RATE_TYPE_INGRESS].type 		= SW_RATE_TYPE_INGRESS;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_INGRESS].kbits_sec 	= 1200000;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_INGRESS].kbits_burst 	= RATE_LIMIT_BURST;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_EGRESS].type 		= SW_RATE_TYPE_EGRESS;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_EGRESS].kbits_sec 	= 2500000;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_EGRESS].kbits_burst 	= RATE_LIMIT_BURST;
    }
    else if( port >= SYS_PON_PORT_MAX && port < SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX )
    {
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_INGRESS].type 		= SW_RATE_TYPE_INGRESS;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_INGRESS].kbits_sec 	= 1000000;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_INGRESS].kbits_burst 	= RATE_LIMIT_BURST;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_EGRESS].type 		= SW_RATE_TYPE_EGRESS;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_EGRESS].kbits_sec 	= 1000000;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_EGRESS].kbits_burst 	= RATE_LIMIT_BURST;
    }
    else if( port >= SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX )
    {
        g_switch_data.port_tab[port].rate[SW_RATE_TYPE_INGRESS].type 		= SW_RATE_TYPE_INGRESS;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_INGRESS].kbits_sec 	= 10000000;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_INGRESS].kbits_burst 	= RATE_LIMIT_BURST;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_EGRESS].type 		= SW_RATE_TYPE_EGRESS;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_EGRESS].kbits_sec 	= 10000000;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_EGRESS].kbits_burst 	= RATE_LIMIT_BURST;
    }
    else
    {
	//Invalid port
        g_switch_data.port_tab[port].rate[SW_RATE_TYPE_INGRESS].type 		= SW_RATE_TYPE_NONE;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_INGRESS].kbits_sec 	= 0;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_INGRESS].kbits_burst 	= 0;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_EGRESS].type 		= SW_RATE_TYPE_NONE;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_EGRESS].kbits_sec 	= 0;
	g_switch_data.port_tab[port].rate[SW_RATE_TYPE_EGRESS].kbits_burst 	= 0;
    }
}

olt_bool sw_oltport_vlan_type_hybrid(u32_t port)
{
	int type = 0;
	type = g_switch_data.port_tab[port-1].vlan.type;
	PRINT_LOG(PRINT_VAL, "port=%d vlan Type=%d", port, type);
	if(type == PORT_TYPE_HYBRID){
		return TRUE;
	}else{
		if(type != PORT_TYPE_ACCESS && type != PORT_TYPE_TRUNK){
			g_switch_data.port_tab[port-1].vlan.type = PORT_TYPE_HYBRID;
			type = PORT_TYPE_HYBRID;
			return TRUE;
		}else{			
			return FALSE;
		}
	}
	
  return FALSE;
}



int sw_storm_ctrl_pps_set(u32_t port_id, u32_t flag, u32_t pps)
{
  if(flag == SW_STORM_RATE_BCAST){	
      g_switch_data.port_tab[port_id-1].storm_ctrl[SW_PORT_BCAST_STORM_CTRL].pps = pps;
  }
  if(flag == SW_STORM_RATE_MCAST){
      g_switch_data.port_tab[port_id-1].storm_ctrl[SW_PORT_MCAST_STORM_CTRL].pps = pps;
  }
  if(flag == SW_STORM_RATE_DLF){
      g_switch_data.port_tab[port_id-1].storm_ctrl[SW_PORT_DLF_STORM_CTRL].pps = pps;
  }
  return RT_OK;
}

int sw_storm_ctrl_pps_get(u32_t port_id, sw_port_storm_config *config)
{
  if(NULL == config)
      return RT_ERR_PARAM;
  memcpy(config, g_switch_data.port_tab[port_id-1].storm_ctrl
      , sizeof(sw_port_storm_config)*SW_PORT_STORM_CTRL_TYPE_COUNT);
  
  print_debug("port_id %d ,broadcast pps:%d", port_id, config[0].pps);
  return RT_OK;
}

int sw_get_ge_link_status(u32_t *status)
{
    u32_t port_id = 0, phy_port_id = 0;
    u32_t link = 0;
    ForeachUplinkId(port_id){
		/* Modified by Anthony@20180809 */
        //phy_port_id = if_panel_to_sw(port_id);
        phy_port_id = geif_panel_to_sw(port_id);
        
        bcm_port_link_status_get(0, phy_port_id, &link);
        if(link){
            set_bit(*status, port_id-1);	//port_id start at 1
        }else{
            clear_bit(*status, port_id-1);
        }
    }
    return RT_OK;
}

int sw_port_get_state(oltport pbmp, int i, u32_t port_id, u8_t *data)
{
	i32_t phy_port_id = 0;
	i32_t speed = 0;
	i32_t duplex = 0; 
	i32_t enable = 0;
	i32_t auto_neg = 0;
	i32_t tx_flow_ctrl = 0; 
	i32_t rx_flow_ctrl = 0;
	i32_t link=0;
	i32_t mtu = 0;
	
	sw_port_attr  att_tmp;
	sw_port_attr *attr = (sw_port_attr *)data;
	PRINT_LOG(PRINT_VAL, "pbmp.pbmp=0x%x%x", pbmp.pbmp[1], pbmp.pbmp[0]);
	if(oltport_is_member(port_id, pbmp)){
		phy_port_id = if_panel_to_sw(port_id);	
		bcm_port_speed_get(0, phy_port_id, &speed);
		bcm_port_duplex_get(0, phy_port_id, &duplex);
		bcm_port_enable_get(0, phy_port_id, &enable);
		bcm_port_autoneg_get(0, phy_port_id, &auto_neg);
		bcm_port_pause_get(0, phy_port_id, &tx_flow_ctrl, &rx_flow_ctrl);
		bcm_port_link_status_get(0, phy_port_id, &link);
		bcm_port_frame_max_get(0, phy_port_id, &mtu);
		bcm_port_medium_get(0,phy_port_id,&attr[port_id].medium_mode);
		attr[port_id].link_speed = speed;
		attr[port_id].duplex = duplex;
		attr[port_id].state = enable;
		attr[port_id].auto_neg = auto_neg;
		attr[port_id].tx_flow_ctrl = tx_flow_ctrl;
		attr[port_id].rx_flow_ctrl = rx_flow_ctrl;
		attr[port_id].link_status = link;
		attr[port_id].mtu = mtu;
	        attr[port_id].iso_enable = g_switch_data.port_tab[port_id-1].attr.iso_enable;

	}
	
}

int sw_lacp_port_adaptor_get_attr(u8_t *data, i32_t port)
{
    i32_t phy_port_id = port;
    i32_t sw_port ;
	i32_t state = 0;
	i32_t link = 0;
    sw_port_attr  att_tmp;
	sw_port_attr *attr = (sw_port_attr *)data;
	
    bcm_port_enable_get(0, phy_port_id, &state);
	bcm_port_link_status_get(0, phy_port_id, &link);
    sw_port = if_sw_to_panel(phy_port_id) ;
    attr[sw_port].link_status = link;
    attr[sw_port].state = state;

print_debug("phy_port_id %d port_status %d link_status %d sw_port %d",phy_port_id,attr[sw_port].state,attr[sw_port].link_status,sw_port);
    return RT_OK;
}

int sw_port_adaptor_get_attr(oltport pbmp, u8_t *data, u32_t port)
{
	int i = 0;
	i32_t phy_port_id = 0;
	i32_t port_id = 0;
	i32_t speed = 0;
	i32_t duplex = 0; 
	i32_t enable = 0;
	i32_t auto_neg = 0;
	i32_t tx_flow_ctrl = 0; 
	i32_t rx_flow_ctrl = 0;
	i32_t link = 0;
	i32_t mtu = 0;
	i32_t medium_mode = 0;
	int *flap_count_shm;
	int shmid;
	sw_port_attr  att_tmp;
	sw_port_attr *attr = (sw_port_attr *)data;
	shmid = shmget((key_t)KEY_GPON_ONU_PON_PORT_FLAP_COUNT, sizeof(int) * SYS_PON_PORT_MAX,0666);
        if (shmid < 0) {
	    print_debug("Shared memory get failed %s[%d]\n",__func__,__LINE__);
            perror("shmget");
	    return RT_ERR;
        }
        flap_count_shm = (int *)shmat(shmid, NULL, 0);
        if (flap_count_shm == (void *)-1) {
		print_debug("Shared memory attach failed %s[%d]\n",__func__,__LINE__);
		shmctl(shmid, IPC_RMID, NULL);
                perror("shmat");
		return RT_ERR;
        }
  ForeachAllPort(port_id){
		if(oltport_is_member(port_id, pbmp)){
			//PRINT_LOG(PRINT_VAL, "pbmp[0x%x%x] port_id[%d]", pbmp.pbmp[1], pbmp.pbmp[0], port_id);
			phy_port_id = if_panel_to_sw(port_id);			
			bcm_port_speed_get(0, phy_port_id, &speed);
			bcm_port_duplex_get(0, phy_port_id, &duplex);
			bcm_port_enable_get(0, phy_port_id, &enable);
			bcm_port_autoneg_get(0, phy_port_id, &auto_neg);
			bcm_port_pause_get(0, phy_port_id, &tx_flow_ctrl, &rx_flow_ctrl);
			bcm_port_link_status_get(0, phy_port_id, &link);
			bcm_port_frame_max_get(0, phy_port_id, &mtu);
			bcm_port_medium_get(0,phy_port_id,&medium_mode);
			attr[port_id].link_speed = speed;
			attr[port_id].duplex = duplex;
			attr[port_id].state = enable;
			attr[port_id].auto_neg = auto_neg;
			attr[port_id].tx_flow_ctrl = tx_flow_ctrl;
			attr[port_id].rx_flow_ctrl = rx_flow_ctrl;
			attr[port_id].link_status = link;
			attr[port_id].mtu = mtu;
			attr[port_id].medium_mode = medium_mode;
			attr[port_id].iso_enable = g_switch_data.port_tab[port_id-1].attr.iso_enable;
			attr[port_id].port_type = g_switch_data.port_tab[port_id-1].attr.port_type;
			attr[port_id].last_up_ts = g_last_up_ts[port_id];
			if(port_id <= SYS_PON_PORT_MAX){
				attr[port_id].flap_count = flap_count_shm[port_id];
			}else if(port_id <= SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX){
                               attr[port_id].flap_count = port_flap_count[port_id - SYS_PON_PORT_MAX];
                        }else if(port_id <= SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX + SYS_SW_XGE_PORT_MAX){
                               attr[port_id].flap_count = port_flap_count[SYS_SW_GE_PORT_MAX + port_id -(SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX)];
                        }

            memcpy(attr[port_id].description,g_switch_data.port_tab[port_id - 1].attr.description, sizeof(attr[port_id].description));
			//PRINT_LOG(PRINT_VAL, "rx_flow_ctrl[%d] tx_flow_ctrl[%d]", rx_flow_ctrl, tx_flow_ctrl);
	  }
  }
    if (flap_count_shm && flap_count_shm != (void *)-1) {
        shmdt(flap_count_shm);
    }

    return RT_OK;
}


int sw_port_set_state(oltport pbmp, u32_t port_id, u8_t *data)
{
		u32_t phy_port_id = 0;
		sw_port_attr *attr = (sw_port_attr *)data;
		int rv = 0;
		if(oltport_is_member(port_id, pbmp)){
			phy_port_id = if_panel_to_sw(port_id); 
			if(attr->flags & PORT_ATTR_STATE){
				rv = bcm_port_enable_set(0, phy_port_id, attr->state);
				if(rv){
					print_err("port enable set failed. %d[state=%d]", port_id, attr->state);
					return RT_ERR;
				}
			}
			if(attr->flags & PORT_ATTR_AN){
				rv = bcm_port_autoneg_set(0, phy_port_id, attr->auto_neg);
				if(rv){
					print_err("port auto neg set failed. %d[state=%d]", port_id, attr->auto_neg);
					return RT_ERR;
				}
			}
			if(attr->flags & PORT_ATTR_DUPLEX){
				rv = bcm_port_duplex_set(0, phy_port_id, attr->duplex);
				if(rv){
					print_err("port duplex set failed. %d[state=%d]", port_id, attr->duplex);
					return RT_ERR;
				}
			}
			if(attr->flags & PORT_ATTR_TX_FC){
				rv = bcm_port_pause_set(0, phy_port_id, attr->tx_flow_ctrl, attr->rx_flow_ctrl);
				if(rv){
					print_err("port flow ctrl set failed. %d[tx=%d,rx=%d]", port_id
								, attr->tx_flow_ctrl, attr->rx_flow_ctrl);
					return RT_ERR;
				}
			}
			if(attr->flags & PORT_ATTR_LEARN){
#if 0
				rv = bcm_port_learn_set(0, phy_port_id, attr->link_speed);
				if(rv){
					print_err("port link speed set failed. %d[%d]", port_id, attr->mtu);
					return RT_ERR;
				}
#endif /* 0 */
			}
			if(attr->flags & PORT_ATTR_LK_SPEED){
				rv = bcm_port_speed_set(0, phy_port_id, attr->link_speed);
				if(rv){
					print_err("port link speed set failed. %d[%d]", port_id, attr->link_speed);
					return RT_ERR;
				}
			}
			if(attr->flags & PORT_ATTR_MTU){
				rv = bcm_port_frame_max_set(0, phy_port_id, attr->mtu);
				if(rv){
					print_err("port mtu set failed. %d[%d]", port_id, attr->mtu);
					return RT_ERR;
				}
			}
			
		}
		if(check_ponport(port_id, pbmp)){

		}

		if(check_geport(port_id, pbmp)){

		}
    #ifdef XGE_SUPPORT
		if(check_xgeport(port_id, pbmp)){

		}
    #endif


}

int sw_port_isolation_enable(int logic_port_id, char enable)
{
    int rv = 0;
    int phy_port_id;
    bcm_pbmp_t pbmp, pbmp_temp;
    int port, bcm_port;

    phy_port_id = if_panel_to_sw(logic_port_id);

    BCM_PBMP_CLEAR(pbmp);

    rv = bcm_port_egress_get(TS_UNIT, phy_port_id, TS_MODID, &pbmp);
    if(rv < 0)
    {
        print_err("==>[Error] Not able to get egress for port id = %d, rv = %d!", logic_port_id, rv);
        return rv;
    }

    if(logic_port_id <= 0)  //cpu
    {
        return -1;
    }
    else if(logic_port_id <= SYS_PON_PORT_MAX)  //pon
    {
        for(port = 1; port <= SYS_PON_PORT_MAX; port++){
            if(port == logic_port_id){
	        /** Added this change to allow packets in between same pon when port isolation is disabled. 
		 * Please don't move this code from here, otherwise it will impact P2P feature*/
		if(TRUE == enable){
                    rv = bcm_port_flood_block_set(TS_UNIT, phy_port_id, phy_port_id, -1U);   //block all, include:bcast/unknown unicast/unknown mc.
                }else{
                    rv = bcm_port_flood_block_set(TS_UNIT, phy_port_id, phy_port_id, 0);   //unblock all, include:bcast/unknown unicast/unknown mc.
                }
                if(rv != 0){
                    print_err("==>[Error] flood_block_set fail, logic_port_id = %d, rv = %d!\r\n", logic_port_id, rv);
                }
                continue;
            }
            bcm_port = if_panel_to_sw(port);
            if(0 == bcm_port)
                continue;
            if(TRUE == enable)
                BCM_PBMP_PORT_REMOVE(pbmp, bcm_port);   //remove other pon port.
            else
                BCM_PBMP_PORT_ADD(pbmp, bcm_port);
                
            /**/
            BCM_PBMP_CLEAR(pbmp_temp);
            rv = bcm_port_egress_get(TS_UNIT, bcm_port, TS_MODID, &pbmp_temp);
            if(rv < 0)
            {
        	print_err("==>[Error] Not able to get egress for port id = %d, rv = %d!", port, rv);
                return rv;
            }
            if(TRUE == enable)
                BCM_PBMP_PORT_REMOVE(pbmp_temp, phy_port_id);
            else
                BCM_PBMP_PORT_ADD(pbmp_temp, phy_port_id);
            rv = bcm_port_egress_set(TS_UNIT, bcm_port, TS_MODID, pbmp_temp);
            if(rv < 0)
            {
        	print_err("==>[Error] Not able to set egress for port id = %d, rv = %d!", port, rv);
                return rv;
            }
            /**/
        }
    }
    else if(logic_port_id <= SYS_PORT_MAX)  //uplink
    {
        for(port = 1+SYS_PON_PORT_MAX; port <= SYS_PORT_MAX; port++){
            if(port == logic_port_id)
                continue;
            bcm_port = if_panel_to_sw(port);
            if(0 == bcm_port)
                continue;
            if(TRUE == enable)
                BCM_PBMP_PORT_REMOVE(pbmp, bcm_port);   //remove other uplink port.
            else
                BCM_PBMP_PORT_ADD(pbmp, bcm_port);
                
            /**/
            BCM_PBMP_CLEAR(pbmp_temp);
            rv = bcm_port_egress_get(TS_UNIT, bcm_port, TS_MODID, &pbmp_temp);
            if(rv < 0)
            {
        	print_err("==>[Error] Not able to get egress for uplink port id = %d, rv = %d!", port, rv);
                return rv;
            }
            if(TRUE == enable)
                BCM_PBMP_PORT_REMOVE(pbmp_temp, phy_port_id);
            else
                BCM_PBMP_PORT_ADD(pbmp_temp, phy_port_id);
            rv = bcm_port_egress_set(TS_UNIT, bcm_port, TS_MODID, pbmp_temp);
            if(rv < 0)
            {
        	print_err("==>[Error] Not able to set egress for uplink port id = %d, rv = %d!", port, rv);
                return rv;
            }
            /**/
        }
    }
    else
    {
        return -2;
    }

    rv = bcm_port_egress_set(TS_UNIT, phy_port_id, TS_MODID, pbmp);
    if(rv < 0)
    {
        print_err("==>[Error] Not able to set egress for port id = %d, rv = %d!", logic_port_id, rv);
        return rv;
    }

    return 0;
}


int sw_port_adaptor_set_attr(oltport pbmp, u8_t *data, u32_t port_id)
{
	u32_t phy_port_id = 0;
	int i = 0;
	int rv = 0;
	sw_port_attr *attr = (sw_port_attr *)data;
	if(oltport_is_member(port_id, pbmp)){
	    phy_port_id = if_panel_to_sw(port_id);
        //portdescription
        if (attr->flags & PORT_ATTR_DESC) {
            memcpy(g_switch_data.port_tab[port_id - 1].attr.description, attr->description, sizeof(attr[port_id].description));
        }
        //isolation
        if(attr->flags & PORT_ATTR_ISO)
	    {
		if(g_switch_data.port_tab[port_id-1].attr.iso_enable != attr->iso_enable)
		{   
	            rv = sw_port_isolation_enable(port_id, attr->iso_enable);
                    if(rv != 0)
                    {
                        print_err("==>[Error] isolation_enable fail, rv = %d!", rv);
                        return rv;
                    }
                    g_switch_data.port_tab[port_id-1].attr.iso_enable = attr->iso_enable;
		}
	    }
	    //state
	    if(attr->flags & PORT_ATTR_STATE){
		    //print_debug("set port[%d] state=%d",port_id,attr->state);
		    if(g_sw_license_expired == 1){
			    //print_debug("g_sw_license_expired=%d,set port[%d] state to disable",g_sw_license_expired,port_id);
			    rv = bcm_port_enable_set(0, phy_port_id, 0);
		    }else{
			    rv = bcm_port_enable_set(0, phy_port_id, attr->state);
		    }
		    if(rv){
			    print_err("port enable set failed. %d[state=%d]", port_id, attr->state);
			    return RT_ERR;
		    }
		    g_switch_data.port_tab[port_id-1].attr.state = attr->state;
	    }
			
	    if(attr->flags & PORT_ATTR_AN){
	        rv = bcm_port_autoneg_set(0, phy_port_id, attr->auto_neg);
	        if(rv){
	            print_err("port auto neg set failed. %d[state=%d]", port_id, attr->auto_neg);
	            return RT_ERR;
	        }
	    }
			
	    if(attr->flags & PORT_ATTR_DUPLEX){
	        rv = bcm_port_duplex_set(0, phy_port_id, attr->duplex);
	        if(rv){
	            print_err("port duplex set failed. %d[state=%d]", port_id, attr->duplex);
	            return RT_ERR;
	        }
	    }
			
	    if(attr->flags & PORT_ATTR_TX_FC){				
				rv = bcm_port_pause_set(0, phy_port_id, attr->tx_flow_ctrl, attr->rx_flow_ctrl);
				if(rv){
				  print_err("port flow ctrl set failed. %d[tx=%d,rx=%d]"
											, port_id
				              , attr->tx_flow_ctrl, attr->rx_flow_ctrl);
				  return RT_ERR;
				}
                g_switch_data.port_tab[port_id-1].attr.tx_flow_ctrl = attr->tx_flow_ctrl;
                g_switch_data.port_tab[port_id-1].attr.rx_flow_ctrl = attr->rx_flow_ctrl;
	    }
	    if(attr->flags & PORT_ATTR_LEARN){
#if 0
	        rv = bcm_port_learn_set(0, phy_port_id, attr->link_speed);
	        if(rv){
	            print_err("port link speed set failed. %d[%d]", port_id, attr->mtu);
	            return RT_ERR;
	        }
#endif /* 0 */
	    }
	    if(attr->flags & PORT_ATTR_LK_SPEED){
	        rv = bcm_port_speed_set(0, phy_port_id, attr->link_speed);
	        if(rv){
	            print_err("port link speed set failed. %d[%d]", port_id, attr->link_speed);
	            return RT_ERR;
	        }
	    }
	    if(attr->flags & PORT_ATTR_MTU){
	        rv = bcm_port_frame_max_set(0, phy_port_id, attr->mtu);
	        if(rv){
	            print_err("port mtu set failed. %d[%d]", port_id, attr->mtu);
	            return RT_ERR;
	        }
	    }
	    
	}
	
	if(check_ponport(port_id, pbmp)){

	}

	if(check_geport(port_id, pbmp)){

	}
#ifdef XGE_SUPPORT
	if(check_xgeport(port_id, pbmp)){

	}
#endif
	return RT_OK;
}

int
sw_port_storm_contorl_set (oltport pbmp, u8_t * data)
{
    sw_port_storm_config *storm = (sw_port_storm_config *) data;
    u32_t port_id = 0, phy_port_id = 0;
    int rv = 0;

    ForeachAllPort (port_id)
    {
      if (oltport_is_member (port_id, pbmp))
         {
           phy_port_id = if_panel_to_sw (port_id);
	   if (storm->type == STORM_CTRL_PPS)
	      {
               if(storm->flags >= SW_STORM_RATE_ALLCAST_RESET){
                       if(storm->flags == SW_STORM_RATE_ALLCAST_RESET || storm->flags  == SW_STORM_RATE_DLF_RESET){
                               rv = bcm_rate_dlfbc_set (0, storm->pps, 0, phy_port_id);
                               if (!rv){
                                         sw_storm_ctrl_pps_set (port_id, SW_STORM_RATE_DLF, storm->pps);
                                       }
                               if(rv){
                                         print_err("set storm ctrl failed for unicast. %s", bcm_errmsg(rv));
                                         return SW_ERR_STORM_CTRL_SET_FAILED;
                               }
                        }
                        if(storm->flags == SW_STORM_RATE_ALLCAST_RESET || storm->flags  == SW_STORM_RATE_MCAST_RESET){
                               rv = bcm_rate_mcast_set (0, storm->pps, 0, phy_port_id);
                               if (!rv){
                                       sw_storm_ctrl_pps_set (port_id, SW_STORM_RATE_MCAST, storm->pps);
                               }
                               if(rv){
                                       print_err("set storm ctrl failed for multicast. %s", bcm_errmsg(rv));
                                       return SW_ERR_STORM_CTRL_SET_FAILED;
                               }
                       }
                       if(storm->flags == SW_STORM_RATE_ALLCAST_RESET || storm->flags  == SW_STORM_RATE_BCAST_RESET){
                               rv = bcm_rate_bcast_set (0, storm->pps, 0, phy_port_id);
                               if (!rv){
                                       sw_storm_ctrl_pps_set (port_id, SW_STORM_RATE_BCAST, storm->pps);
                               }
                               if(rv){
                                       print_err("set storm ctrl failed for broadcast. %s", bcm_errmsg(rv));
                                       return SW_ERR_STORM_CTRL_SET_FAILED;
                               }
                       }
                       return RT_OK;
                    }
	        if (storm->flags & SW_STORM_RATE_BCAST)
	           { 
		      rv = bcm_rate_bcast_set (0, storm->pps, SW_STORM_RATE_BCAST,
						phy_port_id);
		      if (!rv)
		         {
			   sw_storm_ctrl_pps_set (port_id, SW_STORM_RATE_BCAST,
								storm->pps);
			 }
      		   }
	        if (storm->flags & SW_STORM_RATE_MCAST)
		   {
		     rv = bcm_rate_mcast_set (0, storm->pps, SW_STORM_RATE_MCAST,
		  		              phy_port_id);
	             if (!rv)
		  	{
		          sw_storm_ctrl_pps_set (port_id, SW_STORM_RATE_MCAST,
						storm->pps);
			}
	           }
	        if (storm->flags & SW_STORM_RATE_DLF)
                   {
                     rv = bcm_rate_dlfbc_set (0, storm->pps, SW_STORM_RATE_DLF,
						phy_port_id);
	             if (!rv)
			{
		          sw_storm_ctrl_pps_set (port_id, SW_STORM_RATE_DLF,
						storm->pps);
			}
                        if(rv){
                            print_err("set storm ctrl failed. %s", bcm_errmsg(rv));
                            return SW_ERR_STORM_CTRL_SET_FAILED;
                        }
	           }
		else
		   {
		      //bcm_rate_bandwidth_set();
	           }
               }
	     return RT_OK;
            }
	}
}

int sw_port_storm_contorl_get(oltport pbmp, u8_t *data)
{
    sw_port_storm_config *storm = (sw_port_storm_config *)data;
    u32_t port_id = 0, phy_port_id = 0;
    int rv = 0;
    
    ForeachAllPort(port_id){
        if(oltport_is_member(port_id, pbmp)){
            if(storm->type == STORM_CTRL_PPS){
                sw_storm_ctrl_pps_get(port_id, storm);
                break;
            }else{
                //bcm_rate_bandwidth_set();
                
            }
       }
    }
    return RT_OK;
}


int sw_port_storm_contorl_get_all(u8_t *data)
{
    sw_port_storm_config *storm = (sw_port_storm_config *)data;
    u32_t port_id = 0;
    int shmid;
    sw_port_storm_config *stormctrl_rates;
    shmid = shmget((key_t)KEY_SNMP_STORM_CTRL,SYS_PORT_MAX * SW_PORT_STORM_CTRL_TYPE_COUNT * sizeof(sw_port_storm_config), IPC_CREAT | 0666);
    if (shmid == -1) {
        print_err("[%s]%d: Failed to get shared memory for storm control.\n", __func__, __LINE__);
        return -1; 
    }
    stormctrl_rates = (sw_port_storm_config *)shmat(shmid, NULL, 0);
    if (stormctrl_rates == NULL) {
        print_err("[%s]%d: Failed to attach shared memory for storm control.\n", __func__, __LINE__);
        return -1; 
    }
    for (port_id = 1; port_id <= SYS_PORT_MAX; port_id++) { 
                if(stormctrl_rates->type == STORM_CTRL_PPS){
                sw_storm_ctrl_pps_get(port_id, &stormctrl_rates[port_id * SW_PORT_STORM_CTRL_TYPE_COUNT]);
            } else {
            }
            
    }
    shmdt(stormctrl_rates);
    return RT_OK;
}

int sw_port_pvid_set(oltport pbmp, u16_t vlan_id)
{
	u32_t port_id = 0, phy_port_id = 0;
	int rv = 0;
	PRINT_LOG(PRINT_VAL, "vlan_id=%d state=%d", vlan_id, g_switch_data.vlan.vlan_tab[vlan_id - 1].state);
	if(g_switch_data.vlan.vlan_tab[vlan_id - 1].state != TRUE)
		return ERR_VLAN_NOT_EXISTS;
	
    ForeachAllPort(port_id){        
        if(oltport_is_member(port_id, pbmp)){
            phy_port_id = if_panel_to_sw(port_id);
			
            rv = bcm_port_untagged_vlan_set(0, phy_port_id, vlan_id);  
            if(!rv)
                g_switch_data.port_tab[port_id-1].vlan.pvid = vlan_id;			
            else{
                print_err("set pvid error, vlan[%d], msg: %s", vlan_id, bcm_errmsg(rv));
            }
        }
    }
	
    return RT_OK;
}

int sw_port_pvid_get(oltport pbmp, bcm_port_t port, u16_t *vlan_id)
{
	int rv = 0;
	u32_t phy_port_id = 0;    
	bcm_vlan_t vlan = 0;
	
	#if 1
	
	if(oltport_is_member(port, pbmp)){
		phy_port_id = if_panel_to_sw(port); 		
		rv = bcm_port_untagged_vlan_get(0, phy_port_id, &vlan);		
		if(!rv)
			g_switch_data.port_tab[port-1].vlan.pvid = vlan;
		else
	    print_err("get pvid error, vlan[%d], msg: %s", vlan, bcm_errmsg(rv));
	            		
		*vlan_id = g_switch_data.port_tab[port-1].vlan.pvid;
		
		return RT_OK;
	}
	

	#else
    ForeachAllPort(port_id){      
		printf("%s %d *vlan_id[%d]\r\n", __func__, __LINE__, *vlan_id);
        if(oltport_is_member(port_id, pbmp)){	
			printf("%s %d *vlan_id[%d]\r\n", __func__, __LINE__, *vlan_id);
			phy_port_id = if_panel_to_sw(port_id); 
			printf("%s %d phy_port_id[%d]\r\n", __func__, __LINE__, phy_port_id);
			
			rv = bcm_port_untagged_vlan_get(0, phy_port_id, vlan);				
			printf("%s %d rv[%d]\r\n", __func__, __LINE__, rv);
            if(!rv)
				g_switch_data.port_tab[port_id-1].pvid = vlan;
			else{
                print_err("set pvid error, vlan[%d], msg: %s", vlan, bcm_errmsg(rv));
            }
                		
            *vlan_id = g_switch_data.port_tab[port_id-1].pvid;
			printf("%s %d *vlan_id[%d]\r\n", __func__, __LINE__, *vlan_id);
            return RT_OK;
        }
    }
	#endif 
	
    return RT_OK;
}

int sw_port_vlan_cfg_get(oltport pbmp, sw_port_vlan_tab *vlan)
{
	u32_t port_id = 0;
	u32_t phy_port_id = 0;
	int rv = 0;
	PRINT_LOG(PRINT_VAL, "pbmp[0x%x%x]\r\n", pbmp.pbmp[0],pbmp.pbmp[1]);
	ForeachAllPort(port_id){ 		
	  if(oltport_is_member(port_id, pbmp)){
	    vlan->type = g_switch_data.port_tab[port_id-1].vlan.type;
	    vlan->pvid = g_switch_data.port_tab[port_id-1].vlan.pvid;
	    vlan->tagged = g_switch_data.port_tab[port_id-1].vlan.tagged;
	    vlan->untagged = g_switch_data.port_tab[port_id-1].vlan.untagged;
	  }
	}	

  return RT_OK;
}

int sw_port_vlan_type_set(oltport pbmp, PORT_TYPE_t type)
{
    u32_t port_id = 0, phy_port_id = 0;
    int rv = 0;
    u32_t old_pvid = 1;
    
    sw_port_config_msg msg;
    sw_port_vlan_tab vlan_tab;

    memset(&vlan_tab, 0, sizeof(vlan_tab));
    memset(&msg, 0, sizeof(msg));

    ForeachAllPort(port_id){
        
			if(oltport_is_member(port_id, pbmp)){
				phy_port_id = if_panel_to_sw(port_id);
				switch(type){
					case PORT_TYPE_ACCESS:
						old_pvid = g_switch_data.port_tab[port_id-1].vlan.pvid;
						rv = bcm_port_untagged_vlan_set(0, phy_port_id, old_pvid); 
						//delete all vlan on this port
						sw_port_remove_all_vlan(port_id);
						//sw_port_remove_tagged_vlan(port_id);
						vlan_bit_set(old_pvid, vlan_tab.untagged);

						msg.pbmp = pbmp;
						memcpy(msg.msg, &vlan_tab, sizeof(sw_port_vlan_tab));
						g_switch_data.port_tab[port_id-1].vlan.type = PORT_TYPE_ACCESS;
						rv = sw_port_vlan_untag_set(&msg);
						if (rv != 0) {
							PRINT_LOG(PRINT_ERR,
									"Failed to untag port %d in VLAN %d",
									port_id, old_pvid);
							return rv;
						}
						break;
					case PORT_TYPE_TRUNK:
						//pvid change to 1
						//rv = bcm_port_untagged_vlan_set(0, phy_port_id, PVID_DEFAULT); 
						//delete all vlan on this port
						//sw_port_remove_all_vlan(port_id);
						sw_port_remove_untagged_vlan(port_id);
                        old_pvid = g_switch_data.port_tab[port_id-1].vlan.pvid;
                        bcm_port_untagged_vlan_set(0, phy_port_id, old_pvid);
                        vlan_bit_set(old_pvid, vlan_tab.untagged);
						msg.pbmp = pbmp;
						memcpy(msg.msg, &vlan_tab, sizeof(sw_port_vlan_tab));
						g_switch_data.port_tab[port_id-1].vlan.type = PORT_TYPE_TRUNK;
						rv = sw_port_vlan_untag_set(&msg);
						if (rv != 0) {
							PRINT_LOG(PRINT_ERR,
									"Failed to untag port %d in VLAN %d",
									port_id, old_pvid);
							return rv;
						}
                        break;
					case PORT_TYPE_HYBRID:
						old_pvid = g_switch_data.port_tab[port_id-1].vlan.pvid;
						vlan_bit_set(old_pvid, vlan_tab.untagged);
                                                msg.pbmp = pbmp;
                                                memcpy(msg.msg, &vlan_tab, sizeof(sw_port_vlan_tab));
                                                g_switch_data.port_tab[port_id-1].vlan.type = PORT_TYPE_HYBRID;
                                                rv = sw_port_vlan_untag_set(&msg);
                                                if (rv != 0) {
                                                        PRINT_LOG(PRINT_ERR,
                                                                        "Failed to untag port %d in VLAN %d",
                                                                        port_id, old_pvid);
                                                        return rv;
                                                }
						break;
					default:
						break;
				}
				
				PRINT_LOG(PRINT_VAL, "port_id=%d vlan.type=%d", port_id, g_switch_data.port_tab[port_id-1].vlan.type);
				g_switch_data.port_tab[port_id-1].vlan.type = type;
				g_switch_data.port_tab[port_id-1].attr.port_type = type;

				return RT_OK;
			}
    }
	
    return RT_ERR;
}


int sw_port_mirror_set(sw_mirror_cfg *cfg)
{
	int unit = 0;
	int rv = 0;
	uint32 mode = 0;
	u32_t port_id = 0, phy_port_id_src = 0, phy_port_id_dst = 0;
	u32_t  flags = 0;

	if(!cfg)
		return RT_ERR_PARAM;
	
	phy_port_id_src = if_panel_to_sw(cfg->src);
	phy_port_id_dst = if_panel_to_sw(cfg->dst);
	port_id = cfg->src;
	flags = cfg->type;
	if((g_switch_data.port_tab[cfg->src-1].mirror.type)
		&& (g_switch_data.port_tab[cfg->src-1].mirror.src == cfg->src)
		&& (g_switch_data.port_tab[cfg->src-1].mirror.dst == cfg->dst)){
		return ERR_SW_MIRROR_SAME_DEST;
	}

	PRINT_LOG(PRINT_VAL, "type=%d src=%d dst=%d", cfg->type, cfg->src, cfg->dst);
	#if 0	
	switch(cfg->type){
		case SW_MIRROR_TYPE_INGRESS:
			flags = BCM_MIRROR_PORT_INGRESS;
			rv = bcm_mirror_ingress_set(unit, phy_port_id_src, ENABLE);
			if(rv != BCM_E_NONE){
			print_err("mirror ingress enable failed.");
			  return RT_ERR;
			}
			break;
		case SW_MIRROR_TYPE_EGRESS:
			flags = BCM_MIRROR_PORT_EGRESS;
			rv = bcm_mirror_egress_set(unit, phy_port_id_src, ENABLE);
			if(rv != BCM_E_NONE){
			print_err("mirror engress enable failed.");
			return RT_ERR;
			}
			break;
		case SW_MIRROR_TYPE_ALL:
			rv = bcm_mirror_ingress_set(unit, phy_port_id_src, ENABLE);
			if(rv != BCM_E_NONE){
			print_err("mirror ingress enable failed.");
			  return RT_ERR;
			}
			rv = bcm_mirror_egress_set(unit, phy_port_id_src, ENABLE);
			if(rv != BCM_E_NONE){
			print_err("mirror egress enable failed.");
			return RT_ERR;
			}
			flags = (BCM_MIRROR_PORT_INGRESS | BCM_MIRROR_PORT_EGRESS);
			break;
		default:			
			break;
	}

	#endif
	mode=0xffffffff;
	
	switch(cfg->type){
		case SW_MIRROR_TYPE_INGRESS:
			flags |= BCM_MIRROR_PORT_INGRESS;
			break;
		case SW_MIRROR_TYPE_EGRESS:
			flags |= BCM_MIRROR_PORT_EGRESS;
			break;
		case SW_MIRROR_TYPE_ALL:
			flags |= (BCM_MIRROR_PORT_INGRESS | BCM_MIRROR_PORT_EGRESS);
			break;
		default:
			flags = 0x0;
			break;
	}
	rv = bcm_mirror_port_set(unit, phy_port_id_src, mode, phy_port_id_dst, flags);
	if(rv){
	    print_err("mirror set failed.", bcm_errmsg(rv));
	    return RT_ERR;
	}

	memcpy(&g_switch_data.port_tab[cfg->src-1].mirror, cfg, sizeof(sw_mirror_cfg));


	PRINT_LOG(PRINT_VAL, "type=%d src=%d dst=%d", g_switch_data.port_tab[port_id-1].mirror.type, g_switch_data.port_tab[port_id-1].mirror.src, g_switch_data.port_tab[port_id-1].mirror.dst);

#if 0
	if((g_switch_data.port_tab[cfg->src].mirror.type) 
	&& (g_switch_data.port_tab[cfg->src].mirror.type != flags)){
	  g_switch_data.port_tab[cfg->src].mirror.type = flags;
	}
	else{
	  //print_debug("set src cfg->src = %d", cfg->src);
	  //memcpy(&g_switch_data.port_tab[cfg->src].mirror, cfg, sizeof(sw_mirror_cfg));
	}
#endif


	return RT_OK;
}



int sw_port_mirror_del(sw_mirror_cfg *cfg)
{
	int unit = 0;
	int rv = 0;
	u32_t port_id = 0, phy_port_id_src = 0, phy_port_id_dst = 0;
	u32_t  flags = 0, mode = 0;

	if(!cfg)
		return RT_ERR_PARAM;
	
	phy_port_id_src = if_panel_to_sw(cfg->src);
	port_id = cfg->src;

	PRINT_LOG(PRINT_VAL, "type=%d src=%d dst=%d", cfg->type, cfg->src, cfg->dst);
	mode = 0xffffffff;
	flags = 0x0;
	phy_port_id_dst = -1;
	rv = bcm_mirror_port_set(unit, phy_port_id_src, mode, phy_port_id_dst, flags);
	if(rv){
    print_err("mirror del failed.", bcm_errmsg(rv));
    return RT_ERR;
	}

	memset(&g_switch_data.port_tab[cfg->src-1].mirror, 0x00, sizeof(sw_mirror_cfg));
	PRINT_LOG(PRINT_VAL, "type=%d src=%d dst=%d", g_switch_data.port_tab[port_id-1].mirror.type, g_switch_data.port_tab[port_id-1].mirror.src, g_switch_data.port_tab[port_id-1].mirror.dst);


	return RT_OK;
}


#if 1
int bcm_port_counters_get(sw_stat_val_t type, bcm_port_t gport_id, uint64 *packets)
{
	
	int unit = 0;
	int rv = 0;
	uint64 val;

	rv = bcm_stat_get(unit, gport_id, type, &val); 
	if (rv) {
		PRINT_LOG(PRINT_VAL, "Error: bcm get port stat failed.");
		return RT_ERR;
	}
	
	*packets = val;
	return RT_OK;
}

#else

int bcm_port_counters_get(bcm_port_t gport_id)
{
	int unit = 0;
	int port = 0;
	int rv = 0, i = 0;
	uint64 val;
	sw_stat_val_t s;
	bcm_pbmp_t pbmp;
	
	char *sname;
	char *_stat_names[] = SW_STAT_NAME_INITIALIZER;
	/*
	bcm_stat_val_t _stat[] = {
		IfInUcastPkts,
		IfInBroadcastPkts,
		IfInMulticastPkts};
	*/

	for (s = 0; s < ValCount; s++) {
		sname = _stat_names[s];
		if (!sname) {
			continue;
		}
							   
		rv = bcm_stat_get(unit, port, s, &val);	
		if ((rv < 0) && (rv != BCM_E_UNAVAIL)) {
			printf("%8s\t%s (stat %d): %s\n",
					"-", sname, s, bcm_errmsg(rv));
			continue;
		}

		if (COMPILER_64_HI(val) == 0) {
			printf("%8u\t%s (stat %d)\n",
				COMPILER_64_LO(val), sname, s);
    	} else {
            printf("0x%08x%08x\t%s (stat %d)\n",
                COMPILER_64_HI(val),
                COMPILER_64_LO(val),
                sname, s);
		}
	}


	return RT_OK;
}

#endif


int sw_port_counters_clear(u32_t port_id)
{
	int rv = RT_OK;	
    int unit = 0;//cpu port 0
    u32_t phy_port_id = 0;
    
	phy_port_id = if_panel_to_sw(port_id);	
	PRINT_LOG(PRINT_VAL, "%d %d", phy_port_id, port_id);
	rv = bcm_stat_clear(unit, phy_port_id);
	if(rv)
		print_err("Error: clear port statistic failed %s.\n", bcm_errmsg(rv));
	
	return rv;

}


//int sw_port_counters_get(sw_stat_val_t type, u32_t port_id, uint64 *packets)
int sw_port_counters_get(char *msg, u32_t port_id, uint64 *packets)
{
	int rv = RT_OK;	
	int unit = 0;//cpu port 0
	int stat_idx = 0;	
	bcm_port_t gport_id = 0;;
	bcm_gport_t phy_port_id = 0;   
	//	char *stat_name[] = SW_STAT_NAME_INITIALIZER;

	stat_idx = atoi(msg);
	phy_port_id = if_panel_to_sw(port_id);

	#if 0
	rv = bcm_port_gport_get(unit, phy_port_id, &gport_id);
	if(rv){
        print_err("gport id get failed.errmsg:%s", bcm_errmsg(rv));
        return RT_ERR;
    }	
	
	#endif
	rv = bcm_port_counters_get(stat_idx, phy_port_id, packets);
	if(rv){
		print_err("bcm get port counters failed (%d). errmsg:%s", stat_idx, bcm_errmsg(rv));
		return RT_ERR;
	}	
	
//	PRINT_LOG(PRINT_VAL, "%d %lld", stat_idx, *packets);	
	
	return RT_OK;
}

    static port_type
get_port_type(uint32_t port_id)
{
    //print_debug("Port id = %d",port_id);
    if (port_id <= PON_PORT_MAX){
        return PON_PORT_TYPE;
    }
    if (port_id <= (PON_PORT_MAX + GE_PORT_MAX)){
        return GE_PORT_TYPE;
    }

    if (port_id <= (PON_PORT_MAX + GE_PORT_MAX + XGE_PORT_MAX)){
        return XGE_PORT_TYPE;
    }
    return PORT_TYPE_UNKNOWN;
}


int sw_port_inoctet_outoctet_get(void *buf)
{
    port_octet *oct;
    int port_id = 0;
    if (!buf)
        return RT_ERR_PARAM;

    oct = (port_octet *)buf;

    if(!prev_init){
        memset(prev, 0, sizeof(prev));
        prev_init = 1;
    }
    pthread_mutex_lock(&octet_mutex);
    for (port_id = 1; port_id <= MAX_PORTS_ALL; port_id++)
    {
        oct->octet[port_id].rx_bytes_sec = octp->octet[port_id].rx_bytes_sec;
        oct->octet[port_id].tx_bytes_sec = octp->octet[port_id].tx_bytes_sec;
        oct->octet[port_id].rx_util      = octp->octet[port_id].rx_util;
        oct->octet[port_id].tx_util      = octp->octet[port_id].tx_util;
        oct->octet[port_id].link_status  = octp->octet[port_id].link_status;
    }
    pthread_mutex_unlock(&octet_mutex);
    return RT_OK;
}

void* inoctet_outoctet_get(void* arg)
{
    int port_id = 0;
    u64_t packets;
    int link;
    u64_t delta_in, delta_out;
    u64_t rx_bps, tx_bps;

    if (!octp) {
        octp = (port_octet *)malloc(sizeof(port_octet));
        if (!octp)
            return RT_ERR;

        memset(octp, 0, sizeof(port_octet));
    }

    while(1){
        pthread_mutex_lock(&octet_mutex);
        for (port_id = 1; port_id <= MAX_PORTS_ALL; port_id++)
        {
            packets = 0;
            if (sw_port_counters_get(POLL_INOCTET_PON, port_id, &packets) == RT_OK){
                octp->octet[port_id].IN_OCTET = packets; 
            }
            else{
                octp->octet[port_id].IN_OCTET = 0;
            }

            packets = 0;

            if (sw_port_counters_get(POLL_OCTOCTET_PON, port_id, &packets) == RT_OK){
                octp->octet[port_id].OUT_OCTET = packets;
            }
            else{
                octp->octet[port_id].OUT_OCTET = 0;
            }
            bcm_port_link_status_get(0,if_panel_to_sw(port_id),&link);
            octp->octet[port_id].link_status = link;
            port_type ptype = get_port_type(port_id);

            if (link == PORT_STATUS_LINK_DOWN) {
                prev[port_id].prev_in  = octp->octet[port_id].IN_OCTET;
                prev[port_id].prev_out = octp->octet[port_id].OUT_OCTET;

                octp->octet[port_id].rx_bytes_sec = 0;
                octp->octet[port_id].tx_bytes_sec = 0;
                octp->octet[port_id].rx_util = 0;
                octp->octet[port_id].tx_util = 0;
                continue;
            }

            if (prev[port_id].prev_in == 0 &&
                    prev[port_id].prev_out == 0) {

                prev[port_id].prev_in  = octp->octet[port_id].IN_OCTET;
                prev[port_id].prev_out = octp->octet[port_id].OUT_OCTET;

                octp->octet[port_id].rx_bytes_sec = 0;
                octp->octet[port_id].tx_bytes_sec = 0;
                octp->octet[port_id].rx_util = 0;
                octp->octet[port_id].tx_util = 0;
                continue;
            }


            if(octp->octet[port_id].IN_OCTET < prev[port_id].prev_in){
                prev[port_id].prev_in  = octp->octet[port_id].IN_OCTET;
                continue;
            }
	     if(octp->octet[port_id].OUT_OCTET < prev[port_id].prev_out){
                prev[port_id].prev_out = octp->octet[port_id].OUT_OCTET;
                continue;
            }
            delta_in = octp->octet[port_id].IN_OCTET - prev[port_id].prev_in;
            delta_out = octp->octet[port_id].OUT_OCTET - prev[port_id].prev_out;

            prev[port_id].prev_in = octp->octet[port_id].IN_OCTET;
            prev[port_id].prev_out = octp->octet[port_id].OUT_OCTET;
            rx_bps = (delta_in  * 8) / POLL_INTERVAL_SEC;
            tx_bps = (delta_out * 8) / POLL_INTERVAL_SEC;

            octp->octet[port_id].rx_bytes_sec = delta_in  / POLL_INTERVAL_SEC;
            octp->octet[port_id].tx_bytes_sec = delta_out / POLL_INTERVAL_SEC;
            uint64_t rx_bw = 1, tx_bw = 1;

            switch (ptype) {
                case PON_PORT_TYPE:
                    rx_bw = PON_US_BW_BPS;
                    tx_bw = PON_DS_BW_BPS;
                    break;

                case GE_PORT_TYPE:
                    rx_bw = GE_BW_BPS;
                    tx_bw = GE_BW_BPS;
                    break;

                case XGE_PORT_TYPE:
                    rx_bw = XGE_BW_BPS;
                    tx_bw = XGE_BW_BPS;
                    break;

                default:
                    continue;
            }

            octp->octet[port_id].rx_util = ((double)rx_bps / (double)rx_bw) * 100.0;
            octp->octet[port_id].tx_util = ((double)tx_bps / (double)tx_bw) * 100.0;
            if(octp->octet[port_id].rx_util >= RX_UTIL_MAX){
                octp->octet[port_id].rx_util = RX_UTIL_MAX_VAL;
            }
            if(octp->octet[port_id].tx_util >= TX_UTIL_MAX){
                octp->octet[port_id].tx_util = TX_UTIL_MAX_VAL;
            }
        }
        pthread_mutex_unlock(&octet_mutex);
        sleep(4);
    }
}

void inoutoctet_init(void)
{
    pthread_t tid;
    pthread_create(&tid, NULL, inoctet_outoctet_get, NULL);
    pthread_detach(tid);
}

int sw_port_rate_limit_egress_get_all(sw_port_config_msg *port_msg) {
   int egress_shmid;
   sw_port_config_msg *egress_rates;
   int port_id;
   int rc = 0;
   int rv = RT_OK;

   egress_shmid = shmget((key_t)KEY_SNMP_EGRESS_RATE, SYS_PORT_MAX * sizeof(sw_port_config_msg), IPC_CREAT | 0666);
   if (egress_shmid == -1) {
       return -1;
   }
   egress_rates = (sw_port_config_msg *)shmat(egress_shmid, NULL, 0);
   if (egress_rates == NULL) {
       return -1;
   }
   for (port_id = 1; port_id <= SYS_PORT_MAX; port_id++) {
       egress_rates[port_id].type = g_switch_data.port_tab[port_id - 1].rate[SW_RATE_TYPE_EGRESS].type;
       egress_rates[port_id].rsv  = g_switch_data.port_tab[port_id - 1].rate[SW_RATE_TYPE_EGRESS].kbits_sec;
   }
   shmdt(egress_rates);
   return rv;
}

int sw_port_rate_limit_ingress_get_all(sw_port_config_msg *port_msg) {
    int ingress_shmid;
    sw_port_config_msg *ingress_rates;
    int port_id;
    int rc = 0;
    int rv = RT_OK;
    ingress_shmid = shmget((key_t)KEY_SNMP_INGRESS_RATE, SYS_PORT_MAX * sizeof(sw_port_config_msg), IPC_CREAT | 0666);
    if (ingress_shmid == -1) {
        return -1; 
    }

    ingress_rates = (sw_port_config_msg *)shmat(ingress_shmid, NULL, 0);
    if (ingress_rates == NULL) {
        return -1; 
    }
    for (port_id = 1; port_id <= SYS_PORT_MAX; port_id++) {
        ingress_rates[port_id].type = g_switch_data.port_tab[port_id - 1].rate[SW_RATE_TYPE_INGRESS].type;
        ingress_rates[port_id].rsv  = g_switch_data.port_tab[port_id - 1].rate[SW_RATE_TYPE_INGRESS].kbits_sec;
    }

    shmdt(ingress_rates); 
    return rv; 
}


int sw_port_rate_egress_set(oltport pbmp, bcm_port_t port, uint32 rate)
{
    int rv = RT_OK;
    int unit = 0;
    uint32 phy_port;
    uint32 kbits_sec = 0;
    uint32 kbits_burst = 0;
    kbits_sec 	= rate;
    kbits_burst	= RATE_LIMIT_BURST;
    phy_port = if_panel_to_sw(port); 
    PRINT_LOG(PRINT_VAL, "port=%d rate=%d", phy_port, rate);
    rv = bcm_port_rate_egress_set(unit, phy_port, kbits_sec, kbits_burst);
    if(rv){
	print_err("port ingress rate set failed.", bcm_errmsg(rv));
	return RT_ERR;
    }
    
    g_switch_data.port_tab[port-1].rate[SW_RATE_TYPE_EGRESS].type = SW_RATE_TYPE_EGRESS;
    g_switch_data.port_tab[port-1].rate[SW_RATE_TYPE_EGRESS].kbits_sec = rate;	
    g_switch_data.port_tab[port-1].rate[SW_RATE_TYPE_EGRESS].kbits_burst = RATE_LIMIT_BURST;
    
    return rv;
}


int sw_port_rate_ingress_set(oltport pbmp, bcm_port_t port, uint32 rate)
{
    int rv = RT_OK;
    int unit = 0;
    uint32 phy_port = 0;
    uint32 kbits_sec = 0;
    uint32 kbits_burst = 0;
    kbits_sec 	= rate;
    kbits_burst	= RATE_LIMIT_BURST;
    phy_port = if_panel_to_sw(port); 
    PRINT_LOG(PRINT_VAL, "port=%d rate=%d", phy_port, rate);
    rv = bcm_port_rate_ingress_set(unit, phy_port, kbits_sec, kbits_burst);
    if(rv){
	print_err("port ingress rate set failed.", bcm_errmsg(rv));
	return RT_ERR;
    }

    g_switch_data.port_tab[port-1].rate[SW_RATE_TYPE_INGRESS].type = SW_RATE_TYPE_INGRESS;
    g_switch_data.port_tab[port-1].rate[SW_RATE_TYPE_INGRESS].kbits_sec = rate;	
    g_switch_data.port_tab[port-1].rate[SW_RATE_TYPE_INGRESS].kbits_burst = RATE_LIMIT_BURST;
    
    return rv;
}

int sw_port_rate_limit_all_del(oltport pbmp, bcm_port_t port)
{
    int rv = RT_OK;
    int unit = 0;
    uint32 phy_port = 0;
    uint32 kbits_sec = 0;
    uint32 kbits_burst = 0;
    
    sw_oltport_set_rate_limit_default(port-1);

    kbits_sec	= g_switch_data.port_tab[port-1].rate[SW_RATE_TYPE_INGRESS].kbits_sec;
    kbits_burst = g_switch_data.port_tab[port-1].rate[SW_RATE_TYPE_INGRESS].kbits_burst;

    phy_port = if_panel_to_sw(port); 
    rv = bcm_port_rate_ingress_set(unit, phy_port, kbits_sec, kbits_burst);
    if(rv){
	print_err("port ingress rate set failed.", bcm_errmsg(rv));
	return RT_ERR;
    }
    
    rv = bcm_port_rate_egress_set(unit, phy_port, kbits_sec, kbits_burst);
    if(rv){
	print_err("port egress rate set failed.", bcm_errmsg(rv));
	return RT_ERR;
    }
    
    return rv;
}


int sw_port_vlan_tag_set(void * data)
{
	int rv=0,rc=0;
	int vlan_id;
	int unit = 0;
	u32_t port_id;
	u32_t phy_port_id;
	oltport pbmp={0};
	oltport temp={0};
	bcm_pbmp_t tag_pbmp={0};
	bcm_pbmp_t untag_pbmp={0};
	sw_port_vlan_tab *vlan_tab=NULL;
	sw_port_config_msg *msg = (sw_port_config_msg*)data;

    vlan_bm vlans_nonexit;
    memset(&vlans_nonexit, 0, sizeof(vlan_bm));

	pbmp = msg->pbmp;
	vlan_tab = (sw_port_vlan_tab*)msg->msg;
	ForeachAllPort(port_id){
		if(oltport_is_member(port_id, pbmp)){			
			if(sw_oltport_vlan_type_hybrid(port_id) || g_switch_data.port_tab[port_id-1].vlan.type == PORT_TYPE_TRUNK){
				/*it's need pbmp(tag_pbmp) of phy port to add ge/xge/pon*/
				phy_port_id = if_panel_to_sw(port_id);
				BCM_PBMP_PORT_ADD(tag_pbmp, phy_port_id);
			}else{
				return ERR_PORT_MODE_NOT_HYBRID;
			}
			ForeachVlan(vlan_id){
				if(vlan_is_member(vlan_id, vlan_tab->tagged)){	//tag
					if(sw_vlan_exist(vlan_id) != TRUE){
						//print_err("vlan[%d] is not existed",vlan_id);
                        vlan_bit_set(vlan_id, vlans_nonexit);
                        continue;
                        //memcpy(msg->msg, &vlan_id, sizeof(vlan_id));
						//return ERR_VLAN_NOT_EXISTS;
					}
					//print_debug("vlan[%d] is tagged",vlan_id);                                        
#if 0
					if(oltport_is_member(port_id, g_switch_data.vlan.vlan_tab[vlan_id-1].tagged_pbmp)){
						print_debug("port[%d] is existed in vlan[%d] tagged pbmp",port_id,vlan_id);
						continue;
					}
                    else
#endif
                    {//add port to vlan
						rv = bcm_vlan_port_add(unit, vlan_id, tag_pbmp, untag_pbmp);
						if(rv){
							print_err("vlan id:%d, core dump-ERROR: %s", vlan_id, bcm_errmsg(rv));
						}else{
							/*Add tagged_pbmp to g_switch_data.vlan.vlan_tab[xxx].tagged_pbmp|untagged_pbmp*/
							sw_vlan_port_add(vlan_id, pbmp, temp);
						}
					}
				}
			}
		}
	}

    memcpy(&vlan_tab->tagged, &vlans_nonexit, sizeof(vlan_bm));

	return rc;
}

int sw_port_vlan_untag_set(void * data)
{
	int rv=0,rc=0;
	int unit = 0;
	int vlan_id;
	u32_t port_id;
	u32_t phy_port_id;
	oltport pbmp={0};
	oltport temp={0};
	bcm_pbmp_t tag_pbmp={0};
	bcm_pbmp_t untag_pbmp={0};
	sw_port_vlan_tab *vlan_tab=NULL;
	sw_port_config_msg *msg = (sw_port_config_msg*)data;
    
    vlan_bm vlans_nonexit;
    memset(&vlans_nonexit, 0, sizeof(vlan_bm));

	pbmp = msg->pbmp;
	vlan_tab = (sw_port_vlan_tab*)msg->msg;
	ForeachAllPort(port_id){
		if(oltport_is_member(port_id, pbmp)){
			if(sw_oltport_vlan_type_hybrid(port_id)){
				/*it's need pbmp(untag_pbmp) of phy port to add ge/xge/pon*/
				phy_port_id = if_panel_to_sw(port_id);
				BCM_PBMP_PORT_ADD(tag_pbmp, phy_port_id);
				BCM_PBMP_PORT_ADD(untag_pbmp, phy_port_id);
			} else if(g_switch_data.port_tab[port_id-1].vlan.type == PORT_TYPE_ACCESS){
                		sw_port_remove_all_vlan(port_id);
		                phy_port_id = if_panel_to_sw(port_id);
                		BCM_PBMP_PORT_ADD(tag_pbmp, phy_port_id);
		                BCM_PBMP_PORT_ADD(untag_pbmp, phy_port_id);
            		}
            else if(g_switch_data.port_tab[port_id-1].vlan.type == PORT_TYPE_TRUNK){
                        sw_port_remove_untagged_vlan(port_id);
            		    phy_port_id = if_panel_to_sw(port_id);
                		BCM_PBMP_PORT_ADD(tag_pbmp, phy_port_id);
		                BCM_PBMP_PORT_ADD(untag_pbmp, phy_port_id);
            } else{
				return ERR_PORT_MODE_NOT_HYBRID;
			}
			ForeachVlan(vlan_id){
				if(vlan_is_member(vlan_id, vlan_tab->untagged)){	//untag
					if(sw_vlan_exist(vlan_id) != TRUE){
						//print_err("vlan[%d] is not existed",vlan_id);
                        vlan_bit_set(vlan_id, vlans_nonexit);
                        continue;                        
						//return ERR_VLAN_NOT_EXISTS;
					}
					//print_debug("vlan[%d] is untagged",vlan_id);
#if 0
					if(oltport_is_member(port_id, g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp)){
						print_debug("port[%d] is existed in vlan[%d] untagged pbmp",port_id,vlan_id);
						continue;
					}
                    else
#endif
                    {       //add port to vlan
						rv = bcm_vlan_port_add(unit, vlan_id, tag_pbmp, untag_pbmp);
						if(rv){
							print_err("vlan id:%d, core dump-ERROR: %s", vlan_id, bcm_errmsg(rv));
						}else{
							/*Add tagged_pbmp to g_switch_data.vlan.vlan_tab[xxx].tagged_pbmp|untagged_pbmp*/
							sw_vlan_port_add(vlan_id, pbmp, pbmp);
						}
					}
				}
			}
		}
	}
    memcpy(&vlan_tab->tagged, &vlans_nonexit, sizeof(vlan_bm));

	return rc;
}

int sw_port_vlan_tag_del(void * data)
{
	int rv=0,rc=0;
	int vlan_id;
	int unit = 0;
	u32_t port_id;
	u32_t phy_port_id;
	u8_t buffer[128];
	char port[5];
	oltport pbmp={0};
	oltport temp={0};
	bcm_pbmp_t tag_pbmp={0};
	bcm_pbmp_t untag_pbmp={0};
	sw_port_vlan_tab *vlan_tab=NULL;
	sw_port_config_msg *msg = (sw_port_config_msg*)data;

	pbmp = msg->pbmp;
	vlan_tab = (sw_port_vlan_tab*)msg->msg;
	BCM_PBMP_CLEAR(tag_pbmp);
    BCM_PBMP_CLEAR(untag_pbmp);
	memset(buffer, 0x00, sizeof(buffer));
	ForeachAllPort(port_id){
        if(oltport_is_member(port_id, pbmp)){
            BCM_PBMP_PORT_ADD(tag_pbmp, if_panel_to_sw(port_id));
        }
    }

	ForeachVlan(vlan_id){
		if(vlan_is_member(vlan_id, vlan_tab->tagged)){	//tag
	        if(sw_vlan_exist(vlan_id) != TRUE)
	            continue;
            
	        rv = bcm_vlan_port_remove(unit, vlan_id, tag_pbmp);
	        if(rv){
	            print_err("vlan[%d],port[%s],core dump-ERROR: %s\n"
	                , bcm_errmsg(rv), vlan_id
	                , format_panel_untagport(buffer,pbmp,temp));
	        }else{
	            sw_vlan_port_remove(vlan_id, pbmp);
		    //convert_switch_port_value(port,pbmp);
#if 0
			printf("port delete vlan : %d, port : %s , port pbmp : %d \r\n",vlan_id,port,pbmp);
		    Delete_filter_from_netif_id(port,vlan_id);
#endif
	        }
	}
    }
    //memcpy(&vlan_tab->tagged, &vlans_nonexit, sizeof(vlan_bm));

	return rc;
}


int sw_port_vlan_untag_del(void * data)
{
	int rv=0,rc=0;
	int vlan_id;
	int unit = 0;
	u32_t port_id;
	u32_t phy_port_id;
	u8_t buffer[128];
	oltport pbmp={0};
	oltport temp={0};
	bcm_pbmp_t tag_pbmp={0};
	bcm_pbmp_t untag_pbmp={0};
	sw_port_vlan_tab *vlan_tab=NULL;
	sw_port_config_msg *msg = (sw_port_config_msg*)data;

	pbmp = msg->pbmp;
	vlan_tab = (sw_port_vlan_tab*)msg->msg;
	BCM_PBMP_CLEAR(tag_pbmp);
    BCM_PBMP_CLEAR(untag_pbmp);
	memset(buffer, 0x00, sizeof(buffer));
	ForeachAllPort(port_id){
        if(oltport_is_member(port_id, pbmp)){
            BCM_PBMP_PORT_ADD(untag_pbmp, if_panel_to_sw(port_id));
        }
    }

	ForeachVlan(vlan_id){
		if(vlan_is_member(vlan_id, vlan_tab->untagged)){	//untag
	        if(sw_vlan_exist(vlan_id) != TRUE)
	            continue;

	        rv = bcm_vlan_port_remove(unit, vlan_id, untag_pbmp);
	        if(rv){
	            print_err("vlan[%d],port[%s],core dump-ERROR: %s\n"
	                , bcm_errmsg(rv), vlan_id
	                , format_panel_untagport(buffer,temp,pbmp));
	        }else{
	            sw_vlan_port_remove(vlan_id, pbmp);
	        }
		}
    }
    //memcpy(&vlan_tab->tagged, &vlans_nonexit, sizeof(vlan_bm));

	return rc;
}


int sw_port_vlan_member_get(oltport pbmp, bcm_port_t port_id, bcm_vlan_t *vlan_id)
{
//	int,bcm_vlan_t,bcm_pbmp_t *,bcm_pbmp_t *

	bcm_pbmp_t tag_pbmp;
	bcm_pbmp_t untag_pbmp;
	bcm_vlan_data_t	*list_vlan;
	uint32 vlanid = 0;

	int rv = RT_OK, r = RT_OK, i = 0;;
	int unit = 0;
	bcm_port_t phy_port_id = 0;	
	bcm_gport_t gport_id;
	
	phy_port_id = if_panel_to_sw(port_id); 
	rv = bcm_port_gport_get(unit, phy_port_id, &gport_id);
	if(rv){
		print_err("Error port get gport_id failed.", bcm_errmsg(rv));
		//return RT_ERR;
	}
	PRINT_LOG(PRINT_VAL, "gport_id[0x%x] ", gport_id);
	//bcm_vlan_vector_t vlan_vec;

	return rv;
}

void switch_allport_print(void)
{
	bcm_port_t port_id = 1;
	ForeachAllPort(port_id)
	{
		PRINT_LOG(PRINT_VAL, "port=%d port_id=%d pvid=%d"
				,port_id 
				,g_switch_data.port_tab[port_id-1].port_id
				,g_switch_data.port_tab[port_id-1].vlan.pvid);
	}
}

int sw_cos_pri_queue_map_set(int port, unsigned char mapinpri[], unsigned char priority, int port_type)
{
	int unit = 0;
	int rv = RT_OK, pri = 0;
	unsigned int queue;

	/*cos port map PortBitMap=ge10 Pri=1 Queue=1*/
	unsigned char cmd_str[48] = {0};
	Foreach(pri, 0, priority)
	{
		memset(cmd_str, 0x00, sizeof(cmd_str));
		if(port_type == 1){
		sprintf(cmd_str, "%s %s%d %s%d %s%d"
				, "cos port map"
				, "PortBitMap=ge1", port-1
				, "Pri=", pri
				, "Queue=", mapinpri[pri]);

		PRINT_LOG(PRINT_VAL, "cmd_str=%s", cmd_str);
		sh_process_command(unit, cmd_str);
		}else if(port_type == 2){
			sprintf(cmd_str, "%s %s%d %s%d %s%d"
					, "cos port map"
					, "PortBitMap=xe", port-1
					, "Pri=", pri
					, "Queue=", mapinpri[pri]);
			
			PRINT_LOG(PRINT_VAL, "cmd_str=%s", cmd_str);
			sh_process_command(unit, cmd_str);

		}
		
	}
											
	#if 0
	int rv;
	args_t args;
	char portStr[32];
	char mapStr[32];
	char prioStr[32];
	char queueStr[32];
	if (port < 2)
		return -1;

	strcpy(args.a_buffer, "cos");
	args.a_cmd = "cos";
	args.a_arg = 1;
	args.a_argc = 6;

	args.a_argv[0] = "cos";
	args.a_argv[1] = "port";

	strcpy(mapStr, "map");
	args.a_argv[2] = mapStr;

	sprintf(portStr, "PortBitMap=ge%d", port - 2);
	args.a_argv[3] = portStr;

	sprintf(prioStr, "pri=%d", priority);
	args.a_argv[4] = prioStr;

	sprintf(queueStr, "queue=%d", queue);
	args.a_argv[5] = queueStr;

	//printf("kevin: %s,%d: %s %s\n", __func__, __LINE__, args.a_argv[4], args.a_argv[5]);
	
	rv = cli_ioctl_bcm_cos(&args);
	if (rv != 0) 
		return -1;
	else 	

	#endif

	return 0;
	
}

int sw_cos_sched_weight_per_queue_set(int port, unsigned char mapoutpri[], unsigned char weight, int port_type)
{
	int unit = 0;
	int rv = RT_OK, wei;

	/*cos port weight PortBitMap=ge10 Queue=1 Weight=10*/
	unsigned char cmd_str[128] = {0};
	Foreach(wei, 0, weight)
	{
		memset(cmd_str, 0x00, sizeof(cmd_str));
		if(port_type == 1){
		sprintf(cmd_str, "%s %s%d %s%d %s%d"
				, "cos port weight"
				, "PortBitMap=ge1", port-1
				, "Weight=", wei
				, "Queue=", mapoutpri[wei]);

		PRINT_LOG(PRINT_VAL, "cmd_str=%s", cmd_str);
		sh_process_command(unit, cmd_str);
		}else if(port_type == 2){
			sprintf(cmd_str, "%s %s%d %s%d %s%d"
					, "cos port weight"
					, "PortBitMap=xe", port-1
					, "Weight=", wei
					, "Queue=", mapoutpri[wei]);
			
			PRINT_LOG(PRINT_VAL, "cmd_str=%s", cmd_str);
			sh_process_command(unit, cmd_str);

		}
		
	}
											
	#if 0
	int rv;
	args_t args;
	char portStr[32];
	char modeStr[32];
	char queueStr[32];
	char weightStr[32];
	
	if (port < 2)
		return -1;
	
	strcpy(args.a_buffer, "cos");
	args.a_cmd = "cos";
	args.a_arg = 1;
	args.a_argc = 6;
	
	args.a_argv[0] = "cos";
	args.a_argv[1] = "port";
	
	strcpy(modeStr, "weight");
	args.a_argv[2] = modeStr;

	sprintf(portStr, "PortBitMap=ge%d", port - 2);
	args.a_argv[3] = portStr;

	sprintf(queueStr, "queue=%d", queue);
	args.a_argv[4] = queueStr;

	sprintf(weightStr, "weight=%d", weight);
	args.a_argv[5] = weightStr;

	rv = cli_ioctl_bcm_cos(&args);
	if (rv != 0) 
		return -1;
	else 
		return 0;
	

	#endif

	return 0;
	
}

/*0: sp; 1: sp-wrr 2: wrr*/
int sw_cos_sched_mode_set(unsigned int port, unsigned int mode)
{

	
	int unit = 0;
	int rv = RT_OK;
	unsigned char cmd_str[48] = {0};

	memset(cmd_str, 0x00, sizeof(cmd_str));
	if (0 == mode) { /*strict priority |BCM_COSQ_STRICT*/
		sprintf(cmd_str, "%s", "cos strict");
		sh_process_command(unit, cmd_str);
		//r = bcm_cosq_sched_set(unit, BCM_COSQ_STRICT, weights, 0);
	} else if (1 == mode) {   /*simple |BCM_COSQ_ROUND_ROBIN*/
		sprintf(cmd_str, "%s", "cos simple");
		sh_process_command(unit, cmd_str);
		//r = bcm_cosq_sched_set(unit, BCM_COSQ_ROUND_ROBIN, weights, 0);
		/*
		if ((r = bcm_cosq_sched_set(unit, mode, weights, 0)) < 0) {
				goto bcm_err;
		}*/
		
	} else if (2 == mode) { /*weight*/
		sprintf(cmd_str, "%s", "cos weight");
		sh_process_command(unit, cmd_str);
	} else {
		return -1;
	}

	#if 0
	int rv;
	args_t args;
	char portStr[32];
	char modeStr[32];
	char queueStr[32];
	char weightStr[32];
	
	if (port < 2)
		return -1;
	
	strcpy(args.a_buffer, "cos");
	args.a_cmd = "cos";
	args.a_arg = 1;
	args.a_argc = 5;
	
	args.a_argv[0] = "cos";
	args.a_argv[1] = "port";
	
	if (0 == mode) { /*strict priority*/
		strcpy(modeStr, "strict");
	} else if (1 == mode) {   /**/
		strcpy(modeStr, "simple");
	} else if (2 == mode) { /*weight*/
		strcpy(modeStr, "weight");
	} else {
		return -1;
	}
	
	args.a_argv[2] = modeStr;

	sprintf(portStr, "PortBitMap=ge%d", port - 2);
	args.a_argv[3] = portStr;

	sprintf(queueStr, "queue=%d", 0);
	args.a_argv[4] = queueStr;

	rv = cli_ioctl_bcm_cos(&args);
	if (rv != 0) 
		return -1;
	else 
		return 0;
	#endif
}

int sw_cos_port_show(int port, int type, void *data)
{
	int rv = RT_OK;
	int unit = 0;
	int mode = 0;
	int weights[COS_QUEUE_MAX] = {0};
	int delay = 0;
	bcm_port_t phy_port = 0;
	//oltport pbmp;
	bcm_pbmp_t pbmp;

	bcm_cos_t pri = 0; 
	bcm_cos_queue_t cosq = 0;
	int weight_max = 0;
	int numq = 0;

	cos_qos_t cos_qos_info;
	
	/*
	rv = bcm_cosq_config_get(unit, &numq);
	rv = bcm_cosq_port_sched_get(unit, pbm, &mode, weights, &delay);
	rv = bcm_cosq_port_mapping_get(unit, p, priority, &cosq);
	rv = bcm_cosq_sched_weight_max_get(unit, mode, &weight_max);
	*/

	//clear_oltport(pbmp);
	BCM_PBMP_CLEAR(pbmp);

	if(type == 1){
		phy_port = geif_panel_to_sw(port);
	 	//set_geport_bit(phy_port, pbmp);
		SOC_PBMP_PORT_ADD(pbmp, phy_port);
	}else if(type == 2){
		phy_port = xgeif_panel_to_sw(port);
		//set_xgeport_bit(phy_port, pbmp);
		//BCM_PBMP_PORT_ADD(pbmp, port);
		SOC_PBMP_PORT_ADD(pbmp, phy_port);
	}else{
		print_err("port[%d] err.", port);
		return rv;
	}
	
	memset(&cos_qos_info, 0x00, sizeof(cos_qos_info));
	//mode = 1;
	//delay = 0;
	rv = bcm_cosq_port_sched_get(unit, pbmp, &mode, weights, &delay);	
	if(rv)
		print_err("cos sched get failed.[%d]", rv);

	cos_qos_info.mode 	= mode;
	cos_qos_info.delay 	= delay;
	
	memcpy(cos_qos_info.weight, weights, sizeof(COS_QUEUE_MAX));
		
	rv = bcm_cosq_sched_weight_max_get(unit, mode, &weight_max);
	if(rv)
		print_err("weight max get failed.[%d]", rv);
	
	cos_qos_info.weight_max = weight_max;
	PRINT_LOG(PRINT_VAL, "weight_max=%d", cos_qos_info.weight_max);
	
	for(pri = 0; pri < COS_QUEUE_MAX; pri++)
	{
		rv = bcm_cosq_port_mapping_get(unit, phy_port, pri, &cosq);
		if(rv)
			print_err("cosq mapping get failed.[%d]", rv);

		PRINT_LOG(PRINT_VAL, "PRIO %d ==> COSQ %d", pri, cosq);
		if(cosq > 0)
			cos_qos_info.cosq[pri] = cosq;
	}

	memcpy(data, (void *)&cos_qos_info, sizeof(cos_qos_info));
	
	
#if 0
	
	for (prio = 0; prio < 8; prio++) {
		if ((r = bcm_cosq_mapping_get(unit, prio, &cosq)) < 0) {
			break;
		}
		cli_out(" 	 PRIO %d ==> COSQ %d\n", prio, cosq);
	}
	
	/* Only newer XGS3 chips support more than 8 priorities */
	for (prio = 8; prio < 16; prio++) {
		if (bcm_cosq_mapping_get(unit, prio, &cosq) < 0)
			break;
		cli_out(" 	 PRIO %d ==> COSQ %d\n", prio, cosq);
	}
	
	if (mode == BCM_COSQ_BOUNDED_DELAY) {
		cli_out("  Bounded delay: %d usec\n", delay);
	}
#endif

	return RT_OK;

}

int sw_cosq_sched_set_mode(int mode, int in_weights[])
{
    int rv = 0;
    bcm_pbmp_t pbm;
    int port, bcm_port;
    int numq;
    int weights[COS_QUEUE_MAX] = {0};
    int w_min = 0, flag = 0;
    int i;
    
    rv = bcm_cosq_config_get(0, &numq);
    if(rv != 0)
    {
        print_warn("==> rv = %d", rv);
        return rv;
    }

   for(i =0 ;i<8;i++)
     print_err("in_weights: %d %s ",in_weights[i],__func__);


    switch(mode)
    {
        case SW_QUEUE_SCHEDULE_MODE_SP:
            mode = BCM_COSQ_STRICT;
            break;
        case SW_QUEUE_SCHEDULE_MODE_WRR:
            mode = BCM_COSQ_WEIGHTED_ROUND_ROBIN;
            if(4 == numq)
            {
                for(i=0;i<4;i++)
                {
		   print_err("NUMQ 4: %d %s",__LINE__,__func__);

                    weights[i] = in_weights[i*2]+in_weights[i*2+1];

                }
             

            }
            else
            {
		print_err(" !!! NUMQ 4: %d %s",__LINE__,__func__);
                memcpy(weights, in_weights, sizeof(weights));

            }
            break;
        default:
            return ERR_PARAMETER;
    }
    BCM_PBMP_CLEAR(pbm);
	for(port = 1; port <= SYS_SW_GE_PORT_MAX; port++){
		bcm_port = geif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(pbm, bcm_port);
	}
	for(port = 1; port <= SYS_SW_XGE_PORT_MAX; port++){
		bcm_port = xgeif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(pbm, bcm_port);
	}

    rv = bcm_cosq_sched_set(0,mode, weights,0);
    if(rv != 0)
    {
        print_warn("==> SCHED ERR %d", rv);
        return rv;
    }
    
    return rv;
}


// Added by vikram
int sw_dscp_set_mode(int mode,int dscp, int dscp_map)
{
    print_err("Entering sw_dscp_set_mode : %s %d", __func__, __LINE__);

   int unit = 0, port = -1, rv=RT_OK,i,j=0,srccp[64],k=0,pri[64];
    int srccp_s, mapcp = 0, pri_m ,map,prio;

    switch (mode) {
        case SW_CMD_DSCP_MODE_SET:
            print_err("Entering SW_CMD_DSCP_MODE_SET : %s %d", __func__, __LINE__);
            Dscp_mod_en=1;
            mode = 2;
            rv=bcm_port_dscp_map_mode_set(unit, port, mode);
	  if (rv != 0) {
                   print_warn("==> dscp_mod_fail %d", rv);
                   return rv;
                  }	
            for (i = 0; i < 64; i++) {
                srccp[i] = i;
                prio = k; 
                rv = bcm_port_dscp_map_set(unit, port, srccp[i], mapcp, prio);
	      if (rv != 0) { 
                print_warn("==> DSCP_MODE_SET_ERR %d", rv);
                return rv;
               }		
		 if(j==0){
      		    if((i+1)-j ==8){
     			j=i;
     			k++;     
     			}
 		}
		else
 		{
   		if( (i-j) == 8){
     		j=i;
     		k++;   	
  		 }
     }    
            }
            break;

	 case SW_CMD_DSCP_MAP_SET:
	   if(Dscp_mod_en==1){
            srccp_s = dscp;
            pri_m = dscp_map;
            print_err("Entering SW_CMD_DSCP_MAP_SET : %d %d %s %d", srccp_s, pri_m, __func__, __LINE__);
            rv = bcm_port_dscp_map_set(unit, port, srccp_s, mapcp, pri_m);
            if (rv != 0) {
                print_warn("==> DSCP_MAP_SET_ERR %d", rv);
                return rv; 
            }
	   }
	   else{
		print_err("NOT SETTED :%d",__LINE__);
		
		}
	    break;
	
	 default:
            print_err("NOT SETTING_DSCP: %s %d", __func__, __LINE__);
	    return ERR_PARAMETER;
           	

    }
		
    return rv;  

}




//Added by vikram
int sw_dscp_show_mode(void *data)
{
   int i,mode,port_def,rv,mapcp,unit,prio;
   mapcp=0;
   prio=0;
   unit = 0;
   i = 0;
   port_def =-1;
   
  
   sw_queue_schedule_t p_scheduler; 
  
     rv = bcm_port_dscp_map_mode_get(unit, port_def, &mode);


    memset(&p_scheduler,0x00, sizeof(p_scheduler));

    if(mode == 2)
	{
	p_scheduler.mode =  SW_CMD_DSCP_MODE_SET;
         for(i=0;i<64;i++){
            rv = bcm_port_dscp_map_get(unit, port_def,i, &mapcp, &prio);

            if (rv != 0) {
                print_warn("==> DSCP_MODE_SET_ERR %d", rv);
                return rv;
               }  
              p_scheduler.cos_map.dp_arr[i] = prio ;          
            }
memcpy(data, (void *)&p_scheduler,sizeof(p_scheduler));
}            
  
     return rv;

}


int sw_queue_schedule_set_mode(sw_port_config_msg *data)
{
    int rv = 0;
    sw_queue_schedule_t *p_scheduler = data->msg;
    int weights[COS_QUEUE_MAX] = {0};
    int i;

    for(i = 0; i < COS_QUEUE_MAX; i++)
        weights[i] = p_scheduler->weight[i];

    rv = sw_cosq_sched_set_mode(p_scheduler->mode, weights);
    if(rv != 0)
    {
        print_warn("==> rv = %d", rv);
        return rv;
    }

    switch(p_scheduler->mode)
    {
        case SW_QUEUE_SCHEDULE_MODE_SP:
            g_queue_schedule.mode = p_scheduler->mode;
            memset(g_queue_schedule.weight, 0x0, sizeof(g_queue_schedule.weight));
            g_queue_schedule.valid = TRUE;
            break;
        case SW_QUEUE_SCHEDULE_MODE_WRR:
            g_queue_schedule.mode = p_scheduler->mode;
            memcpy(g_queue_schedule.weight, p_scheduler->weight, sizeof(g_queue_schedule.weight));
            g_queue_schedule.valid = TRUE;
            break;
        default:
            print_err("==> mode = %d, unknown!", p_scheduler->mode);
            return ERR_PARAMETER;
    }

    return rv;
}

//Added by vikram
int sw_dscp_mode_set(sw_port_config_msg *data)
{
    int rv = 0; 
    sw_queue_schedule_t *p_scheduler = data->msg;
 
    print_err("Entering sw_dscp_mode_set: %d ",__LINE__);

    rv = sw_dscp_set_mode(p_scheduler->mode,p_scheduler->cos_map.dscp,p_scheduler->cos_map.dscp_prio);
    if(rv != 0)
    {
        print_warn("==> rv = %d", rv);
        return rv;
    }

     print_err("==>%s P_SCHED_MODE %d",__func__, p_scheduler->mode);

    switch(p_scheduler->mode)
    {
        case SW_CMD_DSCP_MODE_SET:
	     print_err("==>%s P_SCHED_MODE %d",__func__, p_scheduler->mode);
            g_queue_schedule.mode = p_scheduler->mode;
            g_queue_schedule.valid = TRUE; 
            break;
	case SW_CMD_DSCP_MAP_SET:
	    print_err("Entering sw_dscp_mode_set: %d ",__LINE__);
	    g_queue_schedule.mode = p_scheduler->mode;	 
            g_queue_schedule.valid = TRUE;
            break;
        default:
            print_err("==> mode = %d, unknown!", p_scheduler->mode);
            return ERR_PARAMETER;
    }
  
     print_err("==>%s g_queue_schedule.mode %d",__func__, g_queue_schedule.mode);

    return rv;
}


int sw_queue_schedule_set_mode_default()
{
    int rv = 0;
    int weights[COS_QUEUE_MAX] = {0};
   
    int i;
    for (i = 0; i < COS_QUEUE_MAX; i++) {
        weights[i] = 10;
    }

    rv = sw_cosq_sched_set_mode(SW_QUEUE_SCHEDULE_MODE_WRR, weights);
    if(rv != 0)
    {
        print_warn("==> rv = %d", rv);
        return rv;
    }

    return rv;
}


int sw_queue_schedule_get_mode(void *data)
{
   
    int rv = RT_OK;
    int unit = 0;
    int mode = 0;
    int weights[COS_QUEUE_MAX] = {0};
    int delay = 0;
    int i=0;
    sw_queue_schedule_t p_scheduler;

    rv = bcm_cosq_sched_get(unit, &mode, weights, &delay);

    if(rv != 0)
    {
        print_warn("==> Second place BCM call rv = %d", rv);
        return rv;
    }

    memset(&p_scheduler, 0x00, sizeof(p_scheduler));

    p_scheduler.mode = mode ;

    memcpy(p_scheduler.weight, weights, COS_QUEUE_MAX  * sizeof(int));

    memcpy(data, (void *)&p_scheduler, sizeof(p_scheduler));

    return rv;


}


int sw_queue_schedule_get_cos_map (void * data)
{
    int rv = 0;
    int priority_array[8] = {0,1,2,3,4,5,6,7};
    sw_queue_schedule_t p_scheduler;
    int cosq_array[8]={0};
    bcm_cos_queue_t cosq;
    int i;

    for(i=0;i<8;i++)
    {
	rv = bcm_cosq_mapping_get(0,priority_array[i],&cosq);
        if(rv)
	{
             print_err("cosq mapping get failed.[%d]", rv);
	}
	     p_scheduler.cos_map.cosq[i] = cosq;
    }

   memcpy(data, (void *)&p_scheduler, sizeof(p_scheduler));

   return rv;


}
int sw_cosq_mapping_set(int in_cosq[])
{
    int rv = 0;
    int priority_array[8]={0,1,2,3,4,5,6,7};
    int cosq_array[8]={0};
    int port,bcm_port;
    int i,j;
    int numq;

    rv = bcm_cosq_config_get(0, &numq);
    if(rv != 0)
    {
        print_warn("==> rv = %d", rv);
        return rv;
    }

    if(4 == numq)
    {
        for(i=0;i<8;i++)
        {
            if(in_cosq[i] <= 1)
                cosq_array[i] = 0;
            else if(in_cosq[i] <= 3)
                cosq_array[i] = 1;
            else if(in_cosq[i] <= 5)
                cosq_array[i] = 2;
            else if(in_cosq[i] <= 7)
                cosq_array[i] = 3;
            else
                cosq_array[i] = 3;
        }
    }
    else
    {
	print_err("NUMQ 8_cos map cosq_array :%d %d %s",cosq_array, priority_array,__func__);
	
      
//Modified by vikram
	for(j=0;j++;j<8)
		print_err("IN_COSQ : %d %s",in_cosq[j], __func__);

        memcpy(cosq_array, in_cosq, sizeof(cosq_array));
    }
     for(i=0;i<8;i++)
         print_err("cosq_array: %d %s",cosq_array[i],__func__);
    
    for(i=0;i<8;i++){
	
	bcm_cosq_mapping_set(0,priority_array[i],cosq_array[i]);
	}

	if(rv != 0)
        {    
            print_warn("==> rv = %d", rv); 
            return rv;
        }   

#if 0    
    for(port = 1+SYS_PON_PORT_MAX; port <= SYS_PORT_MAX; port++)
    {
	print_err("Port loop %s",__func__);
        bcm_port = if_panel_to_sw(port);
        rv = bcm_cosq_port_mapping_multi_set(0, bcm_port, 8, priority_array,cosq_array);
        if(rv != 0)
        {
            print_warn("==> rv = %d", rv);
            return rv;
        }
    }
#endif


    return rv;
}

int sw_cosq_mapping_set_default()
{
    int rv = 0;
    int cosq_array[8] = {0,1,2,3,4,5,6,7};
    
    rv = sw_cosq_mapping_set(cosq_array);
    if(rv != 0)
    {
        print_warn("==> rv = %d", rv);
        return rv;
    }

    return rv;
}


int sw_queue_schedule_set_cos_map(sw_port_config_msg *data)
{
    int rv = 0;
    sw_queue_schedule_t *p_scheduler = data->msg;
    int priority_array[8] = {0,1,2,3,4,5,6,7};
    int cosq_array[8];
    int i;
    
    for(i = 0; i < 8; i++)
        cosq_array[i] = p_scheduler->cos_map.cosq[i];

    rv = sw_cosq_mapping_set(cosq_array);
    if(rv != 0)
    {
        print_warn("==> rv = %d", rv);
        return rv;
    }

    memcpy(g_queue_schedule.cos_map.cosq, p_scheduler->cos_map.cosq, sizeof(g_queue_schedule.cos_map.cosq));
    g_queue_schedule.cos_map.valid = TRUE;
    
    return rv;
}

int sw_queue_schedule_del(sw_port_config_msg *data)
{
    int rv = 0;
    sw_queue_schedule_t *p_scheduler = data->msg;
    int weights[COS_QUEUE_MAX] = {0};
    int i;

    rv = sw_queue_schedule_set_mode_default();
    if(rv != 0)
    {
        print_warn("==> rv = %d", rv);
        return rv;
    }
    rv = sw_cosq_mapping_set_default();
    if(rv != 0)
    {
        print_warn("==> rv = %d", rv);
        return rv;
    }

    memset(&g_queue_schedule, 0x0, sizeof(sw_queue_schedule_t));

    return rv;
}

//Added by Vikram
int sw_dscp_mode_off(sw_port_config_msg *data)
{
    int rv = 0,unit=0,port=-1,prio=0,mapcp=0,mode=0; 
    sw_queue_schedule_t *p_scheduler = data->msg;
    int i;  


    rv = bcm_port_dscp_map_mode_set(unit, port, mode);
    if(rv != 0)
    {
        print_warn("==> rv = %d", rv);
        return rv;
    }
  
   return rv;

}
//ended

int sw_queue_schedule_cos_map_del(sw_port_config_msg *data)
{
    int rv = 0;
    sw_queue_schedule_t *p_scheduler = data->msg;
    int weights[COS_QUEUE_MAX] = {0};
    int i;

    rv = sw_cosq_mapping_set_default();
    if(rv != 0)
    {
        print_warn("==> rv = %d", rv);
        return rv;
    }

    memset(&g_queue_schedule.cos_map, 0x0, sizeof(sw_cos_map_t));

    return rv;
}

int sw_queue_schedule_set(sw_port_config_msg *data)
{
    int rv = 0;

    switch(data->rsv)
    {
        case SW_CMD_QUEUE_MODE_SET:
            rv = sw_queue_schedule_set_mode(data);
            break;
        case SW_CMD_QUEUE_COS_MAP_SET:
            rv = sw_queue_schedule_set_cos_map(data);
            break;
        case SW_CMD_QUEUE_MODE_DEL:
            rv = sw_queue_schedule_del(data);
            break;
        case SW_CMD_QUEUE_MODE_COS_MAP_DEL:
            rv = sw_queue_schedule_cos_map_del(data);
            break;
	case SW_CMD_DSCP_SET:
	    rv = sw_dscp_mode_set(data);
	    break;
        case SW_CMD_QUEUE_DSCP_OFF:
            rv= sw_dscp_mode_off(data);
            break;
        default:
            return ERR_PARAMETER;
    }

    return rv;
}

int sw_queue_schedule_get(sw_port_config_msg *data)
{
    int rv = 0;


    switch(data->rsv)
    {
            case SW_CMD_QUEUE_MODE_GET:
            rv = sw_queue_schedule_get_mode(data->msg);
            break;

            case SW_CMD_QUEUE_COS_MAP_GET:
            rv = sw_queue_schedule_get_cos_map(data->msg); 
            break;


    }

    return rv;
}

vlan_translation_entry* get_vlan_translation_db(int *count) {
    if (count) {
        *count = ACTIVE_TRANSLATION_COUNT;
    }
    return vlan_translation_db;
}

int sw_adaptor_vlan_translate(vlan_translate_msg *msg)
{    
	int u_vlan = 0; 
    int c_vlan = 0; 
    int s_vlan = 0; 

    int rv = 0;
    int ingress_rv = 0; 
    int egress_rv = 0;
    
    int unit = 0;
    bcm_gport_t gport = 0;
    BCM_GPORT_LOCAL_SET(gport, msg->port);

    int range_size = 0;
    int i = 0;                                                                  
    int j = 0;

    if((msg->u_vlan_end - msg->u_vlan_start) != (msg->c_vlan_end - msg->c_vlan_start)){
       print_debug("u-vlan and c-vlan range length is not equal");
       return RT_ERR;
    }

    range_size = msg->u_vlan_end - msg->u_vlan_start;
    for(i = 0; i <= range_size; i++){
       u_vlan = msg->u_vlan_start + i;
       c_vlan = msg->c_vlan_start + i;
       s_vlan = msg->s_vlan;

       for(j = 0; j < ACTIVE_TRANSLATION_COUNT; j++){
          if(vlan_translation_db[j].u_vlan == u_vlan || 
            (vlan_translation_db[j].c_vlan == c_vlan && vlan_translation_db[j].s_vlan == s_vlan)){
             print_debug("one or more vlans already in use"); 
             return RT_ERR_ENTRY_EXIST;
          }
       }

       bcm_vlan_action_set_t action;
       bcm_vlan_action_set_t_init(&action);
       action.dt_outer = bcmVlanActionReplace;
       action.dt_inner = bcmVlanActionDelete;
       action.new_outer_vlan = u_vlan;
        
       ingress_rv = bcm_vlan_translate_action_add(unit, gport, bcmVlanTranslateKeyPortDouble, msg->s_vlan, c_vlan, &action);
       
       print_debug("Ingress: port=%d, s_vlan=%d, c_vlan=%d, rv=%d (%s)\n",
                   msg->port, msg->s_vlan, c_vlan, ingress_rv, bcm_errmsg(ingress_rv));

        if (ingress_rv != BCM_E_NONE) {
            print_err("Ingress translation failed for u_vlan = %d", u_vlan);
            return RT_ERR;
        }

        bcm_vlan_action_set_t_init(&action);
        action.ot_outer = bcmVlanActionReplace;
        action.ot_inner = bcmVlanActionAdd;
        action.new_outer_vlan = s_vlan;
        action.new_inner_vlan = c_vlan;        

        egress_rv = bcm_vlan_translate_egress_action_add(unit, msg->port, u_vlan, 0, &action);

        print_debug("port=%d, c_vlan=%d, rv=%d (%s)\n",
                    msg->port, c_vlan, egress_rv, bcm_errmsg(egress_rv));

        if(egress_rv != BCM_E_NONE){
           print_err("Egress translation failed for u_vlan=%d\n", u_vlan);
           bcm_vlan_translate_action_delete(unit, gport, bcmVlanTranslateKeyPortDouble, s_vlan, c_vlan);
           return RT_ERR;
        }

        if(ACTIVE_TRANSLATION_COUNT >= MAX_TRANSLATION_ENTRIES){
           print_debug("Max vlan translation entries limit reached");
           return RT_ERR;
        }

        vlan_translation_db[ACTIVE_TRANSLATION_COUNT] = (vlan_translation_entry){
            .port = msg->port,
            .u_vlan = u_vlan,
            .c_vlan = c_vlan,
            .s_vlan = msg->s_vlan
        };
        ACTIVE_TRANSLATION_COUNT++;
    }

    return RT_OK;
}

int sw_adaptor_vlan_translate_delete(vlan_translate_msg *msg)
{
    int u_vlan = 0;                                                             
    int c_vlan = 0;

    int rv = 0;                                                                 
    int ingress_rv = 0;                                                         
    int egress_rv = 0; 
    
    int new_index = 0; 
	int range_size = 0; 
    int entry_deleted = 0;
    int found_entries = 0; 

    int unit = 0;
    bcm_gport_t gport = 0;
    BCM_GPORT_LOCAL_SET(gport, msg->port);

    int i = 0;                                                                  
    int j = 0; 

    range_size = msg->u_vlan_end - msg->u_vlan_start;
    if(msg->u_vlan_start > msg->u_vlan_end || msg->c_vlan_start > msg->c_vlan_end ||
       range_size != (msg->c_vlan_end - msg->c_vlan_start)){
       print_debug("u-vlan and c-vlan range is not proper");
       return RT_ERR;
    }

    for(i = 0; i <= range_size; i++){
       u_vlan = msg->u_vlan_start + i;
       c_vlan = msg->c_vlan_start + i;
       entry_deleted = 0;

       for(j = 0; j < ACTIVE_TRANSLATION_COUNT; j++){
           if(vlan_translation_db[j].port == msg->port && vlan_translation_db[j].u_vlan == u_vlan &&
              vlan_translation_db[j].c_vlan == c_vlan && vlan_translation_db[j].s_vlan == msg->s_vlan){
              ingress_rv = bcm_vlan_translate_action_delete(unit, gport, bcmVlanTranslateKeyPortDouble, msg->s_vlan, c_vlan);
              print_debug("Ingress delete: rv=%d (%s)\n", ingress_rv, bcm_errmsg(ingress_rv));
              egress_rv = bcm_vlan_translate_egress_action_delete(unit, msg->port, u_vlan, 0);
              print_debug("Egress delete: rv=%d (%s)\n", egress_rv, bcm_errmsg(egress_rv));
              memset(&vlan_translation_db[j], 0, sizeof(vlan_translation_entry));
              found_entries++;
              entry_deleted = 1;
              break;
           }
       }

       if(!entry_deleted){
          print_debug("No entry for u_vlan=%d on port=%d\n", u_vlan, msg->port);
       }
    }

    if(found_entries > 0){
       new_index = 0;
       for(i = 0; i < ACTIVE_TRANSLATION_COUNT; i++){
          if(vlan_translation_db[i].port != 0){  
             if(i != new_index){
                vlan_translation_db[new_index] = vlan_translation_db[i];
                memset(&vlan_translation_db[i], 0, sizeof(vlan_translation_entry));
             }
             new_index++;
          }
       }
       ACTIVE_TRANSLATION_COUNT = new_index;
    }

    return found_entries ? RT_OK : RT_ERR_ENTRY_NOT_FOUND;
}

int handle_get_translation_db(int resp_mod, int cmd) {
    ipc_t rc;
    int count;
    vlan_translation_entry *db = get_vlan_translation_db(&count);
    return ipc_ack(resp_mod, cmd, 
                  (u8_t *)db,
                  count * sizeof(vlan_translation_entry),
                  &rc);
}

#if 0 /* For Future Work on Inner TPID */
int sw_adaptor_port_tpid_inner_handler(tpid_msg *msg)
{
    int unit = 0;
    int rv = 0;
    rv = bcm_port_inner_tpid_set(unit, msg->port, msg->tpid_inner);
    print_debug("BCM API returned: %d (%s)", rv, bcm_errmsg(rv));
    return rv;
}
#endif

int sw_adaptor_port_tpid_outer_handler(tpid_msg *msg)
{
    int unit = 0;
    int rv = 0;
    rv = bcm_port_tpid_set(unit, msg->port, msg->tpid_outer);
    print_debug("BCM API returned: %d (%s)", rv, bcm_errmsg(rv));
    return rv;
}

int sw_port_tpid_get(int port, u8_t *data)
{
    tpid_msg *tpid = (tpid_msg *)data;
    int unit = 0;
    int rv;
    
    if ((rv = bcm_port_tpid_get(unit, port, &tpid->tpid_outer)) != BCM_E_NONE) {
        print_err("Port %d: Outer TPID get failed: %s", 
                port, bcm_errmsg(rv));
        return RT_ERR;
    }
    
    if ((rv = bcm_port_inner_tpid_get(unit, port, &tpid->tpid_inner)) != BCM_E_NONE) {
        print_err("Port %d: Inner TPID get failed: %s", 
                port, bcm_errmsg(rv));
        return RT_ERR;
    }
    
    tpid->port = port; 
    
    return RT_OK;
}
int vlan_translate_uvlan_svlan(sw_port_config_msg *msg)
{   
   int u_vlan = 0;
   int c_vlan = 0;
   int s_vlan = 0;
   
   int rv = 0;
   int ingress_rv = 0;
   int egress_rv = 0;

   int unit = 0;  
   bcm_gport_t gport = 0;
   vlan_translate_msg *trans_msg = msg->msg;
   BCM_GPORT_LOCAL_SET(gport, trans_msg->port);
   
   int range_size = 0;
   int i;                                                                       
   int j;

   range_size = trans_msg->u_vlan_end - trans_msg->u_vlan_start;
   for(i = 0; i <= range_size; i++){              
      u_vlan = trans_msg->u_vlan_start + i;                                                                                  
      s_vlan = trans_msg->s_vlan + i;                                                   
                                                                          
      for(j = 0; j < ACTIVE_TRANSLATION_COUNT; j++){                        
         if(vlan_translation_db[j].u_vlan == u_vlan ||                      
            (vlan_translation_db[j].c_vlan == c_vlan && vlan_translation_db[j].s_vlan == s_vlan)){ 
            print_debug("The given vlan translation entry already exists");       
            return RT_ERR_ENTRY_EXIST;                                      
         }                                                                   
      }                                                                       
                                                                               
      bcm_vlan_action_set_t tagAction;                                             
      bcm_vlan_action_set_t_init(&tagAction);                                      
      tagAction.ot_outer=bcmVlanActionReplace;                                     
      tagAction.new_outer_vlan=u_vlan;                                                                           
      ingress_rv = bcm_vlan_translate_action_add(unit,gport, bcmVlanTranslateKeyPortOuter,s_vlan, 0, &tagAction);
      print_debug("Ingress: port=%d, s_vlan=%d, c_vlan=%d, rv=%d (%s)",         
                  trans_msg->port, trans_msg->s_vlan, c_vlan, ingress_rv, bcm_errmsg(ingress_rv));
                                                                                
      if(ingress_rv != BCM_E_NONE){                                         
         print_debug("Ingress translation failed for u_vlan=%d\n", u_vlan);
         return RT_ERR;                                                      
      }                                                                       
                                                                               
      bcm_vlan_action_set_t_init(&tagAction);                                      
      tagAction.ot_outer=bcmVlanActionReplace;                                     
      tagAction.new_outer_vlan=s_vlan;                                                                                     
      egress_rv = bcm_vlan_translate_egress_action_add(unit,trans_msg->port,u_vlan, 0, &tagAction);
      print_debug("Egress: port=%d, s_vlan=%d, rv=%d (%s)\n",                 
                  trans_msg->port, s_vlan, egress_rv, bcm_errmsg(egress_rv));             
                                                                              
      if(egress_rv != BCM_E_NONE){                                          
         print_debug("Egress translation failed for u_vlan=%d\n", u_vlan);
         bcm_vlan_translate_action_delete(unit, gport, bcmVlanTranslateKeyPortOuter, s_vlan, 0);          
         return RT_ERR;                                                      
      }                                                                       
                                                                                
      if(ACTIVE_TRANSLATION_COUNT >= MAX_TRANSLATION_ENTRIES){ 
         print_debug("Max vlan translation entries limit reached");             
         return RT_ERR;                                                      
      }                                                                       
                                                                                
      vlan_translation_db[ACTIVE_TRANSLATION_COUNT] = (vlan_translation_entry){
         .port = trans_msg->port,                                                  
         .u_vlan = u_vlan,                                                   
         .c_vlan = c_vlan,                                                   
         .s_vlan = s_vlan                                               
      };                                                                      
      ACTIVE_TRANSLATION_COUNT++;                                             
   } 

   return rv;
}
 
int vlan_translate_uvlan_svlan_delete(sw_port_config_msg *msg)
{
   int u_vlan = 0; 
   int c_vlan = 0;                                                                 
   int s_vlan = 0;

   int rv = 0; 
   int ingress_rv = 0;                                                          
   int egress_rv = 0;

   int unit = 0; 
   vlan_translate_msg *trans_msg = msg->msg;
   bcm_gport_t gport = 0;                                                           
   BCM_GPORT_LOCAL_SET(gport, trans_msg->port);

   int range_size = 0;                                                              
   int found_entries = 0;                                                           
   int new_index = 0;                                                               
   int entry_deleted = 0;
   int i = 0;                                                                   
   int j = 0;

   s_vlan=trans_msg->s_vlan;
   range_size = trans_msg->u_vlan_end - trans_msg->u_vlan_start;                           
   if(trans_msg->u_vlan_start > trans_msg->u_vlan_end || trans_msg->s_vlan > trans_msg->s_vlan_end ||                                  
      range_size != (trans_msg->s_vlan_end - trans_msg->s_vlan)){   
      print_debug("vlan range format is not proper");               
      return RT_ERR;                                                          
   }              
   
   for(i = 0; i <= range_size; i++){                                         
      u_vlan = trans_msg->u_vlan_start + i;                                         
      s_vlan = trans_msg->s_vlan + i;                                         
      entry_deleted = 0;                                                      
                                                                                
        for(j = 0; j < ACTIVE_TRANSLATION_COUNT; j++){                        
           if(vlan_translation_db[j].port == trans_msg->port && vlan_translation_db[j].u_vlan == u_vlan &&                      
              vlan_translation_db[j].c_vlan == c_vlan && vlan_translation_db[j].s_vlan == s_vlan){                                                                                  
              ingress_rv = bcm_vlan_translate_action_delete(unit, gport, bcmVlanTranslateKeyPortOuter, s_vlan, c_vlan);        
              print_debug("Ingress delete: rv=%d (%s)", ingress_rv, bcm_errmsg(ingress_rv));                                                          
              egress_rv = bcm_vlan_translate_egress_action_delete(unit, trans_msg->port, u_vlan, 0);
              print_debug("Egress delete: rv=%d (%s)", egress_rv, bcm_errmsg(egress_rv));                        
              memset(&vlan_translation_db[j], 0, sizeof(vlan_translation_entry));
              found_entries++;                                                
              entry_deleted = 1;                                              
              break;                                                          
           }                                                                   
        }                                                                       
        if(!entry_deleted){                                                   
           print_debug("The given vlan translation entry is not present");                                           
        }                                                                       
   }

   if(found_entries > 0){
      new_index = 0;
      for(i = 0; i < ACTIVE_TRANSLATION_COUNT; i++){
         if(vlan_translation_db[i].port != 0){  
            if(i != new_index){
               vlan_translation_db[new_index] = vlan_translation_db[i];
               memset(&vlan_translation_db[i], 0, sizeof(vlan_translation_entry));
            }
            new_index++;
         }
      }
      ACTIVE_TRANSLATION_COUNT = new_index;
   }

   return found_entries ? RT_OK : RT_ERR_ENTRY_NOT_FOUND;
}
 
ipc_t sw_port_adaptor_cmd(int resp_mod, int cmd, char *data, int len)
{
	sw_port_config_msg *port_msg = NULL;
	sw_mirror_cfg *mirror_cfg = NULL;
	u32_t  port_id = 0;
	ipc_t rc = IPC_OK;
	oltport pbm;
	u8_t buf[256];
            sw_port_attr *attr = NULL;
            int rv;

	switch_mng *vt = NULL;
	int shmid = 0;

	clear_oltport(pbm);
	memset(buf, 0x00, sizeof(buf));
	port_msg = (sw_port_config_msg *)data;
	// print_debug("action=%d",port_msg->action);
	switch(port_msg->action){
		case CMD_SWITCH_PORT_ATTR_GET:
		    rc = sw_port_adaptor_get_attr(port_msg->pbmp, port_msg->msg, port_msg->port_id);
		    if(rc){
	        print_err("[adaptor] get port state failed.%s", format_panel_tagport(buf, port_msg->pbmp, pbm));
		    }
		    ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
		    rc = RT_HAS_SEND_ACK;
		    break;
		case CMD_SWITCH_LACP_PORT_ATTR_GET:
		    rc = sw_lacp_port_adaptor_get_attr(port_msg->msg, port_msg->port_id);
		    if(rc){
	        print_err("[adaptor] get port state failed.%s");
		    }
            rv = if_sw_to_panel(port_msg->port_id);
            attr = (sw_port_attr *)port_msg->msg;
print_debug("phy_port_id %d port_status %d link_status %d sw_port %d",port_msg->port_id,attr[rv].state,attr[rv].link_status,rv);

		    ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
		    rc = RT_HAS_SEND_ACK;
		    break;
		case CMD_SWITCH_PORT_ATTR_SET:
		    rc = sw_port_adaptor_set_attr(port_msg->pbmp, port_msg->msg, port_msg->port_id);
		    break;
		case CMD_SWITCH_PORT_STORM_CTRL_SET:
		    rc = sw_port_storm_contorl_set(port_msg->pbmp, port_msg->msg);
		    break;
		case CMD_SWITCH_PORT_STORM_CTRL_GET:
		    rc = sw_port_storm_contorl_get(port_msg->pbmp, port_msg->msg);
		    ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
		    rc = RT_HAS_SEND_ACK;
		    break;
                case CMD_SWITCH_PORT_STORM_CTRL_GET_ALL:
                    rc = sw_port_storm_contorl_get_all(&port_msg);
                    break;
		case CMD_SWITCH_PORT_PVID_SET:
		    rc = sw_port_pvid_set(port_msg->pbmp, port_msg->rsv);
		    break;
		case CMD_SWITCH_PORT_PVID_GET:						
		    rc = sw_port_pvid_get(port_msg->pbmp, port_msg->port_id, &port_msg->rsv);	        
		    ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
		    rc = RT_HAS_SEND_ACK;
		    break;
		case CMD_SWITCH_PORT_VLAN_CFG_GET:	
		    rc = sw_port_vlan_cfg_get(port_msg->pbmp, port_msg->msg);
		    ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
		    rc = RT_HAS_SEND_ACK;
		    break;
		case CMD_SWITCH_PORT_VLAN_TYPE_SET:
		    rc = sw_port_vlan_type_set(port_msg->pbmp, port_msg->rsv);
		    break;
		case CMD_SWITCH_PORT_MIRROR_GET:
			port_id = port_msg->port_id;
			port_msg->type 	= g_switch_data.port_tab[port_id-1].mirror.type;
			port_msg->rsv	= g_switch_data.port_tab[port_id-1].mirror.dst;
			PRINT_LOG(PRINT_VAL, "type=%d", g_switch_data.port_tab[port_id-1].mirror.type);
			ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);			
			rc = RT_HAS_SEND_ACK;
		    break;
		case CMD_SWITCH_PORT_MIRROR_SET:
		    rc = sw_port_mirror_set(port_msg->msg);
		    break;
		case CMD_SWITCH_PORT_MIRROR_DEL:
		    rc = sw_port_mirror_del(port_msg->msg);
		    break;
		case CMD_SWITCH_PORT_STAT_GET:
			rc = sw_port_counters_get(port_msg->msg, port_msg->port_id, &port_msg->rsv);			
			ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
        case CMD_SWITCH_INOCTET_OUTOCTET_GET:
            rc = sw_port_inoctet_outoctet_get(port_msg->msg);
            ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
            rc = RT_HAS_SEND_ACK;
            break;
		case CMD_SWITCH_PORT_STAT_CLEAR:
			rc = sw_port_counters_clear(port_msg->port_id);			
			break;
		case CMD_SWITCH_PORT_RATE_EGRESS_GET:
			//rc = sw_port_rate_limit_egress_get(port_msg->pbmp, port_msg->port_id, port_msg->rsv);
			port_msg->type	= g_switch_data.port_tab[port_msg->port_id-1].rate[SW_RATE_TYPE_EGRESS].type;
			port_msg->rsv	= g_switch_data.port_tab[port_msg->port_id-1].rate[SW_RATE_TYPE_EGRESS].kbits_sec;
			ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
                case CMD_SWITCH_PORT_RATE_EGRESS_GET_ALL:
                        rc = sw_port_rate_limit_egress_get_all(&port_msg);
                        break;
		case CMD_SWITCH_PORT_RATE_EGRESS_SET:			
			rc = sw_port_rate_egress_set(port_msg->pbmp, port_msg->port_id, port_msg->rsv);				
			break;
		case CMD_SWITCH_PORT_RATE_INGRESS_GET:
			//rc = sw_port_rate_limit_ingress_get(port_msg->pbmp, port_msg->port_id, port_msg->rsv);			
			port_msg->type	= g_switch_data.port_tab[port_msg->port_id-1].rate[SW_RATE_TYPE_INGRESS].type;
			port_msg->rsv 	= g_switch_data.port_tab[port_msg->port_id-1].rate[SW_RATE_TYPE_INGRESS].kbits_sec;
			ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
                case CMD_SWITCH_PORT_RATE_INGRESS_GET_ALL:
                        rc = sw_port_rate_limit_ingress_get_all(&port_msg);
                        break;
		case CMD_SWITCH_PORT_RATE_INGRESS_SET:			
			rc = sw_port_rate_ingress_set(port_msg->pbmp, port_msg->port_id, port_msg->rsv);			
			break;
		case CMD_SWITCH_PORT_RATE_LIMIT_GET:
			//ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
			//rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_PORT_RATE_LIMIT_ALL_DEL:
			rc = sw_port_rate_limit_all_del(port_msg->pbmp, port_msg->port_id);				
			break;
		case CMD_SWITCH_PORT_VLAN_MEMBER_GET:
			rc = sw_port_vlan_member_get(port_msg->pbmp, port_msg->port_id, &port_msg->rsv);			
			ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
        case CMD_SWITCH_PORT_VLAN_TAG_SET:
            rc = sw_port_vlan_tag_set((void *)data);
			ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;            
            break;
        case CMD_SWITCH_PORT_VLAN_UNTAG_SET:
            rc = sw_port_vlan_untag_set((void *)data);
			ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;             
            break;
        case CMD_SWITCH_PORT_VLAN_TAG_DEL:
            rc = sw_port_vlan_tag_del((void *)data);
			ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
			rc = RT_HAS_SEND_ACK; 
            break;
        case CMD_SWITCH_PORT_VLAN_UNTAG_DEL:
            rc = sw_port_vlan_untag_del((void *)data);
			ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;            
            break;
		case CMD_SWITCH_PORT_ATTR_SHOW:	
			vt = (port_mng *)get_share_memory(&shmid, (key_t)KEY_GET_PORT_ATTR_ALL, SYS_PORT_MAX*sizeof(port_mng));
			memcpy(vt, g_switch_data.port_tab, SYS_PORT_MAX*sizeof(port_mng));
			share_memory_remove(vt);
			ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_PORT_COS_PRI_QUEUE_MAP_SET:
			rc = sw_cos_pri_queue_map_set(port_msg->port_id, port_msg->mapPriority, port_msg->rsv, port_msg->type);
			break;
		case CMD_SWITCH_PORT_COS_SCHED_WEIGHT_PER_QUEUE_SET:
			rc = sw_cos_sched_weight_per_queue_set(port_msg->port_id, port_msg->mapPriority, port_msg->rsv, port_msg->type);		
			break;
		case CMD_SWITCH_PORT_COS_SCHED_MODE_SET:
			rc = sw_cos_sched_mode_set(port_msg->port_id, port_msg->type);
			break;
		case CMD_SWITCH_PORT_COS_SHOW:		
			rc = sw_cos_port_show(port_msg->port_id, port_msg->type, port_msg->msg);
			ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_DSCP_MODE_SHOW:
			rc = sw_dscp_show_mode(port_msg->msg);
                        ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
                        rc = RT_HAS_SEND_ACK;
                        break;

		case CMD_SWITCH_QUEUE_SCHEDULE_SET:
			rc = sw_queue_schedule_set(port_msg);
			break;
		case CMD_SWITCH_QUEUE_SCHEDULE_GET:		
			rc = sw_queue_schedule_get(port_msg);
			ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
        case CMD_SWITCH_TRANSLATE_VLAN:{
            vlan_translate_msg *trans_msg = (vlan_translate_msg *)port_msg->msg;
            return sw_adaptor_vlan_translate(trans_msg);
        }
        case CMD_SWITCH_TRANSLATE_VLAN_DELETE:{
            vlan_translate_msg *trans_msg = (vlan_translate_msg *)port_msg->msg;
            return sw_adaptor_vlan_translate_delete(trans_msg);
        }
        case CMD_SWITCH_GET_VLAN_TRANSLATION_DB:
            return handle_get_translation_db(resp_mod, cmd);
        case CMD_SWITCH_SET_OUTER_TPID:{
            tpid_msg *m = (tpid_msg *)port_msg->msg;
            return sw_adaptor_port_tpid_outer_handler(m);
        }
#if 0  /* For Future Work of Inner TPID */
        case CMD_SWITCH_SET_INNER_TPID:{
            tpid_msg *m = (tpid_msg *)port_msg->msg;
            return sw_adaptor_port_tpid_inner_handler(m);
        }
#endif
        case CMD_SWITCH_GET_TPID:{
            rc = sw_port_tpid_get(port_msg->port_id, port_msg->msg);
            ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
            rc = RT_HAS_SEND_ACK;     
            break;
        }
        case CMD_SWITCH_TRANSLATE_UVLAN_SVLAN:
	        rc = vlan_translate_uvlan_svlan(port_msg);
	        break;
        case CMD_SWITCH_TRANSLATE_UVLAN_SVLAN_DELETE:
	        rc = vlan_translate_uvlan_svlan_delete(port_msg);
	        break;
        
	default:
	    print_debug("unknown command, %d\n", port_msg->action);
	    break;
    }
    return rc;
}



/* Added by Anthony@20190319 for OLT license */
ipc_t sw_license_set_all_ge_xge_state(int state)
{
	ipc_t rv=0;
	int unit=0;
	bcm_port_t phy_port_id;
	bcm_port_t port_id = 1;

	//print_debug("g_sw_license_expired=%d,set all port state to %s",g_sw_license_expired,state?"enable":"disable");
	for(port_id=SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MIN; port_id<=SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MAX; port_id++){    
		phy_port_id = if_panel_to_sw(port_id); 
		//print_debug("port_id=%d,phy_port_id=%d,state=%d",port_id,phy_port_id,state);
		rv = bcm_port_enable_set(unit, phy_port_id, state);
		if(rv){
			print_err("port stat set enable failed.", bcm_errmsg(rv));
			//return RT_ERR;
		}
    }

	return rv;
}

void fetch_port_stat_value(int port,  int type, uint64 *VAL) {

	int unit = 0;
	int rv = 0;

	uint64 val;	
	rv = bcm_stat_get(unit, port, type, &val);
	if (rv) {
		PRINT_LOG(PRINT_VAL, "Error: bcm get port stat failed.");
		return RT_ERR;
	}
	*VAL = val;
	return 0;

}

void print_port_stat_data(FILE *outfile, const char *port, uint64 values[MAX_FIELDS]) {
	int i;
	char line[512];
	sprintf(line, "%6s: ", port);
	uint64 empty_stat_field = 0;	//empty_stat_field refers to the field to be set as 0.

	sprintf(line + strlen(line), "%llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu", values[0], values[1],values[4],values[3],empty_stat_field,empty_stat_field,values[5],values[2],values[6],values[7],values[10],values[9],empty_stat_field,values[11],empty_stat_field,empty_stat_field);

	strcat(line, "\n");
	fprintf(outfile, "%s", line);
}

int get_port_statistic(void *data)
{
	FILE *outfile = fopen("/tmp/usr/app/port_stat", "w");
	if (outfile == NULL) {
		printf("Failed to open file [%S:%d]\r\n",__func__,__LINE__);
		return 1;
	}
	int phy_port_id = 0 ;
	while(1)
	{
		int i,j;	
		for (i = 1; i <= SYS_PORT_MAX; ++i) {
			uint64 values[MAX_FIELDS]={0};
			phy_port_id = if_panel_to_sw(i);
			for (j = 0; j < (MAX_FIELDS-1); j++) {
				if(j>=0 && j<=10)
				{
					fetch_port_stat_value(phy_port_id , j, &values[j]);
				}
			}
			fetch_port_stat_value(phy_port_id , 38, &values[11]);	//38 enum number meant for 'EtherStatsCollisions'	

			print_port_stat_data(outfile, port[i-1], values);
		}
		fclose(outfile);
		sleep(20); 	// Container Updating  every 20 seconds once.
		outfile = fopen("/tmp/usr/app/port_stat", "w");
		if (outfile == NULL) {
			printf("Error opening file for port_stat [%s:%d]\r\n",__func__,__LINE__);
			return 1;
		}
	}
	pthread_exit(0);
	return 0;
}

void sw_port_statistic_init(void)
{
	util_thread_mgmt * port_Statistic_thread;

	port_Statistic_thread = (util_thread_mgmt *)util_thread_create(
			get_port_statistic, " port_Statistic thread", 50);
	return;
}
