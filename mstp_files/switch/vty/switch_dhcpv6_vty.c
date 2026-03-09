
#include <zebra.h>
#include <thread.h>
#include <command.h>
#include <global.h>

#include <app_types.h>
#include <port_parse.h>
#include <cmd_help.h>
#include <switch_err.h>
#include <vty_switch_err.h>
#include <err.h>

#include <ts_cli_parsing.h>
#include <utility.h>
#include <switch_cmd.h>

#include <dhcp/inet.h>
#include <sw_dhcpv6.h>




DEFUN (
    sw_dhcp6_enable,
    sw_dhcp6_enable_cmd,
    "dhcp6 mode (disable|relay)",
	CMD_DHCP6_CONFIG_STR
	"DHCPv6 mode.\n"
    "DHCPv6 disable.\n"
    "DHCPv6 relay mode.\n")
{
	int rv = CMD_SUCCESS;
	int value = 0;
	
	if(!strcmp("disable", argv[0])){
		value = DHCPv6_DISABLE;
	}else if(!strcmp("server", argv[0])){
		value = DHCPv6_SERVER_MODE;
	}else if(!strcmp("relay", argv[0])){
		value = DHCPv6_RELAY_MODE;
	}else{
		vty_out(vty, " Error DHCPv6 mode.%s", VTY_NEWLINE);
	}
	
    rv = bsp_dhcp6_enable(value);
	if(rv){		
	    VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
	}

    return CMD_SUCCESS;
}

DEFUN (
    sw_show_dhcp6_mode,
    sw_show_dhcp6_mode_cmd,
    "show dhcp6 mode",
    CMD_SHOW
	CMD_DHCP6_CONFIG_STR
	"DHCPv6 mode.\n")
{
	int rv = CMD_SUCCESS;
	int value = 0;
	
    rv = bsp_dhcp6_mode_get(&value);
	if(rv)		
	    vty_out(vty, " Error, Get DHCPv6 mode failed.%s", VTY_NEWLINE);

	switch(value){
		case DHCPv6_DISABLE:
			vty_out(vty, " DHCPv6 mode: Disable.%s", VTY_NEWLINE);
			break;
		case DHCPv6_RELAY_MODE:
			vty_out(vty, " DHCPv6 mode: Relay.%s", VTY_NEWLINE);
			break;
		case DHCPv6_SERVER_MODE:
			vty_out(vty, " DHCPv6 mode: Server.%s", VTY_NEWLINE);
			break;
		default:
			vty_out(vty, " Operation failed.%s", VTY_NEWLINE);
			break;
	}

    return CMD_SUCCESS;
}

DEFUN(
        sw_dhcp6_relay_option16_state_set,
        sw_dhcp6_relay_option16_state_set_cmd,
        "dhcp6-relay option16 state (enable|disable)",
        CMD_DHCP6_RELAY_CONFIG_STR
        "Option 16.\n"
        "State.\n"
        "Enable option16.\n"
        "Disable option16.\n"
        )   
{
        int rv = CMD_SUCCESS;
        ts_dhcpv6_msg msg={0};
        ts_dhcpv6_relay_server_entry * p_relay_server;

        p_relay_server = (ts_dhcpv6_relay_server_entry*)msg.msg;
        if(!strcmp("enable", argv[0])){
                p_relay_server->option16_state = 1;
        }else if(!strcmp("disable", argv[0])){
                p_relay_server->option16_state = 0;
        }else{
                vty_out(vty, " Invalid param.%s", VTY_NEWLINE);
                return CMD_SUCCESS;
        }   

    msg.action = CMD_SWITCH_DHCP6_RELAY_SET_OPTION_16_STAT;
        rv = bsp_dhcp6_relay_set(&msg);
        if(rv){             
            VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        }

        return rv;
}

DEFUN(
        sw_dhcp6_relay_option18_state_set,
        sw_dhcp6_relay_option18_state_set_cmd,
        "dhcp6-relay option18 state (enable|disable)",
        CMD_DHCP6_RELAY_CONFIG_STR
        "Option 18.\n"
        "State.\n"
        "Enable option18.\n"
        "Disable option18.\n"
        )   
{
        int rv = CMD_SUCCESS;
        ts_dhcpv6_msg msg={0};
        ts_dhcpv6_relay_server_entry * p_relay_server;

        p_relay_server = (ts_dhcpv6_relay_server_entry*)msg.msg;
        if(!strcmp("enable", argv[0])){
                p_relay_server->option18_state = 1;
        }else if(!strcmp("disable", argv[0])){
                p_relay_server->option18_state = 0;
        }else{
                vty_out(vty, " Invalid param.%s", VTY_NEWLINE);
                return CMD_SUCCESS;
        }   

    msg.action = CMD_SWITCH_DHCP6_RELAY_SET_OPTION_18_STAT;
        rv = bsp_dhcp6_relay_set(&msg);
        if(rv){             
            VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        }

        return rv;
}

