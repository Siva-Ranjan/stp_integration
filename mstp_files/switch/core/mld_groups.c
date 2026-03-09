/*
* FileName:         mld_group.c
* 
* Description:      This software is licensed for use according to the terms 
*                   set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
* 
* Author:           Vincent.Zhu,  Date: 20190808
* 
*/


#include "mld.h"

#if 0

mld_group_s *
ts_mld_group_lookup(mld_interface_s *mld_if, struct in6_addr *mca)
{
	mld_group_s *group = NULL;
	for(group = mld_if->group; group; group = group->next)
	{
		if(0 == memcmp(&group->grec_mca, mca, sizeof(struct in6_addr)) )
		{
			return group;
		}
	}

	return NULL;
}

int
ts_mld_group_del(mld_interface_s *mld_if, struct in6_addr *mca)
{
	mld_group_s *group = NULL, *group_pre;
	group = ts_mld_group_lookup(mld_if,mca);

	if(NULL == group)
		return -1;
		
	// not the first node
	if(group != mld_if->group)
	{	
		/*find the one before the node to del*/
		for (group_pre = mld_if->group; 
			 group_pre->next != group; 
			 group_pre = group_pre->next) {;}
			 
		group_pre->next = group->next;
		
		MLD_DEBUG("group = %p is deleted, not the fist one",group);
			 
		//mld_interface_clear(mld_if_del);

		free(group);
		group = NULL;
		
	}
	else//mld_if_del == mld_if_first
	{
		mld_if->group = group->next;
		
		MLD_DEBUG("group = %p is deleted, the fist one",group);		
		
		free(group);
		group = NULL;
	}	
	
	return 0;
}




void ts_mld_group_record_add(const mld_mvlan_conf_s *mld_conf, mld_interface_s *mld_if, struct in6_addr	*pmca, int grec_type)
{
	char mcaddr_str[INET6_ADDRSTRLEN] = {0}, src_addr_str[INET6_ADDRSTRLEN] = {0};
	mld_group_s *group = NULL;
	int rv = 0;
	int group_id = 0;
	char mac_str[MAC_ADDR_SIZE];	
	int pon_id, onu_id;
	
	inet_ntop(AF_INET6, pmca, mcaddr_str, sizeof(mcaddr_str));
	
	MLD_DEBUG("MLD Group Record Add: Group Record Address: %s\n", mcaddr_str);	

	pon_id = mld_if->pon_id;//
	onu_id = mld_if->onu_id;
//	MLD_DEBUG("pon id = %d onu id =%d  \n", pon_id, onu_id);
	if(FALSE == mld_channel_addr_is_set(pmca, mld_if->vlan))
	{
		print_err("the group addr is not set in channels, Ignore!\r\n");
		return;
	}
	
	group = ts_mld_group_lookup(mld_if, pmca);
	if(NULL != group )
	{
		MLD_DEBUG("Group Record Address: %s is already exist in the mld if[vlan = %d]\n", mcaddr_str, mld_if->vlan);		
		
		/*if group exists, it mean the group and l2 addr is exist*/
		/*if pon port is not in the member, we add it*/
		if( FALSE == ts_mld_pon_flag_is_set(group, pon_id))
		{
			MLD_DEBUG("this port is not in the member group_id = 0x%x\n",group->group_id);
			rv = ts_mld_mcast_l2_member_port_add(group->group_id, mld_if->phy_port);
			if(0 != rv)
			{
				print_err("==>[Error] ts_mld_mcast_l2_member_port_add fail, vlan_id = %d, port=%d, rv = %d!"
											, mld_if->vlan, mld_if->phy_port, rv);

				return;
			}
		}	
		
		/*set pon port flag*/	
		ts_mld_set_pon_onu_flag(group, pon_id, onu_id);
		
		return ;
	}

	/*if the group is not exist, create and add it */

	if( NULL == (group = malloc(sizeof(mld_group_s)) ) )
	{
		MLD_DEBUG("==>[Error] allocate memory of mld_group_s failed\n");	
		return ;
	}	

	memset(group,0,sizeof(mld_group_s));
	memcpy(&group->grec_mca, pmca, sizeof(struct in6_addr));
	group->grec_type = grec_type;

	/*create group*/
	rv= ts_mld_mcast_l2_create_group(&group_id);
	if(rv){
		print_err("==>[Error] ts_mld_mcast_l2_create_group fail", rv);
		free(group);
		group = NULL;
		return;
	}

	MLD_DEBUG("ts_mld_mcast_l2_create_group group_id = 0x%x(%d)",group_id,group_id);

	/*add l2 mac entry*/
	ts_mld_convert_ipv6_mca_to_mac(pmca, mac_str);
	rv = ts_mld_mcast_l2_addr_add(mac_str, mld_if->vlan, group_id);
	if(rv){
		print_err("==>[Error] ts_mld_mcast_l2_addr_add fail", rv);
		free(group);
		group = NULL;
		return;
	}

	/*if add mac entry success, and group to the list*/
	group->group_id = group_id;
	
	/*set pon port flag*/	
	ts_mld_set_pon_onu_flag(group, pon_id, onu_id);

	/*add to the group list*/
	group->next = mld_if->group;
	mld_if->group = group;

	rv = ts_mld_mcast_l2_member_port_add(group_id, mld_if->phy_port);
	if(0 != rv)
	{
		print_err("==>[Error] ts_mld_mcast_l2_member_port_add fail, vlan_id = %d, port=%d, rv = %d!"
									, mld_if->vlan, mld_if->phy_port, rv);

		return;
	}		
	
	MLD_DEBUG("group %s is added to the mld if [vlan = %d]\n",mcaddr_str, mld_if->vlan);

	return ;
	
}


