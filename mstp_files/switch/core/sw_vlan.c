/* FileName:         -sw_vlan.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           King Zhu,  Date: 2018-03-20
 * 
 */



#include <app_types.h>
#include <ipc_global.h>
#include <port_parse.h>
#include <log.h>
#include <app_global.h>
#include <app_types.h>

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

#include <switch.h>
#include <switch_err.h>
#include <product.h>
#include <stdbool.h>
#include <sw_port.h>
#include <sw_vlan.h>
#include <sw_bound.h>
#include <tsapp_macros.h>
#include <err.h>


extern switch_mng g_switch_data;
int g_blocked_count;
u16_t g_blocked_vlans[SW_VLAN_ID_MAX];

#define VLAN_DEBUG print_debug

#if 0
bool Port_Exist_Same_vlan(int vlan_id ,const char* port_n);



int i;
int max_ports;
                                


#define MAX_DEFAULT_PROTOCOL_FILTER 7
#define MAX_VLAN 4095
#if defined(PON_4_SUPPORT)
    max_ports = SYS_PORT_MAX_FOR_4PORT_ALIGN_WITH_8PORT;
#else
    max_ports = SYS_PORT_MAX;
#endif


#define MAX_FILTER_FOR_TOTAL_VLAN_AND_PROTOCOL 56918

typedef struct filter_netif_ID{
	int filter_ID;
	char port[5];
}filter_netif_table;

typedef struct netif_vlan_ID{
	int vlan_ID;
	int netif_ID;
	filter_netif_table filter_port_data[SYS_PORT_MAX];
}netif_table;

netif_table vlan[MAX_VLAN] = {0};
int netif_id_destroy[MAX_VLAN] = {0};
int filter_netif_destroy_id[MAX_FILTER_FOR_TOTAL_VLAN_AND_PROTOCOL] = {0};

#endif

BOOL sw_vlan_exist(vlan_t vlan_id)
{
  if(!VLAN_VALID_ID(vlan_id)) return FALSE;

	return g_switch_data.vlan.vlan_tab[vlan_id-1].state;
}

void sw_vlan_init(vlan_t vlan_id)
{

	if(!VLAN_VALID_ID(vlan_id)) return;

	g_switch_data.vlan.vlan_tab[vlan_id-1].state = TRUE;
	g_switch_data.vlan.vlan_tab[vlan_id-1].vlan_id = vlan_id;


	if(vlan_id > 1){
		clear_oltport(g_switch_data.vlan.vlan_tab[vlan_id-1].tagged_pbmp);
		clear_oltport(g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp);
	}

	#if 0
	else{
		/* 0x1fffe0001fe*/
		g_switch_data.vlan.vlan_tab[vlan_id-1].tagged_pbmp.pbmp[0] = 0xfe0001fe;
		g_switch_data.vlan.vlan_tab[vlan_id-1].tagged_pbmp.pbmp[1] = 0x1ff;
		
		g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp.pbmp[0] = 0xfe0001fe;
		g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp.pbmp[1] = 0x1ff;
	}
	#endif	

	
}

void sw_vlan_clear(vlan_t vlan_id) 
{
    if (!VLAN_VALID_ID(vlan_id)) {
        return;
    }
    
        u32_t port_id = 0;
    ForeachAllPort(port_id) {
        if (oltport_is_member(port_id, g_switch_data.vlan.vlan_tab[vlan_id - 1].tagged_pbmp) ||
            oltport_is_member(port_id, g_switch_data.vlan.vlan_tab[vlan_id - 1].untagged_pbmp)) {
            
            vlan_bit_clear(vlan_id, g_switch_data.port_tab[port_id - 1].vlan.tagged);
            vlan_bit_clear(vlan_id, g_switch_data.port_tab[port_id - 1].vlan.untagged);
        }
        }
    
    g_switch_data.vlan.vlan_tab[vlan_id - 1].state = FALSE;
    g_switch_data.vlan.vlan_tab[vlan_id - 1].vlan_id = SW_VLAN_INVLAID_ID;
    clear_oltport(g_switch_data.vlan.vlan_tab[vlan_id - 1].tagged_pbmp);
    clear_oltport(g_switch_data.vlan.vlan_tab[vlan_id - 1].untagged_pbmp);

}

vlan_table *sw_vlan_table_get(vlan_t vlan_id)
{

    if(vlan_id >= SW_VLAN_ID_MAX)
    {
        print_err("==>out of range, vlan_id = %d", vlan_id);
        return NULL;
    }

    return &g_switch_data.vlan.vlan_tab[vlan_id-1];
}


void sw_vlan_port_add(vlan_t vlan_id, oltport tag_pbmp, oltport untag_pbmp)
{
	u32_t port_id = 0, phy_id = 0;
	if(!VLAN_VALID_ID(vlan_id)) return;
	g_switch_data.vlan.vlan_tab[vlan_id-1].vlan_id = vlan_id;

	oltport_bit_or(g_switch_data.vlan.vlan_tab[vlan_id-1].tagged_pbmp, tag_pbmp);

	/*clear untagged */
	oltport_bit_remove(g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp, tag_pbmp);
	oltport_bit_or(g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp, untag_pbmp);

	ForeachAllPort(port_id){
#if 1
		if(oltport_is_member(port_id, tag_pbmp)){
		    if(oltport_is_member(port_id, untag_pbmp)){
		        vlan_bit_clear(vlan_id, g_switch_data.port_tab[port_id-1].vlan.tagged);
		        vlan_bit_set(vlan_id, g_switch_data.port_tab[port_id-1].vlan.untagged);
	       	}
        else{
		        vlan_bit_clear(vlan_id, g_switch_data.port_tab[port_id-1].vlan.untagged);
		        vlan_bit_set(vlan_id, g_switch_data.port_tab[port_id-1].vlan.tagged);
        } 
        }
        
#else
		if(oltport_is_member(port_id, tag_pbmp)){
                vlan_bit_set(vlan_id, g_switch_data.port_tab[port_id].vlan.tagged);
                vlan_bit_clear(vlan_id, g_switch_data.port_tab[port_id].vlan.untagged);
		}	
		PRINT_LOG(PRINT_VAL, "port_tab[%d].vlan.tagged.bm=0x%x%x"
			,port_id
			,g_switch_data.port_tab[port_id].vlan.tagged.bm[1]
			,g_switch_data.port_tab[port_id].vlan.tagged.bm[0]);
		
		PRINT_LOG(PRINT_VAL, "vlan_tab[%d].vlan.tagged_pbmp.pbmp=0x%x%x"
			,vlan_id
			,g_switch_data.vlan.vlan_tab[vlan_id-1].tagged_pbmp.pbmp[1]
			,g_switch_data.vlan.vlan_tab[vlan_id-1].tagged_pbmp.pbmp[0]);
	    }

	if(oltport_is_member(port_id, untag_pbmp)){
		vlan_bit_set(vlan_id, g_switch_data.port_tab[port_id].vlan.untagged);
	        vlan_bit_clear(vlan_id, g_switch_data.port_tab[port_id].vlan.tagged);
		
			,port_id
			,g_switch_data.port_tab[port_id].vlan.untagged.bm[1]
			,g_switch_data.port_tab[port_id].vlan.untagged.bm[0]);
		
		
		PRINT_LOG(PRINT_VAL, "vlan_tab[%d].untagged_pbmp.pbmp=0x%x%x"
			,vlan_id
			,g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp.pbmp[1]
			,g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp.pbmp[0]);
	}
		
	//g_switch_data.vlan.vlan_tab[vlan_id-1].tagged_pbmp;
	//g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp;
			
