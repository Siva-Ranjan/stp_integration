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
#include <bcm/port.h>
#include <bcm/switch.h>
#include <bcm/stat.h>
#include <bcm/trunk.h>
#include <bcm_int/common/trunk.h>
#include <bcm/stg.h>
#include <bcm/field.h>
#include <bcm/cosq.h>
#include <switch_cmd.h>

#include <sw_port.h>
#include "switch.h"
#include <sw_knet.h>
#include <switch_drv.h>

#include <semaphore.h>
#include <mqueue.h>
#include <igmp_conf.h>
#include <igmp_prt.h>
#include <igmp_ip.h>
#include <sw_service_port.h>
#include <switch_err.h>
#include <sw_link_aggregation.h>
#include <bcm/l2.h>
#include <snmp/net_snmp_vty.h>
#include <sw_snmp.h>

#include <vty_switch_err.h> 

#define VLAN_ID_MIN 1
#define VLAN_ID_MAX 4094

extern int g_sw_license_expired;
extern switch_mng g_switch_data;


packet_rate_table_mng portStatistics[SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MAX] = {0};

#define SNMP_PHY_PORT_IS_MEMBER(pbmp,port) \
    (pbmp.pbits[(port)/32] & 0x01<<(port)%32)

extern int sw_mac_addr_get(int unit, bcm_l2_addr_t *l2addr, void *user_data);

int sw_snmp_port_def_vlan_prio_state_get(void* data)
{
    int rv = 0,enable;
    unsigned int phy_port_id;
    bcm_vlan_t vlan = 0;
    snmp_port_vlan_table *vlan_table;
    bcm_port_info_t info;
    sys_snmp_msg *msg;
    msg=(sys_snmp_msg*)data;
    //printf("%s[%d]:Get port table data.\n",__func__,__LINE__);
    vlan_table = (snmp_port_vlan_table*)msg->msg;
    if(vlan_table->port_index >= 1 && vlan_table->port_index < 17){            //pon port
        phy_port_id = ponif_panel_to_sw(vlan_table->port_index); 
    }else if(vlan_table->port_index >= 17 && vlan_table->port_index < 21){    //ge port
        phy_port_id = geif_panel_to_sw(vlan_table->port_index-16); 
    }else if(vlan_table->port_index >= 21 && vlan_table->port_index < 23){    //xge port
        phy_port_id = xgeif_panel_to_sw(vlan_table->port_index-20);
    }else{
        print_err("invalid port index.");
        return -1;
    }
        
    rv = bcm_port_info_get(0, phy_port_id, &info);    
    if(rv){
        print_err("get port info failed.");
        return rv;
    }
    
    vlan_table->default_vlan = info.untagged_vlan;
    vlan_table->state = info.enable;
    vlan_table->prio = info.untagged_priority;
    //printf("%s[%d]:port_index=%u,port_id=%u,default_vlan=%u,prio=%u,state=%u\r\n",__func__,__LINE__
    //    ,vlan_table->port_index,phy_port_id,vlan_table->default_vlan,vlan_table->prio,vlan_table->state);
    
    return rv;
}

int sw_snmp_port_def_vlan_prio_state_set(void* data)
{
    int rv = 0,enable;
	oltport pbmp;
	u16_t vlan_id;
    unsigned int phy_port_id;
    bcm_vlan_t vlan = 0;
    snmp_port_vlan_table *vlan_table;
    bcm_port_info_t info;
    sys_snmp_msg *msg;
    msg=(sys_snmp_msg*)data;

	memset(&pbmp,0,sizeof(pbmp));
    vlan_table = (snmp_port_vlan_table*)msg->msg;
    if(vlan_table->port_index >= 1 && vlan_table->port_index < 17){            //pon port
        phy_port_id = ponif_panel_to_sw(vlan_table->port_index);
		set_ponport_bit(vlan_table->port_index, pbmp);
    }else if(vlan_table->port_index >= 17 && vlan_table->port_index < 21){    //ge port
        phy_port_id = geif_panel_to_sw(vlan_table->port_index-16); 
		set_ponport_bit(vlan_table->port_index-16, pbmp);
    }else if(vlan_table->port_index >= 21 && vlan_table->port_index < 23){    //xge port
        phy_port_id = xgeif_panel_to_sw(vlan_table->port_index-20);
		set_xgeport_bit(vlan_table->port_index-20, pbmp);
    }

    rv = bcm_port_info_get(0, phy_port_id, &info);    
    if(rv){
        print_err("get port info failed.");
        return rv;
    }

    switch(msg->subcmd){
        case CMD_SWITCH_SNMP_PORT_VLAN_TABLE_VLAN_SET:
            info.untagged_vlan = vlan_table->default_vlan;
			//printf("%s[%d]:port_index=%d,phy_port_id=%d,vlan=%d\n",__func__,__LINE__,vlan_table->port_index,phy_port_id,vlan_table->default_vlan);
			sw_port_pvid_set(pbmp, vlan_table->default_vlan);
            break;
        case CMD_SWITCH_SNMP_PORT_VLAN_TABLE_PRIO_SET:
            info.untagged_priority = vlan_table->prio;
            break;
        case CMD_SWITCH_SNMP_PORT_VLAN_TABLE_STATE_SET:
            info.enable = vlan_table->state;
			if(g_sw_license_expired == 1)
				info.enable = 0;
            break;
        default:
            print_err("invalid subcmd");
            return -1;
    }

    rv = bcm_port_info_set(0, phy_port_id, &info);
    if(rv){
        print_err("set port info failed.");
        return rv;
    }

    return rv;
}

int sw_snmp_ts_vlan_merber_pbmp_get(void* data)
{
    int rv = 0,enable,shmid;
    vlan_table *vlan_tbl=NULL;
    unsigned int phy_port_id;
    bcm_vlan_t vlan = 0;
    //snmp_ts_vlan_member *vlan_member;
    bcm_vlan_data_t *vlan_member;
    bcm_port_info_t info;
    bcm_vlan_data_t *list;
    int count=0,i,index;
    char *bufp = NULL;
    char *pfmtp = NULL;
    pbmp_t  pbmp;
    pbmp_t  ubmp;
    sys_snmp_msg *msg;
    msg=(sys_snmp_msg*)data;

#if 0
    vlan_member = (bcm_vlan_data_t *)msg->msg;
    if(0 == vlan_member->vlan_tag){
        rv = bcm_vlan_list(0, &list, &count);
        //vlan = vlan_member->vlanid;

        if(rv){
            print_err("get vlan portmap failed.");
            return rv;
        }
        //vlan_member->mem_len = 6;
        printf("subcmd=%u,count=%d,vlan_tag=%hu,size=%u,mrco=%u\n",msg->subcmd,count,list[msg->subcmd].vlan_tag,sizeof(bcm_vlan_data_t),_SHR_PBMP_WIDTH);
        if(msg->subcmd < count){
            memcpy(vlan_member,&list[msg->subcmd],sizeof(bcm_vlan_data_t));
            //vlan_member->vlanid = list[msg->subcmd].vlan_tag;
            //memcpy(vlan_member->member_bmp,(char*)list[msg->subcmd].port_bitmap.pbits,2*sizeof(bcm_pbmp_t));
        }else{
            msg->subcmd = 4096;
        }
    }else{
        if(!VLAN_VALID_ID(vlan_member->vlan_tag)) {
            print_err("invalid vlanID[%d].",vlan_member->vlan_tag);
            return -1;
        } 
        //memcpy(vlan_member->member_bmp,(char*)pbmp.pbits,2*sizeof(pbmp.pbits[0]));
        rv = bcm_esw_vlan_port_get(0, vlan_member->vlan_tag, &pbmp, &ubmp);
        memcpy(&vlan_member->port_bitmap,&pbmp,sizeof(pbmp));
        memcpy(&vlan_member->ut_port_bitmap,&ubmp,sizeof(ubmp));
        //printf("vlan=%hu,bit_map[0]:%x,bit_map[1]:%x,untagged_map[0]:%x,untagged_map[1]:%x\n",
        //        vlan,pbmp.pbits[0],pbmp.pbits[1],ubmp.pbits[0],ubmp.pbits[1]);
        //printf("count=%d:vlan=%hu,bit_map[0]:%x,bit_map[1]:%x,untagged_map[0]:%x,untagged_map[1]:%x\n",
        //        count,vlan_member->vlan_tag,vlan_member->port_bitmap.pbits[0],vlan_member->port_bitmap.pbits[1],
        //        vlan_member->ut_port_bitmap.pbits[0],vlan_member->ut_port_bitmap.pbits[1]);
    }
#else

    shmid = shmget((key_t)KEY_SNMP_VLAN_MEMBER_TABLE_GET, SW_VLAN_ID_MAX*sizeof(vlan_table), IPC_CREAT|0666);
    if(shmid == -1){
        print_err("memory allocation failed\n");
        return -1;
    }
    vlan_tbl = (vlan_table*)shmat(shmid,NULL,0);
    if(vlan_tbl == -1){
        print_err("memory allocation failed\n");
        return -1;
    }
    memset(vlan_tbl,0,SW_VLAN_ID_MAX*sizeof(vlan_table));
    PRINT_LOG(PRINT_VAL, "Get vlan member success,shmid=%d",shmid);
    memcpy(vlan_tbl,g_switch_data.vlan.vlan_tab,SW_VLAN_ID_MAX*sizeof(vlan_table));

    if(-1!=shmid && -1!=vlan_tbl && NULL!=vlan_tbl){
        shmdt(vlan_tbl);
    }
#endif
    PRINT_LOG(PRINT_DBG, "Get vlan member success,shmid=%d",shmid);
    return 0;
}

