/*
 * FileName:         -bsp_switch_vlan.c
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

#define print_dbg(fmt,arg...) printf(__func__, __LINE__, fmt, ##arg)


int sw_bsp_create_vlan(vlan_t vlan_id)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    vlan_msg vlan_info;

    memset(&vlan_info, 0x00, sizeof(vlan_info));
    vlan_info.vlan_id_s = vlan_id;
    vlan_info.action = CMD_SWITCH_CREATE_VLAN;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_VLAN
                    , (char *)&vlan_info, sizeof(vlan_msg), &rc);
    if(rv) return rv;
    //printf("%s %d, rc=%d\n", __func__, __LINE__, rc);
    return (int)rc;
}

int sw_bsp_create_multi_vlan(vlan_t vlan_id_s, vlan_t vlan_id_e)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    vlan_msg vlan_info;

    memset(&vlan_info, 0x00, sizeof(vlan_info));
    vlan_info.vlan_id_s = vlan_id_s;
    vlan_info.vlan_id_e = vlan_id_e;
    vlan_info.action = CMD_SWITCH_CREATE_VLAN_MULTI;

    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_VLAN
                    , (char *)&vlan_info, sizeof(vlan_msg), &rc);
    if(rv) return rv;
    //printf("%s %d, rc=%d\n", __func__, __LINE__, rc);
    return (int)rc;
}

int sw_bsp_vlan_add_port(vlan_t vlan_id_s, vlan_t vlan_id_e, int mode, oltport pbmp)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    vlan_msg vlan_info;
  
    memset(&vlan_info, 0x00, sizeof(vlan_info));
    vlan_info.vlan_id_s = vlan_id_s;
    vlan_info.vlan_id_e= vlan_id_e;
    vlan_info.vlan_access_flag = 0;
#if 0
    strcpy(vlan_info.port_data_for_knet_filter,port_data);
    print_debug("char array in bsp %s\r\n",vlan_info.port_data_for_knet_filter);
#endif
    vlan_info.action = CMD_SWITCH_ADD_VLAN_PORT;
    vlan_info.vlan_mode = mode;
    if(VLAN_PORT_MODE_TAGGED == mode){
        //vlan_info.tagged_pbmp = pbmp;
        vlan_info.vlan_access_flag = IS_NOT_SET_VLAN_CLI;
		memcpy(&vlan_info.tagged_pbmp.pbmp, &pbmp.pbmp, sizeof(pbmp.pbmp));
		
		PRINT_LOG(PRINT_VAL, "pbmp=0x%x%x", pbmp.pbmp[1], pbmp.pbmp[0]);
		PRINT_LOG(PRINT_VAL, "tagged_pbmp=0x%x%x", vlan_info.tagged_pbmp.pbmp[1], vlan_info.tagged_pbmp.pbmp[0]);

		
    }else{

        //vlan_info.tagged_pbmp = pbmp;
        //vlan_info.untagged_pbmp = pbmp;
        vlan_info.vlan_access_flag = IS_SET_VLAN_CLI;
		memcpy(&vlan_info.tagged_pbmp.pbmp, &pbmp.pbmp, sizeof(pbmp.pbmp));
		memcpy(&vlan_info.untagged_pbmp.pbmp, &pbmp.pbmp, sizeof(pbmp.pbmp));
              		
		PRINT_LOG(PRINT_VAL, "pbmp=0x%x%x", pbmp.pbmp[1], pbmp.pbmp[0]);
		PRINT_LOG(PRINT_VAL, "untagged_pbmp=0x%x%x", vlan_info.untagged_pbmp.pbmp[1], vlan_info.untagged_pbmp.pbmp[0]);
    }
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_VLAN
                    , (char *)&vlan_info, sizeof(vlan_msg)
                    , &rc);
    if(rv) return rv;
    PRINT_LOG(PRINT_VAL, "rc=%d\n", rc);
    return (int)rc;
}

int sw_bsp_vlan_add_description(vlan_t vlan_id_s, vlan_t vlan_id_e, const char *descr)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    vlan_msg vlan_info;

    memset(&vlan_info, 0x00, sizeof(vlan_info));

    vlan_info.vlan_id_s = vlan_id_s;
    vlan_info.vlan_id_e = vlan_id_e;

    vlan_info.action = CMD_SWITCH_ADD_VLAN_DESCRIPTION;


    if (descr) {
        strncpy(vlan_info.description, descr, VLAN_DESCR_MAX);
        vlan_info.description[VLAN_DESCR_MAX] = '\0';
    } else {
        vlan_info.description[0] = '\0';
    }

    rv = ipc_set_exec(MODULE_SWITCH,
                      CMD_SWITCH_VLAN,
                      (char *)&vlan_info,
                      sizeof(vlan_msg),
                      &rc);

    if (rv)
        return rv;

    PRINT_LOG(PRINT_VAL, "rc=%d\n", rc);

    return (int)rc;
}



int sw_bsp_get_vlan_info(vlan_t vlan_id, vlan_msg *vlan)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    vlan_msg vlan_info;
    int len = 0;

    memset(&vlan_info, 0x00, sizeof(vlan_info));
    vlan_info.vlan_id_s = vlan_id;
    vlan_info.action = CMD_SWITCH_GET_VLAN_INFO_SINGLE;

    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_VLAN
                    , (u8_t *)&vlan_info, sizeof(vlan_msg)
                    , (u8_t *)vlan, &len, &rc);
    if(rv) return rv;
    PRINT_LOG(PRINT_VAL, "rc=%d\n", rc);
    return (int)rc;
}

int sw_bsp_get_vlan_all()
{
    int rv = RT_OK;
    ipc_t rc = 0;
    vlan_msg vlan_info;
    vlan_msg vlan;
    int len = 0;

    memset(&vlan_info, 0x00, sizeof(vlan_info));
    vlan_info.action = CMD_SWITCH_GET_VLAN_INFO_RANGE;

    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_VLAN
                    , (u8_t *)&vlan_info, sizeof(vlan_msg)
                    , (u8_t *)&vlan, &len, &rc);
    if(rv) return rv;
    //print_debug("%s %d, rc=%d\n", __func__, __LINE__, rc);
    return (int)rc;
}

int sw_bsp_no_vlan_single(vlan_t vlan_id)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    vlan_msg vlan_info;

    memset(&vlan_info, 0x00, sizeof(vlan_info));
    vlan_info.vlan_id_s = vlan_id;
    vlan_info.action = CMD_SWITCH_DEL_VLAN_SINGLE;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_VLAN
                    , (char *)&vlan_info, sizeof(vlan_msg), &rc);
    if(rv) return rv;
    //printf("%s %d, rc=%d\n", __func__, __LINE__, rc);
    return (int)rc;
}

int sw_bsp_no_vlan_range(vlan_t vlan_id_s, vlan_t vlan_id_e)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    vlan_msg vlan_info;

    memset(&vlan_info, 0x00, sizeof(vlan_info));
    vlan_info.vlan_id_s = vlan_id_s;
    vlan_info.vlan_id_e = vlan_id_e;
    vlan_info.action = CMD_SWITCH_DEL_VLAN_RANGE;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_VLAN
                    , (char *)&vlan_info, sizeof(vlan_msg), &rc);
    if(rv) return rv;
    //printf("%s %d, rc=%d\n", __func__, __LINE__, rc);
    return (int)rc;
}

int sw_bsp_no_vlan_port(vlan_t vlan_id_s, vlan_t vlan_id_e, oltport pbmp)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    vlan_msg vlan_info;

    memset(&vlan_info, 0x00, sizeof(vlan_info));
    vlan_info.vlan_id_s = vlan_id_s;
    vlan_info.vlan_id_e = vlan_id_e;
    vlan_info.tagged_pbmp = pbmp;
#if 0
    strcpy(vlan_info.port_data_for_knet_filter,port_data);
    printf("char array in bsp %s\r\n",vlan_info.port_data_for_knet_filter);
#endif
    vlan_info.action = CMD_SWITCH_DEL_VLAN_PORT;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_VLAN
                    , (char *)&vlan_info, sizeof(vlan_msg), &rc);
    if(rv) return rv;
    //printf("%s %d, rc=%d\n", __func__, __LINE__, rc);
    return (int)rc;
}



int sw_bsp_bcm_shell(u8_t *string)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    switch_debug_msg msg;

    if(!string){
        return RT_ERR_PARAM;
    }

    memset(&msg, 0x00, sizeof(switch_debug_msg));
    strcpy(msg.cmd, string);
	msg.action = CMD_SWITCH_BCM_SHELL_CMD;

    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_BCM_SHELL_DEBUG
                    , (char *)&msg, sizeof(switch_debug_msg), &rc);
					
    if(rv) return rv;
    return (int)rc;
}

int sw_bsp_vlan_mcastflood_set(vlan_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;

    msg->action = CMD_SWITCH_VLAN_MCASTFLOOD_SET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_VLAN
                    , (char *)msg, sizeof(vlan_msg), &rc);
    if(rv) return rv;
    return (int)rc;
}


