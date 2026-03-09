/*
 * FileName:		 -bsp_switch_l3_route.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *		set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:		   Arno Tyrone,  Date: 2018-12-06
 * 
 */

#include <app_types.h>
#include <port_parse.h>
#include <ipc_global.h>
#include <sw_l3_route.h>




int sw_bsp_l3_route_set(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_l3_route_msg_t *l3_route_msg = NULL;
	l3_route_msg = (sw_l3_route_msg_t *)data;

	l3_route_msg->action = CMD_SWITCH_L3_ROUTE_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_L3_ROUTE
	          , (char *)l3_route_msg, sizeof(sw_l3_route_msg_t), &rc);
	          
	if(rv) return rv;
	return (int)rc;
}

int sw_bsp_l3_route_single_del(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_l3_route_msg_t *l3_route_msg = NULL;
	l3_route_msg = (sw_l3_route_msg_t *)data;

	l3_route_msg->action = CMD_SWITCH_L3_ROUTE_SINGLE_DEL;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_L3_ROUTE
	          , (char *)l3_route_msg, sizeof(sw_l3_route_msg_t), &rc);
	          
	if(rv) return rv;
	return (int)rc;
}

int sw_bsp_l3_route_all_del(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_l3_route_msg_t *l3_route_msg = NULL;
	l3_route_msg = (sw_l3_route_msg_t *)data;

	l3_route_msg->action = CMD_SWITCH_L3_ROUTE_ALL_DEL;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_L3_ROUTE
	          , (char *)l3_route_msg, sizeof(sw_l3_route_msg_t), &rc);
	          
	if(rv) return rv;
	return (int)rc;
}

int sw_bsp_l3_route_show(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_l3_route_msg_t *l3_route_msg = NULL;
	l3_route_msg = (sw_l3_route_msg_t *)data;
	int len = sizeof(sw_l3_route_msg_t);
	
	if(NULL == l3_route_msg)
		return RT_ERR_PARAM;
		
	l3_route_msg->action = CMD_SWITCH_L3_ROUTE_ALL_SHOW;

	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_L3_ROUTE
									, (u8_t *)l3_route_msg, sizeof(sw_l3_route_msg_t)
									, (u8_t *)l3_route_msg, &len
									, &rc);
	          
	if(rv) return rv;
	return (int)rc;
}

int sw_bsp_l3_route6_set(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_l3_route_msg_t *l3_route_msg = NULL;
	l3_route_msg = (sw_l3_route_msg_t *)data;

	l3_route_msg->action = CMD_SWITCH_L3_ROUTE6_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_L3_ROUTE
	          , (char *)l3_route_msg, sizeof(sw_l3_route_msg_t), &rc);
	          
	if(rv) return rv;
	return (int)rc;
}

int sw_bsp_l3_route6_single_del(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_l3_route_msg_t *l3_route_msg = NULL;
	l3_route_msg = (sw_l3_route_msg_t *)data;

	l3_route_msg->action = CMD_SWITCH_L3_ROUTE6_SINGLE_DEL;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_L3_ROUTE
	          , (char *)l3_route_msg, sizeof(sw_l3_route_msg_t), &rc);
	          
	if(rv) return rv;
	return (int)rc;
}

int sw_bsp_l3_route6_all_del(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_l3_route_msg_t *l3_route_msg = NULL;
	l3_route_msg = (sw_l3_route_msg_t *)data;

	l3_route_msg->action = CMD_SWITCH_L3_ROUTE6_ALL_DEL;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_L3_ROUTE
	          , (char *)l3_route_msg, sizeof(sw_l3_route_msg_t), &rc);
	          
	if(rv) return rv;
	return (int)rc;
}

int sw_bsp_l3_route6_show(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_l3_route_msg_t *l3_route_msg = NULL;
	l3_route_msg = (sw_l3_route_msg_t *)data;
	int len = sizeof(sw_l3_route_msg_t);
	
	if(NULL == l3_route_msg)
		return RT_ERR_PARAM;
		
	l3_route_msg->action = CMD_SWITCH_L3_ROUTE6_ALL_SHOW;

	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_L3_ROUTE
									, (u8_t *)l3_route_msg, sizeof(sw_l3_route_msg_t)
									, (u8_t *)l3_route_msg, &len
									, &rc);
	          
	if(rv) return rv;
	return (int)rc;
}

