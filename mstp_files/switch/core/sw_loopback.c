/*
 * FileName:         -sw_loopback.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           Sammy,  Date: 2019-06-27
 * 
 */

#include <string.h>
#include <netinet/in.h>
#include <net/if.h>
#include <app_types.h>
#include <ipc_global.h>
#include <port_parse.h>
#include <log.h>
#include <app_global.h>
#include <sw_port.h>
#include <switch_err.h>
#include <err.h>
#include <bcm/knet.h>
#include <bcm/switch.h>
#include <bcm/types.h>
#include <time_stamp.h>
#include <switch.h>
#include <sw_loopback.h>
#include <alarm/alarm_core.h>

#ifndef sal_memset
#define sal_memset(a, b, c)     memset(a, b, c)
#endif

extern switch_mng g_switch_data;

int sw_loopback_detect_flag = DISABLE;

static lbd_cfg_t lbd_cfg = {
    .enable             =    DISABLE,
    .tx_interval        =    TX_DEFAULT_TIME,
    .recovery_interval  =    RX_DEFAULT_TIME,
    .rx_mode            =    AUTO,
};
    
/*  
destination address : ff:ff:ff:ff:ff:ff
eth_type            : 8899
sub-protocol        : 23
random_id           : TStech
*/
static lbd_frame_t tx_pkt_parameter = {
    .da = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF },
    .eth_type = { 0x88, 0x99 },
    .proto_id =  0x23 ,
    .random_id = { 0x54, 0x53, 0x74, 0x65, 0x63, 0x68}, 
};

static lbd_frame_t rx_pkt_parameter;
static lbd_port_sts_t port_cfg[LBD_PORT_MAX];
static int g_loopback_gid = 0;
static int g_loopback_eid = 0;
static bcm_policer_t g_loopback_protocol_policer = -1;


static int32 loopback_get_eth_mac(uint8* buf)
{
    int sock = 0;
    struct ifreq ifreq;

    if(!buf){
        print_err(" [Error] : parameter error. ");
        return FALSE;
    }

    #if 0   //modified by mandy @20190704
    sock = socket(AF_INET,SOCK_STREAM,0);
    if(sock < 0)
    {
        print_err(" [Error] : sock error. ");
        close(sock);
        return FALSE;
    }

    strcpy(ifreq.ifr_name,TS_INBAND_IFNAME);
    if(ioctl(sock,SIOCGIFHWADDR,&ifreq) < 0)
    {
        print_err(" [Error] : ioctl error. ");
        close(sock);
        return FALSE;
    }

    memcpy(buf, ifreq.ifr_hwaddr.sa_data,MAC_ADDR_SIZE);
    close(sock);
    #else
    buf[0] = g_switch_data.bcm0.addr[0];
    buf[1] = g_switch_data.bcm0.addr[1];
    buf[2] = g_switch_data.bcm0.addr[2];
    buf[3] = g_switch_data.bcm0.addr[3];
    buf[4] = g_switch_data.bcm0.addr[4];
    buf[5] = g_switch_data.bcm0.addr[5];

    #endif  //ended
    
    return TRUE;
    
}





/************************************  for tx  *****************************************/
static void loopback_tx_pkt_init(void)
{
    int rv = 0;
    rv = loopback_get_eth_mac(tx_pkt_parameter.sa);
    if(!rv){
        print_err(" [Error] : get eth mac error. ");
        return ;
    }
    memcpy(tx_pkt_parameter.user_id,tx_pkt_parameter.sa,MAC_ADDR_SIZE);
    memset(tx_pkt_parameter.padding, 0x0, sizeof(tx_pkt_parameter.padding));
    print_debug("mac:%02x:%02x:%02x:%02x:%02x:%02x"
        ,tx_pkt_parameter.user_id[0]
        ,tx_pkt_parameter.user_id[1]
        ,tx_pkt_parameter.user_id[2]
        ,tx_pkt_parameter.user_id[3]
        ,tx_pkt_parameter.user_id[4]
        ,tx_pkt_parameter.user_id[5]);
    return;
}

