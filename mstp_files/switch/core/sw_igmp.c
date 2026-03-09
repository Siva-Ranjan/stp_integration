/*
 * FileName:         -sw_igmp.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:          Date: 2018-03-20
 * 
 */
#include <log.h>
	
#include <app_types.h>
#include <ipc_global.h>
#include <port_parse.h>
#include <app_global.h>
	
#include <bcm/types.h>
#include <bcm/switch.h>
#include <bcm/error.h>
#include <bcm/mcast.h>
#include <bcm/l2.h>

#include <switch.h>
#include <switch_err.h>
#include <sw_igmp.h>
#include <igmp.h>
#include <err.h> 


#define IGMP_QUERY_TIMER_MAX 720000

int g_igmp_query_v2_flag = 0;

int sw_cmd_igmp_init()
{
	return RT_OK;
	int rv = RT_OK;
	int unit = 0;
	
	/* Initialize the L2 multicast module. */
	rv = bcm_mcast_init(unit);
	if (rv < BCM_E_NONE){
		print_err("%s [%d]", bcm_errmsg(rv), rv);
		return RT_ERR;
	}

	PRINT_LOG(PRINT_VAL, "IGMP init done...");
	
	return RT_OK;
}


int sw_cmd_igmp_addr_add(void *data_add)
{
	int rv = RT_OK;
	int unit = 0;
	
	bcm_mcast_addr_t mcaddr;	
    sal_mac_addr_t	mac_address;
	mcast_msg *msg_add = NULL;
	msg_add = (mcast_msg *)data_add;
	
    mac_address[0] = 0x1;
    mac_address[1] = 0;
    mac_address[2] = 0;
    mac_address[3] = 0;
    mac_address[4] = 0;
    mac_address[5] = 0x1;
	
	bcm_vlan_t vlan_id = 0;
	bcm_port_t tag_phy_port = 0;
	bcm_port_t untag_phy_port = 0;
	int cos_dst = 0;
	int mcindex = -1;
	
	PRINT_LOG(PRINT_VAL, "msg->msg[%s]", msg_add->msg);

	char *str_mac = NULL;
	char *str_vid = NULL;
	char *str_tagport = NULL;
	char *str_untagport = NULL;
	
	str_mac = strtok(msg_add->msg, ",");
	sscanf(str_mac, "%2x:%2x:%2x:%2x:%2x:%2x"
			, mac_address, mac_address+1, mac_address+2
			, mac_address+3, mac_address+4, mac_address+5);
		
	str_vid = strtok(NULL, ",");	
	vlan_id = atoi(str_vid);
	
	str_tagport = strtok(NULL, ",");
	tag_phy_port = atoi(str_tagport);

	str_untagport = strtok(NULL, ",");
	untag_phy_port = atoi(str_untagport);
	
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
		return RT_ERR;
	}
	
	PRINT_LOG(PRINT_VAL, "IGMP add done...");
	return RT_OK;
}


int sw_cmd_igmp_addr_del(void *data_del)
{
	int rv = RT_OK;
	int unit = 0;
	bcm_mac_t mac;
	bcm_vlan_t vlan_id;
	
	mcast_msg *msg_del = NULL;
	msg_del = (mcast_msg *)data_del;
	char *str_mac = NULL;
	char *str_vid = NULL;
	
	PRINT_LOG(PRINT_VAL, "msg->msg[%s]", msg_del->msg);
		
	str_mac = strtok(msg_del->msg, ",");
	sscanf(str_mac, "%2x:%2x:%2x:%2x:%2x:%2x"
			, mac, mac+1, mac+2
			, mac+3, mac+4, mac+5);
		
	str_vid = strtok(NULL, ",");	
	vlan_id = atoi(str_vid);
		
	rv = bcm_mcast_addr_remove(unit , mac, vlan_id);
	if (rv != BCM_E_NONE){
		print_err("bcm_mcast_addr_remove(): %s (%d)", bcm_errmsg(rv), rv);
		return RT_ERR;
	}

	
	PRINT_LOG(PRINT_VAL, "IGMP remove done...");
	return RT_OK;
}

int sw_cmd_igmp_join(void *data_join)
{
	int rv = RT_OK;
	int unit = 0;
	bcm_mcast_addr_t mcaddr;	
    sal_mac_addr_t	mac_address;
	bcm_pbmp_t	rtrpbmp;
	
	mcast_msg *msg_join = NULL;
	msg_join = (mcast_msg *)data_join;

	uint32 vlan_id = 0, phy_port_id = 0;
	u8_t *str_mac = NULL, *str_vid = NULL, *str_port = NULL;
	
	int cos_dst = 0;
	int mcindex = -1;
	//mcaddr.cos_dst = cos_dst;
	//mcaddr.l2mc_index = mcindex;
	
	PRINT_LOG(PRINT_VAL, "msg_join:%s", msg_join->msg);
	str_mac = strtok(msg_join->msg, ",");
	
	PRINT_LOG(PRINT_VAL, "str_mac:%s", str_mac);
	sscanf(str_mac, "%2x:%2x:%2x:%2x:%2x:%2x"
			, mac_address, mac_address+1, mac_address+2
			, mac_address+3, mac_address+4, mac_address+5);
		
	str_vid = strtok(NULL, ",");	
	PRINT_LOG(PRINT_VAL, "str_vid:%s", str_vid);
	vlan_id = atoi(str_vid);
	
	str_port = strtok(NULL, ",");	
	PRINT_LOG(PRINT_VAL, "str_port:%s", str_port);
	phy_port_id = atoi(str_port);

	//BCM_PBMP_PORT_SET(mcaddr.pbmp, phy_port_id);	
	//bcm_mcast_addr_t_init(&mcaddr, mac_address, vlan_id);

/*
extern int bcm_mcast_join(
    int unit, 
    bcm_mac_t mcMacAddr, 
    bcm_vlan_t vlanId, 
    int srcPort, 
    bcm_mcast_addr_t *mcaddr, 
    bcm_pbmp_t *allRouterBmp);
*/
	/* Add a given port to the membership of a given multicast group. */
	rv = bcm_mcast_join(unit, mac_address, vlan_id
					, phy_port_id, &mcaddr, &rtrpbmp);
	switch (rv) {
		case MCAST_JOIN_ADDED:			
			PRINT_LOG(PRINT_VAL, "IGMP join , port(%d) added... ", phy_port_id);
			return rv;
		case MCAST_JOIN_UPDATED:
			PRINT_LOG(PRINT_VAL, "IGMP join , port(%d) updated... ", phy_port_id);
			return rv;
		default:			
			PRINT_LOG(PRINT_VAL, "IGMP join , port(%d) complete... ", phy_port_id);
			return rv;
	}
	
	return RT_OK;
}

