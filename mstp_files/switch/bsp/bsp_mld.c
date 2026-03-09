/*
 * FileName:         bsp_mld.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           Vincent.Zhu,  Date: 20190808
 * 
 */


#include <app_types.h>
#include <log.h>
#include <port_parse.h>
#include <ipc_global.h>
#include <module_interface.h>
#include <sw_vlan.h>
#include <switch_cmd.h>
#include <semaphore.h>
#include <mqueue.h>
#include <err.h>

#include <mld_conf.h>

int bsp_mld_global_ctrl_set(ipv6_mld_msg_s       *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    msg->action = CMD_IPV6_MLD_GLOBAL_CONFIG;
    msg->sub_action = CMD_IPV6_MLD_SUB_ACT_CTRL_SET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IPV6_MLD
                    , (char *)msg, sizeof(ipv6_mld_msg_s)
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}


int bsp_mld_global_ctrl_get(ipv6_mld_msg_s       *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    unsigned int rcv_len = 0;
    
    msg->action = CMD_IPV6_MLD_GLOBAL_CONFIG;
    msg->sub_action = CMD_IPV6_MLD_SUB_ACT_CTRL_GET;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_IPV6_MLD
                    , (char *)msg, sizeof(ipv6_mld_msg_s)
                    , (char *)msg, &rcv_len
                    , &rc);
    if(rv){
        print_err("ipc msg get failed. rv=%d\n", rv);
        return rv;
    }
    
    return (int)rc;
}

int bsp_mld_multicast_vlan_config_lookup_by_vlan(ipv6_mld_msg_s           *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    unsigned int rcv_len = 0;
    
    msg->action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG;
    msg->sub_action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG_GET;

    rv = ipc_get_exec(MODULE_SWITCH, CMD_IPV6_MLD
                    , (char *)msg, sizeof(ipv6_mld_msg_s)
                    , (char *)msg, &rcv_len
                    , &rc);
    if(rv){
        print_err("ipc msg get failed. rv=%d\n", rv);
        return rv;
    }
    
    return (int)rc;
}


int bsp_mld_multicast_vlan_config_add(ipv6_mld_msg_s           *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
	
    msg->action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG;
    msg->sub_action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG_ADD;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IPV6_MLD
                    , (char *)msg, sizeof(ipv6_mld_msg_s)
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}


int bsp_mld_multicast_vlan_config_set(ipv6_mld_msg_s           *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
	
//    msg->action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG;
//    msg->sub_action = CMD_IPV6_MLD_MULTICAST_VLAN_MOD_SET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IPV6_MLD
                    , (char *)msg, sizeof(ipv6_mld_msg_s)
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}


int bsp_mld_multicast_vlan_config_get(ipv6_mld_msg_s          *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    unsigned int rcv_len = 0;
    
    msg->action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG;
    msg->sub_action = CMD_IPV6_MLD_MULTICAST_VLAN_CONFIG_GET;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_IPV6_MLD
                    , (char *)msg, sizeof(ipv6_mld_msg_s)
                    , (char *)msg, &rcv_len
                    , &rc);
    if(rv){
        print_err("ipc msg get failed. rv=%d\n", rv);
        return rv;
    }
    
    return (int)rc;
}

int bsp_mld_channel_config_set(ipv6_mld_msg_s         *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
	
    msg->action = CMD_IPV6_MLD_CHANNEL_CONFIG;
    msg->sub_action = CMD_IPV6_MLD_CHANNEL_CONFIG_ADD;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IPV6_MLD
                    , (char *)msg, sizeof(ipv6_mld_msg_s)
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}

int bsp_mld_channel_config_del_by_channel_id(ipv6_mld_msg_s             *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
	
    msg->action = CMD_IPV6_MLD_CHANNEL_CONFIG;
    msg->sub_action = CMD_IPV6_MLD_CHANNEL_CONFIG_DEL_BY_CHANNEL_ID;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IPV6_MLD
                    , (char *)msg, sizeof(ipv6_mld_msg_s)
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}

int bsp_mld_channel_config_del_by_name(ipv6_mld_msg_s             *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
	
    msg->action = CMD_IPV6_MLD_CHANNEL_CONFIG;
    msg->sub_action = CMD_IPV6_MLD_CHANNEL_CONFIG_DEL_BY_NAME;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IPV6_MLD
                    , (char *)msg, sizeof(ipv6_mld_msg_s)
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}

