/*
 * FileName:         -sw_l3_route.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           Arno Tyrone,  Date: 2018-12-06
 * 
 */


#include <app_types.h>
#include <ipc_global.h>
#include <port_parse.h>
#include <log.h>
#include <app_global.h>
#include <db_api.h>
#include <bcm/types.h>
#include <bcm/knet.h>
#include <switch_err.h>
#include <sw_l3_route.h>
#include <err.h>
#include <sw_bound.h>
#include <tsapp_macros.h>
#include <bcm/l2.h>
#include <bcm/switch.h>
#include <bcm/l3.h>
#include <ts_config.h>
#include "sw_zebra_route.h"
#include <netinet/icmp6.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <sys/types.h>
#include <sys/wait.h>


unsigned char l3_init_flag = FALSE;

extern sw_l3_route_cfg_t g_l3_route_cfg[4];
extern sw_l3_route_rule_t g_l3_rule[l3_RULE_MAX];
extern int sw_l3_route_cfg_show();
extern int sw_l3_route_rule_show();

sw_staticRouteCfg_table_t *ts_sw_core_get_staticRouteCfgTable(void);

/*function get destnation mac by arp*/
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netpacket/packet.h>
#include <net/ethernet.h>
#include <netinet/in.h>
#include <netinet/ip.h>

#define ETH_HW_ADDR_LEN		6
#define IP_ADDR_LEN				4
#define ARP_FRAME_TYPE		0x0806
#define ETHER_HW_TYPE			1
#define IP_PROTO_TYPE			0x0800
#define OP_ARP_REQUEST		1
#define OP_ARP_REPLY			2

/*Arp packet field offset*/
#define ARP_HW_TYPE_OFF				14
#define ARP_PROT_TYPE_OFF			16
#define ARP_HW_ADDR_LEN_OFF		18
#define ARP_PROT_ADDR_LEN_OFF	19
#define ARP_OPCODE_OFF				20
#define ARP_SRC_MAC_OFF				22
#define ARP_SRC_IP_OFF				28
#define ARP_DST_MAC_OFF				32
#define ARP_DST_IP_OFF				38
typedef unsigned char	_U8;
typedef unsigned short	_U16;
typedef unsigned long	_U32;
typedef char	_S8;
typedef short	_S16;
typedef long	_S32;
typedef int	_BOOL;
typedef void	_VOID;
typedef float	_F32;
typedef double	_F64;

#define G_NULL	(0)
#define G_NULL_PTR	((_VOID *)0)
#define G_SUCCESS	((_U32)0)
#define G_FAILURE	((_U32)(-1))
#define G_FAILURE_SND	((_U32)(-2))
#define G_FAILURE_RSV	((_U32)(-3))

#define G_TRUE	((_BOOL)1)
#define G_FALSE	((_BOOL)0)

/*本地IP和MAC地址*/
/*192.168.10.114*/
_U8 gaucMyIpAddr[IP_ADDR_LEN]	= {0xC0,0xA8,0x0A,0x72};
/*EC:79:F2:FF:EE:F0*/
_U8 gaucMyMacAddr[ETH_HW_ADDR_LEN] = {0xEC,0x79,0xF2,0xFF,0xEE,0xF2};


/* 需要查询的IP和广播MAC地址 */
_U8 gaucQueryIpAddr[IP_ADDR_LEN]={0xC0,0xA8,0x0A,0x01};/*192.168.10.1*/
_U8 gaucBroadcastMacAddr[ETH_HW_ADDR_LEN]={0xff,0xff,0xff,0xff,0xff,0xff};

extern int g_ip6_addr_added;
extern const char *g_inband_ifname;
extern int sw_ip6_static_route_l3_route_del(struct in6_addr destIp, UINT8 prefixlen);
typedef struct ARP_PACKET{
_U8		targ_hw_addr[ETH_HW_ADDR_LEN];
_U8		src_hw_addr[ETH_HW_ADDR_LEN];
_U16	frame_type;
_U16	hw_type;
_U16	prot_type;
_U8		hw_addr_size;
_U8		prot_addr_size;
_U16	op;
_U8		sndr_hw_addr[ETH_HW_ADDR_LEN];
_U8		sndr_ip_addr[IP_ADDR_LEN];
_U8		rcpt_hw_addr[ETH_HW_ADDR_LEN];
_U8		rcpt_ip_addr[IP_ADDR_LEN];
_U8		padding[18];
}ST_ARP_PACKET;

_VOID arp_display(ST_ARP_PACKET *pstArpPkt)
{
	printf("-----------------------------------------------------------\r\n");
	printf("ARP	Message:\r\n");
	printf("HwType:	%04x\r\n",ntohs(pstArpPkt->hw_type));
	printf("ProType:	%04x\r\n",ntohs(pstArpPkt->prot_type));
	printf("HwAddrLen:	%x\r\n",pstArpPkt->hw_addr_size);
	printf("ProAddrLen:	%x\r\n",pstArpPkt->prot_addr_size);
	printf("OpCode:	%04x\r\n",ntohs(pstArpPkt->op));
	printf("Target:	%02x-%02x-%02x-%02x-%02x-%02x(%d.%d.%d.%d)\r\n",
			pstArpPkt->sndr_hw_addr[0],
			pstArpPkt->sndr_hw_addr[1],
			pstArpPkt->sndr_hw_addr[2],
			pstArpPkt->sndr_hw_addr[3],
			pstArpPkt->sndr_hw_addr[4],
			pstArpPkt->sndr_hw_addr[5],
			pstArpPkt->sndr_ip_addr[0],
			pstArpPkt->sndr_ip_addr[1],
			pstArpPkt->sndr_ip_addr[2],
			pstArpPkt->sndr_ip_addr[3]);
		printf("Target: %02x-%02x-%02x-%02x-%02x-%02x(%d.%d.%d.%d)\r\n",
			pstArpPkt->rcpt_hw_addr[0], 
			pstArpPkt->rcpt_hw_addr[1],
			pstArpPkt->rcpt_hw_addr[2], 
			pstArpPkt->rcpt_hw_addr[3],
			pstArpPkt->rcpt_hw_addr[4], 
			pstArpPkt->rcpt_hw_addr[5],
			pstArpPkt->rcpt_ip_addr[0], 
			pstArpPkt->rcpt_ip_addr[1],
			pstArpPkt->rcpt_ip_addr[2],
			pstArpPkt->rcpt_ip_addr[3]);
		printf("-----------------------------------------------------------\r\n");
} 

char arp_match(ST_ARP_PACKET *pstArpPkt)
{

	#if 0
	printf("pstArpPkt->rcpt_ip_addr=%d.%d.%d.%d \r\n"
		, pstArpPkt->rcpt_ip_addr[0], pstArpPkt->rcpt_ip_addr[1]
		, pstArpPkt->rcpt_ip_addr[2], pstArpPkt->rcpt_ip_addr[3]);
		
	printf("pstArpPkt->rcpt_ip_addr=%d.%d.%d.%d \r\n"
		, gaucMyIpAddr[0], gaucMyIpAddr[1]
		, gaucMyIpAddr[2], gaucMyIpAddr[3]);
	#endif
	
	/*ARP报文是否发给我的*/	
	if(!memcmp(pstArpPkt->rcpt_ip_addr, gaucMyIpAddr,IP_ADDR_LEN))
	{
		/*判断操作码,判断是请求报文还是应答报文*/		
		PRINT_LOG(PRINT_VAL, "pstArpPkt->op=0x%x!", pstArpPkt->op);
		if(pstArpPkt->op == ntohs(OP_ARP_REPLY)){
			return G_TRUE;
		}else{
			return G_FALSE;
		}
	}else{
		return G_FALSE;
	}
	
}



