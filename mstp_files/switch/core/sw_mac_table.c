/*
 * FileName:         -sw_mac_table.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:		   King Zhu,  Date: 2018-03-20
 * 
 */

#include <app_types.h>
#include <port_parse.h>
#include <ipc_global.h>
#include <module_interface.h>
#include <log.h>

#include <bcm/types.h>
#include <bcm/error.h>
#include <bcm/vlan.h>
#include <bcm/mcast.h>
#include <soc/types.h>
#include <bcm/tx.h>
#include <bcm/link.h>
#include <bcm/port.h>
#include <bcm/switch.h>
#include <appl/diag/dport.h>
#include <appl/diag/shell.h>
#include <bcm/l2.h>

#include "switch_err.h"
#include "switch.h"
#include <app_global.h>
#include "sw_service_port.h"
#include <pon_onu_cmd.h>
#include <sal/core/libc.h>

#include <thread_util.h>

typedef struct {
    bcm_l2_cache_addr_t *entries;
    int *indices;
    int entry_count;
    int  enable;
} bpdu_backup_t;

extern switch_mng g_switch_data;
extern sw_service_port_tbl_t g_Vport[V_PORT_MAX];
static bpdu_backup_t bpdu_backup_instance = {0};

// mac flush thread variables 

volatile int g_mac_flush_dynamic_enable = 0;
volatile int g_mac_flush_static_enable = 0;
volatile int g_mac_flush_blackhole_enable = 0;
volatile int g_mac_flush_by_port_enable = 0;
volatile int g_mac_flush_by_vlan_enable = 0;
volatile int g_mac_flush_thread_created = 0;

sw_mac_config_msg g_mac_flush_msg;

volatile int g_mac_flush_dynamic_busy   = 0;
volatile int g_mac_flush_static_busy     = 0;
volatile int g_mac_flush_blackhole_busy  = 0;
volatile int g_mac_flush_by_port_busy    = 0;
volatile int g_mac_flush_by_vlan_busy    = 0;

