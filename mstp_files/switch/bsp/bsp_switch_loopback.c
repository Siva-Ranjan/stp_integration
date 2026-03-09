/*
 * FileName:         -bsp_switch_port.c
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

#include <sw_port.h>
#include <switch_cmd.h>

#include <bcm/types.h>
#include <bcm/error.h>

#include <app_types.h>
#include <app_global.h>
#include <time_stamp.h>
#include <log.h>
#include "port_parse.h"

#include "module_interface.h"
#include <queue_msg.h>

#include <shared/port.h>
#include <bcm/types.h>
#include <bcm/stg.h>

#include <soc/types.h>
#include <bcm/port.h>
#include <bcm/switch.h>
#include <bcm/stat.h>
#include <bcm/trunk.h>
#include <bcm_int/common/trunk.h>
#include <bcm/stg.h>
#include <bcm/field.h>
#include <bcm/cosq.h>
#include <switch_cmd.h>

#include "switch.h"

#include <sw_loopback.h>


int sw_bsp_loopback_get_config(sw_loopback_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    int len = sizeof(sw_loopback_msg);

    if(NULL == msg)
        return RT_ERR_PARAM;
    
    //msg->action = CMD_SWITCH_PORT_COS_SHOW;        
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_LOOPBACK
                    , (u8_t *)msg, sizeof(sw_loopback_msg)
                    , (u8_t *)msg, &len
                    , &rc);
        
        if(rv) return rv;
        return (int)rc;
}




int sw_bsp_loopback_config(sw_loopback_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;

    if(NULL == msg)
        return RT_ERR_PARAM;

    int len = sizeof(sw_loopback_msg);

    //msg->action = CMD_SWITCH_LOOPBACK_DETECTION_ENABLE_SET;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_LOOPBACK
            , (u8_t *)msg, sizeof(sw_loopback_msg)
            , &rc);

    if(rv) return rv;
    return (int)rc;
}


