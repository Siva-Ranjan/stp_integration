/*
 * FileName:		 -bsp_switch_port.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *		set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:		   King Zhu,  Date: 2018-03-20
 * 
 */

#include <app_types.h>
#include <port_parse.h>
#include <ipc_global.h>
#include <module_interface.h>

#include <sw_port.h>
#include <switch_cmd.h>

#include <bcm/types.h>
#include <bcm/error.h>

#include <app_types.h>
#include <app_global.h>
#include <time_stamp.h>
#include <log.h>
#include "port_parse.h"

#include "module_interface.h"
#include <queue_msg.h>

#include <shared/port.h>
#include <bcm/types.h>
#include <bcm/stg.h>

#include <soc/types.h>
#include <bcm/port.h>
#include <bcm/switch.h>
#include <bcm/stat.h>
#include <bcm/trunk.h>
#include <bcm_int/common/trunk.h>
#include <bcm/stg.h>
#include <bcm/field.h>
#include <bcm/cosq.h>
#include <switch_cmd.h>

#include "switch.h"
#include <sw_knet.h>
#include <switch_drv.h>
#include <bcm/port.h>
#include <pon_onu_cmd.h>



int sw_bsp_get_port_attr(oltport pbmp, sw_port_config_msg *attr)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    int len = sizeof(sw_port_config_msg);

    if(NULL == attr)
        return RT_ERR_PARAM;
	
    attr->pbmp = pbmp;
    attr->action = CMD_SWITCH_PORT_ATTR_GET;
	//attr.port_id = attr->port_id;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                    , (u8_t *)attr, sizeof(sw_port_config_msg)
                    , (u8_t *)attr, &len
                    , &rc);	
    if(rv) return rv;
    return (int)rc;
}
int sw_bsp_get_gpon_port_attr(oltport pbmp, gpon_plat_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    int len = sizeof(time_t);
    time_t last_up_ts[SYS_PON_PORT_MAX] = {0};

    if(NULL == msg)
        return RT_ERR_PARAM;
    msg->action = SUB_ACT_GPON_OLT_UPTIME_GET;
   rv = ipc_get_exec(MODULE_PON, CMD_GPON_OLT_CFG                            
                    , (u8_t *)msg, sizeof(gpon_plat_msg)                       
                    , (u8_t *)&last_up_ts, &len                                 
                    , &rc);
    if(rv) return rv;
    return (int)rc;
}
int bsp_gpon_olt_show_port_state_link(gpon_plat_msg *msg)
{   
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    unsigned int len;

    msg->action = ACT_GPON_OLT_CFG_GET_TYPE;
    msg->sub_action = SUB_ACT_GPON_OLT_SHOW_PORT_STATE_ALL;

    rv = ipc_get_exec(MODULE_PON, CMD_GPON_OLT_CFG,
                    (unsigned char *)(msg), sizeof(gpon_plat_msg),
                    (unsigned char *)(msg), &len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return rv;
    }

    return rc;
}

int sw_bsp_set_port_attr(oltport pbm, sw_port_attr *at, u32_t port_id)
{
		int rv = RT_OK;
		ipc_t rc = 0;
		sw_port_config_msg state;
		sw_port_attr *attr = NULL;
		int len = sizeof(sw_port_config_msg);

		memset(&state, 0x00, sizeof(state));
		state.pbmp = pbm;
		state.action = CMD_SWITCH_PORT_ATTR_SET;
		attr = (sw_port_attr *)state.msg;
		state.port_id = port_id;
		memcpy(attr, at, sizeof(sw_port_attr));
		rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT
		        , (u8_t *)&state, sizeof(sw_port_config_msg)
		        , &rc);

		if(rv) return rv;
		return (int)rc;
}

int sw_bsp_set_port_storm_ctrl(oltport pbm, sw_port_storm_config *storm)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_port_config_msg msg;
    sw_port_storm_config *config = NULL;
    int len = sizeof(sw_port_config_msg);

    memset(&msg, 0x00, sizeof(msg));
    msg.pbmp = pbm;
    msg.action = CMD_SWITCH_PORT_STORM_CTRL_SET;
    config = (sw_port_storm_config *)msg.msg;
    memcpy(config, storm, sizeof(sw_port_storm_config));
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                    , (u8_t *)&msg, sizeof(sw_port_config_msg)
                    , &rc);
    if(rv) return rv;
    return (int)rc;
}