//Modefine by sammy@2018/10/23
//static int sw_mac_addr_get(int unit, bcm_l2_addr_t *l2addr, void *user_data)
int sw_mac_addr_get(int unit, bcm_l2_addr_t *l2addr, void *user_data)
{
	int i = 0;
    sw_mac_show_arg *mac_arg = (sw_mac_show_arg *)user_data;
    sw_mac_addr_tab * tmp = mac_arg->out + mac_arg->count;
    int port;
    int ret;
    unsigned char mac1[MAC_ADDR_SIZE];
    unsigned char mac2[MAC_ADDR_SIZE];

	if(mac_arg->count >= SW_MACADDR_ENTRY_MAX_NUM){
      		return 0;
	}
	
  //print_debug("count =%d", mac_arg->count);
  if(l2addr->mac[0]&0x1){    /* multicast address  */
      return 0;
  }

    #if 0   //modified by mandy @20191109
	/*MAC learn from Virtual Ports translated to PON port*/
	for(i = V_PORT_MIN; i < V_PORT_MAX; i++){
		if((l2addr->port) == g_Vport[i].gport){
			PRINT_LOG(PRINT_VAL, "l2addr->port=[0x%x] g_Vport[%d].gport=0x%x", l2addr->port, i, g_Vport[i].gport);
			l2addr->port = ponif_panel_to_sw(g_Vport[i].pon_id);
			PRINT_LOG(PRINT_VAL, "l2addr->port=%d g_Vport[%d].pon_id=%d", l2addr->port, i, g_Vport[i].pon_id);
			break;
		}else
			continue;
	}
    #else
    if(BCM_GPORT_IS_VLAN_PORT(l2addr->port)){
        bcm_vlan_port_t vlan_port;
    
        bcm_vlan_port_t_init(&vlan_port);
        vlan_port.flags = BCM_VLAN_PORT_WITH_ID;
        vlan_port.vlan_port_id = l2addr->port;
        ret = bcm_vlan_port_find(TS_UNIT, &vlan_port);
        if(ret != 0){
            print_warn("==>[Error] fail, l2addr->port = 0x%x, %s!", l2addr->port, bcm_errmsg(ret));
            return 0;
        }
        port = BCM_GPORT_LOCAL_GET(vlan_port.port);
        if(port != -1){
            l2addr->port = port;
        }
        else if(BCM_GPORT_IS_UCAST_SUBSCRIBER_QUEUE_GROUP(vlan_port.port)
                 || BCM_GPORT_IS_UCAST_QUEUE_GROUP(vlan_port.port)){
            bcm_gport_t phy_gport;
            int num_cos;
            uint32 flags;
            ret = bcm_cosq_gport_get(TS_UNIT, vlan_port.port, &phy_gport, &num_cos, &flags);
            if(ret != 0){
                print_warn("==>[Error] fail, vlan_port.port = 0x%x, %s!", vlan_port.port, bcm_errmsg(ret));
                return 0;
            }
            //print_debug("==>[Info] l2addr->port = 0x%x, vlan_port.port = 0x%x, phy_gport = 0x%x", l2addr->port, vlan_port.port, phy_gport);
            l2addr->port = phy_gport;
        }
        else{
            print_debug("==>[Warning] l2addr->port = 0x%x, vlan_port.port = 0x%x!", l2addr->port, vlan_port.port);
            l2addr->port = -1;
        }
        if(vlan_port.vlan_port_id >= 0x44000001)
        {
          uint32 sp_idx = vlan_port.vlan_port_id - 0x44000001;
          tmp->pon_id = g_Vport[sp_idx].pon_id;
          tmp->onu_id = g_Vport[sp_idx].onu_id;
          tmp->gem_idx = g_Vport[sp_idx].gem_idx;
          tmp->gemport_id = g_Vport[sp_idx].gemport_id;
        }
        else
          printf("==>[Error] Unknown vlan port id 0x%x", vlan_port.vlan_port_id);
    }
    #endif  //ended

  switch(mac_arg->in->type)
  {
    case SW_MAC_ALL:
        {
            mac_arg->count = mac_arg->count + 1;
            tmp->flags = l2addr->flags;
            if(tmp->flags&BCM_L2_STATIC){
		if(((l2addr->flags&BCM_L2_DISCARD_SRC) == 0)&&
            		((l2addr->flags&BCM_L2_DISCARD_DST) == 0)){ 
                    tmp->type = SW_MAC_STATIC;
		}else if(((l2addr->flags&BCM_L2_DISCARD_SRC) != 0)&&
            		((l2addr->flags&BCM_L2_DISCARD_DST) != 0)){ 
                    tmp->type = SW_MAC_BLACKHOLE;
		}
            }else{
                tmp->type = SW_MAC_DYNAMIC;
            }
						
            tmp->port_id = ((l2addr->flags & BCM_L2_TRUNK_MEMBER) ? (l2addr->tgid):(l2addr->port));
	    if(l2addr->flags & BCM_L2_TRUNK_MEMBER){
		tmp->is_port_in_trunk = 1;
	    }
            tmp->vlan_id = l2addr->vid;
						PRINT_LOG(PRINT_VAL, "l2addr port=0x%x vid=%d", l2addr->port, l2addr->vid);
						PRINT_LOG(PRINT_VAL, "port_id=%d", tmp->port_id);
            memcpy(tmp->mac.addr,l2addr->mac, MAC_ADDR_SIZE);
        }
        break;
    case SW_MAC_STATIC:
        if (((l2addr->flags&BCM_L2_STATIC) != 0)&&
            ((l2addr->flags&BCM_L2_DISCARD_SRC) == 0)&&
            ((l2addr->flags&BCM_L2_DISCARD_DST) == 0))
        {
            tmp->type = SW_MAC_STATIC;
            mac_arg->count = mac_arg->count + 1;
            tmp->flags = l2addr->flags;
            tmp->port_id = ((l2addr->flags & BCM_L2_TRUNK_MEMBER) ? (l2addr->tgid):(l2addr->port));
	    if(l2addr->flags & BCM_L2_TRUNK_MEMBER){
		tmp->is_port_in_trunk = 1;
	    }
            tmp->vlan_id = l2addr->vid;
            memcpy(tmp->mac.addr,l2addr->mac, MAC_ADDR_SIZE);
        }
        break;
    case SW_MAC_DYNAMIC:
        if ((l2addr->flags&BCM_L2_STATIC) == 0) {
            tmp->type = SW_MAC_DYNAMIC;
            mac_arg->count = mac_arg->count + 1;
            tmp->flags = l2addr->flags;
            tmp->port_id = ((l2addr->flags & BCM_L2_TRUNK_MEMBER) ? (l2addr->tgid):(l2addr->port));
	    if(l2addr->flags & BCM_L2_TRUNK_MEMBER){
		tmp->is_port_in_trunk = 1;
	    }
            tmp->vlan_id = l2addr->vid;
            memcpy(tmp->mac.addr,l2addr->mac, MAC_ADDR_SIZE);
        }
        break;
    case SW_MAC_BLACKHOLE:
        if (((l2addr->flags&BCM_L2_STATIC) != 0)&&((l2addr->flags&BCM_L2_DISCARD_SRC) != 0)&&((l2addr->flags&BCM_L2_DISCARD_DST) != 0)) {
            mac_arg->count = mac_arg->count + 1;
            tmp->type = SW_MAC_BLACKHOLE;
            tmp->flags = l2addr->flags;
            tmp->port_id = ((l2addr->flags & BCM_L2_TRUNK_MEMBER) ? (l2addr->tgid):(l2addr->port));
	    if(l2addr->flags & BCM_L2_TRUNK_MEMBER){
		tmp->is_port_in_trunk = 1;
	    }
            tmp->vlan_id = l2addr->vid;
            memcpy(tmp->mac.addr,l2addr->mac, MAC_ADDR_SIZE);
        }
        break;
    case SW_MAC_LOCATION:
#if 0
        if (memcmp(&(mac_arg->in->mac),&(l2addr->mac),6) == 0) {
            mac_arg->count = mac_arg->count + 1;
            tmp->flags = l2addr->flags;
            tmp->port_id = (!(l2addr->flags & BCM_L2_TRUNK_MEMBER) ? (l2addr->port):(l2addr->tgid+TRUNK_NUM_START+1));
            tmp->vlan_id = l2addr->vid;
            memcpy(tmp->mac.addr,l2addr->mac, MAC_ADDR_SIZE);
        }
#endif 
        for(i = 0; i < MAC_ADDR_SIZE; i++)
        {
            mac1[i] = mac_arg->in->mac.addr[i] & mac_arg->in->mac_mask.addr[i];
            mac2[i] = l2addr->mac[i] & mac_arg->in->mac_mask.addr[i];
        }

        if (memcmp(mac1, mac2, 6) == 0) 
        {
            mac_arg->count = mac_arg->count + 1;
            tmp->flags = l2addr->flags;
            tmp->port_id = ((l2addr->flags & BCM_L2_TRUNK_MEMBER) ? (l2addr->tgid):(l2addr->port));
	    if(l2addr->flags & BCM_L2_TRUNK_MEMBER){
		tmp->is_port_in_trunk = 1;
	    }
            tmp->vlan_id = l2addr->vid;
            memcpy(tmp->mac.addr,l2addr->mac, MAC_ADDR_SIZE);
        }

        break;
    case SW_MAC_PORT:
	if(mac_arg->in->port_id == 0){
        	if (mac_arg->in->port_id == l2addr->port){
               		mac_arg->count = mac_arg->count + 1;
                        tmp->flags = l2addr->flags;
                        tmp->port_id = ((l2addr->flags & BCM_L2_TRUNK_MEMBER) ? (l2addr->tgid):(l2addr->port));
                	if(l2addr->flags & BCM_L2_TRUNK_MEMBER){
                        	tmp->is_port_in_trunk = 1;
                	}
                	tmp->vlan_id = l2addr->vid;
                	memcpy(tmp->mac.addr,l2addr->mac, MAC_ADDR_SIZE);
                	if(tmp->flags&BCM_L2_STATIC){
                        	if(((l2addr->flags&BCM_L2_DISCARD_SRC) == 0)&&
                                        ((l2addr->flags&BCM_L2_DISCARD_DST) == 0)){
                                	tmp->type = SW_MAC_STATIC;
                                 }else if(((l2addr->flags&BCM_L2_DISCARD_SRC) != 0)&&
                                        ((l2addr->flags&BCM_L2_DISCARD_DST) != 0)){
                                        tmp->type = SW_MAC_BLACKHOLE;
                                  }
                        }else{
                         	tmp->type = SW_MAC_DYNAMIC;
                         }                      
                        }
          }
      
        else{
	if (mac_arg->in->port_id == l2addr->port || mac_arg->in->port_id == l2addr->tgid) {
		mac_arg->count = mac_arg->count + 1;
		tmp->flags = l2addr->flags;
		tmp->port_id = ((l2addr->flags & BCM_L2_TRUNK_MEMBER) ? (l2addr->tgid):(l2addr->port));
		if(l2addr->flags & BCM_L2_TRUNK_MEMBER){
			tmp->is_port_in_trunk = 1;
		}
		tmp->vlan_id = l2addr->vid;
		memcpy(tmp->mac.addr,l2addr->mac, MAC_ADDR_SIZE);
		if(tmp->flags&BCM_L2_STATIC){
			if(((l2addr->flags&BCM_L2_DISCARD_SRC) == 0)&&
					((l2addr->flags&BCM_L2_DISCARD_DST) == 0)){
				tmp->type = SW_MAC_STATIC;
			}else if(((l2addr->flags&BCM_L2_DISCARD_SRC) != 0)&&
					((l2addr->flags&BCM_L2_DISCARD_DST) != 0)){
				tmp->type = SW_MAC_BLACKHOLE;
			}
		}else{
			tmp->type = SW_MAC_DYNAMIC;
		}
	}
       }
        break;
    case SW_MAC_VLAN:
	if (mac_arg->in->vlan_id == l2addr->vid) {
		mac_arg->count = mac_arg->count + 1;
		tmp->flags = l2addr->flags;
		tmp->port_id = ((l2addr->flags & BCM_L2_TRUNK_MEMBER) ? (l2addr->tgid):(l2addr->port));
		if(l2addr->flags & BCM_L2_TRUNK_MEMBER){
			tmp->is_port_in_trunk = 1;
		}
		tmp->vlan_id = l2addr->vid;
		memcpy(tmp->mac.addr,l2addr->mac, MAC_ADDR_SIZE);
		if(tmp->flags&BCM_L2_STATIC){
			if(((l2addr->flags&BCM_L2_DISCARD_SRC) == 0)&&
					((l2addr->flags&BCM_L2_DISCARD_DST) == 0)){
				tmp->type = SW_MAC_STATIC;
			}else if(((l2addr->flags&BCM_L2_DISCARD_SRC) != 0)&&
					((l2addr->flags&BCM_L2_DISCARD_DST) != 0)){
				tmp->type = SW_MAC_BLACKHOLE;
			}
		}else{
			tmp->type = SW_MAC_DYNAMIC;
		}
	}
        break;
}
  return 0;
}

int sw_bsp_gpon_onu_if_show_onu_sn(gpon_plat_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    unsigned int len;

    msg->action = ACT_GPON_ONU_IF_CFG_GET_TYPE;
    msg->sub_action = SUB_ACT_GPON_GET_ONU_SN;

    rv = ipc_get_exec(MODULE_PON, CMD_GPON_ONU_IF_CFG,
                    (unsigned char *)(msg), sizeof(gpon_plat_msg),
                    (unsigned char *)(msg), &len
                    , &rc);
    if(RT_OK != rv){
        print_warn("==>[Error] ipc_set_exec fail, rv = %d!\n", rv);
        return rv;
    }

    return rc;
}

