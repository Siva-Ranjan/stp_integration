/*
 * FileName:         -bsp_mac_addr_tab.c Implementation of switch mac address configuration
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           King Zhu,  Date: 2018-03-20
 * 
 */

#include <app_types.h>
#include <port_parse.h>
#include <ipc_global.h>
#include <module_interface.h>
#include <log.h>
#include <sw_mac_table.h>



int sw_bsp_set_mac_age_time(sw_mac_config_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    int len = sizeof(sw_mac_config_msg);

    msg->action = CMD_SWITCH_MAC_AGE_SET;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_MAC
                    , (u8_t *)msg, sizeof(sw_mac_config_msg)
                    , &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_get_mac_age_time(sw_mac_config_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    int len = sizeof(sw_mac_config_msg);
    msg->action = CMD_SWITCH_MAC_AGE_GET;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_MAC
                    , (u8_t *)msg, len
                    , (u8_t *)msg, &len
                    , &rc);
    if(rv) return rv;
    return (int)rc;
}


int sw_bsp_mac_flush_by_port(void *data)
{
  int rv = RT_OK;
  ipc_t rc = 0;
  int len = sizeof(sw_mac_config_msg);
  	sw_mac_config_msg *msg = NULL;
	msg = (sw_mac_config_msg *)data;
	
	PRINT_LOG(PRINT_VAL, "msg->pbmp:0x%x%x", msg->pbmp.pbmp[1], msg->pbmp.pbmp[0]);
	msg->action = CMD_SWITCH_MAC_FLUSH_BY_PORT;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_MAC
	        , (u8_t *)msg, sizeof(sw_mac_config_msg)
	        , &rc);
	
	if(rv) return rv;
	PRINT_LOG(PRINT_VAL, "rc=%d", rc);
	return (int)rc;
}

int sw_bsp_mac_flush_by_trunk(void *data)
{
  int rv = RT_OK;
  ipc_t rc = 0;	
  int len = sizeof(sw_mac_config_msg);
	
	sw_mac_config_msg *msg = NULL;
	msg = (sw_mac_config_msg *)data;
	msg->action = CMD_SWITCH_MAC_FLUSH_BY_PORT_BY_TRUNK;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_MAC
	        , (u8_t *)msg, sizeof(sw_mac_config_msg)
	        , &rc);

	if(rv) return rv;		
	PRINT_LOG(PRINT_VAL, "rc=%d", rc);
  return (int)rc;
   
}

int sw_bsp_mac_flush_by_vlan(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
		sw_mac_config_msg *msg = NULL;
		msg = (sw_mac_config_msg *)data;
    int len = sizeof(sw_mac_config_msg);

    msg->action = CMD_SWITCH_MAC_FLUSH_BY_VLAN;
		
		PRINT_LOG(PRINT_VAL, "vlanid=%d", msg->vlan_id);
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_MAC
                    , (u8_t *)msg, sizeof(sw_mac_config_msg)
                    , &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_mac_flush_dynamic(sw_mac_addr_tab in)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_mac_config_msg msg;
    int len = sizeof(sw_mac_config_msg);

    memset(&msg, 0x00, sizeof(msg));
    msg.action = CMD_SWITCH_MAC_FLUSH_DYNAMIC;
    memcpy(msg.msg, &in, sizeof(sw_mac_addr_tab));
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_MAC
                    , (u8_t *)&msg, sizeof(sw_mac_config_msg)
                    , &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_mac_flush_static()
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_mac_config_msg msg;
    int len = sizeof(sw_mac_config_msg);

    memset(&msg, 0x00, sizeof(msg));
    msg.action = CMD_SWITCH_MAC_FLUSH_STATIC;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_MAC
                    , (u8_t *)&msg, sizeof(sw_mac_config_msg)
                    , &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_mac_flush_black_hole()
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_mac_config_msg msg;
    int len = sizeof(sw_mac_config_msg);

    memset(&msg, 0x00, sizeof(msg));
    msg.action = CMD_SWITCH_MAC_FLUSH_BLACK_HOLE;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_MAC
                    , (u8_t *)&msg, sizeof(sw_mac_config_msg)
                    , &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_mac_flush_all()
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_mac_config_msg msg;
    int len = sizeof(sw_mac_config_msg);

    memset(&msg, 0x00, sizeof(msg));
    msg.action = CMD_SWITCH_MAC_FLUSH_ALL;
		
		PRINT_LOG(PRINT_VAL, "mac addr flush all action=%d", msg.action);
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_MAC
                    , (u8_t *)&msg, sizeof(sw_mac_config_msg)
                    , &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_mac_move_get_status(u8_t* data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_mac_move_msg msg;
	int len = sizeof(sw_mac_move_msg);	
    memset(&msg, 0x00, sizeof(msg));
    msg.action = CMD_SWITCH_MAC_MOVE_STATUS_GET;
    
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_MAC_MOVE
                    , (u8_t *)&msg, sizeof(sw_mac_move_msg)
                    , (u8_t *)&msg, &len
                    , &rc);
    print_debug("IN BSP rc %d, rv %d , msg.mac_move_sts_rsv %d\n",rc,rv, msg.mac_move_sts_rsv);

    if(rv) return rv;
    *data = msg.mac_move_sts_rsv;
    return (int)rc;
}

