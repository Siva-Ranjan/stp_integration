/*
* FileName:         mld_main.c
* 
* Description:      This software is licensed for use according to the terms 
*                   set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
* 
* Author:           Vincent.Zhu,  Date: 20190808
* 
*/

#include "mld.h"
#include <arpa/inet.h>
#include <time_stamp.h>
#include <err.h>
#include <log.h>
#include <ipc_global.h>

#include <app_types.h>
#include <bcm/pkt.h>
#include <soc/enet.h>



/* Configuration Variables */


//struct conf *g_conf;
//volatile int g_needs_timeout = false;

extern struct list *ts_g_mld_if;


//extern mld_interface_s *gp_mld_if;

/* Prototypes, to forward some functions */
//void update_interfaces(struct intnode *intn);
//void l2_ethtype(struct intnode *intn, const uint8_t *packet,
//      const unsigned int len, const unsigned int ether_type);
//void l2_eth(struct intnode *intn, struct ether_header *eth,
//      const unsigned int len);
//void show_groups_info(struct conf* in_conf);

/*
 * 6to4 relay address 192.88.99.1
 * This is because some people also run 6to4 on their machines
 * and that would cause every packet to fail
 */
//char ipv4_6to4_relay[4] = { '\xc0', '\x58', '\x63', '\x01' };

struct lookup {
    unsigned int num;
    const char *desc;
}
icmpv6_types[] = {
    { ICMP6_DST_UNREACH, "Destination Unreachable" }, 
    { ICMP6_PACKET_TOO_BIG, "Packet too big" }, 
    { ICMP6_TIME_EXCEEDED,"Time Exceeded" }, 
    { ICMP6_PARAM_PROB, "Parameter Problem" }, 
    { ICMP6_ECHO_REQUEST, "Echo Request" },
    { ICMP6_ECHO_REPLY, "Echo Reply" }, 
    { ICMP6_MEMBERSHIP_QUERY,"Membership Query" }, 
    { ICMP6_MEMBERSHIP_REPORT,"Membership Report" }, 
    { ICMP6_MEMBERSHIP_REDUCTION,"Membership Reduction" }, 
    { ICMP6_V2_MEMBERSHIP_REPORT,"Membership Report (V2)" }, 
    { ICMP6_V2_MEMBERSHIP_REPORT_EXP,"Membership Report (V2) - Experimental" }, 
    { ND_ROUTER_SOLICIT,"ND Router Solicitation" }, 
    { ND_ROUTER_ADVERT,"ND Router Advertisement" }, 
    { ND_NEIGHBOR_SOLICIT,"ND Neighbour Solicitation" }, 
    { ND_NEIGHBOR_ADVERT,"ND Neighbour Advertisement" }, 
    { ND_REDIRECT, "ND Redirect" },
    { ICMP6_ROUTER_RENUMBERING, "Router Renumbering", }, 
    { ICMP6_NI_QUERY,"Node Information Query" }, 
    { ICMP6_NI_REPLY,"Node Information Reply" }, 
    { MLD_MTRACE_RESP,"Mtrace Response" }, 
    { MLD_MTRACE, "Mtrace Message" }, 
    { 0,NULL }, 
}, 
icmpv6_codes_unreach[] = { 
    {ICMP6_DST_UNREACH_NOROUTE, "No route to destination" }, 
    {ICMP6_DST_UNREACH_ADMIN, "Administratively prohibited" }, 
    {ICMP6_DST_UNREACH_NOTNEIGHBOR, "Not a neighbor (obsolete)" }, 
    {ICMP6_DST_UNREACH_BEYONDSCOPE, "Beyond scope of source address" }, 
    {ICMP6_DST_UNREACH_ADDR, "Address Unreachable" }, 
    {ICMP6_DST_UNREACH_NOPORT, "Port Unreachable" }, 
},
icmpv6_codes_ttl[] = { 
    { ICMP6_TIME_EXCEED_TRANSIT,"Time Exceeded during Transit", },
    { ICMP6_TIME_EXCEED_REASSEMBLY,"Time Exceeded during Reassembly" }, 
},
icmpv6_codes_param[] = { 
    { ICMP6_PARAMPROB_HEADER,"Erroneous Header Field" },
    { ICMP6_PARAMPROB_NEXTHEADER,"Unrecognized Next Header" }, 
    { ICMP6_PARAMPROB_OPTION,"Unrecognized Option" }, 
}, 
icmpv6_codes_ni[] = { 
    {ICMP6_NI_SUCCESS, "Node Information Successful Reply" }, 
    {ICMP6_NI_REFUSED, "Node Information Request Is Refused" }, 
    {ICMP6_NI_UNKNOWN, "Unknown Qtype" }, 
},
icmpv6_codes_renumber[] = { 
    { ICMP6_ROUTER_RENUMBERING_COMMAND,"Router Renumbering Command" }, 
    { ICMP6_ROUTER_RENUMBERING_RESULT, "Router Renumbering Result" },
    { ICMP6_ROUTER_RENUMBERING_SEQNUM_RESET,"Router Renumbering Sequence Number Reset" }, 
},
mld2_grec_types[] = {
    { MLD2_MODE_IS_INCLUDE, "MLDv2 Mode Is Include" }, 
    { MLD2_MODE_IS_EXCLUDE, "MLDv2 Mode Is Exclude" }, 
    { MLD2_CHANGE_TO_INCLUDE, "MLDv2 Change to Include" }, 
    { MLD2_CHANGE_TO_EXCLUDE, "MLDv2 Change to Exclude" }, 
    { MLD2_ALLOW_NEW_SOURCES, "MLDv2 Allow New Source" }, 
    { MLD2_BLOCK_OLD_SOURCES, "MLDv2 Block Old Sources" },
};

