#include <zebra.h>
#include <thread.h>
#include <command.h>
#include <global.h>

#include <app_types.h>
#include <port_parse.h>
#include <ipc_global.h>
#include <app_global.h>
#include <cmd_help.h>
#include <semaphore.h>
#include <mqueue.h>
#include <err.h>
#include <switch_cmd.h>
#include <switch_err.h>
#include <vty_switch_err.h>
#include <switch.h>
#include <ts_cli_parsing.h>
#include <sw_bound.h>
#include <utility.h>

#include <mld_conf.h>
extern int errno ;


//igmp_vlan_config_info g_igmp_mld_mcastvlan_config;

#if 0
int ts_parse_index_two(char *dest ,char *source[])
{
    int i = 0;
    while( dest[i] != '\0' )
    {
        if(!isdigit(dest[i]))
        {
            if( i == 0 || ( dest[i] != '/') || ( !isdigit(dest[i+1]) ))
            {
                return -4;
            }
        }
        i++;
    }
    sscanf(dest,"%[^/]/%[^:]",source[0],source[1]);
    if(source[1][0] == '\0')
    {
        return -4;
    }
    i = 0;
    while( source[1][i] != '\0' )
    {
        if(!isdigit(source[1][i]))
        {
            return -4;
        }
        i++;
    }

    return EXIT_OK;
}

#endif
#define MLD_CONTROL //JUST FOR VIEW