int sw_ont_mac_addr_get_all(int unit, bcm_l2_addr_t *l2addr, void *user_data)
{
    int i = 0;
    sw_ont_mac_show_arg *mac_arg = (sw_ont_mac_show_arg *)user_data;
    sw_ont_mac_addr_tab * tmp = mac_arg->out + mac_arg->count;
    int port;
    int ret;
    unsigned char mac1[MAC_ADDR_SIZE];
    unsigned char mac2[MAC_ADDR_SIZE];
    gpon_plat_msg msg = {0};
    int rv = 0;
    size_t sn_size;
    sn_size = 13;

    if(mac_arg->count >= SW_MACADDR_ENTRY_MAX_NUM)
      return 0;
    if(l2addr->mac[0]&0x1)    /* multicast address  */
      return 0;
    
    if(BCM_GPORT_IS_VLAN_PORT(l2addr->port)){
        bcm_vlan_port_t vlan_port;

        bcm_vlan_port_t_init(&vlan_port);
        vlan_port.flags = BCM_VLAN_PORT_WITH_ID;
	vlan_port.vlan_port_id = l2addr->port;
        ret = bcm_vlan_port_find(TS_UNIT, &vlan_port);
        if(ret != 0){
            print_warn("==>[Error] fail, l2addr->port = 0x%x, %s!", l2addr->port, bcm_errmsg(ret));
            return 0;
        }
        port = BCM_GPORT_LOCAL_GET(vlan_port.port);
        if(port != -1){
            l2addr->port = port;
        }
        else if(BCM_GPORT_IS_UCAST_SUBSCRIBER_QUEUE_GROUP(vlan_port.port)
                 || BCM_GPORT_IS_UCAST_QUEUE_GROUP(vlan_port.port)){
            bcm_gport_t phy_gport;
            int num_cos;
            uint32 flags;
            ret = bcm_cosq_gport_get(TS_UNIT, vlan_port.port, &phy_gport, &num_cos, &flags);
            if(ret != 0){
                print_warn("==>[Error] fail, vlan_port.port = 0x%x, %s!", vlan_port.port, bcm_errmsg(ret));
                return 0;
            }
            print_debug("==>[Info] l2addr->port = 0x%x, vlan_port.port = 0x%x, phy_gport = 0x%x", l2addr->port, vlan_port.port, phy_gport);
            l2addr->port = phy_gport;
        }
        else{
            print_debug("==>[Warning] l2addr->port = 0x%x, vlan_port.port = 0x%x!", l2addr->port, vlan_port.port);
            l2addr->port = -1;
        }
         if(vlan_port.vlan_port_id >= 0x44000001)
         {
	   mac_arg->count = mac_arg->count + 1;
           uint32 sp_idx = vlan_port.vlan_port_id - 0x44000001;
           tmp->pon_id = g_Vport[sp_idx].pon_id;
           tmp->onu_id = g_Vport[sp_idx].onu_id;
	   tmp->gem_idx = g_Vport[sp_idx].gem_idx;
           tmp->gemport_id = g_Vport[sp_idx].gemport_id;

	   msg.dev_id = 0;
           msg.pon_id = tmp->pon_id - 1;
           msg.onu_id = tmp->onu_id;
           rv = sw_bsp_gpon_onu_if_show_onu_sn(&msg);

	   strncpy(tmp->sn, msg.msg, sn_size);
	   tmp->flags = l2addr->flags;
           tmp->port_id = (!(l2addr->flags & BCM_L2_TRUNK_MEMBER) ? (l2addr->port):(l2addr->tgid+TRUNK_NUM_START+1));
           tmp->vlan_id = l2addr->vid;
           memcpy(tmp->mac.addr,l2addr->mac, MAC_ADDR_SIZE);
         }
         else
           printf("==>[Error] Unknown vlan port id 0x%x", vlan_port.vlan_port_id);

    }

    return 0;
}

int sw_ont_mac_addr_get(int unit, bcm_l2_addr_t *l2addr, void *user_data)
{
    int i = 0;
    sw_ont_mac_show_arg *mac_arg = (sw_ont_mac_show_arg *)user_data;
    sw_ont_mac_addr_tab * temp = mac_arg->out + mac_arg->count;
    int port;
    int ret;
    unsigned char mac1[MAC_ADDR_SIZE];
    unsigned char mac2[MAC_ADDR_SIZE];
    gpon_plat_msg msg = {0};
    int rv = 0;
    size_t sn_size;
    sn_size = 13;
    int flag_onu = 0, flag_pon =0;
    
    if(mac_arg->count >= SW_MACADDR_ENTRY_MAX_NUM)
      return 0;
    if(l2addr->mac[0]&0x1)    /* multicast address  */
      return 0;

    if(BCM_GPORT_IS_VLAN_PORT(l2addr->port)){
        bcm_vlan_port_t vlan_port;

        bcm_vlan_port_t_init(&vlan_port);
        vlan_port.flags = BCM_VLAN_PORT_WITH_ID;
        vlan_port.vlan_port_id = l2addr->port;
        ret = bcm_vlan_port_find(TS_UNIT, &vlan_port);
        if(ret != 0){
            print_warn("==>[Error] fail, l2addr->port = 0x%x, %s!", l2addr->port, bcm_errmsg(ret));
            return 0;
        }
        port = BCM_GPORT_LOCAL_GET(vlan_port.port);
        if(port != -1){
            l2addr->port = port;
        }
        else if(BCM_GPORT_IS_UCAST_SUBSCRIBER_QUEUE_GROUP(vlan_port.port)
                 || BCM_GPORT_IS_UCAST_QUEUE_GROUP(vlan_port.port)){
            bcm_gport_t phy_gport;
            int num_cos;
            uint32 flags;
            ret = bcm_cosq_gport_get(TS_UNIT, vlan_port.port, &phy_gport, &num_cos, &flags);
            if(ret != 0){
                print_warn("==>[Error] fail, vlan_port.port = 0x%x, %s!", vlan_port.port, bcm_errmsg(ret));
                return 0;
            }

            print_debug("==>[Info] l2addr->port = 0x%x, vlan_port.port = 0x%x, phy_gport = 0x%x", l2addr->port, vlan_port.port, phy_gport);
            l2addr->port = phy_gport;
        }
        else{
            print_debug("==>[Warning] l2addr->port = 0x%x, vlan_port.port = 0x%x!", l2addr->port, vlan_port.port);
            l2addr->port = -1;
        }
	if(vlan_port.vlan_port_id >= 0x44000001){
        	uint32 sp_idx = vlan_port.vlan_port_id - 0x44000001;
		if(mac_arg->in->ont_flag == 1 && g_Vport[sp_idx].pon_id == mac_arg->in->pon_id && g_Vport[sp_idx].onu_id == mac_arg->in->onu_id)
			flag_onu = 1;
		else if(g_Vport[sp_idx].pon_id == mac_arg->in->pon_id && mac_arg->in->ont_flag == 0)
			flag_pon = 1;
		if(flag_pon || flag_onu){
			mac_arg->count = mac_arg->count + 1;
           		temp->pon_id = g_Vport[sp_idx].pon_id;
           		temp->onu_id = g_Vport[sp_idx].onu_id;
           		temp->gem_idx = g_Vport[sp_idx].gem_idx;
           		temp->gemport_id = g_Vport[sp_idx].gemport_id;

           		msg.dev_id = 0;
           		msg.pon_id = temp->pon_id - 1;
           		msg.onu_id = temp->onu_id;
           		rv = sw_bsp_gpon_onu_if_show_onu_sn(&msg);

           		strncpy(temp->sn, msg.msg, sn_size);
         		temp->flags = l2addr->flags;
         		temp->port_id = (!(l2addr->flags & BCM_L2_TRUNK_MEMBER) ? (l2addr->port):(l2addr->tgid+TRUNK_NUM_START+1));
         		temp->vlan_id = l2addr->vid;
         		memcpy(temp->mac.addr,l2addr->mac, MAC_ADDR_SIZE);

			}
                }
         }


    return 0;
}


