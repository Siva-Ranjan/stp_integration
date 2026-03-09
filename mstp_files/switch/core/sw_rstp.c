/*
 * FileName:         -sw_rstp.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           King Zhu,  Date: 2018-03-20
 * 
 */

#include <app_types.h>
#include <ipc_global.h>
#include <app_global.h>
#include <thread_util.h>
#include <port_parse.h>
#include <time_stamp.h>
#include <log.h>

#include <shared/port.h>
#include <bcm/types.h>
#include <bcm/l2.h>
#include <bcm/stg.h>
#include <bcm/pkt.h>

#include <sw_rstp.h>
#include <switch.h>
#include <mstp/mstp.h>

#include <sw_lacp.h>
#include <sw_link_aggregation.h>
#include <db_api.h>
#include <err.h>
#include <stdbool.h>

#ifdef USER_DEBUG
#define RSTP_DEBUG
#else
#define RSTP_DEBUG
#endif

bool is_trunk_exist(int tid);
int least_member_of_trunk(int tid);
bool is_port_a_member_of_trunk(int port);
extern switch_mng g_switch_data;
int g_rstp_sock=0;

struct llc_header
{
    __u8 dest_addr[ETH_ALEN];
    __u8 src_addr[ETH_ALEN];
    __be16 len8023;
    __u8 d_sap;
    __u8 s_sap;
    __u8 llc_ctrl;
} __attribute__((packed));

int trunk_member_port_set(int tid,SW_PORT_STP_STATE_t stp_state);
int get_trunk_id_by_phy_index(int port);
bool is_trunk_ports_active(int tid);

void sw_rstp_stupid_hub_set(olt_bool flag)
{
    g_switch_data.rstp.stupid_hub_flag = flag;
}

olt_bool sw_mstp_state_enable_get()
{
    return g_switch_data.mstp.mstp_enable_flag;
}

olt_bool sw_rstp_stupid_hub_get()
{
    return g_switch_data.rstp.stupid_hub_flag;
}

olt_bool sw_rstp_state_enable_get()
{
    return g_switch_data.rstp.rstp_enable_flag;
}

olt_bool sw_rstp_init_flag()
{
    return g_switch_data.rstp.rstp_init;
}

void sw_rstp_init_flag_true_set()
{
    g_switch_data.rstp.rstp_init = TRUE;
}

int sw_mstp_check_port_state_change(void)
{
    printf("Entering func: %s, line: %d\n", __func__, __LINE__);
    u32_t mstp_link_state;
    int i, mstp_changed, rt;

    rt = sw_get_ge_link_status(&mstp_link_state);
    
    //RSTP_DEBUG("Message: rstp_link_state is 0x%08x,save is 0x%08x\n", rstp_link_state,g_switch_data.rstp.rstp_states_save);
    
    mstp_changed = g_switch_data.mstp.mstp_states_save ^ mstp_link_state;
    
    //RSTP_DEBUG("Message: rstp_changed is 0x%08x\n", rstp_changed);
    
    ForeachUplinkId(i)
    {
        if(mstp_changed & (1<<(i-1))) //link changed
        {
            if(mstp_link_state & (1<<(i-1))) //link up
            {
                //RSTP_DEBUG ("connected port p%02d\n", i);
                  BitmapSetBit(&g_switch_data.mstp.enable_ports, i-1);
                  //STP_IN_enable_port (i + 1, TRUE);    
                  //STP_IN_enable_port (i, TRUE);
            }    
            else //link down
            {
                //RSTP_DEBUG ("disconnected port p%02d\n",  i);
                 BitmapClearBit(&g_switch_data.mstp.enable_ports, i-1);
                  //STP_IN_enable_port (i + 1, FALSE); 
                  //STP_IN_enable_port (i, FALSE);
            }    
        }    
    }    
       g_switch_data.mstp.mstp_states_save = mstp_link_state;
       return 0;
  }

/**************************************************************************
 * FUNCTION NAME : bridge_init 
 **************************************************************************
 * DESCRIPTION   :
 * init all configur of bridge and state machines
 ***************************************************************************/
int sw_rstp_bridge_init (int prority, int hello, int delay, int max)
{
	BITMAP_T  rstp_ports;
	UID_STP_CFG_T uid_cfg;
	UID_STP_PORT_CFG_T uid_pcfg;
	int  iii, i, number;
	mac_addr mac;
	FILE * fp;
	char * pt, *ptr;
	char cmd[32];

    //RSTP_DEBUG("%s %d prority=%d hello=%d delay=%d max=%d\n", __func__, __LINE__
    //    , prority, hello, delay, max);
    memset(&mac, 0x00, sizeof(MAC_ADDR_SIZE));
    uid_cfg.bridge_priority = prority;
    uid_cfg.hello_time = hello;
    uid_cfg.forward_delay = delay;    
    uid_cfg.max_age = max;
    
      STP_IN_init (SYS_UPLINK_PORT_MAX+LACP_TRUNK_MAX);
      BitmapClear(&g_switch_data.rstp.enable_ports);
      BitmapClear(&rstp_ports);
    number = SYS_UPLINK_PORT_MAX+LACP_TRUNK_MAX;
      for (iii = 1; iii <= number; iii++) {
        BitmapSetBit(&rstp_ports, iii - 1);
      }

      uid_cfg.field_mask = (BR_CFG_STATE | BR_CFG_PRIO | BR_CFG_AGE | BR_CFG_HELLO | BR_CFG_DELAY);
      uid_cfg.stp_enabled = STP_ENABLED;
      //uid_cfg.stp_enabled = STP_DISABLED;
      memcpy(&mac, &g_switch_data.bcm0, MAC_ADDR_SIZE);
      snprintf (uid_cfg.vlan_name, RSTP_NAME_LEN - 1, "B%02x%02x%02x%02x%02x%02x"
        , mac.addr[0], mac.addr[1], mac.addr[2]
        , mac.addr[3], mac.addr[4] ,mac.addr[5]);

      iii = STP_IN_stpm_set_cfg (0, &rstp_ports, &uid_cfg);
      if (STP_OK != iii) {
        print_err ("FATAL: can't enable:%s\n",
               STP_IN_get_error_explanation (iii));
        return (-1);
      }

    i = 0;
    strcpy(cmd, "200000:128:2:0:0");
    while(i < number)
    {

        BitmapClear(&uid_pcfg.port_bmp); 
        uid_pcfg.field_mask = (PT_CFG_COST | PT_CFG_PRIO | PT_CFG_P2P | PT_CFG_EDGE | PT_CFG_NON_STP);        
        BitmapSetBit(&uid_pcfg.port_bmp, i);
        RSTP_DEBUG("%s %d\n", __func__, __LINE__);

        if(i<SYS_SW_GE_PORT_MAX)
        {
                uid_pcfg.admin_port_path_cost = 20000;
        }
        else if(i<SYS_UPLINK_PORT_MAX)
        {
                uid_pcfg.admin_port_path_cost = 2000;
        }
	else{
		uid_pcfg.admin_port_path_cost = 200;

	}

        RSTP_DEBUG("%s %d %d\n", __func__, __LINE__, uid_pcfg.admin_port_path_cost);
        uid_pcfg.port_priority = 128;
        RSTP_DEBUG("%s %d %d\n", __func__, __LINE__, uid_pcfg.port_priority);
        uid_pcfg.admin_point2point = 2;
        RSTP_DEBUG("%s %d %d\n", __func__, __LINE__, uid_pcfg.admin_point2point);
        uid_pcfg.admin_edge = 0;
        RSTP_DEBUG("%s %d %d\n", __func__, __LINE__, uid_pcfg.admin_edge);
        uid_pcfg.admin_non_stp = 0;
        RSTP_DEBUG("%s %d %d\n", __func__, __LINE__, uid_pcfg.admin_non_stp);
    
        STP_IN_set_port_cfg (0, &uid_pcfg);    
           
        i++;
    }

      return 0;
}

static int sw_rstp_port_cfg_value_set (int port_index,
                         unsigned long value,
                         unsigned long val_mask)
{
  UID_STP_PORT_CFG_T uid_cfg;
  int           rc, detail;
  char          *val_name;

  #if 0
  printf("%s %d port_index=%d, value=%d, val_mask=0x%x\n"
    , __func__, __LINE__, port_index, value, val_mask);
  #endif
  if (port_index > 0) {
    BitmapClear(&uid_cfg.port_bmp);
    BitmapSetBit(&uid_cfg.port_bmp, port_index - 1);
    detail = 1;
  } else {
    BitmapSetAllBits(&uid_cfg.port_bmp);
    detail = 0;
  }

  uid_cfg.field_mask = val_mask;
  switch (val_mask) {
    case PT_CFG_MCHECK:
      val_name = "mcheck";
      break;
    case PT_CFG_COST:
      uid_cfg.admin_port_path_cost = value;
      val_name = "path cost";
      break;
    case PT_CFG_PRIO:
      uid_cfg.port_priority = value;
      val_name = "priority";
      break;
    case PT_CFG_P2P:
      uid_cfg.admin_point2point = (ADMIN_P2P_T) value;
      val_name = "p2p flag";
      break;
    case PT_CFG_EDGE:
      uid_cfg.admin_edge = value;
      val_name = "adminEdge";
      break;
    case PT_CFG_NON_STP:
      uid_cfg.admin_non_stp = value;
      val_name = "adminNonStp";
	  //PRINT_LOG(PRINT_DBG,"port_index=%d,admin_non_stp=%hhu,value=%hhu",port_index,uid_cfg.admin_non_stp,value);
      break;
#ifdef STP_DBG
    case PT_CFG_DBG_SKIP_TX:
      uid_cfg.skip_tx = value;
      val_name = "skip tx";
      break;
    case PT_CFG_DBG_SKIP_RX:
      uid_cfg.skip_rx = value;
      val_name = "skip rx";
      break;
#endif
    case PT_CFG_STATE:
    default:
      //printf ("Invalid value mask 0X%lx\n", val_mask);
      return;
  }

  rc = STP_IN_set_port_cfg (0, &uid_cfg);
  if (0 != rc) {
    //printf("can't change rstp port=%d %s: %s\n",
    //       port_index,val_name, STP_IN_get_error_explanation (rc));
    return rc;
  } else {
	  //printf("changed rstp port=%d %s\n",port_index,val_name);
    return 0;
  }

  return 0;
  /* show_rstp_port (&uid_cfg.port_bmp, 0); */
}

