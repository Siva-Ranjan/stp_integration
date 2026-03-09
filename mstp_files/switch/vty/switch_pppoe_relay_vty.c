/*
 * FileName:         -switch_igmp_vty.c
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
#include <app_global.h>

#include <app_types.h>
#include <port_parse.h>
#include <cmd_help.h>
#include <switch_err.h>
#include <vty_switch_err.h>
#include <ipc_global.h>

#include <switch_cmd.h>

#include <sw_pppoe_relay.h>
#include <port_parse.h>

DEFUN(pppoe_relay_ability_config, 
    pppoe_relay_ability_config_cmd,
    "pppoe-relay (enable|disable)",
    CMD_L3_PPPOE_RELAY
    "Enable\n"
    "Disable\n")
{

    bool ctrl_flag;
    int rv = IPC_OK;
    pppoe_relay_msg msg;


    memset(&msg,0x00,sizeof(pppoe_relay_msg));
    if(!strcmp(argv[0], "enable")){
        ctrl_flag = TRUE;
    }else{
        ctrl_flag = FALSE;
    }
    
    if(CONFIG_NODE == vty->node){
        rv = sw_bsp_pppoe_relay_able(ctrl_flag);
        if(rv){
            vty_out(vty, "  Error, Configuring fails.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }
    else{

#ifdef XGE_SUPPORT
        if(GPON_OLT_NODE == vty->node){
            msg.flag = PPPOE_RELAY_SET_PORT_PON_CONF;
            msg.port_id = vty->env.pon_port_id;
        }
        else if (GE_NODE == vty->node){
            msg.flag = PPPOE_RELAY_SET_PORT_GE_CONF;
            msg.port_id = vty->env.ge_port_id;
        }
        else{
            msg.flag = PPPOE_RELAY_SET_PORT_XGE_CONF;
            msg.port_id = vty->env.xge_port_id;
        }
#else
         if(GPON_OLT_NODE == vty->node){
            msg.flag = PPPOE_RELAY_SET_PORT_PON_CONF;
            msg.port_id = vty->env.pon_port_id;
        }
        else {
            msg.flag = PPPOE_RELAY_SET_PORT_GE_CONF;
            msg.port_id = vty->env.ge_port_id;
        }
#endif
        msg.msg_data[0] = ctrl_flag;
        rv = sw_bsp_pppoe_relay_set_port_able(msg);
        if(rv){
            vty_out(vty, "  Error, Configuring fails.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }
    
    return CMD_SUCCESS;
}


DEFUN(pppoe_relay_type_config, 
    pppoe_relay_type_config_cmd,
    "pppoe-relay type (standard|huawei|self-defined)",
    CMD_L3_PPPOE_RELAY
    "Type of pppoe-relay\n"
    "TR-101 standard\n"
    "Huawei BRAS\n"
    "Self defined\n")
{

    int rv = IPC_OK;
    pppoe_relay_conf p_conf;
    pppoe_relay_msg msg;
    
    memset(&p_conf, 0x00, sizeof(pppoe_relay_conf));
    memset(&msg, 0x00, sizeof(pppoe_relay_msg));
    
    if(!strcmp(argv[0], "standard")){
        p_conf.p_type = PPPOE_RELAY_TYPE_STANDARD;
    }else if(!strcmp(argv[0], "huawei")){
        p_conf.p_type = PPPOE_RELAY_TYPE_HUAWEI;
    }else{
        p_conf.p_type = PPPOE_RELAY_TYPE_SELF;
    }

    msg.flag = PPPOE_RELAY_SET_TYPE;
    memcpy(msg.msg_data,&p_conf,sizeof(pppoe_relay_conf));
    
    rv = sw_bsp_pppoe_relay_set_conf(msg);
    if(rv){
        vty_out(vty, "  Error, Configuring fails.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}


DEFUN(pppoe_relay_format_config, 
    pppoe_relay_format_config_cmd,
    "pppoe-relay format (ascii|binary)",
    CMD_L3_PPPOE_RELAY
    "Format of pppoe-relay\n"
    "Use ascii code format\n"
    "Use binary format\n")
{

    int rv = IPC_OK;
    pppoe_relay_conf p_conf;
    pppoe_relay_msg msg;
    
    memset(&p_conf, 0x00, sizeof(pppoe_relay_conf));
    memset(&msg, 0x00, sizeof(pppoe_relay_msg));
    
    if(!strcmp(argv[0], "binary")){
        p_conf.p_format = PPPOE_RELAY_FORMAT_BIN;
    }else{
        p_conf.p_format = PPPOE_RELAY_FORMAT_ASCII;
    }

    msg.flag = PPPOE_RELAY_SET_FORMAT;
    memcpy(msg.msg_data,&p_conf,sizeof(pppoe_relay_conf));
    
    rv = sw_bsp_pppoe_relay_set_conf(msg);
    if(rv){
        vty_out(vty, "  Error, Configuring fails.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}

DEFUN(pppoe_relay_delimiter_config, 
    pppoe_relay_delimiter_config_cmd,
    "pppoe-relay delimiter (colon|dot|slash|space)",
    CMD_L3_PPPOE_RELAY
    "Delimiter of pppoe-relay\n"
    "Use colon delimiter\n"
    "Use dot delimiter\n"
    "Use slash delimiter\n"
    "Use space delimiter\n")
{

    int rv = IPC_OK;
    pppoe_relay_conf p_conf;
    pppoe_relay_msg msg;
    
    memset(&p_conf, 0x00, sizeof(pppoe_relay_conf));
    memset(&msg, 0x00, sizeof(pppoe_relay_msg));
    
    if(!strcmp(argv[0], "colon")){
        p_conf.p_delimiter = PPPOE_RELAY_DELIMITER_COLON;
    }else if(!strcmp(argv[0], "dot")){
        p_conf.p_delimiter = PPPOE_RELAY_DELIMITER_DOT;
    }else if(!strcmp(argv[0], "slash")){
        p_conf.p_delimiter = PPPOE_RELAY_DELIMITER_SLASH;
    }else{
        p_conf.p_delimiter = PPPOE_RELAY_DELIMITER_SPACE;
    }

    msg.flag = PPPOE_RELAY_SET_DELIMITER;
    memcpy(msg.msg_data,&p_conf,sizeof(pppoe_relay_conf));
    
    rv = sw_bsp_pppoe_relay_set_conf(msg);
    if(rv){
        vty_out(vty, "  Error, Configuring fails.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}

DEFUN(pppoe_relay_port_strategy_set, 
    pppoe_relay_port_strategy_set_cmd,
    "pppoe-relay strategy (drop|keep|replace)",
    CMD_L3_PPPOE_RELAY
    "Strategy of pppoe-relay\n"
    "Drop packet\n"
    "Keep packet\n"
    "Replace packet\n")
{

    int rv = IPC_OK;
    pppoe_relay_msg msg;
    int port=0, stra=0;
    memset(&msg, 0x00, sizeof(pppoe_relay_msg));
    
    if(!strcmp(argv[0], "drop")){
        msg.msg_data[0] = PPPOE_RELAY_STRATEGY_DROP;
    }else if(!strcmp(argv[0], "keep")){
        msg.msg_data[0] = PPPOE_RELAY_STRATEGY_KEEP;
    }else{
        msg.msg_data[0] = PPPOE_RELAY_STRATEGY_REPLACE;
    }
    
#ifdef XGE_SUPPORT
    if(GPON_OLT_NODE == vty->node){
        msg.flag = PPPOE_RELAY_SET_PORT_PON_CONF;
        msg.port_id = vty->env.pon_port_id;
    }
    else if (GE_NODE == vty->node){
        msg.flag = PPPOE_RELAY_SET_PORT_GE_CONF;
        msg.port_id = vty->env.ge_port_id;
    }
    else{
        msg.flag = PPPOE_RELAY_SET_PORT_XGE_CONF;
        msg.port_id = vty->env.xge_port_id;
    }
#else
     if(GPON_OLT_NODE == vty->node){
        msg.flag = PPPOE_RELAY_SET_PORT_PON_CONF;
        msg.port_id = vty->env.pon_port_id;
    }
    else {
        msg.flag = PPPOE_RELAY_SET_PORT_GE_CONF;
        msg.port_id = vty->env.ge_port_id;
    }
#endif
        
    rv = sw_bsp_pppoe_relay_set_port_strategy(msg);
    if(rv){
        vty_out(vty, "  Error, Configuring fails.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}

DEFUN(pppoe_relay_cid_set, 
    pppoe_relay_cid_set_cmd,
    "pppoe-relay circuit-id STRING",
    CMD_L3_PPPOE_RELAY
    "Circuit-id\n"
    "<1-127>   Keywords include: clientmac, hostname, switchmac, frame, slot, port, vlan," 
                "onu-id, onu-sn, gemport. A valid example: %clientmac.%hostname"
                ":%switchmac\n")
{

    int rv = IPC_OK;
    pppoe_relay_msg msg;
    int len = 0;
    memset(&msg, 0x00, sizeof(pppoe_relay_msg));
    
    msg.port_id = vty->env.pon_port_id;
    len = strlen(argv[0]);    
    if(len>=PPPOE_CID_MAX_LEN){
        vty_out(vty, "  Error, String len is error.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
        
    msg.flag = strlen(argv[0]);             //len
    memcpy(msg.msg_data,argv[0],strlen(argv[0]));
    
    rv = sw_bsp_pppoe_relay_set_port_cid(msg);
    if(rv){
        vty_out(vty, "  Error, Configuring fails.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}



    

DEFUN(pppoe_relay_show_config, 
    pppoe_relay_show_config_cmd,
    "show pppoe-relay inforation",
    CMD_SHOW
    CMD_L3_PPPOE_RELAY
    CMD_L3_PPPOE_RELAY_CONF)
{
    void *shm = NULL;    
    int shmid = -1;
    int rv = IPC_OK,i=0;
    pppoe_relay_conf *p_conf = NULL;
    pppoe_relay_msg msg;
    
    memset(&msg, 0x00, sizeof(pppoe_relay_msg));

    shmid = shmget((key_t)KEY_SW_PPPOE_RELAY_CONFIG, sizeof(pppoe_relay_conf), IPC_CREAT|0666);
    if (-1 == shmid){
        goto DIRECT_EXIT;             
    }
    shm = shmat(shmid, NULL, 0);
    if (-1 == (int)shm){
        goto SHM_REMOVE;          
    }
    
    rv = sw_bsp_pppoe_relay_get_conf(&msg);
    if(rv){
        vty_out(vty, "  Error, Show configuring fails.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    p_conf = (pppoe_relay_conf *)shm;
    vty_out (vty, "  -------------------------------------------------%s", VTY_NEWLINE);
    vty_out (vty, "  Configuration:%s", VTY_NEWLINE);
    
    vty_out(vty, "   %-28s%s%s %s"
            , "PPPOE-Relay status"
            , ": "
            , (ENABLE == msg.flag)?"Enable":"Disable"
            , VTY_NEWLINE);
    
    vty_out(vty, "   %-28s%s%s %s"
            , "PPPOE-Relay type"
            , ": "
            , (PPPOE_RELAY_TYPE_STANDARD == p_conf->p_type)?"Standard":(PPPOE_RELAY_TYPE_HUAWEI == p_conf->p_type)?"Huawei":"Self-defined"
            , VTY_NEWLINE);
    
    vty_out(vty, "   %-28s%s%s %s"
            , "PPPOE-Relay format"
            , ": "
            , (PPPOE_RELAY_FORMAT_BIN == p_conf->p_format)?"Binary":"Ascii"
            , VTY_NEWLINE);
    vty_out(vty, "   %-28s%s%s %s"
            , "PPPOE-Relay delimiter"
            , ": "
            , (PPPOE_RELAY_DELIMITER_COLON == p_conf->p_delimiter)?"\"'\"":(PPPOE_RELAY_DELIMITER_DOT == p_conf->p_delimiter)?"\".\"":(PPPOE_RELAY_DELIMITER_SLASH == p_conf->p_delimiter)?"\"/\"":"\" \""
            , VTY_NEWLINE);



    vty_out (vty, "  Port Configuration:%s", VTY_NEWLINE);
    for(i=0;i<SYS_PON_PORT_MAX;i++){
        vty_out(vty, "   PON%d:%s",i+1, VTY_NEWLINE);
        vty_out(vty, "   %-28s%s%s %s"
            , "PPPOE-Relay port status"
            , ": "
            , (ENABLE == p_conf->port_able.pon_enable[i])?"Enable":"Disable"
            , VTY_NEWLINE);
        vty_out(vty, "   %-28s%s%s %s"
            , "PPPOE-Relay port strategy"
            , ": "
            , (PPPOE_RELAY_STRATEGY_DROP == p_conf->prt_stra.p_pon[i])?"Drop":(PPPOE_RELAY_STRATEGY_KEEP == p_conf->prt_stra.p_pon[i])?"Keep":"Replace"
            , VTY_NEWLINE);
        
        vty_out(vty, "   %-28s%s%s %s"
            , "PPPOE-Relay port circuit-id"
            , ": "
            , p_conf->pon_cid_data[i]
            , VTY_NEWLINE);

    }
    for(i=0;i<SYS_SW_GE_PORT_MAX;i++){
        vty_out(vty, "   GE%d:%s",i+1, VTY_NEWLINE);
        vty_out(vty, "   %-28s%s%s %s"
            , "PPPOE-Relay port status"
            , ": "
            , (ENABLE == p_conf->port_able.ge_enable[i])?"Enable":"Disable"
            , VTY_NEWLINE);

        /*
        vty_out(vty, "   %-28s%s%s %s"
            , "PPPOE-Relay port strategy"
            , ": "
            , (PPPOE_RELAY_STRATEGY_DROP == p_conf->prt_stra.p_ge[i])?"Drop":(PPPOE_RELAY_STRATEGY_KEEP == p_conf->prt_stra.p_ge[i])?"Keep":"Replace"
            , VTY_NEWLINE);
        */
    }
 #ifdef XGE_SUPPORT 
    for(i=0;i<SYS_SW_XGE_PORT_MAX;i++){
        vty_out(vty, "   XGE%d:%s",i+1, VTY_NEWLINE);
        vty_out(vty, "   %-28s%s%s %s"
            , "PPPOE-Relay port status"
            , ": "
            , (ENABLE == p_conf->port_able.xge_enable[i])?"Enable":"Disable"
            , VTY_NEWLINE);
        /*
        vty_out(vty, "   %-28s%s%s %s"
            , "PPPOE-Relay port strategy"
            , ": "
            , (PPPOE_RELAY_STRATEGY_DROP == p_conf->prt_stra.p_xge[i])?"Drop":(PPPOE_RELAY_STRATEGY_KEEP == p_conf->prt_stra.p_xge[i])?"Keep":"Replace"
            , VTY_NEWLINE);
        */
    }