DEFUN(
        sw_dhcp6_relay_option37_state_set,
        sw_dhcp6_relay_option37_state_set_cmd,
        "dhcp6-relay option37 state (enable|disable)",
        CMD_DHCP6_RELAY_CONFIG_STR
        "Option 37.\n"
        "State.\n"
        "Enable option37.\n"
        "Disable option37.\n"
        )
{
        int rv = CMD_SUCCESS;
        ts_dhcpv6_msg msg={0};
        ts_dhcpv6_relay_server_entry * p_relay_server;

        p_relay_server = (ts_dhcpv6_relay_server_entry*)msg.msg;
        if(!strcmp("enable", argv[0])){
                p_relay_server->option37_state = 1;
        }else if(!strcmp("disable", argv[0])){
                p_relay_server->option37_state = 0;
        }else{
                vty_out(vty, " Invalid param.%s", VTY_NEWLINE);
                return CMD_SUCCESS;
        }

    msg.action = CMD_SWITCH_DHCP6_RELAY_SET_OPTION_37_STAT;
        rv = bsp_dhcp6_relay_set(&msg);
        if(rv){         
            VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        }

        return rv;
}

DEFUN (
    sw_dhcp6_relay_interface_set,
    sw_dhcp6_relay_interface_set_cmd,
    "dhcp6-relay interface NAME",
	CMD_DHCP6_RELAY_CONFIG_STR
	"Set DHCPv6 relay interface.\n"
    "Interface name.eg, vlanif-100.\n")
{
	int rv = CMD_SUCCESS;
	int value = 0;
	ts_dhcpv6_msg msg = {0};
	ts_dhcpv6_relay_server_entry * p_relay_server;

	if(strncmp(argv[0], "vlanif-", 7)){
		vty_out(vty, " Error,invalid format of interface name.%s", VTY_NEWLINE);
		return rv;
	}

	sscanf(argv[0], "vlanif-%d", &value);
	if(value > 4094 || value < 1){
		vty_out(vty, " Error,can't find interface:%s %s", argv[0], VTY_NEWLINE);
		return rv;
	}
	p_relay_server = (ts_dhcpv6_relay_server_entry*)msg.msg;
	p_relay_server->vlan_id = value;
	
	if(argc == 2){
		rv = inet_pton(AF_INET6, argv[1], (void *)&p_relay_server->server_addr);
		if(rv < 0){
			vty_out(vty, " Error,invalid server address:%s %s", argv[1], VTY_NEWLINE);
			return rv;
		}
	}else{
		inet_pton(AF_INET6, "FF02::1:2", (void *)&p_relay_server->server_addr);
	}

	msg.action = CMD_SWITCH_DHCP6_RELAY_SET;
	rv = bsp_dhcp6_relay_set(&msg);
	if(rv){		
	    VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
	}

    return CMD_SUCCESS;
}
ALIAS(
    sw_dhcp6_relay_interface_set,
    sw_dhcp6_relay_interface_server_set_cmd,
    "dhcp6-relay interface NAME server "CMD_IP6_ADDR_FORMAT,
	CMD_DHCP6_RELAY_CONFIG_STR
	"Set DHCPv6 relay interface.\n"
	"Set DHCPv6 server\n"
    "DHCPv6 server address.\n");


DEFUN (
	sw_no_dhcp6_relay,
	sw_no_dhcp6_relay_cmd,
	"no dhcp6-relay",
	CMD_NO_PROMPT
	CMD_DHCP6_RELAY_CONFIG_STR)
{
	int rv = CMD_SUCCESS;
	int value = 0;
	ts_dhcpv6_msg msg = {0};

	msg.action = CMD_SWITCH_DHCP6_RELAY_DEL;
	rv = bsp_dhcp6_relay_del(&msg);
	if(rv)		
		vty_out(vty, " Error, DHCPv6-relay config failed![%d]%s", rv, VTY_NEWLINE);

	return CMD_SUCCESS;
}

