
#include <zebra.h>
#include <thread.h>
#include <command.h>
#include <global.h>
#include <app_types.h>
#include <app_global.h>
#include <err.h>
#include <tsapp_macros.h>
#include <cmd_help.h>
#include "sw_zebra_route.h"

#include <sw_l3_route.h>
#include <vty_switch_err.h>

#ifndef l3_EGR_ENTRY_ID
#define l3_EGR_ENTRY_ID 0x186A2//100002
#endif

#ifndef l3_RULE_MAX
#define l3_RULE_MAX 256
#endif

/*modified by mandy @20190505*/
#if 0
DEFUN(ip_route_config, ip_route_config_cmd,
#if 1
	"ip route-static A.B.C.D X.X.X.X A.B.C.D",
	"ip command group.\n"
	"IPv4 static routes.\n"
	"Destination IP address.\n"
	"IP address mask.\n"
	"Gateway address.\n")
#else
	"ip route-static ip-address  {mask | mask-length} nexthop-address",
	"<Group> ip command group.\n"
	"IPv4 static routes.\n"
	"Destination IP address.\n"
	"integer<U><0,32>      Length of IP address mask.\n"
	"ip_addr<I><X.X.X.X>   IP address mask.\n"	
	"ip_addr<I><X.X.X.X>   Gateway address.\n")