static int sw_rstp_bridge_cfg_value_set (unsigned long value, unsigned long val_mask)
{
  UID_STP_CFG_T uid_cfg;
  char*         val_name;
  int           rc;

  //RSTP_DEBUG("%s %d value=0x%lx, val_mask=0x%lx.\n", __func__, __LINE__, value, val_mask);
  //printf("%s %d value=0x%lx, val_mask=0x%lx.\n", __func__, __LINE__, value, val_mask);
  uid_cfg.field_mask = val_mask;
  switch (val_mask) {
    case BR_CFG_STATE:
      uid_cfg.stp_enabled = value;
      val_name = "state";
      break;
    case BR_CFG_PRIO:
      uid_cfg.bridge_priority = value;
      val_name = "priority";
      break;
    case BR_CFG_AGE:
      uid_cfg.max_age = value;
      val_name = "max_age";
      break;
    case BR_CFG_HELLO:
      uid_cfg.hello_time = value;
      val_name = "hello_time";
      break;
    case BR_CFG_DELAY:
      uid_cfg.forward_delay = value;
      val_name = "forward_delay";
      break;
    case BR_CFG_FORCE_VER:
      uid_cfg.force_version = value;
      val_name = "force_version";
      break;
  case BR_CFG_HOLD_TIME:
      uid_cfg.hold_time = value;
      val_name = "hold_time";
      break;
/**
  case BR_CFG_TRANSMIT_LIMIT:
  	  uid_cfg.transmit_limit = value;
	  val_name = "transmit_limit";
  	  break;
**/
    case BR_CFG_AGE_MODE:
    case BR_CFG_AGE_TIME:
    default: 
        printf ("Invalid value mask 0X%lx\n", val_mask);  
        return;
      break;
  }

  rc = STP_IN_stpm_set_cfg (0, NULL, &uid_cfg);

  if (0 != rc) {
    printf ("Can't change rstp bridge %s:%s,cr=%d\n", val_name, STP_IN_get_error_explanation (rc),rc);
    return rc;
  } else {
    //printf ("Changed rstp bridge %s\n", val_name);
    return 0;
  }
  
  return 0;
}

int sw_adaptor_port_cost_set (int port_index, unsigned int value)
{
    int rt;
    if(port_index > (SYS_UPLINK_PORT_MAX + LACP_TRUNK_MAX))
    {
        //printf ("Invalid parameter port_index=0x%x\n", port_index);
        return -1;
    }
    rt = sw_rstp_port_cfg_value_set (port_index, value, PT_CFG_COST);
    if(!rt){
        g_switch_data.rstp.rstp_port[port_index-1].port_path_cost = value;
    }
    return rt;
}

int sw_adaptor_port_edge_set (int port_index, unsigned char value)
{
    int rt;

    if(port_index>SYS_UPLINK_PORT_MAX)
    {
        //printf ("Invalid parameter port_index=0x%x\n", port_index);
        return -1;
    }

    rt = sw_rstp_port_cfg_value_set (port_index, value, PT_CFG_EDGE);
    if(!rt){
        g_switch_data.rstp.rstp_port[port_index-1].edge = value;
    }
    return rt;
}

int sw_adaptor_bridge_force_vers_set (int fvers_value)
{
    long      value = 2L;
    int rt;
    switch (fvers_value) {
        case 0:
            value = 0L;
            //printf ("Accepted 'force_slow'\n");
        break;
        case 2:
            //printf ("Accepted 'rapid'\n");
            value = 2L;
        break;
        default:
          printf ("Invalid argument '%s'\n", fvers_value);
          return -1;
    }
    rt = sw_rstp_bridge_cfg_value_set (value, BR_CFG_FORCE_VER);
    if(!rt){
        g_switch_data.rstp.bridge.rstp_rstp_mode = fvers_value;
    }
    return rt;
}

int sw_adaptor_port_p2p_set(int port_index, unsigned char value)
{
    int rt;
    
    if(port_index>SYS_UPLINK_PORT_MAX+LACP_TRUNK_MAX)
    {
        //printf ("Invalid parameter port_index=0x%x\n", port_index);
        return -1;
    }

    if((P2P_FORCE_TRUE != value) &&(P2P_FORCE_FALSE != value) &&(P2P_AUTO != value))
    {
        //printf ("Invalid parameter value=0x%x\n", value);
        return -1;
    }

    rt = sw_rstp_port_cfg_value_set (port_index, (ADMIN_P2P_T) value, PT_CFG_P2P);
    if(!rt){
        g_switch_data.rstp.rstp_port[port_index-1].p2p = value;
    }
  return rt;
}

int sw_adaptor_port_non_stp_set (int port_index, unsigned char value)
{
    int rt;

    if(port_index> (SYS_UPLINK_PORT_MAX+LACP_TRUNK_MAX))
    {
        printf ("Invalid parameter port_index=0x%x\n", port_index);
        return -1;
    }
    

    rt = sw_rstp_port_cfg_value_set (port_index, value, PT_CFG_NON_STP);
    if(!rt){
        if(value)
            g_switch_data.rstp.rstp_port[port_index-1].port_flag = DISABLE;
        else
            g_switch_data.rstp.rstp_port[port_index-1].port_flag = ENABLE;
    }else{
		PRINT_LOG(PRINT_VAL,"port non stp set failed");
	}
    return rt;
}

int sw_adaptor_port_prio_set (int port_index, unsigned int value)
{
    int rt;
    
    if(port_index>(SYS_UPLINK_PORT_MAX+LACP_TRUNK_MAX)){
        //printf ("Invalid parameter port_index=0x%x\n", port_index);
        return -1;
    }
    rt = sw_rstp_port_cfg_value_set (port_index, value, PT_CFG_PRIO);
    if(!rt){
        g_switch_data.rstp.rstp_port[port_index-1].priority = value;
    }
    return rt;
}

int sw_adaptor_bridge_delay_set (long fdelay_value)
{
    long      value = 15L;
    int rt;
    value = fdelay_value;
    rt = sw_rstp_bridge_cfg_value_set (value, BR_CFG_DELAY);
    if(!rt){
        g_switch_data.rstp.bridge.rstp_forward_delay = fdelay_value;
    }
    return rt;
}

int sw_adaptor_bridge_hello_time_set (long htime_value)
{
    long      value = 2L;
    int     rt;
    
    value = htime_value;
    rt = sw_rstp_bridge_cfg_value_set (value, BR_CFG_HELLO);
    if(!rt){
        g_switch_data.rstp.bridge.rstp_timer_hello = htime_value;
    }
    return rt;
}

int sw_adaptor_bridge_max_age_set (long maxage_value)
{
    long      value = 20L;
    int     rt;
    
    value = maxage_value;
    rt = sw_rstp_bridge_cfg_value_set (value, BR_CFG_AGE);
    if(!rt){
        g_switch_data.rstp.bridge.rstp_timer_max_age = maxage_value;
    }
    return rt;
}

int sw_adaptor_bridge_hold_time_set (long htime_value)
{
    long	value = 3L;
    int rt=0;

    value = htime_value;
	
	PRINT_LOG(PRINT_VAL,"%d %ld %d", value, value, htime_value);
    rt = sw_rstp_bridge_cfg_value_set (value, BR_CFG_HOLD_TIME);
    if(!rt){
        g_switch_data.rstp.bridge.rstp_hold_time = htime_value;
    }

	
	PRINT_LOG(PRINT_VAL,"%d %ld %d %ld", value, value, htime_value, htime_value);
    return rt;
}

int sw_adaptor_bridge_cfg_set(sw_bridge_cfg *cfg)
{
    int rc = 0;
    UID_STP_STATE_T uid_state;
    UID_STP_CFG_T   uid_cfg;

    if(!cfg)
        return RT_ERR_PARAM;
    
    rc = STP_IN_stpm_get_state (0, &cfg->uid_state);
    if (rc) {
        //printf("Error, can't get rstp bridge state: %s\n", STP_IN_get_error_explanation (rc));
        return 0;
    }
    
    rc = STP_IN_stpm_get_cfg (0, &cfg->uid_cfg);
    if (rc) {
        //printf ("Error, can't get rstp bridge configuration: %s\n", STP_IN_get_error_explanation (rc));
        return 0;
    }

    return RT_OK;
}

int sw_rstp_adaptor_port_get(sw_rstp_port_cfg *port_cfg)
{
    UID_STP_STATE_T      uid_state;
    UID_STP_PORT_STATE_T uid_port;
    UID_STP_PORT_CFG_T   uid_cfg;
    int                  port_index;
    int         rc;

    if(!port_cfg)
        return RT_ERR_PARAM;

    rc = STP_IN_stpm_get_state (0, &uid_state);
    if (rc) {
        print_err("Error, can't get rstp bridge state: %s\n", STP_IN_get_error_explanation (rc));
        return -1;
    }
    else
    {
        if(STP_ENABLED != uid_state.stp_enabled)
        {
            print_err( "RSTP bridge does not enable.");
            
            return 1;
        }
    }
    rc = STP_IN_port_get_state (0, &port_cfg->uid_port);
    if (rc){
        //printf ("error here %d\n", __LINE__);//weiber debugging
        print_err ("can't get rstp port state: %s"
            , STP_IN_get_error_explanation (rc));
        //printf ("can't get rstp port state: %s\n", STP_IN_get_error_explanation (rc));
        return -1;
        //continue;
    }
    memset (&port_cfg->uid_cfg, 0, sizeof (UID_STP_PORT_CFG_T));
	//PRINT_LOG(PRINT_DBG,",port_cfg->uid_port.port_no=%u",port_cfg->uid_port.port_no);
    rc = STP_IN_port_get_cfg (0, port_cfg->uid_port.port_no, &port_cfg->uid_cfg);
    if (rc) 
    {
        print_err ("can't get rstp port config: %s %s"
            , STP_IN_get_error_explanation (rc));
        //printf ("can't get rstp port config: %s\n", STP_IN_get_error_explanation (rc));
        return -1;
        //continue;
    }
    return RT_OK;
}