static void loopback_port_cfg_init(void)
{
    int i = 0;
    for(i=0;i<LBD_PORT_MAX;i++){
        port_cfg[i].recover_timer = lbd_cfg.recovery_interval;
        port_cfg[i].tx_timer = lbd_cfg.tx_interval;
        port_cfg[i].loop_status  = DISABLE;
        port_cfg[i].isLinkup  = PORT_STATUS_LINK_DOWN;
    }
    return;
}


static void loopback_tx_pkt_send(uint8 port_id)
{ 
    int rv=0,phy_port=0,bpdu_len=0;
    
    bpdu_len = sizeof(lbd_frame_t);
    tx_pkt_parameter.tx_port = port_id;
    phy_port = if_panel_to_sw(port_id);
    
    rv = sw_core_tx_api(phy_port, &tx_pkt_parameter, bpdu_len, 0, 0);
    if(rv != 0){
        print_err(" [Error] : bcm_tx fail, port_index = %d, vlan_id = %d, bpdu_len = %d, rv = %d!", port_id, 0, bpdu_len, rv);
    }
    return;
}




static void loopback_tx_timer(void)
{ 
    u32_t i =0;  
    for(i=0;i<LBD_PORT_MAX;i++){ 
        if(DISABLE == port_cfg[i].loop_status){
            port_cfg[i].tx_timer --;
            //printf("tx_timer -- = %d\r\n",port_cfg[i].tx_timer);
        }
    }
    return;
}


static void loopback_tx_pkt_output(void)
{ 
    u32_t i =0,phy_port_id = 0, link = 0;  
    for(i=1;i<=LBD_PORT_MAX;i++){
        
        phy_port_id = if_panel_to_sw(i + SYS_PON_PORT_MAX);            
        bcm_port_link_status_get(0, phy_port_id, &link);
        //printf("phy_port_id=%d\r\n",phy_port_id);   
       
        if((0 == port_cfg[i-1].tx_timer) && (DISABLE == port_cfg[i-1].loop_status)){
            port_cfg[i-1].tx_timer = lbd_cfg.tx_interval;
            if(PORT_STATUS_LINK_UP != link){
                port_cfg[i-1].isLinkup = PORT_STATUS_LINK_DOWN;
                continue;
            }
            port_cfg[i-1].isLinkup = PORT_STATUS_LINK_UP;
            loopback_tx_pkt_send(i + SYS_PON_PORT_MAX);
            //printf("phy_port_id=%d, index=%d, isLinkup= %d\r\n",phy_port_id,i, port_cfg[i-1].isLinkup);
            //printf("send tx_timer = %d\r\n",port_cfg[i-1].tx_timer);
        }
    }
    return;
}


/************************************  for rx  *****************************************/


static void loopback_recover_timer(void)
{ 
    u32_t i =0;  
    for(i=0;i<LBD_PORT_MAX;i++){ 
        //printf("port_cfg[%d].loop_status = %d,port_cfg[%d].loop_status = %d\r\n",i,port_cfg[i].loop_status,i,port_cfg[i].tx_timer);
        if(ENABLE == port_cfg[i].loop_status){
            port_cfg[i].recover_timer --;
            //printf("recover_timer -- = %d\r\n",port_cfg[i].recover_timer);
        }
    }
    return;
}


int sw_loopback_set_port_up(uint8 phy_port)
{
    int rv = 0, port_id = 0, xge_port_id = 0; 
    rv = bcm_port_enable_set(0, phy_port, TRUE);
    if(rv){
        print_err("port enable set failed. %d[state=%d]", phy_port, FALSE);
        return FALSE;
    }
    //printf(" Set phy-port %d up \r\n",phy_port);
    port_id  = (if_sw_to_panel(phy_port)) - SYS_PON_PORT_MAX;
    xge_port_id = port_id - SYS_SW_GE_PORT_MAX;
    if(port_id <= SYS_SW_GE_PORT_MAX){
        push_event_alarm_switch(ALARM_ID_SWITCH_PORT_LOOPBACK_OFF,
                                                    ALARM_GE_MASK, port_id);
        if (get_port_flag (port_id) != 0 ) {
            push_event_alarm_switch(ALARM_ID_SWITCH_PORT_LNK_UP, ALARM_GE_MASK, port_id);
            set_port_flag(port_id, 0);
        }

    }
    else{
        push_event_alarm_switch(ALARM_ID_SWITCH_PORT_LOOPBACK_OFF,
                                                    ALARM_XGE_MASK, xge_port_id);
        if (get_port_flag (xge_port_id) != 0 ) {
            push_event_alarm_switch(ALARM_ID_SWITCH_PORT_LNK_UP, ALARM_XGE_MASK, xge_port_id);
            set_port_flag(xge_port_id, 0);
        }
    }
    return TRUE;
}


