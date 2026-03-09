/*
* FileName:         mld_proxy.c
* 
* Description:      This software is licensed for use according to the terms 
*                   set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
* 
* Author:           Vincent.Zhu,  Date: 20190808
* 
*/

#include "mld.h"
#include <arpa/inet.h>
#include <mld_conf.h>
#include <time_stamp.h>
#include <err.h>
#include <log.h>
#include <switch.h>

extern mld2_grec_types[];

//in6_addr ts_mld_local_ip6_addr;


int ts_mld_proxy_send_packet(mld_interface_s *mld_if
, unsigned char *data
, int data_len
, int direction //1:up, send to ge ;  0: down, send to pon
, unsigned short specific_port // NOT MLD_PACKET_NOT_SPECIFICED_PORT: send to the specific port
)
{	
    int index;
	uint8 *p_data = NULL;
    unsigned short port = 0; 
    int send_data_len = 0;
    uint8 send_data[MAX_MLD_DATA_SIZE] = {0};
	int phy_port;
    uint8 del_tag = 0;

	if(NULL == mld_if || NULL == data)
		return;		

	mld_mvlan_conf_s * mld_conf = mld_mvlan_conf_lookup_by_vlan(mld_if->vlan);
	if(NULL == mld_conf)
	{	
		print_err("mld_conf [vlan = %d] not exist!\r\n", mld_if->vlan);
		return;
	}    
    
	/**/
	if(data_len > MAX_MLD_DATA_SIZE)
	{	
		print_err("mld buf size is larger than %d",MAX_MLD_DATA_SIZE);
		return FALSE;
	}

	/*construct data str*/
	p_data = data;
    send_data_len = data_len;

    /*if this packet is send to ge/xge, strip vlan 0x9200*/
    if(MLD_PACKET_DIRECTION_UP == direction)
    {
       ts_mld_pkt_del_gem(p_data, &send_data_len);
       //send_data_len = ts_mld_pkt_del_vlan(p_data, send_data_len);
       memcpy(send_data, p_data, send_data_len);
    }
    else
    {
        ts_mld_pkt_del_vlan(p_data, &send_data_len);
        ts_mld_pkt_add_gem(p_data, &send_data_len, send_data);
    }

	/*fill with 0x00 to at least 64 bytes*/
	if(send_data_len < 64)
	{
        memset(send_data + send_data_len, 0, 64 - send_data_len);
		send_data_len = 64;
	}
    
	MLD_DEBUG("port_flag = 0x%x, specific port = %d", mld_conf->port_flag, specific_port);
	/*parse which port to send*/
	for(port = MLD_PON_MIN; port <= MLD_XGE_LOGIC_MAX; port++)
	{
		if(MLD_PACKET_NOT_SPECIFICED_PORT  != specific_port 
			&& specific_port != port)//
		{
			continue;
		}		
	
		if( (MLD_PACKET_DIRECTION_UP == direction && port < MLD_GE_LOGIC_MIN)
			|| (MLD_PACKET_DIRECTION_UP != direction  && port > MLD_PON_MAX))
		{
			continue;
		}
			
		//check port status
		if( !ts_mld_get_port_status(mld_conf->port_flag, port) )// this port is not ready
		{
			continue;
		}    
        
		if(MLD_PACKET_DIRECTION_UP == direction)//send to ge/xge
		{
			/*check port vlan configuration*/
			if(!ts_mld_port_is_vlan_member(port, mld_if->vlan))
			{
				MLD_DEBUG("Port[%d] is not configured in the vlan[%d].",port, mld_if->vlan);
				continue;
			}

			/*add untag port to UntagBitMap_str, delimited with ","*/
            del_tag = 0;
            if(ts_mld_port_is_vlan_untag(port, mld_if->vlan))
            {
                del_tag = 1;
            }
		}

        //ts_mld_dump_packet(LOG_DEBUG, send_data, send_data_len);
        
        phy_port = if_panel_to_sw(port);
        ts_mld_sw_core_tx_api(phy_port, send_data, send_data_len , mld_if->vlan, 0, del_tag);

	}

	return 0;
}