int bsp_mld_channel_config_del_by_mcvlan(ipv6_mld_msg_s             *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
	
    msg->action = CMD_IPV6_MLD_CHANNEL_CONFIG;
    msg->sub_action = CMD_IPV6_MLD_CHANNEL_CONFIG_DEL_BY_MCVLAN;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IPV6_MLD
                    , (char *)msg, sizeof(ipv6_mld_msg_s)
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}


int bsp_mld_channel_config_del_all(ipv6_mld_msg_s             *msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
	
    msg->action = CMD_IPV6_MLD_CHANNEL_CONFIG;
    msg->sub_action = CMD_IPV6_MLD_CHANNEL_CONFIG_DEL_ALL;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IPV6_MLD
                    , (char *)msg, sizeof(ipv6_mld_msg_s)
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}

int bsp_mld_channel_config_count_get(ipv6_mld_msg_s          *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    unsigned int rcv_len = 0;
    
    msg->action = CMD_IPV6_MLD_CHANNEL_CONFIG;
    msg->sub_action = CMD_IPV6_MLD_CHANNEL_CONFIG_GET_COUNT;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_IPV6_MLD
                    , (char *)msg, sizeof(ipv6_mld_msg_s)
                    , (char *)msg, &rcv_len
                    , &rc);
    if(rv){
        print_err("ipc msg get failed. rv=%d\n", rv);
        return rv;
    }
    
    return (int)rc;
}

int bsp_mld_channel_config_get(ipv6_mld_msg_s          *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    unsigned int rcv_len = 0;
    
    msg->action = CMD_IPV6_MLD_CHANNEL_CONFIG;
    msg->sub_action = CMD_IPV6_MLD_CHANNEL_CONFIG_GET;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_IPV6_MLD
                    , (char *)msg, sizeof(ipv6_mld_msg_s)
                    , (char *)msg, &rcv_len
                    , &rc);
    if(rv){
        print_err("ipc msg get failed. rv=%d\n", rv);
        return rv;
    }
    
    return (int)rc;
}




#if 0

int bsp_btv_igmp_gen_query_interval_set(unsigned int              gen_query_interval)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    igmp_mld_msg igmp_mld_msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);

    memset(&igmp_mld_msg, 0x00, msg_len);
    
    igmp_mld_msg.action = CMD_IGMP_MLD_GLOBAL_CONFIG;
    igmp_mld_msg.sub_action = CMD_IGMP_SUB_ACT_GEN_QRY_INTRL_SET;
    memcpy((void *)&igmp_mld_msg.msg_data, (void *)&gen_query_interval, sizeof(unsigned int));
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)&igmp_mld_msg, msg_len
                    , &rc);
    if(rv) return rv;
    
    return (int)rc;
}

int bsp_btv_igmp_gen_response_time_v2_set(unsigned int  response_time_v2)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    igmp_mld_msg igmp_mld_msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);

    memset(&igmp_mld_msg, 0x00, msg_len);
    
    igmp_mld_msg.action = CMD_IGMP_MLD_GLOBAL_CONFIG;
    igmp_mld_msg.sub_action = CMD_IGMP_SUB_ACT_GEN_RSPS_TM_V2_SET;
    memcpy((void *)&igmp_mld_msg.msg_data, (void *)&response_time_v2, sizeof(unsigned int));
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)&igmp_mld_msg, msg_len
                    , &rc);
    if(rv) return rv;
    
    return (int)rc;
}

int bsp_btv_igmp_gen_response_time_v3_set(unsigned int  response_time_v3)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    igmp_mld_msg igmp_mld_msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);

    memset(&igmp_mld_msg, 0x00, msg_len);
    
    igmp_mld_msg.action = CMD_IGMP_MLD_GLOBAL_CONFIG;
    igmp_mld_msg.sub_action = CMD_IGMP_SUB_ACT_GEN_RSPS_TM_V3_SET;
    memcpy((void *)&igmp_mld_msg.msg_data, (void *)&response_time_v3, sizeof(unsigned int));
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)&igmp_mld_msg, msg_len
                    , &rc);
    if(rv) return rv;
    
    return (int)rc;
}

int bsp_btv_igmp_gen_robustness_set(unsigned int  robustness)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    igmp_mld_msg igmp_mld_msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);

    memset(&igmp_mld_msg, 0x00, msg_len);
    
    igmp_mld_msg.action = CMD_IGMP_MLD_GLOBAL_CONFIG;
    igmp_mld_msg.sub_action = CMD_IGMP_SUB_ACT_RBTNS_SET;
    memcpy((void *)&igmp_mld_msg.msg_data, (void *)&robustness, sizeof(unsigned int));
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)&igmp_mld_msg, msg_len
                    , &rc);
    if(rv) return rv;
    
    return (int)rc;
}

