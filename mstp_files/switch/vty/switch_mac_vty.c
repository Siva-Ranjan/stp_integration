/*
 * FileName:         -switch_mac_vty.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           King Zhu,  Date: 2018-03-20
 * 
 */

#include <zebra.h>
#include <thread.h>
#include <command.h>
#include <global.h>

#include <app_types.h>
#include <app_global.h>
#include <port_parse.h>
#include <cmd_help.h>
#include <switch_err.h>
#include <vty_switch_err.h>
#include <sw_mac_table.h>
#include <sw_knet.h>
#include <gpon_onu_if.h>
#include <sw_vlan.h>

#if defined(GPON_16_SUPPORT)
#define TS_DEFAULT_MAX_MAC_COUNT 65535

#elif defined(GPON_8_SUPPORT)
#define TS_DEFAULT_MAX_MAC_COUNT 65535  //default get return 65535, but cannot set 65535, set max 32767 for 8port.

/* Need to remove this piece of code once we get the detail about the MAX mac count for the b260
 * switch. Until then keeping this dead code  */
#elif defined(GPON_4_SUPPORT)
#define TS_DEFAULT_MAX_MAC_COUNT 32767  //default get return 65535, but cannot set 65535, set max 32767 for 4port.

#elif defined(PON_4_SUPPORT)
#define TS_DEFAULT_MAX_MAC_COUNT 65535

#endif


DEFUN (vty_mac_flush,
     vty_mac_flush_cmd,
     "mac-address table flush (dynamic|static|black-hole)",
     CMD_MAC_CONF
     CMD_MAC_ADDR_TABLE
     CMD_MAC_FLUSH
     CMD_MAC_FLUSH_TYPE_DYNAMIC
     CMD_MAC_FLUSH_TYPE_STATIC
     CMD_MAC_FLUSH_TYPE_BLACK_HOLE
     CMD_MAC_FLUSH_TYPE_ALL)
{    
    int rv = 0;
    sw_mac_addr_tab mac_addr_tab;
    memset(&mac_addr_tab, 0x00, sizeof(sw_mac_addr_tab));

    if(!strcmp(argv[0], "all")){
			
				PRINT_LOG(PRINT_VAL, "mac addr flush all");
        rv = sw_bsp_mac_flush_all();
        PRINT_SW_MAC_CHECK_RV("Flush mac all", rv);
    }else if(!strcmp(argv[0], "black-hole")){
        rv = sw_bsp_mac_flush_black_hole();
        PRINT_SW_MAC_CHECK_RV("Flush mac black hole", rv);
    }else if(!strcmp(argv[0], "dynamic")){
        mac_addr_tab.type = SW_MAC_DYNAMIC;
        rv = sw_bsp_mac_flush_dynamic(mac_addr_tab);
        PRINT_SW_MAC_CHECK_RV("Flush mac dynamic", rv);
    }else {
        rv = sw_bsp_mac_flush_static();
        PRINT_SW_MAC_CHECK_RV("Flush mac static", rv);
    }
    
    return CMD_SUCCESS;
}
#if 0
ALIAS (vty_mac_flush,
      vty_mac_flush_cmd_tmp,
      "mac address-table flush (dynamic|static|black-hole)",
      CMD_MAC_CONF
      CMD_MAC_ADDR_TABLE
      CMD_MAC_FLUSH
      CMD_MAC_FLUSH_TYPE_DYNAMIC
      CMD_MAC_FLUSH_TYPE_STATIC
      CMD_MAC_FLUSH_TYPE_BLACK_HOLE
      CMD_MAC_FLUSH_TYPE_ALL)
#endif

DEFUN (vty_mac_address_flush_by_port,
       vty_mac_address_flush_by_port_cmd,
      "mac-address table flush port "CMD_PORT_ID_MAC_ADDR_INTF_WITH_TRUNK_STR,
       CMD_MAC_CONF
       CMD_MAC_ADDR_TABLE
       CMD_MAC_FLUSH
       CMD_PORT_CONFIG
       CMD_GPON_INF
       CMD_GPON_PORT_ID
       CMD_GE_INF
       CMD_GE_PORT_ID
#ifdef XGE_SUPPORT
        CMD_XGE_INF
        CMD_XGE_PORT_ID
#endif
		)
        //CMD_MAC_FLUSH_TYPE_ALL
        //CMD_MAC_FLUSH_TYPE_DYNAMIC
        //CMD_MAC_FLUSH_TYPE_STATIC)
{
	int rv = 0;
	uint32 port_id,phy_port = 0;
	
	sw_mac_config_msg msg;
	memset(&msg, 0x00, sizeof(sw_mac_config_msg));
	
	clear_oltport(msg.pbmp);
    if(!strcmp(argv[0], "ge")){
		port_id = atoi(argv[1]) + SYS_PON_PORT_MAX;
		phy_port = if_panel_to_sw(port_id);		
		msg.port_id = phy_port;
		
		oltport_bit_set(phy_port, msg.pbmp.pbmp);		
        rv = sw_bsp_mac_flush_by_port(&msg);		
        PRINT_SW_MAC_CHECK_RV("Flush mac gpon", rv);
    }else if(!strcmp(argv[0], "gpon")){
		port_id = atoi(argv[1]);
		phy_port = if_panel_to_sw(port_id);		
		msg.port_id = phy_port;	
		
		oltport_bit_set(phy_port, msg.pbmp.pbmp);		
        rv = sw_bsp_mac_flush_by_port(&msg);
        PRINT_SW_MAC_CHECK_RV("Flush mac gpon", rv);
    }else if(!strcmp(argv[0], "xge")){
		port_id = atoi(argv[1]) + SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX;
		phy_port = if_panel_to_sw(port_id);		
		msg.port_id = phy_port; 
		
		oltport_bit_set(phy_port, msg.pbmp.pbmp);				
		rv = sw_bsp_mac_flush_by_port(&msg);
		PRINT_SW_MAC_CHECK_RV("Flush mac xge", rv);
	}else if(!strcmp(argv[0], "ch")){
		port_id = atoi(argv[1]);
		msg.port_id = port_id;
		rv = sw_bsp_mac_flush_by_trunk(&msg);
		PRINT_SW_MAC_CHECK_RV("Flush mac trunk", rv);
	}
    

    return CMD_SUCCESS;
}

#if 0
ALIAS (vty_mac_address_flush_by_port,
      vty_mac_address_flush_by_port_cmd_tmp,
      "mac address-table flush port "CMD_PORT_ID_MAC_ADDR_INTF_WITH_TRUNK_STR,
       CMD_MAC_CONF
       CMD_MAC_ADDR_TABLE
       CMD_MAC_FLUSH
       CMD_PORT_CONFIG
       "Channel group ID 1-60 \n"
       CMD_GPON_INF
       CMD_GPON_PORT_ID
       CMD_GE_INF
       CMD_GE_PORT_ID)
#endif

DEFUN (
	vty_mac_address_flush_by_vlan,
	vty_mac_address_flush_by_vlan_cmd,
	//"mac-address table flush vlan "CMD_V_VLAN_ID" (all|black-hole|dynamic|static)",
	"mac-address table flush vlan "CMD_V_VLAN_ID" all",
	CMD_MAC_CONF
	CMD_MAC_ADDR_TABLE
	CMD_MAC_FLUSH
	CMD_VLAN_INF
	CMD_VLAN_ID_STR
	CMD_MAC_FLUSH_TYPE_ALL
	//CMD_MAC_FLUSH_TYPE_BLACK_HOLE
	//CMD_MAC_FLUSH_TYPE_DYNAMIC
	//CMD_MAC_FLUSH_TYPE_STATIC)
	)
{

		int rv = 0;
		uint32 vlanid;
		
		sw_mac_config_msg msg;
		memset(&msg, 0x00, sizeof(sw_mac_config_msg));
		vlanid = atoi(argv[0]);
		
		msg.vlan_id = vlanid;
		PRINT_LOG(PRINT_VAL, "%s vlanid=%d", argv[1], vlanid);
		if(strcmp("all", argv[1])){			
	    PRINT_LOG(PRINT_VAL, "vlanid=%d", vlanid);
			rv = sw_bsp_mac_flush_by_vlan(&msg);		
			PRINT_SW_MAC_CHECK_RV("Flush mac by vlan", rv);
		}

    return CMD_SUCCESS;
}

#if 0
ALIAS (vty_mac_address_flush_by_vlan,
        vty_mac_address_flush_by_vlan_cmd_tmp,
        "mac address-table flush vlan "CMD_V_VLAN_ID" all",
        CMD_MAC_CONF
        CMD_MAC_ADDR_TABLE
        CMD_MAC_FLUSH
        CMD_VLAN_INF
        CMD_VLAN_ID_STR
        CMD_MAC_FLUSH_TYPE_ALL)
#endif


DEFUN (
     no_vty_aging,
     no_vty_aging_cmd,
     "no mac-address table age",
     CMD_NO_STR
     CMD_MAC_CONF
     CMD_MAC_ADDR_TABLE
     CMD_AGING_CONF)
{    
    int rv = 0;
    u32_t age = DEFAULT_MAC_AGE_TIME;
	sw_mac_config_msg msg;
	memset(&msg, 0x00, sizeof(sw_mac_config_msg));
	msg.rsv = age;
    rv = sw_bsp_set_mac_age_time(&msg);
    PRINT_SW_MAC_CHECK_RV("set age default", rv);

    return CMD_SUCCESS;
}