/*Support MLDV1 and MLDV2*/
void ts_mld_proxy_send_query(mld_interface_s *mld_if
, struct in6_addr *mca
, unsigned int specific_port 
, bool suppression) 
{
	mld_mvlan_conf_s *mld_conf;
	struct ether_header *ether;
	ts_mld_vlan_header  *vlan_hd;
	int vlan_number;
	unsigned char data_buf[MAX_MLD_DATA_SIZE] = {0};
	unsigned char *pbuf;
	int buf_len = 0;
	int ip6_len;
	
	struct mld_query_packet {
		struct ip6_hdr ip6;
		struct ip6_hbh hbh;
		struct {
			uint8_t type;
			uint8_t length;
			uint16_t value;
			uint8_t optpad[2];
		} routeralert;

	} *packet;

	/*mld v1*/
	struct mld1 *mld1q;	

	/*mld v2*/
	struct mld2_query *mld2q;
	struct in6_addr *src;

	if(NULL == mld_if)
		return;		
	
	mld_conf = mld_mvlan_conf_lookup_by_vlan(mld_if->vlan);
	if(NULL == mld_conf)
	{
		print_err("mld configuration [vlan = %d] not exists!", mld_if->vlan);
		return;
	}

	pbuf = data_buf;
	
	/*mac*/
	ether = (struct ether_header *)pbuf;
	memcpy(ether->ether_shost, mld_mvlan_proxy_mac_get(), MAC_ADDR_SIZE);	
	if(0 == mld_if->vlan_num){
		ether->ether_type = htons(0x86dd);//IPV6
	}else if(mld_if->flag_gem){
		ether->ether_type = htons(0x9200);//GEM
	}else{
		ether->ether_type = htons(0x8100);//VLAN
	}	
	pbuf += sizeof(struct ether_header);
	buf_len = sizeof(struct ether_header);	
	
	
	/*deal with the vlan*/		
	vlan_number = mld_if->vlan_num;
	/*if the gem exist, it always in the first field*/
	if(mld_if->flag_gem)
	{
		vlan_hd = (ts_mld_vlan_header *)pbuf;
		vlan_hd->vlan = htons(mld_if->outermost_vlan);
		vlan_hd->next_type = htons(0x8100);
		pbuf += sizeof(ts_mld_vlan_header);
		buf_len += sizeof(ts_mld_vlan_header);	
		
		vlan_number = vlan_number - 1;
	}
	
	MLD_DEBUG("vlan_number = %d",vlan_number);
	MLD_DEBUG("mld_if->outer_vlan = %d",mld_if->outer_vlan);
	
	if(2 == vlan_number)
	{
		/*the first vlan field*/
		vlan_hd = (ts_mld_vlan_header *)pbuf;
		vlan_hd->vlan = htons(mld_if->outer_vlan);
		vlan_hd->next_type = htons(0x8100);
		pbuf += sizeof(ts_mld_vlan_header);
		buf_len += sizeof(ts_mld_vlan_header);
	
		/*the second vlan field*/
		vlan_hd = (ts_mld_vlan_header*)pbuf;
		vlan_hd->vlan = htons(mld_if->inner_vlan);
		vlan_hd->next_type = htons(0x86dd);
		pbuf += sizeof(ts_mld_vlan_header);
		buf_len += sizeof(ts_mld_vlan_header);			
	}
	else if(1 == vlan_number)
	{
		/*the first vlan field*/
		vlan_hd = (ts_mld_vlan_header*)pbuf;
		vlan_hd->vlan = htons(mld_if->outer_vlan);
		vlan_hd->next_type = htons(0x86dd); 		
		pbuf += sizeof(ts_mld_vlan_header);
		buf_len += sizeof(ts_mld_vlan_header);
	}

	
	/*l3~l4*/
	packet = (struct mld_query_packet*)pbuf;	

	/* Create the IPv6 packet */
	packet->ip6.ip6_vfc = 0x60;
	packet->ip6.ip6_nxt = IPPROTO_HOPOPTS;
	packet->ip6.ip6_hlim = 1;//this should be 1

	/*
	 * The source address must be the link-local address
	 * of the interface we are sending on
	 */	
	memcpy(&packet->ip6.ip6_src, &mld_conf->proxy.host_ip, sizeof(struct in6_addr));

	//Specific Query
	if(mca && !IN6_IS_ADDR_UNSPECIFIED(mca))
	{
		memcpy(&packet->ip6.ip6_dst, mca, sizeof(struct in6_addr));	
	}	
	else/* Generaly Query -> link-scope all-nodes (ff02::1) */
	{
		packet->ip6.ip6_dst.s6_addr[0] = 0xff;
		packet->ip6.ip6_dst.s6_addr[1] = 0x02;
		packet->ip6.ip6_dst.s6_addr[15] = 0x01;
	}
	
	ts_mld_convert_ipv6_mca_to_mac(&packet->ip6.ip6_dst, ether->ether_dhost);

	/* HopByHop Header Extension */
	packet->hbh.ip6h_nxt = IPPROTO_ICMPV6;
	packet->hbh.ip6h_len = 0;

	/* Router Alert Option */
	packet->routeralert.type = 5;
	packet->routeralert.length = sizeof(packet->routeralert.value);
	packet->routeralert.value = 0; /* MLD ;) */

	/* Option Padding */
	packet->routeralert.optpad[0] = IP6OPT_PADN;
	packet->routeralert.optpad[1] = 0;

	pbuf += sizeof(*packet);
	buf_len += sizeof(*packet);

	mld1q = (struct mld1*)pbuf;
	mld2q = (struct mld2_query*)pbuf;

	/* ICMPv6 MLD Query */
	mld1q = (struct mld1*)pbuf;
	mld1q->type = ICMP6_MEMBERSHIP_QUERY;
	mld1q->mrc = htons(2000);
	if(mca)
		memcpy(&mld1q->mca, mca, sizeof(*mca));	

	if(MLD_VERSION_V1 ==  mld_conf->version)
	{
		buf_len += sizeof(*mld1q);		
	}
	else
	{
		mld2q->nsrcs = htons(0);
		mld2q->suppress = suppression ? 1 : 0;
		mld2q->qrv = MLDProxy_DEF_ROBUSTNESS;
		mld2q->qqic = MLDProxy_DEF_QUERY_INTERVAL;	
		buf_len += sizeof(*mld2q);
	}		
	
	/* Calculate and fill in the checksum */
	ip6_len = buf_len - sizeof(packet->ip6) - TS_MLD_MAC_HEADER_SIZE - 2;
	packet->ip6.ip6_plen = htons(ip6_len);
	mld2q->csum = ipv6_checksum(&packet->ip6, IPPROTO_ICMPV6,
									(uint8_t *) mld2q, 
									ip6_len-sizeof(struct ip6_hbh)-sizeof(packet->routeralert));

	ts_mld_dump_packet(LOG_DEBUG, (uint8*)data_buf, buf_len);		
	MLD_DEBUG("buf_len = %d",buf_len);
	
	ts_mld_proxy_send_packet(mld_if, data_buf, buf_len, MLD_PACKET_DIRECTION_DN, specific_port);			

	return;
}