//void ts_mld_snooping_report_v1(const mld_mvlan_conf_s *mld_conf, mld_interface_s *mld_if, const struct ip6_hdr *iph,
//		const uint16_t len, struct mld1 *mld1, const uint16_t plen)
//{
//
//	/*add group here*/
//
//	
//	ts_mld_snooping_send_packet(mld_conf,mld_if);
//}


void ts_mld_group_record_del(const mld_mvlan_conf_s *mld_conf, mld_interface_s *mld_if, struct in6_addr *pmca)
{
	char mcaddr_str[INET6_ADDRSTRLEN] = {0}, src_addr_str[INET6_ADDRSTRLEN] = {0};
	mld_group_s *group = NULL;
	int rv = 0;
	int group_id = 0;
	char mac_str[MAC_ADDR_SIZE];	
	int port_flag;
	int onu_id, pon_id;
	
	inet_ntop(AF_INET6, pmca, mcaddr_str, sizeof(mcaddr_str));
	
	pon_id = mld_if->pon_id;
	onu_id = mld_if->onu_id;
	MLD_DEBUG("mcaddr_str = %s pon id = %d onu id =%d  \n",mcaddr_str, pon_id, onu_id);
	
	group = ts_mld_group_lookup(mld_if,pmca);

	if(NULL == group)
	{
		MLD_DEBUG("group %s is not exists in mld if (vlan = %d)\n",mcaddr_str, mld_if->vlan);
		return;
	}	
	
	/*unset onu*/
	ts_mld_unset_onu_flag(group, pon_id, onu_id);

	/*del pon port from the member*/
	if(0 == group->onu_flag1[pon_id-1]
		&& 0 == group->onu_flag2[pon_id-1])
	{
		rv = ts_mld_mcast_l2_member_port_del(group->group_id, mld_if->phy_port);
		if(rv)
		{
			print_err("ts_mld_mcast_l2_member_port_del failed group->group_id = 0x%x(%d)",group->group_id,group->group_id);
			return;
		}
		ts_mld_unset_pon_flag(group, pon_id);
	}

	MLD_DEBUG("onu_flag1 = %x onu_flag2 = %x port_flag = %x",
			group->onu_flag1[pon_id-1],
			group->onu_flag2[pon_id-1],
			group->port_flag);

	/*if all pon port is not in the member, delete the l2 address and group*/
	if(0 == group->port_flag)
	{
		ts_mld_convert_ipv6_mca_to_mac(pmca, mac_str);
		rv = ts_mld_mcast_l2_addr_del(mac_str, mld_if->vlan);
		if(rv != 0){
			print_err("==>[Error] ts_mld_mcast_l2_addr_del fail, mac = %02x:%02x:%02x:%02x:%02x:%02x, vlanId = %d, rv = %d!"
							, mac_str[0], mac_str[1], mac_str[2]
							, mac_str[3], mac_str[4], mac_str[5]
							, mld_if->vlan, rv);
			//return ;
		}
		
		rv = ts_mld_mcast_l2_destroy_group(group->group_id);
		if(rv != 0){
			print_err("==>[Error] ts_mld_mcast_l2_destroy_group fail, group_id = %d, rv = %d!", group_id, rv);
			return ;
		}

		ts_mld_group_del(mld_if, pmca);
	}

	return;
}
#endif

struct listnode *ts_mld_member_find_by_ponid(mld_group_s *group, int pon_id)
{
	mld_member_s *member = NULL;
	struct listnode *ln;

	if(NULL == group)
		return;
	
