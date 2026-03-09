/*
 * FileName:         -sw_trunk.c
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
#include <shared/bsl.h>
#include <bcm/error.h>
#include <bcm/trunk.h>
#include <bcm_int/esw/port.h>
#include <bcm/stack.h>
#include <bcm/debug.h>

#include <switch.h>
#include <switch_err.h>
#include <sw_link_aggregation.h>

#include <sw_lacp.h>

trunk_config_t * g_gpb_trunk[MAX_TRUNK_GROUP] = {NULL};
trunk_config_t  back_g_gpb_trunk[MAX_TRUNK_GROUP] = {0};
LINK_AGGREGATION_MODE link_aggregation_mode = LINK_AGGREGATION_MODE_MANUAL;
#if defined (GPON_16_SUPPORT)
#define BCM_GE_PORT_START_INDEX 9
#else 
#define BCM_GE_PORT_START_INDEX 8
#endif
#define VALID_LAG_INDEX(idx)  ((idx) >= 0 && (idx) < LAG_TRUNK_MAX)
extern switch_mng g_switch_data;
bool ts_sw_trunk_group_exist(unsigned int index)
{
	if(NULL != g_gpb_trunk[index]){
		return TRUE;
	}
	return FALSE;
}

bool ts_sw_trunk_group_malloc(unsigned int index)
{
	if(NULL != g_gpb_trunk[index]){
		return TRUE;
	}

	g_gpb_trunk[index] = (trunk_config_t *)malloc(sizeof(trunk_config_t));
	if(NULL != g_gpb_trunk[index]){
		memset(g_gpb_trunk[index], 0, sizeof(trunk_config_t));
		return TRUE;
	}
	return FALSE;
}

void ts_sw_trunk_group_free(unsigned int index)
{
	if(NULL != g_gpb_trunk[index]){
		free(g_gpb_trunk[index]);
		g_gpb_trunk[index] =  NULL;
	}
}

void *ts_sw_trunk_group_get_pointer(unsigned int index)
{
	void *p = NULL;
	if(NULL != g_gpb_trunk[index]){
		p = g_gpb_trunk[index];
	}

	return p;
}


bool ts_sw_trunk_group_set_psc(unsigned int index,unsigned short psc)
{

	if(NULL == g_gpb_trunk[index]){
		return FALSE;
	}

	
	//g_gpb_trunk[index]->trunk_exist = TRUE;
	g_gpb_trunk[index]->psc = psc;
	g_gpb_trunk[index]->index = index+1;

    //Added by sammy@2019/9/30
    back_g_gpb_trunk[index].psc = psc;
    back_g_gpb_trunk[index].index = index+1;

	return TRUE;
}

 bool ts_sw_trunk_group_exists(unsigned int index)
{
	
	if(index < 0 || index > MAX_TRUNK_GROUP){
		return 0;
	}

	if (g_gpb_trunk[index] == NULL){
		return 0;
	}

	return 1;

}
 unsigned short ts_sw_trunk_group_get_psc(unsigned int index)
 {
	 return g_gpb_trunk[index]->psc;
 }
 
 unsigned short ts_sw_trunk_group_get_id(unsigned int index)
 {
	 return g_gpb_trunk[index]->index;
 }
 
oltport ts_sw_trunk_group_get_port(unsigned int index)
 {
	 return g_gpb_trunk[index]->pbmp;
 }
 
 void ts_sw_trunk_group_set_port(unsigned int index, oltport prt_no)
 {
	 g_gpb_trunk[index]->pbmp=prt_no;
 }

 #if 0
 bool ts_sw_trunk_group_port_status_get(unsigned int index, unsigned int bit)
 {
	 return g_gpb_trunk[index]->portStatus[bit];
 }
 
 void ts_sw_trunk_group_port_status_set(unsigned int index, unsigned int bit, unsigned char flag)
 {
	 g_gpb_trunk[index]->portStatus[bit] = flag;;
 }


 int ts_sw_get_psc_str(int psc, char *pscstr)
 {
	 if (NULL == pscstr)
		 return -1;
 
	 if (( psc > MAX_TRUNK_PSC_ID) || ( psc < MIN_TRUNK_PSC_ID))
		 return -1;
 
	 switch(psc) {
		 case 1:
			 strcpy(pscstr, "srcmac");
			 break;
		 case 2:
			 strcpy(pscstr, "destmac");
			 break;  
		 case 3:
			 strcpy(pscstr, "srcdestmac");
			 break;
		 case 4:
			 strcpy(pscstr, "srcip");
			 break;
		 case 5:
			 strcpy(pscstr, "destip");
			 break;
		 case 6:
			 strcpy(pscstr, "srcdestip");
			 break;
		 default:
			 break;
	 }
	 return 0;
 }

 int ts_sw_get_trunk_port(unsigned short *port, char *portStr)
 {
	 int i;
	 unsigned int last_ports_bits = -1;
	 char temp[20];
	 
	 if ((NULL == port) || (NULL == portStr))
		 return -1;
 
	 for (i = 0; i < MAX_PORT_EACH_TRUNK; i++) {
		 if(0 != port[i]) {
			 last_ports_bits = i;
		 }
	 }
 
	 if (i < 0)   /*there are no port exist in the trunk*/
		 return -1;
	 
	 for (i = 0; i < MAX_PORT_EACH_TRUNK; i++) {
		 if(0 != port[i]) {
			 if (i == last_ports_bits) { /*the last port is format as gex*/
			 	if(port[i] > 0 && port[i]< 3){
					sprintf(temp, "xe%d", port[i] - 1);
				}else{
					sprintf(temp, "ge%d", port[i] - 1);
				}
				 //sprintf(temp, "ge%d", port[i] - 1);
				 strcat(portStr, temp);
				 break;
			 }
			 else {
			 	if(port[i] > 0 && port[i]< 3){
					sprintf(temp, "xe%d,", port[i] - 1);
				}else{
					sprintf(temp, "ge%d,", port[i] - 1);
				}
				 //sprintf(temp, "ge%d,", port[i] - 1);	 
				 strcat(portStr, temp);
			 }
		 }
	 }
	 return 0;
 }