DEFUN (
	sw_show_dhcp6_relay_interface,
	sw_show_dhcp6_relay_interface_cmd,
	"show dhcp6-relay interface",
	CMD_SHOW
	CMD_DHCP6_RELAY_CONFIG_STR
	"DHCPv6 relay interface.\n")
{
	int rv = CMD_SUCCESS;
	int value = 0;
	unsigned char ipbuf[48]={0};
	ts_dhcpv6_msg msg = {0};
	ts_dhcpv6_relay_server_entry * p_relay_server;

	msg.action = CMD_SWITCH_DHCP6_RELAY_SHOW;
	rv = bsp_dhcp6_relay_show(&msg);
	if(rv)		
		vty_out(vty, " Error, Get DHCPv6-relay config failed![%d]%s", rv, VTY_NEWLINE);

	p_relay_server = (ts_dhcpv6_relay_server_entry *)msg.msg;
	if(p_relay_server->valid){
		vty_out(vty, "--------------------------------------------------------------%s", VTY_NEWLINE);
		vty_out(vty, " %-24s : vlanif-%hu%s", "DHCPv6-relay interface", p_relay_server->vlan_id , VTY_NEWLINE);
		vty_out(vty, " %-24s : %s%s", "DHCPv6 server address", inet_ntop(AF_INET6, (const void *)&p_relay_server->server_addr, ipbuf, sizeof(ipbuf)), VTY_NEWLINE);
		vty_out(vty, "--------------------------------------------------------------%s", VTY_NEWLINE);
	}else{
		vty_out(vty, " DHCPv6-relay interface not init!%s", VTY_NEWLINE);
	}
	
	return CMD_SUCCESS;
}


int switch_dhcpv6_config_write(struct vty* vty)
{
	int rv=0, value=0;
	unsigned char ipbuf[48]={0};
	ts_dhcpv6_msg msg = {0};
	ts_dhcpv6_relay_server_entry * p_relay_server;

	vty_out(vty, "%s", VTY_NEWLINE);
	vty_out(vty, "! %s", VTY_NEWLINE);
	vty_out(vty, "![DHCPv6]%s", VTY_NEWLINE);

	rv = bsp_dhcp6_mode_get(&value);
	if(rv)		
	    return rv;

	switch(value){
		case DHCPv6_DISABLE:
			vty_out(vty, "dhcp6 mode disable %s", VTY_NEWLINE);
			break;
		case DHCPv6_RELAY_MODE:
			vty_out(vty, "dhcp6 mode relay %s", VTY_NEWLINE);
			break;
		case DHCPv6_SERVER_MODE:
			vty_out(vty, "dhcp6 mode server %s", VTY_NEWLINE);
			break;
		default:
			//vty_out(vty, " Operation failed.%s", VTY_NEWLINE);
			break;
	}
	
	msg.action = CMD_SWITCH_DHCP6_RELAY_SHOW;
	rv = bsp_dhcp6_relay_show(&msg);
	if(rv)		
		return rv;

	p_relay_server = (ts_dhcpv6_relay_server_entry *)msg.msg;

	if(p_relay_server->valid){
		vty_out(vty, "dhcp6-relay interface vlanif-%hu server %s %s", p_relay_server->vlan_id, 
				inet_ntop(AF_INET6, (const void *)&p_relay_server->server_addr, ipbuf, sizeof(ipbuf)), VTY_NEWLINE);
	}else{
		vty_out(vty, "! %s", VTY_NEWLINE);
	}
	
	vty_out(vty, "! %s", VTY_NEWLINE);

	return 0;
}

void switch_DHCPv6_vty_init(void)
{

	install_element(CONFIG_NODE, &sw_dhcp6_enable_cmd);	
	install_element(CONFIG_NODE, &sw_show_dhcp6_mode_cmd);
    install_element(CONFIG_NODE, &sw_dhcp6_relay_option16_state_set_cmd);
    install_element(CONFIG_NODE, &sw_dhcp6_relay_option18_state_set_cmd);
    install_element(CONFIG_NODE, &sw_dhcp6_relay_option37_state_set_cmd);
	install_element(CONFIG_NODE, &sw_dhcp6_relay_interface_set_cmd);
	install_element(CONFIG_NODE, &sw_dhcp6_relay_interface_server_set_cmd);
	install_element(CONFIG_NODE, &sw_no_dhcp6_relay_cmd);
	install_element(CONFIG_NODE, &sw_show_dhcp6_relay_interface_cmd);

	//Added  by Sriram@2023/4/25
	install_element(COMMON_NODE, &sw_show_dhcp6_mode_cmd);
	install_element(COMMON_NODE, &sw_show_dhcp6_relay_interface_cmd);
}




