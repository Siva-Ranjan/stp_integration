/*
 * FileName:         -bsp_switch_rstp.c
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
#include <sw_rstp.h>


int bsp_rstp_enable_disable_set(void *data)
{
	
	int rv = RT_OK;
	ipc_t rc = 0;
	
	sw_rstp_msg *rstp_msg = NULL;
	rstp_msg = (sw_rstp_msg *) data;
	
	rstp_msg->action = CMD_SWITCH_RSTP_EN_DIS;	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_RSTP
					, (u8_t *)rstp_msg, sizeof(sw_rstp_msg), &rc);
	if(rv) return rv;
	return (int)rc;
}

bsp_mstp_enable_set(void *data)
{

    int rv = RT_OK;
    ipc_t rc = 0;
    sw_rstp_msg *mstp_msg = NULL;

    mstp_msg = (sw_rstp_msg *)data;

    //printf("MSTP Enable Action: %d\n", mstp_msg->rsv);

    mstp_msg->action = CMD_SWITCH_MSTP_EN_DIS;

    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_RSTP, (u8_t *)mstp_msg, sizeof(sw_rstp_msg), &rc);


    if (rv) {
        return rv;
    }

    /*if (rc != RT_OK) {
        printf("Error: sw_mstp_param_init() failed, rc=%d\n", rc);
        return (int)rc;
    }*/
    return (int)rc;
}

int bsp_rstp_hold_time_set(void *data)
{

	int rv = RT_OK;
	ipc_t rc = 0;

	sw_rstp_msg *rstp_msg = NULL;
	rstp_msg = (sw_rstp_msg *) data;

	rstp_msg->action = CMD_SWITCH_RSTP_HOLD_TIME_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_RSTP
					, (u8_t *)rstp_msg, sizeof(sw_rstp_msg), &rc);
	if(rv) return rv;
	return (int)rc;

}


int bsp_rstp_timer_set(void *data)
{

	int rv = RT_OK;
	ipc_t rc = 0;

	sw_rstp_msg *rstp_msg = NULL;
	rstp_msg = (sw_rstp_msg *) data;

	rstp_msg->action = CMD_SWITCH_RSTP_TIMER_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_RSTP
					, (u8_t *)rstp_msg, sizeof(sw_rstp_msg), &rc);
	if(rv) return rv;
	return (int)rc;

}

int bsp_rstp_conf_show(void *data)
{
	
	int rv = RT_OK;
	ipc_t rc = 0;	
	int len = sizeof(sw_rstp_msg);
	
	sw_rstp_msg *rstp_msg = NULL;
	rstp_msg = (sw_rstp_msg *)data;
	
	rstp_msg->action = CMD_SWITCH_RSTP_CONF_SHOW;
	
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_RSTP
                    , (u8_t *)rstp_msg, len
                    , (u8_t *)rstp_msg, &len
                    , &rc);
	PRINT_LOG(PRINT_VAL, "rv[%d]", rv);
	if(rv) return rv;
	return (int)rc;
}

/* Added by Anthony@20180728 */
int bsp_rstp_priority_set(void* data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_rstp_msg *rstp_msg = NULL;
	rstp_msg = (sw_rstp_msg *) data;

	rstp_msg->action = CMD_SWITCH_RSTP_BRIDGE_PRIORITY_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_RSTP
					, (u8_t *)rstp_msg, sizeof(sw_rstp_msg), &rc);
	if(rv) return rv;
	return (int)rc;
}

int bsp_rstp_port_cost_set(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_rstp_msg *rstp_msg = NULL;
	rstp_msg = (sw_rstp_msg *) data;

	rstp_msg->action = CMD_SWITCH_RSTP_PORT_COST_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_RSTP
					, (u8_t *)rstp_msg, sizeof(sw_rstp_msg), &rc);
	if(rv) return rv;
	return (int)rc;
}