int sw_mac_learn_limit_ena_dis_set(oltport pbmp, u32_t count)
{
	int rv;
	int unit = 0;
	if(count == 1){
		rv = bcm_l2_learn_limit_enable(unit);
		if(rv){
			print_err("l2 learn limit set enable failed. %s", bcm_errmsg(rv));
			return RT_ERR;
		}
			
	}else{
		rv = bcm_l2_learn_limit_disable(unit);
		if(rv){
			print_err("l2 learn limit set disable failed. %s", bcm_errmsg(rv));
			return RT_ERR;
		}
	}

	return rv;
}
int sw_mac_learn_limit_set(oltport pbmp, u32_t count)
{
    u32_t port_id = 0, phy_port_id = 0;
    int rv = 0, rc = 0;
    bcm_l2_learn_limit_t l2_learn_limit;
    memset(&l2_learn_limit, 0x00, sizeof(bcm_l2_learn_limit_t));  
    ForeachAllPort(port_id){
		phy_port_id = if_panel_to_sw(port_id); 
        if(oltport_is_member(phy_port_id, pbmp)){  			
			PRINT_LOG(PRINT_VAL, "port_id[%d] phy_port[%d]", port_id, phy_port_id);
            l2_learn_limit.port = phy_port_id;
            l2_learn_limit.limit = count;
            l2_learn_limit.flags = BCM_L2_LEARN_LIMIT_PORT;
            l2_learn_limit.flags |= BCM_L2_LEARN_LIMIT_ACTION_DROP;
            if((rc = bcm_l2_learn_limit_set(0, &l2_learn_limit)) != BCM_E_NONE){
                print_err("l2 learn limit set failed. %s", bcm_errmsg(rc));
                return RT_ERR;
            }
			
            if((rc = bcm_l2_addr_delete_by_port(0, -1, phy_port_id, BCM_L2_DELETE_NO_CALLBACKS )) != BCM_E_NONE){
                print_err("l2 delete by port failed. %s", bcm_errmsg(rc));
                return RT_ERR;
            }

            g_switch_data.port_tab[port_id].mac_learn_limit_count = count;
            return RT_OK;
        }
    }
    return ERR_PORT_NONE;
}


int sw_mac_learn_limit_get(oltport pbmp, u32_t *count)
{
	u32_t port_id = 0, phy_port_id = 0;
	int rv = 0, rc = 0;
	int unit = 0;
	bcm_l2_learn_limit_t l2_learn_limit;
	memset(&l2_learn_limit, 0x00, sizeof(bcm_l2_learn_limit_t));  
	ForeachAllPort(port_id){
		phy_port_id = if_panel_to_sw(port_id); 		
		if(oltport_is_member(phy_port_id, pbmp)){            
			PRINT_LOG(PRINT_VAL, "port_id[%d] phy_port[%d]", port_id, phy_port_id);
			l2_learn_limit.port = phy_port_id;
			l2_learn_limit.flags = BCM_L2_LEARN_LIMIT_PORT;
			l2_learn_limit.flags |= BCM_L2_LEARN_LIMIT_ACTION_DROP;
		  if((rc = bcm_l2_learn_limit_get(unit, &l2_learn_limit)) != BCM_E_NONE){
	      print_err("l2 learn limit get failed. %s", bcm_errmsg(rc));                
				*count = g_switch_data.port_tab[port_id].mac_learn_limit_count;	

				PRINT_LOG(PRINT_VAL, "count[%d] mac_learn_limit_count[%d]", *count, g_switch_data.port_tab[port_id].mac_learn_limit_count);
				return RT_OK;
		  }
			
			*count = l2_learn_limit.limit;			
	    return RT_OK;
		}
	}

  return ERR_PORT_NONE;
}



int sw_mac_age_time_set(u32_t age_time)
{
    int rc = 0;
    
    if((rc = bcm_l2_age_timer_set(0, age_time)) != BCM_E_NONE) {
        print_err("l2 age time set failed. %s", bcm_errmsg(rc));
        return RT_ERR;
    }
	
    g_switch_data.mac_tab.age_time = age_time;
    return RT_OK;
}
int sw_mac_age_time_get(u32_t *age_time)
{
    int rc = 0;
    
    if((rc = bcm_l2_age_timer_get(0, age_time)) != BCM_E_NONE) {
        print_err("l2 age time set failed. %s", bcm_errmsg(rc));
        return RT_ERR;
    }
 
    g_switch_data.mac_tab.age_time = *age_time;
	
    return RT_OK;
}


int sw_mac_flush_all()
{
	u32_t port_id = 0;
	u32_t phy_port_id = 0;
	int unit = 0;
	int rv = 0, i = 0, state= 0, vid;

	ForeachAllPort(port_id){
		phy_port_id = if_panel_to_sw(port_id);
		rv = bcm_l2_addr_delete_by_port(0, -1, phy_port_id, BCM_L2_DELETE_STATIC);
		if(rv){
		  print_warn("mac flush dynamic: %s", bcm_errmsg(rv));
		}
	}

	/*delet MAC by cpu0*/
	//PRINT_LOG(PRINT_VAL, "delet MAC by cpu0");
	rv = bcm_l2_addr_delete_by_port(0, -1, 0, BCM_L2_DELETE_STATIC);
	if(rv){
		print_warn("mac flush port(0x%x): %s", 0, bcm_errmsg(rv));
	}

	/*delet MAC by GPORT=0x44000001*/
	//PRINT_LOG(PRINT_VAL, "delet MAC by GPORT");
	for(i = 0; i < V_PORT_MAX;i++)
	{
		if(g_Vport[i].id >= 0x44000001){
			rv = bcm_l2_addr_delete_by_port(0, -1, g_Vport[i].id, BCM_L2_DELETE_STATIC);
			if(rv){
				print_warn("mac flush port(0x%x): %s", g_Vport[i].id, bcm_errmsg(rv));
			}
		}
	}

	rv = bcm_l2_addr_delete_by_vlan(unit, 0, BCM_L2_DELETE_STATIC);
	if(rv){
			print_warn("mac flush dynamic: %s", bcm_errmsg(rv));
	}

	
	for(i = 0; i < SW_VLAN_ID_MAX;i++){
		state = g_switch_data.vlan.vlan_tab[i].state;
		if(state == TRUE){
			vid = g_switch_data.vlan.vlan_tab[i].vlan_id;
			rv = bcm_l2_addr_delete_by_vlan(unit, vid,BCM_L2_DELETE_STATIC);
				if(rv){
					print_warn("mac flush VLAN(0x%x): %s", g_Vport[i].id, bcm_errmsg(rv));
				}
		}

	}
	return rv;
}


int sw_mac_flush_dynamic(void)
{
    u32_t port_id = 0;
    u32_t phy_port_id = 0;
    int rc = 0;

    ForeachAllPort(port_id) {
        phy_port_id = if_panel_to_sw(port_id);

        rc = bcm_l2_addr_delete_by_port(
                0,
                -1,
                phy_port_id,
                0
        );

        if (rc) {
            print_err("mac flush dynamic: %s", bcm_errmsg(rc));
        }
    }

    return RT_OK;
}