int sw_cmd_igmp_leave(void *data_leave)
{
	int rv = RT_OK;
	int unit = 0;
	bcm_mcast_addr_t mcaddr;	
    sal_mac_addr_t	mac_address;
	
	mcast_msg *msg_leave = NULL;
	msg_leave = (mcast_msg *)data_leave;

	uint32 vlan_id = 0, phy_port_id = 0;
	u8_t *str_mac = NULL, *str_vid = NULL, *str_port = NULL;
	
	int cos_dst = 0;
	int mcindex = -1;
	//mcaddr.cos_dst = cos_dst;
	//mcaddr.l2mc_index = mcindex;
	
	PRINT_LOG(PRINT_VAL, "msg_leave:%s", msg_leave->msg);
	str_mac = strtok(msg_leave->msg, ",");
	
	PRINT_LOG(PRINT_VAL, "str_mac:%s", str_mac);
	sscanf(str_mac, "%2x:%2x:%2x:%2x:%2x:%2x"
			, mac_address, mac_address+1, mac_address+2
			, mac_address+3, mac_address+4, mac_address+5);
		
	str_vid = strtok(NULL, ",");	
	PRINT_LOG(PRINT_VAL, "str_vid:%s", str_vid);
	vlan_id = atoi(str_vid);
	
	str_port = strtok(NULL, ",");	
	PRINT_LOG(PRINT_VAL, "str_port:%s", str_port);
	phy_port_id = atoi(str_port);

	//BCM_PBMP_PORT_SET(mcaddr.pbmp, phy_port_id);	
	//bcm_mcast_addr_t_init(&mcaddr, mac_address, vlan_id);

/*
extern int bcm_mcast_join(
    int unit, 
    bcm_mac_t mcMacAddr, 
    bcm_vlan_t vlanId, 
    int srcPort, 
    bcm_mcast_addr_t *mcaddr, 
    bcm_pbmp_t *allRouterBmp);
*/
	/* Add a given port to the membership of a given multicast group. */
	rv = bcm_mcast_leave(unit, mac_address, vlan_id, phy_port_id);
	switch (rv) {
		case MCAST_LEAVE_NOTFOUND:
			PRINT_LOG(PRINT_VAL, "IGMP leave , port(%d) not found... ", phy_port_id);
			return rv;
		case MCAST_LEAVE_DELETED:			
			PRINT_LOG(PRINT_VAL, "IGMP leave , port(%d) delete... ", phy_port_id);
			return rv;
		case MCAST_LEAVE_UPDATED:
			PRINT_LOG(PRINT_VAL, "IGMP leave , port(%d) updated... ", phy_port_id);
			return rv;
		default:			
			PRINT_LOG(PRINT_VAL, "IGMP leave , port(%d) complete... ", phy_port_id);
			return rv;
	}
	
	return RT_OK;
}


int sw_cmd_igmp_query_v2_flag_set(int query_v2_flag)
{
	int rv = RT_OK;		
	g_igmp_query_v2_flag = query_v2_flag;

	return rv;
}

int sw_cmd_igmp_query_v2_flag_get(int *query_v2_flag)
{
	int rv = RT_OK;	
	*query_v2_flag = g_igmp_query_v2_flag;
	
	return rv;
}

///////////////////////////////////////////////////////////////////////
//added by mandy @20190523 for debug

int ts_sw_mcast_l2_addr_add(UINT8 *mac, UINT16 vlanId, int group)
{
    int rv = EXIT_OK;
    bcm_l2_addr_t l2_addr;

    rv = bcm_l2_addr_get(TS_UNIT, mac, vlanId, &l2_addr);
    if(0 == rv && l2_addr.l2mc_group == group){
        return 0;
    }
    
    bcm_l2_addr_t_init(&l2_addr, mac, vlanId);
    
    l2_addr.flags = BCM_L2_STATIC;
    l2_addr.l2mc_group = group;
    
    rv = bcm_l2_addr_add(TS_UNIT, &l2_addr);
    if(rv != 0){
        print_err("==>[Error] l2_addr_add fail, rv = %d!", rv);
        return rv;
    }

    return 0;
}

int ts_sw_mcast_l2_addr_delete(UINT8 *mac, UINT16 vlanId)
{
    int rv = EXIT_OK;
    bcm_l2_addr_t l2_addr;

    rv = bcm_l2_addr_get(TS_UNIT, mac, vlanId, &l2_addr);
    if(BCM_E_NOT_FOUND == rv){
        return 0;
    }

    rv = bcm_l2_addr_delete(TS_UNIT, mac, vlanId);
    if(rv != 0){
        print_err("==>[Error] l2_addr_delete fail, rv = %d!", rv);
        return rv;
    }

    return 0;
}

int ts_sw_mcast_group_create(int *out_group)
{
    int rv = 0;
    
    rv = bcm_multicast_create(TS_UNIT, BCM_MULTICAST_TYPE_VLAN, out_group);
    if(rv != 0){
        print_err("==>[Error] rv = %d!", rv);
        return rv;
    }

    return 0;
}

