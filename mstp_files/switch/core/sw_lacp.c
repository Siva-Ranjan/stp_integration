/*
 * FileName:         -sw_lacp.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           King Zhu,  Date: 2018-03-20
 * 
 */



#include <app_types.h>
#include <ipc_global.h>
#include <port_parse.h>
#include <log.h>
#include <app_global.h>

#include <bcm/types.h>
#include <bcm/error.h>
#include <bcm/vlan.h>
#include <bcm/mcast.h>
#include <soc/types.h>
#include <bcm/tx.h>
#include <bcm/link.h>
#include <bcm/port.h>
#include <bcm/switch.h>
#include <appl/diag/dport.h>
#include <appl/diag/shell.h>
#include <shared/bsl.h>
#include <bcm/error.h>
#include <bcm/trunk.h>
#include <bcm_int/esw/port.h>
#include <bcm/stack.h>
#include <bcm/debug.h>
#include <time_stamp.h>
#include <switch.h>
#include <switch_err.h>
#include <sw_link_aggregation.h>
#include <sw_lacp.h>
#include <alarm/alarm_core.h>
#include <sw_rstp.h>


extern switch_mng g_switch_data;
extern trunk_config_t  back_g_gpb_trunk[MAX_TRUNK_GROUP];
extern  LINK_AGGREGATION_MODE link_aggregation_mode;
extern trunk_config_t * g_gpb_trunk[MAX_TRUNK_GROUP];

static lacp_cfg_info_t lacp_info;
lacp_group_info_t lacp_static_group[SYS_UPLINK_PORT_MAX] = {0};
static lacp_port_info lacp_port[SYS_UPLINK_PORT_MAX];
static bcm_field_group_t link_aggregation_fp_group ;
static int link_aggregation_fp_entry;
static bcm_policer_t g_lacp_protocol_policer = -1;


void print_lacp_pkt_info(Lac_pdu *pdu)
{
    int i =0;
    printf("==============================================================\r\n");
    printf("slow_addr : %02x:%02x:%02x:%02x:%02x:%02x \r\n"
            ,pdu->slow_protocols_address[0]
            ,pdu->slow_protocols_address[1]
            ,pdu->slow_protocols_address[2]
            ,pdu->slow_protocols_address[3]
            ,pdu->slow_protocols_address[4]
            ,pdu->slow_protocols_address[5]);

    printf("src_addr  : %02x:%02x:%02x:%02x:%02x:%02x \r\n"
            ,pdu->src_address[0]
            ,pdu->src_address[1]
            ,pdu->src_address[2]
            ,pdu->src_address[3]
            ,pdu->src_address[4]
            ,pdu->src_address[5]);

    printf("ethertype : 0x%04x \r\n",pdu->ethertype);
    printf("subtype   : 0x%x \r\n",pdu->protocol_subtype);
    printf("version   : 0x%x \r\n",pdu->protocol_version);
    printf("\r\n");

    printf("actor   :\r\n");
    printf("tlv               : 0x%x \r\n",pdu->tlv_type1);
    printf("len               : 0x%x \r\n",pdu->actor_len);
    printf("system_priority   : %u \r\n",pdu->actor.system_priority);
    printf("addr              : %02x:%02x:%02x:%02x:%02x:%02x \r\n"
                ,pdu->actor.addr[0]
                ,pdu->actor.addr[1]
                ,pdu->actor.addr[2]
                ,pdu->actor.addr[3]
                ,pdu->actor.addr[4]
                ,pdu->actor.addr[5]);
    printf("key               : %u \r\n",pdu->actor.key);
    printf("port_priority     : %u \r\n",pdu->actor.port_priority);
    printf("port_id           : %u \r\n",pdu->actor.port_no);
    printf("state             : 0x%x \r\n",pdu->actor.state);
    printf("reserved          : 0x%x  0x%x  0x%x\r\n"
                                    ,pdu->actor.reserved[0]
                                    ,pdu->actor.reserved[1]
                                    ,pdu->actor.reserved[2]);

    printf("partner   :\r\n");
    printf("tlv               : 0x%x \r\n",pdu->tlv_type2);
    printf("len               : 0x%x \r\n",pdu->partner_len);
    printf("system_priority   : %u \r\n",pdu->partner.system_priority);
    printf("addr              : %02x:%02x:%02x:%02x:%02x:%02x \r\n"
                ,pdu->partner.addr[0]
                ,pdu->partner.addr[1]
                ,pdu->partner.addr[2]
                ,pdu->partner.addr[3]
                ,pdu->partner.addr[4]
                ,pdu->partner.addr[5]);
    printf("key               : %u \r\n",pdu->partner.key);
    printf("port_priority     : %u \r\n",pdu->partner.port_priority);
    printf("port_id           : %u \r\n",pdu->partner.port_no);
    printf("state             : 0x%x \r\n",pdu->partner.state);
    printf("reserved          : 0x%x  0x%x  0x%x\r\n"
                                    ,pdu->partner.reserved[0]
                                    ,pdu->partner.reserved[1]
                                    ,pdu->partner.reserved[2]);

    printf("collector   :\r\n");
    printf("tlv               : 0x%x \r\n",pdu->tlv_type3);    
    printf("len               : 0x%x \r\n",pdu->clt_len);
    printf("clt_max_delay     : 0x%x \r\n",pdu->clt_max_delay);
    printf("reserved          : 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x\r\n"
                                        ,pdu->clt_reserved[0]
                                        ,pdu->clt_reserved[1]
                                        ,pdu->clt_reserved[2]
                                        ,pdu->clt_reserved[3]
                                        ,pdu->clt_reserved[4]
                                        ,pdu->clt_reserved[5]
                                        ,pdu->clt_reserved[6]
                                        ,pdu->clt_reserved[7]
                                        ,pdu->clt_reserved[8]
                                        ,pdu->clt_reserved[9]
                                        ,pdu->clt_reserved[10]
                                        ,pdu->clt_reserved[11]);

    printf("tmt   :\r\n");
    printf("tmt               : 0x%x \r\n",pdu->tmt);    
    printf("tmt_len           : 0x%x \r\n",pdu->tmt_len);

    Foreach(i, 0, 50)
    {   
        printf("%02x ",pdu->reserved[i]);

    }                                  
    printf("\r\n");

    printf("==============================================================\r\n");

}


void print_lacp_port_info(lacp_port_info *p)
{
    int i =0;
    printf("==============================================================\r\n");

    printf("group_id         : %u \r\n",p->group_id);
    printf("port_id          : %u \r\n",p->port_id);
    printf("current_while    : %u \r\n",p->current_while);
    printf("port_state       : %u \r\n",p->port_state);

    printf("actor   :\r\n");

    printf("system_priority   : %u \r\n",p->actor.system_priority);
    printf("addr              : %02x:%02x:%02x:%02x:%02x:%02x \r\n"
                ,p->actor.addr[0]
                ,p->actor.addr[1]
                ,p->actor.addr[2]
                ,p->actor.addr[3]
                ,p->actor.addr[4]
                ,p->actor.addr[5]);
    printf("key               : %u \r\n",p->actor.key);
    printf("port_priority     : %u \r\n",p->actor.port_priority);
    printf("port_id           : %u \r\n",p->actor.port_no);
    printf("state             : 0x%x \r\n",p->actor.state);
    printf("reserved          : 0x%x  0x%x  0x%x\r\n"
                                    ,p->actor.reserved[0]
                                    ,p->actor.reserved[1]
                                    ,p->actor.reserved[2]);

    printf("partner   :\r\n");
    printf("system_priority   : %u \r\n",p->partner.system_priority);
    printf("addr              : %02x:%02x:%02x:%02x:%02x:%02x \r\n"
                ,p->partner.addr[0]
                ,p->partner.addr[1]
                ,p->partner.addr[2]
                ,p->partner.addr[3]
                ,p->partner.addr[4]
                ,p->partner.addr[5]);
    printf("key               : %u \r\n",p->partner.key);
    printf("port_priority     : %u \r\n",p->partner.port_priority);
    printf("port_id           : %u \r\n",p->partner.port_no);
    printf("state             : 0x%x \r\n",p->partner.state);
    printf("reserved          : 0x%x  0x%x  0x%x\r\n"
                                    ,p->partner.reserved[0]
                                    ,p->partner.reserved[1]
                                    ,p->partner.reserved[2]);


    printf("==============================================================\r\n");

}














