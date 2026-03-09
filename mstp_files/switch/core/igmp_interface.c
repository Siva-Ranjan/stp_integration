/*
 * FileName:         -igmp_interface.c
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
#include <err.h>
#include <log.h>
#include <app_global.h>


#include <bcm/knet.h>

#include <bcm/switch.h>

#include <switch.h>
#include <switch_err.h>

//#include <semaphore.h>
#include <mqueue.h>
#include <igmp_conf.h>
#include <igmp_prt.h>
#include <igmp_ip.h>
#include <err.h>

//Add by sammy@2018/7/18
#include <pon_config.h>
#include <pon_onu_cmd.h>
#include <app_types.h>
#include <bcm/mcast.h>
#include <sw_igmp.h>
#include <bcm/error.h>
#include <string.h>
#include <sw_bound.h>
#include <utility.h>

#include <bcm/l2.h>


extern switch_mng g_switch_data;
//igmp_global_config_info_t g_igmp_global_config;
int igmp_l2mc_flag = FALSE;
vifi_t numvifs;
igmp_router_t router;


igmp_mld_global_config g_igmp_mld_global_config;
igmp_groupaddr_vlan_config_info *g_igmp_groupaddr_vlan_config[MAX_IGMP_GROUPADDR];//chanel config 
igmp_vlan_config_info *g_igmp_vlan_config[MAX_IGMP_VLANID]; //vlan config 
igmp_onu_config_info g_igmp_onu_config[IGMP_PON_MAX][IGMP_PON_ONU_MAX];
igmp_group_vlan_port_t *g_igmp_group_vlan_port_table[MAX_IGMP_VLANID];

unsigned char macAddress[BYTES_IN_MAC_ADDRESS]={0x02,0x10,0x18, 0x82,0x09,0x13};

extern sw_service_mcast_tbl_t g_vport_igmp[16];


/*added by mandy @20190524*/

ts_mcastAddr_table_t g_mcastAddrTable = {0};

ts_mcastAddr_table_t *ts_sw_core_get_mcastAddrTable(void)
{
    return &g_mcastAddrTable;
}

ts_mcastAddr_entry_t *ts_allocateMcastAddrEntry(void)
{
    UINT16 index;

    for(index = 0; index < TS_MCAST_TABLE_MAX_NUM; index++){
        if(TRUE != g_mcastAddrTable.entry[index].valid){
            return &g_mcastAddrTable.entry[index];
        }
    }

    print_err("==>[Error] no resource");
    return NULL;
}

void ts_linkMcastAddrEntry(ts_mcastAddr_entry_t *mcastAddrEntry)
{
    mcastAddrEntry->valid = TRUE;
    g_mcastAddrTable.num++;

}

void ts_clearMcastAddrEntry(ts_mcastAddr_entry_t *mcastAddrEntry)
{
    memset(mcastAddrEntry, 0x00, sizeof(ts_mcastAddr_entry_t));
}

void ts_deleteMcastAddrEntry(ts_mcastAddr_entry_t *mcastAddrEntry)
{
    if(FALSE == mcastAddrEntry->valid)
        return;
    
    ts_clearMcastAddrEntry(mcastAddrEntry);
    if(g_mcastAddrTable.num > 0)
        g_mcastAddrTable.num--;
}

void ts_deleteMcastAddrEntryList(void)
{
    memset(&g_mcastAddrTable, 0x00, sizeof(ts_mcastAddr_table_t));
}

ts_mcastAddr_entry_t *ts_searchMcastAddrEntry_by_mac_vid(UINT8 *mac, UINT16 vid)
{
    ts_mcastAddr_entry_t *mcastAddrEntry;
    UINT16 index, num = 0, total_num;

    total_num = g_mcastAddrTable.num;
    for(index = 0, num = 0; index < TS_MCAST_TABLE_MAX_NUM; index++){
        if(num >= total_num)
            return NULL;
        mcastAddrEntry = &g_mcastAddrTable.entry[index];
        if(TRUE != mcastAddrEntry->valid)
            continue;

        if(!memcmp(mcastAddrEntry->mac, mac, 6) && mcastAddrEntry->vlanId == vid){
            return mcastAddrEntry;
        }
        num++;
    }

    return NULL;
}

/*ended*/

/*added by Sammy @20180718*/
int bsp_sw2gpon_get_oun_id_by_gem_id(gpon_plat_msg *rcv)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    unsigned int len;

    rcv->action = ACT_GPON_GEM_PORT_CFG_GET_TYPE;
    rcv->sub_action = SUB_ACT_GPON_GEM_PORT_IPC_GET_ONU_ID;
    
    rv = ipc_get_exec(MODULE_PON, CMD_GPON_GEM_PORT_CFG, 
                    (unsigned char *)(rcv), sizeof(gpon_plat_msg),
                    (unsigned char *)(rcv), &len
                    , &rc);
    if(rv){
        print_err("==>[Error] ipc_get_exec fail, rv = %d\n", rv);
        return rv;
    }
    
    return rc;
}



/*ended*/

int igmp_sw_get_logic_port_by_phy_port(unsigned short phy_port)
{
    
    int i = 0;
    for(i = 0; i < SYS_PORT_MAX; i++){
        if(phy_port == if_panel_to_sw(i))
            return i;
    }
    
    return ERR_EXIT;
}


void ts_igmp_init(void)
{
    int i, j, k, rv;
    interface_list_t *ifl, *ifp;
    char name[16];
    vifi_t vifi = 0;  //stephen, 20150520
    unsigned char up_or_down;
    

    for(i=0; i<MAX_IGMP_VLANID; i++){
        g_igmp_vlan_config[i] = NULL;
        g_igmp_group_vlan_port_table[i] = NULL;
    }

    for(i=0; i<MAX_IGMP_GROUPADDR; i++){
        g_igmp_groupaddr_vlan_config[i] = NULL;
    }
    /*
    g_igmp_global_config.igmp_cdr_flag = FALSE;
    g_igmp_global_config.igmp_control_flag = FALSE;
    g_igmp_global_config.igmp_control_config = FALSE;
    g_igmp_global_config.igmp_fast_leave_flag = FALSE;
    g_igmp_global_config.igmp_snooping_flag = DISABLE;
    */
    memset(&g_igmp_mld_global_config, 0x00, sizeof(igmp_mld_global_config));
    
    for(i=0; i<IGMP_PON_MAX; i++){
        for(j=0; j<IGMP_PON_ONU_MAX; j++){
            g_igmp_onu_config[i][j].onu_igmp_mode = ONU_IGMP_MODE_SNOOPING;
            g_igmp_onu_config[i][j].onu_igmp_fast_leave_flag = TRUE;
            for(k=0; k<MAX_IGMP_ONU_PORT; k++){
                g_igmp_onu_config[i][j].onu_igmp_port_config[k] = NULL;
            }
        }        
    }

    /* Create and initialize the router */
    igmprt_init(&router);
    print_debug("ts_igmp_init OK!");
    #if 0 
    numvifs = 0;    
    unsigned short vlan_id=0;
    
    #ifdef IGMP_MLD_DEBUG
    printf("ts_igmp_init ddd, IFNAMSIZ=%d\n", IFNAMSIZ);
    #endif
    //igmprt_interface_add(&router, psin->sin_addr, ifp->ifl_name,vifi);
    //stephen, 20150520
    sprintf((char *)name, "%s", "Reserved");
    up_or_down = EMPTY;
    ts_igmprt_interface_vlan_add(&router, vlan_id, name,vifi, up_or_down);
    #endif
    return;    
}

bool ts_igmp_vlan_id_configure_done(unsigned short vlan_id, unsigned int *index_id)
{
    unsigned int i;
    
    for(i=0; i<MAX_IGMP_VLANID; i++){
        if((NULL != g_igmp_vlan_config[i]) 
            && (g_igmp_vlan_config[i]->igmp_vlan_id == vlan_id)){
            *index_id = i;

            return TRUE;
        }
    }

    return FALSE;
}

bool igmp_free(void *p)
{
    if(NULL==p)
    {
        return FALSE;
    }

    free(p);
    p=NULL;
    
    return TRUE;
}


int igmp_cmd_mcast_addr_leave(bcm_vlan_t vlan_id, 
            sal_mac_addr_t mac_address, unsigned int phy_port_id)
{

    int rv = RT_OK;
    int unit = 0;
    int cos_dst = 0;
    int mcindex = -1;
    
    rv = bcm_mcast_leave(unit, mac_address, vlan_id, phy_port_id);
    switch (rv) {
        case MCAST_LEAVE_NOTFOUND:
            print_debug("IGMP leave , port(%d) not found... ", phy_port_id);
            break;
        case MCAST_LEAVE_DELETED:            
            print_debug("IGMP leave , port(%d) delete... ", phy_port_id);
            break;
        case MCAST_LEAVE_UPDATED:
            print_debug("IGMP leave , port(%d) updated... ", phy_port_id);
            break;
        default:            
            print_debug("IGMP leave , port(%d) complete... ", phy_port_id);
            return rv;
    }
    
    return 0;
}

int igmp_cmd_mcast_addr_join(bcm_vlan_t vlan_id, sal_mac_addr_t mac_address, unsigned int phy_port_id)
{

    int rv = 0;
    int unit = 0;
    bcm_mcast_addr_t mcaddr;    
    bcm_pbmp_t    rtrpbmp;
    
    
    int cos_dst = 0;
    int mcindex = -1;

    rv = bcm_mcast_join(unit, mac_address, vlan_id
                    , phy_port_id, &mcaddr, &rtrpbmp);
    switch (rv) {
        case MCAST_JOIN_ADDED:            
            print_debug( "IGMP join , port(%d) added... ", phy_port_id);
        break;
        case MCAST_JOIN_UPDATED:
            print_debug( "IGMP join , port(%d) updated... ", phy_port_id); 
        break;
        default:            
            print_err( "==>[Error] bcm_mcast_join fail, phy_port_id = %d, rv = %d!", phy_port_id, rv);
            return rv;
        break;
    }
	    
    return 0;
}

int igmp_cmd_mcast_addr_add(bcm_vlan_t vlan_id, sal_mac_addr_t mac_address, 
    bcm_port_t tag_phy_port, bcm_port_t untag_phy_port)
{
    
    int rv = 0;
    int unit = 0;
    
    bcm_mcast_addr_t mcaddr;    
    int cos_dst = 0;
    int mcindex = -1;
    memset(&mcaddr, 0x00, sizeof(bcm_mcast_addr_t));
    
    mcaddr.cos_dst = cos_dst;
    mcaddr.l2mc_index = mcindex;
    
    BCM_PBMP_PORT_SET(mcaddr.pbmp, tag_phy_port);
    BCM_PBMP_PORT_SET(mcaddr.ubmp, untag_phy_port);
    
    bcm_mcast_addr_t_init(&mcaddr, mac_address, vlan_id);    

    /* Initialize the L2 multicast module. */
    if (mcindex < 0) {
        rv = bcm_mcast_addr_add(unit, &mcaddr);
    } else {
        rv = bcm_mcast_addr_add_w_l2mcindex(unit, &mcaddr);
    }
    
    
    
//int bcm_mcast_bitmap_get(int unit, int mc_idx, bcm_port_t in_port, bcm_pbmp_t *pbmp)
    if (rv != BCM_E_NONE){    
        print_err("bcm_mcast_addr_add(): %s (%d)", bcm_errmsg(rv), rv);
        return -1;
    }
    #ifdef IGMP_MLD_DEBUG
    print_debug( "IGMP add done...");
    #endif
    return 0;
}


int igmp_cmd_mcast_addr_delete(bcm_vlan_t vlan_id, sal_mac_addr_t mac_address)
{
    return 0;//Add by sammy@2018/9/7  使用leave时候,最后一个端口离开switch自动会删除组播通道
    int rv = 0;
    int unit = 0;
      
    rv = bcm_mcast_addr_remove(unit , mac_address, vlan_id);
    #ifdef IGMP_MLD_DEBUG
    print_debug("rv =%d", rv);
    #endif
    if (rv != BCM_E_NONE){
        print_err("bcm_mcast_addr_delete(): %s (%d)", bcm_errmsg(rv), rv);
        return -1;
    }
    #ifdef IGMP_MLD_DEBUG
    print_debug("IGMP delete done...");
    #endif
    return 0;
}






/*
查看igmp_from的pon口，判断是否为该组播组中，此pon口下最后一个leave的
如果是则把该pon口 leave  不再接收此组播组的组播流
*/
int igmp_port_pon_look_leave(igmp_group_t *gp,unsigned int igmp_from, unsigned int vlan_id)
{
    unsigned int port =0 ;
    igmp_rep_t *re = NULL;
    unsigned char flag = FALSE, mac_address[6] = {0}, rv = 0;
    unsigned char buff[16] = {'\0'};
    unsigned long group_addr;

    if(NULL == gp){
        print_err("Error : PON leave multicast group fail!");
        return FALSE;
    }
    
    port = (igmp_from & 0x00ff0000);
    #ifdef IGMP_MLD_DEBUG
    print_debug("phy port = 0x%x ", port);
    #endif
    
    for (re=gp->igmpg_members; re; re=re->igmpr_next){
        if(port == (re->igmpr_from & 0x00ff0000)){
            #ifdef IGMP_MLD_DEBUG
            print_debug("port not the last");
            #endif
            flag = TRUE;
            break;
        }
    }

    if(TRUE == flag)
        return TRUE;

    port = port>>16;
    group_addr = ntohl(gp->igmpg_addr.s_addr);
    mac_address[0] = ZON_IGMP_MAC_ADDR0;
    mac_address[1] = ZON_IGMP_MAC_ADDR1;
    mac_address[2] = ZON_IGMP_MAC_ADDR2;
    mac_address[3] = (unsigned char)((group_addr>>16)&0x7f);
    mac_address[4] = (unsigned char)((group_addr>>8)&0xff);
    mac_address[5] = (unsigned char)(group_addr&0xff);

    
    rv = igmp_cmd_mcast_addr_leave(vlan_id, mac_address, port);
    #ifdef IGMP_MLD_DEBUG
    print_debug("rv = %d ",rv);
    #endif

    return TRUE;
}

//added by bert.lee
int ts_IgmpPktIpTypeParser(char *igmp_data, uint32 *ipType, uint32 *dir)
{
	uint32 offset_len = 0;
	uint32 gem_flag = 0;
	//uint32 dir = TS_MULTICAST_DIR_END;
	 if(NULL == igmp_data ){
        print_err("Error : Check multicast packet vlan fail!");
        return FALSE;
    }

	 offset_len = offset_len + 2*TS_IGMP_MACADDR_OFFSET_LEN;

	 //GEMVID
	 if( (PON_US_OTAG_DIRECT_TPID>>8)==igmp_data[offset_len] && (PON_US_OTAG_DIRECT_TPID&0x00ff)==igmp_data[offset_len+1])
	 {
		offset_len = offset_len + TS_IGMP_GEMVID_OFFSET_LEN;
		gem_flag = 1;
		*dir = TS_MULTICAST_DIR_UPSTREAM;
		 if( (0x81==igmp_data[offset_len] && 0x00==igmp_data[offset_len+1]) || (0x88==igmp_data[offset_len] && 0xa8==igmp_data[offset_len+1]) )
		 {     
		 	  //CVID
              offset_len = offset_len + TS_IGMP_VLAN_OFFSET_LEN;  
			  if( (0x81==igmp_data[offset_len] && 0x00==igmp_data[offset_len+1]) || (0x88==igmp_data[offset_len] && 0xa8==igmp_data[offset_len+1]) )
			  {
			  	  //SVID
				  offset_len = offset_len + TS_IGMP_VLAN_OFFSET_LEN;   
              }
           }

	 }
	 
	 if( (0x81==igmp_data[offset_len] && 0x00==igmp_data[offset_len+1]) || (0x88==igmp_data[offset_len] && 0xe8==igmp_data[offset_len+1]) )
	 {  
		*dir = TS_MULTICAST_DIR_DOWNSTREAM;		
		offset_len = offset_len + TS_IGMP_VLAN_OFFSET_LEN;	  
			   
	   if( (0x81==igmp_data[offset_len+1]) && (0x00==igmp_data[offset_len+1]) || (0x88==igmp_data[offset_len] && 0xa8==igmp_data[offset_len+1]) )
	   {
			offset_len = offset_len + TS_IGMP_VLAN_OFFSET_LEN;
	   }
			   
	}
	print_debug("offset_len(%d)-(%02x:%02x:%02x:%02x:%02x:%02x), igmp_data[offset_len](0x%02x%02x)",offset_len, \
		igmp_data[0],igmp_data[1],igmp_data[2],igmp_data[3],igmp_data[4],igmp_data[5],igmp_data[offset_len],igmp_data[offset_len+1]);
	if( igmp_data[0] == 0x01 && igmp_data[1] == 0x00 && igmp_data[2] == 0x5e)
	{
		 if( (0x08==igmp_data[offset_len] && 0x00==igmp_data[offset_len+1])  )
		 {
		 	*ipType = TS_MULTICAST_TYPE_IPV4;
		 }
		 else
		 {
		 	print_debug("Warning: multicast ip type error! (A-%d)",TS_MULTICAST_RETURN_PARSER_ERR);
			return TS_MULTICAST_RETURN_PARSER_ERR;
		 }
	}
	else if( igmp_data[0] == 0x33 && igmp_data[1] == 0x33 )
	{

		 if( (0x86==igmp_data[offset_len] && 0xdd==igmp_data[offset_len+1]) )
		 {
		 	*ipType = TS_MULTICAST_TYPE_IPV6;
		 }

		 else
		 {
		 	print_debug("Warning: multicast ip type error! (B-%d)",TS_MULTICAST_RETURN_PARSER_ERR);
			return TS_MULTICAST_RETURN_PARSER_ERR;
		 }
	}
	 return TS_MULTICAST_RETURN_OK;
}

int ts_igmp_check_vlan(char *igmp_data, unsigned char *vlan_num,
            uint16 *igmp_otmv, uint16 *igmp_ov, uint16 *igmp_iv, uint8 *flag_gem)
{
    uint16 vlan_temp = 0;

    if(NULL == igmp_data || NULL == vlan_num || NULL == igmp_otmv || NULL == igmp_ov || NULL == igmp_iv){
        print_err("Error : Check multicast packet vlan fail!");
        return FALSE;
    }
    
    if( (PON_US_OTAG_DIRECT_TPID>>8)==igmp_data[12] && (PON_US_OTAG_DIRECT_TPID&0x00ff)==igmp_data[13]){
             
           vlan_temp = (igmp_data[14]<<8) | igmp_data[15];
           vlan_temp &= 0x0fff; 
           *igmp_otmv = vlan_temp;
           *vlan_num = *vlan_num+1;
           *flag_gem = TRUE;
           
           if( (0x81==igmp_data[16] && 0x00==igmp_data[17]) || (0x88==igmp_data[16] && 0xa8==igmp_data[17]) ){
               
               vlan_temp = (igmp_data[18]<<8) | igmp_data[19];
               vlan_temp &= 0x0fff; 
               *igmp_ov = vlan_temp;
               *vlan_num = *vlan_num+1;
                   
           }

           if( (0x81==igmp_data[20] && 0x00==igmp_data[21]) || (0x88==igmp_data[20] && 0xa8==igmp_data[21]) ){
               
               vlan_temp = (igmp_data[22]<<8) | igmp_data[23];
               vlan_temp &= 0x0fff; 
               *igmp_iv = vlan_temp;
               *vlan_num = *vlan_num+1;
               
           }
           
       }

       //有VLAN但不带gem的
       if( (0x81==igmp_data[12] && 0x00==igmp_data[13]) || (0x88==igmp_data[12] && 0xa8==igmp_data[13]) ){  
            
           vlan_temp = (igmp_data[14]<<8) | igmp_data[15];
           vlan_temp &= 0x0fff; 
           *igmp_ov = vlan_temp;
           *vlan_num = *vlan_num+1;
           
           if( (0x81==igmp_data[16]) && (0x00==igmp_data[17])  ){
               vlan_temp = (igmp_data[18]<<8) | igmp_data[19];
               vlan_temp &= 0x0fff; 
               *igmp_iv = vlan_temp;
               *vlan_num = *vlan_num+1;
           }
           
       }
       
      //不带VLAN
      if( ((PON_US_OTAG_DIRECT_TPID>>8 !=igmp_data[12]) && (PON_US_OTAG_DIRECT_TPID&0x00ff!=igmp_data[13])) &&
       ((0x81==igmp_data[12] && 0x00!=igmp_data[13]) || (0x88==igmp_data[12] && 0xa8!=igmp_data[13])) ){
           #ifdef IGMP_MLD_DEBUG
           #endif
           *vlan_num = 0;
       }
    return TRUE;
}



int ts_igmprt_onu_preview(igmp_interface_t *ifp)
{
    return 0;

}


int ts_igmp_onu_port_vlan_add(unsigned int igmpg_addr, unsigned short vlan_id, unsigned int igmp_from)
{
    return 0;
}


int ts_igmp_onu_port_vlan_del(unsigned int igmpg_addr, unsigned short vlan_id, unsigned int igmp_from, bool *port_valid)
{
    return 0;
}

