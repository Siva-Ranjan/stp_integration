/*
 * FileName:         mld_config.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           Vincent.Zhu,  Date: 20190808
 * 
 */
#include <app_types.h>
#include <ipc_global.h>
#include <port_parse.h>
#include <err.h>
#include <log.h>
#include <app_global.h>
#include <bcm/knet.h>
#include <bcm/switch.h>
#include <switch.h>
#include <switch_err.h>
#include <mqueue.h>
#include <igmp_conf.h>
#include <igmp_prt.h>
#include <igmp_ip.h>
#include <err.h>
#include <pon_config.h>
#include <pon_onu_cmd.h>
#include <app_types.h>
#include <bcm/mcast.h>
#include <sw_igmp.h>
#include <bcm/error.h>
#include <string.h>
#include <sw_bound.h>
#include <utility.h>
#include <bcm/l2.h>
#include <mld_conf.h>
#include <mld_linklist.h>

mld_global_config_s g_mld_global_config;
mld_mvlan_conf_s *gp_mld_mvlan_conf[MAX_MLD_VLANID_NUM]; 
//mld_mvlan_s g_mld_mvlan_conf; 

//////////////////////////////////////////////////////////////
mld_channel_s g_mld_channel;
unsigned char ts_mld_local_mac_addr[MAC_ADDR_SIZE]={0x00, 0x01, 0x02, 0x03, 0x04, 0x05};

void mld_global_control_set(bool flag)
{
    g_mld_global_config.control = flag;
    
    return;
}

bool mld_global_control_get(void)
{
    return g_mld_global_config.control;
}

bool mld_channel_addr_is_set(	struct in6_addr *group_addr, unsigned short vlan)
{
	int i;
	mld_channel_conf_s *channel_info = NULL;
	struct listnode 	*ln;
	
	LIST_LOOP(g_mld_channel.channel, channel_info, ln)
	{
		if(channel_info->vlan == vlan)
			if(IN6_ADDR_LARGER_OR_EQUAL(group_addr, &channel_info->start_ip)
				&& IN6_ADDR_LARGER_OR_EQUAL(&channel_info->end_ip, group_addr))
		{			
			return TRUE;
		}
	}
	
	return FALSE;
}

bool mld_channel_addr_is_used(	struct in6_addr start_ip, struct in6_addr	end_ip)
{
	int i;
	mld_channel_conf_s *channel_info = NULL;
	struct listnode 	*ln;
	
	LIST_LOOP(g_mld_channel.channel, channel_info, ln)
	{
		if( (IN6_ADDR_LARGER_OR_EQUAL(&start_ip,&channel_info->start_ip) && 
			  IN6_ADDR_LARGER_OR_EQUAL(&channel_info->end_ip,&start_ip) )
			 ||
			(IN6_ADDR_LARGER_OR_EQUAL(&end_ip,&channel_info->start_ip) && 
			  IN6_ADDR_LARGER_OR_EQUAL(&channel_info->end_ip,&end_ip) )
		)
		{
			unsigned char start_ip_string[INET6_ADDRSTRLEN]={0};
			unsigned char end_ip_string[INET6_ADDRSTRLEN]={0};
			
			MLD_DEBUG("(%s to %s) exist in chanel[%d]",
				inet_ntop(AF_INET6,&channel_info->start_ip, start_ip_string, INET6_ADDRSTRLEN),
				inet_ntop(AF_INET6,&channel_info->end_ip, end_ip_string, INET6_ADDRSTRLEN),
				channel_info->channel_id
			);
			
			return TRUE;
		}
	}
	
	return FALSE;
}


/* get channel count
vlan = 0 : get all count
vlan != 0: get count with this vlan*/
int mld_channel_get_count(unsigned short vlan)
{
	int count = 0;
	mld_channel_conf_s	*channel_conf;
	struct listnode 	*ln;
		
	if( 0 == vlan)//all count
		count = g_mld_channel.channel->count;
	else// get count by vlan
	{		
		LIST_LOOP(g_mld_channel.channel, channel_conf, ln)
		{		
			if(channel_conf->vlan == vlan)
				count++;
		}
	}
	
	return count;
}


/* find a channel_conf by id*/
mld_channel_conf_s *mld_channel_find_by_id(int id, struct listnode ** node)
{
	mld_channel_conf_s	*channel_conf;
	struct listnode 	*ln;
	
	LIST_LOOP(g_mld_channel.channel, channel_conf, ln)
	{
		if(channel_conf->channel_id == id)
		{
			if(NULL != node) *node = ln;
			return channel_conf;
		}
	}
	
	MLD_DEBUG("channel[id = %d] not exist!!\n",id);

	return NULL;
}

/* find a channel_conf by name*/
mld_channel_conf_s *mld_channel_find_by_name(char *name, struct listnode ** node)
{
	mld_channel_conf_s	*channel_conf;
	struct listnode 	*ln;
	
	LIST_LOOP(g_mld_channel.channel, channel_conf, ln)
	{

		if(!strcmp(channel_conf->name, name))
		{
			if(NULL != node) *node = ln;
			return channel_conf;
		}
	}
	
	MLD_DEBUG("channel[name = %s] not exist!!\n",name);

	return NULL;
}

void mld_channel_destroy(mld_channel_conf_s *channel)
{
	/* Free the channel */
	free(channel);
	channel = NULL;
}

/* Create a channel_conf */
mld_channel_conf_s *mld_channel_create(mld_channel_conf_s   *      channel_conf)
{
	mld_channel_conf_s *channel = malloc(sizeof(mld_channel_conf_s));

	if (!channel) return NULL;

	/* Fill her in */
//	memset(channel, 0, sizeof(mld_channel_conf_s));
	memcpy(channel, channel_conf, sizeof(mld_channel_conf_s));

	/* All okay */
	return channel;
}

/* add a channel */
mld_channel_conf_s *mld_channel_add(mld_channel_conf_s   *      channel_node)
{
	mld_channel_conf_s *channel;

	channel =  mld_channel_create(channel_node);

	if(NULL == channel)
	{
		print_err("create channel error!");
		return NULL;
	}
	
	/* Add the channel to the list */
	listnode_add(g_mld_channel.channel, (void *)channel);
	MLD_DEBUG("add channel to list, channel count = %d\n", mld_channel_get_count(0));
	
	return channel;
}


//mld_channel_conf_s *mld_channel_create(mld_channel_conf_s   *      channel_conf)
//{
//	mld_channel_conf_s *channel = malloc(sizeof(mld_channel_conf_s));
//
//	if (!channel) return NULL;
//
//	/* Fill her in */
////	memset(channel, 0, sizeof(mld_channel_conf_s));
//	memcpy(channel, channel_conf, sizeof(mld_channel_conf_s));
//
//	/* All okay */
//	return channel;
//}