void ts_mld_proxy_send_reduction(
//const mld_mvlan_conf_s *mld_conf, 
mld_interface_s *mld_if
, struct in6_addr *mca
, unsigned int specific_port
)
{	
	struct ether_header *ether;
	ts_mld_vlan_header  *vlan_hd;
	int vlan_number;
	unsigned char data_buf[MAX_MLD_DATA_SIZE] = {0};
	unsigned char *pbuf;
	int buf_len = 0;	
		
	struct mld_reduction_packet {
		struct ip6_hdr ip6;
		struct ip6_hbh hbh;//ipv6 hop-by-hop option
		struct {
			uint8_t type;
			uint8_t length;
			uint16_t value;
			uint8_t optpad[2];
		} routeralert;

		struct mld1 mld1_r;

	} *packet;	

	mld_group_s *group;
	struct listnode *ln;

	if(NULL == mld_if )
		return;		

	mld_mvlan_conf_s * mld_conf = mld_mvlan_conf_lookup_by_vlan(mld_if->vlan);
	if(NULL == mld_conf)
	{	
		print_err("mld_conf [vlan = %d] not exist!\r\n", mld_if->vlan);
		return;
	}
	
	LIST_LOOP(mld_if->group, group, ln)
	{	
		/*only the multicast address is in the group list, we send the reduction*/
		if (mca && !IN6_ARE_ADDR_EQUAL(mca, &group->grec_mca) ) 
			continue;	
	
		pbuf = data_buf;

		/*mac*/
		ether = (struct ether_header *)pbuf;
//		ts_mld_convert_ipv6_mca_to_mac(&group->grec_mca, ether_mac->dst_mac);
		memcpy(ether->ether_shost, mld_mvlan_proxy_mac_get(), MAC_ADDR_SIZE);	
		if(0 == mld_if->vlan_num){
			ether->ether_type = htons(0x86dd);//IPV6
		}else if(mld_if->flag_gem){
			ether->ether_type = htons(0x9200);//GEM
		}else{
			ether->ether_type = htons(0x8100);//VLAN
		}	
		pbuf += sizeof(struct ether_header);
		buf_len = sizeof(struct ether_header);


		/*deal with the vlan*/		
		vlan_number = mld_if->vlan_num;
		/*if the gem exist, it always in the first field*/
		if(mld_if->flag_gem)
		{
			vlan_hd = (ts_mld_vlan_header *)pbuf;
			vlan_hd->vlan = htons(mld_if->outermost_vlan);
			vlan_hd->next_type = htons(0x8100);
			pbuf += sizeof(ts_mld_vlan_header);
			buf_len += sizeof(ts_mld_vlan_header);	
			
			vlan_number = vlan_number - 1;
		}
		
		MLD_DEBUG("vlan_number = %d",vlan_number);
		MLD_DEBUG("mld_if->outer_vlan = %d",mld_if->outer_vlan);

		if(2 == vlan_number)
		{
			/*the first vlan field*/
			vlan_hd = (ts_mld_vlan_header *)pbuf;
			vlan_hd->vlan = htons(mld_if->outer_vlan);
			vlan_hd->next_type = htons(0x8100);
			pbuf += sizeof(ts_mld_vlan_header);
			buf_len += sizeof(ts_mld_vlan_header);

			/*the second vlan field*/
			vlan_hd = (ts_mld_vlan_header*)pbuf;
			vlan_hd->vlan = htons(mld_if->inner_vlan);
			vlan_hd->next_type = htons(0x86dd);
			pbuf += sizeof(ts_mld_vlan_header);
			buf_len += sizeof(ts_mld_vlan_header);			
		}
		else if(1 == vlan_number)
		{
			/*the first vlan field*/
			vlan_hd = (ts_mld_vlan_header*)pbuf;
			vlan_hd->vlan = htons(mld_if->outer_vlan);
			vlan_hd->next_type = htons(0x86dd);			
			pbuf += sizeof(ts_mld_vlan_header);
			buf_len += sizeof(ts_mld_vlan_header);
		}
		
		/*l3~l4*/
		packet = (struct mld_reduction_packet*)pbuf;

		/* Create the IPv6 packet */
		packet->ip6.ip6_vfc = 0x60;
		packet->ip6.ip6_plen = ntohs(sizeof(*packet) - sizeof(packet->ip6));
		packet->ip6.ip6_nxt = IPPROTO_HOPOPTS;
		packet->ip6.ip6_hlim = 1;/*this must be 1, or the PC will not reply this ?? by Vincent*/

		/*
		 * The source address must be the link-local address
		 * of the interface we are sending on
		 */	 
		memcpy(&packet->ip6.ip6_src, &mld_conf->proxy.host_ip, sizeof(struct in6_addr));

		/* Reduction -> Multicast address ff02::02*/
		packet->ip6.ip6_dst.s6_addr[0] = 0xff;
		packet->ip6.ip6_dst.s6_addr[1] = 0x02;
		packet->ip6.ip6_dst.s6_addr[15] = 0x02;

		ts_mld_convert_ipv6_mca_to_mac(&packet->ip6.ip6_dst, ether->ether_dhost);

		/* HopByHop Header Extension */
		packet->hbh.ip6h_nxt = IPPROTO_ICMPV6;
		packet->hbh.ip6h_len = 0;

		/* Router Alert Option */
		packet->routeralert.type = 5;
		packet->routeralert.length = sizeof(packet->routeralert.value);
		packet->routeralert.value = 0; /* MLD ;) */

		/* Option Padding */
		packet->routeralert.optpad[0] = IP6OPT_PADN;
		packet->routeralert.optpad[1] = 0;

		/* ICMPv6 MLD Report */
		packet->mld1_r.type = ICMP6_MEMBERSHIP_REDUCTION;
		packet->mld1_r.mrc = 0;
		memcpy(&packet->mld1_r.mca, mca, sizeof(struct in6_addr));

		/* Calculate and fill in the checksum */
		packet->mld1_r.csum = htons(0);
		packet->mld1_r.csum = ipv6_checksum(&packet->ip6, IPPROTO_ICMPV6,
				(uint8_t *) &packet->mld1_r, sizeof(packet->mld1_r));

		//pbuf += sizeof(packet);
		buf_len += sizeof(struct mld_reduction_packet);

		ts_mld_dump_packet(LOG_DEBUG, (uint8*)data_buf, buf_len);
		
		/* Increase ICMP sent statistics */
	//	g_conf->stat_icmp_sent++;
	//	intn->stat_icmp_sent++;

		MLD_DEBUG("buf_len = %d",buf_len);

		ts_mld_proxy_send_packet(mld_if, data_buf, buf_len, MLD_PACKET_DIRECTION_UP, specific_port);
	}
	
	return;
}


