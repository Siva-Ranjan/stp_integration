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
#include <sw_lacp.h>
#include <sw_port.h>



int sw_bsp_lacp_sys_priority_set(unsigned int value)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));
    link_aggr_info.para_value = value;
    print_debug("sizeof(oltport)=%d\r\n", sizeof(oltport));

    link_aggr_info.sub_action = CMD_SWITCH_LACP_SYS_PRIORITY_SET;
    link_aggr_info.action = CMD_SWITCH_LACP_CFG;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (char *)&link_aggr_info, sizeof(link_aggregation_msg), &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_lacp_sys_priority_get(link_aggregation_msg *link_aggr)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;
    int len = sizeof(link_aggregation_msg);

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));

    link_aggr_info.sub_action = CMD_SWITCH_LACP_SYS_PRIORITY_GET;
    link_aggr_info.action = CMD_SWITCH_LACP_CFG;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (u8_t *)&link_aggr_info, sizeof(link_aggregation_msg)
                    , (u8_t *)link_aggr, &len, &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_lacp_port_para_set( LACP_PORT_PARA_TYPE   para_type,
    unsigned int para_value,unsigned int port_id)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));
    link_aggr_info.port_id = port_id;
    link_aggr_info.para_type = para_type;
    link_aggr_info.para_value = para_value;
    //print_debug("sizeof(oltport)=%d\r\n", sizeof(oltport));

    link_aggr_info.sub_action = CMD_SWITCH_LACP_PORT_PARA_SET;
    link_aggr_info.action = CMD_SWITCH_LACP_CFG;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (char *)&link_aggr_info, sizeof(link_aggregation_msg), &rc);
    if(rv) return rv;

    return (int)rc;
}


int sw_bsp_lacp_info_get_all(void)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;
    int len = sizeof(link_aggregation_msg);

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));

    link_aggr_info.sub_action = CMD_SWITCH_LACP_INFO_GET_ALL;
    link_aggr_info.action = CMD_SWITCH_LACP_CFG;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (u8_t *)&link_aggr_info, sizeof(link_aggregation_msg)
                    , (u8_t *)&link_aggr_info, &len, &rc);
    if(rv) return rv;

    return (int)rc;
}



int sw_bsp_lacp_group_creat(unsigned char  group_id, 
    unsigned char  group_rtag,LACP_GROUP_MODE gruop_mode)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));
    link_aggr_info.trunk_id = group_id;
    link_aggr_info.trunk_rtag = group_rtag;
    link_aggr_info.para_value = gruop_mode;
    //print_debug("sizeof(oltport)=%d\r\n", sizeof(oltport));

    link_aggr_info.sub_action = CMD_SWITCH_LACP_PORT_GROUP_CREAT;
    link_aggr_info.action = CMD_SWITCH_LACP_CFG;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (char *)&link_aggr_info, sizeof(link_aggregation_msg), &rc);
    if(rv) return rv;

    return (int)rc;
}
    
int sw_bsp_lacp_group_modify(unsigned char  group_id, 
    unsigned char  group_rtag,LACP_GROUP_MODE gruop_mode)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));
    link_aggr_info.trunk_id = group_id;
    link_aggr_info.trunk_rtag = group_rtag;
    link_aggr_info.para_value = gruop_mode;
    //print_debug("sizeof(oltport)=%d\r\n", sizeof(oltport));

    link_aggr_info.sub_action = CMD_SWITCH_LACP_PORT_GROUP_MODIFY;
    link_aggr_info.action = CMD_SWITCH_LACP_CFG;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (char *)&link_aggr_info, sizeof(link_aggregation_msg), &rc);
    if(rv) return rv;
    
        return (int)rc;
    }


int sw_bsp_lacp_group_delete(unsigned char  group_id)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));
    link_aggr_info.trunk_id = group_id;
    //print_debug("sizeof(oltport)=%d\r\n", sizeof(oltport));

    link_aggr_info.sub_action = CMD_SWITCH_LACP_PORT_GROUP_DELETE;
    link_aggr_info.action = CMD_SWITCH_LACP_CFG;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (char *)&link_aggr_info, sizeof(link_aggregation_msg), &rc);
    if(rv) return rv;
    
        return (int)rc;
    }
    
