/*
 * FileName:         -switch_rstp_vty.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:            Date: 2018-03-20
 * 
 */

#include <zebra.h>
#include <thread.h>
#include <command.h>
#include <global.h>

#include <app_types.h>
#include <port_parse.h>
#include <cmd_help.h>
#include <app_global.h>
#include <switch_err.h>
#include <vty_switch_err.h>

#include <switch_cmd.h>
#include <sw_rstp.h>
#include <app_global.h> 

DEFUN (
    vty_rstp_enable_disable,
    vty_rstp_enable_disable_cmd,
    "rstp (enable |disable)",
    "RSTP configuration.\n"
    "Enable rapid spanning tree protocol.\n"
    "Disable rapid spanning tree protocol.\n"
    )
{
	int rv = CMD_SUCCESS;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));
	PRINT_LOG(PRINT_VAL, "argv[0]:%s", argv[0]);
	if(!strcmp(argv[0], "enable"))	
		msg.rsv = 1;
	else
		msg.rsv = 0;
    rv = bsp_rstp_enable_disable_set((void *)&msg);
	if((rv) && (msg.rsv == 1))		
	    vty_out(vty, "  Error: Enabling RSTP failed.%s", VTY_NEWLINE);
	else if((rv) && (msg.rsv == 0))
		 vty_out(vty, "  Error: Disabling RSTP failed.%s", VTY_NEWLINE);
		
    return CMD_SUCCESS;
}

DEFUN(
    vty_mstp_enable,
    vty_mstp_enable_cmd,
    "mstp enable",
    "MSTP configuration.\n"
    "Enable multiple spanning tree protocol.\n"
    )
{
    int rv = CMD_SUCCESS;
    sw_rstp_msg msg;
    memset(&msg, 0x00, sizeof(sw_rstp_msg));

    msg.rsv = 1;

    rv = bsp_mstp_enable_set((void *)&msg);

    if (rv)
        vty_out(vty, "  Error: Enabling MSTP failed.%s", VTY_NEWLINE);

    return CMD_SUCCESS;
}

DEFUN (		
	vty_rstp_hold_cmd,		
	vty_rstp_hold_time_cmd,
	"rstp holdtime TIME",
	"RSTP configuration.\n"
	"Specify aged out time factor.\n"
	"<1-10> Aged out time factor.\n"
		)
{
	int rv = CMD_SUCCESS;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));

	int time_factor = atoi(argv[0]);
	if(time_factor>10 || time_factor<1){
		vty_out(vty, "  Error: parameter is illegal<1-10>!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	msg.rsv = time_factor;
				
	rv = bsp_rstp_hold_time_set((void *)&msg);
	if(rv)		
		vty_out(vty, "  Error: Setting RSTP aged out time factor failed.%s", VTY_NEWLINE);

	return CMD_SUCCESS;
}

DEFUN (		
	no_vty_rstp_hold_cmd,		
	no_vty_rstp_hold_time_cmd,
	"no rstp holdtime",
	NO_STR
	"RSTP configuration.\n"
	"Set hold time to default.\n"
		)
{
	int rv = CMD_SUCCESS;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));

	msg.rsv = RSTP_TIME_HOLD_DEFAULT;
				
	rv = bsp_rstp_hold_time_set((void *)&msg);
	if(rv)		
		vty_out(vty, "  Error: Setting RSTP  Aged out time factor failed.%s", VTY_NEWLINE);

	return CMD_SUCCESS;
}

DEFUN (		
	vty_rstp_time_forward_delay,		
	vty_rstp_time_forward_delay_cmd,
	"rstp timer	forward-delay TIME",
	"RSTP configuration.\n"
	"RSTP timer configuration.\n"
	"Specify forward delay.\n"
	"<4-30> timer.\n"
	)
{
	int rv = CMD_SUCCESS;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));

	PRINT_LOG(PRINT_VAL, "%s %s", argv[0], argv[1]);
	int time_interval = atoi(argv[0]);
	if(time_interval>30 || time_interval<4){
		vty_out(vty, "  Error: parameter is illegal<4-30>!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	msg.rsv = time_interval;
	sprintf(msg.msg, "%s", "forward-delay");
					
	rv = bsp_rstp_timer_set((void *)&msg);
	if(rv){
		switch(rv){
			case 11:
			case 12:
				vty_out(vty, "  Error: Please check the value consistent:2x(forward-delay - 1) >= max-age >= 2x(hello + 1).%s", VTY_NEWLINE);
				break;
			default:
				vty_out(vty, "  Error: Setting RSTP forward-delay failed.%s", VTY_NEWLINE);
				break;
		}
	}			

	return CMD_SUCCESS;
}		

DEFUN ( 	
	no_vty_rstp_time_forward_delay,		
	no_vty_rstp_time_forward_delay_cmd,
	"no rstp timer forward-delay",
	NO_STR
	"RSTP configuration.\n"
	"RSTP timer configuration.\n"
	"Forward delay.\n"
	)
{
	int rv = CMD_SUCCESS;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));

	PRINT_LOG(PRINT_VAL, "%s", argv[0]);
	//default:15s
	msg.rsv = RSTP_TIME_DELAY_DEFAULT;
	sprintf(msg.msg, "%s", "forward-delay");
					
	rv = bsp_rstp_timer_set((void *)&msg);
	if(rv)		
		vty_out(vty, "  Error: Deleting RSTP forward-delay failed[%d].%s", rv, VTY_NEWLINE);

	return CMD_SUCCESS;
}

DEFUN ( 	
	vty_rstp_time_hello,		
	vty_rstp_time_hello_cmd,
	"rstp timer hello TIME",
	"RSTP configuration.\n"
	"RSTP timer configuration.\n"
	"Specify hello time interval.\n"
	"<1-10> timer.\n"
	)
{
	int rv = CMD_SUCCESS;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));

	PRINT_LOG(PRINT_VAL, "%s %s", argv[0], argv[1]);
	int time_interval = atoi(argv[0]);
	if(time_interval>10 || time_interval<1){
		vty_out(vty, "  Error: parameter is illegal<1-10>!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
		
	msg.rsv = time_interval;
	sprintf(msg.msg, "%s", "hello");
					
	rv = bsp_rstp_timer_set((void *)&msg);
	if(rv){
		switch(rv){
			case 11:
			case 12:
				vty_out(vty, "  Error: Please check the value consistent:2x(forward-delay - 1) >= max-age >= 2x(hello + 1).%s", VTY_NEWLINE);
				break;
			default:
				vty_out(vty, "  Error: Setting RSTP forward-delay failed.%s", VTY_NEWLINE);
				break;
		}
	}	

	return CMD_SUCCESS;
}		

DEFUN ( 	
	no_vty_rstp_time_hello,		
	no_vty_rstp_time_hello_cmd,
	"no rstp timer hello",
	NO_STR
	"RSTP configuration.\n"
	"RSTP timer configuration.\n"
	"Specify hello time.\n"
	)
{
	int rv = CMD_SUCCESS;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));

	PRINT_LOG(PRINT_VAL, "%s", argv[0]);
	//default: 2s
	msg.rsv = RSTP_TIME_HELLO_DEFAULT;
	sprintf(msg.msg, "%s", "hello");
					
	rv = bsp_rstp_timer_set((void *)&msg);
	if(rv)		
		vty_out(vty, "  Error: Deleting RSTP hello time failed.%s", VTY_NEWLINE);

	return CMD_SUCCESS;
}

