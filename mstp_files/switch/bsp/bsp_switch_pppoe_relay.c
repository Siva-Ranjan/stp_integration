/*
 * FileName:         -bsp_switch_igmp.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           King Zhu,  Date: 2018-03-20
 * 
 */


#include <app_types.h>
#include <ipc_global.h>
#include <switch_cmd.h>
#include <sw_pppoe_relay.h>


int sw_bsp_pppoe_relay_able(bool able)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    pppoe_relay_msg msg;
    
    memset(&msg, 0x00, sizeof(pppoe_relay_msg));
    msg.action = CMD_SWITCH_PPPOE_REALY_CTRL_ABLE;
    msg.msg_data[0] = able;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_L3_PPPOE_RELAY
                    , (char *)&msg, sizeof(pppoe_relay_msg), &rc);
    if(rv) 
        return rv;
    return (int)rc;
}

int sw_bsp_pppoe_relay_set_port_able(pppoe_relay_msg msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;

    msg.action = CMD_SWITCH_PPPOE_REALY_SET_PORT_ABLE;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_L3_PPPOE_RELAY
                    , (char *)&msg, sizeof(pppoe_relay_msg), &rc);
    if(rv) 
        return rv;
    return (int)rc;
}



int sw_bsp_pppoe_relay_set_conf(pppoe_relay_msg msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;

    msg.action = CMD_SWITCH_PPPOE_REALY_SET_CONF;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_L3_PPPOE_RELAY
                    , (char *)&msg, sizeof(pppoe_relay_msg), &rc);
    if(rv) 
        return rv;
    return (int)rc;
}

int sw_bsp_pppoe_relay_get_conf(pppoe_relay_msg* msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    unsigned int rcv_len;
    
    msg->action = CMD_SWITCH_PPPOE_REALY_GET_CONF;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_L3_PPPOE_RELAY
                    , (char *)msg, sizeof(pppoe_relay_msg)
                    , (char *)msg, &rcv_len
                    , &rc);
    if(rv) 
        return rv;
    return (int)rc;
}

int sw_bsp_pppoe_relay_set_port_strategy(pppoe_relay_msg msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;

    msg.action = CMD_SWITCH_PPPOE_REALY_SET_PORT_STRATEGY;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_L3_PPPOE_RELAY
                    , (char *)&msg, sizeof(pppoe_relay_msg), &rc);
    if(rv) 
        return rv;
    return (int)rc;
}



int sw_bsp_pppoe_relay_set_port_cid(pppoe_relay_msg msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;

    msg.action = CMD_SWITCH_PPPOE_REALY_SET_CID;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_L3_PPPOE_RELAY
                    , (char *)&msg, sizeof(pppoe_relay_msg), &rc);
    if(rv) 
        return rv;
    return (int)rc;
}



//Add by sammy@2019/1/14
int sw_bsp_sdk_cliout_debug(pppoe_relay_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    if(NULL == msg)
        return RT_ERR;
    
    msg->action = CMD_SWITCH_SDK_CLI_PRINT_FLAG_SET;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_L3_PPPOE_RELAY
                    , (char *)msg, sizeof(pppoe_relay_msg), &rc);
    if(rv) 
        return rv;
    return (int)rc;
}