int bsp_btv_igmp_router_ip_set(unsigned int  router_ip)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    igmp_mld_msg igmp_mld_msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);

    memset(&igmp_mld_msg, 0x00, msg_len);
    
    igmp_mld_msg.action = CMD_IGMP_MLD_GLOBAL_CONFIG;
    igmp_mld_msg.sub_action = CMD_IGMP_SUB_ACT_ROUTER_IP_SET;
    memcpy((void *)&igmp_mld_msg.msg_data, (void *)&router_ip, sizeof(unsigned int));
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)&igmp_mld_msg, msg_len
                    , &rc);
    if(rv) return rv;
    
    return (int)rc;
}

int bsp_btv_igmp_sp_query_interval_set(unsigned int  sp_query_interval)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    igmp_mld_msg igmp_mld_msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);

    memset(&igmp_mld_msg, 0x00, msg_len);
    
    igmp_mld_msg.action = CMD_IGMP_MLD_GLOBAL_CONFIG;
    igmp_mld_msg.sub_action = CMD_IGMP_SUB_ACT_SP_QRY_INTRL_SET;
    memcpy((void *)&igmp_mld_msg.msg_data, (void *)&sp_query_interval, sizeof(unsigned int));
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)&igmp_mld_msg, msg_len
                    , &rc);
    if(rv) return rv;
    
    return (int)rc;
}

int bsp_btv_igmp_sp_query_number_set(unsigned int  sp_query_number)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    igmp_mld_msg igmp_mld_msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);

    memset(&igmp_mld_msg, 0x00, msg_len);
    
    igmp_mld_msg.action = CMD_IGMP_MLD_GLOBAL_CONFIG;
    igmp_mld_msg.sub_action = CMD_IGMP_SUB_ACT_SP_QRY_NUM_SET;
    memcpy((void *)&igmp_mld_msg.msg_data, (void *)&sp_query_number, sizeof(unsigned int));
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)&igmp_mld_msg, msg_len
                    , &rc);
    if(rv) return rv;
    
    return (int)rc;
}

int bsp_btv_igmp_sp_response_time_v2_set(unsigned int  sp_response_time_v2)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    igmp_mld_msg igmp_mld_msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);

    memset(&igmp_mld_msg, 0x00, msg_len);
    
    igmp_mld_msg.action = CMD_IGMP_MLD_GLOBAL_CONFIG;
    igmp_mld_msg.sub_action = CMD_IGMP_SUB_ACT_SP_RSPS_TM_V2_SET;
    memcpy((void *)&igmp_mld_msg.msg_data, (void *)&sp_response_time_v2, sizeof(unsigned int));
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)&igmp_mld_msg, msg_len
                    , &rc);
    if(rv) return rv;
    
    return (int)rc;
}

int bsp_btv_igmp_sp_response_time_v3_set(unsigned int  sp_response_time_v3)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    igmp_mld_msg igmp_mld_msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);

    memset(&igmp_mld_msg, 0x00, msg_len);
    
    igmp_mld_msg.action = CMD_IGMP_MLD_GLOBAL_CONFIG;
    igmp_mld_msg.sub_action = CMD_IGMP_SUB_ACT_SP_RSPS_TM_V3_SET;
    memcpy((void *)&igmp_mld_msg.msg_data, (void *)&sp_response_time_v3, sizeof(unsigned int));
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)&igmp_mld_msg, msg_len
                    , &rc);
    if(rv) return rv;
    
    return (int)rc;
}

int bsp_btv_igmp_router_timeout_v2_set(unsigned int  timeout_v2)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    igmp_mld_msg igmp_mld_msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);

    memset(&igmp_mld_msg, 0x00, msg_len);
    
    igmp_mld_msg.action = CMD_IGMP_MLD_GLOBAL_CONFIG;
    igmp_mld_msg.sub_action = CMD_IGMP_SUB_ACT_TIMEOUT_V2_SET;
    memcpy((void *)&igmp_mld_msg.msg_data, (void *)&timeout_v2, sizeof(unsigned int));
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)&igmp_mld_msg, msg_len
                    , &rc);
    if(rv) return rv;
    
    return (int)rc;
}