int sw_snmp_vlan_member_pbmp_set(void *data)
{
    int rv = 0,index,unit=0;
    unsigned short vlan_id;
    unsigned int phy_port_id,phy_id,id;
    //snmp_ts_vlan_member *vlan_member;
    vlan_table *vlan_tbl;
    oltport sw_vlan_pbmp,sw_vlan_ubmp;
    oltport temp_bmp,add_bmp,del_bmp;
    bcm_pbmp_t  tag_pbmp,untag_pbmp;
    sys_snmp_msg *msg;
    msg=(sys_snmp_msg*)data;

    vlan_tbl = (vlan_table *)msg->msg;
    if(!VLAN_VALID_ID(vlan_tbl[0].vlan_id)) {
        print_err("invalid vlanID[%d].",vlan_tbl[0].vlan_id);
        return -1;
    }
    PRINT_LOG(PRINT_DBG, "vlan_id=%hu,new tag_bmp is 0x%08x 0x%08x,untag_bmp is 0x%08x 0x%08x",vlan_tbl[0].vlan_id,
        vlan_tbl[0].tagged_pbmp.pbmp[0],vlan_tbl[0].tagged_pbmp.pbmp[1],
        vlan_tbl[0].untagged_pbmp.pbmp[0],vlan_tbl[0].untagged_pbmp.pbmp[1]);
	PRINT_LOG(PRINT_DBG, "vlan_id=%hu,old tag_bmp is 0x%08x 0x%08x,untag_bmp is 0x%08x 0x%08x",vlan_tbl[0].vlan_id,
        vlan_tbl[1].tagged_pbmp.pbmp[0],vlan_tbl[1].tagged_pbmp.pbmp[1],
        vlan_tbl[1].untagged_pbmp.pbmp[0],vlan_tbl[1].untagged_pbmp.pbmp[1]);
    BCM_PBMP_CLEAR(tag_pbmp);
    BCM_PBMP_CLEAR(untag_pbmp);
    switch(msg->subcmd){
        case CMD_SWITCH_SNMP_TS_VLAN_MEMBER_BMP_SET:
            //vlan_tbl[0] is new, from snmp,vlan_tbl[1] is old, existed in switch
            temp_bmp.pbmp[0] = vlan_tbl[0].tagged_pbmp.pbmp[0] ^ vlan_tbl[1].tagged_pbmp.pbmp[0];
            temp_bmp.pbmp[1] = vlan_tbl[0].tagged_pbmp.pbmp[1] ^ vlan_tbl[1].tagged_pbmp.pbmp[1];
            add_bmp.pbmp[0] = vlan_tbl[0].tagged_pbmp.pbmp[0] & temp_bmp.pbmp[0];
            add_bmp.pbmp[1] = vlan_tbl[0].tagged_pbmp.pbmp[1] & temp_bmp.pbmp[1];
            del_bmp.pbmp[0] = vlan_tbl[1].tagged_pbmp.pbmp[0] & temp_bmp.pbmp[0];
            del_bmp.pbmp[1] = vlan_tbl[1].tagged_pbmp.pbmp[1] & temp_bmp.pbmp[1];
            PRINT_LOG(PRINT_DBG, "add_bmp is 0x%08x 0x%08x,del_bmp is 0x%08x 0x%08x", add_bmp.pbmp[0],add_bmp.pbmp[1],del_bmp.pbmp[0],del_bmp.pbmp[1]);
            //remove port
            if(del_bmp.pbmp[0]>0 || del_bmp.pbmp[1]>0){
                ForeachAllPort(id){
                    /* just check port oltport_is_member*/
                    if(oltport_is_member(id, del_bmp)){
                        if(sw_oltport_vlan_type_hybrid(id)){
                            /*it's need pbmp(tag_pbmp) of phy port to add ge/xge/pon*/
                            phy_id = if_panel_to_sw(id);
                            PRINT_LOG(PRINT_DBG,"id[%u] phy_id[%u] is in member",id,phy_id);
                            BCM_PBMP_PORT_ADD(tag_pbmp, phy_id);
                        }else{
                            print_err("This port[index=%u] is not hybrid mode\n",id);
                            rv = ERR_PORT_MODE_NOT_HYBRID;
                            return rv;
                        }

                    }
                }
                PRINT_LOG(PRINT_DBG, "vid=%hu,tag_pbmp is 0x%08x 0x%08x,untag_pbmp is 0x%08x 0x%08x",vlan_tbl[0].vlan_id, tag_pbmp.pbits[0],tag_pbmp.pbits[1],untag_pbmp.pbits[0],untag_pbmp.pbits[1]);
                rv = bcm_vlan_port_remove(unit, vlan_tbl[0].vlan_id, tag_pbmp);
                if(rv){ 
                    print_err("vlan id:%d, core dump-ERROR: %s", vlan_tbl[0].vlan_id, bcm_errmsg(rv));
                    return -1;
                }else{
                    /*Add tagged_pbmp to g_switch_data.vlan.vlan_tab[xxx].tagged_pbmp|untagged_pbmp*/
                    sw_vlan_port_remove(vlan_tbl[0].vlan_id, del_bmp);
                }
            }
            
            //add port
            if(!sw_vlan_exist(vlan_tbl[0].vlan_id)){
				rv = sw_adaptor_vlan_create(vlan_tbl[0].vlan_id);
				if(rv){
					print_err("vlan[%d] create failed", vlan_tbl[0].vlan_id);
                    return -1;
				}
			}
            if(add_bmp.pbmp[0]>0 || add_bmp.pbmp[1]>0){
                rv = bcm_vlan_port_get(unit, vlan_tbl[0].vlan_id, &tag_pbmp, &untag_pbmp);
                if(rv){ 
                    print_err("Get vlan[%hu] info failed", vlan_tbl[0].vlan_id);
                    return -1;
                }
                BCM_PBMP_CLEAR(tag_pbmp);
                ForeachAllPort(id){
                    /* just check port oltport_is_member*/
                    if(oltport_is_member(id, add_bmp)){                        
                        if(sw_oltport_vlan_type_hybrid(id)){
                            /*it's need pbmp(tag_pbmp) of phy port to add ge/xge/pon*/
                            phy_id = if_panel_to_sw(id);
                            PRINT_LOG(PRINT_VAL,"id[%u] phy_id[%u] is in member",id,phy_id);
                            BCM_PBMP_PORT_ADD(tag_pbmp, phy_id);
                        }else{
                            print_err("This port[index=%u] is not hybrid mode\n",id);
                            rv = ERR_PORT_MODE_NOT_HYBRID;
                            return rv;
                        }

                    }
                }
                PRINT_LOG(PRINT_VAL, "vid=%hu,tag_pbmp is 0x%08x 0x%08x,untag_pbmp is 0x%08x 0x%08x",vlan_tbl[0].vlan_id, tag_pbmp.pbits[0],tag_pbmp.pbits[1],untag_pbmp.pbits[0],untag_pbmp.pbits[1]);
                rv = bcm_vlan_port_add(unit, vlan_tbl[0].vlan_id, tag_pbmp, untag_pbmp);
                if(rv){ 
                    print_err("vlan id:%d, core dump-ERROR: %s", vlan_tbl[0].vlan_id, bcm_errmsg(rv));
                    return -1;
                }else{
                    /*Add tagged_pbmp to g_switch_data.vlan.vlan_tab[xxx].tagged_pbmp|untagged_pbmp*/
                    sw_vlan_port_add(vlan_tbl[0].vlan_id, add_bmp, vlan_tbl[0].untagged_pbmp);
                }
            }
            break;
        case CMD_SWITCH_SNMP_TS_VLAN_ACTION_BMP_SET:
            //vlan_tbl[0] is new, from snmp,vlan_tbl[1] is old, existed in switch
            temp_bmp.pbmp[0] = vlan_tbl[0].untagged_pbmp.pbmp[0] ^ vlan_tbl[1].untagged_pbmp.pbmp[0];
            temp_bmp.pbmp[1] = vlan_tbl[0].untagged_pbmp.pbmp[1] ^ vlan_tbl[1].untagged_pbmp.pbmp[1];
            add_bmp.pbmp[0] = vlan_tbl[0].untagged_pbmp.pbmp[0] & temp_bmp.pbmp[0];
            add_bmp.pbmp[1] = vlan_tbl[0].untagged_pbmp.pbmp[1] & temp_bmp.pbmp[1];
            del_bmp.pbmp[0] = vlan_tbl[1].untagged_pbmp.pbmp[0] & temp_bmp.pbmp[0];
            del_bmp.pbmp[1] = vlan_tbl[1].untagged_pbmp.pbmp[1] & temp_bmp.pbmp[1];
            PRINT_LOG(PRINT_DBG, "add_bmp is 0x%08x 0x%08x,del_bmp is 0x%08x 0x%08x", add_bmp.pbmp[0],add_bmp.pbmp[1],del_bmp.pbmp[0],del_bmp.pbmp[1]);
            //remove port
            if(del_bmp.pbmp[0]>0 || del_bmp.pbmp[1]>0){
                ForeachAllPort(id){
                    /* just check port oltport_is_member*/
                    if(oltport_is_member(id, del_bmp)){
                        if(sw_oltport_vlan_type_hybrid(id)){
                            /*it's need pbmp(tag_pbmp) of phy port to add ge/xge/pon*/
                            phy_id = if_panel_to_sw(id);
                            PRINT_LOG(PRINT_VAL,"id[%u] phy_id[%u] is in member",id,phy_id);
                            BCM_PBMP_PORT_ADD(tag_pbmp, phy_id);
                        }else{
                            print_err("This port[index=%u] is not hybrid mode\n",id);
                            rv = ERR_PORT_MODE_NOT_HYBRID;
                            return rv;
                        }

                    }
                }
                PRINT_LOG(PRINT_DBG, "vid=%hu,tag_pbmp is 0x%08x 0x%08x,untag_pbmp is 0x%08x 0x%08x",vlan_tbl[0].vlan_id, tag_pbmp.pbits[0],tag_pbmp.pbits[1],untag_pbmp.pbits[0],untag_pbmp.pbits[1]);
                rv = bcm_vlan_port_remove(unit, vlan_tbl[0].vlan_id, tag_pbmp);
                if(rv){ 
                    print_err("vlan id:%d, core dump-ERROR: %s", vlan_tbl[0].vlan_id, bcm_errmsg(rv));
                    return -1;
                }else{
                    
                    sw_vlan_port_remove(vlan_tbl[0].vlan_id, del_bmp);
                }
            }

            //add port
            if(!sw_vlan_exist(vlan_tbl[0].vlan_id)){
				rv = sw_adaptor_vlan_create(vlan_tbl[0].vlan_id);
				if(rv){
					print_err("vlan[%d] create failed", vlan_tbl[0].vlan_id);
                    return -1;
				}
			}
            if(add_bmp.pbmp[0]>0 || add_bmp.pbmp[1]>0){
                rv = bcm_vlan_port_get(unit, vlan_tbl[0].vlan_id, &tag_pbmp, &untag_pbmp);
                if(rv){ 
                    print_err("Get vlan[%hu] info failed", vlan_tbl[0].vlan_id);
                    return -1;
                }
                BCM_PBMP_CLEAR(tag_pbmp);
                ForeachAllPort(id){
                    /* just check port oltport_is_member*/
                    if(oltport_is_member(id, add_bmp)){
                        if(sw_oltport_vlan_type_hybrid(id)){
                            /*it's need pbmp(tag_pbmp) of phy port to add ge/xge/pon*/
                            phy_id = if_panel_to_sw(id);
                            PRINT_LOG(PRINT_VAL,"id[%u] phy_id[%u] is in member",id,phy_id);
                            BCM_PBMP_PORT_ADD(tag_pbmp, phy_id);
                        }else{
                            print_err("This port[index=%u] is not hybrid mode\n",id);
                            rv = ERR_PORT_MODE_NOT_HYBRID;
                            return rv;
                        }

                    }
                }
                PRINT_LOG(PRINT_DBG, "vid=%hu,tag_pbmp is 0x%08x 0x%08x,untag_pbmp is 0x%08x 0x%08x",vlan_tbl[0].vlan_id, tag_pbmp.pbits[0],tag_pbmp.pbits[1],untag_pbmp.pbits[0],untag_pbmp.pbits[1]);
                rv = bcm_vlan_port_add(unit, vlan_tbl[0].vlan_id, tag_pbmp, tag_pbmp);
                if(rv){ 
                    print_err("vlan id:%d, core dump-ERROR: %s", vlan_tbl[0].vlan_id, bcm_errmsg(rv));
                    return -1;
                }else{
                    /*Add tagged_pbmp to g_switch_data.vlan.vlan_tab[xxx].tagged_pbmp|untagged_pbmp*/
                    sw_vlan_port_add(vlan_tbl[0].vlan_id, add_bmp, add_bmp);
                }    
            }
            break;
        default:
            break;
    }

    PRINT_LOG(PRINT_VAL,"Set vlan info success.\n");
    
    return rv;
}

