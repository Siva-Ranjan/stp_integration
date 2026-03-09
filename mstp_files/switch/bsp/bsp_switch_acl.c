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

#include <switch_cmd.h>

#include <bcm/types.h>
#include <bcm/error.h>

#include <app_types.h>
#include <app_global.h>
#include <log.h>

#include "module_interface.h"
#include <queue_msg.h>

#include <shared/port.h>
#include <bcm/types.h>
#include <bcm/stg.h>

#include <soc/types.h>
#include <bcm/switch.h>
#include <bcm_int/common/trunk.h>
#include <bcm/stg.h>
#include <bcm/field.h>
#include <sw_acl.h>

int bsp_acl_cmd_field_init()
{
    int rv = RT_OK;
	int unit = 0;
    ipc_t rc = 0;
    sw_acl_config_msg msg;
    int len = sizeof(sw_acl_config_msg);
	msg.action = CMD_SWITCH_ACL_INIT;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
                    , (u8_t *)&msg, sizeof(sw_acl_config_msg)
                    , &rc);

    if(rv) return rv;
    return (int)rc;
}

int bsp_acl_cmd_qset_add(int type)
{
    int rv = RT_OK;
	int unit = 0;
    ipc_t rc = 0;
    sw_acl_config_msg msg;
    int len = sizeof(sw_acl_config_msg);
	msg.action = CMD_SWITCH_ACL_QSET_ADD;
	msg.acl_ac_type = type;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
                    , (u8_t *)&msg, sizeof(sw_acl_config_msg)
                    , &rc);

    if(rv) return rv;
    return (int)rc;
}

int bsp_acl_cmd_qualify_conf(bcm_field_entry_t entry_idx, int type_idx, uint16 data, uint16 mask)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;
	char qual_buf[32];
	sw_acl_config_msg msg;
	
	int len = sizeof(sw_acl_config_msg);
	memset(&msg, 0x00, sizeof(msg));
	
	msg.action = CMD_SWITCH_ACL_QUALIFY_CONF;
	
	msg.acl_entry = entry_idx;
	msg.acl_ac_type = type_idx; 	
	msg.acl_data = data;
	msg.acl_mask = mask;
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)&msg, sizeof(sw_acl_config_msg)
					, &rc);
	PRINT_LOG(PRINT_VAL, "rv[%d] rc[%d]", rv, rc);

	if(rv) return rv;
	return (int)rc;

}


int bsp_acl_cmd_create_group_entry(bcm_field_group_t group, bcm_field_entry_t entry)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;
	sw_acl_config_msg msg;
	int len = sizeof(sw_acl_config_msg);
	msg.action = CMD_SWITCH_ACL_CREATE_GROUP_ENTRY;
	msg.acl_group = group;
	msg.acl_entry = entry;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)&msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}

int bsp_acl_cmd_action_add(bcm_field_entry_t entry, int ac_type, u32_t p0, u32_t p1)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;
	sw_acl_config_msg msg;
	int len = sizeof(sw_acl_config_msg);
	msg.action = CMD_SWITCH_ACL_ACTION_ADD;
	msg.acl_entry = entry;
	msg.acl_ac_type = ac_type;
	msg.acl_p0 = p0;
	msg.acl_p1 = p1;
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)&msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}


int bsp_acl_cmd_entry_install(bcm_field_entry_t entry)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;
	sw_acl_config_msg msg;
	int len = sizeof(sw_acl_config_msg);
	msg.action = CMD_SWITCH_ACL_INSTALL;
	msg.acl_entry = entry;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)&msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}

int bsp_acl_field_group_entry_destroy(bcm_field_group_t gid, bcm_field_entry_t eid)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	
	int unit = 0;
	sw_acl_config_msg msg;
	int len = sizeof(sw_acl_config_msg);
	msg.action = CMD_SWITCH_ACL_FIELD_GROUP_DEL;
	msg.acl_group = gid;
	msg.acl_entry = eid;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)&msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}


