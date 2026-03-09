/*
*****************************************************
* Author : Mandy.yang
* Date   : 2019-07-04
*
*****************************************************
*/

#include <app_types.h>
#include <bcm/switch.h>
#include <port_parse.h>
#include <log.h>

static int g_acl_internal_gid = 0;
static int g_acl_link_gid = 0;
static int g_acl_base_ip_gid = 0;
static int g_acl_adv_ip_gid = 0;
static int g_acl_user_gid = 0;
static int g_acl_rip_gid = 0;
static int g_acl_ripng_gid = 0;

#ifndef sal_memset
#define sal_memset(a, b, c)     memset(a, b, c)
#endif

int sw_core_acl_internal_group_get()
{
    return g_acl_internal_gid;
}

int sw_core_acl_link_group_get()
{
    return g_acl_link_gid;
}

int sw_core_acl_base_ip_group_get()
{
    return g_acl_base_ip_gid;
}

int sw_core_acl_adv_ip_group_get()
{
    return g_acl_adv_ip_gid;
}

int sw_core_acl_user_group_get()
{
    return g_acl_user_gid;
}

int sw_core_acl_rip_group_get()
{
    return g_acl_rip_gid;
}

int sw_core_acl_ripng_group_get()
{
    return g_acl_ripng_gid;
}

int sw_core_acl_internal_group_create()
{
    int rv = 0;
    bcm_field_qset_t    qset;
    bcm_field_group_t   gid;

    BCM_FIELD_QSET_INIT(qset);
	//rip
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPorts);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyIpProtocol);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyL4SrcPort);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyL4DstPort);    
	//ripng
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPorts);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyIp6NextHeader);//bcmFieldQualifyIp6NextHeader = bcmFieldQualifyIpProtocol
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyL4SrcPort);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyL4DstPort);    
	//loopback
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyEtherType);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPorts);
	//dhcpv6
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPorts);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifySrcIp6);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDstIp6);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDstMac);
	//dhcpv4
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPorts);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyEtherType);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyIpProtocol);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyL4SrcPort);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyL4DstPort);	

    rv = bcm_field_group_create(TS_UNIT, qset, BCM_FIELD_GROUP_PRIO_ANY, &gid);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] group_create fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }
    g_acl_internal_gid = gid;

    return 0;
}

int sw_core_acl_link_group_create()
{
    int rv = 0;
    bcm_field_qset_t    qset;
    bcm_field_group_t   gid;

    BCM_FIELD_QSET_INIT(qset);
	//
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifySrcMac);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDstMac);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyEtherType);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyOuterVlan);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyOuterVlanId);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyOuterVlanPri);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInnerVlanId);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInnerVlanPri);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyIpProtocol);
	//
	//BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPort);
	//BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyStageLookup);
	//
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPorts);
	

    rv = bcm_field_group_create(TS_UNIT, qset, BCM_FIELD_GROUP_PRIO_ANY, &gid);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] group_create fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }
    g_acl_link_gid = gid;

    return 0;
}

int sw_core_acl_base_ip_group_create()
{
    int rv = 0;
    bcm_field_qset_t    qset;
    bcm_field_group_t   gid;

    BCM_FIELD_QSET_INIT(qset);
	//
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifySrcIp);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifySrcIp6);
	//
	//BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPort);
	//BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyStageLookup);
	//
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPorts);

    rv = bcm_field_group_create(TS_UNIT, qset, BCM_FIELD_GROUP_PRIO_ANY, &gid);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] group_create fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }
    g_acl_base_ip_gid = gid;

    return 0;
}

