/*
 * FileName:         -sw_band.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           -,  Date: 2018-03-20
 * 
 */



#include <app_types.h>
#include <ipc_global.h>
#include <port_parse.h>
#include <log.h>
#include <app_global.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <netinet/ip.h>


#include <bcm/knet.h>
#include <bcm/switch.h>
#include <bcm/types.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <string.h>

#include <sw_bound.h>
#include <switch.h>

#include <switch_err.h>
#include <sw_l3_route.h>
#include <err.h>	//added by mandy @20190426
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <tsapp_macros.h>
#include "ts_config.h"

extern switch_mng g_switch_data;
switch_mgmt_config	g_gpb_sw_mgmt_cfg;
extern sw_l3_route_cfg_t g_l3_route_cfg[4];

static int _ioctl_fd = -1;
static int _ioctl_net_fd = -1;  /*for bcm net ioctl*/
/* Module Information */
#define IOCTL_DEVICE_NAME  "/dev/linux-bcm-ioctl"
#define IOCTL_MODULE_MAJOR 138
#define IOCTL_MODULE_MINOR 0
#define IOCTL_MODULE_NAME      "linux-bcm-ioctl"

int g_ip6_addr_added = 0;

extern struct in6_addr ts_ipv6_subnet_calc(struct in6_addr ipAddr, UINT8 prefixlen);

unsigned long sw_get_mgmt_cfg_outband_ip_addr(void)
{
	return g_gpb_sw_mgmt_cfg.outband_ip;
}

unsigned long sw_get_mgmt_cfg_outband_netmask(void)
{
	return g_gpb_sw_mgmt_cfg.outband_netmask;
}

unsigned long sw_get_mgmt_cfg_outband_gw_addr(void)
{
	return g_gpb_sw_mgmt_cfg.gateway;
}

int sw_set_mgmt_cfg_outband_ip_addr(unsigned long ipaddr)
{
	g_gpb_sw_mgmt_cfg.outband_ip = ipaddr;
}

int sw_set_mgmt_cfg_outband_gw_addr(unsigned long ipaddr)
{
	g_gpb_sw_mgmt_cfg.gateway = ipaddr;
}

int sw_set_mgmt_cfg_outband_netmask(unsigned long netmask)
{
	g_gpb_sw_mgmt_cfg.outband_netmask = netmask;
}

int bcm_net_device_open(void)
{ 
	if (_ioctl_net_fd >= 0) {
		return _ioctl_net_fd;
	}

	if ((_ioctl_net_fd = open(NET_IOCTL_DEVICE_NAME, O_RDWR | O_SYNC | O_DSYNC | O_RSYNC)) < 0) {
		perror("open /dev/linux-bcm-net");
		return E_open_error;
	}	
	
	return _ioctl_net_fd;
}


int bcm_net_ioctl_manage_vlan(unsigned int *input)  /*for inband vlan modify*/
{
	E_values_t rv = E_NONE;
	
	if(bcm_net_device_open() < 0)
		return E_open_error;
	if ((rv = ioctl(_ioctl_net_fd, BCM_NET_IOCTL_VLAN, input)) < 0) {
		printf("ioctl BCM_NET_IOCTL_VLAN failed !\n");
		rv = E_ioctl_error;
	}
	return rv;
}

int sw_bcm_management_vlan_config(unsigned int vlanid) 
{
	int rv;
	unsigned int data;
	data = vlanid;
	rv = bcm_net_ioctl_manage_vlan(&data);
	if (rv != 0) {
		return -1;
	} else {
		return 0;
	}
}

int cli_ioctl_bcm_vlan(args_t *input)
{
	E_values_t rv = E_NONE;
	
	if(user_ioctl_device_open() < 0)
		return E_open_error;
	if ((rv = ioctl(_ioctl_fd, BCM_IOCTL_VLAN, input)) < 0) {
		printf("ioctl BCM_IOCTL_VLAN failed !\n");
		rv = E_ioctl_error;
	}
	//printf("rv: %d\n", rv);   // return is OK.
	return rv;
}

int user_ioctl_device_open(void)
{ 
    if (_ioctl_fd >= 0) {
		return _ioctl_fd;
    }

    if ((_ioctl_fd = open(IOCTL_DEVICE_NAME, O_RDWR | O_SYNC | O_DSYNC | O_RSYNC)) < 0) {
    //if ((_ioctl_fd = open("/dev/linux-bcm-diag-full", O_RDWR | O_SYNC | O_DSYNC | O_RSYNC)) < 0) {
		perror("open /dev/linux-bcm-ioctl");
		return E_open_error;
    }	
    
    return _ioctl_fd;
}

int user_ioctl_device_close(void)
{
    close(_ioctl_fd);
    return E_NONE;
}

int bcm_add_cpu_to_vlan(unsigned int vid)
{
	args_t args;
	char vidStr[32];
	char cpuStr[32];
	int rv;

	strcpy(args.a_buffer, "vlan");
	args.a_cmd = "VLAN";
	args.a_arg = 1;
	args.a_argc = 4;

	args.a_argv[0] = "vlan";
	args.a_argv[1] = "add";

	sprintf(vidStr, "%d", vid);
	args.a_argv[2] = vidStr;

	strcpy(cpuStr, "pbm=CPU");
	args.a_argv[3] = cpuStr;

	rv = cli_ioctl_bcm_vlan(&args);
	if (rv != 0)
		return EXIT_ERR;
	else 
		return 0;
	
}


//Add by sammy@2018/7/19
int cli_ioctl_bcm_macast_config(args_t *input)
{
	E_values_t rv = E_NONE;
	
	if(user_ioctl_device_open() < 0)
		return E_open_error;
	
	if (ioctl(_ioctl_fd, BCM_MCAST_PROC, input) < 0) {
		printf("ioctl BCM_MCAST_PROC failed !\n");
		rv = E_ioctl_error;
	}
	return rv;
}


unsigned long sw_get_mgmt_cfg_inband_ip_addr(void)
{
	return g_gpb_sw_mgmt_cfg.inband_ip;
}




void sw_set_mgmt_cfg_inband_ip_addr(unsigned long ip_addr)
{
	g_gpb_sw_mgmt_cfg.inband_ip = ip_addr;

	return;
}


unsigned long sw_get_mgmt_cfg_inband_netmask(void)
{
	return g_gpb_sw_mgmt_cfg.inband_netmask;
}

void sw_set_mgmt_cfg_inband_netmask(unsigned long netmask)
{
	 g_gpb_sw_mgmt_cfg.inband_netmask = netmask;
}
 
void sw_set_mgmt_cfg_mac_addr(sw_mac_addr_t mac_addr)
{
	unsigned int i;

	for (i = 0; i < BYTES_IN_MAC_ADDRESS; i++) {
		g_gpb_sw_mgmt_cfg.mac_addr[i] = mac_addr[i];
	}
	return;
}

void sw_set_mgmt_cfg_mgmt_vlan(unsigned int vlan_id)
{
	g_gpb_sw_mgmt_cfg.mgmt_vlan = vlan_id; 
}

bool sw_check_vlan_exist(unsigned int vid) 
{
	if(SW_DEFAULT_VLAN_ID == vid)
	{
//		printf("11\n");
		return TRUE;
	}
	if((SW_MIN_VLAN_ID -1 > vid)||(SW_MAX_VLAN_ID + 1 < vid))
	{	
//		printf("22\n");
		return FALSE;
	}
	if(g_switch_data.vlan.vlan_tab[vid - 1].state == SWITCH_VLAN_HOLD)
	{	
//		printf("33\n");
		return TRUE;
	}
	//if(ZON_SW_RESERVE_VLAN_ID == vid)
	//	return TRUE;

	
	return FALSE;

}


void eth_ge_mac_get()
{
#define MAXINTERFACES 16
    int fd, interface;
    struct ifreq buf[MAXINTERFACES];
    struct ifconf ifc;
    char mac[32] = {0};
 
    if((fd = socket(AF_INET, SOCK_DGRAM, 0)) >= 0)
    {
        int i = 0;
        ifc.ifc_len = sizeof(buf);
        ifc.ifc_buf = (caddr_t)buf;
        if (!ioctl(fd, SIOCGIFCONF, (char *)&ifc))
        {
            interface = ifc.ifc_len / sizeof(struct ifreq);
            PRINT_LOG(PRINT_VAL, "interface num is %d", interface);
            while (i < interface)
            {
                PRINT_LOG(PRINT_VAL, "net device %s", buf[i].ifr_name);
                if (!(ioctl(fd, SIOCGIFHWADDR, (char *)&buf[i])))
                {
                    sprintf(mac, "%02X:%02X:%02X:%02X:%02X:%02X",
                        (unsigned char)buf[i].ifr_hwaddr.sa_data[0],
                        (unsigned char)buf[i].ifr_hwaddr.sa_data[1],
                        (unsigned char)buf[i].ifr_hwaddr.sa_data[2],
                        (unsigned char)buf[i].ifr_hwaddr.sa_data[3],
                        (unsigned char)buf[i].ifr_hwaddr.sa_data[4],
                        (unsigned char)buf[i].ifr_hwaddr.sa_data[5]);
                   PRINT_LOG(PRINT_VAL, "HWaddr %s", mac);
                }
                
								#if 0
								if(!strncmp(buf[i].ifr_name, "eth.ge1", strlen("eth.ge1"))){

									memcpy(&g_l3_route_cfg[0].eth_addr, &buf[i].ifr_hwaddr.sa_data, sizeof(bcm_mac_t));
									//PRINT_LOG(PRINT_VAL, "there is no virtual network interface");									
								}else if(!strncmp(buf[i].ifr_name, "eth.ge2", strlen("eth.ge2"))){

									memcpy(&g_l3_route_cfg[1].eth_addr, &buf[i].ifr_hwaddr.sa_data, sizeof(bcm_mac_t));

								}else if(!strncmp(buf[i].ifr_name, "eth.ge3", strlen("eth.ge3"))){

									memcpy(&g_l3_route_cfg[2].eth_addr, &buf[i].ifr_hwaddr.sa_data, sizeof(bcm_mac_t));
									
								}else if(!strncmp(buf[i].ifr_name, "eth.ge4", strlen("eth.ge4"))){
									memcpy(&g_l3_route_cfg[3].eth_addr, &buf[i].ifr_hwaddr.sa_data, sizeof(bcm_mac_t));
								}else{
									/*there is no virtual network interface*/
									PRINT_LOG(PRINT_VAL, "there is no virtual network interface for eth.ge");
								}

								#endif

								if(
!strncmp(buf[i].ifr_name, "eth0", strlen("eth0")))
								{
									memcpy(&g_l3_route_cfg[0].eth_addr, &buf[i].ifr_hwaddr.sa_data, sizeof(bcm_mac_t));
									memcpy(&g_l3_route_cfg[1].eth_addr, &buf[i].ifr_hwaddr.sa_data, sizeof(bcm_mac_t));
									memcpy(&g_l3_route_cfg[2].eth_addr, &buf[i].ifr_hwaddr.sa_data, sizeof(bcm_mac_t));
									memcpy(&g_l3_route_cfg[3].eth_addr, &buf[i].ifr_hwaddr.sa_data, sizeof(bcm_mac_t));
								}
                
                PRINT_LOG(PRINT_VAL, "");
                i++;
            }
        }
    }

}
 




int sw_vlan_inband_ipaddr_init()
{

	int unit = 0;
	int rv = 0;
	int netif_id = 1;
	rv = bcm_knet_netif_destroy(unit, netif_id);
	if(rv)
		print_err("init netif failed.\n");

	return 0;
}

int sw_knet_netif_filter_vlan_init()
{
	
	/*eth.ge1 0xEC,0x79,0xF2,0xFF,0xEE,0xF2*/
	sh_process_command(0, "knetctrl netif create Port=ge10 vlan=1 RCPU=no ifname=eth.ge1");
	sh_process_command(0, "knetctrl filter create desttype=netif destid=1 striptag=1");

	/*eth.ge2 0xEC,0x79,0xF2,0xFF,0xEE,0xF3*/
	sh_process_command(0, "knetctrl netif create Port=ge11 vlan=1 RCPU=no ifname=eth.ge2");
	sh_process_command(0, "knetctrl filter create desttype=netif destid=2 striptag=1");

	/*eth.ge2 0xEC,0x79,0xF2,0xFF,0xEE,0xF4*/
	sh_process_command(0, "knetctrl netif create Port=ge12 vlan=1 RCPU=no ifname=eth.ge3");
	sh_process_command(0, "knetctrl filter create desttype=netif destid=3 striptag=1");

	/*eth.ge2 0xEC,0x79,0xF2,0xFF,0xEE,0xF5*/
	sh_process_command(0, "knetctrl netif create Port=ge13 vlan=1 RCPU=no ifname=eth.ge4");
	sh_process_command(0, "knetctrl filter create desttype=netif destid=4 striptag=1");

	
	return 0;
}

int sw_knet_netif_filter_get(bcm_port_t portid, bcm_vlan_t vlanid)
{

	int rv = 0, knet_rv = 0;
	int unit = 0, i = 0;
	int netif_id = 0;
	int filter_id = 0;
	bcm_knet_netif_t netif;
	bcm_knet_filter_t filter;

	/*netif|filter id from 1 to 4*/
	Foreach(i, 1, 5)
	{
		/*netif|filter init*/
		bcm_knet_netif_t_init(&netif);

		/*netif id get*/
		knet_rv = bcm_knet_netif_get(unit, i, &netif);
		if(knet_rv != 0)
			continue;
			
		if(netif.vlan == vlanid){
			/*save netif id, if vlan matched*/
			g_l3_route_cfg[portid-1].netif_id = netif.id;
			Foreach(i, 1, 5)
			{
				/*knet filter id get*/
				bcm_knet_filter_t_init(&filter);
				knet_rv = bcm_knet_filter_get(unit, i, &filter);
				if(knet_rv != 0)
					continue;

				/*save knet filter id, if netif id matched*/
				PRINT_LOG(PRINT_VAL, "filter id=%d dest_id=%d", filter.id, filter.dest_id);
				PRINT_LOG(PRINT_VAL, "netif.id=%d", netif.id);
				if(filter.dest_id == netif.id){
					g_l3_route_cfg[portid-1].filter_id = filter.id;
					g_l3_route_cfg[portid-1].knet_flag = TRUE;
				}
			}

		}else{
			PRINT_LOG(PRINT_VAL, "There is no VLAN matched for netif");
		}
		
	}

	return rv;
}

int portbitmap_ge_cpu_check(bcm_pbmp_t *pbmp,bcm_pbmp_t *ubmp)
{
	PRINT_LOG(PRINT_VAL, "pbmp=0x%x%x", pbmp->pbits[1], pbmp->pbits[0]);
	#if 0
	if((pbmp->pbits[1] == 0x0) 
		&& ((pbmp->pbits[0] == 0x200001))){
		return 1;/*uplink ge1*/
	}else if((pbmp->pbits[0] == 0x400001)){
		return 2;/*uplink ge2*/
	}else if((pbmp->pbits[0] == 0x800001)){
		return 3;/*uplink ge3*/
	}else if((pbmp->pbits[0] == 0x1000001)){
		return 4;/*uplink ge4*/
	}else{
		return -1;
	}
	#else
	if(!((~pbmp->pbits[0]) & 0x200001))
		return 1;
	else if(!((~pbmp->pbits[0]) & 0x400001))
		return 2;
	else if(!((~pbmp->pbits[0]) & 0x800001))
		return 3;
	else if(!((~pbmp->pbits[0]) & 0x1000001))
		return 4;
	else
		return -1;
	#endif

	return 0;
}

int sw_knet_netif_create(bcm_port_t portid, bcm_vlan_t vlanid)
{
	int rv = 0;


	
	return rv;
}

int sw_knet_filter_create()
{
	int rv = 0;

	return RT_OK;
}