int sw_snmp_vlan_member_table_single_create(void *data)
{ 
    int rv=0;
    vlan_t vlan_id;
    vlan_table *vlan_tbl;
    sys_snmp_msg *msg;

    msg = (sys_snmp_msg*)data;
    vlan_tbl = (vlan_table*)msg->msg;

    vlan_id = msg->subcmd & 0xFFFF;
    if (vlan_id < VLAN_ID_MIN || vlan_id > VLAN_ID_MAX) {
        return -1;
    }
    rv = sw_adaptor_vlan_create(vlan_id);

    return rv;
}

int sw_snmp_vlan_member_table_create(void *data)
{
    int rv=0;
    vlan_t vlan_id,startvid,endvid;
    vlan_table *vlan_tbl;
    sys_snmp_msg *msg;

    msg = (sys_snmp_msg*)data;
    vlan_tbl = (vlan_table*)msg->msg;

    startvid = ((msg->subcmd >> 16) & 0xFFFF) + 1;
    endvid = msg->subcmd & 0xFFFF;
    if (startvid < VLAN_ID_MIN || startvid > VLAN_ID_MAX || endvid < VLAN_ID_MIN || endvid > VLAN_ID_MAX) {
        return -1;
    }
    rv = sw_vlan_create_multi(startvid,endvid);

    PRINT_LOG(PRINT_VAL, "create vlan range:%hu-%hu", startvid,endvid);
    
    return rv;
}