/*  Add by sammy@2018/11/7  */
int sw_mac_flush_static()
{
    u32_t port_id = 0;
	u32_t phy_port_id = 0;
    int rv = 0, rc = 0;
    ForeachAllPort(port_id){    
        phy_port_id = if_panel_to_sw(port_id); 
        rc = bcm_l2_addr_delete_by_port(0, -1,  phy_port_id, BCM_L2_DELETE_STATIC);
        if(rc){
            print_err("mac flush static: %s", bcm_errmsg(rc));
        }
    }
	
	return RT_OK;
}

int sw_mac_flush_black_hole()
{
    u32_t vlan_id = 0;
    int rv = 0, rc = 0;
    /*
        ForeachVlan(vlan_id) { 
                rc = bcm_l2_addr_delete_by_vlan_port(0, vlan_id,-1, 0,BCM_L2_DELETE_STATIC);
        }
	*/
	rc = bcm_l2_addr_delete_by_port(0, -1,  0, BCM_L2_DELETE_STATIC);
	return RT_OK;
}



/* End adding by sammy@2018/11/7 */

int sw_mac_flush_by_port(oltport pbmp, uint32 phy_port)
{
  int rv = 0;
  bcm_vlan_port_t vlan_port;
  int vlan_port_id, index;
  int phy_portId;

  if(oltport_is_member(phy_port, pbmp)){
    PRINT_LOG(PRINT_VAL, "pbmp:0x%x%x phy_port:%d", pbmp.pbmp[1],  pbmp.pbmp[0], phy_port);

    if(phy_port >= SYS_PON_PORT_MIN   && phy_port <= SYS_PON_PORT_MAX) {
      for(vlan_port_id = VLAN_PORT_ID_MIN, index = 0; vlan_port_id <= VLAN_PORT_ID_MAX; vlan_port_id++){
        bcm_vlan_port_t_init(&vlan_port);
        vlan_port.flags = BCM_VLAN_PORT_WITH_ID;
        vlan_port.vlan_port_id = vlan_port_id;

        rv = bcm_vlan_port_find(TS_UNIT, &vlan_port);
        if(rv != 0){
          continue;
        }
        phy_portId = BCM_GPORT_LOCAL_GET(vlan_port.port);
        if (phy_portId == phy_port){
          rv = bcm_l2_addr_delete_by_port(0, -1, vlan_port.vlan_port_id, BCM_L2_DELETE_STATIC);

          if(rv){
            print_err("mac flush port: %s", bcm_errmsg(rv));
            return RT_ERR;
          }
        }
      }
    }
    else {

      rv = bcm_l2_addr_delete_by_port(0, -1, phy_port, BCM_L2_DELETE_STATIC);
      if(rv){
        print_err("mac flush port: %s", bcm_errmsg(rv));
        return RT_ERR;
      }
    }
  }
  return RT_OK;
}

int sw_mac_flush_by_port_by_trunk(uint32 trunk_port)
{
	print_debug("trunk id to flush by port %d \n",trunk_port);
	char bcm_trunk_mac_clear_str[32];
	memset(bcm_trunk_mac_clear_str, 0, sizeof(bcm_trunk_mac_clear_str));
	sprintf(bcm_trunk_mac_clear_str, "l2 clear TrunkGroupID=%u", trunk_port);
	print_debug("trunk group mac clear string (%s) \n",bcm_trunk_mac_clear_str);
	sh_process_command(0,bcm_trunk_mac_clear_str);
		
	return RT_OK;
}

int sw_mac_flush_by_vlan(u16_t vlan_id)
{
    int rv = 0;
		int unit = 0;
    //PRINT_LOG(PRINT_VAL, "VLAN=%d", vlan_id);
    rv = bcm_l2_addr_delete_by_vlan(unit, vlan_id, BCM_L2_DELETE_STATIC);
    if(rv){
        print_err("mac flush dynamic: %s", bcm_errmsg(rv));
    }

		
    rv = bcm_l2_addr_delete_by_vlan(unit, 0, BCM_L2_DELETE_STATIC);
    if(rv){
        print_err("mac flush dynamic: %s", bcm_errmsg(rv));
    }
		
    return RT_OK;
}

int sw_mac_static_addr_add(sw_mac_addr_tab *tab)
{
    bcm_l2_addr_t l2addr, l2addrTemp;
    u32_t port_phy_id = 0;
    int rc = 0;

    memset(&l2addr, 0, sizeof (bcm_l2_addr_t));
    memcpy(l2addr.mac, tab->mac.addr, sizeof (sal_mac_addr_t));
    l2addr.vid = tab->vlan_id;

    l2addr.flags |= BCM_L2_STATIC;
    port_phy_id = if_panel_to_sw(tab->port_id);
    l2addr.port = port_phy_id;
		PRINT_LOG(PRINT_VAL, "l2addr.port=%d port_id=%d", l2addr.port, tab->port_id);
    if (memcmp(&tab->mac, &g_switch_data.eth0, 6) == 0)
        rc = SW_E_MAC_IS_SYS;

    if ((rc = bcm_l2_addr_get(0, l2addr.mac, l2addr.vid, &l2addrTemp)) != BCM_E_NONE){
        if ((rc = bcm_l2_addr_add(0, &l2addr)) != BCM_E_NONE) { 
            print_err("bcm add l2 mac addr failed. %s", bcm_errmsg(rc));
            return rc;
        }
    }else{
        if((l2addrTemp.flags&BCM_L2_STATIC)==0){
            if ((rc = bcm_l2_addr_add(0, &l2addr)) != BCM_E_NONE){
                print_err("bcm add l2 mac addr failed. %s", bcm_errmsg(rc));
                return rc;
            }
        }else{
            if(((l2addrTemp.flags&BCM_L2_DISCARD_SRC)!=0)
                &&((l2addrTemp.flags&BCM_L2_DISCARD_DST)!=0)){
                rc = SW_E_MAC_BLACK_HOLE;
            }else{
                if(l2addr.port != l2addrTemp.port)  {                   
                    if ((rc = bcm_l2_addr_add(0, &l2addr)) != BCM_E_NONE){
                         print_err("bcm add l2 mac addr failed. %s", bcm_errmsg(rc));
                         return rc;
                    }
                }else
                    rc=SW_E_MAC_EXISTS;    
            }
        }
    }
    return rc;
}

int sw_mac_static_addr_del(sw_mac_addr_tab *tab)
{
    int rc = 0;

    if (memcmp(&tab->mac, &g_switch_data.eth0, 6) == 0)
        rc = SW_E_MAC_IS_SYS;
    if ((rc = bcm_l2_addr_delete(0, &tab->mac, tab->vlan_id)) != BCM_E_NONE)
        rc = RT_ERR;

    return rc;
}

int sw_mac_black_hole_addr_add(sw_mac_addr_tab *tab)
{
    bcm_l2_addr_t l2addr, l2addrTemp;
    u32_t port_phy_id = 0;
    int rc = 0;

    memset(&l2addr, 0, sizeof (bcm_l2_addr_t));
    memcpy(l2addr.mac, tab->mac.addr, sizeof (sal_mac_addr_t));
    l2addr.vid = tab->vlan_id;

    l2addr.flags = BCM_L2_STATIC|BCM_L2_DISCARD_SRC|BCM_L2_DISCARD_DST;
    
    if (memcmp(&tab->mac, &g_switch_data.eth0, 6) == 0)
        rc = SW_E_MAC_IS_SYS;
    if(g_switch_data.mac_tab.black_hole_limit > DEFAULT_MAC_BLACK_HOLE_MAX)
        return SW_E_MAC_BLACK_HOLE_EXCEED;
    
    if ((rc = bcm_l2_addr_get(0, l2addr.mac, l2addr.vid, &l2addrTemp)) != BCM_E_NONE){
        if ((rc = bcm_l2_addr_add(0, &l2addr)) != BCM_E_NONE) { 
            print_err("bcm add l2 black hole mac addr failed. %s", bcm_errmsg(rc));
            return rc;
        }
    }else{
        if((l2addrTemp.flags&BCM_L2_STATIC)==0){
            if ((rc = bcm_l2_addr_add(0, &l2addr)) != BCM_E_NONE){
                print_err("bcm add l2 black hole mac addr failed. %s", bcm_errmsg(rc));
                return rc;
            }
        }else{
            if(((l2addrTemp.flags&BCM_L2_DISCARD_SRC)==0)
                &&((l2addrTemp.flags&BCM_L2_DISCARD_DST)==0)){
                rc = SW_E_MAC_STATIC;
            }else{
                rc=SW_E_MAC_EXISTS;    
            }
        }
    }
    if(!rc) g_switch_data.mac_tab.black_hole_limit++;
    return rc;
}