int sw_core_acl_adv_ip_group_create()
{
    int rv = 0;
    bcm_field_qset_t    qset;
    bcm_field_group_t   gid;

    BCM_FIELD_QSET_INIT(qset);
	//
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifySrcIp);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifySrcIp6);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDstIp6);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDstIp);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyL4SrcPort);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyL4DstPort);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyIpProtocol);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDSCP);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyTos);
	//
	//BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPort);
	//BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyStageLookup);
	//
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPorts);
	//inband
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyEtherType);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPorts);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDstIp);

	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifySrcIp6);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDstIp6);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDstMac);
        BCM_FIELD_QSET_ADD(qset, bcmFieldQualifySrcMac);
        BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDstMac);
        BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyEtherType);
        BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyOuterVlan);
        BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyOuterVlanId);
        BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyOuterVlanPri);
        BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInnerVlanId);
        BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInnerVlanPri);

    rv = bcm_field_group_create(TS_UNIT, qset, BCM_FIELD_GROUP_PRIO_ANY, &gid);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] group_create fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }
    g_acl_adv_ip_gid = gid;

    return 0;
}

int sw_core_acl_user_group_create()
{
    int rv = 0;
    bcm_field_qset_t    qset;
    bcm_field_group_t   gid;

    BCM_FIELD_QSET_INIT(qset);
	//
	//BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyUdf);
	//
	//BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPort);
	//BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyStageLookup);
	//
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPorts);

    rv = bcm_field_group_create(TS_UNIT, qset, BCM_FIELD_GROUP_PRIO_ANY, &gid);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] group_create fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }
    g_acl_user_gid = gid;

    return 0;
}


int sw_core_acl_rip_group_create()
{
    int rv = 0;
    bcm_field_qset_t    qset;
    bcm_field_group_t   gid;

	#if 0
    BCM_FIELD_QSET_INIT(qset);
//    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyEtherType);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPorts);
//    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifySrcIp);
//    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDstIp);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyIpProtocol);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyL4SrcPort);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyL4DstPort);    

    rv = bcm_field_group_create(TS_UNIT, qset, BCM_FIELD_GROUP_PRIO_ANY, &gid);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] group_create fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }
    g_acl_rip_gid = gid;
	#else
	g_acl_rip_gid = g_acl_internal_gid;
	#endif

    return 0;
}

int sw_core_acl_ripng_group_create()
{
    int rv = 0;
    bcm_field_qset_t    qset;
    bcm_field_group_t   gid;

	#if 0
    BCM_FIELD_QSET_INIT(qset);
//    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyEtherType);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPorts);
//    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifySrcIp);
//    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDstIp);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyIp6NextHeader);//bcmFieldQualifyIp6NextHeader = bcmFieldQualifyIpProtocol
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyL4SrcPort);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyL4DstPort);    

    rv = bcm_field_group_create(TS_UNIT, qset, BCM_FIELD_GROUP_PRIO_ANY, &gid);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] group_create fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }
    g_acl_ripng_gid = gid;
	#else
	g_acl_ripng_gid = g_acl_internal_gid;
	#endif
	
    return 0;
}



static int g_ospf_eid = 0;

int sw_core_acl_ospf_packet_to_cpu_enable(UINT8 enable)
{
    int rv = 0;

    if(TRUE == enable){
        rv = bcm_field_entry_install(0, g_ospf_eid);
        if(rv != 0){
            print_err("==>[Error] entry_install fail, rv = %d!\r\n", rv);
            return rv;
        }
    }
    else{
        rv = bcm_field_entry_remove(0, g_ospf_eid);
        if(rv != 0){
            print_err("==>[Error] entry_remove fail, rv = %d!\r\n", rv);
            return rv;
        }
    }

    return 0;
}

//bcm-shell fp entry create 15 22
//bcm-shell fp qual 22 IpProtocol 0x59 0xff
//bcm-shell fp action add 22 bcmFieldActionCopyToCpu 0 0
//bcm-shell fp entry install 22

