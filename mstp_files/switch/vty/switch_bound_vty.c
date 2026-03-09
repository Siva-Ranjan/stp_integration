
#include <zebra.h>
#include <thread.h>
#include <command.h>
#include <global.h>

#include <app_types.h>
#include <sw_bound.h>
#include <bcm/knet.h>
#include <sw_l3_route.h>
#include <app_global.h>
#include <port_parse.h>

#include <cmd_help.h>
#include <err.h>    //added by mandy @20190426
#include <tsapp_macros.h>
#include <arpa/inet.h>
#include <system.h>
#include <string.h>
/*modified by mandy @20190502*/
#if 0
/*inband init*/
DEFUN(inband_ip_config_init,
	inband_ip_config_init_cmd,
    "inband ipaddress init",
    "Inband config information."
    "Inband ipaddress config information."
    "Inband init.\n")
{
	unsigned int rv;
	unsigned int vlanid;
	char temp[128]; 

	rv = sw_bsp_inbound_ipaddr_init();
	if(rv)
    	vty_out(vty, "  Error: Inbound IP address init failed(%d).%s",rv, VTY_NEWLINE);
	return CMD_SUCCESS;

}

/*set inband information*/
DEFUN(inband_ip_config,
	inband_ip_config_cmd,
    "inband ip-address A.B.C.D A.B.C.D",
    "Set inband interface ip information\n"
    "Set the IP address of an interface\n"
    "Interface address (e.g. 202.122.1.34)\n"
    "Network mask (e.g. 255.255.255.0)\n")
{
	unsigned int rv;
	unsigned int vlanid;
	char temp[128];    

	if(vty->env.vlan_id_e == vty->env.vlan_id_s){
        vlanid = vty->env.vlan_id_s;
    }
    
	if(vlanid == 1){        
    	vty_out(vty, "  Error: Can't set inband IP address at VLAN(%d).%s", 1, VTY_NEWLINE);
    	return CMD_SUCCESS;
    }
        
	sw_bound_msg msg;
	memset(&msg, 0x00, sizeof(msg));
	msg.vlanid = vlanid;
	sprintf(msg.ip_addr, "%s", argv[0]);
	sprintf(msg.net_mask, "%s", argv[1]);
	rv = sw_bsp_inbound_ipaddr_set(&msg);
	if(rv){
    	switch(rv){
        	case -2:
            	vty_out(vty, "  Note: The outband IP and inband IP cann't be in the same subnet.[%d]%s", rv, VTY_NEWLINE);
            	break;
        	default:
            	vty_out(vty, "  Error: Inbound IP address set failed.[%d] %s", rv, VTY_NEWLINE);
            	break;
        }        
    }        
    
	return CMD_SUCCESS;

}


/*Delete inband information*/
DEFUN(inband_ip_config_del,
	inband_ip_config_del_cmd,
    "no inband",
	NO_STR
    "Del inband information.\n")
//    "<1-5> Del index of inband entry.\n")
{
	unsigned int rv;
	unsigned int vlanid;
	char temp[128]; 

	if(vty->env.vlan_id_e == vty->env.vlan_id_s)
    	vlanid = vty->env.vlan_id_s;

	sw_bound_msg msg;
	memset(&msg, 0x00, sizeof(msg));
	msg.vlanid = vlanid;
    //sprintf(msg.net_mask, "%s", argv[1]);
	rv = sw_bsp_inbound_ipaddr_all_del(&msg);
	if(rv)
    	vty_out(vty, "  Error: Deleting inbound IP address failed(%d).%s",rv, VTY_NEWLINE);
	return CMD_SUCCESS;

}


DEFUN(inband_ip_config_show,   /*set inband information*/
	inband_ip_config_show_cmd,
    "show inband ip-address",
	SHOW_STR
    "show inband interface ip information\n"
    "show the IP address of an interface\n")
{
	unsigned int rv;
	unsigned int vlanid;
	char temp[128]; 

	if(vty->env.vlan_id_e == vty->env.vlan_id_s){
    	vlanid = vty->env.vlan_id_s;
    }

	sw_bound_msg msg;
	memset(&msg, 0x00, sizeof(sw_bound_msg));
	msg.vlanid = vlanid;
	rv = sw_bsp_inbound_ipaddr_show(&msg);        
	if(rv){
    	vty_out(vty, "show inbound IP address failed(%d).%s",rv, VTY_NEWLINE);
    	return CMD_SUCCESS;
    }    
	vty_out(vty, "-----------------------------------------%s", VTY_NEWLINE);
	bcm_knet_netif_t *tmp = NULL;
	tmp = (bcm_knet_netif_t *)msg.msg;

#if 0
	vty_out(vty, "%7s %d %s","id:", tmp->id, VTY_NEWLINE);    
	vty_out(vty, "%7s %d %s","type:", tmp->type, VTY_NEWLINE);
	vty_out(vty, "%7s %d %s","flags:", tmp->flags, VTY_NEWLINE);
	vty_out(vty, "%7s %02x:%02x:%02x:%02x:%02x:%02x %s","mac:"
        ,tmp->mac_addr[0], tmp->mac_addr[1], tmp->mac_addr[2]
        ,tmp->mac_addr[3], tmp->mac_addr[4], tmp->mac_addr[5], VTY_NEWLINE);
	vty_out(vty, "%7s %d %s","vlan:", tmp->vlan, VTY_NEWLINE);
	vty_out(vty, "%7s %d %s","port:", tmp->port, VTY_NEWLINE);
	vty_out(vty, "%7s %d %s","cosq:", tmp->cosq, VTY_NEWLINE);
	vty_out(vty, "%7s %s %s","name:", tmp->name, VTY_NEWLINE);

#else
	if(!strncmp(tmp->name, "eth", strlen("eth"))){        
    	vty_out(vty, "%9s %d %s","id:", tmp->id, VTY_NEWLINE);    
    	vty_out(vty, "%9s %d %s","type:", tmp->type, VTY_NEWLINE);
    	vty_out(vty, "%9s %d %s","flags:", tmp->flags, VTY_NEWLINE);
    	vty_out(vty, "%9s %s %s","IP:", msg.ip_addr, VTY_NEWLINE);
    	vty_out(vty, "%9s %s %s","netmask:", msg.net_mask, VTY_NEWLINE);
    	vty_out(vty, "%9s %02x:%02x:%02x:%02x:%02x:%02x %s","mac:"
            ,tmp->mac_addr[0], tmp->mac_addr[1], tmp->mac_addr[2]
            ,tmp->mac_addr[3], tmp->mac_addr[4], tmp->mac_addr[5], VTY_NEWLINE);
    	vty_out(vty, "%9s %d %s","vlan:", tmp->vlan, VTY_NEWLINE);
    	vty_out(vty, "%9s %d %s","port:", tmp->port, VTY_NEWLINE);
    	vty_out(vty, "%9s %d %s","cosq:", tmp->cosq, VTY_NEWLINE);
    	vty_out(vty, "%9s %s %s","name:", tmp->name, VTY_NEWLINE);        
    }else{
    	vty_out(vty, "  No Inband configuration.%s", VTY_NEWLINE);
        #if 0
    	vty_out(vty, "%9s %d %s","id:", 0, VTY_NEWLINE);    
    	vty_out(vty, "%9s %d %s","type:", 0, VTY_NEWLINE);
    	vty_out(vty, "%9s %d %s","flags:", 0, VTY_NEWLINE);
    	vty_out(vty, "%9s %s %s","IP:", msg.ip_addr, VTY_NEWLINE);
    	vty_out(vty, "%9s %s %s","netmask:", msg.net_mask, VTY_NEWLINE);
    	vty_out(vty, "%9s %02x:%02x:%02x:%02x:%02x:%02x %s","mac:"
            ,0, 0, 0
            ,0, 0, 0, VTY_NEWLINE);
    	vty_out(vty, "%9s %d %s","vlan:", 0, VTY_NEWLINE);
    	vty_out(vty, "%9s %d %s","port:", 0, VTY_NEWLINE);
    	vty_out(vty, "%9s %d %s","cosq:", 0, VTY_NEWLINE);
    	vty_out(vty, "%9s %s %s","name:", "", VTY_NEWLINE);
        #endif

    }

#endif	
	return CMD_SUCCESS;

}
#else