int arp_socket_mac_get(char *nexthop_mac_buf, unsigned long MyIpAddr, unsigned long QueryIpAddr)
{
	int i = 0, rv = 0;
	int	arpfd = 0;
	int	retval = 0;
	unsigned char eth_ge_str[8];
	struct	sockaddr_ll ll;
	struct	ifreq	ifr;
	ST_ARP_PACKET	*pstSendArpPkt;
	ST_ARP_PACKET	*pstRecvArpPkt;
	unsigned long snd_ip_addr;
	
	struct timeval tv;	//Added by sammy@2019/3/19 for send&rec pkt time out

	gaucMyIpAddr[0] = MyIpAddr >> 24 & 0xff;
	gaucMyIpAddr[1] = MyIpAddr >> 16 & 0xff;
	gaucMyIpAddr[2] = MyIpAddr >> 8 & 0xff;
	gaucMyIpAddr[3] = MyIpAddr >> 0 & 0xff;
	
	PRINT_LOG(PRINT_VAL, "gaucMyIpAddr=%d.%d.%d.%d "
		, gaucMyIpAddr[0], gaucMyIpAddr[1]
		, gaucMyIpAddr[2], gaucMyIpAddr[3]);

	gaucQueryIpAddr[0] = QueryIpAddr >> 24 & 0xff;
	gaucQueryIpAddr[1] = QueryIpAddr >> 16 & 0xff;
	gaucQueryIpAddr[2] = QueryIpAddr >> 8 & 0xff;
	gaucQueryIpAddr[3] = QueryIpAddr >> 0 & 0xff;
	
	PRINT_LOG(PRINT_VAL, "gaucQueryIpAddr=%d.%d.%d.%d "
		, gaucQueryIpAddr[0], gaucQueryIpAddr[1]
		, gaucQueryIpAddr[2], gaucQueryIpAddr[3]);
	
	pstSendArpPkt = (ST_ARP_PACKET *)malloc(sizeof(ST_ARP_PACKET));
	if(pstSendArpPkt == G_NULL_PTR){return G_NULL;}
	memset((char *)pstSendArpPkt, 0, sizeof(ST_ARP_PACKET));

	pstRecvArpPkt = (ST_ARP_PACKET *)malloc(sizeof(ST_ARP_PACKET));
	if(pstRecvArpPkt == G_NULL_PTR){return G_NULL;}
	memset((char *)pstRecvArpPkt, 0, sizeof(ST_ARP_PACKET));

	pstSendArpPkt->frame_type			= htons(ARP_FRAME_TYPE);
	pstSendArpPkt->hw_type				= htons(ETHER_HW_TYPE);
	pstSendArpPkt->prot_type			= htons(IP_PROTO_TYPE);
	pstSendArpPkt->hw_addr_size		= ETH_HW_ADDR_LEN;
	pstSendArpPkt->prot_addr_size	= IP_ADDR_LEN;
	pstSendArpPkt->op							= htons(OP_ARP_REQUEST);

	memcpy(pstSendArpPkt->src_hw_addr,gaucMyMacAddr,ETH_HW_ADDR_LEN);
	memcpy(pstSendArpPkt->sndr_hw_addr,gaucMyMacAddr,ETH_HW_ADDR_LEN);
	memcpy(pstSendArpPkt->targ_hw_addr,gaucBroadcastMacAddr,ETH_HW_ADDR_LEN);
	memcpy(pstSendArpPkt->rcpt_hw_addr,gaucBroadcastMacAddr,ETH_HW_ADDR_LEN);

	memcpy(pstSendArpPkt->sndr_ip_addr,gaucMyIpAddr,IP_ADDR_LEN);
	memcpy(pstSendArpPkt->rcpt_ip_addr,gaucQueryIpAddr,IP_ADDR_LEN);
	bzero(pstSendArpPkt->padding,18);

	arpfd =	socket(PF_PACKET, SOCK_RAW,	htons(ETH_P_ARP));
	if (arpfd <= 0){
		print_err("socket err");
		return G_FAILURE_SND;
	}else
		PRINT_LOG(PRINT_VAL, "arpfd=%d", arpfd);
	
	memset((char *)&ifr, 0, sizeof(struct ifreq));
	Foreach(i, 0, 4){
		if(g_l3_route_cfg[i].netif_id 
			&& g_l3_route_cfg[i].knet_flag){
			sprintf(eth_ge_str, "%s%d", "eth.ge", i+1);
			//strncpy(ifr.ifr_name,"eth.ge1",strlen("eth.ge1"));
			strncpy(ifr.ifr_name, eth_ge_str, strlen(eth_ge_str));
		}
		
		/**/	
		if(i == 4){
			PRINT_LOG(PRINT_VAL, "i=%d", i);
			strncpy(ifr.ifr_name,"eth0",strlen("eth0"));
		}
	}
	PRINT_LOG(PRINT_VAL, "ifr.ifr_name=%s", ifr.ifr_name);

	/*获取这个接口的索引*/
	retval = ioctl(arpfd, SIOCGIFINDEX, &ifr);
	if(retval != 0){		
		print_err("retval=%d", retval);
		return G_FAILURE;
	}else
		PRINT_LOG(PRINT_VAL, "retval=%d", retval);

	/*Bind to ethernet interface*/
	memset(&ll, 0, sizeof(ll));
	ll.sll_family		= PF_PACKET;
	ll.sll_ifindex	= ifr.ifr_ifindex;
	ll.sll_protocol	= htons(ETH_P_ARP);
	retval = bind(arpfd, (struct sockaddr *)&ll, sizeof(ll));
	if(retval < 0){
		close(arpfd);
		return G_FAILURE;
	}
	
	//Added by sammy@2019/3/19 for send&rec pkt time out
	tv.tv_sec  = ARP_PKT_TIME_SEC;  
    tv.tv_usec = ARP_PKT_TIME_USEC;
    retval = setsockopt(arpfd, SOL_SOCKET, SO_SNDTIMEO, (char*)&tv, sizeof(tv));
    if(retval){
        print_err("[Error] ARP setsockopt SO_SNDTIMEO err");
        close(arpfd);
        return G_FAILURE;
    }
	
	while(1)
	{
		if(sendto(arpfd, pstSendArpPkt, sizeof(ST_ARP_PACKET), 0, 0, 0) < 0)
		{
			print_err("send arp fail!");
			return G_FAILURE_SND;
		}else{
			//Added by sammy@2019/3/19 for send&rec pkt time out
            retval = setsockopt(arpfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
            if(retval){
                print_err("[Error] ARP setsockopt SO_RCVTIMEO err");
                close(arpfd);
                return G_FAILURE;
            }
			
            PRINT_LOG(PRINT_VAL,"send arp success!");
        }

		while(1)
		{
			if(rv = (recvfrom(arpfd, pstRecvArpPkt, sizeof(ST_ARP_PACKET), 0, 0, 0) ) >= 0)
			{
				/*The mac get failed*/
				if(pstRecvArpPkt->sndr_hw_addr[0] == 0x00
				  && pstRecvArpPkt->sndr_hw_addr[1] == 0x00
					&& pstRecvArpPkt->sndr_hw_addr[2] == 0x00
					&& pstRecvArpPkt->sndr_hw_addr[3] == 0x00
					&& pstRecvArpPkt->sndr_hw_addr[4] == 0x00
					&& pstRecvArpPkt->sndr_hw_addr[5] == 0x00){
					continue;
				}
				
				if(arp_match(pstRecvArpPkt))
				{
					arp_display(pstRecvArpPkt);
					memcpy(nexthop_mac_buf, pstRecvArpPkt->sndr_hw_addr,ETH_HW_ADDR_LEN);					
					break;
				}
					
			}
			else{
				return G_FAILURE_RSV;
			}
			
			PRINT_LOG(PRINT_VAL, "Target: %02x-%02x-%02x-%02x-%02x-%02x(%d.%d.%d.%d)\r\n",
					pstRecvArpPkt->sndr_hw_addr[0],
					pstRecvArpPkt->sndr_hw_addr[1],
					pstRecvArpPkt->sndr_hw_addr[2],
					pstRecvArpPkt->sndr_hw_addr[3],
					pstRecvArpPkt->sndr_hw_addr[4],
					pstRecvArpPkt->sndr_hw_addr[5],
					pstRecvArpPkt->sndr_ip_addr[0],
					pstRecvArpPkt->sndr_ip_addr[1],
					pstRecvArpPkt->sndr_ip_addr[2],
					pstRecvArpPkt->sndr_ip_addr[3]);
		}

		/*the nexthop mac get success*/
		if(pstRecvArpPkt->sndr_hw_addr[0] != 0x00
			|| pstRecvArpPkt->sndr_hw_addr[1] != 0x00
			|| pstRecvArpPkt->sndr_hw_addr[2] != 0x00
			|| pstRecvArpPkt->sndr_hw_addr[3] != 0x00
			|| pstRecvArpPkt->sndr_hw_addr[4] != 0x00
			|| pstRecvArpPkt->sndr_hw_addr[5] != 0x00)
			break;

	}

	close(arpfd);
	
	free(pstSendArpPkt);
	free(pstRecvArpPkt);
	pstSendArpPkt = NULL;
	pstRecvArpPkt = NULL;

	return G_SUCCESS;	
}



char *arp_mac_get(const char *req_ip)
{
	FILE	*proc;
	char ip[16];
	char mac[18];
	char * reply = NULL;
 
	if(!(proc = fopen("/proc/net/arp", "r")))
	{
		return NULL;
	}
 
   /* Skip first line */
	 while(!feof(proc) && fgetc(proc) != '\n');
 
	 /* Find ip, copy mac in reply */
	 reply = NULL;
  while (!feof(proc) 
  	&& (fscanf(proc, " %15[0-9.] %*s %*s %17[A-Fa-f0-9:] %*s %*s", ip, mac) == 2)) {
		if (strcmp(ip, req_ip) == 0) {
			reply = strdup(mac);
			break;
		}
  }
 
	fclose(proc);

	return reply;
}

//////////////////////////////////////////////////////////////////////////////////

/*modified by mandy @20190505*/
#if 0
int sw_l3_route_cfg_set(char *ipaddr, char *net_mask, char* gw)
{
	int rv = 0;
	uint unit = 0;
	int i , gw_a, gw_b, gw_c, gw_d;
	bcm_port_t	port = 0;
	bcm_pbmp_t 	pbmp;
	bcm_pbmp_t 	ubmp;
	bcm_vlan_t 	vid = 0;
	bcm_port_t portid;
	u8_t t_buf[256] = {0};
	u8_t mac_buf[24] = {0};
	u8_t nexthop_mac_buf[6] = {0};
	u8_t nexthop_buf[32] = {0};
	int l3_intf_id		= 0;
	int egr_entry_id	= 0;
	int l3_rule_idx		= 0;
	int j = 0, v, mi, mx;
	

	unsigned long ipaddress,outband_ip_addr,gw_addr;
	unsigned long netmask,outband_netmask_addr;
	unsigned char ip_subnet[4];
	unsigned char ip[4];
	
	PRINT_LOG(PRINT_VAL,"ip=%s mask=%s gateway=%s", ipaddr, net_mask, gw);
	
	sscanf(gw, "%d.%d.%d.%d", &gw_a, &gw_b, &gw_c, &gw_d);
	
	PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(ipaddr,ipaddress,ipaddress);
	if((0xffffffff == ipaddress)||(0 == ipaddress)||(0x7f000001 == ipaddress)){
		printf("Warring, IP address is illegal.\n");
		return rv;
	}
	
	PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(net_mask,netmask,netmask);
	if((0xffffffff == netmask)||(0 == netmask)||(0x7f000001 == netmask)){
		printf("Warring, netmask is illegal.\n");
		return rv;
	}

	PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(gw,gw_addr,gw_addr);
	if((0xffffffff == gw_addr)||(0 == gw_addr)||(0x7f000001 == gw_addr)){
		printf("Warring, IP address is illegal.\n");
		return rv;
	}

	if(rv == RT_ERR){
		printf("error arp nexthop mac get failed. \r\n");
	}
	
	//sw_l3_route_cfg_show();
	/*save cfguration for l3 route to g_l3_route_cfg*/
	mi = 0;
	mx = 4;
	Foreach(v, mi, mx)
	{
		if(g_l3_route_cfg[v].vlan != 0 
				&& g_l3_route_cfg[v].vlan_flag == TRUE
				&& g_l3_route_cfg[v].knet_flag == TRUE
				&& g_l3_route_cfg[v].route_flag == 0){
			g_l3_route_cfg[v].dst_ipaddr 	= ipaddress;
			g_l3_route_cfg[v].netmask 		= netmask;
			g_l3_route_cfg[v].gw_addr 		= gw_addr;
		}

	}
	
	/*
	eth.ge1 0xEC,0x79,0xF2,0xFF,0xEE,0xF2
	eth.ge3 0xEC,0x79,0xF2,0xFF,0xEE,0xF4
	
	l3 intf add mac=EC:79:F2:FF:EE:F2 vlan=100 intf=1
	l3 intf add mac=EC:79:F2:FF:EE:F3 vlan=100 intf=3
	
	l3 l3table add IP=10.10.10.5 intf=1 mac=00:00:00:01:00:03 hit=true port=ge10
	l3 l3table add IP=192.168.1.5 intf=3 mac=00:00:00:01:00:04 hit=true port=ge12
	
	l3 defip add IP=10.10.10.0 Mask=255.255.255.0 mac=00:00:00:01:00:03 intf=4 port=ge10 hit=true
	l3 defip add IP=192.168.1.0 Mask=255.255.255.0 mac=00:00:00:01:00:04	intf=5 port=ge12 hit=true
	*/
		
	memset(nexthop_buf, 0x00, sizeof(nexthop_buf));
	/*Get mac of next hop*/
//	nexthop_mac_buf = arp_mac_get(ipaddr);

	/*find the virtual interface*/
	Foreach(i, 0, 4)
	{
		if(g_l3_route_cfg[i].knet_flag != TRUE)
			continue;
		else
			break;
	}

	if(i >= 4){
			print_err("There is no virtual interface exist.");
			return SW_KNET_NETIF_NOT_EXIST;
	}

	/*the virtual interface is created with the GE port*/
	portid = i;
	/*get nexthop mac by arp*/
	if(g_l3_route_cfg[portid].dst_ipaddr
		&& g_l3_route_cfg[portid].gw_addr
		&& g_l3_route_cfg[portid].inband_ip
		&& g_l3_route_cfg[portid].inband_mask){
		memcpy(gaucMyMacAddr, g_l3_route_cfg[portid].eth_addr, ETH_HW_ADDR_LEN);
		PRINT_LOG(PRINT_VAL, "gaucMyMacAddr=%02x:%02x:%02x:%02x:%02x:%02x"
			, gaucMyMacAddr[0], gaucMyMacAddr[1], gaucMyMacAddr[2]
			, gaucMyMacAddr[3], gaucMyMacAddr[4], gaucMyMacAddr[5]);
		/*nexthop mac gaucMyIpAddr gaucQueryIpAddr*/
		//rv = arp_socket_mac_get(nexthop_mac_buf, ipaddress, gw_addr); 	
//		rv = arp_socket_mac_get(nexthop_mac_buf, g_l3_route_cfg[portid].inband_ip, ipaddress); 		
		rv = arp_socket_mac_get(nexthop_mac_buf, g_l3_route_cfg[portid].inband_ip, gw_addr);		

		PRINT_LOG(PRINT_VAL, "rv=%d", rv);
		if(rv == G_FAILURE)
			return G_FAILURE;
		else if(rv == G_FAILURE_SND)
			return G_FAILURE_SND;
		else if(rv == G_FAILURE_RSV)
			return G_FAILURE_RSV;
	}

	sprintf(nexthop_buf, "%02x:%02x:%02x:%02x:%02x:%02x"
		, nexthop_mac_buf[0], nexthop_mac_buf[1], nexthop_mac_buf[2]
		, nexthop_mac_buf[3], nexthop_mac_buf[4], nexthop_mac_buf[5]);

	/*inialized once for l3*/
	if(!l3_init_flag){
		sh_process_command(0, "l3 init");
		//sh_process_command(0, "sc l3egressmode");
		sh_process_command(0, "sc l3egressmode=0x1");
		//sh_process_command(0, "sc l3egressmode");

		l3_init_flag = TRUE;
	}
	
#if 1
//Foreach(i, 0, 4){}

	/*Check the virtual interface|L3 interface TRUE
	if(g_l3_route_cfg[i].netif_id > 0 
		&& g_l3_route_cfg[i].route_flag == 0){
	*/
	if(g_l3_route_cfg[portid].knet_flag == 1 && 
		(g_l3_route_cfg[portid].ge_port == 1
			|| g_l3_route_cfg[portid].ge_port == 2
			|| g_l3_route_cfg[portid].ge_port == 3
			|| g_l3_route_cfg[portid].ge_port == 4)){

		/*The mac of eth.gexxx*/
		memset(mac_buf, 0x00, sizeof(mac_buf));
		sprintf(mac_buf, "%02x:%02x:%02x:%02x:%02x:%02x"
			, g_l3_route_cfg[portid].eth_addr[0], g_l3_route_cfg[portid].eth_addr[1]
			, g_l3_route_cfg[portid].eth_addr[2], g_l3_route_cfg[portid].eth_addr[3]
			, g_l3_route_cfg[portid].eth_addr[4], g_l3_route_cfg[portid].eth_addr[5]);

		//l3_intf_id	= g_l3_route_cfg[i].netif_id;
		vid	= g_l3_route_cfg[portid].vlan;
		
		/*Check VLAN TRUE*/
		if(g_l3_route_cfg[portid].vlan > 0 &&
			g_l3_route_cfg[portid].vlan_flag == 1){

			/*l3 rule max is 10*/
			/*check l3 intferface exist or not*/
			Foreach(i, 0, l3_RULE_MAX)
			{ 				
				if(g_l3_rule[i].l3_intf_id != 0
					&& g_l3_rule[i].dst_ipaddr == ipaddress){
					print_err("the l3 interface is exist.[%d]", l3_intf_id);						
					return RT_ERR;
				}
			}

			/*l3 rule idx start with the smallest in g_l3_rule[i] which not usedd,belong to 0~10*/	
			Foreach(i, 0, l3_RULE_MAX)
			{ 				
				if(g_l3_rule[i].l3_intf_id == 0
					&& g_l3_rule[i].dst_ipaddr == 0){
						l3_rule_idx = i;
						i = 0;
					break;
				}
			}
			
			/*check l3 intferface exist, l3 intf id Increment*/
			mi = 0;
			mx = l3_RULE_MAX;
			/*find the max l3 intf id at g_l3_rule*/
			Foreach(v, mi, mx)
			{
				if(g_l3_rule[v].l3_intf_id != 0)
				{
					if(l3_intf_id < g_l3_rule[v].l3_intf_id)
						l3_intf_id = g_l3_rule[v].l3_intf_id;
				}
			}

			if(!l3_intf_id){
				l3_intf_id = 1;
			}else{
				/*check l3 egress entry exist, egr_entry_id Increment*/
				l3_intf_id = l3_intf_id + 1;
			}
			

			/*Add L3 interface*/
			memset(&t_buf, 0x00, sizeof(t_buf));
			sprintf(t_buf, "%s %s%s %s%d %s%d"
				, "l3 intf add"
				, "mac=", mac_buf
				, "vlan=", vid
				, "intf=", l3_intf_id);

			PRINT_LOG(PRINT_VAL, "t_buf=%s", t_buf);
			sh_process_command(0, t_buf);
			/*save l3 intf id to g_l3_rule[l3_intf_id-1].l3_intf_id
			Foreach(v, mi, mx)
			{
				if(!g_l3_rule[v].l3_intf_id){
					g_l3_rule[v].l3_intf_id = l3_intf_id;
					break;
				}
			}*/


			/*check l3 egress entry exist or not
			egr_entry_id = g_l3_rule[l3_rule_idx].egr_entry_id;
			if(egr_entry_id != 0){
				print_err("the l3 interface is exist.[%d]", egr_entry_id);
				return RT_ERR;
			}*/

			memset(&t_buf, 0x00, sizeof(t_buf));
			/*l3 egress add mac=0:0:2:2:2:2 intf=0 port=xe0 mod=0*/
			sprintf(t_buf, "%s %s%s %s%d %s%d"
				, "l3 egress add"
				, "mac=", nexthop_buf
				, "intf=", l3_intf_id
				, "port=ge", 10 + portid
				, "mod=0");
			PRINT_LOG(PRINT_VAL, "t_buf=%s", t_buf);
			sh_process_command(0, t_buf);
			
			mi = 0;
			mx = l3_RULE_MAX;
			Foreach(v, mi, mx)
			{
				/*save l3 intf id to g_l3_rule[l3_intf_id-1].l3_intf_id*/
				if(!g_l3_rule[v].l3_intf_id){
					g_l3_rule[v].l3_intf_id = l3_intf_id;
				}
				
				/*save l3 egress entry to g_l3_rule[v].egr_entry_id*/
				if(g_l3_rule[v].l3_intf_id == l3_intf_id){
					g_l3_rule[v].egr_entry_id = egr_entry_id; 
				}

				break;
			}			
			
			/*Find the max egr_entry_id it g_l3_rule,begin with 100002*/
			/*check l3 egress entry id exist or not*/
			mi = 0;
			mx = l3_RULE_MAX;
			Foreach(v, mi, mx)
			{
				if(g_l3_rule[v].egr_entry_id != 0)
				{
					if(egr_entry_id < g_l3_rule[v].egr_entry_id)
						egr_entry_id = g_l3_rule[v].egr_entry_id;
				}
			}
			
			/*l3 egress entry id start at 100002*/
			if(!egr_entry_id){
				egr_entry_id = l3_EGR_ENTRY_ID;
			}else{
				/*check l3 egress entry exist, egr_entry_id Increment*/
				egr_entry_id = egr_entry_id + 1;
			}
			
			PRINT_LOG(PRINT_VAL, "egr_entry_id=%d", egr_entry_id);
			
			if(nexthop_mac_buf[0] == 0x00
					&& nexthop_mac_buf[1] == 0x00
					&& nexthop_mac_buf[2] == 0x00
					&& nexthop_mac_buf[3] == 0x00
					&& nexthop_mac_buf[4] == 0x00
					&& nexthop_mac_buf[5] == 0x00){
			#if 0
				/*Add destnation address of host*/
				memset(&t_buf, 0x00, sizeof(t_buf));
				sprintf(t_buf, "%s %s%s %s%d %s %s%d"
					, "l3 l3table add"
					, "IP=", ipaddr
					, "intf=", l3_EGR_ENTRY_ID+i
					, "hit=true"
					, "port=ge", 10+i);
				PRINT_LOG(PRINT_VAL, "t_buf=%s", t_buf);
				//sh_process_command(0, "l3 l3table add IP=10.10.10.115 intf=1 mac=00:00:00:01:00:01 hit=true port=ge10");
				sh_process_command(0, t_buf);
			#endif
				
				/*Add L3 table*/
				memset(&t_buf, 0x00, sizeof(t_buf));
				sprintf(t_buf, "%s %s%d.%d.%d.%d %s%s %s%d %s %s%d"
					, "l3 defip add"
					, "IP=", gw_a, gw_b, gw_c, 0
					, "Mask=", net_mask //255, 255, 255, 0
					, "intf=", egr_entry_id
					, "hit=true"
					, "port=ge", 10+portid);
				PRINT_LOG(PRINT_VAL, "t_buf=%s", t_buf);
				//sh_process_command(0, "l3 defip add IP=10.10.10.0 Mask=255.255.255.0 mac=00:00:00:01:00:01 intf=1 port=ge10 hit=true");
				sh_process_command(0, t_buf);
				
				g_l3_route_cfg[portid].route_flag	= 1;
				g_l3_rule[l3_rule_idx].ge_port			= g_l3_route_cfg[portid].ge_port;
				g_l3_rule[l3_rule_idx].dst_ipaddr 	= ipaddress;
				g_l3_rule[l3_rule_idx].netmask			= netmask;
				g_l3_rule[l3_rule_idx].gw_addr			= gw_addr;
				g_l3_rule[l3_rule_idx].egr_entry_id	= egr_entry_id;

			}else{
			
		#if 0
				/*Add destnation address of host*/
				memset(&t_buf, 0x00, sizeof(t_buf));
				sprintf(t_buf, "%s %s%s %s%d %s %s%d"
					, "l3 l3table add"
					, "IP=", ipaddr
					, "intf=", l3_EGR_ENTRY_ID+i
					, "hit=true"
					, "port=ge", 10+i);
				PRINT_LOG(PRINT_VAL, "t_buf=%s", t_buf);
				//sh_process_command(0, "l3 l3table add IP=10.10.10.115 intf=1 mac=00:00:00:01:00:01 hit=true port=ge10");
				sh_process_command(0, t_buf);
				g_l3_route_cfg[i].egr_entry_id = l3_EGR_ENTRY_ID;
		#endif
				
				/*Add L3 table*/
				memset(&t_buf, 0x00, sizeof(t_buf));
				sprintf(t_buf, "%s %s%d.%d.%d.%d %s%s %s%s %s%d %s %s%d"
					, "l3 defip add"
					, "IP=", gw_a, gw_b, gw_c, 0
					, "mac=", nexthop_buf
					, "Mask=", net_mask //255, 255, 255, 0
					, "intf=", egr_entry_id
					, "hit=true"
					, "port=ge", 10 + portid);
					
				PRINT_LOG(PRINT_VAL, "t_buf=%s", t_buf);
				//sh_process_command(0, "l3 defip add IP=10.10.10.0 Mask=255.255.255.0 mac=00:00:00:01:00:01 intf=1 port=ge10 hit=true");
				sh_process_command(0, t_buf);
				
				g_l3_route_cfg[portid].route_flag		= 1;
				g_l3_rule[l3_rule_idx].ge_port			= g_l3_route_cfg[portid].ge_port;
				g_l3_rule[l3_rule_idx].dst_ipaddr 	= ipaddress;
				g_l3_rule[l3_rule_idx].netmask			= netmask;
				g_l3_rule[l3_rule_idx].gw_addr			= gw_addr;
				g_l3_rule[l3_rule_idx].egr_entry_id	= egr_entry_id;

			}


		}

	}

#else
	bcm_mac_t intf_mac;

	Foreach(i, 0, 4)
	{
		if(g_l3_route_cfg[i].eth_addr[0] == 0xEC)
		{
			memset(&intf_mac, 0x00, sizeof(bcm_mac_t));
			memcpy(&intf_mac, &g_l3_route_cfg[i].eth_addr, sizeof(bcm_mac_t));
			PRINT_LOG(PRINT_VAL, "intf_mac=%02x:%02x:%02x:%02x:%02x:%02x"
					, intf_mac[0], intf_mac[1], intf_mac[2]
					, intf_mac[3], intf_mac[4], intf_mac[5]);
		}
		/*eth.ge1 0xEC,0x79,0xF2,0xFF,0xEE,0xF2*/
		/*eth.ge3 0xEC,0x79,0xF2,0xFF,0xEE,0xF3*/
		/*eth.ge3 0xEC,0x79,0xF2,0xFF,0xEE,0xF4*/
		/*eth.ge3 0xEC,0x79,0xF2,0xFF,0xEE,0xF5*/
		/*There is no virtual network interface*/
				
	}
	//memset(&intf_mac, 0x00, sizeof(bcm_mac_t));
	//memcpy(&intf_mac, &g_l3_route_cfg[i].eth_addr, sizeof(bcm_mac_t));

	if(g_l3_route_cfg[0].netif_id > 0 
		&& g_l3_route_cfg[0].route_flag == 0){
		
	memset(&intf_mac, 0x00, sizeof(bcm_mac_t));
	memcpy(&intf_mac, &g_l3_route_cfg[0].eth_addr, sizeof(bcm_mac_t));
	if(intf_mac[5] == 0xF2){
		PRINT_LOG(PRINT_VAL, "g_l3_route_cfg[0].route_flag=%d ", g_l3_route_cfg[0].route_flag);
		
		l3_intf_id = g_l3_route_cfg[0].netif_id;
		vid = g_l3_route_cfg[0].vlan;
		if(vid > 0 
			&& g_l3_route_cfg[0].vlan_flag == TRUE){

			memset(&t_buf, 0x00, sizeof(t_buf));
			sprintf(t_buf, "%s %s%d %s%d", "l3 intf add mac=EC:79:F2:FF:EE:F2", "vlan=", vid, "intf=", l3_intf_id);
			sh_process_command(0, t_buf);
			PRINT_LOG(PRINT_VAL, "t_buf=%s", t_buf);
			/*ipaddr,gw
			memset(&t_buf, 0x00, sizeof(t_buf));
			sprintf(t_buf, "%s %s%s %s%d %s"
				, "l3 l3table add"
				, "IP=", ipaddr
				, "intf=", l3_intf_id
				, "hit=true port=ge10");*/
				
			memset(&t_buf, 0x00, sizeof(t_buf));
			sprintf(t_buf, "%s %s%s %s%d %s"
				, "l3 l3table add"
				, "IP=", ipaddr
				, "intf=", l3_intf_id
				, "hit=true port=ge10");
			//sh_process_command(0, "l3 l3table add IP=10.10.10.115 intf=1 mac=00:00:00:01:00:01 hit=true port=ge10");
			sh_process_command(0, t_buf);
			PRINT_LOG(PRINT_VAL, "t_buf=%s", t_buf);
			
			memset(&t_buf, 0x00, sizeof(t_buf));
			sprintf(t_buf, "%s %s%d.%d.%d.%d %s%d.%d.%d.%d %s%d %s"
				, "l3 defip add"
				, "IP=", gw_a, gw_b, gw_c, 0
				, "Mask=", 255, 255, 255, 0
				, "intf=", l3_intf_id
				, "port=ge10 hit=true");
			//sh_process_command(0, "l3 defip add IP=10.10.10.0 Mask=255.255.255.0 mac=00:00:00:01:00:01 intf=1 port=ge10 hit=true");
			sh_process_command(0, t_buf);
			PRINT_LOG(PRINT_VAL, "t_buf=%s", t_buf);
			
			g_l3_route_cfg[0].route_flag = 1;
			g_l3_route_cfg[0].l3_intf_id = g_l3_route_cfg[0].netif_id;
		}

	}


	}

	if(g_l3_route_cfg[1].netif_id > 0
		&& g_l3_route_cfg[1].route_flag == 0){
		
	memset(&intf_mac, 0x00, sizeof(bcm_mac_t));
	memcpy(&intf_mac, &g_l3_route_cfg[1].eth_addr, sizeof(bcm_mac_t));
	if(intf_mac[5] == 0xF3){
		PRINT_LOG(PRINT_VAL, "g_l3_route_cfg[1].route_flag=%d ", g_l3_route_cfg[1].route_flag);
		
		l3_intf_id = g_l3_route_cfg[1].netif_id;
		vid = g_l3_route_cfg[1].vlan;
		if(vid > 0 
			&& g_l3_route_cfg[1].vlan_flag == TRUE){
		
			memset(&t_buf, 0x00, sizeof(t_buf));
			sprintf(t_buf, "%s %s%d %s%d", "l3 intf add mac=EC:79:F2:FF:EE:F3", "vlan=", vid, "intf=", l3_intf_id);
			sh_process_command(0, t_buf);
			PRINT_LOG(PRINT_VAL, "t_buf=%s ", t_buf);
			
			memset(&t_buf, 0x00, sizeof(t_buf));//
			
			/*ipaddr,gw*/
			sprintf(t_buf, "%s %s%s %s%d %s"
				, "l3 l3table add"
				, "IP=", ipaddr
				, "intf=", l3_intf_id
				, "hit=true port=ge11");
			//sprintf(t_buf, "%s%d %s", "l3 l3table add IP=192.168.1.115 intf=", l3_intf_id, "hit=true port=ge11");
			//sh_process_command(0, "l3 l3table add IP=10.10.10.115 intf=1 mac=00:00:00:01:00:03 hit=true port=ge11");
			sh_process_command(0, t_buf);
			PRINT_LOG(PRINT_VAL, "t_buf=%s ", t_buf);

			memset(&t_buf, 0x00, sizeof(t_buf));
			sprintf(t_buf, "%s %s%d.%d.%d.%d %s%d.%d.%d.%d %s%d %s"
				, "l3 defip add"
				, "IP=", gw_a, gw_b, gw_c, 0
				, "Mask=", 255, 255, 255, 0
				, "intf=", l3_intf_id
				, "port=ge11 hit=true");
			//sprintf(t_buf, "%s%d %s", "l3 defip add IP=192.168.1.0 Mask=255.255.255.0 intf=", l3_intf_id, "port=ge11 hit=true");
			//sh_process_command(0, "l3 defip add IP=10.10.10.0 Mask=255.255.255.0 mac=00:00:00:01:00:03 intf=1 port=ge10 hit=true");
			sh_process_command(0, t_buf);
			PRINT_LOG(PRINT_VAL, "t_buf=%s ", t_buf);

			g_l3_route_cfg[1].route_flag = 1;
			g_l3_route_cfg[1].l3_intf_id = g_l3_route_cfg[1].netif_id;
		}

	}
	}

	if(g_l3_route_cfg[2].netif_id > 0
		&& g_l3_route_cfg[2].route_flag == 0){
		PRINT_LOG(PRINT_VAL, "g_l3_route_cfg[2].route_flag=%d ", g_l3_route_cfg[2].route_flag);
		memset(&intf_mac, 0x00, sizeof(bcm_mac_t));
		memcpy(&intf_mac, &g_l3_route_cfg[2].eth_addr, sizeof(bcm_mac_t));
		if(intf_mac[5] == 0xF4){
			PRINT_LOG(PRINT_VAL, "intf_mac[5]=0x%x ", intf_mac[5]);
			l3_intf_id = g_l3_route_cfg[2].netif_id;
			vid = g_l3_route_cfg[2].vlan;
			if(vid > 0 
				&& g_l3_route_cfg[2].vlan_flag == TRUE){
				
				memset(&t_buf, 0x00, sizeof(t_buf));
				sprintf(t_buf, "%s %s%d %s%d", "l3 intf add mac=EC:79:F2:FF:EE:F4", "vlan=", vid, "intf=", l3_intf_id);
				sh_process_command(0, t_buf);
				PRINT_LOG(PRINT_VAL, "t_buf=%s ", t_buf);
				
				memset(&t_buf, 0x00, sizeof(t_buf));					
				/*ipaddr,gw*/
				sprintf(t_buf, "%s %s%s %s%d %s"
					, "l3 l3table add"
					, "IP=", ipaddr
					, "intf=", l3_intf_id
					, "hit=true port=ge12");
				//sprintf(t_buf, "%s%d %s", "l3 l3table add IP=192.168.1.115 intf=", l3_intf_id, "hit=true port=ge12");
				//sh_process_command(0, "l3 l3table add IP=1192.168.1.115 intf=1 mac=00:00:00:01:00:03 hit=true port=ge12");
				sh_process_command(0, t_buf);
				PRINT_LOG(PRINT_VAL, "t_buf=%s ", t_buf);

				memset(&t_buf, 0x00, sizeof(t_buf));
				sprintf(t_buf, "%s %s%d.%d.%d.%d %s%d.%d.%d.%d %s%d %s"
					, "l3 defip add"
					, "IP=", gw_a, gw_b, gw_c, 0
					, "Mask=", 255, 255, 255, 0
					, "intf=", l3_intf_id
					, "port=ge12 hit=true");
				//sprintf(t_buf, "%s%d %s", "l3 defip add IP=192.168.1.0 Mask=255.255.255.0 intf=", l3_intf_id, "port=ge12 hit=true");
				//sh_process_command(0, "l3 defip add IP=192.168.1.0 Mask=255.255.255.0 mac=00:00:00:01:00:03 intf=1 port=ge10 hit=true");
				sh_process_command(0, t_buf);
				PRINT_LOG(PRINT_VAL, "t_buf=%s ", t_buf);

				g_l3_route_cfg[2].route_flag = 1;
				g_l3_route_cfg[2].l3_intf_id = g_l3_route_cfg[2].netif_id;
			}

		}
	}

	if(g_l3_route_cfg[3].netif_id > 0
		&& g_l3_route_cfg[3].route_flag == 0){

		memset(&intf_mac, 0x00, sizeof(bcm_mac_t));
		memcpy(&intf_mac, &g_l3_route_cfg[3].eth_addr, sizeof(bcm_mac_t));
		if(intf_mac[5] == 0xF5){
			PRINT_LOG(PRINT_VAL, "g_l3_route_cfg[2].route_flag=%d ", g_l3_route_cfg[3].route_flag);
			
			l3_intf_id = g_l3_route_cfg[3].netif_id;
			vid = g_l3_route_cfg[3].vlan;
			if(vid > 0 
				&& g_l3_route_cfg[3].vlan_flag == TRUE){
				
				memset(&t_buf, 0x00, sizeof(t_buf));
				sprintf(t_buf, "%s %s%d %s%d", "l3 intf add mac=EC:79:F2:FF:EE:F5", "vlan=", vid, "intf=", l3_intf_id);
				sh_process_command(0, t_buf);
				PRINT_LOG(PRINT_VAL, "t_buf=%s ", t_buf);
				
				memset(&t_buf, 0x00, sizeof(t_buf));
				/*ipaddr,gw*/
				sprintf(t_buf, "%s %s%s %s%d %s"
					, "l3 l3table add"
					, "IP=", ipaddr
					, "intf=", l3_intf_id
					, "hit=true port=ge13");
				//sprintf(t_buf, "%s%d %s", "l3 l3table add IP=192.168.1.5 intf=", l3_intf_id, "hit=true port=ge13");
				//sh_process_command(0, "l3 l3table add IP=10.10.10.5 intf=1 mac=00:00:00:01:00:03 hit=true port=ge10");
				sh_process_command(0, t_buf);
				PRINT_LOG(PRINT_VAL, "t_buf=%s ", t_buf);

				memset(&t_buf, 0x00, sizeof(t_buf));					
				sprintf(t_buf, "%s %s%d.%d.%d.%d %s%d.%d.%d.%d %s%d %s"
					, "l3 defip add"
					, "IP=", gw_a, gw_b, gw_c, 0
					, "Mask=", 255, 255, 255, 0
					, "intf=", l3_intf_id
					, "port=ge13 hit=true");		
				//sprintf(t_buf, "%s%d %s", "l3 defip add IP=192.168.1.0 Mask=255.255.255.0 intf=", l3_intf_id, "port=ge13 hit=true");
				//sh_process_command(0, "l3 defip add IP=10.10.10.0 Mask=255.255.255.0 mac=00:00:00:01:00:03 intf=1 port=ge10 hit=true");
				
				sh_process_command(0, t_buf);
				PRINT_LOG(PRINT_VAL, "t_buf=%s ", t_buf);

				
				g_l3_route_cfg[3].route_flag = 1;
				g_l3_route_cfg[3].l3_intf_id = g_l3_route_cfg[3].netif_id;

			}


		}

#endif
		
	//sh_process_command(0, "l3 intf add mac=EC:79:F2:FF:EE:F2 vlan=100 intf=1");
	//sh_process_command(0, "l3 l3table add IP=10.10.10.5 intf=1 mac=00:00:00:01:00:03 hit=true port=ge10");	
	//sh_process_command(0, "l3 defip add IP=10.10.10.0 Mask=255.255.255.0 mac=00:00:00:01:00:03 intf=4 port=ge10 hit=true");

	/*save cfguration for l3 route
	mi = 0;
	mx = 10;
	Foreach(v, mi, mx)
	{
		if(g_l3_rule[v].ge_port
			&& g_l3_rule[v].l3_intf_id
			&& g_l3_rule[v].egr_entry_id){
			
			g_l3_rule[v].dst_ipaddr	= ipaddress;
			g_l3_rule[v].netmask 		= netmask;
			g_l3_rule[v].gw_addr 		= gw_addr;

		}

	}*/

//	sw_l3_route_cfg_show();
//	sw_l3_route_rule_show();

	return rv;
}


int sw_l3_route_virtual_interface_all_del()
{
	int rv = 0;
	uint unit = 0;
	int portid = 0;
	Foreach(portid, 0, 4)
	{

	
	}




	return rv;

}

int sw_l3_route_rule_all_del()
{
	int rv = 0;
	uint unit = 0;
	int l3_rule_idx = 0;
	unsigned char cmd_str[64] 	= {0};
	unsigned char ip_str[64] 		= {0};
	unsigned char mask_str[64] 	= {0};	
	unsigned char gw_str[64] 		= {0};
	int intf_id = 0;
	int entry_id = 0;
	
	/*
	**l3 intf destroy intf=id
	**l3 defip destroy ip=A.B.C.D mask=A.B.C.D
	**l3 egress delete entry_id
	*/
	Foreach(l3_rule_idx, 0, l3_RULE_MAX)
	{
		if(g_l3_rule[l3_rule_idx].egr_entry_id != 0
			&& (g_l3_rule[l3_rule_idx].ge_port == 1
					|| g_l3_rule[l3_rule_idx].ge_port == 2
					|| g_l3_rule[l3_rule_idx].ge_port == 3
					|| g_l3_rule[l3_rule_idx].ge_port == 4)){

			sprintf(ip_str, "%d.%d.%d.%d"
				, g_l3_rule[l3_rule_idx].dst_ipaddr>>24&0xff
				, g_l3_rule[l3_rule_idx].dst_ipaddr>>16&0xff
				, g_l3_rule[l3_rule_idx].dst_ipaddr>>8&0xff
				, g_l3_rule[l3_rule_idx].dst_ipaddr>>0&0xff);
				
			sprintf(mask_str, "%d.%d.%d.%d"
				, g_l3_rule[l3_rule_idx].netmask>>24&0xff
				, g_l3_rule[l3_rule_idx].netmask>>16&0xff
				, g_l3_rule[l3_rule_idx].netmask>>8&0xff
				, g_l3_rule[l3_rule_idx].netmask>>0&0xff);
				
			/*l3 defip destroy*/
			sprintf(cmd_str, "%s %s%s %s%s"
					, "l3 defip destroy"
					, "ip=", ip_str
					, "mask=", mask_str);
			PRINT_LOG(PRINT_VAL, "cmd_str=%s", cmd_str);
			sh_process_command(unit, cmd_str);
			intf_id = g_l3_rule[l3_rule_idx].l3_intf_id;
			if(intf_id == FALSE)
				return SW_L3_ROUTE_RULE_INTF_ID_NOT_EXIST;

			/*l3 intf destroy*/
			memset(&cmd_str, 0x00, sizeof(cmd_str));
			sprintf(cmd_str, "%s %s%d"
					, "l3 intf destroy"
					, "intf=", intf_id);
			PRINT_LOG(PRINT_VAL, "cmd_str=%s", cmd_str);
			sh_process_command(unit, cmd_str);
			entry_id = g_l3_rule[l3_rule_idx].egr_entry_id;
			if(entry_id == FALSE)
				return SW_L3_ROUTE_RULE_ENTRY_ID_NOT_EXIST;
				
			/*l3 egress destroy*/
			memset(&cmd_str, 0x00, sizeof(cmd_str));
			sprintf(cmd_str, "%s %d"
					, "l3 egress delete"
					, entry_id);
			sh_process_command(unit, cmd_str);
			PRINT_LOG(PRINT_VAL, "cmd_str=%s", cmd_str);

			memset(&g_l3_rule[l3_rule_idx], 0x00, sizeof(g_l3_rule));
		}
	
	}


	return rv;

}


int sw_l3_route_cfg_all_del(char *ipaddr, char *netmask, char* gw)
{
	int rv = 0;
	uint unit = 0;
	int i;
	bcm_vlan_t 	vid = 0;
	u8_t t_buf[256];
	u8_t *s_buf = NULL;
	
  char ip_addr[18] = {0};
  char net_mask[18] = {0};
  
	int l3_intf_id = 0;
	
	int netif_id = 0;
	int filter_id = 0;
	bcm_knet_netif_t netif;
	bcm_knet_filter_t filter;
#if 0
	for(i = 0; i < 4;i++)
	{
		//bcm_knet_netif_t_init(&netif);
		//bcm_knet_filter_t_init(&filter);
		
		if(g_l3_route_cfg[i].route_flag
			&& g_l3_route_cfg[i].vlan_flag
			&& g_l3_route_cfg[i].vlan
			&& g_l3_route_cfg[i].l3_intf_id){

				//sscanf(gw, "%d.%d.%d.%d", &gw_a, &gw_b, &gw_c, &gw_d);
				vid = g_l3_route_cfg[i].vlan;
				l3_intf_id = g_l3_route_cfg[i].l3_intf_id;
				
				/*l3 intf destroy intf=1*/
				memset(&t_buf, 0x00, sizeof(t_buf));
				sprintf(t_buf, "%s%d", "l3 intf destroy intf=", l3_intf_id);
				//sprintf(t_buf, "%s %s%d %s%d", "l3 intf add mac=EC:79:F2:FF:EE:F2", "vlan=", vid, "intf=", l3_intf_id);
				PRINT_LOG(PRINT_VAL, "t_buf=%s", t_buf);
				sh_process_command(0, t_buf);

				#if 0
				/*l3 intf destroy intf=1*/
				sprintf(t_buf, "%s%d", "l3 intf destroy intf=", l3_intf_id);
				//sprintf(t_buf, "%s %s%d %s%d", "l3 intf add mac=EC:79:F2:FF:EE:F2", "vlan=", vid, "intf=", l3_intf_id);
				sh_process_command(0, t_buf);
				PRINT_LOG(PRINT_VAL, "t_buf=%s", t_buf);
				#endif

		
				memset(ip_addr, 0x00, sizeof(ip_addr));
				sprintf(ip_addr, "%d.%d.%d.%d"
						, g_l3_route_cfg[i].dst_ipaddr>>24	& 0xff
						, g_l3_route_cfg[i].dst_ipaddr>>16	& 0xff
						, g_l3_route_cfg[i].dst_ipaddr>>8 	& 0xff
						, g_l3_route_cfg[i].dst_ipaddr>>0 & 0xff);
				PRINT_LOG(PRINT_VAL, "ip_addr=%s", ip_addr);
				#if 0
				memset(&t_buf, 0x00, sizeof(t_buf));
				sprintf(t_buf, "%s%s", "l3 l3table destroy IP=", ip_addr);
				/*l3 l3table destroy ip=192.168.1.115*/
				//sh_process_command(0, "l3 l3table add IP=10.10.10.115 intf=1 mac=00:00:00:01:00:01 hit=true port=ge10");
				sh_process_command(0, t_buf);
				PRINT_LOG(PRINT_VAL, "t_buf=%s", t_buf);
				#endif
				
				memset(net_mask, 0x00, sizeof(net_mask));
				sprintf(net_mask, "%d.%d.%d.%d"
					, g_l3_route_cfg[i].netmask>>24 & 0xff
					, g_l3_route_cfg[i].netmask>>16 & 0xff
					, g_l3_route_cfg[i].netmask>>8	& 0xff
					, g_l3_route_cfg[i].netmask>>0 & 0xff);
				memset(&t_buf, 0x00, sizeof(t_buf));
				sprintf(t_buf, "%s %s%s %s%s"
					, "l3 defip destroy"
					, "IP=", ip_addr
					, "Mask=", net_mask);

				/*l3 defip destroy ip=192.168.1.0 mask=255.255.255.0*/
				//sh_process_command(0, "l3 defip add IP=10.10.10.0 Mask=255.255.255.0 mac=00:00:00:01:00:01 intf=1 port=ge10 hit=true");
				PRINT_LOG(PRINT_VAL, "t_buf=%s", t_buf);
				sh_process_command(0, t_buf);
				
				/*l3 egress delete <entry|100002>*/
				memset(&t_buf, 0x00, sizeof(t_buf));
				sprintf(t_buf, "%s %d", "l3 egress delete", g_l3_route_cfg[i].egr_entry_id);
				//sprintf(t_buf, "%s %s%d %s%d", "l3 intf add mac=EC:79:F2:FF:EE:F2", "vlan=", vid, "intf=", l3_intf_id);
				PRINT_LOG(PRINT_VAL, "t_buf=%s", t_buf);
				sh_process_command(0, t_buf);

				g_l3_route_cfg[i].egr_entry_id = 0;
				g_l3_route_cfg[i].route_flag = 0;
				g_l3_route_cfg[i].l3_intf_id = 0;
				

			}

	}


#else
	sw_l3_route_rule_all_del();
#endif
	return rv;
}

ipc_t sw_l3_route_cmd(int resp_mod, int cmd, char *data, int len)
{
	ipc_t rc = IPC_OK;
	sw_l3_route_msg_t *vt = NULL;
	int shmid = 0;
	sw_l3_route_msg_t *msg = NULL;

	msg = (sw_l3_route_msg_t *)data;

	/*check data length*/
	if(len != sizeof(sw_l3_route_msg_t)){
		print_err(" unknown length, %d\n", len);
		return IPC_ERR_LEN;
	}
	
	switch(msg->action){		
		case CMD_SWITCH_L3_ROUTE_SET:
			rc = sw_l3_route_cfg_set(msg->ip_addr, msg->net_mask, msg->gw_addr);
			break;
		case CMD_SWITCH_L3_ROUTE_ALL_DEL:
			rc = sw_l3_route_cfg_all_del(msg->ip_addr, msg->net_mask, msg->gw_addr);
			break;
		case CMD_SWITCH_L3_ROUTE_ALL_SHOW:
			vt = (sw_l3_route_rule_t *)get_share_memory(&shmid, (key_t)KEY_GET_L3_ROUTE_STATIC_ALL, l3_RULE_MAX*sizeof(sw_l3_route_rule_t));
			memcpy(vt, g_l3_rule, l3_RULE_MAX*sizeof(sw_l3_route_rule_t));
			share_memory_remove(vt);
			ipc_ack(resp_mod, cmd, (u8_t *)g_l3_rule, sizeof(sw_l3_route_rule_t), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		default:
			print_debug(" unknown command, %d\n", msg->action);
			break;
	}

	return rc;
}
#else
///////////////////////////////////////////////////////////////////////////////////
//added by mandy @20190505

sw_staticRouteCfg_table_t g_staticRouteCfgTable = {0};

sw_arpTable_table_t g_arpTableTable = {0};

sw_staticRouteV6Cfg_table_t g_staticRouteV6CfgTable = {0};
sw_neighborSolicitation_table_t g_neighborSolicitationTable = {0};


///////////////////////////////////////////
//core api

//////////////////////////////////////////
//arpTable

sw_arpTable_table_t *ts_sw_core_get_arpTableTable(void)
{
    return &g_arpTableTable;
}

sw_arpTable_entry_t *ts_allocateArpTableEntry(void)
{
    UINT16 index;

    for(index = 0; index < TS_ARP_TABLE_MAX_NUM; index++){
        if(TRUE != g_arpTableTable.entry[index].valid){
            return &g_arpTableTable.entry[index];
        }
    }

    print_err("==>[Error] no resource");
    return NULL;
}

void ts_linkArpTableEntry(sw_arpTable_entry_t *arpTableEntry)
{
    arpTableEntry->valid = TRUE;
    g_arpTableTable.num++;

}

void ts_clearArpTableEntry(sw_arpTable_entry_t *arpTableEntry)
{
    memset(arpTableEntry, 0x00, sizeof(sw_arpTable_entry_t));
}

void ts_deleteArpTableEntry(sw_arpTable_entry_t *arpTableEntry)
{
    if(FALSE == arpTableEntry->valid)
        return;
    
    ts_clearArpTableEntry(arpTableEntry);
    if(g_arpTableTable.num > 0)
        g_arpTableTable.num--;

}

void ts_deleteArpTableEntryList(void)
{
    memset(&g_arpTableTable, 0x00, sizeof(sw_arpTable_table_t));
}

sw_arpTable_entry_t *ts_searchArpTableEntry_by_ip_ifvlan(UINT32 ip, UINT32 if_vlan)
{
    UINT16 index, num = 0;

    for(index = 0, num = 0; index < TS_ARP_TABLE_MAX_NUM; index++){
        if(num >= g_arpTableTable.num)
            return NULL;
        if(TRUE != g_arpTableTable.entry[index].valid)
            continue;

        if(g_arpTableTable.entry[index].ip == ip && g_arpTableTable.entry[index].if_vlan == if_vlan){
            return &g_arpTableTable.entry[index];
        }
        num++;
    }

    return NULL;
}

void ts_arpTable_aging(void)
{
    sw_arpTable_entry_t *arpTableEntry;
    UINT16 index, num = 0, total_num;

    total_num = g_arpTableTable.num;

    for(index = 0, num = 0; index < TS_ARP_TABLE_MAX_NUM; index++){
        if(num >= total_num)
            break;
        arpTableEntry = &g_arpTableTable.entry[index];
        if(TRUE != arpTableEntry->valid)
            continue;
        if(arpTableEntry->time > 0)
            arpTableEntry->time--;
        else
            ts_deleteArpTableEntry(arpTableEntry);
        
        num++;
    }

}

///////////////////////////////////////////////////

#define TS_HW_ADDR_LEN  6
#define TS_ARP_OP_REQUEST   1
#define TS_ARP_OP_REPLY     2


#pragma pack(1)
typedef struct {
    UINT8   Dest_mac[TS_HW_ADDR_LEN];
    UINT8   Src_mac[TS_HW_ADDR_LEN];
    UINT16  Type;
    UINT16  Hw_type;
    UINT16  Protocol_type;
    UINT8   Hw_size;
    UINT8   Protocol_size;
    UINT16  Opcode;
    UINT8   Sender_mac[TS_HW_ADDR_LEN];
    UINT32  Sender_ip;
    UINT8   Target_mac[TS_HW_ADDR_LEN];
    UINT32  Target_ip;
    UINT8   Padding[18];
}TS_ARP_PACKET_T;
#pragma pack(0)


void ts_arp_packet_fill(TS_ARP_PACKET_T *arp_packet, UINT8 *src_mac, UINT32 src_ip, UINT8 *target_mac, UINT32 target_ip, UINT16 Opcode)
{
    memcpy(arp_packet->Dest_mac, target_mac, TS_HW_ADDR_LEN);
    memcpy(arp_packet->Src_mac, src_mac, TS_HW_ADDR_LEN);
    arp_packet->Type = htons(0x0806);
    arp_packet->Hw_type = htons(0x0001);
    arp_packet->Protocol_type = htons(0x0800);
    arp_packet->Hw_size = 6;
    arp_packet->Protocol_size = 4;
    arp_packet->Opcode = htons(Opcode);
    memcpy(arp_packet->Sender_mac, src_mac, TS_HW_ADDR_LEN);
    arp_packet->Sender_ip = htonl(src_ip);
    memcpy(arp_packet->Target_mac, target_mac, TS_HW_ADDR_LEN);
    arp_packet->Target_ip = htonl(target_ip);
    memset(arp_packet->Padding, 0x00, 18);

}

int ts_sw_arp_get_mac(UINT16 if_vlan, UINT32 target_ip, UINT8 *out_target_mac)
{
    int rv = 0;
    char ifname[20];
    TS_ARP_PACKET_T snd_arp_packet = {0};
    TS_ARP_PACKET_T rcv_arp_packet = {0};
    const UINT8 bc_mac[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
    sw_inbandCfg_entry_t *inbandCfgEntry;
    UINT8 src_mac[6] = {0};
    UINT32 src_ip = 0;
    int arp_sock;
    struct sockaddr_ll sdev;
    struct ifreq    ifr;
    int errCode = 0;
    struct timeval tv;

    inbandCfgEntry = ts_searchInbandCfgEntry_by_vid(if_vlan);
    if(!inbandCfgEntry)
        return -1;
    memcpy(src_mac, inbandCfgEntry->mac, 6);
    src_ip = inbandCfgEntry->ip;

    //printf("==> if_vlan = %d, target_ip = 0x%08x, sizeof(TS_ARP_PACKET_T) = %d\r\n", if_vlan, target_ip, sizeof(TS_ARP_PACKET_T));
    
    ts_arp_packet_fill(&snd_arp_packet, src_mac, src_ip, bc_mac, target_ip, TS_ARP_OP_REQUEST);
    
    //debug_print_array((UINT8 *)&snd_arp_packet, sizeof(TS_ARP_PACKET_T));

    arp_sock = socket(PF_PACKET, SOCK_RAW, htons(ETH_P_ARP));
    if(arp_sock < 0){
        print_err("==>[Error] socket fail, arp_sock = %d!", arp_sock);
        return -2;
    }

    memset(ifname, 0x00, sizeof(ifname));
    sprintf(ifname, "%s.%d", TS_INBAND_IFNAME, if_vlan);

    strncpy(ifr.ifr_name, ifname, IFNAMSIZ);

    rv = ioctl(arp_sock, SIOCGIFINDEX, &ifr);
    if(rv != 0){
        print_err("==>[Error] ioctl SIOCGIFINDEX fail, rv = %d!", rv);
        errCode = -3;
        goto SOCK_EXIT;
    }

    memset(&sdev, 0, sizeof(sdev));
    sdev.sll_family = PF_PACKET;
    sdev.sll_ifindex    = ifr.ifr_ifindex;
    sdev.sll_protocol   = htons(ETH_P_ARP);
    rv = bind(arp_sock, (struct sockaddr *)&sdev, sizeof(sdev));
    if(rv < 0){
        print_err("==>[Error] bind fail, rv = %d!", rv);
        errCode = -4;
        goto SOCK_EXIT;
    }

    tv.tv_sec  = ARP_PKT_TIME_SEC;  
    tv.tv_usec = ARP_PKT_TIME_USEC;
    rv = setsockopt(arp_sock, SOL_SOCKET, SO_SNDTIMEO, (char*)&tv, sizeof(tv));
    if(rv){
        print_err("==>[Error] setsockopt SO_SNDTIMEO fail, rv = %d!", rv);
        errCode = -5;
        goto SOCK_EXIT;
    }

    if(sendto(arp_sock, &snd_arp_packet, sizeof(TS_ARP_PACKET_T), 0, 0, 0) < 0)
    {
        print_err("==>[Error] sendto fail!");
        errCode = -6;
        goto SOCK_EXIT;
    }

    rv = setsockopt(arp_sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    if(rv){
        print_err("==>[Error] setsockopt SO_RCVTIMEO fail, rv = %d!", rv);
        errCode = -7;
        goto SOCK_EXIT;
    }

    while(1){
        memset(&rcv_arp_packet, 0x00, sizeof(TS_ARP_PACKET_T));
        rv = recvfrom(arp_sock, &rcv_arp_packet, sizeof(TS_ARP_PACKET_T), 0, 0, 0);
        if(rv < 0){
            print_debug("==> recvfrom fail, rv = %d!", rv);
            errCode = -8;
            goto SOCK_EXIT;
        }
        #if 0
        printf("*****************************************************\r\n");
        printf("Rcv arp packet: len = %d\r\n", rv);
        debug_print_array((UINT8 *)&rcv_arp_packet, rv);
        printf("******\r\n");
        printf("Opcode: %d\r\n", ntohs(rcv_arp_packet.Opcode));
        printf("Sender_ip: 0x%08x\r\n", ntohl(rcv_arp_packet.Sender_ip));
        printf("Sender_mac: %02x:%02x:%02x:%02x:%02x:%02x\r\n"
                                , rcv_arp_packet.Sender_mac[0], rcv_arp_packet.Sender_mac[1]
                                , rcv_arp_packet.Sender_mac[2], rcv_arp_packet.Sender_mac[3]
                                , rcv_arp_packet.Sender_mac[4], rcv_arp_packet.Sender_mac[5]);

        printf("Target_ip: 0x%08x\r\n", ntohl(rcv_arp_packet.Target_ip));
        printf("Target_mac: %02x:%02x:%02x:%02x:%02x:%02x\r\n"
                                , rcv_arp_packet.Target_mac[0], rcv_arp_packet.Target_mac[1]
                                , rcv_arp_packet.Target_mac[2], rcv_arp_packet.Target_mac[3]
                                , rcv_arp_packet.Target_mac[4], rcv_arp_packet.Target_mac[5]);

        printf("*****************************************************\r\n");
        #endif
        if(ntohl(rcv_arp_packet.Sender_ip) == target_ip && ntohl(rcv_arp_packet.Target_ip) == src_ip && TS_ARP_OP_REPLY == ntohs(rcv_arp_packet.Opcode)){
            #if 0
            printf("==> found, target_ip = 0x%08x, Sender_mac = %02x:%02x:%02x:%02x:%02x:%02x\r\n", target_ip
                                    , rcv_arp_packet.Sender_mac[0], rcv_arp_packet.Sender_mac[1]
                                    , rcv_arp_packet.Sender_mac[2], rcv_arp_packet.Sender_mac[3]
                                    , rcv_arp_packet.Sender_mac[4], rcv_arp_packet.Sender_mac[5]);
            #endif
            
            memcpy(out_target_mac, rcv_arp_packet.Sender_mac, TS_HW_ADDR_LEN);
            break;
        }
    }

    SOCK_EXIT:
    close(arp_sock);
    
    return errCode;
}

int ts_sw_get_phyPortId_by_mac_vlan(UINT8 *mac, UINT16 vlan, UINT8 *out_phyPortId)
{
    int rv = 0;
    bcm_l2_addr_t l2addr = {0};
    
    rv = bcm_l2_addr_get(0, mac, vlan, &l2addr);
    if(rv != 0){
        print_debug("==> mac = %02x:%02x:%02x:%02x:%02x:%02x, vlan = %d, not exist!"
                            , mac[0], mac[1], mac[2], mac[3], mac[4], mac[5], vlan);
        return rv;
    }
    
    //printf("==> l2addr.mac = %02x:%02x:%02x:%02x:%02x:%02x, vid = %d, port = %d\r\n", l2addr.mac[0], l2addr.mac[1], l2addr.mac[2]
    //             , l2addr.mac[3], l2addr.mac[4], l2addr.mac[5], l2addr.vid, l2addr.port);
    
    *out_phyPortId = l2addr.port;
    
    return 0;
}

//l3 egress add mac=ac:e2:d3:63:95:a4 intf=1 port=ge10 mod=0
int sw_ip_static_route_l3_egress_add(UINT8 *nextHop_mac, int intf, UINT8 phy_portId, int *out_object_id)
{
    int rv = 0;
    bcm_l3_egress_t   egress_object;
    UINT32 flags = 0;
    int object_id = -1;

    bcm_l3_egress_t_init(&egress_object);

    egress_object.intf   = intf;
    memcpy(egress_object.mac_addr, nextHop_mac, 6);
    egress_object.port = phy_portId;

    rv = bcm_l3_egress_create(0, flags, &egress_object, &object_id);
    if(rv != 0){
        print_err("==>[Error] l3_egress_create fail, rv = %d!", rv);
        return rv;
    }
    *out_object_id = object_id;
	//print_err("intf=%d,mac=%02X:%02X:%02X:%02X:%02X:%02X,port=%d,eid=%d",intf,
	//	nextHop_mac[0],nextHop_mac[1],nextHop_mac[2],nextHop_mac[3],nextHop_mac[4],nextHop_mac[5],phy_portId,object_id);
		
    return 0;
}

//l3 egress delete 100002 
int sw_ip_static_route_l3_egress_del(int object_id)
{
    int rv = 0;

    rv = bcm_l3_egress_destroy(0, object_id);
    if(rv != 0){
        print_err("==>[Error] l3_egress_destroy fail, rv = %d!", rv);
        return rv;
    }

    return 0;
}

//l3 defip add IP=10.0.0.0 Mask=255.255.255.0 intf=100002 hit=true
int sw_ip_static_route_l3_egress_route_add(UINT32 destIp, UINT32 mask, int object_id)
{
    int rv = 0;
    bcm_l3_route_t  route_info;

    bcm_l3_route_t_init(&route_info);

    route_info.l3a_subnet  = destIp;
    route_info.l3a_ip_mask = mask;
    route_info.l3a_intf = object_id;
    route_info.l3a_flags |= BCM_L3_HIT;

    rv = bcm_l3_route_add(0, &route_info);
    if(rv != 0){
        print_err("==>[Error] l3_route_add fail, rv = %d!", rv);
        return rv;
    }
	//print_err("destip=0x%X,mask=0x%X,object_id=%d", destIp, mask, object_id);
	//test for ipv6
#if 0
	if(destIp == 0xA0A0A00){
		bcm_l3_route_t_init(&route_info);

		UINT8 tempip[16] = {0x20, 0x19, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
		UINT8 tempmask[16]={0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
		memcpy(route_info.l3a_ip6_net, tempip, 16);
		memcpy(route_info.l3a_ip6_mask, tempmask, 16);
	    route_info.l3a_intf = object_id;
	    route_info.l3a_flags |= BCM_L3_HIT;		
		route_info.l3a_flags |= BCM_L3_IP6;

	    rv = bcm_l3_route_add(0, &route_info);
	    if(rv != 0){
	        print_err("==>[Error] l3_route_add fail, rv = %d!", rv);
	        return rv;
	    }
		print_err("add ipv6 route,object_id=%d", object_id);
	}
	if(destIp == 0x14141400){
		bcm_l3_route_t_init(&route_info);

		UINT8 tempip[16] = {0x20, 0x19, 0x00, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
		UINT8 tempmask[16]={0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
		memcpy(route_info.l3a_ip6_net, tempip, 16);
		memcpy(route_info.l3a_ip6_mask, tempmask, 16);
	    route_info.l3a_intf = object_id;
	    route_info.l3a_flags |= BCM_L3_HIT;		
		route_info.l3a_flags |= BCM_L3_IP6;

	    rv = bcm_l3_route_add(0, &route_info);
	    if(rv != 0){
	        print_err("==>[Error] l3_route_add fail, rv = %d!", rv);
	        return rv;
	    }
		print_err("add ipv6 route,object_id=%d", object_id);
	}
#endif
    return 0;
}

//route add -net 12.12.12.0 netmask 255.255.255.0 gw 11.11.11.180
int sw_ip_static_route_ps_route_add(UINT32 destIp, UINT32 mask, UINT32 nextHop)
{
    UINT8 buf[100];
    UINT8 buf_1[100];
    UINT32 temp;
    struct in_addr subnet, netmask, gw;

    temp = (destIp & mask);
    subnet.s_addr = htonl(temp);
    netmask.s_addr = htonl(mask);
    gw.s_addr = htonl(nextHop);
    
    memset(buf, 0x00, sizeof(buf));
    memset(buf_1, 0x00, sizeof(buf_1));
    sprintf(buf_1, "route add -net %s ", inet_ntoa(subnet));
    sprintf(buf, "%s netmask %s ", buf_1, inet_ntoa(netmask));
    memset(buf_1, 0x00, sizeof(buf_1));
    sprintf(buf_1, "%s gw %s", buf, inet_ntoa(gw));

    //print_warn("==> buf = %s", buf);
    
    system(buf_1);
    
}

//route del -net 12.12.12.0 netmask 255.255.255.0
int sw_ip_static_route_ps_route_del(UINT32 destIp, UINT32 mask)
{
    UINT8 buf[100];
    UINT8 buf_1[100];
    UINT32 temp;
    struct in_addr subnet, netmask;

    temp = (destIp & mask);
    subnet.s_addr = htonl(temp);
    netmask.s_addr = htonl(mask);
    
    memset(buf, 0x00, sizeof(buf));
    memset(buf_1, 0x00, sizeof(buf_1));
    sprintf(buf_1, "route del -net %s ", inet_ntoa(subnet));
    sprintf(buf, "%s netmask %s", buf_1, inet_ntoa(netmask));

    //print_warn("==> buf = %s", buf);
    
    system(buf);
    
}

//l3 defip add IP=10.0.0.0 Mask=255.255.255.0 mac=ac:e2:d3:63:95:a4 intf=1 port=ge10 hit=true
int sw_ip_static_route_l3_route_add(UINT32 destIp, UINT32 mask, UINT32 nextHop_ip, UINT8 *nextHop_mac, int intf, UINT8 phy_portId, UINT8 with_ps)
{

    #if 0   //when sc l3egressmode=0x0
    int rv = 0;
    bcm_l3_route_t  route_info;

    bcm_l3_route_t_init(&route_info);

    route_info.l3a_subnet  = destIp;
    route_info.l3a_ip_mask = mask;
    route_info.l3a_intf = intf;
    memcpy(route_info.l3a_nexthop_mac, nextHop_mac, sizeof(bcm_mac_t));
    route_info.l3a_port_tgid = phy_portId;
    route_info.l3a_flags |= BCM_L3_HIT;

    rv = bcm_l3_route_add(0, &route_info);
    if(rv != 0){
        print_err("==>[Error] l3_route_add fail, rv = %d!", rv);
        return rv;
    }
    #else   //when sc l3egressmode=0x1
    int rv = 0;
    int object_id = -1;

    rv = sw_ip_static_route_l3_egress_add(nextHop_mac, intf, phy_portId, &object_id);
    if(rv != 0){
        print_err("==>[Error] l3_egress_add fail, rv = %d!", rv);
        return rv;
    }
    //print_warn("==> destIp = 0x%08x, mask = 0x%08x, alloc object_id = %d", destIp, mask, object_id);
    
    rv = sw_ip_static_route_l3_egress_route_add(destIp, mask, object_id);
    if(rv != 0){
        print_err("==>[Error] l3_egress_route_add fail, rv = %d!", rv);
        return rv;
    }
    #endif

    if(with_ps != 0){
        if(NULL == ts_searchInbandCfgEntry_by_subnet_mask(destIp, mask))
            sw_ip_static_route_ps_route_add(destIp, mask, nextHop_ip);
    }

    return 0;
}

//l3 defip destroy IP=172.33.44.0 mask=255.255.255.0
int sw_ip_static_route_l3_route_del(UINT32 destIp, UINT32 mask)
{
    int rv = 0;
    bcm_l3_route_t  route_info;

    bcm_l3_route_t_init(&route_info);
    
    route_info.l3a_subnet = destIp;
    route_info.l3a_ip_mask = mask;

    rv = bcm_l3_route_delete(0, &route_info);
    if(rv != 0){
        print_err("==>[Error] l3_route_delete fail, rv = %d!", rv);
        return rv;
    }

    return 0;
}

int sw_ip_static_route_l3_route_get(UINT32 destIp, UINT32 mask, bcm_l3_route_t *out_route)
{
    int rv = 0;
    bcm_l3_route_t  info;
    
    bcm_l3_route_t_init(&info);

    info.l3a_subnet = destIp;
    info.l3a_ip_mask = mask;

    rv = bcm_l3_route_get(0, &info);
    if(rv != 0){
        //print_err("==>[Error] l3_route_get fail, l3a_subnet = 0x%08x, l3a_ip_mask = 0x%08x, rv = %d!", info.l3a_subnet, info.l3a_ip_mask, rv);
        return rv;
    }
    if(out_route)
        memcpy(out_route, &info, sizeof(bcm_l3_route_t));

    return 0;
}

int sw_ip_static_route_l3_route_del_2(UINT32 destIp, UINT32 mask, UINT8 with_ps)
{
    int rv = 0;
    bcm_l3_route_t route;

    rv = sw_ip_static_route_l3_route_get(destIp, mask, &route);
    if(0 == rv){
        rv = sw_ip_static_route_l3_route_del(destIp, mask);
        if(rv != 0){
            print_err("==>[Error] l3_route_del fail, rv = %d!", rv);
            return rv;
        }
        #if 1   //when sc l3egressmode=0x1
        //print_warn("==> destIp = 0x%08x, mask = 0x%08x, l3a_intf = %d", destIp, mask, route.l3a_intf);
        
        rv = sw_ip_static_route_l3_egress_del(route.l3a_intf);
        if(rv != 0){
            print_err("==>[Error] l3_egress_del fail, rv = %d!", rv);
            return rv;
        }
        #endif

        if(with_ps != 0){
            if(NULL == ts_searchInbandCfgEntry_by_subnet_mask(destIp, mask))
                sw_ip_static_route_ps_route_del(destIp, mask);
        }

    }

    return 0;
}

int sw_ip_static_route_l3_route_del_by_intf(int intf)
{
    int rv = 0;
    sw_staticRouteCfg_entry_t *staticRouteCfgEntry;
    UINT16 index, num = 0, total_num;

    total_num = g_staticRouteCfgTable.num;
    
    for(index = 0, num = 0; index < TS_STATIC_ROUTE_MAX_NUM; index++){
        if(num >= total_num)
            break;

        staticRouteCfgEntry = &g_staticRouteCfgTable.entry[index];
        if(TRUE != staticRouteCfgEntry->valid)
            continue;
        if(staticRouteCfgEntry->intf != intf)
            continue;
        
        rv = sw_ip_static_route_l3_route_del_2(staticRouteCfgEntry->destIp, staticRouteCfgEntry->mask, 1);
        if(rv != 0){
            print_err("==>[Error] l3_route_del_2 fail, destIp = 0x%08x, mask = 0x%08x, rv = %d!", staticRouteCfgEntry->destIp, staticRouteCfgEntry->mask, rv);
            return rv;
        }
        ts_deleteStaticRouteCfgEntry(staticRouteCfgEntry);

        num++;
    }

    return 0;
}

#if 0   //when sc l3egressmode=0x0
int ts_sw_update_hw_route_table(UINT32 destIp, UINT32 mask, UINT32 nextHop_ip, UINT8 *nextHop_mac, int intf, UINT8 phy_portId, UINT8 with_ps)
{
    int rv = 0;
    bcm_l3_route_t route;

    rv = sw_ip_static_route_l3_route_get(destIp, mask, &route);
    if(rv != 0){
        //print_warn("==> ****** l3_route not exist, rv = %d ******", rv);
        rv = sw_ip_static_route_l3_route_add(destIp, mask, nextHop_ip, nextHop_mac, intf, phy_portId, with_ps);
        if(rv != 0){
            print_err("==>[Error] l3_route_add fail, rv = %d!", rv);
            return rv;
        }
        return 0;
    }
    else{
        //print_warn("==> ****** l3_route exist ******");

        if(route.l3a_subnet == destIp && route.l3a_ip_mask == mask){
            if(memcmp(route.l3a_nexthop_mac, nextHop_mac, sizeof(bcm_mac_t)) \
                            || route.l3a_port_tgid != phy_portId \
                            || route.l3a_intf != intf){

                print_warn("==>[old] l3a_subnet = 0x%08x, l3a_ip_mask = 0x%08x, l3a_intf = %d, l3a_port_tgid = %d", route.l3a_subnet, route.l3a_ip_mask, route.l3a_intf, route.l3a_port_tgid);
                print_warn("==>[new] destIp = 0x%08x, mask = 0x%08x, intf = %d, phy_portId = %d", destIp, mask, intf, phy_portId);

                rv = sw_ip_static_route_l3_route_del_2(destIp, mask, with_ps);
                if(rv != 0){
                    print_err("==>[Error] l3_route_del fail, rv = %d!", rv);
                    //return rv;
                }
                rv = sw_ip_static_route_l3_route_add(destIp, mask, nextHop_ip, nextHop_mac, intf, phy_portId, with_ps);
                if(rv != 0){
                    print_err("==>[Error] l3_route_add fail, rv = %d!", rv);
                    return rv;
                }
                return 0;
            }
        }
    }

    return 0;
}
#else   //when sc l3egressmode=0x1
//l3 init
//sc l3egressmode=0x1
//l3 intf add mac=EC:79:F2:00:11:23  vlan=100 intf=1
//l3 egress add mac=ac:e2:d3:63:95:a4 intf=1 port=ge10 mod=0
//l3 defip add IP=10.0.0.0 Mask=255.255.255.0 intf=100002 hit=true

int ts_sw_update_hw_route_table(UINT32 destIp, UINT32 mask, UINT32 nextHop_ip, UINT8 *nextHop_mac, int intf, UINT8 phy_portId, UINT8 with_ps)
{
    int rv = 0;
    bcm_l3_route_t route;
    bcm_l3_egress_t  egress_object;
    int object_id = -1;

    rv = sw_ip_static_route_l3_route_get(destIp, mask, &route);
    if(rv != 0){
        //print_warn("==> ****** l3_route not exist, rv = %d ******", rv);
        rv = sw_ip_static_route_l3_route_add(destIp, mask, nextHop_ip, nextHop_mac, intf, phy_portId, with_ps);
        if(rv != 0){
            print_err("==>[Error] l3_route_add fail, rv = %d!", rv);
            return rv;
        }
        return 0;
    }
    else{
        //print_warn("==> ****** l3_route exist ******");
        
        bcm_l3_egress_t_init(&egress_object);
        object_id = route.l3a_intf;
    
        rv = bcm_l3_egress_get(0, object_id, &egress_object);
        if(rv != 0){
            print_err("==>[Error] l3_egress_get fail, object_id = %d, rv = %d!", object_id, rv);
            return rv;
        }

        if(route.l3a_subnet == destIp && route.l3a_ip_mask == mask){
            if(memcmp(egress_object.mac_addr, nextHop_mac, sizeof(bcm_mac_t)) \
                            || egress_object.port != phy_portId \
                            || egress_object.intf != intf){

                print_warn("==>[old] l3a_subnet = 0x%08x, l3a_ip_mask = 0x%08x, intf = %d, port = %d", route.l3a_subnet, route.l3a_ip_mask, egress_object.intf, egress_object.port);
                print_warn("==>[new] destIp = 0x%08x, mask = 0x%08x, intf = %d, phy_portId = %d", destIp, mask, intf, phy_portId);

                rv = sw_ip_static_route_l3_route_del_2(destIp, mask, with_ps);
                if(rv != 0){
                    print_err("==>[Error] l3_route_del fail, rv = %d!", rv);
                    //return rv;
                }
                rv = sw_ip_static_route_l3_route_add(destIp, mask, nextHop_ip, nextHop_mac, intf, phy_portId, with_ps);
                if(rv != 0){
                    print_err("==>[Error] l3_route_add fail, rv = %d!", rv);
                    return rv;
                }
                return 0;
            }
        }
    }

    return 0;
}

#endif

void *ts_sw_arpTable_handler(void *arg)
{
    int rv = 0;
    sw_staticRouteCfg_table_t *p_staticRouteCfgTable;
    sw_staticRouteCfg_entry_t *staticRouteCfgEntry;
    UINT16 i, index;
    sw_arpTable_entry_t *arpTableEntry;
    UINT8 nextHop_mac[6];
    UINT8 phy_portId;

    while(1){
        p_staticRouteCfgTable = ts_sw_core_get_staticRouteCfgTable();
        for(i = 0, index = 0; i < TS_STATIC_ROUTE_MAX_NUM; i++){
            if(index >= p_staticRouteCfgTable->num)  break;
            staticRouteCfgEntry = &p_staticRouteCfgTable->entry[i];
            if(TRUE != staticRouteCfgEntry->valid) continue;
            index++;

            arpTableEntry = ts_searchArpTableEntry_by_ip_ifvlan(staticRouteCfgEntry->nextHop, staticRouteCfgEntry->if_vlan);
            if(arpTableEntry){
                rv = ts_sw_get_phyPortId_by_mac_vlan(arpTableEntry->mac, staticRouteCfgEntry->if_vlan, &phy_portId);
                if(0 == rv)
                    arpTableEntry->phy_portId = phy_portId;
                else
                    phy_portId = arpTableEntry->phy_portId;
                memcpy(nextHop_mac, arpTableEntry->mac, 6);
                goto ADD_OR_UPDATE_ROUTE;
            }

            rv = ts_sw_arp_get_mac(staticRouteCfgEntry->if_vlan, staticRouteCfgEntry->nextHop, nextHop_mac);
            if(rv != 0) continue;
            
            rv = ts_sw_get_phyPortId_by_mac_vlan(nextHop_mac, staticRouteCfgEntry->if_vlan, &phy_portId);
            if(rv != 0) continue;

            arpTableEntry = ts_allocateArpTableEntry();
            if(!arpTableEntry) break;
            
            arpTableEntry->ip = staticRouteCfgEntry->nextHop;
            memcpy(arpTableEntry->mac, nextHop_mac, 6);
            arpTableEntry->if_vlan = staticRouteCfgEntry->if_vlan;
            arpTableEntry->phy_portId = phy_portId;
            arpTableEntry->time = TS_ARP_TABLE_AGING_TIME;
            ts_linkArpTableEntry(arpTableEntry);

            ADD_OR_UPDATE_ROUTE:
            
            rv = ts_sw_update_hw_route_table(staticRouteCfgEntry->destIp, staticRouteCfgEntry->mask, staticRouteCfgEntry->nextHop, nextHop_mac, staticRouteCfgEntry->intf, phy_portId, 1);
            if(rv != 0){
                staticRouteCfgEntry->status = FALSE;
            }
            else{
                staticRouteCfgEntry->status = TRUE;
            }

        }

        #ifdef TS_CONFIG_HAVE_ZEBRA_ROUTE
        sw_zebra_route_handler();
        #endif

        sleep(5);
    }

}

int ts_sw_arpTable_init(void)
{
    pthread_t pth_id;

    if(pthread_create(&pth_id, NULL, ts_sw_arpTable_handler, NULL) != 0){
        fprintf(stderr,"==>%s():[Error] fail!", __func__);
        return -1;
    }

    return 0;
}

sw_neighborSolicitation_entry_t *ts_searchNSEntry_by_ip_ifvlan(struct in6_addr ip, UINT16 if_vlan)
{
    UINT16 index, num = 0;

    for(index = 0, num = 0; index < TS_NS_TABLE_MAX_NUM; index++){
        if(num >= g_neighborSolicitationTable.num)
            return NULL;
        if(TRUE != g_neighborSolicitationTable.entry[index].valid)
            continue;

        if(!memcmp(&g_neighborSolicitationTable.entry[index].ip, &ip, sizeof(struct in6_addr))  && g_neighborSolicitationTable.entry[index].if_vlan == if_vlan){
            return &g_neighborSolicitationTable.entry[index];
        }
        num++;
    }

    return NULL;
}

int ts_sw_ns_get_mac(UINT16 if_vlan, struct in6_addr target_ip, UINT8 *out_target_mac)
{
    int rv = 0;
    char ifname[20];
	UINT8 ipbuf[48] = {0};
	UINT8 recvbuf[1024]={0};
    const UINT8 bc_mac[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
    sw_inbandCfg_entry_t *inbandCfgEntry;
    UINT8 src_mac[6] = {0};
    UINT32 src_ip = 0;
    int ns_sock;
    struct sockaddr_ll sdev;
    struct ifreq    ifr;
    int errCode = 0;
    struct timeval tv;

	UINT8 *ptr=NULL;
	UINT8 optlen;
	struct iovec  iov = {0};
	struct msghdr msg, rcv;
	struct sockaddr_in6 source = {0};
	struct icmp6_hdr *icmp6;
	struct icmp6_filter myfilter;
	struct nd_opt_hdr *p_nd_opt;
	struct nd_neighbor_advert *p_nd;
	struct nd_neighbor_solicit *p_ns;	
	struct sockaddr_in6 dst_sin6 = {0};

    inbandCfgEntry = ts_searchInbandV6CfgEntry_by_vid(if_vlan);
    if(!inbandCfgEntry)
        return -1;
    memcpy(src_mac, inbandCfgEntry->mac, 6);

    ns_sock = socket(AF_INET6, SOCK_RAW, IPPROTO_ICMPV6);
    if(ns_sock < 0){
        //print_err("==>[Error] socket fail, ns_sock = %d!", ns_sock);
        return -2;
    }

	ICMP6_FILTER_SETBLOCKALL(&myfilter);
	//ICMP6_FILTER_SETPASS(ND_NEIGHBOR_SOLICIT,&myfilter);
	ICMP6_FILTER_SETPASS(ND_NEIGHBOR_ADVERT,&myfilter);
	//ICMP6_FILTER_SETPASS(ICMP6_ECHO_REPLY,&myfilter);
	setsockopt(ns_sock,IPPROTO_ICMPV6,ICMP6_FILTER,&myfilter,sizeof(myfilter));

	//printf("Targe IP is:%s\n",inet_ntop(AF_INET6, &target_ip, ipbuf, sizeof(ipbuf)));
#if 0	
	source.sin6_family = AF_INET6;
	memcpy(&source.sin6_addr, &target_ip, sizeof(struct in6_addr));
	rv = bind(ns_sock, (struct sockaddr*)&source, sizeof(source));
	if(rv < 0){
        print_err("==>[Error] bind fail, rv = %d!", rv);
        errCode = -4;
        goto SOCK_EXIT;
    }
	print_err("1111111111111111111111");
#endif
	memset(&tv, 0, sizeof(struct timeval));
	tv.tv_sec  = ARP_PKT_TIME_SEC;  
    tv.tv_usec = ARP_PKT_TIME_USEC;
    rv = setsockopt(ns_sock, SOL_SOCKET, SO_SNDTIMEO, (char*)&tv, sizeof(tv));
    if(rv){
        //print_err("==>[Error] setsockopt SO_SNDTIMEO fail, rv = %d!", rv);
        errCode = -5;
        goto SOCK_EXIT;
    }
	//print_err("22222222222222222222222");
	rv = setsockopt(ns_sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    if(rv){
        //print_err("==>[Error] setsockopt SO_RCVTIMEO fail, rv = %d!", rv);
        errCode = -7;
        goto SOCK_EXIT;
    }
#if 0
	memset(ifname, 0x00, sizeof(ifname));
    sprintf(ifname, "%s.%d", TS_INBAND_IFNAME, if_vlan);

    strncpy(ifr.ifr_name, ifname, IFNAMSIZ);

    rv = ioctl(ns_sock, SIOCGIFINDEX, &ifr);
    if(rv != 0){
        print_err("==>[Error] ioctl SIOCGIFINDEX fail, rv = %d!", rv);
        errCode = -3;
        goto SOCK_EXIT;
    }
#endif
	memset(&msg, 0, sizeof(struct msghdr));
	p_ns = (struct nd_neighbor_solicit*)malloc(sizeof(struct nd_neighbor_solicit));	
	p_ns->nd_ns_hdr.icmp6_type = ND_NEIGHBOR_SOLICIT;
	p_ns->nd_ns_hdr.icmp6_code = 0;
	memcpy(&p_ns->nd_ns_target, &target_ip, sizeof(struct in6_addr));
	//print_err("33333333333333333333333333");
	iov.iov_base = (void*)p_ns;
	iov.iov_len = sizeof(struct nd_neighbor_solicit);
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;
	//print_err("44444444444444444444444444");
	dst_sin6.sin6_family = AF_INET6;
	memcpy (&dst_sin6.sin6_addr, &target_ip, sizeof (struct in6_addr));
	msg.msg_name = (caddr_t) &dst_sin6;	
	msg.msg_namelen = sizeof (struct sockaddr_in6);	
	//print_err("Going to send message");
	rv = sendmsg(ns_sock, &msg, 0);
	if(rv < 0)
    {
        //print_err("==>[Error] sendmsg[%d] fail!",rv);
        errCode = -6;
        goto SOCK_EXIT;
    }

    while(1){
		memset(&rcv, 0, sizeof(struct msghdr));
		memset(recvbuf, 0, sizeof(recvbuf));
	
		iov.iov_base = recvbuf;
		iov.iov_len = sizeof(recvbuf);
		//msg.msg_name = sarecv;
		rcv.msg_iov = &iov;
		rcv.msg_iovlen = 1;
        rv = recvmsg(ns_sock, &rcv, 0);
        if(rv < 0){
            //print_debug("==> recvmsg fail, rv = %d!", rv);
            errCode = -8;
            goto SOCK_EXIT;
        }		
        #if 1
        //printf("*****************************************************\r\n");
        icmp6 = (struct icmp6_hdr *)rcv.msg_iov->iov_base;
		switch(icmp6->icmp6_type){
			case ND_NEIGHBOR_SOLICIT:
				//printf("received ND_NEIGHBOR_SOLICIT\n");
				break;
			case ND_NEIGHBOR_ADVERT:
				//printf("received ND_NEIGHBOR_ADVERT\n");
				p_nd = (struct nd_neighbor_advert*)rcv.msg_iov->iov_base;
				p_nd_opt = (struct nd_opt_hdr*)(rcv.msg_iov->iov_base + sizeof(struct nd_neighbor_advert));
				
				if(p_nd_opt->nd_opt_type == ND_OPT_TARGET_LINKADDR){
					ptr = (UINT8*)rcv.msg_iov->iov_base+sizeof(struct nd_neighbor_advert)+sizeof(struct nd_opt_hdr);
					optlen = (p_nd_opt->nd_opt_len << 3) - 2;
					memcpy(out_target_mac, ptr, optlen);
					//printf("hit ND_OPT_TARGET_LINKADDR,targe MAC:%02X:%02X:%02X:%02X:%02X:%02X\n",
					//	out_target_mac[0],out_target_mac[1],out_target_mac[2],out_target_mac[3],out_target_mac[4],out_target_mac[5]);

					//printf("taget IP:%s",inet_ntop(AF_INET6, &p_nd->nd_na_target, ipbuf, sizeof(ipbuf)));
					//debug_print_array((UINT8 *)rcv.msg_iov->iov_base, rv);
					errCode = 0;
					goto SOCK_EXIT;
				}
				
				break;
			case ICMP6_ECHO_REPLY:
				//printf("received ICMP6_ECHO_REPLY\n");
				break;
			default:
				//printf("recv icmp6_type=%hhu\n",icmp6->icmp6_type);
				break;
		}

        //printf("*****************************************************\r\n");
        #endif
    }

    SOCK_EXIT:
    close(ns_sock);
	free(p_ns);
	p_ns = NULL;
    
    return errCode;
}

void ts_linkNSTableEntry(sw_neighborSolicitation_entry_t *nsEntry)
{
    nsEntry->valid = TRUE;
    g_neighborSolicitationTable.num++;

}

sw_neighborSolicitation_entry_t *ts_allocateNSTableEntry(void)
{
    UINT16 index;

    for(index = 0; index < TS_NS_TABLE_MAX_NUM; index++){
        if(TRUE != g_neighborSolicitationTable.entry[index].valid){
            return &g_neighborSolicitationTable.entry[index];
        }
    }

    print_err("==>[Error] no resource");
    return NULL;
}

sw_staticRouteV6Cfg_table_t *ts_sw_core_get_staticRouteV6CfgTable(void)
{
    return &g_staticRouteV6CfgTable;
}

int sw_ip6_static_route_l3_route_get(struct in6_addr destIp, UINT8 prefixlen, bcm_l3_route_t *out_route)
{
    int rv = 0;
	int len, num, index;
	UINT8 mask;
    bcm_l3_route_t  route_info;
    
    bcm_l3_route_t_init(&route_info);

	memcpy(route_info.l3a_ip6_net, destIp.__in6_u.__u6_addr8, sizeof(bcm_ip6_t));
	
	num = prefixlen / 8;
	memset(route_info.l3a_ip6_mask, 0xFF, num);

	len = prefixlen % 8;
	for(mask=0, index=1; index<=len; index++){
		mask |= 0x1 << (8-index);
	}
	route_info.l3a_ip6_mask[num] = mask;
	route_info.l3a_flags |= BCM_L3_IP6;

/**	
	print_warn("ip6_net:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X,ip6_mask:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X",
		route_info.l3a_ip6_net[0],route_info.l3a_ip6_net[1],route_info.l3a_ip6_net[2],route_info.l3a_ip6_net[3],
		route_info.l3a_ip6_net[4],route_info.l3a_ip6_net[5],route_info.l3a_ip6_net[6],route_info.l3a_ip6_net[7],		
		route_info.l3a_ip6_net[8],route_info.l3a_ip6_net[9],route_info.l3a_ip6_net[10],route_info.l3a_ip6_net[11],
		route_info.l3a_ip6_net[12],route_info.l3a_ip6_net[13],route_info.l3a_ip6_net[14],route_info.l3a_ip6_net[15],
		route_info.l3a_ip6_mask[0],route_info.l3a_ip6_mask[1],route_info.l3a_ip6_mask[2],route_info.l3a_ip6_mask[3],
		route_info.l3a_ip6_mask[4],route_info.l3a_ip6_mask[5],route_info.l3a_ip6_mask[6],route_info.l3a_ip6_mask[7],
		route_info.l3a_ip6_mask[8],route_info.l3a_ip6_mask[9],route_info.l3a_ip6_mask[10],route_info.l3a_ip6_mask[11],
		route_info.l3a_ip6_mask[12],route_info.l3a_ip6_mask[13],route_info.l3a_ip6_mask[14],route_info.l3a_ip6_mask[15]);
**/
    rv = bcm_l3_route_get(0, &route_info);
    if(rv != 0){
		//print_err("Get l3 route failed,rv=%d",rv);
        //print_err("==>[Error] l3_route_get fail, l3a_subnet = 0x%08x, l3a_ip_mask = 0x%08x, rv = %d!", info.l3a_subnet, info.l3a_ip_mask, rv);
        return rv;
    }
    if(out_route)
        memcpy(out_route, &route_info, sizeof(bcm_l3_route_t));

    return 0;
}

//l3 egress add mac=ac:e2:d3:63:95:a4 intf=1 port=ge10 mod=0
int sw_ip6_static_route_l3_egress_add(UINT8 *nextHop_mac, int intf, UINT8 phy_portId, int *out_object_id)
{
    int rv = 0;
    bcm_l3_egress_t   egress_object;
    UINT32 flags = 0;
    int object_id = -1;

    bcm_l3_egress_t_init(&egress_object);

    egress_object.intf   = intf;
    memcpy(egress_object.mac_addr, nextHop_mac, 6);
    egress_object.port = phy_portId;
	egress_object.flags |= BCM_L3_IP6;

    rv = bcm_l3_egress_create(0, flags, &egress_object, &object_id);
    if(rv != 0){
        print_err("==>[Error] l3_egress_create fail, rv = %d!", rv);
        return rv;
    }
    *out_object_id = object_id;
	//print_err("egress_add success,intf=%d,mac=%02X:%02X:%02X:%02X:%02X:%02X,port=%d,eid=%d",intf,
	//	nextHop_mac[0],nextHop_mac[1],nextHop_mac[2],nextHop_mac[3],nextHop_mac[4],nextHop_mac[5],phy_portId,object_id);
		
    return 0;
}

//l3 ip6route add IP=2019:20::9527:300 MaskLen=64 Mac=18:60:24:7f:00:b1 Port=ge11 INtf=100035 vlan=200 hit=true
int sw_ip6_static_route_l3_egress_route_add(struct in6_addr destIp, UINT8 prefixlen, int object_id, UINT8 phy_portId)
{
    bcm_error_t rv = 0;
	int len, num, index;
	UINT8 tempmask[16]={0};
	UINT8 ipbuf[48]={0};
	struct in6_addr temp_ip, temp_mask;
    bcm_l3_route_t  route_info;

	bcm_l3_route_t_init(&route_info);

	num = prefixlen / 8;
	memset(tempmask, 0xFF, num);

	len = prefixlen % 8;
	for(index=1; index<=len; index++){
		tempmask[num] |= 0x1 << (8-index);
	}
	//print_warn("dstip:%s/%hhu", inet_ntop(AF_INET6, &destIp, ipbuf, sizeof(ipbuf)), prefixlen);
	memcpy(route_info.l3a_ip6_net, destIp.__in6_u.__u6_addr8, 16);
	memcpy(route_info.l3a_ip6_mask, tempmask, 16);
    route_info.l3a_intf = object_id;
    route_info.l3a_flags |= BCM_L3_HIT;
	route_info.l3a_flags |= BCM_L3_IP6;
/**
	print_warn("ip6_net:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X,ip6_mask:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X",
		route_info.l3a_ip6_net[0],route_info.l3a_ip6_net[1],route_info.l3a_ip6_net[2],route_info.l3a_ip6_net[3],
		route_info.l3a_ip6_net[4],route_info.l3a_ip6_net[5],route_info.l3a_ip6_net[6],route_info.l3a_ip6_net[7],		
		route_info.l3a_ip6_net[8],route_info.l3a_ip6_net[9],route_info.l3a_ip6_net[10],route_info.l3a_ip6_net[11],
		route_info.l3a_ip6_net[12],route_info.l3a_ip6_net[13],route_info.l3a_ip6_net[14],route_info.l3a_ip6_net[15],
		route_info.l3a_ip6_mask[0],route_info.l3a_ip6_mask[1],route_info.l3a_ip6_mask[2],route_info.l3a_ip6_mask[3],
		route_info.l3a_ip6_mask[4],route_info.l3a_ip6_mask[5],route_info.l3a_ip6_mask[6],route_info.l3a_ip6_mask[7],
		route_info.l3a_ip6_mask[8],route_info.l3a_ip6_mask[9],route_info.l3a_ip6_mask[10],route_info.l3a_ip6_mask[11],
		route_info.l3a_ip6_mask[12],route_info.l3a_ip6_mask[13],route_info.l3a_ip6_mask[14],route_info.l3a_ip6_mask[15]);
**/
/**
	memcpy(temp_ip.__in6_u.__u6_addr8, route_info.l3a_ip6_net, 16);
	memcpy(temp_mask.__in6_u.__u6_addr8, route_info.l3a_ip6_mask, 16);
	print_warn("dstip:%s,ip6_net:%s,ip6_mask:%s", inet_ntop(AF_INET6, &destIp, ipbuf, sizeof(ipbuf)), inet_ntop(AF_INET6, &temp_ip, ipbuf, sizeof(ipbuf)),
		inet_ntop(AF_INET6, &temp_mask, ipbuf, sizeof(ipbuf)));
**/
    rv = bcm_l3_route_add(0, &route_info);
    if(rv != 0){
        print_err("==>[Error] l3_route_add fail, rv = %d!", rv);
        return rv;
    }
	//print_err("add ipv6 route,object_id=%d", object_id);

    return 0;
}

//ip -f inet6 route add 2019:8::/64 via 2019:8::9527:22 dev eth1.100
int sw_ip6_static_route_ps_route_add(struct in6_addr destIp, UINT8 prefixlen, struct in6_addr nextHop, UINT16 vid)
{
	UINT8 ipbuf[48]={0};
	UINT8 nhbuf[48]={0};
    UINT8 buf[200]={0};
	char ifname[20]={0};

    memset(ifname, 0x00, sizeof(ifname));
    sprintf(ifname, "%s.%d", g_inband_ifname, vid);
    
    sprintf(buf, "ip -f inet6 route add %s/%hhu via %s dev %s", inet_ntop(AF_INET6, &destIp, ipbuf, sizeof(ipbuf)),
			prefixlen, inet_ntop(AF_INET6, &nextHop, nhbuf, sizeof(nhbuf)), ifname);

    //print_err("==> buf = %s", buf);
    
    system(buf);
    
}

//l3 defip add IP=10.0.0.0 Mask=255.255.255.0 mac=ac:e2:d3:63:95:a4 intf=1 port=ge10 hit=true
int sw_ip6_static_route_l3_route_add(sw_staticRouteV6Cfg_entry_t * staticRouteV6CfgEntry, UINT8 *nextHop_mac, UINT8 phy_portId, UINT8 with_ps)
{
    int rv = 0;
    int object_id = -1;
	UINT8 ipbuf[48] = {0};

    rv = sw_ip6_static_route_l3_egress_add(nextHop_mac, staticRouteV6CfgEntry->intf, phy_portId, &object_id);
    if(rv != 0){
        print_err("==>[Error] l3_egress_add fail, rv = %d!", rv);
        return rv;
    }
    //print_err("==> destIp = %s/%hhu,alloc object_id = %d", inet_ntop(AF_INET6, &staticRouteV6CfgEntry->destIp, ipbuf, sizeof(ipbuf)), staticRouteV6CfgEntry->prefixlen, object_id);
    
    rv = sw_ip6_static_route_l3_egress_route_add(staticRouteV6CfgEntry->destIp, staticRouteV6CfgEntry->prefixlen, object_id, phy_portId);
    if(rv != 0){
        print_err("==>[Error] l3_egress_route_add fail, rv = %d!", rv);
		bcm_l3_egress_destroy(0, object_id);
        return rv;
    }
	//print_err("ip6 static route add success");
    if(with_ps != 0){
        if(NULL == ts_searchInbandV6CfgEntry_by_subnet_mask(staticRouteV6CfgEntry->destIp, staticRouteV6CfgEntry->prefixlen))
            sw_ip6_static_route_ps_route_add(staticRouteV6CfgEntry->destIp, staticRouteV6CfgEntry->prefixlen, staticRouteV6CfgEntry->nextHop, staticRouteV6CfgEntry->if_vlan);
    }

    return 0;
}

//ip -f inet6 route del 2019:22::/64 via 2019:8::9527:22 dev eth1.100
int sw_ip6_static_route_ps_route_del(struct in6_addr destIp, UINT8 prefixlen, struct in6_addr nextHop, UINT16 vid)
{
    UINT8 buf[200]={0};
	UINT8 ifname[12]={0};
    UINT8 ipAddr[40]={0};
	UINT8 nexthp[40]={0};

	sprintf(ifname, "%s.%hu", g_inband_ifname, vid);
    memset(buf, 0x00, sizeof(buf));
	//printf("destIP:%s,nextHop:%s\n",inet_ntop(AF_INET6, &destIp, ipAddr, sizeof(ipAddr)), inet_ntop(AF_INET6, &nextHop, nexthp, sizeof(nexthp)));
    sprintf(buf, "ip -f inet6 route del %s/%hhu via %s dev %s", 
		inet_ntop(AF_INET6, &destIp, ipAddr, sizeof(ipAddr)), prefixlen, inet_ntop(AF_INET6, &nextHop, nexthp, sizeof(nexthp)), ifname);

    //print_warn("==> buf = %s", buf);
    
    system(buf);
    
}

int sw_ip6_static_route_l3_route_del_2(struct in6_addr destIp, UINT8 prefixlen, struct in6_addr nextHop, UINT16 vid, UINT8 with_ps)
{
    int rv = 0;
    bcm_l3_route_t route;

    rv = sw_ip6_static_route_l3_route_get(destIp, prefixlen, &route);
    if(0 == rv){
        rv = sw_ip6_static_route_l3_route_del(destIp, prefixlen);
        if(rv != 0){
            print_err("==>[Error] l3_route_del fail, rv = %d!", rv);
            return rv;
        }
        #if 1   //when sc l3egressmode=0x1
        //print_warn("==> destIp = 0x%08x, mask = 0x%08x, l3a_intf = %d", destIp, mask, route.l3a_intf);
        
        rv = sw_ip_static_route_l3_egress_del(route.l3a_intf);
        if(rv != 0){
            print_err("==>[Error] l3_egress_del fail, rv = %d!", rv);
            return rv;
        }
        #endif
/**/
        if(with_ps != 0){
            if(NULL == ts_searchInbandV6CfgEntry_by_subnet_mask(destIp, prefixlen))
                sw_ip6_static_route_ps_route_del(destIp, prefixlen, nextHop, vid);
        }
/**/
    }

    return 0;
}

int sw_ip6_static_route_l3_route_del_by_intf(int intf)
{
    int rv = 0;
    sw_staticRouteV6Cfg_entry_t *staticRouteCfgEntry;
    UINT16 index, num = 0, total_num;

    total_num = g_staticRouteV6CfgTable.num;
    
    for(index = 0, num = 0; index < TS_STATIC_ROUTE_MAX_NUM; index++){
        if(num >= total_num)
            break;

        staticRouteCfgEntry = &g_staticRouteV6CfgTable.entry[index];
        if(TRUE != staticRouteCfgEntry->valid)
            continue;
        if(staticRouteCfgEntry->intf != intf)
            continue;
        
        rv = sw_ip6_static_route_l3_route_del_2(staticRouteCfgEntry->destIp, staticRouteCfgEntry->prefixlen, staticRouteCfgEntry->nextHop, staticRouteCfgEntry->if_vlan, 1);
        if(rv != 0){
            //print_err("==>[Error] l3_route_del_2 fail, destIp = 0x%08x, mask = 0x%08x, rv = %d!", staticRouteCfgEntry->destIp, staticRouteCfgEntry->mask, rv);
            return rv;
        }
        ts_deleteStaticRouteV6CfgEntry(staticRouteCfgEntry);

        num++;
    }

    return 0;
}

int ts_sw_update_hw_routeV6_table(sw_staticRouteV6Cfg_entry_t * staticRouteV6CfgEntry,  UINT8 *nextHop_mac, UINT8 phy_portId, UINT8 with_ps)
{
    int rv = 0;
	int num, len, index;
	bcm_ip6_t mask={0};
    bcm_l3_route_t route;
    bcm_l3_egress_t  egress_object;
    int object_id = -1;

    rv = sw_ip6_static_route_l3_route_get(staticRouteV6CfgEntry->destIp, staticRouteV6CfgEntry->prefixlen, &route);
    if(rv != 0){
        //print_warn("==> ****** l3_route not exist, rv = %d ******", rv);
        rv = sw_ip6_static_route_l3_route_add(staticRouteV6CfgEntry, nextHop_mac, phy_portId, with_ps);
        if(rv != 0){
            print_err("==>[Error] l3_route_add fail, rv = %d!", rv);
            return rv;
        }
        return 0;
    }
    else{
        //print_warn("==> ****** l3_route exist ******");
    #if 1   
        bcm_l3_egress_t_init(&egress_object);
        object_id = route.l3a_intf;
    
        rv = bcm_l3_egress_get(0, object_id, &egress_object);
        if(rv != 0){
            print_err("==>[Error] l3_egress_get fail, object_id = %d, rv = %d!", object_id, rv);
            return rv;
        }
		//print_warn("Get l3_egress success,object_id=%d",object_id);
		num = staticRouteV6CfgEntry->prefixlen / 8;
		memset(mask, 0xFF, num);

		len = staticRouteV6CfgEntry->prefixlen % 8;
		for(index=1; index<=len; index++){
			mask[num] |= 0x1 << (8-index);
		}		
		//print_warn("111111111111111111");

        if(!memcmp(route.l3a_ip6_net, staticRouteV6CfgEntry->destIp.__in6_u.__u6_addr8, 16) && 
			!memcmp(route.l3a_ip6_mask, mask, 16)){
			//print_warn("222222222222222222");
            if(memcmp(egress_object.mac_addr, nextHop_mac, sizeof(bcm_mac_t)) \
                            || egress_object.port != phy_portId \
                            || egress_object.intf != staticRouteV6CfgEntry->intf){

                //print_warn("==>[old] l3a_subnet = 0x%08x, l3a_ip_mask = 0x%08x, intf = %d, port = %d", route.l3a_subnet, route.l3a_ip_mask, egress_object.intf, egress_object.port);
                //print_warn("==>[new] destIp = 0x%08x, mask = 0x%08x, intf = %d, phy_portId = %d", destIp, mask, intf, phy_portId);
				
                rv = sw_ip6_static_route_l3_route_del_2(staticRouteV6CfgEntry->destIp, staticRouteV6CfgEntry->prefixlen, staticRouteV6CfgEntry->nextHop, staticRouteV6CfgEntry->if_vlan, with_ps);
                if(rv != 0){
                    print_err("==>[Error] l3_route_del fail, rv = %d!", rv);
                    //return rv;
                }
                //rv = sw_ip_static_route_l3_route_add(destIp, mask, nextHop_ip, nextHop_mac, intf, phy_portId, with_ps);
                if(rv != 0){
                    print_err("==>[Error] l3_route_add fail, rv = %d!", rv);
                    return rv;
                }
                return 0;
            }
        }
	#endif
    }

    return 0;
}


void * ts_sw_neighborSolicitation_handler(void * arg)
{
	int rv = 0;
	sw_staticRouteV6Cfg_table_t *p_staticRouteCfgTable;
	sw_staticRouteV6Cfg_entry_t *staticRouteCfgEntry;
	UINT16 i, index, count=0;
	sw_neighborSolicitation_entry_t *nsEntry;
	UINT8 nextHop_mac[6];
	UINT8 phy_portId;
	UINT8 ipbuf[48]={0};

	//print_err("ts_sw_neighborSolicitation_handler started");
	while(1){
		p_staticRouteCfgTable = ts_sw_core_get_staticRouteV6CfgTable();
		for(i = 0, index = 0; i < TS_STATIC_ROUTE_MAX_NUM; i++){
			if(index >= p_staticRouteCfgTable->num)  break;
			staticRouteCfgEntry = &p_staticRouteCfgTable->entry[i];
			if(TRUE != staticRouteCfgEntry->valid) continue;
			index++;
			//if(count++ < 5){
			//	print_err("totalnum=%d,i=%d",p_staticRouteCfgTable->num, i);
			//}
			
			nsEntry = ts_searchNSEntry_by_ip_ifvlan(staticRouteCfgEntry->nextHop, staticRouteCfgEntry->if_vlan);
			if(nsEntry){
				//print_err("Got nsEntry success");
				rv = ts_sw_get_phyPortId_by_mac_vlan(nsEntry->mac, staticRouteCfgEntry->if_vlan, &phy_portId);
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
			rv = ts_sw_ns_get_mac(staticRouteCfgEntry->if_vlan, staticRouteCfgEntry->nextHop, nextHop_mac);
			if(rv != 0){ 
				//print_err("Get taget MAC failed,rv=%d",rv);
				continue;
			}
			
			rv = ts_sw_get_phyPortId_by_mac_vlan(nextHop_mac, staticRouteCfgEntry->if_vlan, &phy_portId);
			if(rv != 0) continue;

			nsEntry = ts_allocateNSTableEntry();
			if(!nsEntry) break;
			
			nsEntry->ip = staticRouteCfgEntry->nextHop;
			memcpy(nsEntry->mac, nextHop_mac, 6);
			nsEntry->if_vlan = staticRouteCfgEntry->if_vlan;
			nsEntry->phy_portId = phy_portId;
			nsEntry->time = TS_NS_TABLE_AGING_TIME;
			ts_linkNSTableEntry(nsEntry);

			ADD_OR_UPDATE_ROUTE:

			rv = ts_sw_update_hw_routeV6_table(staticRouteCfgEntry, nextHop_mac, phy_portId, 1);
			//rv = ts_sw_update_hw_routeV6_table(staticRouteCfgEntry->destIp, staticRouteCfgEntry->prefixlen, staticRouteCfgEntry->nextHop, nextHop_mac, staticRouteCfgEntry->intf, phy_portId, 1);
			if(rv != 0){
				staticRouteCfgEntry->status = FALSE;
			}
			else{
				staticRouteCfgEntry->status = TRUE;
			}

		}

    #ifdef TS_CONFIG_HAVE_ZEBRA_ROUTE
		sw_zebra_route_ip6_handler();
    #endif

		sleep(5);
	}

}


int ts_sw_neighborSolicitation_init(void)
{
	pthread_t pth_id;

    if(pthread_create(&pth_id, NULL, ts_sw_neighborSolicitation_handler, NULL) != 0){
        fprintf(stderr,"==>%s():[Error] fail!", __func__);
        return -1;
    }

    return 0;
}

//////////////////////////////////////////
//staticRoute

sw_staticRouteCfg_table_t *ts_sw_core_get_staticRouteCfgTable(void)
{
    return &g_staticRouteCfgTable;
}

sw_staticRouteCfg_entry_t *ts_allocateStaticRouteCfgEntry(void)
{
    UINT16 index;

    for(index = 0; index < TS_STATIC_ROUTE_MAX_NUM; index++){
        if(TRUE != g_staticRouteCfgTable.entry[index].valid){
            return &g_staticRouteCfgTable.entry[index];
        }
    }

    print_err("==>[Error] no resource");
    return NULL;
}

void ts_linkStaticRouteCfgEntry(sw_staticRouteCfg_entry_t *staticRouteCfgEntry)
{
    staticRouteCfgEntry->valid = TRUE;
    g_staticRouteCfgTable.num++;

}

void ts_clearStaticRouteCfgEntry(sw_staticRouteCfg_entry_t *staticRouteCfgEntry)
{
    memset(staticRouteCfgEntry, 0x00, sizeof(sw_staticRouteCfg_entry_t));
}

void ts_deleteStaticRouteCfgEntry(sw_staticRouteCfg_entry_t *staticRouteCfgEntry)
{
    if(FALSE == staticRouteCfgEntry->valid)
        return;
    
    ts_clearStaticRouteCfgEntry(staticRouteCfgEntry);
    if(g_staticRouteCfgTable.num > 0)
        g_staticRouteCfgTable.num--;

}

void ts_deleteStaticRouteCfgEntryList(void)
{
    int rv = 0;
    sw_staticRouteCfg_entry_t *staticRouteCfgEntry;
    UINT16 index, num = 0, total_num;

    total_num = g_staticRouteCfgTable.num;
    
    for(index = 0, num = 0; index < TS_STATIC_ROUTE_MAX_NUM; index++){
        if(num >= total_num)
            return NULL;

        staticRouteCfgEntry = &g_staticRouteCfgTable.entry[index];
        if(TRUE != staticRouteCfgEntry->valid)
            continue;

        rv = sw_ip_static_route_l3_route_del_2(staticRouteCfgEntry->destIp, staticRouteCfgEntry->mask, 1);
        if(rv != 0){
            print_err("==>[Error] l3_route_del_2 fail, destIp = 0x%08x, mask = 0x%08x, rv = %d!", staticRouteCfgEntry->destIp, staticRouteCfgEntry->mask, rv);
            continue;
        }
        ts_deleteStaticRouteCfgEntry(staticRouteCfgEntry);

        num++;
    }

}

sw_staticRouteCfg_entry_t *ts_searchStaticRouteCfgEntry_by_destIp_mask(UINT32 destIp, UINT32 mask)
{
    UINT16 index, num = 0;

    for(index = 0, num = 0; index < TS_STATIC_ROUTE_MAX_NUM; index++){
        if(num >= g_staticRouteCfgTable.num)
            return NULL;
        if(TRUE != g_staticRouteCfgTable.entry[index].valid)
            continue;

        if(g_staticRouteCfgTable.entry[index].destIp == destIp && g_staticRouteCfgTable.entry[index].mask == mask){
            return &g_staticRouteCfgTable.entry[index];
        }
        num++;
    }

    return NULL;
}

int sw_ip_static_route_l3_intf_add(UINT8 *mac, UINT16 vlan, int *out_intf)
{
    int rv = 0;
    bcm_l3_intf_t     intf;

    bcm_l3_intf_t_init(&intf);

    memcpy(intf.l3a_mac_addr, mac, sizeof(bcm_mac_t));
    intf.l3a_vid = (bcm_vlan_t) vlan;
    intf.l3a_flags |= BCM_L3_ADD_TO_ARL;
	intf.l3a_flags |= BCM_L3_IP6;

    rv = bcm_l3_intf_create(0, &intf);
    if(rv != 0){
        print_err("==>[Error] l3_intf_create fail, rv = %d!\r\n", rv);
        return rv;
    }
    *out_intf = intf.l3a_intf_id;

    return 0;
}

int sw_ip_static_route_l3_intf_del(int intf_id)
{
    int rv = 0;
    bcm_l3_intf_t     intf;

    bcm_l3_intf_t_init(&intf);
    intf.l3a_intf_id = intf_id;

    rv = bcm_l3_intf_delete(0, &intf);
    if(rv != 0){
        print_err("==>[Error] l3_intf_delete fail, rv = %d!\r\n", rv);
        return rv;
    }

    return 0;
}


int sw_ip_static_route_init(void)
{
    int rv = 0;

    //l3 init
    rv = bcm_l3_init(0);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] l3_init fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }

    //sc l3egressmode=0x1
    rv = bcm_switch_control_set(0, bcmSwitchL3EgressMode, 1);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] switch_control_set fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }

    return 0;
}


///////////////////////////////////////////
//cmd api

int sw_ip_static_route_set(char *data)
{
    int rv = EXIT_OK;
    sw_l3_route_msg_t *st = NULL;
    sw_staticRouteCfg_entry_t *p_staticRouteCfg;
    sw_staticRouteCfg_entry_t *staticRouteCfgEntry;
    sw_inbandCfg_entry_t *inbandCfgEntry;

    st = (sw_l3_route_msg_t *)data;
    p_staticRouteCfg = (sw_staticRouteCfg_entry_t *)st->msg;

    staticRouteCfgEntry = ts_searchStaticRouteCfgEntry_by_destIp_mask(p_staticRouteCfg->destIp, p_staticRouteCfg->mask);
    if(staticRouteCfgEntry)
        return SW_CORE_RT_STATIC_ROUTE_EXIST;

    inbandCfgEntry = ts_searchInbandCfgEntry_by_subnet(p_staticRouteCfg->nextHop);
    if(!inbandCfgEntry)
        return SW_CORE_RT_IP_TO_INBAND_VLAN_NOT_FOUND;

    staticRouteCfgEntry = ts_allocateStaticRouteCfgEntry();
    if(!staticRouteCfgEntry)
        return ERR_NO_RESOURCE;

    memcpy(staticRouteCfgEntry, p_staticRouteCfg, sizeof(sw_staticRouteCfg_entry_t));
    staticRouteCfgEntry->if_vlan = inbandCfgEntry->vid;
    staticRouteCfgEntry->intf = inbandCfgEntry->intf;
    ts_linkStaticRouteCfgEntry(staticRouteCfgEntry);

    return EXIT_OK;
}

int sw_ip_static_route_del_one(char *data)
{
    int rv = EXIT_OK;
    sw_l3_route_msg_t *st = NULL;
    sw_staticRouteCfg_entry_t *p_staticRouteCfg;
    sw_staticRouteCfg_entry_t *staticRouteCfgEntry;

    st = (sw_l3_route_msg_t *)data;
    p_staticRouteCfg = (sw_staticRouteCfg_entry_t *)st->msg;

    staticRouteCfgEntry = ts_searchStaticRouteCfgEntry_by_destIp_mask(p_staticRouteCfg->destIp, p_staticRouteCfg->mask);
    if(!staticRouteCfgEntry)
        return SW_CORE_RT_STATIC_ROUTE_NOT_EXIST;

    rv = sw_ip_static_route_l3_route_del_2(staticRouteCfgEntry->destIp, staticRouteCfgEntry->mask, 1);
    if(rv != 0){
        print_err("==>[Error] l3_route_del_2 fail, rv = %d!", rv);
        return rv;
    }

    ts_deleteStaticRouteCfgEntry(staticRouteCfgEntry);

    return EXIT_OK;
}

int sw_ip_static_route_del_all(char *data)
{
    int rv = EXIT_OK;
    sw_l3_route_msg_t *st = NULL;

    ts_deleteStaticRouteCfgEntryList();

    return EXIT_OK;
}

int sw_ip_static_route_get_all(int resp_mod, int cmd, char *data, int len)
{
    int rv = EXIT_OK;
    ipc_t rc = EXIT_OK;
    sw_l3_route_msg_t *st = NULL;
    sw_staticRouteCfg_table_t *p_staticRouteCfgTable, *p_staticRoute_shm;
    UINT8 temp = 0;
    TS_CORE_SHM_PARAM_DEFINE

    st = (sw_l3_route_msg_t *)data;

    TS_CORE_SHM_GET(st->key, sizeof(sw_staticRouteCfg_table_t), p_staticRoute_shm)

    p_staticRouteCfgTable = ts_sw_core_get_staticRouteCfgTable();
    memcpy(p_staticRoute_shm, p_staticRouteCfgTable, sizeof(sw_staticRouteCfg_table_t));

    TS_CORE_SHM_DETACH

    rv = ipc_ack(resp_mod, cmd, (unsigned char *)&temp, sizeof(UINT8), &rc);
    if(rv != EXIT_OK)
        print_err("==>[Error] rv = %d!", rv);

    return RT_HAS_SEND_ACK;
}

int sw_ip_static_route_get_arp_table(int resp_mod, int cmd, char *data, int len)
{
    int rv = EXIT_OK;
    ipc_t rc = EXIT_OK;
    sw_l3_route_msg_t *st = NULL;
    sw_arpTable_table_t *p_arpTableTable, *p_arpTable_shm;
    UINT8 temp = 0;
    TS_CORE_SHM_PARAM_DEFINE

    st = (sw_l3_route_msg_t *)data;

    TS_CORE_SHM_GET(st->key, sizeof(sw_arpTable_table_t), p_arpTable_shm)

    p_arpTableTable = ts_sw_core_get_arpTableTable();
    memcpy(p_arpTable_shm, p_arpTableTable, sizeof(sw_arpTable_table_t));

    TS_CORE_SHM_DETACH

    rv = ipc_ack(resp_mod, cmd, (unsigned char *)&temp, sizeof(UINT8), &rc);
    if(rv != EXIT_OK)
        print_err("==>[Error] rv = %d!", rv);

    return RT_HAS_SEND_ACK;
}

int sw_ip_static_route_arp_table_clear(char *data)
{
    int rv = EXIT_OK;
    sw_l3_route_msg_t *st = NULL;

    ts_deleteArpTableEntryList();

    return EXIT_OK;
}

sw_staticRouteV6Cfg_entry_t *ts_searchStaticRouteV6CfgEntry_by_destIp_mask(struct in6_addr destIp, UINT32 prefixlen)
{
    UINT16 index, num = 0;

    for(index = 0, num = 0; index < TS_STATIC_ROUTE_MAX_NUM; index++){
        if(num >= g_staticRouteV6CfgTable.num)
            return NULL;
        if(TRUE != g_staticRouteV6CfgTable.entry[index].valid)
            continue;

        if(!memcmp(&g_staticRouteV6CfgTable.entry[index].destIp, &destIp, sizeof(destIp)) && g_staticRouteV6CfgTable.entry[index].prefixlen == prefixlen){
            return &g_staticRouteV6CfgTable.entry[index];
        }
        num++;
    }

    return NULL;
}

sw_staticRouteV6Cfg_entry_t *ts_allocateStaticRouteV6CfgEntry(void)
{
    UINT16 index;

    for(index = 0; index < TS_STATIC_ROUTE_MAX_NUM; index++){
        if(TRUE != g_staticRouteV6CfgTable.entry[index].valid){
            return &g_staticRouteV6CfgTable.entry[index];
        }
    }

    print_err("==>[Error] no resource");
    return NULL;
}

void ts_linkStaticRouteV6CfgEntry(sw_staticRouteV6Cfg_entry_t *staticRouteCfgEntry)
{
    staticRouteCfgEntry->valid = TRUE;
    g_staticRouteV6CfgTable.num++;

}

void ts_clearStaticRouteV6CfgEntry(sw_staticRouteV6Cfg_entry_t *staticRouteCfgEntry)
{
    memset(staticRouteCfgEntry, 0x00, sizeof(sw_staticRouteV6Cfg_entry_t));
}

void ts_deleteStaticRouteV6CfgEntry(sw_staticRouteV6Cfg_entry_t *staticRouteCfgEntry)
{
    if(FALSE == staticRouteCfgEntry->valid)
        return;
    
    ts_clearStaticRouteV6CfgEntry(staticRouteCfgEntry);
    if(g_staticRouteV6CfgTable.num > 0)
        g_staticRouteV6CfgTable.num--;

}

//l3 defip destroy IP=172.33.44.0 mask=255.255.255.0
int sw_ip6_static_route_l3_route_del(struct in6_addr destIp, UINT8 prefixlen)
{
    int rv = 0;
	int num, len, index;
	UINT8 mask;
    bcm_l3_route_t  info;

    bcm_l3_route_t_init(&info);
    
    memcpy(info.l3a_ip6_net, destIp.__in6_u.__u6_addr8, sizeof(bcm_ip6_t));
	
	num = prefixlen / 8;
	memset(info.l3a_ip6_mask, 0xFF, num);

	len = prefixlen % 8;
	for(mask=0, index=1; index<=len; index++){
		mask |= 0x1 << (8-index);
	}
	info.l3a_ip6_mask[num] = mask;
	info.l3a_flags |= BCM_L3_IP6;
	/**/
		print_warn("ip6_net:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X,ip6_mask:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X:%02X%02X",
			info.l3a_ip6_net[0],info.l3a_ip6_net[1],info.l3a_ip6_net[2],info.l3a_ip6_net[3],
			info.l3a_ip6_net[4],info.l3a_ip6_net[5],info.l3a_ip6_net[6],info.l3a_ip6_net[7],		
			info.l3a_ip6_net[8],info.l3a_ip6_net[9],info.l3a_ip6_net[10],info.l3a_ip6_net[11],
			info.l3a_ip6_net[12],info.l3a_ip6_net[13],info.l3a_ip6_net[14],info.l3a_ip6_net[15],
			info.l3a_ip6_mask[0],info.l3a_ip6_mask[1],info.l3a_ip6_mask[2],info.l3a_ip6_mask[3],
			info.l3a_ip6_mask[4],info.l3a_ip6_mask[5],info.l3a_ip6_mask[6],info.l3a_ip6_mask[7],
			info.l3a_ip6_mask[8],info.l3a_ip6_mask[9],info.l3a_ip6_mask[10],info.l3a_ip6_mask[11],
			info.l3a_ip6_mask[12],info.l3a_ip6_mask[13],info.l3a_ip6_mask[14],info.l3a_ip6_mask[15]);
	/**/

    rv = bcm_l3_route_delete(0, &info);
    if(rv != 0){
        print_err("==>[Error] l3_route_delete fail, rv = %d!", rv);
        return rv;
    }

    return 0;
}

void ts_deleteStaticRouteV6CfgEntryList(void)
{
    int rv = 0;
    sw_staticRouteV6Cfg_entry_t *staticRouteCfgEntry;
    UINT16 index, num = 0, total_num;

    total_num = g_staticRouteV6CfgTable.num;
    
    for(index = 0, num = 0; index < TS_STATIC_ROUTE_MAX_NUM; index++){
        if(num >= total_num)
            return NULL;

        staticRouteCfgEntry = &g_staticRouteV6CfgTable.entry[index];
        if(TRUE != staticRouteCfgEntry->valid)
            continue;

        rv = sw_ip6_static_route_l3_route_del_2(staticRouteCfgEntry->destIp, staticRouteCfgEntry->prefixlen, staticRouteCfgEntry->nextHop, staticRouteCfgEntry->if_vlan, 1);
        if(rv != 0){
			print_err("==>[Error] l3_route_del_2 fail");
            //print_err("==>[Error] l3_route_del_2 fail, destIp = 0x%08x, mask = 0x%08x, rv = %d!", staticRouteCfgEntry->destIp, staticRouteCfgEntry->prefixlen, rv);
            continue;
        }
        ts_deleteStaticRouteV6CfgEntry(staticRouteCfgEntry);

        num++;
    }

}



int sw_ip6_static_route_set(char *data)
{
	int rv = EXIT_OK;
	sw_l3_route_msg_t *st = NULL;
	sw_staticRouteV6Cfg_entry_t *p_staticRouteCfg;
	sw_staticRouteV6Cfg_entry_t *staticRouteCfgEntry;
	sw_inbandCfg_entry_t *inbandCfgEntry;
	UINT8 ipbuf[48]={0};
	
	st = (sw_l3_route_msg_t *)data;
	p_staticRouteCfg = (sw_staticRouteV6Cfg_entry_t *)st->msg;

	staticRouteCfgEntry = ts_searchStaticRouteV6CfgEntry_by_destIp_mask(p_staticRouteCfg->destIp, p_staticRouteCfg->prefixlen);
	if(staticRouteCfgEntry)
		return SW_CORE_RT_STATIC_ROUTE_EXIST;

	//print_err("destIp=%s, nextHop=%s", inet_ntop(AF_INET6, &p_staticRouteCfg->destIp, ipbuf, sizeof(ipbuf)), inet_ntop(AF_INET6, &p_staticRouteCfg->nextHop, ipbuf, sizeof(ipbuf)));
	inbandCfgEntry = ts_searchInbandV6CfgEntry_by_subnet(p_staticRouteCfg->nextHop);
	if(!inbandCfgEntry)
		return SW_CORE_RT_IP_TO_INBAND_VLAN_NOT_FOUND;
	//print_err("after searchInband,IP=%s/%hhu,subnetmask=%s/%hhu",inet_ntop(AF_INET6, &inbandCfgEntry->ip6_addr, ipbuf, sizeof(ipbuf)), inbandCfgEntry->prefixlen, inet_ntop(AF_INET6, &p_staticRouteCfg->nextHop, ipbuf, sizeof(ipbuf)), inbandCfgEntry->prefixlen);
	staticRouteCfgEntry = ts_allocateStaticRouteV6CfgEntry();
	if(!staticRouteCfgEntry)
		return ERR_NO_RESOURCE;

	memcpy(staticRouteCfgEntry, p_staticRouteCfg, sizeof(sw_staticRouteV6Cfg_entry_t));
	staticRouteCfgEntry->if_vlan = inbandCfgEntry->vid;
	staticRouteCfgEntry->intf = inbandCfgEntry->intf;
	ts_linkStaticRouteV6CfgEntry(staticRouteCfgEntry);

	//print_err("sw_ip6_static_route_set success,num=%d,valid=%d",g_staticRouteV6CfgTable.num, staticRouteCfgEntry->valid);

	return EXIT_OK;
}

int sw_ip6_static_route_del_one(char *data)
{
	int rv = EXIT_OK;
	sw_l3_route_msg_t *st = NULL;
	sw_staticRouteV6Cfg_entry_t *p_staticRouteCfg;
	sw_staticRouteV6Cfg_entry_t *staticRouteCfgEntry;

	st = (sw_l3_route_msg_t *)data;
	p_staticRouteCfg = (sw_staticRouteV6Cfg_entry_t *)st->msg;

	staticRouteCfgEntry = ts_searchStaticRouteV6CfgEntry_by_destIp_mask(p_staticRouteCfg->destIp, p_staticRouteCfg->prefixlen);
	if(!staticRouteCfgEntry)
		return SW_CORE_RT_STATIC_ROUTE_NOT_EXIST;

	rv = sw_ip6_static_route_l3_route_del_2(staticRouteCfgEntry->destIp, staticRouteCfgEntry->prefixlen, staticRouteCfgEntry->nextHop, staticRouteCfgEntry->if_vlan, 1);
	if(rv != 0){
		print_err("==>[Error] l3_route_del_2 fail, rv = %d!", rv);
		return rv;
	}

	ts_deleteStaticRouteV6CfgEntry(staticRouteCfgEntry);

	return EXIT_OK;
}

int sw_ip6_static_route_del_all(char *data)
{
	int rv = EXIT_OK;
	sw_l3_route_msg_t *st = NULL;

	ts_deleteStaticRouteV6CfgEntryList();

	return EXIT_OK;
}


int sw_ip6_static_route_get_all(int resp_mod, int cmd, char *data, int len)
{
	int rv = EXIT_OK;
	ipc_t rc = EXIT_OK;
	sw_l3_route_msg_t *st = NULL;
	sw_staticRouteV6Cfg_table_t *p_staticRouteCfgTable, *p_staticRoute_shm;
	UINT8 temp = 0;
	TS_CORE_SHM_PARAM_DEFINE

	st = (sw_l3_route_msg_t *)data;

	TS_CORE_SHM_GET(st->key, sizeof(sw_staticRouteV6Cfg_table_t), p_staticRoute_shm)

	p_staticRouteCfgTable = ts_sw_core_get_staticRouteV6CfgTable();
	memcpy(p_staticRoute_shm, p_staticRouteCfgTable, sizeof(sw_staticRouteV6Cfg_table_t));

	TS_CORE_SHM_DETACH

	rv = ipc_ack(resp_mod, cmd, (unsigned char *)&temp, sizeof(UINT8), &rc);
	if(rv != EXIT_OK)
		print_err("==>[Error] rv = %d!", rv);

	return RT_HAS_SEND_ACK;
}


/*
**write route table(ospf) 
**from g_zebraRouteCfgTable to file(l3_route_list.json)
*/
int sw_get_l3_route_all_json(char jsonfile[])
{
    int rv = 0, i = 0, num = 0, show_num = 0;
    db_ptr d = NULL, obj = NULL;
    sw_zebraRouteCfg_table_t *p_ospfrt;
		
		u_char tab_num;
    u_char dstip[18];
    u_char mask[18];
    u_char nhop[18];
		u_char ifvlan[4];
		u_char status[8];

		/*check the ospf route empty or not*/
		p_ospfrt = ts_sw_core_get_zebraRouteCfgTable();
		PRINT_LOG(PRINT_VAL, "jsonfile=%s ", jsonfile);
		PRINT_LOG(PRINT_VAL, "p_ospfrt->num=%d", p_ospfrt->num);
		if(!p_ospfrt->num){
			print_err("there is noe route in ospf.");
			return RT_OK;
		}		
		
    d = db_new_array();

		/*write a routing table to l3_route_list_info.xxx 
		**from g_zebraRouteCfgTable
		*/
    for(i = 1; i <= p_ospfrt->num; i++){
				if(!p_ospfrt->entry[i-1].if_vlan)
            continue;

        obj = db_new_obj();

        db_add_int_item(obj, "index", &i);
        
        memset(dstip, 0x00, sizeof(dstip));
        PARSE_ULONG_COMMAND_PARAMETER_2_IP_STRING(dstip, p_ospfrt->entry[i-1].destIp);
        db_add_string_item(obj, "dstip", dstip);
        
        memset(mask, 0x00, sizeof(mask));
        PARSE_ULONG_COMMAND_PARAMETER_2_IP_STRING(mask, p_ospfrt->entry[i-1].mask);
        db_add_string_item(obj, "mask", mask);
        
        memset(nhop, 0x00, sizeof(nhop));
        PARSE_ULONG_COMMAND_PARAMETER_2_IP_STRING(nhop, p_ospfrt->entry[i-1].nextHop);
        db_add_string_item(obj, "nexthop", nhop);

        memset(ifvlan, 0x00, sizeof(ifvlan));
				sprintf(ifvlan, "%d", p_ospfrt->entry[i-1].if_vlan);
        db_add_string_item(obj, "ifvlan", ifvlan);

        memset(status, 0x00, sizeof(status));
				snprintf(status, 8, "%s", 
					p_ospfrt->entry[i-1].status==TRUE?"active":"inactive");
        db_add_string_item(obj, "status", status);

        db_array_add(d, obj);
    }
    
    rv = db_save_tmpfile(d, JSON_FILE_L3_ROUTE_LIST, jsonfile);
    if(!rv){
        print_debug("pon adaptor filename=%s", jsonfile);
    }else{
        //memset(onu->msg, 0x0, sizeof(onu->msg));
    }
    //print_debug("pon adaptor filename=%s", jsonfile);
    db_delete(d);
    return RT_OK;
}


ipc_t sw_l3_route_cmd(int resp_mod, int cmd, char *data, int len)
{
    int rv = EXIT_OK;
    ipc_t rc = IPC_OK;
    sw_l3_route_msg_t *st = NULL;

    st = (sw_l3_route_msg_t *)data;

    if(len != sizeof(sw_l3_route_msg_t)){
        print_err(" unknown length, %d!", len);
        return IPC_ERR_LEN;
    }
	
    switch(st->action){
        case CMD_SWITCH_L3_ROUTE_SET:
            rv = sw_ip_static_route_set(data);
            break;
        case CMD_SWITCH_L3_ROUTE_SINGLE_DEL:
            rv = sw_ip_static_route_del_one(data);
            break;
        case CMD_SWITCH_L3_ROUTE_ALL_DEL:
            rv = sw_ip_static_route_del_all(data);
            break;
        case CMD_SWITCH_L3_ROUTE_ALL_SHOW:
            rv = sw_ip_static_route_get_all(resp_mod, cmd, data, len);
            break;
        case CMD_SWITCH_L3_ROUTE_SHOW_ARP_TABLE:
            rv = sw_ip_static_route_get_arp_table(resp_mod, cmd, data, len);
            break;
        case CMD_SWITCH_L3_ROUTE_ARP_TABLE_CLEAR:
            rv = sw_ip_static_route_arp_table_clear(data);
            break;
        case CMD_SWITCH_ZEBRA_ROUTE_ALL_SHOW:
            rv = sw_zebra_route_get_all(resp_mod, cmd, data, len);
            break;
        case CMD_SWITCH_ZEBRA_ROUTE_DEL_ONE:
            rv = sw_zebra_route_del_one(data);
            break;
        case CMD_SWITCH_ZEBRA_ROUTE_DEL_ALL:
            rv = sw_zebra_route_del_all(data);
            break;
		case CMD_SWITCH_L3_ROUTE6_SET:
            rv = sw_ip6_static_route_set(data);
            break;
        case CMD_SWITCH_L3_ROUTE6_SINGLE_DEL:
            rv = sw_ip6_static_route_del_one(data);
            break;
        case CMD_SWITCH_L3_ROUTE6_ALL_DEL:
            rv = sw_ip6_static_route_del_all(data);
            break;
        case CMD_SWITCH_L3_ROUTE6_ALL_SHOW:
            rv = sw_ip6_static_route_get_all(resp_mod, cmd, data, len);
            break;
        case CMD_SWITCH_ZEBRA_ROUTE6_ALL_SHOW:
            rv = sw_zebra_route_ip6_get_all(resp_mod, cmd, data, len);
            break; 
        case CMD_SWITCH_L3_ROUTE_ALL_JSON:
			rc = sw_get_l3_route_all_json(st->msg);
			ipc_ack(resp_mod, cmd, (u8_t *)st, sizeof(sw_l3_route_msg_t), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
        default:
            print_debug("==> unknown command, %d!", st->action);
            break;
    }

    return rv;
}


#endif
/*ended of mandy @20190505*/