#if 0   //modified by mandy @20190524
int sw_service_port_l2_mcast_add(sal_mac_addr_t bc_mac, bcm_port_t phy_port, bcm_vlan_t mcast_vlan)
{
    int rv, unit = 0;
    bcm_l2_addr_t l2_addr;
    bcm_port_t pon_portid;
    bcm_gport_t guni;

    #if 0
    int igmp_addr = 0;
    ulong igmp_addr_s = 0;
    ulong igmp_addr_e = 0;
    igmp_addr_s = g_igmp_groupaddr_vlan_config[i]->igmp_groupadd_start_ip;
    igmp_addr_e = g_igmp_groupaddr_vlan_config[i]->igmp_groupadd_end_ip;
    for(i = igmp_addr_s; i <= igmp_addr_e;i++){
    	memset(&l2_addr, 0x00, sizeof(bcm_l2_addr_t));
    	memset(&bc_mac, 0x00, sizeof(bcm_mac_t));

    	igmp_addr = i >> 16 & 0xff;
    	bc_mac[3] = igmp_addr;
    	
    	igmp_addr = i >> 8 & 0xff;
    	bc_mac[4] = igmp_addr;
    	
    	igmp_addr = i >> 0 & 0xff;
    	bc_mac[5] = igmp_addr;
    #endif

    bcm_vlan_control_vlan_t vlan_control;
    bcm_multicast_t bc_group;
    bcm_if_t encap_id;

    bcm_l2_addr_t_init(&l2_addr, bc_mac, mcast_vlan);
    pon_portid = if_sw_to_panel(phy_port);
    BCM_GPORT_LOCAL_SET(guni, phy_port);

    PRINT_LOG(PRINT_VAL, "port=%d pon_portid=%d", phy_port, pon_portid);

    bc_group = g_vport_igmp[pon_portid-1].bc_group;
    encap_id = g_vport_igmp[pon_portid-1].encap_id;

    //l2_addr.flags = BCM_L2_STATIC|BCM_L2_MCAST;
    l2_addr.flags = BCM_L2_STATIC;
    l2_addr.l2mc_group = bc_group;
    l2_addr.encap_id = encap_id;
    l2_addr.port = guni;
    PRINT_LOG(PRINT_VAL, "guni=0x%x l2mc_group=0x%x encap_id=0x%x", guni, l2_addr.l2mc_group, l2_addr.encap_id);
    rv = bcm_l2_addr_add(unit, &l2_addr);
    if(rv){
        print_err("==>[Error] l2_addr_add fail, phy_port = %d, bc_group = %d, encap_id = %d, rv = %d!", phy_port, bc_group, encap_id, rv);
        return rv;
    }

    return 0;
}

int sw_service_port_l2_mcast_del(sal_mac_addr_t bc_mac, bcm_vlan_t mcast_vlan)
{
	int rv;
	int unit = 0;
	
	PRINT_LOG(PRINT_VAL, "bc_mac=%x:%x:%x:%x:%x:%x"
		, bc_mac[0], bc_mac[1], bc_mac[2]
		, bc_mac[3], bc_mac[4], bc_mac[5]);
	PRINT_LOG(PRINT_VAL, "mcast_vlan=%d", mcast_vlan);
	rv = bcm_l2_addr_delete(unit, bc_mac, mcast_vlan);	
	if(rv)
		print_err("L2 addr del failed.(%d)", rv);

	return rv;
}
#else
int sw_service_port_l2_mcast_add(UINT8 *mac, UINT8 phy_port, UINT16 vlanId)
{
    int rv = 0;
    ts_mcastAddr_entry_t *mcastAddrEntry;
    UINT8 pon_portId;
    int group;
    UINT8 isExist = FALSE;

    mcastAddrEntry = ts_searchMcastAddrEntry_by_mac_vid(mac, vlanId);
    if(mcastAddrEntry){
        group = mcastAddrEntry->group;
        isExist = TRUE;
    }
    else{
        rv = ts_sw_mcast_group_create(&group);
        if(rv != 0){
            print_err("==>[Error] mcast_group_create fail, group = %d, rv = %d!", group, rv);
            return rv;
        }
    }
    pon_portId = if_sw_to_panel(phy_port);
    rv = ts_sw_mcast_l2_addr_add(mac, vlanId, group);
    if(rv != 0){
        print_err("==>[Error] mcast_l2_addr_add fail, mac = %02x:%02x:%02x:%02x:%02x:%02x, vlanId = %d, group = %d, phy_port = %d, pon_portId = %d, rv = %d!"
                                        , mac[0], mac[1], mac[2]
                                        , mac[3], mac[4], mac[5]
                                        , vlanId, group, phy_port, pon_portId, rv);
        return rv;
    }
    
    if(TRUE == isExist){
        if(!TS_PON_IS_MCAST_MEMBER_PORT(mcastAddrEntry, pon_portId)){
            rv = ts_sw_mcast_member_port_add(group, pon_portId);
            if(rv != 0){
                print_err("==>[Error] mcast_member_port_add fail, mac = %02x:%02x:%02x:%02x:%02x:%02x, vlanId = %d, group = %d, phy_port = %d, pon_portId = %d, rv = %d!"
                                                , mac[0], mac[1], mac[2]
                                                , mac[3], mac[4], mac[5]
                                                , vlanId, group, phy_port, pon_portId, rv);
                return rv;
            }
            TS_MCAST_MEMBER_PORT_ADD(mcastAddrEntry, pon_portId);
        }
    }
    else{
        rv = ts_sw_mcast_member_port_add(group, pon_portId);
        if(rv != 0){
            print_err("==>[Error] mcast_member_port_add fail, mac = %02x:%02x:%02x:%02x:%02x:%02x, vlanId = %d, group = %d, phy_port = %d, pon_portId = %d, rv = %d!"
                                            , mac[0], mac[1], mac[2]
                                            , mac[3], mac[4], mac[5]
                                            , vlanId, group, phy_port, pon_portId, rv);
            return rv;
        }
        mcastAddrEntry = ts_allocateMcastAddrEntry();
        if(!mcastAddrEntry)
            return ERR_NO_RESOURCE;

        mcastAddrEntry->vlanId = vlanId;
        memcpy(mcastAddrEntry->mac, mac, 6);
        mcastAddrEntry->group = group;
        TS_MCAST_MEMBER_PORT_ADD(mcastAddrEntry, pon_portId);
        ts_linkMcastAddrEntry(mcastAddrEntry);
        
    }

    return 0;
}

int sw_service_port_l2_mcast_del(UINT8 *mac, UINT8 phy_port, UINT16 vlanId)
{
    int rv = 0;
    ts_mcastAddr_entry_t *mcastAddrEntry;
    UINT8 pon_portId;
    int group;

    pon_portId = if_sw_to_panel(phy_port);
    mcastAddrEntry = ts_searchMcastAddrEntry_by_mac_vid(mac, vlanId);
    if(!mcastAddrEntry){
        print_err("==>[Warning] not exist, mac = %02x:%02x:%02x:%02x:%02x:%02x, vlanId = %d, phy_port = %d, pon_portId = %d!"
                                        , mac[0], mac[1], mac[2]
                                        , mac[3], mac[4], mac[5]
                                        , vlanId, phy_port, pon_portId);
        return 0;
    }
    group = mcastAddrEntry->group;
    if(!TS_PON_IS_MCAST_MEMBER_PORT(mcastAddrEntry, pon_portId)){
        print_err("==>[Warning] not member port, mac = %02x:%02x:%02x:%02x:%02x:%02x, vlanId = %d, phy_port = %d, pon_portId = %d!"
                                        , mac[0], mac[1], mac[2]
                                        , mac[3], mac[4], mac[5]
                                        , vlanId, phy_port, pon_portId);
        return 0;
    }
    rv = ts_sw_mcast_member_port_remove(group, pon_portId);
    if(rv != 0){
        print_err("==>[Error] mcast_member_port_remove fail, mac = %02x:%02x:%02x:%02x:%02x:%02x, vlanId = %d, group = %d, phy_port = %d, pon_portId = %d, rv = %d!"
                                        , mac[0], mac[1], mac[2]
                                        , mac[3], mac[4], mac[5]
                                        , vlanId, group, phy_port, pon_portId, rv);
        return rv;
    }
    TS_MCAST_MEMBER_PORT_REMOVE(mcastAddrEntry, pon_portId);
    if(0 == mcastAddrEntry->portBitmap){
        rv = ts_sw_mcast_l2_addr_delete(mac, vlanId);
         if(rv != 0){
            print_err("==>[Error] mcast_l2_addr_delete fail, mac = %02x:%02x:%02x:%02x:%02x:%02x, vlanId = %d, group = %d, phy_port = %d, pon_portId = %d, rv = %d!"
                                            , mac[0], mac[1], mac[2]
                                            , mac[3], mac[4], mac[5]
                                            , vlanId, group, phy_port, pon_portId, rv);
            //return rv;
        }
        rv = ts_sw_mcast_group_destroy(group);
        if(rv != 0){
            print_err("==>[Error] group_destroy fail, group = %d, rv = %d!", group, rv);
            //return rv;
        }
        ts_deleteMcastAddrEntry(mcastAddrEntry);
    }

    return 0;
}

#endif  //ended of mandy @20190524

int ts_bcm_igmp_group_pon_port_add(unsigned int group_addr, 
        unsigned short vlan_id, unsigned int igmp_from)
{
    int i, rv, size;
    unsigned char mac_address[6];
    igmp_group_vlan_port_t *p = NULL;
    unsigned short port, pon_id, onu_id, phy_port;

    if(ZON_IGMP_FROM_UP == (igmp_from>>24)){
			return -1;
    }
    mac_address[0] = ZON_IGMP_MAC_ADDR0;
    mac_address[1] = ZON_IGMP_MAC_ADDR1;
    mac_address[2] = ZON_IGMP_MAC_ADDR2;
    mac_address[3] = (unsigned char)((group_addr>>16)&0x7f);
    mac_address[4] = (unsigned char)((group_addr>>8)&0xff);
    mac_address[5] = (unsigned char)(group_addr&0xff);

    /* 得到olt id */
    port = (igmp_from>>16)&0xff;    //phy_port

    onu_id = (igmp_from>>8)&0xff;
    if(onu_id > 127){
        print_err("Error : ONU ID error!");
        return -1;
    }
    //add by stephen, 20150610
    rv = igmp_sw_get_logic_port_by_phy_port(port);
    if(rv < 0){
        print_err("Error : IGMP get logic port fail!");
        return -1;
    }
    
    if(rv < IGMP_PON_MIN  || rv > IGMP_PON_MAX){
        print_err("Error : IGMP PON ID error!");
        return -1;
    }
        
    pon_id  = rv - 1;

    #ifdef IGMP_MLD_DEBUG 
    print_debug("pon_id = %d\n",  pon_id);
    print_debug("onu_id = %d\n",  onu_id);
    #endif
    
    for(i=0; i<MAX_IGMP_VLANID; i++){
        /* 如果这个组播组建立，存在在switch中，返回vlan id */
        if(NULL != g_igmp_group_vlan_port_table[i]
            && g_igmp_group_vlan_port_table[i]->igmp_group_addr == group_addr
            && g_igmp_group_vlan_port_table[i]->igmp_vlan_id == vlan_id)
        {
            #ifdef IGMP_MLD_DEBUG 
            print_debug("vlan_id=%d, mac_address=%02x:%02x:%02x:%02x:%02x:%02x, port=%d\n"
                , vlan_id
                , mac_address[0]
                , mac_address[1]
                , mac_address[2]
                , mac_address[3]
                , mac_address[4]
                , mac_address[5]
                , port);
            #endif
            if(!g_igmp_group_vlan_port_table[i]->igmp_create_flag){
                //Modefine by sammy@2018/7/20
                //ts_broadcom_mcast_group_create(vlan_id, mac_address);
                igmp_cmd_mcast_addr_add(vlan_id, mac_address, 0, 0);
            }

            //print_err("==>PON AAAA vlan_id = %d, mac_address=%02x:%02x:%02x:%02x:%02x:%02x, port=%d!"
            //                    , vlan_id, mac_address[0], mac_address[1], mac_address[2], mac_address[3]
            //                    , mac_address[4], mac_address[5], port);

            #if 0   //masked by mandy @20190524
            rv = igmp_cmd_mcast_addr_join(vlan_id, mac_address, port);
            if(0 != rv){
                print_err("==>[Error] 111 mcast_addr_join fail, vlan_id = %d, mac_address=%02x:%02x:%02x:%02x:%02x:%02x, port=%d, rv = %d!"
                                    , vlan_id, mac_address[0], mac_address[1], mac_address[2], mac_address[3]
                                    , mac_address[4], mac_address[5], port, rv);
                //return -2;
            }   
            #endif  //ended
            
            /*Add l2 mcast for VP(downstrems GEM 4095)*/
            //print_err("==>PON BBBB vlan_id = %d, mac_address=%02x:%02x:%02x:%02x:%02x:%02x, port=%d!"
            //                    , vlan_id, mac_address[0], mac_address[1], mac_address[2], mac_address[3]
            //                    , mac_address[4], mac_address[5], port);

            rv = sw_service_port_l2_mcast_add(mac_address, port, vlan_id);
            if(rv){
                print_err("==>[Error] 222 sw_service_port_l2_mcast_add fail, vlan_id = %d, mac_address=%02x:%02x:%02x:%02x:%02x:%02x, port=%d, rv = %d!"
                                    , vlan_id, mac_address[0], mac_address[1], mac_address[2], mac_address[3]
                                    , mac_address[4], mac_address[5], port, rv);
                return rv;
            }
            
            /* 把相应的switch的port置位，表示该端口加入了这个组播组 */
            //Modefine by sammy@2018/7/20
            //g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port |= 0x01<<port;
            g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port |= 0x01<<pon_id;

            /* 记录是哪个ONU加入了这个组 */
            //modified by stephen, 20150610
            if(onu_id < 64){
                g_igmp_group_vlan_port_table[i]->igmp_pon_onu_port_1[pon_id] |= (0x01ULL<<onu_id);
            }
            else if((onu_id >=64) && (onu_id <=127)){
                onu_id = onu_id - 64;
                g_igmp_group_vlan_port_table[i]->igmp_pon_onu_port_2[pon_id] |= (0x01ULL<<onu_id);
            }
            
            return 0;
        }
    }
    
    /* 在这儿返回，表示没有记录组播组相关信息 */
    //print_debug("-\n");
    return -3;
}



int ts_bcm_igmp_group_pon_port_del(unsigned long group_addr
    , unsigned short vlan_id, unsigned int igmp_from)
{
    int i, rv, size;
    unsigned char mac_address[6];
    igmp_group_vlan_port_t *p = NULL;
    unsigned short port, pon_id, onu_id;

    if(ZON_IGMP_FROM_UP == (igmp_from>>24)){
        return -1;
    }

    #ifdef IGMP_MLD_DEBUG 
    print_debug("group_addr = 0x%x ,  vlan_id =%d , igmp_from =0x%x \n"
            ,  group_addr, vlan_id, igmp_from);
    #endif

    
    mac_address[0] = ZON_IGMP_MAC_ADDR0;
    mac_address[1] = ZON_IGMP_MAC_ADDR1;
    mac_address[2] = ZON_IGMP_MAC_ADDR2;
    mac_address[3] = (unsigned char)((group_addr>>16)&0x7f);
    mac_address[4] = (unsigned char)((group_addr>>8)&0xff);
    mac_address[5] = (unsigned char)(group_addr&0xff);

    /* 得到olt id */
    port = (igmp_from>>16)&0xff;
    onu_id = (igmp_from>>8)&0xff;
    if(onu_id > 127){
        print_err("Error : ONU ID error!");
        return -1;
    }
    
    rv = igmp_sw_get_logic_port_by_phy_port(port);
    if(rv < 0){
        print_err("Error : IGMP get logic port fail!");
        return EXIT_ERR;
    }

    if(rv < IGMP_PON_MIN || rv >IGMP_PON_MAX){
        print_err("Error : IGMP PON ID error!");
        return EXIT_ERR;
    }

    pon_id  = rv - 1;

    #ifdef IGMP_MLD_DEBUG 
    print_debug("pon_id = %d\n",  pon_id);
    print_debug("onu_id = %d\n",  onu_id);
    #endif
    
    for(i=0; i<MAX_IGMP_VLANID; i++){
        /* 如果这个组播组建立，存在在switch中，返回vlan id */
        if(NULL != g_igmp_group_vlan_port_table[i]
            && g_igmp_group_vlan_port_table[i]->igmp_group_addr == group_addr
            && g_igmp_group_vlan_port_table[i]->igmp_vlan_id == vlan_id)
        {   
            /* 删除是哪个ONU加入了这个组 */
            if(onu_id < 64)
                g_igmp_group_vlan_port_table[i]->igmp_pon_onu_port_1[pon_id] &= ~(0x01ULL<<onu_id);
            else if((onu_id >= 64)&&(onu_id <= 127)){
                onu_id = onu_id - 64;
                g_igmp_group_vlan_port_table[i]->igmp_pon_onu_port_2[pon_id] &= ~(0x01ULL<<onu_id);
            }
            /* 同时这里需要给ONU做一定的处理
                    ，因为这个ONU不接受这个组的数据了
                    ，这里等调试的时候再加, king zhu, 20130121 */
            #ifdef IGMP_MLD_DEBUG
            print_debug("pon_onu_port_1:0x%llx, pon_onu_port_2:0x%llx, i =%d\n"
                , g_igmp_group_vlan_port_table[i]->igmp_pon_onu_port_1[pon_id]
                , g_igmp_group_vlan_port_table[i]->igmp_pon_onu_port_2[pon_id]
                , i);
            #endif

            /* 这个表示0, 则表示这个PON 口下没有ONU接受这个组播组的数据了
                    ，删除它 */
            if((0 == g_igmp_group_vlan_port_table[i]->igmp_pon_onu_port_1[pon_id])
                &&(0 == g_igmp_group_vlan_port_table[i]->igmp_pon_onu_port_2[pon_id]))
            {
                #ifdef IGMP_MLD_DEBUG
                print_debug("vlan_id=%d, mac_address=%02x:%02x:%02x:%02x:%02x:%02x, port=%d\n"
                    , vlan_id
                    , mac_address[0]
                    , mac_address[1]
                    , mac_address[2]
                    , mac_address[3]
                    , mac_address[4]
                    , mac_address[5]
                    , port);
                 #endif

                #if 0   //masked by mandy @20190524
                rv = igmp_cmd_mcast_addr_leave(vlan_id, mac_address, port);
                if(0 != rv){
                    print_err("Error : IGMP cmd mcast address port leave fail, rv = %d!",rv);
                    //return -2;
                }
                #endif  //ended
                
                /*Del l2 mcast mac for VP(downstrems GEM 4095)*/
                rv = sw_service_port_l2_mcast_del(mac_address, port, vlan_id);
                if(rv){
                    print_err("==>[Error] 333 l2_mcast_del fail, vlan_id = %d, mac_address=%02x:%02x:%02x:%02x:%02x:%02x, port=%d, rv = %d!"
                                        , vlan_id, mac_address[0], mac_address[1], mac_address[2], mac_address[3]
                                        , mac_address[4], mac_address[5], port, rv);
                    return rv;
                }

                /* 把相应的switch的port清0，表示该PON端口离开了这个组播组 */
                g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port &= ~(0x01<<pon_id);
            }

            #ifdef IGMP_MLD_DEBUG 
            printf("igmp_cmd_mcast_addr_leave done \n");
            #endif

            return 0;
        }
    }

    /* 在这儿返回，表示没有记录组播组相关信息 */
    #ifdef IGMP_MLD_DEBUG
    print_debug("-\n");
    #endif
    return -3;
}


#if 0
int ts_bcm_igmp_group_ge_port_add(unsigned int igmpg_addr, unsigned short vlan_id)
{

}
#endif

/* 如果PON口关于一个组播组没有了，上行口GE就要删除这个组播组为设置 */
int ts_bcm_igmp_group_ge_port_del(unsigned long group_addr, unsigned short vlan_id)
{
    int i, rv, size;
    unsigned char mac_address[6];
    igmp_group_vlan_port_t *p = NULL;
    unsigned short port=0, pon_id=0,phy_port=0;
    
    mac_address[0] = ZON_IGMP_MAC_ADDR0;
    mac_address[1] = ZON_IGMP_MAC_ADDR1;
    mac_address[2] = ZON_IGMP_MAC_ADDR2;
    mac_address[3] = (unsigned char)((group_addr>>16)&0x7f);
    mac_address[4] = (unsigned char)((group_addr>>8)&0xff);
    mac_address[5] = (unsigned char)(group_addr&0xff);
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("%s %d\n", __func__, __LINE__);
    #endif
    
    for(i=0; i<MAX_IGMP_VLANID; i++){
        /* 如果这个组播组建立，存在在switch中，返回vlan id */
        if(NULL != g_igmp_group_vlan_port_table[i]
            && g_igmp_group_vlan_port_table[i]->igmp_group_addr == group_addr
            && g_igmp_group_vlan_port_table[i]->igmp_vlan_id == vlan_id)
        {

            /* 这个表示所有的PON端口没有了这个组播组 */
            if(0==(g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port&IGMP_VLAN_PORT_TBL_PON))
            {
                
                for(port=IGMP_GE_LOGIC_MIN; port<=IGMP_XGE_LOGIC_MAX; port++){

                    if(0x01 == ((g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port>>(port-1)&0x01)))
                    {   
                        
                        phy_port = if_panel_to_sw(port);
                        #ifdef IGMP_MLD_DEBUG
                        print_debug(" g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port =0x%x ", 
                            g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port);
                        print_debug("vlan_id=%d, mac_address=%02x:%02x:%02x:%02x:%02x:%02x, port=%d\n"
                            , vlan_id
                            , mac_address[0]
                            , mac_address[1]
                            , mac_address[2]
                            , mac_address[3]
                            , mac_address[4]
                            , mac_address[5]
                            , port);
                         print_debug("phy_port = %d",phy_port);  
                        #endif


                        //端口leave
                        rv = igmp_cmd_mcast_addr_leave(vlan_id, mac_address, phy_port);
                        if(0 != rv){
                            print_err("Error : IGMP cmd mcast address port leave fail, rv = %d!",rv);
                            return -2;
                        }
                        
                        /* 把相应的switch的port清0，表示该GE端口离开了这个组播组 */
                        g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port &= ~(0x01U<<(port-1));
                        #ifdef IGMP_MLD_DEBUG
                        print_debug("g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port =0x%x\n", 
                            g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port);
                        #endif
                        /* 在switch中删除这个组播组 */
                        rv = igmp_cmd_mcast_addr_delete(vlan_id, mac_address);
                        if(0 != rv){
                            print_err("Error : IMGP cmd mcast address delete fali!");
                            return -2;
                        }
                        g_igmp_group_vlan_port_table[i]->igmp_create_flag = FALSE;
                    }
                }
            }

            return 0;
        }
    }
    #ifdef IGMP_MLD_DEBUG
    /* 在这儿返回，表示没有记录组播组相关信息 */
    print_debug("%s %d\n", __func__, __LINE__);
    #endif
    return -3;
}
//Added by vishwa
int ts_bcm_igmp_group_ge_pon_port_del(unsigned long group_addr, unsigned short vlan_id,unsigned int igmp_from)
{
    int i, rv, size;
    unsigned char mac_address[6];
    igmp_group_vlan_port_t *p = NULL;
    unsigned short port=0, pon_id=0,phy_port=0;

    mac_address[0] = ZON_IGMP_MAC_ADDR0;
    mac_address[1] = ZON_IGMP_MAC_ADDR1;
    mac_address[2] = ZON_IGMP_MAC_ADDR2;
    mac_address[3] = (unsigned char)((group_addr>>16)&0x7f);
    mac_address[4] = (unsigned char)((group_addr>>8)&0xff);
    mac_address[5] = (unsigned char)(group_addr&0xff);
    unsigned int phy_port_igmp_from;
    unsigned int panel_port_igmp_from;
    phy_port_igmp_from = (igmp_from >> 16) & 0xFF;
    panel_port_igmp_from= if_sw_to_panel(phy_port_igmp_from);
    print_debug("physical Port %u\n", phy_port_igmp_from);
    print_debug("panel Port : %u\n", panel_port_igmp_from);

    #ifdef IGMP_MLD_DEBUG
    print_debug("%s %d\n", __func__, __LINE__);
    #endif

    for(i=0; i<MAX_IGMP_VLANID; i++){
        if(NULL != g_igmp_group_vlan_port_table[i]
            && g_igmp_group_vlan_port_table[i]->igmp_group_addr == group_addr
            && g_igmp_group_vlan_port_table[i]->igmp_vlan_id == vlan_id)
    {

                for(port=IGMP_PON_MIN; port<=IGMP_XGE_LOGIC_MAX; port++){

              if(0x01 == ((g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port>>(port-1)&0x01)) &&port == panel_port_igmp_from)
                    {

                        phy_port = if_panel_to_sw(port);

                        print_debug(" g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port =0x%x ",
                            g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port);
                        print_debug("vlan_id=%d, mac_address=%02x:%02x:%02x:%02x:%02x:%02x, port=%d\n"
                            , vlan_id
                            , mac_address[0]
                            , mac_address[1]
                            , mac_address[2]
                            , mac_address[3]
                            , mac_address[4]
                            , mac_address[5]
                            , port);
                         print_debug("phy_port = %d",phy_port);

                        rv = igmp_cmd_mcast_addr_leave(vlan_id, mac_address, phy_port);
                        if(0 != rv){
                            print_err("Error : IGMP cmd mcast address port leave fail, rv = %d!",rv);
                            return -2;
                        }

		        //in multicast group,if the last port is deleted,entire group is deleted,flag updated to create again
  	                if(rv == MCAST_LEAVE_DELETED)
	                {
            		     g_igmp_group_vlan_port_table[i]->igmp_create_flag = FALSE;
           	        }

           		if(if_sw_to_panel(phy_port) <= SYS_PON_PORT_MAX)
            		{
                	     rv = bcm_vlan_translate_egress_action_delete(0,phy_port,vlan_id,0);
           	        }

                        g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port &= ~(0x01U<<(port-1));
                        print_debug("g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port =0x%x\n",
                            g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port);
                    }
                }

            return 0;
        }
    }
    #ifdef IGMP_MLD_DEBUG
    print_debug("%s %d\n", __func__, __LINE__);
    #endif
    return -3;
}

#if 0
int ts_igmp_get_onu_port_authority(unsigned int igmpg_addr, unsigned short vlan_id, unsigned int igmp_from, unsigned char *onu_auth_mode)
{
    return 0;
}
#endif

//现在暂用不了flowid去get
int ts_onu_get_onu_id_by_flow_id(unsigned short pon_id, unsigned short vlan_id, unsigned char *onu_id)
{
    return 0;
}

int ts_igmp_get_eth3_mac_addr(unsigned char *mac_addr)
{
    int i;
    for(i=0; i<BYTES_IN_MAC_ADDRESS; i++){
        mac_addr[i] = (unsigned char)macAddress[i];
    }    

    return TRUE;

}

void ts_igmp_proxy_macaddr_init()
{
    memcpy(macAddress, g_switch_data.bcm0.addr, 6);

}

int ts_igmp_get_vlan_host_ip(unsigned short vlan_id, unsigned int *host_ip)
{
    int i;

    for(i=0; i<MAX_IGMP_VLANID; i++){
        if(NULL != g_igmp_vlan_config[i]
            && g_igmp_vlan_config[i]->igmp_vlan_id == vlan_id){
                #ifdef IGMP_MLD_DEBUG
                print_debug("cfg_vlan_id=%d, vlan_id=%d,i=%d\n"
                    ,g_igmp_vlan_config[i]->igmp_vlan_id, vlan_id, i);
                #endif
                *host_ip = g_igmp_vlan_config[i]->igmp_proxy_host_ip;
                if((0x0 != *host_ip) && (0xFFFFFFFF != *host_ip)){
                    #ifdef IGMP_MLD_DEBUG
                    printf(" vlan_id=%d, %d, host_ip=0x%x; 0x%x\n"
                        ,vlan_id, i, *host_ip, g_igmp_vlan_config[i]->igmp_proxy_host_ip);//king zhu debugs
                    #endif
                    return TRUE;
            }
        }
    }

    return FALSE;

}

int ts_igmp_get_vlan_router_ip(unsigned short vlan_id, unsigned long *router_ip_addr)
{
    int i;

    for(i=0; i<MAX_IGMP_VLANID; i++){
        if(NULL != g_igmp_vlan_config[i]
            && g_igmp_vlan_config[i]->igmp_vlan_id == vlan_id){
            *router_ip_addr = g_igmp_vlan_config[i]->router_ip_address;
            if((0x0 != *router_ip_addr) && (0xFFFFFFFF != *router_ip_addr)){
                return TRUE;
            }
        }
    }

    return FALSE;

}



int ts_igmp_ip_to_eth_mac(unsigned int ipaddr, unsigned char *mac_addr)
{
    mac_addr[0] = 0x01;
    mac_addr[1] = 0x00;
    mac_addr[2] = 0x5e;
    mac_addr[3] = (unsigned char)(ipaddr>>16)&0x7f;
    mac_addr[4] = (unsigned char)(ipaddr>>8)&0xff;
    mac_addr[5] = (unsigned char)ipaddr&0xff;
    
    return 0;
}

int ts_bcm_mcast_group_delete(unsigned short vlan_id, unsigned char *mac_addr)
{
    return 0;
}

void igmp_mld_global_control_set(bool flag)
{
    g_igmp_mld_global_config.control = flag;
    
    return;
}

bool igmp_mld_global_control_get(void)
{
    return g_igmp_mld_global_config.control;
}

int igmp_get_group_addr_config_vlan(unsigned long igmp_ip_addr)
{
    int channel;
    #ifdef IGMP_MLD_DEBUG
    print_debug("igmp_ip_addr = %x",igmp_ip_addr);
    #endif
    
    for(channel = 0; channel < MAX_IGMP_GROUPADDR; channel++){
        if(NULL == g_igmp_groupaddr_vlan_config[channel]){
            continue;
        }
        
        if(igmp_ip_addr>=g_igmp_groupaddr_vlan_config[channel]->igmp_groupadd_start_ip
            && igmp_ip_addr<=g_igmp_groupaddr_vlan_config[channel]->igmp_groupadd_end_ip)
        {
            #ifdef IGMP_MLD_DEBUG
            print_debug("chanel = %d, vlan_id = %d",channel,g_igmp_groupaddr_vlan_config[channel]->igmp_groupadd_vlan_id);
            #endif
            return g_igmp_groupaddr_vlan_config[channel]->igmp_groupadd_vlan_id;
        }
    }

    return ERR_EXIT;
    
}

#if defined(GPON_16_SUPPORT)	//modified by YCM @20190323
bool igmp_sw_check_phy_port_if_pon_port(unsigned short phy_port)
{
    if(((phy_port >= 1)&&(phy_port <= 8)) ||  ((phy_port >= 35)&&(phy_port <= 40)) || 25 == phy_port || 26 == phy_port){
        return TRUE;
    }
    return FALSE;

}
#elif defined(GPON_8_SUPPORT)	// 8pon
bool igmp_sw_check_phy_port_if_pon_port(unsigned short phy_port)
{
    if((phy_port >= 1)&&(phy_port <= 8)){
        return TRUE;
    }
    return FALSE;

}
#elif defined(PON_4_SUPPORT)
bool igmp_sw_check_phy_port_if_pon_port(unsigned short phy_port)
{
    if((phy_port >= 1)&&(phy_port <= 8)){
        return TRUE;
    }
    return FALSE;

}
#endif	//ended


int igmp_get_onu_id_port_id_by_vlan_id(unsigned short pon_id, 
        unsigned short vlan_id,  unsigned char *onu_id, unsigned char *port_id)
{
    int rv = IPC_OK;
    gpon_plat_msg msg;
    unsigned short gemport_id;
    unsigned char *p_onu_id = NULL;
    
    memset(&msg, 0x00, sizeof(gpon_plat_msg));
    msg.dev_id = GPON_DEVICE_DEFAULT_ID;
    msg.pon_id = pon_id - 1;
    msg.gem_port_id = vlan_id;
    //print_debug(" gem_port_id = %d, pon_id = %d !", msg.gem_port_id,msg.pon_id);

    rv = bsp_sw2gpon_get_oun_id_by_gem_id(&msg);
    if(IPC_OK != rv){
        if(GPON_GEMPORT_RT_GEMPORT_NOT_CONFIGURED == rv){
            #ifdef IGMP_MLD_DEBUG
            print_debug("  Failure: The gemport not configured!");
            #endif
        }
        else{
            #ifdef IGMP_MLD_DEBUG
            print_debug("  Error: Operation fail[%d]!", rv);
            #endif
        }

        return FALSE;
    }

    p_onu_id = (UINT8 *)&msg;
    *onu_id = *p_onu_id;
    *port_id = 0;
    

    return TRUE;
}


#if defined(GPON_16_SUPPORT)	//modified by YCM @20190323
bool igmp_sw_check_phy_num_if_ge_xe_port(unsigned short phy_port)
{
    
    if(  27 == phy_port ||((phy_port >= 32)&&(phy_port <= 34)) || 28 == phy_port || 30 == phy_port){
        return TRUE;
    }
    return FALSE;

}
#elif defined(GPON_8_SUPPORT)	// 8pon
bool igmp_sw_check_phy_num_if_ge_xe_port(unsigned short phy_port)
{
    
    if(((phy_port >= 21)&&(phy_port <= 24)) || 25 == phy_port || 27 == phy_port){
        return TRUE;
    }
    return FALSE;

}
#elif defined(PON_4_SUPPORT)
bool igmp_sw_check_phy_num_if_ge_xe_port(unsigned short phy_port)
{

    if(((phy_port >= 21)&&(phy_port <= 24)) || 25 == phy_port || 27 == phy_port){
	return TRUE;
    }
    return FALSE;

}
#endif	//ended


int igmp_mode_config_get(unsigned short vlan_id){
    int i;
    
    for(i=0; i<MAX_IGMP_VLANID; i++){
        if(NULL != g_igmp_vlan_config[i]
            && g_igmp_vlan_config[i]->igmp_vlan_id == vlan_id)
        {
            return g_igmp_vlan_config[i]->igmp_mode;
        }
    }
}

int igmp_untag_pkt_delete_vlan(uint8 *igmp_data,uint32 *data_len)
{
    uint8 data_temp[MAX_IGMP_DATA_SIZE] = {0};
    uint8 *p = NULL;
    uint8 len_temp = 0;
    if((*data_len>=MAX_IGMP_DATA_SIZE) || (NULL == igmp_data)){
        print_err("==>Error, pppoe relay untag pkt delete vlan fail.");
        return FALSE;
    } 
    
    p = igmp_data;
    len_temp = *data_len;
    
    memcpy(data_temp,igmp_data,sizeof(struct  igmp_mac_header_entry));
    p += sizeof(struct igmp_mac_header_entry);
    if( (0x81==igmp_data[12] && 0x00==igmp_data[13]) || 
        (0x88==igmp_data[12] && 0xa8==igmp_data[13]) ){  
        
        p +=4;
        len_temp -= 4;
        if( (0x81==igmp_data[16]) && (0x00==igmp_data[17])  ){
          p +=4;
          len_temp -= 4;
        }
       
    }
    
    memcpy(data_temp+sizeof(struct igmp_mac_header_entry),p,len_temp-sizeof(struct igmp_mac_header_entry));
    
    memcpy(igmp_data,data_temp,len_temp+sizeof(struct igmp_mac_header_entry));
    *data_len = len_temp;
    
    return TRUE;
}



#if 0
int igmp_sw_snooping_send_packet(unsigned char *igmp_data, unsigned int igmp_data_len, unsigned short vlan_id, unsigned int igmp_from)
{
    int rv, i, j, t;
    char sh_cmd[IGMP_SH_CMD_SIZE_MAX]={0}, data_str[IGMP_SND_DATA_SIZE_MAX]={0}, tmp_str[16]={0}, prt_str[64]={0};
    char data_temp[MAX_IGMP_DATA_SIZE] = {0};
    unsigned char *p = NULL ,*temp = NULL;
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    unsigned int index , vlan_num = 0 , send_len = 0;
    unsigned short port = 0 ,port_count = 0; 
    unsigned short port_buf[IGMP_GE_PORT_MAX+IGMP_XGE_PORT_MAX] = {0}; 
    unsigned short pon_port[IGMP_PON_MAX] = {0};
    unsigned long  cksum;
    u32_t phy_port_id = 0, link = 0;
    
    //Add by sammy@2019/1/8
    //uint64 v_port = 0;          //vlan all port 
    //uint64 untag_port = 0;      //vlan untag port 
    //uint64 port_temp = 0x01;
    int   port_flag = -1;    //TRUE IS TAG/FALSE IS UNTAG

    //Add by sammy@2019/1/10
    uint8 data2pon[MAX_IGMP_DATA_SIZE] = {0};
    uint32 len2pon = 0;
    
    //example: bcm-shell tx 1 TXUnit=0 Untagged=no DATA="01005e1313130050bf6be60e810003e808004500001c00010000ff020704c0a8010ce013131316c8f610e0131313ffffffffffffffffffffffffffffffffffff" Length=64 VLantag=1000
    if(igmp_data_len>IGMP_SND_DATA_SIZE_MAX || !igmp_data){
        return ERR_PARAMETER;
    }

    if(!ts_igmp_vlan_id_configure_done(vlan_id, &index)){
        print_warn("Error : Send packet fail,the mcast vlan(%d) is not configuration!",vlan_num);
        return -1;
    }

    igmp_vlan_p = g_igmp_vlan_config[index];
    
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("cksum = 0x%x",cksum);
    print_debug("index=%d igmp_vlan_p->igmp_up_port=0x%x\n", index, igmp_vlan_p->igmp_up_port);
    ts_igmp_dump_packet(LOG_DEBUG, (uint8*)igmp_data, igmp_data_len);
    print_debug("igmp_data_len = %d",igmp_data_len);
    #endif
    /*Modife by sammy@2019/3/21
    //Add by sammy@2019/1/8
    rv =  ts_get_portpm_by_vid(vlan_id,&v_port,&untag_port);
    if(IPC_OK != rv){
        print_err("Error, Get port tag flag fail(rv=%d).", rv);
        return FALSE;
    }
    */

    /*modified by YCM @20190408 for bcm.user crash*/
    memset(data2pon,0x00,sizeof(data2pon));
    memset(tmp_str,0x00,sizeof(tmp_str));
    memset(data_str,0x00,sizeof(data_str));

    //up
    if((ZON_IGMP_FROM_UP) != ((igmp_from>>24)&0xff)){ 
        //剥离数据包中的vlan
        p = igmp_data;
        temp = igmp_data + 1;
        
        for(i=0, j=0; i<igmp_data_len; i++)
        {
            if( ((PON_US_OTAG_DIRECT_TPID>>8) == *p &&  (PON_US_OTAG_DIRECT_TPID&0x00ff)  == *temp) ){ 
                vlan_num++;
                p +=4;
                temp +=4;
                i +=3;
                continue;
            }
            sprintf(tmp_str, "%02x", *p);
            strcat(data_str, tmp_str);
            data_temp[j] = *p;
            j++;
            p++;
            temp++;
        }
        /*剥离gem vlan 后重新计算FCS
        fcs_check_sum(data_temp, igmp_data_len-4-vlan_num*4, &cksum);
        for(i=0, j=24; i<4; i++, j=j-8)
        {
            sprintf(tmp_str, "%02x", (cksum>>j)&0x000000ff);
            strcat(data_str, tmp_str);
        }
        */
        #ifdef IGMP_MLD_DEBUG
        print_debug("cksum  = 0x%x",cksum);
        print_debug("vlan_num = %d",vlan_num);
        //print_debug("data_str = %s",data_str);
        //ts_igmp_dump_packet(LOG_DEBUG, (uint8*)data_temp, igmp_data_len-vlan_num*4);
        #endif
  
        //check ge
        for(port=IGMP_GE_LOGIC_MIN,i=0; port<=IGMP_XGE_LOGIC_MAX; port++,i++){
            if(0x01==((igmp_vlan_p->igmp_up_port>>(port-1))&0x01))
            {    
                port_buf[i] = port;
                port_count++;
                #ifdef IGMP_MLD_DEBUG     
                print_debug("port_buf[%d] = %d",i,port_buf[i]);
                #endif
            }
        }
        
        #ifdef IGMP_MLD_DEBUG
        print_debug("port_count = %d\n",port_count);
        #endif

        if(64 >(igmp_data_len   - vlan_num*4)){
            send_len = 64;
            p = data_str + (igmp_data_len   - vlan_num*4);
            for(t=0; t< 64 - (igmp_data_len   - vlan_num*4); t++)
            {
                strcat(data_str, "00");
                p++;
            }
        }
        
        for(i=0;i<IGMP_GE_PORT_MAX+IGMP_XGE_PORT_MAX;i++){
            if(0 == port_buf[i])
                continue;
            memset(prt_str, 0x00, sizeof(prt_str));

			#if defined(GPON_16_SUPPORT)	//modified by YCM @20190323
	            if(IGMP_GE_LOGIC_MIN == port_buf[i])
	                sprintf(prt_str, "ge10"); //ge1 port
	            else if(IGMP_GE_LOGIC_MIN+1 == port_buf[i])
	                sprintf(prt_str, "ge11"); //ge2 port
	            else if(IGMP_GE_LOGIC_MIN+2 == port_buf[i])
	                sprintf(prt_str, "ge12"); //ge2 port
	            else if(IGMP_GE_LOGIC_MIN+3 == port_buf[i])
	                sprintf(prt_str, "ge13"); //ge3 port
	            else if(IGMP_XGE_LOGIC_MIN == port_buf[i])
	                sprintf(prt_str, "xe0"); //xge1 port
	            else if(IGMP_XGE_LOGIC_MAX == port_buf[i])
	                sprintf(prt_str, "xe1"); //xge2 port
	            else
	                continue;
			#elif defined(GPON_8_SUPPORT || PON_4_SUPPORT)	//8pon
				if(IGMP_GE_LOGIC_MIN == port_buf[i])
					sprintf(prt_str, "ge8"); //ge1 port
				else if(IGMP_GE_LOGIC_MIN+1 == port_buf[i])
					sprintf(prt_str, "ge9"); //ge2 port
				else if(IGMP_GE_LOGIC_MIN+2 == port_buf[i])
					sprintf(prt_str, "ge10"); //ge2 port
				else if(IGMP_GE_LOGIC_MIN+3 == port_buf[i])
					sprintf(prt_str, "ge11"); //ge3 port
				else if(IGMP_XGE_LOGIC_MIN == port_buf[i])
					sprintf(prt_str, "xe0"); //xge1 port
				else if(IGMP_XGE_LOGIC_MAX == port_buf[i])
					sprintf(prt_str, "xe1"); //xge2 port
				else
					continue;
			#else
				if(IGMP_GE_LOGIC_MIN == port_buf[i])
					sprintf(prt_str, "ge10"); //ge1 port
				else if(IGMP_GE_LOGIC_MIN+1 == port_buf[i])
					sprintf(prt_str, "ge11"); //ge2 port
				else if(IGMP_GE_LOGIC_MIN+2 == port_buf[i])
					sprintf(prt_str, "ge12"); //ge2 port
				else if(IGMP_GE_LOGIC_MIN+3 == port_buf[i])
					sprintf(prt_str, "ge13"); //ge3 port
				else if(IGMP_XGE_LOGIC_MIN == port_buf[i])
					sprintf(prt_str, "xe0"); //xge1 port
				else if(IGMP_XGE_LOGIC_MAX == port_buf[i])
					sprintf(prt_str, "xe1"); //xge2 port
				else
					continue;
			#endif	//ended



            //判断端口状态，link up才转发
            phy_port_id = if_panel_to_sw(port_buf[i]);            
            bcm_port_link_status_get(0, phy_port_id, &link);
            if(PORT_STATUS_LINK_UP != link)
                continue;
            if(oltport_is_member(port_buf[i],g_switch_data.vlan.vlan_tab[vlan_id-1].tagged_pbmp)){
                if(oltport_is_member(port_buf[i],g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp)){
                    port_flag = FALSE;
                }else{
                    port_flag = TRUE;
                }
            }else{    
                print_err("phy_port_id=%d",phy_port_id);
                print_err("port_flag = %d",port_flag);
                print_err("==>Error, Port is not configured in the vlan.");
                return FALSE;
            }

            memset(sh_cmd,0x00,sizeof(sh_cmd));
            if(64 >(igmp_data_len   - vlan_num*4)){
                if (port_flag == FALSE){
                    //untag
                     sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=%s UntagBitMap=%s DATA=%s Length=%d VLantag=%d", prt_str, prt_str,  data_str, send_len, vlan_id);
                }
                else{
                    //tag
                    sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=%s UntagBitMap=none DATA=%s Length=%d VLantag=%d", prt_str, data_str, send_len, vlan_id);
                }
            }else{
                if (port_flag == FALSE){
                    //untag
                     sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=%s UntagBitMap=%s DATA=%s Length=%d VLantag=%d",prt_str , prt_str, data_str, igmp_data_len - vlan_num*4, vlan_id);
                }
                else{
                    //tag
                    sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=%s UntagBitMap=none DATA=%s Length=%d VLantag=%d",  prt_str, data_str, igmp_data_len - vlan_num*4, vlan_id);
                }
             
            }

            #ifdef IGMP_MLD_DEBUG
            print_debug("port_buf[%d] = %d",i,port_buf[i]);
            print_debug("cmd = %s",sh_cmd);
            #endif

            rv = sh_process_command(0, sh_cmd);
            if(RT_OK != rv){
                print_warn("error, rv=%d", rv);
            }
        }    
    }else{

        //dowm
        
        //print_debug("igmp_vlan_p->igmp_up_port=0x%x\n", igmp_vlan_p->igmp_up_port);

        //check pon port
        for(port=IGMP_PON_MIN,i=0; port<=IGMP_PON_MAX; port++,i++){
            if(0x01==((igmp_vlan_p->igmp_up_port>>(port-1))&0x01))
            {  
                pon_port[i] = port;
                port_count++;
                #ifdef IGMP_MLD_DEBUG     
                print_debug("pon_port[%d] = %d",i,pon_port[i]);
                #endif
            }
        }

        memcpy(data2pon,igmp_data,igmp_data_len);
        p = data2pon;
        len2pon = igmp_data_len - 4;
        
        if (port_flag == FALSE){
             rv = igmp_untag_pkt_delete_vlan(data2pon,&len2pon);
            if(TRUE!=rv){
                print_err("==>Error, IGMP untag pkt delete vlan fail.");
                return FALSE;
            }
        }
        
        for(t=0; t<len2pon+4; t++)
        {
            if(12==t){
                sprintf(tmp_str, "%02x", IGMP_PON_OTAG_DIRECT_TPID>>8);
                strcat(data_str, tmp_str);
            }else if(13==t){
                sprintf(tmp_str, "%02x",(IGMP_PON_OTAG_DIRECT_TPID&0x00ff));
                strcat(data_str, tmp_str);
            }else if(14==t){
                sprintf(tmp_str, "%02x", IGMP_PON_OTAG_DIRECT_VLAN>>8);
                strcat(data_str, tmp_str);
            }else if(15==t){
                sprintf(tmp_str, "%02x", (IGMP_PON_OTAG_DIRECT_VLAN&0x00ff));
                strcat(data_str, tmp_str);
            }
            else{
                sprintf(tmp_str, "%02x", *p);    
                strcat(data_str, tmp_str);
                p++;
            }
        }
        
        len2pon = len2pon +4; //for add gem len
        send_len = len2pon;
        if(len2pon<64){
            for(t=0;t<(64-len2pon);t++){
                sprintf(tmp_str, "%02x", 0x00);    
                strcat(data_str, tmp_str);
            }
            send_len = 64;
        }

        for(i=0;i<IGMP_PON_MAX;i++){
            if( 0 == pon_port[i] )
                continue;
            memset(prt_str, 0x00, sizeof(prt_str));
            
            if(1 == pon_port[i])
                sprintf(prt_str, "ge0"); //pon1 port
            else if(2 == pon_port[i])
                sprintf(prt_str, "ge1"); //pon2 port
            else if(3 == pon_port[i])
                sprintf(prt_str, "ge2"); //pon3 port
            else if(4 == pon_port[i])
                sprintf(prt_str, "ge3"); //pon4 port
            else if(5 == pon_port[i])
                sprintf(prt_str, "ge4"); //pon5 port
            else if(6 == pon_port[i])
                sprintf(prt_str, "ge5"); //pon6 port
            else if(7 == pon_port[i])
                sprintf(prt_str, "ge6"); //pon7 port
            else if(8 == pon_port[i])
                sprintf(prt_str, "ge7"); //pon8 port
            else if(9 == pon_port[i])
                sprintf(prt_str, "ge8"); //pon9 port
            else if(10 == pon_port[i])
                sprintf(prt_str, "ge14"); //pon10 port
            else if(11 == pon_port[i])
                sprintf(prt_str, "ge15"); //pon11 port
            else if(12 == pon_port[i])
                sprintf(prt_str, "ge16"); //pon12 port
            else if(13 == pon_port[i])
                sprintf(prt_str, "ge9"); //pon13 port
            else if(14 == pon_port[i])
                sprintf(prt_str, "ge17"); //pon14 port
            else if(15 == pon_port[i])
                sprintf(prt_str, "ge18"); //pon15 port
            else if(16 == pon_port[i])
                sprintf(prt_str, "ge19"); //pon16 port

            //判断端口状态，link up才转发
            phy_port_id = if_panel_to_sw(pon_port[i]);            
            bcm_port_link_status_get(0, phy_port_id, &link);
            #ifdef IGMP_MLD_DEBUG
            print_debug("pon_port[%d] =%d,  phy_port_id = %d",i,pon_port[i] ,phy_port_id);
            print_debug("link = %d",link);
            #endif
            if(PORT_STATUS_LINK_UP != link)
                continue;

            #if 0
            if(!((v_port & (port_temp<<phy_port_id)) || (untag_port & (port_temp<<phy_port_id)))){
                print_err("v_port=%x, untag_port=%x,phy_port_id=%d,port_temp=%lld"
                            ,v_port,untag_port,phy_port_id,port_temp);
                print_err("==>Error, Port is not configured in the vlan.");
                return FALSE;
            }
            //#else
            if(oltport_is_member(pon_port[i],g_switch_data.vlan.vlan_tab[vlan_id-1].tagged_pbmp)){
                if(oltport_is_member(pon_port[i],g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp)){
                    port_flag = FALSE;
                }else{
                    port_flag = TRUE;
                }
            }else{      
            
                print_err("phy_port_id=%d",phy_port_id);
                print_err("port_flag = %d",port_flag);
                print_err("==>Error, Port is not configured in the vlan.");
                return FALSE;
            }
            #endif

            memset(sh_cmd,0x00,sizeof(sh_cmd));
            sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=%s UntagBitMap=none DATA=%s Length=%d VLantag=%d", prt_str, data_str, send_len, vlan_id);

            /*
            sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=%s DATA=%s Length=%d VLantag=%d"
                , prt_str, data_str, igmp_data_len, vlan_id);
            */
            #ifdef IGMP_MLD_DEBUG
            print_debug("prt_str = %s",prt_str);
            print_debug("cmd = %s",sh_cmd);
            #endif
            
            rv = sh_process_command(0, sh_cmd);
            if(RT_OK != rv){    
                print_err("Error : rv=%d", rv);               
            }      
        }   
    }
    /*ended by YCM @20190408*/


    return rv;
}

int ts_proxy_send_data(unsigned char *igmp_data, unsigned int igmp_data_len, 
        unsigned short vlan_id, unsigned int igmp_from)
{
    int rv =0, i, j, t;
    char sh_cmd[IGMP_SH_CMD_SIZE_MAX]={0}, data_str[IGMP_SND_DATA_SIZE_MAX]={0}, tmp_str[16]={0}, prt_str[64]={0};
    char data_temp[MAX_IGMP_DATA_SIZE] = {0};
    unsigned char *p = NULL ,*temp = NULL;
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    unsigned int index = 0, vlan_num = 0 , send_len = 0;
    unsigned short port = 0 ,port_count = 0; 
    unsigned short port_buf[IGMP_GE_PORT_MAX+IGMP_XGE_PORT_MAX] = {0}; 
    unsigned long  cksum = 0;
    u32_t phy_port_id = 0, link = 0;
    
    #if 0   //Cancel by sammy@2019/3/21
    //Add by sammy@2019/1/8
    uint64 v_port = 0;          //vlan all port 
    uint64 untag_port = 0;      //vlan untag port 
    uint64 port_temp = 0x01;
    #endif
    int   port_flag = -1;    //TRUE IS TAG/FALSE IS UNTAG
    
    if(igmp_data_len>IGMP_SND_DATA_SIZE_MAX || !igmp_data){
        return ERR_PARAMETER;
    }

    if(!ts_igmp_vlan_id_configure_done(vlan_id, &index)){
        print_err("Error : Send packet fail,the mcast vlan(%d) is not configuration!",vlan_id);
        return -1;
    }

    igmp_vlan_p = g_igmp_vlan_config[index];
    /*
    //Add by sammy@2019/1/8
    rv =  ts_get_portpm_by_vid(vlan_id,&v_port,&untag_port);
    if(IPC_OK != rv){
        print_err("Error, Get port tag flag fail(rv=%d).", rv);
        return FALSE;
    }
    */
    #ifdef IGMP_MLD_DEBUG
    print_debug("index=%d igmp_vlan_p->igmp_up_port=0x%x\n", index, igmp_vlan_p->igmp_up_port);
    ts_igmp_dump_packet(LOG_DEBUG, (uint8*)igmp_data, igmp_data_len);
    print_debug("igmp_data_len = %d",igmp_data_len);
    #endif
    
    /*modified by YCM @20190408 for bcm.user crash*/
    memset(tmp_str,0x00,sizeof(tmp_str));
    memset(data_str,0x00,sizeof(data_str));
    
    if((ZON_IGMP_FROM_UP) != ((igmp_from>>24)&0xff)){ 
        
        //剥离数据包中的vlan
        p = igmp_data;
        temp = igmp_data + 1;
        for(i=0, j=0; i<igmp_data_len; i++)
        {
            if( ((PON_US_OTAG_DIRECT_TPID>>8) == *p &&  (PON_US_OTAG_DIRECT_TPID&0x00ff)  == *temp) ){ 
                vlan_num++;
                p +=4;
                temp +=4;
                i +=3;
                continue;
            }
            sprintf(tmp_str, "%02x", *p);
            strcat(data_str, tmp_str);
            data_temp[j] = *p;
            j++;
            p++;
            temp++;
        }
  
        //check ge
        for(port=IGMP_GE_LOGIC_MIN,i=0; port<=IGMP_XGE_LOGIC_MAX; port++,i++){
            if(0x01==((igmp_vlan_p->igmp_up_port>>(port-1))&0x01))
            {    
                port_buf[i] = port;
                port_count++;
                #ifdef IGMP_MLD_DEBUG     
                print_debug("port_buf[%d] = %d",i,port_buf[i]);
                #endif
            }
        }
        
        #ifdef IGMP_MLD_DEBUG
        print_debug("port_count = %d\n",port_count);
        #endif

        if(64 >(igmp_data_len   - vlan_num*4)){
            send_len = 64;
            p = data_str + (igmp_data_len   - vlan_num*4);
            for(t=0; t< 64 - (igmp_data_len   - vlan_num*4); t++)
            {
                strcat(data_str, "00");
                p++;
            }
        }else{
            send_len = igmp_data_len - vlan_num*4;
        }
        
        for(i=0;i<IGMP_GE_PORT_MAX+IGMP_XGE_PORT_MAX;i++){
            if(0 == port_buf[i])
                continue;
            memset(prt_str, 0x00, sizeof(prt_str));

			#ifdef GPON_16_SUPPORT		//modified by YCM @20190325
	            if(IGMP_GE_LOGIC_MIN == port_buf[i])
	                sprintf(prt_str, "ge10"); //ge1 port
	            else if(IGMP_GE_LOGIC_MIN+1 == port_buf[i])
	                sprintf(prt_str, "ge11"); //ge2 port
	            else if(IGMP_GE_LOGIC_MIN+2 == port_buf[i])
	                sprintf(prt_str, "ge12"); //ge2 port
	            else if(IGMP_GE_LOGIC_MIN+3 == port_buf[i])
	                sprintf(prt_str, "ge13"); //ge3 port
	            else if(IGMP_XGE_LOGIC_MIN == port_buf[i])
	                sprintf(prt_str, "xe0"); //xge1 port
	            else if(IGMP_XGE_LOGIC_MAX == port_buf[i])
	                sprintf(prt_str, "xe1"); //xge2 port
	        #elif defined(GPON_8_SUPPORT || PON_4_SUPPORT)	//8pon
				if(IGMP_GE_LOGIC_MIN == port_buf[i])
					sprintf(prt_str, "ge8"); //ge1 port
				else if(IGMP_GE_LOGIC_MIN+1 == port_buf[i])
					sprintf(prt_str, "ge9"); //ge2 port
				else if(IGMP_GE_LOGIC_MIN+2 == port_buf[i])
					sprintf(prt_str, "ge10"); //ge2 port
				else if(IGMP_GE_LOGIC_MIN+3 == port_buf[i])
					sprintf(prt_str, "ge11"); //ge3 port
				else if(IGMP_XGE_LOGIC_MIN == port_buf[i])
					sprintf(prt_str, "xe0"); //xge1 port
				else if(IGMP_XGE_LOGIC_MAX == port_buf[i])
					sprintf(prt_str, "xe1"); //xge2 port
			#else
				if(IGMP_GE_LOGIC_MIN == port_buf[i])
					sprintf(prt_str, "ge10"); //ge1 port
				else if(IGMP_GE_LOGIC_MIN+1 == port_buf[i])
					sprintf(prt_str, "ge11"); //ge2 port
				else if(IGMP_GE_LOGIC_MIN+2 == port_buf[i])
					sprintf(prt_str, "ge12"); //ge2 port
				else if(IGMP_GE_LOGIC_MIN+3 == port_buf[i])
					sprintf(prt_str, "ge13"); //ge3 port
				else if(IGMP_XGE_LOGIC_MIN == port_buf[i])
					sprintf(prt_str, "xe0"); //xge1 port
				else if(IGMP_XGE_LOGIC_MAX == port_buf[i])
					sprintf(prt_str, "xe1"); //xge2 port
			#endif	//ended

            //判断端口状态，link up才转发
            phy_port_id = if_panel_to_sw(port_buf[i]);            
            bcm_port_link_status_get(0, phy_port_id, &link);
            if(PORT_STATUS_LINK_UP != link)
                continue;
            #if 0
            if(!((v_port & (port_temp<<phy_port_id)) || (untag_port & (port_temp<<phy_port_id)))){
                print_err("==>Error, Port is not configured in the vlan.");
                return FALSE;
            }
            #endif
            
            if(oltport_is_member(port_buf[i],g_switch_data.vlan.vlan_tab[vlan_id-1].tagged_pbmp)){
                if(oltport_is_member(port_buf[i],g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp)){
                    port_flag = FALSE;
                }else{
                    port_flag = TRUE;
                }
            }else{    
                print_err("phy_port_id=%d",phy_port_id);
                print_err("port_flag = %d",port_flag);
                print_err("==>Error, Port is not configured in the vlan.");
                return FALSE;
            }

            memset(sh_cmd,0x00,sizeof(sh_cmd));
            if(64 >(igmp_data_len   - vlan_num*4)){
                if (port_flag == FALSE){
                    //untag
                     sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=%s UntagBitMap=%s DATA=%s Length=%d VLantag=%d", prt_str, prt_str, data_str, send_len, vlan_id);
                }
                else{
                    //tag
                    sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=%s UntagBitMap=none DATA=%s Length=%d VLantag=%d", prt_str, data_str, send_len, vlan_id);
                }
                
            }else{
                if (port_flag == FALSE){
                    //untag
                     sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=%s UntagBitMap=%s DATA=%s Length=%d VLantag=%d", prt_str, prt_str, data_str, send_len, vlan_id);
                }
                else{
                    //tag
                    sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=%s UntagBitMap=none DATA=%s Length=%d VLantag=%d",  prt_str, data_str, send_len, vlan_id);
                }
            }

            #ifdef IGMP_MLD_DEBUG
            print_debug("send_len = %d",send_len);
            print_debug("port_buf[%d] = %d",i,port_buf[i]);
            print_debug("cmd = %s",sh_cmd);
            #endif

            rv = sh_process_command(0, sh_cmd);
            if(RT_OK != rv){
                print_err("error, rv=%d", rv);
            }
        }    
    }else{

        p = igmp_data;
        for(i=0; i<igmp_data_len; i++)
        {
            sprintf(tmp_str, "%02x", *p);
            strcat(data_str, tmp_str);
            p++;
        }

        /*此处若是上联GE/XGE口来的查询，则向该端口发送响应的报告报文*/
        memset(prt_str, 0x00, sizeof(prt_str));
        phy_port_id = (igmp_from>>16) &0x00ff;
        port = if_sw_to_panel(phy_port_id); 

		#ifdef GPON_16_SUPPORT		//modified by YCM @20190325
	        if(IGMP_GE_LOGIC_MIN == port)
	            sprintf(prt_str, "ge10"); //ge1 port
	        else if(IGMP_GE_LOGIC_MIN+1 == port)
	            sprintf(prt_str, "ge11"); //ge2 port
	        else if(IGMP_GE_LOGIC_MIN+2 == port)
	            sprintf(prt_str, "ge12"); //ge2 port
	        else if(IGMP_GE_LOGIC_MIN+3 == port)
	            sprintf(prt_str, "ge13"); //ge3 port
	        else if(IGMP_XGE_LOGIC_MIN == port)
	                sprintf(prt_str, "xe0"); //xge1 port
	        else if(IGMP_XGE_LOGIC_MAX == port)
	            sprintf(prt_str, "xe1"); //xge2 port
		#elif defined(GPON_8_SUPPORT || PON_4_SUPPORT)	//8pon
	        if(IGMP_GE_LOGIC_MIN == port)
	            sprintf(prt_str, "ge8"); //ge1 port
	        else if(IGMP_GE_LOGIC_MIN+1 == port)
	            sprintf(prt_str, "ge9"); //ge2 port
	        else if(IGMP_GE_LOGIC_MIN+2 == port)
	            sprintf(prt_str, "ge10"); //ge2 port
	        else if(IGMP_GE_LOGIC_MIN+3 == port)
	            sprintf(prt_str, "ge11"); //ge3 port
	        else if(IGMP_XGE_LOGIC_MIN == port)
	                sprintf(prt_str, "xe0"); //xge1 port
	        else if(IGMP_XGE_LOGIC_MAX == port)
	            sprintf(prt_str, "xe1"); //xge2 port
		#else
	        if(IGMP_GE_LOGIC_MIN == port)
	            sprintf(prt_str, "ge10"); //ge1 port
	        else if(IGMP_GE_LOGIC_MIN+1 == port)
	            sprintf(prt_str, "ge11"); //ge2 port
	        else if(IGMP_GE_LOGIC_MIN+2 == port)
	            sprintf(prt_str, "ge12"); //ge2 port
	        else if(IGMP_GE_LOGIC_MIN+3 == port)
	            sprintf(prt_str, "ge13"); //ge3 port
	        else if(IGMP_XGE_LOGIC_MIN == port)
	                sprintf(prt_str, "xe0"); //xge1 port
	        else if(IGMP_XGE_LOGIC_MAX == port)
	            sprintf(prt_str, "xe1"); //xge2 port
		#endif	//ended

        //判断端口状态，link up才转发          
        bcm_port_link_status_get(0, phy_port_id, &link);
        if(PORT_STATUS_LINK_UP != link)
            return rv;
        #if 0
        if(!((v_port & (port_temp<<phy_port_id)) || (untag_port & (port_temp<<phy_port_id)))){
            print_err("==>Error, Port is not configured in the vlan.");
            return FALSE;
        }
        #endif
        if(oltport_is_member(port,g_switch_data.vlan.vlan_tab[vlan_id-1].tagged_pbmp)){
            if(oltport_is_member(port,g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp)){
                port_flag = FALSE;
            }else{
                port_flag = TRUE;
            }
        }else{    
            print_err("phy_port_id=%d",phy_port_id);
            print_err("port_flag = %d",port_flag);
            print_err("==>Error, Port is not configured in the vlan.");
            return FALSE;
        }

        memset(sh_cmd,0x00,sizeof(sh_cmd));
        if(64 >igmp_data_len ){
            send_len = 64;
            p = data_str + igmp_data_len;
            for(i=0; i< (4-igmp_data_len); i++)
            {
                strcat(data_str, "00");
                p++;
            }
            sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=%s  UntagBitMap=%s DATA=%s Length=%d VLantag=%d"
                , prt_str, prt_str, data_str, send_len, vlan_id);
        }else{
            send_len = igmp_data_len;
            sprintf(sh_cmd, "tx 1 TXUnit=0  Untagged=no PortBitMap=%s  UntagBitMap=none DATA=%s Length=%d VLantag=%d"
                , prt_str, data_str, send_len, vlan_id);
        }
        
        #ifdef IGMP_MLD_DEBUG
        print_debug("cmd = %s",sh_cmd);
        #endif
        
        rv = sh_process_command(0, sh_cmd);
        if(RT_OK != rv){    
            print_err("Error : rv=%d", rv);               
        }      
            
    }
    /*ended by YCM @20190408*/

    return rv;
}

