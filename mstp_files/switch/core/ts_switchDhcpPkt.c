/*
	Create by bert.lee@20181205
*/
#include <log.h>
#include <dhcp/ts_dhcpGlobal.h>
#include <ts_sw_system.h>
extern dhcp_logger_t g_dhcpPkrt_logging;
extern ts_dhcp_global_config 			g_ts_DhcpGlobalConfig;
void print_code_stream(u8_t *input, int size)
{
		int i = 0,j=0;
		printf("usr  begin:\r\n");
		for( i = 0; i < size;i++){
			j++;
			printf("%02X ",input[i]);
			if(j>=16)
			{
				printf("\r\n");
				j = 0;
			}
			
		}
		printf("\r\n");
}

void debug_print_code_stream(u8_t *input, int size)
{
		int i = 0,j=0;
		print_debug("usr  begin:\r\n");
		for( i = 0; i < size;i++){
			j++;
			print_debug("%02X ",input[i]);
			if(j>=16)
			{
				print_debug("\r\n");
				j = 0;
			}
			
		}
		print_debug("\r\n");
}

void ts_dhcp_dump_packet(bcm_pkt_t *pkt)
{
    int i, j=0;
    unsigned char *pkt_data = (unsigned char *)pkt->_pkt_data.data; 

    for(i=0; i<BCM_PKT_IEEE_LEN(pkt); i++){    
        j++;
        printf("%02x ", *pkt_data);
        pkt_data++;
        
        if(j>=16){
            printf("\r\n");
            j=0;
        }
    }

}

/***********************************************************************************************

************************************************************************************************/
int ts_checkDhcpOptionOrExist(unsigned int flags,unsigned char *data, unsigned int *is)
{
	u8_t *tmp_data = data;
	int done = 0;

	while(!done)
	{
		switch(tmp_data[0])
		{
			case TS_DHCP_OPTION255_END:
				print_debug("\r\n%-20s: %d\r\n","Option code",tmp_data[0]);
				//check end no exist
				*is = TS_DHCP_OPTION_CODE_NO;
				break;
			default:
				print_debug("\r\n%-20s: %d\r\n","Option code",tmp_data[0]);
				print_debug("\r\n%-20s: %d\r\n","Option length",tmp_data[1]);
				print_debug("\r\n%-20s: ","Option data");
				if( flags == tmp_data[0] )
				{
					*is = TS_DHCP_OPTION_CODE_EXIST;
					done = 1;
				}
				tmp_data = tmp_data + tmp_data[1] + 2;
				break;
		}
	}
	return 0;
}

/***********************************************************************************************
ts_DhcpOptionAction();
DROP
KEEP
REPLACE
************************************************************************************************/

int	ts_DhcpOptionAction(int opcode_flags,TS_DHOP_ACTION_T action, u8_t *src_data, u8_t *dest_data)
{
	u8_t *data = src_data;
	//u8_t *temp_data = NULL;
	//u8_t *temp_data2 = NULL;
	int length = 0;
	int done = 0;
	int data_len = 0;
	while(!done)
	{
		switch(data[0])
		{
			case TS_DHCP_PKT_PADDING:
				done = 1;
				break;
			default:
				if( opcode_flags == data[0] )
				{
					if( TS_DHOP_ACTION_DROP == action )
					{
						data = data + data[1] + 2;
						break;	
					}
					else if ( TS_DHOP_ACTION_KEEP == action )
					{
						
					}
					else if ( TS_DHOP_ACTION_REPLACE == action )
					{
						
					}
					done = 1;
				}
				else
				{
					length = data[1] + 2;
					memcpy(dest_data+data_len, data, length);
					//dest_data = tmp_data;
					data = data + data[1] + 2;
					data_len = data_len + length;
					
				}
				break;
		}
	}
	return 0;
}

int g_temp_Relayclient_count_num     = 0;
ts_dhcpRelayClientinfo g_temp_Relayclient_info[TS_MAX_DHCP_CLIENT_LENGTH] = {0};

int g_dhcp_Relayclient_count_num		= 0;
ts_dhcpRelayClientinfo g_dhcpRelay_global_ClientInfo[TS_MAX_DHCP_CLIENT_LENGTH] = {0};

int g_temp_client_count_num     = 0;
ts_dhcpRelayClientinfo g_temp_client_info[TS_MAX_DHCP_CLIENT_LENGTH] = {0};

int g_dhcp_client_count_num		= 0;
ts_dhcpRelayClientinfo g_dhcp_global_ClientInfo[TS_MAX_DHCP_CLIENT_LENGTH] = {0};

//int g_dhcpClientInfo_num = 0;
//ts_dhcpClientinfo g_dhcpClientinfo[ts_dhcpClientinfo] = {0};
#define DELAY_TIME_MILLISECOND 500    

ts_uint32 g_dhcpReplaySendArpRep = TS_DHCP_FLASE;
//set flags
ts_uint32 ts_recvArpReplyPktSet(ts_uint8 *srcMac)
{
	g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[0] = srcMac[0];
	g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[1] = srcMac[1];
	g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[2] = srcMac[2];
	g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[3] = srcMac[3];
	g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[4] = srcMac[4];
	g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[5] = srcMac[5];

	g_dhcpReplaySendArpRep = TS_DHCP_TRUE;
	return TS_DHCP_PKT_OK;
}
//get flags
ts_uint32 ts_recvArpReplyPktGet(ts_uint32 *recv_flags)
{
	*recv_flags = g_dhcpReplaySendArpRep;
	return TS_DHCP_PKT_OK;
}


TS_DHCP_CODE ts_TosendArpPktfromCpu(ts_uint16 vlan_id,ts_uint32 egrPort)
{
	ts_uint8 srcMac[6] = {0};
	ts_arpPktIPv4 arp_pkt;
	ts_uint8 *ifname = "eth0";
	char s_ipAddr[20] = {0};
	int src_ipAdd;
	ts_uint8 macAddr[6] = {0};
	ts_uint8 serverIp[4] = {0};
	ts_uint8 tx_data[256] = {0};
	ts_uint8 *sh_cmd[512]={0};
	ts_uint32 dport_id;
	ts_uint8  temp_data[128] = {0};
	ts_uint32 frame_length = 0;
	ts_uint8  temp_str[10] = {0};
	ts_uint32 data_i = 0;
	ts_uint32 rv=0;
	
	memset(&arp_pkt,0,sizeof(ts_arpPktIPv4));
	//ifname ip get
   ts_sysIPAddrGet(ifname, s_ipAddr);
   ts_ipstr_to_numeric(s_ipAddr, &src_ipAdd);

   ts_sysHWAddrGet(ifname, macAddr);
   ts_IPaddressTranslate(g_ts_DhcpGlobalConfig.dhcp_Reley.serverIp, serverIp);
	//fill pkt dmac&smac
	arp_pkt.dstMac[0] = 0xff; 
	arp_pkt.dstMac[1] = 0xff; 
	arp_pkt.dstMac[2] = 0xff; 
	arp_pkt.dstMac[3] = 0xff; 
	arp_pkt.dstMac[4] = 0xff; 
	arp_pkt.dstMac[5] = 0xff; 

	arp_pkt.srcMac[0] = macAddr[0];
	arp_pkt.srcMac[1] = macAddr[1];
	arp_pkt.srcMac[2] = macAddr[2];
	arp_pkt.srcMac[3] = macAddr[3];
	arp_pkt.srcMac[4] = macAddr[4];
	arp_pkt.srcMac[5] = macAddr[5];

	/* pkt  to uplink port*/
	arp_pkt.tpid = htons(0x8100);
	arp_pkt.vid	 = htons(vlan_id);

	/* arp protocol*/
	arp_pkt.ethtype =htons(0x0806);	
	arp_pkt.hwtype	= htons(0x0001);	
	arp_pkt.protype = htons(0x0800);
	arp_pkt.hwsize  = 0x6;
	arp_pkt.prosize = 0x4;
	arp_pkt.opcode  = htons(0x0001);    //request

	arp_pkt.send_mac[0]	= macAddr[0];
	arp_pkt.send_mac[1]	= macAddr[1];
	arp_pkt.send_mac[2]	= macAddr[2];
	arp_pkt.send_mac[3]	= macAddr[3];
	arp_pkt.send_mac[4]	= macAddr[4];
	arp_pkt.send_mac[5]	= macAddr[5];

	arp_pkt.send_ip[0] = src_ipAdd>>24;
	arp_pkt.send_ip[1] = (src_ipAdd>>16) & 0xff;
	arp_pkt.send_ip[2] = (src_ipAdd>>8)&0xff;
	arp_pkt.send_ip[3] = src_ipAdd & 0xff;

	arp_pkt.targ_ip[0]	= serverIp[0];
	arp_pkt.targ_ip[1]	= serverIp[1];
	arp_pkt.targ_ip[2]	= serverIp[2];
	arp_pkt.targ_ip[3]	= serverIp[3];
	
	frame_length = sizeof(ts_arpPktIPv4);
	memcpy(temp_data, &arp_pkt, sizeof(ts_arpPktIPv4));
	
//发送untag报文
	dport_id = if_panel_to_sw(egrPort);
	dport_id = 0x1<<dport_id;	
	for( data_i=0; data_i<frame_length; frame_length++ )
	{
		sprintf(temp_str,"%02x" , temp_data[data_i]);
		//printf(" %s",temp_data);
		strcat(tx_data,temp_data);
	}

	sprintf(sh_cmd, "tx 1 TXUnit=0 PortBitMap=0x%x UntagBitMap=0x%x DATA=%s"
							, dport_id, dport_id,tx_data);
	
	rv = sh_process_command(0, sh_cmd);
	if(TS_DHCP_PKT_OK != rv)
	{
		//printf("Send dhcp pkt failed rv(%d)! \r\n",rv);
		print_debug("==>>Failed to send message. rv(%d)! \r\n",rv);
		return TS_DHCP_PKT_SEND_FAIL;
	}

							
	print_debug("==>>dport_id(0x%x), sh_cmd(%s) \r\n",dport_id,sh_cmd);
	
	return TS_DHCP_PKT_OK;
}

/**/
void ts_tmpRecordClientinfo(u8_t *pkt_data, unsigned int tagif,unsigned char src_port, unsigned short *svid,unsigned short *cvid)
{

	int i = 0;
	int countNum = 0;
	unsigned char client_mac[6] = {0};
	int client_exsit_is = 0;
	countNum = g_temp_client_count_num;
	ts_MacaddressTranslate(pkt_data+6,client_mac);

	//test debug
	if(!(strncmp(pkt_data+TS_DHCP_PKT_DMAC_LEN,client_mac,TS_DHCP_PKT_DMAC_LEN)))
	{
		//printf(" strncmp(pkt_data+6,client_mac)) ===== 0  @@@@@ \r\n");
	}
	else
	{
		print_debug(" strncmp(pkt_data+6,client_mac)) no equa \r\n");
	}
	print_debug("src_port(%d), tagif(%d), client_mac(%02x:%02x:%02x:%02x:%02x:%02x), countNum(%d)",src_port,tagif, client_mac[0], client_mac[1], client_mac[2], client_mac[3], client_mac[4], client_mac[5],countNum);
	for(i=0; i<countNum; i++)
	{
		if( g_temp_client_info[i].Macaddr[0] == client_mac[0] &&
			g_temp_client_info[i].Macaddr[1] == client_mac[1] &&
			g_temp_client_info[i].Macaddr[2] == client_mac[2] &&
			g_temp_client_info[i].Macaddr[3] == client_mac[3] &&
			g_temp_client_info[i].Macaddr[4] == client_mac[4] &&
			g_temp_client_info[i].Macaddr[5] == client_mac[5] )
		{
			print_debug("=====>>>>>> i(%d), countNum(%d)",i,countNum);
			g_temp_client_info[i].ingress_port = src_port;
			if( src_port <= SYS_PON_PORT_MAX )   // 1-8 --> pon
			{
				//restore client mac & gemvid & svid & cvid
				//gemvid
				if( pkt_data[12] == 0x92 && pkt_data[13] == 0x00 )
				{
					g_temp_client_info[g_temp_client_count_num].gemVid 	= pkt_data[14]<<8;
					g_temp_client_info[g_temp_client_count_num].gemVid += pkt_data[15];
				}
				
				if(tagif == 0)   //untag
				{
					
				}
				else if( tagif == 1 )  //tag svid
				{
					g_temp_client_info[g_temp_client_count_num].svid	= pkt_data[18]<<8;
					g_temp_client_info[g_temp_client_count_num].svid   +=  pkt_data[19];
				
					*svid = g_temp_client_info[g_temp_client_count_num].svid;
					*cvid = 0;
					print_debug(" pkt_data[18]=%02x, pkt_data[19]= %02x, *svid(%d)",pkt_data[18],pkt_data[19],*svid);
				}
				else if( tagif == 2 ) //tag svid + cvid
				{
					g_temp_client_info[g_temp_client_count_num].svid	=  pkt_data[18]<<8;
					g_temp_client_info[g_temp_client_count_num].svid   +=  pkt_data[19];
					*svid = g_temp_client_info[g_temp_client_count_num].svid;
					g_temp_client_info[g_temp_client_count_num].cvid	= pkt_data[22]<<8;
					g_temp_client_info[g_temp_client_count_num].cvid   += pkt_data[23];
					*cvid = g_temp_client_info[g_temp_client_count_num].cvid;
				}
				else
				{
					//TBD::
				}
				g_temp_client_info[g_temp_client_count_num].ingress_port = src_port;
				
				print_debug("\r\nGEMINFO gemVid=%d, svid=%d ,cvid = %d ,ingress_port = %d \r\n",g_temp_client_info[g_temp_client_count_num].gemVid,
					g_temp_client_info[g_temp_client_count_num].svid,
					g_temp_client_info[g_temp_client_count_num].cvid,
					g_temp_client_info[g_temp_client_count_num].ingress_port);
					
			}
			else
			{
				//src port --> uplink
				if(tagif == 0)   //untag
				{
					
				}
				else if( tagif == 1 )  //tag svid
				{
					g_temp_client_info[g_temp_client_count_num].svid	= pkt_data[14]<<8;
					g_temp_client_info[g_temp_client_count_num].svid   +=  pkt_data[15];
				
					*svid = g_temp_client_info[g_temp_client_count_num].svid;
					*cvid = 0;
					print_debug(" pkt_data[18]=%02x, pkt_data[19]= %02x, *svid(%d)",pkt_data[18],pkt_data[19],*svid);
				
				}
				else if( tagif == 2 ) //tag svid + cvid
				{
					g_temp_client_info[g_temp_client_count_num].svid	= pkt_data[14]<<8; 
					g_temp_client_info[g_temp_client_count_num].svid   += pkt_data[15];
					*svid = g_temp_client_info[g_temp_client_count_num].svid;
					g_temp_client_info[g_temp_client_count_num].cvid	= pkt_data[18]<<8; 
					g_temp_client_info[g_temp_client_count_num].cvid   += pkt_data[19];

					*cvid = g_temp_client_info[g_temp_client_count_num].cvid;
				}
				else
				{
					//TBD::
				}

				g_temp_client_info[g_temp_client_count_num].ingress_port = src_port;

				print_debug("\r\n UPLINK svid=%d ,cvid = %d ,ingress_port = %d \r\n",
					g_temp_client_info[g_temp_client_count_num].svid,
					g_temp_client_info[g_temp_client_count_num].cvid,
					g_temp_client_info[g_temp_client_count_num].ingress_port);
				
			}
			//memset(&g_temp_client_info[i],0,sizeof(ts_dhcpRelayClientinfo));
			client_exsit_is = 1;
			break;
		}
	}

	if( !client_exsit_is ) 
	{
		ts_MacaddressTranslate(pkt_data+6,g_temp_client_info[g_temp_client_count_num].Macaddr);
		print_debug("g_temp_client_info[%d].mac: %02x:%02x:%02x:%02x:%02x:%02x ",g_temp_client_count_num,g_temp_client_info[g_temp_client_count_num].Macaddr[0],
							g_temp_client_info[g_temp_client_count_num].Macaddr[1],
							g_temp_client_info[g_temp_client_count_num].Macaddr[2],
							g_temp_client_info[g_temp_client_count_num].Macaddr[3],
							g_temp_client_info[g_temp_client_count_num].Macaddr[4],
							g_temp_client_info[g_temp_client_count_num].Macaddr[5]);
		
		//printf("\r\n src_port: %d ,g_temp_client_count_num = %d \r\n",src_port,g_temp_client_count_num);
		
		if( src_port <= SYS_PON_PORT_MAX )   // 1-8 --> pon
		{
			//restore client mac & gemvid & svid & cvid
			//gemvid
			if( pkt_data[12] == 0x92 && pkt_data[13] == 0x00 )
			{
				g_temp_client_info[g_temp_client_count_num].gemVid 	= pkt_data[14]<<8;
				g_temp_client_info[g_temp_client_count_num].gemVid += pkt_data[15];
			}
			
			if(tagif == 0)   //untag
			{
				
			}
			else if( tagif == 1 )  //tag svid
			{
				g_temp_client_info[g_temp_client_count_num].svid	= pkt_data[18]<<8;
				g_temp_client_info[g_temp_client_count_num].svid   +=  pkt_data[19];
			
				*svid = g_temp_client_info[g_temp_client_count_num].svid;
				*cvid = 0;
				print_debug(" pkt_data[18]=%02x, pkt_data[19]= %02x, *svid(%d)",pkt_data[18],pkt_data[19],*svid);
			}
			else if( tagif == 2 ) //tag svid + cvid
			{
				g_temp_client_info[g_temp_client_count_num].svid	= (pkt_data[18]<<8 + pkt_data[19])&0xfff;
				*svid = g_temp_client_info[g_temp_client_count_num].svid;
				g_temp_client_info[g_temp_client_count_num].cvid	= (pkt_data[22]<<8 + pkt_data[23])&0xfff;
				*cvid = g_temp_client_info[g_temp_client_count_num].cvid;
			}
			else
			{
				//TBD::
			}
			g_temp_client_info[g_temp_client_count_num].ingress_port = src_port;
			
			print_debug("\r\nGEMINFO gemVid=%d, svid=%d ,cvid = %d ,ingress_port = %d \r\n",g_temp_client_info[g_temp_client_count_num].gemVid,
				g_temp_client_info[g_temp_client_count_num].svid,
				g_temp_client_info[g_temp_client_count_num].cvid,
				g_temp_client_info[g_temp_client_count_num].ingress_port);
				
		}
		else
		{
			//src port --> uplink
			if(tagif == 0)   //untag
			{
				
			}
			else if( tagif == 1 )  //tag svid
			{
				g_temp_client_info[g_temp_client_count_num].svid	= pkt_data[14]<<8;
				g_temp_client_info[g_temp_client_count_num].svid   +=  pkt_data[15];
			
				*svid = g_temp_client_info[g_temp_client_count_num].svid;
				*cvid = 0;
				print_debug(" pkt_data[18]=%02x, pkt_data[19]= %02x, *svid(%d)",pkt_data[18],pkt_data[19],*svid);
			
			}
			else if( tagif == 2 ) //tag svid + cvid
			{
				g_temp_client_info[g_temp_client_count_num].svid	= (pkt_data[14]<<8 + pkt_data[15])&0xfff;
				*svid = g_temp_client_info[g_temp_client_count_num].svid;
				g_temp_client_info[g_temp_client_count_num].cvid	= (pkt_data[18]<<8 + pkt_data[19])&0xfff;

				*cvid = g_temp_client_info[g_temp_client_count_num].cvid;
			}
			else
			{
				//TBD::
			}

			g_temp_client_info[g_temp_client_count_num].ingress_port = src_port;

			print_debug("\r\n UPLINK svid=%d ,cvid = %d ,ingress_port = %d \r\n",
				g_temp_client_info[g_temp_client_count_num].svid,
				g_temp_client_info[g_temp_client_count_num].cvid,
				g_temp_client_info[g_temp_client_count_num].ingress_port);
			
		}
		print_debug("==>g_temp_client_info[%d]mac: %02x:%02x:%02x:%02x:%02x:%02x \r\n",g_temp_client_count_num,g_temp_client_info[g_temp_client_count_num].Macaddr[0],\
			g_temp_client_info[g_temp_client_count_num].Macaddr[1],\
			g_temp_client_info[g_temp_client_count_num].Macaddr[2],\
			g_temp_client_info[g_temp_client_count_num].Macaddr[3],\
			g_temp_client_info[g_temp_client_count_num].Macaddr[4],\
			g_temp_client_info[g_temp_client_count_num].Macaddr[5]);
		g_temp_client_count_num++;	
		
		if(g_temp_client_count_num >= TS_MAX_DHCP_CLIENT_LENGTH) 
			g_temp_client_count_num = 0;
	}
}

	
#if 0

int ts_RealRelayClientinfofind(ts_dhcpRelayClientinfo *client_info,int *flags)
{
	int i =0,count_num =0;
	int  tem_flags = 0;
	
	count_num = g_dhcp_client_count_num;

	for(i=0;i<count_num;i++)
	{
		if( g_dhcpRelay_global_ClientInfo[i].Macaddr[0] == client_info->Macaddr[0] && 
			 g_dhcpRelay_global_ClientInfo[i].Macaddr[1] == client_info->Macaddr[1] && 
			  g_dhcpRelay_global_ClientInfo[i].Macaddr[2] == client_info->Macaddr[2] && 
			   g_dhcpRelay_global_ClientInfo[i].Macaddr[3] == client_info->Macaddr[3] && 
			    g_dhcpRelay_global_ClientInfo[i].Macaddr[4] == client_info->Macaddr[4] && 
			     g_dhcpRelay_global_ClientInfo[i].Macaddr[5] == client_info->Macaddr[5] )	     
		{
			tem_flags = 1;
			memcpy(client_info, &g_dhcpRelay_global_ClientInfo[i],sizeof(ts_dhcpRelayClientinfo))
		}
	}

	if( tem_flags )
	{
		*flags = TS_DHCP_TRUE;
	}
	else
	{
		*flags = TS_DHCP_FLASE;
	}
	
	return TS_DHCP_PKT_OK;
}


void ts_RealRelayClientinfoclear(unsigned char *client_mac)
{
	int i =0,count_num =0;
	int  flags = 0;
	count_num = g_dhcp_client_count_num;
	for(i=0;i<count_num;i++)
	{
		if( g_dhcpRelay_global_ClientInfo[i].Macaddr[0] == client_mac[0] && 
			 g_dhcpRelay_global_ClientInfo[i].Macaddr[1] == client_mac[1] && 
			  g_dhcpRelay_global_ClientInfo[i].Macaddr[2] == client_mac[2] && 
			   g_dhcpRelay_global_ClientInfo[i].Macaddr[3] == client_mac[3] && 
			    g_dhcpRelay_global_ClientInfo[i].Macaddr[4] == client_mac[4] && 
			     g_dhcpRelay_global_ClientInfo[i].Macaddr[5] == client_mac[5]  )
		{
			flags = 1;
			g_dhcp_client_count_num--;
			memset(&g_dhcpRelay_global_ClientInfo[i],0,sizeof(ts_dhcpRelayClientinfo));
		}
				 
		if(flags)
		{	
			if( i == g_dhcp_client_count_num  )
			{
				memset(&g_dhcpRelay_global_ClientInfo[i],0,sizeof(ts_dhcpRelayClientinfo));
				
			}
			else
			{
				memcpy(&g_dhcpRelay_global_ClientInfo[i],&g_dhcpRelay_global_ClientInfo[i+1],sizeof(ts_dhcpRelayClientinfo));
			}
		}
	}
	
}

void ts_RecordRealRelayClientinfo(u8_t *pkt_data, unsigned int tagif,unsigned int src_port, unsigned short *svid,unsigned short *cvid, unsigned char *ipaddr)
{
	ts_MacaddressTranslate(pkt_data+6,g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].Macaddr);
	printf("\r\nts_RecordRealRelayClientinfo[%d].mac: %02x:%02x:%02x:%02x:%02x:%02x  \r\n",g_dhcp_client_count_num,g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].Macaddr[0],
						g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].Macaddr[1],
						g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].Macaddr[2],
						g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].Macaddr[3],
						g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].Macaddr[4],
						g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].Macaddr[5]);
	
	printf("\r\n src_port: %d ,g_temp_client_count_num = %d \r\n",src_port,g_dhcp_client_count_num);

	g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].Ipaddr[0] = ipaddr[0];
	g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].Ipaddr[1] = ipaddr[1];
	g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].Ipaddr[2] = ipaddr[2];
	g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].Ipaddr[3] = ipaddr[3];
	printf("\r\nts_RecordRealRelayClientinfo[%d].ip: %d.%d.%d.%d \r\n",g_dhcp_client_count_num,g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].Ipaddr[0],
						g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].Ipaddr[1],
						g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].Ipaddr[2],
						g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].Ipaddr[3]);

	if( src_port <= SYS_PON_PORT_MAX )	 // 1-8 --> pon
	{
		//restore client mac & gemvid & svid & cvid
		//gemvid
		if( pkt_data[12] == 0x92 && pkt_data[13] == 0x00 )
		{
			g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].gemVid	= (pkt_data[14]<<8 + pkt_data[15])&0xfff;
		}
		
		if(tagif == 0)	 //untag
		{
			
		}
		else if( tagif == 1 )  //tag svid
		{
			g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].svid	= (pkt_data[18]<<8 | pkt_data[19])&0xfff;
			printf(" pkt_data[18]=%02x, pkt_data[19]= %02x, %x",pkt_data[18],pkt_data[19],( pkt_data[18]<<8 | pkt_data[19]));
			*svid = g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].svid;
			*cvid = 0;
		}
		else if( tagif == 2 ) //tag svid + cvid
		{
			g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].svid	= (pkt_data[18]<<8 + pkt_data[19])&0xfff;
			*svid = g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].svid;
			g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].cvid	= (pkt_data[22]<<8 + pkt_data[23])&0xfff;
			*cvid = g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].cvid;
		}
		else
		{
			//TBD::
		}
		g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].ingress_port = src_port;
		printf("\r\nGEMINFO gemVid=%d, svid=%d ,cvid = %d ,ingress_port = %d \r\n",g_temp_client_info[g_temp_client_count_num].gemVid,
			g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].svid,
			g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].cvid,
			g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].ingress_port);
			
	}
	else
	{
		//src port --> uplink
		if(tagif == 0)	 //untag
		{
			
		}
		else if( tagif == 1 )  //tag svid
		{
			g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].svid	= (pkt_data[14]<<8 + pkt_data[15])&0xfff;
			*svid = g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].svid;
			*cvid = 0;
		}
		else if( tagif == 2 ) //tag svid + cvid
		{
			g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].svid	= (pkt_data[14]<<8 + pkt_data[15])&0xfff;
			*svid = g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].svid;
			g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].cvid	= (pkt_data[18]<<8 + pkt_data[19])&0xfff;

			*cvid = g_temp_client_info[g_dhcp_client_count_num].cvid;
		}
		else
		{
			//TBD::
		}

		g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].ingress_port = src_port;

		printf("\r\n UPLINK svid=%d ,cvid = %d ,ingress_port = %d \r\n",
			g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].svid,
			g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].cvid,
			g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num].ingress_port);
		
	}
	
	g_dhcp_client_count_num++;	
	
}

	#endif