#endif  
    vty_out (vty, "  -------------------------------------------------%s", VTY_NEWLINE);

    

SHM_DATACH:    
    shmdt(shm);
    
SHM_REMOVE:    
    shmctl(shmid, IPC_RMID, 0);   

DIRECT_EXIT:
    return CMD_SUCCESS;
}


int pppoe_relay_config_write(struct vty    *vty)
{

    void *shm = NULL;    
    int shmid = -1;
    int rv = IPC_OK,i=0;
    pppoe_relay_conf *p_conf = NULL;
    pppoe_relay_msg msg;
    
    memset(&msg, 0x00, sizeof(pppoe_relay_msg));
    
    vty_out(vty,"!%s",VTY_NEWLINE);
    vty_out(vty,"![pppoe_relay]%s",VTY_NEWLINE);
    
    shmid = shmget((key_t)KEY_SW_PPPOE_RELAY_CONFIG, sizeof(pppoe_relay_conf), IPC_CREAT|0666);
    if (-1 == shmid){
        goto DIRECT_EXIT;             
    }
    shm = shmat(shmid, NULL, 0);
    if (-1 == (int)shm){
        goto SHM_REMOVE;          
    }
    

    
    rv = sw_bsp_pppoe_relay_get_conf(&msg);
    if(rv){
        //vty_out(vty, "  Error, Show configuring fails.%s", VTY_NEWLINE);
        return 1;
    }
    p_conf = (pppoe_relay_conf *)shm;

    if(ENABLE == msg.flag){
        vty_out(vty,"pppoe-relay enable %s",VTY_NEWLINE);
    }
    
  
    /*
    vty_out(vty, "   %-28s%s%s %s"
            , "PPPOE-Relay type"
            , ": "
            , (PPPOE_RELAY_TYPE_STANDARD == p_conf->p_type)?"Standard":(PPPOE_RELAY_TYPE_HUAWEI == p_conf->p_type)?"Huawei":"Self-defined"
            , VTY_NEWLINE);
    
    vty_out(vty, "   %-28s%s%s %s"
            , "PPPOE-Relay format"
            , ": "
            , (PPPOE_RELAY_FORMAT_BIN == p_conf->p_format)?"Binary":"Ascii"
            , VTY_NEWLINE);
    vty_out(vty, "   %-28s%s%s %s"
            , "PPPOE-Relay delimiter"
            , ": "
            , (PPPOE_RELAY_DELIMITER_COLON == p_conf->p_delimiter)?"\"'\"":(PPPOE_RELAY_DELIMITER_DOT == p_conf->p_delimiter)?"\".\"":(PPPOE_RELAY_DELIMITER_SLASH == p_conf->p_delimiter)?"\"/\"":"\" \""
            , VTY_NEWLINE);
    */


    for(i=0;i<SYS_PON_PORT_MAX;i++){
        
        if(ENABLE == p_conf->port_able.pon_enable[i]){
            
            vty_out(vty,"interface gpon-olt 0/%d %s",i+1,VTY_NEWLINE);
            vty_out(vty,"pppoe-relay enable  %s",VTY_NEWLINE);

            if(PPPOE_RELAY_STRATEGY_DROP == p_conf->prt_stra.p_pon[i])
                vty_out(vty,"pppoe-relay strategy drop  %s",VTY_NEWLINE);
            if(PPPOE_RELAY_STRATEGY_REPLACE == p_conf->prt_stra.p_pon[i])
                vty_out(vty,"pppoe-relay strategy replace  %s",VTY_NEWLINE);
            if(PPPOE_RELAY_STRATEGY_KEEP == p_conf->prt_stra.p_pon[i])   
                vty_out(vty,"pppoe-relay strategy keep  %s",VTY_NEWLINE);
            //print_debug("len=%d",strlen(p_conf->pon_cid_data[i]));
            if(strlen(p_conf->pon_cid_data[i])>0){
                //if(strcmp(p_conf->pon_cid_data[i],"--")){
                vty_out(vty,"pppoe-relay circuit-id %s %s",p_conf->pon_cid_data[i],VTY_NEWLINE);
                //}
            }
            vty_out(vty,"exit %s",VTY_NEWLINE);
        }       
       
        
    }
    for(i=0;i<SYS_SW_GE_PORT_MAX;i++){
        
        
        if(ENABLE == p_conf->port_able.ge_enable[i]){
            vty_out(vty,"interface ge 0/%d %s",i+1,VTY_NEWLINE);
            vty_out(vty,"pppoe-relay enable  %s",VTY_NEWLINE);
            vty_out(vty,"exit %s",VTY_NEWLINE);
        }
        
        

    }
#ifdef XGE_SUPPORT
    for(i=0;i<SYS_SW_XGE_PORT_MAX;i++){ 

        if(ENABLE == p_conf->port_able.xge_enable[i]){
            vty_out(vty,"interface ge 0/%d %s",i+1,VTY_NEWLINE);
            vty_out(vty,"pppoe-relay enable  %s",VTY_NEWLINE);
            vty_out(vty,"exit %s",VTY_NEWLINE);
        }
        
    }
#endif

    vty_out(vty,"!%s",VTY_NEWLINE);    

SHM_DATACH:    
    shmdt(shm);
    
SHM_REMOVE:    
    shmctl(shmid, IPC_RMID, 0);   

DIRECT_EXIT:
    return 1;


}