int sw_snmp_vlan_member_table_delete(void *data)
{
    int rv=0;
    vlan_t vlan_id,startvid,endvid;
    vlan_table *vlan_tbl;
    sys_snmp_msg *msg;

    msg = (sys_snmp_msg*)data;
    vlan_tbl = (vlan_table*)msg->msg;
    vlan_id = msg->subcmd;

        rv = sw_vlan_delete_single(vlan_id);
        if(rv){
            PRINT_LOG(PRINT_VAL, "delete vlan[%hhu] failed", vlan_id);
            return rv;
        }
        
    return rv;
}

extern sw_service_port_tbl_t g_Vport[];
int sw_snmp_ts_service_port_get(void *data)
{
    int rv = 0,enable,index,count,shmid;
    sw_service_port_tbl_t *g_srv_port=NULL,*srv_port=NULL; 
    sys_snmp_msg *msg;
    msg=(sys_snmp_msg*)data;

/**
    rv = sw_get_service_port_all(&g_srv_port);
    if(NULL==g_srv_port || 0!=rv){
        printf("%s[%d]:get service port all failed,g_srv_port=%p,rv=%d",__func__,__LINE__,g_srv_port,rv);
        return -1;
    }
**/
    g_srv_port = g_Vport;
    for(index=0,count=0; index<V_PORT_MAX; index++){
        if(g_srv_port[index].id != -1){
            count++;            
        }
    }
    msg->subcmd = count;
    if(msg->subcmd == 0)
        return 0;
    
    shmid = shmget((key_t)KEY_SNMP_SWITCH_SERVICE_PORT_GET, msg->subcmd*sizeof(sw_service_port_tbl_t), IPC_CREAT|0666);
    if(-1==shmid){
        //printf("%s[%d]:Get share memory failed.\n",__func__,__LINE__);
        return -1;
    }
    srv_port = (sw_service_port_tbl_t*)shmat(shmid,NULL,0);
    if(-1==srv_port){
        //printf( "%s[%d]:Get share memory failed.\n",__func__,__LINE__);
        return -1;
    }

    for(index=0,count=0; count<msg->subcmd && index<V_PORT_MAX; index++){
        if(g_srv_port[index].id != -1){
            memcpy(&srv_port[count],&g_srv_port[index],sizeof(sw_service_port_tbl_t));
            count++;
        }
    }

    if(shmid!=-1 && srv_port!=-1 && srv_port!=NULL){
        shmdt(srv_port);
    }
    PRINT_LOG(PRINT_DBG,"%s[%d]:get service port success\n",__func__,__LINE__);
    return rv;
}

int sw_snmp_ts_service_port_set(void *data)
{
    int rv = 0,enable,index,count,shmid;
    sw_service_port_tbl_t *g_srv_port=NULL,*srv_port=NULL; 
    sw_service_port_vlan_func_t srv_func;
    int unit = 0;
    int uni = 0;    
    uint32 phy_port = 0;
    int iMatchTunnel = 0;
    bcm_vlan_port_t vlan_port;
    bcm_vlan_action_set_t action;
    sw_service_port_tbl_t serp_conf;
    bcm_gport_t guni, gnni;

    uint32 sp_idx = 0;
    uint32 gem_id = 0, gem_idx;
    uint32 pon_id = 0, onu_id = 0;
    uint32 vlan = 0, cvlan = 0, svlan = 0;
    
    sys_snmp_msg *msg=NULL;
    
    msg=(sys_snmp_msg*)data;
    srv_port = (sw_service_port_tbl_t*)msg->msg;

    g_srv_port = g_Vport;
    for(index=0,count=0; index<V_PORT_MAX; index++){
        if(g_srv_port[srv_port->id].id != -1){
            //printf("%s[%d]:service port[ID=%d] is existed\n",__func__,__LINE__,srv_port->id);
            return  -1;
        }
    }
/**/
    sp_idx     = srv_port->id;
    gem_idx = srv_port->gem_idx;
    gem_id  = srv_port->gemport_id;
    pon_id  = srv_port->pon_id;
    onu_id    = srv_port->onu_id;
    vlan    = srv_port->vlan;    
    cvlan    = srv_port->cvlan;
    svlan    = srv_port->svlan;
/**/
    srv_func.serv_port_idx    = srv_port->id;
    srv_func.gem_idx        = srv_port->gem_idx;    
    srv_func.pon_id            = srv_port->pon_id;
    srv_func.onu_id            = srv_port->onu_id;
    srv_func.vlan            = srv_port->vlan;    
    srv_func.cvlan             = srv_port->cvlan;
    srv_func.svlan             = srv_port->svlan;
    srv_func.gemport_id        = srv_port->gemport_id;

    switch(srv_port->flag){
        case SW_VP_TRANSPARENT_ALL:
            rv = sw_service_port_transparent_all(&srv_func);
            break;
        case SW_VP_TRANSLATE_UNTAG_TO_SVLAN:
            if(g_switch_data.vlan.vlan_tab[svlan-1].state != TRUE){
                //printf("%s[%d]:svlan[%hhu] not existed\n",__func__,__LINE__,srv_func.svlan);
                return -1;
            }
            rv = sw_service_port_translate_untag_to_svlan(&srv_func);
            break;
        case SW_VP_TRANSLATE_VLAN_TO_SVLAN:
            if(g_switch_data.vlan.vlan_tab[vlan-1].state != TRUE){
                //printf("%s[%d]:vlan[%hhu] not existed\n",__func__,__LINE__,vlan);
                return -2;
            }
            else if(g_switch_data.vlan.vlan_tab[svlan-1].state != TRUE){
                //printf("%s[%d]:svlan[%hhu] not existed\n",__func__,__LINE__,srv_func.svlan);
                return -1;
            }
            rv = sw_service_port_translate_user_vlan_to_svlan(&srv_func);
            break;
        case SW_VP_TRANSLATE_VLAN_TO_CVLAN_SVLAN:
            if(g_switch_data.vlan.vlan_tab[vlan-1].state != TRUE){
                //printf("%s[%d]:vlan not existed\n",__func__,__LINE__);
                return -2;
            }
            else if(g_switch_data.vlan.vlan_tab[cvlan-1].state != TRUE){
                //printf("%s[%d]:cvlan not existed\n",__func__,__LINE__);
                return -3;
            }
            else if(g_switch_data.vlan.vlan_tab[svlan-1].state != TRUE){
                //printf("%s[%d]:svlan not existed\n",__func__,__LINE__);
                return -1;
            }
            rv = sw_service_port_translate_user_vlan_to_cvlan_svlan(&srv_func);
            break;
        default:
            break;            
    }
    
    PRINT_LOG(PRINT_DBG,"%s[%d]:set service port success\n",__func__,__LINE__);
    return rv;
}

