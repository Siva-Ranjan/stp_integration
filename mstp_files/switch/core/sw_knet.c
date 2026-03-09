/*
 * FileName:         -sw_knet_vty.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           King Zhu,  Date: 2018-03-20
 * 
 */
#include <app_types.h>
#include <port_parse.h>
#include <log.h>
#include <bcm/knet.h>
#include <bcm/rx.h>
#include <bcm/error.h>
#include <kcom.h>

#include <sw_knet.h>
#include <switch.h>

extern switch_mng g_switch_data;
static int g_loopback_filter_id = -1;
static int g_lacp_filter_id = -1;


int sw_netif_create(u8_t *name, u16_t vlan_id, u16_t port, u8_t add_tag)
{
    bcm_knet_netif_t netif;
    int rv = 0;
    memset(&netif, 0x00, sizeof(bcm_knet_netif_t));
    strcpy(netif.name, name);
	PRINT_LOG(PRINT_VAL,"netif.name:%s", netif.name);
    netif.vlan = vlan_id;
    //out from cpu port packet, check if add tags
    if(add_tag)
        netif.flags |= BCM_KNET_NETIF_F_ADD_TAG;
    if(port){
        netif.port = port;
        netif.type = BCM_KNET_NETIF_T_TX_LOCAL_PORT;
    }else{
        netif.type = BCM_KNET_NETIF_T_TX_CPU_INGRESS;
    }
    rv = bcm_knet_netif_create(0, &netif);
    if(!rv){
        return netif.id;
    }
    print_debug("bcm error msg:%s", bcm_errmsg(rv));
    return 0;
}


int sw_pon_manage_port_knet_filter_init()
{
    bcm_knet_filter_t filter;
    int rv;
    int dest_id = 0;
    char name[32];
    memset(name, 0x00, sizeof(name));
    sprintf(name, "bcm0.%d", SW_RESRV_VLAN_FOR_PON_MNG);	
    print_debug("%s", name);
    dest_id = sw_netif_create(name, SW_RESRV_VLAN_FOR_PON_MNG, 0, TRUE);
    if(!dest_id){
        print_err("netif create failed.[pon manage port]");
        return RT_ERR;
    }
    //print_debug("dest_id = %d", dest_id);
    //for pon mange port filter
    memset(&filter, 0, sizeof(bcm_knet_filter_t));
    filter.type = BCM_KNET_FILTER_T_RX_PKT;
    filter.dest_type = KCOM_DEST_T_NETIF;
    filter.match_flags = BCM_KNET_FILTER_M_VLAN;
    filter.flags |= BCM_KNET_FILTER_F_STRIP_TAG;
    filter.dest_id = dest_id;
    filter.priority = 0;
    snprintf(&filter.desc[0], sizeof(filter.desc),  "pon mange port");
    filter.m_vlan = SW_RESRV_VLAN_FOR_PON_MNG;
    
    if((rv = bcm_knet_filter_create(0, &filter)) != BCM_E_NONE)
        return RT_ERR;

    return RT_OK;
}


static int g_stp_filter_id = -1;

int ts_sw_stp_packet_to_api(void)
{
    printf("STP KNET FILTER ADD %d",__LINE__);
    bcm_knet_filter_t filter;
    int rv; 

    printf("STP KNET FILTER ADD %d",__LINE__);
    if(g_stp_filter_id >= 0)
        return 0;

    bcm_knet_filter_t_init(&filter);
    filter.type = BCM_KNET_FILTER_T_RX_PKT;
    filter.dest_type = BCM_KNET_DEST_T_BCM_RX_API;

    filter.match_flags = BCM_KNET_FILTER_M_RAW;
    strncpy(filter.desc, "stp", sizeof(filter.desc) - 1);
    filter.priority = SW_STP_PACKET_PRIORITY;
    filter.raw_size = 6;
    filter.m_raw_data[0] = 0x01;
    filter.m_raw_data[1] = 0x80;
    filter.m_raw_data[2] = 0xc2;
    filter.m_raw_data[3] = 0x00;
    filter.m_raw_data[4] = 0x00;
    filter.m_raw_data[5] = 0x00;
    filter.m_raw_mask[0] = 0xFF;
    filter.m_raw_mask[1] = 0xFF;
    filter.m_raw_mask[2] = 0xFF;
    filter.m_raw_mask[3] = 0xFF;
    filter.m_raw_mask[4] = 0xFF;
    filter.m_raw_mask[5] = 0xFF;

    rv = bcm_knet_filter_create(TS_UNIT, &filter);
    if(rv != 0){
        print_err("==>[Error] knet_filter_create fail, rv = %d!", rv);
        return rv;
    }

    printf("AFTER STP KNET FILTER ADD %d",__LINE__);

    g_stp_filter_id = filter.id;

    print_debug("==> filter.id = %d", filter.id);

    return 0;
}

