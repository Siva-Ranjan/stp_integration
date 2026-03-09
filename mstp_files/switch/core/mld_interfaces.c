#include "mld.h"
#include <log.h>
////////////pon////////////
#include <pon_config.h>
#include <pon_onu_cmd.h>
////////////pon////////////
#include <err.h>



struct list *ts_g_mld_if;

mld_interface_s * 
ts_mld_if_find_by_vlan(unsigned short vlan)
{
	mld_interface_s *mld_if;
	struct listnode *ln;
	
	LIST_LOOP(ts_g_mld_if, mld_if, ln)
	{
		if(mld_if->vlan == vlan)
		{
			//if(NULL != node) *node = ln;
			return mld_if;
		}
	}
	
	MLD_DEBUG("mld_if [vlan = %d] not exist!!\n",vlan);

	return NULL;
}



void ts_mld_if_destroy(mld_interface_s *mld_if)
{
	/* Free the mld interface */
	if(mld_if)
	{
		free(mld_if);
		mld_if = NULL;
	}	
}


mld_interface_s* 
ts_mld_if_add(mld_mvlan_conf_s *mld_mvlan, unsigned short vlan)
{
	mld_interface_s *mld_if = NULL;
	//int isnew = TRUE;
	if(NULL == mld_mvlan)
		return NULL;

	/* Return if it already exists */
	if(mld_if = ts_mld_if_find_by_vlan(vlan))
	{
		MLD_DEBUG("mld interface [vlan = %d] already exists!",vlan);
		return mld_if;
	}

	
    /* Create*/ 	
	mld_if = (mld_interface_s*) malloc(sizeof(mld_interface_s));
	
    if (NULL == mld_if) {
		print_err("  Error, Locating memory fails.");
		return NULL;
    }

	memset(mld_if,0, sizeof(mld_interface_s));
	
	mld_if->vlan = vlan;	
	mld_if->mld_version = mld_mvlan->version;

	ts_mld_group_init(mld_if);

	/* Add the interface to the list */
	listnode_add(ts_g_mld_if, (void *)mld_if);

	MLD_DEBUG("interface = %p [vlan = %d] is added to list, count = %d ",mld_if, vlan, ts_g_mld_if->count);
	return mld_if;
	
}


bool 
ts_mld_if_del(unsigned short vlan)
{
	mld_interface_s *mld_if;	
	struct listnode  *ln, *ln2;
	
	LIST_LOOP2(ts_g_mld_if, mld_if, ln, ln2)
	{
		if(mld_if->vlan == vlan)
		{
			/*clear group of this interface first*/
			ts_mld_group_del_all(mld_if);
			//free
			list_delete_node(ts_g_mld_if, ln);
			return mld_if;
		}
	}LIST_LOOP2_END

	return TRUE;	
}

int
ts_mld_if_init(void)
{
	ts_g_mld_if = list_new();
	ts_g_mld_if->del = (void(*)(void *)) ts_mld_if_destroy;
	
	return 0;	
}


int
ts_mld_if_parse_phy_port(int phy_port, unsigned int omvlan, mld_interface_s *mld_if)
{
    int port_id;

	//MLD_DEBUG("phy_port = %d, omvlan = %d",phy_port, omvlan);

	if(NULL == mld_if)
		return -1;

	mld_if->phy_port = phy_port;
	
	/*get name*/
	convert_port_phy_id_to_str(mld_if->name, phy_port);
	
	port_id = if_sw_to_panel(phy_port);	
	if(0 == port_id)
		return -1;
		
	if(port_id <= SYS_PON_PORT_MAX)
	{
		/*packet is from pon port */
		mld_if->upstream = TRUE;		
	}
	else if(port_id <= SYS_PORT_MAX)
	{
		mld_if->upstream = FALSE;
	}

//	MLD_DEBUG("Packet from (%s) port_id(panel) = %d, port_name = %s",
//		mld_if->upstream?"up stream":"down stream",
//		port_id,
//		mld_if->name);
		
    if(mld_if->upstream)//up stream, packets from pon
    {
		/*get pon_id*/
		mld_if->pon_id = port_id;

	    /*get onu id*/
		int rv = 0;
		gpon_plat_msg msg;
		unsigned char *p_onu_id = NULL;
		
		memset(&msg, 0x00, sizeof(gpon_plat_msg));
		msg.dev_id = GPON_DEVICE_DEFAULT_ID;
		msg.pon_id = mld_if->pon_id - 1;
		msg.gem_port_id = omvlan;
		//MLD_DEBUG("bsp_sw2gpon_get_oun_id_by_gem_id gem_port_id = %d, msg.pon_id = %d(0~max) !", msg.gem_port_id, msg.pon_id);
		
		rv = bsp_sw2gpon_get_oun_id_by_gem_id(&msg);
		if(0 != rv){
			if(GPON_GEMPORT_RT_GEMPORT_NOT_CONFIGURED == rv){
				MLD_DEBUG("  Failure: The gemport not configured!");
			}
			else{
				MLD_DEBUG("  Error: Operation fail[%d]!", rv);
			}
			return -1;
		}
		
		p_onu_id = (UINT8 *)&msg;
		mld_if->onu_id = *p_onu_id;	

		//MLD_DEBUG("Packet from pon_id = %d, onu_id = %d",mld_if->pon_id, mld_if->onu_id);		
		
	}

	
	return 1;    
}


void ts_mld_if_timer(mld_interface_s *mld_if)
{
	time_t time_now;	
	int interval;

	if(NULL == mld_if)
		return;	
	
	time_now = time(NULL);
	interval = time_now - mld_if->refresh_time;
	if(interval < 0)
		interval = -interval;

	/*time to send query, and update the refresh time*/
	if(interval >= mld_if->query_interval)//)
	{
		MLD_DEBUG("interface [vlan = %d] query time out, interval = %d query_interval = %d, send query...", mld_if->vlan, interval,mld_if->query_interval);
		mld_if->refresh_time = time(NULL);		
		mld_if->flag_gem = 0;
		mld_if->vlan_num = 0;
		ts_mld_proxy_send_query(mld_if, NULL, MLD_PACKET_NOT_SPECIFICED_PORT, 0);
	}
	
	return 0;
}


