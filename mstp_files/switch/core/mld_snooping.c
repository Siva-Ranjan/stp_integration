/*
* FileName:         mld_snooping.c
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
//extern switch_mng g_switch_data;

#if 0

int ts_mld_snooping_send_to_pon(const mld_mvlan_conf_s *mld_conf, mld_interface_s *mld_if)
{	
    int rv, index;
    char sh_cmd[MLD_SH_CMD_SIZE_MAX]={0}, data_str[MLD_SND_DATA_SIZE_MAX]={0}, tmp_str[16]={0};
    char PortBitMap_str[128]={0}, UntagBitMap_str[128]={0};
	uint8 *p_data = NULL;
    uint32 data_len = 0;    
    unsigned short port = 0; 
    
//    unsigned long  cksum;    
    int   port_tag = -1;    //TRUE IS TAG/FALSE IS UNTAG

	/**/
	if(mld_if->buf_size > MAX_MLD_DATA_SIZE)
	{	
		print_err("mld buf size is larger than %d",MAX_MLD_DATA_SIZE);
		return FALSE;
	}

	/*construct data str*/
	//memcpy(data_buf,mld_if->mld_buf,mld_if->buf_size);
	p_data = mld_if->mld_buf;
	data_len = mld_if->buf_size - 4;///minus 4 bytes of FCS
	
	/*format data to string*/
	for(index = 0; index < data_len; )
	{
		if(index == 12)
		{
			/* insert pon otag 0x9200*/
			sprintf(tmp_str, "%04x%04x", 0x9200,0x0fff);
			strcat(data_str, tmp_str);
			
			/*strip vlan 0x8100 & 0x88a8*/
			if(mld_if->vlan_num != 0)
			{
				index += mld_if->vlan_num * 4;// skip vlan field(0x8100 & 0x88a8)				
				continue;
			}			
		}	
		
		sprintf(tmp_str, "%02x", *(p_data + index));
		strcat(data_str, tmp_str);
		index++;
	}	

	data_len = data_len + 4 - (mld_if->vlan_num * 4);

	/*fill with 0x00 to at least 64 bytes*/
	if(data_len < 64)
	{
		for(index = 0; index < (64-data_len); index++){
			sprintf(tmp_str, "%02x", 0x00);
			strcat(data_str, tmp_str);
		}
		data_len = 64;
	}
	
	MLD_DEBUG("port_flag = 0x%x",mld_conf->port_flag);
	for(port = MLD_PON_MIN; port <= MLD_PON_MAX; port++)
	{
		//check  port status
		if( !ts_mld_get_port_status(mld_conf->port_flag, port) )// this pon port is not ready
		{
			//MLD_DEBUG("pon port[%d] [%s] is not ready, don't sent packet to it",port, prt_str);
			continue;
		}
		
		/*add port to prt_str, delimited with ","*/
		strcat(PortBitMap_str, port_str[port -1]);
		strcat(PortBitMap_str,",");
		
		MLD_DEBUG("PortBitMap_str = \"%s\" ",PortBitMap_str);
	}

	if(0 == strlen(PortBitMap_str))
	{
		MLD_DEBUG("no pon port to send !");
		return TRUE;
	}

	/*no pon port is to untag*/
	strcpy(UntagBitMap_str,"none");
		
	/*delete the last "," */
	if(PortBitMap_str[strlen(PortBitMap_str) - 1] == ',')
		PortBitMap_str[strlen(PortBitMap_str) - 1] = '\0';

	/*send packet here*/
	memset(sh_cmd,0x00,sizeof(sh_cmd));
	sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=%s UntagBitMap=%s DATA=%s Length=%d VLantag=%d", 
					PortBitMap_str, UntagBitMap_str, data_str, data_len, mld_if->vlan);
	
	MLD_DEBUG("cmd = %s\r\n\n\n",sh_cmd);
	
	rv = sh_process_command(0, sh_cmd);
	if(RT_OK != rv){	
		print_err("Error : rv=%d", rv); 
		return rv;
	}	

	return TRUE;

}