int sw_bsp_mac_move_set_unset(u8_t mac_move_sts)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_mac_move_msg msg;
		
    memset(&msg, 0x00, sizeof(msg));
    msg.mac_move_sts = mac_move_sts;
    msg.action = CMD_SWITCH_MAC_MOVE_SET_UNSET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_MAC_MOVE
                    , (u8_t *)&msg, sizeof(sw_mac_move_msg)
                    , &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_port_mac_learn_limit_ena_dis_set(void *data){

	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_mac_config_msg);
	sw_mac_config_msg *msg = NULL;
	msg = (sw_mac_config_msg *)data; 
	msg->action = CMD_SWITCH_MAC_LEARN_LIMIT_EN_DIS_SET;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_MAC
					, (u8_t *)msg, sizeof(sw_mac_config_msg)
					, &rc);
	
	if(rv) return rv;

	return (int)rc;

}

int sw_bsp_port_mac_learn_limit_set(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    int len = sizeof(sw_mac_config_msg);
	sw_mac_config_msg *msg = NULL;
	msg = (sw_mac_config_msg *)data; 
    msg->action = CMD_SWITCH_MAC_LEARN_LIMIT_SET;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_MAC
                    , (u8_t *)msg, sizeof(sw_mac_config_msg)
                    , &rc);
    if(rv) return rv;

    return (int)rc;
}


int sw_bsp_port_mac_learn_limit_get(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;
	int len = sizeof(sw_mac_config_msg);
	sw_mac_config_msg *msg = NULL;
	msg = (sw_mac_config_msg *)data; 
	msg->action = CMD_SWITCH_MAC_LEARN_LIMIT_GET;
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_MAC
	              , (u8_t *)msg, len
	              , (u8_t *)msg, &len
	              , &rc);

	PRINT_LOG(PRINT_VAL, "msg->rsv[%d]", msg->rsv);
	if(rv) return rv;
	PRINT_LOG(PRINT_VAL, "rc=%d\n", rc);
	return (int)rc;

}

int sw_bsp_get_mac_addr(sw_mac_addr_tab *in, u32_t *count)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_mac_config_msg msg;
    int len = sizeof(sw_mac_config_msg);

    memset(&msg, 0x00, sizeof(msg));
    msg.action = CMD_SWITCH_MAC_ADDR_GET;
    memcpy(msg.msg, in, sizeof(sw_mac_addr_tab));
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_MAC
                    , (u8_t *)&msg, sizeof(sw_mac_config_msg)
                    , (u8_t *)&msg, &len
                    , &rc);
    if(rv) return rv;
	
    //print_debug("%s %d, rc=%d\n", __func__, __LINE__, rc);
    PRINT_LOG(PRINT_VAL, "msg.port_id=%d", msg.port_id);
    *count = msg.rsv;
		in->port_id = msg.port_id;
    return (int)rc;
}

int sw_bsp_get_ont_mac_addr_get_all(sw_ont_mac_addr_tab *in, u32_t *count)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_mac_config_msg msg;
    int len = sizeof(sw_mac_config_msg);

    memset(&msg, 0x00, sizeof(msg));
    msg.action = CMD_SWITCH_ONT_MAC_ADDR_GET_ALL;
    memcpy(msg.msg, in, sizeof(sw_ont_mac_addr_tab));
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_MAC
                    , (u8_t *)&msg, sizeof(sw_mac_config_msg)
                    , (u8_t *)&msg, &len
                    , &rc);
    if(rv) return rv;
    *count = msg.rsv;
    in->port_id = msg.port_id;
    return (int)rc;
}

int sw_bsp_get_ont_mac_addr_get(sw_ont_mac_addr_tab *in, u32_t *count)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_mac_config_msg msg;
    int len = sizeof(sw_mac_config_msg);

    memset(&msg, 0x00, sizeof(msg));
    msg.action = CMD_SWITCH_ONT_MAC_ADDR_GET;
    memcpy(msg.msg, in, sizeof(sw_ont_mac_addr_tab));
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_MAC
                    , (u8_t *)&msg, sizeof(sw_mac_config_msg)
                    , (u8_t *)&msg, &len
                    , &rc);
    if(rv) return rv;
    *count = msg.rsv;
    in->port_id = msg.port_id;
    return (int)rc;
}

