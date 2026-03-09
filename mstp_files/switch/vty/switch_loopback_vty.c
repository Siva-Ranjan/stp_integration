/*
 * FileName:         -switch_link_aggregation.c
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
#include <sw_loopback.h>


DEFUN(sw_loopback_detection_enable,
    sw_loopback_detection_enable_cmd,
    "loopback (enable|disable)",
    "Loopback detection\n"
    "Enable\n"
    "Disable\n")
{
    int rv = CMD_SUCCESS;
    sw_loopback_msg msg = {0};

    if(!strcmp("enable",argv[0])){
        msg.flag = ENABLE;
    }else{
        msg.flag = DISABLE;
    }
    
    msg.action = CMD_SWITCH_LOOPBACK_DETECTION_ENABLE_SET;
    rv =  sw_bsp_loopback_config(&msg);
    if(rv){
        vty_out(vty, "   Error: Set loopback detection fail. %s",  VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN(sw_loopback_detection_port_enable,
    sw_loopback_detection_port_enable_cmd,
    "loopback (ge "CMD_GE_PORT_STR"|xge "CMD_XGE_PORT_STR") enable",
    "Loopback detection\n"
    "Port <id> enable\n")
{
    int rv = CMD_SUCCESS;
    int port_id = 0;
    sw_loopback_msg msg = {0};
    
    port_id = atoi(argv[1]);
    if(!strcmp(argv[0], "ge")){
         msg.port_id = port_id + SYS_PON_PORT_MAX;
    }
    else{
        msg.port_id = port_id + SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX;
    }
    msg.flag = ENABLE;
    msg.action = CMD_SWITCH_LOOPBACK_DETECTION_PORT_ENABLE_SET;
    rv =  sw_bsp_loopback_config(&msg);
    if(rv){
        vty_out(vty, "   Error: Set loopback detection fail. %s",  VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    return CMD_SUCCESS;
}

DEFUN(sw_loopback_detection_tx_interval,
    sw_loopback_detection_tx_interval_cmd,
    "loopback polling-interval <1-10>",
    "Loopback detection\n"
    "Polling interval\n"
    "1-10 Second.\n")
{
    int rv = CMD_SUCCESS;
    sw_loopback_msg msg = {0};

    msg.tx_interval  = atoi(argv[0]);
    msg.action = CMD_SWITCH_LOOPBACK_DETECTION_TX_INTERVAL_SET;
    
    rv =  sw_bsp_loopback_config(&msg);
    if(rv){
        vty_out(vty, "   Error: Set loopback detection fail. %s",  VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN(sw_loopback_detection_rx_interval,
    sw_loopback_detection_rx_interval_cmd,
    "loopback recovery-interval <1-6000>",
    "Loopback detection\n"
    "Recovery interval\n"
    "1-6000 Second.\n")
{
    int rv = CMD_SUCCESS;
    sw_loopback_msg msg = {0};

    msg.rx_interval  = atoi(argv[0]);
    msg.action = CMD_SWITCH_LOOPBACK_DETECTION_RX_INTERVAL_SET;
    
    rv =  sw_bsp_loopback_config(&msg);
    if(rv){
        vty_out(vty, "   Error: Set loopback detection fail. %s",  VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN (sw_loopback_detection_mode,
       sw_loopback_detection_mode_cmd,
       "loopback recovery-mode (auto|manual)",
       "Loopback detection\n" "Auto\n" "Manual\n")
{
    int rv = CMD_SUCCESS;
    sw_loopback_msg msg = { 0 };

    if (!strcmp ("auto", argv[0])){
        msg.rx_mode = AUTO;
    }
    else{
        msg.rx_mode = MANUAL;
    }

    msg.action = CMD_SWITCH_LOOPBACK_DETECTION_MODE_SET;
    rv = sw_bsp_loopback_config (&msg);
    if (rv){
        vty_out (vty, "   Error: Set loopback detection fail. %s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    return CMD_SUCCESS;
}

DEFUN(sw_loopback_detection_show_cfg,
    sw_loopback_detection_show_cfg_cmd,
    "show loopback-info",
    CMD_SHOW
    "Loopback detection information\n")
{
    int rv = CMD_SUCCESS;
    sw_loopback_msg msg = {0};

    msg.rx_mode = AUTO;
    msg.action = CMD_SWITCH_LOOPBACK_DETECTION_CFG_SHOW;    
    rv =  sw_bsp_loopback_get_config(&msg);
    if(rv){
        vty_out(vty, "   Error: Show loopback detection  fail. %s",  VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    vty_out(vty, "  ----------------------------------------%s", VTY_NEWLINE);
    vty_out(vty, "  Loopback detection status  : %s %s",
                    (ENABLE == msg.flag ? "Enable" : "Disable") , VTY_NEWLINE);
    vty_out(vty, "  Polling interval(S)        : %d %s", msg.tx_interval, VTY_NEWLINE);
    if(msg.rx_mode == AUTO){
        vty_out(vty, "  Recovery interval(S)       : %d %s", msg.rx_interval, VTY_NEWLINE);
    }
    vty_out(vty, "  Recovery mode       : %s %s",
                    (AUTO == msg.rx_mode ? "Auto" : "Manual"), VTY_NEWLINE);
    vty_out(vty, "  ----------------------------------------%s", VTY_NEWLINE);

    return CMD_SUCCESS;
}

DEFUN (vty_loopback_detection_show_running_config,
        vty_loopback_detection_show_running_config_cmd,
        "show running-config loopback",
        CMD_SHOW
        CMD_RUNNING_CONFIG_PROMPT
        CMD_LOOPBACK_CONFIG_PROMPT)
{
    switch_loopback_detection_config_write(vty);
    return CMD_SUCCESS;
}


int switch_loopback_detection_config_write(struct vty* vty)
{
    sw_loopback_msg msg = {0};
    int rv = 0;

    msg.action = CMD_SWITCH_LOOPBACK_DETECTION_CFG_SHOW;
    rv = sw_bsp_loopback_get_config(&msg);
    if (rv) {
        vty_out(vty, "Error: Unable to retrieve loopback config.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    vty_out(vty, "%s", VTY_NEWLINE);
    vty_out(vty, "! %s", VTY_NEWLINE);
    vty_out(vty, "![Loopback configuration]%s", VTY_NEWLINE);
    vty_out(vty, "! %s", VTY_NEWLINE);

    if (ENABLE == msg.flag) {                                                   
        vty_out(vty, "loopback enable%s", VTY_NEWLINE);               
        vty_out(vty, "loopback polling-interval %d %s", msg.tx_interval, VTY_NEWLINE);

        if (msg.rx_mode == AUTO) {                                              
            vty_out(vty, "loopback recovery-interval %d %s", msg.rx_interval, VTY_NEWLINE);
        }                                                                       

        vty_out(vty, "loopback recovery-mode %s%s",                            
                (AUTO == msg.rx_mode ? "auto" : "manual"), VTY_NEWLINE);        
    }  

    vty_out(vty, "! %s", VTY_NEWLINE);

    return CMD_SUCCESS;

}

void switch_loopback_detection_vty_init()
{

	install_element (CONFIG_NODE, &sw_loopback_detection_enable_cmd);
    install_element (CONFIG_NODE, &sw_loopback_detection_port_enable_cmd);
	install_element (CONFIG_NODE, &sw_loopback_detection_tx_interval_cmd);
	install_element (CONFIG_NODE, &sw_loopback_detection_rx_interval_cmd);
    install_element (CONFIG_NODE, &sw_loopback_detection_mode_cmd);
	install_element (CONFIG_NODE, &sw_loopback_detection_show_cfg_cmd);
    install_element (CONFIG_NODE, &vty_loopback_detection_show_running_config_cmd);
    install_element (COMMON_NODE, &vty_loopback_detection_show_running_config_cmd);

	//Added by Sriram@2023/4/25
	install_element (COMMON_NODE, &sw_loopback_detection_show_cfg_cmd);


	return;
}


