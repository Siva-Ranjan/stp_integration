/*
 * FileName:		 -bsp_switch_service_port.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *		set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:		  
 * 
 */

#include <app_types.h>
#include <port_parse.h>
#include <ipc_global.h>
#include <module_interface.h>

#include <switch_cmd.h>

#include <bcm/types.h>
#include <bcm/error.h>

#include <app_types.h>
#include <app_global.h>
#include <log.h>

#include "module_interface.h"
#include <queue_msg.h>

#include <shared/port.h>
#include <bcm/types.h>
#include <bcm/stg.h>

#include <soc/types.h>
#include <bcm/switch.h>
#include <bcm_int/common/trunk.h>
#include <bcm/stg.h>


#include "switch.h"
#include <sw_service_port.h>

int bsp_service_port_test()
{
    int rv = RT_OK;
	int unit = 0;
    ipc_t rc = 0;
    sw_service_port_msg msg;
    int len = sizeof(sw_service_port_msg);
	msg.action = CMD_SWITCH_SERVICE_PORT_INIT;//CMD_SWITCH_SERVICE_PORT_INIT
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
                    , (u8_t *)&msg, sizeof(sw_service_port_msg)
                    , &rc);

    if(rv) return rv;
    return (int)rc;
}

int bsp_service_port_conf(void *data)
{
    int rv = RT_OK;
	int unit = 0;
    ipc_t rc = 0;
    int len = sizeof(sw_service_port_msg);
	
    sw_service_port_msg *msg = NULL;	       
    msg = (sw_service_port_msg *)data;
	
	msg->action = CMD_SWITCH_SERVICE_PORT_CONF;
	
	PRINT_LOG(PRINT_VAL, "%s", msg->msg);
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
                    , (u8_t *)msg, sizeof(sw_service_port_msg)
                    , &rc);
	
    if(rv) return rv;
    return (int)rc;
}


int bsp_service_port_conf_del_single(void *data)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;
	int len = sizeof(sw_service_port_msg);

	sw_service_port_msg *msg = NULL;		   
	msg = (sw_service_port_msg *)data;

	msg->action = CMD_SWITCH_SERVICE_PORT_CONF_DEL_SINGLE;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
					, (u8_t *)msg, sizeof(sw_service_port_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;


}



int bsp_service_port_conf_del_all(void *data)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;
	int len = sizeof(sw_service_port_msg);

	sw_service_port_msg *msg = NULL;		   
	msg = (sw_service_port_msg *)data;

	msg->action = CMD_SWITCH_SERVICE_PORT_CONF_DEL_ALL;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
					, (u8_t *)msg, sizeof(sw_service_port_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;


}

//Add by sammy@2018/12/3
int bsp_service_port_conf_del_by_port(void *data)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;
	int len = sizeof(sw_service_port_msg);

	sw_service_port_msg *msg = NULL;		   
	msg = (sw_service_port_msg *)data;

	msg->action = CMD_SWITCH_SERVICE_PORT_CONF_DEL_BY_PORT;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
					, (u8_t *)msg, sizeof(sw_service_port_msg)
					, &rc);

	if(rv) return rv;
	return (int)rc;


}

int bsp_service_port_conf_delete(void *data)
{

    int rv = RT_OK;
    int unit = 0;
    ipc_t rc = 0;
    int len = sizeof(sw_service_port_msg);
    sw_service_port_msg *msg = NULL;
    
    msg = (sw_service_port_msg *)data;

    msg->action = CMD_SWITCH_SERVICE_PORT_CONF_DELETE;
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
                , (u8_t *)msg, sizeof(sw_service_port_msg)
                , &rc);
    if(rv)
        return rv;
    
    return rc;
}

int bsp_service_port_conf_show(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    int len = sizeof(sw_service_port_msg);
    sw_service_port_msg *msg = NULL;	       
    msg = (sw_service_port_msg *)data;

    msg->action = CMD_SWITCH_SERVICE_PORT_CONF_SHOW_ALL;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
                , (u8_t *)msg, sizeof(sw_service_port_msg)
                , (u8_t *)msg, &len
                , &rc);
    if(rv){
        return rv;
    }

    return rc;
}


/////////////////////////////////////////////////////////////////////////////////
//new

/*added by YCM @20180718*/
int bsp_sw_service_port_transparent_all(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;
	sw_service_port_msg *msg = NULL;	 
	
	msg = (sw_service_port_msg *)data;
	msg->action = CMD_SWITCH_SERVICE_PORT_TRANSPRARENT_ALL;
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
				, (u8_t *)msg, sizeof(sw_service_port_msg)
				, &rc);
	PRINT_LOG(PRINT_VAL, "rv=%d rc=%d", rv, rc);
	if(rv){
			return rv;
	}
			
	return rc;

}

int bsp_sw_service_port_translate_untag_to_vlan(void *data)
{
	int rv = RT_OK;
	ipc_t rc = 0;
	sw_service_port_msg *msg = NULL;	 
	
	msg = (sw_service_port_msg *)data;
	msg->action = CMD_SWITCH_SERVICE_PORT_TRANSLATE_UNTAG_TO_SVLAN;
	
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
				, (u8_t *)msg, sizeof(sw_service_port_msg)
				, &rc);
	PRINT_LOG(PRINT_VAL, "rv=%d rc=%d", rv, rc);
	if(rv){
			return rv;
	}
			
	return rc;

}

