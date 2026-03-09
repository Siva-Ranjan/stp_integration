/*
******************************************
* Author: Mandy.yang
* Date  : 2019-7-2
******************************************
*/


#include "sw_zebra_route.h"
#include "sw_msg_q.h"
#include <err.h>
#include "sw_bound.h"
#include <log.h>
#include <sw_l3_route.h>
#include <tsapp_macros.h>
#include <ipc_global.h>
#include <bcm/multicast.h>


static sw_zebraRouteCfg_table_t g_zebraRouteCfgTable = {0};
static sw_zebraRouteV6Cfg_table_t g_zebraRouteV6CfgTable = {0};



//////////////////////////////////////////
//zebraRoute

sw_zebraRouteCfg_table_t *ts_sw_core_get_zebraRouteCfgTable(void)
{
    return &g_zebraRouteCfgTable;
}

sw_zebraRouteCfg_entry_t *ts_allocateZebraRouteCfgEntry(void)
{
    UINT16 index;

    for(index = 0; index < TS_ZEBRA_ROUTE_MAX_NUM; index++){
        if(TRUE != g_zebraRouteCfgTable.entry[index].valid){
            return &g_zebraRouteCfgTable.entry[index];
        }
    }

    print_err("==>[Error] no resource");
    return NULL;
}

void ts_linkZebraRouteCfgEntry(sw_zebraRouteCfg_entry_t *zebraRouteCfgEntry)
{
    zebraRouteCfgEntry->valid = TRUE;
    g_zebraRouteCfgTable.num++;

}

void ts_clearZebraRouteCfgEntry(sw_zebraRouteCfg_entry_t *zebraRouteCfgEntry)
{
    memset(zebraRouteCfgEntry, 0x00, sizeof(sw_zebraRouteCfg_entry_t));
}

void ts_deleteZebraRouteCfgEntry(sw_zebraRouteCfg_entry_t *zebraRouteCfgEntry)
{
    if(FALSE == zebraRouteCfgEntry->valid)
        return;
    
    ts_clearZebraRouteCfgEntry(zebraRouteCfgEntry);
    if(g_zebraRouteCfgTable.num > 0)
        g_zebraRouteCfgTable.num--;

}

void ts_deleteZebraRouteCfgEntryList(void)
{
    int rv = 0;
    sw_zebraRouteCfg_entry_t *zebraRouteCfgEntry;
    UINT16 index, num = 0, total_num;

    total_num = g_zebraRouteCfgTable.num;
    
    for(index = 0, num = 0; index < TS_ZEBRA_ROUTE_MAX_NUM; index++){
        if(num >= total_num)
            return ;

        zebraRouteCfgEntry = &g_zebraRouteCfgTable.entry[index];
        if(TRUE != zebraRouteCfgEntry->valid)
            continue;
        
        rv = sw_ip_static_route_l3_route_del_2(zebraRouteCfgEntry->destIp, zebraRouteCfgEntry->mask, 0);
        if(rv != 0){
            print_err("==>[Error] l3_route_del_2 fail, destIp = 0x%08x, mask = 0x%08x, rv = %d!", zebraRouteCfgEntry->destIp, zebraRouteCfgEntry->mask, rv);
            continue;
        }

        ts_deleteZebraRouteCfgEntry(zebraRouteCfgEntry);

        num++;
    }

}

sw_zebraRouteCfg_entry_t *ts_searchZebraRouteCfgEntry_by_destIp_mask(UINT32 destIp, UINT32 mask)
{
    sw_zebraRouteCfg_entry_t *zebraRouteCfgEntry;
    UINT16 index, num = 0, total_num;

    total_num = g_zebraRouteCfgTable.num;

    for(index = 0, num = 0; index < TS_ZEBRA_ROUTE_MAX_NUM; index++){
        if(num >= total_num)
            return NULL;
        zebraRouteCfgEntry = &g_zebraRouteCfgTable.entry[index];
        if(TRUE != zebraRouteCfgEntry->valid)
            continue;

        if(zebraRouteCfgEntry->destIp == destIp && zebraRouteCfgEntry->mask == mask){
            return zebraRouteCfgEntry;
        }
        num++;
    }

    return NULL;
}

