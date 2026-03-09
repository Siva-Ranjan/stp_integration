/*
* FileName:         mld_mcast_l2.c
* 
* Description:      This software is licensed for use according to the terms 
*                   set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
* 
* Author:           Vincent.Zhu,  Date: 20190808
* 
*/


#include <app_types.h>
#include <err.h>
#include <bcm/switch.h>
#include <bcm/l2.h>
#include <sw_port.h>
#include <mld_conf.h>
#include <switch.h>

extern switch_mng g_switch_data;

char *ts_mld_portbitmap_str[MLD_XGE_LOGIC_MAX]=
{
	"ge0",	//pon1
	"ge1",	//pon2
	"ge2",	//pon3
	"ge3",  //pon4
	"ge4",	//pon5
	"ge5",	//pon6
	"ge6",	//pon7
	"ge7",	//pon8
	"ge8",  //pon9
	"ge14",  //pon10
	"ge15",  //pon11
	"ge16",  //pon12
	"ge9",	//pon13
	"ge17",  //pon14
	"ge18",  //pon15
	"ge19",  //pon16
	////////////////////////
	"ge10",  //ge 1
	"ge11",  //ge 2
	"ge12",  //ge 3
	"ge13",  //ge 4
	"xe0",	//xge 0
	"xe1",	//xge 1 
};


int ts_mld_mcast_l2_addr_add(UINT8 *mac_str, UINT16 vlanId, int group_id)
{
    int rv = EXIT_OK;
    bcm_l2_addr_t l2_addr;

	MLD_DEBUG("mac = %02x:%02x:%02x:%02x:%02x:%02x, vlan = %d group_id = 0x%x(%d)"
				, mac_str[0], mac_str[1], mac_str[2]
				, mac_str[3], mac_str[4], mac_str[5]
				,vlanId
				,group_id,group_id);

    rv = bcm_l2_addr_get(TS_UNIT, mac_str, vlanId, &l2_addr);
    if(0 == rv && l2_addr.l2mc_group == group_id){
        return 0;
    }
    
    bcm_l2_addr_t_init(&l2_addr, mac_str, vlanId);
    
    l2_addr.flags = BCM_L2_STATIC;
    l2_addr.l2mc_group = group_id;
    
    rv = bcm_l2_addr_add(TS_UNIT, &l2_addr);
    if(rv != 0){
        print_err("==>[Error] bcm_l2_addr_add fail, rv = %d!", rv);
        return rv;
    }

    return 0;
}

int ts_mld_mcast_l2_addr_del(UINT8 *mac_str, UINT16 vlanId)
{
    int rv = EXIT_OK;
    bcm_l2_addr_t l2_addr;

    rv = bcm_l2_addr_get(TS_UNIT, mac_str, vlanId, &l2_addr);
    if(BCM_E_NOT_FOUND == rv){
        return 0;
    }

    rv = bcm_l2_addr_delete(TS_UNIT, mac_str, vlanId);
    if(rv != 0){
        print_err("==>[Error] bcm_l2_addr_delete fail, rv = %d!", rv);
        return rv;
    }

    return 0;
}


int ts_mld_mcast_l2_create_group(int *group_id)
{
    int rv = 0;
    
    rv = bcm_multicast_create(TS_UNIT, BCM_MULTICAST_TYPE_VLAN, group_id);
    if(rv != 0){
        print_err("==>[Error] bcm_multicast_create failed rv = %d!", rv);
        return rv;
    }

    return 0;
}

int ts_mld_mcast_l2_destroy_group(int group_id)
{
    int rv = 0;

    rv = bcm_multicast_destroy(TS_UNIT, group_id);
    if(rv != 0){
        print_err("==>[Error] group_id = 0x%x(%d), rv = %d!", group_id, group_id, rv);
        return rv;
    }

    return 0;
}


int ts_mld_mcast_l2_member_port_add(int group_id, unsigned int phy_portId)
{
    int rv = 0;
    bcm_gport_t gport;
    int encap_id;
    int pon_portId;
    bcm_gport_t vlan_port_id;

    MLD_DEBUG("group_id = 0x%x(%d)  phy_portId = %d",group_id,group_id,phy_portId);
    
    pon_portId = if_sw_to_panel(phy_portId);
    vlan_port_id = ts_sw_mcast_vport_id_get(pon_portId);

    BCM_GPORT_LOCAL_SET(gport, phy_portId);

    rv = bcm_multicast_vlan_encap_get(TS_UNIT, group_id, gport, vlan_port_id, &encap_id);
    if(rv != 0){
        print_err("==>[Error] bcm_multicast_vlan_encap_get fail, rv = %d!", rv);
        return rv;
    }

    rv = bcm_multicast_egress_add(TS_UNIT, group_id, gport, encap_id);
    if(rv != 0){
        print_err("==>[Error] bcm_multicast_egress_add fail, group_id = 0x%x(%d), pon_portId = %d, phy_portId = %d, rv = %d!", group_id, group_id, pon_portId, phy_portId, rv);
        return rv;
    }

    return 0;
}


