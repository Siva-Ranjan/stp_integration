
/*
 * FileName:		 -switch_service_port_vty.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *		set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:		   
 * 
 */

#include <zebra.h>
#include <thread.h>
#include <command.h>
#include <global.h>


#include <app_types.h>
#include <app_global.h>

#include <port_parse.h>
#include <log.h>
#include <bcm/types.h>
#include <bcm/error.h>
#include <soc/types.h>
#include <bcm/switch.h>

#include <shared/bitop.h>
#include <shared/bsl.h>
#include <sw_service_port.h>
#include <vty_switch_err.h>
#include <switch_err.h>

/*added by YCM @20180718*/
#include <err.h>
#include <cmd_help.h>
#include <pon_config.h>
#include <gpon_olt.h>
#include <gpon_onu_if.h>
#include <pon_onu_cmd.h>

extern gpon_olt_factory_mode_t g_gpon_olt_factoryMode[SYS_PON_PORT_MAX];   //added by YCM @20180918


#if 0
#ifndef gpon_plat_msg

typedef struct gpon_plat_msg_t{
    dev_id_t        dev_id;

    pon_id_t        pon_id; 
    onu_id_t        onu_id; 
    u32_t           action; 
    u32_t           sub_action; 
    u8_t            msg[PLAT_MSG_SIZE];
    gem_port_id_t   gem_port_id;
    alloc_id_t      alloc_id;
    uint16_t        vlan_id;
    flow_id_t       flow_id;
    uint8_t         mac_addr[6];
}gpon_plat_msg;

#endif
#endif

/*ended*/


DEFUN (service_port_test,
     service_port_test_cmd,
     "service-port test",
     "Service-port configuration.\n"
     "Service-port test configuration.\n"
     )
{
	int rv = RT_OK;

	rv = bsp_service_port_test();
	if (rv != BCM_E_NONE)
		vty_out(vty, "Test service port fialed. (%d)%s", rv, VTY_NEWLINE);

	return CMD_SUCCESS;
}


DEFUN (service_port_conf,
	service_port_conf_cmd,
	"service-port INDEX gemport INDEX gpon PORT ge PORT vlan VID user-vlan VID",
	"Service port configuration.\n"
	"<0-1023> Index of service virtual port.\n"
	"GEM port configuration.\n"
	"<0-1023> Gem Index.\n"
	"Port(PON) configuration.\n"
	"<1-16> Port id (PON).\n"
	"Port(GE) configuration.\n"
	"<1-4> Port id (GE).\n"
	"Port(GE) VLAN configuration.\n"
	"<1-4093> vlan.\n"
	"Port(PON) VLAN configuration.\n"
	"<1-4093> VLAN id.\n"
	)
{
	int rv = RT_OK;
	uint32 vlan = 0;
	
	sw_service_port_msg msg;
	memset(&msg, 0x00, sizeof(sw_service_port_msg));
	sprintf(msg.msg, "%s,%s,%s,%s,%s,%s", argv[0], argv[1], argv[2], argv[3], argv[4], argv[5]);	

	uint32 vlanid = atoi(argv[4]);
	uint32 user_vlanid = atoi(argv[5]);

	PRINT_LOG(PRINT_VAL, "%d %d", vlanid, user_vlanid);
	
	rv = bsp_service_port_conf(&msg);
	if(rv == 1)
		vty_out(vty, "Error: VLAN(%d) not exist. (%d)%s", vlanid, rv, VTY_NEWLINE);
	if(rv == 2)
		vty_out(vty, "Error: VLAN(%d) not exist. (%d)%s", user_vlanid, rv, VTY_NEWLINE);
	return CMD_SUCCESS;
	
	if (rv != BCM_E_NONE)
		vty_out(vty, "Set service port fialed. (%d)%s", rv, VTY_NEWLINE);

	return CMD_SUCCESS;
}

	

DEFUN (vty_service_port_conf_del_single,
  vty_service_port_conf_del_single_cmd,
  "no service-port "CMD_SERVICE_PORT_INDEX_RANGE" ",
  NO_STR
	CMD_SERVICE_PORT_PROMPT
	CMD_SERVICE_PORT_INDEX_PROMPT)
{
	int rv = RT_OK;
	sw_service_port_msg msg;
	msg.rsv = atoi(argv[0]);
	rv = bsp_service_port_conf_del_single(&msg);
	if (rv != BCM_E_NONE)
		vty_out(vty, "Del service port fialed. (%d)%s", rv, VTY_NEWLINE);

	return CMD_SUCCESS;
}	

DEFUN (vty_service_port_conf_del_all,
  vty_service_port_conf_del_all_cmd,
  "no service-port all",
  NO_STR
  CMD_SERVICE_PORT_PROMPT
  "Delete all.\n")
{
	int rv = RT_OK;
	sw_service_port_msg msg;
	
	rv = bsp_service_port_conf_del_all(&msg);
	if (rv != BCM_E_NONE)
		vty_out(vty, "  Del service port fialed. (%d)%s", rv, VTY_NEWLINE);

	return CMD_SUCCESS;
}	

  DEFUN (vty_service_port_conf_del_by_port,
    vty_service_port_conf_del_by_port_cmd,
    "no service-port pon "CMD_PON_PORT_STR,
    NO_STR
    CMD_SERVICE_PORT_PROMPT
    CMD_PON_PORT_ID
    CMD_PON_PORT_STR)
  {
      int rv = RT_OK;
      sw_service_port_msg msg;
      
      memset(&msg,0x00,sizeof(sw_service_port_msg));
      msg.rsv = atoi(argv[0]);
      rv = bsp_service_port_conf_del_by_port(&msg);
      if (rv != BCM_E_NONE)
          vty_out(vty, "  Del service port fialed. (%d)%s", rv, VTY_NEWLINE);
  
      return CMD_SUCCESS;
  }

/*
no service-port index
no service-port all
no service-port gpon 0/1
no service-port gpon 0/1 onu 1 
no service-port gpon 0/1 onu 1 gemport 1
*/
DEFUN (vty_service_port_conf_delete,
    vty_service_port_conf_delete_by_onu_cmd,
    "no service-port gpon "CMD_GPON_OLT_ID_FORMAT" onu "CMD_GPON_ONU_ID_STR"",
    CMD_NO_PROMPT
    CMD_SERVICE_PORT_PROMPT
    CMD_GPON_OLT_INTERFACE
    CMD_GPON_OLT_ID_FORMAT_PROMPT
    CMD_ONU_ID_RANGE_PROMPT
    CMD_ONU_ID_RANGE_PROMPT)
{
    int rv = RT_OK;
    UINT8 device_id = 0, pon_id = 0, onu_id = 0;
    sw_service_port_msg msg = {0};
    sw_service_port_vlan_func_t *p_service_port;

    p_service_port = (sw_service_port_vlan_func_t *)msg.msg;
    
    switch(argc){
        case 1:
            VTY_DEVICE_ID_PON_ID_FORMAT_PARSE_2(argv[0], device_id, pon_id);
            msg.rsv = SW_SERVICEPORT_CMD_DELETE_BY_PON;
            break;
        case 2:
            VTY_DEVICE_ID_PON_ID_FORMAT_PARSE_2(argv[0], device_id, pon_id);
            onu_id = atoi(argv[1]);
            msg.rsv = SW_SERVICEPORT_CMD_DELETE_BY_ONU;
            break;
        case 3:
            VTY_DEVICE_ID_PON_ID_FORMAT_PARSE_2(argv[0], device_id, pon_id);
            onu_id = atoi(argv[1]);
            p_service_port->gem_idx = atoi(argv[2]);
            msg.rsv = SW_SERVICEPORT_CMD_DELETE_BY_GEMINDEX;
            break;
        default:
            vty_out(vty, "  Error: argc = %d!%s", argc, VTY_NEWLINE);
            return CMD_SUCCESS;
    }
    
    p_service_port->pon_id = pon_id;
    p_service_port->onu_id = onu_id;
    
    rv = bsp_service_port_conf_delete(&msg);
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}
ALIAS (vty_service_port_conf_delete,
    vty_service_port_conf_delete_by_pon_cmd,
    "no service-port gpon "CMD_GPON_OLT_ID_FORMAT"",
    CMD_NO_PROMPT
    CMD_SERVICE_PORT_PROMPT
    CMD_GPON_OLT_INTERFACE
    CMD_GPON_OLT_ID_FORMAT_PROMPT);
ALIAS (vty_service_port_conf_delete,
    vty_service_port_conf_delete_by_gemport_cmd,
    "no service-port gpon "CMD_GPON_OLT_ID_FORMAT" onu "CMD_GPON_ONU_ID_STR" gemport "CMD_GPON_ONU_GEMPORT_ID_VALUE"",
    CMD_NO_PROMPT
    CMD_SERVICE_PORT_PROMPT
    CMD_GPON_OLT_INTERFACE
    CMD_GPON_OLT_ID_FORMAT_PROMPT
    CMD_ONU_ID_RANGE_PROMPT
    CMD_ONU_ID_RANGE_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT);