int sw_loopback_set_port_down(uint8 phy_port)
{
    int rv = 0, port_id = 0, ge_port_id = 0, xge_port_id = 0;
    
    rv = bcm_port_enable_set(0, phy_port, FALSE);
    if(rv){
        print_err("port enable set failed. %d[state=%d]", phy_port, FALSE);
        return FALSE;
    }
    port_id  = if_sw_to_panel(phy_port);
    port_cfg[port_id-SYS_PON_PORT_MAX-1].isLinkup = PORT_STATUS_LINK_DOWN;
    port_cfg[port_id-SYS_PON_PORT_MAX-1].loop_status = ENABLE;
    port_cfg[port_id-SYS_PON_PORT_MAX-1].recover_timer = lbd_cfg.recovery_interval;
    //printf(" Set phy-port %d(index:%d) down \r\n",phy_port,port_id-SYS_PON_PORT_MAX-1);
    ge_port_id = port_id - SYS_PON_PORT_MAX;
    xge_port_id = port_id - (SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX);
    if(ge_port_id <= SYS_SW_GE_PORT_MAX){
        push_event_alarm_switch(ALARM_ID_SWITCH_PORT_LOOPBACK_ON,
                                    ALARM_GE_MASK, ge_port_id);
        if (get_port_flag (ge_port_id) != 1) {
            push_event_alarm_switch(ALARM_ID_SWITCH_PORT_LNK_DW, 
                                    ALARM_GE_MASK, ge_port_id);
            set_port_flag(ge_port_id, 1);
        }
    }
    else{
        push_event_alarm_switch(ALARM_ID_SWITCH_PORT_LOOPBACK_ON,
                                    ALARM_XGE_MASK, xge_port_id);
        if (get_port_flag (xge_port_id) != 1) {
            push_event_alarm_switch(ALARM_ID_SWITCH_PORT_LNK_DW, 
                                    ALARM_XGE_MASK, xge_port_id);
            set_port_flag(xge_port_id, 1);
        }
    }
    return TRUE;
}