DEFUN ( 	
	vty_rstp_time_max_age,		
	vty_rstp_time_max_age_cmd,
	"rstp timer max-age TIME",
	"RSTP configuration.\n"
	"RSTP timer configuration.\n"
	"Specify max age.\n"
	"<6-40> timer.\n"
	)
{
	int rv = CMD_SUCCESS;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));

	PRINT_LOG(PRINT_VAL, "%s %s", argv[0], argv[1]);
	int time_interval = atoi(argv[0]);
	if(time_interval>40 || time_interval<6){
		vty_out(vty, "  Error: parameter is illegal<6-40>!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	msg.rsv = time_interval;
	sprintf(msg.msg, "%s", "max-age");
					
	rv = bsp_rstp_timer_set((void *)&msg);
	if(rv){
		switch(rv){
			case 11:
			case 12:
				vty_out(vty, "  Error: Please check the value consistent:2x(forward-delay - 1) >= max-age >= 2x(hello + 1).%s", VTY_NEWLINE);
				break;
			default:
				vty_out(vty, "  Error: Setting RSTP forward-delay failed.%s", VTY_NEWLINE);
				break;
		}
	}	
	
	return CMD_SUCCESS;
}		

/* Added by Anthony@20180728 */
DEFUN ( 	
	no_vty_rstp_time_max_age,		
	no_vty_rstp_time_max_age_cmd,
	"no rstp timer max-age",
	NO_STR
	"RSTP configuration.\n"
	"RSTP timer configuration.\n"
	"Specify max age.\n"
	)
{
	int rv = CMD_SUCCESS;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));

	PRINT_LOG(PRINT_VAL, "%s", argv[0]);
	//default: 20s
	msg.rsv = RSTP_TIME_MAX_DEFAULT;
	sprintf(msg.msg, "%s", "max-age");
					
	rv = bsp_rstp_timer_set((void *)&msg);
	if(rv)		
		vty_out(vty, "  Error: Deleting RSTP max-age failed.%s", VTY_NEWLINE);

	return CMD_SUCCESS;
}		

