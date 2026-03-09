/*
 * FileName:         -bsp_switch_igmp.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           King Zhu,  Date: 2018-03-20
 * 
 */


#include <app_types.h>
#include <ipc_global.h>
#include <switch_cmd.h>

#include <sw_igmp.h>

int bsp_igmp_init()
{

	int rv = RT_OK;
	ipc_t rc = 0;
	mcast_msg msg;

	msg.action = CMD_SWITCH_IGMP_INIT;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
					, (u8_t *)&msg, sizeof(mcast_msg), &rc);
	if(rv) return rv;
	return (int)rc;
}


int bsp_igmp_addr_add(void *data)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	mcast_msg *msg = NULL;
	msg = (mcast_msg *)data;

	int len = sizeof(mcast_msg);
	msg->action = CMD_SWITCH_IGMP_ADDR_ADD;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
					, (u8_t *)msg, sizeof(mcast_msg), &rc);
	
	if(rv) return rv;
	return (int)rc;
}


int bsp_igmp_addr_del(void *data)
{

	int rv = RT_OK;
	ipc_t rc = 0;

	mcast_msg *msg = NULL;
	msg = (mcast_msg *)data;
	
	msg->action = CMD_SWITCH_IGMP_ADDR_DEL;
	PRINT_LOG(PRINT_VAL, "msg->msg[%s]", msg->msg);
	PRINT_LOG(PRINT_VAL, "msg->action[%d]", msg->action);
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
					, (u8_t *)msg, sizeof(mcast_msg), &rc);
	
	if(rv) return rv;
	return (int)rc;
}

int bsp_igmp_join(void *data)
{

	int rv = RT_OK;
	ipc_t rc = 0;

	mcast_msg *msg = NULL;
	msg = (mcast_msg *)data;

	msg->action = CMD_SWITCH_IGMP_JOIN;
	//bcm_mcast_join(unit, mac_address, vid, port,&mcaddr, &rtrpbmp);
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
					, (u8_t *)msg, sizeof(mcast_msg), &rc);

	if(rv) return rv;
	
	PRINT_LOG(PRINT_VAL, "rc[%d]", rc);
	return (int)rc;
}


int bsp_igmp_leave(void *data)
{

	int rv = RT_OK;
	ipc_t rc = 0;

	mcast_msg *msg = NULL;
	msg = (mcast_msg *)data;

	msg->action = CMD_SWITCH_IGMP_LEAVE;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
					, (u8_t *)msg, sizeof(mcast_msg), &rc);

	if(rv) return rv;
	
	PRINT_LOG(PRINT_VAL, "rc[%d]", rc);
	return (int)rc;
}

int bsp_igmp_query_flag_set(void *data)
{

	int rv = RT_OK;
	ipc_t rc = 0;

	mcast_msg *msg = NULL;
	msg = (mcast_msg *)data;

	msg->action = CMD_SWITCH_IGMP_QUERY_TIMER_SET;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
					, (u8_t *)msg, sizeof(mcast_msg), &rc);

	if(rv) return rv;
	
	PRINT_LOG(PRINT_VAL, "rc[%d]", rc);
	return (int)rc;
}

int bsp_igmp_query_flag_get(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	mcast_msg *msg = NULL;
	msg = (mcast_msg *)data;
	
	int len = sizeof(mcast_msg);
	PRINT_LOG(PRINT_VAL, "rc[%d]", rc);

	msg->action = CMD_SWITCH_IGMP_QUERY_TIMER_GET;
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
					, (char *)msg, sizeof(mcast_msg)
					, (char *)msg, &len
					, &rc);

	if(rv) return rv;
	
	PRINT_LOG(PRINT_VAL, "rc[%d]", rc);
	return (int)rc;
}

///////////////////////////////////////////////////////////////
// added by mandy @20190523

int bsp_sw_multicast_group_create(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    mcast_msg *msg = NULL;
    
    msg = (mcast_msg *)data;

    msg->action = CMD_SWITCH_MULTICAST_GROUP_CREATE;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
                    , (u8_t *)msg, sizeof(mcast_msg), &rc);

    if(rv) return rv;
    
    return (int)rc;
}