int sw_lacp_sys_priority_set(unsigned int value)
{
    int i;
    /*
    if(link_aggregation_mode != LINK_AGGREGATION_MODE_LACP){
        print_err("[Error] : trunk mode is not lacp!");
        return SW_E_TRUNK_MODE_NO_MATCH;
    }
    */
    
    lacp_info.sys_priority = (u16_t)  value;
    print_debug("[Debug] sys_priority = %u",lacp_info.sys_priority);

    Foreach(i, 0, SYS_UPLINK_PORT_MAX)
    {
        lacp_port[i].actor.system_priority = value; 
        print_debug("[Debug] actor.system_priority = %u",lacp_port[i].actor.system_priority );
    }
    
    return RT_OK;
    
}

int sw_lacp_port_para_set(LACP_PORT_PARA_TYPE   para_type,unsigned int para_value,unsigned int port_id)
{
    int index;
    /*
    if(link_aggregation_mode != LINK_AGGREGATION_MODE_LACP){
        print_err("[Error] : trunk mode is not lacp!");
        return SW_E_TRUNK_MODE_NO_MATCH;
    }
    */
    index = port_id - 1;
    
    if(LACP_PORT_KEY == para_type){
        lacp_info.port_info[index].admin_key = (Key) para_value;
        print_debug("port_id = %d, admin_key = %u , index %d ",port_id,lacp_info.port_info[index].admin_key,index);
        lacp_port[index].actor.key = para_value; 
    }else if(LACP_PORT_PRIO == para_type){
        lacp_info.port_info[index].port_priority = (Int16) para_value;
        print_debug("port_id = %d, port_priority = %u",port_id,lacp_info.port_info[index].port_priority);

        lacp_port[index].actor.port_priority = para_value; 
        print_debug("[Debug] actor.port_priority = %u",lacp_port[index].actor.port_priority );
    }else if(LACP_PORT_ABLILTE == para_type){
        lacp_info.port_info[index].ability = (Octet) para_value;
        print_debug("port_id = %d, ability = %u",port_id,lacp_info.port_info[index].ability);
    }else if(LACP_PORT_TIME == para_type){
        lacp_info.port_info[index].port_timeout = (LACP_TIMEOUT) para_value;
        print_debug("port_id = %d, port_timeout = %u",port_id,lacp_info.port_info[index].port_timeout);

        print_debug("[Debug] actor.state = 0x%x",lacp_port[index].actor.state);
        if(LACP_TIMEOUT_SHORT == para_value)
            lacp_port[index].actor.state.lacp_timeout = 1; 
        else
            lacp_port[index].actor.state.lacp_timeout = 0; 
        print_debug("[Debug] actor.state = 0x%x",lacp_port[index].actor.state);
    }
    
    return RT_OK;
    
}


int sw_lacp_port_para_set_all_by_port(link_aggregation_msg *data)
{
    int index,port_id;
    link_aggregation_msg msg;
    if(!data){
        print_err("[Error] : set_all_by_port fail!");
        return IPC_ERROR;
    }
    /*
    if(link_aggregation_mode != LINK_AGGREGATION_MODE_LACP){
        print_err("[Error] : trunk mode is not lacp!");
        return SW_E_TRUNK_MODE_NO_MATCH;
    }
    */
    memcpy(&msg, data, sizeof(link_aggregation_msg));
    
    port_id = msg.port_id;
    index = port_id - 1 - SYS_PON_PORT_MAX;
print_debug("port id %d , index value %d \r\n",port_id,index);
        
    lacp_info.port_info[index].ability = (unsigned char) msg.para_value;
    //print_debug("port_id = %d, ability = %u",port_id,lacp_info.port_info[index].ability);
    lacp_info.port_info[index].port_timeout = (LACP_TIMEOUT) msg.para_value1;
    //print_debug("port_id = %d, port_timeout = %u",port_id,lacp_info.port_info[index].port_timeout);
    lacp_info.port_info[index].admin_key = (Key) msg.para_value2;
    //print_debug("port_id = %d, admin_key = %u",port_id,lacp_info.port_info[index].admin_key);
    lacp_info.port_info[index].port_priority = (Int16) msg.para_value3;
    //print_debug("port_id = %d, port_priority = %u",port_id,lacp_info.port_info[index].port_priority);

    return RT_OK;
    
}


int sw_lacp_static_group_creat(link_aggregation_msg *data)
{
    int index,port_id;
    link_aggregation_msg msg;
    if(!data){
        print_err("[Error] : sw_lacp_static_group_set fail!");
        return IPC_ERROR;
    }
    /*
    if(link_aggregation_mode != LINK_AGGREGATION_MODE_LACP){
        print_err("[Error] : trunk mode is not lacp!");
        return SW_E_TRUNK_MODE_NO_MATCH;
    }
    */
    memcpy(&msg, data, sizeof(link_aggregation_msg));
    
    index = msg.trunk_id-1;
    lacp_static_group[index].index   = msg.trunk_id;
    lacp_static_group[index].psc     = msg.trunk_rtag;
    if( LACP_STATIC_ACTIVE == msg.para_value)
        lacp_static_group[index].group_mode     = LACP_STATIC_ACTIVE;
    else
        lacp_static_group[index].group_mode     = LACP_STATIC_PASSIVE;
    print_debug("index=%d, psc=%d, group_mode=%d"
                    ,lacp_static_group[index].index
                    ,lacp_static_group[index].psc
                    ,lacp_static_group[index].group_mode);

    /*
    int i;
    Foreach(i, 0, MAC_ADDR_SIZE)
    {       
        printf("group: %d  trunk=%d, psc=%d,  port=0x%x\r\n"
                , i+1
                , back_g_gpb_trunk[i].index 
                , back_g_gpb_trunk[i].psc
                , back_g_gpb_trunk[i].pbmp);
    }
    */
    return RT_OK;
    
}

int sw_lacp_static_group_modify(link_aggregation_msg *data)
{
    int index,port_id;
    link_aggregation_msg msg;
    if(!data){
        print_err("[Error] : sw_lacp_static_group_set fail!");
        return IPC_ERROR;
    }
    /*
    if(link_aggregation_mode != LINK_AGGREGATION_MODE_LACP){
        print_err("[Error] : trunk mode is not lacp!");
        return SW_E_TRUNK_MODE_NO_MATCH;
    }
    */
    memcpy(&msg, data, sizeof(link_aggregation_msg));
    
    index = msg.trunk_id-1;
    if(lacp_static_group[index].index != msg.trunk_id){
        print_err("[Error] : The gruop is not exist!");
        return SW_E_TRUNK_EXIST;
    }
    lacp_static_group[index].index   = msg.trunk_id;
    lacp_static_group[index].psc     = msg.trunk_rtag;
    if( LACP_STATIC_ACTIVE == msg.para_value)
        lacp_static_group[index].group_mode     = LACP_STATIC_ACTIVE;
    else
        lacp_static_group[index].group_mode     = LACP_STATIC_PASSIVE;
    print_debug("index=%d, psc=%d, group_mode=%d"
                    ,lacp_static_group[index].index
                    ,lacp_static_group[index].psc
                    ,lacp_static_group[index].group_mode);

    
    return RT_OK;
    
}

int sw_lacp_static_group_delete(link_aggregation_msg *data)
{
    int index,i;
    UID_STP_STATE_T stp_state;
    int vlan_id=0;
    int rv=0;
    int rc = RT_OK;
    uint8_t trunk_cmd_str[256]={0};
    int phy_portId;
    link_aggregation_msg msg;
    if(!data){
        print_err("[Error] : sw_lacp_static_group_delete fail!");
        return IPC_ERROR;
    }
    /*
    if(link_aggregation_mode != LINK_AGGREGATION_MODE_LACP){
        print_err("[Error] : trunk mode is not lacp!");
        return SW_E_TRUNK_MODE_NO_MATCH;
    }
    */
    memcpy(&msg, data, sizeof(link_aggregation_msg));
    BitmapClearBit(&g_switch_data.rstp.enable_ports, (msg.trunk_id+LACP_TRUNK_MAX)-1);
    STP_IN_enable_port ((msg.trunk_id+6), FALSE);//Disable trunk

    index = msg.trunk_id-1;
    if(0 == lacp_static_group[index].index){
        return RT_OK;
    }

  
    print_debug("index=%d, psc=%d, group_mode=%d"
                    ,lacp_static_group[index].index
                    ,lacp_static_group[index].psc
                    ,lacp_static_group[index].group_mode);
    Foreach(i, 0, SYS_UPLINK_PORT_MAX)
    { 
        //print_debug("lacp_port[i].group_id =%d",lacp_port[i].group_id);
        if(lacp_port[i].group_id == msg.trunk_id){
            sw_lacp_default_port_partner_info(&lacp_port[i]);
            lacp_port[i].group_id = 0;
	if(g_switch_data.rstp.rstp_enable_flag){// Reinitializing port to keep in sync
    STP_IN_force_reinit_port(i+1);
        }
    }
}

    
    memset(trunk_cmd_str, 0x00, sizeof(trunk_cmd_str));
#if defined(GPON_16_SUPPORT)
    sprintf(trunk_cmd_str, "trunk remove Id=%d Pbmp=ge10,ge11,ge12,ge13,xe0,xe1"
                        , lacp_static_group[index].index);
#else
    sprintf(trunk_cmd_str, "trunk remove Id=%d Pbmp=ge8,ge9,ge10,ge11,xe0,xe1"
                        , lacp_static_group[index].index);
#endif
    print_debug("trunk cmd str %s",trunk_cmd_str);
    sh_process_command(0, trunk_cmd_str);
    memset(&lacp_static_group[index], 0x00 , sizeof(lacp_group_info_t));

    return RT_OK;
 }   