/* Long options */
static struct option 
const long_options[] = { 
    { "foreground", no_argument, NULL, 'f' }, 
    { "upstream", required_argument, NULL, 'i' }, 
    { "promisc",no_argument, NULL, 'p' }, 
    { "nopromisc", no_argument, NULL, 'P' }, 
    { "user", required_argument, NULL, 'u' }, 
    { "tunnelmode", no_argument,NULL, 't' }, 
    { "notunnelmode", no_argument, NULL, 'T' }, 
    { "verbose",no_argument, NULL, 'v' },
    { "version", no_argument, NULL, 'V' },
#ifdef MLDProxy_SUPPORT_MLDV2
    { "mld1only", no_argument, NULL, '1'},
    { "mld2only", no_argument, NULL, '2'},
#endif
    { NULL, 0, NULL, 0 }, 
};

/**************************************
 Functions
 **************************************/
uint16_t inchksum(const void *data, uint32_t length) {
	register long sum = 0;
	register const uint16_t *wrd = (const uint16_t *) data;
	register long slen = (long) length;

	while (slen >= 2) {
		sum += *wrd++;
		slen -= 2;
	}

	if (slen > 0)
		sum += *(const uint8_t *) wrd;

	while (sum >> 16)
		sum = (sum & 0xffff) + (sum >> 16);

	return (uint16_t) sum;
}

uint16_t ipv6_checksum(const struct ip6_hdr *ip6, uint8_t protocol,
		const void *data, const uint16_t length) {
	struct {
		uint16_t length;
		uint16_t zero1;
		uint8_t zero2;
		uint8_t next;
	} pseudo;
	register uint32_t chksum = 0;

	pseudo.length = htons(length);
	pseudo.zero1 = 0;
	pseudo.zero2 = 0;
	pseudo.next = protocol;

	/* IPv6 Source + Dest */
	chksum = inchksum(&ip6->ip6_src, sizeof(ip6->ip6_src)
			+ sizeof(ip6->ip6_dst));
	chksum += inchksum(&pseudo, sizeof(pseudo));
	chksum += inchksum(data, length);

	/* Wrap in the carries to reduce chksum to 16 bits. */
	chksum = (chksum >> 16) + (chksum & 0xffff);
	chksum += (chksum >> 16);

	/* Take ones-complement and replace 0 with 0xFFFF. */
	chksum = (uint16_t) ~chksum;
	if (chksum == 0UL)
		chksum = 0xffffUL;
	return (uint16_t) chksum;
}


const char *mld_lookup(struct lookup *l, unsigned int num) {
	unsigned int i;
	for (i = 0; l && l[i].desc; i++) {
		if (l[i].num != num)
			continue;
		return l[i].desc;
	}
	return "Unknown";
}

#define icmpv6_type(type) mld_lookup(icmpv6_types, type)


