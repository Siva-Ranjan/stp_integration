/*
 * FileName:         -switch_igmp_vty.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:            Date: 2018-03-20
 * 
 */

#include <zebra.h>
#include <thread.h>
#include <command.h>
#include <global.h>

#include <app_types.h>
#include <port_parse.h>
#include <cmd_help.h>
#include <switch_err.h>
#include <vty_switch_err.h>

#include <switch_cmd.h>
#include <sw_igmp.h>

DEFUN (
    vty_igmp_init,
    vty_igmp_init_cmd,
    "igmp init",
		CMD_IGMP_CONFIG_STR
    "Multicast init configuration.\n")
{
	int rv = CMD_SUCCESS;
    rv = bsp_igmp_init();
	if(rv)		
	    vty_out(vty, "Error Multicast init failed.%s", VTY_NEWLINE);
    //PRINT_SW_MAC_CHECK_RV("Multicast init failed.", rv);

    return CMD_SUCCESS;
}



DEFUN (
	vty_igmp_macaddr_add,
	vty_igmp_macaddr_add_cmd,
	"igmp add AA:BB:CC:DD:EE:FF VID PORT PORT",
	CMD_IGMP_CONFIG_STR
	"Multicast add configuration.\n"
	"MAC address.\n"
	"<1-4094> VLAN id.\n"
	"<1-22> Tag port id.\n"
	"<1-22> Untag port id.\n"
	)
{
	int rv = CMD_SUCCESS;
	mcast_msg mcast_msg_add;
	memset(&mcast_msg_add, 0x00, sizeof(mcast_msg));

	uint32_t phy_tagport_id = if_panel_to_sw(atoi(argv[2]));
	uint32_t phy_untagport_id = if_panel_to_sw(atoi(argv[3]));
	
	sprintf(mcast_msg_add.msg, "%s,%s,%d,%d", argv[0], argv[1], phy_tagport_id, phy_untagport_id);				
//	sprintf(mcast_msg_add.msg, "%s,%s", argv[0], argv[1]);				

	int size_msg = sizeof(mcast_msg_add);
	
	PRINT_LOG(PRINT_VAL, "msg.msg[%s] size_msg:%d", mcast_msg_add.msg, size_msg);
	rv = bsp_igmp_addr_add(&mcast_msg_add);
	if(rv)		
		vty_out(vty, "Error Multicast add failed.%s", VTY_NEWLINE);
	//PRINT_SW_MAC_CHECK_RV("Multicast init failed.", rv);

	return CMD_SUCCESS;
}


DEFUN (
	vty_igmp_macaddr_del,
	vty_igmp_macaddr_del_cmd,
	"igmp del AA:BB:CC:DD:EE:FF VID",
	CMD_IGMP_CONFIG_STR
	"Multicast del configuration.\n"
	"MAC address.\n"	
	"<1-4094> VLAN id.\n"
	)
{
	int rv = CMD_SUCCESS;
	mcast_msg msg;
	memset(&msg, 0x00, sizeof(mcast_msg));	
	sprintf(msg.msg, "%s,%s", argv[0], argv[1]);
	
	PRINT_LOG(PRINT_VAL, "msg:%s", msg.msg);
	rv = bsp_igmp_addr_del((char *)&msg);
	if(rv)		
		vty_out(vty, "Error Multicast del failed.%s", VTY_NEWLINE);
	//PRINT_SW_MAC_CHECK_RV("Multicast init failed.", rv);

	return CMD_SUCCESS;
}