int bsp_sw_service_port_translate_vlan_to_svlan(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_service_port_msg *msg = NULL;   
    
    msg = (sw_service_port_msg *)data;
    msg->action = CMD_SWITCH_SERVICE_PORT_TRANSLATE_USER_VLAN_TO_SVLAN;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
                    , (u8_t *)msg, sizeof(sw_service_port_msg)
                    , &rc);
		//PRINT_LOG(PRINT_VAL, "rv=%d rc=%d", rv, rc);
    if(rv){
        return rv;
    }
        
    return rc;
}

int bsp_sw_service_port_translate_vlan_to_cvlan_svlan(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_service_port_msg *msg = NULL;   
    
    msg = (sw_service_port_msg *)data;
    msg->action = CMD_SWITCH_SERVICE_PORT_TRANSLATE_USER_VLAN_TO_CVLAN_SVLAN;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
                    , (u8_t *)msg, sizeof(sw_service_port_msg)
                    , &rc);
    
    if(rv){
        return rv;
    }
        
    return rc;
}

int bsp_sw_service_port_ds_traffic(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_service_port_msg *msg = NULL;   
    
    msg = (sw_service_port_msg *)data;
    msg->action = CMD_SWITCH_SERVICE_PORT_DS_TRAFFIC;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
                    , (u8_t *)msg, sizeof(sw_service_port_msg)
                    , &rc);
    
    if(rv){
        return rv;
    }
        
    return rc;
}

int bsp_sw_service_port_is_exist_by_onu_with_gemIndex(sw_service_port_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    
		int len = sizeof(sw_service_port_msg);
    msg->action = CMD_SWITCH_SERVICE_PORT_GEM_IDX_CHECK;
    
		rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
						, (u8_t *)msg, sizeof(sw_service_port_msg)
						, (u8_t *)msg, &len
						, &rc);
    
    if(rv){
        return rv;
    }
        
    return rc;
}

int bsp_sw_service_port_is_exist_by_onu(sw_service_port_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    
		int len = sizeof(sw_service_port_msg);
    msg->action = CMD_SWITCH_SERVICE_PORT_ONU_IDX_CHECK;
    
		rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
						, (u8_t *)msg, sizeof(sw_service_port_msg)
						, (u8_t *)msg, &len
						, &rc);
    
    if(rv){
        return rv;
    }
        
    return rc;
}


int bsp_sw_service_port_is_exist_by_pon(sw_service_port_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    
		int len = sizeof(sw_service_port_msg);
    msg->action = CMD_SWITCH_SERVICE_PORT_PON_IDX_CHECK;
    
		rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
						, (u8_t *)msg, sizeof(sw_service_port_msg)
						, (u8_t *)msg, &len
						, &rc);
    
    if(rv){
        return rv;
    }
        
    return rc;
}

int bsp_service_port_measurement_production(void *data)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;
	int len = sizeof(sw_service_port_msg);

	sw_service_port_msg *msg = NULL;		   
	msg = (sw_service_port_msg *)data;

	msg->action = CMD_SWITCH_SERVICE_PORT_MEASUREMENT_PRODUCTION;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
					, (u8_t *)msg, sizeof(sw_service_port_msg)
					, &rc);
	
	PRINT_LOG(PRINT_VAL,"rv = %d", rv);
	if(rv) return rv;
	return (int)rc;


}

int bsp_service_port_measurement_production_del(void *data)
{

	int rv = RT_OK;
	int unit = 0;
	ipc_t rc = 0;
	int len = sizeof(sw_service_port_msg);

	sw_service_port_msg *msg = NULL;		   
	msg = (sw_service_port_msg *)data;

	msg->action = CMD_SWITCH_SERVICE_PORT_MEASUREMENT_PRODUCTION_DEL;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
					, (u8_t *)msg, sizeof(sw_service_port_msg)
					, &rc);
	
	if(rv) return rv;
	return (int)rc;


}

int bsp_gpon_olt_ds_bcast(void * data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    int len = sizeof(sw_service_port_msg);
    sw_service_port_msg *msg = NULL;
    msg = (sw_service_port_msg *)data;

    msg->action = CMD_SWITCH_SERVICE_PORT_DS_BCAST_CONFIGURE;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
                , (u8_t *)msg, sizeof(sw_service_port_msg)
                , (u8_t *)msg, &len
                , &rc);
    if(rv){
        return rv;
    }

    return rc;
}

int bsp_ds_bcast_running_config_get(void *data)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    int len = sizeof(sw_service_port_msg);
    sw_service_port_msg *msg = NULL;
    msg = (sw_service_port_msg *)data;
    msg->action = CMD_SWITCH_SERVICE_PORT_DS_BCAST_RUNNING_CONFIG;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_SERVICE_PORT
                , (u8_t *)msg, sizeof(sw_service_port_msg)
                , (u8_t *)msg, &len
                , &rc);
    if(rv){
        return rv;
    }
    return rc;
}




/*ended*/