int sw_bsp_lacp_port_add2group(unsigned char  trunk_id, oltport pbmp)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));
    link_aggr_info.trunk_id = trunk_id;
    oltport_bit_or(link_aggr_info.trunk_pbmp, pbmp);


    link_aggr_info.sub_action = CMD_SWITCH_LACP_PORT_GROUP_ADD;
    link_aggr_info.action = CMD_SWITCH_LACP_CFG;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (char *)&link_aggr_info, sizeof(link_aggregation_msg), &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_lacp_port_remove(unsigned char  trunk_id ,          oltport pbmp)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));
    link_aggr_info.trunk_id = trunk_id;
    oltport_bit_or(link_aggr_info.trunk_pbmp, pbmp);

    link_aggr_info.sub_action = CMD_SWITCH_LACP_PORT_GROUP_REMOVE;
    link_aggr_info.action = CMD_SWITCH_LACP_CFG;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (char *)&link_aggr_info, sizeof(link_aggregation_msg), &rc);
    if(rv) return rv;
    return (int)rc;
}

int sw_bsp_link_aggregation_mode_set(LINK_AGGREGATION_MODE mode)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));
    link_aggr_info.mode = mode;
    //print_debug("sizeof(oltport)=%d\r\n", sizeof(oltport));

    link_aggr_info.sub_action = CMD_SWITCH_LINK_AGGREGATION_MODE_SET;
    link_aggr_info.action = CMD_SWITCH_LACP_CFG;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (char *)&link_aggr_info, sizeof(link_aggregation_msg), &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_link_aggregation_mode_get(link_aggregation_msg *link_aggr)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;
    int len = sizeof(link_aggregation_msg);

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));
    //link_aggr_info.mode = mode;
    //print_debug("sizeof(oltport)=%d\r\n", sizeof(oltport));

    link_aggr_info.sub_action = CMD_SWITCH_LINK_AGGREGATION_MODE_GET;
    link_aggr_info.action = CMD_SWITCH_LACP_CFG;
    
    rv = ipc_get_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (u8_t *)&link_aggr_info, sizeof(link_aggregation_msg)
                    , (u8_t *)link_aggr, &len, &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_lacp_port_info_get(int port_id)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;
    int len = sizeof(link_aggregation_msg);

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));

    link_aggr_info.para_value = port_id;
    link_aggr_info.sub_action = CMD_SWITCH_LACP_INFO_GET_BY_PORT;
    link_aggr_info.action = CMD_SWITCH_LACP_CFG;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (u8_t *)&link_aggr_info, sizeof(link_aggregation_msg)
                    , (u8_t *)&link_aggr_info, &len, &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_lacp_port_info_get_all(void)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;
    int len = sizeof(link_aggregation_msg);

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));


    link_aggr_info.sub_action = CMD_SWITCH_LACP_PORT_INFO_GET_ALL;
    link_aggr_info.action = CMD_SWITCH_LACP_CFG;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (u8_t *)&link_aggr_info, sizeof(link_aggregation_msg)
                    , (u8_t *)&link_aggr_info, &len, &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_lacp_get_group_info_all(lacp_group_info_t *group)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    link_aggregation_msg link_aggr_info;
    int len = sizeof(link_aggregation_msg);

    memset(&link_aggr_info, 0x00, sizeof(link_aggregation_msg));
    //link_aggr_info.mode = mode;
    //print_debug("sizeof(oltport)=%d\r\n", sizeof(oltport));

    link_aggr_info.sub_action = CMD_SWITCH_LACP_GROUP_INFO_GET_ALL;
    link_aggr_info.action = CMD_SWITCH_LACP_CFG;
    
    rv = ipc_get_exec(MODULE_SWITCH, CMD_LINK_AGGREGATION
                    , (u8_t *)&link_aggr_info, sizeof(link_aggregation_msg)
                    , (u8_t *)group, &len, &rc);
    if(rv) return rv;

    return (int)rc;
}

int sw_bsp_lacp_get_port_attr(int port_id, sw_port_config_msg *attr)
{
  int rv = RT_OK;
  ipc_t rc = 0;
  int len = sizeof (sw_port_config_msg);

  if (NULL == attr)
    return RT_ERR_PARAM;

  attr->action = CMD_SWITCH_LACP_PORT_ATTR_GET;
  attr->port_id = port_id;
  
  rv = ipc_get_exec (MODULE_SWITCH, CMD_SWITCH_PORT, 
        (u8_t *) attr,sizeof (sw_port_config_msg), 
        (u8_t *) attr, &len, 
        &rc);

  if (rv)
    return rv;

  return (int) rc;
}