int ts_mld_snooping_send_to_ge(const mld_mvlan_conf_s *mld_conf, mld_interface_s *mld_if)
{	
    int rv, index;
    char sh_cmd[MLD_SH_CMD_SIZE_MAX]={0}, data_str[MLD_SND_DATA_SIZE_MAX]={0}, tmp_str[16]={0};
    char PortBitMap_str[128]={0}, UntagBitMap_str[128]={0};
	uint8 *p_data = NULL;
    uint32 data_len = 0;    
    unsigned short port = 0; 
    
//    unsigned long  cksum;    
//    int   port_tag = -1;    //TRUE IS TAG/FALSE IS UNTAG

	/**/
	if(mld_if->buf_size > MAX_MLD_DATA_SIZE)
	{	
		print_err("mld buf size is larger than %d",MAX_MLD_DATA_SIZE);
		return FALSE;
	}

	/*construct data str*/
	//memcpy(data_buf,mld_if->mld_buf,mld_if->buf_size);
	p_data = mld_if->mld_buf;
	data_len = mld_if->buf_size - 4;///minus 4 bytes of FCS
	
	/*format data to string*/
	for(index = 0; index < data_len; )
	{
		if(index == 12)
		{	
			/*strip vlan 0x9200*/
			if(mld_if->outermost_vlan != 0)
			{
				index +=  4;	
				continue;
			}	
		}	
		
		sprintf(tmp_str, "%02x", *(p_data + index));
		strcat(data_str, tmp_str);
		index++;
	}	

	data_len = data_len - 4;

	/*fill with 0x00 to at least 64 bytes*/
	if(data_len < 64)
	{
		for(index = 0; index < (64-data_len); index++){
			sprintf(tmp_str, "%02x", 0x00);
			strcat(data_str, tmp_str);
		}
		data_len = 64;
	}

	MLD_DEBUG("port_flag = 0x%x", mld_conf->port_flag);
	for(port = MLD_GE_LOGIC_MIN; port <= MLD_XGE_LOGIC_MAX; port++)
	{
		//check port status and get port str	
		if( !ts_mld_get_port_status(mld_conf->port_flag, port) )// this pon port is not ready
		{
			continue;
		}
		
		/*check port vlan configuration*/
		if( !oltport_is_member(port,g_switch_data.vlan.vlan_tab[mld_if->vlan-1].tagged_pbmp))
		{
			MLD_DEBUG("Port[%d] is not configured in the vlan[%d].",port, mld_if->vlan);
			continue;
		}

		/*add port to PortBitMap_str, delimited with ","*/
		strcat(PortBitMap_str,port_str[port -1]);
		strcat(PortBitMap_str,",");

		/*add untag port to UntagBitMap_str, delimited with ","*/
		if(oltport_is_member(port,g_switch_data.vlan.vlan_tab[mld_if->vlan-1].untagged_pbmp))
		{
			strcat(UntagBitMap_str,port_str[port -1]);
			strcat(UntagBitMap_str,",");
		}
		
		MLD_DEBUG("PortBitMap_str = \"%s\" , UntagBitMap_str = \"%s\" ", PortBitMap_str, UntagBitMap_str);
	}

	if(0 == strlen(PortBitMap_str))
	{
		MLD_DEBUG("no ge/xge port to send !");
		return TRUE;
	}

	/*no ge/xge port is to untag*/
	if(0 == strlen(UntagBitMap_str))
		strcpy(UntagBitMap_str,"none");
		
	/*delete the last "," */
	if(PortBitMap_str[strlen(PortBitMap_str) - 1] == ',')
		PortBitMap_str[strlen(PortBitMap_str) - 1] = '\0';
		
	if(UntagBitMap_str[strlen(UntagBitMap_str) - 1] == ',')
		UntagBitMap_str[strlen(UntagBitMap_str) - 1] = '\0';		
	
	/*send packet here*/
	memset(sh_cmd,0,sizeof(sh_cmd));
	sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=%s UntagBitMap=%s DATA=%s Length=%d VLantag=%d", 
					PortBitMap_str, UntagBitMap_str, data_str, data_len, mld_if->vlan);
	
	MLD_DEBUG("cmd = %s\r\n\n\n",sh_cmd);
	
	rv = sh_process_command(0, sh_cmd);
	if(RT_OK != rv){	
		print_err("Error : rv=%d", rv); 
		return rv;
	}

	return TRUE;

}

#endif

