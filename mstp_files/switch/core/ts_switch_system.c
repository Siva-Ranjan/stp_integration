/*
	create by bert.lee @20181203
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include "syscall.h"
#include <pthread.h>

#include <signal.h>
#include <time.h>
#include <errno.h>
#include <paths.h>


#include <netdb.h> // struct addrinfo

#include <sys/syscall.h>
#include <sys/resource.h>
#include <sys/ioctl.h>

#include <sys/types.h> // needed for socket(), uint8_t, uint16_t, uint32_t
#include <sys/socket.h> // needed for socket()
#include <sys/prctl.h>
#include <sys/param.h>

#include <sys/wait.h>

#include <netinet/in.h> // IPPROTO_ICMP, INET_ADDRSTRLEN
#include <netinet/ip.h> // struct ip and IP_MAXPACKET (which is 65535)
#include <netinet/ip_icmp.h> // struct icmp, ICMP_ECHO
#include <arpa/inet.h> // inet_pton() and inet_ntop()
#include <sys/ioctl.h> // macro ioctl is defined
#include <bits/ioctls.h> // defines values for argument "request" of ioctl.
#include <net/if.h> // struct ifreq
#include <ifaddrs.h>

#include <linux/if_ether.h> // ETH_P_IP = 0x0800, ETH_P_IPV6 = 0x86DD
#include <linux/if_packet.h> // struct sockaddr_ll (see man 7 packet)
#include <net/ethernet.h>
#include <net/route.h> 

//#include <dhcp/ts_dhcp.h>
#include <log.h>

#include <dhcp/ts_dhcpGlobal.h>

extern ts_dhcp_global_config 			g_ts_DhcpGlobalConfig;


//added by bert.lee @20181207
int ts_ipstr_to_numeric (const char* _str, int * _addr)
{      
	const char* index;     
 	unsigned char* addr = (unsigned char*) _addr;     
 	int isnumeric = 1;      
	int i = 3;     
 	*_addr = 0;            
 	index = _str;       
	while  ((*index) && (isnumeric)) 
 	{             
 		if (isdigit  ((unsigned char) *index))                    
  			addr [i] = addr [i] * 10 + (*index  - '0');  
		// big-endian               
		else if (*index == '.') 
		{                     
			 i --;                      
			if (i == -1) 
			isnumeric = 0;              
 		} 
		else                      
			 isnumeric = 0;              
			 index ++;       
	}              
		 if (isnumeric && i)  return -1;   // error       
		 if (isnumeric)  return 0; // successful 

}


/******************************************************************
ts_sysHWAddrGet
ifname
macAddr
******************************************************************/
int ts_sysHWAddrGet(char *ifname, unsigned char *macAddr)
{
    struct ifreq ifreq;
    int sock;
	//struct sockaddr_in *psLocalAddr;
	//char *interface_0 = "br0";
	//char *tmpIpAddr = NULL;
	
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0)     
    {
        printf("open sock error.\n");
        return TS_SYS_CODE_ERROR;
    }
   memset(&ifreq,0,sizeof(ifreq));
	snprintf(ifreq.ifr_name,sizeof(ifreq.ifr_name), "%s",ifname);
    if (ioctl(sock, SIOCGIFHWADDR, &ifreq) < 0)
    {
        close(sock);
        return TS_SYS_CODE_ERROR;
    }
    macAddr[0] = ifreq.ifr_hwaddr.sa_data[0];
    macAddr[1] = ifreq.ifr_hwaddr.sa_data[1] & 0x000000ff;
    macAddr[2] = ifreq.ifr_hwaddr.sa_data[2];
    macAddr[3] = (ifreq.ifr_hwaddr.sa_data[3]<<24)>>24;
    macAddr[4] = ifreq.ifr_hwaddr.sa_data[4];
    macAddr[5] = ifreq.ifr_hwaddr.sa_data[5];

	//tmpIpAddr = (char *)inet_ntoa(psLocalAddr->sin_addr);
    close(sock);
    return TS_SYS_CODE_OK;
}

