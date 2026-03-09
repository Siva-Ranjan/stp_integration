
#include <stdio.h>
#include <stdlib.h>
#include <log.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

#include <pthread.h>
#include <app_types.h>
#include <ipc_global.h>
#include <port_parse.h>
#include <app_global.h>
#include <switch.h>
#include <switch_err.h>
#include <sw_l3_route.h>
#include <sw_bound.h>
#include <err.h>


#include <bcm/error.h>
#include <bcm/switch.h>
#include <bcm/l2.h>

#include <dhcp/inet.h>

#include <sw_dhcpv6.h>
#include <time_stamp.h>
#include <semaphore.h>


/*
	Define
*/

#ifndef sal_memset
#define sal_memset(a, b, c)     memset(a, b, c)
#endif

#ifndef IPV6_ADDR_LINKLOCAL
#define IPV6_ADDR_LINKLOCAL		0x0020U
#endif

extern struct in6_addr ts_ipv6_subnet_calc(struct in6_addr ipAddr, UINT8 prefixlen);

/*
	global variable
*/
/* flag: 0--disable, 1--server, 2--relay */
int g_dhcpv6_server_relay_flag = 0;
int g_dhcpv6_group_id = -1;
int g_dhcpv6_entry_id = -1;
int g_relay6_sock = -1;

ts_dhcpv6_relay_client_entry * g_relay6_client_list=NULL;
ts_dhcpv6_relay_upstream * g_relay6_upstream_list=NULL;

ts_dhcpv6_relay_server_entry g_relay6_server_entry={0};

extern const char *g_inband_ifname;
char * g_default_dhcpv6_server_relay_address = "FF02::1:2";

sem_t g_relay6_client_sem;


/*
	fucntion
*/



int ts_sw_dhcpv6_packet_redirect_to_uplink()
{
	int rv = 0;
	int  ether_data, ether_mask;
	bcm_pbmp_t	InPorts_data;
	bcm_pbmp_t	InPorts_mask;
	bcm_pbmp_t	redirectPorts_data;
	bcm_pbmp_t	redirectPorts_mask;
	bcm_port_t	bcm_port;
	bcm_mac_t	mac_data, mac_mask;
	UINT8 port;

	if(g_dhcpv6_server_relay_flag != 0 && g_dhcpv6_entry_id != -1){
		rv = bcm_field_entry_destroy(0, g_dhcpv6_entry_id);
		if(rv != 0){
			fprintf(stderr,"==>%s():[Error] entry_destroy fail, rv = %d!\r\n", __func__, rv);
			return rv;
		}

		g_dhcpv6_entry_id = -1;
	}

	if(g_dhcpv6_server_relay_flag == 0 && g_dhcpv6_entry_id != -1){		
		print_debug("g_dhcpv6_entry_id already existed,g_dhcpv6_server_relay_flag=%d,g_dhcpv6_entry_id=%d", g_dhcpv6_server_relay_flag, g_dhcpv6_entry_id);
		return 0;
	}

	rv = bcm_field_entry_create(0, g_dhcpv6_group_id, &g_dhcpv6_entry_id);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] entry_create fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	BCM_PBMP_CLEAR(InPorts_mask);
	BCM_PBMP_NEGATE(InPorts_mask, InPorts_mask);
	BCM_PBMP_CLEAR(InPorts_data);
	//gpon port
	for(port = 1; port <= SYS_PON_PORT_MAX; port++){
		bcm_port = ponif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
	}

	BCM_PBMP_CLEAR(redirectPorts_data);
	BCM_PBMP_NEGATE(redirectPorts_mask, redirectPorts_mask);
	BCM_PBMP_CLEAR(redirectPorts_data);
	//ge
	for(port = 1; port <= SYS_SW_GE_PORT_MAX; port++){
		bcm_port = geif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(redirectPorts_data, bcm_port);
	}
	//xge
	for(port = 1; port <= SYS_SW_XGE_PORT_MAX; port++){
		bcm_port = xgeif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(redirectPorts_data, bcm_port);
	}

	rv = bcm_field_qualify_InPorts(0, g_dhcpv6_entry_id, InPorts_data, InPorts_mask);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] qualify_InPorts fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	mac_data[0] = 0x33;
	mac_data[1] = 0x33;
	mac_data[2] = 0x00;
	mac_data[3] = 0x01;
	mac_data[4] = 0x00;
	mac_data[5] = 0x02;

	mac_mask[0] = 0xFF;
	mac_mask[1] = 0xFF;
	mac_mask[2] = 0xFF;
	mac_mask[3] = 0xFF;
	mac_mask[4] = 0xFF;
	mac_mask[5] = 0xFF;
	rv = bcm_field_qualify_DstMac(0, g_dhcpv6_entry_id, mac_data, mac_mask);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] qualify_DstMac fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	rv = bcm_field_action_ports_add(0, g_dhcpv6_entry_id, bcmFieldActionRedirectPbmp, redirectPorts_data);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] action_add fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	rv = bcm_field_entry_install(0, g_dhcpv6_entry_id);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] entry_install fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	return 0;
}

