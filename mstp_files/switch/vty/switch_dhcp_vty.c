/*
	Create by Bert.lee at 20181130
*/
#include <zebra.h>
#include <thread.h>
#include <command.h>
#include <global.h>

#include <app_types.h>
#include <port_parse.h>
#include <cmd_help.h>
#include <switch_err.h>
#include <vty_switch_err.h>

#include <ts_cli_parsing.h>
#include <utility.h>
#include <switch_cmd.h>

#include <dhcp/ts_dhcpGlobal.h>
#include <dhcp/ts_dhcpStr.h>
#include <dhcp/inet.h>
#include <dhcp/dhcp.h>
#include <sw_dhcpv4.h>
#include <err.h>
#include <tsapp_macros.h>
#include <app_global.h>


#define SW_CHECK_DHCP_RV(rv)\
	switch(rv){\
		case 0:return CMD_SUCCESS;\
		case SW_VP_NONE: return CMD_SUCCESS;\
		case TS_DHCP_RE_ERROR:\
			vty_out(vty, " Error: (%d)! %s", rv, VTY_NEWLINE);\
			return CMD_SUCCESS;\
		case TS_DHCP_RE_SNOOPING_STATE_EXIST:\
			vty_out(vty, " Error: Existing DHCP snooping enabling state .(%d) %s", rv, VTY_NEWLINE);\
			return CMD_SUCCESS;\
		case TS_DHCP_RE_RELAY_STATE_EXIST:\
			vty_out(vty, " Error: Existing DHCP relay enabling state .(%d) %s", rv, VTY_NEWLINE);\
			return CMD_SUCCESS;\
		default:\
			vty_out(vty, " Error: Unknown.(%d)! %s", rv, VTY_NEWLINE);\
			return CMD_SUCCESS;\
	}
	
/* stdout printf string define*/
const char *dhcpFwdModeStr[] = {
	VTY_STR_DHCP_FWD_L2,
	VTY_STR_DHCP_REALY_L2,
    VTY_STR_DHCP_RELAY_L3,
    VTY_STR_DHCP_SNOOPING
};
const char *statePstr[] = {
	VTY_STR_STATE_DISABLED,
	VTY_STR_STATE_ENABLED
};
const char *dhcpOp82strategyStr[] = {
	VTY_DHCP_OP82_DROP_STR,
	VTY_DHCP_OP82_KEEP_STR,
	VTY_DHCP_OP82_REPLACE_STR	
};
const char *dhcpOp60actionStr[] = {
	VTY_DHCP_OP82_DROP_STR,
	VTY_DHCP_OP82_KEEP_STR,
	VTY_DHCP_OP82_REPLACE_STR	
};

const char *dhcpLServerDNSModeStr[] = {
	VTY_DHCP_DNS_MODE_NONE_STR,
	VTY_DHCP_DNS_MODE_AUTO_STR,
	VTY_DHCP_DNS_MODE_MANUAL_STR	
};

const char *option82ActionStr[] = {
	"forward-unchange",
	"forward-append",
	"forward-replace",
	"drop"
};


#ifdef TSCH_TS8010
const char *tsallPortStr[] = {
    VTY_CPU_PORT0_STR,
	VTY_PON_PORT1_STR,
	VTY_PON_PORT2_STR,
	VTY_PON_PORT3_STR,
	VTY_PON_PORT4_STR,
	VTY_PON_PORT5_STR,
	VTY_PON_PORT6_STR,
	VTY_PON_PORT7_STR,
	VTY_PON_PORT8_STR,
	VTY_PON_PORT9_STR,
	VTY_PON_PORT10_STR,
	VTY_PON_PORT11_STR,
	VTY_PON_PORT12_STR,
	VTY_PON_PORT13_STR,
	VTY_PON_PORT14_STR,
	VTY_PON_PORT15_STR,
	VTY_PON_PORT16_STR,
	VTY_GE_PORT1_STR,
	VTY_GE_PORT2_STR,
	VTY_GE_PORT3_STR,
	VTY_GE_PORT4_STR,
	VTY_XGE_PORT1_STR,
	VTY_XGE_PORT2_STR
};
#endif


#if defined(TSCH_TS8008) || defined(TSCH_TS8004)
const char *tsallPortStr[] = {
	VTY_CPU_PORT0_STR,
	VTY_PON_PORT1_STR,
	VTY_PON_PORT2_STR,
	VTY_PON_PORT3_STR,
	VTY_PON_PORT4_STR,
	VTY_PON_PORT5_STR,
	VTY_PON_PORT6_STR,
	VTY_PON_PORT7_STR,
	VTY_PON_PORT8_STR,
	VTY_GE_PORT1_STR,
	VTY_GE_PORT2_STR,
	VTY_GE_PORT3_STR,
	VTY_GE_PORT4_STR,
	VTY_XGE_PORT1_STR,
	VTY_XGE_PORT2_STR
};
#endif

const char *dhcpREgrPortStr[] = {
	VTY_GE_PORT1_STR,
	VTY_GE_PORT2_STR,
	VTY_GE_PORT3_STR,
	VTY_GE_PORT4_STR
};


int ts_vty_check_ipaddr_valid(ts_uint8 *ipaddr)
{
	//Aç±»åœ°å�?å�?27ä¸å¯ç�?
	if(ipaddr[0] == 0x0  )
	{
		printf("\r\nError: Address paragraphs 0 are not available.%s", "\r\n");
		return CMD_ERR_NO_MATCH;
	}
	else if(ipaddr[0] == 127 )
	{
		printf("\r\nError: Address paragraphs 127 are not available.%s", "\r\n");
		return CMD_ERR_NO_MATCH;
	}
	else if(ipaddr[0]>=224 &&(ipaddr[0]<240))
	{
		printf( "\r\nError: Multicast Address are not available.%s", "\r\n");
		return CMD_ERR_NO_MATCH;
	}
	else if(ipaddr[0]==225)
	{
		printf( "\r\nError: Address paragraphs 255 are not available.%s", "\r\n");
		return CMD_ERR_NO_MATCH;
	}
	
	return CMD_SUCCESS;
}

int ts_vty_check_fixmask_valid(ts_uint8 *mask)
{
	//ä½¿ç”¨å›ºå®�?55.255.255.0
	if( mask[0] == 255 &&
		mask[1] == 255 &&
		mask[2] == 255 )
	{
		printf("Error: Subnet mask must be 255.255.255.0 %s", "\r\n");
		return CMD_ERR_NO_MATCH;
	}
	
	return CMD_SUCCESS;
}

int vty_ipstr_to_numeric (const char* _str, int * _addr)
{      
	const char* index;     
 	unsigned char* addr = (unsigned char*) _addr;     
 	int isnumeric = 1;      
	int i = 3;     
 	*_addr = 0;            
 	index = _str;       
	while  ((*index) && (isnumeric)) 
 	{             
 		if (isdigit  ((unsigned char) *index))                    
  			addr [i] = addr [i] * 10 + (*index  - '0');  
		// big-endian               
		else if (*index == '.') 
		{                     
			 i --;                      
			if (i == -1) 
			isnumeric = 0;              
 		} 
		else                      
			 isnumeric = 0;              
			 index ++;       
	}              
		 if (isnumeric && i)  return -1;   // error       
		 if (isnumeric)  return 0; // successful 

}

DEFUN (
    vty_dhcp_init,
    vty_dhcp_init_cmd,
    "dhcp init",
	CMD_DHCP_CONFIG_STR
    "DHCP init configuration.\n")
{
	int rv = CMD_SUCCESS;
    rv = bsp_dhcp_init();
	if(rv)		
	    vty_out(vty, "Error dhcp init failed.%s", VTY_NEWLINE);

    return CMD_SUCCESS;
}

DEFUN (
    vty_dhcp_mode_set,
    vty_dhcp_mode_set_cmd,
    "dhcp mode l2 (forward|relay)",
	CMD_DHCP_CONFIG_STR
	CMD_DHCP_MODE_STR
	CMD_DHCP_MODE_L2_STR
	"L2 Forward.\n"
	"L2 Relay.\n")
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	unsigned char dhcp_mode;
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));	 

    if(argc == 0)/*l3 relay*/
    {
        dhcp_mode = TS_DHCP_MODE_L3_RELAY;
    }
    else if(argc == 1)
    {
        if( !strcmp("forward", argv[0]) )
    	    dhcp_mode = TS_DHCP_MODE_L2_FORWARD;
        else if( !strcmp("relay", argv[0]) )
    	    dhcp_mode = TS_DHCP_MODE_L2_RELAY;
    }
	
	dhcp_msg.msg[0] = dhcp_mode;

    rv = bsp_dhcp_mode_set(&dhcp_msg);

	if(rv)		
	    vty_out(vty, "Error dhcp mode set failed.%s", VTY_NEWLINE);
	
	
    return CMD_SUCCESS;
}

DEFUN (
    vty_dhcp_mode_set_l2,
    vty_dhcp_mode_set_l2_cmd,
    "dhcp mode l2",
	CMD_DHCP_CONFIG_STR
	CMD_DHCP_MODE_STR
	CMD_DHCP_MODE_L2_STR)
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	unsigned char dhcp_mode;
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));	 

    dhcp_mode = TS_DHCP_MODE_L2_FORWARD;

	dhcp_msg.msg[0] = dhcp_mode;

    rv = bsp_dhcp_mode_set(&dhcp_msg);

	if(rv)		
	    vty_out(vty, "Error dhcp mode set failed.%s", VTY_NEWLINE);
	
	
    return CMD_SUCCESS;
}    

ALIAS (
    vty_dhcp_mode_set,
    vty_dhcp_mode_set_l3_cmd,
    "dhcp mode l3 relay",
	CMD_DHCP_CONFIG_STR
	CMD_DHCP_MODE_STR
	CMD_DHCP_MODE_L3_STR
	"L3 Relay.\n");