void ts_mld_proxy_send_report_v1(
//const mld_mvlan_conf_s *mld_conf, 
mld_interface_s *mld_if
, struct in6_addr *mca
, unsigned int specific_port)
{	
	struct ether_header *ether;
	ts_mld_vlan_header  *vlan_hd;
	int vlan_number;
	unsigned char data_buf[MAX_MLD_DATA_SIZE] = {0};
	unsigned char *pbuf;
	int buf_len = 0;
	
	struct mld_report_packet {
		struct ip6_hdr ip6;
		struct ip6_hbh hbh;//ipv6 hop-by-hop option
		struct {
			uint8_t type;
			uint8_t length;
			uint16_t value;
			uint8_t optpad[2];
		} routeralert;

		struct mld1 mld1_r;

	} *packet;	

	mld_group_s *group;
	struct listnode *ln;

	if(NULL == mld_if)
		return;		

	mld_mvlan_conf_s * mld_conf = mld_mvlan_conf_lookup_by_vlan(mld_if->vlan);
	if(NULL == mld_conf)
	{	
		print_err("mld_conf [vlan = %d] not exist!\r\n", mld_if->vlan);
		return;
	}	
	
	LIST_LOOP(mld_if->group, group, ln)
	{	
		if ( (mca && !IN6_ARE_ADDR_EQUAL(mca, &group->grec_mca)) ) 
			continue;	
	
		pbuf = data_buf;
		
		/*mac*/
		ether = (struct ether_header *)pbuf;
		//ts_mld_convert_ipv6_mca_to_mac(&group->grec_mca, ether->ether_dhost);
		memcpy(ether->ether_shost, mld_mvlan_proxy_mac_get(), MAC_ADDR_SIZE);	
		if(0 == mld_if->vlan_num){
			ether->ether_type = htons(0x86dd);//IPV6
		}else if(mld_if->flag_gem){
			ether->ether_type = htons(0x9200);//GEM
		}else{
			ether->ether_type = htons(0x8100);//VLAN
		}	
		pbuf += sizeof(struct ether_header);
		buf_len = sizeof(struct ether_header);

		/*deal with the vlan*/		
		vlan_number = mld_if->vlan_num;
		/*if the gem exist, it always in the first field*/
		if(mld_if->flag_gem)
		{
			vlan_hd = (ts_mld_vlan_header *)pbuf;
			vlan_hd->vlan = htons(mld_if->outermost_vlan);
			vlan_hd->next_type = htons(0x8100);
			pbuf += sizeof(ts_mld_vlan_header);
			buf_len += sizeof(ts_mld_vlan_header);	
			
			vlan_number = vlan_number - 1;
		}
		
		MLD_DEBUG("vlan_number = %d",vlan_number);
		MLD_DEBUG("mld_if->outer_vlan = %d",mld_if->outer_vlan);

		if(2 == vlan_number)
		{
			/*the first vlan field*/
			vlan_hd = (ts_mld_vlan_header *)pbuf;
			vlan_hd->vlan = htons(mld_if->outer_vlan);
			vlan_hd->next_type = htons(0x8100);
			pbuf += sizeof(ts_mld_vlan_header);
			buf_len += sizeof(ts_mld_vlan_header);

			/*the second vlan field*/
			vlan_hd = (ts_mld_vlan_header*)pbuf;
			vlan_hd->vlan = htons(mld_if->inner_vlan);
			vlan_hd->next_type = htons(0x86dd);
			pbuf += sizeof(ts_mld_vlan_header);
			buf_len += sizeof(ts_mld_vlan_header);			
		}
		else if(1 == vlan_number)
		{
			/*the first vlan field*/
			vlan_hd = (ts_mld_vlan_header*)pbuf;
			vlan_hd->vlan = htons(mld_if->outer_vlan);
			vlan_hd->next_type = htons(0x86dd); 		
			pbuf += sizeof(ts_mld_vlan_header);
			buf_len += sizeof(ts_mld_vlan_header);
		}


		/*l3~l4*/
		packet = (struct mld_report_packet*)pbuf;

		/* Create the IPv6 packet */
		packet->ip6.ip6_vfc = 0x60;
		packet->ip6.ip6_plen = ntohs(sizeof(*packet) - sizeof(packet->ip6));
		packet->ip6.ip6_nxt = IPPROTO_HOPOPTS;
		packet->ip6.ip6_hlim = 1;

		/*
		 * The source address must be the link-local address
		 * of the interface we are sending on
		 */
		memcpy(&packet->ip6.ip6_src, &mld_conf->proxy.host_ip, sizeof(struct in6_addr));

		/* Report -> Multicast address */
		memcpy(&packet->ip6.ip6_dst, &group->grec_mca, sizeof(struct in6_addr));
		ts_mld_convert_ipv6_mca_to_mac(&packet->ip6.ip6_dst, ether->ether_dhost);

		/* HopByHop Header Extension */
		packet->hbh.ip6h_nxt = IPPROTO_ICMPV6;
		packet->hbh.ip6h_len = 0;

		/* Router Alert Option */
		packet->routeralert.type = 5;
		packet->routeralert.length = sizeof(packet->routeralert.value);
		packet->routeralert.value = 0; /* MLD ;) */

		/* Option Padding */
		packet->routeralert.optpad[0] = IP6OPT_PADN;
		packet->routeralert.optpad[1] = 0;

		/* ICMPv6 MLD Report */
		packet->mld1_r.type = ICMP6_MEMBERSHIP_REPORT;
		packet->mld1_r.mrc = 0;
		memcpy(&packet->mld1_r.mca, &group->grec_mca, sizeof(struct in6_addr));

		/* Calculate and fill in the checksum */
		packet->mld1_r.csum = htons(0);
		packet->mld1_r.csum = ipv6_checksum(&packet->ip6, IPPROTO_ICMPV6,
				(uint8_t *) &packet->mld1_r, sizeof(packet->mld1_r));

		//memcpy(pbuf, &packet, sizeof(packet));	
		//pbuf += sizeof(packet);
		buf_len += sizeof(struct mld_report_packet);

		ts_mld_dump_packet(LOG_DEBUG, (uint8*)data_buf, buf_len);
		
		/* Increase ICMP sent statistics */
	//	g_conf->stat_icmp_sent++;
	//	intn->stat_icmp_sent++;

		MLD_DEBUG("buf_len = %d",buf_len);

		ts_mld_proxy_send_packet(mld_if, data_buf, buf_len, MLD_PACKET_DIRECTION_UP, specific_port);
	}
	
	return;
}