int loopback_parse_rx_pkt(uint8 *pkt_data, uint32 pkt_len,uint32 form_port)
{
    //uint8 buff[LBD_PKT_MAX_SIZE] = {0};
    uint8 vlan_num = 0;
    uint8 *p = NULL;
    int i =0;
    
    if(!pkt_data || pkt_len<sizeof(lbd_frame_t) || pkt_len>LBD_PKT_MAX_SIZE){
        print_err(" [Error] : loopback_parse_rx_pkt fail.");
        return FALSE;
    }

    if( (0x81==pkt_data[12] && 0x00==pkt_data[13]) || (0x88==pkt_data[12] && 0xe8==pkt_data[13]) ){  
        vlan_num ++;
        if( (0x81==pkt_data[16]) && (0x00==pkt_data[17])  ){
           vlan_num ++;
        }
    }
    //printf("vlan_num=%d\r\n",vlan_num);

    p = pkt_data;

    //dst mac
    memcpy(&rx_pkt_parameter.da, p , sizeof(rx_pkt_parameter.da));
    p = p + sizeof(rx_pkt_parameter.da);
    //src mac
    memcpy(&rx_pkt_parameter.sa, p , sizeof(rx_pkt_parameter.sa));
    p = p + sizeof(rx_pkt_parameter.da);
    //strpping vlan 
    p = p + (4*vlan_num);
    //eth_type
    memcpy(&rx_pkt_parameter.eth_type, p , sizeof(rx_pkt_parameter.eth_type));
    p = p + sizeof(rx_pkt_parameter.eth_type);
    //proto_id
    rx_pkt_parameter.proto_id = *p;
    p = p + sizeof(rx_pkt_parameter.proto_id);
    //random_id
    memcpy(&rx_pkt_parameter.random_id, p , sizeof(rx_pkt_parameter.random_id));
    p = p + sizeof(rx_pkt_parameter.random_id);
    //user_id
    memcpy(&rx_pkt_parameter.user_id, p , sizeof(rx_pkt_parameter.user_id));
    p = p + sizeof(rx_pkt_parameter.user_id);
    //tx_port
    rx_pkt_parameter.tx_port = *p;
    p = p + sizeof(rx_pkt_parameter.tx_port);
    //padding
    memcpy(&rx_pkt_parameter.padding, p , sizeof(rx_pkt_parameter.padding));

    #if 0
    printf("da = %02x:%02x:%02x:%02x:%02x:%02x \r\n"
            ,rx_pkt_parameter.da[0]
            ,rx_pkt_parameter.da[1]
            ,rx_pkt_parameter.da[2]
            ,rx_pkt_parameter.da[3]
            ,rx_pkt_parameter.da[4]
            ,rx_pkt_parameter.da[5]);
    
    printf("sa = %02x:%02x:%02x:%02x:%02x:%02x \r\n"
            ,rx_pkt_parameter.sa[0]
            ,rx_pkt_parameter.sa[1]
            ,rx_pkt_parameter.sa[2]
            ,rx_pkt_parameter.sa[3]
            ,rx_pkt_parameter.sa[4]
            ,rx_pkt_parameter.sa[5]);

    printf("eth_type = 0x%02x %02x \r\n"
            ,rx_pkt_parameter.eth_type[0]
            ,rx_pkt_parameter.eth_type[1]);   
    
    printf("proto_id = 0x%02x  \r\n",rx_pkt_parameter.proto_id);      

    printf("random_id = %02x:%02x:%02x:%02x:%02x:%02x \r\n"
            ,rx_pkt_parameter.random_id[0]
            ,rx_pkt_parameter.random_id[1]
            ,rx_pkt_parameter.random_id[2]
            ,rx_pkt_parameter.random_id[3]
            ,rx_pkt_parameter.random_id[4]
            ,rx_pkt_parameter.random_id[5]);
    
    printf("user_id = %02x:%02x:%02x:%02x:%02x:%02x \r\n"
            ,rx_pkt_parameter.user_id[0]
            ,rx_pkt_parameter.user_id[1]
            ,rx_pkt_parameter.user_id[2]
            ,rx_pkt_parameter.user_id[3]
            ,rx_pkt_parameter.user_id[4]
            ,rx_pkt_parameter.user_id[5]);
            
    printf("tx_port = 0x%02x  \r\n",rx_pkt_parameter.tx_port); 

    for(i=0;i<LBD_PKT_PADDING_SIZE;i++){
        printf("%02x ",rx_pkt_parameter.padding[i]);
    }
    printf("\r\n");
    #endif
    
    if((rx_pkt_parameter.eth_type[0] == tx_pkt_parameter.eth_type[0]) &&
       (rx_pkt_parameter.eth_type[1] == tx_pkt_parameter.eth_type[1]) &&
       (rx_pkt_parameter.proto_id == tx_pkt_parameter.proto_id)){

        sw_loopback_set_port_down(form_port);
        
    }
    memset(&rx_pkt_parameter,0x00, sizeof(lbd_frame_t));
       
    return TRUE;
}

static void loopback_recover_handle(void)
{ 
    u32_t i =0;  
    for(i=1;i<=LBD_PORT_MAX;i++){
        //printf("handle port_cfg[%d].loop_status = %d\r\n",i,port_cfg[i-1].loop_status);
        if(port_cfg[i-1].loop_status != ENABLE)
            continue;

        if((0 == port_cfg[i-1].recover_timer)){
            
            port_cfg[i-1].loop_status = DISABLE;
            port_cfg[i-1].recover_timer = lbd_cfg.recovery_interval;
            port_cfg[i-1].tx_timer = lbd_cfg.tx_interval;
            port_cfg[i-1].isLinkup = PORT_STATUS_LINK_UP;
            sw_loopback_set_port_up(if_panel_to_sw(i+SYS_PON_PORT_MAX));
        }
    }
    return;
}