DEFUN (mld_global_control,
    mld_global_control_cmd,
    "mld (enable|disable)",
    CMD_MLD_CONFIG_STR
    "Enable\n"
    "Disable\n")
{
    bool ctrl_flag;
    int rv = IPC_OK;
    ipv6_mld_msg_s msg;
	
    memset(&msg, 0x00, sizeof(ipv6_mld_msg_s));	

    if(!strcmp(argv[0], "enable")){
        ctrl_flag = TRUE;
    }else{
        ctrl_flag = FALSE;
    }

	msg.global_ctrl = ctrl_flag;
    
    rv = bsp_mld_global_ctrl_set(&msg);
    if(rv){
        vty_out(vty, "  Error: mld configure fail[%d].%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    }
	
    return CMD_SUCCESS;
}


#define SHOW_MLD_CONTROL //JUST FOR VIEW
   
DEFUN(show_mld_configration,
	show_mld_configuration_cmd,
	"show mld configuration",
	SHOW_STR
	CMD_MLD_CONFIG_STR
	"MLD configuration\n")
{
	int rv = IPC_OK;
	ipv6_mld_msg_s msg;
	mld_mvlan_conf_s *mld_mvlan_conf;
	unsigned int msg_len = sizeof(ipv6_mld_msg_s);
	unsigned short vlan_id;
	bool ctrl_flag;
	
	
	if(CONFIG_BTV_NODE == vty->node)// show global control status
	{
		memset(&msg, 0x00, sizeof(ipv6_mld_msg_s));	
		
		rv = bsp_mld_global_ctrl_get(&msg);
		if(IPC_OK != rv){
			vty_out(vty, "	Error: MLD status get fails.%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		ctrl_flag = msg.global_ctrl;
		vty_out (vty, "  MLD status: %s %s", (ENABLE == ctrl_flag)?"Enable":"Disable", VTY_NEWLINE);
	}	
	else if(VLAN_MLD_MCAST_NODE == vty->node)//show multicast vlan configuration
	{	
		vlan_id = vty->env.mcast_vlan_id;

		memset(&msg, 0x00, msg_len);
		msg.mvlan_id = vlan_id;
		
		rv = bsp_mld_multicast_vlan_config_get(&msg);		
		
		if(IPC_OK != rv){
			if(MLD_ERR_MCVLAN_CONF_NOT_EXIST == rv)
				vty_out(vty, "	Error: MLD multicast vlan configuration is not exists!%s", VTY_NEWLINE);
			else 
				vty_out(vty, "	Error: Show MLD multicast vlan configuration fail!%s", VTY_NEWLINE);
				
			return CMD_SUCCESS;
		}
		
		mld_mvlan_conf = (mld_mvlan_conf_s*)msg.msg_data;

		vty_out (vty, "%-12s%d %s", "  Vlan: ", mld_mvlan_conf->vlan, VTY_NEWLINE);
		
		
		vty_out (vty, "%-12s", "  Mode: ");
		switch(mld_mvlan_conf->mode)
		{
			case MLD_MODE_PROXY:
				vty_out (vty, "Proxy %s", VTY_NEWLINE);
			break;
			case MLD_MODE_SNOOPING:
				vty_out (vty, "Snooping %s", VTY_NEWLINE);
			break;
			case MLD_MODE_DISABLE:
				vty_out (vty, "Disable %s", VTY_NEWLINE);
				return CMD_SUCCESS;// if disable, don't show other configurations
			break;	
			default:
				vty_out (vty, "Unknown %s", VTY_NEWLINE);
			break;
		}

	
		vty_out (vty, "%-12s", "  Version: ");
		if(MLD_VERSION_V1 == mld_mvlan_conf->version)
			vty_out (vty, "MLD V1 %s", VTY_NEWLINE); 
		else if(MLD_VERSION_V2 == mld_mvlan_conf->version)
			vty_out (vty, "MLD V2 %s", VTY_NEWLINE); 

		/*show proxy configuration*/
		if(MLD_MODE_PROXY == mld_mvlan_conf->mode)
		{
			vty_out (vty, "--------------------------------------------%s", VTY_NEWLINE); 
			vty_out (vty, "  Proxy Configuration: %s", VTY_NEWLINE);
			/*add more*/
			char addr[INET6_ADDRSTRLEN];
			inet_ntop(AF_INET6, &mld_mvlan_conf->proxy.host_ip, addr, sizeof(addr));			
			vty_out (vty, "%s", "  Host IP: ");			
			vty_out (vty, "%s\r\n", addr);

			unsigned char *mac = mld_mvlan_conf->proxy.mac;
			vty_out (vty, "%s", "  MAC: ");			
			vty_out (vty, "%02x:%02x:%02x:%02x:%02x:%02x\r\n", 
						mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);			

			vty_out (vty, "%s", "  Query Interval: ");			
			vty_out (vty, "%d\r\n", mld_mvlan_conf->proxy.query_interval);

			vty_out (vty, "%s", "  Query Response Interval: ");			
			vty_out (vty, "%d\r\n", mld_mvlan_conf->proxy.query_rsp_interval);

			vty_out (vty, "%s", "  Robustness Variable: ");			
			vty_out (vty, "%d\r\n", mld_mvlan_conf->proxy.robustness);			
		}

		//**show port configuration**//
		vty_out (vty, "--------------------------------------------%s", VTY_NEWLINE); 
		vty_out (vty, "  Allowed Port %s", VTY_NEWLINE);
		vty_out (vty, "--------------------------------------------%s", VTY_NEWLINE); 				
		unsigned int port_flag = mld_mvlan_conf->port_flag;
		if(0 != port_flag)
		{
			int port_num;
			vty_out (vty, "%-12s", "  PON: ");
			for(port_num = 0; port_num < MLD_PON_MAX; port_num++){
				if( (port_flag>>port_num) & 0x01 ){
					vty_out(vty, "PON%d ",port_num + 1);
				}
			}
			vty_out (vty, "%s", VTY_NEWLINE); 
			vty_out (vty, "%-12s", "  GE: ");
			for(port_num = MLD_PON_MAX; port_num < MLD_GE_LOGIC_MAX; port_num++){
				if( (port_flag>>port_num) & 0x01 ){
					vty_out(vty, " GE%d ",port_num - MLD_PON_MAX + 1);
				}
			}
			vty_out (vty, "%s", VTY_NEWLINE); 
			vty_out (vty, "%-12s", "  XGE: ");
			for(port_num = MLD_GE_LOGIC_MAX; port_num < MLD_XGE_LOGIC_MAX; port_num++){
				if( (port_flag>>port_num) & 0x01 ){
					vty_out(vty, "XGE%d ",port_num - MLD_GE_LOGIC_MAX + 1);
				}
			}			

		}
	}

	return CMD_SUCCESS;
}


#define MUTICAST_VLAN_ADD //JUST FOR VIEW

DEFUN (mld_multicast_add_vlan,
    mld_multicast_vlan_add_cmd,
    "mld multicast-vlan "CMD_MLD_MVLAN_ID,
    CMD_MLD_CONFIG_STR
    CMD_MCAST_VLAN_INF
    CMD_MLD_MVLAN_ID_STR)
{
    int rv = 0;
    vlan_t vlan_id = 0;
	ipv6_mld_msg_s msg;

    vlan_id = atoi(argv[0]);

	memset(&msg, 0x00, sizeof(ipv6_mld_msg_s));	
	msg.mvlan_id = vlan_id;
	
    rv = bsp_mld_multicast_vlan_config_add(&msg);
	
    if(IPC_OK != rv){
        vty_out(vty, "  Error: Configure MLD Multi-Vlan failed[%d].%s", rv, VTY_NEWLINE);
    }
    
    vty->node = VLAN_MLD_MCAST_NODE;
    vty->env.mcast_vlan_id = vlan_id;
    
    return CMD_SUCCESS;
}

#define MLD_MVLAN_MODE_SET

DEFUN(mld_mvlan_mode_set,
	mld_mvlan_mode_set_cmd,
	"mld mode (snooping | proxy | disable)",
	CMD_MLD_CONFIG_STR
	"MLD mode\n"
	"MLD snooping\n"
	"MLD proxy\n"
	"MLD disable\n")
{	
	int rv = IPC_OK;
	mld_mvlan_conf_s mld_mvlan_conf;
	ipv6_mld_msg_s msg;
	MLD_MODE_TYPE mode;
	unsigned short vlan_id;
	
	vlan_id = vty->env.mcast_vlan_id;

	memset(&msg, 0x00, sizeof(ipv6_mld_msg_s));
	memset(&mld_mvlan_conf, 0x00, sizeof(mld_mvlan_conf_s));	
	

	if(0==strcmp(argv[0], "snooping"))
	{
		mode = MLD_MODE_SNOOPING;
	}
	else if(0==strcmp(argv[0], "proxy"))
	{
		mode = MLD_MODE_PROXY;
	}
	else if(0==strcmp(argv[0], "disable"))
	{
		mode = MLD_MODE_DISABLE;
	}
	else
	{
		vty_out(vty, "	Error: Unknow mode.%s",  VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	mld_mvlan_conf.vlan = vlan_id;
	mld_mvlan_conf.mode = mode;
	
	memcpy(msg.msg_data, (char *)&mld_mvlan_conf, sizeof(mld_mvlan_conf_s));
    msg.action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG;
    msg.sub_action = CMD_IPV6_MLD_MULTICAST_VLAN_MOD_SET;
    
	rv = bsp_mld_multicast_vlan_config_set(&msg);

	if(IPC_OK != rv){
		if(MLD_ERR_MCVLAN_CONF_NOT_EXIST == rv)
			vty_out(vty, "	Error: MLD multicast vlan configuration is not exists!%s", VTY_NEWLINE);
		else 
			vty_out(vty, "	Error: Set MLD mode fail!%s", VTY_NEWLINE);
			
		return CMD_SUCCESS;
	}


	return CMD_SUCCESS;
}

#define MLD_MVLAN_VERSION_SET

DEFUN(mld_mvlan_version_set,
	mld_mvlan_version_set_cmd,
	"mld version (v1 | v2)",
	CMD_MLD_CONFIG_STR
	"MLD version\n"
	"MLD V1\n"
	"MLD V2\n")
{
	int rv = IPC_OK;
	mld_mvlan_conf_s mld_mvlan_conf;
	ipv6_mld_msg_s msg;
	MLD_VERSION version;
	unsigned short vlan_id;
	
	vlan_id = vty->env.mcast_vlan_id;

	memset(&msg, 0x00, sizeof(ipv6_mld_msg_s));
	memset(&mld_mvlan_conf, 0x00, sizeof(mld_mvlan_conf_s));	
	

	if(0==strcmp(argv[0], "v1"))
	{
		version = MLD_VERSION_V1;
	}
	else if(0==strcmp(argv[0], "v2"))
	{
		version = MLD_VERSION_V2;
	}
	else
	{
		vty_out(vty, "	Error: Unknow version.%s",  VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	mld_mvlan_conf.vlan = vlan_id;
	mld_mvlan_conf.version = version;
	
	memcpy(msg.msg_data, (char *)&mld_mvlan_conf, sizeof(mld_mvlan_conf_s));
    msg.action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG;
    msg.sub_action = CMD_IPV6_MLD_MULTICAST_VLAN_VERSION_SET;
	
	rv = bsp_mld_multicast_vlan_config_set(&msg);
	
	if(IPC_OK != rv){
		if(MLD_ERR_MCVLAN_CONF_NOT_EXIST == rv)
			vty_out(vty, "	Error: MLD multicast vlan configuration is not exists!%s", VTY_NEWLINE);
		else 
			vty_out(vty, "	Error: Set MLD mode fail!%s", VTY_NEWLINE);
			
		return CMD_SUCCESS;
	}
	
	return CMD_SUCCESS;
}


#define MVLAN_PORT_CONFIGURATION

DEFUN(mld_mvlan_port_add,
	mld_mvlan_port_add_cmd,
	"mld port (ge | pon | xge) WORD",
	CMD_MLD_CONFIG_STR
	"Set mld port\n"
	"GE port\n"
	"PON port\n"
	"XGE port\n"
	"Interface number,[x/y] x slot, y port pon:<1-16> ge:<1-4> xge:<1-2>\n")
{
	int rv = IPC_OK;
	ipv6_mld_msg_s msg;
	unsigned int msg_len=sizeof(ipv6_mld_msg_s);
	mld_mvlan_conf_s mld_mvlan_conf;
	unsigned int   vlan_id = 0,index = 0;
	unsigned int initPort, port;	
	char port_str[2][56] = {0};
	char *p_port[2];
	p_port[0] = port_str[0];
	p_port[1] = port_str[1];

	rv = ts_parse_index_two((unsigned char *)argv[1],  p_port);
	if( rv != 0 ) {
		vty_out(vty, "	Error: Input port error!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	initPort = atoi(p_port[1]);

	//port: pon ~  ge ~ xge 
	if(0 == strcmp(argv[0], "pon") || 0 == strcmp(argv[0], "PON"))
	{
		if((initPort > MLD_PON_MAX)||(initPort < MLD_PON_MIN)){
			vty_out(vty,"  Error: PON port error!%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		port = initPort - 1;
	}
	else if(0 == strcmp(argv[0], "ge") || 0 == strcmp(argv[0], "GE"))
	{
		if((initPort > MLD_GE_PORT_MAX)||(initPort < MLD_GE_PORT_MIN)){
			vty_out(vty,"  Error: GE port error!%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		port = initPort - 1 + MLD_PON_MAX; 	
	}
	else
	{
		if((initPort > MLD_XGE_PORT_MAX)||(initPort < MLD_XGE_PORT_MIN)){
			vty_out(vty,"  Error: XGE port error!%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		port = initPort - 1 + MLD_PON_MAX+ MLD_GE_PORT_MAX;
	}

	vlan_id = vty->env.mcast_vlan_id;
	memset(&msg, 0x00, msg_len);
	memset(&mld_mvlan_conf, 0x00, sizeof(mld_mvlan_conf_s));

	mld_mvlan_conf.vlan = vlan_id;
	mld_mvlan_conf.port_flag = 0x01<<port;
	
	MLD_DEBUG("initPort = %d, port = %d, port_flag = %1x",initPort,port,mld_mvlan_conf.port_flag);

	memcpy(msg.msg_data, &mld_mvlan_conf, sizeof(mld_mvlan_conf_s));
    msg.action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG;
    msg.sub_action = CMD_IPV6_MLD_MULTICAST_VLAN_PORT_ADD;	

	rv = bsp_mld_multicast_vlan_config_set(&msg);
	
	if(IPC_OK != rv){
		if(MLD_ERR_MCVLAN_CONF_NOT_EXIST == rv)
			vty_out(vty, "	Error: MLD multicast vlan configuration is not exists!%s", VTY_NEWLINE);
		else 
			vty_out(vty, "	Error: MLD port configuration fail.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}	
	
	return CMD_SUCCESS;
}

DEFUN(no_mld_mvlan_port,
	no_mld_mvlan_port_cmd,
	"no mld port (ge | pon | xge) WORD",
	NO_STR
	CMD_MLD_CONFIG_STR
	"Set mld port\n"
	"GE port\n"
	"PON port\n"
	"XGE port\n"
	"Interface number,[x/y] x slot, y port pon:<1-16> ge:<1-4> xge:<1-2>\n")
{
	int rv = IPC_OK;
	ipv6_mld_msg_s msg;
	unsigned int msg_len=sizeof(ipv6_mld_msg_s);
	mld_mvlan_conf_s mld_mvlan_conf;
	unsigned int   vlan_id = 0,index = 0;
	unsigned int initPort, port;	
	char port_str[2][56] = {0};
	char *p_port[2];
	p_port[0] = port_str[0];
	p_port[1] = port_str[1];


	rv = ts_parse_index_two((unsigned char *)argv[1],  p_port);
	if( rv != 0 ) {
		vty_out(vty, "	Error: Input port error!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	initPort = atoi(p_port[1]);

	//port: pon ~  ge ~ xge 
	if(0 == strcmp(argv[0], "pon") || 0 == strcmp(argv[0], "PON"))
	{
		if((initPort > MLD_PON_MAX)||(initPort < MLD_PON_MIN)){
			vty_out(vty,"  Error: PON port error!%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		port = initPort - 1;
	}
	else if(0 == strcmp(argv[0], "ge") || 0 == strcmp(argv[0], "GE"))
	{
		if((initPort > MLD_GE_PORT_MAX)||(initPort < MLD_GE_PORT_MIN)){
			vty_out(vty,"  Error: GE port error!%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		port = initPort - 1 + MLD_PON_MAX; 	
	}
	else
	{
		if((initPort > MLD_XGE_PORT_MAX)||(initPort < MLD_XGE_PORT_MIN)){
			vty_out(vty,"  Error: XGE port error!%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		port = initPort - 1 + MLD_PON_MAX+ MLD_GE_PORT_MAX;
	}

	vlan_id = vty->env.mcast_vlan_id;
	memset(&msg, 0x00, msg_len);
	memset(&mld_mvlan_conf, 0x00, sizeof(mld_mvlan_conf_s));

	mld_mvlan_conf.vlan = vlan_id;
	mld_mvlan_conf.port_flag = 0x01<<port;
	
	MLD_DEBUG("initPort = %d, port = %d, port_flag = %1x",initPort,port,mld_mvlan_conf.port_flag);

	memcpy(msg.msg_data, &mld_mvlan_conf, sizeof(mld_mvlan_conf_s));
    msg.action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG;
    msg.sub_action = CMD_IPV6_MLD_MULTICAST_VLAN_PORT_DEL;	

	rv = bsp_mld_multicast_vlan_config_set(&msg);
	
	if(IPC_OK != rv){
		if(MLD_ERR_MCVLAN_CONF_NOT_EXIST == rv)
			vty_out(vty, "  Error: MLD multicast vlan configuration is not exists!%s", VTY_NEWLINE);
		else if(MLD_ERR_MCVLAN_PORT_NOT_ADDED == rv)
			vty_out(vty, "  Error: This port was not configured before, can't be deleted!%s", VTY_NEWLINE);			
		else 
			vty_out(vty, "  Error: MLD port configuration fail.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}	
	
	return CMD_SUCCESS;

}


#define MLD_CHANNEL_ADD

DEFUN(mld_channel_add,
    mld_channel_add_cmd,
    "mld channel "CMD_MLD_CHANEL_ID" group X:X::X:X to X:X::X:X name WORD",
    CMD_MLD_CONFIG_STR
    CMD_MULTICAST_CHANNEL_PROMPT
    "Channel Id\n"
    CMD_MULTICAST_GROUP_PROMPT
    CMD_MULTICAST_GROUP_START_IP_PROMPT
    CMD_TO_PROMPT
    CMD_MULTICAST_GROUP_END_IP_PROMPT
    CMD_MULTICAST_CHANNEL_NAME_PROMPT
    CMD_MULTICAST_CHANNEL_NAME_PROMPT)
{
    int rv = IPC_OK;

    unsigned int   vlan_id = 0, index=0;
    unsigned int   channel_id = 0;
	struct in6_addr start_ip,end_ip;
    mld_channel_conf_s channel_info;
    ipv6_mld_msg_s msg;        
    
    //check if mvlan is configured
    memset(&msg, 0x00, sizeof(ipv6_mld_msg_s));
    memset(&channel_info, 0x00, sizeof(mld_channel_conf_s));

    
    vlan_id = vty->env.mcast_vlan_id;
    channel_info.vlan = vlan_id;
    
    PARSE_ULONG_COMMAND_PARAMETER(argv[0], &channel_id, channel_id);

	if(1 != inet_pton(AF_INET6,argv[1],&start_ip))//1:successfully
	{
		vty_out(vty, "	Error: The start IP is invalid.%s", VTY_NEWLINE);
		return CMD_SUCCESS;		
	}
	
	if(1 != inet_pton(AF_INET6,argv[2],&end_ip))//1:successfully
	{
		vty_out(vty, "	Error: The end IP is invalid.%s", VTY_NEWLINE);
		return CMD_SUCCESS;		
	}

	if (!IN6_IS_ADDR_MULTICAST(&start_ip)) {
		 vty_out(vty, "The start IP is not multicast address!\n"); 
		return CMD_SUCCESS;
	}

	if (!IN6_IS_ADDR_MULTICAST(&end_ip)) {
		 vty_out(vty, "The end IP is not multicast address!\n"); 
		return CMD_SUCCESS;
	}	
	
	if(!IN6_ADDR_LARGER_OR_EQUAL(&end_ip, &start_ip))
	{
		  vty_out(vty, "  Error: The start IP address should be equal or less than the end IP address.%s", VTY_NEWLINE);
		  
		  return CMD_SUCCESS;
	}

    if(strlen(argv[3]) > MAX_CHANNEL_NAME_LEN-1){
        vty_out(vty, "  Error: Length of name is too long and should be less than %d.%s", MAX_CHANNEL_NAME_LEN,VTY_NEWLINE);
        
        return CMD_SUCCESS;
    }

    //set channel global    
    channel_info.vlan = vlan_id;
    channel_info.channel_id = channel_id;
	memcpy(&channel_info.start_ip, &start_ip, sizeof(struct in6_addr));  
	memcpy(&channel_info.end_ip, &end_ip, sizeof(struct in6_addr));	
    strncpy(channel_info.name, argv[3], strlen(argv[3]));
          
    memcpy((void *)msg.msg_data, (void *)&channel_info, sizeof(mld_channel_conf_s));
    
    rv = bsp_mld_channel_config_set(&msg);
    if(IPC_OK != rv)
    {
    	switch(rv)
    	{
    		case MLD_ERR_MCVLAN_CONF_NOT_EXIST:
	    		vty_out(vty, "  Error: Please configure multicast vlan first!%s", VTY_NEWLINE); 
    		break;
    		case MLD_ERR_CHANNEL_NAME_EXIST:
	    		vty_out(vty, "  Error: The channel name has already been used!%s", VTY_NEWLINE); 
    		break;
    		case MLD_ERR_CHANNEL_ID_EXIST:
	    		vty_out(vty, "  Error: The channel ID has already been used!%s", VTY_NEWLINE);
    		break;
    		case MLD_ERR_CHANNEL_IP_EXIST:
	    		vty_out(vty, "  Error: The channel IP has already been used!%s", VTY_NEWLINE);
    		break;    		
    		default:
				vty_out(vty, "	Error: MLD channel configuration fail.%s", VTY_NEWLINE);     		
    		break;
    	}
    }

    return CMD_SUCCESS;
}

#define NO_MLD_CHANNEL_BY_CHANNEL_ID

DEFUN(no_mld_channel_by_channel_id,
    no_mld_channel_by_channel_id_cmd,
    "no mld channel id "CMD_MLD_CHANEL_ID,
    NO_STR
    CMD_MLD_CONFIG_STR
    "mld channel\n"
    "Channel Id\n")
{   
    int rv = IPC_OK;
    mld_channel_conf_s channel_info;
    ipv6_mld_msg_s msg;   
    unsigned int   vlan_id = 0, channel_id = 0;     
    
    memset(&msg, 0x00, sizeof(ipv6_mld_msg_s));
    memset(&channel_info, 0x00, sizeof(mld_channel_conf_s));

    PARSE_ULONG_COMMAND_PARAMETER(argv[0], &channel_id, channel_id)
	vlan_id = vty->env.mcast_vlan_id;    

	channel_info.channel_id = channel_id;
	channel_info.vlan = vlan_id;

	memcpy(msg.msg_data, &channel_info, sizeof(mld_channel_conf_s));
    
    rv = bsp_mld_channel_config_del_by_channel_id(&msg);
    if(IPC_OK != rv)
    {
    	switch(rv)
    	{
    		case MLD_ERR_MCVLAN_CONF_NOT_EXIST:
	    		vty_out(vty, "  Error: Please configure Multicast Vlan first!%s", VTY_NEWLINE); 
    		break;    	
    		case MLD_ERR_CHANNEL_NOT_EXIST:
	    		vty_out(vty, "  Error: The channel is not exist!%s", VTY_NEWLINE); 
    		break;
    		case MLD_ERR_CHANNEL_MVLAN_MISMATCH:
	    		vty_out(vty, "  Error: The channel id is not under vlan id!%s", VTY_NEWLINE); 
    		break;
    		default:
				vty_out(vty, "	Error: MLD Channel delete fail.%s", VTY_NEWLINE);     		
    		break;
    	}
    }
    
    return CMD_SUCCESS;
}



#define NO_MLD_CHANNEL_BY_NAME

DEFUN(no_mld_channel_by_name,
    no_mld_channel_by_name_cmd,
    "no mld channel name NAME",
    NO_STR
    CMD_MLD_CONFIG_STR
    "mld channel\n"
    CMD_MULTICAST_CHANNEL_NAME_PROMPT
    CMD_MULTICAST_CHANNEL_NAME_PROMPT)
{  
    int rv = IPC_OK;
    mld_channel_conf_s channel_info;
    ipv6_mld_msg_s msg;   
    unsigned int   vlan_id = 0, channel_id = 0;     
    
    memset(&msg, 0x00, sizeof(ipv6_mld_msg_s));
    memset(&channel_info, 0x00, sizeof(mld_channel_conf_s));

	vlan_id = vty->env.mcast_vlan_id;    

	strncpy(channel_info.name,argv[0],strlen(argv[0]) );
	channel_info.vlan = vlan_id;

	memcpy(msg.msg_data, &channel_info, sizeof(mld_channel_conf_s));
    
    rv = bsp_mld_channel_config_del_by_name(&msg);
    if(IPC_OK != rv)
    {
    	switch(rv)
    	{
    		case MLD_ERR_MCVLAN_CONF_NOT_EXIST:
	    		vty_out(vty, "  Error: Please configure Multicast Vlan first!%s", VTY_NEWLINE); 
    		break;    	
    		case MLD_ERR_CHANNEL_NOT_EXIST:
	    		vty_out(vty, "  Error: The channel is not exist!%s", VTY_NEWLINE); 
    		break;
    		case MLD_ERR_CHANNEL_MVLAN_MISMATCH:
	    		vty_out(vty, "  Error: The channel id is not under vlan id!%s", VTY_NEWLINE); 
    		break;
    		default:
				vty_out(vty, "	Error: MLD Channel delete fail.%s", VTY_NEWLINE);     		
    		break;
    	}

    }

    return CMD_SUCCESS;
}

    
#define NO_MLD_CHANNEL_BY_MCVLAN
    
DEFUN(no_mld_channel_by_mcvlan,
    no_mld_channel_by_mcvlan_cmd,
    "no mld channel all",
    NO_STR
    CMD_MLD_CONFIG_STR
    "mld group address\n"
    "All channel Id under this multicast-vlan\n")
{   
    int rv = IPC_OK;
    mld_channel_conf_s channel_info;
    ipv6_mld_msg_s msg;   
    unsigned int   vlan_id = 0, channel_id = 0;     
    
    memset(&msg, 0x00, sizeof(ipv6_mld_msg_s));
    memset(&channel_info, 0x00, sizeof(mld_channel_conf_s));

	vlan_id = vty->env.mcast_vlan_id; 
	
	channel_info.vlan = vlan_id;

	memcpy(msg.msg_data, &channel_info, sizeof(mld_channel_conf_s));
    
    rv = bsp_mld_channel_config_del_by_mcvlan(&msg);
    if(IPC_OK != rv)
    {
    	switch(rv)
    	{
    		case MLD_ERR_MCVLAN_CONF_NOT_EXIST:
	    		vty_out(vty, "  Error: Please configure Multicast Vlan first!%s", VTY_NEWLINE); 
    		break;    	
    		case MLD_ERR_CHANNEL_NOT_EXIST:
	    		vty_out(vty, "  Error: The channel is not exist!%s", VTY_NEWLINE); 
    		break;
    		case MLD_ERR_CHANNEL_MVLAN_MISMATCH:
	    		vty_out(vty, "  Error: The channel id is not under vlan id!%s", VTY_NEWLINE); 
    		break;
    		default:
				vty_out(vty, "	Error: MLD Channel delete fail.%s", VTY_NEWLINE);     		
    		break;
    	}

    }

    return CMD_SUCCESS;
}


#define NO_MLD_CHANNEL_ALL
  
DEFUN(no_mld_channel_all,
    no_mld_channel_all_cmd,
    "no mld channel all",
    NO_STR
    CMD_MLD_CONFIG_STR
    "mld group address\n"
    "All channel Id\n")
{   
    int rv = IPC_OK;
    ipv6_mld_msg_s msg;  
    
    memset(&msg, 0x00, sizeof(ipv6_mld_msg_s));
    
    rv = bsp_mld_channel_config_del_all(&msg);
    if(IPC_OK != rv)
    {
    	switch(rv)
    	{
    		case MLD_ERR_MCVLAN_CONF_NOT_EXIST:
	    		vty_out(vty, "  Error: Please configure Multicast Vlan first!%s", VTY_NEWLINE); 
    		break;    	
    		case MLD_ERR_CHANNEL_NOT_EXIST:
	    		vty_out(vty, "  Error: The channel is not exist!%s", VTY_NEWLINE); 
    		break;
    		case MLD_ERR_CHANNEL_MVLAN_MISMATCH:
	    		vty_out(vty, "  Error: The channel id is not under vlan id!%s", VTY_NEWLINE); 
    		break;
    		default:
				vty_out(vty, "	Error: MLD Channel delete fail.%s", VTY_NEWLINE);     		
    		break;
    	}
    }

    return CMD_SUCCESS;
}

#define SHOW_MLD_CHANNEL_CONFIG
	
DEFUN(show_mld_channel,
	show_mld_channel_cmd,
	"show mld channel",
	SHOW_STR
	CMD_MLD_CONFIG_STR
	"MLD channel\n")
{
	int rv = IPC_OK;
	ipv6_mld_msg_s msg;
	unsigned int msg_len=sizeof(ipv6_mld_msg_s);
	unsigned short i, vlan_id, j;
	unsigned char vlan_string[5]= {0};
	unsigned char channel_id_string[5]={0};
	unsigned char start_ip_string[INET6_ADDRSTRLEN]={0};
	unsigned char end_ip_string[INET6_ADDRSTRLEN]={0};
	int shmid;
	void *shm = NULL;
	unsigned int count = 0;
	mld_channel_conf_s *channel_info = NULL;
//	char chanel_id[MAX_IGMP_GROUPADDR] = {0};
	
	vty_out (vty, "  %-5s %-32s %-5s %-46s %-46s %s"
		, "ID"
		, "Channel Name"
		, "Vlan"		
		, "Start IP"
		, "End IP"
		, VTY_NEWLINE);
	vty_out (vty, "  ---------------------------------------------------------------------------------------------------------------------------------%s"
		, VTY_NEWLINE);

	
	memset(&msg, 0x00, msg_len);
	
	//*get channel count*//
	if(VLAN_MLD_MCAST_NODE == vty->node){
		vlan_id = vty->env.mcast_vlan_id;
		msg.mvlan_id = vlan_id; //get count by vlan
	}else{
		msg.mvlan_id = 0; // get count all
	}
				 
	rv = bsp_mld_channel_config_count_get(&msg);
	if(IPC_OK != rv){
		vty_out (vty, "get channel count fail\r\n%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	memcpy(&count,msg.msg_data,sizeof(count));
	if(count<=0){		
		return CMD_SUCCESS;
	}
	//vty_out (vty, "count = %d\r\n%s", count, VTY_NEWLINE);

	//*begin to get channel conf*//	
	shmid = shmget((key_t)KEY_MLD_CHANNEL_CONFIG_GET, sizeof(mld_channel_conf_s)*count , IPC_CREAT|0666);
	if (shmid == -1){    
		vty_out(vty, "	Error: Shmget fail! errno = %d %s %s",errno, strerror(errno),VTY_NEWLINE);
		
		return CMD_SUCCESS;
	}	
  
	shm = shmat(shmid, NULL, 0);
	if (shm == -1){
		vty_out(vty, "	Error: Shmat fail!%s",VTY_NEWLINE);
		goto SHM_REMOVE;
	}		
	
	rv = bsp_mld_channel_config_get(&msg);
	if(IPC_OK != rv){
		vty_out(vty, "	Error: get channel configure error %s",VTY_NEWLINE);
		goto SHM_REMOVE;
	}
	
	channel_info = (mld_channel_conf_s*)shm;		
	for(i=0; i<count; i++)
	{
		vty_out (vty, "  %-5d %-32s %-5d %-46s %-46s %s"
			, channel_info->channel_id
			, channel_info->name
			, channel_info->vlan			
			, inet_ntop(AF_INET6,&channel_info->start_ip, start_ip_string, INET6_ADDRSTRLEN)
			, inet_ntop(AF_INET6,&channel_info->end_ip, end_ip_string, INET6_ADDRSTRLEN)
			, VTY_NEWLINE);
			
		channel_info++;
	}

SHM_DATACH:    
	if (shmdt((void *)shm) == -1){
		//vty_out(vty, "  Error: Shmdt fail!%s",VTY_NEWLINE);
		print_debug("  Error: Shmdt fail!");
	}

SHM_REMOVE:    
	if (shmctl(shmid, IPC_RMID, 0) == -1){
		//vty_out(vty, "  Error: Shmctl(IPC_RMID) fail!%s",VTY_NEWLINE);
		print_debug("  Error: Shmctl(IPC_RMID) fail!");
	}


	return CMD_SUCCESS;
}


	
DEFUN(mld_proxy_host_ip_configure,
	mld_proxy_host_ip_configure_cmd,
	"mld proxy host-ip X:X::X:X",
	CMD_MLD_CONFIG_STR
	"MLD proxy\n"
	"MLD proxy host IP\n"
	"MLD proxy host IP address\n")
{
	int rv = IPC_OK;
	mld_mvlan_conf_s mld_mvlan_conf;
	ipv6_mld_msg_s msg;
	MLD_VERSION version;
	unsigned short vlan_id;
	struct in6_addr host_ip;
	
	vlan_id = vty->env.mcast_vlan_id;

	memset(&msg, 0x00, sizeof(ipv6_mld_msg_s));
	memset(&mld_mvlan_conf, 0x00, sizeof(mld_mvlan_conf_s));	

	if(1 != inet_pton(AF_INET6,argv[0],&host_ip))//1:successfully
	{
		vty_out(vty, "	Error: The host IP is invalid.%s", VTY_NEWLINE);
		return CMD_SUCCESS;		
	}

	if(!IN6_IS_ADDR_LINKLOCAL(&host_ip))
	{
		vty_out(vty, "	Error: The Host IP is NOT LinkLocal Address.%s", VTY_NEWLINE);
	}

	mld_mvlan_conf.vlan = vlan_id;
	memcpy(&mld_mvlan_conf.proxy.host_ip, &host_ip, sizeof(struct in6_addr));
	
	memcpy(msg.msg_data, (char *)&mld_mvlan_conf, sizeof(mld_mvlan_conf_s));
    msg.action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG;
    msg.sub_action = CMD_IPV6_MLD_MULTICAST_VLAN_PROXY_HOST_IP_SET;

	rv = bsp_mld_multicast_vlan_config_set(&msg);

	if(IPC_OK != rv){
		if(MLD_ERR_MCVLAN_CONF_NOT_EXIST == rv)
			vty_out(vty, "	Error: MLD multicast vlan configuration is not exists!%s", VTY_NEWLINE);
		else 
			vty_out(vty, "	Error: Set MLD mode fail!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}	
	
	return CMD_SUCCESS;
}

#if 0

DEFUN(mld_proxy_router_ip_configure,
	mld_proxy_router_ip_configure_cmd,
	"mld proxy router-ip X:X::X:X",
	CMD_MLD_CONFIG_STR
	"MLD proxy\n"
	"MLD proxy router IP\n"
	"MLD proxy host IP address\n")
{
	int rv = IPC_OK;
//	igmp_mld_msg msg;
//	unsigned int msg_len=sizeof(igmp_mld_msg);
//	unsigned int   vlan_id = 0;  
//
//	vlan_id = vty->env.mcast_vlan_id;
//	
//	memset(&msg, 0x00, msg_len);
//	msg.mvlan_id = vlan_id;
//
//	sprintf(msg.msg_data, "%s,", argv[0]);
//
//	rv = bsp_igmp_mld_mvlan_set_router_host_ip(&msg);
//	if(IPC_OK != rv){
//		if(IGMP_MVLAN_INEXIST == rv)
//			vty_out(vty, "	Error: IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
//		else 
//			vty_out(vty, "	Error: Setting IGMP router IP address fails.%s", VTY_NEWLINE);
//		return CMD_SUCCESS;
//	}
	
	return CMD_SUCCESS;

}

#endif

DEFUN(mld_proxy_mac_configure,
	mld_proxy_mac_configure_cmd,
	"mld proxy mac MAC_ADDRESS",
	CMD_MLD_CONFIG_STR
	"MLD proxy\n"
	"MAC address \n"
	"MAC address (xx:xx:xx:xx:xx:xx)\n")
{
	int rv = IPC_OK;
	mld_mvlan_conf_s mld_mvlan_conf;
	ipv6_mld_msg_s msg;
	unsigned short vlan_id;
	unsigned char mac[BYTES_IN_MAC_ADDRESS] = {0x00};	
	
	vlan_id = vty->env.mcast_vlan_id;

	memset(&msg, 0x00, sizeof(ipv6_mld_msg_s));
	memset(&mld_mvlan_conf, 0x00, sizeof(mld_mvlan_conf_s));	

	mld_mvlan_conf.vlan = vlan_id;


	if((BYTES_IN_MAC_ADDRESS*2+5)!= strlen(argv[0]))
	{
		  vty_out(vty, "  Error: MAC address length error. %s", VTY_NEWLINE);
		  return CMD_SUCCESS;
	}
	
	rv = ts_Mac_Str2HexArray(argv[0],mac);
	if(FALSE == rv){
		vty_out(vty, "	Error: MAC address have illegal character(should be 0-9,a-f,A-F,:)!%s", VTY_NEWLINE); 
		return CMD_SUCCESS;
	}

	memcpy(msg.msg_data, mac, sizeof(mac));	
	
    msg.action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG;
    msg.sub_action = CMD_IPV6_MLD_MULTICAST_VLAN_PROXY_MAC_SET;

	rv = bsp_mld_multicast_vlan_config_set(&msg);

	if(IPC_OK != rv){
//		if(MLD_ERR_MCVLAN_CONF_NOT_EXIST == rv)
//			vty_out(vty, "	Error: MLD multicast vlan configuration is not exists!%s", VTY_NEWLINE);
//		else 
//			vty_out(vty, "	Error: Set MLD mode fail!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}	
	
	return CMD_SUCCESS;
	
}

DEFUN(mld_proxy_query_interval_configure,
	mld_proxy_query_interval_configure_cmd,
	"mld proxy query_interval " "<1-65535>",
	CMD_MLD_CONFIG_STR
	"MLD proxy\n"
	"MLD proxy query\n"
	"MLD proxy query interval\n"
	"MLD proxy query interval value(seconds)\n")
{

	int rv = IPC_OK;
	mld_mvlan_conf_s mld_mvlan_conf;
	ipv6_mld_msg_s msg;
	MLD_MODE_TYPE mode;
	unsigned short vlan_id;
	
	vlan_id = vty->env.mcast_vlan_id;

	memset(&msg, 0x00, sizeof(ipv6_mld_msg_s));
	memset(&mld_mvlan_conf, 0x00, sizeof(mld_mvlan_conf_s));	
	
	mld_mvlan_conf.vlan = vlan_id;
	mld_mvlan_conf.proxy.query_interval = atoi(argv[0]);
	
	memcpy(msg.msg_data, (char *)&mld_mvlan_conf, sizeof(mld_mvlan_conf_s));
    msg.action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG;
    msg.sub_action = CMD_IPV6_MLD_MULTICAST_VLAN_PROXY_QI_SET;
    
	rv = bsp_mld_multicast_vlan_config_set(&msg);

	if(IPC_OK != rv){
		if(MLD_ERR_MCVLAN_CONF_NOT_EXIST == rv)
			vty_out(vty, "	Error: MLD multicast vlan configuration is not exists!%s", VTY_NEWLINE);
		else if(MLD_ERR_MOD_NOT_PROXY == rv)
			vty_out(vty, "	Error: MLD multicast vlan mode is not proxy.%s", VTY_NEWLINE);
		else 
			vty_out(vty, "	Error: Set MLD mode fail!%s", VTY_NEWLINE);
			
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;

}

DEFUN(no_mld_proxy_query_interval_configure,
	no_mld_proxy_query_interval_configure_cmd,
	"no mld proxy query_interval",
	NO_STR
	CMD_MLD_CONFIG_STR
	"MLD proxy\n"
	"MLD proxy query interval\n")
{
	int rv = IPC_OK;
	mld_mvlan_conf_s mld_mvlan_conf;
	ipv6_mld_msg_s msg;
	MLD_MODE_TYPE mode;
	unsigned short vlan_id;
	
	vlan_id = vty->env.mcast_vlan_id;

	memset(&msg, 0x00, sizeof(ipv6_mld_msg_s));
	memset(&mld_mvlan_conf, 0x00, sizeof(mld_mvlan_conf_s));	
	
	mld_mvlan_conf.vlan = vlan_id;
	mld_mvlan_conf.proxy.query_interval = MLDProxy_DEF_QUERY_INTERVAL;
	
	memcpy(msg.msg_data, (char *)&mld_mvlan_conf, sizeof(mld_mvlan_conf_s));
    msg.action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG;
    msg.sub_action = CMD_IPV6_MLD_MULTICAST_VLAN_PROXY_QI_SET;
    
	rv = bsp_mld_multicast_vlan_config_set(&msg);

	if(IPC_OK != rv){
		if(MLD_ERR_MCVLAN_CONF_NOT_EXIST == rv)
			vty_out(vty, "	Error: MLD multicast vlan configuration is not exists!%s", VTY_NEWLINE);
		else if(MLD_ERR_MOD_NOT_PROXY == rv)
			vty_out(vty, "	Error: MLD multicast vlan mode is not proxy.%s", VTY_NEWLINE);
		else 
			vty_out(vty, "	Error: Set MLD mode fail!%s", VTY_NEWLINE);
			
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;

}

DEFUN(mld_proxy_query_response_interval_configure,
	mld_proxy_query_response_interval_configure_cmd,
	"mld proxy query_rsp_interval ""<1-25>",
	CMD_MLD_CONFIG_STR
	"MLD proxy\n"
	"MLD proxy query response interval\n"
	"MLD proxy query response interval value (Seconds)\n")
{
	int rv = IPC_OK;
	mld_mvlan_conf_s mld_mvlan_conf;
	ipv6_mld_msg_s msg;
	MLD_MODE_TYPE mode;
	unsigned short vlan_id;
	
	vlan_id = vty->env.mcast_vlan_id;

	memset(&msg, 0x00, sizeof(ipv6_mld_msg_s));
	memset(&mld_mvlan_conf, 0x00, sizeof(mld_mvlan_conf_s));	
	
	mld_mvlan_conf.vlan = vlan_id;
	mld_mvlan_conf.proxy.query_rsp_interval = atoi(argv[0]);
	
	memcpy(msg.msg_data, (char *)&mld_mvlan_conf, sizeof(mld_mvlan_conf_s));
    msg.action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG;
    msg.sub_action = CMD_IPV6_MLD_MULTICAST_VLAN_PROXY_QRI_SET;
    
	rv = bsp_mld_multicast_vlan_config_set(&msg);

	if(IPC_OK != rv){
		if(MLD_ERR_MCVLAN_CONF_NOT_EXIST == rv)
			vty_out(vty, "	Error: MLD multicast vlan configuration is not exists!%s", VTY_NEWLINE);
		else if(MLD_ERR_MOD_NOT_PROXY == rv)
			vty_out(vty, "	Error: MLD multicast vlan mode is not proxy.%s", VTY_NEWLINE);
		else 
			vty_out(vty, "	Error: Set MLD mode fail!%s", VTY_NEWLINE);
			
		return CMD_SUCCESS;
	}
	return CMD_SUCCESS;

}


DEFUN(no_mld_proxy_query_response_interval_configure,
	no_mld_proxy_query_response_interval_configure_cmd,
	"no mld proxy query_rsp_interval ",
	NO_STR
	CMD_MLD_CONFIG_STR
	"MLD proxy\n"
	"MLD proxy query response interval\n")
{
	int rv = IPC_OK;
	mld_mvlan_conf_s mld_mvlan_conf;
	ipv6_mld_msg_s msg;
	MLD_MODE_TYPE mode;
	unsigned short vlan_id;
	
	vlan_id = vty->env.mcast_vlan_id;

	memset(&msg, 0x00, sizeof(ipv6_mld_msg_s));
	memset(&mld_mvlan_conf, 0x00, sizeof(mld_mvlan_conf_s));	
	
	mld_mvlan_conf.vlan = vlan_id;
	mld_mvlan_conf.proxy.query_rsp_interval = MLDProxy_DEF_QUERY_RSP_INTERVAL;
	
	memcpy(msg.msg_data, (char *)&mld_mvlan_conf, sizeof(mld_mvlan_conf_s));
    msg.action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG;
    msg.sub_action = CMD_IPV6_MLD_MULTICAST_VLAN_PROXY_QRI_SET;
    
	rv = bsp_mld_multicast_vlan_config_set(&msg);

	if(IPC_OK != rv){
		if(MLD_ERR_MCVLAN_CONF_NOT_EXIST == rv)
			vty_out(vty, "	Error: MLD multicast vlan configuration is not exists!%s", VTY_NEWLINE);
		else if(MLD_ERR_MOD_NOT_PROXY == rv)
			vty_out(vty, "	Error: MLD multicast vlan mode is not proxy.%s", VTY_NEWLINE);
		else 
			vty_out(vty, "	Error: Set MLD mode fail!%s", VTY_NEWLINE);
			
		return CMD_SUCCESS;
	}
	return CMD_SUCCESS;

}

	
DEFUN(mld_proxy_robustness_configure,
	mld_proxy_robustness_configure_cmd,
	"mld proxy robustness " "<1-7>",
	CMD_MLD_CONFIG_STR
	"MLD proxy\n"
	"MLD proxy robustness\n"
	"MLD proxy robustness value\n")
{
	int rv = IPC_OK;
	mld_mvlan_conf_s mld_mvlan_conf;
	ipv6_mld_msg_s msg;
	MLD_MODE_TYPE mode;
	unsigned short vlan_id;
	
	vlan_id = vty->env.mcast_vlan_id;

	memset(&msg, 0x00, sizeof(ipv6_mld_msg_s));
	memset(&mld_mvlan_conf, 0x00, sizeof(mld_mvlan_conf_s));	
	
	mld_mvlan_conf.vlan = vlan_id;
	mld_mvlan_conf.proxy.robustness = atoi(argv[0]);
	
	memcpy(msg.msg_data, (char *)&mld_mvlan_conf, sizeof(mld_mvlan_conf_s));
    msg.action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG;
    msg.sub_action = CMD_IPV6_MLD_MULTICAST_VLAN_PROXY_QRV_SET;
    
	rv = bsp_mld_multicast_vlan_config_set(&msg);

	if(IPC_OK != rv){
		if(MLD_ERR_MCVLAN_CONF_NOT_EXIST == rv)
			vty_out(vty, "	Error: MLD multicast vlan configuration is not exists!%s", VTY_NEWLINE);
		else if(MLD_ERR_MOD_NOT_PROXY == rv)
			vty_out(vty, "	Error: MLD multicast vlan mode is not proxy.%s", VTY_NEWLINE);
		else 
			vty_out(vty, "	Error: Set MLD mode fail!%s", VTY_NEWLINE);
			
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;

}


DEFUN(no_mld_proxy_robustness_configure,
	no_mld_proxy_robustness_configure_cmd,
	"no mld proxy robustness ",
	NO_STR
	CMD_MLD_CONFIG_STR
	"MLD proxy\n"
	"MLD proxy robustness\n")
{
	int rv = IPC_OK;
	mld_mvlan_conf_s mld_mvlan_conf;
	ipv6_mld_msg_s msg;
	MLD_MODE_TYPE mode;
	unsigned short vlan_id;
	
	vlan_id = vty->env.mcast_vlan_id;

	memset(&msg, 0x00, sizeof(ipv6_mld_msg_s));
	memset(&mld_mvlan_conf, 0x00, sizeof(mld_mvlan_conf_s));	
	
	mld_mvlan_conf.vlan = vlan_id;
	mld_mvlan_conf.proxy.robustness = MLDProxy_DEF_ROBUSTNESS;
	
	memcpy(msg.msg_data, (char *)&mld_mvlan_conf, sizeof(mld_mvlan_conf_s));
    msg.action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG;
    msg.sub_action = CMD_IPV6_MLD_MULTICAST_VLAN_PROXY_QRV_SET;
    
	rv = bsp_mld_multicast_vlan_config_set(&msg);

	if(IPC_OK != rv){
		if(MLD_ERR_MCVLAN_CONF_NOT_EXIST == rv)
			vty_out(vty, "	Error: MLD multicast vlan configuration is not exists!%s", VTY_NEWLINE);
		else if(MLD_ERR_MOD_NOT_PROXY == rv)
			vty_out(vty, "	Error: MLD multicast vlan mode is not proxy.%s", VTY_NEWLINE);
		else 
			vty_out(vty, "	Error: Set MLD mode fail!%s", VTY_NEWLINE);
			
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;

}
	

void mld_cli_init(void)
{
	//global config
	install_element (CONFIG_BTV_NODE, &mld_global_control_cmd);

	//show config
	install_element (CONFIG_BTV_NODE, &show_mld_configuration_cmd);   
	install_element (VLAN_MLD_MCAST_NODE, &show_mld_configuration_cmd);   

	//mcvlan config
	install_element (CONFIG_BTV_NODE, &mld_multicast_vlan_add_cmd);
	install_element (VLAN_MLD_MCAST_NODE, &mld_mvlan_mode_set_cmd);
	install_element (VLAN_MLD_MCAST_NODE, &mld_mvlan_version_set_cmd);

	//channel config
	install_element (VLAN_MLD_MCAST_NODE, &mld_channel_add_cmd);    
	install_element (VLAN_MLD_MCAST_NODE, &no_mld_channel_by_channel_id_cmd);
	install_element (VLAN_MLD_MCAST_NODE, &no_mld_channel_by_name_cmd);
	install_element (VLAN_MLD_MCAST_NODE, &no_mld_channel_by_mcvlan_cmd);
	install_element (CONFIG_BTV_NODE, &no_mld_channel_all_cmd);
	//channel show    
	install_element (VLAN_MLD_MCAST_NODE, &show_mld_channel_cmd);   
	install_element (CONFIG_BTV_NODE, &show_mld_channel_cmd);     


	install_element (VLAN_MLD_MCAST_NODE, &mld_mvlan_port_add_cmd);	
	install_element (VLAN_MLD_MCAST_NODE, &no_mld_mvlan_port_cmd);   
	//	install_element (VLAN_MLD_MCAST_NODE, &mld_mvlan_port_show_cmd);	

	//proxy
	install_element (VLAN_MLD_MCAST_NODE, &mld_proxy_host_ip_configure_cmd);   
	//    install_element (VLAN_MLD_MCAST_NODE, &mld_proxy_router_ip_configure_cmd);   
	install_element (VLAN_MLD_MCAST_NODE, &mld_proxy_mac_configure_cmd);  

	install_element (VLAN_MLD_MCAST_NODE, &mld_proxy_query_interval_configure_cmd);   
	install_element (VLAN_MLD_MCAST_NODE, &no_mld_proxy_query_interval_configure_cmd);   
	install_element (VLAN_MLD_MCAST_NODE, &mld_proxy_query_response_interval_configure_cmd);   
	install_element (VLAN_MLD_MCAST_NODE, &no_mld_proxy_query_response_interval_configure_cmd);   
	install_element (VLAN_MLD_MCAST_NODE, &mld_proxy_robustness_configure_cmd);   
	install_element (VLAN_MLD_MCAST_NODE, &no_mld_proxy_robustness_configure_cmd);  

	//Added by Sriram@2023/4/25
	install_element (COMMON_NODE, &show_mld_configuration_cmd);
	install_element (COMMON_NODE, &show_mld_channel_cmd);


	return;
}