mld_mvlan_conf_s * 
mld_mvlan_conf_lookup_by_vlan(unsigned short vlan)
{
	//just used vlanid to be the index
	if(vlan < MAX_MLD_VLANID_NUM)
		return gp_mld_mvlan_conf[vlan];
	else
	{
		MLD_DEBUG("vlan id is max than %d", MAX_MLD_VLANID_NUM);
		return NULL;
	}
#if 0

	mld_mvlan_conf_s *mv_conf;
	unsigned short vlan;
	int i;

	for(i = 0; i < MAX_MLD_VLANID_NUM; i++)
	{
		mv_conf = gp_mld_mvlan_conf[i];
		if(mv_conf != NULL && mv_conf->vlan_id == vlan)
		{		
			MLD_DEBUG("");
			return mv_conf;
		}
	}
	
	
	return NULL;
#endif	
}


mld_mvlan_conf_s* 
mld_mvlan_conf_add(unsigned short vlan)
{
	mld_mvlan_conf_s *mvlan_conf_new = NULL;

	if(vlan > MAX_MLD_VLANID_NUM-1)
	{	
        print_err("  Error: vlan[%d] is too large!\r\n",vlan);
        return NULL;
	}
	
	/* Return if it already exists */
	if(mvlan_conf_new = mld_mvlan_conf_lookup_by_vlan(vlan))
		return mvlan_conf_new;
	
    /* Create and add */ 	
	mvlan_conf_new = (mld_mvlan_conf_s*) malloc(sizeof(mld_mvlan_conf_s));

    if (NULL == mvlan_conf_new) {
		print_err("  Error, Locating memory fails.");
		return NULL;
    }
    
	//just used vlanid to be the index
	gp_mld_mvlan_conf[vlan] = mvlan_conf_new;

	memset(mvlan_conf_new, 0, sizeof(mld_mvlan_conf_s));
	
	mvlan_conf_new->vlan = vlan;
	/*init other paramter */
	mvlan_conf_new->version = MLD_VERSION_V2;
	mvlan_conf_new->mode = MLD_MODE_DISABLE;
	mvlan_conf_new->port_flag = 0;
	
	return mvlan_conf_new;
	
}

bool 
mld_mvlan_conf_del(unsigned short vlan)
{
	
	
}

unsigned char *mld_mvlan_proxy_mac_get(void)
{
	return ts_mld_local_mac_addr;
}

int msg_mld_channel_add(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
	mld_channel_conf_s *mld_channel, *channel_node = NULL;
	char startip[INET6_ADDRSTRLEN] = {0};
	char endip[INET6_ADDRSTRLEN] = {0};

    if(NULL == msg){
        print_err("==>[Error] msg = NULL!\n");
        return IPC_ERROR;
    }	

	mld_channel = (mld_channel_conf_s *)msg->msg_data;    

	inet_ntop(AF_INET6,&mld_channel->start_ip, startip, INET6_ADDRSTRLEN);
	inet_ntop(AF_INET6,&mld_channel->end_ip, endip, INET6_ADDRSTRLEN);
	
	MLD_DEBUG("mld vlan = %d, channel id = %d, name = %s, starip = %s, endip = %s ",
				mld_channel->vlan,mld_channel->channel_id,
				mld_channel->name,
				startip,endip);

	if(NULL == gp_mld_mvlan_conf[mld_channel->vlan] )
	{
        print_err("  Error: Multicast Vlan [%d] configure not exists!\r\n",mld_channel->vlan);
        return MLD_ERR_MCVLAN_CONF_NOT_EXIST;
	}

	if(mld_channel_get_count(0) >= MAX_MLD_CHANNEL)
	{
        print_err("  Error: Channel index [%d] is too large!\r\n",mld_channel->channel_id);
        return IPC_ERROR;
	}
	
    if(NULL != mld_channel_find_by_id(mld_channel->channel_id, NULL))
    {
        print_err("  Error: Channel id [%d] is exists!\r\n",mld_channel->channel_id);
        return MLD_ERR_CHANNEL_ID_EXIST;
    }

    unsigned int index;
    if(NULL != mld_channel_find_by_name(mld_channel->name, NULL))
    {
        print_err("  Error: Channel name [%s] is exists!\r\n",mld_channel->name);
        return MLD_ERR_CHANNEL_NAME_EXIST;
    }

	if(mld_channel_addr_is_used(mld_channel->start_ip, mld_channel->end_ip))
	{
        print_err("  Error: Channel IP is exists!\r\n");
        return MLD_ERR_CHANNEL_IP_EXIST;
	}   

	if(NULL == mld_channel_add(mld_channel))
	{
		print_err("add mld channel failed!\r\n");
		return IPC_ERROR;
	}
	
    return IPC_OK;
}




int msg_mld_channel_del_by_id(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
	mld_channel_conf_s *mld_channel = NULL,*channel_info= NULL;
	unsigned int channel_id;
	unsigned short vlan;

    if(NULL == msg){
        print_err("==>[Error] msg = NULL!\n");
        return IPC_ERROR;
    }	

	mld_channel = (mld_channel_conf_s *)msg->msg_data;    
	channel_id = mld_channel->channel_id;
	vlan = mld_channel->vlan;

	MLD_DEBUG("channel id = %d , vlan = %d",channel_id, vlan);
	
	if(NULL == gp_mld_mvlan_conf[vlan] )
	{
        print_err("  Error: Multicast Vlan [%d] configure not exists!\r\n",mld_channel->vlan);
        return MLD_ERR_MCVLAN_CONF_NOT_EXIST;
	}   	

	struct listnode *node;
    channel_info = mld_channel_find_by_id(channel_id, &node); 

    if(NULL == channel_info)
    {
        print_err("channel_info = NULL");
        return MLD_ERR_CHANNEL_NOT_EXIST;
    }
    
    if(vlan != channel_info->vlan)
    {
        print_err("  Error, the channel id[%d] is not under vlan id[%d].", channel_id, vlan);
        return MLD_ERR_CHANNEL_MVLAN_MISMATCH;
    }


 #if 0   
    for(pon_id=0; pon_id<IGMP_PON_MAX; pon_id++){
        for(onu_id=0; onu_id<IGMP_PON_ONU_MAX; onu_id++){
            for(prt_id=0; prt_id<MAX_IGMP_ONU_PORT; prt_id++){
                onu_igmp_prt = g_igmp_onu_config[pon_id][onu_id].onu_igmp_port_config[prt_id];
                if(NULL != onu_igmp_prt){
                    for(ch_index=0; ch_index<MAX_IGMP_ONU_PORT_MC_NUM; ch_index++){
                        onu_port_vlan_channel = onu_igmp_prt->onu_port_vlan_channel[ch_index];
                        if(NULL != onu_port_vlan_channel){
                            #ifdef IGMP_MLD_DEBUG
                            print_debug(" channel_id = %d/%d vlan_id=%d"
                                , channel_index+1
                                , onu_port_vlan_channel->channel_id
                                , onu_port_vlan_channel->vlan_id);
                            #endif
                            if(channel_index+1 == onu_port_vlan_channel->channel_id){
                                print_err("  Error: please first delete group address under onu node.");
                                return IGMP_CLEARING_ONU_EXIST;
                            }
                        }
                    }
                }
            }
        }
    }
#endif

//    free(channel_info);
//    channel_info = NULL;
//    gp_mld_channel_conf[channel_index] = NULL;
	  list_delete_node(g_mld_channel.channel, node);

    
	return IPC_OK;  
    
}