#endif

void update_lag_group(int index, int psc, bool oper)
{
    if (!VALID_LAG_INDEX(index))
        return;

    if (oper) {
        lacp_static_group[index].index = index + 1;
        lacp_static_group[index].psc   = psc;
    } else {
        memset(&lacp_static_group[index], 0, sizeof(lacp_static_group[index]));
    }
}

void update_lag_group_port(int index, oltport tpbmp, bool oper)
{
    if (!VALID_LAG_INDEX(index))
        return;

    int i,j;
    int port_idx, port_id = 0;
    int port_count = lacp_static_group[index].port_count;
    oltport prev_pbmp = lacp_static_group[index].pbmp;

    if (oper) {
        /* Add port to group */
        oltport_bit_or(lacp_static_group[index].pbmp, tpbmp);
        oltport_bit_xor(prev_pbmp, lacp_static_group[index].pbmp);

        ForeachGeId(port_idx) {
            if (check_geport(port_idx, prev_pbmp))
                lacp_static_group[index].port_list[port_count++] = port_idx;
        }

        ForeachXGeId(port_idx) {
            if (check_xgeport(port_idx, prev_pbmp))
                lacp_static_group[index].port_list[port_count++] = port_idx + SYS_SW_GE_PORT_MAX;
        }

    } else {
        /* Remove port from group */
        oltport_bit_remove(lacp_static_group[index].pbmp, tpbmp);
        oltport_bit_xor(prev_pbmp, lacp_static_group[index].pbmp);

        ForeachGeId(port_idx) {
            if (check_geport(port_idx, prev_pbmp))
                port_id = port_idx;
        }

        ForeachXGeId(port_idx) {
            if (check_xgeport(port_idx, prev_pbmp))
                port_id = SYS_SW_GE_PORT_MAX + port_idx;
        }

        for ( i = 0; i < port_count; ++i) {
            if (lacp_static_group[index].port_list[i] == port_id) {
                /* Shift remaining entries left */
                for ( j = i; j < port_count - 1; ++j)
                    lacp_static_group[index].port_list[j] = lacp_static_group[index].port_list[j + 1];
                port_count--;
                break;
            }
        }
    }

    lacp_static_group[index].port_count = port_count;
}

int sw_adaptor_link_aggregation_create(bcm_trunk_t tid, int psc)
{
    int index;

    index = tid-1;
    if(ts_sw_trunk_group_exist(index)){
        return SW_E_TRUNK_EXIST;
    }
	
    if(!ts_sw_trunk_group_malloc(index)){
        return SW_E_TRUNK_MALLOC;
    }
    
    if(!ts_sw_trunk_group_set_psc(index, psc)){
        return SW_E_TRUNK_PSC;
    }
    update_lag_group(index,psc,1);
    return RT_OK;
}