int sw_lacp_static_group_port_add(link_aggregation_msg *data)
{
    int index,id;
    unsigned int sw_port;
    int rv=0; 
    link_aggregation_msg msg;
    oltport pbmp;
    if(!data){
        print_err("[Error] : sw_lacp_static_group_port_add fail!");
        return IPC_ERROR;
    }
    /*
    if(link_aggregation_mode != LINK_AGGREGATION_MODE_LACP){
        print_err("[Error] : trunk mode is not lacp!");
        return SW_E_TRUNK_MODE_NO_MATCH;
    }
    */
    memcpy(&msg, data, sizeof(link_aggregation_msg));
    
    index = msg.trunk_id-1;
    if(msg.trunk_id != lacp_static_group[index].index){
        print_err("[Error] : The gruop is not exist!");
        return SW_E_TRUNK_EXIST;;
    }
    
    pbmp = lacp_static_group[index].pbmp;

    oltport_bit_or(lacp_static_group[index].pbmp, msg.trunk_pbmp);
    
    //print_debug("lacp_static_group[index].pbmp=0x%x 0x%x"
    //                ,lacp_static_group[index].pbmp.pbmp[0]
    //                ,lacp_static_group[index].pbmp.pbmp[1]);

    oltport_bit_xor(pbmp,lacp_static_group[index].pbmp);


    
    //print_debug("new.pbmp=0x%x 0x%x"
    //                ,pbmp.pbmp[0]
    //                ,pbmp.pbmp[1]);


    ForeachGeId(id){
        if(check_geport(id, pbmp)){ 
            lacp_port[id-1].group_id = msg.trunk_id;
            //lacp_port[id-1].actor.key = msg.trunk_id; 
            //lacp_info.port_info[id-1].admin_key = (Key) msg.trunk_id;
            lacp_static_group[msg.trunk_id -1].port_list[lacp_static_group[msg.trunk_id -1].port_count++] = id;
	    SW_PORT_STP_STATE_t trunk_state = lacp_static_group[msg.trunk_id - 1].stp_state;
	    if (trunk_state > STP_STATE_DISABLED && trunk_state <= STP_STATE_FORWARDING) {	// updating grouped port states as per thr trunk
		    sw_port = geif_panel_to_sw(id);
		    rv=bcm_port_stp_set(0, sw_port, trunk_state);
		    if(rv != BCM_E_NONE){
			    print_err("Port state set failed %d \n",rv);	
		    }
	    }
            print_debug("lacp_port[%d].gruop_id=%d",id-1,lacp_port[id-1].group_id);
        }
    }
    ForeachXGeId(id){
        if(check_xgeport(id, pbmp)){
            lacp_port[(SYS_SW_GE_PORT_MAX)+id-1].group_id = msg.trunk_id;       
            //lacp_port[(SYS_SW_GE_PORT_MAX)+id-1].actor.key = msg.trunk_id; 
            //lacp_info.port_info[(SYS_SW_GE_PORT_MAX)+id-1].admin_key = (Key) msg.trunk_id;
            lacp_static_group[msg.trunk_id -1].port_list[lacp_static_group[msg.trunk_id -1].port_count++] = id+SYS_SW_GE_PORT_MAX;
            print_debug("lacp_port[%d].gruop_id=%d",id-1,lacp_port[(SYS_SW_GE_PORT_MAX)+id-1].group_id);
	    SW_PORT_STP_STATE_t trunk_state = lacp_static_group[msg.trunk_id - 1].stp_state;
	    if (trunk_state > STP_STATE_DISABLED && trunk_state <= STP_STATE_FORWARDING) { //updating grouped port states as per the trunk.	
		    sw_port = geif_panel_to_sw(id+SYS_SW_GE_PORT_MAX);
		    bcm_port_stp_set(0, sw_port, trunk_state);
		    if(rv != BCM_E_NONE){
			    print_err("Port state set failed %d \n",rv);	
		    }
	    }
        }
    }

  if(!STP_OUT_get_port_link_status(msg.trunk_id+LACP_TRUNK_MAX)){
        BitmapSetBit(&g_switch_data.rstp.enable_ports, (msg.trunk_id+LACP_TRUNK_MAX)-1);
    STP_IN_force_reinit_port(msg.trunk_id+LACP_TRUNK_MAX);
    }


    
    return RT_OK;
    
}

int sw_lacp_static_group_port_remove(link_aggregation_msg *data)
{
    int index,id,i;
    link_aggregation_msg msg;
    oltport pbmp;
    int count = 0;
    int port_id = 0;
    ipc_t rc = IPC_OK;
    if(!data){
        print_err("[Error] : sw_lacp_static_group_port_add fail!");
        return IPC_ERROR;
    }
    /*
       if(link_aggregation_mode != LINK_AGGREGATION_MODE_LACP){
       print_err("[Error] : trunk mode is not lacp!");
       return SW_E_TRUNK_MODE_NO_MATCH;
       }
       */
    memcpy(&msg, data, sizeof(link_aggregation_msg));

    index = msg.trunk_id-1;
    if(msg.trunk_id != lacp_static_group[index].index){
        print_err("[Error] : The gruop is not exist!");
        return SW_E_TRUNK_EXIST;
    }


    pbmp = lacp_static_group[index].pbmp;

    //printf("old p_trunk->pbmp=0x%x\n",pbmp.pbmp[0]);
    //printf("tpbmp.pbmp=0x%x\n",msg.trunk_pbmp.pbmp[0]);
    ForeachGeId(id){
        if(check_geport(id, lacp_static_group[index].pbmp)){
            count++;
        }
    }
    ForeachXGeId(id){
        if(check_xgeport(id, lacp_static_group[index].pbmp)){
            count++;
        }
    }

    if(count == 1){
        return SW_LAST_PORT_IN_TRUNK;
    }
    oltport_bit_remove(lacp_static_group[index].pbmp, msg.trunk_pbmp);



    //print_debug("lacp_static_group[index].pbmp=0x%x 0x%x"
    //                ,lacp_static_group[index].pbmp.pbmp[0]
    //               ,lacp_static_group[index].pbmp.pbmp[1]);

    oltport_bit_xor(pbmp,lacp_static_group[index].pbmp);


    //print_debug("new.pbmp=0x%x 0x%x"
    //                ,pbmp.pbmp[0]
    //                ,pbmp.pbmp[1]);

    ForeachGeId(id){
        if(check_geport(id, pbmp)){
            port_id = id;
            lacp_port[id-1].group_id = 0;
            sw_lacp_default_port_partner_info(&lacp_port[id-1]);
	    //print_debug("lacp_port[%d].gruop_id=%d",id-1,lacp_port[id-1].group_id);
	    if(g_switch_data.rstp.rstp_enable_flag){/// Reinitialzing port to keep in sync
                STP_IN_force_reinit_port(id);
        }
        }

    }
    ForeachXGeId(id){
        if(check_xgeport(id, pbmp)){
            port_id = (SYS_SW_GE_PORT_MAX)+id;
            lacp_port[(SYS_SW_GE_PORT_MAX)+id-1].group_id = 0;
	    sw_lacp_default_port_partner_info(&lacp_port[(SYS_SW_GE_PORT_MAX)+id-1]);
	    if(g_switch_data.rstp.rstp_enable_flag){// Reinitializing port to keep in sync
                STP_IN_force_reinit_port(id+SYS_SW_GE_PORT_MAX);
	    }
            //print_debug("lacp_port[%d].gruop_id=%d",id-1,lacp_port[(SYS_SW_GE_PORT_MAX)+id-1].group_id);
        }
    }

    //To Update the portlist info of the group.
    for (i = 0; i < lacp_static_group[index].port_count; ++i) {
        if (lacp_static_group[index].port_list[i] == port_id) {
            // Shift remaining ports left
            int j;
            for (j = i; j < lacp_static_group[index].port_count - 1; ++j) {
                lacp_static_group[index].port_list[j] = lacp_static_group[index].port_list[j + 1];
            }
            lacp_static_group[index].port_count--;
            break;
        }
    }

    return RT_OK;

}