DEFUN (
	vty_igmp_macaddr_join,
	vty_igmp_macaddr_join_cmd,
	"igmp join AA:BB:CC:DD:EE:FF VID PORT",
	CMD_IGMP_CONFIG_STR
	"Multicast join configuration.\n"
	"MAC address.\n"
	"<1-4094> VLAN id.\n"
	"<1-22> port id.\n"
	)
{
	int rv = CMD_SUCCESS;
	mcast_msg msg;
	
	uint32_t phy_port_id = if_panel_to_sw(atoi(argv[2]));
	memset(&msg, 0x00, sizeof(mcast_msg));	
	sprintf(msg.msg, "%s,%s,%d", argv[0], argv[1], phy_port_id);
	
	rv = bsp_igmp_join((char *)&msg);	
	PRINT_LOG(PRINT_VAL, "rv[%d]", rv);	
	
	switch (rv) {
		case MCAST_JOIN_ADDED:			
			vty_out(vty, "IGMP join , port(%d) added... %s", phy_port_id, VTY_NEWLINE);
			break;
		case MCAST_JOIN_UPDATED:
			vty_out(vty, "IGMP join , port(%d) updated... %s", phy_port_id, VTY_NEWLINE);
			break;
		default:			
			vty_out(vty, "IGMP join , port(%d) complete... %s", phy_port_id, VTY_NEWLINE);
			break;
	}

	/*
	if(rv)		
		vty_out(vty, "Error Multicast del failed.%s", VTY_NEWLINE);
	//PRINT_SW_MAC_CHECK_RV("Multicast init failed.", rv);
	*/
	return CMD_SUCCESS;
}



DEFUN (
	vty_igmp_macaddr_leave,
	vty_igmp_macaddr_leave_cmd,
	"igmp leave AA:BB:CC:DD:EE:FF VID PORT",
	CMD_IGMP_CONFIG_STR
	"Multicast leave configuration.\n"
	"MAC address.\n"
	"<1-4094> VLAN id.\n"
	"<1-22> port id.\n"
	)
{
	int rv = CMD_SUCCESS;
	mcast_msg msg;
	
	uint32_t phy_port_id = if_panel_to_sw(atoi(argv[2]));
	memset(&msg, 0x00, sizeof(mcast_msg));	
	sprintf(msg.msg, "%s,%s,%d", argv[0], argv[1], phy_port_id);
	
	rv = bsp_igmp_leave((char *)&msg);	
	switch (rv) {
		case MCAST_LEAVE_NOTFOUND:
			vty_out(vty, "IGMP leave , port(%d) not found... %s", phy_port_id, VTY_NEWLINE);
			break;
		case MCAST_LEAVE_DELETED:			
			vty_out(vty, "IGMP leave , port(%d) delete... %s", phy_port_id, VTY_NEWLINE);
			break;
		case MCAST_LEAVE_UPDATED:
			vty_out(vty, "IGMP leave , port(%d) updated... %s", phy_port_id, VTY_NEWLINE);
			break;
		default:			
			vty_out(vty, "IGMP leave , port(%d) complete... %s", phy_port_id, VTY_NEWLINE);
			break;
	}

	/*
	if(rv)		
		vty_out(vty, "Error Multicast del failed.%s", VTY_NEWLINE);
	//PRINT_SW_MAC_CHECK_RV("Multicast init failed.", rv);
	*/
	return CMD_SUCCESS;
}