int ts_mld_mcast_l2_member_port_del(int group_id, unsigned int phy_portId)
{
    int rv = 0;
    bcm_gport_t gport;
    int encap_id;
	int pon_portId;
    bcm_gport_t vlan_port_id;    
    
	pon_portId = if_sw_to_panel(phy_portId);
    vlan_port_id = ts_sw_mcast_vport_id_get(pon_portId);

    BCM_GPORT_LOCAL_SET(gport, phy_portId);

    rv = bcm_multicast_vlan_encap_get(TS_UNIT, group_id, gport, vlan_port_id, &encap_id);
    if(rv != 0){
        print_err("==>[Error] bcm_multicast_vlan_encap_get fail, rv = %d!", rv);
        return rv;
    }

    rv = bcm_multicast_egress_delete(TS_UNIT, group_id, gport, encap_id);
    if(rv != 0){
        print_err("==>[Error] bcm_multicast_egress_delete fail, group_id = 0x%x(%d), pon_portId = %d, phy_portId = %d, rv = %d!", group_id, group_id, pon_portId, phy_portId, rv);
        return rv;
    }

    return 0;
}


bool ts_mld_get_port_status(const unsigned int port_flag, int port_num)
{
    u32_t phy_port_id = 0, link = 0;
    char port_str[64] = {0};

	if(0x01 != ((port_flag >> (port_num-1)) & 0x01) )
	{	
//		MLD_DEBUG("port[%d] flag is not set",port_num);
		return FALSE;
	}
	phy_port_id = if_panel_to_sw(port_num);
	bcm_port_link_status_get(0, phy_port_id, &link);
	if(PORT_STATUS_LINK_UP != link){
		MLD_DEBUG("port[%d] is not link",port_num);
		return FALSE;
	}

	convert_port_index_to_str(port_str,port_num);	
	MLD_DEBUG("port[%d] (%s)is ready", port_num, port_str);

	return TRUE;
		
}

char *ts_mld_get_portbitmap_str(int port)
{
	if( port < MLD_PON_MIN 
		|| port > MLD_XGE_LOGIC_MAX)
		return NULL;

	return ts_mld_portbitmap_str[port-1];
}


/*check port vlan configuration*/
bool ts_mld_port_is_vlan_member(int port, unsigned short vlan)
{
	if( oltport_is_member(port, g_switch_data.vlan.vlan_tab[vlan-1].tagged_pbmp))
	{
		return TRUE;
	}

	return FALSE;
}

bool ts_mld_port_is_vlan_untag(int port, unsigned short vlan)
{
	if(oltport_is_member(port, g_switch_data.vlan.vlan_tab[vlan-1].untagged_pbmp))
	{
		return TRUE;
	}

	return FALSE;
}






#if 0