int sw_inband_cfg_show()
{
	int rv = 0;
	int i = 0;

	Foreach(i, 0, 4)
	{
		PRINT_LOG(PRINT_VAL, "g_l3_route_cfg[%d]vlan=%d vlan_flag=%d", i, g_l3_route_cfg[i].vlan, g_l3_route_cfg[i].vlan_flag);
		PRINT_LOG(PRINT_VAL, "g_l3_route_cfg[%d]netif_id=%d filter_id=%d", i, g_l3_route_cfg[i].netif_id, g_l3_route_cfg[i].filter_id);
		PRINT_LOG(PRINT_VAL, "g_l3_route_cfg[%d]ge_port=%d knet_flag=%d", i, g_l3_route_cfg[i].ge_port, g_l3_route_cfg[i].knet_flag);
		PRINT_LOG(PRINT_VAL, "g_l3_route_cfg[%d].eth_addr=%02x:%02x:%02x:%02x:%02x:%02x"
				, i
				, g_l3_route_cfg[i].eth_addr[0], g_l3_route_cfg[i].eth_addr[1]
				, g_l3_route_cfg[i].eth_addr[2], g_l3_route_cfg[i].eth_addr[3]
				, g_l3_route_cfg[i].eth_addr[4], g_l3_route_cfg[i].eth_addr[5]);
		
		PRINT_LOG(PRINT_VAL, "g_l3_route_cfg[%d]=0x%x knet_flag=%d", i, g_l3_route_cfg[i].dst_ipaddr, g_l3_route_cfg[i].knet_flag);
		PRINT_LOG(PRINT_VAL, " ");
	}



	return rv;
}

/*modified by mandy @20190502*/
#if 0

#if 0
int sw_vlan_inband_ipaddr_set(int vlan_id, char *ipaddr, char *net_mask)
{
	int rv = 0, knet_rv = 0;
	int unit = 0;
	int netif_id = 0;
	int filter_id = 0;
	bcm_knet_netif_t netif;
	bcm_knet_filter_t filter;
	bcm_port_t	portid = -1;
	bcm_pbmp_t	tag_pbmp,untag_pbmp;
	char str_inbound[128]={0};	

	unsigned long ipaddress,outband_ip_addr;
	unsigned long netmask,outband_netmask_addr;
	unsigned char ip_subnet[4];
	unsigned char ip[4];
	//char *net_mask = "255.255.255.0";

	PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(ipaddr,ipaddress,ipaddress)
	if((0xffffffff == ipaddress)||(0 == ipaddress)||(0x7f000001 == ipaddress)){
		printf("Warring, IP address is illegal.\n");
		return rv;
	}

	PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(net_mask,netmask,netmask)
	if((0xffffffff == netmask)||(0 == netmask)||(0x7f000001 == netmask)){
		printf("Warring, netmask is illegal.\n");
		return rv;
	}	

	outband_ip_addr = sw_get_mgmt_cfg_outband_ip_addr();
	outband_netmask_addr = sw_get_mgmt_cfg_outband_netmask();

	//printf("inbandip:0x%x,inbandmask:0x%x,outbandip:0x%x,outbandmask:0x%x\n",ipaddress,netmask,outband_ip_addr,outband_netmask_addr);
	/*
	if( (((ipaddress>>24)&0xff)&((netmask>>24)&0xff)&0xff) && 
		(((outband_ip_addr>>24)&0xff)&((outband_netmask_addr>>24)&0xff)&0xff)){
			if( (((ipaddress>>16)&0xff)&((netmask>>16)&0xff)&0xff) && 
				(((outband_ip_addr>>16)&0xff)&((outband_netmask_addr>>16)&0xff)&0xff)){
				if( (((ipaddress>>8)&0xff)&((netmask>>8)&0xff)&0xff) && 
					(((outband_ip_addr>>8)&0xff)&((outband_netmask_addr>>8)&0xff)&0xff)){
		
					printf(" The outband ip and inband ip cann't be in the same subnet.\n");
					return -2;
				}
		}
	}
	*/
	if((ipaddress&netmask == outband_ip_addr&outband_netmask_addr)||
			(ipaddress&netmask == outband_ip_addr&netmask)||
			(ipaddress&outband_netmask_addr == outband_ip_addr&outband_netmask_addr)){
			printf(" The outband ip and inband ip cann't be in the same subnet.\n");
			return -2;
		}

	#if 0	
	rv = sw_bcm_management_vlan_config(vlan_id);
	if (EXIT_OK != rv) {
		printf("sw_bcm_management_vlan_config vlan(%d) failed.", vlan_id);
		return rv;
	}
	
	rv = bcm_add_cpu_to_vlan(vlan_id);
	if (EXIT_OK != rv) {
		printf("bcm_add_cpu_to_vlan vlan(%d) failed.", vlan_id);
		return rv;
	}
	#endif
	
	BCM_PBMP_CLEAR(tag_pbmp);
	BCM_PBMP_CLEAR(untag_pbmp);

	/*Add vlan to cpu*/
	tag_pbmp.pbits[0] = 0x00000001;
	tag_pbmp.pbits[1] = 0x0;
	rv = bcm_vlan_port_add(unit, vlan_id, tag_pbmp, untag_pbmp);
	if(rv)
		print_err("vlan port add failed.(%d)", rv);
	
	/*sh_process_command(0, "pw start quiet");*/	
	/*sh_process_command(0, "knetctrl netif create vlan=1 RCPU=no ifname=eth1");*/

	BCM_PBMP_CLEAR(tag_pbmp);
	BCM_PBMP_CLEAR(untag_pbmp);	
	rv = bcm_vlan_port_get(unit, vlan_id, &tag_pbmp, &untag_pbmp);
	if(rv)
		print_err("vlan port get failed.(%d)", rv);

	/*
	**ge10:  8000000
	**ge11:100000000
	**ge12:200000000
	**ge13:400000000
	*/


	bcm_mac_t mac_addr = {0xEC,0x79,0xF2,0xFF,0xEE,0xF2};
	
	if((tag_pbmp.pbits[1] == 0x0) 
			&& (tag_pbmp.pbits[0] == 0x8000001)){
		PRINT_LOG(PRINT_VAL, "This is port ge10");
		portid = 1;
		mac_addr[5] = 0xF2;
		g_l3_route_cfg[0].ge_port = 1;
		//g_l3_route_cfg[0].knet_flag	= 1;
		g_l3_route_cfg[0].vlan 	= vlan_id;
	}else if((tag_pbmp.pbits[1] == 1)
			&& (tag_pbmp.pbits[0] == 0x1)){
		PRINT_LOG(PRINT_VAL, "This is port ge11");
		portid = 2;		
		mac_addr[5] = 0xF3;
		g_l3_route_cfg[1].ge_port = 2;
		//g_l3_route_cfg[1].knet_flag = 1;
		g_l3_route_cfg[1].vlan	= vlan_id;
		
	}else if((tag_pbmp.pbits[1] == 2)
			&& (tag_pbmp.pbits[0] == 0x1)){
		PRINT_LOG(PRINT_VAL, "This is port ge12");
		portid = 3;
		mac_addr[5] = 0xF4;
		g_l3_route_cfg[2].ge_port = 3;
		//g_l3_route_cfg[2].knet_flag = 1;
		g_l3_route_cfg[2].vlan	= vlan_id;
	}else if((tag_pbmp.pbits[1] == 4)
			&& (tag_pbmp.pbits[0] == 0x1)){
		PRINT_LOG(PRINT_VAL, "This is port ge13");
		portid = 4;		
		mac_addr[5] = 0xF5;
		g_l3_route_cfg[3].ge_port = 4;
		//g_l3_route_cfg[3].knet_flag = 1;
		g_l3_route_cfg[3].vlan	= vlan_id;
	}else{
		PRINT_LOG(PRINT_VAL, "This is not ge port");
		portid = -1;

	}
	
	/*
	if(g_l3_route_cfg[0].ge_port == 1
			&& g_l3_route_cfg[0].vlan != 0
			&& g_l3_route_cfg[0].netif == 0
			&& g_l3_route_cfg[0].knet_flag == 0){
	*/

	sw_knet_netif_filter_get(portid, vlan_id);

	#if 1
	if(1 <= portid <= 4)
	{
		netif_id = g_l3_route_cfg[portid - 1].netif_id;
		filter_id = g_l3_route_cfg[portid - 1].filter_id;

		/*netif id is FALSE*/
		if(!netif_id){
			/*Create a kernel network interface*/
			sprintf(str_inbound, "%s%d %s%d %s %s%d"
				, "knetctrl netif create vlan=", vlan_id
				, "Port=ge1", portid-1
				, "RCPU=no"
				, "ifname=eth.ge", portid);	
				
			sh_process_command(0, str_inbound);
			sw_knet_netif_filter_get(portid, vlan_id);
			
			netif_id = g_l3_route_cfg[portid - 1].netif_id;
			filter_id = g_l3_route_cfg[portid - 1].filter_id;

			/*Create a kernel packet filter*/
			if(!filter_id){			
				memset(str_inbound, 0, 128);
				sprintf(str_inbound, "%s%d %s %s%d"
					, "knetctrl filter create desttype=netif destid=", netif_id
					, "striptag=1 priority=0"
					, "IngPort=ge1", portid-1);
					
				sh_process_command(0, str_inbound);
			}
		
		}
		
		/*knet netif|filter id get and save*/
		sw_knet_netif_filter_get(portid, vlan_id);
		
		memset(str_inbound, 0, 128);
		sprintf(str_inbound, "%s %s%d %s %s %s %s"
			, "ifconfig"
			, "eth.ge", portid
			, ipaddr,"netmask",net_mask, "up");
			
		PRINT_LOG(PRINT_VAL,"str_inbound:%s", str_inbound); 
		system(str_inbound);
		eth_ge_mac_get();

		
		/*MAC flush*/
		memset(str_inbound, 0, 128);
		sprintf(str_inbound,"%s %s%d"
			,"l2 clear"
			,"%s%d", "port=ge1", portid-1);


		rv = sw_mac_flush_all();
		//sh_process_command(0, "l2 clear port=ge10");

		g_l3_route_cfg[portid-1].knet_flag = TRUE;	

		g_l3_route_cfg[portid-1].inband_ip = ipaddress;
		g_l3_route_cfg[portid-1].inband_mask = netmask;

	}else{
		print_err("port err");
		return RT_ERR;
	}
	
	sw_set_mgmt_cfg_inband_ip_addr(ipaddress);
	sw_set_mgmt_cfg_inband_netmask(netmask);
	sw_set_mgmt_cfg_mgmt_vlan(vlan_id);
#else

	if(portid == 1){
		//sh_process_command(0, "knetctrl netif destroy 1");
		//sh_process_command(0, "knetctrl filter destroy 1");
		
		netif_id = g_l3_route_cfg[portid - 1].netif_id;
		filter_id = g_l3_route_cfg[portid - 1].filter_id;
		
		PRINT_LOG(PRINT_VAL,"netif_id=%d filter_id=%d", netif_id, filter_id);

		/*netif id is FALSE*/
		if(!netif_id){
			/*Create a kernel network interface*/
			sprintf(str_inbound, "%s%d %s %s %s", "knetctrl netif create vlan=", vlan_id, "Port=ge10", "RCPU=no", "ifname=eth.ge1");	
			sh_process_command(0, str_inbound);
			sw_knet_netif_filter_get(portid, vlan_id);
			
			netif_id = g_l3_route_cfg[portid - 1].netif_id;
			filter_id = g_l3_route_cfg[portid - 1].filter_id;

			/*Create a kernel packet filter*/
			if(!filter_id){
				PRINT_LOG(PRINT_VAL,"netif_id=%d filter_id=%d", netif.id, filter.id); 
				memset(str_inbound, 0, 128);
				sprintf(str_inbound, "%s%d %s", "knetctrl filter create desttype=netif destid=", netif_id, "striptag=1 priority=0 IngPort=ge10");
				sh_process_command(0, str_inbound);
			}
		
		}
		
		/*knet netif|filter id get and save*/
		sw_knet_netif_filter_get(portid, vlan_id);
		
		memset(str_inbound, 0, 128);
		sprintf(str_inbound, "%s %s %s %s %s %s", "ifconfig", "eth.ge1", ipaddr,"netmask",net_mask, "up");	
		PRINT_LOG(PRINT_VAL,"str_inbound:%s", str_inbound); 
		system(str_inbound);
		
		
		sh_process_command(0, "l2 clear port=ge10");

		g_l3_route_cfg[0].knet_flag = 1;

	/*
	bcm_knet_netif_create,
	bcm_knet_netif_destroy,
	bcm_knet_netif_get,
	bcm_knet_netif_t_init,

	bcm_knet_filter_create,
	bcm_knet_filter_destroy,
	bcm_knet_filter_get,

	int unit = 0;
	int netif_id = 0;
	int filter_id = 0;
	
	bcm_knet_netif_t netif;
	bcm_knet_netif_t_init(&netif);	
	bcm_knet_netif_create(unit, &netif);
	bcm_knet_netif_destroy(unit, netif_id);
	bcm_knet_netif_get(unit, netif_id, netif);


	bcm_knet_filter_t filter;
	bcm_knet_filter_t_init(&netif);	
	bcm_knet_filter_create(unit, &filter);
	bcm_knet_filter_destroy(unit, filter_id);
	bcm_knet_filter_get(unit, filter_id, &filter);

	*/

		
	}

	/*if(g_l3_route_cfg[1].ge_port == 2
			&& g_l3_route_cfg[1].vlan != 0
			&& g_l3_route_cfg[1].netif == 0
			&& g_l3_route_cfg[1].knet_flag == 0){*/
	if(portid == 2){
		sh_process_command(0, "knetctrl netif destroy 2");
		sh_process_command(0, "knetctrl filter destroy 2");
		netif_id = g_l3_route_cfg[portid - 1].netif_id;
		filter_id = g_l3_route_cfg[portid - 1].filter_id;
		
		PRINT_LOG(PRINT_VAL,"netif_id=%d filter_id=%d", netif_id, filter_id);

		/*netif id is FALSE*/
		if(!netif_id){
			/*create knet netif*/
			sprintf(str_inbound, "%s%d %s %s %s", "knetctrl netif create vlan=", vlan_id, "Port=ge11", "RCPU=no", "ifname=eth.ge2");	
			sh_process_command(0, str_inbound);
			sw_knet_netif_filter_get(portid, vlan_id);
			
			netif_id = g_l3_route_cfg[portid - 1].netif_id;
			filter_id = g_l3_route_cfg[portid - 1].filter_id;
			
			if(!filter_id){
				PRINT_LOG(PRINT_VAL,"netif_id=%d filter_id=%d", netif.id, filter.id); 
				memset(str_inbound, 0, 128);
				sprintf(str_inbound, "%s%d %s", "knetctrl filter create desttype=netif destid=", netif_id, "striptag=1 priority=0 IngPort=ge11");
				sh_process_command(0, str_inbound);
			}
		
		}
		
		/*knet netif|filter id get and save*/
		sw_knet_netif_filter_get(portid, vlan_id);
		
		memset(str_inbound, 0, 128);
		sprintf(str_inbound, "%s %s %s %s %s %s", "ifconfig", "eth.ge2", ipaddr,"netmask",net_mask, "up");	
		PRINT_LOG(PRINT_VAL,"str_inbound:%s", str_inbound); 
		system(str_inbound);
	
		
		sh_process_command(0, "l2 clear port=ge11");

		
		g_l3_route_cfg[1].knet_flag = 1;
	}

	
	/*if(g_l3_route_cfg[2].ge_port == 3
			&& g_l3_route_cfg[2].vlan != 0
			&& g_l3_route_cfg[2].netif == 0
			&& g_l3_route_cfg[2].knet_flag == 0){*/
	if(portid == 3){
		sh_process_command(0, "knetctrl netif destroy 3");
		sh_process_command(0, "knetctrl filter destroy 3");
		netif_id = g_l3_route_cfg[portid - 1].netif_id;
		filter_id = g_l3_route_cfg[portid - 1].filter_id;
		
		PRINT_LOG(PRINT_VAL,"netif_id=%d filter_id=%d", netif_id, filter_id);

		/*netif id is FALSE*/
		if(!netif_id){
			/*create knet netif*/
			sprintf(str_inbound, "%s%d %s %s %s", "knetctrl netif create vlan=", vlan_id, "Port=ge12", "RCPU=no", "ifname=eth.ge3");	
			sh_process_command(0, str_inbound);
			sw_knet_netif_filter_get(portid, vlan_id);
			
			netif_id = g_l3_route_cfg[portid - 1].netif_id;
			filter_id = g_l3_route_cfg[portid - 1].filter_id;
			
			if(!filter_id){
				PRINT_LOG(PRINT_VAL,"netif_id=%d filter_id=%d", netif.id, filter.id); 
				memset(str_inbound, 0, 128);
				sprintf(str_inbound, "%s%d %s", "knetctrl filter create desttype=netif destid=", netif_id, "striptag=1 priority=0 IngPort=ge12");
				sh_process_command(0, str_inbound);
			}
		
		}
		
		/*knet netif|filter id get and save*/
		sw_knet_netif_filter_get(portid, vlan_id);

		memset(str_inbound, 0, 128);
		sprintf(str_inbound, "%s %s %s %s %s %s", "ifconfig", "eth.ge3", ipaddr,"netmask",net_mask, "up");	
		PRINT_LOG(PRINT_VAL,"str_inbound:%s", str_inbound); 
		system(str_inbound);


		sh_process_command(0, "l2 clear port=ge12");

		g_l3_route_cfg[2].knet_flag = 1;

	}
	
	/*if(g_l3_route_cfg[3].ge_port == 4
			&& g_l3_route_cfg[0].vlan != 0
			&& g_l3_route_cfg[3].netif == 0
			&& g_l3_route_cfg[3].knet_flag == 0){*/
	
	if(portid == 4){
		sh_process_command(0, "knetctrl netif destroy 4");
		sh_process_command(0, "knetctrl filter destroy 4");
		netif_id = g_l3_route_cfg[portid - 1].netif_id;
		filter_id = g_l3_route_cfg[portid - 1].filter_id;
		
		PRINT_LOG(PRINT_VAL,"netif_id=%d filter_id=%d", netif_id, filter_id);

		/*netif id is FALSE*/
		if(!netif_id){
			/*create knet netif*/
			sprintf(str_inbound, "%s%d %s %s %s", "knetctrl netif create vlan=", vlan_id, "Port=ge13", "RCPU=no", "ifname=eth.ge4");	
			sh_process_command(0, str_inbound);
			sw_knet_netif_filter_get(portid, vlan_id);
			
			netif_id = g_l3_route_cfg[portid - 1].netif_id;
			filter_id = g_l3_route_cfg[portid - 1].filter_id;
			
			if(!filter_id){
				PRINT_LOG(PRINT_VAL,"netif_id=%d filter_id=%d", netif.id, filter.id); 
				memset(str_inbound, 0, 128);
				sprintf(str_inbound, "%s%d %s", "knetctrl filter create desttype=netif destid=", netif_id, "striptag=1 priority=0 IngPort=ge13");
				sh_process_command(0, str_inbound);
			}
		
		}
		
		/*knet netif|filter id get and save*/
		sw_knet_netif_filter_get(portid, vlan_id);

		memset(str_inbound, 0, 128);
		sprintf(str_inbound, "%s %s %s %s %s %s", "ifconfig", "eth.ge4", ipaddr,"netmask",net_mask, "up");	
		PRINT_LOG(PRINT_VAL,"str_inbound:%s", str_inbound); 
		system(str_inbound);

		sh_process_command(0, "l2 clear port=ge13");
			
		g_l3_route_cfg[3].knet_flag = 1;

	}

	sw_set_mgmt_cfg_inband_ip_addr(ipaddress);
	sw_set_mgmt_cfg_inband_netmask(netmask);
	sw_set_mgmt_cfg_mgmt_vlan(vlan_id);

#endif
	
	
	return rv;
}
#else