	LIST_LOOP(group->member, member, ln)
	{
		if(pon_id == member->pon_id)
		{
			return ln;
		}
	}
	
	return NULL;	
}


struct listnode *ts_mld_member_find(mld_group_s *group, int pon_id, int onu_id, struct in6_addr *srcaddr)
{
	mld_member_s *member = NULL;
	struct listnode *ln;

	if(NULL == group || NULL == srcaddr)
		return;	
	
	LIST_LOOP(group->member, member, ln)
	{		
		if(		pon_id == member->pon_id
			&& onu_id == member->onu_id
			&& IN6_ARE_ADDR_EQUAL(&member->addr, srcaddr)
			)
		{
			return ln;
		}
	}

//	char gp_addr[INET6_ADDRSTRLEN];
//	inet_ntop(AF_INET6, mca, gp_addr, INET6_ADDRSTRLEN);
//	MLD_DEBUG("group [mca = %s] of interface [vlan = %d] not exist!!\n",gp_addr, mld_if->vlan);

	return NULL;	
}


mld_member_s * ts_mld_member_add(mld_group_s *group, int pon_id, int onu_id, struct in6_addr *srcaddr)
{
	mld_member_s *member = NULL, *member_new;
	struct listnode *list_node = NULL;
//	struct listnode *ln;
	int pon_new = 1;
	int rv;
	
	if(NULL == group || NULL == srcaddr)
		return;	
	
	MLD_DEBUG("group=%p, group id = %d", group, group->group_id);
	
	list_node = ts_mld_member_find(group, pon_id, onu_id, srcaddr);
	if(NULL != list_node)
	{
		member = (mld_member_s *)list_node->data;
		member->refresh_time = time(NULL);
		
		MLD_DEBUG("the member already exists, refresh the time!");

		/*we don't need add member port here, 
			because if the member exist, 
			the l2 member port must be exist!*/
		#if 0	
		/*if PON is not in the member, we add it*/
		if( FALSE == ts_mld_pon_flag_is_set(group, pon_id))
		{
			MLD_DEBUG("this PON port = %d is not in the member group_id = 0x%x\n",
					pon_id, group->group_id);
			
			rv = ts_mld_mcast_l2_member_port_add(group->group_id, phy_port);
			if(0 != rv)
			{
				print_err("==>[Error] ts_mld_mcast_l2_member_port_add fail, rv = %d!", rv);
				return NULL;
			}
			
			/*set pon port flag*/	
			ts_mld_set_pon_onu_flag(group, pon_id, onu_id);				
		}
		#endif
		return member;
	}

	/*create member node*/
	if( NULL == (member_new = malloc(sizeof(mld_member_s)) ) )
	{
		print_err("==>[Error] allocate memory of mld_member_s failed\n");	
		return NULL;
	}
	
	/*this pon is fistly added to this members */		
	if(!ts_mld_member_find_by_ponid(group, pon_id))
	{
		rv = ts_mld_mcast_l2_member_port_add(group->group_id, if_panel_to_sw(pon_id));
		if(0 != rv)
		{
			print_err("==>[Error] ts_mld_mcast_l2_member_port_add fail, rv = %d!", rv);
			free(member_new);
			member_new = NULL;		
			return NULL;
		}
	}

#if 0	
	LIST_LOOP(group->member, member, list_node)
	{
		
		if(pon_id == member->pon_id)
		{
			pon_new = 0;
			MLD_DEBUG("pon_new = 0");
			break;
		}
	}

	/*this pon is new, add it to the l2 member*/
	if(pon_new)
	{		
		rv = ts_mld_mcast_l2_member_port_add(group->group_id, if_panel_to_sw(pon_id));
		if(0 != rv)
		{
			print_err("==>[Error] ts_mld_mcast_l2_member_port_add fail, rv = %d!", rv);
			free(member_new);
			member_new = NULL;		
			return NULL;
		}
	}
#endif

	memset(member_new, 0, sizeof(mld_member_s));
	member_new->pon_id = pon_id;
	member_new->onu_id = onu_id;
	memcpy(&member_new->addr, srcaddr, sizeof(struct in6_addr));
	member_new->refresh_time = time(NULL);

	/*add member node to the list*/
	MLD_DEBUG("member list = %p", group->member);
	listnode_add(group->member, (void *)member_new);

	MLD_DEBUG("add member [pon_id = %d, onu_id = %d, srcaddr=%x:%x:%x:%x, time=%d] to group id = %d, member count = %d",
				member_new->pon_id,member_new->onu_id, 
				member_new->addr.s6_addr32[0],member_new->addr.s6_addr32[1],
				member_new->addr.s6_addr32[2],member_new->addr.s6_addr32[3],
				member_new->refresh_time,
				group->group_id,
				group->member->count);

	return member_new;	
}