ts_uint16 ts_checkIPHeadersum(ts_uint8 *ipHeader_data,ts_uint32 len)
{
	//ts_uint32 data_len = sizeof(ts_dhcpIpHearder);
	ts_uint32 data_i = 0;
	ts_uint8  *ptr_data = (ts_uint8 *)ipHeader_data;
	ts_uint64 sum = 0,tmp = 0; 	
	ts_uint16 hight=0,low=0,checkSum = 0;

	for(data_i=0; data_i<len;data_i+=2)
	{
		tmp += (ts_uint8)ptr_data[data_i]<<8;
		tmp += (ts_uint8)ptr_data[data_i+1];
		sum += tmp;
		tmp = 0;
	}

	low = sum&0x0000ffff;
	hight = sum>>16;

	checkSum = low + hight;
	checkSum = ~checkSum;
	return checkSum;
}

ts_uint16 ts_UdpCheckSum( ts_uint8 *udp_data, ts_uint32 len)
{
	ts_uint32 data_i = 0;
	ts_uint8  *ptr_data = (ts_uint8 *)udp_data;
	ts_uint64 sum = 0,tmp = 0; 	
	ts_uint16 hight=0,low=0,checkSum = 0;

	for(data_i=0; data_i<len;data_i+=2)
	{
		tmp += (ts_uint8)ptr_data[data_i]<<8;
		tmp += (ts_uint8)ptr_data[data_i+1];
		sum += tmp;
		tmp = 0;
	}

	low = sum&0x0000ffff;
	hight = sum>>16;

	checkSum = low + hight;
	checkSum = ~checkSum;
	
	return checkSum;
}

void ts_dhcpDiscoverGemvidGet(unsigned char *mac, ts_uint16 *gemvid)
{
	int i = 0;

	print_debug("mac[%02x:%02x:%02x:%02x:%02x:%02x]",mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
	for(i=0; i<TS_MAX_DHCP_CLIENT_LENGTH; i++)
	{
		if( mac[0] == g_temp_client_info[i].Macaddr[0] && 
			mac[1] == g_temp_client_info[i].Macaddr[1] && 
			mac[2] == g_temp_client_info[i].Macaddr[2] && 
			mac[3] == g_temp_client_info[i].Macaddr[3] && 
			mac[4] == g_temp_client_info[i].Macaddr[4] && 
			mac[5] == g_temp_client_info[i].Macaddr[5]  )
		{
			print_debug("i(%d),ingress_port(%d),gemvid(%d)",i,g_temp_client_info[i].ingress_port,g_temp_client_info[i].gemVid);
			*gemvid = g_temp_client_info[i].gemVid;
			break;
		}
		else
		{
			
		}
			
	}
//	print_debug("i(%d), *egrPort[%d]",i,*egrPort);
}

//dhcp discover
int	ts_dhcpDiscoverClientIgrPortRecord(ts_dhcpRelayClientinfo *info, unsigned int igrPort,unsigned int tagif,unsigned char src_port)
{
	
	return TS_DHCP_PKT_OK;	
}


//dhcp offer
void ts_dhcpOfferClientigrPortGet(unsigned char *cl_mac, ts_uint32 *igrPort)
{
	int i = 0;

	for(i=0; i<TS_MAX_DHCP_CLIENT_LENGTH; i++)
	{
		if( cl_mac[0] == g_temp_client_info[i].Macaddr[0] && 
			cl_mac[1] == g_temp_client_info[i].Macaddr[1] && 
			cl_mac[2] == g_temp_client_info[i].Macaddr[2] && 
			cl_mac[3] == g_temp_client_info[i].Macaddr[3] && 
			cl_mac[4] == g_temp_client_info[i].Macaddr[4] && 
			cl_mac[5] == g_temp_client_info[i].Macaddr[5]  )
		{
			*igrPort = g_temp_client_info[i].ingress_port;
			print_debug("debug====>> i(%d),ingress_port(%d),egess_port(%d)",i,g_temp_client_info[i].ingress_port,g_temp_client_info[i].egress_port);
			break;
		}
	}
	print_debug("cl_mac(%02x:%02x:%02x:%02x:%02x:%02x), i(%d), *igrPort(%d)",cl_mac[0],cl_mac[1],cl_mac[2],cl_mac[3], \
		cl_mac[4],cl_mac[5],i,*igrPort);
}

int	ts_dhcpOfferClientEgrPortRecord(unsigned char *cl_mac, ts_uint32 egrPort)
{
	int i = 0;
	int flags = 0;
	
	for(i=0; i<TS_MAX_DHCP_CLIENT_LENGTH; i++)
	{
		if( cl_mac[0] == g_temp_client_info[i].Macaddr[0] && 
			cl_mac[1] == g_temp_client_info[i].Macaddr[1] && 
			cl_mac[2] == g_temp_client_info[i].Macaddr[2] && 
			cl_mac[3] == g_temp_client_info[i].Macaddr[3] && 
			cl_mac[4] == g_temp_client_info[i].Macaddr[4] && 
			cl_mac[5] == g_temp_client_info[i].Macaddr[5]  )
		{
			g_temp_client_info[i].egress_port = egrPort;
			
			print_debug("debug==>  i(%d), egrPort(%d), igrPort(%d) \r\n",i,g_temp_client_info[i].egress_port,g_temp_client_info[i].ingress_port);
			flags = TS_DHCP_TRUE;
			break;
		}
	}

	if( (i== TS_MAX_DHCP_CLIENT_LENGTH) &&(flags != TS_DHCP_TRUE))
	{
		
		return TS_DHCP_PKT_NO_MAC_RECORD;
	}
	print_debug("i(%d), egrPort(%d), igrPort(%d) \r\n",i,g_temp_client_info[i].egress_port,g_temp_client_info[i].ingress_port);

	return TS_DHCP_PKT_OK;
	
}

//dhcp request
void ts_dhcpReqclientegrPortGet(unsigned char *mac, ts_uint32 *egrPort)
{
	int i = 0;

	print_debug("mac[%02x:%02x:%02x:%02x:%02x:%02x]",mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
	for(i=0; i<TS_MAX_DHCP_CLIENT_LENGTH; i++)
	{
		if( mac[0] == g_temp_client_info[i].Macaddr[0] && 
			mac[1] == g_temp_client_info[i].Macaddr[1] && 
			mac[2] == g_temp_client_info[i].Macaddr[2] && 
			mac[3] == g_temp_client_info[i].Macaddr[3] && 
			mac[4] == g_temp_client_info[i].Macaddr[4] && 
			mac[5] == g_temp_client_info[i].Macaddr[5]  )
		{
			*egrPort = g_temp_client_info[i].egress_port;
			print_debug("debug==> i(%d), *egrPort[%d],ingress_port(%d)",i,*egrPort,g_temp_client_info[i].ingress_port);
			break;
		}
		else
		{
			
		}
			
	}
	print_debug("i(%d), *egrPort[%d]",i,*egrPort);
}

int	ts_dhcpReqClientigrPortRecord(unsigned char *mac, ts_uint32 igrPort)
{
	int i = 0,j=0;
	int count_num =0,count = 0;
	int flags = 0;
	// form tmp find
	count_num = TS_MAX_DHCP_CLIENT_LENGTH;
	//count = g_dhcp_client_count_num;
	print_debug("mac(%02x:%02x:%02x:%02x:%02x:%02x), igrPort(%d)", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5],igrPort);
	for(i=0; i<count_num; i++)
	{
		if( mac[0] == g_temp_client_info[i].Macaddr[0] && 
			mac[1] == g_temp_client_info[i].Macaddr[1] && 
			mac[2] == g_temp_client_info[i].Macaddr[2] && 
			mac[3] == g_temp_client_info[i].Macaddr[3] && 
			mac[4] == g_temp_client_info[i].Macaddr[4] && 
			mac[5] == g_temp_client_info[i].Macaddr[5]  )
		{
			if( igrPort != g_temp_client_info[i].ingress_port )
					 g_temp_client_info[i].ingress_port = igrPort;

#if 0
			if( g_dhcp_client_count_num != 0 )
			{
				for(j=0; j<count; j++)
				{
					if( g_dhcpRelay_global_ClientInfo[i].Macaddr[0] == )
				}
			}
			else{
				memcpy(&g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num],&g_temp_client_info[i],sizeof(ts_dhcpRelayClientinfo));
				g_dhcp_client_count_num++;
			}
			
			
#endif
			print_debug("0000===> i(%d), mac(%02x:%02x:%02x:%02x:%02x:%02x), igrPort(%d),egrPort(%d)", i, mac[0], mac[1], mac[2], mac[3], mac[4], mac[5],igrPort,g_temp_client_info[i].egress_port);
	
			flags = TS_DHCP_TRUE;
			break;
		}
	}

	
	if( i == count_num && flags != TS_DHCP_TRUE )
	{
		return TS_DHCP_PKT_NO_MAC_RECORD;
	}
	print_debug("i(%d), mac(%02x:%02x:%02x:%02x:%02x:%02x), igrPort(%d),egrPort(%d)", i, mac[0], mac[1], mac[2], mac[3], mac[4], mac[5],igrPort,g_temp_client_info[i].egress_port);
	
	//g_temp_client_info[g_temp_client_count_num]

	return TS_DHCP_PKT_OK;
}

// dhcp ack
int ts_dhcpRealseClientRecordclear(unsigned char *mac)
{
	int flags = 0;
	int i =0,count_num =g_dhcp_client_count_num;
	for( i = 0 ; i< count_num; i++)
	{
		if( g_dhcp_global_ClientInfo[i].Macaddr[0] == mac[0] && 
			 g_dhcp_global_ClientInfo[i].Macaddr[1] == mac[1] && 
			  g_dhcp_global_ClientInfo[i].Macaddr[2] == mac[2] && 
			   g_dhcp_global_ClientInfo[i].Macaddr[3] == mac[3] && 
			    g_dhcp_global_ClientInfo[i].Macaddr[4] == mac[4] && 
			     g_dhcp_global_ClientInfo[i].Macaddr[5] == mac[5]  )
		{
			flags = TS_DHCP_TRUE;
			memset(&g_dhcp_global_ClientInfo[i],0,sizeof(ts_dhcpRelayClientinfo));
			g_dhcp_client_count_num--;
			break;
		}

		if( flags )
		{
			if( i == count_num )
			{
				memset(&g_dhcp_global_ClientInfo[i],0,sizeof(ts_dhcpRelayClientinfo));
			}
			else
			{
				memcpy(&g_dhcp_global_ClientInfo[i],&g_dhcp_global_ClientInfo[i+1],sizeof(ts_dhcpRelayClientinfo));
			}
		}
	}

	if( (i == count_num) && (flags != TS_DHCP_TRUE))
		return TS_DHCP_PKT_NO_MAC_RECORD;
	
	return TS_DHCP_PKT_OK;
}

int ts_dhcpAckClientEgrPortRecord(unsigned char *mac, ts_uint32 egrPort)
{
	int i =0,count_num =0;

	count_num = TS_MAX_DHCP_CLIENT_LENGTH;
	for(i=0;i<count_num;i++)
	{
		if( mac[0] == g_temp_client_info[i].Macaddr[0] && 
			mac[1] == g_temp_client_info[i].Macaddr[1] && 
			mac[2] == g_temp_client_info[i].Macaddr[2] && 
			mac[3] == g_temp_client_info[i].Macaddr[3] && 
			mac[4] == g_temp_client_info[i].Macaddr[4] && 
			mac[5] == g_temp_client_info[i].Macaddr[5]  )
		{
			print_debug("debug==> i(%d), egress_port(%d), ingress_port(%d) ",i,g_temp_client_info[i].egress_port,g_temp_client_info[i].ingress_port);
			if( g_temp_client_info[i].egress_port != egrPort)
				g_temp_client_info[i].egress_port == egrPort;


			/*Judging whether it exists*/

			
			//ts_MacaddressTranslate(unsigned char * s_mac, unsigned char * d_mac)
			memcpy(&g_dhcp_global_ClientInfo[g_dhcp_client_count_num],&g_temp_client_info[i],sizeof(ts_dhcpRelayClientinfo));
			g_dhcp_global_ClientInfo[g_dhcp_client_count_num].flags		 = TS_DHCP_TRUE;
			g_dhcp_client_count_num++;
			break;
		}
			
				 
	}
	
	if( i == count_num )
		return TS_DHCP_PKT_NO_MAC_RECORD;
	
	return TS_DHCP_PKT_OK;
}


/*
	dhcp relay
*/
/*discover阶段记录信息*/
void ts_tmpRecordRelayClientinfo(u8_t *pkt_data, unsigned int tagif,unsigned char src_port, unsigned short *svid,unsigned short *cvid)
{

	int i = 0;
	int countNum = 0;
	unsigned char client_mac[6] = {0};

	countNum = g_temp_Relayclient_count_num;
	ts_MacaddressTranslate(pkt_data+6,client_mac);

	//test debug
	if(! (strncmp(pkt_data+TS_DHCP_PKT_DMAC_LEN,client_mac,TS_DHCP_PKT_DMAC_LEN)))
	{
		print_debug(" strncmp(pkt_data+6,client_mac)) ===== 0  @@@@@ \r\n");
	}
	else
	{
		print_debug(" strncmp(pkt_data+6,client_mac)) no equa \r\n");
	}
	
	for(i=0; i<countNum; i++)
	{
		if( g_temp_Relayclient_info[i].Macaddr[0] == client_mac[0] &&
			g_temp_Relayclient_info[i].Macaddr[1] == client_mac[1] &&
			g_temp_Relayclient_info[i].Macaddr[2] == client_mac[2] &&
			g_temp_Relayclient_info[i].Macaddr[3] == client_mac[3] &&
			g_temp_Relayclient_info[i].Macaddr[4] == client_mac[4] &&
			g_temp_Relayclient_info[i].Macaddr[5] == client_mac[5] )
		{
			memset(&g_temp_Relayclient_info[i],0,sizeof(ts_dhcpRelayClientinfo));
		}
	}
	ts_MacaddressTranslate(pkt_data+6,g_temp_Relayclient_info[g_temp_Relayclient_count_num].Macaddr);
	print_debug("\r\ng_temp_client_info[%d].mac: %02x:%02x:%02x:%02x:%02x:%02x  \r\n",g_temp_Relayclient_count_num,g_temp_Relayclient_info[g_temp_Relayclient_count_num].Macaddr[0],
						g_temp_Relayclient_info[g_temp_Relayclient_count_num].Macaddr[1],
						g_temp_Relayclient_info[g_temp_Relayclient_count_num].Macaddr[2],
						g_temp_Relayclient_info[g_temp_Relayclient_count_num].Macaddr[3],
						g_temp_Relayclient_info[g_temp_Relayclient_count_num].Macaddr[4],
						g_temp_Relayclient_info[g_temp_Relayclient_count_num].Macaddr[5]);
	
	print_debug("\r\n src_port: %d ,g_temp_Relayclient_count_num = %d \r\n",src_port,g_temp_Relayclient_count_num);
	//if()
	if( src_port <= SYS_PON_PORT_MAX )	 // 1-8 --> pon
	{
		//restore client mac & gemvid & svid & cvid
		//gemvid
		if( pkt_data[12] == 0x92 && pkt_data[13] == 0x00 )
		{
			g_temp_Relayclient_info[g_temp_Relayclient_count_num].gemVid	= (pkt_data[14]<<8 + pkt_data[15])&0xfff;
		}
		
		if(tagif == 0)	 //untag
		{
			
		}
		else if( tagif == 1 )  //tag svid
		{
			g_temp_Relayclient_info[g_temp_Relayclient_count_num].svid	= (pkt_data[18]<<8 | pkt_data[19])&0xfff;
			print_debug(" pkt_data[18]=%02x, pkt_data[19]= %02x, %x",pkt_data[18],pkt_data[19],( pkt_data[18]<<8 | pkt_data[19]));
			*svid = g_temp_Relayclient_info[g_temp_Relayclient_count_num].svid;
			*cvid = 0;
		}
		else if( tagif == 2 ) //tag svid + cvid
		{
			g_temp_Relayclient_info[g_temp_Relayclient_count_num].svid	= (pkt_data[18]<<8 + pkt_data[19])&0xfff;
			*svid = g_temp_Relayclient_info[g_temp_Relayclient_count_num].svid;
			g_temp_Relayclient_info[g_temp_Relayclient_count_num].cvid	= (pkt_data[22]<<8 + pkt_data[23])&0xfff;
			*cvid = g_temp_Relayclient_info[g_temp_Relayclient_count_num].cvid;
		}
		else
		{
			//TBD::
		}
		g_temp_Relayclient_info[g_temp_Relayclient_count_num].ingress_port = src_port;
		print_debug("\r\nGEMINFO gemVid=%d, svid=%d ,cvid = %d ,ingress_port = %d \r\n",g_temp_Relayclient_info[g_temp_Relayclient_count_num].gemVid,
			g_temp_Relayclient_info[g_temp_Relayclient_count_num].svid,
			g_temp_Relayclient_info[g_temp_Relayclient_count_num].cvid,
			g_temp_Relayclient_info[g_temp_Relayclient_count_num].ingress_port);
			
	}
	else
	{
		//src port --> uplink
		if(tagif == 0)	 //untag
		{
			
		}
		else if( tagif == 1 )  //tag svid
		{
			g_temp_Relayclient_info[g_temp_Relayclient_count_num].svid	= (pkt_data[14]<<8 + pkt_data[15])&0xfff;
			*svid = g_temp_Relayclient_info[g_temp_Relayclient_count_num].svid;
			*cvid = 0;
		}
		else if( tagif == 2 ) //tag svid + cvid
		{
			g_temp_Relayclient_info[g_temp_Relayclient_count_num].svid	= (pkt_data[14]<<8 + pkt_data[15])&0xfff;
			*svid = g_temp_Relayclient_info[g_temp_Relayclient_count_num].svid;
			g_temp_Relayclient_info[g_temp_Relayclient_count_num].cvid	= (pkt_data[18]<<8 + pkt_data[19])&0xfff;

			*cvid = g_temp_Relayclient_info[g_temp_Relayclient_count_num].cvid;
		}
		else
		{
			//TBD::
		}

		g_temp_Relayclient_info[g_temp_Relayclient_count_num].ingress_port = src_port;

		print_debug("\r\n UPLINK svid=%d ,cvid = %d ,ingress_port = %d \r\n",
			g_temp_Relayclient_info[g_temp_Relayclient_count_num].svid,
			g_temp_Relayclient_info[g_temp_Relayclient_count_num].cvid,
			g_temp_Relayclient_info[g_temp_Relayclient_count_num].ingress_port);
		
	}
	
	g_temp_Relayclient_count_num++;	
	if(g_temp_Relayclient_count_num >= TS_MAX_DHCP_CLIENT_LENGTH) 
		g_temp_Relayclient_count_num = 0;
	
}

	
//dhcp offer
void ts_dhcpOfferRelayClientigrPortGet(unsigned char *cl_mac, ts_uint32 *igrPort)
{
	int i = 0;
	
	for(i=0; i<TS_MAX_DHCP_CLIENT_LENGTH; i++)
	{
		if( cl_mac[0] == g_temp_Relayclient_info[i].Macaddr[0] && 
			cl_mac[1] == g_temp_Relayclient_info[i].Macaddr[1] && 
			cl_mac[2] == g_temp_Relayclient_info[i].Macaddr[2] && 
			cl_mac[3] == g_temp_Relayclient_info[i].Macaddr[3] && 
			cl_mac[4] == g_temp_Relayclient_info[i].Macaddr[4] && 
			cl_mac[5] == g_temp_Relayclient_info[i].Macaddr[5]  )
		{
			*igrPort = g_temp_Relayclient_info[i].ingress_port;
			break;
		}
	}
	
}

int ts_dhcpOfferRelayClientEgrPortRecord(unsigned char *cl_mac, ts_uint32 egrPort)
{
	int i = 0;
	int flags = 0;
	
	for(i=0; i<TS_MAX_DHCP_CLIENT_LENGTH; i++)
	{
		if( cl_mac[0] == g_temp_Relayclient_info[i].Macaddr[0] && 
			cl_mac[1] == g_temp_Relayclient_info[i].Macaddr[1] && 
			cl_mac[2] == g_temp_Relayclient_info[i].Macaddr[2] && 
			cl_mac[3] == g_temp_Relayclient_info[i].Macaddr[3] && 
			cl_mac[4] == g_temp_Relayclient_info[i].Macaddr[4] && 
			cl_mac[5] == g_temp_Relayclient_info[i].Macaddr[5]  )
		{
			g_temp_Relayclient_info[i].egress_port = egrPort;
			flags = TS_DHCP_TRUE;
			break;
		}
	}
	
	return TS_DHCP_PKT_OK;
}

//dhcp request
void ts_dhcpReqRelayclientegrPortGet(unsigned char *mac, ts_uint32 *egrPort)
{
	int i = 0;

	
	for(i=0; i<TS_MAX_DHCP_CLIENT_LENGTH; i++)
	{
		if( mac[0] == g_temp_Relayclient_info[i].Macaddr[0] && 
			mac[1] == g_temp_Relayclient_info[i].Macaddr[1] && 
			mac[2] == g_temp_Relayclient_info[i].Macaddr[2] && 
			mac[3] == g_temp_Relayclient_info[i].Macaddr[3] && 
			mac[4] == g_temp_Relayclient_info[i].Macaddr[4] && 
			mac[5] == g_temp_Relayclient_info[i].Macaddr[5]	)
		{
			*egrPort = g_temp_Relayclient_info[i].egress_port;
			break;
		}
			
	}
}

int ts_dhcpReqRelayClientigrPortRecord(unsigned char *mac, ts_uint32 igrPort)
{
	int i = 0,j=0;
	int count_num =0,count = 0;
	int flags = 0;
	// form tmp find
	count_num = TS_MAX_DHCP_CLIENT_LENGTH;
	//count = g_dhcp_client_count_num;

	for(i=0; i<count_num; i++)
	{
		if( mac[0] == g_temp_Relayclient_info[i].Macaddr[0] && 
			mac[1] == g_temp_Relayclient_info[i].Macaddr[1] && 
			mac[2] == g_temp_Relayclient_info[i].Macaddr[2] && 
			mac[3] == g_temp_Relayclient_info[i].Macaddr[3] && 
			mac[4] == g_temp_Relayclient_info[i].Macaddr[4] && 
			mac[5] == g_temp_Relayclient_info[i].Macaddr[5]	)
		{
			if( igrPort != g_temp_Relayclient_info[i].ingress_port )
					 g_temp_Relayclient_info[i].ingress_port = igrPort;

#if 0
			if( g_dhcp_client_count_num != 0 )
			{
				for(j=0; j<count; j++)
				{
					if( g_dhcpRelay_global_ClientInfo[i].Macaddr[0] == )
				}
			}
			else{
				memcpy(&g_dhcpRelay_global_ClientInfo[g_dhcp_client_count_num],&g_temp_client_info[i],sizeof(ts_dhcpRelayClientinfo));
				g_dhcp_client_count_num++;
			}
			
			
#endif
			flags = TS_DHCP_TRUE;
			break;
		}
	}


	if( i == count_num && flags != TS_DHCP_TRUE )
	{
		return TS_DHCP_PKT_NO_MAC_RECORD;
	}
	//g_temp_client_info[g_temp_client_count_num]

	return TS_DHCP_PKT_OK;
}

// dhcp ack
int ts_dhcpRealseRelayClientRecordclear(unsigned char *mac)
{
	int flags = 0;
	int i =0,count_num =g_dhcp_Relayclient_count_num;
	for( i = 0 ; i< count_num; i++)
	{
		if( g_dhcpRelay_global_ClientInfo[i].Macaddr[0] == mac[0] && 
			 g_dhcpRelay_global_ClientInfo[i].Macaddr[1] == mac[1] && 
			  g_dhcpRelay_global_ClientInfo[i].Macaddr[2] == mac[2] && 
			   g_dhcpRelay_global_ClientInfo[i].Macaddr[3] == mac[3] && 
				g_dhcpRelay_global_ClientInfo[i].Macaddr[4] == mac[4] && 
				 g_dhcpRelay_global_ClientInfo[i].Macaddr[5] == mac[5]  )
		{
			flags = TS_DHCP_TRUE;
			memset(&g_dhcpRelay_global_ClientInfo[i],0,sizeof(ts_dhcpRelayClientinfo));
			g_dhcp_Relayclient_count_num--;
			break;
		}

		if( flags )
		{
			if( i == count_num )
			{
				memset(&g_dhcpRelay_global_ClientInfo[i],0,sizeof(ts_dhcpRelayClientinfo));
			}
			else
			{
				memcpy(&g_dhcpRelay_global_ClientInfo[i],&g_dhcpRelay_global_ClientInfo[i+1],sizeof(ts_dhcpRelayClientinfo));
			}
		}
	}

	if( (i == count_num) && (flags != TS_DHCP_TRUE))
		return TS_DHCP_PKT_NO_MAC_RECORD;
	
	return TS_DHCP_PKT_OK;
	
}

int ts_dhcpAckRelayClientEgrPortRecord(unsigned char *mac, ts_uint32 egrPort)
{
	int i =0,count_num =0;

	count_num = g_temp_Relayclient_count_num;
	for(i=0;i<count_num;i++)
	{
		if( mac[0] == g_temp_Relayclient_info[i].Macaddr[0] && 
			mac[1] == g_temp_Relayclient_info[i].Macaddr[1] && 
			mac[2] == g_temp_Relayclient_info[i].Macaddr[2] && 
			mac[3] == g_temp_Relayclient_info[i].Macaddr[3] && 
			mac[4] == g_temp_Relayclient_info[i].Macaddr[4] && 
			mac[5] == g_temp_Relayclient_info[i].Macaddr[5]	)
		{
			if( g_temp_Relayclient_info[i].egress_port != egrPort)
				g_temp_Relayclient_info[i].egress_port == egrPort;

			//ts_MacaddressTranslate(unsigned char * s_mac, unsigned char * d_mac)
			memcpy(&g_dhcpRelay_global_ClientInfo[g_dhcp_Relayclient_count_num],&g_temp_Relayclient_info[i],sizeof(ts_dhcpRelayClientinfo));
			g_dhcp_global_ClientInfo[g_dhcp_Relayclient_count_num].flags 	 = TS_DHCP_TRUE;
			g_dhcp_Relayclient_count_num++;
			break;
		}
			
				 
	}
	
	if( i == count_num )
		return TS_DHCP_PKT_NO_MAC_RECORD;
	
	return TS_DHCP_PKT_OK;
}