DEFUN (vty_service_port_conf_show_all,
    vty_service_port_conf_show_all_cmd,
    "show service-port all",
    CMD_SHOW
    CMD_SERVICE_PORT_PROMPT
    CMD_ALL_PROMPT)
{
	int rv = RT_OK;
	int i = 0;
	char buf[15*4] = {0};
	char buf_pon[8] = {0};
	sw_service_port_msg msg;
	sw_service_port_tbl_t *tmp = NULL;
	int shmid;
    UINT16 totalNum = 0;
    UINT8 device_id = 0, pon_id = 0, onu_id = 0;
    UINT8 flag = 0; //0: all, 1: pon, 2: onu.
    UINT8 gem_index = 0;
        
    switch(argc){
        case 1: //by pon
            VTY_DEVICE_ID_PON_ID_FORMAT_PARSE_2(argv[0], device_id, pon_id);
            flag = 1;
            break;
        case 2: //by onu
            VTY_DEVICE_ID_PON_ID_FORMAT_PARSE_2(argv[0], device_id, pon_id);
            onu_id = atoi(argv[1]);
            flag = 2;
            break;
        case 3: //by gemindex
            VTY_DEVICE_ID_PON_ID_FORMAT_PARSE_2(argv[0], device_id, pon_id);
            onu_id = atoi(argv[1]);
            gem_index = atoi(argv[2]);
            flag = 3;
            break;
        default:  //by all
            flag = 0;
            break;
    }

    tmp = (sw_service_port_tbl_t *)get_share_memory(&shmid, (key_t)KEY_GET_SERVICE_PORT_ALL, V_PORT_MAX*sizeof(sw_service_port_tbl_t));
	rv = bsp_service_port_conf_show(&msg);
	if (rv != BCM_E_NONE)
		vty_out(vty, "  Error, show service port fialed. (%d)%s", rv, VTY_NEWLINE);

    #if 0
	vty_out(vty, "  ------------------------------------------------%s", VTY_NEWLINE);	
	sprintf(buf, "%5s %5s %4s %4s %10s %6s %6s"
				, "ID", "GPON", "Onu", "GEM"
				, "User-vlan", "Cvlan", "Svlan");
	vty_out(vty, "%s %s", buf, VTY_NEWLINE);
	for(i = 0; i < V_PORT_MAX; i++)
	{
		memset(buf, 0x00, sizeof(buf));
		memset(buf_pon, 0x00, sizeof(buf_pon));
		
		if((tmp[i].flag == -1) && (tmp[i].id == -1))
			continue;
		
		//vty_out(vty, "0x%x %s", tmp[i].gport, VTY_NEWLINE);
		if(tmp[i].vlan && tmp[i].cvlan && tmp[i].svlan){
			sprintf(buf_pon, "%s%02d", "0/", tmp[i].pon_id);
			//vty_out(vty, " %4d %5s %4d %4d %10d %6d %6d   %s", tmp[i].id, buf_pon, tmp[i].onu_id, tmp[i].gem_idx, tmp[i].vlan, tmp[i].cvlan, tmp[i].svlan, VTY_NEWLINE);
			sprintf(buf, " %4d %5s %4d %4d %10d %6d %6d"
				, tmp[i].id
				, buf_pon
				, tmp[i].onu_id
				, tmp[i].gem_idx
				, tmp[i].vlan
				, tmp[i].cvlan
				, tmp[i].svlan);
			vty_out(vty, "%s %s", buf, VTY_NEWLINE);
		}
		else if(tmp[i].vlan && !tmp[i].cvlan && tmp[i].svlan){
			//vty_out(vty, " %4d %5s %4d %4d %10s %6s %6s %s", tmp[i].id, tmp[i].pon_id, tmp[i].onu_id, tmp[i].gem_idx, tmp[i].vlan, "-"//, tmp[i].cvlan, tmp[i].svlan, VTY_NEWLINE);
			sprintf(buf_pon, "0/%02d", tmp[i].pon_id);
			sprintf(buf, " %4d %5s %4d %4d %10d %6s %6d"
				, tmp[i].id
				, buf_pon
				, tmp[i].onu_id
				, tmp[i].gem_idx
				, tmp[i].vlan
				, "-"
				, tmp[i].svlan);
			vty_out(vty, "%s %s", buf, VTY_NEWLINE);

		}
		else if(!tmp[i].vlan && !tmp[i].cvlan && tmp[i].svlan){
			sprintf(buf_pon, "0/%02d", tmp[i].pon_id);
			//vty_out(vty, " %4d %5s %4d %4d %10s %6s %6s %s", tmp[i].id, buf_pon, tmp[i].onu_id, tmp[i].gem_idx, "-", "-", tmp[i].svlan, VTY_NEWLINE);				
			sprintf(buf, " %4d %5s %4d %4d %10s %6s %6d"
				, tmp[i].id
				, buf_pon
				, tmp[i].onu_id
				, tmp[i].gem_idx
				, "-"
				, "-"
				, tmp[i].svlan);
			vty_out(vty, "%s %s", buf, VTY_NEWLINE);

		}			
		else{
			sprintf(buf_pon, "%s%02d", "0/", tmp[i].pon_id);
			//vty_out(vty, " %4d %5s %4d %4d %10s %6s %6s %s", tmp[i].id, buf_pon, tmp[i].onu_id, tmp[i].gem_idx, "-", tmp[i].vlan, "-", "-", VTY_NEWLINE);
			sprintf(buf, " %4d %5s %4d %4d %10s %6s %6s"
				, tmp[i].id
				, buf_pon
				, tmp[i].onu_id
				, tmp[i].gem_idx
				, "-"
				, "-"
				, "-");
			vty_out(vty, "%s %s", buf, VTY_NEWLINE);

		}
				
	}
    #else

    vty_out(vty, "  --------------------------------------------------------------------------------%s", VTY_NEWLINE);
    vty_out(vty, "  Index PON-ID  ONU-ID  GEMPORT  USER-VLAN  CVLAN  SVLAN  MIN-BW(kbps) MAX-BW(kbps)%s", VTY_NEWLINE);
    vty_out(vty, "  --------------------------------------------------------------------------------%s", VTY_NEWLINE);

    totalNum = 0;
    for(i = 0; i < V_PORT_MAX; i++)
    {
        if((tmp[i].flag == -1) && (tmp[i].id == -1))
            continue;

        switch(flag){
            case 0: //by all
                break;
            case 1: //by pon
                if(pon_id != tmp[i].pon_id)
                    continue;
                break;
            case 2: //by onu
                if(pon_id != tmp[i].pon_id || onu_id != tmp[i].onu_id)
                    continue;
                break;
            case 3: //by gemindex
                if(pon_id != tmp[i].pon_id || onu_id != tmp[i].onu_id || gem_index != tmp[i].gem_idx)
                   continue; 
                break;
            default:
                break;
        }
        
        vty_out(vty, "   %-4d  0/%-3d   %-5d   %-6d   "
                                , tmp[i].id, tmp[i].pon_id, tmp[i].onu_id, tmp[i].gem_idx);

        if(tmp[i].vlan && tmp[i].cvlan && tmp[i].svlan){
            vty_out(vty, "%-8d  %-5d  %-5d    ", tmp[i].vlan, tmp[i].cvlan, tmp[i].svlan);
        }
        else if(tmp[i].vlan && !tmp[i].cvlan && tmp[i].svlan){
            vty_out(vty, "%-8d  %-5s  %-5d    ", tmp[i].vlan, "-", tmp[i].svlan);
        }
        else if(!tmp[i].vlan && !tmp[i].cvlan && tmp[i].svlan){
            vty_out(vty, "%-8s  %-5s  %-5d    ", "untag", "-", tmp[i].svlan);
        }
        else{
            vty_out(vty, "%-10s %-3s  %-5s    ", "transparent", "-", "-");
        }
        
        if(1 == tmp[i].ds_traffic){
            vty_out(vty, "%-10u  %-10u ", tmp[i].min_bw, tmp[i].max_bw);
        }
        else{
            vty_out(vty, "%-10s  %-10s ", "-", "-");
        }
        
        vty_out(vty, "%s", VTY_NEWLINE);
        
        totalNum++;
    }

    vty_out(vty, "  --------------------------------------------------------------------------------%s", VTY_NEWLINE);
    vty_out(vty, "  Total Num: %d%s", totalNum, VTY_NEWLINE);
    
    #endif
    
    share_memory_remove(tmp);
    share_memory_delete(shmid);

    return CMD_SUCCESS;
}
ALIAS  (vty_service_port_conf_show_all,
     vty_service_port_conf_show_by_pon_cmd,
     "show service-port gpon "CMD_GPON_OLT_ID_FORMAT"",
     CMD_SHOW
     CMD_SERVICE_PORT_PROMPT
     CMD_GPON_OLT_INTERFACE
     CMD_GPON_OLT_ID_FORMAT_PROMPT);
