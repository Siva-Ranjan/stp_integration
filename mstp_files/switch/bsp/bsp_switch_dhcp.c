/*
	Create by Bert.lee at 20181130
*/
#include <log.h>
#include <app_types.h>
#include <ipc_global.h>
#include <switch_cmd.h>

#include <dhcp/ts_dhcpGlobal.h>


/*******************************************************************
 BSP dhcp init
*******************************************************************/
int bsp_dhcp_init()
{

	int rv = RT_OK;
	ipc_t rc = 0;
	ts_dhcp_msg msg;

	msg.action = CMD_SWITCH_DHCP_INIT;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_DHCP
					, (u8_t *)&msg, sizeof(ts_dhcp_msg), &rc);
	if(rv) return rv;
	return (int)rc;
}
/*******************************************************************
 BSP dhcp set
*******************************************************************/
int bsp_dhcp_mode_set(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
    ipc_t rc = IPC_OK;
	unsigned int msg_len	= sizeof(ts_dhcp_msg);
	
	msg->action = CMD_DHCP_GLOBAL_CONFIG_SET;
    msg->sub_action = CMD_DHCP_MODE_SET;
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_DHCP
					, (unsigned char *)msg, msg_len, &rc);
    
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}

int bsp_dhcp_relay_state_set(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
    ipc_t rc = IPC_OK;
	unsigned int msg_len	= sizeof(ts_dhcp_msg);
	
	msg->action = CMD_DHCP_GLOBAL_CONFIG_SET;
    msg->sub_action = CMD_DHCP_RELAY_STATE_SET;
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_DHCP
					, (unsigned char *)msg, msg_len, &rc);
    
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;	
}

int bsp_dhcp_snooping_state_set(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
    ipc_t rc = IPC_OK;
	unsigned int msg_len	= sizeof(ts_dhcp_msg);
	
	msg->action = CMD_DHCP_GLOBAL_CONFIG_SET;
    msg->sub_action = CMD_DHCP_SNOOPING_STATE_SET;
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_DHCP
					, (unsigned char *)msg, msg_len, &rc);
    
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;	
}

int  bsp_DhcpServerIpSet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
    ipc_t rc = IPC_OK;
	unsigned int msg_len	= sizeof(ts_dhcp_msg);
	
	msg->action = CMD_DHCP_GLOBAL_CONFIG_SET;
    msg->sub_action = CMD_DHCP_SERVER_IPADDR_SET;
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_DHCP
					, (unsigned char *)msg, msg_len, &rc);
    
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;		
}
int bsp_DhcpOp82StrategySet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
    ipc_t rc = IPC_OK;
	unsigned int msg_len	= sizeof(ts_dhcp_msg);

	msg->action = CMD_DHCP_GLOBAL_CONFIG_SET;
   
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_DHCP
					, (unsigned char *)msg, msg_len, &rc);
    
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
}


int bsp_DhcpPortOp60ActionSet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
    ipc_t rc = IPC_OK;
	unsigned int msg_len	= sizeof(ts_dhcp_msg);

	msg->action = CMD_DHCP_OP60_ACTION_SET;
   	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
    
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
}

int bsp_dhcp_relay_egress_port_set(ts_dhcp_msg *msg)	
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	unsigned int msg_len	= sizeof(ts_dhcp_msg);

	msg->action = CMD_DHCP_RELAY_EGRESS_PORT_SET;
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
	
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}
}

/*******************************************************************
 BSP dhcp get/show
*******************************************************************/
int bsp_dhcp_mode_get(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
    ipc_t rc = IPC_OK;
	unsigned int len;	
	
	msg->action = CMD_DHCP_GLOBAL_CONFIG_GET;
    msg->sub_action = CMD_DHCP_MODE_GET;
	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_DHCP
                    , (char *)msg, sizeof(ts_dhcp_msg)
                    , (char *)msg, &len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;	
}