int msg_mld_channel_del_by_name(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
	mld_channel_conf_s *mld_channel = NULL,*channel_info= NULL;
	char chname[MAX_CHANNEL_NAME_LEN] = {0};
	unsigned short vlan;

    if(NULL == msg){
        print_err("==>[Error] msg = NULL!\n");
        return IPC_ERROR;
    }	

	mld_channel = (mld_channel_conf_s *)msg->msg_data;
	strcpy(chname, mld_channel->name);
	vlan = mld_channel->vlan;

	MLD_DEBUG("channel name = %s , vlan = %d",chname,vlan);

	if(NULL == gp_mld_mvlan_conf[vlan] )
	{
        print_err("  Error: Multicast Vlan [%d] configure not exists!\r\n",mld_channel->vlan);
        return MLD_ERR_MCVLAN_CONF_NOT_EXIST;
	}   	

//    unsigned int index;
	struct listnode *node;
    channel_info = mld_channel_find_by_name(chname, &node);    
    if(NULL == channel_info)
    {
        print_err("channel_info = NULL");
        return MLD_ERR_CHANNEL_NOT_EXIST;
    }
    
    if(vlan != channel_info->vlan)
    {
        print_err("  Error, the channel name[%s] is not under vlan id[%d].", chname, vlan);
        return MLD_ERR_CHANNEL_MVLAN_MISMATCH;
    }

 #if 0   
    for(pon_id=0; pon_id<IGMP_PON_MAX; pon_id++){
        for(onu_id=0; onu_id<IGMP_PON_ONU_MAX; onu_id++){
            for(prt_id=0; prt_id<MAX_IGMP_ONU_PORT; prt_id++){
                onu_igmp_prt = g_igmp_onu_config[pon_id][onu_id].onu_igmp_port_config[prt_id];
                if(NULL != onu_igmp_prt){
                    for(ch_index=0; ch_index<MAX_IGMP_ONU_PORT_MC_NUM; ch_index++){
                        onu_port_vlan_channel = onu_igmp_prt->onu_port_vlan_channel[ch_index];
                        if(NULL != onu_port_vlan_channel){
                            #ifdef IGMP_MLD_DEBUG
                            print_debug(" channel_id = %d/%d vlan_id=%d"
                                , channel_index+1
                                , onu_port_vlan_channel->channel_id
                                , onu_port_vlan_channel->vlan_id);
                            #endif
                            if(channel_index+1 == onu_port_vlan_channel->channel_id){
                                print_err("  Error: please first delete group address under onu node.");
                                return IGMP_CLEARING_ONU_EXIST;
                            }
                        }
                    }
                }
            }
        }
    }
#endif
//
//    free(channel_info);
//    channel_info = NULL;
//    gp_mld_channel_conf[index] = NULL;
	list_delete_node(g_mld_channel.channel, node);

    
	return IPC_OK;  
    
}

int msg_mld_channel_del_by_mcvlan(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
	mld_channel_conf_s *mld_channel = NULL,*channel_info= NULL;
	struct listnode *ln,*ln2;		
	unsigned short vlan;
	int i;

    if(NULL == msg){
        print_err("==>[Error] msg = NULL!\n");
        return IPC_ERROR;
    }	

	mld_channel = (mld_channel_conf_s *)msg->msg_data;    
	vlan = mld_channel->vlan;

	MLD_DEBUG("vlan = %d",vlan);

	if(NULL == gp_mld_mvlan_conf[vlan] )
	{
        print_err("  Error: Multicast Vlan [%d] configure not exists!\r\n",mld_channel->vlan);
        return MLD_ERR_MCVLAN_CONF_NOT_EXIST;
	}   	
    
//	for(i = 0; i < MAX_MLD_CHANNEL; i ++)
//	{
//		channel_info = gp_mld_channel_conf[i];
//		if(NULL != channel_info && channel_info->vlan == vlan)
//		{
//			MLD_DEBUG("channel id = %d, name = %s, vlan = %d",
//						channel_info->channel_id,channel_info->name,channel_info->vlan);
//			free(channel_info);
//			channel_info = NULL;
//			gp_mld_channel_conf[i] = NULL;
//		}
//	}

	LIST_LOOP2(g_mld_channel.channel, channel_info, ln, ln2)
	{
		if(channel_info->vlan == vlan)
			list_delete_node(g_mld_channel.channel, ln);
	}LIST_LOOP2_END



 #if 0   
    for(pon_id=0; pon_id<IGMP_PON_MAX; pon_id++){
        for(onu_id=0; onu_id<IGMP_PON_ONU_MAX; onu_id++){
            for(prt_id=0; prt_id<MAX_IGMP_ONU_PORT; prt_id++){
                onu_igmp_prt = g_igmp_onu_config[pon_id][onu_id].onu_igmp_port_config[prt_id];
                if(NULL != onu_igmp_prt){
                    for(ch_index=0; ch_index<MAX_IGMP_ONU_PORT_MC_NUM; ch_index++){
                        onu_port_vlan_channel = onu_igmp_prt->onu_port_vlan_channel[ch_index];
                        if(NULL != onu_port_vlan_channel){
                            #ifdef IGMP_MLD_DEBUG
                            print_debug(" channel_id = %d/%d vlan_id=%d"
                                , channel_index+1
                                , onu_port_vlan_channel->channel_id
                                , onu_port_vlan_channel->vlan_id);
                            #endif
                            if(channel_index+1 == onu_port_vlan_channel->channel_id){
                                print_err("  Error: please first delete group address under onu node.");
                                return IGMP_CLEARING_ONU_EXIST;
                            }
                        }
                    }
                }
            }
        }
    }
#endif
    
	return IPC_OK;  
    
}