/*our XPON system just support report one group with all src at one packet now.
if report several groups at one packet, the packet length may be too long, 
in which case we have to splite the packet to more than one.*/
/*we NOT support group-source specific mode now*/
void ts_mld_proxy_send_report_v2(
//const mld_mvlan_conf_s *mld_conf, 
mld_interface_s *mld_if
, struct in6_addr *mca
, int group_type
//, int source_num
//, struct in6_addr *src
, unsigned int specific_port)
{	
	mld_group_s *groupn;
	mld_subscr_s *subscrn;
	struct listnode *ln, *sn;
	unsigned int src_num = 0;
	unsigned int ip6_len = 0;

	struct ether_header *ether;
	ts_mld_vlan_header  *vlan_hd;
	int vlan_number;

	unsigned char data_buf[MAX_MLD_DATA_SIZE] = {0};
	unsigned char *pbuf;
	int buf_len = 0;
	
	struct mld_report_packet
	{
		struct ip6_hdr ip6;
		struct ip6_hbh hbh;
		struct
		{
			uint8_t type;
			uint8_t length;
			uint16_t value;
			uint8_t optpad[2];
		}routeralert;
		struct mld2_report mld2r;
		struct mld2_grec grec;
	}*packet;	

	if(NULL == mld_if)
		return;	
	
	mld_mvlan_conf_s * mld_conf = mld_mvlan_conf_lookup_by_vlan(mld_if->vlan);
	if(NULL == mld_conf)
	{	
		print_err("mld_conf [vlan = %d] not exist!\r\n", mld_if->vlan);
		return;
	}

	pbuf = data_buf;
	
	/*mac*/
	ether = (struct ether_header *)pbuf;
//		ts_mld_convert_ipv6_mca_to_mac(&group->grec_mca, ether_mac->dst_mac);
	memcpy(ether->ether_shost, mld_mvlan_proxy_mac_get(), MAC_ADDR_SIZE);	
	if(0 == mld_if->vlan_num){
		ether->ether_type = htons(0x86dd);//IPV6
	}else if(mld_if->flag_gem){
		ether->ether_type = htons(0x9200);//GEM
	}else{
		ether->ether_type = htons(0x8100);//VLAN
	}	
	pbuf += sizeof(struct ether_header);
	buf_len = sizeof(struct ether_header);


	/*deal with the vlan*/		
	vlan_number = mld_if->vlan_num;
	/*if the gem exist, it always in the first field*/
	if(mld_if->flag_gem)
	{
		vlan_hd = (ts_mld_vlan_header *)pbuf;
		vlan_hd->vlan = htons(mld_if->outermost_vlan);
		vlan_hd->next_type = htons(0x8100);
		pbuf += sizeof(ts_mld_vlan_header);
		buf_len += sizeof(ts_mld_vlan_header);	
		
		vlan_number = vlan_number - 1;
	}
	
	MLD_DEBUG("vlan_number = %d",vlan_number);
	MLD_DEBUG("mld_if->outer_vlan = %d",mld_if->outer_vlan);

	if(2 == vlan_number)
	{
		/*the first vlan field*/
		vlan_hd = (ts_mld_vlan_header *)pbuf;
		vlan_hd->vlan = htons(mld_if->outer_vlan);
		vlan_hd->next_type = htons(0x8100);
		pbuf += sizeof(ts_mld_vlan_header);
		buf_len += sizeof(ts_mld_vlan_header);

		/*the second vlan field*/
		vlan_hd = (ts_mld_vlan_header*)pbuf;
		vlan_hd->vlan = htons(mld_if->inner_vlan);
		vlan_hd->next_type = htons(0x86dd);
		pbuf += sizeof(ts_mld_vlan_header);
		buf_len += sizeof(ts_mld_vlan_header);			
	}
	else if(1 == vlan_number)
	{
		/*the first vlan field*/
		vlan_hd = (ts_mld_vlan_header*)pbuf;
		vlan_hd->vlan = htons(mld_if->outer_vlan);
		vlan_hd->next_type = htons(0x86dd); 		
		pbuf += sizeof(ts_mld_vlan_header);
		buf_len += sizeof(ts_mld_vlan_header);
	}

	/*l3~l4*/
	packet = (struct mld_report_packet*)pbuf;
	
	/* Create the IPv6 packet */
	packet->ip6.ip6_vfc = 0x60;
//	packet->ip6.ip6_plen = ntohs(sizeof(*packet) - sizeof(packet->ip6));
	packet->ip6.ip6_nxt = IPPROTO_HOPOPTS;
	packet->ip6.ip6_hlim = 1;

	/*
	 * The source address must be the link-local address
	 * of the interface we are sending on
	 */
	memcpy(&packet->ip6.ip6_src, &mld_conf->proxy.host_ip, sizeof(struct in6_addr));

	/* MLDv2 Report -> All IPv6 Multicast Routers (ff02::16) */
	packet->ip6.ip6_dst.s6_addr[0] = 0xff;
	packet->ip6.ip6_dst.s6_addr[1] = 0x02;
	packet->ip6.ip6_dst.s6_addr[15] = 0x16;

	ts_mld_convert_ipv6_mca_to_mac(&packet->ip6.ip6_dst, ether->ether_dhost);

	/* HopByHop Header Extension */
	packet->hbh.ip6h_nxt = IPPROTO_ICMPV6;
	packet->hbh.ip6h_len = 0;

	/* Router Alert Option */
	packet->routeralert.type = 5;
	packet->routeralert.length = sizeof(packet->routeralert.value);
	packet->routeralert.value = 0; /* MLD ;) */

	/* Option Padding */
	packet->routeralert.optpad[0] = IP6OPT_PADN;
	packet->routeralert.optpad[1] = 0;

	/* ICMPv6 MLD Report */
	packet->mld2r.type = ICMP6_V2_MEMBERSHIP_REPORT;
	packet->mld2r.ngrec = 0;
	
	pbuf += sizeof(struct mld_report_packet);
	buf_len += sizeof(struct mld_report_packet);

	/* Loop through all the registered groups */
	LIST_LOOP(mld_if->group, groupn, ln)
	{
		/*
		 * If we only need to send for this MCA
		 * don't count anything else
		 */		
		if ( (mca && !IN6_ARE_ADDR_EQUAL(mca, &groupn->grec_mca)) ) 
			continue;
		
		MLD_DEBUG("find group");

		packet->mld2r.ngrec = htons(1);	

		/*NOT support source now, we send IS_EX(G,{}) to receive all source, TO_IN (G,{}) to block all source*/
		packet->grec.grec_type	= group_type; //MLD2_MODE_IS_EXCLUDE;
		/* The Multicast address */
		memcpy(&packet->grec.grec_mca, &groupn->grec_mca, sizeof(packet->grec.grec_mca));
		
		packet->grec.grec_nsrcs	= 0;

		/* Go through the subscriptions */			
		/*we not support source now 20190905*/
		LIST_LOOP(groupn->subscr, subscrn, sn)
		{
			if(buf_len + sizeof(struct in6_addr) > MAX_MLD_DATA_SIZE)
			{
				print_warn("it would exceed buf length = %d, don't add any more src ",MAX_MLD_DATA_SIZE);
				break;
			}
		
			/* Exclusion record? -> Skip it, thus excluding it */
			if (subscrn->mode == MLD2_MODE_IS_EXCLUDE) continue;				
			
			src_num ++;
			/*if there is subscriber, change type to IS_IN*/
			packet->grec.grec_type  = MLD2_MODE_IS_EXCLUDE;

			memcpy(pbuf, &subscrn->addr, sizeof(struct in6_addr));

			//pbuf += sizeof(struct in6_addr);
			pbuf += sizeof(struct in6_addr);
			buf_len += sizeof(struct in6_addr);
		}
		
		packet->grec.grec_nsrcs = htons(src_num);

		/* Calculate and fill in the checksum */
		ip6_len = sizeof(*packet) - sizeof(packet->ip6) + src_num*sizeof(struct in6_addr);
		packet->ip6.ip6_plen = htons(ip6_len);
		packet->mld2r.csum = htons(0);
		packet->mld2r.csum = ipv6_checksum(&packet->ip6, IPPROTO_ICMPV6, (uint8_t *)&packet->mld2r, ip6_len-sizeof(struct ip6_hbh)-sizeof(packet->routeralert));

		ts_mld_dump_packet(LOG_DEBUG, (uint8*)data_buf, buf_len);		
		MLD_DEBUG("buf_len = %d",buf_len);
		
		ts_mld_proxy_send_packet(mld_if, data_buf, buf_len, MLD_PACKET_DIRECTION_UP, specific_port);			
	}

	return;

}