int ts_sw_stp_packet_to_api_destroy(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(-1 == g_stp_filter_id)
        return 0;
    
    rv = bcm_knet_filter_destroy(TS_UNIT, g_stp_filter_id);
    if(rv != 0){
        print_err("==>[Error] knet_filter_destroy fail, rv = %d!", rv);
        return rv;
    }

    g_stp_filter_id = -1;

    return 0;
}

/*added by mandy @20190517*/
static int g_igmp_filter_id = -1;

int ts_sw_igmp_packet_to_api(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(g_igmp_filter_id >= 0)
        return 0;
    
    bcm_knet_filter_t_init(&filter);
    filter.type = BCM_KNET_FILTER_T_RX_PKT;

    strncpy(filter.desc, "igmp", sizeof(filter.desc) - 1);
    filter.priority = SW_IGMP_PACKET_PRIORITY;      //note: cannot use pri 1 and pri 2!
    filter.dest_type = BCM_KNET_DEST_T_BCM_RX_API;
    filter.raw_size = 3;
    filter.match_flags |= BCM_KNET_FILTER_M_RAW;
    filter.m_raw_data[0] = 0x01;
    filter.m_raw_data[1] = 0x00;
    filter.m_raw_data[2] = 0x5e;
    filter.m_raw_mask[0] = 0xff;
    filter.m_raw_mask[1] = 0xff;
    filter.m_raw_mask[2] = 0xff;

    rv = bcm_knet_filter_create(TS_UNIT, &filter);
    if(rv != 0){
        print_err("==>[Error] knet_filter_create fail, rv = %d!", rv);
        return rv;
    }

    g_igmp_filter_id = filter.id;

    print_debug("==> filter.id = %d", filter.id);
    
    return 0;
}

int ts_sw_igmp_packet_to_api_destroy(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(-1 == g_igmp_filter_id)
        return 0;
    
    rv = bcm_knet_filter_destroy(TS_UNIT, g_igmp_filter_id);
    if(rv != 0){
        print_err("==>[Error] knet_filter_destroy fail, rv = %d!", rv);
        return rv;
    }

    g_igmp_filter_id = -1;

    return 0;
}

/*added by Vincent @20190808*/
static int g_mld_filter_id = -1;

int ts_sw_mld_packet_to_api(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(-1 != g_mld_filter_id)
        return 0;	
    
    bcm_knet_filter_t_init(&filter);
    filter.type = BCM_KNET_FILTER_T_RX_PKT;

    strncpy(filter.desc, "mld", sizeof(filter.desc) - 1);
    filter.priority = SW_MLD_PACKET_PRIORITY; 
    filter.dest_type = BCM_KNET_DEST_T_BCM_RX_API;
    filter.raw_size = 2;
    filter.match_flags |= BCM_KNET_FILTER_M_RAW;
    filter.m_raw_data[0] = 0x33;
    filter.m_raw_data[1] = 0x33;
    filter.m_raw_mask[0] = 0xff;
    filter.m_raw_mask[1] = 0xff;


    rv = bcm_knet_filter_create(TS_UNIT, &filter);
    if(rv != 0){
        print_err("==>[Error] knet_filter_create fail, rv = %d!", rv);
        return rv;
    }

    g_mld_filter_id = filter.id;

    print_debug("==> filter.id = %d", filter.id);
    
    return 0;
}

int ts_sw_mld_packet_to_api_destroy(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(-1 == g_mld_filter_id)
        return 0;
    
    rv = bcm_knet_filter_destroy(TS_UNIT, g_mld_filter_id);
    if(rv != 0){
        print_err("==>[Error] knet_filter_destroy fail, rv = %d!", rv);
        return rv;
    }

    g_mld_filter_id = -1;

    return 0;
}
static int g_ospf_05_filter_id = -1;