int ts_sw_dhcpv6_packet_to_cpu()
{
	int rv = 0;
	int  ether_data, ether_mask;
	bcm_pbmp_t	InPorts_data;
	bcm_pbmp_t	InPorts_mask;
	bcm_pbmp_t	redirectPorts_data;
	bcm_pbmp_t	redirectPorts_mask;
	bcm_port_t	bcm_port;
	bcm_mac_t	mac_data, mac_mask;
	UINT8 port;
	
	if(g_dhcpv6_server_relay_flag == 0 && g_dhcpv6_entry_id != -1){
		rv = bcm_field_entry_destroy(0, g_dhcpv6_entry_id);
		if(rv != 0){
			fprintf(stderr,"==>%s():[Error] entry_create fail, rv = %d!\r\n", __func__, rv);
			return rv;
		}

		g_dhcpv6_entry_id = -1;
	}

	if(g_dhcpv6_server_relay_flag != 0 && g_dhcpv6_entry_id != -1){
		print_debug("g_dhcpv6_entry_id already existed,g_dhcpv6_server_relay_flag=%d,g_dhcpv6_entry_id=%d", g_dhcpv6_server_relay_flag, g_dhcpv6_entry_id);
		return 0;
	}

	rv = bcm_field_entry_create(0, g_dhcpv6_group_id, &g_dhcpv6_entry_id);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] entry_create fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	BCM_PBMP_CLEAR(InPorts_mask);
	BCM_PBMP_NEGATE(InPorts_mask, InPorts_mask);
	BCM_PBMP_CLEAR(InPorts_data);
	//gpon port
	for(port = 1; port <= SYS_PON_PORT_MAX; port++){
		bcm_port = ponif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
	}	
	rv = bcm_field_qualify_InPorts(0, g_dhcpv6_entry_id, InPorts_data, InPorts_mask);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] bcm_field_qualify_InPorts fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	mac_data[0] = 0x33;
	mac_data[1] = 0x33;
	mac_data[2] = 0x00;
	mac_data[3] = 0x01;
	mac_data[4] = 0x00;
	mac_data[5] = 0x02;

	mac_mask[0] = 0xFF;
	mac_mask[1] = 0xFF;
	mac_mask[2] = 0xFF;
	mac_mask[3] = 0xFF;
	mac_mask[4] = 0xFF;
	mac_mask[5] = 0xFF;
	rv = bcm_field_qualify_DstMac(0, g_dhcpv6_entry_id, mac_data, mac_mask);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] qualify_DstMac fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	rv = bcm_field_action_add(0, g_dhcpv6_entry_id, bcmFieldActionCopyToCpu, 0, 0);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] action_add fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	rv = bcm_field_entry_install(0, g_dhcpv6_entry_id);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] entry_install fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	return 0;
}

int ts_sw_dhcpv6_init()
{
    int rv = 0;
    bcm_field_qset_t    qset;
    bcm_field_qualify_t qual;
    bcm_field_group_t   gid;

	#if 0
    BCM_FIELD_QSET_INIT(qset);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPorts);

	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifySrcIp6);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDstIp6);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDstMac);
	
    rv = bcm_field_group_create(0, qset, BCM_FIELD_GROUP_PRIO_ANY, &gid);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] group_create fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }
    g_dhcpv6_group_id = gid;
	#else
	g_dhcpv6_group_id = sw_core_acl_internal_group_get();
	#endif
	print_debug("dhcpv6 group create success,g_dhcpv6_group_id=%d", g_dhcpv6_group_id);

    ts_sw_dhcpv6_packet_redirect_to_uplink();

    return 0;
}