ALIAS   (vty_service_port_conf_show_all,
    vty_service_port_conf_show_by_onu_cmd,
    "show service-port gpon "CMD_GPON_OLT_ID_FORMAT" onu "CMD_GPON_ONU_ID_STR"",
    CMD_SHOW
    CMD_SERVICE_PORT_PROMPT
    CMD_GPON_OLT_INTERFACE
    CMD_GPON_OLT_ID_FORMAT_PROMPT
    CMD_ONU_ID_RANGE_PROMPT
    CMD_ONU_ID_RANGE_PROMPT);
ALIAS   (vty_service_port_conf_show_all,
    vty_service_port_conf_show_by_gemport_cmd,
    "show service-port gpon "CMD_GPON_OLT_ID_FORMAT" onu "CMD_GPON_ONU_ID_STR" gemport "CMD_GPON_ONU_GEMPORT_ID_VALUE"",
    CMD_SHOW
    CMD_SERVICE_PORT_PROMPT
    CMD_GPON_OLT_INTERFACE
    CMD_GPON_OLT_ID_FORMAT_PROMPT
    CMD_ONU_ID_RANGE_PROMPT
    CMD_ONU_ID_RANGE_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT);


////////////////////////////////////////////////////////////////////////////////////////////
// new 
	 
DEFUN (vty_sw_service_port_transparent_all,
    vty_sw_service_port_transparent_all_cmd,
    "service-port (desc|"CMD_SERVICE_PORT_INDEX_RANGE") gpon "CMD_GPON_OLT_ID_FORMAT" onu "CMD_GPON_ONU_ID_STR" gemport "CMD_GPON_ONU_GEMPORT_ID_VALUE" transparent",
    CMD_SERVICE_PORT_PROMPT
    "Service port description.\n"
    CMD_SERVICE_PORT_INDEX_PROMPT
    CMD_GPON_PROMPT
    CMD_GPON_OLT_ID_FORMAT_PROMPT
    CMD_ONU_PROMPT
    CMD_ONU_ID_RANGE_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT
    "mode transparent.\n")
{
    int rv = CMD_SUCCESS;
    char buf[10] = {0};
    UINT8 device_id = 0, pon_id_temp = 0;
    UINT16  len = 0;
    gpon_plat_msg plat_msg;
    gpon_onu_gem_index_t *p_gem_index;
    UINT16 *p_gemport_id;
    UINT16 gemport_id = 0, gem_index = 0;
    UINT8 pon_id, onu_id;
    uint32 sp_idx;
    sw_service_port_msg msg;
    sw_service_port_vlan_func_t *p_service_port_vlan_func;

    if(!strcmp(argv[0], "desc")){
     sp_idx = -1;
    }else 
     sp_idx = atoi(argv[0]);

    len = strlen(argv[1]);
    if(len >= 10){
     vty_out(vty, "   Error: %s format should be 0/1-%d%s", CMD_GPON_OLT_ID_FORMAT, SYS_PON_PORT_MAX, VTY_NEWLINE);
     return CMD_SUCCESS;
    }
    memcpy(buf, argv[1], len);

    VTY_DEVICE_ID_PON_ID_FORMAT_PARSE(device_id, pon_id_temp, buf)

    pon_id = pon_id_temp - 1;
    onu_id = atoi(argv[2]);
    gem_index = atoi(argv[3]);

    memset(&plat_msg, 0x00, sizeof(gpon_plat_msg));
    p_gem_index = (gpon_onu_gem_index_t *)plat_msg.msg;
    p_gem_index->pon_id = pon_id;
    p_gem_index->onu_id = onu_id;
    p_gem_index->gem_index = gem_index;
     
    rv = bsp_gpon_onu_if_get_gemport_id_by_index(&plat_msg);
    if(CMD_SUCCESS != rv){
    	 if(ONU_IF_RT_ONU_NOT_EXIST == rv){
    			 vty_out(vty, "  Failure: The ONU does not exist!%s",VTY_NEWLINE);
    	 }
    	 else if(ONU_IF_RT_GEM_INDEX_NOT_EXIST == rv){
    			 vty_out(vty, "  Failure: The GEM index does not exist!%s",VTY_NEWLINE);
    	 }
    	 else if(GPON_OLT_RT_LINE_PROF_NOT_EXIST == rv){
    			 vty_out(vty, "  Failure: The line-profile does not exist!%s",VTY_NEWLINE);
    	 }
    	 else if(GPON_OLT_RT_ADD_MODE_ERR == rv){
    			 vty_out(vty, "  Failure: The ONU add-mode error!%s",VTY_NEWLINE);
    	 }	 
    	 else{
    			 vty_out(vty, "  Error: Operation fail[%d]!%s", rv,VTY_NEWLINE);
    	 }

    	 return CMD_SUCCESS;
    }

    p_gemport_id = (UINT16 *)&plat_msg;
    gemport_id = *p_gemport_id;

#if 0
    vty_out(vty, "  pon_id: %d%s", pon_id,VTY_NEWLINE);
    vty_out(vty, "  onu_id: %d%s", onu_id,VTY_NEWLINE);
    vty_out(vty, "  gem_index: %d%s", gem_index,VTY_NEWLINE);
    vty_out(vty, "  gemport_id: %d%s", gemport_id,VTY_NEWLINE);
#endif

    memset(&msg, 0x00, sizeof(sw_service_port_msg));
    p_service_port_vlan_func = (sw_service_port_vlan_func_t *)msg.msg;
    p_service_port_vlan_func->serv_port_idx = sp_idx;
    p_service_port_vlan_func->pon_id = pon_id_temp;
    p_service_port_vlan_func->onu_id = onu_id;
    p_service_port_vlan_func->gem_idx = gem_index;
    p_service_port_vlan_func->gemport_id = gemport_id;

    if(6 == argc){
        p_service_port_vlan_func->ds_traffic = 1;
        p_service_port_vlan_func->min_bw = (UINT32)strtoul(argv[4], NULL, 0);
        p_service_port_vlan_func->max_bw = (UINT32)strtoul(argv[5], NULL, 0);
    }

    rv = bsp_sw_service_port_transparent_all(&msg);
    SW_CHECK_VP_RV(rv);


    return CMD_SUCCESS;
}
ALIAS  (vty_sw_service_port_transparent_all,
    vty_sw_service_port_transparent_all_with_ds_traffic_cmd,
    "service-port (desc|"CMD_SERVICE_PORT_INDEX_RANGE") gpon "CMD_GPON_OLT_ID_FORMAT" onu "CMD_GPON_ONU_ID_STR" gemport "CMD_GPON_ONU_GEMPORT_ID_VALUE" transparent ds-traffic min "CMD_RATE_RANGE" max "CMD_RATE_RANGE"",
    CMD_SERVICE_PORT_PROMPT
    "Service port description.\n"
    CMD_SERVICE_PORT_INDEX_PROMPT
    CMD_GPON_PROMPT
    CMD_GPON_OLT_ID_FORMAT_PROMPT
    CMD_ONU_PROMPT
    CMD_ONU_ID_RANGE_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT
    "mode transparent.\n"
    CMD_DS_TRAFFIC_PROMPT
    CMD_MIN_RATE_PROMPT
    CMD_MIN_RATE_PROMPT
    CMD_MAX_RATE_PROMPT
    CMD_MAX_RATE_PROMPT);