void ts_mld_member_del(mld_group_s *group, int pon_id, int onu_id, struct in6_addr *srcaddr)
{
	mld_member_s *member = NULL;
	struct listnode *list_node = NULL;
	int rv;

	if(NULL == group || NULL == srcaddr)
		return;		
	
	list_node = ts_mld_member_find(group, pon_id, onu_id, srcaddr);
	if(NULL == list_node)
	{
		print_err("Member NOT exists!");
		return;
	}	
	
	list_delete_node(group->member, list_node);	
	MLD_DEBUG("delete one member, member count = %d",group->member->count);

	if(!ts_mld_member_find_by_ponid(group, pon_id))
	{
		/*del pon port from the member*/
		int phy_port = if_panel_to_sw(pon_id);
		MLD_DEBUG("NO member is from the pon [pon_id = %d, phy_port = %d], delete the PON from the L2 member ", pon_id,phy_port);
		rv = ts_mld_mcast_l2_member_port_del(group->group_id, phy_port);
		if(rv)
		{
			print_err("ts_mld_mcast_l2_member_port_del failed group->group_id = 0x%x(%d)",
						group->group_id,group->group_id);
			return;
		}		
	}

	return;
}


void ts_mld_member_destroy(mld_member_s *member)
{	
	/* Free the interface group */
	if(member){
		free(member);
		member = NULL;
	}
}

void ts_mld_member_init(mld_group_s *group)
{
	if(group){	
		group->member = list_new();
		group->member->del = (void(*)(void *)) ts_mld_member_destroy;	
	}
}

#if 0 
void ts_mld_set_pon_onu_flag(mld_group_s *group, int pon_id, int onu_id)
{
	/*set pon port flag*/	
	group->port_flag |= (0x01 << pon_id-1); 
	
	/* add onu to the flag */
	if(onu_id < 64){
		group->onu_flag1[pon_id-1] |= (0x01ULL << onu_id);
	}
	else if(onu_id < 128){
		group->onu_flag2[pon_id-1] |= (0x01ULL << onu_id-64);
	}

	MLD_DEBUG("pon_id=%d, onu_id=%d: port_flag = 0x%x onu_flag1 = 0x%x  onu_flag2 = 0x%x\n",
			pon_id,onu_id,
			group->port_flag,
			group->onu_flag1[pon_id-1], group->onu_flag2[pon_id-1]);

	return;
}

void ts_mld_unset_onu_flag(mld_group_s *group, int pon_id, int onu_id)
{
	/* del onu from the flag */
	if(onu_id < 64){
		group->onu_flag1[pon_id-1] &= ~ (0x01ULL << onu_id);
	}
	else if(onu_id < 128){
		group->onu_flag2[pon_id-1] &= ~ (0x01ULL << onu_id-64);
	}

	MLD_DEBUG("pon_id=%d, onu_id=%d: port_flag = 0x%x onu_flag1 = 0x%x  onu_flag2 = 0x%x\n",
			pon_id,onu_id,
			group->port_flag,
			group->onu_flag1[pon_id-1], group->onu_flag2[pon_id-1]);	
	return;
}

void ts_mld_unset_pon_flag(mld_group_s *group, int pon_id)
{
	/*set pon port flag*/	
	group->port_flag &= ~ (0x01 << pon_id-1); 
	MLD_DEBUG("pon_id=%d: port_flag = 0x%x\n",
			pon_id, group->port_flag);		
	return;
}


bool ts_mld_pon_flag_is_set(mld_group_s *group, int pon_id)
{
	MLD_DEBUG("group->port_flag = 0x%x, pon_id = %d\n", group->port_flag, pon_id);
	
	if(0x01 ==	(group->port_flag >> pon_id-1 ) & 0x01 )
		return TRUE;

	return FALSE;
}

#endif