int sw_zebra_route_handler()
{
    int rv = 0;
    sw_zebraRouteCfg_table_t *p_zebraRouteCfgTable;
    sw_zebraRouteCfg_entry_t *zebraRouteCfgEntry;
    UINT16 i, index;
    sw_arpTable_entry_t *arpTableEntry;
    UINT8 nextHop_mac[6];
    UINT8 phy_portId;   
    UINT16 num;
    UINT32  destIp, mask, nextHop;
    UINT16  if_vlan;
    int intf;

    p_zebraRouteCfgTable = ts_sw_core_get_zebraRouteCfgTable();
    num = p_zebraRouteCfgTable->num;
    
    for(i = 0, index = 0; i < TS_ZEBRA_ROUTE_MAX_NUM; i++){
        if(index >= num)  break;
        zebraRouteCfgEntry = &p_zebraRouteCfgTable->entry[i];
        if(TRUE != zebraRouteCfgEntry->valid) continue;
        index++;

        nextHop = zebraRouteCfgEntry->nextHop;
        if_vlan = zebraRouteCfgEntry->if_vlan;
        destIp =zebraRouteCfgEntry->destIp;
        mask = zebraRouteCfgEntry->mask;
        intf = zebraRouteCfgEntry->intf;
        
        arpTableEntry = ts_searchArpTableEntry_by_ip_ifvlan(nextHop, if_vlan);
        if(arpTableEntry){
            rv = ts_sw_get_phyPortId_by_mac_vlan(arpTableEntry->mac, if_vlan, &phy_portId);
            if(0 == rv)
                arpTableEntry->phy_portId = phy_portId;
            else
                phy_portId = arpTableEntry->phy_portId;
            memcpy(nextHop_mac, arpTableEntry->mac, 6);
            goto ADD_OR_UPDATE_ROUTE;
        }

        rv = ts_sw_arp_get_mac(if_vlan, nextHop, nextHop_mac);
        if(rv != 0) continue;
        
        rv = ts_sw_get_phyPortId_by_mac_vlan(nextHop_mac, if_vlan, &phy_portId);
        if(rv != 0) continue;

        arpTableEntry = ts_allocateArpTableEntry();
        if(!arpTableEntry) break;
        
        arpTableEntry->ip = nextHop;
        memcpy(arpTableEntry->mac, nextHop_mac, 6);
        arpTableEntry->if_vlan = if_vlan;
        arpTableEntry->phy_portId = phy_portId;
        arpTableEntry->time = TS_ARP_TABLE_AGING_TIME;
        ts_linkArpTableEntry(arpTableEntry);

        ADD_OR_UPDATE_ROUTE:
        
        rv = ts_sw_update_hw_route_table(destIp, mask, nextHop, nextHop_mac, intf, phy_portId, 0);
        if(rv != 0){
            zebraRouteCfgEntry->status = FALSE;
        }
        else{
            zebraRouteCfgEntry->status = TRUE;
        }

    }

    return 0;
}

static int g_ospf_SPFR_mcastGroup = 0;
static int g_ospf_DR_mcastGroup = 0;

int sw_ospf_mcast_group_create()
{
    int rv;
    
    rv = bcm_multicast_create(TS_UNIT, BCM_MULTICAST_TYPE_VLAN, &g_ospf_SPFR_mcastGroup);
    if(rv != 0){
        fprintf(stderr, "==>%s():[Error] rv = %d!\r\n", __func__, rv);
        return rv;
    }

    rv = bcm_multicast_create(TS_UNIT, BCM_MULTICAST_TYPE_VLAN, &g_ospf_DR_mcastGroup);
    if(rv != 0){
        fprintf(stderr, "==>%s():[Error] rv = %d!\r\n", __func__, rv);
        return rv;
    }

    return 0;
}