/*added by YCM @20180718*/
DEFUN (vty_sw_service_port_translate_untag_to_svlan,
    vty_sw_service_port_translate_untag_to_svlan_cmd,
    "service-port (desc|"CMD_SERVICE_PORT_INDEX_RANGE") gpon "CMD_GPON_OLT_ID_FORMAT" onu "CMD_GPON_ONU_ID_STR" gemport "CMD_GPON_ONU_GEMPORT_ID_VALUE" user-vlan untag vlan "CMD_VLAN_ID_VALUE"",
    CMD_SERVICE_PORT_PROMPT
    "Service port description.\n"
    CMD_SERVICE_PORT_INDEX_PROMPT
    CMD_GPON_PROMPT
    CMD_GPON_OLT_ID_FORMAT_PROMPT
    CMD_ONU_PROMPT
    CMD_ONU_ID_RANGE_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT
    CMD_USER_VLAN_PROMPT
    CMD_UNTAG_PROMPT
    CMD_VLAN_PROMPT
    CMD_VLAN_ID_PROMPT)
{
	int rv = CMD_SUCCESS;
	char buf[10] = {0};
	UINT8 device_id = 0, pon_id_temp = 0;
	UINT16  len = 0;
	gpon_plat_msg plat_msg = {0};
	gpon_onu_gem_index_t *p_gem_index = NULL;
	UINT16 *p_gemport_id = NULL;
	UINT16 gemport_id = 0, gem_index = 0;
	UINT8 pon_id = 0, onu_id = 0;
	uint32 vlanid = 0, svlan = 0;
	uint32 sp_idx = 0;
	sw_service_port_msg msg = {0};
	sw_service_port_vlan_func_t *p_service_port_vlan_func = NULL;

	PRINT_LOG(PRINT_VAL, "argv[0]=%s", argv[0]);

	if(!strcmp(argv[0], "desc")){
		sp_idx = -1;
	}else	
		sp_idx = atoi(argv[0]);

	len = strlen(argv[1]);
	if(len >= 10){
	  vty_out(vty, "   Error: %s format should be 0/1-%d%s", CMD_GPON_OLT_ID_FORMAT, SYS_PON_PORT_MAX, VTY_NEWLINE);
	  return CMD_SUCCESS;
	}
	memcpy(buf, argv[1], len);

	VTY_DEVICE_ID_PON_ID_FORMAT_PARSE(device_id, pon_id_temp, buf)

	pon_id = pon_id_temp - 1;
	onu_id = atoi(argv[2]);
	gem_index = atoi(argv[3]);
	
	svlan = atoi(argv[4]);
	PRINT_LOG(PRINT_VAL, "svlan=%d", svlan);
	memset(&plat_msg, 0x00, sizeof(gpon_plat_msg));
	p_gem_index = (gpon_onu_gem_index_t *)plat_msg.msg;
	p_gem_index->pon_id = pon_id;
	p_gem_index->onu_id = onu_id;
	p_gem_index->gem_index = gem_index;
    
  rv = bsp_gpon_onu_if_get_gemport_id_by_index(&plat_msg);
  if(CMD_SUCCESS != rv){
      if(ONU_IF_RT_ONU_NOT_EXIST == rv){
          vty_out(vty, "  Failure: The ONU does not exist!%s",VTY_NEWLINE);
      }
      else if(ONU_IF_RT_GEM_INDEX_NOT_EXIST == rv){
          vty_out(vty, "  Failure: The GEM index does not exist!%s",VTY_NEWLINE);
      }
      else if(GPON_OLT_RT_LINE_PROF_NOT_EXIST == rv){
          vty_out(vty, "  Failure: The line-profile does not exist!%s",VTY_NEWLINE);
      }
      else if(GPON_OLT_RT_ADD_MODE_ERR == rv){
          vty_out(vty, "  Failure: The ONU add-mode error!%s",VTY_NEWLINE);
      }   
      else{
          vty_out(vty, "  Error: Operation fail[%d]!%s", rv,VTY_NEWLINE);
      }

      return CMD_SUCCESS;
  }
  
  p_gemport_id = (UINT16 *)&plat_msg;
  gemport_id = *p_gemport_id;

  #if 0
  vty_out(vty, "  pon_id: %d%s", pon_id,VTY_NEWLINE);
  vty_out(vty, "  onu_id: %d%s", onu_id,VTY_NEWLINE);
  vty_out(vty, "  gem_index: %d%s", gem_index,VTY_NEWLINE);
  vty_out(vty, "  gemport_id: %d%s", gemport_id,VTY_NEWLINE);
  #endif

	memset(&msg, 0x00, sizeof(sw_service_port_msg));
	p_service_port_vlan_func = (sw_service_port_vlan_func_t *)msg.msg;
	p_service_port_vlan_func->serv_port_idx = sp_idx;
	p_service_port_vlan_func->pon_id 				= pon_id_temp;
	p_service_port_vlan_func->onu_id 				= onu_id;
	p_service_port_vlan_func->gem_idx 			= gem_index;
	p_service_port_vlan_func->gemport_id 		= gemport_id;
	p_service_port_vlan_func->svlan 				= svlan;
	
	p_service_port_vlan_func->vlan 					=  -1;
	p_service_port_vlan_func->cvlan 				=  -1;

    if(7 == argc){
        p_service_port_vlan_func->ds_traffic = 1;
        p_service_port_vlan_func->min_bw = (UINT32)strtoul(argv[5], NULL, 0);
        p_service_port_vlan_func->max_bw = (UINT32)strtoul(argv[6], NULL, 0);
    }

	rv = bsp_sw_service_port_translate_untag_to_vlan(&msg);
	SW_CHECK_VP_RV(rv);
	

  return CMD_SUCCESS;    
}
ALIAS (vty_sw_service_port_translate_untag_to_svlan,
    vty_sw_service_port_translate_untag_to_svlan_with_ds_traffic_cmd,
    "service-port (desc|"CMD_SERVICE_PORT_INDEX_RANGE") gpon "CMD_GPON_OLT_ID_FORMAT" onu "CMD_GPON_ONU_ID_STR" gemport "CMD_GPON_ONU_GEMPORT_ID_VALUE" user-vlan untag vlan "CMD_VLAN_ID_VALUE" ds-traffic min "CMD_RATE_RANGE" max "CMD_RATE_RANGE"",
    CMD_SERVICE_PORT_PROMPT
    "Service port description.\n"
    CMD_SERVICE_PORT_INDEX_PROMPT
    CMD_GPON_PROMPT
    CMD_GPON_OLT_ID_FORMAT_PROMPT
    CMD_ONU_PROMPT
    CMD_ONU_ID_RANGE_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT
    CMD_USER_VLAN_PROMPT
    CMD_UNTAG_PROMPT
    CMD_VLAN_PROMPT
    CMD_VLAN_ID_PROMPT
    CMD_DS_TRAFFIC_PROMPT
    CMD_MIN_RATE_PROMPT
    CMD_MIN_RATE_PROMPT
    CMD_MAX_RATE_PROMPT
    CMD_MAX_RATE_PROMPT);