int sw_bsp_get_port_storm_ctrl(oltport pbm, sw_port_storm_config *con, int num)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_port_config_msg msg, rcv;
    int len = sizeof(sw_port_config_msg);

    memset(&msg, 0x00, sizeof(msg));
    memset(&rcv, 0x00, sizeof(rcv));
    msg.pbmp = pbm;
    msg.action = CMD_SWITCH_PORT_STORM_CTRL_GET;

    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                    , (u8_t *)&msg, sizeof(sw_port_config_msg)
                    , (u8_t *)&rcv, &len
                    , &rc);
    if(rv) return rv;
    memcpy(con, rcv.msg, num*sizeof(sw_port_storm_config));
    return (int)rc;
}

int sw_bsp_set_isolate()
{
    return IPC_OK;
}

int sw_bsp_set_port_type(oltport pbm, PORT_TYPE_t type)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_port_config_msg msg;
    int len = sizeof(sw_port_config_msg);

    memset(&msg, 0x00, sizeof(msg));
    msg.pbmp = pbm;
    msg.action = CMD_SWITCH_PORT_VLAN_TYPE_SET;
    msg.rsv = type;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                    , (u8_t *)&msg, sizeof(sw_port_config_msg)
                    , &rc);
    if(rv) return rv;
    return (int)rc;
}


int sw_bsp_set_port_default_vlan(oltport pbm, vlan_t vlan_id, u32_t port_id)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_port_config_msg msg;
    int len = sizeof(sw_port_config_msg);

    memset(&msg, 0x00, sizeof(msg));
    msg.pbmp = pbm;
    msg.action = CMD_SWITCH_PORT_PVID_SET;
    msg.rsv = vlan_id;
	msg.port_id = port_id;
	
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                    , (u8_t *)&msg, sizeof(sw_port_config_msg)
                    , &rc);	
	
	
    if(rv) return rv;
    return (int)rc;
}

int sw_bsp_get_port_default_vlan(oltport pbm, vlan_t *vlan_id, u32_t port_id)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_port_config_msg msg,recv;
    int len = sizeof(sw_port_config_msg);

    memset(&msg, 0x00, sizeof(msg));
    memset(&recv, 0x00, sizeof(recv));
    msg.pbmp = pbm;
    msg.action = CMD_SWITCH_PORT_PVID_GET;
	msg.port_id = port_id;
	
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                    , (u8_t *)&msg, sizeof(sw_port_config_msg)
                    , (u8_t *)&recv, &len
                    , &rc);
    if(rv) return rv;
    *vlan_id = recv.rsv;
    return (int)rc;
}


int sw_bsp_set_port_vlans(oltport pbm, sw_port_vlan_tab *tab, int vlan_mode)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_port_config_msg msg;
    int len = sizeof(sw_port_config_msg);
#if 1
    memset(&msg, 0x00, sizeof(msg));
    msg.pbmp = pbm;
	if(vlan_mode == 1){
    	msg.action = CMD_SWITCH_PORT_VLAN_TAG_SET;
	}else if(vlan_mode == 2){
		msg.action = CMD_SWITCH_PORT_VLAN_UNTAG_SET;
	}
    memcpy(msg.msg, tab, sizeof(sw_port_vlan_tab));

    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                    , (u8_t *)&msg, sizeof(sw_port_config_msg)
                    , (u8_t *)&msg, &len
                    , &rc);
    
    memcpy(tab, msg.msg, sizeof(sw_port_vlan_tab));
                    
    if(rv) return rv;
    //printf("%s %d, rc=%d\n", __func__, __LINE__, rc);
#endif
    return (int)rc;
}

int sw_bsp_del_port_vlans(oltport pbm, sw_port_vlan_tab *tab, int vlan_mode)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_port_config_msg msg;
    int len = sizeof(sw_port_config_msg);