int sw_adaptor_link_aggregation_delete(bcm_trunk_t tid)
{
    int unit=0;
    int rv=0, id, count=0;
    int rc = RT_OK;
    unsigned char trunk_cmd_str[MAX_TRUNK_CMD_STR]={"\0"};
    unsigned char tmp_str[MAX_TRUNK_CMD_STR]={"\0"};
    trunk_config_t *p_trunk = NULL;
    int index, i;
    //oltport pbmp, old_pbmp;
    
    index = tid-1;
    if(!ts_sw_trunk_group_exist(index)){
        return SW_E_TRUNK_NULL;
    }
   
    update_lag_group(index,0 , 0) ;
    p_trunk = ts_sw_trunk_group_get_pointer(index);

    //Add by sammy@2018/10/18 for no port in the group
    if((0 == p_trunk->pbmp.pbmp[0]) && (0 == p_trunk->pbmp.pbmp[1])){
        ts_sw_trunk_group_free(index);
        return rv;
    }
    BitmapClearBit(&g_switch_data.rstp.enable_ports, (tid+LACP_TRUNK_MAX)-1);
    STP_IN_enable_port ((tid+6), FALSE);
    //trunk remove <Id=val> <Pbmp=val>
    memset(trunk_cmd_str, 0x00, sizeof(MAX_TRUNK_CMD_STR));
    memset(tmp_str, 0x00, sizeof(MAX_TRUNK_CMD_STR));
    sprintf(tmp_str, "trunk remove Id=%d Pbmp=", tid-1);
    strcat(trunk_cmd_str, tmp_str);
    ForeachGeId(id){
        if(check_geport(id, p_trunk->pbmp)){
            count++;
        }
    }
	ForeachXGeId(id){
        if(check_xgeport(id, p_trunk->pbmp)){
            count++;
        }
    }
    
    ForeachGeId(id){
        if(check_geport(id, p_trunk->pbmp)){
            memset(tmp_str, 0x00, sizeof(MAX_TRUNK_CMD_STR));
            count--;
            if(count>=1){
                sprintf(tmp_str, "ge%d,", (id-1)+SYS_PON_PORT_MAX);
            }else{
                sprintf(tmp_str, "ge%d", (id-1)+SYS_PON_PORT_MAX);
            }
            strcat(trunk_cmd_str, tmp_str);

	if(g_switch_data.rstp.rstp_enable_flag){// Reinitializing port to keep in sync
             STP_IN_force_reinit_port(id);


        }
    }
}
	ForeachXGeId(id){
        if(check_xgeport(id, p_trunk->pbmp)){
           memset(tmp_str, 0x00, sizeof(MAX_TRUNK_CMD_STR));
            count--;
            if(count>=1){
                //printf("id=%d\n", id);
                sprintf(tmp_str, "xe%d,", id-1);
            }else{
                //printf("id=%d\n", id);
                sprintf(tmp_str, "xe%d", id-1);
            }
            strcat(trunk_cmd_str, tmp_str);
	if(g_switch_data.rstp.rstp_enable_flag){// Reinitializing port to keep in sync
             STP_IN_force_reinit_port(id+SYS_SW_GE_PORT_MAX);


        }
        }
    }
    //printf("trunk_cmd_str=%s\n", trunk_cmd_str);
    if(link_aggregation_mode == LINK_AGGREGATION_MODE_MANUAL){
        rv = sh_process_command(unit, trunk_cmd_str);
        if(!rv){
            ts_sw_trunk_group_free(index);
            //Added by sammy@20190930
            memset(&back_g_gpb_trunk[index],0x00,sizeof(trunk_config_t));
        }
    }else{
        ts_sw_trunk_group_free(index);
        memset(&back_g_gpb_trunk[index],0x00,sizeof(trunk_config_t));
    }

    
    #if 0
    member_array = sal_alloc(sizeof(bcm_trunk_member_t) *
            BCM_TRUNK_MAX_PORTCNT, "member array");
    if (NULL == member_array) {
        return CMD_FAIL;
    }
    rv = bcm_trunk_get(unit, tid, &t_add_info, BCM_TRUNK_MAX_PORTCNT,
                member_array, &member_count);
 
    if (rv >= 0) {
            BCM_PBMP_CLEAR(pbmp);
            rv = bcm_stk_my_modid_get(unit, &modid);
        if (rv < 0) {
            sal_free(member_array);
            return CMD_FAIL;
        }
        for (i = 0; i < member_count; i++) {
            if (BCM_GPORT_IS_DEVPORT(member_array[i].gport)) {
                tm = modid;
                tp = BCM_GPORT_DEVPORT_PORT_GET(member_array[i].gport);
            } else if (BCM_GPORT_IS_MODPORT(member_array[i].gport)) {
                tm = BCM_GPORT_MODPORT_MODID_GET(member_array[i].gport);
                tp = BCM_GPORT_MODPORT_PORT_GET(member_array[i].gport);
            } else {
                sal_free(member_array);
                return CMD_FAIL;
            }
            if ((tm != modid) && 
                !soc_feature(unit, soc_feature_mod1))  {
                tp +=32;
            }
        BCM_PBMP_PORT_ADD(pbmp, tp);
        }
        BCM_PBMP_REMOVE(pbmp, arg_pbmp);
 
        j = 0;
        DPORT_BCM_PBMP_ITER(unit, pbmp, dport, i) {
            tm = (soc_feature(unit, soc_feature_mod1) && i > 31) ? modid + 1: modid;
            tp = i;
            rv = bcm_stk_modmap_map(unit, BCM_STK_MODMAP_GET, tm, tp, 
                    &tm, &tp); 
            if (r < 0) {
                sal_free(member_array);
                return CMD_FAIL;
            }
            bcm_trunk_member_t_init(&member_array[j]);
            if (BCM_GPORT_IS_SET(tp)) {
                member_array[j].gport = tp;
            } else {
                BCM_GPORT_MODPORT_SET(member_array[j].gport, tm, tp);
            }
            j += 1;
        }
 
        if (j) {
            rv = bcm_trunk_set(unit, tid, &t_add_info, j, member_array);
        } else {
            rv = bcm_trunk_destroy(unit, tid);
        }
    }
 
    sal_free(member_array);

    if(!rv){
        ts_sw_trunk_group_free(index);
    }
    #endif
    
    return rv;
}