int sw_snmp_ts_service_port_delete(void *data)
{
    int rv = 0;
    UINT16 service_port_idx;
    sw_service_port_tbl_t *srv_port=NULL,*g_srv_port=NULL;
    sys_snmp_msg *msg=NULL;
    
    msg=(sys_snmp_msg*)data;
    srv_port = (sw_service_port_tbl_t*)msg->msg;

    service_port_idx = srv_port->id;
    g_srv_port = g_Vport;
    if(g_srv_port[service_port_idx].id == -1){
        //printf("%s[%d]:service port[ID=%hu] not existed\n",__func__,__LINE__,service_port_idx);
        return -1;
    }
    rv = sw_service_port_delete_single(service_port_idx);
    
    PRINT_LOG(PRINT_DBG,"%s[%d]:delete service port,rv=%d\n",__func__,__LINE__,rv);
    return rv;
}

int sw_snmp_ts_port_statis_get(void *data)
{
    int rv=0,unit=0,shmid,port_index,index;
    sw_stat_val_t type;
    bcm_port_t    gport_id;
    snmp_ts_port_attr    *port_attr;
    sys_snmp_msg *msg;
    unsigned long long current_temp_in=0, current_temp_out=0;
    msg = (sys_snmp_msg*)data;

    msg->subcmd = SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MAX;
    shmid = shmget((key_t)KEY_SNMP_SWITCH_PORT_STATISTIC_GET,
            (SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MAX)*sizeof(snmp_ts_port_attr),IPC_CREAT|0666);
    if(-1 == shmid){
        PRINT_LOG(PRINT_DBG,"Get share memory failed");
        return -1;
    }
    port_attr = (snmp_ts_port_attr*)shmat(shmid,NULL,0);
    memset(port_attr,0,(SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MAX)*sizeof(snmp_ts_port_attr));
    if(-1 == port_attr){
        PRINT_LOG(PRINT_DBG,"Get share memory failed");
        return -1;
    }
    for(port_index=1; port_index<=SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MAX; port_index++){
	    gport_id = if_panel_to_sw(port_index);
	    for(type=0; type<ValCount_first; type++){
		    rv = bcm_stat_get(unit, gport_id, type, &port_attr[port_index-1].statis[type]);
		    if(rv){
			    PRINT_LOG(PRINT_DBG,"bcm_stat_get[%d][%u] failed",gport_id,type);
			    return rv;
		    }
	    }
	    for(index=type,type=IfInBroadcastPkts; type<ValCount_end && index<46; type++,index++){
		    rv = bcm_stat_get(unit, gport_id, type, &port_attr[port_index-1].statis[index]);
		    if(rv){
			    PRINT_LOG(PRINT_DBG,"bcm_stat_get[%d][%u] failed",gport_id,type);
			    return rv;
		    }
	    }
	    current_temp_in = port_attr[port_index-1].statis[0];
	    current_temp_out = port_attr[port_index-1].statis[6];

	    time_t current_time;
	    current_time = time(NULL);

	    if (current_time == ((time_t)-1))
	    {
		    return 1;
	    }
	    struct tm *local_time = localtime(&current_time);

	    if (local_time == NULL)
	    {
		    return 1;
	    }

	    double difference = difftime(current_time, portStatistics[port_index-1].lastCheckpointTime);
	    port_attr[port_index-1].inStreamRate = ((current_temp_in - portStatistics[port_index-1].inOctets)*8) / difference;
	    port_attr[port_index-1].outStreamRate = ((current_temp_out - portStatistics[port_index-1].outOctets)*8) / difference;
    }

    if(shmid!=-1 && port_attr!=-1 && port_attr!=NULL){
        shmdt(port_attr);
    }
    PRINT_LOG(PRINT_DBG,"Get port statistic success,shmid=%d",shmid);
    return rv;
}

int sw_snmp_ts_port_speed_get(void *data)
{
	int rv=0;
	int index,shmid;
	u32_t phy_port_id = 0;
	u32_t port_id = 0;
	u32_t speed = 0;
	u32_t link = 0;
	u32_t enable = 0;
	sw_port_attr  *attr;

	shmid = shmget((key_t)KEY_SNMP_SWITCH_ETHERNET_PORT_GET,(SYS_PORT_MAX)*sizeof(sw_port_attr),IPC_CREAT|0666);
	if(-1==shmid){
		PRINT_LOG(PRINT_VAL, "%s[%d]:Get share memory failed.\n",__func__,__LINE__);
		return -1;
	}
	attr = (sw_port_attr*)shmat(shmid,NULL,0);
	if(-1==attr){
		PRINT_LOG(PRINT_VAL, "%s[%d]:Get share memory failed.\n",__func__,__LINE__);
		return -1;
	}
	ForeachAllPort(port_id){                
		phy_port_id = if_panel_to_sw(port_id);            
		bcm_port_speed_get(0, phy_port_id, &speed);
		bcm_port_enable_get(0, phy_port_id, &enable);
		bcm_port_link_status_get(0, phy_port_id, &link);
		attr[port_id-1].link_speed = speed;
		attr[port_id-1].state = enable;
		attr[port_id-1].link_status = link;
	}
	if(-1!=shmid && -1!=attr && NULL!=attr){
		shmdt(attr);
	}

	return rv;
}

int sw_snmp_ts_eth_if_table_get(void *data)
{
    int rv=0;
    int index,shmid;
    u32_t phy_port_id = 0;
    u32_t port_id = 0;
    u32_t speed = 0;
    u32_t duplex = 0; 
    u32_t enable = 0;
    u32_t auto_neg = 0;
    u32_t tx_flow_ctrl = 0; 
    u32_t rx_flow_ctrl = 0;
    u32_t link = 0;
    u32_t mtu = 0;
    u32_t medium_mode = 0;
    sw_port_attr  *attr;

    shmid = shmget((key_t)KEY_SNMP_SWITCH_ETHERNET_PORT_GET,(SYS_PORT_MAX)*sizeof(sw_port_attr),IPC_CREAT|0666);
    if(-1==shmid){
        PRINT_LOG(PRINT_VAL, "%s[%d]:Get share memory failed.\n",__func__,__LINE__);
        return -1;
    }
    attr = (sw_port_attr*)shmat(shmid,NULL,0);
    if(-1==attr){
        PRINT_LOG(PRINT_VAL, "%s[%d]:Get share memory failed.\n",__func__,__LINE__);
        return -1;
    }
    
    ForeachAllPort(port_id){                
        phy_port_id = if_panel_to_sw(port_id);            
        bcm_port_speed_get(0, phy_port_id, &speed);
        bcm_port_duplex_get(0, phy_port_id, &duplex);
        bcm_port_enable_get(0, phy_port_id, &enable);
        bcm_port_autoneg_get(0, phy_port_id, &auto_neg);
        bcm_port_pause_get(0, phy_port_id, &tx_flow_ctrl, &rx_flow_ctrl);
        bcm_port_link_status_get(0, phy_port_id, &link);
        bcm_port_frame_max_get(0, phy_port_id, &mtu);
        bcm_port_medium_get(0,phy_port_id,&medium_mode);
        attr[port_id-1].link_speed = speed;
        attr[port_id-1].duplex = duplex;
        attr[port_id-1].state = enable;
        attr[port_id-1].auto_neg = auto_neg;
        attr[port_id-1].tx_flow_ctrl = tx_flow_ctrl;
        attr[port_id-1].rx_flow_ctrl = rx_flow_ctrl;
        attr[port_id-1].link_status = link;
        attr[port_id-1].mtu = mtu;
        attr[port_id-1].medium_mode = medium_mode;
        PRINT_LOG(PRINT_VAL, "port_id[%d] medium[%u] auto[%u] duplex[%u] speed[%u]", port_id,medium_mode,auto_neg,duplex,speed);        
    }

    if(-1!=shmid && -1!=attr && NULL!=attr){
        shmdt(attr);
    }

    return rv;
}