DEFUN (
	VTY_igmp_query_flag_set,
	VTY_igmp_query_flag_set_cmd,
	"igmp set query State",
	CMD_IGMP_CONFIG_STR
	CMD_SET_STR
	"IGMP query state.\n"
	CMD_IGMP_TIMER_STR)
{
	int rv = CMD_SUCCESS;
	mcast_msg msg;
	//int query_timer = 0;
	memset(&msg, 0x00, sizeof(mcast_msg));
	msg.rsv = atoi(argv[0]);
	rv = bsp_igmp_query_flag_set(&msg);
	if(rv){
		vty_out(vty, "IGMP query_timer set failed.! %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	return CMD_SUCCESS;
}



DEFUN (
	VTY_igmp_query_flag_get,
	VTY_igmp_query_flag_get_cmd,
	"igmp get query",
	CMD_IGMP_CONFIG_STR
	CMD_GET_STR
	"IGMP query state.\n")
{
	int rv = CMD_SUCCESS;
	mcast_msg msg;
	int query_flag = 0;
	memset(&msg, 0x00, sizeof(mcast_msg));
	
	PRINT_LOG(PRINT_VAL, "query_timer[%d]", query_flag);
	rv = bsp_igmp_query_flag_get(&msg);
	if(rv){
		vty_out(vty, "IGMP query_timer get failed.! %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	query_flag = msg.rsv;
	vty_out(vty, "%d %s", query_flag, VTY_NEWLINE);

	return CMD_SUCCESS;
}


///////////////////////////////////////////////////////////////
/*added by mandy @20190523 for debug*/
DEFUN(vty_debug_sw_multicast_group_create,
    vty_debug_sw_multicast_group_create_cmd,
    "debug multicast create group",
    CMD_DEBUG_PROMPT
    CMD_MULTICAST_PROMPT
    CMD_CREATE_PROMPT)
{
    int rv = CMD_SUCCESS;
    mcast_msg msg = {0};
    ts_sw_mcast_cfg *p_mcast_cfg;

    rv = bsp_sw_multicast_group_create(&msg);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    } 

    return CMD_SUCCESS;
}

DEFUN(vty_debug_sw_multicast_l2_addr_add,
    vty_debug_sw_multicast_l2_addr_add_cmd,
    "debug multicast l2-addr add mac AA:BB:CC:DD:EE:FF vlan <1-4095> group "CMD_UINT32_RANGE_STR,
    CMD_DEBUG_PROMPT
    CMD_MULTICAST_PROMPT
    CMD_CREATE_PROMPT)
{
    int rv = CMD_SUCCESS;
    mcast_msg msg = {0};
    ts_sw_mcast_cfg *p_mcast_cfg;

    p_mcast_cfg = (ts_sw_mcast_cfg *)msg.msg;

    parse_mac_addr(argv[0], p_mcast_cfg->mac, TRUE);
    p_mcast_cfg->vlanId = atoi(argv[1]);
    p_mcast_cfg->group = (int)strtoul(argv[2], NULL, 0);
    if(4 == argc)
        p_mcast_cfg->flag = (UINT32)strtoul(argv[3], NULL, 0);
    
    rv = bsp_sw_multicast_l2_addr_add(&msg);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    } 

    return CMD_SUCCESS;
}
ALIAS(vty_debug_sw_multicast_l2_addr_add,
    vty_debug_sw_multicast_l2_addr_add_2_cmd,
    "debug multicast l2-addr add mac AA:BB:CC:DD:EE:FF vlan <1-4095> group "CMD_UINT32_RANGE_STR" flag "CMD_UINT32_RANGE_STR,
    CMD_DEBUG_PROMPT
    CMD_MULTICAST_PROMPT
    CMD_CREATE_PROMPT);

DEFUN(vty_debug_sw_multicast_vlan_encap_get,
    vty_debug_sw_multicast_vlan_encap_get_cmd,
    "debug multicast get vlan-encap group "CMD_UINT32_RANGE_STR" pon_id <1-16> vlan_port_id "CMD_UINT32_RANGE_STR"",
    CMD_DEBUG_PROMPT
    CMD_MULTICAST_PROMPT)
{
    int rv = CMD_SUCCESS;
    mcast_msg msg = {0};
    ts_sw_mcast_cfg *p_mcast_cfg;

    p_mcast_cfg = (ts_sw_mcast_cfg *)msg.msg;
    p_mcast_cfg->group = (int)strtoul(argv[0], NULL, 0);
    p_mcast_cfg->pon_id = atoi(argv[1]);
    p_mcast_cfg->vlan_port_id = (int)strtoul(argv[2], NULL, 0);

    rv = bsp_sw_multicast_vlan_encap_get(&msg);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    } 

    return CMD_SUCCESS;
}

DEFUN(vty_debug_sw_vlan_port_create,
    vty_debug_sw_vlan_port_create_cmd,
    "debug vlan-port create criteria <0-26> flags <0x0-0xffffffff> pon_id <1-16> match_tunnel_value "CMD_UINT32_RANGE_STR" match_vlan <0-4096> egress_tunnel_value "CMD_UINT32_RANGE_STR" egress_vlan <0-4096>",
    CMD_DEBUG_PROMPT
    CMD_VLAN_PORT_PROMPT
    CMD_CREATE_PROMPT)
{
    int rv = CMD_SUCCESS;
    mcast_msg msg = {0};
    ts_sw_vlan_port_cfg *p_vlan_port_cfg;

    p_vlan_port_cfg = (ts_sw_vlan_port_cfg *)msg.msg;
    p_vlan_port_cfg->criteria = atoi(argv[0]);
    p_vlan_port_cfg->flags = (UINT32)strtoul(argv[1], NULL, 0);
    p_vlan_port_cfg->pon_id = atoi(argv[2]);
    p_vlan_port_cfg->match_tunnel_value = (UINT32)strtoul(argv[3], NULL, 0);
    p_vlan_port_cfg->match_vlan = atoi(argv[4]);
    p_vlan_port_cfg->egress_tunnel_value = (UINT32)strtoul(argv[5], NULL, 0);
    p_vlan_port_cfg->egress_vlan = atoi(argv[6]);

    rv = bsp_sw_vlan_port_create(&msg);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    } 

    return CMD_SUCCESS;
}