int ts_sw_dhcp6_enable(char * data)
{
	ipc_t rv = IPC_OK;
	ipc_t rc = IPC_OK;
	ts_dhcpv6_relay_client_entry *prev, *next;
	ts_dhcpv6_msg *msg = (ts_dhcpv6_msg*)data;

	if(DHCPv6_DISABLE == msg->rsv){		
        rc = ts_sw_dhcpv6_packet_redirect_to_uplink();
		if(rc != 0){
            print_err("==>[Error] ts_sw_dhcpv6_packet_redirect_to_uplink fail, rc = %d!", rc);
            return rc;
        }
		g_dhcpv6_server_relay_flag = DHCPv6_DISABLE;
		
        rc = ts_sw_dhcpv6_packet_to_api_destroy();
        if(rc != 0){
            print_err("==>[Error] ts_sw_dhcpv6_packet_to_api_destroy fail, rc = %d!", rc);
            return rc;
        }
		
    }else if(DHCPv6_RELAY_MODE == msg->rsv){

		if(g_dhcpv6_server_relay_flag != DHCPv6_RELAY_MODE){
			/* Clear client list */
			semaphore_wait(&g_relay6_client_sem);
			if(g_relay6_client_list){
				for(prev=g_relay6_client_list; prev; ){
					next = prev->next;
					free(prev);
					prev = next;
				}

				//free(g_relay6_client_list);
				g_relay6_client_list = NULL;
			}
			semaphore_post(&g_relay6_client_sem);
		}		
    
		rc = ts_sw_dhcpv6_packet_to_cpu();
		if(rc != 0){
            print_err("==>[Error] ts_sw_dhcpv6_packet_to_cpu fail, rc = %d!", rc);
            return rc;
        }
		g_dhcpv6_server_relay_flag = msg->rsv;
		
        rc = ts_sw_dhcpv6_packet_to_api();
        if(rc != 0){
            print_err("==>[Error] ts_sw_dhcpv6_packet_to_api fail, rc = %d!", rc);
            return rc;
        }
		
    }else{
		print_err("==>[Error] Invalid DHCPv6 mode!");
		return -1;
	}

	return rv;
}

int ts_sw_dhcp6_mode_get(int resp_mod, int cmd, char *data, int len)
{
	ipc_t rv = IPC_OK;
	ipc_t rc = IPC_OK;
	ts_dhcpv6_msg *msg = (ts_dhcpv6_msg*)data;

	msg->rsv = g_dhcpv6_server_relay_flag;
	print_debug("g_dhcpv6_server_relay_flag=%d,dhcpv6 mode is: %d", g_dhcpv6_server_relay_flag, msg->rsv);

	rv = ipc_ack(resp_mod, cmd, (unsigned char *)data, sizeof(ts_dhcpv6_msg), &rc);
	if(rv != EXIT_OK)
        print_err("==>[Error] rv = %d!", rv);
	
	return RT_HAS_SEND_ACK;
}


struct in6_addr ts_sw_get_ipv6_link_address(char * ifname, unsigned int scope_value)
{
	FILE *fp;
	struct in6_addr 	addr = {0};
	unsigned int		ifindex = 0;
	unsigned int		prefixlen, scope, flags;
	char			devname[12];
	char			buf[200];

	/* Get link local addresses from /proc/net/if_inet6 */
	fp = fopen("/proc/net/if_inet6", "r");
	if (!fp)
		return addr;