int sw_ospf_mcast_group_init()
{
    int rv = 0;
    int portId;
    int phy_portId;
    bcm_gport_t gport = 0;
    int encap_id = -1;

    sw_ospf_mcast_group_create();

    for(portId = 1; portId <= SYS_UPLINK_PORT_MAX; portId++){
        phy_portId = geif_panel_to_sw(portId);
        BCM_GPORT_LOCAL_SET(gport, phy_portId);

        rv = bcm_multicast_egress_add(TS_UNIT, g_ospf_SPFR_mcastGroup, gport, encap_id);
        if(rv != 0){
            print_err("==>[Error]<SPFR> portId = %d, phy_portId = %d, rv = %d!", portId, phy_portId, rv);
            //return rv;
        }
        rv = bcm_multicast_egress_add(TS_UNIT, g_ospf_DR_mcastGroup, gport, encap_id);
        if(rv != 0){
            print_err("==>[Error]<DR> portId = %d, phy_portId = %d, rv = %d!", portId, phy_portId, rv);
            //return rv;
        }
    }

    return 0;
}

int sw_ospf_mcast_l2_addr_add(UINT16 vlanId)
{
    int rv = 0;
    UINT8 mac[6] = {0x01,0x00,0x5e,0x00,0x00,0x05};

    rv = ts_sw_mcast_l2_addr_add(mac, vlanId, g_ospf_SPFR_mcastGroup);
    if(rv != 0)
        print_err("==>[Error]<SPFR> vlanId = %d, rv = %d!", vlanId, rv);
    
    mac[5] = 0x06;
    rv = ts_sw_mcast_l2_addr_add(mac, vlanId, g_ospf_DR_mcastGroup);
    if(rv != 0)
        print_err("==>[Error]<DR> vlanId = %d, rv = %d!", vlanId, rv);

    return rv;
}


int sw_ospf_init()
{
    int rv = 0;
    
    sw_ospf_mcast_group_init();
    ts_sw_ospf_packet_to_netif();

    return rv;
}


static int g_ospfv3_mcastGroup = 0;

int sw_ospfv3_mcast_group_create()
{
    int rv;
    
    rv = bcm_multicast_create(TS_UNIT, BCM_MULTICAST_TYPE_VLAN, &g_ospfv3_mcastGroup);
    if(rv != 0){
        fprintf(stderr, "==>%s():[Error] rv = %d!\r\n", __func__, rv);
        return rv;
    }

    return 0;
}

int sw_ospfv3_mcast_group_init()
{
    int rv = 0;
    int portId;
    int phy_portId;
    bcm_gport_t gport = 0;
    int encap_id = -1;

    sw_ospfv3_mcast_group_create();

    for(portId = 1; portId <= SYS_UPLINK_PORT_MAX; portId++){
        phy_portId = geif_panel_to_sw(portId);
        BCM_GPORT_LOCAL_SET(gport, phy_portId);

        rv = bcm_multicast_egress_add(TS_UNIT, g_ospfv3_mcastGroup, gport, encap_id);
        if(rv != 0){
            print_err("==>[Error]<OSPFV3> portId = %d, phy_portId = %d, rv = %d!", portId, phy_portId, rv);
            //return rv;
        }
    }

    return 0;
}

int sw_ospfv3_mcast_l2_addr_add(UINT16 vlanId)
{
    int rv = 0;
    UINT8 mac[6] = {0x33,0x33,0x00,0x00,0x00,0x05};
    rv = ts_sw_mcast_l2_addr_add(mac, vlanId, g_ospfv3_mcastGroup);
    if(rv != 0)
        print_err("==>[Error]<OSPFV3> vlanId = %d, rv = %d!", vlanId, rv);
    
    return rv;
}


int sw_ospfv3_init()
{
    int rv = 0;
    
    sw_ospfv3_mcast_group_init();
    ts_sw_ospfv3_packet_to_netif();

    return rv;
}



static int g_rip_mcastGroup = 0;

int sw_rip_mcast_group_create()
{
    int rv;
    
    rv = bcm_multicast_create(TS_UNIT, BCM_MULTICAST_TYPE_VLAN, &g_rip_mcastGroup);
    if(rv != 0){
        fprintf(stderr, "==>%s():[Error] rv = %d!\r\n", __func__, rv);
        return rv;
    }

    return 0;
}