void ts_mld_proxy_report_v1(mld_interface_s *mld_if, const struct ip6_hdr *iph,
		const uint16_t len, struct mld1 *mld1, const uint16_t plen) 
{
	struct in6_addr any;
	bool isnew = FALSE;
	char mcaddr_str[INET6_ADDRSTRLEN];
	
	if(NULL == mld_if || NULL == iph || NULL == mld1)
		return;
	
	inet_ntop(AF_INET6, &mld1->mca, mcaddr_str, sizeof(mcaddr_str));
	
	/*
	 * Ignore groups:
	 * - non multicast 
	 * - node local multicast addresses
	 * - link local multicast addresses
	 * - multicast destination mismatch with ipv6 destination
	 */
	if (!IN6_IS_ADDR_MULTICAST(&mld1->mca)
			|| IN6_IS_ADDR_MC_NODELOCAL(&mld1->mca)
			|| IN6_IS_ADDR_MC_LINKLOCAL(&mld1->mca))
	{
		MLD_DEBUG("Ignore node and link local multicast addresses %s\n",mcaddr_str);
		return;
	}
	
	MLD_DEBUG("Received a ICMPv6 MLDv1 Report for %s on %s\n", mcaddr_str, mld_if->name);

	/*mldv1 report, there is NO src, 
	the group record type should be MLD2_MODE_IS_EXCLUDE, 
	means accept all src*/
	ts_mld_group_add(mld_if, &iph->ip6_src, &mld1->mca, MLD2_MODE_IS_EXCLUDE, &isnew);

	if(isnew)
		ts_mld_proxy_send_report_v1(mld_if, &mld1->mca, MLD_PACKET_NOT_SPECIFICED_PORT);

#if 0
	/*
	 * We have received a MLDv1 report, thus note this
	 * interface as having a MLDv1 listener
	 */
	 
	//int_set_mld_version(intn, 1);

	/*
	 * Ignore groups:
	 * - non multicast 
	 * - node local multicast addresses
	 * - link local multicast addresses
	 * - multicast destination mismatch with ipv6 destination
	 */
	if (!IN6_IS_ADDR_MULTICAST(&mld1->mca)
			|| IN6_IS_ADDR_MC_NODELOCAL(&mld1->mca)
			|| IN6_IS_ADDR_MC_LINKLOCAL(&mld1->mca))
		return;

	/* Find the grpintnode or create it */
	grpintn = groupint_get(&mld1->mca, intn, &isnew);
	if (!grpintn) {
		mld_log(LOG_WARNING,
				"Couldn't find or create new group %s for %s/%u\n", &mld1->mca,
				intn);
		return;
	}

	/* No source address, so use any */
	memset(&any, 0, sizeof(any));

	if (!grpint_refresh(grpintn, &any, MLD2_MODE_IS_INCLUDE)) {
		mld_log(LOG_WARNING, "Couldn't create subscription to %s for %s/%u\n",
				&mld1->mca, intn);
		return;
	}

	if (isnew)
		mld_send_report_all(intn, &mld1->mca);
#endif
	return;
}