DEFUN(sw_sdk_debug_flag_config, 
    sw_sdk_debug_flag_config_cmd,
    "cliout-debug (enable|disable)",
    "Debug of swsdk cliout.\n"
    "Enable\n"
    "Disable\n")
{

    bool ctrl_flag;
    int rv = IPC_OK;
    pppoe_relay_msg msg;


    memset(&msg,0x00,sizeof(pppoe_relay_msg));
    if(!strcmp(argv[0], "enable")){
        msg.flag = ENABLE;
    }else{
        msg.flag = DISABLE;
    }

    rv = sw_bsp_sdk_cliout_debug(&msg);
    if(rv){
        vty_out(vty, "  Error, Configuring fails.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}











    
void switch_pppoe_relay_vty_init(void)
{

	//install_element (CONFIG_NODE,  &pppoe_relay_ability_config_cmd);
	//install_element (CONFIG_NODE,  &pppoe_relay_type_config_cmd);
	//install_element (CONFIG_NODE,  &pppoe_relay_format_config_cmd);
	//install_element (CONFIG_NODE,  &pppoe_relay_delimiter_config_cmd);

	//port config
	install_element (GPON_OLT_NODE,  &pppoe_relay_ability_config_cmd);
	install_element (GE_NODE,  &pppoe_relay_ability_config_cmd);
	install_element (GPON_OLT_NODE,  &pppoe_relay_port_strategy_set_cmd);
	//install_element (GE_NODE,  &pppoe_relay_port_strategy_set_cmd);
#ifdef XGE_SUPPORT
	install_element (XGE_NODE,  &pppoe_relay_ability_config_cmd);
	//install_element (XGE_NODE,  &pppoe_relay_port_strategy_set_cmd);
	install_element (XGE_NODE,  &pppoe_relay_show_config_cmd);  
#endif

	install_element (GPON_OLT_NODE,  &pppoe_relay_cid_set_cmd);  

	install_element (CONFIG_NODE,  &pppoe_relay_show_config_cmd); 
	install_element (GPON_OLT_NODE,  &pppoe_relay_show_config_cmd);  
	install_element (GE_NODE,  &pppoe_relay_show_config_cmd);  



	/*
	   install_element (VLAN_NODE,  &pppoe_relay_service_ip_config_cmd);

	   install_element (VLAN_NODE,  &pppoe_relay_client_ip_config_cmd);
	   install_element (VLAN_NODE,  &pppoe_relay_service_tag_config_cmd);
	   install_element (VLAN_NODE,  &pppoe_relay_show_config_cmd);
	   install_element (VLAN_NODE,  &pppoe_relaye_enable_config_cmd);
	   install_element (VLAN_NODE,  &pppoe_relay_pc_tag_config_cmd);
	   install_element (VLAN_NODE,  &pppoe_relaye_remove_config_cmd);
	   */


	//Add by sammy@2019/1/14
	install_element (DEBUG_NODE,  &sw_sdk_debug_flag_config_cmd);  

	//Added by Sriram@2023/4/25
	install_element (COMMON_NODE,  &pppoe_relay_show_config_cmd);


}