int sw_snmp_ts_eth_if_table_set(void *data)
{
    int rv=0;
    u32_t phy_port_id = 0;
    sw_port_attr *attr;
    sys_snmp_msg *msg;

    msg = (sys_snmp_msg*)data;
    attr  =(sw_port_attr*)msg->msg;

    phy_port_id = if_panel_to_sw(msg->subcmd);
    PRINT_LOG(PRINT_VAL, "%s[%d]:port[%u] phy_id[%u] extcmd[%u]\n",__func__,__LINE__,msg->subcmd,phy_port_id,msg->extcmd);
    switch(msg->extcmd){
        case 1:        //admin state            
            rv = bcm_port_enable_set(0, phy_port_id, attr->state);
            break;
        case 2:        //work mode
            rv = bcm_port_duplex_set(0, phy_port_id, attr->duplex);
	    if(rv){
		print_err("port duplex set failed. %d\n", rv);
                return RT_ERR;
	    }
            rv = bcm_port_autoneg_set(0, phy_port_id, attr->auto_neg);
	    if(rv){
                print_err("port auto neg set failed. %d\n", rv);
		return RT_ERR;
            }
            rv = bcm_port_speed_set(0, phy_port_id, attr->link_speed);
	    if(rv){
                print_err("port link speed set failed. %d\n", rv);
                return RT_ERR;
            }
            break;
        case 3:        //storm control
            rv = bcm_port_pause_set(0, phy_port_id, attr->tx_flow_ctrl, attr->rx_flow_ctrl);
            break;
        default :
            break;
    }
    if(rv)
        PRINT_LOG(PRINT_VAL, "%s[%d]:port[%u] set[%u] failed,rv=%d\n",__func__,__LINE__,phy_port_id,msg->extcmd,rv);
    return rv;
}

sw_snmp_ts_vlan_cap_get(void *data)
{
    ipc_t rv=0;
    int unit = 0;
    uint16 tpid;
    bcm_port_t port_id;
    snmp_ts_vlan_cap *vlan_cap;
    sys_snmp_msg *msg;

    msg = (sys_snmp_msg*)data;
    vlan_cap = (snmp_ts_vlan_cap*)msg->msg;

    port_id = if_panel_to_sw(vlan_cap->port_index);
    rv = bcm_port_tpid_get(unit, port_id, &tpid);
    if(rv){
        PRINT_LOG(PRINT_DBG,"bcm_port_tpid_get failed,port_id=%d",port_id);
    }else{
        vlan_cap->def_tpid = tpid;
    }
    
    return rv;
}

int sw_snmp_vlan_cap_set(void *data)
{
    ipc_t rv=0;
    int unit = 0;
    uint16 tpid;
    bcm_port_t port_id;
    snmp_ts_vlan_cap *vlan_cap;
    sys_snmp_msg *msg;

    msg = (sys_snmp_msg*)data;
    vlan_cap = (snmp_ts_vlan_cap*)msg->msg;

    port_id = if_panel_to_sw(vlan_cap->port_index);
    tpid = vlan_cap->def_tpid;
    rv = bcm_port_tpid_set(unit, port_id, tpid);
    if(rv){
        PRINT_LOG(PRINT_DBG,"bcm_port_tpid_set failed,port_id=%d",port_id);
    }
    
    return rv;
}

extern trunk_config_t * g_gpb_trunk[MAX_TRUNK_GROUP];
int sw_snmp_link_aggregation_get(void* data)
{
    int index,count=0,shmid;
    trunk_config_t *vt = NULL;
    sys_snmp_msg *msg;
    link_aggregation_msg *link_aggr_info;

    msg = (sys_snmp_msg*)data;
    link_aggr_info = (link_aggregation_msg*)msg->msg;    
    //printf("%s[%d]:Going to get trunk group info\n",__func__,__LINE__);
    for(index=0; index<MAX_TRUNK_GROUP; index++){
        if(g_gpb_trunk[index] != NULL){
            count++;
            //printf("%s[%d]:id[%d] existed,address=%p\n",__func__,__LINE__,g_gpb_trunk[index]->index,g_gpb_trunk[index]);
        }
    }

    msg->subcmd = count;
    if(count == 0)  //no trunk group existed
        return 0;
    
    vt = (trunk_config_t *)get_share_memory(&shmid, (key_t)KEY_SNMP_SW_TRUNK_GET, count*sizeof(trunk_config_t));
    memset(vt,0x0,count*sizeof(trunk_config_t));

    for(index=0,count=0; index<MAX_TRUNK_GROUP; index++){
        //printf("%s[%d]:index=%d,address=%p\n",__func__,__LINE__,index,g_gpb_trunk[index]);
        if(g_gpb_trunk[index] != NULL){
            //printf("%s[%d]:index=%d,count=%d,id=%d\n",__func__,__LINE__,index,count,g_gpb_trunk[index]->index);
            memcpy(&vt[count++],g_gpb_trunk[index],sizeof(trunk_config_t));
        }
    }

    if(-1 != shmid && -1 != vt)
        share_memory_remove(vt);

    return 0;
}

//Add by sammy@2018/10/24
int sw_snmp_mac_static_addr_add(sw_mac_addr_tab *tab)
{
    bcm_l2_addr_t l2addr, l2addrTemp;
    u32_t port_phy_id = 0;
    int rc = 0;

    memset(&l2addr, 0, sizeof (bcm_l2_addr_t));
    memcpy(l2addr.mac, tab->mac.addr, sizeof (sal_mac_addr_t));
    l2addr.vid = tab->vlan_id;

    l2addr.flags |= BCM_L2_STATIC;
	
    port_phy_id = if_panel_to_sw(tab->port_id);
    l2addr.port = port_phy_id;
	PRINT_LOG(PRINT_VAL, "l2addr.port=%d port_id=%d", l2addr.port, tab->port_id);
    if (memcmp(&tab->mac, &g_switch_data.eth0, 6) == 0)
        rc = SW_E_MAC_IS_SYS;

    if ((rc = bcm_l2_addr_get(0, l2addr.mac, l2addr.vid, &l2addrTemp)) != BCM_E_NONE){
        if ((rc = bcm_l2_addr_add(0, &l2addr)) != BCM_E_NONE) { 
            print_err("bcm add l2 mac addr failed. %s", bcm_errmsg(rc));
            return rc;
        }
    }else{
        if((l2addrTemp.flags&BCM_L2_STATIC)==0){
            if ((rc = bcm_l2_addr_add(0, &l2addr)) != BCM_E_NONE){
                print_err("bcm add l2 mac addr failed. %s", bcm_errmsg(rc));
                return rc;
            }
        }else{
            if(((l2addrTemp.flags&BCM_L2_DISCARD_SRC)!=0)
                &&((l2addrTemp.flags&BCM_L2_DISCARD_DST)!=0)){
                rc = SW_E_MAC_BLACK_HOLE;
            }else{
                if(l2addr.port != l2addrTemp.port)  {                   
                    if ((rc = bcm_l2_addr_add(0, &l2addr)) != BCM_E_NONE){
                         print_err("bcm add l2 mac addr failed. %s", bcm_errmsg(rc));
                         return rc;
                    }
                }else
                    rc=SW_E_MAC_EXISTS;    
            }
        }
    }
    return rc;
}