DEFUN (vty_sw_service_port_translate_user_vlan_to_svlan,
    vty_sw_service_port_translate_user_vlan_to_svlan_cmd,
    "service-port (desc|"CMD_SERVICE_PORT_INDEX_RANGE") gpon "CMD_GPON_OLT_ID_FORMAT" onu "CMD_GPON_ONU_ID_STR" gemport "CMD_GPON_ONU_GEMPORT_ID_VALUE" user-vlan "CMD_VLAN_ID_VALUE" vlan "CMD_VLAN_ID_VALUE"",
    CMD_SERVICE_PORT_PROMPT
		"Service port description.\n"
    CMD_SERVICE_PORT_INDEX_PROMPT
    CMD_GPON_PROMPT
    CMD_GPON_OLT_ID_FORMAT_PROMPT
    CMD_ONU_PROMPT
    CMD_ONU_ID_RANGE_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT
    CMD_USER_VLAN_PROMPT
    CMD_USER_VLAN_ID_PROMPT
    CMD_VLAN_PROMPT
    CMD_VLAN_ID_PROMPT)
{
	int rv = CMD_SUCCESS;
	char buf[10] = {0};
	UINT8 device_id = 0, pon_id_temp = 0;
	UINT16 len = 0;
	gpon_plat_msg plat_msg;
	gpon_onu_gem_index_t *p_gem_index;
	UINT16 *p_gemport_id = 0;
	UINT16 gemport_id = 0, gem_index = 0;
	UINT8 pon_id = 0, onu_id = 0;
	uint32 vlanid = 0, svlan = 0;
	int32 sp_idx = 0;
	sw_service_port_msg msg;
	sw_service_port_vlan_func_t *p_service_port_vlan_func;
	
	if(!strcmp(argv[0], "desc")){
		sp_idx = -1;
	}else 
		sp_idx = atoi(argv[0]);
	
  len = strlen(argv[1]);
  if(len >= 10){
      vty_out(vty, "   Error: %s format should be 0/1-%d%s", CMD_GPON_OLT_ID_FORMAT, SYS_PON_PORT_MAX, VTY_NEWLINE);
      return CMD_SUCCESS;
  }
  memcpy(buf, argv[1], len);

  VTY_DEVICE_ID_PON_ID_FORMAT_PARSE(device_id, pon_id_temp, buf);

  pon_id = pon_id_temp - 1;
  onu_id = atoi(argv[2]);
  gem_index = atoi(argv[3]);
	PRINT_LOG(PRINT_VAL,"pon_id=%d onu_id=%d", pon_id, onu_id);
  memset(&plat_msg, 0x00, sizeof(gpon_plat_msg));
  p_gem_index = (gpon_onu_gem_index_t *)plat_msg.msg;
  p_gem_index->pon_id = pon_id;
  p_gem_index->onu_id = onu_id;
  p_gem_index->gem_index = gem_index;
  
  rv = bsp_gpon_onu_if_get_gemport_id_by_index(&plat_msg);
  if(CMD_SUCCESS != rv){
      if(ONU_IF_RT_ONU_NOT_EXIST == rv){
          vty_out(vty, "  Failure: The ONU does not exist!%s",VTY_NEWLINE);
      }
      else if(ONU_IF_RT_GEM_INDEX_NOT_EXIST == rv){
          vty_out(vty, "  Failure: The GEM index does not exist!%s",VTY_NEWLINE);
      }
      else if(GPON_OLT_RT_LINE_PROF_NOT_EXIST == rv){
          vty_out(vty, "  Failure: The line-profile does not exist!%s",VTY_NEWLINE);
      }
      else if(GPON_OLT_RT_ADD_MODE_ERR == rv){
          vty_out(vty, "  Failure: The ONU add-mode error!%s",VTY_NEWLINE);
      }   
      else{
          vty_out(vty, "  Error: Operation fail[%d]!%s", rv,VTY_NEWLINE);
      }

      return CMD_SUCCESS;
  }
  
  p_gemport_id = (UINT16 *)&plat_msg;
  gemport_id = *p_gemport_id;
	PRINT_LOG(PRINT_VAL,"argv[0]=%s sp_idx=%d", argv[0], sp_idx);

  #if 0
  vty_out(vty, "  pon_id: %d%s", pon_id,VTY_NEWLINE);
  vty_out(vty, "  onu_id: %d%s", onu_id,VTY_NEWLINE);
  vty_out(vty, "  gem_index: %d%s", gem_index,VTY_NEWLINE);
  vty_out(vty, "  gemport_id: %d%s", gemport_id,VTY_NEWLINE);
  #endif

	memset(&msg, 0x00, sizeof(sw_service_port_msg));
	vlanid = atoi(argv[4]);
	svlan = atoi(argv[5]);
	p_service_port_vlan_func = (sw_service_port_vlan_func_t *)msg.msg;
	p_service_port_vlan_func->serv_port_idx = sp_idx;
	p_service_port_vlan_func->pon_id 				= pon_id_temp;
	p_service_port_vlan_func->onu_id 				= onu_id;
	p_service_port_vlan_func->gem_idx 			= gem_index;
	p_service_port_vlan_func->gemport_id 		= gemport_id;
	p_service_port_vlan_func->vlan 					= vlanid;
	p_service_port_vlan_func->svlan 				= svlan;
	PRINT_LOG(PRINT_VAL,"serv_port_idx=%d vlanid=%d svlan=%d", p_service_port_vlan_func->serv_port_idx, vlanid, svlan);

    if(8 == argc){
        p_service_port_vlan_func->ds_traffic = 1;
        p_service_port_vlan_func->min_bw = (UINT32)strtoul(argv[6], NULL, 0);
        p_service_port_vlan_func->max_bw = (UINT32)strtoul(argv[7], NULL, 0);
    }

	rv = bsp_sw_service_port_translate_vlan_to_svlan(&msg);
	SW_CHECK_VP_RV(rv);

	return CMD_SUCCESS;    
}
ALIAS (vty_sw_service_port_translate_user_vlan_to_svlan,
    vty_sw_service_port_translate_user_vlan_to_svlan_with_ds_traffic_cmd,
    "service-port (desc|"CMD_SERVICE_PORT_INDEX_RANGE") gpon "CMD_GPON_OLT_ID_FORMAT" onu "CMD_GPON_ONU_ID_STR" gemport "CMD_GPON_ONU_GEMPORT_ID_VALUE" user-vlan "CMD_VLAN_ID_VALUE" vlan "CMD_VLAN_ID_VALUE" ds-traffic min "CMD_RATE_RANGE" max "CMD_RATE_RANGE"",
    CMD_SERVICE_PORT_PROMPT
    "Service port description.\n"
    CMD_SERVICE_PORT_INDEX_PROMPT
    CMD_GPON_PROMPT
    CMD_GPON_OLT_ID_FORMAT_PROMPT
    CMD_ONU_PROMPT
    CMD_ONU_ID_RANGE_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT
    CMD_USER_VLAN_PROMPT
    CMD_USER_VLAN_ID_PROMPT
    CMD_VLAN_PROMPT
    CMD_VLAN_ID_PROMPT
    CMD_DS_TRAFFIC_PROMPT
    CMD_MIN_RATE_PROMPT
    CMD_MIN_RATE_PROMPT
    CMD_MAX_RATE_PROMPT
    CMD_MAX_RATE_PROMPT);

DEFUN (vty_sw_service_port_translate_user_vlan_to_vlan_svlan,
    vty_sw_service_port_translate_user_vlan_to_vlan_svlan_cmd,
    "service-port (desc|"CMD_SERVICE_PORT_INDEX_RANGE") gpon "CMD_GPON_OLT_ID_FORMAT" onu "CMD_GPON_ONU_ID_STR" gemport "CMD_GPON_ONU_GEMPORT_ID_VALUE" user-vlan "CMD_VLAN_ID_VALUE" vlan "CMD_VLAN_ID_VALUE" svlan "CMD_VLAN_ID_VALUE"",
    CMD_SERVICE_PORT_PROMPT
    "Service port description.\n"
    CMD_SERVICE_PORT_INDEX_PROMPT
    CMD_GPON_PROMPT
    CMD_GPON_OLT_ID_FORMAT_PROMPT
    CMD_ONU_PROMPT
    CMD_ONU_ID_RANGE_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT
    CMD_USER_VLAN_PROMPT
    CMD_USER_VLAN_ID_PROMPT
    CMD_VLAN_PROMPT
    CMD_VLAN_ID_PROMPT
    CMD_SVLAN_PROMPT
    CMD_SVLAN_ID_PROMPT)
{
	int rv = CMD_SUCCESS;
	char buf[10] = {0};
	UINT8 device_id = 0, pon_id_temp = 0;
	UINT16  len = 0;
	gpon_plat_msg plat_msg;
	gpon_onu_gem_index_t *p_gem_index;
	UINT16 *p_gemport_id;
	UINT16 gemport_id = 0;
	UINT8 pon_id;
	UINT8 onu_id;
	UINT8 gem_index;
	uint32 vlan = 0, cvlan = 0, svlan = 0;
	uint32 sp_idx;
	sw_service_port_msg msg;
	sw_service_port_vlan_func_t *p_service_port_vlan_func;
	
	if(!strcmp(argv[0], "desc")){
		sp_idx = -1;
	}else 
		sp_idx = atoi(argv[0]);
	
	len = strlen(argv[1]);
	if(len >= 10){
	    vty_out(vty, "   Error: %s format should be 0/1-%d%s", CMD_GPON_OLT_ID_FORMAT, SYS_PON_PORT_MAX, VTY_NEWLINE);
	    return CMD_SUCCESS;
	}
	memcpy(buf, argv[1], len);

	VTY_DEVICE_ID_PON_ID_FORMAT_PARSE(device_id, pon_id_temp, buf)

	pon_id = pon_id_temp - 1;
	onu_id = atoi(argv[2]);
	gem_index = atoi(argv[3]);
	vlan = atoi(argv[4]);
	cvlan = atoi(argv[5]);
	svlan = atoi(argv[6]);

  memset(&plat_msg, 0x00, sizeof(gpon_plat_msg));
  p_gem_index = (gpon_onu_gem_index_t *)plat_msg.msg;
  p_gem_index->pon_id = pon_id;
  p_gem_index->onu_id = onu_id;
  p_gem_index->gem_index = gem_index;
  
  rv = bsp_gpon_onu_if_get_gemport_id_by_index(&plat_msg);
  if(CMD_SUCCESS != rv){
      if(ONU_IF_RT_ONU_NOT_EXIST == rv){
          vty_out(vty, "  Failure: The ONU does not exist!%s",VTY_NEWLINE);
      }
      else if(ONU_IF_RT_GEM_INDEX_NOT_EXIST == rv){
          vty_out(vty, "  Failure: The GEM index does not exist!%s",VTY_NEWLINE);
      }
      else if(GPON_OLT_RT_LINE_PROF_NOT_EXIST == rv){
          vty_out(vty, "  Failure: The line-profile does not exist!%s",VTY_NEWLINE);
      }
      else if(GPON_OLT_RT_ADD_MODE_ERR == rv){
          vty_out(vty, "  Failure: The ONU add-mode error!%s",VTY_NEWLINE);
      }   
      else{
          vty_out(vty, "  Error: Operation fail[%d]!%s", rv,VTY_NEWLINE);
      }

      return CMD_SUCCESS;
  }
  
  p_gemport_id = (UINT16 *)&plat_msg;
  gemport_id = *p_gemport_id;

  #if 0
  vty_out(vty, "  pon_id: %d%s", pon_id,VTY_NEWLINE);
  vty_out(vty, "  onu_id: %d%s", onu_id,VTY_NEWLINE);
  vty_out(vty, "  gem_index: %d%s", gem_index,VTY_NEWLINE);
  vty_out(vty, "  gemport_id: %d%s", gemport_id,VTY_NEWLINE);
  #endif

	memset(&msg, 0x00, sizeof(sw_service_port_msg));
	p_service_port_vlan_func = (sw_service_port_vlan_func_t *)msg.msg;
	p_service_port_vlan_func->serv_port_idx = sp_idx;
	p_service_port_vlan_func->pon_id = pon_id_temp;
	p_service_port_vlan_func->onu_id = onu_id;
	p_service_port_vlan_func->gem_idx = gem_index;
	p_service_port_vlan_func->gemport_id = gemport_id;
	p_service_port_vlan_func->vlan = vlan;
	p_service_port_vlan_func->cvlan = cvlan;
	p_service_port_vlan_func->svlan = svlan;

    if(9 == argc){
        p_service_port_vlan_func->ds_traffic = 1;
        p_service_port_vlan_func->min_bw = (UINT32)strtoul(argv[7], NULL, 0);
        p_service_port_vlan_func->max_bw = (UINT32)strtoul(argv[8], NULL, 0);
    }

	rv = bsp_sw_service_port_translate_vlan_to_cvlan_svlan(&msg);
	SW_CHECK_VP_RV(rv);

	return CMD_SUCCESS;  
}
ALIAS  (vty_sw_service_port_translate_user_vlan_to_vlan_svlan,
    vty_sw_service_port_translate_user_vlan_to_vlan_svlan_with_ds_traffic_cmd,
    "service-port (desc|"CMD_SERVICE_PORT_INDEX_RANGE") gpon "CMD_GPON_OLT_ID_FORMAT" onu "CMD_GPON_ONU_ID_STR" gemport "CMD_GPON_ONU_GEMPORT_ID_VALUE" user-vlan "CMD_VLAN_ID_VALUE" vlan "CMD_VLAN_ID_VALUE" svlan "CMD_VLAN_ID_VALUE" ds-traffic min "CMD_RATE_RANGE" max "CMD_RATE_RANGE"",
    CMD_SERVICE_PORT_PROMPT
    "Service port description.\n"
    CMD_SERVICE_PORT_INDEX_PROMPT
    CMD_GPON_PROMPT
    CMD_GPON_OLT_ID_FORMAT_PROMPT
    CMD_ONU_PROMPT
    CMD_ONU_ID_RANGE_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT
    CMD_GPON_ONU_GEMPORT_ID_PROMPT
    CMD_USER_VLAN_PROMPT
    CMD_USER_VLAN_ID_PROMPT
    CMD_VLAN_PROMPT
    CMD_VLAN_ID_PROMPT
    CMD_SVLAN_PROMPT
    CMD_SVLAN_ID_PROMPT
    CMD_DS_TRAFFIC_PROMPT
    CMD_MIN_RATE_PROMPT
    CMD_MIN_RATE_PROMPT
    CMD_MAX_RATE_PROMPT
    CMD_MAX_RATE_PROMPT);