int sw_vlan_inband_ipaddr_set(int vlan_id, char *ipaddr, char *net_mask)
{
	int rv = 0, knet_rv = 0;
	int unit = 0;
	int netif_id = 0;
	int filter_id = 0;
	bcm_knet_netif_t netif;
	bcm_knet_filter_t filter;
	bcm_port_t	portid = -1;
	bcm_pbmp_t	tag_pbmp,untag_pbmp;
	char str_inbound[128]={0};

	unsigned long ipaddress,outband_ip_addr;
	unsigned long netmask,outband_netmask_addr;
	unsigned char ip[4];
	bcm_mac_t ethx_mac_addr = {0};
	
	//char *net_mask = "255.255.255.0";
	/*the virtual interface MAC start at EC:79:F2:FF:EE:F2*/

	PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(ipaddr,ipaddress,ipaddress)
	if((0xffffffff == ipaddress)||(0 == ipaddress)||(0x7f000001 == ipaddress)){
		printf("Warring, IP address is illegal.\n");
		return rv;
	}

	PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(net_mask,netmask,netmask)
	if((0xffffffff == netmask)||(0 == netmask)||(0x7f000001 == netmask)){
		printf("Warring, netmask is illegal.\n");
		return rv;
	}	

	outband_ip_addr = sw_get_mgmt_cfg_outband_ip_addr();
	outband_netmask_addr = sw_get_mgmt_cfg_outband_netmask();
	
	if((ipaddress&netmask == outband_ip_addr&outband_netmask_addr)||
			(ipaddress&netmask == outband_ip_addr&netmask)||
			(ipaddress&outband_netmask_addr == outband_ip_addr&outband_netmask_addr)){
			printf(" The outband ip and inband ip cann't be in the same subnet.\n");
			return -2;
	}
	
	BCM_PBMP_CLEAR(tag_pbmp);
	BCM_PBMP_CLEAR(untag_pbmp);

	/*Add vlan to cpu*/
	tag_pbmp.pbits[0] = 0x00000001;
	tag_pbmp.pbits[1] = 0x0;
	rv = bcm_vlan_port_add(unit, vlan_id, tag_pbmp, untag_pbmp);
	if(rv)
		print_err("vlan port add failed.(%d)", rv);
	
	/*
	**portbitmap
	**ge10:  200000
	**ge11:  400000
	**ge12:  800000
	**ge13: 1000000
	*/

	BCM_PBMP_CLEAR(tag_pbmp);
	BCM_PBMP_CLEAR(untag_pbmp);
	
	/*get portbimap the vlan has added*/
	rv = bcm_vlan_port_get(unit, vlan_id, &tag_pbmp, &untag_pbmp);
	if(rv)
		print_err("vlan port get failed.(%d)", rv);

	/*check vlan has added uplink ge1*/
	portid = portbitmap_ge_cpu_check(&tag_pbmp, &untag_pbmp);
	PRINT_LOG(PRINT_VAL, "portid=%d", portid);
	if((portid != 1)
		&& (portid != 2) 
		&& (portid != 3) 
		&& (portid != 4))
	 return SW_KNET_FILTER_PORT_NOT_EXIST;

	 uint32 Tag		= 0;
	 uint32 UnTag 	= 0;
	 Tag = ((tag_pbmp.pbits[1]<<7)|tag_pbmp.pbits[0]);
	 UnTag = ((untag_pbmp.pbits[1]<<7)|untag_pbmp.pbits[0]);
	 PRINT_LOG(PRINT_VAL, "Tag=0x%x UnTag=0x%x", Tag, UnTag);


	 /*port VLAN tag*/
	 if(!UnTag){
		 PRINT_LOG(PRINT_VAL, "This is Tag");
		 g_l3_route_cfg[portid-1].ge_port 	 	= portid;
		 g_l3_route_cfg[portid-1].vlan			= vlan_id;
		 g_l3_route_cfg[portid-1].vlan_flag  	= TRUE;
		 
		 /*check knet netif|filter id is exist or not*/
		 sw_knet_netif_filter_get(portid, vlan_id);
		 
		 /*check virtual interface exist or not*/
		 if(g_l3_route_cfg[0].knet_flag == TRUE){
			 print_err("the eth.ge1 is exist");
			 return SW_KNET_NETIF_EXIST;
		 }
		 
		 //return RT_OK;
		 /*create virtual interface eth.ge1*/
		 netif_id = g_l3_route_cfg[portid - 1].netif_id;
		 filter_id = g_l3_route_cfg[portid - 1].filter_id;
		 
		 /*netif id is FALSE, thers is no virtual interface*/
		 if(!netif_id){
			 /*Create a kernel network interface*/
			 sprintf(str_inbound, "%s%d %s%d %s %s%d %s %s"
				 , "knetctrl netif create vlan=", vlan_id
				 , "Port=ge", 7+portid
				 , "RCPU=no"
				 , "ifname=eth.ge", portid
				 , "AddTag=1"
				 , "KeepRxTag=1");
				 
			 sh_process_command(0, str_inbound);
			 sw_knet_netif_filter_get(portid, vlan_id);
			 PRINT_LOG(PRINT_VAL,"str_inbound:%s", str_inbound);
			 
			 netif_id = g_l3_route_cfg[portid - 1].netif_id;
			 filter_id = g_l3_route_cfg[portid - 1].filter_id;
		 
			 /*Create a kernel packet filter*/
			 if(!filter_id){
				 memset(str_inbound, 0, 128);
				 sprintf(str_inbound, "%s%d %s %s%d"
					 , "knetctrl filter create desttype=netif destid=", netif_id
					 , "striptag=1 priority=0"
					 , "IngPort=ge", 7+portid);
					 
				 sh_process_command(0, str_inbound);
			 }
		 
		 }
		 
		 /*knet netif|filter id get and save*/
		 sw_knet_netif_filter_get(portid, vlan_id);

		 /*vconfig add eth1 100*/
		 memset(str_inbound, 0, 128);
		 sprintf(str_inbound, "%s %s%d %d", "vconfig add", "eth.ge", portid, vlan_id);
		 PRINT_LOG(PRINT_VAL,"str_inbound:%s", str_inbound);
		 system(str_inbound);
		 
		 /*ifconfig eth.ge1 ipaddr netmask up*/
		 memset(str_inbound, 0, 128);
		 //sprintf(str_inbound, "%s %s%d %s %s %s %s", "ifconfig", "eth.ge", portid, ipaddr,"netmask",net_mask, "up");
		 sprintf(str_inbound, "%s %s%d %s", "ifconfig", "eth.ge", portid, "up");
		 PRINT_LOG(PRINT_VAL,"str_inbound:%s", str_inbound);
		 system(str_inbound);
		 
		 /*ifconfig eth.ge1.vlanid ipaddr netmask up*/
		 memset(str_inbound, 0, 128);
		 sprintf(str_inbound, "%s %s%d.%d %s %s %s %s", "ifconfig", "eth.ge", portid, vlan_id, ipaddr,"netmask",net_mask, "up");			 
		 PRINT_LOG(PRINT_VAL,"str_inbound:%s", str_inbound);
		 system(str_inbound);
		 
	 }else if(Tag && UnTag){
	 	/*port VLAN untag*/
		 PRINT_LOG(PRINT_VAL, "This is UnTag");
		g_l3_route_cfg[portid-1].ge_port		= portid;
		g_l3_route_cfg[portid-1].vlan 			= vlan_id;
		g_l3_route_cfg[portid-1].vlan_flag	= TRUE;
		
		/*check knet netif|filter id is exist or not*/
		sw_knet_netif_filter_get(portid, vlan_id);
		
		/*check virtual interface exist or not*/
		if(g_l3_route_cfg[0].knet_flag == TRUE){
			print_err("the eth.ge1 is exist");
			return SW_KNET_NETIF_EXIST;
		}
		
		//return RT_OK;
		/*create virtual interface eth.ge1*/
		netif_id = g_l3_route_cfg[portid - 1].netif_id;
		filter_id = g_l3_route_cfg[portid - 1].filter_id;
		
		/*netif id is FALSE, thers is no virtual interface*/
		if(!netif_id){
			/*Create a kernel network interface*/
			sprintf(str_inbound, "%s%d %s%d %s %s%d"
				, "knetctrl netif create vlan=", vlan_id
				, "Port=ge", 7+portid
				, "RCPU=no"
				, "ifname=eth.ge", portid);
				
			sh_process_command(0, str_inbound);
			sw_knet_netif_filter_get(portid, vlan_id);
			PRINT_LOG(PRINT_VAL,"str_inbound:%s", str_inbound);
			
			netif_id = g_l3_route_cfg[portid - 1].netif_id;
			filter_id = g_l3_route_cfg[portid - 1].filter_id;
		
			/*Create a kernel packet filter*/
			if(!filter_id){
				memset(str_inbound, 0, 128);
				sprintf(str_inbound, "%s%d %s %s%d"
					, "knetctrl filter create desttype=netif destid=", netif_id
					, "striptag=1 priority=0"
					, "IngPort=ge", 7+portid);
					
				sh_process_command(0, str_inbound);
			}
		
		}
		
		/*knet netif|filter id get and save*/
		sw_knet_netif_filter_get(portid, vlan_id);
		
		memset(str_inbound, 0, 128);
		sprintf(str_inbound, "%s %s%d %s %s %s %s", "ifconfig", "eth.ge", portid, ipaddr,"netmask",net_mask, "up");
			
		PRINT_LOG(PRINT_VAL,"str_inbound:%s", str_inbound);
		system(str_inbound);
	 }

	/*save MAC for eth.gexxx*/
	eth_ge_mac_get();

	/*MAC flush all*/
	rv = sw_mac_flush_all();

	g_l3_route_cfg[portid-1].knet_flag = TRUE;	
	g_l3_route_cfg[portid-1].inband_ip = ipaddress;
	g_l3_route_cfg[portid-1].inband_mask = netmask;

	sw_set_mgmt_cfg_inband_ip_addr(ipaddress);
	sw_set_mgmt_cfg_inband_netmask(netmask);
	sw_set_mgmt_cfg_mgmt_vlan(vlan_id);

	//sw_inband_cfg_show();

	 
#if 0	 
	g_l3_route_cfg[portid-1].ge_port		= portid;
	g_l3_route_cfg[portid-1].vlan				= vlan_id;
	g_l3_route_cfg[portid-1].vlan_flag	= TRUE;
	
	/*check knet netif|filter id is exist or not*/
	sw_knet_netif_filter_get(portid, vlan_id);

	/*check virtual interface exist or not*/
	if(g_l3_route_cfg[0].knet_flag == TRUE){
		print_err("the eth.ge1 is exist");
		return SW_KNET_NETIF_EXIST;
	} 		

	//return RT_OK;
	/*create virtual interface eth.ge1*/
	netif_id = g_l3_route_cfg[portid - 1].netif_id;
	filter_id = g_l3_route_cfg[portid - 1].filter_id;
	
	/*netif id is FALSE, thers is no virtual interface*/
	if(!netif_id){
		/*Create a kernel network interface*/
		sprintf(str_inbound, "%s%d %s%d %s %s%d %s %s"
			, "knetctrl netif create vlan=", vlan_id
			, "Port=ge", 7+portid
			, "RCPU=no"
			, "ifname=eth.ge", portid
			, "AddTag=1"
			, "KeepRxTag=1");
			
		sh_process_command(0, str_inbound);
		sw_knet_netif_filter_get(portid, vlan_id);
		PRINT_LOG(PRINT_VAL,"str_inbound:%s", str_inbound); 
		
		netif_id = g_l3_route_cfg[portid - 1].netif_id;
		filter_id = g_l3_route_cfg[portid - 1].filter_id;

		/*Create a kernel packet filter*/
		if(!filter_id){			
			memset(str_inbound, 0, 128);
			sprintf(str_inbound, "%s%d %s %s%d"
				, "knetctrl filter create desttype=netif destid=", netif_id
				, "striptag=1 priority=0"
				, "IngPort=ge", 7+portid);
				
			sh_process_command(0, str_inbound);
		}
	
	}
	
	/*knet netif|filter id get and save*/
	sw_knet_netif_filter_get(portid, vlan_id);
	
	memset(str_inbound, 0, 128);
	sprintf(str_inbound, "%s %s%d %s %s %s %s", "ifconfig", "eth.ge", portid, ipaddr,"netmask",net_mask, "up");
		
	PRINT_LOG(PRINT_VAL,"str_inbound:%s", str_inbound); 
	system(str_inbound);


	/*save MAC for eth.gexxx*/
	eth_ge_mac_get();

	/*MAC flush all*/
	rv = sw_mac_flush_all();

	g_l3_route_cfg[portid-1].knet_flag = TRUE;	
	g_l3_route_cfg[portid-1].inband_ip = ipaddress;
	g_l3_route_cfg[portid-1].inband_mask = netmask;

	sw_set_mgmt_cfg_inband_ip_addr(ipaddress);
	sw_set_mgmt_cfg_inband_netmask(netmask);
	sw_set_mgmt_cfg_mgmt_vlan(vlan_id);
	
	sw_inband_cfg_show();
#endif

	
	return rv;
}