int sw_snmp_mac_static_addr_del(sw_mac_addr_tab *tab)
{
    int rc = 0;

    if (memcmp(&tab->mac, &g_switch_data.eth0, 6) == 0)
        rc = SW_E_MAC_IS_SYS;
    if ((rc = bcm_l2_addr_delete(0, &tab->mac, tab->vlan_id)) != BCM_E_NONE)
        rc = RT_ERR;

    return rc;
}


ipc_t sw_snmp_cmd(int resp_mod, int cmd, char *data, int len)
{
    ipc_t rc = IPC_OK;
    
    sys_snmp_msg *msg = NULL;
    msg = (sys_snmp_msg *)data;
    sw_mac_show_arg mac_arg;
	port_mng *port_msg = NULL;
    int shmid = 0;
    
    //check data length    
    if(len != sizeof(sys_snmp_msg)){
        print_err("unknown length, %d \r\n", len);
        return IPC_ERR_LEN;
    }
    
     memset(&mac_arg, 0x00, sizeof(mac_arg));
    
    //PRINT_LOG(PRINT_VAL,"%d", msg->rsv);
    //PRINT_LOG(PRINT_DBG, "sys_snmp_msg->action[%d]", msg->action);
    switch(msg->action){
        case CMD_SWITCH_SNMP_PORT_VLAN_TABLE_GET:
            rc = sw_snmp_port_def_vlan_prio_state_get((void*)msg);
            ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sys_snmp_msg), &rc);
            break;
        case CMD_SWITCH_SNMP_PORT_VLAN_TABLE_SET:
            rc = sw_snmp_port_def_vlan_prio_state_set((void*)msg);
            break;
        case CMD_SWITCH_SNMP_TS_VLAN_MEMBER_GET:
            rc = sw_snmp_ts_vlan_merber_pbmp_get((void*)msg);
            ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sys_snmp_msg), &rc);
            break;
        case CMD_SWITCH_SNMP_TS_VLAN_MEMBER_SET:
            rc = sw_snmp_vlan_member_pbmp_set((void*)msg);
            break;
        case CMD_SWITCH_SNMP_TS_VLAN_MEMBER_SINGLE_CREATE:
            rc = sw_snmp_vlan_member_table_single_create((void*)msg);
            break;
        case CMD_SWITCH_SNMP_TS_VLAN_MEMBER_CREATE:
            rc = sw_snmp_vlan_member_table_create((void*)msg);
            break;
        case CMD_SWITCH_SNMP_TS_VLAN_MEMBER_DELETE:
            rc = sw_snmp_vlan_member_table_delete((void*)msg);
            break;
        case CMD_SWITCH_SNMP_TS_VLAN_CAP_GET:
            rc = sw_snmp_ts_vlan_cap_get((void*)msg);
            ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sys_snmp_msg), &rc);
            break;
        case CMD_SWITCH_SNMP_TS_VLAN_CAP_SET:
            rc = sw_snmp_vlan_cap_set((void*)msg);
            break;
        case CMD_SWITCH_SNMP_SERVICE_PORT_GET:
            rc = sw_snmp_ts_service_port_get((void*)msg);
            ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sys_snmp_msg), &rc);
            break;
        case CMD_SWITCH_SNMP_SERVICE_PORT_SET:
            rc = sw_snmp_ts_service_port_set((void*)msg);
            break;
        case CMD_SWITCH_SNMP_SERVICE_PORT_DELETE:
            rc = sw_snmp_ts_service_port_delete((void*)msg);
            break;
        case CMD_SWITCH_SNMP_PORT_STATIS_GET:
            rc = sw_snmp_ts_port_statis_get((void*)msg);
            ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sys_snmp_msg), &rc);
            break;
        case CMD_SWITCH_SNMP_PORT_SPEED_GET:
            rc = sw_snmp_ts_port_speed_get((void*)msg);
            ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sys_snmp_msg), &rc);
	    break;
        case CMD_SWITCH_SNMP_ETH_IF_TABLE_GET:
            rc = sw_snmp_ts_eth_if_table_get((void*)msg);
            ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sys_snmp_msg), &rc);
            break;
        case CMD_SWITCH_SNMP_ETH_IF_TABLE_SET:
            rc = sw_snmp_ts_eth_if_table_set((void*)msg);
            ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sys_snmp_msg), &rc);
            break;
        //Add by sammy for snmp trunk @2018/9/29
        case CMD_SWITCH_SNMP_TRUNK_GET:
            rc = sw_snmp_link_aggregation_get(data);
            ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(link_aggregation_msg), &rc);
            rc = RT_HAS_SEND_ACK;            
            break;
        //Add by sammy for snmp show mac @2018/10/23
        case CMD_SWITCH_SNMP_MAC_ADDR_GET:
            mac_arg.in = (sw_mac_addr_tab *)msg->msg;
            mac_arg.out = get_share_memory(&shmid, (key_t)KEY_SNMP_SW_GET_MAC_ADDR
                            , SW_MACADDR_ENTRY_MAX_NUM*sizeof(sw_mac_addr_tab));
            rc = bcm_l2_traverse(0, sw_mac_addr_get, &mac_arg);
            msg->action = mac_arg.count;
            msg->subcmd = mac_arg.out->port_id;
            ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sys_snmp_msg), &rc);
            rc = RT_HAS_SEND_ACK;        
            share_memory_remove(mac_arg.out);
            break;
        case CMD_SWITCH_SNMP_MAC_STATIC_ADDR_ADD:
            rc = sw_snmp_mac_static_addr_add(msg->msg);
            break;
        case CMD_SWITCH_SNMP_MAC_STATIC_ADDR_DEL:
            rc = sw_snmp_mac_static_addr_del(msg->msg);
            break;
		//Add by witter@2019/01/14
		case CMD_SWITCH_SNMP_PORT_TABLE_GET:
            port_msg = get_share_memory(&shmid, (key_t)KEY_SNMP_PORT_TALE_GET
                , SYS_PORT_MAX*sizeof(port_mng));
			if(port_msg){
				memcpy(port_msg,g_switch_data.port_tab,SYS_PORT_MAX*sizeof(port_mng));		
			}else{
				rc = IPC_ERR_MEM;
			}

			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sys_snmp_msg), &rc);
            rc = RT_HAS_SEND_ACK;      
            share_memory_remove(port_msg);
			break;
        case CMD_SWITCH_SNMP_RELOAD_CONFIG:
            rc = sw_snmp_reload_config();
            break;
        case CMD_SWITCH_SNMP_RESTORE_DEFAULT:
            rc = sw_snmp_restore_default();
            break;
			
        default:
            print_debug("unknown command, %d\n", msg->action);
            break;
    }

    return rc;
}