/*ended*/

//service-port 1 ds-traffic min 20000 max 20000
//no service-port 1 ds-traffic
DEFUN (vty_sw_service_port_ds_traffic,
    vty_sw_service_port_ds_traffic_cmd,
    "service-port "CMD_SERVICE_PORT_INDEX_RANGE" ds-traffic min "CMD_RATE_RANGE" max "CMD_RATE_RANGE"",
    CMD_SERVICE_PORT_PROMPT
    CMD_SERVICE_PORT_INDEX_PROMPT
    CMD_DS_TRAFFIC_PROMPT
    CMD_MIN_RATE_PROMPT
    CMD_MIN_RATE_PROMPT
    CMD_MAX_RATE_PROMPT
    CMD_MAX_RATE_PROMPT)
{
    int rv = 0;
    sw_service_port_msg msg = {0};
    sw_service_port_vlan_func_t *p_vlan_func;

    p_vlan_func = (sw_service_port_vlan_func_t *)msg.msg;
    p_vlan_func->serv_port_idx = atoi(argv[0]);

    switch(argc){
        case 1:
            p_vlan_func->ds_traffic = 0;
            p_vlan_func->min_bw = 0;
            p_vlan_func->max_bw = 0;
            break;
        default:
            p_vlan_func->ds_traffic = 1;
            p_vlan_func->min_bw = (UINT32)strtoul(argv[1], NULL, 0);
            p_vlan_func->max_bw = (UINT32)strtoul(argv[2], NULL, 0);
            break;
    }

    rv = bsp_sw_service_port_ds_traffic(&msg);
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;  
}
ALIAS (vty_sw_service_port_ds_traffic,
    vty_sw_no_service_port_ds_traffic_cmd,
    "no service-port "CMD_SERVICE_PORT_INDEX_RANGE" ds-traffic",
    CMD_NO_PROMPT
    CMD_SERVICE_PORT_PROMPT
    CMD_SERVICE_PORT_INDEX_PROMPT
    CMD_DS_TRAFFIC_PROMPT);