int ts_sw_mcast_group_destroy(int group)
{
    int rv = 0;

    rv = bcm_multicast_destroy(TS_UNIT, group);
    if(rv != 0){
        print_err("==>[Error] group = 0x%x(%d), rv = %d!", group, group, rv);
        return rv;
    }

    return 0;
}


//pon_portId range: from 1 to MAX
int ts_sw_mcast_member_port_add(int group, UINT8 pon_portId)
{
    int rv = 0;
    bcm_gport_t gport;
    int encap_id;
    int phy_portId;
    bcm_gport_t vlan_port_id;
    
    phy_portId = if_panel_to_sw(pon_portId);
    vlan_port_id = ts_sw_mcast_vport_id_get(pon_portId);

    BCM_GPORT_LOCAL_SET(gport, phy_portId);

    rv = bcm_multicast_vlan_encap_get(TS_UNIT, group, gport, vlan_port_id, &encap_id);
    if(rv != 0){
        print_err("==>[Error] multicast_vlan_encap_get fail, rv = %d!", rv);
        return rv;
    }

    rv = bcm_multicast_egress_add(TS_UNIT, group, gport, encap_id);
    if(rv != 0){
        print_err("==>[Error] multicast_egress_add fail, group = 0x%x(%d), pon_portId = %d, phy_portId = %d, rv = %d!", group, group, pon_portId, phy_portId, rv);
        return rv;
    }

    return 0;
}

//pon_portId range: from 1 to MAX
int ts_sw_mcast_member_port_remove(int group, UINT8 pon_portId)
{
    int rv = 0;
    bcm_gport_t gport;
    int encap_id;
    int phy_portId;
    bcm_gport_t vlan_port_id;
    
    phy_portId = if_panel_to_sw(pon_portId);
    vlan_port_id = ts_sw_mcast_vport_id_get(pon_portId);

    BCM_GPORT_LOCAL_SET(gport, phy_portId);

    rv = bcm_multicast_vlan_encap_get(TS_UNIT, group, gport, vlan_port_id, &encap_id);
    if(rv != 0){
        print_err("==>[Error] multicast_vlan_encap_get fail, rv = %d!", rv);
        return rv;
    }

    rv = bcm_multicast_egress_delete(TS_UNIT, group, gport, encap_id);
    if(rv != 0){
        print_err("==>[Error] multicast_egress_delete fail, group = 0x%x(%d), pon_portId = %d, phy_portId = %d, rv = %d!", group, group, pon_portId, phy_portId, rv);
        return rv;
    }

    return 0;
}


int sw_cmd_multicast_group_create(char *data)
{
    int rv = EXIT_OK;
    mcast_msg *st = NULL;
    ts_sw_mcast_cfg *p_mcast_cfg;
    bcm_multicast_t group = 0;
    UINT8 portId, phy_portId;
    bcm_gport_t gport;
    int encap_id;
    bcm_gport_t vlan_port_id;

    st = (mcast_msg *)data;
    
    rv = bcm_multicast_create(TS_UNIT, BCM_MULTICAST_TYPE_VLAN, &group);
    if(rv != 0){
        print_err("==>[Error] rv = %d!", rv);
        return rv;
    }
    
    printf("\r\n==> group = 0x%x (%d)\r\n", group, group);

    for(portId = 1; portId <= SYS_PON_PORT_MAX; portId++){
        phy_portId = if_panel_to_sw(portId);
        vlan_port_id = ts_sw_mcast_vport_id_get(portId);
    
        BCM_GPORT_LOCAL_SET(gport, phy_portId);
        rv = bcm_multicast_vlan_encap_get(TS_UNIT, group, gport, vlan_port_id, &encap_id);
        if(rv != 0)
            printf("==> PON%d: phy_portId = %d, gport = %d, encap_id = Unknown\r\n", portId, phy_portId, gport);
        else
            printf("==> PON%d: phy_portId = %d, gport = %d, encap_id = 0x%x (%d)\r\n", portId, phy_portId, gport, encap_id, encap_id);
    }

    return EXIT_OK;
}

int sw_cmd_multicast_l2_addr_add(char *data)
{
    int rv = EXIT_OK;
    mcast_msg *st = NULL;
    ts_sw_mcast_cfg *p_mcast_cfg;
    bcm_l2_addr_t l2_addr;

    st = (mcast_msg *)data;
    p_mcast_cfg = (ts_sw_mcast_cfg *)st->msg;
    
    print_warn("\r\n==> mac = %02x:%02x:%02x:%02x:%02x:%02x, vlanId = %d, group = 0x%x(%d), flag = 0x%x", p_mcast_cfg->mac[0], p_mcast_cfg->mac[1], p_mcast_cfg->mac[2]
                      , p_mcast_cfg->mac[3], p_mcast_cfg->mac[4], p_mcast_cfg->mac[5]
                      , p_mcast_cfg->vlanId, p_mcast_cfg->group, p_mcast_cfg->group
                      , p_mcast_cfg->flag);
    
    bcm_l2_addr_t_init(&l2_addr, p_mcast_cfg->mac, p_mcast_cfg->vlanId);
    if(0 == p_mcast_cfg->flag)
        l2_addr.flags = BCM_L2_STATIC;
    
    l2_addr.l2mc_group = p_mcast_cfg->group;
    
    rv = bcm_l2_addr_add(TS_UNIT, &l2_addr);
    if(rv != 0){
        print_err("==>[Error] l2_addr_add fail, rv = %d!", rv);
        return rv;
    }

    return EXIT_OK;
}