int bsp_dhcp_realy_state_get(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
    ipc_t rc = IPC_OK;
	unsigned int len;	
	
	msg->action = CMD_DHCP_GLOBAL_CONFIG_GET;
    msg->sub_action = CMD_DHCP_RELAY_STATE_GET;
	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_DHCP
                    , (char *)msg, sizeof(ts_dhcp_msg)
                    , (char *)msg, &len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;	
}

int  bsp_dhcp_relay_server_ip_set(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	unsigned int msg_len	= sizeof(ts_dhcp_msg);	
	
	msg->action = CMD_DHCP_RELAY_SERVER_IP_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
    
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
	return rc;	
}

int bsp_dhcp_relay_server_ip_get(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	unsigned int len;	
	
	msg->action = CMD_DHCP_RELAY_SERVER_IP_GET;

	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (char *)msg, sizeof(ts_dhcp_msg)
					, (char *)msg, &len
					, &rc);
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}
	
	return rc;	
}

int  bsp_dhcp_relay_server_ip_del(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	unsigned int msg_len	= sizeof(ts_dhcp_msg);	
	
	msg->action = CMD_DHCP_RELAY_SERVER_IP_DEL;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
    
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
	return rc;	
}


int bsp_dhcp_snooping_state_get(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
    ipc_t rc = IPC_OK;
	unsigned int len;	
	
	msg->action = CMD_DHCP_GLOBAL_CONFIG_GET;
    msg->sub_action = CMD_DHCP_SNOOPING_STATE_GET;
	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_DHCP
                    , (char *)msg, sizeof(ts_dhcp_msg)
                    , (char *)msg, &len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;	
}

int  bsp_DhcpServerIpGet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
    ipc_t rc = IPC_OK;
	unsigned int len;	
	
	msg->action = CMD_DHCP_GLOBAL_CONFIG_GET;
    msg->sub_action = CMD_DHCP_SERVER_IPADDR_GET;
	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_DHCP
                    , (char *)msg, sizeof(ts_dhcp_msg)
                    , (char *)msg, &len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;		
}

int  bsp_DhcpOp82StrategyGet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	unsigned int len;	
	
	msg->action = CMD_DHCP_GLOBAL_CONFIG_GET;
	msg->sub_action = CMD_DHCP_OPTION82_STRATEGY_GET;
	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_DHCP
					, (char *)msg, sizeof(ts_dhcp_msg)
					, (char *)msg, &len
					, &rc);
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}
	
	return rc;		
}

int  bsp_DhcpPortOp60ActionGet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	unsigned int len;	
	
	msg->action = CMD_DHCP_OP60_ACTION_GET;

	rv = ipc_get_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (char *)msg, sizeof(ts_dhcp_msg)
					, (char *)msg, &len
					, &rc);
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}
	
	return rc;		
}

int  bsp_DhcpsmacPortGet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	unsigned int len;	
	
	msg->action = CMD_DHCP_SMAC_ADDR_PORT_GET;

	rv = ipc_get_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (char *)msg, sizeof(ts_dhcp_msg)
					, (char *)msg, &len
					, &rc);
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}
	
	return rc;		
}

int bsp_dhcp_relay_egress_port_get(ts_dhcp_msg *msg)	
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	unsigned int len;	
	
	msg->action = CMD_DHCP_RELAY_EGRESS_PORT_GET;

	rv = ipc_get_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (char *)msg, sizeof(ts_dhcp_msg)
					, (char *)msg, &len
					, &rc);
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}
	
	return rc;	

}

/*******************************************************************
 BSP dhcp del/no/undo
*******************************************************************/
int  bsp_DhcpServerIpDel(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
    ipc_t rc = IPC_OK;
	unsigned int msg_len	= sizeof(ts_dhcp_msg);
	
	msg->action = CMD_DHCP_GLOBAL_CONFIG_SET;
    msg->sub_action = CMD_DHCP_SERVER_IPADDR_DEL;
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_DHCP
					, (unsigned char *)msg, msg_len, &rc);
    
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;		
}



/*snooping trust*/
int bsp_dhcp_snooping_trust_set(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	unsigned int msg_len	= sizeof(ts_dhcp_msg);

	msg->action = CMD_DHCP_SNOOPING_TRUST_SET;
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
	
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}	
}

