/*
 * FileName:         -switch_vlan_vty.c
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
#include <ipc_global.h>
#include <cmd_help.h>
#include <switch_err.h>
#include <port_parse.h>
#include <app_global.h>
#include <product.h>
#include <switch_cmd.h>
#include <switch_err.h>
#include <vty_switch_err.h>
#include <sw_vlan.h>
#include <switch.h>
#include <stdlib.h>
static char *g_vlan_mode[] = {"none", "hybrid"};

DEFUN (
     vty_interface_vlan,
     vty_interface_vlan_cmd,
     "interface vlan "CMD_V_VLAN_ID,
     CMD_INTERFACE_STR
     CMD_VLAN_INF
     CMD_VLAN_ID_STR)
{
    int rv = 0;
    vlan_t vlan_id = 0;

    vlan_id = atoi(argv[0]);
    rv = sw_bsp_create_vlan(vlan_id);
    SW_VTY_CHECK_VLAN_RV(rv,vlan_id,0);

    vty->node = VLAN_NODE;
    vty->env.vlan_id_s = vlan_id;
    vty->env.vlan_id_e = vlan_id;
    
    return CMD_SUCCESS;
}



DEFUN (
     vty_interface_multi_vlan,
     vty_interface_multi_vlan_cmd,
     "interface vlan "CMD_V_VLAN_ID" "CMD_V_VLAN_ID,
     CMD_INTERFACE_STR
     CMD_VLAN_INF
     CMD_VLAN_ID_STR
     CMD_VLAN_ID_STR)
{
	int rv = 0;
	vlan_t vlan_id_s = 0,vlan_id_e = 0;

	vlan_id_s = atoi(argv[0]);
	vlan_id_e = atoi(argv[1]);
	if(vlan_id_s > atoi(argv[1])){
		vty_out(vty, "  Error, VLAN start shuld be smaller than end. %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
    
	rv = sw_bsp_create_multi_vlan(vlan_id_s, vlan_id_e);
	SW_VTY_CHECK_VLAN_RV(rv,vlan_id_s,vlan_id_e);

	vty->node = VLAN_MULTI_NODE;
	vty->env.vlan_id_s = vlan_id_s;
	vty->env.vlan_id_e = vlan_id_e;

	return CMD_SUCCESS;
}


DEFUN (
		vty_vlan_add_port,
		vty_vlan_add_port_cmd,
		"port "CMD_PORT_LIST_INTF_STR" (tagged|untagged)",
		CMD_PORT_CONFIG
		CMD_PON_PORT
		CMD_PON_PORT_LIST
		CMD_GE_PORT
		CMD_GE_PORT_LIST
#ifdef XGE_SUPPORT
		CMD_XGE_PORT
		CMD_XGE_PORT_LIST
#endif
		//CMD_PORT_CONF_ALL
		CMD_VLAN_TAGGED
		CMD_VLAN_UNTAGGED
		)
{
    int rv = 0, i = 0,max_port;
    oltport pbmp, tagged_pbmp, untagged_pbmp;
    uint32 phy_port = 0;
    vlan_t vlan_id_s = 0, vlan_id_e = 0;
    int vlan_mode = 0;
    vlan_msg vlan_infor;
#if defined(PON_4_SUPPORT)
    max_port = SYS_PORT_MAX_FOR_4PORT_ALIGN_WITH_8PORT;
#else
    max_port = SYS_PORT_MAX;
#endif
    int portArray[max_port];

    clear_oltport(pbmp);
    clear_oltport(tagged_pbmp);
    clear_oltport(untagged_pbmp);

    if(vty->env.vlan_id_e == vty->env.vlan_id_s){
        vlan_id_e = vlan_id_s = vty->env.vlan_id_s;
    }else{
        vlan_id_s = vty->env.vlan_id_s;
        vlan_id_e = vty->env.vlan_id_e;
    }
    if(!strcmp(argv[0], "gpon")){
#if 0
	print_debug("Value of argv[1]: %s\n", argv[1]);
	char *command = malloc(strlen(argv[1]) + 1);
	strcpy(command, argv[1]);
#endif
        rv = parse_pon_port_list(argv[1], &pbmp);
        CHECK_PORT_LIST_RT(rv);

#if 0
	parse_port_command(command, portArray, max_port);
	print_debug(" before for loop %s \r\n", portArray);
	memset(vlan_infor.port_data_for_knet_filter, 0, sizeof(vlan_infor.port_data_for_knet_filter));
	int i;
	for(i=0 ;i <= max_port; i++)
	{
		if(portArray[i] != 0)
		{
			char temp[20];
			sprintf(temp, "%d,", portArray[i]);
			print_debug("temp value %s\r\n",temp);
			strcat(vlan_infor.port_data_for_knet_filter, temp);
		}
	}
    free(command);
#endif

    }else if(!strcmp(argv[0], "ge")){
#if 0
	print_debug("Value of argv[1]: %s\n", argv[1]);
	char *command = malloc(strlen(argv[1]) + 1);
	strcpy(command, argv[1]);
#endif
        rv = parse_ge_port_list(argv[1], &pbmp);
        CHECK_PORT_LIST_RT(rv);
#if 0
	parse_port_command(command, portArray, max_port);
	print_debug(" before for loop %s \r\n", portArray);
	memset(vlan_infor.port_data_for_knet_filter, 0, sizeof(vlan_infor.port_data_for_knet_filter));
	int i;
	for(i=0 ;i <= max_port; i++)
	{
		if(portArray[i] != 0)
		{
			char temp[20];
			#if defined (PON_4_SUPPORT) || defined (GPON_4_SUPPORT)
                                sprintf(temp, "%d,", portArray[i]+SYS_PON_PORT_HW_NUM_MAX);
                                print_debug("temp value %s\r\n",temp);
                        #else
                                sprintf(temp, "%d,", portArray[i]+SYS_PON_PORT_MAX);
                                print_debug("temp value %s\r\n",temp);
                        #endif
			strcat(vlan_infor.port_data_for_knet_filter, temp);
		}
	}
    free(command);
#endif
    }else if(!strcmp(argv[0], "xge")){
#if 0
	print_debug("Value of argv[1]: %s\n", argv[1]);
	char *command = malloc(strlen(argv[1]) + 1);
	strcpy(command, argv[1]);
#endif
        rv = parse_xge_port_list(argv[1], &pbmp);
        CHECK_PORT_LIST_RT(rv);
#if 0
	parse_port_command(command, portArray, max_port);
	print_debug(" before for loop %s \r\n", portArray);
	memset(vlan_infor.port_data_for_knet_filter, 0, sizeof(vlan_infor.port_data_for_knet_filter));
	int i;
	for(i=0 ;i <= max_port; i++)
	{
		if(portArray[i] != 0)
		{
			char temp[20];
			#if defined (PON_4_SUPPORT) || defined (GPON_4_SUPPORT)
                        	sprintf(temp, "%d,", portArray[i]+SYS_PON_PORT_HW_NUM_MAX+SYS_GE_PORT_MAX);
                        	print_debug("temp value %s\r\n",temp);
                        #else
                        	sprintf(temp, "%d,", portArray[i]+SYS_PON_PORT_MAX+SYS_GE_PORT_MAX);
                        	print_debug("temp value %s\r\n",temp);
                        #endif
			strcat(vlan_infor.port_data_for_knet_filter, temp);
		}
	}
    free(command);
#endif
    }else		
	    return CMD_SUCCESS;

    if(!strcmp(argv[2], "tagged")){
        vlan_mode = VLAN_PORT_MODE_TAGGED;
		//tagged_pbmp.pbmp[0] = pbmp.pbmp[0];
		//tagged_pbmp.pbmp[1] = pbmp.pbmp[1];
		memcpy(&tagged_pbmp.pbmp, &pbmp.pbmp, sizeof(pbmp.pbmp));
    }else{
        vlan_mode = VLAN_PORT_MODE_UNTAGGED;
		//tagged_pbmp.pbmp[0] = pbmp.pbmp[0];
		//tagged_pbmp.pbmp[1] = pbmp.pbmp[1];
		memcpy(&untagged_pbmp.pbmp, &pbmp.pbmp, sizeof(pbmp.pbmp));
    }
	PRINT_LOG(PRINT_VAL, "pbmp=0x%x%x", pbmp.pbmp[1], pbmp.pbmp[0]);
	PRINT_LOG(PRINT_VAL, "tagged_pbmp=0x%x%x", tagged_pbmp.pbmp[1], tagged_pbmp.pbmp[0]);
	PRINT_LOG(PRINT_VAL, "pbmp=0x%x%x", pbmp.pbmp[1], pbmp.pbmp[0]);
	PRINT_LOG(PRINT_VAL, "untagged_pbmp=0x%x%x", untagged_pbmp.pbmp[1], tagged_pbmp.pbmp[0]);
	//print_debug("vty char array port value %s \r\n",vlan_infor.port_data_for_knet_filter); 
    rv = sw_bsp_vlan_add_port(vlan_id_s, vlan_id_e, vlan_mode, pbmp);
    SW_VTY_CHECK_VLAN_RV(rv, vlan_id_s, vlan_id_e);
    return CMD_SUCCESS;
}

DEFUN(vty_vlan_no_descr,
        vty_vlan_no_descr_cmd,
        "no description",
        CMD_NO_PROMPT
        "VLAN Description\n")
{
    int rv = 0;
    vlan_t vlan_id_s = 0, vlan_id_e = 0;
    const char *descr = NULL;

    if (vty->env.vlan_id_e == vty->env.vlan_id_s) {
        vlan_id_s = vlan_id_e = vty->env.vlan_id_s;
    } else {
        vlan_id_s = vty->env.vlan_id_s;
        vlan_id_e = vty->env.vlan_id_e;
    }

    rv = sw_bsp_vlan_add_description(vlan_id_s, vlan_id_e, descr);
    if(rv)
    {
        vty_out(vty, "VLAN Description Remove Failed [rv=%d]%s", rv,VTY_NEWLINE);
    }

    return CMD_SUCCESS;
}

DEFUN(vty_vlan_add_descr,
	vty_vlan_add_descr_cmd,
	"description STRING<1-64>",
	"vlan description\n"
	"Max 64 characters\n")
{
    int rv = 0;
    vlan_t vlan_id_s = 0, vlan_id_e = 0;
    const char *descr = NULL;

    if (vty->env.vlan_id_e == vty->env.vlan_id_s) {
        vlan_id_s = vlan_id_e = vty->env.vlan_id_s;
    } else {
        vlan_id_s = vty->env.vlan_id_s;
        vlan_id_e = vty->env.vlan_id_e;
    }

    descr = argv[0];

    /* Validate length (max 64 chars) */
    if (strlen(descr) > VLAN_DESCR_MAX) {
        vty_out(vty, "VLAN Description Length error%s", VTY_NEWLINE);
        return CMD_WARNING;
    }

    rv = sw_bsp_vlan_add_description(vlan_id_s, vlan_id_e, descr);
    if(rv)
    {
	vty_out(vty, "VLAN Description Add Failed [rv=%d]%s", rv,VTY_NEWLINE);
    }

    return CMD_SUCCESS;
}