int bsp_acl_cmd_field_group_get(bcm_field_group_t gid, sw_acl_config_msg *msg)
	
{
	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);
		
	msg->action = CMD_SWITCH_ACL_FIELD_GROUP_GET;
	msg->acl_group = gid;		
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}
	
	return rc;
}


int bsp_acl_cmd_field_action_get(bcm_field_entry_t entry_idx
		, u32_t action_type
		, sw_acl_config_msg *msg)

{
	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);
		
	msg->action = CMD_SWITCH_ACL_FIELD_ACTION_GET;
	msg->acl_entry = entry_idx;
	msg->acl_ac_type = action_type;
	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}

int bsp_switch_acl_get_id_by_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);
	
	msg->action = CMD_SWITCH_ACL_ID_GET_BY_IDX;		
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}


int bsp_switch_acl_set_id_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_ID_SET_VIA_IDX;
	PRINT_LOG(PRINT_VAL, "msg->action:%d", msg->action);
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);
	
	if(rv) return rv;
	return (int)rc;
}

int bsp_switch_acl_time_range_get_id_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_TIME_RANGE_GET_BY_IDX; 	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}


int bsp_switch_acl_time_range_get_pointer_null_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_TIME_RANGE_GET_POINTER_NULL_BY_IDX; 	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}


int bsp_switch_acl_get_installed_flag_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_GET_INSTALLED_FLAG_BY_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;


}

int bsp_switch_acl_set_installed_flag_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_SET_INSTALLED_FLAG_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}




int bsp_switch_acl_get_install_mode_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_GET_INSTALL_MODE_BY_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_switch_acl_set_install_mode_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_SET_INSTALL_MODE_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}




int bsp_switch_acl_get_install_port_bit_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_GET_INSTALL_PORT_BIT_BY_IDX; 
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_switch_acl_set_install_port_bit_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_SET_INSTALL_PORT_BIT_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}




int bsp_switch_acl_get_install_port_num_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_GET_INSTALL_PORT_NUM_BY_IDX; 
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}


int bsp_switch_acl_set_install_port_num_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_SET_INSTALL_PORT_NUM_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}



int bsp_switch_parse_pbm_to_port(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_PARSE_PBM_TO_PORT; 
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_switch_acl_packet_filter_get_table_bit_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_PACKET_FILTER_GET_TABL_BIT_BY_IDX; 
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}


int bsp_switch_acl_get_ratelimit_rate_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_GET_RATELIMIT_RATE_BY_IDX; 
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}



int bsp_switch_acl_set_ratelimit_rate_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_SET_RATELIMIT_RATE_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}

int bsp_switch_acl_get_ratelimit_burst_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_GET_RATELIMIT_BURST_BY_IDX; 
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}
int bsp_switch_acl_set_ratelimit_burst_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_SET_RATELIMIT_BURST_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}


int bsp_switch_acl_reconfig_ratelimit(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RECONFIG_RATELIMIT_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}


int bsp_switch_acl_get_outervlan_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_GET_OUTER_VLAN_BY_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_switch_acl_set_outervlan_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_SET_OUTER_VLAN_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}


int bsp_switch_acl_reconfig_outvlanid(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RECONFIG_OUTER_VLAN_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}




int bsp_switch_acl_get_qos_cos_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_GET_QOS_COS_BY_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}




int bsp_switch_acl_set_qos_cos_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_SET_QOS_COS_VIA_IDX;
	PRINT_LOG(PRINT_VAL, "msg->action:%d", msg->action);
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}

int bsp_switch_acl_reconfig_action(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RECONFIG_ACTION_VIA_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}


int bsp_switch_acl_get_qos_dscp_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_GET_QOS_DSCP_BY_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}

int bsp_switch_acl_reconfig_dscp(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RECONFIG_ACTION_DSCP_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}

int bsp_switch_acl_set_qos_dscp_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_SET_QOS_DSCP_VIA_IDX;
	PRINT_LOG(PRINT_VAL, "msg->action:%d", msg->action);
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}