#if 0
void ts_mld_gp_add(mld_interface_s *mld_if, struct in6_addr *ipsrc, struct in6_addr	*pmca, int grec_type, bool *isnew)
{
	char mcaddr_str[INET6_ADDRSTRLEN] = {0}, src_addr_str[INET6_ADDRSTRLEN] = {0};
	mld_group_s *group = NULL;
	int rv = 0;
	int group_id = 0;
	char mac_str[MAC_ADDR_SIZE];	
	int pon_id, onu_id;
	
	inet_ntop(AF_INET6, pmca, mcaddr_str, sizeof(mcaddr_str));
	
	MLD_DEBUG("MLD Group Record Add: Group Record Address: %s\n", mcaddr_str);	

	pon_id = mld_if->pon_id;//
	onu_id = mld_if->onu_id;
//	MLD_DEBUG("pon id = %d onu id =%d  \n", pon_id, onu_id);
	if(FALSE == mld_channel_addr_is_set(pmca, mld_if->vlan))
	{
		print_err("the group addr is not set in channels, Ignore!\r\n");
		return;
	}
	
	group = ts_mld_gp_lookup(mld_if, pmca, NULL);
	if(NULL != group )
	{
		MLD_DEBUG("Group Record Address: %s is already exist in the mld if[vlan = %d]\n", mcaddr_str, mld_if->vlan);		
		group->refresh_time = time(NULL);
		/*if group exists, it mean the group and l2 addr is exist*/
		/*if pon port is not in the member, we add it*/
		if( FALSE == ts_mld_pon_flag_is_set(group, pon_id))
		{
			MLD_DEBUG("this port is not in the member group_id = 0x%x\n",group->group_id);
			rv = ts_mld_mcast_l2_member_port_add(group->group_id, mld_if->phy_port);
			if(0 != rv)
			{
				print_err("==>[Error] ts_mld_mcast_l2_member_port_add fail, vlan_id = %d, port=%d, rv = %d!"
											, mld_if->vlan, mld_if->phy_port, rv);
				return;
			}
		}	
		
		/*set pon port flag*/	
		ts_mld_set_pon_onu_flag(group, pon_id, onu_id);
		
		return ;
	}

	/*if the group is not exist, create and add it */
	if( NULL == (group = malloc(sizeof(mld_group_s)) ) )
	{
		MLD_DEBUG("==>[Error] allocate memory of mld_group_s failed\n");	
		return ;
	}	

	memset(group,0,sizeof(mld_group_s));
	memcpy(&group->grec_mca, pmca, sizeof(struct in6_addr));
	group->grec_type = grec_type;

	/*create l2 mcast group*/
	rv= ts_mld_mcast_l2_create_group(&group_id);
	if(rv){
		print_err("==>[Error] ts_mld_mcast_l2_create_group fail", rv);
		free(group);
		group = NULL;
		return;
	}

	MLD_DEBUG("ts_mld_mcast_l2_create_group group_id = 0x%x(%d)",group_id,group_id);

	/*add l2 mac entry*/
	ts_mld_convert_ipv6_mca_to_mac(pmca, mac_str);
	rv = ts_mld_mcast_l2_addr_add(mac_str, mld_if->vlan, group_id);
	if(rv){
		print_err("==>[Error] ts_mld_mcast_l2_addr_add fail", rv);
		free(group);
		group = NULL;
		return;
	}

	/*if add mac entry success, and group to the list*/
	group->group_id = group_id;
	
	/*set pon port flag*/	
	ts_mld_set_pon_onu_flag(group, pon_id, onu_id);	

	/*add group to the list*/
	listnode_add(mld_if->group, (void *)group);
	group->refresh_time = time(NULL);
	ts_mld_subscr_init(group);/*NOT support source NOW, 20190906*/
	ts_mld_member_init(group);

	rv = ts_mld_mcast_l2_member_port_add(group_id, mld_if->phy_port);
	if(0 != rv)
	{
		print_err("==>[Error] ts_mld_mcast_l2_member_port_add fail, vlan_id = %d, port=%d, rv = %d!"
									, mld_if->vlan, mld_if->phy_port, rv);

		return;
	}		
	
	*isnew = TRUE;
	
	MLD_DEBUG("group %s is added to the mld if [vlan = %d]\n",mcaddr_str, mld_if->vlan);

	return ;	
}


