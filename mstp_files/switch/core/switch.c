/*
 * FileName:         -switch.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           King Zhu,  Date: 2018-03-20
 * 
 */

#include <app_types.h>
#include <app_global.h>
#include <time_stamp.h>
#include <log.h>
#include <port_parse.h>
#include <ipc_global.h>
#include "module_interface.h"
#include <queue_msg.h>

#include <shared/port.h>
#include <bcm/types.h>
#include <bcm/stg.h>

#include <soc/types.h>
#include <bcm/port.h>
#include <bcm/switch.h>
#include <bcm/stat.h>
#include <bcm/trunk.h>
#include <bcm/mcast.h>
#include <bcm_int/common/trunk.h>
#include <bcm/stg.h>
#include <bcm/field.h>
//#include <bcm/switch.h>
//#include <appl/diag/dport.h>
#include <appl/diag/shell.h>
#include <bcm/cosq.h>
#include <switch_cmd.h>
#include <sw_port.h>
#include <switch.h>
#include <mstp/mstp.h>
#include <sw_bound.h>
#include <switch_drv.h>

#include <semaphore.h>
#include <mqueue.h>
#include <igmp_conf.h>
#include <igmp_prt.h>
#include <igmp_ip.h>

#include <mld_conf.h>
#include <sys/ucontext.h>

#include <sw_l3_route.h>
#include <dhcp/ts_dhcpGlobal.h>
#include <dhcp/inet.h>
#include <sw_dhcpv6.h>
#include <sw_dhcpv4.h>
#include <sw_mac_table.h>
#include <err.h>

#include <alarm/alarm_core.h>

#define PON_GE_XGE_LLVID_TPID 0x9200
#define PON_GE_XGE_OUTER_VID_TPID 0x8100
#define PON_GE_XGE_INNER_VID_TPID 0x88a8


/* Default data for configuring RX system */
static bcm_rx_cfg_t g_rx_cfg = {
    8 * 1024, /* packet alloc size */
    4,        /* Packets per chain */
    1000,     /* Default pkt rate, global (all COS for this device) */
    100,      /* Burst doesn't matter */
    {  /* Just configure channel 1 */
        {0},  /* Channel 0 is usually TX */
        {    /* Channel 1, default RX */
            4,                     /* DV count (number of chains) */
            1000,                  /* Default pkt rate */
            0,                     /* No flags */
            0xff                   /* All COS to this channel */
        }
    },
    NULL,     /* Used default RX alloc and free routines */
    NULL,
    0        /* flags */
};


process_cmd g_switch_cmd[] = {
            //{CMD_SWITCH_VLAN, sw_vlan_cmd},
        };


switch_mng g_switch_data;
sw_l3_route_cfg_t g_l3_route_cfg[4];
sw_l3_route_rule_t g_l3_rule[l3_RULE_MAX];
acl_entry_t g_acl_array[MAX_ACL_NUM_ID];
sw_service_port_tbl_t g_Vport[V_PORT_MAX] = {-1};
sw_service_mcast_tbl_t g_vport_igmp[SYS_PON_PORT_MAX];
sw_service_bcast_tbl_t g_vport_bcast[SYS_PON_PORT_MAX];

int g_ospfs_socketfd = 0;
int g_sw_client_sockfd = 0;
static int g_bcastGroup = 0;    //added by mandy @20190528
extern int sw_loopback_detect_flag;
extern int g_dhcpv6_server_relay_flag;
extern int g_dhcpv4_server_relay_flag;
extern ts_dhcpv4_relay_server_entry g_relay4_server_entry;
 time_t g_last_up_ts[MAX_PORTS_ALL+1] ;
 int g_prev_link_status[MAX_PORTS_ALL +1] ;
//bool g_prev_link_status [MAX_PORTS_ALL +1] ={ false};
int g_sw_igmp_mld_msgid=-1;

/* Added by Anthony@20190319 for OLT license */
int g_sw_license_expired=0;

int g_downstream_gid = -1;
int g_downstream_eid = -1;

int gflag_ge[SYS_SW_GE_PORT_MAX+1] = {0};
int gflag_xge[SYS_SW_XGE_PORT_MAX+1] = {0};
int port_flap_count[SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MAX+1] = {0};


/* Added by Anthony@20191021 for DHCPv6 */
int sw_get_DHCPv6_queue_id()
{
    return g_switch_data.dhcpv6_packet_queue_id;
}

int sw_get_DHCPv4_queue_id()
{
    return g_switch_data.dhcpv4_packet_queue_id;
}


int sw_get_igmp_mld_queue_id()
{
    return g_switch_data.imgp_mld_packet_queue_id;
}

/*Add by Vincent @20190807 for IPV6 muticast*/
int sw_get_mld_queue_id()
{
    return g_switch_data.mld_packet_queue_id;
}

int sw_get_pppoe_relay_queue_id()
{
    return g_switch_data.pppoe_relay_packet_queue_id;
}

int sw_get_loopback_detection_queue_id()
{
    return g_switch_data.loopback_packet_queue_id;
}

int sw_get_lacp_queue_id()
{
    return g_switch_data.lacp_queue_id;
}


int sw_get_rstp_queue_id()
{
    return g_switch_data.rstp_packet_queue_id;
}

int sw_get_mstp_queue_id()
{
    return g_switch_data.mstp_packet_queue_id;
}

int sw_adaptor_log_cmd(int resp_mod, int cmd, char *data, int len)
{
    ipc_t rc = RT_OK;
    char flag = 0;
    log_value_cmd(data, &flag);
    if(flag){
        ipc_ack(resp_mod, cmd, (u8_t *)data, sizeof(struct zlog), &rc);
        rc = RT_HAS_SEND_ACK;
    }
	
    return rc;
}

ipc_t sw_module_adaptor_log_cmd(int resp_mod, int cmd, char *data, int len)
{
    ipc_t rc = RT_OK;
    char flag = 0;

    //check data length    
	if(len != sizeof(IPCC_LOG_ST)){
		print_err("unknown length, %d \r\n", len);
		return IPC_ERR_LEN;
	}
    //test debugFlag
    //sw_core_debugFlag_test();

    module_log_value_cmd(data, &flag);
    if(flag){
        ipc_ack(resp_mod, cmd, (u8_t *)data, sizeof(IPCC_LOG_ST), &rc);
        rc = RT_HAS_SEND_ACK;
    }
	
    return rc;
}

int rtc_set(int year, int month, int day, int hour, int min, int sec)
{
    char args[sizeof("xxxx.xx.xx-xx:xx:xx")] = {0};

    snprintf(args, sizeof(args), "%d.%d.%d-%d:%d:%d", year, month, day, hour, min, sec);
    //soc_i2c_ds1339_rtc_cfg(0, args);

    return 0;
}

/*added by mandy @20190524*/
//pon_portId range: from 1 to MAX
int ts_sw_mcast_vport_id_get(UINT8 pon_portId)
{
    return g_vport_igmp[pon_portId-1].vport_id;
}
/*ended*/

int sw_adaptor_switch_drv_cmd(int resp_mod, int cmd, char *data, int len)
{
    ipc_t rc = RT_OK;
    char flag = 0;
    ipc_common_msg *msg = (ipc_common_msg *)data;
    sw_drv_rtc *rtc = NULL;
    print_debug("switch driver, action=%d", msg->action);
    switch(msg->action){
    case CMD_SW_DRV_RTC_TIME_SET:
        rtc = (sw_drv_rtc *)msg->msg;
        rc = rtc_set(rtc->year, rtc->month, rtc->day, rtc->hour, rtc->min, rtc->sec);
        break;
    case CMD_SW_DRV_RTC_SYNC:
        rc = sh_process_command(0, "rtc sync");
        break;
    case CMD_SW_DRV_RESET_8022:
        //system_cs8022_reset();
        break;
    }
    
    return rc;
}


int g_system_vty_config_over = FALSE;

olt_bool system_start_complete()
{
    return g_system_vty_config_over;
}


int sw_gpon_port_led_linkstatus(bcm_port_t pon_port, char link_status)
{
	int rv;
	bcm_port_info_t info;
	
	info.linkstatus = BCM_PORT_LINK_STATUS_UP;
	//pon_port = 1;
	//link_status = 1;
	//print_debug("==> pon_port = %d, link_status = %d", pon_port, link_status);
	rv = sw_gpon_led_linkstatus(pon_port, link_status, &info);
	if(rv)
		print_err(" Error, sw_gpon_led_linkstatus failed.(%d)", rv);
	
	return 0;
}

/*added by mandy @20200227*/
static int setup_sigaction(int signo, void sighandler(int , siginfo_t* , void*)) 
{
    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_sigaction = sighandler;
    action.sa_flags = SA_SIGINFO;
    if (sigaction(signo, &action, NULL) < 0) 
    {
        perror("sigaction error");
        return -1;
    }

    return 0;
}

static void signal_segv_handle(int signum, siginfo_t* info, void*ptr) 
{
    const char *si_codes[3] = {"", "SEGV_MAPERR", "SEGV_ACCERR"};
    char arm_reg[][10]={
        "r0 ($ 0)","r1 ($ 1)","r2 ($ 2)","r3 ($ 3)",
        "r4 ($ 4)","r5 ($ 5)","r6 ($ 6)","r7 ($ 7)",
        "r8 ($ 8)", "r9 ($ 9)","r10($10)", "fp ($11)",
        "ip ($12)", "sp ($13)","lr ($14)", "pc ($15)",
        "cpsr ($16)"
    };

    char buf[256] = {0};
    int  count;
    size_t i;
    ucontext_t *ucontext = (ucontext_t*)ptr;
    unsigned long *arm_r;
    /*锟斤拷为锟接达拷锟斤拷锟节猴拷台锟斤拷锟斤拷锟截憋拷stdout/stdin/stderr,锟斤拷锟斤拷锟斤拷锟铰达拷*/
    stderr = fopen("/dev/console","w");
    if(stderr){
    count = readlink( "/proc/self/exe", buf, 256 );
    buf[ count ] = '\0';
    fprintf(stderr, "\r\npath:%s\r\n",buf);
    fprintf(stderr, "\nSegmentation Fault!\r\n");
    fprintf(stderr, "info.si_signo = %d\r\n", signum);
    fprintf(stderr, "info.si_errno = %d\r\n", info->si_errno);
    fprintf(stderr, "info.si_code = %d (%s)\r\n", info->si_code, si_codes[info->si_code]);
    fprintf(stderr, "info.si_addr = %p\r\n", info->si_addr);

    fprintf(stderr, "EPC=0x%08lx\r\n",ucontext->uc_mcontext.arm_pc);
    fprintf(stderr, "RA=0x%08lx\r\n",ucontext->uc_mcontext.arm_lr);
    arm_r = &ucontext->uc_mcontext.arm_r0;
    for (i = 0; i < 17; i++){
        if (i%2 == 0)
            fprintf(stderr, "\r\n");
        fprintf(stderr, "%s = 0x%08lx           ", arm_reg[i], *(arm_r++));
    }
    fprintf(stderr,"\r\n");
    }
    else{
	    print_err("Error opening file: /dev/console");  
    }

    print_err("==> path:%s",buf);
    print_err("==> Segmentation Fault!");
    print_err("==> info.si_signo = %d", signum);
    print_err("==> info.si_errno = %d", info->si_errno);
    print_err("==> info.si_code = %d (%s)", info->si_code, si_codes[info->si_code]);
    print_err("==> info.si_addr = %p", info->si_addr);
    
    print_err("==> EPC=0x%08lx",ucontext->uc_mcontext.arm_pc);
    print_err("==> RA=0x%08lx",ucontext->uc_mcontext.arm_lr);
    arm_r = &ucontext->uc_mcontext.arm_r0;
    for (i = 0; i < 17; i++){
        print_err("==> %s = 0x%08lx", arm_reg[i], *(arm_r++));
    }
    {
        #define TS_SWITCH_SEGV_LOG_PATH  "/var/log/switch_segv.log"

        FILE *fp;
        char cmd[256];

        if(!access(TS_SWITCH_SEGV_LOG_PATH, F_OK)){
            sprintf(cmd, "mv %s %s.old -f && touch %s", TS_SWITCH_SEGV_LOG_PATH, TS_SWITCH_SEGV_LOG_PATH, TS_SWITCH_SEGV_LOG_PATH);
            //printf("cmd : %s\n", cmd);
            system(cmd);
        }

        fp = fopen(TS_SWITCH_SEGV_LOG_PATH, "w");
        if(fp)
        {
            fprintf(fp, "path:%s\n",buf);
            fprintf(fp, "\nSegmentation Fault!\n");
            fprintf(fp, "info.si_signo = %d\n", signum);
            fprintf(fp, "info.si_errno = %d\n", info->si_errno);
            fprintf(fp, "info.si_code = %d (%s)\n", info->si_code, si_codes[info->si_code]);
            fprintf(fp, "info.si_addr = %p\n", info->si_addr);
            
            fprintf(fp, "EPC=0x%08lx\n",ucontext->uc_mcontext.arm_pc);
            fprintf(fp, "RA=0x%08lx\n",ucontext->uc_mcontext.arm_lr);
            arm_r = &ucontext->uc_mcontext.arm_r0;
            for (i = 0; i < 17; i++){
                if (i%2 == 0)
                    fprintf(fp, "\n");
                fprintf(fp, "%s = 0x%08lx           ", arm_reg[i], *(arm_r++));
            }
            fprintf(fp,"\n");
            fprintf(fp,"========================================\n");

			//DebugBacktrace(signum, info, ptr, fp);
            
            fclose(fp);
        }

		arm_backtrace(ptr,TS_SWITCH_SEGV_LOG_PATH);
		
        memset(cmd, 0x00, sizeof(cmd));
        sprintf(cmd, "addr2line -e %s 0x%08lx -f >> %s", buf, ucontext->uc_mcontext.arm_pc, TS_SWITCH_SEGV_LOG_PATH);
        system(cmd);

        memset(cmd, 0x00, sizeof(cmd));
        sprintf(cmd, "free -m >> %s", TS_SWITCH_SEGV_LOG_PATH);
        system(cmd);

        memset(cmd, 0x00, sizeof(cmd));
        sprintf(cmd, "cat /proc/meminfo >> %s", TS_SWITCH_SEGV_LOG_PATH);
        system(cmd);

        memset(cmd, 0x00, sizeof(cmd));
        sprintf(cmd, "cat /proc/%d/status >> %s", getpid(), TS_SWITCH_SEGV_LOG_PATH);
        system(cmd);

        memset(cmd, 0x00, sizeof(cmd));
        sprintf(cmd, "cat /proc/%d/maps >> %s", getpid(), TS_SWITCH_SEGV_LOG_PATH);
        system(cmd);

    }
    

    exit((0-signum));
}
/*ended*/

/*added by Mandy @20201017*/
static LCN_STATUS_t g_lcnStatus = {0};

static char is_feature_lcn_start(unsigned char feature)
{
    if(g_lcnStatus.featureLcn_startFlag & (1<<feature))
        return 1;
    else
        return 0;
}

static char is_l3_feature_lock(void)
{
    if(is_feature_lcn_start(FEATURE_LCN_L3) && (0==g_lcnStatus.featureLcn_remainTime[FEATURE_LCN_L3]))
        return 1;
    else
        return 0;
}
/*ended*/

int switch_msg_process(int msgcmd, int resp_mod, char *msgbuf, int length)
{
    ipc_t rc = 0;   //modified by YCM @20181201: short to ipc_t
    int i = 0;
    u16_t port = 0, phy_port = 0;
    u32_t physical_port_id = 0;

    //PRINT_LOG(PRINT_DBG, "msgcmd=%d", msgcmd);

    switch(msgcmd){
        case PUSH_EVENT_VTY_INIT_COMPLETE:
            g_system_vty_config_over = TRUE;
            print_debug("recv vty config over msg.");
            break;
        case CMD_SWITCH_VLAN:
            rc = sw_vlan_cmd(resp_mod, msgcmd, msgbuf, length);
            break;
        case CMD_SWITCH_BCM_SHELL_DEBUG:
            rc = sw_bcm_shell_debug_cmd(resp_mod, msgcmd, msgbuf, length);
            break;
        case CMD_SW_ENABLE_ALL_UPLINK_PORT:
            ForeachGeId(port){
                physical_port_id = geif_panel_to_sw(port);
                bcm_port_enable_set(0, physical_port_id, TRUE);                
                //fiber set
                if(port < 5)
                    continue;
                if(rc = bcm_port_autoneg_set(0, physical_port_id, 0) < 0) {
                    print_err(" Error, Failed to set autoneg to false.");
                }
                if(rc = bcm_port_pause_set(0, physical_port_id, 0, 0) < 0) {
                    print_err(" Error, Failed to set tx/rx pause to false.");
                }
            }
            ForeachXGeId(port){
                physical_port_id = xgeif_panel_to_sw(port);
                bcm_port_enable_set(0, physical_port_id, TRUE);
                bcm_port_speed_set(0, physical_port_id, 10000);
                //fiber set
                if(port < 5)
                    continue;
                if(rc = bcm_port_autoneg_set(0, physical_port_id, 0) < 0) {
                    print_err(" Error, Failed to set autoneg to false.");
                }
                if(rc = bcm_port_pause_set(0, physical_port_id, 0, 0) < 0) {
                    print_err(" Error, Failed to set tx/rx pause to false.");
                }
            }
            break;
        case CMD_SYSTEM_LOG:
            rc = sw_adaptor_log_cmd(resp_mod, msgcmd, msgbuf, length);
            break;
        case CMD_SYSTEM_MODULE_LOG:
            print_debug("enter switch msg process.");
            rc = sw_module_adaptor_log_cmd(resp_mod, msgcmd, msgbuf, length);
            break;
        case CMD_SWITCH_PORT:
            rc = sw_port_adaptor_cmd(resp_mod, msgcmd, msgbuf, length);
            break;
        case CMD_SWITCH_MAC:
            rc = sw_mac_table_adaptor_cmd(resp_mod, msgcmd, msgbuf, length);
            break;
        case CMD_SWITCH_MAC_MOVE:
            rc = sw_mac_move_table_adaptor_cmd(resp_mod, msgcmd, msgbuf, length);
            break;
        case CMD_SWITCH_DRV:
            rc = sw_adaptor_switch_drv_cmd(resp_mod, msgcmd, msgbuf, length);
            break;	
			case CMD_SWITCH_ACL:
				rc = sw_acl_cmd(resp_mod, msgcmd, msgbuf, length);
				break;
			case CMD_SWITCH_IGMP:
				rc = sw_igmp_cmd(resp_mod, msgcmd, msgbuf, length);			
				break;
			case CMD_SWITCH_RSTP:
				rc = sw_rstp_cmd(resp_mod, msgcmd, msgbuf, length);			
				break;
			case CMD_SWITCH_SERVICE_PORT:
				rc = sw_service_port_cmd(resp_mod, msgcmd, msgbuf, length);
				break;
			case CMD_SWITCH_VLAN_INBAND:
				rc = sw_vlan_inband_cmd(resp_mod, msgcmd, msgbuf, length);
				break;
			case CMD_SWITVH_CONFIG_OUTBAND:
				rc = sw_outbound_cmd(resp_mod, msgcmd, msgbuf, length);
				break;
			case CMD_IGMP_MLD:
				rc = igmp_mld_cmd(resp_mod, msgcmd, msgbuf, length);
				break;
			/*IPV6 MLD Add by Vincent201908080*/
			case CMD_IPV6_MLD:
				rc = msg_mld_cmd(resp_mod, msgcmd, msgbuf, length);
				break;			
			case CMD_LINK_AGGREGATION:
				rc = sw_link_aggregation_cmd(resp_mod, msgcmd, msgbuf, length);
				break;
			case CMD_SWITCH_SNMP:
				rc = sw_snmp_cmd(resp_mod, msgcmd, msgbuf, length);
				break;
			/*L3 */
			case CMD_SWITCH_L3_ROUTE:
			    #if 0
                if(is_l3_feature_lock())  //added by Mandy @20201013
                {
                    printf("==>[Warning] L3 feature has been locked!\r\n");
                    rc = ERR_FEATURE_LOCK;
                    break;
                }
                #endif
				rc = sw_l3_route_cmd(resp_mod, msgcmd, msgbuf, length);
				break;
				
			case PUSH_EVENT_PON_LOS_ALARM_EVENT:	//added by YCM @20180630 for pon led
					{
						pon_led_status *p_pon_led;
						p_pon_led = (pon_led_status *)msgbuf;
						//print_debug("==>[switch] pon_id = %d, led_status = %d\n", p_pon_led->pon_id, p_pon_led->led_status);
						phy_port = if_panel_to_sw(p_pon_led->pon_id + 1); 			
						if(PON_LED_ON == p_pon_led->led_status){
							//print_debug("==>[switch] pon_id = %d, PON_LED_ON!\n", p_pon_led->pon_id);
							sw_gpon_port_led_linkstatus(phy_port, PON_LED_ON);
						}
						else if(PON_LED_OFF == p_pon_led->led_status){
							//print_debug("==>[switch] pon_id = %d, PON_LED_OFF!\n", p_pon_led->pon_id);
							sw_gpon_port_led_linkstatus(phy_port, PON_LED_OFF);
						}
			
					}
					break;//ended
			case PUSH_EVENT_ALARM_SWITCH:
					phy_port = geif_panel_to_sw(1);
					{


					}
					break;
                    
        case CMD_SWITCH_L3_PPPOE_RELAY:  //Add by sammy@2018/11/29 for l3 pppoe relay
            rc = sw_l3_pppoe_relay_cmd(resp_mod, msgcmd, msgbuf, length);			
            break;
		//added by bert.lee
		case CMD_SWITCH_DHCP:
			rc = sw_dhcp_cmd(resp_mod, msgcmd, msgbuf, length);	
			break;
		case CMD_SW_DHCP_PORT_CONFIG:
			rc = sw_dhcpPortConfig_cmd(resp_mod, msgcmd, msgbuf, length);
			break;
	#ifndef USE_NEW_LICENSE  //added by mandy @20201009
		case PUSH_EVENT_LICENSE_UPDATED:
			print_debug("Get event PUSH_EVENT_LICENSE_UPDATED,g_sw_license_expired=%d",g_sw_license_expired);
			g_sw_license_expired = 0;
			sw_license_set_all_ge_xge_state(1);
			break;
		case PUSH_EVENT_LICENSE_EXPIRED:
			print_debug("Get event PUSH_EVENT_LICENSE_EXPIRED,g_sw_license_expired=%d",g_sw_license_expired);
			g_sw_license_expired = 1;
			sw_license_set_all_ge_xge_state(0);
			break;
    #endif  //ended
        case PUSH_EVENT_LICENSE_STATUS_UPDATE:  //added by Mandy @20201017
			//printf("==>[switch] license status update!\r\n");
            {
                LCN_STATUS_t *pLcnStatus = (LCN_STATUS_t *)msgbuf;
                g_lcnStatus = *pLcnStatus;
            }
            break;
		case CMD_SWITCH_HTTP:
			rc = sw_http_adaptor_cmd(resp_mod, msgcmd, msgbuf, length);
            break;
        case CMD_SWITCH_LOOPBACK:
			rc = sw_loopback_adaptor_cmd(resp_mod, msgcmd, msgbuf, length);
            break;
		case CMD_SWITCH_DHCPv6:
			rc = sw_DHCPv6_cmd(resp_mod, msgcmd, msgbuf, length);	
			break;
      default:
          for(i = 0; i < sizeof(g_switch_cmd)/sizeof(process_cmd);i++){
              if(g_switch_cmd[i].cmd == msgcmd){
                  rc = g_switch_cmd[i].func(resp_mod, msgcmd, msgbuf, length);
                  break;
              }
          }
          if(i == sizeof(g_switch_cmd)/sizeof(process_cmd))
              rc = IPC_ERR_CMD_NOT_FOUND;
          break;
    }
    
    if(rc != RT_HAS_SEND_ACK)
        ipc_ack_nomal(resp_mod, msgcmd, &rc);

    return IPC_OK;
}