const char *icmpv6_code(unsigned int type, unsigned int code) {
	struct lookup *l = NULL;
	switch (type) {
	case ICMP6_DST_UNREACH:
		l = icmpv6_codes_unreach;
		break;
	case ICMP6_TIME_EXCEEDED:
		l = icmpv6_codes_ttl;
		break;
	case ICMP6_PARAM_PROB:
		l = icmpv6_codes_param;
		break;
	case ICMP6_NI_QUERY:
	case ICMP6_NI_REPLY:
		l = icmpv6_codes_ni;
		break;
	case ICMP6_ROUTER_RENUMBERING:
		l = icmpv6_codes_renumber;
		break;
	}
	return mld_lookup(l, code);
}


/////////////////////////////////////////add by Vincent/////////////////////////////////////////////////

#if 0
int ts_mld_add_packet_pon_otag(uint8 *data_buf, uint32 *data_len)
{
    uint8 data_temp[MAX_MLD_DATA_SIZE] = {0};
    uint8 *p_temp = NULL;
    
    uint8 len = *data_len;
    uint8 ether_header_len = sizeof(struct  ether_header);

    uint16 mld_pon_otag_tpid = htons(0x9200); 
    uint16 mld_pon_otag_vlan = htons(0x0fff); 
    
    if((len >= MAX_MLD_DATA_SIZE) || (NULL == data_buf)){
        print_err("==>Error, mld del pkt vlan fail.");
        return FALSE;
    } 
    
    p_temp = data_temp;   
    
    memcpy(p_temp, data_buf, ether_header_len);
    p_temp += ether_header_len;

    memcpy(p_temp, &mld_pon_otag_tpid, 2);
    p_temp += 2;
    len +=2;
    
    memcpy(p_temp, &mld_pon_otag_vlan, 2);
    p_temp += 2;
    len +=2;
    
    memcpy(p_temp, data_buf + ether_header_len, *data_len - ether_header_len);
    
    memcpy(data_buf, data_temp, len );
    
    *data_len = len;

    MLD_DEBUG("data len = %d",len);
    
    return TRUE;
}


int ts_mld_del_packet_vlan(uint8 *data_buf, uint32 *data_len)
{
    uint8 data_temp[MAX_MLD_DATA_SIZE] = {0};
    uint8 *p = NULL;
    
    uint8 len = *data_len;
    uint8 ether_header_len = sizeof(struct  ether_header);
    
    if((len >= MAX_MLD_DATA_SIZE) || (NULL == data_buf)){
        print_err("==>Error, mld del pkt vlan fail.");
        return FALSE;
    } 
    
    p = data_buf;
    memcpy(data_temp, data_buf, ether_header_len);
    p += ether_header_len;
    
    if( (0x81==data_buf[12] && 0x00==data_buf[13]) || 
        (0x88==data_buf[12] && 0xa8==data_buf[13]) ){
        p += 4;
        len -= 4;
        
        if( (0x81==data_buf[16]) && (0x00==data_buf[17])  ){
          p += 4;
          len -= 4;
        }       
    }
    
    memcpy(data_temp + ether_header_len, p ,len - ether_header_len);

    memset(data_buf, 0, *data_len);
    memcpy(data_buf, data_temp, len );
    
    *data_len = len;

    MLD_DEBUG("data len = %d",len);
    
    return TRUE;
}

#endif


//////////////////////////////////ts////////////////////////////////////////////
int ts_mld_sw_core_tx_api(int phy_portId, unsigned char *pkt_data, int len, UINT16 vlanId, UINT8 pri, UINT8 del_tag)
{
    int rv = 0;
    bcm_pkt_t pkt;
    enet_hdr_t *ep = NULL;
    int pktSize;

    bcm_pkt_t_init(&pkt);
    pktSize = len;

    pkt.alloc_ptr = (uint8 *)soc_cm_salloc(TS_UNIT, pktSize, "TX"); 
    if (pkt.alloc_ptr == NULL) {        
        print_err("==>[Error]: Could not alloc tx buffer. Memory error.\r\n");    
        return ERR_MEMORY;
    }
    else{
        pkt._pkt_data.data = pkt.alloc_ptr;        
        pkt.pkt_data = &pkt._pkt_data;        
        pkt.blk_count = 1;        
        pkt._pkt_data.len = pktSize;
    }
    memset(pkt.pkt_data[0].data, 0, pkt.pkt_data[0].len);        
    ep = (enet_hdr_t *)(pkt.pkt_data[0].data);
    
    pkt.flags &= ~BCM_TX_CRC_FLD;    
//    pkt.flags |= BCM_TX_CRC_REGEN; 
    pkt.flags |= BCM_TX_CRC_APPEND;

 
    if(0 == vlanId){    //untag
        pkt.flags |= BCM_PKT_F_NO_VTAG; 
    }
    else{   //tag
        ep->en_tag_ctrl = soc_ntohs(VLAN_CTRL(pri, 0, vlanId));        
        ep->en_tag_len  = soc_ntohs(pktSize);        
        ep->en_tag_tpid = soc_ntohs(0x8100);
    }
    
    BCM_PBMP_PORT_SET(pkt.tx_pbmp, phy_portId);
    
    if(1 == del_tag){    //untag
        MLD_DEBUG(">>>>>>>delete tag");
        BCM_PBMP_PORT_SET(pkt.tx_upbmp, phy_portId);
    }    

    memcpy(pkt.pkt_data[0].data, pkt_data, pktSize);
    
    rv = bcm_tx(TS_UNIT, &pkt, NULL);
    if(rv != 0){
        print_err("==> bcm_tx fail, phy_portId = %d, vlan_id = %d, pktSize = %d, rv = %d!", phy_portId, vlanId, pktSize, rv);
    }
    soc_cm_sfree(TS_UNIT, pkt.alloc_ptr);
    
    return rv; 
}



