#include <app_types.h>
#include <port_parse.h>
#include <log.h>

#include <db_api.h>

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

#include <appl/diag/dport.h>
#include <appl/diag/shell.h>

#include <app_global.h>
#include <switch.h>
#include <switch_err.h>

#include <soc/types.h>
#include <soc/drv.h>
#include <sw_bound.h>
#include <sw_l3_route.h>
#include <sw_link_aggregation.h>
//#include <sw_port.h>
#include <pon_onu_cmd.h>

#define DESCRIPTION_SIZE 32

extern switch_mng g_switch_data;
extern  sw_inbandCfg_table_t g_inbandCfgTable;
extern sw_staticRouteCfg_table_t g_staticRouteCfgTable;
extern trunk_config_t * g_gpb_trunk[MAX_TRUNK_GROUP];
extern time_t g_last_up_ts[MAX_PORTS_ALL+1];
extern int port_flap_count[SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MAX+1];

add_port_state_to_dbarray_web(db_ptr data, sw_port_attr attr, int port_id)
{
	db_ptr obj;
	int intValue;
	char buferr[128] = {0};
    char speed[32] = {0};
    char medium[32] = {0};
    char port_description[DESCRIPTION_SIZE + 1] = {0};
    time_t last_up = 0;
    struct sysinfo info = { 0 };   
	u32_t auto_neg, duplex, state, link_status, tx_flow_ctrl, iso_enable = 0;
	
	obj = db_new_obj();
    db_add_int_item(obj, "port_id", &port_id);
    state = attr.state ? 1 : 0;
    db_add_int_item(obj, "admin_status", &state);
    link_status = attr.link_status;
    db_add_int_item(obj, "link_status", &link_status);
    auto_neg = attr.link_status ? attr.auto_neg : 1;
    db_add_int_item(obj, "auto_neg", &auto_neg);
    snprintf(speed, sizeof(speed), "%s", attr.link_speed==10000?"10G":
		attr.link_speed==2500?"2.5G":
	        attr.link_speed==1000?"1G":
	            attr.link_speed==100?"100M":
	                attr.link_speed==10?"10M":"-");
    db_add_string_item(obj, "speed", speed);
    duplex = attr.link_status ? attr.duplex : 1;
    db_add_int_item(obj, "duplex", &duplex);
    tx_flow_ctrl = attr.tx_flow_ctrl;
    db_add_int_item(obj, "flow_ctrl", &tx_flow_ctrl);
	intValue = attr.mtu;
	db_add_int_item(obj, "mtu", &intValue);
    snprintf(medium, sizeof(medium), "%s", attr.medium_mode == COPPER_MODE ? "copper" : "fiber");
    db_add_string_item(obj, "media", medium);
	intValue = g_switch_data.port_tab[port_id-1].vlan.pvid;
	db_add_int_item(obj, "pvid", &intValue);
	intValue = g_switch_data.port_tab[port_id-1].vlan.type;
	db_add_int_item(obj, "pvtype", &intValue);
	//print_debug("port_id[%d],port_id=%d,pvid=%d,orig=%d",port_id,g_switch_data.port_tab[port_id-1].port_id,intValue,g_switch_data.port_tab[port_id-1].vlan.pvid);

    iso_enable = attr.iso_enable ? 1 : 0;
    db_add_int_item(obj, "port_isolation", &iso_enable);
    sysinfo(&info);
    last_up = (time_t)attr.last_up_ts;
    if (attr.link_status && last_up >0) {
    /* Compute d hh:mm:ss */
    time_t diff  = info.uptime - last_up;
    int days     = diff / 86400; diff %= 86400;
    int hours    = diff / 3600;  diff %= 3600;
    int minutes  = diff / 60; 
    int seconds  = diff % 60;
    char up_buf[32];

    snprintf(up_buf, sizeof(up_buf),
             "%dd %02d:%02d:%02d", days, hours, minutes, seconds);
    	db_add_string_item(obj, "uptime", up_buf);
        } else {
        db_add_string_item(obj, "uptime", "--");
	last_up = 0;
        }

    snprintf(port_description, sizeof(port_description), "%s", attr.description);
    db_add_string_item(obj, "port_description", port_description);

    db_array_add(data, obj);
}
int sw_http_pon_port_adaptor_get(oltport pbmp, gpon_plat_msg *msg){
	int rv = RT_OK;
    	ipc_t rc = 0;
    	int len = sizeof(time_t) ;
    	int shmid = -1 ;
  	    time_t *shm = NULL;
    	time_t ts = 0;


    	if(NULL == msg)
        return RT_ERR_PARAM;
        shmid = shmget((key_t)KEY_GPON_ONU_PON_PORT_GET_UPTIME,
            sizeof(time_t)* SYS_PON_PORT_MAX,
            IPC_CREAT|0666);
        if (-1 == shmid){
        goto DIRECT_EXIT;
    }

    shm = shmat(shmid, NULL, 0);
    if (-1 == (int)shm){
        goto SHM_REMOVE;
    }
    else{
        if (shm != (void *)-1) {
            memcpy(g_last_up_ts, shm, sizeof(time_t)* SYS_PON_PORT_MAX);
            shmdt(shm);
           }
        }
    	msg->action = SUB_ACT_GPON_OLT_UPTIME_GET;
    
   rv = ipc_get_exec(MODULE_PON, CMD_GPON_OLT_CFG
                    , (u8_t *)msg, sizeof(gpon_plat_msg)
                    , (u8_t *)&g_last_up_ts, &len
                    , &rc);
    if(rv) return rv;
    return (int)rc;
   SHM_REMOVE:
     shmdt((void *)shm); // or shm_remove if needed 
    DIRECT_EXIT:
     return CMD_SUCCESS;

    shmdt(shm);
    return CMD_SUCCESS;

}
int sw_http_port_adaptor_get_attr(oltport pbmp, u8_t *data)
{
	int rv = 0;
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
	db_ptr state;
	UINT8 filename[64] = {0};
	sw_port_attr attr;
	sw_port_config_msg *msg = (sw_port_config_msg*)data;
	gpon_plat_msg val;
        if(port_id <= SYS_PON_PORT_MAX){
                        sw_http_pon_port_adaptor_get(pbmp, &val);
                }
	
	state = db_create("array", NULL);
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
			//print_debug("pbmp[0x%x%x] port_id[%d]", pbmp.pbmp[1], pbmp.pbmp[0], port_id);
			phy_port_id = if_panel_to_sw(port_id);			
			bcm_port_speed_get(0, phy_port_id, &speed);
			bcm_port_duplex_get(0, phy_port_id, &duplex);
			bcm_port_enable_get(0, phy_port_id, &enable);
			bcm_port_autoneg_get(0, phy_port_id, &auto_neg);
			bcm_port_pause_get(0, phy_port_id, &tx_flow_ctrl, &rx_flow_ctrl);
			bcm_port_link_status_get(0, phy_port_id, &link);
			bcm_port_frame_max_get(0, phy_port_id, &mtu);
			bcm_port_medium_get(0,phy_port_id,&medium_mode);
			memset(&attr, 0, sizeof(attr));
			attr.link_speed = speed;
			attr.duplex = duplex;
			attr.state = enable;
			attr.auto_neg = auto_neg;
			attr.tx_flow_ctrl = tx_flow_ctrl;
			attr.rx_flow_ctrl = rx_flow_ctrl;
			attr.link_status = link;
			attr.mtu = mtu;
			attr.medium_mode = medium_mode;
			attr.iso_enable = g_switch_data.port_tab[port_id-1].attr.iso_enable;
			if(port_id <= SYS_PON_PORT_MAX){
		        	attr.last_up_ts = g_last_up_ts[port_id - 1];
				attr.flap_count = flap_count_shm[port_id];
			}
			else {
				attr.last_up_ts = g_last_up_ts[port_id];
				if(port_id <= SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX){
                                      attr.flap_count = port_flap_count[port_id - SYS_PON_PORT_MAX];
                                }else{
                                       attr.flap_count = port_flap_count[SYS_SW_GE_PORT_MAX + port_id - (SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX)];
                                }
                        }	
            memcpy(attr.description,g_switch_data.port_tab[port_id  - 1 ].attr.description, sizeof(attr.description));
			add_port_state_to_dbarray_web(state,attr,port_id);
			//print_debug("rx_flow_ctrl[%d] tx_flow_ctrl[%d] medium_mode[%d]", rx_flow_ctrl, tx_flow_ctrl,medium_mode);
		}
	}

	rv = db_save_tmpfile(state, "/tmp/port_attr", filename);
    if(!rv){
        strcpy(msg->msg, filename);
        print_debug("success,sw_port adaptor filename=%s", filename);
    }else{
        memset(msg->msg, 0x0, sizeof(msg->msg));
    }
    print_debug("sw_port filename=%s", filename);
    db_delete(state);
    if (flap_count_shm && flap_count_shm != (void *)-1) {
        shmdt(flap_count_shm);
    }
	return RT_OK;
}

