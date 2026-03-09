/*
 * FileName:         -switch_link_aggregation.c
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
#include <bcm/error.h>

#include <switch_cmd.h>
#include <switch_err.h>
#include <vty_switch_err.h>
//#include <sw_vlan.h>
#include <sw_link_aggregation.h>

int ts_sw_get_psc_str(int psc, char *pscstr)
 {
	 if (NULL == pscstr)
		 return -1;
 	PRINT_LOG(PRINT_VAL,"psc=%d",psc);
	 if (( psc > MAX_TRUNK_PSC_ID) || ( psc < MIN_TRUNK_PSC_ID))
		 return -1;
 	
	 switch(psc) {
		 case 1:
			 strcpy(pscstr, "srcmac");
			 break;
		 case 2:
			 strcpy(pscstr, "destmac");
			 break;  
		 case 3:
			 strcpy(pscstr, "srcdestmac");
			 break;
		 case 4:
			 strcpy(pscstr, "srcip");
			 break;
		 case 5:
			 strcpy(pscstr, "destip");
			 break;
		 case 6:
			 strcpy(pscstr, "srcdestip");
			 break;
		 default:
			 break;
	 }
	 return 0;
 }


DEFUN(vty_trunk_group, 
	vty_trunk_group_cmd,
	"link-aggregation group "CMD_V_TRUNK_GRP_ID" (psc | new-psc) "CMD_V_TRUNK_PSC_NO,
	"System trunk managment\n"
	"Trunk group\n"
	"Specified group id\n"
	"Port Select Criteria\n"
	"New Port Select Criteria\n"
	"PSC number: 1-SA 2-DA 3-SA+DA 4-SIP 5-DIP 6-SIP+DIP\n")
{
    int tid;
    int psc;
    int rv;

    tid = atoi(argv[0]);
    
    psc = atoi(argv[2]);

	//PRINT_LOG(PRINT_DBG,"argv[0]=%s,argv[1]=%s,argv[2]=%s,tid=%d,psc=%d\n", argv[0],argv[1],argv[2],tid,psc);
    if(!strcmp("psc", argv[1])){
        rv = sw_bsp_link_aggregation_create(tid, psc);
        if(CMD_SUCCESS != rv){
            vty_out(vty, "  Error, link-aggregation group creating fails[%d]!%s", rv, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }else{
        rv = sw_bsp_link_aggregation_modify_psc(tid, psc);
        if(CMD_SUCCESS != rv){
            vty_out(vty, "  Error, link-aggregation group modifying fails[%d]!%s", rv, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }
    
    return CMD_SUCCESS;
}

DEFUN(no_vty_trunk_group, 
    no_vty_trunk_group_cmd,
    "no link-aggregation group ("CMD_V_TRUNK_GRP_ID" | all)",
    "Negate a command or set it to its defaults\n"
    "System trunk managment\n"
    "Trunk group\n"
    "Group id\n"
    "All trunk group\n")
{
    int tid;
    int rv;
    
    if(!strcmp("all", argv[0])){
        rv = sw_bsp_link_aggregation_delete_all();
        if(CMD_SUCCESS != rv){
            vty_out(vty, "  Error, link-aggregation group deleting all fails[%d]!%s", rv, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }else{
    	tid = atoi(argv[0]);
        rv = sw_bsp_link_aggregation_delete(tid);
        if(CMD_SUCCESS != rv){
            vty_out(vty, "  Error, link-aggregation group deleting fails[%d]!%s", rv, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }
    
    return CMD_SUCCESS;
}


DEFUN(vty_sw_port_add_trunk, /*need check whether the trunk group exist*/
    vty_sw_port_add_trunk_cmd,   /*need check whether the port has joined the group */
    "port link-aggregation group "CMD_V_TRUNK_GRP_ID,
    "Set port configuration\n"
    "System trunk managment\n"
    "Trunk group\n"
    "Spcified group id\n") 
{
    int tid;
    int rv;
	//u32_t port_id = vty->env.interface_id;
	u32_t port_id;
	//unsigned char ge_port_id;
	//unsigned char xge_port_id;
    oltport pbmp;

    //vty_out(vty, "  port_id=%d, %d!%s", vty->env.interface_id, vty->env.ge_port_id, VTY_NEWLINE);
    //return CMD_SUCCESS;
    tid = atoi(argv[0]);

    clear_oltport(pbmp);
    if(GE_NODE == vty->node || GE_MULTI_NODE == vty->node){
        port_id = vty->env.ge_port_id;
        set_geport_bit(port_id,pbmp);
        //ge_port_id = vty->env.ge_port_id;
    }
#ifdef XGE_SUPPORT
    else if(XGE_NODE == vty->node || XGE_MULTI_NODE == vty->node){
        port_id = vty->env.xge_port_id;
        set_xgeport_bit(port_id,pbmp);
        //xge_port_id = vty->env.xge_port_id;
    }
#endif
    else{
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out(vty, "  Error, link-aggregation port is non-existent[%d]!%s", vty->node, VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    rv = sw_bsp_link_aggregation_port_add(tid, pbmp);
    if(CMD_SUCCESS != rv){
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out(vty, "  Error, link-aggregation group port adding fails[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}

DEFUN (vty_sw_port_add_trunk_range,	/*need check whether the trunk group exist */
       vty_sw_port_add_trunk_range_cmd,	/*need check whether the port has joined the group */
       "port link-aggregation group " CMD_V_TRUNK_GRP_ID,
       "Set port configuration\n"
       "System trunk managment\n" "Trunk group\n" "Spcified group id\n")
{
  int port = 0;
  if (GE_MULTI_NODE == vty->node)
    {
      for (port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++)
	{
	  vty->env.ge_port_id = port;
	  vty_sw_port_add_trunk (self, vty, argc, argv);
	}
    }
#ifdef XGE_SUPPORT
  else if (XGE_MULTI_NODE == vty->node)
    {
      for (port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++)
	{
	  vty->env.xge_port_id = port;
	  vty_sw_port_add_trunk (self, vty, argc, argv);
	}
    }
#endif

  return CMD_SUCCESS;
}


DEFUN(no_vty_sw_port_trunk,
    no_vty_sw_port_trunk_cmd,   
    "no port link-aggregation group "CMD_V_TRUNK_GRP_ID,
    "Negate a command or set it to its defaults\n"
    "Set port configuration\n"
    "System trunk managment\n"
    "Trunk group\n"
    "Spcified group id\n")
{
    int tid;
    int rv;
    u32_t port_id = vty->env.interface_id;
    //unsigned char ge_port_id;
    //unsigned char xge_port_id;
    oltport pbmp;

    tid = atoi(argv[0]);

    clear_oltport(pbmp);
    if(GE_NODE == vty->node || GE_MULTI_NODE == vty->node){
        port_id = vty->env.ge_port_id;
        set_geport_bit(port_id,pbmp);
        //ge_port_id = vty->env.ge_port_id;
    }
#ifdef XGE_SUPPORT
    else if(XGE_NODE == vty->node || XGE_MULTI_NODE == vty->node){
        port_id = vty->env.xge_port_id;
        set_xgeport_bit(port_id,pbmp);
        //xge_port_id = vty->env.xge_port_id;
    }
#endif
    else{
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out(vty, "  Error, link-aggregation port is non-existent[%d]!%s", vty->node, VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    rv = sw_bsp_link_aggregation_port_remove(tid, pbmp);
    if(CMD_SUCCESS != rv){
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out(vty, "  Error, link-aggregation group port removing fails[%d]!%s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}

DEFUN(no_vty_sw_port_trunk_range,
    no_vty_sw_port_trunk_range_cmd,   
    "no port link-aggregation group "CMD_V_TRUNK_GRP_ID,
    "Negate a command or set it to its defaults\n"
    "Set port configuration\n"
    "System trunk managment\n"
    "Trunk group\n"
    "Spcified group id\n")

{
  int port = 0;
  if (GE_MULTI_NODE == vty->node)
    {
      for (port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++)
	{
	  vty->env.ge_port_id = port;
	  no_vty_sw_port_trunk (self, vty, argc, argv);
	}
    }
#ifdef XGE_SUPPORT
  else if (XGE_MULTI_NODE == vty->node)
    {
      for (port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++)
	{
	  vty->env.xge_port_id = port;
	  no_vty_sw_port_trunk (self, vty, argc, argv);
	}
    }
#endif

  return CMD_SUCCESS;
}


DEFUN(show_vty_sw_trunk_group, 
	show_vty_sw_trunk_group_cmd,
	"show link-aggregation group ("CMD_V_TRUNK_GRP_ID" | all)",
	"Show running system information\n"
	"System trunk managment\n"
	"Trunk group\n"
	"Group id\n"
	"All trunk group\n")
{
	int i,j;
	int rv;
	int flags = 0;
	int group_exist = 0;
	char pscStr[32]={0};
	unsigned int tid;
    	link_aggregation_msg link_aggr;
    	u8_t portbuf[DEFAULT_PORT_STR_LEN];

  	rv = sw_bsp_link_aggregation_mode_get (&link_aggr);
  	if (CMD_SUCCESS != rv)
    	{
      		vty_out (vty, "Error, Fetch link-aggregation mode fails!%s",VTY_NEWLINE);
      		return CMD_SUCCESS;
    	}

  	if (link_aggr.mode != LINK_AGGREGATION_MODE_MANUAL)
    	{
      		vty_out (vty, "Link-Aggregation mode: LACP %s", VTY_NEWLINE);
		return CMD_SUCCESS;
    	}

	memset(&link_aggr,0,sizeof(link_aggregation_msg));
	if(!strcmp(argv[0],"all")){
		for (i = 0; i < MAX_TRUNK_GROUP; i++) {
			tid = i + 1;
			if(!sw_bsp_link_aggregation_show(tid, &link_aggr)){
                if(!link_aggr.trunk_exist){
                    continue;
                }
                group_exist = 1;
    			ts_sw_get_psc_str(link_aggr.trunk_rtag ,pscStr);
    			vty_out(vty, " Trunk %d: psc: %s%s", tid, pscStr, VTY_NEWLINE);
			    vty_out(vty, " Ports: ");
                if(!check_geport_is_null(link_aggr.trunk_pbmp)){
                    if(!check_geport_is_null(link_aggr.trunk_pbmp)){
                        flags = 1;
                        memset(portbuf, 0x00, sizeof(portbuf));
                        vty_out(vty, "ge %s %s"
                                , convert_ge_port_to_str(link_aggr.trunk_pbmp, portbuf)
                                , VTY_NEWLINE);
                    }
                }
                #ifdef XGE_SUPPORT
                if(!check_xgeport_is_null(link_aggr.trunk_pbmp)){
                    if(!check_xgeport_is_null(link_aggr.trunk_pbmp)){
                        flags = 1;
                        memset(portbuf, 0x00, sizeof(portbuf));
                        vty_out(vty, "        xge %s %s"
                                , convert_xge_port_to_str(link_aggr.trunk_pbmp, portbuf)
                                , VTY_NEWLINE);
                    }
                }
                #endif

				if(flags == 0){
					vty_out(vty,"none");
				}
			
				vty_out(vty, "%s", VTY_NEWLINE);
			}
		}
        
		if(group_exist == 0){
			vty_out(vty, " The trunk group does not exist.%s", VTY_NEWLINE);
		}
		
	}else{
    		tid = atoi(argv[0]);
    		if(!sw_bsp_link_aggregation_show(tid,&link_aggr)){
    		ts_sw_get_psc_str(link_aggr.trunk_rtag,pscStr);
    		vty_out(vty, " Trunk %d: psc: %s%s", tid, pscStr, VTY_NEWLINE);
    		vty_out(vty, " Ports: ");
            if(!check_geport_is_null(link_aggr.trunk_pbmp)){
                if(!check_geport_is_null(link_aggr.trunk_pbmp)){
                    flags = 1;
                    memset(portbuf, 0x00, sizeof(portbuf));
                    vty_out(vty, "ge %s %s"
                            , convert_ge_port_to_str(link_aggr.trunk_pbmp, portbuf)
                            , VTY_NEWLINE);
                }
            }
        #ifdef XGE_SUPPORT
            if(!check_xgeport_is_null(link_aggr.trunk_pbmp)){
                if(!check_xgeport_is_null(link_aggr.trunk_pbmp)){
                    flags = 1;
                    memset(portbuf, 0x00, sizeof(portbuf));
                    vty_out(vty, "        xge %s %s"
                            , convert_xge_port_to_str(link_aggr.trunk_pbmp, portbuf)
                            , VTY_NEWLINE);
                }
            }
        #endif

			if(flags == 0){
				vty_out(vty,"none");
			}
			
			vty_out(vty, "%s", VTY_NEWLINE);
		}else{
			vty_out(vty, " The trunk group does not exist.%s", VTY_NEWLINE);
		}
	}
	return (CMD_SUCCESS);

}    


int switch_link_aggregation_config_write(struct vty* vty)
{
	int i,j, shmid;
	int rv;
	unsigned int tid;
	u32_t port_id, ge_port, xge_port;
    oltport pbmp;
		
	vty_out(vty, "%s", VTY_NEWLINE);
	vty_out(vty, "! %s", VTY_NEWLINE);
	vty_out(vty, "![Link Aggregation configuration]%s", VTY_NEWLINE);
	vty_out(vty, "! %s", VTY_NEWLINE);
	
#if 0
	link_aggregation_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(link_aggregation_msg));
	trunk_config_t *link_aggr_tmp = NULL;

	link_aggr_tmp = (trunk_config_t *)get_share_memory(&shmid, (key_t)KEY_GET_LINK_AGGREGATION_ALL, MAX_TRUNK_GROUP*sizeof(trunk_config_t));	
	rv = sw_bsp_link_aggregation_share_show(&msg_snd);
	if(rv != BCM_E_NONE)
		return CMD_SUCCESS;
	
	for (i = 0; i < MAX_TRUNK_GROUP; i++) {
		//tid = i + 1;

		PRINT_LOG(PRINT_VAL, "i=%d trunk_exist=%d psc=%d",i,link_aggr_tmp[i].trunk_exist,link_aggr_tmp[i].psc);
		if(!link_aggr_tmp[i].trunk_exist)
			continue;
		
		//link-aggregation group 1 psc 1
		if(link_aggr_tmp[i].psc)					
			vty_out(vty, " link-aggregation group %d psc %d %s", link_aggr_tmp[i].index, link_aggr_tmp[i].psc, VTY_NEWLINE);
		else
			continue;
		
		for(port_id = SYS_PON_PORT_MIN;port_id <= SYS_PORT_MAX;port_id++){		
			clear_oltport(pbmp);
			oltport_bit_set(port_id, pbmp.pbmp);
		
			oltport_bit_and(pbmp, link_aggr_tmp[i].pbmp);
			PRINT_LOG(PRINT_VAL, "link_aggr.trunk_pbmp=0x%x", link_aggr_tmp[i].pbmp.pbmp[0], link_aggr_tmp[i].pbmp.pbmp[1]);
			if((pbmp.pbmp[0] != 0) || (pbmp.pbmp[1] != 0)){
				if((port_id > SYS_PON_PORT_MAX) && (port_id <= (SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX))){
					PRINT_LOG(PRINT_VAL, "port_id=%d", port_id);
					ge_port = index_to_geport(port_id);
					if(ge_port > 0){
						vty_out(vty, "interface ge 0/%d %s", ge_port, VTY_NEWLINE);
						//port link-aggregation group 1 						
						vty_out(vty, " port link-aggregation group %d %s", link_aggr_tmp[i].index, VTY_NEWLINE);
					}
					
					vty_out(vty, "exit %s", VTY_NEWLINE);
				}
				if((port_id > (SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX)) && port_id <= SYS_PORT_MAX){
					xge_port = index_to_xgeport(port_id);
					if(xge_port > 0){
						vty_out(vty, "interface xge 0/%d %s", xge_port, VTY_NEWLINE);
						vty_out(vty, " port link-aggregation group %d %s", link_aggr_tmp[i].index, VTY_NEWLINE);
					}
					vty_out(vty, "exit %s", VTY_NEWLINE);
				}
		
		
			}
			
		}

		share_memory_remove(link_aggr_tmp);
		share_memory_delete(shmid);
	#else
		
	link_aggregation_msg link_aggr;
	for (i = 0; i < MAX_TRUNK_GROUP; i++){		
		tid = i + 1;
		memset(&link_aggr, 0x00, sizeof(link_aggregation_msg));
		rv = sw_bsp_link_aggregation_show(tid, &link_aggr);
		if(!rv){
			if(!link_aggr.trunk_exist){
				continue;
			}
			
			//link-aggregation group 1 psc 1
			if(link_aggr.trunk_rtag)					
				vty_out(vty, " link-aggregation group %d psc %d %s", link_aggr.trunk_id, link_aggr.trunk_rtag, VTY_NEWLINE);

			for(port_id = SYS_PON_PORT_MIN;port_id <= SYS_PORT_MAX;port_id++){		
			    clear_oltport(pbmp);
		        oltport_bit_set(port_id, pbmp.pbmp);
			
				oltport_bit_and(pbmp, link_aggr.trunk_pbmp);
				if((pbmp.pbmp[0] != 0) || (pbmp.pbmp[1] != 0)){
					if((port_id > SYS_PON_PORT_MAX) && (port_id <= (SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX))){
						ge_port = index_to_geport(port_id);
						if(ge_port > 0){
							vty_out(vty, "interface ge 0/%d %s", ge_port, VTY_NEWLINE);
							//port link-aggregation group 1							
							vty_out(vty, " port link-aggregation group %d %s", link_aggr.trunk_id, VTY_NEWLINE);
						}
						
						vty_out(vty, "exit %s", VTY_NEWLINE);
					}
					if((port_id > (SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX)) && port_id <= SYS_PORT_MAX){
						xge_port = index_to_xgeport(port_id);
						if(xge_port > 0){
							vty_out(vty, "interface xge 0/%d %s", xge_port, VTY_NEWLINE);
							vty_out(vty, " port link-aggregation group %d %s", link_aggr.trunk_id, VTY_NEWLINE);
						}
						vty_out(vty, "exit %s", VTY_NEWLINE);
					}


				}
				
			}
		}


#endif
	}



	vty_out(vty, "! %s", VTY_NEWLINE);

}
DEFUN (vty_link_aggregation_show_running_config_all,
    vty_link_aggregation_show_running_config_all_cmd,
    "show running-config link-aggregation",
    CMD_SHOW
    CMD_RUNNING_CONFIG_PROMPT
    CMD_LINK_AGGREGATION_CONFIG_PROMPT)
{

    switch_link_aggregation_config_write(vty);

    return CMD_SUCCESS;
}
void switch_link_aggregation_vty_init()
{
	install_element (GE_MULTI_NODE, &vty_sw_port_add_trunk_range_cmd);
	install_element (GE_MULTI_NODE, &no_vty_sw_port_trunk_range_cmd);
#ifdef XGE_SUPPORT
	install_element (XGE_MULTI_NODE, &vty_sw_port_add_trunk_range_cmd);
	install_element (XGE_MULTI_NODE, &no_vty_sw_port_trunk_range_cmd);
#endif
	install_element (CONFIG_NODE, &vty_trunk_group_cmd);
	install_element (CONFIG_NODE, &no_vty_trunk_group_cmd);
	install_element (CONFIG_NODE, &show_vty_sw_trunk_group_cmd);

	install_element (GE_NODE, &vty_sw_port_add_trunk_cmd);
//	install_element (GE_MULTI_NODE, &vty_sw_port_add_trunk_range_cmd);
	install_element (GE_NODE, &no_vty_sw_port_trunk_cmd);
//	install_element (GE_MULTI_NODE, &no_vty_sw_port_trunk_range_cmd);
#ifdef XGE_SUPPORT
	install_element (XGE_NODE, &vty_sw_port_add_trunk_cmd);
//	install_element (XGE_MULTI_NODE, &vty_sw_port_add_trunk_range_cmd);
	install_element (XGE_NODE, &no_vty_sw_port_trunk_cmd);
//	install_element (XGE_MULTI_NODE, &no_vty_sw_port_trunk_range_cmd);
#endif
	install_element (CONFIG_NODE, &vty_link_aggregation_show_running_config_all_cmd);
	install_element (ENABLE_NODE, &vty_link_aggregation_show_running_config_all_cmd);

	//Added by Sriram@2023/4/25
	install_element (COMMON_NODE, &show_vty_sw_trunk_group_cmd);
	install_element (COMMON_NODE, &vty_link_aggregation_show_running_config_all_cmd);

	//Added by sammy@20190917
	switch_link_aggregation_lacp_vty_init();
	return;
}