int sw_cmd_vlan_port_create(char *data)
{
    int rv = EXIT_OK;
    mcast_msg *st = NULL;
    ts_sw_vlan_port_cfg *p_vlan_port_cfg;
    bcm_vlan_port_t vlan_port;
    int phy_portId;
    bcm_gport_t gport;

    st = (mcast_msg *)data;
    p_vlan_port_cfg = (ts_sw_vlan_port_cfg *)st->msg;

    bcm_vlan_port_t_init(&vlan_port);

    phy_portId = ponif_panel_to_sw(p_vlan_port_cfg->pon_id);
    BCM_GPORT_LOCAL_SET(gport, phy_portId);

    vlan_port.port = gport;
    vlan_port.criteria = p_vlan_port_cfg->criteria;
    vlan_port.flags = p_vlan_port_cfg->flags;
    vlan_port.match_tunnel_value = p_vlan_port_cfg->match_tunnel_value;
    vlan_port.match_vlan = p_vlan_port_cfg->match_vlan;
    vlan_port.egress_tunnel_value = p_vlan_port_cfg->egress_tunnel_value;
    vlan_port.egress_vlan = p_vlan_port_cfg->egress_vlan;

    rv = bcm_vlan_port_create(TS_UNIT, &vlan_port);
    if(rv != 0){
        print_err("==>[Error] rv = %d!", rv);
        return rv;
    }

    printf("\r\n==> vlan_port_id = 0x%x (%d)\r\n", vlan_port.vlan_port_id, vlan_port.vlan_port_id);

    return EXIT_OK;
}

int sw_cmd_vlan_port_destroy(char *data)
{
    int rv = EXIT_OK;
    mcast_msg *st = NULL;
    ts_sw_vlan_port_cfg *p_vlan_port_cfg;

    st = (mcast_msg *)data;
    p_vlan_port_cfg = (ts_sw_vlan_port_cfg *)st->msg;

    rv = bcm_vlan_port_destroy(TS_UNIT, p_vlan_port_cfg->vlan_port_id);
    if(rv != 0){
        print_err("==>[Error] rv = %d!", rv);
        return rv;
    }

    return EXIT_OK;
}