int ts_proxy_send_query_data(unsigned char *igmp_data, unsigned int igmp_data_len, 
        unsigned short vlan_id, unsigned int igmp_from)
{
    int rv =0, i, j, t;
    char sh_cmd[IGMP_SH_CMD_SIZE_MAX]={0}, data_str[IGMP_SND_DATA_SIZE_MAX]={0}, tmp_str[16]={0}, prt_str[64]={0};
    unsigned char *p = NULL ;
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    unsigned int index = 0, send_len = 0;
    unsigned short port = 0 ,port_count = 0; 
    u32_t phy_port_id = 0, link = 0;
    unsigned short pon_port[IGMP_PON_MAX] = {0};

     //Add by sammy@2019/1/10
    uint64 v_port = 0;          //vlan all port 
    uint64 untag_port = 0;      //vlan untag port 
    uint64 port_temp = 0x01;
    uint8 data2pon[MAX_IGMP_DATA_SIZE] = {0};
    uint32 len2pon = 0;
    
    int   port_flag = -1;    //TRUE IS TAG/FALSE IS UNTAG
    
    if(igmp_data_len>IGMP_SND_DATA_SIZE_MAX || !igmp_data){
        return ERR_PARAMETER;
    }

    if(!ts_igmp_vlan_id_configure_done(vlan_id, &index)){
        print_err("Error : Send packet fail,the mcast vlan(%d) is not configuration!",vlan_id);
        return -1;
    }

    igmp_vlan_p = g_igmp_vlan_config[index];
    
    
#ifdef IGMP_MLD_DEBUG
    print_debug("index=%d igmp_vlan_p->igmp_up_port=0x%x\n", index, igmp_vlan_p->igmp_up_port);
    ts_igmp_dump_packet(LOG_DEBUG, (uint8*)igmp_data, igmp_data_len);
    print_debug("igmp_data_len = %d",igmp_data_len);
#endif

    /*
    //Add by sammy@2019/1/10
    rv =  ts_get_portpm_by_vid(vlan_id,&v_port,&untag_port);
    if(IPC_OK != rv){
       print_err("Error, Get port tag flag fail(rv=%d).", rv);
       return FALSE;
    }
    */

    /*modified by YCM @20190408 for bcm.user crash*/
    memset(data2pon,0x00,sizeof(data2pon));
    memset(tmp_str,0x00,sizeof(tmp_str));
    memset(data_str,0x00,sizeof(data_str));

    if((ZON_IGMP_FROM_UP) == ((igmp_from>>24)&0xff)){

        //dowm
        
        //check pon port
        for(port=IGMP_PON_MIN,i=0; port<=IGMP_PON_MAX; port++,i++){
            if(0x01==((igmp_vlan_p->igmp_up_port>>(port-1))&0x01))
            {  
                pon_port[i] = port;
                port_count++;
                #ifdef IGMP_MLD_DEBUG     
                print_debug("pon_port[%d] = %d",i,pon_port[i]);
                #endif
            }
        }

        memcpy(data2pon,igmp_data,igmp_data_len);
        p = data2pon;
        len2pon = igmp_data_len;
        
        if (port_flag == FALSE){
             rv = igmp_untag_pkt_delete_vlan(data2pon,&len2pon);
            if(TRUE!=rv){
                print_err("==>Error, IGMP untag pkt delete vlan fail.");
                return FALSE;
            }
        }
        
        for(t=0; t<len2pon+4; t++)
        {
            if(12==t){
                sprintf(tmp_str, "%02x", IGMP_PON_OTAG_DIRECT_TPID>>8);
                strcat(data_str, tmp_str);
            }else if(13==t){
                sprintf(tmp_str, "%02x",(IGMP_PON_OTAG_DIRECT_TPID&0x00ff));
                strcat(data_str, tmp_str);
            }else if(14==t){
                sprintf(tmp_str, "%02x", IGMP_PON_OTAG_DIRECT_VLAN>>8);
                strcat(data_str, tmp_str);
            }else if(15==t){
                sprintf(tmp_str, "%02x", (IGMP_PON_OTAG_DIRECT_VLAN&0x00ff));
                strcat(data_str, tmp_str);
            }
            else{
                sprintf(tmp_str, "%02x", *p);    
                strcat(data_str, tmp_str);
                p++;
            }
        }
        
        len2pon = len2pon +4; //for add gem len
        send_len = len2pon;
        if(len2pon<64){
            for(t=0;t<(64-len2pon);t++){
                sprintf(tmp_str, "%02x", 0x00);    
                strcat(data_str, tmp_str);
            }
            send_len = 64;
        }

        for(i=0;i<IGMP_PON_MAX;i++){
            if( 0 == pon_port[i] )
                continue;
            memset(prt_str, 0x00, sizeof(prt_str));
            
            if(1 == pon_port[i])
                sprintf(prt_str, "ge0"); //pon1 port
            else if(2 == pon_port[i])
                sprintf(prt_str, "ge1"); //pon2 port
            else if(3 == pon_port[i])
                sprintf(prt_str, "ge2"); //pon3 port
            else if(4 == pon_port[i])
                sprintf(prt_str, "ge3"); //pon4 port
            else if(5 == pon_port[i])
                sprintf(prt_str, "ge4"); //pon5 port
            else if(6 == pon_port[i])
                sprintf(prt_str, "ge5"); //pon6 port
            else if(7 == pon_port[i])
                sprintf(prt_str, "ge6"); //pon7 port
            else if(8 == pon_port[i])
                sprintf(prt_str, "ge7"); //pon8 port
            else if(9 == pon_port[i])
                sprintf(prt_str, "ge8"); //pon9 port
            else if(10 == pon_port[i])
                sprintf(prt_str, "ge14"); //pon10 port
            else if(11 == pon_port[i])
                sprintf(prt_str, "ge15"); //pon11 port
            else if(12 == pon_port[i])
                sprintf(prt_str, "ge16"); //pon12 port
            else if(13 == pon_port[i])
                sprintf(prt_str, "ge9"); //pon13 port
            else if(14 == pon_port[i])
                sprintf(prt_str, "ge17"); //pon14 port
            else if(15 == pon_port[i])
                sprintf(prt_str, "ge18"); //pon15 port
            else if(16 == pon_port[i])
                sprintf(prt_str, "ge19"); //pon16 port

            //判断端口状态，link up才转发
            phy_port_id = if_panel_to_sw(pon_port[i]);            
            bcm_port_link_status_get(0, phy_port_id, &link);
            #ifdef IGMP_MLD_DEBUG
            print_debug("pon_port[%d] =%d,  phy_port_id = %d",i,pon_port[i] ,phy_port_id);
            print_debug("link = %d",link);
            #endif
            if(PORT_STATUS_LINK_UP != link)
                continue;
            
            #if 0    
            if(!((v_port & (port_temp<<phy_port_id)) || (untag_port & (port_temp<<phy_port_id)))){
                print_err("==>Error, Port is not configured in the vlan.");
                return FALSE;
            }
            //#else
            if(oltport_is_member(pon_port[i],g_switch_data.vlan.vlan_tab[vlan_id-1].tagged_pbmp)){
                print_err("phy_port_id=%d",phy_port_id);
                if(oltport_is_member(pon_port[i],g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp)){
                    
                    print_err("phy_port_id=%d",phy_port_id);
                    port_flag = FALSE;
                }else{
                    
                    print_err("phy_port_id=%d",phy_port_id);
                    port_flag = TRUE;
                }
            }else{      
            
                print_err("phy_port_id=%d",phy_port_id);
                print_err("port_flag = %d",port_flag);
                print_err("==>Error, Port is not configured in the vlan.");
                return FALSE;
            }
            #endif

            memset(sh_cmd,0x00,sizeof(sh_cmd));
            sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=%s UntagBitMap=none DATA=%s Length=%d VLantag=%d"
                , prt_str, data_str, send_len, vlan_id);
            
            #ifdef IGMP_MLD_DEBUG
            print_debug("prt_str = %s",prt_str);
            print_debug("cmd = %s",sh_cmd);
            #endif
            
            rv = sh_process_command(0, sh_cmd);
            if(RT_OK != rv){    
                print_err("Error : rv=%d", rv);               
            }      
        }   
    }
    /*ended by YCM @20190408*/

    return rv;
}