int sw_link_aggregation_mode_set(LINK_AGGREGATION_MODE mode)
{
    int rv;
    unsigned char trunk_cmd_str[MAX_TRUNK_CMD_STR]={"\0"};
    unsigned char tmp_str[MAX_TRUNK_CMD_STR]={"\0"};
    int id=0, count=0,i=0;


    if(mode == link_aggregation_mode)
        return RT_OK;

    memset(lacp_static_group, 0, sizeof(lacp_static_group));       
    memset(g_gpb_trunk, 0, sizeof(g_gpb_trunk));
    sprintf(trunk_cmd_str, "trunk init");
    rv = sh_process_command(0, trunk_cmd_str);
    if(rv){
       print_debug("[Error] init trunk fail!");
    }

    
    link_aggregation_mode = mode;
    print_debug("link_aggregation_mode =%s ",(link_aggregation_mode==LINK_AGGREGATION_MODE_LACP?"LACP":"MANUAL"));        
    print_debug("link_aggregation_fp_entry=%d",link_aggregation_fp_entry);

    if(LINK_AGGREGATION_MODE_MANUAL == link_aggregation_mode){

        Foreach(i, 0, MAX_TRUNK_GROUP)
        {
            if((!back_g_gpb_trunk[i].index) || 
                (!back_g_gpb_trunk[i].pbmp.pbmp[0] && !back_g_gpb_trunk[i].pbmp.pbmp[1]))
                continue;
            
            memset(trunk_cmd_str, 0x00, sizeof(MAX_TRUNK_CMD_STR));
            memset(tmp_str, 0x00, sizeof(MAX_TRUNK_CMD_STR));
            sprintf(tmp_str, "trunk add Id=%d Rtag=%d Pbmp=", back_g_gpb_trunk[i].index, back_g_gpb_trunk[i].psc);
            strcat(trunk_cmd_str, tmp_str);
            ForeachGeId(id){
                if(check_geport(id, back_g_gpb_trunk[i].pbmp)){
                    count++;
                }
            }
            ForeachXGeId(id){
                if(check_xgeport(id, back_g_gpb_trunk[i].pbmp)){
                    count++;
                }
            }
            //printf("%d\n", count);
            
            ForeachGeId(id){
                if(check_geport(id, back_g_gpb_trunk[i].pbmp)){
                    memset(tmp_str, 0x00, sizeof(MAX_TRUNK_CMD_STR));
                    count--;
                    if(count>=1){
                        //printf("id=%d\n", id);
                        sprintf(tmp_str, "ge1%d,", id-1);
                    }else{
                        //printf("id=%d\n", id);
                        sprintf(tmp_str, "ge1%d", id-1);
                    }
                    strcat(trunk_cmd_str, tmp_str);
                }
            }

            ForeachXGeId(id){
                if(check_xgeport(id, back_g_gpb_trunk[i].pbmp)){
                    memset(tmp_str, 0x00, sizeof(MAX_TRUNK_CMD_STR));
                    count--;
                    if(count>=1){
                        //printf("id=%d\n", id);
                        sprintf(tmp_str, "xe%d,", id-1);
                    }else{
                        //printf("id=%d\n", id);
                        sprintf(tmp_str, "xe%d", id-1);
                    }
                    strcat(trunk_cmd_str, tmp_str);
                }
            }
            //printf("trunk_cmd_str = %s\n", trunk_cmd_str);

            rv = sh_process_command(0, trunk_cmd_str);
            if(rv){
                print_debug("[Error] set trunk fail!");
            }
        }
        
        //if ((rv = bcm_field_entry_enable_set(0, link_aggregation_fp_entry, DISABLE)) < 0){
        //    print_err("dst mac to cpu: entry enable failed[flag=%d].%s", DISABLE, bcm_errmsg(rv));
        //    return RT_ERR;
        //}
        ts_sw_lacp_packet_to_api_destroy();
    }else{
        ts_sw_lacp_packet_to_api();

        //if ((rv = bcm_field_entry_enable_set(0, link_aggregation_fp_entry, ENABLE)) < 0){
        //    print_err("dst mac to cpu: entry enable failed[flag=%d].%s", DISABLE, bcm_errmsg(rv));
        //    return RT_OK;
        //}
        
    }
    return RT_OK;
}


ipc_t sw_lacp_cmd(int resp_mod, int cmd, char *data, int len)
{
    link_aggregation_msg *msg = NULL;
    trunk_config_t *vt = NULL;
    lacp_port_info *ct = NULL;
    ipc_t rc = IPC_OK;
    int shmid = 0;
    
    msg = (link_aggregation_msg *)data;
    //check data length
    if(len != sizeof(link_aggregation_msg)){
        print_err("%s %d, unknown length, %d\r\n", __func__, __LINE__, len);
        return IPC_ERR_LEN;
    }

    //printf("msg->action:%d\n", msg->action);
    
    switch(msg->sub_action){
      case CMD_SWITCH_LINK_AGGREGATION_MODE_SET:
            sw_link_aggregation_mode_set(msg->mode);
            break; 
      case CMD_SWITCH_LINK_AGGREGATION_MODE_GET:
            msg->mode = link_aggregation_mode;
            ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(link_aggregation_msg), &rc);
            rc = RT_HAS_SEND_ACK;
            break;
      case CMD_SWITCH_LACP_SYS_PRIORITY_SET:
            rc = sw_lacp_sys_priority_set(msg->para_value);
            break;  
        case CMD_SWITCH_LACP_SYS_PRIORITY_GET:
            msg->para_value = lacp_info.sys_priority;
            ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(link_aggregation_msg), &rc);
            rc = RT_HAS_SEND_ACK;
            break;  
        case CMD_SWITCH_LACP_SYS_MAC_GET:
            sprintf(msg->msg, "%02x%02x%02x%02x%02x%02x"
                            , lacp_info.sys_mac[0]
                            , lacp_info.sys_mac[1]
                            , lacp_info.sys_mac[2]
                            , lacp_info.sys_mac[3]
                            , lacp_info.sys_mac[4]
                            , lacp_info.sys_mac[5]);
            ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(link_aggregation_msg), &rc);
            rc = RT_HAS_SEND_ACK;
            break;  
        case CMD_SWITCH_LACP_PORT_PARA_SET:
            rc = sw_lacp_port_para_set(msg->para_type,msg->para_value,msg->port_id);
            break; 
        case CMD_SWITCH_LACP_PORT_PARA_SET_ALL:
            rc = sw_lacp_port_para_set_all_by_port(msg);
            break; 
        
        case CMD_SWITCH_LACP_INFO_GET_ALL:
            vt = (lacp_cfg_info_t *)get_share_memory(&shmid, (key_t)KEY_SW_LACP_CFG_GET_ALL, sizeof(lacp_cfg_info_t));
            memcpy(vt, &lacp_info, sizeof(lacp_cfg_info_t));
            share_memory_remove(vt);
            ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(link_aggregation_msg), &rc);
            rc = RT_HAS_SEND_ACK;
            break;
        case CMD_SWITCH_LACP_PORT_GROUP_CREAT:
            rc = sw_lacp_static_group_creat(msg);
            break;  
        case CMD_SWITCH_LACP_PORT_GROUP_MODIFY:
            rc = sw_lacp_static_group_modify(msg);
            break;   
        case CMD_SWITCH_LACP_PORT_GROUP_DELETE:
            rc = sw_lacp_static_group_delete(msg);
            break; 
        case CMD_SWITCH_LACP_PORT_GROUP_ADD:
            rc = sw_lacp_static_group_port_add(msg);
            break; 
        case CMD_SWITCH_LACP_PORT_GROUP_REMOVE:
            rc = sw_lacp_static_group_port_remove(msg);
            break; 
        case CMD_SWITCH_LACP_INFO_GET_BY_PORT:
            //print_debug("port_id == %d",msg->para_value);
            ct = (lacp_port_info *)get_share_memory(&shmid, (key_t)KEY_SW_LACP_INFO_GET_BY_PORT, sizeof(lacp_port_info));
            memcpy(ct, &lacp_port[msg->para_value-1], sizeof(lacp_port_info));
            
            share_memory_remove(ct);
            ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(link_aggregation_msg), &rc);
            rc = RT_HAS_SEND_ACK;
            break;    
        case CMD_SWITCH_LACP_PORT_INFO_GET_ALL:
            //print_debug("port_id == %d",msg->para_value);
            ct = (lacp_port_info *)get_share_memory(&shmid, (key_t)KEY_SW_LACP_INFO_GET_ALL, sizeof(lacp_port_info)*SYS_UPLINK_PORT_MAX);
            memcpy(ct, &lacp_port, sizeof(lacp_port_info)*SYS_UPLINK_PORT_MAX);
            share_memory_remove(ct);
            ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(link_aggregation_msg), &rc);
            rc = RT_HAS_SEND_ACK;
            break;   
        case CMD_SWITCH_LACP_GROUP_INFO_GET_ALL:
            //print_debug("port_id == %d",msg->para_value);
            //lacp_group_info_t lacp_static_group[SYS_UPLINK_PORT_MAX]
            ipc_ack(resp_mod, cmd, (u8_t *)lacp_static_group, sizeof(lacp_group_info_t)*SYS_UPLINK_PORT_MAX, &rc);
            rc = RT_HAS_SEND_ACK;
            break;  

            
        /*
        case CMD_SWITCH_LACP_CFG_ALL_JSON:
            rc = sw_get_lacp_port_config_all_json(msg->msg);
            ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(link_aggregation_msg), &rc);
            rc = RT_HAS_SEND_ACK;
            break;   
        */
        default:
            print_warn("%s %d, unknown command, %d\r\n", __func__, __LINE__, msg->action);
            break;
    }
    
    return rc;
}





