int ts_dhcpClientInfoformtmp(ts_dhcpRelayClientinfo *client_info)
{
	int i = 0;

	print_debug("\r\nts_dhcpClientInfoformtmp==> clientMac: %02x:%02x:%02x:%02x:%02x:%02x tempNum(%d)\r\n",client_info->Macaddr[0],client_info->Macaddr[1]
		,client_info->Macaddr[2],client_info->Macaddr[3],client_info->Macaddr[4],client_info->Macaddr[5],g_temp_client_count_num);


	for(i=0;i<TS_MAX_DHCP_CLIENT_LENGTH;i++)
	{
		if( client_info->Macaddr[0] == g_temp_client_info[i].Macaddr[0] &&
			client_info->Macaddr[1] == g_temp_client_info[i].Macaddr[1] &&
			client_info->Macaddr[2] == g_temp_client_info[i].Macaddr[2] &&
			client_info->Macaddr[3] == g_temp_client_info[i].Macaddr[3] &&
			client_info->Macaddr[4] == g_temp_client_info[i].Macaddr[4] &&
			client_info->Macaddr[5] == g_temp_client_info[i].Macaddr[5] )
		{
			print_debug("\r\n found OK!!!  i = %d, mac: %02x:%02x:%02x:%02x:%02x:%02x\r\n",i,g_temp_client_info[i].Macaddr[0],g_temp_client_info[i].Macaddr[1]
		,g_temp_client_info[i].Macaddr[2],g_temp_client_info[i].Macaddr[3],g_temp_client_info[i].Macaddr[4],g_temp_client_info[i].Macaddr[5]);
			
			client_info->gemVid 		= g_temp_client_info[i].gemVid;
			client_info->ingress_port	= g_temp_client_info[i].ingress_port;
			client_info->svid			= g_temp_client_info[i].svid;
			client_info->cvid			= g_temp_client_info[i].cvid;

			client_info->Ipaddr[0]		= g_temp_client_info[i].Ipaddr[0];
			client_info->Ipaddr[1]		= g_temp_client_info[i].Ipaddr[1];
			client_info->Ipaddr[2]		= g_temp_client_info[i].Ipaddr[2];
			client_info->Ipaddr[3]		= g_temp_client_info[i].Ipaddr[3];

			print_debug("\r\ningress_port(%d), gemvid(%d), svid(%d), cvid(%d)\r\n", g_temp_client_info[i].ingress_port, g_temp_client_info[i].gemVid, g_temp_client_info[i].svid, g_temp_client_info[i].cvid);
			print_debug("\r\nIpaddress: %d.%d.%d.%d\r\n", g_temp_client_info[i].Ipaddr[0], g_temp_client_info[i].Ipaddr[1], g_temp_client_info[i].Ipaddr[2], g_temp_client_info[i].Ipaddr[3]);
			break;
			
		}
	}

	return TS_DHCP_PKT_OK;
}

int ts_dhcpDiscoverSectionIs(ts_uint8 *data, ts_uint32 *existIs)
{
	int done_i = 0;
	int offset_data = 0;

	while(!done_i)
	{
		switch(data[offset_data])
		{
			case TS_DHCP_OPTION53_CODE:
				if( data[offset_data+2]== TS_DHCP_MESSAGE_TYPE_DISCOVER)
				{
					*existIs = TS_DHCP_TRUE;
				}
				else
				{
					*existIs = TS_DHCP_FLASE;
				}
				done_i = TS_DHCP_TRUE;
				break;
			case TS_DHCP_OPTION255_END:
				*existIs = TS_DHCP_FLASE;
				done_i = TS_DHCP_TRUE;
				break;
			default:
				offset_data = offset_data + data[offset_data+1] + 2;
				break;
		}
	}

	return TS_DHCP_PKT_OK;
}


int ts_dhcpOptionNexistIs(ts_uint8 *data,ts_uint32 flags, ts_uint32 *op_exist_is)
{
	int done_i = 0;
	int offset_data = 0;
	
	while(!done_i)
	{
		switch(data[offset_data])
		{
			case TS_DHCP_OPTION60_CODE:
				if( flags == TS_DHCP_OPTION60_CODE )
				{
					*op_exist_is = TS_DHCP_TRUE;
					done_i = TS_DHCP_TRUE;
				}
				else
				{
					offset_data = offset_data + data[offset_data+1] + 2;
				}
				break;
			case TS_DHCP_OPTION82_CODE:
				if( flags == TS_DHCP_OPTION82_CODE )
				{
					*op_exist_is = TS_DHCP_TRUE;
					done_i = TS_DHCP_TRUE;
				}
				else
				{
					offset_data = offset_data + data[offset_data+1] + 2;
				}
				break;
			case TS_DHCP_OPTION255_END:
				*op_exist_is = TS_DHCP_FLASE;
				done_i = TS_DHCP_TRUE;
				break;
			default:
				offset_data = offset_data + data[offset_data+1] + 2;
				break;
		}
	}

	
	return TS_DHCP_PKT_OK;

}


int dhcpPortLocalServerDataCheck(ts_uint32 src_port)
{

	if(g_ts_DhcpGlobalConfig.local_server[src_port].server_ip[0] == 0x0 && 
		 g_ts_DhcpGlobalConfig.local_server[src_port].server_ip[1] == 0x0 &&
		 	g_ts_DhcpGlobalConfig.local_server[src_port].server_ip[2] == 0x0 &&
		 		g_ts_DhcpGlobalConfig.local_server[src_port].server_ip[3] == 0x0)
	{
		return TS_DHCP_PKT_NO_SERVER_IP;
	}

	if(g_ts_DhcpGlobalConfig.local_server[src_port].gw_addr[0] == 0x0 &&
		g_ts_DhcpGlobalConfig.local_server[src_port].gw_addr[1] == 0x0 &&
			g_ts_DhcpGlobalConfig.local_server[src_port].gw_addr[2] == 0x0 &&
				g_ts_DhcpGlobalConfig.local_server[src_port].gw_addr[3] == 0x0)
	{
		return TS_DHCP_PKT_NO_GW_ADDR;
	}

	if( g_ts_DhcpGlobalConfig.local_server[src_port].start_ip[0] == 0x0 && 
		g_ts_DhcpGlobalConfig.local_server[src_port].start_ip[1] == 0x0 &&
		g_ts_DhcpGlobalConfig.local_server[src_port].start_ip[2] == 0x0 &&
		g_ts_DhcpGlobalConfig.local_server[src_port].start_ip[3] == 0x0 )
	{
		return TS_DHCP_PKT_NO_IPPOOL;
	}
		
	return TS_DHCP_PKT_OK;
}

int ts_chechRequestIPisOutscope(ts_uint32 port_id, ts_uint8 *req_ip)
{
	ts_uint8 minip;
	ts_uint8 maxip;
	ts_uint8 i =0;

	minip = g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[3];
	maxip = g_ts_DhcpGlobalConfig.local_server[port_id].end_ip[3];
	if( req_ip[0] == g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[0] &&
			req_ip[1] == g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[1] &&
				req_ip[2] == g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[2] )
	{
		if(req_ip[3] < minip || (req_ip[3] > maxip) )
		{
			print_debug("OUT OF SCOPE! ");
			return TS_DHCP_PKT_OUT_OF_SCOPE;
		}
	}
	else
	{
		print_debug("OUT OF SCOPE.");
		return TS_DHCP_PKT_OUT_OF_SCOPE;
	}
	
	return TS_DHCP_PKT_OK;
}

int ts_RemoteClientFindIsexist(ts_uint32 port_id,ts_uint8 *cl_mac,ts_uint8 *cl_ip, ts_uint32 *ipPool_exist)
{
	ts_uint8 minip;
	ts_uint8 maxip;
	ts_uint8 i =0;

	minip = g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[3];
	maxip = g_ts_DhcpGlobalConfig.local_server[port_id].end_ip[3];

	for(i=minip; i<=maxip; i++)
	{
		if(g_ts_DhcpGlobalConfig.ipPool[port_id][i].flags == TS_DHCP_TRUE )
		{
			
			
			if( g_ts_DhcpGlobalConfig.Remote_client[port_id][i].client_ip[0] == cl_ip[0] &&
				g_ts_DhcpGlobalConfig.Remote_client[port_id][i].client_ip[1] == cl_ip[1] &&
				g_ts_DhcpGlobalConfig.Remote_client[port_id][i].client_ip[2] == cl_ip[2] &&
				g_ts_DhcpGlobalConfig.Remote_client[port_id][i].client_ip[3] == cl_ip[3] )
			{

				if( g_ts_DhcpGlobalConfig.Remote_client[port_id][i].client_mac[0] == cl_mac[0] &&
					g_ts_DhcpGlobalConfig.Remote_client[port_id][i].client_mac[1] == cl_mac[1] &&
					g_ts_DhcpGlobalConfig.Remote_client[port_id][i].client_mac[2] == cl_mac[2] &&
					g_ts_DhcpGlobalConfig.Remote_client[port_id][i].client_mac[3] == cl_mac[3] &&
					g_ts_DhcpGlobalConfig.Remote_client[port_id][i].client_mac[4] == cl_mac[4] &&
					g_ts_DhcpGlobalConfig.Remote_client[port_id][i].client_mac[5] == cl_mac[5] )
				{
					memset(&g_ts_DhcpGlobalConfig.ipPool[port_id][i],0x0,sizeof(ts_dhcpIPpoolTable));
					g_ts_DhcpGlobalConfig.ipPool[port_id][i].flags = TS_DHCP_FLASE;
					g_ts_DhcpGlobalConfig.ipPool[port_id][i].total_time = g_ts_DhcpGlobalConfig.local_server[port_id].leaseTime;
					
					memset(&g_ts_DhcpGlobalConfig.Remote_client[port_id][i],0x0,sizeof(dhcp_remote_client_info));
					
					print_debug("port_id(%d),ip_i(%d)--request ipaddr exist&&clean",port_id,i);
					*ipPool_exist = TS_DHCP_FLASE;
					return TS_DHCP_PKT_OK;
				}
				else
				{
					//ipaddr exist
					*ipPool_exist = TS_DHCP_TRUE;
					return TS_DHCP_PKT_OK;
				}
			}
			
			
		}
	}
	*ipPool_exist = TS_DHCP_FLASE;
	print_debug("port_id(%d),ip_i(%d)--request ipaddr no exist",port_id,i);
	return TS_DHCP_PKT_OK;
}

int ts_DhcpPktSend(ts_uint8 *dhcp_data,ts_uint32 dhcp_pkt_len,ts_uint16 vlanId,ts_uint8 src_port,ts_uint32 dst_port,ts_uint16 vlan_nid)
{
	char *sh_cmd[2300]={0};
	char prt_str[64]={0};
	u8_t tx_data[1600] = {0};
	u8_t temp_data[2] = {0};
	int  tx_data_len;
	//ts_uint32 dst_port;
	int i = 0;
	int rv = TS_DHCP_PKT_OK;
	//ts_uint64 sum = 0,tmp = 0; 
	ts_uint16  iphdr_checksum = 0,udp_checksum = 0;
	ts_uint32  offset_len =0, iphdr_offset = 0, udphdr_offset = 0;
	ts_uint16 ethType=0;
	ts_DhcpPacketHandle pktData;
	ts_dhcpIpHearder ipHdr_data;
	ts_dhcpUdpSubHdr UdpSub_data;
	ts_uint32 udpdub_len = 0;
	ts_uint32 ipHdr_len;
	ts_uint32 udpdata_totallen=0;
	ts_uint8  tmp_udpdata[1024] = {0};
	ts_uint32 dport_id;
	ts_uint32 tag_flags = 0;
	ts_uint32 del_svlan_flags = 0;
	ts_uint32 gemvid_offset = 0;
	ts_uint32 svlan_offset =0;
	ts_uint32 cvlan_offset = 0;
	ts_uint32 gemvid =0;
	ts_uint32 svid =0;
	ts_uint32 cvid =0;
	memset(&ipHdr_data,0,sizeof(ts_dhcpIpHearder));
	memset(&pktData,0,sizeof(ts_DhcpPacketHandle));
	memset(&UdpSub_data,0,sizeof(ts_dhcpUdpSubHdr));
	
	//printf("\r\n ############  ts_DhcpPktSend  ################ \r\n");
	//print_code_stream(dhcp_data,dhcp_pkt_len);
	//printf("\r\n ########################################### \r\n");
	print_debug("dhcp_pkt_len = %d,vlanID(%d),vlan_nid(%d),srcPort(%d),dst_port(%d)",dhcp_pkt_len,vlanId,vlan_nid,src_port,dst_port);
	ts_uint32 port_dhcpServerState;
	ts_dhcpLocalServerStateGet(src_port,&port_dhcpServerState);


	
	offset_len = offset_len + sizeof(ts_dhcpPktSrcDstMac);
	if(dhcp_data[offset_len]==0x92 && dhcp_data[offset_len+1] == 0x00)
	{
		gemvid_offset = offset_len;
		gemvid = dhcp_data[offset_len+2]<<8;
		gemvid += dhcp_data[offset_len+3];
		offset_len = offset_len + sizeof(ts_dhcpPktGemIDTpid);
	}

	if(dhcp_data[offset_len]==0x81 && dhcp_data[offset_len+1] == 0x00)
	{
		svlan_offset = offset_len;
		svid = dhcp_data[offset_len+2]<<8;
		svid += dhcp_data[offset_len+3];
		offset_len = offset_len + sizeof(ts_dhcpPktTagSVid);
		if( dhcp_data[offset_len]==0x81 && dhcp_data[offset_len+1] == 0x00 )
		{
			cvlan_offset = offset_len;
			cvid = dhcp_data[offset_len+2]<<8;
			cvid += dhcp_data[offset_len+3];
			offset_len = offset_len + sizeof(ts_dhcpPktTagCVid);
		}
	}

	ethType += (unsigned char)dhcp_data[offset_len] << 8;
	ethType += (unsigned char)dhcp_data[offset_len+1];

	print_debug("ethType(%04x),gemvid(%d),svid(%d),cvid(%d)",ethType,gemvid,svid,cvid);
	switch(ethType)
	{
		case TS_ETHER_TYPE_IPV4:
			//ip header check sum
			iphdr_offset = offset_len + sizeof(unsigned short); //remove etherType
			pktData.ip_hdr = (ts_dhcpIpHearder *)(dhcp_data+iphdr_offset);
			ipHdr_len = sizeof(ts_dhcpIpHearder);
			print_debug("old eth_header_chksum(%x), ipHdr_len(%d)",ntohs(pktData.ip_hdr->eth_header_chksum),ipHdr_len);
			pktData.ip_hdr->eth_header_chksum = 0x0;
			//print_code_stream(pktData.ip_hdr,ipHdr_len);
			iphdr_checksum = ts_checkIPHeadersum((ts_uint8 *)pktData.ip_hdr,ipHdr_len);
		

			ts_IPaddressTranslate(pktData.ip_hdr->eth_sip_addr, UdpSub_data.sip); 
			ts_IPaddressTranslate(pktData.ip_hdr->eth_dip_addr, UdpSub_data.dip); 
			print_debug("new iphdr_checksum(%04x), UdpSub_data.sip(%d.%d.%d.%d), UdpSub_data.dip(%d.%d.%d.%d)",iphdr_checksum, UdpSub_data.sip[0],\
				UdpSub_data.sip[1],UdpSub_data.sip[2],UdpSub_data.sip[3], \
				UdpSub_data.dip[0],UdpSub_data.dip[1],UdpSub_data.dip[2],UdpSub_data.dip[3]);

			pktData.ip_hdr->eth_header_chksum = htons(iphdr_checksum);

			offset_len = offset_len + sizeof(ts_dhcpPktETypeNetPro);

			//udp check sum ipv4
			udphdr_offset = offset_len;
			pktData.UproData = (ts_dhcpPktUserDataPro *)(dhcp_data+udphdr_offset);
				//fill udp sub data
				UdpSub_data.mdz = TS_DHCP_UDP_SUB_MDZ;
				UdpSub_data.protocol = TS_ETHER_UDP_PROTOCOL;
				UdpSub_data.len	= pktData.UproData->udatalen;
				
			
			
			udpdub_len = sizeof(ts_dhcpUdpSubHdr);
			print_debug("dhcp_pkt_len(%d), udpsub_len(%d), udphdr_offset(%d), olduchksum(%x)\r\n",dhcp_pkt_len,udpdub_len,udphdr_offset,ntohs(pktData.UproData->uchksum));
			//print_code_stream((ts_uint8 *)&UdpSub_data,udpdub_len);
			pktData.UproData->uchksum = 0x0;
			memcpy(tmp_udpdata,&UdpSub_data,udpdub_len);
			//print_code_stream(&tmp_udpdata,udpdub_len);
			if( port_dhcpServerState == TS_DHCP_STATE_ENABLED )
			{
				udpdata_totallen = dhcp_pkt_len - udphdr_offset + udpdub_len ; 
				memcpy(tmp_udpdata+udpdub_len,dhcp_data+udphdr_offset,dhcp_pkt_len - udphdr_offset);
			
			}
			else
			{
				udpdata_totallen = dhcp_pkt_len - udphdr_offset + udpdub_len - 4; //4 cpu crc 4 bytes
				memcpy(tmp_udpdata+udpdub_len,dhcp_data+udphdr_offset,dhcp_pkt_len - udphdr_offset-4);
			}

			//print_code_stream(&tmp_udpdata,udpdata_totallen);
			udp_checksum = ts_UdpCheckSum( tmp_udpdata,  udpdata_totallen);
			
			pktData.UproData->uchksum = htons(udp_checksum);
			print_debug("new udp_checksum(%x), udpdata_totallen(%d)",udp_checksum,udpdata_totallen);
			break;
		case TS_ETHER_TYPE_IPV6:

			break;
	}
	

// fill dst port
#if defined(TSCH_TS8008) || defined(TSCH_TS8004)
	//printf("debug===> TSCH_TS8008  TSCH_TS8008  TSCH_TS8008\r\n");
	//{0, 1,2,3,4,5,6,7,8, 21,22,23,24, 25,27};
	if(dst_port == 0x3f00 )
	{
		//src port == pon 1-8
		/*
			dst ge1-4  0x1e00000
			    xge1-2 0xa000000
			    pon1-8 0x1fe
		*/
		dport_id = 0xbe00000;
		//sprintf(prt_str,"%s","ge8-ge13");
	}
	else if( dst_port == 0x1f00)
	{
		//src port == uplink xge2 ====>>> ge13	
		dport_id = 0x2e00000;
		//sprintf(prt_str,"%s","ge8-ge12");
	}
	else if (dst_port == 0x2f00)
	{
		//src port == uplink xge1 ====>>> ge12	
		dport_id = 0x8e00000;
		//sprintf(prt_str,"%s","ge8,ge9,ge10,ge11,ge13");
	}
	else if(dst_port == 0x3700 )
	{
		//src port == uplinkport4 ====>>> ge11
		dport_id = 0xae00000;
		//sprintf(prt_str,"%s","ge8,ge9,ge10,ge12,ge13");
	}
	else if(dst_port == 0x3b00 )
	{
		//src port == uplinkport3 ====>>> ge10	
		dport_id = 0xb600000;
		//sprintf(prt_str,"%s","ge8,ge9,ge11,ge12,ge13");
	}
	else if(dst_port == 0x3d00 )
	{
		//src port == uplinkport2 ====>>> ge9 
		dport_id = 0xba00000;
		//sprintf(prt_str,"%s","ge8,ge10-ge13");
	}
	else if(dst_port == 0x3e00 )
	{
		//src port == uplinkport1 ====>>> ge8 
		dport_id = 0xbc00000;
		//sprintf(prt_str,"%s","ge9-ge13");
	}
	else
	{
		//unicast dhcp & known dst port
		//sprintf(prt_str,"ge%d",dst_port-1);
		dport_id = if_panel_to_sw(dst_port);
		print_debug("dport_id(%d) allpon(0x1fe), allge(0x1e00000), allxge(a000000)",dport_id);
		dport_id = 0x1<<dport_id;

	}
#endif /*TSCH_TS8008*/

#ifdef TSCH_TS8010
//{0, 1,2,3,4,5,6,7,8,25,26,35,36,37,38,39,40, 27,32,33,34, 28,30};
	if(dst_port == 0x3f0000 )
	{
		//src port == pon 1-16
		/*
			dst ge1-4  0x708000000
			    xge1-2 0x50000000
			    pon1-16 0x1f8060001fe
		*/
		dport_id = 0x758000000; 
		//sprintf(prt_str,"%s","ge8-ge13");
	}
	else if( dst_port == 0x1f0000)
	{
		//src port == uplink xge2 
		dport_id = 0x718000000;
		//sprintf(prt_str,"%s","ge8-ge12");
	}
	else if (dst_port == 0x2f0000)
	{
		//src port == uplink xge1 
		dport_id = 0x748000000;
		//sprintf(prt_str,"%s","ge8,ge9,ge10,ge11,ge13");
	}
	else if(dst_port == 0x370000 )
	{
		//src port == uplink geport 4 
		dport_id = 0x358000000;
		//sprintf(prt_str,"%s","ge8,ge9,ge10,ge12,ge13");
	}
	else if(dst_port == 0x3b0000 )
	{
		//src port == uplink ge port 3 
		dport_id = 0x558000000;
		//sprintf(prt_str,"%s","ge8,ge9,ge11,ge12,ge13");
	}
	else if(dst_port == 0x3d0000 )
	{
		//src port == uplinkport2 
		dport_id = 0x658000000;
		//sprintf(prt_str,"%s","ge8,ge10-ge13");
	}
	else if(dst_port == 0x3e0000 )
	{
		//src port == uplinkport1 ====>>> ge8 
		dport_id = 0x750000000;
		//sprintf(prt_str,"%s","ge9-ge13");
	}
	else
	{
		//unicast dhcp & known dst port
		//sprintf(prt_str,"ge%d",dst_port-1);
		dport_id = if_panel_to_sw(dst_port);
		print_debug("dport_id(%d) allpon(0x1f8060001fe), allge(0x708000000), allxge(50000000)",dport_id);
		dport_id = 0x1<<dport_id;		
	}
#endif /*TSCH_TS8010*/

/*
	gpon 8
	pon1-8  --> 0x1fe
	0xbe00000   ge1-4 xge1-2
	xge1-2--> ge23 ge25  0xa000000
	ge1-4 --> ge19-ge22 0x1e00000
*/   

	ts_uint32 tagPm=0,untagPm=0;
	ts_uint32 rc_re = TS_DHCP_PKT_OK;
	rc_re = ts_debugfindportpmbyvid( svid, &tagPm, &untagPm);
	print_debug("svid(%d), tagPm(0x%x), untagPm(0x%x), dport_id(0x%x), rc_re(%d)",svid,tagPm,untagPm,dport_id,rc_re);
	if( rc_re != TS_DHCP_PKT_OK )
	{
		print_debug("Not found or not present(rc_re(%d), Failed to send message.",rc_re);
		return TS_DHCP_PKT_OK;
	}

	if( dport_id&tagPm) 
	{
		tag_flags = TS_DHCP_PKT_SEND_TAG;
		//send tag pkt
		///sprintf(sh_cmd, "tx 1 TXUnit=0 PortBitMap=0x%x UntagBitMap=%s DATA=%s Length=%d VLantag=%d"
							//, dport_id, "none",tx_data, tx_data_len, vlanId);
	}
	
	if( dport_id&untagPm )
	{
		tag_flags = TS_DHCP_PKT_SEND_UNTAG;
		//send untag pkt
		//sprintf(sh_cmd, "tx 1 TXUnit=0 PortBitMap=0x%x UntagBitMap=0x%x DATA=%s VLantag=%d"
							//, dport_id, dport_id,tx_data, vlanId);
	}

	if( dst_port <= SYS_PON_PORT_MAX && (tag_flags == TS_DHCP_PKT_SEND_UNTAG))
	{
		//Special treatment
		tag_flags = TS_DHCP_PKT_SEND_TAG;	
		del_svlan_flags = 1;
	}

// fill data
//client --> server
//printf("++++++++++++++++++++++++++++++++++++++++++++++++++\r\n");
		print_debug("del_svlan_flags(%d) svlan_offset(%d), cvlan_offset(%d), gemvid_offset(%d)",del_svlan_flags,svlan_offset,cvlan_offset,gemvid_offset);
		//if(  dst_port > 8 )
		{
			//uplink port to uplink port
			//printf("fill data: \r\n");
			// -4 为了去除CPU CRC 4bytes
			
			//printf(" end\r\n");
		}
		
		
		
		if( port_dhcpServerState == TS_DHCP_STATE_ENABLED )
		{
			for( i=0; i<dhcp_pkt_len; i++ )
			{
				if(del_svlan_flags && (i==svlan_offset))
				{
					i = i+4;
					//dhcp_pkt_len = dhcp_pkt_len - 4;
				}
				sprintf(temp_data,"%02x" , dhcp_data[i]);
				//printf(" %s",temp_data);
				strcat(tx_data,temp_data);
			}
			#if 0
			if(del_svlan_flags)
			{
				//del svlan 4bytes
				//
				//added 4bytes fill 0
				for( i=0; i<4; i++ )
				{
					sprintf(temp_data,"%02x" ,0);
					strcat(tx_data,temp_data);
				}
				 //由于除去了SVID fill 0 
				
			}
			#endif
			tx_data_len = dhcp_pkt_len;
		}
		else
		{
			for( i=0; i<dhcp_pkt_len-4; i++ )
			{
				if(del_svlan_flags && (i==svlan_offset))
				{
					i = i+4;
					//dhcp_pkt_len = dhcp_pkt_len - 4; //由于除去了SVID
				}
				sprintf(temp_data,"%02x" , dhcp_data[i]);
				//printf(" %s",temp_data);
				strcat(tx_data,temp_data);
			}
			
			tx_data_len = dhcp_pkt_len-4;
		}
		print_debug("tx_data_len(%d),src_port(%d),dst_port(%d),dport_id(0x%x), vlanid(%d) ",tx_data_len,src_port,dst_port,dport_id,vlanId);
	//printf(" tx_data: %s\r\n",tx_data);
//printf("++++++++++++++++++++++++++++++++++++++++++++++++++\r\n");
//printf("\r\n +++++++++++++++++   TX_DATA		+++++++++++++++++ \r\n");
//print_code_stream(dhcp_data,dhcp_pkt_len);
//printf("\r\n +++++++++++++++++++++++++++++++++++++++++++++++++++ \r\n");
//
//tx data
	
	print_debug("tag_flags(%d)",tag_flags);
	if(tag_flags == TS_DHCP_PKT_SEND_UNTAG )
	{
		sprintf(sh_cmd, "tx 1 TXUnit=0 PortBitMap=0x%x UntagBitMap=0x%x DATA=%s"
							, dport_id, dport_id,tx_data);
	}
	else if(tag_flags == TS_DHCP_PKT_SEND_TAG )
	{
		sprintf(sh_cmd, "tx 1 TXUnit=0 PortBitMap=0x%x UntagBitMap=%s DATA=%s"
							, dport_id, "none",tx_data);
	}
	else
	{
		print_debug("tag_flags(%s), Destination port VLAN does not exist!",tag_flags);
		return TS_DHCP_PKT_OK;
	}
#if 0
		//untag
		sprintf(sh_cmd, "tx 1 TXUnit=0 PortBitMap=0x%x UntagBitMap=0x%x DATA=%s VLantag=%d"
							, dport_id, dport_id,tx_data, vlanId);

		//tag
		//sprintf(sh_cmd, "tx 1 TXUnit=0 PortBitMap=0x%x UntagBitMap=%s DATA=%s Length=%d VLantag=%d"
		//					, dport_id, "none",tx_data, tx_data_len, vlanId);
#endif
		
		rv = sh_process_command(0, sh_cmd);
		if(TS_DHCP_PKT_OK != rv)
		{
			//printf("Send dhcp pkt failed rv(%d)! \r\n",rv);
			print_debug("==>>Failed to send message. rv(%d)! \r\n",rv);
			return TS_DHCP_PKT_SEND_FAIL;
		}
		print_debug("cmd: %s",sh_cmd);
		//printf("\r\ncmd: %s\r\n",sh_cmd);
		print_debug("Tx send successful. ");
#if 0
				//	memcpy(data_str,pkt_data,pkt_total_len);

					sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=%s DATA=%s Length=%d VLantag=%d"
							, "ge10", tx_data, tx_data_len, vlanId);
	
					printf("\r\n ######sh_cmd: %s###### \r\n",sh_cmd);
					rv = sh_process_command(0, sh_cmd);
					if(RT_OK != rv){
						printf("Send dhcp pkt failed@! \r\n");
						}
#endif						   

	return TS_DHCP_PKT_OK;
}