int msg_mld_channel_del_all(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
	mld_channel_conf_s *mld_channel = NULL,*channel_info= NULL;
	unsigned short vlan;
	int i;

	if(NULL == msg){
		print_err("==>[Error] msg = NULL!\n");
		return IPC_ERROR;
	}	

	mld_channel = (mld_channel_conf_s *)msg->msg_data;	  
	vlan = mld_channel->vlan;

	MLD_DEBUG("vlan = %d",vlan);
	
//	for(i = 0; i < MAX_MLD_CHANNEL; i ++)
//	{
//		channel_info = gp_mld_channel_conf[i];
//		if(NULL != channel_info)
//		{
//			MLD_DEBUG("channel id = %d, name = %s, vlan = %d",
//						channel_info->channel_id,channel_info->name,channel_info->vlan);
//			free(channel_info);
//			channel_info = NULL;
//			gp_mld_channel_conf[i] = NULL;
//		}
//	}	

	list_delete_all_node(g_mld_channel.channel);
	
	
 #if 0   
		for(pon_id=0; pon_id<IGMP_PON_MAX; pon_id++){
			for(onu_id=0; onu_id<IGMP_PON_ONU_MAX; onu_id++){
				for(prt_id=0; prt_id<MAX_IGMP_ONU_PORT; prt_id++){
					onu_igmp_prt = g_igmp_onu_config[pon_id][onu_id].onu_igmp_port_config[prt_id];
					if(NULL != onu_igmp_prt){
						for(ch_index=0; ch_index<MAX_IGMP_ONU_PORT_MC_NUM; ch_index++){
							onu_port_vlan_channel = onu_igmp_prt->onu_port_vlan_channel[ch_index];
							if(NULL != onu_port_vlan_channel){
                            #ifdef IGMP_MLD_DEBUG
								print_debug(" channel_id = %d/%d vlan_id=%d"
									, channel_index+1
									, onu_port_vlan_channel->channel_id
									, onu_port_vlan_channel->vlan_id);
                            #endif
								if(channel_index+1 == onu_port_vlan_channel->channel_id){
									print_err("  Error: please first delete group address under onu node.");
									return IGMP_CLEARING_ONU_EXIST;
								}
							}
						}
					}
				}
			}
		}
#endif
		
		return IPC_OK;	

}

int msg_mld_channel_get_count(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
	mld_channel_conf_s *channel_info = NULL;
	unsigned short vlan;
	int i;
	unsigned int count = 0;

	if(NULL == msg){
		print_err("==>[Error] msg = NULL!\n");
		return IPC_ERROR;
	}	

	vlan = msg->mvlan_id;

	MLD_DEBUG("vlan = %d",vlan);

	count  = mld_channel_get_count(vlan);

	memcpy(msg->msg_data, &count, sizeof(count));
	
	return IPC_OK;		

}

int msg_mld_channel_get_all(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
	mld_channel_conf_s *channel_info = NULL, *p_channel = NULL;
	unsigned short vlan;
	int i,c;
	unsigned int count = 0,count1 = 0;
    int shmid;
    void *shm = NULL;	

	if(NULL == msg){
		print_err("==>[Error] msg = NULL!\n");
		return IPC_ERROR;
	}	

	//vlan = 0: get all, vlan!=0,get by vlan
	vlan = msg->mvlan_id;

	MLD_DEBUG("vlan = %d",vlan);

	count  = mld_channel_get_count(vlan);

	shmid = shmget((key_t)KEY_MLD_CHANNEL_CONFIG_GET, sizeof(mld_channel_conf_s)*count, 0666);
	if (shmid == -1){
		print_err("error: shmget fail!\n");
		return IPC_ERROR;
	}	
	
	shm = shmat(shmid, NULL, 0);
	if (shm == (void *)-1){
		print_err("error: shmat fail!\n");	  
		return IPC_ERROR;	
	}

	mld_channel_conf_s	*channel_conf;
	struct listnode 	*ln;
	
	LIST_LOOP(g_mld_channel.channel, channel_conf, ln)
	{
		if(0 == vlan ||  //get all 
			channel_conf->vlan == vlan)// get by vlan
		{			
			if(count1 >= count)
			{
				print_err("count1 >= count");
				return IPC_OK;
			}
			p_channel = shm + sizeof(mld_channel_conf_s)*count1;			
			memcpy(p_channel, channel_conf, sizeof(mld_channel_conf_s));
			count1++;
			
			MLD_DEBUG("channel id = %d, name = %s, vlan = %d",
						channel_conf->channel_id, channel_conf->name, channel_conf->vlan);						
		}
	}
	
	return IPC_OK;	
}


int msg_mld_multicast_vlan_config_get(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
	mld_mvlan_conf_s mld_mvlan_conf, *mld_mvlan_info = NULL;
	unsigned int vlan;

    if(NULL == msg){
        print_err("==>[Error] msg = NULL!\n");
        return IPC_ERROR;
    }
    
	vlan = msg->mvlan_id;
	MLD_DEBUG("mld vlan = %d",vlan);
	
	mld_mvlan_info = mld_mvlan_conf_lookup_by_vlan(vlan);
	if(NULL == mld_mvlan_info)
	{
		print_err("multicast vlan[%d] config not exists",vlan);
		return MLD_ERR_MCVLAN_CONF_NOT_EXIST;
	}

	memcpy(mld_mvlan_info->proxy.mac, ts_mld_local_mac_addr, MAC_ADDR_SIZE);
	memcpy(msg->msg_data, mld_mvlan_info, sizeof(mld_mvlan_conf_s));
	
    return IPC_OK;
}


int msg_mld_multicast_vlan_config_add(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
    int rc = IPC_OK;
	mld_mvlan_conf_s *mld_vlan_conf;
	unsigned int mld_mvlan;
	
    if(NULL == msg){
        print_err("==>[Error] msg = NULL!\n");
        return IPC_ERROR;
    }

	mld_mvlan = msg->mvlan_id;
	
	MLD_DEBUG("msg->mvlan_id = %d",mld_mvlan);

	if(mld_mvlan > MAX_MLD_VLANID_NUM-1)
	{	
        print_err("  Error: vlan[%d] is too large!\r\n",mld_mvlan);
        return NULL;
	}    	

	mld_vlan_conf = mld_mvlan_conf_lookup_by_vlan(mld_mvlan);
	if( NULL != mld_vlan_conf )
	{
		MLD_DEBUG("already exist, return");
		return IPC_OK;
	}
	
	mld_vlan_conf = mld_mvlan_conf_add(mld_mvlan);
	if( NULL == mld_vlan_conf )
	{
		print_err("==>[Error] add mld multicast vlan configure failed!\n");
		return MLD_ERR_ADD_FAILED;
	}

    return IPC_OK;
}