int sw_cmd_vlan_port_show(char *data)
{
    int rv = EXIT_OK;
    mcast_msg *st = NULL;
    ts_sw_vlan_port_cfg *p_vlan_port_cfg;
    bcm_vlan_port_t vlan_port;
    int vlan_port_id;
    int index;
    int phy_portId, pon_id;
    
    st = (mcast_msg *)data;
    p_vlan_port_cfg = (ts_sw_vlan_port_cfg *)st->msg;

    printf("\r\n");
    switch(p_vlan_port_cfg->flags){
        case 2:
            bcm_vlan_port_t_init(&vlan_port);
            vlan_port.flags = BCM_VLAN_PORT_WITH_ID;
            vlan_port.vlan_port_id = p_vlan_port_cfg->vlan_port_id;
            
            rv = bcm_vlan_port_find(TS_UNIT, &vlan_port);
            if(rv != 0){
                print_err("==>[Error] rv = %d!", rv);
                return rv;
            }
            phy_portId = BCM_GPORT_LOCAL_GET(vlan_port.port);
            if(phy_portId >= 0)
                pon_id = if_sw_to_panel(phy_portId);
            else
                pon_id = 0;
            
            printf("**************************************************\r\n");
            printf("==> vlan_port_id: 0x%x(%d)\r\n", vlan_port.vlan_port_id, vlan_port.vlan_port_id);
            printf("    criteria: %d\r\n", vlan_port.criteria);
            printf("    flags: 0x%x\r\n", vlan_port.flags);
            printf("    vsi: %d\r\n", vlan_port.vsi);
            printf("    match_vlan: %d\r\n", vlan_port.match_vlan);
            printf("    match_inner_vlan: %d\r\n", vlan_port.match_inner_vlan);
            printf("    match_pcp: %d\r\n", vlan_port.match_pcp);
            printf("    match_tunnel_value: %d\r\n", vlan_port.match_tunnel_value);
            printf("    match_ethertype: 0x%04x\r\n", vlan_port.match_ethertype);
            printf("    port: 0x%x (phy_portId = %d, pon_id = %d)\r\n", vlan_port.port, phy_portId, pon_id);
            printf("    pkt_pri: %d\r\n", vlan_port.pkt_pri);
            printf("    pkt_cfi: %d\r\n", vlan_port.pkt_cfi);
            printf("    egress_service_tpid: 0x%04x\r\n", vlan_port.egress_service_tpid);
            printf("    egress_vlan: %d\r\n", vlan_port.egress_vlan);
            printf("    egress_inner_vlan: %d\r\n", vlan_port.egress_inner_vlan);
            printf("    egress_tunnel_value: %d\r\n", vlan_port.egress_tunnel_value);
            printf("    encap_id: %d\r\n", vlan_port.encap_id);
            printf("    qos_map_id: %d\r\n", vlan_port.qos_map_id);
            printf("    policer_id: %d\r\n", vlan_port.policer_id);
            printf("    egress_policer_id: %d\r\n", vlan_port.egress_policer_id);
            printf("    failover_id: %d\r\n", vlan_port.failover_id);
            printf("    failover_port_id: %d\r\n", vlan_port.failover_port_id);
            printf("    failover_mc_group: %d\r\n", vlan_port.failover_mc_group);
            printf("    ingress_failover_id: %d\r\n", vlan_port.ingress_failover_id);
            printf("    egress_failover_id: %d\r\n", vlan_port.egress_failover_id);
            printf("    egress_failover_port_id: %d\r\n", vlan_port.egress_failover_port_id);
            printf("    ingress_network_group_id: %d\r\n", vlan_port.ingress_network_group_id);
            printf("    egress_network_group_id: %d\r\n", vlan_port.egress_network_group_id);
            printf("    inlif_counting_profile: %d\r\n", vlan_port.inlif_counting_profile);
            printf("    outlif_counting_profile: %d\r\n", vlan_port.outlif_counting_profile);
            printf("    if_class: %d\r\n", vlan_port.if_class);
            printf("    tunnel_id: %d\r\n", vlan_port.tunnel_id);
            printf("**************************************************\r\n");
            break;
        case 1:
            for(vlan_port_id = VLAN_PORT_ID_MIN, index = 0; vlan_port_id <= VLAN_PORT_ID_MAX; vlan_port_id++){
                bcm_vlan_port_t_init(&vlan_port);
                vlan_port.flags = BCM_VLAN_PORT_WITH_ID;
                vlan_port.vlan_port_id = vlan_port_id;
                
                rv = bcm_vlan_port_find(TS_UNIT, &vlan_port);
                if(rv != 0){
                    continue;
                }
                phy_portId = BCM_GPORT_LOCAL_GET(vlan_port.port);
                if(phy_portId >= 0)
                    pon_id = if_sw_to_panel(phy_portId);
                else
                    pon_id = 0;
                if(pon_id != p_vlan_port_cfg->pon_id)
                    continue;
                
                index++;
                
                printf("**************************************************START\r\n");
                printf("    pon_id: %d\r\n", pon_id);
                printf("    index: %d\r\n", index);
                printf("==> vlan_port_id: 0x%x(%d)\r\n", vlan_port.vlan_port_id, vlan_port.vlan_port_id);
                printf("    criteria: %d\r\n", vlan_port.criteria);
                printf("    flags: 0x%x\r\n", vlan_port.flags);
                printf("    vsi: %d\r\n", vlan_port.vsi);
                printf("    match_vlan: %d\r\n", vlan_port.match_vlan);
                printf("    match_inner_vlan: %d\r\n", vlan_port.match_inner_vlan);
                printf("    match_pcp: %d\r\n", vlan_port.match_pcp);
                printf("    match_tunnel_value: %d\r\n", vlan_port.match_tunnel_value);
                printf("    match_ethertype: 0x%04x\r\n", vlan_port.match_ethertype);
                printf("    port: 0x%x (phy_portId = %d, pon_id = %d)\r\n", vlan_port.port, phy_portId, pon_id);
                printf("    pkt_pri: %d\r\n", vlan_port.pkt_pri);
                printf("    pkt_cfi: %d\r\n", vlan_port.pkt_cfi);
                printf("    egress_service_tpid: 0x%04x\r\n", vlan_port.egress_service_tpid);
                printf("    egress_vlan: %d\r\n", vlan_port.egress_vlan);
                printf("    egress_inner_vlan: %d\r\n", vlan_port.egress_inner_vlan);
                printf("    egress_tunnel_value: %d\r\n", vlan_port.egress_tunnel_value);
                printf("    encap_id: %d\r\n", vlan_port.encap_id);
                printf("    qos_map_id: %d\r\n", vlan_port.qos_map_id);
                printf("    policer_id: %d\r\n", vlan_port.policer_id);
                printf("    egress_policer_id: %d\r\n", vlan_port.egress_policer_id);
                printf("    failover_id: %d\r\n", vlan_port.failover_id);
                printf("    failover_port_id: %d\r\n", vlan_port.failover_port_id);
                printf("    failover_mc_group: %d\r\n", vlan_port.failover_mc_group);
                printf("    ingress_failover_id: %d\r\n", vlan_port.ingress_failover_id);
                printf("    egress_failover_id: %d\r\n", vlan_port.egress_failover_id);
                printf("    egress_failover_port_id: %d\r\n", vlan_port.egress_failover_port_id);
                printf("    ingress_network_group_id: %d\r\n", vlan_port.ingress_network_group_id);
                printf("    egress_network_group_id: %d\r\n", vlan_port.egress_network_group_id);
                printf("    inlif_counting_profile: %d\r\n", vlan_port.inlif_counting_profile);
                printf("    outlif_counting_profile: %d\r\n", vlan_port.outlif_counting_profile);
                printf("    if_class: %d\r\n", vlan_port.if_class);
                printf("    tunnel_id: %d\r\n", vlan_port.tunnel_id);
                printf("**************************************************END\r\n");
            
            }

            break;
        default:
            for(vlan_port_id = VLAN_PORT_ID_MIN, index = 0; vlan_port_id <= VLAN_PORT_ID_MAX; vlan_port_id++){
                bcm_vlan_port_t_init(&vlan_port);
                vlan_port.flags = BCM_VLAN_PORT_WITH_ID;
                vlan_port.vlan_port_id = vlan_port_id;
                
                rv = bcm_vlan_port_find(TS_UNIT, &vlan_port);
                if(rv != 0){
                    continue;
                }
                index++;
            
                phy_portId = BCM_GPORT_LOCAL_GET(vlan_port.port);
                if(phy_portId >= 0)
                    pon_id = if_sw_to_panel(phy_portId);
                else
                    pon_id = 0;
            
                printf("**************************************************START\r\n");
                printf("    index: %d\r\n", index);
                printf("==> vlan_port_id: 0x%x(%d)\r\n", vlan_port.vlan_port_id, vlan_port.vlan_port_id);
                printf("    criteria: %d\r\n", vlan_port.criteria);
                printf("    flags: 0x%x\r\n", vlan_port.flags);
                printf("    vsi: %d\r\n", vlan_port.vsi);
                printf("    match_vlan: %d\r\n", vlan_port.match_vlan);
                printf("    match_inner_vlan: %d\r\n", vlan_port.match_inner_vlan);
                printf("    match_pcp: %d\r\n", vlan_port.match_pcp);
                printf("    match_tunnel_value: %d\r\n", vlan_port.match_tunnel_value);
                printf("    match_ethertype: 0x%04x\r\n", vlan_port.match_ethertype);
                printf("    port: 0x%x (phy_portId = %d, pon_id = %d)\r\n", vlan_port.port, phy_portId, pon_id);
                printf("    pkt_pri: %d\r\n", vlan_port.pkt_pri);
                printf("    pkt_cfi: %d\r\n", vlan_port.pkt_cfi);
                printf("    egress_service_tpid: 0x%04x\r\n", vlan_port.egress_service_tpid);
                printf("    egress_vlan: %d\r\n", vlan_port.egress_vlan);
                printf("    egress_inner_vlan: %d\r\n", vlan_port.egress_inner_vlan);
                printf("    egress_tunnel_value: %d\r\n", vlan_port.egress_tunnel_value);
                printf("    encap_id: %d\r\n", vlan_port.encap_id);
                printf("    qos_map_id: %d\r\n", vlan_port.qos_map_id);
                printf("    policer_id: %d\r\n", vlan_port.policer_id);
                printf("    egress_policer_id: %d\r\n", vlan_port.egress_policer_id);
                printf("    failover_id: %d\r\n", vlan_port.failover_id);
                printf("    failover_port_id: %d\r\n", vlan_port.failover_port_id);
                printf("    failover_mc_group: %d\r\n", vlan_port.failover_mc_group);
                printf("    ingress_failover_id: %d\r\n", vlan_port.ingress_failover_id);
                printf("    egress_failover_id: %d\r\n", vlan_port.egress_failover_id);
                printf("    egress_failover_port_id: %d\r\n", vlan_port.egress_failover_port_id);
                printf("    ingress_network_group_id: %d\r\n", vlan_port.ingress_network_group_id);
                printf("    egress_network_group_id: %d\r\n", vlan_port.egress_network_group_id);
                printf("    inlif_counting_profile: %d\r\n", vlan_port.inlif_counting_profile);
                printf("    outlif_counting_profile: %d\r\n", vlan_port.outlif_counting_profile);
                printf("    if_class: %d\r\n", vlan_port.if_class);
                printf("    tunnel_id: %d\r\n", vlan_port.tunnel_id);
                printf("**************************************************END\r\n");
            
            }

            break;
    }

    return EXIT_OK;
}

