
//some ipc msg struct 

#ifndef _SWITCH_H
#define _SWITCH_H

#include <sw_rstp.h>
#include <sw_port.h>
#include <sw_vlan.h>
#include <sw_mac_table.h>
#include <sw_knet.h>
#include <sw_acl.h>
#include <sw_service_port.h>

#if SYS_PON_PORT_MAX == 16
#define SW_8022_MANAGE_PORT 9
#elif SYS_PON_PORT_MAX == 8
#define SW_8022_MANAGE_PORT1 3
#define SW_8022_MANAGE_PORT0 2
#elif SYS_PON_PORT_MAX == 4
#define SW_8022_MANAGE_PORT0 9
#else

#endif
#define SW_CPU_PORT 0
extern struct list_head Bridges;
typedef enum{
    SW_PKT_PROTOCOL_TYPE_NONE,

    SW_PKT_PROTOCOL_TYPE_RSTP,
    SW_PKT_PROTOCOL_TYPE_IGMP,
    SW_PKT_PROTOCOL_TYPE_MLD,//Add by Vincent@20190807
    SW_PKT_PROTOCOL_TYPE_L3_PPPOE_RELAY,//Add by sammy@2018/11/30
    SW_PKT_PROTOCOL_TYPE_LOOPBACK,
    SW_PKT_PROTOCOL_TYPE_LACP,
    SW_PKT_PROTOCOL_TYPE_DHCPv6,
    SW_PKT_PROTOCOL_TYPE_DHCPv4_UP,
    SW_PKT_PROTOCOL_TYPE_DHCPv4_DOWN,
    SW_PKT_PROTOCOL_TYPE_END
}SW_PKT_PROTOCOL_TYPE_t;

#define SW_PKT_PROTOCOL_MSG_LEN 1500
typedef struct sw_packet_msg_t{
    SW_PKT_PROTOCOL_TYPE_t  type;
    u32_t   port;
    u32_t   trunk;
    u16_t   vlan_id;
    u16_t   inner_vlan_id;
    u16_t   len;
    u16_t   no_vlan_tag;
    u8_t    msg[SW_PKT_PROTOCOL_MSG_LEN];
}sw_packet_msg;

typedef struct vlan_manage_t{
    vlan_table  vlan_tab[SW_VLAN_ID_MAX];
    //translation

    //aggregation
    
}vlan_mng;


typedef struct sw_port_manage_t{
    u32_t   port_id;  /* panel port */
    //u16_t   pvid;
    u8_t    priority;
    sw_port_vlan_tab vlan;
    //PORT_TYPE_t     vlan_type;
    
    sw_port_storm_config storm_ctrl[SW_PORT_STORM_CTRL_TYPE_COUNT];
    sw_port_attr  attr;

    u32_t   mac_learn_limit_count;
    sw_mirror_cfg  mirror;
	
	sw_rate_cfg rate[SW_RATE_TYPE_ALL];
}port_mng;


typedef struct mac_address_table_mng_t{
    u32_t   age_time;
    u32_t   black_hole_limit;
}mac_address_table_mng;


typedef struct switch_manage_t{
    port_mng  port_tab[SYS_PORT_MAX]; /* array's index is panel port */
    vlan_mng  vlan;
    mac_address_table_mng mac_tab;

    sw_rstp_mng  rstp;
    sw_mstp_mng  mstp;
    int         rstp_packet_queue_id;
    mac_addr    bcm0;
    mac_addr    eth0;
    int         mstp_packet_queue_id;

    
    int         imgp_mld_packet_queue_id;
	int         mld_packet_queue_id;//Add by Vincent@20190807 for ipv6 muticast  
    int         pppoe_relay_packet_queue_id;   //Add by sammy@2018/12/4 for L3 pppoe-relay
    int         loopback_packet_queue_id;   //Add by sammy@2010701 
    int         lacp_queue_id;   //Add by sammy@2010701 
    int			dhcpv6_packet_queue_id; //Added by Anthony@20191021 for DHCPv6
    int			dhcpv4_packet_queue_id; //Added by Anthony@20191116 for DHCPv4
}switch_mng;


#endif












