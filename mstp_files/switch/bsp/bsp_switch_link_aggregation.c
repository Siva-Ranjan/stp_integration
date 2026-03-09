/*
 * FileName:         -bsp_switch_link_aggregation.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           King Zhu,  Date: 2018-03-20
 * 
 */


#include <app_types.h>
#include <log.h>
#include <port_parse.h>
#include <ipc_global.h>
#include <module_interface.h>
#include <sw_vlan.h>
#include <switch_cmd.h>
#include <sw_link_aggregation.h>


int sw_bsp_link_aggregation_create(unsigned char  trunk_id, unsigned char  trunk_rtag)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));
    link_aggr_info.trunk_id = trunk_id;
    link_aggr_info.trunk_rtag = trunk_rtag;
	//printf("trunk_id=%hhu,trunk_rtag=%hu",trunk_id,trunk_rtag);
    //print_debug("sizeof(oltport)=%d\r\n", sizeof(oltport));

    link_aggr_info.action = CMD_SWITCH_LINK_AGGREGATION_GROUP_CREATE;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (char *)&link_aggr_info, sizeof(link_aggregation_msg), &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_link_aggregation_modify_psc(unsigned char  trunk_id, unsigned char  trunk_rtag)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));
    link_aggr_info.trunk_id = trunk_id;
    link_aggr_info.trunk_rtag = trunk_rtag;
    //print_debug("sizeof(oltport)=%d\r\n", sizeof(oltport));

    link_aggr_info.action = CMD_SWITCH_LINK_AGGREGATION_GROUP_MODIFY;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (char *)&link_aggr_info, sizeof(link_aggregation_msg), &rc);
    if(rv) return rv;

    return (int)rc;
}
//Modefine by sammy@2018/10/18
//int sw_bsp_link_aggregation_delete(unsigned char  trunk_id, unsigned char  trunk_rtag)
int sw_bsp_link_aggregation_delete(unsigned char  trunk_id)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));
    link_aggr_info.trunk_id = trunk_id;
    //Cancel by sammy@2018/10/18
    //link_aggr_info.trunk_rtag = trunk_rtag;

    link_aggr_info.action = CMD_SWITCH_LINK_AGGREGATION_GROUP_DELETE;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (char *)&link_aggr_info, sizeof(link_aggregation_msg), &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_link_aggregation_delete_all(void)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));

    link_aggr_info.action = CMD_SWITCH_LINK_AGGREGATION_GROUP_DELETE_ALL;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (char *)&link_aggr_info, sizeof(link_aggregation_msg), &rc);
    if(rv) return rv;

    return (int)rc;
}


int sw_bsp_link_aggregation_port_add(unsigned char  trunk_id, oltport pbmp)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));
    link_aggr_info.trunk_id = trunk_id;
    //link_aggr_info.trunk_rtag = trunk_rtag;
    oltport_bit_or(link_aggr_info.trunk_pbmp, pbmp);
    //memcpy(&link_aggr_info.trunk_pbmp, pbmp, sizeof(oltport));
    //print_debug("sizeof(oltport)=%d\r\n", sizeof(oltport));

    link_aggr_info.action = CMD_SWITCH_LINK_AGGREGATION_PORT_ADD;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (char *)&link_aggr_info, sizeof(link_aggregation_msg), &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_link_aggregation_port_remove(unsigned char  trunk_id ,          oltport pbmp)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));
    link_aggr_info.trunk_id = trunk_id;
    oltport_bit_or(link_aggr_info.trunk_pbmp, pbmp);
    //memcpy(&link_aggr_info.trunk_pbmp, pbmp, sizeof(oltport));
    //print_debug("sizeof(oltport)=%d\r\n", sizeof(oltport));

    link_aggr_info.action = CMD_SWITCH_LINK_AGGREGATION_PORT_REMOVE;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (char *)&link_aggr_info, sizeof(link_aggregation_msg), &rc);
    if(rv) return rv;
    return (int)rc;
}

int sw_bsp_link_aggregation_show(unsigned char  trunk_id , link_aggregation_msg *link_aggr)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;
    int len = sizeof(link_aggregation_msg);

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));
    link_aggr_info.trunk_id = trunk_id;
    //oltport_bit_or(link_aggr_info.trunk_pbmp, pbmp);
    //memcpy(&link_aggr_info.trunk_pbmp, pbmp, sizeof(oltport));

    link_aggr_info.action = CMD_SWITCH_LINK_AGGREGATION_GROUP_GET;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (u8_t *)&link_aggr_info, sizeof(link_aggregation_msg)
                    , (u8_t *)link_aggr, &len, &rc);
    if(rv) return rv;
	
    return (int)rc;
}



int sw_bsp_link_aggregation_share_show(link_aggregation_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    int len = sizeof(link_aggregation_msg);
    msg->action = CMD_SWITCH_LINK_AGGREGATION_GROUP_SHARE_SHOW;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (u8_t *)msg, sizeof(link_aggregation_msg)
                    , (u8_t *)msg, &len, &rc);
    if(rv) return rv;
	PRINT_LOG(PRINT_VAL, "len=%d", len);
    return (int)rc;
}