int sw_rip_mcast_group_init()
{
    int rv = 0;
    int portId;
    int phy_portId;
    bcm_gport_t gport = 0;
    int encap_id = -1;

    sw_rip_mcast_group_create();

    for(portId = 1; portId <= SYS_UPLINK_PORT_MAX; portId++){
        phy_portId = geif_panel_to_sw(portId);
        BCM_GPORT_LOCAL_SET(gport, phy_portId);

        rv = bcm_multicast_egress_add(TS_UNIT, g_rip_mcastGroup, gport, encap_id);
        if(rv != 0){
            print_err("==>[Error]<RIP> portId = %d, phy_portId = %d, rv = %d!", portId, phy_portId, rv);
            //return rv;
        }
    }

    return 0;
}

int sw_rip_mcast_l2_addr_add(UINT16 vlanId)
{
    int rv = 0;
    UINT8 mac[6] = {0x01,0x00,0x5e,0x00,0x00,0x09};
    rv = ts_sw_mcast_l2_addr_add(mac, vlanId, g_rip_mcastGroup);
    if(rv != 0)
        print_err("==>[Error]<SPFR> vlanId = %d, rv = %d!", vlanId, rv);
    
    return rv;
}


int sw_rip_init()
{
    int rv = 0;
    
    sw_rip_mcast_group_init();
    ts_sw_rip_packet_to_netif();

    return rv;
}


static int g_ripng_mcastGroup = 0;

int sw_ripng_mcast_group_create()
{
    int rv;
    
    rv = bcm_multicast_create(TS_UNIT, BCM_MULTICAST_TYPE_VLAN, &g_ripng_mcastGroup);
    fprintf(stderr, "sw_ripng_mcast_group_create g_ripng_mcastGroup = %d\r\n",g_ripng_mcastGroup);
    if(rv != 0){
        fprintf(stderr, "==>%s():[Error] rv = %d!\r\n", __func__, rv);
        return rv;
    }

    return 0;
}

int sw_ripng_mcast_group_init()
{
    int rv = 0;
    int portId;
    int phy_portId;
    bcm_gport_t gport = 0;
    int encap_id = -1;

    sw_ripng_mcast_group_create();

    for(portId = 1; portId <= SYS_UPLINK_PORT_MAX; portId++){
        phy_portId = geif_panel_to_sw(portId);
        BCM_GPORT_LOCAL_SET(gport, phy_portId);

        rv = bcm_multicast_egress_add(TS_UNIT, g_ripng_mcastGroup, gport, encap_id);
        if(rv != 0){
            print_err("==>[Error]<RIPNG> portId = %d, phy_portId = %d, rv = %d!", portId, phy_portId, rv);
            //return rv;
        }
    }

    return 0;
}

int sw_ripng_mcast_l2_addr_add(UINT16 vlanId)
{
    int rv = 0;
    UINT8 mac[6] = {0x33,0x33,0x00,0x00,0x00,0x09};
    fprintf(stderr,"sw_ripng_mcast_group_create g_ripng_mcastGroup = %d\r\n",g_ripng_mcastGroup);
    rv = ts_sw_mcast_l2_addr_add(mac, vlanId, g_ripng_mcastGroup);
    if(rv != 0)
        print_err("==>[Error]<RIPNG> vlanId = %d, rv = %d!", vlanId, rv);
    
    return rv;
}


int sw_ripng_init()
{
    int rv = 0;
    
    sw_ripng_mcast_group_init();
    ts_sw_ripng_packet_to_netif();

    return rv;
}



/////////////////////////////////////////////////////////////////////////////////////
//msq queue cmd

