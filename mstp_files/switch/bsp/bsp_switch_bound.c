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

#include <bcm/switch.h>
#include <bcm/knet.h>

#include "switch.h"
#include <sw_bound.h>


#if 0
int sw_bsp_inbound_ipaddr_init()
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_bound_msg *inbound_msg = NULL;
	
	inbound_msg->action = CMD_SWITCH_VLAN_INBAND_IPADDR_INIT;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_VLAN_INBAND
		    , (char *)inbound_msg, sizeof(sw_bound_msg), &rc);
	if(rv) return rv;
	return (int)rc;
	return 0;
}

#endif

int sw_bsp_inbound_ipaddr_set(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_bound_msg *inbound_msg = NULL;
	inbound_msg = (sw_bound_msg *)data;

	inbound_msg->action = CMD_SWITCH_VLAN_INBAND_IPADDR_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_VLAN_INBAND
	      , (char *)inbound_msg, sizeof(sw_bound_msg), &rc);
	if(rv) return rv;
	return (int)rc;
}

int sw_bsp_inbound_ipaddr_all_del(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_bound_msg *inbound_msg = NULL;
	inbound_msg = (sw_bound_msg *)data;
	inbound_msg->action = CMD_SWITCH_VLAN_INBAND_IPADDR_ALL_DEL;	
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_VLAN_INBAND
        , (char *)inbound_msg, sizeof(sw_bound_msg), &rc);
	if(rv) return rv;
	return (int)rc;
}

int sw_bsp_inbound_ip6addr_set(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_bound_msg *inbound_msg = NULL;
	inbound_msg = (sw_bound_msg *)data;

	inbound_msg->action = CMD_SWITCH_VLAN_INBAND_IP6ADDR_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_VLAN_INBAND
	      , (char *)inbound_msg, sizeof(sw_bound_msg), &rc);
	if(rv) return rv;
	return (int)rc;
}

int sw_bsp_inbound_ip6addr_all_del(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_bound_msg *inbound_msg = NULL;
	inbound_msg = (sw_bound_msg *)data;
	inbound_msg->action = CMD_SWITCH_VLAN_INBAND_IP6ADDR_ALL_DEL;	
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_VLAN_INBAND
        , (char *)inbound_msg, sizeof(sw_bound_msg), &rc);
	if(rv) return rv;
	return (int)rc;
}

int sw_bsp_inbound_ip6addr_show(sw_bound_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	int len = sizeof(sw_bound_msg);

	msg->action = CMD_SWITCH_VLAN_INBAND_IP6ADDR_SHOW;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_VLAN_INBAND
			, (char *)msg, sizeof(sw_bound_msg)
			, (char *)msg, &len
			, &rc);

	PRINT_LOG(PRINT_VAL,"msg:%s", msg->msg);
	PRINT_LOG(PRINT_VAL,"vlanid:%d", msg->vlanid);

	if(rv) return rv;
	return (int)rc;
}


int sw_bsp_inbound_proxy_arp_set(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;

    sw_bound_msg *inbound_msg = NULL;
    inbound_msg = (sw_bound_msg *)data;

    inbound_msg->action = CMD_SWITCH_VLAN_INBAND_PROXY_ARP_SET;

    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_VLAN_INBAND
          , (char *)inbound_msg, sizeof(sw_bound_msg), &rc);
    if(rv) return rv;
    return (int)rc;
}


int sw_bsp_inbound_ipaddr_show(sw_bound_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	int len = sizeof(sw_bound_msg);

	msg->action = CMD_SWITCH_VLAN_INBAND_IPADDR_SHOW;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_VLAN_INBAND
			, (char *)msg, sizeof(sw_bound_msg)
			, (char *)msg, &len
			, &rc);

	PRINT_LOG(PRINT_VAL,"msg:%s", msg->msg);
	PRINT_LOG(PRINT_VAL,"vlanid:%d", msg->vlanid);

	if(rv) return rv;
	return (int)rc;
}


int sw_bsp_inbound_ipaddr_cfg_write_show(sw_bound_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	int len = sizeof(sw_bound_msg);

	msg->action = CMD_SWITCH_VLAN_INBAND_IPADDR_CFG_WRITE_SHOW;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_VLAN_INBAND
			, (char *)msg, sizeof(sw_bound_msg)
			, (char *)msg, &len
			, &rc);

	PRINT_LOG(PRINT_VAL,"msg:%s", msg->msg);
	PRINT_LOG(PRINT_VAL,"vlanid:%d", msg->vlanid);

	if(rv) return rv;
	return (int)rc;
}



int sw_bsp_outbound_gwaddr_set(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_bound_msg *outbound_msg = NULL;
	outbound_msg = (sw_bound_msg *)data;

	outbound_msg->action = CMD_SWITCH_CONFIG_OUTBOUND_GWADDR_SET;
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITVH_CONFIG_OUTBAND
					, (char *)outbound_msg, sizeof(sw_bound_msg), &rc);
	if(rv) return rv;
	//printf("%s %d, rc=%d\n", __func__, __LINE__, rc);
	return (int)rc;
}


int sw_bsp_outbound_ipaddr_set(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;

	sw_bound_msg *outbound_msg = NULL;
	outbound_msg = (sw_bound_msg *)data;

    outbound_msg->action = CMD_SWITCH_CONFIG_OUTBOUND_IPADDR_SET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITVH_CONFIG_OUTBAND
                    , (char *)outbound_msg, sizeof(sw_bound_msg), &rc);
    if(rv) return rv;
    //printf("%s %d, rc=%d\n", __func__, __LINE__, rc);
    return (int)rc;
}

int sw_bsp_outbound_ipaddr_show(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;

	sw_bound_msg *msg = NULL;
	msg = (sw_bound_msg *)data;
	int len = sizeof(sw_bound_msg);

    msg->action = CMD_SWITCH_CONFIG_OUTBOUND_IPADDR_SHOW;	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITVH_CONFIG_OUTBAND
					, (char *)msg, sizeof(sw_bound_msg)
					, (char *)msg, &len
					, &rc);
	
	PRINT_LOG(PRINT_VAL,"rc:%d", rc);
    if(rv) return rv;
    return (int)rc;
}