/******************************************************************
sysIPAddrSet
ifname
ipAddr
******************************************************************/
int sysIPAddrSet(char *ifName, char *ipAddr)
{
    struct ifreq ifreq;
    int sock;
    struct sockaddr_in localAddr;

    if (NULL == ipAddr || NULL == ifName)
    {
        return TS_SYS_CODE_ERROR;
    }

    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
        /*printf("open sock error.\n");*/
        return TS_SYS_CODE_ERROR;
    }
    strcpy(ifreq.ifr_name, &ifName[0]);

    memset(&localAddr, 0x00, sizeof(struct sockaddr_in));
    localAddr.sin_family = AF_INET;
    inet_aton(ipAddr, &localAddr.sin_addr);

    memcpy(&ifreq.ifr_addr, &localAddr, sizeof(struct sockaddr));

    if (ioctl(sock, SIOCSIFADDR, &ifreq) < 0)
    {
        /*printf("set ip address error.\n");*/
        close(sock);
        return TS_SYS_CODE_ERROR;
    }
    close(sock);
	
    return TS_SYS_CODE_OK;
}
/******************************************************************
tw_sysIPAddrGet
ifname
ipAddr
******************************************************************/
int ts_sysIPAddrGet( char *ifname, char *ipAddr)
{
    struct ifreq ifreq;
    int sock;
    struct sockaddr_in *psLocalAddr;
    char tmpIpAddr[20] = {0};
	//char *interface_0 = "br0";

    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
        return TS_SYS_CODE_ERROR;
    }
    memset(&ifreq,0,sizeof(ifreq));
	snprintf(ifreq.ifr_name,sizeof(ifreq.ifr_name), "%s",ifname);
    if (ioctl(sock, SIOCGIFADDR, &ifreq) < 0)
    {
        close(sock);
        return TS_SYS_CODE_ERROR;
    }

    psLocalAddr = (struct sockaddr_in *)&ifreq.ifr_addr;
   // tmpIpAddr = (char *)inet_ntoa(psLocalAddr->sin_addr);
	sprintf(tmpIpAddr,"%s",inet_ntoa(psLocalAddr->sin_addr));
	//printf("tmpIpAddr : %s \r\n",tmpIpAddr);
	
   strcpy(ipAddr, tmpIpAddr);

	//printf("tmpIpAddr : DDDDDD ipAddr %s \r\n",ipAddr);
  //

    close(sock);
    return TS_SYS_CODE_OK;
}

/******************************************************************
ts_sysNetMaskGet
ifname
ipAddr
******************************************************************/
int ts_sysNetMaskGet(char *ifname, char *netMask)
{
    struct ifreq ifreq;
    int sock;
    struct sockaddr_in *psLocalAddr;
    char tmpIpAddr[20] = {0};
	//char *interface_0 = "br0";
	
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
        return TS_SYS_CODE_ERROR;
    }
    memset(&ifreq,0,sizeof(ifreq));
	snprintf(ifreq.ifr_name,sizeof(ifreq.ifr_name), "%s",ifname);

    if (ioctl(sock, SIOCGIFNETMASK, &ifreq) < 0)
    {
        /*printf("get net mask error.\n");*/
        close(sock);
        return TS_SYS_CODE_ERROR;
    }
    psLocalAddr = (struct sockaddr_in *)&ifreq.ifr_addr;
   // tmpIpAddr = (char *)inet_ntoa(psLocalAddr->sin_addr);
   sprintf(tmpIpAddr,"%s",inet_ntoa(psLocalAddr->sin_addr));
    strcpy(netMask, tmpIpAddr);
	//diag_util_mprintf("tmpIpAddr : %s \r\n",tmpIpAddr);
    close(sock);
	
    return TS_SYS_CODE_OK;
}

#define CHECKTIMEOUT		1	
static int fd1 = -1;
//static int fd0 = -1;

static int MaxFd = 0;
unsigned int g_checkTime = CHECKTIMEOUT;              /* in seconds, >= 2 */
fd_set rfds;

int ts_CreateArpSocketinit(void)
{
	if( (fd1 = socket(PF_PACKET,SOCK_RAW,htons(ETH_P_ARP)))<0)   //ETH_P_ALL
	{
		perror("socket() failed to get socket descriptor for using ioctl()");
		return(TS_SYS_CODE_ERROR);
	}
	return TS_SYS_CODE_OK;
}

int dhcpRelay_st = 0;

unsigned char ser_mac[6] = {0};
int rece_is = 0;