int sw_cmd_multicast_vlan_encap_get(char *data)
{
    int rv = EXIT_OK;
    mcast_msg *st = NULL;
    ts_sw_mcast_cfg *p_mcast_cfg;
    int phy_portId;
    bcm_gport_t gport;
    int encap_id;

    st = (mcast_msg *)data;
    p_mcast_cfg = (ts_sw_mcast_cfg *)st->msg;

    phy_portId = ponif_panel_to_sw(p_mcast_cfg->pon_id);
    BCM_GPORT_LOCAL_SET(gport, phy_portId);

    rv = bcm_multicast_vlan_encap_get(TS_UNIT, p_mcast_cfg->group, gport, p_mcast_cfg->vlan_port_id, &encap_id);
    if(rv){
        print_err("==>[Error] rv = %d!", rv);
        return rv;
    }

    printf("\r\n==> PON%d: phy_portId = %d, gport = %d, encap_id = 0x%x (%d)\r\n", p_mcast_cfg->pon_id, phy_portId, gport, encap_id, encap_id);

    return EXIT_OK;
}

int sw_cmd_vlan_control_vlan_set(char *data)
{
    int rv = EXIT_OK;
    mcast_msg *st = NULL;
    ts_sw_vlan_control_cfg *p_vlan_control_cfg;
    bcm_vlan_control_vlan_t vlan_control;

    st = (mcast_msg *)data;
    p_vlan_control_cfg = (ts_sw_vlan_control_cfg *)st->msg;

    bcm_vlan_control_vlan_t_init(&vlan_control);

    vlan_control.broadcast_group = p_vlan_control_cfg->bc_group;
    vlan_control.unknown_multicast_group = p_vlan_control_cfg->un_mc_group;
    vlan_control.unknown_unicast_group = p_vlan_control_cfg->un_uc_group;
    vlan_control.vp_mc_ctrl = p_vlan_control_cfg->vp_mc_ctrl;
    
    vlan_control.l2_mcast_flood_mode = p_vlan_control_cfg->l2_mc_flood;
    vlan_control.ip4_mcast_flood_mode = p_vlan_control_cfg->ip4_mc_flood;  
    vlan_control.ip6_mcast_flood_mode = p_vlan_control_cfg->ip6_mc_flood;
    
    vlan_control.protocol_pkt.igmp_report_leave_action = p_vlan_control_cfg->igmp_report_leave;
    vlan_control.protocol_pkt.igmp_query_action = p_vlan_control_cfg->igmp_query;
    
    rv = bcm_vlan_control_vlan_set(TS_UNIT, p_vlan_control_cfg->vlanId, vlan_control);
    if(rv != 0){
        print_err("==>[Error] rv = %d!",  rv);
        return rv;
    }

    return EXIT_OK;
}