int msg_mld_multicast_vlan_config_del(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
    if(NULL == msg){
        print_err("==>[Error] msg = NULL!\n");
        return IPC_ERROR;
    }
    
    return IPC_OK;
}

int msg_mld_multicast_vlan_mod_set(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
	mld_mvlan_conf_s *mld_mvlan_conf = NULL, *mld_mvlan_info = NULL;
	unsigned int vlan;
	MLD_MODE_TYPE mod_new, mod_old;
	mld_interface_s *mld_if = NULL;
	
    if(NULL == msg){
        print_err("==>[Error] msg = NULL!\n");
        return IPC_ERROR;
    }
    
	mld_mvlan_conf = (mld_mvlan_conf_s *)msg->msg_data;
	vlan = mld_mvlan_conf->vlan;
	mod_new = mld_mvlan_conf->mode;
	MLD_DEBUG("mld vlan = %d, new mod = %d",vlan,mod_new);
	
	mld_mvlan_info = mld_mvlan_conf_lookup_by_vlan(vlan);
	if(NULL == mld_mvlan_info)
	{
		print_err("multicast vlan[%d] config not exists",vlan);
		return MLD_ERR_MCVLAN_CONF_NOT_EXIST;
	}
	
	mod_old = mld_mvlan_info->mode;

	if(mod_old == mod_new)
	{
		MLD_DEBUG("mod_old[%d] == mod_new[%d]",mod_old, mod_new);
		return IPC_OK;
	}
	
	mld_mvlan_info->mode = mod_new;


	if(MLD_MODE_DISABLE == mod_new )
	{	
		ts_mld_if_del(vlan);
	}
	else 
	{
		if( NULL !=  (mld_if = ts_mld_if_add(mld_mvlan_info, vlan)))
		{
			if(MLD_MODE_PROXY == mod_new)
			{
				mld_mvlan_info->proxy.query_interval = MLDProxy_DEF_QUERY_INTERVAL;
				mld_mvlan_info->proxy.query_rsp_interval = MLDProxy_DEF_QUERY_RSP_INTERVAL;
				mld_mvlan_info->proxy.robustness = MLDProxy_DEF_ROBUSTNESS; 	
				
				mld_if->isquerier = TRUE;
			}
			else
			{
				mld_if->isquerier = FALSE;
			}
            
			mld_if->query_interval = MLDProxy_DEF_QUERY_INTERVAL;
			mld_if->query_rsp_interval = MLDProxy_DEF_QUERY_RSP_INTERVAL;
			mld_if->robustness = MLDProxy_DEF_ROBUSTNESS;		
			mld_if->refresh_time = time(NULL);
		}
	}
    return IPC_OK;
}

int msg_mld_multicast_vlan_version_set(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
	mld_mvlan_conf_s *mld_mvlan_conf = NULL, *mld_mvlan_info = NULL;
	unsigned int vlan;
	MLD_VERSION version;
	
    if(NULL == msg){
        print_err("==>[Error] msg = NULL!\n");
        return IPC_ERROR;
    }
    
	mld_mvlan_conf = (mld_mvlan_conf_s *)msg->msg_data;
	vlan = mld_mvlan_conf->vlan;
	version = mld_mvlan_conf->version;	
	MLD_DEBUG("mld vlan = %d, mod = %d",vlan,version);

	mld_mvlan_info = mld_mvlan_conf_lookup_by_vlan(vlan);
	if(NULL == mld_mvlan_info)
	{
		print_err("multicast vlan[%d] config not exists",vlan);
		return MLD_ERR_MCVLAN_CONF_NOT_EXIST;
	}
	
	mld_mvlan_info->version = version;

	mld_interface_s *mld_if;
	if(mld_if = ts_mld_if_find_by_vlan(vlan))
	{
		mld_if->mld_version = mld_mvlan_info->version;
	}		

	/*here add more */
	
    return IPC_OK;
}


int msg_mld_multicast_vlan_proxy_host_ip_set(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
	mld_mvlan_conf_s *mld_mvlan_conf = NULL, *mld_mvlan_info = NULL;
	unsigned int vlan;
	MLD_VERSION version;
	unsigned int port_flag = 0;
	
    if(NULL == msg){
        print_err("==>[Error] msg = NULL!\n");
        return IPC_ERROR;
    }
    
	mld_mvlan_conf = (mld_mvlan_conf_s *)msg->msg_data;
	vlan = mld_mvlan_conf->vlan;
	
	mld_mvlan_info = mld_mvlan_conf_lookup_by_vlan(vlan);
	if(NULL == mld_mvlan_info)
	{
		print_err("multicast vlan[%d] config not exists", vlan);
		return MLD_ERR_MCVLAN_CONF_NOT_EXIST;
	}

	if(MLD_MODE_PROXY != mld_mvlan_info->mode)
	{
		print_err("multicast vlan[%d] config's mode is NOT proxy", vlan);
		return MLD_ERR_MOD_NOT_PROXY;
	}	
	
	memcpy(&mld_mvlan_info->proxy.host_ip, &mld_mvlan_conf->proxy.host_ip, sizeof(struct in6_addr));

	char addr[INET6_ADDRSTRLEN];
	inet_ntop(AF_INET6, &mld_mvlan_info->proxy.host_ip, addr, sizeof(addr));	
	MLD_DEBUG("host ip = %s, vlan = %d",addr, mld_mvlan_info->vlan);
	
//	MLD_DEBUG("new port_flag = 0x%x",mld_mvlan_info->port_flag);
	
    return IPC_OK;
}


int msg_mld_multicast_vlan_proxy_mac_set(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
	mld_mvlan_conf_s *mld_mvlan_conf = NULL, *mld_mvlan_info = NULL;
	unsigned int vlan;
	MLD_VERSION version;
	unsigned int port_flag = 0;
	
    if(NULL == msg){
        print_err("==>[Error] msg = NULL!\n");
        return IPC_ERROR;
    }
    
//	mld_mvlan_conf = (mld_mvlan_conf_s *)msg->msg_data;
//	vlan = mld_mvlan_conf->vlan;
	
	memcpy(ts_mld_local_mac_addr, msg->msg_data, MAC_ADDR_SIZE);
	
//	MLD_DEBUG("new port_flag = 0x%x",mld_mvlan_info->port_flag);
	
    return IPC_OK;
}