DEFUN(vty_vlan_mcastflood_set,
	vty_vlan_mcastflood_set_cmd,
	"mcastflood (enable|disable)",
	CMD_MCASTFLOOD_PROMPT
	CMD_ENABLE_PROMPT
	CMD_DISABLE_PROMPT)
{
    int rv = 0;
    vlan_msg vlan_info = {0};
    vlan_t vlan_id_s = 0, vlan_id_e = 0;

    if(vty->env.vlan_id_e == vty->env.vlan_id_s){
        vlan_id_e = vlan_id_s = vty->env.vlan_id_s;
    }else{
        vlan_id_s = vty->env.vlan_id_s;
        vlan_id_e = vty->env.vlan_id_e;
    }

    if(!strcmp(argv[0], "enable"))
        vlan_info.vlan_mode = MCASTFLOOD_ENABLE;
    else
        vlan_info.vlan_mode = MCASTFLOOD_DISABLE;

    vlan_info.vlan_id_s = vlan_id_s;
    vlan_info.vlan_id_e = vlan_id_e;

    rv = sw_bsp_vlan_mcastflood_set(&vlan_info);
    if(rv != 0)
    {
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv,VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}


DEFUN (
     vty_vlan_priority,
     vty_vlan_priority_cmd,
     "priority <0-7>",
     "priority configuration\n"
     "priority\n")
{
    return CMD_SUCCESS;
}


DEFUN (
     vty_no_vlan_all,
     vty_no_interface_vlan_all_cmd,
     "no interface vlan all",
     CMD_NO_STR
     CMD_VLAN_CONFIG
     CMD_ALL_CONFIG
     CMD_VLAN_ID_STR)
{
    int vid_s = SW_VLAN_ID_MIN + 1;
    int vid_e = SW_VLAN_ID_MAX;
    int rv = 0;
    int vid = 0;
    blocked_vlans_t *blk = NULL; 
    int shmid;
    PRINT_LOG(PRINT_VAL, "vid_s=%d vlan_id_e=%d", vid_s, vid_e);
    /*VLAN 1 can't be destroy*/
    blk = get_share_memory(&shmid, KEY_GET_BLOCKED_VLANS, sizeof(*blk));
    rv = sw_bsp_no_vlan_range(vid_s, vid_e);
    if (blk && blk->count > 0) {
	    vty_out(vty, "Blocked VLANs due to IP assignment: ");
	    for ( vid = 0; vid < blk->count; vid++) {
		    vty_out(vty, "%d%s", blk->vlans[vid],
                (vid == blk->count - 1) ? "" : ", ");
	    }
	vty_out(vty, "%s",VTY_NEWLINE);
    }
    if(blk){
    share_memory_remove(blk);
    share_memory_delete(shmid);    
    }
    if(rv){
	    //      vty_out(vty, "  Error, VLAN destroy failed.(%d) %s", rv, VTY_NEWLINE);
	    SW_VTY_CHECK_VLAN_RV(rv, vid_s, vid_e);
    }

    return CMD_SUCCESS;
}

DEFUN (
     vty_no_vlan_range,
     vty_no_interface_vlan_range_cmd,
     "no interface vlan "CMD_V_VLAN_ID" ["CMD_V_VLAN_ID"]",
     CMD_NO_STR
     CMD_VLAN_CONFIG
     CMD_VLAN_ID_STR
     CMD_VLAN_ID_STR)
{
    int vid_s = 0;
    int vid_e = 0;
    int rv = 0;
    int vid = 0;
    blocked_vlans_t *blk = NULL; 
    int shmid;

    /*VLAN 1 can't be destroy*/
    if(atoi(argv[0]) == 1){
	    vty_out(vty, "  Error, VLAN(1) can't be destroy!%s", VTY_NEWLINE);		
	    return CMD_SUCCESS;
    }


    if(argc == 1){
	    vid_s = atoi(argv[0]);
	    rv = sw_bsp_no_vlan_single(vid_s);
    }else{
	    vid_s = atoi(argv[0]);
	    vid_e = atoi(argv[1]);
	    if(vid_s == vid_e)
		    rv = sw_bsp_no_vlan_single(vid_s);
	    else if(vid_s < vid_e){        
		    blk = get_share_memory(&shmid, KEY_GET_BLOCKED_VLANS, sizeof(*blk));
		    rv = sw_bsp_no_vlan_range(vid_s, vid_e);
	    }else{
		    vty_out(vty, "  Error, VLAN destroy failed.(%d) %s", rv, VTY_NEWLINE);
	    }
	    if (blk && blk->count > 0) {
		    vty_out(vty, "Blocked VLANs due to IP assignment: ");
		    for ( vid = 0; vid < blk->count; vid++) {
			    vty_out(vty, "%d%s", blk->vlans[vid],
                (vid == blk->count - 1) ? "" : ", ");
		    }
		    share_memory_remove(blk);
		    share_memory_delete(shmid);
	    }
	vty_out(vty, "%s",VTY_NEWLINE);

    }
    SW_VTY_CHECK_VLAN_RV(rv, vid_s, vid_e);

    return CMD_SUCCESS;
}

DEFUN (
		vty_no_vlan_port,
		vty_no_vlan_port_cmd,
		"no port "CMD_PORT_LIST_INTF_STR,
		CMD_NO_STR
		CMD_VLAN_CONFIG
		CMD_PORT_CONFIG
		CMD_PON_PORT
		CMD_PON_PORT_LIST
		CMD_GE_PORT
		CMD_GE_PORT_LIST
#ifdef XGE_SUPPORT
		CMD_XGE_PORT
		CMD_XGE_PORT_LIST
#endif
		)
{
    vlan_t vlan_id_s = 0, vlan_id_e = 0;
    int rv = 0,max_port;
    oltport pbmp;
    vlan_msg vlan_infor;
#if defined(PON_4_SUPPORT)
    max_port = SYS_PORT_MAX_FOR_4PORT_ALIGN_WITH_8PORT;
#else
    max_port = SYS_PORT_MAX;
#endif
    int portArray[max_port];

    clear_oltport(pbmp);
    
    vlan_id_s = vty->env.vlan_id_s;
    vlan_id_e = vty->env.vlan_id_e;
#if 0
    vlan_infor.web_vlan_port_delete_flag = 0;
    vty_out(vty, " port removing cli command %s ", VTY_NEWLINE);
#endif

    if(!strcmp(argv[0], "gpon")){
#if 0
	print_debug("Value of argv[1]: %s\n", argv[1]);
	char *command = malloc(strlen(argv[1]) + 1);
	strcpy(command, argv[1]);
#endif
        rv = parse_pon_port_list(argv[1], &pbmp);
        CHECK_PORT_LIST_RT(rv);
#if 0
	parse_port_command(command, portArray, max_port);
        print_debug(" before for loop %s \r\n", portArray);
        memset(vlan_infor.port_data_for_knet_filter, 0, sizeof(vlan_infor.port_data_for_knet_filter));
        int i;
        for(i=0 ;i <= max_port; i++)
        {
                if(portArray[i] != 0)
                {
                        char temp[20];
                        sprintf(temp, "%d,", portArray[i]);
                        print_debug("temp value %s\r\n",temp);
                        strcat(vlan_infor.port_data_for_knet_filter, temp);
                }
        }
    free(command);
#endif
    }else if(!strcmp(argv[0], "ge")){
#if 0
	print_debug("Value of argv[1]: %s\n", argv[1]);
	char *command = malloc(strlen(argv[1]) + 1);
	strcpy(command, argv[1]);
#endif
        rv = parse_ge_port_list(argv[1], &pbmp);
        CHECK_PORT_LIST_RT(rv);
#if 0
	parse_port_command(command, portArray, max_port);
        print_debug(" before for loop %s \r\n", portArray);
        memset(vlan_infor.port_data_for_knet_filter, 0, sizeof(vlan_infor.port_data_for_knet_filter));
        int i;
        for(i=0 ;i <= max_port; i++)
        {
                if(portArray[i] != 0)
                {
                        char temp[20];
			 #if defined (PON_4_SUPPORT) || defined (GPON_4_SUPPORT)
                                sprintf(temp, "%d,", portArray[i]+SYS_PON_PORT_HW_NUM_MAX);
                                print_debug("temp value %s\r\n",temp);
                        #else
                                sprintf(temp, "%d,", portArray[i]+SYS_PON_PORT_MAX);
                                print_debug("temp value %s\r\n",temp);
                        #endif
                        strcat(vlan_infor.port_data_for_knet_filter, temp);
                }
        }
    free(command);
#endif
    }else if(!strcmp(argv[0], "xge")){
#if 0
	print_debug("Value of argv[1]: %s\n", argv[1]);
	char *command = malloc(strlen(argv[1]) + 1);
	strcpy(command, argv[1]);
#endif
        rv = parse_xge_port_list(argv[1], &pbmp);
        CHECK_PORT_LIST_RT(rv);
#if 0
	parse_port_command(command, portArray, max_port);
        print_debug(" before for loop %s \r\n", portArray);
        memset(vlan_infor.port_data_for_knet_filter, 0, sizeof(vlan_infor.port_data_for_knet_filter));
        int i;
        for(i=0 ;i <= max_port; i++)
        {
                if(portArray[i] != 0)
                {
                        char temp[20];
			#if defined (PON_4_SUPPORT) || defined (GPON_4_SUPPORT)
                        sprintf(temp, "%d,", portArray[i]+SYS_PON_PORT_HW_NUM_MAX+SYS_GE_PORT_MAX);
                        print_debug("temp value %s\r\n",temp);
                        #else
                        sprintf(temp, "%d,", portArray[i]+SYS_PON_PORT_MAX+SYS_GE_PORT_MAX);
                        print_debug("temp value %s\r\n",temp);
                        #endif
                        strcat(vlan_infor.port_data_for_knet_filter, temp);
                }
        }
    free(command);
   
print_debug("vty char array port value %s \r\n",vlan_infor.port_data_for_knet_filter); 
#endif
    }
    rv = sw_bsp_no_vlan_port(vlan_id_s, vlan_id_e, pbmp);
    SW_VTY_CHECK_VLAN_RV(rv, vlan_id_s, vlan_id_e);  
    
    return CMD_SUCCESS;
}

int vty_show_vlan(struct vty *vty, int vid_s, int vid_e)
{
    int vid = 0;
    int shmid;
    void *shm = NULL;
    vlan_table *vlan = NULL;
    u8_t t_buf[256];
    u8_t *s_buf = NULL, *new_l = NULL;
    int rv = 0;
        
    vty_print_separator(vty);
    vty_out(vty, " %s %16s %s %s", "Attribute", ":","Ports", VTY_NEWLINE);
	
    vty_print_separator(vty);
    vlan = (vlan_table *)get_share_memory(&shmid, (key_t)KEY_GET_VLAN_ALL, SW_VLAN_ID_MAX*sizeof(vlan_table));
    rv = sw_bsp_get_vlan_all();
	if(rv){
        share_memory_remove(vlan);
        share_memory_delete(shmid);
		return CMD_SUCCESS;
    }
    //vlan range is indexed from 0 - 4093 so reducing the value by 1 in loop
    for(vid=vid_s-1; vid < vid_e; vid++){
        if(vlan[vid].state != TRUE)
            continue;
        vty_print_item(vty, "VLAN ID",":", NULL, vlan[vid].vlan_id);

    	if (vlan[vid].description[0] != '\0')
            vty_print_item(vty, "Description", ":", vlan[vid].description, 0);
    	else
            vty_print_item(vty, "Description", ":", "--", 0);

        memset(&t_buf, 0x00, sizeof(t_buf));
        s_buf = (u8_t *)format_panel_tagport(t_buf, vlan[vid].tagged_pbmp, vlan[vid].untagged_pbmp);
        if(new_l = strstr(s_buf, "\n")){
            *new_l = '\0';
            vty_print_item(vty, "Tagged Ports",":", NULL!=s_buf?s_buf:"--", 0);
            new_l++;
            if(*new_l){
                vty_print_item(vty, " "," ", new_l, 0);
            }
        }else{
            vty_print_item(vty, "Tagged Ports",":", NULL!=s_buf?s_buf:"--", 0);
        }
        memset(&t_buf, 0x00, sizeof(t_buf));
        s_buf = (u8_t *)format_panel_untagport(t_buf, vlan[vid].tagged_pbmp, vlan[vid].untagged_pbmp);
        if(new_l = strstr(s_buf, "\n")){
            *new_l = '\0';
            vty_print_item(vty, "Untagged Ports",":", NULL!=s_buf?s_buf:"--", 0);
            new_l++;
            if(*new_l){
                vty_print_item(vty, " "," ", new_l, 0);
            }
        }else{
            vty_print_item(vty, "Untagged Ports",":", NULL!=s_buf?s_buf:"--", 0);
        }  
    }
    vty_print_separator(vty);

    share_memory_remove(vlan);
    share_memory_delete(shmid);
    return RT_OK;
}

//Add by sammy@2018/11/7
int vty_show_vlan_by_port_id(struct vty *vty, int vid_s, int vid_e,char *port_tpye,char *port_id)
{
    int vid = 0;
    int shmid;
    void *shm = NULL;
    vlan_table *vlan = NULL;
    u8_t t_buf[256];
    u8_t *s_buf = NULL, *new_l = NULL;
    int rv = 0 ,i;
    u8_t port_buf[8]={'\0'};
    int flag =0;
    
    
    if(NULL == vty || NULL == port_tpye || NULL ==port_id){
        vty_out(vty, " Error: Get vlan fail! %s",VTY_NEWLINE);
        return CMD_SUCCESS;

    }
	
    memcpy(port_buf,port_tpye,strlen(port_tpye)); 
    strcat(port_buf,port_id);
    vty_print_separator(vty);
    vty_out(vty, " %s     %10s %s%s %s", "Port", ":",port_tpye,port_id, VTY_NEWLINE);
    vty_print_separator(vty);
    vlan = (vlan_table *)get_share_memory(&shmid, (key_t)KEY_GET_VLAN_ALL, SW_VLAN_ID_MAX*sizeof(vlan_table));
    rv = sw_bsp_get_vlan_all();
    if(rv){
        share_memory_remove(vlan);
        share_memory_delete(shmid);
        return CMD_SUCCESS;
    }
    
    vty_out(vty, " %s   %s", "Tagged", VTY_NEWLINE);
    vty_out(vty, " %s  %10s ", "VLAN ID", ":");
    for(vid=vid_s-1,i=0; vid < vid_e; vid++){
      
        if(vlan[vid].state != TRUE)
            continue;

        memset(&t_buf, 0x00, sizeof(t_buf));
        s_buf = (u8_t *)format_panel_tagport(t_buf, vlan[vid].tagged_pbmp, vlan[vid].untagged_pbmp);
       
        if(strstr(s_buf, port_buf)){  
           if(flag){
            vty_out(vty, ", %d",vlan[vid].vlan_id);
           }
           else{
             vty_out(vty, "%d",vlan[vid].vlan_id);
             flag=1;
           }
            i++;
            if(i>10){
                i = 0;   
                vty_out(vty, " %s%20s ", VTY_NEWLINE,"");
            }
            
        } 
    }
    vty_out(vty, "%s" ,VTY_NEWLINE);

    flag=0;
    vty_out(vty, " %s %s", "Untagged" ,VTY_NEWLINE);
    vty_out(vty, " %s  %10s ", "VLAN ID", ":");
                
    for(vid=vid_s-1; vid < vid_e; vid++){
    
       if(vlan[vid].state != TRUE)
            continue;

        memset(&t_buf, 0x00, sizeof(t_buf));
        s_buf = (u8_t *)format_panel_untagport(t_buf, vlan[vid].tagged_pbmp, vlan[vid].untagged_pbmp);
        if(strstr(s_buf, port_buf)){  
           if(flag){    
            vty_out(vty, ", %d",vlan[vid].vlan_id);
            }
            else{
            vty_out(vty, "%d",vlan[vid].vlan_id);
            flag=1;
            }
            i++;
            if(i>10){
                i = 0;   
                vty_out(vty, " %s%20s ", VTY_NEWLINE,"");
            }
            
        } 
    }
    
   vty_out(vty, "%s",VTY_NEWLINE);

    
    vty_print_separator(vty);

    share_memory_remove(vlan);
    share_memory_delete(shmid);
    return RT_OK;
}



int vty_show_vlan_single(struct vty *vty, int vid)
{
    int rv = 0;
    vlan_msg vlan_info;
    u8_t t_buf[256];
    u8_t *s_buf = NULL, *new_l = NULL;
    
    memset(&vlan_info, 0x00, sizeof(vlan_msg));
    
    rv = sw_bsp_get_vlan_info(vid, &vlan_info);
    SW_VTY_CHECK_VLAN_RV(rv, vid, 0);
    
    vty_print_separator(vty);
    vty_print_item(vty, "Attribute"," ", "Value", 0);
    vty_print_separator(vty);
    vty_print_item(vty, "VLAN ID",":", NULL, vlan_info.vlan_id_s);

    if (vlan_info.description[0] != '\0')
        vty_print_item(vty, "Description", ":", vlan_info.description, 0);
    else
        vty_print_item(vty, "Description", ":", "--", 0);

    memset(&t_buf, 0x00, sizeof(t_buf));
    s_buf = (u8_t *)format_panel_tagport(t_buf, vlan_info.tagged_pbmp, vlan_info.untagged_pbmp);
    if(new_l = strstr(s_buf, "\n")){
        *new_l = '\0';
        vty_print_item(vty, "Tagged Ports",":", NULL!=s_buf?s_buf:"--", 0);
        new_l++;
        if(*new_l){
            vty_print_item(vty, " "," ", new_l, 0);
        }
    }else{
        vty_print_item(vty, "Tagged Ports",":", NULL!=s_buf?s_buf:"--", 0);
    }
    memset(&t_buf, 0x00, sizeof(t_buf));
    s_buf = (u8_t *)format_panel_untagport(t_buf, vlan_info.tagged_pbmp, vlan_info.untagged_pbmp);    
    //vty_out(vty, "s_buf %s", s_buf, VTY_NEWLINE);
    //vty_out(vty, "tagged_pbmp=0x%x%x %s", vlan_info.tagged_pbmp.pbmp[1], vlan_info.tagged_pbmp.pbmp[0], VTY_NEWLINE);
    //vty_out(vty, "untagged_pbmp=0x%x%x %s", vlan_info.untagged_pbmp.pbmp[1], vlan_info.untagged_pbmp.pbmp[0], VTY_NEWLINE);
    if(new_l = strstr(s_buf, "\n")){
        *new_l = '\0';
        vty_print_item(vty, "Untagged Ports",":", NULL!=s_buf?s_buf:"--", 0);
        new_l++;
        if(*new_l){
            vty_print_item(vty, " "," ", new_l, 0);
        }
    }else{
        vty_print_item(vty, "Untagged Ports",":", NULL!=s_buf?s_buf:"--", 0);
    }  
    vty_print_separator(vty);    
    return RT_OK;
}

DEFUN (
     vty_show_vlan_all,
     vty_show_vlan_all_cmd,
     "show vlan all",
     SHOW_STR
     CMD_VLAN_CONFIG
     CMD_ALL_CONFIG)
{
    int vid_s = SW_VLAN_ID_MIN;
    int vid_e = SW_VLAN_ID_MAX;
    int rv = 0;
    
    rv = vty_show_vlan(vty, vid_s, vid_e);
    
    return CMD_SUCCESS;
}
     
#ifdef XGE_SUPPORT
DEFUN (
     vty_show_vlan_by_port,
     vty_show_vlan_by_port_cmd,
     "show vlan "CMD_PORT_ID_INTF_STR,
     SHOW_STR
     CMD_VLAN_CONFIG
     CMD_GPON_INF
     CMD_GPON_PORT_ID
     CMD_GE_INF
     CMD_GE_PORT_ID
     CMD_XGE_INF
#ifdef XGE_SUPPORT
     CMD_XGE_PORT_ID
#endif
     )
{
    int vid_s = SW_VLAN_ID_MIN;
    int vid_e = SW_VLAN_ID_MAX;
    int rv = 0;
    char *buf = NULL,*buf1=NULL;

    if(!strcmp(argv[0],"gpon")){
        buf = "PON";
    }else if(!strcmp(argv[0],"ge")){
        buf = "GE";
    }else{
        buf = "XGE";
    }
    
    if(10<=atoi(argv[1])){
        rv = vty_show_vlan_by_port_id(vty, vid_s, vid_e,buf,argv[1]);
    }else{

        if(!strcmp(argv[1],"1")){
            buf1 = "01";
        }else if(!strcmp(argv[1],"2")){
            buf1 = "02";
        }
        else if(!strcmp(argv[1],"3")){
            buf1 = "03";
        }
        else if(!strcmp(argv[1],"4")){
            buf1 = "04";
        }
        else if(!strcmp(argv[1],"5")){
            buf1 = "05";
        }
        else if(!strcmp(argv[1],"6")){
            buf1 = "06";
        }
        else if(!strcmp(argv[1],"7")){
            buf1 = "07";
        }
        else if(!strcmp(argv[1],"8")){
            buf1 = "08";
        }
        else if(!strcmp(argv[1],"9")){
            buf1 = "09";
        }
        else{
            vty_out(vty, " Error: Get vlan fail! %s",VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        
        rv = vty_show_vlan_by_port_id(vty, vid_s, vid_e,buf,buf1);
        
    }
    
    
    
    return CMD_SUCCESS;
}
    
DEFUN(
        show_vty_port_vlan_config,
        show_vty_port_vlan_config_cmd,
        "show port vlan",
        CMD_SHOW
        "Port VLAN configuration.\n"
        CMD_VLAN_CONFIG)
{
    int vid_s = SW_VLAN_ID_MIN;
    int vid_e = SW_VLAN_ID_MAX;
    int rv = 0;
    char *buf = NULL;
    char port_id_str[3] = {'\0'}; 
    int port_id = 0;

    if (GPON_OLT_NODE == vty->node || GPON_MULTI_NODE == vty->node) {
        buf = "PON";
        port_id = vty->env.pon_port_id;
    } else if (GE_NODE == vty->node|| GE_MULTI_NODE == vty->node) {
        buf = "GE";
        port_id = vty->env.ge_port_id;
    } else if (XGE_NODE == vty->node || XGE_MULTI_NODE == vty->node) {
        buf = "XGE";
        port_id = vty->env.xge_port_id;
    } else {
        vty_out(vty, "Error: Invalid%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    if (port_id >= 10) {
        snprintf(port_id_str, sizeof(port_id_str), "%d", port_id); 
    } else if (port_id >= 1 && port_id <= 9) {
        snprintf(port_id_str, sizeof(port_id_str), "0%d", port_id); 
    } else {
         SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out(vty, "Error: Invalid port ID %s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    rv = vty_show_vlan_by_port_id(vty, vid_s, vid_e, buf, port_id_str);
    return CMD_SUCCESS;
}
#else


DEFUN (
     vty_show_vlan_by_port,
     vty_show_vlan_by_port_cmd,
     "show vlan (gpon "CMD_PON_PORT_STR"|ge "CMD_GE_PORT_STR")",
     SHOW_STR
     CMD_VLAN_CONFIG
     CMD_GPON_INF
     CMD_GPON_PORT_ID
     CMD_GE_INF
     CMD_GE_PORT_ID)
{
    int vid_s = SW_VLAN_ID_MIN;
    int vid_e = SW_VLAN_ID_MAX;
    int rv = 0;
    char *buf = NULL,*buf1=NULL;

    if(!strcmp(argv[0],"gpon")){
        buf = "PON";
    }else {
        buf = "GE";
    }
    
    if(10<=atoi(argv[1])){
        rv = vty_show_vlan_by_port_id(vty, vid_s, vid_e,buf,argv[1]);
    }else{

        if(!strcmp(argv[1],"1")){
            buf1 = "01";
        }else if(!strcmp(argv[1],"2")){
            buf1 = "02";
        }
        else if(!strcmp(argv[1],"3")){
            buf1 = "03";
        }
        else if(!strcmp(argv[1],"4")){
            buf1 = "04";
        }
        else if(!strcmp(argv[1],"5")){
            buf1 = "05";
        }
        else if(!strcmp(argv[1],"6")){
            buf1 = "06";
        }
        else if(!strcmp(argv[1],"7")){
            buf1 = "07";
        }
        else if(!strcmp(argv[1],"8")){
            buf1 = "08";
        }
        else if(!strcmp(argv[1],"9")){
            buf1 = "09";
        }
        else{
            vty_out(vty, " Error: Get vlan fail! %s",VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        
        rv = vty_show_vlan_by_port_id(vty, vid_s, vid_e,buf,buf1);
        
    }
    
    
    
    return CMD_SUCCESS;
}

DEFUN (
        show_vty_port_vlan_config,
        show_vty_port_vlan_config_cmd,
        "show port vlan",
        CMD_SHOW
        "Port VLAN configuration.\n"
        CMD_VLAN_CONFIG)
{
    int vid_s = SW_VLAN_ID_MIN; 
    int vid_e = SW_VLAN_ID_MAX; 
    int rv = 0;                 
    char *buf = NULL;           
    char port_id_str[3] = {'\0'};     
    int port_id = 0;

    if (GPON_OLT_NODE == vty->node || GPON_MULTI_NODE == vty->node) {
        buf = "PON";
        port_id = vty->env.pon_port_id;
    } else if (GE_NODE == vty->node || GE_MULTI_NODE == vty->node ) {
        buf = "GE";
        port_id = vty->env.ge_port_id;
    } else {
        vty_out(vty, "Error: Invalid%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    if (port_id >= 10) {
        snprintf(port_id_str, sizeof(port_id_str), "%d", port_id);
    } else if (port_id >= 1 && port_id <= 9) {
        snprintf(port_id_str, sizeof(port_id_str), "0%d", port_id);
    } else {
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out(vty, "Error: Invalid port ID %s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    rv = vty_show_vlan_by_port_id(vty, vid_s, vid_e, buf, port_id_str);
    return CMD_SUCCESS;
}

#endif

DEFUN (
        show_vty_port_vlan_config_range,
        show_vty_port_vlan_config_range_cmd,
        "show port vlan",
        CMD_SHOW
        "Port VLAN configuration.\n"
        CMD_VLAN_CONFIG)

{
          int i =0;
          if(GPON_MULTI_NODE == vty->node){
          for(i = vty->env.pon_id_s; i <= vty->env.pon_id_e; i++){
              vty->env.pon_port_id = i;
             show_vty_port_vlan_config(self, vty, argc, argv);
           }
        }
          else if(GE_MULTI_NODE == vty->node){
            for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){
              vty->env.ge_port_id = i;
                show_vty_port_vlan_config(self, vty, argc, argv);
           }
        }
#ifdef XGE_SUPPORT
        else if(XGE_MULTI_NODE == vty->node){
         for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){
              vty->env.xge_port_id = i;
             show_vty_port_vlan_config(self, vty, argc, argv);
           }
        }
#endif
           return CMD_SUCCESS;
}
DEFUN (
     vty_show_vlan_range,
     vty_show_vlan_range_cmd,
     "show vlan "CMD_V_VLAN_ID" ["CMD_V_VLAN_ID"]",
     SHOW_STR
     CMD_VLAN_CONFIG
     CMD_VLAN_ID_STR
     CMD_VLAN_ID_STR)
{
    int vid_s = 0;
    int vid_e = 0;
    int rv = 0;

    if(argc == 1){
        vid_s = atoi(argv[0]);
        rv = vty_show_vlan_single(vty, vid_s);
    }else if(argc == 2){
        vid_s = atoi(argv[0]);
        vid_e = atoi(argv[1]);
        if(vid_s == vid_e)
            rv = vty_show_vlan_single(vty, vid_s);
        else if(vid_s < vid_e)        
            rv = vty_show_vlan(vty, vid_s, vid_e);
        else{
            vty_out(vty, "  Error, Parameter error.(%d) %s", rv, VTY_NEWLINE);
        }
    }else if(argc == 0){
        vid_s = vty->env.vlan_id_s;
        rv = vty_show_vlan_single(vty, vid_s);
    }
    SW_VTY_CHECK_VLAN_RV(rv, vid_s, vid_e);
    
    return CMD_SUCCESS;
}

ALIAS (
     vty_show_vlan_range,
     vty_show_vlan_interface_cmd,
     "show vlan",
     SHOW_STR
     CMD_VLAN_CONFIG)
int switch_vlan_config_write(struct vty* vty)
{
	vlan_table *vlan = NULL, *vlan_node = NULL;
	int shmid = 0;
	int rv = 0;
	u16_t  vid = 0, vid_s = SW_VLAN_ID_MIN, vid_e = SW_VLAN_ID_MAX;
	u8_t portbuf[DEFAULT_PORT_STR_LEN];
	oltport tmp;

	vlan = (vlan_table *)get_share_memory(&shmid, (key_t)KEY_GET_VLAN_ALL, SW_VLAN_ID_MAX*sizeof(vlan_table));
	
	vty_out(vty, "%s", VTY_NEWLINE);
	vty_out(vty, "! %s", VTY_NEWLINE);
	vty_out(vty, "![VLAN configuration]%s", VTY_NEWLINE);
	vty_out(vty, "! %s", VTY_NEWLINE);
	rv = sw_bsp_get_vlan_all();
	if(rv){
        share_memory_remove(vlan);
        share_memory_delete(shmid);
		return CMD_SUCCESS;
    }

  vlan_node = &vlan[0];         //To retain the description for default VLAN 1 if exists.
  if (vlan_node->description[0] != '\0') {
        vty_out(vty, "interface vlan %d %s", vlan_node->vlan_id, VTY_NEWLINE);
        vty_out(vty, "description %s %s", vlan_node->description, VTY_NEWLINE);
        vty_out(vty, "exit%s", VTY_NEWLINE);
        vty_out(vty, "! %s", VTY_NEWLINE);
  }

  for(vid=vid_s; vid < vid_e; vid++){
		/*from VLAN 2 to 4094*/
		if(vlan[vid].state != TRUE)
		  continue;
		vlan_node = &vlan[vid];
		vty_out(vty, "interface vlan %d %s", vlan_node->vlan_id, VTY_NEWLINE);
		if (vlan_node->description[0] != '\0') {
		    vty_out(vty, "description %s %s", vlan_node->description, VTY_NEWLINE);
		}
#if 0      
	  if(!check_ponport_is_null(vlan_node->tagged_pbmp)){
	    if(!check_ponport_is_null(vlan_node->untagged_pbmp)){
	        memset(portbuf, 0x00, sizeof(portbuf));
	        vty_out(vty, " port gpon %s untagged %s"
	                , convert_pon_port_to_str(vlan_node->untagged_pbmp, portbuf)
	                , VTY_NEWLINE);

	    }
        clear_oltport(tmp);
        memcpy(&tmp, &vlan_node->tagged_pbmp, sizeof(oltport));
        oltport_bit_remove(tmp,vlan_node->untagged_pbmp);
        if(!check_ponport_is_null(tmp)){
	        memset(portbuf, 0x00, sizeof(portbuf));
	        vty_out(vty, " port gpon %s tagged%s"
	                , convert_pon_port_to_str(tmp, portbuf)
	                , VTY_NEWLINE);
	    }
	  }
	    //ge port
	    if(!check_geport_is_null(vlan_node->tagged_pbmp)){
          if(!check_geport_is_null(vlan_node->untagged_pbmp)){
              memset(portbuf, 0x00, sizeof(portbuf));
              vty_out(vty, " port ge %s untagged%s"
                      , convert_ge_port_to_str(vlan_node->untagged_pbmp, portbuf)
                      , VTY_NEWLINE);
		
          }
          clear_oltport(tmp);
          memcpy(&tmp, &vlan_node->tagged_pbmp, sizeof(oltport));
          oltport_bit_remove(tmp,vlan_node->untagged_pbmp);
          if(!check_geport_is_null(tmp)){
              memset(portbuf, 0x00, sizeof(portbuf));
              vty_out(vty, " port ge %s tagged %s"
                      , convert_ge_port_to_str(tmp, portbuf)
                      , VTY_NEWLINE);
          }
      }
      #ifdef XGE_SUPPORT
      if(!check_xgeport_is_null(vlan_node->tagged_pbmp)){
          if(!check_xgeport_is_null(vlan_node->untagged_pbmp)){
              memset(portbuf, 0x00, sizeof(portbuf));
              vty_out(vty, " port xge %s untagged %s"
                      , convert_xge_port_to_str(vlan_node->untagged_pbmp, portbuf)
                      , VTY_NEWLINE);
		
          }
          clear_oltport(tmp);
          memcpy(&tmp, &vlan_node->tagged_pbmp, sizeof(oltport));
          oltport_bit_remove(tmp,vlan_node->untagged_pbmp);
          if(!check_xgeport_is_null(tmp)){
              memset(portbuf, 0x00, sizeof(portbuf));
              vty_out(vty, " port xge %s tagged %s"
                      , convert_xge_port_to_str(tmp, portbuf)
                      , VTY_NEWLINE);
          }
      }
      #endif
#endif //if 0      
      //mcastflood
      if(MCASTFLOOD_ENABLE == vlan_node->mcflood_state)
      {
         vty_out(vty, " mcastflood enable %s", VTY_NEWLINE);
      }
     
    vty_out(vty, "exit%s", VTY_NEWLINE);
		vty_out(vty, "! %s", VTY_NEWLINE);
  }

	share_memory_remove(vlan);
	share_memory_delete(shmid);

	return CMD_SUCCESS;
}


DEFUN (
	vty_switch_debug_bcm_shell,
	vty_switch_debug_bcm_shell_cmd,
	"bcm-shell .WORD",
	"BCM shell command\n"
	"Command string.\n")
{
		   

   int i = 0;
   u8_t cmd[512];
   int rv = 0;
   memset(cmd, 0x00, sizeof(cmd));
   for(i = 0; i < argc; i++){
	   if(!i){
		   sprintf(cmd, "%s ", argv[0]);
		   continue;
	   }
	   if(argv[i]){
		   strcat(cmd, argv[i]);
		   strcat(cmd, " ");
	   }
	   
   }
  
   if(strlen(cmd)>CMD_STR_MAX_LEN){
	   vty_out(vty, "cmd string is too long.%s\n", VTY_NEWLINE);
	   return CMD_SUCCESS;
   }

   
   rv = sw_bsp_bcm_shell(cmd);
   if(rv == IPC_ERR_MODULE_NOT_REGISTER){
	   vty_out(vty, "switch module has not existed.%s", VTY_NEWLINE);
   }
     
   
   return CMD_SUCCESS;
}


DEFUN (vty_vlan_if_show_running_config_all,
    vty_vlan_if_show_running_config_all_cmd,
    "show running-config vlan",
    CMD_SHOW
    CMD_RUNNING_CONFIG_PROMPT
    CMD_VLAN_CONFIG_PROMPT)
{

    switch_vlan_config_write(vty);
    
    return CMD_SUCCESS;  
}
void switch_vlan_vty_init()
{

	install_element (CONFIG_NODE, &vty_interface_vlan_cmd);

	install_element (GE_NODE, &vty_interface_vlan_cmd);	
#ifdef XGE_SUPPORT
	install_element (XGE_NODE, &vty_interface_vlan_cmd);
#endif

	install_element (CONFIG_NODE, &vty_interface_multi_vlan_cmd);
	install_element (VLAN_NODE, &vty_interface_vlan_cmd);
	install_element (VLAN_NODE, &vty_interface_multi_vlan_cmd);
	install_element (VLAN_MULTI_NODE, &vty_interface_vlan_cmd);
	install_element (VLAN_MULTI_NODE, &vty_interface_multi_vlan_cmd);
	install_element (GPON_OLT_NODE, &vty_interface_vlan_cmd);
	install_element (GPON_OLT_NODE, &vty_interface_multi_vlan_cmd);

	install_element (VLAN_NODE, &vty_vlan_add_port_cmd);
	install_element (VLAN_NODE, &vty_vlan_add_descr_cmd);
	install_element (VLAN_NODE, &vty_vlan_no_descr_cmd);
	//	install_element (VLAN_NODE, &vty_vlan_priority_cmd);
	install_element (VLAN_NODE, &vty_no_vlan_port_cmd);

	install_element (VLAN_MULTI_NODE, &vty_vlan_add_port_cmd);
	//	install_element (VLAN_MULTI_NODE, &vty_vlan_priority_cmd);
	install_element (VLAN_MULTI_NODE, &vty_no_vlan_port_cmd);

	install_element (CONFIG_NODE, &vty_no_interface_vlan_all_cmd);
	install_element (CONFIG_NODE, &vty_no_interface_vlan_range_cmd);

	install_element (CONFIG_NODE, &vty_show_vlan_all_cmd);
	install_element (CONFIG_NODE, &vty_show_vlan_by_port_cmd);//Add by sammy@2017/11/7
	install_element (CONFIG_NODE, &vty_show_vlan_range_cmd);
	install_element (VLAN_NODE, &vty_show_vlan_interface_cmd);
	install_element (VLAN_NODE, &vty_vlan_if_show_running_config_all_cmd);
	install_element (CONFIG_NODE, &vty_vlan_if_show_running_config_all_cmd);
	install_element (ENABLE_NODE, &vty_vlan_if_show_running_config_all_cmd);

	//debug
	install_element (DEBUG_NODE, &vty_switch_debug_bcm_shell_cmd);

	//Add by sammy@2018/11/7
	install_element (GE_NODE, &show_vty_port_vlan_config_cmd);
	install_element (GPON_OLT_NODE, &show_vty_port_vlan_config_cmd);
     install_element  (GE_MULTI_NODE,  &show_vty_port_vlan_config_range_cmd);
     install_element  (GPON_MULTI_NODE, &show_vty_port_vlan_config_range_cmd);
#ifdef XGE_SUPPORT
	install_element (XGE_NODE, &show_vty_port_vlan_config_cmd);
    install_element ( XGE_MULTI_NODE ,&show_vty_port_vlan_config_range_cmd);
#endif

	install_element (VLAN_NODE, &vty_vlan_mcastflood_set_cmd);
	install_element (VLAN_MULTI_NODE, &vty_vlan_mcastflood_set_cmd);

	//Added by Sriram@2023/4/25
	install_element (COMMON_NODE, &vty_show_vlan_all_cmd);
	install_element (COMMON_NODE, &vty_show_vlan_by_port_cmd);
	install_element (COMMON_NODE, &vty_show_vlan_range_cmd);
	install_element (COMMON_NODE, &vty_show_vlan_interface_cmd);
	install_element (COMMON_NODE, &vty_vlan_if_show_running_config_all_cmd);
	install_element (COMMON_NODE, &show_vty_port_vlan_config_cmd);


}