int ts_sw_ospf_05_packet_to_netif(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(g_ospf_05_filter_id >= 0)
        return 0;

    bcm_knet_filter_t_init(&filter);
    filter.type = BCM_KNET_FILTER_T_RX_PKT;

    strncpy(filter.desc, "ospf_05", sizeof(filter.desc) - 1);
    filter.priority = SW_OSPF_PACKET_PRIORITY;
    filter.dest_type = BCM_KNET_DEST_T_NETIF;
    filter.raw_size = 6;
    filter.match_flags |= BCM_KNET_FILTER_M_RAW;
    filter.m_raw_data[0] = 0x01;
    filter.m_raw_data[1] = 0x00;
    filter.m_raw_data[2] = 0x5e;
    filter.m_raw_data[3] = 0x00;
    filter.m_raw_data[4] = 0x00;
    filter.m_raw_data[5] = 0x05;
    filter.m_raw_mask[0] = 0xff;
    filter.m_raw_mask[1] = 0xff;
    filter.m_raw_mask[2] = 0xff;
    filter.m_raw_mask[3] = 0xff;
    filter.m_raw_mask[4] = 0xff;
    filter.m_raw_mask[5] = 0xff;

    rv = bcm_knet_filter_create(TS_UNIT, &filter);
    if(rv != 0){
        print_err("==>[Error] knet_filter_create fail, rv = %d!", rv);
        return rv;
    }

    g_ospf_05_filter_id = filter.id;

    print_debug("==> filter.id = %d", filter.id);
    
    return 0;
}

int ts_sw_ospf_05_packet_to_netif_destroy(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(-1 == g_ospf_05_filter_id)
        return 0;
    
    rv = bcm_knet_filter_destroy(TS_UNIT, g_ospf_05_filter_id);
    if(rv != 0){
        print_err("==>[Error] knet_filter_destroy fail, rv = %d!", rv);
        return rv;
    }

    g_ospf_05_filter_id = -1;

    return 0;
}

static int g_ospf_06_filter_id = -1;

int ts_sw_ospf_06_packet_to_netif(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(g_ospf_06_filter_id >= 0)
        return 0;

    bcm_knet_filter_t_init(&filter);
    filter.type = BCM_KNET_FILTER_T_RX_PKT;

    strncpy(filter.desc, "ospf_06", sizeof(filter.desc) - 1);
    filter.priority = SW_OSPF_PACKET_PRIORITY;
    filter.dest_type = BCM_KNET_DEST_T_NETIF;
    filter.raw_size = 6;
    filter.match_flags |= BCM_KNET_FILTER_M_RAW;
    filter.m_raw_data[0] = 0x01;
    filter.m_raw_data[1] = 0x00;
    filter.m_raw_data[2] = 0x5e;
    filter.m_raw_data[3] = 0x00;
    filter.m_raw_data[4] = 0x00;
    filter.m_raw_data[5] = 0x06;
    filter.m_raw_mask[0] = 0xff;
    filter.m_raw_mask[1] = 0xff;
    filter.m_raw_mask[2] = 0xff;
    filter.m_raw_mask[3] = 0xff;
    filter.m_raw_mask[4] = 0xff;
    filter.m_raw_mask[5] = 0xff;

    rv = bcm_knet_filter_create(TS_UNIT, &filter);
    if(rv != 0){
        print_err("==>[Error] knet_filter_create fail, rv = %d!", rv);
        return rv;
    }

    g_ospf_06_filter_id = filter.id;

    print_debug("==> filter.id = %d", filter.id);
    
    return 0;
}

int ts_sw_ospf_06_packet_to_netif_destroy(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(-1 == g_ospf_06_filter_id)
        return 0;
    
    rv = bcm_knet_filter_destroy(TS_UNIT, g_ospf_06_filter_id);
    if(rv != 0){
        print_err("==>[Error] knet_filter_destroy fail, rv = %d!", rv);
        return rv;
    }

    g_ospf_06_filter_id = -1;

    return 0;
}

int ts_sw_ospf_packet_to_netif(void)
{
    ts_sw_ospf_05_packet_to_netif();
    ts_sw_ospf_06_packet_to_netif();

    return 0;
}