int bsp_sw_multicast_member_port_add(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    mcast_msg *msg = NULL;
    
    msg = (mcast_msg *)data;

    msg->action = CMD_SWITCH_MULTICAST_MEMBER_PORT_ADD;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
                    , (u8_t *)msg, sizeof(mcast_msg), &rc);

    if(rv) return rv;
    
    return (int)rc;
}


int bsp_sw_multicast_l2_addr_add(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    mcast_msg *msg = NULL;
    
    msg = (mcast_msg *)data;

    msg->action = CMD_SWITCH_MULTICAST_L2_ADDR_ADD;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
                    , (u8_t *)msg, sizeof(mcast_msg), &rc);

    if(rv) return rv;
    
    return (int)rc;
}

int bsp_sw_vlan_port_create(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    mcast_msg *msg = NULL;
    
    msg = (mcast_msg *)data;

    msg->action = CMD_SWITCH_DEBUG_VLAN_PORT_CREATE;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
                    , (u8_t *)msg, sizeof(mcast_msg), &rc);

    if(rv) return rv;
    
    return (int)rc;
}

int bsp_sw_vlan_port_destroy(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    mcast_msg *msg = NULL;
    
    msg = (mcast_msg *)data;

    msg->action = CMD_SWITCH_DEBUG_VLAN_PORT_DESTROY;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
                    , (u8_t *)msg, sizeof(mcast_msg), &rc);

    if(rv) return rv;
    
    return (int)rc;
}

int bsp_sw_vlan_port_show(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    mcast_msg *msg = NULL;
    
    msg = (mcast_msg *)data;

    msg->action = CMD_SWITCH_DEBUG_VLAN_PORT_SHOW;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
                    , (u8_t *)msg, sizeof(mcast_msg), &rc);

    if(rv) return rv;
    
    return (int)rc;
}

int bsp_sw_multicast_vlan_encap_get(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    mcast_msg *msg = NULL;
    
    msg = (mcast_msg *)data;

    msg->action = CMD_SWITCH_MULTICAST_VLAN_ENCAP_GET;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
                    , (u8_t *)msg, sizeof(mcast_msg), &rc);

    if(rv) return rv;
    
    return (int)rc;
}

int bsp_sw_vlan_control_vlan_set(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    mcast_msg *msg = NULL;
    
    msg = (mcast_msg *)data;

    msg->action = CMD_SWITCH_DEBUG_VLAN_CONTROL_VLAN_SET;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
                    , (u8_t *)msg, sizeof(mcast_msg), &rc);

    if(rv) return rv;
    
    return (int)rc;
}

int bsp_sw_vlan_translate_action_add(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    mcast_msg *msg = NULL;
    
    msg = (mcast_msg *)data;

    msg->action = CMD_SWITCH_DEBUG_VLAN_TRANSLATE_ACTION_ADD;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
                    , (u8_t *)msg, sizeof(mcast_msg), &rc);

    if(rv) return rv;
    
    return (int)rc;
}

int bsp_sw_port_flood_block_module(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    mcast_msg *msg = NULL;
    
    msg = (mcast_msg *)data;

    msg->action = CMD_SWITCH_DEBUG_PORT_FLOOD_BLOCK_MODULE;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
                    , (u8_t *)msg, sizeof(mcast_msg), &rc);

    if(rv) return rv;
    
    return (int)rc;
}

int bsp_sw_debug_flag_set(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    mcast_msg *msg = NULL;
    
    msg = (mcast_msg *)data;

    msg->action = CMD_SWITCH_DEBUG_FLAG_SET;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
                    , (u8_t *)msg, sizeof(mcast_msg), &rc);

    if(rv) return rv;
    
    return (int)rc;
}

int bsp_sw_debug_flag_get(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    mcast_msg *msg = NULL;
    int len = sizeof(mcast_msg);
    
    msg = (mcast_msg *)data;

    msg->action = CMD_SWITCH_DEBUG_FLAG_GET;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_IGMP
                , (char *)msg, sizeof(mcast_msg)
                , (char *)msg, &len
                , &rc);

    if(rv) return rv;

    return (int)rc;
}