DEFUN (
    vty_dhcp_mode_get,
    vty_dhcp_mode_get_cmd,
    "show dhcp mode",
	CMD_SHOW
	CMD_DHCP_CONFIG_STR
	CMD_DHCP_MODE_STR)
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	unsigned char dhcp_mode;

	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));

    rv = bsp_dhcp_mode_get(&dhcp_msg);
	if(rv)	
	{		
	    vty_out(vty, "Error dhcp forward mode get failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	dhcp_mode = dhcp_msg.msg[0];

	vty_out(vty,  "%-12s: %s %s", "DHCP Mode", dhcpFwdModeStr[dhcp_mode],VTY_NEWLINE);
    return CMD_SUCCESS;
}
	
DEFUN (
    vty_dhcp_relay_state_set,
    vty_dhcp_relay_state_set_cmd,
    "dhcp-relay state (disable|enable)",
	CMD_DHCP_RELAY_CONFIG_STR
	CMD_DHCP_RELAY_STATE_STR
	CMD_DHCP_RELAY_STATE_DISABLED_STR
	CMD_DHCP_RELAY_STATE_ENABLED_STR)
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	unsigned char dhcp_state;
	 memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	 
	 if( !strcmp("disable", argv[0]) )
	 {
		dhcp_state = TS_DHCP_STATE_DISABLED;
    }
	else if ( !strcmp("enable", argv[0]) )
	{
		dhcp_state = TS_DHCP_STATE_ENABLED;
	}
	else
	{
		vty_out(vty, "  Failure: Unknown dhcp relay state!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	//printf("vty debug==> dhcp_state = %d \r\n",dhcp_state);
	memcpy(&dhcp_msg.msg[0],&dhcp_state,sizeof(dhcp_state));
	dhcp_msg.msg[0] = dhcp_state;
	//printf("vty 11rv==> rv = %d \r\n",rv);
    rv = bsp_dhcp_relay_state_set(&dhcp_msg);
	//printf("vty 22rv==> rv = %d \r\n",rv);
	if(rv)		
	    vty_out(vty, "Error dhcp relay state set failed.%s", VTY_NEWLINE);
	
	SW_CHECK_DHCP_RV(rv);
    return CMD_SUCCESS;
}

#if 0
int IsValidIp(unsigned char *str)
{
	int i = 0;
	char a[32] = {0};
	if(str == NULL)
	{
		return TS_BOOT_FALSE;
	}
	
	if(sscanf(str,"%d.%d.%d.%d",&a[0],&a[1],&a[2],&a[3]) != 4)
	{
		return TS_BOOT_FALSE;
	}
 
	for(i = 0; i < 4; ++i)
	{
		if(a[i] < 0 || a[i] > 255)
		{
			return TS_BOOT_FALSE;
		}
	}
	return TS_BOOT_TRUE;
}
#endif 


DEFUN (
    vty_dhcp_relay_state_get,
    vty_dhcp_relay_state_get_cmd,
    "show dhcp-relay state",
	CMD_SHOW
	CMD_DHCP_RELAY_CONFIG_STR
	"state configuration.\n")
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	unsigned char dhcp_state;
	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));

    rv = bsp_dhcp_realy_state_get(&dhcp_msg);

	if(rv)	
	{		
	    vty_out(vty, "Error dhcp relay state get failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	dhcp_state = dhcp_msg.msg[0];
	vty_out(vty, "%-20s: %s %s","DHCP relay state", statePstr[dhcp_state], VTY_NEWLINE);
	
    return CMD_SUCCESS;
}

DEFUN (
    vty_dhcp_snooping_state_set,
    vty_dhcp_snooping_state_set_cmd,
    "dhcp-snooping (disable|enable)",
	CMD_DHCP_SNOOPING_CONFIG_STR
	CMD_DHCP_SNOOPING_STATE_DISABLED_STR
	CMD_DHCP_SNOOPING_STATE_ENABLED_STR)
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	unsigned char dhcp_state;
	 memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	 
	 if( !strcmp("disable", argv[0]) )
	 {
		dhcp_state = TS_DHCP_STATE_DISABLED;
    }
	else if ( !strcmp("enable", argv[0]) )
	{
		dhcp_state = TS_DHCP_STATE_ENABLED;
	}
	else
	{
		vty_out(vty, "  Failure: Unknown dhcp relay state!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	memcpy(&dhcp_msg.msg[0],&dhcp_state,sizeof(TS_DHCP_STATE));
	dhcp_msg.msg[0] = dhcp_state;

    rv = bsp_dhcp_snooping_state_set(&dhcp_msg);
	if(rv)		
	    vty_out(vty, "Error dhcp snooping state set failed.%s", VTY_NEWLINE);
	
	SW_CHECK_DHCP_RV(rv);
	
    return CMD_SUCCESS;
}

DEFUN (
    vty_dhcp_snooping_state_get,
    vty_dhcp_snooping_state_get_cmd,
    "show dhcp-snooping",
	CMD_SHOW
	CMD_DHCP_RELAY_CONFIG_STR)
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	unsigned char dhcp_state;
	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	 
    rv = bsp_dhcp_snooping_state_get(&dhcp_msg);
	//printf("debug==>rv = %d   \r\n",rv);
	if(rv)	
	{		
	    vty_out(vty, "Error dhcp snooping state get failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	dhcp_state = dhcp_msg.msg[0];
	vty_out(vty, "%-20s: %s %s","DHCP snooping state", statePstr[dhcp_state], VTY_NEWLINE);
    return CMD_SUCCESS;
}
/*dhcp-server 1-256 ip XXX.XXX.XXX.XXX*/
DEFUN (
    vty_dhcp_server_group_ip_set,
    vty_dhcp_server_group_ip_set_cmd,
    "dhcp-server "CMD_DHCP_SERVER_IP_GROUP_ID" ip A.B.C.D",
	CMD_DHCP_SERVER_CONF_STR
	CMD_DHCP_SERVER_GROUP_ID_STR
	CMD_DHCP_SERVER_IP_CONF_STR
	CMD_DHCP_SERVER_IP_ADDRESS_STR)
{
	int rv = CMD_SUCCESS;
	//int groupIdx;
	ts_dhcp_msg dhcp_msg;
	//ts_dhcp_server_group dhcp_server_ip;
	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	//memset(&dhcp_server_ip,0,sizeof(ts_dhcp_server_group));
	//printf("\r\ndebug==>%s ... %s    \r\n",argv[0],argv[1]);
	//printf("debug==>2222222 \r\n");
	dhcp_msg.groupID = atoi(argv[0]);
	//printf("debug==> dhcp_msg.groupID=%d ",dhcp_msg.groupID);
	//printf("debug==>33333 \r\n");
	strcpy(dhcp_msg.msg,argv[1]);

	//printf("\r\ndebug==> dhcp_msg.msg=%s \r\n",dhcp_msg.msg);
    rv = bsp_DhcpServerIpSet(&dhcp_msg);
	//printf("debug==>rc = %d   \r\n",rv);
	if(rv)	
	{		
	    vty_out(vty, "Error dhcp server group set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	
    return CMD_SUCCESS;
}

DEFUN (
    vty_dhcp_server_group_ip_get,
    vty_dhcp_server_group_ip_get_cmd,
    "show dhcp-server "CMD_DHCP_SERVER_IP_GROUP_ID,
	CMD_SHOW
	CMD_DHCP_SERVER_CONF_STR
	CMD_DHCP_SERVER_GROUP_ID_STR)
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	char temp_ipaddr[20]={0};
	ts_dhcp_server_group ip_info;
	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	memset(&ip_info,0,sizeof(ts_dhcp_server_group));
	
	//memset(&dhcp_server_ip,0,sizeof(ts_dhcp_server_group));
	
	 
	dhcp_msg.groupID = atoi(argv[0]);
	memcpy(dhcp_msg.msg,&ip_info,sizeof(ts_dhcp_server_group));
	//printf("debug==> dhcp_msg.groupID=%d \r\n",dhcp_msg.groupID);
    rv = bsp_DhcpServerIpGet(&dhcp_msg);
	//printf("debug==>rc = %d   \r\n",rv);
	if(rv)	
	{		
	    vty_out(vty, "Error dhcp server group get failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	memcpy(&ip_info,dhcp_msg.msg,sizeof(ts_dhcp_server_group));
	//printf("debug==> dhcp_msg.groupID=%d \r\n",dhcp_msg.groupID);
	//printf("Vty get flags = %d  \r\n",ip_info.flags);
	//printf("Vty get  --- %s\r\n",ip_info.dhcpSer_ip);
	vty_out(vty, "%-23s: %d%s","Dhcp Server Group Index",dhcp_msg.groupID, VTY_NEWLINE);
	vty_out(vty, "%-23s: %s%s","Dhcp Server Group state",(ip_info.flags==1)?"Valid":"Invalid", VTY_NEWLINE);
	vty_out(vty, "%-23s: %s%s","Dhcp Server IP Address",ip_info.dhcpSer_ip, VTY_NEWLINE);
    return CMD_SUCCESS;
}

DEFUN (
    vty_dhcp_server_group_ip_del,
    vty_dhcp_server_group_ip_del_cmd,
    "no dhcp-server "CMD_DHCP_SERVER_IP_GROUP_ID,
	CMD_NO_PROMPT
	CMD_DHCP_SERVER_CONF_STR
	CMD_DHCP_SERVER_GROUP_ID_STR)
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	char temp_ipaddr[20]={0};
	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	//memset(&dhcp_server_ip,0,sizeof(ts_dhcp_server_group));
	// printf("debug==>%s    \r\n",argv[0]);
	// printf("debug==> dhcp_msg.groupID=%d ",dhcp_msg.groupID);
	dhcp_msg.groupID = atoi(argv[0]);
	
    rv = bsp_DhcpServerIpDel(&dhcp_msg);
	//printf("debug==>rc = %d   \r\n",rv);
	if(rv)	
	{		
	    vty_out(vty, "Error dhcp server group del failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

    return CMD_SUCCESS;
}

DEFUN (
	vty_dhcp_option82_strategy_set,
	vty_dhcp_option82_strategy_set_cmd,
	"dhcp option82 strategy (drop|keep|replace)",
	CMD_DHCP_CONFIG_STR
	CMD_DHCP_OP82_CONFIG_STR
	CMD_DHCP_STRATEGY_STR
	CMD_DHCP_ACTION_DROP
	CMD_DHCP_ACTION_KEEP
	CMD_DHCP_ACTION_REPLACE)
{
	int rv = CMD_SUCCESS;
	//int groupIdx;
	ts_dhcp_msg dhcp_msg;
	unsigned char dhcp_sty;
	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));

	if( !strcmp("drop", argv[0]) )
	{
		dhcp_sty = TS_DOP82_MODE_DROP;
    }
	else if ( !strcmp("keep", argv[0]) )
	{
		dhcp_sty = TS_DOP82_MODE_KEEP;
	}
	else if(!strcmp("replace", argv[0]))
		{
			dhcp_sty = TS_DOP82_MODE_REPLACE;
		}
		else
		{
			vty_out(vty, "  Failure: Unknown dhcp action!%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}

		//memcpy(&dhcp_msg.msg[0],&dhcp_sty,sizeof(dhcp_sty));
		dhcp_msg.msg[0] = dhcp_sty;
		rv = bsp_DhcpOp82StrategySet(&dhcp_msg);
		if(rv)	
		{		
			vty_out(vty, "Error dhcp init failed.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	
		
		return CMD_SUCCESS;
}
	
DEFUN (
	vty_dhcp_option82_strategy_get,
	vty_dhcp_option82_strategy_get_cmd,
	"show dhcp option82 strategy ",
	CMD_SHOW
	CMD_DHCP_CONFIG_STR
	CMD_DHCP_OP82_CONFIG_STR
	CMD_DHCP_STRATEGY_STR)
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;

	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));

	rv = bsp_DhcpOp82StrategyGet(&dhcp_msg);
	//printf("debug==>rc = %d   \r\n",rv);
	if(rv)	
	{		
		vty_out(vty, "Error dhcp init failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	vty_out(vty, "%-22s: %s %s","DHCP Option82 strategy",dhcpOp82strategyStr[dhcp_msg.msg[0]], VTY_NEWLINE);
	
	return CMD_SUCCESS;
}
#if 0
DEFUN(vty_dhcp_relay_option82_set,
		vty_dhcp_relay_option82_set_with_forward_cmd,
		"dhcp-relay option82 (forward-append|forward-replace) (circuit-id|remote-id) (ascii-string STRING | hex-string XXXX | default)",
		CMD_DHCP_RELAY_CONFIG_STR
		"Option82 configuration.\n"
		CMD_DHCP_ACTION_FORWARD_APPEND
		CMD_DHCP_ACTION_FORWARD_REPLACE
		"Circuit ID.\n"
		"Remote ID.\n"
		CMD_DHCP_OPT82_STRING_STR
		CMD_DHCP_OPT82_STRING
		CMD_DHCP_OPT82_STRING_HEX
		CMD_DHCP_OPT82_STRING
		CMD_DHCP_OPT82_STRING_DEF
		)
{
    int rv = CMD_SUCCESS;
    int index, i;
    ts_dhcp_msg dhcp_msg={0};
    unsigned char dhcp_sty;

    //vty_out(vty, " argc=%d.%s", argc, VTY_NEWLINE);
    if(argc == 1){	//drop or unchange
        if(!strcmp("drop", argv[0])){
            dhcp_msg.relay_action = ACT_DROP;
        }else if(!strcmp("forward-unchange", argv[0])){
            dhcp_msg.relay_action = ACT_FORWARD_UNCHANGE;
        }else if(!strcmp("forward-append", argv[0])){
            dhcp_msg.relay_action = ACT_FORWARD_APPEND;
        }else if(!strcmp("forward-replace", argv[0])){
            dhcp_msg.relay_action = ACT_FORWARD_REPLACE;
        }else{
            vty_out(vty, " Invalid params.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }else if(argc == 3){        //append or replace with default
        if(!strcmp("forward-append", argv[0])){
            dhcp_msg.relay_action = ACT_FORWARD_APPEND;
        }else if(!strcmp("forward-replace", argv[0])){
            dhcp_msg.relay_action = ACT_FORWARD_REPLACE;
        }else{
            vty_out(vty, "Invalid params.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        if(!strcmp("circuit-id", argv[1])){
            dhcp_msg.option_mode = 1;
            dhcp_msg.circuit_default = 1;
        }else if(!strcmp("remote-id", argv[1])){
            dhcp_msg.option_mode = 2;
            dhcp_msg.remote_default = 1;
        }
    }else if(argc == 4){        //append or replace not default
        if(!strcmp("forward-append", argv[0])){
            dhcp_msg.relay_action = ACT_FORWARD_APPEND;
        }else if(!strcmp("forward-replace", argv[0])){
            dhcp_msg.relay_action = ACT_FORWARD_REPLACE;
        }else{
            vty_out(vty, " Invalid params.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        if(!strcmp("circuit-id", argv[1])){
            dhcp_msg.option_mode = 1;
            if(!strcmp("ascii-string", argv[2])){
                if(strlen(argv[3]) > 256){
                    vty_out(vty, " Error, The max-length is 256.%s", VTY_NEWLINE);
                    return CMD_SUCCESS;
                }
                strncpy(dhcp_msg.circuit_id, argv[3], 256);
                dhcp_msg.circuit_id_len = strlen(argv[3]);
                dhcp_msg.circuit_default = 0;
                dhcp_msg.circuit_mode = 1;
            }else if(!strcmp("hex-string", argv[2])){
                if(strlen(argv[3]) > 512){
                    vty_out(vty, " Error, The max-length is 256.%s", VTY_NEWLINE);
                    return CMD_SUCCESS;
                }
                dhcp_msg.circuit_mode = 2;
                //vty_out(vty, " strlen=%d.%s", strlen(argv[2]), VTY_NEWLINE);
                if(strlen(argv[3])%2){		//Odd number
                    if(argv[3][0]>='0' && argv[3][0]<='9'){
                        dhcp_msg.circuit_id[0] = argv[3][0] - '0';
                    }else if(argv[3][0]>='a' && argv[3][0]<='f'){
                        dhcp_msg.circuit_id[0] = (argv[3][0]-'a' + 10);
                    }else if(argv[3][0]>='A' && argv[3][0]<='F'){
                        dhcp_msg.circuit_id[0] = (argv[3][0]-'A' + 10);
                    }else{
                        vty_out(vty, " Invalid param,hex-string can't include '%c'.%s", argv[3][index], VTY_NEWLINE);
                        return CMD_SUCCESS;
                    }
                    for(index=1; index<strlen(argv[3]); index++){
                        if(index%2 == 0){	//low 4-bits
                            if(argv[3][index]>='0' && argv[3][index]<='9'){
                                dhcp_msg.circuit_id[index/2] += (argv[3][index]-'0');
                            }else if(argv[3][index]>='a' && argv[3][index]<='f'){
                                dhcp_msg.circuit_id[index/2] += (argv[3][index]-'a' + 10);
                            }else if(argv[3][index]>='A' && argv[3][index]<='F'){
                                dhcp_msg.circuit_id[index/2] += (argv[3][index]-'A' + 10);
                            }else{
                                vty_out(vty, " Invalid param,hex-string can't include '%c'.%s", argv[3][index], VTY_NEWLINE);
                                return CMD_SUCCESS;
                            }
                        }else{      //high 4-bits
                            if(argv[3][index]>='0' && argv[3][index]<='9'){
                                dhcp_msg.circuit_id[1+index/2] += (argv[3][index]-'0')<<4;
                            }else if(argv[3][index]>='a' && argv[3][index]<='f'){
                                dhcp_msg.circuit_id[1+index/2] += (argv[3][index]-'a' + 10)<<4;
                            }else if(argv[3][index]>='A' && argv[3][index]<='F'){
                                dhcp_msg.circuit_id[1+index/2] += (argv[3][index]-'A' + 10)<<4;
                            }else{
                                vty_out(vty, " Invalid param,hex-string can't include '%c'.%s", argv[3][index], VTY_NEWLINE);
                                return CMD_SUCCESS;
                            }
                        }
                    }
                    dhcp_msg.circuit_id_len = 1+index/2;
                }else{      //Even numbers
                    for(index=0; index<strlen(argv[3]); index++){
                        if(index%2 == 0){	//high 4-bits
                            if(argv[3][index]>='0' && argv[3][index]<='9'){
                                dhcp_msg.circuit_id[index/2] += (argv[3][index]-'0')<<4;
                            }else if(argv[3][index]>='a' && argv[3][index]<='f'){
                                dhcp_msg.circuit_id[index/2] += (argv[3][index]-'a' + 10)<<4;
                            }else if(argv[3][index]>='A' && argv[3][index]<='F'){
                                dhcp_msg.circuit_id[index/2] += (argv[3][index]-'A' + 10)<<4;
                            }else{
                                vty_out(vty, " Invalid param,hex-string can't include '%c'.%s", argv[3][index], VTY_NEWLINE);
                                return CMD_SUCCESS;
                            }
                        }else{		//low 4-bits
                            if(argv[3][index]>='0' && argv[3][index]<='9'){
                                dhcp_msg.circuit_id[index/2] += (argv[3][index]-'0');
                            }else if(argv[3][index]>='a' && argv[3][index]<='f'){
                                dhcp_msg.circuit_id[index/2] += (argv[3][index]-'a' + 10);
                            }else if(argv[3][index]>='A' && argv[3][index]<='F'){
                                dhcp_msg.circuit_id[index/2] += (argv[3][index]-'A' + 10);
                            }else{
                                vty_out(vty, " Invalid param,hex-string can't include '%c'.%s", argv[3][index], VTY_NEWLINE);
                                return CMD_SUCCESS;
                            }
                        }
                    }
                    dhcp_msg.circuit_id_len = index/2;
                }
            }
        }else if(!strcmp("remote-id", argv[1])){
            dhcp_msg.option_mode = 2;
            if(!strcmp("ascii-string", argv[2])){
                if(strlen(argv[3]) > 256){
                    vty_out(vty, " Error, The max-length is 256.%s", VTY_NEWLINE);
                    return CMD_SUCCESS;
                }
                strncpy(dhcp_msg.remote_id, argv[3], 256);
                dhcp_msg.remote_id_len = strlen(argv[3]);
                dhcp_msg.remote_default = 0;
                dhcp_msg.remote_mode = 1;
            }else if(!strcmp("hex-string", argv[2])){
                if(strlen(argv[3]) > 512){
                    vty_out(vty, " Error, The max-length is 256.%s", VTY_NEWLINE);
                    return CMD_SUCCESS;
                }
                dhcp_msg.remote_mode = 2;
                //vty_out(vty, " strlen=%d.%s", strlen(argv[2]), VTY_NEWLINE);
                if(strlen(argv[3])%2){      //Odd number
                    if(argv[3][0]>='0' && argv[3][0]<='9'){
                        dhcp_msg.remote_id[0] = argv[3][0] - '0';
                    }else if(argv[3][0]>='a' && argv[3][0]<='f'){
                        dhcp_msg.remote_id[0] = (argv[3][0]-'a' + 10);
                    }else if(argv[3][0]>='A' && argv[3][0]<='F'){
                        dhcp_msg.remote_id[0] = (argv[3][0]-'A' + 10);
                    }else{
                        vty_out(vty, " Invalid param,hex-string can't include '%c'.%s", argv[3][index], VTY_NEWLINE);
                        return CMD_SUCCESS;
                    }
                    for(index=1; index<strlen(argv[3]); index++){
                        if(index%2 == 0){   //low 4-bits
                            if(argv[3][index]>='0' && argv[3][index]<='9'){
                                dhcp_msg.remote_id[index/2] += (argv[3][index]-'0');
                            }else if(argv[3][index]>='a' && argv[3][index]<='f'){
                                dhcp_msg.remote_id[index/2] += (argv[3][index]-'a' + 10);
                            }else if(argv[3][index]>='A' && argv[3][index]<='F'){
                                dhcp_msg.remote_id[index/2] += (argv[3][index]-'A' + 10);
                            }else{
                                vty_out(vty, " Invalid param,hex-string can't include '%c'.%s", argv[3][index], VTY_NEWLINE);
                                return CMD_SUCCESS;
                            }
                        }else{      //high 4-bits
                            if(argv[3][index]>='0' && argv[3][index]<='9'){
                                dhcp_msg.remote_id[1+index/2] += (argv[3][index]-'0')<<4;
                            }else if(argv[3][index]>='a' && argv[3][index]<='f'){
                                dhcp_msg.remote_id[1+index/2] += (argv[3][index]-'a' + 10)<<4;
                            }else if(argv[3][index]>='A' && argv[3][index]<='F'){
                                dhcp_msg.remote_id[1+index/2] += (argv[3][index]-'A' + 10)<<4;
                            }else{
                                vty_out(vty, " Invalid param,hex-string can't include '%c'.%s", argv[3][index], VTY_NEWLINE);
                                return CMD_SUCCESS;
                            }
                        }
                    }
                    dhcp_msg.remote_id_len = 1+index/2;
                }else{	//Even numbers
                    for(index=0; index<strlen(argv[3]); index++){
                        if(index%2 == 0){   //high 4-bits
                            if(argv[3][index]>='0' && argv[3][index]<='9'){
                                dhcp_msg.remote_id[index/2] += (argv[3][index]-'0')<<4;
                            }else if(argv[3][index]>='a' && argv[3][index]<='f'){
                                dhcp_msg.remote_id[index/2] += (argv[3][index]-'a' + 10)<<4;
                            }else if(argv[3][index]>='A' && argv[3][index]<='F'){
                                dhcp_msg.remote_id[index/2] += (argv[3][index]-'A' + 10)<<4;
                            }else{
                                vty_out(vty, " Invalid param,hex-string can't include '%c'.%s", argv[3][index], VTY_NEWLINE);
                                return CMD_SUCCESS;
                            }
                        }else{      //low 4-bits
                            if(argv[3][index]>='0' && argv[3][index]<='9'){
                                dhcp_msg.remote_id[index/2] += (argv[3][index]-'0');
                            }else if(argv[3][index]>='a' && argv[3][index]<='f'){
                                dhcp_msg.remote_id[index/2] += (argv[3][index]-'a' + 10);
                            }else if(argv[3][index]>='A' && argv[3][index]<='F'){
                                dhcp_msg.remote_id[index/2] += (argv[3][index]-'A' + 10);
                            }else{
                                vty_out(vty, " Invalid param,hex-string can't include '%c'.%s", argv[3][index], VTY_NEWLINE);
                                return CMD_SUCCESS;
                            }
                        }
                    }
                    dhcp_msg.remote_id_len = index/2;
                }
            }
        }
    }else{		//error
        vty_out(vty, " Invalid params.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    rv = bsp_DhcpRelayOp82InformationSet(&dhcp_msg);
    if(rv)
    {
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}
#else
DEFUN(vty_dhcp_relay_option82_set,
		vty_dhcp_relay_option82_set_with_forward_cmd,
		"dhcp-relay option82 (drop|forward-unchange|forward-append|forward-replace)",
		CMD_DHCP_RELAY_CONFIG_STR
		"Option 82.\n"
		CMD_DHCP_ACTION_DROP
		CMD_DHCP_ACTION_FORWARD_UNTOUCH
		CMD_DHCP_ACTION_FORWARD_APPEND
		CMD_DHCP_ACTION_FORWARD_REPLACE
		)
{
    int rv = CMD_SUCCESS;
    int index, i;
    ts_dhcp_msg dhcp_msg={0};
    unsigned char dhcp_sty;

    //vty_out(vty, " argc=%d.%s", argc, VTY_NEWLINE);
    if(argc == 1){	//drop or unchange
        if(!strcmp("drop", argv[0])){
            dhcp_msg.relay_action = ACT_DROP;
        }else if(!strcmp("forward-unchange", argv[0])){
            dhcp_msg.relay_action = ACT_FORWARD_UNCHANGE;
        }else if(!strcmp("forward-append", argv[0])){
            dhcp_msg.relay_action = ACT_FORWARD_APPEND;
        }else if(!strcmp("forward-replace", argv[0])){
            dhcp_msg.relay_action = ACT_FORWARD_REPLACE;
        }else{
            vty_out(vty, " Invalid params.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }else{		//error
        vty_out(vty, " Invalid params.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    rv = bsp_DhcpRelayOp82InformationSet(&dhcp_msg);
    if(rv)
    {
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}
#endif
ALIAS (vty_dhcp_relay_option82_set,
		vty_dhcp_relay_option82_set_cmd,
		"dhcp-relay option82 (drop|forward-unchange|forward-append|forward-replace)",
		CMD_DHCP_RELAY_CONFIG_STR
		"Option 82.\n"
		CMD_DHCP_ACTION_DROP
		CMD_DHCP_ACTION_FORWARD_UNTOUCH
		CMD_DHCP_ACTION_FORWARD_APPEND
		CMD_DHCP_ACTION_FORWARD_REPLACE
		);

DEFUN(vty_dhcp_relay_option82_set_circuit_id,
		vty_dhcp_relay_option82_set_circuit_id_cmd,
		"dhcp-relay option82 circuit-id (string STRING|sysip|sysname|portname|mac|slot|subslot|port|svlan|cvlan|clientmac|ontid|ontport|ontsn|gemport)",
		CMD_DHCP_RELAY_CONFIG_STR
		"Option82 configuration.\n"
		"Circuit ID.\n"
		CMD_DHCP_OPT82_STRING_STR
		CMD_DHCP_OPT82_STRING
		CMD_DHCP_OPT82_SYSIP
		CMD_DHCP_OPT82_SYSNAME
		CMD_DHCP_OPT82_PORTNAME
		CMD_DHCP_OPT82_MAC
		CMD_DHCP_OPT82_SLOT
		CMD_DHCP_OPT82_SUBSLOT
		CMD_DHCP_OPT82_PORT
		CMD_DHCP_OPT82_SVLAN
		CMD_DHCP_OPT82_CVLAN
		CMD_DHCP_OPT82_CLIENTMAC
		CMD_DHCP_OPT82_ONTID
		CMD_DHCP_OPT82_ONTPORT
		CMD_DHCP_OPT82_ONTSN
		CMD_DHCP_OPT82_GEMPORT
		
		)
{
    int rv = CMD_SUCCESS;
    int index, i;
    ts_dhcp_msg dhcp_msg={0};
    unsigned char dhcp_sty;

    if(argc == 1){	//drop or unchange
        if(!strcmp("sysip", argv[0])){
            dhcp_msg.circuit_key = 2;
        }else if(!strcmp("sysname", argv[0])){
            dhcp_msg.circuit_key = 3;
        }else if(!strcmp("svlan", argv[0])){
            dhcp_msg.circuit_key = 4;
        }else if(!strcmp("cvlan", argv[0])){
            dhcp_msg.circuit_key = 5;
        }else if(!strcmp("slot", argv[0])){
            dhcp_msg.circuit_key = 6;
        }else if(!strcmp("subslot", argv[0])){
            dhcp_msg.circuit_key = 7;
        }else if(!strcmp("mac", argv[0])){
            dhcp_msg.circuit_key = 8;
        }else if(!strcmp("port", argv[0])){
            dhcp_msg.circuit_key = 9;
        }else if(!strcmp("portname", argv[0])){
            dhcp_msg.circuit_key = 10;
        }else if(!strcmp("clientmac", argv[0])){
            dhcp_msg.circuit_key = 11;
        }else if(!strcmp("ontid", argv[0])){
            dhcp_msg.circuit_key = 12;
        }else if(!strcmp("ontport", argv[0])){
            dhcp_msg.circuit_key = 13;
        }else if(!strcmp("ontsn", argv[0])){
            dhcp_msg.circuit_key = 14;
        }else if(!strcmp("gemport", argv[0])){
            dhcp_msg.circuit_key = 15;
        }else{
            vty_out(vty, " Invalid params.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }else if(argc == 2){        //append or replace with default
        if(!strcmp("string", argv[0])){
            if(strlen(argv[1]) > 256){
                vty_out(vty, " Error, The max-length is 256.%s", VTY_NEWLINE);
                return CMD_SUCCESS;
            }
            strncpy(dhcp_msg.circuit_id, argv[1], 256);
            dhcp_msg.circuit_id_len = strlen(argv[1]);
            dhcp_msg.circuit_key = 1;
        }
    }else{      //error
        vty_out(vty, " Invalid params.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    rv = bsp_DhcpRelayOp82InformationSetCircuitID(&dhcp_msg);
    if(rv)
    {
    VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
    return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN(vty_dhcp_relay_option82_set_remote_id,
		vty_dhcp_relay_option82_set_remote_id_cmd,
		"dhcp-relay option82 remote-id (string STRING|sysip|sysname|portname|mac|slot|subslot|port|svlan|cvlan|clientmac|ontid|ontport|ontsn|gemport)",
		CMD_DHCP_RELAY_CONFIG_STR
		"Option82 configuration.\n"
		"Remote ID.\n"
		CMD_DHCP_OPT82_STRING_STR
		CMD_DHCP_OPT82_STRING
		CMD_DHCP_OPT82_SYSIP
		CMD_DHCP_OPT82_SYSNAME
		CMD_DHCP_OPT82_PORTNAME
		CMD_DHCP_OPT82_MAC
		CMD_DHCP_OPT82_SLOT
		CMD_DHCP_OPT82_SUBSLOT
		CMD_DHCP_OPT82_PORT
		CMD_DHCP_OPT82_SVLAN
		CMD_DHCP_OPT82_CVLAN
		CMD_DHCP_OPT82_CLIENTMAC
		CMD_DHCP_OPT82_ONTID
		CMD_DHCP_OPT82_ONTPORT
		CMD_DHCP_OPT82_ONTSN
		CMD_DHCP_OPT82_GEMPORT
		
		)
{
    int rv = CMD_SUCCESS;
    int index, i;
    ts_dhcp_msg dhcp_msg={0};
    unsigned char dhcp_sty;

    if(argc == 1){	//drop or unchange
        if(!strcmp("sysip", argv[0])){
            dhcp_msg.remote_key = 2;
        }else if(!strcmp("sysname", argv[0])){
            dhcp_msg.remote_key = 3;
        }else if(!strcmp("svlan", argv[0])){
            dhcp_msg.remote_key = 4;
        }else if(!strcmp("cvlan", argv[0])){
            dhcp_msg.remote_key = 5;
        }else if(!strcmp("slot", argv[0])){
            dhcp_msg.remote_key = 6;
        }else if(!strcmp("subslot", argv[0])){
            dhcp_msg.remote_key = 7;
        }else if(!strcmp("mac", argv[0])){
            dhcp_msg.remote_key = 8;
        }else if(!strcmp("port", argv[0])){
            dhcp_msg.remote_key = 9;
        }else if(!strcmp("portname", argv[0])){
            dhcp_msg.remote_key = 10;
        }else if(!strcmp("clientmac", argv[0])){
            dhcp_msg.remote_key = 11;
        }else if(!strcmp("ontid", argv[0])){
            dhcp_msg.remote_key = 12;
        }else if(!strcmp("ontport", argv[0])){
            dhcp_msg.remote_key = 13;
        }else if(!strcmp("ontsn", argv[0])){
            dhcp_msg.remote_key = 14;
        }else if(!strcmp("gemport", argv[0])){
            dhcp_msg.remote_key = 15;
        }else{
            vty_out(vty, " Invalid params.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }else if(argc == 2){        //append or replace with default
        if(!strcmp("string", argv[0])){
            if(strlen(argv[1]) > 256){
                vty_out(vty, " Error, The max-length is 256.%s", VTY_NEWLINE);
                return CMD_SUCCESS;
            }
            strncpy(dhcp_msg.remote_id, argv[1], 256);
            dhcp_msg.remote_id_len = strlen(argv[1]);
            dhcp_msg.remote_key = 1;
        }
    }else{      //error
        vty_out(vty, " Invalid params.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    rv = bsp_DhcpRelayOp82InformationSetRemoteID(&dhcp_msg);
    if(rv)
    {
    VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
    return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN(
	vty_dhcp_relay_option82_del,
	vty_dhcp_relay_option82_del_cmd,
	"no dhcp-relay option82 information",
	CMD_NO_STR
	CMD_DHCP_RELAY_CONFIG_STR
	"Option 82.\n"
	"IConfiguration of option82"
	)
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg={0};
	ts_dhcpv4_relay_server_entry * server_entry;

	rv = bsp_DhcpRelayOp82InformationDel(&dhcp_msg);
	if(rv){		
	    VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
	}

	return rv;
}

DEFUN(
	vty_dhcp_relay_option82_state_set,
	vty_dhcp_relay_option82_state_set_cmd,
	"dhcp-relay option82 state (enable|disable)",
	CMD_DHCP_RELAY_CONFIG_STR
	"Option 82.\n"
	"State.\n"
	"Enable option82.\n"
	"Disable option82.\n"
	)
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg={0};
	ts_dhcpv4_relay_server_entry * server_entry;

	server_entry = (ts_dhcpv4_relay_server_entry *)dhcp_msg.msg;
	if(!strcmp("enable", argv[0])){
		server_entry->option82_state = 1;
	}else if(!strcmp("disable", argv[0])){
		server_entry->option82_state = 0;
	}else{
		vty_out(vty, " Invalid param.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	rv = bsp_DhcpRelayOp82StateSet(&dhcp_msg);
	if(rv){		
	    VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
	}

	return rv;
}

DEFUN(
	vty_dhcp_relay_show,
	vty_dhcp_relay_show_cmd,
	"show dhcp-relay configuration",
	CMD_SHOW
	CMD_DHCP_RELAY_CONFIG_STR
	"Configuration of dhcp-relay"
	)
{
	int rv = CMD_SUCCESS;
	int index;
	unsigned char ipbuf[20]={0};
	ts_dhcp_msg dhcp_msg={0};
	ts_dhcpv4_relay_server_entry * p_relay_server;
    unsigned char dhcp_mode;
    
    rv = bsp_dhcp_mode_get(&dhcp_msg);
    if(rv)  
    {       
        vty_out(vty, "Error dhcp forward mode get failed.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    dhcp_mode = dhcp_msg.msg[0];    
    
    memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	rv = bsp_DhcpRelayInformationShow(&dhcp_msg);
	if(rv){		
	    VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
		return rv;
	}

	p_relay_server = (ts_dhcpv4_relay_server_entry *)dhcp_msg.msg;
	vty_out(vty, "----------------------------------------------%s", VTY_NEWLINE);
    //vty_out(vty,  "%-12s: %s %s", " DHCP Mode", dhcpFwdModeStr[dhcp_mode],VTY_NEWLINE);
    
	if(dhcp_msg.rsv == 0){
		vty_out(vty, " DHCPv4-relay state : Disabled%s", VTY_NEWLINE);
	}else{	    
		vty_out(vty, " %-24s : %s%s", "DHCPv4-relay mode", dhcpFwdModeStr[dhcp_mode], VTY_NEWLINE);        
        
        if(dhcp_mode == TS_DHCP_MODE_L2_RELAY)
        {
    		unsigned int phy_port = if_panel_to_sw(p_relay_server->portid);
            char convert[32] = {0};
    		//switch_vty_port_convert_by_port_get(phy_port, convert);
    		convert_port_phy_id_to_str(convert, phy_port);            
            //vty_out(vty, " %-24s : %s", "DHCPv4-relay interface", VTY_NEWLINE);
            vty_out(vty, " %-24s : %s%s", "DHCPv4 egress-port", convert, VTY_NEWLINE);
        }
        else if(dhcp_mode == TS_DHCP_MODE_L3_RELAY)
        {
    		if(p_relay_server->vlan_id){
    			vty_out(vty, " %-24s : vlanif-%hu%s", "DHCPv4-relay interface", p_relay_server->vlan_id , VTY_NEWLINE);			
    			vty_out(vty, " %-24s : %s%s", "DHCPv4 server address", inet_ntop(AF_INET, (const void *)&p_relay_server->server_addr, ipbuf, sizeof(ipbuf)), VTY_NEWLINE);
    		}else{
    			vty_out(vty, " %-24s : %s", "DHCPv4-relay interface", VTY_NEWLINE);
    			vty_out(vty, " %-24s : %s", "DHCPv4 server address", VTY_NEWLINE);
    		}
        }
		if(p_relay_server->option82_state){
			vty_out(vty, " %-24s : %s%s", "Option82 state", "Enabled", VTY_NEWLINE);
			vty_out(vty, " %-24s : %s%s", "Option82 action", option82ActionStr[p_relay_server->option82_mode], VTY_NEWLINE);
			if(!p_relay_server->circuit_default){
			    if(p_relay_server->circuit_key){
                    switch(p_relay_server->circuit_key)
                    {
                        case 1:
                            vty_out(vty, " %-24s : %s%s", "Circuit-ID state", "string", VTY_NEWLINE);
                            break;
                        case 2:     //sysip
                            vty_out(vty, " %-24s : %s%s", "Circuit-ID state", "sysip", VTY_NEWLINE);
                            break;
                        case 3:     //sysname
                            vty_out(vty, " %-24s : %s%s", "Circuit-ID state", "sysname", VTY_NEWLINE);
                            break;
                        case 4:     //svlan
                            vty_out(vty, " %-24s : %s%s", "Circuit-ID state", "svlan", VTY_NEWLINE);
                            break;
                        case 5:     //cvlan
                            vty_out(vty, " %-24s : %s%s", "Circuit-ID state", "cvlan", VTY_NEWLINE);
                            break;
                        case 6:     //slot
                            vty_out(vty, " %-24s : %s%s", "Circuit-ID state", "slot", VTY_NEWLINE);
                            break;
                        case 7:     //subslot
                            vty_out(vty, " %-24s : %s%s", "Circuit-ID state", "subslot", VTY_NEWLINE);
                            break;
                        case 8:     //device mac
                            vty_out(vty, " %-24s : %s%s", "Circuit-ID state", "mac", VTY_NEWLINE);
                            break;
                        case 9:     //port id
                            vty_out(vty, " %-24s : %s%s", "Circuit-ID state", "port", VTY_NEWLINE);
                            break;
                        case 10:    //port name
                            vty_out(vty, " %-24s : %s%s", "Circuit-ID state", "portname", VTY_NEWLINE);
                            break;
                        case 11:    //client mac
                            vty_out(vty, " %-24s : %s%s", "Circuit-ID state", "clientmac", VTY_NEWLINE);
                            break;
                        case 12:    //onu id
                            vty_out(vty, " %-24s : %s%s", "Circuit-ID state", "ontid", VTY_NEWLINE);
                            break;
                        case 13:    //pon id
                            vty_out(vty, " %-24s : %s%s", "Circuit-ID state", "ontport", VTY_NEWLINE);
                            break;
                        case 14:    //gponsn
                            vty_out(vty, " %-24s : %s%s", "Circuit-ID state", "ontsn", VTY_NEWLINE);
                            break;
                        case 15:    //gemport
                            vty_out(vty, " %-24s : %s%s", "Circuit-ID state", "gemport", VTY_NEWLINE);
                            break;
                        default:
                            vty_out(vty, " %-24s : %s%s", "Circuit-ID state", "string", VTY_NEWLINE);
                            break;
                    }
			    }else{
				    vty_out(vty, " %-24s : %s%s", "Circuit-ID state", "Manual", VTY_NEWLINE);
				}
			}else{
				vty_out(vty, " %-24s : %s%s", "Circuit-ID state", "Default", VTY_NEWLINE);
			}
			vty_out(vty, " %-24s : ", "Circuit-ID");
			for(index=0; index<p_relay_server->circuit_id_len; index++){
				vty_out(vty, "%02X", p_relay_server->circuit_id[index]);
			}
			vty_out(vty, "%s", VTY_NEWLINE);
			if(!p_relay_server->remote_default){
			    if(p_relay_server->remote_key){
                    switch(p_relay_server->remote_key)
                    {
                        case 1:
                            vty_out(vty, " %-24s : %s%s", "Remote-ID state", "string", VTY_NEWLINE);
                            break;
                        case 2:     //sysip
                            vty_out(vty, " %-24s : %s%s", "Remote-ID state", "sysip", VTY_NEWLINE);
                            break;
                        case 3:     //sysname
                            vty_out(vty, " %-24s : %s%s", "Remote-ID state", "sysname", VTY_NEWLINE);
                            break;
                        case 4:     //svlan
                            vty_out(vty, " %-24s : %s%s", "Remote-ID state", "svlan", VTY_NEWLINE);
                            break;
                        case 5:     //cvlan
                            vty_out(vty, " %-24s : %s%s", "Remote-ID state", "cvlan", VTY_NEWLINE);
                            break;
                        case 6:     //slot
                            vty_out(vty, " %-24s : %s%s", "Remote-ID state", "slot", VTY_NEWLINE);
                            break;
                        case 7:     //subslot
                            vty_out(vty, " %-24s : %s%s", "Remote-ID state", "subslot", VTY_NEWLINE);
                            break;
                        case 8:     //device mac
                            vty_out(vty, " %-24s : %s%s", "Remote-ID state", "mac", VTY_NEWLINE);
                            break;
                        case 9:     //port id
                            vty_out(vty, " %-24s : %s%s", "Remote-ID state", "port", VTY_NEWLINE);
                            break;
                        case 10:    //port name
                            vty_out(vty, " %-24s : %s%s", "Remote-ID state", "portname", VTY_NEWLINE);
                            break;
                        case 11:    //client mac
                            vty_out(vty, " %-24s : %s%s", "Remote-ID state", "clientmac", VTY_NEWLINE);
                            break;
                        case 12:    //onu id
                            vty_out(vty, " %-24s : %s%s", "Remote-ID state", "ontid", VTY_NEWLINE);
                            break;
                        case 13:    //pon id
                            vty_out(vty, " %-24s : %s%s", "Remote-ID state", "ontport", VTY_NEWLINE);
                            break;
                        case 14:    //gponsn
                            vty_out(vty, " %-24s : %s%s", "Remote-ID state", "ontsn", VTY_NEWLINE);
                            break;
                        case 15:    //gemport
                            vty_out(vty, " %-24s : %s%s", "Remote-ID state", "gemport", VTY_NEWLINE);
                            break;
                        default:
                            vty_out(vty, " %-24s : %s%s", "Remote-ID state", "string", VTY_NEWLINE);
                            break;
                    }
			    }else{
				    vty_out(vty, " %-24s : %s%s", "Remote-ID state", "Manual", VTY_NEWLINE);
				}
			}else{
				vty_out(vty, " %-24s : %s%s", "Remote-ID state", "Default", VTY_NEWLINE);
			}
            vty_out(vty, " %-24s : ", "Remote-ID");
			for(index=0; index<p_relay_server->remote_id_len; index++){
				vty_out(vty, "%02X", p_relay_server->remote_id[index]);
			}
			vty_out(vty, "%s", VTY_NEWLINE);
		}else{
			vty_out(vty, " %-24s : %s%s", "Option82 state", "Disabled", VTY_NEWLINE);
		}
	}
	vty_out(vty, "----------------------------------------------%s", VTY_NEWLINE);
	
	return CMD_SUCCESS;
}
		
DEFUN (
	vty_dhcp_snooping_option82_infomation_set,
	vty_dhcp_snooping_option82_infomation_set_cmd,
	"dhcp-snooping information (drop|keep|replace STRING)",
	CMD_DHCP_SNOOPING_CONFIG_STR
	CMD_DHCP_INFORMATION_STR
	CMD_DHCP_ACTION_DROP
	CMD_DHCP_ACTION_KEEP
	CMD_DHCP_ACTION_REPLACE
	CMD_DHCP_OPT82_STRING
	)
{
	int rv = CMD_SUCCESS;
	//int groupIdx;
	ts_dhcp_msg dhcp_msg;
	unsigned char dhcp_sty;
	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	
	if( !strcmp("drop", argv[0]) )
	{
		dhcp_msg.dhcp_act = TS_DHOP_ACTION_DROP;
	}
	else if(!strcmp("keep", argv[0]))
	{
		dhcp_msg.dhcp_act = TS_DHOP_ACTION_KEEP;
	}
	else
	{
		dhcp_msg.dhcp_act = TS_DHOP_ACTION_REPLACE;
	}
	
	
	if( dhcp_msg.dhcp_act == TS_DHOP_ACTION_REPLACE )
	{
		//printf("\r\nVTY argv[1]: %s \r\n", argv[1]);
		strcpy(dhcp_msg.msg,argv[1]);
		dhcp_msg.flags = strlen(argv[1]);
		//printf("\r\nVTY len(%d) \r\n",strlen(argv[1]));
	}
		strcpy(dhcp_msg.msg,argv[1]);
		rv = bsp_DhcpSnoopingOp82InformationSet(&dhcp_msg);
		if(rv)	
		{		
			vty_out(vty, "Error dhcp snooping information set failed.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	
		
		return CMD_SUCCESS;
}
		

DEFUN (
	vty_dhcp_snooping_option82_infomation_get,
	vty_dhcp_snooping_option82_infomation_get_cmd,
	"show dhcp-snooping information",
	CMD_SHOW
	CMD_DHCP_SNOOPING_CONFIG_STR
	CMD_DHCP_INFORMATION_STR
	)
{
	int rv = CMD_SUCCESS;
	//int groupIdx;
	ts_dhcp_msg dhcp_msg;
	unsigned char dhcp_sty;
	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));	

		rv = bsp_DhcpSnoopingOp82InformationGet(&dhcp_msg);
		if(rv)	
		{		
			vty_out(vty, "Error dhcp snooping information get failed.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		vty_out(vty, "%-26s: %s","Dhcp snooping information", VTY_NEWLINE);
		//vty_out(vty, "-----------------------------------------", VTY_NEWLINE);
		vty_out(vty, "%-12s: %s%s","action",dhcpOp82strategyStr[dhcp_msg.dhcp_act], VTY_NEWLINE);
		if( dhcp_msg.dhcp_act == TS_DHOP_ACTION_REPLACE )
		{
			vty_out(vty, "%-12s: %d%s","length",dhcp_msg.flags, VTY_NEWLINE);
			vty_out(vty, "%-12s: %s%s","data",dhcp_msg.msg, VTY_NEWLINE);
		}
		
		return CMD_SUCCESS;
}


DEFUN (
	vty_dhcp_option60_action_set,
	vty_dhcp_option60_action_set_cmd,
	"dhcp option60 action (drop|keep|replace)",
	CMD_DHCP_CONFIG_STR
	CMD_DHCP_OP60_CONFIG_STR
	CMD_DHCP_ACTION_STR
	CMD_DHCP_ACTION_DROP
	CMD_DHCP_ACTION_KEEP
	CMD_DHCP_ACTION_REPLACE)
{
	int rv = CMD_SUCCESS;
	//int groupIdx;
	ts_dhcp_msg dhcp_msg;
	//TS_DHOP_ACTION_T dhcp_act;
	u32_t port_id = 0, port;
	oltport pbmp;
	int index = 0;
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	 if(GE_NODE == vty->node){
			port_id = vty->env.ge_port_id;
			port = geport_to_index(port_id);
			set_geport_bit(port_id,pbmp);
		}else if(GPON_OLT_NODE == vty->node){
			port_id = vty->env.pon_port_id; 	
			port = ponport_to_index(port_id);
			set_ponport_bit(port_id,pbmp);
		}
		#ifdef XGE_SUPPORT
		else if(XGE_NODE == vty->node){
			port_id = vty->env.xge_port_id;
			port = xgeport_to_index(port_id);
			set_xgeport_bit(port_id,pbmp);
		}
		#endif   
		
		dhcp_msg.portid = port;
		//set
		if( !strcmp("drop", argv[0]) )
		{
			dhcp_msg.dhcp_act = TS_DHOP_ACTION_DROP;
		}
		else if ( !strcmp("keep", argv[0]) )
		{
			dhcp_msg.dhcp_act = TS_DHOP_ACTION_KEEP;
		}
		else if(!strcmp("replace", argv[0]))
		{
			dhcp_msg.dhcp_act = TS_DHOP_ACTION_REPLACE;
		}
		else
		{
			vty_out(vty, "	Failure: Unknown dhcp action!%s", VTY_NEWLINE);
			return CMD_SUCCESS;
			
		}
		//printf("\r\n port = %d,portid=%d ,  dhcp_act = %d \r\n",port,dhcp_msg.portid,dhcp_msg.dhcp_act);
		
		rv = bsp_DhcpPortOp60ActionSet(&dhcp_msg);
		if(rv)	
		{		
			vty_out(vty, "Error dhcp init failed.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	
		
		return CMD_SUCCESS;
}


	
DEFUN (
	vty_dhcp_option60_action_get,
	vty_dhcp_option60_action_get_cmd,
	"show dhcp option60 action ",
	CMD_SHOW
	CMD_DHCP_CONFIG_STR
	CMD_DHCP_OP60_CONFIG_STR
	CMD_DHCP_ACTION_STR)
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u32_t port_id = 0, port;
	oltport pbmp;
	int index = 0;

	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
    if(GE_NODE == vty->node){
		port_id = vty->env.ge_port_id;
		port = geport_to_index(port_id);
		set_geport_bit(port_id,pbmp);
	}else if(GPON_OLT_NODE == vty->node){
		port_id = vty->env.pon_port_id; 	
		port = ponport_to_index(port_id);
		set_ponport_bit(port_id,pbmp);
	}
	#ifdef XGE_SUPPORT
	else if(XGE_NODE == vty->node){
		port_id = vty->env.xge_port_id;
		port = xgeport_to_index(port_id);
		set_xgeport_bit(port_id,pbmp);
	}
	#endif 
	dhcp_msg.pbmp 	= pbmp;
	dhcp_msg.portid	= port;
	//printf("VTY debug==>dhcp_msg.portid = %d  pbmp = 0x%x \r\n",dhcp_msg.portid,dhcp_msg.pbmp );
	rv = bsp_DhcpPortOp60ActionGet(&dhcp_msg);
	//printf("VTY debug==>rc = %d   \r\n",rv);
	if(rv)	
	{		
		vty_out(vty, "Error dhcp init failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	//printf("VTY debug==>dhcp_msg.dhcp_act = %d   \r\n",dhcp_msg.dhcp_act);
	vty_out(vty, "%-22s: %s %s","DHCP Option82 strategy",dhcpOp60actionStr[dhcp_msg.dhcp_act], VTY_NEWLINE);
	
	return CMD_SUCCESS;
}
	
DEFUN (
	vty_debug_smac_port_set,
	vty_debug_smac_port_set_cmd,
	"smac AA:BB:CC:DD:EE:FF port",
	CMD_SMAC_BERT_LEE
	CMD_MAC_ADDRESS
	CMD_SPORT_BERT_LEE)
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u32_t port_id = 0, port;
	//oltport pbmp;
	int index = 0;

	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	//printf("VTY debug==>argv[0] = %s   \r\n",argv[0]);
	strcpy(dhcp_msg.msg, argv[0]);
	
	//printf("VTY debug==>dhcp_msg.msg = %s   \r\n",dhcp_msg.msg);

	rv = bsp_DhcpsmacPortGet(&dhcp_msg);
	//printf("VTY debug==>rc = %d   \r\n",rv);
	if(rv)	
	{		
		vty_out(vty, "Error dhcp init failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	
	return CMD_SUCCESS;
}
	
DEFUN (
	vty_dhcp_relay_server_ip_set,
	vty_dhcp_relay_server_ip_set_cmd,
	"dhcp-relay interface NAME server-ip A.B.C.D",
	CMD_DHCP_RELAY_CONFIG_STR
	"Set DHCPv4 relay interface.\n"
	"Interface name.eg, vlanif-100.\n"
	CMD_DHCP_SERVER_IP_CONF_STR
	CMD_DHCP_SERVER_IP_ADDRESS_STR)
{
	int rv = CMD_SUCCESS;
	int value = 0;
	ts_dhcp_msg dhcp_msg={0};
	struct in_addr ipaddr={0};
	
	 memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));

	if(strlen(argv[0]) > 15){
		vty_out(vty, " Invalid interface name.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	if(strncmp(argv[0], "vlanif-", 7)){
		vty_out(vty, " Error,invalid format of interface name.%s", VTY_NEWLINE);
		return rv;
	}

	sscanf(argv[0], "vlanif-%d", &value);
	if(value > 4094 || value < 1){
		vty_out(vty, " Error,can't find interface:%s %s", argv[0], VTY_NEWLINE);
		return rv;
	}
	dhcp_msg.vlan_id = value;
	//vty_out(vty, "vlan_id=%d%s", value, VTY_NEWLINE);

	rv = inet_pton(AF_INET, argv[1], (void *)&ipaddr);
	if(rv <= 0){
		vty_out(vty, " Invalid server IP address.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	dhcp_msg.server = ipaddr;	

	rv = bsp_dhcp_relay_server_ip_set(&dhcp_msg);

	if(rv){		
	    VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
	}
	
	return CMD_SUCCESS;
}
DEFUN (
	vty_dhcp_relay_server_ip_get,
	vty_dhcp_relay_server_ip_get_cmd,
	"show dhcp-relay server-ip",
	CMD_SHOW
	CMD_DHCP_RELAY_CONFIG_STR
	CMD_DHCP_RELAY_SERVER_IP_STR)
{
#if 0
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	//unsigned char dhcp_state;
	//bool ipValidis;
	 memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));

	rv = bsp_dhcp_relay_server_ip_get(&dhcp_msg);
	//printf("vty 22rv==> rv = %d %s\r\n",rv,dhcp_msg.msg);
	if(rv)	
	{
		vty_out(vty, "Error dhcp relay server-ip get failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	vty_out(vty, "%-25s: %s%s","Dhcp relay server ip",dhcp_msg.msg, VTY_NEWLINE);
	return CMD_SUCCESS;
#else
	int rv = CMD_SUCCESS;
	int value = 0;
	unsigned char ipbuf[48]={0};
	ts_dhcp_msg msg = {0};
	ts_dhcpv4_relay_server_entry * p_relay_server;

	rv = bsp_dhcp_relay_server_ip_get(&msg);
	if(rv)		
		vty_out(vty, " Error, Get DHCPv4-relay config failed![%d]%s", rv, VTY_NEWLINE);

	p_relay_server = (ts_dhcpv4_relay_server_entry *)msg.msg;
	if(p_relay_server->valid){
		vty_out(vty, "----------------------------------------------%s", VTY_NEWLINE);
		vty_out(vty, " %-24s : vlanif-%hu%s", "DHCPv4-relay interface", p_relay_server->vlan_id , VTY_NEWLINE);
		vty_out(vty, " %-24s : %s%s", "DHCPv4 server address", inet_ntop(AF_INET, (const void *)&p_relay_server->server_addr, ipbuf, sizeof(ipbuf)), VTY_NEWLINE);
		vty_out(vty, "----------------------------------------------%s", VTY_NEWLINE);
	}else{
		vty_out(vty, " DHCPv4-relay interface not init!%s", VTY_NEWLINE);
	}
	
	return CMD_SUCCESS;
#endif
}

DEFUN (
	vty_no_dhcp_relay_server_ip_set,
	vty_no_dhcp_relay_server_ip_set_cmd,
	"no dhcp-relay interface",
	CMD_NO_STR
	CMD_DHCP_RELAY_CONFIG_STR
	"Set DHCPv4 relay interface.\n")
{
	int rv = CMD_SUCCESS;
	int value = 0;
	ts_dhcp_msg dhcp_msg={0};
	struct in_addr ipaddr={0};
	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));

	rv = bsp_dhcp_relay_server_ip_del(&dhcp_msg);

	if(rv){ 	
		VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
	}
	
	return CMD_SUCCESS;
}




DEFUN (
	vty_dhcp_relay_egress_port_set,
	vty_dhcp_relay_egress_port_set_cmd,
	"dhcp-relay egress-port (ge | xge) WORD ",
	CMD_DHCP_RELAY_CONFIG_STR
	CMD_DHCP_RELAY_EGRESS_PORT_STR
    "GE port\n"
    "XGE port\n"
    "Interface number, ge:<1-4> xge:<1-2>\n")
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	unsigned char dhcp_state;
    unsigned int initPort;
    
    initPort = atoi(argv[1]);
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
    
	if(0 == strcmp(argv[0], "ge") || 0 == strcmp(argv[0], "GE"))
	{
		if((initPort > SYS_SW_GE_PORT_MAX)||(initPort < SYS_SW_GE_PORT_MIN)){
			vty_out(vty,"  Error: GE port error!%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		dhcp_msg.portid = initPort + SYS_PON_PORT_MAX; 	
	}
	else if(0 == strcmp(argv[0], "xge") || 0 == strcmp(argv[0], "XGE"))
	{
		if((initPort > SYS_SW_XGE_PORT_MAX)||(initPort < SYS_SW_XGE_PORT_MIN)){
			vty_out(vty,"  Error: XGE port error!%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		dhcp_msg.portid = initPort + SYS_PON_PORT_MAX + SYS_PON_PORT_MIN;
	}
    
	//printf("\r\n dhcp_msg.portid: %d \r\n", dhcp_msg.portid);
	rv = bsp_dhcp_relay_egress_port_set(&dhcp_msg);

	if(rv)		
		vty_out(vty, "Error dhcp relay egress port set failed.%s", VTY_NEWLINE);

	return CMD_SUCCESS;
}

    
DEFUN (
	vty_dhcp_relay_egress_port_get,
	vty_dhcp_relay_egress_port_get_cmd,
	"show dhcp-relay egress-port ge ",
	CMD_SHOW
	CMD_DHCP_RELAY_CONFIG_STR
	CMD_DHCP_RELAY_EGRESS_PORT_STR
	CMD_DHCP_RELAY_GE_PORT_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	unsigned char dhcp_state;
	//int ipValidis;
	 memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));

	
	rv = bsp_dhcp_relay_egress_port_get(&dhcp_msg);

	if(rv)		
		vty_out(vty, "Error dhcp egr-port get failed.%s", VTY_NEWLINE);
	
	vty_out(vty, "%-25s: %s%s","Dhcp Relay egress port",tsallPortStr[dhcp_msg.portid] , VTY_NEWLINE);
	return CMD_SUCCESS;
}

DEFUN (
	vty_dhcp_snooping_trust_set,
	vty_dhcp_snooping_trust_set_cmd,
	"dhcp-snooping trust",
	CMD_DHCP_SNOOPING_CONFIG_STR
	CMD_DHCP_SNOOPING_TRUST_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
 	u32_t port_id = 0, port;
	oltport pbmp;

	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
    if(GE_NODE == vty->node){
		port_id = vty->env.ge_port_id;
		port = geport_to_index(port_id);
		set_geport_bit(port_id,pbmp);
	}else if(GPON_OLT_NODE == vty->node){
		port_id = vty->env.pon_port_id; 	
		port = ponport_to_index(port_id);
		set_ponport_bit(port_id,pbmp);
	}
	#ifdef XGE_SUPPORT
	else if(XGE_NODE == vty->node){
		port_id = vty->env.xge_port_id;
		port = xgeport_to_index(port_id);
		set_xgeport_bit(port_id,pbmp);
	}
	#endif 	
	//printf("VTY port_id=%d,port=%d,pbmp=0x%x",port_id,port,pbmp);
	dhcp_msg.portid = port;
	dhcp_msg.flags	= DHCP_SNOOPING_TRUST_ENABLED;
	rv = bsp_dhcp_snooping_trust_set(&dhcp_msg);
	
	if(rv)		
		vty_out(vty, "Error dhcp snooping port trust set failed.%s", VTY_NEWLINE);
	
	return CMD_SUCCESS;

}

DEFUN (
	vty_dhcp_snooping_trust_del,
	vty_dhcp_snooping_trust_del_cmd,
	"no dhcp-snooping trust",
	CMD_NO_PROMPT
	CMD_DHCP_SNOOPING_CONFIG_STR
	CMD_DHCP_SNOOPING_TRUST_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
 	u32_t port_id = 0, port;
	oltport pbmp;

	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
    if(GE_NODE == vty->node){
		port_id = vty->env.ge_port_id;
		port = geport_to_index(port_id);
		set_geport_bit(port_id,pbmp);
	}else if(GPON_OLT_NODE == vty->node){
		port_id = vty->env.pon_port_id; 	
		port = ponport_to_index(port_id);
		set_ponport_bit(port_id,pbmp);
	}
	#ifdef XGE_SUPPORT
	else if(XGE_NODE == vty->node){
		port_id = vty->env.xge_port_id;
		port = xgeport_to_index(port_id);
		set_xgeport_bit(port_id,pbmp);
	}
	#endif 	
	//printf("VTY port_id=%d,port=%d,pbmp=0x%x",port_id,port,pbmp);
	dhcp_msg.portid = port;
	dhcp_msg.flags	= DHCP_SNOOPING_TRUST_DISABLED;
	rv = bsp_dhcp_snooping_trust_set(&dhcp_msg);
	
	if(rv)		
		vty_out(vty, "Error dhcp snooping port trust get failed.%s", VTY_NEWLINE);
	
	//vty_out(vty, "%-25: %s","Dhcp Relay egress port",dhcpREgrPortStr[dhcp_msg.portid] , VTY_NEWLINE);
	return CMD_SUCCESS;
}

DEFUN (
	vty_dhcp_snooping_trust_get,
	vty_dhcp_snooping_trust_get_cmd,
	"show dhcp-snooping info",
	CMD_SHOW
	CMD_DHCP_SNOOPING_CONFIG_STR
	CMD_DHCP_SNOOPING_INFO_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u32_t port_id = 0, port;
	oltport pbmp;
	unsigned char 	snooping_st;
	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	rv = bsp_dhcp_snooping_state_get(&dhcp_msg);
	if(rv)		
		vty_out(vty, "Error dhcp snooping state get faild.%s", VTY_NEWLINE);
	else
	{
		snooping_st = dhcp_msg.msg[0];
		vty_out(vty, "%-20s: %s%s","Dhcp snooping state", statePstr[snooping_st],VTY_NEWLINE);
		vty_out(vty, "%-13s %-15s%s","Port","Trust state",VTY_NEWLINE);
		vty_out(vty, "--------------------------------%s",VTY_NEWLINE);
	}

	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	for(port_id = 1; port_id <=TS_ALL_PORT_MAX_NUMBER; port_id++ )
	{
		dhcp_msg.portid = port_id;
		rv = bsp_dhcp_snooping_trust_get(&dhcp_msg);
		if(rv)		
			vty_out(vty, "Error dhcp snooping trust get faild.%s", VTY_NEWLINE);
		else
		{
			vty_out(vty, "%-13s %-15s%s",tsallPortStr[dhcp_msg.portid],(dhcp_msg.flags == 1)?"Enable":"Disable",VTY_NEWLINE);
		}
	}
	
	
	return CMD_SUCCESS;

}

DEFUN (
	vty_dhcp_relay_option60_set,
	vty_dhcp_relay_option60_set_cmd,
	"dhcp-relay option60 (drop|keep|replace STRING)",
	CMD_DHCP_RELAY_CONFIG_STR
	CMD_DHCP_OPTION60_CON_STR
	CMD_DHCP_ACTION_DROP
	CMD_DHCP_ACTION_KEEP
	CMD_DHCP_ACTION_REPLACE
	CMD_TS_STRING_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	//ts_dhcp_option60Config dhcr_op60_info;
	int len;
	//int ipValidis;
	 memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	//memset(&dhcr_op60_info,0x0,sizeof(ts_dhcp_option60Config));
	
	//printf("\r\n argv[0]: %s \r\n", argv[0]);
	if( !strcmp("drop", argv[0]) )
	{
		dhcp_msg.dhcp_act = TS_DHOP_ACTION_DROP;
	}
	else if(!strcmp("keep", argv[0]))
	{
		dhcp_msg.dhcp_act = TS_DHOP_ACTION_KEEP;
	}
	else
	{
		dhcp_msg.dhcp_act = TS_DHOP_ACTION_REPLACE;
	}

	
	if( dhcp_msg.dhcp_act == TS_DHOP_ACTION_REPLACE )
	{
		//printf("\r\nVTY argv[1]: %s \r\n", argv[1]);
		strcpy(dhcp_msg.msg,argv[1]);
		dhcp_msg.flags = strlen(argv[1]);
		//printf("\r\nVTY len(%d) \r\n",strlen(argv[1]));
	}

	rv = bsp_dhcp_relay_option60_set(&dhcp_msg);

	if(rv)		
		vty_out(vty, "Error dhcp relay option60 set failed.%s", VTY_NEWLINE);

	return CMD_SUCCESS;
}

		
DEFUN (
	vty_dhcp_relay_option60_get,
	vty_dhcp_relay_option60_get_cmd,
	"show dhcp-relay option60",
	CMD_SHOW
	CMD_DHCP_RELAY_CONFIG_STR
	CMD_DHCP_OPTION60_CON_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	int len;
	//ts_dhcp_optionConfig dhcr_op60_info;
	//int ipValidis;
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	//memset(&dhcr_op60_info,0x0,sizeof(ts_dhcp_option60Config));
	// printf("\r\n argv[0]: %s \r\n", argv[0]);
	//dhcp_msg.portid = atoi(argv[0]) + SYS_PON_PORT_MAX;
	//printf("\r\n argv[0]: %s,len:%d \r\n", argv[0],strlen(argv[0]));
	//len =strlen(argv[0]);
	
	//strcpy(dhcp_msg.msg,argv[0]);
	//printf("dhcp_msg.msg===>%s\r\n",dhcp_msg.msg);
	rv = bsp_dhcp_relay_option60_get(&dhcp_msg);
	if(rv)		
		vty_out(vty, "Error dhcp relay option60 get failed.%s", VTY_NEWLINE);

	vty_out(vty, "%-26s: %s","Dhcp relay option60", VTY_NEWLINE);
		//vty_out(vty, "-----------------------------------------", VTY_NEWLINE);
	vty_out(vty, "%-12s: %s%s","Action",dhcpOp82strategyStr[dhcp_msg.dhcp_act], VTY_NEWLINE);
	if( dhcp_msg.dhcp_act == TS_DHOP_ACTION_REPLACE )
	{
		vty_out(vty, "%-12s: %d%s","Length",dhcp_msg.flags, VTY_NEWLINE);
		vty_out(vty, "%-12s: %s%s","Data",dhcp_msg.msg, VTY_NEWLINE);
	}
	return CMD_SUCCESS;
}



DEFUN (
	vty_dhcp_port_local_server_state_set,
	vty_dhcp_port_local_server_state_set_cmd,
	"dhcp local-server (enable|disable)",
	CMD_DHCP_CONFIG_STR
	CMD_TS_LOCAL_SERVER_CON_STR
	CMD_TS_LOCAL_ENABLED_STR
	CMD_TS_LOCAL_DISABLED_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u32_t port_id = 0, port;
	oltport pbmp;
	int index = 0;
	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));

	if( !strcmp("enable", argv[0]) )
	{
		dhcp_msg.flags = TS_DHCP_STATE_ENABLED;
	}
	else if(!strcmp("disable", argv[0]))
	{
		dhcp_msg.flags = TS_DHCP_STATE_DISABLED;
	}
	else
	{
		//vty_out(vty, "Error dhcp init failed.%s", VTY_NEWLINE);
	}
	 if(GE_NODE == vty->node){
		port_id = vty->env.ge_port_id;
		port = geport_to_index(port_id);
		set_geport_bit(port_id,pbmp);
	}else if(GPON_OLT_NODE == vty->node){
		port_id = vty->env.pon_port_id; 	
		port = ponport_to_index(port_id);
		set_ponport_bit(port_id,pbmp);
	}
	#ifdef XGE_SUPPORT
	else if(XGE_NODE == vty->node){
		port_id = vty->env.xge_port_id;
		port = xgeport_to_index(port_id);
		set_xgeport_bit(port_id,pbmp);
	}
	#endif 
	dhcp_msg.portid = port;
	rv = bsp_dhcpLocalServerStateSet(&dhcp_msg);

	if(rv)		
		vty_out(vty, "Error dhcp local server state set failed.%s", VTY_NEWLINE);

	return CMD_SUCCESS;
}
	
DEFUN (
	vty_dhcp_port_local_server_ip_set,
	vty_dhcp_port_local_server_ip_set_cmd,
	"dhcp local-server server-ip A.B.C.D",
	CMD_DHCP_CONFIG_STR
	CMD_TS_LOCAL_SERVER_CON_STR
	CMD_DHCP_SERVER_IP_CONF_STR
	CMD_DHCP_SERVER_IP_ADDRESS_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u32_t port_id = 0, port;
	oltport pbmp;
	int index = 0;
	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));

	 if(GE_NODE == vty->node){
		port_id = vty->env.ge_port_id;
		port = geport_to_index(port_id);
		set_geport_bit(port_id,pbmp);
	}else if(GPON_OLT_NODE == vty->node){
		port_id = vty->env.pon_port_id; 	
		port = ponport_to_index(port_id);
		set_ponport_bit(port_id,pbmp);
	}
#ifdef XGE_SUPPORT
	else if(XGE_NODE == vty->node){
		port_id = vty->env.xge_port_id;
		port = xgeport_to_index(port_id);
		set_xgeport_bit(port_id,pbmp);
	}
#endif 
	dhcp_msg.portid = port;
	strcpy(dhcp_msg.msg, argv[0]);
	rv = bsp_dhcpLocalServerIpSet(&dhcp_msg);

	if(rv)		
		vty_out(vty, "Error dhcp local server ip set failed.%s", VTY_NEWLINE);

	return CMD_SUCCESS;
}
	

DEFUN (
	vty_dhcp_port_local_server_ip_pool_set,
	vty_dhcp_port_local_server_ip_pool_set_cmd,
	"dhcp local-server ip-pool start-ip A.B.C.D end-ip A.B.C.D",
	CMD_DHCP_CONFIG_STR
	CMD_TS_LOCAL_SERVER_CON_STR
	CMD_DHCP_IP_POOL_CONF_STR
	CMD_DHCP_START_IP_CONF_STR
	CMD_DHCP_SERVER_IP_ADDRESS_STR
	CMD_DHCP_END_IP_CONF_STR
	CMD_DHCP_SERVER_IP_ADDRESS_STR
	CMD_DHCP_NET_MASK_ADDRESS_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u32_t port_id = 0, port;
	oltport pbmp;
	int index = 0;
	ts_uint8 mask[4] = {0};
	ts_uint8 start_ipaddr[4] = {0};
	ts_uint8 endIP[4] = {0};
	ts_uint32 tmpip;
	//ts_uint8 tempip[20] = {0};

	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));

	 if(GE_NODE == vty->node){
		port_id = vty->env.ge_port_id;
		port = geport_to_index(port_id);
		set_geport_bit(port_id,pbmp);
	}else if(GPON_OLT_NODE == vty->node){
		port_id = vty->env.pon_port_id; 	
		port = ponport_to_index(port_id);
		set_ponport_bit(port_id,pbmp);
	}
#ifdef XGE_SUPPORT
	else if(XGE_NODE == vty->node){
		port_id = vty->env.xge_port_id;
		port = xgeport_to_index(port_id);
		set_xgeport_bit(port_id,pbmp);
	}
#endif 
	//printf("VTY STARTIP: %s \r\n",argv[0]);

	//printf("VTY ENDIP: %s \r\n",argv[1]);
	//ts_ipstr_to_numeric(const char * _str, int * _addr)
	vty_ipstr_to_numeric(argv[0],&tmpip);
	//printf("\r\nVTYAAA tmpip: 0x%x \r\n",tmpip);
	start_ipaddr[0] = (tmpip>>24)&0xff;
	start_ipaddr[1] = (tmpip>>16)&0xff;
	start_ipaddr[2] = (tmpip>>8)&0xff;
	start_ipaddr[3] = tmpip&0xff;

	tmpip = 0x0;
	vty_ipstr_to_numeric(argv[1],&tmpip);
	//printf("\r\nVTYBBB tmpip: 0x%x \r\n",tmpip);
	endIP[0] = (tmpip>>24)&0xff;
	endIP[1] = (tmpip>>16)&0xff;
	endIP[2] = (tmpip>>8)&0xff;
	endIP[3] = tmpip&0xff;

	//sscanf(argv[0],"%d.%d.%d.%d",&start_ipaddr[0],&start_ipaddr[1],&start_ipaddr[2],&start_ipaddr[3]);
		
	dhcp_msg.lser.start_ip[0] = start_ipaddr[0];
	dhcp_msg.lser.start_ip[1] = start_ipaddr[1];
	dhcp_msg.lser.start_ip[2] = start_ipaddr[2];
	dhcp_msg.lser.start_ip[3] = start_ipaddr[3];

	dhcp_msg.lser.end_ip[0] = endIP[0];
	dhcp_msg.lser.end_ip[1] = endIP[1];
	dhcp_msg.lser.end_ip[2] = endIP[2];
	dhcp_msg.lser.end_ip[3] = endIP[3];
	//sscanf(argv[1],"%d.%d.%d.%d",&endIP[0],&endIP[1],&endIP[2],&endIP[3]);
	
	//sscanf(argv[2],"%d.%d.%d.%d",&mask[0],&mask[1],&mask[2],&mask[3]);

	dhcp_msg.lser.subnet_mask[0] = 0xff;
	dhcp_msg.lser.subnet_mask[1] = 0xff;
	dhcp_msg.lser.subnet_mask[2] = 0xff;
	dhcp_msg.lser.subnet_mask[3] = 0x0;
	
	rv = ts_vty_check_ipaddr_valid(start_ipaddr);
	if(rv != CMD_SUCCESS)
	{	
		return CMD_SUCCESS;
	}
	rv = ts_vty_check_ipaddr_valid(endIP);
	if(rv != CMD_SUCCESS)
	{	
		return CMD_SUCCESS;
	}
	if( start_ipaddr[0] != endIP[0] &&
		(start_ipaddr[1] != endIP[1] ) &&
		(start_ipaddr[2] != endIP[2]) )
	{
		vty_out(vty, "Error Address pool is not in the same section.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	if( start_ipaddr[3] >= endIP[3])
	{
		vty_out(vty, "Error Address pool configuration error.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	dhcp_msg.portid = port;
	sprintf(dhcp_msg.msg, "%s,%s,%s",argv[0],argv[1],"255.255.255.0");
	rv = bsp_dhcpLocalServerIpPoolSet(&dhcp_msg);

	if(rv)		
		vty_out(vty, "Error dhcp local-server ip-pool set failed.%s", VTY_NEWLINE);

	return CMD_SUCCESS;
}

DEFUN (
	vty_dhcp_port_local_server_gateway_set,
	vty_dhcp_port_local_server_gateway_set_cmd,
	"dhcp local-server gw-ip A.B.C.D",
	CMD_DHCP_CONFIG_STR
	CMD_TS_LOCAL_SERVER_CON_STR
	CMD_DHCP_GATEWWAY_IPADDR_CONF_STR
	CMD_DHCP_SERVER_IP_ADDRESS_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u32_t port_id = 0, port;
	oltport pbmp;
	int index = 0;
	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));

	 if(GE_NODE == vty->node){
		port_id = vty->env.ge_port_id;
		port = geport_to_index(port_id);
		set_geport_bit(port_id,pbmp);
	}else if(GPON_OLT_NODE == vty->node){
		port_id = vty->env.pon_port_id; 	
		port = ponport_to_index(port_id);
		set_ponport_bit(port_id,pbmp);
	}
#ifdef XGE_SUPPORT
	else if(XGE_NODE == vty->node){
		port_id = vty->env.xge_port_id;
		port = xgeport_to_index(port_id);
		set_xgeport_bit(port_id,pbmp);
	}
#endif 
	dhcp_msg.portid = port;
	sprintf(dhcp_msg.msg, "%s",argv[0]);
	rv = bsp_dhcpLocalServerGwaddrSet(&dhcp_msg);

	if(rv)		
		vty_out(vty, "Error dhcp local server gateway address set failed.%s", VTY_NEWLINE);

	return CMD_SUCCESS;
}

DEFUN (
	vty_dhcp_port_local_server_lease_time_set,
	vty_dhcp_port_local_server_lease_time_set_cmd,
	"dhcp local-server lease-time (no|<60-999999999>)",
	CMD_DHCP_CONFIG_STR
	CMD_TS_LOCAL_SERVER_CON_STR
	CMD_DHCP_LEASE_TIME_CONF_STR
	CMD_DHCP_LEASE_TIME_RANG_NO_STR
	CMD_DHCP_LEASE_TIME_RANG_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u32_t port_id = 0, port;
	oltport pbmp;
	int index = 0;
	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	if(!strcmp("no", argv[0]))
	{
		dhcp_msg.flags = TS_DHCP_PORT_LOCAL_SERVER_LEASE_TIME_UNLIMIT;
	}
	else
	{
		dhcp_msg.flags = atoi(argv[0]);
	}
	
	 if(GE_NODE == vty->node){
		port_id = vty->env.ge_port_id;
		port = geport_to_index(port_id);
		set_geport_bit(port_id,pbmp);
	}else if(GPON_OLT_NODE == vty->node){
		port_id = vty->env.pon_port_id; 	
		port = ponport_to_index(port_id);
		set_ponport_bit(port_id,pbmp);
	}
#ifdef XGE_SUPPORT
	else if(XGE_NODE == vty->node){
		port_id = vty->env.xge_port_id;
		port = xgeport_to_index(port_id);
		set_xgeport_bit(port_id,pbmp);
	}
#endif 
	dhcp_msg.portid = port;

	rv = bsp_dhcpLocalServerLeaseTimeSet(&dhcp_msg);

	if(rv)		
		vty_out(vty, "Error dhcp local-server leasetime set failed.%s", VTY_NEWLINE);

	return CMD_SUCCESS;
}

DEFUN (
	vty_dhcp_port_local_server_domain_name_set,
	vty_dhcp_port_local_server_domain_name_set_cmd,
	"dhcp local-server domain-name STRING",
	CMD_DHCP_CONFIG_STR
	CMD_TS_LOCAL_SERVER_CON_STR
	CMD_TS_DHCP_DOMAIN_NAME_STR
	CMD_TS_STRING_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u32_t port_id = 0, port;
	oltport pbmp;
	int index = 0;
	
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));

	 if(GE_NODE == vty->node){
		port_id = vty->env.ge_port_id;
		port = geport_to_index(port_id);
		set_geport_bit(port_id,pbmp);
	}else if(GPON_OLT_NODE == vty->node){
		port_id = vty->env.pon_port_id; 	
		port = ponport_to_index(port_id);
		set_ponport_bit(port_id,pbmp);
	}
#ifdef XGE_SUPPORT
	else if(XGE_NODE == vty->node){
		port_id = vty->env.xge_port_id;
		port = xgeport_to_index(port_id);
		set_xgeport_bit(port_id,pbmp);
	}
#endif 
	dhcp_msg.portid = port;
	strcpy(dhcp_msg.msg,argv[0]);
	rv = bsp_dhcpLocalServerDomainNameSet(&dhcp_msg);

	if(rv)		
		vty_out(vty, "Error dhcp local server domainname set failed.%s", VTY_NEWLINE);

	return CMD_SUCCESS;
}

DEFUN (
	vty_dhcp_port_local_server_dns_mode_set,
	vty_dhcp_port_local_server_dns_mode_set_cmd,
	"dhcp local-server dns-mode (auto|manual dns1 A.B.C.D dns2 A.B.C.D dns3 A.B.C.D)",
	CMD_DHCP_CONFIG_STR
	CMD_TS_LOCAL_SERVER_CON_STR
	CMD_TS_DHCP_DNS_MODE_CON_STR
	CMD_TS_DHCP_DNS_MODE_AUTO_STR
	CMD_TS_DHCP_DNS_MODE_MANUAL_STR
	CMD_TS_DHCP_DNS1_CON_STR
	CMD_DHCP_SERVER_IP_ADDRESS_STR
	CMD_TS_DHCP_DNS2_CON_STR
	CMD_DHCP_SERVER_IP_ADDRESS_STR
	CMD_TS_DHCP_DNS3_CON_STR
		CMD_DHCP_SERVER_IP_ADDRESS_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u32_t port_id = 0, port;
	oltport pbmp;
	int index = 0;
	int tmpDns;
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));

	 if(GE_NODE == vty->node){
		port_id = vty->env.ge_port_id;
		port = geport_to_index(port_id);
		set_geport_bit(port_id,pbmp);
	}else if(GPON_OLT_NODE == vty->node){
		port_id = vty->env.pon_port_id; 	
		port = ponport_to_index(port_id);
		set_ponport_bit(port_id,pbmp);
	}
#ifdef XGE_SUPPORT
	else if(XGE_NODE == vty->node){
		port_id = vty->env.xge_port_id;
		port = xgeport_to_index(port_id);
		set_xgeport_bit(port_id,pbmp);
	}
#endif 
	if( !strcmp("auto", argv[0]) )
	{
		dhcp_msg.flags = TS_DHCP_DNS_MODE_AUTOMATIC;
	}
	else
	{
		dhcp_msg.flags = TS_DHCP_DNS_MODE_MANUAL;
		tmpDns = 0x0;
		vty_ipstr_to_numeric(argv[1],&tmpDns);
		dhcp_msg.lser.dhs1[0] = (tmpDns>>24)&0xff;
		dhcp_msg.lser.dhs1[1] = (tmpDns>>16)&0xff;
		dhcp_msg.lser.dhs1[2] = (tmpDns>>8)&0xff;
		dhcp_msg.lser.dhs1[3] = (tmpDns)&0xff;

		tmpDns = 0x0;
		vty_ipstr_to_numeric(argv[2],&tmpDns);
		dhcp_msg.lser.dhs2[0] = (tmpDns>>24)&0xff;
		dhcp_msg.lser.dhs2[1] = (tmpDns>>16)&0xff;
		dhcp_msg.lser.dhs2[2] = (tmpDns>>8)&0xff;
		dhcp_msg.lser.dhs2[3] = (tmpDns)&0xff;
		
		tmpDns = 0x0;
		vty_ipstr_to_numeric(argv[3],&tmpDns);
		dhcp_msg.lser.dhs3[0] = (tmpDns>>24)&0xff;
		dhcp_msg.lser.dhs3[1] = (tmpDns>>16)&0xff;
		dhcp_msg.lser.dhs3[2] = (tmpDns>>8)&0xff;
		dhcp_msg.lser.dhs3[3] = (tmpDns)&0xff;
		//sprintf(dhcp_msg.msg, "%s,%s,%s",argv[1],argv[2],argv[3]);
	}
	dhcp_msg.portid = port;
	
	rv = bsp_dhcpLocalServerDnsmodeSet(&dhcp_msg);

	if(rv)		
		vty_out(vty, "Error dhcp local-server dns mode set  failed.%s", VTY_NEWLINE);

	return CMD_SUCCESS;
}

DEFUN (
	vty_dhcp_local_server_info_get,
	vty_dhcp_local_server_info_get_cmd,
	"show dhcp local-server info",
	CMD_SHOW
	CMD_DHCP_CONFIG_STR
	CMD_TS_LOCAL_SERVER_CON_STR
	CMD_DHCP_INFORMATION_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u32_t port_id = 0, port;
	oltport pbmp;

	 memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	  if(GE_NODE == vty->node){
			 port_id = vty->env.ge_port_id;
			 port = geport_to_index(port_id);
			 set_geport_bit(port_id,pbmp);
		 }else if(GPON_OLT_NODE == vty->node){
			 port_id = vty->env.pon_port_id;	 
			 port = ponport_to_index(port_id);
			 set_ponport_bit(port_id,pbmp);
		 }
#ifdef XGE_SUPPORT
		 else if(XGE_NODE == vty->node){
			 port_id = vty->env.xge_port_id;
			 port = xgeport_to_index(port_id);
			 set_xgeport_bit(port_id,pbmp);
		 }
#endif 
	dhcp_msg.portid = port;
	rv = bsp_DhcpLocalServerInfoGet(&dhcp_msg);
	//printf("vty 22rv==> rv = %d %s\r\n",rv,dhcp_msg.msg);
	if(rv)	
	{
		vty_out(vty, "Error dhcp local-server info get failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	vty_out(vty, "%-20s: %s","Dhcp Local information: ", VTY_NEWLINE);
	vty_out(vty, "%-12s: %s%s","State",statePstr[dhcp_msg.lser.state], VTY_NEWLINE);
	vty_out(vty, "%-12s: %d.%d.%d.%d%s","ServerIP",dhcp_msg.lser.server_ip[0], \
			dhcp_msg.lser.server_ip[1],dhcp_msg.lser.server_ip[2],dhcp_msg.lser.server_ip[3],VTY_NEWLINE);
	vty_out(vty, "%-12s: %d(sec)%s","LeaseTime",dhcp_msg.lser.leaseTime, VTY_NEWLINE);
	vty_out(vty, "%-12s: %s%s","DomainName",dhcp_msg.lser.domain_name, VTY_NEWLINE);
	vty_out(vty, "%-12s: %d.%d.%d.%d%s","GatewayIP",dhcp_msg.lser.gw_addr[0], \
			dhcp_msg.lser.gw_addr[1],dhcp_msg.lser.gw_addr[2],dhcp_msg.lser.gw_addr[3],VTY_NEWLINE);
	vty_out(vty, "%-12s: %d.%d.%d.%d%s","IpPoolStart",dhcp_msg.lser.start_ip[0], \
			dhcp_msg.lser.start_ip[1],dhcp_msg.lser.start_ip[2],dhcp_msg.lser.start_ip[3],VTY_NEWLINE);
	vty_out(vty, "%-12s: %d.%d.%d.%d%s","IpPoolEnd",dhcp_msg.lser.end_ip[0], \
			dhcp_msg.lser.end_ip[1],dhcp_msg.lser.end_ip[2],dhcp_msg.lser.end_ip[3],VTY_NEWLINE);
	
	vty_out(vty, "%-12s: %d.%d.%d.%d%s","SubnetMask",dhcp_msg.lser.subnet_mask[0], \
				dhcp_msg.lser.subnet_mask[1],dhcp_msg.lser.subnet_mask[2],dhcp_msg.lser.subnet_mask[3],VTY_NEWLINE);
	if( dhcp_msg.lser.dnsMode == TS_DHCP_DNS_MODE_AUTOMATIC )
	{
		vty_out(vty, "%-12s: %s%s","Dns Mode",dhcpLServerDNSModeStr[dhcp_msg.lser.dnsMode], VTY_NEWLINE);
		vty_out(vty, "%-12s: %d.%d.%d.%d%s","DNS address",dhcp_msg.lser.dhs[0], \
			dhcp_msg.lser.dhs[1],dhcp_msg.lser.dhs[2],dhcp_msg.lser.dhs[3],VTY_NEWLINE);
		
	}
	else
	{
		vty_out(vty, "%-12s: %s%s","Dns Mode",dhcpLServerDNSModeStr[dhcp_msg.lser.dnsMode], VTY_NEWLINE);
		vty_out(vty, "%-12s: %d.%d.%d.%d%s","DNS1",dhcp_msg.lser.dhs1[0], \
			dhcp_msg.lser.dhs1[1],dhcp_msg.lser.dhs1[2],dhcp_msg.lser.dhs1[3],VTY_NEWLINE);
		vty_out(vty, "%-12s: %d.%d.%d.%d%s","DNS2",dhcp_msg.lser.dhs2[0], \
			dhcp_msg.lser.dhs2[1],dhcp_msg.lser.dhs2[2],dhcp_msg.lser.dhs2[3],VTY_NEWLINE);
		vty_out(vty, "%-12s: %d.%d.%d.%d%s","DNS3",dhcp_msg.lser.dhs3[0], \
			dhcp_msg.lser.dhs3[1],dhcp_msg.lser.dhs3[2],dhcp_msg.lser.dhs3[3],VTY_NEWLINE);
		
	}
	
	return CMD_SUCCESS;
}

DEFUN (
	vty_dhcp_remote_client_info_get,
	vty_dhcp_remote_client_info_get_cmd,
	"show dhcp remote-client info",
	CMD_SHOW
	CMD_DHCP_CONFIG_STR
	CMD_TS_REMOTE_CLIENT_CON_STR
	CMD_DHCP_INFORMATION_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u32_t port_id = 0, port;
	oltport pbmp;
	ts_uint32 ippool_i;
	ts_uint32 client_num = 0;
	ts_uint8 ipaddr[20] = {0};
	ts_uint8 macaddr[20] = {0};
	ts_uint32 leaseTime;
	 memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	  if(GE_NODE == vty->node){
			 port_id = vty->env.ge_port_id;
			 port = geport_to_index(port_id);
			 set_geport_bit(port_id,pbmp);
		 }else if(GPON_OLT_NODE == vty->node){
			 port_id = vty->env.pon_port_id;	 
			 port = ponport_to_index(port_id);
			 set_ponport_bit(port_id,pbmp);
		 }
#ifdef XGE_SUPPORT
		 else if(XGE_NODE == vty->node){
			 port_id = vty->env.xge_port_id;
			 port = xgeport_to_index(port_id);
			 set_xgeport_bit(port_id,pbmp);
		 }
#endif 
	//
	//ippool_i = 1;

  //  printf("VTY port(%d) \r\n",port);
	vty_out(vty, "Remote Client Info:%s",VTY_NEWLINE);
	vty_out(vty, "%-22s %-22s %-16s%s","Ip Address","Mac Address","Lease Time",VTY_NEWLINE);		
	for(ippool_i=1;ippool_i<TS_DHCP_PORT_IP_POOL_MAX_LEN;ippool_i++)
	{
		//printf("VTY ippool_i(%d) \r\n",ippool_i);
		memset(&dhcp_msg.rclient,0,sizeof(dhcp_remote_client_info));
		dhcp_msg.portid = port;
		dhcp_msg.groupID = ippool_i;
		rv = bsp_DhcpRemoteClientInfoGet(&dhcp_msg);
		if(rv)
		{
			vty_out(vty, "Error dhcp remote-client info get failed.port(%d)pool(%d)%s",port, ippool_i,VTY_NEWLINE);
			//return CMD_SUCCESS;
		}
		else
		{
			if( dhcp_msg.flags == TS_DHCP_TRUE )
			{
				sprintf(ipaddr,"%d.%d.%d.%d",dhcp_msg.rclient.client_ip[0],dhcp_msg.rclient.client_ip[1],dhcp_msg.rclient.client_ip[2],dhcp_msg.rclient.client_ip[3]);
				
				sprintf(macaddr,"%02x:%02x:%02x:%02x:%02x:%02x",dhcp_msg.rclient.client_mac[0], dhcp_msg.rclient.client_mac[1],dhcp_msg.rclient.client_mac[2],\
					dhcp_msg.rclient.client_mac[3],dhcp_msg.rclient.client_mac[4],dhcp_msg.rclient.client_mac[5]);

				leaseTime = dhcp_msg.rclient.lease_time;
				vty_out(vty, "%-22s %-22s %-16d(s)%s",ipaddr,macaddr,leaseTime,VTY_NEWLINE);	
				client_num++;
			}
			else
			{
				continue;
			}
		}
	}
	

	
	return CMD_SUCCESS;
} 



DEFUN (
	vty_dhcp_basic_info_get,
	vty_dhcp_basic_info_get_cmd,
	"show dhcp basic-info",
	CMD_SHOW
	CMD_DHCP_CONFIG_STR
	CMD_DHCP_BASIC_INFORMATION_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u32_t port_id = 0, port;
	oltport pbmp;


	 //dhcp forword mode
	 memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	 rv = bsp_dhcp_mode_get(&dhcp_msg);
	 if( rv != CMD_SUCCESS)
	 {
	 	vty_out(vty, "Error dhcp mode get failed.%s", VTY_NEWLINE);
	 }
	 else
	 {
	 	vty_out(vty, "%-20s: %s%s","DHCP forward mode", dhcpFwdModeStr[dhcp_msg.msg[0]], VTY_NEWLINE);
	 	
	 }
	 
	//dhcp relay state
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	 rv = bsp_dhcp_realy_state_get(&dhcp_msg);
	 if( rv != CMD_SUCCESS)
	 {
	 	vty_out(vty, "Error dhcp relay state get failed.%s", VTY_NEWLINE);
	 }
	 else
	 {
	 	vty_out(vty, "%-20s: %s%s","DHCP relay state", statePstr[dhcp_msg.msg[0]], VTY_NEWLINE);
	 	
	 }
	 
	 //dhcp snooping state
	 memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	 rv = bsp_dhcp_snooping_state_get(&dhcp_msg);
	 if( rv != CMD_SUCCESS)
	 {
	 	vty_out(vty, "Error dhcp snooping state get  failed.%s", VTY_NEWLINE);
	 }
	 else
	 {
	 	vty_out(vty, "%-20s: %s%s","DHCP snooping state", statePstr[dhcp_msg.msg[0]], VTY_NEWLINE);
	 	
	 }
	 
	return CMD_SUCCESS;
}
		
DEFUN (
	vty_dhcp_relay_basic_info_get,
	vty_dhcp_relay_basic_info_get_cmd,
	"show dhcp-relay basic-info",
	CMD_SHOW
	CMD_DHCP_RELAY_CONFIG_STR
	CMD_DHCP_BASIC_INFORMATION_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u32_t port_id = 0, port;
	oltport pbmp;

	//dhcp relay state
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	 rv = bsp_dhcp_realy_state_get(&dhcp_msg);
	 if( rv != CMD_SUCCESS)
	 {
		vty_out(vty, "Error dhcp relay state get failed.%s", VTY_NEWLINE);
	 }
	 else
	 {
		vty_out(vty, "%-25s: %s%s","DHCP relay state", statePstr[dhcp_msg.msg[0]], VTY_NEWLINE);
		
	 }

	//dhcp relay egress port
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	 rv = bsp_dhcp_relay_egress_port_get(&dhcp_msg);
	 if( rv != CMD_SUCCESS)
	 {
		vty_out(vty, "Error dhcp relay egress-port get failed.%s", VTY_NEWLINE);
	 }
	 else
	 {
		vty_out(vty, "%-25s: %s%s","Dhcp relay egress port", tsallPortStr[dhcp_msg.portid] , VTY_NEWLINE);
		
	 }


	//dhcp relay server ip
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	 rv = bsp_dhcp_relay_server_ip_get(&dhcp_msg);
	 if( rv != CMD_SUCCESS)
	 {
		vty_out(vty, "Error dhcp relay server-ip get failed.%s", VTY_NEWLINE);
	 }
	 else
	 {
		vty_out(vty, "%-25s: %s%s","Dhcp relay server ip",dhcp_msg.msg, VTY_NEWLINE);
		
	 }

	 //dhcp relay option60
	 memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	 rv = bsp_dhcp_relay_option60_get(&dhcp_msg);
	if(rv != CMD_SUCCESS)		
		vty_out(vty, "Error dhcp relay option60 get failed.%s", VTY_NEWLINE);
	else
	{
		vty_out(vty, "%-25s: %s%s","Dhcp relay op60 action",dhcpOp82strategyStr[dhcp_msg.dhcp_act], VTY_NEWLINE);
		if( dhcp_msg.dhcp_act == TS_DHOP_ACTION_REPLACE )
		{
			vty_out(vty, "%-12s: %d%s","Dhcp relay op60 length",dhcp_msg.flags, VTY_NEWLINE);
			vty_out(vty, "%-12s: %s%s","Dhcp relay op60 data",dhcp_msg.msg, VTY_NEWLINE);
		}
	}

	 
	return CMD_SUCCESS;
}
			
DEFUN (
	vty_dhcp_snooping_basic_info_get,
	vty_dhcp_snooping_basic_info_get_cmd,
	"show dhcp-snooping basic-info",
	CMD_SHOW
	CMD_DHCP_SNOOPING_CONFIG_STR
	CMD_DHCP_BASIC_INFORMATION_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u32_t port_id = 0, port;
	oltport pbmp;

	//dhcp snooping state
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	 rv = bsp_dhcp_snooping_state_get(&dhcp_msg);
	 if( rv != CMD_SUCCESS)
	 {
		vty_out(vty, "Error dhcp relay state get failed.%s", VTY_NEWLINE);
	 }
	 else
	 {
		vty_out(vty, "%-25s: %s%s","DHCP snooping state", statePstr[dhcp_msg.msg[0]], VTY_NEWLINE);
		
	 }

	//dhcp snooping option information
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	rv = bsp_DhcpSnoopingOp82InformationGet(&dhcp_msg);
	if(rv)	
	{		
		vty_out(vty, "Error dhcp snooping information get failed.%s", VTY_NEWLINE);
		//return CMD_SUCCESS;
	}
	else
	{
		vty_out(vty, "%-25s: %s%s","information action",dhcpOp82strategyStr[dhcp_msg.dhcp_act], VTY_NEWLINE);
		if( dhcp_msg.dhcp_act == TS_DHOP_ACTION_REPLACE )
		{
			vty_out(vty, "%-25s: %d%s","information length",dhcp_msg.flags, VTY_NEWLINE);
			vty_out(vty, "%-25s: %s%s","information data",dhcp_msg.msg, VTY_NEWLINE);
		}
	}
	//dhcp snooping trust
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	vty_out(vty, "%-13s %-15s%s","Port","Trust state",VTY_NEWLINE);
	vty_out(vty, "--------------------------------%s",VTY_NEWLINE);
	for(port_id = 1; port_id <=TS_ALL_PORT_MAX_NUMBER; port_id++ )
	{
		dhcp_msg.portid = port_id;
		rv = bsp_dhcp_snooping_trust_get(&dhcp_msg);
		if(rv)		
			vty_out(vty, "Error dhcp snooping trust get faild.%s", VTY_NEWLINE);
		else
		{
			vty_out(vty, "%-13s %-15s%s",tsallPortStr[dhcp_msg.portid],(dhcp_msg.flags == 1)?"Enable":"Disable",VTY_NEWLINE);
		}
	}

	 
	return CMD_SUCCESS;
}

DEFUN (
	vty_ts_bcm_vlan_show,
	vty_ts_bcm_vlan_show_cmd,
	"show ts_vlan <1-4095>",
	CMD_SHOW
	CMD_TS_BCM_VLAN_SHOW_STR
	CMD_TS_VLAN_ID_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u32_t port_id = 0, port;
	oltport pbmp;

	//dhcp snooping state
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	dhcp_msg.vlan_id = atoi(argv[0]);

	rv = ts_BCMvlanshow(&dhcp_msg);
	if( rv != CMD_SUCCESS)
	{
		vty_out(vty, "Error ts_BCMvlanshow faild.rv(%d)%s",rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	else
	{
		vty_out(vty, "%-12s: %d%s","Vlan id", dhcp_msg.vlan_id, VTY_NEWLINE);
		vty_out(vty, "%-12s: 0x%x%s","tag port",dhcp_msg.tagPm, VTY_NEWLINE);
		vty_out(vty, "%-12s: 0x%x%s","untag port",dhcp_msg.untagPm, VTY_NEWLINE);
	}
	
	return CMD_SUCCESS;
}

/********************ARP**********************/

#if 0

DEFUN (
	vty_ts_arp_fwd_mode_set,
	vty_ts_arp_fwd_mode_set_cmd,
	"arp mode (l2|l3)",
	CMD_TS_ARP_FWD_MODE_STR
	CMD_DHCP_MODE_STR
	CMD_DHCP_MODE_L2_STR
	CMD_DHCP_MODE_L3_STR)
{

	int rv = CMD_SUCCESS;
	ts_dhcp_msg msg;
	//int fwd_mode;

	
	memset(&msg, 0x00, sizeof(ts_dhcp_msg));
	if( !strcmp("l2", argv[0]))
	{
		msg.mode = TS_DHCP_FORWARD_MODE_L2;
	}
	else if(!strcmp("l3", argv[0]))
	{
		msg.mode = TS_DHCP_FORWARD_MODE_L3;
	}
	
	rv = bsp_ArpFwdModeSet(&msg);
	if( rv != CMD_SUCCESS)
	{
		vty_out(vty, "Error bsp_ArpFwdModeSet faild.rv(%d)%s",rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	
	return CMD_SUCCESS;
}

	DEFUN (
		vty_ts_arp_fwd_mode_get,
		vty_ts_arp_fwd_mode_get_cmd,
		"show arp mode",
		CMD_SHOW
		CMD_TS_ARP_FWD_MODE_STR
		CMD_DHCP_MODE_STR)
	{
	
		int rv = CMD_SUCCESS;
		ts_dhcp_msg msg;
		//int fwd_mode;
	
		
		memset(&msg, 0x00, sizeof(ts_dhcp_msg));

		rv = bsp_ArpFwdModeGet(&msg);
		if( rv != CMD_SUCCESS)
		{
			vty_out(vty, "Error bsp_ArpFwdModeSet faild.rv(%d)%s",rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		else
		{
			vty_out(vty, "%-20s: %s%s","Arp forward mode",dhcpFwdModeStr[msg.mode], VTY_NEWLINE);
		}
		
		return CMD_SUCCESS;
	}

int dhcpMode_cli_config_write(struct vty *vty)
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;

	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	vty_out(vty,"![Dhcp_fwd_mode]%s",VTY_NEWLINE);
	 rv = bsp_dhcp_mode_get(&dhcp_msg);
	 if( rv != CMD_SUCCESS)
	 {
	 	vty_out(vty, "!  Error(mode): Operation fail[%d]!%s", rv,VTY_NEWLINE);  
		 goto DIRECT_EXIT;
	 }

	 if(dhcp_msg.msg[0] == TS_DHCP_FORWARD_MODE_L3)
	 {
	 	vty_out(vty, "%s%s","dhcp mode l3", VTY_NEWLINE);
	 }
	 else
	 {
	 	goto DIRECT_EXIT;
	 }

	DIRECT_EXIT: 
	vty_out(vty, "!%s", VTY_NEWLINE);
    
    return 1;
}

int dhcpRelay_cli_config_write(struct vty *vty)
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u32_t port_id = 0, port;
	oltport pbmp;

	//dhcp relay state
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	 vty_out(vty,"![Dhcp_relay]%s",VTY_NEWLINE);
	 rv = bsp_dhcp_realy_state_get(&dhcp_msg);
	 if( rv != CMD_SUCCESS)
	 {
		vty_out(vty, "!  Error(state): Operation fail[%d]!%s", rv,VTY_NEWLINE);  
        goto DIRECT_EXIT;
	 }

	 if( dhcp_msg.msg[0] == TS_DHCP_STATE_ENABLED )
	 {
	 	vty_out(vty, "%s%s","dhcp-relay state enable", VTY_NEWLINE);
	
	 }
	 else
	 {
	 	goto DIRECT_EXIT;
	 }

	//dhcp relay egress port
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	 rv = bsp_dhcp_relay_egress_port_get(&dhcp_msg);
	 if( rv != CMD_SUCCESS)
	 {
		vty_out(vty, "!  Error(egress port): Operation fail[%d]!%s", rv,VTY_NEWLINE);  
        goto DIRECT_EXIT;
	 }
	 
	 if( dhcp_msg.portid != 0)
	 {
		vty_out(vty, "%s %d%s","dhcp-relay egress-port ge", dhcp_msg.portid-SYS_PON_PORT_MAX , VTY_NEWLINE);
		
	 }


	//dhcp relay server ip
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	 rv = bsp_dhcp_relay_server_ip_get(&dhcp_msg);
	 if( rv != CMD_SUCCESS)
	 {
		vty_out(vty, "!  Error(server ip): Operation fail[%d]!%s", rv,VTY_NEWLINE);  
        goto DIRECT_EXIT;
	 }

	 int ipaddr;
	 vty_ipstr_to_numeric(dhcp_msg.msg, &ipaddr);
	 if(ipaddr != 0x0)
	 {
		vty_out(vty, "%s %s%s","dhcp-relay server-ip",dhcp_msg.msg, VTY_NEWLINE);
		
	 }

	 //dhcp relay option60
	 memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	 rv = bsp_dhcp_relay_option60_get(&dhcp_msg);
	if(rv != CMD_SUCCESS)	
	{
		vty_out(vty, "!  Error(option 60): Operation fail[%d]!%s", rv,VTY_NEWLINE);  
        goto DIRECT_EXIT;
	}
		
	if( dhcp_msg.dhcp_act < TS_DHOP_ACTION_END )
	{
		
		if( dhcp_msg.dhcp_act == TS_DHOP_ACTION_REPLACE )
		{
			//vty_out(vty, "111111==> %s%s",dhcp_msg.msg, VTY_NEWLINE);
			vty_out(vty, "%s %s%s","dhcp-relay option60 replace",dhcp_msg.msg, VTY_NEWLINE);
		}
		else
		{
			//vty_out(vty, "222==> %s%s",dhcp_msg.msg, VTY_NEWLINE);
			vty_out(vty, "%s %s%s","dhcp-relay option60",dhcpOp82strategyStr[dhcp_msg.dhcp_act], VTY_NEWLINE);
		}
	}

	DIRECT_EXIT: 
	vty_out(vty, "!%s", VTY_NEWLINE);
    
    return 1;
}

int dhcpSnooping_cli_config_write(struct vty *vty)
{
	u32_t port_id = 0, port;
	oltport pbmp;
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u8_t tmp_buff[100] = {0};

	vty_out(vty,"![Dhcp_Snooping]%s",VTY_NEWLINE);
	//dhcp snooping state
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	 rv = bsp_dhcp_snooping_state_get(&dhcp_msg);
	 if( rv != CMD_SUCCESS)
	 {
		vty_out(vty, "!  Error(state): Operation fail[%d]!%s", rv,VTY_NEWLINE);  
        goto DIRECT_EXIT;
	 }
	 if( dhcp_msg.msg[0] == TS_DHCP_STATE_ENABLED )
	 {
		vty_out(vty, "%s %s%s","dhcp-snooping", statePstr[dhcp_msg.msg[0]], VTY_NEWLINE);
		
	 }
	 else
	 {
	 	 goto DIRECT_EXIT;
	 }
	//dhcp snooping option information
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	rv = bsp_DhcpSnoopingOp82InformationGet(&dhcp_msg);
	if(rv)	
	{		
		vty_out(vty, "!  Error(information): Operation fail[%d]!%s", rv,VTY_NEWLINE);  
        goto DIRECT_EXIT;
	}
	
	if( dhcp_msg.dhcp_act < TS_DHOP_ACTION_END)
	{
		//vty_out(vty, "%s %s%s","dhcp-snooping information",dhcpOp82strategyStr[dhcp_msg.dhcp_act], VTY_NEWLINE);
		if( dhcp_msg.dhcp_act == TS_DHOP_ACTION_REPLACE )
		{
			vty_out(vty, "%s %s%s","dhcp-snooping information replace",dhcp_msg.msg, VTY_NEWLINE);
			
		}
		else
		{
			vty_out(vty, "%s %s%s","dhcp-snooping information",dhcpOp82strategyStr[dhcp_msg.dhcp_act], VTY_NEWLINE);
		}
	}
	//dhcp snooping trust
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
	for(port_id = 1; port_id <=TS_ALL_PORT_MAX_NUMBER; port_id++ )
	{
		dhcp_msg.portid = port_id;
		rv = bsp_dhcp_snooping_trust_get(&dhcp_msg);
		if(rv)	
		{
			vty_out(vty, "!  Error(trust):port(%d) Operation fail[%d]!%s",port_id, rv,VTY_NEWLINE); 
		}
		else
		{
			//pon
			memset(tmp_buff,0,100);
			if(port_id<=SYS_PON_PORT_MAX)
			{
				sprintf(tmp_buff,"%s%d","interface gpon-olt 0/",port_id);
			}
			else if( port_id>SYS_PON_PORT_MAX && ( port_id<=(SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX) ))
			{
				sprintf(tmp_buff,"%s%d","interface ge 0/",port_id-SYS_PON_PORT_MAX);
			}
			else
			{
				sprintf(tmp_buff,"%s%d","interface xge 0/",port_id-SYS_PON_PORT_MAX-SYS_SW_GE_PORT_MAX);
			}
			
			vty_out(vty, "%s%s",tmp_buff, VTY_NEWLINE);
			
			if( dhcp_msg.flags == TS_DHCP_STATE_ENABLED)
				vty_out(vty, "%s%s","dhcp-snooping trust",VTY_NEWLINE);
			else
				vty_out(vty, "%s%s","no dhcp-snooping trust",VTY_NEWLINE);

			vty_out(vty, "%s%s","exit",VTY_NEWLINE);
			
		}
	}
	
	DIRECT_EXIT: 
	vty_out(vty, "!%s", VTY_NEWLINE);
    
    return 1;
}

int dhcpPortServer_cli_config_write(struct vty *vty)
{
	u32_t port_id = 0, port;
	oltport pbmp;
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg;
	u8_t tmp_buff[100] = {0};
	//ts_uint32 port_id =0;
	
	vty_out(vty,"![Dhcp_Port_Server]%s",VTY_NEWLINE);

	for(port_id =1;port_id<=TS_ALL_PORT_MAX_NUMBER;port_id++)
	{
		memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));
		dhcp_msg.portid = port_id;
		rv = bsp_DhcpLocalServerInfoGet(&dhcp_msg);
		if(rv)
		{
			vty_out(vty, "!  Error(information): Operation fail[%d]!%s", rv,VTY_NEWLINE);  
        	goto DIRECT_EXIT;
		}

		if(dhcp_msg.lser.state == TS_DHCP_STATE_ENABLED)
		{
			memset(tmp_buff,0,100);
			if(port_id<=SYS_PON_PORT_MAX)
			{
				sprintf(tmp_buff,"%s%d","interface gpon-olt 0/",port_id);
			}
			else if( port_id>SYS_PON_PORT_MAX && ( port_id<=(SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX) ))
			{
				sprintf(tmp_buff,"%s%d","interface ge 0/",port_id-SYS_PON_PORT_MAX);
			}
			else
			{
				sprintf(tmp_buff,"%s%d","interface xge 0/",port_id-SYS_PON_PORT_MAX-SYS_SW_GE_PORT_MAX);
			}
			
			vty_out(vty, "%s%s",tmp_buff, VTY_NEWLINE);
			//state
			vty_out(vty, "%s%s","dhcp local-server enable",VTY_NEWLINE);

			//serevr-ip	
			vty_out(vty, "%s %d.%d.%d.%d%s","dhcp local-server server-ip",dhcp_msg.lser.server_ip[0], \
							dhcp_msg.lser.server_ip[1],dhcp_msg.lser.server_ip[2],dhcp_msg.lser.server_ip[3],VTY_NEWLINE);

			//gw-ip
			vty_out(vty, "%s %d.%d.%d.%d%s","dhcp local-server gw-ip",dhcp_msg.lser.gw_addr[0], \
							dhcp_msg.lser.gw_addr[1],dhcp_msg.lser.gw_addr[2],dhcp_msg.lser.gw_addr[3],VTY_NEWLINE);

			//ip-pool (default netmask 255.255.255.0)
			vty_out(vty, "%s start-ip %d.%d.%d.%d end-ip %d.%d.%d.%d%s","dhcp local-server ip-pool", \
							dhcp_msg.lser.start_ip[0], dhcp_msg.lser.start_ip[1],dhcp_msg.lser.start_ip[2],dhcp_msg.lser.start_ip[3],\
							dhcp_msg.lser.end_ip[0], dhcp_msg.lser.end_ip[1],dhcp_msg.lser.end_ip[2],dhcp_msg.lser.end_ip[3],VTY_NEWLINE);

			//dns
			if(dhcp_msg.lser.dnsMode == TS_DHCP_DNS_MODE_AUTOMATIC )
			{
				vty_out(vty, "%s%s","dhcp local-server dns-mode auto",VTY_NEWLINE);
			}
			else if(dhcp_msg.lser.dnsMode == TS_DHCP_DNS_MODE_MANUAL)
			{
					vty_out(vty, "%s dns1 %d.%d.%d.%d dns2 %d.%d.%d.%d dns3 %d.%d.%d.%d%s","dhcp local-server dns-mode manual", \
						dhcp_msg.lser.dhs1[0],dhcp_msg.lser.dhs1[1],dhcp_msg.lser.dhs1[2],dhcp_msg.lser.dhs1[3], \
						dhcp_msg.lser.dhs2[0],dhcp_msg.lser.dhs2[1],dhcp_msg.lser.dhs2[2],dhcp_msg.lser.dhs2[3], \
						dhcp_msg.lser.dhs3[0],dhcp_msg.lser.dhs3[1],dhcp_msg.lser.dhs3[2],dhcp_msg.lser.dhs3[3], \
						VTY_NEWLINE);
			}

			//domain name
			vty_out(vty, "%s %s%s","dhcp local-server domain-name",dhcp_msg.lser.domain_name,VTY_NEWLINE);

			//leaseTime
			if(dhcp_msg.lser.leaseTime == -1)
				dhcp_msg.lser.leaseTime = 0xffffffff;
			
			vty_out(vty, "%s %d%s","dhcp local-server lease-time",dhcp_msg.lser.leaseTime,VTY_NEWLINE);
			vty_out(vty, "%s%s","exit",VTY_NEWLINE);
		}
		else
		{
			vty_out(vty, "!%s", VTY_NEWLINE);
			continue;
		}
		
	}
	
	
	DIRECT_EXIT: 
	vty_out(vty, "!%s", VTY_NEWLINE);
    
    return 1;
}
#endif

///////////////////////////////////////////////////////////////////////////
/*added by Mandy @20201127*/

DEFUN (vty_dhcp_mode_set_snooping,
    vty_dhcp_mode_set_snooping_cmd,
    "dhcp mode snooping",
	CMD_DHCP_CONFIG_STR
	CMD_DHCP_MODE_STR
	CMD_DHCP_MODE_SNOOPING_PROMPT)
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg = {0};
	unsigned char dhcp_mode;
	memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));	 

    dhcp_mode = TS_DHCP_MODE_SNOOPING;

	dhcp_msg.msg[0] = dhcp_mode;

    rv = bsp_dhcp_mode_set(&dhcp_msg);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN (vty_dhcp_snooping_set_port_trust,
    vty_dhcp_snooping_set_port_trust_cmd,
    "dhcp-snooping (trust|untrust)",
	CMD_DHCP_SNOOPING_CONFIG_STR
	CMD_DHCP_SNOOP_TRUST_PORT_PROMPT
	CMD_DHCP_SNOOP_UNTRUST_PORT_PROMPT)
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg = {0};
 	u32_t port_id = 0, port;
	oltport pbmp;
    sw_dhcp_snoop_port_cfg_t *p_portCfg;

    p_portCfg = dhcp_msg.msg;

    if(GE_NODE == vty->node || GE_MULTI_NODE == vty->node){
		port_id = vty->env.ge_port_id;
		port = geport_to_index(port_id);
		set_geport_bit(port_id,pbmp);
	}else if(GPON_OLT_NODE == vty->node || GPON_MULTI_NODE == vty->node){
		port_id = vty->env.pon_port_id; 	
		port = ponport_to_index(port_id);
		set_ponport_bit(port_id,pbmp);
	}
    #ifdef XGE_SUPPORT
	else if(XGE_NODE == vty->node || XGE_MULTI_NODE == vty->node){
		port_id = vty->env.xge_port_id;
		port = xgeport_to_index(port_id);
		set_xgeport_bit(port_id,pbmp);
	}
    #endif  

	dhcp_msg.portid = port;

    if(!strcmp(argv[0], "trust"))
        p_portCfg->trust = DHCP_SNOOPING_TRUST_ENABLED;
    else
        p_portCfg->trust = DHCP_SNOOPING_TRUST_DISABLED;

	dhcp_msg.sub_action = CMD_DHCP_SNOOPING_TRUST_SET;
	
    rv = bsp_sw_dhcp_snooping_set(&dhcp_msg);
    if(CMD_SUCCESS != rv){
	SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN (vty_dhcp_snooping_set_port_trust_range,
    vty_dhcp_snooping_set_port_trust_range_cmd,
    "dhcp-snooping (trust|untrust)",
        CMD_DHCP_SNOOPING_CONFIG_STR
        CMD_DHCP_SNOOP_TRUST_PORT_PROMPT
        CMD_DHCP_SNOOP_UNTRUST_PORT_PROMPT)
{
   int port = 0;      
   if(GE_MULTI_NODE == vty->node){
      for(port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++){
         vty->env.ge_port_id = port;
         vty_dhcp_snooping_set_port_trust(self, vty, argc, argv);
      }
   }
#ifdef XGE_SUPPORT
   else if(XGE_MULTI_NODE == vty->node){
      for(port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++){
         vty->env.xge_port_id = port;
         vty_dhcp_snooping_set_port_trust(self, vty, argc, argv);
      }
   }
#endif   

   return CMD_SUCCESS;
}

DEFUN (vty_dhcp_snooping_show_binding,
    vty_dhcp_snooping_show_binding_cmd,
    "show dhcp-snooping binding",
	CMD_SHOW
	CMD_DHCP_SNOOPING_CONFIG_STR
	CMD_DHCP_SNOOP_BINDING_INFO_PROMPT)
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg = {0};
	sw_dhcpSnoopDb_entry_t *p_Entry;
    sw_dhcpSnoopDb_table_t *p_dhcpSnoopDbTable;
    int index, i;
    char buf[20];
    
    TS_VTY_SHM_PARAM_DEFINE
    TS_VTY_SHM_CREAT(KEY_SW_DHCP_SNOOP_GET_BINDING, sizeof(sw_dhcpSnoopDb_table_t), p_dhcpSnoopDbTable)

    dhcp_msg.rsv = KEY_SW_DHCP_SNOOP_GET_BINDING;
    
    rv = bsp_sw_dhcp_snooping_get_all(&dhcp_msg);  
    if(CMD_SUCCESS != rv){
        vty_out(vty, "!  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE); 
        goto SHM_DETACH;
    }

    vty_out(vty, "  -----------------------------------------------------------%s", VTY_NEWLINE);
    vty_out(vty, "  MAC                IP               VLAN  PORT    LeaseTime%s", VTY_NEWLINE);
    vty_out(vty, "  -----------------------------------------------------------%s", VTY_NEWLINE);

    for(i = 0, index = 0; i < TS_DHCP_SNOOP_DB_MAX_NUM; i++){
        if(index >= p_dhcpSnoopDbTable->num)
            break;
        p_Entry = &p_dhcpSnoopDbTable->entry[i];
        if(TRUE != p_Entry->valid) continue;
        index++;

        vty_out(vty, "  %02X:%02X:%02X:%02X:%02X:%02X  ", p_Entry->mac[0],p_Entry->mac[1],p_Entry->mac[2]
                                                        , p_Entry->mac[3],p_Entry->mac[4],p_Entry->mac[5]);
        memset(buf, 0x0, sizeof(buf));
        sprintf(buf, "%d.%d.%d.%d", (p_Entry->ip>>24)&0xff, (p_Entry->ip>>16)&0xff
                                 , (p_Entry->ip>>8)&0xff, p_Entry->ip&0xff);
        vty_out(vty, "%-15s  ", buf);
        vty_out(vty, "%-4d  ", p_Entry->vlan_id);
        
        if(p_Entry->lg_port_id == 0)
        {
            vty_out(vty, "%-5s   ", "CPU");
        }
        else if(p_Entry->lg_port_id <= SYS_PON_PORT_MAX)
        {
            vty_out(vty, "PON%02d   ", p_Entry->lg_port_id);
        }
        else if(p_Entry->lg_port_id <= (SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX))
        {
            vty_out(vty, "GE%-3d   ", p_Entry->lg_port_id-SYS_PON_PORT_MAX);
        }
        else if(p_Entry->lg_port_id <= SYS_PORT_MAX)
        {
            vty_out(vty, "XGE%-2d   ", p_Entry->lg_port_id-SYS_PON_PORT_MAX-SYS_SW_GE_PORT_MAX);
        }
        else
        {
            vty_out(vty, "%-5s(%d) 	 ", "Unknown", p_Entry->lg_port_id);
        }
        
        vty_out(vty, "%-9d ", p_Entry->leaseTime);
        vty_out(vty, "%s", VTY_NEWLINE);
    }

    vty_out(vty, "  -----------------------------------------------------------%s", VTY_NEWLINE);
    vty_out(vty, "  Total Num: %d%s", p_dhcpSnoopDbTable->num, VTY_NEWLINE);

    TS_VTY_SHM_REMOVE

    return CMD_SUCCESS;
}

DEFUN (vty_dhcp_snooping_binding_clear,
    vty_dhcp_snooping_binding_clear_cmd,
    "clear dhcp-snooping binding",
	CMD_CLEAR_PROMPT
	CMD_DHCP_SNOOPING_CONFIG_STR
	CMD_DHCP_SNOOP_BINDING_INFO_PROMPT)
{
	int rv = CMD_SUCCESS;
	ts_dhcp_msg dhcp_msg = {0};

	dhcp_msg.sub_action = CMD_DHCP_SNOOPING_BINDING_CLEAR;
	
    rv = bsp_sw_dhcp_snooping_set(&dhcp_msg);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

///////////////////////////////////////////////////////////////////////////


int switch_dhcpv4_config_write(struct vty* vty)
{
	int rv = CMD_SUCCESS;
	int index;
	unsigned char ipbuf[20]={0};
	ts_dhcp_msg dhcp_msg={0};
	ts_dhcpv4_relay_server_entry * p_relay_server;
    unsigned char dhcp_mode;
    int port_id;
    
	vty_out(vty, "%s", VTY_NEWLINE);
	vty_out(vty, "! %s", VTY_NEWLINE);
	vty_out(vty, "![DHCPv4]%s", VTY_NEWLINE);
    
    rv = bsp_dhcp_mode_get(&dhcp_msg);
    if(rv)  
    {       
        //vty_out(vty, "Error dhcp forward mode get failed.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    dhcp_mode = dhcp_msg.msg[0];    
    
    memset(&dhcp_msg, 0x00, sizeof(ts_dhcp_msg));    

	rv = bsp_DhcpRelayInformationShow(&dhcp_msg);
	if(rv){		
		return rv;
	}

	p_relay_server = (ts_dhcpv4_relay_server_entry *)dhcp_msg.msg;

	if(dhcp_mode == TS_DHCP_MODE_L2_FORWARD){
		vty_out(vty, "dhcp mode l2 forward%s", VTY_NEWLINE);
	}else {
	    if(dhcp_mode == TS_DHCP_MODE_L2_RELAY){
		    vty_out(vty, "dhcp mode l2 relay %s", VTY_NEWLINE);
	    }
        else if(dhcp_mode == TS_DHCP_MODE_L3_RELAY){
		    vty_out(vty, "dhcp mode l3 relay %s", VTY_NEWLINE);
	    }
        else if(dhcp_mode == TS_DHCP_MODE_SNOOPING){
		    vty_out(vty, "dhcp mode snooping %s", VTY_NEWLINE);
	    }

		if(p_relay_server->option82_state){
			vty_out(vty, "dhcp-relay option82 state enable %s", VTY_NEWLINE);			
			if(p_relay_server->option82_mode == ACT_DROP){
				vty_out(vty, "dhcp-relay option82 drop %s", VTY_NEWLINE);
			}else if(p_relay_server->option82_mode == ACT_FORWARD_UNCHANGE){
				vty_out(vty, "dhcp-relay option82 forward-unchange %s", VTY_NEWLINE);
			}else if(p_relay_server->option82_mode == ACT_FORWARD_APPEND || p_relay_server->option82_mode == ACT_FORWARD_REPLACE){
			    vty_out(vty, "dhcp-relay option82 %s %s", option82ActionStr[p_relay_server->option82_mode], VTY_NEWLINE);
#if 0
				if(!p_relay_server->circuit_default){
					if(p_relay_server->circuit_mode == 1){	//ascii-string
						vty_out(vty, "dhcp-relay option82 %s circuit-id ascii-string %s%s", option82ActionStr[p_relay_server->option82_mode], p_relay_server->circuit_id, VTY_NEWLINE);
					}else if(p_relay_server->circuit_mode == 2){	//hex-string
						vty_out(vty, "dhcp-relay option82 %s circuit-id hex-string ", option82ActionStr[p_relay_server->option82_mode]);
						for(index=0; index<p_relay_server->circuit_id_len; index++){
							vty_out(vty, "%02X", p_relay_server->circuit_id[index]);
						}
						vty_out(vty, "%s", VTY_NEWLINE);
					}
#endif
                if(p_relay_server->circuit_key){
                    switch(p_relay_server->circuit_key)
                    {
                        case 1:
                            vty_out(vty, "dhcp-relay option82 circuit-id string %s%s", p_relay_server->circuit_id, VTY_NEWLINE);
                            break;
                        case 2:     //sysip
                            vty_out(vty, "dhcp-relay option82 circuit-id sysip %s", VTY_NEWLINE);
                            break;
                        case 3:     //sysname
                            vty_out(vty, "dhcp-relay option82 circuit-id sysname %s", VTY_NEWLINE);
                            break;
                        case 4:     //svlan
                            vty_out(vty, "dhcp-relay option82 circuit-id svlan %s", VTY_NEWLINE);
                            break;
                        case 5:     //cvlan
                            vty_out(vty, "dhcp-relay option82 circuit-id cvlan %s", VTY_NEWLINE);
                            break;
                        case 6:     //slot
                            vty_out(vty, "dhcp-relay option82 circuit-id slot %s", VTY_NEWLINE);
                            break;
                        case 7:     //subslot
                            vty_out(vty, "dhcp-relay option82 circuit-id subslot %s", VTY_NEWLINE);
                            break;
                        case 8:     //device mac
                            vty_out(vty, "dhcp-relay option82 circuit-id mac %s", VTY_NEWLINE);
                            break;
                        case 9:     //port id
                            vty_out(vty, "dhcp-relay option82 circuit-id port %s", VTY_NEWLINE);
                            break;
                        case 10:    //port name
                            vty_out(vty, "dhcp-relay option82 circuit-id portname %s", VTY_NEWLINE);
                            break;
                        case 11:    //client mac
                            vty_out(vty, "dhcp-relay option82 circuit-id clientmac %s", VTY_NEWLINE);
                            break;
                        case 12:    //onu id
                            vty_out(vty, "dhcp-relay option82 circuit-id ontid %s", VTY_NEWLINE);
                            break;
                        case 13:    //pon id
                            vty_out(vty, "dhcp-relay option82 circuit-id ontport %s", VTY_NEWLINE);
                            break;
                        case 14:    //gponsn
                            vty_out(vty, "dhcp-relay option82 circuit-id ontsn %s", VTY_NEWLINE);
                            break;
                        case 15:    //gemport
                            vty_out(vty, "dhcp-relay option82 circuit-id gemport %s", VTY_NEWLINE);
                            break;
                        default:
                            vty_out(vty, "dhcp-relay option82 circuit-id string %s", VTY_NEWLINE);
                            break;
                    }
	            }
#if 0
				}else{
					vty_out(vty, "dhcp-relay option82 %s circuit-id default%s", option82ActionStr[p_relay_server->option82_mode], VTY_NEWLINE);
				}
#endif
                if(p_relay_server->remote_key){
                    switch(p_relay_server->remote_key)
                    {
                        case 1:
                            vty_out(vty, "dhcp-relay option82 remote-id string %s%s", p_relay_server->remote_id, VTY_NEWLINE);
                            break;
                        case 2:     //sysip
                            vty_out(vty, "dhcp-relay option82 remote-id sysip %s", VTY_NEWLINE);
                            break;
                        case 3:     //sysname
                            vty_out(vty, "dhcp-relay option82 remote-id sysname %s", VTY_NEWLINE);
                            break;
                        case 4:     //svlan
                            vty_out(vty, "dhcp-relay option82 remote-id svlan %s", VTY_NEWLINE);
                            break;
                        case 5:     //cvlan
                            vty_out(vty, "dhcp-relay option82 remote-id cvlan %s", VTY_NEWLINE);
                            break;
                        case 6:     //slot
                            vty_out(vty, "dhcp-relay option82 remote-id slot %s", VTY_NEWLINE);
                            break;
                        case 7:     //subslot
                            vty_out(vty, "dhcp-relay option82 remote-id subslot %s", VTY_NEWLINE);
                            break;
                        case 8:     //device mac
                            vty_out(vty, "dhcp-relay option82 remote-id mac %s", VTY_NEWLINE);
                            break;
                        case 9:     //port id
                            vty_out(vty, "dhcp-relay option82 remote-id port %s", VTY_NEWLINE);
                            break;
                        case 10:    //port name
                            vty_out(vty, "dhcp-relay option82 remote-id portname %s", VTY_NEWLINE);
                            break;
                        case 11:    //client mac
                            vty_out(vty, "dhcp-relay option82 remote-id clientmac %s", VTY_NEWLINE);
                            break;
                        case 12:    //onu id
                            vty_out(vty, "dhcp-relay option82 remote-id ontid %s", VTY_NEWLINE);
                            break;
                        case 13:    //pon id
                            vty_out(vty, "dhcp-relay option82 remote-id ontport %s", VTY_NEWLINE);
                            break;
                        case 14:    //gponsn
                            vty_out(vty, "dhcp-relay option82 remote-id ontsn %s", VTY_NEWLINE);
                            break;
                        case 15:    //gemport
                            vty_out(vty, "dhcp-relay option82 remote-id gemport %s", VTY_NEWLINE);
                            break;
                        default:
                            vty_out(vty, "dhcp-relay option82 remote-id string %s", VTY_NEWLINE);
                            break;
                    }
	            }

			}			
		}else{
			vty_out(vty, "dhcp-relay option82 state disable %s", VTY_NEWLINE);
		}
		
		if(p_relay_server->vlan_id && dhcp_mode == TS_DHCP_MODE_L3_RELAY){
			vty_out(vty, "dhcp-relay interface vlanif-%hu server-ip %s %s", p_relay_server->vlan_id, inet_ntop(AF_INET, (const void *)&p_relay_server->server_addr, ipbuf, sizeof(ipbuf)), VTY_NEWLINE);
		}else{
		
		}
        if(dhcp_mode == TS_DHCP_MODE_L2_RELAY){
            port_id = p_relay_server->portid;
            if((port_id > SYS_PON_PORT_MAX)&&(port_id <= (SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX))){
               // sprintf(buf, "GE%02d", port_id-SYS_PON_PORT_MAX);
                vty_out(vty, "dhcp-relay egress-port ge %d %s", port_id-SYS_PON_PORT_MAX, VTY_NEWLINE);
            }
            #ifdef XGE_SUPPORT
            else if((port_id > (SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX))&&
                (port_id <= (SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MAX))){
                  //sprintf(buf, "XGE%02d", port_id-SYS_SW_GE_PORT_MAX-SYS_PON_PORT_MAX);
                 vty_out(vty, "dhcp-relay egress-port xge %d %s", port_id-SYS_SW_GE_PORT_MAX-SYS_PON_PORT_MAX, VTY_NEWLINE);
            }
            #endif	            
            
        }
	}
	vty_out(vty, "!%s", VTY_NEWLINE);
	return CMD_SUCCESS;

	return 0;
}

DEFUN (vty_dhcpv4_show_running_config_all,
    vty_dhcpv4_show_running_config_all_cmd,
    "show running-config dhcpv4",
    CMD_SHOW
    CMD_RUNNING_CONFIG_PROMPT
    CMD_DHCPV4_CONFIG_PROMPT)
{

    switch_dhcpv4_config_write(vty);

    return CMD_SUCCESS;
}
void switch_dhcp_vty_init(void)
{
	//install_element (CONFIG_NODE, &vty_dhcp_init_cmd);
	install_element (CONFIG_NODE, &vty_dhcp_mode_set_cmd); 
	install_element (CONFIG_NODE, &vty_dhcp_mode_set_l2_cmd);
	install_element (CONFIG_NODE, &vty_dhcp_mode_set_l3_cmd);     
	install_element (CONFIG_NODE, &vty_dhcp_mode_get_cmd);    
	install_element (CONFIG_NODE, &vty_dhcpv4_show_running_config_all_cmd);
	install_element (ENABLE_NODE, &vty_dhcpv4_show_running_config_all_cmd);

	//install_element (CONFIG_NODE, &vty_dhcp_relay_state_set_cmd);
	//install_element (CONFIG_NODE, &vty_dhcp_relay_state_get_cmd); 

	install_element (CONFIG_NODE, &vty_dhcp_relay_egress_port_set_cmd); 
	//install_element (CONFIG_NODE, &vty_dhcp_relay_egress_port_get_cmd); 

#if 0	
	install_element (CONFIG_NODE, &vty_dhcp_snooping_state_set_cmd); 
	install_element (CONFIG_NODE, &vty_dhcp_snooping_state_get_cmd);

	//install_element (CONFIG_NODE, &vty_dhcp_snooping_state_set_cmd);  
	install_element (CONFIG_NODE, &vty_dhcp_server_group_ip_set_cmd); 
	install_element (CONFIG_NODE, &vty_dhcp_server_group_ip_get_cmd);
	//install_element (CONFIG_NODE, &vty_dhcp_option82_strategy_set_cmd);
	//install_element (CONFIG_NODE, &vty_dhcp_option82_strategy_get_cmd);





	install_element (CONFIG_NODE, &vty_dhcp_relay_option60_set_cmd); 
	install_element (CONFIG_NODE, &vty_dhcp_relay_option60_get_cmd); 

	install_element (CONFIG_NODE, &vty_dhcp_snooping_option82_infomation_set_cmd); 
	install_element (CONFIG_NODE, &vty_dhcp_snooping_option82_infomation_get_cmd); 

	install_element (CONFIG_NODE, &vty_dhcp_basic_info_get_cmd); 
	install_element (CONFIG_NODE, &vty_dhcp_relay_basic_info_get_cmd); 
	install_element (CONFIG_NODE, &vty_dhcp_snooping_basic_info_get_cmd); 

	//	install_element (GE_NODE, &vty_dhcp_option60_action_set_cmd);
	//	install_element (GE_NODE, &vty_dhcp_option60_action_get_cmd);

	install_element (GE_NODE, &vty_dhcp_snooping_trust_set_cmd);
	install_element (GE_NODE, &vty_dhcp_snooping_trust_del_cmd);

	install_element (GE_NODE, &vty_dhcp_port_local_server_state_set_cmd);
	install_element (GE_NODE, &vty_dhcp_port_local_server_ip_set_cmd);
	install_element (GE_NODE, &vty_dhcp_port_local_server_ip_pool_set_cmd);
	install_element (GE_NODE, &vty_dhcp_port_local_server_gateway_set_cmd);
	install_element (GE_NODE, &vty_dhcp_port_local_server_lease_time_set_cmd);
	install_element (GE_NODE, &vty_dhcp_port_local_server_domain_name_set_cmd);
	install_element (GE_NODE, &vty_dhcp_port_local_server_dns_mode_set_cmd);


	install_element (GE_NODE, &vty_dhcp_local_server_info_get_cmd);
	install_element (GE_NODE, &vty_dhcp_remote_client_info_get_cmd);
#endif
	install_element (CONFIG_NODE, &vty_dhcp_relay_server_ip_set_cmd); 
	//install_element (CONFIG_NODE, &vty_dhcp_relay_server_ip_get_cmd);
	install_element (CONFIG_NODE, &vty_no_dhcp_relay_server_ip_set_cmd);
	install_element (CONFIG_NODE, &vty_dhcp_relay_option82_set_with_forward_cmd);
	//install_element (CONFIG_NODE, &vty_dhcp_relay_option82_set_cmd);
	install_element (CONFIG_NODE, &vty_dhcp_relay_option82_set_circuit_id_cmd);
	install_element (CONFIG_NODE, &vty_dhcp_relay_option82_set_remote_id_cmd);
	install_element (CONFIG_NODE, &vty_dhcp_relay_option82_del_cmd);
	install_element (CONFIG_NODE, &vty_dhcp_relay_option82_state_set_cmd);
	install_element (CONFIG_NODE, &vty_dhcp_relay_show_cmd);

#if 0	
#ifdef XGE_SUPPORT
	//	install_element (XGE_NODE, &vty_dhcp_option60_action_set_cmd);
	//	install_element (XGE_NODE, &vty_dhcp_option60_action_get_cmd);

	install_element (XGE_NODE, &vty_dhcp_snooping_trust_set_cmd);
	install_element (XGE_NODE, &vty_dhcp_snooping_trust_del_cmd);

	install_element (XGE_NODE, &vty_dhcp_port_local_server_state_set_cmd);
	install_element (XGE_NODE, &vty_dhcp_port_local_server_ip_set_cmd);
	install_element (XGE_NODE, &vty_dhcp_port_local_server_ip_pool_set_cmd);
	install_element (XGE_NODE, &vty_dhcp_port_local_server_gateway_set_cmd);
	install_element (XGE_NODE, &vty_dhcp_port_local_server_lease_time_set_cmd);
	install_element (XGE_NODE, &vty_dhcp_port_local_server_domain_name_set_cmd);
	install_element (XGE_NODE, &vty_dhcp_port_local_server_dns_mode_set_cmd);

	install_element (XGE_NODE, &vty_dhcp_local_server_info_get_cmd);
	install_element (XGE_NODE, &vty_dhcp_remote_client_info_get_cmd);
#endif
	//	install_element (GPON_OLT_NODE, &vty_dhcp_option60_action_set_cmd);
	//	install_element (GPON_OLT_NODE, &vty_dhcp_option60_action_get_cmd);

	install_element (GPON_OLT_NODE, &vty_dhcp_snooping_trust_set_cmd);
	install_element (GPON_OLT_NODE, &vty_dhcp_snooping_trust_del_cmd);

	install_element (GPON_OLT_NODE, &vty_dhcp_port_local_server_state_set_cmd);
	install_element (GPON_OLT_NODE, &vty_dhcp_port_local_server_ip_set_cmd);
	install_element (GPON_OLT_NODE, &vty_dhcp_port_local_server_ip_pool_set_cmd);
	install_element (GPON_OLT_NODE, &vty_dhcp_port_local_server_gateway_set_cmd);
	install_element (GPON_OLT_NODE, &vty_dhcp_port_local_server_lease_time_set_cmd);
	install_element (GPON_OLT_NODE, &vty_dhcp_port_local_server_domain_name_set_cmd);
	install_element (GPON_OLT_NODE, &vty_dhcp_port_local_server_dns_mode_set_cmd);

	install_element (GPON_OLT_NODE, &vty_dhcp_local_server_info_get_cmd);
	install_element (GPON_OLT_NODE, &vty_dhcp_remote_client_info_get_cmd);


	install_element (CONFIG_NODE, &vty_dhcp_snooping_trust_get_cmd); 


	install_element (DEBUG_NODE, &vty_ts_bcm_vlan_show_cmd); 

	//install_element (CONFIG_NODE, &vty_ts_arp_fwd_mode_get_cmd); 
	//install_element (CONFIG_NODE, &vty_ts_arp_fwd_mode_set_cmd); 
	//debug
	//install_element (CONFIG_NODE, &vty_debug_smac_port_set_cmd);
#endif	

	/*added by Mandy @20201127*/
	install_element (CONFIG_NODE, &vty_dhcp_mode_set_snooping_cmd);
	install_element (GE_NODE, &vty_dhcp_snooping_set_port_trust_cmd);
	install_element (GE_MULTI_NODE, &vty_dhcp_snooping_set_port_trust_range_cmd);
#ifdef XGE_SUPPORT
	install_element (XGE_NODE, &vty_dhcp_snooping_set_port_trust_cmd);
	install_element (XGE_MULTI_NODE, &vty_dhcp_snooping_set_port_trust_range_cmd);
#endif
	install_element (CONFIG_NODE, &vty_dhcp_snooping_show_binding_cmd);
	install_element (CONFIG_NODE, &vty_dhcp_snooping_binding_clear_cmd);

	//Added by Sriram@2023/4/25
	install_element (COMMON_NODE, &vty_dhcpv4_show_running_config_all_cmd);
	install_element (COMMON_NODE, &vty_dhcp_relay_show_cmd);
	install_element (COMMON_NODE, &vty_dhcp_snooping_show_binding_cmd);

	/*ended*/

}