int sw_adaptor_link_aggregation_delete_all(void)
{
    int tid;
    int rv = 0;
    
    for(tid=1;  tid<=MAX_TRUNK_GROUP; tid++)
    {
	if(ts_sw_trunk_group_exist(tid-1)){
            rv = sw_adaptor_link_aggregation_delete(tid);

            //Modefine by sammy@2018/10/18
	    if(rv){
                return rv;
	    }
        }
    }

    return rv;
}

int sw_adaptor_link_aggregation_port_add(bcm_trunk_t tid, oltport tpbmp)
{
    int unit=0;
    int rv=0, id, count=0;
    int count_ge=0, count_xge=0;
    unsigned char trunk_cmd_str[MAX_TRUNK_CMD_STR]={"\0"};
    unsigned char tmp_str[MAX_TRUNK_CMD_STR]={"\0"};
//    bcm_trunk_chip_info_t	ti;
//    bcm_module_t tm;
//    bcm_port_t   tp;
//    bcm_trunk_member_t *member_array = NULL;
//    int	i, j, dport;
//    bcm_module_t    modid;
    trunk_config_t *p_trunk = NULL;
    int index;
    unsigned int sw_port;
    oltport pbmp, old_pbmp;
    
    index = tid-1;
    if(!ts_sw_trunk_group_exist(index)){
        return SW_E_TRUNK_NULL;
    }
    //printf("tpbmp:0x%x, 0x%x\n", tpbmp.pbmp[0], tpbmp.pbmp[1]);
    p_trunk = ts_sw_trunk_group_get_pointer(index);
    old_pbmp = p_trunk->pbmp;
    oltport_bit_or(p_trunk->pbmp, tpbmp);

    pbmp = p_trunk->pbmp;

    //trunk add <Id=val> <Rtag=val> <Pbmp=val>
    memset(trunk_cmd_str, 0x00, sizeof(MAX_TRUNK_CMD_STR));
    memset(tmp_str, 0x00, sizeof(MAX_TRUNK_CMD_STR));
    sprintf(tmp_str, "trunk add Id=%d Rtag=%d Pbmp=", tid-1, p_trunk->psc);
    strcat(trunk_cmd_str, tmp_str);
    ForeachGeId(id){
        if(check_geport(id, p_trunk->pbmp)){
            count_ge++;
        }
    }
    ForeachXGeId(id){
        if(check_xgeport(id, p_trunk->pbmp)){
            count_xge++;
        }
    }

    if( count_ge != 0 && count_xge != 0 )
    {
        ts_sw_trunk_group_free(index);
        return SW_E_TRUNK_NULL;
    }
    else if( count_ge != 0 )
    {
        count = count_ge;
    ForeachGeId(id){
        if(check_geport(id, p_trunk->pbmp)){
            memset(tmp_str, 0x00, sizeof(MAX_TRUNK_CMD_STR));
            count--;
	    if(count>=1){
                #if defined(GPON_16_SUPPORT)
                        sprintf(tmp_str, "ge%d,", (id+BCM_GE_PORT_START_INDEX));   //10 is the starting value of the GEports(10-13) in BCM for 16port
                        print_debug("id value %d, port string %s, phy_port conversion number %d \n",id,tmp_str,(id+9));
                #else
                        sprintf(tmp_str, "ge%d,", (id-1)+BCM_GE_PORT_START_INDEX); //8 is the starting value of GEports(8-11) in BCM for 8port and 4port
                        print_debug("id value %d, port string %s, phy_port conversion number %d \n",id,tmp_str,(id-1)+8);
                #endif
            }else{
                #if defined(GPON_16_SUPPORT)
                        sprintf(tmp_str, "ge%d", (id+BCM_GE_PORT_START_INDEX));
                        print_debug("id value %d, port string %s, phy_port conversion number %d \n",id,tmp_str,(id+9));
                #else
                        sprintf(tmp_str, "ge%d", (id-1)+BCM_GE_PORT_START_INDEX);
                        print_debug("id value %d, port string %s, phy_port conversion number %d \n",id,tmp_str,(id-1)+8);
                #endif
            }
            strcat(trunk_cmd_str, tmp_str);
	 
	    SW_PORT_STP_STATE_t trunk_state = lacp_static_group[tid - 1].stp_state;
	    if (trunk_state > STP_STATE_DISABLED && trunk_state <= STP_STATE_FORWARDING) {
		    sw_port = geif_panel_to_sw(id);
		    rv=bcm_port_stp_set(0, sw_port, trunk_state);
		    if(rv != BCM_E_NONE){
			    print_err("Port state set failed %d \n",rv);
		    }
	    }
        }
    }
    }
    else if( count_xge != 0 )
    {
        count = count_xge;
    ForeachXGeId(id){
        if(check_xgeport(id, p_trunk->pbmp)){
            memset(tmp_str, 0x00, sizeof(MAX_TRUNK_CMD_STR));
            count--;
            if(count>=1){
                //printf("id=%d\n", id);
                sprintf(tmp_str, "xe%d,", id-1);
            }else{
                //printf("id=%d\n", id);
                sprintf(tmp_str, "xe%d", id-1);
            }
            strcat(trunk_cmd_str, tmp_str);
	    SW_PORT_STP_STATE_t trunk_state = lacp_static_group[tid - 1].stp_state;
	    if (trunk_state > STP_STATE_DISABLED && trunk_state <= STP_STATE_FORWARDING) {
		    sw_port = geif_panel_to_sw(id+SYS_SW_GE_PORT_MAX);
		    rv=bcm_port_stp_set(0, sw_port, trunk_state);
		    if(rv != BCM_E_NONE){
			    print_err("Port state set failed %d \n",rv);
		    }
	    }
        }
    }
    }
    
    print_debug("trunk_cmd_str=%s\n", trunk_cmd_str);
    if(link_aggregation_mode == LINK_AGGREGATION_MODE_MANUAL){
        rv = sh_process_command(unit, trunk_cmd_str);
        if(rv){
            ts_sw_trunk_group_free(index);
        }
    }
    //Added by sammy@20190930
    oltport_bit_or(back_g_gpb_trunk[index].pbmp, tpbmp);

    update_lag_group_port(index, pbmp, 1);   


if(!STP_OUT_get_port_link_status(tid+LACP_TRUNK_MAX)){ 
 BitmapSetBit(&g_switch_data.rstp.enable_ports, (tid+LACP_TRUNK_MAX)-1);
 STP_IN_force_reinit_port(tid+LACP_TRUNK_MAX);
 }


#if 0
    rv = bcm_stk_my_modid_get(unit, &modid);
    if ((rv < 0) && (rv != BCM_E_UNAVAIL)) {
        return r;
    }
    
    member_array = sal_alloc(sizeof(bcm_trunk_member_t) *
            BCM_TRUNK_MAX_PORTCNT, "member array");
    if (NULL == member_array) {
        cli_out("%s: ERROR: %s\r\n", ARG_CMD(a), bcm_errmsg(BCM_E_MEMORY));
        return CMD_FAIL;
    }
    j = 0;
    
    /* coverity[overrun-local] */
    DPORT_BCM_PBMP_ITER(unit, pbmp, dport, i) {
        tm = (soc_feature(unit, soc_feature_mod1) && i > 31) ? modid + 1 : modid;
        tp = i;
        rv = bcm_stk_modmap_map(unit, BCM_STK_MODMAP_GET, tm, tp,
                &tm, &tp);
        if (rv < 0) {
            sal_free(member_array);
            return CMD_FAIL;
        }
        if (j >= BCM_TRUNK_MAX_PORTCNT) {
            sal_free(member_array);
            return CMD_FAIL;
        }
        bcm_trunk_member_t_init(&member_array[j]);
        if (BCM_GPORT_IS_SET(tp)) {
            member_array[j].gport = tp;
        } else {
            BCM_GPORT_MODPORT_SET(member_array[j].gport, tm, tp);
        }
        j += 1;
    };
    
    bcm_trunk_info_t_init(&t_add_info);
    t_add_info.dlf_index = BCM_TRUNK_UNSPEC_INDEX;
    t_add_info.mc_index = BCM_TRUNK_UNSPEC_INDEX;
    t_add_info.ipmc_index = BCM_TRUNK_UNSPEC_INDEX;
    //t_add_info.psc = psc;
    t_add_info.psc = p_trunk->psc;

    bcm_trunk_create(unit, BCM_TRUNK_FLAG_WITH_ID, &tid);
    rv = bcm_trunk_set(unit, tid, &t_add_info, j, member_array);

    if (rv < 0) {
        bcm_trunk_destroy(unit, tid);
        p_trunk->pbmp = old_pbmp;        
    }
    sal_free(member_array);
#endif
    
    return rv;
}