#if 1
    memset(&msg, 0x00, sizeof(msg));
    msg.pbmp = pbm;
	if(vlan_mode == 1){
    	msg.action = CMD_SWITCH_PORT_VLAN_TAG_DEL;
	}else if(vlan_mode == 2){
		msg.action = CMD_SWITCH_PORT_VLAN_UNTAG_DEL;
	}
    memcpy(msg.msg, tab, sizeof(sw_port_vlan_tab));

    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                    , (u8_t *)&msg, sizeof(sw_port_config_msg)
                    , (u8_t *)&msg, &len
                    , &rc);
    
    memcpy(tab, msg.msg, sizeof(sw_port_vlan_tab));
    
    if(rv) return rv;
    //printf("%s %d, rc=%d\n", __func__, __LINE__, rc);
#endif
    return (int)rc;
}




int bsp_get_port_vlan_cfg(oltport pbm, sw_port_vlan_tab *vlan)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_port_config_msg msg,recv;
    int len = sizeof(sw_port_config_msg);

    memset(&msg, 0x00, sizeof(msg));
    memset(&recv, 0x00, sizeof(recv));
    msg.pbmp = pbm;
    msg.action = CMD_SWITCH_PORT_VLAN_CFG_GET;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                    , (u8_t *)&msg, sizeof(sw_port_config_msg)
                    , (u8_t *)&recv, &len
                    , &rc);
    if(rv) return rv;
    //if(vlan)
    memcpy(vlan, (sw_port_vlan_tab *)recv.msg, sizeof(sw_port_vlan_tab));
    return (int)rc;
}

int sw_bsp_set_port_mirror(sw_mirror_cfg *cfg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_port_config_msg msg;
    int len = sizeof(sw_port_config_msg);
    if(!cfg)
        return RT_ERR_PARAM;

    memset(&msg, 0x00, sizeof(msg));
    msg.action = CMD_SWITCH_PORT_MIRROR_SET;
    memcpy(msg.msg, cfg, sizeof(sw_mirror_cfg));
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                    , (u8_t *)&msg, sizeof(sw_port_config_msg)
                    , &rc);
    if(rv) return rv;
    return (int)rc;
}

int sw_bsp_get_port_mirror(sw_port_config_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    int len = sizeof(sw_port_config_msg);

    msg->action = CMD_SWITCH_PORT_MIRROR_GET;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                    , (u8_t *)msg, sizeof(sw_port_config_msg)
                    , (u8_t *)msg, &len
                    , &rc);
    if(rv) return rv;
	PRINT_LOG(PRINT_VAL, "msg.rsv=%d", msg->rsv);
    return (int)rc;
}

int sw_bsp_port_mirror_del(sw_mirror_cfg *cfg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_port_config_msg msg;
    int len = sizeof(sw_port_config_msg);
    if(!cfg)
        return RT_ERR_PARAM;

    memset(&msg, 0x00, sizeof(msg));
    msg.action = CMD_SWITCH_PORT_MIRROR_DEL;
    memcpy(msg.msg, cfg, sizeof(sw_mirror_cfg));
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                    , (u8_t *)&msg, sizeof(sw_port_config_msg)
                    , &rc);
    if(rv) return rv;
    return (int)rc;
}



int sw_bsp_port_counters_clear(oltport pbm, sw_port_config_msg *attr)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    int len = sizeof(sw_port_config_msg);

    attr->pbmp = pbm;
    attr->action = CMD_SWITCH_PORT_STAT_CLEAR;
	
	PRINT_LOG(PRINT_VAL, "%d", attr->port_id);
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                    , (u8_t *)attr, sizeof(sw_port_config_msg)
                    , &rc);
    if(rv) return rv;
    return (int)rc;

}