#endif
	}
}

void sw_vlan_port_remove(vlan_t vlan_id, oltport tag_pbmp)
{
	u32_t port_id = 0;
	if(!VLAN_VALID_ID(vlan_id)) return ;

	oltport_bit_remove(g_switch_data.vlan.vlan_tab[vlan_id-1].tagged_pbmp, tag_pbmp);
	oltport_bit_remove(g_switch_data.vlan.vlan_tab[vlan_id-1].untagged_pbmp, tag_pbmp);   

	ForeachAllPort(port_id){
    if(oltport_is_member(port_id, tag_pbmp)){
        /*added by mandy @20190528*/
        if(port_id > SYS_PON_PORT_MAX)
            ts_sw_bcastGroup_uplink_member_add(port_id);
        /*ended*/
        vlan_bit_clear(vlan_id, g_switch_data.port_tab[port_id-1].vlan.tagged);
        vlan_bit_clear(vlan_id, g_switch_data.port_tab[port_id-1].vlan.untagged);
    }
	}
}

olt_bool sw_vlan_port_exists(vlan_t vlan_id, u32_t port_id)
{
	if(vlan_is_member(vlan_id, g_switch_data.port_tab[port_id-1].vlan.tagged)
    ||vlan_is_member(vlan_id, g_switch_data.port_tab[port_id-1].vlan.untagged)){
    return TRUE;
	}
    return FALSE; 
}

#if 0
int netif_id = 2;
int Addvlan_to_knet(int vlan_id)
{
	char command[256];
	sprintf(command, "knetctrl netif create vlan=%d RCPU=no ifname=eth1.%d AddTag=1",vlan_id,vlan_id);
	sh_process_command(0,command);
	vlan[vlan_id].vlan_ID = vlan_id;
	int i = 0;
	for(i=2 ; i < MAX_VLAN ; i++)
	{
		if(netif_id_destroy[i] != 0)
		{
			vlan[vlan_id].netif_ID = netif_id_destroy[i];
			netif_id_destroy[i] = 0;
                  print_debug("vlan Add inside for : %d \r\nnetif id Add inside for : %d \r\n", vlan[vlan_id].vlan_ID, vlan[vlan_id].netif_ID);


			return ;
		}
	}
	netif_id += 1;
	vlan[vlan_id].netif_ID = netif_id;
  print_debug("vlan  : %d \r\nnetif id  : %d \r\n", vlan[vlan_id].vlan_ID, vlan[vlan_id].netif_ID);
	
}
#endif

int sw_adaptor_vlan_create(vlan_t vlan_id)
{
    int rv = RT_OK;
    if(sw_vlan_exist(vlan_id) == TRUE){		
    	PRINT_LOG(PRINT_VAL, "VLAN(%d) exist", vlan_id);
    return RT_OK;
    }

    rv = bcm_vlan_create(0, vlan_id);
    /*added by mandy @20190528*/
    if(0 == rv){
        rv = ts_sw_vlan_control_vlan_set(vlan_id);  
        if(rv != 0){
            print_err("==>[Error] vlan_id = %d, rv = %d!", vlan_id, rv);
            return rv;
        }
    }
    /*ended of mandy @20190528*/

    if(!rv || (rv == -8)){
    	sw_vlan_init(vlan_id);
    }

    //Addvlan_to_knet(vlan_id);
    return rv;
}

int sw_vlan_create_multi(vlan_t vlan_id_s, vlan_t vlan_id_e)
{
	int rv = RT_OK;
	vlan_t vlan_id = 0, i = 0;
	PRINT_LOG(PRINT_VAL, "vlan_id_s=%d vlan_id_e=%d", vlan_id_s, vlan_id_e);

	for(vlan_id = vlan_id_s; vlan_id <= vlan_id_e; vlan_id++){
		if(sw_vlan_exist(vlan_id) == TRUE)
		    continue;

		rv = bcm_vlan_create(0, vlan_id);
        /*added by mandy @20190528*/
        if(0 == rv){
            rv = ts_sw_vlan_control_vlan_set(vlan_id);  
            if(rv != 0){
                print_err("==>[Error] vlan_id = %d, rv = %d!", vlan_id, rv);
                return rv;
            }
        }
        /*ended of mandy @20190528*/
        
		if(!rv){
		    sw_vlan_init(vlan_id);
		}else{
		    for(i = vlan_id_s; i < vlan_id; i++){
		        sw_vlan_clear(i);
		    }
		    return ERR_CREATE_VLAN;
		}
	//Addvlan_to_knet(vlan_id);
	}

	return RT_OK;
}