int sw_cmd_zebra_route_add(int module,sw_zebra_route_t *sw_route)
{
    int rv = EXIT_OK;
    sw_zebraRouteCfg_entry_t *zebraRouteCfgEntry;
    sw_inbandCfg_entry_t *inbandCfgEntry;
    UINT32 destIp, mask, nextHop;
    struct in_addr ip_temp;

    print_debug("\r\n***************[SWITCH] ROUTE ADD START ***************\r\n");
    print_debug("==> prefix = %s, prefixlen = %d\r\n", inet_ntoa (sw_route->prefix4), sw_route->prefixlen);
    print_debug("==> nexthop = %s\r\n", inet_ntoa (sw_route->nexthop));

    destIp = ntohl(sw_route->prefix4.s_addr);
    ts_masklen2ip (sw_route->prefixlen, &ip_temp);
    mask = ntohl(ip_temp.s_addr);
    nextHop = ntohl(sw_route->nexthop.s_addr);

    zebraRouteCfgEntry = ts_searchZebraRouteCfgEntry_by_destIp_mask(destIp, mask);
    if(zebraRouteCfgEntry){
        print_warn("==>[Warning] destIp = 0x%08x, mask = 0x%08x, exist!", destIp, mask);
        return ERR_EXIST;
    }

    inbandCfgEntry = ts_searchInbandCfgEntry_by_subnet(nextHop);
    if(!inbandCfgEntry){
        print_warn("==>[Warning] nextHop = 0x%08x, vlan ip not exist!", nextHop);
        return SW_CORE_RT_IP_TO_INBAND_VLAN_NOT_FOUND;
    }

    zebraRouteCfgEntry = ts_allocateZebraRouteCfgEntry();
    if(!zebraRouteCfgEntry){
        print_warn("==>[Warning] no resource!");
        return ERR_NO_RESOURCE;
    }
        

    zebraRouteCfgEntry->module = module;
    zebraRouteCfgEntry->destIp = destIp;
    zebraRouteCfgEntry->mask = mask;
    zebraRouteCfgEntry->nextHop = nextHop;
    zebraRouteCfgEntry->if_vlan = inbandCfgEntry->vid;
    zebraRouteCfgEntry->intf = inbandCfgEntry->intf;

    ts_linkZebraRouteCfgEntry(zebraRouteCfgEntry);

    print_debug("\r\n***************[SWITCH] ROUTE ADD END ***************\r\n");

    return EXIT_OK;
}

int sw_cmd_zebra_route_del(sw_zebra_route_t *sw_route)
{
    int rv = EXIT_OK;
    sw_zebraRouteCfg_entry_t *zebraRouteCfgEntry;
    UINT32 destIp, mask, nextHop;
    struct in_addr ip_temp;

    print_debug("\r\n***************[SWITCH] ROUTE DEL START ***************\r\n");
    print_debug("==> prefix = %s, prefixlen = %d\r\n", inet_ntoa (sw_route->prefix4), sw_route->prefixlen);

    destIp = ntohl(sw_route->prefix4.s_addr);
    ts_masklen2ip (sw_route->prefixlen, &ip_temp);
    mask = ntohl(ip_temp.s_addr);

    zebraRouteCfgEntry = ts_searchZebraRouteCfgEntry_by_destIp_mask(destIp, mask);
    if(!zebraRouteCfgEntry){
        print_warn("==>[Warning] destIp = 0x%08x, mask = 0x%08x, not exist!", destIp, mask);
        return ERR_NOT_EXIST;
    }

    rv = sw_ip_static_route_l3_route_del_2(destIp, mask, 0);
    if(rv != 0){
        print_err("==>[Error] l3_route_del_2 fail, destIp = 0x%08x, mask = 0x%08x, rv = %d!", destIp, mask, rv);
        return rv;
    }

    ts_deleteZebraRouteCfgEntry(zebraRouteCfgEntry);

    print_debug("\r\n***************[SWITCH] ROUTE DEL END ***************\r\n");

    return EXIT_OK;
}





/////////////////////////////////////////////////////////////////////////////////////
//ipc cmd

int sw_zebra_route_get_all(int resp_mod, int cmd, char *data, int len)
{
    int rv = EXIT_OK;
    ipc_t rc = EXIT_OK;
    sw_l3_route_msg_t *st = NULL;
    sw_zebraRouteCfg_table_t *p_zebraRouteCfgTable, *p_zebraRoute_shm;
    UINT8 temp = 0;
    TS_CORE_SHM_PARAM_DEFINE

    st = (sw_l3_route_msg_t *)data;
    
    TS_CORE_SHM_GET(st->key, sizeof(sw_zebraRouteCfg_table_t), p_zebraRoute_shm)

    p_zebraRouteCfgTable = ts_sw_core_get_zebraRouteCfgTable();
    memcpy(p_zebraRoute_shm, p_zebraRouteCfgTable, sizeof(sw_zebraRouteCfg_table_t));

    TS_CORE_SHM_DETACH

    rv = ipc_ack(resp_mod, cmd, (unsigned char *)&temp, sizeof(UINT8), &rc);
    if(rv != EXIT_OK)
        print_err("==>[Error] rv = %d!", rv);

    return RT_HAS_SEND_ACK;
}