#if 0
int ts_mld_snooping_send_packet(mld_interface_s *mld_if)
{	
    int rv, index;
    char sh_cmd[MLD_SH_CMD_SIZE_MAX]={0}, data_str[MLD_SND_DATA_SIZE_MAX]={0}, tmp_str[16]={0};
    char PortBitMap_str[128]={0}, UntagBitMap_str[128]={0};
	uint8 *p_data = NULL;
    uint32 data_len = 0;    
    unsigned short port = 0; 
    int data_len_ts = 0;

	int phy_port;
	unsigned long long portbmp = 0;
	unsigned long long ut_portbmp = 0;

	if(NULL == mld_if )
		return;	

	mld_mvlan_conf_s * mld_conf = mld_mvlan_conf_lookup_by_vlan(mld_if->vlan);
	if(NULL == mld_conf)
	{	
		print_err("mld_conf [vlan = %d] not exist!\r\n", mld_if->vlan);
		return;
	}
    
	/**/
	if(mld_if->buf_size > MAX_MLD_DATA_SIZE)
	{	
		print_err("mld buf size is larger than %d",MAX_MLD_DATA_SIZE);
		return FALSE;
	}

	/*construct data str*/
	p_data = mld_if->mld_buf;
	data_len = mld_if->buf_size - 4;///minus 4 bytes of FCS
	
	/*format hex to string*/
	for(index = 0; index < data_len; )
	{
		if(index == 12)
		{	
			/*if this packet is send to ge/xge, strip vlan 0x9200*/		
			if(mld_if->upstream)
			{
				if(mld_if->outermost_vlan != 0)
				{
					index +=  4;	
					data_len_ts = data_len - 4;
					continue;
				}					
			}
			else/*if this packet is send to pon, insert vlan 0x9200 and strip vlan 0x8100*/
			{
				/* insert pon otag 0x9200*/
				sprintf(tmp_str, "%04x%04x", 0x9200,0x0fff);
				strcat(data_str, tmp_str);
				data_len_ts = data_len + 4;
				
				/*strip vlan 0x8100 & 0x88a8*/
				if(mld_if->vlan_num != 0)
				{
					index += mld_if->vlan_num * 4;// skip vlan field(0x8100 & 0x88a8)		
					data_len_ts = data_len_ts - (mld_if->vlan_num * 4);
					continue;
				}	
			}	
		}	
		
		sprintf(tmp_str, "%02x", *(p_data + index));
		strcat(data_str, tmp_str);
		index++;
	}	

	/*fill with 0x00 to at least 64 bytes*/
	if(data_len_ts < 64)
	{
		for(index = 0; index < (64-data_len_ts); index++){
			sprintf(tmp_str, "%02x", 0x00);
			strcat(data_str, tmp_str);
		}
		data_len_ts = 64;
	}

	MLD_DEBUG("port_flag = 0x%x", mld_conf->port_flag);
	/*parse which port to send*/
	for(port = MLD_PON_MIN; port <= MLD_XGE_LOGIC_MAX; port++)
	{        
		if( (mld_if->upstream && port < MLD_GE_LOGIC_MIN)
			|| (!mld_if->upstream  && port > MLD_PON_MAX))
		{
			continue;
		}
		//check port status
		if( !ts_mld_get_port_status(mld_conf->port_flag, port) )// this port is not ready
		{
			continue;
		}
        phy_port = if_panel_to_sw(port);
//        MLD_DEBUG("port = %d phy_port = %d",port, phy_port);
        
		if(mld_if->upstream)
		{
			/*check port vlan configuration*/
			if(!ts_mld_port_is_vlan_member(port, mld_if->vlan))
			{
				MLD_DEBUG("Port[%d] is not configured in the vlan[%d].",port, mld_if->vlan);
				continue;
			}

			/*add untag port to UntagBitMap_str, delimited with ","*/
			if(!ts_mld_port_is_vlan_untag(port, mld_if->vlan))
			{
//				strcat(UntagBitMap_str, ts_mld_get_portbitmap_str(port));
//				strcat(UntagBitMap_str,",");
				ut_portbmp |= (0x01ULL<<phy_port);
//                ts_portbmp |= (0x01ULL<<phy_port);
//                MLD_DEBUG("ts_portbmp = 0x%llx , ts_ut_portbmp = 0x%llx  ", ts_portbmp, ts_ut_portbmp);
			}
		}		

		/*add port to PortBitMap_str, delimited with ","*/
//		strcat(PortBitMap_str, ts_mld_get_portbitmap_str(port));
//		strcat(PortBitMap_str,",");

//		phy_port = if_sw_to_panel(port);
//		portbmp |= (1<<phy_port);
//        MLD_DEBUG("port = %d phy_port = %d",port, phy_port);

        portbmp |= (0x01ULL<<phy_port);
//        ts_portbmp = ts_ut_portbmp;        
        
		MLD_DEBUG("portbmp = 0x%llx , ut_portbmp = 0x%llx  ", portbmp, ut_portbmp);
	}

//    MLD_DEBUG("q6");
    //MLD_DEBUG("ts_portbmp = 0x%llx , ts_ut_portbmp = 0x%llx  ", ts_portbmp, ts_ut_portbmp);
//	if(!ts_portbmp)
//	{
////		MLD_DEBUG("no port to send !");
//		return 0;
//	}

//	/*no port is to untag*/
//	if(0 == strlen(UntagBitMap_str))
//		strcpy(UntagBitMap_str,"none");
		
	/*delete the last "," */
//	if(PortBitMap_str[strlen(PortBitMap_str) - 1] == ',')
//		PortBitMap_str[strlen(PortBitMap_str) - 1] = '\0';
//		
//	if(UntagBitMap_str[strlen(UntagBitMap_str) - 1] == ',')
//		UntagBitMap_str[strlen(UntagBitMap_str) - 1] = '\0';		
	
	/*send packet here*/
//	memset(sh_cmd,0,sizeof(sh_cmd));
//
//	sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=0x%llx UntagBitMap=0x%llx DATA=%s Length=%d VLantag=%d", 
//					portbmp, ut_portbmp, data_str, data_len_ts, mld_if->vlan);
//    
//	MLD_DEBUG("cmd = %s\r\n\n\n",sh_cmd);
//	rv = sh_process_command(0, sh_cmd);
//	if(RT_OK != rv){	
//		print_err("Error : rv=%d", rv); 
//		return rv;
//	}

	return 0;

}
#endif