#if 0
int filter_id_store = SYS_PORT_MAX + MAX_DEFAULT_PROTOCOL_FILTER ;
int Addport_to_knet_if(int vlan_id, char port[5])
{
	char command[256];
	memset(command, 0, sizeof(command));
	sprintf(command, "knetctrl filter create desttype=netif destid=%d striptag=1 priority=0 Vlan=%d Ingport=%s",vlan[vlan_id].netif_ID, vlan[vlan_id].vlan_ID,port);
	sh_process_command(0,command);
	int i, j, l;
	int return_flag = 0;
	for(j=0 ; j < MAX_FILTER_FOR_TOTAL_VLAN_AND_PROTOCOL ; j++)
	{
		if(filter_netif_destroy_id[j] !=0 )
		{
			for(l=0 ; l < SYS_PORT_MAX; l++)
			{
				if(vlan[vlan_id].filter_port_data[l].filter_ID == 0)
				{
					vlan[vlan_id].filter_port_data[l].filter_ID = filter_netif_destroy_id[j];
					filter_netif_destroy_id[j] = 0;
					print_debug("filter Add inside for : %d \r\n", vlan[vlan_id].filter_port_data[l].filter_ID);
					int k ;
					for(k=0 ; k < 5 ; k++)
					{
						vlan[vlan_id].filter_port_data[l].port[k] = port[k];
						print_debug("filter Add port inside for : %c \r\n", vlan[vlan_id].filter_port_data[j].port[k]);
					}
					return_flag =1 ;
					break ;
				}
			}
		}
		if(return_flag)
		{
			break ;
		}
	}
	if(return_flag)
	{
		return ;
	}
	for(i=0 ; i < SYS_PORT_MAX; i++)
	{
		if(vlan[vlan_id].filter_port_data[i].filter_ID == 0)
		{
			print_debug("filter Add inside 1 : %d \r\n",filter_id_store);
			filter_id_store += 1;
			print_debug("filter Add inside 2 : %d \r\n",filter_id_store);
			vlan[vlan_id].filter_port_data[i].filter_ID = filter_id_store;
			print_debug("filter Add inside 3 : %d \r\n", vlan[vlan_id].filter_port_data[i].filter_ID);
			int k ;
			for(k=0 ; k < 5 ; k++)
			{
				vlan[vlan_id].filter_port_data[i].port[k] = port[k];
				print_debug("filter Add port inside  : %c \r\n", vlan[vlan_id].filter_port_data[i].port[k]);
			}
			break;
		}
	}

}



int _16port_convert_switch_port(char *port, int result)
{
	print_debug(" 16 port port conversion \r\n ");
        switch (result)
        {
                case 1:
                        strcpy(port, "ge0"); 
                        break;
                case 2:
                        strcpy(port, "ge1"); 
                        break;
                case 3:
                        strcpy(port, "ge2"); 
                        break;
                case 4:
                        strcpy(port, "ge3"); 
                        break;
                case 5:
                        strcpy(port, "ge4"); 
                        break;
                case 6:
                        strcpy(port, "ge5"); 
                        break;
                case 7:
                        strcpy(port, "ge6"); 
                        break;
                case 8:
                        strcpy(port, "ge7"); 
                        break;
                case 9:
                        strcpy(port, "ge8");
                        break;
                case 10:
                        strcpy(port, "ge9");
                        break;
                case 11:
                        strcpy(port, "ge14");
                        break;
                case 12:
                        strcpy(port, "ge15");
                        break;
                case 13:
                        strcpy(port, "ge16");
                        break;
                case 14:
                        strcpy(port, "ge17");
                        break;
                case 15:
                        strcpy(port, "ge18");
                        break;
                case 16:
                        strcpy(port, "ge19");
                        break;
                case 17:
                        strcpy(port, "ge10");
                        break;
                case 18:
                        strcpy(port, "ge11");
                        break;
                case 19:
                        strcpy(port, "ge12");
                        break;
                case 20:
                        strcpy(port, "ge13");
                        break;
                case 21:
                        strcpy(port, "xe0");
                        break;
                case 22:
                        strcpy(port, "xe1");
                        break;
        }
}


int _8port_convert_switch_port(char *port, int result)
{
        switch (result)
        {
                case 1:
                        strcpy(port, "ge0");
                        break;
                case 2:
                        strcpy(port, "ge1");
                        break;
                case 3:
                        strcpy(port, "ge2");
                        break;
                case 4:
                        strcpy(port, "ge3");
                        break;
                case 5:
                        strcpy(port, "ge4");
                        break;
                case 6:
                        strcpy(port, "ge5");
                        break;
                case 7:
                        strcpy(port, "ge6");
                        break;
                case 8:
                        strcpy(port, "ge7");
                        break;
                case 9:
                        strcpy(port, "ge8");
                        break;
                case 10:
                        strcpy(port, "ge9");
                        break;
                case 11:
                        strcpy(port, "ge10");
                        break;
                case 12:
                        strcpy(port, "ge11");
                        break;
                case 13:
                        strcpy(port, "xe0");
                        break;
                case 14:
                        strcpy(port, "xe1");
                        break;
        }
}
#if defined(PON_4_SUPPORT)
int _4port_convert_switch_port(char *port, int result)
{
        if (is_4port_b260_olt()) {
                switch (result)
                {
                        case 1:
                                strcpy(port, "ge2");
                                break;
                        case 2:
                                strcpy(port, "ge3");
                                break;
                        case 3:
                                strcpy(port, "ge6");
                                break;
                        case 4:
                                strcpy(port, "ge7");
                                break;
                        case 9:
                                strcpy(port, "ge8");
                                break;
                        case 10:
                                strcpy(port, "ge9");
                                break;
                        case 11:
                                strcpy(port, "ge10");
                                break;
                        case 12:
                                strcpy(port, "ge11");
                                break;
                        case 13:
                                strcpy(port, "xe0");
                                break;
                        case 14:
                                strcpy(port, "xe1");
                                break;
                }
        } else {
                switch (result)
                {
                        case 1:
                                strcpy(port, "ge0");
                                break;
                        case 2:
                                strcpy(port, "ge1");
                                break;
                        case 3:
                                strcpy(port, "ge2");
                                break;
                        case 4:
                                strcpy(port, "ge3");
                                break;
                        case 5:
                                strcpy(port, "ge8");
                                break;
                        case 6:
                                strcpy(port, "ge9");
                                break;
                        case 7:
                                strcpy(port, "ge10");
                                break;
                        case 8:
                                strcpy(port, "ge11");
                                break;
                        case 9:
                                strcpy(port, "xe0");
                                break;
                        case 10:
                                strcpy(port, "xe1");
                                break;
                }
        }
}
#endif



//Added by Vikram