/* option 53 Modify*/
int ts_dhcpRelayOp53ModifyPkt(bcm_pkt_t *pkt,unsigned int option_offset_len,unsigned int temp_option_offset,unsigned int tagif, u8_t *tx_buff, int *txbuff_len,ts_uint32 *dst_port)
{
#if 1
	u8_t *data = (u8_t *)pkt->_pkt_data.data; 
	
	int data_i =0,data_j = 0;
	unsigned char relay_ip[4] = {0};
	unsigned char temp_ip[20] = {0};
	unsigned char relay_mac[6] = {0};
	unsigned char server_ip[4] = {0};
	unsigned char server_mac[6] = {0};
	unsigned char dhcp_relay_state = ts_CheckDhcpRelayState();;
	int receive_is;
	ts_dhcpRelayClientinfo clientInfo;
	unsigned short  cVid,sVid;
	unsigned int 	ip_offset,agentip_offset,hops_offset_len,timeLive_offset;
	unsigned int    srcPort =  if_sw_to_panel(pkt->src_port);
	int total_pktlen = BCM_PKT_IEEE_LEN(pkt);

	u8_t temp_data[1024] = {0};
	unsigned short 	gemVid=0;  
	int gem_flags = 0;
	unsigned char src_mac[6] = {0};
	unsigned char dst_mac[6] = {0};
	
	ts_dhcpRelayClientinfo f_clientInfo;
	int	find_flags = 0;
	unsigned char client_ip[4] = {0};
	unsigned char client_mac[6] = {0};
	int client_offset_len = 0;
	int ru = 0 ,  rd = 0;
	int ch_addr_offset = 0;
	ts_DhcpPacketHandle dhcppkt;    //test use
	ts_uint32 ipflagoffset = 0;
	ts_uint32 sport_offset = 0, dport_offset = 0;
	ts_uint32 gemvid_offset = sizeof(ts_dhcpPktSrcDstMac);

	ts_uint16 vl_id = pkt->vlan;
		struct tm *ptr;
		time_t lt;

	//printf("\r\n******************************************\r\n");
	//printf("===>OPTION data: dhcp_relay_state(%d)\r\n",dhcp_relay_state);

	memset(&clientInfo,0x0,sizeof(ts_dhcpRelayClientinfo));
	memset(&f_clientInfo,0x0,sizeof(ts_dhcpRelayClientinfo));
	memset(&dhcppkt,0x0,sizeof(ts_DhcpPacketHandle));
	
	ip_offset = option_offset_len - sizeof(ts_DhcpbootstrapProtocol) - sizeof(ts_dhcpPktUserDataPro) - 2*TS_IPADDR_OFFSET_LEN;
	timeLive_offset = ip_offset - TS_IPADDR_OFFSET_LEN;
	agentip_offset = option_offset_len - TS_RELAY_AGENTIP_OPTION_OFFSET_LEN;
	hops_offset_len = option_offset_len - sizeof(ts_DhcpbootstrapProtocol) + 3;
	client_offset_len = agentip_offset - - 2*TS_IPADDR_OFFSET_LEN;
	ch_addr_offset = agentip_offset+TS_IPADDR_OFFSET_LEN;
	ipflagoffset = option_offset_len - sizeof(ts_DhcpbootstrapProtocol) - sizeof(ts_dhcpPktUserDataPro) - 14;
	sport_offset = option_offset_len - sizeof(ts_DhcpbootstrapProtocol) - sizeof(ts_dhcpPktUserDataPro);
	dport_offset = option_offset_len - sizeof(ts_DhcpbootstrapProtocol) - sizeof(ts_dhcpPktUserDataPro) + 2;
	//memcpy(tx_buff,data,total_pktlen);
	//printf("[%s(%d)], ip_offset(%d), agentip_offset(%d), hops_offset_len(%d),client_offset_len(%d),ch_addr_offset(%d) \r\n",__func__,__LINE__,ip_offset,agentip_offset,hops_offset_len,client_offset_len,ch_addr_offset);
	//printf("\r\n*************** tx_buff  total_pktlen(%d)******************\r\n",total_pktlen);
	//print_code_stream(tx_buff,total_pktlen);
	//printf("\r\n******************************************\r\n");
	//*txbuff_len = total_pktlen;
	
#if 0
	/* dhcp relay 開啟狀態下, 先發送arp報文來獲取當前服務器的MAC地址 */
	if(dhcp_relay_state == TS_DHCP_STATE_ENABLED && data[option_offset_len+2] != TS_DHCP_MESSAGE_TYPE_DISCOVER) 
	{
			/* SERVER IP ADDRESS */
				ts_IPaddressTranslate(g_ts_DhcpGlobalConfig.dhcp_Reley.serverIp,server_ip);
			
			if( g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[0] == 0x0 &&
							g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[0] == 0x0 && 
								g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[0] == 0x0 &&
									g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[0] == 0x0 && 
										g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[0] == 0x0 &&
												g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[0] == 0x0)
			{
					ts_DhcpDiscoverSendArp("eth0", server_ip, server_mac, &receive_is);
					if( receive_is == TS_DHCP_PKT_OK )
					{
						printf("\r\nDhcp server Unresponsive! \r\n");
						return TS_DHCP_PKT_OK;
					}
					else
					{
						//fill global dhcp server mac
						g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[0]	= server_mac[0];
						g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[1]	= server_mac[1];
						g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[2]	= server_mac[2];
						g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[3]	= server_mac[3];
						g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[4]	= server_mac[4];
						g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[5]	= server_mac[5];
					}
			}
			else
			{
					server_mac[0]	= g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[0];
					server_mac[1]	= g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[1];
					server_mac[2]	= g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[2];
					server_mac[3]	= g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[3];
					server_mac[4]	= g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[4];
					server_mac[5]	= g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[5];
			}
	}
#endif	
	ts_MacaddressTranslate(data+6,src_mac); 
	ts_MacaddressTranslate(data,dst_mac); 


	//printf("\r\ndebug==> dhcp_relay_state(%d) \r\n",dhcp_relay_state);
	if( dhcp_relay_state == TS_DHCP_STATE_ENABLED )
	{
		/*获取relay mac和IP 地址*/
		ts_sysHWAddrGet("eth0", relay_mac);

		ts_sysIPAddrGet("eth0",temp_ip);
		sscanf(temp_ip,"%d.%d.%d.%d", &relay_ip[0],&relay_ip[1],&relay_ip[2],&relay_ip[3]);

		/*写入全局变量中*/
		g_ts_DhcpGlobalConfig.dhcp_Reley.Ipaddr[0] = relay_ip[0];
		g_ts_DhcpGlobalConfig.dhcp_Reley.Ipaddr[1] = relay_ip[1];
		g_ts_DhcpGlobalConfig.dhcp_Reley.Ipaddr[2] = relay_ip[2];
		g_ts_DhcpGlobalConfig.dhcp_Reley.Ipaddr[3] = relay_ip[3];
		
		g_ts_DhcpGlobalConfig.dhcp_Reley.Macaddr[0] = relay_mac[0];
		g_ts_DhcpGlobalConfig.dhcp_Reley.Macaddr[1] = relay_mac[1];
		g_ts_DhcpGlobalConfig.dhcp_Reley.Macaddr[2] = relay_mac[2];
		g_ts_DhcpGlobalConfig.dhcp_Reley.Macaddr[3] = relay_mac[3];
		g_ts_DhcpGlobalConfig.dhcp_Reley.Macaddr[4] = relay_mac[4];
		g_ts_DhcpGlobalConfig.dhcp_Reley.Macaddr[5] = relay_mac[5];
		print_debug("==> relay_mac(%02x:%02x:%02x:%02x:%02x:%02x)",relay_mac[0],relay_mac[1],relay_mac[2],\
			relay_mac[3],relay_mac[4],relay_mac[5]);
		print_debug("==> relay_ip(%d.%d.%d.%d)",relay_ip[0],relay_ip[1],relay_ip[2],\
			relay_ip[3]);
		//*dst_port = g_ts_DhcpGlobalConfig.dhcp_Reley.egress_port;
	}



		
   print_debug("debug[OptionN]===>msgType(%d), vl_id(%d)\r\n",data[option_offset_len+2],vl_id);
	switch(data[temp_option_offset+2])
	{
		case TS_DHCP_MESSAGE_TYPE_DISCOVER:
			if(dhcp_relay_state == TS_DHCP_STATE_ENABLED)
			{
/******************
 * DHCP Relay
******************/
				/* SERVER IP ADDRESS */	
				ts_IPaddressTranslate(g_ts_DhcpGlobalConfig.dhcp_Reley.serverIp,server_ip);
				/* discover send arp & record NEW server mac address*/
				lt =time(NULL);
				ptr=localtime(&lt);
					
		#if 0
		//debug
		printf("second:%d\n",);
		printf("minute:%d\n",);
		printf("hour:%d\n",);
		printf("mday:%d\n");
		printf("month:%d\n",);
		printf("year:%d\n",ptr->tm_year+1900);
		#endif
				print_debug("before==> %d/%d/%d/%d:%d:%d",ptr->tm_year+1900,ptr->tm_mon+1,ptr->tm_mday,ptr->tm_hour,ptr->tm_min,ptr->tm_sec);
				g_dhcpReplaySendArpRep = TS_DHCP_FLASE;
				//ts_DhcpDiscoverSendArp("eth0", server_ip, server_mac, &receive_is,g_ts_DhcpGlobalConfig.dhcp_Reley.egress_port);
				ts_TosendArpPktfromCpu(vl_id, g_ts_DhcpGlobalConfig.dhcp_Reley.egress_port);
				usleep(DELAY_TIME_MILLISECOND);
				ts_uint32 recv_flags =  TS_DHCP_FLASE;
				ts_recvArpReplyPktGet(&recv_flags);
				
				if( recv_flags == TS_DHCP_FLASE)
				{
					print_debug("Dhcp server Unresponsive! ");
					return TS_DHCP_PKT_SERVER_ARP_NO_REPLY;
				}
				else
				{
					//fill global dhcp server mac
					g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[0]	= server_mac[0];
					g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[1]	= server_mac[1];
					g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[2]	= server_mac[2];
					g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[3]	= server_mac[3];
					g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[4]	= server_mac[4];
					g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[5]	= server_mac[5];
				}
				lt =time(NULL);
				ptr=localtime(&lt);
				print_debug("after==> %d/%d/%d/%d:%d:%d",ptr->tm_year+1900,ptr->tm_mon+1,ptr->tm_mday,ptr->tm_hour,ptr->tm_min,ptr->tm_sec);
				print_debug("server_mac: %02x:%02x:%02x:%02x:%02x:%02x",server_mac[0],server_mac[1],server_mac[2],server_mac[3],
						server_mac[4],server_mac[5]);
				
				/* record tmp client info */
				ts_tmpRecordClientinfo(data,tagif,srcPort,&cVid,&sVid);
				//eth_fragment_offset sizeof(ts_dhcpPktUserDataPro) - 14
				data[sport_offset+1] = 0x43;
				data[ipflagoffset] = data[ipflagoffset]|(0x1<<6);     /* 修改set flags 为 Don`t fragment */ 
				/* Modified package data*/
				ts_MacaddressTranslate(server_mac,data+0);     //modified DMAC				
				ts_MacaddressTranslate(relay_mac,data+6);		//modified SMAC
				//sip
				ts_IPaddressTranslate(relay_ip,data+ip_offset);
				//dip
				ts_IPaddressTranslate(server_ip,data+ip_offset+4);				
				//hops +1
				//hops_offset_len = option_offset_len - sizeof(ts_DhcpbootstrapProtocol) + 3;
				//printf("\r\ndebug==> hops_offset_len(%d), data(%02x)\r\n",hops_offset_len,data[hops_offset_len]);
				//data[hops_offset_len] = data[hops_offset_len] + 1;
				//printf("\r\nDhcp live time data[%d] = %d \r\n",timeLive_offset,data[timeLive_offset]);
				
				//liveTime defualt 64
				data[timeLive_offset] = TS_DHCP_LIVE_TIME_DEFAULT_VAL;
				
				//relay agent ip
				ts_IPaddressTranslate(relay_ip,data+agentip_offset);
#if 1
				if(srcPort <= SYS_PON_PORT_MAX )
				{
					//del gemvid
					for(data_i=0;data_i<option_offset_len;data_i++)    //Modify total_pktlen--> option_offset_len
					{
						
						if(data[data_i] == 0x92)
						{
							data_i = data_i + 3;
						
							continue;
						}
						tx_buff[data_j] = data[data_i];
						data_j++;
					}
					*txbuff_len = data_j;
					//total_pktlen = total_pktlen - TS_DHCP_PKT_GEMVID_LEN;
					print_debug("data_j(%d),  total_pktlen(%d) ",data_j,total_pktlen);
				}
				else
				{
					memcpy(tx_buff,data,option_offset_len);  //Modify total_pktlen--> option_offset_len
					*txbuff_len = option_offset_len;
				}
#endif	
				*dst_port = g_ts_DhcpGlobalConfig.dhcp_Reley.egress_port;

				//printf("\r\nAAAAAAAAAAAAA  Modified PKT discover AAAAAAAAAAAAAAA \r\n");
				//print_code_stream(tx_buff, data_j);
				//printf("\r\n--------------------------------------------------------\r\n");
				//ts_dhcp_dump_packet(pkt);
				//printf("\r\n AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA \r\n");
/******************
 * End DHCP Relay
******************/

			}
			else
			{
/******************
 * DHCP standard  ClientToServer DISCOVER
******************/
				/* record tmp client info */
				ts_tmpRecordClientinfo(data,tagif,srcPort,&cVid,&sVid);	
				//sure dst port
				if( srcPort > SYS_PON_PORT_MAX)
				{
					#ifdef TSCH_TS8010
					*dst_port = ((~( 0x1 << (srcPort -1)))&0x3f0000);
					#endif

					#if defined(TSCH_TS8008) || defined(TSCH_TS8004)
					//pon 8
					*dst_port = ((~( 0x1 << (srcPort -1)))&0x3f00);
					//printf("\r\n OOOOOO===>>> *dst_port=%x \r\n",*dst_port);
					#endif
				}
				else
				{

					#ifdef TSCH_TS8010
					*dst_port = 0x3f0000;
					#endif
					
					#if defined(TSCH_TS8008) || defined(TSCH_TS8004)
					*dst_port = 0x3f00;
					#endif
				
				}
				#if 0
				//debug test untag    ge to ge
				ts_uint32 test_offset_len = 0;
				dhcppkt.macAddr = (ts_dhcpPktSrcDstMac *)data;
				test_offset_len = test_offset_len + sizeof(ts_dhcpPktSrcDstMac);
				for(data_i=0;data_i<test_offset_len;data_i++)
				{
					tx_buff[data_i] = data[data_i];
				}
				*txbuff_len = test_offset_len;
				test_offset_len = test_offset_len + sizeof(ts_dhcpPktTagSVid);

				for(data_i=0;data_i<sizeof(ts_dhcpPktETypeNetPro);data_i++)
				{
					tx_buff[data_i] = data[data_i + test_offset_len];
				}
				test_offset_len = test_offset_len + sizeof(ts_dhcpPktETypeNetPro);
				*txbuff_len +=  sizeof(ts_dhcpPktETypeNetPro);

				for(data_i=0;data_i<sizeof(ts_dhcpPktUserDataPro);data_i++)
				{
					tx_buff[data_i] = data[data_i + test_offset_len];
				}
				test_offset_len = test_offset_len + sizeof(ts_dhcpPktUserDataPro);
				*txbuff_len +=  sizeof(ts_dhcpPktUserDataPro);

				
				for(data_i=0;data_i<sizeof(ts_DhcpbootstrapProtocol);data_i++)
				{
					tx_buff[data_i] = data[data_i + test_offset_len];
				}
				test_offset_len = test_offset_len + sizeof(ts_DhcpbootstrapProtocol);
				*txbuff_len +=  sizeof(ts_DhcpbootstrapProtocol);

				print_debug("*txbuff_len(%d)",*txbuff_len);
				#endif
				
				#if 1
				if(srcPort <= SYS_PON_PORT_MAX)
				{
					//del gemvid
					for(data_i=0;data_i<option_offset_len;data_i++)    //Modify total_pktlen--> option_offset_len
					{
						
						if(data[data_i] == 0x92)
						{
							data_i = data_i + 3;
						
							continue;
						}
						tx_buff[data_j] = data[data_i];
						data_j++;
					}
					*txbuff_len = data_j;
					//total_pktlen = total_pktlen - TS_DHCP_PKT_GEMVID_LEN;
					print_debug("AAA===>data_j(%d),*txbuff_len(%d),option_offset_len(%d)",data_j,*txbuff_len,option_offset_len);
				}
				else
				{
					// fill txbuff
					for(data_i=0;data_i<option_offset_len;data_i++)
					{
						tx_buff[data_i] = data[data_i];
					}
					*txbuff_len = option_offset_len;
				}
				#endif
			}
			break;
		case TS_DHCP_MESSAGE_TYPE_REQUEST:
		case TS_DHCP_MESSAGE_TYPE_DECLINE:
		case TS_DHCP_MESSAGE_TYPE_RELEASE:
		case TS_DHCP_MESSAGE_TYPE_INFORM:
			if(dhcp_relay_state == TS_DHCP_STATE_ENABLED) {
/******************
 * DHCP Relay ClientToServer REQUEST RELEASE DECLINE INFOMATION
******************/
				print_debug("==>111server_mac: %02x:%02x:%02x:%02x:%02x:%02x \r\n",server_mac[0],server_mac[1],server_mac[2],\
					server_mac[3],server_mac[4],server_mac[5]);
				if( server_mac[0] == 0x0 &&
					 server_mac[1] == 0x0 &&
					  server_mac[2] == 0x0 &&
					   server_mac[3] == 0x0 &&
					    server_mac[4] == 0x0 &&
					     server_mac[5] == 0x0)
				{
					ts_IPaddressTranslate(g_ts_DhcpGlobalConfig.dhcp_Reley.serverIp,server_ip);
					print_debug("==>111request---> ts_DhcpDiscoverSendArp: ");
					g_dhcpReplaySendArpRep = TS_DHCP_FLASE;
					ts_DhcpDiscoverSendArp("eth0", server_ip, server_mac, &receive_is,g_ts_DhcpGlobalConfig.dhcp_Reley.egress_port);
					if( receive_is == TS_DHCP_PKT_OK )
					{
						print_debug("==>Dhcp server Unresponsive! \r\n");
						return TS_DHCP_PKT_SERVER_ARP_NO_REPLY;
					}
					else
					{
						//fill global dhcp server mac
						g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[0]	= server_mac[0];
						g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[1]	= server_mac[1];
						g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[2]	= server_mac[2];
						g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[3]	= server_mac[3];
						g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[4]	= server_mac[4];
						g_ts_DhcpGlobalConfig.dhcp_Reley.serverMac[5]	= server_mac[5];
					}
					print_debug("==>222request---> ts_DhcpDiscoverSendArp: ");
					ts_MacaddressTranslate(server_mac,data+0);
				}
				else
				{
					ts_MacaddressTranslate(server_mac,data+0);     		//Dmac --> server mac
				}
				print_debug("==>222server_mac: %02x:%02x:%02x:%02x:%02x:%02x \r\n",server_mac[0],server_mac[1],server_mac[2],\
					server_mac[3],server_mac[4],server_mac[5]);
				
				ts_MacaddressTranslate(relay_mac,data+6);			//smac --> relay mac(eth0)
				ts_IPaddressTranslate(relay_ip,data+ip_offset);		//sip  --> relay ip
				ts_IPaddressTranslate(server_ip,data+ip_offset+4);  //dip  --> server ip

				data[sport_offset+1] = 0x43;
				data[ipflagoffset] = data[ipflagoffset]|(0x1<<6);     /* 修改set flags 为 Don`t fragment */ 
				
				if( data[agentip_offset] == 0x0 && 
						data[agentip_offset+1]==0x0 && data[agentip_offset+2]==0x0 && data[agentip_offset+3]==0x0)
				{
					ts_IPaddressTranslate(relay_ip,data+agentip_offset);  //relay agent ip --> relay ip
				}
	#if 1   
				if(srcPort <= SYS_PON_PORT_MAX )
				{
					//del gemvid
					for(data_i=0;data_i<option_offset_len;data_i++)
					{
						
						if(data[data_i] == 0x92)
						{
							data_i = data_i + 4;
							continue;
						}
						tx_buff[data_j] = data[data_i];
						data_j++;
					}
					*txbuff_len = data_j;
						//printf("CCCCCC ==> data_j = %d,  total_pktlen = %d  \r\n",data_j,total_pktlen);
				}
				else
				{
					//memcpy(tx_buff,data,total_pktlen);
					data_j = 0;
					for(data_i=0;data_i<option_offset_len;data_i++)
					{
						
						tx_buff[data_j] = data[data_i];
						data_j++;
					}
					*txbuff_len = option_offset_len;
				}
	#endif	
				*dst_port = g_ts_DhcpGlobalConfig.dhcp_Reley.egress_port;
	
				//printf("\r\nCCCCCCCCCCCCC  Modified PKT discover data_j(%d),total_pktlen(%d)CCCCCCCCCCCCC \r\n",data_j,total_pktlen);
				//print_code_stream(tx_buff, data_j);
				//printf("\r\n--------------------------------------------------------\r\n");
				//ts_dhcp_dump_packet(pkt);
				//printf("\r\n CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC \r\n");
				print_debug("msgType(%d), src_mac(%02x:%02x:%02x:%02x:%02x:%02x), dstport(%d) ru(%d)",data[option_offset_len+2],src_mac[0],src_mac[1],src_mac[2],src_mac[3],src_mac[4],src_mac[5],*dst_port,ru);
					
			}  //dhcp relay state
			else
			{
/******************
 * DHCP standard  ClientToServer REQUEST RELEASE DECLINE INFOMATION
******************/
				/*####################   Standard (requeset)#########################*/
			
				//printf("====>>>>> data[option_offset_len+2] = %d \r\n",data[option_offset_len+2]);
				ts_MacaddressTranslate(data+6,src_mac); 
				//printf("PPPPPP===>>>> src_mac: %x:%x:%x:%x:%x:%x \r\n",src_mac[0],src_mac[1],src_mac[2],src_mac[3],src_mac[4],src_mac[5]);
				//f_clientInfo
				//ts_findclientinfo(ts_dhcpRelayClientinfo *f_client_info, int *find_flags);
				
				if( data[option_offset_len+2] == TS_DHCP_MESSAGE_TYPE_RELEASE ||  
						data[option_offset_len+2] == TS_DHCP_MESSAGE_TYPE_REQUEST ||
							data[option_offset_len+2] == TS_DHCP_MESSAGE_TYPE_DECLINE)
				{
					ru = ts_dhcpRealseClientRecordclear(src_mac);
					print_debug("msgType(%d), src_mac(%02x:%02x:%02x:%02x:%02x:%02x)",data[option_offset_len+2],src_mac[0],src_mac[1],src_mac[2],src_mac[3],src_mac[4],src_mac[5]);
					if( ru != TS_DHCP_PKT_OK )
					{
						print_debug("Warning: returnCode-ru(%d)",ru);
					}

					ru = ts_dhcpReqClientigrPortRecord(src_mac, srcPort);
					if( ru != TS_DHCP_PKT_OK )
					{
						if( srcPort > SYS_PON_PORT_MAX )
						{
							//pon 8
							#ifdef TSCH_TS8010
								*dst_port = ((~( 0x1 << (srcPort -1)))&0x3f0000);
								//printf("\r\n PPPPPP16===>>> *dst_port=%x \r\n",*dst_port);
							#else
								*dst_port = ((~( 0x1 << (srcPort -1)))&0x3f00);
								//printf("\r\n PPPPPP8===>>> *dst_port=%x \r\n",*dst_port);
							#endif
														
						}
						else
						{
							#ifdef TSCH_TS8010
								*dst_port = 0x3f0000;
							#else
								*dst_port = 0x3f00;
							#endif
						}
					}
					else
					{
						//find OK
						
						ts_dhcpReqclientegrPortGet(src_mac, dst_port);
						//printf("\r\n PPPPPP===>>> //find OK ===> dst_port(%d)\r\n",*dst_port);
					}
					print_debug("msgType(%d), src_mac(%02x:%02x:%02x:%02x:%02x:%02x), dstport(%d) ru(%d)",data[option_offset_len+2],src_mac[0],src_mac[1],src_mac[2],src_mac[3],src_mac[4],src_mac[5],*dst_port,ru);
					
				}
#if 0   //debug untag
ts_uint32 test_offset_len = 0;
dhcppkt.macAddr = (ts_dhcpPktSrcDstMac *)data;
test_offset_len = test_offset_len + sizeof(ts_dhcpPktSrcDstMac);
for(data_i=0;data_i<test_offset_len;data_i++)
{
	tx_buff[data_i] = data[data_i];
}
*txbuff_len = test_offset_len;
test_offset_len = test_offset_len + sizeof(ts_dhcpPktTagSVid);

for(data_i=0;data_i<sizeof(ts_dhcpPktETypeNetPro);data_i++)
{
	tx_buff[data_i] = data[data_i + test_offset_len];
}
test_offset_len = test_offset_len + sizeof(ts_dhcpPktETypeNetPro);
*txbuff_len +=	sizeof(ts_dhcpPktETypeNetPro);

for(data_i=0;data_i<sizeof(ts_dhcpPktUserDataPro);data_i++)
{
	tx_buff[data_i] = data[data_i + test_offset_len];
}
test_offset_len = test_offset_len + sizeof(ts_dhcpPktUserDataPro);
*txbuff_len +=	sizeof(ts_dhcpPktUserDataPro);


for(data_i=0;data_i<sizeof(ts_DhcpbootstrapProtocol);data_i++)
{
	tx_buff[data_i] = data[data_i + test_offset_len];
}
test_offset_len = test_offset_len + sizeof(ts_DhcpbootstrapProtocol);
*txbuff_len +=	sizeof(ts_DhcpbootstrapProtocol);

print_debug("*txbuff_len(%d)",*txbuff_len);
#endif

				
				#if 1
				if(srcPort <= SYS_PON_PORT_MAX )
				{
					//del gemvid
					data_j = 0;
					for(data_i=0;data_i<option_offset_len;data_i++)
					{
						
						if(data[data_i] == 0x92)
						{
							data_i = data_i + 3;
							continue;
						}
						tx_buff[data_j] = data[data_i];
						data_j++;
					}
					*txbuff_len = option_offset_len -4;
				
				}
				else
				{
					// fill txbuff
					for(data_i=0;data_i<option_offset_len;data_i++)
					{
						tx_buff[data_i] = data[data_i];
					}
					*txbuff_len = option_offset_len;
				}
				print_debug("BBB==>txbuff_len(%d),data_j(%d),option_offset_len(%d)",*txbuff_len,data_j,option_offset_len);
				#endif
/******************
 * End ..... DHCP standard  ClientToServer REQUEST RELEASE DECLINE INFOMATION
******************/
			}
			break;
			case TS_DHCP_MESSAGE_TYPE_OFFER:
					
			case TS_DHCP_MESSAGE_TYPE_ACK:
					
			case TS_DHCP_MESSAGE_TYPE_NAK:	
				if( dhcp_relay_state == TS_DHCP_STATE_ENABLED )
				{
/***************************
 * DHCP Relay ServerToClient OFFER ACK NAK
****************************/
					//printf("\r\n JJJJJJJJ  data[option_offset_len+2] = %d \r\n",data[option_offset_len+2]);
					if( data[option_offset_len+2] == TS_DHCP_MESSAGE_TYPE_ACK )
					{
						
					}
					/*判断回应的报文 DMAC+SMAC是否正确,属于服务器的MAC和relay的mac*/
					//ts_CompareMacAddr(ts_uint8 *smac, ts_uint8 *dmac);
					if( strncmp(data,relay_mac,TS_DHCP_PKT_DMAC_LEN))
					{
						print_debug("==>data1-6 != relay_mac \r\n");
						return 0;
					}
					//printf("HHHHHHHHHHH===> clientmac: %x:%x:%x:%x:%x:%x \r\n",data[agentip_offset+4],
							//data[agentip_offset+5],
							//data[agentip_offset+6],
							//data[agentip_offset+7],
							//data[agentip_offset+8],data[agentip_offset+9]);
					data[dport_offset+1] = 0x44;
					data[ipflagoffset] = data[ipflagoffset]&(~(0x1<<6));     /* 修改not set flags 为 Don`t fragment */ 
					/*修改DMac为clientmac, Smac为relaymac*/
					ts_MacaddressTranslate(data+agentip_offset+4,data);

					ts_MacaddressTranslate(data+agentip_offset+4,clientInfo.Macaddr);
				   ts_dhcpClientInfoformtmp(&clientInfo);
				   print_debug("==>clientInfo.ingress_port = %d ",clientInfo.ingress_port);
					//src mac -->relay mac
					ts_MacaddressTranslate(relay_mac,data+6);
					
					
					//src ip --> relay ip
					ts_IPaddressTranslate(relay_ip,data+agentip_offset);

					//dst ip  --> client ip
					print_debug("==>Yourt IPaddr: %d.%d.%d.%d ",data[agentip_offset-8],
						data[agentip_offset-8+1],
						data[agentip_offset-8+2],
						data[agentip_offset-8+3]);
					//ts_IPaddressTranslate(data+agentip_offset-8,data+ip_offset+4);
					//ts_IPaddressTranslate(server_ip,);  //dip  --> server ip
#if 0			
					if( pkt_data[relay_ip_dir] == 0x0 && 
						 pkt_data[relay_ip_dir+1] == 0x0 &&
						  pkt_data[relay_ip_dir+2] == 0x0 &&
						   pkt_data[relay_ip_dir+3] == 0x0)
					{
						ts_IPaddressTranslate(relay_ip,pkt_data+relay_ip_dir); 
					}
#endif

		#if 1
					if(clientInfo.ingress_port <= SYS_PON_PORT_MAX )
					{
						data_j = 0;
						for(data_i=0;data_i<total_pktlen;data_i++)
						{
							//add gemvid gemvid_offset use
							if(data[data_i] == 0x81 &&( gem_flags == 0))
							{
								tx_buff[data_j] = 0x92;
								tx_buff[data_j+1] = 0x00;
								gemVid = clientInfo.gemVid;
								print_debug("==> gemVid = %d \r\n",gemVid);
								memcpy(tx_buff+data_j+2,&gemVid,sizeof(unsigned short));
								data_j = data_j + 4;
								gem_flags = 1;
							}
							tx_buff[data_j] = data[data_i];
							data_j++;
						}
									
						*txbuff_len = data_j;
						print_debug("BBBBBB ==> data_j(%d) total_pktlen(%d) \r\n",data_j,total_pktlen);
					}
					else
					{
						data_j = 0;
						for(data_i=0;data_i<option_offset_len;data_i++)
						{
							
							tx_buff[data_j] = data[data_i];
							data_j++;
						}
						*txbuff_len = option_offset_len;
					}

					*dst_port = clientInfo.ingress_port;
		#endif
					//printf("\r\n DDDDDDDDDD  Modified PKT discover (*dst_port(%d)DDDDDDDDDD \r\n",*dst_port);
					//print_code_stream(tx_buff, data_j);
					//printf("\r\n--------------------------------------------------------\r\n");
					//ts_dhcp_dump_packet(pkt);
					//printf("\r\n DDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDD \r\n");
/***************************
 *End End DHCP Relay 
****************************/					
					
				}
				else
				{
/***************************
 * DHCP standard  ServerToClient OFFER ACK NAK
****************************/

					//printf("\r\n KKKKKK====>  data[option_offset_len+2] = %d \r\n",data[option_offset_len+2]);
					
					//printf("KKKKKK===>>>> dst_mac: %x:%x:%x:%x:%x:%x \r\n",dst_mac[0],dst_mac[1],dst_mac[2],dst_mac[3],dst_mac[4],dst_mac[5]);
					/*offer报文可能目的MAC为FF*/
					print_debug("debug===> ch_addr_offset(%d) ch_addr: %x:%x:%x:%x:%x:%x ",ch_addr_offset, data[ch_addr_offset+0], \
						data[ch_addr_offset+1],data[ch_addr_offset+2],data[ch_addr_offset+3],data[ch_addr_offset+4],data[ch_addr_offset+5]);
					//ts_MacaddressTranslate(data+ch_addr_offset, client_mac);
					/*offer pkt Record */
					
					if( data[option_offset_len+2] == TS_DHCP_MESSAGE_TYPE_OFFER)
					{
						/* 将服务端到客服端方向的入口记录下,即为clienToserve egress */
						rd = ts_dhcpOfferClientEgrPortRecord(data+ch_addr_offset,  srcPort);
						if( rd != TS_DHCP_PKT_OK )
						{
							print_debug("==>Warning: rd(%d)\r\n",rd);
						}
						/*从记录中找出discover对应MAC的入口,即为serverToclient的 egress*/
						ts_dhcpOfferClientigrPortGet(data+ch_addr_offset, dst_port);
						
					
					}

					/*ack pkt Record */
					if( data[option_offset_len+2] == TS_DHCP_MESSAGE_TYPE_ACK )
					{
						//wirte client egress port
						rd = ts_dhcpAckClientEgrPortRecord(data+ch_addr_offset, srcPort);
						if( rd != TS_DHCP_PKT_OK )
						{
							print_debug("Warning: No srcMac record! (rd(%d)",rd);
						}
						//read client ingress port
						ts_dhcpOfferClientigrPortGet(data+ch_addr_offset, dst_port);
					}
	
					
					if( data[option_offset_len+2] == TS_DHCP_MESSAGE_TYPE_NAK )
					{
						//read client ingress port
						ts_dhcpOfferClientigrPortGet(data+ch_addr_offset, dst_port);
					}
					print_debug("==> *dst_port(%d),srcPort(%d),msgType(%d) \r\n",*dst_port,srcPort,data[option_offset_len+2]);
#if 0  //test untag
					ts_uint32 test_offset_len = 0;
					dhcppkt.macAddr = (ts_dhcpPktSrcDstMac *)data;
					test_offset_len = test_offset_len + sizeof(ts_dhcpPktSrcDstMac);
					for(data_i=0;data_i<test_offset_len;data_i++)
					{
						tx_buff[data_i] = data[data_i];
					}
					*txbuff_len = test_offset_len;
					test_offset_len = test_offset_len + sizeof(ts_dhcpPktTagSVid);
					
					for(data_i=0;data_i<sizeof(ts_dhcpPktETypeNetPro);data_i++)
					{
						tx_buff[data_i] = data[data_i + test_offset_len];
					}
					test_offset_len = test_offset_len + sizeof(ts_dhcpPktETypeNetPro);
					*txbuff_len +=	sizeof(ts_dhcpPktETypeNetPro);
					
					for(data_i=0;data_i<sizeof(ts_dhcpPktUserDataPro);data_i++)
					{
						tx_buff[data_i] = data[data_i + test_offset_len];
					}
					test_offset_len = test_offset_len + sizeof(ts_dhcpPktUserDataPro);
					*txbuff_len +=	sizeof(ts_dhcpPktUserDataPro);
					
					
					for(data_i=0;data_i<sizeof(ts_DhcpbootstrapProtocol);data_i++)
					{
						tx_buff[data_i] = data[data_i + test_offset_len];
					}
					test_offset_len = test_offset_len + sizeof(ts_DhcpbootstrapProtocol);
					*txbuff_len +=	sizeof(ts_DhcpbootstrapProtocol);
					
					print_debug("*txbuff_len(%d)",*txbuff_len);
#endif				//ts_dhcpRelayClientinfo cli_info;
					//memset(&cli_info,0x0,sizeof(ts_dhcpRelayClientinfo));

					//ts_dhcpClientInfoformtmp(&cli_info);
					#if 1
					if( (*dst_port)<=SYS_PON_PORT_MAX)
					{
						ts_dhcpDiscoverGemvidGet(data+ch_addr_offset,&gemVid);
						print_debug("*dst_port(%d),gemvid_offset(%d),gemVid(%d)",*dst_port,gemvid_offset,gemVid);		
						//add gemvid
						data_j = 0;
						for(data_i=0;data_i<option_offset_len;data_i++)
						{
							if(data_i == gemvid_offset)
							{
								tx_buff[data_j] = 0x92;
								tx_buff[data_j+1] = 0x00;
								tx_buff[data_j+2] =  (gemVid>>8)&0xff;
								tx_buff[data_j+3] = gemVid&0xff;
								data_j = data_j+4;
							}
							tx_buff[data_j] = data[data_i];
							data_j++;
						}
						*txbuff_len = data_j;
						print_debug("CCC==>data_j(%d),*txbuff_len(%d),option_offset_len(%d)",data_j,*txbuff_len,option_offset_len);
					}
					else
					{
						// fill txbuff
						for(data_i=0;data_i<option_offset_len;data_i++)
						{
							tx_buff[data_i] = data[data_i];
						}
						*txbuff_len = option_offset_len;
					}
					#endif
/***************************
 * End DHCP standard  ServerToClient OFFER ACK NAK
****************************/

				}
				break;

	}
#endif
	//printf("===>YYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYY\r\n");
	return TS_DHCP_PKT_OK;
}