void ts_mld_proxy_report_v2(mld_interface_s *mld_if, const struct ip6_hdr *iph,
		const uint16_t len, struct mld2_report *mld2r, const uint16_t plen)
{
	if(NULL == mld_if || NULL == iph || NULL == mld2r)
		return;
	MLD_DEBUG("SSS");
	char mcaddr_str[INET6_ADDRSTRLEN], src_addr_str[INET6_ADDRSTRLEN];
	struct grpintnode *grpintn = NULL;
	struct in6_addr *src, any;
	struct mld2_grec *grec = (struct mld2_grec *)(((char *)mld2r)+sizeof(*mld2r));
	unsigned int ngrec = ntohs(mld2r->ngrec), nsrcs = 0;
	bool isnew = FALSE;
	int grec_index = 0;
	MLD_GROUP_ACTION group_action = 0;

	MLD_DEBUG("Received a ICMPv6 MLDv2 Report (%u) (Group Record Number: %u)\n",
			(unsigned int)mld2r->type,  ngrec);	

	if ((sizeof(*mld2r) + ngrec*sizeof(*grec)) > plen)
	{
		MLD_DEBUG("Ignoring packet with invalid Group Record Number (would exceed packetlength)\n");
		return;
	}

	/* Zero out just in case */
	memset(&mcaddr_str, 0, sizeof(mcaddr_str));
	memset(&src_addr_str, 0, sizeof(src_addr_str));
	memset(&any, 0, sizeof(any));

	/*deal with all group records*/
	/*
		noted by vincent, grec_auxwords should multiple 4:
		RFC-3810
		The Aux Data Len field contains the length of the Auxiliary Data
		Field in this Multicast Address Record, in units of 32-bit words.  It
		may contain zero, to indicate the absence of any auxiliary data.		
	*/
	for(; ngrec > 0; 
		grec = (struct mld2_grec *)(((char *)grec) + nsrcs*(sizeof(struct in6_addr)) + sizeof(struct mld2_grec) + (grec->grec_auxwords)*4),
		ngrec--)
	{
		/* Check if we are still inside the packet */
		if (((char *)grec) > (((char *)mld2r)+plen))
		{
			MLD_DEBUG("Reached outside the packet (Group Record Number = %u) received, length %u -> ignoring\n",
					ngrec, plen);
			return;
		}
		
		inet_ntop(AF_INET6, &grec->grec_mca, mcaddr_str, sizeof(mcaddr_str));
		
		/* Ignore node and link local multicast addresses */
		if ( !IN6_IS_ADDR_MULTICAST(&grec->grec_mca)
			 ||IN6_IS_ADDR_MC_NODELOCAL(&grec->grec_mca) 
			 ||IN6_IS_ADDR_MC_LINKLOCAL(&grec->grec_mca))
		{	
			MLD_DEBUG("Ignore node and link local multicast addresses %s\n",mcaddr_str);
			continue;
		}

		nsrcs = ntohs(grec->grec_nsrcs);
		MLD_DEBUG("MLDv2 Report : Group Record Address: <<<< %s >>>> %s, with  %u sources\n", 
					mcaddr_str, 
					mld_lookup(mld2_grec_types, grec->grec_type),
					nsrcs);	

		src = (struct in6_addr *)(((char *)grec) + sizeof(*grec));		

		/* comment by vincent
			vlc send report with type MLD2_CHANGE_TO_INCLUDE and no src,
			don't accept any source of this group, 
			which mean leave this group*/
		switch(grec->grec_type)
		{
			/*just accept multicast stream from src in the list, 
				the src list can't be empty*/
			case MLD2_MODE_IS_INCLUDE:
				if(nsrcs > 0)
					group_action = MLD_GROUP_ADD;// not support filter now
				else
				{
					group_action = 0;//do nothing			
					print_err("MLD2 Group Record Type Wrong, when the type is %d, the src can't be empty!\n", grec->grec_type);
				}
				break;
				
			/*accept multicast stream from src NOT in the list, 
				if the list is empty, accept all src */
			case MLD2_MODE_IS_EXCLUDE:
				if(nsrcs > 0)
					group_action = MLD_GROUP_ADD;// we should block stream from src in the list, but not support now
				else
					group_action = MLD_GROUP_ADD;//
				break;

				
			/*change type to include, 
				if the list is empty, leave the group. 
				VLC send this when stop the vedio*/
			case MLD2_CHANGE_TO_INCLUDE:
				if(nsrcs > 0)
					group_action = MLD_GROUP_ADD;//we should block stream from src NOT in the list, but not support now
				else
					group_action = MLD_GROUP_DEL;//block all
				break;
				
			/*change type to exclude, 
				if the list is empty, accept all src. 
				VLC send this when start the vedio*/
			case MLD2_CHANGE_TO_EXCLUDE:
				if(nsrcs > 0)
					group_action = MLD_GROUP_ADD;//we should block stream from src in the list, but not support now
				else
					group_action = MLD_GROUP_ADD;//allow all
				break;

			case MLD2_ALLOW_NEW_SOURCES:
				group_action = 0;//do nothing	
				print_warn("MLD2 Group Record Type %d not support now!",grec->grec_type);				
				break;

			case MLD2_BLOCK_OLD_SOURCES:
				group_action = 0;//do nothing	
				print_warn("MLD2 Group Record Type %d not support now!",grec->grec_type);
				break;

			default:
				group_action = 0;//do nothing	
				MLD_DEBUG("Unknown Group Record Type %u/0x%x (Group Record Number = %u) -> Ignoring Report\n",
						grec->grec_type, grec->grec_type, ngrec);
				break;
		}

	
		if(group_action == MLD_GROUP_ADD){//allow all
			
			ts_mld_group_add(mld_if, &iph->ip6_src, &grec->grec_mca, grec->grec_type, &isnew);
			
			if(isnew)
				ts_mld_proxy_send_report_v2(mld_if, &grec->grec_mca
											, MLD2_CHANGE_TO_EXCLUDE/*to receive all*/
							//				, 0
							//				, NULL
											, MLD_PACKET_NOT_SPECIFICED_PORT);
		}
		else if(group_action == MLD_GROUP_DEL){//block all
		
			/*in proxy mode, we send query to pon, or send reduction to ge, or send both?*/
			/*we should send report before del the group, or we can't found the group and nothing to send*/
			ts_mld_proxy_send_report_v2(mld_if, &grec->grec_mca
										, MLD2_CHANGE_TO_INCLUDE/*to block all*/
						//				, 0
						//				, NULL
										, MLD_PACKET_NOT_SPECIFICED_PORT);		
			
			ts_mld_group_del(mld_if, &iph->ip6_src, &grec->grec_mca);			
		}			

	}

	//ts_mld_proxy_send_packet(mld_conf, mld_if);
	
	return;
}