bool Port_Exist_Same_vlan(int vlan_id ,const char* port_n){
  if (vlan_id < 1 || vlan_id >= MAX_VLAN) {
        return false;
    }    
      
        for (i = 0; i < SYS_PORT_MAX; i++) {
           
            if (vlan[vlan_id].filter_port_data[i].filter_ID != 0) {
               
                if (strcmp(vlan[vlan_id].filter_port_data[i].port, port_n) == 0) {                   
                            return true;                                           
                   
                }
            }
        }

    return false; 
}
#endif

void sw_vlan_descr_add(vlan_t vlan_id, char* vlan_description)
{
    vlan_table *vt = &g_switch_data.vlan.vlan_tab[vlan_id - 1];

    if (vlan_description) {
        strncpy(vt->description, vlan_description, VLAN_DESCR_MAX);
        vt->description[VLAN_DESCR_MAX] = '\0';  // force null termination
    } else {
        vt->description[0] = '\0';    // empty description
    }
} 

int sw_adaptor_vlan_add_description(char *data)
{
    
    if (!data)
	return RT_ERR_PARAM;

    int rv = RT_OK;
    vlan_msg *msg = NULL;
    u16_t   vlan_id = 0;
    msg = (vlan_msg *)data;
    	
    for(vlan_id = msg->vlan_id_s; vlan_id <= msg->vlan_id_e; vlan_id++){
    	if(sw_vlan_exist(vlan_id) != TRUE)
    	    return ERR_VLAN_NOT_EXISTS;
    	sw_vlan_descr_add(vlan_id, msg->description);
    }
    return rv;
}

int sw_adaptor_vlan_add_port(char *data)
{
	int unit = 0;
	int rv = RT_OK, rc = RT_OK;
	u32_t id = 0, phy_id = 0;
	vlan_msg *msg = NULL;
	bcm_pbmp_t  tag_pbmp,untag_pbmp;
	u16_t   vlan_id = 0;
#if 0
	char* serialize_via_comma;
	char port[5];
	int port_num;
	int knet_flag = 0;
#endif

	BCM_PBMP_CLEAR(tag_pbmp);
	BCM_PBMP_CLEAR(untag_pbmp);
	msg = (vlan_msg *)data;
	if(sw_vlan_exist(msg->vlan_id_s) != TRUE)
        return ERR_VLAN_NOT_EXISTS;

#if 0
print_debug("max filter per vlan : %d \r\ncore port_data_for_knet_filter : %s \r\n", SYS_PORT_MAX, msg->port_data_for_knet_filter);

	
	serialize_via_comma = strtok(msg->port_data_for_knet_filter, ",");
	while (serialize_via_comma != NULL)
	{
		port_num = atoi(serialize_via_comma);
		print_debug(" core port value: %d %d\r\n",port_num,SYS_PORT_MAX);
		memset(port, 0x00, sizeof(port));
		if(port_num >= 1 && port_num <= max_ports)
		{
			print_debug(" core port value: %d %d \r\n",port_num,max_ports);
			if(SYS_PON_PORT_MAX == 16)
			{
				_16port_convert_switch_port(port,port_num);
			}else if (SYS_PON_PORT_MAX == 8 || (SYS_PON_PORT_MAX == 4 && (!msg->web_vlan_port_delete_flag)))
			{
				_8port_convert_switch_port(port,port_num);
			}else if (SYS_PON_PORT_MAX == 4 && msg->web_vlan_port_delete_flag)
			{
				_4port_convert_switch_port(port,port_num);	
			}
			print_debug("core port value for knet %s \r\n",port);
			
			for(vlan_id = msg->vlan_id_s; vlan_id <= msg->vlan_id_e; vlan_id++)
			{
				print_debug("VLAN  %d \r\n",vlan_id);	
				
//Added by Vikram
		   if(vlan_id > 1){
		    if(Port_Exist_Same_vlan(vlan_id,port)){
			print_debug("Port Already existed");
			}
		    else{
			Addport_to_knet_if(vlan_id,port);
			}
					    
		    }					
			  
		  }
			knet_flag = 1;
		}
		serialize_via_comma = strtok(NULL, ",");
	}

	if(!knet_flag)
	{
		return ERR_ADD_VLAN_PORT;
	}

#endif

	ForeachAllPort(id){


  
 	/* just check port oltport_is_member */
  if (oltport_is_member (id, msg->tagged_pbmp))
    {
      if (sw_oltport_vlan_type_hybrid (id))
	{
	  /*it's need pbmp(tag_pbmp) of phy port to add ge/xge/pon */
	  phy_id = if_panel_to_sw (id);

	  BCM_PBMP_PORT_ADD (tag_pbmp, phy_id);
	}
      else
	{
	  if (g_switch_data.port_tab[id - 1].vlan.type == PORT_TYPE_TRUNK)
	    {
	      phy_id = if_panel_to_sw (id);
	      BCM_PBMP_PORT_ADD (tag_pbmp, phy_id);
	    }
	  else if (g_switch_data.port_tab[id - 1].vlan.type == PORT_TYPE_ACCESS)
	    {
          u16_t pvid = g_switch_data.port_tab[id - 1].vlan.pvid;
              if((msg->vlan_access_flag == IS_SET_VLAN_GUI || msg->vlan_access_flag == IS_SET_VLAN_CLI) && pvid == msg->vlan_id_s){
                    phy_id = if_panel_to_sw (id);
                    BCM_PBMP_PORT_ADD (tag_pbmp, phy_id);
               } else {
              rc = ERR_PORT_MODE_NOT_HYBRID;
              if(msg->vlan_access_flag == IS_SET_VLAN_CLI || msg->vlan_access_flag == IS_NOT_SET_VLAN_CLI){
                    clear_oltport_(id, msg->tagged_pbmp);
                    return rc;
              }
            }
	    }
	}

    }

  /*just check port oltport_is_member */
  if (oltport_is_member (id, msg->untagged_pbmp))
    {
      if (sw_oltport_vlan_type_hybrid (id))
	{
	  phy_id = if_panel_to_sw (id);
	  BCM_PBMP_PORT_ADD (untag_pbmp, phy_id);
	 
     }
      else
	{
	  if (g_switch_data.port_tab[id - 1].vlan.type == PORT_TYPE_ACCESS)
	    {
          u16_t pvid = g_switch_data.port_tab[id - 1].vlan.pvid;
              if(pvid == msg->vlan_id_s){
                    phy_id = if_panel_to_sw (id);
                    BCM_PBMP_PORT_ADD (untag_pbmp, phy_id);
               } else {
              rc = ERR_PORT_MODE_NOT_HYBRID;
              clear_oltport_(id, msg->untagged_pbmp);
              return rc;
              }
	    }
	 
	  else if (g_switch_data.port_tab[id - 1].vlan.type == PORT_TYPE_TRUNK)
	    {
            u16_t pvid = g_switch_data.port_tab[id - 1].vlan.pvid;

            if (pvid == msg->vlan_id_s)
            {
                phy_id = if_panel_to_sw(id);
                BCM_PBMP_PORT_ADD(untag_pbmp, phy_id);
            } else {
                rc = ERR_PORT_MODE_NOT_HYBRID;
                clear_oltport_(id, msg->untagged_pbmp);
                return rc;
            }
	    }
	}
    }
}
		
	PRINT_LOG(PRINT_VAL, "tag_pbmp=0x%x%x",tag_pbmp.pbits[1],tag_pbmp.pbits[0]);	
	PRINT_LOG(PRINT_VAL, "untag_pbmp=0x%x%x",untag_pbmp.pbits[1],untag_pbmp.pbits[0]);
	PRINT_LOG(PRINT_VAL, "msg->tagged_pbmp=0x%x%x",msg->tagged_pbmp.pbmp[1],msg->tagged_pbmp.pbmp[0]);	
	PRINT_LOG(PRINT_VAL, "msg->untagged_pbmp=0x%x%x",msg->untagged_pbmp.pbmp[1],msg->untagged_pbmp.pbmp[0]);
       for(vlan_id = msg->vlan_id_s; vlan_id <= msg->vlan_id_e; vlan_id++){
		rv = bcm_vlan_port_add(unit, vlan_id, tag_pbmp, untag_pbmp);		
		if(rv){ 
		print_warn("vlan id:%d, core dump-ERROR: %s", vlan_id, bcm_errmsg(rv));
		}else{
		/*Add tagged_pbmp to g_switch_data.vlan.vlan_tab[xxx].tagged_pbmp|untagged_pbmp*/
		sw_vlan_port_add(vlan_id, msg->tagged_pbmp, msg->untagged_pbmp);
		}
	}

	 return rv == RT_OK?rc : ERR_ADD_VLAN_PORT;

}
#if 0
int Delete_filter_from_netif_id(char port[5], int vlan_id)
{
	char command[256];
	memset(command, 0, sizeof(command));
	print_debug("Delete port 1 , port id : %s vlan_id : %d \r\n",port,vlan_id);
	int i ;
	for(i=0 ; i <  SYS_PORT_MAX ; i++)
	{
	print_debug("Delete port 2 , port id : %s vlan_id : %d \r\n",vlan[vlan_id].filter_port_data[i].port,vlan[vlan_id].vlan_ID);
		if(strcmp(port,vlan[vlan_id].filter_port_data[i].port) == 0 && vlan[vlan_id].vlan_ID == vlan_id)
		{
			print_debug("Delete port 3 , port id : %s vlan_id : %d filter ID %d \r\n",vlan[vlan_id].filter_port_data[i].port,vlan[vlan_id].vlan_ID,vlan[vlan_id].filter_port_data[i].filter_ID);
			sprintf(command, "knetctrl filter destroy %d",vlan[vlan_id].filter_port_data[i].filter_ID);
			sh_process_command(0,command);
			filter_netif_destroy_id[vlan[vlan_id].filter_port_data[i].filter_ID] = vlan[vlan_id].filter_port_data[i].filter_ID;
			vlan[vlan_id].filter_port_data[i].filter_ID = 0;
	                memset(vlan[vlan_id].filter_port_data[i].port, 0, sizeof(vlan[vlan_id].filter_port_data[i].port));
			break ;
		}
	}
}