/*delete 0x8100 & 0x88a8 field*/
int ts_mld_pkt_del_vlan(uint8 *data_buf, uint32 *data_len)
{
    uint8 *pbuf = NULL, *pbuf_out = NULL;
    uint8 data_out[MAX_MLD_DATA_SIZE] = {0};
    uint32 len_temp = 0;

    
    if(NULL == data_buf || NULL == data_len ){
        print_err("==>Error, delete packet vlan fail.");
        return FALSE;
    } 
    
    pbuf = data_buf;
    pbuf_out = data_out;
    len_temp = *data_len;
    
    memcpy(pbuf_out, pbuf, 12);// mac
    pbuf += 12;
    pbuf_out += 12;
    
    if( (0x81==data_buf[12] && 0x00==data_buf[13]) || 
        (0x88==data_buf[12] && 0xa8==data_buf[13]) ){          
        pbuf +=4;
        len_temp -= 4;
        
        if( (0x81==data_buf[16]) && (0x00==data_buf[17]) ){
            pbuf +=4;
            len_temp -= 4;
        }        
    }
    
    memcpy(pbuf_out, pbuf, len_temp-12);
    memcpy(data_buf, data_out, len_temp);
    *data_len = len_temp;
   
    return TRUE;
}

/*delete gem field*/
uint32 ts_mld_pkt_del_gem(uint8 *data_buf, uint32 *data_len)
{
    uint8 *pbuf = NULL, *pbuf_out = NULL;
    uint8 data_out[MAX_MLD_DATA_SIZE] = {0};
    uint32 len_temp = 0;
    
    if(NULL == data_buf || NULL == data_len ){
        print_err("==>Error, delete packet gem fail.");
        return FALSE;
    } 
    
    pbuf = data_buf;
    pbuf_out = data_out;
    len_temp = *data_len;
    
    memcpy(pbuf_out, pbuf, 12);// mac
    pbuf += 12;
    pbuf_out += 12;
    
    if( 0x92==data_buf[12] && 0x00==data_buf[13]){
        pbuf +=4;
        len_temp -= 4;
    }
    
    memcpy(pbuf_out, pbuf, len_temp-12);
    memcpy(data_buf, data_out, len_temp);
    *data_len = len_temp;
    
    return TRUE;
}


/*delete gem field*/
uint32 ts_mld_pkt_add_gem(uint8 *data_src, uint32 *data_len, uint8 *data_dst)
{
    uint8 *psrc = NULL, *pdst = NULL;
    uint32 len_temp = 0;
    
    if( (NULL == data_src)  || (NULL == data_dst) || NULL == data_len ){
        print_err("==>Error, add packet gem fail.");
        return FALSE;
    } 
    
    psrc = data_src;
    pdst = data_dst;
    len_temp = *data_len;
    
    memcpy(pdst, psrc, 12);// mac
    psrc += 12;
    pdst += 12;

    memset(pdst++, 0x92, 1);
    memset(pdst++, 0x00, 1);
    memset(pdst++, 0x0f, 1);
    memset(pdst++, 0xff, 1);     
    len_temp += 4;
    
    memcpy(pdst, psrc, len_temp-12);
    *data_len = len_temp;
    
    return TRUE;
}


void ts_mld_dump_packet(int level, const unsigned char *buf, int n)
{
    int i, j;
		printf("\r\n");

//    if (level > log_level)
//        return;
    
    for (i = 0; i < n; i += 16) {
        for (j = 0; j < 16 && i + j < n; j++)
            printf(" %02x", buf[i + j]);
        printf("\n");
    }
    printf("\r\n");
    fflush(stdout);
}