DEFUN(vty_debug_sw_vlan_port_destroy,
    vty_debug_sw_vlan_port_destroy_cmd,
    "debug vlan-port destroy vlan_port_id "CMD_UINT32_RANGE_STR"",
    CMD_DEBUG_PROMPT
    CMD_VLAN_PORT_PROMPT
    CMD_DELETE_PROMPT)
{
    int rv = CMD_SUCCESS;
    mcast_msg msg = {0};
    ts_sw_vlan_port_cfg *p_vlan_port_cfg;

    p_vlan_port_cfg = (ts_sw_vlan_port_cfg *)msg.msg;
    p_vlan_port_cfg->vlan_port_id = (int)strtoul(argv[0], NULL, 0);

    rv = bsp_sw_vlan_port_destroy(&msg);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    } 

    return CMD_SUCCESS;
}

DEFUN(vty_debug_sw_vlan_port_show,
    vty_debug_sw_vlan_port_show_cmd,
    "debug vlan-port show (all|pon_id <1-16>|vlan_port_id "CMD_UINT32_RANGE_STR")",
    CMD_DEBUG_PROMPT
    CMD_VLAN_PORT_PROMPT
    CMD_SHOW)
{
    int rv = CMD_SUCCESS;
    mcast_msg msg = {0};
    ts_sw_vlan_port_cfg *p_vlan_port_cfg;

    p_vlan_port_cfg = (ts_sw_vlan_port_cfg *)msg.msg;
    if(!strcmp(argv[0], "all")){
        p_vlan_port_cfg->flags = 0;
    }
    else if(!strcmp(argv[0], "pon_id")){
        p_vlan_port_cfg->flags = 1;
        p_vlan_port_cfg->pon_id = atoi(argv[1]);
    }
    else{
        p_vlan_port_cfg->flags = 2;
        p_vlan_port_cfg->vlan_port_id = (int)strtoul(argv[1], NULL, 0);
    }

    rv = bsp_sw_vlan_port_show(&msg);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN(vty_debug_sw_vlan_control_vlan_set,
    vty_debug_sw_vlan_control_vlan_set_cmd,
    "debug vlan-control vlan <0-4096> bc_group "CMD_UINT32_RANGE_STR" un_mc_group "CMD_UINT32_RANGE_STR
                " un_uc_group "CMD_UINT32_RANGE_STR" vp_mc_ctrl <0-2> l2_mc_flood <0-3> ip4_mc_flood <0-3>"
                " ip6_mc_flood <0-3> igmp_report_leave <0-65535> igmp_query <0-65535>",
    CMD_DEBUG_PROMPT
    CMD_VLAN_CONTROL_PROMPT)
{
    int rv = CMD_SUCCESS;
    mcast_msg msg = {0};
    ts_sw_vlan_control_cfg *p_vlan_control_cfg;

    p_vlan_control_cfg = (ts_sw_vlan_control_cfg *)msg.msg;
    p_vlan_control_cfg->vlanId = atoi(argv[0]);
    p_vlan_control_cfg->bc_group = (int)strtoul(argv[1], NULL, 0);
    p_vlan_control_cfg->un_mc_group = (int)strtoul(argv[2], NULL, 0);
    p_vlan_control_cfg->un_uc_group = (int)strtoul(argv[3], NULL, 0);
    p_vlan_control_cfg->vp_mc_ctrl = atoi(argv[4]);
    p_vlan_control_cfg->l2_mc_flood = atoi(argv[5]);
    p_vlan_control_cfg->ip4_mc_flood = atoi(argv[6]);
    p_vlan_control_cfg->ip6_mc_flood = atoi(argv[7]);
    p_vlan_control_cfg->igmp_report_leave = atoi(argv[8]);
    p_vlan_control_cfg->igmp_query = atoi(argv[9]);

    rv = bsp_sw_vlan_control_vlan_set(&msg);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    } 

    return CMD_SUCCESS;
}