int sw_check_port_state_change(void)
{
	u32_t rstp_link_state;
	int i, rstp_changed, rt;

	rt = sw_get_ge_link_status(&rstp_link_state);

	//RSTP_DEBUG("Message: rstp_link_state is 0x%08x,save is 0x%08x\n", rstp_link_state,g_switch_data.rstp.rstp_states_save);

	rstp_changed = g_switch_data.rstp.rstp_states_save ^ rstp_link_state;    

	//RSTP_DEBUG("Message: rstp_changed is 0x%08x\n", rstp_changed);

	ForeachUplinkId(i)
	{
		if(rstp_changed & (1<<(i-1))) //link changed
		{
			int port_index=i;
			int trunk_id = get_trunk_id_by_phy_index(port_index);//checking whether the trunk exsit
			if(rstp_link_state & (1<<(i-1))) //link up
			{
				if(trunk_id >0){
					if(!STP_OUT_get_port_link_status(trunk_id+LACP_TRUNK_MAX)){  //if trunk is not up enabling from here
						BitmapSetBit(&g_switch_data.rstp.enable_ports, (trunk_id+LACP_TRUNK_MAX)-1);
						STP_IN_enable_port ((trunk_id+LACP_TRUNK_MAX), TRUE);
					}		
				}
				if(is_port_a_member_of_trunk(port_index)){// Checking whether the index is mem of trunk
					BitmapSetBit(&g_switch_data.rstp.enable_ports, port_index-1);
					continue;
				}	

				//RSTP_DEBUG ("connected port p%02d\n", i);
				BitmapSetBit(&g_switch_data.rstp.enable_ports, port_index-1);
				//STP_IN_enable_port (i + 1, TRUE);    
				STP_IN_enable_port (port_index, TRUE);
			}    
			else //link down
			{
				if(trunk_id>0){
					if(!is_trunk_ports_active(trunk_id)){//if trunk not active disabling here
						BitmapClearBit(&g_switch_data.rstp.enable_ports, (trunk_id+LACP_TRUNK_MAX)-1);
						STP_IN_enable_port ((trunk_id+LACP_TRUNK_MAX), FALSE);
					}
				}		
				//RSTP_DEBUG ("disconnected port p%02d\n",  i);
				if(is_port_a_member_of_trunk(port_index)){//Checking whether the index is mem of trunk
					BitmapClearBit(&g_switch_data.rstp.enable_ports, port_index-1);
					continue;
				}	
				BitmapClearBit(&g_switch_data.rstp.enable_ports, port_index-1);
				//STP_IN_enable_port (i + 1, FALSE); 
				STP_IN_enable_port (port_index, FALSE);
			}    
		}    
	}    
	g_switch_data.rstp.rstp_states_save = rstp_link_state;
    
    return 0;
}

void sw_ring_timer_expired_thread (void)
{

    while(TRUE){
        if(sw_rstp_state_enable_get()){
            sw_check_port_state_change();
            
            if(g_switch_data.rstp.rstp_ticks >= 19)
            {   
                g_switch_data.rstp.rstp_ticks = 0;
                STP_IN_one_second ();
				//PRINT_LOG(PRINT_DBG,"1 second time out!");
            }   
            else
                g_switch_data.rstp.rstp_ticks++;
        }
        time_wait(TIME_DELAY_10MS*5);
    }
      
    return;
}

void sw_ring_mstp_timer_expired_thread(void)
{
bridge_t *br;
    while(TRUE){
        if(sw_mstp_state_enable_get()){
            sw_mstp_check_port_state_change();
            
            if(g_switch_data.mstp.mstp_ticks >= 19)
            {   
                g_switch_data.mstp.mstp_ticks = 0;
               list_for_each_entry(br, &Bridges, list){
                       printf("Timer thread for bridge%d",__LINE__);   
                       MSTP_IN_one_second(br);
               }
                               //PRINT_LOG(PRINT_DBG,"1 second time out!");
            }   
            else
                g_switch_data.mstp.mstp_ticks++;
        }
        time_wait(TIME_DELAY_10MS*5);
    }
      
    return;
}

int sw_rstp_port_stp_get(int port_index, SW_PORT_STP_STATE_t *stp_state)
{
    int rt;
    unsigned int port = geif_panel_to_sw(port_index);
 
    rt = bcm_port_stp_get(0, port, stp_state);

    return rt;
}

void
MSTP_OUT_get_port_mac (int port_index, unsigned char *hwaddr)
{
    memcpy(hwaddr, g_switch_data.bcm0.addr, MAC_ADDR_SIZE);

    if (!hwaddr) {
//        ERROR("NULL MAC address buffer!");
        return;
    }   
     
    return;
}

int sw_rstp_port_stp_set(int port_index, SW_PORT_STP_STATE_t stp_state)
{


    if(port_index>SYS_UPLINK_PORT_MAX){	
	lacp_static_group[(port_index-SYS_UPLINK_PORT_MAX)- 1].stp_state = stp_state;
	trunk_member_port_set((port_index-SYS_UPLINK_PORT_MAX),stp_state);
	return 1;		
    }
    int rt;
    unsigned int port = geif_panel_to_sw(port_index);
 
    rt = bcm_port_stp_set(0, port, stp_state);
    return rt;
}

int sw_clear_port_dynamic(int port_index)
{
    int rt;
    int ge_phy_id = 0, port_id = port_index;
    
    ge_phy_id = geif_panel_to_sw(port_id);
    bcm_l2_addr_delete_by_port(0, -1, ge_phy_id, BCM_L2_DELETE_NO_CALLBACKS);

    return RT_OK;
}


int STP_OUT_set_hardware_mode (int vlan_id, UID_STP_MODE_T mode)
{
  return STP_OK;
  //return AR_INT_STP_set_mode (vlan_id, mode);
}

int STP_OUT_get_init_stpm_cfg (IN int vlan_id,
                           INOUT UID_STP_CFG_T* cfg)
{
  cfg->bridge_priority =        DEF_BR_PRIO;
  cfg->max_age =                DEF_BR_MAXAGE;
  cfg->hello_time =             DEF_BR_HELLOT;
  cfg->forward_delay =          DEF_BR_FWDELAY;
  cfg->force_version =          NORMAL_RSTP;

  return STP_OK;
}