char* ts_mld_convert_ipv6_mca_to_mac(struct in6_addr *mca, char *mac_str)
{
	if(NULL == mca || NULL == mac_str)
	{
		return NULL;
	}
	
    mac_str[0] = 0x33;
    mac_str[1] = 0x33;
    mac_str[2] = mca->s6_addr[12];
    mac_str[3] = mca->s6_addr[13];
    mac_str[4] = mca->s6_addr[14];
    mac_str[5] = mca->s6_addr[15];

    return mac_str;
}


/*
 * Check the ICMPv6 message for MLD's or ICMP echo requests
 *
 * intn     = The interface we received this packet on
 * packet   = The packet, starting with IPv6 header
 * len      = Length of the complete packet
 * data     = the payload
 * plen     = Payload length (should match up to at least icmpv6
 */
void ts_mld_l4_ipv6_icmpv6(const mld_mvlan_conf_s *mld_conf, mld_interface_s *mld_if, struct ip6_hdr *iph,
        const uint16_t len, struct icmp6_hdr *icmpv6, const uint16_t plen) 
{
    uint16_t csum;
    char ip6_addr[INET6_ADDRSTRLEN] = {0};
    
    /* Increase ICMP received statistics */
//  g_conf->stat_icmp_received++;
    mld_if->stat_icmp_received++;

    /*
     * We are only interrested in these types
     * Saves on calculating a checksum and then ignoring it anyways
     */
    if (   icmpv6->icmp6_type != ICMP6_MEMBERSHIP_REPORT 
        && icmpv6->icmp6_type != ICMP6_MEMBERSHIP_REDUCTION 
        && icmpv6->icmp6_type != ICMP6_V2_MEMBERSHIP_REPORT 
        && icmpv6->icmp6_type != ICMP6_V2_MEMBERSHIP_REPORT_EXP
        && icmpv6->icmp6_type != ICMP6_MEMBERSHIP_QUERY ) 
    {
        print_debug("Ignoring ICMPv6: %s (%u), %s (%u) received on %s",
                icmpv6_type(icmpv6->icmp6_type), icmpv6->icmp6_type,
                icmpv6_code(icmpv6->icmp6_type, icmpv6->icmp6_code),
                icmpv6->icmp6_code, mld_if->name);
        return;
    }

    /*query should be from ge/xge, if it is upstream(from pon), Ignore!
        report/reduction should be from pon, if it is downstream(from ge), Ignore!*/
    if( (ICMP6_MEMBERSHIP_QUERY == icmpv6->icmp6_type && mld_if->upstream)
        ||
        (ICMP6_MEMBERSHIP_QUERY != icmpv6->icmp6_type && !mld_if->upstream)
        )
    {
        MLD_DEBUG("Received ICMPv6 %s on unexpected port : %s, Ignore!\n",icmpv6_type(icmpv6->icmp6_type), mld_if->name);
        return;
    }

    /*convert ipv6 addr to ascii string add by Vincent*/
    inet_ntop(AF_INET6,&iph->ip6_src, ip6_addr, INET6_ADDRSTRLEN);

    if (!(IN6_IS_ADDR_LINKLOCAL(&iph->ip6_src))) {
        print_warn("non-LinkLocal MLD from %s received on %s", ip6_addr, mld_if->name);
        /*comment by Vincent 20190908 ,
         I found that my PC's IPV6 addr is 
         fd40:16db:bb99:0000:0000:0000:0000:0374,
         but it is block by here, why?*/
        //return;
    }   

    print_debug("Received ICMPv6: %s (%u), from %s on %s\n",
            icmpv6_type(icmpv6->icmp6_type), icmpv6->icmp6_type, 
            ip6_addr,
            mld_if->name);

    /* Save the checksum */
    csum = icmpv6->icmp6_cksum;
    /* Clear it temporarily */
    icmpv6->icmp6_cksum = 0;

    /* Verify checksum */
    icmpv6->icmp6_cksum = ipv6_checksum(iph, IPPROTO_ICMPV6, (uint8_t *) icmpv6, plen);
    if (icmpv6->icmp6_cksum != csum) {
        print_debug(
                "CORRUPT->DROP (%s): Received a ICMPv6 %s (%u) with wrong checksum (%x vs %x)",
                mld_if->name, icmpv6_type(icmpv6->icmp6_type),
                icmpv6->icmp6_type, 
                icmpv6_code(icmpv6->icmp6_type,icmpv6->icmp6_code), 
                icmpv6->icmp6_code,
                icmpv6->icmp6_cksum, csum);
    }   

    if(MLD_MODE_SNOOPING ==  mld_conf->mode)
    {
        switch(icmpv6->icmp6_type)
        {
            case ICMP6_MEMBERSHIP_QUERY:
                ts_mld_snooping_query(mld_if, iph, len, (struct mld2_query *) icmpv6, plen);              
                break;
                
            case ICMP6_MEMBERSHIP_REPORT:
                ts_mld_snooping_report_v1(mld_if, iph, len, (struct mld1 *)icmpv6, plen);             
                break;
            case ICMP6_V2_MEMBERSHIP_REPORT:
    //          case ICMP6_V2_MEMBERSHIP_REPORT_EXP:
                ts_mld_snooping_report_v2(mld_if, iph, len, (struct mld2_report *) icmpv6, plen);             
                break;
            case ICMP6_MEMBERSHIP_REDUCTION:
                ts_mld_snooping_reduction(mld_if, iph, len, (struct mld1 *) icmpv6, plen);                
                break;
                
            default:
                break;
        }
        
    }
    else if(MLD_MODE_PROXY ==  mld_conf->mode)
    {
        switch(icmpv6->icmp6_type)
        {
            case ICMP6_MEMBERSHIP_QUERY:
                ts_mld_proxy_query(mld_if, iph, len, (struct mld2_query *) icmpv6, plen);               
                break;
                
            case ICMP6_MEMBERSHIP_REPORT:
                ts_mld_proxy_report_v1(mld_if, iph, len, (struct mld1 *)icmpv6, plen);              
                break;
            
            case ICMP6_V2_MEMBERSHIP_REPORT:
    //          case ICMP6_V2_MEMBERSHIP_REPORT_EXP:
                ts_mld_proxy_report_v2(mld_if, iph, len, (struct mld2_report *) icmpv6, plen);              
                break;
            
            case ICMP6_MEMBERSHIP_REDUCTION:
                ts_mld_proxy_reduction(mld_if, iph, len, (struct mld1 *) icmpv6, plen);             
                break;
                
            default:
                break;
        }   
    }
    else
    {
        MLD_DEBUG("Unknow MLD Mode ");
        return ;
    }
        
    return;
}