int ts_sw_ospf_packet_to_netif_destroy(void)
{
    ts_sw_ospf_05_packet_to_netif_destroy();
    ts_sw_ospf_06_packet_to_netif_destroy();

    return 0;
}

static int g_rip_filter_id = -1;

int ts_sw_rip_packet_to_netif(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(g_rip_filter_id >= 0)
        return 0;

    bcm_knet_filter_t_init(&filter);
    filter.type = BCM_KNET_FILTER_T_RX_PKT;

    strncpy(filter.desc, "rip", sizeof(filter.desc) - 1);
    filter.priority = SW_RIP_PACKET_PRIORITY;
    filter.dest_type = BCM_KNET_DEST_T_NETIF;
    filter.raw_size = 6;
    filter.match_flags |= BCM_KNET_FILTER_M_RAW;
    filter.m_raw_data[0] = 0x01;
    filter.m_raw_data[1] = 0x00;
    filter.m_raw_data[2] = 0x5e;
    filter.m_raw_data[3] = 0x00;
    filter.m_raw_data[4] = 0x00;
    filter.m_raw_data[5] = 0x09;
    filter.m_raw_mask[0] = 0xff;
    filter.m_raw_mask[1] = 0xff;
    filter.m_raw_mask[2] = 0xff;
    filter.m_raw_mask[3] = 0xff;
    filter.m_raw_mask[4] = 0xff;
    filter.m_raw_mask[5] = 0xff;

    rv = bcm_knet_filter_create(TS_UNIT, &filter);
    if(rv != 0){
        print_err("==>[Error] knet_filter_create fail, rv = %d!", rv);
        return rv;
    }

    g_rip_filter_id = filter.id;

    print_debug("==> filter.id = %d", filter.id);
    
    return 0;
}

int ts_sw_rip_packet_to_netif_destroy(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(-1 == g_rip_filter_id)
        return 0;
    
    rv = bcm_knet_filter_destroy(TS_UNIT, g_rip_filter_id);
    if(rv != 0){
        print_err("==>[Error] knet_filter_destroy fail, rv = %d!", rv);
        return rv;
    }

    g_rip_filter_id = -1;

    return 0;
}


static int g_ripng_filter_id = -1;

int ts_sw_ripng_packet_to_netif(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(g_ripng_filter_id >= 0)
        return 0;

    bcm_knet_filter_t_init(&filter);
    filter.type = BCM_KNET_FILTER_T_RX_PKT;

    strncpy(filter.desc, "ripng", sizeof(filter.desc) - 1);
    filter.priority = SW_RIPNG_PACKET_PRIORITY;
    filter.dest_type = BCM_KNET_DEST_T_NETIF;
    filter.raw_size = 6;
    filter.match_flags |= BCM_KNET_FILTER_M_RAW;
    filter.m_raw_data[0] = 0x33;
    filter.m_raw_data[1] = 0x33;
    filter.m_raw_data[2] = 0x00;
    filter.m_raw_data[3] = 0x00;
    filter.m_raw_data[4] = 0x00;
    filter.m_raw_data[5] = 0x09;
    filter.m_raw_mask[0] = 0xff;
    filter.m_raw_mask[1] = 0xff;
    filter.m_raw_mask[2] = 0xff;
    filter.m_raw_mask[3] = 0xff;
    filter.m_raw_mask[4] = 0xff;
    filter.m_raw_mask[5] = 0xff;

    rv = bcm_knet_filter_create(TS_UNIT, &filter);
    if(rv != 0){
        print_err("==>[Error] knet_filter_create fail, rv = %d!", rv);
        return rv;
    }

    g_ripng_filter_id = filter.id;

    print_debug("==> filter.id = %d", filter.id);
    
    return 0;
}

int ts_sw_ripng_packet_to_netif_destroy(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(-1 == g_ripng_filter_id)
        return 0;
    
    rv = bcm_knet_filter_destroy(TS_UNIT, g_ripng_filter_id);
    if(rv != 0){
        print_err("==>[Error] knet_filter_destroy fail, rv = %d!", rv);
        return rv;
    }

    g_ripng_filter_id = -1;

    return 0;
}


static int g_ospfv3_filter_id = -1;