#else
int igmp_sw_snooping_send_packet(unsigned char *igmp_data, unsigned int igmp_data_len, unsigned short vlan_id, unsigned int igmp_from)
{
    int rv = 0;
    char data_buf[2048] = {0};
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    unsigned int index;
    int port_id;
    int phy_port_id;
    UINT16 eth_type = 0;
    int send_data_len = 0;
    int link = 0;
    UINT16 send_vlanId = 0;
    
    if(!igmp_data){
        print_warn("==>[Error] igmp_data = NULL!");
        return ERR_POINTER_NULL;
    }
    if(igmp_data_len > sizeof(data_buf)){
        print_warn("==>[Error] igmp_data_len = %d, more than %d!", igmp_data_len, sizeof(data_buf));
        return ERR_PARAMETER;
    }
    if(!ts_igmp_vlan_id_configure_done(vlan_id, &index)){
        print_warn("==>[Error] mcast vlan(%d) is not configuration!",vlan_id);
        return ERR_EXIT;
    }
    igmp_vlan_p = g_igmp_vlan_config[index];

    #ifdef IGMP_MLD_DEBUG
    printf("======================== before start\r\n");
    print_warn("index=%d igmp_vlan_p->igmp_up_port=0x%x\n", index, igmp_vlan_p->igmp_up_port);
    print_warn("==> igmp_data_len = %d",igmp_data_len);
    ts_igmp_dump_packet(LOG_DEBUG, (uint8*)igmp_data, igmp_data_len);
    printf("======================== before end\r\n");
    #endif

    memset(data_buf, 0x0, sizeof(data_buf));

    if((ZON_IGMP_FROM_UP) != ((igmp_from>>24)&0xff))
    {
        sw_core_pkt_remove_pon_vlan(igmp_data, igmp_data_len, data_buf, sizeof(data_buf), &send_data_len);
        if(send_data_len < 64){
           send_data_len = 64;
        }

        #ifdef IGMP_MLD_DEBUG
        printf("======> UP Stream\r\n");
        printf("======================== after start\r\n");
        print_warn("==> send_data_len = %d",send_data_len);
        ts_igmp_dump_packet(LOG_DEBUG, (uint8*)data_buf, send_data_len);
        printf("======================== after end\r\n");
        #endif

        for(port_id = IGMP_GE_LOGIC_MIN; port_id <= IGMP_XGE_LOGIC_MAX; port_id++){
            if(!((igmp_vlan_p->igmp_up_port >> (port_id-1)) & 0x01))
                continue;
            if(oltport_is_member(port_id, g_switch_data.vlan.vlan_tab[vlan_id-1].tagged_pbmp)){
                if(oltport_is_member(port_id, g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp)){
                    send_vlanId = 0;
                }else{
                    #if 1   //cross vlan
                    send_vlanId = vlan_id;
                    #else
                    send_vlanId = 4096;
                    #endif
                }
            }else{
                continue;
            }

            phy_port_id = if_panel_to_sw(port_id);          
            rv = bcm_port_link_status_get(0, phy_port_id, &link);
            if(0 == rv){
                if(PORT_STATUS_LINK_UP != link)
                    continue;
            }
            else{
                print_warn("==>[Error] link_status_get fail, phy_port_id = %d, rv = %d!", phy_port_id, rv);
            }

            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==>1111 phy_port_id = %d, send_data_len = %d, send_vlanId = %d", phy_port_id, send_data_len, send_vlanId);
            
            rv = sw_core_bcm_tx_api(phy_port_id, data_buf, send_data_len, send_vlanId, 0, 0, 0);
            if(rv != 0){
                print_warn("==> phy_port_id = %d, send_data_len = %d, vlan_id = %d, rv = %d!", phy_port_id, send_data_len, vlan_id, rv);
            }
            else
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> Send to GE/XGE port(phy_port_id=%d) OK!", phy_port_id);
        }
        
    }
    else{
        sw_core_pkt_add_pon_vlan(igmp_data, igmp_data_len, data_buf, sizeof(data_buf), &send_data_len);
        if(send_data_len < 64){
           send_data_len = 64;
        }

        #ifdef IGMP_MLD_DEBUG
        printf("======> Down Stream\r\n");
        printf("======================== after start\r\n");
        print_warn("==> send_data_len = %d",send_data_len);
        ts_igmp_dump_packet(LOG_DEBUG, (uint8*)data_buf, send_data_len);
        printf("======================== after end\r\n");
        #endif

        for(port_id = IGMP_PON_MIN; port_id <= IGMP_PON_MAX; port_id++){
            if(!((igmp_vlan_p->igmp_up_port >> (port_id-1)) & 0x01))
                continue;
            
            phy_port_id = if_panel_to_sw(port_id);

            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==>2222 phy_port_id = %d, send_data_len = %d", phy_port_id, send_data_len);
            
            rv = sw_core_bcm_tx_api(phy_port_id, data_buf, send_data_len, 4096, 0, 0, 0);
            if(rv != 0){
                print_warn("==> phy_port_id = %d, send_data_len = %d, vlan_id = %d, rv = %d!", phy_port_id, send_data_len, vlan_id, rv);
            }
            else
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> Send to PON port(phy_port_id=%d) OK!", phy_port_id);
        }

    }

    return 0;
}