/*Add by Vincent 20090809*/
void ts_mld_l3_ipv6(const     mld_mvlan_conf_s *mld_conf, mld_interface_s *mld_if, struct ip6_hdr *iph, const uint16_t len) {
    struct ip6_ext *ipe;
    uint8_t ipe_type;
    uint16_t plen;
    uint32_t l;

    /*
     * Destination must be multicast
     * We don't care about unicast destinations
     * Those are handled by the OS itself hopefully ;)
     */
    if (!IN6_IS_ADDR_MULTICAST(&iph->ip6_dst)) {
         printf("Address is not multicast!\n"); 
        return;
    }
    
    /*to-confirm:1, Should we check if the source is linklocal/global?*/
#if 0
    /* Source should not be us (linklocal/global) */
    if (memcmp(&iph->ip6_src, &intn->linklocal, sizeof(iph->ip6_dst)) == 0
            || memcmp(&iph->ip6_src, &intn->global, sizeof(iph->ip6_dst)) == 0) {
        print_debug("Skipping packet from own host on %s\n", intn->name);
        return;
    }
#endif
    
    /* Save the type of the next header */
    ipe_type = iph->ip6_nxt;
    /* Step to the next header */
    ipe = (struct ip6_ext *) (((char *) iph) + sizeof(*iph));
    plen = ntohs(iph->ip6_plen);

    /* Skip the headers that we know */
    while (ipe_type == IPPROTO_HOPOPTS || ipe_type == IPPROTO_ROUTING
            || ipe_type == IPPROTO_DSTOPTS || ipe_type == IPPROTO_AH) {
        /* Save the type of the next header */
        ipe_type = ipe->ip6e_nxt;

        /* Step to the next header */
        l = ((ipe->ip6e_len * 8) + 8);
        plen -= l;
        ipe = (struct ip6_ext *) (((char *) ipe) + l);

        /* Check for corrupt packets */
        if ((char *) ipe > (((char *) iph) + len)) {
            print_debug(
                    "CORRUPT->DROP (%s): Header chain beyond packet data\n",
                    mld_if->name);
            return;
        }
    }

    /* Check for ICMP */
    if (ipe_type == IPPROTO_ICMPV6) {
        /* Take care of ICMPv6 */
        ts_mld_l4_ipv6_icmpv6(mld_conf, mld_if, iph, len, (struct icmp6_hdr *) ipe, plen);
        return;
    }

    return;
}