void ts_mld_proxy_reduction(mld_interface_s *mld_if, const struct ip6_hdr *iph,
		const uint16_t len, struct mld1 *mld1, const uint16_t plen) 
{
	struct in6_addr any;
	char mcaddr_str[INET6_ADDRSTRLEN] = {0};
	
	if(NULL == mld_if || NULL == iph || NULL == mld1)
		return;
	
	inet_ntop(AF_INET6, &mld1->mca, mcaddr_str, sizeof(mcaddr_str));	
	MLD_DEBUG("Received a ICMPv6 MLDv1 Reduction for %s on %s\n", mcaddr_str, mld_if->name);

	/*
	 * Ignore groups:
	 * - non multicast 
	 * - node local multicast addresses
	 * - link local multicast addresses
	 */	 
	if(!IN6_IS_ADDR_MULTICAST(&mld1->mca)
			|| IN6_IS_ADDR_MC_NODELOCAL(&mld1->mca)
			|| IN6_IS_ADDR_MC_LINKLOCAL(&mld1->mca))
	{
		MLD_DEBUG("Ignore node and link local multicast addresses %s\n",mcaddr_str);
		return;
	}

	/*in proxy mode, we send query to pon, or send reduction to ge, or send both?*/
	ts_mld_proxy_send_reduction(mld_if, &mld1->mca, MLD_PACKET_NOT_SPECIFICED_PORT);	
			
	ts_mld_group_del(mld_if, &iph->ip6_src, &mld1->mca);

	//ts_mld_proxy_send_packet(mld_conf,mld_if);

	return;
}


void ts_mld_proxy_query(mld_interface_s *mld_if, const struct ip6_hdr *iph,
		const uint16_t len, struct mld2_query *mld, const uint16_t plen) 
{	
	if(NULL == mld_if || NULL == iph || NULL == mld)
		return;

	MLD_DEBUG("Received a ICMPv6 MLD Query on %s\n", mld_if->name);

	/* It's MLDv1 when the packet has the size of a MLDv1 packet */
	if (plen == sizeof(struct mld1)) {
		mld_if->mld_version = MLD_VERSION_V1;
		mld_if->mld_last_v1 = time(NULL);
	}
	/*
	 * It is MLDv2 (or up) when it has anything else
	 * It could be MLDv3 if that ever comes out, but we don't know.
	 */
	else {
		mld_if->mld_version = MLD_VERSION_V2;
	}	

	/* MLDv1 sends reports one group at a time */
	if(MLD_VERSION_V1 == mld_if->mld_version)
	{			
		ts_mld_proxy_send_report_v1(mld_if, NULL, if_sw_to_panel(mld_if->phy_port));
	}
	else if(MLD_VERSION_V2 == mld_if->mld_version)
	{
		/*
		there are parameters left to handel:
		1. S(Suppress Router-Side Processing)
		2. QRV(Querier¡¯s Robustness Variable)
		3. QQIC(Querier¡¯s Query Interval Code)
		*/

		/*we just send report to port which the query was received*/
		int port = if_sw_to_panel(mld_if->phy_port);
		if( IN6_IS_ADDR_UNSPECIFIED(&mld->mca) )	//general query	
			ts_mld_proxy_send_report_v2(mld_if, NULL, MLD2_MODE_IS_EXCLUDE, port);
		else if(0 == mld->nsrcs)//specific group query
			ts_mld_proxy_send_report_v2(mld_if, &mld->mca, MLD2_MODE_IS_EXCLUDE, port);
		else//specific "group-source" query, NOT support now 20190904
		{
			struct in6_addr *src_list = (struct in6_addr *)((uint8 *)mld + sizeof(struct mld2_query));
			ts_mld_proxy_send_report_v2(mld_if, &mld->mca, MLD2_MODE_IS_EXCLUDE, port);
		}
			
	}

	return;
}



