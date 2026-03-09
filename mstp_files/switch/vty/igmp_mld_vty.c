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
#include <igmp_conf.h>
#include <igmp_prt.h>
#include <igmp_ip.h>
#include <err.h>


#include <switch_cmd.h>
#include <switch_err.h>
#include <vty_switch_err.h>
#include <switch.h>

#include <sw_igmp.h>
#include <ts_cli_parsing.h>

#include <sw_bound.h>
#include <utility.h>



igmp_vlan_config_info g_igmp_mld_mcastvlan_config;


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




#define IGMP_BTV_CMD
DEFUN (  vty_interface_btv_node,
    vty_interface_btv_node_cmd,
    "btv",
    BTV_CONFIG_STR)
{
    int rv = 0;
   
    vty->node = CONFIG_BTV_NODE;
    
    return CMD_SUCCESS;
}

DEFUN (igmp_control,
    igmp_control_cmd,
    "igmp (enable|disable)",
    CMD_IGMP_CONFIG_STR
    "Enable\n"
    "Disable\n")
{
    bool ctrl_flag;
    int rv = IPC_OK;

    if(!strcmp(argv[0], "enable")){
        ctrl_flag = TRUE;
    }else{
        ctrl_flag = FALSE;
    }
    
    rv = bsp_btv_igmp_ctrl_set(ctrl_flag);
    if(rv){
        vty_out(vty, "  Error, Configuring fails[%d].%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    /*cancel by sammy@2019/1/28
    if(!strcmp(argv[0], "enable")){
        vty_out (vty, "  Configuration succeeded, IGMP status is %s.%s", "Enable", VTY_NEWLINE);
    }else{
        vty_out (vty, "  Configuration succeeded, IGMP status is %s.%s", "Disable", VTY_NEWLINE);
    }
    */
    return CMD_SUCCESS;
}

   


DEFUN (vty_interface_mcast_vlan,
    vty_interface_mcast_vlan_cmd,
    "igmp multicast-vlan "CMD_IGMP_MVLAN_ID,
    CMD_IGMP_CONFIG_STR
    CMD_MCAST_VLAN_INF
    IGMP_MVLAN_ID_STR)
{
    int rv = 0;
    vlan_t vlan_id = 0;

    vlan_id = atoi(argv[0]);
    /*
    rv = sw_bsp_create_vlan(vlan_id);
    if(rv != CMD_SUCCESS){
        SW_VTY_CHECK_VLAN_RV(rv,vlan_id, 0);
        return CMD_SUCCESS;
    }
   
    
    
    memset(&g_igmp_mld_mcastvlan_config, 0x00, sizeof(igmp_vlan_config_info));
    
    g_igmp_mld_mcastvlan_config.igmp_vlan_id = vlan_id;

    printf("Debug,  igmp_vlan_id = %d   \r\n",g_igmp_mld_mcastvlan_config.igmp_vlan_id);
    
    rv = bsp_igmp_global_config_get_by_vlan_id(&g_igmp_mld_mcastvlan_config);
    if(rv != CMD_SUCCESS){
        vty_out(vty, "  Error, Configuring Multi-Vlan fails[%d].%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    }
     */
    rv = bsp_igmp_global_mvlan_config_creat(vlan_id);
    if(IPC_OK != rv){
        vty_out(vty, "  Error, Configuring Multi-Vlan fails[%d].%s", rv, VTY_NEWLINE);
    }
    
    vty->node = VLAN_MCAST_NODE;
    vty->env.mcast_vlan_id = vlan_id;
    
    return CMD_SUCCESS;
}

DEFUN (vty_interface_no_mcast_vlan,
    vty_interface_no_mcast_vlan_cmd,
    "no igmp multicast-vlan "CMD_IGMP_MVLAN_ID,
	CMD_NO_STR
    CMD_IGMP_CONFIG_STR
    CMD_MCAST_VLAN_INF
    IGMP_MVLAN_ID_STR)
{
    int rv = 0;
    vlan_t vlan_id = 0;
    igmp_mld_msg msg;
    unsigned int msg_len = sizeof(igmp_mld_msg);

    vlan_id = atoi(argv[0]);

    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;

    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, Multicast VLAN not created.%s", VTY_NEWLINE);
        else
            vty_out(vty, "  Error, IGMP Muticast VLAN delete  fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
	
    rv = bsp_igmp_global_mvlan_config_delete(vlan_id);
    if(IPC_OK != rv){
        vty_out(vty, "  Error, Configuring Multi-Vlan fails[%d].%s", rv, VTY_NEWLINE);
    }	
}

#if 0
DEFUN(show_igmp_groupaddr_information,
    show_igmp_groupaddr_information_cmd,
    "show igmp-group info",
    SHOW_STR
    CMD_IGMP_CONFIG_STR
    "IGMP user information\n")
{
    unsigned short   vlan_id = 0;
    igmp_interface_t *ifp = NULL;
    igmp_group_t*   igmpi_groups= NULL;
    igmp_rep_t * member = NULL;
    struct in_addr addr;
    int addr_t;
    
    igmp_mld_msg igmp_mld_msg;

    //PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(argv[0], &addr_t, addr_t)
    vlan_id = vty->env.mcast_vlan_id = vlan_id;
    vty_out(vty, "   vlan_id = %d %s",vlan_id, VTY_NEWLINE);
    //addr.s_addr = addr_t;
    //printf("ip:0x%x\n", addr.s_addr);
    
    memcpy((void *)&igmp_mld_msg.msg_data, (void *)&vlan_id, sizeof(vlan_id));
    
    rv = bsp_igmp_groupaddr_information_get(&igmp_mld_msg);
    
    ifp = (igmp_interface_t *)igmprt_interface_lookup_by_vlan((igmp_router_t *)&router, vlan_id);
    if (NULL == ifp){
        vty_out(vty, "  No-interface creats.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }else{
        igmpi_groups = ifp->igmpi_groups;
        while(NULL != igmpi_groups){
            vty_out(vty, "  group-address: 0x%x.%s", igmpi_groups->igmpg_addr.s_addr, VTY_NEWLINE);
            vty_out(vty, "      user/ip   from: SLOT/PON:ONU%s", VTY_NEWLINE);
            member = igmpi_groups->igmpg_members;
            while(NULL != member){      
                vty_out(vty, "    %d.%d.%d.%d       1/%d:%d%s"
                        , (member->igmpr_addr.s_addr >> 24)&0xff
                        , (member->igmpr_addr.s_addr >> 16)&0xff
                        , (member->igmpr_addr.s_addr >> 8)&0xff
                        , (member->igmpr_addr.s_addr)&0xff
                        ,  switch_get_id_by_port(((member->igmpr_from>>16)&0xff) + 1)
                        , (member->igmpr_from >> 8)&0xff
                        , VTY_NEWLINE);
                member = member->igmpr_next;
            }
            igmpi_groups = igmpi_groups->igmpg_next;
        }
    }
    
    return CMD_SUCCESS;
}
#endif



//Vlan Node
DEFUN(igmp_vlan_groupaddr,
    igmp_vlan_groupaddr_cmd,
    "igmp channel "CMD_IGMP_CHANEL_ID" group A.B.C.D to A.B.C.D name WORD",
    CMD_IGMP_CONFIG_STR
    CMD_MULTICAST_CHANNEL_PROMPT
    "Channel Id\n"
    CMD_MULTICAST_GROUP_PROMPT
    CMD_MULTICAST_GROUP_START_IP_PROMPT
    CMD_TO_PROMPT
    CMD_MULTICAST_GROUP_END_IP_PROMPT
    CMD_MULTICAST_CHANNEL_NAME_PROMPT
    CMD_MULTICAST_CHANNEL_NAME_PROMPT)
{
    unsigned int   vlan_id = 0, index=0;
    unsigned int   channel_id = 0;
    unsigned long    start_ip_address, end_ip_address;
    igmp_groupaddr_vlan_config_info igmpaddr_p;
    int rv = IPC_OK;
    
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    
    //vlan_id = atoi(argv[0]);
    vlan_id = vty->env.mcast_vlan_id;
    //检测组播VLAN是否存在且配置了
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    //设置频道全局变量 
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    PARSE_ULONG_COMMAND_PARAMETER(argv[0], &channel_id, channel_id);
    
    
    PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(argv[1], start_ip_address, start_ip_address)
    PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(argv[2], end_ip_address, end_ip_address)
    
    //Judge the start IP address parameters whether legal or not
    if((MIN_IGMP_IP_ADDRESS > (start_ip_address&0xff000000))
        || (MAX_IGMP_IP_ADDRESS < start_ip_address))
    {
        vty_out(vty, "  Error, The start IP address is not multicast address.%s", VTY_NEWLINE);
        
        return CMD_SUCCESS;
    }
    
    //Judge the end IP address parameters whether legal or not
    if((MIN_IGMP_IP_ADDRESS > (end_ip_address&0xff000000))
        || (MAX_IGMP_IP_ADDRESS < end_ip_address))
    {
        vty_out(vty, "  Error, The end IP address is not multicast address.%s", VTY_NEWLINE);
        
        return CMD_SUCCESS;
    }

    if(end_ip_address<start_ip_address){
        vty_out(vty, "  Error, The start IP address should be equal or lesser than the end IP address.%s", VTY_NEWLINE);
        //vty_out(vty, "  Error, the parameter is illegal.%s", VTY_NEWLINE);
        
        return CMD_SUCCESS;
    }

    if(strlen(argv[3])>MAX_IGMP_NAME_LENGTH-1){
        vty_out(vty, "  Error, Length of name is too long and should be less than 32.%s", VTY_NEWLINE);
        
        return CMD_SUCCESS;
    }

    igmpaddr_p.igmp_groupadd_start_ip = start_ip_address;
    igmpaddr_p.igmp_groupadd_end_ip = end_ip_address;
    igmpaddr_p.igmp_groupadd_vlan_id = vlan_id;
    strncpy((char *)igmpaddr_p.igmp_groupaddr_name, argv[3], strlen(argv[3]));
    igmpaddr_p.igmp_preview_count = DEFAULT_PREVIEW_COUNT;
    igmpaddr_p.igmp_preview_single_time = DEFAULT_PREVIEW_SINGLE_TIME;
    igmpaddr_p.igmp_preview_total_time = DEFAULT_PREVIEW_TOLTAL_TIME;
    igmpaddr_p.igmp_preview_interval = DEFAULT_PREVIEW_INTERVAL;
    igmpaddr_p.igmp_preview_cycle = DEFAULT_PREVIEW_CYCLE;

    msg.channel_id = channel_id;
        
    memcpy((void *)&msg.msg_data, (void *)&igmpaddr_p, sizeof(igmp_groupaddr_vlan_config_info));
    rv = bsp_igmp_groupaddr_vlan_config_set(&msg);
    if(IPC_OK != rv){
        if(IGMP_GROUP_EXIST == rv)
            vty_out(vty, "  Error, The channel ID has already been used!%s", VTY_NEWLINE);
        else if(IGMP_GROUP_NAME_EXIST == rv)
            vty_out(vty, "  Error: The channel name has already been used!%s", VTY_NEWLINE); 
        else if(IGMP_GROUP_IP_EXIST == rv)
            vty_out(vty, "  Error: The channel IP has already been used!%s", VTY_NEWLINE); 
        else 
            vty_out(vty, "  Error, IGMP group addresses configuration fail.%s", VTY_NEWLINE); 
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}



DEFUN(no_igmp_vlan_groupaddr,
    no_igmp_vlan_groupaddr_cmd,
    "no igmp channel id "CMD_IGMP_CHANEL_ID,
    NO_STR
    CMD_IGMP_CONFIG_STR
    "Igmp channel\n"
    "Channel Id\n")
{   
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    int rv = IPC_OK;
    unsigned int   vlan_id = 0, channel_id = 0;
    
    //检测组播VLAN是否存在且配置了
    //vlan_id = atoi(argv[0]); 
    vlan_id = vty->env.mcast_vlan_id;
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    //释放频道配置全局变量
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    PARSE_ULONG_COMMAND_PARAMETER(argv[0], &channel_id, channel_id)

    msg.channel_id = channel_id;
    sprintf(msg.msg_data, "id,0");
    
    rv = bsp_igmp_groupaddr_vlan_config_clear(&msg);
    if(IPC_OK != rv){
        if(IGMP_GROUP_MVLAN_MISMATCH == rv)
            vty_out(vty, "  Error, The channel id is not under vlan id.%s", VTY_NEWLINE);
        else if(IGMP_GROUP_NO_EXIST == rv)
            vty_out(vty, "  Error, The channel id is not exist.%s", VTY_NEWLINE);
        else if(IGMP_CLEARING_ONU_EXIST == rv)
            vty_out(vty, "  Error: Please first delete group address under onu node.%s", VTY_NEWLINE);
        else
            vty_out(vty, "  Error: No IGMP groupaddr fail.%s", VTY_NEWLINE);

        return CMD_SUCCESS;
    }
    return CMD_SUCCESS;
}



DEFUN(no_igmp_vlan_groupaddr_by_name,
    no_igmp_vlan_groupaddr_by_name_cmd,
    "no igmp channel name NAME",
    NO_STR
    CMD_IGMP_CONFIG_STR
    "Igmp channel\n"
    CMD_MULTICAST_CHANNEL_NAME_PROMPT
    CMD_MULTICAST_CHANNEL_NAME_PROMPT)
{   
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    int rv = IPC_OK;
    unsigned int   vlan_id = 0, channel_id = 0;
   
    //检测组播VLAN是否存在且配置了
    //vlan_id = atoi(argv[0]); 
    vlan_id = vty->env.mcast_vlan_id;
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    //释放频道配置全局变量
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    sprintf(msg.msg_data, "name,%s,", argv[0]);            
    
    
    rv = bsp_igmp_groupaddr_vlan_config_clear(&msg);
    if(IPC_OK != rv){
        if(IGMP_GROUP_MVLAN_MISMATCH == rv)
            vty_out(vty, "  Error, The channel name is not under vlan id.%s", VTY_NEWLINE);
        else if(IGMP_GROUP_NO_EXIST == rv)
            vty_out(vty, "  Error, The channel name is not exist.%s", VTY_NEWLINE);
        else if(IGMP_CLEARING_ONU_EXIST == rv)
            vty_out(vty, "  Error: Please first delete group address under onu node.%s", VTY_NEWLINE);
        else
            vty_out(vty, "  Error: No IGMP groupaddr fail.%s", VTY_NEWLINE);

        return CMD_SUCCESS;
    }
    return CMD_SUCCESS;
}

    

    
DEFUN(no_igmp_vlan_groupaddr_by_mvlan_id,
    no_igmp_vlan_groupaddr_by_mvlan_id_cmd,
    "no igmp channel all",
    NO_STR
    CMD_IGMP_CONFIG_STR
    "Igmp group address\n"
    "All channel Id under this multicast-vlan\n")
{   
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    int rv = IPC_OK;
    unsigned int   vlan_id = 0, channel_id = 0;
   
    //检测组播VLAN是否存在且配置了
    //vlan_id = atoi(argv[0]); 
    vlan_id = vty->env.mcast_vlan_id;
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    //释放频道配置全局变量
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    rv = bsp_igmp_groupaddr_vlan_config_clear_by_mvlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_GROUP_MVLAN_MISMATCH == rv)
            vty_out(vty, "  Error, The channel id is not under vlan id.%s", VTY_NEWLINE);
        else if(IGMP_CLEARING_ONU_EXIST == rv)
            vty_out(vty, "  Error: Please first delete group address under onu node.%s", VTY_NEWLINE);
        else
            vty_out(vty, "  Error: No IGMP groupaddr fail.%s", VTY_NEWLINE);

        return CMD_SUCCESS;
    }
    return CMD_SUCCESS;
}



  
DEFUN(no_igmp_vlan_groupaddr_all,
    no_igmp_vlan_groupaddr_all_cmd,
    "no igmp channel all",
    NO_STR
    CMD_IGMP_CONFIG_STR
    "Igmp group address\n"
    "All channel Id\n")
{   
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    int rv = IPC_OK;
  
    //释放频道配置全局变量
    memset(&msg, 0x00, msg_len);
    if(CONFIG_BTV_NODE == vty->node){     
        rv = bsp_igmp_groupaddr_vlan_config_clear_all(&msg);
    }
    return CMD_SUCCESS;
}

DEFUN(igmp_mode_configure,
    igmp_mode_configure_cmd,
    "igmp mode (snooping | proxy | disable)",
    CMD_IGMP_CONFIG_STR
    "IGMP mode\n"
    "IGMP snooping\n"
    "IGMP proxy\n"
    "IGMP disable\n")
{
    
    unsigned int   i, count=0;
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    char name[16];
    igmp_interface_t *ifp = NULL;
    bool ifp_rv=TRUE;
    
    
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned short   vlan_id = 0;
    IGMP_MODE_TYPE mode;
    
    vlan_id = vty->env.mcast_vlan_id;

    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;

    if(0==strcmp(argv[0], "snooping"))
    {
        mode = IGMP_MODE_SNOOPING;
    }
    else if(0==strcmp(argv[0], "proxy"))
    {
        mode = IGMP_MODE_PROXY;
    }
    else
    {
        mode = IGMP_MODE_DISABLE;
    }

    memcpy(msg.msg_data, (char *)&mode, sizeof(mode));
    
    rv = bsp_igmp_mld_mode_set(&msg);


    return CMD_SUCCESS;
}



DEFUN(igmp_version_configure,
    igmp_version_configure_cmd,
    "igmp proxy version (v2 | v3)",
    CMD_IGMP_CONFIG_STR
    "IGMP proxy configeration\n"
    "IGMP proxy version\n"
    "IGMP V2\n"
    "IGMP V3\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0, index;
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    bool result_flag;
    unsigned char igmp_version = 0;
    
    vlan_id = vty->env.mcast_vlan_id;
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    if(0==strcmp(argv[0], "v2"))
        igmp_version = IGMP_VERSION_2;
    else if(0==strcmp(argv[0], "v3"))
        igmp_version = IGMP_VERSION_3;
    msg.msg_data[0] = igmp_version;


    rv = bsp_igmp_mld_mvlan_set_proxy_version(&msg);
    if(IPC_OK != rv){
        if(IGMP_HOST_IP_ERR == rv)
            vty_out(vty, "  Error, Setting IGMP host IP address fails.%s", VTY_NEWLINE);
        else if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP vlan configuration must be created first igmp mode.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP proxy version fails.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}

DEFUN(igmp_preview_count_configure,
    igmp_preview_count_configure_cmd,
    "igmp preview count "CMD_IGMP_CHANEL_ID" "CMD_IGMP_PREVIEW_COUNT,
    CMD_IGMP_CONFIG_STR
    "IGMP channel preview\n"
    "IGMP channel preview count\n"
    "IGMP channel ID\n"
    "IGMP channel preview count\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0, preview_count;
    unsigned int   channel_id = 0;
    
    vlan_id = vty->env.mcast_vlan_id;

    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    PARSE_ULONG_COMMAND_PARAMETER(argv[0], &channel_id, channel_id);
    
    PARSE_ULONG_COMMAND_PARAMETER(argv[1], &preview_count, preview_count);
    
    msg.channel_id = channel_id;
    msg.msg_data[0] = preview_count;
    
    rv = bsp_igmp_mld_groupaddr_vlan_set_preview_count(&msg);
    if(IPC_OK != rv){
        if(IGMP_GROUP_INEXIST == rv)
            vty_out(vty, "  Error, IGMP channel configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP preview count fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    return CMD_SUCCESS;
}

DEFUN(no_igmp_preview_count_configure,
    no_igmp_preview_count_configure_cmd,
    "no igmp preview count "CMD_IGMP_CHANEL_ID,
    NO_STR
    CMD_IGMP_CONFIG_STR
    "IGMP channel preview\n"
    "IGMP channel preview count\n"
    "IGMP channel ID\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0, preview_count;
    unsigned int   channel_id = 0;

    vlan_id = vty->env.mcast_vlan_id;

    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;

    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;

    PARSE_ULONG_COMMAND_PARAMETER(argv[0], &channel_id, channel_id);
    //default = 3
    preview_count = DEFAULT_PREVIEW_COUNT;
    
    msg.channel_id = channel_id;
    msg.msg_data[0] = preview_count;

    rv = bsp_igmp_mld_groupaddr_vlan_set_preview_count(&msg);
    if(IPC_OK != rv){
        if(IGMP_GROUP_INEXIST == rv)
            vty_out(vty, "  Error, IGMP channel configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP preview count fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    return CMD_SUCCESS;
}


DEFUN(igmp_preview_cycle_configure,
    igmp_preview_cycle_configure_cmd,
    "igmp preview cycle "CMD_IGMP_CHANEL_ID" "CMD_IGMP_PREVIEW_CYCLE,
    CMD_IGMP_CONFIG_STR
    "IGMP channel preview\n"
    "IGMP channel preview cycle\n"
    "IGMP channel ID\n"
    "IGMP channel preview cycle\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0;
    unsigned int   channel_id = 0;
    
    vlan_id = vty->env.mcast_vlan_id;

    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    PARSE_ULONG_COMMAND_PARAMETER(argv[0], &channel_id, channel_id);
        
    msg.channel_id = channel_id;    
    sprintf(msg.msg_data, "%s,", argv[1]);                
    
    rv = bsp_igmp_mld_groupaddr_vlan_preview_set_cycle(&msg);
    if(IPC_OK != rv){
        if(IGMP_GROUP_INEXIST == rv)
            vty_out(vty, "  Error, IGMP channel configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP cycle fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    return CMD_SUCCESS;
    
}

DEFUN(no_igmp_preview_cycle_configure,
    no_igmp_preview_cycle_configure_cmd,
    "no igmp preview cycle "CMD_IGMP_CHANEL_ID,
    NO_STR
    CMD_IGMP_CONFIG_STR
    "IGMP channel preview\n"
    "IGMP channel preview cycle\n"
    "IGMP channel ID\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0, cycle;
    unsigned int   channel_id = 0;
    
    vlan_id = vty->env.mcast_vlan_id;

    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    PARSE_ULONG_COMMAND_PARAMETER(argv[0], &channel_id, channel_id);
    cycle = DEFAULT_PREVIEW_CYCLE;
    
    msg.channel_id = channel_id; 
    sprintf(msg.msg_data, "%d,", cycle );              
    
    rv = bsp_igmp_mld_groupaddr_vlan_preview_set_cycle(&msg);
    if(IPC_OK != rv){
        if(IGMP_GROUP_INEXIST == rv)
            vty_out(vty, "  Error, IGMP channel configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP cycle fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    return CMD_SUCCESS;
    
}


    
DEFUN(igmp_preview_interval_configure,
    igmp_preview_interval_configure_cmd,
    "igmp preview interval "CMD_IGMP_CHANEL_ID" "CMD_IGMP_PREVIEW_INTERVAL,
    CMD_IGMP_CONFIG_STR
    "IGMP channel preview\n"
    "IGMP channel preview interval\n"
    "IGMP channel ID\n"
    "IGMP channel preview interval seconds\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0;
    unsigned int   channel_id = 0;
    
    vlan_id = vty->env.mcast_vlan_id;

    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    PARSE_ULONG_COMMAND_PARAMETER(argv[0], &channel_id, channel_id);
        
    msg.channel_id = channel_id;    
    sprintf(msg.msg_data, "%s,", argv[1]);                
    
    rv = bsp_igmp_mld_groupaddr_vlan_preview_set_interval(&msg);
    if(IPC_OK != rv){
        if(IGMP_GROUP_INEXIST == rv)
            vty_out(vty, "  Error, IGMP channel configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP cycle fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    return CMD_SUCCESS;

}

DEFUN(no_igmp_preview_interval_configure,
    no_igmp_preview_interval_configure_cmd,
    "no igmp preview interval "CMD_IGMP_CHANEL_ID,
    NO_STR
    CMD_IGMP_CONFIG_STR
    "IGMP channel preview\n"
    "IGMP channel preview interval\n"
    "IGMP channel ID\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0,interval = 0;
    unsigned int   channel_id = 0;
    
    vlan_id = vty->env.mcast_vlan_id;

    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    PARSE_ULONG_COMMAND_PARAMETER(argv[0], &channel_id, channel_id);
    interval = DEFAULT_PREVIEW_INTERVAL;
    
    msg.channel_id = channel_id;    
    sprintf(msg.msg_data, "%d,", interval);              
    
    rv = bsp_igmp_mld_groupaddr_vlan_preview_set_interval(&msg);
    if(IPC_OK != rv){
        if(IGMP_GROUP_INEXIST == rv)
            vty_out(vty, "  Error, IGMP channel configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP cycle fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    return CMD_SUCCESS;

}


DEFUN(igmp_preview_single_time_configure,
    igmp_preview_single_time_configure_cmd,
    "igmp preview single-time "CMD_IGMP_CHANEL_ID" "CMD_IGMP_PREVIEW_SINGLE_TIME,
    CMD_IGMP_CONFIG_STR
    "IGMP channel preview\n"
    "IGMP channel preview single time\n"
    "IGMP channel ID\n"
    "IGMP channel preview single time seconds\n")
{

    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0;
    unsigned int   channel_id = 0;
    
    vlan_id = vty->env.mcast_vlan_id;

    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    PARSE_ULONG_COMMAND_PARAMETER(argv[0], &channel_id, channel_id);
        
    msg.channel_id = channel_id;    
    sprintf(msg.msg_data, "%s,", argv[1]);                
    
    rv = bsp_igmp_mld_groupaddr_vlan_preview_set_single_time(&msg);
    if(IPC_OK != rv){
        if(IGMP_GROUP_INEXIST == rv)
            vty_out(vty, "  Error, IGMP channel configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP cycle fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    return CMD_SUCCESS;


}
DEFUN(no_igmp_preview_single_time_configure,
    no_igmp_preview_single_time_configure_cmd,
    "no igmp preview single-time "CMD_IGMP_CHANEL_ID,
    NO_STR
    CMD_IGMP_CONFIG_STR
    "IGMP channel preview\n"
    "IGMP channel preview single time\n"
    "IGMP channel ID\n")
{

    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0, time = 0;
    unsigned int   channel_id = 0;

    vlan_id = vty->env.mcast_vlan_id;

    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;

    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;

    PARSE_ULONG_COMMAND_PARAMETER(argv[0], &channel_id, channel_id);
    time = DEFAULT_PREVIEW_SINGLE_TIME;
    msg.channel_id = channel_id;    
    sprintf(msg.msg_data, "%d,", time);                

    rv = bsp_igmp_mld_groupaddr_vlan_preview_set_single_time(&msg);
    if(IPC_OK != rv){
        if(IGMP_GROUP_INEXIST == rv)
            vty_out(vty, "  Error, IGMP channel configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP cycle fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    return CMD_SUCCESS;
}

    
DEFUN(igmp_preview_total_time_configure,
    igmp_preview_total_time_configure_cmd,
    "igmp preview total-time "CMD_IGMP_CHANEL_ID" "CMD_IGMP_PREVIEW_TOTAL_TIME,
    CMD_IGMP_CONFIG_STR
    "IGMP channel preview\n"
    "IGMP channel preview total time\n"
    "IGMP channel ID\n"
    "IGMP channel preview total time seconds\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0;
    unsigned int   channel_id = 0;
    
    vlan_id = vty->env.mcast_vlan_id;

    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    PARSE_ULONG_COMMAND_PARAMETER(argv[0], &channel_id, channel_id);
        
    msg.channel_id = channel_id;    
    sprintf(msg.msg_data, "%s,", argv[1]);                
    
    rv = bsp_igmp_mld_groupaddr_vlan_preview_set_total_time(&msg);
    if(IPC_OK != rv){
        if(IGMP_GROUP_INEXIST == rv)
            vty_out(vty, "  Error, IGMP channel configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP cycle fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    return CMD_SUCCESS;

}

DEFUN(no_igmp_preview_total_time_configure,
    no_igmp_preview_total_time_configure_cmd,
    "no igmp preview total-time "CMD_IGMP_CHANEL_ID,
    NO_STR
    CMD_IGMP_CONFIG_STR
    "IGMP channel preview\n"
    "IGMP channel preview total time\n"
    "IGMP channel ID\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0, time = 0;
    unsigned int   channel_id = 0;
    
    vlan_id = vty->env.mcast_vlan_id;

    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    PARSE_ULONG_COMMAND_PARAMETER(argv[0], &channel_id, channel_id);
    time = DEFAULT_PREVIEW_TOLTAL_TIME;
    msg.channel_id = channel_id;    
    sprintf(msg.msg_data, "%d,", time);              
    
    rv = bsp_igmp_mld_groupaddr_vlan_preview_set_total_time(&msg);
    if(IPC_OK != rv){
        if(IGMP_GROUP_INEXIST == rv)
            vty_out(vty, "  Error, IGMP channel configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP cycle fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    return CMD_SUCCESS;

}

DEFUN(igmp_preview_reset_configure,
    igmp_preview_reset_configure_cmd,
    "igmp preview reset "CMD_IGMP_CHANEL_ID,
    CMD_IGMP_CONFIG_STR
    "IGMP channel preview\n"
    "IGMP channel preview reset\n"
    "IGMP channel ID\n")
{ 
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0, channel_id = 0;
    
    vlan_id = vty->env.mcast_vlan_id;
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    memset(&msg, 0x00, msg_len);
    
    PARSE_ULONG_COMMAND_PARAMETER(argv[0], &channel_id, channel_id)
    msg.mvlan_id = vlan_id;
    msg.channel_id = channel_id;

    rv = bsp_igmp_mld_groupaddr_vlan_preview_reset(&msg);
    if(IPC_OK != rv){
        if(IGMP_GROUP_INEXIST == rv)
            vty_out(vty, "  Error, IGMP channel configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP cycle fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}


DEFUN(igmp_proxy_host_ip_configure,
    igmp_proxy_host_ip_configure_cmd,
    "igmp proxy host-ip A.B.C.D",
    CMD_IGMP_CONFIG_STR
    "IGMP proxy\n"
    "IGMP proxy host IP\n"
    "IGMP proxy host IP address\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0;  
    unsigned long   host_ip_address;

    
    vlan_id = vty->env.mcast_vlan_id;
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;

    sprintf(msg.msg_data, "%s,", argv[0]);

    rv = bsp_igmp_mld_mvlan_set_proxy_host_ip(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP host IP address fails.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}

DEFUN(igmp_proxy_lastmember_query_interval_configure,
    igmp_proxy_lastmember_query_interval_configure_cmd,
    "igmp proxy lastmember-query interval "CMD_IGMP_PROXY_LAST_QUE_INTERVAL,
    CMD_IGMP_CONFIG_STR
    "IGMP proxy\n"
    "IGMP proxy lastmember query\n"
    "IGMP proxy lastmember query interval\n"
    "IGMP proxy lastmember query seconds\n")
{   
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0;
     vlan_id = vty->env.mcast_vlan_id;
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;

    sprintf(msg.msg_data, "%s,", argv[0]);

    rv = bsp_igmp_mld_mvlan_set_lastmember_query_interval(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else if(IGMP_MODE_ERR == rv)
            vty_out(vty, "  Error, IGMP multicast vlan mode is not proxy.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP lastmember query interval fails.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}

DEFUN(no_igmp_proxy_lastmember_query_interval_configure,
    no_igmp_proxy_lastmember_query_interval_configure_cmd,
    "no igmp proxy lastmember-query interval",
    NO_STR
    CMD_IGMP_CONFIG_STR
    "IGMP proxy\n"
    "IGMP proxy lastmember query\n"
    "IGMP proxy lastmember query interval\n")
{   
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0;
     vlan_id = vty->env.mcast_vlan_id;
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;

    sprintf(msg.msg_data, "%d,", DEFAULT_PROXY_LM_QUE_INTERVAL);

    rv = bsp_igmp_mld_mvlan_set_lastmember_query_interval(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else if(IGMP_MODE_ERR == rv)
            vty_out(vty, "  Error, IGMP multicast vlan mode is not proxy.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP lastmember query interval fails.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}


DEFUN(igmp_proxy_query_interval_configure,
    igmp_proxy_query_interval_configure_cmd,
    "igmp proxy query interval "CMD_IGMP_PROXY_QUE_INTERVAL,
    CMD_IGMP_CONFIG_STR
    "IGMP proxy\n"
    "IGMP proxy query\n"
    "IGMP proxy query interval\n"
    "IGMP proxy query seconds\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0;
     vlan_id = vty->env.mcast_vlan_id;
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;

    sprintf(msg.msg_data, "%s,", argv[0]);

    rv = bsp_igmp_mld_mvlan_set_query_interval(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else if(IGMP_MODE_ERR == rv)
            vty_out(vty, "  Error, IGMP multicast vlan mode is not proxy.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP proxy query interval fails.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    return CMD_SUCCESS;
}

DEFUN(no_igmp_proxy_query_interval_configure,
    no_igmp_proxy_query_interval_configure_cmd,
    "no igmp proxy query interval",
    NO_STR
    CMD_IGMP_CONFIG_STR
    "IGMP proxy\n"
    "IGMP proxy query\n"
    "IGMP proxy query interval\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0;
     vlan_id = vty->env.mcast_vlan_id;
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;

    sprintf(msg.msg_data, "%d,", DEFAULT_PROXY_QUE_INTERVAL);

    rv = bsp_igmp_mld_mvlan_set_query_interval(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else if(IGMP_MODE_ERR == rv)
            vty_out(vty, "  Error, IGMP multicast vlan mode is not proxy.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP proxy query interval fails.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    return CMD_SUCCESS;
}

DEFUN(igmp_proxy_query_response_configure,
    igmp_proxy_query_response_configure_cmd,
    "igmp proxy query response "CMD_IGMP_PROXY_QUE_RESPONSE,
    CMD_IGMP_CONFIG_STR
    "IGMP proxy\n"
    "IGMP proxy query\n"
    "IGMP proxy query response\n"
    "IGMP proxy query response seconds\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0;
     vlan_id = vty->env.mcast_vlan_id;
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;

    sprintf(msg.msg_data, "%s,", argv[0]);

    rv = bsp_igmp_mld_mvlan_set_query_response(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else if(IGMP_MODE_ERR == rv)
            vty_out(vty, "  Error, IGMP multicast vlan mode is not proxy.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP proxy query response fails.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}


DEFUN(no_igmp_proxy_query_response_configure,
    no_igmp_proxy_query_response_configure_cmd,
    "no igmp proxy query response ",
    NO_STR
    CMD_IGMP_CONFIG_STR
    "IGMP proxy\n"
    "IGMP proxy query\n"
    "IGMP proxy query response\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0;
     vlan_id = vty->env.mcast_vlan_id;
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;

    sprintf(msg.msg_data, "%d,", DEFAULT_PROXY_QUE_RESPONSE);

    rv = bsp_igmp_mld_mvlan_set_query_response(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else if(IGMP_MODE_ERR == rv)
            vty_out(vty, "  Error, IGMP multicast vlan mode is not proxy.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP proxy query response fails.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

    
DEFUN(igmp_proxy_robust_variant_configure,
    igmp_proxy_robust_variant_configure_cmd,
    "igmp proxy robust-variant "CMD_IGMP_PROXY_ROBUST_VAR,
    CMD_IGMP_CONFIG_STR
    "IGMP proxy\n"
    "IGMP proxy robust-variant\n"
    "IGMP proxy robust-variant value\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0;
     vlan_id = vty->env.mcast_vlan_id;
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;

    sprintf(msg.msg_data, "%s,", argv[0]);

    rv = bsp_igmp_mld_mvlan_set_robust_var(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else if(IGMP_MODE_ERR == rv)
            vty_out(vty, "  Error, IGMP multicast vlan mode is not proxy.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP proxy robust variant fails.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}


DEFUN(no_igmp_proxy_robust_variant_configure,
    no_igmp_proxy_robust_variant_configure_cmd,
    "no igmp proxy robust-variant ",
    NO_STR
    CMD_IGMP_CONFIG_STR
    "IGMP proxy\n"
    "IGMP proxy robust-variant\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0;
     vlan_id = vty->env.mcast_vlan_id;
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;

    sprintf(msg.msg_data, "%d,", DEFAULT_PROXY_ROBUST_VAR);

    rv = bsp_igmp_mld_mvlan_set_robust_var(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else if(IGMP_MODE_ERR == rv)
            vty_out(vty, "  Error, IGMP multicast vlan mode is not proxy.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP proxy robust variant fails.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}
    
DEFUN(igmp_proxy_router_ip_configure,
    igmp_proxy_router_ip_configure_cmd,
    "igmp proxy router-ip A.B.C.D",
		CMD_IGMP_CONFIG_STR
    "IGMP proxy\n"
    "IGMP proxy router IP\n"
    "IGMP proxy router IP\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0;  

    vlan_id = vty->env.mcast_vlan_id;
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;

    sprintf(msg.msg_data, "%s,", argv[0]);

    rv = bsp_igmp_mld_mvlan_set_router_host_ip(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Setting IGMP router IP address fails.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;

}








DEFUN(show_igmp_address,
    show_igmp_address_cmd,
    "show igmp channel",
    SHOW_STR
    CMD_IGMP_CONFIG_STR
    "IGMP channel\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned short i, vlan_id, j;
    unsigned char vlan_string[MAX_BIND_STRING_LENGTH/2]= {'\0'};
    unsigned char channel_id_string[MAX_BIND_STRING_LENGTH/2]={'\0'};
    unsigned char start_ip_string[MAX_BIND_STRING_LENGTH/2]={'\0'};
    unsigned char end_ip_string[MAX_BIND_STRING_LENGTH/2]={'\0'};
    int shmid;
    void *shm = NULL;
    unsigned int count = 0,*rcv = NULL ;
    igmp_groupaddr_vlan_config_info *config = NULL;
    char chanel_id[MAX_IGMP_GROUPADDR] = {0};

    
    vty_out (vty, "  %-5s %-8s %-15s %-15s %s %s"
        , "Vlan"
        , "Channel"
        , "Start IP"
        , "End IP"
        , "Channel Name"
        , VTY_NEWLINE);
    vty_out (vty, "  ----- -------- --------------- --------------- ------------------%s"
        , VTY_NEWLINE);

    
    memset(&msg, 0x00, msg_len);
    
    if(VLAN_MCAST_NODE == vty->node){
        vlan_id = vty->env.mcast_vlan_id;
        msg.mvlan_id = vlan_id;
        sprintf(msg.msg_data, "%s,", "vlan");
    }else{
        sprintf(msg.msg_data, "%s,", "all");
    }
                 
    rv = bsp_igmp_mld_mvlan_get_count(&msg);
    if(IPC_OK != rv){
        return CMD_SUCCESS;
    }
    rcv = (unsigned int *)&msg; 
    count = *rcv;
    if(count<=0){
        return CMD_SUCCESS;
    }
        
    shmid = shmget((key_t)KEY_IGMP_GROUPADDR_CONFIG, sizeof(igmp_groupaddr_vlan_config_info)*count + sizeof(chanel_id), IPC_CREAT|0666);
    if (shmid == -1){
        #ifdef IGMP_MLD_DEBUG
        vty_out(vty, "  Error: Shmget fail!%s",VTY_NEWLINE);
        #endif
        return CMD_SUCCESS;
    }   
  
    shm = shmat(shmid, NULL, 0);
    if (shm == -1){
        #ifdef IGMP_MLD_DEBUG
        vty_out(vty, "  Error: Shmat fail!%s",VTY_NEWLINE);
        #endif
        goto SHM_REMOVE;
    }
    
    memset(&msg, 0x00, msg_len);
    if(VLAN_MCAST_NODE == vty->node){
        msg.mvlan_id = vlan_id;
        sprintf(msg.msg_data, "%s,", "vlan");
    }else{
        sprintf(msg.msg_data, "%s,", "all");
    }
        
    rv = bsp_igmp_mld_get_groupaddr_vlan_config(&msg);
    if(IPC_OK != rv){
        #ifdef IGMP_MLD_DEBUG
        vty_out(vty, "  Error: Bsp_igmp_mld_get_groupaddr_vlan_config %s",VTY_NEWLINE);
        #endif
        goto SHM_REMOVE;
    }
    memcpy(chanel_id,shm+sizeof(igmp_groupaddr_vlan_config_info)*count,sizeof(chanel_id));
        
    for(i=0; i<count; i++)
    {
        config = shm+(sizeof(igmp_groupaddr_vlan_config_info)*i);
        sprintf((char *)vlan_string, "%d"
                , config->igmp_groupadd_vlan_id);
            sprintf((char *)channel_id_string, "%d"
                , chanel_id[i]+1);
            sprintf((char *)start_ip_string, "%d.%d.%d.%d"
                , (unsigned char)((config->igmp_groupadd_start_ip>>24)&0xff)
                , (unsigned char)((config->igmp_groupadd_start_ip>>16)&0xff)
                , (unsigned char)((config->igmp_groupadd_start_ip>>8)&0xff)
                , (unsigned char)(config->igmp_groupadd_start_ip&0xff));
            sprintf((char *)end_ip_string, "%d.%d.%d.%d"
                , (unsigned char)((config->igmp_groupadd_end_ip>>24)&0xff)
                , (unsigned char)((config->igmp_groupadd_end_ip>>16)&0xff)
                , (unsigned char)((config->igmp_groupadd_end_ip>>8)&0xff)
                , (unsigned char)(config->igmp_groupadd_end_ip&0xff));

            vty_out (vty, "  %-5s %-8s %-15s %-15s %s%s"
                , vlan_string
                , channel_id_string
                , start_ip_string
                , end_ip_string
                , config->igmp_groupaddr_name
                , VTY_NEWLINE);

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



DEFUN(igmp_snooping_group_addr_show,
    igmp_snooping_group_addr_show_cmd,
    "show igmp snooping group-addr",
    SHOW_STR
    CMD_IGMP_CONFIG_STR
    "IGMP snooping\n"
    "IGMP snooping group address\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int i , count =0;
    unsigned char vlan_string[MAX_BIND_STRING_LENGTH/2]="\0";
    unsigned char channel_id_string[MAX_BIND_STRING_LENGTH/2]="\0";
    unsigned char ip_string[MAX_BIND_STRING_LENGTH/2]="\0";
    unsigned short   vlan_id = 0;
    igmp_group_t*   igmpi_groups = NULL;
    int shmid;
    void *shm = NULL;
    unsigned int *rcv = NULL;
        
    vlan_id = vty->env.mcast_vlan_id;
    memset(&msg, 0x00, msg_len);
    
    vty_out (vty, "  %-5s %-8s %-15s%s"
        , "Vlan"
        , "Channel"
        , "Group IP"
        , VTY_NEWLINE);
    vty_out (vty, "  ----- -------- ---------------%s", VTY_NEWLINE);

    msg.mvlan_id = vlan_id;
    rv = bsp_igmp_mld_get_rouetr_config_group_conut_by_mvlan(&msg);
    if(IPC_OK != rv){
        return CMD_SUCCESS;
    }
    rcv = (unsigned int *)&msg; 
    count = *rcv;
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug, count = %d ",count);
    #endif
    if(count <= 0)
        return CMD_SUCCESS;
    
    shmid = shmget((key_t)KEY_IGMP_ROUTER_CONFIG, sizeof(igmp_group_t)*count, IPC_CREAT|0666);
    if (shmid == -1){
        #ifdef IGMP_MLD_DEBUG
        vty_out(vty, "  Error: Shmget fail!%s",VTY_NEWLINE);
        #endif
        return CMD_SUCCESS;
    }   
  
    shm = shmat(shmid, NULL, 0);
    if (shm == -1){
        #ifdef IGMP_MLD_DEBUG
        vty_out(vty, "  Error: Shmat fail!%s",VTY_NEWLINE);
        #endif
        goto SHM_REMOVE;
    }

  
    rv = bsp_igmp_mld_get_rouetr_config_group_by_mvlan(&msg);
    if(IPC_OK != rv){
        goto SHM_REMOVE;
    }   
    
    sprintf((char *)vlan_string, "%d", vlan_id);
    
    for(igmpi_groups = shm, i = 0;  igmpi_groups && i<count;  igmpi_groups = shm + sizeof(igmp_group_t)*i)
    {
            sprintf((char *)channel_id_string, "%d"
                , i+1);
            sprintf((char *)ip_string, "%d.%d.%d.%d"
                , (unsigned char)((igmpi_groups->igmpg_addr.s_addr>>24)&0xff)
                , (unsigned char)((igmpi_groups->igmpg_addr.s_addr>>16)&0xff)
                , (unsigned char)((igmpi_groups->igmpg_addr.s_addr>>8)&0xff)
                , (unsigned char)(igmpi_groups->igmpg_addr.s_addr&0xff));
            vty_out (vty, "  %-5s %-8s %-15s%s"
                , vlan_string
                , channel_id_string
                , ip_string
                , VTY_NEWLINE);
            
            i++;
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

/*
DEFUN(show_igmp_groupaddr_information,
    show_igmp_groupaddr_information_cmd,
    "show igmp-group info",
    SHOW_STR
    CMD_IGMP_CONFIG_STR
    "IGMP user information\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len = sizeof(igmp_mld_msg);
    unsigned int i , g_count =0, m_count = 0;
    unsigned short   vlan_id = 0;
    igmp_group_t*   igmpi_groups= NULL;
    igmp_rep_t * member = NULL;
    int addr_t;
    unsigned int *rcv = NULL;
    int shmid;
    void *shm = NULL;

    memset(&msg, 0x00, msg_len);
    vlan_id = vty->env.mcast_vlan_id;
    msg.mvlan_id = vlan_id;
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug, msg.mvlan_id = %d ",msg.mvlan_id);
    #endif
    
    rv = bsp_igmp_mld_get_rouetr_config_group_conut_by_mvlan(&msg);
    if(IPC_OK != rv){
        return CMD_SUCCESS;
    }
    rcv = (unsigned int *)&msg; 
    g_count = *rcv;
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug, g_count = %d ",g_count);
    #endif
    if(g_count <= 0)
        return CMD_SUCCESS;


    
    shmid = shmget((key_t)KEY_IGMP_ROUTER_CONFIG, sizeof(igmp_group_t)*g_count, IPC_CREAT|0666);
    if (shmid == -1){
        #ifdef IGMP_MLD_DEBUG
        vty_out(vty, "  Error: shmget fail!%s",VTY_NEWLINE);
        #endif
        return CMD_SUCCESS;
    }   
  
    shm = shmat(shmid, NULL, 0);
    if (shm == -1){
        #ifdef IGMP_MLD_DEBUG
        vty_out(vty, "  Error: shmat fail!%s",VTY_NEWLINE);
        #endif
        goto SHM_REMOVE;
    }

  
    rv = bsp_igmp_mld_get_rouetr_config_group_by_mvlan(&msg);
    if(IPC_OK != rv){
        goto SHM_REMOVE;
    }   

     for(igmpi_groups = shm, i = 0;  igmpi_groups && i<g_count;  igmpi_groups = shm + sizeof(igmp_group_t)*i)
    {
        vty_out(vty, "  group-address: 0x%x.%s", igmpi_groups->igmpg_addr.s_addr, VTY_NEWLINE);
        vty_out(vty, "      user/ip   from: SLOT/PON:ONU%s", VTY_NEWLINE);
        
        member = igmpi_groups->igmpg_members;
        if(NULL == member)
            continue;
        else{
           
            vty_out(vty, "    %d.%d.%d.%d       1/%d:%d%s"
                        , (member->igmpr_addr.s_addr >> 24)&0xff
                        , (member->igmpr_addr.s_addr >> 16)&0xff
                        , (member->igmpr_addr.s_addr >> 8)&0xff
                        , (member->igmpr_addr.s_addr)&0xff
                        , ((member->igmpr_from>>16)&0xff) + 1
                        , (member->igmpr_from >> 8)&0xff
                        , VTY_NEWLINE);
                member = member->igmpr_next;
            

        }
        
    }

    
SHM_DATACH:    
    if (shmdt((void *)shm) == -1){
        //vty_out(vty, "  Error: shmdt fail!%s",VTY_NEWLINE);
        print_debug("  Error: Shmdt fail!");
    }

SHM_REMOVE:    
    if (shmctl(shmid, IPC_RMID, 0) == -1){
        //vty_out(vty, "  Error: shmctl(IPC_RMID) fail!%s",VTY_NEWLINE);
        print_debug("  Error: Shmctl(IPC_RMID) fail!");
    }
            

    
    return CMD_SUCCESS;
}
*/

DEFUN(show_igmp_configration,
    show_igmp_configuration_cmd,
    "show igmp configuration",
    SHOW_STR
    CMD_IGMP_CONFIG_STR
    "IGMP configuration\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len = sizeof(igmp_mld_msg);
    unsigned short vlan_id;
    unsigned int index;
    bool ctrl_flag;
    igmp_vlan_config_info *mvlan_cfg = NULL;
    unsigned char igmp_mac[BYTES_IN_MAC_ADDRESS] = {0x00};

    if(CONFIG_BTV_NODE == vty->node)
    {
        
        rv = bsp_btv_igmp_ctrl_get(&ctrl_flag);
        if(IPC_OK != rv){
            vty_out(vty, "  Error, IGMP status get fails.%s", rv, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        vty_out (vty, "  IGMP status: %s %s", (ENABLE == ctrl_flag)?"Enable":"Disable", VTY_NEWLINE);
    }
    else if(VLAN_MCAST_NODE == vty->node)
    {   
        vlan_id = vty->env.mcast_vlan_id;
        //Add by sammy@2018/9/4
        rv = bsp_igmp_get_global_proxy_mac(igmp_mac);
        if(IPC_OK != rv){
            vty_out(vty, "  Error, Show IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        
        memset(&msg, 0x00, msg_len);
        msg.mvlan_id = vlan_id;
        
        rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
        if(IPC_OK != rv){
            if(IGMP_MVLAN_INEXIST == rv)
                //Modefine by sammy@2018/11/12
                //vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
                vty_out(vty, "  Error, IGMP multicast vlan mode is disable.%s", VTY_NEWLINE);
            else 
                vty_out(vty, "  Error, Show IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        mvlan_cfg = (igmp_vlan_config_info *)&msg;

        if(IGMP_MODE_PROXY == mvlan_cfg->igmp_mode)
        {
            vty_out (vty, "  Mode: IGMP Proxy %s", VTY_NEWLINE);
        }
        else if(IGMP_MODE_SNOOPING == mvlan_cfg->igmp_mode)
        {
            vty_out (vty, "  Mode: IGMP Snooping%s", VTY_NEWLINE);
        }
        else
        {
            vty_out (vty, "  Mode: Disable IGMP%s", VTY_NEWLINE);
        }

        vty_out (vty, "  Host IP address: %d.%d.%d.%d%s"
            , (unsigned char)((mvlan_cfg->igmp_proxy_host_ip>>24)&0xff)
            , (unsigned char)((mvlan_cfg->igmp_proxy_host_ip>>16)&0xff)
            , (unsigned char)((mvlan_cfg->igmp_proxy_host_ip>>8)&0xff)
            , (unsigned char)((mvlan_cfg->igmp_proxy_host_ip)&0xff)
            , VTY_NEWLINE);
        
        vty_out (vty, "  Router IP address: %d.%d.%d.%d%s"
            , (unsigned char)((mvlan_cfg->router_ip_address>>24)&0xff)
            , (unsigned char)((mvlan_cfg->router_ip_address>>16)&0xff)
            , (unsigned char)((mvlan_cfg->router_ip_address>>8)&0xff)
            , (unsigned char)((mvlan_cfg->router_ip_address)&0xff)
            , VTY_NEWLINE);
        
        /*Change by sammy@2018/8/21
        vty_out (vty, "  Protocol version: V%d%s"
            , (unsigned char)mvlan_cfg->igmp_version/10
            , VTY_NEWLINE); 
        */
        if(IGMP_VERSION_2 == (unsigned char)mvlan_cfg->igmp_version)
            vty_out (vty, "  Protocol version: V2%s", VTY_NEWLINE); 
        else if(IGMP_VERSION_3 == (unsigned char)mvlan_cfg->igmp_version)
            vty_out (vty, "  Protocol version: V3%s", VTY_NEWLINE); 

        
        vty_out (vty, "  Robust variant: %d%s"
            , mvlan_cfg->robust_variant
            , VTY_NEWLINE);

        vty_out (vty, "  Query interval: %d%s"
            , mvlan_cfg->query_interval
            , VTY_NEWLINE);

        vty_out (vty, "  Query reponse interval: %d(s)%s"
            , mvlan_cfg->query_response
            , VTY_NEWLINE);

        vty_out (vty, "  Last member query interval: %d(s)%s"
            , mvlan_cfg->lastmember_query_interval
            , VTY_NEWLINE);   
        
        
        //Add by sammy@2018/9/4
        vty_out (vty, "  Proxy MAC address: %02x:%02x:%02x:%02x:%02x:%02x%s"
            , igmp_mac[0]
            , igmp_mac[1]
            , igmp_mac[2]
            , igmp_mac[3]
            , igmp_mac[4]
            , igmp_mac[5]
            , VTY_NEWLINE); 
    }

    return CMD_SUCCESS;
}

    
DEFUN(show_igmp_preview,
    show_igmp_preview_cmd,
    "show igmp preview <1-1024>",
    SHOW_STR
    CMD_IGMP_CONFIG_STR
    "IGMP preview\n"
    "IGMP channel ID\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len = sizeof(igmp_mld_msg);
    unsigned short channel_id, vlan_id;
    unsigned int index;
    igmp_groupaddr_vlan_config_info *group_cfg = NULL;
    vlan_id = vty->env.mcast_vlan_id;
    
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, IGMP multicast vlan configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Show IGMP multicast vlan configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    PARSE_ULONG_COMMAND_PARAMETER(argv[0], &channel_id, channel_id);
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    msg.channel_id = channel_id;

    rv = bsp_igmp_get_groupaddr_vlan_config_by_chanel_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_GROUP_INEXIST == rv)
            vty_out(vty, "  Error, IGMP channel configuration must be created first.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, Show IGMP multicast vlan configuration fail.%s%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    group_cfg = (igmp_groupaddr_vlan_config_info *)&msg;

    vty_out (vty, "  Preview single time: %d(s)%s"
        , group_cfg->igmp_preview_single_time
        , VTY_NEWLINE);

    vty_out (vty, "  Preview counts: %d%s"
        , group_cfg->igmp_preview_count
        , VTY_NEWLINE);

    vty_out (vty, "  Preview total time: %d(s)%s"
        , group_cfg->igmp_preview_total_time
        , VTY_NEWLINE);

    vty_out (vty, "  Preview interval: %d(s)%s"
        , group_cfg->igmp_preview_interval
        , VTY_NEWLINE);

    vty_out (vty, "  Preview cycle: %d(s)%s"
        , group_cfg->igmp_preview_cycle
        , VTY_NEWLINE);

    return CMD_SUCCESS;
}

DEFUN(igmp_vlan_port_add_configure,
    igmp_vlan_port_add_configure_cmd,
    "igmp port (ge | pon | xge) WORD",
    CMD_IGMP_CONFIG_STR
    "Set IGMP uplink port\n"
    "GE port\n"
    "PON port\n"
    "XGE port\n"
    "Interface number,[x/y] x slot, y port pon:<1-16> ge:<1-4> xge:<1-2>\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len = sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0,index = 0;
    igmp_vlan_config_info igmp_vlan_p;
    char test_buf[2][56] = {0};
    char *source[2];
    unsigned int initPort, port;
    
    vlan_id = vty->env.mcast_vlan_id;
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, Multicast VLAN or mode not configured..%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP port configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    memcpy(&igmp_vlan_p, (igmp_vlan_config_info *)&msg, sizeof(igmp_vlan_config_info));
    source[0] = test_buf[0];
    source[1] = test_buf[1];

    rv = ts_parse_index_two((unsigned char *)argv[1],  source);
    if( rv != 0 ) {
        vty_out(vty, "  Error, Input port error!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    initPort = atoi(source[1]);
    
    
    if(0 == strcmp(argv[0], "ge") || 0 == strcmp(argv[0], "GE")){
        if((initPort > IGMP_GE_PORT_MAX)||(initPort < IGMP_GE_PORT_MIN)){
            vty_out(vty,"  Error, GE port error!%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        port = initPort + IGMP_PON_MAX -1;
    }else if(0 == strcmp(argv[0], "pon") || 0 == strcmp(argv[0], "PON")){
        if((initPort > IGMP_PON_MAX)||(initPort < IGMP_PON_MIN)){
            vty_out(vty,"  Error, PON port error!%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        port = initPort - 1;
    }else{
        if((initPort > IGMP_XGE_PORT_MAX)||(initPort < IGMP_XGE_PORT_MIN)){
            vty_out(vty,"  Error, XGE port error!%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        port = initPort + IGMP_PON_MAX -1 + IGMP_GE_PORT_MAX;
    }
    
    igmp_vlan_p.igmp_up_port |= 0x01<<port;
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug, mode = %d %s[%d]\n",igmp_vlan_p.igmp_mode,__func__,__LINE__);
    print_debug("Debug, initPort = %d , port = %d %s[%d]\n",initPort,port,__func__,__LINE__);
    print_debug("Debug, igmp_up_port = %lx %s[%d]\n",igmp_vlan_p.igmp_up_port,__func__,__LINE__);
    #endif

    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
 
    memcpy(msg.msg_data, &igmp_vlan_p, sizeof(igmp_vlan_config_info));

    rv = bsp_igmp_set_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, Multicast VLAN or mode not configured.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP port configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    
    return CMD_SUCCESS;
}

//Add by sammy@2018/9/3
DEFUN(show_igmp_vlan_port_configure,
    show_igmp_vlan_port_configure_cmd,
    "show igmp port",
    SHOW_STR
    CMD_IGMP_CONFIG_STR
    "IGMP uplink port\n")
{
    int rv = IPC_OK, i=0 ,j=0;
    igmp_mld_msg msg;
    unsigned int msg_len = sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0,port = 0;
    igmp_vlan_config_info *igmp_vlan_p = NULL;

    vlan_id = vty->env.mcast_vlan_id;
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;

    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, Multicast VLAN or mode not configured..%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP port configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    igmp_vlan_p = (igmp_vlan_config_info *)&msg;
    port = igmp_vlan_p->igmp_up_port;
    
    
    vty_out(vty, "  ---------------------------------%s", VTY_NEWLINE);
    vty_out(vty, "  \tIndex    \tPort      %s", VTY_NEWLINE);
    vty_out(vty, "  ---------------------------------%s", VTY_NEWLINE);
    for(i=0,j=1; i<IGMP_XGE_LOGIC_MAX; i++){       
        if((0<=i && i<IGMP_PON_MAX) && ((port>>i)&0x01)){           
            vty_out(vty, "  \t%d    \t\tPON%d      %s",j, i+1,VTY_NEWLINE);
            j++;
        }else if((IGMP_PON_MAX<=i && i<IGMP_GE_LOGIC_MAX) && ((port>>i)&0x01)){     
            vty_out(vty, "  \t%d    \t\tGE%d       %s",j, i+1-IGMP_PON_MAX,VTY_NEWLINE);
            j++;
        }else if((IGMP_GE_LOGIC_MAX<=i && i<IGMP_XGE_LOGIC_MAX) && ((port>>i)&0x01)){    
            vty_out(vty, "  \t%d    \t\tXGE%d      %s",j, i-IGMP_GE_LOGIC_MAX+1 ,VTY_NEWLINE);
            j++;
        }
    }
    vty_out(vty, "  ---------------------------------%s", VTY_NEWLINE);

    return CMD_SUCCESS;
}


DEFUN(igmp_vlan_port_delete_configure,
    igmp_vlan_port_delete_configure_cmd,
    "no igmp port (ge | pon | xge) WORD",
    NO_STR
    CMD_IGMP_CONFIG_STR
    "Set IGMP uplink port\n"
    "GE port\n"
    "PON port\n"
    "XGE port\n"
    "Interface number,[x/y] x slot, y port pon:<1-16> ge:<1-4> xge:<1-2>\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len = sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0,index = 0;
    igmp_vlan_config_info igmp_vlan_p;
    char test_buf[2][56] = {0};
    char *source[2];
    unsigned int initPort, port;
    
    vlan_id = vty->env.mcast_vlan_id;
    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;
    
    rv = bsp_igmp_get_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, Multicast VLAN or mode not configured.%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP port configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    memcpy(&igmp_vlan_p, (igmp_vlan_config_info *)&msg, sizeof(igmp_vlan_config_info));
    source[0] = test_buf[0];
    source[1] = test_buf[1];

    rv = ts_parse_index_two((unsigned char *)argv[1],  source);
    if( rv != 0 ) {
        vty_out(vty, "  Error, Input port error!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    initPort = atoi(source[1]);
    
    
    if(0 == strcmp(argv[0], "ge") || 0 == strcmp(argv[0], "GE")){
        if((initPort > IGMP_GE_PORT_MAX)||(initPort < IGMP_GE_PORT_MIN)){
            vty_out(vty,"  Error, GE port error!%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        
        port = initPort + IGMP_PON_MAX -1;
    }else if(0 == strcmp(argv[0], "pon") || 0 == strcmp(argv[0], "PON")){
        if((initPort > IGMP_PON_MAX)||(initPort < IGMP_PON_MIN)){
            vty_out(vty,"  Error, PON port error!%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        port = initPort - 1;
    }else{
        if((initPort > IGMP_XGE_PORT_MAX)||(initPort < IGMP_XGE_PORT_MIN)){
            vty_out(vty,"  Error, XGE port error!%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        port = initPort + IGMP_PON_MAX -1 + IGMP_GE_PORT_MAX;
    }
    
    igmp_vlan_p.igmp_up_port &= ~(0x01<<port);
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug, mode = %d ",igmp_vlan_p.igmp_mode);
    print_debug("Debug, initPort = %d , port = %d",initPort,port);
    print_debug("Debug, igmp_up_port = %lx ",igmp_vlan_p.igmp_up_port);
    #endif

    memset(&msg, 0x00, msg_len);
    msg.mvlan_id = vlan_id;

    memcpy(msg.msg_data, &igmp_vlan_p, sizeof(igmp_vlan_config_info));

    rv = bsp_igmp_set_multicast_vlan_config_by_vlan_id(&msg);
    if(IPC_OK != rv){
        if(IGMP_MVLAN_INEXIST == rv)
            vty_out(vty, "  Error, Multicast VLAN or mode not configured..%s", VTY_NEWLINE);
        else 
            vty_out(vty, "  Error, IGMP port configuration fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    
    return CMD_SUCCESS;
}


DEFUN(igmp_proxy_mac_configure,
    igmp_proxy_mac_configure_cmd,
    "igmp proxy mac MAC_ADDRESS",
    CMD_IGMP_CONFIG_STR
    "IGMP proxy\n"
    "MAC address \n"
    "MAC address (xx:xx:xx:xx:xx:xx)\n")
{
    int rv = IPC_OK;
    igmp_mld_msg msg;
    unsigned int msg_len = sizeof(igmp_mld_msg);
    unsigned int   vlan_id = 0,index = 0;
 
    int len=0, ret=0;
    unsigned char igmp_mac[BYTES_IN_MAC_ADDRESS] = {0x00};
    
    memset(&msg, 0x00, msg_len);  


    len = strlen(argv[0]);
    if((BYTES_IN_MAC_ADDRESS*2+5)!= len)
    {
          vty_out(vty, "  Error: MAC address length error. %s", VTY_NEWLINE);
          return CMD_SUCCESS;
    }
    
    ret = ts_Mac_Str2HexArray(argv[0],igmp_mac);
    if(FALSE == ret){
        vty_out(vty, "  Error: MAC address have illegal character(should be 0-9,a-f,A-F,:)!%s", VTY_NEWLINE); 
        return CMD_SUCCESS;
    }    


    memcpy(&msg.msg_data, igmp_mac, sizeof(igmp_mac));

    rv = bsp_igmp_set_global_proxy_mac(&msg);
    if(IPC_OK != rv){
        vty_out(vty, "  Error, Set IGMP proxy MAC address fail.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}



#if 0 //masked by YCM @20190304
//added by bert.lee
DEFUN (mld_snooping_state_set,
	mld_snooping_state_set_cmd,
	"mld-snooping (enable|disable)",
	CMD_MLD_SNOOPING_CONFIG_STR
	"Enable\n"
	"Disable\n")
{
	bool ctrl_flag;
	int rv = IPC_OK;

	if(!strcmp(argv[0], "enable")){
		ctrl_flag = TRUE;
	}else{
		ctrl_flag = FALSE;
	}
	
	rv = bsp_btv_mld_snooping_state_set(ctrl_flag);
	if(rv){
		vty_out(vty, "	Error, Configuring fails[%d].%s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	return CMD_SUCCESS;
}

	bsp_btv_mld_snooping_state_get

	DEFUN (mld_snooping_state_get,
		mld_snooping_state_get_cmd,
		"show mld-snooping",
		CMD_SHOW
		CMD_MLD_SNOOPING_CONFIG_STR)
	{
		bool ctrl_flag;
		int rv = IPC_OK;

		
		rv = bsp_btv_mld_snooping_state_get(&ctrl_flag);
		if(rv){
			vty_out(vty, "	Error, Configuring fails[%d].%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		else
		{
			vty_out(vty, "Mld snooping state: %s", (ctrl_flag == FALSE)?"Disable":"Enable", VTY_NEWLINE);
		}
		return CMD_SUCCESS;
	}
#endif //ended

int igmp_mcast_config_write(struct vty *vty)
{
    
    int rv, i, j, k;
    igmp_mld_msg v_msg;  
    unsigned short vlan_id;
    unsigned long  temp = 0;
    bool ctrl_flag;
    int shmid;
    igmp_all_vlan_config_info *shm = NULL;    
    
    int shmid_channel;
    igmp_all_channel_config_info *shm_channel = NULL;    

    vty_out(vty,"![btv-igmp]%s",VTY_NEWLINE);
    vty_out(vty,"btv %s",VTY_NEWLINE);


    //Get igmp control configuration.
    rv = bsp_btv_igmp_ctrl_get(&ctrl_flag);
    if(IPC_OK != rv){
        goto DIRECT_EXIT;
    }

    if(ENABLE == ctrl_flag)
        vty_out(vty,"igmp enable %s",VTY_NEWLINE);
    else if(DISABLE == ctrl_flag)
        vty_out(vty,"igmp disable %s",VTY_NEWLINE);
    else{
        vty_out(vty,"exit %s",VTY_NEWLINE);
        goto DIRECT_EXIT;
    }      
    
    //Get all VLAN configuration.
    memset(&v_msg, 0x00, sizeof(igmp_mld_msg));
    rv = bsp_igmp_get_multicast_all_vlan_config(&v_msg);
    if(IPC_OK != rv){
        print_err("  Error : IGMP save fail,because get multicast vlan config fail!");
        vty_out(vty,"exit %s",VTY_NEWLINE);
        goto DIRECT_EXIT;
    }

    
    shmid = shmget((key_t)KEY_IGMP_ALL_VLAN_CONFIG, sizeof(igmp_all_vlan_config_info), IPC_CREAT|0666);
    if (shmid == -1){
        vty_out(vty,"exit %s",VTY_NEWLINE);
        goto DIRECT_EXIT;             
    }           
    shm = (igmp_all_vlan_config_info *)shmat(shmid, NULL, 0);
    if (shm == -1){
        vty_out(vty,"exit %s",VTY_NEWLINE);
        goto SHM_REMOVE;          
    }      
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug, get all_vlan_config OK");
    print_debug("Debug, shm->mvlan_num = %d ",shm->mvlan_num);
    print_debug("Debug, shm->vlan = %d ",shm->mvlan_cfg[0].igmp_vlan_id);
    #endif


    //Get all channel configuration.
    memset(&v_msg, 0x00, sizeof(igmp_mld_msg));
    rv = bsp_igmp_get_all_channel_config(&v_msg);
    if(IPC_OK != rv){
        print_err("  Error : IGMP save fail,because get all channel config fail!");
        vty_out(vty,"exit %s",VTY_NEWLINE);
        goto DIRECT_EXIT;
    }

    
    shmid_channel = shmget((key_t)KEY_IGMP_ALL_CHANNEL_CONFIG, sizeof(igmp_all_channel_config_info), IPC_CREAT|0666);
    if (shmid_channel == -1){
        vty_out(vty,"exit %s",VTY_NEWLINE);
        goto DIRECT_EXIT;             
    }           
    shm_channel = (igmp_all_channel_config_info *)shmat(shmid_channel, NULL, 0);
    if (shm_channel == -1){
        vty_out(vty,"exit %s",VTY_NEWLINE);
        goto SHM_REMOVE;          
    }      
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug, get all channel config OK");
    print_debug("Debug, shm_channel->mvlan_num = %d ",shm_channel->channel_num);
    print_debug("Debug, shm_channel->vlan = %d ",shm_channel->channel_cfg[0].igmp_groupadd_vlan_id);
    #endif

    
    
    for(i=0; i<shm->mvlan_num; i++){

        /*if(DISABLE == shm->mvlan_cfg[i].igmp_mode)
		continue;*/

        vty_out(vty,"igmp multicast-vlan %d %s"
                ,shm->mvlan_cfg[i].igmp_vlan_id,VTY_NEWLINE);
        
        if(IGMP_MODE_DISABLE == shm->mvlan_cfg[i].igmp_mode)
            vty_out(vty,"igmp mode disable %s",VTY_NEWLINE);
        else if(IGMP_MODE_SNOOPING == shm->mvlan_cfg[i].igmp_mode)
            vty_out(vty,"igmp mode snooping %s",VTY_NEWLINE);
        else if(IGMP_MODE_PROXY == shm->mvlan_cfg[i].igmp_mode){
            vty_out(vty,"igmp mode proxy %s",VTY_NEWLINE);
            
            temp = shm->mvlan_cfg[i].igmp_proxy_host_ip;
            vty_out(vty,"igmp proxy host-ip %d.%d.%d.%d %s"
                    , temp >>24
                    , (temp >>16)&0x000000ff
                    , (temp >>8)&0x000000ff
                    , temp &0x000000ff
                    , VTY_NEWLINE);
            /*cancel by sammy@2019/1/10
            vty_out(vty,"igmp proxy lastmember-query interval %d %s"
                ,shm->mvlan_cfg[i].lastmember_query_interval,VTY_NEWLINE);
            */
            vty_out(vty,"igmp proxy query interval %d %s"
                ,shm->mvlan_cfg[i].query_interval,VTY_NEWLINE);
            
            vty_out(vty,"igmp proxy query response %d %s"
                ,shm->mvlan_cfg[i].query_response,VTY_NEWLINE);

            vty_out(vty,"igmp proxy robust-variant %d %s"
                ,shm->mvlan_cfg[i].robust_variant,VTY_NEWLINE);

            temp = shm->mvlan_cfg[i].router_ip_address;
            vty_out(vty,"igmp proxy router-ip %d.%d.%d.%d %s"
                    , temp >>24
                    , (temp >>16)&0x000000ff
                    , (temp >>8)&0x000000ff
                    , temp &0x000000ff
                    , VTY_NEWLINE);
                    
        }
        
        //port
        for(j =0;j<IGMP_GE_PORT_MAX+IGMP_PON_MAX+IGMP_XGE_PORT_MAX; j++){
            temp = 0x00000001<<j;
            if( 0 != (temp & shm->mvlan_cfg[i].igmp_up_port)){
                if(j<IGMP_PON_MAX){
                    vty_out(vty,"igmp port pon 0/%d %s",j+1, VTY_NEWLINE);
                }else if( (j>=IGMP_PON_MAX) && (j<IGMP_GE_PORT_MAX+IGMP_PON_MAX)){
                    vty_out(vty,"igmp port ge 0/%d %s",j+1-IGMP_PON_MAX, VTY_NEWLINE);
                }else if( (j>=IGMP_PON_MAX+IGMP_GE_PORT_MAX) && (j<IGMP_PON_MAX+IGMP_GE_PORT_MAX+IGMP_XGE_PORT_MAX)){
                    vty_out(vty,"igmp port xge 0/%d %s",(j+1)-(IGMP_PON_MAX+IGMP_GE_PORT_MAX), VTY_NEWLINE);
		}
            }
        }

        //channel
        for(k = 0; k<MAX_IGMP_GROUPADDR; k++){
            if( shm->mvlan_cfg[i].igmp_vlan_id == shm_channel->channel_cfg[k].igmp_groupadd_vlan_id){
                vty_out(vty,"igmp channel %d group %d.%d.%d.%d to %d.%d.%d.%d name %s %s"
                    , k+1
                    , shm_channel->channel_cfg[k].igmp_groupadd_start_ip>>24
                    , (shm_channel->channel_cfg[k].igmp_groupadd_start_ip>>16)&0x000000ff
                    , (shm_channel->channel_cfg[k].igmp_groupadd_start_ip>>8)&0x000000ff
                    , shm_channel->channel_cfg[k].igmp_groupadd_start_ip &0x000000ff
                    , shm_channel->channel_cfg[k].igmp_groupadd_end_ip>>24
                    , (shm_channel->channel_cfg[k].igmp_groupadd_end_ip>>16)&0x000000ff
                    , (shm_channel->channel_cfg[k].igmp_groupadd_end_ip>>8)&0x000000ff
                    , shm_channel->channel_cfg[k].igmp_groupadd_end_ip &0x000000ff
                    , shm_channel->channel_cfg[k].igmp_groupaddr_name
                    ,VTY_NEWLINE);
            }
        } 
        
        vty_out(vty,"exit %s",VTY_NEWLINE);
        
    }

    vty_out(vty,"exit %s",VTY_NEWLINE);

SHM_DATACH:    
    shmdt((void *)shm);
    shmdt((void *)shm_channel);

SHM_REMOVE:    
    shmctl(shmid, IPC_RMID, 0);    
    shmctl(shmid_channel, IPC_RMID, 0);  

DIRECT_EXIT:

    vty_out(vty, "!%s", VTY_NEWLINE);
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("igmp_mcast_config_write done!");
    #endif
    
    return 1;   
}



int switch_igmp_mcast_config_write(struct vty *vty){

    igmp_mcast_config_write(vty);
    return 1;
}

DEFUN (vty_btv_igmp_show_running_config_all,
    vty_btv_igmp_show_running_config_all_cmd,
    "show running-config btv-igmp",
    CMD_SHOW
    CMD_RUNNING_CONFIG_PROMPT
    CMD_BTV_IGMP_CONFIG_PROMPT)
{

    igmp_mcast_config_write(vty);

    return CMD_SUCCESS;
}


void igmp_cli_init(void)
{

	install_element (CONFIG_NODE, &vty_interface_btv_node_cmd);
	install_element (CONFIG_BTV_NODE, &igmp_control_cmd);  

	install_element (CONFIG_NODE, &vty_btv_igmp_show_running_config_all_cmd);
	install_element (ENABLE_NODE, &vty_btv_igmp_show_running_config_all_cmd);
	install_element (CONFIG_BTV_NODE, &vty_btv_igmp_show_running_config_all_cmd);
	install_element (CONFIG_BTV_NODE, &vty_interface_mcast_vlan_cmd);
        install_element (CONFIG_BTV_NODE, &vty_interface_no_mcast_vlan_cmd);
	//install_element (VLAN_NODE, &show_igmp_groupaddr_information_cmd);

	install_element (VLAN_MCAST_NODE, &igmp_vlan_groupaddr_cmd);
	install_element (VLAN_MCAST_NODE, &no_igmp_vlan_groupaddr_cmd);
	install_element (VLAN_MCAST_NODE, &no_igmp_vlan_groupaddr_by_name_cmd);//Add by sammy@2018/8/21
	install_element (VLAN_MCAST_NODE, &no_igmp_vlan_groupaddr_by_mvlan_id_cmd);
	install_element (CONFIG_BTV_NODE, &no_igmp_vlan_groupaddr_all_cmd);

	install_element (VLAN_MCAST_NODE, &igmp_mode_configure_cmd);       
	install_element (VLAN_MCAST_NODE, &igmp_version_configure_cmd);    

	/*cancel by Sammy@2018/8/31 because group preview not suport now
	//group preview
	install_element (VLAN_MCAST_NODE, &igmp_preview_count_configure_cmd);
	install_element (VLAN_MCAST_NODE, &no_igmp_preview_count_configure_cmd);
	install_element (VLAN_MCAST_NODE, &igmp_preview_cycle_configure_cmd);
	install_element (VLAN_MCAST_NODE, &no_igmp_preview_cycle_configure_cmd);
	install_element (VLAN_MCAST_NODE, &igmp_preview_interval_configure_cmd);
	install_element (VLAN_MCAST_NODE, &no_igmp_preview_interval_configure_cmd);
	install_element (VLAN_MCAST_NODE, &igmp_preview_single_time_configure_cmd);
	install_element (VLAN_MCAST_NODE, &no_igmp_preview_single_time_configure_cmd);
	install_element (VLAN_MCAST_NODE, &igmp_preview_total_time_configure_cmd);
	install_element (VLAN_MCAST_NODE, &no_igmp_preview_total_time_configure_cmd);
	install_element (VLAN_MCAST_NODE, &show_igmp_preview_cmd);  
	*/

	//proxy
	install_element (VLAN_MCAST_NODE, &igmp_proxy_host_ip_configure_cmd);   
	//install_element (VLAN_MCAST_NODE, &igmp_proxy_lastmember_query_interval_configure_cmd);   
	//install_element (VLAN_MCAST_NODE, &no_igmp_proxy_lastmember_query_interval_configure_cmd);   
	install_element (VLAN_MCAST_NODE, &igmp_proxy_query_interval_configure_cmd);   
	install_element (VLAN_MCAST_NODE, &no_igmp_proxy_query_interval_configure_cmd);   
	install_element (VLAN_MCAST_NODE, &igmp_proxy_query_response_configure_cmd);   
	install_element (VLAN_MCAST_NODE, &no_igmp_proxy_query_response_configure_cmd);   
	install_element (VLAN_MCAST_NODE, &igmp_proxy_robust_variant_configure_cmd);   
	install_element (VLAN_MCAST_NODE, &no_igmp_proxy_robust_variant_configure_cmd);   
	install_element (VLAN_MCAST_NODE, &igmp_proxy_router_ip_configure_cmd);   
	//zon_igmp_vlan_port_add_configure_cmd
	//zon_no_igmp_vlan_port_add_configure_cmd
	install_element (VLAN_MCAST_NODE, &show_igmp_address_cmd);   
	install_element (CONFIG_BTV_NODE, &show_igmp_address_cmd); 
	//cancel by Sammy@2018/8/31
	//install_element (VLAN_MCAST_NODE, &igmp_snooping_group_addr_show_cmd);  


	//install_element (VLAN_MCAST_NODE, &show_igmp_groupaddr_information_cmd);   
	install_element (CONFIG_BTV_NODE, &show_igmp_configuration_cmd);       
	install_element (VLAN_MCAST_NODE, &show_igmp_configuration_cmd);   


	install_element (VLAN_MCAST_NODE, &igmp_vlan_port_add_configure_cmd);   
	install_element (VLAN_MCAST_NODE, &show_igmp_vlan_port_configure_cmd);   
	install_element (VLAN_MCAST_NODE, &igmp_vlan_port_delete_configure_cmd);   
	install_element (VLAN_MCAST_NODE, &igmp_proxy_mac_configure_cmd);

	//Added by Sriram@2023/4/25
	install_element (COMMON_NODE, &vty_btv_igmp_show_running_config_all_cmd);
	install_element (COMMON_NODE, &show_igmp_address_cmd);
	install_element (COMMON_NODE, &show_igmp_configuration_cmd);
	install_element (COMMON_NODE, &show_igmp_vlan_port_configure_cmd);
	install_element (COMMON_NODE, &vty_btv_igmp_show_running_config_all_cmd);
	install_element (COMMON_NODE, &vty_btv_igmp_show_running_config_all_cmd);
	install_element (COMMON_NODE, &show_igmp_address_cmd);
	install_element (COMMON_NODE, &show_igmp_configuration_cmd);
	install_element (COMMON_NODE, &show_igmp_vlan_port_configure_cmd);

#if 0	//masked by YCM @20190304
	//added by bert.lee
	install_element (CONFIG_BTV_NODE, &mld_snooping_state_set_cmd);   
	install_element (CONFIG_BTV_NODE, &mld_snooping_state_get_cmd);
#endif	//ended

	return;
}