int sw_adaptor_link_aggregation_modify(bcm_trunk_t tid, int psc)
{
    int unit=0;
    int rv=0, id, count=0;
    unsigned char trunk_cmd_str[MAX_TRUNK_CMD_STR]={"\0"};
    unsigned char tmp_str[MAX_TRUNK_CMD_STR]={"\0"};
    trunk_config_t *p_trunk = NULL;
    int index;
    oltport pbmp;
    
    index = tid-1;
    if(!ts_sw_trunk_group_exist(index)){
        return SW_E_TRUNK_NULL;
    }

    p_trunk = ts_sw_trunk_group_get_pointer(index);
    //old_pbmp = p_trunk->pbmp;

    pbmp = p_trunk->pbmp;
	if(0==pbmp.pbmp[0] && 0==pbmp.pbmp[1]){
		p_trunk->psc = psc;
        //Added by sammy@20190930
        back_g_gpb_trunk[index].psc = psc;
	}else{
        if(link_aggregation_mode == LINK_AGGREGATION_MODE_MANUAL){
    		rv = bcm_trunk_psc_set(unit, tid, psc);
    	    if(!rv){
    	        p_trunk->psc = psc;
                //Added by sammy@20190930
                back_g_gpb_trunk[index].psc = psc;
    	    }
        }else{
	        p_trunk->psc = psc;
            back_g_gpb_trunk[index].psc = psc;
        }
	}
    return rv;
}