int ts_sw_ospfv3_packet_to_netif(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(g_ospfv3_filter_id >= 0)
        return 0;

    bcm_knet_filter_t_init(&filter);
    filter.type = BCM_KNET_FILTER_T_RX_PKT;

    strncpy(filter.desc, "ospf6", sizeof(filter.desc) - 1);
    filter.priority = SW_OSPFV3_PACKET_PRIORITY;
    filter.dest_type = BCM_KNET_DEST_T_NETIF;
    filter.raw_size = 6;
    filter.match_flags |= BCM_KNET_FILTER_M_RAW;
    filter.m_raw_data[0] = 0x33;
    filter.m_raw_data[1] = 0x33;
    filter.m_raw_data[2] = 0x00;
    filter.m_raw_data[3] = 0x00;
    filter.m_raw_data[4] = 0x00;
    filter.m_raw_data[5] = 0x05;
    filter.m_raw_mask[0] = 0xff;
    filter.m_raw_mask[1] = 0xff;
    filter.m_raw_mask[2] = 0xff;
    filter.m_raw_mask[3] = 0xff;
    filter.m_raw_mask[4] = 0xff;
    filter.m_raw_mask[5] = 0xff;

    rv = bcm_knet_filter_create(TS_UNIT, &filter);
    if(rv != 0){
        print_err("==>[Error] knet_filter_create fail, rv = %d!", rv);
        return rv;
    }

    g_ospfv3_filter_id = filter.id;

    print_debug("==> filter.id = %d", filter.id);
    
    return 0;
}

int ts_sw_ospfv3_packet_to_netif_destroy(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(-1 == g_ospfv3_filter_id)
        return 0;
    
    rv = bcm_knet_filter_destroy(TS_UNIT, g_ospfv3_filter_id);
    if(rv != 0){
        print_err("==>[Error] knet_filter_destroy fail, rv = %d!", rv);
        return rv;
    }

    g_ospfv3_filter_id = -1;

    return 0;
}





int ts_sw_loopback_packet_to_api(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(g_loopback_filter_id >= 0)
        return 0;

    bcm_knet_filter_t_init(&filter);
    filter.type = BCM_KNET_FILTER_T_RX_PKT;

    strncpy(filter.desc, "loopback", sizeof(filter.desc) - 1);
    filter.priority = SW_LOOPBACK_PACKET_PRIORITY;
    filter.dest_type = BCM_KNET_DEST_T_BCM_RX_API;
    filter.raw_size = 12;
    filter.match_flags |= BCM_KNET_FILTER_M_RAW;
    filter.m_raw_data[0] = 0xff;
    filter.m_raw_data[1] = 0xff;
    filter.m_raw_data[2] = 0xff;
    filter.m_raw_data[3] = 0xff;
    filter.m_raw_data[4] = 0xff;
    filter.m_raw_data[5] = 0xff;
    filter.m_raw_data[6] = g_switch_data.bcm0.addr[0];
    filter.m_raw_data[7] = g_switch_data.bcm0.addr[1];
    filter.m_raw_data[8] = g_switch_data.bcm0.addr[2];
    filter.m_raw_data[9] = g_switch_data.bcm0.addr[3];
    filter.m_raw_data[10] = g_switch_data.bcm0.addr[4];
    filter.m_raw_data[11] = g_switch_data.bcm0.addr[5];
    
    
    filter.m_raw_mask[0] = 0xff;
    filter.m_raw_mask[1] = 0xff;
    filter.m_raw_mask[2] = 0xff;
    filter.m_raw_mask[3] = 0xff;
    filter.m_raw_mask[4] = 0xff;
    filter.m_raw_mask[5] = 0xff;
    filter.m_raw_mask[6] = 0xff;
    filter.m_raw_mask[7] = 0xff;
    filter.m_raw_mask[8] = 0xff;
    filter.m_raw_mask[9] = 0xff;
    filter.m_raw_mask[10] = 0xff;
    filter.m_raw_mask[11] = 0xff;
    

    rv = bcm_knet_filter_create(TS_UNIT, &filter);
    if(rv != 0){
        print_err("==>[Error] knet_filter_create fail, rv = %d!", rv);
        return rv;
    }

    g_loopback_filter_id = filter.id;

    print_debug("==> filter.id = %d", filter.id);
    
    return 0;
}