int bsp_igmp_global_config_get_by_vlan_id(igmp_vlan_config_info *igmp_config)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    igmp_mld_msg igmp_mld_msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int rcv_len=sizeof(igmp_vlan_config_info);
    

    memset(&igmp_mld_msg, 0x00, msg_len); 
    memcpy((void *)&igmp_mld_msg.msg_data, (void *)igmp_config, sizeof(igmp_vlan_config_info));
    
    igmp_mld_msg.action = CMD_IGMP_MLD_MULTICAST_VLAN_CONFIG;
    igmp_mld_msg.sub_action = CMD_IGMP_SUB_ACT_GET;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)&igmp_mld_msg, msg_len
                    , (char *)igmp_config, &rcv_len
                    , &rc);
    if(rv) return rv;
    
    return (int)rc;
}






/*
int bsp_igmp_groupaddr_information_get(igmp_mld_msg *igmp_mld_msg)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int rcv_len=sizeof(igmp_mld_msg);    
    
    igmp_mld_msg.action = CMD_IGMP_MLD_CONFIG;
    igmp_mld_msg.sub_action = CMD_IGMP_SUB_ACT_GET;
    
    rv = ipc_get_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)&igmp_mld_msg, msg_len
                    , (char *)igmp_mld_msg, &rcv_len
                    , &rc);
    if(rv) return rv;
    
    return (int)rc;
}
*/


int bsp_igmp_get_multicast_vlan_config_by_vlan_id(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int rcv_len=sizeof(igmp_vlan_config_info);

    msg->action = CMD_IGMP_MLD_MULTICAST_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_MULTICAST_VLAN_GET_CONFIG;
    
    rv = ipc_get_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , (char *)msg, &rcv_len
                    , &rc);
    
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}



int bsp_igmp_set_multicast_vlan_config_by_vlan_id(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int rcv_len=sizeof(igmp_vlan_config_info);

    msg->action = CMD_IGMP_MLD_MULTICAST_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_MULTICAST_VLAN_SET_CONFIG;
      
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , &rc);
    
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}


int bsp_igmp_mld_mode_set(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
  
    msg->action = CMD_IGMP_MLD_GLOBAL_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_MODE_SET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}



int bsp_igmp_mld_mvlan_set_proxy_version(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
  
    msg->action = CMD_IGMP_MLD_MULTICAST_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_MVLAN_PROXY_VERSION_SET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}

int bsp_igmp_mld_groupaddr_vlan_set_preview_count(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
  
    msg->action = CMD_IGMP_MLD_GROUPADDR_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_GROUPADDR_VLAN_PREVIEW_COUNT_SET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}



int bsp_igmp_mld_groupaddr_vlan_preview_set_cycle(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
  
    msg->action = CMD_IGMP_MLD_GROUPADDR_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_GROUPADDR_VLAN_CYCLE_SET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}


int bsp_igmp_mld_groupaddr_vlan_preview_set_interval(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
  
    msg->action = CMD_IGMP_MLD_GROUPADDR_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_GROUPADDR_VLAN_INTERVAL_SET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}

int bsp_igmp_mld_groupaddr_vlan_preview_set_single_time(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
  
    msg->action = CMD_IGMP_MLD_GROUPADDR_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_GROUPADDR_VLAN_SINGLE_TIME_SET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}

int bsp_igmp_mld_groupaddr_vlan_preview_set_total_time(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
  
    msg->action = CMD_IGMP_MLD_GROUPADDR_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_GROUPADDR_VLAN_TOTAL_TIME_SET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}

int bsp_igmp_mld_groupaddr_vlan_preview_reset(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
  
    msg->action = CMD_IGMP_MLD_GROUPADDR_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_GROUPADDR_VLAN_PREVIEW_RESET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}

int bsp_igmp_mld_mvlan_set_proxy_host_ip(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
  
    msg->action = CMD_IGMP_MLD_MULTICAST_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_MVLAN_PROXY_HOST_IP_SET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}

int bsp_igmp_mld_mvlan_set_lastmember_query_interval(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
  
    msg->action = CMD_IGMP_MLD_MULTICAST_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_MVLAN_PROXY_LAST_QUE_INTERVAL_SET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}


int bsp_igmp_mld_mvlan_set_query_interval(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
  
    msg->action = CMD_IGMP_MLD_MULTICAST_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_MVLAN_PROXY_QUE_INTERVAL_SET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}

int bsp_igmp_mld_mvlan_set_query_response(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
  
    msg->action = CMD_IGMP_MLD_MULTICAST_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_MVLAN_PROXY_QUE_RESPONSE_SET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}