	/* Format "fe80000000000000ee79f2fffe000002 02 40 20 80 	eth0" */
	while (fgets(buf, sizeof(buf), fp))
	{
		//print_debug("buf= %s\n", buf);
		if (21 != sscanf( buf,
			"%02hhx%02hhx%02hhx%02hhx%02hhx%02hhx%02hhx%02hhx%02hhx%02hhx%02hhx%02hhx%02hhx%02hhx%02hhx%02hhx %x %x %x %x %s",
			&addr.s6_addr[ 0], &addr.s6_addr[ 1], &addr.s6_addr[ 2], &addr.s6_addr[ 3],
			&addr.s6_addr[ 4], &addr.s6_addr[ 5], &addr.s6_addr[ 6], &addr.s6_addr[ 7],
			&addr.s6_addr[ 8], &addr.s6_addr[ 9], &addr.s6_addr[10], &addr.s6_addr[11],
			&addr.s6_addr[12], &addr.s6_addr[13], &addr.s6_addr[14], &addr.s6_addr[15],
			&ifindex, &prefixlen, &scope, &flags, devname))
		{
			print_debug("/proc/net/if_inet6 has a broken line, ignoring");
			continue;
		}

		if (!strcmp(ifname, devname) && (scope_value == scope)) {
			break;
		}
		//inet_ntop(PF_INET6, &addr, buf, 200);
		//print_debug("IPv6: %s scope=0x%x\n", buf, scope);
	}

	fclose(fp);
	return addr;
}