int show_sw_ts_port_statis_get(void *data)
{

	int rv=0,unit=0,port_index,fd;        
     sw_stat_val_t type;
	bcm_port_t    gport_id;
	unsigned long long in_temp=0;
	unsigned long long temp=0;
	const char *filename = "/tmp/ratepkt.tmp";
	FILE* file;
	char time_str[50];
            
	sleep(15);  //Waiting for the app process. 
	while(1)
	{
		system("rm /tmp/ratepkt.tmp  -rf");
		file = fopen(filename, "w");
		if (file == NULL) {
			perror("Error opening file");
			return 1;
		}
		fd = fileno(file);
		if (flock(fd, LOCK_EX) == -1) {
			perror("Error acquiring lock");
			fclose(file);
			return  -1;
		}
		memset(&portStatistics, 0x00,sizeof(packet_rate_table_mng)* (SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MAX));
		for(port_index=1; port_index<=SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MAX; port_index++)
		{
			type = 0; //InOctets
			gport_id = if_panel_to_sw(port_index);
			rv = bcm_stat_get(unit, gport_id, type, &in_temp);
			if(rv)
			{
				flock(fd, LOCK_UN);
				fclose(file);
				PRINT_LOG(PRINT_DBG,"bcm_stat_get[%d][%u] failed",gport_id,type);
				return rv;
			}
			type = 6; //outOctets
			rv = bcm_stat_get(unit, gport_id, type, &temp);
			
			if(rv)
			{
				flock(fd, LOCK_UN);
				fclose(file);
				PRINT_LOG(PRINT_DBG,"bcm_stat_get[%d][%u] failed",gport_id,type);
				return rv;
			}
			portStatistics[port_index-1].inOctets = in_temp;
			portStatistics[port_index-1].outOctets = temp;
			
            
			fprintf(file, "Port %d - Last Checkpoint In Octet in:%llu\n", port_index, portStatistics[port_index-1].inOctets);
			fprintf(file, "Port %d - Last Checkpoint In Octet:%llu\n", port_index, portStatistics[port_index-1].outOctets);
			time_t current_time;
			current_time = time(NULL);

			if (current_time == ((time_t)-1))
			{
				flock(fd, LOCK_UN);
				fclose(file);
				return 1;
			}
			struct tm *local_time = localtime(&current_time);

			if (local_time == NULL)
			{
				flock(fd, LOCK_UN);
				fclose(file);
				return 1;
			}
			portStatistics[port_index-1].lastCheckpointTime = current_time;
             fprintf(file, "Port %d - Last Checkpoint In seconds:%d\n",port_index,current_time);
			fprintf(file, "Port %d - Last Checkpoint In time:%s\n",port_index,asctime(localtime(&current_time)));
                     
               
		}
		flock(fd, LOCK_UN);
		fclose(file);
		sleep(20); // Packet-capturing every 20 seconds
	}
	print_err("[Error] , trace thread  close!");
	pthread_exit(0);
}

void sw_inoutoctet_init(void)
{
	
        int i;
	util_thread_mgmt * inoctet_thread;
        
	inoctet_thread = (util_thread_mgmt *)util_thread_create(
			show_sw_ts_port_statis_get, " inoctet thread", 50);
	return;
}

bool snmp_get_status(void)
{
        int rv,pid = 0;
        char ts_pid_file[256] = {0};
        snprintf(ts_pid_file, sizeof(ts_pid_file), "%s", PATH_SNMPD_PID);

        pid = snmpd_pid_cout(ts_pid_file);
        if(pid == 0){
            return FALSE;
        } else {
            return TRUE;
        }
}

int update_snmpd_pid(const char *pid_file_path)
{
    FILE *fp, *pid_fp;
    char line[256];
    int pid = 0;

    fp = popen("ps -e | grep snmpd | grep -v grep", "r");
    if (fp == NULL)
    {
        print_debug("popen failed");
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        if (sscanf(line, "%d", &pid) == 1 && pid > 0)
            break;
    }
    pclose(fp);

    pid_fp = fopen(pid_file_path, "w");
    if (pid_fp == NULL)
    {
        print_debug("Failed to open PID file");
        return -1;
    }
    fprintf(pid_fp, "%d\n", pid);
    fclose(pid_fp);

    return pid;
}

int snmpd_pid_cout (char *path)
{
        FILE *fp;
        int rv, pid = 0;
        char line_data_buf[256]= {0};

        rv = update_snmpd_pid(path);
        if (rv == -1)
                print_debug("Updating SNMP PID error. ");

        fp = fopen (path, "r");
        if(fp != NULL){
            while(fgets(line_data_buf, sizeof(line_data_buf) -1 , fp)){
                   pid = atoi(line_data_buf);
                   if(pid != 0)
                       break;
            }
            fclose (fp);
            fp = NULL;
        }
        return pid;
}

int cmd_exec_ts(const char *cmd)
{
        int rc = 0; 
        FILE *fp;
        char result_buf[512];
        fp = popen(cmd, "r");
        if(NULL == fp){
            return 9;
        }
        rc = pclose(fp);
        return rc;
}

int sw_snmp_reload_config()
{
        char cmd_buf[256];
        int rc = 0;
        int pid = 0;

        if(snmp_get_status() != TRUE){
            print_debug("SNMP Status is disabled, Please enable SNMP for reload config \r\n");
            return CMD_SUCCESS;
        }

        char ts_pid_file[256] = {0};
        snprintf(ts_pid_file, sizeof(ts_pid_file), "%s", PATH_SNMPD_PID);
        pid = snmpd_pid_cout(ts_pid_file);

        if(pid == 0){
            print_debug("Error: Operation fail \r\n");
            goto EXIT_CMD;
        }

        memset(cmd_buf, 0x00, sizeof(cmd_buf));
        sprintf(cmd_buf, "kill -9 %d", pid);
        rc = cmd_exec_ts(cmd_buf);

        if(rc){
            if(rc == 9){
                print_debug("Error: Operation fail \r\n");
            } else { 
                print_debug("Error: Operation fail \r\n");
            }

        goto EXIT_CMD;
        }

        memset(cmd_buf, 0x00, sizeof(cmd_buf));
        sprintf(cmd_buf, "%s", SNMPD_START_CMD);

        rc = cmd_exec_ts(cmd_buf);
        if(rc){
            if(rc == 9){
                print_debug("Error: Operation fail \r\n");
            } else {
                print_debug("Error: Operation fail \r\n");
            }

        goto EXIT_CMD;
        }

        usleep(1000 * 300);
        print_debug("Reload New Config Success! \r\n");


        EXIT_CMD:
           return CMD_SUCCESS;   
}

int sw_snmp_restore_default() 
{
        char cmd_buf[256];
        int rc = 0;
        int pid = 0;
        char ts_pid_file[256] = {0};
        snprintf(ts_pid_file, sizeof(ts_pid_file), "%s", PATH_SNMPD_PID);
        pid = snmpd_pid_cout(ts_pid_file);

        if(pid == 0){
            print_debug("Error: Operation fail \r\n");
            goto EXIT_CMD;
        }

        memset(cmd_buf, 0x00, sizeof(cmd_buf));
        sprintf(cmd_buf, "kill -9 %d", pid);
        rc = cmd_exec_ts(cmd_buf);

        if(rc){
            if(rc == 9){
                print_debug("Error: Operation fail \r\n");
            } else {
                print_debug("Error: Operation fail \r\n");
            }
            goto EXIT_CMD;
        }

        memset(cmd_buf, 0x00, sizeof(cmd_buf));
        sprintf(cmd_buf, "%s", SNMPD_START_CMD);
        rc = cmd_exec_ts(cmd_buf);

        if(rc){
            if(rc == 9){
                print_debug("Error: Operation fail \r\n");
            } else {
                print_debug("Error: Operation fail \r\n");
            } 
            goto EXIT_CMD;
        }

        memset(cmd_buf, 0x00, sizeof(cmd_buf));
        sprintf(cmd_buf, "%s", SNMPD_START_CMD);
        rc = cmd_exec_ts(cmd_buf);

        if(rc){
            if(rc == 9){
                print_debug("Error: Operation fail \r\n");
            } else {
                print_debug("Error: Operation fail \r\n");
            }
            goto EXIT_CMD;
        }

        usleep(1000 * 300);
        print_debug("Restore Default Config Success! \r\n");

        EXIT_CMD:
           return CMD_SUCCESS;
}