void ts_mld_gp_del(mld_interface_s *mld_if, struct in6_addr *mca)
{
	char mcaddr_str[INET6_ADDRSTRLEN] = {0}, src_addr_str[INET6_ADDRSTRLEN] = {0};
	mld_group_s *group = NULL;
	int rv = 0;
	int group_id = 0;
	char mac_str[MAC_ADDR_SIZE];	
	int port_flag;
	int onu_id, pon_id;
	
	inet_ntop(AF_INET6, mca, mcaddr_str, sizeof(mcaddr_str));	
	pon_id = mld_if->pon_id;
	onu_id = mld_if->onu_id;
	
	MLD_DEBUG("mcaddr_str = %s pon id = %d onu id =%d  \n",mcaddr_str, pon_id, onu_id);

	struct listnode * del_node;
	group = ts_mld_gp_lookup(mld_if, mca, &del_node);

	if(NULL == group)
	{
		MLD_DEBUG("group %s is not exists in mld if (vlan = %d)\n",mcaddr_str, mld_if->vlan);
		return;
	}	
	
	/*unset onu*/
	ts_mld_unset_onu_flag(group, pon_id, onu_id);

	/*del pon port from the member*/
	if(0 == group->onu_flag1[pon_id-1]
		&& 0 == group->onu_flag2[pon_id-1])
	{
		rv = ts_mld_mcast_l2_member_port_del(group->group_id, mld_if->phy_port);
		if(rv)
		{
			print_err("ts_mld_mcast_l2_member_port_del failed group->group_id = 0x%x(%d)",group->group_id,group->group_id);
			return;
		}
		ts_mld_unset_pon_flag(group, pon_id);
	}

	MLD_DEBUG("onu_flag1 = %x onu_flag2 = %x port_flag = %x",
			group->onu_flag1[pon_id-1],
			group->onu_flag2[pon_id-1],
			group->port_flag);

	/*if all pon port is not in the member, delete the l2 address and group*/
	if(0 == group->port_flag)
	{
		ts_mld_convert_ipv6_mca_to_mac(mca, mac_str);
		rv = ts_mld_mcast_l2_addr_del(mac_str, mld_if->vlan);
		if(rv != 0){
			print_err("==>[Error] ts_mld_mcast_l2_addr_del fail, mac = %02x:%02x:%02x:%02x:%02x:%02x, vlanId = %d, rv = %d!"
							, mac_str[0], mac_str[1], mac_str[2]
							, mac_str[3], mac_str[4], mac_str[5]
							, mld_if->vlan, rv);
			//return ;
		}
		
		rv = ts_mld_mcast_l2_destroy_group(group->group_id);
		if(rv != 0){
			print_err("==>[Error] ts_mld_mcast_l2_destroy_group fail, group_id = %d, rv = %d!", group_id, rv);
			return ;
		}

//		ts_mld_group_del(mld_if, pmca);
		list_delete_node(mld_if->group, del_node);

	}

	return;
}


#endif


struct listnode*
ts_mld_group_find(mld_interface_s *mld_if, struct in6_addr *mca)
{
	mld_group_s *group = NULL;
	struct listnode *ln;
	
	if(NULL == mld_if || NULL == mca)
		return;	
	
	LIST_LOOP(mld_if->group, group, ln)
	{
		if(IN6_ARE_ADDR_EQUAL(&group->grec_mca, mca))
		{
			return ln;
		}
	}

	MLD_DEBUG("group not exist!!\n");

	return NULL;	
}


void ts_mld_group_add(mld_interface_s *mld_if, struct in6_addr *ipsrc, struct in6_addr	*mca, int grec_type, bool *isnew)
{
	char mcaddr_str[INET6_ADDRSTRLEN] = {0}, src_addr_str[INET6_ADDRSTRLEN] = {0};
	mld_group_s *group = NULL;
	int rv = 0;
	int group_id = 0;
	char mac_str[MAC_ADDR_SIZE];	
	int pon_id, onu_id;
	struct listnode* list_node;

	if(NULL == mld_if || NULL == ipsrc || NULL == mca ||NULL == isnew)
		return;		
		
	inet_ntop(AF_INET6, mca, mcaddr_str, sizeof(mcaddr_str));	
	MLD_DEBUG("MLD Group Record Add: Group Record Address: %s\n", mcaddr_str);	

	pon_id = mld_if->pon_id;
	onu_id = mld_if->onu_id;
	
	if(FALSE == mld_channel_addr_is_set(mca, mld_if->vlan))
	{
		print_err("the group addr is not set in channels, Ignore!\r\n");
		return;
	}
	
	list_node = ts_mld_group_find(mld_if, mca);
	if(NULL != list_node )
	{
		group = (mld_group_s *)list_node->data;
		
		MLD_DEBUG("Group Record Address: %s is already exist in the mld if[vlan = %d]\n", 
					mcaddr_str, mld_if->vlan);

		/*refresh the time*/
		group->refresh_time = time(NULL);
		MLD_DEBUG("refresh group time to %d",group->refresh_time);

		/*add member*/
		if(NULL == ts_mld_member_add(group, pon_id, onu_id, ipsrc))
		{
			print_err("add member failed");
			return;
		}
		
		return ;
	}

	/*if the group is not exist, create and add it */
	if( NULL == (group = malloc(sizeof(mld_group_s)) ) )
	{
		MLD_DEBUG("==>[Error] allocate memory of mld_group_s failed\n");	
		return ;
	}	

	/*create l2 mcast group*/
	rv= ts_mld_mcast_l2_create_group(&group_id);
	if(rv){
		print_err("==>[Error] ts_mld_mcast_l2_create_group fail", rv);
		free(group);
		group = NULL;
		return;
	}
	MLD_DEBUG("ts_mld_mcast_l2_create_group successfully, group_id = 0x%x(%d)",group_id,group_id);

	/*add l2 mac entry*/
	ts_mld_convert_ipv6_mca_to_mac(mca, mac_str);
	rv = ts_mld_mcast_l2_addr_add(mac_str, mld_if->vlan, group_id);
	if(rv){
		print_err("==>[Error] ts_mld_mcast_l2_addr_add fail", rv);
		free(group);
		group = NULL;
		return;
	}
	
	*isnew = TRUE;
	
	memset(group,0,sizeof(mld_group_s));
	memcpy(&group->grec_mca, mca, sizeof(struct in6_addr));
	group->grec_type = grec_type;
	group->group_id = group_id;
	group->refresh_time = time(NULL);
	MLD_DEBUG("add group time to %d", group->refresh_time);


	/*it is new group, we init the member and subscriber list*/
	ts_mld_subscr_init(group);/*NOT support source NOW, 20190906*/
	ts_mld_member_init(group);
	
	MLD_DEBUG("group=%p, group id = %d, member list = %p", group, group->group_id, group->member);
	
	/*add group node to the list*/
	listnode_add(mld_if->group, (void *)group);	
	
	MLD_DEBUG("group %s is added to the mld if [vlan = %d], group count = %d\n",
		mcaddr_str, mld_if->vlan,
		mld_if->group->count);
	
	/*add member*/
	if(NULL == ts_mld_member_add(group, pon_id, onu_id, ipsrc))
	{
		print_err("add member failed");
		return;
	}

	return;	
}