int sw_zebra_route_del_one(char *data)
{
    int rv = EXIT_OK;
    sw_l3_route_msg_t *st = NULL;
    sw_zebraRouteCfg_entry_t *p_zebraRouteCfg;
    sw_zebraRouteCfg_entry_t *zebraRouteCfgEntry;

    st = (sw_l3_route_msg_t *)data;
    p_zebraRouteCfg = (sw_zebraRouteCfg_entry_t *)st->msg;

    zebraRouteCfgEntry = ts_searchZebraRouteCfgEntry_by_destIp_mask(p_zebraRouteCfg->destIp, p_zebraRouteCfg->mask);
    if(!zebraRouteCfgEntry)
        return SW_CORE_RT_ZEBRA_ROUTE_NOT_EXIST;

    rv = sw_ip_static_route_l3_route_del_2(zebraRouteCfgEntry->destIp, zebraRouteCfgEntry->mask, 0);
    if(rv != 0){
        print_err("==>[Error] l3_route_del_2 fail, rv = %d!", rv);
        return rv;
    }

    ts_deleteZebraRouteCfgEntry(zebraRouteCfgEntry);

    return EXIT_OK;
}

int sw_zebra_route_del_all(char *data)
{
    int rv = EXIT_OK;
    sw_l3_route_msg_t *st = NULL;

    ts_deleteZebraRouteCfgEntryList();

    return EXIT_OK;
}

sw_zebraRouteV6Cfg_table_t *ts_sw_core_get_zebraRouteV6CfgTable(void)
{
    return &g_zebraRouteV6CfgTable;
}


void * sw_zebra_route_ip6_handler(void * arg)
{
    int rv = 0;
    sw_zebraRouteV6Cfg_table_t *p_zebraRouteCfgTable;
    sw_zebraRouteV6Cfg_entry_t *zebraRouteCfgEntry;
    UINT16 i, index, count=0;
    sw_neighborSolicitation_entry_t *nsEntry;
    UINT8 nextHop_mac[6];
    UINT8 phy_portId;
    UINT8 ipbuf[48]={0};

    //print_err("ts_sw_neighborSolicitation_handler started");
        p_zebraRouteCfgTable = ts_sw_core_get_zebraRouteV6CfgTable();
        for(i = 0, index = 0; i < TS_ZEBRA_ROUTE_MAX_NUM; i++){
            if(index >= p_zebraRouteCfgTable->num)  break;
            zebraRouteCfgEntry = &p_zebraRouteCfgTable->entry[i];
            if(TRUE != zebraRouteCfgEntry->valid) continue;
            index++;
            //if(count++ < 5){
            //  print_err("totalnum=%d,i=%d",p_staticRouteCfgTable->num, i);
            //}
            
            nsEntry = ts_searchNSEntry_by_ip_ifvlan(zebraRouteCfgEntry->nextHop, zebraRouteCfgEntry->if_vlan);
            if(nsEntry){
                //print_err("Got nsEntry success");
                rv = ts_sw_get_phyPortId_by_mac_vlan(nsEntry->mac, zebraRouteCfgEntry->if_vlan, &phy_portId);
                if(0 == rv)
                    nsEntry->phy_portId = phy_portId;
                else
                    phy_portId = nsEntry->phy_portId;
                memcpy(nextHop_mac, nsEntry->mac, 6);
                goto ADD_OR_UPDATE_ROUTE;
            }else{
                //print_err("Not found nsEntry,num=%d, i=%d, nexthop=%s, vlan=%hu",p_staticRouteCfgTable->num, i,
                    //inet_ntop(AF_INET6, &staticRouteCfgEntry->nextHop, ipbuf, sizeof(ipbuf)), staticRouteCfgEntry->if_vlan);
            }
            //print_err("Going to get taget MAC");
            rv = ts_sw_ns_get_mac(zebraRouteCfgEntry->if_vlan, zebraRouteCfgEntry->nextHop, nextHop_mac);
            if(rv != 0){ 
                //print_err("Get taget MAC failed,rv=%d",rv);
                continue;
            }
            
            rv = ts_sw_get_phyPortId_by_mac_vlan(nextHop_mac, zebraRouteCfgEntry->if_vlan, &phy_portId);
            if(rv != 0) continue;

            nsEntry = ts_allocateNSTableEntry();
            if(!nsEntry) break;
            
            nsEntry->ip = zebraRouteCfgEntry->nextHop;
            memcpy(nsEntry->mac, nextHop_mac, 6);
            nsEntry->if_vlan = zebraRouteCfgEntry->if_vlan;
            nsEntry->phy_portId = phy_portId;
            nsEntry->time = TS_NS_TABLE_AGING_TIME;
            ts_linkNSTableEntry(nsEntry);

            ADD_OR_UPDATE_ROUTE:

            rv = ts_sw_update_hw_routeV6_table(zebraRouteCfgEntry, nextHop_mac, phy_portId, 1);
            //rv = ts_sw_update_hw_routeV6_table(staticRouteCfgEntry->destIp, staticRouteCfgEntry->prefixlen, staticRouteCfgEntry->nextHop, nextHop_mac, staticRouteCfgEntry->intf, phy_portId, 1);
            if(rv != 0){
                zebraRouteCfgEntry->status = FALSE;
            }
            else{
                zebraRouteCfgEntry->status = TRUE;
            }

        }

}