int sw_bsp_get_port_counters(oltport pbm, sw_port_config_msg *attr)
{
	int rv = RT_OK;
	ipc_t rc = 0;
	sw_port_config_msg state;
	int len = sizeof(sw_port_config_msg);

	if(NULL == attr)
		return RT_ERR_PARAM;

	memset(&state, 0x00, sizeof(state));
	state.pbmp = pbm;
	state.action = CMD_SWITCH_PORT_STAT_GET;
	state.port_id = attr->port_id;
	//state.stat_type = type;
	memcpy(state.msg, attr->msg, sizeof(attr->msg));
	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_PORT
	            , (u8_t *)&state, sizeof(sw_port_config_msg)
	            , (u8_t *)attr, &len
	            , &rc);
	if(rv) return rv;
	return (int)rc;
}

int sw_bsp_get_inoctet_outoctet_counters(port_octet *attr)
{
    int rv   = RT_OK;
    ipc_t rc = 0;
    sw_port_config_msg resp;
    sw_port_config_msg req;
    int len = sizeof(sw_port_config_msg);

    if (!attr)
        return RT_ERR_PARAM;

    memset(&req, 0, sizeof(req));
    memset(&resp, 0, sizeof(resp));

    req.action = CMD_SWITCH_INOCTET_OUTOCTET_GET;

    rv = ipc_get_exec(MODULE_SWITCH,
                      CMD_SWITCH_PORT,
                      (u8_t *)&req,
                      sizeof(req),
                      (u8_t *)&resp,
                      &len,
                      &rc);
    if (rv)
        return rv;

    memcpy(attr, resp.msg, sizeof(port_octet));

    return (int)rc;
}

int sw_bsp_get_portstat(switch_debug_msg *data, u32_t port_id)
{
	int rv = RT_OK;
	ipc_t rc = 0;
	int unit = 0;
	
	switch_debug_msg msg_snd, msg_rsv;
	int len = sizeof(sw_port_config_msg);
	
    memset(&msg_snd, 0x00, sizeof(msg_snd));
    memset(&msg_rsv, 0x00, sizeof(msg_rsv));
	
	msg_snd.action = CMD_SWITCH_BCM_SHELL_PORTSTAT_GET;
	msg_snd.port_id = port_id;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_BCM_SHELL_DEBUG
                    , (char *)&msg_snd, sizeof(switch_debug_msg)
                    , (char *)&msg_rsv, &len
                    , &rc);
	
	if(rv) return rv;
	memcpy(data, &msg_rsv, sizeof(switch_debug_msg));		
	return (int)rc;
}


int sw_bsp_set_port_rate_egress(oltport pbmp, bcm_port_t port_id, uint32 rate)
{
	int rv = RT_OK;
	ipc_t rc = 0;
	sw_port_config_msg msg;
	int len = sizeof(sw_port_config_msg);

	memset(&msg, 0x00, sizeof(msg));
	msg.pbmp 		= pbmp;
	msg.action 	= CMD_SWITCH_PORT_RATE_EGRESS_SET;
	msg.port_id = port_id;
	msg.rsv			= rate;
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT
	        , (u8_t *)&msg, sizeof(sw_port_config_msg)
	        , &rc);	
	
    if(rv) return rv;
    return (int)rc;
	
}

int sw_bsp_set_port_rate_ingress(oltport pbmp, bcm_port_t port_id, uint32 rate)
{
	int rv = RT_OK;
	ipc_t rc = 0;
	sw_port_config_msg msg;
	int len = sizeof(sw_port_config_msg);

	memset(&msg, 0x00, sizeof(msg));
	msg.pbmp 	= pbmp;
	msg.action 	= CMD_SWITCH_PORT_RATE_INGRESS_SET;
	msg.port_id = port_id;
	msg.rsv		= rate;
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT
          , (u8_t *)&msg, sizeof(sw_port_config_msg)
          , &rc);	

	if(rv) return rv;
	return (int)rc;
	
}

int sw_bsp_get_port_rate_limit(sw_port_config_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_port_config_msg);	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_PORT
	    , (u8_t *)msg, sizeof(sw_port_config_msg)
	    , (u8_t *)msg, &len
	    , &rc);
	if(rv) return rv;
	PRINT_LOG(PRINT_VAL, "port=%d type=%d type=%d", msg->port_id, msg->type, msg->rsv);
  return (int)rc;
}