int ts_mld_mcast_l2_port_add(struct mld2_grec *grec, unsigned int phy_port, uint16 vlanId)
{
    int rv = 0;
    ts_mld_mcastAddr_entry_s *mcastAddrEntry;
    int group_id;
    UINT8 isExist = FALSE;
	char mac_str[MAC_ADDR_SIZE];
	UINT8 pon_portId;
	
	ts_mld_convert_ipv6_mca_to_mac(&grec->grec_mca, mac_str);
	
    mcastAddrEntry = ts_mld_searchMcastAddrEntry_by_mac_vid(mac_str, vlanId);
    if(mcastAddrEntry){
        group_id = mcastAddrEntry->group;
        isExist = TRUE;
    }
    else{
		/*create group */
		rv = bcm_multicast_create(TS_UNIT, BCM_MULTICAST_TYPE_VLAN, &group_id);
		if(rv != 0){
			print_err("==>[Error] bcm_multicast_create fail, group_id = %d, rv = %d!", group_id, rv);
			return rv;
		}
    }

	MLD_DEBUG("bcm_multicast_create success. mac = %02x:%02x:%02x:%02x:%02x:%02x, vlan = %d group_id = 0x%x/%d"
				, mac_str[0], mac_str[1], mac_str[2]
				, mac_str[3], mac_str[4], mac_str[5]
				,vlanId
				,group_id,group_id);

	/*add multicast mac address */
    rv = ts_mld_mcast_l2_addr_add(mac_str, vlanId, group_id);
    if(rv != 0){
        print_err("==>[Error] ts_mld_mcast_l2_addr_add fail, mac = %02x:%02x:%02x:%02x:%02x:%02x, vlanId = %d, group_id = %d, rv = %d!"
                    , mac_str[0], mac_str[1], mac_str[2]
                    , mac_str[3], mac_str[4], mac_str[5]
                    , vlanId, group_id, rv);
        return rv;
    }
    
	pon_portId = if_sw_to_panel(phy_port);
    if(TRUE == isExist){
        if(!TS_MLD_PON_IS_MCAST_MEMBER_PORT(mcastAddrEntry, pon_portId)){
            rv = ts_mld_mcast_member_port_add(group_id, pon_portId);
            if(rv != 0){
                print_err("==>[Error] mcast_member_port_add fail, mac = %02x:%02x:%02x:%02x:%02x:%02x, vlanId = %d, group = %d, phy_port = %d, pon_portId = %d, rv = %d!"
							, mac_str[0], mac_str[1], mac_str[2]
							, mac_str[3], mac_str[4], mac_str[5]
                            , vlanId, group_id, phy_port, pon_portId, rv);
                return rv;
            }
            TS_MLD_MCAST_MEMBER_PORT_ADD(mcastAddrEntry, pon_portId);
        }
    }
    else{
        rv = ts_mld_mcast_member_port_add(group_id, pon_portId);
        if(rv != 0){
            print_err("==>[Error] mcast_member_port_add fail, mac = %02x:%02x:%02x:%02x:%02x:%02x, vlanId = %d, group = %d, phy_port = %d, pon_portId = %d, rv = %d!"
						, mac_str[0], mac_str[1], mac_str[2]
						, mac_str[3], mac_str[4], mac_str[5]
                        , vlanId, group_id, phy_port, pon_portId, rv);
            return rv;
        }
        mcastAddrEntry = ts_mld_allocateMcastAddrEntry();
        if(!mcastAddrEntry)
            return ERR_NO_RESOURCE;

        mcastAddrEntry->vlanId = vlanId;
        memcpy(mcastAddrEntry->mac, mac_str, 6);
        mcastAddrEntry->group = group_id;
        TS_MLD_MCAST_MEMBER_PORT_ADD(mcastAddrEntry, pon_portId);
        ts_mld_linkMcastAddrEntry(mcastAddrEntry);
        
    }

    return 0;

}

#endif


#if 0
ts_mld_mcastAddr_table_t g_mld_mcastAddrTable = {0};

ts_mld_mcastAddr_entry_s *ts_mld_allocateMcastAddrEntry(void)
{
    UINT16 index;

    for(index = 0; index < MLD_MCAST_TABLE_MAX_NUM; index++){
        if(TRUE != g_mld_mcastAddrTable.entry[index].valid){
            return &g_mld_mcastAddrTable.entry[index];
        }
    }

    print_err("==>[Error] no resource");
    return NULL;
}

void ts_mld_linkMcastAddrEntry(ts_mld_mcastAddr_entry_s *mcastAddrEntry)
{
    mcastAddrEntry->valid = TRUE;
    g_mld_mcastAddrTable.num++;

}

void ts_mld_clearMcastAddrEntry(ts_mld_mcastAddr_entry_s *mcastAddrEntry)
{
    memset(mcastAddrEntry, 0x00, sizeof(ts_mld_mcastAddr_entry_s));
}

void ts_mld_deleteMcastAddrEntry(ts_mld_mcastAddr_entry_s *mcastAddrEntry)
{
    if(FALSE == mcastAddrEntry->valid)
        return;
    
    ts_mld_clearMcastAddrEntry(mcastAddrEntry);
    if(g_mld_mcastAddrTable.num > 0)
        g_mld_mcastAddrTable.num--;
}

void ts_mld_deleteMcastAddrEntryList(void)
{
    memset(&g_mld_mcastAddrTable, 0x00, sizeof(ts_mld_mcastAddr_table_t));
}

ts_mld_mcastAddr_entry_s *ts_mld_searchMcastAddrEntry_by_mac_vid(UINT8 *mac, UINT16 vid)
{
    ts_mld_mcastAddr_entry_s *mcastAddrEntry;
    UINT16 index, num = 0, total_num;

    total_num = g_mld_mcastAddrTable.num;
    for(index = 0, num = 0; index < MLD_MCAST_TABLE_MAX_NUM; index++){
        if(num >= total_num)
            return NULL;
        mcastAddrEntry = &g_mld_mcastAddrTable.entry[index];
        if(TRUE != mcastAddrEntry->valid)
            continue;

        if(!memcmp(mcastAddrEntry->mac, mac, 6) && mcastAddrEntry->vlanId == vid){
            return mcastAddrEntry;
        }
        num++;
    }

    return NULL;
}

#endif



