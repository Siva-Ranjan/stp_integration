
#include <bcm/types.h>
#include <bcm/error.h>

#include <app_types.h>
#include <app_global.h>
#include <time_stamp.h>
#include <log.h>
#include "port_parse.h"
#include "ipc_global.h"
#include "module_interface.h"
#include <queue_msg.h>

#include <shared/port.h>
#include <bcm/types.h>
#include <bcm/stg.h>
#include <soc/types.h>
#include <soc/defs.h>
#include <bcm/port.h>
#include <bcm/switch.h>
#include <bcm/stat.h>
#include <bcm/trunk.h>
#include <bcm_int/common/trunk.h>
#include <bcm/stg.h>
#include <bcm/field.h>
#include <bcm/cosq.h>
#include <switch_cmd.h>


#define BCM_PORT_ATTR_ALL_MASK      0xffffffff 

int bcm_shell_port_info_get(bcm_port_t port_id, bcm_port_info_t* data)
{
	int unit = 0, i = 0, r = 0;
	bcm_port_t phy_port_id = 0;
	int rv = RT_OK;
	uint32 mask;
	
	mask = BCM_PORT_ATTR_ALL_MASK;
#if 0
	ForeachAllPort(port_id){		 
		//if(oltport_is_member(port_id, pbmp)){
			phy_port_id = if_panel_to_sw(port_id);
		//}
		port_info_init(unit, phy_port_id, &data[i], mask);
		if ((r |= bcm_port_selective_get(unit, phy_port_id, &data[i])) < 0) {
            PRINT_LOG("Error: Could not get port information: %s\n", bcm_errmsg(r));
        }

		rv = brief_port_info(unit, phy_port_id, &data[i], mask);
		if(rv){
			print_err("port info get failed.", bcm_errmsg(rv));
			return RT_ERR;
		}	
		
		PRINT_LOG("data[%d]:%d",i &data[i].speed);

		i++;
		
	}
#else	
	phy_port_id = if_panel_to_sw(port_id);
	port_info_init(unit, phy_port_id, data, mask);
    if ((r |= bcm_port_selective_get(unit, phy_port_id, data)) < 0) {
        PRINT_LOG("Error: Could not get port information: %s\n", bcm_errmsg(r));
    }

	rv = brief_port_info(unit, phy_port_id, data, mask);
	if(rv){
		print_err("port info get failed.", bcm_errmsg(rv));
		return RT_ERR;
	}		
				
#endif

	return rv;
}


ipc_t sw_bcm_shell_debug_cmd(int resp_mod, int cmd, u8_t *data, int len)
{
	ipc_t rc = RT_OK;
    switch_debug_msg *debug_msg = NULL;
	
	//switch_bcm_shell_debug_msg *debug_portinfo_msg = NULL;
    debug_msg = (switch_debug_msg *)data;
	
    //PRINT_LOG(PRINT_VAL, "debug_msg->action：%d", debug_msg->action);
	switch(debug_msg->action){
		case CMD_SWITCH_BCM_SHELL_CMD:
			sh_process_command(0, debug_msg->cmd);
			break;
		case CMD_SWITCH_BCM_SHELL_PORTSTAT_GET:			
			rc = bcm_shell_port_info_get(debug_msg->port_id, debug_msg->msg);			
			ipc_ack(resp_mod, cmd, (u8_t *)debug_msg, sizeof(switch_debug_msg), &rc);
        	rc = RT_HAS_SEND_ACK;
			break;			
		default:
			break;
	}
		
    return rc;
}