/************************************  acl for pkt to cpu  *****************************************/

int sw_loopback_CopyToCpu_add(int eid)
{
    int rv = 0;
    rv = bcm_field_entry_install(0, eid);
    if(rv != 0){
        print_err("  [Error] entry_install fail, rv = %d!\r\n", rv);
        return rv;
    }
    return 0;
}

int sw_loopback_CopyToCpu_del(int eid)
{
    int rv = 0;
    rv = bcm_field_entry_remove(0, eid);
    if(rv != 0){
        print_err("==>[Error] eid = %d, rv = %d!", eid, rv);
        return rv;
    }
    return 0;
}


int sw_acl_create_loopback_policer(bcm_policer_t *policer)
{
    bcm_policer_config_t pol_cfg = {0};
    int rc = 0;
    //bcm_policer_t policer_id = 0;

    bcm_policer_config_t_init(&pol_cfg);

    pol_cfg.flags = BCM_POLICER_MODE_PACKETS|BCM_POLICER_COLOR_BLIND;
    pol_cfg.mode = bcmPolicerModeSrTcm;
    pol_cfg.ckbits_sec = 1;
    //pol_cfg.max_ckbits_sec = 2000;
    pol_cfg.ckbits_burst = 1;
    //pol_cfg.max_pkbits_sec = 2000;
    //pol_cfg.kbits_current = 2000;
    pol_cfg.pkbits_sec = 1;
    pol_cfg.pkbits_burst = 1;

    if ((rc = bcm_policer_create(0, &pol_cfg, policer)) < 0){   
        print_err(" [Error] : create policer failed.%s", bcm_errmsg(rc));
        return rc;
    }
    return RT_OK;
}



//fp entry create 16 1
//fp qual 1 EtherType 0x8899 0xffff
//fp action add 1 bcmFieldActionCopyToCpu 0 0
int sw_loopback_uplinkCopyToCpu_init(void)
{
    int rv = 0;
    int  ether_data, ether_mask;
    bcm_pbmp_t    InPorts_data;
    bcm_pbmp_t    InPorts_mask;
    bcm_port_t bcm_port;
    UINT8 port;

    rv = bcm_field_entry_create(0, g_loopback_gid, &g_loopback_eid);
    if(rv != 0){
        print_err(" [Error] : entry_create fail, rv = %d!\r\n", rv);
        return rv;
    }

    ether_data = LBD_PKT_ETH_TYPE;
    ether_mask = LBD_PKT_ETH_MASK;
    
    rv = bcm_field_qualify_EtherType(0, g_loopback_eid, ether_data, ether_mask);
    if(rv != 0){
        print_err(" [Error] : qualify_EtherType fail, rv = %d!\r\n", rv);
        return rv;
    }

    if (bcm_field_action_add(0, g_loopback_eid, bcmFieldActionCosQCpuNew,3, 0) < 0){
        print_err(" [Error] : Loopback packet to cpu: action add cosq failed.%s", bcm_errmsg(rv));
        return RT_ERR;
    }
    rv = bcm_field_action_add(0, g_loopback_eid, bcmFieldActionCopyToCpu, 0, 0);
    if(rv != 0){
        print_err(" [Error] : Loopback action_add fail, rv = %d!\r\n", rv);
        return rv;
    }
    
    if (bcm_field_action_add(0, g_loopback_eid, bcmFieldActionGpDrop,0, 0) != BCM_E_NONE){
        print_err(" [Error] : Loopback  packet to cpu: action_add gp drop failed.%s", bcm_errmsg(rv));
        return RT_ERR;
    }   
    if (bcm_field_action_add(0, g_loopback_eid, bcmFieldActionYpDrop,0, 0) != BCM_E_NONE){
        print_err(" [Error] : Loopback  packet to cpu: action_add yp drop failed.%s", bcm_errmsg(rv));
        return RT_ERR;
    }
    if (bcm_field_action_add(0, g_loopback_eid, bcmFieldActionRpDrop,0, 0) != BCM_E_NONE){
        print_err(" [Error] : Loopback  packet to cpu: action_add rp drop failed.%s", bcm_errmsg(rv));
        return RT_ERR;
    }       

    if ((rv = bcm_field_entry_policer_attach(0, g_loopback_eid, 0, g_loopback_protocol_policer)) < 0){
        print_err(" [Error] : Loopback to cpu: attach policer failed.%s", bcm_errmsg(rv));
        return RT_ERR;
    }

    return 0;
}