int ts_mld_snooping_send_packet(mld_interface_s *mld_if)
{	
    int rv, index;
	uint8 *p_data = NULL;
    unsigned short port = 0; 
    int send_data_len = 0;
    uint8 send_data[MAX_MLD_DATA_SIZE] = {0};
	int phy_port;
    uint8 del_tag = 0;

	if(NULL == mld_if )
		return;	

	mld_mvlan_conf_s * mld_conf = mld_mvlan_conf_lookup_by_vlan(mld_if->vlan);
	if(NULL == mld_conf)
	{	
		print_err("mld_conf [vlan = %d] not exist!\r\n", mld_if->vlan);
		return;
	}
    
	/**/
	if(mld_if->buf_size > MAX_MLD_DATA_SIZE)
	{	
		print_err("mld buf size is larger than %d",MAX_MLD_DATA_SIZE);
		return FALSE;
	}

	/*construct data str*/
	p_data = mld_if->mld_buf;
	send_data_len = mld_if->buf_size - 4;//minus 4 bytes of fcs
    
    /*if this packet is send to ge/xge, strip vlan 0x9200*/
    if(mld_if->upstream)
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

    for(port = MLD_PON_MIN; port <= MLD_XGE_LOGIC_MAX; port++)
    {        
        if( (mld_if->upstream && port < MLD_GE_LOGIC_MIN)
          || (!mld_if->upstream  && port > MLD_PON_MAX))
        {
            continue;
        }
        
        //check port status
        if( !ts_mld_get_port_status(mld_conf->port_flag, port) )// this port is not ready
        {
            continue;
        } 

        if(mld_if->upstream)
        {
            /*check port vlan configuration*/
            if(!ts_mld_port_is_vlan_member(port, mld_if->vlan))
            {
                MLD_DEBUG("Port[%d] is not configured in the vlan[%d].",port, mld_if->vlan);
                continue;
            }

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


void ts_mld_snooping_report_v1(mld_interface_s *mld_if, const struct ip6_hdr *iph,
		const uint16_t len, struct mld1 *mld1, const uint16_t plen) 
{
	struct in6_addr any;
	bool isnew;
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

	ts_mld_group_add(mld_if, &iph->ip6_src, &mld1->mca, MLD2_MODE_IS_EXCLUDE,&isnew);

	ts_mld_snooping_send_packet(mld_if);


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



void ts_mld_snooping_report_v2(mld_interface_s *mld_if, const struct ip6_hdr *iph,
		const uint16_t len, struct mld2_report *mld2r, const uint16_t plen)
{

	if(NULL == mld_if || NULL == iph || NULL == mld2r)
	return;	
    MLD_DEBUG("SSS");

	char mcaddr_str[INET6_ADDRSTRLEN], src_addr_str[INET6_ADDRSTRLEN];
	struct in6_addr *src, any;
	struct mld2_grec *grec = (struct mld2_grec *)(((char *)mld2r)+sizeof(*mld2r));
	unsigned int ngrec = ntohs(mld2r->ngrec), nsrcs = 0;
	bool isnew = false;
	int grec_index = 0;
	MLD_GROUP_ACTION group_action = 0;

	MLD_DEBUG("Received a ICMPv6 MLDv2 Report (%u) (Group Record Number: %u)\n",
			(unsigned int)mld2r->type,  ngrec);	

	if ((sizeof(*mld2r) + ngrec*sizeof(*grec)) > plen)
	{
		MLD_DEBUG("Ignoring packet with invalid Group Record Number (would exceed packet length)\n");
		return;
	}

	/* Zero out just in case */
	memset(&mcaddr_str, 0, sizeof(mcaddr_str));
	memset(&src_addr_str, 0, sizeof(src_addr_str));
	memset(&any, 0, sizeof(any));

	/*deal with all group records*/
//	while (ngrec > 0)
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

		nsrcs = ntohs(grec->grec_nsrcs);
		src = (struct in6_addr *)(((char *)grec) + sizeof(*grec));		

		/* Ignore node and link local multicast addresses */
		if ( !IN6_IS_ADDR_MULTICAST(&grec->grec_mca)
			 ||IN6_IS_ADDR_MC_NODELOCAL(&grec->grec_mca) 
			 ||IN6_IS_ADDR_MC_LINKLOCAL(&grec->grec_mca))
		{	
			MLD_DEBUG("Ignore node and link local multicast addresses %s\n", mcaddr_str);
			continue;
		}

		 MLD_DEBUG("MLDv2 Report : Group Record Address: <<<< %s >>>> %s, with	%u sources\n", 
					 mcaddr_str, 
					 mld_lookup(mld2_grec_types, grec->grec_type),
					 nsrcs); 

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
			ts_mld_group_add(mld_if, &iph->ip6_src, &grec->grec_mca, grec->grec_type,&isnew);
		}
		else if(group_action == MLD_GROUP_DEL){//block all
			ts_mld_group_del(mld_if, &iph->ip6_src, &grec->grec_mca);
		}		


		/* Next grec, also skip the auxwords */
		/*
			noted by vincent, grec_auxwords should multiple 4:
			RFC-3810
			The Aux Data Len field contains the length of the Auxiliary Data
			Field in this Multicast Address Record, in units of 32-bit words.  It
			may contain zero, to indicate the absence of any auxiliary data.		
		*/
//		grec = (struct mld2_grec *)(((char *)grec) + nsrcs*(sizeof(struct in6_addr)) + sizeof(struct mld2_grec) + (grec->grec_auxwords)*4);
//		ngrec--;
		
	}

	ts_mld_snooping_send_packet(mld_if);
	
	return;
}

void ts_mld_snooping_reduction(mld_interface_s *mld_if, const struct ip6_hdr *iph,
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
			
	ts_mld_group_del(mld_if, &iph->ip6_src, &mld1->mca);

	ts_mld_snooping_send_packet(mld_if);

	return;
}


void ts_mld_snooping_query(mld_interface_s *mld_if, const struct ip6_hdr *iph,
		const uint16_t len, struct mld2_query *mld, const uint16_t plen) 
{	
	MLD_DEBUG("Received a ICMPv6 MLD Query on %s\n", mld_if->name);
	if(NULL == mld_if || NULL == iph || NULL == mld)
		return;	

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

	ts_mld_snooping_send_packet(mld_if);

	return;
}