int msg_mld_multicast_vlan_proxy_query_interval_set(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
	mld_mvlan_conf_s *mld_mvlan_conf = NULL, *mld_mvlan_info = NULL;
	unsigned int vlan;
	MLD_VERSION version;
	unsigned int port_flag = 0;
	
	if(NULL == msg){
		print_err("==>[Error] msg = NULL!\n");
		return IPC_ERROR;
	}
	
	mld_mvlan_conf = (mld_mvlan_conf_s *)msg->msg_data;
	vlan = mld_mvlan_conf->vlan;
	
	mld_mvlan_info = mld_mvlan_conf_lookup_by_vlan(vlan);
	if(NULL == mld_mvlan_info)
	{
		print_err("multicast vlan[%d] config not exists", vlan);
		return MLD_ERR_MCVLAN_CONF_NOT_EXIST;
	}

	if(MLD_MODE_PROXY != mld_mvlan_info->mode)
	{
		print_err("multicast vlan[%d] config's mode is NOT proxy", vlan);
		return MLD_ERR_MOD_NOT_PROXY;
	}
	
	mld_mvlan_info->proxy.query_interval = mld_mvlan_conf->proxy.query_interval;	

	mld_interface_s *mld_if;
	if(mld_if = ts_mld_if_find_by_vlan(vlan))
	{
		mld_if->query_interval  = mld_mvlan_info->proxy.query_interval;
	}	
	
	MLD_DEBUG("query_interval = %d",mld_mvlan_info->proxy.query_interval);
	
    return IPC_OK;
}

int msg_mld_multicast_vlan_proxy_query_rsp_interval_set(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
	mld_mvlan_conf_s *mld_mvlan_conf = NULL, *mld_mvlan_info = NULL;
	unsigned int vlan;
	MLD_VERSION version;
	unsigned int port_flag = 0;
	
	if(NULL == msg){
		print_err("==>[Error] msg = NULL!\n");
		return IPC_ERROR;
	}
	
	mld_mvlan_conf = (mld_mvlan_conf_s *)msg->msg_data;
	vlan = mld_mvlan_conf->vlan;
	
	mld_mvlan_info = mld_mvlan_conf_lookup_by_vlan(vlan);
	if(NULL == mld_mvlan_info)
	{
		print_err("multicast vlan[%d] config not exists", vlan);
		return MLD_ERR_MCVLAN_CONF_NOT_EXIST;
	}

	if(MLD_MODE_PROXY != mld_mvlan_info->mode)
	{
		print_err("multicast vlan[%d] config's mode is NOT proxy", vlan);
		return MLD_ERR_MOD_NOT_PROXY;
	}	
	
	mld_mvlan_info->proxy.query_rsp_interval = mld_mvlan_conf->proxy.query_rsp_interval;	

	mld_interface_s *mld_if;
	if(mld_if = ts_mld_if_find_by_vlan(vlan))
	{
		mld_if->query_rsp_interval  = mld_mvlan_info->proxy.query_rsp_interval;
	}
	
	MLD_DEBUG("query_rsp_interval = %d",mld_mvlan_info->proxy.query_rsp_interval);
	
    return IPC_OK;
}

int msg_mld_multicast_vlan_proxy_robustness_set(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
	mld_mvlan_conf_s *mld_mvlan_conf = NULL, *mld_mvlan_info = NULL;
	unsigned int vlan;
	MLD_VERSION version;
	unsigned int port_flag = 0;
	
	if(NULL == msg){
		print_err("==>[Error] msg = NULL!\n");
		return IPC_ERROR;
	}
	
	mld_mvlan_conf = (mld_mvlan_conf_s *)msg->msg_data;
	vlan = mld_mvlan_conf->vlan;
	
	mld_mvlan_info = mld_mvlan_conf_lookup_by_vlan(vlan);
	if(NULL == mld_mvlan_info)
	{
		print_err("multicast vlan[%d] config not exists", vlan);
		return MLD_ERR_MCVLAN_CONF_NOT_EXIST;
	}

	if(MLD_MODE_PROXY != mld_mvlan_info->mode)
	{
		print_err("multicast vlan[%d] config's mode is NOT proxy", vlan);
		return MLD_ERR_MOD_NOT_PROXY;
	}	
	
	mld_mvlan_info->proxy.robustness = mld_mvlan_conf->proxy.robustness;	

	mld_interface_s *mld_if;
	if(mld_if = ts_mld_if_find_by_vlan(vlan))
	{
		mld_if->robustness  = mld_mvlan_info->proxy.robustness;
	}
	
	MLD_DEBUG("robustness = %d",mld_mvlan_info->proxy.robustness);
	
    return IPC_OK;
}


int msg_mld_multicast_vlan_port_add(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
	mld_mvlan_conf_s *mld_mvlan_conf = NULL, *mld_mvlan_info = NULL;
	unsigned int vlan;
	MLD_VERSION version;
	unsigned int port_flag = 0;
	
    if(NULL == msg){
        print_err("==>[Error] msg = NULL!\n");
        return IPC_ERROR;
    }
    
	mld_mvlan_conf = (mld_mvlan_conf_s *)msg->msg_data;
	vlan = mld_mvlan_conf->vlan;
	
	port_flag = mld_mvlan_conf->port_flag;	
	
	MLD_DEBUG("mld vlan = %d, port_flag to set = 0x%x",vlan,port_flag);

	mld_mvlan_info = mld_mvlan_conf_lookup_by_vlan(vlan);
	if(NULL == mld_mvlan_info)
	{
		print_err("multicast vlan[%d] config not exists",vlan);
		return MLD_ERR_MCVLAN_CONF_NOT_EXIST;
	}
	
	mld_mvlan_info->port_flag |= port_flag;
	MLD_DEBUG("new port_flag = 0x%x",mld_mvlan_info->port_flag);
	
    return IPC_OK;
}