int ts_dhcpOptionModify(ts_dhcp_optionConfig *dhcpop,ts_uint8 *data,ts_uint32 flags, ts_uint32 act,ts_uint32 op_len,ts_uint8 *tx_opdata, ts_uint32 *tx_oplen, int *pdata_diff)
{
	unsigned int done_i = 0,data_i = 0,data_j=0,data_k=0;
	unsigned int offset_data = 0;
	//unsigned char temp_buff[128] = {0};
	unsigned int tmp_offset = 0;
	ts_uint8 mac_addr[6]={0};

	ts_sysHWAddrGet("eth0", mac_addr);
	print_debug("debug==>flags(%d),act(%d),op_len(%d), mac_addr(%02x:%02x:%02x:%02x:%02x:%02x)",flags,act,op_len,mac_addr[0],mac_addr[1],mac_addr[2],mac_addr[3],mac_addr[4],mac_addr[5]);
	while(!done_i)
	{
		switch(data[offset_data])
		{
			case TS_DHCP_OPTION60_CODE:   //exist
				if( flags == TS_DHCP_OPTION60_CODE)
				{
					
					if(act == TS_PKT_DEL )
					{	
						data_j = offset_data;
						for(data_i=offset_data;data_i<op_len;data_i++)
						{
							if( data[data_i] == TS_DHCP_OPTION60_CODE )
							{
								data_i = data_i + data[data_i+1] +2;
								*pdata_diff =  data[data_i+1] +2;
								//continue;
							}
							else
							{
								tx_opdata[data_j] = data[data_i];
								data_j++;
							}
						}
						*tx_oplen = data_j;
						done_i = TS_DHCP_TRUE;
					}
					else if(act == TS_PKT_ADD )
					{
						/*exist no-use add*/
					}
					else if( act == TS_PKT_REPLACE )
					{
						tmp_offset = offset_data;

						//if( data[offset_data+1] > dhcpop->op_len)
						{
							//*pdata_diff =  data[offset_data+1] - dhcpop->op_len;
						}
						//else
						{
							*pdata_diff =  dhcpop->op_len - data[offset_data+1];
						}
					
						tx_opdata[offset_data] = data[offset_data];      //code
						tx_opdata[offset_data+1] = dhcpop->op_len;	//len
						*tx_oplen = op_len - data[offset_data+1] + dhcpop->op_len;
						for(data_i=0;data_i<dhcpop->op_len;data_i++)
						{
							tx_opdata[offset_data+2+data_i] = dhcpop->op_data.str[data_i];
						}
						data_j = offset_data + 2 + dhcpop->op_len;
						offset_data = offset_data + data[offset_data+1]+2;
						
						data_k=0;
						for(data_i=offset_data;data_i<op_len;data_i++)
						{
							//temp_buff[data_k] = data[data_i];
							tx_opdata[data_j+data_k] = data[data_i];
							data_k++;
						}
		
						done_i = TS_DHCP_TRUE;
					}
					//offset_data = offset_data + data[offset_data+1] + 2;
					
				}
				else
				{
					tx_opdata[offset_data] = data[offset_data];      //code
					tx_opdata[offset_data+1] = data[offset_data+1];   //len
					//memcpy(tx_opdata+offset_data+2,data+offset_data+2,data[offset_data+1]);//data
					for( data_i=0;data_i<data[offset_data+1];data_i++)
					{
						tx_opdata[offset_data+2+data_i] = data[offset_data+2+data_i];
					}
					offset_data = offset_data + data[offset_data+1] + 2;
					*tx_oplen = offset_data;
				}
				break;
			case TS_DHCP_OPTION82_CODE:
				if( flags == TS_DHCP_OPTION82_CODE)
				{
					if(act == TS_PKT_DEL )
					{	
						data_j = offset_data;
						for(data_i=offset_data;data_i<op_len;data_i++)
						{
							if( data[data_i] == TS_DHCP_OPTION82_CODE )
							{
								data_i = data_i + data[data_i+1] +2;
								*pdata_diff = data[data_i+1] +2;
								//continue;
							}
							else
							{
								tx_opdata[data_j] = data[data_i];
								data_j++;
							}
						}
						*tx_oplen = data_j;
						done_i = TS_DHCP_TRUE;
					}
					else if(act == TS_PKT_ADD )
					{
						/*exist no-use add*/
					}
					else if( act == TS_PKT_REPLACE )
					{

						tmp_offset = offset_data;

						//if( data[offset_data+1] > dhcpop->op_len)
						//{
							//*pdata_diff =  data[offset_data+1] - dhcpop->op_len;
						//}
						//else
						{
							*pdata_diff =  dhcpop->op_len - data[offset_data+1];
						}
						
						#if 1
						tx_opdata[offset_data] = data[offset_data];      //code
						tx_opdata[offset_data+1] = dhcpop->op_len;	//len
						*tx_oplen = op_len - data[offset_data+1] + dhcpop->op_len;
						for(data_i=0;data_i<dhcpop->op_len;data_i++)
						{
							tx_opdata[offset_data+2+data_i] = dhcpop->op_data.str[data_i];
						}
						data_j = offset_data + 2 + dhcpop->op_len;
						offset_data = offset_data + data[offset_data+1]+2;
						
						data_k=0;
						for(data_i=offset_data;data_i<op_len;data_i++)
						{
							//temp_buff[data_k] = data[data_i];
							tx_opdata[data_j+data_k] = data[data_i];
							data_k++;
						}
						#endif
						done_i = TS_DHCP_TRUE;
					}	
				}
				else
				{
					
					tx_opdata[offset_data] = data[offset_data];      //code
					tx_opdata[offset_data+1] = data[offset_data+1];   //len
					memcpy(tx_opdata+offset_data+2,data+offset_data+2,data[offset_data+1]);//data
					offset_data = offset_data + data[offset_data+1] + 2;
					*tx_oplen = offset_data;
					
				}
				break;
			case TS_DHCP_OPTION255_END:    //no exist
				if( act == TS_PKT_ADD )
				{
					tmp_offset = offset_data;
					if( flags == TS_DHCP_OPTION60_CODE )
					{
						tx_opdata[offset_data] = TS_DHCP_OPTION60_CODE;   //code
						tx_opdata[offset_data + 1] = dhcpop->op_len;     //len
						for(data_i=0;data_i<dhcpop->op_len;data_i++)
						{
							tx_opdata[offset_data+2+data_i] = dhcpop->op_data.str[data_i];
						}
						data_j = offset_data + 2 + dhcpop->op_len;
						for(data_i=0;data_i<(op_len - tmp_offset);data_i++)
						{
							tx_opdata[data_j+data_i] = data[offset_data+data_i];
						}
						*tx_oplen = op_len + 2 + dhcpop->op_len;
						*pdata_diff = 2 + dhcpop->op_len;
						done_i = TS_DHCP_TRUE;
					}
					else if( flags == TS_DHCP_OPTION82_CODE )
					{
						/* 
							suboption 01(circuit id)
							User-defined 
							suboption 02(remote id)
							default: olt mac
						*/
						tx_opdata[offset_data] = TS_DHCP_OPTION82_CODE;
						tx_opdata[offset_data + 1] = ( dhcpop->op_len + 2 ) + (2 + 6); 
						print_debug("debug==>op82(circuit id)op_len(%d),op_data.str(%s)",dhcpop->op_len,dhcpop->op_data.str);
						/*circuit id 01*/
						tx_opdata[offset_data + 2] = 0x01;
						tx_opdata[offset_data + 3] = dhcpop->op_len;
						for(data_i=0;data_i<dhcpop->op_len;data_i++)
						{
							tx_opdata[offset_data+4+data_i] = dhcpop->op_data.str[data_i];
						}
						data_j = offset_data + 4 + dhcpop->op_len;
						/*circuit id 02*/
						tx_opdata[data_j] = 0x02;
						tx_opdata[data_j+1] = 0x06;

						for(data_i=0;data_i<tx_opdata[data_j+1];data_i++)
						{
							tx_opdata[data_j+2+data_i] = mac_addr[data_i];
						}
						data_j = data_j + 2 + tx_opdata[data_j+1];
						for(data_i=0;data_i<(op_len - tmp_offset);data_i++)
						{
							tx_opdata[data_j+data_i] = data[offset_data+data_i];
						}
						*tx_oplen = op_len + 2 + dhcpop->op_len;
						*pdata_diff = 2 + dhcpop->op_len;
						done_i = TS_DHCP_TRUE;
					}
				}
				else
				{
					memcpy(tx_opdata+offset_data,data+offset_data,op_len-offset_data);//data
					*tx_oplen = op_len;
					*pdata_diff = 0;
					done_i = TS_DHCP_TRUE;
				}
				break;
			default:
					tx_opdata[offset_data] = data[offset_data];      //code
					tx_opdata[offset_data+1] = data[offset_data+1];   //len
					memcpy(tx_opdata+offset_data+2,data+offset_data+2,data[offset_data+1]);//data
					offset_data = offset_data + data[offset_data+1] + 2;
					*tx_oplen = offset_data;
				break;
		}
	}
	print_debug("debug==>*tx_oplen(%d),*pdata_diff(%d)",*tx_oplen,*pdata_diff);
	return TS_DHCP_PKT_OK;		
}



int ts_DhcpPktHandler(bcm_pkt_t *pkt,ts_uint32 relay_ip_dir,ts_uint32 option_offset_len, ts_uint32 ethPro_offset, ts_uint32 tagif, ts_uint32 dir)
{

	u8_t *pkt_data = (u8_t *)pkt->_pkt_data.data; 
	int rv = TS_DHCP_PKT_OK;
	unsigned char dhcp_relay_state;
	unsigned char dhcpsnooping_state;
	unsigned char src_port = if_sw_to_panel(pkt->src_port);

	unsigned char relay_ip[4] = {0};
	unsigned char temp_ip[20] = {0};
	unsigned char relay_mac[6] = {0};
	unsigned char server_ip[4] = {0};
	unsigned char server_mac[6] = {0};
	int 		receive_is = 0;
	int pkt_total_len = BCM_PKT_IEEE_LEN(pkt);
	u8_t tx_buff[300] = {0};
	unsigned int  tx_buff_len;
	unsigned short vlan_id = pkt->vlan, vlanyid = BCM_PKT_VLAN_ID(pkt);

	int dhcp_msg_type;   // 1 - 8
	int dip_offset = 0,sip_offset = 0,liveTime_offset = 0;
	unsigned pkt_op60_action;
	unsigned pkt_op82_action;
	oltport pbmp;
	ts_uint32 trust;
	ts_uint32 dst_port;
	int rc = TS_DHCP_PKT_OK;
	
	ts_uint32 act =0;
	unsigned char data_op[512] = {0};
	ts_uint32  buff_op_len = 0,tx_opData_len=0;
	ts_uint32 op_exsit;
	ts_uint32 op_flags;
	unsigned int  tx_total_len;
	u8_t tx_data[1500] = {0};
	ts_dhcp_optionConfig dhcRop;
	ts_dhcp_optionConfig dhcSNPop;
	ts_uint32 discvoer_is;
	ts_uint32 opdata_i =0;
	int pdata_diff = 0;
	
	print_debug("dir(%d) relay_ip_dir(%d), option_offset_len(%d), src_port(%d) , tagif(%d),vlan_id(%d), vlanyid(%d)\r\n",dir, relay_ip_dir,option_offset_len,src_port,tagif,vlan_id,vlanyid);
	
	dip_offset 			= ethPro_offset - TS_IPADDR_OFFSET_LEN;
	sip_offset 			= dip_offset - TS_IPADDR_OFFSET_LEN;
	liveTime_offset	 	= ethPro_offset - TS_DHCP_PKT_LIVE_TIME_OFFSET;

	//printf("\r\n ts_DhcpPktHandler==> liveTime_offset: %d,vlan_id: %d , pkt_total_len = %d  \r\n ",liveTime_offset,vlan_id, pkt_total_len);
	/*	OPTION	  */
	int done_i =0,data_i=0,offset_len=0,temp_offset_len = 0;
	
	temp_offset_len = option_offset_len;


	//DHCP Server
	//TDB
	//optionN exist ?
		//ts_dhcpOptionNexistIs
	

	memset(&dhcRop,0,sizeof(ts_dhcp_option60Config));
	memset(&dhcSNPop,0,sizeof(ts_dhcp_option82Config));
	
	
//Relay option60
	
	dhcp_relay_state = ts_CheckDhcpRelayState();
	if( dhcp_relay_state == TS_DHCP_STATE_ENABLED )
	{
		ts_dhcpDiscoverSectionIs(pkt_data+option_offset_len, &discvoer_is);
		print_debug("debug==> op60discvoer_is(%d),egress_port(%d)",discvoer_is,g_ts_DhcpGlobalConfig.dhcp_Reley.egress_port);
		if( discvoer_is == TS_DHCP_TRUE )
		{	

			buff_op_len = pkt_total_len - option_offset_len;
			//check
			op_flags = TS_DHCP_OPTION60_CODE;
			ts_dhcpOptionNexistIs(pkt_data+option_offset_len,  op_flags, &op_exsit);

			//get action
			ts_dhcpRelayOption60Get(&dhcRop);

			if( dhcRop.op_act == TS_DHOP_ACTION_DROP )
			{
				if( op_exsit == TS_DHCP_TRUE )
				{
					act = TS_PKT_DEL;
					ts_dhcpOptionModify(&dhcRop,pkt_data+option_offset_len, op_flags,  act, buff_op_len, data_op, &tx_opData_len,&pdata_diff);
				}
				
			}
			else if( dhcRop.op_act == TS_DHOP_ACTION_REPLACE )
			{
				if( op_exsit == TS_DHCP_TRUE )
				{
					act = TS_PKT_REPLACE;
					ts_dhcpOptionModify(&dhcRop,pkt_data+option_offset_len, op_flags,  act, buff_op_len, data_op, &tx_opData_len,&pdata_diff);
				}
				else
				{
					act = TS_PKT_ADD;
					ts_dhcpOptionModify(&dhcRop,pkt_data+option_offset_len, op_flags,  act, buff_op_len, data_op, &tx_opData_len,&pdata_diff);
				}
			}
			else
			{
				tx_opData_len = pkt_total_len - option_offset_len;
				//memcpy(data_op,pkt_data+option_offset_len,tx_opData_len);
				for(opdata_i=0;opdata_i<tx_opData_len;opdata_i++)
				{
					data_op[opdata_i] = pkt_data[option_offset_len+opdata_i];
				}
				//print_code_stream(data_op,tx_opData_len);
				pdata_diff = 0;
			}

			
		}	
		else
		{
			tx_opData_len = pkt_total_len - option_offset_len;
			//memcpy(data_op,pkt_data+option_offset_len,tx_opData_len);
			for(opdata_i=0;opdata_i<tx_opData_len;opdata_i++)
			{
				data_op[opdata_i] = pkt_data[option_offset_len+opdata_i];
			}
			pdata_diff = 0;
			
		}
		//print_code_stream(data_op,tx_opData_len);
		//ts_dhcpOptionNexistIs(pkt_data+option_offset_len,  op_flags, &op_exsit);

	}
/*****************************
* DHCP Snooping
******************************/	
	//1. get state
	dhcpsnooping_state = ts_CheckDhcpSnoopingState();
	if( dhcpsnooping_state == TS_DHCP_STATE_ENABLED )
	{
		print_debug("Dhcp snooping src_port(%d)",src_port);
		ts_dhcpSnoopingTrustGet( src_port, &trust);
		print_debug("Dhcp snooping trust(%d)",trust);
		if( trust == DHCP_SNOOPING_TRUST_DISABLED)
		{
			print_debug("srcPort(%d) trust disable",src_port);
			return TS_DHCP_SNOOPING_TRUST_DIS; //TS_DHCP_SNOOPING_TRUST_DIS
		}
		
		buff_op_len = pkt_total_len - option_offset_len;
		//check
		op_flags = TS_DHCP_OPTION82_CODE;
		ts_dhcpOptionNexistIs(pkt_data+option_offset_len,  op_flags, &op_exsit);
		
		ts_dhcpSnoopingInfomationGet(&dhcSNPop);
		print_debug("Dhcp snooping option82 op_exsit(%d),dhcSNPop.op_act(%d), buff_op_len(%d)",op_exsit,dhcSNPop.op_act,buff_op_len);
		print_debug("Dhcp snooping option82 op_len(%d),dhcSNPop.op_data(%s)",dhcSNPop.op_len,dhcSNPop.op_data.str);

		//get action
		//ts_dhcpRelayOption60Get(&dhcRop);		
		if( dhcSNPop.op_act == TS_DHOP_ACTION_DROP && dir == TS_DHCP_PKT_REQUEST )
		{
			if( op_exsit == TS_DHCP_TRUE )
			{
				act = TS_PKT_DEL;
				ts_dhcpOptionModify(&dhcSNPop,pkt_data+option_offset_len, op_flags,  act, buff_op_len, data_op, &tx_opData_len,&pdata_diff);
			}
			
		}
		else if( dhcSNPop.op_act == TS_DHOP_ACTION_REPLACE && dir == TS_DHCP_PKT_REQUEST )
		{
			if( op_exsit == TS_DHCP_TRUE )
			{
				act = TS_PKT_REPLACE;
				ts_dhcpOptionModify(&dhcSNPop,pkt_data+option_offset_len, op_flags,  act, buff_op_len, data_op, &tx_opData_len,&pdata_diff);
			}
			else
			{
				act = TS_PKT_ADD;
				ts_dhcpOptionModify(&dhcSNPop,pkt_data+option_offset_len, op_flags,  act, buff_op_len, data_op, &tx_opData_len,&pdata_diff);
			}
		}
		else
		{
			tx_opData_len = pkt_total_len - option_offset_len;
			print_debug("KEEP==>pkt_total_len(%d), option_offset_len(%d), tx_opData_len(%d)",pkt_total_len,option_offset_len,tx_opData_len);
			//memcpy(data_op,pkt_data+option_offset_len,tx_opData_len);
			for(opdata_i=0;opdata_i<tx_opData_len;opdata_i++)
			{
				data_op[opdata_i] = pkt_data[option_offset_len+opdata_i];
			}
			pdata_diff = 0;
			
		}
		//print_code_stream(data_op,tx_opData_len);
		
	}


	print_debug("dhcp_relay_state(%d), dhcpsnooping_state(%d), tx_opData_len(%d)",dhcp_relay_state,dhcpsnooping_state,tx_opData_len);
	if( dhcp_relay_state != TS_DHCP_STATE_ENABLED && (dhcpsnooping_state != TS_DHCP_STATE_ENABLED))
	{
		tx_opData_len = pkt_total_len - option_offset_len;
		print_debug("option_offset_len(%d), tx_opData_len(%d)",option_offset_len,tx_opData_len);
		//print_code_stream(pkt_data+option_offset_len,tx_opData_len);
		for(opdata_i=0;opdata_i<tx_opData_len;opdata_i++)
		{
			data_op[opdata_i] = pkt_data[option_offset_len+opdata_i];
		}
		//print_code_stream(data_op,tx_opData_len);
		//memcpy(data_op,pkt_data+option_offset_len,tx_opData_len);
	}


/* 修改位移差*/
ts_DhcpPacketHandle wy_data;
ts_uint32 wy_offset_len = 0;
memset(&wy_data,0,sizeof(ts_DhcpPacketHandle));
wy_offset_len = wy_offset_len + sizeof(ts_dhcpPktSrcDstMac);
if( pkt_data[wy_offset_len] == 0x92 && pkt_data[wy_offset_len+1] == 0x00 )
{
	wy_offset_len = wy_offset_len + sizeof(ts_dhcpPktGemIDTpid);
}

if( pkt_data[wy_offset_len] == 0x81 && pkt_data[wy_offset_len+1] == 0x00 )
{
	wy_offset_len = wy_offset_len + sizeof(ts_dhcpPktTagSVid);
	if( pkt_data[wy_offset_len] == 0x81 && pkt_data[wy_offset_len+1] == 0x00 )
	{
		wy_offset_len = wy_offset_len + sizeof(ts_dhcpPktTagCVid);

	}
}

wy_data.etype = (ts_dhcpPktETypeNetPro *)(pkt_data+wy_offset_len);

print_debug("[OLD]ether_totalLen(%d), pdata_diff(%d),act(%d) [101-add, 102-del, 103-replace]",ntohs(wy_data.etype->ether_totalLen),pdata_diff,act);
if(act == TS_PKT_DEL)
{
	wy_data.etype->ether_totalLen = htons(ntohs(wy_data.etype->ether_totalLen) - pdata_diff);
}
else if( act == TS_PKT_ADD )
{
	wy_data.etype->ether_totalLen = htons(ntohs(wy_data.etype->ether_totalLen) + pdata_diff);
}
else if( act == TS_PKT_REPLACE )
{
	wy_data.etype->ether_totalLen = htons(ntohs(wy_data.etype->ether_totalLen) + pdata_diff);
}
wy_offset_len = wy_offset_len + sizeof(ts_dhcpPktETypeNetPro);

wy_data.UproData = (ts_dhcpPktUserDataPro *)(pkt_data+wy_offset_len);
if(act == TS_PKT_DEL)
{
	wy_data.UproData->udatalen = htons(ntohs(wy_data.UproData->udatalen) - pdata_diff);
}
else if( act == TS_PKT_ADD )
{
	wy_data.UproData->udatalen = htons(ntohs(wy_data.UproData->udatalen) + pdata_diff);
}
else if( act == TS_PKT_REPLACE )
{
	wy_data.UproData->udatalen = htons(ntohs(wy_data.UproData->udatalen) + pdata_diff);
}

print_debug("[NEW]ether_totalLen(%d), pdata_diff(%d),act(%d) [101-add, 102-del, 103-replace]",ntohs(wy_data.etype->ether_totalLen),pdata_diff,act);

//ipdata total len

//udp len
/*****************************
* DHCP Message type
******************************/ 
	//dhcp_relay_state = ts_CheckDhcpRelayState();
	//if( dhcp_relay_state == TS_DHCP_STATE_ENABLED )
	{
		while(!done_i)
		{
			switch(pkt_data[temp_offset_len]) 
			{
				case TS_DHCP_OPTION53_CODE:    //option53: DHCP MESSAGE TYPE
				    rc = ts_dhcpRelayOp53ModifyPkt(pkt,option_offset_len,temp_offset_len,tagif,tx_buff,&tx_buff_len,&dst_port);
					if(rc != TS_DHCP_PKT_OK)
					{
						print_debug("\r\nWarning: rc(%d)\r\n",rc);
						return rc;
					}
					done_i = 1;
					break;
				default:
					temp_offset_len = temp_offset_len + 2 + pkt_data[temp_offset_len+1];
					break;
					
		   }

		}

		//option
		//unsigned int  tx_total_len;
		//u8_t tx_data[1500] = {0};
		print_debug("tx_buff_len(%d), tx_opData_len(%d)",tx_buff_len,tx_opData_len);
		memcpy(tx_data,tx_buff,tx_buff_len);
		
		//print_code_stream(tx_buff,tx_buff_len);
		memcpy(tx_data+tx_buff_len,data_op,tx_opData_len);
		
		//send
		//ts_DhcpPktSend(tx_buff, tx_buff_len, vlan_id,src_port, dst_port);
		tx_total_len = tx_buff_len + tx_opData_len;

		//print_code_stream(tx_data,tx_total_len);
		
		ts_DhcpPktSend(tx_data, tx_total_len, vlan_id,src_port, dst_port,vlanyid);
	}
	//else
	{
		//printf("========>>>>>>>>>>> No dhcp relay mode!!!!!!!!!!\r\n");
		//ts_DhcpPktSend(pkt_data, pkt_total_len, vlan_id, src_port, ts_uint8 dst_port)
	}
	//printf("\r\n ########### tx_buff_len = %d ,pkt_total_len=%d ############ \r\n",tx_buff_len,pkt_total_len);
	//print_code_stream(tx_buff, tx_buff_len);

	return TS_DHCP_PKT_OK;
}