void ts_recvArpRelyPktMirror(void)
{
	static int fd9 = -1;
	int ret	= TS_SYS_CODE_OK; 
	int debug_i = 0;
	unsigned char buff_0[128] = {0};
	unsigned char src_mac[6] = {0};
	//unsigned char ser_mac[6] = {0};
	unsigned char src_ip[4] = {0};
	 char s_ipAddr[20] = {0};
	int src_ipAdd;
	
	ts_sysHWAddrGet("eth0", src_mac);
	print_debug("eth0_mac: %02x:%02x:%02x:%02x:%02x:%02x",src_mac[0],src_mac[1],\
		src_mac[2],src_mac[3],src_mac[4],src_mac[5]);

	ts_sysIPAddrGet("eth0", s_ipAddr);
    ts_ipstr_to_numeric(s_ipAddr, &src_ipAdd);
	src_ip[0] = src_ipAdd>>24;
	src_ip[1] = (src_ipAdd>>16) & 0xff;
	src_ip[2] = (src_ipAdd>>8)&0xff;
	src_ip[3] = src_ipAdd & 0xff;
	if((fd9 = socket(PF_PACKET, SOCK_RAW, htons(ETH_P_ARP)))<0)
	{
			perror("socket() failed");
			close(fd9);
			//continue;
	}
	
	while (1)
	{
		
		while((dhcpRelay_st = g_ts_DhcpGlobalConfig.dhcp_relay_st))
		{
			//count++;
			/*非阻塞*/
			rece_is = 0;
			if( -1 == (fcntl(fd9,F_SETFL,O_NONBLOCK)))
			{
				printf("Nonblock.\r\n");
			}
			
			memset(buff_0,0,sizeof(buff_0));
			
			 ret = recvfrom(fd9,buff_0,64,0,NULL,NULL);//接受网络数据 
			 if( ret == 0 )
			 {
				printf("socket{} recv succ.\r\n");
			 }
			 if( ret == -1 )
			 {
			 	continue;
			 }
			 //count++;
			 #if 1
			 printf("\r\n######################### ret = %d\r\n",ret);
			 printf("\r\nsrc_mac: %02x:%02x:%02x:%02x:%02x:%02x \r\n", src_mac[0],src_mac[1],src_mac[2],src_mac[3],src_mac[4],src_mac[5]);
			 printf("\r\n");
			 for(debug_i=0;debug_i<sizeof(ts_arpPktIPv4);debug_i++){
				printf(" %02x",buff_0[debug_i]);
				if(debug_i==15 || debug_i==31) printf("\r\n");
			}
			 printf("\r\n");
			 printf("\r\n#########################\r\n");
			 #endif
			 #if 1
			 if( (buff_0[0] == src_mac[0] && buff_0[1] == src_mac[1] && buff_0[2] == src_mac[2] &&
			 	buff_0[3] == src_mac[3] &&
			 	buff_0[4] == src_mac[4] &&
			 	buff_0[5] == src_mac[5]) )
			 {
			 	//printf("\r\nServer mac: %02x:%02x:%02x:%02x:%02x:%02x ,count = %d\r\n", buff_0[6],buff_0[7],buff_0[8],buff_0[9],buff_0[10],buff_0[11],count);
				ser_mac[0] = buff_0[6];
				ser_mac[1] = buff_0[7];
				ser_mac[2] = buff_0[8];
				ser_mac[3] = buff_0[9];
				ser_mac[4] = buff_0[10];
				ser_mac[5] = buff_0[11];
				rece_is = 1;
				close(fd9);	
				break;
			 }
			 #endif
		}
	} 
	
}

