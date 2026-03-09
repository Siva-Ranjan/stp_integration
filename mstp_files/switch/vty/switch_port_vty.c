/*
 * FileName:		 -switch_port_vty.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *		set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:		   King Zhu,  Date: 2018-03-20
 * 
 */

#include <zebra.h>
#include <thread.h>
#include <command.h>
#include <global.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

#include <app_types.h>
#include <port_parse.h>
#include <cmd_help.h>
#include <switch_err.h>
#include <vty_switch_err.h>
#include <app_global.h>

#include <err.h>
#include <pon_config.h>
#include <pon_onu_cmd.h>

#include <switch_cmd.h>
#include <sw_port_debug.h>
#include <switch.h>
#include <ts_cli_parsing.h>
#include <tsapp_macros.h>
#include <dhcp/inet.h>
#include <sw_dhcpv4.h>
#include <dhcp/ts_dhcpGlobal.h>
#include <vty.h>
#include <sw_port.h>
#include <gpon_olt.h>
//#include <pon_onu_cmd.h>
#define PORT_ID_10  10
#define PORT_ID_MIN 1

#include <sw_bound.h>
#define FILENAME "/tmp/ratepkt.tmp"

#define MAX_LINE_LENGTH 256
#define is_pon_port(p)  ((p) <= SYS_PON_PORT_MAX)

struct thread_master *master;

int dscp_arr[64];

int queue_scheduler_mode;

int queue_scheduler_cosmap;

queue_scheduler_cosmap = 0;

queue_scheduler_mode = 0;

#define MIN_SW_PORTS 1
#define MAX_SW_PORTS 4
#define VLAN_802_1Q 0x8100
#define VLAN_802_1_AD 0x88A8

#ifndef USE_NEW_LICENSE  //added by mandy @20201009
extern int g_license_expired;
#endif
DEFUN (vty_interface_ge_range,
       vty_interface_ge_cmd_range,
       "interface range ge from SLOT_ID/PORT_ID  to ge  SLOT_ID/PORT_ID",
        CMD_INTERFACE_STR 
	CMD_RANGE_STR
        CMD_GE_INF 
	CMD_FROM_STR
        CMD_GE_SLOT_PORT_ID
	CMD_TO_STR
	CMD_GE_INF
        CMD_GE_SLOT_PORT_ID)
{
          bcm_port_t ge_id = 0;
          bcm_port_t ge_id_e = 0;
          bcm_port_t ge_id_s = 0;
          bcm_port_t slot_id = 0;
          bcm_port_t slot_id_e = 0;
          bcm_port_t slot_id_s = 0;
          uint8 str_port[4] = {0},str_port_t[4] = {0};
          int len = strlen(argv[0]);
          uint8 *ptr = NULL;
                                                                                       
          ptr = strchr(argv[0], '/');

          if(ptr == NULL){
                  vty_out(vty, "  Error, it's should be 0/1-4.%s", VTY_NEWLINE); 
                  return CMD_SUCCESS;   
         } 
          
           if(len > 3){
                    vty_out(vty, "  Error, it's too long, should be 0/1-4.%s", VTY_NEWLINE);
                    return CMD_SUCCESS;
         }
          
           if(len < 3){
                    vty_out(vty, "  Error, it's too short, should be 0/1-4.%s", VTY_NEWLINE);
                    return CMD_SUCCESS; 
         }                          
                                   
         memcpy(str_port, argv[0], len);
                
         ptr = strchr(argv[1], '/');
        
         if(ptr == NULL){ 
                   vty_out(vty, "  Error, it's should be 0/1-4.%s", VTY_NEWLINE);
                   return CMD_SUCCESS;
         }                    
            
           if(len > 3){
                    vty_out(vty, "  Error, it's too long, should be 0/1-4.%s", VTY_NEWLINE);
                    return CMD_SUCCESS;
         }
        
           if(len < 3){
                    vty_out(vty, "  Error, it's too short, should be 0/1-4.%s", VTY_NEWLINE);
                    return CMD_SUCCESS;       
         }
           
         memcpy(str_port_t, argv[1], len);                                
         VTY_SLOT_GE_FORMAT_PARSE(slot_id_s, ge_id_s, str_port);
         VTY_SLOT_GE_FORMAT_PARSE(slot_id_e, ge_id_e, str_port_t);
        PRINT_LOG(PRINT_VAL, "ge_id:%d", ge_id);
         
          if(ge_id_s >= ge_id_e){
             vty_out(vty, "  Error, Range value should be in a ascending order and should not be same always. %s", VTY_NEWLINE);
                   return CMD_SUCCESS;
          } 
          vty->node = GE_MULTI_NODE;
          vty->env.device_id = slot_id_s;
          vty->env.ge_id_s = ge_id_s;
          vty->env.device_id = slot_id_e;
          vty->env.ge_id_e = ge_id_e;
            
    return CMD_SUCCESS;
    } 
   