sw_zebraRouteV6Cfg_entry_t *ts_searchZebraRouteV6CfgEntry_by_destIp_mask(struct in6_addr destIp, UINT32 prefixlen)
{
    UINT16 index, num = 0;

    for(index = 0, num = 0; index < TS_ZEBRA_ROUTE_MAX_NUM; index++){
        if(num >= g_zebraRouteV6CfgTable.num)
            return NULL;
        if(TRUE != g_zebraRouteV6CfgTable.entry[index].valid)
            continue;

        if(!memcmp(&g_zebraRouteV6CfgTable.entry[index].destIp, &destIp, sizeof(destIp)) && g_zebraRouteV6CfgTable.entry[index].prefixlen == prefixlen){
            return &g_zebraRouteV6CfgTable.entry[index];
        }
        num++;
    }

    return NULL;
}

sw_zebraRouteV6Cfg_entry_t *ts_allocateZebraRouteV6CfgEntry(void)
{
    UINT16 index;

    for(index = 0; index < TS_ZEBRA_ROUTE_MAX_NUM; index++){
        if(TRUE != g_zebraRouteV6CfgTable.entry[index].valid){
            return &g_zebraRouteV6CfgTable.entry[index];
        }
    }

    print_err("==>[Error] no resource");
    return NULL;
}

void ts_linkZebraRouteV6CfgEntry(sw_zebraRouteV6Cfg_entry_t *zebraRouteCfgEntry)
{
    zebraRouteCfgEntry->valid = TRUE;
    g_zebraRouteV6CfgTable.num++;
}