void ts_mld_group_del_node(mld_interface_s *mld_if, struct listnode *list_node)
{	
	mld_group_s *group ;
	char mac_str[MAC_ADDR_SIZE];	
	int rv;

	if(NULL == mld_if || NULL == list_node)
	{
		print_err("NULL == mld_if || NULL == list_node");
		return;
	}
	
	MLD_DEBUG("there is NO member in this group, delete the group");
	
	group = (mld_group_s *)list_node->data;

	if(NULL == group)
	{
		print_err("NULL == group");
		return;
	}	
	
	ts_mld_convert_ipv6_mca_to_mac(&group->grec_mca, mac_str);
	rv = ts_mld_mcast_l2_addr_del(mac_str, mld_if->vlan);
	if(rv != 0){
		print_err("==>[Error] ts_mld_mcast_l2_addr_del fail, mac = %02x:%02x:%02x:%02x:%02x:%02x, vlanId = %d, rv = %d!"
						, mac_str[0], mac_str[1], mac_str[2]
						, mac_str[3], mac_str[4], mac_str[5]
						, mld_if->vlan, rv);
		return;
	}
	
	rv = ts_mld_mcast_l2_destroy_group(group->group_id);
	if(rv != 0){
		print_err("==>[Error] ts_mld_mcast_l2_destroy_group fail, group_id = %d, rv = %d!", group->group_id, rv);
		return;
	}
	
	/*we should delete member and subscriber list in this group 
	    before delete the group node*/
	if(group->member)
		list_delete(group->member);
	if(group->subscr)
		list_delete(group->subscr);

	MLD_DEBUG("deleting node");
	list_delete_node(mld_if->group, list_node);

	return;
}


void ts_mld_group_del(mld_interface_s *mld_if, struct in6_addr *ipsrc, struct in6_addr *mca)
{
	char mcaddr_str[INET6_ADDRSTRLEN] = {0}, src_addr_str[INET6_ADDRSTRLEN] = {0};
	mld_group_s *group = NULL;
	int rv = 0;
	char mac_str[MAC_ADDR_SIZE];	
	int port_flag;
	int onu_id, pon_id;
	struct listnode *list_node;
	
	if(NULL == mld_if || NULL == ipsrc || NULL == mca)
		return;
	
	
	inet_ntop(AF_INET6, mca, mcaddr_str, sizeof(mcaddr_str));	
	pon_id = mld_if->pon_id;
	onu_id = mld_if->onu_id;
	
	MLD_DEBUG("mcaddr_str = %s pon id = %d onu id =%d  \n",mcaddr_str, pon_id, onu_id);

	list_node = ts_mld_group_find(mld_if, mca);

	if(NULL == list_node)
	{
		MLD_DEBUG("group %s is not exists in mld if (vlan = %d)\n",mcaddr_str, mld_if->vlan);
		return;
	}	

	group = (mld_group_s *)list_node->data;

	ts_mld_member_del(group, pon_id, onu_id, ipsrc);

	/*there is NO member in the group, delete the l2 address and group*/
	if(0 == group->member->count)
	{
		/*delete here */
		ts_mld_group_del_node(mld_if, list_node);
	}

	return;
}