int sw_bsp_mac_static_table_add(sw_mac_addr_tab *addr_tab)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_mac_config_msg msg;
    int len = sizeof(sw_mac_config_msg);

    if(!addr_tab)
        return RT_ERR_PARAM;

    memset(&msg, 0x00, sizeof(msg));
    msg.action = CMD_SWITCH_MAC_STATIC_ADDR_ADD;
    memcpy(msg.msg, addr_tab, sizeof(sw_mac_addr_tab));
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_MAC
                    , (u8_t *)&msg, sizeof(sw_mac_config_msg)
                    , &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_gpon_onu_if_show_onu_info(sw_gpon_plat_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    unsigned int len;

    msg->action = ACT_GPON_ONU_IF_CFG_GET_TYPE;
    msg->sub_action = SUB_ACT_GPON_ONU_IF_SHOW_ONU_INFO;
       
    rv = ipc_get_exec(MODULE_PON, CMD_GPON_ONU_IF_CFG, 
                    (unsigned char *)(msg), sizeof(sw_gpon_plat_msg),
                    (unsigned char *)(msg), &len   
                    , &rc);
    if(RT_OK != rv){          
        print_warn("==>[Error] ipc_set_exec fail, rv = %d!\n", rv);
        return rv;
    }
    
    return rc;
}
int sw_bsp_gpon_onu_if_show_onu_sn(sw_gpon_plat_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    unsigned int len;

    msg->action = ACT_GPON_ONU_IF_CFG_GET_TYPE;
    msg->sub_action = SUB_ACT_GPON_GET_ONU_SN;

    rv = ipc_get_exec(MODULE_PON, CMD_GPON_ONU_IF_CFG,
                    (unsigned char *)(msg), sizeof(sw_gpon_plat_msg),
                    (unsigned char *)(msg), &len
                    , &rc);
    if(RT_OK != rv){
        print_warn("==>[Error] ipc_set_exec fail, rv = %d!\n", rv);
        return rv;
    }

    return rc;
}
int sw_bsp_mac_static_table_del(sw_mac_addr_tab *addr_tab)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_mac_config_msg msg;
    int len = sizeof(sw_mac_config_msg);

    if(!addr_tab)
        return RT_ERR_PARAM;

    memset(&msg, 0x00, sizeof(msg));
    msg.action = CMD_SWITCH_MAC_STATIC_ADDR_DEL;
    memcpy(msg.msg, addr_tab, sizeof(sw_mac_addr_tab));
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_MAC
                    , (u8_t *)&msg, sizeof(sw_mac_config_msg)
                    , &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_mac_black_hole_table_add(sw_mac_addr_tab *addr_tab)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_mac_config_msg msg;
    int len = sizeof(sw_mac_config_msg);

    if(!addr_tab)
        return RT_ERR_PARAM;

    memset(&msg, 0x00, sizeof(msg));
    msg.action = CMD_SWITCH_MAC_BLACK_HOLE_ADDR_ADD;
    memcpy(msg.msg, addr_tab, sizeof(sw_mac_addr_tab));
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_MAC
                    , (u8_t *)&msg, sizeof(sw_mac_config_msg)
                    , &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_mac_black_hole_table_del(sw_mac_addr_tab *addr_tab)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_mac_config_msg msg;
    int len = sizeof(sw_mac_config_msg);

    if(!addr_tab)
        return RT_ERR_PARAM;

    memset(&msg, 0x00, sizeof(msg));
    msg.action = CMD_SWITCH_MAC_BLACK_HOLE_ADDR_DEL;
    memcpy(msg.msg, addr_tab, sizeof(sw_mac_addr_tab));
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_MAC
                    , (u8_t *)&msg, sizeof(sw_mac_config_msg)
                    , &rc);
    if(rv) return rv;

    return (int)rc;
}

int bsp_bpdu_passthrough_set(void *data)
{

        int rv = RT_OK;
        ipc_t rc = 0;

        sw_mac_config_msg * bpdu_msg = NULL;
        bpdu_msg = (sw_mac_config_msg *) data;

        bpdu_msg->action = CMD_SWITCH_BPDU_PASSTHROUGH_ENABLE_SET;

        rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_MAC
                        , (u8_t *)bpdu_msg, sizeof(sw_mac_config_msg), &rc);

        if(rv) return rv;
        return (int)rc;
}


int bsp_no_bpdu_passthrough_set(void *data)
{

        int rv = RT_OK;
        ipc_t rc = 0;

        sw_mac_config_msg * bpdu_msg = NULL;
        bpdu_msg = (sw_mac_config_msg *) data;

        bpdu_msg->action = CMD_SWITCH_NO_BPDU_PASSTHROUGH_ENABLE_SET;

        rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_MAC
                        , (u8_t *)bpdu_msg, sizeof(sw_mac_config_msg), &rc);

        if(rv) return rv;
        return (int)rc;
}


int bsp_bpdu_passthrough_get(void *data)
{
        int rv = RT_OK;
        ipc_t rc = 0;
        sw_mac_config_msg *bpdu_msg = (sw_mac_config_msg *)data;
        int len = sizeof(sw_mac_config_msg);


        memset(bpdu_msg, 0, sizeof(sw_mac_config_msg));
        bpdu_msg->action = CMD_SWITCH_BPDU_PASSTHROUGH_GET;

        rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_MAC,
                        (u8_t *)bpdu_msg, len,
                        (u8_t *)bpdu_msg, &len,
                        &rc);

        if (rv) return rv;
        return (int)rc;
}