DEFUN(rstp_priority,
	rstp_priority_cmd,
	"rstp priority <0-61440>",
	"Config rstp\n"
	"Set birdge priority\n"
	"Bridge priority, in steps of 4096\n")
{
	unsigned int rstp_priority=0;
	int rv = CMD_SUCCESS;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));
	
	rstp_priority = atoi(argv[0]);
	if(rstp_priority>61440 || rstp_priority<0){
		vty_out(vty, "  Error: parameter is illegal<0-61440>!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	//PRINT_LOG(PRINT_DBG, "argv[0]:%s", argv[0]);
	if(0!=(rstp_priority%4096))
	{
		vty_out (vty, "  Error: priority granularity!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	if(rstp_priority<=MAX_RSTP_PRIORITY)
	{
		PRINT_LOG(PRINT_VAL, "%s %s", argv[0], argv[1]);
		msg.rsv = rstp_priority;
		sprintf(msg.msg, "%s", "bridge-priority");
		rv = bsp_rstp_priority_set((void*)&msg);
		if(rv)		
			vty_out(vty, "  Error: Setting RSTP bridge priority failed.%s", VTY_NEWLINE);
	}
	else
	{
		vty_out (vty, "  Error: parameter is illegal!%s", VTY_NEWLINE);
	}
	//PRINT_LOG(PRINT_DBG, "CMD execute success.");
	return CMD_SUCCESS;
}

DEFUN(no_rstp_priority,
	no_rstp_priority_cmd,
	"no rstp priority",
	"Negate a command or set it to its defaults\n"
	"Config rstp\n"
	"Delete birdge priority\n")
{
	int rv = CMD_SUCCESS;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));

	//default: 32768
	msg.rsv = RSTP_PRIORITY_DEFAULT;
	sprintf(msg.msg, "%s", "bridge-priority");
	rv = bsp_rstp_priority_set((void*)&msg);
	if(rv)
		vty_out(vty, "  Error: Deleting RSTP bridge priority failed.%s", VTY_NEWLINE);

	return CMD_SUCCESS;
}

DEFUN(rstp_cost,
    rstp_cost_cmd,
    "rstp cost <0-200000000>",
    "Config rstp\n"
    "set port cost\n"
    "cost value, auto:0;10M:200,000~20,000,000;100M:20,000~2,000,000;1G:2,000~200,000\n")
{
	short int port_num;
    unsigned long rstp_cost;
    int rv;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));
	
	if( vty->node == GE_NODE || vty->node == GE_MULTI_NODE )
        {
                port_num = vty->env.ge_port_id;
        }
	else if(vty->node == TRUNK_NODE)
	{
        	vty_out (vty, " By changing cost of the trunk may affect port role%s", VTY_NEWLINE);
		port_num = vty->env.trunk_port_id+LACP_TRUNK_MAX; 

	}
        else
        {
                port_num = vty->env.xge_port_id + SYS_SW_GE_PORT_MAX ;
        }

	//PRINT_LOG(PRINT_DBG, "argv[0]:%s, ge:%hu", argv[0], port_num);
    
    //PARSE_ULONG_COMMAND_PARAMETER(argv[0], &rstp_cost, rstp_cost)
    msg.rsv = port_num;
	msg.rstp.rstp_port[port_num-1].port_path_cost = atoi(argv[0]);
	if(msg.rstp.rstp_port[port_num-1].port_path_cost>20000000 || msg.rstp.rstp_port[port_num-1].port_path_cost<0){
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty, "  Error: parameter is illegal!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	sprintf(msg.msg, "%s", "port-cost");
    rv = bsp_rstp_port_cost_set((void*)&msg);
    if(rv){
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out (vty, "  Error: Setting RSTP port cost failed.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}

DEFUN(rstp_cost_range,
    rstp_cost_range_cmd,
    "rstp cost <0-200000000>",
    "Config rstp\n"
    "set port cost\n"
    "cost value, auto:0;10M:200,000~20,000,000;100M:20,000~2,000,000;1G:2,000~200,000\n")
{
    int i=0;
    if(GE_MULTI_NODE == vty->node){
         for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){
             vty->env.ge_port_id = i;
             rstp_cost(self, vty, argc, argv);
             }
    }

     #ifdef XGE_SUPPORT
     else if(XGE_MULTI_NODE == vty->node){
         for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){
            vty->env.xge_port_id = i;
            rstp_cost(self, vty, argc, argv);

           }
         }
      #endif
         return CMD_SUCCESS;

}


DEFUN(no_rstp_cost,
    no_rstp_cost_cmd,
    "no rstp cost",
    NO_STR
    "Config rstp\n"
    "Set port cost default\n")
{
	short int port_num;
    unsigned long rstp_cost;
    int rv;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));
	
	if( vty->node == GE_NODE || vty->node == GE_MULTI_NODE )
        {
                port_num = vty->env.ge_port_id;
        }
	else if(vty->node == TRUNK_NODE)
	{
		port_num = vty->env.trunk_port_id+LACP_TRUNK_MAX; 

	}

        else
        {
                port_num = vty->env.xge_port_id + SYS_SW_GE_PORT_MAX ;
        }

    
    //default: auto
    //PARSE_ULONG_COMMAND_PARAMETER(argv[0], &rstp_cost, rstp_cost)
    msg.rsv = port_num;
	msg.rstp.rstp_port[port_num-1].port_path_cost = RSTP_COST_AUTO;
	sprintf(msg.msg, "%s", "no-bridge-port-cost");
    rv = bsp_rstp_port_cost_set((void*)&msg);
    if(rv){
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out (vty, "  Error: Deleting RSTP port cost failed.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}

DEFUN(no_rstp_cost_range,
    no_rstp_cost_range_cmd,
    "no rstp cost",
    NO_STR
    "Config rstp\n"
    "Set port cost default\n")
{
    int i=0;
    if(GE_MULTI_NODE == vty->node){
         for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){
             vty->env.ge_port_id = i;
             no_rstp_cost(self, vty, argc, argv);
             }
    }

     #ifdef XGE_SUPPORT
     else if(XGE_MULTI_NODE == vty->node){
         for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){
            vty->env.xge_port_id = i;
            no_rstp_cost(self, vty, argc, argv);

           }
         }
      #endif
         return CMD_SUCCESS;

}
DEFUN(rstp_edged_port,
	rstp_edged_port_cmd,
	"rstp edged-port (enable | disable)",
	"Config rstp\n"
	"Specify edge port\n"
	"Enable edge port\n"
	"Disable edge port\n")
{
	short int port_num;
	int rt;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));

	if( vty->node == GE_NODE || vty->node == GE_MULTI_NODE )
        {
                port_num = vty->env.ge_port_id;
        }
	else if(vty->node == TRUNK_NODE)
	{

		vty_out (vty, "This is trunk port ,Edge port configuration not applicable  .%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

        else
        {
                port_num = vty->env.xge_port_id + SYS_SW_GE_PORT_MAX ;
        }

	if(0==strcmp("disable", argv[0])){
		msg.rsv = port_num;
		msg.rstp.rstp_port[port_num-1].edge = DISABLE;
		sprintf(msg.msg, "%s", "disable edged-port");
		rt = bsp_rstp_edged_set((void*)&msg);
		if(rt){
                        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
			vty_out (vty, "  Error: Disabling RSTP edge failed.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else{
		msg.rsv = port_num;
		msg.rstp.rstp_port[port_num-1].edge = ENABLE;
		sprintf(msg.msg, "%s", "enable edged-port");
		rt = bsp_rstp_edged_set((void*)&msg);
		if(rt){
                        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
			vty_out (vty, "  Error: Enabling RSTP edge failed.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}
	
	return CMD_SUCCESS;
}

DEFUN(rstp_edged_port_range,
                rstp_edged_port_range_cmd,
                "rstp edged-port (enable | disable)",
                "Config rstp\n"
                "Specify edge port\n"
                "Enable edge port\n"
                "Disable edge port\n")
{

        int i = 0;
        if(GE_MULTI_NODE == vty->node){
                for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){
                        vty->env.ge_port_id = i;
                        rstp_edged_port(self, vty, argc, argv);
                }
        }
#ifdef XGE_SUPPORT
        else if(XGE_MULTI_NODE == vty->node){
                for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){
                        vty->env.xge_port_id = i;
                        rstp_edged_port(self, vty, argc, argv);
                }
        }
#endif
        return CMD_SUCCESS;

}


DEFUN(rstp_mode,
	rstp_mode_cmd,
	"rstp mode (stp | rstp)",
	"Config rstp\n"
	"Rstp protocol mode\n"
	"Stp\n"
	"Rstp\n")
{
	int rt;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));
	
	if(0==strcmp("stp", argv[0])){
		msg.rsv = RSTP_MODE_STP;
		sprintf(msg.msg, "%s", "stp mode");
		rt = bsp_rstp_force_ver_set((void*)&msg);
		if(0!= rt)	{
			vty_out (vty, "  Error: Setting STP mode failed.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		//g_rstp_info.rstp_rstp_mode = RSTP_MODE_STP;
	}else{
		msg.rsv = RSTP_MODE_RSTP;
		sprintf(msg.msg, "%s", "rstp mode");
		rt = bsp_rstp_force_ver_set((void*)&msg);
		if(0!= rt){
			vty_out (vty, "  Error: Setting RSTP mode failed.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}

	return CMD_SUCCESS;
}

DEFUN(rstp_point_to_point,
    rstp_point_to_point_cmd,
    "rstp point-to-point (auto | force-false | force-true)",
    RSTP_CONF_STR
    "point to point mode\n"
    "Decided by spanning tree protocol\n"
    "Disable point to point link\n"
    "Enable point to point link\n")
{
	short int port_num;
	int rt;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));
   
	if( vty->node == GE_NODE || vty->node == GE_MULTI_NODE)
        {
                port_num = vty->env.ge_port_id;
        }
	else if(vty->node == TRUNK_NODE)
	{

		port_num = vty->env.trunk_port_id+LACP_TRUNK_MAX; 
	}

        else
        {
                port_num = vty->env.xge_port_id + SYS_SW_GE_PORT_MAX ;
        }

    if(0==strcmp("force-true", argv[0])){
		msg.rsv = port_num;
		msg.rstp.rstp_port[port_num-1].p2p = P2P_FORCE_TRUE;
		sprintf(msg.msg, "%s", "force-true");
        rt = bsp_rstp_p2p_set((void*)&msg);
        if(0!=rt){
            SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
            vty_out (vty, "  Error: Setting RSTP p2p force-true failed.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
	}else if(0==strcmp("force-false", argv[0])){
        msg.rsv = port_num;
		msg.rstp.rstp_port[port_num-1].p2p = P2P_FORCE_FALSE;
		sprintf(msg.msg, "%s", "force-false");
        rt = bsp_rstp_p2p_set((void*)&msg);
        if(0!=rt){
            SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
            vty_out (vty, "  Error: Setting RSTP p2p force-false failed.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }else{
        msg.rsv = port_num;
		msg.rstp.rstp_port[port_num-1].p2p = P2P_AUTO;
		sprintf(msg.msg, "%s", "p2p-auto");
        rt = bsp_rstp_p2p_set((void*)&msg);
        if(0!=rt){
            SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
            vty_out (vty, "  Error: Setting RSTP p2p auto failed.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }
    
    return CMD_SUCCESS;
}

DEFUN (rstp_point_to_point_range,
     rstp_point_to_point_range_cmd,
     "rtp point-to-point (auto | force-false | force-true)",
     RSTP_CONF_STR
     "point to point mode\n"
    "Decided by spanning tree protocol\n"
    "Disable point to point link\n"
    "Enable point to point link\n")
{
    int i = 0;
    if(GE_MULTI_NODE == vty->node){
        for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){
             vty->env.ge_port_id = i;
             rstp_point_to_point(self, vty, argc, argv);
        }
    }
    #ifdef XGE_SUPPORT
    else if(XGE_MULTI_NODE == vty->node){
        for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){
             vty->env.xge_port_id = i;
             rstp_point_to_point(self, vty, argc, argv);
        }
    }
    #endif
    return CMD_SUCCESS;
}

DEFUN(no_rstp_point_to_point,
    no_rstp_point_to_point_cmd,
    "no rstp point-to-point",
    NO_STR
    RSTP_CONF_STR
    "point to point mode\n")
{
	short int port_num;
    int rt;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));
    
	if( vty->node == GE_NODE || vty->node == GE_MULTI_NODE)
        {
                port_num = vty->env.ge_port_id;
        }
	else if(vty->node == TRUNK_NODE)
	{

		port_num = vty->env.trunk_port_id+LACP_TRUNK_MAX; 
	}
        else
        {
                port_num = vty->env.xge_port_id + SYS_SW_GE_PORT_MAX ;
        }

    //default: auto
    msg.rsv = port_num;
	msg.rstp.rstp_port[port_num-1].p2p = P2P_AUTO;
	sprintf(msg.msg, "%s", "no p2p");
    rt = bsp_rstp_p2p_set((void*)&msg);
    if(0!=rt){
	SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out (vty, "  Error: Deleting rstp point-to-point mode failed.%s",VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN (no_rstp_point_to_point_range,
     no_rstp_point_to_point_range_cmd,
     "no rstp point-to-point",
     NO_STR
     RSTP_CONF_STR
    "point to point mode\n")
{
    int i = 0;
    if(GE_MULTI_NODE == vty->node){
        for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){
             vty->env.ge_port_id = i;
             no_rstp_point_to_point(self, vty, argc, argv);
        }
    }
    #ifdef XGE_SUPPORT
    else if(XGE_MULTI_NODE == vty->node){
        for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){
             vty->env.xge_port_id = i;
             no_rstp_point_to_point(self, vty, argc, argv);
        }
    }
    #endif
    return CMD_SUCCESS;
}

DEFUN(rstp_port,
    rstp_port_cmd,
    "rstp port (enable | disable)",
    RSTP_CONF_STR
    "Config rstp port\n"
    "Enable rstp port\n"
    "Disable rstp port\n")
{
	short int port_num;
    int rt;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));
    
	if( vty->node == GE_NODE  || GE_MULTI_NODE == vty->node)
        {
                port_num = vty->env.ge_port_id;
        }
	else if(vty->node == TRUNK_NODE)
	{
                port_num = vty->env.trunk_port_id+LACP_TRUNK_MAX;

	}

        else
        {
                port_num = vty->env.xge_port_id + SYS_SW_GE_PORT_MAX ;
        }	

    
    if(0==strcmp("enable", argv[0])){
		msg.rsv = port_num;
      		msg.rstp.rstp_port[port_num-1].port_flag = ENABLE;
               SW_CHECK_MULTI_NODE_PORT_NUMBER_SHOW(vty->node);
		sprintf(msg.msg, "%s", "rstp enable-port");
		//PRINT_LOG(PRINT_DBG,"enable port rstp");
		rt = bsp_rstp_port_enable_set((void*)&msg);
        if(0!=rt){
            SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
            vty_out (vty, "  Error: Enabling RSTP port failed.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
	}else{
		msg.rsv = port_num;
		msg.rstp.rstp_port[port_num-1].port_flag = DISABLE;
                SW_CHECK_MULTI_NODE_PORT_NUMBER_SHOW(vty->node);
		sprintf(msg.msg, "%s", "rstp disable-port");
		//PRINT_LOG(PRINT_DBG,"disable port rstp");
		rt = bsp_rstp_port_enable_set((void*)&msg);
        if(0!=rt){
            SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
            vty_out (vty, "  Error: Disabling RSTP port failed.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }
    
    return CMD_SUCCESS;
}

DEFUN(rstp_port_range,
    rstp_port_range_cmd,
    "rstp port (enable | disable)",
    RSTP_CONF_STR
    "Config rstp port\n"
    "Enable rstp port\n"
    "Disable rstp port\n")
{
    int i =0;
          
           if(GE_MULTI_NODE == vty->node){
            for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){
              vty->env.ge_port_id = i;
                rstp_port(self, vty, argc, argv);
           }
        }
	#ifdef XGE_SUPPORT
        else if(XGE_MULTI_NODE == vty->node){
         for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){
              vty->env.xge_port_id = i;
               rstp_port(self, vty, argc, argv);
           }
        }
	#endif
           return CMD_SUCCESS;
}


DEFUN(rstp_priority_port,
    rstp_port_priority_cmd,
    "rstp port-priority <0-240>",
    RSTP_CONF_STR
    "Set port priority\n"
    "priority value: <0-240> 16 in step\n")
{
    //ge node

	short int port_num;
    int rt,port_priority;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));
	
	port_priority = atoi(argv[0]);
	
        if( vty->node == GE_NODE || vty->node == GE_MULTI_NODE )
        {
                port_num = vty->env.ge_port_id;
        }
	else if(vty->node == TRUNK_NODE)
	{
                port_num = vty->env.trunk_port_id+LACP_TRUNK_MAX;

	}

        else
        {
                port_num = vty->env.xge_port_id + SYS_SW_GE_PORT_MAX ;
        }

	if(port_priority>240 || port_priority<0){
		SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty, "  Error: parameter is illegal<0-240>!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

    if(0!=(port_priority%16)){
	SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out (vty, "  Error: priority granularity!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

	msg.rsv = port_num;
	msg.rstp.rstp_port[port_num-1].priority = port_priority;
	sprintf(msg.msg, "%s", "port-priority");
	rt = bsp_rstp_port_prority_set((void*)&msg);
    if(0!=rt){
	SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out (vty, "  Error,: Setting RSTP port priority failed.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}

DEFUN(rstp_priority_port_range,
    rstp_port_priority_range_cmd,
    "rstp port-priority <0-240>",
    RSTP_CONF_STR
    "Set port priority\n"
    "priority value: <0-240> 16 in step\n")
{
 int port = 0;
   if(GE_MULTI_NODE == vty->node){
      for(port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++){
         vty->env.ge_port_id = port;
         rstp_priority_port(self, vty, argc, argv);
      }
   }
#ifdef XGE_SUPPORT
   else if(XGE_MULTI_NODE == vty->node){
      for(port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++){
         vty->env.xge_port_id = port;
         rstp_priority_port(self, vty, argc, argv);
      }
   }
#endif

   return CMD_SUCCESS;
}

DEFUN(no_rstp_priority_port,
    no_rstp_port_priority_cmd,
    "no rstp port-priority",
	NO_STR
    RSTP_CONF_STR
    "Set port priority default\n")
{
    //ge node
    //default: 128
	short int port_num;
    int rt;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));
    
	if( vty->node == GE_NODE || vty->node == GE_MULTI_NODE )
        {
                port_num = vty->env.ge_port_id;
        }
	else if(vty->node == TRUNK_NODE)
	{
                port_num = vty->env.trunk_port_id+LACP_TRUNK_MAX;

	}

        else
        {
                port_num = vty->env.xge_port_id + SYS_SW_GE_PORT_MAX ;
        }


	msg.rsv = port_num;
	msg.rstp.rstp_port[port_num-1].priority = RSTP_PORT_PRIORITY_DEFAULT;
	sprintf(msg.msg, "%s", "no port-priority");    
	rt = bsp_rstp_port_prority_set((void*)&msg);
    if(0!=rt){
	SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out (vty, "  Error: Deleting RSTP port priority failed.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN(no_rstp_priority_port_range,
    no_rstp_port_priority_range_cmd,
    "no rstp port-priority",
        NO_STR
    RSTP_CONF_STR
    "Set port priority default\n")
{

  int port = 0;
   if(GE_MULTI_NODE == vty->node){
      for(port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++){
         vty->env.ge_port_id = port;
         no_rstp_priority_port(self, vty, argc, argv);
      }
   }
#ifdef XGE_SUPPORT
   else if(XGE_MULTI_NODE == vty->node){
      for(port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++){
         vty->env.xge_port_id = port;
         no_rstp_priority_port(self, vty, argc, argv);
      }
   }
#endif

return CMD_SUCCESS;

}

DEFUN(rstp_transmit_limit,
    rstp_transmit_limit_cmd,
    "rstp transmit-limit <1-255>",
    RSTP_CONF_STR
    "BPDU transmit limit\n"
    "Packet number\n")
{
    int rstp_transmit;
	int rt;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));

	rstp_transmit = atoi(argv[0]);
	if(rstp_transmit>255 || rstp_transmit<1){
		vty_out(vty, "  Error: parameter is illegal<1-255>!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	msg.rsv = rstp_transmit;
	sprintf(msg.msg, "%s", "transmit-limit");
	rt = bsp_rstp_transmit_limit_set((void*)&msg);
    if(0!= rt){
        vty_out (vty, "  Error: Setting RSTP transmit limit failed.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}


DEFUN(no_rstp_transmit_limit,
    no_rstp_transmit_limit_cmd,
    "no rstp transmit-limit",
    NO_STR
    RSTP_CONF_STR
    "BPDU transmit limit\n")
{
	int rstp_transmit;
	int rt;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));

	//default: 3
	msg.rsv = RSTP_TRANSMIT_LIMIT_DEFAULT;
	sprintf(msg.msg, "%s", "no transmit-limit");
	rt = bsp_rstp_transmit_limit_set((void*)&msg);
    if(0!= rt){
        vty_out (vty, "  Error: Setting RSTP transmit limit failed.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}
#if 1
DEFUN (
	vty_rstp_conf_show,
	vty_rstp_conf_show_cmd,
	"rstp show",
	"RSTP configuration.\n"
	"Show RSTP configuration.\n"
	)
{
#if 0
  Bridge RSTP state   : unknown
  Local Bridge ID     : 0.00-1a-69-01-28-21
  Bridge Priority     : 0
  Stp Version         : rstp
  Max Age             : 20s
  Hello Time          : 2s
  Forward Delay       : 15s
  Transmit Limit      : 3packet/s
  Root Bridge ID      : 32768.00-1a-69-01-28-21
  Root Port           : 0
  Root Port Location  : [3/0] 
  Root PathCost       : 0
  TC Count            : 0
  Time since last TC  : 0s
#endif
	int rv = CMD_SUCCESS;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));
	
    rv = bsp_rstp_conf_show((void *)&msg);	
	
	vty_out(vty, "%-17s %s %s %s","StpVersion", ":", "RSTP", VTY_NEWLINE);	
	vty_out(vty, "------------------------------%s", VTY_NEWLINE);

	if(msg.rstp.rstp_enable_flag)
		vty_out(vty, "%-17s %s %s %s", "SysStpStatus", ":", "Enabled", VTY_NEWLINE);	
	else
		vty_out(vty, "%-17s %s %s %s", "SysStpStatus", ":", "Disable", VTY_NEWLINE);	
	
	vty_out(vty, "%-17s %s %d %s", "BaseNumPorts", ":"
		, SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MAX, VTY_NEWLINE);	
	
	vty_out(vty, "%-17s %s %d %s", "MaxAge", ":", msg.rstp.bridge.rstp_timer_max_age, VTY_NEWLINE);	
	vty_out(vty, "%-17s %s %d %s", "HelloTime", ":", msg.rstp.bridge.rstp_timer_hello, VTY_NEWLINE);
	vty_out(vty, "%-17s %s %s %s", "MaxHops", ":", "20", VTY_NEWLINE);
	vty_out(vty, "%-17s %s %s %s", "PathCost standard", ":", "LEGACY", VTY_NEWLINE);	
	vty_out(vty, "%-17s %s %s %s", "BPDU-Protection", ":", "disabled", VTY_NEWLINE);
	vty_out(vty, "%-17s %s %d %s", "Time Factor", ":", msg.rstp.bridge.rstp_hold_time, VTY_NEWLINE);
	vty_out(vty, "%-17s %s %d %s", "BridgePriority", ":", msg.rstp.bridge.rstp_priority, VTY_NEWLINE);

	return CMD_SUCCESS;
}
#endif

DEFUN(show_rstp_bridge_info,
    show_rstp_bridge_info_cmd,
    "show rstp bridge-info",
    SHOW_STR
    "Rstp\n"
    "Bridge information\n")
{
	unsigned char ucRstpID[128];

    //zon_Get_Br_Cfg(vty);
    //return CMD_SUCCESS;
	
	//view��enable , config  node
  #if 0
  Bridge RSTP state   : unknown
  Local Bridge ID     : 0.00-1a-69-01-28-21
  Bridge Priority     : 0
  Stp Version         : rstp
  Max Age             : 20s
  Hello Time          : 2s
  Forward Delay       : 15s
  Transmit Limit      : 3packet/s
  Root Bridge ID      : 32768.00-1a-69-01-28-21
  Root Port           : 0
  Root Port Location  : [3/0] 
  Root PathCost       : 0
  TC Count            : 0
  Time since last TC  : 0s
  #endif
	int rv = CMD_SUCCESS;
	UID_STP_STATE_T *uid_state;
	UID_STP_CFG_T   uid_cfg;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));
	rv = bsp_rstp_show_br_info((void *)&msg);

	uid_state = (UID_STP_STATE_T*)msg.msg;
	vty_out (vty, "  %-28s%s"
		, "Bridge RSTP state"
		, ": ");

	switch (uid_state->stp_enabled) {
    case STP_ENABLED:  
        vty_out (vty, "enabled%s", VTY_NEWLINE); 
        //printf("enabled\n"); 
        break;
    case STP_DISABLED: 
        vty_out (vty, "disabled%s", VTY_NEWLINE);
        //printf("disabled\n");
        break;
    default:           
        vty_out (vty, "unknown%s", VTY_NEWLINE); 
        //printf("unknown\n"); 
        return 0;
	}
	vty_out (vty, "  %-28s%s"
        , "Local Bridge ID"
        , ": ");
	vty_out (vty, "%04lu.%02x-%02x-%02x-%02x-%02x-%02x%s"
		,(unsigned long) uid_state->bridge_id.prio
		,(unsigned char) uid_state->bridge_id.addr[0]
		,(unsigned char) uid_state->bridge_id.addr[1]
		,(unsigned char) uid_state->bridge_id.addr[2]
		,(unsigned char) uid_state->bridge_id.addr[3]
		,(unsigned char) uid_state->bridge_id.addr[4]
		,(unsigned char) uid_state->bridge_id.addr[5]
		, VTY_NEWLINE);
	//printf("BridgeId:        "); print_bridge_id (&uid_state->bridge_id, 0);
  
	vty_out (vty, "  %-28s%s%lu%s"
        , "Bridge Priority"
        , ": "
        , (unsigned long) uid_state->bridge_id.prio
        , VTY_NEWLINE);
	//printf("Bridge Proirity: %lu (0x%lX)\n",
	//	(unsigned long) uid_state->bridge_id.prio, (unsigned long) uid_state->bridge_id.prio);

    vty_out (vty, "  %-28s%s"
        , "Stp/rstp Version"
        , ": ");
    
	if (msg.rstp.bridge.rstp_rstp_mode < 2)
	{
		vty_out (vty, "%s%s"
            , "stp"
            , VTY_NEWLINE);
        //printf("Force Version: 0x%x  stp\n", uid_cfg.force_version);
	}
	else
    {
		vty_out (vty, "%s%s"
            , "rstp"
            , VTY_NEWLINE);
	    //printf("Stp/rstp Version: 0x%x  rstp\n", uid_cfg.force_version);
    }
    vty_out (vty, "  %-28s%s%ds%s"
        , "Max Age"
        , ": "
        , (int) uid_state->max_age
        , VTY_NEWLINE);
    vty_out (vty, "  %-28s%s%ds%s"
        , "Local Bridge Max Age"
        , ": "
        , (int) msg.rstp.bridge.rstp_timer_max_age
        , VTY_NEWLINE);

    vty_out (vty, "  %-28s%s%ds%s"
        , "Hello Time"
        , ": "
        , (int) uid_state->hello_time
        , VTY_NEWLINE);
    vty_out (vty, "  %-28s%s%ds%s"
        , "Local Bridge Hello Time"
        , ": "
        , (int) msg.rstp.bridge.rstp_timer_hello
        , VTY_NEWLINE);

    vty_out (vty, "  %-28s%s%ds%s"
        , "Forward Delay"
        , ": "
        , (int) uid_state->forward_delay
        , VTY_NEWLINE);
    vty_out (vty, "  %-28s%s%ds%s"
        , "Local Bridge Forward Delay"
        , ": "
        , (int) msg.rstp.bridge.rstp_forward_delay
        , VTY_NEWLINE);
/**
    vty_out (vty, "  %-28s%s%d%s%s"
        , "Transmit Limit"
        , ": "
        , (int) msg.rstp.bridge.rstp_transmit_limit
        , "packet/s"
        , VTY_NEWLINE);
**/
	vty_out (vty, "  %-28s%s%d%s%s"
        , "Hold Time"
        , ": "
        , (int) msg.rstp.bridge.rstp_hold_time
        , "s"
        , VTY_NEWLINE);

    vty_out (vty, "  %-28s%s%04lu.%02x-%02x-%02x-%02x-%02x-%02x%s"
		, "Root Bridge ID"
		, ": "
		, (unsigned long) uid_state->designated_root.prio
		, (unsigned char) uid_state->designated_root.addr[0]
		, (unsigned char) uid_state->designated_root.addr[1]
		, (unsigned char) uid_state->designated_root.addr[2]
		, (unsigned char) uid_state->designated_root.addr[3]
		, (unsigned char) uid_state->designated_root.addr[4]
		, (unsigned char) uid_state->designated_root.addr[5]
		, VTY_NEWLINE);

    
	#if 0
	vty_out (vty, "Designated Root: %s"); print_bridge_id (&uid_state->designated_root, 1);
	printf("Designated Root: "); print_bridge_id (&uid_state->designated_root, 1);
	#endif
	if (uid_state->root_port) {
		vty_out (vty, "  %-28s%s[GE:0/%d]%s"
            , "Root Port"
            , ": "
            , uid_state->root_port & 0xfff
            , VTY_NEWLINE);
		vty_out (vty, "  %-28s%s%-lu%s"
            , "Root Path Cost"
            , ": "
            , (unsigned long) uid_state->root_path_cost, VTY_NEWLINE);

		//printf("Root Port:       %04lx (", (unsigned long) uid_state->root_port);
		//CLI_out_port_id (uid_state->root_port & 0xfff, RSTP_FALSE);
		//printf("), Root Cost:     %-lu%s", (unsigned long) uid_state->root_path_cost, VTY_NEWLINE);
	} else {
		vty_out (vty, "  %-28s%s[%d]%s"
            , "Root Port"
            , ": "
            , 0
            , VTY_NEWLINE);
		vty_out (vty, "  %-28s%s%-lu%s"
            , "Root Path Cost"
            , ": "
            , 0
            , VTY_NEWLINE);
	}

	//if (uid_state->Topo_Change)
    {
		vty_out (vty, "  %-28s%s%lu%s"
            , "Topology Change Count"
            , ": "
            , uid_state->Topo_Change_Count
            , VTY_NEWLINE);
		//printf ("Topology Change Count: %lu\n", uid_state->Topo_Change_Count);
    }
	//else
    {
		vty_out (vty, "  %-28s%s%lu%s"
            , "Time Since Topology Change"
            , ": "
            , uid_state->timeSince_Topo_Change, VTY_NEWLINE);
		//printf ("Time Since Topology Change: %lu\n", uid_state->timeSince_Topo_Change);
    }
	
	return CMD_SUCCESS;
}

static char *
TS_Stp_State2str (RSTP_PORT_STATE stp_port_state, int detail)
{
  if (detail) {
	switch (stp_port_state) {
	  case UID_PORT_DISABLED:	return "Disabled";
	  case UID_PORT_DISCARDING: return "Discarding";
	  case UID_PORT_LEARNING:	return "Learning";
	  case UID_PORT_FORWARDING: return "Forwarding";
	  case UID_PORT_NON_STP:	return "NoStp";
	  default:					return "Unknown";
	}
  }

  switch (stp_port_state) {
	case UID_PORT_DISABLED: 	return "Dis";
	case UID_PORT_DISCARDING:	return "Blk";
	case UID_PORT_LEARNING: 	return "Lrn";
	case UID_PORT_FORWARDING:	return "Fwd";
	case UID_PORT_NON_STP:		return "Non";
	default:					return "Unk";
  }
}

DEFUN(show_rstp_interface_info,
	show_rstp_interface_info_cmd,
	"show rstp interface-info",
	SHOW_STR
	"Rstp\n"
	"Interface info\n")
{
#if 0
		RSTP bridge not enable
#endif
#if 0
		  RSTP State	  : enable
		  Port Roles	  : Designated Port
		  Port State	  : forwarding
		  Port Priority   : 128
		  Port Cost 	  : Config=auto / Active=20000
		  Port Edged	  : Config=enable / Active=disable
		  Point to Point  : Config=auto / Active=true  
#endif

	short int port_num;
	int rv;
	sw_rstp_port_cfg *port_cfg;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));

	
	
        if( vty->node == GE_NODE || vty->node == GE_MULTI_NODE )
        {
        	port_num = vty->env.ge_port_id;
        }
	else if(vty->node == TRUNK_NODE)
	{
		port_num = vty->env.trunk_port_id+LACP_TRUNK_MAX; 

	}

        else
        {
		port_num = vty->env.xge_port_id + SYS_SW_GE_PORT_MAX ;
        }

	//PRINT_LOG(PRINT_DBG,"port index:%d",port_num);

	msg.rsv = port_num;
	rv = bsp_rstp_show_if_info((void *)&msg);	
	if(msg.rstp.rstp_port[port_num - 1].is_trunk == TRUE){
		vty_out (vty, "This port is part of trunk%s",VTY_NEWLINE);
		return 0;
	}
	
	if (rv) {
		switch(rv){
			case 1:
                                SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
				vty_out (vty, "Error, RSTP bridge does not enable.%s",VTY_NEWLINE);
				break;
			default:
                                SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
				vty_out (vty, "Error, show RSTP interface info failed.%s",VTY_NEWLINE);
		}
		return -1;
	}
	port_cfg = (sw_rstp_port_cfg*)msg.msg;
	SW_CHECK_MULTI_NODE_PORT_NUMBER_SHOW(vty->node); 
	//for (port_index = 1; port_index<=4; port_index++)
	{  
    	//vty_out (vty, "admin_non_stp=%hhu,role=%c.%s",port_cfg->uid_cfg.admin_non_stp,port_cfg->uid_port.role,VTY_NEWLINE);
		//if('-'== port_cfg->uid_port.role)
		if(port_cfg->uid_cfg.admin_non_stp)
        {
			vty_out (vty, "  %-20s%s"
			    , "RSTP State"
			    , ": ");
            //vty_out (vty, "%s%s", "unkown", VTY_NEWLINE);
			vty_out (vty, "%s%s", "Disabled", VTY_NEWLINE);

			return 0;
        }
        else
	    {
			vty_out (vty, "  %-20s%s"
			    , "RSTP State"
			    , ": ");
            vty_out (vty, "%s%s", msg.rstp.rstp_port[port_num-1].port_flag?"Enabled":"Disabled", VTY_NEWLINE);
            //vty_out (vty, "%s", g_rstp_port_info[port_id-1].rstp_port_flag?"enable":"disable");

    		//C_vty_out (vty, "%s", VTY_NEWLINE);

	        vty_out (vty, "  %-20s%s"
                , "Port Roles"
                , ": ");
			switch (port_cfg->uid_port.role) {
				case 'A': 
	                vty_out (vty, "Alternate Port%s", VTY_NEWLINE); 
	                //printf("Alternate\n"); 
	                break;
				case 'B': 
	                vty_out (vty, "Backup Port%s", VTY_NEWLINE); 
	                //printf("Backup\n"); 
	                break;
				case 'R': 
	                vty_out (vty, "Root Port%s", VTY_NEWLINE); 
	                //printf("Root\n"); 
	                break;
				case 'D': 
	                vty_out (vty, "Designated Port%s", VTY_NEWLINE); 
	                //printf("Designated\n"); 
	                break;
				case '-': 
	                vty_out (vty, "NonStp Port%s", VTY_NEWLINE); 
	                //printf("NonStp\n"); 
	                break;
				default:  
	                vty_out (vty, "Unknown Port%s", VTY_NEWLINE); 
	                //printf("Unknown\n"); 
	                break;
			}

	        vty_out (vty, "  %-20s%s"
                , "Port State"
                , ": ");
		    vty_out (vty, "%s%s"
                , TS_Stp_State2str (port_cfg->uid_port.state, 1)
                , VTY_NEWLINE);

	        vty_out (vty, "  %-20s%s%d%s"
                , "Port Priority"
                , ": "
                , port_cfg->uid_cfg.port_priority
                , VTY_NEWLINE);
            
	        vty_out (vty, "  %-20s%s"
                , "Port Cost"
                , ": ");
	        vty_out (vty, "Config=");
            if(ADMIN_PORT_PATH_COST_AUTO == port_cfg->uid_cfg.admin_port_path_cost)
            {
                vty_out (vty, "Auto");
            }
            else
            {
                vty_out (vty, "%d", port_cfg->uid_cfg.admin_port_path_cost);
            }
	        vty_out (vty, " / ");
            vty_out (vty, "Active=%d%s", port_cfg->uid_port.path_cost, VTY_NEWLINE);
            //vty_out (vty, "debugging designated_cost=%d%s", uid_port.designated_cost, VTY_NEWLINE);
            //vty_out (vty, "debugging designated_port=%d%s", uid_port.designated_port, VTY_NEWLINE);


	        vty_out (vty, "  %-20s%s"
                , "Port Edged"
                , ": ");
	        vty_out (vty, "Config=");
            if(1 == port_cfg->uid_cfg.admin_edge)
            {
                vty_out (vty, "enable");
            }
            else
            {
                vty_out (vty, "disable");
            }
	        vty_out (vty, " / ");
            vty_out (vty, "Active=%s%s"
                , port_cfg->uid_port.oper_edge?"enable":"disable"
                , VTY_NEWLINE);

	        vty_out (vty, "  %-20s%s"
                , "Point to Point"
                , ": ");
	        vty_out (vty, "Config=");
            if(P2P_AUTO == port_cfg->uid_cfg.admin_point2point)
            {
                vty_out (vty, "auto");
            }
            else if(P2P_FORCE_TRUE == port_cfg->uid_cfg.admin_point2point)
            {
                vty_out (vty, "force true");
            }
            else
            {
                vty_out (vty, "force false");
            }
	        vty_out (vty, " / ");
            vty_out (vty, "Active=%s%s"
                , port_cfg->uid_port.oper_point2point?"enable":"disable"
                , VTY_NEWLINE);	        
	    } 
    }


	return CMD_SUCCESS;
}

DEFUN(show_rstp_interface_info_range,
                show_rstp_interface_info_range_cmd,
                "show rstp interface-info",
                SHOW_STR
                "Rstp\n"
                "Interface info\n")
{

        int i = 0;
        if(GE_MULTI_NODE == vty->node){
                for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){
                        vty->env.ge_port_id = i;
                        show_rstp_interface_info(self, vty, argc, argv);
                }
        }
#ifdef XGE_SUPPORT
        else if(XGE_MULTI_NODE == vty->node){
                for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){
                        vty->env.xge_port_id = i;
                        show_rstp_interface_info(self, vty, argc, argv);
                }
        }
#endif
        return CMD_SUCCESS;

}


int rstp_bridge_config_write(struct vty	*vty)
{
	short int port_num;
	int rv;
	UID_STP_STATE_T *uid_state;
	UID_STP_CFG_T   *uid_cfg;
	sw_rstp_port_cfg *port_cfg;
	sw_rstp_msg msg;
	memset(&msg, 0x00, sizeof(sw_rstp_msg));

	rv = bsp_rstp_show_br_get((void *)&msg);
	if (rv) {
		vty_out(vty,"!%s",VTY_NEWLINE);
		return 0;
	}
	//PRINT_LOG(PRINT_DBG,"Going to config write...\n");
	uid_cfg = (UID_STP_CFG_T*)msg.msg;
	vty_out(vty,"![rstp]%s",VTY_NEWLINE);
	// rstp enable/disable
	vty_out(vty,"rstp %s %s",uid_cfg->stp_enabled ? "enable":"disable" ,VTY_NEWLINE);
	if(!uid_cfg->stp_enabled)
		return 1;
	// rstp holdtime
	vty_out(vty,"rstp holdtime %u %s",msg.rstp.bridge.rstp_hold_time ,VTY_NEWLINE);
	//rstp mode
	vty_out(vty,"rstp mode %s %s",uid_cfg->force_version==RSTP_MODE_RSTP ? "rstp":"stp" ,VTY_NEWLINE);
	//rstp priority
	vty_out(vty,"rstp priority %u %s",uid_cfg->bridge_priority ,VTY_NEWLINE);
	//rstp timer forward-delay
	vty_out(vty,"rstp timer forward-delay %u %s",uid_cfg->forward_delay ,VTY_NEWLINE);
	//rstp timer hello
	vty_out(vty,"rstp timer hello %u %s",uid_cfg->hello_time ,VTY_NEWLINE);
	//rstp timer max-age
	vty_out(vty,"rstp timer max-age %u %s",uid_cfg->max_age ,VTY_NEWLINE);
	
	return 1;
}

int rstp_if_ge_config_write(struct vty *vty)
{
	unsigned int port_num;
	int rv;
	UID_STP_CFG_T   *uid_cfg;
	sw_rstp_port_cfg *port_cfg;
	sw_rstp_msg msg;	

	vty_out(vty,"![interface-uplink-rstp]%s",VTY_NEWLINE);
	//check if rstp enabled
	memset(&msg, 0x00, sizeof(sw_rstp_msg));
	rv = bsp_rstp_show_br_get((void *)&msg);
	if (rv) {
		vty_out(vty,"!%s",VTY_NEWLINE);
		return 0;
	}
	uid_cfg = (UID_STP_CFG_T*)msg.msg;
	if(!uid_cfg->stp_enabled)
		return 1;
		
	for(port_num=1; port_num<=6; port_num++){		
		memset(&msg, 0x00, sizeof(sw_rstp_msg));
		msg.rsv = port_num;
		rv = bsp_rstp_show_if_info((void *)&msg);	
		if (rv) {
			vty_out(vty,"!%s",VTY_NEWLINE);
			return 0;
		}
		port_cfg = (sw_rstp_port_cfg*)msg.msg;

	        if(port_num <= SYS_SW_GE_PORT_MAX )
		{
                	vty_out(vty,"interface ge 0/%u %s",port_num,VTY_NEWLINE);
        	}

        	else
        	{
                	vty_out(vty,"interface xge 0/%u %s",port_num - SYS_SW_GE_PORT_MAX,VTY_NEWLINE);
        	}
	
		//rstp cost <COST>
		vty_out(vty,"rstp cost %lu %s",port_cfg->uid_cfg.admin_port_path_cost ,VTY_NEWLINE);
		//rstp edged-port <enable/disable>	
		vty_out(vty,"rstp edged-port %s %s",port_cfg->uid_cfg.admin_edge?"enable":"disable" ,VTY_NEWLINE);
		//rstp point-to-point <auto/force-false/force-true>
		vty_out(vty,"rstp point-to-point %s %s",port_cfg->uid_cfg.admin_point2point==P2P_FORCE_TRUE?"force-true":port_cfg->uid_cfg.admin_point2point==P2P_FORCE_FALSE?"force-false":"auto" ,VTY_NEWLINE);
		//rstp port <enable/disable>
		vty_out(vty,"rstp port %s %s",port_cfg->uid_cfg.admin_non_stp?"disable":"enable" ,VTY_NEWLINE);
		//rstp port-priority <PRIORITY>
		vty_out(vty,"rstp port-priority %d %s",port_cfg->uid_cfg.port_priority ,VTY_NEWLINE);
		vty_out(vty,"exit %s",VTY_NEWLINE);
	}

	return 1;	
}
int rstp_if_trunk_config_write(struct vty *vty)
{
	unsigned int port_num;
	int rv;
	UID_STP_CFG_T   *uid_cfg;
	sw_rstp_port_cfg *port_cfg;
	sw_rstp_msg msg;	

	vty_out(vty,"![interface-trunk-rstp]%s",VTY_NEWLINE);
	//check if rstp enabled
	memset(&msg, 0x00, sizeof(sw_rstp_msg));
	rv = bsp_rstp_show_br_get((void *)&msg);
	if (rv) {
		vty_out(vty,"!%s",VTY_NEWLINE);
		return 0;
	}
	uid_cfg = (UID_STP_CFG_T*)msg.msg;
	if(!uid_cfg->stp_enabled)
		return 1;
		
	for(port_num=1; port_num<=6; port_num++){		
		memset(&msg, 0x00, sizeof(sw_rstp_msg));
		msg.rsv = port_num+LACP_TRUNK_MAX;
		rv = bsp_rstp_show_if_info((void *)&msg);	
		if (rv) {
			vty_out(vty,"!%s",VTY_NEWLINE);
			return 0;
		}
		port_cfg = (sw_rstp_port_cfg*)msg.msg;

	        if(port_num <= LACP_TRUNK_MAX )
		{
                	vty_out(vty,"interface trunk 0/%u %s",port_num,VTY_NEWLINE);
        	}

	
		//rstp cost <COST>
		vty_out(vty,"rstp cost %lu %s",port_cfg->uid_cfg.admin_port_path_cost ,VTY_NEWLINE);
		//rstp edged-port <enable/disable>	
		//rstp point-to-point <auto/force-false/force-true>
		vty_out(vty,"rstp point-to-point %s %s",port_cfg->uid_cfg.admin_point2point==P2P_FORCE_TRUE?"force-true":port_cfg->uid_cfg.admin_point2point==P2P_FORCE_FALSE?"force-false":"auto" ,VTY_NEWLINE);
		//rstp port <enable/disable>
		vty_out(vty,"rstp port %s %s",port_cfg->uid_cfg.admin_non_stp?"disable":"enable" ,VTY_NEWLINE);
		//rstp port-priority <PRIORITY>
		vty_out(vty,"rstp port-priority %d %s",port_cfg->uid_cfg.port_priority ,VTY_NEWLINE);
		vty_out(vty,"exit %s",VTY_NEWLINE);
	}

	return 1;	
}


DEFUN (vty_rstp_show_running_config_all,       //raju
       vty_rstp_show_running_config_all_cmd,
       "show running-config rstp",
       CMD_SHOW
       CMD_RUNNING_CONFIG_PROMPT
       CMD_RSTP_CONFIG_PROMPT)
   {
       rstp_bridge_config_write(vty);
       return CMD_SUCCESS;
   }

DEFUN (
     show_vty_port_stp_state_all,
     show_vty_port_stp_state_all_cmd,
     "show rstp port state all",
     CMD_SHOW
     "Show rstp port state all.\n"
    )
{
  unsigned int port_num;
  int trunk=0;
  int rv = CMD_SUCCESS;
  UID_STP_STATE_T *uid_state;
  UID_STP_CFG_T   uid_cfg;
  sw_rstp_msg msg;
  sw_rstp_port_cfg *port_cfg;
  memset(&msg, 0x00, sizeof(sw_rstp_msg));
  rv = bsp_rstp_show_br_info((void *)&msg);

  uid_state = (UID_STP_STATE_T*)msg.msg;
  vty_out (vty, "  %-28s%s"
      , "Bridge RSTP state"
      , ": ");

  switch (uid_state->stp_enabled) {
    case STP_ENABLED:
      vty_out (vty, "enabled%s", VTY_NEWLINE);

      vty_out(vty, "----------------------------------------------------------------%s", VTY_NEWLINE);
      vty_out(vty, "               PORT                                             %s", VTY_NEWLINE);
      vty_out(vty, "  PORT         RSTP           PORT                              %s", VTY_NEWLINE);
      vty_out(vty, "  ID           STATE          STATUS            ROLE            %s", VTY_NEWLINE);
      vty_out(vty, "----------------------------------------------------------------%s", VTY_NEWLINE);

      for(port_num=1; port_num<=(SYS_UPLINK_PORT_MAX+LACP_TRUNK_MAX); port_num++){
        memset(&msg, 0x00, sizeof(sw_rstp_msg));

        msg.rsv = port_num;
        rv = bsp_rstp_show_if_info((void *)&msg);
        if (rv) {
          vty_out(vty,"!%s",VTY_NEWLINE);
          return 0;
        }

	if(port_num <=SYS_UPLINK_PORT_MAX){
		if(msg.rstp.rstp_port[port_num - 1].is_trunk == TRUE)
		continue;
	}
	else if(port_num > SYS_UPLINK_PORT_MAX){
		if(msg.rstp.rstp_port[port_num - 1].is_trunk_exist == FALSE)
		continue;
	}
        port_cfg = (sw_rstp_port_cfg*)msg.msg;
        
	if(port_num <= SYS_SW_GE_PORT_MAX)
        {
                vty_out(vty," ge 0/%u",port_num);
        }
	else if(port_num >SYS_UPLINK_PORT_MAX){
                vty_out(vty," trunk 0/%u",port_num-6);
	}
        else
        {
                vty_out(vty," xge 0/%u",port_num - SYS_SW_GE_PORT_MAX );
        }


        if(port_cfg->uid_cfg.admin_non_stp)
        {
          vty_out (vty, "        %8s", "Disabled");
          vty_out (vty, "      %-10s", "-" );
          vty_out (vty, "        NonStp Port");
          vty_out (vty, "%s", VTY_NEWLINE);
        }
        else
        {
          vty_out (vty, "       %8s", msg.rstp.rstp_port[port_num-1].port_flag?"Enabled":"Disabled");

          vty_out (vty, "       %-10s"
              , TS_Stp_State2str (port_cfg->uid_port.state, 1));

          switch (port_cfg->uid_port.role) {
            case 'A':
              vty_out (vty, "        Alternate Port");
              break;
            case 'B':
              vty_out (vty, "        Backup Port");
              break;
            case 'R':
              vty_out (vty, "        Root Port");
              break;
            case 'D':
              vty_out (vty, "        Designated Port");
              break;
            case '-':
              vty_out (vty, "        NonStp Port");
              break;
            default:
              vty_out (vty, "        Unknown Port");
              break;
          }

          vty_out (vty, "%s", VTY_NEWLINE);
        } 

      } 
      break;
    case STP_DISABLED:
      vty_out (vty, "disabled%s", VTY_NEWLINE);
      break;
    default:
      vty_out (vty, "unknown%s", VTY_NEWLINE);
      return 0;
  }
  return 0;
}

void switch_rstp_vty_init(void)
{

	install_element (CONFIG_NODE, &vty_rstp_enable_disable_cmd);	
	install_element (CONFIG_NODE, &vty_rstp_hold_time_cmd);
	install_element (CONFIG_NODE, &no_vty_rstp_hold_time_cmd);
	//    install_element (CONFIG_NODE, &vty_rstp_time_conf_cmd);

	/*  Added by Anthony@20180728  */
	install_element (CONFIG_NODE, &vty_rstp_time_forward_delay_cmd);
	install_element (CONFIG_NODE, &no_vty_rstp_time_forward_delay_cmd);
	install_element (CONFIG_NODE, &vty_rstp_time_hello_cmd);
	install_element (CONFIG_NODE, &no_vty_rstp_time_hello_cmd);
	install_element (CONFIG_NODE, &vty_rstp_time_max_age_cmd);
	install_element (CONFIG_NODE, &no_vty_rstp_time_max_age_cmd);
	install_element (CONFIG_NODE, &rstp_priority_cmd);
	install_element (CONFIG_NODE, &no_rstp_priority_cmd);

	install_element (GE_NODE, &rstp_cost_cmd);
	install_element (TRUNK_NODE, &rstp_cost_cmd);
        install_element (GE_MULTI_NODE, &rstp_cost_range_cmd);
        install_element (GE_MULTI_NODE, &no_rstp_cost_range_cmd);
        install_element (XGE_MULTI_NODE, &rstp_cost_range_cmd);
        install_element (XGE_MULTI_NODE, &no_rstp_cost_range_cmd);
	install_element (GE_NODE, &no_rstp_cost_cmd);
	install_element (TRUNK_NODE, &no_rstp_cost_cmd);
	install_element (GE_NODE, &rstp_edged_port_cmd);
	install_element (TRUNK_NODE, &rstp_edged_port_cmd);
        install_element (GE_MULTI_NODE, &rstp_edged_port_range_cmd);
	install_element (CONFIG_NODE, &rstp_mode_cmd);
	//install_element (CONFIG_NODE, &no_rstp_priority_cmd);
	install_element (GE_NODE, &rstp_point_to_point_cmd);
	install_element (TRUNK_NODE, &rstp_point_to_point_cmd);
        install_element (GE_MULTI_NODE, &rstp_point_to_point_range_cmd);
	install_element (GE_NODE, &no_rstp_point_to_point_cmd);
        install_element (GE_MULTI_NODE, &no_rstp_point_to_point_range_cmd);
	install_element (GE_NODE, &rstp_port_cmd);
	install_element (TRUNK_NODE, &rstp_port_cmd);
	install_element (GE_MULTI_NODE, &rstp_port_range_cmd);
	install_element (GE_NODE, &rstp_port_priority_cmd);
	install_element (TRUNK_NODE, &rstp_port_priority_cmd);
	install_element (GE_MULTI_NODE, &rstp_port_priority_range_cmd);
	install_element (GE_NODE, &no_rstp_port_priority_cmd);
	install_element (TRUNK_NODE, &no_rstp_port_priority_cmd);
	install_element (GE_MULTI_NODE, &no_rstp_port_priority_range_cmd);
	//install_element (CONFIG_NODE, &rstp_transmit_limit_cmd);
	//install_element (CONFIG_NODE, &no_rstp_transmit_limit_cmd);
	install_element (CONFIG_NODE, &show_rstp_bridge_info_cmd);
        install_element (CONFIG_NODE, &show_vty_port_stp_state_all_cmd);
	install_element (GE_NODE, &show_rstp_interface_info_cmd);
	install_element (TRUNK_NODE, &show_rstp_interface_info_cmd);
        install_element (GE_MULTI_NODE, &show_rstp_interface_info_range_cmd);
	install_element (CONFIG_NODE, &vty_rstp_show_running_config_all_cmd);

        #ifdef XGE_SUPPORT

	install_element (XGE_NODE, &rstp_cost_cmd);
	install_element (XGE_NODE, &no_rstp_cost_cmd);
	install_element (XGE_NODE, &rstp_edged_port_cmd);
	install_element (XGE_NODE, &rstp_point_to_point_cmd);
        install_element (XGE_MULTI_NODE, &rstp_point_to_point_range_cmd);
	install_element (XGE_NODE, &no_rstp_point_to_point_cmd);
        install_element (XGE_MULTI_NODE, &no_rstp_point_to_point_range_cmd);
	install_element (XGE_NODE, &rstp_port_cmd);
	install_element (XGE_MULTI_NODE, &rstp_port_range_cmd);
	install_element (XGE_NODE, &rstp_port_priority_cmd);
	install_element (XGE_MULTI_NODE, &rstp_port_priority_range_cmd);
	install_element (XGE_NODE, &no_rstp_port_priority_cmd);
	install_element (XGE_MULTI_NODE, &no_rstp_port_priority_range_cmd);
	install_element (XGE_NODE, &show_rstp_interface_info_cmd);
        install_element (XGE_MULTI_NODE, &show_rstp_interface_info_range_cmd);

        #endif

	//Added by Sriram@2023/4/25
	install_element (COMMON_NODE, &show_rstp_bridge_info_cmd);
        install_element (COMMON_NODE, &show_vty_port_stp_state_all_cmd);
	install_element (COMMON_NODE, &show_rstp_interface_info_cmd);
	install_element (COMMON_NODE, &vty_rstp_show_running_config_all_cmd);
	//install_element (CONFIG_NODE, &vty_rstp_conf_show_cmd);

    install_element(CONFIG_NODE, &vty_mstp_enable_cmd);
}
