int ts_sw_loopback_packet_to_api_destroy(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(-1 == g_loopback_filter_id)
        return 0;
    
    rv = bcm_knet_filter_destroy(TS_UNIT, g_loopback_filter_id);
    if(rv != 0){
        print_err("==>[Error] knet_filter_destroy fail, rv = %d!", rv);
        return rv;
    }

    g_loopback_filter_id = -1;

    return 0;
}



int ts_sw_lacp_packet_to_api(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(g_lacp_filter_id >= 0)
        return 0;

    bcm_knet_filter_t_init(&filter);
    filter.type = BCM_KNET_FILTER_T_RX_PKT;

    strncpy(filter.desc, "lacp", sizeof(filter.desc) - 1);
    filter.priority = SW_LACP_PACKET_PRIORITY;
    filter.dest_type = BCM_KNET_DEST_T_BCM_RX_API;
    filter.raw_size = 6;
    filter.match_flags |= BCM_KNET_FILTER_M_RAW;
    filter.m_raw_data[0] = 0x01;
    filter.m_raw_data[1] = 0x80;
    filter.m_raw_data[2] = 0xc2;
    filter.m_raw_data[3] = 0x00;
    filter.m_raw_data[4] = 0x00;
    filter.m_raw_data[5] = 0x02;

    
    filter.m_raw_mask[0] = 0xff;
    filter.m_raw_mask[1] = 0xff;
    filter.m_raw_mask[2] = 0xff;
    filter.m_raw_mask[3] = 0xff;
    filter.m_raw_mask[4] = 0xff;
    filter.m_raw_mask[5] = 0xff;

    

    rv = bcm_knet_filter_create(TS_UNIT, &filter);
    if(rv != 0){
        print_err("==>[Error] knet_filter_create fail, rv = %d!", rv);
        return rv;
    }

    g_lacp_filter_id = filter.id;

    print_debug("==> filter.id = %d", filter.id);
    
    return 0;
}


int ts_sw_lacp_packet_to_api_destroy(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(-1 == g_lacp_filter_id)
        return 0;
    
    rv = bcm_knet_filter_destroy(TS_UNIT, g_lacp_filter_id);
    if(rv != 0){
        print_err("==>[Error] knet_filter_destroy fail, rv = %d!", rv);
        return rv;
    }

    g_lacp_filter_id = -1;

    return 0;
}

/*added by Anthony@20190929*/
static int g_dhcpv6_filter_id = -1;

int ts_sw_dhcpv6_packet_to_api(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(-1 != g_dhcpv6_filter_id)
        return 0;	
    
    bcm_knet_filter_t_init(&filter);
    filter.type = BCM_KNET_FILTER_T_RX_PKT;

    strncpy(filter.desc, "DHCPv6", sizeof(filter.desc) - 1);
    filter.priority = SW_MLD_PACKET_PRIORITY; 
    filter.dest_type = BCM_KNET_DEST_T_BCM_RX_API;
    filter.raw_size = 6;
    filter.match_flags |= BCM_KNET_FILTER_M_RAW;
    filter.m_raw_data[0] = 0x33;
    filter.m_raw_data[1] = 0x33;
	filter.m_raw_data[2] = 0x00;
    filter.m_raw_data[3] = 0x01;
	filter.m_raw_data[4] = 0x00;
    filter.m_raw_data[5] = 0x02;
    filter.m_raw_mask[0] = 0xff;
    filter.m_raw_mask[1] = 0xff;
	filter.m_raw_mask[2] = 0xff;
    filter.m_raw_mask[3] = 0xff;
	filter.m_raw_mask[4] = 0xff;
    filter.m_raw_mask[5] = 0xff;


    rv = bcm_knet_filter_create(TS_UNIT, &filter);
    if(rv != 0){
        print_err("==>[Error] knet_filter_create fail, rv = %d!", rv);
        return rv;
    }

    g_dhcpv6_filter_id = filter.id;

    print_debug("==> filter.id = %d", filter.id);
    
    return 0;
}

int ts_sw_dhcpv6_packet_to_api_destroy(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(-1 == g_dhcpv6_filter_id)
        return 0;
    
    rv = bcm_knet_filter_destroy(TS_UNIT, g_dhcpv6_filter_id);
    if(rv != 0){
        print_err("==>[Error] knet_filter_destroy fail, rv = %d!", rv);
        return rv;
    }

    g_dhcpv6_filter_id = -1;

    return 0;
}