TS_DHCP_CODE ts_dhcpLocalServerHandler(bcm_pkt_t *pkt, unsigned int tagif, unsigned int option_offset_len)
{
	ts_uint8 server_mac[6] = {0};
	ts_uint8 client_mac[6] = {0};
	ts_uint8 *rx_data = (ts_uint8 *)pkt->_pkt_data.data;
	ts_uint32 src_port = if_sw_to_panel(pkt->src_port);
	unsigned int temp_option_len;
	ts_uint8 tx_buff[1024]={0}, tx_data[300] = {0},tx_op_data[512]={0};
	ts_uint32 tx_total_len,tx_len = 0,tx_oplen = 0;
	ts_uint32 current_msgType, reply_msgType;
	ts_uint32 done_i = 0,rc=TS_DHCP_PKT_OK, op_i = 0, ipPool_i = 0;
	unsigned int ch_addr_offset =0; 
	unsigned int client_ip_offset =0; 
	ts_DhcpPacketHandle dhcppkt;
	ts_uint32 dhcppkt_offset = 0,tx_offset_l = 0;
	ts_uint8 server_ip[4] = {0};
	ts_uint8 client_ip[4] = {0};
	ts_uint8 release_clientip[4] = {0};
	ts_uint8 request_clientip[4] = {0};
	ts_dhcpPktUserDataPro tmp_udataPro;
	dhcp_local_sever_option option_N;
	ts_uint32 ippool_min,ippool_max;
	ts_uint32 valid_ip;
	ts_uint32 leaseTime;
	ts_uint32 op12_valid;
	ts_uint32 op12_len;    //MAX 63
	ts_uint8 op12_data[63] = {0};
	unsigned short vlan_id = pkt->vlan,vlanxid = BCM_PKT_VLAN_ID(pkt);
	ts_uint8 request_ip[4] = {0};
	ts_uint8 reply_msg_type;
	ts_uint8 allvid_len = 0;
	ts_uint32 package_senddata_totallen = 0;
	ts_uint32 ipPool_exist;
	
	memset(&dhcppkt,0,sizeof(ts_DhcpPacketHandle));
	memset(&tmp_udataPro,0,sizeof(ts_dhcpPktUserDataPro));
	memset(&option_N,0,sizeof(dhcp_local_sever_option));
	
	temp_option_len = option_offset_len;

	/*检查源端口的服务器数据配置*/
	rc = dhcpPortLocalServerDataCheck(src_port);
	if( rc != TS_DHCP_PKT_OK )
	{
		print_debug("Warning: local server check data return (%d)",rc);
		return rc;
	}

	/*Ip pool*/
	ippool_min = g_ts_DhcpGlobalConfig.local_server[src_port].start_ip[3];
	ippool_max = g_ts_DhcpGlobalConfig.local_server[src_port].end_ip[3];
	print_debug("src_port(%d), ippool_min(%d), ippool_max(%d), leaseTime(0x%x), vlan_id(%d), vlanxid(%d)",src_port, ippool_min,ippool_max, g_ts_DhcpGlobalConfig.local_server[src_port].leaseTime,vlan_id, vlanxid);

	while( !done_i )
	{
		switch(rx_data[temp_option_len])
		{
			case TS_DHCP_OPTION53_CODE:
				if( rx_data[temp_option_len+2] == TS_DHCP_MESSAGE_TYPE_DISCOVER )
				{
					current_msgType = TS_DHCP_MESSAGE_TYPE_DISCOVER;
				}
				else if( rx_data[temp_option_len+2] == TS_DHCP_MESSAGE_TYPE_REQUEST )
				{
					current_msgType = TS_DHCP_MESSAGE_TYPE_REQUEST;
				}
				else if( rx_data[temp_option_len+2] == TS_DHCP_MESSAGE_TYPE_RELEASE  )
				{
					current_msgType = TS_DHCP_MESSAGE_TYPE_RELEASE;
				}
				else if( rx_data[temp_option_len+2] == TS_DHCP_MESSAGE_TYPE_DECLINE )
				{
					current_msgType = TS_DHCP_MESSAGE_TYPE_DECLINE;
				}
				else if( rx_data[temp_option_len+2] == TS_DHCP_MESSAGE_TYPE_INFORM )
				{
					current_msgType = TS_DHCP_MESSAGE_TYPE_INFORM;
				}
				else
				{
				}
				temp_option_len = temp_option_len+rx_data[temp_option_len+1] + 2;
				break;
			case TS_DHCP_OPTION12_CODE:
				op12_valid = TS_DHCP_TRUE;
				op12_len = rx_data[temp_option_len+1];
			#if 0
				for(op_i=0;op_i<op12_len;op12_len++)
				{
					op12_data[op_i] = rx_data[2+temp_option_len+op_i];
				}		
			#endif
				strcpy(op12_data,rx_data+temp_option_len+2);
				
				temp_option_len = temp_option_len+rx_data[temp_option_len+1] + 2;
				break;
			case TS_DHCP_OPTION50_CODE:
				/*Request ip address*/
				ts_IPaddressTranslate(rx_data+temp_option_len+2, request_ip);
				print_debug("request_ip(%d.%d.%d.%d)",request_ip[0],request_ip[1],request_ip[2],request_ip[3]);
				temp_option_len = temp_option_len+rx_data[temp_option_len+1] + 2;
				break;
			case TS_DHCP_OPTION255_END:
				done_i = 1;
				break;
			default:
				temp_option_len = temp_option_len+rx_data[temp_option_len+1] + 2;
				break;	
		}
	}

		
	ch_addr_offset = option_offset_len - (TS_RELAY_AGENTIP_OPTION_OFFSET_LEN - TS_IPADDR_OFFSET_LEN) ;
	client_ip_offset = ch_addr_offset - (4*TS_IPADDR_OFFSET_LEN);
	
	ts_MacaddressTranslate(rx_data+ch_addr_offset, client_mac);		
	print_debug("serverMac(%02x:%02x:%02x:%02x:%02x:%02x), clentMac(%02x:%02x:%02x:%02x:%02x:%02x)", \
			server_mac[0],server_mac[1],server_mac[2],server_mac[3],server_mac[4],server_mac[5], \
			client_mac[0],client_mac[1],client_mac[2],client_mac[3],client_mac[4],client_mac[5]);

	if( current_msgType == TS_DHCP_MESSAGE_TYPE_DISCOVER )
	{
		reply_msg_type = TS_DHCP_MESSAGE_TYPE_OFFER;
	}
	else if( current_msgType == TS_DHCP_MESSAGE_TYPE_REQUEST)
	{
		ts_IPaddressTranslate(rx_data+client_ip_offset, request_clientip);
		print_debug("client_ip_offset(%d),request_clientip[%d.%d.%d.%d], request_ip[%d,%d.%d.%d], client_mac[%02x:%02x:%02x:%02x:%02x:%02x]",client_ip_offset,request_clientip[0],\
				request_clientip[1],request_clientip[2],request_clientip[3],request_ip[0],request_ip[1],request_ip[2],request_ip[3],\
				client_mac[0],client_mac[1],client_mac[2],client_mac[3],client_mac[4],client_mac[5]);
		
		/*如果请求的IP为IPpool段内,则返回ACK.否则返回NAK*/

		/*请求的IP地址是否在范围内, request报文clientip携带在bootp client ipaddr里或是option50*/
		rc = ts_chechRequestIPisOutscope(src_port,request_ip);
		if(rc != TS_DHCP_PKT_OK )
		{
			if( request_clientip[0]!= 0x0 &&
			request_clientip[1]!= 0x0 &&
			request_clientip[2]!= 0x0 &&
			request_clientip[3]!= 0x0)
			{
				rc = ts_chechRequestIPisOutscope(src_port,request_clientip);
				if(rc != TS_DHCP_PKT_OK )
				{
					reply_msg_type = TS_DHCP_MESSAGE_TYPE_NAK; //(option53 option54 option255)
				}
				else
				{
					rc = ts_RemoteClientFindIsexist(src_port,client_mac,request_clientip,&ipPool_exist);
					if( ipPool_exist == TS_DHCP_TRUE )
					{
						print_debug("request_clientip(%d.%d.%d.%d) exist(%d).",request_clientip[0],request_clientip[1],request_clientip[2],request_clientip[3],ipPool_exist);
						reply_msg_type = TS_DHCP_MESSAGE_TYPE_NAK;	
					}
					else
					{
						reply_msg_type = TS_DHCP_MESSAGE_TYPE_ACK;	
					}
				}
			}
			else
			{
				reply_msg_type = TS_DHCP_MESSAGE_TYPE_NAK; //(option53 option54 option255)
			}
		}
		else
		{
				rc = ts_RemoteClientFindIsexist(src_port,client_mac,request_ip,&ipPool_exist);
				if( ipPool_exist == TS_DHCP_TRUE )
				{
					print_debug("request_ip(%d.%d.%d.%d) exist(%d).",request_ip[0],request_ip[1],request_ip[2],request_ip[3],ipPool_exist);
					reply_msg_type = TS_DHCP_MESSAGE_TYPE_NAK;	
				}
				else
				{
					reply_msg_type = TS_DHCP_MESSAGE_TYPE_ACK;	
				}
		}
		
	}	
	else if( current_msgType == TS_DHCP_MESSAGE_TYPE_RELEASE)
	{
		ts_IPaddressTranslate(rx_data+client_ip_offset, release_clientip);
		
		print_debug("client_ip_offset(%d),request_clientip[%d.%d.%d.%d]",client_ip_offset,release_clientip[0],\
				release_clientip[1],release_clientip[2],release_clientip[3]);
		
		reply_msg_type = TS_DHCP_MESSAGE_TYPE_RELEASE;
	}
	
	for(ipPool_i=ippool_min;ipPool_i<=ippool_max;ipPool_i++)
	{
		g_ts_DhcpGlobalConfig.ipPool[src_port][ipPool_i].total_time = g_ts_DhcpGlobalConfig.local_server[src_port].leaseTime;
		if( g_ts_DhcpGlobalConfig.ipPool[src_port][ipPool_i].flags == TS_DHCP_FLASE)
		{
			client_ip[0] = g_ts_DhcpGlobalConfig.local_server[src_port].start_ip[0];
			client_ip[1] = g_ts_DhcpGlobalConfig.local_server[src_port].start_ip[1];
			client_ip[2] = g_ts_DhcpGlobalConfig.local_server[src_port].start_ip[2];
			client_ip[3] = ipPool_i;
			leaseTime = g_ts_DhcpGlobalConfig.ipPool[src_port][ipPool_i].total_time; 
			valid_ip = TS_DHCP_TRUE;
			break;	
		}
	}
		print_debug("valid_ip(%d), ipPool_i(%d)",valid_ip, ipPool_i);
		if( valid_ip != TS_DHCP_TRUE )
		{
			print_debug("Warning: ip pool full!");
			return TS_DHCP_PKT_IP_POOL_FULL;
		}
	
		

	print_debug("op12_data(%s)",op12_data);
	
	ts_sysHWAddrGet("eth0", server_mac);
	
	
	//printf("\r\n==> current_msgType(%d), server_mac: %02x:%02x:%02x:%02x:%02x:%02x\r\n",current_msgType,server_mac[0],server_mac[1],
		//	server_mac[2],server_mac[3],server_mac[4],server_mac[5]);
	//printf("\r\n==> ch_addr_offset(%d), server_mac: %02x:%02x:%02x:%02x:%02x:%02x\r\n",ch_addr_offset,rx_data[ch_addr_offset+0],rx_data[ch_addr_offset+1],
			//rx_data[ch_addr_offset+2],rx_data[ch_addr_offset+3],rx_data[ch_addr_offset+4],rx_data[ch_addr_offset+5]);

	dhcppkt.macAddr = (ts_dhcpPktSrcDstMac *)(rx_data+dhcppkt_offset);
	//memcpy(tx_data+dhcppkt_offset,&dhcppkt.gemCon,sizeof(ts_dhcpPktGemIDTpid));
	
	ts_MacaddressTranslate(rx_data+TS_DHCP_PKT_DMAC_LEN,dhcppkt.macAddr->dstMac);
	ts_MacaddressTranslate(server_mac,dhcppkt.macAddr->srcMac);

	print_debug("dhcppkt_offset(%d)",dhcppkt_offset);
	memcpy(tx_data+dhcppkt_offset,dhcppkt.macAddr,sizeof(ts_dhcpPktSrcDstMac));
	
	dhcppkt_offset = dhcppkt_offset + sizeof(ts_dhcpPktSrcDstMac);

	tx_offset_l = dhcppkt_offset;    //debug
	
	//tx_len = dhcppkt_offset;
	
	if( src_port<= SYS_PON_PORT_MAX)
	{
		//SRC_PORT-> pon
		//get gemvid
		dhcppkt.gemCon = (ts_dhcpPktGemIDTpid *)(rx_data+dhcppkt_offset);
		
		
		memcpy(tx_data+dhcppkt_offset,dhcppkt.gemCon,sizeof(ts_dhcpPktGemIDTpid));
		dhcppkt_offset = dhcppkt_offset + sizeof(ts_dhcpPktGemIDTpid);
		tx_offset_l = dhcppkt_offset; 
		allvid_len = allvid_len + sizeof(ts_dhcpPktGemIDTpid);
		vlan_id = ntohs(dhcppkt.gemCon->gemId_val);
		print_debug("vlan_id(%d)",vlan_id);
		//tx_len = dhcppkt_offset;
	}
	
	if( tagif == 1)
	{
		
		dhcppkt.s_vlan = (ts_dhcpPktTagSVid *)(rx_data+dhcppkt_offset);
		
		memcpy(tx_data+dhcppkt_offset,dhcppkt.s_vlan,sizeof(ts_dhcpPktTagSVid));  //debug test close
		
		dhcppkt_offset = dhcppkt_offset + sizeof(ts_dhcpPktTagSVid);	
		allvid_len = allvid_len + sizeof(ts_dhcpPktTagSVid);	
		tx_offset_l = dhcppkt_offset;    //debug test close
		
		//print_debug("[%s(%d)]dhcppkt_offset(%d)",__func__,__LINE__,dhcppkt_offset);
		
	}
	else if( tagif == 2)
	{
		dhcppkt.s_vlan = (ts_dhcpPktTagSVid *)(rx_data+dhcppkt_offset);
		memcpy(tx_data+dhcppkt_offset,dhcppkt.s_vlan,sizeof(ts_dhcpPktTagSVid));
		dhcppkt_offset = dhcppkt_offset + sizeof(ts_dhcpPktTagSVid);
		tx_offset_l = dhcppkt_offset;
		
		dhcppkt.c_vlan = (ts_dhcpPktTagCVid *)(rx_data+dhcppkt_offset);
		memcpy(tx_data+dhcppkt_offset,dhcppkt.c_vlan,sizeof(ts_dhcpPktTagCVid));
		dhcppkt_offset = dhcppkt_offset + sizeof(ts_dhcpPktTagCVid);
		tx_offset_l = dhcppkt_offset;
		allvid_len = allvid_len + sizeof(ts_dhcpPktTagCVid);
	}
	print_debug("vlan_id( %d), tagif(%d)",vlan_id,tagif);
/*ETypeNetPro*/
	dhcppkt.etype = (ts_dhcpPktETypeNetPro *)(rx_data+dhcppkt_offset);
	dhcppkt.etype->ether_totalLen = htons(TS_DHCP_LOCAL_SERVER_TOTAL_LENGTH);

	//ts_checkLocalServerConfigValidis();
	dhcppkt.etype->eth_timeToLive = TS_DHCP_LIVE_TIME_DEFAULT_VAL;
	
	ts_IPaddressTranslate(g_ts_DhcpGlobalConfig.local_server[src_port].server_ip, dhcppkt.etype->eth_sip_addr);
	ts_IPaddressTranslate(g_ts_DhcpGlobalConfig.local_server[src_port].server_ip, server_ip);
	
	//memcpy(tx_data+dhcppkt_offset,dhcppkt.etype,sizeof(ts_dhcpPktETypeNetPro));
	memcpy(tx_data+tx_offset_l,dhcppkt.etype,sizeof(ts_dhcpPktETypeNetPro));
	dhcppkt_offset = dhcppkt_offset + sizeof(ts_dhcpPktETypeNetPro);
	tx_offset_l = tx_offset_l  + sizeof(ts_dhcpPktETypeNetPro);
/*UserDataPro*/	
	dhcppkt.UproData = (ts_dhcpPktUserDataPro *)(rx_data+dhcppkt_offset);

	tmp_udataPro.udatalen = htons(TS_DHCP_LOCAL_SERVER_USRPRO_LENGTH);
	tmp_udataPro.uSport   = dhcppkt.UproData->uDport;
	tmp_udataPro.uDport   = dhcppkt.UproData->uSport;
	print_debug("tmp==>> uSport( %d), uDport(%d) \r\n",tmp_udataPro.uSport,tmp_udataPro.uDport);
	dhcppkt.UproData->udatalen = tmp_udataPro.udatalen;
	dhcppkt.UproData->uDport = tmp_udataPro.uDport;
	dhcppkt.UproData->uSport = tmp_udataPro.uSport;
	print_debug("uSport( %d), uDport(%d) \r\n",dhcppkt.UproData->uSport,dhcppkt.UproData->uDport);
	//[bcm.user:ts_dhcpLocalServerHandler:2487]: [ts_dhcpLocalServerHandler(2487)]uSport( 17408), uDport(17152) 43 67
	
	//memcpy(tx_data+dhcppkt_offset,dhcppkt.UproData,sizeof(ts_dhcpPktUserDataPro));
	memcpy(tx_data+tx_offset_l,dhcppkt.UproData,sizeof(ts_dhcpPktUserDataPro));   //debug
	dhcppkt_offset = dhcppkt_offset + sizeof(ts_dhcpPktUserDataPro);
	tx_offset_l = tx_offset_l+ sizeof(ts_dhcpPktUserDataPro);; 


	
/*bootstrapProtocol*/		
	dhcppkt.bootp = (ts_DhcpbootstrapProtocol *)(rx_data+dhcppkt_offset);
	
	
	dhcppkt.bootp->OPtype = TS_DHCP_MT_REPLY;

	if( reply_msg_type == TS_DHCP_MESSAGE_TYPE_ACK || ( reply_msg_type == TS_DHCP_MESSAGE_TYPE_OFFER ))
	{
		ts_IPaddressTranslate(client_ip, dhcppkt.bootp->yi_addr);
	}
	dhcppkt.bootp->seconds = 0x0000;

	//memcpy(tx_data+dhcppkt_offset,dhcppkt.bootp,sizeof(ts_DhcpbootstrapProtocol));
	memcpy(tx_data+tx_offset_l,dhcppkt.bootp,sizeof(ts_DhcpbootstrapProtocol));   //debug
	
	dhcppkt_offset = dhcppkt_offset + sizeof(ts_DhcpbootstrapProtocol);
	tx_offset_l = tx_offset_l + sizeof(ts_DhcpbootstrapProtocol);
	
	//tx_len = dhcppkt_offset;
	tx_len = tx_offset_l;
	print_debug("dhcppkt_offset(%d) tx_len(%d)\r\n",dhcppkt_offset,tx_len);
	//print_code_stream(tx_data, tx_len);
	memcpy(tx_buff,tx_data,tx_len);
	
	switch(current_msgType)
	{
		case TS_DHCP_MESSAGE_TYPE_DISCOVER:
		case TS_DHCP_MESSAGE_TYPE_REQUEST:
			//Offer
			//fill data
			//OPTION53
			
			memset(&option_N,0,sizeof(dhcp_local_sever_option));
			option_N.code 	= TS_DHCP_OPTION53_CODE;
			option_N.len  	= TS_DHCP_OPTION53_LEN;
			option_N.data[0]= reply_msg_type;
			
			tx_op_data[tx_oplen] = TS_DHCP_OPTION53_CODE;
			tx_op_data[tx_oplen+1] = TS_DHCP_OPTION53_LEN;
			tx_op_data[tx_oplen+2] = reply_msg_type;
			tx_oplen = tx_oplen + option_N.len + 2;
			
			//option54 dhcp server identifier
			//memset(&option_N,0,sizeof(dhcp_local_sever_option));
			tx_op_data[tx_oplen]	= TS_DHCP_OPTION54_CODE;
			tx_op_data[tx_oplen+1]	= TS_DHCP_OPTION54_LEN;
			for(op_i=0; op_i<TS_DHCP_OPTION54_LEN; op_i++)
			{
				tx_op_data[tx_oplen+2+op_i] = server_ip[op_i];
			}
			
			tx_oplen = tx_oplen + tx_op_data[tx_oplen+1] + 2;
			
	if( reply_msg_type == TS_DHCP_MESSAGE_TYPE_NAK )
	{
		
	}
	else
	{
			//option51 lease time
			//memset(&option_N,0,sizeof(dhcp_local_sever_option));
			tx_op_data[tx_oplen] = TS_DHCP_OPTION51_CODE;
			tx_op_data[tx_oplen+1]  = TS_DHCP_OPTION51_LEN;
			
				tx_op_data[tx_oplen+2+0] = (leaseTime>>24)&0xff;
				tx_op_data[tx_oplen+2+1] = (leaseTime>>16)&0xff;
				tx_op_data[tx_oplen+2+2] = (leaseTime>>8)&0xff;
				tx_op_data[tx_oplen+2+3] = (leaseTime)&0x000000ff;
				
			tx_oplen = tx_oplen + tx_op_data[tx_oplen+1] + 2;

			//option1 subnetmask
			//memset(&option_N,0,sizeof(dhcp_local_sever_option));
			tx_op_data[tx_oplen] = TS_DHCP_OPTION1_CODE;
			tx_op_data[tx_oplen+1]   = TS_DHCP_OPTION1_LEN;
			for(op_i=0; op_i<TS_DHCP_OPTION1_LEN; op_i++)
			{
				tx_op_data[tx_oplen+2+op_i] = g_ts_DhcpGlobalConfig.local_server[src_port].subnet_mask[op_i];
			}
			tx_oplen = tx_oplen + tx_op_data[tx_oplen+1] + 2;
			
			//option3 Route(gw)
			//memset(&option_N,0,sizeof(dhcp_local_sever_option));
			tx_op_data[tx_oplen] = TS_DHCP_OPTION3_CODE;
			tx_op_data[tx_oplen+1]  = TS_DHCP_OPTION3_LEN;
			for(op_i=0; op_i<TS_DHCP_OPTION3_LEN; op_i++)
			{
				tx_op_data[tx_oplen+2+op_i] = g_ts_DhcpGlobalConfig.local_server[src_port].gw_addr[op_i];
			}
			tx_oplen = tx_oplen + tx_op_data[tx_oplen+1] + 2;
			
			//Option6 domain Name Server(DNS)
			memset(&option_N,0,sizeof(dhcp_local_sever_option));
			tx_op_data[tx_oplen] = TS_DHCP_OPTION6_CODE;
			if(  g_ts_DhcpGlobalConfig.local_server[src_port].dnsMode == TS_DHCP_DNS_MODE_MANUAL )
			{
				tx_op_data[tx_oplen+1]  = TS_DHCP_OPTION6_MANUAL_LEN;
				for(op_i=0; op_i<4; op_i++)
				{
					tx_op_data[tx_oplen+2+op_i] = g_ts_DhcpGlobalConfig.local_server[src_port].dhs1[op_i];
				}
				for(op_i=4; op_i<8; op_i++)
				{
					tx_op_data[tx_oplen+2+op_i] = g_ts_DhcpGlobalConfig.local_server[src_port].dhs2[op_i];
				}
				for(op_i=8; op_i<TS_DHCP_OPTION6_MANUAL_LEN; op_i++)
				{
					tx_op_data[tx_oplen+2+op_i] = g_ts_DhcpGlobalConfig.local_server[src_port].dhs3[op_i];
				}
			}
			else
			{
				tx_op_data[tx_oplen+1]  = TS_DHCP_OPTION6_AUTO_LEN;
				for(op_i=0; op_i<TS_DHCP_OPTION6_AUTO_LEN; op_i++)
				{
					tx_op_data[tx_oplen+2+op_i] = g_ts_DhcpGlobalConfig.local_server[src_port].gw_addr[op_i];
				}
			}
			tx_oplen = tx_oplen + tx_op_data[tx_oplen+1] + 2;
			
			//option15 domain name
			memset(&option_N,0,sizeof(dhcp_local_sever_option));
			tx_op_data[tx_oplen] = TS_DHCP_OPTION15_CODE;
			tx_op_data[tx_oplen+1] = strlen(g_ts_DhcpGlobalConfig.local_server[src_port].domain_name);
			for(op_i=0; op_i<tx_op_data[tx_oplen+1]; op_i++)
			{
				tx_op_data[tx_oplen+2+op_i] = g_ts_DhcpGlobalConfig.local_server[src_port].domain_name[op_i];
			}
			tx_oplen = tx_oplen + tx_op_data[tx_oplen+1] + 2;
			
			//option61 client identifier
			memset(&option_N,0,sizeof(dhcp_local_sever_option));
			tx_op_data[tx_oplen] = TS_DHCP_OPTION61_CODE;
			tx_op_data[tx_oplen+1]  = TS_DHCP_OPTION61_HWTYPE_LEN + TS_DHCP_OPTION61_CLIENT_LEN;
			tx_op_data[tx_oplen+2+0] = TS_DHCP_OPTION61_HWTYPE_DATA;
			for(op_i=TS_DHCP_OPTION61_HWTYPE_LEN; op_i<tx_op_data[tx_oplen+1] ; op_i++)
			{
				tx_op_data[tx_oplen+2+op_i] = client_mac[op_i-1];
			}
			tx_oplen = tx_oplen + tx_op_data[tx_oplen+1] + 2;
			
			//option12 host name
			if(op12_valid){
				memset(&option_N,0,sizeof(dhcp_local_sever_option));
				tx_op_data[tx_oplen] = TS_DHCP_OPTION12_CODE;
				tx_op_data[tx_oplen+1]  = op12_len;
				#if 0  //debug
				for(op_i=0; op_i<op12_len; op_i++)
				{
					//tx_op_data[tx_oplen+2+op_i] = op12_data[op_i];
						print_debug("[%s(%d)]op_i(%d), op12_data(%02x) \r\n",__func__,__LINE__,op_i,op12_data[op_i]);
				}
				#endif
				memcpy(tx_op_data+tx_oplen+2,op12_data,op12_len);

				tx_oplen = tx_oplen + tx_op_data[tx_oplen+1] + 2;
			}
		}
			//option255 end
			tx_op_data[tx_oplen] = TS_DHCP_OPTION255_END;
			tx_oplen = tx_oplen + 1;
			
			break;
		case TS_DHCP_MESSAGE_TYPE_RELEASE:
			if( reply_msg_type == TS_DHCP_MESSAGE_TYPE_RELEASE )
			{
				//del client info
				print_debug("reply_msg_type(%d),release_clientip(%d.%d.%d.%), client_mac(%02x:%02x:%02x:%02x:%02x:%02x)",reply_msg_type, \
							release_clientip[0],release_clientip[1],release_clientip[2],release_clientip[3], \
							client_mac[0],client_mac[1],client_mac[2],client_mac[3],client_mac[4],client_mac[5]);
				ts_RemoteClientFindIsexist(src_port, client_mac, release_clientip, &ipPool_exist);
			}
			
			return 0;
			break;

	}
	print_debug("tx_oplen(%d), allvid_len(%d) \r\n",tx_oplen,allvid_len);
	//print_code_stream(tx_op_data, tx_oplen);
	//memcpy(tx_buff,tx_data,tx_len);
	memcpy(tx_buff+tx_len,tx_op_data,tx_oplen);
	
	
	
	tx_total_len = tx_len + tx_oplen;
	package_senddata_totallen = TS_DHCP_LOCAL_SERVER_HERDER_LEN + TS_DHCP_LOCAL_SERVER_TOTAL_LENGTH + allvid_len;
	print_debug("tx_total_len(%d), package_senddata_totallen(%d)",tx_total_len,package_senddata_totallen);
	for(op_i =tx_total_len; op_i<package_senddata_totallen; op_i++)
	{
		tx_buff[op_i] = 0x00;
	}
	
	rc = ts_DhcpPktSend(tx_buff, package_senddata_totallen, vlan_id, src_port, src_port,vlanxid);
	if( rc != TS_DHCP_PKT_OK)
	{
		print_debug("ts_DhcpPktSend failed.");
		return rc;
	}
	else
	{
		if(reply_msg_type == TS_DHCP_MESSAGE_TYPE_ACK )
		{
			/*发送成功后记录info*/
			ipPool_i = client_ip[3];
			/*将IP pool置为真*/
			
			g_ts_DhcpGlobalConfig.ipPool[src_port][ipPool_i].flags = TS_DHCP_TRUE;
			print_debug("src_port(%d),ipPool_i(%d),flags(%d)",src_port,ipPool_i,g_ts_DhcpGlobalConfig.ipPool[src_port][ipPool_i].flags);
			
			/*记录远程客户端信息*/
			g_ts_DhcpGlobalConfig.Remote_client[src_port][ipPool_i].client_ip[0] = client_ip[0];
			g_ts_DhcpGlobalConfig.Remote_client[src_port][ipPool_i].client_ip[1] = client_ip[1];
			g_ts_DhcpGlobalConfig.Remote_client[src_port][ipPool_i].client_ip[2] = client_ip[2];
			g_ts_DhcpGlobalConfig.Remote_client[src_port][ipPool_i].client_ip[3] = client_ip[3];

			g_ts_DhcpGlobalConfig.Remote_client[src_port][ipPool_i].client_mac[0] = client_mac[0];
			g_ts_DhcpGlobalConfig.Remote_client[src_port][ipPool_i].client_mac[1] = client_mac[1];
			g_ts_DhcpGlobalConfig.Remote_client[src_port][ipPool_i].client_mac[2] = client_mac[2];
			g_ts_DhcpGlobalConfig.Remote_client[src_port][ipPool_i].client_mac[3] = client_mac[3];
			g_ts_DhcpGlobalConfig.Remote_client[src_port][ipPool_i].client_mac[4] = client_mac[4];
			g_ts_DhcpGlobalConfig.Remote_client[src_port][ipPool_i].client_mac[5] = client_mac[5];
			
			g_ts_DhcpGlobalConfig.Remote_client[src_port][ipPool_i].lease_time = g_ts_DhcpGlobalConfig.ipPool[src_port][ipPool_i].total_time;

		//send data successfully
		struct tm *ptr;
		time_t lt;
		lt =time(NULL);
		ptr=localtime(&lt);
		#if 0
		//debug
		printf("second:%d\n",ptr->tm_sec);
		printf("minute:%d\n",ptr->tm_min);
		printf("hour:%d\n",ptr->tm_hour);
		printf("mday:%d\n",ptr->tm_mday);
		printf("month:%d\n",ptr->tm_mon+1);
		printf("year:%d\n",ptr->tm_year+1900);
		#endif

		g_ts_DhcpGlobalConfig.ipPool[src_port][ipPool_i].curr_time.year		= ptr->tm_year+1900;
		g_ts_DhcpGlobalConfig.ipPool[src_port][ipPool_i].curr_time.mon		= ptr->tm_mon+1;
		g_ts_DhcpGlobalConfig.ipPool[src_port][ipPool_i].curr_time.mday		= ptr->tm_mday;
		g_ts_DhcpGlobalConfig.ipPool[src_port][ipPool_i].curr_time.hour		= ptr->tm_hour;
		g_ts_DhcpGlobalConfig.ipPool[src_port][ipPool_i].curr_time.min		= ptr->tm_min;
		g_ts_DhcpGlobalConfig.ipPool[src_port][ipPool_i].curr_time.sec		= ptr->tm_sec;
		
		}
		
	}
	return TS_DHCP_PKT_OK;
}

