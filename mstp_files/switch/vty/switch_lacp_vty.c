/*
 * FileName:         -switch_lacp_vty.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           King Zhu,  Date: 2018-03-20
 * 
 */

#include <zebra.h>
#include <thread.h>
#include <command.h>
#include <global.h>
#include <app_types.h>
#include <ipc_global.h>
#include <cmd_help.h>
#include <switch_err.h>
#include <port_parse.h>
#include <app_global.h>
#include <bcm/error.h>
#include <switch_cmd.h>
#include <switch_err.h>
#include <vty_switch_err.h>
#include <sw_link_aggregation.h>
#include <sw_lacp.h>
#include <sw_port.h>
#include <bcm/port.h>
#define PSC_COUNT_MAX 6
#define MAX_LENGTH_PSC 10

char trunk_psc_str[PSC_COUNT_MAX][MAX_LENGTH_PSC] = {"srcmac","dstmac","srcdstmac","srcip","dstip","srcdstip"};

DEFUN(vty_lacp_sys_priority_set, 
    vty_lacp_sys_priority_set_cmd,
    "lacp system-priority <0-65535>",
    "Lacp\n"
    "System priority\n"
    "Priority value <0-65535>\n")
{
   
    int rv;
    unsigned int temp;
    temp = atoi(argv[0]);
    rv = sw_bsp_lacp_sys_priority_set(temp);
    if(CMD_SUCCESS != rv){
        if(SW_E_TRUNK_MODE_NO_MATCH == rv)   
            vty_out(vty, "  Error, link-aggregation mode does not match.%s",  VTY_NEWLINE);
        else
            vty_out(vty, "  Error, Set LACP system-priority fails!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    
    return CMD_SUCCESS;
}


DEFUN(vty_lacp_sys_priority_get, 
    vty_lacp_sys_priority_get_cmd,
    "show lacp system-priority",
    "Show running system information\n"
    "Lacp managment\n"
    "System priority\n")
{
    int rv;
    link_aggregation_msg link_aggr;

    rv = sw_bsp_lacp_sys_priority_get(&link_aggr);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error, Show link-aggregation system-priority fails!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    vty_out(vty, "  lacp system-priority: %u %s", link_aggr.para_value  ,VTY_NEWLINE);
    
    return CMD_SUCCESS;

}

DEFUN(vty_lacp_port_info_set, 
    vty_lacp_port_info_set_cmd,
    "lacp (admin-key <0-65535> | port-priority <0-65535>)",
    "Lacp\n"
    "Channel-group actor's admin key.\n"
    "Value <0-65535>\n"
    "Channel-group port actor's priority.\n"
    "Value <0-65535>\n")
{
   
    int rv;
    LACP_PORT_PARA_TYPE   para_type;
    unsigned int          para_value,port_id;
    
    if(!strcmp("admin-key", argv[0])){
        para_type  = LACP_PORT_KEY;
        para_value = atoi(argv[1]);
    }else if(!strcmp("port-priority", argv[0])){
        para_type  = LACP_PORT_PRIO;
        para_value = atoi(argv[1]);
    }
    else if(!strcmp("enable", argv[0])){
        para_type  = LACP_PORT_ABLILTE;
        para_value = ENABLE;
    }
    else if(!strcmp("disable", argv[0])){
        para_type  = LACP_PORT_ABLILTE;
        para_value = DISABLE;   
    }
    else {
       return CMD_SUCCESS;
    }

    if(GE_NODE == vty->node || GE_MULTI_NODE == vty->node){
        port_id = vty->env.ge_port_id;
    }
#ifdef XGE_SUPPORT
    else if(XGE_NODE == vty->node || XGE_MULTI_NODE == vty->node){
        port_id = vty->env.xge_port_id + SYS_SW_GE_PORT_MAX;
    }
#endif

	print_debug("port id %d \r\n",port_id);
    rv = sw_bsp_lacp_port_para_set(para_type,para_value,port_id);
    if(CMD_SUCCESS != rv){
	SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        if(SW_E_TRUNK_MODE_NO_MATCH == rv)   
            vty_out(vty, "  Error, link-aggregation mode does not match.%s",  VTY_NEWLINE);
        else
            vty_out(vty, "  Error, Set LACP port parameter fails!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}

DEFUN(vty_lacp_port_info_set_range,                                                 
        vty_lacp_port_info_set_range_cmd,                                           
        "lacp (admin-key <0-65535> | port-priority <0-65535>)",                     
        "Lacp\n"                                                                    
        "Channel-group actor's admin key.\n"                                        
        "Value <0-65535>\n"                                                         
        "Channel-group port actor's priority.\n"                                    
        "Value <0-65535>\n")                                                        
{                                                                                   
    int i = 0;                                                                      
    if(GE_MULTI_NODE == vty->node){                                                 
        for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){                      
            vty->env.ge_port_id = i;                                                
            vty_lacp_port_info_set(self, vty, argc, argv);                          
        }                                                                           
    }                                                                               
#ifdef XGE_SUPPORT                                                                  
    else if(XGE_MULTI_NODE == vty->node){                                           
        for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){                    
            vty->env.xge_port_id = i;                                               
            vty_lacp_port_info_set(self, vty, argc, argv);                          
        }                                                                           
    }                                                                               
#endif                                                                              
    return CMD_SUCCESS;                                                             
}

DEFUN(vty_lacp_port_info_timeout_set, 
    vty_lacp_port_info_timeout_set_cmd,
    "lacp timeout (long | short)",
    "Lacp\n"
    "Specify the Timeout control value.\n"
    "Use long timeout control value,90s.\n"
    "Use short timeout control value,3s.\n")
{
   
    int rv;
    LACP_PORT_PARA_TYPE   para_type;
    unsigned int          para_value,port_id;
    
    if(!strcmp("long", argv[0])){
        para_value = LACP_TIMEOUT_LONG;   
    }else{
        para_value = LACP_TIMEOUT_SHORT;
    }
    para_type  = LACP_PORT_TIME;
    
    if(GE_NODE == vty->node || GE_MULTI_NODE == vty->node){
        port_id = vty->env.ge_port_id;
    }
#ifdef XGE_SUPPORT
    else if(XGE_NODE == vty->node || XGE_MULTI_NODE == vty->node){
        port_id = vty->env.xge_port_id + SYS_SW_GE_PORT_MAX;
    }
#endif

    rv = sw_bsp_lacp_port_para_set(para_type,para_value,port_id);
    if(CMD_SUCCESS != rv){
	SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        if(SW_E_TRUNK_MODE_NO_MATCH == rv)   
            vty_out(vty, "  Error, link-aggregation mode does not match.%s",  VTY_NEWLINE);
        else
            vty_out(vty, "  Error, Set LACP port parameter fails!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}

DEFUN(vty_lacp_port_info_timeout_set_range,                                     
        vty_lacp_port_info_timeout_set_range_cmd,                               
        "lacp timeout (long | short)",                                          
        "Lacp\n"                                                                
        "Specify the Timeout control value.\n"                                  
        "Use long timeout control value,90s.\n"                                 
        "Use short timeout control value,3s.\n")                                
{                                                                               
    int i = 0;                                                                  
    if(GE_MULTI_NODE == vty->node){                                             
        for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){                  
            vty->env.ge_port_id = i;                                            
            vty_lacp_port_info_timeout_set(self, vty, argc, argv);              
        }                                                                       
    }                                                                           
#ifdef XGE_SUPPORT                                                              
    else if(XGE_MULTI_NODE == vty->node){                                       
        for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){                
            vty->env.xge_port_id = i;                                           
            vty_lacp_port_info_timeout_set(self, vty, argc, argv);              
        }                                                                       
    }                                                                           
#endif                                                                          
    return CMD_SUCCESS;                                                         
}

DEFUN(vty_lacp_info_show, 
    vty_lacp_info_show_cmd,
    "show lacp info",
    "Show running system information\n"
    "Lacp managment\n"
    "Information\n")
{
    int rv;
    int shmid;
    void *shm = NULL;
    lacp_cfg_info_t *lacp_info;
    int i;
    
    lacp_info = (lacp_cfg_info_t *)get_share_memory(&shmid, (key_t)KEY_SW_LACP_CFG_GET_ALL, sizeof(lacp_cfg_info_t));
    memset(lacp_info, 0x0, sizeof(lacp_cfg_info_t));

    rv = sw_bsp_lacp_info_get_all();
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error, Show LACP information fails!%s", VTY_NEWLINE);
        share_memory_remove(lacp_info);
        share_memory_delete(shmid);
        return CMD_SUCCESS;
    }

    
    if(CONFIG_NODE == vty->node){
        vty_print_separator(vty);
        vty_out(vty, "  lacp system-id: 0x%x:%02x%02x%02x%02x%02x%02x %s"
                                                        ,lacp_info->sys_priority
                                                        ,lacp_info->sys_mac[0]
                                                        ,lacp_info->sys_mac[1]
                                                        ,lacp_info->sys_mac[2]
                                                        ,lacp_info->sys_mac[3]
                                                        ,lacp_info->sys_mac[4]
                                                        ,lacp_info->sys_mac[5]
                                                        ,VTY_NEWLINE);
        vty_print_separator(vty);
        vty_out(vty, "  system-priority: %u %s", lacp_info->sys_priority  ,VTY_NEWLINE);
        vty_print_separator(vty);
        //vty_out(vty, "  %s %9s %7s %8s %8s %s", "Port", "Status","Key","Priority","Timeout"  ,VTY_NEWLINE);
        vty_out(vty, "  %s %7s %8s %8s %s", "Port","Key","Priority","Timeout"  ,VTY_NEWLINE);
        Foreach(i, 0, SYS_SW_GE_PORT_MAX)
        {
            //vty_out(vty, "  %s%d %9s %7u %8u %8s %s"
            vty_out(vty, " %s%d  %7u %8u %8s %s" 
                            , "GE" , i+1
                            //, lacp_info->port_info[i].ability==ENABLE?"ENABLE":"DISABLE"
                            , lacp_info->port_info[i].admin_key
                            , lacp_info->port_info[i].port_priority
                            , lacp_info->port_info[i].port_timeout==LACP_TIMEOUT_LONG?"90s":"30s"
                            , VTY_NEWLINE);
        }
        #ifdef XGE_SUPPORT
        Foreach(i, SYS_SW_GE_PORT_MAX, SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MAX)
        {
            //vty_out(vty, "  %s%d %9s %7u %8u %8s %s"
            vty_out(vty, "  %s%d %7u %8u %8s %s" 
                            , "XGE" , i+1-SYS_SW_GE_PORT_MAX
                            //, lacp_info->port_info[i].ability==ENABLE?"ENABLE":"DISABLE"
                            , lacp_info->port_info[i].admin_key
                            , lacp_info->port_info[i].port_priority
                            , lacp_info->port_info[i].port_timeout==LACP_TIMEOUT_LONG?"90s":"30s"
                            , VTY_NEWLINE);
        }
        #endif
        vty_print_separator(vty);
    }

    
    share_memory_remove(lacp_info);
    share_memory_delete(shmid);
    return CMD_SUCCESS;

}

DEFUN(vty_lacp_group, 
    vty_lacp_group_cmd,
    "lacp group <1-6> (psc | new-psc) "CMD_V_TRUNK_PSC_NO" (passive|active)",
    "Link-aggregation lacp managment\n"
    "Lacp group\n"
    "Specified group id\n"
    "Port Select Criteria\n"
    "New Port Select Criteria\n"
    "PSC number: 1-SA 2-DA 3-SA+DA 4-SIP 5-DIP 6-SIP+DIP\n"
    "Mode: passive\n"
    "Mode: active\n")
{
    int tid;
    int psc;
    int rv;
    LACP_GROUP_MODE group_mode;     

    tid = atoi(argv[0]);
    psc = atoi(argv[2]);
    if(!strcmp(argv[3],"active"))
        group_mode = LACP_STATIC_ACTIVE;
    else
        group_mode = LACP_STATIC_PASSIVE;


    //PRINT_LOG(PRINT_DBG,"argv[0]=%s,argv[1]=%s,argv[2]=%s,tid=%d,psc=%d\n", argv[0],argv[1],argv[2],tid,psc);
    if(!strcmp("psc", argv[1])){
        rv = sw_bsp_lacp_group_creat(tid,   psc, group_mode);
        if(CMD_SUCCESS != rv){
            vty_out(vty, "  Error, lacp group creating fails[%d]!%s", rv, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }else{
        rv = sw_bsp_lacp_group_modify(tid, psc, group_mode);
        if(CMD_SUCCESS != rv){
            vty_out(vty, "  Error, lacp group modifying fails[%d]!%s", rv, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }
    
    return CMD_SUCCESS;
}

    
DEFUN(vty_lacp_group_delete, 
    vty_lacp_group_delete_cmd,
    "no lacp group <1-6> ",
    "Negate a command or set it to its defaults\n"
    "Link-aggregation lacp managment\n"
    "Lacp group\n"
    "Specified group id\n")
{
    int tid;
    int rv;
    tid = atoi(argv[0]);

    rv = sw_bsp_lacp_group_delete(tid);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error, lacp group delete fails[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}

port_type_t get_group_port_type(lacp_group_info_t *trunk_info, int group_id)    
{                                                                               
    if (trunk_info[group_id].port_count > 0)                                    
    {                                                                           
        if (trunk_info[group_id].port_list[0] <= SYS_GE_PORT_MAX)               
            return PORT_TYPE_GE;                                                
        else                                                                    
            return PORT_TYPE_XGE;                                               
    }                                                                           
    return PORT_TYPE_NONE; // Group is empty                                    
} 

DEFUN(vty_sw_port_add_lacp_group, /*need check whether the trunk group exist*/
    vty_sw_port_add_lacp_group_cmd,   /*need check whether the port has joined the group */
    "port lacp group <1-6>",
    "Set port configuration\n"
    "Link-aggregation lacp managment\n"
    "Lacp group\n"
    "Spcified group id\n") 
{
    int tid;
    int rv;
    int i = 0;

    u32_t port_id;
    oltport pbmp;

    tid = atoi(argv[0]);

    LACP_PORT_PARA_TYPE   para_type;                                              
    unsigned int          para_value;                                             
    port_type_t group_type, port_type; 

    lacp_group_info_t trunk_info[SYS_UPLINK_PORT_MAX] = {0};

    clear_oltport(pbmp);

    // Retrieve LACP group information for all uplink ports                       
    rv = sw_bsp_lacp_get_group_info_all(trunk_info);                           
    if (rv != CMD_SUCCESS)                                                     
    {                                                                          
        vty_out(vty, "Error: Failed to retrieve LACP group information.%s", VTY_NEWLINE);
        return CMD_SUCCESS;                                                    
    }
    if(GE_NODE == vty->node || GE_MULTI_NODE == vty->node){
        port_id = vty->env.ge_port_id;
        port_type = PORT_TYPE_GE;                                              
        Foreach(i, 0, SYS_UPLINK_PORT_MAX)                                     
        {                                                                      
            if (check_geport(port_id, trunk_info[i].pbmp))                     
            {                                                                  
                vty_out(vty, "Error: The port is already a member of an LACP group .%s",  VTY_NEWLINE);
                return CMD_SUCCESS;                                            
            }                                                                  
        } 
        set_geport_bit(port_id,pbmp);
    }
#ifdef XGE_SUPPORT
    else if(XGE_NODE == vty->node || XGE_MULTI_NODE == vty->node){
        port_id = vty->env.xge_port_id;
        port_type = PORT_TYPE_XGE;                                             
        Foreach(i, 0, SYS_UPLINK_PORT_MAX)                                     
        {                                                                      
            if (check_xgeport(port_id, trunk_info[i].pbmp))                    
            {                                                                  
                vty_out(vty, "Error: The port is already a member of an LACP group .%s",  VTY_NEWLINE);
                return CMD_SUCCESS;                                            
            }                                                                  
        } 
        set_xgeport_bit(port_id,pbmp);
        port_id += SYS_SW_GE_PORT_MAX;
    }
#endif
    else{
	SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out(vty, "  Error, lacp port is non-existent[%d]!%s", vty->node, VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    group_type = get_group_port_type(trunk_info, tid-1);    //Getting the Port type available in Trunk
    if (group_type != PORT_TYPE_NONE && group_type != port_type) {             
        vty_out(vty, " Error: Only Ports with Matching speed can be grouped together.%s", VTY_NEWLINE);
        return CMD_SUCCESS;                                                    
    }                                                                            
    //Assigning trunk group based admin key.                                   
    para_type  = LACP_PORT_KEY;                                                
    para_value = tid;                                                          
    rv = sw_bsp_lacp_port_para_set(para_type,para_value,port_id);              
    if(CMD_SUCCESS != rv){                                                     
        if(SW_E_TRUNK_MODE_NO_MATCH == rv)                                     
            vty_out(vty, "  Error, link-aggregation mode does not match rv=%d.%s",rv,  VTY_NEWLINE);
        else                                                                   
            vty_out(vty, "  Error, Set LACP port parameter fails ,rv=%d!%s",rv, VTY_NEWLINE);
        return CMD_SUCCESS;                                                    
    }                                                                          
                                                                                
    //Adding the port to the Trunk group.
    rv = sw_bsp_lacp_port_add2group(tid, pbmp);
    if(CMD_SUCCESS != rv){
	SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out(vty, "  Error, lacp group port adding fails[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}
DEFUN (vty_sw_port_add_lacp_group_range,
    vty_sw_port_add_lacp_group_range_cmd,   
    "port lacp group <1-6>",
    "Set port configuration\n"
    "Link-aggregation lacp managment\n"
    "Lacp group\n"
    "Spcified group id\n")
    
{
    int port_id = 0;
    if(GE_MULTI_NODE == vty->node){
        for(port_id = vty->env.ge_id_s; port_id <= vty->env.ge_id_e; port_id++){
             vty->env.ge_port_id = port_id;
            vty_sw_port_add_lacp_group(self, vty, argc, argv);
        }
    }
    #ifdef XGE_SUPPORT
    else if(XGE_MULTI_NODE == vty->node){
        for(port_id = vty->env.xge_id_s; port_id <= vty->env.xge_id_e; port_id++){
             vty->env.xge_port_id = port_id;
             vty_sw_port_add_lacp_group(self, vty, argc, argv);
        }    
    }
    #endif
    return CMD_SUCCESS;

}
DEFUN(no_vty_sw_port_lacp_group,
    no_vty_sw_port_lacp_group_cmd,   
    "no port lacp group <1-6>",
    "Negate a command or set it to its defaults\n"
    "Set port configuration\n"
    "Link-aggregation lacp managment\n"
    "Trunk group\n"
    "Spcified group id\n")
{
    int tid;
    int rv;
    u32_t port_id = vty->env.interface_id;
    oltport pbmp;

    tid = atoi(argv[0]);

    clear_oltport(pbmp);
    if(GE_NODE == vty->node || GE_MULTI_NODE == vty->node){
        port_id = vty->env.ge_port_id;
        set_geport_bit(port_id,pbmp);
    }
#ifdef XGE_SUPPORT
    else if(XGE_NODE == vty->node || XGE_MULTI_NODE == vty->node){
        port_id = vty->env.xge_port_id;
        set_xgeport_bit(port_id,pbmp);
    }
#endif
    else{
	SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out(vty, "  Error, lacp port is non-existent[%d]!%s", vty->node, VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    rv = sw_bsp_lacp_port_remove(tid, pbmp);
    if(CMD_SUCCESS != rv){
	if (rv == SW_LAST_PORT_IN_TRUNK){
		SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty, " Error, LACP Trunk can not be empty without port. Try removing the Trunk [%d]!%s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out(vty, "  Error, lacp group port removing fails[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}

DEFUN (no_vty_sw_port_lacp_group_range,
    no_vty_sw_port_lacp_group_range_cmd,  
    "no port lacp group <1-6>",
    "Negate a command or set it to its defaults\n"
    "Set port configuration\n"
    "Link-aggregation lacp managment\n"
    "Trunk group\n"
    "Spcified group id\n")
{
    int port_id = 0;
    if(GE_MULTI_NODE == vty->node){
        for(port_id = vty->env.ge_id_s; port_id <= vty->env.ge_id_e; port_id++){
             vty->env.ge_port_id = port_id;
            no_vty_sw_port_lacp_group(self, vty, argc, argv);
        }
    }
    #ifdef XGE_SUPPORT
    else if(XGE_MULTI_NODE == vty->node){
        for(port_id = vty->env.xge_id_s; port_id <= vty->env.xge_id_e; port_id++){
             vty->env.xge_port_id = port_id;
             no_vty_sw_port_lacp_group(self, vty, argc, argv);
        }    
    }
    #endif
    return CMD_SUCCESS;

}

DEFUN(vty_trunk_mode_set, 
    vty_trunk_mode_set_cmd,
    "link-aggregation mode (manual | lacp) ",
    "System trunk managment\n"
    "link-aggregation mode\n"
    "Manual mode \n"
    "Lacp mode (This mode clears the configuration of manual mode.)\n")
{
   
    int rv;
    LINK_AGGREGATION_MODE mode;
    
    if(!strcmp("manual", argv[0])){
        mode = LINK_AGGREGATION_MODE_MANUAL;
    }else{
        mode = LINK_AGGREGATION_MODE_LACP;
    }
    rv = sw_bsp_link_aggregation_mode_set(mode);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error, Set link-aggregation mode fails!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    
    return CMD_SUCCESS;
}

DEFUN(vty_trunk_mode_show, 
    vty_trunk_mode_show_cmd,
    "show link-aggregation mode ",
    "Show running system information\n"
    "System trunk managment\n"
    "link-aggregation mode\n")
{
    int rv;
    link_aggregation_msg link_aggr;

    rv = sw_bsp_link_aggregation_mode_get(&link_aggr);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error, Show link-aggregation mode fails!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    vty_out(vty, "  link-aggregation mode : %s %s", (link_aggr.mode==LINK_AGGREGATION_MODE_LACP?"LACP":"Manual") ,VTY_NEWLINE);
    
    return CMD_SUCCESS;

}

DEFUN(vty_lacp_port_info_show, 
    vty_lacp_port_info_show_cmd,
    "show port lacp-info",
    "Show running system information\n"
    "port\n"
    "Lacp Information\n")
{
    int rv;
    int shmid;
    void *shm = NULL;
    lacp_port_info *lacp_info = NULL;
    int i;
    int port_id=0;

    if(GE_NODE == vty->node || GE_MULTI_NODE == vty->node){
      port_id = vty->env.ge_port_id;      
    }
#ifdef XGE_SUPPORT
    else if(XGE_NODE == vty->node || XGE_MULTI_NODE == vty->node){
      port_id = vty->env.xge_port_id + SYS_SW_GE_PORT_MAX;
    }
#endif
    else{
      SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
      vty_out(vty, "  Error, lacp port is non-existent[%d]!%s", vty->node, VTY_NEWLINE);
      return CMD_SUCCESS;
    }
    //print_debug("prot_id = %d",port_id);
    
    lacp_info = (lacp_port_info *)get_share_memory(&shmid, (key_t)KEY_SW_LACP_INFO_GET_BY_PORT, sizeof(lacp_port_info));
    memset(lacp_info, 0x0, sizeof(lacp_port_info));

    rv = sw_bsp_lacp_port_info_get(port_id);
    if(CMD_SUCCESS != rv){
	SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out(vty, "  Error, Show LACP port information fails!%s", VTY_NEWLINE);
        share_memory_remove(lacp_info);
        share_memory_delete(shmid);
        return CMD_SUCCESS;
    }

    if(!lacp_info){
	SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out(vty, "  Error, Show LACP port information fails!%s", VTY_NEWLINE);
        share_memory_remove(lacp_info);
        share_memory_delete(shmid);
        return CMD_SUCCESS;
    }
    
    SW_CHECK_MULTI_NODE_PORT_NUMBER_SHOW(vty->node);
    vty_print_separator(vty);
    if(!lacp_info->group_id)   
        vty_out(vty, "  Group ID: - %s",VTY_NEWLINE);
    else
        vty_out(vty, "  Group ID: %d %s",lacp_info->group_id,VTY_NEWLINE);
    
    vty_print_separator(vty);
    vty_out(vty, "  Actor   : %s",VTY_NEWLINE);
    vty_out(vty, "   System priority: %d %s",lacp_info->actor.system_priority,VTY_NEWLINE);
    vty_out(vty, "   MAC: %02x:%02x:%02x:%02x:%02x:%02x %s"
                                ,lacp_info->actor.addr[0]
                                ,lacp_info->actor.addr[1]
                                ,lacp_info->actor.addr[2]
                                ,lacp_info->actor.addr[3]
                                ,lacp_info->actor.addr[4]
                                ,lacp_info->actor.addr[5]
                                ,VTY_NEWLINE);
    vty_out(vty, "   Key : %d %s",lacp_info->actor.key,VTY_NEWLINE);
    vty_out(vty, "   Port priority : %d %s",lacp_info->actor.port_priority,VTY_NEWLINE);
    
    vty_out(vty, "  Partner : %s",VTY_NEWLINE);
    vty_out(vty, "   System priority: %d %s",lacp_info->partner.system_priority,VTY_NEWLINE);
    vty_out(vty, "   MAC: %02x:%02x:%02x:%02x:%02x:%02x %s"
                                ,lacp_info->partner.addr[0]
                                ,lacp_info->partner.addr[1]
                                ,lacp_info->partner.addr[2]
                                ,lacp_info->partner.addr[3]
                                ,lacp_info->partner.addr[4]
                                ,lacp_info->partner.addr[5]
                                ,VTY_NEWLINE);
    vty_out(vty, "   Key : %d %s",lacp_info->partner.key,VTY_NEWLINE);
    vty_out(vty, "   Port priority : %d %s",lacp_info->partner.port_priority,VTY_NEWLINE);

    vty_print_separator(vty);
 
    

    
    share_memory_remove(lacp_info);
    share_memory_delete(shmid);
    return CMD_SUCCESS;

}

DEFUN(vty_lacp_port_info_show_range,
    vty_lacp_port_info_show_range_cmd,
    "show port lacp-info",
    "Show running system information\n"
    "port\n"
    "Lacp Information\n")
{
    int port = 0;

    if (vty->node == GE_MULTI_NODE) {
    for (port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++) {
	vty->env.ge_port_id = port;
	vty_lacp_port_info_show(self, vty, argc, argv);
	}
    }
#ifdef XGE_SUPPORT
    else if(vty->node == XGE_MULTI_NODE) {
    for (port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++) {
	vty->env.xge_port_id = port;
	vty_lacp_port_info_show(self, vty, argc, argv);
	}
    }
#endif
   else{
	vty_out(vty, "  Error: invalid node for port range config!%s", VTY_NEWLINE);
		return CMD_WARNING;
    }

	return CMD_SUCCESS;

}


DEFUN(vty_lacp_trunk_info_show, 
    vty_lacp_trunk_info_show_cmd,
    "show lacp interface all",
    "Show running system information\n"
    "trunk\n"
    "Lacp interface Information\n")
{
  int i, j, shmid, shmid_1, id, phy_port_id, link_state, port_state, partner_state, sw_port, rv, is_port_present = 0;
  char partner_mac_str[50] = {0};
  void *shm = NULL;
  int partner_key = 0;
  int actor_key = 0;
  u8_t zero_addr[6] = {0};

  lacp_cfg_info_t *lacp_info = NULL;
  lacp_port_info *port_info = NULL;
  lacp_port_info p_info[SYS_UPLINK_PORT_MAX] = { 0 };
  lacp_group_info_t trunk_info[SYS_UPLINK_PORT_MAX] = { 0 };
  link_aggregation_msg link_aggr;
  sw_port_config_msg msg;
  sw_port_attr *attr = NULL;

  rv = sw_bsp_link_aggregation_mode_get (&link_aggr);
  if (CMD_SUCCESS != rv)
    {
      vty_out (vty, "Error, Fetch link-aggregation mode fails!%s",VTY_NEWLINE);
      return CMD_SUCCESS;
    }

  if (link_aggr.mode != LINK_AGGREGATION_MODE_LACP)
    {
      vty_out (vty, "Link-Aggregation mode: MANUAL %s", VTY_NEWLINE);
      return CMD_SUCCESS;
    }

  lacp_info = (lacp_cfg_info_t *) get_share_memory (&shmid,(key_t) KEY_SW_LACP_CFG_GET_ALL,sizeof (lacp_cfg_info_t));
  memset (lacp_info, 0x0, sizeof (lacp_cfg_info_t));

  rv = sw_bsp_lacp_info_get_all ();
  if (CMD_SUCCESS != rv)
    {
      vty_out (vty, "  Error, Show LACP information fails!%s", VTY_NEWLINE);
      share_memory_remove (lacp_info);
      share_memory_delete (shmid);
      return CMD_SUCCESS;
    }

  
  vty_out (vty, "  Lacp System-ID   : 0x%x:%02x%02x%02x%02x%02x%02x %s",
	   lacp_info->sys_priority, lacp_info->sys_mac[0],
	   lacp_info->sys_mac[1], lacp_info->sys_mac[2],
	   lacp_info->sys_mac[3], lacp_info->sys_mac[4],
	   lacp_info->sys_mac[5], VTY_NEWLINE);
  vty_print_separator (vty);


  rv = sw_bsp_lacp_get_group_info_all(trunk_info);
  if (CMD_SUCCESS != rv)
    {
      share_memory_remove (lacp_info);
      share_memory_delete (shmid);
      vty_out (vty, "  Error, Get lacp group info fails!%s", VTY_NEWLINE);
      return CMD_SUCCESS;
    }

  port_info =(lacp_port_info *)get_share_memory(&shmid_1,(key_t)KEY_SW_LACP_INFO_GET_ALL,sizeof(lacp_port_info)*SYS_UPLINK_PORT_MAX);
  memset (port_info, 0x0, sizeof (lacp_port_info) * SYS_UPLINK_PORT_MAX);

  rv = sw_bsp_lacp_port_info_get_all ();
  if (CMD_SUCCESS != rv)
    {
      share_memory_remove (lacp_info);
      share_memory_delete (shmid);
      share_memory_remove (port_info);
      share_memory_delete (shmid_1);
      return CMD_SUCCESS;
    }

  if (!port_info)
    {
      vty_out (vty, "  Error, Show LACP port information fails!%s",
	       VTY_NEWLINE);
      share_memory_remove (lacp_info);
      share_memory_delete (shmid);
      share_memory_remove (port_info);
      share_memory_delete (shmid_1);
      return CMD_SUCCESS;
    }

  memcpy (p_info, port_info, sizeof (lacp_port_info) * SYS_UPLINK_PORT_MAX);


  Foreach (i, 0, SYS_UPLINK_PORT_MAX)
  {
    phy_port_id = 0;
    sw_port = 0;
    if (trunk_info[i].index)
    {
            int trunk_partner_state = 0;                                       
            int trunk_link_state = 0; 
            vty_out (vty, " Lacp-Group ID : %d  %s", trunk_info[i].index,VTY_NEWLINE);
            vty_out (vty, " Load-Balance  : %s  %s", trunk_psc_str[trunk_info[i].psc - 1],VTY_NEWLINE);
            vty_out (vty, "%s",VTY_NEWLINE);
            vty_out (vty, "  %s %22s %20s %18s %20s %21s %s", "Port", "Port-Status","Link-Status", "Key", "Priority", 
                "Partner-Learned",VTY_NEWLINE);
	        vty_print_separator (vty);
            ForeachGeId (id)
            {
	            if (check_geport (id, trunk_info[i].pbmp))
	            {
                   phy_port_id = if_panel_to_sw(id+SYS_PON_PORT_MAX);
                   rv = sw_bsp_lacp_get_port_attr(phy_port_id, &msg);
                   partner_key = p_info[id - 1].partner.key;
                   actor_key = p_info[id - 1].actor.key;

                   if(rv){
                        vty_out(vty, " Error, %s IPC error! Please check.(%d) %s", "get port state", rv, VTY_NEWLINE);
                        share_memory_remove (lacp_info);
                        share_memory_delete (shmid);
                        share_memory_remove (port_info);
                        share_memory_delete (shmid_1);
                        return CMD_SUCCESS;
                   }
                   attr = (sw_port_attr *)msg.msg; 
                   sw_port = if_sw_to_panel(phy_port_id);
                   print_debug("phy_port_id %d port_status %d link_status %d sw_port %d",phy_port_id,attr[sw_port].state,attr[sw_port].link_status,sw_port);
                   if(memcmp(p_info[id-1].partner.addr, zero_addr, 6) != 0)
                    {
                      partner_state = 1;
                      link_state = attr[sw_port].link_status ? 1 : 0;
                      port_state = attr[sw_port].state ? 1 : 0;
                      if(link_state)                                           
                            ++trunk_link_state;                                
                      ++trunk_partner_state;

                      memset (partner_mac_str, 0, sizeof (partner_mac_str));
                      snprintf (partner_mac_str, sizeof (partner_mac_str),
                            "%02x:%02x:%02x:%02x:%02x:%02x", p_info[id - 1].partner.addr[0],
                            p_info[id - 1].partner.addr[1], p_info[id - 1].partner.addr[2],
                            p_info[id - 1].partner.addr[3], p_info[id - 1].partner.addr[4],
                            p_info[id - 1].partner.addr[5]);
                    }
                else
                    {
                      partner_state = 0;
                      link_state = attr[sw_port].link_status ? 1 : 0;
                      port_state = attr[sw_port].state ? 1 : 0;
                      if(link_state)                                           
                            ++trunk_link_state; 

                    }
                    is_port_present = 1;
                      vty_out (vty, "  GE%d %20s %20s %20u %20u %20s %s", id, 
                           attr[sw_port].state ? "ENABLE" : "DISABLE" ,
                           attr[sw_port].link_status ? "UP" : "DOWN", 
                           lacp_info->port_info[id - 1].admin_key,
                           lacp_info->port_info[id - 1].port_priority, 
			   partner_state ? partner_mac_str : "NOT LEARNED",
                           VTY_NEWLINE);
	            }
	        }
           
#ifdef XGE_SUPPORT	    
	        ForeachXGeId (id)
	        {
	            if (check_xgeport (id, trunk_info[i].pbmp))
	            {
                     phy_port_id = if_panel_to_sw(id+SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX);
                     print_debug("phy_port_id %d",phy_port_id);
                     rv = sw_bsp_lacp_get_port_attr(phy_port_id, &msg);
                     partner_key = p_info[id - 1 + SYS_SW_GE_PORT_MAX].partner.key;                    
                     actor_key = p_info[id - 1 + SYS_SW_GE_PORT_MAX].actor.key;
                     if(rv){
                        vty_out(vty, " Error, %s IPC error! Please check.(%d) %s", "get port state", rv, VTY_NEWLINE);
                        share_memory_remove (lacp_info);
                        share_memory_delete (shmid);
                        share_memory_remove (port_info);
                        share_memory_delete (shmid_1);
                        return CMD_SUCCESS;
                     }
                     attr = (sw_port_attr *)msg.msg; 
                   sw_port = if_sw_to_panel(phy_port_id);
print_debug("phy_port_id %d port_status %d link_status %d sw_port %d",phy_port_id,attr[sw_port].state,attr[sw_port].link_status,sw_port);

                     if(memcmp(p_info[id-1+SYS_SW_GE_PORT_MAX].partner.addr, zero_addr, 6) != 0)
                            {
                              partner_state = 1;
                              link_state = attr[sw_port].link_status ? 1 : 0;
                              port_state = attr[sw_port].state ? 1 : 0;
                              if(link_state)                                   
                                    ++trunk_link_state;                        
                              ++trunk_partner_state;

                              memset (partner_mac_str, 0, sizeof (partner_mac_str));
                              snprintf (partner_mac_str, sizeof (partner_mac_str),
                                    "%02x:%02x:%02x:%02x:%02x:%02x",
                                    p_info[id - 1 + SYS_SW_GE_PORT_MAX].partner.addr[0],
                                    p_info[id - 1 + SYS_SW_GE_PORT_MAX].partner.addr[1],
                                    p_info[id - 1 + SYS_SW_GE_PORT_MAX].partner.addr[2],
                                    p_info[id - 1 + SYS_SW_GE_PORT_MAX].partner.addr[3],
                                    p_info[id - 1 + SYS_SW_GE_PORT_MAX].partner.addr[4],
                                    p_info[id - 1 + SYS_SW_GE_PORT_MAX].partner.addr[5]);
                            }
                      else
                            {
                              partner_state = 0;
                              link_state = attr[sw_port].link_status ? 1 : 0;
                              port_state = attr[sw_port].state ? 1 : 0;
                              if(link_state)                                   
                                    ++trunk_link_state; 

                            }
                            is_port_present = 1;
                              vty_out (vty, " XGE%d %20s %20s %20u %20u %20s %s", id, 
                                   attr[sw_port].state ? "ENABLE" : "DISABLE" ,
                                   attr[sw_port].link_status ? "UP" : "DOWN", 
                                   lacp_info->port_info[id - 1 + SYS_SW_GE_PORT_MAX].admin_key,
                                   lacp_info->port_info[id - 1 + SYS_SW_GE_PORT_MAX].port_priority,
                                   partner_state ? partner_mac_str : "NOT LEARNED",
				   VTY_NEWLINE);
	            }
	        }

#endif
       //print_debug("phy_port_id %d port_status %d link_status %d sw_port %d",phy_port_id,attr[sw_port].state,attr[sw_port].link_status,sw_port); This print_debug causes the crash as attr datastructure is not loaded from core as it skips due to no port mapping.
            vty_out (vty, "%s",VTY_NEWLINE);
            vty_out (vty, "------------------------------------------------------------------------ %s",VTY_NEWLINE);
            if(!is_port_present){                                              
                vty_out (vty, "| Channel Group id UP , No Ports mapped with LACP channel group        |%s",VTY_NEWLINE);
            }                                                                  
            else if(trunk_info[i].group_state != 0){                           
                vty_out (vty, "| Channel Group id Down , Links from different group can't be aggregated  |%s",VTY_NEWLINE);
            }                                                                  
            else if(trunk_partner_state){                                      
                if(trunk_link_state){                                          
                    vty_out (vty, "| Channel Group id UP , LACP Protocol packet exchange is successfull   |%s",VTY_NEWLINE);
                }else{                                                         
                    vty_out (vty, "| Channel Group is DOWN , LACP Protocol packet exchange is failed|%s",VTY_NEWLINE);
                }                                                              
            }else if(!trunk_partner_state){                                    
                if(trunk_link_state){                                          
                    vty_out (vty, "| Channel Group is UP , LACP Protocol packet exchange is failed        |%s",VTY_NEWLINE);
                }else if(!trunk_link_state){                                   
                    vty_out (vty, "| Channel Group is DOWN , LACP Protocol packet exchange is failed      |%s",VTY_NEWLINE); 
                }                                                              
            }             
	    vty_out (vty, "------------------------------------------------------------------------ %s",VTY_NEWLINE);

	        vty_print_separator (vty);
      }
  }

  share_memory_remove (port_info);
  share_memory_delete (shmid_1);
  share_memory_remove (lacp_info);
  share_memory_delete (shmid);

  return CMD_SUCCESS;
}

int switch_lacp_config_write(struct vty* vty)
{
    int i,j, shmid;
    int rv;
    unsigned int tid;
    u32_t port_id, ge_port, xge_port;
    oltport pbmp;
    link_aggregation_msg link_aggr;
    void *shm = NULL;
    lacp_cfg_info_t *lacp_info = NULL;
    lacp_cfg_info_t info;
    lacp_port_info  *port_info = NULL;
    lacp_port_info  p_info[SYS_UPLINK_PORT_MAX] = {0};
    lacp_group_info_t group_info[SYS_UPLINK_PORT_MAX] = {0};
    
    vty_out(vty, "! %s", VTY_NEWLINE);
    vty_out(vty, "![Link Aggregation-lacp configuration] %s", VTY_NEWLINE);
    vty_out(vty, "! %s", VTY_NEWLINE);

    rv = sw_bsp_link_aggregation_mode_get(&link_aggr);
    if(CMD_SUCCESS != rv){
       vty_out(vty, "  Error, Show link-aggregation mode fails!%s", VTY_NEWLINE);
       return CMD_SUCCESS;
    }

    if(link_aggr.mode==LINK_AGGREGATION_MODE_LACP)
        vty_out(vty, "link-aggregation mode lacp %s",VTY_NEWLINE);
    else
    {
        vty_out(vty, "link-aggregation mode manual  %s",VTY_NEWLINE);
	return CMD_SUCCESS;
    }
        

    lacp_info = (lacp_cfg_info_t *)get_share_memory(&shmid, (key_t)KEY_SW_LACP_CFG_GET_ALL, sizeof(lacp_cfg_info_t));
    memset(lacp_info, 0x0, sizeof(lacp_cfg_info_t));

    rv = sw_bsp_lacp_info_get_all();
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error, Show LACP information fails!%s", VTY_NEWLINE);
        share_memory_remove(lacp_info);
        share_memory_delete(shmid);
        return CMD_SUCCESS;
    }
    if(Default_system_priority != lacp_info->sys_priority)
        vty_out(vty, "lacp system-priority %u %s", lacp_info->sys_priority  ,VTY_NEWLINE);

    
    memcpy(&info,lacp_info,sizeof(lacp_cfg_info_t));
     
    share_memory_remove(lacp_info);
    share_memory_delete(shmid);


    rv = sw_bsp_lacp_get_group_info_all(group_info);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error, Get lacp group info fails!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    Foreach(i, 0, SYS_UPLINK_PORT_MAX)
    {   
        if(0 != group_info[i].index){
            if(LACP_STATIC_ACTIVE == group_info[i].group_mode)
                vty_out(vty, "lacp group %d psc %d active  %s",group_info[i].index,group_info[i].psc,VTY_NEWLINE);
            else
                vty_out(vty, "lacp group %d psc %d passive  %s",group_info[i].index,group_info[i].psc,VTY_NEWLINE); 
        }
    }
    
    port_info = (lacp_port_info *)get_share_memory(&shmid, (key_t)KEY_SW_LACP_INFO_GET_ALL, sizeof(lacp_port_info)*SYS_UPLINK_PORT_MAX);
    memset(port_info, 0x0, sizeof(lacp_port_info)*SYS_UPLINK_PORT_MAX);

    rv = sw_bsp_lacp_port_info_get_all();
    if(CMD_SUCCESS != rv){
        //vty_out(vty, "  Error, Show LACP port information fails!%s", VTY_NEWLINE);
        share_memory_remove(port_info);
        share_memory_delete(shmid);
        return CMD_SUCCESS;
    }

    if(!port_info){
        //vty_out(vty, "  Error, Show LACP port information fails!%s", VTY_NEWLINE);
        share_memory_remove(port_info);
        share_memory_delete(shmid);
        return CMD_SUCCESS;
    }


    

    memcpy(p_info,port_info,sizeof(lacp_port_info)*SYS_UPLINK_PORT_MAX);
   
    Foreach(i, 0, SYS_UPLINK_PORT_MAX)
    {   
        if((info.port_info[i].port_priority != Default_port_priority) ||
            (info.port_info[i].admin_key != Default_key) ||
            (info.port_info[i].port_timeout != LACP_TIMEOUT_LONG)||
            (p_info[i].group_id != 0)){
            
            if(i<SYS_SW_GE_PORT_MAX)
                vty_out(vty, "interface ge 0/%d %s", i+1, VTY_NEWLINE);
            else
                vty_out(vty, "interface xge 0/%d %s", i+1-SYS_SW_GE_PORT_MAX, VTY_NEWLINE);

            if(p_info[i].group_id != 0)
                vty_out(vty, " port lacp group %d %s", p_info[i].group_id , VTY_NEWLINE);

            if(info.port_info[i].port_priority != Default_port_priority)
                vty_out(vty, " lacp port-priority %d %s", info.port_info[i].port_priority , VTY_NEWLINE);

            if(info.port_info[i].admin_key != Default_key)
                vty_out(vty, " lacp admin-key %d %s", info.port_info[i].admin_key , VTY_NEWLINE);

            if(info.port_info[i].port_timeout != LACP_TIMEOUT_LONG)
                vty_out(vty, " lacp timeout short %s",  VTY_NEWLINE);
            
            vty_out(vty, "exit %s",VTY_NEWLINE);
        }
    }



    
    share_memory_remove(port_info);
    share_memory_delete(shmid);



    vty_out(vty, "! %s", VTY_NEWLINE);

}







void switch_link_aggregation_lacp_vty_init()
{

	install_element (CONFIG_NODE, &vty_lacp_sys_priority_set_cmd);
	install_element (CONFIG_NODE, &vty_lacp_sys_priority_get_cmd);
	install_element (GE_NODE, &vty_lacp_port_info_set_cmd);
	install_element (GE_MULTI_NODE, &vty_lacp_port_info_set_range_cmd);
	install_element (GE_NODE, &vty_lacp_port_info_timeout_set_cmd);
	install_element (GE_MULTI_NODE, &vty_lacp_port_info_timeout_set_range_cmd);
#ifdef XGE_SUPPORT
	install_element (XGE_NODE, &vty_lacp_port_info_set_cmd);
	install_element (XGE_MULTI_NODE, &vty_lacp_port_info_set_range_cmd);
	install_element (XGE_NODE, &vty_lacp_port_info_timeout_set_cmd);
	install_element (XGE_MULTI_NODE, &vty_lacp_port_info_timeout_set_range_cmd);
	install_element (XGE_NODE, &vty_sw_port_add_lacp_group_cmd);
	install_element (XGE_MULTI_NODE, &vty_sw_port_add_lacp_group_range_cmd);
	install_element (XGE_NODE, &no_vty_sw_port_lacp_group_cmd);
	install_element (XGE_MULTI_NODE, &no_vty_sw_port_lacp_group_range_cmd);
	install_element (XGE_NODE, &vty_lacp_port_info_show_cmd);
	install_element (XGE_MULTI_NODE, &vty_lacp_port_info_show_range_cmd);
#endif
	install_element (CONFIG_NODE, &vty_lacp_info_show_cmd);
	install_element (CONFIG_NODE, &vty_lacp_group_cmd);
	install_element (CONFIG_NODE, &vty_lacp_group_delete_cmd);
	install_element (CONFIG_NODE, &vty_lacp_trunk_info_show_cmd);

	install_element (GE_NODE, &vty_sw_port_add_lacp_group_cmd);
	install_element (GE_MULTI_NODE, &vty_sw_port_add_lacp_group_range_cmd);
	install_element (GE_NODE, &no_vty_sw_port_lacp_group_cmd);
	install_element (GE_MULTI_NODE, &no_vty_sw_port_lacp_group_range_cmd);

	install_element (CONFIG_NODE, &vty_trunk_mode_set_cmd);
	install_element (CONFIG_NODE, &vty_trunk_mode_show_cmd);


	install_element (GE_NODE, &vty_lacp_port_info_show_cmd);
	install_element (GE_MULTI_NODE, &vty_lacp_port_info_show_range_cmd);

	//Added by sriram@2023/4/25
	install_element (COMMON_NODE, &vty_lacp_info_show_cmd);
	install_element (COMMON_NODE, &vty_trunk_mode_show_cmd);
	install_element (COMMON_NODE, &vty_lacp_port_info_show_cmd);
	install_element (COMMON_NODE, &vty_lacp_trunk_info_show_cmd);



	return;
}