int sw_mac_black_hole_addr_del(sw_mac_addr_tab *tab)
{
    int rc = 0;

    if (memcmp(&tab->mac, &g_switch_data.eth0, 6) == 0)
        rc = SW_E_MAC_IS_SYS;
    if ((rc = bcm_l2_addr_delete(0, &tab->mac, tab->vlan_id)) != BCM_E_NONE)
        rc = RT_ERR;

    return rc;
}

int sw_web_mac_flush_by_portlist(oltport pbmp)
{

    u32_t port_id = 0, phy_port_id = 0;
    int rv = 0, rc = 0;
    uint32 phy_port;
    int vlan_port_id, index;
    int phy_portId;

    ForeachAllPort(port_id)
    {

	if (oltport_is_member(port_id, pbmp))
	{
	    PRINT_LOG(PRINT_VAL, "pbmp:0x%x%x phy_port:%d", pbmp.pbmp[1], pbmp.pbmp[0], port_id);      

	    if (port_id >= SYS_PON_PORT_MIN && port_id <= SYS_PON_PORT_MAX)
	    {

		for (vlan_port_id = VLAN_PORT_ID_MIN, index = 0; vlan_port_id <= VLAN_PORT_ID_MAX; vlan_port_id++)
		{
		    bcm_vlan_port_t vlan_port;
		    bcm_vlan_port_t_init(&vlan_port);
		    vlan_port.flags = BCM_VLAN_PORT_WITH_ID;
		    vlan_port.vlan_port_id = vlan_port_id;

		    rv = bcm_vlan_port_find(TS_UNIT, &vlan_port);
		    if (rv != 0)
		    {
			continue;
		    }               
		    phy_portId = BCM_GPORT_LOCAL_GET(vlan_port.port);

		    if (phy_portId == port_id)
		    {
			rv = bcm_l2_addr_delete_by_port(0, -1, vlan_port.vlan_port_id, BCM_L2_DELETE_STATIC);

			if (rv)
			{

			    return RT_ERR;
			}
		    }
		}
	    }
	    else
	    {   
		phy_port_id = if_panel_to_sw(port_id);
		rv = bcm_l2_addr_delete_by_port(0, -1, phy_port_id, BCM_L2_DELETE_STATIC);
		if (rv)
		{
		    print_err("mac flush port: %s", bcm_errmsg(rv));
		    return RT_ERR;
		}
	    }
	}
    }   

    return RT_OK;
}

static void *sw_mac_flush_thread_func(void *arg)
{
    int rc, i;

    while (1) {

	if (g_mac_flush_dynamic_enable && !g_mac_flush_dynamic_busy) {
            g_mac_flush_dynamic_busy = 1; 
            sw_mac_flush_dynamic();
            g_mac_flush_dynamic_enable = 0; 
            g_mac_flush_dynamic_busy = 0; 
        }	

	if (g_mac_flush_static_enable && !g_mac_flush_static_busy) {
            g_mac_flush_static_busy = 1;
            sw_mac_flush_static();
	    g_mac_flush_static_enable = 0;
    	    g_mac_flush_static_busy = 0;
	}

	if (g_mac_flush_blackhole_enable && !g_mac_flush_blackhole_busy) {
    	    g_mac_flush_blackhole_busy = 1;
    	    sw_mac_flush_black_hole();
    	    g_mac_flush_blackhole_enable = 0;
    	    g_mac_flush_blackhole_busy = 0;
	}

	if (g_mac_flush_by_port_enable && !g_mac_flush_by_port_busy) {
    	    g_mac_flush_by_port_busy = 1;
    	    sw_mac_flush_by_port(g_mac_flush_msg.pbmp,
                         	g_mac_flush_msg.port_id);
    	    g_mac_flush_by_port_enable = 0;
    	    g_mac_flush_by_port_busy = 0;
	}

	if (g_mac_flush_by_vlan_enable && !g_mac_flush_by_vlan_busy) {
    	    g_mac_flush_by_vlan_busy = 1;
    	    sw_mac_flush_by_vlan(g_mac_flush_msg.vlan_id);
    	    g_mac_flush_by_vlan_enable = 0;
    	    g_mac_flush_by_vlan_busy = 0;
	}

	usleep(20 * 1000);
    } 

    return NULL;
}


void sw_mac_flush_thread_init(void)
{
    util_thread_mgmt *thread = util_thread_create(
        sw_mac_flush_thread_func,
        (const u8_t *)"dyn_mac_flush_thread",
        50
    );

    if (!thread) {
        print_debug("[ERROR] Failed to create dynamic MAC flush thread\n");
    } else {
        print_debug("[INFO] Dynamic MAC flush thread started successfully\n");
    }
}


static bcm_mac_t last_mac;
static bcm_vlan_t last_vlan;
static bcm_port_t last_port;
static int last_valid = 0;
static bcm_trunk_t last_tgid;
 
static void 
_mac_flap_cb (int unit, bcm_l2_addr_t * l2addr, int insert, void *userdata)
{
  int s;
  u8_t buf_1[16];
  u8_t buf_2[16];

  if (insert)
  {
      if (last_valid &&
	  sal_memcmp (last_mac, l2addr->mac, sizeof (bcm_mac_t)) == 0 &&
	  last_vlan == l2addr->vid && (last_port != l2addr->port || last_tgid != l2addr->tgid))
	  {
	    memset (buf_1, 0x00, sizeof (buf_1));
	    if(last_tgid !=0)
	    snprintf(buf_1, sizeof(buf_1), "CH%d",last_tgid);
	    else
	    convert_port_phy_id_to_str (buf_1, last_port);

	    memset (buf_2, 0x00, sizeof (buf_2));
	    if(l2addr->tgid !=0)
	    snprintf(buf_2, sizeof(buf_2), "CH%d",l2addr->tgid);
	    else
	    convert_port_phy_id_to_str (buf_2, l2addr->port);

        if (buf_1[0] != '\0' && buf_2[0] != '\0')
        {
	        OLT_ACTIVITY_LOG
	            (" MAC FLAP DETECTED: MAC %02x:%02x:%02x:%02x:%02x:%02x VLAN %d moved from port %s to %s",
	            l2addr->mac[0], l2addr->mac[1], l2addr->mac[2], l2addr->mac[3],
	            l2addr->mac[4], l2addr->mac[5], l2addr->vid, buf_1, buf_2);
        }
        last_valid = 0;
        }
  }
  else
  {
      sal_memcpy (last_mac, l2addr->mac, sizeof (bcm_mac_t));
      last_vlan = l2addr->vid;
      last_port = l2addr->port;
      last_valid = 1;
      
      if(l2addr->flags & BCM_L2_TRUNK_MEMBER)
      {
	 last_tgid  = l2addr->tgid;
      }
      else
	 last_tgid =0;
  }
}