static int g_dhcpv4_up_filter_id = -1;
static int g_dhcpv4_down_filter_id = -1;

int ts_sw_dhcpv4_dstport67_packet_to_api(int eid)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(-1 != g_dhcpv4_up_filter_id)
        return 0;	
    
    bcm_knet_filter_t_init(&filter);
    filter.type = BCM_KNET_FILTER_T_RX_PKT;

    strncpy(filter.desc, "DHCPv4-up", sizeof(filter.desc) - 1);
    filter.priority = SW_OSPF_PACKET_PRIORITY; 
    filter.dest_type = BCM_KNET_DEST_T_BCM_RX_API;	
#if 0
	filter.match_flags |= BCM_KNET_FILTER_M_FP_RULE;	
    filter.m_fp_rule = eid;
#else
	filter.match_flags |= BCM_KNET_FILTER_M_RAW;	
    filter.raw_size = 46;
	filter.m_raw_data[42] = 0x00;
	filter.m_raw_data[43] = 0x44;	//srcPort 68
	filter.m_raw_data[44] = 0x00;
	filter.m_raw_data[45] = 0x43;	//dstPort 67

	filter.m_raw_mask[42] = 0xFF;
	filter.m_raw_mask[43] = 0xFF;
	filter.m_raw_mask[44] = 0xFF;
	filter.m_raw_mask[45] = 0xFF;
#endif


    rv = bcm_knet_filter_create(TS_UNIT, &filter);
    if(rv != 0){
        print_err("==>[Error] knet_filter_create fail, rv = %d!", rv);
        return rv;
    }

    g_dhcpv4_up_filter_id = filter.id;
    
#if 0
	bcm_knet_filter_t_init(&filter);
    filter.type = BCM_KNET_FILTER_T_RX_PKT;

    strncpy(filter.desc, "DHCPv4-down", sizeof(filter.desc) - 1);
    filter.priority = SW_OSPF_PACKET_PRIORITY; 
    filter.dest_type = BCM_KNET_DEST_T_BCM_RX_API;	
#if 0
	filter.match_flags |= BCM_KNET_FILTER_M_FP_RULE;	
    filter.m_fp_rule = eid;
#else
	filter.match_flags |= BCM_KNET_FILTER_M_RAW;	
    filter.raw_size = 42;
	filter.m_raw_data[38] = 0x00;
	filter.m_raw_data[39] = 0x43;	//dstPort 67
	filter.m_raw_data[40] = 0x00;
	filter.m_raw_data[41] = 0x44;	//srcPort 68

	filter.m_raw_mask[38] = 0xFF;
	filter.m_raw_mask[39] = 0xFF;
	filter.m_raw_mask[40] = 0xFF;
	filter.m_raw_mask[41] = 0xFF;
#endif


    rv = bcm_knet_filter_create(TS_UNIT, &filter);
    if(rv != 0){
        print_err("==>[Error] knet_filter_create fail, rv = %d!", rv);
		//g_dhcpv4_up_filter_id = -1;
        return rv;
    }

    g_dhcpv4_down_filter_id = filter.id;

    print_debug("==> up_filter.id=%d, down_filter.id=%d", g_dhcpv4_up_filter_id, g_dhcpv4_down_filter_id);
#endif    
    return 0;
}

int ts_sw_dhcpv4_dstport67_packet_to_api_destroy(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;
#if 0
    if(0 < g_dhcpv4_down_filter_id){
		rv = bcm_knet_filter_destroy(TS_UNIT, g_dhcpv4_down_filter_id);
	    if(rv != 0){
	        print_err("==>[Error] knet_filter_destroy fail, rv = %d!", rv);
	        return rv;
	    }
		g_dhcpv4_down_filter_id = -1;
    }
#endif
	if(0 < g_dhcpv4_up_filter_id){
		rv = bcm_knet_filter_destroy(TS_UNIT, g_dhcpv4_up_filter_id);
	    if(rv != 0){
	        print_err("==>[Error] knet_filter_destroy fail, rv = %d!", rv);
	        return rv;
	    }
		g_dhcpv4_up_filter_id = -1;
    } 

    return 0;
}