int sw_bsp_port_rate_limit_del(sw_port_config_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_port_config_msg);
	msg->action = CMD_SWITCH_PORT_RATE_LIMIT_ALL_DEL;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT
					, (u8_t *)msg, sizeof(sw_port_config_msg)
					, &rc); 

	if(rv) return rv;
	return (int)rc;

}

int sw_bsp_get_port_vlan_member(oltport pbmp, sw_port_config_msg *attr)
{
	int rv = RT_OK;
    ipc_t rc = 0;
    sw_port_config_msg msg_snd,msg_rsv;
    int len = sizeof(sw_port_config_msg);

    memset(&msg_snd, 0x00, sizeof(msg_snd));
	memset(&msg_rsv, 0x00, sizeof(msg_rsv));
    msg_snd.pbmp = pbmp;
    msg_snd.action = CMD_SWITCH_PORT_VLAN_MEMBER_GET;
	msg_snd.port_id = attr->port_id;
	//msg_snd.rsv = 100;
		
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                    , (u8_t *)&msg_snd, sizeof(sw_port_config_msg)
                    , (u8_t *)&msg_rsv, &len
                    , &rc);
	
    if(rv) return rv;
	PRINT_LOG(PRINT_VAL, "msg_snd.port_id[%d], msg_rsv.rsv[%d]", msg_snd.port_id, msg_rsv.rsv);

    return (int)rc;
}


int sw_bsp_get_port_attr_show(sw_port_config_msg *attr)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    int len = sizeof(sw_port_config_msg);

    if(NULL == attr)
        return RT_ERR_PARAM;
	
    attr->action = CMD_SWITCH_PORT_ATTR_SHOW;		
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                    , (u8_t *)attr, sizeof(sw_port_config_msg)
                    , (u8_t *)attr, &len
                    , &rc);
		
		if(rv) return rv;
		return (int)rc;
}



int sw_bsp_cos_prio_queue_map_set(sw_port_config_msg *msg)
{
		int rv = RT_OK;
		ipc_t rc = 0;
		
    if(NULL == msg)
    	return RT_ERR_PARAM;
    
		int len = sizeof(sw_port_config_msg);

		msg->action = CMD_SWITCH_PORT_COS_PRI_QUEUE_MAP_SET;
		PRINT_LOG(PRINT_VAL, "msg->action=%d", msg->action);
		rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT
		        , (u8_t *)msg, sizeof(sw_port_config_msg)
		        , &rc);

		if(rv) return rv;
		return (int)rc;
}

int sw_bsp_cos_sched_weight_per_queue_set(sw_port_config_msg *msg)
{
		int rv = RT_OK;
		ipc_t rc = 0;
		
    if(NULL == msg)
    	return RT_ERR_PARAM;
    
		int len = sizeof(sw_port_config_msg);

		msg->action = CMD_SWITCH_PORT_COS_SCHED_WEIGHT_PER_QUEUE_SET;
		rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT
		        , (u8_t *)msg, sizeof(sw_port_config_msg)
		        , &rc);

		if(rv) return rv;
		return (int)rc;
}


int sw_bsp_cos_sched_mode_set(sw_port_config_msg *msg)
{
		int rv = RT_OK;
		ipc_t rc = 0;
		
    if(NULL == msg)
    	return RT_ERR_PARAM;
    
		int len = sizeof(sw_port_config_msg);

		msg->action = CMD_SWITCH_PORT_COS_SCHED_MODE_SET;
		rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT
		        , (u8_t *)msg, sizeof(sw_port_config_msg)
		        , &rc);

		if(rv) return rv;
		return (int)rc;
}

int sw_bsp_cos_port_show(sw_port_config_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    int len = sizeof(sw_port_config_msg);

    if(NULL == msg)
        return RT_ERR_PARAM;
	
    msg->action = CMD_SWITCH_PORT_COS_SHOW;		
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                    , (u8_t *)msg, sizeof(sw_port_config_msg)
                    , (u8_t *)msg, &len
                    , &rc);
		
		if(rv) return rv;
		return (int)rc;
}