int sw_cmd_vlan_translate_action_add(char *data)
{
    int rv = EXIT_OK;
    mcast_msg *st = NULL;
    ts_sw_vlan_translate_cfg *p_vlan_translate_cfg;
    bcm_vlan_action_set_t action;

    st = (mcast_msg *)data;
    p_vlan_translate_cfg = (ts_sw_vlan_translate_cfg *)st->msg;

    bcm_vlan_action_set_t_init(&action);

    action.new_outer_vlan = p_vlan_translate_cfg->new_outer_vlan;
    action.new_inner_vlan = p_vlan_translate_cfg->new_inner_vlan;
    action.new_inner_pkt_prio = p_vlan_translate_cfg->new_inner_pkt_prio;
    //dt_outer
    action.dt_outer = p_vlan_translate_cfg->dt_outer;
    action.dt_outer_prio = p_vlan_translate_cfg->dt_outer_prio;
    action.dt_outer_pkt_prio = p_vlan_translate_cfg->dt_outer_pkt_prio;
    //dt_inner
    action.dt_inner = p_vlan_translate_cfg->dt_inner;
    action.dt_inner_prio = p_vlan_translate_cfg->dt_inner_prio;
    action.dt_inner_pkt_prio = p_vlan_translate_cfg->dt_inner_pkt_prio;
    //ot_outer
    action.ot_outer = p_vlan_translate_cfg->ot_outer;
    action.ot_outer_prio = p_vlan_translate_cfg->ot_outer_prio;
    action.ot_outer_pkt_prio = p_vlan_translate_cfg->ot_outer_pkt_prio;
    //ot_inner
    action.ot_inner = p_vlan_translate_cfg->ot_inner;
    action.ot_inner_pkt_prio = p_vlan_translate_cfg->ot_inner_pkt_prio;
    //it_outer
    action.it_outer = p_vlan_translate_cfg->it_outer;
    action.it_outer_pkt_prio = p_vlan_translate_cfg->it_outer_pkt_prio;
    //it_inner
    action.it_inner = p_vlan_translate_cfg->it_inner;
    action.it_inner_prio = p_vlan_translate_cfg->it_inner_prio;
    action.it_inner_pkt_prio = p_vlan_translate_cfg->it_inner_pkt_prio;
    //ut_outer
    action.ut_outer = p_vlan_translate_cfg->ut_outer;
    action.ut_outer_pkt_prio = p_vlan_translate_cfg->ut_outer_pkt_prio;
    //ut_inner
    action.ut_inner = p_vlan_translate_cfg->ut_inner;
    action.ut_inner_pkt_prio = p_vlan_translate_cfg->ut_inner_pkt_prio;
    //tpid
    action.outer_tpid = p_vlan_translate_cfg->outer_tpid;
    action.inner_tpid = p_vlan_translate_cfg->inner_tpid;
    action.outer_tpid_action = p_vlan_translate_cfg->outer_tpid_action;
    action.inner_tpid_action = p_vlan_translate_cfg->inner_tpid_action;
    //flags
    action.flags = p_vlan_translate_cfg->flags;
    
    if(1 == p_vlan_translate_cfg->dir){
        rv = bcm_vlan_translate_egress_action_add(TS_UNIT, p_vlan_translate_cfg->vlan_port_id, p_vlan_translate_cfg->outer_vlan, p_vlan_translate_cfg->inner_vlan, &action);
        if(rv != 0){
            print_err("==>[Error] egress_action_add fail, rv = %d!", rv);
            return rv;
        }
    }
    else{
        rv = bcm_vlan_translate_action_add(TS_UNIT, p_vlan_translate_cfg->vlan_port_id, p_vlan_translate_cfg->key_type, p_vlan_translate_cfg->outer_vlan, p_vlan_translate_cfg->inner_vlan, &action);
        if(rv != 0){
            print_err("==>[Error] action_add fail, rv = %d!", rv);
            return rv;
        }
    }

    return EXIT_OK;
}

int sw_cmd_port_flood_block_module(char *data)
{
    int rv = EXIT_OK;
    mcast_msg *st = NULL;
    ts_sw_port_flood_cfg *p_port_flood_cfg;
    UINT32 flags = 0;
    
    st = (mcast_msg *)data;
    p_port_flood_cfg = (ts_sw_port_flood_cfg *)st->msg;

    printf("\r\n");
    switch(p_port_flood_cfg->action){
        case 0:
            rv = bcm_port_flood_block_set(TS_UNIT, p_port_flood_cfg->ingress_port, p_port_flood_cfg->egress_port, p_port_flood_cfg->flags);
            if(rv != 0){
                print_err("==>[Error] flood_block_set fail, rv = %d!", rv);
                return rv;
            }
            break;
        case 1:
            rv = bcm_port_flood_block_get(TS_UNIT, p_port_flood_cfg->ingress_port, p_port_flood_cfg->egress_port, &flags);
            if(rv != 0){
                print_err("==>[Error] flood_block_get fail, rv = %d!", rv);
                return rv;
            }
            printf("==> ingress_port = %d, egress_port = %d, flags = 0x%x\r\n", p_port_flood_cfg->ingress_port, p_port_flood_cfg->egress_port, flags);
            
            break;
    }

    return EXIT_OK;
}

static UINT32 g_debugFlag = 0x0;

void sw_core_debugFlag_set(UINT32 value)
{
    g_debugFlag = value;
}

UINT32 sw_core_debugFlag_get()
{
    return g_debugFlag;
}

void sw_core_debugFlag_test()
{
    if(TS_SW_DEBUG_FLAG(SW_DEBUG_IGMP)){
        printf("==>FLAG SW_DEBUG_IGMP\n");
    }

    if(TS_SW_DEBUG_FLAG(SW_DEBUG_IGMP_DUMP)){
        printf("==>FLAG SW_DEBUG_IGMP_DUMP\n");
    }

    SW_PRINT_DEBUG(SW_DEBUG_IGMP, "==>value = SW_DEBUG_IGMP");
    SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==>value = SW_DEBUG_IGMP_DUMP");
}