#endif
{
	int rv = 0;

	sw_l3_route_msg_t l3_route_msg;
	
	PRINT_LOG(PRINT_VAL,"%s %s %s", argv[0], argv[1], argv[2]);
	memcpy(&l3_route_msg.ip_addr, argv[0], sizeof(l3_route_msg.ip_addr));
	memcpy(&l3_route_msg.net_mask, argv[1], sizeof(l3_route_msg.ip_addr));
	memcpy(&l3_route_msg.gw_addr, argv[2],sizeof(l3_route_msg.ip_addr));
	rv = sw_bsp_l3_route_set(&l3_route_msg);
	//SW_CHECK_L3_ROUTE_RV(rv);
	if(rv){
		vty_out(vty, "  Error: l3 add rule failed. [%d] %s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	return CMD_SUCCESS;

}


DEFUN(ip_route_config_del, ip_route_config_del_cmd,
	"no ip route-static A.B.C.D A.B.C.D",
	NO_STR
	"ip command group.\n"
	"IPv4 static routes.\n"
	"Destination IP address.\n"
	"IP address mask.\n")
{
	int rv = 0;

	sw_l3_route_msg_t l3_route_msg;
	
	memcpy(&l3_route_msg.ip_addr, argv[0], sizeof(l3_route_msg.ip_addr));
	memcpy(&l3_route_msg.net_mask, argv[1], sizeof(l3_route_msg.ip_addr));
	//rv = sw_bsp_l3_route_set(&l3_route_msg);
	//SW_CHECK_VP_RV(rv);
	if(rv){
		vty_out(vty, "  Error: l3 del rule failed. (%d) %s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	return CMD_SUCCESS;

}

DEFUN(ip_route_config_all_del, ip_route_config_all_del_cmd,
	"no ip route-static all",
	NO_STR
	"ip command group.\n"
	"IPv4 static routes.\n"
	"all configuration.\n")
{
	int rv = 0;

	sw_l3_route_msg_t l3_route_msg;
	rv = sw_bsp_l3_route_all_del(&l3_route_msg);
	if(rv)
		vty_out(vty, "  Error: l3 rule all del failed. (%d) %s", rv, VTY_NEWLINE);
	
	return CMD_SUCCESS;

}

DEFUN(ip_route_config_show, ip_route_config_show_cmd,
	"show ip route-static all",
	SHOW_STR
	"ip command group.\n"
	"IPv4 static routes.\n"
	"all configuration.\n")
{
	int rv = 0, i = 0;
	int shmid = -1;
	sw_l3_route_msg_t l3_route_msg;
	#if 0
	rv = sw_bsp_l3_route_show(&l3_route_msg);
	if(rv)
		print_err("l3 route set failed. (%d)", rv);
	#endif
  sw_l3_route_rule_t *l3_route_cfg = NULL;
  char ip_addr[18] = {0};
  char gw_addr[18] = {0};
  char net_mask[18] = {0};
  
	memset(&l3_route_msg, 0x00, sizeof(sw_l3_route_msg_t));
	l3_route_cfg = (sw_l3_route_rule_t *)get_share_memory(&shmid, (key_t)KEY_GET_L3_ROUTE_STATIC_ALL, l3_RULE_MAX*sizeof(sw_l3_route_rule_t));
	rv = sw_bsp_l3_route_show(&l3_route_msg);
	if(rv){
		vty_out(vty, "  Error: l3 rule show all failed. (%d) %s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	/*
	Route Flags: R - relay, D - download to fib
	------------------------------------------------------------------------------
	Routing Tables: Public
					 Destinations : 7 			 Routes : 8
	
	Destination/Mask	Proto  Pre	Cost	Flags  NextHop	Interface
	
			 100.0.0.0/24  Direct  0	0  D	100.0.0.1  Vlanif10
			 100.0.0.1/32  Direct  0	0  D	127.0.0.1  InLoopBack0
			 103.0.0.0/24  Direct  0	0  D	103.0.0.1  Vlanif10
			 103.0.0.1/32  Direct  0	0  D	127.0.0.1  InLoopBack0
			 127.0.0.0/8	 Direct  0	0  D	127.0.0.1  InLoopBack0
			 127.0.0.1/32  Direct  0	0  D	127.0.0.1  InLoopBack0

	*/
	
	vty_out(vty, "Route Flags: R - relay, D - download to fib %s", VTY_NEWLINE);
	vty_out(vty, "----------------------------------------- %s", VTY_NEWLINE);
	vty_out(vty, "Routing Tables: Public%s", VTY_NEWLINE);
	vty_out(vty, "Destinations : -	Routes : - %s", VTY_NEWLINE);
	//vty_out(vty, " %s", VTY_NEWLINE);
	vty_out(vty, "%-15s %-15s %-15s %-9s %s"
			, "Destination"
			, "Mask"
			, "NextHop"
			, "Interface"
			, VTY_NEWLINE);
	/*
	vty_out(vty, "%-15s %-15s %-15s %-9s %s"
		, "192.168.100.100"
		, "255.255.255.255"
		, "192.168.100.100"
		, "Interface"
		, VTY_NEWLINE);
	*/
	Foreach(i, 0, l3_RULE_MAX){
		if(l3_route_cfg[i].ge_port != 1
			&& l3_route_cfg[i].ge_port != 2
			&& l3_route_cfg[i].ge_port != 3
			&& l3_route_cfg[i].ge_port != 4)
			continue;
			
		memset(ip_addr, 0x00, sizeof(ip_addr));
		sprintf(ip_addr, "%d.%d.%d.%d"
				, l3_route_cfg[i].dst_ipaddr>>24	& 0xff
				, l3_route_cfg[i].dst_ipaddr>>16	& 0xff
				, l3_route_cfg[i].dst_ipaddr>>8		& 0xff
				, l3_route_cfg[i].dst_ipaddr>>0	& 0xff);

		memset(net_mask, 0x00, sizeof(net_mask));
		sprintf(net_mask, "%d.%d.%d.%d"
			, l3_route_cfg[i].netmask>>24	& 0xff
			, l3_route_cfg[i].netmask>>16	& 0xff
			, l3_route_cfg[i].netmask>>8 	& 0xff
			, l3_route_cfg[i].netmask>>0 & 0xff);

		memset(gw_addr, 0x00, sizeof(gw_addr));
		sprintf(gw_addr, "%d.%d.%d.%d"
				, l3_route_cfg[i].gw_addr>>24	& 0xff
				, l3_route_cfg[i].gw_addr>>16	& 0xff
				, l3_route_cfg[i].gw_addr>>8		& 0xff
				, l3_route_cfg[i].gw_addr>>0	& 0xff);

		vty_out(vty, "%-15s %-15s %-15s %-6s%d %s"
			, ip_addr
			, net_mask//l3_route_cfg[i].netmask
			, gw_addr
			, "eth.ge", l3_route_cfg[i].ge_port
			, VTY_NEWLINE);

		
	}
	
	share_memory_remove(l3_route_cfg);
	share_memory_delete(shmid);
	return CMD_SUCCESS;

}

	
int switch_l3ipv4_route_static_config_write(struct vty* vty)
{
	vty_out(vty, "%s", VTY_NEWLINE);
	vty_out(vty, "! %s", VTY_NEWLINE);
	vty_out(vty, "![L3 IPV4 route static]%s", VTY_NEWLINE);
	vty_out(vty, "! %s", VTY_NEWLINE);

	int rv = 0, i = 0;
	int shmid = -1;
  char ip_addr[18] = {0};
  char gw_addr[18] = {0};
  char net_mask[18] = {0};
	sw_l3_route_msg_t l3_route_msg;
  sw_l3_route_rule_t *l3_route_rule = NULL;
  
	memset(&l3_route_msg, 0x00, sizeof(sw_l3_route_msg_t));
	l3_route_rule = (sw_l3_route_rule_t *)get_share_memory(&shmid, (key_t)KEY_GET_L3_ROUTE_STATIC_ALL, l3_RULE_MAX*sizeof(sw_l3_route_rule_t));
	rv = sw_bsp_l3_route_show(&l3_route_msg);	
	if(rv) return CMD_SUCCESS;
	if(l3_route_rule == NULL) return CMD_SUCCESS;
	PRINT_LOG(PRINT_VAL, "ip_addr=%s net_mask=%s gw_addr=%s", ip_addr, net_mask, gw_addr);

	Foreach(i, 0, l3_RULE_MAX)
	{
		if(l3_route_rule[i].egr_entry_id >= l3_EGR_ENTRY_ID
			&& (l3_route_rule[i].ge_port == 1
				|| l3_route_rule[i].ge_port == 2
				|| l3_route_rule[i].ge_port == 3
				|| l3_route_rule[i].ge_port == 4)){
			PRINT_LOG(PRINT_VAL, " ");

				if(l3_route_rule[i].l3_intf_id != 0
					&& l3_route_rule[i].dst_ipaddr
					&& l3_route_rule[i].netmask
					&& l3_route_rule[i].gw_addr){
					PRINT_LOG(PRINT_VAL, " ");
					sprintf(ip_addr, "%d.%d.%d.%d"
						, l3_route_rule[i].dst_ipaddr>>24&0xff
						, l3_route_rule[i].dst_ipaddr>>16&0xff
						, l3_route_rule[i].dst_ipaddr>>8&0xff
						, l3_route_rule[i].dst_ipaddr>>0&0xff);
					sprintf(net_mask, "%d.%d.%d.%d"
						, l3_route_rule[i].netmask>>24&0xff
						, l3_route_rule[i].netmask>>16&0xff
						, l3_route_rule[i].netmask>>8&0xff
						, l3_route_rule[i].netmask>>0&0xff);
					sprintf(gw_addr, "%d.%d.%d.%d"
						, l3_route_rule[i].gw_addr>>24&0xff
						, l3_route_rule[i].gw_addr>>16&0xff
						, l3_route_rule[i].gw_addr>>8&0xff
						, l3_route_rule[i].gw_addr>>0&0xff);
					PRINT_LOG(PRINT_VAL, "ip_addr=%s net_mask=%s gw_addr=%s", ip_addr, net_mask, gw_addr);
					vty_out(vty, "ip route-static %s %s %s %s"
						, ip_addr
						, net_mask
						, gw_addr
						, VTY_NEWLINE);

				}

		}

	}

	
  

	vty_out(vty, "! %s", VTY_NEWLINE);
	
	share_memory_remove(l3_route_rule);
	share_memory_delete(shmid);
}
#else

DEFUN(sw_ip_route_static_set,
    sw_ip_route_static_set_cmd,
    "ip route-static "CMD_IP_ADDR_FORMAT" "CMD_IP_ADDR_FORMAT" "CMD_IP_ADDR_FORMAT,
    CMD_IP_CONFIG_PROMPT
    CMD_ROUTE_STATIC_PROMPT
    CMD_DEST_IP_ADDR_PROMPT
    CMD_IP_MASK_PROMPT
    CMD_NEXT_HOP_IP_ADDR_PROMPT)
{
    int rv = 0;
    sw_l3_route_msg_t msg = {0};
    sw_staticRouteCfg_entry_t *p_staticRouteCfg;

    p_staticRouteCfg = (sw_staticRouteCfg_entry_t *)msg.msg;

    p_staticRouteCfg->destIp = ntohl((UINT32)inet_addr(argv[0]));
    if(0 == p_staticRouteCfg->destIp){
        vty_out(vty, "  Failure: The destination IP address cannot be 0.0.0.0!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    p_staticRouteCfg->mask = ntohl((UINT32)inet_addr(argv[1]));
    if(0 == p_staticRouteCfg->mask){
        vty_out(vty, "  Failure: The netmask cannot be 0.0.0.0!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    p_staticRouteCfg->nextHop = ntohl((UINT32)inet_addr(argv[2]));
    if(0 == p_staticRouteCfg->nextHop){
        vty_out(vty, "  Failure: The next hop IP address cannot be 0.0.0.0!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    rv = sw_bsp_l3_route_set(&msg);
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN(sw_ip_route_static_del,
    sw_ip_route_static_del_cmd,
    "no ip route-static "CMD_IP_ADDR_FORMAT" "CMD_IP_ADDR_FORMAT,
    CMD_NO_PROMPT
    CMD_IP_CONFIG_PROMPT
    CMD_ROUTE_STATIC_PROMPT
    CMD_DEST_IP_ADDR_PROMPT
    CMD_IP_MASK_PROMPT)
{
    int rv = 0;
    sw_l3_route_msg_t msg = {0};
    sw_staticRouteCfg_entry_t *p_staticRouteCfg;

    p_staticRouteCfg = (sw_staticRouteCfg_entry_t *)msg.msg;

    p_staticRouteCfg->destIp = ntohl((UINT32)inet_addr(argv[0]));
    if(0 == p_staticRouteCfg->destIp){
        vty_out(vty, "  Failure: The destination IP address cannot be 0.0.0.0!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    p_staticRouteCfg->mask = ntohl((UINT32)inet_addr(argv[1]));
    if(0 == p_staticRouteCfg->mask){
        vty_out(vty, "  Failure: The netmask cannot be 0.0.0.0!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    rv = sw_bsp_l3_route_single_del(&msg);
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN(sw_ip_route_static_del_all,
    sw_ip_route_static_del_all_cmd,
    "no ip route-static all",
    CMD_NO_PROMPT
    CMD_IP_CONFIG_PROMPT
    CMD_ROUTE_STATIC_PROMPT
    CMD_ALL_PROMPT)
{
    int rv = 0;
    sw_l3_route_msg_t msg = {0};
    sw_staticRouteCfg_entry_t *p_staticRouteCfg;

    rv = sw_bsp_l3_route_all_del(&msg);
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN(sw_ip_route_static_show_all,
    sw_ip_route_static_show_all_cmd,
    "show ip route-static all",
    CMD_SHOW
    CMD_IP_CONFIG_PROMPT
    CMD_ROUTE_STATIC_PROMPT
    CMD_ALL_PROMPT)
{
    int rv = 0;
    sw_l3_route_msg_t msg = {0};
    sw_staticRouteCfg_table_t *p_staticRouteCfgTable;
    sw_staticRouteCfg_entry_t *staticRouteCfgEntry;
    UINT16 i, index;
    struct in_addr ipAddr;
    
    TS_VTY_SHM_PARAM_DEFINE
    TS_VTY_SHM_CREAT(KEY_SW_STATIC_ROUTE_GET_ALL, sizeof(sw_staticRouteCfg_table_t), p_staticRouteCfgTable)

    msg.key = KEY_SW_STATIC_ROUTE_GET_ALL;
    
    rv = sw_bsp_l3_route_show(&msg);
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        goto SHM_DETACH;
    }

    if(0 == p_staticRouteCfgTable->num){
        vty_out(vty, "  Attention: No static route configuration exists!%s", VTY_NEWLINE);
        goto SHM_DETACH;
    }
    else{
        vty_out(vty, "  ----------------------------------------------------------------------%s", VTY_NEWLINE);
        vty_out(vty, "  Index   Dest-IP           Mask          Next-Hop       IF-VLAN  Status%s", VTY_NEWLINE);
        vty_out(vty, "  ----------------------------------------------------------------------%s", VTY_NEWLINE);

        for(i = 0, index = 0; i < TS_STATIC_ROUTE_MAX_NUM; i++){
            if(index >= p_staticRouteCfgTable->num)  break;
            staticRouteCfgEntry = &p_staticRouteCfgTable->entry[i];
            if(TRUE != staticRouteCfgEntry->valid) continue;
            index++;

            vty_out(vty, "   %-4d  ", index);
            ipAddr.s_addr = htonl(staticRouteCfgEntry->destIp);
            vty_out(vty, "%-15s ", inet_ntoa(ipAddr));
            ipAddr.s_addr = htonl(staticRouteCfgEntry->mask);
            vty_out(vty, "%-15s ", inet_ntoa(ipAddr));
            ipAddr.s_addr = htonl(staticRouteCfgEntry->nextHop);
            vty_out(vty, "%-15s  ", inet_ntoa(ipAddr));
            vty_out(vty, "%-6d  ", staticRouteCfgEntry->if_vlan);
            vty_out(vty, "%-6s", staticRouteCfgEntry->status == TRUE?"active":"inactive");
            vty_out(vty, "%s", VTY_NEWLINE);
        }
        
        vty_out(vty, "  ----------------------------------------------------------------------%s", VTY_NEWLINE);
    }


    TS_VTY_SHM_REMOVE

    return CMD_SUCCESS;
}

DEFUN(sw_ip6_route_static_set,
	sw_ip6_route_static_set_cmd,
	"ip6 route-static "CMD_IP6_ADDR_FORMAT" LENGTH "CMD_IP6_ADDR_FORMAT,
	CMD_IP6_CONFIG_PROMPT
	CMD_ROUTE_STATIC_PROMPT
	CMD_DEST_IP6_ADDR_PROMPT
	CMD_IP6_PREFIX_PROMPT
	CMD_NEXT_HOP_IP6_ADDR_PROMPT)
{
	int rv = 0;
	int num, len, index;
	UINT8 mask[16]={0};
	UINT8 ipbuf[40]={0};
	UINT8 nhbuf[40]={0};
	struct in6_addr temp={0};
	struct in6_addr ipAddr={0};
	sw_l3_route_msg_t msg = {0};
	sw_staticRouteV6Cfg_entry_t *p_staticRouteCfg;

	p_staticRouteCfg = (sw_staticRouteV6Cfg_entry_t *)msg.msg;
	
	memset(&temp, 0, sizeof(temp));
	inet_pton(AF_INET6, argv[0], (void*)&ipAddr);
	if(!memcmp(&temp, &ipAddr, sizeof(struct in6_addr))){
		vty_out(vty, "	Failure: The IPv6 address cannot be 0:0:0:0:0:0:0:0!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	p_staticRouteCfg->prefixlen = atoi(argv[1]);

	inet_pton(AF_INET6, argv[2], (void*)&p_staticRouteCfg->nextHop);
	if(!memcmp(&temp, &p_staticRouteCfg->nextHop, sizeof(struct in6_addr))){
		vty_out(vty, "	Failure: The IPv6 next hop address cannot be 0:0:0:0:0:0:0:0!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	num = p_staticRouteCfg->prefixlen / 8;
	memset(mask, 0xFF, num);

	len = p_staticRouteCfg->prefixlen % 8;
	for(index=1; index<=len; index++){
		mask[num] |= 0x1 << (8-index);
	}

	for(index=0; index<16; index++){
		p_staticRouteCfg->destIp.__in6_u.__u6_addr8[index] = ipAddr.__in6_u.__u6_addr8[index] & mask[index];
	}
	//vty_out(vty, "ip:%s/%hhu,nexthop:%s.%s", inet_ntop(AF_INET6, &p_staticRouteCfg->destIp, ipbuf, sizeof(ipbuf)), p_staticRouteCfg->prefixlen, inet_ntop(AF_INET6, &p_staticRouteCfg->nextHop, nhbuf, sizeof(nhbuf)), VTY_NEWLINE);
	rv = sw_bsp_l3_route6_set(&msg);
	if(CMD_SUCCESS != rv){
		VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;
}

DEFUN(sw_ip6_route_static_del,
	sw_ip6_route_static_del_cmd,
	"no ip6 route-static "CMD_IP6_ADDR_FORMAT" LENGTH",
	CMD_NO_PROMPT
	CMD_IP6_CONFIG_PROMPT
	CMD_ROUTE_STATIC_PROMPT
	CMD_DEST_IP6_ADDR_PROMPT
	CMD_IP6_PREFIX_PROMPT)
{
	int rv = 0;
	int num, len, index;
	UINT8 mask[16]={0};
	UINT8 ipbuf[40]={0};
	struct in6_addr temp={0};
	struct in6_addr ipAddr={0};
	sw_l3_route_msg_t msg = {0};
	sw_staticRouteV6Cfg_entry_t *p_staticRouteCfg;

	p_staticRouteCfg = (sw_staticRouteCfg_entry_t *)msg.msg;

	memset(&temp, 0, sizeof(temp));
	inet_pton(AF_INET6, argv[0], (void*)&ipAddr);
	if(!memcmp(&temp, &ipAddr, sizeof(struct in6_addr))){
		vty_out(vty, "	Failure: The IPv6 address cannot be 0:0:0:0:0:0:0:0!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	p_staticRouteCfg->prefixlen = atoi(argv[1]);

	num = p_staticRouteCfg->prefixlen / 8;
	memset(mask, 0xFF, num);

	len = p_staticRouteCfg->prefixlen % 8;
	for(index=1; index<=len; index++){
		mask[num] |= 0x1 << (8-index);
	}

	for(index=0; index<16; index++){
		p_staticRouteCfg->destIp.__in6_u.__u6_addr8[index] = ipAddr.__in6_u.__u6_addr8[index] & mask[index];
	}
	//vty_out(vty, "ip:%s/%hhu.%s", inet_ntop(AF_INET6, &p_staticRouteCfg->destIp, ipbuf, sizeof(ipbuf)), p_staticRouteCfg->prefixlen, VTY_NEWLINE);
	rv = sw_bsp_l3_route6_single_del(&msg);
	if(CMD_SUCCESS != rv){
		VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;
}

DEFUN(sw_ip6_route_static_del_all,
	sw_ip6_route_static_del_all_cmd,
	"no ip6 route-static all",
	CMD_NO_PROMPT
	CMD_IP6_CONFIG_PROMPT
	CMD_ROUTE_STATIC_PROMPT
	CMD_ALL_PROMPT)
{
	int rv = 0;
	UINT8 temp[48]={0};
	sw_l3_route_msg_t msg = {0};
	sw_staticRouteV6Cfg_entry_t *p_staticRouteCfg;

	rv = sw_bsp_l3_route6_all_del(&msg);
	if(CMD_SUCCESS != rv){
		VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;
}

DEFUN(sw_ip6_route_static_show_all,
	sw_ip6_route_static_show_all_cmd,
	"show ip6 route-static all",
	CMD_SHOW
	CMD_IP6_CONFIG_PROMPT
	CMD_ROUTE_STATIC_PROMPT
	CMD_ALL_PROMPT)
{
	int rv = 0;
	UINT8 temp[48]={0};
	UINT8 buf[48]={0};
	sw_l3_route_msg_t msg = {0};
	sw_staticRouteV6Cfg_table_t *p_staticRouteCfgTable;
	sw_staticRouteV6Cfg_entry_t *staticRouteCfgEntry;
	UINT16 i, index;
	
	TS_VTY_SHM_PARAM_DEFINE
	TS_VTY_SHM_CREAT(KEY_SW_STATIC_ROUTE6_GET_ALL, sizeof(sw_staticRouteV6Cfg_table_t), p_staticRouteCfgTable)

	msg.key = KEY_SW_STATIC_ROUTE6_GET_ALL;
	
	rv = sw_bsp_l3_route6_show(&msg);
	if(CMD_SUCCESS != rv){
		VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
		goto SHM_DETACH;
	}

	if(0 == p_staticRouteCfgTable->num){
		vty_out(vty, "	Attention: No IPv6 static route configuration exists!%s", VTY_NEWLINE);
		goto SHM_DETACH;
	}
	else{
		vty_out(vty, " ----------------------------------------------------------------------------------------------------------------%s", VTY_NEWLINE);
		vty_out(vty, " %-5s  %-44s  %-40s  %-7s  %-6s%s", "Index", "Dest-IPv6", "Next-hop", "IF-VLAN", "Status", VTY_NEWLINE);
		//vty_out(vty, " Index	Dest-IPv6 		  			Next-Hop	   IF-VLAN	Status%s", VTY_NEWLINE);
		vty_out(vty, " ----------------------------------------------------------------------------------------------------------------%s", VTY_NEWLINE);

		for(i = 0, index = 0; i < TS_STATIC_ROUTE_MAX_NUM; i++){
			if(index >= p_staticRouteCfgTable->num)  break;
			staticRouteCfgEntry = &p_staticRouteCfgTable->entry[i];
			if(TRUE != staticRouteCfgEntry->valid) continue;
			index++;

			memset(buf, 0, sizeof(buf));
			sprintf(buf, "%s/%hhu  ", inet_ntop(AF_INET6, (void*)&staticRouteCfgEntry->destIp, temp, sizeof(temp)), staticRouteCfgEntry->prefixlen);
			vty_out(vty, " %-5d  ", index);
			vty_out(vty, "%-44s  ", buf);
			vty_out(vty, "%-40s  ", inet_ntop(AF_INET6, (void*)&staticRouteCfgEntry->nextHop, temp, sizeof(temp)), staticRouteCfgEntry->prefixlen);
			vty_out(vty, "%-7d  ", staticRouteCfgEntry->if_vlan);
			vty_out(vty, "%-6s", staticRouteCfgEntry->status == TRUE?"active":"inactive");
			vty_out(vty, "%s", VTY_NEWLINE);
		}
		
		vty_out(vty, " ----------------------------------------------------------------------------------------------------------------%s", VTY_NEWLINE);
	}


	TS_VTY_SHM_REMOVE

	return CMD_SUCCESS;
}

DEFUN_HIDDEN(sw_vty_zebra_route_del_one,
    sw_vty_zebra_route_del_one_cmd,
    "hide no zebra route "CMD_IP_ADDR_FORMAT" "CMD_IP_ADDR_FORMAT,
    CMD_HIDE_PROMPT
    CMD_NO_PROMPT
    CMD_ZEBRA_PROMPT
    CMD_ROUTE_PROMPT
    CMD_DEST_IP_ADDR_PROMPT
    CMD_IP_MASK_PROMPT)
{
    int rv = 0;
    sw_l3_route_msg_t msg = {0};
    sw_zebraRouteCfg_entry_t *p_zebraRouteCfg;

    p_zebraRouteCfg = (sw_zebraRouteCfg_entry_t *)msg.msg;

    p_zebraRouteCfg->destIp = ntohl((UINT32)inet_addr(argv[0]));
    if(0 == p_zebraRouteCfg->destIp){
        vty_out(vty, "  Failure: The destination IP address cannot be 0.0.0.0!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    p_zebraRouteCfg->mask = ntohl((UINT32)inet_addr(argv[1]));
    if(0 == p_zebraRouteCfg->mask){
        vty_out(vty, "  Failure: The netmask cannot be 0.0.0.0!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    rv = sw_bsp_zebra_route_del_one(&msg);
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN_HIDDEN(sw_vty_zebra_route_del_all,
    sw_vty_zebra_route_del_all_cmd,
    "hide no zebra route all",
    CMD_HIDE_PROMPT
    CMD_NO_PROMPT
    CMD_ZEBRA_PROMPT
    CMD_ROUTE_PROMPT
    CMD_ALL_PROMPT)
{
    int rv = 0;
    sw_l3_route_msg_t msg = {0};

    rv = sw_bsp_zebra_route_del_all(&msg);
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN_HIDDEN(sw_zebra_route_show_all,
    sw_zebra_route_show_all_cmd,
    "hide show zebra route",
    CMD_HIDE_PROMPT
    CMD_SHOW
    CMD_ZEBRA_PROMPT
    CMD_ROUTE_PROMPT)
{
    int rv = 0;
    sw_l3_route_msg_t msg = {0};
    sw_zebraRouteCfg_table_t *p_zebraRouteCfgTable;
    sw_zebraRouteCfg_entry_t *zebraRouteCfgEntry;
    UINT16 i, index;
    struct in_addr ipAddr;
    
    TS_VTY_SHM_PARAM_DEFINE
    TS_VTY_SHM_CREAT(KEY_SW_ZEBRA_ROUTE_GET_ALL, sizeof(sw_zebraRouteCfg_table_t), p_zebraRouteCfgTable)

    msg.key = KEY_SW_ZEBRA_ROUTE_GET_ALL;
    
    rv = sw_bsp_zebra_route_show(&msg);
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        goto SHM_DETACH;
    }

    if(0 == p_zebraRouteCfgTable->num){
        vty_out(vty, "  Attention: No zebra route configuration exists!%s", VTY_NEWLINE);
        goto SHM_DETACH;
    }
    else{
        vty_out(vty, "  ----------------------------------------------------------------------%s", VTY_NEWLINE);
        vty_out(vty, "  Index   Dest-IP           Mask          Next-Hop       IF-VLAN  Status%s", VTY_NEWLINE);
        vty_out(vty, "  ----------------------------------------------------------------------%s", VTY_NEWLINE);

        for(i = 0, index = 0; i < TS_ZEBRA_ROUTE_MAX_NUM; i++){
            if(index >= p_zebraRouteCfgTable->num)  break;
            zebraRouteCfgEntry = &p_zebraRouteCfgTable->entry[i];
            if(TRUE != zebraRouteCfgEntry->valid) continue;
            index++;

            vty_out(vty, "   %-4d  ", index);
            ipAddr.s_addr = htonl(zebraRouteCfgEntry->destIp);
            vty_out(vty, "%-15s ", inet_ntoa(ipAddr));
            ipAddr.s_addr = htonl(zebraRouteCfgEntry->mask);
            vty_out(vty, "%-15s ", inet_ntoa(ipAddr));
            ipAddr.s_addr = htonl(zebraRouteCfgEntry->nextHop);
            vty_out(vty, "%-15s  ", inet_ntoa(ipAddr));
            vty_out(vty, "%-6d  ", zebraRouteCfgEntry->if_vlan);
            vty_out(vty, "%-6s", zebraRouteCfgEntry->status == TRUE?"active":"inactive");
            vty_out(vty, "%s", VTY_NEWLINE);
        }
        
        vty_out(vty, "  ----------------------------------------------------------------------%s", VTY_NEWLINE);
    }


    TS_VTY_SHM_REMOVE

    return CMD_SUCCESS;
}


DEFUN_HIDDEN(sw_zebra_route_ip6_show_all,
    sw_zebra_route_ip6_show_all_cmd,
    "hide show ip6 zebra route",
    CMD_HIDE_PROMPT
    CMD_SHOW
    CMD_IP6_CONFIG_PROMPT
    CMD_ZEBRA_PROMPT
    CMD_ROUTE_PROMPT)
{
    int rv = 0;
    UINT8 temp[48]={0};
    UINT8 buf[48]={0};
    sw_l3_route_msg_t msg = {0};
    sw_zebraRouteV6Cfg_table_t *p_zebraRouteCfgTable;
    sw_zebraRouteV6Cfg_entry_t *zebraRouteCfgEntry;
    UINT16 i, index;
    
    TS_VTY_SHM_PARAM_DEFINE
    TS_VTY_SHM_CREAT(KEY_SW_ZEBRA_ROUTE6_GET_ALL, sizeof(sw_zebraRouteV6Cfg_table_t), p_zebraRouteCfgTable)

    msg.key = KEY_SW_ZEBRA_ROUTE6_GET_ALL;
    
    rv = sw_bsp_zebra_route6_show(&msg);
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        goto SHM_DETACH;
    }

    if(0 == p_zebraRouteCfgTable->num){
        vty_out(vty, "  Attention: No IPv6 zebra route configuration exists!%s", VTY_NEWLINE);
        goto SHM_DETACH;
    }
    else{
        vty_out(vty, " ----------------------------------------------------------------------------------------------------------------%s", VTY_NEWLINE);
        vty_out(vty, " %-5s  %-44s  %-40s  %-7s  %-6s%s", "Index", "Dest-IPv6", "Next-hop", "IF-VLAN", "Status", VTY_NEWLINE);
        //vty_out(vty, " Index  Dest-IPv6                   Next-Hop       IF-VLAN  Status%s", VTY_NEWLINE);
        vty_out(vty, " ----------------------------------------------------------------------------------------------------------------%s", VTY_NEWLINE);

        for(i = 0, index = 0; i < TS_STATIC_ROUTE_MAX_NUM; i++){
            if(index >= p_zebraRouteCfgTable->num)  break;
            zebraRouteCfgEntry = &p_zebraRouteCfgTable->entry[i];
            if(TRUE != zebraRouteCfgEntry->valid) continue;
            index++;

            memset(buf, 0, sizeof(buf));
            sprintf(buf, "%s/%hhu  ", inet_ntop(AF_INET6, (void*)&zebraRouteCfgEntry->destIp, temp, sizeof(temp)), zebraRouteCfgEntry->prefixlen);
            vty_out(vty, " %-5d  ", index);
            vty_out(vty, "%-44s  ", buf);
            vty_out(vty, "%-40s  ", inet_ntop(AF_INET6, (void*)&zebraRouteCfgEntry->nextHop, temp, sizeof(temp)), zebraRouteCfgEntry->prefixlen);
            vty_out(vty, "%-7d  ", zebraRouteCfgEntry->if_vlan);
            vty_out(vty, "%-6s", zebraRouteCfgEntry->status == TRUE?"active":"inactive");
            vty_out(vty, "%s", VTY_NEWLINE);
        }
        
        vty_out(vty, " ----------------------------------------------------------------------------------------------------------------%s", VTY_NEWLINE);
    }


    TS_VTY_SHM_REMOVE

    return CMD_SUCCESS;
}



DEFUN(sw_ip_route_static_arp_table_clear,
    sw_ip_route_static_arp_table_clear_cmd,
    "arp-table clear",
    CMD_ARP_TABLE_PROMPT
    CMD_CLEAR_PROMPT)
{
    int rv = 0;
    sw_l3_route_msg_t msg = {0};

    rv = sw_bsp_l3_route_arp_table_clear(&msg);
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN(sw_ip_route_static_show_arp_table,
    sw_ip_route_static_show_arp_table_cmd,
    "show arp-table",
    CMD_SHOW
    CMD_ARP_TABLE_PROMPT)
{
    int rv = 0;
    sw_l3_route_msg_t msg = {0};
    sw_arpTable_table_t *p_arpTableTable;
    sw_arpTable_entry_t *arpTableEntry;
    UINT16 i, index;
    struct in_addr ipAddr;
    UINT8 buf[16] = {0};
    
    TS_VTY_SHM_PARAM_DEFINE
    TS_VTY_SHM_CREAT(KEY_SW_STATIC_ROUTE_GET_ARP_TABLE, sizeof(sw_arpTable_table_t), p_arpTableTable)

    msg.key = KEY_SW_STATIC_ROUTE_GET_ARP_TABLE;
    
    rv = sw_bsp_l3_route_show_arp_table(&msg);
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        goto SHM_DETACH;
    }

    if(0 == p_arpTableTable->num){
        vty_out(vty, "  Attention: No arp entry exists!%s", VTY_NEWLINE);
        goto SHM_DETACH;
    }
    else{

        vty_out(vty, "  --------------------------------------------------------------%s", VTY_NEWLINE);
        vty_out(vty, "  Index   IP                   MAC         IF-VLAN  PORT    Time%s", VTY_NEWLINE);
        vty_out(vty, "  --------------------------------------------------------------%s", VTY_NEWLINE);

        for(i = 0, index = 0; i < TS_ARP_TABLE_MAX_NUM; i++){
            if(index >= p_arpTableTable->num)  break;
            arpTableEntry = &p_arpTableTable->entry[i];
            if(TRUE != arpTableEntry->valid) continue;
            index++;
            
            vty_out(vty, "   %-4d  ", index);
            ipAddr.s_addr = htonl(arpTableEntry->ip);
            vty_out(vty, "%-15s ", inet_ntoa(ipAddr));
            vty_out(vty, "%02x:%02x:%02x:%02x:%02x:%02x  "
                                , arpTableEntry->mac[0], arpTableEntry->mac[1], arpTableEntry->mac[2]
                                , arpTableEntry->mac[3], arpTableEntry->mac[4], arpTableEntry->mac[5]);
            vty_out(vty, "%-6d  ", arpTableEntry->if_vlan);
            //vty_out(vty, "%-6d  ", arpTableEntry->phy_portId);
            vty_out(vty, "%-6s  ", convert_port_phy_id_to_str(buf, arpTableEntry->phy_portId));
            vty_out(vty, "%-4d", arpTableEntry->time);
            vty_out(vty, "%s", VTY_NEWLINE);
            
        }
        
        vty_out(vty, "  --------------------------------------------------------------%s", VTY_NEWLINE);
    }


    TS_VTY_SHM_REMOVE

    return CMD_SUCCESS;
}

int switch_l3ipv4_route_static_config_write(struct vty* vty)
{
    int rv = 0;
    sw_l3_route_msg_t msg = {0};
    sw_staticRouteCfg_table_t *p_staticRouteCfgTable;
    sw_staticRouteCfg_entry_t *staticRouteCfgEntry;
	sw_staticRouteV6Cfg_table_t *p_staticRouteV6CfgTable;
	sw_staticRouteV6Cfg_entry_t *staticRouteV6CfgEntry;
    UINT16 i, index;
	key_t key6;
	int shmid6;
	void* shm6=NULL;
	
	UINT8 dstBuf[46] = {0};
	UINT8 nxtBuf[46] = {0};
    struct in_addr ipAddr;
	struct in6_addr ip6Addr;
    
    TS_VTY_SHM_PARAM_DEFINE

    vty_out(vty, "! %s", VTY_NEWLINE);
    vty_out(vty, "![static-route]%s", VTY_NEWLINE);
    vty_out(vty, "! %s", VTY_NEWLINE);

    TS_VTY_SHM_CREAT(KEY_SW_STATIC_ROUTE_GET_ALL, sizeof(sw_staticRouteCfg_table_t), p_staticRouteCfgTable)

    msg.key = KEY_SW_STATIC_ROUTE_GET_ALL;
    
    rv = sw_bsp_l3_route_show(&msg);
    if(CMD_SUCCESS != rv){
        vty_out(vty, "!  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE); 
        goto SHM_DETACH;
    }

    if(0 != p_staticRouteCfgTable->num){
        for(i = 0, index = 0; i < TS_STATIC_ROUTE_MAX_NUM; i++){
            if(index >= p_staticRouteCfgTable->num)  break;
            staticRouteCfgEntry = &p_staticRouteCfgTable->entry[i];
            if(TRUE != staticRouteCfgEntry->valid) continue;
            index++;
            
            ipAddr.s_addr = htonl(staticRouteCfgEntry->destIp);
            vty_out(vty, "ip route-static %s ", inet_ntoa(ipAddr));
            ipAddr.s_addr = htonl(staticRouteCfgEntry->mask);
            vty_out(vty, "%s ", inet_ntoa(ipAddr));
            ipAddr.s_addr = htonl(staticRouteCfgEntry->nextHop);
            vty_out(vty, "%s ", inet_ntoa(ipAddr));
            vty_out(vty, "%s", VTY_NEWLINE);
        }
    }

    TS_VTY_SHM_REMOVE

	//IPv6 static route
	memset(&msg, 0, sizeof(sw_l3_route_msg_t));
	shmid6 = shmget((key_t)KEY_SW_STATIC_ROUTE6_GET_ALL, sizeof(sw_staticRouteV6Cfg_table_t), IPC_CREAT|0666);
    if (-1 == shmid6){
        goto DIRECT_EXIT_2;          
    }
    shm6 = shmat(shmid6, NULL, 0);
    if (-1 == (int)shm6){
        goto SHM_REMOVE_2;
    }
    memset(shm6, 0x00, sizeof(sw_staticRouteV6Cfg_table_t));
    p_staticRouteV6CfgTable = (sw_staticRouteV6Cfg_table_t*)shm6;

	msg.key = KEY_SW_STATIC_ROUTE6_GET_ALL;
	
	rv = sw_bsp_l3_route6_show(&msg);
	if(CMD_SUCCESS != rv){
		vty_out(vty, "!  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE); 
        goto SHM_DETACH_2;
	}

	if(0 == p_staticRouteV6CfgTable->num){
        goto SHM_DETACH_2;
	}
	else{

		for(i = 0, index = 0; i < TS_STATIC_ROUTE_MAX_NUM; i++){
			if(index >= p_staticRouteV6CfgTable->num)  break;
			staticRouteV6CfgEntry = &p_staticRouteV6CfgTable->entry[i];
			if(TRUE != staticRouteV6CfgEntry->valid) continue;
			index++;
			memset(nxtBuf, 0, sizeof(nxtBuf));
			memset(dstBuf, 0, sizeof(dstBuf));
			//ip6 route-static 2001:470:1f1b:5b3::20 64 2019:8::9527:160       
			vty_out(vty, "ip6 route-static %s %hhu %s %s", inet_ntop(AF_INET6, (void*)&staticRouteV6CfgEntry->destIp, dstBuf, sizeof(dstBuf)),
				staticRouteV6CfgEntry->prefixlen, inet_ntop(AF_INET6, (void*)&staticRouteV6CfgEntry->nextHop, nxtBuf, sizeof(nxtBuf)), VTY_NEWLINE);
		}		
	}


SHM_DETACH_2:
            shmdt(shm6);
SHM_REMOVE_2:
            shmctl(shmid6, IPC_RMID, 0);
DIRECT_EXIT_2:

    vty_out(vty, "! %s", VTY_NEWLINE);

    return 1;
}

DEFUN (vty_static_route_show_running_config_all,
    vty_static_route_show_running_config_all_cmd,
    "show running-config static-route",
    CMD_SHOW
    CMD_RUNNING_CONFIG_PROMPT
    CMD_STATIC_ROUTE_CONFIG_PROMPT)
{

    switch_l3ipv4_route_static_config_write(vty);

    return CMD_SUCCESS;
}

#endif
/*ended of mandy @20190505*/


void switch_l3_route_vty_init(void)
{
#if 0   //modified by mandy @20190505
	install_element (CONFIG_NODE, &ip_route_config_cmd);
	//install_element (CONFIG_NODE, &ip_route_config_del_cmd);
	install_element (CONFIG_NODE, &ip_route_config_all_del_cmd);
	install_element (CONFIG_NODE, &ip_route_config_show_cmd);
#else
	install_element (CONFIG_NODE, &sw_ip_route_static_set_cmd);
	install_element (CONFIG_NODE, &sw_ip_route_static_del_cmd);
	install_element (CONFIG_NODE, &sw_ip_route_static_del_all_cmd);
	install_element (CONFIG_NODE, &sw_ip_route_static_show_all_cmd);
	install_element (CONFIG_NODE, &vty_static_route_show_running_config_all_cmd);
	install_element (ENABLE_NODE, &vty_static_route_show_running_config_all_cmd);

	install_element (CONFIG_NODE, &sw_ip6_route_static_set_cmd);
	install_element (CONFIG_NODE, &sw_ip6_route_static_del_cmd);
	install_element (CONFIG_NODE, &sw_ip6_route_static_del_all_cmd);
	install_element (CONFIG_NODE, &sw_ip6_route_static_show_all_cmd);

	install_element (CONFIG_NODE, &sw_ip_route_static_show_arp_table_cmd);
	install_element (CONFIG_NODE, &sw_ip_route_static_arp_table_clear_cmd);


	install_element (CONFIG_NODE, &sw_vty_zebra_route_del_one_cmd);
	install_element (CONFIG_NODE, &sw_vty_zebra_route_del_all_cmd);
	install_element (CONFIG_NODE, &sw_zebra_route_show_all_cmd);

	install_element (CONFIG_NODE, &sw_zebra_route_ip6_show_all_cmd);


	//Added by Sriram@2023/4/25
	install_element (COMMON_NODE, &sw_ip_route_static_show_all_cmd);
	install_element (COMMON_NODE, &vty_static_route_show_running_config_all_cmd);
	install_element (COMMON_NODE, &sw_ip6_route_static_show_all_cmd);
	install_element (COMMON_NODE, &sw_ip_route_static_show_arp_table_cmd);
	install_element (COMMON_NODE, &sw_zebra_route_show_all_cmd);
	install_element (COMMON_NODE, &sw_zebra_route_ip6_show_all_cmd);

#endif  //ended
}