int bsp_switch_acl_get_qos_ipprecedence_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_GET_QOS_IPPRECEDENCE_BY_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}

int bsp_switch_acl_set_qos_ipprecedence_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_SET_QOS_IPPRECEDENCE_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}


int bsp_switch_acl_reconfig_ippre(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RECONFIG_ACTION_IPPRE_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}

int bsp_switch_acl_get_qos_redirect_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_GET_QOS_REDIRECT_BY_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}



int bsp_switch_acl_set_qos_redirect_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_SET_QOS_REDIRECT_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}


int bsp_switch_acl_reconfig_redirect(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RECONFIG_ACTION_REDIRECT_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}

int bsp_switch_acl_get_qos_mirror_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_GET_QOS_MIRROR_BY_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}


int bsp_switch_acl_set_qos_mirror_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_SET_QOS_MIRROR_VIA_IDX;
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	if(rv) return rv;
	return (int)rc;
}



int bsp_switch_acl_reconfig_mirror(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RECONFIG_ACTION_MIRROR_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}



int bsp_switch_acl_rule_get_id_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_GET_ID_BY_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_switch_acl_rule_set_id_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_ID_VIA_IDX;
	PRINT_LOG(PRINT_VAL, "msg->action:%d", msg->action);
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;



}


int bsp_switch_acl_rule_free_pointer_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_FREE_POINTER;
	PRINT_LOG(PRINT_VAL, "msg->action:%d", msg->action);
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}


int bsp_switch_acl_rule_get_action_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_GET_ACTION_BY_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_switch_acl_rule_set_action_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_ACTION_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}


int bsp_switch_acl_rule_return_pointer_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_RETURN_POINTER_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}
int bsp_switch_acl_check_rule_match_pointer(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_CHECK_RULE_MATCH_POINTER;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}
int bsp_switch_acl_check_id_exist(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_CHECK_IDX_EXIST;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}


int bsp_switch_acl_rule_malloc_pointer_base_ip_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_MALLOC_POINTER_ADV_BASE_IP_VIA_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}



int bsp_switch_acl_rule_malloc_pointer_tos_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_MALLOC_POINTER_TOS_VIA_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_switch_acl_rule_malloc_pointer_src_port_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_MALLOC_POINTER_SRC_PORT_VIA_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_switch_acl_rule_malloc_pointer_dst_port_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_MALLOC_POINTER_DST_PORT_VIA_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}


int bsp_switch_acl_rule_malloc_pointer_ip_protocol_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_MALLOC_POINTER_IP_PRO_VIA_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_switch_acl_rule_malloc_pointer_ip_precedence_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_MALLOC_POINTER_IP_PRE_VIA_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}


int bsp_switch_acl_rule_malloc_pointer_dscp_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_MALLOC_POINTER_DSCP_VIA_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_switch_acl_rule_malloc_pointer_src_ip_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_MALLOC_POINTER_SRC_IP_VIA_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}



int bsp_switch_acl_rule_malloc_pointer_dst_ip_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_MALLOC_POINTER_DST_IP_VIA_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_switch_acl_rule_malloc_pointer_outer_vlan_id_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_MALLOC_POINTER_OUTER_VID_VIA_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_switch_acl_rule_malloc_pointer_outer_vlan_pri_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_MALLOC_POINTER_OUTER_VLAN_PRI_VIA_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_switch_acl_rule_malloc_pointer_inner_vlan_id_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_MALLOC_POINTER_INNER_VID_VIA_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_switch_acl_rule_malloc_pointer_inner_vlan_pri_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_MALLOC_POINTER_INNER_VLAN_PRI_VIA_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_switch_acl_rule_malloc_pointer_vlan_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_MALLOC_POINTER_VID_VIA_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_switch_acl_rule_malloc_pointer_eth_type_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_MALLOC_POINTER_ETH_TYPE_VIA_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_switch_acl_rule_malloc_pointer_src_mac_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_MALLOC_POINTER_SRC_MAC_VIA_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}