int sw_adaptor_link_aggregation_port_remove(bcm_trunk_t tid, oltport tpbmp)
{
    int unit=0;
    int rv=0, id, count=0;
    int rc = RT_OK;
    unsigned char trunk_cmd_str[MAX_TRUNK_CMD_STR]={"\0"};
    unsigned char tmp_str[MAX_TRUNK_CMD_STR]={"\0"};
//    bcm_trunk_chip_info_t	ti;
//    bcm_module_t tm;
//    bcm_port_t   tp;
//    bcm_trunk_member_t *member_array = NULL;
//    int	i, j, dport;
    trunk_config_t *p_trunk = NULL;
    int index;
    oltport pbmp, old_pbmp;
    
    index = tid-1;
    if(!ts_sw_trunk_group_exist(index)){
        return SW_E_TRUNK_NULL;
    }

    p_trunk = ts_sw_trunk_group_get_pointer(index);
    old_pbmp = p_trunk->pbmp;
    
    //printf("old p_trunk->pbmp=0x%x\n",old_pbmp.pbmp[0]);
    //printf("tpbmp.pbmp=0x%x\n",tpbmp.pbmp[0]);
    oltport_bit_remove(p_trunk->pbmp, tpbmp);
    
    //Modefien by sammy@2018/10/17
    //pbmp = p_trunk->pbmp;
    pbmp.pbmp[0] = old_pbmp.pbmp[0] & tpbmp.pbmp[0];
    //printf("new p_trunk->pbmp=0x%x\n",pbmp.pbmp[0]);

    update_lag_group_port(index, pbmp, 0);

    memset(trunk_cmd_str, 0x00, sizeof(MAX_TRUNK_CMD_STR));
    memset(tmp_str, 0x00, sizeof(MAX_TRUNK_CMD_STR));
    
    //Modefien by sammy@2018/10/17
    //sprintf(tmp_str, "trunk add Id=%d Ratg=%d Pbmp=", tid, p_trunk->psc);
    sprintf(tmp_str, "trunk remove Id=%d Pbmp=", tid-1);
    
    strcat(trunk_cmd_str, tmp_str);

    ForeachGeId(id){
        //Modefien by sammy@2018/10/17
        //if(check_geport(id, p_trunk->pbmp)){
        if(check_geport(id, pbmp)){
            count++;
        }
    }
    ForeachXGeId(id){
        //Modefien by sammy@2018/10/17
        //if(check_xgeport(id, p_trunk->pbmp)){
        if(check_xgeport(id, pbmp)){
            count++;
        }
    }
    //printf("count=%d\n", count);
    ForeachGeId(id){
        //Modefien by sammy@2018/10/17
        //if(check_geport(id, p_trunk->pbmp)){
        if(check_geport(id, pbmp)){  
            memset(tmp_str, 0x00, sizeof(MAX_TRUNK_CMD_STR));
            count--;
	    if(count>=1){
                #if defined(GPON_16_SUPPORT)
                        sprintf(tmp_str, "ge%d,", (id+BCM_GE_PORT_START_INDEX));   //10 is the starting value of the GEports(10-13) in BCM for 16port
                        print_debug("id value %d, port string %s, phy_port conversion number %d \n",id,tmp_str,(id+9));
                #else
                        sprintf(tmp_str, "ge%d,", (id-1)+BCM_GE_PORT_START_INDEX); //8 is the starting value of GEports(8-11) in BCM for 8port and 4port
                        print_debug("id value %d, port string %s, phy_port conversion number %d \n",id,tmp_str,(id-1)+8);
                #endif
            }else{
                #if defined(GPON_16_SUPPORT)
                        sprintf(tmp_str, "ge%d", (id+BCM_GE_PORT_START_INDEX));
                        print_debug("id value %d, port string %s, phy_port conversion number %d \n",id,tmp_str,(id+9));
                #else
                        sprintf(tmp_str, "ge%d", (id-1)+BCM_GE_PORT_START_INDEX);
                        print_debug("id value %d, port string %s, phy_port conversion number %d \n",id,tmp_str,(id-1)+8);
                #endif
            }
            strcat(trunk_cmd_str, tmp_str);

	    if(g_switch_data.rstp.rstp_enable_flag){// Reinitializing ports to reset the port flags and keep in sync
             STP_IN_force_reinit_port(id);
	    }
        }
    }
    ForeachXGeId(id){
        //Modefien by sammy@2018/10/17
        //if(check_xgeport(id, p_trunk->pbmp)){
        if(check_xgeport(id, pbmp)){
            memset(tmp_str, 0x00, sizeof(MAX_TRUNK_CMD_STR));
            count--;
            if(count>=1){
                sprintf(tmp_str, "xe%d,", id-1);
            }else{
                sprintf(tmp_str, "xe%d", id-1);
            }
            strcat(trunk_cmd_str, tmp_str);

	    if(g_switch_data.rstp.rstp_enable_flag){
             STP_IN_force_reinit_port(id+SYS_SW_GE_PORT_MAX);
	    }
        }
    }
    if(link_aggregation_mode == LINK_AGGREGATION_MODE_MANUAL){
        rv = sh_process_command(unit, trunk_cmd_str);
        //printf("trunk_cmd_str=%s\n", trunk_cmd_str);
        if(rv){
            return rv; 
        }
    }
    //Added by sammy@20190930
    oltport_bit_remove(back_g_gpb_trunk[index].pbmp, tpbmp);
    
#if 0
    member_array = sal_alloc(sizeof(bcm_trunk_member_t) *
            BCM_TRUNK_MAX_PORTCNT, "member array");
    if (NULL == member_array) {
        cli_out("%s: ERROR: %s\r\n", ARG_CMD(a), bcm_errmsg(BCM_E_MEMORY));
        return CMD_FAIL;
    }
	rv = bcm_trunk_get(unit, tid, &t_add_info, BCM_TRUNK_MAX_PORTCNT,
                member_array, &member_count);

	if (rv >= 0) {
            BCM_PBMP_CLEAR(pbmp);
            rv = bcm_stk_my_modid_get(unit, &modid);
        if (rv < 0) {
            sal_free(member_array);
            return CMD_FAIL;
        }
        for (i = 0; i < member_count; i++) {
            if (BCM_GPORT_IS_DEVPORT(member_array[i].gport)) {
                tm = modid;
                tp = BCM_GPORT_DEVPORT_PORT_GET(member_array[i].gport);
            } else if (BCM_GPORT_IS_MODPORT(member_array[i].gport)) {
                tm = BCM_GPORT_MODPORT_MODID_GET(member_array[i].gport);
                tp = BCM_GPORT_MODPORT_PORT_GET(member_array[i].gport);
            } else {
                sal_free(member_array);
                return CMD_FAIL;
            }
            if ((tm != modid) && 
                !soc_feature(unit, soc_feature_mod1))  {
                tp +=32;
            }
        BCM_PBMP_PORT_ADD(pbmp, tp);
        }
	    BCM_PBMP_REMOVE(pbmp, arg_pbmp);

	    j = 0;
        DPORT_BCM_PBMP_ITER(unit, pbmp, dport, i) {
            tm = (soc_feature(unit, soc_feature_mod1) && i > 31) ? modid + 1: modid;
            tp = i;
            rv = bcm_stk_modmap_map(unit, BCM_STK_MODMAP_GET, tm, tp, 
                    &tm, &tp); 
            if (r < 0) {
                sal_free(member_array);
                return CMD_FAIL;
            }
            bcm_trunk_member_t_init(&member_array[j]);
            if (BCM_GPORT_IS_SET(tp)) {
                member_array[j].gport = tp;
            } else {
                BCM_GPORT_MODPORT_SET(member_array[j].gport, tm, tp);
            }
            j += 1;
        }

	    if (j) {
            rv = bcm_trunk_set(unit, tid, &t_add_info, j, member_array);
	    } else {
    		rv = bcm_trunk_destroy(unit, tid);
        }
    }

    sal_free(member_array);
#endif

    return rv;
}