bool sysmalloc(int size, void **allocated)
{
    *allocated = malloc(size);

    if (*allocated != NULL){ 
        return TRUE;
    }
    else{   
        print_err("[Error]: malloc fail!");
        return FALSE;
    }
}


static void copy_info(Lac_info *from, Lac_info *to)
{
   to->system_priority       = ntohs(from->system_priority);
   to->addr[0]               = from->addr[0];
   to->addr[1]               = from->addr[1];
   to->addr[2]               = from->addr[2];
   to->addr[3]               = from->addr[3];
   to->addr[4]               = from->addr[4];
   to->addr[5]               = from->addr[5];
   to->key                   = ntohs(from->key);
   to->port_priority         = ntohs(from->port_priority);
   to->port_no               = ntohs(from->port_no);
   to->state.lacp_activity   = from->state.lacp_activity;
   to->state.lacp_timeout    = from->state.lacp_timeout;
   to->state.aggregation     = from->state.aggregation;
   to->state.synchronization = from->state.synchronization;
   to->state.collecting      = from->state.collecting;
   to->state.distributing    = from->state.distributing;
   to->state.defaulted       = from->state.defaulted;
   to->state.expired         = from->state.expired;
   to->reserved[0]           = from->reserved[0];
   to->reserved[1]           = from->reserved[1];
   to->reserved[2]           = from->reserved[2];
}

static void sw_lacp_tx_pkt_send(int port_id,unsigned char *pkt_data)
{ 
    int rv=0,phy_port=0,bpdu_len=0;

    u32_t link = 0; 
    bpdu_len = sizeof(Lac_pdu);
    //tx_pkt_parameter.tx_port = port_id;
    phy_port = if_panel_to_sw(port_id);
    //print_debug("port_id =%d , phy_port=%d,bpdu_len=%d",port_id,phy_port,bpdu_len);
 
    bcm_port_link_status_get(0, phy_port, &link);
    if(link) 
    	rv = sw_core_tx_api(phy_port, pkt_data, bpdu_len, 0, 0);
    if(rv != 0){
        print_err(" [Error] : bcm_tx fail, port_index = %d, vlan_id = %d, bpdu_len = %d, rv = %d!", port_id, 0, bpdu_len, rv);
    }
    return;
}


static bool tx_lacpdu(lacp_port_info *port)
{
    Lac_pdu *pdu = NULL;
    int i;
    uint8_t  *p = NULL;

    if(!port){
        print_err("[Error]: lacp port info is null!");
        return FALSE;
    }

    //print_debug("*port = %p",port);
    
    if (sysmalloc(sizeof(Lac_pdu), &pdu))
    {
        
        pdu->slow_protocols_address[0] = 0x01;
        pdu->slow_protocols_address[1] = 0x80;
        pdu->slow_protocols_address[2] = 0xc2;
        pdu->slow_protocols_address[3] = 0x00;
        pdu->slow_protocols_address[4] = 0x00;
        pdu->slow_protocols_address[5] = 0x02;

        Foreach(i, 0, MAC_ADDR_SIZE)
        {
            pdu->src_address[i] = g_switch_data.eth0.addr[i];
        }
        
        pdu->ethertype = ntohs(0x8809);
        pdu->protocol_subtype = 0x01;
        pdu->protocol_version = 0x01;

        //actor 
        pdu->tlv_type1 = 0x01;
        pdu->actor_len = 0x14;
        copy_info(&port->actor,   &pdu->actor);

        //partner
        pdu->tlv_type2   = 0x02;
        pdu->partner_len = 0x14; 
        copy_info(&port->partner, &pdu->partner);

        //collector
        pdu->tlv_type3      = 0x03;
        pdu->clt_len        = 0x10;
        pdu->clt_max_delay  = ntohs(0x05);
        Foreach(i, 0, 12)
        {
            pdu->clt_reserved[i] = 0x00;
        }

        pdu->tmt      = 0x00;
        pdu->tmt_len  = 0x00;

        Foreach(i, 0, 50)
        {
            pdu->reserved[i] = 0x00;
        }
        p = pdu;
        
        #if 0
        Foreach(i, 0, sizeof(Lac_pdu))
        {
            printf("%02x ",*p);
            if(0 == i%16 && i!=0)
                printf("\r\n");
            p++;
        }
        printf("\r\n"); 
        #endif
        
        //sys_tx(&port->mac, pdu);
        sw_lacp_tx_pkt_send(port->port_id +  SYS_PON_PORT_MAX ,pdu);
        if(pdu)
            free(pdu);
        
        return TRUE;
    }  

    print_debug("Lacp tx pdu fail!");
    return FALSE;
   
}





void sw_lacp_port_param_init(int index)
{
    lacp_port_info *p=NULL;
    int i;
    p = &lacp_port[index];

    
    p->port_id = index + 1;
    p->tick_timer.expiry_at = LACP_TIMEOUT_SHORT;
    p->tick_timer.expiry_fn = &tx_lacpdu;
    p->tick_timer.expiry_arg = &lacp_port[index];
    
    p->actor.port_priority         = Default_port_priority;
    p->actor.port_no               = index + 1;;
    p->actor.system_priority       = Default_system_priority;
    Foreach(i, 0, MAC_ADDR_SIZE)
    {
        p->actor.addr[i] = g_switch_data.eth0.addr[i];
    }
    p->actor.key                   = Default_key;
    p->actor.state.lacp_activity   = Default_lacp_activity;
    p->actor.state.lacp_timeout    = Default_lacp_timeout;
    p->actor.state.aggregation     = Default_aggregation;
    p->actor.state.synchronization = True;
    p->actor.state.collecting      = True;
    p->actor.state.distributing    = True;
    p->actor.state.defaulted       = False;
    p->actor.state.expired         = Default_expired;

    p->partner.port_priority         = 0;
    p->partner.port_no               = 0;
    p->partner.system_priority       = 0;
    Foreach(i, 0, MAC_ADDR_SIZE)
    {
        p->partner.addr[i] = 0;
    }
    p->partner.key                   = 0;
    p->partner.state.lacp_activity   = False; /* Passive      */
    p->partner.state.lacp_timeout    = False; /* Long timeout */
    p->partner.state.aggregation     = False; /* Individual   */
    p->partner.state.synchronization = True;
    p->partner.state.collecting      = Default_collecting;
    p->partner.state.distributing    = Default_distributing;
    p->partner.state.defaulted       = Default_defaulted;
    p->partner.state.expired         = Default_expired;

    p->port_state = LACP_PORT_STATE_DISABLE;
    p->pkt_state = LACP_PORT_PKT_NOT_RCVD;

    if(1 == p->actor.state.lacp_timeout)
        p->current_while = LACP_TIMEOUT_SHORT*3;
    else
        p->current_while = LACP_TIMEOUT_LONG*3;

}



void sw_lacp_system_param_init(void)
{
    int i;

    Foreach(i, 0, MAC_ADDR_SIZE)
    {
        lacp_info.sys_mac[i] = g_switch_data.eth0.addr[i];
    }
    
    link_aggregation_mode = LINK_AGGREGATION_MODE_MANUAL;
    
    lacp_info.sys_priority = Default_system_priority;

    ts_sw_lacp_packet_to_api();

    Foreach(i, 0, SYS_UPLINK_PORT_MAX)
    {
        lacp_info.port_info[i].ability = DISABLE;
        lacp_info.port_info[i].admin_key = Default_key;
        lacp_info.port_info[i].port_priority = Default_port_priority;
        lacp_info.port_info[i].port_timeout  = LACP_TIMEOUT_LONG;
        sw_lacp_port_param_init(i);
    }

 
    memset(lacp_static_group, 0x00, sizeof(lacp_group_info_t)*SYS_UPLINK_PORT_MAX);


    //sw_lacp_dmacCopyToCpu_group_creat();
    //sw_lacp_param_init();
   
    return;
}