int bsp_dhcp_snooping_trust_get(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	unsigned int len;	
	
	msg->action = CMD_DHCP_SNOOPING_TRUST_GET;

	rv = ipc_get_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (char *)msg, sizeof(ts_dhcp_msg)
					, (char *)msg, &len
					, &rc);
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}
	
	return rc;
}

int bsp_dhcp_relay_option60_set(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	
	unsigned int msg_len	= sizeof(ts_dhcp_msg);	
	
	msg->action = CMD_DHCP_RELAY_OPTION60_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
	
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;

	}
	return rc;
}

int bsp_dhcp_relay_option60_get(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	unsigned int len;	
	
	msg->action = CMD_DHCP_RELAY_OPTION60_GET;

	rv = ipc_get_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (char *)msg, sizeof(ts_dhcp_msg)
					, (char *)msg, &len
					, &rc);
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}
	return rc;
}

int bsp_DhcpSnoopingOp82InformationSet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	
	unsigned int msg_len	= sizeof(ts_dhcp_msg);	
	
	msg->action = CMD_DHCP_SNOOPING_OP82_INFOMATION_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
	
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;

	}
	return rc;	
}

int bsp_DhcpSnoopingOp82InformationGet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	unsigned int len;	
	
	msg->action = CMD_DHCP_SNOOPING_OP82_INFOMATION_GET;

	rv = ipc_get_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (char *)msg, sizeof(ts_dhcp_msg)
					, (char *)msg, &len
					, &rc);
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}
	return rc;
}

int bsp_dhcpLocalServerStateSet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	
	unsigned int msg_len	= sizeof(ts_dhcp_msg);	
	
	msg->action = CMD_DHCP_LOCAL_SERVER_STATE_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
	
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;

	}
	return rc;		
}

int bsp_dhcpLocalServerIpSet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	
	unsigned int msg_len	= sizeof(ts_dhcp_msg);	
	
	msg->action = CMD_DHCP_LOCAL_SERVER_IPADDR_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
	
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;

	}
	return rc;	
}


int bsp_dhcpLocalServerIpPoolSet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	
	unsigned int msg_len	= sizeof(ts_dhcp_msg);	
	
	msg->action = CMD_DHCP_LOCAL_SERVER_IPPOOL_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
	
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;

	}
	return rc;	
}

int bsp_dhcpLocalServerDnsmodeSet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	
	unsigned int msg_len	= sizeof(ts_dhcp_msg);	
	
	msg->action = CMD_DHCP_LOCAL_SERVER_DNS_MODE_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
	
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;

	}
	return rc;	
}

int bsp_dhcpLocalServerGwaddrSet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	
	unsigned int msg_len	= sizeof(ts_dhcp_msg);	
	
	msg->action = CMD_DHCP_LOCAL_SERVER_GWADDR_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
	
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;

	}
	return rc;	
}

int bsp_dhcpLocalServerDomainNameSet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	
	unsigned int msg_len	= sizeof(ts_dhcp_msg);	
	
	msg->action = CMD_DHCP_LOCAL_SERVER_DOMAIN_NAME_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
	
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;

	}
	return rc;	
}

int bsp_dhcpLocalServerLeaseTimeSet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	
	unsigned int msg_len	= sizeof(ts_dhcp_msg);	
	
	msg->action = CMD_DHCP_LOCAL_SERVER_LEASE_TIME_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
	
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;

	}
	return rc;	
}

int bsp_DhcpLocalServerInfoGet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	unsigned int len;	
	
	msg->action = CMD_DHCP_LOCAL_SERVER_INFO_GET;

	rv = ipc_get_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (char *)msg, sizeof(ts_dhcp_msg)
					, (char *)msg, &len
					, &rc);
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}
	return rc;
}