#endif


int sw_vlan_inband_ipaddr_all_del(bcm_vlan_t vid)
{
	int unit = 0;
	int rv = 0;
	bcm_port_t portid = 0;
	int netif_id = 0;
	int filter_id = 0;
	bcm_knet_netif_t netif;
	bcm_knet_filter_t filter;
	bcm_pbmp_t pbmp;
	
	BCM_PBMP_CLEAR(pbmp);
	/*Remove vlan 100 from cpu*/
	pbmp.pbits[0] = 0x0000001;
	pbmp.pbits[1] = 0x0;
	
	rv = bcm_vlan_port_remove(unit, vid, pbmp);		
	if(rv)		
		print_err("Delete VLAN from cpu failed.\n");
	
	for(portid = 0;portid < 4;portid++)
	{
		PRINT_LOG(PRINT_VAL, "netif_id=%d filter_id=%d", g_l3_route_cfg[portid].netif_id, g_l3_route_cfg[portid].filter_id);
		if(g_l3_route_cfg[portid].vlan == vid && 
			g_l3_route_cfg[portid].vlan_flag){

			/*rv:0 the virtual network filter exist*/
			bcm_knet_filter_t_init(&filter);
			filter_id = g_l3_route_cfg[portid].filter_id;
			PRINT_LOG(PRINT_VAL, "netif_id=%d filter_id=%d", g_l3_route_cfg[portid].netif_id, g_l3_route_cfg[portid].filter_id);
			rv = bcm_knet_filter_get(unit, filter_id, &filter);
			if(rv != 0)
				continue;
			
			rv = bcm_knet_filter_destroy(unit, filter_id);
			if(rv != 0){
				print_err("virtual network filter destroy failed.(%d)", rv);
				return RT_ERR;
			}

			/*rv:0 the virtual network interface exist*/
			bcm_knet_netif_t_init(&netif);
			netif_id = g_l3_route_cfg[portid].netif_id;
			rv = bcm_knet_netif_get(unit, netif_id, &netif);
			if(rv != 0)
				continue;
				
			rv = bcm_knet_netif_destroy(unit, netif_id);
			if(rv != 0){
				print_err("virtual network interface destroy failed.(%d)", rv);
				return RT_ERR;
			}

			g_l3_route_cfg[portid].vlan 				= FALSE;
			g_l3_route_cfg[portid].vlan_flag 		= FALSE;
			g_l3_route_cfg[portid].netif_id 		= FALSE;
			g_l3_route_cfg[portid].filter_id 		= FALSE;
			g_l3_route_cfg[portid].knet_flag 		= FALSE;

			memset(&g_l3_route_cfg[portid], 0x00, sizeof(g_l3_route_cfg[portid]));
			
		}

	}


	
	//sw_inband_cfg_show();
	//sh_process_command(0, "knetctrl netif destroy 1");
	//sh_process_command(0, "knetctrl filter destroy 1");

	return 0;
}


int sw_vlan_inband_ipaddr_show(void *data)
{
	bcm_knet_netif_t netif;
	bcm_vlan_t vlanid;
	unsigned long ipaddr,netmask;
	int unit = 0;
	int netif_id = 1;
	int rv = 0;
	sw_bound_msg *msg = NULL;

	msg = (sw_bound_msg*)data;
	
	rv = bcm_knet_netif_get(unit, netif_id, &netif);		
	memcpy(msg->msg, (char *)&netif, sizeof(bcm_knet_netif_t));
	vlanid = netif.vlan;

	ipaddr = sw_get_mgmt_cfg_inband_ip_addr();
	netmask = sw_get_mgmt_cfg_inband_netmask();

	sprintf(msg->ip_addr,"%hhu.%hhu.%hhu.%hhu",(ipaddr>>24)&0xff,(ipaddr>>16)&0xff,(ipaddr>>8)&0xff,ipaddr&0xff);
	sprintf(msg->net_mask,"%hhu.%hhu.%hhu.%hhu",(netmask>>24)&0xff,(netmask>>16)&0xff,(netmask>>8)&0xff,netmask&0xff);
	
	//char *str = (char *)data;
	//sprintf(str, "%s", "123456");
	//PRINT_LOG(PRINT_VAL, "str:%s", str);

	return RT_OK;
}


ipc_t sw_vlan_inband_cmd(int resp_mod, int cmd, char *data, int len)
{
    sw_bound_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    
    sw_l3_route_cfg_t *vt = NULL;
		int shmid = 0;
    
    msg = (sw_bound_msg *)data;
    /*check data length*/
    if(len != sizeof(sw_bound_msg)){
        print_err("%s %d, unknown length, %d\n", __func__, __LINE__, len);
        return IPC_ERR_LEN;
    }
	
		//PRINT_LOG(PRINT_VAL, "msg->action:%d", msg->action);
    switch(msg->action){
			case CMD_SWITCH_VLAN_INBAND_IPADDR_INIT:
			rc = sw_vlan_inband_ipaddr_init();
			break;
	    case CMD_SWITCH_VLAN_INBAND_IPADDR_SET:
	        rc = sw_vlan_inband_ipaddr_set(msg->vlanid, msg->ip_addr, msg->net_mask);
	        break;
	    case CMD_SWITCH_VLAN_INBAND_IPADDR_ALL_DEL:
	        rc = sw_vlan_inband_ipaddr_all_del(msg->vlanid);
	        break;
	    case CMD_SWITCH_VLAN_INBAND_IPADDR_SHOW:
	        rc = sw_vlan_inband_ipaddr_show((void*) data);
	        ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sw_bound_msg), &rc);
	        rc = RT_HAS_SEND_ACK;
	        break;
			case CMD_SWITCH_VLAN_INBAND_IPADDR_CFG_WRITE_SHOW:
				vt = (sw_l3_route_cfg_t *)get_share_memory(&shmid, (key_t)KEY_GET_INBAND_CFG_ALL, SYS_SW_GE_PORT_MAX * sizeof(sw_l3_route_cfg_t));
				memcpy(vt, g_l3_route_cfg, SYS_SW_GE_PORT_MAX * sizeof(sw_l3_route_cfg_t));
				share_memory_remove(vt);
				ipc_ack(resp_mod, cmd, (u8_t *)g_l3_route_cfg, sizeof(sw_l3_route_cfg_t), &rc);
				rc = RT_HAS_SEND_ACK;
				break;
	    default:
	        print_debug("%s %d, unknown command, %d\n", __func__, __LINE__, msg->action);
	        break;
    }
	
    return rc;
}

#else

////////////////////////////////////////////////////////////////////////////////
//added by mandy @20190502

#ifndef sal_memset
#define sal_memset(a, b, c)     memset(a, b, c)
#endif

sw_inbandCfg_table_t g_inbandCfgTable = {0};
const char *g_mgm_ifname = "eth0";
UINT8 g_mgm_mac[6] = {0x00, 0x00, 0x00, 0x00, 0x08, 0x01};
const char *g_inband_ifname = "eth1";
int g_inband_gid = 0;
int g_inband_eid = 0;
int g_inband_eid_v6 = 0;
UINT8 g_upArpCopyToCpu_flag = FALSE;    //TRUE: enable, FALSE: disable.
UINT8 g_ipForward_flag = FALSE;    //TRUE: enable, FALSE: disable.


//switch core api
int sw_vlan_inband_phy_if_mac_gen(unsigned char *out_mac)
{
    int rv = 0;
    UINT32 temp = 0;
    


    rv = ts_get_mac_by_ifname(g_mgm_ifname, g_mgm_mac);
    if(rv != 0){
        print_err("==>[Error] ts_get_mac_by_ifname fail, rv = %d!\r\n", rv);
        //return rv;
    }
    temp = ((g_mgm_mac[3]<<16) | (g_mgm_mac[4]<<8) | g_mgm_mac[5]);
    //temp++;
    temp += 2;
	
        


    out_mac[0] = g_mgm_mac[0];
    out_mac[1] = g_mgm_mac[1];
    out_mac[2] = g_mgm_mac[2];
    out_mac[3] = (temp >> 16) & 0xff;
    out_mac[4] = (temp >> 8) & 0xff;
    out_mac[5] = temp & 0xff;

    return 0;
}

int sw_vlan_inband_phy_if_mac_set(void)
{
    UINT8 mac[6];
    UINT8 mac_str[20];
    UINT8 buf[100];
    
    memset(mac, 0x00, sizeof(mac));
    sw_vlan_inband_phy_if_mac_gen(mac);

    memset(mac_str, 0x00, sizeof(mac_str));
    sprintf(mac_str, "%02x:%02x:%02x:%02x:%02x:%02x",
                    mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);

    memset(buf, 0x00, sizeof(buf));
    sprintf(buf, "ifconfig %s hw ether %s up promisc", g_inband_ifname, mac_str);
    sh_process_command(0, "knetctrl netif create IFName=eth1 addTag=no KeepRxTag=yes");   //eth1 knet interface
    sh_process_command(0, "knetctrl filter create DestType=NetIF DestID=1 StripTag=No priority=10");  //ingress knet filter for all vlan and all port

#if 0
    printf("knet if cmd ==> knetctrl netif create IFName=eth1 addTag=no KeepRxTag=yes \r\n");
    printf("knet filter cmd ==> knetctrl filter create DestType=NetIF DestID=1 StripTag=No priority=10 \r\n");
    printf("ifconfig cmd ==> %s \r\n",buf);
#endif
    system(buf);

#if 0
    sh_process_command(0, "knetctrl netif create vlan=1 RCPU=no ifname=eth1.1 AddTag=1");
    int i;
    int four_port_flag = 0;
    for(i=0 ; i<SYS_PORT_MAX ; i++)
    {
	if(i==SYS_PORT_MAX-1)
	{
		sh_process_command(0, "knetctrl filter create desttype=netif destid=2 striptag=1 priority=0 Vlan=1 Ingport=xe1");
		printf("xe1\r\n");
	}
	else if(i==SYS_PORT_MAX-2)
	{
		sh_process_command(0, "knetctrl filter create desttype=netif destid=2 striptag=1 priority=0 Vlan=1 Ingport=xe0");
		printf("xe0\r\n");
	}
	else
	{
		if(SYS_PON_PORT_MAX == 4 && four_port_flag == 0){
			int j;
			for(j=8 ; j<=11 ; j++){
				memset(buf, 0x00, sizeof(buf));
				sprintf(buf, "knetctrl filter create desttype=netif destid=2 striptag=1 priority=0 Vlan=1 Ingport=ge%d", j);
				sh_process_command(0, buf);
			}
			four_port_flag = 1;
		}

		if(SYS_PON_PORT_MAX == 4 && i >= 0 && i <= 3){
			memset(buf, 0x00, sizeof(buf));
			sprintf(buf, "knetctrl filter create desttype=netif destid=2 striptag=1 priority=0 Vlan=1 Ingport=ge%d", i);
			sh_process_command(0, buf);
			printf("ge%d\r\n",i);
		}else if(SYS_PON_PORT_MAX != 4){
			memset(buf, 0x00, sizeof(buf));
			sprintf(buf, "knetctrl filter create desttype=netif destid=2 striptag=1 priority=0 Vlan=1 Ingport=ge%d", i);
			sh_process_command(0, buf);
			printf("ge%d\r\n",i);
		}
	}
    }
#endif
    return 0;
}

int sw_vlan_inband_virtual_if_mac_gen(UINT8 *out_mac)
{
    int rv = 0;
    UINT32 temp = 0;
    

    rv = ts_get_mac_by_ifname(g_mgm_ifname, g_mgm_mac);
    if(rv != 0){
        print_err("==>[Error] ts_get_mac_by_ifname fail, rv = %d!\r\n", rv);
        //return rv;
    }
    temp = ((g_mgm_mac[3]<<16) | (g_mgm_mac[4]<<8) | g_mgm_mac[5]);
    //temp += 2;
    temp++;
  
    
 
    out_mac[0] = g_mgm_mac[0];
    out_mac[1] = g_mgm_mac[1];
    out_mac[2] = g_mgm_mac[2];
    out_mac[3] = (temp >> 16) & 0xff;
    out_mac[4] = (temp >> 8) & 0xff;
    out_mac[5] = temp & 0xff;

    return 0;
}

int sw_vlan_inband_virtual_if_mac_set(char *ifname, UINT8 *out_mac)
{
    UINT8 mac[6];
    UINT8 mac_str[20] = {0};
    UINT8 buf[100] =  {0};

    memset(mac, 0x00, sizeof(mac));
    sw_vlan_inband_virtual_if_mac_gen(mac);

    memset(mac_str, 0x00, sizeof(mac_str));
    sprintf(mac_str, "%02x:%02x:%02x:%02x:%02x:%02x",
                    mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);

    memset(buf, 0x00, sizeof(buf));
    sprintf(buf, "ifconfig %s hw ether %s", ifname, mac_str);
    system(buf);

    if(out_mac)
        memcpy(out_mac, mac, 6);
        
    return 0;
}

void sw_vlan_inband_set_upArpCopyToCpu_flag(UINT8 enable)
{
    g_upArpCopyToCpu_flag = enable;
}

UINT8 sw_vlan_inband_get_upArpCopyToCpu_flag(void)
{
    return g_upArpCopyToCpu_flag;
}

int sw_vlan_inband_uplinkArpCopyToCpu_enable(UINT8 enable)
{
    int rv = 0;

    if(TRUE == enable){
        rv = bcm_field_entry_install(0, g_inband_eid);
        if(rv != 0){
            print_err("==>[Error] entry_install fail, rv = %d!\r\n", rv);
            return rv;
        }
        sw_vlan_inband_set_upArpCopyToCpu_flag(TRUE);
    }
    else{
        rv = bcm_field_entry_remove(0, g_inband_eid);
        if(rv != 0){
            print_err("==>[Error] entry_remove fail, rv = %d!\r\n", rv);
            return rv;
        }
        sw_vlan_inband_set_upArpCopyToCpu_flag(FALSE);
    }

    return 0;
}

//fp entry create 16 1
//fp qual 1 EtherType 0x0806 0xffff
//fp qual 1 InPorts ge10,ge11,ge12,ge13,xe0,xe1 0xffffffffffff
//fp action add 1 bcmFieldActionCopyToCpu 0 0
//fp entry install 1
int sw_vlan_inband_uplinkArpCopyToCpu_init(void)
{
    int rv = 0;
    int  ether_data, ether_mask;
    bcm_pbmp_t    InPorts_data;
    bcm_pbmp_t    InPorts_mask;
    bcm_port_t bcm_port;
    UINT8 port;

    rv = bcm_field_entry_create(0, g_inband_gid, &g_inband_eid);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] entry_create fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }
    rv = bcm_field_entry_prio_set(0, g_inband_eid, 0);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] prio_set fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }
    ether_data = 0x0806;
    ether_mask = 0xffff;
    rv = bcm_field_qualify_EtherType(0, g_inband_eid, ether_data, ether_mask);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] qualify_EtherType fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }

    BCM_PBMP_CLEAR(InPorts_mask);
    BCM_PBMP_NEGATE(InPorts_mask, InPorts_mask);
    BCM_PBMP_CLEAR(InPorts_data);
    //pon
    for(port = 1; port <= SYS_PON_PORT_MAX; port++){
        bcm_port = ponif_panel_to_sw(port);
        BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
    }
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

    rv = bcm_field_qualify_InPorts(0, g_inband_eid, InPorts_data, InPorts_mask);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] qualify_InPorts fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }
    rv = bcm_field_action_add(0, g_inband_eid, bcmFieldActionCopyToCpu, 0, 0);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] action_add fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }

    /*ARP packets are sent to CPU in queue 1 to avoid congestion */  
    rv = bcm_field_action_add(0, g_inband_eid, bcmFieldActionCosQCpuNew, 1, 0);
    if(rv != 0){
	fprintf(stderr,"==>%s():[Error] action_add fail, rv = %d!\r\n", __func__, rv);
	return rv;
    }	
    return 0;
}