int sw_loopback_acl_init(void)
{
    int rv = 0;
    bcm_field_qset_t    qset;
    bcm_field_qualify_t qual;
    bcm_field_group_t   gid;
    int eid_1 = 0, eid_2 = 0;

	#if 0
    BCM_FIELD_QSET_INIT(qset);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyEtherType);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPorts);
    //BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyDstIp);

    rv = bcm_field_group_create(0, qset, BCM_FIELD_GROUP_PRIO_ANY, &gid);
    if(rv != 0){
        print_err(" [Error] : Loopback group_create fail, rv = %d!\r\n", __func__, rv);
        return rv;
    }
    g_loopback_gid = gid;
	#else
	g_loopback_gid = sw_core_acl_internal_group_get();
	#endif

    rv = sw_acl_create_loopback_policer(&g_loopback_protocol_policer);
    if(rv){
        print_err(" [Error] : Loopback creat policer failed. Please check !");
        return RT_ERR;
    }
    
    
    sw_loopback_uplinkCopyToCpu_init();

    return 0;
}


/************************************  handle  *****************************************/

void* loopback_timer_thread(void)
{
    
    while(1){
        if(ENABLE != lbd_cfg.enable){
            time_wait(TIME_DELAY_1S);
            continue;
        } 
        time_wait(TIME_DELAY_1S);
        loopback_tx_timer();
        loopback_tx_pkt_output();   
        if(lbd_cfg.rx_mode == AUTO){
            loopback_recover_timer();
            loopback_recover_handle();   
        }
    }

    print_err("Error : loopback_tx_thread quit!\r\n");
    return NULL;
}


void* loopback_rx_thread(void)
{
    sw_packet_msg *msg = NULL;
    int real_len;
    int i,j, length, rv = 0;
    
    while(1){
        /*
        if(ENABLE != lbd_cfg.enable){
            time_wait(TIME_DELAY_1S);
            continue;
        } 
        */
        //time_wait(TIME_DELAY_1S);

        
        rv = msg_q_rcv(sw_get_loopback_detection_queue_id(), &msg,0, &real_len);
        if(rv != 0 || !msg){
            print_err(" [Error] : msg_q_rcv fail, rv = %d!", rv);
            continue;
            //return -1;
        }
        //print_debug("rec_port = %d,  len = %d, msg->len=%d",msg->port, real_len, msg->len);
        
        loopback_parse_rx_pkt(msg->msg,msg->len - 4,msg->port);
        
       
        //printf("----------------------------   loopback_rx_thread end  ----------------------------------------");
    }

    print_err("Error : loopback_tx_thread quit!\r\n");
    return NULL;
}


void sw_loopback_detection_init(void)
{
    int err,rv=0;
    pthread_t   loopback_thr_timer;
    pthread_t   loopback_thr_rx;

  
    loopback_tx_pkt_init();
    loopback_port_cfg_init();
    sw_loopback_acl_init();

        
    if ((err = pthread_create(&loopback_thr_timer, NULL, 
        loopback_timer_thread, (void*) NULL)) != 0)
            print_err("couldn't start loopback timer thread\n");
    
    if ((err = pthread_create(&loopback_thr_rx, NULL, 
        loopback_rx_thread, (void*) NULL)) != 0)
            print_err("couldn't start loopback rx thread\n");
    
    return;
}


/************************************  for vty start *****************************************/