DEFUN (vty_aging,
     vty_aging_cmd,
     "mac-address table age <10-1000000>",
     CMD_MAC_CONF
     CMD_MAC_ADDR_TABLE
     CMD_AGING_CONF
     CMD_AGE_VALUE_STR)
{
    int rv = 0;
        u32_t age_time = 0;
        sw_mac_config_msg msg;
        memset(&msg, 0x00, sizeof(msg));
  
    if(NULL != argv[0])
{
                age_time = atoi(argv[0]);
                msg.rsv = age_time;
                rv = sw_bsp_set_mac_age_time(&msg);
                PRINT_SW_MAC_CHECK_RV("set age time", rv);
    }

#if 0 
    else{
                rv = sw_bsp_get_mac_age_time(&msg);
                PRINT_SW_MAC_CHECK_RV("get age time", rv);
                age_time = msg.rsv;
                vty_out(vty, "MAC address age time(s): %d%s", age_time, VTY_NEWLINE);
    }
#endif

    return CMD_SUCCESS;
    }
    
 #if 0
 ALIAS (vty_aging,
      vty_aging_cmd_tmp,
      "mac address-table age <10-1000000>",
      CMD_MAC_CONF
      CMD_MAC_ADDR_TABLE
      CMD_AGING_CONF
      CMD_AGE_VALUE_STR)
 #endif
            
DEFUN (vty_set_age_time_disable,
       vty_set_age_time_disable_cmd,
       "mac-address table age disable",
       CMD_MAC_CONF
       CMD_MAC_ADDR_TABLE
       CMD_AGING_CONF
       CMD_AGE_TIME_STR)
{
    int rv = 0;
    u32_t age_time = 0;
    sw_mac_config_msg msg;
    memset(&msg, 0x00, sizeof(msg));
    msg.rsv = 0;  
    rv = sw_bsp_set_mac_age_time(&msg);
    PRINT_SW_MAC_CHECK_RV("set age time", rv);

    return CMD_SUCCESS;
}


DEFUN (vty_show_aging,
     vty_show_aging_cmd,
     "show mac-address table age",
     CMD_MAC_CONF
     CMD_MAC_ADDR_TABLE
     CMD_AGING_CONF
     CMD_AGE_VALUE_STR)
{
    int rv = 0;
	u32_t age_time = 0;
	sw_mac_config_msg msg;

	memset(&msg, 0x00, sizeof(msg));	

	rv = sw_bsp_get_mac_age_time(&msg);
	PRINT_SW_MAC_CHECK_RV("get age time", rv);
	age_time = msg.rsv;
	vty_out(vty, "MAC address age time(s): %d%s", age_time, VTY_NEWLINE);

        
    return CMD_SUCCESS;
}     