/**
fp qset add DstMac
fp group create -2147483647 10
fp entry create 10 5 
fp qual 5 DstMac 33:33:ff:0:0:0 ff:ff:ff:00:00:00
fp action ports add 5 RedirectPbmp ge10,ge11,ge12,ge13,xe0,xe1
fp entry install 5	
**/
int sw_vlan_inbandv6_uplinkNSRedirectPbmp_init(void)
{
	int rv = 0;
	bcm_mac_t	mac_data, mac_mask;
	bcm_pbmp_t	RedirectPbmp_data;
	bcm_pbmp_t	RedirectPbmp_mask;
	bcm_port_t	bcm_port;
	UINT8 port;

	rv = bcm_field_entry_create(0, g_inband_gid, &g_inband_eid_v6);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] entry_create fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	mac_data[0] = 0x33;
	mac_data[1] = 0x33;
	mac_data[2] = 0xFF;

	mac_mask[0] = 0xFF;
	mac_mask[1] = 0xFF;
	mac_mask[2] = 0xFF;
	rv = bcm_field_qualify_DstMac(0, g_inband_eid_v6, mac_data, mac_mask);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] qualify_DstMac fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	BCM_PBMP_CLEAR(RedirectPbmp_mask);
	BCM_PBMP_NEGATE(RedirectPbmp_mask, RedirectPbmp_mask);
	BCM_PBMP_CLEAR(RedirectPbmp_data);
	//ge
	for(port = 1; port <= SYS_SW_GE_PORT_MAX; port++){
		bcm_port = geif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(RedirectPbmp_data, bcm_port);
	}
	//xge
	for(port = 1; port <= SYS_SW_XGE_PORT_MAX; port++){
		bcm_port = xgeif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(RedirectPbmp_data, bcm_port);
	}
	
	rv = bcm_field_action_ports_add(0, g_inband_eid_v6, bcmFieldActionRedirectPbmp, RedirectPbmp_data);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] action_add fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	rv = bcm_field_entry_install(0, g_inband_eid_v6);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] entry_install fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}
	
	return 0;
}


void sw_vlan_inband_virtual_if_add(UINT16 vid, UINT32 ipAddr, UINT32 mask, UINT8 *out_mac, UINT8 valid)
{
    UINT8 buf[100];
    UINT8 buf_1[100];
    char ifname[20];
    struct in_addr ip, netmask;
    
    memset(ifname, 0x00, sizeof(ifname));
    sprintf(ifname, "%s.%d", g_inband_ifname, vid);

	if(!valid){		//inband IPv6 address not existed
	    memset(buf, 0x00, sizeof(buf));
	    sprintf(buf, "vconfig add %s %d", g_inband_ifname, vid);
	    system(buf);
	    sw_vlan_inband_virtual_if_mac_set(ifname, out_mac);
	}
    ip.s_addr = htonl(ipAddr);
    netmask.s_addr = htonl(mask);
    memset(buf, 0x00, sizeof(buf));
    sprintf(buf_1, "ifconfig %s %s", ifname, inet_ntoa(ip));
    sprintf(buf, "%s netmask %s up", buf_1, inet_ntoa(netmask));
    system(buf);	
}

void sw_vlan_inbandv6_virtual_if_add(UINT16 vid, struct in6_addr ipAddr, UINT8 prefixlen, UINT8 *out_mac, UINT8 valid)
{
    UINT8 buf[100];
	UINT8 ipBuf[48];
    char ifname[20];
    
    memset(ifname, 0x00, sizeof(ifname));
    sprintf(ifname, "%s.%d", g_inband_ifname, vid);
    
    if(!valid){
		memset(buf, 0x00, sizeof(buf));
	    sprintf(buf, "vconfig add %s %d", g_inband_ifname, vid);
	    system(buf);
	    sw_vlan_inband_virtual_if_mac_set(ifname, out_mac);
    }

	sprintf(buf, "ifconfig %s add %s/%hhu up", ifname, inet_ntop(AF_INET6, (void*)&ipAddr, ipBuf, 48), prefixlen);
	system(buf);
#if 0
	if(vid == 100){
		system("ifconfig eth1 add 2019:9::9527:1000/64");
		system("ifconfig eth1.100 add 2019:8::9527:100/64");
		g_ip6_addr_added = 1;
	}
#endif
	
}


void sw_vlan_inband_virtual_if_del(UINT16 vid, UINT8 valid)
{
    UINT8 buf[100];
    char ifname[20];
    
    memset(ifname, 0x00, sizeof(ifname));
    sprintf(ifname, "%s.%d", g_inband_ifname, vid);

	memset(buf, 0x00, sizeof(buf));
	sprintf(buf, "ifconfig %s 0.0.0.0", ifname);
	system(buf);

	//print_err("valid_v6=%hhu",valid);
	if(!valid){		//IPv6 address not existed
	    memset(buf, 0x00, sizeof(buf));
	    sprintf(buf, "vconfig rem %s", ifname);
	    system(buf);
	}
}

void sw_vlan_inbandv6_virtual_if_del(UINT16 vid, struct in6_addr ipAddr, UINT8 prefixlen, UINT8 valid)
{
    UINT8 buf[100];
	UINT8 ipBuf[48];
    char ifname[20];
    
    memset(ifname, 0x00, sizeof(ifname));
    sprintf(ifname, "%s.%d", g_inband_ifname, vid);

	memset(buf, 0x00, sizeof(buf));
	sprintf(buf, "ifconfig %s del %s/%hhu", ifname, inet_ntop(AF_INET6, (void*)&ipAddr, ipBuf, 48), prefixlen);
	system(buf);

	if(!valid){		//IPv4 address not existed
	    memset(buf, 0x00, sizeof(buf));
	    sprintf(buf, "vconfig rem %s", ifname);
	    system(buf);
	}
}


//fp entry create 16 2
//fp qual 2 DstIp 11.11.11.2 0xffffffff
//fp action add 2 bcmFieldActionCopyToCpu 0 0
//fp entry install 2
int sw_vlan_inband_dipCopyToCpu_add(UINT32 dip, UINT32 mask, int *out_eid)
{
    int rv = 0;
    int eid;

    rv = bcm_field_entry_create(0, g_inband_gid, &eid);
    if(rv != 0){
        print_err("==>[Error] entry_create fail, rv = %d!\r\n", rv);
        return rv;
    }
    rv = bcm_field_entry_prio_set(0, eid,0);
    if(rv != 0){
        print_err("==>[Error] entry_create fail, rv = %d!\r\n", rv);
        return rv;
    }
    rv = bcm_field_qualify_DstIp(0, eid, dip, mask);
    if(rv != 0){
        print_err("==>[Error] qualify_DstIp fail, rv = %d!\r\n", rv);
        return rv;
    }
    rv = bcm_field_action_add(0, eid, bcmFieldActionCopyToCpu, 0, 0);
    if(rv != 0){
        print_err("==>[Error] action_add fail, rv = %d!\r\n", rv);
        return rv;
    }
    
    /* Packets destined to OLT IP are sent to CPU in queue 2 */
    rv = bcm_field_action_add(0, eid, bcmFieldActionCosQCpuNew, 2, 0);
    if(rv != 0){
	print_err("==>[Error] action_add fail, rv = %d!\r\n", rv);
    	return rv;
    }	
    rv = bcm_field_entry_install(0, eid);
    if(rv != 0){
        print_err("==>[Error] entry_install fail, rv = %d!\r\n", rv);
        return rv;
    }

    if(out_eid)
        *out_eid = eid;

    return 0;
}

int sw_icmp_ddos_flood_Gppackets(UINT32 dip, UINT32 mask, int *icmp_eid)
{
    int rv = 0; 
    int eid;
    char cmd[256];

    rv = bcm_field_entry_create(0, g_inband_gid, &eid);
    if(rv != 0){
        print_err("==>[Error] entry_create fail, rv = %d!\r\n", rv);
        return rv;
    }
    rv = bcm_field_entry_prio_set(0, eid,0); 
    if(rv != 0){
        print_err("==>[Error] entry_create fail, rv = %d!\r\n", rv);
        return rv;
    }
    rv = bcm_field_qualify_DstIp(0, eid, dip, mask);
    if(rv != 0){
        print_err("==>[Error] qualify_DstIp fail, rv = %d!\r\n", rv);
        return rv;
    }
    rv = bcm_field_qualify_IpProtocol(0, eid, 1, mask);
    if(rv != 0){
        print_err("==>[Error] ip_protocol add failed, rv = %d!\r\n", rv);
        return rv;
    }  
    rv = bcm_field_action_add(0, eid, bcmFieldActionGpCopyToCpu, 1, 1);
    if(rv != 0){
        print_err("==>[Error] action_add fail, rv = %d!\r\n", rv);
        return rv;
    }
    rv = bcm_field_action_add(0, eid, bcmFieldActionCosQCpuNew, 4, 0);
    if(rv != 0){
        print_err("==>[Error] action_add fail, rv = %d!\r\n", rv);
        return rv;
    }
    sh_process_command(0, "fp policer create PolId=5 mode=Committed cir=100 cbs=100 PacketBased=1");
    snprintf(cmd, sizeof(cmd),"fp policer attach entry=%d PolId=5 ",eid);

    int ret = sh_process_command(0, cmd);
    if (ret != 0) {
        print_err("Policer creation failed.");
    } 
    rv = bcm_field_entry_install(0, eid);
    if(rv != 0){
        print_err("==>[Error] entry_install fail, rv = %d!\r\n", rv);
        return rv;
    }
    if(icmp_eid)
        *icmp_eid = eid;
    return 0;
}

int sw_udp_ddos_flood_Gppackets(UINT32 dip, UINT32 mask, int *udp_eid)
{
    int rv = 0;
    int eid;
    char cmd[256];

    rv = bcm_field_entry_create(0, g_inband_gid, &eid);
    if(rv != 0){
        print_err("==>[Error] entry_create fail, rv = %d!\r\n", rv);
        return rv;
    }

    rv = bcm_field_entry_prio_set(0, eid, 0);
    if(rv != 0){
        print_err("==>[Error] entry_prio_set fail, rv = %d!\r\n", rv);
        return rv;
    }

    rv = bcm_field_qualify_DstIp(0, eid, dip, mask);
    if(rv != 0){
        print_err("==>[Error] qualify_DstIp fail, rv = %d!\r\n", rv);
        return rv;
    }

    rv = bcm_field_qualify_IpProtocol(0, eid, 17, mask); // 17 = UDP
    if(rv != 0){
        print_err("==>[Error] ip_protocol qualify fail, rv = %d!\r\n", rv);
        return rv;
    }

    rv = bcm_field_action_add(0, eid, bcmFieldActionGpCopyToCpu, 1, 1);
    if(rv != 0){
        print_err("==>[Error] action_add GpCopyToCpu fail, rv = %d!\r\n", rv);
        return rv;
    }

    rv = bcm_field_action_add(0, eid, bcmFieldActionCosQCpuNew, 5, 0);
    if(rv != 0){
        print_err("==>[Error] action_add CosQCpuNew fail, rv = %d!\r\n", rv);
        return rv;
    }

    // Create and attach UDP-specific policer (PolId=6)
/*    sh_process_command(0, "fp policer create PolId=6 mode=Committed cir=10 cbs=1 PacketBased=1");
    snprintf(cmd, sizeof(cmd), "fp policer attach entry=%d PolId=6", eid);

    int ret = sh_process_command(0, cmd);
    if (ret != 0) {
        print_err("Policer creation/attachment failed.");
    }
*/
    rv = bcm_field_entry_install(0, eid);
    if(rv != 0){
        print_err("==>[Error] entry_install fail, rv = %d!\r\n", rv);
        return rv;
    }

    if(udp_eid)
        *udp_eid = eid;

    return 0;
}

int sw_vlan_inbandv6_dipCopyToCpu_add(struct in6_addr dip, int *out_eid)
{
    int rv = 0;
    int eid;
	bcm_ip6_t ip;
	bcm_ip6_t mask;

	memcpy(ip, dip.__in6_u.__u6_addr8, 16);
	memset(mask, 0xFF, 16);
    rv = bcm_field_entry_create(0, g_inband_gid, &eid);
    if(rv != 0){
        print_err("==>[Error] entry_create fail, rv = %d!\r\n", rv);
        return rv;
    }
    rv = bcm_field_qualify_DstIp6(0, eid, ip, mask);
    if(rv != 0){
        print_err("==>[Error] qualify_DstIp fail, rv = %d!\r\n", rv);
        return rv;
    }
    rv = bcm_field_action_add(0, eid, bcmFieldActionCopyToCpu, 0, 0);
    if(rv != 0){
        print_err("==>[Error] action_add fail, rv = %d!\r\n", rv);
        return rv;
    }
    rv = bcm_field_entry_install(0, eid);
    if(rv != 0){
        print_err("==>[Error] entry_install fail, rv = %d!\r\n", rv);
        return rv;
    }

    if(out_eid)
        *out_eid = eid;
    
    return 0;
}

/**
	fp entry create 10 6 
	fp qual 6 srcip6 2019:8:0:0:0:0:9527:100 ffff:ffff:ffff:ffff:ffff:ffff:ffff:ffff	
	fp action ports add 6 RedirectPbmp ge10,ge11,ge12,ge13
	fp entry install 6
**/
int sw_vlan_inbandv6_srcIpRedirectPbmp_add(struct in6_addr dip, int *out_eid)
{
	int rv = 0;
	int eid;
	bcm_ip6_t data, mask;	
	bcm_pbmp_t	RedirectPbmp_data;
	bcm_pbmp_t	RedirectPbmp_mask;
	bcm_port_t	bcm_port;
	UINT8 port;

	rv = bcm_field_entry_create(0, g_inband_gid, &eid);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] entry_create fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	memcpy(data, dip.__in6_u.__u6_addr8, 16);
	memset(mask, 0xFF, 16);
	rv = bcm_field_qualify_SrcIp6(0, eid, data, mask);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] qualify_SrcIp6 fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	BCM_PBMP_CLEAR(RedirectPbmp_mask);
	BCM_PBMP_NEGATE(RedirectPbmp_mask, RedirectPbmp_mask);
	BCM_PBMP_CLEAR(RedirectPbmp_data);
	//ge
	for(port = 1; port <= SYS_SW_GE_PORT_MAX; port++){
		bcm_port = geif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(RedirectPbmp_data, bcm_port);
	}
	//xge
	for(port = 1; port <= SYS_SW_XGE_PORT_MAX; port++){
		bcm_port = xgeif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(RedirectPbmp_data, bcm_port);
	}
	
	rv = bcm_field_action_ports_add(0, eid, bcmFieldActionRedirectPbmp, RedirectPbmp_data);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] action_add fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	rv = bcm_field_entry_install(0, eid);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] entry_install fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	if(out_eid)
        *out_eid = eid;
	
	return 0;
}

//fp entry create 16 1
//fp qual 1 dstMac 0x33:33:ff:27:10:00 0xff:ff:ff:ff:ff:ff
//fp qual 1 InPorts ge10,ge11,ge12,ge13,xe0,xe1 0xffffffffffff
//fp action add 1 bcmFieldActionCopyToCpu 0 0
//fp entry install 1
int sw_vlan_inbandv6_dstMacCopyToCpu_add(struct in6_addr dip, int *out_eid)
{
    int rv = 0;
	int eid;
	bcm_mac_t	mac_data, mac_mask;
    int  ether_data, ether_mask;
    bcm_pbmp_t    InPorts_data;
    bcm_pbmp_t    InPorts_mask;
    bcm_port_t bcm_port;
    UINT8 port;

    rv = bcm_field_entry_create(0, g_inband_gid, &eid);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] entry_create fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }

    mac_data[0] = 0x33;
	mac_data[1] = 0x33;
	mac_data[2] = 0xFF;
	mac_data[3] = dip.__in6_u.__u6_addr8[13];
	mac_data[4] = dip.__in6_u.__u6_addr8[14];
	mac_data[5] = dip.__in6_u.__u6_addr8[15];
    memset(mac_mask, 0xFF, sizeof(mac_mask));
    rv = bcm_field_qualify_DstMac(0, eid, mac_data, mac_mask);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] qualify_EtherType fail, rv = %d!\r\n", __func__, rv);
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

    rv = bcm_field_qualify_InPorts(0, eid, InPorts_data, InPorts_mask);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] qualify_InPorts fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }
    rv = bcm_field_action_add(0, eid, bcmFieldActionCopyToCpu, 0, 0);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] action_add fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }

	rv = bcm_field_entry_install(0, eid);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] entry_install fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	if(out_eid)
        *out_eid = eid;

    return 0;
}