int bsp_switch_acl_rule_malloc_pointer_dst_mac_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_MALLOC_POINTER_DST_MAC_VIA_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}


int bsp_switch_acl_rule_set_pointer_base_src_ip_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_BASE_SRC_IP_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);
	
	PRINT_LOG(PRINT_VAL, "rv=%d", rv); 	
	if(rv) return rv;
	return (int)rc;

}

int bsp_switch_acl_rule_set_pointer_base_src_ip6_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_BASE_SRC_IP6_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);
	
	PRINT_LOG(PRINT_VAL, "rv=%d", rv); 	
	if(rv) return rv;
	return (int)rc;

}

int bsp_switch_acl_rule_set_pointer_adv_src_ip6_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_ADV_SRC_IP6_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);
	
	PRINT_LOG(PRINT_VAL, "rv=%d", rv); 	
	if(rv) return rv;
	return (int)rc;

}

int bsp_switch_acl_rule_set_pointer_adv_dst_ip6_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_ADV_DST_IP6_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);
	
	PRINT_LOG(PRINT_VAL, "rv=%d", rv); 	
	if(rv) return rv;
	return (int)rc;

}

int bsp_switch_acl_rule_set_pointer_user_defined_data_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_USER_DEF_DATA_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);
	
	PRINT_LOG(PRINT_VAL, "rv=%d", rv); 	
	if(rv) return rv;
	return (int)rc;

}


int bsp_switch_acl_rule_set_pointer_adv_tos_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_ADV_TOS_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}


int bsp_switch_acl_rule_set_pointer_adv_srcp_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_ADV_SRCP_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}


int bsp_switch_acl_rule_set_pointer_dstp_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_DSTP_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}

int bsp_switch_acl_rule_set_pointer_ip_pro_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_IP_PRO_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}

int bsp_switch_acl_rule_set_pointer_ip_pro_ipaddr_via_index(sw_acl_config_msg *msg)
{
        int rv = RT_OK;
        int unit = 0;
        ipc_t rc = 0;

        int len = sizeof(sw_acl_config_msg);
        msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_IP_PRO_IPADDR_VIA_IDX;
        rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
                                        , (u8_t *)msg, sizeof(sw_acl_config_msg)
                                        , &rc);

        if(rv) return rv;
        return (int)rc;
    
}

int bsp_switch_acl_rule_set_pointer_ip_pro_macaddr_via_index(sw_acl_config_msg *msg)
{
        int rv = RT_OK;
        int unit = 0;
        ipc_t rc = 0; 

        int len = sizeof(sw_acl_config_msg);
        msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_IP_PRO_MACADDR_VIA_IDX;
        rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
                                        , (u8_t *)msg, sizeof(sw_acl_config_msg)
                                        , &rc);

        if(rv) return rv;
        return (int)rc;
    
}

int bsp_switch_acl_rule_set_pointer_ip_precedence_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_IP_PRE_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}

int bsp_switch_acl_rule_set_pointer_dscp_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_DSCP_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}
int bsp_switch_acl_rule_set_pointer_adv_srcip_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_SRC_IP_VIA_IDX;
	//PRINT_LOG(PRINT_VAL, "msg->action:%d", msg->action);
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}

int bsp_switch_acl_rule_set_pointer_adv_dstip_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_DST_IP_VIA_IDX;
	//PRINT_LOG(PRINT_VAL, "msg->action:%d", msg->action);
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}


int bsp_switch_acl_rule_set_pointer_link_out_vlan_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_LINK_OUT_VLAN_VIA_IDX;
	//PRINT_LOG(PRINT_VAL, "msg->action:%d", msg->action);
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}

int bsp_switch_acl_rule_set_pointer_link_out_vlanpri_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_LINK_OUT_VLANPRI_VIA_IDX;
	//PRINT_LOG(PRINT_VAL, "msg->action:%d", msg->action);
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}