/*
	dhcp relay:   收到client的discover报文后,发送arp获取上端网关的MAC 
				  将DMAC修改为relay agent ipaddr的网关MAC地址; 
				  将Smac修改为relay设备的MAC地址
				  修改relay agent ipaddr为relay设备的IPaddr
				  修改srcIP为relay设备的IPaddr
				  修改目的IP为DHCP serverIP
				  time to live default 64
				  hops + 1
				  
*/
TS_DHCP_CODE ts_DhcpV4PktformSwitchRx(bcm_pkt_t *pkt)
{
		int rc = TS_DHCP_PKT_OK;
		u8_t *pkt_data = (u8_t *)pkt->_pkt_data.data; 
		ts_DhcpPacketHandle  Dhcp_pkt;
		//TS_DHCP_STATE Dhcp_relayState;
		//TS_DHCP_STATE Dhcp_snoopingState;
		unsigned char dhcp_msgType;
		unsigned int  tagif;
		//TS_DHCP_OPTION_MSG_TYPE dhcp_opType;
		//TS_OPTION_CODE_EXIST dopCodeis;
		int offset_len = 0;
		int offset_relay_len = 0;
		unsigned int option_offset_len = 0;
		unsigned int	cookieID;
		int ip_offset = 0,ethPro_offset=0;
		
		int pkt_total_len = BCM_PKT_IEEE_LEN(pkt);	
		ts_uint32 src_port = if_sw_to_panel(pkt->src_port);
		ts_uint32 port_dhcpServerState;
		ts_uint32 dir;


		print_debug("pkt->vlan(%d),pkt->inner_vlan(%d),VLAN_ID(%d)",pkt->vlan,pkt->inner_vlan,BCM_PKT_VLAN_ID(pkt));
	#if 0
		printf("\r\n############################################################\r\n");
		#if 0
		printf("\r\nsrc_vport: 0x%x, dst_vport: 0x%x\r\nrx_port: 0x%x, rx_untagged: 0x%x\r\ntx_pbmp: 0x%x, tx_upbmp: 0x%x, tx_l3pbmp: 0x%x\r\npkt_len: %d\r\ndest_port: 0x%x, src_port: 0x%x, src_trunk=0x%x\r\ndst_gport: 0x%x, src_gport: 0x%x\r\ninner_vlan: 0x%x, vlan 0x%x opcode 0x%x\r\n", 
				pkt->src_vport,pkt->dst_vport,
				pkt->rx_port,pkt->rx_untagged,
				pkt->tx_pbmp,pkt->tx_upbmp,pkt->tx_l3pbmp,
				pkt->pkt_len,
				pkt->dest_port,pkt->src_port,pkt->src_trunk,
				pkt->dst_gport,pkt->src_gport,
				pkt->inner_vlan,pkt->vlan,pkt->opcode);
		#endif
		printf("\r\n-------------------------------------------------------------------------\r\n");
		printf("src_port=%d,dst_port=%d,src_gport=0x%x,dst_gport=0x%x,src_vport=0x%x,dst_vport=0x%x,inner_vlan=%d,vlan_id=%d\n",
							if_sw_to_panel(pkt->src_port),if_sw_to_panel(pkt->dest_port),pkt->src_gport,pkt->dst_gport,pkt->src_vport,pkt->dst_vport,pkt->inner_vlan,BCM_PKT_VLAN_ID(pkt));
		printf("\r\n-------------------------------------------------------------------------\r\n");		
		printf("rx_port=0x%x,inner_vlan=%d,vlan=0x%x,opcode=%d,rx_untagged=0x%x,tx_pbmp=0x%x,tx_upbmp=%d\n",
							pkt->rx_port,pkt->inner_vlan,pkt->vlan,pkt->opcode,pkt->rx_untagged,pkt->tx_pbmp,pkt->tx_upbmp);
				

						
		printf("\r\n##############################################pkt_total_len = %d \r\n",pkt_total_len);
		printf("\r\nts_DhcpPktformSwitchRx\r\n");
		ts_dhcp_dump_packet(pkt);
		printf("\r\nts_DhcpPktformSwitchRx... end-->g_dhcpPkrt_logging = %d \r\n",g_dhcpPkrt_logging);
		printf("\r\n#######################################BCM_PKT_IEEE_LEN(pkt) = %d \r\n",BCM_PKT_IEEE_LEN(pkt));
	#endif
		memset(&Dhcp_pkt,0,sizeof(ts_DhcpPacketHandle));

		offset_len = offset_len + sizeof(ts_dhcpPktSrcDstMac);

		//gemvid if ?  //#include <arpa/inet.h> 
		if( pkt_data[offset_len] == 0x92 && pkt_data[1+offset_len] == 0x00 )
		{
			//tagif = 1;		
			//Dhcp_pkt.gemCon->gemId_tpid	= ntohs(Dhcp_pkt.gemCon->gemId_tpid);
			//Dhcp_pkt.gemCon->gemId_val	= ntohs(Dhcp_pkt.gemCon->gemId_val);
			offset_len		= offset_len + sizeof(ts_dhcpPktGemIDTpid);
		}

		/*
			VLAN  : tpid16bit+pri3bit+cif1bit+vid12bits
		*/
		if( pkt_data[offset_len] == 0x81 && pkt_data[1+offset_len] == 0x00 )
		{
			//svlan
			tagif = 1;
			//Dhcp_pkt.s_vlan->svlan_tpid = ntohs(Dhcp_pkt.s_vlan->svlan_tpid);
			//Dhcp_pkt.s_vlan->svlan_Id	= ntohs(Dhcp_pkt.s_vlan->svlan_Id);
		
			offset_len	= offset_len + sizeof(ts_dhcpPktTagSVid);

			if(pkt_data[0] == 0x81 && pkt_data[1] == 0x00 )
			{
				//cvlan
				tagif = 2;
				offset_len	= offset_len + sizeof(ts_dhcpPktTagCVid);
			}
			
		}
		else
		{
			tagif 			= 0;
		}

		/* 
			internet protocol  ipv4 
		*/
		//Dhcp_pkt.etype 			= (ts_dhcpPktETypeNetPro *)(pkt_data+offset_len);
		//Dhcp_pkt.etype->ether_type 			= ntohs(Dhcp_pkt.etype->ether_type);   	
		//Dhcp_pkt.etype->ether_totalLen		= ntohs(Dhcp_pkt.etype->ether_totalLen);
		//Dhcp_pkt.etype->ether_ide = ntohs(Dhcp_pkt.etype->ether_ide);
		//Dhcp_pkt.etype->eth_fragment_offset = ntohs(Dhcp_pkt.etype->eth_fragment_offset);
		//Dhcp_pkt.etype->eth_header_chksum	= ntohs(Dhcp_pkt.etype->eth_header_chksum);
		#if 0
		printf("\r\n## sizeof(ts_dhcpPktETypeNetPro): %d\r\n",sizeof(ts_dhcpPktETypeNetPro));
		printf("## ether_type: 0x%04x \r\n",Dhcp_pkt.etype->ether_type);
		printf("## ether_version: 0x%x \r\n",Dhcp_pkt.etype->ether_version);
		printf("## ether_diserfield: 0x%x \r\n",Dhcp_pkt.etype->ether_diserfield);
		printf("## ether_totalLen: %d \r\n",Dhcp_pkt.etype->ether_totalLen);	
		printf("## ether_ide: 0x%x \r\n",Dhcp_pkt.etype->ether_ide);
		printf("## eth_fragment_offset: 0x%x \r\n",Dhcp_pkt.etype->eth_fragment_offset);
		printf("## eth_timeToLive: %d \r\n",Dhcp_pkt.etype->eth_timeToLive);
		printf("## eth_protocolId: %d \r\n",Dhcp_pkt.etype->eth_protocolId);
		printf("## eth_header_chksum: 0x%x \r\n",Dhcp_pkt.etype->eth_header_chksum);
		printf("## eth_sip_addr: %d.%d.%d.%d \r\n",Dhcp_pkt.etype->eth_sip_addr[0],
				Dhcp_pkt.etype->eth_sip_addr[1],
				Dhcp_pkt.etype->eth_sip_addr[2],
				Dhcp_pkt.etype->eth_sip_addr[3]);

		printf("## eth_sip_addr: %d.%d.%d.%d \r\n",Dhcp_pkt.etype->eth_dip_addr[0],
				Dhcp_pkt.etype->eth_dip_addr[1],
				Dhcp_pkt.etype->eth_dip_addr[2],
				Dhcp_pkt.etype->eth_dip_addr[3]);
		
		//print_code_stream(pkt_data,sizeof(ts_dhcpPktETypeNetPro));
		#endif
		//pkt_data 	= pkt_data + sizeof(ts_dhcpPktETypeNetPro) ;  //22
		offset_len	= offset_len + sizeof(ts_dhcpPktETypeNetPro);
		//ip_offset   = offset_len - 2*TS_IPADDR_OFFSET_LEN;
		ethPro_offset = offset_len;

		/* 
			User Datagram Protocol 
		*/
		//Dhcp_pkt.UproData			= (ts_dhcpPktUserDataPro *)(pkt_data+offset_len);

		//Dhcp_pkt.UproData->uSport 	= ntohs(Dhcp_pkt.UproData->uSport );
		//Dhcp_pkt.UproData->uDport	= ntohs(Dhcp_pkt.UproData->uDport);
		//Dhcp_pkt.UproData->udatalen = ntohs(Dhcp_pkt.UproData->udatalen);
		//Dhcp_pkt.UproData->uchksum	= ntohs(Dhcp_pkt.UproData->uchksum);
		#if 0
		printf("\r\nUU uSport: 0x%04x\r\n",Dhcp_pkt.UproData->uSport);
		printf("\r\nUU uDport: 0x%04x\r\n",Dhcp_pkt.UproData->uDport);
		printf("\r\nUU udatalen: 0x%04(%d)x\r\n",Dhcp_pkt.UproData->udatalen,Dhcp_pkt.UproData->udatalen);
		printf("\r\nUU uchksum: 0x%04x\r\n",Dhcp_pkt.UproData->uchksum);
		printf("\r\nUU sizeof(ts_dhcpPktUserDataPro): %d\r\n",sizeof(ts_dhcpPktUserDataPro));

		printf("\r\nUU User Datagram Protocol \r\n");
		
		print_code_stream(pkt_data+offset_len,sizeof(ts_dhcpPktUserDataPro));
		#endif
		//pkt_data 	= pkt_data + sizeof(ts_dhcpPktUserDataPro);
		offset_len	= offset_len + sizeof(ts_dhcpPktUserDataPro);
		//printf("\r\n");
		//printf("\r\n11111111111\r\n");
		//printf("\r\n22222222222\r\n");
		//printf("\r\n 333333333333 offset_len = %d \r\n",offset_len);
		//Bootstrap Protocol
		Dhcp_pkt.bootp		= (ts_DhcpbootstrapProtocol *)(pkt_data+offset_len);

		//Dhcp_pkt.bootp->transactionID 	= ntohl(Dhcp_pkt.bootp->transactionID);		//random number
		//Dhcp_pkt.bootp->seconds		  	= ntohs(Dhcp_pkt.bootp->seconds);			//second numbers
		//Dhcp_pkt.bootp->flags			= ntohs(Dhcp_pkt.bootp->flags);   	// 0-unicast 1-boardcast

		cookieID = ntohl(Dhcp_pkt.bootp->cookieID);
		//Dhcp_pkt.bootp->cookieID		= ntohl(Dhcp_pkt.bootp->cookieID);	//Magic cookie 63 82 53 63(D H C P)     //tolal len 240
		dhcp_msgType = Dhcp_pkt.bootp->OPtype;
		offset_relay_len = offset_len + sizeof(ts_DhcpbootstrapProtocol) - sizeof(unsigned int) - 128 - 64 - 16 - 4;
		option_offset_len	= offset_len + sizeof(ts_DhcpbootstrapProtocol);
		print_debug("tagif(%d), dir(%d),offset_relay_len(%d),option_offset_len(%d), cookieID(%d)",tagif,dhcp_msgType,offset_relay_len,option_offset_len,cookieID);



		ts_dhcpLocalServerStateGet(src_port,&port_dhcpServerState);		
		print_debug("dir(%d),port_dhcpServerState(%d)",dhcp_msgType,port_dhcpServerState);
		if( port_dhcpServerState == TS_DHCP_STATE_ENABLED )
		{
			rc = ts_dhcpLocalServerHandler(pkt,tagif,option_offset_len);
			if( rc != TS_DHCP_PKT_OK )
			{
				return rc;
			}
			return TS_DHCP_PKT_OK;
		}

		//print_debug("\r\n ########################## NEW PKT RECV ################################# \r\n");

	
		switch(dhcp_msgType)
		{
			case TS_DHCP_PKT_REQUEST:
				//dir = TS_DHCP_PKT_REQUEST;
			case TS_DHCP_PKT_REPALY:
				//dir = TS_DHCP_PKT_REPALY;
				//printf("TS_DHCP_PKT_REQUEST\r\n");
				rc = ts_DhcpPktHandler(pkt,offset_relay_len,option_offset_len,ethPro_offset,tagif,dhcp_msgType);
				break;
			#if 0
			case TS_DHCP_PKT_REPALY:
				printf("TS_DHCP_PKT_REPALY\r\n");
				ts_DhcpReplyHandler(pkt,offset_relay_len,option_offset_len,ip_offset,tagif);
			//ts_DhcpPktReplyHandler( pkt,  offset_relay_len,  option_offset_len, ip_offset, unsigned int tagif)
				break;
			#endif
			default:
				return 0;   //TS_DHCP_MSGTYPE_ERR;
		}



	//printf("\r\n ******************************************************  \r\n");
		
//debug
#if 0	
	
		printf("\r\nBOOTP %-15s: %d \r\n","OPtype",Dhcp_pkt.bootp->OPtype);
   /* 经过Relay处理后,+1 */
		printf("\r\nBOOTP %-15s: %d \r\n","HWtype",Dhcp_pkt.bootp->HWtype);
		printf("\r\nBOOTP %-15s: %d \r\n","HWlength",Dhcp_pkt.bootp->HWlength);
		printf("\r\nBOOTP %-15s: %d \r\n","hops",Dhcp_pkt.bootp->hops);	
		printf("\r\nBOOTP %-15s: 0x%08x \r\n","transactionID",Dhcp_pkt.bootp->transactionID);
		printf("\r\nBOOTP %-15s: 0x%04x \r\n","",Dhcp_pkt.bootp->seconds);
		printf("\r\nBOOTP %-15s: 0x%04x \r\n","",Dhcp_pkt.bootp->flags);		
		printf("\r\nBOOTP %-15s: %d.%d.%d.%d \r\n","ci_addr",Dhcp_pkt.bootp->ci_addr[0],Dhcp_pkt.bootp->ci_addr[1],Dhcp_pkt.bootp->ci_addr[2],Dhcp_pkt.bootp->ci_addr[3]);
		printf("\r\nBOOTP %-15s: %d.%d.%d.%d \r\n","yi_addr",Dhcp_pkt.bootp->yi_addr[0],Dhcp_pkt.bootp->yi_addr[1],Dhcp_pkt.bootp->yi_addr[2],Dhcp_pkt.bootp->yi_addr[3]);
		printf("\r\nBOOTP %-15s: %d.%d.%d.%d \r\n","ser_addr",Dhcp_pkt.bootp->ser_addr[0],Dhcp_pkt.bootp->ser_addr[1],Dhcp_pkt.bootp->ser_addr[2],Dhcp_pkt.bootp->ser_addr[3]);
		printf("\r\nBOOTP %-15s: %d.%d.%d.%d \r\n","gi_addr",Dhcp_pkt.bootp->gi_addr[0],Dhcp_pkt.bootp->gi_addr[1],Dhcp_pkt.bootp->gi_addr[2],Dhcp_pkt.bootp->gi_addr[3]);
		printf("\r\nBOOTP %-15s: %02x.%02x.%02x.%02x \r\n","gi_addr",Dhcp_pkt.bootp->ch_addr[0],Dhcp_pkt.bootp->ch_addr[1],Dhcp_pkt.bootp->ch_addr[2],
															Dhcp_pkt.bootp->ch_addr[3],Dhcp_pkt.bootp->ch_addr[4],Dhcp_pkt.bootp->ch_addr[5]);
		
		printf("\r\nBOOTP %-15s: 0x%08x \r\n","cookieID",Dhcp_pkt.bootp->cookieID);
		printf("\r\nBOOTP %-15s: %d \r\n","sizeof",sizeof(ts_DhcpbootstrapProtocol));

		printf("\r\n ###### Bootstrap Protocol  ###### \r\n");
		print_code_stream(pkt_data,sizeof(ts_DhcpbootstrapProtocol));
		printf("\r\n ###### Bootstrap Protocol  end ###### \r\n");
#endif 
		if( cookieID != TS_DHCP_BOOTP_COOKIE_VAL )
		{
			print_debug("No Dhcp Package! \r\n");
			return 0;
		}
		else
		{
			
		}
		//pkt_data = pkt_data + sizeof(ts_DhcpbootstrapProtocol);
		
		offset_len	= offset_len + sizeof(ts_DhcpbootstrapProtocol);
		//printf("\r\n 666666 offset_len = %d \r\n",offset_len);
		//printf("\r\n ******************************************************  \r\n");
#if 0		
		printf("\r\noffset_len = %d !!!###$$%%#@^%$^@$^@$%EDF\r\n",offset_len);
		int option_len = 0,done_i = 1,data_i = 0;   //max 308?
		u8_t *temp_option = NULL;
		#ifdef XGE_SUPPORT
		//printf("\r\n ###### SYS_SW_XGE_PORT_MAX:%d  ###### \r\n",SYS_SW_XGE_PORT_MAX);
		//printf("\r\n ###### SYS_SW_GE_PORT_MAX: %d  ###### \r\n",SYS_SW_GE_PORT_MAX);
		//printf("\r\n ###### SYS_PON_PORT_MAX:	%d  ###### \r\n",SYS_PON_PORT_MAX);
		#endif
		//option
		//printf("\r\n ###### option parse  ###### \r\n");
		char ser_ipaddr[20] = {0};
		char ser_mac[6] = {0};
		int receive_is;
		printf("\r\ndebug==> ifname = %s \r\n",ifname);
		//ser_ipaddr[0] = 0xc0;
		//ser_ipaddr[1] = 0xa8;
		//ser_ipaddr[2] = 0x00;
		//ser_ipaddr[3] = 0x01;
		//send arp
		
		//check option code exsit ? 
		//ts_checkDhcpOptionOrExist(TS_DHCP_OPTION60_CODE,pkt_data,&dopCodeis);
		//printf("\r\n ==> dopCodeis: %d \r\n",dopCodeis);
		//printf("\r\ndebug==> ser_mac = %02x:%02x:%02x:%02x:%02x:%02x \r\n",ser_mac[0],ser_mac[1],ser_mac[2],ser_mac[3],ser_mac[4],ser_mac[5]);
		
		//ts_DhcpOptionAction();
		while(done_i)
		{
			switch(pkt_data[offset_len]) 
			{
				case TS_DHCP_OPTION53_CODE:    //option53: DHCP MESSAGE TYPE
					
					switch(pkt_data[2+offset_len])
					{
						case TS_DHCP_MESSAGE_TYPE_DISCOVER: //1 client --> server

							
							break;
						case TS_DHCP_MESSAGE_TYPE_OFFER:  //2   server --> client

							break;
						case TS_DHCP_MESSAGE_TYPE_REQUEST:	//3 client --> server

							break;
						case TS_DHCP_MESSAGE_TYPE_DECLINE:	//4 client --> server

							break;
						case TS_DHCP_MESSAGE_TYPE_ACK:	//5  server --> client
							
							break;
						case TS_DHCP_MESSAGE_TYPE_NAK: 	//6 server --> client

							break;
						case TS_DHCP_MESSAGE_TYPE_RELEASE: //7 client --> server

							break;

						case TS_DHCP_MESSAGE_TYPE_INFORM: //8  client --> server

							break;
							
					}
					printf("\r\n%-20s: %d\r\n","Option code",pkt_data[offset_len]);
					printf("\r\n%-20s: %d\r\n","Option length",pkt_data[1+offset_len]);
					printf("\r\n%-20s: ","Option data");
					for(data_i=0;data_i<pkt_data[1+offset_len];data_i++)
					{
						printf(" %02x",pkt_data[2+data_i+offset_len]);
					}
					printf("\r\n");
					offset_len = offset_len +  pkt_data[1+offset_len]+2;
					//pkt_data = pkt_data + pkt_data[1] + 2;
					option_len = option_len + pkt_data[1+offset_len] + 2;
					
					break;
				case TS_DHCP_OPTION255_END:   
					// option255 0xff
					//printf("\r\n TS_DHCP_OPTION255_END==> option_len = %d \r\n",option_len);
					printf("\r\n%-20s: %02x\r\n","Option code",pkt_data[offset_len]);
					//pkt_data = pkt_data + 1;
					offset_len = offset_len + 1;
					option_len = option_len + 1;

					done_i = 0;
					break;
				case TS_DHCP_PKT_PADDING:     
					 // 00 00 00 ...
					printf("\r\n 11TS_DHCP_PKT_PADDING==> option_len = %d \r\n",option_len);
					 //pkt_data = pkt_data + 1;
					//option_len = option_len + 1;
					printf("\r\n 22TS_DHCP_PKT_PADDING==> option_len = %d \r\n",option_len);
					break;
				default:
					printf("\r\n%-20s: %d\r\n","Option code",pkt_data[0]);
					printf("\r\n%-20s: %d\r\n","Option length",pkt_data[1]);
					printf("\r\n%-20s: ","Option data");
					for(data_i=0;data_i<pkt_data[1+offset_len];data_i++)
					{
						printf(" %02x",pkt_data[2+data_i+offset_len]);
					}
					printf("\r\n");
					// pkt_data = pkt_data + pkt_data[1] + 2;
					offset_len = offset_len + pkt_data[1+offset_len] + 2;
					
					option_len = option_len + pkt_data[1+offset_len] + 2;
					break;
					
		   }

		}
		//int padding_i = 0;
		printf("\r\n ###### option parse end --> option_len = %d ###### \r\n",option_len);
		#if 0
		while(pkt_data != '\0')
		{
			printf("\r\n pkt 0x%x\r\n",pkt_data[0]);
			pkt_data = pkt_data + 1;
			padding_i++;


			if(padding_i == 32)
				break;
		}
		printf("\r\n ###### padding_i = %d ###### \r\n",padding_i);
		#endif
		ts_dhcp_dump_packet(pkt);
		printf("\r\n ################################## \r\n");
		//	printf("",pkt_data[0],)
		//print_code_stream(pkt_data,sizeof(ts_dhcpPktUserDataPro));
#endif

		return TS_DHCP_PKT_OK;
}