int Delete_filter_from_netif_id_based_on_vlan_only(int vlan_id)
{
	
        char command[256];
        memset(command, 0, sizeof(command));
	print_debug("Delete port based on vlan alone \r\n");
	print_debug("====> vlan id in local struct %d and vlan id from user %d \r\n",vlan[vlan_id].vlan_ID,vlan_id);
        int i ;
        for(i=0 ; i <  SYS_PORT_MAX ; i++)
        {
                if(vlan[vlan_id].vlan_ID == vlan_id)
                {
			print_debug("vlan id in local struct %d and vlan id from user %d \r\n",vlan[vlan_id].vlan_ID,vlan_id);
                        if(vlan[vlan_id].filter_port_data[i].filter_ID != 0)
                        {
				sprintf(command, "knetctrl filter destroy %d",vlan[vlan_id].filter_port_data[i].filter_ID);
				print_debug("delete filter id : %d",vlan[vlan_id].filter_port_data[i].filter_ID);
				sh_process_command(0,command);
				filter_netif_destroy_id[vlan[vlan_id].filter_port_data[i].filter_ID] = vlan[vlan_id].filter_port_data[i].filter_ID;
				vlan[vlan_id].filter_port_data[i].filter_ID = 0;
				memset(vlan[vlan_id].filter_port_data[i].port, 0, sizeof(vlan[vlan_id].filter_port_data[i].port));
                        }
                }
        }
}
#endif