int bsp_switch_acl_rule_set_pointer_link_inner_vlan_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_LINK_INNER_VLAN_VIA_IDX;
	//PRINT_LOG(PRINT_VAL, "msg->action:%d", msg->action);
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}

int bsp_switch_acl_rule_set_pointer_link_inner_vlanpri_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_LINK_INNER_VLANPRI_VIA_IDX;
	//PRINT_LOG(PRINT_VAL, "msg->action:%d", msg->action);
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}

int bsp_switch_acl_rule_set_pointer_link_vlan_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_LINK_VLAN_VIA_IDX;
	//PRINT_LOG(PRINT_VAL, "msg->action:%d", msg->action);
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}

int bsp_switch_acl_rule_set_pointer_link_ethtype_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_LINK_ETHTYPE_VIA_IDX;
	//PRINT_LOG(PRINT_VAL, "msg->action:%d", msg->action);
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}

int bsp_switch_acl_rule_set_pointer_link_src_mac_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_LINK_SRC_MAC_VIA_IDX;
	//PRINT_LOG(PRINT_VAL, "msg->action:%d", msg->action);
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}

int bsp_switch_acl_rule_set_pointer_link_dst_mac_via_index(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_POINTER_LINK_DST_MAC_VIA_IDX;
	//PRINT_LOG(PRINT_VAL, "msg->action:%d", msg->action);
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;

}






int bsp_switch_acl_set_rule_merge_enable(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_MERGE_ENABLE;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}

int bsp_switch_acl_set_rule_merge_disable(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_RULE_SET_MERGE_DISABLE;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}

int bsp_switch_acl_get_rule_merge_state(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_RULE_GET_MERGE_STATE;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}


int bsp_switch_acl_check_rule_match_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_CHECK_RULE_MATCH_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_user_get_packet_filter_install_port(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_USER_PACKET_FILTER_INSTALL_PORT_GET;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}

int bsp_switch_acl_user_delete_entry_and_group(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_USER_ENTRY_GROUP_DEL;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}

int bsp_switch_acl_clear_group_id(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_GROUP_ID_CLEAR;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}

int bsp_switch_acl_user_install_entry_and_group(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_USER_ENTRY_GROUP_INSTALL;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}


int bsp_user_clear_all_packer_filter(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_USER_PACKET_FILTER_ALL_CLEAR;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}


int bsp_switch_acl_packet_filter_get_table_total_by_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_PACKET_FILTER_GET_TBL_TOTAL_BY_IDX;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}


int bsp_switch_acl_packet_filter_set_table_total_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_PACKET_FILTER_SET_TBL_TOTAL_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}

int bsp_switch_acl_packet_filter_set_table_bit_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_PACKET_FILTER_SET_TBL_BIT_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}



int bsp_switch_acl_clear_port_install(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_PORT_INSTALL_CLEAR;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}

int bsp_switch_acl_packet_filter_clear_table_bit_via_index(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_PACKET_FILTER_CLEAR_TBL_BIT_VIA_IDX;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}

int bsp_switch_acl_all_del(sw_acl_config_msg *msg)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;

	int len = sizeof(sw_acl_config_msg);
	msg->action = CMD_SWITCH_ACL_ALL_DEL;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;
}

int bsp_switch_acl_qos_conf_show(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);

	msg->action = CMD_SWITCH_ACL_QOS_CONF_SHOW;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	PRINT_LOG(PRINT_VAL, "len=%d", len);
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;


}


int bsp_switch_acl_packetfilter_conf_show(sw_acl_config_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_acl_config_msg);
	
	//PRINT_LOG(PRINT_VAL, "");
	msg->action = CMD_SWITCH_ACL_PACKETFILTER_CONF_SHOW; 
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_ACL
					, (u8_t *)msg, sizeof(sw_acl_config_msg)
					, (u8_t *)msg, &len
					, &rc);
					
	PRINT_LOG(PRINT_VAL, "len=%d", len);
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;
}