int sw_http_port_statistic_get(void * data)
{
	int rv=0,unit=0,index;
	sw_stat_val_t type;
	bcm_port_t phy_port_id;
	uint64* statis=NULL;
	sw_port_config_msg *port_msg = (sw_port_config_msg*)data;
	statis = (uint64*)port_msg->msg;

	phy_port_id = if_panel_to_sw(port_msg->port_id);
	for(type=0; type<ValCount_first; type++){
        rv = bcm_stat_get(unit, phy_port_id, type, &statis[type]);
        if(rv){
            print_debug("bcm_stat_get[%d][%u] failed",phy_port_id,type);
            return rv;
        }
    }
    for(type=IfInBroadcastPkts; type<ValCount_end; type++){
        rv = bcm_stat_get(unit, phy_port_id, type, &statis[type]);
        if(rv){
            print_debug("bcm_stat_get[%d][%u] failed",phy_port_id,type);
            return rv;
        }
    }
	
	print_debug("Get port[%d],phy_port_id[%d] statistic success,IfInOctets=%llu",port_msg->port_id,phy_port_id,statis[IfInOctets]);
	return rv;
}

int sw_http_port_vlan_tag_set(void * data)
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

	pbmp = msg->pbmp;
	vlan_tab = (sw_port_vlan_tab*)msg->msg;
	int Vlan_found=0;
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
					continue;
					}
					Vlan_found++;
					print_debug("vlan[%d] is tagged",vlan_id);
					if(oltport_is_member(port_id, g_switch_data.vlan.vlan_tab[vlan_id-1].tagged_pbmp) && !oltport_is_member(port_id, g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp)){
						print_debug("port[%d] is existed in vlan[%d] tagged pbmp",port_id,vlan_id);
						continue;
					}else{		//add port to vlan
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
	if(Vlan_found==0)
	{
  	    return ERR_NO_VLAN_IN_GIVEN_RANGE_EXISTS;
	}
	return rc;
}