/*added by YCM @20180908 for factory_mode*/
DEFUN_HIDDEN (vty_sw_service_port_factory_mode_set,
    vty_sw_service_port_factory_mode_set_cmd,
    "hide factory-mode (enable|disable) service-port (gpon-olt "CMD_GPON_OLT_ID_FORMAT"|all)",
    CMD_HIDE_PROMPT
    CMD_FACTORY_MODE_PROMPT
    CMD_ENABLE_PROMPT
    CMD_DISABLE_PROMPT
    CMD_SERVICE_PORT_PROMPT
    CMD_GPON_OLT_INTERFACE
    CMD_GPON_OLT_ID_FORMAT_PROMPT
    CMD_ALL_PROMPT)
{
    int rv = CMD_SUCCESS;
    char buf[10] = {0};
    UINT8 device_id = 0, pon_id = 0;
    UINT16  len = 0;
    sw_service_port_msg msg = {0};
    UINT8 id;

    if(!strcmp(argv[1], "all")){
        pon_id = 0;
        if(!strcmp(argv[0], "enable")){
            for(id = 0; id < SYS_PON_PORT_MAX; id++){
                if(0 == g_gpon_olt_factoryMode[id].service_port_state)
                    break;
            }
            if(SYS_PON_PORT_MAX == id){
                vty_out(vty, "  Failure: The factory-mode of service-port has been enabled!%s", VTY_NEWLINE);
                return CMD_SUCCESS;
            }
        }
        else{
            for(id = 0; id < SYS_PON_PORT_MAX; id++){
                if(1 == g_gpon_olt_factoryMode[id].service_port_state)
                    break;
            }
            if(SYS_PON_PORT_MAX == id){
                vty_out(vty, "  Failure: The factory-mode of service-port has been disabled!%s", VTY_NEWLINE);
                return CMD_SUCCESS;
            }
        }
    }
    else{
        len = strlen(argv[2]);
        if(len >= 10){
            vty_out(vty, "   Error: %s format should be 0/1-%d%s", CMD_GPON_OLT_ID_FORMAT, SYS_PON_PORT_MAX, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        memcpy(buf, argv[2], len);
        VTY_DEVICE_ID_PON_ID_FORMAT_PARSE(device_id, pon_id, buf);
        if(!strcmp(argv[0], "enable")){
            if(1 == g_gpon_olt_factoryMode[pon_id-1].service_port_state){
                vty_out(vty, "  Failure: The factory-mode of service-port has been enabled!%s", VTY_NEWLINE);
                return CMD_SUCCESS;
            }
        }
        else{
            if(0 == g_gpon_olt_factoryMode[pon_id-1].service_port_state){
                vty_out(vty, "  Failure: The factory-mode of service-port has been disabled!%s", VTY_NEWLINE);
                return CMD_SUCCESS;
            }
        }
    }
    msg.rsv = pon_id;

    if(!strcmp(argv[0], "enable")){
        rv = bsp_service_port_measurement_production(&msg);
        if(CMD_SUCCESS == rv){
            if(0 == pon_id){
                for(id = 0; id < SYS_PON_PORT_MAX; id++){
                    g_gpon_olt_factoryMode[id].service_port_state = 1;
                }
            }
            else{
                g_gpon_olt_factoryMode[pon_id-1].service_port_state = 1;
            }
        }
    }
    else{
        rv = bsp_service_port_measurement_production_del(&msg);
        if(CMD_SUCCESS == rv){
            if(0 == pon_id){
                for(id = 0; id < SYS_PON_PORT_MAX; id++){
                    g_gpon_olt_factoryMode[id].service_port_state = 0;
                }
            }
            else{
                g_gpon_olt_factoryMode[pon_id-1].service_port_state = 0;
            }
        }
    }
		
    SW_CHECK_VP_RV(rv);

    return CMD_SUCCESS;
}

/*ended*/

/////////////////////////////////////////////////////////////////////////////
//running-config

DEFUN(vty_service_port_show_running_config,
    vty_service_port_show_running_config_cmd,
    "show running-config service-port",
    CMD_SHOW
    CMD_RUNNING_CONFIG_PROMPT
    CMD_SERVICE_PORT_PROMPT)
{

    switch_service_port_config_write(vty);
    
    return CMD_SUCCESS;  
}


int switch_service_port_config_write(struct vty *vty)
{
    int i, shmid;
    int rv = CMD_SUCCESS;
    sw_service_port_tbl_t *tmp = NULL;
    sw_service_port_msg msg;


    vty_out(vty, "!%s", VTY_NEWLINE);
    vty_out(vty, "![service-port]%s", VTY_NEWLINE);	

    tmp = (sw_service_port_tbl_t *)get_share_memory(&shmid, (key_t)KEY_GET_SERVICE_PORT_ALL, V_PORT_MAX*sizeof(sw_service_port_tbl_t));
    if(NULL == tmp){
        vty_out(vty, "![Error] get_share_memory fail!%s", VTY_NEWLINE);
        goto DIRECT_EXIT;
    }
    rv = bsp_service_port_conf_show(&msg);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "![Error] Operation fail[%d]!%s", rv, VTY_NEWLINE);
        goto SHM_DATACH;  
    }

    for(i = 0; i < V_PORT_MAX; i++)
    {

    	/*check service-port true or false*/
    	if(tmp[i].onu_id == -1){
    		if(tmp[i].id > -1
    			&& tmp[i].gport >= 0x44000001
    			&& tmp[i].flag == SW_VP_TRANSPARENT_ALL){
    					/*hide factory-mode enable service-port gpon-olt 0/1*/							
    						if(tmp[i].gemport_id == 256){
    							//vty_out(vty,	"exit %s", VTY_NEWLINE);    //masked by YCM @20190121
    							switch(tmp[i].pon_id)
    							{
    								case 1:
    										vty_out(vty,	"hide factory-mode enable service-port gpon-olt 0/1 %s", VTY_NEWLINE);
    									break;
    								case 2:
    										vty_out(vty,	"hide factory-mode enable service-port gpon-olt 0/2 %s", VTY_NEWLINE);
    									break;
    								case 3:
    										vty_out(vty,	"hide factory-mode enable service-port gpon-olt 0/3 %s", VTY_NEWLINE);
    									break;
    								case 4:
    										vty_out(vty,	"hide factory-mode enable service-port gpon-olt 0/4 %s", VTY_NEWLINE);
    									break;
    								case 5:
    										vty_out(vty,	"hide factory-mode enable service-port gpon-olt 0/5 %s", VTY_NEWLINE);
    									break;
    								case 6:
    										vty_out(vty,	"hide factory-mode enable service-port gpon-olt 0/6 %s", VTY_NEWLINE);
    									break;
    								case 7:
    										vty_out(vty,	"hide factory-mode enable service-port gpon-olt 0/7 %s", VTY_NEWLINE);
    									break;
    								case 8:
    										vty_out(vty,	"hide factory-mode enable service-port gpon-olt 0/8 %s", VTY_NEWLINE);
    									break;
    								case 9:
    										vty_out(vty,	"hide factory-mode enable service-port gpon-olt 0/9 %s", VTY_NEWLINE);
    									break;
    								case 10:
    										vty_out(vty,	"hide factory-mode enable service-port gpon-olt 0/10 %s", VTY_NEWLINE);
    									break;
    								case 11:
    										vty_out(vty,	"hide factory-mode enable service-port gpon-olt 0/11 %s", VTY_NEWLINE);
    									break;
    								case 12:
    										vty_out(vty,	"hide factory-mode enable service-port gpon-olt 0/12 %s", VTY_NEWLINE);
    									break;
    								case 13:
    										vty_out(vty,	"hide factory-mode enable service-port gpon-olt 0/13 %s", VTY_NEWLINE);
    									break;
    								case 14:
    										vty_out(vty,	"hide factory-mode enable service-port gpon-olt 0/14 %s", VTY_NEWLINE);
    									break;
    								case 15:
    										vty_out(vty,	"hide factory-mode enable service-port gpon-olt 0/15 %s", VTY_NEWLINE);
    									break;
    								case 16:
    										vty_out(vty,	"hide factory-mode enable service-port gpon-olt 0/16 %s", VTY_NEWLINE);
    									break;
    								default:
    									break;
    							}
    							//vty_out(vty,	"configure %s", VTY_NEWLINE);  //masked by YCM @20190121
    						}

    					}
    	}else if(tmp[i].onu_id >= 0){
    		/*service-port 0 gpon 0/1 onu 1 gemport 1 user-vlan 100 vlan 100*/
    		if((tmp[i].id != -1) && (tmp[i].flag)){ 
    		
    			if(!tmp[i].vlan && !tmp[i].cvlan && tmp[i].svlan){
                    #if 0
    				vty_out(vty
    					, "service-port %d gpon 0/%d onu %d gemport %d user-vlan untag vlan %d %s"
    					, tmp[i].id
    					, tmp[i].pon_id
    					, tmp[i].onu_id
    					, tmp[i].gem_idx
    					, tmp[i].svlan
    					, VTY_NEWLINE);
    		        #else
                    vty_out(vty
                        , "service-port %d gpon 0/%d onu %d gemport %d user-vlan untag vlan %d "
                        , tmp[i].id
                        , tmp[i].pon_id
                        , tmp[i].onu_id
                        , tmp[i].gem_idx
                        , tmp[i].svlan);
                    if(1 == tmp[i].ds_traffic){
                        vty_out(vty, "ds-traffic min %u max %u ", tmp[i].min_bw, tmp[i].max_bw);
                    }
                    vty_out(vty, "%s", VTY_NEWLINE);
                    #endif
    			}else if(tmp[i].vlan && !tmp[i].cvlan && tmp[i].svlan){
                    #if 0
    				vty_out(vty
    					, "service-port %d gpon 0/%d onu %d gemport %d user-vlan %d vlan %d %s"
    					, tmp[i].id
    					, tmp[i].pon_id
    					, tmp[i].onu_id
    					, tmp[i].gem_idx
    					, tmp[i].vlan
    					, tmp[i].svlan
    					, VTY_NEWLINE);
                    #else
                    vty_out(vty
                        , "service-port %d gpon 0/%d onu %d gemport %d user-vlan %d vlan %d "
                        , tmp[i].id
                        , tmp[i].pon_id
                        , tmp[i].onu_id
                        , tmp[i].gem_idx
                        , tmp[i].vlan
                        , tmp[i].svlan);
                    if(1 == tmp[i].ds_traffic){
                        vty_out(vty, "ds-traffic min %u max %u ", tmp[i].min_bw, tmp[i].max_bw);
                    }
                    vty_out(vty, "%s", VTY_NEWLINE);
                    #endif
    			}else if(tmp[i].vlan && tmp[i].cvlan && tmp[i].svlan){
    			    #if 0
    				vty_out(vty
    					, "service-port %d gpon 0/%d onu %d gemport %d user-vlan %d vlan %d svlan %d %s"
    					, tmp[i].id
    					, tmp[i].pon_id
    					, tmp[i].onu_id
    					, tmp[i].gem_idx
    					, tmp[i].vlan
    					, tmp[i].cvlan
    					, tmp[i].svlan
    					, VTY_NEWLINE);
                    #else
                    vty_out(vty
                        , "service-port %d gpon 0/%d onu %d gemport %d user-vlan %d vlan %d svlan %d "
                        , tmp[i].id
                        , tmp[i].pon_id
                        , tmp[i].onu_id
                        , tmp[i].gem_idx
                        , tmp[i].vlan
                        , tmp[i].cvlan
                        , tmp[i].svlan);
                    if(1 == tmp[i].ds_traffic){
                        vty_out(vty, "ds-traffic min %u max %u ", tmp[i].min_bw, tmp[i].max_bw);
                    }
                    vty_out(vty, "%s", VTY_NEWLINE);
                    #endif
    			}else if(!tmp[i].vlan && !tmp[i].cvlan && !tmp[i].svlan){
    			    #if 0
    				vty_out(vty
    					, "service-port %d gpon 0/%d onu %d gemport %d transparent %s"
    					, tmp[i].id
    					, tmp[i].pon_id
    					, tmp[i].onu_id
    					, tmp[i].gem_idx
    					//, tmp[i].vlan
    					//, tmp[i].cvlan
    					//, tmp[i].svlan
    					, VTY_NEWLINE);
                    #else
                    vty_out(vty
                        , "service-port %d gpon 0/%d onu %d gemport %d transparent "
                        , tmp[i].id
                        , tmp[i].pon_id
                        , tmp[i].onu_id
                        , tmp[i].gem_idx);
                    if(1 == tmp[i].ds_traffic){
                        vty_out(vty, "ds-traffic min %u max %u ", tmp[i].min_bw, tmp[i].max_bw);
                    }
                    vty_out(vty, "%s", VTY_NEWLINE);
                    #endif
    			}else{
    				continue;
    			}
    		}

    	}

    }

SHM_DATACH:
    share_memory_remove(tmp);

SHM_REMOVE:
    share_memory_delete(shmid);         

DIRECT_EXIT:

    vty_out(vty, "!%s", VTY_NEWLINE);

    return 1;
}