int sw_vlan_inband_dipCopyToCpu_del(int eid)
{
    int rv = 0;

    rv = bcm_field_entry_destroy(0, eid);
    if(rv != 0){
        print_err("==>[Error] eid = %d, rv = %d!", eid, rv);
        return rv;
    }

    return 0;
}

int sw_vlan_inbandv6_dipCopyToCpu_del(int eid)
{
    int rv = 0;

    rv = bcm_field_entry_destroy(0, eid);
    if(rv != 0){
        print_err("==>[Error] eid = %d, rv = %d!", eid, rv);
        return rv;
    }

    return 0;
}

int sw_vlan_inbandv6_srcIpRedirectPbmp_del(int eid)
{
	int rv = 0;

    rv = bcm_field_entry_destroy(0, eid);
    if(rv != 0){
        print_err("==>[Error] eid = %d, rv = %d!", eid, rv);
        return rv;
    }

    return 0;
}

int sw_vlan_inbandv6_dstMacCopyToCpu_del(int eid)
{
	int rv = 0;

    rv = bcm_field_entry_destroy(0, eid);
    if(rv != 0){
        print_err("==>[Error] eid = %d, rv = %d!", eid, rv);
        return rv;
    }

    return 0;
}


int sw_vlan_inband_if_add(UINT16 vid, UINT32 ipAddr, UINT32 mask, int *out_eid, int *icmp_eid, int *udp_eid,  UINT8 *out_mac, int *out_intf, UINT8 valid)
{
    int rv = 0;
    int ret = 0;

    sw_vlan_inband_virtual_if_add(vid, ipAddr, mask, out_mac, valid);
    ret = sw_icmp_ddos_flood_Gppackets(ipAddr, 0xffffffff, icmp_eid);
    if(ret != 0){
        print_err("==>[Error] Gppackets fail, ret = %d!", ret);
        return ret;
    }

    ret = sw_udp_ddos_flood_Gppackets(ipAddr, 0xffffffff, udp_eid);
    if(ret != 0){
        print_err("==>[Error] Gppackets fail, ret = %d!", ret);
        return ret;
    }

    rv = sw_vlan_inband_dipCopyToCpu_add(ipAddr, 0xffffffff, out_eid);
    if(rv != 0){
        print_err("==>[Error] dipCopyToCpu_add fail, rv = %d!", rv);
        return rv;
    }
	if(!valid){
	    rv = sw_ip_static_route_l3_intf_add(out_mac, vid, out_intf);
	    if(rv != 0){
	        print_err("==>[Error] route_intf_add fail, rv = %d!", rv);
	        return rv;
	    }
	}
    return 0;
}   

int sw_vlan_inband_if_del(UINT16 vid,int eid, int icmp_eid, int udp_eid, int intf, UINT8 valid)
{
    int rv = 0;
    int ret = 0;

    rv = sw_ip_static_route_l3_route_del_by_intf(intf);
    if(rv != 0){
        print_err("==>[Error] l3_route_del_by_intf fail, intf = %d, rv = %d!", intf, rv);
        return rv;
    }
	//print_err("valid_v6=%hhu",valid);
    sw_vlan_inband_virtual_if_del(vid, valid);
    ret = bcm_field_entry_destroy(0, icmp_eid);
    if(ret != 0){
        print_err("==>[Error] eid = %d, ret = %d!", eid, ret);
        return ret;
    }
    ret = bcm_field_entry_destroy(0, udp_eid);
    if(ret != 0){
        print_err("==>[Error] eid = %d, ret = %d!", udp_eid, ret);
        return ret;
    }
    rv = sw_vlan_inband_dipCopyToCpu_del(eid);
    if(rv != 0){
        print_err("==>[Error] vid = %d, eid = %d, rv = %d!", vid, eid, rv);
        return rv;
    }
	if(!valid){
    	rv = sw_ip_static_route_l3_intf_del(intf);
	    if(rv != 0){
	        print_err("==>[Error] intf = %d, rv = %d!", intf, rv);
	        return rv;
	    }
	}

    return 0;
}

int sw_vlan_inbandv6_if_del(sw_inbandCfg_entry_t *inbandCfgEntry)
{
    int rv = 0;

#if 1
    rv = sw_ip6_static_route_l3_route_del_by_intf(inbandCfgEntry->intf);
    if(rv != 0){
        print_err("==>[Error] l3_route_del_by_intf fail, intf = %d, rv = %d!", inbandCfgEntry->intf, rv);
        return rv;
    }
#endif
    sw_vlan_inbandv6_virtual_if_del(inbandCfgEntry->vid, inbandCfgEntry->ip6_addr, inbandCfgEntry->prefixlen, inbandCfgEntry->valid_v4);
    rv = sw_vlan_inbandv6_dipCopyToCpu_del(inbandCfgEntry->eid_v6);
    if(rv != 0){
        print_err("==>[Error] vid = %d, eid = %d, rv = %d!", inbandCfgEntry->vid, inbandCfgEntry->eid, rv);
        //return rv;
    }

	rv = sw_vlan_inbandv6_dstMacCopyToCpu_del(inbandCfgEntry->eid_dstmac);
    if(rv != 0){
        print_err("==>[Error] vid = %d, eid = %d, rv = %d!", inbandCfgEntry->vid, inbandCfgEntry->eid_dstmac, rv);
        //return rv;
    }

	rv = sw_vlan_inbandv6_srcIpRedirectPbmp_del(inbandCfgEntry->eid_srcip);
    if(rv != 0){
        print_err("==>[Error] vid = %d, eid = %d, rv = %d!", inbandCfgEntry->vid, inbandCfgEntry->eid_srcip, rv);
        //return rv;
    }
	
	if(!inbandCfgEntry->valid_v4){
    	rv = sw_ip_static_route_l3_intf_del(inbandCfgEntry->intf);
	    if(rv != 0){
	        print_err("==>[Error] intf = %d, rv = %d!", inbandCfgEntry->intf, rv);
	        return rv;
	    }
	}

    return 0;
}


int sw_vlan_inbandv6_if_add(UINT16 vid, struct in6_addr ipAddr, UINT8 prefixlen, int *out_eid, UINT8 *out_mac, int *out_intf, UINT8 valid)
{
    int rv = 0;

    sw_vlan_inbandv6_virtual_if_add(vid, ipAddr, prefixlen, out_mac, valid);
    rv = sw_vlan_inbandv6_dipCopyToCpu_add(ipAddr, out_eid);
    if(rv != 0){
        print_err("==>[Error] dipCopyToCpu_add fail, rv = %d!", rv);
        return rv;
    }
	if(!valid){
	    rv = sw_ip_static_route_l3_intf_add(out_mac, vid, out_intf);
	    if(rv != 0){
	        print_err("==>[Error] route_intf_add fail, rv = %d!", rv);
	        return rv;
	    }
	}

    return 0;
}   