int sw_http_port_vlan_untag_set(void * data)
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

	pbmp = msg->pbmp;
	vlan_tab = (sw_port_vlan_tab*)msg->msg;
	int Vlan_found=0;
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
						continue;
					}
					Vlan_found++;
					print_debug("vlan[%d] is untagged",vlan_id);
					if(oltport_is_member(port_id, g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp)){
						print_debug("port[%d] is existed in vlan[%d] untagged pbmp",port_id,vlan_id);
						continue;
					}else{		//add port to vlan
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
	if(Vlan_found==0)
	{
   	   return ERR_NO_VLAN_IN_GIVEN_RANGE_EXISTS;
	}
	return rc;
}

int sw_http_port_vlan_tag_del(void * data)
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
            BCM_PBMP_PORT_ADD(tag_pbmp, if_panel_to_sw(port_id));
        }
    }
        int Vlan_found=0;
	ForeachVlan(vlan_id){
		if(vlan_is_member(vlan_id, vlan_tab->tagged)){	//tag
	        if(sw_vlan_exist(vlan_id) != TRUE)
		{
	            continue;
		}
		Vlan_found++;
	        rv = bcm_vlan_port_remove(unit, vlan_id, tag_pbmp);
	        if(rv){
	            print_err("vlan[%d],port[%s],core dump-ERROR: %s\n"
	                , vlan_id, format_panel_untagport(buffer,pbmp,temp), bcm_errmsg(rv));
	        }else{
	            sw_vlan_port_remove(vlan_id, pbmp);
	        }
		}
            
    }
    if(Vlan_found==0)
    {
       return ERR_NO_VLAN_IN_GIVEN_RANGE_EXISTS;
    }
    return rc;
}


int sw_http_port_vlan_untag_del(void * data)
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
        int Vlan_found=0;
	ForeachVlan(vlan_id){
		if(vlan_is_member(vlan_id, vlan_tab->untagged)){	//untag
	        if(sw_vlan_exist(vlan_id) != TRUE)
		{
	            continue;
		}
                Vlan_found++;
	        rv = bcm_vlan_port_remove(unit, vlan_id, untag_pbmp);
	        if(rv){
	            print_err("vlan[%d],port[%s],core dump-ERROR: %s\n"
	                , vlan_id, format_panel_untagport(buffer,temp,pbmp), bcm_errmsg(rv));
	        }else{
	            sw_vlan_port_remove(vlan_id, pbmp);
	        }
		}
      
    }
    if(Vlan_found == 0)
    {
       return ERR_NO_VLAN_IN_GIVEN_RANGE_EXISTS;
    }
    return rc;
}