int sw_core_acl_ospf_packet_to_cpu()
{
    int rv = 0;
    int gid = 0;
    UINT8  ipp_data, ipp_mask;
    bcm_pbmp_t    InPorts_data;
    bcm_pbmp_t    InPorts_mask;
    bcm_port_t bcm_port;
    UINT8 port;

    gid = sw_core_acl_internal_group_get();

    rv = bcm_field_entry_create(TS_UNIT, gid, &g_ospf_eid);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] entry_create fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }

    ipp_data = 0x59;
    ipp_mask = 0xff;
    rv = bcm_field_qualify_IpProtocol(TS_UNIT, g_ospf_eid, ipp_data, ipp_mask);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] IpProtocol fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }

    BCM_PBMP_CLEAR(InPorts_mask);
    BCM_PBMP_NEGATE(InPorts_mask, InPorts_mask);
    BCM_PBMP_CLEAR(InPorts_data);
    //ge
    for(port = 1; port <= SYS_SW_GE_PORT_MAX; port++){
        bcm_port = geif_panel_to_sw(port);
        BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
    }
    //xge
    for(port = 1; port <= SYS_SW_XGE_PORT_MAX; port++){
        bcm_port = xgeif_panel_to_sw(port);
        BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
    }

    rv = bcm_field_qualify_InPorts(TS_UNIT, g_ospf_eid, InPorts_data, InPorts_mask);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] qualify_InPorts fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }
    rv = bcm_field_action_add(TS_UNIT, g_ospf_eid, bcmFieldActionCopyToCpu, 0, 0);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] action_add fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }

    sw_core_acl_ospf_packet_to_cpu_enable(TRUE);

    return 0;
}

static int g_rip_eid = 0;

int sw_core_acl_rip_packet_to_cpu_enable(UINT8 enable)
{
    int rv = 0;

    if(TRUE == enable){
        rv = bcm_field_entry_install(0, g_rip_eid);
        if(rv != 0){
            print_err("==>[Error] entry_install fail, rv = %d!\r\n", rv);
            return rv;
        }
    }
    else{
        rv = bcm_field_entry_remove(0, g_rip_eid);
        if(rv != 0){
            print_err("==>[Error] entry_remove fail, rv = %d!\r\n", rv);
            return rv;
        }
    }

    return 0;
}

//bcm-shell fp entry create 15 22
//bcm-shell fp qual 22 IpProtocol 0x11 0xff
//bcm-shell fp qual 22 l4dstport 520 0xffff
//bcm-shell fp qual 22 l4srcport 520 0xffff
//bcm-shell fp action add 22 bcmFieldActionCopyToCpu 0 0
//bcm-shell fp entry install 22

int sw_core_acl_rip_packet_to_cpu()
{
    int rv = 0;
    int gid = 0;
    UINT8  ipp_data, ipp_mask;
    UINT16 src_port, dst_port, port_mask;
    bcm_pbmp_t    InPorts_data;
    bcm_pbmp_t    InPorts_mask;
    bcm_port_t bcm_port;
    UINT8 port;
   

    gid = sw_core_acl_rip_group_get();

    rv = bcm_field_entry_create(TS_UNIT, gid, &g_rip_eid);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] entry_create fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }

    ipp_data = 0x11;//UDP
    ipp_mask = 0xff;
    rv = bcm_field_qualify_IpProtocol(TS_UNIT, g_rip_eid, ipp_data, ipp_mask);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] IpProtocol fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }

    src_port = 520;//RIP
    port_mask = 0xffff;
    rv = bcm_field_qualify_L4SrcPort(TS_UNIT, g_rip_eid, src_port, port_mask);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] L4SrcPort fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }   

    dst_port = 520;//RIP
    port_mask = 0xffff;
    rv = bcm_field_qualify_L4DstPort(TS_UNIT, g_rip_eid, dst_port, port_mask);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] L4DstPort fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }       

    BCM_PBMP_CLEAR(InPorts_mask);
    BCM_PBMP_NEGATE(InPorts_mask, InPorts_mask);
    BCM_PBMP_CLEAR(InPorts_data);
    //ge
    for(port = 1; port <= SYS_SW_GE_PORT_MAX; port++){
        bcm_port = geif_panel_to_sw(port);
        BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
    }
    //xge
    for(port = 1; port <= SYS_SW_XGE_PORT_MAX; port++){
        bcm_port = xgeif_panel_to_sw(port);
        BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
    }

    rv = bcm_field_qualify_InPorts(TS_UNIT, g_rip_eid, InPorts_data, InPorts_mask);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] qualify_InPorts fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }
    
    rv = bcm_field_action_add(TS_UNIT, g_rip_eid, bcmFieldActionCopyToCpu, 0, 0);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] action_add fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }

    sw_core_acl_rip_packet_to_cpu_enable(TRUE);

    return 0;
}