int sw_bsp_l3_route_arp_table_clear(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;

    sw_l3_route_msg_t *l3_route_msg = NULL;
    l3_route_msg = (sw_l3_route_msg_t *)data;

    l3_route_msg->action = CMD_SWITCH_L3_ROUTE_ARP_TABLE_CLEAR;

    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_L3_ROUTE
              , (char *)l3_route_msg, sizeof(sw_l3_route_msg_t), &rc);
              
    if(rv) return rv;
    return (int)rc;
}

int sw_bsp_l3_route_show_arp_table(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;

    sw_l3_route_msg_t *l3_route_msg = NULL;
    l3_route_msg = (sw_l3_route_msg_t *)data;
    int len = sizeof(sw_l3_route_msg_t);
    
    if(NULL == l3_route_msg)
        return RT_ERR_PARAM;
        
    l3_route_msg->action = CMD_SWITCH_L3_ROUTE_SHOW_ARP_TABLE;

    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_L3_ROUTE
                                    , (u8_t *)l3_route_msg, sizeof(sw_l3_route_msg_t)
                                    , (u8_t *)l3_route_msg, &len
                                    , &rc);
              
    if(rv) return rv;
    return (int)rc;
}

int sw_bsp_zebra_route_show(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;

    sw_l3_route_msg_t *l3_route_msg = NULL;
    l3_route_msg = (sw_l3_route_msg_t *)data;
    int len = sizeof(sw_l3_route_msg_t);
    
    if(NULL == l3_route_msg)
        return RT_ERR_PARAM;
        
    l3_route_msg->action = CMD_SWITCH_ZEBRA_ROUTE_ALL_SHOW;

    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_L3_ROUTE
                                    , (u8_t *)l3_route_msg, sizeof(sw_l3_route_msg_t)
                                    , (u8_t *)l3_route_msg, &len
                                    , &rc);
              
    if(rv) return rv;
    return (int)rc;
}

int sw_bsp_zebra_route_del_one(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;

    sw_l3_route_msg_t *l3_route_msg = NULL;
    l3_route_msg = (sw_l3_route_msg_t *)data;

    l3_route_msg->action = CMD_SWITCH_ZEBRA_ROUTE_DEL_ONE;

    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_L3_ROUTE
              , (char *)l3_route_msg, sizeof(sw_l3_route_msg_t), &rc);
              
    if(rv) return rv;
    return (int)rc;
}

int sw_bsp_zebra_route_del_all(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;

    sw_l3_route_msg_t *l3_route_msg = NULL;
    l3_route_msg = (sw_l3_route_msg_t *)data;

    l3_route_msg->action = CMD_SWITCH_ZEBRA_ROUTE_DEL_ALL;

    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_L3_ROUTE
              , (char *)l3_route_msg, sizeof(sw_l3_route_msg_t), &rc);
              
    if(rv) return rv;
    return (int)rc;
}


int sw_bsp_zebra_route6_show(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_l3_route_msg_t *l3_route_msg = NULL;
	l3_route_msg = (sw_l3_route_msg_t *)data;
	int len = sizeof(sw_l3_route_msg_t);
	
	if(NULL == l3_route_msg)
		return RT_ERR_PARAM;
		
	l3_route_msg->action = CMD_SWITCH_ZEBRA_ROUTE6_ALL_SHOW;

	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_L3_ROUTE
									, (u8_t *)l3_route_msg, sizeof(sw_l3_route_msg_t)
									, (u8_t *)l3_route_msg, &len
									, &rc);
	          
	if(rv) return rv;
	return (int)rc;
}

int sw_bsp_zebra_route6_del_one(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_l3_route_msg_t *l3_route_msg = NULL;
	l3_route_msg = (sw_l3_route_msg_t *)data;

	l3_route_msg->action = CMD_SWITCH_ZEBRA_ROUTE6_DEL_ONE;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_L3_ROUTE
	          , (char *)l3_route_msg, sizeof(sw_l3_route_msg_t), &rc);
	          
	if(rv) return rv;
	return (int)rc;
}

int sw_bsp_zebra_route6_del_all(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_l3_route_msg_t *l3_route_msg = NULL;
	l3_route_msg = (sw_l3_route_msg_t *)data;

	l3_route_msg->action = CMD_SWITCH_ZEBRA_ROUTE6_DEL_ALL;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_L3_ROUTE
	          , (char *)l3_route_msg, sizeof(sw_l3_route_msg_t), &rc);
	          
	if(rv) return rv;
	return (int)rc;
}