int msg_mld_multicast_vlan_port_del(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
	mld_mvlan_conf_s *mld_mvlan_conf = NULL, *mld_mvlan_info = NULL;
	unsigned int vlan;
	MLD_VERSION version;
	unsigned int port_flag = 0;
	
    if(NULL == msg){
        print_err("==>[Error] msg = NULL!\n");
        return IPC_ERROR;
    }
    
	mld_mvlan_conf = (mld_mvlan_conf_s *)msg->msg_data;
	vlan = mld_mvlan_conf->vlan;
	
	port_flag = mld_mvlan_conf->port_flag;	
	
	MLD_DEBUG("mld vlan = %d, port_flag to set = 0x%x",vlan,port_flag);

	mld_mvlan_info = mld_mvlan_conf_lookup_by_vlan(vlan);
	if(NULL == mld_mvlan_info)
	{
		print_err("multicast vlan[%d] config not exists",vlan);
		return MLD_ERR_MCVLAN_CONF_NOT_EXIST;
	}

	if( !(mld_mvlan_info->port_flag & port_flag) )
	{
		MLD_DEBUG("port is not added, mld vlan = %d, port_flag to set = 0x%x",vlan,port_flag);
		return MLD_ERR_MCVLAN_PORT_NOT_ADDED;
	}
	
	mld_mvlan_info->port_flag &= ~port_flag;
	
	MLD_DEBUG("new port_flag = 0x%x",mld_mvlan_info->port_flag);
	
	/*sent mld done packet after delete port? */
	
    return IPC_OK;
}



int msg_mld_global_config_set_ctrl(int resp_mod, int cmd, ipv6_mld_msg_s *msg, int len)
{
    int rc = IPC_OK;
    bool flag = 0;
	
    if(NULL == msg){
        print_err("==>[Error] msg = NULL!\n");
        return IPC_ERROR;
    }
	
    flag = msg->global_ctrl;
    
    if(ENABLE == flag){
        rc = bcm_switch_control_set(0, bcmSwitchMldPktToCpu, ENABLE);
        if(rc != BCM_E_NONE){
            print_err("bcmSwitchMldPktToCpu failed[%d].", rc);
            return IPC_ERROR;
        }
        
        rc = bcm_switch_control_set(0, bcmSwitchMldReservedMcastEnable, ENABLE);
        if(rc !=BCM_E_NONE){
            print_err("bcmSwitchMldReservedMcastEnable failed[%d].", rc);
            return IPC_ERROR;
        }
        
        rc = ts_sw_mld_packet_to_api();
        if(rc != 0){
            print_err("==>[Error] mld_packet_to_api fail, rc = %d!", rc);
            return rc;
        }
    }
    else{
        
        rc = bcm_switch_control_set(0, bcmSwitchMldPktToCpu, DISABLE);
        if(rc !=BCM_E_NONE){
            print_err("bcmSwitchMldPktToCpu disable failed[%d].", rc);
            return IPC_ERROR;
        }
        
        rc = bcm_switch_control_set(0, bcmSwitchMldReservedMcastEnable, DISABLE);
        if(rc !=BCM_E_NONE){
            print_err("bcmSwitchMldReservedMcastEnable disable failed[%d].", rc);
            return IPC_ERROR;
        }

        rc = ts_sw_mld_packet_to_api_destroy();
        if(rc != 0){
            print_err("==>[Error] mld_packet_to_api_destroy fail, rc = %d!", rc);
            return rc;
        } 
    }

//    g_mld_global_config.control = flag;
	mld_global_control_set(flag);

    return IPC_OK;
}


int msg_mld_global_config_get_ctrl(ipv6_mld_msg_s *msg)
{	
	int rc = IPC_OK;

    if(NULL == msg){
        print_err("==>[Error] msg = NULL!\n");
        return IPC_ERROR;
    }

	msg->global_ctrl = mld_global_control_get();
    
    return IPC_OK;    
}


int msg_mld_channel_config(int resp_mod, int cmd, char *data, int len)
{
    ipv6_mld_msg_s *msg = NULL;
    ipc_t rc = IPC_OK;
    
    msg = (ipv6_mld_msg_s *)data;
    //check data length
    if(len != sizeof(ipv6_mld_msg_s)){
        print_err("unknown length, %d\n", len);
        return IPC_ERR_LEN;
    }
    
    MLD_DEBUG("msg->sub_action:%d", msg->sub_action);
    
    switch(msg->sub_action){   
        case CMD_IPV6_MLD_CHANNEL_CONFIG_ADD:
//            rc = msg_mld_channel_config_add(resp_mod, cmd, msg, len);
			rc = msg_mld_channel_add(resp_mod, cmd, msg, len);
            break;  
        case CMD_IPV6_MLD_CHANNEL_CONFIG_DEL_BY_CHANNEL_ID:
//            rc = msg_mld_channel_config_del_by_channel_id(resp_mod, cmd, msg, len);
            rc = msg_mld_channel_del_by_id(resp_mod, cmd, msg, len);			
            break;  
        case CMD_IPV6_MLD_CHANNEL_CONFIG_DEL_BY_NAME:
//            rc = msg_mld_channel_config_del_by_name(resp_mod, cmd, msg, len);
            rc = msg_mld_channel_del_by_name(resp_mod, cmd, msg, len);
			
            break;  
        case CMD_IPV6_MLD_CHANNEL_CONFIG_DEL_BY_MCVLAN:
//            rc = msg_mld_channel_config_del_by_mcvlan(resp_mod, cmd, msg, len);
            rc = msg_mld_channel_del_by_mcvlan(resp_mod, cmd, msg, len);
			
            break;  
        case CMD_IPV6_MLD_CHANNEL_CONFIG_DEL_ALL:
//            rc = msg_mld_channel_config_del_all(resp_mod, cmd, msg, len);
            rc = msg_mld_channel_del_all(resp_mod, cmd, msg, len);
			
            break; 

        case CMD_IPV6_MLD_CHANNEL_CONFIG_GET_COUNT:
//            rc = msg_mld_channel_config_get_count(resp_mod, cmd, msg, len);
            rc = msg_mld_channel_get_count(resp_mod, cmd, msg, len);
			
            ipc_ack(resp_mod, cmd, (char *)msg, sizeof(ipv6_mld_msg_s), &rc);
            break; 
        case CMD_IPV6_MLD_CHANNEL_CONFIG_GET:
//            rc = msg_mld_channel_config_get(resp_mod, cmd, msg, len);
            rc = msg_mld_channel_get_all(resp_mod, cmd, msg, len);
			
            ipc_ack(resp_mod, cmd, (char *)msg, sizeof(ipv6_mld_msg_s), &rc);
            break;               
        
        default:
            print_debug("unknown command, %d\n", msg->sub_action);
            break;
    }
    
    return rc;
    
}