int ts_DhcpDiscoverSendArp(char *ifname,char *ser_ipaddr, char *ser_mac,int *receive_is,ts_uint32 egrPort)
{
	int datalen,frame_length,i=0,bytes;
	//char *interface_0 = "eth0";
	ts_arpPktIPv4 arp_pkt;
	unsigned char src_mac[6];
	 char s_ipAddr[20] = {0};
	int src_ipAdd;
	unsigned char ether_frame[128]={0},buff_0[128]={0};
	char data[72]={0};
	struct sockaddr_ll device;
	struct ifreq ifr;
    int ret;
	int time_t;
	unsigned int date_t;
	int debug_i = 0;
	int count = 0;
	int vlan_id;
	static int fd0 = -1;
	int rc = TS_SYS_CODE_OK;

	#if 0
	pthread_t   recv_arp_thread; 


	if (0 != pthread_create(&recv_arp_thread, NULL, (void*)ts_recvArpRelyPktMirror, (void*)NULL))
	{
			printf("pthread_create(dhcp_client_timer_pon7) failed.");
	}
	#endif
	
	memset(&arp_pkt,0,sizeof(ts_arpPktIPv4));
	//socket fd0
	if( (fd0 = socket(PF_PACKET,SOCK_RAW,htons(ETH_P_ALL)))<0)   //ETH_P_ARP ETH_P_ALL
	{
		perror("socket() failed to get socket descriptor for using ioctl()");
		return(TS_SYS_CODE_ERROR);
	}

	//strcmp()
//ifname mac get
	memset(&ifr,0,sizeof(ifr));
	snprintf(ifr.ifr_name,sizeof(ifr.ifr_name), "%s",ifname);

	if(ioctl(fd0,SIOCGIFHWADDR,&ifr)<0)
	{
		perror("ioctl() failed to get source Mac address");
		return(TS_SYS_CODE_ERROR);
		
	}

	close(fd0);

	memcpy(src_mac,ifr.ifr_hwaddr.sa_data,6);
	//printf("\r\n==>debug: Src mac(%s): %02x:%02x:%02x:%02x:%02x:%02x \r\n",ifr.ifr_name,src_mac[0],src_mac[1],
			//src_mac[2],src_mac[3],
			//src_mac[4],src_mac[5]);

//ifname ip get
   ts_sysIPAddrGet(ifname, s_ipAddr);
   ts_ipstr_to_numeric(s_ipAddr, &src_ipAdd);

   

	
	memset(&device, 0, sizeof(device));
	if((device.sll_ifindex = if_nametoindex(ifname)) == 0 )
	{
		perror("if_nametoindex() failed to obtain interce_0 index");
		return(TS_SYS_CODE_ERROR);
	}

	device.sll_family = AF_PACKET;
	memcpy(device.sll_addr,src_mac,6);

/*组装ARP报文*/
	 //fill dmac
	arp_pkt.dstMac[0] = 0xff; 
	arp_pkt.dstMac[1] = 0xff; 
	arp_pkt.dstMac[2] = 0xff; 
	arp_pkt.dstMac[3] = 0xff; 
	arp_pkt.dstMac[4] = 0xff; 
	arp_pkt.dstMac[5] = 0xff; 
	//memcpy(ether_frame, arp_pkt.dstMac, 6);
	
	//fill smac
	arp_pkt.srcMac[0] = src_mac[0];
	arp_pkt.srcMac[1] = src_mac[1];
	arp_pkt.srcMac[2] = src_mac[2];
	arp_pkt.srcMac[3] = src_mac[3];
	arp_pkt.srcMac[4] = src_mac[4];
	arp_pkt.srcMac[5] = src_mac[5];
	//memcpy(ether_frame+6, arp_pkt.srcMac, 6);

	arp_pkt.tpid = htons(0x8100);
	arp_pkt.vid	 = htons(0x0001);
	
	//etherType 0x0806
	arp_pkt.ethtype =htons(0x0806);
	//memcpy(ether_frame+16, arp_pkt.ethtype, 2);
	
	arp_pkt.hwtype	= htons(0x0001);
	//memcpy(ether_frame+18, arp_pkt.hwtype, 2);
	
	arp_pkt.protype = htons(0x0800);
	//memcpy(ether_frame+20, arp_pkt.protype, 2);
	
	arp_pkt.hwsize  = 0x6;
	//memcpy(ether_frame+22, arp_pkt.hwsize, 1);

	arp_pkt.prosize = 0x4;
	
	arp_pkt.opcode  = htons(0x0001);    //request
	//memcpy(ether_frame+23, arp_pkt.opcode, 1);
	
	arp_pkt.send_mac[0]	= src_mac[0];
	arp_pkt.send_mac[1]	= src_mac[1];
	arp_pkt.send_mac[2]	= src_mac[2];
	arp_pkt.send_mac[3]	= src_mac[3];
	arp_pkt.send_mac[4]	= src_mac[4];
	arp_pkt.send_mac[5]	= src_mac[5];
	//memcpy(ether_frame+24, arp_pkt.srcMac, 6);
	arp_pkt.send_ip[0] = src_ipAdd>>24;
	arp_pkt.send_ip[1] = (src_ipAdd>>16) & 0xff;
	arp_pkt.send_ip[2] = (src_ipAdd>>8)&0xff;
	arp_pkt.send_ip[3] = src_ipAdd & 0xff;
	//memcpy(ether_frame+30, arp_pkt.send_ip, 4);
	//printf("\r\n debug==> %d.%d.%d.%d \r\n ",arp_pkt.send_ip[0],arp_pkt.send_ip[1],arp_pkt.send_ip[2],arp_pkt.send_ip[3]);
	
	//arp_pkt.targ_mac
	arp_pkt.targ_ip[0]	= ser_ipaddr[0];
	arp_pkt.targ_ip[1]	= ser_ipaddr[1];
	arp_pkt.targ_ip[2]	= ser_ipaddr[2];
	arp_pkt.targ_ip[3]	= ser_ipaddr[3];
	
    frame_length = sizeof(ts_arpPktIPv4);
	
	memcpy(ether_frame, &arp_pkt, sizeof(ts_arpPktIPv4));
	
	int arpMode;
	rc = ts_ArpReplyforwardModeGet(&arpMode);
	if( rc!=TS_SYS_CODE_OK)
	{
		print_debug("Error: Get arpReplyMode faild. rc(%d)",rc);
	}
	
//send arp request pkt from cpu
	if( sizeof(ts_arpPktIPv4) < 64 )
	{
		for(debug_i=sizeof(ts_arpPktIPv4);debug_i<64;debug_i++)
		{
			ether_frame[debug_i] = 0x00;
		}
	}
	char *sh_cmd[256]={0};
	char prt_str[64]={0};
	ts_uint32 dport_id; //dport_id = 0xbe00000(8008) 0x758000000(8010)
	u8_t tx_data[128] = {0};
	ts_uint8  temp_data[128] = {0};
	
	dport_id = if_panel_to_sw(egrPort);
	dport_id = 0x1<<dport_id;	
	//sprintf(prt_str,"ge%d",egrPort-1);

	for( i=0; i<64; i++ )
	{
		sprintf(temp_data,"%02x" , ether_frame[i]);
		//printf(" %s",temp_data);
		strcat(tx_data,temp_data);
	}
	sprintf(sh_cmd, "tx 1 TXUnit=0 PortBitMap=0x%x UntagBitMap=0x%x DATA=%s"
							, dport_id, dport_id,tx_data);
	print_debug("==>>arpMode(%d),dport_id(0x%x), sh_cmd(%s) \r\n",dport_id,arpMode,sh_cmd);
	
	#if 0
	if((bytes = sendto(fd0,ether_frame,frame_length,0,(struct sockaddr *)&device,sizeof(device)))<= 0)
	{
		    printf("sendto() failed! \r\n");
			//return(EXIT_FAILURE);
	}
	#endif
	
	//printf("\r\nts_DhcpDiscoverSendArp==> count==%d end!!!!!!!!!!!!!!!!!\r\n",count);
   return TS_SYS_CODE_OK;
}