/*zebra ipv6 msg queue cmd */
int sw_cmd_zebra_route_ip6_add(int module, sw_zebra_route_ip6_t *sw_route)
{
	int rv = EXIT_OK;
	sw_zebraRouteV6Cfg_entry_t *zebraRouteCfgEntry;
	sw_inbandCfg_entry_t *inbandCfgEntry;
	UINT8 ipbuf[48]={0};	
    char addr6[INET6_ADDRSTRLEN];
    
    print_debug("\r\n***************[SWITCH] ROUTE IP6 ADD START ***************\r\n");

	zebraRouteCfgEntry = ts_searchZebraRouteV6CfgEntry_by_destIp_mask(sw_route->prefix6 , sw_route->prefixlen);
	if(zebraRouteCfgEntry)
	{
        print_warn("==>[Warning] destIp = %s, exist!", inet_ntop(AF_INET6, &sw_route->prefix6, addr6, sizeof(addr6)));
		return ERR_EXIST;
	}

	//print_err("destIp=%s, nextHop=%s", inet_ntop(AF_INET6, &p_staticRouteCfg->destIp, ipbuf, sizeof(ipbuf)), inet_ntop(AF_INET6, &p_staticRouteCfg->nextHop, ipbuf, sizeof(ipbuf)));
	inbandCfgEntry = ts_searchInbandV6CfgEntry_by_subnet(sw_route->nexthop);
	if(!inbandCfgEntry)
	{
        print_warn("==>[Warning] nexthop = %s , exist!\r\n", inet_ntop(AF_INET6, &sw_route->nexthop, addr6, sizeof(addr6)));
        return ERR_EXIST;
	}
    
	//print_err("after searchInband,IP=%s/%hhu,subnetmask=%s/%hhu",inet_ntop(AF_INET6, &inbandCfgEntry->ip6_addr, ipbuf, sizeof(ipbuf)), inbandCfgEntry->prefixlen, inet_ntop(AF_INET6, &p_staticRouteCfg->nextHop, ipbuf, sizeof(ipbuf)), inbandCfgEntry->prefixlen);
	zebraRouteCfgEntry = ts_allocateZebraRouteV6CfgEntry();
	if(!zebraRouteCfgEntry)
	{
        print_warn("==>[Warning] no resource!");
		return ERR_NO_RESOURCE;
	}

    zebraRouteCfgEntry->module = module;
    memcpy(&zebraRouteCfgEntry->destIp, &sw_route->prefix6, sizeof(struct in6_addr));
    zebraRouteCfgEntry->prefixlen = sw_route->prefixlen;
    memcpy(&zebraRouteCfgEntry->nextHop, &sw_route->nexthop, sizeof(struct in6_addr));
    zebraRouteCfgEntry->if_vlan = inbandCfgEntry->vid;
    zebraRouteCfgEntry->intf = inbandCfgEntry->intf;
    
	ts_linkZebraRouteV6CfgEntry(zebraRouteCfgEntry);

	print_debug("\r\n***************[SWITCH] ROUTE IP6 ADD END ***************\r\n");

	return EXIT_OK;
}

int sw_cmd_zebra_route_ip6_del(sw_zebra_route_ip6_t *sw_route)
{
	int rv = EXIT_OK;
	sw_zebraRouteV6Cfg_entry_t *zebraRouteCfgEntry;
    char addr6[INET6_ADDRSTRLEN];
    
    print_debug("\r\n***************[SWITCH] ROUTE IP6 DEL START ***************\r\n");

	zebraRouteCfgEntry = ts_searchZebraRouteV6CfgEntry_by_destIp_mask(sw_route->prefix6, sw_route->prefixlen);
	if(!zebraRouteCfgEntry)
	{
        print_warn("==>[Warning] destIp = %s, not exist!", inet_ntop(AF_INET6, &sw_route->prefix6, addr6, sizeof(addr6)));
        return ERR_NOT_EXIST;
	}

	rv = sw_ip6_static_route_l3_route_del_2(sw_route->prefix6, sw_route->prefixlen, sw_route->nexthop, zebraRouteCfgEntry->if_vlan, 0);
	if(rv != 0){
		print_err("==>[Error] l3_route_del_2 fail, rv = %d!", rv);
		return rv;
	}

	ts_deleteStaticRouteV6CfgEntry(zebraRouteCfgEntry);
    
    print_debug("\r\n***************[SWITCH] ROUTE IP6 DEL END ***************\r\n");

	return EXIT_OK;
}




int sw_zebra_route_ip6_get_all(int resp_mod, int cmd, char *data, int len)
{
	int rv = EXIT_OK;
	ipc_t rc = EXIT_OK;
	sw_l3_route_msg_t *st = NULL;
	sw_zebraRouteV6Cfg_table_t *p_zebraRouteCfgTable, *p_zebraRoute_shm;
	UINT8 temp = 0;
	TS_CORE_SHM_PARAM_DEFINE

	st = (sw_l3_route_msg_t *)data;

	TS_CORE_SHM_GET(st->key, sizeof(sw_zebraRouteV6Cfg_table_t), p_zebraRoute_shm)

	p_zebraRouteCfgTable = ts_sw_core_get_zebraRouteV6CfgTable();
	memcpy(p_zebraRoute_shm, p_zebraRouteCfgTable, sizeof(sw_zebraRouteV6Cfg_table_t));

	TS_CORE_SHM_DETACH

	rv = ipc_ack(resp_mod, cmd, (unsigned char *)&temp, sizeof(UINT8), &rc);
	if(rv != EXIT_OK)
		print_err("==>[Error] rv = %d!", rv);

	return RT_HAS_SEND_ACK;
}