int switch_init(void)
{
	memset(&g_switch_data, 0x00, sizeof(g_switch_data));    
	sw_port_param_init();

	g_switch_data.mac_tab.age_time = DEFAULT_MAC_AGE_TIME;
	msg_queue_create(&g_switch_data.rstp_packet_queue_id
	            , MSG_SYS_Q_DEPTH_DEFAULT, MSG_SYS_Q_SIZE_DEFAULT);
    msg_queue_create(&g_switch_data.mstp_packet_queue_id
                        , MSG_SYS_Q_DEPTH_DEFAULT, MSG_SYS_Q_SIZE_DEFAULT);

	msg_queue_create(&g_switch_data.imgp_mld_packet_queue_id
	            , MSG_SYS_Q_DEPTH_DEFAULT, MSG_SYS_Q_SIZE_DEFAULT);

	//Add by Vincent @20190807 for IPV6 muticast
	msg_queue_create(&g_switch_data.mld_packet_queue_id
	            , MSG_SYS_Q_DEPTH_DEFAULT, MSG_SYS_Q_SIZE_DEFAULT);				
    
    //Add by sammy@2018/12/4 for L3 pppoe relay
    msg_queue_create(&g_switch_data.pppoe_relay_packet_queue_id
    , MSG_SYS_Q_DEPTH_DEFAULT, MSG_SYS_Q_SIZE_DEFAULT);

    //Added by sammy@20190701
    msg_queue_create(&g_switch_data.loopback_packet_queue_id
    , MSG_SYS_Q_DEPTH_DEFAULT, MSG_SYS_Q_SIZE_DEFAULT);

    //Added by sammy@20190926
    msg_queue_create(&g_switch_data.lacp_queue_id
    , MSG_SYS_Q_DEPTH_DEFAULT, MSG_SYS_Q_SIZE_DEFAULT);

	/* Added by Anthony@20191021 for DHCPv6 */
	msg_queue_create(&g_switch_data.dhcpv6_packet_queue_id
    , MSG_SYS_Q_DEPTH_DEFAULT, MSG_SYS_Q_SIZE_DEFAULT);

	/* Added by Anthony@20191116 for DHCPv4 */
	msg_queue_create(&g_switch_data.dhcpv4_packet_queue_id
    , MSG_SYS_Q_DEPTH_DEFAULT, MSG_SYS_Q_SIZE_DEFAULT);
	
	utils_get_sys_mac_address("eth0", &g_switch_data.eth0);	
	utils_get_sys_mac_address(TS_INBAND_IFNAME, &g_switch_data.bcm0);

	sw_port_param_init();
	
  return RT_OK;
}


int switch_port_isolate(void)
{
    int pon_id = 0, ge_id = 0;
    bcm_pbmp_t pbmp;
	PRINT_LOG(PRINT_VAL, "switch_port_isolate...");

    BCM_PBMP_CLEAR(pbmp);

    ForeachGeId(ge_id){
        BCM_PBMP_PORT_ADD(pbmp, geif_panel_to_sw(ge_id));
    }
    ForeachXGeId(ge_id){
        BCM_PBMP_PORT_ADD(pbmp, xgeif_panel_to_sw(ge_id));
        BCM_PBMP_PORT_ADD(pbmp, xgeif_panel_to_sw(ge_id)+1);
    }
    ForeachPonId(pon_id){
        BCM_PBMP_PORT_ADD(pbmp, ponif_panel_to_sw(pon_id));
    }
    BCM_PBMP_PORT_ADD(pbmp, 0); //cpu

    ForeachPonId(pon_id){
        bcm_port_egress_set(0, ponif_panel_to_sw(pon_id), 0, pbmp);
    }
    //if p2p open
    //8022 dev0 --> dev1 

}

int cs8022_manage_interface_init(void)
{
    int rv = 0;
    bcm_pbmp_t pbmp, ubmp;
    bcm_vlan_action_set_t action;   
    u8_t command[64];
    u16_t port = 0;

    memset(command, 0x00, sizeof(command));
    BCM_PBMP_CLEAR(ubmp);
    BCM_PBMP_CLEAR(pbmp);
    bcm_vlan_action_set_t_init(&action);
    
    rv = bcm_vlan_create(0, SW_RESRV_VLAN_FOR_PON_MNG);
	if(rv)
		print_err(" Error, Create vlan(%d) failed.", SW_RESRV_VLAN_FOR_PON_MNG);
    #if 0
    //BCM_PBMP_PORT_ADD(pbmp, SW_CPU_PORT);
    //BCM_PBMP_PORT_ADD(pbmp, SW_8022_MANAGE_PORT);
    //BCM_PBMP_PORT_ADD(ubmp, SW_8022_MANAGE_PORT);
        print_debug("create msg:%s,pbmp.0:%x, pbmp.1:%x, ubm.0=%x"
            , bcm_errmsg(rv), pbmp.pbits[0], pbmp.pbits[1], ubmp.pbits[0]);
    pbmp.pbits[0]=  0x200;
    ubmp.pbits[0] = 0x000;
    rv = bcm_vlan_port_add(0, SW_RESRV_VLAN_FOR_PON_MNG, pbmp, ubmp);
    if(rv){
        print_debug("msg:%s,pbmp.0:%x, pbmp.1:%x, ubm.0=%x"
           , bcm_errmsg(rv), pbmp.pbits[0], pbmp.pbits[1], ubmp.pbits[0]);
    }
    #endif
    sh_process_command(0, "vlan add 4095 pbm=ge0,ge1,cpu ubm=ge0,ge1");
    
    sh_process_command(0, "pw start quiet");
    #if 0
    //bcm_port_ifilter_set(0,SW_8022_MANAGE_PORT,BCM_PORT_IFILTER_ON);
    rv = bcm_vlan_control_port_set(0, SW_8022_MANAGE_PORT, bcmVlanTranslateEgressEnable, 1);
    //rv = bcm_vlan_control_port_set(0, SW_8022_MANAGE_PORT, bcmVlanTranslateEgressMissDrop, 1);
    rv = bcm_vlan_control_port_set(0, SW_8022_MANAGE_PORT, bcmVlanTranslateEgressMissUntaggedDrop, 1);
    action.ot_outer = bcmVlanActionReplace;
    action.new_outer_vlan = SW_RESRV_VLAN_FOR_PON_MNG;
    bcm_vlan_translate_egress_action_add(0, SW_8022_MANAGE_PORT, SW_RESRV_VLAN_FOR_PON_MNG, 
                                                     0, &action);
    #endif
    //pvid set
    #if SYS_PON_PORT_MAX == 8

	#if 0 //modified by lhua
    bcm_port_untagged_vlan_set(0, SW_8022_MANAGE_PORT0, SW_RESRV_VLAN_FOR_PON_MNG);
    bcm_port_untagged_vlan_set(0, SW_8022_MANAGE_PORT1, SW_RESRV_VLAN_FOR_PON_MNG);

    rv = bcm_vlan_control_port_set(0, SW_8022_MANAGE_PORT0, bcmVlanTranslateEgressEnable, 1);
    rv = bcm_vlan_control_port_set(0, SW_8022_MANAGE_PORT0, bcmVlanTranslateEgressMissUntaggedDrop, 1);
    rv = bcm_vlan_control_port_set(0, SW_8022_MANAGE_PORT1, bcmVlanTranslateEgressEnable, 1);
    rv = bcm_vlan_control_port_set(0, SW_8022_MANAGE_PORT1, bcmVlanTranslateEgressMissUntaggedDrop, 1);
    action.ot_outer = bcmVlanActionDelete;
    //action.new_outer_vlan = SW_RESRV_VLAN_FOR_PON_MNG;
    bcm_vlan_translate_egress_action_add(0, SW_8022_MANAGE_PORT0, SW_RESRV_VLAN_FOR_PON_MNG, 
                                                     0, &action);
    bcm_vlan_translate_egress_action_add(0, SW_8022_MANAGE_PORT1, SW_RESRV_VLAN_FOR_PON_MNG,    	
													0, &action);
	#endif //if 0
    #elif SYS_PON_PORT_MAX == 4
    bcm_port_untagged_vlan_set(0, SW_8022_MANAGE_PORT, SW_RESRV_VLAN_FOR_PON_MNG);
    #endif
	
    //bcm_port_discard_set(0, SW_8022_MANAGE_PORT, );

	/*
		rv = sw_pon_manage_port_knet_filter_init();
    if(rv){
        system("reboot");
    }
	*/
	
    //check packetwatcher
	#if 0//Modified by Arno
    /*set bcm0.4095 promisc and up*/
    sprintf(command, "ifconfig bcm0.%d promisc up", SW_RESRV_VLAN_FOR_PON_MNG);
    system(command);
    #endif
	
    /*set all uplink port enable*/
    ForeachGeId(port){
        rv = bcm_port_enable_set(0, geif_panel_to_sw(port), TRUE);
		if(rv)
			print_err(" Error, Enable ge(%d) failed.", port);			
    }
	
	return RT_OK;
	
	
}



void switch_led_init(void)
{
#if 0
    const char *led_code="led prog 02 00 60 FC 12 C8 F8 05 28 60 FB 67 26 06 FC 80\
 			D2 16 74 02 06 F8 D2 05 75 1C 77 22 02 F8 42 00\
 			77 24 86 F8 3A 16 06 FB 67 3F 75 48 77 2E 28 32\
 			00 32 01 B7 97 75 4C 16 F8 CA 05 74 4C 77 48 06\
 			FB 12 A0 F8 15 1A 00 57 32 0F 87 57 32 0E 87 57";
#endif
#ifdef TSCH_TS8010
	//sh_process_command(0, "led stop");

	sh_process_command(0, "led load bcm56450-taishan.hex");
	//sh_process_command(0, "led prog led_code");
	sh_process_command(0, "led auto on");
	sh_process_command(0, "led start");

	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(200) 30");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(201) 28");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(202) 34");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(203) 33");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(204) 32");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(205) 27");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(206) 40");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(207) 39");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(208) 38");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(209) 26");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(210) 37");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(211) 36");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(212) 35");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(213) 25");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(214) 8");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(215) 7");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(216) 6");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(217) 5");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(217) 4");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(217) 3");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(217) 2");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(217) 1");
	
	sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_0_3 REMAP_PORT_3=28,REMAP_PORT_2=29,REMAP_PORT_1=30,REMAP_PORT_0=31");
	sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_4_7 REMAP_PORT_7=27,REMAP_PORT_6=32,REMAP_PORT_5=33,REMAP_PORT_4=34");
	sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_8_11 REMAP_PORT_9=39,REMAP_PORT_8=40,REMAP_PORT_11=35,REMAP_PORT_10=38");
	sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_12_15 REMAP_PORT_15=0x19,REMAP_PORT_14=36,REMAP_PORT_13=37,REMAP_PORT_12=26");
	sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_16_19 REMAP_PORT_19=0x15,REMAP_PORT_18=0x16,REMAP_PORT_17=0x17,REMAP_PORT_16=0x18");
	sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_20_23 REMAP_PORT_23=0x11,REMAP_PORT_22=0x12,REMAP_PORT_21=0x13,REMAP_PORT_20=0x14");
	sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_24_27 REMAP_PORT_27=0xd,REMAP_PORT_26=0xe,REMAP_PORT_25=0xf,REMAP_PORT_24=0x10");
	sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_28_31 REMAP_PORT_31=9,REMAP_PORT_30=0xa,REMAP_PORT_29=0xb,REMAP_PORT_28=0xc");
	sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_32_35 REMAP_PORT_35=5,REMAP_PORT_34=6,REMAP_PORT_33=7,REMAP_PORT_32=8");
	sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_36_39 REMAP_PORT_39=1,REMAP_PORT_38=2,REMAP_PORT_37=3,REMAP_PORT_36=4");
#elif defined(TSCH_TS8008)
	sh_process_command(0, "led load bcm56465-taishan.hex");
	//sh_process_command(0, "led prog led_code");
	sh_process_command(0, "led auto on");
	sh_process_command(0, "led start");
	//XGE 1-2
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(200) 27");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(201) 25");
	//GE 1-4
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(202) 24");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(203) 23");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(204) 22");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(205) 21");
	//PON 1-8
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(206) 8");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(207) 7");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(208) 6");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(209) 5");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(210) 4");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(211) 3");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(212) 2");
	sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(213) 1");
	
	sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_0_3 REMAP_PORT_3=0x19 REMAP_PORT_2=0x1a REMAP_PORT_1=0x1b REMAP_PORT_0=0x1c");
	sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_4_7 REMAP_PORT_7=0x15 REMAP_PORT_6=0x16 REMAP_PORT_5=0x17 REMAP_PORT_4=0x18");
	sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_8_11 REMAP_PORT_9=0x13 REMAP_PORT_8=0x14 REMAP_PORT_11=0x11 REMAP_PORT_10=0x12 ");
	sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_12_15 REMAP_PORT_15=0xd REMAP_PORT_14=0xe REMAP_PORT_13=0xf REMAP_PORT_12=0x10 ");
	sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_16_19 REMAP_PORT_19=0x9 REMAP_PORT_18=0xa REMAP_PORT_17=0xb REMAP_PORT_16=0xc ");
	sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_20_23  REMAP_PORT_23=5 REMAP_PORT_22=6 REMAP_PORT_21=7 REMAP_PORT_20=8");
	sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_24_27 REMAP_PORT_27=1 REMAP_PORT_26=2 REMAP_PORT_25=3 REMAP_PORT_24=4");
#endif
#ifdef PON_4_SUPPORT
    if (!is_4port_b260_olt()) {
        sh_process_command(0, "led load bcm56465-taishan.hex");
        //sh_process_command(0, "led prog led_code");
        sh_process_command(0, "led auto on");
        sh_process_command(0, "led start");
        //XGE 1-2
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(200) 27");
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(201) 25");
        //GE 1-4
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(202) 24");
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(203) 23");
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(204) 22");
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(205) 21");
        //PON 1-8
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(206) 8");
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(207) 7");
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(208) 6");
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(209) 5");
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(210) 4");
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(211) 3");
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(212) 2");
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(213) 1");

        sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_0_3 REMAP_PORT_3=0x19 REMAP_PORT_2=0x1a REMAP_PORT_1=0x1b REMAP_PORT_0=0x1c");
        sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_4_7 REMAP_PORT_7=0x15 REMAP_PORT_6=0x16 REMAP_PORT_5=0x17 REMAP_PORT_4=0x18");
        sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_8_11 REMAP_PORT_9=0x13 REMAP_PORT_8=0x14 REMAP_PORT_11=0x11 REMAP_PORT_10=0x12 ");
        sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_12_15 REMAP_PORT_15=0xd REMAP_PORT_14=0xe REMAP_PORT_13=0xf REMAP_PORT_12=0x10 ");
        sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_16_19 REMAP_PORT_19=0x9 REMAP_PORT_18=0xa REMAP_PORT_17=0xb REMAP_PORT_16=0xc ");
        sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_20_23  REMAP_PORT_23=5 REMAP_PORT_22=6 REMAP_PORT_21=7 REMAP_PORT_20=8");
        sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_24_27 REMAP_PORT_27=1 REMAP_PORT_26=2 REMAP_PORT_25=3 REMAP_PORT_24=4");
    } else {
        sh_process_command(0, "led load bcm56465-taishan.hex");
        //sh_process_command(0, "led prog led_code");
        sh_process_command(0, "led auto on");
        sh_process_command(0, "led start");

        //XGE 1-2
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(204) 27");
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(205) 25");
        //GE 1-4
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(206) 24");
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(207) 23");
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(208) 22");
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(209) 21");

        //PON 1-4
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(210) 8");
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(211) 7");
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(212) 4");
        sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(213) 3");
        /*
           sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(210) 4");
           sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(211) 3");
           sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(212) 2");
           sh_process_command(0, "s CMIC_LEDUP0_DATA_RAM(213) 1");
           */
        sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_0_3 REMAP_PORT_3=0x19 REMAP_PORT_2=0x1a REMAP_PORT_1=0x1b REMAP_PORT_0=0x1c");
        sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_4_7 REMAP_PORT_7=0x15 REMAP_PORT_6=0x16 REMAP_PORT_5=0x17 REMAP_PORT_4=0x18");
        sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_8_11 REMAP_PORT_9=0x13 REMAP_PORT_8=0x14 REMAP_PORT_11=0x11 REMAP_PORT_10=0x12 ");
        sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_12_15 REMAP_PORT_15=0xd REMAP_PORT_14=0xe REMAP_PORT_13=0xf REMAP_PORT_12=0x10 ");
        sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_16_19 REMAP_PORT_19=0x9 REMAP_PORT_18=0xa REMAP_PORT_17=0xb REMAP_PORT_16=0xc ");
        sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_20_23  REMAP_PORT_23=5 REMAP_PORT_22=6 REMAP_PORT_21=7 REMAP_PORT_20=8");
        sh_process_command(0, "m CMIC_LEDUP0_PORT_ORDER_REMAP_24_27 REMAP_PORT_27=1 REMAP_PORT_26=2 REMAP_PORT_25=3 REMAP_PORT_24=4");
    }
#endif
}

//#define SW_PROTOCOL_DEBUG

void sw_dump_packet(bcm_pkt_t *pkt)
{
    int i, j=0;
    u8_t *pkt_data = (u8_t *)pkt->_pkt_data.data; 

    //#ifdef SW_PROTOCOL_DEBUG
    //Modefine by sammy@2018/7/5
    //for(i=0; i<pkt->pkt_data->len; i++){
    for(i=0; i<BCM_PKT_IEEE_LEN(pkt); i++){    
        j++;
        printf("%02x ", *pkt_data);
        pkt_data++;
        
        if(j>=16){
            printf("\r\n");
            j=0;
        }
    }
	printf("\r\n");
    //#endif
}

int igmp_common_queue_receive(unsigned char *igmp_data, unsigned int *igmp_size, igmp_data_info_entry *igmp_info)
{
    sw_packet_msg *msg = NULL;
    int real_len;

    int i,j,rv; //Add by sammy@2018/7/3
    
    if(!igmp_info || !igmp_data || !igmp_size){
        return -1;
    }
    rv = msg_q_rcv(sw_get_igmp_mld_queue_id(), &msg, 0, &real_len);
    if(rv || NULL == msg){
        *igmp_size = 0;
        return *igmp_size;
    }
    //Add by sammy@2018/7/3
#ifdef SW_PROTOCOL_DEBUG  
    print_debug("sw_get_igmp_mld_queue_id = %d, real_len=%d",  sw_get_igmp_mld_queue_id(), real_len);
    print_debug("msg.type = %d, msg.port = %d, msg.trunk = %d, msg.vlan_id = %d, msg.inner_vlan_id = %d, msg.len = %d, msg.no_vlan_tag = %d ",
                    msg->type, msg->port, msg->trunk, msg->vlan_id, msg->inner_vlan_id, msg->len, msg->no_vlan_tag);

#endif
        
#if 1
    if(SW_PKT_PROTOCOL_TYPE_IGMP ==  msg->type){
        memcpy(igmp_data, msg->msg, msg->len);
        *igmp_size = msg->len;
        
        igmp_info->outer_vlan = msg->vlan_id;
        igmp_info->inner_vlan = msg->inner_vlan_id;
        igmp_info->phy_port = msg->port;
        igmp_info->trunk = msg->trunk;  
        
        //Add by sammy@2018/7/4 for free msg mem
        pfree(msg);
        msg = NULL;  
        
        return *igmp_size;
    }else{
        pfree(msg);
        msg = NULL;  
        *igmp_size = 0;
        return *igmp_size;    
    }
#endif
}

/*Add by vincent @20190807
recv mld packets
*/
int mld_common_queue_receive(unsigned char *mld_data, unsigned int *mld_size, mld_data_info_entry *mld_info)
{
    sw_packet_msg *msg = NULL;
    int real_len;

    int i,j,rv; 
    
    if(!mld_info || !mld_data || !mld_size){
        return -1;
    }
    rv = msg_q_rcv(sw_get_mld_queue_id(), &msg, 0, &real_len);
    if(rv || NULL == msg){
        *mld_size = 0;
        return *mld_size;
    }

	
#ifdef SW_PROTOCOL_DEBUG  
    //print_debug("sw_get_mld_queue_id = %d, real_len=%d",  sw_get_mld_queue_id(), real_len);
    print_debug("msg.type = %d, msg.port = %d, msg.trunk = %d, msg.vlan_id = %d, msg.inner_vlan_id = %d, msg.len = %d, msg.no_vlan_tag = %d ",
                    msg->type, msg->port, msg->trunk, msg->vlan_id, msg->inner_vlan_id, msg->len, msg->no_vlan_tag);
#endif

        
    if(SW_PKT_PROTOCOL_TYPE_MLD ==  msg->type){
        memcpy(mld_data, msg->msg, msg->len);
        *mld_size = msg->len;
        
        mld_info->outer_vlan = msg->vlan_id;
        mld_info->inner_vlan = msg->inner_vlan_id;
        mld_info->phy_port = msg->port;
        mld_info->trunk = msg->trunk;
        
        pfree(msg);
        msg = NULL;  
        
        return *mld_size;
    }else{
        pfree(msg);
        msg = NULL;  
        *mld_size = 0;
        return *mld_size;    
    }
	
}

 /* Add by Anthony@20191021 for DHCPv6 */
int DHCPv6_common_queue_receive(unsigned char *dhcpv6_data, unsigned int *dhcpv6_size, ts_dhcpv6_relay_client_entry *relay_entry)
{
    sw_packet_msg *msg = NULL;
    int real_len;

    int i,j,rv; 
    
    if(!relay_entry || !dhcpv6_data || !dhcpv6_size){
        return -1;
    }
    rv = msg_q_rcv(sw_get_DHCPv6_queue_id(), &msg, 0, &real_len);
    if(rv || NULL == msg){
        *dhcpv6_size = 0;
        return *dhcpv6_size;
    }

	
#ifdef SW_PROTOCOL_DEBUG  
    //print_debug("sw_get_mld_queue_id = %d, real_len=%d",  sw_get_mld_queue_id(), real_len);
    print_debug("msg.type = %d, msg.port = %d, msg.trunk = %d, msg.vlan_id = %d, msg.inner_vlan_id = %d, msg.len = %d, msg.no_vlan_tag = %d ",
                    msg->type, msg->port, msg->trunk, msg->vlan_id, msg->inner_vlan_id, msg->len, msg->no_vlan_tag);
#endif

        
    if(SW_PKT_PROTOCOL_TYPE_DHCPv6 ==  msg->type){
		
        memcpy(dhcpv6_data, msg->msg, msg->len);
        *dhcpv6_size = msg->len;

		if((msg->msg[12]<<8 | msg->msg[13]) != 0x9200){
			goto EXIT;
		}
        
        relay_entry->inner_vlan = msg->msg[14]<<8 | msg->msg[15];
        relay_entry->inner_vlan &= 0x0fff; /*added by Vincent*/
        relay_entry->vlan_id = (msg->msg[18]<<8 | msg->msg[19]);
        relay_entry->vlan_id &= 0x0fff; /*added by Vincent*/
        relay_entry->port_id = msg->port;
		//print_debug("inner_vlan=%hu,vlan=%x,port=%hu", relay_entry->inner_vlan, relay_entry->vlan_id, relay_entry->port_id);
        
        pfree(msg);
        msg = NULL;  
        
        return *dhcpv6_size;
    }

EXIT:
    pfree(msg);
    msg = NULL;  
    *dhcpv6_size = 0;
    return *dhcpv6_size;    
    
	
}