/*****************************************************************************
  get ifname ipv6 addr & netmask
  cat /proc/net/if_inet6
  ip -6 route show dev eth0
*******************************************************************************/
int ts_cale_prefix_len(struct in6_addr *mask)
{
	int i = 0;
	int len = 0;
	int u = 0;

	for(i = 0; i < 16; i++)
	{
		u = mask->s6_addr[i];
		if(ffs(u) > 0)
		{
			len += 9 - ffs(u);
		}
		else
		{
			break;
		}
	}

	return len;
}

/*
	struct sockaddr_in6 *list = malloc(16 * sizeof(struct sockaddr_in6));
    get_if_addr6("eth0", list, 16);
*/
int ts_get_if_addr6(char *ifname, struct sockaddr_in6 *list, int len)
{	
	struct ifaddrs *ifaddr, *ifa;	
	int cnt = 0;
	char ip_str[64];

	if(!ifname || !list || !len)
		return 0;

	if (-1 == getifaddrs(&ifaddr))
	{
		perror("getifaddrs");
		return; 
	}

	for(ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) 
	{		
		if(ifa->ifa_name && !strcmp(ifa->ifa_name, ifname) &&
				ifa->ifa_addr && ifa->ifa_addr->sa_family == AF_INET6)
		{	
			if(cnt > len)
				break;
			memcpy(&list[cnt], ifa->ifa_addr, sizeof(struct sockaddr_in6));
			inet_ntop(AF_INET6, &list[cnt].sin6_addr, ip_str, sizeof(ip_str));
			printf("%s [%d] %s\n", ifname, cnt, ip_str);
			int i = 0;
			for(i =0 ; i < 16; i++)
			{
				printf("%02x ",  (((struct sockaddr_in6*)(ifa->ifa_netmask))->sin6_addr).s6_addr[i] );
			}
			printf("\n");
			printf("mask len: %d\n", ts_cale_prefix_len(&((struct sockaddr_in6*)(ifa->ifa_netmask))->sin6_addr));
			inet_ntop(AF_INET6, &((struct sockaddr_in6*)(ifa->ifa_netmask))->sin6_addr, ip_str, sizeof(ip_str));
			printf("%s [%d] %s [netmask]\n", ifname, cnt, ip_str);
			cnt++;
		}
	}	
	freeifaddrs(ifaddr);	  
	return cnt;
}