ipc_t sw_mac_move_table_adaptor_cmd(int resp_mod, int cmd, char *data, int len)
{
    ipc_t rc = IPC_OK;
    int unit = 0;
    sw_mac_move_msg *msg = NULL;

    msg = (sw_mac_move_msg *)data;
    switch(msg->action){
    case CMD_SWITCH_MAC_MOVE_SET_UNSET:
        if(msg->mac_move_sts == SW_MAC_MOVE_ENABLE){
            bcm_l2_addr_register (unit, _mac_flap_cb, NULL); 
        }else if(msg->mac_move_sts == SW_MAC_MOVE_DISABLE){
            bcm_l2_addr_unregister (unit, _mac_flap_cb, NULL);
        }
        g_switch_data.mac_tab.mac_move_sts = msg->mac_move_sts;
        print_debug("g_switch_data.mac_tab.mac_move_sts %d \n",g_switch_data.mac_tab.mac_move_sts);
        break;
    
    case CMD_SWITCH_MAC_MOVE_STATUS_GET:
        msg->mac_move_sts_rsv = g_switch_data.mac_tab.mac_move_sts;
        print_debug("g_switch_data.mac_tab.mac_move_sts %d ,msg->mac_move_sts_rsv %d \n",g_switch_data.mac_tab.mac_move_sts,msg->mac_move_sts_rsv);
        ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(sw_mac_move_msg), &rc);
        print_debug("After IPC ACK g_switch_data.mac_tab.mac_move_sts %d ,msg->mac_move_sts_rsv %d \n",g_switch_data.mac_tab.mac_move_sts,msg->mac_move_sts_rsv);
        rc = RT_HAS_SEND_ACK;
        break;
    }
    return rc;
}
ipc_t sw_mac_table_adaptor_cmd(int resp_mod, int cmd, char *data, int len)
{
	int unit = 0;
    sw_mac_config_msg *mac_msg = NULL;
    ipc_t rc = IPC_OK;
    oltport pbm;
    u8_t buf[256];
    sw_mac_show_arg mac_arg;
    sw_ont_mac_show_arg ont_mac_arg;
    int shmid = 0;
		int age_time = 0;
    
    clear_oltport(pbm);
		
    memset(buf, 0x00, sizeof(buf));
    memset(&mac_arg, 0x00, sizeof(mac_arg));
    memset(&ont_mac_arg, 0x00, sizeof(ont_mac_arg));
    mac_msg = (sw_mac_config_msg *)data;
	
		//PRINT_LOG(PRINT_VAL, "action=%d", mac_msg->action);
    switch(mac_msg->action){
    case CMD_SWITCH_MAC_AGE_SET:		
        rc = sw_mac_age_time_set(mac_msg->rsv);
        break;
    case CMD_SWITCH_MAC_AGE_GET:
		//rc = sw_mac_age_time_get(&age_time);		
        mac_msg->rsv = g_switch_data.mac_tab.age_time;        
        ipc_ack(resp_mod, cmd, (u8_t *)mac_msg, sizeof(sw_mac_config_msg), &rc);
        rc = RT_HAS_SEND_ACK;
        break;
    case CMD_SWITCH_MAC_FLUSH_ALL:
				rc = sw_mac_flush_all();
        break;
    case CMD_SWITCH_MAC_FLUSH_DYNAMIC:

    	if (!g_mac_flush_thread_created) {
        	sw_mac_flush_thread_init();
        	g_mac_flush_thread_created = 1;
    	}

    	if (g_mac_flush_dynamic_busy) {
        	rc = IPC_ERR_RETRANS_MSG;
        	ipc_ack(resp_mod, cmd,
                	(u8_t *)mac_msg,
                	sizeof(sw_mac_config_msg),
                	&rc);
        	break;
    	}
    	g_mac_flush_dynamic_enable = 1;
    	rc = IPC_OK;
    	ipc_ack(resp_mod, cmd,
            	(u8_t *)mac_msg,
            	sizeof(sw_mac_config_msg),
            	&rc);

    	rc = RT_HAS_SEND_ACK;
    	break;
    case CMD_SWITCH_MAC_FLUSH_STATIC:

        if (!g_mac_flush_thread_created) {
        	sw_mac_flush_thread_init();
        	g_mac_flush_thread_created = 1;
    	}

    	if (g_mac_flush_static_busy) {
        	rc = IPC_ERR_RETRANS_MSG;
        	ipc_ack(resp_mod, cmd,
                	(u8_t *)mac_msg,
                	sizeof(sw_mac_config_msg),
                	&rc);
        	break;
    	}

    	g_mac_flush_static_enable = 1;

    	rc = IPC_OK;
    	ipc_ack(resp_mod, cmd,
            	(u8_t *)mac_msg,
            	sizeof(sw_mac_config_msg),
            	&rc);

    	rc = RT_HAS_SEND_ACK;
    	break;
    case CMD_SWITCH_MAC_FLUSH_BLACK_HOLE:

    	if (!g_mac_flush_thread_created) {
        	sw_mac_flush_thread_init();
        	g_mac_flush_thread_created = 1;
    	}

   	 if (g_mac_flush_blackhole_busy) {
        	rc = IPC_ERR_RETRANS_MSG;
        	ipc_ack(resp_mod, cmd,
                	(u8_t *)mac_msg,
                	sizeof(sw_mac_config_msg),
                	&rc);
        	break;
    	}

    	g_mac_flush_blackhole_enable = 1;

    	rc = IPC_OK;
    	ipc_ack(resp_mod, cmd,
            	(u8_t *)mac_msg,
            	sizeof(sw_mac_config_msg),
            	&rc);

    	rc = RT_HAS_SEND_ACK;
    	break;
    case CMD_SWITCH_MAC_FLUSH_BY_PORT:

    	if (!g_mac_flush_thread_created) {
        	sw_mac_flush_thread_init();
        	g_mac_flush_thread_created = 1;
    	}

    	if (g_mac_flush_by_port_busy) {
        	rc = IPC_ERR_RETRANS_MSG;
        	ipc_ack(resp_mod, cmd,
                	(u8_t *)mac_msg,
                	sizeof(sw_mac_config_msg),
                	&rc);
        	break;
    	}

    	memcpy(&g_mac_flush_msg, mac_msg, sizeof(sw_mac_config_msg));
    	g_mac_flush_by_port_enable = 1;

    	rc = IPC_OK;
    	ipc_ack(resp_mod, cmd,
            	(u8_t *)mac_msg,
            	sizeof(sw_mac_config_msg),
            	&rc);

    	rc = RT_HAS_SEND_ACK;
    	break;
    case CMD_SWITCH_MAC_FLUSH_BY_VLAN:

    	if (!g_mac_flush_thread_created) {
        	sw_mac_flush_thread_init();
        	g_mac_flush_thread_created = 1;
    	}

    	if (g_mac_flush_by_vlan_busy) {
        	rc = IPC_ERR_RETRANS_MSG;
        	ipc_ack(resp_mod, cmd,
                	(u8_t *)mac_msg,
                	sizeof(sw_mac_config_msg),
                	&rc);
        	break;
    	}

    	memcpy(&g_mac_flush_msg, mac_msg, sizeof(sw_mac_config_msg));
    	g_mac_flush_by_vlan_enable = 1;

    	rc = IPC_OK;
    	ipc_ack(resp_mod, cmd,
            	(u8_t *)mac_msg,
            	sizeof(sw_mac_config_msg),
            	&rc);

    	rc = RT_HAS_SEND_ACK;
    	break;
    case CMD_SWITCH_MAC_FLUSH_BY_PORT_BY_TRUNK:
        rc = sw_mac_flush_by_port_by_trunk(mac_msg->port_id);
        break;
    case CMD_SWITCH_MAC_STATIC_ADDR_ADD:
        rc = sw_mac_static_addr_add(mac_msg->msg);
        break;
    case CMD_SWITCH_MAC_STATIC_ADDR_DEL:
        rc = sw_mac_static_addr_del(mac_msg->msg);
        break;
    case CMD_SWITCH_MAC_BLACK_HOLE_ADDR_ADD:
        rc = sw_mac_black_hole_addr_add(mac_msg->msg);
        break;
    case CMD_SWITCH_MAC_BLACK_HOLE_ADDR_DEL:
        rc = sw_mac_black_hole_addr_del(mac_msg->msg);
        break;	
		case CMD_SWITCH_MAC_LEARN_LIMIT_EN_DIS_SET:
				rc = sw_mac_learn_limit_ena_dis_set(mac_msg->pbmp, mac_msg->rsv);
				break;
    case CMD_SWITCH_MAC_LEARN_LIMIT_SET:
        rc = sw_mac_learn_limit_set(mac_msg->pbmp, mac_msg->rsv);
        break;
    case CMD_SWITCH_MAC_LEARN_LIMIT_GET:
        rc = sw_mac_learn_limit_get(mac_msg->pbmp, &mac_msg->rsv);			
			ipc_ack(resp_mod, cmd, (u8_t *)mac_msg, sizeof(sw_mac_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
        break;
    case CMD_SWITCH_MAC_ADDR_GET:
        mac_arg.in = (sw_mac_addr_tab *)mac_msg->msg;
        PRINT_LOG(PRINT_VAL, "mac_arg.in->port_id=%d", mac_arg.in->port_id);
        mac_arg.out = get_share_memory(&shmid, (key_t)KEY_GET_MAC_ADDR
						, SW_MACADDR_ENTRY_MAX_NUM*sizeof(sw_mac_addr_tab));
        rc = bcm_l2_traverse(0, sw_mac_addr_get, &mac_arg);
        mac_msg->rsv = mac_arg.count;
				mac_msg->port_id = mac_arg.out->port_id;
				PRINT_LOG(PRINT_VAL, "port_id=%d", mac_msg->port_id);
        ipc_ack(resp_mod, cmd, (u8_t *)mac_msg, sizeof(sw_mac_config_msg), &rc);
        rc = RT_HAS_SEND_ACK;		
        share_memory_remove(mac_arg.out);
        break;
    case CMD_SWITCH_ONT_MAC_ADDR_GET_ALL:
        ont_mac_arg.in = (sw_ont_mac_addr_tab *)mac_msg->msg;
        PRINT_LOG(PRINT_VAL, "ont_mac_arg.in->port_id=%d", ont_mac_arg.in->port_id);

        ont_mac_arg.out = get_share_memory(&shmid, (key_t)KEY_GET_ONT_MAC_ADDR
                                                , SW_MACADDR_ENTRY_MAX_NUM*sizeof(sw_ont_mac_addr_tab));
        rc = bcm_l2_traverse(0, sw_ont_mac_addr_get_all, &ont_mac_arg);
        mac_msg->rsv = ont_mac_arg.count;
                                mac_msg->port_id = ont_mac_arg.out->port_id;
                                PRINT_LOG(PRINT_VAL, "port_id=%d", mac_msg->port_id);
        ipc_ack(resp_mod, cmd, (u8_t *)mac_msg, sizeof(sw_mac_config_msg), &rc);
        rc = RT_HAS_SEND_ACK;
        share_memory_remove(ont_mac_arg.out);
        break;

    case CMD_SWITCH_ONT_MAC_ADDR_GET:
        ont_mac_arg.in = (sw_ont_mac_addr_tab *)mac_msg->msg;
        PRINT_LOG(PRINT_VAL, "ont_mac_arg.in->port_id=%d", ont_mac_arg.in->port_id);

        ont_mac_arg.out = get_share_memory(&shmid, (key_t)KEY_GET_ONT_MAC_ADDR_PON
                                                , SW_MACADDR_ENTRY_MAX_NUM*sizeof(sw_ont_mac_addr_tab));
        rc = bcm_l2_traverse(0, sw_ont_mac_addr_get, &ont_mac_arg);
        mac_msg->rsv = ont_mac_arg.count;
                                mac_msg->port_id = ont_mac_arg.out->port_id;
                                PRINT_LOG(PRINT_VAL, "port_id=%d", mac_msg->port_id);
        ipc_ack(resp_mod, cmd, (u8_t *)mac_msg, sizeof(sw_mac_config_msg), &rc);
        rc = RT_HAS_SEND_ACK;
        share_memory_remove(ont_mac_arg.out);
        break;

 	case CMD_HTTP_SWITCH_MAC_FLUSH_BY_PORTLIST:
 		rc = sw_web_mac_flush_by_portlist(mac_msg->pbmp);
 		break;
         case CMD_SWITCH_BPDU_PASSTHROUGH_ENABLE_SET:
               rc = sw_bpdu_passthrough_set(&bpdu_backup_instance);
               break;
         case CMD_SWITCH_NO_BPDU_PASSTHROUGH_ENABLE_SET:
               rc = sw_no_bpdu_passthrough_set(&bpdu_backup_instance);
                break;
         case CMD_SWITCH_BPDU_PASSTHROUGH_GET:
               rc = sw_bpdu_passthrough_get(&bpdu_backup_instance, (sw_mac_config_msg*)mac_msg);
               ipc_ack(resp_mod, cmd, (u8_t *)mac_msg, sizeof(sw_mac_config_msg), &rc);
               rc = RT_HAS_SEND_ACK;
               break;

    }

    return rc;
}


int sw_bpdu_passthrough_set(bpdu_backup_t *backup)
{

        int rt = 0, idx = 0;
        int unit = 0;
        bcm_l2_cache_addr_t addr;
        int count = 0;

        if (backup && backup->entry_count > 0) {
                return 1;
        }
        backup->enable = 1; 
        rt = bcm_l2_cache_size_get(unit, &count);
        if (rt != 0) {
                print_err("Failed to get L2 cache size,\n");
                return rt;
        }

        backup->entries = malloc(count * sizeof(bcm_l2_cache_addr_t));
        backup->indices = malloc(count * sizeof(int));
        if (!backup->entries  || !backup->indices) {
                print_err("Memory allocation failed\n");
                free(backup->entries);
                free(backup->indices);
                backup->entries = NULL;
                backup->indices = NULL;
                return 1;
        }
        backup->entry_count = 0;

        for (idx = 0; idx < count; idx++) { 
                rt = bcm_l2_cache_get(unit, idx, &addr);
                if (rt != 0) 
                    continue;

                memcpy(&backup->entries[backup->entry_count], &addr, sizeof(bcm_l2_cache_addr_t));
                backup->indices[backup->entry_count] = idx;
                backup->entry_count++;


                rt = bcm_l2_cache_delete(unit, idx);
                if (rt != 0)
                        print_err("Failed to delete BPDU at index %d\n", idx);
         
        }


        return 0;
}




int sw_no_bpdu_passthrough_set(bpdu_backup_t *backup)
{


        if (!backup || !backup->entries || backup->entry_count == 0) {
                return 1;
        }
        backup->enable = 0;
        int rt = 0, idx = 0;
        int unit = 0;
        int idx_used = 0;
        for (idx = 0; idx < backup->entry_count; idx++) {
                int orig_idx = backup->indices[idx];
                rt = bcm_l2_cache_set(unit, orig_idx, &backup->entries[idx], &idx_used);
                if (rt != 0)
                        print_err("Failed to restore BPDU at index %d\n", idx);

        }

        free(backup->entries);
        free(backup->indices);
        backup->entries = NULL;
        backup->indices = NULL;
        backup->entry_count = 0;
        return 0;
}

int sw_bpdu_passthrough_get(bpdu_backup_t *backup, sw_mac_config_msg *msg)
{
        if (!backup || !msg)
                return 1;
        msg->rsv = backup->enable ? 1 : 0;
        return 0;
}