/* Add by Anthony@20191116 for DHCPv4 */
int DHCPv4_common_queue_receive(unsigned char *dhcpv4_data, unsigned int *dhcpv4_size, ts_dhcpv4_relay_client_entry *relay_entry)
{
    sw_packet_msg *msg = NULL;
    int real_len;

    int i,j,rv; 
    
    if(!relay_entry || !dhcpv4_data || !dhcpv4_size){
        return -1;
    }
    rv = msg_q_rcv(sw_get_DHCPv4_queue_id(), &msg, 0, &real_len);
    if(rv || NULL == msg){
        *dhcpv4_size = 0;
        return *dhcpv4_size;
    }

	
#ifdef SW_PROTOCOL_DEBUG  
    //print_debug("sw_get_mld_queue_id = %d, real_len=%d",  sw_get_mld_queue_id(), real_len);
    print_debug("msg.type = %d, msg.port = %d, msg.trunk = %d, msg.vlan_id = %d, msg.inner_vlan_id = %d, msg.len = %d, msg.no_vlan_tag = %d ",
                    msg->type, msg->port, msg->trunk, msg->vlan_id, msg->inner_vlan_id, msg->len, msg->no_vlan_tag);
#endif

        
    if(SW_PKT_PROTOCOL_TYPE_DHCPv4_UP ==  msg->type){
		//print_debug("Received upstream DHCPv4 packet from ONU");
		
        memcpy(dhcpv4_data, msg->msg, msg->len);
        *dhcpv4_size = msg->len;

		if((msg->msg[12]<<8 | msg->msg[13]) != 0x9200){
			goto EXIT;
		}

        relay_entry->gem_id = msg->msg[14]<<8 | msg->msg[15];
        relay_entry->gem_id &= 0x0fff; /*added by Vincent*/
        relay_entry->inner_vlan = msg->msg[14]<<8 | msg->msg[15];
        relay_entry->inner_vlan &= 0x0fff; /*added by Vincent*/
        relay_entry->vlan_id = (msg->msg[18]<<8 | msg->msg[19]);
        relay_entry->vlan_id &= 0x0fff; /*added by Vincent*/
        relay_entry->port_id = msg->port;
        relay_entry->pon_id = msg->pon_id;
        relay_entry->onu_id = msg->onu_id;
        relay_entry->gem_idx = msg->gem_idx;
        memcpy(relay_entry->sn, msg->sn, 13);
        print_debug("sn=[%s][%s]", msg->sn, relay_entry->sn);
		//print_debug("inner_vlan=%hu,vlan=%x,port=%hu", relay_entry->inner_vlan, relay_entry->vlan_id, relay_entry->port_id);
        
        pfree(msg);
        msg = NULL;  
        
        return *dhcpv4_size;
    }
    else if(SW_PKT_PROTOCOL_TYPE_DHCPv4_DOWN ==  msg->type){
		//print_debug("Received upstream DHCPv4 packet from server");
		
        memcpy(dhcpv4_data, msg->msg, msg->len);
        *dhcpv4_size = msg->len;

		if((msg->msg[12]<<8 | msg->msg[13]) != 0x8100){
			goto EXIT;
		}
        
		relay_entry->vlan_id = (msg->msg[14]<<8 | msg->msg[15]);
        relay_entry->vlan_id &= 0x0fff; /*added by Vincent*/
        relay_entry->port_id = msg->port;
		//print_debug("inner_vlan=%hu,vlan=%x,port=%hu", relay_entry->inner_vlan, relay_entry->vlan_id, relay_entry->port_id);
        
        pfree(msg);
        msg = NULL;  
        
        return *dhcpv4_size;
	}

EXIT:
    pfree(msg);
    msg = NULL;  
    *dhcpv4_size = 0;
    return *dhcpv4_size;    
    
	
}


int  ts_checkPkt(bcm_pkt_t *pkt)
{
	u8_t *pkt_data = (u8_t *)pkt->_pkt_data.data; 
	int offset_len = 0;
	ts_DhcpPacketHandle dhcpPKT;
	unsigned short  ether_type, uSport,uDport;
	unsigned int 	dhcpCookie;
	unsigned char   pkt_pro;
	int rc = TS_DHCP_PKT_OK;

	
	memset(&dhcpPKT,0,sizeof(ts_DhcpPacketHandle));
	
	/*DMAC+SMAC*/
	offset_len = offset_len + sizeof(ts_dhcpPktSrcDstMac);
	
	if( pkt_data[offset_len] == 0x92 && pkt_data[offset_len+1] == 0x00)
	{
		/*gemvid*/
		offset_len = offset_len + sizeof(ts_dhcpPktGemIDTpid);
	}else if( pkt_data[12] == 0x81 && pkt_data[13] == 0x00){
		print_debug("print pkt from uplink port");
		sw_dump_packet(pkt);
	}

	if( pkt_data[offset_len+0] == 0x81 && pkt_data[offset_len+1] == 0x00)
	{
		//svid
		offset_len = offset_len + sizeof(ts_dhcpPktTagSVid);
		if( pkt_data[0+offset_len] == 0x81 && pkt_data[1+offset_len] == 0x00 )
		{
			offset_len = offset_len + sizeof(ts_dhcpPktTagCVid);
		}
	}

	/*ts_dhcpPktETypeNetPro*/
	//dhcpPKT.etherType = (unsigned short *)(pkt_data+offset_len);
	ether_type 	= ((pkt_data[offset_len]<<8)&0xff00) | (pkt_data[offset_len+1]&0xff);
	//printf("==>ether_type(0x%x)\r\n",ether_type);
	//pkt_data = pkt_data + sizeof(ts_dhcpPktETypeNetPro);

	switch(ether_type)
	{
		case TS_ETHER_TYPE_IPV4:
			dhcpPKT.etype = (ts_dhcpPktETypeNetPro *)(pkt_data+offset_len);
			pkt_pro = dhcpPKT.etype->eth_protocolId;  //TS_ETHER_UDP_PROTOCOL
			offset_len = offset_len + sizeof(ts_dhcpPktETypeNetPro);

			//printf("==>pkt_pro(%d)\r\n",pkt_pro);
			dhcpPKT.UproData = (ts_dhcpPktUserDataPro *)(pkt_data+offset_len);
			uSport = ntohs(dhcpPKT.UproData->uSport);
			uDport = ntohs(dhcpPKT.UproData->uDport);
			
			//printf("==>pkt_Lport(s:%04x,d:%04x)\r\n",uSport,uDport);
			
			offset_len = offset_len + sizeof(ts_dhcpPktUserDataPro);

			//ts_DhcpbootstrapProtocol
			dhcpPKT.bootp = (ts_DhcpbootstrapProtocol *)(pkt_data+offset_len);
			dhcpCookie = ntohl(dhcpPKT.bootp->cookieID);
			print_debug("[%s(%d)]cookieID(%08x)\r\n",__func__,__LINE__,dhcpCookie);
			sw_dump_packet(pkt);
			if( pkt_pro == TS_ETHER_UDP_PROTOCOL && 
				(uSport == 0x0043 || uSport == 0x0044) &&
				(uDport==0x0043 || uDport==0x0044) )
			{
			/**
				rc = ts_DhcpV4PktformSwitchRx(pkt);
				if( rc != TS_DHCP_PKT_OK )
				{
					print_debug("[%s(%d)]Warning: return(%d)",__func__,__LINE__,rc);
					return rc;
				}
			**/
			}
			break;
		case TS_ETHER_TYPE_IPV6:

			return TS_DHCP_PKT_OK;
			break;
		default:
			return TS_DHCP_PKT_OK;
	}
	//ts_dhcpPktUserDataPro
	

	
	return TS_DHCP_PKT_OK;
}

#if 0   //masked by mandy @20190611
u8_t *ospf_data = "01005e000005000c2948572b080045c00044baba000001592a8fc0a832aae000000502010030c0a832aa0000000022a100000000000000000000ffffff00000a020100000028c0a832aa00000000c0a832ab";

pthread_t sw_ospf_tid = 0;
u8_t g_ospf_msgtype = 0;


int sw_ospf_pkttostr(u8_t *send, u8_t *recv)
{
	u8_t len_pkt = 0;

	u8_t buf[OSPF_PKT_LEN] = {0};
	
	struct ip *iph = (struct ip *)(recv + 18);

	u8_t len_mach = 14;
	u8_t len_ip = ntohs(iph->ip_len);

	
	bzero(buf, OSPF_PKT_LEN);	
	/*delete VLAN 1*/	
	u8_t *ptr_buf = (u8_t *)buf;	
	u8_t *ptr_recv = (u8_t *)recv;
	
	memcpy(ptr_buf, ptr_recv, 12);

	memcpy((ptr_buf+12), (ptr_recv+16), 2);
	memcpy((buf+14), (recv+18), len_ip);

	
	len_pkt = len_mach + len_ip;

	u8_t str[3] = {0};
	int i = 0;

	bzero(send, OSPF_PKT_LEN);
	for(i = 0; i < len_pkt; i++){
		bzero(str, sizeof(str));
		sprintf(str, "%02x", buf[i]);
		strncat(send, str, strlen(str));
	}

	u8_t lensend = strlen(send);

	send[lensend] = '\0';

	
	PRINT_LOG(PRINT_VAL, "len_ip=%d lensend=%d", len_ip, lensend);

	return lensend;
}


//void sw_ospf_pkt_hello_send(u8_t *recv, bcm_port_t port)
int sw_ospf_pkt_send(u8_t *recv)
{
	int rv = RT_OK;
	/*send packet to GExxx
	**tx 1 TXUnit=0 Untagged=yes PortBitMap=ge10
	**DATA="01005e000005ec79f2ffeef0
	**080045
	**c00044baba000001592a8f
	**c0a832aae000000502010030
	**c0a832aa0000000022a100000000000000000000
	**ffffff00000a020100000028c0a832aa00000000c0a832ab"  Length=64
	**EC:79:F2:FF:EE:F0 ec79f2ffeef0
	**192.168.50.170 c0a80075
	*/

	//u8_t *pkt_ptr = pkt + 62;
	//struct ospf_hello *pkt_hello = (struct ospf_hello *)pkt_ptr;

	

	char pkt_cmd[512]={0};	
	char send[OSPF_PKT_LEN]={0};

	
	rv = sw_ospf_pkttostr(send, recv);
	if(rv < 64) return rv;
	
	//bzero(send, OSPF_PKT_LEN);
	//sprintf(send, "%s", "01005e000005000c295ec591080045c00040000000000159e54dc0a832aae00000050201002cc0a832aa0000000015f900000000000000000000ffffff00000a020100000028c0a832aa00000000");
	
	bzero(pkt_cmd, 512);
	sprintf(pkt_cmd, 
		"tx 1 TXUnit=0 Untagged=yes PortBitMap=%s DATA=%s Length=%d", 
		"ge12", send, 64);

	PRINT_LOG(PRINT_VAL, "strlen(pkt_cmd)=%d", strlen(pkt_cmd));
	PRINT_LOG(PRINT_VAL, "pkt_cmd=%s", pkt_cmd);

	/**/
	rv = sh_process_command(0, pkt_cmd);
	if(RT_OK != rv){
		print_err("[%d]", rv);
	}


	return rv;
}

int sw_tcp_socket_server(bcm_pkt_t *pkt)
{
	int rv = 0;
	uint8_t sendbuf[OSPF_PKT_LEN] = {0};
	uint8_t recvbuf[OSPF_PKT_LEN] = {0};


	/*pkt->vlan 1*/	
	/*pkt->src_port 27*/


	/*一直接收客户端socket的send操作
	//if(recv(g_sw_client_sockfd, recvbuf, MAX_NUM, 0) == -1)
	if(recv(g_sw_client_sockfd, recvbuf, sizeof(recvbuf), 0) == -1)
		printf("read error.\n");
	else
		//printf("receiv from client Protocol:0x%x\n", sendbuf[27]);
	*/


	/*recvbuf 长度小于0 表示client 没有发包
	if(strlen(recvbuf) <= 0)
		return 0;
	*/

	/*send pkt from cpu to GExxx
	sw_ospf_pkt_hello_send(recvbuf);
	*/

	bzero(&sendbuf, sizeof(sendbuf));
	//bzero(&recvbuf, sizeof(recvbuf));
	//sprintf(sendbuf, "%s", "sw ospf hello");
	memcpy(sendbuf, BCM_PKT_IEEE(pkt), MIN(BCM_PKT_IEEE_LEN(pkt), sizeof(sendbuf)));

	/* 向客户端发送套接字		*/
	if(send(g_sw_client_sockfd, sendbuf , sizeof(sendbuf), MSG_NOSIGNAL) == -1)
		printf("Send error!\n");
	else
		//printf("Send to client Protocol:0x%x\n", sendbuf[27]);



	return 0 ;

}

u8_t g_pkt_tmp[OSPF_PKT_LEN]={0};


#include <sys/time.h> 
#include <unistd.h> 

#define FD_ZEROS(p)      memset((p), '\0', sizeof(*(p)))

void cleanBuff(int sock_conn)
{
	// 设置select立即返回
	//timeval_t time_out;
	timeval_t time_out;
	time_out.tv_sec = 0;
	time_out.tv_usec = 0;

	// 设置select对sock_conn的读取感兴趣
	fd_set read_fds;
	FD_ZEROS(&read_fds);
	FD_SET(sock_conn, &read_fds);

	int res = -1;
	char recv_data[2];
	memset(recv_data, 0, sizeof(recv_data));
	while(TRUE){
	  res = select(FD_SETSIZE, &read_fds, NULL, NULL, &time_out);
	  if (res == 0) break;  //数据读取完毕，缓存区清空成功
	  recv(sock_conn, recv_data, 1, 0);  //触发数据读取
	}
}

int sw_ospf_pkt_check(u8_t *pkt_data)
{
	int rv = 0;

	/*check Protocol*/
	if(g_pkt_tmp[27] != 0x59){
		memcpy(g_pkt_tmp, pkt_data, OSPF_PKT_LEN);
		rv = 1;
	}

	/*check Message Type*/
	if(g_pkt_tmp[39] != pkt_data[39]){
		memcpy(g_pkt_tmp, pkt_data, OSPF_PKT_LEN);
		rv = 1;
	}

	switch(g_pkt_tmp[39])
	{
		case 1://OSPF_MSG_HELLO:
				/*Active Neighbor*/
				/*check Active Neighbor if the same*/
				if(pkt_data[82] == 0xc0 
					&& pkt_data[83] == 0xa8
					&& pkt_data[84] == 0x32){

					if(g_pkt_tmp[82] != 0xc0 
						&& g_pkt_tmp[83] != 0xa8
						&& g_pkt_tmp[84] != 0x32){
						memcpy(g_pkt_tmp, pkt_data, OSPF_PKT_LEN);
						rv = 1;
					}
					
				}

				
				if(pkt_data[82] != 0xc0 
					&& pkt_data[83] != 0xa8
					&& pkt_data[84] != 0x32){
				
					if(g_pkt_tmp[82] == 0xc0 
						&& g_pkt_tmp[83] == 0xa8
						&& g_pkt_tmp[84] == 0x32){
						memcpy(g_pkt_tmp, pkt_data, OSPF_PKT_LEN);
						rv = 1;
					}
					
				}
				break;
			
			case 2://OSPF_MSG_DB_DESC:
				/*DB Description*/
				if(g_pkt_tmp[65] != pkt_data[65]){
					memcpy(g_pkt_tmp, pkt_data, OSPF_PKT_LEN);
					rv = 1;
				}
				
				break;

		default:
			//memcpy(g_pkt_tmp, pkt_data, OSPF_PKT_LEN);
			//rv = 1;
			break;


	}

	return rv;

}




int sw_tcp_socket_server_accept_test(u8_t *pkt_data)
{
	
	int rv = RT_OK;
	u8_t recvBuf[OSPF_PKT_LEN]={0};
	u8_t sendBuf[OSPF_PKT_LEN]={0};
	struct sockaddr clientAddr;
	int size = sizeof(clientAddr);
	
	u8_t msec = 1000;
	u8_t interval = 0;
	
			
	while(1)
	{
		time_wait(msec);
		/*新tcp客户端连接*/
		int clientSock = accept(g_ospfs_socketfd, &clientAddr, &size);
		printf("***SYS*** New client touched.[%d][%d]\n", clientSock, size);
		g_sw_client_sockfd = clientSock;
		if(g_sw_client_sockfd <= 0)
			continue;
		while(1)
		{

			#if 0
			/*一直接收客户端socket的send操作*/
			memset(recvBuf, 0, sizeof(recvBuf));
			if(recv(clientSock, recvBuf, OSPF_PKT_LEN, 0) == -1){
				PRINT_LOG(PRINT_VAL, "server read error!\n");
			}
			PRINT_LOG(PRINT_VAL, "recvBuf[27]=0x%x!\n", recvBuf[27]);


			/* 向客户端发送套接字*/
			//memcpy(sendBuf, pkt->_pkt_data.data, pkt->_pkt_data.len);
			time_wait(msec);

			rv = sw_ospf_pkt_check(pkt_data);
			if(!rv){
				PRINT_LOG(PRINT_VAL, "It is the same\n");
				continue;
			}
			
			
			memcpy(sendBuf, pkt_data, OSPF_PKT_LEN);
			if(sendBuf[27] == 0x59){
				if(send(clientSock, sendBuf, OSPF_PKT_LEN, MSG_NOSIGNAL) == -1){
					PRINT_LOG(PRINT_VAL, "server Send error!\n");
				}
			}

			time_wait(msec);


			continue;
			#endif


			time_wait(msec);
			sleep(1);
			interval++;
			
			/*一直接收客户端socket的send操作*/
			memset(recvBuf, 0, sizeof(recvBuf));
			if(recv(clientSock, recvBuf, OSPF_PKT_LEN, 0) == -1){
				PRINT_LOG(PRINT_VAL, "server read error!\n");
			}

			
			/*send pkt to sw GExxx*/
			if(recvBuf[27] == 0x59){
				rv = sw_ospf_pkt_send(recvBuf);	
			}
			

			/* 向客户端发送套接字*/
			//memcpy(sendBuf, pkt->_pkt_data.data, pkt->_pkt_data.len);
			/*send packet hello per 10s*/

			if(pkt_data[27] == 0x59 && pkt_data[39] == 0x1){
				if(interval > 8)
					continue;
				else
					interval = 0;
			}

			memcpy(sendBuf, pkt_data, OSPF_PKT_LEN);
			if(sendBuf[27] == 0x59){
				if(send(clientSock, sendBuf, OSPF_PKT_LEN, MSG_NOSIGNAL) == -1){
					PRINT_LOG(PRINT_VAL, "server Send error!\n");
				}
			}

		}


	}


	return 0;
}

int sw_tcp_socket_server_accept()
{
	int rv = RT_OK;
	char recvBuf[MAX_NUM]={0};
	char sendBuf[MAX_NUM]="sw hello client";
	struct sockaddr clientAddr;
	int size = sizeof(clientAddr);

	memset(recvBuf, 0, sizeof(recvBuf));
	memset(sendBuf, 0, sizeof(sendBuf));
	
	char pkt_osfp_cmd[2048]={0};
	unsigned int msec = 10000;/*ospf hello interval 10s*/
	
	while(1)
	{
		/*新tcp客户端连接*/
		int clientSock = accept(g_ospfs_socketfd, &clientAddr, &size);
		printf("***SYS*** 	 New client touched.[%d]\n", clientSock);
		g_sw_client_sockfd = clientSock;
		while(1)
		{
			time_wait(msec);
			
			/*一直接收客户端socket的send操作*/
			if(recv(clientSock, recvBuf, sizeof(recvBuf), 0) == -1)
				printf("read error.\n");
			
			/*send pkt from cpu to GExxx*/
			//sw_ospf_pkt_hello_send(recvBuf);






			//sw_tcp_socket_server();
			/* 向客户端发送套接字	*/
			if(send(clientSock, sendBuf , sizeof(sendBuf), MSG_NOSIGNAL) == -1)
				printf("Send error!\n");
			else
				printf("Send to client:%s\n", sendBuf);


			//sw_ospf_pkt_hello_send();
			
		}


	}

	
	return 0;
}


int sw_tcp_socket_server_init()
{

	// 如果发生错误，函数返回值为-1。 否则，函数会返回一个代表新分配的描述符的整数
	//int sw_tcp_sockfd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	int sw_tcp_sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if(sw_tcp_sockfd < 0)
	{
		printf("socket creation failed\n");
		exit(-1);
	}
	printf("socket create successfully [%d].\n", sw_tcp_sockfd);
	/*no block if there is no packet*/
	timeval_t tv = {1, 0};
	int len = 0;
	/**/
	len = setsockopt(sw_tcp_sockfd, SOL_SOCKET, SO_RCVTIMEO, (char*)&tv, sizeof(timeval_t));
	if(len)
	{
		print_err("[%d]", len);
		close(sw_tcp_sockfd);
	}

#if 0

	len = setsockopt(sw_tcp_sockfd, SOL_SOCKET, SO_SNDTIMEO, (char*)&tv, sizeof(timeval_t));
	if(len)
	{
		printf("setsockopt.[%d] \r\n", len);
		close(sw_tcp_sockfd);
	}



	int nRecvBuf = OSPF_PKT_LEN;
	
	len = setsockopt(sw_tcp_sockfd,SOL_SOCKET,SO_RCVBUF,(char *)&nRecvBuf,sizeof(int));
	//len = setsockopt(sw_tcp_sockfd,SOL_SOCKET,SO_SNDBUF,(char *)&nRecvBuf,sizeof(int));
#endif

	struct sockaddr_in serverAddr;
	memset(&serverAddr,0,sizeof(serverAddr));
	serverAddr.sin_family=AF_INET;
	serverAddr.sin_port = htons((u_short)SRVPORT);
	serverAddr.sin_addr.s_addr = inet_addr(SRVIP);

	// bind() 将一个socket绑定到指定的IP和端口上，socket只接受绑定IP和端口的数据
	if(bind(sw_tcp_sockfd, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) == -1)
	{
		printf("Bind error.IP[%s], Port[%d]\n", SRVIP, serverAddr.sin_port);
		exit(-1);
	}
	
	// 当socket和一个地址绑定之后，listen()函数会开始监听可能的连接请求
	if(listen(sw_tcp_sockfd, 10)==-1)
	{
		printf("Listen error!\n");
	}
	printf("Listening on port[%d]\n", ntohs(serverAddr.sin_port));



	//close(clientSock);

	//关闭监听socket
	//close(sw_tcp_sockfd);
	g_ospfs_socketfd = sw_tcp_sockfd;
	return 0;
}