/*for dhcp l2 relay*/
int ts_sw_dhcpv4_dstport68_packet_to_api(int eid)
{
    int rv = 0;
    bcm_knet_filter_t filter;    

	bcm_knet_filter_t_init(&filter);
    filter.type = BCM_KNET_FILTER_T_RX_PKT;

    strncpy(filter.desc, "DHCPv4-down", sizeof(filter.desc) - 1);
    filter.priority = SW_OSPF_PACKET_PRIORITY; 
    filter.dest_type = BCM_KNET_DEST_T_BCM_RX_API;	
#if 0
	filter.match_flags |= BCM_KNET_FILTER_M_FP_RULE;	
    filter.m_fp_rule = eid;
#else
	filter.match_flags |= BCM_KNET_FILTER_M_RAW;	
    filter.raw_size = 42;
	filter.m_raw_data[38] = 0x00;
	filter.m_raw_data[39] = 0x43;	//dstPort 67
	filter.m_raw_data[40] = 0x00;
	filter.m_raw_data[41] = 0x44;	//srcPort 68

	filter.m_raw_mask[38] = 0xFF;
	filter.m_raw_mask[39] = 0xFF;
	filter.m_raw_mask[40] = 0xFF;
	filter.m_raw_mask[41] = 0xFF;
#endif


    rv = bcm_knet_filter_create(TS_UNIT, &filter);
    if(rv != 0){
        print_err("==>[Error] knet_filter_create fail, rv = %d!", rv);
		//g_dhcpv4_up_filter_id = -1;
        return rv;
    }

    g_dhcpv4_down_filter_id = filter.id;

    print_debug("==> up_filter.id=%d, down_filter.id=%d", g_dhcpv4_up_filter_id, g_dhcpv4_down_filter_id);
   
    return 0;
}

int ts_sw_dhcpv4_dstport68_packet_to_api_destroy(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(0 < g_dhcpv4_down_filter_id){
		rv = bcm_knet_filter_destroy(TS_UNIT, g_dhcpv4_down_filter_id);
	    if(rv != 0){
	        print_err("==>[Error] knet_filter_destroy fail, rv = %d!", rv);
	        return rv;
	    }
		g_dhcpv4_down_filter_id = -1;
    }

    return 0;
}

static int g_dhcpv4_2_filter_id = -1;

int ts_sw_dhcpv4_2_dstport67_packet_to_api(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(-1 != g_dhcpv4_2_filter_id)
        return 0;	
    
    bcm_knet_filter_t_init(&filter);
    filter.type = BCM_KNET_FILTER_T_RX_PKT;

    strncpy(filter.desc, "DHCPv4-2", sizeof(filter.desc) - 1);
    filter.priority = SW_OSPF_PACKET_PRIORITY; 
    filter.dest_type = BCM_KNET_DEST_T_BCM_RX_API;	
	filter.match_flags |= BCM_KNET_FILTER_M_RAW;	
    filter.raw_size = 42;
	filter.m_raw_data[38] = 0x00;
	filter.m_raw_data[39] = 0x44;	//srcPort 68
	filter.m_raw_data[40] = 0x00;
	filter.m_raw_data[41] = 0x43;	//dstPort 67

	filter.m_raw_mask[38] = 0xFF;
	filter.m_raw_mask[39] = 0xFF;
	filter.m_raw_mask[40] = 0xFF;
	filter.m_raw_mask[41] = 0xFF;

    rv = bcm_knet_filter_create(TS_UNIT, &filter);
    if(rv != 0){
        print_err("==>[Error] knet_filter_create fail, rv = %d!", rv);
        return rv;
    }

    g_dhcpv4_2_filter_id = filter.id;
    
    return 0;
}

int ts_sw_dhcpv4_2_dstport67_packet_to_api_destroy(void)
{
    int rv = 0;
    bcm_knet_filter_t filter;

    if(0 < g_dhcpv4_2_filter_id){
		rv = bcm_knet_filter_destroy(TS_UNIT, g_dhcpv4_2_filter_id);
	    if(rv != 0){
	        print_err("==>[Error] knet_filter_destroy fail, rv = %d!", rv);
	        return rv;
	    }
		g_dhcpv4_2_filter_id = -1;
    }

    return 0;
}