int msg_mld_multicast_vlan_config(int resp_mod, int cmd, char *data, int len)
{
    ipv6_mld_msg_s *msg = NULL;
    ipc_t rc = IPC_OK;
    
    msg = (ipv6_mld_msg_s *)data;
    //check data length
    if(len != sizeof(ipv6_mld_msg_s)){
        print_err("unknown length, %d\n", len);
        return IPC_ERR_LEN;
    }
    
    MLD_DEBUG( "msg->sub_action:%d", msg->sub_action);
    
    switch(msg->sub_action){   
        case CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG_GET:
            rc = msg_mld_multicast_vlan_config_get(resp_mod, cmd, msg, len);
            ipc_ack(resp_mod, cmd, (char *)msg, sizeof(ipv6_mld_msg_s), &rc);
            break;   
        case CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG_ADD:
            rc = msg_mld_multicast_vlan_config_add(resp_mod, cmd, msg, len);
            break;
        case CMD_IPV6_MLD_MULTICAST_VLAN_MOD_SET:
            rc = msg_mld_multicast_vlan_mod_set(resp_mod, cmd, msg, len);
            break;   
        case CMD_IPV6_MLD_MULTICAST_VLAN_VERSION_SET:
            rc = msg_mld_multicast_vlan_version_set(resp_mod, cmd, msg, len);
            break;     

        case CMD_IPV6_MLD_MULTICAST_VLAN_PORT_ADD:
            rc = msg_mld_multicast_vlan_port_add(resp_mod, cmd, msg, len);
            break;  
        case CMD_IPV6_MLD_MULTICAST_VLAN_PORT_DEL:
            rc = msg_mld_multicast_vlan_port_del(resp_mod, cmd, msg, len);
            break; 

        case CMD_IPV6_MLD_MULTICAST_VLAN_PROXY_HOST_IP_SET:
            rc = msg_mld_multicast_vlan_proxy_host_ip_set(resp_mod, cmd, msg, len);
            break;  
        case CMD_IPV6_MLD_MULTICAST_VLAN_PROXY_MAC_SET:
            rc = msg_mld_multicast_vlan_proxy_mac_set(resp_mod, cmd, msg, len);
            break;  

        case CMD_IPV6_MLD_MULTICAST_VLAN_PROXY_QI_SET:
            rc = msg_mld_multicast_vlan_proxy_query_interval_set(resp_mod, cmd, msg, len);
            break;  		

        case CMD_IPV6_MLD_MULTICAST_VLAN_PROXY_QRI_SET:
            rc = msg_mld_multicast_vlan_proxy_query_rsp_interval_set(resp_mod, cmd, msg, len);
            break;  		

        case CMD_IPV6_MLD_MULTICAST_VLAN_PROXY_QRV_SET:
            rc = msg_mld_multicast_vlan_proxy_robustness_set(resp_mod, cmd, msg, len);
            break;  					
        
        default:
            print_debug("unknown command, %d\n", msg->sub_action);
            break;
    }
    
    return rc;
    
}

int msg_mld_global_config(int resp_mod, int cmd, char *data, int len)
{
    ipv6_mld_msg_s *msg = NULL;
    ipc_t rc = IPC_OK;
    
    msg = (ipv6_mld_msg_s *)data;
    //check data length
    if(len != sizeof(ipv6_mld_msg_s)){
        print_err("unknown length, %d\n", len);
        return IPC_ERR_LEN;
    }
    if(!data){                  
        print_err("==>[Error] data = NULL!");        
        return ERR_POINTER_NULL;
    }
    
    MLD_DEBUG( "msg->sub_action:%d", msg->sub_action);
	
    switch(msg->sub_action){        
        case CMD_IPV6_MLD_SUB_ACT_CTRL_SET:
            rc = msg_mld_global_config_set_ctrl(resp_mod, cmd, msg, len);
            break;
        case CMD_IPV6_MLD_SUB_ACT_CTRL_GET:
            rc = msg_mld_global_config_get_ctrl(msg);
			ipc_ack(resp_mod, cmd, (char *)msg, sizeof(ipv6_mld_msg_s), &rc);
            break;
        case CMD_IGMP_MLD_MODE_SET:
            rc = igmp_msg_global_mld_mode_set(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_PROXY_MAC_SET:
            rc = igmp_msg_global_config_set_proxy_macaddr(resp_mod, cmd, data, len);
            break;
        case CMD_IGMP_MLD_PROXY_MAC_GET:
            rc = igmp_msg_global_config_get_proxy_macaddr(resp_mod, cmd, data, len);
            break;
        default:
            print_debug("unknown command, %d\n", msg->sub_action);
            break;
    }
    
    return rc;
    
}


ipc_t msg_mld_cmd(int resp_mod, int cmd, char *data, int len)
{
    ipv6_mld_msg_s *msg = NULL;
    ipc_t rc = IPC_OK;
    
    msg = (ipv6_mld_msg_s *)data;
    //check data length
    if(len != sizeof(ipv6_mld_msg_s)){
        print_err("unknown length, %d\n", len);
        return IPC_ERR_LEN;
    }
    
    MLD_DEBUG("msg->action:%d", msg->action);
   
    switch(msg->action){        
        case CMD_IPV6_MLD_GLOBAL_CONFIG:
            rc = msg_mld_global_config(resp_mod, cmd, data, len);
            break;
		
        case CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG:
            rc = msg_mld_multicast_vlan_config(resp_mod, cmd, data, len);
            break;
		
        case CMD_IPV6_MLD_CHANNEL_CONFIG:
            rc = msg_mld_channel_config(resp_mod, cmd, data, len);
            break;
        
        default:
            print_debug("unknown action, %d\n", msg->action);
            break;
    }
    
    return rc;
}



void mld_config_init(void)
{
    int i, j, k, rv;
    
	g_mld_global_config.control = 0;

	g_mld_global_config.mld_running = 0;
    g_mld_global_config.mld_thr_timer = (pthread_t)NULL;
	g_mld_global_config.mld_thr_input = (pthread_t)NULL;
    g_mld_global_config.mld_flag_timer = 0;
    g_mld_global_config.mld_flag_input = 0;	


	for(i = 0; i < MAX_MLD_VLANID_NUM; i++)
	{
		gp_mld_mvlan_conf[i] = NULL;
	}


	g_mld_channel.count = 0;
	g_mld_channel.channel = list_new();
	g_mld_channel.channel->del = (void(*)(void *)) mld_channel_destroy;
	
    print_debug("mld_init OK!");
	
    return;    
}


int mld_process_init(void)
{    
	print_debug("mld_process_init start\n");

    mld_config_init();

	ts_mld_if_init();   
	
    /* Start mld thread */
    ts_mld_start(&g_mld_global_config);
    
    return 0;
}