//Added by vikram
int sw_bsp_dscp_mode_show(sw_port_config_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0; 
    int len = sizeof(sw_port_config_msg);

    if(NULL == msg) 
        return RT_ERR_PARAM;
    
    
    msg->action = CMD_SWITCH_DSCP_MODE_SHOW;        
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                    , (u8_t *)msg, sizeof(sw_port_config_msg)
                    , (u8_t *)msg, &len
                    , &rc);
        
                if(rv) return rv;
                return (int)rc;
}

int sw_bsp_queue_schedule_dscp_off(sw_port_config_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0; 

   print_err("Entering %s ",__func__);

    if(NULL == msg) 
        return RT_ERR_PARAM;

    int len = sizeof(sw_port_config_msg);

    msg->action = CMD_SWITCH_QUEUE_SCHEDULE_SET;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT
            , (u8_t *)msg, sizeof(sw_port_config_msg)
            , &rc); 

    if(rv) return rv;
    return (int)rc;
}



int sw_bsp_queue_schedule_set(sw_port_config_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;

    if(NULL == msg)
        return RT_ERR_PARAM;

    int len = sizeof(sw_port_config_msg);

    msg->action = CMD_SWITCH_QUEUE_SCHEDULE_SET;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT
            , (u8_t *)msg, sizeof(sw_port_config_msg)
            , &rc);

    if(rv) return rv;
    return (int)rc;
}

//Added by Vikram
int sw_bsp_queue_dscp_set(sw_port_config_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0; 

    if(NULL == msg) 
        return RT_ERR_PARAM;

    int len = sizeof(sw_port_config_msg);

    msg->action = CMD_SWITCH_QUEUE_SCHEDULE_SET;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT
            , (u8_t *)msg, sizeof(sw_port_config_msg)
            , &rc);

    if(rv) return rv;
    return (int)rc;
}




int sw_bsp_queue_schedule_get(sw_port_config_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    int len = sizeof(sw_port_config_msg);

    if(NULL == msg)
        return RT_ERR_PARAM;

    msg->action = CMD_SWITCH_QUEUE_SCHEDULE_GET;		
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                , (u8_t *)msg, sizeof(sw_port_config_msg)
                , (u8_t *)msg, &len
                , &rc);

    if(rv) return rv;
    return (int)rc;
}

int sw_bsp_vlan_translate(int port, int u_start, int c_start, int u_end, int c_end, int s_vlan)
{
    int rv;
    ipc_t rc;
    sw_port_config_msg msg;
    vlan_translate_msg *trans_msg = (vlan_translate_msg *)msg.msg;
    memset(&msg, 0, sizeof(msg));
    msg.port_id = port;
    msg.action = CMD_SWITCH_TRANSLATE_VLAN;
    
    trans_msg->port = port;
    trans_msg->u_vlan_start = u_start;
    trans_msg->c_vlan_start = c_start;
    trans_msg->u_vlan_end = u_end;
    trans_msg->c_vlan_end = c_end;
    trans_msg->s_vlan = s_vlan;

    if ((u_end - u_start) != (c_end - c_start)) {
        print_debug("ERROR: Range size mismatch! u_range=%d, c_range=%d\n",
              (u_end - u_start), (c_end - c_start));
        return RT_ERR;
    }
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT, (char *)&msg, sizeof(msg), &rc);
    return rv ? rv : rc;
}

int sw_bsp_vlan_translate_delete(int port, int u_start, int c_start, int u_end, int c_end, int s_vlan)
{
    int rv;
    ipc_t rc;
    sw_port_config_msg msg;
    vlan_translate_msg *trans_msg = (vlan_translate_msg *)msg.msg;
    
    memset(&msg, 0, sizeof(msg));
    msg.port_id = port;
    msg.action = CMD_SWITCH_TRANSLATE_VLAN_DELETE;
    
    trans_msg->port = port;
    trans_msg->u_vlan_start = u_start;
    trans_msg->c_vlan_start = c_start;
    trans_msg->u_vlan_end = u_end;
    trans_msg->c_vlan_end = c_end;
    trans_msg->s_vlan = s_vlan;

    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT, (char *)&msg, sizeof(msg), &rc);
    return rv ? rv : rc;
}