/*
 * void mld_timer(mld_global_config* mld)
 *
 * Decrement timers and handle whatever has to be done when one expires
 */
void
ts_mld_timer()
{
    mld_interface_s *mld_if;
    struct listnode *ln;
    mld_mvlan_conf_s * mld_conf;
    int mld_mode;
    
    LIST_LOOP(ts_g_mld_if, mld_if, ln)
    {
        if(mld_if)
        {           
            mld_conf = mld_mvlan_conf_lookup_by_vlan(mld_if->vlan);
            if(!mld_conf)
                continue;

            mld_mode = mld_conf->mode;
            
            /*the interface is querier when the mode is PROXY*/
            if(mld_if->isquerier)
            {
                /*send query*/
                ts_mld_if_timer(mld_if);
            }

            /*deal with group timer here*/
            ts_mld_group_timer(mld_if,mld_mode);
        }

        /*what is this for???*/
//      if(IGMP_MODE_PROXY == igmp_mode){
//          /*handle scheduled query*/
//          send_sh_query(igmprt,ifp);
//      }       
    }   

    return 0;
}



/*
 * void* mld_timer_thread(void* arg)
 *
 * The thread that deals with the timer 
 */
void*
ts_mld_timer_thread(void* arg)
{
    mld_global_config_s* mldrt = (mld_global_config_s*) arg;

    while (1) {
        if(!mld_global_control_get()){
            time_wait(TIME_DELAY_1S*2);
        }
        else{
            while (mldrt->mld_thr_timer){            
                ts_mld_timer();
                /* Should be changed to take care of drifting */
                usleep(1000000);
            }
         
            pthread_exit(NULL);
            return NULL;
        }
    }
}


int ts_mld_recvfrom(uint8 *buf, int bufsize)
{
    int length,temp_length;
    uint8 buffer[MAX_MSGBUFSIZE];   
    
    uint8   flag_gem = 0;
    uint16  vlan_num = 0;
    uint16  inner_vlan = 0;        //inter_vlan
    uint16  outer_vlan = 0;        //outer_vlan
    uint16  outermost_vlan = 0;    //outermost_vlan
    uint16  vlan_id;
    
    ts_mld_vlan_header *pvlan = NULL;
    uint16 ip_type = 0;
    struct ip6_hdr * ipv6_h = NULL;

    mld_data_info_entry mld_info;

    mld_interface_s *mld_if;
    mld_interface_s mld_port;
    
    if(NULL==buf){
        print_err("buf = NULL\n");
        return 0;
    }
    
    //receive packets from queue
    length = mld_common_queue_receive(buf, &bufsize, &mld_info);
    if(length <= 0){
        print_err("==>[Error] mld_common_queue_receive fail, length = %d!", length);
        return ERR_EXIT;
    }

    /*what is the max mld size?*/   
    if(length >=MAX_MLD_DATA_SIZE){
        print_err("Error : MLD commonqueue receive data length is too long!");
//        return ERR_EXIT;
    }

    memcpy(buffer, buf, length);

    //check vlan number
    if(FALSE == ts_igmp_check_vlan(buffer, &vlan_num, &outermost_vlan, &outer_vlan, &inner_vlan, &flag_gem)){
        return ERR_EXIT;
    }

    /*parse the port*/
    memset(&mld_port, 0, sizeof(mld_interface_s));
    if(ts_mld_if_parse_phy_port(mld_info.phy_port, outermost_vlan, &mld_port) < 0)
    {
        print_err("parse port from packet failed, exit!");
        return ERR_EXIT;
    }
    
    MLD_DEBUG("\r\n\n======================>>>>>>Receive MLD Packet From Phy Port %d (Name = %s PON ID = %d, ONU ID = %d) : length = %d, vlan_num = %d, outermost_vlan = %d, outer_vlan = %d, inner_vlan = %d",
                mld_info.phy_port,mld_port.name,mld_port.pon_id, mld_port.onu_id,   
                length,
                vlan_num, outermost_vlan, outer_vlan, inner_vlan);
                
    ts_mld_dump_packet(LOG_DEBUG, (uint8*)buffer, length);
    
    /*to-confirm:find the vlan according to the group addr????????????????????????????????????????????????????????????*/
    vlan_id = outer_vlan;
    
    /*get the mvlan conf*/
    mld_mvlan_conf_s *mld_mvlan = NULL;
    mld_mvlan = mld_mvlan_conf_lookup_by_vlan(vlan_id);
    if(NULL == mld_mvlan)
    {
        print_err("mld mcvlan configuration [vlan = %d ] not exists.", vlan_id);
        return ERR_EXIT;
    }

    /*find the interface*/
    mld_if = ts_mld_if_find_by_vlan(vlan_id);
    if(NULL == mld_if)
    {
        MLD_DEBUG("interface [vlan = %d ] not exists.\n", vlan_id);
        return ERR_EXIT; 
    }   
    
    /**/
    mld_if->mld_buf = buffer;   
    mld_if->buf_size = length;  
    mld_if->vlan_num = vlan_num;
    mld_if->inner_vlan = inner_vlan;
    mld_if->outer_vlan = outer_vlan;
    mld_if->outermost_vlan = outermost_vlan;
    mld_if->flag_gem = flag_gem;
    
    mld_if->upstream = mld_port.upstream;
    mld_if->phy_port = mld_port.phy_port;
    mld_if->pon_id = mld_port.pon_id;
    mld_if->onu_id = mld_port.onu_id;
    strcpy(mld_if->name, mld_port.name);

    /*is this ipv6 packet ? */
    temp_length = sizeof(struct ether_header) + 4*(vlan_num-1);
    pvlan = (ts_mld_vlan_header*)(buffer + temp_length);// move to the last vlan filed
    ip_type = htons(pvlan->next_type);//this sytem is little-endian

    if(ip_type != 0x86dd)
    {
        print_err("ip_type = %d, it is not ipv6 packets, do nothing.\r\n",ip_type);
        return ERR_EXIT;
    }   

    /*move to the ipv6 header*/
    temp_length = sizeof(struct ether_header) + 4*vlan_num;
    ipv6_h = (struct ip6_hdr *)(buffer + temp_length);
    length -= temp_length;
    
    ts_mld_l3_ipv6(mld_mvlan, mld_if, ipv6_h, length);
    
    return length;
}