ipc_t sw_link_aggregation_cmd(int resp_mod, int cmd, char *data, int len)
{
    link_aggregation_msg *msg = NULL;
	trunk_config_t *vt = NULL;
    ipc_t rc = IPC_OK;
    int shmid = 0;
    
    msg = (link_aggregation_msg *)data;
    //check data length
    if(len != sizeof(link_aggregation_msg)){
        print_err("%s %d, unknown length, %d\r\n", __func__, __LINE__, len);
        return IPC_ERR_LEN;
    }

    //printf("msg->action:%d\n", msg->action);
    
    switch(msg->action){
        case CMD_SWITCH_LINK_AGGREGATION_GROUP_CREATE:
            return sw_adaptor_link_aggregation_create(msg->trunk_id, msg->trunk_rtag);
        case CMD_SWITCH_LINK_AGGREGATION_GROUP_MODIFY:
            return sw_adaptor_link_aggregation_modify(msg->trunk_id, msg->trunk_rtag);
        case CMD_SWITCH_LINK_AGGREGATION_GROUP_DELETE:
            return sw_adaptor_link_aggregation_delete(msg->trunk_id);
        case CMD_SWITCH_LINK_AGGREGATION_GROUP_DELETE_ALL:
            return sw_adaptor_link_aggregation_delete_all();
        case CMD_SWITCH_LINK_AGGREGATION_PORT_ADD:
            return sw_adaptor_link_aggregation_port_add(msg->trunk_id, msg->trunk_pbmp);
        case CMD_SWITCH_LINK_AGGREGATION_PORT_REMOVE:
            return sw_adaptor_link_aggregation_port_remove(msg->trunk_id, msg->trunk_pbmp);
        //case CMD_SWITCH_LINK_AGGREGATION_PORT_SHOW:
        case CMD_SWITCH_SNMP_TRUNK_PORT_SET:
		case CMD_SWITCH_LINK_AGGREGATION_GROUP_GET:			
	        if(ts_sw_trunk_group_exists(msg->trunk_id-1)){
                msg->trunk_exist = TRUE;
                msg->trunk_rtag = ts_sw_trunk_group_get_psc(msg->trunk_id-1);
                msg->trunk_pbmp = ts_sw_trunk_group_get_port(msg->trunk_id-1);  
				//printf("trunk_id[%d] existed,trunk_rtag=%d,trunk_pbmp=%d\n",msg->trunk_id,msg->trunk_rtag,msg->trunk_pbmp.pbmp[0]);
            }else{
                msg->trunk_exist = FALSE;
                msg->trunk_rtag = 0;
            }
			
	        ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(link_aggregation_msg), &rc);
	        rc = RT_HAS_SEND_ACK;
	        break;
		case CMD_SWITCH_LINK_AGGREGATION_GROUP_SHARE_SHOW:
			PRINT_LOG(PRINT_VAL, "len=%d len=%d", sizeof(link_aggregation_msg), MAX_TRUNK_GROUP*sizeof(trunk_config_t));
			vt = (trunk_config_t *)get_share_memory(&shmid, (key_t)KEY_GET_LINK_AGGREGATION_ALL, MAX_TRUNK_GROUP*sizeof(trunk_config_t));
			memcpy(vt, g_gpb_trunk, MAX_TRUNK_GROUP*sizeof(trunk_config_t));
			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(link_aggregation_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			share_memory_remove(vt);
			break;
        //Added by sammy@20190917
        case CMD_SWITCH_LACP_CFG:
            rc = sw_lacp_cmd(resp_mod, cmd, data, len);
            break;
        default:
            print_warn("%s %d, unknown command, %d\r\n", __func__, __LINE__, msg->action);
            break;
    }
    
    return rc;
}