int sw_cmd_debug_flag_set(char *data)
{
    int rv = EXIT_OK;
    mcast_msg *st = NULL;
    UINT32 *p_debug;

    st = (mcast_msg *)data;
    p_debug = (UINT32 *)st->msg;

    sw_core_debugFlag_set(*p_debug);

    #if 0
    if(0xffffffff == *p_debug){
        char *ptr = 0x8;
        printf("==>[TS_DEBUG] free wild address START!\r\n");
        free(ptr);
        printf("==>[TS_DEBUG] free wild address END!\r\n");
    }
    else if(0xfffffff0 == *p_debug){
        char *ptr2 = NULL;
        printf("==>[TS_DEBUG] access null START!\r\n");
        *ptr2 = 100;
        printf("==>[TS_DEBUG] access null END!\r\n");
    }
    else if(0xfffffff1 == *p_debug){
        char *ptr2 = NULL;
        printf("==>[TS_DEBUG] memory leak START!\r\n");
        ptr2 = malloc(23);
        ptr2 = malloc(600);
        printf("==>[TS_DEBUG] memory leak END!\r\n");
    }
    else if(0xfffffff2 == *p_debug){
        char *ptr2 = NULL;
        printf("==>[TS_DEBUG] double free START!\r\n");
        ptr2 = malloc(23);
        free(ptr2);
        free(ptr2);
        printf("==>[TS_DEBUG] double free END!\r\n");
    }
    else if(0xfffffff3 == *p_debug){
        char *ptr2 = NULL;
        printf("==>[TS_DEBUG] free null START!\r\n");
        free(ptr2);
        printf("==>[TS_DEBUG] free null END!\r\n");
    }
    else if(0xfffffff4 == *p_debug){
        char *ptr2 = 0XA;
        printf("==>[TS_DEBUG] access wild address START!\r\n");
        *ptr2 = 100;
        printf("==>[TS_DEBUG] access wild address END!\r\n");
    }
    else if(0xfffffff5 == *p_debug){
        char *ptr2 = NULL;
        printf("==>[TS_DEBUG] normal START!\r\n");
        ptr2 = malloc(23);
        free(ptr2);
        printf("==>[TS_DEBUG] normal END!\r\n");
    }
    else if(0xfffffff6 == *p_debug){
        char *ptr2 = NULL;
        printf("==>[TS_DEBUG] use after free START!\r\n");
        ptr2 = malloc(23);
        free(ptr2);
        ptr2[0] = 4;
        printf("==>[TS_DEBUG] use after free END!\r\n");
    }
    else if(0xfffffff7 == *p_debug){
        char *ptr2 = NULL;
        printf("==>[TS_DEBUG] memory overrun START!\r\n");
        ptr2 = malloc(10);
        ptr2[12] = 4;
        free(ptr2);
        printf("==>[TS_DEBUG] memory overrun END!\r\n");
    }
    else if(0xfffffff8 == *p_debug){
        char ch1, *ptr2 = NULL;
        printf("==>[TS_DEBUG] read invalid memory START!\r\n");
        ptr2 = malloc(10);
        ch1 = ptr2[12];
        free(ptr2);
        printf("==>[TS_DEBUG] read invalid memory END!\r\n");
    }
    #endif

    return EXIT_OK;
}

int sw_cmd_debug_flag_get(int resp_mod, int cmd, char *data, int len)
{
    int rv = EXIT_OK;
    ipc_t rc = EXIT_OK;
    mcast_msg *st = NULL;
    UINT32 debug = 0;

    debug = sw_core_debugFlag_get();

    rv = ipc_ack(resp_mod, cmd, (unsigned char *)&debug, sizeof(UINT32), &rc);
    if(rv != 0){
        print_warn("==>[Error] ipc_ack fail, rv = %d!", rv);
    }

    return RT_HAS_SEND_ACK;
}


//////////////////////////////////////////////////////////////////////////////


ipc_t sw_igmp_cmd(int resp_mod, int cmd, char *data, int len)
{
	ipc_t rc = IPC_OK;

	mcast_msg *msg = NULL;
	msg = (mcast_msg *)data;

	//check data length    
	PRINT_LOG(PRINT_VAL, "len[%d] data[%d]", sizeof(mcast_msg), strlen(data));	
	PRINT_LOG(PRINT_VAL, "msg->msg[%s] data[%s]", msg->msg, data); 
	if(len != sizeof(mcast_msg)){
		print_err("unknown length, %d \r\n", len);
		return IPC_ERR_LEN;
	}
	
	PRINT_LOG(PRINT_VAL, "msg->action[%d]", msg->action);
	switch(msg->action){
		case CMD_SWITCH_IGMP_INIT:
		  rc = sw_cmd_igmp_init();
			break;
		case CMD_SWITCH_IGMP_ADDR_ADD:
			rc = sw_cmd_igmp_addr_add(msg);
			break;
		case CMD_SWITCH_IGMP_ADDR_DEL:
			rc = sw_cmd_igmp_addr_del(msg);
			break;
		case CMD_SWITCH_IGMP_JOIN:
			rc = sw_cmd_igmp_join(msg);
			break;
		case CMD_SWITCH_IGMP_LEAVE:
			rc = sw_cmd_igmp_leave(msg);
			break;
		case CMD_SWITCH_IGMP_QUERY_TIMER_SET:
			rc = sw_cmd_igmp_query_v2_flag_set(msg->rsv);
			break;
		case CMD_SWITCH_IGMP_QUERY_TIMER_GET:
			rc = sw_cmd_igmp_query_v2_flag_get(&msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(mcast_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
        //added by mandy @20190523
        case CMD_SWITCH_MULTICAST_GROUP_CREATE:
            rc = sw_cmd_multicast_group_create(data);
            break;
        case CMD_SWITCH_MULTICAST_L2_ADDR_ADD:
            rc = sw_cmd_multicast_l2_addr_add(data);
            break;
        case CMD_SWITCH_DEBUG_VLAN_PORT_CREATE:
            rc = sw_cmd_vlan_port_create(data);
            break;
        case CMD_SWITCH_DEBUG_VLAN_PORT_DESTROY:
            rc = sw_cmd_vlan_port_destroy(data);
            break;
        case CMD_SWITCH_DEBUG_VLAN_PORT_SHOW:
            rc = sw_cmd_vlan_port_show(data);
            break;
        case CMD_SWITCH_MULTICAST_VLAN_ENCAP_GET:
            rc = sw_cmd_multicast_vlan_encap_get(data);
            break;
        case CMD_SWITCH_DEBUG_VLAN_CONTROL_VLAN_SET:
            rc = sw_cmd_vlan_control_vlan_set(data);
            break;
        case CMD_SWITCH_DEBUG_VLAN_TRANSLATE_ACTION_ADD:
            rc = sw_cmd_vlan_translate_action_add(data);
            break;
        case CMD_SWITCH_DEBUG_PORT_FLOOD_BLOCK_MODULE:
            rc = sw_cmd_port_flood_block_module(data);
            break;
        case CMD_SWITCH_DEBUG_FLAG_SET:
            rc = sw_cmd_debug_flag_set(data);
            break;
        case CMD_SWITCH_DEBUG_FLAG_GET:
            rc = sw_cmd_debug_flag_get(resp_mod, cmd, data, len);
            break;

		default:
		  print_err("unknown command, %d\n", msg->action);
		  break;
	}

	return rc;
}