int sw_adaptor_vlan_remove_port(char *data)
{
    int unit = 0;
    int rv = RT_OK, rc = RT_OK;
    u32_t id = 0;
    u16_t vlan_id = 0;
    u8_t buffer[128];
    vlan_msg *msg = NULL;
    bcm_pbmp_t  tag_pbmp,untag_pbmp;
#if 0
    char* serialize_via_comma;
    char port[5];
    int port_num;
    int knet_flag = 0;
    int ret ;
    int web_vlan_id ;
#endif

    BCM_PBMP_CLEAR(tag_pbmp);
    BCM_PBMP_CLEAR(untag_pbmp);
    msg = (vlan_msg *)data;
    memset(buffer, 0x00, sizeof(buffer));
   // web_vlan_id = msg->vlan_id_s ;

    ForeachAllPort(id){
        if(oltport_is_member(id, msg->tagged_pbmp)){
            BCM_PBMP_PORT_ADD(tag_pbmp, if_panel_to_sw(id));
        }
    }
	
    for(vlan_id = msg->vlan_id_s; vlan_id <= msg->vlan_id_e; vlan_id++){
        if(sw_vlan_exist(vlan_id) != TRUE)
            continue;

        rv = bcm_vlan_port_remove(unit, vlan_id, tag_pbmp);
        if(rv){
            print_err("vlan[%d],port[%s],core dump-ERROR: %s\n"
                , vlan_id, format_panel_untagport(buffer,msg->tagged_pbmp,msg->tagged_pbmp), bcm_errmsg(rv));
        }else{
            sw_vlan_port_remove(vlan_id, msg->tagged_pbmp);
	
        }
    }
#if 0
     if (rv == RT_OK){ 
	    if(msg->web_vlan_port_delete_flag)
            {
                    print_debug("===> web Delete port \r\n");
		    Delete_filter_from_netif_id_based_on_vlan_only(web_vlan_id);
            }
            else
            {
               print_debug("max filter per vlan: %d \r\ncore port_data_for_knet_filter: %s \r\n",SYS_PORT_MAX, msg->port_data_for_knet_filter);
              
                serialize_via_comma = strtok(msg->port_data_for_knet_filter, ",");
                while (serialize_via_comma != NULL)
                {
                        port_num = atoi(serialize_via_comma);
                        print_debug(" core port value: %d %d\r\n",port_num,SYS_PORT_MAX);
                        memset(port, 0x00, sizeof(port));
                        if(port_num >= 1 && port_num <= max_ports)
                        {
                                print_debug(" core port value: %d %d \r\n",port_num,SYS_PORT_MAX);
                                if(SYS_PON_PORT_MAX == 16)
                                {
                                        _16port_convert_switch_port(port,port_num);
                                }else
                                {
                                        _8port_convert_switch_port(port,port_num);
                                }
                                print_debug("core port value for knet %s \r\n",port);
                                for(vlan_id = msg->vlan_id_s; vlan_id <= msg->vlan_id_e; vlan_id++)
                                {
                                        Delete_filter_from_netif_id(port,vlan_id);
                                }
                                knet_flag = 1;
                        }
                        serialize_via_comma = strtok(NULL, ",");
                }

                if(!knet_flag)
                {
                        return ERR_ADD_VLAN_PORT;
                }
           }
	return rc;
        }
        else
        {
                return ERR_ADD_VLAN_PORT;
        }
#endif

return rv == RT_OK?rc : ERR_DEL_VLAN_PORT;

}

int sw_port_remove_all_vlan(u32_t port_id)
{
    u16_t vlan_id = 0;
    bcm_pbmp_t tag_pbmp;
    oltport pbm;
    u8_t buffer[128];
    int rv = 0;

    clear_oltport(pbm);
    BCM_PBMP_CLEAR(tag_pbmp);
    BCM_PBMP_PORT_ADD(tag_pbmp, if_panel_to_sw(port_id));
    oltport_bit_set(port_id, pbm.pbmp);
    ForeachVlan(vlan_id){
        if(sw_vlan_port_exists(vlan_id, port_id)){
            
            //if(!sw_vlan_exist(vlan_id))
            //    continue;
            
            rv = bcm_vlan_port_remove(0, vlan_id, tag_pbmp);
            if(rv){
                print_err("vlan[%d],port[%s],core dump-ERROR: %s\n"
                    , vlan_id, format_panel_untagport(buffer, pbm, pbm), bcm_errmsg(rv));
            }else{
                sw_vlan_port_remove(vlan_id, pbm);
            }
        }
    }
    return RT_OK;
}

int sw_vlan_port_is_untagged(u16_t vlan_id, u32_t port_id)
{
    bcm_pbmp_t pbmp, ubmp;
    bcm_port_t sw_port;
    int rv;
    
    sw_port = if_panel_to_sw(port_id);
    
    BCM_PBMP_CLEAR(pbmp);
    BCM_PBMP_CLEAR(ubmp);
    
    rv = bcm_vlan_port_get(0, vlan_id, &pbmp, &ubmp);
    
    if (BCM_SUCCESS(rv)) {
        if (BCM_PBMP_MEMBER(ubmp, sw_port)) {
            print_debug("Port %d is UNTAGGED in VLAN %d\n", port_id, vlan_id);
            return 1;
        }
    } else {
        print_err("bcm_vlan_port_get failed for VLAN %d: %s\n", vlan_id, bcm_errmsg(rv));
    }
    return 0;
}

int sw_port_remove_untagged_vlan(u32_t port_id)
{
     u16_t vlan_id = 0;
     bcm_pbmp_t tag_pbmp;
     oltport pbm;
     u8_t buffer[128];
     int rv = 0;
     clear_oltport(pbm);
     BCM_PBMP_CLEAR(tag_pbmp);
     BCM_PBMP_PORT_ADD(tag_pbmp, if_panel_to_sw(port_id));
     oltport_bit_set(port_id, pbm.pbmp);
     ForeachVlan(vlan_id){
         if(sw_vlan_port_exists(vlan_id, port_id)){
             if(sw_vlan_port_is_untagged(vlan_id, port_id)){
                 rv = bcm_vlan_port_remove(0, vlan_id, tag_pbmp);
                 if(rv){
                     print_err("vlan[%d],port[%s],core dump-ERROR: %s\n"
                         , vlan_id, format_panel_untagport(buffer, pbm, pbm), bcm_errmsg(rv));
                 }else{
                     sw_vlan_port_remove(vlan_id, pbm);
                 }
             }
         }
     }
     return RT_OK;
}

int sw_port_remove_tagged_vlan(u32_t port_id)
{
    u16_t vlan_id = 0;
    bcm_pbmp_t tag_pbmp;
    oltport pbm;
    u8_t buffer[128];
    int rv = 0;

    clear_oltport(pbm);
    BCM_PBMP_CLEAR(tag_pbmp);

    BCM_PBMP_PORT_ADD(tag_pbmp, if_panel_to_sw(port_id));
    oltport_bit_set(port_id, pbm.pbmp);

    ForeachVlan(vlan_id) {
        if (sw_vlan_port_exists(vlan_id, port_id)) {
            if (!sw_vlan_port_is_untagged(vlan_id, port_id)) {
                rv = bcm_vlan_port_remove(0, vlan_id, tag_pbmp);
                if (rv) {
                    print_err("vlan[%d],port[%s],TAG remove ERROR: %s\n",
                              vlan_id,
                              format_panel_untagport(buffer, pbm, pbm),
                              bcm_errmsg(rv));
                } else {
                    sw_vlan_port_remove(vlan_id, pbm);
                }
            }
        }
    }
    return RT_OK;
}