static int g_ripng_eid = 0;

int sw_core_acl_ripng_packet_to_cpu_enable(UINT8 enable)
{
    int rv = 0;

    if(TRUE == enable){
        rv = bcm_field_entry_install(0, g_ripng_eid);
        if(rv != 0){
            print_err("==>[Error] entry_install fail, rv = %d!\r\n", rv);
            return rv;
        }
    }
    else{
        rv = bcm_field_entry_remove(0, g_ripng_eid);
        if(rv != 0){
            print_err("==>[Error] entry_remove fail, rv = %d!\r\n", rv);
            return rv;
        }
    }

    return 0;
}

//bcm-shell fp entry create 15 22
//bcm-shell fp qual 22 Ip6NextHeader 0x11 0xff
//bcm-shell fp qual 22 l4dstport 521 0xffff
//bcm-shell fp qual 22 l4srcport 521 0xffff
//bcm-shell fp action add 22 bcmFieldActionCopyToCpu 0 0
//bcm-shell fp entry install 22
int sw_core_acl_ripng_packet_to_cpu()
{
    int rv = 0;
    int gid = 0;
    UINT8  ipp_data, ipp_mask;
    UINT16 src_port, dst_port, port_mask;
    bcm_pbmp_t    InPorts_data;
    bcm_pbmp_t    InPorts_mask;
    bcm_port_t bcm_port;
    UINT8 port;
   

    gid = sw_core_acl_ripng_group_get();

    rv = bcm_field_entry_create(TS_UNIT, gid, &g_ripng_eid);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] entry_create fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }

    ipp_data = 0x11;//UDP
    ipp_mask = 0xff;
    rv = bcm_field_qualify_Ip6NextHeader(TS_UNIT, g_ripng_eid, ipp_data, ipp_mask);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] Ip6NextHeader fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }  

    src_port = 521;//RIPNG
    port_mask = 0xffff;
    rv = bcm_field_qualify_L4SrcPort(TS_UNIT, g_ripng_eid, src_port, port_mask);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] L4SrcPort fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }   

    dst_port = 521;//RIPNG
    port_mask = 0xffff;
    rv = bcm_field_qualify_L4DstPort(TS_UNIT, g_ripng_eid, dst_port, port_mask);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] L4DstPort fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }       

    BCM_PBMP_CLEAR(InPorts_mask);
    BCM_PBMP_NEGATE(InPorts_mask, InPorts_mask);
    BCM_PBMP_CLEAR(InPorts_data);
    //ge
    for(port = 1; port <= SYS_SW_GE_PORT_MAX; port++){
        bcm_port = geif_panel_to_sw(port);
        BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
    }
    //xge
    for(port = 1; port <= SYS_SW_XGE_PORT_MAX; port++){
        bcm_port = xgeif_panel_to_sw(port);
        BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
    }

    rv = bcm_field_qualify_InPorts(TS_UNIT, g_ripng_eid, InPorts_data, InPorts_mask);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] qualify_InPorts fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }
    
    rv = bcm_field_action_add(TS_UNIT, g_ripng_eid, bcmFieldActionCopyToCpu, 0, 0);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] action_add fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }

    sw_core_acl_ripng_packet_to_cpu_enable(TRUE);

    return 0;
}



int sw_core_acl_init()
{
	sw_core_acl_internal_group_create();
    sw_core_acl_link_group_create();
    sw_core_acl_base_ip_group_create();
	sw_core_acl_adv_ip_group_create();
    sw_core_acl_user_group_create();
    sw_core_acl_rip_group_create();
    sw_core_acl_ripng_group_create();

    sw_core_acl_ospf_packet_to_cpu();
    sw_core_acl_rip_packet_to_cpu();
    sw_core_acl_ripng_packet_to_cpu();
    
    return 0;
}