int ts_create_relay6_socket(struct in6_addr ipaddr)
{
	int rv=0;
	struct timeval tv;
	struct sockaddr_in6 addr={0};
	
	g_relay6_sock = socket(PF_INET6, SOCK_DGRAM, IPPROTO_UDP);
	if (g_relay6_sock < 0) {
		print_err("Can't create dhcp socket");
		return -1;
	}

	addr.sin6_family = AF_INET6;
	addr.sin6_port = htons(547);
	addr.sin6_addr = ipaddr;
	//inet_pton(AF_INET6, "2001:470:1f1b:5b3::100", (void *)&addr.sin6_addr);
	//inet_pton(AF_INET6, "2019:8::9527:100", (void *)&addr.sin6_addr);	

	if(rv = bind(g_relay6_sock, (struct sockaddr *)&addr, sizeof(struct sockaddr_in6)) < 0){
		print_err("bind failed:%m");
		close(g_relay6_sock);
		g_relay6_sock = -1;
		return rv;
	}
	int on = 1;
#ifdef IPV6_RECVPKTINFO
	/* RFC3542 */
	if (0 != (rv=setsockopt(g_relay6_sock, IPPROTO_IPV6, IPV6_RECVPKTINFO, &on, sizeof(on)))) {
		print_err("setsockopt: IPV6_RECVPKTINFO: %m");
		close(g_relay6_sock);
		g_relay6_sock = -1;
		return rv;
	}
#else
	/* RFC2292 */
	if (0 != (rv=setsockopt(g_relay6_sock, IPPROTO_IPV6, IPV6_PKTINFO, &on, sizeof(on)))) {
		print_err("setsockopt: IPV6_PKTINFO: %m");
		close(g_relay6_sock);
		g_relay6_sock = -1;
		return rv;
	}
#endif

	memset(&tv, 0, sizeof(struct timeval));
	tv.tv_sec  = ARP_PKT_TIME_SEC;  
    tv.tv_usec = ARP_PKT_TIME_USEC;
    rv = setsockopt(g_relay6_sock, SOL_SOCKET, SO_SNDTIMEO, (char*)&tv, sizeof(tv));
    if(rv){
        //print_err("==>[Error] setsockopt SO_SNDTIMEO fail, rv = %d!", rv);
        goto SOCK_EXIT;
    }
	//print_err("22222222222222222222222");
	rv = setsockopt(g_relay6_sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    if(rv){
        //print_err("==>[Error] setsockopt SO_RCVTIMEO fail, rv = %d!", rv);
        goto SOCK_EXIT;
    }

	return rv;

SOCK_EXIT:
	close(g_relay6_sock);
	g_relay6_sock = -1;
	return rv;

}

int ts_sw_dhcp6_relay_set(char * data)
{
	ipc_t rv = IPC_OK;
	ipc_t rc = IPC_OK;
	UINT8 ifname[12] = {0};
	struct in6_addr inband_sub = {0};
	struct in6_addr server_sub = {0};
	sw_inbandCfg_entry_t * p_inband = NULL;
	
	ts_dhcpv6_msg *msg = (ts_dhcpv6_msg*)data;
	ts_dhcpv6_relay_server_entry * p_relay_server;

	if(g_relay6_server_entry.valid){
		print_err("DHCPv6 server already existed.");
		return SW_RT_DHCPV6_RELAY_SERVER_EXIST;
	}

	p_relay_server = (ts_dhcpv6_relay_server_entry*)msg->msg;
	if(NULL == (p_inband = ts_searchInbandV6CfgEntry_by_vid(p_relay_server->vlan_id))){
		print_err("vlanif-%hhu not configured IPv6 address yet.", p_relay_server->vlan_id);
		return SW_RT_DHCPV6_RELAY_INBAND_NOT_EXIST;
	}

	inband_sub = ts_ipv6_subnet_calc(p_inband->ip6_addr, p_inband->prefixlen);
	server_sub = ts_ipv6_subnet_calc(p_relay_server->server_addr, p_inband->prefixlen);
	sprintf(ifname, "%s.%hu", g_inband_ifname, p_relay_server->vlan_id);
	p_relay_server->local_addr = ts_sw_get_ipv6_link_address(ifname, IPV6_ADDR_LINKLOCAL);
	if(!memcpy(&inband_sub, &server_sub, sizeof(struct in6_addr))){
		p_relay_server->link_addr = p_inband->ip6_addr;
	}else{		
		p_relay_server->link_addr = ts_sw_get_ipv6_link_address(ifname, IPV6_ADDR_LINKLOCAL);
	}

	p_relay_server->if_addr = p_inband->ip6_addr;
	memcpy(&g_relay6_server_entry, p_relay_server, sizeof(ts_dhcpv6_relay_server_entry));
	g_relay6_server_entry.valid = 1;

	//UINT8 ipbuf[46]={0};
	//print_debug("inband IPv6 address:%s", inet_ntop(AF_INET6, (const void *)&p_inband->ip6_addr, ipbuf, sizeof(ipbuf)));
	//UINT8 cmdbuf[40]={0};
	//sprintf(cmdbuf, "ifconfig eth1.%hu up", p_relay_server->vlan_id);
	//system(cmdbuf);
	rv = ts_create_relay6_socket(p_inband->ip6_addr);
	if(rv){
		print_err("init relay6 sock failed,rv=%d",rv);
		memset(&g_relay6_server_entry, 0, sizeof(ts_dhcpv6_relay_server_entry));
	}

	return rv;
}

int ts_sw_dhcp6_relay_set_option_16_stat(char * data)
{
    int rv = 0;

    ts_dhcpv6_msg *msg = (ts_dhcpv6_msg*)data;
    ts_dhcpv6_relay_server_entry * p_relay_server;

    p_relay_server = (ts_dhcpv6_relay_server_entry *)msg->msg;
    g_relay6_server_entry.option16_state = p_relay_server->option16_state;

    return rv;
}

int ts_sw_dhcp6_relay_set_option_18_stat(char * data)
{
    int rv = 0;

    ts_dhcpv6_msg *msg = (ts_dhcpv6_msg*)data;
    ts_dhcpv6_relay_server_entry * p_relay_server;

    p_relay_server = (ts_dhcpv6_relay_server_entry *)msg->msg;
    g_relay6_server_entry.option18_state = p_relay_server->option18_state;

        return rv;
}

int ts_sw_dhcp6_relay_set_option_37_stat(char * data)
{
    int rv = 0;

    ts_dhcpv6_msg *msg = (ts_dhcpv6_msg*)data;
    ts_dhcpv6_relay_server_entry * p_relay_server;

    p_relay_server = (ts_dhcpv6_relay_server_entry *)msg->msg;
    g_relay6_server_entry.option37_state = p_relay_server->option37_state;

    return rv;
}

int ts_sw_dhcp6_relay_del(char * data)
{
	ipc_t rv = IPC_OK;
	ipc_t rc = IPC_OK;
	UINT8 ifname[12] = {0};
	struct in6_addr inband_sub = {0};
	struct in6_addr server_sub = {0};
	sw_inbandCfg_entry_t * p_inband = NULL;
	ts_dhcpv6_relay_upstream *prev_up, *next_up;
	ts_dhcpv6_relay_client_entry *prev, *next;	
	ts_dhcpv6_relay_server_entry * p_relay_server;
	
	ts_dhcpv6_msg *msg = (ts_dhcpv6_msg*)data;

	if(!g_relay6_server_entry.valid){
		
		return rv;
	}

	/* Close socket */
	if(g_relay6_sock > 0){
		close(g_relay6_sock);
		g_relay6_sock = -1;
	}

	/* Clear client list */
	semaphore_wait(&g_relay6_client_sem);
	if(g_relay6_client_list){
		for(prev=g_relay6_client_list; prev; ){
			next = prev->next;
			free(prev);
			prev = next;
		}

		//free(g_relay6_client_list);
		g_relay6_client_list = NULL;
	}
	semaphore_post(&g_relay6_client_sem);

	print_debug("Going to clear upstream list(%p)", g_relay6_upstream_list);
	/* Clear upstream list */
	if(g_relay6_upstream_list){
		for(prev_up=g_relay6_upstream_list; prev_up; prev_up=prev_up->next){
			next_up = prev_up->next;
			free(prev_up);
			prev_up = next_up;
		}

		//free(g_relay6_upstream_list);
		g_relay6_upstream_list = NULL;
	}

	memset(&g_relay6_server_entry, 0, sizeof(g_relay6_server_entry));

	return rv;
}

int ts_sw_dhcp6_relay_show(int resp_mod, int cmd, char *data, int len)
{
	ipc_t rv = IPC_OK;
	ipc_t rc = IPC_OK;
	
	ts_dhcpv6_msg *msg = (ts_dhcpv6_msg*)data;
	ts_dhcpv6_relay_server_entry * p_relay_server;

	p_relay_server = (ts_dhcpv6_relay_server_entry *)msg->msg;

	memcpy(p_relay_server, &g_relay6_server_entry, sizeof(g_relay6_server_entry));

	rv = ipc_ack(resp_mod, cmd, (unsigned char *)data, sizeof(ts_dhcpv6_msg), &rc);
	if(rv != EXIT_OK)
        print_err("==>[Error] rv = %d!", rv);

	return RT_HAS_SEND_ACK;
}


ipc_t sw_DHCPv6_cmd(int resp_mod, int cmd, char *data, int len)
{
	ipc_t rc = IPC_OK;

	ts_dhcpv6_msg *msg = NULL;
	msg = (ts_dhcpv6_msg *)data;
	
	//check data length    
	if(len != sizeof(ts_dhcpv6_msg)){
		print_err("unknown length, %d \r\n", len);
		return IPC_ERR_LEN;
	}
	
	print_debug("msg->action[%d]", msg->action);
	switch(msg->action){
		case CMD_SWITCH_DHCP6_ENABLE:
			rc = ts_sw_dhcp6_enable(data);
			break;
		case CMD_SWITCH_DHCP6_MODE_GET:
			rc = ts_sw_dhcp6_mode_get(resp_mod, cmd, data, len);
			break;
		case CMD_SWITCH_DHCP6_RELAY_SET:
			rc = ts_sw_dhcp6_relay_set(data);
			break;
        case CMD_SWITCH_DHCP6_RELAY_SET_OPTION_16_STAT:
            rc = ts_sw_dhcp6_relay_set_option_16_stat(data);
            break;
        case CMD_SWITCH_DHCP6_RELAY_SET_OPTION_18_STAT:
            rc = ts_sw_dhcp6_relay_set_option_18_stat(data);
            break;
        case CMD_SWITCH_DHCP6_RELAY_SET_OPTION_37_STAT:
            rc = ts_sw_dhcp6_relay_set_option_37_stat(data);
            break;
		case CMD_SWITCH_DHCP6_RELAY_DEL:
			rc = ts_sw_dhcp6_relay_del(data);
			break;
		case CMD_SWITCH_DHCP6_RELAY_SHOW:
			rc = ts_sw_dhcp6_relay_show(resp_mod, cmd, data, len);
			break;
		default:
		  print_err("unknown command, %d\n", msg->action);
		  break;
	}

	return rc;
}


void * sw_DHCPv6_relay_thread(void * arg)
{
	int ret, len, payload, dhcp6_len;
	unsigned short srcport;
	struct iaddr srcip6={0};
	//unsigned char dhcpv6_pkt[1500]={0};
	unsigned char dhcpv6_data[SW_PKT_PROTOCOL_MSG_LEN] = {0};
	unsigned int  dhcpv6_size;
	sw_packet_msg *msg = NULL;
	ts_dhcpv6_relay_client_entry *temp, *next;
	ts_dhcpv6_relay_client_entry relay_entry;
	ts_dhcpv6_relay_upstream * upstream;
	
	print_debug("sw_DHCPv6_relay_thread start");

	while(250){
		if(g_dhcpv6_server_relay_flag == 0){
			time_wait(TIME_DELAY_1S);
			continue;
		}

		memset(&relay_entry, 0, sizeof(relay_entry));
		ret = DHCPv6_common_queue_receive(dhcpv6_data, &dhcpv6_size, &relay_entry);
		if(ret <= 0){
			time_wait(TIME_DELAY_100MS);
			continue;
		}		
		print_debug("DHCPv6_common_queue_receive success,ret=%d", ret);

		if(g_relay6_sock < 0){
			print_debug("relay6 socket not init,just drop the DHCPv6 packet");
			time_wait(TIME_DELAY_100MS);
			continue;
		}
		
		//srcmac
		memcpy(&relay_entry.mac, dhcpv6_data+6, 6);

		//srcip
		srcip6.len = 16;
		memcpy(srcip6.iabuf, dhcpv6_data+30, 16);
		relay_entry.srcip = srcip6;
		//print_debug("entry.srcip=%s,srcip=%s", piaddr(relay_entry.srcip), piaddr(srcip6));

		//flowlabel
		relay_entry.flowlabel = dhcpv6_data[22]<<24 | dhcpv6_data[23]<<16 | dhcpv6_data[24]<<8 | dhcpv6_data[25];

		//srcport
		//srcport = dhcpv6_data[62]<<8 | dhcpv6_data[63];
		srcport = *((unsigned short*)(dhcpv6_data+62));
		
		//payload len
		payload = dhcpv6_data[66]<<8 | dhcpv6_data[67];
		dhcp6_len = payload - 8;	//8:udp header

		//dhcpv6 packet
		//memset(dhcpv6_pkt, 0, sizeof(dhcpv6_pkt));		
		//memcpy(dhcpv6_pkt, dhcpv6_data+70, dhcp6_len);
		//print_debug("Going to wait semaphore");
		semaphore_wait(&g_relay6_client_sem);
		
		for(temp=g_relay6_client_list; temp; temp=temp->next){
			if(!memcmp(temp->mac, relay_entry.mac, sizeof(relay_entry.mac))){
				print_debug("hit client_list(%p),srcip=%s,oldip=%s", temp, piaddr(relay_entry.srcip), piaddr(temp->srcip));
				relay_entry.next = temp->next;
				memcpy(temp, &relay_entry, sizeof(relay_entry));
				//temp->next = next;
				temp->refcount++;
				temp->timeout = 0;
				break;
			}
		}		

		if(NULL == temp){
			temp = (ts_dhcpv6_relay_client_entry*)malloc(sizeof(ts_dhcpv6_relay_client_entry));
			if(temp == NULL){
				print_err("dhcpv6 packet malloc failed");
				time_wait(TIME_DELAY_100MS);			
				semaphore_post(&g_relay6_client_sem);
				continue;
			}			
			memset(temp, 0, sizeof(ts_dhcpv6_relay_client_entry));
			memcpy(temp, &relay_entry, sizeof(ts_dhcpv6_relay_client_entry));
			temp->refcount = 1;
			temp->next = g_relay6_client_list;
			g_relay6_client_list = temp;			
			print_debug("new client(%p),srcip=%s,oldip=%s", temp, piaddr(relay_entry.srcip), piaddr(temp->srcip));
		}

		semaphore_post(&g_relay6_client_sem);

#if 0
		upstream = (ts_dhcpv6_relay_upstream*)malloc(sizeof(ts_dhcpv6_relay_upstream));
		if(upstream == NULL){
			print_err("dhcpv6 packet malloc failed");
			time_wait(TIME_DELAY_100MS);
			continue;
		}
		memset(upstream, 0, sizeof(ts_dhcpv6_relay_upstream));
		
		upstream->data = (unsigned char*)malloc(dhcp6_len*sizeof(unsigned char));
		if(NULL == upstream->data){
			print_err("dhcpv6 packet malloc failed");
			free(upstream);
			time_wait(TIME_DELAY_100MS);
			continue;
		}
		memset(upstream->data, 0, dhcp6_len*sizeof(unsigned char));

		memcpy(upstream->data, dhcpv6_data+70, dhcp6_len);
		upstream->data_len = dhcp6_len;
		upstream->src_port = srcport;
		upstream->src_addr = srcip6;
		//upstream->client = temp;
		
		upstream->next = g_relay6_upstream_list;
		g_relay6_upstream_list = upstream;
#else
		ts_do_packet6(dhcpv6_data+70, dhcp6_len, srcport, srcip6);
#endif		
		
	}

	return (void *)0;
}

void * sw_DHCPv6_relay_send_task(void * arg)
{
	ts_dhcpv6_relay_upstream *prev, *next;

	while(250){
		if(g_dhcpv6_server_relay_flag == 0 || g_relay6_sock < 0){
			//print_debug("relay6 socket not init,just drop the DHCPv6 packet");
			time_wait(TIME_DELAY_100MS);
			continue;
		}

		if(NULL == g_relay6_upstream_list){
			time_wait(TIME_DELAY_100MS);
			continue;
		}

		if(g_relay6_upstream_list->next == NULL){	//just one
			prev = g_relay6_upstream_list;
			ts_do_packet6(prev->data, prev->data_len, prev->src_port, prev->src_addr);
			if(prev->data)
				free(prev->data);
			
			free(g_relay6_upstream_list);
			g_relay6_upstream_list = NULL;
		}else{	//tow or more
			for(prev=g_relay6_upstream_list,next=prev->next; next->next; prev=prev->next,next=next->next){
				//do nothing
			}

			ts_do_packet6(next->data, next->data_len, next->src_port, next->src_addr);
			if(next->data)
				free(next->data);
			free(next);
			prev->next = NULL;
		}
	}

	return (void *)0;
}

void * sw_DHCPv6_relay_receive_task(void * arg)
{
	int result;
	struct sockaddr_in6 from={0};
	struct in6_addr to={0};
	struct iaddr ifrom={0};
	unsigned int if_idx = 0;
	unsigned char buf[2000]={0};

	while(250){
		if(g_dhcpv6_server_relay_flag == 0 || g_relay6_sock < 0){
			//print_debug("relay6 socket not init,just drop the DHCPv6 packet");
			time_wait(TIME_DELAY_100MS);
			continue;
		}
		memset(buf, 0, sizeof(buf));
		result = ts_receive_packet6(buf, sizeof(buf), &from, &to, &if_idx);
		if (result <= 0) {
			//print_err("receive_packet6() failed on %m");
			continue;
		}
		print_debug("receive packet6 success,sin6_flowinfo=%u",from.sin6_flowinfo);
		ifrom.len = 16;
		memcpy(ifrom.iabuf, &from.sin6_addr, ifrom.len);
		ts_do_packet6(buf, result, from.sin6_port, &ifrom);
	}
	
	return (void *)0;
}

void * sw_DHCPv6_relay_downstream_task(void * arg)
{
	return (void*)0;
}

int sw_dhcpv6_relay_init(void)
{	 
	int ret;	
	int thread_id, send_thread, recv_thread;
	struct sockaddr_in6 addr={0};


	print_debug("sw_dhcpv6_relay_init start\n");

	ret = semaphore_init_with_true(&g_relay6_client_sem);
	if(ret < 0){
		print_err("dhcpv6_relay_init failed");
		return -1;
	}
		
	ret = dhcpv6_relay_init();
	if(ret){
		print_err("dhcpv6_relay_init failed");
		return -1;
	}

	ts_sw_dhcpv6_init();

	if ((ret = pthread_create(&thread_id, NULL, sw_DHCPv6_relay_thread, NULL)) != 0){		
        print_err("couldn't start sw_DHCPv6_relay_thread\n");
    }

	if ((ret = pthread_create(&send_thread, NULL, sw_DHCPv6_relay_send_task, NULL)) != 0){		//upsteam
        print_err("couldn't start sw_DHCPv6_relay_send_task\n");
    }

	if ((ret = pthread_create(&recv_thread, NULL, sw_DHCPv6_relay_receive_task, NULL)) != 0){		//downstream
        print_err("couldn't start sw_DHCPv6_relay_receive_task\n");
    }

	/**
	if ((ret = pthread_create(&recv_thread, NULL, sw_DHCPv6_relay_downstream_task, NULL)) != 0){		
        print_err("couldn't start sw_DHCPv6_relay_thread\n");
    }
    **/
	
	return 0;
}