DEFUN(vty_debug_sw_vlan_translate_action_add,
    vty_debug_sw_vlan_translate_action_add_cmd,
    "debug vlan-translate action add (ingress|egress) "
    "vlan_port_id "CMD_UINT32_RANGE_STR" key_type <0-36> outer_vlan <0-4096> inner_vlan <0-4096> new_outer_vlan <0-4096> new_inner_vlan <0-4096> new_inner_pkt_prio <0-7> " 
    "{"
        "dt_outer <0-11> dt_outer_prio <0-11> dt_outer_pkt_prio <0-11> |"
        "dt_inner <0-11> dt_inner_prio <0-11> dt_inner_pkt_prio <0-11> |"
        "ot_outer <0-11> ot_outer_prio <0-11> ot_outer_pkt_prio <0-11> |"
        "ot_inner <0-11> ot_inner_pkt_prio <0-11> |"
        "it_outer <0-11> it_outer_pkt_prio <0-11> |"
        "it_inner <0-11> it_inner_prio <0-11> it_inner_pkt_prio <0-11> |"
        "ut_outer <0-11> ut_outer_pkt_prio <0-11> |"
        "ut_inner <0-11> ut_inner_pkt_prio <0-11> |"
        "outer_tpid <0-65535> inner_tpid <0-65535> outer_tpid_action <0-3> inner_tpid_action <0-3> | "
        "flags "CMD_UINT32_RANGE_STR"" 
    "}",
        CMD_DEBUG_PROMPT
        CMD_VLAN_CONTROL_PROMPT)
{
    int rv = CMD_SUCCESS;
    mcast_msg msg = {0};
    ts_sw_vlan_translate_cfg *p_vlan_translate_cfg;
    int i;
    
    p_vlan_translate_cfg = (ts_sw_vlan_translate_cfg *)msg.msg;

    #if 0
    printf("==>\r\n argc = %d\r\n", argc);
    for(i = 0; i < argc; i++){
        printf("==> argv[%d] = %s\r\n", i, argv[i]);
    }
    #endif

    if(!strcmp(argv[0], "egress"))
        p_vlan_translate_cfg->dir = 1; 
    else
        p_vlan_translate_cfg->dir = 0;
    p_vlan_translate_cfg->vlan_port_id = (int)strtoul(argv[1], NULL, 0);
    p_vlan_translate_cfg->key_type = atoi(argv[2]);
    //vlan
    p_vlan_translate_cfg->outer_vlan = atoi(argv[3]);
    p_vlan_translate_cfg->inner_vlan = atoi(argv[4]);
    p_vlan_translate_cfg->new_outer_vlan = atoi(argv[5]);
    p_vlan_translate_cfg->new_inner_vlan = atoi(argv[6]);
    p_vlan_translate_cfg->new_inner_pkt_prio = atoi(argv[7]);
    //dt_outer
    if(argv[8]){
        p_vlan_translate_cfg->dt_outer = atoi(argv[8]);
        p_vlan_translate_cfg->dt_outer_prio = atoi(argv[9]);
        p_vlan_translate_cfg->dt_outer_pkt_prio = atoi(argv[10]);
    }
    //dt_inner
    if(argv[11]){
        p_vlan_translate_cfg->dt_inner = atoi(argv[11]);
        p_vlan_translate_cfg->dt_inner_prio = atoi(argv[12]);
        p_vlan_translate_cfg->dt_inner_pkt_prio = atoi(argv[13]);
    }
    //ot_outer
    if(argv[14]){
        p_vlan_translate_cfg->ot_outer = atoi(argv[14]);
        p_vlan_translate_cfg->ot_outer_prio = atoi(argv[15]);
        p_vlan_translate_cfg->ot_outer_pkt_prio = atoi(argv[16]);
    }
    //ot_inner
    if(argv[17]){
        p_vlan_translate_cfg->ot_inner = atoi(argv[17]);
        p_vlan_translate_cfg->ot_inner_pkt_prio = atoi(argv[18]);
    }
    //it_outer
    if(argv[19]){
        p_vlan_translate_cfg->it_outer = atoi(argv[19]);
        p_vlan_translate_cfg->it_outer_pkt_prio = atoi(argv[20]);
    }
    //it_inner
    if(argv[21]){
        p_vlan_translate_cfg->it_inner = atoi(argv[21]);
        p_vlan_translate_cfg->it_inner_prio = atoi(argv[22]);
        p_vlan_translate_cfg->it_inner_pkt_prio = atoi(argv[23]);
    }
    //ut_outer
    if(argv[24]){
        p_vlan_translate_cfg->ut_outer = atoi(argv[24]);
        p_vlan_translate_cfg->ut_outer_pkt_prio = atoi(argv[25]);
    }
    //ut_inner
    if(argv[26]){
        p_vlan_translate_cfg->ut_inner = atoi(argv[26]);
        p_vlan_translate_cfg->ut_inner_pkt_prio = atoi(argv[27]);
    }
    //tpid
    if(argv[28]){
        p_vlan_translate_cfg->outer_tpid = atoi(argv[28]);
        p_vlan_translate_cfg->inner_tpid = atoi(argv[29]);
        p_vlan_translate_cfg->outer_tpid_action = atoi(argv[30]);
        p_vlan_translate_cfg->inner_tpid_action = atoi(argv[31]);
    }
    //flags
    if(argv[32]){
        p_vlan_translate_cfg->flags = atoi(argv[32]);
    }

    rv = bsp_sw_vlan_translate_action_add(&msg);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    } 

    return CMD_SUCCESS;
}