int sw_bsp_set_port_outer_tpid(int port, uint16_t tpid)
{
    int rv;
    ipc_t rc;
    sw_port_config_msg msg;
    tpid_msg *tpid_msg_ptr = (tpid_msg *)msg.msg;

    memset(&msg, 0, sizeof(msg));
    msg.port_id = port;
    msg.action = CMD_SWITCH_SET_OUTER_TPID;
    
    tpid_msg_ptr->port = port;
    tpid_msg_ptr->tpid_outer = tpid;

    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT, (char *)&msg, sizeof(msg), &rc);
    return rv ? rv : rc;
}

#if 0  /* For Future Work on TPID */
int sw_bsp_set_port_inner_tpid(int port, uint16_t tpid)
{
    int rv;
    ipc_t rc;
    sw_port_config_msg msg;
    tpid_msg *tpid_msg_ptr = (tpid_msg *)msg.msg;
    memset(&msg, 0, sizeof(msg));
    msg.port_id = port;
    msg.action = CMD_SWITCH_SET_INNER_TPID;
    
    tpid_msg_ptr->port = port;
    tpid_msg_ptr->tpid_inner = tpid;

    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT, (char *)&msg, sizeof(msg), &rc);
    return rv ? rv : rc;
}
#endif

int sw_bsp_get_port_tpid(int port, uint16_t *outer, uint16_t *inner)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_port_config_msg msg, rcv;
    int len = sizeof(sw_port_config_msg);

    memset(&msg, 0x00, sizeof(msg));
    memset(&rcv, 0x00, sizeof(rcv));
    
    msg.port_id = port;
    msg.action = CMD_SWITCH_GET_TPID;

    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_PORT
                    , (u8_t *)&msg, sizeof(sw_port_config_msg)
                    , (u8_t *)&rcv, &len
                    , &rc);
    
    if (rv) return rv;
    
    tpid_msg *tpid = (tpid_msg *)rcv.msg;
    *outer = tpid->tpid_outer;
    *inner = tpid->tpid_inner;
    
    return (int)rc;
}

int sw_bsp_get_vlan_translation_db(vlan_translation_entry **entries, int *count)
{
    ipc_t rc;
    sw_port_config_msg msg;
    unsigned int rcv_len = sizeof(sw_port_config_msg);

    memset(&msg, 0, sizeof(msg));
    msg.action = CMD_SWITCH_GET_VLAN_TRANSLATION_DB;

    *entries = malloc(sizeof(vlan_translation_entry) * MAX_TRANSLATION_ENTRIES);
    if (!*entries) {
        return IPC_ERROR;
    }

    int rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_PORT,
                         (u8_t *)&msg, sizeof(msg),
                         (u8_t *)*entries, &rcv_len,
                         &rc);

    if (rv == IPC_OK && rc == IPC_OK) {
        *count = rcv_len / sizeof(vlan_translation_entry);
        return 0;
    }

    free(*entries);
    *entries = NULL;
    return (rv != IPC_OK) ? rv : rc;
}
int sw_bsp_vlan_translate_uvlan_svlan(sw_port_config_msg *msg)
{
    int rv = RT_OK; 
    ipc_t rc = 0; 

    if(NULL == msg) 
        return RT_ERR_PARAM;

    int len = sizeof(sw_port_config_msg);
    
    msg->action = CMD_SWITCH_TRANSLATE_UVLAN_SVLAN;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT
            , (u8_t *)msg, sizeof(sw_port_config_msg)
            , &rc); 
    
    if(rv) return rv;
    return (int)rc;
}

int sw_bsp_vlan_translate_uvlan_svlan_delete(sw_port_config_msg *msg)
{
    int rv = RT_OK; 
    ipc_t rc = 0; 

    if(NULL == msg) 
        return RT_ERR_PARAM;

    int len = sizeof(sw_port_config_msg);
    
    msg->action = CMD_SWITCH_TRANSLATE_UVLAN_SVLAN_DELETE;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_PORT
            , (u8_t *)msg, sizeof(sw_port_config_msg)
            , &rc); 
    
    if(rv) return rv;
    return (int)rc;
}

 
 