DEFUN (vty_interface_trunk,
     vty_interface_trunk_cmd,
     "interface trunk SLOT_ID/PORT_ID",
     //"interface ge "CMD_GE_PORT_STR,
     CMD_INTERFACE_STR
     CMD_TRUNK_INF
     CMD_GE_SLOT_PORT_ID)
     //CMD_GE_PORT_ID)
{
	bcm_port_t trunk_id = 0;
	bcm_port_t slot_id = 0;	
	uint8 str_port[4] = {0};	
	int len = strlen(argv[0]);	
	uint8 *ptr = NULL;	

	ptr = strchr(argv[0], '/');
	if(ptr == NULL){
		vty_out(vty, "  Error, it's should be 0/1-6.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	if(len > 3){
		vty_out(vty, "  Error, it's too long, should be 0/1-6.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	if(len < 3){
		vty_out(vty, "  Error, it's too short, should be 0/1-6.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	memcpy(str_port, argv[0], len);
	VTY_SLOT_TRUNK_FORMAT_PARSE(slot_id, trunk_id, str_port);
	PRINT_LOG(PRINT_VAL, "trunk_id:%d", trunk_id);

	vty->node = TRUNK_NODE;	
	vty->env.device_id = slot_id;
	vty->env.trunk_port_id = trunk_id;

	return CMD_SUCCESS;
}  

DEFUN (vty_interface_ge,
     vty_interface_ge_cmd,
     "interface ge SLOT_ID/PORT_ID",
     //"interface ge "CMD_GE_PORT_STR,
     CMD_INTERFACE_STR
     CMD_GE_INF
     CMD_GE_SLOT_PORT_ID)
     //CMD_GE_PORT_ID)
{
	bcm_port_t ge_id = 0;
	bcm_port_t slot_id = 0;	
	uint8 str_port[4] = {0};	
	int len = strlen(argv[0]);	
	uint8 *ptr = NULL;	

	ptr = strchr(argv[0], '/');
	if(ptr == NULL){
		vty_out(vty, "  Error, it's should be 0/1-4.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	if(len > 3){
		vty_out(vty, "  Error, it's too long, should be 0/1-4.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	if(len < 3){
		vty_out(vty, "  Error, it's too short, should be 0/1-4.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	memcpy(str_port, argv[0], len);
	VTY_SLOT_GE_FORMAT_PARSE(slot_id, ge_id, str_port);
	PRINT_LOG(PRINT_VAL, "ge_id:%d", ge_id);

	vty->node = GE_NODE;	
	vty->env.device_id = slot_id;
	vty->env.ge_port_id = ge_id;

	return CMD_SUCCESS;
}  

int identify_node_to_set_port_bit(u32_t *port, struct vty *vty, oltport *pbmp)
{
    oltport pbmp_tmp;
    pbmp_tmp = *pbmp;
    if(GE_NODE == vty->node || GE_MULTI_NODE == vty->node){
        *port = geport_to_index(vty->env.ge_port_id);
 	 set_geport_bit(vty->env.ge_port_id,pbmp_tmp);
        *pbmp = pbmp_tmp;
    }else if(GPON_OLT_NODE == vty->node || GPON_MULTI_NODE == vty->node){
        *port = ponport_to_index(vty->env.pon_port_id);
        set_ponport_bit(vty->env.pon_port_id,pbmp_tmp);
        *pbmp = pbmp_tmp;
    }
#ifdef XGE_SUPPORT
    else if(XGE_NODE == vty->node || XGE_MULTI_NODE  == vty->node){
        *port = xgeport_to_index(vty->env.xge_port_id);
        set_xgeport_bit(vty->env.xge_port_id,pbmp_tmp);
        *pbmp = pbmp_tmp;
    }
#endif
return 0;
}
	 

DEFUN (
	vty_port_statistic_clear,
	vty_port_statistic_clear_cmd,
  "port statistic clear",
  "Port configuration.\n"
  "Port statistic configuration.\n"
  "Port statistic clear.\n")
{

	int rv = RT_OK;
	u32_t port_id, port;
	oltport pbmp;
	sw_port_config_msg msg;
	//bcm_stat_clear

	identify_node_to_set_port_bit(&port, vty, &pbmp);

	msg.port_id = port;
        

	PRINT_LOG(PRINT_VAL, "%d", msg.port_id);
	rv = sw_bsp_port_counters_clear(pbmp, &msg);
	if(rv){
        if(GPON_MULTI_NODE == vty->node){
            vty_out(vty, "PON:%d Clear port statistic failed type[%d] %s",port, rv, VTY_NEWLINE);
        }
        else if(GE_MULTI_NODE == vty->node){
            vty_out(vty, "GE:%d Clear port statistic failed type[%d] %s",port-SYS_PON_PORT_MAX, rv, VTY_NEWLINE);
        }
        else if(XGE_MULTI_NODE == vty->node){
            vty_out(vty, "XGE:%d Clear port statistic failed type[%d] %s",port-(SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX), rv, VTY_NEWLINE);
        }else{
		    vty_out(vty, "Clear port statistic failed type[%d] %s", rv, VTY_NEWLINE);
        }
	}

}

DEFUN (
    vty_port_statistic_clear_range,
    vty_port_statistic_clear_range_cmd,
  "port statistic clear",
  "Port configuration.\n"
  "Port statistic configuration.\n"
  "Port statistic clear.\n")

{
    int port_id = 0;
    if(GPON_MULTI_NODE == vty->node){
        for(port_id = vty->env.pon_id_s; port_id <= vty->env.pon_id_e; port_id++){
             vty->env.pon_port_id = port_id;
             vty_port_statistic_clear(self, vty, argc, argv);
        }
    }else if(GE_MULTI_NODE == vty->node){
        for(port_id = vty->env.ge_id_s; port_id <= vty->env.ge_id_e; port_id++){
             vty->env.ge_port_id = port_id;
             vty_port_statistic_clear(self, vty, argc, argv);
        }
    }
    #ifdef XGE_SUPPORT
    else if(XGE_MULTI_NODE == vty->node){
        for(port_id = vty->env.xge_id_s; port_id <= vty->env.xge_id_e; port_id++){
             vty->env.xge_port_id = port_id;
             vty_port_statistic_clear(self, vty, argc, argv);
        }
    }
    #endif
    return CMD_SUCCESS;

}

#if 0
unsigned long long extractLastNumber(const char line[]) 
{

    unsigned long long lastNumber = 0;

    char *semicolon_pos = strstr(line, ":");
    if (semicolon_pos == NULL) {
	    perror("Semicolon not found in the string.\n");
	    return 1;
    }
    semicolon_pos++;
    char *newline_ptr = strchr(semicolon_pos, '\n');
    if (newline_ptr != NULL) {
        // Calculate the length of the substring
        size_t substring_length = newline_ptr - semicolon_pos;
        char substring[substring_length];
        strncpy(substring, semicolon_pos, substring_length);
        substring[substring_length] = '\0';
        lastNumber = atoi(substring);
        return lastNumber;
    }
}
#endif

unsigned long long extractLastNumber(const char line[]) {
	char *colon_pos = strchr(line, ':');
	if (!colon_pos) {
		perror("Colon not found in the string.\n");
		return 0;
	}
	colon_pos++;
	return strtoull(colon_pos, NULL, 10);
}

	static PORT_STATUS_t
get_eth_link_state(uint32_t port_id,int index)
{
	sw_port_attr *attr;
	sw_port_config_msg msg;
	oltport pbmp;
	memset(&msg, 0, sizeof(msg));
	clear_oltport(pbmp);
	set_port_bit_by_index(port_id, &pbmp);
	msg.port_id = port_id;
	if (sw_bsp_get_port_attr(pbmp, &msg) != RT_OK)
		return PORT_STATUS_LINK_DOWN;

	attr = (sw_port_attr *)msg.msg;

	return (attr[port_id].link_status == PORT_STATUS_LINK_UP) ? PORT_STATUS_LINK_UP : PORT_STATUS_LINK_DOWN;
}

	static PORT_STATUS_t
get_pon_link_state(uint32_t port_id)
{
	gpon_plat_msg msg = {0};
	gpon_olt_port_state_t *p;
	uint32_t pon_id = port_id - 1;

	if (bsp_gpon_olt_show_port_state_link(&msg) != CMD_SUCCESS)
		return PORT_STATUS_LINK_DOWN;

	p = (gpon_olt_port_state_t *)&msg;
	if (p[pon_id].state == TRUE)
		return PORT_STATUS_LINK_UP;

	return PORT_STATUS_LINK_DOWN;

}


	static const char *
link_state_str(PORT_STATUS_t st)
{
	return (st == PORT_STATUS_LINK_UP) ? "up" : "down";
}

	static port_type
get_port_type(uint32_t port_id)
{
	print_debug("Port id = %d",port_id);
	if (port_id <= PON_PORT_MAX){
		return PON_PORT_TYPE;
	}
	if (port_id <= (PON_PORT_MAX + GE_PORT_MAX)){
		return GE_PORT_TYPE;
	}

	if (port_id <= (PON_PORT_MAX + GE_PORT_MAX + XGE_PORT_MAX)){
		return XGE_PORT_TYPE;
	}
	return PORT_TYPE_UNKNOWN;
}

	static PORT_STATUS_t
get_link_state(uint32_t port_id, int index)
{
	switch (get_port_type(port_id)) {

		case PON_PORT_TYPE:
			return get_pon_link_state(port_id);

		case GE_PORT_TYPE:	
		case XGE_PORT_TYPE:
			return get_eth_link_state(port_id,index);

		default:
			return PORT_STATUS_LINK_DOWN;
	}
}

void pon_poll_stop(struct vty *vty)
{
	struct pon_poll_ctx *ctx;

	if (!vty)
		return;

	ctx = vty->index;
	if (!ctx)
		return;

	ctx->stop = 1;
	 vty_out(vty, "Polling stopped%s", VTY_NEWLINE);
	/* Cancel timer safely */
	if (ctx->t_poll) {
		thread_cancel(ctx->t_poll);
		ctx->t_poll = NULL;
	}

	/* Restore terminal */
	vty_out(vty, "\033[?25h");

	/* Detach from vty */
	vty->index = NULL;

	free(ctx);
}


void set_port_bit_by_index(uint32_t index, oltport *pbmp)
{	
	oltport pbmp_tmp;
	pbmp_tmp = *pbmp;
	switch (get_port_type(index)) {
		case GE_PORT_TYPE:
			print_debug("GE Ports[index]= %d",index);
			set_geport_bit(index - PON_PORT_MAX,pbmp_tmp);
			*pbmp = pbmp_tmp;
			break;
		case PON_PORT_TYPE:
			print_debug("PON Ports[index]= %d",index);
			set_ponport_bit(index, pbmp_tmp);
			*pbmp = pbmp_tmp;
			break;
		case XGE_PORT_TYPE:
			print_debug("XGE Ports[index]= %d",index);
			set_xgeport_bit(index - PON_PORT_MAX - GE_PORT_MAX , pbmp_tmp);
			*pbmp = pbmp_tmp;
			break;
		default:
			break;
	}
}

	static void
panel_port_to_ifname(uint32_t port_id, char *buf, size_t len)
{
	/* PON ports */
	if (port_id <= PON_PORT_MAX) {
		snprintf(buf, len, "GPON: %u", port_id );
		return;
	}

	/* GE ports */
	if (port_id <= (PON_PORT_MAX + GE_PORT_MAX)) {
		snprintf(buf, len, "GE: %u",
				(port_id - PON_PORT_MAX));
		return;
	}

	/* XGE ports */
	if (port_id <= (PON_PORT_MAX + GE_PORT_MAX + XGE_PORT_MAX)) {
		snprintf(buf, len, "XGE: %u",
				(port_id - PON_PORT_MAX - GE_PORT_MAX));
		return;
	}

	snprintf(buf, len, "unk/%u", port_id);
}

int pon_poll_cb(struct thread *t)
{
    struct pon_poll_ctx *ctx = THREAD_ARG(t);
    port_octet *oct          = &ctx->oct;
    int need_free            = 0;
    int port_id              = 0;
    int rv                   = RT_OK;
    struct vty *vty;
    int i;
    char ifname[16];

    if (!ctx)
        return 0;

    ctx->t_poll = NULL;
    vty         = ctx->vty;

    if (!vty || vty->escape || vty->fd < 0) {
        if (!ctx->stop) {
            ctx->stop = 1;
            if (ctx->t_poll) {
                thread_cancel(ctx->t_poll);
                ctx->t_poll = NULL;
            }
            if (vty)
                vty_out(vty, "\033[?25h");

            if (vty && vty->index == ctx)
                vty->index = NULL;
            need_free = 1;
        }
        if (need_free)
            free(ctx);
        return rv;
    }

    vty->status = VTY_NORMAL;

    static char spinner[] = "|/-\\";
    vty_out(vty, "\033[%d;1H", ctx->spin_row);
    vty_out(vty, "Polling %c (ESC to stop)", spinner[ctx->spin_idx]);
    ctx->spin_idx = (ctx->spin_idx + 1) % 4;
    vty_out(vty, "\033[u");
    vty_out(vty, "\033[J");

    rv = sw_bsp_get_inoctet_outoctet_counters(oct);
    if(rv != RT_OK){
        vty_out(vty, "Port Utilization Get Failed.%s",VTY_NEWLINE);
        if(ctx != NULL) free(ctx);
        return rv;
    }

    for (i = 1; i <= MAX_PORTS_ALL; i++) {
        uint32_t port = i;
        PORT_STATUS_t link;
        const char *link_str;
        panel_port_to_ifname(port, ifname, sizeof(ifname));

        port_type ptype = get_port_type(port);

        if (ptype == GE_PORT_TYPE || ptype == XGE_PORT_TYPE) {
            link = oct->octet[i].link_status;
        } else {
            link = get_link_state(port, i);
        }
        link_str = link_state_str(link);

        if (link == PORT_STATUS_LINK_DOWN) {
            vty_out(vty,
                "%-8s %-10s %-18.2f %-18.2f %-16llu %-16llu%s",
                ifname, link_str,
                0.0, 0.0, 0ULL, 0ULL,
                VTY_NEWLINE);
            continue;
        }
        vty_out(vty,
            "%-8s %-10s %-18.2f %-18.2f %-16llu %-16llu%s",
            ifname, link_str,
            oct->octet[port].rx_util,
            oct->octet[port].tx_util,
            oct->octet[port].rx_bytes_sec,
            oct->octet[port].tx_bytes_sec,
            VTY_NEWLINE);
    }
    _vty_flush(vty);

resched:
    if (!ctx->stop &&
        ctx->vty &&
        ctx->vty->status != VTY_CLOSE &&
        ctx->vty->fd >= 0) {

        ctx->t_poll = thread_add_timer(
                        master,
                        pon_poll_cb,
                        ctx,
                        POLL_INTERVAL_SEC);
    }

    return rv;
}

DEFUN (show_vty_port_stat_poll,
		show_vty_port_stat_poll_cmd,
		"show stats",
		CMD_SHOW
		"Poll stats.\n")
{
	struct pon_poll_ctx *ctx;

	if (vty->index) {
		vty_out(vty, "Polling already running%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	ctx = calloc(1, sizeof(*ctx));
	if(!ctx){

		vty_out(vty, "Mem alloc failed %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	ctx->vty = vty;
	ctx->stop = 0;
	int i;
	ctx->port_count = 0;
	clear_oltport(ctx->pbmp);

	for (i = 1; i <= MAX_PORTS_ALL; i++) {
		ctx->ports[ctx->port_count++] = i;
		set_port_bit_by_index(ctx->ports[ctx->port_count - 1],&ctx->pbmp);   
		ctx->stat[i].prev_in = 0;
		ctx->stat[i].prev_out = 0;
	}

	ctx->vty->status = VTY_NORMAL;



	vty_out(vty, "\033[2J");
	vty_out(vty, "\033[H");
	vty_out(vty, "\033[?25l");
	ctx->spin_row = 1;
	ctx->spin_idx = 0;
	vty_out(vty, "Polling started %s", VTY_NEWLINE);
	vty_out(vty, "%s", VTY_NEWLINE);

	vty_out(vty,
			"Port Utilization Averages%s"
			"--------------------------------------------------------------------------------%s"
			"%-8s %-10s %-18s %-18s %-16s %-16s%s"
			"--------------------------------------------------------------------------------%s",
			VTY_NEWLINE,
			VTY_NEWLINE,
			"Port",
			"Link State",
			"RX BandWidth (%)",
			"TX BandWidth (%)",
			"RX Bytes/sec",
			"TX Bytes/sec",
			VTY_NEWLINE,
			VTY_NEWLINE
	       );
	vty_out(vty, "\033[s");
	_vty_flush(vty);
	ctx->t_poll = thread_add_timer(master, pon_poll_cb, ctx, POLL_INTERVAL_SEC);
	vty->index = ctx;

	return CMD_SUCCESS;
}

DEFUN (show_vty_port_stat_poll_stop,
       show_vty_port_stat_poll_stop_cmd,
       "show stats stop",
       CMD_SHOW
       "Stop polling\n")
{
    struct pon_poll_ctx *ctx = vty->index;

    if (!ctx  || !ctx->t_poll) {
        vty_out(vty, "No active polling session%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    
        thread_cancel(ctx->t_poll);
	ctx->t_poll = NULL;
	
   ctx->vty = NULL;
    vty->index = NULL;

    vty_out(vty, "Polling stopped%s", VTY_NEWLINE);

    free(ctx);
    vty->index = NULL;

    return CMD_SUCCESS;
}


DEFUN (show_vty_port_statistic,
     show_vty_port_statistic_cmd,
     "show statistic",
     CMD_SHOW
     "Port statistic.\n")
{
	u32_t port_id, port;
	int rv = RT_OK, i = 0, j = 0, k = 0;
	oltport pbmp;
	sw_port_config_msg msg;
	char *stat_name[] = SW_STAT_NAME_INITIALIZER;
	uint64_t rsv[46] = {0};
    char searchInOctet[MAX_LINE_LENGTH];
    char searchOctet[MAX_LINE_LENGTH];
    char searchLasttime[MAX_LINE_LENGTH];
    char searchLastseconds[MAX_LINE_LENGTH];
    unsigned long long lastNumber[3] = {0};
	double inrate,outrate;
	char line[MAX_LINE_LENGTH];
    unsigned long long file_time = 0;
    double  difference=0;

	clear_oltport(pbmp);

	identify_node_to_set_port_bit(&port, vty, &pbmp);

	vty_out(vty,"-----------------------------------------------%s",VTY_NEWLINE);

	if(GE_NODE == vty->node || GE_MULTI_NODE == vty->node){
		//vty_out(vty, "port	: GE%02d %d %s", port_id, msg.port_id, VTY_NEWLINE);
		vty_out(vty, "port	: GE%02d %s", vty->env.ge_port_id, VTY_NEWLINE);
	}else if(GPON_OLT_NODE == vty->node || GPON_MULTI_NODE == vty->node){
		//vty_out(vty, "port	: PON%02d %d %s", port_id, msg.port_id, VTY_NEWLINE);
		vty_out(vty, "port	: PON%02d %s", vty->env.pon_port_id, VTY_NEWLINE);
	}

#ifdef XGE_SUPPORT
	else if(XGE_NODE == vty->node || XGE_MULTI_NODE == vty->node){
		//vty_out(vty, "port	: XGE%02d %d %s", port_id, msg.port_id, VTY_NEWLINE);
		vty_out(vty, "port	: XGE%02d %s", vty->env.xge_port_id, VTY_NEWLINE);
	}
#endif
	msg.port_id = port;
	sprintf(searchInOctet,    "Port %d - Last Checkpoint In Octet in:", msg.port_id);
	sprintf(searchOctet,      "Port %d - Last Checkpoint In Octet:", msg.port_id);
	sprintf(searchLasttime,   "Port %d - Last Checkpoint In time:", msg.port_id);
    sprintf(searchLastseconds,"Port %d - Last Checkpoint In seconds:", msg.port_id);
	//PRINT_LOG(PRINT_VAL, "pbmp:0x%x msg.port_id:%d", pbmp.pbmp[0], msg.port_id);
	time_t current_time;
	for(i = 0;i < ValCount_first;i++){
		memset(msg.msg, 0x00, sizeof(msg.msg));
		sprintf(msg.msg, "%d", i);
		rv = sw_bsp_get_port_counters(pbmp, &msg);
		if(rv){
			SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
			PRINT_LOG("get port statistic failed type[%d]", i);
		}

		if(msg.rsv)
			rsv[i] = msg.rsv;
		else
			rsv[i] = 0;

	}

	for(i = IfInBroadcastPkts, j = i + 1;i < ValCount_end;i++, j++){
		memset(msg.msg, 0x00, sizeof(msg.msg));
		sprintf(msg.msg, "%d", i);
		rv = sw_bsp_get_port_counters(pbmp, &msg);
		if(rv){
			SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
			PRINT_LOG("get port statistic failed type[%d]", i);
		}

		if(msg.rsv)
			rsv[j] = msg.rsv;
		else
			rsv[j] = 0;

	}
	vty_out(vty,"-----------------------------------------------%s",VTY_NEWLINE);

	for(k = 0; k < 46; k++){
		vty_out(vty, "%-35s %s %8lld %s", stat_name[k], ":", rsv[k], VTY_NEWLINE);
	}

	char buffer[256];
	ssize_t bytes_read;
	// Open the file
	FILE* file  = fopen(FILENAME, "r");
	if (file == NULL) {
		perror("Error opening file");
		return CMD_SUCCESS;
	}
	int fd = fileno(file);
	if (flock(fd, LOCK_EX) == -1) {
		perror("Error acquiring lock");
		close(file);
		return  CMD_SUCCESS;
	}


	while (fgets(line, sizeof(line), file) != NULL) {
		char *found = strstr(line, searchInOctet);
		if (found != NULL) {
			lastNumber[0] = extractLastNumber(line);
		}
		found = strstr(line, searchOctet);
		if (found != NULL) { 
			lastNumber[1] = extractLastNumber(line);
		}
        found = strstr(line, searchLastseconds);
        if(found!=NULL) {
            file_time = extractLastNumber(line);
            break;
         }
                                    
	}
        current_time=time(NULL);
        if (current_time == ((time_t)-1))
        {
                return CMD_SUCCESS;
        }
        
       struct tm *local_time = localtime(&current_time);

        if (local_time == NULL)
        {
                return CMD_SUCCESS;
        }

         if(current_time==file_time)
         {
            difference=1;
         }
         else
         {
         difference = difftime(current_time, file_time);
         }
      

	vty_out(vty,"-----------------------------------------------%s",VTY_NEWLINE);
	vty_out(vty,"Last Speed Rate bits/sec %s",VTY_NEWLINE);
       
       if(rsv[0]<lastNumber[0] || rsv[6]<lastNumber[1])
       {

          inrate = ((double)rsv[0]) / difference;
          outrate =((double)rsv[6])/ difference;
        }

      else 
       {
	     inrate = ((double)rsv[0]- (double)lastNumber[0]) / difference;

	     outrate =((double)rsv[6]-(double)lastNumber[1])/ difference;
        }


	vty_out(vty, "%-35s %s %.0f %s", "InOctets Rate", ":", inrate*8, VTY_NEWLINE);
	vty_out(vty, "%-35s %s %.0f %s", "OutOctets Rate", ":", outrate*8, VTY_NEWLINE);
	vty_out(vty,"-----------------------------------------------%s",VTY_NEWLINE);
	// Close the file
	flock(fd, LOCK_UN);
	fclose(file);

#if 0
	vty_out(vty, "IfInOctets		: %8lld  %s", msg.rsv, VTY_NEWLINE);
	vty_out(vty, "IfInUcastPkts 	: %8lld  %s", msg.rsv, VTY_NEWLINE);
	vty_out(vty, "IfInNUcastPkts	: %8lld  %s", msg.rsv, VTY_NEWLINE);
	vty_out(vty, "IfInDiscards		: %8lld  %s", msg.rsv, VTY_NEWLINE);
	vty_out(vty, "IfInErrors		: %8lld  %s", msg.rsv, VTY_NEWLINE);
	vty_out(vty, "IfInUnknownProtos : %8lld  %s", msg.rsv, VTY_NEWLINE);
	vty_out(vty, "IfOutOctets		: %8lld  %s", msg.rsv, VTY_NEWLINE);
	vty_out(vty, "IfOutUcastPkts	: %8lld  %s", msg.rsv, VTY_NEWLINE);
	vty_out(vty, "IfOutNUcastPkts	: %8lld  %s", msg.rsv, VTY_NEWLINE);
	vty_out(vty, "IfOutDiscards 	: %8lld  %s", msg.rsv, VTY_NEWLINE);
	vty_out(vty, "IfOutErrors		: %8lld  %s", msg.rsv, VTY_NEWLINE);
	vty_out(vty, "Dot1dTpPortInFrames	: %8lld  %s", msg.rsv, VTY_NEWLINE);
	vty_out(vty, "Dot1dTpPortOutFrames	: %8lld  %s", msg.rsv, VTY_NEWLINE);
	vty_out(vty, "Dot1dPortInDiscards	: %8lld  %s", msg.rsv, VTY_NEWLINE);

#endif
	return CMD_SUCCESS;
}
DEFUN (show_vty_port_statistic_range,                                                 
       show_vty_port_statistic_range_cmd,                                               
       "show statistic",                                                          
       CMD_SHOW                                                                   
       "Port statistic.\n")                                                       
  {
       int port = 0;
   if(GE_MULTI_NODE == vty->node){
      for(port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++){
         vty->env.ge_port_id = port;
         show_vty_port_statistic(self, vty, argc, argv);
      }
   }
    else if(GPON_MULTI_NODE == vty->node){
        for(port = vty->env.pon_id_s; port <= vty->env.pon_id_e; port++){           
           vty->env.pon_port_id = port;                                            
           show_vty_port_statistic(self, vty, argc, argv);                        
        }                                                                         
     }    
#ifdef XGE_SUPPORT
   else if(XGE_MULTI_NODE == vty->node){
      for(port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++){
         vty->env.xge_port_id = port;
         show_vty_port_statistic(self, vty, argc, argv);
      }
   }
#endif

   return CMD_SUCCESS;
}



DEFUN (show_vty_port_state,
     show_vty_port_state_cmd,
     "show state",
     CMD_SHOW
     "Port state")
{
    u32_t port_id = 0, port;
    oltport pbmp, tpbmp;
    sw_port_config_msg msg;
    gpon_plat_msg val;
    sw_port_attr *attr = NULL;
    int rv = RT_OK;
    int i = 0;
    u8_t buf[64];
    sw_port_vlan_tab vlan_tab;
    sw_mirror_cfg mirror;
    int shmid = -1 ;
    time_t *shm = NULL;
    time_t last_up[SYS_PON_PORT_MAX] = {0};
    time_t ts = 0;
    struct sysinfo info = { 0 }; 
    
    clear_oltport(pbmp);
    clear_oltport(tpbmp);
    memset(buf, 0x00, sizeof(buf));
    memset(&msg, 0x00, sizeof(msg));
    memset(&vlan_tab, 0x00, sizeof(vlan_tab));
    memset(&val, 0, sizeof(val));

    identify_node_to_set_port_bit(&port, vty, &pbmp);

    msg.port_id = port;
    shmid = shmget((key_t)KEY_GPON_ONU_PON_PORT_GET_UPTIME,
	    sizeof(time_t)* SYS_PON_PORT_MAX,
 	    IPC_CREAT|0666);
	if (-1 == shmid){
        goto DIRECT_EXIT;
    }

    shm = shmat(shmid, NULL, 0);
    if (-1 == (int)shm){
        goto SHM_REMOVE;
    }
    else{
        if (shm != (void *)-1) {
            memcpy(last_up, shm, sizeof(time_t) * SYS_PON_PORT_MAX);
            shmdt(shm);
           }
 	}

    PRINT_LOG(PRINT_VAL, "pbmp[0x%x 0x%x] port[%d]", pbmp.pbmp[1],pbmp.pbmp[0], port);
    rv = sw_bsp_get_port_attr(pbmp, &msg);
    PRINT_SW_PORT_CHECK_RV("get port state", rv);
    rv = sw_bsp_get_gpon_port_attr(pbmp, &val);
    PRINT_SW_PORT_CHECK_RV("get Gpon port state", rv);
    rv = bsp_get_port_vlan_cfg(pbmp, &vlan_tab);
    PRINT_SW_PORT_CHECK_RV("get port vlan config", rv);
    format_panel_tagport(buf, pbmp, tpbmp);

    vlan_t vlan_id = 0;
    rv = sw_bsp_get_port_default_vlan(pbmp, &vlan_id, msg.port_id);
    PRINT_SW_PORT_CHECK_RV("get port default vlan", rv);

    //show
    vty_print_separator(vty);
    vty_print_item(vty, "Attribute", "", "Value", 0);
    vty_print_separator(vty);
    attr = (sw_port_attr *)msg.msg;
    vty_print_item(vty, "Port Name", ":", buf, 0);
    vty_print_item(vty, "Port State", ":", attr[port].state?"Enabled":"Disabled", 0);
    memset(buf, 0x00, sizeof(buf));

    /*0 MEDIUM_NONE| 1 COPPER_MODE| 2 FIBER_MODE*/
    if(attr[port].medium_mode == 1)
        sprintf(buf, "%s", "Copper");
    else if(attr[port].medium_mode == 2)
	sprintf(buf, "%s", "Fiber");
    else
	sprintf(buf, "%s", "None");

    vty_print_item(vty, "Medium", ":", buf, 0);

    PRINT_LOG(PRINT_VAL, "tx_flow_ctrl[%d] rx_flow_ctrl[%d]", attr[port].tx_flow_ctrl, attr[port].rx_flow_ctrl);
    memset(buf, 0x00, sizeof(buf));
    sprintf(buf, "%s(%s MBps %s)"
	, attr[port].auto_neg?"Auto-negotiation":"Force speed"
	, attr[port].link_speed == 10000?"10000":attr[port].link_speed == 1000?"1000":attr[port].link_speed == 100?"100":attr[port].link_speed == 10?"10":"-"
	, attr[port].link_status?attr[port].duplex?"full":"half":attr[port].link_speed?attr[port].duplex?"full":"half":"-");
    vty_print_item(vty, "Link speed", ":", buf, 0);

    //vty_print_item(vty, "Flow ctrl", ":", attr[port].tx_flow_ctrl|attr[port].rx_flow_ctrl?"ON":"OFF", 0);
    if(attr[port].tx_flow_ctrl && attr[port].rx_flow_ctrl)
        vty_print_item(vty, "Flow ctrl", ":", "ON(Tx,Rx)", 0);
    else if(attr[port].tx_flow_ctrl && !attr[port].rx_flow_ctrl)
        vty_print_item(vty, "Flow ctrl", ":", "ON(Tx)", 0);
    else if(!attr[port].tx_flow_ctrl && attr[port].rx_flow_ctrl)
	vty_print_item(vty, "Flow ctrl", ":", "ON(Rx)", 0);
    else
	vty_print_item(vty, "Flow ctrl", ":", "OFF", 0);

    vty_print_item(vty, "MTU", ":", NULL, attr[port].mtu);
    vty_print_item(vty, "Link status", ":", attr[port].link_status?"UP":"DOWN", 0);
    
    if (is_pon_port(port)) {
        ts =(time_t) last_up[port -1];
	 attr[port].last_up_ts = last_up[port-1];
    
    } else {
    ts  = (time_t)attr[port].last_up_ts;

    }
    vty_print_item(vty, "Port Flap Count", ":", NULL, attr[port].flap_count);
    if (attr[port].link_status && ts >0) {
     sysinfo(&info);    
    /* Compute d hh:mm:ss */
    time_t diff  = info.uptime - ts;
    int days     = diff / 86400; diff %= 86400;
    int hours    = diff / 3600;  diff %= 3600;
    int minutes  = diff / 60;
    int seconds  = diff % 60;
    char up_buf[32];
    
    snprintf(up_buf, sizeof(up_buf),
             "%dd %02d:%02d:%02d", days, hours, minutes, seconds);
    vty_print_item(vty, "Link uptime", ":",up_buf, 0);
	} else {
    vty_print_item(vty, "Link uptime", ":", "—", 0);
	}
    vty_print_item(vty, "Port Isolation", ":", attr[port].iso_enable?"Enabled":"Disabled", 0);
	
    vty_print_separator(vty);
    vty_out(vty, " Port vlan configuration:%s", VTY_NEWLINE);
    vty_print_item(vty, " Port type", ":"
					, vlan_tab.type==PORT_TYPE_ACCESS?"access":vlan_tab.type==PORT_TYPE_TRUNK?"trunk":"hybrid", 0);
    vty_print_item(vty, " Port default vlan", ":", NULL, vlan_id);//vlan_tab.pvid);
  
    rv = sw_bsp_get_port_mirror(&msg);
    if(!rv){
        vty_out(vty, " Port mirror configuration:%s", VTY_NEWLINE);
        vty_out(vty, "  Mirror type     : %s%s", SW_MIRROR_TYPE_INGRESS==msg.type?"Ingress":
                                                SW_MIRROR_TYPE_EGRESS==msg.type?"Egress":"All traffic", VTY_NEWLINE);
        memset(buf, 0x00, sizeof(buf));
        vty_out(vty, "  Destination port: %s%s", convert_port_index_to_str(buf, msg.rsv), VTY_NEWLINE);  
    }
    
     SHM_REMOVE:                                                                 
      shmdt((void *)shm); // or shm_remove if needed                             
     DIRECT_EXIT:                                                                
       return CMD_SUCCESS; 
   
    vty_print_separator(vty);
    shmdt(shm);
    return CMD_SUCCESS;

}

DEFUN (show_vty_port_state_range,
     show_vty_port_state_range_cmd,
     "show state",
     CMD_SHOW
     "Port state"){
   int port = 0;
   if(GPON_MULTI_NODE == vty->node){
      for(port = vty->env.pon_id_s; port <= vty->env.pon_id_e; port++){
         vty->env.pon_port_id = port;
         show_vty_port_state(self, vty, argc, argv);
      }
   }      
   else if(GE_MULTI_NODE == vty->node){
      for(port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++){
         vty->env.ge_port_id = port;
         show_vty_port_state(self, vty, argc, argv);
      }
   }
#ifdef XGE_SUPPORT
   else if(XGE_MULTI_NODE == vty->node){
      for(port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++){
         vty->env.xge_port_id = port;
         show_vty_port_state(self, vty, argc, argv);
      }
   }
#endif
   
   return CMD_SUCCESS;
}


int vty_port_state_show(oltport pbmp, char *port, struct vty *vty)
{
	int rv = 0;
	sw_port_attr *attr = NULL;
	sw_port_config_msg msg;
	bcm_port_t port_id;
	char buf[10] = {0};
	rv = sw_bsp_get_port_attr(pbmp, &msg);
	PRINT_SW_PORT_CHECK_RV("GET port state", rv);
	attr = (sw_port_attr *)msg.msg;

	if(!strcmp(port, "gpon")){
		for(port_id = 1; port_id <= SYS_PON_PORT_MAX; port_id++){
			memset(buf, 0x00, sizeof(buf));
			sprintf(buf, "%s%02d", "PON", port_id);
			vty_out(vty, "%6s %6s %6s %8s %6s %7d %9s %7s %9s %9s %s"
				, buf
				, attr[port_id].link_speed==2500?"2.5G":
					attr[port_id].link_speed==10000?"10G":
					attr[port_id].link_speed==1000?"1G":
					attr[port_id].link_speed==100?"100M":
						attr[port_id].link_speed==10?"10M":"-"
				, attr[port_id].link_status?attr[port_id].auto_neg?"yes":"no":"-"
				, attr[port_id].link_status?attr[port_id].duplex?"full":"half":"-"
				, (attr[port_id].rx_flow_ctrl|attr[port_id].tx_flow_ctrl)?"on":"off"
				, attr[port_id].mtu
				, attr[port_id].state?"enable":"disable"
				, attr[port_id].link_status?"up":"down"
				, attr[port_id].port_type==PORT_TYPE_ACCESS?"access":attr[port_id].port_type==PORT_TYPE_TRUNK?"trunk":"hybrid"
                                , attr[port_id].description
				, VTY_NEWLINE);
		}

	}
	else if(!strcmp(port, "ge")){	
		for(port_id = SYS_PON_PORT_MAX+1; port_id <= SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX; port_id++){
			memset(buf, 0x00, sizeof(buf));
			sprintf(buf, "%s%02d", "GE", port_id-SYS_PON_PORT_MAX);
			vty_out(vty, "%6s %6s %6s %8s %6s %7d %9s %7s %9s %9s %s"
				, buf
				, attr[port_id].link_speed==10000?"10G":
					attr[port_id].link_speed==1000?"1G":
					attr[port_id].link_speed==100?"100M":
					attr[port_id].link_speed==10?"10M":"-"
				, attr[port_id].link_status?attr[port_id].auto_neg?"yes":"no":"-"
				, attr[port_id].link_status?attr[port_id].duplex?"full":"half":"-"
				, (attr[port_id].rx_flow_ctrl|attr[port_id].tx_flow_ctrl)?"on":"off"
				, attr[port_id].mtu
				, attr[port_id].state?"enable":"disable"
				, attr[port_id].link_status?"up":"down"
				, attr[port_id].port_type==PORT_TYPE_ACCESS?"access":attr[port_id].port_type==PORT_TYPE_TRUNK?"trunk":"hybrid"
                                , attr[port_id].description
				, VTY_NEWLINE);
		}
        
	}else if(!strcmp(port, "xge")){
#ifdef XGE_SUPPORT
		//if(check_xgeport(port_id, pbmp)){
		for(port_id = SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX+1; port_id <= SYS_PORT_MAX; port_id++){
			#if 0
			vty_out(vty, "  XGE%02d  %-6s  %-5s  %-6s   %-4s   %-4d  %-2s  %-5s %s"
				, port_id - 20
				, attr[port_id].link_speed==10000?"10G":
					attr[port_id].link_speed==1000?"1G":
						attr[port_id].link_speed==100?"100M":
							attr[port_id].link_speed==10?"10M":"-"
				, attr[port_id].link_status?attr[port_id].auto_neg?"yes":"no":"yes"
				, attr[port_id].link_status?attr[port_id].duplex?"full":"half":"full"
				, (attr[port_id].rx_flow_ctrl|attr[port_id].tx_flow_ctrl)?"on":"off"
				, attr[port_id].mtu
				, attr[port_id].state?"enable":"disable"
				, attr[port_id].link_status?"up":"down", VTY_NEWLINE);

			#endif

				memset(buf, 0x00, sizeof(buf));
				sprintf(buf, "%s%02d", "XGE", port_id-SYS_PON_PORT_MAX-SYS_SW_GE_PORT_MAX);
				vty_out(vty, "%6s %6s %6s %8s %6s %7d %9s %7s %9s %9s %s"
				, buf
				, attr[port_id].link_speed==10000?"10G":
					attr[port_id].link_speed==1000?"1G":
					attr[port_id].link_speed==100?"100M":
					attr[port_id].link_speed==10?"10M":"-"
				, attr[port_id].link_status?attr[port_id].auto_neg?"yes":"no":"-"
				, attr[port_id].link_status?attr[port_id].duplex?"full":"half":"-"
				, (attr[port_id].rx_flow_ctrl|attr[port_id].tx_flow_ctrl)?"on":"off"
				, attr[port_id].mtu
				, attr[port_id].state?"enable":"disable"
				, attr[port_id].link_status?"up":"down"
				, attr[port_id].port_type==PORT_TYPE_ACCESS?"access":attr[port_id].port_type==PORT_TYPE_TRUNK?"trunk":"hybrid"
                                , attr[port_id].description
				, VTY_NEWLINE);
		}
#endif

	}
	else{
		for(port_id = 0; port_id <= SYS_PORT_MAX; port_id++){
			if(port_id <= SYS_PON_PORT_MAX)
				sprintf(buf, "%s%02d", "PON", port_id);
			else if(SYS_PON_PORT_MAX < port_id &&
					port_id <= (SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX))
				sprintf(buf, "%s%02d", "GE", port_id-SYS_PON_PORT_MAX);
			else if(port_id > (SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX) &&
					port_id <= SYS_PORT_MAX)
				sprintf(buf, "%s%02d", "XGE", port_id-SYS_PON_PORT_MAX);
			else
				sprintf(buf, "%02d", port_id);
			vty_out(vty, "%6s %6s %6s %8s %6s %7d %9s %7s %9s %9s %s"
				, buf
				, attr[port_id].link_speed==10000?"10G":
					attr[port_id].link_speed==1000?"1G":
					attr[port_id].link_speed==100?"100M":
					attr[port_id].link_speed==10?"10M":"-"
				, attr[port_id].link_status?attr[port_id].auto_neg?"yes":"no":"-"
				, attr[port_id].link_status?attr[port_id].duplex?"full":"half":"-"
				, (attr[port_id].rx_flow_ctrl|attr[port_id].tx_flow_ctrl)?"on":"off"
				, attr[port_id].mtu
				, attr[port_id].state?"enable":"disable"
				, attr[port_id].link_status?"up":"down"
				, attr[port_id].port_type==PORT_TYPE_ACCESS?"access":attr[port_id].port_type==PORT_TYPE_TRUNK?"trunk":"hybrid"
                                , attr[port_id].description
				, VTY_NEWLINE);


		}


	}
	return 0;
}

DEFUN (
     show_vty_port_state_all,
     show_vty_port_state_all_cmd,
     //"show port state "CMD_PORT_LIST_INTF_STR,
     //"show port state all",
     "show port state"CMD_PORT_LIST_INTF_STR_ALL,     
     CMD_SHOW
     CMD_PORT_CONFIG
     "Port state configuration.\n"     
     CMD_PON_PORT
     CMD_PON_PORT_LIST_ALL
     CMD_GE_PORT
     CMD_GE_PORT_LIST_ALL
     #ifdef XGE_SUPPORT
     CMD_XGE_PORT
     CMD_XGE_PORT_LIST_ALL
     #endif
	 //"Show port state all.\n"
	 )
     
{
	u32_t port_id = 0;
	u32_t phy_port_id = 0;
	oltport pbmp, tmp_pbmp;
	int rv = RT_OK;
	int i = 0;
	sw_port_attr *attr = NULL;
	sw_port_config_msg msg;
	u8_t buf[16];

  clear_oltport(tmp_pbmp);
  memset(&msg, 0x00, sizeof(msg));

  vty_out(vty, "  Port   Speed   Auto   Duplex   Flow   Mtu     State    Status    Port    Desc%s", VTY_NEWLINE);
  vty_out(vty, "                 Neg             ctrl                              Mode%s  ", VTY_NEWLINE);
  vty_out(vty, "------------------------------------------------------------------------------------%s", VTY_NEWLINE);

  memset(buf, 0x00, sizeof(buf));
  if(!strcmp(argv[0], "gpon")){		
		clear_oltport(pbmp);
		//rv = parse_pon_port_list(argv[1], &pbmp); 
		sprintf(buf,"1-%d", SYS_PON_PORT_MAX);
		rv = parse_pon_port_list(buf, &pbmp);
		CHECK_PORT_LIST_RT(rv);
		vty_port_state_show(pbmp, argv[0], vty);
  }else if(!strcmp(argv[0], "ge")){
		clear_oltport(pbmp);
		//rv = parse_ge_port_list(argv[1], &pbmp);
		sprintf(buf,"1-%d", SYS_SW_GE_PORT_MAX);
		rv = parse_ge_port_list(buf, &pbmp);
		CHECK_PORT_LIST_RT(rv);
		vty_port_state_show(pbmp, argv[0], vty);
  }else if(!strcmp(argv[0], "xge")){
		clear_oltport(pbmp);
		//rv = parse_xge_port_list(argv[1], &pbmp);
		sprintf(buf,"1-%d", SYS_SW_XGE_PORT_MAX);
		rv = parse_xge_port_list(buf, &pbmp);
		CHECK_PORT_LIST_RT(rv);
		vty_port_state_show(pbmp, argv[0], vty);
  }

#if 0
else if(!strcmp(argv[0], "all")){
	clear_oltport(tmp_pbmp);
	ForeachAllPort(port_id){
		phy_port_id = if_panel_to_sw(port_id);
		oltport_bit_set(phy_port_id, tmp_pbmp.pbmp);
		oltport_bit_or(pbmp, tmp_pbmp);
	}			
}
#endif

#if 0
PRINT_LOG(PRINT_VAL, "port_id[%d] pbmp->pbmp[0x%x]", port_id, pbmp.pbmp[0]);			

  rv = sw_bsp_get_port_state(pbmp, &msg);
  PRINT_SW_PORT_CHECK_RV("GET port state", rv);
  attr = (sw_port_attr *)msg.msg;

  //vty_print_separator(vty);

  vty_out(vty, " Port   Speed   Auto   Duplex   Flow     Mtu    State   Status%s", VTY_NEWLINE);
  vty_out(vty, "                Neg             ctrl                    %s", VTY_NEWLINE);
  //vty_print_separator(vty);

  ForeachAllPort(port_id){		
	phy_port_id = if_panel_to_sw(port_id);
      if(check_ponport(phy_port_id, pbmp)){			
      //if((1 <= port_id) && (port_id <= 16)){
          vty_out(vty, "PON%02d   %-6s  %-5s  %-6s   %-4s   %-5d    %-7s %-7s%s"
			, port_id
              , attr[port_id].link_speed==10000?"10G":
                  attr[port_id].link_speed==1000?"1G":
                      attr[port_id].link_speed==100?"100M":
                          attr[port_id].link_speed==10?"10M":"-"
              , attr[port_id].link_status?attr[port_id].auto_neg?"yes":"no":"yes"
              , attr[port_id].link_status?attr[port_id].duplex?"full":"half":"full"
              , (attr[port_id].rx_flow_ctrl|attr[port_id].tx_flow_ctrl)?"on":"off"
              , attr[port_id].mtu
              , attr[port_id].state?"enable":"disable"
              , attr[port_id].link_status?"up":"down"
              , VTY_NEWLINE);
      }

      if(check_geport(port_id, pbmp)){
	//if((17 <= port_id) && (port_id <= 20)){
          vty_out(vty, " GE%02d   %-6s  %-5s  %-6s   %-4s   %-5d    %-7s %-7s%s"
			, port_id - 16
              , attr[port_id].link_speed==10000?"10G":
                  attr[port_id].link_speed==1000?"1G":
                      attr[port_id].link_speed==100?"100M":
                          attr[port_id].link_speed==10?"10M":"-"
              , attr[port_id].link_status?attr[port_id].auto_neg?"yes":"no":"yes"
              , attr[port_id].link_status?attr[port_id].duplex?"full":"half":"full"
              , (attr[port_id].rx_flow_ctrl|attr[port_id].tx_flow_ctrl)?"on":"off"
              , attr[port_id].mtu
              , attr[port_id].state?"enable":"disable"
              , attr[port_id].link_status?"up":"down", VTY_NEWLINE);
          i++;
          
      }
	
      #ifdef XGE_SUPPORT
      if(check_xgeport(port_id, pbmp)){
	//if(port_id == 21 ||  port_id == 22){
          vty_out(vty, "XGE%02d   %-6s  %-5s  %-6s   %-4s   %-5d    %-7s %-7s%s"
			, port_id - 20
              , attr[port_id].link_speed==10000?"10G":
                  attr[port_id].link_speed==1000?"1G":
                      attr[port_id].link_speed==100?"100M":
                          attr[port_id].link_speed==10?"10M":"-"
              , attr[port_id].link_status?attr[port_id].auto_neg?"yes":"no":"yes"
              , attr[port_id].link_status?attr[port_id].duplex?"full":"half":"full"
              , (attr[port_id].rx_flow_ctrl|attr[port_id].tx_flow_ctrl)?"on":"off"
              , attr[port_id].mtu
              , attr[port_id].state?"enable":"disable"
              , attr[port_id].link_status?"up":"down", VTY_NEWLINE);
          i++;			
      }
      #endif

  }
#endif
  //vty_print_separator(vty);
  return CMD_SUCCESS;
}

//Add by sammy@2018/11/7
 DEFUN (
      show_vty_port_state_all_port,
      show_vty_port_state_all_port_cmd,
      "show port state all",     
      CMD_SHOW
      CMD_PORT_CONFIG
      "Port state configuration.\n"     
      "Port all list.\n"
      )
      
 {
     u32_t port_id = 0;
     u32_t phy_port_id = 0;
     oltport pbmp, tmp_pbmp;
     int rv = RT_OK;
     int i = 0;
     sw_port_attr *attr = NULL;
     sw_port_config_msg msg;
     u8_t buf[64];
 
     clear_oltport(tmp_pbmp);
     memset(&msg, 0x00, sizeof(msg));
     vty_out(vty, "  Port   Speed   Auto   Duplex   Flow   Mtu     State    Status    Port      Desc%s", VTY_NEWLINE);
     vty_out(vty, "                 Neg             ctrl                              Mode%s"  , VTY_NEWLINE);
     vty_out(vty, "------------------------------------------------------------------------------------%s", VTY_NEWLINE);
     //PON
     clear_oltport(pbmp);
     //rv = parse_pon_port_list(argv[1], &pbmp);
     memset(buf, 0x00, sizeof(buf));
		 sprintf(buf,"1-%d", SYS_PON_PORT_MAX);
     rv = parse_pon_port_list(buf, &pbmp);
     CHECK_PORT_LIST_RT(rv);
     vty_port_state_show(pbmp, "gpon", vty);
     
    //GE
     clear_oltport(pbmp);
     //rv = parse_ge_port_list(argv[1], &pbmp);
     memset(buf, 0x00, sizeof(buf));
		 sprintf(buf,"1-%d", SYS_SW_GE_PORT_MAX);
     rv = parse_ge_port_list(buf, &pbmp);
     CHECK_PORT_LIST_RT(rv);
     vty_port_state_show(pbmp, "ge", vty);
#ifdef XGE_SUPPORT
     //XGE
     clear_oltport(pbmp);
     //rv = parse_xge_port_list(argv[1], &pbmp);
		 sprintf(buf,"1-%d", SYS_SW_XGE_PORT_MAX);
     rv = parse_xge_port_list(buf, &pbmp);
     CHECK_PORT_LIST_RT(rv);
     vty_port_state_show(pbmp, "xge", vty);
 #endif
 
     return CMD_SUCCESS;
 }

int vty_port_state_show1(FILE* file,oltport pbmp, char *port, struct vty *vty)
{
        int rv = 0;
        sw_port_attr *attr = NULL;
        sw_port_config_msg msg;
        bcm_port_t port_id;
        char buf[10] = {0};

        rv = sw_bsp_get_port_attr(pbmp, &msg);
PRINT_SW_PORT_CHECK_RV("GET port state", rv);
        attr = (sw_port_attr *)msg.msg;

        if(!strcmp(port, "gpon")){
                for(port_id = 1; port_id <= SYS_PON_PORT_MAX; port_id++){
                        memset(buf, 0x00, sizeof(buf));
                        sprintf(buf, "%s%02d", "PON", port_id);
                        fprintf(file, "%6s %6s %6s %8s %6s %7d %9s %7s %9s %s"
                                , buf
                                , attr[port_id].link_speed==2500?"2.5G":
                                        attr[port_id].link_speed==10000?"10G":
                                        attr[port_id].link_speed==1000?"1G":
                                        attr[port_id].link_speed==100?"100M":
                                                attr[port_id].link_speed==10?"10M":"-"
                                , attr[port_id].link_status?attr[port_id].auto_neg?"yes":"no":"-"
                                , attr[port_id].link_status?attr[port_id].duplex?"full":"half":"-"
                                , (attr[port_id].rx_flow_ctrl|attr[port_id].tx_flow_ctrl)?"on":"off"
                                , attr[port_id].mtu
                                , attr[port_id].state?"enable":"disable"
                                , attr[port_id].link_status?"up":"down"
                                , attr[port_id].port_type==PORT_TYPE_ACCESS?"access":attr[port_id].port_type==PORT_TYPE_TRUNK?"trunk":"hybrid"
                                , VTY_NEWLINE);

                }

        }
        else if(!strcmp(port, "ge")){
                for(port_id = SYS_PON_PORT_MAX+1; port_id <= SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX; port_id++){
                        memset(buf, 0x00, sizeof(buf));
                        sprintf(buf, "%s%02d", "GE", port_id-SYS_PON_PORT_MAX);
                        fprintf(file, "%6s %6s %6s %8s %6s %7d %9s %7s %9s %s"
                                , buf
                                , attr[port_id].link_speed==10000?"10G":
                                        attr[port_id].link_speed==1000?"1G":
                                        attr[port_id].link_speed==100?"100M":
                                        attr[port_id].link_speed==10?"10M":"-"
                                , attr[port_id].link_status?attr[port_id].auto_neg?"yes":"no":"-"
                                , attr[port_id].link_status?attr[port_id].duplex?"full":"half":"-"
                                , (attr[port_id].rx_flow_ctrl|attr[port_id].tx_flow_ctrl)?"on":"off"
                                , attr[port_id].mtu
                                , attr[port_id].state?"enable":"disable"
                                , attr[port_id].link_status?"up":"down"
                                , attr[port_id].port_type==PORT_TYPE_ACCESS?"access":attr[port_id].port_type==PORT_TYPE_TRUNK?"trunk":"hybrid"
                                , VTY_NEWLINE);
                }
}else if(!strcmp(port, "xge")){
#ifdef XGE_SUPPORT
                //if(check_xgeport(port_id, pbmp)){
                for(port_id = SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX+1; port_id <= SYS_PORT_MAX; port_id++){
                        #if 0
                        fprintf(file, "  XGE%02d  %-6s  %-5s  %-6s   %-4s   %-4d  %-2s  %-5s %s"
                                , port_id - 20
                                , attr[port_id].link_speed==10000?"10G":
                                        attr[port_id].link_speed==1000?"1G":
                                                attr[port_id].link_speed==100?"100M":
                                                        attr[port_id].link_speed==10?"10M":"-"
                                , attr[port_id].link_status?attr[port_id].auto_neg?"yes":"no":"yes"
                                , attr[port_id].link_status?attr[port_id].duplex?"full":"half":"full"
                                , (attr[port_id].rx_flow_ctrl|attr[port_id].tx_flow_ctrl)?"on":"off"
                                , attr[port_id].mtu
                                , attr[port_id].state?"enable":"disable"
                                , attr[port_id].link_status?"up":"down", VTY_NEWLINE);

                        #endif

                                memset(buf, 0x00, sizeof(buf));
                                sprintf(buf, "%s%02d", "XGE", port_id-SYS_PON_PORT_MAX-SYS_SW_GE_PORT_MAX);
                                fprintf(file, "%6s %6s %6s %8s %6s %7d %9s %7s %9s %s"
                                , buf
                                , attr[port_id].link_speed==10000?"10G":
                                        attr[port_id].link_speed==1000?"1G":
                                        attr[port_id].link_speed==100?"100M":
                                        attr[port_id].link_speed==10?"10M":"-"
                                , attr[port_id].link_status?attr[port_id].auto_neg?"yes":"no":"-"
                                , attr[port_id].link_status?attr[port_id].duplex?"full":"half":"-"
                                , (attr[port_id].rx_flow_ctrl|attr[port_id].tx_flow_ctrl)?"on":"off"
                                , attr[port_id].mtu
                                , attr[port_id].state?"enable":"disable"
                                , attr[port_id].link_status?"up":"down"
                                , attr[port_id].port_type==PORT_TYPE_ACCESS?"access":attr[port_id].port_type==PORT_TYPE_TRUNK?"trunk":"hybrid"
                                , VTY_NEWLINE);
                }
#endif

        }
 else{
                for(port_id = 0; port_id <= SYS_PORT_MAX; port_id++){
                        if(port_id <= SYS_PON_PORT_MAX)
                                sprintf(buf, "%s%02d", "PON", port_id);
                        else if(SYS_PON_PORT_MAX < port_id &&
                                        port_id <= (SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX))
                                sprintf(buf, "%s%02d", "GE", port_id-SYS_PON_PORT_MAX);
                        else if(port_id > (SYS_PON_PORT_MAX + SYS_SW_GE_PORT_MAX) &&
                                        port_id <= SYS_PORT_MAX)
                                sprintf(buf, "%s%02d", "XGE", port_id-SYS_PON_PORT_MAX);
                        else
                                sprintf(buf, "%02d", port_id);
                        fprintf(file, "%6s %6s %6s %8s %6s %7d %9s %7s %9s %s"
                                , buf
                                , attr[port_id].link_speed==10000?"10G":
                                        attr[port_id].link_speed==1000?"1G":
                                        attr[port_id].link_speed==100?"100M":
                                        attr[port_id].link_speed==10?"10M":"-"
                                , attr[port_id].link_status?attr[port_id].auto_neg?"yes":"no":"-"
                                , attr[port_id].link_status?attr[port_id].duplex?"full":"half":"-"
                                , (attr[port_id].rx_flow_ctrl|attr[port_id].tx_flow_ctrl)?"on":"off"
                                , attr[port_id].mtu
                                , attr[port_id].state?"enable":"disable"
                                , attr[port_id].link_status?"up":"down"
                                , attr[port_id].port_type==PORT_TYPE_ACCESS?"access":attr[port_id].port_type==PORT_TYPE_TRUNK?"trunk":"hybrid"
                                , VTY_NEWLINE);
                }
      }
    return 0;
}

int show_port_state_all(FILE *file, struct vty *vty)
{
     u32_t port_id = 0;
     u32_t phy_port_id = 0;
     oltport pbmp, tmp_pbmp;
     int rv = RT_OK;
     int i = 0;
     sw_port_attr *attr = NULL; 
     sw_port_config_msg msg;
     u8_t buf[64];
 
     clear_oltport(tmp_pbmp);
     memset(&msg, 0x00, sizeof(msg));

     fprintf (file, " SHOW PORT STATE ALL ", VTY_NEWLINE);
     fprintf (file, "%s", VTY_NEWLINE); 
     fprintf(file, "  Port   Speed   Auto   Duplex   Flow   Mtu     State    Status    Port%s", VTY_NEWLINE);
     fprintf(file, "                 Neg             ctrl                              Mode%s", VTY_NEWLINE);
     fprintf(file, "--------------------------------------------------------------------------%s", VTY_NEWLINE);


     clear_oltport(pbmp);
     memset(buf, 0x00, sizeof(buf));
     sprintf(buf,"1-%d", SYS_PON_PORT_MAX);
     rv = parse_pon_port_list(buf, &pbmp);
     CHECK_PORT_LIST_RT(rv);
     vty_port_state_show1(file,pbmp, "gpon", vty);
     
     clear_oltport(pbmp);
     memset(buf, 0x00, sizeof(buf));
     sprintf(buf,"1-%d", SYS_SW_GE_PORT_MAX);
     rv = parse_ge_port_list(buf, &pbmp);
     CHECK_PORT_LIST_RT(rv);
     vty_port_state_show1(file,pbmp, "ge", vty);
     
     clear_oltport(pbmp);
     sprintf(buf,"1-%d", SYS_SW_XGE_PORT_MAX);
     rv = parse_xge_port_list(buf, &pbmp);
     CHECK_PORT_LIST_RT(rv);
     vty_port_state_show1(file,pbmp, "xge", vty);

     return CMD_SUCCESS;
}

DEFUN (vty_port_attr_conf_duplex,
    vty_port_attr_conf_duplex_cmd,
    "port duplex (half|full)",
     CMD_PORT_CONFIG
    "Port duplex configuration\n"
    "Half duplex\n"
    "Full duplex\n")
{
    int index = 0;

    sw_port_attr attr;
    u32_t port_id, port;
    int rv = 0;
    oltport pbmp;

    clear_oltport(pbmp);

    identify_node_to_set_port_bit(&port, vty, &pbmp);

    memset(&attr, 0x00, sizeof(attr));

    if(!strcmp(argv[index], "full")){
        attr.duplex = TRUE;
    }else{
        attr.duplex = FALSE;
    }
    attr.flags |= PORT_ATTR_DUPLEX;
    if(attr.flags){
        /*set port attribute*/
        rv = sw_bsp_set_port_attr(pbmp, &attr, port);
	if(rv){
		SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        	PRINT_SW_PORT_CHECK_RV("PORT attribute set",rv);
	}
    }else{
        /*get all port configuration and information*/
        vty_get_all_port_configuration(vty, port);
    }

    return CMD_SUCCESS;
}
DEFUN (vty_port_attr_conf_duplex_range,
    vty_port_attr_conf_duplex_range_cmd,
    "port duplex (half|full)",
    CMD_PORT_CONFIG
    "Port duplex configuration\n"
    "Half duplex\n"
    "Full duplex\n")

{
    int port_id = 0;

     if(GE_MULTI_NODE == vty->node){
        for(port_id = vty->env.ge_id_s; port_id <= vty->env.ge_id_e; port_id++){
             vty->env.ge_port_id = port_id;
             vty_port_attr_conf_duplex(self, vty, argc, argv);
        }
    }
    #ifdef XGE_SUPPORT
    else if(XGE_MULTI_NODE == vty->node){
    	for(port_id = vty->env.xge_id_s; port_id <= vty->env.xge_id_e; port_id++){
        	vty->env.xge_port_id = port_id;
        	vty_port_attr_conf_duplex(self, vty, argc, argv);
        }
    }
    #endif
    return CMD_SUCCESS;
}
DEFUN (vty_port_attr_conf_speed,
    vty_port_attr_speed_cmd,
    "port speed (10|100|1000|10000)",
     CMD_PORT_CONFIG
    "Port speed configuration\n"
    "Speed 10M\n"
    "Speed 100M\n"
    "Speed 1000M\n"
    "Speed 10000M\n")
{
    int index = 0;

    sw_port_attr attr;
    u32_t port_id, port;
    int rv = 0;
    oltport pbmp;

    clear_oltport(pbmp);

    identify_node_to_set_port_bit(&port, vty, &pbmp);

    memset(&attr, 0x00, sizeof(attr));
#ifdef XGE_SUPPORT
    if(!strcmp(argv[index], "10000") && (XGE_NODE != vty->node)) {
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        vty_out(vty, "Port does not support the speed configured%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
#endif
    if(!strcmp(argv[index], "10000")){
        attr.link_speed = 10000;
    }else if(!strcmp(argv[index], "1000")){
        attr.link_speed = 1000;
    }else if(!strcmp(argv[index], "100")){
        attr.link_speed = 100;
    }else if(!strcmp(argv[index], "10")){
        attr.link_speed = 10;
    }
    attr.flags |= PORT_ATTR_LK_SPEED;

    if(attr.flags){
        /*set port attribute*/
        rv = sw_bsp_set_port_attr(pbmp, &attr, port);
        if(rv){
            SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
            PRINT_SW_PORT_CHECK_RV("PORT attribute set",rv);
        }
    }/*else{
        //get all port configuration and information
        vty_get_all_port_configuration(vty, port);
    }*/

    return CMD_SUCCESS;
}

DEFUN (vty_port_attr_conf_speed_range,                                                
    vty_port_attr_speed_range_cmd,                                                    
    "port speed (10|100|1000|10000)",                                           
     CMD_PORT_CONFIG                                                            
    "Port speed configuration\n"                                                
    "Speed 10M\n"                                                               
    "Speed 100M\n"                                                              
    "Speed 1000M\n"                                                             
    "Speed 10000M\n")       
{
   int port = 0;      
   if(GE_MULTI_NODE == vty->node){
      for(port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++){
         vty->env.ge_port_id = port;
         vty_port_attr_conf_speed(self, vty, argc, argv);
      }
   }
#ifdef XGE_SUPPORT
   else if(XGE_MULTI_NODE == vty->node){
      for(port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++){
         vty->env.xge_port_id = port;
         vty_port_attr_conf_speed(self, vty, argc, argv);
      }
   }
#endif
   
   return CMD_SUCCESS;
}

DEFUN (vty_port_attr_conf_flow_control,
    vty_port_attr_flow_control_cmd,
    "port flow-control (enable|disable)",
     CMD_PORT_CONFIG
    "Port flow control configuration\n"
    "Enable flow control\n"
    "Disable flow control\n")
{
    int index = 0;

    sw_port_attr attr;
    u32_t port_id, port;
    int rv = 0;
    oltport pbmp;

    clear_oltport(pbmp);

    identify_node_to_set_port_bit(&port, vty, &pbmp);

    memset(&attr, 0x00, sizeof(attr));

    if(!strcmp(argv[index], "enable")){
        attr.rx_flow_ctrl = TRUE;
        attr.tx_flow_ctrl = TRUE;
    }else{
        attr.rx_flow_ctrl = FALSE;
        attr.tx_flow_ctrl = FALSE;
    }
    attr.flags |= PORT_ATTR_RX_FC;
    attr.flags |= PORT_ATTR_TX_FC;
    if(attr.flags){
        /*set port attribute*/
        rv = sw_bsp_set_port_attr(pbmp, &attr, port);
	if(rv){
		SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        	PRINT_SW_PORT_CHECK_RV("PORT attribute set",rv);
	}
    }else{
        /*get all port configuration and information*/
        vty_get_all_port_configuration(vty, port);
    }

    return CMD_SUCCESS;
}

DEFUN (vty_port_attr_conf_flow_control_range,
    vty_port_attr_flow_control_range_cmd,
    "port flow-control (enable|disable)",
     CMD_PORT_CONFIG
    "Port flow control configuration\n"
    "Enable flow control\n"
    "Disable flow control\n")
  {
    int port_id = 0;

     if(GE_MULTI_NODE == vty->node){
        for(port_id = vty->env.ge_id_s; port_id <= vty->env.ge_id_e; port_id++){
             vty->env.ge_port_id = port_id;
            vty_port_attr_conf_flow_control(self, vty, argc, argv);
        }
    }
    #ifdef XGE_SUPPORT
    else if(XGE_MULTI_NODE == vty->node){
    	for(port_id = vty->env.xge_id_s; port_id <= vty->env.xge_id_e; port_id++){
        	vty->env.xge_port_id = port_id;
       	vty_port_attr_conf_flow_control(self, vty, argc, argv);
        }
    }
    #endif

    return CMD_SUCCESS;
}
//Add by sammy@2018/11/8
DEFUN (vty_port_attr_conf_auto_negotiation,
    vty_port_attr_conf_auto_negotiation_cmd,
    "port auto-negotiation (enable|disable)",
    CMD_PORT_CONFIG
    "Auto negotiation configuration\n"
    "Enable auto negotiation\n"
    "Disable auto negotiation\n")
{
    int index = 0;
    sw_port_attr attr;
    u32_t port_id, port;
    int rv = 0;
    oltport pbmp;

    clear_oltport(pbmp);

    identify_node_to_set_port_bit(&port, vty, &pbmp);

    memset(&attr, 0x00, sizeof(attr));

    if(!strcmp(argv[index], "enable")){
      attr.auto_neg = TRUE;
    }else{
      attr.auto_neg = FALSE;
    }
    attr.flags |= PORT_ATTR_AN;

    if(attr.flags){
        /*set port attribute*/
        rv = sw_bsp_set_port_attr(pbmp, &attr, port);
        if(rv){
            SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
            PRINT_SW_PORT_CHECK_RV("PORT attribute set",rv);
        }
    }/*else{
        //get all port configuration and information
        vty_get_all_port_configuration(vty, port);
    }*/

     return CMD_SUCCESS;
}

DEFUN (vty_port_attr_conf_auto_negotiation_range,                                     
    vty_port_attr_conf_auto_negotiation_range_cmd,                                    
    "port auto-negotiation (enable|disable)",                                   
    CMD_PORT_CONFIG                                                             
    "Auto negotiation configuration\n"                                           
    "Enable auto negotiation\n"                                                 
    "Disable auto negotiation\n")
{
   int port = 0;      
   if(GE_MULTI_NODE == vty->node){
      for(port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++){
         vty->env.ge_port_id = port;
         vty_port_attr_conf_auto_negotiation(self, vty, argc, argv);
      }
   }
#ifdef XGE_SUPPORT
   else if(XGE_MULTI_NODE == vty->node){
      for(port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++){
         vty->env.xge_port_id = port;
         vty_port_attr_conf_auto_negotiation(self, vty, argc, argv);
      }
   }
#endif   

   return CMD_SUCCESS;
}

DEFUN (vty_port_attr_conf_isolation,
    vty_port_attr_conf_isolation_cmd,
    "port isolation (enable|disable)",
    CMD_PORT_CONFIG
    CMD_PORT_ISOLATION_PROMPT
    CMD_ENABLE_PROMPT
    CMD_DISABLE_PROMPT)
{
    sw_port_attr attr;
    u32_t port_id, port;
    int rv = 0;
    oltport pbmp;

    clear_oltport(pbmp);

    identify_node_to_set_port_bit(&port, vty, &pbmp);

    memset(&attr, 0x00, sizeof(attr));

    if(!strcmp(argv[0], "enable"))
    {
        attr.iso_enable = TRUE;
    }
    else
    {
        attr.iso_enable = FALSE;
    }

    attr.flags |= PORT_ATTR_ISO;
    rv = sw_bsp_set_port_attr(pbmp, &attr, port);
    if(rv){
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        PRINT_SW_PORT_CHECK_RV("PORT attribute set",rv);
    }
    return CMD_SUCCESS;
}

DEFUN (vty_port_attr_conf_isolation_range,
    vty_port_attr_conf_isolation_range_cmd,
    "port isolation (enable|disable)",
    CMD_PORT_CONFIG
    CMD_PORT_ISOLATION_PROMPT
    CMD_ENABLE_PROMPT
    CMD_DISABLE_PROMPT)

{
    int port_id = 0;
    if(GPON_MULTI_NODE == vty->node){
        for(port_id = vty->env.pon_id_s; port_id <= vty->env.pon_id_e; port_id++){
             vty->env.pon_port_id = port_id;
             vty_port_attr_conf_isolation(self, vty, argc, argv);
        }
    }else if(GE_MULTI_NODE == vty->node){
        for(port_id = vty->env.ge_id_s; port_id <= vty->env.ge_id_e; port_id++){
             vty->env.ge_port_id = port_id;
             vty_port_attr_conf_isolation(self, vty, argc, argv);
        }
    }
    #ifdef XGE_SUPPORT
    else if(XGE_MULTI_NODE == vty->node){                                       
        for(port_id = vty->env.xge_id_s; port_id <= vty->env.xge_id_e; port_id++){
             vty->env.xge_port_id = port_id;                                     
             vty_port_attr_conf_isolation(self, vty, argc, argv);               
        }                                                                       
    }
    #endif
    return CMD_SUCCESS;

}

DEFUN (
     vty_port_strom_ctrl,
     vty_port_strom_ctrl_cmd,
     "port storm-control (unicast|multicast|broadcast) pps <2-1488100>",
     CMD_PORT_CONFIG
     "Port storm control\n"
     "Unicast storm control\n"
     "Multicast storm control\n"
     "Broadcast storm control\n"
     "Type pps\n"
     "Value: <2-1488100>\n")
{
    u32_t port, port_id;
    sw_port_storm_config config;
    int rv = 0;
    oltport pbmp;
    clear_oltport(pbmp);
    memset(&config, 0x00, sizeof(config));

    identify_node_to_set_port_bit(&port, vty, &pbmp);

    if(!strcmp(argv[0], "unicast")){
        config.flags = SW_STORM_RATE_DLF;
    }else if(!strcmp(argv[0], "multicast")){
        config.flags = SW_STORM_RATE_MCAST;
    }else if(!strcmp(argv[0], "broadcast")){
        config.flags = SW_STORM_RATE_BCAST;
    }
    config.pps = atoi(argv[1]);
    rv = sw_bsp_set_port_storm_ctrl(pbmp, &config);
    if(rv){
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        PRINT_SW_PORT_CHECK_RV("Port storm control set",rv);
    }

    return CMD_SUCCESS;
}

DEFUN (
     vty_port_strom_ctrl_range,
     vty_port_strom_ctrl_range_cmd,
     "port storm-control (unicast|multicast|broadcast) pps <2-1488100>",
     CMD_PORT_CONFIG
     "Port storm control\n"
     "Unicast storm control\n"
     "Multicast storm control\n"
     "Broadcast storm control\n"
     "Type pps\n"
     "Value: <2-1488100>\n")
{
    int i = 0;
    if(GPON_MULTI_NODE == vty->node){
        for(i = vty->env.pon_id_s; i <= vty->env.pon_id_e; i++){
             vty->env.pon_port_id = i;
             vty_port_strom_ctrl(self, vty, argc, argv);
        }
    }else if(GE_MULTI_NODE == vty->node){
        for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){
             vty->env.ge_port_id = i;
             vty_port_strom_ctrl(self, vty, argc, argv);
        }
    }
    #ifdef XGE_SUPPORT
    else if(XGE_MULTI_NODE == vty->node){
        for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){
             vty->env.xge_port_id = i;
             vty_port_strom_ctrl(self, vty, argc, argv);
        }
    }
    #endif
    return CMD_SUCCESS;
}

DEFUN (
     vty_port_strom_ctrl_reset,
     vty_port_strom_ctrl_reset_cmd,
     "port storm-control reset (unicast|multicast|broadcast|all)",
     CMD_PORT_CONFIG
     "Port storm control\n"
     "reset storm control\n"
     "Unicast storm control\n"
     "Multicast storm control\n"
     "Broadcast storm control\n"
     )
{
	u32_t port;
	sw_port_storm_config config;
	int rv = 0;
	oltport pbmp;
	clear_oltport(pbmp);
	memset(&config, 0x00, sizeof(config));
	identify_node_to_set_port_bit(&port, vty, &pbmp);

	if(strcmp(argv[0],"all")) {
		if(!strcmp(argv[0], "unicast")){
		  config.flags = SW_STORM_RATE_DLF_RESET;
		}else if(!strcmp(argv[0], "multicast")){
		  config.flags = SW_STORM_RATE_MCAST_RESET;
		}else if(!strcmp(argv[0], "broadcast")){
		  config.flags = SW_STORM_RATE_BCAST_RESET;
		}
		config.pps = 0;
		rv = sw_bsp_set_port_storm_ctrl(pbmp, &config);
	}
	else {
		config.flags = SW_STORM_RATE_ALLCAST_RESET;
		config.pps = 0;
		rv = sw_bsp_set_port_storm_ctrl(pbmp, &config);
	}
    if(rv){
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        PRINT_SW_PORT_CHECK_RV("Port storm control set to default",rv);
    }
    
	return CMD_SUCCESS;
}

DEFUN (
     vty_port_strom_ctrl_reset_range,
     vty_port_strom_ctrl_reset_range_cmd,
     "port storm-control reset (unicast|multicast|broadcast|all)",
     CMD_PORT_CONFIG
     "Port storm control\n"
     "reset storm control\n"
     "Unicast storm control\n"
     "Multicast storm control\n"
     "Broadcast storm control\n"
     )
{
    int i = 0;
    if(GPON_MULTI_NODE == vty->node){
        for(i = vty->env.pon_id_s; i <= vty->env.pon_id_e; i++){
             vty->env.pon_port_id = i;
             vty_port_strom_ctrl_reset(self, vty, argc, argv);
        }
    }else if(GE_MULTI_NODE == vty->node){
        for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){
             vty->env.ge_port_id = i;
             vty_port_strom_ctrl_reset(self, vty, argc, argv);
        }
    }
    #ifdef XGE_SUPPORT
    else if(XGE_MULTI_NODE == vty->node){
        for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){
             vty->env.xge_port_id = i;
             vty_port_strom_ctrl_reset(self, vty, argc, argv);
        }
    }
    #endif
    return CMD_SUCCESS;
}

DEFUN (
     show_vty_port_strom_ctrl,
     show_vty_port_strom_ctrl_cmd,
     "show storm-control",
     CMD_PORT_CONFIG
     "Port storm control\n")
{
    u32_t port_id, port;
    sw_port_storm_config config[SW_PORT_STORM_CTRL_TYPE_COUNT];
    int rv = 0;
    u8_t portname[8];
    oltport pbmp;
    clear_oltport(pbmp);
    memset(config, 0x00, sizeof(config));
    memset(portname, 0x00, sizeof(portname));

    identify_node_to_set_port_bit(&port, vty, &pbmp);

    if(GE_NODE == vty->node ||  GE_MULTI_NODE == vty->node){
        sprintf(portname, "GE%02d", vty->env.ge_port_id);
    }else if(GPON_OLT_NODE == vty->node || GPON_MULTI_NODE == vty->node){
        sprintf(portname, "PON%02d", vty->env.pon_port_id);
    }
#ifdef XGE_SUPPORT
    else if(XGE_NODE == vty->node || XGE_MULTI_NODE == vty->node){
        sprintf(portname, "XGE%02d", vty->env.xge_port_id);
    }
#endif

    rv = sw_bsp_get_port_storm_ctrl(pbmp, config, SW_PORT_STORM_CTRL_TYPE_COUNT);
    PRINT_SW_PORT_CHECK_RV("Port storm control get", rv);

    vty_out(vty, "Port %s storm control:%s", portname, VTY_NEWLINE);
    vty_out(vty, "Broadcast pps: %d%s", config[SW_PORT_BCAST_STORM_CTRL].pps, VTY_NEWLINE);
    vty_out(vty, "Multicast pps: %d%s", config[SW_PORT_MCAST_STORM_CTRL].pps, VTY_NEWLINE);
    vty_out(vty, "Unicast pps: %d%s", config[SW_PORT_DLF_STORM_CTRL].pps, VTY_NEWLINE);
        
    return CMD_SUCCESS;
}

DEFUN (
     show_vty_port_strom_ctrl_range,
     show_vty_port_strom_ctrl_range_cmd,
     "show storm-control",
     CMD_PORT_CONFIG
     "Port storm control\n")
{
   int port = 0;
   if(GPON_MULTI_NODE == vty->node){
      for(port = vty->env.pon_id_s; port <= vty->env.pon_id_e; port++){
         vty->env.pon_port_id = port;
         show_vty_port_strom_ctrl(self, vty, argc, argv);
      }
   }      
   else if(GE_MULTI_NODE == vty->node){
      for(port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++){
         vty->env.ge_port_id = port;
         show_vty_port_strom_ctrl(self, vty, argc, argv);
      }
   }
#ifdef XGE_SUPPORT
   else if(XGE_MULTI_NODE == vty->node){
      for(port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++){
         vty->env.xge_port_id = port;
         show_vty_port_strom_ctrl(self, vty, argc, argv);
      }
   }
#endif
   
   return CMD_SUCCESS;
}

DEFUN (
     vty_port_rate_limit_pon,
     vty_port_rate_limit_pon_cmd,
     "port rate-limit (egress <64-2500000> |ingress <64-1200000> )",
     CMD_PORT_CONFIG
     "PON Port rate limit configuration\n"
     "Egress rate limit\n"
     "Rate limit\n"
     "Ingress rate limit\n"
     "Rate limit\n")
{
    u32_t port_id = 0, port;
    oltport pbmp;
    int rv = RT_OK;	
    uint64_t rsv[42] = {0};	
    u32_t port_rate = 0;
    clear_oltport(pbmp);
    
    identify_node_to_set_port_bit(&port, vty, &pbmp);
    port_rate = atoi(argv[1]);
    PRINT_LOG(PRINT_VAL, "phy_port=%d port_rate=%d", port, port_rate);
    if(!strcmp(argv[0], "ingress")){
	rv = sw_bsp_set_port_rate_ingress(pbmp, port, port_rate);
	if(rv)
	    vty_out(vty, "  Error, set port rate ingress failed. (%d) for pon:%d %s", rv,port, VTY_NEWLINE);
    }else if(!strcmp(argv[0], "egress")){
        rv = sw_bsp_set_port_rate_egress(pbmp, port, port_rate);
	if(rv)
	    vty_out(vty, "  Error, set port rate egress failed (%d) for pon:%d %s",rv,port, VTY_NEWLINE);
    }else
        return CMD_SUCCESS;
    return CMD_SUCCESS;
}
DEFUN (
     vty_port_rate_limit_ge,
     vty_port_rate_limit_ge_cmd,
     "port rate-limit (egress|ingress) <64-1000000>",
     CMD_PORT_CONFIG
     "GE Port rate limit configuration\n"
     "Egress rate limit\n"
     "Ingress rate limit\n"
     "Rate limit\n")
{
    u32_t port_id = 0, port;
    oltport pbmp;
    int rv = RT_OK;	
    uint64_t rsv[42] = {0};	
    u32_t port_rate = 0;
    clear_oltport(pbmp);
    
    identify_node_to_set_port_bit(&port, vty, &pbmp);
 
    port_rate = atoi(argv[1]);
    PRINT_LOG(PRINT_VAL, "phy_port=%d port_rate=%d", port, port_rate);
    if(!strcmp(argv[0], "ingress")){
	rv = sw_bsp_set_port_rate_ingress(pbmp, port, port_rate);
	if(rv)
	    vty_out(vty, "  Error, set port rate ingress failed. (%d) for ge:%d %s", rv,port-SYS_PON_PORT_MAX, VTY_NEWLINE);
    }else if(!strcmp(argv[0], "egress")){
        rv = sw_bsp_set_port_rate_egress(pbmp, port, port_rate);
	if(rv)
	    vty_out(vty, "  Error, set port rate egress failed. (%d) for ge:%d %s",rv, port-SYS_PON_PORT_MAX, VTY_NEWLINE);
    }else
        return CMD_SUCCESS;
    return CMD_SUCCESS;
}

DEFUN (
     vty_port_rate_limit_xge,
     vty_port_rate_limit_xge_cmd,
     "port rate-limit (egress|ingress) <64-10000000>",
     CMD_PORT_CONFIG
     "XGE Port rate limit configuration\n"
     "Egress rate limit\n"
     "Ingress rate limit\n"
     "Rate limit\n")
{
    u32_t port_id = 0, port;
    oltport pbmp;
    int rv = RT_OK;	
    uint64_t rsv[42] = {0};	
    u32_t port_rate = 0;
    clear_oltport(pbmp);
    
    identify_node_to_set_port_bit(&port, vty, &pbmp);
    
    port_rate = atoi(argv[1]);
    PRINT_LOG(PRINT_VAL, "phy_port=%d port_rate=%d", port, port_rate);
    if(!strcmp(argv[0], "ingress")){
	rv = sw_bsp_set_port_rate_ingress(pbmp, port, port_rate);
	if(rv)
	    vty_out(vty, "  Error, set port rate ingress failed. (%d) for xge:%d %s", rv, port-(SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX), VTY_NEWLINE);
    }else if(!strcmp(argv[0], "egress")){
        rv = sw_bsp_set_port_rate_egress(pbmp, port, port_rate);
	if(rv)
	    vty_out(vty, "  Error, set port rate egress failed. (%d) for xge:%d %s",port-(SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX), rv, VTY_NEWLINE);
    }else
        return CMD_SUCCESS;

    return CMD_SUCCESS;
}

DEFUN (
     vty_port_rate_limit_range,
     vty_port_rate_limit_range_cmd,
     "port rate-limit (egress <64-2500000> |ingress <64-1200000> )",
     CMD_PORT_CONFIG
     "PON Port rate limit configuration\n"
     "Egress rate limit\n"
     "Rate limit\n"
     "Ingress rate limit\n"
     "Rate limit\n")
{
    int i = 0;
    if(GPON_MULTI_NODE == vty->node){
        for(i = vty->env.pon_id_s; i <= vty->env.pon_id_e; i++){
             vty->env.pon_port_id = i;
             vty_port_rate_limit_pon(self, vty, argc, argv);
        }
    }else if(GE_MULTI_NODE == vty->node){
        for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){
             vty->env.ge_port_id = i;
             vty_port_rate_limit_ge(self, vty, argc, argv);
        }
    }
    #ifdef XGE_SUPPORT
    else if(XGE_MULTI_NODE == vty->node){
        for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){
             vty->env.xge_port_id = i;
             vty_port_rate_limit_xge(self, vty, argc, argv);
        }
    }
    #endif
    return CMD_SUCCESS;
}

DEFUN (
    no_vty_port_rate_limit,
    no_vty_port_rate_limit_cmd,
    "no rate-limit all",
    CMD_NO_STR
    "Port rate limit configuration\n"
    "Port rate limit reset to default.\n")
{
    u32_t port_id, port;
    sw_rate_cfg rate;
    int rv = 0;
    u8_t portname[8];
    oltport pbmp;
    sw_port_config_msg msg;

    clear_oltport(pbmp);
    
    identify_node_to_set_port_bit(&port, vty, &pbmp);
    
    if(GE_NODE == vty->node || GE_MULTI_NODE == vty->node){
	sprintf(portname, "GE%02d", vty->env.ge_port_id);
    }else if(GPON_OLT_NODE == vty->node || GPON_MULTI_NODE == vty->node){
	sprintf(portname, "PON%02d", vty->env.pon_port_id);
    }

#ifdef XGE_SUPPORT
    else if(XGE_NODE == vty->node || XGE_MULTI_NODE == vty->node){
	sprintf(portname, "XGE%02d", vty->env.xge_port_id);
    }
#endif
    memset(&msg, 0x00, sizeof(sw_port_config_msg));
    msg.pbmp = pbmp;
    msg.port_id = port;
    rv = sw_bsp_port_rate_limit_del(&msg);
    if(rv){
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        PRINT_SW_PORT_CHECK_RV("del rate limit failed",rv);
    }
    PRINT_LOG(PRINT_VAL, "port=%d type=%d type=%d", port, msg.type, msg.rsv);
    
    return CMD_SUCCESS;
}

DEFUN (
     no_vty_port_rate_limit_range,
    no_vty_port_rate_limit_range_cmd,
    "no rate-limit all",
    CMD_NO_STR
    "Port rate limit configuration\n"
    "Port rate limit reset to default.\n")
{
    int i = 0;
    if(GPON_MULTI_NODE == vty->node){
        for(i = vty->env.pon_id_s; i <= vty->env.pon_id_e; i++){
             vty->env.pon_port_id = i;
             no_vty_port_rate_limit(self, vty, argc, argv);
        }
    }else if(GE_MULTI_NODE == vty->node){
        for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){
             vty->env.ge_port_id = i;
             no_vty_port_rate_limit(self, vty, argc, argv);
        }
    }
    #ifdef XGE_SUPPORT
    else if(XGE_MULTI_NODE == vty->node){
        for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){
             vty->env.xge_port_id = i;
             no_vty_port_rate_limit(self, vty, argc, argv);
        }
    }
    #endif
    return CMD_SUCCESS;
}

DEFUN (
	show_vty_port_rate_limit,
	show_vty_port_rate_limit_cmd,
	"show rate-limit",
	CMD_PORT_CONFIG
	"Port rate limit configuration\n")
{
	u32_t port_id, port;
	sw_rate_cfg rate;
	int rv = 0;
	u8_t portname[8];
	oltport pbmp;
	sw_port_config_msg msg;

	clear_oltport(pbmp);
	memset(&rate, 0x00, sizeof(sw_rate_cfg));
	memset(portname, 0x00, sizeof(portname));

	identify_node_to_set_port_bit(&port, vty, &pbmp);
	
	if(GE_NODE == vty->node || GE_MULTI_NODE == vty->node){
	 sprintf(portname, "GE%02d", vty->env.ge_port_id);
	}else if(GPON_OLT_NODE == vty->node ||GPON_MULTI_NODE ==  vty->node ){
	 sprintf(portname, "PON%02d", vty->env.pon_port_id);
	}
#ifdef XGE_SUPPORT
	else if(XGE_NODE == vty->node || XGE_MULTI_NODE == vty->node ){
	 sprintf(portname, "XGE%02d", vty->env.xge_port_id);
	}
#endif
	vty_out(vty, "%5s %7s %10s %12s %s", "Port", "Type", "sec(kbps)", "burst(kbits)", VTY_NEWLINE);	
	//vty_out(vty, "%s %6s %9s %s", "Port", "Type", "sec(kbits)", VTY_NEWLINE);
	memset(&msg, 0x00, sizeof(sw_port_config_msg));
	msg.pbmp = pbmp;
	msg.port_id = port;

	msg.action = CMD_SWITCH_PORT_RATE_INGRESS_GET;
	rv = sw_bsp_get_port_rate_limit(&msg);
       if(rv!=0){
       SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
	PRINT_SW_PORT_CHECK_RV("get rate limit failed", rv);
        }
	PRINT_LOG(PRINT_VAL, "port=%d type=%d type=%d", port, msg.type, msg.rsv);

	if(msg.rsv)
		vty_out(vty, "%5s %7s %9d %11d %s", portname, "ingress", msg.rsv, RATE_LIMIT_BURST, VTY_NEWLINE);
	else
		vty_out(vty, "%5s %7s %9d %11d %s", portname, "ingress", 0, 0, VTY_NEWLINE);

	memset(&msg, 0x00, sizeof(sw_port_config_msg));
	msg.pbmp = pbmp;
	msg.port_id = port;

	msg.action = CMD_SWITCH_PORT_RATE_EGRESS_GET;
	rv = sw_bsp_get_port_rate_limit(&msg);
        if(rv!=0)
        {
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
	PRINT_SW_PORT_CHECK_RV("get rate limit failed", rv);
        }
	PRINT_LOG(PRINT_VAL, "port=%d type=%d type=%d", port, msg.type, msg.rsv);
	if(msg.rsv)
		vty_out(vty, "%5s %7s %9d %11d %s", portname, "egress", msg.rsv, RATE_LIMIT_BURST, VTY_NEWLINE);
	else
		vty_out(vty, "%5s %7s %9d %11d %s", portname, "egress", 0, 0, VTY_NEWLINE);


	return CMD_SUCCESS;
}

DEFUN (
        show_vty_port_rate_limit_range,
        show_vty_port_rate_limit_range_cmd,
        "show rate-limit",
        CMD_PORT_CONFIG
        "Port rate limit configuration\n")
{
        int i =0;
          if(GPON_MULTI_NODE == vty->node){
          for(i = vty->env.pon_id_s; i <= vty->env.pon_id_e; i++){
              vty->env.pon_port_id = i;
             show_vty_port_rate_limit(self, vty, argc, argv);
           }
        }
          else if(GE_MULTI_NODE == vty->node){
            for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){
              vty->env.ge_port_id = i;
                show_vty_port_rate_limit(self, vty, argc, argv);
           }
        }
#ifdef XGE_SUPPORT	  
        else if(XGE_MULTI_NODE == vty->node){
         for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){
              vty->env.xge_port_id = i;
           show_vty_port_rate_limit(self, vty, argc, argv);
           }
        }
#endif
           return CMD_SUCCESS;
}


DEFUN (
     vty_port_enable,
     vty_port_enable_cmd,
     "port (enable|disable)",
     CMD_PORT_CONFIG
     "Port enable\n"
     "Port disable\n")
{
    int index = 0;
    index = 0;
    sw_port_attr attr;
    u32_t port_id, port;
    int rv = 0;
    oltport pbmp;
    UINT8 device_id = 0;
    gpon_plat_msg msg = {0};
    UINT8 *p_flag;
    #ifndef USE_NEW_LICENSE  //added by mandy @20201009
	/* Added by Anthony@20190319 for OLT license */
	if(g_license_expired == 1)
		return CMD_SUCCESS;
    #endif
	
    clear_oltport(pbmp);
    if(GE_NODE == vty->node || GE_MULTI_NODE == vty->node){
		port_id = vty->env.ge_port_id;
		port = geport_to_index(port_id);        		
		set_geport_bit(port_id, pbmp);	
    }else if(GPON_OLT_NODE == vty->node || GPON_MULTI_NODE == vty->node){
		port_id = vty->env.pon_port_id;
		port = ponport_to_index(port_id);
		/* for psg port,admin state enable/disable restricted */
		gpon_plat_msg psg_msg = {0};
		gpon_psg_config_t *psgCfg;
		int i;
                rv = bsp_gpon_olt_psg_get_all(&psg_msg);
  		if(CMD_SUCCESS != rv){
        	     vty_out(vty, "  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE);
        	     return CMD_SUCCESS;
    		}

		psgCfg = (gpon_psg_config_t *)&psg_msg;

    		for(i = 0; i < PON_PSG_NUM; i++)
    		{
            	    if(!psgCfg[i].valid) continue;
		    if(port_id == psgCfg[i].pri.pon_id ||port_id == psgCfg[i].sec.pon_id)
		    {
        	       vty_out(vty, "pon port is a part of psg group %d..cannot change admin state%s",i+1,VTY_NEWLINE);
               	       return CMD_SUCCESS;
		    }
		}
        		
		device_id = vty->env.device_id;
		set_ponport_bit(port_id,pbmp);
		msg.dev_id = device_id;
		msg.pon_id = port_id - 1;
		p_flag = (UINT8 *)msg.msg;
    }
#ifdef XGE_SUPPORT
    else if(XGE_NODE == vty->node || XGE_MULTI_NODE == vty->node){
		port_id = vty->env.xge_port_id;
		port = xgeport_to_index(port_id);
        set_xgeport_bit(port_id,pbmp);
    }
#endif   
    memset(&attr, 0x00, sizeof(attr));

    //duplex
    if(!strcmp(argv[0], "enable")){
        attr.state = TRUE;
	if(GPON_OLT_NODE == vty->node || GPON_MULTI_NODE == vty->node){
		*p_flag = FALSE;
	}
    }else{
        attr.state = FALSE;
	if(GPON_OLT_NODE == vty->node || GPON_MULTI_NODE == vty->node){
		*p_flag = TRUE;
	}
    }
    attr.flags |= PORT_ATTR_STATE;

    //set port attribute
    rv = sw_bsp_set_port_attr(pbmp, &attr, port);
    if(rv){
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
        PRINT_SW_PORT_CHECK_RV("PORT enable set",rv); 
    }
    //
    //    #endif For GPON Ports, we need to shutdown/resume their operation as well when we are disabling or enabling port
    if(GPON_OLT_NODE == vty->node || GPON_MULTI_NODE == vty->node){
	rv = bsp_gpon_olt_shutdown_set(&msg);
	if(CMD_SUCCESS != rv){
            if(GPON_OLT_RT_PON_BEEN_SHUTDOWN == rv){
                vty_out(vty, "  Failure: The PON %d has been shutdown!%s",port, VTY_NEWLINE);
            }
            else if(GPON_OLT_RT_PON_BEEN_WORKING == rv){
                vty_out(vty, "  Failure: The PON %d is already working!%s",port, VTY_NEWLINE);
            }
            else{
                vty_out(vty, "  Error: Operation fail[%d] on PON %d !%s", rv,port, VTY_NEWLINE);
            }
        }
    }
    return CMD_SUCCESS;
}

DEFUN (
     vty_port_enable_range,
     vty_port_enable_range_cmd,
     "port (enable|disable)",
     CMD_PORT_CONFIG
     "Port enable\n"
     "Port disable\n")
{
    int port_id = 0;
    if(GPON_MULTI_NODE == vty->node){
        for(port_id = vty->env.pon_id_s; port_id <= vty->env.pon_id_e; port_id++){
             vty->env.pon_port_id = port_id;
             vty_port_enable(self, vty, argc, argv);
        }
    }else if(GE_MULTI_NODE == vty->node){
        for(port_id = vty->env.ge_id_s; port_id <= vty->env.ge_id_e; port_id++){
             vty->env.ge_port_id = port_id;
             vty_port_enable(self, vty, argc, argv);
        }
    }
    #ifdef XGE_SUPPORT
    else if(XGE_MULTI_NODE == vty->node){
        for(port_id = vty->env.xge_id_s; port_id <= vty->env.xge_id_e; port_id++){
             vty->env.xge_port_id = port_id;
             vty_port_enable(self, vty, argc, argv);
        }
    }
    #endif
    return CMD_SUCCESS;

}

#ifdef XGE_SUPPORT

DEFUN (
     vty_interface_xge,
     vty_interface_xge_cmd,
     "interface xge SLOT_ID/PORT_ID",
     //"interface xge "CMD_XGE_PORT_STR,
     CMD_INTERFACE_STR
     CMD_XGE_INF
     CMD_GE_SLOT_PORT_ID)
{
    bcm_port_t xge_id = 0;
    bcm_port_t slot_id = 0;	
	uint8 str_port[4] = {0};
	uint8 *ptr = NULL;	
	int len = strlen(argv[0]);
	
	ptr = strchr(argv[0], '/');
	if(ptr == NULL){
		vty_out(vty, "it's should be 0/1-2.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	if(len > 3){
		vty_out(vty, "it's too long, should be 0/1-2.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	if(len < 3){
		vty_out(vty, "it's too short, should be 0/1-2.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
		
    memcpy(str_port, argv[0], len);
    VTY_SLOT_XGE_FORMAT_PARSE(slot_id, xge_id, str_port);
	PRINT_LOG(PRINT_VAL, "xge_id:%d", xge_id);
    
    vty->node = XGE_NODE;	
	vty->env.device_id = slot_id;
    vty->env.xge_port_id = xge_id;
    
    return CMD_SUCCESS;
}
#endif
#ifdef XGE_SUPPORT
DEFUN (vty_interface_xge_range,
       vty_interface_xge_cmd_range,
        "interface range xge from SLOT_ID/PORT_ID  to xge  SLOT_ID/PORT_ID",
        CMD_INTERFACE_STR
        CMD_RANGE_STR
        CMD_XGE_INF
        CMD_FROM_STR
        CMD_XGE_ID_FORMAT_PROMPT
        CMD_TO_STR
        CMD_XGE_INF
        CMD_XGE_ID_FORMAT_PROMPT)
{
         
          
          bcm_port_t xge_id_e = 0;
          bcm_port_t xge_id_s = 0;
          bcm_port_t slot_id_e = 0;
          bcm_port_t slot_id_s = 0;
          uint8 str_port[4] = {0},str_port_t[4] = {0};
          int len = strlen(argv[0]);
          uint8 *ptr = NULL;
          ptr = strchr(argv[0], '/');  
           if(ptr == NULL){
                  vty_out(vty, "  Error, it's should be 0/1-2.%s", VTY_NEWLINE);
                  return CMD_SUCCESS;
         }

           if(len > 3){
                    vty_out(vty, "  Error, it's too long, should be 0/1-2.%s", VTY_NEWLINE);
                    return CMD_SUCCESS;
         }

           if(len < 3){
                    vty_out(vty, "  Error, it's too short, should be 0/1-2.%s", VTY_NEWLINE);
                    return CMD_SUCCESS;
         }
        memcpy(str_port, argv[0], len);
         ptr = strchr(argv[1], '/');

         if(ptr == NULL){
                   vty_out(vty, "  Error, it's should be 0/1-2.%s", VTY_NEWLINE);
                   return CMD_SUCCESS;
         }

           if(len > 3){
                    vty_out(vty, "  Error, it's too long, should be 0/1-2.%s", VTY_NEWLINE);
                    return CMD_SUCCESS;
         }

           if(len < 3){
                    vty_out(vty, "  Error, it's too short, should be 0/1-2.%s", VTY_NEWLINE);
                    return CMD_SUCCESS;
         }
        memcpy(str_port_t, argv[1], len);
        VTY_SLOT_XGE_FORMAT_PARSE(slot_id_s,xge_id_s,str_port);
        VTY_SLOT_XGE_FORMAT_PARSE(slot_id_e,xge_id_e,str_port_t);
       
       if(xge_id_s >= xge_id_e){
             vty_out(vty, "  Error, Range value should be in a ascending order and should not be same always. %s", VTY_NEWLINE);
                   return CMD_SUCCESS;
          }
     
         vty->node = XGE_MULTI_NODE;
          vty->env.device_id = slot_id_s;
          vty->env.xge_id_s = xge_id_s;
          vty->env.device_id = slot_id_e;
          vty->env.xge_id_e = xge_id_e;

    return CMD_SUCCESS;
}

#endif

#define VTY_PORT_VLAN_DEFU
DEFUN (
     vty_port_vlan_mode,
     vty_port_vlan_mode_cmd,
     "vlan mode (access|trunk|hybrid)",
     CMD_VLAN_CONFIG
     CMD_VLAN_MODE_CONFIG
     CMD_VLAN_MODE_ACCESS
     CMD_VLAN_MODE_TRUNK
     CMD_VLAN_MODE_HYBRID)
{
    PORT_TYPE_t type;
    u32_t port_id, port;
    int rv = 0;
    oltport pbmp;

    clear_oltport(pbmp);
    
    identify_node_to_set_port_bit(&port, vty, &pbmp);
   
    if(!strcmp(argv[0], "access")){
        type = PORT_TYPE_ACCESS;
    }else if(!strcmp(argv[0], "trunk")){
        type = PORT_TYPE_TRUNK;
    }else{
        type = PORT_TYPE_HYBRID;
    }
    rv = sw_bsp_set_port_type(pbmp, type);
    if(rv)
    {
       SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
       PRINT_SW_PORT_CHECK_RV("PORT type set",rv);
    }
    return CMD_SUCCESS;
}

DEFUN (
     vty_port_vlan_mode_range,                                                        
     vty_port_vlan_mode_range_cmd,                                                    
     "vlan mode (access|trunk|hybrid)",                                         
     CMD_VLAN_CONFIG                                                            
     CMD_VLAN_MODE_CONFIG                                                       
     CMD_VLAN_MODE_ACCESS                                                       
     CMD_VLAN_MODE_TRUNK                                                        
     CMD_VLAN_MODE_HYBRID) 
{
   int i = 0;
   if(GPON_MULTI_NODE == vty->node){
      for(i = vty->env.pon_id_s; i <= vty->env.pon_id_e; i++){
         vty->env.pon_port_id = i;
         vty_port_vlan_mode(self, vty, argc, argv);
      }
   }      
   else if(GE_MULTI_NODE == vty->node){
      for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){
         vty->env.ge_port_id = i;
         vty_port_vlan_mode(self, vty, argc, argv);
      }
   }
#ifdef XGE_SUPPORT
   else if(XGE_MULTI_NODE == vty->node){
      for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){
         vty->env.xge_port_id = i;
         vty_port_vlan_mode(self, vty, argc, argv);
      }
   }
#endif
   return CMD_SUCCESS;
}

int check_vlan_id_exist(struct vty *vty, const char *vlanlist)
{

	char *t_port = (char *)vlanlist, *t_i = NULL;
	int startp = 0, endp = 0;
	char *s[SW_VLAN_ID_MAX], *t = NULL;
	int vid = 0;
	int shmid;
	void *shm = NULL;
	vlan_table *vlan = NULL;
	int i= 0, rv = CMD_SUCCESS;
	int check_error = 0;
	int vlan_list[SW_VLAN_ID_MAX];
	int vlan_count = 0;
	int error_count = 0;
	int v = 0, k = 0;

	if(!t_port){
		return RT_ERR_PARAM;
	}
	t_i = t_port;
	while(*t_i != '\0' && (*t_i == '-' || *t_i == ',' || isdigit(*t_i))){
		t_i++;
	}
	if(*t_i != '\0'){
		return RT_ERR_PARAM;
	}
	while(s[i] = strtok(t_port, ",")){
		t_port = NULL;

		if(t = strstr(s[i], "-")){
			startp = atoi(s[i]) - 1;    //regarding vlan index table
			endp = atoi(++t);
			if((startp < SW_VLAN_ID_MIN)||(startp > SW_VLAN_ID_MAX)){
				return RT_ERR_PARAM;
			}
			if((endp < SW_VLAN_ID_MIN)||(endp > SW_VLAN_ID_MAX)){
				return RT_ERR_PARAM;
			}
			if(endp < startp){
				return RT_ERR_PARAM;
			}
			for (v = startp; v <= endp; v++)
				vlan_list[vlan_count++] = v;
		}else{
			startp = atoi(s[i]);
			if (startp < SW_VLAN_ID_MIN || startp > SW_VLAN_ID_MAX)
				return RT_ERR_PARAM;

			vlan_list[vlan_count++] = startp;
		}
		i++;
	}
	vlan = (vlan_table *)get_share_memory(&shmid, (key_t)KEY_GET_VLAN_ALL, SW_VLAN_ID_MAX*sizeof(vlan_table));
	rv = sw_bsp_get_vlan_all();

	if(rv){
		vty_out(vty, " Error: Get vlan fail! %s",VTY_NEWLINE);
		share_memory_remove(vlan);
		share_memory_delete(shmid);
		return CMD_SUCCESS;
	}
	for (k = 0; k < vlan_count; k++) {
		vid = vlan_list[k] - 1;   // VLAN table index

		if (vlan[vid].state != TRUE) {
			check_error = 1;
			error_count += 1;
			vty_out(vty, "Vlan_id[%d] Does Not Exist! %s",
					vlan_list[k], VTY_NEWLINE);
		}
	}
	share_memory_remove(vlan);
	share_memory_delete(shmid);

	if(check_error) return error_count;
	return CMD_SUCCESS;
}

DEFUN (
     vty_port_vlan_list_config,
     vty_port_vlan_list_config_cmd,
     "vlan VLAN-LIST (tagged|untagged)",
     CMD_VLAN_CONFIG
     CMD_VLAN_LIST
     CMD_VLAN_TAGGED
     CMD_VLAN_UNTAGGED)
{
	/*Parse VLAN list*/
	int rv = CMD_SUCCESS;
	oltport pbmp;
	sw_port_vlan_tab_pbmp info;
	vlan_t vlan_id_s = 0, vlan_id_e = 0;
	u32_t port_id, port;
        char vlanCheck[MAX_VLAN_NUM];
        char vlanParse[MAX_VLAN_NUM];
        sw_port_vlan_tab vlan_tab;
        memset(&vlan_tab, 0, sizeof(vlan_tab));

	memset(&info, 0 ,sizeof(sw_port_vlan_tab_pbmp));

	clear_oltport(pbmp);

	if(argv[0] == NULL){
		SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty, "Parameter error. %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

    memset(vlanCheck, 0x00, sizeof(vlanCheck));
    memcpy(vlanCheck, argv[0], strlen(argv[0]) + 1);

    memset(vlanParse, 0x00, sizeof(vlanParse));
    memcpy(vlanParse, argv[0], strlen(argv[0]) + 1);
	rv = check_vlan_id_exist(vty, vlanCheck);   //check vlan id exist 

	if(rv){
		SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		if(rv == RT_ERR_PARAM){
			vty_out(vty, " parameter error/Vlan_id[%d] Does Not Exist! %s",rv,VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		vty_out(vty, " Error: One or more VLAN IDs do not exist: %d%s",rv,VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	identify_node_to_set_port_bit(&port, vty, &pbmp);
	rv = bsp_get_port_vlan_cfg(pbmp, &vlan_tab);
	if (rv) {
		vty_out(vty, "Error: Failed to get port VLAN configuration%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	if (vlan_tab.type == PORT_TYPE_ACCESS) {
		vty_out(vty,
				"Error: Port VLAN type is ACCESS. Tagged/Untagged VLAN configuration is not allowed.%s",
				VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	info.pbmp = pbmp;

	if(0 == strcmp(argv[1], "tagged"))
	{
		parse_vlan_list(vlanParse, SW_VLAN_ID_MIN, SW_VLAN_ID_MAX, &info.tab.tagged);
                rv = sw_bsp_set_port_vlans(info.pbmp, &info.tab, 1);
                if(rv){
                  SW_VTY_CHECK_VLAN_RV(rv, vlan_id_s, vlan_id_e);      
	        }
	}
	else if(0 == strcmp(argv[1], "untagged"))
	{
	if (vlan_tab.type == PORT_TYPE_TRUNK) {
		vty_out(vty,
	            "Error: Port VLAN type is TRUNK. Untagged VLAN configuration is not allowed.%s",
				VTY_NEWLINE);
		return CMD_SUCCESS;
	}
    parse_vlan_list(vlanParse, SW_VLAN_ID_MIN, SW_VLAN_ID_MAX, &info.tab.untagged);
                rv = sw_bsp_set_port_vlans(info.pbmp, &info.tab, 2);
                if(rv){                                                             
                   SW_VTY_CHECK_VLAN_RV(rv, vlan_id_s, vlan_id_e);             
                }
	}
	else
	{
		vty_out(vty, "Parameter error. %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;
}

DEFUN (                                                                         
       vty_port_vlan_list_config_range,                                                 
       vty_port_vlan_list_config_range_cmd,                                             
      "vlan VLAN-LIST (tagged|untagged)",                                        
       CMD_VLAN_CONFIG                                                            
       CMD_VLAN_LIST                                                              
       CMD_VLAN_TAGGED                                                            
       CMD_VLAN_UNTAGGED) 
       {
       int i = 0;
       if(GPON_MULTI_NODE == vty->node){
          for(i = vty->env.pon_id_s; i <= vty->env.pon_id_e; i++){
               vty->env.pon_port_id = i;
               vty_port_vlan_list_config(self, vty, argc, argv);
           }
       }      
       else if(GE_MULTI_NODE == vty->node){
           for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){
               vty->env.ge_port_id = i;
               vty_port_vlan_list_config(self, vty, argc, argv);
           }
       }       
#ifdef XGE_SUPPORT     
       else if(XGE_MULTI_NODE == vty->node){
           for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){
               vty->env.xge_port_id = i;
               vty_port_vlan_list_config(self, vty, argc, argv);
           }
       }       
#endif
       return CMD_SUCCESS;
} 


int vty_show_vlan_by_port_id_t(struct vty *vty, const char *vlanlist, char *port_buf[8])
{
	char *t_port = (char *)vlanlist, *t_i = NULL;
	int startp = 0, endp = 0;
	char *s[PBMP_WORD_WIDTH*PORT_SIZE], *t = NULL;
	int vid = 0;
	int shmid;
	void *shm = NULL;
	vlan_table *vlan = NULL;
	u8_t t_buf[256];
	u8_t *s_buf = NULL;
	int rv = 0 ,i = 0;
	char *rd = NULL, *rc = NULL;

	if(!t_port){
		return RT_ERR_PARAM;
	}
	t_i = t_port;
	while(*t_i != '\0' && (*t_i == '-' || *t_i == ',' || isdigit(*t_i))){
		t_i++;
	}
	if(*t_i != '\0'){
		return RT_ERR_PARAM;
	}
	while(s[i] = strtok(t_port, ",")){
		t_port = NULL;

		if(t = strstr(s[i], "-")){
			startp = atoi(s[i]) - 1;    //regarding vlan index table
			endp = atoi(++t);
			if((startp < SW_VLAN_ID_MIN)||(startp > SW_VLAN_ID_MAX)){
				return RT_ERR_PARAM;
			}
			if((endp < SW_VLAN_ID_MIN)||(endp > SW_VLAN_ID_MAX)){
				return RT_ERR_PARAM;
			}
			if(endp < startp){
				return RT_ERR_PARAM;
			}
		}else{
			startp = atoi(s[i]) - 1;   //regarding vlan index table
			endp = startp + 1;
			if((startp < SW_VLAN_ID_MIN)||(startp > SW_VLAN_ID_MAX)){
				return RT_ERR_PARAM;
			}


		}
		i++;
	}

	if(NULL == vty || port_buf == NULL){
		vty_out(vty, " Error: Get vlan fail! %s",VTY_NEWLINE);
		return CMD_SUCCESS;

	}

	vlan = (vlan_table *)get_share_memory(&shmid, (key_t)KEY_GET_VLAN_ALL, SW_VLAN_ID_MAX*sizeof(vlan_table));
	rv = sw_bsp_get_vlan_all();

	if(rv){
		vty_out(vty, " Error: Get vlan fail! %s",VTY_NEWLINE);
        share_memory_remove(vlan);
        share_memory_delete(shmid);
		return CMD_SUCCESS;
	}

	for(vid=startp; vid < endp; vid++){
		if(vlan[vid].state != TRUE){   //checking vlan id exists
			share_memory_remove(vlan);
			share_memory_delete(shmid);
			return ++vid;
		}

		memset(&t_buf, 0x00, sizeof(t_buf));
		s_buf = (u8_t *)format_panel_tagport(t_buf, vlan[vid].tagged_pbmp, vlan[vid].untagged_pbmp);
		rd = strstr(s_buf, port_buf);
		memset(&t_buf, 0x00, sizeof(t_buf));
		s_buf = (u8_t *)format_panel_untagport(t_buf, vlan[vid].tagged_pbmp, vlan[vid].untagged_pbmp);
		rc = strstr(s_buf, port_buf);

		if(rd == NULL && rc == NULL){
			share_memory_remove(vlan);
			share_memory_delete(shmid);
			return ++vid;
		}
	}

	share_memory_remove(vlan);
	share_memory_delete(shmid);
	return CMD_SUCCESS;
}

DEFUN (
     no_vty_port_vlan_list_config,
     no_vty_port_vlan_list_config_cmd,
     "no vlan VLAN-LIST",
     CMD_NO_STR
     CMD_VLAN_CONFIG
     CMD_VLAN_LIST)
{
	/*Parse VLAN list*/
	int rv = CMD_SUCCESS;
	oltport pbmp;
	sw_port_vlan_tab_pbmp info;
	u32_t port;
	char *port_type = NULL;
	int  *port_id = 0;
	char *port_buf[8] = {'\0'};
    char noVlanCheck[MAX_VLAN_NUM];

	if(argv[0] == NULL){
		vty_out(vty, "Parameter error. %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}


	if(GPON_OLT_NODE == vty->node){
		port_type = "PON";
		port_id = vty->env.pon_port_id;
	}else if(GE_NODE == vty->node){
		port_type = "GE";
		port_id = vty->env.ge_port_id;
	}else{
		port_type = "XGE";
		port_id = vty->env.xge_port_id;
	}

	if(PORT_ID_10 <= port_id){
		sprintf(port_buf,"%s%d",port_type,port_id);
	}else if(PORT_ID_MIN <= port_id){
		sprintf(port_buf,"%s0%d",port_type,port_id); //Adding zero for the ports less than 10 for ordering
	}else{
		vty_out(vty, " Invalid port! %s",VTY_NEWLINE);
		return CMD_SUCCESS;
	}

    memset(noVlanCheck, 0x00, sizeof(noVlanCheck));
    memcpy(noVlanCheck, argv[0], strlen(argv[0]) + 1);

	rv = vty_show_vlan_by_port_id_t(vty, noVlanCheck, &port_buf);

	if(rv){
		if(rv == RT_ERR_PARAM){
			vty_out(vty, " parameter error/Vlan_id[%d] Does Not Exist! %s",rv,VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		vty_out(vty, " Vlan_id[%d] Does Not Exist! %s",rv,VTY_NEWLINE);
		return CMD_SUCCESS;
	}


	memset(&info, 0 ,sizeof(sw_port_vlan_tab_pbmp));

	clear_oltport(pbmp);


	identify_node_to_set_port_bit(&port, vty, &pbmp);

	info.pbmp = pbmp;

	parse_vlan_list(argv[0], SW_VLAN_ID_MIN, SW_VLAN_ID_MAX, &info.tab.tagged);
	sw_bsp_del_port_vlans(info.pbmp, &info.tab, 1);

	parse_vlan_list(argv[0], SW_VLAN_ID_MIN, SW_VLAN_ID_MAX, &info.tab.untagged);
	sw_bsp_del_port_vlans(info.pbmp, &info.tab, 2);

	return CMD_SUCCESS;
}



DEFUN (no_vty_port_default_vlan_config,
       no_vty_port_default_vlan_config_cmd,
      "no port default-vlan",
      "Negate a command or set it to its defaults\n"
      "Set port configuration\n"
      "Default-vlan\n")
{
	int index = 0;
	u32_t port_id = 0, port;
	int rv = 0;
	oltport pbmp;
    sw_port_vlan_tab_pbmp info;
    clear_oltport(pbmp);
    char vlanParse[MAX_VLAN_NUM] = "1";
    vlan_t vlan_id_s = 0, vlan_id_e = 0;

    memset(&info, 0 ,sizeof(sw_port_vlan_tab_pbmp));
	identify_node_to_set_port_bit(&port, vty, &pbmp);
    info.pbmp = pbmp;

	//set port attribute
	rv = sw_bsp_set_port_default_vlan(pbmp, DEFAULT_PVID, port);
	if(rv){
            SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
	    PRINT_SW_PORT_CHECK_RV(" set default-vlan to DEFAULT_PVID ", rv);
    }
    parse_vlan_list(vlanParse, SW_VLAN_ID_MIN, SW_VLAN_ID_MAX, &info.tab.untagged);
    rv = sw_bsp_set_port_vlans(info.pbmp, &info.tab, 2);
    if(rv){
              SW_VTY_CHECK_VLAN_RV(rv, vlan_id_s, vlan_id_e);
    }
	return CMD_SUCCESS;
}


DEFUN (vty_port_default_vlan_config,
     vty_port_default_vlan_config_cmd,
     "port default-vlan "CMD_V_VLAN_ID,
     CMD_PORT_CONFIG
     CMD_VLAN_CONFIG
     CMD_VLAN_LIST)
     //CMD_VLAN_TAGGED
     //CMD_VLAN_UNTAGGED)
{
    int index = 0;
    u32_t port_id = 0, port;
    int rv = 0;
    oltport pbmp;
    sw_port_vlan_tab_pbmp info;
    u16_t vlan_id = 0;   
    vlan_t vlan_id_s = 0, vlan_id_e = 0;
    char vlanParse[MAX_VLAN_NUM]; 

    memset(&info, 0 ,sizeof(sw_port_vlan_tab_pbmp));
    clear_oltport(pbmp);

    identify_node_to_set_port_bit(&port, vty, &pbmp);
    info.pbmp = pbmp;

    memset(vlanParse, 0x00, sizeof(vlanParse));
    memcpy(vlanParse, argv[0], strlen(argv[0]) + 1);

    vlan_id = atoi(argv[0]);
    //set port attribute
    rv = sw_bsp_set_port_default_vlan(pbmp, vlan_id, port);
	if(rv == ERR_VLAN_NOT_EXISTS){
		if(GPON_MULTI_NODE == vty->node || GPON_OLT_NODE == vty->node){
                 vty_out(vty, "  Error, PON%d : VLAN(%d) does not exist %s",vty->env.pon_port_id,vlan_id,VTY_NEWLINE);
                }
                else if(GE_MULTI_NODE == vty->node || GE_NODE == vty->node) {
                         vty_out(vty, "  Error, GE%d  : VLAN(%d) does not exist  %s",vty->env.ge_port_id,vlan_id,VTY_NEWLINE);
                }
                else if( XGE_MULTI_NODE == vty->node || XGE_NODE == vty->node) {
                 vty_out(vty, "  Error, XGE%d : VLAN(%d) does not exist  %s",vty->env.xge_port_id,vlan_id,VTY_NEWLINE);
                }
	    return CMD_SUCCESS;
	}
    SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
    PRINT_SW_PORT_CHECK_RV(" default vlan set", rv);
    parse_vlan_list(vlanParse, SW_VLAN_ID_MIN, SW_VLAN_ID_MAX, &info.tab.untagged);
    rv = sw_bsp_set_port_vlans(info.pbmp, &info.tab, 2);
    if(rv){
              SW_VTY_CHECK_VLAN_RV(rv, vlan_id_s, vlan_id_e);
    }
    return CMD_SUCCESS;
}

DEFUN(vty_port_default_vlan_range,
      vty_port_default_vlan_range_cmd,
      "port default-vlan "CMD_V_VLAN_ID,
       CMD_PORT_CONFIG
       CMD_VLAN_CONFIG
       CMD_VLAN_LIST)
{      
      int i =0;
      if(GPON_MULTI_NODE == vty->node){
      for(i = vty->env.pon_id_s; i <= vty->env.pon_id_e; i++){
              vty->env.pon_port_id = i;
             vty_port_default_vlan_config(self, vty, argc, argv);
           }
      }      
      else if(GE_MULTI_NODE == vty->node){
      for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){
              vty->env.ge_port_id = i;
                vty_port_default_vlan_config(self, vty, argc, argv);
           }
        }
       else if(XGE_MULTI_NODE == vty->node){
       for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){
              vty->env.xge_port_id = i;
                vty_port_default_vlan_config(self, vty, argc, argv);
           }
        }
      return CMD_SUCCESS;
}
      
DEFUN (no_vty_port_default_vlan_range,
       no_vty_port_default_vlan_range_cmd,
       "no port default-vlan",
      "Negate a command or set it to its defaults\n"
      "Set port configuration\n"
      "Default-vlan\n")
{    

      int i =0;
      if(GPON_MULTI_NODE == vty->node){
      for(i = vty->env.pon_id_s; i <= vty->env.pon_id_e; i++){
              vty->env.pon_port_id = i;
            no_vty_port_default_vlan_config(self, vty, argc, argv);
           }
      }      
      else if(GE_MULTI_NODE == vty->node){
      for(i = vty->env.ge_id_s; i <= vty->env.ge_id_e; i++){
              vty->env.ge_port_id = i;
               no_vty_port_default_vlan_config(self, vty, argc, argv);
           }
        }
       else if(XGE_MULTI_NODE == vty->node){
       for(i = vty->env.xge_id_s; i <= vty->env.xge_id_e; i++){
              vty->env.xge_port_id = i;
               no_vty_port_default_vlan_config(self, vty, argc, argv);
           }
        }
      return CMD_SUCCESS;
}


 

DEFUN (vty_set_port_description,
       vty_set_port_description_cmd,
       "description STRING<1-32>",
       "Set the description for the current port\n"
       "Port's Description\n")
{
    oltport pbmp;
    u32_t port_id = 0;
    int ret = 0;
    int rv = 0;
    sw_port_attr attr;
    clear_oltport(pbmp);
    ret = identify_node_to_set_port_bit(&port_id, vty, &pbmp);
    if (strlen(argv[0]) > 32) {
            vty_out(vty, "Error: Description exceeds 32 characters.%s", VTY_NEWLINE);
                    return CMD_WARNING;
                        }
    memset(&attr, 0x00, sizeof(attr));
    strncpy(attr.description, argv[0], sizeof(attr.description) - 1);
    attr.description[sizeof(attr.description) - 1] = '\0';
    attr.flags |= PORT_ATTR_DESC;
    rv = sw_bsp_set_port_attr(pbmp,&attr, port_id);
    if (rv != 0) {
        if(GPON_MULTI_NODE == vty->node || GPON_OLT_NODE == vty->node){
	vty_out(vty, "  Error, PON%d :Unable to set description .%s",vty->env.pon_port_id,VTY_NEWLINE);
}
	else if (GE_MULTI_NODE == vty->node || GE_NODE == vty->node) {
	vty_out(vty, "  Error, GE%d : Unable to set description .%s",vty->env.ge_port_id,VTY_NEWLINE);
}
	else if (XGE_MULTI_NODE == vty->node || XGE_NODE == vty->node) {
        vty_out(vty, "  Error, XGE%d : Unable to set description.%s", vty->env.xge_port_id, VTY_NEWLINE);
}

	return CMD_WARNING;
   
}
    return CMD_SUCCESS;
}

DEFUN (
    vty_set_port_description_range,
    vty_set_port_description_range_cmd,
    "description STRING<1-32>",
    "Set the description for a range of ports\n"
    "Port's Description\n")
{
    int port_id = 0;

    
    if(GPON_MULTI_NODE == vty->node){
        for(port_id = vty->env.pon_id_s; port_id <= vty->env.pon_id_e; port_id++){
            vty->env.pon_port_id = port_id;
            vty_set_port_description(self, vty, argc, argv);
        }
    } else if(GE_MULTI_NODE == vty->node){
        for(port_id = vty->env.ge_id_s; port_id <= vty->env.ge_id_e; port_id++){
            vty->env.ge_port_id = port_id;
            vty_set_port_description(self, vty, argc, argv);
        }
    }
        #ifdef XGE_SUPPORT
   
         else if(XGE_MULTI_NODE == vty->node){
            for(port_id = vty->env.xge_id_s; port_id <= vty->env.xge_id_e; port_id++){
                vty->env.xge_port_id = port_id;
                vty_set_port_description(self, vty, argc, argv);
            }
        }
	#endif
    return CMD_SUCCESS;
}

DEFUN (no_vty_set_port_description,
       no_vty_set_port_description_cmd,
       "no description",
       "Negate a command or set its defaults\n"
       "Set the description for the current port\n")
{
    oltport pbmp;
    u32_t port_id = 0;
    int ret = 0;
    int rv = 0;
    sw_port_attr attr;
    
    clear_oltport(pbmp);
    ret = identify_node_to_set_port_bit(&port_id, vty, &pbmp); 
    memset(&attr, 0x00, sizeof(attr));
    attr.description[0] = '\0'; 
    attr.flags |= PORT_ATTR_DESC;  
    
    rv = sw_bsp_set_port_attr(pbmp, &attr, port_id);
    if (rv != 0) {
        if(GPON_MULTI_NODE == vty->node || GPON_OLT_NODE == vty->node){
	vty_out(vty, "  Error, PON%d :Unable to clear description .%s",vty->env.pon_port_id,VTY_NEWLINE);
}
	else if(GE_MULTI_NODE == vty->node || GE_NODE == vty->node) {
	vty_out(vty, "  Error, GE%d : Unable to clear description .%s",vty->env.ge_port_id,VTY_NEWLINE);
}
	else if (XGE_MULTI_NODE == vty->node || XGE_NODE == vty->node) {
        vty_out(vty, "  Error, XGE%d : Unable to set description.%s", vty->env.xge_port_id, VTY_NEWLINE);
}

        return CMD_WARNING;
    } 
    return CMD_SUCCESS;
}

DEFUN (
    no_vty_set_port_description_range,
    no_vty_set_port_description_range_cmd,
    "no description",
    "Negate a command or set its defaults\n"
    "Set the description for a range of ports\n")
{
    int port_id = 0;

    if (GPON_MULTI_NODE == vty->node) {
        for (port_id = vty->env.pon_id_s; port_id <= vty->env.pon_id_e; port_id++) {
            vty->env.pon_port_id = port_id;
            no_vty_set_port_description(self, vty, argc, argv);
        }
    } else if (GE_MULTI_NODE == vty->node) {
        for (port_id = vty->env.ge_id_s; port_id <= vty->env.ge_id_e; port_id++) {
            vty->env.ge_port_id = port_id;
            no_vty_set_port_description(self, vty, argc, argv);
        }
    }
    #ifdef XGE_SUPPORT

         else if(XGE_MULTI_NODE == vty->node){
            for(port_id = vty->env.xge_id_s; port_id <= vty->env.xge_id_e; port_id++){
                vty->env.xge_port_id = port_id;
                vty_set_port_description(self, vty, argc, argv);
            }
        }
    #endif

    return CMD_SUCCESS;
}


DEFUN (
     vty_port_vlan_translation_config,
     vty_port_vlan_translation_config_cmd,
     "vlan translation CVLAN-LIST svlan "CMD_V_VLAN_ID" priority <0-7>",
     CMD_VLAN_CONFIG
     CMD_VLAN_TRANS_CONFIG
     CMD_CVLAN_LIST
     CMD_SVLAN_CONFIG
     "SVlan. 1-4094\n"
     CMD_PRI_CONFIG
     CMD_PRI_VALUE_CONF)
{




    return CMD_SUCCESS;
}

DEFUN (
     no_vty_port_vlan_translation_config,
     no_vty_port_vlan_translation_config_cmd,
     "no vlan translation CVLAN-LIST",
     CMD_NO_STR
     CMD_VLAN_CONFIG
     CMD_VLAN_TRANS_CONFIG
     CMD_CVLAN_LIST)
{
    return CMD_SUCCESS;
}


DEFUN (
     vty_port_vlan_qinq_config,
     vty_port_vlan_qinq_config_cmd,
     "vlan qinq CVLAN-LIST svlan "CMD_V_VLAN_ID" priority <0-7>",
     CMD_VLAN_CONFIG
     CMD_VLAN_QINQ_CONFIG
     CMD_CVLAN_LIST
     CMD_SVLAN_CONFIG
     "SVlan. 1-4094\n"
     CMD_PRI_CONFIG
     CMD_PRI_VALUE_CONF)
{



    return CMD_SUCCESS;
}

DEFUN (
     no_vty_port_vlan_qinq_config,
     no_vty_port_vlan_qinq_config_cmd,
     "no vlan qinq CVLAN-LIST",
     CMD_NO_STR
     CMD_VLAN_CONFIG
     CMD_VLAN_QINQ_CONFIG
     CMD_CVLAN_LIST)
{
    return CMD_SUCCESS;
}


DEFUN (
     vty_port_vlan_aggregation_config,
     vty_port_vlan_aggregation_config_cmd,
     "vlan aggregation CVLAN-LIST svlan "CMD_V_VLAN_ID" priority <0-7>",
     CMD_VLAN_CONFIG
     CMD_VLAN_AGGR_CONFIG
     CMD_CVLAN_LIST
     CMD_SVLAN_CONFIG
     "SVlan. 1-4094\n"
     CMD_PRI_CONFIG
     CMD_PRI_VALUE_CONF)
{
    return CMD_SUCCESS;
}

DEFUN (
     no_vty_port_vlan_aggregation_config,
     no_vty_port_vlan_aggregation_config_cmd,
     "no vlan aggregation CVLAN-LIST",
     CMD_NO_STR
     CMD_VLAN_CONFIG
     CMD_VLAN_AGGR_CONFIG
     CMD_CVLAN_LIST)
{
    return CMD_SUCCESS;
}
/*  //Move appl/switch/vty/swtich_vlan_vty.c
DEFUN (
     show_vty_port_vlan_config,
     show_vty_port_vlan_config_cmd,
     "show port vlan",
     CMD_SHOW
     "Port VLAN configuration.\n"
     CMD_VLAN_CONFIG)
{
    bcm_port_t port_id, port;
	int rv = 0;
	oltport pbmp;
	sw_port_config_msg msg;
	
	if(GE_NODE == vty->node){
		port_id = vty->env.ge_port_id;
		port = geport_to_index(port_id);
		set_geport_bit(port_id,pbmp);
	}else if(GPON_OLT_NODE == vty->node){
		port_id = vty->env.pon_port_id; 	
		port = ponport_to_index(port_id);
		set_ponport_bit(port_id,pbmp);
	}
#ifdef XGE_SUPPORT
	else if(XGE_NODE == vty->node){
		port_id = vty->env.xge_port_id;
		port = xgeport_to_index(port_id);
		set_xgeport_bit(port_id,pbmp);
	}
#endif   

	//oltport_bit_set(phy_port_id, pbmp.pbmp);
	memset(&msg, 0x00, sizeof(msg));	

	PRINT_LOG(PRINT_VAL, "port[%d] pbmp[0x%x] pbmp[0x%x] pbmp[0x%x]", port, pbmp.pbmp[0], pbmp.pbmp[1],  pbmp.pbmp);	
	msg.port_id = port;
	rv = sw_bsp_get_port_vlan_member(pbmp, &msg);
	if(rv){
		PRINT_SW_PORT_CHECK_RV("get port VLAN failed.",rv);
		return CMD_ERR_NO_MATCH;
	}
    return CMD_SUCCESS;
}
*/


/* 
    config node 
    show vlan port <>
*/
DEFUN (
     show_vty_specify_port_vlan_config,
     show_vty_specify_port_vlan_config_cmd,
     "show port vlan "CMD_PORT_ID_INTF_STR,
     CMD_SHOW
     CMD_PORT_CONFIG
     CMD_VLAN_CONFIG
     CMD_PON_PORT
     CMD_PON_PORT_ID
     CMD_GE_PORT
     CMD_GE_PORT_ID
     #ifdef XGE_SUPPORT
     CMD_XGE_PORT
     CMD_XGE_PORT_ID
     #endif
     )
{
	//u32_t port_id = vty->env.interface_id;

	PRINT_LOG(PRINT_VAL,"argv[%s]", argv[0]);

    return CMD_SUCCESS;
}

#undef VTY_PORT_VLAN_DEFU

DEFUN (
    vty_interface_mirror,
    vty_interface_mirror_cmd,
    "mirror dst-port ge "CMD_GE_PORT_STR" (all|egress|ingress)",
    "Mirror configuration\n"
    "Destination port\n"
    CMD_GE_PORT
    CMD_GE_PORT_ID
    CMD_PORT_MIRROR_DIR_ALL
    CMD_PORT_MIRROR_DIR_EGRESS
    CMD_PORT_MIRROR_DIR_INGRESS)
{  
    sw_mirror_cfg cfg, cfg_get;
    sw_port_config_msg msg;
    int rv = 0;
	bcm_port_t port_dst, port;
	
    memset(&msg, 0x00, sizeof(msg));
    memset(&cfg, 0x00, sizeof(cfg));
    memset(&cfg_get, 0x00, sizeof(cfg_get));
	port_dst = atoi(argv[0]);
    cfg.dst = geport_to_index(port_dst);
    
    if(!strcmp(argv[1], "ingress")){
        cfg.type = SW_MIRROR_TYPE_INGRESS;
    }else if(!strcmp(argv[1], "egress")){
        cfg.type = SW_MIRROR_TYPE_EGRESS;
    }else
        cfg.type = SW_MIRROR_TYPE_ALL;

		
    if(GE_NODE == vty->node){
			if(vty->env.ge_port_id == port_dst){
				vty_out(vty, " Error, it can't be the same as src port.%s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}
					
	    cfg.src = geport_to_index(vty->env.ge_port_id);		
			msg.port_id = cfg.src;
    }else if(GPON_OLT_NODE == vty->node){
			#if 0
			if(vty->env.pon_port_id == port_dst){
				vty_out(vty, " Error, it can't be the same as src port.%s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		
			#endif
      cfg.src = ponport_to_index(vty->env.pon_port_id);
			msg.port_id = cfg.src;
    }
#ifdef XGE_SUPPORT
else if(XGE_NODE == vty->node){
			#if 0
			if(vty->env.xge_port_id == port_dst){
				vty_out(vty, " Error, it can't be the same as src port.%s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			#endif
      cfg.src = xgeport_to_index(vty->env.xge_port_id);
			msg.port_id = cfg.src;
    }
#endif
    else{
		vty_out(vty, " Error, port not exist.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	rv = sw_bsp_get_port_mirror(&msg);
	PRINT_LOG(PRINT_VAL, "msg.rsv=%d cfg.type=0x%x", msg.rsv, cfg.type);
	if((msg.rsv == SW_MIRROR_TYPE_INGRESS && cfg.type == SW_MIRROR_TYPE_INGRESS)
		|| (msg.rsv == SW_MIRROR_TYPE_EGRESS && cfg.type == SW_MIRROR_TYPE_EGRESS)
		|| (msg.rsv == SW_MIRROR_TYPE_ALL && cfg.type == SW_MIRROR_TYPE_ALL)
		){
		vty_out(vty, " Error, it can't be the same type.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}


    rv = sw_bsp_set_port_mirror(&cfg);
    PRINT_SW_PORT_CHECK_RV("PORT mirror set",rv);

    return CMD_SUCCESS;
}

DEFUN (
		no_vty_interface_mirror,
		no_vty_interface_mirror_cmd,
		"no mirror",
		NO_STR
		"Del mirror\n")
{  
	sw_mirror_cfg cfg;
	sw_port_config_msg msg;
	int rv = 0;
	bcm_port_t port_dst, port;
	
	memset(&msg, 0x00, sizeof(msg));
	memset(&cfg, 0x00, sizeof(cfg));
		
	if(GE_NODE == vty->node){
		if(vty->env.ge_port_id == port_dst){
			vty_out(vty, " Error, it can't be the same as src port.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
			
		cfg.src = geport_to_index(vty->env.ge_port_id); 	
		msg.port_id = cfg.src;
	}else if(GPON_OLT_NODE == vty->node){
		#if 0
		if(vty->env.pon_port_id == port_dst){
			vty_out(vty, " Error, it can't be the same as src port.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		#endif
		cfg.src = ponport_to_index(vty->env.pon_port_id);
		msg.port_id = cfg.src;
	}
#ifdef XGE_SUPPORT
        else if(XGE_NODE == vty->node){
		#if 0
		if(vty->env.xge_port_id == port_dst){
			vty_out(vty, " Error, it can't be the same as src port.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		#endif
		cfg.src = xgeport_to_index(vty->env.xge_port_id);
		msg.port_id = cfg.src;
	}
#endif
        else{
		vty_out(vty, " Error, port not exist.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}


	rv = sw_bsp_port_mirror_del(&cfg);
	PRINT_SW_PORT_CHECK_RV("port mirror del",rv);

	return CMD_SUCCESS;
}



/* Note:  See link.h, bcm_linkscan_mode_e */
char *linkscan_mode[] = {
	"None", "SW", "HW", "OFF", "ON", NULL
};	

/* Note:  See port.h, bcm_port_stp_e */
char *forward_mode[] = {
	"Disable", "Block", "LIsten", "LEarn", "Forward", NULL
};

/* Note:  See port.h, bcm_port_discard_e */
char *discard_mode[] = {
	"None", "All", "Untag", "Tag", NULL, NULL
};

/* Note:  See portmode.h, soc_port_if_e */
char *interface_mode[] = SOC_PORT_IF_NAMES_INITIALIZER;

/* Note:  See port.h, bcm_port_loopback_e */
char *loopback_mode[] = {
    "NONE", "MAC", "PHY", "RMT", "C57", NULL
};

int sal_strlen(const char *s)
{
    const char *s_orig = s;

    while (*s != 0) {
	s++;
    }

    return (s - s_orig);
}

char *sal_strcpy(char *dst, const char *src)
{
    char *dst_orig = dst;

    while ((*dst++ = *src++) != 0)
	;

    return dst_orig;
}


/*
 * Curt's Printf
 *
 * Reasonably complete subset of ANSI-style printf routines.
 * Needs only sal_strlen and stdarg.
 * Behavior was regressed against Solaris printf(3s) routines (below).
 *
 * Supported format controls:
 *
 *	%%	percent sign
 *	%c	character
 *	%d	integer
 *	%hd	short integer
 *	%ld	long integer
 *	%u	unsigned integer
 *	%o	unsigned octal integer
 *	%x	unsigned hexadecimal integer (lowercase)
 *	%X	unsigned hexadecimal integer (uppercase)
 *	%s	string
 *	%p	pointer
 *	%n	store number of characters output so far
 *	%f	float
 *	%lf	double		(if COMPILER_HAS_DOUBLE is defined)
 *
 * Flag modifiers supported:
 *	Field width, argument field width (*), left justify (-),
 *	zero-fill (0), alternate form (#), always include sign (+),
 *	space before positive numbers (space).
 *
 * Not supported: long long
 *
 * Functions implemented:
 *
 * int sal_vsnprintf(char *buf, size_t bufsize, const char *fmt, va_list ap);
 * int sal_vsprintf(char *buf, const char *fmt, va_list ap);
 * int sal_snprintf(char *buf, size_t bufsize, const char *fmt, ...);
 * int sal_sprintf(char *buf, const char *fmt, ...);
 */

void sal_ltoa(char *buf,             /* Large enough result buffer   */
     unsigned long num,         /* Number to convert            */
     int base,                  /* Conversion base (2 to 16)    */
     int caps,                  /* Capitalize letter digits     */
     int prec)                  /* Precision (minimum digits)   */
{
    char        tmp[68], *s, *digits;

    digits = (caps ? "0123456789ABCDEF" : "0123456789abcdef");

    s = &tmp[sizeof (tmp) - 1];

    for (*s = 0; num || s == &tmp[sizeof (tmp) - 1]; num /= base, prec--)
        *--s = digits[num % base];

    while (prec-- > 0)
        *--s = '0';
    /* coverity[secure_coding] */
    sal_strcpy(buf, s);
}


void sal_itoa(char *buf,             /* Large enough result buffer   */
     uint32 num,                /* Number to convert            */
     int base,                  /* Conversion base (2 to 16)    */
     int caps,                  /* Capitalize letter digits     */
     int prec)                  /* Precision (minimum digits)   */
{
    sal_ltoa(buf, num, base, caps, prec);
}

#ifdef COMPILER_HAS_DOUBLE

void sal_ftoa(char *buf, double f, int decimals)
{
    int			exp = 0;
    unsigned int	int_part;
    double		round;
    int			i;

    if (f < 0.0) {
	*buf++ = '-';
	f = -f;
    }

    for (round = 0.5, i = 0; i < decimals; i++)
	round /= 10.0;

    f += round;

    if (f >= 4294967296.0)
	while (f >= 10.0) {
	    f /= 10.0;
	    exp++;
	}

    int_part = (unsigned int) f;
    f -= int_part;

    sal_itoa(buf, int_part, 10, 0, 0);
    while (*buf)
	buf++;

    *buf++ = '.';

    for (i = 0; i < decimals; i++) {
	f *= 10.0;
	int_part = (unsigned int) f;
	f -= int_part;
	*buf++ = '0' + int_part;
    }

    if (exp) {
	*buf++ = 'e';
	sal_itoa(buf, exp, 10, 0, 0);
    } else
	*buf = 0;
}

#endif /* COMPILER_HAS_DOUBLE */


#define X_STORE(c) { 	\
        if (PTR_TO_INT(bp) < PTR_TO_INT(be))	\
            *bp = (c); 	                        \
        bp++; 		                        \
}

#define X_INF		0x7ffffff0


int sal_vsnprintf(char *buf, size_t bufsize, const char *fmt, va_list ap)
{
    char		c, *bp, *be;
    char                *p_null = NULL;
    char		*b_inf = p_null - 1;

    bp = buf;
    be = (bufsize == X_INF) ? b_inf : &buf[bufsize - 1];

    while ((c = *fmt++) != 0) {
	int 		width = 0, ljust = 0, plus = 0, space = 0;
	int		altform = 0, prec = 0, half = 0, base = 0;
	int		tlong = 0, fillz = 0, plen, pad;
	long		num = 0;
	char		tmp[36], *p = tmp;
#ifdef COMPILER_HAS_DOUBLE
    int prec_given = 0;
#endif

	if (c != '%') {
	    X_STORE(c);
	    continue;
	}

	for (c = *fmt++; ; c = *fmt++)
	    switch (c) {
	    case 'h': half = 1;	 	break;
	    case 'l': tlong = 1; 	break;
	    case '-': ljust = 1; 	break;
	    case '+': plus = 1; 	break;
	    case ' ': space = 1; 	break;
	    case '0': fillz = 1; 	break;
	    case '#': altform = 1; 	break;
	    case '*': width = -1;	break;	/* Mark as need-to-fetch */
	    case '.':
		if ((c = *fmt++) == '*')
		    prec = -1;			/* Mark as need-to-fetch */
		else {
		    for (prec = 0; c >= '0' && c <= '9'; c = *fmt++)
			prec = prec * 10 + (c - '0');
		    fmt--;
		}
#ifdef COMPILER_HAS_DOUBLE
		prec_given = 1;
#endif
		break;
	    default:
		if (c >= '1' && c <= '9') {
		    for (width = 0; c >= '0' && c <= '9'; c = *fmt++)
			width = width * 10 + (c - '0');
		    fmt--;
		} else
		    goto break_for;
		break;
	    }
    break_for:

	if (width == -1)
	    width = va_arg(ap,int);
	if (prec == -1)
	    prec = va_arg(ap,int);

	if (c == 0)
	    break;

	switch (c) {
	case 'd':
	case 'i':
	    num = tlong ? va_arg(ap, long) : va_arg(ap, int);
	    if (half)
		num = (int) (short) num;
            else if (!tlong)
                num = (int) num;
	    /* For zero-fill, the sign must be to the left of the zeroes */
	    if (fillz && (num < 0 || plus || space)) {
		X_STORE(num < 0 ? '-' : space ? ' ' : '+');
		if (width > 0)
		    width--;
		if (num < 0)
		    num = -num;
	    }
	    if (! fillz) {
		if (num < 0) {
		    *p++ = '-';
		    num = -num;
		} else if (plus)
		    *p++ = '+';
		else if (space)
		    *p++ = ' ';
	    }
	    base = 10;
	    break;
	case 'u':
	    num = tlong ? va_arg(ap, long) : va_arg(ap, int);
	    if (half)
		num = (int) (short) num;
            else if (!tlong)
                num = (long) (unsigned int) num;
	    base = 10;
	    break;
	case 'p':
            *p++ = '0';
            *p++ = 'x';
            tlong = 1;
            altform = 0;
	    /* Fall through */
	case 'x':
	case 'X':
	    num = tlong ? va_arg(ap, long) : va_arg(ap, int);
	    if (half)
		num = (int) (unsigned short) num;
            else if (!tlong)
                num = (long) (unsigned int) num;
	    if (altform) {
		prec += 2;
		*p++ = '0';
		*p++ = c;
	    }
	    base = 16;
	    break;
	case 'o':
	case 'O':
	    num = tlong ? va_arg(ap, long) : va_arg(ap, int);
	    if (half)
		num = (int) (unsigned short) num;
            else if (!tlong)
                num = (long) (unsigned int) num;
	    if (altform) {
		prec++;
		*p++ = '0';
	    }
	    base = 8;
	    break;
#ifdef COMPILER_HAS_DOUBLE
	case 'f':
	    {
		double		f;

		f = va_arg(ap, double);
		if (! prec_given)
		    prec = 6;
		sal_ftoa(p, f, prec);
		fillz = 0;
		p = tmp;
		prec = X_INF;
	    }
	    break;
#endif /* COMPILER_HAS_DOUBLE */
	case 's':
	    p = va_arg(ap,char *);
	    if (prec == 0)
		prec = X_INF;
	    break;
	case 'c':
	    p[0] = va_arg(ap,int);
	    p[1] = 0;
	    prec = 1;
	    break;
	case 'n':
	    *va_arg(ap,int *) = bp - buf;
	    p[0] = 0;
	    break;
	case '%':
	    p[0] = '%';
	    p[1] = 0;
	    prec = 1;
	    break;
	default:
	    X_STORE(c);
	    continue;
	}

	if (base != 0) {
	    sal_ltoa(p, num, base, (c == 'X'), prec);
	    if (prec)
		fillz = 0;
	    p = tmp;
	    prec = X_INF;
	}

	if ((plen = sal_strlen(p)) > prec)
	    plen = prec;

	if (width < plen)
	    width = plen;

	pad = width - plen;

	while (! ljust && pad-- > 0)
	    X_STORE(fillz ? '0' : ' ');
	for (; plen-- > 0 && width-- > 0; p++)
	    X_STORE(*p);
	while (pad-- > 0)
	    X_STORE(' ');
    }

    if ((be == b_inf) || (bp < be))
	*bp = 0;
    else
    /*    coverity[var_deref_op : FALSE]    */
	*be = 0;

    return (bp - buf);
}


int sal_sprintf(char *buf, const char *fmt, ...)
{
    va_list		ap;
    int			r;

    va_start(ap,fmt);
    r = sal_vsnprintf(buf, (size_t) X_INF, fmt, ap);
    va_end(ap);

    return r;
}


/*
 * Function:
 *    _if_fmt_speed
 * Purpose:
 *    Format a speed as returned from bcm_xxx for display.
 * Parameters:
 *    b     - buffer to format into.
 *    speed - speed as returned from bcm_port_speed_get
 * Returns:
 *    Pointer to buffer (b).
 */

static char *_if_fmt_speed(char *b, int speed)
{
    if (speed >= 1000) {        /* Use Gb */
        if (speed % 1000) {     /* Use Decimal */
            sal_sprintf(b, "%d.%dG", speed / 1000, (speed % 1000) / 100);
        } else {
            sal_sprintf(b, "%dG", speed / 1000);
        }
    } else if (speed == 0) {
        sal_sprintf(b, "-");
    } else {                    /* Use Mb */
        sal_sprintf(b, "%dM", speed);
    }
    return (b);
}

DEFUN (
	vty_switch_debug_bcm_portstat,
	vty_switch_debug_bcm_portstat_cmd,
	"portstat",
	"port state configuration\n")
{  
	
    int rv = 0, unit = 0, i = 0;
	u32_t port_id = 0, phy_port_id = 0;
	switch_debug_msg msg;
	u8_t* str_speed[6] = {0};
	int lrn_ptr = 0;
	char lrn_str[4];
    char *spt_str, *discrd_str;
   		
	vty_out(vty,"-----------------------------------------------------------------------------------------%s",VTY_NEWLINE);
	char *str[] = {" ","ena/","speed/","link","auto","STP"," "," ","lrn","inter","max","loop"};
	char *str2[] = {"port","link","duplex","scan","neg?","state","pause","discrd","ops","face","frame","back"};

	vty_out(vty,"%10s %5s %9s %4s %4s %6s %7s %8s %5s %6s %6s %6s %s"
			,str[0],str[1],str[2],str[3],str[4],str[5]
			,str[6],str[7],str[8],str[9],str[10],str[11]
			,VTY_NEWLINE);
	vty_out(vty,"%10s %5s %9s %4s %4s %7s %7s %8s %4s %6s %7s %5s %s"
			,str2[0],str2[1],str2[2],str2[3],str2[4],str2[5]
			,str2[6],str2[7],str2[8],str2[9],str2[10],str2[11]
			,VTY_NEWLINE);
	vty_out(vty,"-----------------------------------------------------------------------------------------%s",VTY_NEWLINE);
#if 0
	bcm_port_info_t *port_info = (bcm_port_info_t *)msg.msg;

	for(i = 0; i < 23; i++)
	{
		PRINT_LOG("port_info[%d]:%d", i, &port_info[i].speed);
	}
	
#else
	ForeachAllPort(port_id){
		memset(&msg, 0x00, sizeof(msg));
		memset(lrn_str, 0, sizeof(lrn_str));
		
		rv = sw_bsp_get_portstat(&msg, port_id);
		PRINT_SW_PORT_CHECK_RV("bcm ps",rv);

		bcm_port_info_t *port_info = (bcm_port_info_t *)msg.msg;
		spt_str = FORWARD_MODE(port_info->stp_state);
	    discrd_str = DISCARD_MODE(port_info->discard);
				
		lrn_str[0] = 'D';
		lrn_ptr = 0;
		if (port_info->learn & BCM_PORT_LEARN_FWD) {
			lrn_str[lrn_ptr++] = 'F';
		}
		
		if (port_info->learn & BCM_PORT_LEARN_ARL) {
			lrn_str[lrn_ptr++] = 'A';
		}
		
		if (port_info->learn & BCM_PORT_LEARN_CPU) {
			lrn_str[lrn_ptr++] = 'C';
		}
		
		if(port_id == 0){
			phy_port_id = if_panel_to_sw(port_id);			
			vty_out(vty,"CPU%2d(%3d)  %4s", port_id, phy_port_id,
				!port_info->enable ? "!ena" :
				(port_info->linkstatus == BCM_PORT_LINK_STATUS_FAILED) ? "fail" :
				(port_info->linkstatus == BCM_PORT_LINK_STATUS_UP ? "up  " : "down"));			
		}else if(port_id > 0 &&port_id <= 16){
			phy_port_id = if_panel_to_sw(port_id);
			
			vty_out(vty,"PON%2d(%3d)  %4s", port_id, phy_port_id,
	            !port_info->enable ? "!ena" :
	            (port_info->linkstatus == BCM_PORT_LINK_STATUS_FAILED) ? "fail" :
	            (port_info->linkstatus == BCM_PORT_LINK_STATUS_UP ? "up  " : "down"));			
		}else if((port_id > 16) && (port_id <= 20)){
			phy_port_id = if_panel_to_sw(port_id);
			vty_out(vty," GE%2d(%3d)  %4s", port_id - SYS_PON_PORT_MAX, phy_port_id,
	            !port_info->enable ? "!ena" :
	            (port_info->linkstatus == BCM_PORT_LINK_STATUS_FAILED) ? "fail" :
	            (port_info->linkstatus == BCM_PORT_LINK_STATUS_UP ? "up  " : "down"));			
				
		}else{
			phy_port_id = if_panel_to_sw(port_id);
			vty_out(vty,"XGE%2d(%3d)  %4s", port_id - SYS_PON_PORT_MAX - SYS_SW_GE_PORT_MAX, phy_port_id,
	            !port_info->enable ? "!ena" :
	            (port_info->linkstatus == BCM_PORT_LINK_STATUS_FAILED) ? "fail" :
	            (port_info->linkstatus == BCM_PORT_LINK_STATUS_UP ? "up  " : "down"));
		}
	
		vty_out(vty,"%5s", _if_fmt_speed(str_speed, port_info->speed));
		vty_out(vty,"%4s", port_info->speed == 0 ? "" : port_info->duplex ? "FD" : "HD");
		vty_out(vty,"%5s", LINKSCAN_MODE(port_info->linkscan));
		vty_out(vty,"%5s", port_info->autoneg ? " Yes" : " No ");
		vty_out(vty,"%10s", spt_str);
		vty_out(vty,"%4s", port_info->pause_tx ? "TX" : "");
		vty_out(vty,"%3s", port_info->pause_rx ? "RX" : "");
		vty_out(vty,"%8s", discrd_str);
		vty_out(vty,"%6s", lrn_str);
		vty_out(vty,"%7s", INTERFACE_MODE(port_info->interface));
				
		if(0xffffffff & BCM_PORT_ATTR_FRAME_MAX_MASK){				   
			vty_out(vty,"%8d", port_info->frame_max);
		}else{
			vty_out(vty,"%8s", " ");
		}
		vty_out(vty,"%6s", 
			port_info->loopback != BCM_PORT_LOOPBACK_NONE ?
				LOOPBACK_MODE(port_info->loopback) : "");

		vty_out(vty,"%s",VTY_NEWLINE);

		i++;

		port_info = NULL;
		free(port_info);
	}	  	   	 	 	 	    
#endif

	return CMD_SUCCESS;
}

#if 0
int broadcom_cos_sched_mode(unsigned int port, unsigned int mode) /*0: sp; 1: sp-wrr 2: wrr*/
{
	int rv;
	args_t args;
	char portStr[32];
	char modeStr[32];
	char queueStr[32];
	char weightStr[32];
	
	if (port < 2)
		return -1;
	
	strcpy(args.a_buffer, "cos");
	args.a_cmd = "cos";
	args.a_arg = 1;
	args.a_argc = 5;
	
	args.a_argv[0] = "cos";
	args.a_argv[1] = "port";
	
	if (0 == mode) { /*strict priority*/
		strcpy(modeStr, "strict");
	} else if (1 == mode) { 	/**/
		strcpy(modeStr, "simple");
	} else if (2 == mode) { /*weight*/
		strcpy(modeStr, "weight");
	} else {
		return -1;
	}
	
	args.a_argv[2] = modeStr;

	sprintf(portStr, "PortBitMap=ge%d", port - 2);
	args.a_argv[3] = portStr;

	sprintf(queueStr, "queue=%d", 0);
	args.a_argv[4] = queueStr;

	rv = cli_ioctl_bcm_cos(&args);
	if (rv != 0) 
		return -1;
	else 
		return 0;
	
}

int broadcom_cos_sched_weight_per_queue(unsigned int port, 
													unsigned int queue, 
													unsigned weight)
{
	int rv;
	args_t args;
	char portStr[32];
	char modeStr[32];
	char queueStr[32];
	char weightStr[32];
	
	if (port < 2)
		return -1;
	
	strcpy(args.a_buffer, "cos");
	args.a_cmd = "cos";
	args.a_arg = 1;
	args.a_argc = 6;
	
	args.a_argv[0] = "cos";
	args.a_argv[1] = "port";
	
	strcpy(modeStr, "weight");
	args.a_argv[2] = modeStr;

	sprintf(portStr, "PortBitMap=ge%d", port - 2);
	args.a_argv[3] = portStr;

	sprintf(queueStr, "queue=%d", queue);
	args.a_argv[4] = queueStr;

	sprintf(weightStr, "weight=%d", weight);
	args.a_argv[5] = weightStr;

	rv = cli_ioctl_bcm_cos(&args);
	if (rv != 0) 
		return -1;
	else 
		return 0;
	
}

int broadcom_cos_show_port(unsigned int port, void *datas)
{
	int rv;
	args_t args;
	char portStr[32];
	char showStr[32];
	
	if (port < 2)
		return -1;
	
	strcpy(args.a_buffer, "cos");
	args.a_cmd = "cos";
	args.a_arg = 1;
	args.a_argc = 4;
	args.returns = datas;
	
	args.a_argv[0] = "cos";
	args.a_argv[1] = "port";

	strcpy(showStr, "show");
	args.a_argv[2] = showStr;

	sprintf(portStr, "pbm=ge%d", port - 2);
	args.a_argv[3] = portStr;

	rv = cli_ioctl_bcm_cos(&args);
	if (rv != 0) 
		return -1;
	else 
		return 0;
	
}


#endif

/*this is for package in priority*/
/*the different of priority mapping to different queue. 
so the same priority, maybe mapped to one queue*/
DEFUN(vty_port_cos_map_queue,
	vty_port_cos_map_queue_cmd,
	"qos map-queue <0-7> <0-7> <0-7> <0-7> <0-7> <0-7> <0-7> <0-7>",
	"Qos configuration\n"
	"Specify parameters of qos mapping for current port\n"
	"Queue0 mapping parameters\n"
	"Queue1 mapping parameters\n"
	"Queue2 mapping parameters\n"
	"Queue3 mapping parameters\n"
	"Queue4 mapping parameters\n"
	"Queue5 mapping parameters\n"
	"Queue6 mapping parameters\n"
	"Queue7 mapping parameters\n")
{
	int rv = RT_OK;
	int port = 0;
	unsigned char mapInPriority[COS_QUEUE_MAX] = {0}; /*per port support 8 queues*/
	//unsigned int ge_port[ZMA00_GE_NUM] = {13,12,11,10};
	sw_port_config_msg msg_qos_cos;
	memset(&msg_qos_cos, 0x00, sizeof(msg_qos_cos));
	
	if(vty->node == GE_NODE || GE_MULTI_NODE == vty->node){
		//port = geif_panel_to_sw(vty->env.ge_port_id);
		port = vty->env.ge_port_id;
		msg_qos_cos.type = 1;
	}
	/*
	else if(vty->node == GPON_OLT_NODE){
		port = geif_panel_to_sw(vty->env.pon_port_id);
	}*/
#ifdef XGE_SUPPORT	
        else if(vty->node == XGE_NODE || XGE_MULTI_NODE == vty->node){
		//port = xgeif_panel_to_sw(vty->env.xge_port_id);
		port = vty->env.xge_port_id;
		msg_qos_cos.type = 2;
	}
#endif
        else{
		vty_out(vty, "  Error: into error node ! %s", VTY_NEWLINE); 
		return CMD_SUCCESS;
	}

	PRINT_LOG(PRINT_VAL, "port=%d", port);
	msg_qos_cos.port_id = port;
	msg_qos_cos.rsv 		= argc;
	
	int queue0;
	int queue1;
	int queue2;
	int queue3;
	int queue4;
	int queue5;
	int queue6;
	int queue7;
	
	PARSE_CHAR_HEX_COMMAND_PARAMETER(argv[0], &msg_qos_cos.mapPriority[0], queue0);
	PARSE_CHAR_HEX_COMMAND_PARAMETER(argv[1], &msg_qos_cos.mapPriority[1], queue1);
	PARSE_CHAR_HEX_COMMAND_PARAMETER(argv[2], &msg_qos_cos.mapPriority[2], queue2);
	PARSE_CHAR_HEX_COMMAND_PARAMETER(argv[3], &msg_qos_cos.mapPriority[3], queue3);
	PARSE_CHAR_HEX_COMMAND_PARAMETER(argv[4], &msg_qos_cos.mapPriority[4], queue4);
	PARSE_CHAR_HEX_COMMAND_PARAMETER(argv[5], &msg_qos_cos.mapPriority[5], queue5);
	PARSE_CHAR_HEX_COMMAND_PARAMETER(argv[6], &msg_qos_cos.mapPriority[6], queue6);
	PARSE_CHAR_HEX_COMMAND_PARAMETER(argv[7], &msg_qos_cos.mapPriority[7], queue7);

	//rv = broadcom_cos_prio_queue_map(port, mapInPriority[i], i);
	rv = sw_bsp_cos_prio_queue_map_set(&msg_qos_cos);
	if(rv != 0){
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty, "  Error: Queue map failed.[%d] %s", rv, VTY_NEWLINE);
        return CMD_SUCCESS;
	}
	
	return CMD_SUCCESS;
}

DEFUN(vty_port_cos_map_queue_range,
    vty_port_cos_map_queue_range_cmd,
    "qos map-queue <0-7> <0-7> <0-7> <0-7> <0-7> <0-7> <0-7> <0-7>",
    "Qos configuration\n"
    "Specify parameters of qos mapping for port range\n"
    "Queue0 mapping\n"
    "Queue1 mapping\n"
    "Queue2 mapping\n"
    "Queue3 mapping\n"
    "Queue4 mapping\n"
    "Queue5 mapping\n"
    "Queue6 mapping\n"
    "Queue7 mapping\n")
{
    int port = 0;

    if (vty->node == GE_MULTI_NODE) {
        for (port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++) {
            vty->env.ge_port_id = port;
            vty_port_cos_map_queue(self, vty, argc, argv);
        }
    }
#ifdef XGE_SUPPORT
    else if (vty->node == XGE_MULTI_NODE) {
        for (port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++) {
            vty->env.xge_port_id = port;
            vty_port_cos_map_queue(self, vty, argc, argv);
        }
    }
#endif
    else {
        vty_out(vty, "  Error: invalid node for port range config!%s", VTY_NEWLINE);
        return CMD_WARNING;
    }

    return CMD_SUCCESS;
}

/*this is for package out*/
DEFUN(vty_port_cos_weight,
	vty_port_cos_weight_cmd,
	"qos weight <0-15> <0-15> <0-15> <0-15> <0-15> <0-15> <0-15> <0-15>",
	"Qos configuration\n"
	"Specify parameters of wrr for current port\n"
	"Queue0 wrr parameters\n"
	"Queue1 wrr parameters\n"
	"Queue2 wrr parameters\n"
	"Queue3 wrr parameters\n"
	"Queue4 wrr parameters\n"
	"Queue5 wrr parameters\n"
	"Queue6 wrr parameters\n"
	"Queue7 wrr parameters\n")
{
	int rv = RT_OK;
	int port = 0;
	//unsigned char mapOutPriority[COS_QUEUE_MAX] = {0}; /*per port support 8 queues*/
	//unsigned int ge_port[ZMA00_GE_NUM] = {13,12,11,10};
	sw_port_config_msg msg_qos_cos;
	memset(&msg_qos_cos, 0x00, sizeof(msg_qos_cos));
	
	if(vty->node == GE_NODE || vty->node == GE_MULTI_NODE ){
		//port = geif_panel_to_sw(vty->env.ge_port_id);
		port = vty->env.ge_port_id;
		msg_qos_cos.type = 1;
	}
	/*
	else if(vty->node == GPON_OLT_NODE){
		port = geif_panel_to_sw(vty->env.pon_port_id);
	}*/
#ifdef XGE_SUPPORT
	else if(vty->node == XGE_NODE ||  vty->node == XGE_MULTI_NODE){
		//port = xgeif_panel_to_sw(vty->env.xge_port_id);
		port = vty->env.xge_port_id;
		msg_qos_cos.type = 2;
	}
#endif
        else{
		vty_out(vty, "  Error: into error node ! %s", VTY_NEWLINE); 
		return CMD_SUCCESS;
	}

	PRINT_LOG(PRINT_VAL, "port=%d", port);
	msg_qos_cos.port_id = port;
	msg_qos_cos.rsv 		= argc;
	
	int queue0;
	int queue1;
	int queue2;
	int queue3;
	int queue4;
	int queue5;
	int queue6;
	int queue7;
	

	PARSE_CHAR_HEX_COMMAND_PARAMETER(argv[0], &msg_qos_cos.mapPriority[0], queue0);
	PARSE_CHAR_HEX_COMMAND_PARAMETER(argv[1], &msg_qos_cos.mapPriority[1], queue1);
	PARSE_CHAR_HEX_COMMAND_PARAMETER(argv[2], &msg_qos_cos.mapPriority[2], queue2);
	PARSE_CHAR_HEX_COMMAND_PARAMETER(argv[3], &msg_qos_cos.mapPriority[3], queue3);
	PARSE_CHAR_HEX_COMMAND_PARAMETER(argv[4], &msg_qos_cos.mapPriority[4], queue4);
	PARSE_CHAR_HEX_COMMAND_PARAMETER(argv[5], &msg_qos_cos.mapPriority[5], queue5);
	PARSE_CHAR_HEX_COMMAND_PARAMETER(argv[6], &msg_qos_cos.mapPriority[6], queue6);
	PARSE_CHAR_HEX_COMMAND_PARAMETER(argv[7], &msg_qos_cos.mapPriority[7], queue7);

	//for (i = 0; i < count; i++) {
	rv = sw_bsp_cos_sched_weight_per_queue_set(&msg_qos_cos);
	if (rv != 0) {
		SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node); 
		vty_out(vty, " Queue set weight  failed.[%d]%s", rv, VTY_NEWLINE); 
	}
	//}
	 
	return (CMD_SUCCESS);
}

DEFUN(vty_port_cos_weight_range,                                                    
    vty_port_cos_weight_range_cmd,                                                  
    "qos weight <0-15> <0-15> <0-15> <0-15> <0-15> <0-15> <0-15> <0-15>",           
    "Qos configuration\n"                                                           
    "Specify parameters of wrr for port range\n"                                    
    "Queue0 weight\n"                                                               
    "Queue1 weight\n"                                                               
    "Queue2 weight\n"                                                               
    "Queue3 weight\n"                                                               
    "Queue4 weight\n"                                                               
    "Queue5 weight\n"                                                               
    "Queue6 weight\n"                                                               
    "Queue7 weight\n")                                                              
{                                                                                   
    int port = 0;                                                                   
                                                                                    
    if (vty->node == GE_MULTI_NODE) {                                               
        for (port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++) {           
            vty->env.ge_port_id = port;                                             
            vty_port_cos_weight(self, vty, argc, argv);                             
        }                                                                           
    }                                                                               
#ifdef XGE_SUPPORT                                                                  
    else if (vty->node == XGE_MULTI_NODE) {                                         
        for (port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++) {         
            vty->env.xge_port_id = port;                                            
            vty_port_cos_weight(self, vty, argc, argv);                             
        }                                                                           
    }  
#endif                                                                          
    else {                                                                      
        vty_out(vty, "  Error: invalid node for port range config!%s", VTY_NEWLINE);
        return CMD_WARNING;                                                     
    }                                                                           
                                                                                
    return CMD_SUCCESS;                                                         
}
DEFUN(vty_port_cos_sched_mode,
	vty_port_cos_sched_mode_cmd,
	"qos sched (sp | sp-wrr | wrr )",
	"Qos configuration\n"
	"Specify sched method for current port\n"
	"Sched method sp\n"
	"Sched method sp-wrr\n"
	"Sched method wrr\n")
{
	int rv = RT_OK;
	int port = 0;
	unsigned int mode;

	sw_port_config_msg msg_qos_cos;
	memset(&msg_qos_cos, 0x00, sizeof(msg_qos_cos));

	if(vty->node == GE_NODE || GE_MULTI_NODE == vty->node){
		//port = geif_panel_to_sw(vty->env.ge_port_id);
		port = vty->env.ge_port_id;
		msg_qos_cos.type = 1;
	}
	/*
	else if(vty->node == GPON_OLT_NODE){
		port = geif_panel_to_sw(vty->env.pon_port_id);
	}*/
#ifdef XGE_SUPPORT	
        else if(vty->node == XGE_NODE || XGE_MULTI_NODE == vty->node){
		//port = xgeif_panel_to_sw(vty->env.xge_port_id);
		port = vty->env.xge_port_id;
		msg_qos_cos.type = 2;
	}
#endif
        else{
		vty_out(vty, "	Error: error node ! %s", VTY_NEWLINE); 
		return CMD_SUCCESS;
	}
	
	PRINT_LOG(PRINT_VAL, "port=%d", port);
	msg_qos_cos.port_id = port;
	msg_qos_cos.rsv 		= argc;
	
	if(0 == strcmp(argv[0], "sp")){
		msg_qos_cos.rsv = 0;
	}else if (0 == strcmp(argv[0], "wrr")){
		msg_qos_cos.rsv = 2;
	}else{
		msg_qos_cos.rsv = 1;
	}

	rv = sw_bsp_cos_sched_mode_set(&msg_qos_cos);
	if (rv != 0) {
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty, " Set current port sched failed ! %s", VTY_NEWLINE);
        return CMD_SUCCESS;
	}
	#if 0
	int rv;
	unsigned int port;
	unsigned int mode;
	//unsigned int ge_port[ZMA00_GE_NUM] = {13,12,11,10};
	
	if (vty->node == CONFIG_INTER_GE) { 
		port = ge_port[vty->mode_index.brcm_port_id - 1];
	}
	else if (vty->node == CONFIG_INTER_PON) {
		port = vty->mode_index.olt_mode_id + 2;
	}
	else {
		PMC_vty_out(vty, "into error node ! %s", VTY_NEWLINE); 
		return (CMD_SUCCESS);
	}

	if (0 == strcmp(argv[0], "sp")) {
		mode = 0;
	} else if (0 == strcmp(argv[0], "wrr")) {
		mode = 2;
	} else	{
		mode = 1;
	}

	rv = broadcom_cos_sched_mode(port, mode);
	if (rv != 0) {
		PMC_vty_out(vty, " Set current port sched failed ! %s", VTY_NEWLINE); 
	}
	#endif
	return (CMD_SUCCESS);
}

DEFUN(vty_port_cos_sched_mode_range,
    vty_port_cos_sched_mode_range_cmd,
    "qos sched (sp | sp-wrr | wrr)",
    "Qos configuration\n"
    "Specify sched method for current port\n"
    "Sched method sp\n"
    "Sched method sp-wrr\n"
    "Sched method wrr\n")
{
    int port = 0;

    if (vty->node == GE_MULTI_NODE) {
        for (port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++) {
            vty->env.ge_port_id = port;
            vty_port_cos_sched_mode(self, vty, argc, argv);
        }
    }
#ifdef XGE_SUPPORT
    else if (vty->node == XGE_MULTI_NODE) {
        for (port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++) {
            vty->env.xge_port_id = port;
            vty_port_cos_sched_mode(self, vty, argc, argv);
        }
    }
#endif
    else {
        vty_out(vty, "  Error: invalid node for range config!%s", VTY_NEWLINE);
        return CMD_WARNING;
    }

    return CMD_SUCCESS;
}

DEFUN(vty_port_cos_show_map_queue,
	vty_port_cos_show_map_queue_cmd,
	"show qos map-queue",
	SHOW_STR
	"Qos configuration\n"
	"show qos mapping parameters\n")
{
	int rv = RT_OK;
	int i = 0;
	cos_qos_t *temp;
	unsigned int port;

	sw_port_config_msg msg_qos_cos;
	memset(&msg_qos_cos, 0x00, sizeof(msg_qos_cos));

	if(vty->node == GE_NODE || vty->node == GE_MULTI_NODE){
		//port = geif_panel_to_sw(vty->env.ge_port_id);
		port = vty->env.ge_port_id;
		msg_qos_cos.type = 1;
	}
	/*
	else if(vty->node == GPON_OLT_NODE){
		port = geif_panel_to_sw(vty->env.pon_port_id);
	}*/
#ifdef XGE_SUPPORT
	else if(vty->node == XGE_NODE || vty->node == XGE_MULTI_NODE){
		//port = xgeif_panel_to_sw(vty->env.xge_port_id);
		port = vty->env.xge_port_id;
		msg_qos_cos.type = 2;
	}
#endif
        else{
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty, "	Error: error node ! %s", VTY_NEWLINE); 
		return CMD_SUCCESS;
	}

	PRINT_LOG(PRINT_VAL, "port=%d", port);
	msg_qos_cos.port_id = port;
	msg_qos_cos.rsv 		= argc;
		
	rv = sw_bsp_cos_port_show(&msg_qos_cos);
	if (rv != 0) {
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty, " Show cos failed ! %s", VTY_NEWLINE); 

		return (CMD_SUCCESS);
	}

	temp = (cos_qos_t *)msg_qos_cos.msg;
    SW_CHECK_MULTI_NODE_PORT_NUMBER_SHOW(vty->node);
	vty_out(vty, " Current port qos mapping parameter is : %s", VTY_NEWLINE);
	vty_out(vty, " priority<--->COSQ %s", VTY_NEWLINE);
	vty_out(vty, "    0          %d %s", temp->cosq[0], VTY_NEWLINE);
	vty_out(vty, "    1          %d %s", temp->cosq[1], VTY_NEWLINE);
	vty_out(vty, "    2          %d %s", temp->cosq[2], VTY_NEWLINE);
	vty_out(vty, "    3          %d %s", temp->cosq[3], VTY_NEWLINE);
	vty_out(vty, "    4          %d %s", temp->cosq[4], VTY_NEWLINE);
	vty_out(vty, "    5          %d %s", temp->cosq[5], VTY_NEWLINE);
	vty_out(vty, "    6          %d %s", temp->cosq[6], VTY_NEWLINE);
	vty_out(vty, "    7          %d %s", temp->cosq[7], VTY_NEWLINE);
	#if 0
	vty_out(vty, "    0          %d %d %s", temp->priority[0], temp->cosq[0], VTY_NEWLINE);
	vty_out(vty, "    1          %d %d %s", temp->priority[1], temp->cosq[1], VTY_NEWLINE);
	vty_out(vty, "    2          %d %d %s", temp->priority[2], temp->cosq[2], VTY_NEWLINE);
	vty_out(vty, "    3          %d %d %s", temp->priority[3], temp->cosq[3], VTY_NEWLINE);
	vty_out(vty, "    4          %d %d %s", temp->priority[4], temp->cosq[4], VTY_NEWLINE);
	vty_out(vty, "    5          %d %d %s", temp->priority[5], temp->cosq[5], VTY_NEWLINE);
	vty_out(vty, "    6          %d %d %s", temp->priority[6], temp->cosq[6], VTY_NEWLINE);
	vty_out(vty, "    7          %d %d %s", temp->priority[7], temp->cosq[7], VTY_NEWLINE);
	#endif
#if 0
	int rv;
	int i;
	void *pp1;
	return_cos_t *temp;
	unsigned int port;
	unsigned char mapOutPriority[8] = {0}; /*per port support 8 queues*/
	unsigned int ge_port[ZMA00_GE_NUM] = {13,12,11,10};

	if (vty->node == CONFIG_INTER_GE) { 
		port = ge_port[vty->mode_index.brcm_port_id - 1];
	}
	else if (vty->node == CONFIG_INTER_PON) {
		port = vty->mode_index.olt_mode_id + 2;
	}
	else {
		PMC_vty_out(vty, "into error node ! %s", VTY_NEWLINE); 
		return (CMD_SUCCESS);
	}

	if (NULL == (pp1 = malloc(sizeof(return_cos_t)))) {
		PMC_vty_out(vty, " Not enough memory for show cos ! %s", VTY_NEWLINE); 
		return (CMD_SUCCESS);
	}
	memset(pp1, 0, sizeof(return_cos_t));
	rv = broadcom_cos_show_port(port, pp1);
	if (rv != 0) {
		PMC_vty_out(vty, " Show cos failed ! %s", VTY_NEWLINE); 
		free(pp1);
		return (CMD_SUCCESS);
	}

	temp = (return_cos_t *)pp1;
	
	PMC_vty_out(vty, " Current port qos mapping parameter is : %s", VTY_NEWLINE);
	PMC_vty_out(vty, " priority<--->COSQ %s", VTY_NEWLINE);
	PMC_vty_out(vty, "	 0					 %d %s", temp->priority[0], VTY_NEWLINE);
	PMC_vty_out(vty, "	 1					 %d %s", temp->priority[1], VTY_NEWLINE);
	PMC_vty_out(vty, "	 2					 %d %s", temp->priority[2], VTY_NEWLINE);
	PMC_vty_out(vty, "	 3					 %d %s", temp->priority[3], VTY_NEWLINE);
	PMC_vty_out(vty, "	 4					 %d %s", temp->priority[4], VTY_NEWLINE);
	PMC_vty_out(vty, "	 5					 %d %s", temp->priority[5], VTY_NEWLINE);
	PMC_vty_out(vty, "	 6					 %d %s", temp->priority[6], VTY_NEWLINE);
	PMC_vty_out(vty, "	 7					 %d %s", temp->priority[7], VTY_NEWLINE);

	free(pp1);
#endif	
	return (CMD_SUCCESS);
}

DEFUN(vty_port_cos_show_map_queue_range,
    vty_port_cos_show_map_queue_range_cmd,
    "show qos map-queue",
    SHOW_STR
    "Qos configuration\n"
    "show qos mapping parameters\n")
{
   int port = 0;
   if(GE_MULTI_NODE == vty->node){
      for(port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++){
         vty->env.ge_port_id = port;
         vty_port_cos_show_map_queue(self, vty, argc, argv);
      }
   }
#ifdef XGE_SUPPORT
   else if(XGE_MULTI_NODE == vty->node){
      for(port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++){
         vty->env.xge_port_id = port;
         vty_port_cos_show_map_queue(self, vty, argc, argv);
      }
   }
#endif

   return CMD_SUCCESS;
}

DEFUN(vty_port_cos_show_sched_mode,
	vty_port_cos_show_sched_mode_cmd,
	"show qos sched",
	SHOW_STR
	"Qos configuration\n"
	"sched method\n")
{
	int rv = 0;
	int i = 0;
	int port = 0;
	cos_qos_t *temp;
	char modeStr[64] = {0};
	unsigned char mapOutPriority[8] = {0}; /*per port support 8 queues*/
	
	sw_port_config_msg msg_qos_cos;
	memset(&msg_qos_cos, 0x00, sizeof(msg_qos_cos));

	if(vty->node == GE_NODE || vty->node == GE_MULTI_NODE){
		//port = geif_panel_to_sw(vty->env.ge_port_id);
		port = vty->env.ge_port_id;
		msg_qos_cos.type = 1;
	}
	/*
	else if(vty->node == GPON_OLT_NODE){
		port = geif_panel_to_sw(vty->env.pon_port_id);
	}*/
#ifdef XGE_SUPPORT
	else if(vty->node == XGE_NODE || vty->node == XGE_MULTI_NODE){
		//port = xgeif_panel_to_sw(vty->env.xge_port_id);
		port = vty->env.xge_port_id;
		msg_qos_cos.type = 2;
	}
#endif
        else{
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty, "	Error: error node ! %s", VTY_NEWLINE); 
		return CMD_SUCCESS;
	}

	PRINT_LOG(PRINT_VAL, "port=%d", port);
	msg_qos_cos.port_id = port;
	msg_qos_cos.rsv 		= argc;

	
	rv = sw_bsp_cos_port_show(&msg_qos_cos);
	if (rv != 0) {
        SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty, " Show cos failed ! %s", VTY_NEWLINE); 
		return (CMD_SUCCESS);
	}

	temp = (cos_qos_t *)msg_qos_cos.msg;

	if (temp->mode == 0x01) { /*sp*/
		strcpy(modeStr, "strict priority");
	} else if (temp->mode == 0x02) { /*sp + wrr*/
		strcpy(modeStr, "strict priority and weighted round robin");
	} else if (temp->mode == 0x03) { /*wrr*/
		strcpy(modeStr, "weighted round robin");
	} else {}
    SW_CHECK_MULTI_NODE_PORT_NUMBER_SHOW(vty->node);
	vty_out(vty, " Current port schedule is : %s %s", modeStr, VTY_NEWLINE);
	if (temp->mode != 1) {	/*strict priority have no weight*/
		vty_out(vty, " Current port weight : %d %d %d %d %d %d %d %d %s", 
												temp->weight[0],
												temp->weight[1],
												temp->weight[2],
												temp->weight[3],
												temp->weight[4],
												temp->weight[5],
												temp->weight[6],
												temp->weight[7],
												VTY_NEWLINE);
	}


#if 0
	int rv;
	int i;
	void *pp1;
	return_cos_t *temp;
	unsigned int port;
	unsigned char mapOutPriority[8] = {0}; /*per port support 8 queues*/
	unsigned int ge_port[ZMA00_GE_NUM] = {13,12,11,10};
	char modeStr[64] = {0};

	if (vty->node == CONFIG_INTER_GE) { 
		port = ge_port[vty->mode_index.brcm_port_id - 1];
	}
	else if (vty->node == CONFIG_INTER_PON) {
		port = vty->mode_index.olt_mode_id + 2;
	}
	else {
		PMC_vty_out(vty, "into error node ! %s", VTY_NEWLINE); 
		return (CMD_SUCCESS);
	}

	if (NULL == (pp1 = malloc(sizeof(return_cos_t)))) {
		PMC_vty_out(vty, " Not enough memory for show cos ! %s", VTY_NEWLINE); 
		return (CMD_SUCCESS);
	}
	memset(pp1, 0, sizeof(return_cos_t));
	rv = broadcom_cos_show_port(port, pp1);
	if (rv != 0) {
		PMC_vty_out(vty, " Show cos failed ! %s", VTY_NEWLINE); 
		free(pp1);
		return (CMD_SUCCESS);
	}

	temp = (return_cos_t *)pp1;

	if (temp->mode == 0x01) { /*sp*/
		strcpy(modeStr, "strict priority");
	} else if (temp->mode == 0x02) { /*sp + wrr*/
		strcpy(modeStr, "strict priority and weighted round robin");
	} else if (temp->mode == 0x03) { /*wrr*/
		strcpy(modeStr, "weighted round robin");
	} else {}
	
	PMC_vty_out(vty, " Current port schedule is : %s %s", modeStr, VTY_NEWLINE);
	if (temp->mode != 1) {	/*strict priority have no weight*/
		PMC_vty_out(vty, " Current port weight : %d %d %d %d %d %d %d %d %s", 
												temp->weight[0],
												temp->weight[1],
												temp->weight[2],
												temp->weight[3],
												temp->weight[4],
												temp->weight[5],
												temp->weight[6],
												temp->weight[7],
												VTY_NEWLINE);
	}


	free(pp1);

	#endif
	return (CMD_SUCCESS);
}

DEFUN(vty_port_cos_show_sched_mode_range,
    vty_port_cos_show_sched_mode_range_cmd,
    "show qos sched", 
    SHOW_STR
    "Qos configuration\n"
    "sched method\n")
{
   int port = 0;      
   if(GE_MULTI_NODE == vty->node){
      for(port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++){
         vty->env.ge_port_id = port; 
         vty_port_cos_show_sched_mode(self, vty, argc, argv);
      }
   }
#ifdef XGE_SUPPORT
   else if(XGE_MULTI_NODE == vty->node){
      for(port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++){
         vty->env.xge_port_id = port; 
         vty_port_cos_show_sched_mode(self, vty, argc, argv);
      }
   }
#endif   

   return CMD_SUCCESS;
}
///////////////////////////////////////////////////////////


DEFUN (vty_queue_schedule_mode_set,
    vty_queue_schedule_mode_set_cmd,
    "queue-scheduler (sp|wrr <0-100> <0-100> <0-100> <0-100> <0-100> <0-100> <0-100> <0-100>)",
    CMD_QUEUE_SCHEDULER_PROMPT
    CMD_SP_MODE_PROMPT
    CMD_WRR_MODE_PROMPT
    CMD_QUEUE0_WEIGHT_PROMPT
    CMD_QUEUE1_WEIGHT_PROMPT
    CMD_QUEUE2_WEIGHT_PROMPT
    CMD_QUEUE3_WEIGHT_PROMPT
    CMD_QUEUE4_WEIGHT_PROMPT
    CMD_QUEUE5_WEIGHT_PROMPT
    CMD_QUEUE6_WEIGHT_PROMPT
    CMD_QUEUE7_WEIGHT_PROMPT)
{
    int rv = 0;
    sw_port_config_msg msg = {0};
    sw_queue_schedule_t *p_scheduler;
    int sum = 0;
    int i;

    p_scheduler = msg.msg;

    if(!strcmp(argv[0], "wrr"))
    {
        p_scheduler->mode = SW_QUEUE_SCHEDULE_MODE_WRR;
        for(i = 0; i < 8; i++)
            p_scheduler->weight[i] = atoi(argv[i+1]);
        for(i = 0; i < 8; i++)
            sum += p_scheduler->weight[i];
        if(sum != 100)
        {
            vty_out(vty, "  Error: The sum of weights should be 100!%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }
    else
    {
        p_scheduler->mode = SW_QUEUE_SCHEDULE_MODE_SP;
    }

    msg.rsv = SW_CMD_QUEUE_MODE_SET;
    
    rv = sw_bsp_queue_schedule_set(&msg);
    if(rv != 0)
    {
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv,VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    queue_scheduler_mode = 1 ;

    return CMD_SUCCESS;
}

DEFUN(vty_show_queue_scheduler,
      vty_show_queue_scheduler_cmd,
      "show queue-scheduler",
      SHOW_STR
      "Show queue scheduler configuration\n")
{
    int rv = 0;
    sw_port_config_msg msg = {0};
    sw_queue_schedule_t *p_scheduler;
    memset(&msg, 0x00, sizeof(msg));

    int i;

    msg.rsv = SW_CMD_QUEUE_MODE_GET;

    rv = sw_bsp_queue_schedule_get(&msg);

    if(rv != 0)
    {
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv,VTY_NEWLINE);
        return 1;
    }

    p_scheduler =(sw_queue_schedule_t *)msg.msg;
      if (p_scheduler->mode == 0x01) {
                vty_out(vty,"strict %s",VTY_NEWLINE);
        } else if (p_scheduler->mode == 0x02) {
                  vty_out(vty,"sp + wrr %s",VTY_NEWLINE);

      }
	 else if (p_scheduler->mode == 0x03) {

                  vty_out(vty,"wrr %s",VTY_NEWLINE);

      } 

	 else {
                  vty_out(vty,"failed to fetch mode value %s",VTY_NEWLINE);
}

    if( p_scheduler->mode == 0x03 )
    {
	for(i = 0 ;i < COS_QUEUE_MAX ; i++)
	{ 
		vty_out(vty,"The Queue%d weight is %d %s",i,p_scheduler->weight[i],VTY_NEWLINE);
	}
    }

    return 1;
}

//Added by Vikram
DEFUN (vty_queue_schedule_dscp_set,
       vty_queue_schedule_dscp_set_cmd,
      "queue-scheduler (dscp-mode|dscp-map <0-63> <0-7>)",
       CMD_QUEUE_SCHEDULER_PROMPT
       CMD_DSCP_MODE_PROMPT
       CMD_DSCP_PRIO_VAL)	    
{
    int rv=0; 
    sw_port_config_msg msg = {0};
    sw_queue_schedule_t *p_scheduler;
    int sum = 0;
    int i,k;  
    p_scheduler = msg.msg;


  if (!strcmp(argv[0], "dscp-mode")) {
        p_scheduler->mode = SW_CMD_DSCP_MODE_SET;
        msg.rsv = SW_CMD_DSCP_SET;
	if (argc != 1) { 
            vty_out(vty, "Invalid command format!.%s", VTY_NEWLINE);
            return CMD_WARNING;
        }
   

    } 

   else if(!strcmp(argv[0], "dscp-map")) {        

	if (argc != 3) { 
            vty_out(vty, "Invalid command format! Please provide exactly one DSCP and Prio pair.%s", VTY_NEWLINE);
            return CMD_WARNING;
        }

   if (atoi(argv[1]) < 0 || atoi(argv[1]) > 63 || atoi(argv[2]) < 0 || atoi(argv[2]) > 7) {
      vty_out(vty, "Invalid DSCP or priority value! DSCP: 0-63, Priority: 0-7%s", VTY_NEWLINE);
      return CMD_WARNING;
 }

	 p_scheduler->mode = SW_CMD_DSCP_MAP_SET;
	 msg.rsv = SW_CMD_DSCP_SET;
	 p_scheduler->cos_map.dscp = (unsigned char)atoi(argv[1]);
	 p_scheduler->cos_map.dscp_prio = (unsigned char)atoi(argv[2]);

     }
     else{
	vty_out(vty, "Invalid command!%s", VTY_NEWLINE);
	return CMD_WARNING;
	}
    

    rv = sw_bsp_queue_dscp_set(&msg);
    if(rv != 0)
    {
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv,VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}



//Added by Vikram
DEFUN (show_vty_queue_schedule_dscp_mode,
    show_vty_queue_schedule_dscp_mode_cmd,
    "show queue-scheduler dscp-mode",
     SHOW_STR
     "DSCP Mode & map set"
     )
{
    int rv = 0; 
    sw_port_config_msg msg = {0};
    sw_queue_schedule_t *p_scheduler=NULL;
    int i;  

     
   memset(&msg,0x00,sizeof(msg));
   rv=sw_bsp_dscp_mode_show(&msg);

   if(rv != 0)
    {
            vty_out(vty, "  Error: Operation fail[%d]!%s", rv,VTY_NEWLINE);
            return CMD_SUCCESS;
        }



    p_scheduler =(sw_queue_schedule_t *)msg.msg;


    if (p_scheduler != NULL && p_scheduler->mode == SW_CMD_DSCP_MODE_SET) {
        vty_out(vty, "  DSCP MODE : Enabled %s", VTY_NEWLINE);
      } else {
           vty_out(vty, "DSCP MODE: Disabled %s", VTY_NEWLINE);
        }
 vty_out(vty,"DSCP value     802.1P Priority %s",VTY_NEWLINE);
   vty_out(vty,"------------------------------ %s",VTY_NEWLINE);


for (i = 0; i < 64; i++) {
        vty_out(vty," DSCP %2d        %2d%s",i,p_scheduler->cos_map.dp_arr[i],VTY_NEWLINE);
              } 

}

//ended



DEFUN (vty_queue_schedule_cos_map_set,
    vty_queue_schedule_cos_map_set_cmd,
    "queue-scheduler cos-map cos0 <0-7> cos1 <0-7> cos2 <0-7> cos3 <0-7> cos4 <0-7> cos5 <0-7> cos6 <0-7> cos7 <0-7>",
    CMD_QUEUE_SCHEDULER_PROMPT
    CMD_COS_MAP_PROMPT
    CMD_COS0_PROMPT
    CMD_QUEUE_NUM_PROMPT
    CMD_COS1_PROMPT
    CMD_QUEUE_NUM_PROMPT
    CMD_COS2_PROMPT
    CMD_QUEUE_NUM_PROMPT
    CMD_COS3_PROMPT
    CMD_QUEUE_NUM_PROMPT
    CMD_COS4_PROMPT
    CMD_QUEUE_NUM_PROMPT
    CMD_COS5_PROMPT
    CMD_QUEUE_NUM_PROMPT
    CMD_COS6_PROMPT
    CMD_QUEUE_NUM_PROMPT
    CMD_COS7_PROMPT
    CMD_QUEUE_NUM_PROMPT)
{
    int rv = 0;
    sw_port_config_msg msg = {0};
    sw_queue_schedule_t *p_scheduler;
    int i;

    p_scheduler = msg.msg;
    
    for(i = 0; i < 8; i++)
        p_scheduler->cos_map.cosq[i] = atoi(argv[i]);
        
    msg.rsv = SW_CMD_QUEUE_COS_MAP_SET;
    
    rv = sw_bsp_queue_schedule_set(&msg);
    if(rv != 0)
    {
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv,VTY_NEWLINE);
        return CMD_SUCCESS;
    }

     queue_scheduler_cosmap = 1; 

    return CMD_SUCCESS;
}


DEFUN(vty_show_cosmap,
      vty_show_queue_scheduler_cos_map_cmd,
      "show queue-scheduler cos-map",
      SHOW_STR
      "Show queue scheduler configuration\n")
{
    int rv = 0;
    sw_port_config_msg msg = {0};
    sw_queue_schedule_t *p_scheduler;
    int i;

    msg.rsv = SW_CMD_QUEUE_COS_MAP_GET ;

    rv = sw_bsp_queue_schedule_get(&msg);

    p_scheduler =(sw_queue_schedule_t *)msg.msg;

    for(i=0;i<8;i++)
    {
	vty_out(vty,"Prio %d ===> %d %s",i,p_scheduler->cos_map.cosq[i],VTY_NEWLINE);
    }
   return CMD_SUCCESS;
}

//Added by vikram
DEFUN (vty_queue_schedule_del,
    vty_queue_schedule_del_cmd,
    "no queue-scheduler",
    CMD_NO_PROMPT
    CMD_QUEUE_SCHEDULER_PROMPT)
{
    int rv = 0;
    sw_port_config_msg msg = {0};

    msg.rsv = SW_CMD_QUEUE_MODE_DEL;
    
    rv = sw_bsp_queue_schedule_set(&msg);
    if(rv != 0)
    {
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv,VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}


//Added by Vikram

DEFUN (vty_queue_schedule_dscp_off,
    vty_queue_schedule_dscp_off_cmd,
    "no queue-scheduler dscp",
    CMD_NO_PROMPT
    CMD_QUEUE_SCHEDULER_PROMPT)
{
    int rv = 0; 
    sw_port_config_msg msg = {0};

    msg.rsv = SW_CMD_QUEUE_DSCP_OFF;

    rv = sw_bsp_queue_schedule_dscp_off(&msg);
    if(rv != 0)
    {    
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv,VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    return CMD_SUCCESS;
}

//ended


DEFUN (vty_queue_schedule_cos_map_del,
    vty_queue_schedule_cos_map_del_cmd,
    "no queue-scheduler cos-map",
    CMD_NO_PROMPT
    CMD_QUEUE_SCHEDULER_PROMPT
    CMD_COS_MAP_PROMPT)
{
    int rv = 0;
    sw_port_config_msg msg = {0};

    msg.rsv = SW_CMD_QUEUE_MODE_COS_MAP_DEL;
    
    rv = sw_bsp_queue_schedule_set(&msg);
    if(rv != 0)
    {
        vty_out(vty, "  Error: Operation fail[%d]!%s", rv,VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}


///////////////////////////////////////////////////////////
//Modified by vishwa
int sw_queue_scheduler_config_write(struct vty *vty)
{
    int rv = 0;
    sw_port_config_msg msg = {0};
    sw_queue_schedule_t *p_scheduler;
    int i;

    if( queue_scheduler_mode == 1)
    {
    msg.rsv = SW_CMD_QUEUE_MODE_GET;

    rv = sw_bsp_queue_schedule_get(&msg);
    
    p_scheduler =(sw_queue_schedule_t *)msg.msg;

        if(p_scheduler->mode == 0x01)
        {
		
                vty_out(vty, "queue-scheduler sp %s", VTY_NEWLINE);
        }
        if(p_scheduler->mode == 0x03)
	{    
                vty_out(vty, "queue-scheduler wrr ");

                for(i = 0; i < COS_QUEUE_MAX; i++)
                    vty_out(vty, "%d ", p_scheduler->weight[i]);

                vty_out(vty, "%s", VTY_NEWLINE);
        }
    }

    if(queue_scheduler_cosmap == 1)
    {
        memset(&msg, 0, sizeof(sw_port_config_msg));

    	msg.rsv =  SW_CMD_QUEUE_COS_MAP_GET;
    
    	rv = sw_bsp_queue_schedule_get(&msg);

    	p_scheduler = (sw_queue_schedule_t *)msg.msg;

        vty_out(vty, "queue-scheduler cos-map ");

        for(i = 0; i < 8; i++)
            vty_out(vty, "cos%d %d ", i, p_scheduler->cos_map.cosq[i]);

        vty_out(vty, "%s", VTY_NEWLINE);
    }

    return 1;
}

DEFUN (vty_queue_scheduler_show_running_config_all,
       vty_queue_scheduler_show_running_config_all_cmd,
       "show running-config queue-scheduler",
       CMD_SHOW
       CMD_RUNNING_CONFIG_PROMPT
       CMD_QUEUE_SCHEDULER_PROMPT
       CMD_COS_MAP_PROMPT)
{

    sw_queue_scheduler_config_write(vty);

    return CMD_SUCCESS;
}


//ended

int switch_port_attr_all_config_write(struct vty* vty)
{
	
    int rv = CMD_SUCCESS;
    int port_shmid = -1;
    bcm_port_t port_id = 0, phy_port = 0, port = 0;
    port_mng 	*port_attr = NULL;
    sw_port_config_msg port_msg;
    sw_service_port_msg ds_bcast_msg;
    uint32 packet_pps = 0;
    uint8 storm_type = 0;
    uint32 kbits_sec = 0;
    uint32 kbits_burst = 0;
    int i = 0;
    sw_dhcp_snoop_cfg_t *p_dhcpSnoopCfg;
    sw_dhcp_snoop_port_cfg_t *p_dhcpSnoopPortCfg;
    ts_dhcp_msg dhcp_msg = {0};
    u8_t tag_buf[256],untag_buf[256];
    int tag_buf_strlen, untag_buf_strlen;
    int ds_bcast_arr[SYS_PON_PORT_MAX] = {0};

    TS_VTY_SHM_PARAM_DEFINE
    TS_VTY_SHM_CREAT(KEY_SW_DHCP_SNOOP_CFG_GET, sizeof(sw_dhcp_snoop_cfg_t), p_dhcpSnoopCfg)

    dhcp_msg.rsv = KEY_SW_DHCP_SNOOP_CFG_GET;

    rv = bsp_sw_dhcp_snooping_get_all(&dhcp_msg);  
    if(CMD_SUCCESS != rv){
        vty_out(vty, "!  Error: Operation fail[%d]!%s", rv, VTY_NEWLINE); 
        goto SHM_DETACH;
    }

    memset(&port_msg, 0x00, sizeof(sw_port_config_msg));
	
    port_attr = (port_mng *)get_share_memory(&port_shmid, (key_t)KEY_GET_PORT_ATTR_ALL, SYS_PORT_MAX*sizeof(port_mng));
    rv = sw_bsp_get_port_attr_show(&port_msg);

     memset(&ds_bcast_msg, 0, sizeof(ds_bcast_msg));

    if (bsp_ds_bcast_running_config_get(&ds_bcast_msg) == RT_OK) {
    memcpy(ds_bcast_arr, ds_bcast_msg.msg, ds_bcast_msg.rsv);
    }
    ForeachAllPort(port_id)
    {		
	i = port_id - 1;
	if(i < SYS_PON_PORT_MAX){
	    port = index_to_ponport(port_id);		
	    vty_out(vty, "interface gpon-olt 0/%d %s", port, VTY_NEWLINE);

            /*port enable|disable*/
	    if(port_attr[i].attr.state == TRUE)
	        vty_out(vty, " port enable %s", VTY_NEWLINE);
	    else
       		vty_out(vty, " port disable %s", VTY_NEWLINE);

            if (ds_bcast_arr[i]) {
           vty_out(vty, " ds-bcast enable %s", VTY_NEWLINE);
             }
        if (port_attr[i].attr.description[0] != '\0')                               
        vty_out(vty, " description %s%s", port_attr[i].attr.description, VTY_NEWLINE);
        
	
	}else if((SYS_PON_PORT_MAX <= i) && 
			i < (SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX)){
	    port = index_to_geport(i+1);
	    vty_out(vty, "interface ge 0/%d %s", port, VTY_NEWLINE);
		
            /*port enable|disable*/
	    if(port_attr[i].attr.state == TRUE)
	        vty_out(vty, " port enable %s", VTY_NEWLINE);
	    else
		vty_out(vty, " port disable %s", VTY_NEWLINE);

	    //port auto-negotiation enable|disable
	   /* if(port_attr[i].attr.auto_neg)
		vty_out(vty, " port auto-negotiation enable %s", VTY_NEWLINE);
	    else
		vty_out(vty, " port auto-negotiation disable %s", VTY_NEWLINE);
           */
		if (port_attr[i].attr.description[0] != '\0')
        vty_out(vty, " description %s%s", port_attr[i].attr.description, VTY_NEWLINE);

	    /*port flow-control enable|disable*/
	    if((port_attr[i].attr.rx_flow_ctrl == TRUE) 
			    || (port_attr[i].attr.tx_flow_ctrl) == TRUE)
		vty_out(vty, " port flow-control enable %s", VTY_NEWLINE);
	    else
		vty_out(vty, " port flow-control disable %s", VTY_NEWLINE);
        
	}else if(i < SYS_PORT_MAX){
	    port = index_to_xgeport(i+1);
			
	    vty_out(vty, "interface xge 0/%d %s", port, VTY_NEWLINE);
	    /*port enable|disable*/
	    if(port_attr[i].attr.state == TRUE)
		vty_out(vty, " port enable %s", VTY_NEWLINE);
	    else
		vty_out(vty, " port disable %s", VTY_NEWLINE);

	    //port auto-negotiation enable|disable
	    /*if(port_attr[i].attr.auto_neg)
		vty_out(vty, " port auto-negotiation enable %s", VTY_NEWLINE);
	    else
		vty_out(vty, " port auto-negotiation disable %s", VTY_NEWLINE);
        */
         if (port_attr[i].attr.description[0] != '\0')
         vty_out(vty, " description %s%s", port_attr[i].attr.description, VTY_NEWLINE);

	    /*port flow-control enable|disable*/
	    if((port_attr[i].attr.rx_flow_ctrl == TRUE)
			    || (port_attr[i].attr.tx_flow_ctrl) == TRUE)
		vty_out(vty, " port flow-control enable %s", VTY_NEWLINE);
	    else
		vty_out(vty, " port flow-control disable %s", VTY_NEWLINE);
			
	}else
	    continue;
				
	/*port storm-control unicast|multicast|broadcast pps <2-1488100>*/
	storm_type = port_attr[i].storm_ctrl[SW_PORT_BCAST_STORM_CTRL].type;
	if(storm_type == STORM_CTRL_PPS){
	    packet_pps = port_attr[i].storm_ctrl[SW_PORT_BCAST_STORM_CTRL].pps;
	    if((packet_pps >= 2) && (packet_pps <= 1488100))		
		vty_out(vty, " port storm-control broadcast pps %d %s", port_attr[i].storm_ctrl[SW_PORT_BCAST_STORM_CTRL].pps, VTY_NEWLINE);	
	}

	storm_type = port_attr[i].storm_ctrl[SW_PORT_MCAST_STORM_CTRL].type;
	if(storm_type = STORM_CTRL_PPS){
	    packet_pps = port_attr[i].storm_ctrl[SW_PORT_MCAST_STORM_CTRL].pps;			
	    if((packet_pps >= 2) && (packet_pps <= 1488100))		
		vty_out(vty, " port storm-control broadcast pps %d %s", port_attr[i].storm_ctrl[SW_PORT_MCAST_STORM_CTRL].pps, VTY_NEWLINE);
	}
		
	storm_type = port_attr[i].storm_ctrl[SW_PORT_DLF_STORM_CTRL].type;
	if(storm_type = STORM_CTRL_PPS){
	    packet_pps = port_attr[i].storm_ctrl[SW_PORT_DLF_STORM_CTRL].pps;			
	    if((packet_pps >= 2) && (packet_pps <= 1488100))		
		vty_out(vty, " port storm-control broadcast pps %d %s", port_attr[i].storm_ctrl[SW_PORT_MCAST_STORM_CTRL].pps, VTY_NEWLINE);
	}
		
	/*port rate-limit egress|ingress */	
	if(port_attr[i].rate[SW_RATE_TYPE_INGRESS].type == SW_RATE_TYPE_INGRESS){
	    kbits_sec = port_attr[i].rate[SW_RATE_TYPE_INGRESS].kbits_sec;
	    vty_out(vty, " port rate-limit ingress %d %s", kbits_sec, VTY_NEWLINE);
	}
		
	if(port_attr[i].rate[SW_RATE_TYPE_EGRESS].type == SW_RATE_TYPE_EGRESS){			
	    kbits_sec = port_attr[i].rate[SW_RATE_TYPE_EGRESS].kbits_sec;
	    vty_out(vty, " port rate-limit egress %d %s", kbits_sec, VTY_NEWLINE);
	}		
        //iso_enable
        if(port_attr[i].attr.iso_enable == TRUE){
            vty_out(vty, " port isolation enable%s", VTY_NEWLINE);
        }
	else{
	    vty_out(vty, " port isolation disable%s", VTY_NEWLINE);
        }
	//port mode (access | trunk | hybrid)
	if(port_attr[i].vlan.type == PORT_TYPE_ACCESS){
	    vty_out(vty, " vlan mode access%s", VTY_NEWLINE);
	}
	else if(port_attr[i].vlan.type == PORT_TYPE_TRUNK){
	    vty_out(vty, " vlan mode trunk%s", VTY_NEWLINE);
	}
	else{
	    vty_out(vty, " vlan mode hybrid%s", VTY_NEWLINE);
    }

    /*port default-vlan*/
    if(port_attr[i].vlan.pvid > DEFAULT_PVID){		
          //vty_out(vty, "port=%d port_id=%d i=%d %s", port, port_id, i, VTY_NEWLINE);			
          vty_out(vty, " port default-vlan %d %s", port_attr[i].vlan.pvid, VTY_NEWLINE);		
    }
    memset(tag_buf, 0x00, sizeof(tag_buf));
    convert_vlan_to_str(port_attr[i].vlan.tagged, SW_VLAN_ID_MIN, SW_VLAN_ID_MAX, tag_buf);
    tag_buf_strlen = strlen(tag_buf);
    if(tag_buf_strlen)
        vty_out(vty, " vlan %s tagged%s",tag_buf,VTY_NEWLINE);

    memset(tag_buf, 0x00, sizeof(tag_buf));
    convert_vlan_to_str(port_attr[i].vlan.untagged, SW_VLAN_ID_MIN, SW_VLAN_ID_MAX, untag_buf);
    untag_buf_strlen = strlen(untag_buf);

    if(untag_buf_strlen)
        vty_out(vty, " vlan %s untagged%s",untag_buf,VTY_NEWLINE);
    //dhcp snooping
    if( SYS_PON_PORT_MAX <= i )
        {
            p_dhcpSnoopPortCfg = &p_dhcpSnoopCfg->port[i];
            if( DHCP_SNOOPING_TRUST_ENABLED == p_dhcpSnoopPortCfg->trust)
                vty_out(vty, " dhcp-snooping trust%s", VTY_NEWLINE);
        }
	/*mirror dst-port ge 2 all*/
	if(port_attr[i].mirror.dst && port_attr[i].mirror.src){
	    port = index_to_geport(port_attr[i].mirror.dst);
	    switch(port_attr[i].mirror.type){
		case SW_MIRROR_TYPE_INGRESS:
		    vty_out(vty, " mirror dst-port ge %d ingress %s", port, VTY_NEWLINE);
			break;
		case SW_MIRROR_TYPE_EGRESS:
		    vty_out(vty, " mirror dst-port ge %d egress %s", port, VTY_NEWLINE);
		        break;
		case SW_MIRROR_TYPE_ALL:
		    vty_out(vty, " mirror dst-port ge %d all %s", port, VTY_NEWLINE);
			break;
		default:
			break;

	    }
	}
                
	vty_out(vty, "exit %s", VTY_NEWLINE);
    }
	
    share_memory_remove(port_attr);
    share_memory_delete(port_shmid);

    TS_VTY_SHM_REMOVE

    return 1;
}

int	switch_port_all_config_write(struct vty* vty)
{
	int rv = CMD_SUCCESS;
	vty_out(vty, "%s", VTY_NEWLINE);
	vty_out(vty, "! %s", VTY_NEWLINE);
	vty_out(vty, "![Port configuration] %s", VTY_NEWLINE); 
	vty_out(vty, "! %s", VTY_NEWLINE);


	switch_port_attr_all_config_write(vty);



	
	
	vty_out(vty, "! %s", VTY_NEWLINE);
	
	return rv;
}

int vty_get_all_port_configuration(struct vty* vty)
{


}

int switch_port_ge_config_write(struct vty* vty)
{

	rstp_if_ge_config_write(vty);//Added by Anthony@20180813 for rstp config
    vlan_translation_config_write(vty);
    tpid_config_write(vty);

	return 1;
}
int switch_port_trunk_config_write(struct vty* vty)
{

	rstp_if_trunk_config_write(vty);

	return 1;
}


int switch_port_xge_config_write(struct vty* vty)
{
    
}

//Added by vishwa
int sw_queue_scheduler_dscp_config_write(struct vty* vty)
{
	 int rv = 0;
         sw_port_config_msg msg = {0};
         sw_queue_schedule_t *p_scheduler;
         int i;
         int k=0;

	  rv=sw_bsp_dscp_mode_show(&msg);
	  if(rv != 0)
           {
                vty_out(vty, "  Error: Operation fail[%d]!%s", rv,VTY_NEWLINE);
                return CMD_SUCCESS;
            }

          p_scheduler =(sw_queue_schedule_t *)msg.msg;

	   if (p_scheduler != NULL && p_scheduler->mode == SW_CMD_DSCP_MODE_SET) {
            
         
 
	
	for(i=0;i<64;i++)
       {
	     if(i!=0 && i%8 ==0)
	     {
		k++;
	     }	
	     if(p_scheduler->cos_map.dp_arr[i] != k)
	     {
            	vty_out(vty,"queue-scheduler dscp-map %d %d %s",i,p_scheduler->cos_map.dp_arr[i],VTY_NEWLINE);
	     }
      }

           }
	return rv;

}

//ended




DEFUN (vty_port_show_running_config_all,
    vty_port_show_running_config_all_cmd,
    "show running-config port",
    CMD_SHOW
    CMD_RUNNING_CONFIG_PROMPT
    CMD_PORT_CONFIG_PROMPT)
{

    switch_port_all_config_write(vty);

    return CMD_SUCCESS;
}


DEFUN (vty_queue_scheduler_show_running_config_dscp_all,
       vty_queue_scheduler_show_running_config_dscp_cmd,
       "show running-config queue-scheduler dscp mode",
       CMD_SHOW
       CMD_RUNNING_CONFIG_PROMPT
       CMD_QUEUE_SCHEDULER_PROMPT
       CMD_COS_MAP_PROMPT)
{

    sw_queue_scheduler_dscp_config_write(vty);

    return CMD_SUCCESS;
}

DEFUN(vty_vlan_translate,
    vty_vlan_translate_cmd,
    "vlan translation u-vlan "CMD_VLAN_RANGE" to c-vlan "CMD_VLAN_RANGE" s-vlan <1-4094>",
    CMD_VLAN_CONFIG_PROMPT
    CMD_VLAN_TRANS_CONFIG
    CMD_USER_VLAN_PROMPT
    CMD_UVLAN_RANGE
    CMD_TRANSLATE_TO_PROMPT
    CMD_CUSTOMER_VLAN_PROMPT
    CMD_CVLAN_RANGE
    CMD_SERVICE_VLAN_PROMPT
    CMD_SVLAN_ID)
{
    int u_start, u_end, c_start, c_end, s_vlan;
    int vty_port, logic_port, port, rv;
    char *u_range = argv[0];
    char *c_range = argv[1];
    s_vlan = atoi(argv[2]);

    char *dash = strchr(u_range, '-');
    if (dash) {
        *dash = '\0';
        u_start = atoi(u_range);
        u_end = atoi(dash+1);
    } else {
        u_start = u_end = atoi(u_range);
    }

    dash = strchr(c_range, '-');
    if (dash) {
        *dash = '\0';
        c_start = atoi(c_range);
        c_end = atoi(dash+1);
    } else {
        c_start = c_end = atoi(c_range);
    }

    if (u_start > u_end || c_start > c_end ||
        u_start < SW_VLAN_ID_MIN || u_end > SW_VLAN_ID_MAX ||
        c_start < SW_VLAN_ID_MIN || c_end > SW_VLAN_ID_MAX ||
        s_vlan < SW_VLAN_ID_MIN || s_vlan > SW_VLAN_ID_MAX) {
        vty_out(vty, "Invalid VLAN range%s", VTY_NEWLINE);
        return CMD_WARNING;
    }
    if ((u_end - u_start) != (c_end - c_start)) {
        vty_out(vty, "U-VLAN and C-VLAN range size must match%s", VTY_NEWLINE);
        return CMD_WARNING;
    }

    vty_port = vty->env.ge_port_id;
    logic_port = vty_port + SYS_PON_PORT_MAX;
    port = if_panel_to_sw(logic_port);

    rv = sw_bsp_vlan_translate(port, u_start, c_start, u_end, c_end, s_vlan);
    if (rv == RT_ERR_ENTRY_EXIST) {
        vty_out(vty, "Error: One or more VLANs already in use%s", VTY_NEWLINE);
        return CMD_WARNING;
    }
    else if (rv != 0) {
        vty_out(vty, "Error: VLAN translation failed(%d)%s", rv, VTY_NEWLINE);
        return CMD_WARNING;
    }
    return CMD_SUCCESS;
}

DEFUN(vty_no_vlan_translate,
    vty_no_vlan_translate_cmd,
    "no vlan translation u-vlan "CMD_VLAN_RANGE" to c-vlan "CMD_VLAN_RANGE" s-vlan <1-4094>",
    CMD_NO_STR
    CMD_VLAN_CONFIG_PROMPT
    CMD_VLAN_TRANS_CONFIG
    CMD_USER_VLAN_PROMPT
    CMD_UVLAN_RANGE
    CMD_TRANSLATE_TO_PROMPT
    CMD_CUSTOMER_VLAN_PROMPT
    CMD_CVLAN_RANGE
    CMD_SERVICE_VLAN_PROMPT
    CMD_SVLAN_ID)
{
    int u_start, u_end, c_start, c_end, s_vlan;
    int vty_port, logic_port, port, rv;
    char *u_range = argv[0];
    char *c_range = argv[1];
    s_vlan = atoi(argv[2]);

    char *dash = strchr(u_range, '-');
    if (dash) {
        *dash = '\0';
        u_start = atoi(u_range);
        u_end = atoi(dash+1);
    } else {
        u_start = u_end = atoi(u_range);
    }

    dash = strchr(c_range, '-');
    if (dash) {
        *dash = '\0';
        c_start = atoi(c_range);
        c_end = atoi(dash+1);
    } else {
        c_start = c_end = atoi(c_range);
    }

    if (u_start > u_end || c_start > c_end ||
        u_start < SW_VLAN_ID_MIN || u_end > SW_VLAN_ID_MAX ||
        c_start < SW_VLAN_ID_MIN || c_end > SW_VLAN_ID_MAX ||
        s_vlan < SW_VLAN_ID_MIN || s_vlan > SW_VLAN_ID_MAX) {
        vty_out(vty, "Invalid VLAN range%s", VTY_NEWLINE);
        return CMD_WARNING;
    }

    if ((u_end - u_start) != (c_end - c_start)) {
        vty_out(vty, "U-VLAN and C-VLAN range size must match%s", VTY_NEWLINE);
        return CMD_WARNING;
    }

    vty_port = vty->env.ge_port_id;
    logic_port = vty_port + SYS_PON_PORT_MAX;
    port = if_panel_to_sw(logic_port);

    rv = sw_bsp_vlan_translate_delete(port, u_start, c_start, u_end, c_end, s_vlan);

    if (rv == RT_ERR_ENTRY_NOT_FOUND) {
        vty_out(vty, "Error: No matching translation found for U-VLAN %d-%d, C-VLAN %d-%d, S-VLAN %d%s",
                u_start, u_end, c_start, c_end, s_vlan, VTY_NEWLINE);
        return CMD_WARNING;
    }
    else if (rv != 0) {
        vty_out(vty, "Error: No VLAN translation failed(%d)%s", rv, VTY_NEWLINE);
        return CMD_WARNING;
    }
    return CMD_SUCCESS;
}

int compare_vlan_entries(void *a,void *b) {
    vlan_translation_entry *entryA = (vlan_translation_entry *)a;
    vlan_translation_entry *entryB = (vlan_translation_entry *)b;
    
    if (entryA->port != entryB->port) {
        return entryA->port - entryB->port;
    }
    if (entryA->s_vlan != entryB->s_vlan) {
        return entryA->s_vlan - entryB->s_vlan;
    }
    if (entryA->u_vlan != entryB->u_vlan) {
        return entryA->u_vlan - entryB->u_vlan;
    }
    return entryA->c_vlan - entryB->c_vlan;
}

DEFUN(show_vlan_translation,
      show_vlan_translation_cmd,
      "show vlan translation",
      SHOW_STR
      CMD_VLAN_CONFIG_PROMPT
      CMD_VLAN_TRANS_CONFIG)
{
    int rv, i;
    int count = 0;
    vlan_translation_entry *entries = NULL;

    rv = sw_bsp_get_vlan_translation_db(&entries, &count);
    if (rv != 0 || entries == NULL) {
        vty_out(vty, "%% Error retrieving VLAN translation database (code %d)%s", rv, VTY_NEWLINE);
        return CMD_WARNING;
    }

    rv = sw_bsp_get_vlan_translation_db(&entries, &count);
    if (rv != 0 || entries == NULL) {
        vty_out(vty, "%% Error retrieving VLAN translation database (code %d)%s", rv, VTY_NEWLINE);
        return CMD_WARNING;
    }

    vlan_translation_entry valid_entries[count];
    int valid_count = 0;
    for (i = 0; i < count; i++) {
        if (entries[i].port != 0) {
            int panel_port = if_sw_to_panel(entries[i].port);
            int ge_port = panel_port - SYS_PON_PORT_MAX;

            if (ge_port >= MIN_GE_PORTS && ge_port <= MAX_GE_PORTS) {
                valid_entries[valid_count] = entries[i];
                valid_entries[valid_count].port = ge_port;
                valid_count++;
            }
        }
    }
    qsort(valid_entries, valid_count, sizeof(vlan_translation_entry), compare_vlan_entries);

    vty_out(vty, "------------------------------------%s", VTY_NEWLINE);
    vty_out(vty, "|  Port | S-VLAN | U-VLAN | C-VLAN |%s", VTY_NEWLINE);
    vty_out(vty, "------------------------------------%s", VTY_NEWLINE);

    for (i = 0; i < valid_count; i++) {
        vty_out(vty,
                "| GE%-3d | %-6d | %-6d | %-6d |%s",
                valid_entries[i].port,
                valid_entries[i].s_vlan,
                valid_entries[i].u_vlan,
                valid_entries[i].c_vlan,
                VTY_NEWLINE);
    }
    vty_out(vty, "------------------------------------%s", VTY_NEWLINE);
    vty_out(vty, "Total entries: %d%s", valid_count, VTY_NEWLINE);

    free(entries);
    return CMD_SUCCESS;
}

DEFUN(port_tpid_set,
      port_tpid_set_cmd,
      "port tpid set outer "CMD_HEX_INPUT"",
      "Port configuration\n"
      CMD_PORT_TPID_CONFIG
      CMD_PORT_TPID_SET
      CMD_TPID_OUTER
      CMD_TPID_VALUE)
{
    int vty_port, logic_port, port, rv;
    char *endptr;
    uint16_t tpid;

    vty_port = vty->env.ge_port_id;
    logic_port = vty_port + SYS_PON_PORT_MAX;
    port = if_panel_to_sw(logic_port);
    tpid = (uint16_t)strtoul(argv[0], &endptr, 16);
    if (*endptr != '\0' || argv[0][0] == '\0') {
        vty_out(vty, "%% Invalid TPID format (use hex, e.g., 0x88A8)%s", VTY_NEWLINE);
        return CMD_WARNING;
    }
    if (tpid != VLAN_802_1Q && tpid != VLAN_802_1_AD) {
        vty_out(vty, "Only 0x8100 or 0x88A8 are allowed as TPID values%s", VTY_NEWLINE);
        return CMD_WARNING;
    }

    rv = sw_bsp_set_port_outer_tpid(port, tpid);
    if (rv != 0) {
        vty_out(vty,"Failed to set TPID (error=%d)%s", rv, VTY_NEWLINE);
        return CMD_WARNING;
    }
    vty_out(vty, "Successfully set outer TPID to 0x%04x%s",
           tpid, VTY_NEWLINE);
    return CMD_SUCCESS;
}

DEFUN(show_port_tpid,
      show_port_tpid_cmd,
      "show port tpid",
      SHOW_STR
      "Port VLAN configuration.\n"
      CMD_SHOW_TPID)
{
    int vty_port, logic_port, port, rv;
    vty_port = vty->env.ge_port_id;
    logic_port = vty_port + SYS_PON_PORT_MAX;
    port = if_panel_to_sw(logic_port);

    uint16_t outer, inner;
    rv = sw_bsp_get_port_tpid(port, &outer, &inner);

    if (rv == 0) {
        vty_out(vty, "Outer tpid: 0x%04X%s", outer, VTY_NEWLINE);
        vty_out(vty, "Inner tpid: 0x%04X%s", inner, VTY_NEWLINE);
    } else {
        vty_out(vty, "%% Failed to get TPIDs (rv=%d)%s", rv, VTY_NEWLINE);
    }

    return CMD_SUCCESS;
}

void output_vlan_range(struct vty *vty, int u_start, int u_end, 
                            int c_start, int c_end, int s_vlan)
{
    if(u_start == u_end){
       if(c_start != 0){
          vty_out(vty, "vlan translation u-vlan %d to c-vlan %d s-vlan %d%s",
                u_start, c_start, s_vlan, VTY_NEWLINE);
       }
       else{
          vty_out(vty, "vlan translation u-vlan %d to s-vlan %d%s",  
                u_start, s_vlan, VTY_NEWLINE);       
       }
    } 
    else{
          vty_out(vty, "vlan translation u-vlan %d-%d to c-vlan %d-%d s-vlan %d%s",
                u_start, u_end, c_start, c_end, s_vlan, VTY_NEWLINE);
    }
}

int vlan_translation_config_write(struct vty *vty)
{
    vlan_translation_entry *entries = NULL;
    int i, ge_port, count = 0, has_trans = 0;
    
    if (sw_bsp_get_vlan_translation_db(&entries, &count) || !entries) {
        return 0;
    }
    for (i = 0; i < count; i++) {
        if (entries[i].port) {
            ge_port = if_sw_to_panel(entries[i].port) - SYS_PON_PORT_MAX;
            if (ge_port >= MIN_GE_PORTS && ge_port <= MAX_GE_PORTS) {
                has_trans = 1;
                break;
            }
        }
    }
    if (!has_trans) {
        free(entries);
        return 0;
    }
    qsort(entries, count, sizeof(vlan_translation_entry), compare_vlan_entries);

    vty_out(vty, "![vlan-translation]%s", VTY_NEWLINE);
    int curr_port = -1, curr_svlan = -1;
    int u_start = 0, u_end = 0, c_start = 0, c_end = 0;

    for (i = 0; i < count; i++) {
        if (!entries[i].port) continue;
        
        ge_port = if_sw_to_panel(entries[i].port) - SYS_PON_PORT_MAX;
        if (ge_port < MIN_GE_PORTS || ge_port > MAX_GE_PORTS) continue;
        if (ge_port != curr_port) {
            if (curr_port != -1) {
                output_vlan_range(vty, u_start, u_end, c_start, c_end, curr_svlan);
                vty_out(vty, "exit%s", VTY_NEWLINE);
            }
            curr_port = ge_port;
            vty_out(vty, "interface ge 0/%d%s", ge_port, VTY_NEWLINE);
            curr_svlan = entries[i].s_vlan;
            u_start = u_end = entries[i].u_vlan;
            c_start = c_end = entries[i].c_vlan;
        } 
        else if (entries[i].s_vlan != curr_svlan) {
            output_vlan_range(vty, u_start, u_end, c_start, c_end, curr_svlan);
            curr_svlan = entries[i].s_vlan;
            u_start = u_end = entries[i].u_vlan;
            c_start = c_end = entries[i].c_vlan;
        }
        else if (entries[i].u_vlan == u_end + 1 && entries[i].c_vlan == c_end + 1) {
            u_end++;
            c_end++;
        }
        else {
            output_vlan_range(vty, u_start, u_end, c_start, c_end, curr_svlan);
            u_start = u_end = entries[i].u_vlan;
            c_start = c_end = entries[i].c_vlan;
        }
    }
    if (curr_port != -1) {
        output_vlan_range(vty, u_start, u_end, c_start, c_end, curr_svlan);
        vty_out(vty, "exit%s", VTY_NEWLINE);
    }
    free(entries);
    return 1;
}

int tpid_config_write(struct vty *vty)
{
    int logic_port, port, has_config = 0;
    uint16_t outer_tpid, inner_tpid;
    int rv, port_num;
    vty_out(vty, "![tpid-config]%s", VTY_NEWLINE);

    for (port_num = 1; port_num <= SYS_SW_GE_PORT_MAX; port_num++) {
        logic_port = port_num + SYS_PON_PORT_MAX;
        port = if_panel_to_sw(logic_port);

        rv = sw_bsp_get_port_tpid(port, &outer_tpid, &inner_tpid);
        print_debug("Port %d: outer=0x%04X inner=0x%04X rv=%d", 
                   port_num, outer_tpid, inner_tpid, rv);

        if (rv != RT_OK || (outer_tpid == VLAN_802_1Q && inner_tpid == VLAN_802_1Q)) {
            continue;
        }
        vty_out(vty, "interface ge 0/%d%s", port_num, VTY_NEWLINE);
        
        if (outer_tpid != VLAN_802_1Q) {
            vty_out(vty, " port tpid set outer 0x%04X%s",
                   outer_tpid, VTY_NEWLINE);
        }
        
        if (inner_tpid != VLAN_802_1Q) {
            vty_out(vty, " port tpid set inner 0x%04X%s",
                   inner_tpid, VTY_NEWLINE);
        }
        vty_out(vty, "exit%s", VTY_NEWLINE);
        has_config = 1;
    }

    if (!has_config) {
        vty_out(vty, "!%s", VTY_NEWLINE);
    }
    
    return 1;
}

DEFUN(vty_vlan_translate_uvlan_svlan,
    vty_vlan_translate_uvlan_svlan_cmd,
    "vlan translation u-vlan "CMD_VLAN_RANGE" to s-vlan "CMD_VLAN_RANGE,
    CMD_VLAN_CONFIG_PROMPT
    CMD_VLAN_TRANS_CONFIG
    CMD_USER_VLAN_PROMPT
    CMD_UVLAN_RANGE
    CMD_TRANSLATE_TO_PROMPT
    CMD_SERVICE_VLAN_PROMPT
    CMD_UVLAN_RANGE)
{
    int vty_port, logic_port, port, rv;
    sw_port_config_msg msg = {0};
    vlan_translate_msg *trans_msg = NULL;
    char *u_range = NULL;
    char *s_range = NULL;
    char *ranged = NULL;

    trans_msg  = msg.msg;
    u_range  = argv[0];
    s_range  = argv[1];

    ranged = strchr(u_range, '-');
    if (ranged) {
        *ranged = '\0';
        trans_msg->u_vlan_start = atoi(u_range);
        trans_msg->u_vlan_end = atoi(ranged+1);
    } else {
        trans_msg->u_vlan_start =trans_msg->u_vlan_end = atoi(u_range);
    }

    ranged = strchr(s_range, '-');
    if (ranged) {
        *ranged = '\0';
        trans_msg->s_vlan = atoi(s_range);
        trans_msg->s_vlan_end = atoi(ranged+1);
    } else {
        trans_msg->s_vlan = trans_msg->s_vlan_end = atoi(s_range);
    }

    if (trans_msg->u_vlan_start > trans_msg->u_vlan_end || trans_msg->s_vlan > trans_msg->s_vlan_end ||
        trans_msg->u_vlan_start < SW_VLAN_ID_MIN || trans_msg->u_vlan_end > SW_VLAN_ID_MAX ||
        trans_msg->s_vlan < SW_VLAN_ID_MIN || trans_msg->s_vlan_end > SW_VLAN_ID_MAX)
    {
        vty_out(vty, "Invalid VLAN range%s", VTY_NEWLINE);
        return CMD_WARNING;
    }

    if ((trans_msg->u_vlan_end - trans_msg->u_vlan_start) != (trans_msg->s_vlan_end - trans_msg->s_vlan)) {
        vty_out(vty, "U-VLAN and S-VLAN range sizes must match%s", VTY_NEWLINE);
        return CMD_WARNING;
    }

    vty_port = vty->env.ge_port_id;
    logic_port = vty_port + SYS_PON_PORT_MAX;
    trans_msg->port = if_panel_to_sw(logic_port);

    rv = sw_bsp_vlan_translate_uvlan_svlan(&msg);
    if (rv == RT_ERR_ENTRY_EXIST) {
        vty_out(vty, "Error: One or more VLANs already in use%s", VTY_NEWLINE);
        return CMD_WARNING;
    }
    else if (rv != 0) {
        vty_out(vty, "Error: VLAN translation failed(%d)%s", rv, VTY_NEWLINE);
        return CMD_WARNING;
    }
    return CMD_SUCCESS;
}

DEFUN(no_vty_vlan_translate_uvlan_svlan,
    no_vty_vlan_translate_uvlan_svlan_cmd,
    "no vlan translation u-vlan "CMD_VLAN_RANGE" to s-vlan "CMD_VLAN_RANGE,
    CMD_NO_STR
    CMD_VLAN_CONFIG_PROMPT
    CMD_VLAN_TRANS_CONFIG
    CMD_USER_VLAN_PROMPT
    CMD_UVLAN_RANGE
    CMD_TRANSLATE_TO_PROMPT
    CMD_SERVICE_VLAN_PROMPT
    CMD_UVLAN_RANGE)
{
    int vty_port, logic_port, port, rv;
    sw_port_config_msg msg = {0};
    vlan_translate_msg *trans_msg = NULL;
    char *u_range = NULL;
    char *s_range = NULL;
    char *ranged = NULL;

    trans_msg  = msg.msg;
    u_range  = argv[0];
    s_range  = argv[1];

    ranged = strchr(u_range, '-');
    if (ranged) {
        *ranged = '\0';
        trans_msg->u_vlan_start = atoi(u_range);
        trans_msg->u_vlan_end = atoi(ranged+1);
    } else {
        trans_msg->u_vlan_start =trans_msg->u_vlan_end = atoi(u_range);
    }

    ranged = strchr(s_range, '-');
    if (ranged) {
        *ranged = '\0';
        trans_msg->s_vlan = atoi(s_range);
        trans_msg->s_vlan_end = atoi(ranged+1);
    } else {
        trans_msg->s_vlan = trans_msg->s_vlan_end = atoi(s_range);
    }

    if (trans_msg->u_vlan_start > trans_msg->u_vlan_end || trans_msg->s_vlan > trans_msg->s_vlan_end ||
        trans_msg->u_vlan_start < SW_VLAN_ID_MIN || trans_msg->u_vlan_end > SW_VLAN_ID_MAX ||
        trans_msg->s_vlan < SW_VLAN_ID_MIN || trans_msg->s_vlan_end > SW_VLAN_ID_MAX)
    {
        vty_out(vty, "Invalid VLAN range%s", VTY_NEWLINE);
        return CMD_WARNING;
    }
    if ((trans_msg->u_vlan_end - trans_msg->u_vlan_start) != (trans_msg->s_vlan_end - trans_msg->s_vlan)) {
        vty_out(vty, "U-VLAN and S-VLAN range size must match%s", VTY_NEWLINE);
        return CMD_WARNING;
    }
    vty_port = vty->env.ge_port_id;
    logic_port = vty_port + SYS_PON_PORT_MAX;
    trans_msg->port = if_panel_to_sw(logic_port);

    rv = sw_bsp_vlan_translate_uvlan_svlan_delete(&msg);
    if (rv == RT_ERR_ENTRY_EXIST) {
        vty_out(vty, "Error: One or more U-VLANs already in use%s", VTY_NEWLINE);
        return CMD_WARNING;
    }
    else if (rv != 0) {
        vty_out(vty, "Error: No VLAN translation failed(%d)%s", rv, VTY_NEWLINE);
        return CMD_WARNING;
    }

    return CMD_SUCCESS;
}

void switch_port_vty_init(void)
{

     	install_element (CONFIG_NODE, &vty_interface_ge_cmd);
     	install_element (CONFIG_NODE, &vty_interface_trunk_cmd);
        install_element (GE_MULTI_NODE, &vty_interface_ge_cmd);	
	install_element (CONFIG_NODE, &vty_interface_ge_cmd_range);	
	install_element (VLAN_NODE, &vty_interface_ge_cmd);
	install_element (GE_NODE, &vty_interface_ge_cmd);
     	install_element (TRUNK_NODE, &vty_interface_trunk_cmd);
#ifdef XGE_SUPPORT
	install_element (XGE_NODE, &vty_interface_ge_cmd);
       install_element  (XGE_MULTI_NODE ,&show_vty_port_rate_limit_range_cmd);
#endif
	install_element (GPON_OLT_NODE, &vty_interface_ge_cmd);
	install_element (GPON_ONU_NODE, &vty_interface_ge_cmd);
        install_element  (GPON_MULTI_NODE, &show_vty_port_rate_limit_range_cmd);
        install_element  (GE_MULTI_NODE ,&show_vty_port_rate_limit_range_cmd);

	install_element (CONFIG_NODE, &show_vty_port_state_all_cmd);
	install_element (CONFIG_NODE, &show_vty_port_state_all_port_cmd);   //Add by sammy@2018/11/7
	install_element (CONFIG_NODE, &show_vty_port_stat_poll_cmd);
	install_element (CONFIG_NODE, &show_vty_port_stat_poll_stop_cmd);

	install_element (GE_NODE, &vty_port_statistic_clear_cmd);	   
    install_element (GE_MULTI_NODE, &vty_port_statistic_clear_range_cmd); 
	install_element (GE_NODE, &show_vty_port_statistic_cmd);	
	install_element (GE_MULTI_NODE, &show_vty_port_statistic_range_cmd);
	install_element (GE_NODE, &show_vty_port_state_cmd);
	install_element (GE_MULTI_NODE, &show_vty_port_state_range_cmd); 
	install_element (GE_NODE, &show_vty_port_rate_limit_cmd);
	install_element (GE_NODE, &show_vty_port_strom_ctrl_cmd);
	install_element (GE_MULTI_NODE, &show_vty_port_strom_ctrl_range_cmd);
	install_element (GE_NODE, &vty_port_strom_ctrl_reset_cmd);
    install_element (GE_MULTI_NODE, &vty_port_strom_ctrl_reset_range_cmd);
	//install_element (GE_NODE, &show_vty_port_vlan_config_cmd); //Move appl/switch/vty/swtich_vlan_vty.c

	install_element (GE_NODE, &vty_port_enable_cmd);
    install_element (GE_MULTI_NODE, &vty_port_enable_range_cmd);
	install_element (GE_NODE, &vty_port_attr_conf_duplex_cmd);
	install_element (GE_MULTI_NODE, &vty_port_attr_conf_duplex_range_cmd);
	install_element (GE_NODE, &vty_port_attr_speed_cmd);
        install_element (GE_MULTI_NODE, &vty_port_attr_speed_range_cmd);
	install_element (GE_NODE, &vty_port_attr_flow_control_cmd);
	install_element (GE_MULTI_NODE, &vty_port_attr_flow_control_range_cmd);
	install_element (GE_NODE, &vty_port_attr_conf_auto_negotiation_cmd);//Add by sammy@2018/11/8
        install_element (GE_MULTI_NODE, &vty_port_attr_conf_auto_negotiation_range_cmd);
	install_element (GE_NODE, &vty_port_strom_ctrl_cmd);
    install_element (GE_MULTI_NODE, &vty_port_strom_ctrl_range_cmd);

	install_element (GE_NODE, &vty_port_rate_limit_ge_cmd);
	install_element (GE_NODE, &no_vty_port_rate_limit_cmd);
    install_element (GE_MULTI_NODE, &no_vty_port_rate_limit_range_cmd);
    
        install_element (GE_NODE, &vty_set_port_description_cmd);
        install_element (XGE_NODE, &vty_set_port_description_cmd);
        install_element (GPON_OLT_NODE, &vty_set_port_description_cmd);
	install_element(GPON_MULTI_NODE, &vty_set_port_description_range_cmd);
	install_element(GE_MULTI_NODE, &vty_set_port_description_range_cmd);
	install_element(XGE_MULTI_NODE, &vty_set_port_description_range_cmd);

        install_element (GE_NODE, &no_vty_set_port_description_cmd);
        install_element (XGE_NODE, &no_vty_set_port_description_cmd);
        install_element (GPON_OLT_NODE, &no_vty_set_port_description_cmd);
	install_element(GPON_MULTI_NODE, &no_vty_set_port_description_range_cmd);
        install_element(GE_MULTI_NODE, &no_vty_set_port_description_range_cmd);
	install_element(XGE_MULTI_NODE, &no_vty_set_port_description_range_cmd);

	install_element (GE_NODE, &vty_port_vlan_mode_cmd);
	install_element (GE_NODE, &vty_port_vlan_list_config_cmd);
	install_element (GE_MULTI_NODE, &vty_port_vlan_list_config_range_cmd);
//	install_element (GE_NODE, &no_vty_port_vlan_list_config_cmd);
	install_element (GE_MULTI_NODE, &vty_port_vlan_mode_range_cmd);
	install_element (GE_NODE, &vty_port_default_vlan_config_cmd);
	install_element (GE_NODE, &no_vty_port_default_vlan_config_cmd);
	// install_element (GE_NODE, &vty_port_vlan_translation_config_cmd);
	// install_element (GE_NODE, &no_vty_port_vlan_translation_config_cmd);
	//	install_element (GE_NODE, &vty_port_vlan_qinq_config_cmd);
	//	install_element (GE_NODE, &no_vty_port_vlan_qinq_config_cmd);
	install_element (GE_NODE, &vty_interface_mirror_cmd);
	install_element (GE_NODE, &no_vty_interface_mirror_cmd);

	/*---------------------qos map------------------*/
		install_element (GE_NODE, &vty_port_cos_map_queue_cmd);
        install_element (GE_MULTI_NODE, &vty_port_cos_map_queue_range_cmd);
		install_element (GE_NODE, &vty_port_cos_weight_cmd);
                install_element (GE_MULTI_NODE, &vty_port_cos_weight_range_cmd);	
	
		install_element (GE_NODE, &vty_port_cos_sched_mode_cmd);
        install_element (GE_MULTI_NODE, &vty_port_cos_sched_mode_range_cmd);
		install_element (GE_NODE, &vty_port_cos_show_map_queue_cmd);
        install_element (GE_MULTI_NODE, &vty_port_cos_show_map_queue_range_cmd);

#ifdef XGE_SUPPORT

        install_element (XGE_MULTI_NODE, &vty_port_cos_sched_mode_range_cmd);
        install_element (XGE_MULTI_NODE, &vty_port_cos_map_queue_range_cmd);
        install_element (XGE_MULTI_NODE, &vty_port_cos_weight_range_cmd);
#endif
		install_element (GE_NODE, &vty_port_cos_show_sched_mode_cmd);
        install_element (GE_MULTI_NODE, &vty_port_cos_show_sched_mode_range_cmd);

#if 0

	//autoneg sfp or 100M/1000M sfp or fiber
	install_element (GE_NODE, &brcm_node_ge_port_mode_set_cmd);
	install_element (GE_NODE, &show_brcm_node_ge_port_mode_cmd);
	install_element (GE_NODE, &brcm_node_ge_port_framemax_set_cmd);
	install_element (GE_NODE, &show_brcm_node_ge_port_framemax_cmd);
#endif
#ifdef XGE_SUPPORT

	install_element (GE_NODE, &vty_interface_xge_cmd);
	install_element (XGE_NODE, &vty_interface_xge_cmd);
	install_element (VLAN_NODE, &vty_interface_xge_cmd);    
	install_element (CONFIG_NODE, &vty_interface_xge_cmd);
	install_element (CONFIG_NODE, &vty_interface_xge_cmd_range);
	install_element (GPON_OLT_NODE, &vty_interface_xge_cmd);
	install_element (GPON_ONU_NODE, &vty_interface_xge_cmd);
        install_element (XGE_MULTI_NODE, &vty_interface_xge_cmd);

	install_element (XGE_NODE, &vty_port_statistic_clear_cmd);
    install_element (XGE_MULTI_NODE, &vty_port_statistic_clear_range_cmd);
	install_element (XGE_NODE, &show_vty_port_statistic_cmd);
    install_element (XGE_MULTI_NODE, &show_vty_port_statistic_range_cmd);
	install_element (XGE_NODE, &show_vty_port_state_cmd);
	install_element (XGE_MULTI_NODE, &show_vty_port_state_range_cmd);
	install_element (XGE_NODE, &show_vty_port_rate_limit_cmd);
	install_element (XGE_NODE, &show_vty_port_strom_ctrl_cmd);
	install_element (XGE_MULTI_NODE, &show_vty_port_strom_ctrl_range_cmd);
	install_element (XGE_NODE, &vty_port_strom_ctrl_reset_cmd);
    install_element (XGE_MULTI_NODE, &vty_port_strom_ctrl_reset_range_cmd);
	//install_element (XGE_NODE, &show_vty_port_vlan_config_cmd); //Move appl/switch/vty/swtich_vlan_vty.c

	install_element (XGE_NODE, &vty_port_enable_cmd);
    install_element (XGE_MULTI_NODE, &vty_port_enable_range_cmd);
	install_element (XGE_NODE, &vty_port_attr_conf_duplex_cmd);
	install_element (XGE_MULTI_NODE, &vty_port_attr_conf_duplex_range_cmd);
	install_element (XGE_NODE, &vty_port_attr_speed_cmd);
        install_element (XGE_MULTI_NODE, &vty_port_attr_speed_range_cmd);
	install_element (XGE_NODE, &vty_port_attr_flow_control_cmd);
	install_element (XGE_MULTI_NODE, &vty_port_attr_flow_control_range_cmd);
	install_element (XGE_NODE, &vty_port_attr_conf_auto_negotiation_cmd);//Add by sammy@2018/11/8
        install_element (XGE_MULTI_NODE, &vty_port_attr_conf_auto_negotiation_range_cmd);

	install_element (XGE_NODE, &vty_port_strom_ctrl_cmd);
    install_element (XGE_MULTI_NODE, &vty_port_strom_ctrl_range_cmd);
	install_element (XGE_NODE, &vty_port_rate_limit_xge_cmd);
    install_element (XGE_MULTI_NODE, &vty_port_rate_limit_range_cmd);
	install_element (XGE_NODE, &no_vty_port_rate_limit_cmd);
    install_element (XGE_MULTI_NODE, &no_vty_port_rate_limit_range_cmd);
	install_element (XGE_NODE, &vty_port_vlan_mode_cmd);
	install_element (XGE_NODE, &vty_port_vlan_list_config_cmd);
	install_element (XGE_MULTI_NODE, &vty_port_vlan_list_config_range_cmd);
//	install_element (XGE_NODE, &no_vty_port_vlan_list_config_cmd);
	install_element (XGE_NODE, &vty_port_default_vlan_config_cmd);
	install_element (XGE_MULTI_NODE, &vty_port_vlan_mode_range_cmd);
	install_element (XGE_NODE, &no_vty_port_default_vlan_config_cmd);
	// install_element (XGE_NODE, &vty_port_vlan_translation_config_cmd);
	// install_element (XGE_NODE, &no_vty_port_vlan_translation_config_cmd);
	//	install_element (XGE_NODE, &vty_port_vlan_qinq_config_cmd);
	//	install_element (XGE_NODE, &no_vty_port_vlan_qinq_config_cmd);
	install_element (XGE_NODE, &vty_interface_mirror_cmd);
	install_element (XGE_NODE, &no_vty_interface_mirror_cmd);
                                

	/*---------------------qos map------------------*/
		install_element (XGE_NODE, &vty_port_cos_map_queue_cmd);
		install_element (XGE_NODE, &vty_port_cos_weight_cmd);
		install_element (XGE_NODE, &vty_port_cos_sched_mode_cmd);
		install_element (XGE_NODE, &vty_port_cos_show_map_queue_cmd);
        install_element (XGE_MULTI_NODE, &vty_port_cos_show_map_queue_range_cmd);
		install_element (XGE_NODE, &vty_port_cos_show_sched_mode_cmd);
        install_element (XGE_MULTI_NODE, &vty_port_cos_show_sched_mode_range_cmd);

#if 0
	//autoneg sfp or 100M/1000M sfp or fiber
	install_element (XGE_NODE, &brcm_node_ge_port_mode_set_cmd);
	install_element (XGE_NODE, &show_brcm_node_ge_port_mode_cmd);
	install_element (XGE_NODE, &brcm_node_ge_port_framemax_set_cmd);
	install_element (XGE_NODE, &show_brcm_node_ge_port_framemax_cmd);
#endif
#endif

	install_element (GPON_OLT_NODE, &show_vty_port_statistic_cmd);
    install_element (GPON_MULTI_NODE, &show_vty_port_statistic_range_cmd);
	install_element (GPON_OLT_NODE, &show_vty_port_state_cmd);
	install_element (GPON_MULTI_NODE, &show_vty_port_state_range_cmd);
	install_element (GPON_OLT_NODE, &show_vty_port_strom_ctrl_cmd);
	install_element (GPON_MULTI_NODE, &show_vty_port_strom_ctrl_range_cmd);
	install_element (GPON_OLT_NODE, &vty_port_strom_ctrl_reset_cmd);
    install_element (GPON_MULTI_NODE, &vty_port_strom_ctrl_reset_range_cmd);
	install_element (GPON_OLT_NODE, &show_vty_port_rate_limit_cmd);

	install_element (GPON_OLT_NODE, &vty_port_statistic_clear_cmd);
    install_element (GPON_MULTI_NODE, &vty_port_statistic_clear_range_cmd);
	install_element (GPON_OLT_NODE, &vty_port_enable_cmd);
    install_element (GPON_MULTI_NODE, &vty_port_enable_range_cmd);
	install_element (GPON_OLT_NODE, &vty_port_default_vlan_config_cmd);
	install_element (GPON_OLT_NODE, &no_vty_port_default_vlan_config_cmd);

	install_element (GPON_OLT_NODE, &vty_port_strom_ctrl_cmd);
    install_element (GPON_MULTI_NODE, &vty_port_strom_ctrl_range_cmd);
	install_element (GPON_OLT_NODE, &vty_port_rate_limit_pon_cmd);
    install_element (GPON_MULTI_NODE, &vty_port_rate_limit_range_cmd);
    install_element (GE_MULTI_NODE, &vty_port_rate_limit_range_cmd);
	install_element (GPON_OLT_NODE, &no_vty_port_rate_limit_cmd);
    install_element (GPON_MULTI_NODE, &no_vty_port_rate_limit_range_cmd);

	install_element (GPON_OLT_NODE, &vty_port_vlan_mode_cmd);
	install_element (GPON_MULTI_NODE, &vty_port_vlan_mode_range_cmd);
	install_element (GPON_OLT_NODE, &vty_port_vlan_list_config_cmd);
	install_element (GPON_MULTI_NODE, &vty_port_vlan_list_config_range_cmd);

//	install_element (GPON_OLT_NODE, &no_vty_port_vlan_list_config_cmd);	
	// install_element (GPON_OLT_NODE, &vty_port_vlan_translation_config_cmd);
	// install_element (GPON_OLT_NODE, &no_vty_port_vlan_translation_config_cmd);

	//	install_element (GPON_OLT_NODE, &vty_port_vlan_qinq_config_cmd);
	//	install_element (GPON_OLT_NODE, &no_vty_port_vlan_qinq_config_cmd);

	install_element (GPON_OLT_NODE, &vty_interface_mirror_cmd);
	install_element (GPON_OLT_NODE, &no_vty_interface_mirror_cmd);
	//debug
	install_element (DEBUG_NODE, &vty_switch_debug_bcm_portstat_cmd);

	/*aggregation for pon port*/
	//	install_element (GPON_OLT_NODE, &vty_port_vlan_aggregation_config_cmd);
	//	install_element (GPON_OLT_NODE, &no_vty_port_vlan_aggregation_config_cmd);
	//	install_element (GE_NODE, &show_vty_port_vlan_config_cmd);
	//	install_element (CONFIG_NODE, &show_vty_specify_port_vlan_config_cmd);


	install_element (GPON_OLT_NODE, &vty_port_attr_conf_isolation_cmd);
	install_element (GE_NODE, &vty_port_attr_conf_isolation_cmd);
    install_element (GPON_MULTI_NODE, &vty_port_attr_conf_isolation_range_cmd);
    install_element (GE_MULTI_NODE, &vty_port_attr_conf_isolation_range_cmd);
    install_element (XGE_MULTI_NODE, &vty_port_attr_conf_isolation_range_cmd);
    install_element (GPON_MULTI_NODE, &vty_port_default_vlan_range_cmd);
     install_element (GE_MULTI_NODE, &vty_port_default_vlan_range_cmd);
	install_element  (GE_MULTI_NODE, &no_vty_port_default_vlan_range_cmd);
            install_element (GPON_MULTI_NODE, &no_vty_port_default_vlan_range_cmd);
#ifdef XGE_SUPPORT
	install_element (XGE_NODE, &vty_port_attr_conf_isolation_cmd);
	//install_element  (CONFIG_NODE, &vty_interface_xge_cmd);
	install_element (XGE_MULTI_NODE, &vty_port_default_vlan_range_cmd);
	install_element (XGE_MULTI_NODE, &vty_port_vlan_mode_cmd);
	install_element ( XGE_MULTI_NODE,  &no_vty_port_default_vlan_range_cmd);
#endif


#if 1
	/*---------------------qos map------------------*/
	//install_element (GPON_OLT_NODE,	&vty_port_cos_map_queue_cmd);
	install_element (GPON_OLT_NODE,	&vty_port_cos_weight_cmd);
	//install_element (GPON_OLT_NODE,	&vty_port_cos_sched_mode_cmd);
	//install_element (GPON_OLT_NODE,	&vty_port_cos_show_map_queue_cmd);
	//install_element (GPON_OLT_NODE,	&vty_port_cos_show_sched_mode_cmd);

	//install_element (GPON_OLT_NODE,	&cli_port_set_encryption_type_cmd);
	//install_element (GPON_OLT_NODE,	&cli_port_show_encryption_type_cmd);
#endif

	install_element (CONFIG_NODE, &vty_queue_schedule_mode_set_cmd);
	install_element (CONFIG_NODE, &vty_queue_schedule_dscp_set_cmd);
	install_element (CONFIG_NODE, &vty_queue_schedule_cos_map_set_cmd);
	install_element (CONFIG_NODE, &vty_queue_schedule_del_cmd);
	install_element (CONFIG_NODE, &vty_queue_schedule_cos_map_del_cmd);
	install_element (CONFIG_NODE, &vty_port_show_running_config_all_cmd);
	install_element (ENABLE_NODE, &vty_port_show_running_config_all_cmd);
	install_element (CONFIG_NODE, &show_vty_queue_schedule_dscp_mode_cmd);
	//install_element (CONFIG_NODE, &vty_queue_scheduler_show_running_config_all_cmd);
        install_element (CONFIG_NODE, &vty_queue_scheduler_show_running_config_dscp_cmd);

	
	install_element (CONFIG_NODE, &vty_show_queue_scheduler_cmd);
        install_element (CONFIG_NODE, &vty_show_queue_scheduler_cos_map_cmd);
        install_element (CONFIG_NODE, &vty_queue_scheduler_show_running_config_all_cmd);

	install_element (COMMON_NODE, &show_vty_port_stat_poll_cmd);
	install_element (COMMON_NODE, &show_vty_port_stat_poll_stop_cmd);
	//Added by Sriram@2023/4/25
	install_element (COMMON_NODE, &show_vty_port_state_all_cmd);
	install_element (COMMON_NODE, &show_vty_port_state_all_port_cmd);
	install_element (COMMON_NODE, &show_vty_port_statistic_cmd);
    install_element (COMMON_NODE, &show_vty_port_statistic_range_cmd);                
	install_element (COMMON_NODE, &show_vty_port_state_cmd);
	install_element (COMMON_NODE, &show_vty_port_rate_limit_cmd);
	install_element (COMMON_NODE, &show_vty_port_strom_ctrl_cmd);
	install_element (COMMON_NODE, &vty_port_strom_ctrl_reset_cmd);
	install_element (COMMON_NODE, &vty_port_show_running_config_all_cmd);

    install_element (GE_NODE, &vty_vlan_translate_cmd);
    install_element (GE_NODE, &vty_vlan_translate_uvlan_svlan_cmd);
    install_element (GE_NODE, &no_vty_vlan_translate_uvlan_svlan_cmd);
    install_element (GE_NODE, &vty_no_vlan_translate_cmd);
    install_element(GE_NODE, &port_tpid_set_cmd);
    install_element(GE_NODE, &show_port_tpid_cmd);
    install_element(GE_NODE, &show_vlan_translation_cmd);
}