int ts_proxy_send_data(unsigned char *igmp_data, unsigned int igmp_data_len, 
        unsigned short vlan_id, unsigned int igmp_from)
{
    int rv = 0;
    char data_buf[2048] = {0};
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    unsigned int index;
    int port_id;
    int phy_port_id;
    UINT16 eth_type = 0;
    int send_data_len = 0;
    int link = 0;
    UINT16 send_vlanId = 0;
    
    if(!igmp_data){
        print_warn("==>[Error] igmp_data = NULL!");
        return ERR_POINTER_NULL;
    }
    if(igmp_data_len > sizeof(data_buf)){
        print_warn("==>[Error] igmp_data_len = %d, more than %d!", igmp_data_len, sizeof(data_buf));
        return ERR_PARAMETER;
    }
    if(!ts_igmp_vlan_id_configure_done(vlan_id, &index)){
        print_warn("==>[Error] mcast vlan(%d) is not configuration!",vlan_id);
        return ERR_EXIT;
    }
    igmp_vlan_p = g_igmp_vlan_config[index];

    #ifdef IGMP_MLD_DEBUG
    printf("======================== before start\r\n");
    print_warn("index=%d igmp_vlan_p->igmp_up_port=0x%x\n", index, igmp_vlan_p->igmp_up_port);
    print_warn("==> igmp_data_len = %d",igmp_data_len);
    ts_igmp_dump_packet(LOG_DEBUG, (uint8*)igmp_data, igmp_data_len);
    printf("======================== before end\r\n");
    #endif
    
    memset(data_buf, 0x0, sizeof(data_buf));

    if((ZON_IGMP_FROM_UP) != ((igmp_from>>24)&0xff))
    { 
        sw_core_pkt_remove_pon_vlan(igmp_data, igmp_data_len, data_buf, sizeof(data_buf), &send_data_len);
        if(send_data_len < 64){
           send_data_len = 64;
        }

        #ifdef IGMP_MLD_DEBUG
        printf("======> UP Stream\r\n");
        printf("======================== after start\r\n");
        print_warn("==> send_data_len = %d",send_data_len);
        ts_igmp_dump_packet(LOG_DEBUG, (uint8*)data_buf, send_data_len);
        printf("======================== after end\r\n");
        #endif
        
        for(port_id = IGMP_GE_LOGIC_MIN; port_id <= IGMP_XGE_LOGIC_MAX; port_id++){
            if(!((igmp_vlan_p->igmp_up_port >> (port_id-1)) & 0x01))
                continue;
            if(oltport_is_member(port_id, g_switch_data.vlan.vlan_tab[vlan_id-1].tagged_pbmp)){
                if(oltport_is_member(port_id, g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp)){
                    send_vlanId = 0;
                }else{
                    #if 1   //cross vlan
                    send_vlanId = vlan_id;
                    #else
                    send_vlanId = 4096;
                    #endif
                }
            }else{
                continue;
            }
        
            phy_port_id = if_panel_to_sw(port_id);          
            rv = bcm_port_link_status_get(0, phy_port_id, &link);
            if(0 == rv){
                if(PORT_STATUS_LINK_UP != link)
                    continue;
            }
            else{
                print_warn("==>[Error] link_status_get fail, phy_port_id = %d, rv = %d!", phy_port_id, rv);
            }

            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==>3333 phy_port_id = %d, send_data_len = %d, send_vlanId = %d", phy_port_id, send_data_len, send_vlanId);
            
            rv = sw_core_bcm_tx_api(phy_port_id, data_buf, send_data_len, send_vlanId, 0, 0, 0);
            if(rv != 0){
                print_warn("==> phy_port_id = %d, send_data_len = %d, vlan_id = %d, rv = %d!", phy_port_id, send_data_len, vlan_id, rv);
            }
            else
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> Send to GE/XGE port(phy_port_id=%d) OK!", phy_port_id);

        }

    }
    else{

        #ifdef IGMP_MLD_DEBUG
        printf("======> Down Stream\r\n");
        printf("======================== before start\r\n");
        print_warn("==> igmp_data_len = %d",igmp_data_len);
        ts_igmp_dump_packet(LOG_DEBUG, (uint8*)igmp_data, igmp_data_len);
        printf("======================== before end\r\n");
        #endif
        
        send_data_len = igmp_data_len;
        if(send_data_len < 64){
           send_data_len = 64;
        }

        phy_port_id = (igmp_from>>16) &0x00ff;
        port_id = if_sw_to_panel(phy_port_id); 
        
        if(oltport_is_member(port_id, g_switch_data.vlan.vlan_tab[vlan_id-1].tagged_pbmp)){
            if(oltport_is_member(port_id, g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp)){
                send_vlanId = 0;
            }else{
                #if 1   //cross vlan
                send_vlanId = vlan_id;
                #else
                send_vlanId = 4096;
                #endif
            }
        }else{
            return ERR_EXIT;
        }
                
        rv = bcm_port_link_status_get(0, phy_port_id, &link);
        if(0 == rv){
            if(PORT_STATUS_LINK_UP != link)
                return ERR_EXIT;
        }
        else{
            print_warn("==>[Error] link_status_get fail, phy_port_id = %d, rv = %d!", phy_port_id, rv);
        }

        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==>4444 phy_port_id = %d, send_data_len = %d, send_vlanId = %d", phy_port_id, send_data_len, send_vlanId);
        
        rv = sw_core_bcm_tx_api(phy_port_id, igmp_data, send_data_len, send_vlanId, 0, 0, 0);
        if(rv != 0){
            print_warn("==> phy_port_id = %d, send_data_len = %d, vlan_id = %d, rv = %d!", phy_port_id, send_data_len, vlan_id, rv);
            return rv;
        }
        else
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> Send to phy_port_id %d OK!", phy_port_id);

    }

    return 0;
}

int ts_proxy_send_query_data(unsigned char *igmp_data, unsigned int igmp_data_len, 
        unsigned short vlan_id, unsigned int igmp_from)
{
    int rv = 0;
    char data_buf[2048] = {0};
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    unsigned int index;
    int port_id;
    int phy_port_id;
    UINT16 eth_type = 0;
    int send_data_len = 0;
    int link = 0;
    UINT16 send_vlanId = 0;

    if(!igmp_data){
        print_warn("==>[Error] igmp_data = NULL!");
        return ERR_POINTER_NULL;
    }
    if(igmp_data_len > sizeof(data_buf)){
        print_warn("==>[Error] igmp_data_len = %d, more than %d!", igmp_data_len, sizeof(data_buf));
        return ERR_PARAMETER;
    }
    if(!ts_igmp_vlan_id_configure_done(vlan_id, &index)){
        print_warn("==>[Error] mcast vlan(%d) is not configuration!",vlan_id);
        return ERR_EXIT;
    }
    igmp_vlan_p = g_igmp_vlan_config[index];

    #ifdef IGMP_MLD_DEBUG
    printf("======================== before start\r\n");
    print_warn("index=%d igmp_vlan_p->igmp_up_port=0x%x\n", index, igmp_vlan_p->igmp_up_port);
    print_warn("==> igmp_data_len = %d",igmp_data_len);
    ts_igmp_dump_packet(LOG_DEBUG, (uint8*)igmp_data, igmp_data_len);
    printf("======================== before end\r\n");
    #endif
    
    memset(data_buf, 0x0, sizeof(data_buf));

    if((ZON_IGMP_FROM_UP) == ((igmp_from>>24)&0xff))
    {
        sw_core_pkt_add_pon_vlan(igmp_data, igmp_data_len, data_buf, sizeof(data_buf), &send_data_len);
        if(send_data_len < 64){
           send_data_len = 64;
        }

        #ifdef IGMP_MLD_DEBUG
        printf("======> Down Stream\r\n");
        printf("======================== after start\r\n");
        print_warn("==> send_data_len = %d",send_data_len);
        ts_igmp_dump_packet(LOG_DEBUG, (uint8*)data_buf, send_data_len);
        printf("======================== after end\r\n");
        #endif
        
        for(port_id = IGMP_PON_MIN; port_id <= IGMP_PON_MAX; port_id++){
            if(!((igmp_vlan_p->igmp_up_port >> (port_id-1)) & 0x01))
                continue;
            
            phy_port_id = if_panel_to_sw(port_id);

            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==>5555 phy_port_id = %d, send_data_len = %d", phy_port_id, send_data_len);
            
            rv = sw_core_bcm_tx_api(phy_port_id, data_buf, send_data_len, 4096, 0, 0, 0);
            if(rv != 0){
                print_warn("==> phy_port_id = %d, send_data_len = %d, vlan_id = %d, rv = %d!", phy_port_id, send_data_len, vlan_id, rv);
            }
            else
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> Send to PON port(phy_port_id=%d) OK!", phy_port_id);
        }

    }

    return 0;
}

#endif





int ts_onu_igmp_mode_config_get(unsigned short pon_id, unsigned short onu_id)
{
    return 0;

}

int ts_onu_igmp_vlan_id_config_get(unsigned short pon_id, unsigned short onu_id, unsigned int grp_addr, unsigned short vlan_id)
{
    return 0;
}



int igmp_sw_group_ge_port_add(unsigned long  group_addr, unsigned short vlan_id)
{
    int rv = 0, i = 0, j =0;
    unsigned char mac_address[6], flag=FALSE;
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    unsigned int index;
    unsigned short port = 0; 
    unsigned int phy_port_id;
    unsigned short port_buf[IGMP_GE_PORT_MAX+IGMP_XGE_PORT_MAX] = {0}; 
    
    mac_address[0] = ZON_IGMP_MAC_ADDR0;
    mac_address[1] = ZON_IGMP_MAC_ADDR1;
    mac_address[2] = ZON_IGMP_MAC_ADDR2;
    mac_address[3] = (unsigned char)((group_addr>>16)&0x7f);
    mac_address[4] = (unsigned char)((group_addr>>8)&0xff);
    mac_address[5] = (unsigned char)(group_addr&0xff);
    
    if(!ts_igmp_vlan_id_configure_done(vlan_id, &index)){
        print_err("The multicast vlan id(%d) inexistent or mode is disable.\n", vlan_id);
        return -1;
    }

    igmp_vlan_p = g_igmp_vlan_config[index];
    #ifdef IGMP_MLD_DEBUG
    print_debug("index=%d igmp_vlan_p->igmp_up_port=0x%x\n", index, igmp_vlan_p->igmp_up_port);
    #endif
    //check ge+xge
    for(port=IGMP_GE_LOGIC_MIN-1, i=0; port<=IGMP_XGE_LOGIC_MAX-1; port++,i++){
        if(0x01==((igmp_vlan_p->igmp_up_port>>port)&0x01))
        {
            flag = TRUE;
            port_buf[i] = port;

            #ifdef IGMP_MLD_DEBUG
            print_debug("port_buf[%d]=%d\n",i,port_buf[i]);
            print_debug("port=%d\n",port);
            #endif
            //break;
        }
    }
    #ifdef IGMP_MLD_DEBUG
    print_debug("port_buf[0]=%d\n", port_buf[0]);
    print_debug("port_buf[1]=%d\n", port_buf[1]);
    print_debug("port_buf[2]=%d\n", port_buf[2]);
    print_debug("port_buf[3]=%d\n", port_buf[3]);
    print_debug("port_buf[4]=%d\n", port_buf[4]);
    print_debug("port_buf[5]=%d\n", port_buf[5]);
    #endif

    if(FALSE==flag){
        print_err( " igmp vlan not add to ge/xge port!\n");
        return -2;
    }


    for(i=0; i<MAX_IGMP_VLANID; i++){
        /* 如果这个组播组建立，存在在switch中，返回vlan id */
        if(NULL != g_igmp_group_vlan_port_table[i]
            && g_igmp_group_vlan_port_table[i]->igmp_group_addr == group_addr
            && g_igmp_group_vlan_port_table[i]->igmp_vlan_id == vlan_id)
        {
            for(j = 0; j <IGMP_GE_PORT_MAX + IGMP_XGE_PORT_MAX; j++){
            /* 表示这个port已经加入了这个组播组 */
                if(0 == port_buf[j])
                    continue;
                if(0x01==((g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port>>port_buf[j])&0x01)){
                    #ifdef IGMP_MLD_DEBUG
                    print_debug(" This mcast group port is exist! ");     
                    print_debug(" g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port =0x%x ", 
                        g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port);
                    #endif
                    continue;
                }else{
                    #ifdef IGMP_MLD_DEBUG
                    print_debug("vlan_id=%d, mac_address=%02x:%02x:%02x:%02x:%02x:%02x, port[%d]=%d\n"
                        , vlan_id
                        , mac_address[0]
                        , mac_address[1]
                        , mac_address[2]
                        , mac_address[3]
                        , mac_address[4]
                        , mac_address[5]
                        , j
                        , port_buf[j]);
                    #endif
                    if(!g_igmp_group_vlan_port_table[i]->igmp_create_flag){
                        igmp_cmd_mcast_addr_add(vlan_id, mac_address, 0, 0);
                    }
                    phy_port_id = if_panel_to_sw(port_buf[j]+1);

                    //print_err("==>GE 7777  vlan_id = %d, mac_address=%02x:%02x:%02x:%02x:%02x:%02x, phy_port_id=%d!"
                    //                   , vlan_id, mac_address[0], mac_address[1], mac_address[2], mac_address[3]
                    //                   , mac_address[4], mac_address[5], phy_port_id);

                    rv = igmp_cmd_mcast_addr_join(vlan_id, mac_address, phy_port_id);
                    if(0 != rv){
                        print_err("cmd mcast addr join fail!\n");
                        return -3;
                    }
                    
                    /* 把相应的switch的port置位，表示该端口加入了这个组播组 */
                    g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port |= (0x01<<port_buf[j]);
                    #ifdef IGMP_MLD_DEBUG
                    print_debug("phy_port_id=%d",phy_port_id);
                    print_debug(" g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port =0x%x "
                        , g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port);
                    #endif  
                    continue;
                }
            }
            return 0;
        }
    }
    #ifdef IGMP_MLD_DEBUG
    print_debug("-\n");
    #endif
    return -4;
}
//added by vishwa
int igmp_sw_group_ge_pon_port_add(unsigned long  group_addr, unsigned short vlan_id,unsigned int igmp_from)
{
    int rv = 0, i = 0, j =0;
    unsigned char mac_address[6], flag=FALSE;
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    unsigned int index;
    unsigned short port = 0;
    unsigned int phy_port_id;
    unsigned short port_buf[IGMP_PON_MAX+IGMP_GE_PORT_MAX+IGMP_XGE_PORT_MAX] = {0};
    unsigned int phy_port_igmp_from;
    unsigned int panel_port_igmp_from;
    phy_port_igmp_from = (igmp_from >> 16) & 0xFF;
    panel_port_igmp_from= if_sw_to_panel(phy_port_igmp_from);
    print_debug("Physical Port : %u\n", phy_port_igmp_from);
    print_debug("Panel Port : %u\n", panel_port_igmp_from);
    mac_address[0] = ZON_IGMP_MAC_ADDR0;
    mac_address[1] = ZON_IGMP_MAC_ADDR1;
    mac_address[2] = ZON_IGMP_MAC_ADDR2;
    mac_address[3] = (unsigned char)((group_addr>>16)&0x7f);
    mac_address[4] = (unsigned char)((group_addr>>8)&0xff);
    mac_address[5] = (unsigned char)(group_addr&0xff);

    if(!ts_igmp_vlan_id_configure_done(vlan_id, &index)){
        print_err("The multicast vlan id(%d) inexistent or mode is disable.\n", vlan_id);
        return -1;
    }

    igmp_vlan_p = g_igmp_vlan_config[index];
    #ifdef IGMP_MLD_DEBUG
    print_debug("index=%d igmp_vlan_p->igmp_up_port=0x%x\n", index, igmp_vlan_p->igmp_up_port);
    #endif
    //igmp_up_port is configured igmp port and igmp_from port is the port which sends igmp join packet
    for(port=IGMP_PON_MIN-1, i=0; port<=IGMP_XGE_LOGIC_MAX-1; port++,i++){
        if(0x01==((igmp_vlan_p->igmp_up_port>>port)&0x01) &&port == panel_port_igmp_from-1)
        {
            flag = TRUE;
            port_buf[i] = port;

            #ifdef IGMP_MLD_DEBUG
            print_debug("port_buf[%d]=%d\n",i,port_buf[i]);
            print_debug("port=%d\n",port);
            #endif
            print_debug("port_buf[%d]=%d\n",i,port_buf[i]);
            print_debug("port=%d\n",port);
        }
    }

    if(FALSE==flag){
        print_debug( " igmp vlan not add to ge/xge port!\n");
        return -2;
    }
   for(i=0; i<MAX_IGMP_VLANID; i++){
        if(NULL != g_igmp_group_vlan_port_table[i]
            && g_igmp_group_vlan_port_table[i]->igmp_group_addr == group_addr
            && g_igmp_group_vlan_port_table[i]->igmp_vlan_id == vlan_id)
        {
            for(j = 0; j < IGMP_PON_MAX + IGMP_GE_PORT_MAX + IGMP_XGE_PORT_MAX; j++){
                if(0x01==((g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port>>port_buf[j])&0x01)){
                    print_debug(" This mcast group port is exist! ");
                    print_debug(" g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port =0x%x ",
                        g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port);
                    continue;
                }else{

                    print_debug("vlan_id=%d, mac_address=%02x:%02x:%02x:%02x:%02x:%02x, port[%d]=%d\n"
                        , vlan_id
                        , mac_address[0]
                        , mac_address[1]
                        , mac_address[2]
                        , mac_address[3]
                        , mac_address[4]
                        , mac_address[5]
                        , j
                        , port_buf[j]);

                    if(!g_igmp_group_vlan_port_table[i]->igmp_create_flag){
                        print_debug("igmp_cmd_mcast_addr_add ADDED");
                        igmp_cmd_mcast_addr_add(vlan_id, mac_address, 0, 0);
                    }
                    phy_port_id = if_panel_to_sw(port_buf[j]+1);


                    rv = igmp_cmd_mcast_addr_join(vlan_id, mac_address, phy_port_id);
                    if(0 != rv){
                        print_err("cmd mcast addr join fail!\n");
                        return -3;
                    }

                    g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port |= (0x01<<port_buf[j]);
                    #ifdef IGMP_MLD_DEBUG
                    print_debug("phy_port_id=%d",phy_port_id);
                    print_debug(" g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port =0x%x "
                        , g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port);
                    #endif

                    print_debug("phy_port_id=%d panel =%d",phy_port_id,if_sw_to_panel(phy_port_id));
                    if(if_sw_to_panel(phy_port_id) <= SYS_PON_PORT_MAX)
                    {
                            //multicast vlan translation to broadcast gem 
                            int unit = 0;
	                    int rv = 0;
                            bcm_gport_t guni = 0;
                            bcm_vlan_action_set_t tagAction;
                            bcm_vlan_action_set_t_init(&tagAction);

                            BCM_GPORT_LOCAL_SET(guni,1);

			    tagAction.ot_outer=bcmVlanActionReplace;
			    tagAction.ot_inner=bcmVlanActionCopy; 
			    tagAction.new_outer_vlan=GPON_OMCI_BROADCAST_GEMPORT;

                            rv = bcm_vlan_translate_egress_action_add(unit,phy_port_id,vlan_id,0,&tagAction);
                            if(rv){
                                    print_debug("==>%s():[Error] vlan_translate_egress_action_add fail, port = %d, rv = %d!\r\n", __func__,phy_port_id, rv);
                            }

                    }
                    continue;
                }
            }
            return 0;
        }
    }
    #ifdef IGMP_MLD_DEBUG
    print_debug("-\n");
    #endif
    return -4;
}


int igmp_sw_group_lookup_creat(unsigned long group_addr, unsigned short vlan_id)
{
    int i, rv, size;
    unsigned char mac_address[6];
    igmp_group_vlan_port_t *p = NULL;
    #ifdef IGMP_MLD_DEBUG
    print_debug( " start vlan_id=%d igmp group address[%d.%d.%d.%d]."
        , vlan_id
        , (group_addr>>24)&0xff
        , (group_addr>>16)&0xff
        , (group_addr>>8)&0xff
        , (group_addr)&0xff);
    #endif
    for(i=0; i<MAX_IGMP_VLANID; i++){
        /* 如果这个组播组建立，存在在switch中，返回vlan id */
        if(NULL != g_igmp_group_vlan_port_table[i]
            && g_igmp_group_vlan_port_table[i]->igmp_group_addr == group_addr
            && g_igmp_group_vlan_port_table[i]->igmp_vlan_id == vlan_id)
        {
            #ifdef IGMP_MLD_DEBUG
            print_debug("vlan_id=%digmp group address[%d.%d.%d.%d] is existence.\n"
                , vlan_id
                , (group_addr>>24)&0xff
                , (group_addr>>16)&0xff
                , (group_addr>>8)&0xff
                , (group_addr)&0xff);
            #endif
            return 0;
        }
    }

    /* 没有建立组播组在switch中，则建立并记录 */
    mac_address[0] = ZON_IGMP_MAC_ADDR0;
    mac_address[1] = ZON_IGMP_MAC_ADDR1;
    mac_address[2] = ZON_IGMP_MAC_ADDR2;
    mac_address[3] = (unsigned char)((group_addr>>16)&0x7f);
    mac_address[4] = (unsigned char)((group_addr>>8)&0xff);
    mac_address[5] = (unsigned char)(group_addr&0xff);
    #ifdef IGMP_MLD_DEBUG
    print_debug(" vlan_id=%d, mac_address=%02x:%02x:%02x:%02x:%02x:%02x\n"
        , vlan_id
        , mac_address[0]
        , mac_address[1]
        , mac_address[2]
        , mac_address[3]
        , mac_address[4]
        , mac_address[5]);
    #endif
       
    //Modefine by sammy@2018/7/20
    //rv = ts_broadcom_mcast_group_create(vlan_id, mac_address);
    rv = igmp_cmd_mcast_addr_add(vlan_id, mac_address, 0, 0);
    if(0 != rv){
        print_err("cmd  mcast addr add fail!\n");
        return -1;
    }
    
    for(i=0; i<MAX_IGMP_VLANID; i++){
        if(NULL == g_igmp_group_vlan_port_table[i])
        {
            size = sizeof(igmp_group_vlan_port_t);
            p = malloc(size);
            if(NULL==p){
                return -1;
            }
            memset(p, 0x00, size);
            p->igmp_group_addr = group_addr;
            p->igmp_vlan_id    = vlan_id;
            p->igmp_create_flag = TRUE;
            g_igmp_group_vlan_port_table[i] = p;
            #ifdef IGMP_MLD_DEBUG 
                print_debug("index = %d\n",  i);
            #endif

            return 0;
        }
    } 

    return -2;    
    
}

int igmp_send_data(unsigned int igmp_from, unsigned char igmp_up_or_down, unsigned char *data_buf, unsigned int data_len)
{
    int rv, i;
    char *sh_cmd[IGMP_SH_CMD_SIZE_MAX]={0}, data_str[IGMP_SND_DATA_SIZE_MAX]={0}, tmp_str[16]={0};
    unsigned char *p;
    
    //example: bcm-shell tx 1 TXUnit=0 Untagged=no PortBitMap=ge10 DATA="01005e1313130050bf6be60e810003e808004500001c00010000ff020704c0a8010ce013131316c8f610e0131313ffffffffffffffffffffffffffffffffffff" Length=64 VLantag=100
    if(data_len>IGMP_SND_DATA_SIZE_MAX || !data_buf){
        return ERR_PARAMETER;
    }
    
    for(i=0; i<data_len; i++)
    {
        p = data_buf;
        sprintf(tmp_str, "%02x", *p);
        strcat(data_str, tmp_str);
        p++;
    }
   
}




/************************    for cli   **************************/

int igmp_check_interface_mcast_chanel_name(char *name)
{
    int i;
    for(i = 0; i<MAX_IGMP_GROUPADDR ;i++){
        if((NULL != g_igmp_groupaddr_vlan_config[i]) &&
          (0 == strcmp(g_igmp_groupaddr_vlan_config[i]->igmp_groupaddr_name, name)))
       {
            return i;

        }
    }
    return -1;
}


int igmp_check_interface_mcast_chanel_ip(unsigned long start_ip, unsigned long end_ip)
{
    int i;
    for(i = 0; i<MAX_IGMP_GROUPADDR ;i++){
        if(NULL != g_igmp_groupaddr_vlan_config[i])
        {
            print_debug("start_ip= %x, end_ip=%x",start_ip,end_ip);
            if((g_igmp_groupaddr_vlan_config[i]->igmp_groupadd_start_ip<=start_ip &&
                g_igmp_groupaddr_vlan_config[i]->igmp_groupadd_end_ip>=start_ip)     ||
                (g_igmp_groupaddr_vlan_config[i]->igmp_groupadd_start_ip<=end_ip &&
                g_igmp_groupaddr_vlan_config[i]->igmp_groupadd_end_ip>=end_ip)){

                print_debug("start_ip= %x, end_ip=%x",start_ip,end_ip);
                return i;
            }
        }
    }
    return -1;
}