DEFUN(sw_inband_ip_set,
    sw_inband_ip_set_cmd,
    "inband ip-address "CMD_IP_ADDR_FORMAT" "CMD_IP_ADDR_FORMAT,
    CMD_INBAND_IP_PROMPT
    CMD_IP_ADDRESS_PROMPT
    CMD_IP_ADDRESS_PROMPT
    CMD_IP_MASK_PROMPT)
{
    int i;
    int rv = 0;
    int index=0;
    sw_bound_msg msg = {0};
    sw_bound_msg msg1 = {0};
    sw_inbandCfg_entry_t *p_inband_cfg = NULL;
    sw_inbandCfg_entry_t *p_inband_new_cfg = NULL;
    sw_inbandCfg_table_t *p_inbandCfgTable = NULL;

    memset(&msg, 0x00, sizeof(sw_bound_msg));


    p_inband_new_cfg = (sw_inbandCfg_entry_t *)msg.msg;

    if(vty->env.vlan_id_e == vty->env.vlan_id_s){
        p_inband_new_cfg->vid = vty->env.vlan_id_s;
    }
 
    p_inband_new_cfg->ip = ntohl((UINT32)inet_addr(argv[0]));
    if(0 == p_inband_new_cfg->ip){
        vty_out(vty, "  Failure: The IP address cannot be 0.0.0.0!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    p_inband_new_cfg->mask = ntohl((UINT32)inet_addr(argv[1]));
    if(0 == p_inband_new_cfg->mask){
        vty_out(vty, "  Failure: The netmask cannot be 0.0.0.0!%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }  
   
    memset(&msg1, 0x00, sizeof(sw_bound_msg));

    TS_VTY_SHM_PARAM_DEFINE

    TS_VTY_SHM_CREAT(KEY_SW_INBAND_IP_GET_ALL, sizeof(sw_inbandCfg_table_t), p_inbandCfgTable)

    msg1.key = KEY_SW_INBAND_IP_GET_ALL;
    p_inband_cfg = (sw_inbandCfg_entry_t *)msg1.msg;
    p_inband_cfg->vid = 0;

    rv = sw_bsp_inbound_ipaddr_show(&msg1);

    if(CMD_SUCCESS != rv)
    {
                print_debug("%d...%s...inbound_not_show",__LINE__,__func__);
                VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
                goto SHM_DETACH;
    }
    
     UINT32 ip_new_net = htonl (p_inband_new_cfg->ip);
     UINT32 mask_new_net = htonl (p_inband_new_cfg->mask);
     UINT32 subnet_new = ip_new_net & mask_new_net;

     for(i = 0, index = 0; i < TS_INBAND_IP_MAX_NUM; i++){

       p_inband_cfg = &p_inbandCfgTable->entry[i];

        if(TRUE != p_inband_cfg->valid_v4) continue;

               index++;
	      
	       UINT32 ip_existing = p_inband_cfg->ip;
               UINT32 mask_existing = p_inband_cfg->mask;

               UINT32 ip_existing_net = htonl(ip_existing);
               UINT32 mask_existing_net = htonl(mask_existing);


               UINT32 subnet_existing = ip_existing_net & mask_existing_net;

               if (subnet_new == subnet_existing) 
               {
                        vty_out(vty, "  Failure: The IP address is in the same subnet as an existing configuration!%s", VTY_NEWLINE); 
			goto SHM_DETACH;       
	       }
       
	}


    rv = sw_bsp_inbound_ipaddr_set(&msg);
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        goto SHM_DETACH;
    }
    
    TS_VTY_SHM_REMOVE

    return CMD_SUCCESS;
}

ALIAS(sw_inband_ip_set,
    sw_inband_ip_address_set_cmd,
    "ip address "CMD_IP_ADDR_FORMAT" "CMD_IP_ADDR_FORMAT,
    CMD_IP_CONFIG_PROMPT
    CMD_IP_ADDRESS_PROMPT
    CMD_IP_ADDRESS_PROMPT
    CMD_IP_MASK_PROMPT);

DEFUN(sw_inband_ip_del,
    sw_inband_ip_del_cmd,
    "no inband ip-address",
    CMD_NO_PROMPT
    CMD_INBAND_IP_PROMPT
    CMD_IP_ADDRESS_PROMPT)
{
    int rv = 0;
    sw_bound_msg msg = {0};
    sw_inbandCfg_entry_t *p_inband_cfg;

    p_inband_cfg = (sw_inbandCfg_entry_t *)msg.msg;

    if(vty->env.vlan_id_e == vty->env.vlan_id_s){
        p_inband_cfg->vid = vty->env.vlan_id_s;
    }
    
    rv = sw_bsp_inbound_ipaddr_all_del(&msg);   //delete one.
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

ALIAS(sw_inband_ip_del,
    sw_inband_no_ip_address_cmd,
    "no ip address",
    CMD_NO_PROMPT
    CMD_IP_CONFIG_PROMPT
    CMD_IP_ADDRESS_PROMPT);

DEFUN(sw_inband_ip6_set,
	sw_inband_ip6_set_cmd,
	"inband ip6-address "CMD_IP6_ADDR_FORMAT" LENGTH",
	CMD_INBAND_IP6_PROMPT
	CMD_IP6_ADDRESS_PROMPT
	CMD_IP6_ADDRESS_PROMPT
	CMD_IP6_PREFIX_PROMPT)
{
	int rv = 0;
	UINT8 buf[48]={0};
	struct in6_addr temp;
	sw_bound_msg msg = {0};
	sw_inbandCfg_entry_t *p_inband_cfg;

	p_inband_cfg = (sw_inbandCfg_entry_t *)msg.msg;

	if(vty->env.vlan_id_e == vty->env.vlan_id_s){
		p_inband_cfg->vid = vty->env.vlan_id_s;
	}
	
	memset(&temp, 0, sizeof(temp));
	inet_pton(AF_INET6, argv[0], (void*)&p_inband_cfg->ip6_addr);
	if(!memcmp(&temp, &p_inband_cfg->ip6_addr, sizeof(struct in6_addr))){
		vty_out(vty, "	Failure: The IPv6 address cannot be 0:0:0:0:0:0:0:0!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	if(!strncasecmp(argv[0], "ff", 2)){
		vty_out(vty, "	Failure: The IPv6 address cannot be multicast address!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	inet_pton(AF_INET6, "::1", (void*)&temp);
	if(!memcmp(&temp, &p_inband_cfg->ip6_addr, sizeof(struct in6_addr))){
		vty_out(vty, "	Failure: The IPv6 address cannot be loopback address!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	p_inband_cfg->prefixlen = atoi(argv[1]);

	//vty_out(vty, "IPv6 address:%s,prefixlen=%d.%s",inet_ntop(AF_INET6, (void*)&p_inband_cfg->ip6_addr, buf, sizeof(buf)), p_inband_cfg->prefixlen, VTY_NEWLINE);
	//vty_out(vty, "in buf:%s.%s",buf, VTY_NEWLINE);
	rv = sw_bsp_inbound_ip6addr_set(&msg);
	if(CMD_SUCCESS != rv){
		VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;
}

ALIAS(sw_inband_ip6_set,
	sw_inband_ip6_address_set_cmd,
	"ip address "CMD_IP6_ADDR_FORMAT" LENGTH",
	CMD_IP6_CONFIG_PROMPT
	CMD_IP6_ADDRESS_PROMPT
	CMD_IP6_ADDRESS_PROMPT
	CMD_IP6_PREFIX_PROMPT);

DEFUN(sw_inband_ip6_del,
	sw_inband_ip6_del_cmd,
	"no inband ip6-address",
	CMD_NO_PROMPT
	CMD_INBAND_IP_PROMPT
	CMD_IP_ADDRESS_PROMPT)
{
	int rv = 0;
	sw_bound_msg msg = {0};
	sw_inbandCfg_entry_t *p_inband_cfg;

	p_inband_cfg = (sw_inbandCfg_entry_t *)msg.msg;

	if(vty->env.vlan_id_e == vty->env.vlan_id_s){
		p_inband_cfg->vid = vty->env.vlan_id_s;
	}
	
	rv = sw_bsp_inbound_ip6addr_all_del(&msg);	//delete one.
	if(CMD_SUCCESS != rv){
		VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;
}

ALIAS(sw_inband_ip6_del,
	sw_inband_no_ip6_address_cmd,
	"no ip6 address",
	CMD_NO_PROMPT
	CMD_IP6_CONFIG_PROMPT
	CMD_IP6_ADDRESS_PROMPT);


DEFUN(sw_inband_ip_proxy_arp_set,
    sw_inband_ip_proxy_arp_set_cmd,
    "(ip|no ip) proxy-arp",
    CMD_IP_PROMPT
    CMD_NO_PROMPT
    CMD_IP_PROMPT
    CMD_PROXY_ARP_PROMPT)
{
    int rv = 0;
    sw_bound_msg msg = {0};
    sw_inbandCfg_entry_t *p_inband_cfg;

    p_inband_cfg = (sw_inbandCfg_entry_t *)msg.msg;

    if(vty->env.vlan_id_e == vty->env.vlan_id_s){
        p_inband_cfg->vid = vty->env.vlan_id_s;
    }
    if(!strcmp(argv[0], "no"))
        p_inband_cfg->proxy_arp = FALSE;
    else
        p_inband_cfg->proxy_arp = TRUE;

    rv = sw_bsp_inbound_proxy_arp_set(&msg);
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

DEFUN(sw_inband_ip_show,
    sw_inband_ip_show_cmd,
    "show inband ip-address",
    CMD_SHOW
    CMD_INBAND_IP_PROMPT
    CMD_IP_ADDRESS_PROMPT)
{
    int rv = 0;
    sw_bound_msg msg = {0};
    sw_inbandCfg_entry_t *p_inband_cfg;
    struct in_addr ipAddr;
    
    p_inband_cfg = (sw_inbandCfg_entry_t *)msg.msg;
    
    if(vty->env.vlan_id_e == vty->env.vlan_id_s){
        p_inband_cfg->vid = vty->env.vlan_id_s;
    }

    rv = sw_bsp_inbound_ipaddr_show(&msg);  
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        return CMD_SUCCESS;
    }
    p_inband_cfg = (sw_inbandCfg_entry_t *)&msg;

    vty_out(vty, "  ----------------------------------%s", VTY_NEWLINE);
	vty_out(vty, "  Name      : %s%s", p_inband_cfg->name, VTY_NEWLINE);
    vty_out(vty, "  VLAN      : %d%s", p_inband_cfg->vid, VTY_NEWLINE);
    ipAddr.s_addr = htonl(p_inband_cfg->ip);
    vty_out(vty, "  IP        : %s%s", inet_ntoa(ipAddr), VTY_NEWLINE);
    ipAddr.s_addr = htonl(p_inband_cfg->mask);
    vty_out(vty, "  Mask      : %s%s", inet_ntoa(ipAddr), VTY_NEWLINE);
    vty_out(vty, "  MAC       : %02x:%02x:%02x:%02x:%02x:%02x%s"
                            , p_inband_cfg->mac[0], p_inband_cfg->mac[1], p_inband_cfg->mac[2]
                            , p_inband_cfg->mac[3], p_inband_cfg->mac[4], p_inband_cfg->mac[5]
                            , VTY_NEWLINE);
    vty_out(vty, "  Arp Proxy : %s%s", p_inband_cfg->proxy_arp == TRUE?"enable":"disable", VTY_NEWLINE);
    vty_out(vty, "  ----------------------------------%s", VTY_NEWLINE);

    return CMD_SUCCESS;
}

ALIAS(sw_inband_ip_show,
    sw_inband_ip_address_show_cmd,
    "show ip address",
    CMD_SHOW
    CMD_IP_CONFIG_PROMPT
    CMD_IP_ADDRESS_PROMPT);

DEFUN(sw_inband_ip_show_all,
    sw_inband_ip_show_all_cmd,
    "show inband ip-address all",
    CMD_SHOW
    CMD_INBAND_IP_PROMPT
    CMD_IP_ADDRESS_PROMPT
    CMD_ALL_PROMPT)
{
    int rv = 0;
    char str[TS_IP_MAX_LENGTH] = {0};
    sw_bound_msg msg = {0};
    sw_inbandCfg_entry_t *p_inband_cfg = NULL;
    sw_inbandCfg_table_t *p_inbandCfgTable = NULL;
    struct in_addr ipAddr;
    UINT8 index, i;

    TS_VTY_SHM_PARAM_DEFINE
    TS_VTY_SHM_CREAT(KEY_SW_INBAND_IP_GET_ALL, sizeof(sw_inbandCfg_table_t), p_inbandCfgTable)

    msg.key = KEY_SW_INBAND_IP_GET_ALL;
    p_inband_cfg = (sw_inbandCfg_entry_t *)msg.msg;
    p_inband_cfg->vid = 0;

    rv = sw_bsp_inbound_ipaddr_show(&msg);
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        goto SHM_DETACH;
    }

    if(0 == p_inbandCfgTable->num){
        vty_out(vty, "  Attention: No inband IP configuration exists!%s", VTY_NEWLINE);
        goto SHM_DETACH;
    }
    else{
        vty_out(vty, "-------------------------------------------------------------"
                "-------------------------------------------------------------"
                "----------------------%s", VTY_NEWLINE);
        vty_out(vty, "  %-11s %-13s %-9s %-19s %-19s %-13s %-20s %-11s %17s %s",
                "Index","Name","VLAN","Interface","IP Address","Mask"
                ,"Gateway address","MAc address","Arp Proxy", VTY_NEWLINE);
        vty_out(vty, "-------------------------------------------------------------"
                "-------------------------------------------------------------"
                "----------------------%s", VTY_NEWLINE);
        for(i = 0, index = 0; i < TS_INBAND_IP_MAX_NUM; i++){
            p_inband_cfg = &p_inbandCfgTable->entry[i];
            if(TRUE != p_inband_cfg->valid_v4) continue;
            index++;

            ipAddr.s_addr = htonl(p_inband_cfg->ip);
            strncpy(str, inet_ntoa(ipAddr), TS_IP_MAX_LENGTH);
            ipAddr.s_addr = htonl(p_inband_cfg->mask);
            vty_out(vty, "   %-5d %-19s %-9d   eth1.%-8d %-19s %-19s %-13s"
                    "  %02x:%02x:%02x:%02x:%02x:%02x %13s %s",index,p_inband_cfg->name
                    ,p_inband_cfg->vid,p_inband_cfg->vid,str
                    ,inet_ntoa(ipAddr),TS_DEFAULT_GATEWAY,p_inband_cfg->mac[0]
                    ,p_inband_cfg->mac[1], p_inband_cfg->mac[2],p_inband_cfg->mac[3]
                    ,p_inband_cfg->mac[4], p_inband_cfg->mac[5]
                    ,p_inband_cfg->proxy_arp == TRUE?"enable":"disable",VTY_NEWLINE);
        }
        vty_out(vty, "-------------------------------------------------------------"
                "-------------------------------------------------------------"
                "----------------------%s", VTY_NEWLINE);
                }

                TS_VTY_SHM_REMOVE

                return CMD_SUCCESS;
}

int show_inband_ip_address(FILE *file, struct vty *vty)
{
    int rv = 0;
    char str[TS_IP_MAX_LENGTH] = {0};
    sw_bound_msg msg = {0};
    sw_inbandCfg_entry_t *p_inband_cfg = NULL;
    sw_inbandCfg_table_t *p_inbandCfgTable = NULL;
    struct in_addr ipAddr;
    UINT8 index, i;

    TS_VTY_SHM_PARAM_DEFINE
    TS_VTY_SHM_CREAT(KEY_SW_INBAND_IP_GET_ALL, sizeof(sw_inbandCfg_table_t), p_inbandCfgTable)

    msg.key = KEY_SW_INBAND_IP_GET_ALL;
    p_inband_cfg = (sw_inbandCfg_entry_t *)msg.msg;
    p_inband_cfg->vid = 0;

    rv = sw_bsp_inbound_ipaddr_show(&msg);
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        goto SHM_DETACH;
    }

    fprintf(file, " SHOW INBAND IP-ADDRESS ",VTY_NEWLINE);
    fprintf(file, "%s", VTY_NEWLINE);
    if(0 == p_inbandCfgTable->num){
        fprintf(file, "  Attention: No inband IP configuration exists!%s", VTY_NEWLINE);
        goto SHM_DETACH;
    }
    else{
        fprintf(file, "-------------------------------------------------------------"
                "-------------------------------------------------------------"
                "----------------------%s", VTY_NEWLINE);
        fprintf(file, "  %-11s %-13s %-9s %-19s %-19s %-13s %-20s %-11s %17s %s",
                "Index","Name","VLAN","Interface","IP Address","Mask"
                ,"Gateway address","MAc address","Arp Proxy", VTY_NEWLINE);
        fprintf(file, "-------------------------------------------------------------"
                "-------------------------------------------------------------"
                "----------------------%s", VTY_NEWLINE);
        for(i = 0, index = 0; i < TS_INBAND_IP_MAX_NUM; i++){
            p_inband_cfg = &p_inbandCfgTable->entry[i];
            if(TRUE != p_inband_cfg->valid_v4) continue;
            index++;

            ipAddr.s_addr = htonl(p_inband_cfg->ip);
            strncpy(str, inet_ntoa(ipAddr), TS_IP_MAX_LENGTH);
            ipAddr.s_addr = htonl(p_inband_cfg->mask);
            fprintf(file, "   %-5d %-19s %-9d   eth1.%-8d %-19s %-19s %-13s"
                    "  %02x:%02x:%02x:%02x:%02x:%02x %13s %s",index,p_inband_cfg->name
                    ,p_inband_cfg->vid,p_inband_cfg->vid,str
                    ,inet_ntoa(ipAddr),TS_DEFAULT_GATEWAY,p_inband_cfg->mac[0]
                    ,p_inband_cfg->mac[1], p_inband_cfg->mac[2],p_inband_cfg->mac[3]
                    ,p_inband_cfg->mac[4], p_inband_cfg->mac[5]
                    ,p_inband_cfg->proxy_arp == TRUE?"enable":"disable",VTY_NEWLINE);
        }
        fprintf(file, "-------------------------------------------------------------"
                "-------------------------------------------------------------"
                "----------------------%s", VTY_NEWLINE);
                }

                TS_VTY_SHM_REMOVE

   return CMD_SUCCESS;
}

 
DEFUN(sw_show_gateway_info,
    sw_show_gateway_info_cmd,
    "show gateway info",
    CMD_SHOW
    CMD_GATEWAY_PROMPT
    )
{
    int rv=0;
    sw_bound_msg msg = {0};
    sw_inbandCfg_entry_t *p_inband_cfg = NULL;
    sw_inbandCfg_table_t *p_inbandCfgTable = NULL;
    int eth = 0;
    int flag = 0;
    int i;
    int index;
    char gstr[18] = {0};
    u32_t ig = 0,mg = 0, mi = 0;
    u32_t iip = 0, iim = 0;
    char outband_gateway[18];
    int outband_gateway_flag=0;


    rv = sw_bsp_outbound_ipaddr_show(&msg);
    strncpy(gstr,msg.gw_addr,sizeof(gstr));

    const char *cp =  gstr;
    const char *ipp = msg.ip_addr;
    const char *imm = msg.net_mask;

    ig   = inet_addr (cp);
    iip  = inet_addr (ipp);
    iim  = inet_addr (imm);
    mg   = ig & iim;
    mi   = iip & iim;
    
    if( mg == mi )
    {
        outband_gateway_flag = 1;
        strcpy(outband_gateway,msg.gw_addr);
    }
 
    memset(&msg, 0x00, sizeof(sw_bound_msg));
 
    TS_VTY_SHM_PARAM_DEFINE

    TS_VTY_SHM_CREAT(KEY_SW_INBAND_IP_GET_ALL, sizeof(sw_inbandCfg_table_t), p_inbandCfgTable)

    msg.key = KEY_SW_INBAND_IP_GET_ALL;
    
    p_inband_cfg = (sw_inbandCfg_entry_t *)msg.msg;

    p_inband_cfg->vid = 0;

    rv = sw_bsp_inbound_ipaddr_show(&msg);

    if(CMD_SUCCESS != rv){
       VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
       goto SHM_DETACH;
    }

    for(i = 0, index = 0; i < TS_INBAND_IP_MAX_NUM; i++){

      p_inband_cfg = &p_inbandCfgTable->entry[i];

      if(TRUE != p_inband_cfg->valid_v4) continue;
           index++;

       iip = htonl (p_inband_cfg->ip);
       iim = htonl (p_inband_cfg->mask);
       mg = ig & iim;
       mi = iip & iim;

       char *temp = (mg == mi) ? cp : TS_DEFAULT_GATEWAY;

       if(temp!=TS_DEFAULT_GATEWAY)
       {
       		flag=1;
                eth=p_inband_cfg->vid;
       }
 }


   vty_out(vty, "---------------------------------------------------------"
                                "---------------------------------------------------------"
                                "------------------------------%s", VTY_NEWLINE);


   if(outband_gateway_flag)
   {
       vty_out(vty,"Gateway Address      : %s %s", outband_gateway ,VTY_NEWLINE);
       vty_out(vty,"Interface Associated : eth0 %s",VTY_NEWLINE);
   }

   else
   {
       vty_out(vty,"Gateway Address      : %s %s",flag == 1 ? cp : TS_DEFAULT_GATEWAY,VTY_NEWLINE);

        if(flag)
        {
               vty_out(vty,"Interface Associated : eth1.%d %s",eth,VTY_NEWLINE);
        }

        else
        {
               vty_out(vty,"Interface Associated : NIL %s",VTY_NEWLINE);
        }
    }

    vty_out(vty, "---------------------------------------------------------"
                                "---------------------------------------------------------"
                                "------------------------------%s", VTY_NEWLINE);

    TS_VTY_SHM_REMOVE

    return CMD_SUCCESS;

}




DEFUN(sw_inband_ip_show_all_all,
    sw_inband_ip_address_show_all_cmd,
    "show ip address all",
    CMD_SHOW
    CMD_IP_CONFIG_PROMPT
    CMD_IP_ADDRESS_PROMPT
    CMD_ALL_PROMPT)
{
	int rv = 0;
	int ret = 0;
	char name[10];
	char str[TS_IP_MAX_LENGTH] = {0};
	char gstr[18] = {0};
	FILE* fp = NULL;
	char  cmd[512] = {0};
	u32_t ig = 0,mg = 0, mi = 0;
	u32_t iip = 0, iim = 0;
	sw_bound_msg msg = {0};
	sw_inbandCfg_entry_t *p_inband_cfg = NULL;
	sw_inbandCfg_table_t *p_inbandCfgTable = NULL;
	struct in_addr ipAddr;
	UINT8 i, index=0;
	char    *pmatch = NULL;
	mac_addr mac;
	int eth = 0;
        int flag = 0;
        char outband_gateway[18];
	int outband_gateway_flag=0;


	memset(&mac, 0x00, sizeof(mac_addr));
	memset(&msg, 0x00, sizeof(sw_bound_msg));
	rv = sw_bsp_outbound_ipaddr_show(&msg);
	strncpy(gstr,msg.gw_addr,sizeof(gstr));
	const char *cp =  gstr;
	const char *ipp = msg.ip_addr;
	const char *imm = msg.net_mask;
	ig = inet_addr(cp);
	iip = inet_addr(ipp);
	iim = inet_addr(imm);
	mg = ig & iim;
	mi   = iip & iim;
	if(rv){
		vty_out(vty, "  show outbound IP address failed(%d).%s",rv, VTY_NEWLINE);
	}
	vty_out(vty, "-------------------------------------------------------------"
			"-------------------------------------------------------------"
			"----------------------%s", VTY_NEWLINE);
	bcm_knet_netif_t *tmp = NULL;
	tmp = (bcm_knet_netif_t *)msg.msg;
	strncpy(name,TS_MGM_IFNAME,strlen(TS_MGM_IFNAME));
	do
	{
		if (name == NULL || name[0] == '\0'){
			print_debug(" Error: Invalid parameters!\n");
			ret = SYS_ERR_PARAM;
			break;
		}
		snprintf(cmd, sizeof(cmd), "ifconfig %s", name);
		fp = popen(cmd, "r");
		if (fp == NULL){
			print_debug(" Error: Can't execute \"%s\"!\n", cmd);
			ret = SYSTEM_ERR;
			break;
		}
		while(fgets(cmd, sizeof(cmd), fp) != NULL){
			if ((pmatch = strstr(cmd, "HWaddr ")) != NULL){
				if (sscanf(pmatch, "HWaddr %x:%x:%x:%x:%x:%x"
							, &mac.addr[0]
							, &mac.addr[1]
							, &mac.addr[2]
							, &mac.addr[3]
							, &mac.addr[4]
							, &mac.addr[5]) != 6){
					ret = SYS_ERR_MAC;
					break;
				}
			}
			memset(cmd, 0, sizeof(cmd));
		}
		pclose(fp);
		if(ret != 0){
			break;
		}
	}while(0);
	vty_out(vty, "  %-11s %-13s %-9s %-19s %-19s %-13s %-17s %20s %s",
			"Index","Name","VLAN","Interface","IP Address","Mask"
			,"MAc address","Arp Proxy", VTY_NEWLINE);
	vty_out(vty, "-------------------------------------------------------------"
			"-------------------------------------------------------------"
			"----------------------%s", VTY_NEWLINE);
	vty_out(vty, "   %-5d %-19s %-11d %-13s %-19s %-19s"
			"  %02x:%02x:%02x:%02x:%02x:%02x %13s %s",index,"Mgmt_interface"
			,msg.vlanid,TS_MGM_IFNAME,msg.ip_addr,msg.net_mask,
		         mac.addr[0], mac.addr[1], mac.addr[2],mac.addr[3], mac.addr[4]
			, mac.addr[5],"-------",VTY_NEWLINE);

        //if gateway applied for outband

	if( mg == mi )
	{
		outband_gateway_flag = 1;
		strcpy(outband_gateway,msg.gw_addr);
	}
        
        print_debug("outband %s",outband_gateway);
	memset(&msg, 0x00, sizeof(sw_bound_msg));

	TS_VTY_SHM_PARAM_DEFINE
		TS_VTY_SHM_CREAT(KEY_SW_INBAND_IP_GET_ALL, sizeof(sw_inbandCfg_table_t), p_inbandCfgTable)

		msg.key = KEY_SW_INBAND_IP_GET_ALL;
	p_inband_cfg = (sw_inbandCfg_entry_t *)msg.msg;
	p_inband_cfg->vid = 0;

	rv = sw_bsp_inbound_ipaddr_show(&msg);
	if(CMD_SUCCESS != rv){
		VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
		goto SHM_DETACH;
	}

	if(0 == p_inbandCfgTable->num){
		
                vty_out(vty, "  Attention: No inband IP configuration exists!%s", VTY_NEWLINE);

	}
	else{
		for(i = 0, index = 0; i < TS_INBAND_IP_MAX_NUM; i++){
			p_inband_cfg = &p_inbandCfgTable->entry[i];
			if(TRUE != p_inband_cfg->valid_v4) continue;
			index++;

			ipAddr.s_addr = htonl(p_inband_cfg->ip);
			strncpy(str, inet_ntoa(ipAddr), TS_IP_MAX_LENGTH);
			ipAddr.s_addr = htonl(p_inband_cfg->mask);
			// gateway
			iip = htonl(p_inband_cfg->ip);
			iim = htonl(p_inband_cfg->mask);
			mg = ig & iim;
			mi = iip & iim;
                        
			 char *temp = (mg == mi) ? cp : TS_DEFAULT_GATEWAY;

 			 if(temp != TS_DEFAULT_GATEWAY)
 			 {
      				 flag = 1;
      				 eth = p_inband_cfg->vid;                          
 			 }

			vty_out(vty, "   %-5d %-19s %-9d   eth1.%-8d %-19s %-19s"
					"  %02x:%02x:%02x:%02x:%02x:%02x %13s %s",index
					,p_inband_cfg->name,p_inband_cfg->vid,p_inband_cfg->vid,str
					,inet_ntoa(ipAddr),p_inband_cfg->mac[0]
					,p_inband_cfg->mac[1], p_inband_cfg->mac[2],p_inband_cfg->mac[3]
					,p_inband_cfg->mac[4], p_inband_cfg->mac[5]
					,p_inband_cfg->proxy_arp == TRUE?"enable":"disable",VTY_NEWLINE);
		}
		
	}
        
        vty_out(vty, "---------------------------------------------------------"
                                "---------------------------------------------------------"
                                "------------------------------%s", VTY_NEWLINE);
 
        if(outband_gateway_flag)
	{
		vty_out(vty,"Gateway Address      : %s %s", outband_gateway ,VTY_NEWLINE);
                vty_out(vty,"Interface Associated : eth0 %s",VTY_NEWLINE);	        	
	}
        
	else
        {
		vty_out(vty,"Gateway Address      : %s %s",flag == 1 ? cp : TS_DEFAULT_GATEWAY,VTY_NEWLINE);
        
        if(flag)
        {
               vty_out(vty,"Interface Associated : eth1.%d %s",eth,VTY_NEWLINE);
        }
        
        else       
        {
               vty_out(vty,"Interface Associated : NIL %s",VTY_NEWLINE);
        } 
         
        }

	vty_out(vty, "---------------------------------------------------------"
                                "---------------------------------------------------------"
                                "------------------------------%s", VTY_NEWLINE);

	TS_VTY_SHM_REMOVE

	return CMD_SUCCESS;
}

int show_ip_address_all(FILE *file,struct vty *vty)
{
        int rv = 0; 
        int ret = 0;
        char name[10];
        char str[TS_IP_MAX_LENGTH] = {0};
        char gstr[18] = {0};
        FILE* fp = NULL; 
        char  cmd[512] = {0};
        u32_t ig = 0,mg = 0, mi = 0; 
        u32_t iip = 0, iim = 0;
        sw_bound_msg msg = {0};
        sw_inbandCfg_entry_t *p_inband_cfg = NULL; 
        sw_inbandCfg_table_t *p_inbandCfgTable = NULL; 
        struct in_addr ipAddr; 
        UINT8 i, index=0;
        char    *pmatch = NULL; 
        mac_addr mac;


        memset(&mac, 0x00, sizeof(mac_addr));
        memset(&msg, 0x00, sizeof(sw_bound_msg));
        rv = sw_bsp_outbound_ipaddr_show(&msg);
        strncpy(gstr,msg.gw_addr,sizeof(gstr));
        const char *cp =  gstr;
        const char *ipp = msg.ip_addr;
        const char *imm = msg.net_mask;
        ig = inet_addr(cp);
        iip = inet_addr(ipp);
        iim = inet_addr(imm);
        mg = ig & iim;
        mi   = iip & iim;
        fprintf (file, " SHOW IP ADDRESS ALL ", VTY_NEWLINE);
        fprintf (file, "%s", VTY_NEWLINE);
        if(rv){
                fprintf(file, "  show outbound IP address failed(%d).%s",rv, VTY_NEWLINE);
        }
        fprintf(file, "-------------------------------------------------------------"
                        "-------------------------------------------------------------"
                        "----------------------%s", VTY_NEWLINE);
        bcm_knet_netif_t *tmp = NULL;
        tmp = (bcm_knet_netif_t *)msg.msg;
        strncpy(name,TS_MGM_IFNAME,strlen(TS_MGM_IFNAME));
        do
        {
                if (name == NULL || name[0] == '\0'){
                        print_debug(" Error: Invalid parameters!\n");
                        ret = SYS_ERR_PARAM;
                        break;
                }
                snprintf(cmd, sizeof(cmd), "ifconfig %s", name);
                fp = popen(cmd, "r");
                if (fp == NULL){
                        print_debug(" Error: Can't execute \"%s\"!\n", cmd);
                        ret = SYSTEM_ERR;
                        break;
                }
                while(fgets(cmd, sizeof(cmd), fp) != NULL){
                        if ((pmatch = strstr(cmd, "HWaddr ")) != NULL){
                                if (sscanf(pmatch, "HWaddr %x:%x:%x:%x:%x:%x"
                                                        , &mac.addr[0]
                                                        , &mac.addr[1]
                                                        , &mac.addr[2]
                                                        , &mac.addr[3]
                                                        , &mac.addr[4]
                                                        , &mac.addr[5]) != 6){
                                        ret = SYS_ERR_MAC;
                                        break;
                                }
                        }
                        memset(cmd, 0, sizeof(cmd));
                }
                pclose(fp);
                if(ret != 0){
                        break;
                }
        }while(0);
        fprintf(file, "  %-11s %-13s %-9s %-19s %-19s %-13s %-20s %-11s %17s %s",
                        "Index","Name","VLAN","Interface","IP Address","Mask"
                        ,"Gateway address","MAc address","Arp Proxy", VTY_NEWLINE);
        fprintf(file, "-------------------------------------------------------------"
                        "-------------------------------------------------------------"
                        "----------------------%s", VTY_NEWLINE);
        fprintf(file, "   %-5d %-19s %-11d %-13s %-19s %-19s %-13s"
                        "  %02x:%02x:%02x:%02x:%02x:%02x %13s %s",index,"Mgmt_interface"
                        ,msg.vlanid,TS_MGM_IFNAME,msg.ip_addr,msg.net_mask, mg == mi ? msg.gw_addr : TS_DEFAULT_GATEWAY
                        ,mac.addr[0], mac.addr[1], mac.addr[2],mac.addr[3], mac.addr[4]
                        , mac.addr[5],"-------",VTY_NEWLINE);

        memset(&msg, 0x00, sizeof(sw_bound_msg));

        TS_VTY_SHM_PARAM_DEFINE
                TS_VTY_SHM_CREAT(KEY_SW_INBAND_IP_GET_ALL, sizeof(sw_inbandCfg_table_t), p_inbandCfgTable)

                msg.key = KEY_SW_INBAND_IP_GET_ALL;
        p_inband_cfg = (sw_inbandCfg_entry_t *)msg.msg;
        p_inband_cfg->vid = 0;

        rv = sw_bsp_inbound_ipaddr_show(&msg);
        if(CMD_SUCCESS != rv){
                VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
                goto SHM_DETACH;
        }

        if(0 == p_inbandCfgTable->num){
                fprintf(file, "  Attention: No inband IP configuration exists!%s", VTY_NEWLINE);
                goto SHM_DETACH;
        }
        else{
                for(i = 0, index = 0; i < TS_INBAND_IP_MAX_NUM; i++){
                        p_inband_cfg = &p_inbandCfgTable->entry[i];
                        if(TRUE != p_inband_cfg->valid_v4) continue;
                        index++;

                        ipAddr.s_addr = htonl(p_inband_cfg->ip);
                        strncpy(str, inet_ntoa(ipAddr), TS_IP_MAX_LENGTH);
                        ipAddr.s_addr = htonl(p_inband_cfg->mask);
                        // gateway
                        iip = htonl(p_inband_cfg->ip);
                        iim = htonl(p_inband_cfg->mask);
                        mg = ig & iim;
                        mi = iip & iim;


                        fprintf(file, "   %-5d %-19s %-9d   eth1.%-8d %-19s %-19s %-13s"
                                        "  %02x:%02x:%02x:%02x:%02x:%02x %13s %s",index
                                        ,p_inband_cfg->name,p_inband_cfg->vid,p_inband_cfg->vid,str
                                        ,inet_ntoa(ipAddr),mg == mi ? cp : TS_DEFAULT_GATEWAY,p_inband_cfg->mac[0]
                                        ,p_inband_cfg->mac[1], p_inband_cfg->mac[2],p_inband_cfg->mac[3]
                                        ,p_inband_cfg->mac[4], p_inband_cfg->mac[5]
                                        ,p_inband_cfg->proxy_arp == TRUE?"enable":"disable",VTY_NEWLINE);
                }
          fprintf(file, "---------------------------------------------------------"
                                "---------------------------------------------------------"
                                "------------------------------%s", VTY_NEWLINE);
        }

        TS_VTY_SHM_REMOVE

                return CMD_SUCCESS;
}

DEFUN(sw_inband_ip6_show,
	sw_inband_ip6_show_cmd,
	"show inband ip6-address",
	CMD_SHOW
	CMD_INBAND_IP6_PROMPT
	CMD_IP6_ADDRESS_PROMPT)
{
	int rv = 0;
	UINT8 ip6_buf[40] = {0};
	sw_bound_msg msg = {0};
	sw_inbandCfg_entry_t *p_inband_cfg = NULL;
	struct in_addr ipAddr;
	
	p_inband_cfg = (sw_inbandCfg_entry_t *)msg.msg;
	
	if(vty->env.vlan_id_e == vty->env.vlan_id_s){
		p_inband_cfg->vid = vty->env.vlan_id_s;
	}

	rv = sw_bsp_inbound_ip6addr_show(&msg);	
	if(CMD_SUCCESS != rv){
		VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
		return CMD_SUCCESS;
	}
	p_inband_cfg = (sw_inbandCfg_entry_t *)&msg;

	vty_out(vty, " --------------------------------------------%s", VTY_NEWLINE);
	vty_out(vty, " Name	  : %s%s", p_inband_cfg->name, VTY_NEWLINE);
	vty_out(vty, " VLAN	  : %d%s", p_inband_cfg->vid, VTY_NEWLINE);
	vty_out(vty, " IPv6	  : %s/%hhu%s", inet_ntop(AF_INET6, (void*)&p_inband_cfg->ip6_addr, ip6_buf, sizeof(ip6_buf)), p_inband_cfg->prefixlen, VTY_NEWLINE);
	vty_out(vty, " MAC 	  : %02x:%02x:%02x:%02x:%02x:%02x%s"
							, p_inband_cfg->mac[0], p_inband_cfg->mac[1], p_inband_cfg->mac[2]
							, p_inband_cfg->mac[3], p_inband_cfg->mac[4], p_inband_cfg->mac[5]
							, VTY_NEWLINE);
	vty_out(vty, " --------------------------------------------%s", VTY_NEWLINE);

	return CMD_SUCCESS;
}

ALIAS(sw_inband_ip6_show,
	sw_inband_ip6_address_show_cmd,
	"show ip6 address",
	CMD_SHOW
	CMD_IP6_CONFIG_PROMPT
	CMD_IP6_ADDRESS_PROMPT);

DEFUN(sw_inband_ip6_show_all,
	sw_inband_ip6_show_all_cmd,
	"show inband ip6-address all",
	CMD_SHOW
	CMD_INBAND_IP6_PROMPT
	CMD_IP6_ADDRESS_PROMPT
    CMD_ALL_PROMPT)
{
    int rv = 0;
    sw_bound_msg msg = {0};
    sw_inbandCfg_entry_t *p_inband_cfg = NULL;
    sw_inbandCfg_table_t *p_inbandCfgTable = NULL;
    UINT8 index, i;
    UINT8 ip6_buf[48] = {0};

    TS_VTY_SHM_PARAM_DEFINE
    TS_VTY_SHM_CREAT(KEY_SW_INBAND_IP_GET_ALL, sizeof(sw_inbandCfg_table_t), p_inbandCfgTable)

    msg.key = KEY_SW_INBAND_IP_GET_ALL;
    p_inband_cfg = (sw_inbandCfg_entry_t *)msg.msg;
    p_inband_cfg->vid = 0;

    rv = sw_bsp_inbound_ipaddr_show(&msg);
    if(CMD_SUCCESS != rv){
        VTY_RT_ERROR_CODE_INTO_STR_PRINT(rv);
        goto SHM_DETACH;
    }

    if(0 == p_inbandCfgTable->num){
        vty_out(vty, "	Attention: No inband IP configuration exists!%s", VTY_NEWLINE);
        goto SHM_DETACH;
    }
    else{
        vty_out(vty, "---------------------------------------------------------"
                "---------------------------------------------------------"
                "------------------------------%s", VTY_NEWLINE);
        vty_out(vty, "  %-11s %-13s %-9s %-19s %-24s  %-23s %-20s  %s" ,"Index"
                ,"Name","VLAN","Interface","IPV6 Address","Gateway address"
                ,"MAc address", VTY_NEWLINE);
        vty_out(vty, "---------------------------------------------------------"
                "---------------------------------------------------------"
                "------------------------------%s", VTY_NEWLINE);
        for(i = 0, index = 0; i < TS_INBAND_IP_MAX_NUM; i++){
            p_inband_cfg = &p_inbandCfgTable->entry[i];
            if(TRUE != p_inband_cfg->valid_v6) continue;
            index++;
            vty_out(vty, "   %-10d %-14s %-8d   eth1.%-5d %s/%-7hhu %-18s"
                    "   %02x:%02x:%02x:%02x:%02x:%02x  %s",index,p_inband_cfg->name
                    ,p_inband_cfg->vid,p_inband_cfg->vid,inet_ntop(AF_INET6
                    ,(void*)&p_inband_cfg->ip6_addr, ip6_buf, sizeof(ip6_buf))
                    ,p_inband_cfg->prefixlen,TS_DEFAULT_GATEWAY
                    ,p_inband_cfg->mac[0], p_inband_cfg->mac[1], p_inband_cfg->mac[2]
                    ,p_inband_cfg->mac[3], p_inband_cfg->mac[4], p_inband_cfg->mac[5]
                    ,VTY_NEWLINE);

        }
        vty_out(vty, "---------------------------------------------------------"
                "---------------------------------------------------------"
                "------------------------------%s", VTY_NEWLINE);
    }

    TS_VTY_SHM_REMOVE

        return CMD_SUCCESS;
}

ALIAS(sw_inband_ip6_show_all,
	sw_inband_ip6_address_show_all_cmd,
	"show ip6 address all",
	CMD_SHOW
	CMD_IP6_CONFIG_PROMPT
	CMD_IP6_ADDRESS_PROMPT
	CMD_ALL_PROMPT);

#endif  
/*ended by mandy @20190502*/

DEFUN(gateway_ip_config,   /*set inband information*/
	gateway_ip_config_cmd,
    "gateway A.B.C.D",
    "Set the default gateway of the device\n"
    "Gateway address\n")
{
	int rv = 0;
	unsigned long gateway;
	char temp[128];
	sw_bound_msg msg;

	memset(&msg, 0x00, sizeof(msg));

	switch(argc){    //modified by mandy @20190425
    	case 0:
        	sprintf(msg.gw_addr, "%s", "0.0.0.0");
        	break;
    	case 1:
        	sprintf(msg.gw_addr, "%s", argv[0]);
        	break;
    	default:
        	vty_out(vty, "  Error: argc = %d!%s", argc, VTY_NEWLINE);
        	return CMD_SUCCESS;
    }

	rv = sw_bsp_outbound_gwaddr_set(&msg);
	if(rv){
    	switch(rv){
        	case SW_RT_IPADDR_ILLEGAL:
            	vty_out(vty, "  Failure: The IP address is illegal!%s", VTY_NEWLINE);
            	break;
        	case SW_RT_GATEWAY_IP_EXIST:
            	vty_out(vty, "  Failure: The configuration of gateway does exist!%s", VTY_NEWLINE);
            	break;
        	case SW_RT_GATEWAY_IP_NOT_EXIST:
            	vty_out(vty, "  Failure: The configuration of gateway does not exist!%s", VTY_NEWLINE);
            	break;
        	case SW_RT_NETWORK_UNREACHABLE:
            	vty_out(vty, "  Failure: The network is unreachable!%s", VTY_NEWLINE);
            	break;
        	default:
            	vty_out(vty, "  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE);
            	break;
        }
    	return CMD_SUCCESS;
    }

	return CMD_SUCCESS;
}

//added by mandy @20190425
ALIAS (gateway_ip_config,
	no_gateway_ip_config_cmd,
    "no gateway",
	CMD_NO_PROMPT
    "Gateway address\n");

DEFUN(outband_ip_config,   /*set inband information*/
	outband_ip_config_cmd,
    "outband ip-address A.B.C.D A.B.C.D",
    "Set outband interface ip information\n"
    "Set the IP address of an interface\n"
    "Interface address (e.g. 202.122.1.34)\n"
    "Network mask (e.g. 255.255.255.0)\n")
{
	unsigned int rv;
	char temp[128]; 
        
	sw_bound_msg msg;
	memset(&msg, 0x00, sizeof(msg));
	sprintf(msg.ip_addr, "%s", argv[0]);
	sprintf(msg.net_mask, "%s", argv[1]);
	rv = sw_bsp_outbound_ipaddr_set(&msg);
	if(rv){
    	switch(rv){
        	case -2:
            	vty_out(vty, "  Error: The outband IP and inband IP cann't be in the same subnet.%s", VTY_NEWLINE);
            	break;
        	default :
            	vty_out(vty, "  Error: Setting outbound IP address failed(%d).%s",rv, VTY_NEWLINE);
            	break;
        }        
    }
    
	return CMD_SUCCESS;

}

ALIAS (outband_ip_config,
     vty_sys_interface_ip_address_cmd,
     "ifconfig A.B.C.D netmask A.B.C.D",
     CMD_IP_ADDR_CONF_STR
     CMD_IP_ADDR_PARA_STR
     CMD_IP_ADDR_MASK_STR
     CMD_IP_ADDR_MASK_STR)








DEFUN(outband_ip_config_show,   /*set inband information*/
	outband_ip_config_show_cmd,
    "show outband ip-address",
	SHOW_STR
    "show inband interface ip information\n"
    "show the IP address of an interface\n")
{
	unsigned int rv;
	char temp[128]; 

	sw_bound_msg msg;
	memset(&msg, 0x00, sizeof(sw_bound_msg));
	rv = sw_bsp_outbound_ipaddr_show(&msg);        
	if(rv){
    	vty_out(vty, "  show outbound IP address failed(%d).%s",rv, VTY_NEWLINE);
    	return CMD_SUCCESS;
    }
	vty_out(vty, "  -----------------------------------------%s", VTY_NEWLINE);
	bcm_knet_netif_t *tmp = NULL;
	tmp = (bcm_knet_netif_t *)msg.msg;

    //Modify by sammy@2019/2/18 for printf format
	vty_out(vty, "  %-16s %s %s %s","IP address",":", msg.ip_addr, VTY_NEWLINE);    
	vty_out(vty, "  %-16s %s %s %s","IP netmask",":", msg.net_mask, VTY_NEWLINE);
	vty_out(vty, "  %-16s %s %s %s","Gateway address",":", msg.gw_addr, VTY_NEWLINE);

	vty_out(vty, "  -----------------------------------------%s", VTY_NEWLINE);
    
#if 0
	vty_out(vty, "%7s %d %s","flags:", tmp->flags, VTY_NEWLINE);
	vty_out(vty, "%7s %02x:%02x:%02x:%02x:%02x:%02x %s","mac:"
        ,tmp->mac_addr[0], tmp->mac_addr[1], tmp->mac_addr[2]
        ,tmp->mac_addr[3], tmp->mac_addr[4], tmp->mac_addr[5], VTY_NEWLINE);
	vty_out(vty, "%7s %d %s","vlan:", tmp->vlan, VTY_NEWLINE);
	vty_out(vty, "%7s %d %s","port:", tmp->port, VTY_NEWLINE);
	vty_out(vty, "%7s %d %s","cosq:", tmp->cosq, VTY_NEWLINE);
	vty_out(vty, "%7s %s %s","name:", tmp->name, VTY_NEWLINE);


	if(!strncmp(tmp->name, "eth", strlen("eth"))){
    	vty_out(vty, "%7s %d %s","id:", tmp->id, VTY_NEWLINE);    
    	vty_out(vty, "%7s %d %s","type:", tmp->type, VTY_NEWLINE);
    	vty_out(vty, "%7s %d %s","flags:", tmp->flags, VTY_NEWLINE);
    	vty_out(vty, "%7s %02x:%02x:%02x:%02x:%02x:%02x %s","mac:"
            ,tmp->mac_addr[0], tmp->mac_addr[1], tmp->mac_addr[2]
            ,tmp->mac_addr[3], tmp->mac_addr[4], tmp->mac_addr[5], VTY_NEWLINE);
    	vty_out(vty, "%7s %d %s","vlan:", tmp->vlan, VTY_NEWLINE);
    	vty_out(vty, "%7s %d %s","port:", tmp->port, VTY_NEWLINE);
    	vty_out(vty, "%7s %d %s","cosq:", tmp->cosq, VTY_NEWLINE);
    	vty_out(vty, "%7s %s %s","name:", tmp->name, VTY_NEWLINE);
    }else{
    	vty_out(vty, "%7s %d %s","id:", 0, VTY_NEWLINE);    
    	vty_out(vty, "%7s %d %s","type:", 0, VTY_NEWLINE);
    	vty_out(vty, "%7s %d %s","flags:", 0, VTY_NEWLINE);
    	vty_out(vty, "%7s %02x:%02x:%02x:%02x:%02x:%02x %s","mac:"
            ,0, 0, 0
            ,0, 0, 0, VTY_NEWLINE);
    	vty_out(vty, "%7s %d %s","vlan:", 0, VTY_NEWLINE);
    	vty_out(vty, "%7s %d %s","port:", 0, VTY_NEWLINE);
    	vty_out(vty, "%7s %d %s","cosq:", 0, VTY_NEWLINE);
    	vty_out(vty, "%7s %s %s","name:", "", VTY_NEWLINE);


    }

#endif	
	return CMD_SUCCESS;

}

int show_outband_ip_address(FILE *file, struct vty *vty)
{
        unsigned int rv; 
        char temp[128]; 

        sw_bound_msg msg;
        memset(&msg, 0x00, sizeof(sw_bound_msg));
        rv = sw_bsp_outbound_ipaddr_show(&msg);        

        fprintf (file, " SHOW OUTBAND IP ADDRESS ", VTY_NEWLINE);
        fprintf (file, "%s", VTY_NEWLINE);
        if(rv){
           fprintf(file, "  show outbound IP address failed(%d).%s",rv, VTY_NEWLINE);
           return CMD_SUCCESS;
        }
        fprintf(file, "  -----------------------------------------%s", VTY_NEWLINE);
        bcm_knet_netif_t *tmp = NULL; 
        tmp = (bcm_knet_netif_t *)msg.msg;

        fprintf(file, "  %-16s %s %s %s","IP address",":", msg.ip_addr, VTY_NEWLINE);    
        fprintf(file, "  %-16s %s %s %s","IP netmask",":", msg.net_mask, VTY_NEWLINE);
        fprintf(file, "  %-16s %s %s %s","Gateway address",":", msg.gw_addr, VTY_NEWLINE);

        fprintf(file, "  -----------------------------------------%s", VTY_NEWLINE);
    
        return CMD_SUCCESS;

}

#if 0 //modified by mandy @20190504
int switch_ip_inband_config_write(struct vty* vty)
{
    
	int shmid = -1;
	unsigned int rv = 0, i = 0;
	char ip_addr[18] = {0};
	char net_mask[18] = {0};

	sw_l3_route_cfg_t *l3_route_cfg = NULL;
	sw_bound_msg l3_route_msg;

	memset(&l3_route_msg, 0x00, sizeof(sw_bound_msg));
    
	rv = sw_bsp_inbound_ipaddr_cfg_write_show(&l3_route_msg);
	if(rv) return CMD_SUCCESS;    
    
    //bcm_knet_netif_t *tmp = NULL;
	l3_route_cfg = (sw_l3_route_cfg_t *)get_share_memory(&shmid, (key_t)KEY_GET_INBAND_CFG_ALL, SYS_SW_GE_PORT_MAX*sizeof(sw_l3_route_cfg_t));
	if(l3_route_cfg == NULL) return CMD_SUCCESS;
    
	Foreach(i, 0, SYS_SW_GE_PORT_MAX)
    {
    	if(l3_route_cfg[i].knet_flag == 1
            && (l3_route_cfg[i].ge_port == 1
                || l3_route_cfg[i].ge_port == 2
                || l3_route_cfg[i].ge_port == 3
                || l3_route_cfg[i].ge_port == 4)
            && l3_route_cfg[i].netif_id
            && l3_route_cfg[i].filter_id){
            
        	if(l3_route_cfg[i].vlan > 0
                && l3_route_cfg[i].vlan_flag == 1){
            	PRINT_LOG(PRINT_VAL, "vlan=%d vlan_flag=%d", l3_route_cfg[i].vlan, l3_route_cfg[i].vlan_flag);
                /*interface the vlan node*/
            	vty_out(vty, "interface vlan %d %s", l3_route_cfg[i].vlan, VTY_NEWLINE);
                
            	sprintf(ip_addr, "%d.%d.%d.%d"
                    , l3_route_cfg[i].inband_ip>>24 & 0xff
                    , l3_route_cfg[i].inband_ip>>16 & 0xff
                    , l3_route_cfg[i].inband_ip>>8 & 0xff
                    , l3_route_cfg[i].inband_ip>>0 & 0xff);
            	sprintf(net_mask, "%d.%d.%d.%d"
                    , l3_route_cfg[i].inband_mask>>24 & 0xff
                    , l3_route_cfg[i].inband_mask>>16 & 0xff
                    , l3_route_cfg[i].inband_mask>>8 & 0xff
                    , l3_route_cfg[i].inband_mask>>0 & 0xff);
                /*inband ip-address 10.10.10.5 255.255.255.0*/
                /*create virtual interface*/
            	vty_out(vty, "inband ip-address %s %s %s", ip_addr, net_mask, VTY_NEWLINE);
                    
            	vty_out(vty, "exit %s", VTY_NEWLINE);
            }
            
        }

    }
    
	share_memory_remove(l3_route_cfg);
	share_memory_delete(shmid);
}
#else
int switch_ip_inband_config_write(struct vty* vty)
{
    int rv = 0;
    sw_bound_msg msg = {0};
    sw_inbandCfg_entry_t *p_inband_cfg;
    sw_inbandCfg_table_t *p_inbandCfgTable;
    struct in_addr ipAddr;
    UINT8 i;
	UINT8 ipbuf[40]={0};

    TS_VTY_SHM_PARAM_DEFINE
    TS_VTY_SHM_CREAT(KEY_SW_INBAND_IP_GET_ALL, sizeof(sw_inbandCfg_table_t), p_inbandCfgTable)

    msg.key = KEY_SW_INBAND_IP_GET_ALL;
    p_inband_cfg = (sw_inbandCfg_entry_t *)msg.msg;
    p_inband_cfg->vid = 0;

    rv = sw_bsp_inbound_ipaddr_show(&msg);  
    if(CMD_SUCCESS != rv){
        vty_out(vty, "!  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE); 
        goto SHM_DETACH;
    }

    //interface vlan 200 
    //inband ip-address 55.66.88.99 255.255.255.0
    //inband ip6-address 2001:470:1f1b:5b3::100 64 
    //ip proxy-arp
    //exit
    if(0 != p_inbandCfgTable->num){
        for(i = 0; i < TS_INBAND_IP_MAX_NUM; i++){
            p_inband_cfg = &p_inbandCfgTable->entry[i];
            if(TRUE != p_inband_cfg->valid) continue;
			
            vty_out(vty, "interface vlan %d%s", p_inband_cfg->vid, VTY_NEWLINE);
			
			//inbound IPv4
			if(TRUE == p_inband_cfg->valid_v4){
	            ipAddr.s_addr = htonl(p_inband_cfg->ip);
	            vty_out(vty, "inband ip-address %s ", inet_ntoa(ipAddr));
	            ipAddr.s_addr = htonl(p_inband_cfg->mask);
	            vty_out(vty, "%s", inet_ntoa(ipAddr));
	            vty_out(vty, "%s", VTY_NEWLINE);
			}
			
			//inbound IPv6
			if(TRUE == p_inband_cfg->valid_v6){
				vty_out(vty, "inband ip6-address %s %d %s", inet_ntop(AF_INET6, &p_inband_cfg->ip6_addr, ipbuf, sizeof(ipbuf)), 
					p_inband_cfg->prefixlen, VTY_NEWLINE);
			}
			
            if(TRUE == p_inband_cfg->proxy_arp)
                vty_out(vty, "ip proxy-arp%s", VTY_NEWLINE);
            
            vty_out(vty, "exit%s", VTY_NEWLINE);
        }
    }

    TS_VTY_SHM_REMOVE

    return 1;
}

#endif  //ended of mandy @20190504


int switch_ip_outband_config_write(struct vty* vty)
{
	unsigned int rv = 0;
    
	sw_bound_msg msg;
	memset(&msg, 0x00, sizeof(sw_bound_msg));
	rv = sw_bsp_outbound_ipaddr_show(&msg);        
	if(rv) return CMD_SUCCESS;
    
	PRINT_LOG(PRINT_VAL, "%s %s %s", msg.ip_addr, msg.net_mask, msg.gw_addr);
	if(msg.ip_addr != NULL
        && msg.net_mask != NULL){
    	vty_out(vty, "outband ip-address %s %s %s", msg.ip_addr, msg.net_mask, VTY_NEWLINE);    
    }

	if(msg.gw_addr != NULL
        && strcmp(msg.gw_addr, "0.0.0.0")){
    	vty_out(vty, "gateway %s %s", msg.gw_addr, VTY_NEWLINE); 
    }
    
	return rv;
}

int switch_ip_band_config_write(struct vty* vty)
{
	vty_out(vty, "%s", VTY_NEWLINE);
	vty_out(vty, "! %s", VTY_NEWLINE);
	vty_out(vty, "![IP Band]%s", VTY_NEWLINE);
	vty_out(vty, "! %s", VTY_NEWLINE);

	switch_ip_inband_config_write(vty);
	switch_ip_outband_config_write(vty);
    
	vty_out(vty, "! %s", VTY_NEWLINE);

	return 0;
}

DEFUN (vty_ip_band_show_running_config_all,
    vty_ip_band_show_running_config_all_cmd,
    "show running-config ip-band",
    CMD_SHOW
    CMD_RUNNING_CONFIG_PROMPT
    CMD_IP_BAND_CONFIG_PROMPT)
{

    switch_ip_band_config_write(vty);

    return CMD_SUCCESS;
}








void switch_bound_vty_init(void)
{
#if 0   //modified by mandy @20190502
	install_element (VLAN_NODE, &inband_ip_config_cmd);
	install_element (VLAN_NODE, &inband_ip_config_del_cmd);
	install_element (VLAN_NODE, &inband_ip_config_show_cmd);
#else
	install_element (VLAN_NODE, &sw_inband_ip_set_cmd);
	install_element (VLAN_NODE, &sw_inband_ip_address_set_cmd);
	install_element (VLAN_NODE, &sw_inband_ip_del_cmd);
	install_element (VLAN_NODE, &sw_inband_no_ip_address_cmd);

	install_element (VLAN_NODE, &sw_inband_ip6_set_cmd);
	install_element (VLAN_NODE, &sw_inband_ip6_address_set_cmd);
	install_element (VLAN_NODE, &sw_inband_ip6_del_cmd);
	install_element (VLAN_NODE, &sw_inband_no_ip6_address_cmd);
	install_element (VLAN_NODE, &sw_inband_ip6_show_cmd);
	//install_element (CONFIG_NODE, &sw_inband_ip6_show_cmd);
	install_element (VLAN_NODE, &sw_inband_ip6_address_show_cmd);
	//install_element (CONFIG_NODE, &sw_inband_ip6_address_show_cmd);
	install_element (VLAN_NODE, &sw_inband_ip6_show_all_cmd);
	install_element (CONFIG_NODE, &sw_inband_ip6_show_all_cmd);
	install_element (VLAN_NODE, &sw_inband_ip6_address_show_all_cmd);
	install_element (CONFIG_NODE, &sw_inband_ip6_address_show_all_cmd);

	install_element (VLAN_NODE, &sw_inband_ip_proxy_arp_set_cmd);
	install_element (VLAN_NODE, &sw_inband_ip_show_cmd);
	install_element (VLAN_NODE, &sw_inband_ip_show_all_cmd);
	install_element (CONFIG_NODE, &sw_inband_ip_show_all_cmd);

	install_element (VLAN_NODE, &sw_inband_ip_address_show_cmd);
	install_element (VLAN_NODE, &sw_inband_ip_address_show_all_cmd);
	install_element (CONFIG_NODE, &sw_inband_ip_address_show_all_cmd);
	install_element (CONFIG_NODE, &sw_show_gateway_info_cmd);


#endif  //ended






	//Added by Anthony@20180828 for outband ip config
	install_element (CONFIG_NODE, &outband_ip_config_cmd);
	install_element (CONFIG_NODE ,&gateway_ip_config_cmd);
	install_element (CONFIG_NODE, &outband_ip_config_show_cmd);

	//Added by sammy@2019/2/18 for vty:ifconfig & outband-ip sync
	install_element (CONFIG_NODE, &vty_sys_interface_ip_address_cmd);

	install_element (CONFIG_NODE ,&no_gateway_ip_config_cmd);    //added by mandy @20190425
	install_element (CONFIG_NODE ,&vty_ip_band_show_running_config_all_cmd);
	install_element (ENABLE_NODE ,&vty_ip_band_show_running_config_all_cmd);

	//Added by Sriram@2023/4/25
	install_element (COMMON_NODE, &sw_inband_ip6_show_cmd);
	install_element (COMMON_NODE, &sw_inband_ip6_address_show_cmd);
	install_element (COMMON_NODE, &sw_inband_ip6_show_all_cmd);
	install_element (COMMON_NODE, &sw_inband_ip6_address_show_all_cmd);
	install_element (COMMON_NODE, &sw_inband_ip_show_cmd);
	install_element (COMMON_NODE, &sw_inband_ip_show_all_cmd);
	install_element (COMMON_NODE, &sw_inband_ip_address_show_cmd);
	install_element (COMMON_NODE, &sw_inband_ip_address_show_all_cmd);
	install_element (COMMON_NODE, &outband_ip_config_show_cmd);
	install_element (COMMON_NODE, &vty_ip_band_show_running_config_all_cmd);
}
    


    