int bsp_igmp_mld_mvlan_set_robust_var(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
  
    msg->action = CMD_IGMP_MLD_MULTICAST_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_MVLAN_PROXY_QUE_ROBUST_VAR_SET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}

int bsp_igmp_mld_mvlan_set_router_host_ip(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
  
    msg->action = CMD_IGMP_MLD_MULTICAST_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_MVLAN_PROXY_ROUTER_IP_SET;
    
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}






int bsp_igmp_mld_mvlan_get_count(    igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;

    unsigned int msg_len=sizeof(igmp_mld_msg);   
    
    msg->action = CMD_IGMP_MLD_GROUPADDR_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_GROUPADDR_TOTAL_COUNT_GET;
    
    rv = ipc_get_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , (char *)msg, &msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}

int bsp_igmp_mld_get_groupaddr_vlan_config(    igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;

    unsigned int msg_len=sizeof(igmp_mld_msg);  
    
    msg->action = CMD_IGMP_MLD_GROUPADDR_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_GROUPADDR_VLAN_CFG_GET;
    
    rv = ipc_get_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , (char *)msg, &msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}


int bsp_igmp_mld_get_rouetr_config_group_conut_by_mvlan(    igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;

    unsigned int msg_len=sizeof(igmp_mld_msg);
    
    msg->action = CMD_IGMP_MLD_MULTICAST_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_MVLAN_ROUTER_CFG_GROUP_COUNT_GET;
    
    rv = ipc_get_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , (char *)msg, &msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}



int bsp_igmp_mld_get_rouetr_config_group_by_mvlan(    igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;

    unsigned int msg_len=sizeof(igmp_mld_msg);
    
    msg->action = CMD_IGMP_MLD_MULTICAST_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_MVLAN_ROUTER_CFG_GROUP_GET;
    
    rv = ipc_get_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , (char *)msg, &msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}




int bsp_igmp_get_groupaddr_vlan_config_by_chanel_id(    igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;

    unsigned int msg_len=sizeof(igmp_mld_msg);
    
    msg->action = CMD_IGMP_MLD_GROUPADDR_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_GROUPADDR_VLAN_GET_CONFIG;
    
    rv = ipc_get_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , (char *)msg, &msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}



//Add by sammy@2018/8/22 for Off-line save
int bsp_igmp_get_multicast_all_vlan_config(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int rcv_len=sizeof(igmp_vlan_config_info);

    msg->action = CMD_IGMP_MLD_MULTICAST_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_MULTICAST_ALL_VLAN_GET_CONFIG;
    
    rv = ipc_get_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , (char *)msg, &rcv_len
                    , &rc);
    
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}

int bsp_igmp_get_all_channel_config(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;

    unsigned int msg_len=sizeof(igmp_mld_msg);  
    
    msg->action = CMD_IGMP_MLD_GROUPADDR_VLAN_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_GROUPADDR_VLAN_CFG_GET_ALL;
    
    rv = ipc_get_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , (char *)msg, &msg_len
                    , &rc);
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}

int bsp_igmp_set_global_proxy_mac(igmp_mld_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int rcv_len=sizeof(igmp_vlan_config_info);

    msg->action = CMD_IGMP_MLD_GLOBAL_CONFIG;
    msg->sub_action = CMD_IGMP_MLD_PROXY_MAC_SET;
      
    rv = ipc_set_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)msg, msg_len
                    , &rc);
    
    if(rv){
        print_err("ipc msg failed. rv=%d\n", rv);
        return RT_ERR;
    }
    
    return rc;
}




int bsp_igmp_get_global_proxy_mac(unsigned char* mac)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    igmp_mld_msg igmp_mld_msg;
    unsigned int msg_len=sizeof(igmp_mld_msg);
    unsigned int rcv_len;

    memset(&igmp_mld_msg, 0x00, msg_len);
    
    igmp_mld_msg.action = CMD_IGMP_MLD_GLOBAL_CONFIG;
    igmp_mld_msg.sub_action = CMD_IGMP_MLD_PROXY_MAC_GET;
    rv = ipc_get_exec(MODULE_SWITCH, CMD_IGMP_MLD
                    , (char *)&igmp_mld_msg, msg_len
                    , (char *)mac, &rcv_len
                    , &rc);
    if(rv){
        return RT_ERR;
    }
    
    return (int)rc;
}

#endif