int bsp_DhcpRemoteClientInfoGet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	unsigned int len;	
	
	msg->action = CMD_DHCP_REMOTE_CLIENT_INFO_GET;

	rv = ipc_get_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (char *)msg, sizeof(ts_dhcp_msg)
					, (char *)msg, &len
					, &rc);
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}
	return rc;
}
int  ts_BCMvlanshow(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	unsigned int len;	
	
	msg->action = CMD_TS_DEBUG_VLAN_SHOW;

	rv = ipc_get_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (char *)msg, sizeof(ts_dhcp_msg)
					, (char *)msg, &len
					, &rc);
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}
	return rc;	
}

bsp_DhcpRelayOp82InformationSet(ts_dhcp_msg * msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	
	unsigned int msg_len	= sizeof(ts_dhcp_msg);	
	
	msg->action = CMD_DHCP_RELAY_OPT82_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
	
	if(rv)return rv;
	return rc;
}

bsp_DhcpRelayOp82InformationSetCircuitID(ts_dhcp_msg * msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	
	unsigned int msg_len	= sizeof(ts_dhcp_msg);	
	
	msg->action = CMD_DHCP_RELAY_OPT82_SET_CIRCUIT_ID;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
	
	if(rv)return rv;
	return rc;
}

bsp_DhcpRelayOp82InformationSetRemoteID(ts_dhcp_msg * msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	
	unsigned int msg_len	= sizeof(ts_dhcp_msg);	
	
	msg->action = CMD_DHCP_RELAY_OPT82_SET_REMOTE_ID;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
	
	if(rv)return rv;
	return rc;
}

bsp_DhcpRelayOp82InformationDel(ts_dhcp_msg * msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	
	unsigned int msg_len	= sizeof(ts_dhcp_msg);	
	
	msg->action = CMD_DHCP_RELAY_OPT82_DEL;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
	
	if(rv)return rv;
	return rc;
}


bsp_DhcpRelayOp82StateSet(ts_dhcp_msg * msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	
	unsigned int msg_len	= sizeof(ts_dhcp_msg);	
	
	msg->action = CMD_DHCP_RELAY_OPT82_STATE_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
	
	if(rv)return rv;
	return rc;
}

bsp_DhcpRelayInformationShow(ts_dhcp_msg * msg)
{
	int rv = RT_OK;
	int len=0;
	ipc_t rc = IPC_OK;
	
	unsigned int msg_len	= sizeof(ts_dhcp_msg);	
	
	msg->action = CMD_DHCP_RELAY_INFO_SHOW;

	rv = ipc_get_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (char *)msg, sizeof(ts_dhcp_msg)
					, (char *)msg, &len
					, &rc);
	
	if(rv)return rv;
	return rc;
}


/*******************************************************
 Arp
********************************************************/
int bsp_ArpFwdModeSet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	
	unsigned int msg_len	= sizeof(ts_dhcp_msg);	
	
	msg->action = CMD_ARP_FORWARD_MODE_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (unsigned char *)msg, msg_len, &rc);
	
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;

	}
	return rc;	

}

int bsp_ArpFwdModeGet(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	unsigned int len;	
	
	msg->action = CMD_ARP_FORWARD_MODE_GET;

	rv = ipc_get_exec(MODULE_SWITCH, CMD_SW_DHCP_PORT_CONFIG
					, (char *)msg, sizeof(ts_dhcp_msg)
					, (char *)msg, &len
					, &rc);
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}
	return rc;	
}

/////////////////////////////////////////////////////////

int bsp_sw_dhcp_snooping_set(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = IPC_OK;
	unsigned int msg_len	= sizeof(ts_dhcp_msg);

	msg->action = CMD_SW_DHCP_SNOOPING_SET;
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_DHCP
					, (unsigned char *)msg, msg_len, &rc);
	
	if(rv){
		print_err("ipc msg failed. rv=%d\n", rv);
		return RT_ERR;
	}

	return rc;	
}

int bsp_sw_dhcp_snooping_get_all(ts_dhcp_msg *msg)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	int len = sizeof(ts_dhcp_msg);

	msg->action = CMD_SW_DHCP_SNOOPING_GET_ALL;	
	
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_DHCP
			, (char *)msg, sizeof(ts_dhcp_msg)
			, (char *)msg, &len
			, &rc);

	if(rv) return rv;
	return (int)rc;
}