void
STP_OUT_get_port_mac (int port_index, unsigned char *mac)
{
    memcpy(mac, g_switch_data.bcm0.addr, MAC_ADDR_SIZE);

#ifdef _STP_DBG    
    RSTP_DEBUG("[%s:%d] MAC Address: (%02x.%02x.%02x.%02x.%02x.%02x)\n", __FUNCTION__, __LINE__,
                mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
#endif    
    return;
}

int             /* 1- Up, 0- Down */
STP_OUT_get_port_link_status (int port_index)
{
    if (BitmapGetBit (&g_switch_data.rstp.enable_ports, (port_index - 1))) return 1;
    return 0;
}


int
STP_OUT_flush_lt (IN int port_index, IN int vlan_id, LT_FLASH_TYPE_T type, char* reason)
{
    int ge_phy_id = 0, port_id = 0;
    RSTP_DEBUG("clearFDB (%d, %s, '%s')",
        port_index, 
        (type == LT_FLASH_ALL_PORTS_EXCLUDE_THIS) ? "Exclude" : "Only", 
        reason);
        
    if (port_index == 0) {
        //clear ge
        ForeachGeId(port_id){
            ge_phy_id = geif_panel_to_sw(port_id);
            bcm_l2_addr_delete_by_port(0, -1, ge_phy_id, BCM_L2_DELETE_NO_CALLBACKS);
        }
        #ifdef XGE_SUPPORT
        ForeachXGeId(port_id){
            ge_phy_id = xgeif_panel_to_sw(port_id);
            bcm_l2_addr_delete_by_port(0, -1, ge_phy_id, BCM_L2_DELETE_NO_CALLBACKS);
        }
        #endif
    }
    else if (type == LT_FLASH_ONLY_THE_PORT){
        ge_phy_id = geif_panel_to_sw(port_index);
        bcm_l2_addr_delete_by_port(0, -1, ge_phy_id, BCM_L2_DELETE_NO_CALLBACKS);
    } 
    else if (type == LT_FLASH_ALL_PORTS_EXCLUDE_THIS){
        ForeachGeId(port_id){
            if(port_id == port_index)
                continue;
            ge_phy_id = geif_panel_to_sw(port_id);
            bcm_l2_addr_delete_by_port(0, -1, ge_phy_id, BCM_L2_DELETE_NO_CALLBACKS);
        }
    } 

    return STP_OK;
}

const char *
STP_OUT_get_port_name (IN int port_index)
{
  static char tmp[8];
  memset(tmp, 0x00, sizeof(tmp));

  if(port_index > SYS_UPLINK_PORT_MAX){
	  sprintf(tmp,"Trunk%02d",(int)port_index);
  }
  else{
	  sprintf (tmp, "ge%02d", (int) port_index);
  }
  //sprintf (tmp, "ge%02d", port_index+1);
  return tmp;
}

unsigned long
STP_OUT_get_deafult_port_path_cost (IN unsigned int portNo)
{
    return 2000;
}

unsigned long STP_OUT_get_port_oper_speed (unsigned int port_id)
{
    int phy_port_id = 0;
    u32_t speed = 0;
    //phy_port_id = if_panel_to_sw(port_id);
    phy_port_id = geif_panel_to_sw(port_id);
    bcm_port_speed_get(0, phy_port_id, &speed);

    return speed;
}

int             /* 1- Full, 0- Half */
STP_OUT_get_duplex (IN int port_id)
{
    int phy_port_id = 0;
    u32_t duplex = 0;
    //phy_port_id = if_panel_to_sw(port_id);
    phy_port_id = geif_panel_to_sw(port_id);
    bcm_port_duplex_get(0, phy_port_id, &duplex);

    return duplex;
}


int
STP_OUT_get_init_port_cfg (IN int vlan_id,
                           IN int port_index,
                           INOUT UID_STP_PORT_CFG_T* cfg)
{
  cfg->port_priority =                  DEF_PORT_PRIO;
  //cfg->admin_non_stp =                  RSTP_TRUE;
  cfg->admin_non_stp =                  DEF_ADMIN_NON_STP;
  cfg->admin_edge =                     DEF_ADMIN_EDGE;
  cfg->admin_port_path_cost =           ADMIN_PORT_PATH_COST_AUTO;
  cfg->admin_point2point =              DEF_P2P;

  return STP_OK;
}

/* 
 * In many kinds of hardware the state of ports may
 * be changed with another method
 */
int
STP_OUT_set_port_state (IN int port_index, IN int vlan_id,
            IN RSTP_PORT_STATE state)
{
    unsigned char stp;

    switch(state)
    {
        case UID_PORT_DISABLED:
            stp = STP_STATE_DISABLED;
            break;

        case UID_PORT_DISCARDING:
            stp = STP_STATE_BLOCKING;
            break;

        case UID_PORT_LEARNING:
            stp = STP_STATE_LEARNING;
            break;

        case UID_PORT_FORWARDING:
            stp = STP_STATE_FORWARDING;
            break;
            
        case UID_PORT_NON_STP:
            stp = STP_STATE_LISTENING;
            break;
    }    

//#ifdef STP_DBG        
    RSTP_DEBUG("[%s:%d] port_index is 0x%02x, stp is 0x%02x\n", __FUNCTION__, __LINE__, port_index, stp);
//#endif
    
    sw_rstp_port_stp_set(port_index, stp);
      return STP_OK;
}

#if 0   //modified by mandy @@20190610
int
STP_OUT_tx_bpdu (int port_index, int vlan_id,
         unsigned char *bpdu, size_t bpdu_len)
{
    char cmd[400] 	= {0};
    char buf[300] 	= {0};
    char port[10]	= {0};
    int index,rt;

    snprintf(port,9,"ge%d",port_index+9);

    //print_debug("==> send out bpdu, port_index = %d, port = %s, len=%d", port_index, port, bpdu_len);

    for(index=0; index<bpdu_len; index++)
        snprintf(buf+index*2,299-index*2,"%02x",bpdu[index]);

    snprintf(cmd,399,"tx 1 TXUnit=0 Untagged=yes PortBitMap=%s DATA=%s Length=%d ",port,buf,bpdu_len);
    //print_debug("==> cmd: %s\n",cmd);

    rt = sh_process_command(0, cmd);

    return rt;
}
#else
//port_index: 1-4 ==> ge1-ge4, 5-6 ==> xge1-xge2
int
STP_OUT_tx_bpdu (int port_index, int vlan_id,
         unsigned char *bpdu, size_t bpdu_len)
{
    int rv = 0;
    int phy_portId;
    if(port_index > SYS_UPLINK_PORT_MAX){//Checking whether the port is trunk 
	    port_index=least_member_of_trunk(port_index-SYS_UPLINK_PORT_MAX);//Transmit with least phy port from the trunk group
	//printf("Before transmit TRUNK least index is %d \n", port_index);
	    if(port_index < 1){ //if least index is invalid return here
		    return rv;
	    }
    }
    phy_portId = geif_panel_to_sw(port_index);

    rv = sw_core_tx_api(phy_portId, bpdu, bpdu_len, vlan_id, 0);
    if(rv != 0){
        print_err("==> bcm_tx fail, port_index = %d, vlan_id = %d, bpdu_len = %d, rv = %d!", port_index, vlan_id, bpdu_len, rv);
    }

    return rv; 
}
#endif  //ended
         

int sw_rstp_disable(void)
{


    
    UID_STP_CFG_T uid_cfg;
    int rc, port_index;

    uid_cfg.field_mask = BR_CFG_STATE;
    uid_cfg.stp_enabled = STP_DISABLED;
    rc = STP_IN_stpm_set_cfg (0, NULL, &uid_cfg);
    if (rc) {
        //printf ("can't disable: %s\n", STP_IN_get_error_explanation (rc));
        return rc;
    } 
    else
    {
        for(port_index=SYS_SW_GE_PORT_MIN; port_index<=SYS_UPLINK_PORT_MAX; port_index++)
            sw_rstp_port_stp_set(port_index, STP_STATE_FORWARDING);
        sw_rstp_stupid_hub_set(TRUE);
    }

  return 0;
}

int sw_rstp_init(void)
{
    int rt=0;
    
    sw_rstp_bridge_init(g_switch_data.rstp.bridge.rstp_priority
            , g_switch_data.rstp.bridge.rstp_timer_hello
            , g_switch_data.rstp.bridge.rstp_forward_delay
            , g_switch_data.rstp.bridge.rstp_timer_max_age);

    return 0;
}

#if 0
int sw_rstp_process_thread_func(void)
{
    int trunk; 
    sw_packet_msg *msg = NULL;
    u32_t   real_len = 0;
	u8_t  *bpdu_pkt;
	BPDU_T bpdu;
	int bpdu_length,port_index,rt;
	print_debug("rstp message process thread function start");
    while(TRUE){
       //if(!system_start_complete()){
       //     time_wait(TIME_DELAY_100MS);
       //     continue;
       // }
		if(0 == (rt=msg_q_rcv(sw_get_rstp_queue_id(), &msg, sizeof(sw_packet_msg *), &real_len))){
			memset(&bpdu,0,sizeof(BPDU_T));
			bpdu_pkt = (u8_t*)&msg->msg[16];

			//eth header
			memcpy(bpdu.eth.len8023,bpdu_pkt,2);
			bpdu.eth.dsap = bpdu_pkt[2];
			bpdu.eth.ssap = bpdu_pkt[3];
			bpdu.eth.llc  = bpdu_pkt[4];

			//bpdu data
			bpdu_pkt = (u8_t*)&msg->msg[21];
			memcpy(bpdu.hdr.protocol,bpdu_pkt,2);
			bpdu.hdr.version = bpdu_pkt[2];
			bpdu.hdr.bpdu_type = bpdu_pkt[3];

			bpdu.body.flags = bpdu_pkt[4];
			memcpy(bpdu.body.root_id,bpdu_pkt+5,8);
			memcpy(bpdu.body.root_path_cost,bpdu_pkt+13,4);			
			memcpy(bpdu.body.bridge_id,bpdu_pkt+17,8);
			memcpy(bpdu.body.port_id,bpdu_pkt+25,2);
			memcpy(bpdu.body.message_age,bpdu_pkt+27,2);
			memcpy(bpdu.body.max_age,bpdu_pkt+29,2);
			memcpy(bpdu.body.hello_time,bpdu_pkt+31,2);
			memcpy(bpdu.body.forward_delay,bpdu_pkt+33,2);

			if(bpdu.hdr.bpdu_type == 0x02)
				memcpy(bpdu.ver_1_len,bpdu_pkt+35,1);
			
			port_index = if_sw_to_panel(msg->port)-SYS_PON_PORT_MAX;
			/**
			print_debug("port_index[%d] vid[%hhu],recv rstp msg:",port_index,msg->vlan_id);
			printf("bpdu protocol=0x%04x,version=0x%02x,message_type=0x%02x\n",bpdu.hdr.protocol[0]<<8|bpdu.hdr.protocol[1]
				,bpdu.hdr.version,bpdu.hdr.bpdu_type);
			printf("bpdu flags=0x%02x,root_id=0x%d.%02x:%02x:%02x:%02x:%02x:%02x,root_path_cost=0x%x\n"
				"bridge_id=0x%d.%02x:%02x:%02x:%02x:%02x:%02x,port_id=0x%02x.0x%x,message_age=0x%x\n"
				"max_age=0x%x,hello_time=0x%x,forward_delay=0x%x\n",bpdu.body.flags,bpdu.body.root_id[0]<<8|bpdu.body.root_id[1]
				,bpdu.body.root_id[2],bpdu.body.root_id[3],bpdu.body.root_id[4],bpdu.body.root_id[5],bpdu.body.root_id[6],bpdu.body.root_id[7]
				,bpdu.body.root_path_cost[0]<<24|bpdu.body.root_path_cost[1]<<16<<bpdu.body.root_path_cost[2]<<8|bpdu.body.root_path_cost[3]
				,bpdu.body.bridge_id[0]<<8|bpdu.body.bridge_id[1],bpdu.body.bridge_id[2],bpdu.body.bridge_id[3],bpdu.body.bridge_id[4]
				,bpdu.body.bridge_id[5],bpdu.body.bridge_id[6],bpdu.body.bridge_id[7],bpdu.body.port_id[0]&0xf0,(bpdu.body.port_id[0]&0x0f)<<8|bpdu.body.port_id[1]
				,bpdu.body.message_age[0]<<8|bpdu.body.message_age[1],bpdu.body.max_age[0]<<8|bpdu.body.max_age[1]
				,bpdu.body.hello_time[0]<<8|bpdu.body.hello_time[1],bpdu.body.forward_delay[0]<<8|bpdu.body.forward_delay[1]);
			**/

			trunk=get_trunk_id_by_phy_index(port_index); //checking whether the receiving phy port present in trunk grp or not.
			if(trunk > 0){
				rt = STP_IN_rx_bpdu(0, trunk+LACP_TRUNK_MAX,&bpdu, sizeof(BPDU_T));

			}
			else{
				rt = STP_IN_rx_bpdu(0, port_index,&bpdu, sizeof(BPDU_T));
			}
            pfree(msg);
            msg=NULL;
        }else{
			//print_err("receive rstp msg failed,err=%d",rt);
		}
        time_wait(TIME_DELAY_100MS);
    }
    
    return 0;
}
#endif

int sw_mstp_process_thread_func(void)
{
        printf("mstp message process thread function start %d",__LINE__);
    sw_packet_msg *msg = NULL;
   struct llc_header h;
    u32_t   real_len = 0;
        Port_t *prt = NULL;
        bridge_t *br;
        u8_t  *bpdu_pkt;
//      bcm_pkt_t pkt;
//      BPDU_T bpdu;
        bpdu_t b;
        int bpdu_length,port_index,rt,i;
        printf("mstp message process thread function start %d",__LINE__);
        print_debug("mstp message process thread function start");
    while(TRUE){
       //if(!system_start_complete()){
       //     time_wait(TIME_DELAY_100MS);
       //     continue;
       // }

        printf("mstp message process thread function start %d",__LINE__);
                if(0 == (rt=msg_q_rcv(sw_get_mstp_queue_id(), &msg, sizeof(sw_packet_msg *), &real_len))){
            print_debug("recieved rstp message");
        printf("mstp message process thread function start %d",__LINE__);


                printf("First 20 bytes:");
                        for (i = 0; i < 20; i++) {
                                printf("%02x ", msg->msg[i]);
                        }
            print_debug("recieved rstp message %d", __LINE__);

                        memset(&b,0,sizeof(bpdu_t));
            print_debug("recieved rstp message %d", __LINE__);
                        memset(&h,0,sizeof(struct llc_header));
            print_debug("recieved rstp message %d", __LINE__);
                        bpdu_pkt = (u8_t*)&msg->msg[16];

            print_debug("recieved rstp message %d", __LINE__);
                        //eth header
                         //h.len8023
                        memcpy(&h.len8023,bpdu_pkt,sizeof(h.len8023));
            print_debug("recieved rstp message %d", __LINE__);
                        h.d_sap = bpdu_pkt[2];
            print_debug("recieved rstp message %d", __LINE__);
                        h.s_sap = bpdu_pkt[3];
            print_debug("recieved rstp message %d", __LINE__);
                        h.llc_ctrl  = bpdu_pkt[4];
            print_debug("recieved rstp message %d", __LINE__);

                        //bpdu data
                        bpdu_pkt = (u8_t*)&msg->msg[21];
            print_debug("recieved rstp message %d", __LINE__);
                        memcpy(&b.protocolIdentifier,bpdu_pkt, sizeof(b.protocolIdentifier));
            print_debug("recieved rstp message %d", __LINE__);
                        b.protocolVersion = bpdu_pkt[2];
            print_debug("recieved rstp message %d", __LINE__);
                        b.bpduType = bpdu_pkt[3];
            print_debug("recieved rstp message %d", __LINE__);

                        b.flags = bpdu_pkt[4];
            print_debug("recieved rstp message %d", __LINE__);
                        memcpy(&b.cistRootID,bpdu_pkt+5,8);
            print_debug("recieved rstp message %d", __LINE__);
                        memcpy(&b.cistExtRootPathCost,bpdu_pkt+13,4);
            print_debug("recieved rstp message %d", __LINE__);
                        memcpy(&b.cistRRootID,bpdu_pkt+17,8);
            print_debug("recieved rstp message %d", __LINE__);
                        memcpy(&b.cistPortID,bpdu_pkt+25,2);
            print_debug("recieved rstp message %d", __LINE__);
                        memcpy(b.MessageAge,bpdu_pkt+27,2);
            print_debug("recieved rstp message %d", __LINE__);
                        memcpy(b.MaxAge,bpdu_pkt+29,2);
            print_debug("recieved rstp message %d", __LINE__);
                        memcpy(b.HelloTime,bpdu_pkt+31,2);
            print_debug("recieved rstp message %d", __LINE__);
                        memcpy(b.ForwardDelay,bpdu_pkt+33,2);
            print_debug("recieved rstp message %d", __LINE__);

                        if(b.bpduType == 0x02){
                                printf("CIST !!!!! %d %s",__LINE__,__func__);
            print_debug("recieved rstp message %d", __LINE__);
                                memcpy(&b.version1_len,bpdu_pkt+35,sizeof(b.version1_len));
                }

                        port_index = if_sw_to_panel(msg->port)-SYS_PON_PORT_MAX;
            print_debug("recieved rstp message %d", __LINE__);

                        print_debug("port_index[%d] vid[%hhu],recv rstp msg:",port_index,msg->vlan_id);

                        printf("version=0x%02x,message_type=0x%02x\n",b.protocolVersion, b.bpduType);

                print_debug("root_id=0x%04x.%02x:%02x:%02x:%02x:%02x:%02x\n",
                                ntohs(b.cistRootID.s.priority),
                                b.cistRootID.s.mac_address[0],
                               b.cistRootID.s.mac_address[1],
                               b.cistRootID.s.mac_address[2],
                               b.cistRootID.s.mac_address[3],
                               b.cistRootID.s.mac_address[4],
                               b.cistRootID.s.mac_address[5]);

/*
                        printf("bpdu flags=0x%02x,root_id=0x%d.%02x:%02x:%02x:%02x:%02x:%02x,root_path_cost=0x%x\n"
                                "bridge_id=0x%d.%02x:%02x:%02x:%02x:%02x:%02x,port_id=0x%02x.0x%x,message_age=0x%x\n"
                                "max_age=0x%x,hello_time=0x%x,forward_delay=0x%x\n",bpdu.body.flags,bpdu.body.root_id[0]<<8|bpdu.body.root_id[1]
                                ,bpdu.body.root_id[2],bpdu.body.root_id[3],bpdu.body.root_id[4],bpdu.body.root_id[5],bpdu.body.root_id[6],bpdu.body.root_id[7]
                                ,bpdu.body.root_path_cost[0]<<24|bpdu.body.root_path_cost[1]<<16<<bpdu.body.root_path_cost[2]<<8|bpdu.body.root_path_cost[3]
                                ,bpdu.body.bridge_id[0]<<8|bpdu.body.bridge_id[1],bpdu.body.bridge_id[2],bpdu.body.bridge_id[3],bpdu.body.bridge_id[4]
                                ,bpdu.body.bridge_id[5],bpdu.body.bridge_id[6],bpdu.body.bridge_id[7],bpdu.body.port_id[0]&0xf0,(bpdu.body.port_id[0]&0x0f)<<8|bpdu.body.port_id[1]
                                ,bpdu.body.message_age[0]<<8|bpdu.body.message_age[1],bpdu.body.max_age[0]<<8|bpdu.body.max_age[1]
                                ,bpdu.body.hello_time[0]<<8|bpdu.body.hello_time[1],bpdu.body.forward_delay[0]<<8|bpdu.body.forward_delay[1]);*/
                list_for_each_entry(br, &Bridges, list)
                {
            print_debug("recieved rstp message %d", __LINE__);
                    if((prt = find_if(br,port_index)))
                         break;


                        }

                    if(!prt){
                        printf("Port not presennt %d",__LINE__);
                        }

            print_debug("recieved rstp message %d", __LINE__);
                unsigned char bpdu_packet[sizeof(h) + sizeof(bpdu_t)];
//              memset(bpdu_packet,0,)
                memcpy(bpdu_packet, &h, sizeof(h));
                memcpy(bpdu_packet + sizeof(h), &b, sizeof(bpdu_t));



                         MSTP_IN_rx_bpdu(prt,(bpdu_t*)bpdu_packet, sizeof(bpdu_packet));
                        //print_debug("rt=%d:%s",rt,STP_IN_get_error_explanation(rt));

            print_debug("recieved rstp message");
            pfree(msg);
            msg=NULL;
        }else{
                }
         time_wait(TIME_DELAY_100MS);
        }

    return 0;
}

bool is_port_a_member_of_trunk(int port)
{
    int i,j;
    for (i = 0; i < LAG_TRUNK_MAX; i++)
    {
        const lacp_group_info_t *group = &lacp_static_group[i];

        if (group->index == 0 || group->port_count == 0)
            continue; // Skip unused trunk groups

        for (j = 0; j < group->port_count; j++)
        {
            if (group->port_list[j] == port)
                return true;
        }
    }
    return false;
}

bool is_trunk_exist(int tid)
{
    if (tid <= 0 || tid > LAG_TRUNK_MAX)
        return false; // Invalid trunk ID

    const lacp_group_info_t *group = &lacp_static_group[tid - 1];
    return (group->port_count != 0);
}

int least_member_of_trunk(int tid)
{
    u32_t link = 0, phy_port_id = 0;
    int j;
    int least = LAG_TRUNK_MAX+1;

    if (tid <= 0 || tid > LAG_TRUNK_MAX)
        return -1; // Invalid trunk ID

    const lacp_group_info_t *group = &lacp_static_group[tid - 1];
    if (group->port_count == 0)
        return -1; // No members

    for (j = 0; j < group->port_count; j++)
    {
	 phy_port_id = geif_panel_to_sw(group->port_list[j]);
	 bcm_port_link_status_get(0, phy_port_id, &link);

      if(link){
        if (group->port_list[j] < least)
            least = group->port_list[j];

	}
    }

    return (least > LAG_TRUNK_MAX) ? -1 : least;
}

void get_rstp_trunk_info(void *data)
{
    int i,j;
    while (true) {
        printf("\n==================== RSTP LAG Trunk Info ====================\n");
        for ( i = 0; i < LAG_TRUNK_MAX; ++i) {
            const lacp_group_info_t *grp = &lacp_static_group[i];

            if (grp->index == 0)
                continue; // Skip unused group

            printf("\n------------------------------------------------------\n");
            printf(" Trunk ID   : %d\n", grp->index);
            printf(" Trunk PSC  : %d\n", grp->psc);

            if (grp->port_count > 0) {
                printf(" Ports      : ");
                for (j = 0; j < grp->port_count; ++j)
                    printf("%d ", grp->port_list[j]);
                printf("\n");
            } else {
                printf(" Ports      : None\n");
           }

            printf("------------------------------------------------------\n");
        }

        printf("=============================================================\n");

        sleep(30); // Sleep 30 seconds before next scan
    }
}
void rstp_trunk_get_init(void)
{
    util_thread_mgmt * trunk_info_thread;
    trunk_info_thread = (util_thread_mgmt*)util_thread_create(get_rstp_trunk_info, "Trunk Info", 50);
    return;
}

int get_trunk_id_by_phy_index(int port){
 	int i,j;
    for (i = 0; i < LAG_TRUNK_MAX; i++)
    {
        const lacp_group_info_t *group = &lacp_static_group[i];
        if (group->index == 0 || group->port_count == 0)
            continue; // Skip unused trunk groups

        for (j = 0; j < group->port_count; j++)
        {
            if (group->port_list[j] == port)
                return group->index;
        }
    }
   return -1;
}

bool is_trunk_ports_active(int tid)
{
	u32_t link = 0, phy_port_id = 0;
	int i;
	if (tid <= 0 || tid > LAG_TRUNK_MAX)
		return false; // Invalid trunk ID

	const lacp_group_info_t *group = &lacp_static_group[tid - 1];
	for(i=0;i<group->port_count;i++){
		phy_port_id = geif_panel_to_sw(group->port_list[i]);
		bcm_port_link_status_get(0, phy_port_id, &link);
		if(link){
			return true;	
		}		
	}
	return false;
}



int trunk_member_port_set(int tid,SW_PORT_STP_STATE_t stp_state)
{
	u32_t link = 0, phy_port_id = 0;
	int j;
	int rt;
	if (tid <= 0 || tid > LAG_TRUNK_MAX)
		return -1; // Invalid trunk ID

	const lacp_group_info_t *group = &lacp_static_group[tid - 1];
	if (group->port_count == 0)
		return -1; 

	for (j = 0; j < group->port_count; j++)
	{
		phy_port_id = geif_panel_to_sw(group->port_list[j]);
		rt = bcm_port_stp_set(0,phy_port_id, stp_state);
		if(rt!=0){
			print_err("Fail RT %d %d \n",rt,__LINE__);

		}
	}
	return 0;
}

void sw_rstp_param_init(void)
{
    short int i;

    g_switch_data.rstp.stupid_hub_flag = TRUE;

    g_switch_data.rstp.bridge.rstp_priority         = RSTP_PRIORITY_DEFAULT;
    g_switch_data.rstp.bridge.rstp_enable_flag     = DISABLE;
    g_switch_data.rstp.bridge.rstp_rstp_mode         = RSTP_MODE_RSTP;
    g_switch_data.rstp.bridge.rstp_forward_delay     = RSTP_TIME_DELAY_DEFAULT;
    g_switch_data.rstp.bridge.rstp_timer_hello     = RSTP_TIME_HELLO_DEFAULT;
    g_switch_data.rstp.bridge.rstp_timer_max_age     = RSTP_TIME_MAX_DEFAULT;
	g_switch_data.rstp.bridge.rstp_hold_time		= RSTP_TIME_HOLD_DEFAULT;
    g_switch_data.rstp.bridge.rstp_transmit_limit = RSTP_TRANSMIT_LIMIT_DEFAULT;

    
    for(i=0; i<SYS_UPLINK_PORT_MAX; i++)
    {
        g_switch_data.rstp.rstp_port[i].edge = ENABLE;
        g_switch_data.rstp.rstp_port[i].p2p = P2P_AUTO;
        g_switch_data.rstp.rstp_port[i].port_path_cost = RSTP_COST_AUTO;
        g_switch_data.rstp.rstp_port[i].port_flag = ENABLE;
        g_switch_data.rstp.rstp_port[i].priority = RSTP_PORT_PRIORITY_DEFAULT;
    }

    sw_rstp_init();
    sw_rstp_init_flag_true_set();
    sw_rstp_disable();
    //g_switch_data.rstp.thread = (util_thread_mgmt *)util_thread_create(
    //                    sw_rstp_process_thread_func, "rstp process thread", 50);

    g_switch_data.rstp.timer = (util_thread_mgmt *)util_thread_create(
                        sw_ring_timer_expired_thread, "rstp timer thread", 50);
	g_rstp_sock = socket(PF_PACKET,SOCK_RAW,4);
	if(g_rstp_sock < 0){
		printf("Error: Init RSTP failed,can't open system socket!\n");
		return -1;
	}
    sw_rstp_enable_set();
    ts_sw_stp_packet_to_api();
    g_switch_data.rstp.rstp_enable_flag = ENABLE;
//    rstp_trunk_get_init();
}

void mstp_thread(void){
                printf("Mstp thread func!%d",__LINE__);
    g_switch_data.mstp.thread = (util_thread_mgmt *)util_thread_create(
                        sw_mstp_process_thread_func, "mstp process thread", 50);

    g_switch_data.mstp.timer = (util_thread_mgmt *)util_thread_create(
                        sw_ring_mstp_timer_expired_thread, "mstp timer thread", 50);
        if(g_rstp_sock < 0){
                printf("Error: Init RSTP failed,can't open system socket!\n");
                return -1;
        }

}

int sw_rstp_enable_set (void)
{
 
  UID_STP_CFG_T uid_cfg;
  int rc;
  uid_cfg.field_mask = BR_CFG_STATE;
  uid_cfg.stp_enabled = STP_ENABLED;
  rc = STP_IN_stpm_set_cfg (0, NULL, &uid_cfg);
  if (rc) {
    printf ("can't enable: %s\n", STP_IN_get_error_explanation (rc));
    return rc;
  } 
 
  return 0;
}


int sw_rstp_enable_disable_set(void *data)
{
    sw_rstp_msg *msg = NULL;
    msg = (sw_rstp_msg *)data;
	
	UID_STP_CFG_T uid_cfg;
	int rc = RT_OK;
	PRINT_LOG(PRINT_VAL, "msg->rsv:%d", msg->rsv);

	if(msg->rsv){	
		rc = sw_rstp_enable_set();
        if(rc){
			printf ("Error: can't enable %s\n", STP_IN_get_error_explanation (rc));
			return rc;
		}
		else
        {
            rc = ts_sw_stp_packet_to_api(); //added by mandy @@20190606
            if(rc != 0)	
                return rc;
		
			g_switch_data.rstp.rstp_enable_flag = ENABLE;
            return rc;
        }
	}else{
		rc = sw_rstp_disable();
		if(rc){
			printf ("Error: can't disable %s\n", STP_IN_get_error_explanation (rc));
			return rc;
		}else{
            rc = ts_sw_stp_packet_to_api_destroy(); //added by mandy @@20190606
            if(rc != 0)
                return rc;

			g_switch_data.rstp.rstp_enable_flag = DISABLE;
            return rc;
		}
	}

	return rc;

}

int sw_mstp_enable_set(void *data)
{
    sw_rstp_msg *msg = NULL;
    msg = (sw_rstp_msg *)data;

    int rc = RT_OK;
    PRINT_LOG(PRINT_VAL, "msg->rsv: %d", msg->rsv);

    if (msg->rsv) {  // Enale MSTP
       g_switch_data.mstp.mstp_enable_flag = ENABLE;
        if(rc != 0)
            return rc;
    }

    return rc;
}

int sw_adaptor_bridge_timer_set(void *data)
{
	int rc = RT_OK;
	sw_rstp_msg *msg = NULL;
	msg = (sw_rstp_msg *)data;

	PRINT_LOG(PRINT_DBG, "msg->rsv:%d msg->msg:%s", msg->rsv, msg->msg);
	if(!strcmp(msg->msg, "forward-delay"))
		rc = sw_adaptor_bridge_delay_set(msg->rsv);
	else if(!strcmp(msg->msg, "hello"))
		rc = sw_adaptor_bridge_hello_time_set(msg->rsv);
	else if(!strcmp(msg->msg, "max-age"))
		rc = sw_adaptor_bridge_max_age_set(msg->rsv);
	else
		rc = RT_ERR;

	return rc;
}

/* Added by Anthony@@20180728 */
int sw_adaptor_bridge_priority_set(long prio)
{
	unsigned long value;
	int rc = RT_OK;

	value = prio;
	//PRINT_LOG(PRINT_DBG, "bridge priority:%ld", prio); 
	rc = sw_rstp_bridge_cfg_value_set (value, BR_CFG_PRIO);
	PRINT_LOG(PRINT_VAL, "bridge priority:%ld,rc=%d", prio,rc);
	if(!rc){
		g_switch_data.rstp.bridge.rstp_priority = prio;
	}
	
	return rc;
}

int sw_adaptor_rstp_port_cost_set(void *data)
{	
	unsigned long value;
	int rc = RT_OK,port_index=0;
	sw_rstp_msg *msg = NULL;
	msg = (sw_rstp_msg*)data;

	port_index = msg->rsv;
	value = msg->rstp.rstp_port[port_index-1].port_path_cost;

	//PRINT_LOG(PRINT_VAL, "bridge priority:%ld", prio);

	rc = sw_adaptor_port_cost_set(port_index, value);
	if(!rc)
		g_switch_data.rstp.rstp_port[port_index-1].port_path_cost = value;
	return rc;
}

int sw_adaptor_rstp_port_edged_set(void *data)
{
	unsigned char value;
	int rc = RT_OK,port_index=0;
	sw_rstp_msg *msg = NULL;
	msg = (sw_rstp_msg*)data;

	port_index = msg->rsv;
	value = msg->rstp.rstp_port[port_index-1].edge;

	//PRINT_LOG(PRINT_VAL, "bridge priority:%ld", prio);

	rc = sw_adaptor_port_edge_set(port_index, value);
	if(!rc)
		g_switch_data.rstp.rstp_port[port_index].edge = value;
	return rc;
}

int sw_adaptor_rstp_mode_set(unsigned int mode)
{
	unsigned long value;
	int rc = RT_OK;

	value = mode;
	PRINT_LOG(PRINT_VAL, "rstp mode:%ld", mode);
	
	rc = sw_rstp_bridge_cfg_value_set (value, BR_CFG_FORCE_VER);
	if(!rc)
		g_switch_data.rstp.bridge.rstp_rstp_mode = value;

	return rc;
}

int sw_adaptor_rstp_port_p2p_set(void *data)
{
	unsigned char value;
	int rc = RT_OK,port_index=0;
	sw_rstp_msg *msg = NULL;
	msg = (sw_rstp_msg*)data;

	port_index = msg->rsv;
	value = msg->rstp.rstp_port[port_index-1].p2p;

	//PRINT_LOG(PRINT_VAL, "bridge priority:%ld", prio);

	rc = sw_adaptor_port_p2p_set(port_index, value);
	if(!rc)
		g_switch_data.rstp.rstp_port[port_index-1].p2p = value;
	
	return rc;
}

int sw_adaptor_rstp_port_enable_set(void *data)
{
	unsigned char value;
	int rc = RT_OK,port_index=0;
	sw_rstp_msg *msg = NULL;
	msg = (sw_rstp_msg*)data;

	port_index = msg->rsv;
	if(msg->rstp.rstp_port[port_index-1].port_flag)
		value = DISABLE;
	else
		value = ENABLE;

	//PRINT_LOG(PRINT_VAL, "bridge priority:%ld", prio);

	PRINT_LOG(PRINT_VAL,"port_index=%d,port_flag=%d,value=%hhu",
		port_index,msg->rstp.rstp_port[port_index-1].port_flag,value);
	rc = sw_adaptor_port_non_stp_set(port_index,value);
	if(rc)
		print_err("Error, RSTP port set failed\n");
	else{
		g_switch_data.rstp.rstp_port[port_index-1].port_flag = value;
	}
	return rc;
}
int sw_adaptor_rstp_port_priority_set(void *data)
{
	unsigned long value;
	int rc = RT_OK,port_index=0;
	sw_rstp_msg *msg = NULL;
	msg = (sw_rstp_msg*)data;

	port_index = msg->rsv;
	value = msg->rstp.rstp_port[port_index-1].priority;

	//PRINT_LOG(PRINT_VAL, "bridge priority:%ld", prio);

	rc = sw_adaptor_port_prio_set(port_index,value);
	if(!rc)
		g_switch_data.rstp.rstp_port[port_index-1].priority = value;
	return rc;
}
int sw_adaptor_rstp_port_transmit_limit_set(void *data)
{
	unsigned long value;
	int rc = RT_OK;
	sw_rstp_msg *msg = NULL;
	msg = (sw_rstp_msg*)data;

	value = msg->rsv;

	//PRINT_LOG(PRINT_VAL, "bridge priority:%ld", prio);

	rc = sw_rstp_bridge_cfg_value_set(value, BR_CFG_TRANSMIT_LIMIT);
	if(!rc)
		g_switch_data.rstp.bridge.rstp_transmit_limit = value;
	return rc;
}

int sw_rstp_br_info_show(void *data)
{
	int rv = RT_OK;
	UID_STP_STATE_T *uid_state;
	UID_STP_CFG_T *uid_cfg;
	sw_rstp_msg *rstp = NULL;
	rstp = (sw_rstp_msg  *)data;
	
	rstp->rstp.rstp_enable_flag = sw_rstp_state_enable_get();
	//rstp->rstp.rstp_enable_flag = g_switch_data.rstp.bridge.rstp_enable_flag;
	rstp->rstp.stupid_hub_flag = sw_rstp_stupid_hub_get();
	rstp->rstp.bridge.rstp_timer_max_age = g_switch_data.rstp.bridge.rstp_timer_max_age;
	rstp->rstp.bridge.rstp_timer_hello = g_switch_data.rstp.bridge.rstp_timer_hello;
	rstp->rstp.bridge.rstp_hold_time = g_switch_data.rstp.bridge.rstp_hold_time;
	rstp->rstp.bridge.rstp_priority = g_switch_data.rstp.bridge.rstp_priority;
	rstp->rstp.bridge.rstp_rstp_mode = g_switch_data.rstp.bridge.rstp_rstp_mode;
	rstp->rstp.bridge.rstp_transmit_limit = g_switch_data.rstp.bridge.rstp_transmit_limit;
	rstp->rstp.bridge.rstp_forward_delay = g_switch_data.rstp.bridge.rstp_forward_delay;
	//STP_IN_stpm_get_state();	

	uid_state = (UID_STP_STATE_T*)rstp->msg;
	//rv = STP_IN_stpm_get_cfg(0, uid_cfg);
	rv = STP_IN_stpm_get_state (0, uid_state);
	PRINT_LOG(PRINT_VAL,"VLAN_ID:%lu,VLAN_NAME:%s",uid_state->vlan_id,uid_state->vlan_name);
	
	return rv;
}

int sw_rstp_br_info_get(void *data)
{
	int rv = RT_OK;
	UID_STP_CFG_T *uid_cfg;
	sw_rstp_msg *rstp = NULL;
	rstp = (sw_rstp_msg  *)data;
	
	rstp->rstp.rstp_enable_flag = sw_rstp_state_enable_get();
	//rstp->rstp.rstp_enable_flag = g_switch_data.rstp.bridge.rstp_enable_flag;
	rstp->rstp.stupid_hub_flag = sw_rstp_stupid_hub_get();
	rstp->rstp.bridge.rstp_timer_max_age = g_switch_data.rstp.bridge.rstp_timer_max_age;
	rstp->rstp.bridge.rstp_timer_hello = g_switch_data.rstp.bridge.rstp_timer_hello;
	rstp->rstp.bridge.rstp_hold_time = g_switch_data.rstp.bridge.rstp_hold_time;
	rstp->rstp.bridge.rstp_priority = g_switch_data.rstp.bridge.rstp_priority;
	rstp->rstp.bridge.rstp_rstp_mode = g_switch_data.rstp.bridge.rstp_rstp_mode;
	rstp->rstp.bridge.rstp_transmit_limit = g_switch_data.rstp.bridge.rstp_transmit_limit;
	rstp->rstp.bridge.rstp_forward_delay = g_switch_data.rstp.bridge.rstp_forward_delay;
	//STP_IN_stpm_get_state();	

	uid_cfg = (UID_STP_CFG_T*)rstp->msg;
	rv = STP_IN_stpm_get_cfg(0, uid_cfg);
	
	return rv;
}


int sw_rstp_if_info_show(void *data)
{
  	bool trunk_mem;
	int trunk_id;
	int rv = RT_OK,port_index;
	sw_rstp_msg *rstp = NULL;
	UID_STP_PORT_CFG_T uid_cfg;
	sw_rstp_port_cfg *port_cfg;
	
	rstp = (sw_rstp_msg  *)data;
	port_index = rstp->rsv;
 	trunk_mem=is_port_a_member_of_trunk(port_index); //checking whether the port is part of trunk index
	if(trunk_mem){
		rstp->rstp.rstp_port[port_index-1].is_trunk=TRUE;
	}
	else{
		rstp->rstp.rstp_port[port_index-1].is_trunk=FALSE;
	}

	if(port_index>SYS_UPLINK_PORT_MAX){
		trunk_id=port_index-LACP_TRUNK_MAX;	
		if(is_trunk_exist(trunk_id)){//Checking whether the trunk is active or not
			rstp->rstp.rstp_port[port_index-1].is_trunk_exist=TRUE;
			
		}
		else{
			rstp->rstp.rstp_port[port_index-1].is_trunk_exist=FALSE;
		    
		}
	}
		

	port_cfg = (sw_rstp_port_cfg*)rstp->msg;
	port_cfg->uid_port.port_no = port_index;
	rv = sw_rstp_adaptor_port_get(port_cfg);
	if(rv){
		 print_err("Error, RSTP show interface info failed\n");
		 return rv;
	}

	rv = STP_IN_port_get_cfg (0, port_index, &uid_cfg);
	if(rv){
		 print_err("Error, RSTP show interface info failed\n");
		 return rv;
	}
	//STP_IN_stpm_get_state(0,)
	
	rstp->rstp.rstp_port[port_index-1].edge = uid_cfg.admin_edge;
	rstp->rstp.rstp_port[port_index-1].p2p = uid_cfg.admin_point2point;
	rstp->rstp.rstp_port[port_index-1].port_flag = !uid_cfg.admin_non_stp;
	rstp->rstp.rstp_port[port_index-1].port_path_cost = uid_cfg.admin_port_path_cost;
	rstp->rstp.rstp_port[port_index-1].priority = uid_cfg.port_priority;
	PRINT_LOG(PRINT_VAL, "port_index=%d,port_cfg->admin_non_stp=%hhu,admin_non_stp=%hhu",
			port_index,port_cfg->uid_cfg.admin_non_stp,uid_cfg.admin_non_stp);
	
	return rv;
}

int sw_rstp_all_if_info_show(void *data)
{
    int rv = RT_OK,port_index;
    sw_rstp_msg *rstp = {0};
    int shmid,index;

    shmid = shmget((key_t)KEY_SNMP_SWITCH_RSTP_ALL_IF_INFO, (SYS_GE_NUMBER + SYS_XGE_NUMBER)*sizeof(sw_rstp_msg), IPC_CREAT|0666);
    if(-1==shmid){
        print_debug(LOG_ERR, "%s[%d]:Get share memory failed.\n",__func__,__LINE__);
        return -1;
    }
    
    rstp = (sw_rstp_msg*)shmat(shmid,NULL,0);

    if(-1==(int)rstp){
        PRINT_LOG(PRINT_DBG, "Get share memory failed.\n");
        shmctl(shmid,IPC_RMID,0);
        return -1;
    }

    memset(rstp,0,(SYS_GE_NUMBER + SYS_XGE_NUMBER)*sizeof(sw_rstp_msg));

    for(index=1; index <= (SYS_GE_NUMBER + SYS_XGE_NUMBER); index++)
    {
        UID_STP_PORT_CFG_T uid_cfg;
        sw_rstp_port_cfg *port_cfg;

        port_index = index;
        port_cfg = (sw_rstp_port_cfg*)rstp[index-1].msg;
        port_cfg->uid_port.port_no = port_index;
        rv = sw_rstp_adaptor_port_get(port_cfg);
        if(rv)
        {
            print_err("Error, RSTP show interface info failed\n");
            shmdt(rstp); 
            return rv;
        }
        rv = STP_IN_port_get_cfg (0, port_index, &uid_cfg);
        if(rv){
            print_err("Error, RSTP show interface info failed\n");
            shmdt(rstp);
            return rv;
        }
        //STP_IN_stpm_get_state(0,)
        rstp[index-1].rstp.rstp_port[port_index-1].edge = uid_cfg.admin_edge;
        rstp[index-1].rstp.rstp_port[port_index-1].p2p = uid_cfg.admin_point2point;
        rstp[index-1].rstp.rstp_port[port_index-1].port_flag = !uid_cfg.admin_non_stp;
        rstp[index-1].rstp.rstp_port[port_index-1].port_path_cost = uid_cfg.admin_port_path_cost;
        rstp[index-1].rstp.rstp_port[port_index-1].priority = uid_cfg.port_priority;
        PRINT_LOG(PRINT_VAL, "port_index=%d,port_cfg->admin_non_stp=%hhu,admin_non_stp=%hhu",
                port_index,port_cfg->uid_cfg.admin_non_stp,uid_cfg.admin_non_stp);
    }
    if(shmid!=-1 && (int)rstp!=-1 && rstp!=NULL)
    {
        shmdt(rstp);
    }
    else
    {
        print_err("Error, shared memory detach fail [%s:%d]\r\n",__func__,__LINE__);
    }
    return 0;
}

int sw_rstp_conf_show(void *data)
{
	int rv = RT_OK;
	sw_rstp_msg *rstp = NULL;
	rstp = (sw_rstp_msg  *)data;
	
	rstp->rstp.rstp_enable_flag = sw_rstp_state_enable_get();
	rstp->rstp.stupid_hub_flag = sw_rstp_stupid_hub_get();
	rstp->rstp.bridge.rstp_timer_max_age = g_switch_data.rstp.bridge.rstp_timer_max_age;
	rstp->rstp.bridge.rstp_timer_hello = g_switch_data.rstp.bridge.rstp_timer_hello;
	rstp->rstp.bridge.rstp_hold_time = g_switch_data.rstp.bridge.rstp_hold_time;
	rstp->rstp.bridge.rstp_priority = g_switch_data.rstp.bridge.rstp_priority;
	rstp->rstp.bridge.rstp_rstp_mode = g_switch_data.rstp.bridge.rstp_rstp_mode;
	//STP_IN_stpm_get_state();	
	
	return rv;
}

static char* web_TS_Stp_State2str (RSTP_PORT_STATE stp_port_state, int detail)
{
  if (detail) {
	switch (stp_port_state) {
	  case UID_PORT_DISABLED:	return "Disabled";
	  case UID_PORT_DISCARDING: return "Discarding";
	  case UID_PORT_LEARNING:	return "Learning";
	  case UID_PORT_FORWARDING: return "Forwarding";
	  case UID_PORT_NON_STP:	return "NoStp";
	  default:					return "Unknown";
	}
  }

  switch (stp_port_state) {
	case UID_PORT_DISABLED: 	return "Dis";
	case UID_PORT_DISCARDING:	return "Blk";
	case UID_PORT_LEARNING: 	return "Lrn";
	case UID_PORT_FORWARDING:	return "Fwd";
	case UID_PORT_NON_STP:		return "Non";
	default:					return "Unk";
  }
}
int rstp_port_info_to_json(sw_rstp_port_cfg * port_cfg, db_ptr array)
{
	int intValue;
	char buf[64]={0};
	db_ptr item;
	
	item = db_new_obj();
	//port id
	intValue = port_cfg->uid_port.port_no + SYS_PON_PORT_MAX;	//in web,GE-port start at PON_MAX + 1
	db_add_int_item(item, "port_id", &intValue);
	
	//port state
	intValue = !port_cfg->uid_cfg.admin_non_stp;
	db_add_int_item(item, "port_state", &intValue);

	//port role
	intValue = port_cfg->uid_port.role;
	db_add_int_item(item, "port_role", &intValue);

	//port priority
	intValue = port_cfg->uid_cfg.port_priority;
	db_add_int_item(item, "port_priority", &intValue);

	//admin port path cost
	intValue = port_cfg->uid_cfg.admin_port_path_cost;
	db_add_int_item(item, "admin_port_path_cost", &intValue);

	//port path cost
	intValue = port_cfg->uid_port.path_cost;
	db_add_int_item(item, "oper_port_path_cost", &intValue);

	//admin port edged
	intValue = port_cfg->uid_cfg.admin_edge;
	db_add_int_item(item, "admin_port_edge", &intValue);

	//port edged
	intValue = port_cfg->uid_port.oper_edge;
	db_add_int_item(item, "oper_port_edge", &intValue);

	//admin port p2p
	intValue = port_cfg->uid_cfg.admin_point2point;
	db_add_int_item(item, "admin_port_p2p", &intValue);

	//port p2p
	intValue = port_cfg->uid_port.oper_point2point;
	db_add_int_item(item, "oper_port_p2p", &intValue);

	//for show in web
	//port role
	memset(buf,0,sizeof(buf));
	switch (port_cfg->uid_port.role) {
		case 'A': 
			strcpy(buf,"Alternate Port");
			db_add_string_item(item, "port_role", buf);
            break;
		case 'B': 
            strcpy(buf,"Backup Port");
			db_add_string_item(item, "port_role", buf); 
            break;
		case 'R': 
            strcpy(buf,"Root Port");
			db_add_string_item(item, "port_role", buf);  
            break;
		case 'D':  
            strcpy(buf,"Designated Port");
			db_add_string_item(item, "port_role", buf); 
            break;
		case '-': 
            strcpy(buf,"NonStp Port");
			db_add_string_item(item, "port_role", buf); 
            break;
		default:  
            strcpy(buf,"Unknown Port");
			db_add_string_item(item, "port_role", buf);  
            break;
	}
	//port status
	db_add_string_item(item, "port_status", web_TS_Stp_State2str(port_cfg->uid_port.state, 1));
	//edge
	memset(buf,0,sizeof(buf));
	sprintf(buf,"Config=%s / Active=%s",port_cfg->uid_cfg.admin_edge ? "Enable" : "Disable",
			port_cfg->uid_port.oper_edge ? "Enable" : "Disable");
	db_add_string_item(item, "edge_status", buf);
	//p2p
	memset(buf,0,sizeof(buf));
	sprintf(buf,"Config=%s / Active=%s",port_cfg->uid_cfg.admin_point2point==P2P_FORCE_TRUE ? "force-true" : 
		port_cfg->uid_cfg.admin_point2point==P2P_FORCE_FALSE ? "force-false" : "Auto",
		port_cfg->uid_port.oper_point2point?"Enable":"Disable");
	db_add_string_item(item, "point_to_point", buf);

	db_array_add(array, item);

	return 0;
}
int sw_http_rstp_port_all_show(void * data)
{
	int rv = RT_OK,id,port_index;
	sw_rstp_msg *rstp = NULL;
	sw_rstp_port_cfg port_cfg={0};
	db_ptr info_array;

	rstp = (sw_rstp_msg*)data;
	info_array = db_new_array();
	ForeachUplinkId(port_index){
		memset(&port_cfg,0x0,sizeof(sw_rstp_port_cfg));
		port_cfg.uid_port.port_no = port_index;
		rv = sw_rstp_adaptor_port_get(&port_cfg);
		if(rv){
			 print_err("Error, Get port[%d] RSTP info failed\n",port_index);
			 db_delete(info_array);
			 return rv;
		}
		rstp_port_info_to_json(&port_cfg,info_array);
	}

	db_save_tmpfile(info_array, "/tmp/rstp_port_all_info", rstp->msg);
    db_delete(info_array);

	return rv;
}

int sw_http_rstp_bridge_set(void * data)
{
	int rc = RT_OK,port_index;
	unsigned long value;
	sw_rstp_msg *rstp = NULL;

	rstp = (sw_rstp_msg*)data;

	//rstp bridge flag
	if(rstp->rstp.bridge.rstp_enable_flag){
		print_err(" rstp.bridge.rstp_enable_flag : %d %s",__LINE__,__func__);

		rc = sw_rstp_enable_set();
	    if(rc){
			print_err ("Error: can't enable %s\n", STP_IN_get_error_explanation (rc));
			return rc;
		}
		else
	    {
		  rc = ts_sw_stp_packet_to_api(); //added by Vikram
            	  if(rc != 0)			
                      return rc;
                        print_err(" g_switch_data.rstp.rstp_enable_flag : %d %s",__LINE__,__func__);
			g_switch_data.rstp.rstp_enable_flag = ENABLE;
	        //return rc;
	    }	
	}else{
		
		rc = sw_rstp_disable();
		if(rc){
			print_err ("Error: can't enable %s\n", STP_IN_get_error_explanation (rc));
			return rc;
		}
		else
		{
	            rc = ts_sw_stp_packet_to_api_destroy(); //added by Vikram
           	    if(rc != 0)
                        return rc;
			g_switch_data.rstp.rstp_enable_flag = DISABLE;
			//return rc;
		}	
	}

	//rstp mode
	value = rstp->rstp.bridge.rstp_rstp_mode;
	rc = sw_adaptor_bridge_force_vers_set(value);
	if(!rc){
		print_err("set bridge priority failed");
	}

	//rstp priority
	value = rstp->rstp.bridge.rstp_priority;
	rc = sw_adaptor_bridge_priority_set(value);
	if(!rc){
		print_err("set bridge priority failed");
	}

	//timer
	rc = sw_adaptor_bridge_delay_set(rstp->rstp.bridge.rstp_forward_delay);
	rc = sw_adaptor_bridge_max_age_set(rstp->rstp.bridge.rstp_timer_max_age);
	rc = sw_adaptor_bridge_hello_time_set(rstp->rstp.bridge.rstp_timer_hello);

	//hold time
	rc = sw_adaptor_bridge_hold_time_set(rstp->rstp.bridge.rstp_hold_time);
	print_warn("enable=%d,version=%d,priority=%d,max_age=%d,hello=%d,delay=%d,hold_time=%d",
		rstp->rstp.bridge.rstp_enable_flag,rstp->rstp.bridge.rstp_rstp_mode,rstp->rstp.bridge.rstp_priority,
		rstp->rstp.bridge.rstp_timer_max_age,rstp->rstp.bridge.rstp_timer_hello,rstp->rstp.bridge.rstp_forward_delay,
		rstp->rstp.bridge.rstp_hold_time);
	return rc;
}

int sw_http_rstp_port_set(void * data)
{
	int rc = RT_OK,port_index;
	sw_rstp_msg *rstp = NULL;

	rstp = (sw_rstp_msg*)data;
	port_index = rstp->rsv;

	//port rstp state
	rc = sw_adaptor_port_non_stp_set(port_index, !rstp->rstp.rstp_port[port_index-1].port_flag);
	if(rc){
		print_err("set port state failed");
	}
	//port priority
	rc = sw_adaptor_port_prio_set(port_index, rstp->rstp.rstp_port[port_index-1].priority);
	if(rc){
		print_err("set port priority failed");
	}
	//cost
	rc = sw_adaptor_port_cost_set(port_index, rstp->rstp.rstp_port[port_index-1].port_path_cost);
	if(rc){
		print_err("set port path cost failed");
	}

	//edge
	rc = sw_adaptor_port_edge_set(port_index, rstp->rstp.rstp_port[port_index-1].edge);
	if(rc){
		print_err("set port edge failed");
	}
	//p2p
	rc = sw_adaptor_port_p2p_set(port_index, rstp->rstp.rstp_port[port_index-1].p2p);
	if(rc){
		print_err("set port p2p failed");
	}
	
	return rc;
}


ipc_t sw_rstp_cmd(int resp_mod, int cmd, char *data, int len)
{
    ipc_t rc = IPC_OK;
    
    sw_rstp_msg *msg = NULL;
    msg = (sw_rstp_msg *)data;
	
    //check data length    
    if(len != sizeof(sw_rstp_msg)){
        print_err("unknown length, %d \r\n", len);
        return IPC_ERR_LEN;
    }
	
	PRINT_LOG(PRINT_VAL,"%d", msg->rsv);
	PRINT_LOG(PRINT_VAL, "sw_rstp_msg->action[%d]", msg->action);
    switch(msg->action){
	    case CMD_SWITCH_RSTP_INIT:
	        //rc = sw_rstp_init();
			break;
		case CMD_SWITCH_RSTP_EN_DIS:
			rc = sw_rstp_enable_disable_set(msg);
			break;
        case CMD_SWITCH_MSTP_EN_DIS:
            rc = sw_mstp_enable_set(msg);
            break;
		case CMD_SWITCH_RSTP_HOLD_TIME_SET: 		
			rc = sw_adaptor_bridge_hold_time_set(msg->rsv);
			break;
		case CMD_SWITCH_RSTP_TIMER_SET: 			
			rc = sw_adaptor_bridge_timer_set(msg);
			break;
		case CMD_SWITCH_RSTP_BRIDGE_PRIORITY_SET: 			
			rc = sw_adaptor_bridge_priority_set(msg->rsv);
			break;
		case CMD_SWITCH_RSTP_PORT_COST_SET:
			rc = sw_adaptor_rstp_port_cost_set((void*)msg);
			break;
		case CMD_SWITCH_RSTP_PORT_EDGED_SET:
			rc = sw_adaptor_rstp_port_edged_set((void*)msg);
			break;
		case CMD_SWITCH_RSTP_MODE_SET:
			rc = sw_adaptor_rstp_mode_set(msg->rsv);
			break;
		case CMD_SWITCH_RSTP_PORT_P2P_SET:
			rc = sw_adaptor_rstp_port_p2p_set((void*)msg);
			break;
		case CMD_SWITCH_RSTP_PORT_ENABLE_SET:
			rc = sw_adaptor_rstp_port_enable_set((void*)msg);
			break;
		case CMD_SWITCH_RSTP_PORT_PRIORITY_SET:
			rc = sw_adaptor_rstp_port_priority_set((void*)msg);
			break;
		case CMD_SWITCH_RSTP_PORT_TRANSMIT_LIMIT_SET:
			rc = sw_adaptor_rstp_port_transmit_limit_set((void*)msg);
			break;
		case CMD_SWITCH_RSTP_BR_INFO_SHOW:
			rc = sw_rstp_br_info_show((void*)msg);			
			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sw_rstp_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_RSTP_IF_INFO_SHOW:
			rc = sw_rstp_if_info_show((void*)msg);			
			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sw_rstp_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
        case CMD_SWITCH_RSTP_ALL_IF_INFO_SHOW:
            rc = sw_rstp_all_if_info_show((void*)msg);
            ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sw_rstp_msg), &rc);
            rc = RT_HAS_SEND_ACK;
            break;
		case CMD_SWITCH_RSTP_BR_INFO_GET:
			rc = sw_rstp_br_info_get((void*)msg);			
			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sw_rstp_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_RSTP_CONF_SHOW:			
			rc = sw_rstp_conf_show(msg);			
			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sw_rstp_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;	
		case CMD_HTTP_SWITCH_RSTP_PORT_ALL_SHOW:
			rc = sw_http_rstp_port_all_show(msg);			
			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sw_rstp_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_HTTP_SWITCH_RSTP_BRIDGE_SET:
			rc = sw_http_rstp_bridge_set(msg);
			break;
		case CMD_HTTP_SWITCH_RSTP_PORT_SET:
			rc = sw_http_rstp_port_set(msg);
			break;
	    default:
	        print_debug("unknown command, %d\n", msg->action);
	        break;
    }
	
    return rc;
}