/* not used now , 20170319 */
int sw_vlan_get_single(char *data, int len)
{
    int rv = RT_OK;
    vlan_msg *msg = (vlan_msg *)data;

    
    if(!sw_vlan_exist(msg->vlan_id_s))
        return ERR_VLAN_NOT_EXISTS;
    
    msg->tagged_pbmp = g_switch_data.vlan.vlan_tab[msg->vlan_id_s-1].tagged_pbmp;
    msg->untagged_pbmp = g_switch_data.vlan.vlan_tab[msg->vlan_id_s-1].untagged_pbmp;

    //ipc_ack(resp_mod, cmd, (u8_t *)onu, sizeof(onu_ctc_msg), &rc);
    return RT_OK;
}

int sw_vlan_get_range(char *data, int len)
{
    print_debug("%s %d, vlan = %d\n", __func__, __LINE__, (vlan_t)*data);
    return RT_OK;
}

#if 0
int Destroyvlan_knet(int vlan_id,int netif_destroy_id)
{
	char command[256];
        sprintf(command, "knetctrl netif destroy %d",netif_destroy_id);
        sh_process_command(0,command);
	netif_id_destroy[netif_destroy_id] = netif_destroy_id;
       print_debug("vlan Destroy: %d \r\nnetif id Destroy: %d \r\n",vlan_id, netif_destroy_id);
	
}
#endif

int sw_vlan_delete_single(vlan_t vlan_id)
{
    int rv = RT_OK;
    sw_inbandCfg_entry_t *p_inband_cfg;
    sw_inbandCfg_table_t *p_inbandCfgTable;
    u16_t cur_pvid = 0;
    u32_t port_id = 0;
    oltport all_pbmp;
         int index =0;
         bool ip_assigned = FALSE;
         p_inbandCfgTable = ts_sw_core_get_inbandCfgTable();
    if(!sw_vlan_exist(vlan_id)){
        return ERR_NO_VLAN_IN_GIVEN_RANGE_EXISTS;
	}
	else{
		p_inbandCfgTable = ts_sw_core_get_inbandCfgTable();
	for( index = 0; index < TS_INBAND_IP_MAX_NUM; index++){
		p_inband_cfg = &p_inbandCfgTable->entry[index];
		if((sw_vlan_exist(vlan_id))&&(p_inband_cfg->vid == vlan_id) && (p_inband_cfg->ip > 0))
		{ 
			return ERR_IP_EXIST_IN_VLAN;	
		}
	}
    /*added by mandy @20190528*/
    rv = ts_sw_vlan_control_vlan_reset(vlan_id);
    if(rv != 0){
        print_err("==>[Error] vlan_id = %d, rv = %d!", vlan_id, rv);
        return rv;
    }
    /*ended*/
    }

    clear_oltport(all_pbmp);
    ForeachAllPort(port_id) {
        oltport_bit_set(port_id, all_pbmp.pbmp);
    }

    ForeachAllPort(port_id) {
        if (oltport_is_member(port_id, all_pbmp)) {
            rv = sw_port_pvid_get(all_pbmp, port_id, &cur_pvid);
            if (rv == RT_OK && cur_pvid == vlan_id) {
                sw_port_pvid_set(all_pbmp, 1);
            }
        }
    }

    rv = bcm_vlan_destroy(0, vlan_id);
    if(!rv){
        sw_vlan_clear(vlan_id);
    }
#if 0
    Destroyvlan_knet(vlan_id,vlan[vlan_id].netif_ID);
    print_debug("vlan delete all : vlan id : %d\r\n", vlan_id);
    Delete_filter_from_netif_id_based_on_vlan_only(vlan_id);
#endif
    return rv;
}

int sw_vlan_delete_range(void *data, int len)
{
    int rv = RT_OK;
    int vlan_found = 0;
    vlan_msg *msg = (vlan_msg *)data;
    u16_t vlan_id = 0;
    u16_t vlan_id_s = 0;
    u16_t vlan_id_e = 0; 
    vlan_id_s = msg->vlan_id_s;
    vlan_id_e = msg->vlan_id_e;
    PRINT_LOG(PRINT_VAL, "vlan_id_s=%d vlan_id_e=%d", vlan_id_s, vlan_id_e);
    sw_inbandCfg_entry_t *p_inband_cfg;

    sw_inbandCfg_table_t *p_inbandCfgTable;
    bool ip_exist_flag = FALSE;
    int index =0;
    bool ip_assigned = FALSE;
    g_blocked_count = 0;
    int shmid;
    p_inbandCfgTable = ts_sw_core_get_inbandCfgTable(); 
    for(vlan_id = vlan_id_s; vlan_id <= vlan_id_e; vlan_id++)
    {
	    if(sw_vlan_exist(vlan_id) != TRUE)
		    continue;
	    /*added by mandy @20190528*/
	    rv = ts_sw_vlan_control_vlan_reset(vlan_id);
	    if(rv != 0){
		    print_err("==>[Error] vlan_id = %d, rv = %d!", vlan_id, rv);
		    return rv;
	    }
	    /*ended*/
	    ip_assigned = FALSE;
	    for (index = 0; index < TS_INBAND_IP_MAX_NUM; index++) {
		    p_inband_cfg = &p_inbandCfgTable->entry[index];

		    if (p_inband_cfg->vid == vlan_id && p_inband_cfg->ip > 0) {
			    ip_assigned = TRUE;
			    break;
		    }
	    }
	    if (ip_assigned){
			ip_exist_flag = TRUE;
		    if (g_blocked_count  < SW_VLAN_ID_MAX) {
			    g_blocked_vlans[g_blocked_count ++] = vlan_id;
		    } else {
			    PRINT_LOG(PRINT_ERROR, "blocked_vlan[] overflow; VLAN %d skipped", vlan_id);
		    }
		    continue; 
	    }
	    rv = bcm_vlan_destroy(0, vlan_id);
	    if(!rv){
		    sw_vlan_clear(vlan_id);
#if 0
		    Destroyvlan_knet(vlan_id,vlan[vlan_id].netif_ID);
		    print_debug("vlan delete all : vlan id : %d\r\n", vlan_id);
		    Delete_filter_from_netif_id_based_on_vlan_only(vlan_id);
#endif
	    }else{
		    print_err("destroy vlan[%d] failed.%s", vlan_id, bcm_errmsg(rv));
		    return rv;
	    }
	    vlan_found = 1;
    }
    if (g_blocked_count > 0) {
	    blocked_vlans_t *blk = get_share_memory(&shmid, KEY_GET_BLOCKED_VLANS, sizeof(*blk));
	    if (blk) {
		    blk->count = g_blocked_count;
		    memcpy(blk->vlans, g_blocked_vlans, blk->count * sizeof(u16_t));
		    share_memory_remove(blk);
	    }
    }

    if(vlan_found == 0 && g_blocked_count == 0 )
    {
	    return  ERR_NO_VLAN_IN_GIVEN_RANGE_EXISTS;
    }
    if (ip_exist_flag)
	    return ERR_SOME_IP_EXIST_IN_VLAN;
    return rv;
}