bool mac_address_valid(const unsigned char *mac) {
    // Check to confirm whether the recieved MAC is Valid.
    int i;
    for (i = 0; i < 6; ++i) {
        if (mac[i] != 0x00) return True;
    }
    return False;
}

void verify_lacp_group_membership(int group_index) {
    int expected_admin_key = -1;
    unsigned char expected_system_addr[6] = {0};
    bool first_member = False;
    int id, index,i;

    for (i = 0; i < lacp_static_group[group_index].port_count; ++i) {
        index = lacp_static_group[group_index].port_list[i] - 1;

        if (!mac_address_valid(lacp_port[index].partner.addr))
            continue;

        if (!first_member) {
            expected_admin_key = lacp_port[index].partner.key;
            memcpy(expected_system_addr, lacp_port[index].partner.addr, 6);
            first_member = True;
            continue;
        }

        if (lacp_port[index].partner.key != expected_admin_key ||
                memcmp(lacp_port[index].partner.addr, expected_system_addr, 6) != 0) {
            lacp_static_group[group_index].group_state = LACP_GROUP_MULTIPLE_LINK_ERR;
            return;
        }
    }
    lacp_static_group[group_index].group_state = LACP_GROUP_OK;
    return;
}

void sw_lacp_tx_func_handler(void)
{
    int i,id,index,j;
    Foreach(i, 0, SYS_UPLINK_PORT_MAX)
    {

        if((0 ==lacp_static_group[i].index)){ 
            continue;
        }
        verify_lacp_group_membership(i);    //To Validate the links connected from the peer side.
        if (lacp_static_group[i].group_state == LACP_GROUP_OK)
        {
            ForeachGeId(id){
                if(check_geport(id, lacp_static_group[i].pbmp)){
                    //print_debug("expiry_at = %d ",lacp_port[id].tick_timer.expiry_at);
                    index = id-1;
                    lacp_port[index].tick_timer.expiry_at -- ;
                    if(0 == lacp_port[index].tick_timer.expiry_at){
                        if((LACP_STATIC_PASSIVE ==lacp_static_group[i].group_mode) && lacp_port[index].pkt_state)
                        {
                            lacp_port[index].tick_timer.expiry_fn(lacp_port[index].tick_timer.expiry_arg);
                        }
                        else if (LACP_STATIC_ACTIVE ==lacp_static_group[i].group_mode)
                        {
                            lacp_port[index].tick_timer.expiry_fn(lacp_port[index].tick_timer.expiry_arg);
                        }
                        if (lacp_port[index].partner.state.distributing)
                        {
                            if(1 ==  lacp_port[index].actor.state.lacp_timeout)
                                lacp_port[index].tick_timer.expiry_at = LACP_TIMEOUT_SHORT;
                            else
                                lacp_port[index].tick_timer.expiry_at = LACP_TIMEOUT_LONG;
                        }
                        else
                            lacp_port[index].tick_timer.expiry_at = LACP_TIMEOUT_SHORT;
                    }
                }
            }
            ForeachXGeId(id){
                if(check_xgeport(id, lacp_static_group[i].pbmp)){
                    //print_debug("expiry_at = %d ",lacp_port[id].tick_timer.expiry_at);
                    index = ((SYS_SW_GE_PORT_MAX ) + id-1);
                    lacp_port[index].tick_timer.expiry_at -- ;
                    if(0 == lacp_port[index].tick_timer.expiry_at){
                        if((LACP_STATIC_PASSIVE ==lacp_static_group[i].group_mode) && lacp_port[index].pkt_state)
                        {
                            lacp_port[index].tick_timer.expiry_fn(lacp_port[index].tick_timer.expiry_arg);
                        }
                        else if (LACP_STATIC_ACTIVE ==lacp_static_group[i].group_mode)
                        {
                            lacp_port[index].tick_timer.expiry_fn(lacp_port[index].tick_timer.expiry_arg);
                        }
                        if (lacp_port[index].partner.state.distributing)
                        {
                            if(1 ==  lacp_port[index].actor.state.lacp_timeout)
                                lacp_port[index].tick_timer.expiry_at = LACP_TIMEOUT_SHORT;
                            else
                                lacp_port[index].tick_timer.expiry_at = LACP_TIMEOUT_LONG;
                        }
                        else
                            lacp_port[index].tick_timer.expiry_at = LACP_TIMEOUT_SHORT;
                    }
                }
            }
        }
        else    //If the partner's group is not a valid, removing the partner's info.
        {
            for (j = 0; j < lacp_static_group[i].port_count ; ++j)
            {
                index = (lacp_static_group[i].port_list[j]) -1;
                sw_lacp_default_port_partner_info(&lacp_port[index]);
            }
        }
    }
}


void sw_lacp_default_port_partner_info(lacp_port_info *p)
{ 
    int i;
    if(!p){
        print_err("[Error]: lacp port info is null!");
        return FALSE;
    }
    
    p->partner.port_priority         = 0;
    p->partner.port_no               = 0;
    p->partner.system_priority       = 0;
    Foreach(i, 0, MAC_ADDR_SIZE)
    {
        p->partner.addr[i] = 0;
    }
    p->partner.key                   = 0;
    p->partner.state.lacp_activity   = False; /* Passive      */
    p->partner.state.lacp_timeout    = False; /* Long timeout */
    p->partner.state.aggregation     = False; /* Individual   */
    p->partner.state.synchronization = True;
    p->partner.state.collecting      = Default_collecting;
    p->partner.state.distributing    = Default_distributing;
    p->partner.state.defaulted       = Default_defaulted;
    p->partner.state.expired         = Default_expired;
    p->port_state = LACP_PORT_STATE_DISABLE;
    p->pkt_state = LACP_PORT_PKT_NOT_RCVD;

    //print_lacp_port_info(p);

    
}


void sw_lacp_aging_func_handler(void)
{ 
    int i,id,index;
    Foreach(i, 0, SYS_UPLINK_PORT_MAX)
    {
        if((!lacp_port[i].group_id) || ( LACP_PORT_STATE_DISABLE == lacp_port[i].port_state))
            continue;

        lacp_port[i].current_while --;
        if(0 == lacp_port[i].current_while)
            sw_lacp_default_port_partner_info(&lacp_port[i]);
        
    }

    
}



void *sw_lacp_process_thread_timer(void)
{ 
    int i = 0;
    
    while(1){
        
        //if(!system_start_complete()){
        //    time_wait(TIME_DELAY_100MS);
        //    continue;
        //}

        if(LINK_AGGREGATION_MODE_LACP  != link_aggregation_mode)
        {
            time_wait(TIME_DELAY_100MS);
            continue;
        }

        sw_lacp_tx_func_handler();
        sw_lacp_aging_func_handler();

        time_wait(TIME_DELAY_1S);
    }
    print_err("[Error] , lacp thread timer close!");
    pthread_exit(0);
}




int sw_lacp_pkt_stripping_vlan(uint8_t *pkt,uint8_t *new_pkt,int len)
{
    int vlan_num = 0, i, j;
    
    if(!pkt || !new_pkt){
        print_err("[Error]: Lacp rcv pkt stripping vlan data is null!");
        return FALSE;
    }
    
    if( (0x81==pkt[12] && 0x00==pkt[13]) || (0x88==pkt[12] && 0xa8==pkt[13]) ){
       vlan_num ++;          
    }
    if( (0x81==pkt[16] && 0x00==pkt[17]) || (0x88==pkt[16] && 0xa8==pkt[17]) ){
       vlan_num ++;          
    }
    //print_debug(" stripping vlan start \r\n");
    
    for(i=0,j=0; i<len; i++){
        if(12==i){
            if(1 == vlan_num){
                i = i+3;
                continue;                
            }else if(2 == vlan_num){
                i = i+7;
                continue; 
            }
        }
        new_pkt[j] = pkt[i];
        j++;
    }

     if(0 == vlan_num){
        if((0x88 == pkt[12]) && (0x09 == pkt[13]) &&(0x01 == pkt[14]))
            return TRUE;
        else
            return FALSE;
    }else if(1 == vlan_num){
        if((0x88 == pkt[16]) && (0x09 == pkt[17]) &&(0x01 == pkt[18]))
            return TRUE;
        else
            return FALSE;
    }else if(2 == vlan_num){
        if((0x88 == pkt[20]) && (0x09 == pkt[21]) &&(0x01 == pkt[22]))
            return TRUE;
        else
            return FALSE;
    }else{
        return FALSE;
    }
    
    
    /*
    Foreach(i, 0, len-4*vlan_num-1)
    {
        printf("%02x ",*new_pkt);
        if(0 == i%16 && i!=0)
            printf("\r\n");
        new_pkt++;
    }
    printf("\r\n"); 
    */
    
}