int bsp_rstp_edged_set(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_rstp_msg *rstp_msg = NULL;
	rstp_msg = (sw_rstp_msg *) data;

	rstp_msg->action = CMD_SWITCH_RSTP_PORT_EDGED_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_RSTP
					, (u8_t *)rstp_msg, sizeof(sw_rstp_msg), &rc);
	if(rv) return rv;
	return (int)rc;
}

int bsp_rstp_force_ver_set(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_rstp_msg *rstp_msg = NULL;
	rstp_msg = (sw_rstp_msg *) data;

	rstp_msg->action = CMD_SWITCH_RSTP_MODE_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_RSTP
					, (u8_t *)rstp_msg, sizeof(sw_rstp_msg), &rc);
	if(rv) return rv;
	return (int)rc;
}

int bsp_rstp_p2p_set(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_rstp_msg *rstp_msg = NULL;
	rstp_msg = (sw_rstp_msg *) data;

	rstp_msg->action = CMD_SWITCH_RSTP_PORT_P2P_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_RSTP
					, (u8_t *)rstp_msg, sizeof(sw_rstp_msg), &rc);
	if(rv) return rv;
	return (int)rc;
}

int bsp_rstp_port_enable_set(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_rstp_msg *rstp_msg = NULL;
	rstp_msg = (sw_rstp_msg *) data;

	rstp_msg->action = CMD_SWITCH_RSTP_PORT_ENABLE_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_RSTP
					, (u8_t *)rstp_msg, sizeof(sw_rstp_msg), &rc);
	if(rv) return rv;
	return (int)rc;
}

int bsp_rstp_port_prority_set(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_rstp_msg *rstp_msg = NULL;
	rstp_msg = (sw_rstp_msg *) data;

	rstp_msg->action = CMD_SWITCH_RSTP_PORT_PRIORITY_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_RSTP
					, (u8_t *)rstp_msg, sizeof(sw_rstp_msg), &rc);
	if(rv) return rv;
	return (int)rc;
}

int bsp_rstp_transmit_limit_set(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	sw_rstp_msg *rstp_msg = NULL;
	rstp_msg = (sw_rstp_msg *) data;

	rstp_msg->action = CMD_SWITCH_RSTP_PORT_TRANSMIT_LIMIT_SET;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_RSTP
					, (u8_t *)rstp_msg, sizeof(sw_rstp_msg), &rc);
	if(rv) return rv;
	return (int)rc;
}

int bsp_rstp_show_br_info(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;	
	int len = sizeof(sw_rstp_msg);
	
	sw_rstp_msg *rstp_msg = NULL;
	rstp_msg = (sw_rstp_msg *)data;
	
	rstp_msg->action = CMD_SWITCH_RSTP_BR_INFO_SHOW;
	
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_RSTP
                    , (u8_t *)rstp_msg, len
                    , (u8_t *)rstp_msg, &len
                    , &rc);
	PRINT_LOG(PRINT_VAL, "rv[%d]", rv);
	if(rv) return rv;
	return (int)rc;
}

int bsp_rstp_show_if_info(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;	
	int len = sizeof(sw_rstp_msg);
	
	sw_rstp_msg *rstp_msg = NULL;
	rstp_msg = (sw_rstp_msg *)data;
	
	rstp_msg->action = CMD_SWITCH_RSTP_IF_INFO_SHOW;
	
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_RSTP
                    , (u8_t *)rstp_msg, len
                    , (u8_t *)rstp_msg, &len
                    , &rc);
	PRINT_LOG(PRINT_VAL, "rv[%d]", rv);
	if(rv) return rv;
	return (int)rc;
}

int bsp_rstp_show_br_get(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;	
	int len = sizeof(sw_rstp_msg);
	
	sw_rstp_msg *rstp_msg = NULL;
	rstp_msg = (sw_rstp_msg *)data;
	
	rstp_msg->action = CMD_SWITCH_RSTP_BR_INFO_GET;
	
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_RSTP
                    , (u8_t *)rstp_msg, len
                    , (u8_t *)rstp_msg, &len
                    , &rc);
	PRINT_LOG(PRINT_VAL, "rv[%d]", rv);
	if(rv) return rv;
	return (int)rc;
}