void ts_mld_group_del_all(mld_interface_s *mld_if)
{
	/*we have to delete all the group node and members*/
	mld_group_s *group;
	struct listnode *ln_gp, *ln_gp2;
	
	mld_member_s *member;	
	struct listnode *ln_mb, *ln_mb2;

	mld_subscr_s *subscr;	
	struct listnode *ln_sc, *ln_sc2;	

	if(NULL == mld_if)
		return;		

	LIST_LOOP2(mld_if->group, group, ln_gp, ln_gp2)
	{
		LIST_LOOP2(group->member, member, ln_mb, ln_mb2)
		{
			ts_mld_member_del(group, member->pon_id, member->onu_id, &member->addr);
			
		}LIST_LOOP2_END	

		LIST_LOOP2(group->subscr, subscr, ln_sc, ln_sc2)
		{			
			/*if there are subscriber ,you should delete they here*/
			
		}LIST_LOOP2_END

//		free(group->subscr);
		group->subscr = NULL;
			
		ts_mld_group_del_node(mld_if, ln_gp);
		
	}LIST_LOOP2_END	

	free(mld_if->group);
	mld_if->group = NULL;
	
}

void ts_mld_group_destroy(mld_group_s *group)
{
	/*delete the member and subscriber list here???*/

	/* Free the interface group */
	if(group){
		free(group);
		group = NULL;
	}
}

void ts_mld_group_init(mld_interface_s *mld_if)
{
	if(mld_if){	
		mld_if->group = list_new();
		mld_if->group->del = (void(*)(void *)) ts_mld_group_destroy;	
	}
}

void
ts_mld_group_timer(mld_interface_s *mld_if, int mld_mode)
{
	mld_group_s *group;
	mld_member_s *member;
	struct listnode *ln_gp, *ln_gp2;
	struct listnode *ln_mb, *ln_mb2;
	int interval;
	time_t time_now;
	int rv;
	char mac_str[MAC_ADDR_SIZE];	

	if(NULL == mld_if)
		return;
	
	LIST_LOOP2(mld_if->group, group, ln_gp, ln_gp2)
	{
		LIST_LOOP2(group->member, member, ln_mb, ln_mb2)
		{
			interval = time(NULL) - member->refresh_time;
			if(interval < 0)
				interval = -interval;			
			
			if(interval >= mld_if->query_interval * mld_if->robustness)
			{
				member->refresh_time = time(NULL);
				group->refresh_time = time(NULL);

                MLD_DEBUG("time out interval = %d (query_interval * robustness = %d), delete member", interval, mld_if->query_interval * mld_if->robustness);
				/*delete the member */
				ts_mld_member_del(group, member->pon_id, member->onu_id, &member->addr);			
			}
		}LIST_LOOP2_END		

		/*there is NO member in this group, delete the group*/
		if(0 == group->member->count)
		{
			interval = time(NULL) - group->refresh_time;
			if(interval < 0)
				interval = -interval;

			if(interval >= mld_if->query_rsp_interval)//MLDProxy_DEF_QUERY_INTERVAL * MLDProxy_DEF_ROBUSTNESS)
			{	
				MLD_DEBUG("time out, delete group node. mode = %d, version = %d", mld_mode, mld_if->mld_version);

				if(MLD_MODE_PROXY == mld_mode)
				{
					/*in proxy mode, we shoud send mldv1 reduction or mldv2 report packet
						this is to be do*/					
					if( MLD_VERSION_V1 == mld_if->mld_version)	
					{
						mld_if->flag_gem = 0;
						mld_if->vlan_num = 1;
						mld_if->outer_vlan = mld_if->vlan;
						ts_mld_proxy_send_reduction(mld_if, &group->grec_mca, MLD_PACKET_NOT_SPECIFICED_PORT);	
					}
					else if( MLD_VERSION_V2 == mld_if->mld_version)	
					{
						mld_if->flag_gem = 0;
						mld_if->vlan_num = 1;
						mld_if->outer_vlan = mld_if->vlan;						
						ts_mld_proxy_send_report_v2(mld_if, &group->grec_mca
													, MLD2_CHANGE_TO_INCLUDE/*to block all*/
													, MLD_PACKET_NOT_SPECIFICED_PORT);		
					}
				}
				
				ts_mld_group_del_node(mld_if, ln_gp);
			}			
		}

	}LIST_LOOP2_END

	return 0;
}