void sw_lacp_update_info_partner2port(uint8_t *pkt,int port_id)
{
    int index = 0;
    Lac_pdu pdu = {0};
    index = port_id - 1;
    memcpy(&pdu, pkt, sizeof(Lac_pdu));
    
    pdu.ethertype = ntohs(pdu.ethertype);
    
    pdu.actor.system_priority = ntohs(pdu.actor.system_priority);
    pdu.actor.key = ntohs(pdu.actor.key);
    pdu.actor.port_priority = ntohs(pdu.actor.port_priority);
    pdu.actor.port_no = ntohs(pdu.actor.port_no);

    pdu.partner.system_priority = ntohs(pdu.partner.system_priority);
    pdu.partner.key = ntohs(pdu.partner.key);
    pdu.partner.port_priority = ntohs(pdu.partner.port_priority);
    pdu.partner.port_no = ntohs(pdu.partner.port_no);  
    
    //print_lacp_pkt_info(&pdu);
    

//    if(pdu.actor.key == lacp_port[index].actor.key){
        lacp_port[index].partner.system_priority = pdu.actor.system_priority;
        lacp_port[index].partner.addr[0] = pdu.actor.addr[0];
        lacp_port[index].partner.addr[1] = pdu.actor.addr[1];
        lacp_port[index].partner.addr[2] = pdu.actor.addr[2];
        lacp_port[index].partner.addr[3] = pdu.actor.addr[3];
        lacp_port[index].partner.addr[4] = pdu.actor.addr[4];
        lacp_port[index].partner.addr[5] = pdu.actor.addr[5];
        
        lacp_port[index].partner.key = pdu.actor.key;
        lacp_port[index].partner.port_priority = pdu.actor.port_priority;
        lacp_port[index].partner.port_no = pdu.actor.port_no;
        lacp_port[index].partner.state = pdu.actor.state;
        lacp_port[index].partner.reserved[0] = pdu.actor.reserved[0];
        lacp_port[index].partner.reserved[1] = pdu.actor.reserved[1];
        lacp_port[index].partner.reserved[2] = pdu.actor.reserved[2];

        lacp_port[index].port_state = LACP_PORT_STATE_STANDBY;
        lacp_port[index].port_state_old = LACP_PORT_STATE_STANDBY;
        lacp_port[index].pkt_state = LACP_PORT_PKT_RCVD;
        if(1 == lacp_port[index].actor.state.lacp_timeout)
            lacp_port[index].current_while = LACP_TIMEOUT_SHORT*3;
        else
            lacp_port[index].current_while = LACP_TIMEOUT_LONG*3;
/*        
    }else{
	lacp_port[index].partner.key = pdu.actor.key;
    }  
*/
    //print_lacp_port_info(&lacp_port[index]);
    
}





void sw_lacp_rx_func_handler(uint8_t *pkt_data,int data_len,int phy_port)
{ 
    int  port_id = 0,rv=0;
    u8_t data[SW_PKT_PROTOCOL_MSG_LEN]={0};
    
    if(!pkt_data){
        print_err("[Error]: Lacp rcv pkt data is null!");
        return;
    }

    port_id =  if_sw_to_panel(phy_port);
    if(port_id<SYS_PON_PORT_MAX){
        print_err("[Error]: Lacp rcv pkt form pon port,drop!");
        return;
    }
    
    
    port_id  = port_id  - SYS_PON_PORT_MAX;

    //print_debug("=====>:  !lacp_port[port_id-1].group_id = %d!", lacp_port[port_id-1].group_id);
    if(!lacp_port[port_id-1].group_id){
//        print_err("[Error]: The port no added to any lacp group,drop!");
        return;
    }
    
    rv = sw_lacp_pkt_stripping_vlan(pkt_data,data,data_len);
    if(!rv){
        print_err("[Error]: The pkt no lacp pkt,drop!");
        return;
    }
    
    sw_lacp_update_info_partner2port(data,port_id);
    //lacp_port[port_id-1].tick_timer.expiry_fn(lacp_port[port_id-1].tick_timer.expiry_arg);
    //if(1 ==  lacp_port[port_id-1].actor.state.lacp_timeout)
    //    lacp_port[port_id-1].tick_timer.expiry_at = LACP_TIMEOUT_SHORT;
    //else
    //    lacp_port[port_id-1].tick_timer.expiry_at = LACP_TIMEOUT_LONG; 
    

}

void *sw_lacp_process_thread_rx(void)
{ 
    sw_packet_msg *msg = NULL;
    int real_len;
    int i,j, length, rv = 0;
    
    while(1){


        rv = msg_q_rcv(sw_get_lacp_queue_id(), &msg,0, &real_len);
        if(rv != 0 || !msg){
            print_err(" [Error] : msg_q_rcv fail, rv = %d!", rv);
            time_wait(TIME_DELAY_100MS);
            continue;
        }
        if(LINK_AGGREGATION_MODE_LACP  != link_aggregation_mode){
	    pfree(msg);
	    msg=NULL;
	    time_wait(TIME_DELAY_100MS);
	    continue;
        }
	print_debug("rec_port = %d,  len = %d, msg->len=%d",msg->port, real_len, msg->len);
	sw_lacp_rx_func_handler(msg->msg,msg->len,msg->port);
	pfree(msg);
	msg=NULL;

	time_wait(TIME_DELAY_100MS);
    }
    
    print_err("[Error] , lacp thread rx close!");
    pthread_exit(0);
}


void *sw_lacp_mux_func_handler(void)
{ 
    int i,j,id,count=0,index=0,num=0;
    uint8_t same_partner = TRUE;
    int rv;
    uint8_t port[SYS_UPLINK_PORT_MAX] = {0};
    uint8_t trunk_cmd_str[256]={0};
    uint8_t tmp_str[256]={0};
    u32_t phy_port_id = 0, link = 0;
    unsigned long alarm_id =  0;
    
    Foreach(i, 0, SYS_UPLINK_PORT_MAX)
    {
        count=0;
        if(!lacp_static_group[i].index){
            continue;
        }
        
        ForeachGeId(id){
            if(check_geport(id, lacp_static_group[i].pbmp)){
                port[count] = id;
                count++;
            }
        }
        ForeachXGeId(id){
            if(check_xgeport(id, lacp_static_group[i].pbmp)){
                port[count] = id+SYS_SW_GE_PORT_MAX;
                count++;
            }
        }
        if(count<1)
            continue;

        
        Foreach(j, 0, SYS_UPLINK_PORT_MAX)
        {
            if(!port[j])
                continue;
            
            index = port[j] - 1;
           
            phy_port_id = if_panel_to_sw(port[j]+SYS_PON_PORT_MAX);            
            bcm_port_link_status_get(0, phy_port_id, &link);
            if(check_geport(phy_port_id, lacp_static_group[index].pbmp))
              alarm_id = ALARM_GE_MASK;
            else
              alarm_id = ALARM_XGE_MASK;
            //else if(check_xgeport(phy_port_id, lacp_static_group[index].pbmp))

            lacp_port[index].link = link;

            if(PORT_STATUS_LINK_UP != link){
                port[j] = 0;
		lacp_port[index].port_state = LACP_PORT_STATE_DISABLE;
		count--;
                continue;        
            }
            lacp_port[index].port_state =  LACP_PORT_STATE_SELECTED ;
            if(lacp_port[index].port_state_old == LACP_PORT_STATE_STANDBY)
            {
              push_event_alarm_switch(ALARM_ID_MSG_LACP_FORWARDING, alarm_id, phy_port_id);
            }
            lacp_port[index].port_state_old = lacp_port[index].port_state;
        }
        
        if(count<1)
            continue;
        
	num = count;
        memset(trunk_cmd_str, 0x00, sizeof(trunk_cmd_str));
        memset(tmp_str, 0x00, sizeof(tmp_str));
        
        sprintf(tmp_str, "trunk add Id=%d Rtag=%d Pbmp="
                        , lacp_static_group[i].index
                        , lacp_static_group[i].psc);
        strcat(trunk_cmd_str, tmp_str);
        
        Foreach(j, 0, (num+1)){
            memset(tmp_str, 0x00, sizeof(tmp_str));
            if(port[j]>0){
                if(port[j]<=SYS_SW_GE_PORT_MAX){
                    if(count>1){     
#if defined(GPON_16_SUPPORT)
                        sprintf(tmp_str, "ge1%d,", (port[j]-1)); //for 16port, ge10-13 is ge uplinks. port[j] is from 1-4.
#elif defined(GPON_8_SUPPORT)
                        sprintf(tmp_str, "ge%d,", (port[j]-1)+SYS_PON_PORT_MAX); //for 8port, ge8-11 is ge uplinks. port[j] is from 1-4
#elif defined(PON_4_SUPPORT)
                        if (is_4port_b260_olt()) {
                        sprintf(tmp_str, "ge%d,", (port[j]-1)+SYS_PON_PORT_MAX); //for 8port, ge8-11 is ge uplinks. port[j] is from 1-4
                        } else {
                        sprintf(tmp_str, "ge%d,", (port[j]-1)+SYS_PON_PORT_HW_NUM_MAX); //same as 8port, but sys_pon_port_max is 4 in 4port, so added a new macro.
                        }
#endif
                    }else{            
#if defined(GPON_16_SUPPORT)
                        sprintf(tmp_str, "ge1%d", (port[j]-1)); //for 16port, ge10-13 is ge uplinks. port[j] is from 1-4.
#elif defined(GPON_8_SUPPORT)
                        sprintf(tmp_str, "ge%d", (port[j]-1)+SYS_PON_PORT_MAX); //for 8port, ge8-11 is ge uplinks. port[j] is from 1-4
#elif defined(PON_4_SUPPORT)
                        if (is_4port_b260_olt()) {
                        sprintf(tmp_str, "ge%d", (port[j]-1)+SYS_PON_PORT_MAX); //for 8port, ge8-11 is ge uplinks. port[j] is from 1-4
                        } else {
                        sprintf(tmp_str, "ge%d", (port[j]-1)+SYS_PON_PORT_HW_NUM_MAX); //same as 8port, but sys_pon_port_max is 4 in 4port, so added a new macro.
                        }
#endif
                    }
                }else{
                    if(count>1){     
                        sprintf(tmp_str, "xe%d,", (port[j]-1)-SYS_SW_GE_PORT_MAX);
                    }else{            
                        sprintf(tmp_str, "xe%d", (port[j]-1)-SYS_SW_GE_PORT_MAX);
                    }
                }
                strcat(trunk_cmd_str, tmp_str);
	    	count--;
            }
        } 
        
        rv = sh_process_command(0, trunk_cmd_str);
        //if(!rv)
        //   print_err("trunk_cmd_str1 = %s \r\n",trunk_cmd_str); 
        
      
    }
}