int sw_ospf_socket_server_init()
{
	/*socket create*/
	int ospf_sockfd = 0;
	int retval = 0;
	struct sockaddr_in addr;
	int len = 0, ret = 0;

	ospf_sockfd = socket(AF_INET, SOCK_DGRAM, 0);//IPPROTO_UDP);
  assert(ospf_sockfd >= 0);
	PRINT_LOG(PRINT_VAL, "ospf_sockfd=%d ", ospf_sockfd)

	/*no block if there is no packet*/
	timeval_t tv = {2, 0};
	len = setsockopt(ospf_sockfd, SOL_SOCKET, SO_RCVTIMEO, (char*)&tv, sizeof(timeval_t));
	if(len)
	{
		print_err("[%d]", len);
		close(ospf_sockfd);
	}
	
	g_ospfs_socketfd = ospf_sockfd;
	PRINT_LOG(PRINT_VAL, "g_ospfs_socketfd:%d", g_ospfs_socketfd);

	/* 填写sockaddr_in 结构 */
	bzero(&addr, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(UDP_TEST_PORT);
	addr.sin_addr.s_addr = htonl(INADDR_ANY);// 接收任意IP发来的数据
	
	/* 绑定socket */
	ret = bind(g_ospfs_socketfd, (struct sockaddr *)&addr, sizeof(addr));
	PRINT_LOG(PRINT_VAL, "bind ret=%d", ret);
	assert(ret == 0);

	return RT_OK;
}


int sw_ospf_socket_client_init()
{
	/*socket create*/
	int ospf_sockfd = 0;
	int retval = 0;
	struct sockaddr_in addr;
	int len = 0, ret = 0;

	ospf_sockfd = socket(AF_INET, SOCK_DGRAM, 0);//IPPROTO_UDP);
  assert(ospf_sockfd >= 0);
  
	PRINT_LOG(PRINT_VAL, "ospf_sockfd=%d ", ospf_sockfd)
	/* 填写sockaddr_in 结构 */
	bzero(&addr, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(UDP_TEST_PORT);
	addr.sin_addr.s_addr = inet_addr(UDP_SERVER_IP);

	/*no block if there is no packet*/
	timeval_t tv = {2, 0};
	len = setsockopt(ospf_sockfd, SOL_SOCKET, SO_RCVTIMEO, (char*)&tv, sizeof(timeval_t));
	if(len)
	{
		print_err("[%d]", len);
		close(ospf_sockfd);
	}
	
	g_ospfs_socketfd = ospf_sockfd;
	PRINT_LOG(PRINT_VAL, "g_ospfs_socketfd:%d", g_ospfs_socketfd);

	return RT_OK;
}

void *ospf_thread_socket_server()
{
	
	int ret = 0;
	int ospf_server_sockfd = 0;
	int len = 0;
	uint8_t sendbuf[2048] = {0};
	uint8_t recvbuf[2048] = {0};

	struct sockaddr_in addr;
	int addr_len = sizeof(struct sockaddr_in);
		
	ospf_server_sockfd = socket(AF_INET, SOCK_DGRAM, 0);//IPPROTO_UDP)	
	PRINT_LOG(PRINT_VAL, "ospf_server_sockfd=%d", ospf_server_sockfd);
  //assert(ospf_sock_server >= 0);

	/*no block if there is no packet*/
	timeval_t tv = {2, 0};
	len = setsockopt(ospf_server_sockfd, SOL_SOCKET, SO_RCVTIMEO, (char*)&tv, sizeof(timeval_t));
	if(len)
	{
		print_err("[%d]", len);
		close(ospf_server_sockfd);
	}
	
	/* 填写sockaddr_in 结构 */
	bzero(&addr, sizeof(addr));
	addr.sin_family = AF_INET;	
	addr.sin_port = htons(UDP_TEST_PORT);
	addr.sin_addr.s_addr = htonl(INADDR_ANY) ;// 接收任意IP发来的数据
	
	/* 绑定socket */
	ret = bind(ospf_server_sockfd, (struct sockaddr *)&addr, addr_len);
	PRINT_LOG(PRINT_VAL, "bind ret=%d", ret);
	assert(ret == 0);

	while(1)
	{
		sleep(2);
		bzero(recvbuf, sizeof(recvbuf));
		bzero(sendbuf, sizeof(sendbuf));
		len = recvfrom(ospf_server_sockfd, recvbuf, sizeof(recvbuf), 0, (struct sockaddr *)&addr, (socklen_t *)&addr_len);

		/* 显示client端的网络地址和收到的字符串消息 */
		//printf("Received a string from client %s, string is: %s\n", inet_ntoa(addr.sin_addr), (socklen_t *)recvbuf);
		PRINT_LOG(PRINT_VAL, "server recvfrom len=%d recvbuf[27]:%d", len, recvbuf[27]);

		/* 将收到的字符串消息返回给client端 */
		//sprintf(sendbuf, "%s", "test");
		len = sendto(ospf_server_sockfd, sendbuf, 2048, 0, (struct sockaddr *)&addr, addr_len);
		PRINT_LOG(PRINT_VAL, "server sendto sendbuf:%s", sendbuf);
		//printf("sendto a string from client %s, string is: %s\n", inet_ntoa(addr.sin_addr), recvbuf);

	}



	//pthread_detach(pthread_self());  //注释这句代码join success
	//printf("%s\n", (char*)_val);
	
	close(ospf_server_sockfd);

	return NULL;
}



/*thread func, msgrecv*/
void *ospf_thread_msgq_recv()
{
	//bcm_pkt_t *pkt = NULL;
	u8_t *pkt_data = NULL;
	sw_packet_msg *msg = NULL;
	int real_len;
	uint8 ospf_data[1024] = {0};
	int rv = 0;
	
	while(TRUE){
			sleep(1);
			//rv = msgrcv(sw_get_ospf_queue_id(), &msg, &real_len, 0, MSG_NOERROR|IPC_NOWAIT);
			rv = msg_q_rcv(sw_get_ospf_queue_id(), &msg, sizeof(sw_packet_msg *), &real_len);
			if(rv || NULL == msg){
				PRINT_LOG(PRINT_VAL, "rv=%d msg is NULL", rv);
				continue;
			}
			
			if(SW_PKT_PROTOCOL_TYPE_OSPF == msg->type){
					u8_t *pkt_data_test = (u8_t *)msg->msg;
					PRINT_LOG(PRINT_VAL, "rv=%d type=%d", rv, msg->type);
					PRINT_LOG(PRINT_VAL, "OSPF Protocol=%d", pkt_data_test[27]);
					pfree(msg);
					msg = NULL;
					
					continue;
			}else{
					PRINT_LOG(PRINT_VAL, " ");
					pfree(msg);
					msg = NULL;
					continue;
			}

	}

	return;
}

int sw_ospf_thread_create()
{
	int ret = 0;
	pthread_t ospf_recv_tid;
	
	//ret = pthread_create(&ospf_tid, NULL, ospf_thread_socket_server, NULL);
	//ret = pthread_create(&ospf_recv_tid, NULL, sw_tcp_socket_server_accept, NULL);
	ret = pthread_create(&ospf_recv_tid, NULL, sw_tcp_socket_server_accept_test, NULL);
	if(ret != 0){
		print_err("ret[%d]", ret);
		return -1;
	}

	#if 0 
	if(ret == 0){
		/*thread create success*/
		int ret = pthread_join(ospf_tid, NULL);
		if (ret == 0)
		{
			printf("pthread_join success\n");
			return ret;
		}else{
			printf("pthread_join failed info: %s\n", strerror(ret));
			return ret;
		}
	}else{
		print_err("create pthread failed info:  %s", strerror(tret));
		return tret;
	}
	#endif 

	//ret = pthread_create(&ospf_recv_tid, NULL, ospf_thread_msgq_recv, NULL);



	return 0;
}

bcm_rx_t sw_packet_socket_server(bcm_pkt_t *pkt)
{
	int retval = 0;
	int ospf_sock_client = 0;
	/*ssize_t sendto(int sockfd, const void *buf, size_t len, int flags,
								 const struct sockaddr *dest_addr, socklen_t addrlen);*/

	uint8_t sendbuf[2048] = {0};
	uint8_t recvbuf[2048] = {0};

	struct sockaddr_in addr;
	int addr_len = sizeof(struct sockaddr_in);

	bzero(&addr, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(UDP_TEST_PORT);
	//addr.sin_addr.s_addr = inet_addr(UDP_SERVER_IP);
	addr.sin_addr.s_addr = htonl(INADDR_ANY) ;// 接收任意IP发来的数据

	bzero(&sendbuf, sizeof(sendbuf));
	bzero(&recvbuf, sizeof(recvbuf));
	sprintf(sendbuf, "%s", "sw ospf hello");
	//memcpy(sendbuf, BCM_PKT_IEEE(pkt), MIN(BCM_PKT_IEEE_LEN(pkt), sizeof(sendbuf)));

	retval = sendto(g_ospfs_socketfd, sendbuf, sizeof(sendbuf), 0, (struct sockaddr*)&addr, addr_len);
	//PRINT_LOG(PRINT_VAL, "server sendto retval:%d Protocol:%d", retval, sendbuf[27]);
	//PRINT_LOG(PRINT_VAL, "server sendto hello interval:%d", sendbuf[66]<<8|sendbuf[67]);
	//PRINT_LOG(PRINT_VAL, "server sendto dead interval:%d", sendbuf[70]<<24|sendbuf[71]<<16|sendbuf[71]<<8|sendbuf[73]);
	PRINT_LOG(PRINT_VAL, "switch sendto retval:%d sendbuf=%s", retval, sendbuf);
	
	retval = recvfrom(g_ospfs_socketfd, recvbuf, sizeof(recvbuf), 0, (struct sockaddr *)&addr, &addr_len);
	//printf("Received a string from client %s, string is: %s\n", inet_ntoa(addr.sin_addr), recvbuf);
	PRINT_LOG(PRINT_VAL, "switch recvfrom retval:%d recvbuf=%s", retval, recvbuf);

	//close(g_ospfs_socketfd);

	return retval;

}


bcm_rx_t sw_packet_socket_client(bcm_pkt_t *pkt)
{
	int retval = 0;
	int ospf_sock_client = 0;
	/*ssize_t sendto(int sockfd, const void *buf, size_t len, int flags,
								 const struct sockaddr *dest_addr, socklen_t addrlen);*/

	uint8_t sendbuf[2048] = {0};
	uint8_t recvbuf[2048] = {0};

	struct sockaddr_in addr;
	int addr_len = sizeof(struct sockaddr_in);

	bzero(&addr, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(UDP_TEST_PORT);
	addr.sin_addr.s_addr = inet_addr(UDP_SERVER_IP);

	bzero(&sendbuf, sizeof(sendbuf));
	bzero(&recvbuf, sizeof(recvbuf));
	//sprintf(sendbuf, "%s", "hello");
	memcpy(sendbuf, BCM_PKT_IEEE(pkt), MIN(BCM_PKT_IEEE_LEN(pkt), sizeof(sendbuf)));

	retval = sendto(g_ospfs_socketfd, sendbuf, sizeof(sendbuf), 0, (struct sockaddr*)&addr, addr_len);
	//PRINT_LOG(PRINT_VAL, "client sendto retval:%d Protocol:%d", retval, sendbuf[27]);
	//PRINT_LOG(PRINT_VAL, "client sendto hello interval:%d", sendbuf[66]<<8|sendbuf[67]);
	//PRINT_LOG(PRINT_VAL, "client sendto dead interval:%d", sendbuf[70]<<24|sendbuf[71]<<16|sendbuf[71]<<8|sendbuf[73]);


	retval = recvfrom(g_ospfs_socketfd, recvbuf, sizeof(recvbuf), 0, (struct sockaddr *)&addr, &addr_len);
	//printf("Received a string from client %s, string is: %s\n", inet_ntoa(addr.sin_addr), recvbuf);
	PRINT_LOG(PRINT_VAL, "client recvfrom retval:%d Protocol:%d", retval, recvbuf[27]);
	PRINT_LOG(PRINT_VAL, "client recvfrom retval:%d recvbuf:%s", retval, recvbuf);

	//close(g_ospfc_socketfd);

	return retval;

}

void sw_ospf_pkt_init(void)
{
	//sw_ospf_socket_server_init();
	//sw_ospf_socket_client_init();
	sw_tcp_socket_server_init();

}

void sw_packet_ospf_show(bcm_pkt_t *pkt)
{
	u8_t *pkt_data = (u8_t *)pkt->_pkt_data.data;
	
	printf("[OSPF PKT RX] size:%d\r\n", sizeof(bcm_pkt_t));
	
	/*Ethernet II*/
	printf("srcport:%d \r\n", pkt->src_port);
	
	/*Destnation MAC 48bit*/
	printf("dstmac:%02x:%02x:%02x:%02x:%02x:%02x \r\n"
		, pkt_data[0],pkt_data[1],pkt_data[2],pkt_data[3],pkt_data[4],pkt_data[5]); 						
	
	/*Source MAC 48bit*/
	printf("srcmac:%02x:%02x:%02x:%02x:%02x:%02x \r\n"
		, pkt_data[6],pkt_data[7],pkt_data[8],pkt_data[9],pkt_data[10],pkt_data[11]); 			
	
	/*Type 16bit*/
	printf("Type:0x%02x%02x \r\n", pkt_data[12], pkt_data[13]);
	
	/*802.1Q 16bit*/
	printf("vlan:%d \r\n",((pkt_data[14]<<8)|pkt_data[15]));
	
	/*Type 16bit*/
	printf("Type:0x%02x%02x \r\n", pkt_data[16], pkt_data[17]);
	
	
	/*Internet Protocol*/
	/*Version 4bit*/
	/*header length 4bit*/
	printf("Version:0x%x \r\n", pkt_data[18] >> 4 & 0xf);
	printf("header length:0x%x \r\n", pkt_data[18] & 0xf);
	
	/*Differentiated Services Field 8bit*/
	/*Total Length 16bit*/
	/*Identification 16bit*/
	/*Flags 8bit*/
	/*Fragment Offset 8bit*/
	
	/*Time to live 8bit*/
	printf("TTL:0x%x \r\n", pkt_data[26]);
	
	/*protocol eg.OSPF IGP(0x59) 8bit*/
	printf("Protocol:0x%x \r\n", pkt_data[27]);
	
	/*checksum 16bit*/
	printf("checksum:0x%x%x \r\n", pkt_data[28], pkt_data[29]);
	
	/*src ip 32bit*/
	printf("srcip:%d.%d.%d.%d \r\n", pkt_data[30], pkt_data[31], pkt_data[32], pkt_data[33]);
	
	/*dst ip 32bit*/
	printf("dstip:%d.%d.%d.%d \r\n", pkt_data[34], pkt_data[35], pkt_data[36], pkt_data[37]);
	
	/*OSPF Header*/
	/*OSPF version 8bit*/
	printf("OSPF version:%d \r\n", pkt_data[38]);
	
	/*Message Type 8bit*/
	printf("Message type:%d \r\n", pkt_data[39]);
	
	/*Packet length 16bit*/
	
	
	/*Source OSPF Router 32bit*/
	printf("Source OSPF Router:%d.%d.%d.%d \r\n", pkt_data[42], pkt_data[43], pkt_data[44], pkt_data[45]);
	
	/*Area ID 32bit*/
	printf("Area ID:%d.%d.%d.%d \r\n", pkt_data[46], pkt_data[47], pkt_data[48], pkt_data[49]);
	
	/*Packet Checksum 16bit 50-51*/
	printf("Area ID:0x%x%x \r\n", pkt_data[50], pkt_data[51]);
	
	/*Auth Type 16bit 52-53*/
	/*Auth Data 64bit  61*/
	
	/*OSPF Hello Packet*/
	/*NetWork Mask 32bit 62-65*/
	printf("NetWork Mask:%d.%d.%d.%d \r\n", pkt_data[62], pkt_data[63], pkt_data[64], pkt_data[65]);
	
	/*Hello Interval 16bit*/
	printf("Hello Interval:0x%x%x \r\n", (pkt_data[66]<<8|pkt_data[67]));
	
	/*Options 8bit*/
	printf("Options:0x%x \r\n", pkt_data[68]);
	
	/*Router Priority 8bit*/
	printf("Router Priority:0x%x \r\n", pkt_data[69]);
	
	/*Router Dead Interval 32bit*/
	
	/*Designated Router 32bit*/
	
	
	/*backup Designated Router 32bit*/
	
	
	/*Active Neighbor 32bit*/
	printf("Active Neighbor:%d.%d.%d.%d \r\n", pkt_data[82], pkt_data[83], pkt_data[84], pkt_data[85]);

}

int sw_packet_ospf_msgq_send(sw_packet_msg *msg, bcm_pkt_t *pkt)
{
	int rv = RT_OK;
	u8_t *pkt_data_test = (u8_t *)msg->msg;
	memcpy(msg->msg, BCM_PKT_IEEE(pkt), MIN(BCM_PKT_IEEE_LEN(pkt), SW_PKT_PROTOCOL_MSG_LEN));
	
	/*msgsnd */
	PRINT_LOG(PRINT_VAL, "pkt_data_test:0x%x", pkt_data_test[27]);
	rv = msg_q_send(sw_get_ospf_queue_id(), &msg, sizeof(u32_t));
	//rv = msgsnd(g_switch_data.ospf_packet_queue_id, (void *)&msg, 0, IPC_NOWAIT);
	if(RT_OK != rv){
		PRINT_LOG(PRINT_VAL, "Error : %d msg_q_send fail.[%d] \r\n", sw_get_ospf_queue_id(), rv);
	}

	return RT_OK;
}

int sw_packet_ospf_parser(bcm_pkt_t *pkt)
{
	int rv = 0, ret;
	pthread_t sw_tid;
	u8_t *pkt_data = (u8_t *)pkt->_pkt_data.data;
	sw_packet_msg *msg = NULL;

  msg = pmalloc(sizeof(sw_packet_msg));
  if(!msg){
    print_err(" Error, rstp recv: pmalloc memory failed.");
    return BCM_RX_HANDLED;
  }
  
  memset(msg, 0x00, sizeof(sw_packet_msg));
	msg->type = SW_PKT_PROTOCOL_TYPE_OSPF;
	if (pkt->src_trunk != -1)
	  msg->port = (pkt->src_trunk + 1); //?trunk not supported now, 20170418
	else
		msg->port = pkt->src_port;

	msg->no_vlan_tag = BCM_PKT_NO_VLAN_TAG(pkt);
	msg->vlan_id = BCM_PKT_VLAN_ID(pkt);
	msg->len = BCM_PKT_IEEE_LEN(pkt);

	u8_t	pkt_flag = 0;
	/*Packet OSPF Parser*/
	PRINT_LOG(PRINT_VAL, "pkt->src_port:%d ", pkt->src_port);
	if(pkt && pkt->blk_count){
		if((pkt_data[27] == 0x59)){
			//sw_packet_ospf_show(pkt);
			//sw_packet_ospf_msgq_send(msg, pkt);
			
			/*send ospf packet by socket*/
			//sw_packet_socket_client(pkt);
			//sw_packet_socket_server(pkt);
			
			PRINT_LOG(PRINT_VAL, "Message Type:0x%x sw_ospf_tid=%d", pkt_data[39], sw_ospf_tid);
			if(sw_ospf_tid == 0){
				ret = pthread_create(&sw_tid, NULL, sw_tcp_socket_server_accept_test, pkt_data);//(u8_t *)pkt);
				if(ret < 0){
					print_err("thread create failed.[%d]", ret);
					return ret;
				}
				sw_ospf_tid = sw_tid;
			}
			
	}
	
	}
	
	return rv;
}


int sw_packet_ospf_recv()
{
	/*socket create*/
	int socket_port = 0;;
	int ospf_sock_recv = 0;
	int retval = 0;
	struct sockaddr_in addr;
	char recvbuf[2048];
	int datalen = 56;
	int len = 8+datalen;//长度为L4的头加上负载
	
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
		
	bzero(&addr, sizeof(addr));

	int port = 50001;//2604
	addr.sin_port = htons(port);
	addr.sin_family = AF_INET;
	//inet_pton(AF_INET, "224.0.0.5", &addr.sin_addr);
	//inet_pton(AF_INET, "192.168.0.117", &addr.sin_addr);

	//IPPROTO_OSPFIGP 89
  //ospf_sock_recv = socket(AF_INET, SOCK_RAW, 89);
	//ospf_sock_recv = socket(AF_INET, SOCK_STREAM, 0);
  assert(ospf_sock_recv >= 0);
	//PRINT_LOG(PRINT_VAL, "ospf_sock_recv:%d", ospf_sock_recv);
#if 0
  struct msghdr msgh;

  memset (&msgh, 0, sizeof (struct msghdr));
  msgh.msg_iov = &iov;
  msgh.msg_iovlen = 1;
  msgh.msg_control = (caddr_t) buff;
  msgh.msg_controllen = sizeof (buff);
  
#endif

	retval = recvfrom(g_ospfs_socketfd, recvbuf, sizeof(recvbuf), 0, 0, 0);

	PRINT_LOG(PRINT_VAL, "retval:%d", retval);
	PRINT_LOG(PRINT_VAL, "recvbuf:%s", recvbuf);
	//close(g_ospfc_socketfd);

	//return 0;
}

bcm_rx_t sw_packet_ospf_handle(bcm_pkt_t *pkt)
{
	bcm_rx_t rv = 0;

	/*parse packet*/
	u8_t *pkt_data = (u8_t *)pkt->_pkt_data.data; 
	PRINT_LOG(PRINT_VAL, "Message Type:0x%x ", pkt_data[39]);
	sw_packet_ospf_parser(pkt);

	return rv;
}


bcm_rx_t sw_pkt_ospfToCpu()
{

/*
fp qset add IpProtocol
fp group create 2
fp entry create 2 2
fp qual 2 IpProtocol 0x59 0xff
fp action add 2 bcmFieldActionCopyToCpu 0 0
fp entry install 2
*/
	int rv = RT_OK;
	int unit = 0;
	bcm_field_group_t	fp_group; 
	bcm_field_entry_t	fp_entry; 
	bcm_field_action_t action = bcmFieldActionCopyToCpu;
	uint8 data = 0x59;//OSPF ip protocol
  uint8 mask = 0xff;
  uint32 param0 = 0; 
  uint32 param1 = 0;
	bcm_field_qset_t qset;

	fp_group = 2;
	fp_entry = 2;

	BCM_FIELD_QSET_INIT(qset);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyEtherType);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyIpProtocol);

	/*
	rv = bcm_field_group_create(unit, qset, BCM_FIELD_GROUP_PRIO_ANY, &fp_group);
	if(rv){
		print_err("group create failed.[%d]", rv);
	}
	*/
	/**/
	rv = bcm_field_group_create_id(unit, qset, BCM_FIELD_GROUP_PRIO_ANY, fp_group);
	if(rv){
		print_err("group create failed.[%d]", rv);
		return rv;
	}
	
	
	rv = bcm_field_entry_create_id(unit, fp_group, fp_entry);
	if(rv){
		print_err("entry create failed.[%d]", rv);
		return rv;
	}
	
	PRINT_LOG(PRINT_VAL, "rv=%d, fp_entry=%d", rv, fp_entry);
	
	rv = bcm_field_qualify_IpProtocol(unit, fp_entry, data, mask);
	if(rv){
		print_err("qualify add failed.[%d]", rv);
		return rv;
	}
		
	rv = bcm_field_action_add(unit, fp_entry, action, param0, param1);
	if(rv){
		print_err("action add failed.[%d]", rv);
		return rv;
	}
	
	rv = bcm_field_entry_install(unit, fp_entry);
	if(rv){
		print_err("entry install failed.[%d]", rv);
		return rv;
	}

}
#endif //ended
int sw_bsp_get_mac_addr(sw_mac_addr_tab *in, u32_t *count)
{
    int rv = RT_OK;
    ipc_t rc = 0;
    sw_mac_config_msg msg;
    int len = sizeof(sw_mac_config_msg);

    memset(&msg, 0x00, sizeof(msg));
    msg.action = CMD_SWITCH_MAC_ADDR_GET;
    memcpy(msg.msg, in, sizeof(sw_mac_addr_tab));
    rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_MAC
                    , (u8_t *)&msg, sizeof(sw_mac_config_msg)
                    , (u8_t *)&msg, &len
                    , &rc);
    if(rv) return rv;
	
    //print_debug("%s %d, rc=%d\n", __func__, __LINE__, rc);
    PRINT_LOG(PRINT_VAL, "msg.port_id=%d", msg.port_id);
    *count = msg.rsv;
		in->port_id = msg.port_id;
    return (int)rc;
}

int sw_bsp_gpon_onu_if_show_onu_info(sw_gpon_plat_msg *msg)
{
    int rv = RT_OK;
    ipc_t rc = IPC_OK;
    unsigned int len;

    msg->action = ACT_GPON_ONU_IF_CFG_GET_TYPE;
    msg->sub_action = SUB_ACT_GPON_ONU_IF_SHOW_ONU_INFO;
       
    rv = ipc_get_exec(MODULE_PON, CMD_GPON_ONU_IF_CFG, 
                    (unsigned char *)(msg), sizeof(sw_gpon_plat_msg),
                    (unsigned char *)(msg), &len   
                    , &rc);
    if(RT_OK != rv){          
        print_warn("==>[Error] ipc_set_exec fail, rv = %d!\n", rv);
        return rv;
    }
    
    return rc;
}

void sw_dhcprelay_read_poninfo(char *data, sw_packet_msg *msg)
{
    int shmid = 0;
    int i = 0;
    int rv = 0;
    sw_mac_addr_tab *address_temp = NULL;
    sw_ts_gpon_onu_info_t *gpon_info_temp = NULL;
    u32_t count = 0;
    sw_mac_addr_tab mac_addr_tab;
    int port_id,phy_port;
    sw_gpon_plat_msg mac_msg = {0};

    memset(&mac_addr_tab, 0x00, sizeof(sw_mac_addr_tab));
    address_temp = (sw_mac_addr_tab *)get_share_memory(&shmid, (key_t)KEY_GET_MAC_ADDR
        , SW_MACADDR_ENTRY_MAX_NUM*sizeof(sw_mac_addr_tab));
    mac_addr_tab.type = SW_MAC_PORT;
    for(port_id = 1; port_id <= SYS_PON_PORT_MAX; port_id++){
        phy_port = if_panel_to_sw(port_id);
        mac_addr_tab.port_id = phy_port;

        rv = sw_bsp_get_mac_addr(&mac_addr_tab, &count);
        print_debug("mac_addr_tab.port_id=%d count:%d", mac_addr_tab.port_id, count);
        for(i = 0; i < count; i++){
            if(SW_RESRV_VLAN_FOR_PON_MNG == address_temp[i].vlan_id){
              continue;
            }

            if(address_temp[i].port_id > 0)
            {
                if(if_sw_to_panel(address_temp[i].port_id) <= SYS_PON_PORT_MAX)
                {

                  mac_msg.dev_id = 0;
                  mac_msg.pon_id = address_temp[i].pon_id - 1;
                  mac_msg.onu_id = address_temp[i].onu_id;
                  rv = sw_bsp_gpon_onu_if_show_onu_info(&mac_msg);
                  if(CMD_SUCCESS != rv)
                    print_debug("  Error: Operation fail[%d]", rv);
                  else
                  {
                    gpon_info_temp = (sw_ts_gpon_onu_info_t *)&mac_msg;
                  }
                }
            }
            if((address_temp[i].mac.addr[0] == data[6]) && (address_temp[i].mac.addr[1] == data[7])
                && (address_temp[i].mac.addr[2] == data[8]) && (address_temp[i].mac.addr[3] == data[9])
                && (address_temp[i].mac.addr[4] == data[10]) && (address_temp[i].mac.addr[5] == data[11])){
                memcpy(msg->sn, gpon_info_temp->sn, 13);
                msg->pon_id = address_temp[i].pon_id;
                msg->onu_id = address_temp[i].onu_id;
                msg->gem_idx = address_temp[i].gem_idx;
                break;
            }
        }
    }
    share_memory_remove(address_temp);
    share_memory_delete(shmid);
    return;
}

bcm_rx_t  sw_protocol_packet_handle(int unit, bcm_pkt_t *pkt, void *cookie)
{
    sw_packet_msg *msg = NULL;
    int i, rv;
    struct msg_igmp_mld_t msg_igmp;
    unsigned short data_len;
    int port_id;
    u8_t *pkt_data = (u8_t *)pkt->_pkt_data.data; 
    
    #ifdef SW_PROTOCOL_DEBUG  //Add by sammy@2018/7/4 for control debug printf
    print_debug("sw_protocol_packet_handle"); //Added by King Zhu@20180616
    print_debug("[PKT RX] srcport:%d dstmac:%02x:%02x:%02x:%02x:%02x:%02x    srcmac:%02x:%02x:%02x:%02x:%02x:%02x  vlan:%-5d ",\
                pkt->src_port,pkt_data[0],pkt_data[1],pkt_data[2],pkt_data[3],pkt_data[4],pkt_data[5],
                pkt_data[6],pkt_data[7],pkt_data[8],pkt_data[9],pkt_data[10],pkt_data[11],
                ((pkt_data[14]<<8)|pkt_data[15]));
    #endif

#if 0   //masked by mandy @20190611 
		PRINT_LOG(PRINT_VAL, "Message Type:0x%x ", pkt_data[39]);

    /*ospf packet*/
    if(g_ospfs_socketfd > 0)
			sw_packet_ospf_handle(pkt);

		return BCM_RX_HANDLED;
#endif  //ended

    if (pkt && pkt->blk_count
        && pkt->pkt_data[0].data[0] == 0x01
        && pkt->pkt_data[0].data[1] == 0x00
        && pkt->pkt_data[0].data[2] == 0x5e)
    {

        #ifdef SW_PROTOCOL_DEBUG //Add by sammy@2018/7/4 for control debug printf
        print_debug("[IGMP PKT RX] srcport:%d dstmac:%02x:%02x:%02x:%02x:%02x:%02x    srcmac:%02x:%02x:%02x:%02x:%02x:%02x  vlan:%-5d ",\
                pkt->src_port,pkt_data[0],pkt_data[1],pkt_data[2],pkt_data[3],pkt_data[4],pkt_data[5]
                ,pkt_data[6],pkt_data[7],pkt_data[8],pkt_data[9],pkt_data[10],pkt_data[11],\
                ((pkt_data[14]<<8)|pkt_data[15]));
        #endif
        //sw_dump_packet(pkt);

        if(!igmp_mld_global_control_get()){
            print_debug("==> drop, igmp disable!");
            return BCM_RX_HANDLED;
        }

        #if 0
        data_len = sizeof(struct msg_igmp_mld_t);
        
        memset(&msg_igmp, 0x00, data_len);
        msg_igmp.msg_len = sizeof(bcm_pkt_t);
        msg_igmp.msg_type = IGMP_MLD_MSG_TYPE;
        if(msg_igmp.msg_len<=MAX_IGMP_MLD_SIZE){
            memcpy(msg_igmp.msg_data, (void*)&pkt, sizeof(bcm_pkt_t));
        }else{
            memcpy(msg_igmp.msg_data, (void*)&pkt, MAX_IGMP_MLD_SIZE);
        }
        
        if(msgsnd(g_sw_igmp_mld_msgid, &msg_igmp, data_len-sizeof(msg_igmp.msg_type), 0) == -1)  
        {  
            fprintf(stderr, "msgsnd failed\r\n");  
        } 
        #endif
        msg = pmalloc(sizeof(sw_packet_msg));
        if(!msg){
            print_err(" Error, rstp recv: pmalloc memory failed.");
            return BCM_RX_HANDLED;
        }
        memset(msg, 0x00, sizeof(sw_packet_msg));
        msg->type = SW_PKT_PROTOCOL_TYPE_IGMP;
        //if (pkt->src_trunk != -1) 
        //    msg->port = (pkt->src_trunk + 1); //?trunk not supported now, 20170418
        //else
            msg->port = pkt->src_port;

        msg->no_vlan_tag = BCM_PKT_NO_VLAN_TAG(pkt);
        msg->vlan_id = BCM_PKT_VLAN_ID(pkt);
        msg->inner_vlan_id = pkt->inner_vlan;
        msg->len = BCM_PKT_IEEE_LEN(pkt);

        memcpy(msg->msg, BCM_PKT_IEEE(pkt), MIN(BCM_PKT_IEEE_LEN(pkt), SW_PKT_PROTOCOL_MSG_LEN));
        #ifdef SW_PROTOCOL_DEBUG //Add by sammy@2018/7/4 for control debug printf
        print_debug("==> msg no_vlan_tag = %d,  vlan_id = %d, inner_vlan_id = %d, len =%d port =%d,  type =%d, trunk =%d ",
                msg->no_vlan_tag,  msg->vlan_id, msg->inner_vlan_id, msg->len, msg->port,  msg->type, msg->trunk);
            
        print_debug("[IGMP PKT RX] srcport:%d dstmac:%02x:%02x:%02x:%02x:%02x:%02x    srcmac:%02x:%02x:%02x:%02x:%02x:%02x  vlan:%-5d ",\
                pkt->src_port,pkt_data[0],pkt_data[1],pkt_data[2],pkt_data[3],pkt_data[4],pkt_data[5]
                ,pkt_data[6],pkt_data[7],pkt_data[8],pkt_data[9],pkt_data[10],pkt_data[11],\
                ((pkt_data[14]<<8)|pkt_data[15]));

        i = sw_get_igmp_mld_queue_id();
        print_debug("sw_get_ igmp_mld_queue_id = %d ",i);
        printf("\r\n\r\n\r\n");
        #endif

        //rv = msg_q_send(sw_get_igmp_mld_queue_id(), &msg, sizeof(sw_packet_msg)-sizeof(u32_t));
        rv = msg_q_send(sw_get_igmp_mld_queue_id(), &msg, 0);
        if(rv){
            print_err("==>[Error] igmp_mld_queue, msg_q_send fail, rv = %d", rv);
            pfree(msg);     //added by mandy @20190531
        }

        //msg_q_send(sw_get_imgp_mld_queue_id(), &msg, sizeof(u32_t));

        return BCM_RX_HANDLED;
    }

#if 0
    //rstp packet
    if (pkt && pkt->blk_count
        && pkt->pkt_data[0].data[0] == 0x01
        && pkt->pkt_data[0].data[1] == 0x80
        && pkt->pkt_data[0].data[2] == 0xC2
        && pkt->pkt_data[0].data[3] == 0x00
        && pkt->pkt_data[0].data[4] == 0x00
        && pkt->pkt_data[0].data[5] == 0x00)
        {
        //DISCARD RSTP Pkt from pon port
        if (if_sw_to_panel(pkt->src_port) <= SYS_PON_PORT_MAX) 
            return BCM_RX_HANDLED;

        msg = pmalloc(sizeof(sw_packet_msg));
        if(!msg){
           print_err(" Error, rstp recv: pmalloc memory failed.");
            return BCM_RX_HANDLED;
        }
        memset(msg, 0x00, sizeof(sw_packet_msg));
        msg->type = SW_PKT_PROTOCOL_TYPE_RSTP;
        //if (pkt->src_trunk != -1) 
        //    msg->port = (pkt->src_trunk + 1); //?trunk not supported now, 20170418
        //else
            msg->port = pkt->src_port;
        msg->no_vlan_tag = BCM_PKT_NO_VLAN_TAG(pkt);
        msg->vlan_id = BCM_PKT_VLAN_ID(pkt);
        msg->len = BCM_PKT_IEEE_LEN(pkt);
        memcpy(msg->msg, BCM_PKT_IEEE(pkt), MIN(BCM_PKT_IEEE_LEN(pkt), SW_PKT_PROTOCOL_MSG_LEN));

        rv = msg_q_send(sw_get_rstp_queue_id(), &msg, sizeof(u32_t));
        if(rv){
            print_err("==>[Error] rstp_queue, msg_q_send fail, rv = %d", rv);
            pfree(msg);   //added by mandy @20190531   
        }

        return BCM_RX_HANDLED;  //added by mandy @20190531
    }
#endif


if (pkt && pkt->blk_count
        && pkt->pkt_data[0].data[0] == 0x01
        && pkt->pkt_data[0].data[1] == 0x80
        && pkt->pkt_data[0].data[2] == 0xC2
        && pkt->pkt_data[0].data[3] == 0x00
        && pkt->pkt_data[0].data[4] == 0x00
        && pkt->pkt_data[0].data[5] == 0x00)
        {
        sw_dump_packet(pkt);
        printf("Entering rx handler %d",__LINE__);
        int i;
        //DISCARD RSTP Pkt from pon port
        if (if_sw_to_panel(pkt->src_port) <= SYS_PON_PORT_MAX)
            return BCM_RX_HANDLED;
        printf("Entering rx handler %d",__LINE__);

        msg = pmalloc(sizeof(sw_packet_msg));
        printf("Entering rx handler %d",__LINE__);
        if(!msg){
           print_err(" Error, rstp recv: pmalloc memory failed.");
            return BCM_RX_HANDLED;
        }
        memset(msg, 0x00, sizeof(sw_packet_msg));
        msg->type = SW_PKT_PROTOCOL_TYPE_MSTP;
        //if (pkt->src_trunk != -1) 
        //    msg->port = (pkt->src_trunk + 1); //?trunk not supported now, 20170418
        //else
        printf("SRC PORT %d",pkt->src_port);
            msg->port = pkt->src_port;
        msg->no_vlan_tag = BCM_PKT_NO_VLAN_TAG(pkt);
        msg->vlan_id = BCM_PKT_VLAN_ID(pkt);
        msg->len = BCM_PKT_IEEE_LEN(pkt);
        memcpy(msg->msg, BCM_PKT_IEEE(pkt), MIN(BCM_PKT_IEEE_LEN(pkt), SW_PKT_PROTOCOL_MSG_LEN));
        for (i = 0; i < 16 && i < msg->len; i++) {
        printf("%02x ", msg->msg[i]);
        }

        printf("Entering rx handler %d",__LINE__);
        rv = msg_q_send(sw_get_mstp_queue_id(), &msg, sizeof(u32_t));
        if(rv){
        printf("Send fail rx handler %d",__LINE__);
        print_err("==>[Error] rstp_queue, msg_q_send fail, rv = %d", rv);
            pfree(msg);   //added by mandy @20190531   
        }
        printf("Entering rx handler %d",__LINE__);

        return BCM_RX_HANDLED;  //added by mandy @20190531
        printf("Entering rx handler %d",__LINE__);
}
else{
    printf("Not match : %d ",__LINE__);

}



    //L3 PPPOE relay
    if (
        (pkt && pkt->blk_count
        && pkt->pkt_data[0].data[12] == 0x88
        && pkt->pkt_data[0].data[13] == 0x63)
        ||
        (pkt && pkt->blk_count
        && pkt->pkt_data[0].data[12] == 0x81
        && pkt->pkt_data[0].data[13] == 0x00
        && pkt->pkt_data[0].data[16] == 0x88
        && pkt->pkt_data[0].data[17] == 0x63)
        ||
        (pkt && pkt->blk_count
        && pkt->pkt_data[0].data[16] == 0x81
        && pkt->pkt_data[0].data[17] == 0x00
        && pkt->pkt_data[0].data[20] == 0x88
        && pkt->pkt_data[0].data[21] == 0x63)
        ||
        (pkt && pkt->blk_count
        && pkt->pkt_data[0].data[20] == 0x81
        && pkt->pkt_data[0].data[21] == 0x00
        && pkt->pkt_data[0].data[24] == 0x88
        && pkt->pkt_data[0].data[25] == 0x63))
    {
        //printf("Debug, start pppoe;\r\n");
        sw_dump_packet(pkt);
        //printf("Debug, end pppoe;\r\n");

        msg = pmalloc(sizeof(sw_packet_msg));
        if(!msg){
           print_err(" Error, rstp recv: pmalloc memory failed.");
            return BCM_RX_HANDLED;
        }
        memset(msg, 0x00, sizeof(sw_packet_msg));
        msg->type = SW_PKT_PROTOCOL_TYPE_L3_PPPOE_RELAY;
        //if (pkt->src_trunk != -1) 
        //    msg->port = (pkt->src_trunk + 1); //?trunk not supported now, 20170418
        //else
        msg->port = pkt->src_port;
        msg->no_vlan_tag = BCM_PKT_NO_VLAN_TAG(pkt);
        msg->vlan_id = BCM_PKT_VLAN_ID(pkt);
        msg->len = BCM_PKT_IEEE_LEN(pkt);
        memcpy(msg->msg, BCM_PKT_IEEE(pkt), MIN(BCM_PKT_IEEE_LEN(pkt), SW_PKT_PROTOCOL_MSG_LEN));

        print_debug("[PPPOE_RELAY PKT RX] srcport:%d dstmac:%02x:%02x:%02x:%02x:%02x:%02x    srcmac:%02x:%02x:%02x:%02x:%02x:%02x  vlan:%-5d ",\
                pkt->src_port,pkt_data[0],pkt_data[1],pkt_data[2],pkt_data[3],pkt_data[4],pkt_data[5]
                ,pkt_data[6],pkt_data[7],pkt_data[8],pkt_data[9],pkt_data[10],pkt_data[11],\
                ((pkt_data[14]<<8)|pkt_data[15]));
        print_debug("queue_id = %d \r\n",sw_get_pppoe_relay_queue_id());
        rv = msg_q_send(sw_get_pppoe_relay_queue_id(), &msg, sizeof(u32_t));
        if(rv){ 
            print_err("==>[Error] pppoe_relay_queue, msg_q_send fail, rv = %d", rv);
            pfree(msg);  //added by mandy @20190531
        }

        return BCM_RX_HANDLED;  //added by mandy @20190531
    }

#if 0
	//IPv6 multicast packet
	//Modified by Vincent 20190807
	if (pkt && pkt->blk_count
        && pkt->pkt_data[0].data[0] == 0x33
        && pkt->pkt_data[0].data[1] == 0x33){
#if 0        
		print_debug("[MLD PKT RX] srcport:%d dstmac:%02x:%02x:%02x:%02x:%02x:%02x    srcmac:%02x:%02x:%02x:%02x:%02x:%02x  vlan:%-5d \r\n",\
                pkt->src_port,pkt_data[0],pkt_data[1],pkt_data[2],pkt_data[3],pkt_data[4],pkt_data[5],
                pkt_data[6],pkt_data[7],pkt_data[8],pkt_data[9],pkt_data[10],pkt_data[11],
                ((pkt_data[14]<<8)|pkt_data[15]));
#endif
        msg = pmalloc(sizeof(sw_packet_msg));
        if(!msg){
            print_err(" Error, mld recv: pmalloc memory failed.");
            return BCM_RX_HANDLED;
        }
        memset(msg, 0x00, sizeof(sw_packet_msg));
        msg->type = SW_PKT_PROTOCOL_TYPE_MLD;
        //if (pkt->src_trunk != -1) 
        //    msg->port = (pkt->src_trunk + 1); //?trunk not supported now, 20170418
        //else
            msg->port = pkt->src_port;

        msg->no_vlan_tag = BCM_PKT_NO_VLAN_TAG(pkt);
        msg->vlan_id = BCM_PKT_VLAN_ID(pkt);
        msg->inner_vlan_id = pkt->inner_vlan;
        msg->len = BCM_PKT_IEEE_LEN(pkt);

        memcpy(msg->msg, BCM_PKT_IEEE(pkt), MIN(BCM_PKT_IEEE_LEN(pkt), SW_PKT_PROTOCOL_MSG_LEN));

		if(g_dhcpv6_server_relay_flag > 0
			&& pkt->pkt_data[0].data[2] == 0x00
        	&& pkt->pkt_data[0].data[3] == 0x01
        	&& pkt->pkt_data[0].data[4] == 0x00
        	&& pkt->pkt_data[0].data[5] == 0x02){	//ff02::1:2 DHCPv6 packet

			print_debug("==> msg no_vlan_tag = %d,  vlan_id = %d, inner_vlan_id = %d, len =%d port =%d,  type =%d, trunk =%d ",
                msg->no_vlan_tag,  pkt->vlan, msg->inner_vlan_id, msg->len, msg->port,  msg->type, msg->trunk);

			//sw_dump_packet(pkt);
			msg->type = SW_PKT_PROTOCOL_TYPE_DHCPv6;
			rv = msg_q_send(sw_get_DHCPv6_queue_id(), &msg, 0);
	        if(rv){
	            print_err("==>[Error] mld_queue, msg_q_send fail, rv = %d", rv);
				pfree(msg);
				msg = NULL;
	        }
			
			return BCM_RX_HANDLED;
		}
		
        #ifdef SW_PROTOCOL_DEBUG 
        print_debug("==> msg no_vlan_tag = %d,  vlan_id = %d, inner_vlan_id = %d, len =%d port =%d,  type =%d, trunk =%d ",
                msg->no_vlan_tag,  msg->vlan_id, msg->inner_vlan_id, msg->len, msg->port,  msg->type, msg->trunk);

        i = sw_get_mld_queue_id();
        print_debug("sw_get_mld_queue_id = %d \r\n\n",i);
        #endif

        rv = msg_q_send(sw_get_mld_queue_id(), &msg, 0);
        if(rv){
            print_err("==>[Error] mld_queue, msg_q_send fail, rv = %d", rv);
			pfree(msg);
			msg = NULL;
        }		
	}
#endif
    //DHCPv6 relay
    if(g_dhcpv6_server_relay_flag > 0){
        if(pkt && pkt->blk_count
            && pkt->pkt_data[0].data[0] == 0x33
            && pkt->pkt_data[0].data[1] == 0x33
            && pkt->pkt_data[0].data[2] == 0x00
            && pkt->pkt_data[0].data[3] == 0x01
            && pkt->pkt_data[0].data[4] == 0x00
            && pkt->pkt_data[0].data[5] == 0x02){	//ff02::1:2 DHCPv6 packet

            msg = pmalloc(sizeof(sw_packet_msg));
            if(!msg){
                print_err(" Error, mld recv: pmalloc memory failed.");
                return BCM_RX_HANDLED;
            }
            memset(msg, 0x00, sizeof(sw_packet_msg));
            //if (pkt->src_trunk != -1) 
            //    msg->port = (pkt->src_trunk + 1); //?trunk not supported now, 20170418
            //else
                msg->port = pkt->src_port;

            msg->no_vlan_tag = BCM_PKT_NO_VLAN_TAG(pkt);
            msg->vlan_id = BCM_PKT_VLAN_ID(pkt);
            msg->inner_vlan_id = pkt->inner_vlan;
            msg->len = BCM_PKT_IEEE_LEN(pkt);

            memcpy(msg->msg, BCM_PKT_IEEE(pkt), MIN(BCM_PKT_IEEE_LEN(pkt), SW_PKT_PROTOCOL_MSG_LEN));

            print_debug("==> msg no_vlan_tag = %d,  vlan_id = %d, inner_vlan_id = %d, len =%d port =%d,  type =%d, trunk =%d ",
                msg->no_vlan_tag,  pkt->vlan, msg->inner_vlan_id, msg->len, msg->port,  msg->type, msg->trunk);

            //sw_dump_packet(pkt);
            msg->type = SW_PKT_PROTOCOL_TYPE_DHCPv6;
            rv = msg_q_send(sw_get_DHCPv6_queue_id(), &msg, 0);
            if(rv){
                print_err("==>[Error] mld_queue, msg_q_send fail, rv = %d", rv);
            	pfree(msg);
            	msg = NULL;
            }

            return BCM_RX_HANDLED;
        }
    }
    //DHCPv4
    if(g_dhcpv4_server_relay_flag > 0)
    {
         if(pkt && pkt->blk_count
             &&((pkt->pkt_data[0].data[42] == 0x00
                 && pkt->pkt_data[0].data[43] == 0x44
                 && pkt->pkt_data[0].data[44] == 0x00
                 && pkt->pkt_data[0].data[45] == 0x43)
                 ||(pkt->pkt_data[0].data[38] == 0x00
                 && pkt->pkt_data[0].data[39] == 0x44
                 && pkt->pkt_data[0].data[40] == 0x00
                 && pkt->pkt_data[0].data[41] == 0x43)
               )){	//srcPort 68,dstPort 67

            print_debug("\r\n==================[RX DHCP Request]=====================\r\n");
            
    		msg = pmalloc(sizeof(sw_packet_msg));
            if(!msg){
                print_err(" Error, mld recv: pmalloc memory failed.");
                return BCM_RX_HANDLED;
            }
    		memset(msg, 0x00, sizeof(sw_packet_msg));

    		if(is_uplink_port(pkt->src_port))
                msg->type = SW_PKT_PROTOCOL_TYPE_DHCPv4_DOWN;
    		else
                msg->type = SW_PKT_PROTOCOL_TYPE_DHCPv4_UP;
            
            //if (pkt->src_trunk != -1) 
            //    msg->port = (pkt->src_trunk + 1); //?trunk not supported now, 20170418
            //else
            	msg->port = pkt->src_port;

            msg->no_vlan_tag = BCM_PKT_NO_VLAN_TAG(pkt);
            msg->vlan_id = BCM_PKT_VLAN_ID(pkt);
            msg->inner_vlan_id = pkt->inner_vlan;
            msg->len = BCM_PKT_IEEE_LEN(pkt);

            print_debug("src_port=%d,inner_vlan_id=%d,vlan_id=%d,type=%d", pkt->src_port,msg->inner_vlan_id,msg->vlan_id,msg->type);
            if(((9 <= g_relay4_server_entry.remote_key && g_relay4_server_entry.remote_key <= 15) || (g_relay4_server_entry.remote_key == 4) || (g_relay4_server_entry.remote_key == 5))
                || ((9 <= g_relay4_server_entry.circuit_key && g_relay4_server_entry.circuit_key <= 15) || (g_relay4_server_entry.circuit_key == 4) || (g_relay4_server_entry.circuit_key == 5))){
                sw_dhcprelay_read_poninfo(pkt->pkt_data[0].data, msg);
            }
            memcpy(msg->msg, BCM_PKT_IEEE(pkt), MIN(BCM_PKT_IEEE_LEN(pkt), SW_PKT_PROTOCOL_MSG_LEN));

    		//print_debug("==> msg no_vlan_tag = %d,  vlan_id = %d, inner_vlan_id = %d, len =%d port =%d,  type =%d, trunk =%d ",
            //        msg->no_vlan_tag,  pkt->vlan, msg->inner_vlan_id, msg->len, msg->port,  msg->type, msg->trunk);

    		//sw_dump_packet(pkt);
    		rv = msg_q_send(sw_get_DHCPv4_queue_id(), &msg, 0);
            if(rv){
                print_err("==>[Error] mld_queue, msg_q_send fail, rv = %d", rv);
    			pfree(msg);
    			msg = NULL;
            }
    		
    		return BCM_RX_HANDLED;
    	}

         if(pkt && pkt->blk_count
             && pkt->pkt_data[0].data[38] == 0x00
             && pkt->pkt_data[0].data[39] == 0x43
             && pkt->pkt_data[0].data[40] == 0x00
             && pkt->pkt_data[0].data[41] == 0x44){	//downstream DHCPv4 : srcPort 67,dstPort 68

            print_debug("\r\n==================[RX DHCP Reply]=====================\r\n");

    		msg = pmalloc(sizeof(sw_packet_msg));
            if(!msg){
                print_err(" Error, mld recv: pmalloc memory failed.");
                return BCM_RX_HANDLED;
            }
    		memset(msg, 0x00, sizeof(sw_packet_msg));
            msg->type = SW_PKT_PROTOCOL_TYPE_DHCPv4_DOWN;
            //if (pkt->src_trunk != -1) 
            //    msg->port = (pkt->src_trunk + 1); //?trunk not supported now, 20170418
            //else
            	msg->port = pkt->src_port;

            msg->no_vlan_tag = BCM_PKT_NO_VLAN_TAG(pkt);
            msg->vlan_id = BCM_PKT_VLAN_ID(pkt);
            msg->inner_vlan_id = pkt->inner_vlan;
            msg->len = BCM_PKT_IEEE_LEN(pkt);

            print_debug("src_port=%d,inner_vlan_id=%d,vlan_id=%d,type=%d", pkt->src_port,msg->inner_vlan_id,msg->vlan_id,msg->type);

            memcpy(msg->msg, BCM_PKT_IEEE(pkt), MIN(BCM_PKT_IEEE_LEN(pkt), SW_PKT_PROTOCOL_MSG_LEN));

    		//print_debug("==> msg no_vlan_tag = %d,  vlan_id = %d, inner_vlan_id = %d, len =%d port =%d,  type =%d, trunk =%d ",
            //        msg->no_vlan_tag,  pkt->vlan, msg->inner_vlan_id, msg->len, msg->port,  msg->type, msg->trunk);

    		//sw_dump_packet(pkt);
    		rv = msg_q_send(sw_get_DHCPv4_queue_id(), &msg, 0);
            if(rv){
                print_err("==>[Error] mld_queue, msg_q_send fail, rv = %d", rv);
    			pfree(msg);
    			msg = NULL;
            }
    		
    		return BCM_RX_HANDLED;
    	}         
    }
     //loopback detection
     if ((pkt && pkt->blk_count
         && pkt->pkt_data[0].data[0] == 0xff
         && pkt->pkt_data[0].data[1] == 0xff
         && pkt->pkt_data[0].data[2] == 0xff
         && pkt->pkt_data[0].data[3] == 0xff
         && pkt->pkt_data[0].data[4] == 0xff
         && pkt->pkt_data[0].data[5] == 0xff
         && pkt->pkt_data[0].data[6] == g_switch_data.bcm0.addr[0]
         && pkt->pkt_data[0].data[7] == g_switch_data.bcm0.addr[1]
         && pkt->pkt_data[0].data[8] == g_switch_data.bcm0.addr[2]
         && pkt->pkt_data[0].data[9] == g_switch_data.bcm0.addr[3]
         && pkt->pkt_data[0].data[10] == g_switch_data.bcm0.addr[4]
         && pkt->pkt_data[0].data[11] == g_switch_data.bcm0.addr[5])
         && ENABLE == sw_loopback_detect_flag)
     {
         /*
         printf("Debug, start loopback;\r\n");
         
         sw_dump_packet(pkt);
         printf("Debug, dump end loopback;\r\n");
         */
         msg = pmalloc(sizeof(sw_packet_msg));
         if(!msg){
            print_err(" Error, rstp recv: pmalloc memory failed.");
             return BCM_RX_HANDLED;
         }
         memset(msg, 0x00, sizeof(sw_packet_msg));
         msg->type = SW_PKT_PROTOCOL_TYPE_LOOPBACK;
         //if (pkt->src_trunk != -1) 
         //    msg->port = (pkt->src_trunk + 1); //?trunk not supported now, 20170418
         //else
         msg->port = pkt->src_port;
         msg->no_vlan_tag = BCM_PKT_NO_VLAN_TAG(pkt);
         msg->vlan_id = BCM_PKT_VLAN_ID(pkt);
         msg->len = BCM_PKT_IEEE_LEN(pkt);
         memcpy(msg->msg, BCM_PKT_IEEE(pkt), MIN(BCM_PKT_IEEE_LEN(pkt), SW_PKT_PROTOCOL_MSG_LEN));
         print_debug("msg->len = %d , port = %d \r\n",msg->len,msg->port);
         /*
         print_debug("[loopback PKT RX] srcport:%d dstmac:%02x:%02x:%02x:%02x:%02x:%02x    srcmac:%02x:%02x:%02x:%02x:%02x:%02x  vlan:%-5d ",\
                 pkt->src_port,pkt_data[0],pkt_data[1],pkt_data[2],pkt_data[3],pkt_data[4],pkt_data[5]
                 ,pkt_data[6],pkt_data[7],pkt_data[8],pkt_data[9],pkt_data[10],pkt_data[11],\
                 ((pkt_data[14]<<8)|pkt_data[15]));
         
         print_debug("queue_id = %d \r\n",sw_get_loopback_detection_queue_id());
         */
         rv = msg_q_send(sw_get_loopback_detection_queue_id(), &msg, 0);
         if(rv){ 
             print_err(" [Error] : Loopback_detection_queue, msg_q_send fail, rv = %d", rv);
             pfree(msg);  
         }
 
         return BCM_RX_HANDLED; 
     }

    //lacp packet
    if (pkt && pkt->blk_count
        && pkt->pkt_data[0].data[0] == 0x01
        && pkt->pkt_data[0].data[1] == 0x80
        && pkt->pkt_data[0].data[2] == 0xC2
        && pkt->pkt_data[0].data[3] == 0x00
        && pkt->pkt_data[0].data[4] == 0x00
        && pkt->pkt_data[0].data[5] == 0x02)
        {
        
        port_id = if_sw_to_panel(pkt->src_port);
        //DISCARD LACP Pkt from pon port
        if (port_id <= SYS_PON_PORT_MAX) 
            return BCM_RX_HANDLED;
        
        msg = pmalloc(sizeof(sw_packet_msg));
        if(!msg){
           print_err(" Error, lacp recv: pmalloc memory failed.");
            return BCM_RX_HANDLED;
        }
        memset(msg, 0x00, sizeof(sw_packet_msg));
        msg->type = SW_PKT_PROTOCOL_TYPE_LACP;
        //if (pkt->src_trunk != -1) 
        //    msg->port = (pkt->src_trunk + 1); 
        //else
            msg->port = pkt->src_port;
        msg->no_vlan_tag = BCM_PKT_NO_VLAN_TAG(pkt);
        msg->vlan_id = BCM_PKT_VLAN_ID(pkt);
        msg->len = BCM_PKT_IEEE_LEN(pkt);
        memcpy(msg->msg, BCM_PKT_IEEE(pkt), MIN(BCM_PKT_IEEE_LEN(pkt), SW_PKT_PROTOCOL_MSG_LEN));

        print_debug(" msg->port = %d \r\n",msg->port);
        print_debug("[lacp PKT RX] srcport:%d dstmac:%02x:%02x:%02x:%02x:%02x:%02x    srcmac:%02x:%02x:%02x:%02x:%02x:%02x  vlan:%-5d ",\
                 pkt->src_port,pkt_data[0],pkt_data[1],pkt_data[2],pkt_data[3],pkt_data[4],pkt_data[5]
                 ,pkt_data[6],pkt_data[7],pkt_data[8],pkt_data[9],pkt_data[10],pkt_data[11],\
                 ((pkt_data[14]<<8)|pkt_data[15]));
         
        print_debug(" lacp queue_id = %d \r\n",sw_get_lacp_queue_id());
         
        rv = msg_q_send(sw_get_lacp_queue_id(), &msg, 0);
        if(rv){
            print_err("==>[Error] lacp_queue, msg_q_send fail, rv = %d", rv);
            pfree(msg);  
        }


        //sw_dump_packet(pkt);

        return BCM_RX_HANDLED;  
    }
     
    return BCM_RX_HANDLED;
}

STATIC int sw_init_rx_api(int unit)
{
    int r;

    if (bcm_rx_active(unit)) {
        print_err("RX is already running\r\n");
        return -1;
    }

    if (pw_running(unit)) {
        print_err("rxmon: Error: Cannot start RX with packetwatcher running\r\n");
        return -1;
    }

    if ((r = bcm_rx_start(unit, &g_rx_cfg)) < 0) {
        print_err("rxmon: Error: Cannot start RX: %s.\r\n", bcm_errmsg(r));
        return -1;
    }

    return 0;
}


int switch_igmp_mld_parameter_init(void)
{
    key_t key;

    key = ftok("/lib/libm-0.9.33.2.so",'6');
    if(key == -1)  
    {  
        return -1;  
    }
    
    g_sw_igmp_mld_msgid = msgget((key_t)key, 0666 | IPC_CREAT);  
    if(g_sw_igmp_mld_msgid == -1)  
    {  
        return -2;  
    }

    return BCM_E_NONE;  
}

int switch_hardware_init(void)
{
    int rv=RT_OK; 

    //rv= switch_igmp_mld_parameter_init();
    //if(rv != BCM_E_NONE){
    //    print_err("switch_igmp_mld_parameter_init failed[%d].\n", rv);
    //    return rv;
    //}
    /*Modefine by sammy@2018/8/8
    rv = bcm_switch_control_set(0, bcmSwitchIgmpPktToCpu, ENABLE);
    if(rv !=BCM_E_NONE){
        print_err("failed[%d].", rv);
        return rv;
    }
    */
    rv = pw_stop(0, 0);
    if(rv !=BCM_E_NONE){
        print_err("pw_stop failed[%d].", rv);
        return rv;
    }

#if 0
    rv = pw_start(0, 0);
    if(rv !=BCM_E_NONE){
        print_err("pw_start failed[%d].\r\n", rv);
        return rv;
    }
#endif
    
    if(bcm_rx_init(0)!=BCM_E_NONE)
    {
        print_err("bcm_rx_init failed.\n");
        return RT_ERR;
    }

    //bcm_l2_cache_set
    /*Modefine by sammy@2018/8/8
    //Added by Sammy Nee@20180726 for L2 MCAST
    sh_process_command(0, "ipmc detach");
    */
    if (bcm_rx_register(0, "RX packet", sw_protocol_packet_handle, 100, NULL, BCM_RCO_F_ALL_COS)!=BCM_E_NONE)
    {
        print_err("register packet recieve process handler failed.\r\n");
        return RT_ERR;
    }

    if(sw_init_rx_api(0)!=BCM_E_NONE)
    {
        print_err("sw_init_rx_api failed.\r\n");
        return RT_ERR;
    }
    
    return RT_OK;
}


int switch_pon_port_init(void)
{
    int port_id = 0;
    u32_t  physical_port_id = 0;
    int rv = 0;
    ForeachPonId(port_id){
        physical_port_id = ponif_panel_to_sw(port_id);
        if(rv = bcm_port_autoneg_set(0, physical_port_id, 0) < 0) {
            print_err("Failed to set autoneg to false[%d/%d].", port_id, physical_port_id);
            return rv;
        }

        if( (rv = bcm_port_speed_set(0, physical_port_id, 2500)) < 0 ||
            (rv = bcm_port_duplex_set(0, physical_port_id, 1)) < 0 ) {
            printf("Failed to set speed/duplex.\r\n");
            return rv;
        }
        if(rv = bcm_port_pause_set(0, physical_port_id, 0, 0) < 0) {
            printf("Failed to set tx/rx pause to false.");
            return rv;
        }
		
        bcm_port_ifilter_set(0,physical_port_id,BCM_PORT_IFILTER_ON);
    }
	
    ForeachGeId(port_id){
        physical_port_id = geif_panel_to_sw(port_id);
        bcm_port_ifilter_set(0,physical_port_id,BCM_PORT_IFILTER_ON);
    }
}

#ifdef TSCH_TS8010  //Modified by lhua @20181015

#elif defined(TSCH_TS8008) || defined(TSCH_TS8004)
//added by lhua @20180917
#define TS_SWITCH_CFG_CONFIG_BUF_22	 "port xe0-xe2 lanes 1"
//#define TS_SWITCH_CFG_CONFIG_BUF_23	 "port ge8-ge11 lb=phy"
//#define TS_SWITCH_CFG_CONFIG_BUF_24	 "tx 1 pbm=ge8"
//#define TS_SWITCH_CFG_CONFIG_BUF_25	 "pw start quiet"
#define TS_SWITCH_CFG_CONFIG_BUF_26	 "port ge8-ge11 an=1"
#define TS_SWITCH_CFG_CONFIG_BUF_27	 "port ge8-ge11 lb=none"
#else  //default gpon_8
#define TS_SWITCH_CFG_CONFIG_BUF_22	 "port xe0-xe2 lanes 1"
#define TS_SWITCH_CFG_CONFIG_BUF_26	 "port ge8-ge11 an=1"
#define TS_SWITCH_CFG_CONFIG_BUF_27	 "port ge8-ge11 lb=none"
#endif
void bcm_switch_port_cfg_init(void)
{
#ifdef TSCH_TS8010 //Modified by lhua @20181015  
	//modified by lhua
	time_wait(2000);
	sh_process_command(0, "port hg0 encap=ieee");
	time_wait(2000);

	sh_process_command(0, "port xe0 lanes 4");
	time_wait(2000);
	
	sh_process_command(0, "port xe0 lanes 2");
	time_wait(2000);
	
	sh_process_command(0, "port ge0-ge9 an=0 speed=2500 fd=t");
	time_wait(1000);
	
	sh_process_command(0, "port ge14-ge19 an=0 speed=2500 fd=t");
	time_wait(1000);
	

	sh_process_command(0, "phy ge10-ge13 0 0x1140 ");
#elif defined(TSCH_TS8008)
	//printf("bcm_switch_port_cfg_init...\r\n");
	time_wait(1000);
	sh_process_command(0, TS_SWITCH_CFG_CONFIG_BUF_22);
	time_wait(1000);
    sh_process_command(0, "port ge0-ge7 an=0 speed=2500 fd=t");
	time_wait(1000);
	sh_process_command(0,  TS_SWITCH_CFG_CONFIG_BUF_26);
	time_wait(1000);
	
	sh_process_command(0, TS_SWITCH_CFG_CONFIG_BUF_27);
	time_wait(1000);
	sh_process_command(0, "port xe0 an=0 speed=10000 fd=t if=xfi");   // port xe an=0 speed=10000 if=sfi
	time_wait(1000);
	sh_process_command(0, "port xe1 an=0 speed=10000 fd=t if=xfi");
#elif defined(TSCH_TS8004)
if  (!is_4port_b260_olt()) {
	//printf("bcm_switch_port_cfg_init...\r\n");
	time_wait(1000);
	sh_process_command(0, TS_SWITCH_CFG_CONFIG_BUF_22);
	time_wait(1000);
    sh_process_command(0, "port ge0-ge7 an=0 speed=2500 fd=t");
	time_wait(1000);
	sh_process_command(0,  TS_SWITCH_CFG_CONFIG_BUF_26);
	time_wait(1000);
	
	sh_process_command(0, TS_SWITCH_CFG_CONFIG_BUF_27);
	time_wait(1000);
	sh_process_command(0, "port xe0 an=0 speed=10000 fd=t if=xfi");   // port xe an=0 speed=10000 if=sfi
	time_wait(1000);
	sh_process_command(0, "port xe1 an=0 speed=10000 fd=t if=xfi");
} else {
	time_wait(1000);
    sh_process_command(0, "port ge0-ge7 an=0 speed=2500 fd=t");
	time_wait(1000);
	sh_process_command(0,  TS_SWITCH_CFG_CONFIG_BUF_26);
	time_wait(1000);
	sh_process_command(0, TS_SWITCH_CFG_CONFIG_BUF_27);
	time_wait(1000);
	sh_process_command(0, "port hg0 encap=ieee");   // port xe an=0 speed=10000 if=sfi
	time_wait(1000);
	sh_process_command(0, "port hg0 encap=ieee");   // port xe an=0 speed=10000 if=sfi
	time_wait(1000);
	sh_process_command(0, "port xe0 an=0 speed=10000 fd=t if=sfi");   // port xe an=0 speed=10000 if=sfi
	time_wait(1000);
	sh_process_command(0, "port xe1 an=0 speed=10000 fd=t if=sfi");
}
#else  /*default use gpon_8 configuration*/
	printf("bcm_switch_port_cfg_init...\r\n");
	time_wait(1000);
	sh_process_command(0, TS_SWITCH_CFG_CONFIG_BUF_22);
	time_wait(1000);
    sh_process_command(0, "port ge0-ge7 an=0 speed=2500 fd=t");
	time_wait(1000);
	sh_process_command(0,  TS_SWITCH_CFG_CONFIG_BUF_26);
	time_wait(1000);
	
	sh_process_command(0, TS_SWITCH_CFG_CONFIG_BUF_27);
	time_wait(1000);
	sh_process_command(0, "port xe0 an=0 speed=10000 fd=t if=xfi");   // port xe an=0 speed=10000 if=sfi
	time_wait(1000);
	sh_process_command(0, "port xe1 an=0 speed=10000 fd=t if=xfi");
#endif

	//sh_process_command(0, "phy ge10-ge13 0 0x1140");

	//sh_process_command(0, "ps");
}


int sw_lltag_conf_set(int unit, int lltagTpid, int noLltagDrop2cpu, int lltagDrop2cpu)
{
    int rv = 0;
    
    rv += bcm_switch_control_set(unit, bcmSwitchSubportPktTagEthertype, lltagTpid);
    rv += bcm_switch_control_set(unit, bcmSwitchSubportPktTagToCpu, noLltagDrop2cpu);
    rv += bcm_switch_control_set(unit, bcmSwitchNonSubportPktTagToCpu, lltagDrop2cpu);    

	if(rv)
    	print_err(" Error, rv = %d", rv);

    return rv;
}

int sw_port_tpid_set(int unit, bcm_port_t port, unsigned short oTpid, unsigned short iTpid) 
{
    int rv = 0;

    rv  +=  bcm_port_tpid_set(unit, port, oTpid);
    rv  +=  bcm_port_inner_tpid_set(unit, port, iTpid);
	if(rv)
    	print_err(" Error, rv = %d port:%d", rv, port);

    return rv;
}

int sw_port_vt_key_set(int unit, int port, bcm_vlan_translate_key_t firstKey, bcm_vlan_translate_key_t secondKey)
{
    int rv = 0;
    
    rv  +=  bcm_vlan_control_port_set(unit, port, bcmVlanPortTranslateKeyFirst, firstKey);   
    rv  +=  bcm_vlan_control_port_set(unit, port, bcmVlanPortTranslateKeySecond, secondKey);   

	if(rv)
    	print_err(" Error, rv = %d port:%d", rv, port);

    return rv;
}


int pon_ge_xge_tpid_init()
{
	int rv = 0;
	int unit = 0;
	int uni = 0, nni = 0;
	bcm_gport_t guni, gnni;
	bcm_port_t port_id;
	
	ForeachAllPort(port_id){
		if(port_id >= SYS_PON_PORT_MIN
			&& port_id <= SYS_PON_PORT_MAX){
			uni = if_panel_to_sw(port_id);//PON
			BCM_GPORT_LOCAL_SET(guni, uni);
			
			rv += sw_lltag_conf_set(unit, 0x9200, 1, 1);
			rv += sw_port_tpid_set(unit, guni, 0x8100, 0x8100); //modified by mandy @20191112: iTpid 0x88a8 to 0x8100
			if(rv)
				print_err(" Error, port tpid init faield. (%d)", port_id);
			
			//rv = sw_port_vt_key_set(unit, guni, bcmVlanTranslateKeyPortPonTunnel, bcmVlanTranslateKeyPortPonTunnelOuter);
			rv = sw_port_vt_key_set(unit, guni, bcmVlanTranslateKeyPortPonTunnelOuter, bcmVlanTranslateKeyPortPonTunnel);
			rv += bcm_vlan_control_port_set(unit, guni, bcmVlanTranslateIngressEnable, 1);
			rv += bcm_vlan_control_port_set(unit, guni, bcmVlanTranslateEgressEnable, 1);
			rv += bcm_vlan_control_port_set(unit, guni, bcmVlanTranslateEgressMissDrop, 0);
			
			rv += bcm_switch_control_port_set(unit, guni, bcmSwitchL3EgressMode, 1);
			if(rv)
				print_err(" Error, control set failed. (%d)", port_id);
				
		}else if(port_id > SYS_PON_PORT_MAX
			&& port_id <= SYS_SW_GE_PORT_MAX+SYS_PON_PORT_MAX){
			nni = if_panel_to_sw(port_id);//GE	
			BCM_GPORT_LOCAL_SET(gnni, nni);
			
			//rv = sw_port_tpid_set(unit, gnni, PON_GE_XGE_OUTER_VID_TPID, PON_GE_XGE_INNER_VID_TPID);						
			rv += sw_port_tpid_set(unit, gnni, 0x8100, 0x8100);
  
                        if(rv){                                                              
                            print_err(" Error, port tpid init faield. (%d)", port_id);     
                        }

                        rv = sw_port_vt_key_set(unit, gnni, bcmVlanTranslateKeyPortOuter, bcmVlanTranslateKeyPortDouble);
                        rv += bcm_vlan_control_port_set(unit, gnni, bcmVlanTranslateIngressEnable, 1);
                        rv += bcm_vlan_control_port_set(unit, gnni, bcmVlanTranslateEgressEnable, 1);

                        if(rv){                                                              
                            print_err(" Error, control set failed. (%d)", port_id);
                        }

		}else if(port_id > SYS_SW_GE_PORT_MAX+SYS_PON_PORT_MAX 
			&& port_id <= SYS_PORT_MAX){
			nni = if_panel_to_sw(port_id);//XGE
			BCM_GPORT_LOCAL_SET(gnni, nni);
			
			//rv = sw_port_tpid_set(unit, gnni, PON_GE_XGE_OUTER_VID_TPID, PON_GE_XGE_INNER_VID_TPID);						
			rv += sw_port_tpid_set(unit, gnni, 0x8100, 0x8100);		
		}else{
			print_err(" Error, port not found. (%d)", port_id);
			break;
		}
					
	}
	
	return rv;
}

void switch_Dos_Attack_init(void)
{
	int unit = 0;
	int rv = 0;
	rv = bcm_switch_control_set(unit, bcmSwitchDosAttackToCpu, ENABLE);	
	if(rv)
		print_err("Dos Attack to cpu init failed. (%d)", rv);
	
	rv = bcm_switch_control_set(unit, bcmSwitchDosAttackIcmp, ENABLE);	
	if(rv)
		print_err("Dos Attack Icmp init failed. (%d)", rv);
		
    /* Default size of bcmSwitchDosAttackIcmpPktOversize is 512 bytes
       based on the register DOS_CONTROL_3 BIG_ICMP_PKT_SIZE field needs to be
       increased for the desired value. If the value passed is more than
       1500bytes then it will get fragmented by TCP header and we
       can achieve the ping packet response till the max supported size 65535
    */
	rv = bcm_switch_control_set(unit, bcmSwitchDosAttackIcmpPktOversize, 1500);
	if(rv)
		print_err("Dos Attack Icmp pkt size set failed. (%d)", rv);

    sh_process_command(0, "fp qset add TcpControl"); // Add a qualifier for the TcpControl field to inspect TCP flags
    sh_process_command(0, "fp qset add DstIp");
    sh_process_command(0, "fp qset add L4DstPort");
    sh_process_command(0, "fp qset add IpProtocol");
    sh_process_command(0, "fp data create OffsetBase=OuterL4Header offset=8 length=4"); // Create a User Defined Field (UDF) entry to inspect 4 bytes starting from offset 8 in the OuterL4Header (TCP header)
    sh_process_command(0, "fp data format add QualId=1 RelativeOffset=0 L2=Ethernet2 VlanTag=Any OuterIp=Any InnerIp=Any Tunnel=None Mpls=Any"); // Add the UDF entry created above, specifying the data format for various packet fields
    sh_process_command(0, "fp qset add data 1");  // Add the UDF (QualId=1) entry to the qualifier set for matching traffic
    sh_process_command(0, "fp group create 8 8"); // Create a group 8 with priority 8
    sh_process_command(0, "fp entry create 8 12");  // Create entry 12 under group 8
    sh_process_command(0, "fp qual 12 data 1 0x00000000 0xFFFFFFFF"); // Define a match for the UDF entry (QualId=1) with a value of 0x00000000 and a mask of 0xFFFFFFFF
    sh_process_command(0, "fp qual 12 TcpControl 0x02 0x02"); // Match the TcpControl field for packets with the SYN flag set (value 0x02)
    sh_process_command(0, "fp entry install 12");  // Install entry 12
    sh_process_command(0, "fp entry create 8 13"); // Create a new entry 13 under group 8
    sh_process_command(0, "fp qual 13 TcpControl 0x02 0xf2"); // Match the TcpControl field for SYN flag set (value 0x02) in entry 13
    sh_process_command(0, "fp action add 13 CopyToCpuCancel"); // Add the action CopyToCpuCancel to entry 13 to cancel packets from reaching CPU
    sh_process_command(0, "fp entry install 13"); // Install entry 13

    sh_process_command(0, "fp entry create 8 15");
    sh_process_command(0, "fp qual 15 L4DstPort 0x00000000 0x0000ffff");
    sh_process_command(0, "fp qual 15 IpProtocol 0x00000006 0x000000ff");
    sh_process_command(0, "fp action add 15 CopyToCpuCancel");
    sh_process_command(0, "fp entry install 15");
	/*
	rv = bcm_switch_control_set(unit, bcmSwitchDosAttackL4Port, ENABLE);	
	if(rv)
		print_err("Dos Attack L4Port init failed. (%d)", rv);
	*/	
}

int sw_ge_fiber_mode_loop_link_down(void)
{
	int rv = RT_OK;
	int i = 0;
	bcm_port_t phy_port = 0;
	int speed = 0;
	int link_status = 0;
	for(i = 1;i < 5;i++){
		/*get GE linkstate*/
		phy_port = geif_panel_to_sw(i);
		bcm_port_link_status_get(0, phy_port, &link_status);
		
		if(!link_status){
			bcm_port_speed_get(0, phy_port, &speed);
			if(speed){
				if(i == 1)
					sh_process_command(0, "phy ge10 0 0x1140");
				else if(i == 2)
					sh_process_command(0, "phy ge11 0 0x1140");
				else if(i == 3)
					sh_process_command(0, "phy ge12 0 0x1140");
				else if(i == 4)
					sh_process_command(0, "phy ge13 0 0x1140");
				else
					continue;
					
				sh_process_command(0, "phy ge10-ge13 0 0x1140");
			}
			
		} 		
	
		time_wait(TIME_DELAY_100MS);
	
	}


	return rv;
}

int sw_packet_pro_to_cpu_init()
{
	int rv = 0;
	int unit = 0;
	
	/*packet arp request to cpu*/
	/*bcmSwitchArpDhcpToCpu*/
	#if 0
	rv = bcm_switch_control_set(0, bcmSwitchArpRequestToCpu, ENABLE);
	if(rv != BCM_E_NONE){
		print_err("ERROR ARP to cpu [%d].", rv);
		return IPC_ERROR;
	}
	
	rv = bcm_switch_control_set(0, bcmSwitchArpReplyToCpu, ENABLE);
	if (rv != BCM_E_NONE){
		print_err("ERROR ARP to cpu [%d].", rv);
		return RT_ERR;	
	}
	
	rv = bcm_switch_control_set(0, bcmSwitchArpRequestDrop, ENABLE);
	if (rv != BCM_E_NONE){
		print_err("ERROR ARP to cpu [%d].", rv);
		return RT_ERR;	
	}
	
	rv = bcm_switch_control_set(0, bcmSwitchArpReplyDrop, ENABLE);
	if (rv != BCM_E_NONE){
		print_err("ERROR ARP to cpu [%d].", rv);
		return RT_ERR;	
	}

	/*packet dhcp copy to cpu*/
	rv = bcm_switch_control_set(0, bcmSwitchDhcpPktToCpu, ENABLE);
	if(rv != BCM_E_NONE){
		print_err("ERROR DHCP to cpu [%d].", rv);
		return IPC_ERROR;
	}

	/*bcmSwitchDhcpPktDrop*/
	rv = bcm_switch_control_set(0, bcmSwitchDhcpPktDrop, ENABLE);
	if(rv != BCM_E_NONE){
		print_err("ERROR DHCP to cpu [%d].", rv);
		return IPC_ERROR;
	}
	#endif
	rv = bcm_switch_control_set(0, bcmSwitchIgmpPktToCpu, ENABLE);
	if (rv != BCM_E_NONE){
		print_err("Error IGMP to cpu [%d].", rv);
		return RT_ERR;	
	}

	rv = bcm_switch_control_set(0, bcmSwitchIgmpPktDrop, ENABLE);
	if (rv != BCM_E_NONE){
		print_err("Error IGMP to cpu [%d].", rv);
		return RT_ERR;	
	}

	/*add by Vincent 20190812*/
	rv = bcm_switch_control_set(0, bcmSwitchMldPktToCpu, ENABLE);
	if (rv != BCM_E_NONE){
		print_err("Error MLD to cpu [%d].", rv);
		return RT_ERR;	
	}

	rv = bcm_switch_control_set(0, bcmSwitchMldPktDrop, ENABLE);
	if (rv != BCM_E_NONE){
		print_err("Error MLD to cpu [%d].", rv);
		return RT_ERR;	
	}	
	/*end add by Vincent 20190812*/
	
	return rv;

}

int sw_l3_route_cfg_show()
{
	int i = 0;
	Foreach(i, 0, 4)
	{

		PRINT_LOG(PRINT_VAL, "dst_ipaddr=%d.%d.%d.%d"
			, (g_l3_route_cfg[i].dst_ipaddr >> 24 
& 0xff)
			, (g_l3_route_cfg[i].dst_ipaddr >> 16 & 0xff)
			, (g_l3_route_cfg[i].dst_ipaddr >> 8 & 0xff)
			, (g_l3_route_cfg[i].dst_ipaddr >> 0 & 0xff));
		PRINT_LOG(PRINT_VAL, "nexthop=%d.%d.%d.%d"
			, g_l3_route_cfg[i].gw_addr>>24 & 0xff
			, g_l3_route_cfg[i].gw_addr>>16 &0xff
			, g_l3_route_cfg[i].gw_addr>>8 &0xff
			, g_l3_route_cfg[i].gw_addr>>0 &0xff);

		PRINT_LOG(PRINT_VAL, "l3_intf_id=%d", g_l3_route_cfg[i].l3_intf_id);
		PRINT_LOG(PRINT_VAL, "route_flag=%d", g_l3_route_cfg[i].route_flag);
		PRINT_LOG(PRINT_VAL, "ge_port=%d", g_l3_route_cfg[i].ge_port);
		PRINT_LOG(PRINT_VAL, "dst_ipaddr=0x%x", g_l3_route_cfg[i].dst_ipaddr);
		PRINT_LOG(PRINT_VAL, "gw_addr=0x%x", g_l3_route_cfg[i].gw_addr);
		PRINT_LOG(PRINT_VAL, "netmask=0x%x", g_l3_route_cfg[i].netmask);
				
		PRINT_LOG(PRINT_VAL, " ");
	}


}

int sw_l3_route_rule_show()
{
	int i = 0;
	Foreach(i, 0, l3_RULE_MAX)
	{		
		PRINT_LOG(PRINT_VAL, "dst_ipaddr=%d.%d.%d.%d"
			, (g_l3_rule[i].dst_ipaddr >> 24 
& 0xff)
			, (g_l3_rule[i].dst_ipaddr >> 16 & 0xff)
			, (g_l3_rule[i].dst_ipaddr >> 8 & 0xff)
			, (g_l3_rule[i].dst_ipaddr >> 0 & 0xff));
		PRINT_LOG(PRINT_VAL, "nexthop=%d.%d.%d.%d"
			, g_l3_rule[i].gw_addr>>24 & 0xff
			, g_l3_rule[i].gw_addr>>16 &0xff
			, g_l3_rule[i].gw_addr>>8 &0xff
			, g_l3_rule[i].gw_addr>>0 &0xff);

		PRINT_LOG(PRINT_VAL, "i=%d ge_port=%d", i, g_l3_route_cfg[i].ge_port);
		PRINT_LOG(PRINT_VAL, "dst_ipaddr=0x%x", g_l3_rule[i].dst_ipaddr);
		PRINT_LOG(PRINT_VAL, "gw_addr=0x%x", g_l3_rule[i].gw_addr);
		PRINT_LOG(PRINT_VAL, "netmask=0x%x", g_l3_rule[i].netmask);
		PRINT_LOG(PRINT_VAL, "l3_intf_id=0x%x", g_l3_rule[i].l3_intf_id);
		PRINT_LOG(PRINT_VAL, "egr_entry_id=0x%x", g_l3_rule[i].egr_entry_id);
		
		PRINT_LOG(PRINT_VAL, " ");
	}


}
int sw_l3_param_init()
{
	int rv = 0;
	int v = 0, mi = 0, mx = 4;
	Foreach(v, mi, mx)
	{
		memset(&g_l3_route_cfg[v], 0x00, sizeof(g_l3_route_cfg));
		memset(&g_l3_route_cfg[v].eth_addr, 0x00, sizeof(bcm_mac_t));
		
		g_l3_route_cfg[v].netif_id 	= 0;
		g_l3_route_cfg[v].filter_id	= 0;
		g_l3_route_cfg[v].knet_flag	= 0;

		g_l3_route_cfg[v].vlan				= 0;
		g_l3_route_cfg[v].vlan_flag		= 0;
		
		g_l3_route_cfg[v].dst_ipaddr 	= 0;
		g_l3_route_cfg[v].ge_port 		= 0;
		g_l3_route_cfg[v].gw_addr 		= 0;
		g_l3_route_cfg[v].netmask			= 0;

		g_l3_route_cfg[v].route_flag	= 0;
		g_l3_route_cfg[v].l3_intf_id	= 0;
	}

	Foreach(v, 0, l3_RULE_MAX)
	{		
		memset(&g_l3_rule[v], 0x00, sizeof(g_l3_rule));
		g_l3_rule[v].l3_intf_id			= 0;
		g_l3_rule[v].dst_ipaddr			= 0;
		g_l3_rule[v].ge_port				= 0;
		g_l3_rule[v].gw_addr 				= 0;
		g_l3_rule[v].netmask				= 0;		
		g_l3_rule[v].egr_entry_id		= 0;
	}
	
	//sw_l3_route_cfg_show();
	//sw_l3_route_rule_show();
	
	return rv;
}

int sw_l3_init(void)
{
	int rv = 0;
	int unit = 0;
	#if 1
	rv = bcm_l3_init(unit);
	if(rv != RT_OK){
		print_err("Error L3 initializing[%d].", rv);
		return rv;
	}
	#else
	sh_process_command(0,"l3 init");
	#endif
	
	PRINT_LOG(PRINT_VAL, "l3 init...");
	/**/
	return rv;
}

/*sh_process_command(0,"sc l3egressmode=0x1");*/
int sw_l3_egress_mode_set(int flag)
{
	int rv = 0;
	
	if(flag == TRUE)
		sh_process_command(0,"sc l3egressmode=0x1");
	else
		sh_process_command(0,"sc l3egressmode=0x0");

	#if 0
	bcm_switch_control_t type;
	int arg;
	type = bcmSwitchL3EgressMode;
	rv = bcm_switch_control_get(unit, bcmSwitchL3EgressMode, &arg);
	#endif

	return rv;
}



/*l2|l3 app init*/
int sw_app_l2_l3_init()
{
	int rv = 0;
	int unit = 0;

    #if 0   //masked by mandy @20190517
	/*ACL init*/
	rv = bcm_field_init(unit);
	if (rv != BCM_E_NONE){
		print_err("Error ACL initializing[%d].", rv);
	}else
		printf("FP init success... \r\n");
    #endif  //ended

	/*IGMP init*/
	rv = bcm_mcast_init(unit);
	if(rv < BCM_E_NONE){
		print_err("Error mcast initializing[%d].", rv);
		//sh_process_command(0, "mcast init");
	}else
		printf("mcast init success... \r\n");

	/*sw_l3_init
	rv = sw_l3_init();
	if(!rv)
		sw_l3_egress_mode_set(TRUE);
	*/
	
	return rv;
}


void sw_acl_param_init(void)
{
	int aclid = 0;
	Foreach(aclid, 1, MAX_ACL_NUM_ID)
	{
		memset(&g_acl_array[aclid], 0x00, sizeof(acl_entry_t));
	}


}

#if 0   //modified by mandy @20190528
int sw_service_port_bcast_ds_init(bcm_port_t port)
{
	int rv = 0, idx = 0;
	int unit = 0;
	bcm_port_t phy_port = 0;
	bcm_gport_t guni = 0;
	bcm_multicast_t bc_group = 0;
	bcm_if_t encap_id = 0;
	uint8 igmp_flag = 0;
	bcm_vlan_t igmp_vlan;
	bcm_vlan_port_t vlan_port;
	
	/*handle broadcast packet for down streams*/
	phy_port = if_panel_to_sw(port);
	BCM_GPORT_LOCAL_SET(guni, phy_port);
	rv = bcm_multicast_create(unit, BCM_MULTICAST_TYPE_VLAN, &bc_group);
	if(rv)
		print_err("Create multicast failed.(%d)", rv);
		
	/*Create Vlan port*/
	bcm_vlan_port_t_init(&vlan_port);

	vlan_port.criteria = BCM_VLAN_PORT_MATCH_PORT_PON_TUNNEL;
	vlan_port.flags = BCM_VLAN_PORT_WITH_ID;
	vlan_port.port = guni;
	vlan_port.vlan_port_id = VLAN_PORT_ID_MAX - SYS_PON_PORT_MAX - (SYS_PON_PORT_MAX-port);
	vlan_port.match_tunnel_value = BCAST_GEM_ID;
	
	rv = bcm_vlan_port_destroy(unit, vlan_port.vlan_port_id);		
	rv = bcm_vlan_port_create(unit, &vlan_port);
	if(rv){
		print_err("Create vlan port failed.(%d)", rv);
		return RT_ERR;
	}
	
	rv = bcm_multicast_vlan_encap_get(unit, bc_group, guni, vlan_port.vlan_port_id, &encap_id);
	if(rv){
		print_err("Get multicast vlan encap get failed.(%d)", rv);
		return RT_ERR;
	}
	
	rv = bcm_multicast_egress_add(unit, bc_group, guni, encap_id);
	if(rv){
		print_err("Multicast action egress add failed.(%d)", rv);
		return RT_ERR;
	}

	idx = port-1;
	g_vport_bcast[idx].vport_id 	= vlan_port.vlan_port_id;
	g_vport_bcast[idx].pon_id 		= port;
	g_vport_bcast[idx].bc_group 	= bc_group;
	g_vport_bcast[idx].encap_id 	= encap_id;
	
	return RT_OK;
}
#else

int ts_sw_bcastGroup_get(void)
{
    return g_bcastGroup;
}

int ts_sw_vlan_control_vlan_set(UINT16 vlanId)
{
    int rv;
    bcm_vlan_control_vlan_t vlan_control;
    bcm_multicast_t bc_group = 0;

    bc_group = ts_sw_bcastGroup_get();

    bcm_vlan_control_vlan_t_init(&vlan_control);
    
    vlan_control.broadcast_group = bc_group;
    vlan_control.unknown_multicast_group = bc_group;
    vlan_control.unknown_unicast_group = bc_group;
    vlan_control.vp_mc_ctrl = bcmVlanVPMcControlEnable;
    
    vlan_control.l2_mcast_flood_mode = BCM_VLAN_MCAST_FLOOD_NONE;
    vlan_control.ip4_mcast_flood_mode = BCM_VLAN_MCAST_FLOOD_NONE;  
    vlan_control.ip6_mcast_flood_mode = BCM_VLAN_MCAST_FLOOD_NONE;
    
    /*copy protocol packet to cpu for igmp*/
    vlan_control.protocol_pkt.igmp_report_leave_action = BCM_VLAN_PROTO_PKT_TOCPU_ENABLE;
    vlan_control.protocol_pkt.igmp_query_action = BCM_VLAN_PROTO_PKT_TOCPU_ENABLE;

	//add by Vincent 20190812
    /*copy protocol packet to cpu for mld*/
    vlan_control.protocol_pkt.mld_report_done_action = BCM_VLAN_PROTO_PKT_TOCPU_ENABLE;
    vlan_control.protocol_pkt.mld_query_action = BCM_VLAN_PROTO_PKT_TOCPU_ENABLE;	

	/* Added by Anthony@20191114 for DHCPv4 */
    /* copy protocol packet to cpu for DHCPv4 */
    vlan_control.protocol_pkt.dhcp_action = BCM_VLAN_PROTO_PKT_TOCPU_ENABLE;
    
	
    rv = bcm_vlan_control_vlan_set(TS_UNIT, vlanId, vlan_control);
    if(rv != 0){
        print_err("==>[Error] vlanId = %d, rv = %d!", vlanId, rv);
        return rv;
    }

    return 0;
}

int ts_sw_vlan_control_vlan_reset(UINT16 vlanId)
{
    int rv;
    bcm_vlan_control_vlan_t vlan_control;

    bcm_vlan_control_vlan_t_init(&vlan_control);

    vlan_control.ingress_if = vlanId;
    vlan_control.outer_tpid = 0x8100;
    vlan_control.flags = 0x10d00800;
    vlan_control.ip6_mcast_flood_mode = BCM_VLAN_MCAST_FLOOD_UNKNOWN;
    vlan_control.ip4_mcast_flood_mode = BCM_VLAN_MCAST_FLOOD_UNKNOWN;
    vlan_control.l2_mcast_flood_mode = BCM_VLAN_MCAST_FLOOD_UNKNOWN;
    vlan_control.protocol_pkt.mmrp_action = BCM_VLAN_PROTO_PKT_FORWARD_ENABLE;
    vlan_control.protocol_pkt.srp_action = BCM_VLAN_PROTO_PKT_FORWARD_ENABLE;
    vlan_control.protocol_pkt.igmp_unknown_msg_action = BCM_VLAN_PROTO_PKT_FORWARD_ENABLE;
    vlan_control.protocol_pkt.mld_report_done_action = BCM_VLAN_PROTO_PKT_FORWARD_ENABLE;
    vlan_control.protocol_pkt.mld_query_action = BCM_VLAN_PROTO_PKT_FORWARD_ENABLE;
    vlan_control.protocol_pkt.ip4_rsvd_mc_action = BCM_VLAN_PROTO_PKT_FORWARD_ENABLE;
    vlan_control.protocol_pkt.ip6_rsvd_mc_action = BCM_VLAN_PROTO_PKT_FORWARD_ENABLE;
    vlan_control.protocol_pkt.ip4_mc_router_adv_action = BCM_VLAN_PROTO_PKT_FORWARD_ENABLE;
    vlan_control.protocol_pkt.ip6_mc_router_adv_action = BCM_VLAN_PROTO_PKT_FORWARD_ENABLE;
    vlan_control.protocol_pkt.igmp_report_leave_action = BCM_VLAN_PROTO_PKT_TOCPU_ENABLE;
    vlan_control.protocol_pkt.igmp_query_action = BCM_VLAN_PROTO_PKT_TOCPU_ENABLE;
	vlan_control.protocol_pkt.dhcp_action = BCM_VLAN_PROTO_PKT_TOCPU_ENABLE;

    rv = bcm_vlan_control_vlan_set(TS_UNIT, vlanId, vlan_control);
    if(rv != 0){
        print_err("==>[Error] vlanId = %d, rv = %d!", vlanId, rv);
        return rv;
    }

    return 0;
}


int ts_sw_bcastGroup_create(void)
{
    int rv;
    
    rv = bcm_multicast_create(TS_UNIT, BCM_MULTICAST_TYPE_VLAN, &g_bcastGroup);
    if(rv != 0){
        fprintf(stderr, "==>%s():[Error] rv = %d!\r\n", __func__, rv);
        return rv;
    }

    return 0;
}

//uplink_portId range: SYS_PON_PORT_MAX < uplink_portId <= SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MAX.
int ts_sw_bcastGroup_uplink_member_add(int uplink_portId)
{
    int rv = 0;
    bcm_multicast_t bc_group = 0;
    int phy_portId;
    bcm_gport_t gport = 0;
    int encap_id = -1;
    
    bc_group = ts_sw_bcastGroup_get();
    phy_portId = if_panel_to_sw(uplink_portId);
    
    BCM_GPORT_LOCAL_SET(gport, phy_portId);

    rv = bcm_multicast_egress_add(TS_UNIT, bc_group, gport, encap_id);
    if(rv != 0){
        print_err("==>[Error] uplink_portId = %d, phy_portId = %d, rv = %d!", uplink_portId, phy_portId, rv);
        return rv;
    }

    return 0;
}


int sw_service_port_bcast_ds_init(bcm_port_t port)
{
    int rv = 0, idx = 0;
    int unit = 0;
    bcm_port_t phy_port = 0;
    bcm_gport_t guni = 0;
    bcm_multicast_t bc_group = 0;
    bcm_if_t encap_id = 0;
    uint8 igmp_flag = 0;
    bcm_vlan_t igmp_vlan;
    bcm_vlan_port_t vlan_port;

    bc_group = ts_sw_bcastGroup_get();

    phy_port = if_panel_to_sw(port);
    BCM_GPORT_LOCAL_SET(guni, phy_port);

    bcm_vlan_port_t_init(&vlan_port);

    vlan_port.criteria = BCM_VLAN_PORT_MATCH_PORT_PON_TUNNEL;
    vlan_port.flags = BCM_VLAN_PORT_WITH_ID;
    vlan_port.port = guni;
    vlan_port.vlan_port_id = VLAN_PORT_ID_MAX - SYS_PON_PORT_MAX - (SYS_PON_PORT_MAX-port);
    vlan_port.match_tunnel_value = BCAST_GEM_ID;

    rv = bcm_vlan_port_create(unit, &vlan_port);
    if(rv){
        fprintf(stderr, "==>%s():[Error] vlan_port_create fail, port = %d, rv = %d!\r\n", __func__, port, rv);
        return rv;
    }
    rv = bcm_multicast_vlan_encap_get(unit, bc_group, guni, vlan_port.vlan_port_id, &encap_id);
    if(rv){
        fprintf(stderr, "==>%s():[Error] vlan_encap_get fail, port = %d, rv = %d!\r\n", __func__, port, rv);
        return rv;
    }
    rv = bcm_multicast_egress_add(unit, bc_group, guni, encap_id);
    if(rv){
        fprintf(stderr, "==>%s():[Error] multicast_egress_add fail, port = %d, rv = %d!\r\n", __func__, port, rv);
        return rv;
    }

    idx = port-1;
    //g_vport_bcast[idx].vport_id 	= vlan_port.vlan_port_id;
    g_vport_bcast[idx].pon_id 		= port;
    //g_vport_bcast[idx].bc_group 	= bc_group;
    //g_vport_bcast[idx].encap_id 	= encap_id;

    return RT_OK;
}

#endif  //ended of mandy @20190528

#if 0   //modified by mandy @20190524
int sw_service_port_mcast_ds_init(bcm_port_t port)
{
	int rv = 0, idx = 0, portid;
	int unit = 0;
	bcm_port_t phy_port = 0;
	bcm_gport_t guni = 0;
	bcm_multicast_t bc_group = 0;
	bcm_if_t encap_id = 0;
	uint8 igmp_flag = 0;
	bcm_vlan_t igmp_vlan;
	bcm_vlan_port_t vlan_port;
	uint8 stripmc[32] = {0}; 
	
	/*handle multicast packet for down streams*/
	phy_port = if_panel_to_sw(port);
	BCM_GPORT_LOCAL_SET(guni, phy_port);
	
	rv = bcm_multicast_create(unit, BCM_MULTICAST_TYPE_VLAN, &bc_group);
	if(rv)
		print_err("Create multicast failed.(%d)", rv);

	/*Create Vlan port*/
	bcm_vlan_port_t_init(&vlan_port);

	vlan_port.criteria = BCM_VLAN_PORT_MATCH_PORT_PON_TUNNEL;
	vlan_port.flags = BCM_VLAN_PORT_WITH_ID;
	vlan_port.port = guni;
	vlan_port.vlan_port_id = VLAN_PORT_ID_MAX - (SYS_PON_PORT_MAX - port);
	vlan_port.match_tunnel_value = MCAST_GEM_ID;
	
	rv = bcm_vlan_port_destroy(unit, vlan_port.vlan_port_id);		
	rv = bcm_vlan_port_create(unit, &vlan_port);
	if(rv){
		print_err("Create vlan port failed.(%d)", rv);
		return RT_ERR;
	}
	
	rv = bcm_multicast_vlan_encap_get(unit, bc_group, guni, vlan_port.vlan_port_id, &encap_id);
	if(rv){
		print_err("Get multicast vlan encap get failed.(%d)", rv);
		return RT_ERR;
	}
	
	rv = bcm_multicast_egress_add(unit, bc_group, guni, encap_id);
	if(rv){
		print_err("Multicast action egress add failed.(%d)", rv);
		return RT_ERR;
	}

	idx = port-1;
	g_vport_igmp[idx].vport_id 	= vlan_port.vlan_port_id;
	g_vport_igmp[idx].pon_id 		= port;
	g_vport_igmp[idx].bc_group 	= bc_group;
	g_vport_igmp[idx].encap_id 	= encap_id;

	/*don't check VLAN in downstream from PON1-16*/
	rv = bcm_port_vlan_member_set(0, phy_port, 0x00);

	return RT_OK;
}
#else
int sw_service_port_mcast_ds_init(bcm_port_t port)
{
    int rv = 0, idx = 0, portid;
    int unit = 0;
    bcm_port_t phy_port = 0;
    bcm_gport_t guni = 0;
    bcm_vlan_port_t vlan_port;

    phy_port = if_panel_to_sw(port);
    BCM_GPORT_LOCAL_SET(guni, phy_port);

    bcm_vlan_port_t_init(&vlan_port);

    vlan_port.criteria = BCM_VLAN_PORT_MATCH_PORT_PON_TUNNEL;
    vlan_port.flags = BCM_VLAN_PORT_WITH_ID;
    vlan_port.port = guni;
    vlan_port.vlan_port_id = VLAN_PORT_ID_MAX - (SYS_PON_PORT_MAX - port);
    vlan_port.match_tunnel_value = MCAST_GEM_ID;

    rv = bcm_vlan_port_create(unit, &vlan_port);
    if(rv){
        fprintf(stderr, "==>%s():[Error] vlan_port_create fail, port = %d, rv = %d!\r\n", __func__, port, rv);
        return rv;
    }

    idx = port-1;
    g_vport_igmp[idx].vport_id = vlan_port.vlan_port_id;
    g_vport_igmp[idx].pon_id = port;

    /*don't check VLAN in downstream from PON1-16*/
    rv = bcm_port_vlan_member_set(0, phy_port, 0x00);

    return RT_OK;
}

#endif  //ended

/*int sw_service_port_untagged_egress_bcast_ds_init(bcm_port_t port)
{
    int unit = 0;
    int rv = 0;
    bcm_port_t phy_port = 0;
    bcm_gport_t guni = 0;
    bcm_vlan_action_set_t tagAction;
    bcm_vlan_action_set_t_init(&tagAction);

    phy_port = if_panel_to_sw(port);
    BCM_GPORT_LOCAL_SET(guni, phy_port);
  
    tagAction.ot_outer = bcmVlanActionReplace;
    tagAction.new_outer_vlan = GPON_OMCI_BROADCAST_GEMPORT;

    rv = bcm_vlan_translate_egress_action_add(unit, phy_port, PVID_DEFAULT, 0, &tagAction);
    if(rv){                                                                     
        fprintf(stderr, "==>%s():[Error] vlan_translate_egress_action_add fail, port = %d, rv = %d!\r\n", __func__, port, rv); 
        return rv;                                                              
    }            
 
    return RT_OK;
}
*/
void sw_service_port_cfg_show(void)
{
	int idx = 0;
	
	Foreach(idx, 0, 16)
	{
		PRINT_LOG(PRINT_VAL, "g_vport_bcast[%d]=0x%d pon_id=%d bc_group=0x%d encap_id=0x%d"
				, idx
				, g_vport_bcast[idx].vport_id
				, g_vport_bcast[idx].pon_id
				, g_vport_bcast[idx].bc_group
				, g_vport_bcast[idx].encap_id);

	}

	PRINT_LOG(PRINT_VAL, " ");

	Foreach(idx, 0, 16)
	{
		PRINT_LOG(PRINT_VAL, "g_vport_igmp[%d]=%d pon_id=%d bc_group=0x%d encap_id=0x%d"
				, idx
				, g_vport_igmp[idx].vport_id
				, g_vport_igmp[idx].pon_id
				, g_vport_igmp[idx].bc_group
				, g_vport_igmp[idx].encap_id);

	}

}

int sw_service_port_init(void)
{
	int idx = 0, rv = 0;
	bcm_port_t pon_port = 0;
	char stripmc[128] = {0};
	int portId;
    
	for(idx = V_PORT_MIN; idx < V_PORT_MAX;idx++)
	{			
		memset(&g_Vport[idx], 0x00, sizeof(sw_service_port_tbl_t));
		g_Vport[idx].id					= -1;
		g_Vport[idx].flag 			= -1;
		g_Vport[idx].gport 			= -1;
		g_Vport[idx].gem_idx 		= -1;
		g_Vport[idx].gemport_id = -1;
		g_Vport[idx].pon_id 		= -1;
		g_Vport[idx].onu_id 		= -1;
		g_Vport[idx].vlan 			= 0;
		g_Vport[idx].cvlan 			= 0;
		g_Vport[idx].svlan 			= 0;
		g_Vport[idx].bc_group		= 0;
		g_Vport[idx].encap_id		= 0;
		
	}

    ts_sw_cosq_init();

    #if 0   //modified by mandy @20190528
	/*VP(4093) downstreams pon port 1-16 for broadcast*/
	memset(&g_vport_bcast, 0x00, sizeof(g_vport_bcast));
	for(pon_port=SYS_PON_PORT_MIN;pon_port<=SYS_PON_PORT_MAX;pon_port++){
		sw_service_port_bcast_ds_init(pon_port);
	}

	/*VP(4095) downstreams pon port 1-16 for igmp*/
	memset(&g_vport_igmp, 0x00, sizeof(g_vport_igmp));
	for(pon_port=SYS_PON_PORT_MIN;pon_port<=SYS_PON_PORT_MAX;pon_port++){
		sw_service_port_mcast_ds_init(pon_port);
	}
    #else
    ts_sw_bcastGroup_create();  

    memset(&g_vport_bcast, 0x00, sizeof(g_vport_bcast));
    memset(&g_vport_igmp, 0x00, sizeof(g_vport_igmp));
    ForeachAllPort(portId)
    {
        if(portId <= SYS_PON_PORT_MAX){ //pon port
            sw_service_port_bcast_ds_init(portId);
            sw_service_port_mcast_ds_init(portId);
           /* sw_service_port_untagged_egress_bcast_ds_init(portId);*/
        }
        else if(portId <= (SYS_PON_PORT_MAX+SYS_UPLINK_PORT_MAX)){  //uplink port
            ts_sw_bcastGroup_uplink_member_add(portId);
        }
    }
    #endif  //ended of by mandy @20190528

	
	/*V4|V6 IPMC enable*/
	memset(stripmc, 0x00, sizeof(stripmc));
	snprintf(stripmc, sizeof(stripmc), "%s %s %d %d %s"
			, "modify"
			, "port", 1, 40
			, "v4ipmc_enable=0 v6ipmc_enable=0");
	
	PRINT_LOG(PRINT_VAL, "stripmc=%s", stripmc);
	sh_process_command(0, stripmc);
	//sw_service_port_cfg_show();
	
  return RT_OK;

}

/*
**packet(bcast,uncast) don't forward to the src-port
**eg PON1 recived don't forward to itself again
*/
int sw_bcast_uncast_forward_src_port_except(void)
{
	int rv = 0, v = 0;
	int unit = 0;
	bcm_port_t portid, phy_port = 0;
	bcm_port_t ing_port, egr_port = 0;
	uint32 flags = 0;
	
	Foreach(v, SYS_PON_PORT_MIN, SYS_PON_PORT_MAX + 1)
	{
		phy_port = if_panel_to_sw(v);
		ing_port = phy_port;
		egr_port = phy_port;
        #if 0   //modified by mandy @20190601
		rv = bcm_port_flood_block_get(unit, ing_port, egr_port, &flags);
		if(rv){
			print_err("port block get failed.");
		}
		
		if(flags != 1){
			flags = 1;
			rv = bcm_port_flood_block_set(unit, ing_port, egr_port, flags);
			if(rv){
				print_err("port block set failed.");
			}
		}
        #else
        rv = bcm_port_flood_block_set(unit, ing_port, egr_port, -1U);   //block all, include:bcast/unknown unicast/unknown mc.
        if(rv != 0){
            fprintf(stderr,"==>[Error] flood_block_set fail, pon_id = %d, phy_port = %d, rv = %d!", v, phy_port, rv);
        }
        #endif  //ended

	}
	
	return rv;
}

LIST_HEAD(Bridges);

int sw_mstp_param_init(void){

   printf("Entering %s %d\n", __func__, __LINE__);
   BITMAP_T  mstp_ports;
   Port_t *prt, *nxt;
   int j,iii,port_index;
   bridge_t *br = calloc(1, sizeof(*br));
   mac_addr mac_mst;
   memset(&mac_mst, 0x00, sizeof(MAC_ADDR_SIZE));
   memcpy(&mac_mst, &g_switch_data.bcm0, MAC_ADDR_SIZE);

    if(!br){
        printf("Entering %s %d ",__func__,__LINE__);
        return 0;
     }
    strcpy(br->sysdeps.name, "OLT_BRIDGE");
    memcpy(br->sysdeps.macaddr,&mac_mst,MAC_ADDR_SIZE);

  for (j = 0; j < MAC_ADDR_SIZE; j++) {
    printf("%02x", br->sysdeps.macaddr[j]);
    if (j < MAC_ADDR_SIZE - 1) {
        printf(":");
    }
 }
 printf("\n");


    if(!MSTP_IN_bridge_create(br, br->sysdeps.macaddr))
    {
       printf("Entering %s %d ",__func__,__LINE__);
        free(br);
        return 0;
    }
    list_add_tail(&br->list, &Bridges);

    MSTP_IN_set_bridge_address(br, br->sysdeps.macaddr);
    MSTP_IN_set_bridge_enable(br, true);

   BitmapClear(&mstp_ports);
  int  number = SYS_UPLINK_PORT_MAX;
    for (iii = 1; iii <= number; iii++) {
        BitmapSetBit(&mstp_ports, iii - 1);
     }

    for (port_index = 1; port_index <= 6; port_index++) {
    if (BitmapGetBit(&mstp_ports, (port_index - 1))) {
        if(NULL != find_if(br,port_index)){
                continue;
          }
        if(NULL == (prt = create_if(br, port_index)))
           {
                continue;
          }
        set_if_up(prt,true);


    }
  }

 // MSTP_IN_one_second(br);

  return 0;
}

int get_port_flag (int port_id)
{
	if (port_id <= SYS_SW_GE_PORT_MAX)
		return gflag_ge[port_id];
	else {
		return gflag_xge[port_id];
	}
}

int set_port_flag(int port_id, int flag){
    if(flag == 0){
        if(port_id <= SYS_SW_GE_PORT_MAX){
            gflag_ge[port_id] = 0;
        }
        else{
            gflag_xge[port_id] = 0;
        }
    }
    if(flag == 1){
        if(port_id <= SYS_SW_GE_PORT_MAX){
            gflag_ge[port_id] = 1;
        }
        else{
            gflag_xge[port_id] = 1;
        }
    }
}

void initial_portstatus(void){
    int port_id = 0,link_status = 0;
    bcm_port_t phy_port = 0;
 
    for (port_id = 1; port_id <= SYS_SW_GE_PORT_MAX; port_id++) {
         link_status=0;
         phy_port = geif_panel_to_sw(port_id);
         bcm_port_link_status_get(0, phy_port, &link_status);
        
         if (gflag_ge[port_id] == 0) {
             if (link_status == 0) {
                 push_event_alarm_switch(ALARM_ID_SWITCH_PORT_LNK_DW, ALARM_GE_MASK, port_id);
                 gflag_ge[port_id] = 1;
             } else if (link_status == 1) {
                 push_event_alarm_switch(ALARM_ID_SWITCH_PORT_LNK_UP, ALARM_GE_MASK, port_id);
             }
         }
     }

     for (port_id = 1; port_id <= SYS_SW_XGE_PORT_MAX; port_id++) {
         link_status = 0;
         phy_port = xgeif_panel_to_sw(port_id);
         bcm_port_link_status_get(0, phy_port, &link_status);

         if (gflag_xge[port_id] == 0) {
             if (link_status == 0) {
                push_event_alarm_switch(ALARM_ID_SWITCH_PORT_LNK_DW, ALARM_XGE_MASK, port_id);
                gflag_xge[port_id] = 1;
             } else if (link_status == 1) {
                push_event_alarm_switch(ALARM_ID_SWITCH_PORT_LNK_UP, ALARM_XGE_MASK, port_id);
             }
         }
     }
}

int switch_app_init(void)
{
	char *name="ddddd";
	short rc = 0;
	bcm_pbmp_t pbmp;
	int sw_init_completed;
	UINT16 count = 0;
	int link_status = 0, port_id = 0;
	bcm_port_t phy_port = 0;
        struct sysinfo info = {0};	
        #if 0
	//return 0;
	#ifdef TSCH_TS8010  //modified by lhua @20181015
	printf("start ts8010 switch app ........ \r\n");
	#elif TSCH_TS8008
	printf("start ts8008 switch app ........ \r\n");
	#else    //default ts8008 config
	printf("start ts8008+ switch app ........ \r\n");
	#endif
	#else
	printf("start switch app ........ \r\n");
	#endif
	printf("start switch app ........ \r\n");
	
	//zlog_default = openzlog ("switch", ZLOG_SWITCH, 0, LOG_DAEMON);     //open by YCM @20180807

#ifdef PON_4_SUPPORT
    initialize_ports_for_TS8004();
#endif

    ipcc_init_log(MODULE_SWITCH, 0, LOG_ERR, LOG_DEST_STDOUT|LOG_DEST_FILE);
	signal(SIGTERM, SIG_IGN);
	signal(SIGINT, SIG_IGN);


	memset(&pbmp,0,sizeof(bcm_pbmp_t));
	ipcc_init(MODULE_SWITCH, "switch application", switch_msg_process);

	//QUICKTURN

	//sh_process_command(0, "rtc sync");
	//print_debug("sw_pon_manage_port_knet_filter_init");
	
	bcm_switch_port_cfg_init(); 
    sw_vlan_inband_phy_if_mac_set();    //added by mandy @20190611
	switch_init();
	switch_led_init();
	//Modified by King Zhu@20180713 for PON port no link-up.
	//switch_pon_port_init();

	pbmp.pbits[0] = 0x01;
	pbmp.pbits[1] = 0x00;
	rc = bcm_vlan_port_remove(0, 1, pbmp);
	//print_debug("over remove vlan(%d) %d", 1, rc);

	cs8022_manage_interface_init();
#if 0   //masked by mandy @20190611
	//sw_ospf_pkt_init();
	
	sw_tcp_socket_server_init();
	/*ospf pthread create*/
	//sw_ospf_thread_create();
#endif  //ended

	switch_hardware_init();

	//sw_rstp_param_init();
    sw_mstp_param_init();
    ts_sw_stp_packet_to_api();
    mstp_thread();
	switch_port_isolate();
	ipc_subcriber_event(PUSH_EVENT_PON_LOS_ALARM_EVENT);    //added by YCM @20160630
	sw_init_completed = 0;

    sw_core_acl_init();

    /*added by mandy @20190517*/
    sw_ip_static_route_init();
    /*ended*/

	igmp_process_init();

	mld_process_init();//Add by Vincent@20190808 for IPV6 MLD

	pon_ge_xge_tpid_init();
	switch_acl_global_init();
	switch_Dos_Attack_init();
    sw_pppoe_relay_start(); //Add by sammy@2018/12/3 for L3 pppoe relay
	sw_packet_pro_to_cpu_init();
	//sw_knet_netif_filter_vlan_init();
	sw_l3_param_init();
	sw_app_l2_l3_init();
	sw_acl_param_init();
	
	/*Init Virtual Port param*/
	sw_service_port_init();
	/** Commented as port isolation feature is disabled by default */
	//sw_bcast_uncast_forward_src_port_except();
	
	ts_sw_dhcp_init();

    /*added by mandy @20190430*/
    sw_vlan_inband_init();
    ts_sw_arpTable_init();
    /*ended*/

	/* Added by Anthony@20190907 for IPv6 static route */
	ts_sw_neighborSolicitation_init();
	/* End */

    sw_msg_q_init();    //added by mandy @20190702
    sw_ospf_init();
    sw_rip_init();
    sw_ripng_init();
    sw_ospfv3_init();
    //ts_sw_lacp_packet_to_api();

		
    /* Added by sammy@2019-06-28 */            
    sw_loopback_detection_init();
    /* Ended */

    //Added by sammy@20190918
    sw_lacp_init();
    sw_inoutoctet_init();
    inoutoctet_init();

    sw_port_statistic_init();

	//Added by Anthony@20191022 for DHCPv6
	sw_dhcpv6_relay_init();
	ts_sw_dhcpv4_init();
	//sw_port_vlan_translate_key_set();

//	sw_pkt_ospfToCpu(); //masked by mandy @20190611

	#ifndef USE_NEW_LICENSE  //added by mandy @20201009
	/* Added by Anthony@20190315 for OLT license */
	ipc_subcriber_event(PUSH_EVENT_LICENSE_EXPIRED);
	ipc_subcriber_event(PUSH_EVENT_LICENSE_UPDATED);
    #endif
    //ipc_subcriber_event(PUSH_EVENT_FEATURE_DIS_FLAG);
    ipc_subcriber_event(PUSH_EVENT_LICENSE_STATUS_UPDATE);
    
    ipc_push_event(PUSH_EVENT_SWITCH_INIT_COMPLETE, &sw_init_completed,sizeof(int));

	TELL_MONITOR("bcm.user");

#if 1
	sleep(4);
        initial_portstatus();
	count = 0;
	while(1){
		 #if 0   //modified by mandy @20190508
		//PRINT_LOG(PRINT_VAL, "Get GE link state start...");
		/*reset PHY(GE), if speed is TRUE and link down*/		
		//sw_ge_fiber_mode_loop_link_down();
			
		time_wait(TIME_DELAY_10S);
		#else
		 if(count >= 10){
			 count = 0;
			 //sw_ge_fiber_mode_loop_link_down();
		 }
		 
		 ts_arpTable_aging();
		 
		 sleep(1);
		 count++;
		#endif	//ended
                
                sysinfo(&info);
		for(port_id = 1; port_id <= SYS_SW_GE_PORT_MAX; port_id++){
		 
                    link_status = 0;
			int panel_port = PANEL_GE(port_id);
	
		    phy_port = geif_panel_to_sw(port_id);
		    bcm_port_link_status_get(0, phy_port, &link_status);
                      time_t now = info.uptime; 
                     			
		    if (link_status) {
			    if (!g_prev_link_status[panel_port] || g_last_up_ts[panel_port] == 0 || g_last_up_ts[panel_port] > now) {
			    g_last_up_ts[panel_port] = now;
			    }
           
		    } else {
			    g_last_up_ts[panel_port] = 0;
		    }

		    if(g_prev_link_status[panel_port] == 1 && link_status == 0){
			port_flap_count[port_id] ++;
		    }
		    g_prev_link_status[panel_port] = link_status;	
		    if( 0 == gflag_ge[port_id] && 0 == link_status ){
			push_event_alarm_switch(ALARM_ID_SWITCH_PORT_LNK_DW, ALARM_GE_MASK, port_id);
                	gflag_ge[port_id] = 1;
            	    }
		    else if( 1 == gflag_ge[port_id] && 1 == link_status ){
                    push_event_alarm_switch(ALARM_ID_SWITCH_PORT_LNK_UP, ALARM_GE_MASK, port_id);
                	gflag_ge[port_id] = 0;
            	    }
		    time_wait(TIME_DELAY_100MS);
		}
		for(port_id = 1; port_id <= SYS_SW_XGE_PORT_MAX; port_id++){
		    link_status = 0;
		    /*get XGE linkstate*/
			int panel_port = PANEL_XGE(port_id);
		    phy_port = xgeif_panel_to_sw(port_id);
		    bcm_port_link_status_get(0, phy_port, &link_status);
		        
			time_t now = info.uptime;
                    if (link_status) {
                            if (!g_prev_link_status[panel_port] || g_last_up_ts[panel_port] == 0 || g_last_up_ts[panel_port] > now) {
                                    g_last_up_ts[panel_port] = now;
                            }
                    } else {
                            g_last_up_ts[panel_port] = 0;
                    }
		    if(g_prev_link_status[panel_port] == 1 && link_status == 0){
                        port_flap_count[port_id+SYS_SW_GE_PORT_MAX] ++;
                    }
                    g_prev_link_status[panel_port] = link_status;
		  
		    if( 0 == gflag_xge[port_id] && 0 == link_status ){
                	push_event_alarm_switch(ALARM_ID_SWITCH_PORT_LNK_DW, ALARM_XGE_MASK, port_id);
                	gflag_xge[port_id] = 1;
            	    }
		    else if( 1 == gflag_xge[port_id] && 1 == link_status ){
                        push_event_alarm_switch(ALARM_ID_SWITCH_PORT_LNK_UP, ALARM_XGE_MASK, port_id);
                	gflag_xge[port_id] = 0;
            	    }
		    time_wait(TIME_DELAY_100MS);
		}
	};
#endif /* 0 */

	return RT_OK;
}


