int igmp_msg_global_config_set_ctrl(int resp_mod, int cmd, char *data, int len)
{
    int rc = EXIT_OK;
    igmp_mld_msg *msg = NULL;
    int flag = 0;
    
    msg = (igmp_mld_msg *)data;
    flag = (bool)msg->msg_data[0];
    
    if(ENABLE == flag){
        rc = bcm_switch_control_set(0, bcmSwitchIgmpPktToCpu, ENABLE);
        if(rc != BCM_E_NONE){
            print_err("failed[%d].", rc);
            return IPC_ERROR;
        }
        
        //Add by sammy@2018/7/27 for IGMP V3  
        rc = bcm_switch_control_set(0, bcmSwitchIgmpReservedMcastEnable, ENABLE);
        if(rc !=BCM_E_NONE){
            print_err("failed[%d].", rc);
            return IPC_ERROR;
        }
        
        /*Cannel by sammy@2018/9/7 因为当组播组端口join后，收到pon口来的包会直接转到ge口
        //Added by Sammy Nee@20180726 for L2 MCAST
        sh_process_command(0, "ipmc detach");
        */

        rc = ts_sw_igmp_packet_to_api();     //added by mandy @20190517
        if(rc != 0){
            print_err("==>[Error] igmp_packet_to_api fail, rc = %d!", rc);
            return rc;
        }
    }
    else{
        /*Cannel by sammy@2018/9/7 因为当组播组端口join后，收到pon口来的包会直接转到ge口
        //Added by Sammy Nee@20180726 for L2 MCAST
        sh_process_command(0, "ipmc init");
        */
        
        rc = bcm_switch_control_set(0, bcmSwitchIgmpPktToCpu, DISABLE);
        if(rc !=BCM_E_NONE){
            print_err("failed[%d].", rc);
            return IPC_ERROR;
        }
        
        //Add by sammy@2018/7/27 for IGMP V3  
        rc = bcm_switch_control_set(0, bcmSwitchIgmpReservedMcastEnable, DISABLE);
        if(rc !=BCM_E_NONE){
            print_err("failed[%d].", rc);
            return IPC_ERROR;
        }

        rc = ts_sw_igmp_packet_to_api_destroy();     //added by mandy @20190517
        if(rc != 0){
            print_err("==>[Error] igmp_packet_to_api_destroy fail, rc = %d!", rc);
            return rc;
        } 
    }

    g_igmp_mld_global_config.control = flag;

    return EXIT_OK;
}


int igmp_msg_global_config_get_ctrl(int resp_mod, int cmd, char *data, int len)
{
    ipc_t rc = IPC_OK;  
    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_global_config_set data = NULL!\n");
        return IPC_ERROR;
    }
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,g_igmp_mld_global_config.control= %d",g_igmp_mld_global_config.control);
    #endif
    ipc_ack(resp_mod, cmd, (char *)&g_igmp_mld_global_config.control, sizeof(g_igmp_mld_global_config.control), &rc);
    
    return rc;
    
}

int igmp_msg_global_mld_mode_set(int resp_mod, int cmd, char *data, int len)
{
    ipc_t rc = IPC_OK;  
    igmp_mld_msg *msg = NULL;
    IGMP_MODE_TYPE *igmp_mode = NULL ;
    unsigned int mvlan_id;
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    unsigned int   i, count=0;
    char name[16];
    igmp_interface_t *ifp = NULL;
    bool ifp_rv = TRUE;
    
    #ifdef IGMP_MLD_DEBUG
    unsigned long test;
    igmp_group_t *test_igmpi_groups = NULL;
    #endif
    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_global_config_set data = NULL!\n");
        return IPC_ERROR;
    }
    
    msg = (igmp_mld_msg *)data;
    igmp_mode = (IGMP_MODE_TYPE *)msg->msg_data;
    mvlan_id = msg->mvlan_id;
        
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,igmp_mode = %d",*igmp_mode);
    print_debug("Debug,mvlan_id  = %d",mvlan_id);
    #endif

    for(i=0; i<MAX_IGMP_VLANID; i++){
        igmp_vlan_p = g_igmp_vlan_config[i];
        if(NULL != igmp_vlan_p && mvlan_id == igmp_vlan_p->igmp_vlan_id){
            goto mode_configure_cont;
        }
    }
    
    count=0;
    for(i=0; i<MAX_IGMP_VLANID; i++){
        igmp_vlan_p = g_igmp_vlan_config[i];
        if(NULL == igmp_vlan_p){
            if(NULL == (igmp_vlan_p = malloc(sizeof(igmp_vlan_config_info))))
            {   
                print_err("  Error : Locating memory fails.");
                return IPC_ERROR;
            }
            else
            {
                //igmp_vlan_p = g_igmp_vlan_config[i];
                memset(igmp_vlan_p, 0x00, sizeof(igmp_vlan_config_info));
                break;
            }
        }
        else{
            count++;
        }
    }
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,count = %d",count);
    #endif
    //if the IGMP VLAN has been large than 1024, the abort
    if(MAX_IGMP_VLANID <= count){
        print_err("  Error, IGMP vlan configuration table has been full.");
        return IPC_ERROR;
    }

mode_configure_cont: 
    if(igmp_vlan_p==NULL)
    {
        return IPC_ERROR;
    }
    igmp_vlan_p->igmp_mode = (IGMP_MODE_TYPE)*igmp_mode;
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,igmp_vlan_p->igmp_mode = %d",igmp_vlan_p->igmp_mode);
    #endif

    igmp_vlan_p->igmp_vlan_id = mvlan_id;
    igmp_vlan_p->igmp_version = IGMP_VERSION_2;
    igmp_vlan_p->robust_variant = IGMP_DEF_RV;
		igmp_vlan_p->query_interval = IGMP_DEF_QI;
    igmp_vlan_p->query_response = IGMP_DEF_QRI;
    igmp_vlan_p->lastmember_query_interval = 1;
    
    if(IGMP_MODE_DISABLE != igmp_vlan_p->igmp_mode){
        sprintf(name, "up-%04d", mvlan_id);
        ifp = ts_igmprt_interface_vlan_add((igmp_router_t *)&router
            , mvlan_id
            , (char *)name
            , (unsigned short)i
            , (unsigned char)UPSTREAM);
    //test
    #if 0
    print_debug("Debug,i = %d",i);
    print_debug("Debug,ifp->igmpi_socket = %d",ifp->igmpi_socket);
    print_debug("Debug,ifp->igmpi_name = %s",ifp->igmpi_name);   
    print_debug("Debug,ifp->igmpi_index = %d",ifp->igmpi_index);
    
    if(NULL == (ifp ->igmpi_groups = malloc(sizeof(igmp_group_t))))
    {   
        print_err("  Error, Locating memory fails.");
        return IPC_ERROR;
    }
    else
    {
        //igmp_vlan_p = g_igmp_vlan_config[i];
        memset(ifp ->igmpi_groups, 0x00, sizeof(igmp_group_t));
        test_igmpi_groups = ifp ->igmpi_groups;
        test= inet_addr("224.13.13.13");
        memcpy(&test_igmpi_groups->igmpg_addr, &test, sizeof(unsigned long));
        print_debug("Debug,ifp->igmpi_groups.igmpg_addr = %x",test_igmpi_groups->igmpg_addr);
      
    }
    
    if(NULL == (test_igmpi_groups->igmpg_members = malloc(sizeof(igmp_rep_t))))
    {   
        print_err("  Error, Locating memory fails.");
        return IPC_ERROR;
    }else
    {
        memset(test_igmpi_groups->igmpg_members, 0x00, sizeof(igmp_rep_t));
        test_igmpi_groups->igmpg_members->igmpr_from = 0x000a0a00;
        test_igmpi_groups->igmpg_members->igmpr_next = NULL;
        test = inet_addr("224.17.17.17");
        memcpy(&test_igmpi_groups->igmpg_members->igmpr_addr, &test, sizeof(unsigned long));
        
        print_debug("Debug,test_igmpi_groups->igmpg_addr.igmpg_members->igmpr_addr = %x",test_igmpi_groups->igmpg_members->igmpr_addr);
      
    }
    
    #endif

       
        
        if(NULL == (igmp_interface_t *)ifp){            
            print_err("  Error, Configuring IGMP fails.");
            return IPC_ERROR;
        }

    }else{
        ifp_rv = ts_igmprt_interface_vlan_del((igmp_router_t *)&router, mvlan_id);
        if(!ifp_rv){
            print_err("  Error, Configuring IGMP del fails.");
            return IPC_ERROR;
        }
        
        if(NULL != igmp_vlan_p){
            free(igmp_vlan_p);
            igmp_vlan_p = NULL;
        }
        g_igmp_vlan_config[i] = igmp_vlan_p;
        return IPC_ERROR;
    }
    
    g_igmp_vlan_config[i] = igmp_vlan_p;

    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,g_igmp_vlan_config[%d].igmp_vlan_id = %d",i,g_igmp_vlan_config[i]->igmp_vlan_id);
    print_debug("Debug,g_igmp_vlan_config[%d].igmp_version = %d",i,g_igmp_vlan_config[i]->igmp_version);
    #endif       
    return rc;  
}


int igmp_msg_global_config_set_proxy_macaddr(int resp_mod, int cmd, char *data, int len)
{
    ipc_t rc = IPC_OK;  
    igmp_mld_msg *msg = NULL;
    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_global_config_set_proxy_macaddr data = NULL!\n");
        return IPC_ERROR;
    }
    
    msg = (igmp_mld_msg *)data;
   
    memcpy(macAddress, msg->msg_data, sizeof(macAddress));

    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,macAddress= %02x:%02x:%02x:%02x:%02x:%02x"
                ,macAddress[0]
                ,macAddress[1]
                ,macAddress[2]
                ,macAddress[3]
                ,macAddress[4]
                ,macAddress[5]);
    #endif
    
    return rc;
    
}



int igmp_msg_global_config_get_proxy_macaddr(int resp_mod, int cmd, char *data, int len)
{
    ipc_t rc = IPC_OK;  
    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_global_config_get_proxy_macaddr data = NULL!\n");
        return IPC_ERROR;
    }

    ipc_ack(resp_mod, cmd, (char *)macAddress, sizeof(macAddress), &rc);
    
    return rc;
    
}







int igmp_msg_get_interface_mcast_vlan_config(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id;
    igmp_vlan_config_info *interface_mvlan = NULL;

    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_global_config_set data = NULL!\n");
        return IPC_ERROR;
    }
    
    
    msg = (igmp_mld_msg *)data;
    interface_mvlan = (igmp_vlan_config_info *)msg->msg_data;
    vlan_id = interface_mvlan->igmp_vlan_id;    
    

    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    #endif
    if(NULL != g_igmp_vlan_config[vlan_id-1]){
        ipc_ack(resp_mod, cmd, (char *)g_igmp_vlan_config[vlan_id], sizeof(igmp_vlan_config_info), &rc);
        return rc;
    }
    else{
        rc = ERR_EXIT;
        return rc;
    }
        
    
    
}




int igmp_msg_groupaddr_vlan_config_set(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id,channel_index;
    igmp_groupaddr_vlan_config_info *groupaddr = NULL;
    int rv = 0;
  
    if(NULL == data){
        print_err("  Error: igmp_msg_groupaddr_vlan_config_set  = NULL !\n");
        return IPC_ERROR;
    }
   
    msg = (igmp_mld_msg *)data;
    groupaddr = (igmp_groupaddr_vlan_config_info *)msg->msg_data;
    vlan_id = groupaddr->igmp_groupadd_vlan_id;    
    channel_index = msg->channel_id - 1;

    if(MAX_IGMP_GROUPADDR < channel_index)
    {
        print_err("  Error: Channel index is too large!\r\n",(channel_index));
        return IPC_ERROR;
    }
    
    rv = igmp_check_interface_mcast_chanel_name((char*)groupaddr->igmp_groupaddr_name);
    if(0 <= rv)
    {
        print_err("  Error: Channel name is existent!\r\n",(channel_index));
        return IGMP_GROUP_NAME_EXIST;
    }

    //Add by sammy@2018/9/3    
    rv = igmp_check_interface_mcast_chanel_ip(groupaddr->igmp_groupadd_start_ip,groupaddr->igmp_groupadd_end_ip);
    if(0 <= rv)
    {
        print_err("  Error: Channel ip is existent!\r\n",(channel_index));
        return IGMP_GROUP_IP_EXIST;
    }
    
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    print_debug("Debug,channel_index = %d",channel_index);
    #endif

    
    if(NULL == g_igmp_groupaddr_vlan_config[channel_index]){
        if(NULL == (g_igmp_groupaddr_vlan_config[channel_index] = malloc(sizeof(igmp_groupaddr_vlan_config_info))))
        {
            print_err("  Error: malloc g_igmp_groupaddr_vlan_config[%d] fails!\r\n",(channel_index));
            return IPC_ERROR;
        }
        else
        {
            memset(g_igmp_groupaddr_vlan_config[channel_index], 0x00, sizeof(igmp_groupaddr_vlan_config_info));
            memcpy(g_igmp_groupaddr_vlan_config[channel_index], groupaddr, sizeof(igmp_groupaddr_vlan_config_info) );
            #ifdef IGMP_MLD_DEBUG
            print_debug("Debug,g_igmp_groupaddr_vlan_config[%d]->igmp_groupadd_vlan_id= %d",channel_index, g_igmp_groupaddr_vlan_config[channel_index]->igmp_groupadd_vlan_id);
            print_debug("Debug,g_igmp_groupaddr_vlan_config[%d]->igmp_groupadd_start_ip= %x",channel_index, g_igmp_groupaddr_vlan_config[channel_index]->igmp_groupadd_start_ip);
            print_debug("Debug,g_igmp_groupaddr_vlan_config[%d]->igmp_groupadd_end_ip= %x",channel_index, g_igmp_groupaddr_vlan_config[channel_index]->igmp_groupadd_end_ip);        
            print_debug("Debug,g_igmp_groupaddr_vlan_config[%d]->igmp_groupaddr_name= %s",channel_index, g_igmp_groupaddr_vlan_config[channel_index]->igmp_groupaddr_name);
            #endif      
            //ipc_ack(resp_mod, cmd, (char *)NULL, sizeof(igmp_vlan_config_info), &rc);
            rc = IPC_OK;
        }

    }else{
        print_err("  Error : group addresses exist!\r\n",(channel_index));

        rc = IGMP_GROUP_EXIST;
    }
    return rc;
 
}

int igmp_msg_mld_get_multicast_vlan_config_by_vlan_id(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    int index = 0;
    unsigned int vlan_id;
    igmp_vlan_config_info mld_vlan;

    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_mld_get_multicast_vlan_config_by_vlan_id data  = NULL!\n");
        return IPC_ERROR;
    }
    
    msg = (igmp_mld_msg *)data;
    vlan_id = msg->mvlan_id;    

    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    #endif

    if(TRUE == ts_igmp_vlan_id_configure_done(vlan_id, &index)){
        memcpy(&mld_vlan, g_igmp_vlan_config[index], sizeof(igmp_vlan_config_info));
        ipc_ack(resp_mod, cmd, (char *)&mld_vlan, sizeof(igmp_vlan_config_info), &rc);
        rc = IPC_OK;
    }else{
        rc = IGMP_MVLAN_INEXIST;
    }

    return rc;
   
}

int igmp_delete_port_by_logic_portid(unsigned int vlan_id,int port_id)
{
    int i =0,rv=0;
    unsigned char mac_address[BYTES_IN_MAC_ADDRESS] = {0x00};
    unsigned long group_addr = 0;
    unsigned short phy_port = 0;

    phy_port = if_panel_to_sw(port_id+1);
     
    for(i=0;i<MAX_IGMP_VLANID;i++){
        if((NULL!=g_igmp_group_vlan_port_table[i]) &&
            (vlan_id = g_igmp_group_vlan_port_table[i]->igmp_vlan_id)){

            group_addr = g_igmp_group_vlan_port_table[i]->igmp_group_addr;
            mac_address[0] = ZON_IGMP_MAC_ADDR0;
            mac_address[1] = ZON_IGMP_MAC_ADDR1;
            mac_address[2] = ZON_IGMP_MAC_ADDR2;
            mac_address[3] = (unsigned char)((group_addr>>16)&0x7f);
            mac_address[4] = (unsigned char)((group_addr>>8)&0xff);
            mac_address[5] = (unsigned char)(group_addr&0xff);

    
            rv =igmp_cmd_mcast_addr_leave(vlan_id, mac_address, phy_port);

            print_debug("phy_port=%d,igmp_cmd_mcast_addr_leave rv = %d ",phy_port, rv);
            print_debug("panel port=%d",if_sw_to_panel(phy_port));

	    if (0x01 == (g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port>>(port_id)&0x01))
            g_igmp_group_vlan_port_table[i]->igmp_bcm_group_port &= ~(0x01U<<(port_id));
	    
	    if(rv == MCAST_LEAVE_DELETED)
            {
                 g_igmp_group_vlan_port_table[i]->igmp_create_flag = FALSE;
            }

            if(if_sw_to_panel(phy_port) <= SYS_PON_PORT_MAX)
            {
                rv = bcm_vlan_translate_egress_action_delete(0,phy_port,vlan_id,0);
            }

            print_debug("phy_port=%d, rv = %d ",phy_port, rv);

        }
            
    }
}


int igmp_msg_mld_set_multicast_vlan_config_by_vlan_id(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    int index = 0,i=0;
    unsigned int vlan_id, old_port=0;
    igmp_vlan_config_info *vlan_data = NULL;
    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_mld_set_multicast_vlan_config_by_vlan_id data  = NULL!\n");
        return IPC_ERROR;
    }
    
    msg = (igmp_mld_msg *)data;
    vlan_id = msg->mvlan_id;    
    vlan_data = (igmp_vlan_config_info *)msg->msg_data;

    print_debug("Debug,vlan_id = %d",vlan_id);

    if(TRUE == ts_igmp_vlan_id_configure_done(vlan_id, &index)){
        if(NULL !=g_igmp_vlan_config[index]){
            old_port = g_igmp_vlan_config[index]->igmp_up_port;
        }
        //Add port
        memcpy(g_igmp_vlan_config[index], vlan_data, sizeof(igmp_vlan_config_info));
        //delete port
        /*if(NULL != g_igmp_vlan_config[index]){
            for(i=0; i<IGMP_XGE_LOGIC_MAX;i++){
                if( (old_port>>i)&0x01  &&
                     (0==((vlan_data->igmp_up_port>>i)&0x01))){
                    igmp_delete_port_by_logic_portid(vlan_id,i);
                }
            }
        }*/
        rc = IPC_OK;
    }else{
        rc = IGMP_MVLAN_INEXIST;
    }

    return rc;
   
}




int igmp_msg_mld_get_multicast_vlan_config_creat(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    int index = 0;
    unsigned int vlan_id, i=0 ,count=0;
    igmp_vlan_config_info *igmp_vlan_p = NULL;

    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_mld_get_multicast_vlan_config_creat datas  = NULL!\n");
        return IPC_ERROR;
    }
    
    msg = (igmp_mld_msg *)data;
    vlan_id = msg->mvlan_id;  
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    #endif  

    //查看是否创建
    for(i=0; i<MAX_IGMP_VLANID; i++){
        igmp_vlan_p = g_igmp_vlan_config[i];
        if((NULL != igmp_vlan_p) && (igmp_vlan_p->igmp_vlan_id == vlan_id)){ 
            return IPC_OK;
        }
    }
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,i = %d",i);
    #endif     

    //若没创建则创建
    for(i=0; i<MAX_IGMP_VLANID; i++){
        igmp_vlan_p = g_igmp_vlan_config[i];
        if(NULL == igmp_vlan_p){
            if(NULL == (g_igmp_vlan_config[i] = malloc(sizeof(igmp_vlan_config_info))))
            {
                print_err("  Error, Locating memory fails.");
                return IPC_ERROR;
            }
            else
            {
               
                //igmp_vlan_p = g_igmp_vlan_config[i];
                memset(g_igmp_vlan_config[i], 0x00, sizeof(igmp_vlan_config_info));
                g_igmp_vlan_config[i]->igmp_mode = IGMP_MODE_DISABLE;
                g_igmp_vlan_config[i]->igmp_vlan_id = vlan_id;
                g_igmp_vlan_config[i]->igmp_version = IGMP_VERSION_2;
                #ifdef IGMP_MLD_DEBUG
                print_debug("Debug,g_igmp_vlan_config[%d] = %d",i,g_igmp_vlan_config[i]->igmp_vlan_id);
                #endif 
                break;
            }
        }
        else{
            count++;
        }
    }
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,i = %d",i);
    print_debug("Debug,count = %d",count);
    #endif

    return rc;
   
}

int igmp_msg_mld_get_multicast_vlan_config_delete(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    int index = 0;
    unsigned int vlan_id, i=0 ,count=0;
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    igmp_groupaddr_vlan_config_info *igmpaddr_p = NULL;

    if(NULL == data){
        print_err("==>[Error] igmp_msg_mld_get_multicast_vlan_config_creat datas  = NULL!\n");
        return IPC_ERROR;
    }
	
	msg = (igmp_mld_msg *)data;
    	vlan_id = msg->mvlan_id;

	for(i=0; i<MAX_IGMP_GROUPADDR; i++)  
        { 
                igmpaddr_p = g_igmp_groupaddr_vlan_config[i];
                if(NULL != igmpaddr_p && igmpaddr_p->igmp_groupadd_vlan_id == vlan_id ){
                        if(FALSE == igmp_free(igmpaddr_p))
                        {
                                print_err("  Fails, group address is null.");
                                return IPC_OK;
                        }
                        g_igmp_groupaddr_vlan_config[i] = NULL;
                        print_debug("Debug,g_igmp_groupaddr_vlan_config[%d] free OK",i);
                }
        }
	
	for(i=0; i<MAX_IGMP_VLANID; i++){
        	igmp_vlan_p = g_igmp_vlan_config[i];

		if(!igmp_vlan_p){
			continue;
		}
		if (igmp_vlan_p->igmp_vlan_id == vlan_id) {
			free(igmp_vlan_p);  // malloc used on vlan creation, to avoid memleak
			g_igmp_vlan_config[i] = NULL;
			print_debug("Debug, VLAN %d deleted successfully, g_igmp_vlan_config[%d] free OK \n", vlan_id,i);
			return IPC_OK;
		}
	}
	print_err("VLAN %d Not created \n", vlan_id);
	return IPC_OK;
}


int igmp_msg_mld_multicast_vlan_set_proxy_version(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    int index = 0;
    unsigned int vlan_id;
    igmp_vlan_config_info mld_vlan;
    unsigned char igmp_version;
    bool ret;
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_mld_multicast_vlan_set_proxy_version data  = NULL!\n");
        return IPC_ERROR;
    }
    
    msg = (igmp_mld_msg *)data;
    vlan_id = msg->mvlan_id;    
    igmp_version = msg->msg_data[0];
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    print_debug("Debug,igmp_version = %d",igmp_version);
    #endif

    ret = ts_igmprt_interface_modefied_parameter(&router
                , vlan_id
                , IGMP_PROXY_VERSION
                , igmp_version);

    if(TRUE != ret){
        print_err("  Error, setting IGMP host IP address fails.");
        return IGMP_HOST_IP_ERR;
    }

    if(TRUE != ts_igmp_vlan_id_configure_done(vlan_id, &index)){
        return IGMP_MVLAN_INEXIST;
    }
    igmp_vlan_p = g_igmp_vlan_config[index];
    igmp_vlan_p->igmp_version = igmp_version;
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,g_igmp_vlan_config[index]->igmp_version = %d",g_igmp_vlan_config[index]->igmp_version);
    #endif

    return rc;
   
}

int igmp_msg_mld_multicast_vlan_set_proxy_host_ip(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id;
    bool ret;
    unsigned long   host_ip_address;
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    unsigned int index;
    char *src_ip = NULL;
    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_mld_multicast_vlan_set_proxy_version data  = NULL!\n");
        return IPC_ERROR;
    }
    
    msg = (igmp_mld_msg *)data;
    vlan_id = msg->mvlan_id;   
    
    src_ip = strtok(msg->msg_data, ",");    
    PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(src_ip, host_ip_address, host_ip_address);
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    print_debug("Debug,src_ip = %s",src_ip);
    print_debug("Debug,host_ip_address = %x",host_ip_address);
    #endif


    if(FALSE == ts_igmp_vlan_id_configure_done(vlan_id, &index)){
        print_err("  Error, IGMP vlan configuration must be created first." );
        return IGMP_MVLAN_INEXIST;
    }
    
    igmp_vlan_p = g_igmp_vlan_config[index];
    if(NULL == igmp_vlan_p){
        print_err("  Error, IGMP vlan configuration must be created first igmp mode.");
        return IGMP_MVLAN_INEXIST;
    }
    
    if(IGMP_MODE_PROXY != igmp_vlan_p->igmp_mode){
        print_err("  Error, IGMP vlan mode is not proxy.");
        return IGMP_MODE_ERR;
    }
    
    ret = ts_igmprt_interface_modefied_parameter(&router
                , vlan_id
                , IGMP_PROXY_HOST_IP
                , host_ip_address);
        if(TRUE == ret){
            igmp_vlan_p->igmp_proxy_host_ip = host_ip_address;
            #ifdef IGMP_MLD_DEBUG
            print_debug("Debug,igmp_proxy_host_ip = %x",g_igmp_vlan_config[index]->igmp_proxy_host_ip);
            #endif
            return IPC_OK;
        }else{
            print_err("  Error, setting IGMP host IP address fails.");            
            return IGMP_HOST_IP_ERR;
        }

    return rc;
}