//Added by sammy@2019/6/17
int sw_get_arp_proxy_list_json(int resp_mod, int cmd, void * data)
{
    int rv = 0, i = 0, num = 0, show_num = 0;
    db_ptr d = NULL, obj = NULL;
    char ip_addr[18];
    char net_mask[18];
    int vlan_id =0 ,temp = FALSE;
    sw_port_config_msg *msg = NULL;
    struct in_addr ipAddr;
    d = db_new_array();
    if(!data)
        return RT_ERR;
    
    msg = (sw_port_config_msg *)data;
    //print_debug("s_debug, sw_get_arp_proxy_list_json start");
    for(i = 0; i <= TS_INBAND_IP_MAX_NUM; i++){
        if(!g_inbandCfgTable.entry[i].valid     || 
            g_inbandCfgTable.entry[i].vid <=0   || 
            g_inbandCfgTable.entry[i].ip <= 0)
            continue;

        show_num++;
        obj = db_new_obj();

        //print_debug("valn=%d,ip=%u,arp=%d",sw_in_ip_conf[i].vlan,sw_in_ip_conf[i].ip,sw_in_ip_conf[i].arp_proxy);
        
        //memset(ip_addr, 0x00, sizeof(ip_addr));
        ipAddr.s_addr = htonl(g_inbandCfgTable.entry[i].ip);
        //memcpy(ip_addr,inet_ntoa(ipAddr),strlen("1.2.3.4"));
        //PARSE_ULONG_COMMAND_PARAMETER_2_IP_STRING(ip_addr, sw_in_ip_conf[i].ip);
        db_add_string_item(obj, "ipaddr", inet_ntoa(ipAddr));

        vlan_id =   g_inbandCfgTable.entry[i].vid;
        db_add_int_item(obj, "vlan_id", &vlan_id);

        temp = g_inbandCfgTable.entry[i].proxy_arp;
        db_add_int_item(obj, "arp_proxy_flag", &temp);
        

        db_array_add(d, obj);
    }
    
    rv = db_save_tmpfile(d, JSON_FILE_L3_APR_PROXY_LIST, msg->msg);
    if(!rv){
        print_debug("pon adaptor filename=%s", msg->msg);
    }

    db_delete(d);
    ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sw_port_config_msg), &rv);
    
    return RT_OK;
}

int sw_get_static_route_list_json(int resp_mod, int cmd, void * data)
{
    int rv = 0, i = 0, num = 0, show_num = 0,index=0;
    db_ptr d = NULL, obj = NULL;
    //char ip_addr[18];
    //char net_mask[18];
    //char gw_addr[18];
    sw_port_config_msg *msg = NULL;
    struct in_addr ipAddr;
    sw_staticRouteCfg_table_t *rule_tab = (sw_staticRouteCfg_table_t *)&g_staticRouteCfgTable;
    
    //print_debug("sw_get_static_route_list_json start");

    if(!data)
       return RT_ERR;
    msg = (sw_port_config_msg *)data;
    d = db_new_array();
    
    for(i = 1,index = 0;  i <= TS_STATIC_ROUTE_MAX_NUM; i++){
        if(index >= rule_tab->num)  
            break;
        if(TRUE != rule_tab->entry[i-1].valid)
            continue;

        //print_debug("i=%d",i);
        num++;
      
        show_num++;
        obj = db_new_obj();

        db_add_int_item(obj, "table_index", &i);
        
        ipAddr.s_addr = htonl(rule_tab->entry[i-1].destIp);
        db_add_string_item(obj, "dest_ip_info", inet_ntoa(ipAddr));

        ipAddr.s_addr = htonl(rule_tab->entry[i-1].mask);
        db_add_string_item(obj, "mask_info", inet_ntoa(ipAddr));
        
        ipAddr.s_addr = htonl(rule_tab->entry[i-1].nextHop);
        db_add_string_item(obj, "nexthop_info", inet_ntoa(ipAddr));

        if(TRUE == rule_tab->entry[i-1].status )
            db_add_string_item(obj, "status", "Active");
        else
            db_add_string_item(obj, "status", "Inactive");

        db_array_add(d, obj);
    }
    
    rv = db_save_tmpfile(d, JSON_FILE_STATIC_ROUTE_LIST, msg->msg);
    if(!rv){
        print_debug("pon adaptor filename=%s", msg->msg);
    }else{
        //memset(onu->msg, 0x0, sizeof(onu->msg));
    }
    //print_debug("pon adaptor filename=%s", jsonfile);
    db_delete(d);
    
    ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sw_port_config_msg), &rv);
    return RT_OK;
}