//fp qset clear
//fp qset add EtherType
//fp qset add InPorts
//fp qset add DstIp
//fp group create 1 16
int sw_vlan_inband_init(void)
{
    int rv = 0;
	int prio;
    bcm_field_qset_t    qset;
    bcm_field_qualify_t qual;
    bcm_field_group_t   gid;
    int eid_1 = 0, eid_2 = 0;

	#if 0
    BCM_FIELD_QSET_INIT(qset);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyEtherType);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPorts);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDstIp);

	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifySrcIp6);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDstIp6);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDstMac);

	prio = BCM_FIELD_GROUP_PRIO_ANY;
    rv = bcm_field_group_create(0, qset, prio, &gid);
    if(rv != 0){
        fprintf(stderr,"==>%s():[Error] group_create fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }
    g_inband_gid = gid;
	#else
	g_inband_gid = sw_core_acl_adv_ip_group_get();
	#endif

    sw_vlan_inband_uplinkArpCopyToCpu_init();
	//sw_vlan_inbandv6_uplinkNSRedirectPbmp_init();

    return 0;
}

sw_inbandCfg_table_t *ts_sw_core_get_inbandCfgTable(void)
{
    return &g_inbandCfgTable;
}

sw_inbandCfg_entry_t *ts_allocateInbandCfgEntry(void)
{
    UINT16 index;

    for(index = 0; index < TS_INBAND_IP_MAX_NUM; index++){
        if(TRUE != g_inbandCfgTable.entry[index].valid){
            return &g_inbandCfgTable.entry[index];
        }
    }

    print_err("==>[Error] no resource");
    return NULL;
}

void ts_linkInbandCfgEntry(sw_inbandCfg_entry_t *inbandCfgEntry)
{
    inbandCfgEntry->valid = TRUE;
	inbandCfgEntry->valid_v4 = TRUE;
    if(!inbandCfgEntry->valid_v6){
		g_inbandCfgTable.num++;
    }
	//print_err("inbandCfgEntry=%p,valid=%hhu,valid_v4=%hhu,valid_v6=%hhu", inbandCfgEntry, inbandCfgEntry->valid, inbandCfgEntry->valid_v4, inbandCfgEntry->valid_v6);

    if(TRUE != sw_vlan_inband_get_upArpCopyToCpu_flag())
        sw_vlan_inband_uplinkArpCopyToCpu_enable(TRUE);
}

void ts_linkInbandV6CfgEntry(sw_inbandCfg_entry_t *inbandCfgEntry)
{
    inbandCfgEntry->valid = TRUE;
	inbandCfgEntry->valid_v6 = TRUE;
    if(!inbandCfgEntry->valid_v4){
		g_inbandCfgTable.num++;
    }
	//print_err("inbandCfgEntry=%p,valid=%hhu,valid_v4=%hhu,valid_v6=%hhu", inbandCfgEntry, inbandCfgEntry->valid, inbandCfgEntry->valid_v4, inbandCfgEntry->valid_v6);
    //if(TRUE != sw_vlan_inband_get_upArpCopyToCpu_flag())
    //    sw_vlan_inband_uplinkArpCopyToCpu_enable(TRUE);
}


void ts_clearInbandCfgEntry(sw_inbandCfg_entry_t *inbandCfgEntry)
{
    memset(inbandCfgEntry, 0x00, sizeof(sw_inbandCfg_entry_t));
}

void ts_deleteInbandCfgEntry(sw_inbandCfg_entry_t *inbandCfgEntry)
{
    if(FALSE == inbandCfgEntry->valid || TRUE == inbandCfgEntry->valid_v6)
        return;
    
    ts_clearInbandCfgEntry(inbandCfgEntry);
    if(g_inbandCfgTable.num > 0)
        g_inbandCfgTable.num--;

    if((0 == g_inbandCfgTable.num) && (TRUE == sw_vlan_inband_get_upArpCopyToCpu_flag()))
        sw_vlan_inband_uplinkArpCopyToCpu_enable(FALSE);

    ts_sw_vlan_inband_ipForward_enable(FALSE);
	//print_err("valid=%hhu,valid_v4=%hhu,valid_v6=%hhu",inbandCfgEntry->valid, inbandCfgEntry->valid_v4, inbandCfgEntry->valid_v6);
}

void ts_deleteInbandV6CfgEntry(sw_inbandCfg_entry_t *inbandCfgEntry)
{
    if(FALSE == inbandCfgEntry->valid || TRUE == inbandCfgEntry->valid_v4)
        return;
    
    ts_clearInbandCfgEntry(inbandCfgEntry);
    if(g_inbandCfgTable.num > 0)
        g_inbandCfgTable.num--;
#if 0
    if((0 == g_inbandCfgTable.num) && (TRUE == sw_vlan_inband_get_upArpCopyToCpu_flag()))
        sw_vlan_inband_uplinkArpCopyToCpu_enable(FALSE);

    ts_sw_vlan_inband_ipForward_enable(FALSE);
#endif
	//print_err("valid=%hhu,valid_v4=%hhu,valid_v6=%hhu",inbandCfgEntry->valid, inbandCfgEntry->valid_v4, inbandCfgEntry->valid_v6);
}


void ts_deleteInbandCfgEntryList(void)
{
    memset(&g_inbandCfgTable, 0x00, sizeof(sw_inbandCfg_table_t));
}

sw_inbandCfg_entry_t *ts_searchInbandCfgEntry_by_vid(UINT16 vid)
{
    sw_inbandCfg_entry_t *inbandCfgEntry;
    UINT16 index, num = 0, total_num;

    total_num = g_inbandCfgTable.num;
    for(index = 0, num = 0; index < TS_INBAND_IP_MAX_NUM; index++){
        if(num >= total_num)
            return NULL;
        inbandCfgEntry = &g_inbandCfgTable.entry[index];
        if(TRUE != inbandCfgEntry->valid_v4)
            continue;

        if(inbandCfgEntry->vid == vid){
            return inbandCfgEntry;
        }
        num++;
    }

    return NULL;
}

sw_inbandCfg_entry_t *ts_searchInbandV6CfgEntry_by_vid(UINT16 vid)
{
    sw_inbandCfg_entry_t *inbandCfgEntry;
    UINT16 index, num = 0, total_num;

    total_num = g_inbandCfgTable.num;
    for(index = 0, num = 0; index < TS_INBAND_IP_MAX_NUM; index++){
        if(num >= total_num)
            return NULL;
        inbandCfgEntry = &g_inbandCfgTable.entry[index];
        if(TRUE != inbandCfgEntry->valid_v6)
            continue;

        if(inbandCfgEntry->vid == vid){
            return inbandCfgEntry;
        }
        num++;
    }

    return NULL;
}


sw_inbandCfg_entry_t *ts_searchInbandCfgEntry_by_subnet(UINT32 subnet)
{
    sw_inbandCfg_entry_t *inbandCfgEntry;
    UINT16 index, num = 0, total_num;
    UINT32 temp;

    total_num = g_inbandCfgTable.num;
    for(index = 0, num = 0; index < TS_INBAND_IP_MAX_NUM; index++){
        if(num >= total_num)
            return NULL;
        inbandCfgEntry = &g_inbandCfgTable.entry[index];
        if(TRUE != inbandCfgEntry->valid)
            continue;

        temp = (inbandCfgEntry->ip & inbandCfgEntry->mask);
        if(temp == (subnet & inbandCfgEntry->mask)){
            return inbandCfgEntry;
        }
        num++;
    }

    return NULL;
}

struct in6_addr ts_ipv6_subnet_calc(struct in6_addr ipAddr, UINT8 prefixlen)
{
	int len, num, index;
	UINT8 mask;
	//UINT8 ipbuf[48];
	struct in6_addr temp={0};

	if(prefixlen <= 0){
		return ipAddr;
	}

	len = prefixlen / 8;
	memcpy(temp.__in6_u.__u6_addr8, ipAddr.__in6_u.__u6_addr8, len);

	num = prefixlen % 8;
	for(mask=0, index=1; index<=num; index++){
		mask |= 0x1 << (8-index);
	}
	temp.__in6_u.__u6_addr8[len] = ipAddr.__in6_u.__u6_addr8[len] & mask;

	//print_err("IP=%s/%hhu,subnetmask=%s/%hhu",inet_ntop(AF_INET6, &ipAddr, ipbuf, sizeof(ipbuf)), prefixlen, inet_ntop(AF_INET6, &temp, ipbuf, sizeof(ipbuf)), prefixlen);

	return temp;
}

sw_inbandCfg_entry_t *ts_searchInbandV6CfgEntry_by_subnet(struct in6_addr subnet)
{
    sw_inbandCfg_entry_t *inbandCfgEntry;
    UINT16 index, num = 0, total_num;
    struct in6_addr temp={0};
	struct in6_addr destsub={0};
	//UINT8 ipbuf[48]={0};

    total_num = g_inbandCfgTable.num;
    for(index = 0, num = 0; index < TS_INBAND_IP_MAX_NUM; index++){
        if(num >= total_num)
            return NULL;
        inbandCfgEntry = &g_inbandCfgTable.entry[index];
        if(TRUE != inbandCfgEntry->valid)
            continue;
		
		//print_err("IP=%s/%hhu,subnetmask=%s/%hhu",inet_ntop(AF_INET6, &inbandCfgEntry->ip6_addr, ipbuf, sizeof(ipbuf)), inbandCfgEntry->prefixlen, inet_ntop(AF_INET6, &subnet, ipbuf, sizeof(ipbuf)), inbandCfgEntry->prefixlen);
		destsub = ts_ipv6_subnet_calc(inbandCfgEntry->ip6_addr, inbandCfgEntry->prefixlen);
        temp = ts_ipv6_subnet_calc(subnet, inbandCfgEntry->prefixlen);	
		
        if(!memcmp(&temp, &destsub, sizeof(temp))){
            return inbandCfgEntry;
        }
        num++;
    }

    return NULL;
}

sw_inbandCfg_entry_t *ts_searchInbandV6CfgEntry_by_subnet_mask(struct in6_addr subnet, UINT8 prefixlen)
{
    sw_inbandCfg_entry_t *inbandCfgEntry;
    UINT16 index, num = 0, total_num;
    struct in6_addr temp={0};
	struct in6_addr ipnet={0};

    total_num = g_inbandCfgTable.num;
    for(index = 0, num = 0; index < TS_INBAND_IP_MAX_NUM; index++){
        if(num >= total_num)
            return NULL;
        inbandCfgEntry = &g_inbandCfgTable.entry[index];
        if(TRUE != inbandCfgEntry->valid)
            continue;
		
        temp = ts_ipv6_subnet_calc(subnet, prefixlen);
		ipnet = ts_ipv6_subnet_calc(inbandCfgEntry->ip6_addr, prefixlen);
        if(!memcmp(&temp, &ipnet, sizeof(struct in6_addr))){
            return inbandCfgEntry;
        }
        num++;
    }

    return NULL;
}

sw_inbandCfg_entry_t *ts_searchInbandCfgEntry_by_subnet_mask(UINT32 subnet, UINT32 mask)
{
    sw_inbandCfg_entry_t *inbandCfgEntry;
    UINT16 index, num = 0, total_num;
    UINT32 temp;

    total_num = g_inbandCfgTable.num;
    for(index = 0, num = 0; index < TS_INBAND_IP_MAX_NUM; index++){
        if(num >= total_num)
            return NULL;
        inbandCfgEntry = &g_inbandCfgTable.entry[index];
        if(TRUE != inbandCfgEntry->valid)
            continue;

        temp = (inbandCfgEntry->ip & inbandCfgEntry->mask);
        if(temp == (subnet & mask)){
            return inbandCfgEntry;
        }
        num++;
    }

    return NULL;
}

sw_inbandCfg_entry_t *ts_searchInbandCfgEntry_by_intf(int intf)
{
    sw_inbandCfg_entry_t *inbandCfgEntry;
    UINT16 index, num = 0, total_num;

    total_num = g_inbandCfgTable.num;
    for(index = 0, num = 0; index < TS_INBAND_IP_MAX_NUM; index++){
        if(num >= total_num)
            return NULL;
        inbandCfgEntry = &g_inbandCfgTable.entry[index];
        if(TRUE != inbandCfgEntry->valid)
            continue;

        if(inbandCfgEntry->intf == intf){
            return inbandCfgEntry;
        }
        num++;
    }

    return NULL;
}

UINT8 ts_vlan_inband_is_all_proxy_arp_disable(void)
{
    sw_inbandCfg_entry_t *inbandCfgEntry;
    UINT16 index, num = 0, total_num;

    total_num = g_inbandCfgTable.num;
    for(index = 0, num = 0; index < TS_INBAND_IP_MAX_NUM; index++){
        if(num >= total_num)
            break;
        inbandCfgEntry = &g_inbandCfgTable.entry[index];
        if(TRUE != inbandCfgEntry->valid)
            continue;

        if(TRUE == inbandCfgEntry->proxy_arp){
            return FALSE;
        }
        num++;
    }

    return TRUE;
}

void ts_sw_vlan_inband_set_ipForward_flag(UINT8 enable)
{
    g_ipForward_flag = enable;
}

UINT8 ts_sw_vlan_inband_get_ipForward_flag(void)
{
    return g_ipForward_flag;
}

//echo 1 > /proc/sys/net/ipv4/conf/eth1.100/proxy_arp
//echo 1 > /proc/sys/net/ipv4/conf/eth1.100/proxy_arp_pvlan
void ts_sw_vlan_inband_proxy_arp_enable(UINT16 if_vlan, UINT8 enable)
{
    UINT8 buf[100];
    char ifname[20];
    UINT8 flag;

    if(TRUE == enable)
        flag = 1;
    else
        flag = 0;

    memset(ifname, 0x00, sizeof(ifname));
    sprintf(ifname, "%s.%d", TS_INBAND_IFNAME, if_vlan);
    
    memset(buf, 0x00, sizeof(buf));
    sprintf(buf, "echo %d > /proc/sys/net/ipv4/conf/%s/proxy_arp", flag, ifname);
    system(buf);
    
    memset(buf, 0x00, sizeof(buf));
    sprintf(buf, "echo %d > /proc/sys/net/ipv4/conf/%s/proxy_arp_pvlan", flag, ifname);
    system(buf);

}

//echo 1 >  /proc/sys/net/ipv4/ip_forward
void ts_sw_vlan_inband_ipForward_enable(UINT8 enable)
{
    if(TRUE == enable){
        if(TRUE != ts_sw_vlan_inband_get_ipForward_flag()){
            system("echo 1 > /proc/sys/net/ipv4/ip_forward");
            ts_sw_vlan_inband_set_ipForward_flag(TRUE);
        }
    }
    else{
        if(TRUE == ts_sw_vlan_inband_get_ipForward_flag() 
                && TRUE == ts_vlan_inband_is_all_proxy_arp_disable()){
                
            //system("echo 0 > /proc/sys/net/ipv4/ip_forward"); //masked by mandy @20190704 for zebra route
            ts_sw_vlan_inband_set_ipForward_flag(FALSE);
        }
    }
}

////////////////////////////////////////////////////////////////////////
/////cmd api

int sw_vlan_inband_ipaddr_set(char *data)
{
    int rv = EXIT_OK;
    sw_bound_msg *st = NULL;
    sw_inbandCfg_entry_t *p_inband_cfg=NULL;
    sw_inbandCfg_entry_t *inbandCfgEntry=NULL;
    int eid;
    int icmp_eid;
    int udp_eid;
    UINT8 mac[6];
    int intf;
    
    st = (sw_bound_msg *)data;
    p_inband_cfg = (sw_inbandCfg_entry_t *)st->msg;

	//check if inbound ipv6 address existed
	if(NULL == (inbandCfgEntry = ts_searchInbandV6CfgEntry_by_vid(p_inband_cfg->vid))){
		print_err("entry not found, Going to allocate a new one");
		inbandCfgEntry = ts_allocateInbandCfgEntry();
	    if(!inbandCfgEntry)
	        return ERR_NO_RESOURCE;
	}    
    
    rv = sw_vlan_inband_if_add(p_inband_cfg->vid, p_inband_cfg->ip, p_inband_cfg->mask, &eid, &icmp_eid,&udp_eid, mac, &intf, inbandCfgEntry->valid_v6);
    if(rv != 0){
        print_err("==>[Error] vid = %d, ip = 0x%08x, mask = 0x%08x, rv = %d!", p_inband_cfg->vid, p_inband_cfg->ip, p_inband_cfg->mask, rv);
        return rv;
    }
    
    //memcpy(inbandCfgEntry, p_inband_cfg, sizeof(sw_inbandCfg_entry_t));
    inbandCfgEntry->vid = p_inband_cfg->vid;
	inbandCfgEntry->ip = p_inband_cfg->ip;
	inbandCfgEntry->mask = p_inband_cfg->mask;
    inbandCfgEntry->admin_state = p_inband_cfg->admin_state;
    inbandCfgEntry->eid = eid;
    inbandCfgEntry->icmp_eid = icmp_eid;
    inbandCfgEntry->udp_eid = udp_eid;
	
	if(!inbandCfgEntry->valid){
		memcpy(inbandCfgEntry->mac, mac, 6);
    	inbandCfgEntry->intf = intf;
	}
	if(inbandCfgEntry->name[0] == 0){
		snprintf(inbandCfgEntry->name,12,"vlanif-%hu", inbandCfgEntry->vid);
		print_debug("vlanif name is:%s", inbandCfgEntry->name);
	}
    ts_linkInbandCfgEntry(inbandCfgEntry);

    #ifdef TS_CONFIG_HAVE_ZEBRA_ROUTE
    sw_ospf_mcast_l2_addr_add(p_inband_cfg->vid);
    sw_rip_mcast_l2_addr_add(p_inband_cfg->vid);
    //sw_ripng_mcast_l2_addr_add(p_inband_cfg->vid);
    //sw_ospfv3_mcast_l2_addr_add(p_inband_cfg->vid);
    #endif
    
    return EXIT_OK;
}

int sw_vlan_inband_ipaddr_del_one(char *data)
{
    int rv = EXIT_OK;
    sw_bound_msg *st = NULL;
    sw_inbandCfg_entry_t *p_inband_cfg;
    sw_inbandCfg_entry_t *inbandCfgEntry;
    UINT32 gateway = 0;

    st = (sw_bound_msg *)data;
    p_inband_cfg = (sw_inbandCfg_entry_t *)st->msg;

    inbandCfgEntry = ts_searchInbandCfgEntry_by_vid(p_inband_cfg->vid);
    if(!inbandCfgEntry)
        return SW_CORE_RT_VLAN_INBAND_NOT_EXIST;

	//print_err("valid_v6=%hhu",inbandCfgEntry->valid_v6);
    rv = sw_vlan_inband_if_del(inbandCfgEntry->vid, inbandCfgEntry->eid, inbandCfgEntry->icmp_eid, inbandCfgEntry->udp_eid, inbandCfgEntry->intf, inbandCfgEntry->valid_v6);
    if(rv != 0){
        print_err("==>[Error] vid = %d, eid = %d, rv = %d!", inbandCfgEntry->vid, inbandCfgEntry->eid, rv);
        return rv;
    }

    gateway = sw_get_mgmt_cfg_outband_gw_addr();
    if(gateway != 0 && TRUE == ts_ip_is_same_subnet(gateway, inbandCfgEntry->ip, inbandCfgEntry->mask)){
        sw_set_mgmt_cfg_outband_gw_addr(0);
    }

    inbandCfgEntry->valid_v4 = 0;
	if(!inbandCfgEntry->valid_v6)
    	ts_deleteInbandCfgEntry(inbandCfgEntry);

    return EXIT_OK;
}

int sw_vlan_inband_ip6addr_set(char *data)
{
    int rv = EXIT_OK;
    sw_bound_msg *st = NULL;
    sw_inbandCfg_entry_t *p_inband_cfg=NULL;
    sw_inbandCfg_entry_t *inbandCfgEntry=NULL;
    int eid=-1, eid_dstmac=-1, eid_srcip=-1;
    UINT8 mac[6];
    int intf;
    
    st = (sw_bound_msg *)data;
    p_inband_cfg = (sw_inbandCfg_entry_t *)st->msg;

	//check if inbound ipv4 address existed
	if(NULL == (inbandCfgEntry = ts_searchInbandCfgEntry_by_vid(p_inband_cfg->vid))){
		//print_err("entry not found, Going to allocate a new one");
		inbandCfgEntry = ts_allocateInbandCfgEntry();
	    if(!inbandCfgEntry)
	        return ERR_NO_RESOURCE;
	}    

    rv = sw_vlan_inbandv6_if_add(p_inband_cfg->vid, p_inband_cfg->ip6_addr, p_inband_cfg->prefixlen, &eid, mac, &intf, inbandCfgEntry->valid_v4);
    if(rv != 0){
        print_err("==>[Error] vid = %d, ip = 0x%08x, mask = 0x%08x, rv = %d!", p_inband_cfg->vid, p_inband_cfg->ip, p_inband_cfg->mask, rv);
        goto __ERR_EXIT;
    }

	rv = sw_vlan_inbandv6_dstMacCopyToCpu_add(p_inband_cfg->ip6_addr, &eid_dstmac);
    if(rv != 0){
        print_err("==>[Error] vid = %d, ip = 0x%08x, mask = 0x%08x, rv = %d!", p_inband_cfg->vid, p_inband_cfg->ip, p_inband_cfg->mask, rv);
        goto __ERR_EXIT;
    }

	rv = sw_vlan_inbandv6_srcIpRedirectPbmp_add(p_inband_cfg->ip6_addr, &eid_srcip);
	if(rv != 0){
        print_err("==>[Error] vid = %d, ip = 0x%08x, mask = 0x%08x, rv = %d!", p_inband_cfg->vid, p_inband_cfg->ip, p_inband_cfg->mask, rv);
        goto __ERR_EXIT;
    }
	
    //memcpy(inbandCfgEntry, p_inband_cfg, sizeof(sw_inbandCfg_entry_t));
	inbandCfgEntry->vid = p_inband_cfg->vid;
	inbandCfgEntry->ip6_addr = p_inband_cfg->ip6_addr;
	inbandCfgEntry->prefixlen = p_inband_cfg->prefixlen;
    inbandCfgEntry->eid_v6 = eid;
	inbandCfgEntry->eid_dstmac = eid_dstmac;
	inbandCfgEntry->eid_srcip = eid_srcip;
	
    if(!inbandCfgEntry->valid){
		memcpy(inbandCfgEntry->mac, mac, 6);
    	inbandCfgEntry->intf = intf;
    }
	if(inbandCfgEntry->name[0] == 0){
		snprintf(inbandCfgEntry->name,12,"vlanif-%hu", inbandCfgEntry->vid);
		print_debug("vlanif name is:%s", inbandCfgEntry->name);
	}
    ts_linkInbandV6CfgEntry(inbandCfgEntry);

    #ifdef TS_CONFIG_HAVE_ZEBRA_ROUTE
    sw_ripng_mcast_l2_addr_add(p_inband_cfg->vid);
    sw_ospfv3_mcast_l2_addr_add(p_inband_cfg->vid);
    #endif
    
    return EXIT_OK;
	
__ERR_EXIT:
	if(eid >= 0){
		rv = bcm_field_entry_destroy(0, eid);
		if(rv != 0){
	        print_err("==>[Error] destroy entry(%d) failed, rv = %d!", eid, rv);
	    }
	}

	if(eid_dstmac >= 0){
		rv = bcm_field_entry_destroy(0, eid_dstmac);
		if(rv != 0){
	        print_err("==>[Error] destroy entry(%d) failed, rv = %d!", eid_dstmac, rv);
	    }
	}

	if(eid_srcip >= 0){
		rv = bcm_field_entry_destroy(0, eid_srcip);
		if(rv != 0){
	        print_err("==>[Error] destroy entry(%d) failed, rv = %d!", eid_srcip, rv);
	    }
	}

	return rv;

}

int sw_vlan_inband_ip6addr_del_one(char *data)
{
    int rv = EXIT_OK;
    sw_bound_msg *st = NULL;
    sw_inbandCfg_entry_t *p_inband_cfg;
    sw_inbandCfg_entry_t *inbandCfgEntry;
    UINT32 gateway = 0;

    st = (sw_bound_msg *)data;
    p_inband_cfg = (sw_inbandCfg_entry_t *)st->msg;

    inbandCfgEntry = ts_searchInbandV6CfgEntry_by_vid(p_inband_cfg->vid);
    if(!inbandCfgEntry)
        return SW_CORE_RT_VLAN_INBAND_NOT_EXIST;
	//print_err("valid_v4=%hhu",inbandCfgEntry->valid_v4);
    rv = sw_vlan_inbandv6_if_del(inbandCfgEntry);
    if(rv != 0){
        print_err("==>[Error] vid = %d, eid = %d, rv = %d!", inbandCfgEntry->vid, inbandCfgEntry->eid, rv);
        return rv;
    }

	inbandCfgEntry->valid_v6 = 0;
	if(!inbandCfgEntry->valid_v4)
    	ts_deleteInbandCfgEntry(inbandCfgEntry);

    return EXIT_OK;
}


int sw_vlan_inband_proxy_arp_set(char *data)
{
    int rv = EXIT_OK;
    sw_bound_msg *st = NULL;
    sw_inbandCfg_entry_t *p_inband_cfg;
    sw_inbandCfg_entry_t *inbandCfgEntry;

    st = (sw_bound_msg *)data;
    p_inband_cfg = (sw_inbandCfg_entry_t *)st->msg;

    inbandCfgEntry = ts_searchInbandCfgEntry_by_vid(p_inband_cfg->vid);
    if(!inbandCfgEntry)
        return SW_CORE_RT_VLAN_INBAND_NOT_EXIST;

    if(TRUE == p_inband_cfg->proxy_arp){
        inbandCfgEntry->proxy_arp = TRUE;
        ts_sw_vlan_inband_proxy_arp_enable(p_inband_cfg->vid, TRUE);
        ts_sw_vlan_inband_ipForward_enable(TRUE);
    }
    else{
        inbandCfgEntry->proxy_arp = FALSE;
        ts_sw_vlan_inband_proxy_arp_enable(p_inband_cfg->vid, FALSE);
        ts_sw_vlan_inband_ipForward_enable(FALSE);
    }

    return EXIT_OK;
}

int sw_vlan_inband_ipaddr_get(int resp_mod, int cmd, char *data, int len)
{
    int rv = EXIT_OK;
    ipc_t rc = EXIT_OK;
    sw_bound_msg *st = NULL;
    sw_inbandCfg_entry_t *p_inband_cfg;
    sw_inbandCfg_entry_t *inbandCfgEntry;
    sw_inbandCfg_table_t *p_inbandCfgTable, *p_inbandCfgTable_shm;
    UINT8 temp = 0;

    st = (sw_bound_msg *)data;
    p_inband_cfg = (sw_inbandCfg_entry_t *)st->msg;

    if(0 != p_inband_cfg->vid){ //show one
        inbandCfgEntry = ts_searchInbandCfgEntry_by_vid(p_inband_cfg->vid);
        if(!inbandCfgEntry)
            return SW_CORE_RT_VLAN_INBAND_NOT_EXIST;
        rv = ipc_ack(resp_mod, cmd, (unsigned char *)inbandCfgEntry, sizeof(sw_inbandCfg_entry_t), &rc);
    }
    else{   //show all
        TS_CORE_SHM_PARAM_DEFINE
        TS_CORE_SHM_GET(st->key, sizeof(sw_inbandCfg_table_t), p_inbandCfgTable_shm)
    
        p_inbandCfgTable = ts_sw_core_get_inbandCfgTable();
        memcpy(p_inbandCfgTable_shm, p_inbandCfgTable, sizeof(sw_inbandCfg_table_t));

        TS_CORE_SHM_DETACH

        rv = ipc_ack(resp_mod, cmd, (unsigned char *)&temp, sizeof(UINT8), &rc);
    }
    
    if(rv != EXIT_OK)
        print_err("==>[Error] rv = %d!", rv);

    return RT_HAS_SEND_ACK;
}

int sw_vlan_inband_ip6addr_get(int resp_mod, int cmd, char *data, int len)
{
    int rv = EXIT_OK;
    ipc_t rc = EXIT_OK;
    sw_bound_msg *st = NULL;
    sw_inbandCfg_entry_t *p_inband_cfg;
    sw_inbandCfg_entry_t *inbandCfgEntry;
    sw_inbandCfg_table_t *p_inbandCfgTable, *p_inbandCfgTable_shm;
    UINT8 temp = 0;

    st = (sw_bound_msg *)data;
    p_inband_cfg = (sw_inbandCfg_entry_t *)st->msg;

    if(0 != p_inband_cfg->vid){ //show one
        inbandCfgEntry = ts_searchInbandV6CfgEntry_by_vid(p_inband_cfg->vid);
        if(!inbandCfgEntry)
            return SW_CORE_RT_VLAN_INBAND_NOT_EXIST;
        rv = ipc_ack(resp_mod, cmd, (unsigned char *)inbandCfgEntry, sizeof(sw_inbandCfg_entry_t), &rc);
    }
    else{   //show all
        TS_CORE_SHM_PARAM_DEFINE
        TS_CORE_SHM_GET(st->key, sizeof(sw_inbandCfg_table_t), p_inbandCfgTable_shm)
    
        p_inbandCfgTable = ts_sw_core_get_inbandCfgTable();
        memcpy(p_inbandCfgTable_shm, p_inbandCfgTable, sizeof(sw_inbandCfg_table_t));

        TS_CORE_SHM_DETACH

        rv = ipc_ack(resp_mod, cmd, (unsigned char *)&temp, sizeof(UINT8), &rc);
    }
    
    if(rv != EXIT_OK)
        print_err("==>[Error] rv = %d!", rv);

    return RT_HAS_SEND_ACK;
}


ipc_t sw_vlan_inband_cmd(int resp_mod, int cmd, char *data, int len)
{
    int rv = EXIT_OK;
    sw_bound_msg *st = NULL;
    sw_inbandCfg_entry_t *p_inband_cfg;

    st = (sw_bound_msg *)data;
    p_inband_cfg = (sw_inbandCfg_entry_t *)st->msg;
    if(len != sizeof(sw_bound_msg)){
        print_err("%s %d, unknown length, %d\n", __func__, __LINE__, len);
        return IPC_ERR_LEN;
    }
	//print_err("action=%d", st->action);
    switch(st->action){
        case CMD_SWITCH_VLAN_INBAND_IPADDR_SET:
            if(ts_searchInbandCfgEntry_by_vid(p_inband_cfg->vid))
                return SW_CORE_RT_VLAN_INBAND_EXIST;
            rv = sw_vlan_inband_ipaddr_set(data);
            break;
        case CMD_SWITCH_VLAN_INBAND_IPADDR_ALL_DEL:     //note: delete one
            rv = sw_vlan_inband_ipaddr_del_one(data);
            break;
		case CMD_SWITCH_VLAN_INBAND_IP6ADDR_SET:
            if(ts_searchInbandV6CfgEntry_by_vid(p_inband_cfg->vid))
                return SW_CORE_RT_VLAN_INBAND_EXIST;
            rv = sw_vlan_inband_ip6addr_set(data);
            break;
        case CMD_SWITCH_VLAN_INBAND_IP6ADDR_ALL_DEL:     //note: delete one
            rv = sw_vlan_inband_ip6addr_del_one(data);
            break;
        case CMD_SWITCH_VLAN_INBAND_PROXY_ARP_SET:
            rv = sw_vlan_inband_proxy_arp_set(data);
            break;
        case CMD_SWITCH_VLAN_INBAND_IPADDR_SHOW:
            rv = sw_vlan_inband_ipaddr_get(resp_mod, cmd, data, len);
            break;
		case CMD_SWITCH_VLAN_INBAND_IP6ADDR_SHOW:
            rv = sw_vlan_inband_ip6addr_get(resp_mod, cmd, data, len);
            break;

        default:
            print_debug("%s %d, unknown command, %d\n", __func__, __LINE__, st->action);
            break;
    }

    return rv;
}


#endif
/*ended by mandy @20190502*/

/////////////////////////////////////////////////////////////////

//outbound

int sw_outbound_ipaddr_set(char* ipaddr,char* net_mask)
{
	int rv = 0;
	char str_outbound[128]={0};

	unsigned long ipaddress,inband_ip_addr;
	unsigned long netmask,inband_netmask_addr;
	//char *net_mask = "255.255.255.0";

	PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(ipaddr,ipaddress,ipaddress)
	if((0xffffffff == ipaddress)||(0 == ipaddress)||(0x7f000001 == ipaddress)){
		printf("Warring, IP address is illegal.\n");
		return -1;
	}

	PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(net_mask,netmask,netmask)
	if((0xffffffff == netmask)||(0 == netmask)||(0x7f000001 == netmask)){
		printf("Warring, netmask is illegal.\n");
		return -1;
	}	

	inband_ip_addr = sw_get_mgmt_cfg_inband_ip_addr();
	inband_netmask_addr = sw_get_mgmt_cfg_inband_netmask();
	//printf("inbandip:0x%x,inbandmask:0x%x,inbandip:0x%x,inbandmask:0x%x\n",ipaddress,netmask,inband_ip_addr,inband_netmask_addr);
	/**
	if( (((ipaddress>>24)&0xff)&((netmask>>24)&0xff)&0xff) && 
		(((inband_ip_addr>>24)&0xff)&((inband_netmask_addr>>24)&0xff)&0xff)){
			if( (((ipaddress>>16)&0xff)&((netmask>>16)&0xff)&0xff) && 
				(((inband_ip_addr>>16)&0xff)&((inband_netmask_addr>>16)&0xff)&0xff)){
				if( (((ipaddress>>8)&0xff)&((netmask>>8)&0xff)&0xff) && 
					(((inband_ip_addr>>8)&0xff)&((inband_netmask_addr>>8)&0xff)&0xff)){
		
					printf(" The outband ip and inband ip cann't be in the same subnet.\n");
					return -2;
				}
		}
	}
	**/
	if((ipaddress&netmask == inband_ip_addr&inband_netmask_addr)||
		(ipaddress&netmask == inband_ip_addr&netmask)||
		(ipaddress&inband_netmask_addr == inband_ip_addr&inband_netmask_addr)){
		printf(" The outband ip and inband ip cann't be in the same subnet.\n");
		return -2;
	}
		
	sw_set_mgmt_cfg_outband_ip_addr(ipaddress);
	sw_set_mgmt_cfg_outband_netmask(netmask);

	sprintf(str_outbound, "%s %s %s %s %s %s", "ifconfig", "eth0", ipaddr, "netmask",net_mask,"up");
	system(str_outbound);
	
	return rv;
}

#if 0	//modified by mandy @20190425
int sw_outbound_gwaddr_set(char* ipaddr)
{
	int rv = 0;
	char str_gateway[128]={0};

	unsigned long ipaddress;

	PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(ipaddr,ipaddress,ipaddress)
	if((0xffffffff == ipaddress)||(0 == ipaddress)||(0x7f000001 == ipaddress)){
		printf("Warring, IP address is illegal.\n");
		return -1;
	}
		
	sw_set_mgmt_cfg_outband_gw_addr(ipaddress);

	sprintf(str_gateway, "%s %s %s %s %s %s", "route", "add", "default", "gw", ipaddr, "eth0");
	system(str_gateway);
	
	return rv;
}
#else
int System_Check(int result)
{
    if((-1 != result) && (WIFEXITED(result)) && (!(WEXITSTATUS(result))))
        return 0;
    else
        return -1;
}

int sw_outbound_gwaddr_set(char* ipaddr)
{
	int rv = 0;
	char str_gateway[128]={0};
	UINT32 temp = 0;
	UINT32 ipaddress = 0;
	struct in_addr gateway;
	int result =0;
	
	if(!ipaddr)
		return ERR_POINTER_NULL;

	ipaddress = ntohl((UINT32)inet_addr(ipaddr));

	temp = sw_get_mgmt_cfg_outband_gw_addr();

	//printf("==>core ipaddr = %s, ipaddress = 0x%08x\r\n", ipaddr, ipaddress);

	if(0 == ipaddress){	//del
		if(0 == temp)
			return SW_RT_GATEWAY_IP_NOT_EXIST;

		gateway.s_addr = htonl(temp);
		sprintf(str_gateway, "route del default gw %s", inet_ntoa(gateway));
		//printf("==>[del] str_gateway = %s\r\n", str_gateway);
		result = system(str_gateway);
		if(!System_Check(result)){	//success
			//sw_set_mgmt_cfg_outband_gw_addr(ipaddress);
		}
		else{	//fail
		    print_warn("==>[Warning] del fail, str_gateway = %s!", str_gateway);
			//return SW_RT_NETWORK_UNREACHABLE;
		}
        sw_set_mgmt_cfg_outband_gw_addr(0);
	}
	else{	//add
		if(0 != temp)
			return SW_RT_GATEWAY_IP_EXIST;
		
		sprintf(str_gateway, "route add default gw %s", ipaddr);
		//printf("==>[add] str_gateway = %s\r\n", str_gateway);
		result = system(str_gateway);
		if(!System_Check(result)){	//success
			sw_set_mgmt_cfg_outband_gw_addr(ipaddress);
		}
		else{	//fail
			return SW_RT_NETWORK_UNREACHABLE;
		}
	}

	return rv;
}

#endif	//ended

int ts_get_netif_ip_and_netmask(char *ipaddress, char *netmask, char *name)
{
	int sock_get_ip;
	struct sockaddr_in *sin;
	struct sockaddr_in *mask;
	struct ifreq ifr_ip;  

	if (NULL == ipaddress || NULL == netmask){
		return EXIT_ERR;
	}
	
	if (-1 == (sock_get_ip=socket(AF_INET, SOCK_STREAM, 0)) )
	{
		 //printf("socket create failse...GetLocalIp!\n");
		 return EXIT_ERR;
	}

	memset (&ifr_ip, 0, sizeof(ifr_ip));
	strncpy (ifr_ip.ifr_name, name, sizeof(ifr_ip.ifr_name) - 1);

	if (ioctl (sock_get_ip, SIOCGIFADDR, &ifr_ip) < 0 )
	{
		return EXIT_ERR;
	}

	sin = (struct sockaddr_in *)&ifr_ip.ifr_addr;
	strcpy (ipaddress, (char *)inet_ntoa(sin->sin_addr));
	 
	if((ioctl(sock_get_ip, SIOCGIFNETMASK, &ifr_ip)) < 0 )	
	{  
		//printf("mac ioctl error\n");		
		return EXIT_ERR;
	}  
	
	mask = ( struct sockaddr_in * )&( ifr_ip.ifr_netmask );  
	strcpy (netmask, (char *)inet_ntoa(mask->sin_addr ));
	close(sock_get_ip);
	return EXIT_OK;
}



int sw_outbound_ipaddr_show(void *data)
{
	int rv = 0;
	char ip[18]={0};
	char mask[18]={0};
	char gw_str[18]={0};
	unsigned long ipaddr,netmask,gateway;
	sw_bound_msg *msg = NULL;

	ipaddr = sw_get_mgmt_cfg_outband_ip_addr();
	netmask = sw_get_mgmt_cfg_outband_netmask();
	gateway = sw_get_mgmt_cfg_outband_gw_addr();

	if(ipaddr == 0){
		rv = ts_get_netif_ip_and_netmask(ip,mask,"eth0");
		if(rv)
			return 0;
		PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(ip,ipaddr,ipaddr);
		PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(mask,netmask,netmask);
		//printf("%s[%d]:ip:%s,mask:%s\n",__func__,__LINE__,ip,mask);
		sw_set_mgmt_cfg_outband_ip_addr(ipaddr);
		sw_set_mgmt_cfg_outband_netmask(netmask);
	}else{
		sprintf(ip,"%hhu.%hhu.%hhu.%hhu",(ipaddr>>24)&0xff,(ipaddr>>16)&0xff,(ipaddr>>8)&0xff,ipaddr&0xff);
		sprintf(mask,"%hhu.%hhu.%hhu.%hhu",(netmask>>24)&0xff,(netmask>>16)&0xff,(netmask>>8)&0xff,netmask&0xff);
	}

	sprintf(gw_str,"%hhu.%hhu.%hhu.%hhu",(gateway>>24)&0xff,(gateway>>16)&0xff,(gateway>>8)&0xff,gateway&0xff);

	msg = (sw_bound_msg *)data;
	memcpy(msg->ip_addr,ip,sizeof(ip));
	memcpy(msg->net_mask,mask,sizeof(mask));
	memcpy(msg->gw_addr,gw_str,sizeof(gw_str));
	
	return RT_OK;
}


ipc_t sw_outbound_cmd(int resp_mod, int cmd, char *data, int len)
{
	sw_bound_msg *msg = NULL;
	ipc_t rc = IPC_OK;
	
	msg = (sw_bound_msg *)data;
	//check data length
	if(len != sizeof(sw_bound_msg)){
		print_err("%s %d, unknown length, %d\n", __func__, __LINE__, len);
		return IPC_ERR_LEN;
	}
	
	PRINT_LOG(PRINT_VAL, "%s[%d]:msg->action:%d",__func__,__LINE__, msg->action);
	switch(msg->action){		
		case CMD_SWITCH_CONFIG_OUTBOUND_IPADDR_SET:
			rc = sw_outbound_ipaddr_set(msg->ip_addr, msg->net_mask);
			break;
		case CMD_SWITCH_CONFIG_OUTBOUND_GWADDR_SET:
			rc = sw_outbound_gwaddr_set(msg->gw_addr);
			break;
		case CMD_SWITCH_CONFIG_OUTBOUND_IPADDR_SHOW:
			rc = sw_outbound_ipaddr_show((void*)data);	
	        ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sw_bound_msg), &rc);
	        rc = RT_HAS_SEND_ACK;
	        break;
		default:
			print_debug("%s %d, unknown command, %d\n", __func__, __LINE__, msg->action);
			break;
	}
	
	return rc;
}