TS_DHCP_CODE ts_DhcpV6PktformSwitchRx(bcm_pkt_t *pkt)
{
	int info_exist = 0;
	int i = 0;

	
	return 0;
}

#if 0
#define TS_ARP_MAX_RECORD_NUMBER 1024
extern ts_Arpinformation g_tmp_arp_request_info_record[TS_ALL_PORT_MAX_NUMBER+1][TS_ARP_MAX_RECORD_NUMBER] = {0};
int g_tmp_arp_request_record_num = 0;

TS_DHCP_CODE ts_ArpInfoGet(ts_uint8 *dip,ts_uint8 *smac,ts_Arpinformation *arp_info)
{
	int num_i = 0,port_i=0;
	int exist = 0；
	for(port_i=1;port_i<=TS_ALL_PORT_MAX_NUMBER;port_i++)
	{
		for(num_i=0;num_i<TS_ARP_MAX_RECORD_NUMBER;i++)
		{
			if(g_tmp_arp_request_info_record[port_i][num_i].transmitIp[0] == dip[0] && \
				g_tmp_arp_request_info_record[port_i][num_i].transmitIp[1] == dip[1] && \
				g_tmp_arp_request_info_record[port_i][num_i].transmitIp[2] == dip[2] && \
				g_tmp_arp_request_info_record[port_i][num_i].transmitIp[3] == dip[3] )
			{
				/*
					必须记录端的目的MAC地址和本端源MAC地址一致; 
					记录信息必须是arp交互完成
					单一方向的记录都会出现找不到的标志
				*/
				if( g_tmp_arp_request_info_record[port_i][num_i].target_mac[0] == smac[0] && \
					g_tmp_arp_request_info_record[port_i][num_i].target_mac[1] == smac[1] && \
					g_tmp_arp_request_info_record[port_i][num_i].target_mac[2] == smac[2] && \ 
					g_tmp_arp_request_info_record[port_i][num_i].target_mac[3] == smac[3] && \
					g_tmp_arp_request_info_record[port_i][num_i].target_mac[4] == smac[4] && \
					g_tmp_arp_request_info_record[port_i][num_i].target_mac[5] == smac[5] )
				{
					memcpy(&g_tmp_arp_request_info_record[port_i][num_i],arp_info,sizeof(ts_Arpinformation));
					exist = 1;
					break;
				}
			}
			
		}

		if(exist) break;
	
	}
	print_debug("exist(%d), dip(%d.%d.%d.%d),smac(%02x:%02x:%02x:%02x:%02x:%02x) ",exist,dip[0],dip[1],dip[2],dip[3], \
			smac[0],smac[1],smac[2],smac[3],smac[4],smac[5]);
	return 0;
}


TS_DHCP_CODE ts_uplinkFindArpRequestInfo(ts_uint32 srcPort,ts_uint32 *info_exist,ts_uint8 *dip,ts_uint8 *smac)
{
	int num_i = 0,port_i=0;
	
	if( srcPort>SYS_PON_PORT_MAX)
	{
		//UPLINK PORT
		for(port_i=1;port_i<=TS_ALL_PORT_MAX_NUMBER;port_i++)
		{
			for(num_i=0;num_i<TS_ARP_MAX_RECORD_NUMBER;i++)
			{
				if(g_tmp_arp_request_info_record[port_i][num_i].transmitIp[0] == dip[0] && \
					g_tmp_arp_request_info_record[port_i][num_i].transmitIp[1] == dip[1] && \
					g_tmp_arp_request_info_record[port_i][num_i].transmitIp[2] == dip[2] && \
					g_tmp_arp_request_info_record[port_i][num_i].transmitIp[3] == dip[3] )
				{
					/*
						必须记录端的目的MAC地址和本端源MAC地址一致; 
						记录信息必须是arp交互完成
						单一方向的记录都会出现找不到的标志
					*/
					if( g_tmp_arp_request_info_record[port_i][num_i].target_mac[0] == smac[0] && \
						g_tmp_arp_request_info_record[port_i][num_i].target_mac[1] == smac[1] && \
						g_tmp_arp_request_info_record[port_i][num_i].target_mac[2] == smac[2] && \ 
						g_tmp_arp_request_info_record[port_i][num_i].target_mac[3] == smac[3] && \
						g_tmp_arp_request_info_record[port_i][num_i].target_mac[4] == smac[4] && \
						g_tmp_arp_request_info_record[port_i][num_i].target_mac[5] == smac[5] )
					{
					*info_exist = 1;
					break;
					}
				}
				
			}
			
			if(*info_exist)
			{
				break;
			}
			else
			{
				*info_exist = 0;
			}
		}
	}
	
	print_debug("srcPort(%d), dip(%d.%d.%d.%d), smac(%02x:%02x:%02x:%02x:%02x:%02x) *info_exist(%d)",srcPort,dip[0],dip[1],dip[2],dip[3], \
			smac[0],smac[1],smac[2],smac[3],smac[4],smac[5],*info_exist);
	return 0;
}

TS_DHCP_CODE ts_RecordArpReplyInfo(ts_uint32 srcPort,ts_ArpHeader *arpdata,ts_uint32 *dPort, ts_uint16 *gemVid, ts_uint16 *sVid, ts_uint16 *cVid))
{
	int replyinfo_exist = 0;
	int num_i = 0,port_i=0;
	for(port_i=1;port_i<=TS_ALL_PORT_MAX_NUMBER;port_i++)
	{
		for(num_i=0;num_i<TS_ARP_MAX_RECORD_NUMBER;i++)
		{
			if(g_tmp_arp_request_info_record[port_i][num_i].transmit_mac[0] == arpdata->target_mac[0] &&
				g_tmp_arp_request_info_record[port_i][num_i].transmit_mac[1] == arpdata->target_mac[1] &&
				g_tmp_arp_request_info_record[port_i][num_i].transmit_mac[2] == arpdata->target_mac[2] &&
				g_tmp_arp_request_info_record[port_i][num_i].transmit_mac[3] == arpdata->target_mac[3] &&
				g_tmp_arp_request_info_record[port_i][num_i].transmit_mac[4] == arpdata->target_mac[4] &&
				g_tmp_arp_request_info_record[port_i][num_i].transmit_mac[5] == arpdata->target_mac[5])
			{
				if(g_tmp_arp_request_info_record[port_i][num_i].transmitIp[0] == arpdata->target_ip[0] &&
					g_tmp_arp_request_info_record[port_i][num_i].transmitIp[1] == arpdata->target_ip[1] &&
					g_tmp_arp_request_info_record[port_i][num_i].transmitIp[2] == arpdata->target_ip[2] &&
					g_tmp_arp_request_info_record[port_i][num_i].transmitIp[3] == arpdata->target_ip[3])
				{
					g_tmp_arp_request_info_record[port_i][num_i].target_port = srcPort;	
					//ts_IPaddressTranslate(arpdata->trans_ip,g_tmp_arp_request_info_record[port_i][num_i].transmitIp);
					ts_MacaddressTranslate(arpdata->trans_mac, g_tmp_arp_request_info_record[port_i][num_i].target_mac);
					*dPort = g_tmp_arp_request_info_record[port_i][num_i].transmit_port;
					//*gemVid = 
					*sVid = g_tmp_arp_request_info_record[port_i][num_i].svid;
					*cVid = g_tmp_arp_request_info_record[port_i][num_i].cvid;
					replyinfo_exist = 1;
					break;
				}
			}
		}
		
		if(replyinfo_exist)
		{	
			break;
		}
	}
	
	print_debug("replyinfo_exist(%d), srcPort(%d), *dPort(%d)",replyinfo_exist,srcPort,*dPort);
	if( !replyinfo_exist)
		return TS_ARP_PKT_NO_REQUEST_RECORD;


	return TS_DHCP_PKT_OK;
}


TS_DHCP_CODE ts_RecordArpRequestInfo(ts_uint32 srcPort,ts_ArpHeader *arpdata,ts_uint16 gemVid, ts_uint16 sVid, ts_uint16 cVid)
{
	int info_exist = 0;
	int i = 0;

	if(g_tmp_arp_request_record_num>=TS_ARP_MAX_RECORD_NUMBER)
		g_tmp_arp_request_record_num = 0;
	
	for(i=0;i<TS_ARP_MAX_RECORD_NUMBER;i++)
	{
		if(g_tmp_arp_request_info_record[srcPort][i].transmit_mac[0] == arpdata->trans_mac[0] &&
			g_tmp_arp_request_info_record[srcPort][i].transmit_mac[1] == arpdata->trans_mac[1] &&
			g_tmp_arp_request_info_record[srcPort][i].transmit_mac[2] == arpdata->trans_mac[2] &&
			g_tmp_arp_request_info_record[srcPort][i].transmit_mac[3] == arpdata->trans_mac[3] &&
			g_tmp_arp_request_info_record[srcPort][i].transmit_mac[4] == arpdata->trans_mac[4] &&
			g_tmp_arp_request_info_record[srcPort][i].transmit_mac[5] == arpdata->trans_mac[5])
		{
			g_tmp_arp_request_info_record[srcPort][i].gemVid = gemVid;
			g_tmp_arp_request_info_record[srcPort][i].svid   = sVid;
			g_tmp_arp_request_info_record[srcPort][i].cvid   = cVid;
			g_tmp_arp_request_info_record[srcPort][i].transmit_port = srcPort;	
			ts_IPaddressTranslate(arpdata->trans_ip,g_tmp_arp_request_info_record[srcPort][i].transmitIp);
			ts_IPaddressTranslate(arpdata->target_ip,g_tmp_arp_request_info_record[srcPort][i].targetIp);
			ts_MacaddressTranslate(arpdata->trans_mac, g_tmp_arp_request_info_record[srcPort][i].transmit_mac);
			info_exist = 1;
			break;
		}
	}
	if( !(info_exist) )
	{
		g_tmp_arp_request_info_record[srcPort][g_tmp_arp_request_record_num].transmit_port = srcPort;	
		ts_IPaddressTranslate(arpdata->trans_ip,g_tmp_arp_request_info_record[srcPort][g_tmp_arp_request_record_num].clientIp);
		ts_IPaddressTranslate(arpdata->target_ip,g_tmp_arp_request_info_record[srcPort][g_tmp_arp_request_record_num].serverIp);
		ts_MacaddressTranslate(arpdata->trans_mac, g_tmp_arp_request_info_record[srcPort][g_tmp_arp_request_record_num].transmit_mac);
		g_tmp_arp_request_record_num++;
	}

	print_debug("srcPort(%d),info_exist(%d),arpRcdNum(%d)",srcPort,info_exist,g_tmp_arp_request_record_num);
	return TS_DHCP_PKT_OK;
}

TS_DHCP_CODE ts_SendArpPKTdata(bcm_pkt_t *pkt,ts_uint32 Dport,ts_uint16 gemvid,ts_uint16 svid,ts_uint16 cvid, ts_uint16 opCode)
{
	ts_uint32 rc = TS_DHCP_PKT_OK;
	ts_uint32 tagif = 0;
	char *sh_cmd[2300]={0};
	//char prt_str[64]={0};
	u8_t tx_data[1600] = {0};
	int  tx_data_len = 0;
	int pkt_total_len = BCM_PKT_IEEE_LEN(pkt);
	u8_t *pkt_data = (u8_t *)pkt->_pkt_data.data; 
	ts_uint32 src_port = if_sw_to_panel(pkt->src_port);
	ts_uint32 addgem_flags = 0;
	ts_uint32 tagPm=0,untagPm=0,tmpUntag=0,tmptag=0;
	ts_uint32 rc_re = TS_DHCP_PKT_OK;
	ts_uint32 data_i = 0;
	
	print_debug("src_port(%d), gemvid(%d), cvid(%d), opCode(%d),pkt_total_len(%d)",src_port,gemvid,cvid,opCode,pkt_total_len);
	//fill data
	if( src_port > SYS_PON_PORT_MAX )
	{
		
	}
	else
	{
		
	}
	
	rc_re = ts_debugfindportpmbyvid(svid, &tagPm, &untagPm);
	print_debug("svid(%d), tagPm(0x%x), untagPm(0x%x)-->(%x), Dport(0x%x), rc_re(%d)",svid,tagPm,untagPm,(tagPm&untagPm),Dport,rc_re);
	if( rc_re != TS_DHCP_PKT_OK )
	{
		print_debug("Not found or not present(rc_re(%d), Failed to send message.",rc_re);
		return TS_DHCP_PKT_OK;
	}

	tmptag	 = tagPm&(~untagPm);
	tmpUntag = (tagPm&untagPm);
	print_debug("tmptag(0x%x), tmpUntag(0x%x)",tmptag,tmpUntag);
	if(tmptag)
	{
		if(Dport&tmptag)
		{
			//send tag pkt
			sprintf(sh_cmd, "tx 1 TXUnit=0 PortBitMap=0x%x UntagBitMap=0x%x DATA=%s"
							, Dport, Dport,tx_data);
		}
	}

	if(tmpUntag)
	{
		if(Dport&tmpUntag)
		{
			//send untag pkt
			sprintf(sh_cmd, "tx 1 TXUnit=0 PortBitMap=0x%x UntagBitMap=%s DATA=%s"
							, Dport, "none",tx_data);
		}
	}
	return TS_DHCP_PKT_OK;
}

TS_DHCP_CODE ts_ArpPktformSwitchRx(bcm_pkt_t *pkt)
{
	u8_t *pkt_data = (u8_t *)pkt->_pkt_data.data; 
	ts_uint32 data_offset =0;
	ts_uint16 gemvid = 0,svid=0,cvid=0;
	ts_ArpPktdata arpData;
	ts_uint32 src_port = if_sw_to_panel(pkt->src_port);
	ts_uint32 dstPort;
	ts_uint32 rc = TS_DHCP_PKT_OK;
	ts_uint16 ArpopCode;
	ts_uint8 sipaddr[4] = {0};
	ts_uint8 dipaddr[4] = {0};
	ts_uint8 sMac[6] = {0};
	ts_uint8 dMac = {0};
	ts_uint32 is_exist = 0;
	ts_Arpinformation  arp_info;
	
	memset(&arpData,0,sizeof(ts_ArpPktdata));
	memset(&arp_info,0,sizeof(ts_Arpinformation));
	//dmac & smac
	data_offset = data_offset + sizeof(ts_dhcpPktSrcDstMac);

	//gemdata
	if( pkt_data[data_offset] == 0x92 && pkt_data[data_offset+1] == 0x00)
	{
		gemvid =  pkt_data[data_offset+2]<<8;
		gemvid += pkt_data[data_offset+3];
		print_debug("gemvid(%d)",gemvid);
		data_offset = data_offset + sizeof(ts_dhcpPktGemIDTpid);
	}

	//svid & cvid
	if(pkt_data[data_offset] == 0x81 && pkt_data[data_offset+1] == 0x00)
	{
		svid =  pkt_data[data_offset+2]<<8;
		svid += pkt_data[data_offset+3];
		print_debug("svid(%d)",svid);
		data_offset = data_offset + sizeof(ts_dhcpPktTagSVid);
		if(pkt_data[data_offset] == 0x81 && pkt_data[data_offset+1] == 0x00)
		{
			cvid =  pkt_data[data_offset+2]<<8;
			cvid += pkt_data[data_offset+3];
			print_debug("cvid(%d)",cvid);
			data_offset = data_offset + sizeof(ts_dhcpPktTagCVid);
		}
	}
	//ARPHEADER
	arpData.arpData = (ts_ArpHeader *)(pkt_data+data_offset);
	print_debug("etherType(%04x)",ntohs(arpData.arpData->etherType));
	print_debug("hwtype(%04x)",ntohs(arpData.arpData->hwtype));
	print_debug("protype(%04x)",ntohs(arpData.arpData->protype));
	print_debug("hwsize(%02x)",arpData.arpData->hwsize);
	print_debug("prosize(%02x)",arpData.arpData->prosize);
	print_debug("opcode(%04x)",ntohs(arpData.arpData->opcode));
	print_debug("trans_mac(%02x:%02x:%02x:%02x:%02x:%02x)",arpData.arpData->trans_mac[0],arpData.arpData->trans_mac[1],\
		arpData.arpData->trans_mac[2],arpData.arpData->trans_mac[3],\
		arpData.arpData->trans_mac[4],arpData.arpData->trans_mac[5]);
	print_debug("trans_ip(%d.%d.%d.%d)",arpData.arpData->trans_ip[0],arpData.arpData->trans_ip[1],\
		arpData.arpData->trans_ip[2],arpData.arpData->trans_ip[3]]);

		ts_IPaddressTranslate(arpData.arpData->trans_ip, sipaddr);
		ts_MacaddressTranslate(arpData.arpData->trans_mac, sMac);
			
	print_debug("target_mac(%02x:%02x:%02x:%02x:%02x:%02x)",arpData.arpData->target_mac[0],arpData.arpData->target_mac[1],\
		arpData.arpData->target_mac[2],arpData.arpData->target_mac[3],\
		arpData.arpData->target_mac[4],arpData.arpData->target_mac[5]);
	print_debug("target_ip(%d.%d.%d.%d)",arpData.arpData->target_ip[0],arpData.arpData->target_ip[1],\
		arpData.arpData->target_ip[2],arpData.arpData->target_ip[3]]);
	
	ts_IPaddressTranslate(arpData.arpData->target_ip, dipaddr);
	ts_MacaddressTranslate(arpData.arpData->target_mac, dMac);
	
	ArpopCode = ntohs(arpData.arpData->opcode);
	switch(ArpopCode)
	{
		case TS_ARP_PKT_REQUEST:

			if(src_port > SYS_PON_PORT_MAX)
			{	
				/*
					1. 首先查找是否有对端记录存在, 通过本端目的IP地址，寻找记录中的目的地址，且必要条件是记录端先发起ARP
					
					2. 如果信息不存在,上联口之间进行转发 
			     */
			     ts_uplinkFindArpRequestInfo(src_port, &is_exist, dipaddr,sMac);
			}

			if(is_exist)
			{	
				printf("debug==>src_port(%d),is_exist(%d) \r\n",src_port,is_exist );
				ts_ArpInfoGet(dipaddr, &arp_info);
				printf("debug==>target_port(%d) \r\n",arp_info.target_port );
				printf("debug==>targetIp(%d.%d.%d.%d) \r\n",arp_info.targetIp[0],arp_info.targetIp[1],arp_info.targetIp[2],arp_info.targetIp[3] );
				printf("debug==>target_mac(%02x:%02x:%02x:%02x:%02x:%02x) \r\n",arp_info.target_mac[0],arp_info.target_mac[1],arp_info.target_mac[2],arp_info.target_mac[3],arp_info.target_mac[4],arp_info.target_mac[5] );
				printf("debug==>transmit_port(%d) \r\n",arp_info.transmit_port );
				printf("debug==>transmitIp(%d.%d.%d.%d)",arp_info.transmitIp );
				printf("debug==>transmit_mac(%02x:%02x:%02x:%02x:%02x:%02x) \r\n",arp_info.transmit_mac[0],arp_info.transmit_mac[1],arp_info.transmit_mac[2],arp_info.transmit_mac[3],arp_info.transmit_mac[4],arp_info.transmit_mac[5] );

				printf("debug==>gemVid(%d) \r\n",arp_info.gemVid);
				printf("debug==>svid(%d) \r\n",arp_info.svid );
				printf("debug==>cvid(%d) \r\n",arp_info.cvid );
				dstPort = arp_info.transmit_port;
				ts_RecordArpRequestInfo(src_port,arpData.arpData,gemvid,svid,cvid);
			}
			else
			{
				ts_RecordArpRequestInfo(src_port,arpData.arpData,gemvid,svid,cvid);
				dstPort =  if_panel_to_sw(src_port);
				#if defined(TSCH_TS8008) || defined(TSCH_TS8004)
				dstPort = (~(0x1<<dstPort))&0xbe00000;  
				#endif 
			}
			
			
			//dstPort = (~(0x1<<dstPort))&0xbe001fe;  
			//if( src_port>SYS_PON_PORT_MAX)
			//{
				//gemvid = 4093;
			//}
			/*
			bug 无法发往PON, 不知道对应的gemvid，通用为4093, 也不能为4093，会出现arp泛洪,所以如是上联口的arprequest，只发送上联口之间
			二是如果能find到对应数据，就可以直接转发
			*/
			
			
			rc = ts_SendArpPKTdata(pkt, dstPort,gemvid,svid,cvid,ArpopCode);
			break;
		case TS_ARP_PKT_REPLY:
			rc = ts_RecordArpReplyInfo(src_port,arpData.arpData,&dstPort,&gemvid,&svid,&cvid);
			if(rc != TS_DHCP_PKT_OK)
			{
				print_debug("No arp request record. rc(%d)",rc);
				return TS_DHCP_PKT_OK;
			}
			dstPort =  if_panel_to_sw(dstPort);
			break;
	}
	print_debug("opcode(%d),dstPort(0x%x)",ArpopCode,dstPort);
	rc = ts_SendArpPKTdata(pkt, dstPort,gemvid,svid,cvid,ArpopCode);
	if( rc != TS_DHCP_PKT_OK)
	{
		print_debug("ts_SendArpPKTdata Faild. rc(%d)",rc);
	}
	return TS_DHCP_PKT_OK;
}

#endif



TS_DHCP_CODE ts_dmacArpPktformSwRx(ts_uint8 *pkt_data)
{
	ts_uint8 srcMac[6] = {0};
	
	//record source Macaddr
	ts_MacaddressTranslate(pkt_data+6, srcMac);
	print_debug("srcMac(%02x:%02x:%02x:%02x:%02x:%02x) ",srcMac[0],srcMac[1],srcMac[2],srcMac[3],srcMac[4],srcMac[5]);
	
	ts_recvArpReplyPktSet(srcMac);
	
	return TS_DHCP_PKT_OK;
}