int sw_get_link_aggregation_manual_config_all_json(int resp_mod, int cmd, void * data)
{
    
    int rv = 0, i = 0, num = 0, show_num = 0;
    db_ptr d = NULL, obj = NULL;
    u8_t buf[128]={0};
    sw_port_config_msg *msg = NULL;
   
    if(!data)
       return RT_ERR;
    msg = (sw_port_config_msg *)data;
    d = db_new_array();
    
    for(i = 0; i < MAX_TRUNK_GROUP; i++){
        if(!g_gpb_trunk[i])
            continue;

        obj = db_new_obj();

        db_add_int_item(obj, "group_id", &g_gpb_trunk[i]->index);
                
        if(g_gpb_trunk[i]->pbmp.pbmp[0]){
            memset(buf, 0x00, sizeof(buf));
            parse_pbmp_to_portlist_untagport(buf, g_gpb_trunk[i]->pbmp, g_gpb_trunk[i]->pbmp);
            db_add_string_item(obj, "portlist", buf);
            //print_debug("buf0=%s",buf);
        }else{
            memset(buf, 0x00, sizeof(buf));
            //memcpy(buf, "-",   sizeof("-"));
            //parse_pbmp_to_portlist_untagport(buf, g_gpb_trunk[i]->pbmp, g_gpb_trunk[i]->pbmp);
            db_add_string_item(obj, "portlist", buf);
            //print_debug("buf1=%s",buf);
        }
        db_add_int_item(obj, "psc", &g_gpb_trunk[i]->psc);
        
        db_array_add(d, obj);
    }
    
    rv = db_save_tmpfile(d, JSON_FILE_LINK_AGGREGATION_MANUAL_LIST, msg->msg);
    if(!rv){
        print_debug("pon adaptor filename=%s", msg->msg);
    }else{
       
    }
   
    db_delete(d);
    ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sw_port_config_msg), &rv);
    return RT_OK;
}


ipc_t sw_http_adaptor_cmd(int resp_mod, int cmd, char *data, int len)
{
	sw_port_config_msg *port_msg = NULL;
	sw_mirror_cfg *mirror_cfg = NULL;
	u32_t  port_id = 0;
	ipc_t rc = IPC_OK;
	oltport pbm;
	u8_t buf[256];

	switch_mng *vt = NULL;
	int shmid = 0;

	clear_oltport(pbm);
	memset(buf, 0x00, sizeof(buf));
	port_msg = (sw_port_config_msg *)data;
	print_debug("action=%d",port_msg->action);
	switch(port_msg->action){
		case CMD_SWITCH_PORT_ATTR_GET:
		    rc = sw_http_port_adaptor_get_attr(port_msg->pbmp, data);
		    if(rc){
	        	print_err("[adaptor] get port state failed.%s", format_panel_tagport(buf, port_msg->pbmp, pbm));
		    }
		    ipc_ack(resp_mod, cmd, (u8_t *)port_msg, sizeof(sw_port_config_msg), &rc);
		    rc = RT_HAS_SEND_ACK;
		    break;
		case ACT_SWITCH_HTTP_PORT_STATISTIC_GET:
			rc = sw_http_port_statistic_get((void *)data);
			ipc_ack(resp_mod, cmd, (u8_t *)data, sizeof(sw_port_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case ACT_SWITCH_HTTP_PORT_VLAN_TAG_SET:
			rc = sw_http_port_vlan_tag_set((void *)data);
			break;
		case ACT_SWITCH_HTTP_PORT_VLAN_UNTAG_SET:
			rc = sw_http_port_vlan_untag_set((void *)data);
			break;
		case ACT_SWITCH_HTTP_PORT_VLAN_TAG_DEL:
			rc = sw_http_port_vlan_tag_del((void *)data);
			break;
		case ACT_SWITCH_HTTP_PORT_VLAN_UNTAG_DEL:
			rc = sw_http_port_vlan_untag_del((void *)data);
			break;
        case ACT_SWITCH_GET_APR_PROXY_GET:
			rc = sw_get_arp_proxy_list_json(resp_mod,cmd,(void *)data);
			break;
        case ACT_SWITCH_GET_STATIC_ROUTE_GET_JSON:
			rc = sw_get_static_route_list_json(resp_mod,cmd,(void *)data);
			break; 
        case ACT_SWITCH_GET_LINK_AGGREGATION_GET_JSON:
            rc = sw_get_link_aggregation_manual_config_all_json(resp_mod,cmd,(void *)data);
            break;     
		default:
			print_debug("unknown command, %d\n", port_msg->action);
			break;
		}
	return rc;
}