int sw_loopback_set_enable(uint8 flag)
{
	if(lbd_cfg.enable == flag){
		return 0;
	}
    lbd_cfg.enable = flag; 
    print_debug("lbd_cfg.enable = %d ,g_loopback_protocol_policer=%d",lbd_cfg.enable,g_loopback_protocol_policer);
    
    if(ENABLE == lbd_cfg.enable){
        sw_loopback_CopyToCpu_add(g_loopback_eid);
        ts_sw_loopback_packet_to_api();
        sw_loopback_detect_flag   = ENABLE;
    }
    else{
        sw_loopback_CopyToCpu_del(g_loopback_eid);
        ts_sw_loopback_packet_to_api_destroy();
        loopback_port_cfg_init();
        sw_loopback_detect_flag   = DISABLE;
    }
    
    return IPC_OK;
}

int sw_loopback_port_enable(uint8 port_id)
{
    port_id = port_id - SYS_PON_PORT_MAX;
    port_cfg[port_id - 1].loop_status = DISABLE;
    port_cfg[port_id - 1].recover_timer = lbd_cfg.recovery_interval;
    port_cfg[port_id - 1].tx_timer = lbd_cfg.tx_interval;
    port_cfg[port_id - 1].isLinkup = PORT_STATUS_LINK_UP;
    sw_loopback_set_port_up (if_panel_to_sw (port_id + SYS_PON_PORT_MAX));
    return IPC_OK;
}

ipc_t sw_loopback_adaptor_cmd(int resp_mod, int cmd, char *data, int len)
{
    print_debug("sw_loopback_adaptor_cmd start");
    ipc_t rc = IPC_OK;
    sw_loopback_msg* msg  = NULL;

    int i = 0;
 
    msg = (sw_loopback_msg *)data;
    //print_debug("action=%d",msg->action);
    switch(msg->action){
        case CMD_SWITCH_LOOPBACK_DETECTION_ENABLE_SET:
            rc = sw_loopback_set_enable(msg->flag);
            break;
        case CMD_SWITCH_LOOPBACK_DETECTION_PORT_ENABLE_SET:
            rc = sw_loopback_port_enable(msg->port_id);
            break;
        case CMD_SWITCH_LOOPBACK_DETECTION_TX_INTERVAL_SET:
            lbd_cfg.tx_interval = msg->tx_interval;
            for(i=0;i<LBD_PORT_MAX;i++){
                port_cfg[i].tx_timer = lbd_cfg.tx_interval;
                print_debug("port_cfg[%d].tx_timer = %d ",i,lbd_cfg.tx_interval);
            }
            print_debug("lbd_cfg.tx_interval = %d ",lbd_cfg.tx_interval);
            break;
        case CMD_SWITCH_LOOPBACK_DETECTION_RX_INTERVAL_SET:
            lbd_cfg.recovery_interval = msg->rx_interval;
            print_debug("lbd_cfg.recovery_interval = %d ",lbd_cfg.recovery_interval);
            break;
        case CMD_SWITCH_LOOPBACK_DETECTION_MODE_SET:
            lbd_cfg.rx_mode = msg->rx_mode;
            print_debug("lbd_cfg.rx_mode = %d ",lbd_cfg.rx_mode);
            break;
        case CMD_SWITCH_LOOPBACK_DETECTION_CFG_SHOW:
            msg->flag = lbd_cfg.enable;
            msg->rx_interval = lbd_cfg.recovery_interval;
            msg->tx_interval = lbd_cfg.tx_interval;
            msg->rx_mode = lbd_cfg.rx_mode;
            print_debug("flag=%d, rx_interval=%d, tx_interval=%d",msg->flag,msg->rx_interval,msg->tx_interval );
            ipc_ack(resp_mod, cmd, (char *)msg, sizeof(sw_loopback_msg), &rc); 
            break;
		case CMD_SWITCH_LOOPBACK_DETECTION_CFG_SET:		//add by anthony@20190702 for web
			lbd_cfg.tx_interval = msg->tx_interval;
			lbd_cfg.recovery_interval = msg->rx_interval;
            lbd_cfg.rx_mode = msg->rx_mode;
			rc = sw_loopback_set_enable(msg->flag);
			break;
        default:
            print_debug("unknown command, %d\n", msg->action);
            break;
        }
    
        
    return rc;
}