DEFUN(vty_debug_sw_port_flood_block_set,
    vty_debug_sw_port_flood_block_set_cmd,
    "debug port flood-block set ingress_port <0-255> egress_port <0-255> flags <0x0-0xffffffff>",
    CMD_DEBUG_PROMPT
    CMD_PORT_PROMPT)
{
    int rv = CMD_SUCCESS;
    mcast_msg msg = {0};
    ts_sw_port_flood_cfg *p_port_flood_cfg;

    p_port_flood_cfg = (ts_sw_port_flood_cfg *)msg.msg;
    p_port_flood_cfg->action = 0;
    p_port_flood_cfg->ingress_port = atoi(argv[0]);
    p_port_flood_cfg->egress_port = atoi(argv[1]);
    p_port_flood_cfg->flags = (int)strtoul(argv[2], NULL, 0);

    rv = bsp_sw_port_flood_block_module(&msg);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN(vty_debug_sw_port_flood_block_get,
    vty_debug_sw_port_flood_block_get_cmd,
    "debug port flood-block get ingress_port <0-255> egress_port <0-255>",
    CMD_DEBUG_PROMPT
    CMD_PORT_PROMPT)
{
    int rv = CMD_SUCCESS;
    mcast_msg msg = {0};
    ts_sw_port_flood_cfg *p_port_flood_cfg;

    p_port_flood_cfg = (ts_sw_port_flood_cfg *)msg.msg;
    p_port_flood_cfg->action = 1;
    p_port_flood_cfg->ingress_port = atoi(argv[0]);
    p_port_flood_cfg->egress_port = atoi(argv[1]);

    rv = bsp_sw_port_flood_block_module(&msg);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN_HIDDEN (sw_debug_vty_debug_set,
    sw_debug_vty_debug_set_cmd,
    "hide debug switch-debug set <0x0-0xffffffff>",
    CMD_HIDE_PROMPT
    CMD_DEBUG_PROMPT)
{
    int rv = CMD_SUCCESS;
    mcast_msg msg = {0};
    UINT32 *p_debug;

    p_debug = (UINT32 *)msg.msg;

    *p_debug = (UINT32)strtoul(argv[0], NULL, 0);

    rv = bsp_sw_debug_flag_set(&msg);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN_HIDDEN (sw_debug_vty_debug_show,
    sw_debug_vty_debug_show_cmd,
    "hide debug switch-debug show",
    CMD_HIDE_PROMPT
    CMD_DEBUG_PROMPT)
{
    int rv = CMD_SUCCESS;
    mcast_msg msg = {0};
    UINT32 debug = 0, *p_debug;

    rv = bsp_sw_debug_flag_get(&msg);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    p_debug = (UINT32)&msg;
    debug = *p_debug;

    vty_out(vty, "  -------------------------------%s", VTY_NEWLINE);
    vty_out(vty, "  debug: 0x%x%s", debug, VTY_NEWLINE);
    vty_out(vty, "  -------------------------------%s", VTY_NEWLINE);
    vty_out(vty, "  igmp: %s%s", (debug & SW_DEBUG_IGMP)?"on":"-", VTY_NEWLINE);
    vty_out(vty, "  igmp_dump: %s%s", (debug & SW_DEBUG_IGMP_DUMP)?"on":"-", VTY_NEWLINE);

    return CMD_SUCCESS;
}

/*ended*/

void switch_igmp_vty_init(void)
{
	install_element (DEBUG_NODE, &vty_igmp_init_cmd);
	install_element (DEBUG_NODE, &vty_igmp_macaddr_add_cmd);    
	install_element (DEBUG_NODE, &vty_igmp_macaddr_del_cmd);	
	install_element (DEBUG_NODE, &vty_igmp_macaddr_join_cmd);	
	install_element (DEBUG_NODE, &vty_igmp_macaddr_leave_cmd);
	install_element (DEBUG_NODE, &VTY_igmp_query_flag_set_cmd);
	install_element (DEBUG_NODE, &VTY_igmp_query_flag_get_cmd);

	/*added by mandy @20190523*/
	install_element (DEBUG_NODE, &vty_debug_sw_multicast_group_create_cmd);
	install_element (DEBUG_NODE, &vty_debug_sw_multicast_l2_addr_add_cmd);
	install_element (DEBUG_NODE, &vty_debug_sw_multicast_l2_addr_add_2_cmd);
	install_element (DEBUG_NODE, &vty_debug_sw_multicast_vlan_encap_get_cmd);

	install_element (DEBUG_NODE, &vty_debug_sw_vlan_port_create_cmd);
	install_element (DEBUG_NODE, &vty_debug_sw_vlan_port_destroy_cmd);
	install_element (DEBUG_NODE, &vty_debug_sw_vlan_port_show_cmd);
	install_element (DEBUG_NODE, &vty_debug_sw_vlan_control_vlan_set_cmd);
	install_element (DEBUG_NODE, &vty_debug_sw_vlan_translate_action_add_cmd);

	install_element (DEBUG_NODE, &vty_debug_sw_port_flood_block_set_cmd);
	install_element (DEBUG_NODE, &vty_debug_sw_port_flood_block_get_cmd);

	install_element (DEBUG_NODE, &sw_debug_vty_debug_set_cmd);
	install_element (DEBUG_NODE, &sw_debug_vty_debug_show_cmd);

	//Added by Sriram@2023/4/25
	install_element (COMMON_NODE, &vty_debug_sw_vlan_port_show_cmd);
	install_element (COMMON_NODE, &sw_debug_vty_debug_show_cmd);

	/*ended*/
}