int sw_adaptor_vlan_mcastflood_set(void *data)
{
    int rv = 0;
    vlan_msg *msg = (vlan_msg *)data;
    u16_t vlan_id = 0;
	u16_t vlan_id_s = 0;
	u16_t vlan_id_e = 0; 
    bcm_vlan_mcast_flood_t mode;
    char mcflood_state;
    vlan_table *p_vlanTable;

    if(msg->vlan_id_s ==  msg->vlan_id_e && !sw_vlan_exist(msg->vlan_id_s))
        return ERR_VLAN_NOT_EXISTS;

    mcflood_state = msg->vlan_mode;
    if(MCASTFLOOD_ENABLE == mcflood_state)
        mode = BCM_VLAN_MCAST_FLOOD_ALL;
    else
        mode = BCM_VLAN_MCAST_FLOOD_NONE;
        
    for(vlan_id = msg->vlan_id_s; vlan_id <= msg->vlan_id_e; vlan_id++){
        if(sw_vlan_exist(vlan_id) != TRUE)
            continue;

        rv = bcm_vlan_mcast_flood_set(0, vlan_id, mode);
        if(rv != 0)
        {
            print_warn("==>mcast_flood_set fail, vlan_id = %d!", vlan_id);
            return rv;
        }
        p_vlanTable = sw_vlan_table_get(vlan_id);
        if(!p_vlanTable)
        {
            print_err("==> p_vlanTable null, vlan_id = %d!", vlan_id);
            continue;
        }
        p_vlanTable->mcflood_state = mcflood_state;
    }

    return rv;
}


//////////////////////////////////////////////////////////////

ipc_t sw_vlan_cmd(int resp_mod, int cmd, char *data, int len)
{
    vlan_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    vlan_table *vt = NULL;
    int shmid = 0;
    
    msg = (vlan_msg *)data;
    /*check data length*/
    if(len != sizeof(vlan_msg)){
        print_err("%s %d, unknown length, %d\n", __func__, __LINE__, len);
        return IPC_ERR_LEN;
    }
    //VLAN_DEBUG("vlan_tab size: %d * 4096", sizeof(vlan_table));
    PRINT_LOG(PRINT_VAL, "msg->action:%d", msg->action);
    switch(msg->action){
    case CMD_SWITCH_CREATE_VLAN:
        return sw_adaptor_vlan_create(msg->vlan_id_s);
    case CMD_SWITCH_CREATE_VLAN_MULTI:
        rc = sw_vlan_create_multi(msg->vlan_id_s, msg->vlan_id_e);
        break;
    case CMD_SWITCH_ADD_VLAN_PORT:
        rc = sw_adaptor_vlan_add_port(data);
		break;
    case CMD_SWITCH_ADD_VLAN_DESCRIPTION:
	rc = sw_adaptor_vlan_add_description(data);
	break;
    case CMD_SWITCH_GET_VLAN_INFO_SINGLE:
        if(sw_vlan_exist(msg->vlan_id_s) != TRUE)
            return ERR_VLAN_NOT_EXISTS;
        
        msg->tagged_pbmp = g_switch_data.vlan.vlan_tab[msg->vlan_id_s-1].tagged_pbmp;
        msg->untagged_pbmp = g_switch_data.vlan.vlan_tab[msg->vlan_id_s-1].untagged_pbmp;
	strncpy (msg->description, g_switch_data.vlan.vlan_tab[msg->vlan_id_s - 1].description,sizeof (msg->description) - 1);
	msg->description[sizeof (msg->description) - 1] = '\0';

        PRINT_LOG(PRINT_VAL, "tag_pbmp:0x%x%x", msg->tagged_pbmp.pbmp[1], g_switch_data.vlan.vlan_tab[msg->vlan_id_s-1].tagged_pbmp.pbmp[0]);
        PRINT_LOG(PRINT_VAL, "untagged_pbmp:0x%x%x", msg->untagged_pbmp.pbmp[1], g_switch_data.vlan.vlan_tab[msg->vlan_id_s-1].untagged_pbmp.pbmp[0]);
        ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(vlan_msg), &rc);
        rc = RT_HAS_SEND_ACK;
        break;
    case CMD_SWITCH_GET_VLAN_INFO_RANGE:
        //return sw_vlan_get_range(data, len);
        vt = (vlan_table *)get_share_memory(&shmid, (key_t)KEY_GET_VLAN_ALL, SW_VLAN_ID_MAX*sizeof(vlan_table));
        //g_switch_data.vlan.vlan_tab[0].vlan_id = PVID_DEFAULT;
        memcpy(vt, g_switch_data.vlan.vlan_tab, SW_VLAN_ID_MAX*sizeof(vlan_table));
        ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(vlan_msg), &rc);
        rc = RT_HAS_SEND_ACK;
        share_memory_remove(vt);
        break;
    case CMD_SWITCH_DEL_VLAN_SINGLE:
        rc = sw_vlan_delete_single(msg->vlan_id_s);
		ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(vlan_msg), &rc);
		rc = RT_HAS_SEND_ACK;
		break;
    case CMD_SWITCH_DEL_VLAN_RANGE:
        return sw_vlan_delete_range(msg, len);
    case CMD_SWITCH_DEL_VLAN_PORT:
        return sw_adaptor_vlan_remove_port(data);
        break;
    case CMD_SWITCH_VLAN_MCASTFLOOD_SET:
        return sw_adaptor_vlan_mcastflood_set(data);
        break;
    default:
        print_debug("%s %d, unknown command, %d\n", __func__, __LINE__, msg->action);
        break;
    }
    return rc;
}