/*
 * void* mld_input_thread(void* arg)
 *
 * Wait on all interfaces for packets to arrive
 */
void*
ts_mld_input_thread(void* arg)
{
    mld_global_config_s* mldrt = (mld_global_config_s*) arg;
    //igmp_interface_t* ifp = NULL, buffer;
    uint8 buff[MAX_MSGBUFSIZE];
    int length = MAX_MSGBUFSIZE/2;  
    int n;

    /* Wait for data */
    while(1){
        if(!mld_global_control_get()){
            time_wait(TIME_DELAY_100MS);
            continue;
        }
   
        n=0;
        memset(buff, 0x00, MAX_MSGBUFSIZE);
        n = ts_mld_recvfrom(buff, length);
        if(n <= 0){
            time_wait(TIME_DELAY_10MS);
            continue;
        }             
       
        if (n <= sizeof(struct ip)){
            time_wait(TIME_DELAY_10MS);
            continue;
        } 

    }

    print_err("Error : ts_mld_input_thread quit!\r\n");
    return NULL;
}




/*
 * void mld_start
 *
 * Start the threads of the mld 
 */
void
ts_mld_start(mld_global_config_s* mld_conf)
{
    int err;

    /* Return if already running */
    if (mld_conf->mld_running)
        return;
    
    /* Create and start the timer handling (thread) */
    mld_conf->mld_flag_timer = 1;
    mld_conf->mld_thr_timer = (pthread_t)NULL;    
    if ((err = pthread_create(&mld_conf->mld_thr_timer, NULL, 
        ts_mld_timer_thread, (void*) mld_conf)) != 0)
        print_err("couldn't start timer thread\n");

    printf("ts_mld_timer_thread create OK..\r\n");


    /* Create and start input handling (thread) */
    mld_conf->mld_flag_input = 1;
    mld_conf->mld_thr_input = (pthread_t)NULL;
    if ((err = pthread_create(&mld_conf->mld_thr_input, NULL, 
        ts_mld_input_thread, (void*) mld_conf)) != 0)
        print_err("couldn't start input thread\n");
    
    printf("ts_mld_input_thread create OK..\r\n");
    
    mld_conf->mld_running = 1;
}