void *sw_lacp_process_thread_mux(void)
{ 
    sw_packet_msg *msg = NULL;
    int real_len;
    int i,j, length, rv = 0;
    
    while(1){

        if(LINK_AGGREGATION_MODE_LACP  == link_aggregation_mode)
        {
            time_wait(TIME_DELAY_100MS);
            sw_lacp_mux_func_handler();

        }else{
            time_wait(TIME_DELAY_10S);
        }

        
    

        time_wait(TIME_DELAY_100MS);
    }
    
    print_err("[Error] , lacp thread mux close!");
    pthread_exit(0);
}


int sw_acl_create_lacp_policer(bcm_policer_t *policer)
{
    bcm_policer_config_t pol_cfg = {0};
    int rc = 0;
    //bcm_policer_t policer_id = 0;

    bcm_policer_config_t_init(&pol_cfg);

    pol_cfg.flags = BCM_POLICER_MODE_PACKETS|BCM_POLICER_COLOR_BLIND;
    pol_cfg.mode = bcmPolicerModeSrTcm;
    pol_cfg.ckbits_sec = 1;
    //pol_cfg.max_ckbits_sec = 2000;
    pol_cfg.ckbits_burst = 1;
    //pol_cfg.max_pkbits_sec = 2000;
    //pol_cfg.kbits_current = 2000;
    pol_cfg.pkbits_sec = 30;
    pol_cfg.pkbits_burst = 30;

    if ((rc = bcm_policer_create(0, &pol_cfg, policer)) < 0){   
        print_err(" [Error] : create policer failed.%s", bcm_errmsg(rc));
        return rc;
    }
    return RT_OK;
}



int sw_lacp_dmacCopyToCpu_group_creat()
{
    int rv = 0;
    int eid;
    bcm_field_qset_t    qset;
    unsigned char addr[MAC_ADDR_SIZE];
    bcm_mac_t   mask;

    addr[0] = 0x01 ;
    addr[1] = 0x80 ;
    addr[2] = 0xc2 ;
    addr[3] = 0x00 ;
    addr[4] = 0x00 ;
    addr[5] = 0x02 ;
    memset(&mask, 0xff, sizeof(mask));

    /**  fp group create  **/ 
    BCM_FIELD_QSET_INIT(qset);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyEtherType);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPorts);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDstMac);
    
    rv = bcm_field_group_create(0, qset, BCM_FIELD_GROUP_PRIO_ANY, &link_aggregation_fp_group);
    if (rv != BCM_E_NONE){
        print_err("bcm_field_group_create(): %s (%d)", bcm_errmsg(rv), rv);
    }
   
    rv = sw_acl_create_lacp_policer(&g_lacp_protocol_policer);
    if(rv){
      print_err(" [Error] : Loopback creat policer failed. Please check !");
      return RT_ERR;
    }

    rv = bcm_field_entry_create(0, link_aggregation_fp_group, &eid);
    if(rv != 0){
        print_err("  [Error] entry_create fail, rv = %d!\r\n", rv);
        return rv;
    }
    rv = bcm_field_qualify_DstMac(0, eid, addr, mask);
    if(rv != 0){
        print_err("  [Error] qualify_DstIp fail, rv = %d!\r\n", rv);
        return rv;
    }
    /*
    rv = bcm_field_qualify_EtherType(0, eid, 0x8899, 0xffff);
    if(rv != 0){
        print_err("  [Error] bcm_field_qualify_EtherType fail, rv = %d!\r\n", rv);
        return rv;
    }

    rv = bcm_field_qualify_IpProtocol(0, eid, 0x01, 0xff);
    if (rv != BCM_E_NONE){
        print_err("bcm_field_qualify_IpProtocol(): %s (%d)", bcm_errmsg(rv), rv);
        return RT_ERR;
    }
    */
    rv = bcm_field_action_add(0, eid, bcmFieldActionCopyToCpu, 0, 0);
    if(rv != 0){
        print_err("  [Error] action_add fail, rv = %d!\r\n", rv);
        return rv;
    }
    
    if (bcm_field_action_add(0, eid, bcmFieldActionGpDrop,0, 0) != BCM_E_NONE){
      print_err(" [Error] : Loopback  packet to cpu: action_add gp drop failed.%s", bcm_errmsg(rv));
      return RT_ERR;
    }   
    if (bcm_field_action_add(0, eid, bcmFieldActionYpDrop,0, 0) != BCM_E_NONE){
      print_err(" [Error] : Loopback  packet to cpu: action_add yp drop failed.%s", bcm_errmsg(rv));
      return RT_ERR;
    }
    if (bcm_field_action_add(0, eid, bcmFieldActionRpDrop,0, 0) != BCM_E_NONE){
      print_err(" [Error] : Loopback  packet to cpu: action_add rp drop failed.%s", bcm_errmsg(rv));
      return RT_ERR;
    }       

    if ((rv = bcm_field_entry_policer_attach(0, eid, 0, g_lacp_protocol_policer)) < 0){
      print_err(" [Error] : Loopback to cpu: attach policer failed.%s", bcm_errmsg(rv));
      return RT_ERR;
    }
    
    rv = bcm_field_entry_install(0, eid);
    if(rv != 0){
        print_err("  [Error] entry_install fail, rv = %d!\r\n", rv);
        return rv;
    }
    
    if ((rv = bcm_field_entry_enable_set(0, eid, DISABLE)) < 0){
        print_err("dst mac to cpu: entry enable failed[flag=%d].%s", DISABLE, bcm_errmsg(rv));
        return RT_ERR;
    }

    link_aggregation_fp_entry = eid;
    
    return 0;
}

void sw_lacp_init(void)
{
    int i; 
    util_thread_mgmt *lacp_rx_thread,*lacp_tx_thread;

    sw_lacp_system_param_init();
    
    lacp_rx_thread = (util_thread_mgmt *)util_thread_create(
                            sw_lacp_process_thread_rx, "lacp process rx thread", 50);
    
    lacp_tx_thread = (util_thread_mgmt *)util_thread_create(
                            sw_lacp_process_thread_timer, "lacp process timer thread", 50);
    
    lacp_tx_thread = (util_thread_mgmt *)util_thread_create(
                            sw_lacp_process_thread_mux, "lacp process mux thread", 50);
    //sw_lacp_dmacCopyToCpu_group_creat();
    //ts_sw_lacp_packet_to_api();
    return;
}