DEFUN (
        vty_mac_address_black_hole_add,
        vty_mac_address_black_hole_add_cmd,
        "mac-address table black-hole AA:BB:CC:DD:EE:FF vlan "CMD_V_VLAN_ID,
        CMD_MAC_CONF
        CMD_MAC_ADDR_TABLE
        "Black hole MAC address\n"
        CMD_MAC_ADDRESS
        CMD_VLAN_INF
        CMD_VLAN_ID_STR)
{ 
    sw_mac_addr_tab mac_tab;
    u32_t port_id = 0;
    int rv = 0;
    vlan_msg vlan_info;
    int vid=atoi(argv[1]); 

    memset(&mac_tab, 0x00, sizeof(sw_mac_addr_tab));
    memset(&vlan_info,0x00,sizeof(vlan_msg));

    rv = sw_bsp_get_vlan_info(vid, &vlan_info);
    if(rv==ERR_VLAN_NOT_EXISTS){
        vty_out(vty, " Error, VLAN %d not exists.[%d] %s", vid, rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    parse_mac_addr(argv[0], mac_tab.mac.addr, TRUE);
    if(mac_addr_check_special(mac_tab.mac)){
        vty_out(vty, "  Error, Mac address is special, system intercept!%s",VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    mac_tab.vlan_id = atoi(argv[1]);   
    
    rv = sw_bsp_mac_black_hole_table_add(&mac_tab);
    PRINT_SW_MAC_CHECK_RV("Static mac address add", rv);

    return CMD_SUCCESS;
}

#if 0
ALIAS ( vty_mac_address_black_hole_add,
       vty_mac_address_black_hole_add_cmd_tmp,
       "mac address-table black-hole AA:BB:CC:DD:EE:FF vlan "CMD_V_VLAN_ID,
       CMD_MAC_CONF
       CMD_MAC_ADDR_TABLE
       "Black hole MAC address\n"
       CMD_MAC_ADDRESS
       CMD_VLAN_INF
       CMD_VLAN_ID_STR)
#endif

DEFUN (
        no_vty_mac_address_black_hole_add,
        no_vty_mac_address_black_hole_add_cmd,
        "no mac-address table black-hole AA:BB:CC:DD:EE:FF vlan "CMD_V_VLAN_ID,
        NO_STR
        CMD_MAC_CONF
        CMD_MAC_ADDR_TABLE
        "Black hole MAC address\n"
        CMD_MAC_ADDRESS
        CMD_VLAN_INF
        CMD_VLAN_ID_STR)
{ 
    sw_mac_addr_tab mac_tab, mac_addr_tab;
    sw_mac_addr_tab *address_temp = NULL;
    u32_t port_id = 0;
    u32_t count = 0;
    int shmid = 0;
    int j, rv = 0;
    

    memset(&mac_tab, 0x00, sizeof(sw_mac_addr_tab));
    memset(&mac_addr_tab, 0x00, sizeof(sw_mac_addr_tab));

    parse_mac_addr(argv[0], mac_tab.mac.addr, TRUE);
    if(mac_addr_check_special(mac_tab.mac)){
        vty_out(vty, "  Error, Mac address is special, system intercept!%s",VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    mac_tab.vlan_id = atoi(argv[1]);   
    mac_addr_tab.type = SW_MAC_BLACKHOLE;

    address_temp = (sw_mac_addr_tab *)get_share_memory(&shmid, (key_t)KEY_GET_MAC_ADDR
            , SW_MACADDR_ENTRY_MAX_NUM*sizeof(sw_mac_addr_tab));

    rv = sw_bsp_get_mac_addr(&mac_addr_tab, &count);

    for(j=0; j<count; j++)
    {
        if(memcmp(&mac_tab.mac, &address_temp[j].mac, 6) == 0
                && address_temp[j].vlan_id == mac_tab.vlan_id)
        {
            rv = sw_bsp_mac_black_hole_table_del(&mac_tab);
            PRINT_SW_MAC_CHECK_RV("Black-hole mac address delete", rv);
            break;
        }
    }
    if(j == count){
        rv = SW_E_MAC_EXISTS;
        PRINT_SW_MAC_CHECK_RV("Black-hole mac address delete", rv);
    }
    share_memory_remove(address_temp);
    share_memory_delete(shmid);
    return CMD_SUCCESS;
}

DEFUN (
     vty_mac_address_table_static,
     vty_mac_address_table_static_cmd,
     "mac-address table static AA:BB:CC:DD:EE:FF vlan "CMD_V_VLAN_ID" port "CMD_PORT_ID_STATIC_INTF_STR,
     CMD_MAC_CONF
     CMD_MAC_ADDR_TABLE
     "Static mac address.\n"
     CMD_MAC_ADDRESS
     CMD_VLAN_INF
     CMD_VLAN_ID_STR
     CMD_PORT_CONFIG
     CMD_GE_INF
     CMD_GE_PORT_ID
 #ifdef XGE_SUPPORT
     CMD_XGE_INF
     CMD_XGE_PORT_ID
 #endif
     )
{    
    sw_mac_addr_tab mac_tab;
    u32_t port_id = 0;
    int rv = 0;
    vlan_msg vlan_info;
    int vid=atoi(argv[1]);

    memset(&mac_tab, 0x00, sizeof(sw_mac_addr_tab));
    memset(&vlan_info, 0x00, sizeof(vlan_msg));

    rv = sw_bsp_get_vlan_info(vid, &vlan_info);
    if(rv==ERR_VLAN_NOT_EXISTS){
        vty_out(vty, " Error, VLAN %d not exists.[%d] %s", vid, rv, VTY_NEWLINE);
        return CMD_SUCCESS;
     }

    parse_mac_addr(argv[0], mac_tab.mac.addr, TRUE);
    if(mac_addr_check_special(mac_tab.mac)){
        vty_out(vty, "  Error, Mac address is special, system intercept!%s",VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    mac_tab.vlan_id = atoi(argv[1]);
    port_id = atoi(argv[3]);
    if(!strcmp(argv[2], "ge")){
        mac_tab.port_id = geport_to_index(port_id);
    }
    #ifdef XGE_SUPPORT
    else if(!strcmp(argv[2], "xge")){
        mac_tab.port_id = xgeport_to_index(port_id);
    }
    #endif
	PRINT_LOG(PRINT_VAL, "rv=%d port_id=%d", rv, mac_tab.port_id);

    rv = sw_bsp_mac_static_table_add(&mac_tab);
    PRINT_SW_MAC_CHECK_RV("Static mac address add", rv);
    return CMD_SUCCESS;
}

#if 0
ALIAS (
      vty_mac_address_table_static,
      vty_mac_address_table_static_cmd_tmp,
      "mac address-table static AA:BB:CC:DD:EE:FF vlan "CMD_V_VLAN_ID" port "CMD_PORT_ID_STATIC_INTF_STR,
      CMD_MAC_CONF
      CMD_MAC_ADDR_TABLE
      "Static mac address.\n"
      CMD_MAC_ADDRESS
      CMD_VLAN_INF
      CMD_VLAN_ID_STR
      CMD_PORT_CONFIG
      CMD_GE_INF
      CMD_GE_PORT_ID)
#endif

DEFUN (
     no_vty_mac_address_table_static,
     no_vty_mac_address_table_static_cmd,
     "no mac-address table static AA:BB:CC:DD:EE:FF vlan "CMD_V_VLAN_ID" port "CMD_PORT_ID_STATIC_INTF_STR,
     CMD_NO_STR
     CMD_MAC_CONF
     "Mac address table.\n"
     "Static mac address.\n"
     CMD_MAC_ADDRESS
     CMD_VLAN_INF
     CMD_VLAN_ID_STR
     CMD_PORT_CONFIG
     CMD_GE_INF
     CMD_GE_PORT_ID
 #ifdef XGE_SUPPORT
     CMD_XGE_INF
     CMD_XGE_PORT_ID
 #endif
     )
{   
    sw_mac_addr_tab mac_tab, mac_addr_tab;
    sw_mac_addr_tab *address_temp = NULL;
    u32_t port_id = 0;
    u32_t count = 0;
    int shmid = 0;
    int j, rv = 0;

    memset(&mac_tab, 0x00, sizeof(sw_mac_addr_tab));
    memset(&mac_addr_tab, 0x00, sizeof(sw_mac_addr_tab));

    parse_mac_addr(argv[0], mac_tab.mac.addr, TRUE);
    if(mac_addr_check_special(mac_tab.mac)){
        vty_out(vty, "  Error, Mac address is special, system intercept!%s",VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    mac_tab.vlan_id = atoi(argv[1]);
    port_id = atoi(argv[3]);
    if(!strcmp(argv[2], "ge")){
        mac_tab.port_id = geport_to_index(port_id);
    }
#ifdef XGE_SUPPORT
    else if(!strcmp(argv[2], "xge")){
        mac_tab.port_id = xgeport_to_index(port_id);
    }
#endif

    mac_addr_tab.type = SW_MAC_STATIC;

    address_temp = (sw_mac_addr_tab *)get_share_memory(&shmid, (key_t)KEY_GET_MAC_ADDR
            , SW_MACADDR_ENTRY_MAX_NUM*sizeof(sw_mac_addr_tab));

    rv = sw_bsp_get_mac_addr(&mac_addr_tab, &count);
    
    mac_tab.port_id=if_panel_to_sw(mac_tab.port_id);

    for(j=0; j<count; j++)
    {
        if(memcmp(&mac_tab.mac, &address_temp[j].mac, 6) == 0
                && address_temp[j].vlan_id == mac_tab.vlan_id
		&& address_temp[j].port_id == mac_tab.port_id)
        {
            rv = sw_bsp_mac_static_table_del(&mac_tab);
            PRINT_SW_MAC_CHECK_RV("Static mac address delete", rv);
            break;
        }
    }
    if(j == count){
        rv = SW_E_MAC_EXISTS;
        PRINT_SW_MAC_CHECK_RV("Static mac address delete", rv);
    }
    share_memory_remove(address_temp);
    share_memory_delete(shmid);
    return CMD_SUCCESS;
}

DEFUN (
     vty_mac_addr_table_dynamic_delete,
     vty_mac_addr_table_dynamic_delete_cmd,
     "mac-address table delete dynamic {address AA:BB:CC:DD:EE:FF|\
     port "CMD_PORT_ID_INTF_STR"|vlan "CMD_V_VLAN_ID"}",
     CMD_MAC_CONF
     CMD_MAC_ADDR_TABLE
     CMD_DELETE
     "Dynamic mac address.\n"
     CMD_MAC_ADDRESS
     CMD_MAC_ADDRESS
        CMD_PORT_CONFIG
        CMD_GPON_INF
        CMD_GPON_PORT_ID
        CMD_GE_INF
        CMD_GE_PORT_ID
#ifdef XGE_SUPPORT
        CMD_XGE_INF
        CMD_XGE_PORT_ID
#endif
     CMD_VLAN_INF
     CMD_VLAN_ID_STR
     )
{    

	



    return CMD_SUCCESS;
}


int show_mac_address_table(struct vty *vty, sw_mac_addr_tab mac_addr_tab)
{
    sw_mac_addr_tab *address_temp = NULL;
    u32_t count = 0;
    int rv = 0;
    int shmid = 0;
    int i = 0;
    u8_t buf[16];
    sw_gpon_plat_msg msg = {0};
    u8_t pon_info_buf[16];
    i8_t trunk_str[16];
    u8_t  sn[SW_GPON_OMCI_SW_GPON_SN_LENGTH+1];
    size_t sn_size;
    sn_size = SW_GPON_OMCI_SW_GPON_SN_LENGTH+1;
    
    address_temp = (sw_mac_addr_tab *)get_share_memory(&shmid, (key_t)KEY_GET_MAC_ADDR
                , SW_MACADDR_ENTRY_MAX_NUM*sizeof(sw_mac_addr_tab));

    rv = sw_bsp_get_mac_addr(&mac_addr_tab, &count);
		PRINT_LOG(PRINT_VAL, "mac_addr_tab.port_id=%d count:%d", mac_addr_tab.port_id, count);


    PRINT_SW_MAC_CHECK_RV("GET mac address", rv);

    vty_out(vty, "Total mac address learning: %d%s", count, VTY_NEWLINE);
    vty_print_separator(vty);
    vty_out(vty, " MAC                 VLAN   Port   MAC-Type PON_ID ONU_ID SN GEM-IDX GEM-Port%s", VTY_NEWLINE);
    vty_print_separator(vty);
    for(i = 0; i < count; i++){
		
      if(SW_RESRV_VLAN_FOR_PON_MNG == address_temp[i].vlan_id){
          continue;
      }

      memset(pon_info_buf, 0, sizeof(pon_info_buf));
      if(address_temp[i].port_id > 0 && address_temp[i].is_port_in_trunk != 1 && address_temp[i].pon_id > 0)
      {
        if(if_sw_to_panel(address_temp[i].port_id) <= SYS_PON_PORT_MAX)
        {
          msg.dev_id = 0;
          msg.pon_id = address_temp[i].pon_id - 1;
          msg.onu_id = address_temp[i].onu_id;
          rv = sw_bsp_gpon_onu_if_show_onu_sn(&msg);
          if(CMD_SUCCESS != rv)
            vty_out(vty, "  Error: Operation fail[%d]!%s", rv,VTY_NEWLINE);
          else
          {
	     memset(sn, 0, sizeof(sn));
             strncpy(sn, msg.msg, sn_size);
          }
          sprintf(pon_info_buf, "%3d %3d %13s %5d %5d", 
            address_temp[i].pon_id,  
            address_temp[i].onu_id,
            sn,
            address_temp[i].gem_idx, 
            address_temp[i].gemport_id);
        }
      }

      memset(buf, 0, sizeof(buf));
			PRINT_LOG(PRINT_VAL, "address_temp[%d].port_id=%d", i, address_temp[i].port_id);
      memset(&buf, 0x00, sizeof(buf));
      vty_out(vty, " %02x:%02x:%02x:%02x:%02x:%02x %6d %6s %10s %35s%s", 
		      address_temp[i].mac.addr[0], address_temp[i].mac.addr[1]
		      , address_temp[i].mac.addr[2], address_temp[i].mac.addr[3]
		      , address_temp[i].mac.addr[4], address_temp[i].mac.addr[5]
		      , address_temp[i].vlan_id
		      , address_temp[i].is_port_in_trunk 
			? snprintf(buf, sizeof(buf), "CH%d", address_temp[i].port_id), buf 
			: (address_temp[i].port_id == 0 ? "cpu" : convert_port_phy_id_to_str(buf, address_temp[i].port_id))
		      , address_temp[i].type == SW_MAC_DYNAMIC?"dynamic":
		          address_temp[i].type == SW_MAC_STATIC?"static":
		              address_temp[i].type == SW_MAC_BLACKHOLE?"black-hole":"unkown"
          , pon_info_buf
          , VTY_NEWLINE);
    }
    vty_print_separator(vty);

    share_memory_remove(address_temp);
    share_memory_delete(shmid);
    
    return CMD_SUCCESS;
}

DEFUN (
    vty_ont_mac_address_show_all,
    vty_ont_mac_address_show_all_cmd,
    "show mac-address gpon-olt all",
    SHOW_STR
    CMD_MAC_CONF
    "Display all ONT MAC addresses\n")
{
     sw_ont_mac_addr_tab ont_mac_addr_tab;
     sw_ont_mac_addr_tab *address_temp = NULL;
     u32_t count = 0;
     int rv = 0;
     int shmid = 0;
     int i = 0;
     u8_t buf[16];
     u8_t pon_info_buf[256];
     
     address_temp = (sw_ont_mac_addr_tab *)get_share_memory(&shmid, (key_t)KEY_GET_ONT_MAC_ADDR
                 , SW_MACADDR_ENTRY_MAX_NUM*sizeof(sw_ont_mac_addr_tab));
     rv = sw_bsp_get_ont_mac_addr_get_all(&ont_mac_addr_tab, &count);
    		PRINT_LOG(PRINT_VAL, "ont_mac_addr_tab.port_id=%d count:%d", ont_mac_addr_tab.port_id, count);

     PRINT_SW_MAC_CHECK_RV("GET mac address", rv); 
     vty_print_separator(vty);
     vty_out(vty, " MAC                 VLAN   PON_ID  ONU_ID        SN        GEMIDX  GEMPort%s", VTY_NEWLINE);
     vty_print_separator(vty);
     for(i = 0; i < count; i++){
 		
       if(SW_RESRV_VLAN_FOR_PON_MNG == address_temp[i].vlan_id){
           continue;
       }
     
      memset(pon_info_buf, 0, sizeof(pon_info_buf));
      if(address_temp[i].port_id > 0)
      {
        if(if_sw_to_panel(address_temp[i].port_id) <= SYS_PON_PORT_MAX)
        {
          sprintf(pon_info_buf, "%5d %7d %18s %5d %8d", 
            address_temp[i].pon_id,  
            address_temp[i].onu_id,
            address_temp[i].sn,
            address_temp[i].gem_idx, 
            address_temp[i].gemport_id);
        }
      }
      
       memset(&buf, 0x00, sizeof(buf));
       vty_out(vty, " %02x:%02x:%02x:%02x:%02x:%02x %6d %10s%s", 
 		      address_temp[i].mac.addr[0], address_temp[i].mac.addr[1]
 		      , address_temp[i].mac.addr[2], address_temp[i].mac.addr[3]
 		      , address_temp[i].mac.addr[4], address_temp[i].mac.addr[5]
		,address_temp[i].vlan_id
	   , pon_info_buf	              
	, VTY_NEWLINE);
     }
     vty_print_separator(vty);
    share_memory_remove(address_temp);
    share_memory_delete(shmid);

    return CMD_SUCCESS;
}


DEFUN (
    vty_ont_mac_address_show,
    vty_ont_mac_address_show_cmd,
   "show mac-address gpon-olt "CMD_PON_PORT_STR,
    SHOW_STR
    CMD_MAC_CONF
    "Display MAC addresses of ONT by PON\n")
{
    sw_ont_mac_addr_tab ont_mac_addr_tab;


    sw_ont_mac_addr_tab *address_temp = NULL;
    u32_t count = 0;
    int rv = 0;
    int shmid = 0;
    int i = 0;
    u8_t buf[16];
    u8_t pon_info_buf[256];

    memset(&ont_mac_addr_tab, 0x00, sizeof(sw_ont_mac_addr_tab));
    ont_mac_addr_tab.pon_id = atoi(argv[0]);

    address_temp = (sw_ont_mac_addr_tab *)get_share_memory(&shmid, (key_t)KEY_GET_ONT_MAC_ADDR_PON
                 , SW_MACADDR_ENTRY_MAX_NUM*sizeof(sw_ont_mac_addr_tab));
    
    rv = sw_bsp_get_ont_mac_addr_get(&ont_mac_addr_tab, &count);
        	PRINT_LOG(PRINT_VAL, "ont_mac_addr_tab.port_id=%d count:%d", ont_mac_addr_tab.port_id, count);

    PRINT_SW_MAC_CHECK_RV("GET mac address", rv);
    vty_print_separator(vty);
    vty_out(vty, " MAC                 VLAN   PON_ID  ONU_ID        SN        GEMIDX  GEMPort%s", VTY_NEWLINE);
    vty_print_separator(vty);
    for(i = 0; i < count; i++){

      if(SW_RESRV_VLAN_FOR_PON_MNG == address_temp[i].vlan_id){
           continue;
      }

      
      memset(pon_info_buf, 0, sizeof(pon_info_buf));
       if(address_temp[i].port_id > 0)
      {
        if(if_sw_to_panel(address_temp[i].port_id) <= SYS_PON_PORT_MAX)
        {
          sprintf(pon_info_buf, "%5d %7d %18s %5d %8d",
            address_temp[i].pon_id,
            address_temp[i].onu_id,
            address_temp[i].sn,
            address_temp[i].gem_idx,
            address_temp[i].gemport_id);
        }
      }

       memset(&buf, 0x00, sizeof(buf));
       vty_out(vty, " %02x:%02x:%02x:%02x:%02x:%02x %6d %10s%s",
                      address_temp[i].mac.addr[0], address_temp[i].mac.addr[1]
                      , address_temp[i].mac.addr[2], address_temp[i].mac.addr[3]
                      , address_temp[i].mac.addr[4], address_temp[i].mac.addr[5]
                ,address_temp[i].vlan_id
           , pon_info_buf
        , VTY_NEWLINE);
    } 
    vty_print_separator(vty);
    share_memory_remove(address_temp);
    share_memory_delete(shmid);

    return CMD_SUCCESS;
}

DEFUN (
    vty_ont_mac_address_show_by_onu,
    vty_ont_mac_address_show_cmd_by_onu,
   "show mac-address gpon-onu "CMD_GPON_ONU_ID_FORMAT,
    SHOW_STR
    CMD_MAC_CONF
    "Display MAC addresses of ONT by PON\n")
{
    sw_ont_mac_addr_tab ont_mac_addr_tab;


    sw_ont_mac_addr_tab *address_temp = NULL;
    u32_t count = 0;
    int rv = 0;
    int shmid = 0;
    int i = 0;
    u8_t buf[16];
    u8_t pon_info_buf[256];
    char ont_buf[10] = {0};
    UINT16  len = 0;
    UINT8 device_id = 0, pon_id = 0, onu_id = 0xff;
    len = strlen(argv[0]);
    if(len >= 10){
        //print_err("==>[Error] len = %d, more than 10.\n", len);
        vty_out(vty, "   Error: Format should be 0/1-16:0-127%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    memcpy(ont_buf, argv[0], len);
    VTY_DEVICE_ID_PON_ID_ONU_ID_FORMAT_PARSE(device_id, pon_id, onu_id, ont_buf);
    memset(&ont_mac_addr_tab, 0x00, sizeof(sw_ont_mac_addr_tab));
    ont_mac_addr_tab.pon_id = pon_id;
    ont_mac_addr_tab.onu_id = onu_id;
    ont_mac_addr_tab.ont_flag = 1;
    address_temp = (sw_ont_mac_addr_tab *)get_share_memory(&shmid, (key_t)KEY_GET_ONT_MAC_ADDR_PON
                 , SW_MACADDR_ENTRY_MAX_NUM*sizeof(sw_ont_mac_addr_tab));

    rv = sw_bsp_get_ont_mac_addr_get(&ont_mac_addr_tab, &count);
                PRINT_LOG(PRINT_VAL, "ont_mac_addr_tab.port_id=%d count:%d", ont_mac_addr_tab.port_id, count);

    PRINT_SW_MAC_CHECK_RV("GET mac address", rv);
    vty_print_separator(vty);
    vty_out(vty, " MAC                 VLAN   PON_ID  ONU_ID        SN        GEMIDX  GEMPort%s", VTY_NEWLINE);
    vty_print_separator(vty);
    for(i = 0; i < count; i++){

      if(SW_RESRV_VLAN_FOR_PON_MNG == address_temp[i].vlan_id){
           continue;
      }


      memset(pon_info_buf, 0, sizeof(pon_info_buf));
       if(address_temp[i].port_id > 0)
      {
        if(if_sw_to_panel(address_temp[i].port_id) <= SYS_PON_PORT_MAX)
        {
          sprintf(pon_info_buf, "%5d %7d %18s %5d %8d",
            address_temp[i].pon_id,
            address_temp[i].onu_id,
            address_temp[i].sn,
            address_temp[i].gem_idx,
            address_temp[i].gemport_id);
        }
      }

       memset(&buf, 0x00, sizeof(buf));
       vty_out(vty, " %02x:%02x:%02x:%02x:%02x:%02x %6d %10s%s",
                      address_temp[i].mac.addr[0], address_temp[i].mac.addr[1]
                      , address_temp[i].mac.addr[2], address_temp[i].mac.addr[3]
                      , address_temp[i].mac.addr[4], address_temp[i].mac.addr[5]
                ,address_temp[i].vlan_id
           , pon_info_buf
        , VTY_NEWLINE);
    }
    vty_print_separator(vty);
    share_memory_remove(address_temp);
    share_memory_delete(shmid);

    return CMD_SUCCESS;
}


DEFUN (
    vty_mac_address_show,
    vty_mac_address_show_cmd,
    "show mac-address (all|black-hole|dynamic|static)",
    SHOW_STR
    CMD_MAC_CONF
    "Display all MAC addresses\n"
    "Display all black-hole MAC addresses\n"
    "Display all dynamic MAC addresses\n"
    "Display all static MAC addresses\n")
{
    sw_mac_addr_tab mac_addr_tab;

    memset(&mac_addr_tab, 0x00, sizeof(sw_mac_addr_tab));
    if(!strcmp(argv[0], "all")){
        mac_addr_tab.type = SW_MAC_ALL;
    }else if(!strcmp(argv[0], "black-hole")){
        mac_addr_tab.type = SW_MAC_BLACKHOLE;
    }else if(!strcmp(argv[0], "dynamic")){
        mac_addr_tab.type = SW_MAC_DYNAMIC;
    }else if(!strcmp(argv[0], "static")){
        mac_addr_tab.type = SW_MAC_STATIC;
    }   

    PRINT_LOG(PRINT_VAL,"port_id = %d, vlan = %d, type = %d",mac_addr_tab.port_id, mac_addr_tab.vlan_id,mac_addr_tab.type);


    return show_mac_address_table(vty, mac_addr_tab);
}

int show_mac_address_all(FILE *file, struct vty *vty)
{
    sw_mac_addr_tab mac_addr_tab;
    sw_mac_addr_tab *address_temp = NULL;
    u32_t count = 0;
    int rv = 0;
    int shmid = 0;
    int i = 0;
    u8_t buf[16];

    memset(&mac_addr_tab, 0x00, sizeof(sw_mac_addr_tab));
    mac_addr_tab.type = SW_MAC_ALL;

    address_temp = (sw_mac_addr_tab *)get_share_memory(&shmid, (key_t)KEY_GET_MAC_ADDR,
                                                       SW_MACADDR_ENTRY_MAX_NUM * sizeof(sw_mac_addr_tab));

    rv = sw_bsp_get_mac_addr(&mac_addr_tab, &count);
    PRINT_LOG(PRINT_VAL, "mac_addr_tab.port_id=%d count:%d", mac_addr_tab.port_id, count);
    PRINT_SW_MAC_CHECK_RV("GET mac address", rv);
    
    fprintf (file, " SHOW MAC ADDRESS ALL ", VTY_NEWLINE);
    fprintf (file, "%s", VTY_NEWLINE);
    fprintf(file, "Total mac address learning: %d%s", count, VTY_NEWLINE);
    fprintf(file, " MAC                 VLAN   Port   MAC-Type %s", VTY_NEWLINE);
    for (i = 0; i < count; i++) {
        if (SW_RESRV_VLAN_FOR_PON_MNG == address_temp[i].vlan_id) {
            continue;
        }

        PRINT_LOG(PRINT_VAL, "address_temp[%d].port_id=%d", i, address_temp[i].port_id);
        memset(&buf, 0x00, sizeof(buf));
        fprintf(file, " %02x:%02x:%02x:%02x:%02x:%02x %6d %6s %10s%s",
                address_temp[i].mac.addr[0], address_temp[i].mac.addr[1],
                address_temp[i].mac.addr[2], address_temp[i].mac.addr[3],
                address_temp[i].mac.addr[4], address_temp[i].mac.addr[5],
                address_temp[i].vlan_id,
                address_temp[i].port_id == 0 ? "cpu" : convert_port_phy_id_to_str(buf, address_temp[i].port_id),
                address_temp[i].type == SW_MAC_DYNAMIC ? "dynamic" :
                address_temp[i].type == SW_MAC_STATIC ? "static" :
                address_temp[i].type == SW_MAC_BLACKHOLE ? "black-hole" : "unknown",
                VTY_NEWLINE);
    }

    share_memory_remove(address_temp);
    share_memory_delete(shmid);

    return CMD_SUCCESS;
}

DEFUN (
    vty_mac_address_show_vlan,
    vty_mac_address_show_vlan_cmd,
    "show mac-address vlan "CMD_V_VLAN_ID,
    SHOW_STR
    CMD_MAC_CONF
    "Display MAC addresses By Vlan\n"
    CMD_VLAN_ID_STR)
{
    sw_mac_addr_tab mac_addr_tab;

    memset(&mac_addr_tab, 0x00, sizeof(sw_mac_addr_tab));

    mac_addr_tab.type = SW_MAC_VLAN;
    mac_addr_tab.vlan_id = atoi(argv[0]);

    PRINT_LOG(PRINT_VAL,"port_id = %d, vlan = %d, type = %d",mac_addr_tab.port_id, mac_addr_tab.vlan_id,mac_addr_tab.type);
    //PRINT_LOG(PRINT_VAL,"argv[0] = %s, argv[1] = %s",argv[0],argv[1]); 

    return show_mac_address_table(vty, mac_addr_tab);
}


DEFUN (
        vty_mac_address_show_port,
        vty_mac_address_show_port_cmd,
        "show mac-address port" CMD_PORT_ID_MAC_ADDR_INTF_WITH_TRUNK_STR,
        SHOW_STR
        CMD_MAC_CONF
        "Display MAC addresses By Port\n"
        CMD_GPON_PORT_ID
  	CMD_GPON_INF
       CMD_GE_PORT_ID
       CMD_GE_INF
#ifdef XGE_SUPPORT
       CMD_XGE_PORT_ID
       CMD_XGE_INF
#endif   
       CMD_TRUNK_PORT_ID
        CMD_TRUNK_INF        
)
{
    sw_mac_addr_tab mac_addr_tab;
    int port_id=0,phy_port=0;

    memset(&mac_addr_tab, 0x00, sizeof(sw_mac_addr_tab));

    mac_addr_tab.type = SW_MAC_PORT;

    if(!strcmp(argv[0], "ge")){
        port_id = atoi(argv[1]) + SYS_PON_PORT_MAX;
	phy_port = if_panel_to_sw(port_id);
    }else if(!strcmp(argv[0], "gpon")){
        port_id = atoi(argv[1]);
	phy_port = if_panel_to_sw(port_id);
    }else if(!strcmp(argv[0], "xge")){
        port_id = atoi(argv[1]) + SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX;
	phy_port = if_panel_to_sw(port_id);
    }else if(!strcmp(argv[0], "ch")){
	phy_port =atoi(argv[1]);
    }     
    mac_addr_tab.port_id = phy_port;

    PRINT_LOG(PRINT_VAL,"port_id = %d, vlan = %d, type = %d",mac_addr_tab.port_id, mac_addr_tab.vlan_id,mac_addr_tab.type);
    return show_mac_address_table(vty, mac_addr_tab);
}


DEFUN (
        vty_mac_address_show_cpu,
        vty_mac_address_show_cpu_cmd,
        "show mac-address port cpu",
        SHOW_STR
        CMD_MAC_CONF
        "Display CPU MAC addresses \n"
        "CPU\n"
)
{
    sw_mac_addr_tab mac_addr_tab;

    memset(&mac_addr_tab, 0x00, sizeof(sw_mac_addr_tab));

    mac_addr_tab.type = SW_MAC_PORT;
    mac_addr_tab.port_id = 0;

    PRINT_LOG(PRINT_VAL,"port_id = %d, vlan = %d, type = %d",mac_addr_tab.port_id, mac_addr_tab.vlan_id,mac_addr_tab.type);
   

    return show_mac_address_table(vty, mac_addr_tab);
}


DEFUN (
        vty_mac_address_show_mac,
        vty_mac_address_show_mac_cmd,
        "show mac-address AA:BB:CC:DD:EE:FF mask AA:BB:CC:DD:EE:FF",
        SHOW_STR
        CMD_MAC_CONF
        "Display Specified MAC addresses Table\n"
        CMD_MAC_ADDRESS
        CMD_MAC_MASK)
{
    sw_mac_addr_tab mac_addr_tab;

    memset(&mac_addr_tab, 0x00, sizeof(sw_mac_addr_tab));

    mac_addr_tab.type = SW_MAC_LOCATION;
    parse_mac_addr(argv[0], mac_addr_tab.mac.addr, TRUE);
    parse_mac_addr(argv[1], mac_addr_tab.mac_mask.addr, TRUE);

    PRINT_LOG(PRINT_VAL,"port_id = %d, vlan = %d, type = %d",mac_addr_tab.port_id, mac_addr_tab.vlan_id,mac_addr_tab.type);

    return show_mac_address_table(vty, mac_addr_tab);
}



DEFUN (vty_mac_address_limit_enable_disable,
	 vty_mac_address_limit_enable_disable_cmd,
	 "mac-address table max-mac-count (enable|disable)",
	 CMD_MAC_CONF
	 CMD_MAC_ADDR_TABLE
	 "The maximum number of MAC address learning.\n"
	 "enable or disable.\n")
{	 
	int rv = 0;
	sw_mac_config_msg mac_msg;
	memset(&mac_msg, 0x00, sizeof(sw_mac_config_msg));
	if(!strcmp(argv[0], "enable")){
		mac_msg.rsv = 1;
		rv = sw_bsp_port_mac_learn_limit_ena_dis_set(&mac_msg);
		if(rv)
			vty_out(vty, "  Error, set mac learn limit enable failed. %s", VTY_NEWLINE);
	}else{
		mac_msg.rsv = 0;
		rv = sw_bsp_port_mac_learn_limit_ena_dis_set(&mac_msg);
		if(rv)
			vty_out(vty, "  Error, set mac learn limit disable failed. %s", VTY_NEWLINE);
	}

	return CMD_SUCCESS;
}


DEFUN (vty_mac_address_limit,
	 vty_mac_address_limit_cmd,
	 "mac-address table limit " CMD_PORT_ID_INTF_STR "<0-65535>",
	 CMD_MAC_CONF
	 CMD_MAC_ADDR_TABLE
	 "The maximum number of MAC address learning.\n"
	 CMD_GPON_INF
     CMD_GPON_PORT_ID
     CMD_GE_INF
     CMD_GE_PORT_ID
#ifdef XGE_SUPPORT
     CMD_XGE_INF
     CMD_XGE_PORT_ID
#endif
	 "max mac learn count of port in system.\n")
{	 
	int rv = 0;
	sw_mac_config_msg mac_msg;
	oltport pbmp;
//	uint32 port_ge;
//	uint32 phy_port;
//	port_ge = atoi(argv[0]);	
//	phy_port = geif_panel_to_sw(port_ge);
    uint32 port_id;
    uint32 phy_port;


    clear_oltport(mac_msg.pbmp);
    if(!strcmp(argv[0], "ge")){
        port_id = atoi(argv[1]) + SYS_PON_PORT_MAX;
        phy_port = if_panel_to_sw(port_id);     
        mac_msg.port_id = phy_port;
        
        oltport_bit_set(phy_port, mac_msg.pbmp.pbmp);   

    }else if(!strcmp(argv[0], "gpon")){
        port_id = atoi(argv[1]);
        phy_port = if_panel_to_sw(port_id);       
        mac_msg.port_id = phy_port; 
        
        oltport_bit_set(phy_port, mac_msg.pbmp.pbmp);       

    }else if(!strcmp(argv[0], "xge")){
        port_id = atoi(argv[1]) + SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX;
        phy_port = if_panel_to_sw(port_id);       
        mac_msg.port_id = phy_port; 
        
        oltport_bit_set(phy_port, mac_msg.pbmp.pbmp);
    }        
	
//	memset(&mac_msg, 0x00, sizeof(sw_mac_config_msg));
//	oltport_bit_set(phy_port, mac_msg.pbmp.pbmp);	
    
	mac_msg.rsv = atoi(argv[2]);
	PRINT_LOG(PRINT_VAL, "count[%d] pbmp[0x%x%x]", mac_msg.rsv, mac_msg.pbmp.pbmp[1], mac_msg.pbmp.pbmp[0]);
	rv = sw_bsp_port_mac_learn_limit_set(&mac_msg);
	if(rv)
		vty_out(vty, "  Error, set mac learn limit failed.rv = %d %s",rv, VTY_NEWLINE);
	return CMD_SUCCESS;
}
DEFUN (mac_move_monitor_show,
     mac_move_monitor_show_cmd,
     "show mac move monitor status",
     CMD_MAC_CMD
     CMD_MAC_MOVE
     CMD_MAC_MOVE_MONITOR_FLAP_STATUS)
{    
    int rv = 0;
    u8_t mac_move_sts;
    rv = sw_bsp_mac_move_get_status(&mac_move_sts);

    if(rv){
        vty_out(vty, "Mac move monitor status get failed. %s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    if(mac_move_sts == SW_MAC_MOVE_ENABLE){
        vty_out(vty, "Mac move monitor is enabled. %s", VTY_NEWLINE);
    }else if(mac_move_sts == SW_MAC_MOVE_DISABLE){
        vty_out(vty, "Mac move monitor is disabled. %s", VTY_NEWLINE);
    }

    return CMD_SUCCESS;
}

DEFUN (mac_move_monitor,
     mac_move_monitor_cmd,
     "mac move monitor (enable|disable)",
     CMD_MAC_CMD
     CMD_MAC_MOVE
     CMD_MAC_MOVE_MONITOR_FLAP
     CMD_MAC_MOVE_MONITOR_FLAP_ENABLE
     CMD_MAC_MOVE_MONITOR_FLAP_DISABLE)
{    
    int rv = 0;
    u8_t mac_move_sts;

    if(!strcmp(argv[0], "enable")){
        mac_move_sts = SW_MAC_MOVE_ENABLE;
        rv = sw_bsp_mac_move_set_unset(mac_move_sts);
    }else if(!strcmp(argv[0], "disable")){
        mac_move_sts = SW_MAC_MOVE_DISABLE;
        rv = sw_bsp_mac_move_set_unset(mac_move_sts);
    }
    
    return CMD_SUCCESS;
}


#if 0
ALIAS (vty_mac_address_limit,
          vty_mac_address_limit_cmd_tmp,
          "mac address-table limit " CMD_PORT_ID_INTF_STR "<0-65535>",
          CMD_MAC_CONF
          CMD_MAC_ADDR_TABLE
          "The maximum number of MAC address learning.\n"
          CMD_GPON_INF
      CMD_GPON_PORT_ID
      CMD_GE_INF
      CMD_GE_PORT_ID)
#endif

DEFUN (vty_mac_address_limit_show,
	 vty_mac_address_limit_show_cmd,
	 "show mac-address table limit " CMD_PORT_ID_INTF_STR,
	 SHOW_STR
	 CMD_MAC_CONF
	 CMD_MAC_ADDR_TABLE
	 "The maximum number of MAC address learning.\n"
	 CMD_GPON_INF
     CMD_GPON_PORT_ID
     CMD_GE_INF
     CMD_GE_PORT_ID
#ifdef XGE_SUPPORT
     CMD_XGE_INF
     CMD_XGE_PORT_ID
#endif
    )
{	 
	int rv = 0;
	sw_mac_config_msg mac_msg;
	oltport pbmp;
    uint32 port_id;
    uint32 phy_port;


    if(argc == 2){        
        clear_oltport(mac_msg.pbmp);
        if(!strcmp(argv[0], "ge")){
            port_id = atoi(argv[1]) + SYS_PON_PORT_MAX;
            phy_port = if_panel_to_sw(port_id);     
            mac_msg.port_id = phy_port;
            
            oltport_bit_set(phy_port, mac_msg.pbmp.pbmp);   

        }else if(!strcmp(argv[0], "gpon")){
            port_id = atoi(argv[1]);
            phy_port = if_panel_to_sw(port_id);       
            mac_msg.port_id = phy_port; 
            
            oltport_bit_set(phy_port, mac_msg.pbmp.pbmp);       

        }else if(!strcmp(argv[0], "xge")){
            port_id = atoi(argv[1]) + SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX;
            phy_port = if_panel_to_sw(port_id);       
            mac_msg.port_id = phy_port; 
            
            oltport_bit_set(phy_port, mac_msg.pbmp.pbmp);
        }  
        
        PRINT_LOG(PRINT_VAL, "pbmp[0x%x%x]", mac_msg.pbmp.pbmp[1], mac_msg.pbmp.pbmp[0]);
        rv = sw_bsp_port_mac_learn_limit_get(&mac_msg);
        if(rv)
            vty_out(vty, "Get mac learn limit failed. %s", VTY_NEWLINE);
        
        PRINT_LOG(PRINT_VAL, "mac_msg->rsv[%d]", mac_msg.rsv);
        
        vty_out(vty, "----------------------------------------- %s", VTY_NEWLINE);
        vty_out(vty, "MAC Learn Limit Count: %d. %s", mac_msg.rsv, VTY_NEWLINE);    
    }
    else
    {
		vty_out(vty, "MAC Learn Limit: %s", VTY_NEWLINE);
		ForeachGeId(port_id){
			clear_oltport(pbmp);		
			memset(&mac_msg, 0x00, sizeof(sw_mac_config_msg));

			phy_port = geif_panel_to_sw(port_id);
			oltport_bit_set(phy_port, mac_msg.pbmp.pbmp);	

			rv = sw_bsp_port_mac_learn_limit_get(&mac_msg);	
			if(rv)
				continue;
			else
				vty_out(vty, "GE%2d  Count:%d. %s", port_id, mac_msg.rsv, VTY_NEWLINE);
		}

		ForeachXGeId(port_id){
			clear_oltport(pbmp);		
			memset(&mac_msg, 0x00, sizeof(sw_mac_config_msg));

			phy_port = xgeif_panel_to_sw(port_id);
			oltport_bit_set(phy_port, mac_msg.pbmp.pbmp);	

			rv = sw_bsp_port_mac_learn_limit_get(&mac_msg);	
			if(rv)
				continue;
			else
				vty_out(vty, "XGE%2d  Count:%d. %s", port_id, mac_msg.rsv, VTY_NEWLINE);
		}    

		ForeachPonId(port_id){
			clear_oltport(pbmp);		
			memset(&mac_msg, 0x00, sizeof(sw_mac_config_msg));

			phy_port = ponif_panel_to_sw(port_id);
			oltport_bit_set(phy_port, mac_msg.pbmp.pbmp);	

			rv = sw_bsp_port_mac_learn_limit_get(&mac_msg);	
			if(rv)
				continue;
			else
				vty_out(vty, "PON%2d  Count:%d. %s", port_id, mac_msg.rsv, VTY_NEWLINE);
		}        
    }
    
#if 0
	uint32 port_ge;
	uint32 phy_port;
	if(argc == 1){
		port_ge = atoi(argv[0]);	
		phy_port = geif_panel_to_sw(port_ge);
		memset(&mac_msg, 0x00, sizeof(sw_mac_config_msg));
		oltport_bit_set(phy_port, mac_msg.pbmp.pbmp);	
		PRINT_LOG(PRINT_VAL, "pbmp[0x%x%x]", mac_msg.pbmp.pbmp[1], mac_msg.pbmp.pbmp[0]);
		rv = sw_bsp_port_mac_learn_limit_get(&mac_msg);
		if(rv)
			vty_out(vty, "Get mac learn limit failed. %s", VTY_NEWLINE);
		PRINT_LOG(PRINT_VAL, "mac_msg->rsv[%d]", mac_msg.rsv);

		vty_out(vty, "----------------------------------------- %s", VTY_NEWLINE);
		vty_out(vty, "MAC learn limit count: %d. %s", mac_msg.rsv, VTY_NEWLINE);
	}else{
		vty_out(vty, "MAC learn limit: %s", VTY_NEWLINE);
		ForeachGeId(port_ge){			
			clear_oltport(pbmp);		
			memset(&mac_msg, 0x00, sizeof(sw_mac_config_msg));

			phy_port = geif_panel_to_sw(port_ge);
			oltport_bit_set(phy_port, mac_msg.pbmp.pbmp);	

			rv = sw_bsp_port_mac_learn_limit_get(&mac_msg);	
			if(rv)
				continue;
			else
				vty_out(vty, "GE port:%2d  count:%d. %s", port_ge, mac_msg.rsv, VTY_NEWLINE);
		}

	}
#endif
	return CMD_SUCCESS;
}


ALIAS (vty_mac_address_limit_show,
	 vty_mac_address_limit_show_all_cmd,
	 "show mac-address table limit all",
	 SHOW_STR
	 CMD_MAC_CONF
	 CMD_MAC_ADDR_TABLE
	 "The maximum number of MAC address learning.\n"
	 "All Port.\n")    

#if 0

DEFUN (vty_mac_address_limit_old,
     vty_mac_address_limit_old_cmd,
     "mac-address table max-mac-count Port Count",
     CMD_MAC_CONF
     CMD_MAC_ADDR_TABLE
     "The maximum number of MAC address learning.\n"
     "<U><1-4> Set by GE port index.\n"
     "<U><0,32767> Set max mac learn count of port in system.\n")
{    
      //vty_out(vty, "this command is deprecated. please use mac-address table limit. %s", VTY_NEWLINE);
      return CMD_SUCCESS;
}

#endif

int switch_mac_tbl_config_write(struct vty* vty)
{
	int rv = CMD_SUCCESS;
    sw_mac_addr_tab mac_addr_tab, *address_temp = NULL;
    u32_t count = 0;
    int shmid = 0;
    int i = 0, port, port_id;
    u8_t buf[16];
	
    address_temp = (sw_mac_addr_tab *)get_share_memory(&shmid, (key_t)KEY_GET_MAC_ADDR
                , SW_MACADDR_ENTRY_MAX_NUM*sizeof(sw_mac_addr_tab));


	mac_addr_tab.type = SW_MAC_STATIC;
	rv = sw_bsp_get_mac_addr(&mac_addr_tab, &count);	
	PRINT_LOG(PRINT_VAL, "rv=%d count=%d", rv, count);
	if(rv)
		return CMD_SUCCESS;
	
    for(i = 0; i < count; i++){
        if(SW_RESRV_VLAN_FOR_PON_MNG == address_temp[i].vlan_id){
            continue;
        }
		if(address_temp[i].port_id)
			PRINT_LOG(PRINT_VAL, "port_id=%d", address_temp[i].port_id);
		
		if(address_temp[i].type == SW_MAC_STATIC){
			//mac-address table static AA:BB:CC:DD:EE:FF vlan 1 port xge 1
			port = if_sw_to_panel(address_temp[i].port_id);
			if(port <= SYS_PON_PORT_MAX && port > 0){
				port_id = port;			
				vty_out(vty, "mac-address table static %02x:%02x:%02x:%02x:%02x:%02x vlan %d port gpon %d %s",
					address_temp[i].mac.addr[0], address_temp[i].mac.addr[1],
					address_temp[i].mac.addr[2], address_temp[i].mac.addr[3],
					address_temp[i].mac.addr[4], address_temp[i].mac.addr[5],
					address_temp[i].vlan_id, 
					port_id,
					VTY_NEWLINE);
			}else if(port > SYS_PON_PORT_MAX && port <= (SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX)){
				port_id = port - SYS_PON_PORT_MAX;
				vty_out(vty, "mac-address table static %02x:%02x:%02x:%02x:%02x:%02x vlan %d port ge %d %s",
					address_temp[i].mac.addr[0], address_temp[i].mac.addr[1],
					address_temp[i].mac.addr[2], address_temp[i].mac.addr[3],
					address_temp[i].mac.addr[4], address_temp[i].mac.addr[5],
					address_temp[i].vlan_id, 
					port_id,
					VTY_NEWLINE);
			}else if(port > (SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX) && port <= (SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX + SYS_SW_XGE_PORT_MAX)){
				port_id = port - SYS_PON_PORT_MAX - SYS_SW_GE_PORT_MAX;
				vty_out(vty, "mac-address table static %02x:%02x:%02x:%02x:%02x:%02x vlan %d port xge %d %s",
					address_temp[i].mac.addr[0], address_temp[i].mac.addr[1],
					address_temp[i].mac.addr[2], address_temp[i].mac.addr[3],
					address_temp[i].mac.addr[4], address_temp[i].mac.addr[5],
					address_temp[i].vlan_id, 
					port_id,
					VTY_NEWLINE);
			}else
				port_id = 0;

		}
    }

	mac_addr_tab.type = SW_MAC_BLACKHOLE;
	rv = sw_bsp_get_mac_addr(&mac_addr_tab, &count);	
	PRINT_LOG(PRINT_VAL, "rv=%d count=%d", rv, count);
	if(rv)
		return CMD_SUCCESS;
	
    for(i = 0; i < count; i++){
        if(SW_RESRV_VLAN_FOR_PON_MNG == address_temp[i].vlan_id){
            continue;
        }
		
		if(address_temp[i].type == SW_MAC_BLACKHOLE){
			//mac-address table black-hole 00:22:33:44:55:66  vlan 1
			vty_out(vty, "mac-address table black-hole %02x:%02x:%02x:%02x:%02x:%02x vlan %d %s", 
					address_temp[i].mac.addr[0], address_temp[i].mac.addr[1],
					address_temp[i].mac.addr[2], address_temp[i].mac.addr[3],
					address_temp[i].mac.addr[4], address_temp[i].mac.addr[5],
					address_temp[i].vlan_id,
					VTY_NEWLINE);
		}
    }


    share_memory_remove(address_temp);
    share_memory_delete(shmid);

	return CMD_SUCCESS;
}

int switch_mac_move_config_write (struct vty *vty)
{
  int rv = 0;
  u8_t mac_move_sts;
  rv = sw_bsp_mac_move_get_status (&mac_move_sts);

  if(!rv){
            if (mac_move_sts == SW_MAC_MOVE_ENABLE){
                vty_out (vty, "mac move monitor enable %s", VTY_NEWLINE);
            }
  }
  return CMD_SUCCESS;
}

int switch_mac_age_config_write(struct vty* vty)
{
	int rv = CMD_SUCCESS;
	sw_mac_config_msg mac_msg;  

	rv = sw_bsp_get_mac_age_time(&mac_msg);
	if(!rv){
		if(mac_msg.rsv){
			PRINT_LOG(PRINT_VAL, "mac_msg.rsv=%d", mac_msg.rsv);
			vty_out(vty, "mac-address table age %d %s", mac_msg.rsv, VTY_NEWLINE);	
		}
	}

	return CMD_SUCCESS;
}

	int switch_mac_limit_config_write(struct vty* vty)
	{
	int rv = CMD_SUCCESS;
	uint32 port_id = 0, phy_port = 0;
	sw_mac_config_msg mac_msg;  
	oltport pbmp;

#if 0
	ForeachGeId(port_ge){			 
		clear_oltport(pbmp);		 
		memset(&mac_msg, 0x00, sizeof(sw_mac_config_msg));
		phy_port = geif_panel_to_sw(port_ge);
		oltport_bit_set(phy_port, mac_msg.pbmp.pbmp);	 

		rv = sw_bsp_port_mac_learn_limit_get(&mac_msg); 
		if(rv)
			continue;
		else{
			//vty_out(vty, "! GE port:%2d	count:%d %s", port_ge, mac_msg.rsv, VTY_NEWLINE);
			if(mac_msg.rsv > 0)
				vty_out(vty, "mac-address table max-mac-count %d %d %s", port_ge, mac_msg.rsv, VTY_NEWLINE);
		}
	}
#else

	ForeachPonId(port_id){
		clear_oltport(pbmp);		
		memset(&mac_msg, 0x00, sizeof(sw_mac_config_msg));

		phy_port = ponif_panel_to_sw(port_id);
		oltport_bit_set(phy_port, mac_msg.pbmp.pbmp);	

		rv = sw_bsp_port_mac_learn_limit_get(&mac_msg);	
		if(rv)
			continue;
		else
			if(mac_msg.rsv > 0 && mac_msg.rsv != TS_DEFAULT_MAX_MAC_COUNT)
				vty_out(vty, "mac-address table limit gpon %d %d %s", port_id, mac_msg.rsv, VTY_NEWLINE);
	}    
	ForeachGeId(port_id){
		clear_oltport(pbmp);		
		memset(&mac_msg, 0x00, sizeof(sw_mac_config_msg));

		phy_port = geif_panel_to_sw(port_id);
		oltport_bit_set(phy_port, mac_msg.pbmp.pbmp);	

		rv = sw_bsp_port_mac_learn_limit_get(&mac_msg);	
		if(rv)
			continue;
		else
			if(mac_msg.rsv > 0 && mac_msg.rsv != TS_DEFAULT_MAX_MAC_COUNT)
				vty_out(vty, "mac-address table limit ge %d %d %s", port_id, mac_msg.rsv, VTY_NEWLINE);
	}

	ForeachXGeId(port_id){
		clear_oltport(pbmp);		
		memset(&mac_msg, 0x00, sizeof(sw_mac_config_msg));

		phy_port = xgeif_panel_to_sw(port_id);
		oltport_bit_set(phy_port, mac_msg.pbmp.pbmp);	

		rv = sw_bsp_port_mac_learn_limit_get(&mac_msg);	
		if(rv)
			continue;
		else
			if(mac_msg.rsv > 0 && mac_msg.rsv != TS_DEFAULT_MAX_MAC_COUNT)
				vty_out(vty, "mac-address table limit xge %d %d %s", port_id, mac_msg.rsv, VTY_NEWLINE);
	}    

#endif    
	return CMD_SUCCESS;
	}


/*write to file for mac limit*/ 
int switch_mac_config_write(struct vty* vty)
{
	int rv = 0;
	
	vty_out(vty, "%s",VTY_NEWLINE);
	vty_out(vty, "! %s",VTY_NEWLINE);
	vty_out(vty, "![MAC configuration] %s", VTY_NEWLINE);
	vty_out(vty, "! %s",VTY_NEWLINE);

	switch_mac_limit_config_write(vty);
	switch_mac_age_config_write(vty);
	switch_mac_tbl_config_write(vty);
	switch_mac_move_config_write(vty);

	vty_out(vty, "! %s",VTY_NEWLINE);
	return CMD_SUCCESS;
}
DEFUN (vty_mac_show_running_config_all,
    vty_mac_show_running_config_all_cmd,
    "show running-config mac",
    CMD_SHOW
    CMD_RUNNING_CONFIG_PROMPT
    CMD_MAC_CONFIG_PROMPT)
{

    switch_mac_config_write(vty);

    return CMD_SUCCESS;
}
int bpdu_config_write(struct vty *vty)
{

        int rv=0;
        sw_mac_config_msg msg;

        memset(&msg, 0x00, sizeof(sw_mac_config_msg));
        vty_out(vty, "!%s", VTY_NEWLINE);
        vty_out(vty, "![Bpdu configuration]%s", VTY_NEWLINE);
        rv = bsp_bpdu_passthrough_get((void *)&msg);
        if (rv != 0) { 
                return 0;
        }

        if (msg.rsv) {
                vty_out(vty, "!%s", VTY_NEWLINE);      
                vty_out(vty, "bpdu passthrough enable%s", VTY_NEWLINE);
        } 
        vty_out(vty, "!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
}




DEFUN (vty_bpdu_passthrough_enable ,
       vty_bpdu_passthrough_enable_cmd ,
       "bpdu passthrough enable ",
       "BPDU\n"
       CMD_BPDU_CONFIGURATION_PROMPT
       "clear existing BPDU L2 entries\n"
      )
{

        int rv = CMD_SUCCESS;
        sw_mac_config_msg msg;

        memset(&msg, 0x00, sizeof(sw_mac_config_msg));
        rv = bsp_bpdu_passthrough_set((void *)&msg);
        if (rv) {
                if (rv == 1) {
                        vty_out(vty, "BPDU passthrough already enabled%s", VTY_NEWLINE);
                } else {
                        vty_out(vty, "Failed to enable BPDU passthrough %s",VTY_NEWLINE);
                }
                return CMD_SUCCESS;
        }

        vty_out(vty, "BPDU passthrough enabled%s", VTY_NEWLINE);
        return CMD_SUCCESS;
}


DEFUN (vty_no_bpdu_passthrough_enable ,
       vty_no_bpdu_passthrough_enable_cmd ,
       "bpdu passthrough disable ",
       "BPDU\n"
       CMD_BPDU_CONFIGURATION_PROMPT
       "Allow the bpdu entries\n"
      )
{

        int rv = CMD_SUCCESS;
        sw_mac_config_msg msg;

        memset(&msg, 0x00, sizeof(sw_mac_config_msg));

        rv = bsp_no_bpdu_passthrough_set((void *)&msg);
        if (rv) {
                if (rv == 1) {
                        vty_out(vty, "BPDU passthrough already disabled%s", VTY_NEWLINE);
                } else {
                        vty_out(vty, "Failed to disable BPDU passthrough %s",  VTY_NEWLINE);
                }
                return CMD_SUCCESS;
        }

        vty_out(vty, "Bpdu passthrough disabled%s", VTY_NEWLINE);


        return CMD_SUCCESS;
}


DEFUN (vty_bpdu_show_running_config_all,
       vty_bpdu_show_running_config_all_cmd,
      "show running-config bpdu",
       CMD_SHOW
       CMD_RUNNING_CONFIG_PROMPT
       "Bpdu configuration\n")
{
        bpdu_config_write(vty);
        return CMD_SUCCESS;
}



void switch_mac_vty_init(void)
{
	install_element (CONFIG_NODE, &vty_mac_flush_cmd);
	install_element (CONFIG_NODE, &vty_mac_address_flush_by_port_cmd);
	install_element (CONFIG_NODE, &vty_mac_address_flush_by_vlan_cmd);
	install_element (CONFIG_NODE, &no_vty_aging_cmd);
        install_element (CONFIG_NODE, &vty_set_age_time_disable_cmd);
        install_element (CONFIG_NODE, &vty_aging_cmd);
	install_element (CONFIG_NODE, &vty_show_aging_cmd);
	install_element (CONFIG_NODE, &vty_mac_address_table_static_cmd);
	install_element (CONFIG_NODE, &no_vty_mac_address_table_static_cmd);
	install_element (CONFIG_NODE, &vty_mac_address_black_hole_add_cmd);
	install_element (CONFIG_NODE, &no_vty_mac_address_black_hole_add_cmd);

#if 0
	//Added by AdhilReddy (Mac address temporary)
        install_element (CONFIG_NODE, &vty_aging_cmd_tmp);
	install_element (CONFIG_NODE, &vty_mac_flush_cmd_tmp);
	install_element (CONFIG_NODE, &vty_mac_address_flush_by_port_cmd_tmp);
	install_element (CONFIG_NODE, &vty_mac_address_flush_by_vlan_cmd_tmp);
	install_element (CONFIG_NODE, &vty_mac_address_black_hole_add_cmd_tmp);
	install_element (CONFIG_NODE, &vty_mac_address_table_static_cmd_tmp);
	install_element (CONFIG_NODE, &vty_mac_address_limit_cmd_tmp);
#endif

	//    install_element (CONFIG_NODE, &vty_mac_addr_table_dynamic_delete_cmd);
	install_element (CONFIG_NODE, &vty_mac_address_show_cmd);
        install_element (CONFIG_NODE, &vty_ont_mac_address_show_all_cmd);
	install_element (CONFIG_NODE, &vty_ont_mac_address_show_cmd);
	install_element (CONFIG_NODE, &vty_ont_mac_address_show_cmd_by_onu);
	install_element (CONFIG_NODE, &vty_mac_address_show_vlan_cmd);
	install_element (CONFIG_NODE, &vty_mac_address_show_port_cmd);
	install_element (CONFIG_NODE, &vty_mac_address_show_cpu_cmd);
	install_element (CONFIG_NODE, &vty_mac_address_show_mac_cmd);

	//install_element (CONFIG_NODE, &vty_mac_address_limit_enable_disable_cmd);	
	install_element (CONFIG_NODE, &vty_mac_address_limit_cmd);	
	install_element (CONFIG_NODE, &mac_move_monitor_cmd);	
	install_element (CONFIG_NODE, &mac_move_monitor_show_cmd);	
	//install_element (CONFIG_NODE, &vty_mac_address_limit_old_cmd);
	install_element (CONFIG_NODE, &vty_mac_address_limit_show_cmd);	
	install_element (CONFIG_NODE, &vty_mac_address_limit_show_all_cmd);	
	install_element (ENABLE_NODE, &vty_mac_show_running_config_all_cmd);
	install_element (CONFIG_NODE, &vty_mac_show_running_config_all_cmd);
	install_element (SYSTEM_NODE, &vty_mac_show_running_config_all_cmd); 

	//Added by Sriram@2023/4/25
	install_element (COMMON_NODE, &vty_show_aging_cmd);
	install_element (COMMON_NODE, &vty_mac_address_show_cmd);
	install_element (COMMON_NODE, &vty_mac_address_show_vlan_cmd);
	install_element (COMMON_NODE, &vty_mac_address_show_port_cmd);
	install_element (COMMON_NODE, &vty_mac_address_show_cpu_cmd);
	install_element (COMMON_NODE, &vty_mac_address_show_mac_cmd);
	install_element (COMMON_NODE, &vty_mac_address_limit_show_cmd);
	install_element (COMMON_NODE, &vty_mac_address_limit_show_all_cmd);
	install_element (COMMON_NODE, &vty_mac_show_running_config_all_cmd);
        install_element (CONFIG_NODE, &vty_no_bpdu_passthrough_enable_cmd);
        install_element (CONFIG_NODE, &vty_bpdu_passthrough_enable_cmd);
        install_element (CONFIG_NODE, &vty_bpdu_show_running_config_all_cmd);     
}