int igmp_msg_mld_multicast_vlan_set_proxy_lm_que_interval(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id, interval= 0;
    bool ret;
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    unsigned int index;
    char *src_time = NULL;
    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_mld_multicast_vlan_set_proxy_version data  = NULL!\n");
        return IPC_ERROR;
    }
    
    msg = (igmp_mld_msg *)data;
    vlan_id = msg->mvlan_id;   
    
    src_time = strtok(msg->msg_data, ",");    
    interval = atoi(src_time);
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    print_debug("Debug,interval = %d",interval);
    #endif


    if(FALSE == ts_igmp_vlan_id_configure_done(vlan_id, &index)){
        print_err("  Error, IGMP vlan configuration must be created first." );
        return IGMP_MVLAN_INEXIST;
    }
    
    igmp_vlan_p = g_igmp_vlan_config[index];
    if(NULL == igmp_vlan_p){
        print_err("  Error, IGMP vlan configuration must be created first igmp mode.");
        return IGMP_MVLAN_INEXIST;
    }

    if(IGMP_MODE_PROXY != igmp_vlan_p->igmp_mode){
        print_err("  Error, IGMP vlan mode is not proxy."); 
        return IGMP_MODE_ERR;
    }
    
    ret = ts_igmprt_interface_modefied_parameter(&router
                , vlan_id
                , IGMP_PROXY_QUERY_LASTMEM_INTERVAL
                , interval);
        if(TRUE == ret){
            igmp_vlan_p->lastmember_query_interval = interval;
            #ifdef IGMP_MLD_DEBUG
            print_debug("Debug,lastmember_query_interval = %x",g_igmp_vlan_config[index]->lastmember_query_interval);
            #endif
            return IPC_OK;
        }else{
            print_err("  Error, setting IGMP host IP address fails."); 
            return IGMP_HOST_IP_ERR;
        }

    return rc;
}

int igmp_msg_mld_multicast_vlan_set_proxy_que_interval(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id, interval= 0;
    bool ret;
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    unsigned int index;
    char *src_time = NULL;
    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_mld_multicast_vlan_set_proxy_version data  = NULL!\n");
        return IPC_ERROR;
    }
    
    msg = (igmp_mld_msg *)data;
    vlan_id = msg->mvlan_id;   
    
    src_time = strtok(msg->msg_data, ",");    
    interval = atoi(src_time);
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    print_debug("Debug,interval = %d",interval);
    #endif


    if(FALSE == ts_igmp_vlan_id_configure_done(vlan_id, &index)){
        print_err("  Error, IGMP vlan configuration must be created first." );
        return IGMP_MVLAN_INEXIST;
    }
    
    igmp_vlan_p = g_igmp_vlan_config[index];
    if(NULL == igmp_vlan_p){
        print_err("  Error, IGMP vlan configuration must be created first igmp mode.");
        return IGMP_MVLAN_INEXIST;
    }

    if(IGMP_MODE_PROXY != igmp_vlan_p->igmp_mode){
        print_err("  Error, IGMP vlan mode is not proxy."); 
        return IGMP_MODE_ERR;
    }
    
    ret = ts_igmprt_interface_modefied_parameter(&router
                , vlan_id
                , IGMP_PROXY_QUERY_INTERVAL
                , interval);
        if(TRUE == ret){
            igmp_vlan_p->query_interval = interval;
            #ifdef IGMP_MLD_DEBUG
            print_debug("Debug,query_interval = %x",g_igmp_vlan_config[index]->query_interval);
            #endif
            return IPC_OK;
        }else{
            print_err("  Error, setting IGMP host IP address fails.");            
            return IGMP_HOST_IP_ERR;
        }

    return rc;
}

int igmp_msg_mld_multicast_vlan_set_proxy_query_response(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id, tmp= 0;
    bool ret;
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    unsigned int index;
    char *src_tmp = NULL;
    
    if(NULL == data){

        print_err("==>[Error] igmp_msg_mld_multicast_vlan_set_proxy_version data  = NULL!\n");

        return IPC_ERROR;
    }
    
    msg = (igmp_mld_msg *)data;
    vlan_id = msg->mvlan_id;   
    
    src_tmp = strtok(msg->msg_data, ",");    
    tmp = atoi(src_tmp);
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    print_debug("Debug,query_response = %d",tmp);
    #endif


    if(FALSE == ts_igmp_vlan_id_configure_done(vlan_id, &index)){
        print_err("  Error, IGMP vlan configuration must be created first." );
        return IGMP_MVLAN_INEXIST;
    }
    
    igmp_vlan_p = g_igmp_vlan_config[index];
    if(NULL == igmp_vlan_p){
        print_err("  Error, IGMP vlan configuration must be created first igmp mode.");
        return IGMP_MVLAN_INEXIST;
    }

    if(IGMP_MODE_PROXY != igmp_vlan_p->igmp_mode){
        print_err("  Error, IGMP vlan mode is not proxy.");
        return IGMP_MODE_ERR;
    }
    
    ret = ts_igmprt_interface_modefied_parameter(&router
                , vlan_id
                , IGMP_PROXY_QUERY_RESP
                , tmp);
        if(TRUE == ret){
            igmp_vlan_p->query_response = tmp;
            #ifdef IGMP_MLD_DEBUG
            print_debug("Debug,query_response = %x",g_igmp_vlan_config[index]->query_response);
            #endif
            return IPC_OK;
        }else{
            print_err("  Error, setting IGMP host IP address fails.");       
            return IGMP_HOST_IP_ERR;
        }

    return rc;
}


int igmp_msg_mld_multicast_vlan_set_proxy_robust_var(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id, tmp= 0;
    bool ret;
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    unsigned int index;
    char *src_tmp = NULL;
    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_mld_multicast_vlan_set_proxy_version data  = NULL!\n");
        return IPC_ERROR;
    }
    
    msg = (igmp_mld_msg *)data;
    vlan_id = msg->mvlan_id;   
    
    src_tmp = strtok(msg->msg_data, ",");    
    tmp = atoi(src_tmp);
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    print_debug("Debug,query_response = %d",tmp);
    #endif


    if(FALSE == ts_igmp_vlan_id_configure_done(vlan_id, &index)){
        print_err("  Error, IGMP vlan configuration must be created first." );
        return IGMP_MVLAN_INEXIST;
    }
    
    igmp_vlan_p = g_igmp_vlan_config[index];
    if(NULL == igmp_vlan_p){
        print_err("  Error, IGMP vlan configuration must be created first igmp mode.");
        return IGMP_MVLAN_INEXIST;
    }

    if(IGMP_MODE_PROXY != igmp_vlan_p->igmp_mode){
        print_err("  Error, IGMP vlan mode is not proxy.");
        return IGMP_MODE_ERR;
    }
    
    ret = ts_igmprt_interface_modefied_parameter(&router
                , vlan_id
                , IGMP_PROXY_QUERY_ROBUSTNESS
                , tmp);
        if(TRUE == ret){
            igmp_vlan_p->robust_variant = tmp;
            #ifdef IGMP_MLD_DEBUG
            print_debug("Debug,robust_variant = %x",g_igmp_vlan_config[index]->robust_variant);
            #endif
            return IPC_OK;
        }else{
            print_err("  Error, setting IGMP host IP address fails.");    
            return IGMP_HOST_IP_ERR;
        }

    return rc;
}


int igmp_msg_mld_multicast_vlan_set_proxy_router_ip(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id;
    bool ret;
    unsigned long   ip_address;
    igmp_vlan_config_info *igmp_vlan_p = NULL;
    unsigned int index;
    char *src_ip = NULL;
    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_mld_multicast_vlan_set_proxy_version data  = NULL!\n");
        return IPC_ERROR;
    }
    
    msg = (igmp_mld_msg *)data;
    vlan_id = msg->mvlan_id;   
    
    src_ip = strtok(msg->msg_data, ",");    
    PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(src_ip, ip_address, ip_address);
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    print_debug("Debug,src_ip = %s",src_ip);
    print_debug("Debug,router_ip_address = %x",ip_address);
    #endif


    if(FALSE == ts_igmp_vlan_id_configure_done(vlan_id, &index)){
        print_err("  Error, IGMP vlan configuration must be created first." );
        return IGMP_MVLAN_INEXIST;
    }
    
    igmp_vlan_p = g_igmp_vlan_config[index];
    if(NULL == igmp_vlan_p){
        print_err("  Error, IGMP vlan configuration must be created first igmp mode.");
        return IGMP_MVLAN_INEXIST;
    }
    
    if(IGMP_MODE_PROXY != igmp_vlan_p->igmp_mode){
        print_err("  Error, IGMP vlan mode is not proxy.");
        return IGMP_MODE_ERR;
    }
    
    ret = ts_igmprt_interface_modefied_parameter(&router
                , vlan_id
                , IGMP_PROXY_ROUTER_IP
                , ip_address);
        if(TRUE == ret){
            igmp_vlan_p->router_ip_address = ip_address;
            #ifdef IGMP_MLD_DEBUG
            print_debug("Debug,router_ip_address = %x",g_igmp_vlan_config[index]->router_ip_address);
            #endif
            return IPC_OK;
        }else{
            print_err("  Error, setting IGMP host IP address fails."); 
            return IGMP_HOST_IP_ERR;
        }

    return rc;
}

int igmp_msg_mld_multicast_vlan_get_router_cfg_gropu_count(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id,count = 0;
    igmp_interface_t *ifp = NULL;
    igmp_group_t   *igmpi_groups = NULL;
    
    if(NULL == data){
        print_err("  Error: igmp_msg_groupaddr_vlan_get_config data  = NULL !\n");
        return IPC_ERROR;
    }

    msg = (igmp_mld_msg *)data;

    vlan_id = msg->mvlan_id;   

    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);  
    #endif
    ifp = (igmp_interface_t *)ts_igmprt_interface_lookup_by_vlan((igmp_router_t *)&router, vlan_id);
    if (NULL == ifp){
        #ifdef IGMP_MLD_DEBUG
        print_debug("  Error: No IGMP Snooping interface is created.!\n");
        #endif
        return IGMP_ROUTER_IFP_INEXIST;
    }
    
    for (igmpi_groups = ifp ->igmpi_groups; igmpi_groups; igmpi_groups = igmpi_groups->igmpg_next){
        count++;
        #ifdef IGMP_MLD_DEBUG
        print_debug("Debug,count =%d \r\n",count);
        #endif
    }
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,count = %d",count);  
    #endif

    if(count <= 0)
        return IPC_ERROR;

    

    ipc_ack(resp_mod, cmd, (char *)&count, sizeof(unsigned int), &rc);

    
    return rc;
}


int igmp_msg_mld_multicast_vlan_get_router_config(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id,i,count = 0;
    int shmid;
    void *shm = NULL;
    igmp_interface_t *ifp = NULL;
    igmp_group_t   *igmpi_groups = NULL;
    
    if(NULL == data){
        print_err("  Error: igmp_msg_groupaddr_vlan_get_config data  = NULL !\n");
        return IPC_ERROR;
    }

    msg = (igmp_mld_msg *)data;

    vlan_id = msg->mvlan_id;   

    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);  
    #endif
    ifp = (igmp_interface_t *)ts_igmprt_interface_lookup_by_vlan((igmp_router_t *)&router, vlan_id);
    if (NULL == ifp){
        print_err("  Error: No IGMP Snooping interface is created.!\n");
        return IGMP_ROUTER_IFP_INEXIST;
    }
    
    for (igmpi_groups = ifp ->igmpi_groups; igmpi_groups; igmpi_groups = igmpi_groups->igmpg_next){
        count++;
        #ifdef IGMP_MLD_DEBUG
        print_debug("Debug,count =%d \r\n",count);
        #endif
    }

    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,count = %d",count);  
    #endif

    if(count <= 0)
        return IPC_ERROR;

    shmid = shmget((key_t)KEY_IGMP_ROUTER_CONFIG, sizeof(igmp_group_t)*count, 0666);
    if (shmid == -1){
        print_err("error: shmget fail!\n");
        return IPC_ERROR;
    }   

    shm = shmat(shmid, NULL, 0);
    if (shm == (void *)-1){
        print_err("error: shmat fail!\n");         
        return IPC_ERROR;

    }

    count = 0;
    for (igmpi_groups = ifp ->igmpi_groups; igmpi_groups; igmpi_groups = igmpi_groups->igmpg_next){        
        memcpy(shm+(sizeof(igmp_group_t)*count), igmpi_groups, sizeof(igmp_group_t));
        count++;
        #ifdef IGMP_MLD_DEBUG
        print_debug("Debug,count1 =%d \r\n",count);
        #endif
    }

    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,count = %d",count);  
    #endif

    
    if (shmdt(shm) == -1){
        print_err("error: shmdt fail!\n");
    }
    ipc_ack(resp_mod, cmd, (char *)&count, sizeof(unsigned int), &rc);
    
    return rc;
}

int igmp_msg_mld_get_multicast_all_vlan_config(int resp_mod, int cmd, char *data, int len)
{

    ipc_t rc = IPC_OK;
    igmp_all_vlan_config_info vlan_info;
    int i = 0;
    int shmid = 0;
    void *shm = NULL;

    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_mld_get_multicast_vlan_config_by_vlan_id data  = NULL!\n");
        return IPC_ERROR;
    } 
    
    shmid = shmget((key_t)KEY_IGMP_ALL_VLAN_CONFIG, sizeof(igmp_all_vlan_config_info), IPC_CREAT|0666);
    if (shmid == -1){
        rc = IPC_ERROR;
        print_err("==>[Error] shmget fail!\r\n");
        ipc_ack(resp_mod, cmd, (unsigned char *)&i, sizeof(i), &rc);
        return ERR_MEMORY;               
    }   
    
    shm = (igmp_all_vlan_config_info *)shmat(shmid, NULL, 0);
    if (shm == -1){
        rc = IPC_ERROR;
        print_err("==>[Error] shmget fail!\r\n");
        ipc_ack(resp_mod, cmd, (unsigned char *)&i, sizeof(i), &rc);
        return ERR_MEMORY;        
    }
    else{
        memset(shm, 0x00, sizeof(igmp_all_vlan_config_info));
    }
    
    memset(&vlan_info, 0x00, sizeof(igmp_all_vlan_config_info));

    for(i=0,vlan_info.mvlan_num=0; i<MAX_IGMP_VLANID; i++){
        if(NULL != g_igmp_vlan_config[i]){
            #ifdef IGMP_MLD_DEBUG
            print_debug("i = %d",i);
            #endif
            memcpy(&vlan_info.mvlan_cfg[vlan_info.mvlan_num], g_igmp_vlan_config[i], sizeof(igmp_vlan_config_info));
            vlan_info.mvlan_num++;
        }
    }


    memcpy(shm, &vlan_info, sizeof(igmp_all_vlan_config_info));

    rc = IPC_OK;
    ipc_ack(resp_mod, cmd, (char *)&i, sizeof(i), &rc);
          

    #ifdef IGMP_MLD_DEBUG
    print_debug("num = %d",vlan_info.mvlan_num);
    print_debug("vlan_id = %d",vlan_info.mvlan_cfg[0].igmp_vlan_id);
    print_debug("get_multicast_all_vlan_config done!");
    #endif

     if (shmdt((void *)shm) == -1){
        rc = IPC_ERROR;
        print_err("==>[Error] shmdt fail!\r\n");
    }

    return rc;
   
}





int igmp_msg_mld_multicast_vlan_get_total_conut(int resp_mod, int cmd, char *data, int len)
{   
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int count = 0, i,vlan_id;    
    char *src_tmp = NULL;
    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_mld_multicast_vlan_get_total_conut data  = NULL!\n");
        return IPC_ERROR;
    }

    msg = (igmp_mld_msg *)data;

    src_tmp = strtok(msg->msg_data, ",");    
    if(NULL == src_tmp){
        return IPC_ERROR;
    }

    if(0 == strcmp(src_tmp, "all")){
        for(i=0; i<MAX_IGMP_VLANID; i++)
        {
            if(NULL != g_igmp_groupaddr_vlan_config[i])   
            {
                count++;
            }
        }

    }else{ 
        vlan_id = msg->mvlan_id;       
        for(i=0; i<MAX_IGMP_VLANID; i++)
        {
            if(NULL != g_igmp_groupaddr_vlan_config[i] 
                && vlan_id == g_igmp_groupaddr_vlan_config[i]->igmp_groupadd_vlan_id)
            {
                count++;
            }
        }
    }
    
#ifdef IGMP_MLD_DEBUG
    print_debug("Debug,src_tmp = %s",src_tmp);
    print_debug("Debug,count = %d",count);
#endif

   
    ipc_ack(resp_mod, cmd, (char *)&count, sizeof(count), &rc);

    return rc;
}

int igmp_msg_groupaddr_vlan_config_get(int resp_mod, int cmd, char *data, int len)
{   
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int count = 0, i,vlan_id,chanel_id;    
    char *src_tmp = NULL;
    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_mld_multicast_vlan_get_total_conut data  = NULL!\n");
        return IPC_ERROR;
    }

    msg = (igmp_mld_msg *)data;
    vlan_id = msg->mvlan_id;
    chanel_id = msg->channel_id - 1;
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    print_debug("Debug,chanel_id = %d",chanel_id);
    #endif
 

    if(NULL == g_igmp_groupaddr_vlan_config[chanel_id]){
        return IGMP_GROUP_INEXIST;
    }else{
        ipc_ack(resp_mod, cmd, (char *)g_igmp_groupaddr_vlan_config[chanel_id], 
                    sizeof(igmp_groupaddr_vlan_config_info), &rc);
    }
    
    return rc;
}


int igmp_msg_groupaddr_vlan_all_config_get(int resp_mod, int cmd, char *data, int len)
{

    ipc_t rc = IPC_OK;
    igmp_all_channel_config_info group_info;
    int i = 0;
    int shmid = 0;
    void *shm = NULL;

    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_mld_get_multicast_vlan_config_by_vlan_id data  = NULL!\n");
        return IPC_ERROR;
    } 
    
    shmid = shmget((key_t)KEY_IGMP_ALL_CHANNEL_CONFIG, sizeof(igmp_all_channel_config_info), IPC_CREAT|0666);
    if (shmid == -1){
        rc = IPC_ERROR;
        print_err("==>[Error] shmget fail!\r\n");
        ipc_ack(resp_mod, cmd, (unsigned char *)&i, sizeof(i), &rc);
        return ERR_MEMORY;               
    }   
    
    shm = (igmp_all_channel_config_info *)shmat(shmid, NULL, 0);
    if (shm == -1){
        rc = IPC_ERROR;
        print_err("==>[Error] shmget fail!\r\n");
        ipc_ack(resp_mod, cmd, (unsigned char *)&i, sizeof(i), &rc);
        return ERR_MEMORY;        
    }
    else{
        memset(shm, 0x00, sizeof(igmp_all_channel_config_info));
    }
    
    memset(&group_info, 0x00, sizeof(igmp_all_channel_config_info));

    for(i=0,group_info.channel_num=0; i<MAX_IGMP_VLANID; i++){
        if(NULL != g_igmp_groupaddr_vlan_config[i]){
            #ifdef IGMP_MLD_DEBUG
            print_debug("i = %d",i);
            #endif
            memcpy(&group_info.channel_cfg[i], g_igmp_groupaddr_vlan_config[i], sizeof(igmp_groupaddr_vlan_config_info));
            group_info.channel_num++;
        }
    }


    memcpy(shm, &group_info, sizeof(igmp_all_channel_config_info));

    rc = IPC_OK;
    ipc_ack(resp_mod, cmd, (char *)&i, sizeof(i), &rc);
          

#ifdef IGMP_MLD_DEBUG
    print_debug("num = %d",group_info.channel_num);
    print_debug("vlan_id = %d",group_info.channel_cfg[0].igmp_groupadd_vlan_id);
    print_debug("igmp_groupaddr_vlan_all_config_info done!");
#endif

     if (shmdt((void *)shm) == -1){
        rc = IPC_ERROR;
        print_err("==>[Error] shmdt fail!\r\n");
    }

    return rc;
   
}










int igmp_msg_groupaddr_vlan_config_clear(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id,channel_index;
    unsigned short pon_id, onu_id, prt_id, ch_index;
    igmp_groupaddr_vlan_config_info *igmpaddr_p = NULL;
    igmp_onu_port_config_info *onu_igmp_prt = NULL;
    igmp_onu_port_vlan_channel_info *onu_port_vlan_channel = NULL;
    int ret = 0;

    //Add by sammy@2018/8/21
    char *str1 = NULL;
    char *str2 = NULL;
    
    if(NULL == data){
        print_err("  Error: igmp_msg_groupaddr_vlan_config_cleard data  = NULL !\n");
        return IPC_ERROR;
    }
    msg = (igmp_mld_msg *)data;
    str1 = strtok(msg->msg_data, ",");
    if(0 == strcmp(str1,"name")){
        #ifdef IGMP_MLD_DEBUG
        print_debug("no name start");
        #endif
        str2 = strtok(NULL, ",");
        ret = igmp_check_interface_mcast_chanel_name(str2);
        #ifdef IGMP_MLD_DEBUG
        print_debug("str2 =%s, ret =%d",str2, ret);
        #endif
        if(0 > ret){ 
            print_err("  Error, Get channel id by name fail!");
            return IGMP_GROUP_NO_EXIST;
        }
        channel_index = ret;

    }else{
        #ifdef IGMP_MLD_DEBUG
        print_debug("no channel_index start");
        #endif
        channel_index = msg->channel_id - 1;
    }
    
    igmpaddr_p = g_igmp_groupaddr_vlan_config[channel_index];
    vlan_id = msg->mvlan_id;
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    print_debug("Debug,channel_index = %d",channel_index);
    #endif
    if(NULL==igmpaddr_p)
    {
        #ifdef IGMP_MLD_DEBUG
        print_debug("igmpaddr_p = NULL");
        #endif
        return IGMP_GROUP_NO_EXIST;
    }
    
    if(vlan_id != igmpaddr_p->igmp_groupadd_vlan_id)
    {
        print_err("  Error, the channel id[%d] is not under vlan id[%d].", channel_index, vlan_id);
        return IGMP_GROUP_MVLAN_MISMATCH;
    }
    
    for(pon_id=0; pon_id<IGMP_PON_MAX; pon_id++){
        for(onu_id=0; onu_id<IGMP_PON_ONU_MAX; onu_id++){
            for(prt_id=0; prt_id<MAX_IGMP_ONU_PORT; prt_id++){
                onu_igmp_prt = g_igmp_onu_config[pon_id][onu_id].onu_igmp_port_config[prt_id];
                if(NULL != onu_igmp_prt){
                    for(ch_index=0; ch_index<MAX_IGMP_ONU_PORT_MC_NUM; ch_index++){
                        onu_port_vlan_channel = onu_igmp_prt->onu_port_vlan_channel[ch_index];
                        if(NULL != onu_port_vlan_channel){
                            #ifdef IGMP_MLD_DEBUG
                            print_debug(" channel_id = %d/%d vlan_id=%d"
                                , channel_index+1
                                , onu_port_vlan_channel->channel_id
                                , onu_port_vlan_channel->vlan_id);
                            #endif
                            if(channel_index+1 == onu_port_vlan_channel->channel_id){
                                print_err("  Error: please first delete group address under onu node.");
                                return IGMP_CLEARING_ONU_EXIST;
                            }
                        }
                    }
                }
            }
        }
    }
    ret = igmp_free(igmpaddr_p);
    if(FALSE == ret)
    {   
        print_err("  Fails, group address is null.");
        return IPC_ERROR;
    }else if(TRUE == ret){
        #ifdef IGMP_MLD_DEBUG
         print_debug("FREE Ok");
        #endif
    }   
    g_igmp_groupaddr_vlan_config[channel_index] = NULL;
    return rc;

    
    
}

int igmp_msg_groupaddr_vlan_config_clear_by_mvlan(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id,channel_index,i;
    unsigned short pon_id, onu_id, prt_id, ch_index;
    igmp_groupaddr_vlan_config_info *igmpaddr_p = NULL;
    igmp_onu_port_config_info *onu_igmp_prt = NULL;
    igmp_onu_port_vlan_channel_info *onu_port_vlan_channel = NULL;
    
    if(NULL == data){
        print_err("  Error: igmp_msg_groupaddr_vlan_config_clear_by_mvlan data  = NULL !\n");
        return IPC_ERROR;
    }
    
    msg = (igmp_mld_msg *)data;
    vlan_id = msg->mvlan_id;

       
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    #endif

    for(i=0; i<MAX_IGMP_GROUPADDR; i++)
    {
        igmpaddr_p = g_igmp_groupaddr_vlan_config[i];

        if(NULL != igmpaddr_p
            && vlan_id == igmpaddr_p->igmp_groupadd_vlan_id)
        {
            
            for(pon_id=0; pon_id<IGMP_PON_MAX; pon_id++){
                for(onu_id=0; onu_id<IGMP_PON_ONU_MAX; onu_id++){
                    for(prt_id=0; prt_id<MAX_IGMP_ONU_PORT; prt_id++){
                        onu_igmp_prt = g_igmp_onu_config[pon_id][onu_id].onu_igmp_port_config[prt_id];
                        if(NULL != onu_igmp_prt){
                            for(ch_index=0; ch_index<MAX_IGMP_ONU_PORT_MC_NUM; ch_index++){
                                onu_port_vlan_channel = onu_igmp_prt->onu_port_vlan_channel[ch_index];
                                if(NULL != onu_port_vlan_channel){
                                    if(vlan_id == onu_port_vlan_channel->vlan_id){
                                       print_err("  Error: please first delete group address under onu node.");
                                       return IGMP_CLEARING_ONU_EXIST;
                                    }
                                }
                            }
                        }
                    }
                }
            }
            
        #if 0
            //在释放配置组播组的时候，要删除下面已经建立的组播组
            ifp = (igmp_interface_t *)zon_igmprt_interface_lookup_by_vlan((igmp_router_t *)&router
                    , igmpaddr_p->igmp_groupadd_vlan_id);
            if(NULL != ifp){
                zon_igmp_cli_interface_cleanup(ifp);
            }
        #endif
            
            if(FALSE == igmp_free(igmpaddr_p))
            {
                print_err("  Fails, group address is null.");
                return IPC_ERROR;
            }
            #ifdef IGMP_MLD_DEBUG
            print_debug("Debug,g_igmp_groupaddr_vlan_config[%d] free OK",i);
            #endif

             g_igmp_groupaddr_vlan_config[i] = NULL; 
        }
    }

    return rc;
}