DEFUN(vty_interface_gpon_ds_bcast_configuration,
     vty_interface_gpon_ds_bcast_configuration_cmd,
     "ds-bcast (enable|disable)",
     CMD_DOWNSTREAM_BCAST
     CMD_DOWNSTREAM_BCAST_ENABLE
     CMD_DOWNSTREAM_BCAST_DISABLE)
{
    int rv = RT_OK;
    uint32 port = 0;
    oltport pbmp;
    sw_service_port_msg msg;

    memset(&msg, 0, sizeof(msg));
    clear_oltport(pbmp);

    identify_node_to_set_port_bit(&port, vty, &pbmp); 
    memcpy(msg.msg, &port, sizeof(port));
    
    msg.rsv = (strcmp(argv[0], "enable") == 0) ? 1 : 0; 
    rv = bsp_gpon_olt_ds_bcast(&msg);
    if (rv)
    {
        vty_out(vty, "ds-bcast config failed%s",VTY_NEWLINE);
        return CMD_WARNING;
    }
    if(msg.rsv == 1){
       
        vty_out(vty, "0/%d:Egress ds-bcast enabled%s",port,VTY_NEWLINE);
    }
    else if(msg.rsv == 0){
       vty_out(vty, "0/%d:Egress ds-bcast disabled%s",port,VTY_NEWLINE);
    }


    return CMD_SUCCESS;
}


DEFUN(vty_interface_gpon_ds_bcast_configuration_range,
     vty_interface_gpon_ds_bcast_configuration_range_cmd,
     "ds-bcast (enable|disable)",
      CMD_DOWNSTREAM_BCAST
      CMD_DOWNSTREAM_BCAST_ENABLE
      CMD_DOWNSTREAM_BCAST_DISABLE)
{
        int port = 0;
        if(GPON_MULTI_NODE == vty->node){
        for(port = vty->env.pon_id_s; port <= vty->env.pon_id_e; port++){
         vty->env.pon_port_id = port;
         vty_interface_gpon_ds_bcast_configuration(self, vty, argc, argv);
      }
    }
    return CMD_SUCCESS;
      
}

DEFUN(vty_interface_show_ds_bcast,
      vty_interface_show_ds_bcast_cmd,
      "show ds-bcast state",
      CMD_SHOW
      CMD_DOWNSTREAM_BCAST
      CMD_DOWNSTREAM_BCAST_STATUS)
{
    uint32 port = 0;
    oltport pbmp;
    int idx = 0;
    int rv = RT_OK;
    int ds_bcast_arr[SYS_PON_PORT_MAX] = {0};
    sw_service_port_msg msg;
    clear_oltport(pbmp);

     identify_node_to_set_port_bit(&port, vty, &pbmp);
     memset(&msg, 0, sizeof(msg));

     if (port < SYS_PON_PORT_MIN || port > SYS_PON_PORT_MAX) {
        vty_out(vty, "Invalid GPON port%s", VTY_NEWLINE);
        return CMD_SUCCESS;
     }

      rv = bsp_ds_bcast_running_config_get(&msg);
      if (rv != RT_OK) {
      vty_out(vty, "Failed to get ds-bcast status%s", VTY_NEWLINE);
       return CMD_SUCCESS;
    }

    memcpy(ds_bcast_arr, msg.msg, msg.rsv);
 
    idx = port - 1;

    if (ds_bcast_arr[idx]) {
        vty_out(vty, "ds-bcast enabled%s", VTY_NEWLINE);
    } else {
        vty_out(vty, "ds-bcast disabled%s", VTY_NEWLINE);
    }

    return CMD_SUCCESS;
}

void switch_service_vty_init(void)
{

	//install_element (CONFIG_NODE, &service_port_test_cmd);
	//install_element (CONFIG_NODE, &service_port_conf_cmd);	
	install_element (CONFIG_NODE, &vty_service_port_conf_del_single_cmd);
	install_element (CONFIG_NODE, &vty_service_port_conf_del_all_cmd);
	//install_element (CONFIG_NODE, &vty_service_port_conf_del_by_port_cmd);  //Add by sammy@2018/12/3
	install_element (CONFIG_NODE, &vty_service_port_conf_delete_by_onu_cmd);
	install_element (CONFIG_NODE, &vty_service_port_conf_delete_by_pon_cmd);
	install_element (CONFIG_NODE, &vty_service_port_conf_delete_by_gemport_cmd);

	install_element (CONFIG_NODE, &vty_service_port_conf_show_all_cmd);
	install_element (CONFIG_NODE, &vty_service_port_conf_show_by_pon_cmd);
	install_element (CONFIG_NODE, &vty_service_port_conf_show_by_onu_cmd);
	install_element (CONFIG_NODE, &vty_service_port_conf_show_by_gemport_cmd);
	install_element (CONFIG_NODE, &vty_service_port_show_running_config_cmd);
	install_element (ENABLE_NODE, &vty_service_port_show_running_config_cmd);

	install_element (GPON_OLT_NODE, &vty_service_port_conf_show_all_cmd);
	install_element (GPON_OLT_NODE, &vty_service_port_conf_show_by_pon_cmd);
	install_element (GPON_OLT_NODE, &vty_service_port_conf_show_by_onu_cmd);
	install_element (GPON_OLT_NODE, &vty_service_port_conf_show_by_gemport_cmd);
	install_element (GPON_OLT_NODE, &vty_service_port_show_running_config_cmd);
        install_element (GPON_OLT_NODE, &vty_interface_gpon_ds_bcast_configuration_cmd);        
        install_element (GPON_MULTI_NODE, &vty_interface_gpon_ds_bcast_configuration_range_cmd);  
        install_element (GPON_OLT_NODE, &vty_interface_show_ds_bcast_cmd);

	install_element (GPON_ONU_NODE, &vty_service_port_conf_show_all_cmd);
	install_element (GPON_ONU_NODE, &vty_service_port_conf_show_by_pon_cmd);
	install_element (GPON_ONU_NODE, &vty_service_port_conf_show_by_onu_cmd);
	install_element (GPON_ONU_NODE, &vty_service_port_conf_show_by_gemport_cmd);
	install_element (GPON_ONU_NODE, &vty_service_port_show_running_config_cmd);

	install_element (CONFIG_NODE, &vty_sw_service_port_transparent_all_cmd);
	install_element (CONFIG_NODE, &vty_sw_service_port_translate_untag_to_svlan_cmd);
	install_element (CONFIG_NODE, &vty_sw_service_port_translate_user_vlan_to_svlan_cmd);
	install_element (CONFIG_NODE, &vty_sw_service_port_translate_user_vlan_to_vlan_svlan_cmd);

	install_element (CONFIG_NODE, &vty_sw_service_port_transparent_all_with_ds_traffic_cmd);
	install_element (CONFIG_NODE, &vty_sw_service_port_translate_untag_to_svlan_with_ds_traffic_cmd);
	install_element (CONFIG_NODE, &vty_sw_service_port_translate_user_vlan_to_svlan_with_ds_traffic_cmd);
	install_element (CONFIG_NODE, &vty_sw_service_port_translate_user_vlan_to_vlan_svlan_with_ds_traffic_cmd);
	install_element (CONFIG_NODE, &vty_sw_service_port_ds_traffic_cmd);
	install_element (CONFIG_NODE, &vty_sw_no_service_port_ds_traffic_cmd);


	install_element (ENABLE_NODE, &vty_sw_service_port_factory_mode_set_cmd);   //added by YCM @20180918 for factory_mode
	install_element (CONFIG_NODE, &vty_sw_service_port_factory_mode_set_cmd);

	//Added by Sriram@2023/4/25
	install_element (COMMON_NODE, &vty_service_port_conf_show_all_cmd);
	install_element (COMMON_NODE, &vty_service_port_conf_show_by_pon_cmd);
	install_element (COMMON_NODE, &vty_service_port_conf_show_by_onu_cmd);
	install_element (COMMON_NODE, &vty_service_port_conf_show_by_gemport_cmd);
	install_element (COMMON_NODE, &vty_service_port_show_running_config_cmd);

}




