int igmp_msg_groupaddr_vlan_config_clear_all(int resp_mod, int cmd, char *data, int len)
{
    ipc_t rc = IPC_OK;
    unsigned int i;
    igmp_groupaddr_vlan_config_info *igmpaddr_p = NULL;
    
    if(NULL == data){
        print_err("  Error: igmp_msg_groupaddr_vlan_config_clear_all data   = NULL !\n");
        return IPC_ERROR;
    }


    for(i=0; i<MAX_IGMP_GROUPADDR; i++)
    {
        igmpaddr_p = g_igmp_groupaddr_vlan_config[i];
        if(NULL != igmpaddr_p)
        {
            #if 0
            //在释放配置组播组的时候，要删除下面已经建立的组播组
            ifp = (igmp_interface_t *)zon_igmprt_interface_lookup_by_vlan((igmp_router_t *)&router
                    , igmpaddr_p->igmp_groupadd_vlan_id);
            if(NULL != ifp){
                zon_igmp_cli_interface_cleanup(ifp);
            }
            #endif
            
            if(FALSE == igmp_free(igmpaddr_p))
            {
                print_err("  Fails, group address is null.");
                return IPC_ERROR;
            }
            g_igmp_groupaddr_vlan_config[i] = NULL;
            #ifdef IGMP_MLD_DEBUG
            print_debug("Debug,g_igmp_groupaddr_vlan_config[%d] free OK",i);
            #endif
        }
    }

    return rc;
}

int igmp_msg_groupaddr_vlan_set_preview_count(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id,channel_index,preview_count,i;
    igmp_groupaddr_vlan_config_info *igmpaddr_p = NULL;
    
    if(NULL == data){
        print_err("  Error: igmp_msg_groupaddr_vlan_set_preview_count data  = NULL !\n");
        return IPC_ERROR;
    }

    msg = (igmp_mld_msg *)data;
    channel_index = msg->channel_id - 1;
    vlan_id = msg->mvlan_id;
    igmpaddr_p = g_igmp_groupaddr_vlan_config[channel_index];
    preview_count = msg->msg_data[0];
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    print_debug("Debug,channel_index = %d",channel_index);   
    print_debug("Debug,preview_count = %d",preview_count);
    #endif

  if(NULL==igmpaddr_p)
    {   
        print_err("  Error, IGMP channel configuration must be created first.");  
        return IGMP_GROUP_INEXIST;
    }

    igmpaddr_p->igmp_preview_count = preview_count;
  
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,preview_count = %d",g_igmp_groupaddr_vlan_config[channel_index]->igmp_preview_count);
    #endif


    return rc;
}


int igmp_msg_groupaddr_vlan_set_cycle(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id,channel_index,cycle,i;
    igmp_groupaddr_vlan_config_info *igmpaddr_p = NULL;
    char *src_cycle = NULL;
    
    if(NULL == data){
        print_err("  Error: igmp_msg_groupaddr_vlan_set_cycle data  = NULL !\n");
        return IPC_ERROR;
    }

    msg = (igmp_mld_msg *)data;
    channel_index = msg->channel_id - 1;
    vlan_id = msg->mvlan_id;
    igmpaddr_p = g_igmp_groupaddr_vlan_config[channel_index];
    
    src_cycle = strtok(msg->msg_data, ",");    
    cycle = atoi(src_cycle);

    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    print_debug("Debug,channel_index = %d",channel_index);   
    print_debug("Debug,cycle = %d",cycle);
    #endif

    if(NULL==igmpaddr_p)
    {
        print_err("  Error, IGMP channel configuration must be created first.");   
        return IGMP_GROUP_INEXIST;
    }

    igmpaddr_p->igmp_preview_cycle = cycle;
  
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,igmp_preview_cycle = %d",g_igmp_groupaddr_vlan_config[channel_index]->igmp_preview_cycle);
    #endif
    return rc;
}

int igmp_msg_groupaddr_vlan_set_interval(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id,channel_index,interval,i;
    igmp_groupaddr_vlan_config_info *igmpaddr_p = NULL;
    char *src_interval = NULL;
    
    if(NULL == data){
        print_err("  Error: igmp_msg_groupaddr_vlan_set_cycle data  = NULL !\n");
        return IPC_ERROR;
    }

    msg = (igmp_mld_msg *)data;
    channel_index = msg->channel_id - 1;
    vlan_id = msg->mvlan_id;
    igmpaddr_p = g_igmp_groupaddr_vlan_config[channel_index];
    
    src_interval = strtok(msg->msg_data, ",");    
    interval = atoi(src_interval);

    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    print_debug("Debug,channel_index = %d",channel_index);   
    print_debug("Debug,interval = %d",interval);
    #endif

    if(NULL==igmpaddr_p)
    {
        print_err("  Error, IGMP channel configuration must be created first.");   
        return IGMP_GROUP_INEXIST;
    }

    igmpaddr_p->igmp_preview_interval = interval;
  
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,igmp_preview_interval = %d",g_igmp_groupaddr_vlan_config[channel_index]->igmp_preview_interval);
    #endif
    return rc;
}


int igmp_msg_groupaddr_vlan_set_single_time(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id,channel_index,time,i;
    igmp_groupaddr_vlan_config_info *igmpaddr_p = NULL;
    char *src_time = NULL;
    
    if(NULL == data){
        print_err("  Error: igmp_msg_groupaddr_vlan_set_cycle data  = NULL !\n");
        return IPC_ERROR;
    }

    msg = (igmp_mld_msg *)data;
    channel_index = msg->channel_id - 1;
    vlan_id = msg->mvlan_id;
    igmpaddr_p = g_igmp_groupaddr_vlan_config[channel_index];
    
    src_time = strtok(msg->msg_data, ",");    
    time = atoi(src_time);

    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    print_debug("Debug,channel_index = %d",channel_index);   
    print_debug("Debug,single-time = %d",time);
    #endif

    if(NULL==igmpaddr_p)
    {
        print_err("  Error, IGMP channel configuration must be created first.");   
        return IGMP_GROUP_INEXIST;
    }

    igmpaddr_p->igmp_preview_single_time = time;
  
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,igmp_preview_single_time = %d",g_igmp_groupaddr_vlan_config[channel_index]->igmp_preview_single_time);
    #endif
    return rc;
}

int igmp_msg_groupaddr_vlan_set_total_time(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id,channel_index,time,i;
    igmp_groupaddr_vlan_config_info *igmpaddr_p = NULL;
    char *src_time = NULL;
    
    if(NULL == data){
        print_err("  Error: igmp_msg_groupaddr_vlan_set_cycle data  = NULL !\n");
        return IPC_ERROR;
    }

    msg = (igmp_mld_msg *)data;
    channel_index = msg->channel_id - 1;
    vlan_id = msg->mvlan_id;
    igmpaddr_p = g_igmp_groupaddr_vlan_config[channel_index];
    
    src_time = strtok(msg->msg_data, ",");    
    time = atoi(src_time);

    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    print_debug("Debug,channel_index = %d",channel_index);   
    print_debug("Debug,total-time = %d",time);
    #endif

    if(NULL==igmpaddr_p)
    {
        print_err("  Error, IGMP channel configuration must be created first.");   
        return IGMP_GROUP_INEXIST;
    }

    igmpaddr_p->igmp_preview_total_time = time;
  
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,igmp_preview_total_time = %d",g_igmp_groupaddr_vlan_config[channel_index]->igmp_preview_total_time);
    #endif
    return rc;
}



int igmp_msg_groupaddr_vlan_set_preview_reset(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id,channel_index,i;
    unsigned short pon_id, onu_id, prt_id, igmp_index, chnnl_id;
    igmp_groupaddr_vlan_config_info *igmpaddr_p = NULL;
    igmp_onu_port_config_info  *igmp_onu_prt = NULL;
    igmp_onu_port_vlan_channel_info *igmp_onu_port_chnnl = NULL;   
    igmp_groupaddr_vlan_config_info *igmp_gpaddr_config = NULL;
    unsigned char onu_auth_mode;
    
    if(NULL == data){
        print_err("  Error: igmp_msg_groupaddr_vlan_set_cycle data  = NULL !\n");
        return IPC_ERROR;
    }

    msg = (igmp_mld_msg *)data;
    channel_index = msg->channel_id - 1;
    vlan_id = msg->mvlan_id;
    igmpaddr_p = g_igmp_groupaddr_vlan_config[channel_index];
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    print_debug("Debug,channel_index = %d",channel_index);   
    #endif

    if(NULL==igmpaddr_p)
    {
        print_err("  Error, IGMP channel configuration must be created first.");   
        return IGMP_GROUP_INEXIST;
    }
    igmpaddr_p->igmp_preview_reset = ENABLE;

     for(pon_id=0; pon_id<IGMP_PON_MAX; pon_id++){
        for(onu_id=0; onu_id<IGMP_PON_ONU_MAX; onu_id++){
            for(prt_id=0; prt_id<MAX_IGMP_ONU_PORT; prt_id++){
                igmp_onu_prt = g_igmp_onu_config[pon_id][onu_id].onu_igmp_port_config[prt_id];
                if(NULL != igmp_onu_prt){
                    for(igmp_index=0; igmp_index<MAX_IGMP_ONU_PORT_MC_NUM; igmp_index++){
                        if(NULL != igmp_onu_prt->onu_port_vlan_channel[igmp_index]){
                            igmp_onu_port_chnnl = igmp_onu_prt->onu_port_vlan_channel[igmp_index];
                            onu_auth_mode = igmp_onu_port_chnnl->authority_mode;
                            chnnl_id = igmp_onu_port_chnnl->channel_id;
                            igmp_gpaddr_config = g_igmp_groupaddr_vlan_config[chnnl_id-1];
                            if((ONU_IGMP_AUTHORITY_PREVIEW == onu_auth_mode) && (chnnl_id == channel_index+1))
                            {
                                igmp_onu_port_chnnl->timer_single_flag = IGMP_ONU_RUNNING;
                                igmp_onu_port_chnnl->timer_single = 0;
                                igmp_onu_port_chnnl->timer_interval_flag = IGMP_ONU_RUNNING;
                                igmp_onu_port_chnnl->timer_interval = 0;
                                igmp_onu_port_chnnl->timer_total_flag = IGMP_ONU_RUNNING;
                                igmp_onu_port_chnnl->timer_total = 0;
                                igmp_onu_port_chnnl->timer_total_flag = IGMP_ONU_RUNNING;
                                igmp_onu_port_chnnl->timer_total = 0;
                                igmp_onu_port_chnnl->timer_cycle_flag = IGMP_ONU_RUNNING;
                                igmp_onu_port_chnnl->timer_cycle = 0;
                                igmp_onu_port_chnnl->timer_count = 0;
                                igmp_onu_port_chnnl->igmp_set_flag = FALSE;
                            }
                        }
                    }
                }
            }
        }
        
    }
    
    return rc;
}


int igmp_msg_groupaddr_vlan_get_config(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    unsigned int vlan_id,i,count = 0;
    char *src_tmp = NULL;
    int shmid;
    void *shm = NULL;
    char chanel_id[MAX_IGMP_GROUPADDR] = {0};

    
    if(NULL == data){
        print_err("  Error: igmp_msg_groupaddr_vlan_get_config data  = NULL !\n");
        return IPC_ERROR;
    }

    msg = (igmp_mld_msg *)data;
    
    src_tmp = strtok(msg->msg_data, ",");    
    if(NULL == src_tmp){
        return IPC_ERROR;
    }

    if(0 == strcmp(src_tmp, "all")){
        for(i=0; i<MAX_IGMP_VLANID; i++)
        {
            if(NULL != g_igmp_groupaddr_vlan_config[i])   
            {
                count++;
            }
        }

        shmid = shmget((key_t)KEY_IGMP_GROUPADDR_CONFIG, sizeof(igmp_groupaddr_vlan_config_info)*count, 0666);
        if (shmid == -1){
            print_err("error: shmget fail!\n");
            return IPC_ERROR;
        }   

        shm = shmat(shmid, NULL, 0);
        if (shm == (void *)-1){
            print_err("error: shmat fail!\n");    
            return IPC_ERROR;

        }

        count = 0;  
        for(i=0; i<MAX_IGMP_VLANID; i++){
            if(NULL != g_igmp_groupaddr_vlan_config[i])
            {
                memcpy(shm+(sizeof(igmp_groupaddr_vlan_config_info)*count), g_igmp_groupaddr_vlan_config[i], sizeof(igmp_groupaddr_vlan_config_info));
                chanel_id[count] = i;
                count++;
            }
        }
        
        memcpy(shm+(sizeof(igmp_groupaddr_vlan_config_info)*count), chanel_id, sizeof(chanel_id));
                
        ipc_ack(resp_mod, cmd, (char *)&count, sizeof(count), &rc);
        
    }else{ 
        vlan_id = msg->mvlan_id;   

        #ifdef IGMP_MLD_DEBUG
        print_debug("Debug,vlan_id = %d",vlan_id);  
        #endif
        for(i=0; i<MAX_IGMP_VLANID; i++){
            if(NULL != g_igmp_groupaddr_vlan_config[i] 
                && vlan_id == g_igmp_groupaddr_vlan_config[i]->igmp_groupadd_vlan_id)
            {
                count++;
            }
        }
        shmid = shmget((key_t)KEY_IGMP_GROUPADDR_CONFIG, sizeof(igmp_groupaddr_vlan_config_info)*count, 0666);
        if (shmid == -1){
            print_err("error: shmget fail!\n");
            return IPC_ERROR;
        }   

        shm = shmat(shmid, NULL, 0);
        if (shm == (void *)-1){
            print_err("error: shmat fail!\n");        
            return IPC_ERROR;

        }

        count = 0;  
        for(i=0; i<MAX_IGMP_VLANID; i++){
            if(NULL != g_igmp_groupaddr_vlan_config[i] 
                && vlan_id == g_igmp_groupaddr_vlan_config[i]->igmp_groupadd_vlan_id)
            {
                memcpy(shm+(sizeof(igmp_groupaddr_vlan_config_info)*count), g_igmp_groupaddr_vlan_config[i], sizeof(igmp_groupaddr_vlan_config_info));
                chanel_id[count] = i;
                count++;
            }
        }
        memcpy(shm+(sizeof(igmp_groupaddr_vlan_config_info)*count), chanel_id, sizeof(chanel_id));
        ipc_ack(resp_mod, cmd, (char *)&count, sizeof(count), &rc);
        
    }



    if (shmdt(shm) == -1){
        print_err("error: shmdt fail!\n");
    }
    
    return rc;
}



//added by bert.lee
ts_mcast_mld_global_entry_t g_mld_snooping_global_config =  {0};

void mld_snooping_default_init(void)
{
	g_mld_snooping_global_config.mld_snooping_state = TS_DISABLED;

	g_mld_snooping_global_config.entry_header = NULL;

	
}

int mld_snooping_global_config_set_ctrl(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    if(NULL == data){                  
        print_err("==>[Error] igmp_msg_global_config_set data = NULL!\n");        
        return IPC_ERROR;
    }

    
    msg = (igmp_mld_msg *)data;
    
    g_mld_snooping_global_config.mld_snooping_state = (bool)msg->msg_data[0];
    
    print_debug("mld_snooping_state = %d",g_mld_snooping_global_config.mld_snooping_state);
 
    if(ENABLE == g_mld_snooping_global_config.mld_snooping_state){

        rc = bcm_switch_control_set(0, bcmSwitchMldPktToCpu, ENABLE);
        if(rc != BCM_E_NONE){
            print_err("bcmSwitchMldPktToCpu set failed[%d].", rc);
            return IPC_ERROR;
        }
        
        rc = bcm_switch_control_set(0, bcmSwitchMldPktDrop, ENABLE);
        if(rc !=BCM_E_NONE){
            print_err("bcmSwitchMldPktDrop set failed[%d].", rc);
            return IPC_ERROR;
        }
    }else if(DISABLE == g_mld_snooping_global_config.mld_snooping_state){
        
        rc = bcm_switch_control_set(0, bcmSwitchMldPktToCpu, DISABLE);
        if(rc !=BCM_E_NONE){
            print_err("bcmSwitchMldPktToCpu set failed[%d].", rc);
            return IPC_ERROR;
        }

        rc = bcm_switch_control_set(0, bcmSwitchMldPktDrop, DISABLE);
        if(rc !=BCM_E_NONE){
            print_err("bcmSwitchMldPktDrop set failed[%d].", rc);
            return IPC_ERROR;
        }      
    }

    return rc;
    
}



int mld_snooping_global_config_get_ctrl(int resp_mod, int cmd, char *data, int len)
{
    ipc_t rc = IPC_OK;  
    
    if(NULL == data){
        print_err("==>[Error] igmp_msg_global_config_set data = NULL!\n");
        return IPC_ERROR;
    }

    ipc_ack(resp_mod, cmd, (char *)& g_mld_snooping_global_config.mld_snooping_state, sizeof( g_mld_snooping_global_config.mld_snooping_state), &rc);
    
    return rc;
    
}

int igmp_msg_global_config(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    
    msg = (igmp_mld_msg *)data;
    //check data length
    if(len != sizeof(igmp_mld_msg)){
        print_err("unknown length, %d\n", len);
        return IPC_ERR_LEN;
    }
    if(!data){                  
        print_err("==>[Error] data = NULL!");        
        return ERR_POINTER_NULL;
    }

    
    #ifdef IGMP_MLD_DEBUG
    print_debug( "msg->sub_action:%d", msg->sub_action);
    #endif
    switch(msg->sub_action){        
        case CMD_IGMP_SUB_ACT_CTRL_SET:
            rc = igmp_msg_global_config_set_ctrl(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_SUB_ACT_CTRL_GET:
            rc = igmp_msg_global_config_get_ctrl(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_MODE_SET:
            rc = igmp_msg_global_mld_mode_set(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_PROXY_MAC_SET:
            rc = igmp_msg_global_config_set_proxy_macaddr(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_PROXY_MAC_GET:
            rc = igmp_msg_global_config_get_proxy_macaddr(resp_mod, cmd, data, len);
            break;
		case CMD_IGMP_SUB_ACT_MLD_SNOOPING_SET:
			//rc = mld_snooping_global_config_set_ctrl(resp_mod, cmd, data, len);	//masked by YCM @20190304
            break;
		case CMD_IGMP_SUB_ACT_MLD_SNOOPING_GET:
			//rc = mld_snooping_global_config_get_ctrl(resp_mod, cmd, data, len);	//masked by YCM @20190304
            break;
        default:
            print_debug("unknown command, %d\n", msg->sub_action);
            break;
    }
    
    return rc;
    
}


int igmp_msg_mld_multicast_vlan_config(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    
    msg = (igmp_mld_msg *)data;
    //check data length
    if(len != sizeof(igmp_mld_msg)){
        print_err("unknown length, %d\n", len);
        return IPC_ERR_LEN;
    }
    #ifdef IGMP_MLD_DEBUG
    print_debug( "msg->sub_action:%d", msg->sub_action);
    #endif
    switch(msg->sub_action){   
        case CMD_IGMP_SUB_ACT_GET:
            rc = igmp_msg_get_interface_mcast_vlan_config(resp_mod, cmd, data, len);
            break;   
        case CMD_IGMP_MLD_MULTICAST_VLAN_CREAT_CONFIG:
            rc = igmp_msg_mld_get_multicast_vlan_config_creat(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_MULTICAST_VLAN_GET_CONFIG:
            rc = igmp_msg_mld_get_multicast_vlan_config_by_vlan_id(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_MULTICAST_VLAN_SET_CONFIG:
            rc = igmp_msg_mld_set_multicast_vlan_config_by_vlan_id(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_MVLAN_PROXY_VERSION_SET:
            rc = igmp_msg_mld_multicast_vlan_set_proxy_version(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_MVLAN_PROXY_HOST_IP_SET:
            rc = igmp_msg_mld_multicast_vlan_set_proxy_host_ip(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_MVLAN_PROXY_LAST_QUE_INTERVAL_SET:
            rc = igmp_msg_mld_multicast_vlan_set_proxy_lm_que_interval(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_MVLAN_PROXY_QUE_INTERVAL_SET:
            rc = igmp_msg_mld_multicast_vlan_set_proxy_que_interval(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_MVLAN_PROXY_QUE_RESPONSE_SET:
            rc = igmp_msg_mld_multicast_vlan_set_proxy_query_response(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_MVLAN_PROXY_QUE_ROBUST_VAR_SET:
            rc = igmp_msg_mld_multicast_vlan_set_proxy_robust_var(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_MVLAN_PROXY_ROUTER_IP_SET:
            rc = igmp_msg_mld_multicast_vlan_set_proxy_router_ip(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_MVLAN_ROUTER_CFG_GROUP_COUNT_GET:
            rc = igmp_msg_mld_multicast_vlan_get_router_cfg_gropu_count(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_MVLAN_ROUTER_CFG_GROUP_GET:
            rc = igmp_msg_mld_multicast_vlan_get_router_config(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_MULTICAST_ALL_VLAN_GET_CONFIG:
            rc = igmp_msg_mld_get_multicast_all_vlan_config(resp_mod, cmd, data, len);
            break;
	case CMD_IGMP_MLD_MULTICAST_VLAN_DELETE_CONFIG:
            rc = igmp_msg_mld_get_multicast_vlan_config_delete(resp_mod, cmd, data, len);
            break;
        
        default:
            print_debug("unknown command, %d\n", msg->sub_action);
            break;
    }
    
    return rc;
    
}





int igmp_msg_groupaddr_vlan_config(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    
    msg = (igmp_mld_msg *)data;
    //check data length
    if(len != sizeof(igmp_mld_msg)){
        print_err("unknown length, %d\n", len);
        return IPC_ERR_LEN;
    }
    #ifdef IGMP_MLD_DEBUG
    print_debug( "msg->sub_action:%d", msg->sub_action);
    #endif
    switch(msg->sub_action){        
        case CMD_IGMP_MLD_GROUPADDR_VLAN_SET_CONFIG:
            rc = igmp_msg_groupaddr_vlan_config_set(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_GROUPADDR_VLAN_CLEAR_CONFIG:
            rc = igmp_msg_groupaddr_vlan_config_clear(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_GROUPADDR_VLAN_CLEAR_CONFIG_BY_MVLAN:
            rc = igmp_msg_groupaddr_vlan_config_clear_by_mvlan(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_GROUPADDR_VLAN_CLEAR_CONFIG_ALL:
            rc = igmp_msg_groupaddr_vlan_config_clear_all(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_GROUPADDR_VLAN_PREVIEW_COUNT_SET:
            rc = igmp_msg_groupaddr_vlan_set_preview_count(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_GROUPADDR_VLAN_CYCLE_SET:
            rc = igmp_msg_groupaddr_vlan_set_cycle(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_GROUPADDR_VLAN_INTERVAL_SET:
            rc = igmp_msg_groupaddr_vlan_set_interval(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_GROUPADDR_VLAN_SINGLE_TIME_SET:
            rc = igmp_msg_groupaddr_vlan_set_single_time(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_GROUPADDR_VLAN_TOTAL_TIME_SET:
            rc = igmp_msg_groupaddr_vlan_set_total_time(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_GROUPADDR_VLAN_PREVIEW_RESET:
            rc = igmp_msg_groupaddr_vlan_set_preview_reset(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_GROUPADDR_VLAN_CFG_GET:
            rc = igmp_msg_groupaddr_vlan_get_config(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_GROUPADDR_TOTAL_COUNT_GET:
            rc = igmp_msg_mld_multicast_vlan_get_total_conut(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_GROUPADDR_VLAN_GET_CONFIG:
            rc = igmp_msg_groupaddr_vlan_config_get(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_GROUPADDR_VLAN_CFG_GET_ALL:
            rc = igmp_msg_groupaddr_vlan_all_config_get(resp_mod, cmd, data, len);
            break;
            
            

        default:
            print_debug("unknown command, %d\n", msg->sub_action);
            break;
    }
    
    return rc;
    
}




ipc_t igmp_mld_cmd(int resp_mod, int cmd, char *data, int len)
{
    igmp_mld_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    
    msg = (igmp_mld_msg *)data;
    //check data length
    if(len != sizeof(igmp_mld_msg)){
        print_err("unknown length, %d\n", len);
        return IPC_ERR_LEN;
    }
    #ifdef IGMP_MLD_DEBUG
    print_debug("msg->action:%d", msg->action);
    #endif
    switch(msg->action){        
        case CMD_IGMP_MLD_GLOBAL_CONFIG:
            rc = igmp_msg_global_config(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_MULTICAST_VLAN_CONFIG:
            rc = igmp_msg_mld_multicast_vlan_config(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_GROUPADDR_VLAN_CONFIG:
            rc = igmp_msg_groupaddr_vlan_config(resp_mod, cmd, data, len);
            break;
        
        default:
            print_debug("unknown command, %d\n", msg->action);
            break;
    }
    
    return rc;
}

