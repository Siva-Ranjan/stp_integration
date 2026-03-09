#include <app_types.h>
#include <port_parse.h>
#include <semaphore.h>
#include <mqueue.h>

#include <igmp_conf.h>
#include <igmp_prt.h>
#include <igmp_ip.h>
#include <err.h>
//Add by sammy@2018/7/28 for print_err and print _debug
#include <log.h>

extern igmp_rep_t*
ts_igmp_group_rep_add(
    igmp_group_t *gp,
    struct in_addr srcaddr,
    unsigned int igmp_from,
    unsigned short igmp_vlan);
extern igmp_group_t*
zon_igmp_interface_group_add(
    igmp_router_t* router,
    igmp_interface_t *ifp,
    struct in_addr groupaddr,
    unsigned int igmp_from,
    unsigned char *igmp_first);
extern igmp_group_t*
igmp_interface_group_add(
    igmp_router_t* router,
    igmp_interface_t *ifp,
    struct in_addr groupaddr,
    unsigned int igmp_from);


int igmp_snooping_send_packet(unsigned char *igmp_data
                , unsigned int igmp_length
                , unsigned int igmp_from
                , unsigned long igmp_group_addr)
{
    signed char onu_mode;
    unsigned short pon_id, llid; 
    igmp_vlan_data *data;
    unsigned short *vlan_id;
    int rv;
    
    /* 表示igmp数据从onu来，要发往uplink */
    if(IGMP_FROM_DOWN==(igmp_from>>24)&0xff){
        /* 如果ONU配置的是snooping模式，则这个VLAN就不需要更改
        ，如果ONU配置的是ctc模式 ，由于这个VLAN ID是port num，要更改这个vlan id */
        pon_id = (igmp_from>>16)&0xff;
        llid   = (igmp_from>>8)&0xff;
        onu_mode = ts_onu_igmp_mode_config_get(pon_id, llid);
        if(onu_mode<0){
            return -1;
        }
 
        if(ONU_IGMP_MODE_CTC == onu_mode)
        {
            /* 这儿需要通过igmp group addr，查找到是哪个VLAN ID */
            data = (igmp_vlan_data *)igmp_data;
            rv = ts_onu_igmp_vlan_id_config_get(pon_id, llid, igmp_group_addr,vlan_id);
            if(rv<0){
                return -1;
            }
            //data->igmp_vlan_header.vlan_id = (unsigned short)htons(vlan_id);

            
        }
    }
}

void igmp_snooping_receive_membership_query(igmp_interface_t *ifp,
                  struct in_addr gp,
                  struct in_addr *sources,
                  u_long src_query,
                  int numsrc,
                  int srsp, 
                  unsigned int igmp_from,
                  unsigned int igmp_len,
                  unsigned int igmp_v)
{
    igmp_group_t *gr = NULL;
    igmp_src_t *src = NULL;
    int i;
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("gp=0x%x, src_query=0x%x, srsp=%d\n", gp.s_addr, src_query, srsp);
    #endif

    /* igmp_snooping_send_packet */
    igmp_sw_snooping_send_packet(ifp->igmpi_buf, igmp_len, ifp->igmpi_socket, igmp_from);
    
    if ( srsp == FALSE ){ /* Supress Router-Side Processing flag not set*/
        gr=igmp_interface_group_lookup(ifp,gp);
        /* 只有这个igmp group address存在的情况下才进行查询 */
        if (gr != NULL){
            #ifdef IGMP_MLD_DEBUG
            print_debug("numsrc=%d",numsrc);
            #endif
            /*Change by sammy@2018/9/6 
            // 这里处理V1/V2的查询 
            if (numsrc == 0){
                //group specific query
                // group timer is lowered to LMQI
								gr->igmpg_timer = IGMP_GMI;
                gr->igmpg_mode = IGMP_MODE_SNOOPING;
                gr->igmpg_query_version = igmp_v;
            }else{ // 这里处理V3的查询 
                gr->igmpg_query_version = igmp_v;
                gr->igmpg_mode = IGMP_MODE_SNOOPING;
                //group and source specific query
                for (i=0;i < numsrc; i++){
                    //Modefine by sammy@2018/8/1
                    //src=igmp_group_src_lookup(gr,sources[i]);
                    src=igmp_group_src_lookup(gr,*sources);
                    if (src != NULL)
                        src->igmps_timer= IGMP_TIMER_SCALE;
                    sources = sources + 4;
                }
            }
            */

						gr->igmpg_timer = IGMP_GMI;
            gr->igmpg_mode = IGMP_MODE_SNOOPING;
            gr->igmpg_query_version = igmp_v;
            
        }
    }
}

void igmp_snooping_receive_membership_query_v3(igmp_interface_t *ifp,
            struct in_addr gp,
            struct in_addr *sources,
            u_long src_query,
            int numsrc,
            int srsp, 
            unsigned int igmp_from,
            unsigned int igmp_len,
            unsigned int igmp_v)
{
    igmp_group_t *gr = NULL;
    igmp_src_t *src = NULL;
    int i;

    #ifdef IGMP_MLD_DEBUG
    print_debug("gp=0x%x, src_query=0x%x, srsp=%d\n", gp.s_addr, src_query, srsp);
    #endif

    /* igmp_snooping_send_packet */
    igmp_sw_snooping_send_packet(ifp->igmpi_buf, igmp_len, ifp->igmpi_socket, igmp_from);

    if ( srsp == FALSE ){ /* Supress Router-Side Processing flag not set*/
        gr=igmp_interface_group_lookup(ifp,gp);
        /* 只有这个igmp group address存在的情况下才进行查询 */
        if (gr != NULL){
            #ifdef IGMP_MLD_DEBUG
            zon_igmp_debug(LOG_DEBUG, "%s %d\n", __func__, __LINE__);
            #endif
            /* 这里处理V1/V2的查询 */
            if (numsrc == 0){
                /*group specific query*/
                /* group timer is lowered to LMQI*/
								gr->igmpg_timer = IGMP_GMI;
                gr->igmpg_mode = IGMP_MODE_SNOOPING;
                gr->igmpg_query_version = igmp_v;
            }else{ /* 这里处理V3的查询 */
                gr->igmpg_query_version = igmp_v;
                gr->igmpg_mode = IGMP_MODE_SNOOPING;
                /*group and source specific query*/
                for (i=0;i < numsrc; i++){
                    //Modefine by sammy@2018/8/1
                    //src=igmp_group_src_lookup(gr,sources[i]);
                    src=igmp_group_src_lookup(gr,*sources);
                    if (src != NULL)
                      src->igmps_timer= IGMP_TIMER_SCALE;
                    sources = sources + 4;
                }
            }
        }
    }
}

                  

void igmp_snooping_interface_membership_report_v12(
    igmp_router_t* router,    
    igmp_interface_t* ifp,
    struct in_addr src,
    igmpr_t* report,
    int len,
    unsigned int igmp_from,
    unsigned int igmp_len)
{
    igmp_group_t* gp = NULL;
    igmp_rep_t *rep = NULL;
    unsigned int igmp_first = FALSE;
    unsigned char onu_auth_mode;
    int rv;
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("src=0x%x, igmpr_type=0x%x, len=%d\n", src.s_addr, report->igmpr_type, len);
    print_debug("report->igmpr_group=0x%x\n", report->igmpr_group.s_addr);
    #endif
    
    if (! IN_MULTICAST(ntohl(report->igmpr_group.s_addr))){    
        print_warn("Error : The address is not a multicast address!\n");
        return;
    }

    /* Find the group, and if not present, add it */
    if (NULL == (gp = ts_igmp_interface_group_add(router, ifp
        , report->igmpr_group 
        , igmp_from
        , (unsigned char *)&igmp_first))){
        print_err("Error : The IGMP interface group add fail!\n");
        return;
    }
    gp->igmpg_mode = IGMP_MODE_SNOOPING;
    gp->igmpg_version = IGMP_VERSION_2;

    //notes by king zhu, src表示是哪个主机报告的
    rep=ts_igmp_group_rep_add((igmp_group_t *)gp
                , (struct in_addr)src
                , (unsigned int)igmp_from
                , (unsigned short)ifp->igmpi_socket);
    #ifdef IGMP_MLD_DEBUG
    print_debug("");
    #endif
    //usleep(1000);    

    /* Consider this to be a v3 is_ex{} report */
    igmp_group_handle_isex(router,ifp, gp, 0, NULL);
    
    /* snooping, 把数据发送到网络侧 */
    //Modefine by sammy@2018/7/20
    //igmp_snooping_send_packet(ifp->igmpi_buf, igmp_len, ifp->igmpi_socket, ifp->igmpi_from);
    igmp_sw_snooping_send_packet(ifp->igmpi_buf, igmp_len, ifp->igmpi_socket, ifp->igmpi_from);
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("");
    #endif
    
    return;
}

    
//Add by sammy@2018/9/6    
void
igmp_snooping_report_v3_join_group(
                    igmp_router_t* router,
                    igmp_interface_t* ifp,
                    struct in_addr src,/* addresse membre */
                    struct in_addr  igmp_group,
                    unsigned int igmp_from)
{
    igmp_group_t* gp = NULL;
    igmp_rep_t *rep = NULL;
    unsigned int igmp_first = FALSE;
    int rv = 0;

    #ifdef IGMP_MLD_DEBUG
    print_debug("src=0x%x\n", src.s_addr);
    print_debug("igmp_group=0x%x\n", igmp_group.s_addr);
    #endif
    
    /* 若不是组播地址，丢弃返回 */
    if (! IN_MULTICAST(ntohl(igmp_group.s_addr))){    
        print_err("Error : The address is not a multicast address!\n");
        return;
    }

    /* Find the group, and if not present, add it */
    if (NULL == (gp = ts_igmp_interface_group_add(router, ifp
        , igmp_group
        , igmp_from
        , (unsigned char *)&igmp_first))){
        print_err("Error : The IGMP interface group add fail!\n");
        return;
    }
    gp->igmpg_mode = IGMP_MODE_SNOOPING;
    gp->igmpg_version = IGMP_VERSION_3;

    //哪个主机报告的
    rep=ts_igmp_group_rep_add((igmp_group_t *)gp
                , (struct in_addr)src
                , (unsigned int)igmp_from
                , (unsigned short)ifp->igmpi_socket);
   
    igmp_group_handle_isex(router,ifp, gp, 0, NULL);

}

//Add by sammy@2018/9/6  
void
igmp_snooping_report_v3_leave_group(
                    igmp_router_t* router,
                    igmp_interface_t* ifp,
                    struct in_addr src,/* addresse membre */
                    struct in_addr  igmp_group,
                    unsigned int igmp_from)
{
    
    igmp_group_t* gp = NULL;
    igmp_rep_t *rep  = NULL;

    #ifdef IGMP_MLD_DEBUG
    print_debug("src=0x%x\n", src.s_addr);
    print_debug("igmp_group=0x%x, igmp_from=0x%x\n", igmp_group.s_addr, igmp_from);
    #endif

    if (! IN_MULTICAST(ntohl(igmp_group.s_addr))){
        print_err("Error : The address is not a multicast address!\n");
        return;
    }

    /* 查找这个组播组在这个VLAN ID中，如果不存在，不处理这个消息报 */
    gp = igmp_interface_group_lookup(ifp, igmp_group);
    if(NULL == gp) 
            return;
    
    //src表示是哪个主机报告的
    ts_igmp_group_snooping_rep_del_v2(gp,src, igmp_from, ifp->igmpi_socket);

    /* Consider this to be a v3 is_in{} report */
    igmp_group_handle_isin(router,ifp, gp, 0, NULL);


}


void
igmp_snooping_interface_membership_report_v3(
                    igmp_router_t* router,
                    igmp_interface_t* ifp,
                    struct in_addr src,/* addresse membre */
                    igmp_report_t* report,
                    int len,
                    unsigned int igmp_from,
                    unsigned int igmp_len)
{
    igmp_group_t* gp = NULL;
    igmp_rep_t *rep = NULL;
    u_short numsrc;
    u_short numgrps;
    u_char type;
    int i;
    unsigned short vlan_id;
    unsigned long igmp_upstream;

    //Add by sammy@2018/7/31
    struct in_addr  igmpv3_group, *igmpg_src = NULL;
    char *pgroup = NULL;
    unsigned int aux_len = 0;
    
    #ifdef IGMP_MLD_DEBUG    
    print_debug("len = %d, igmp_from = 0x%x, igmp_len =%d \n", len,igmp_from, igmp_len);
    #endif
    vlan_id = ifp->igmpi_socket;

    #if 0
    igmp_upstream = ts_igmprt_upstreamaddr_lookup_by_vlan(router, vlan_id);
    
    if ((ifp->igmpi_addr.s_addr == igmp_upstream) 
        && (src.s_addr != igmp_upstream) 
        && (VALID_ADDR(report->igmpr_group[0].igmpg_group))){
        //forward_upstream = 1;
    }
    
    
    if ((ifp->igmpi_addr.s_addr == upstream) 
        && (src.s_addr != upstream) 
        && (VALID_ADDR(report->igmpr_group[0].igmpg_group))){
       forward_upstream = 1;
    }
    #endif

    numgrps = ntohs(report->igmpr_numgrps);
    
    //Add by sammy@2018/7/31
    //当包里带的组播组数超过switch能存放的记录数，丢弃。
    if(numgrps >= MAX_IGMP_VLANID){
        print_err("  Error: Too many group address form IGMP-v3 packet.\n");
        return;
    }

    pgroup = report->igmpr_group;
    
    #ifdef IGMP_MLD_DEBUG    
    print_debug(" numgrps = %d\n",  numgrps);
    print_debug(" pgroup = 0x%p\n",  pgroup);
    #endif
    
    for (i=0; i < numgrps;i++){
        
        type = *pgroup;
        aux_len = *(pgroup+1);
        numsrc = *(pgroup+2)<<8 |  *(pgroup+3);
        memcpy(&igmpv3_group, pgroup+4, 4);
        igmpg_src = pgroup + 8;
        if(numgrps-1 != i)
            pgroup = pgroup + 8 + numsrc*4 + aux_len*4;

        #ifdef IGMP_MLD_DEBUG    
        print_debug(" pgroup = 0x%p\n",  pgroup);
        print_debug(" type = 0x%x\n",  type);
        print_debug(" aux_len = %d\n",  aux_len);
        print_debug(" numsrc = %d\n",  numsrc);
        #endif
        
        //Change by sammy@2018/9/6 because v3 source filtering not support now 
        #if 1
        if (! IN_MULTICAST(ntohl(*(unsigned long *)&igmpv3_group)))
            return;

        switch(type){
        case 1 : /* an IS_IN report */
            if(numsrc>0)
                igmp_snooping_report_v3_join_group(router,ifp,src,igmpv3_group,igmp_from);
            else
                igmp_snooping_report_v3_leave_group(router,ifp,src,igmpv3_group,igmp_from);
            break;
        case 2 : /* an IS_EX report */
            igmp_snooping_report_v3_join_group(router,ifp,src,igmpv3_group,igmp_from);
            break;
        case 3: /* an TO_IN report */
            if(numsrc>0)
                igmp_snooping_report_v3_join_group(router,ifp,src,igmpv3_group,igmp_from);
            else
                igmp_snooping_report_v3_leave_group(router,ifp,src,igmpv3_group,igmp_from);
            break;
        case 4: /* an TO_EX report */
            igmp_snooping_report_v3_join_group(router,ifp,src,igmpv3_group,igmp_from);
            break;
        case 5: /* an ALLOW report */
            igmp_snooping_report_v3_join_group(router,ifp,src,igmpv3_group,igmp_from);
            break;
        case 6: /* an BLOCK report */
            igmp_snooping_report_v3_join_group(router,ifp,src,igmpv3_group,igmp_from);
            break;
        default:
          print_err("igmp_interface_membership_report_v3: group record type undefined");
          break;
        }
        
        #else
        /* Ignore a report for a non-multicast address */ 
        //Modefine by sammy@2018/7/31
        //if (! IN_MULTICAST(ntohl(report->igmpr_group[i].igmpg_group.s_addr)))
        if (! IN_MULTICAST(ntohl(*(unsigned long *)&igmpv3_group)))
            return;
           
        //printf("group :%s\n",inet_ntoa(report->igmpr_group[i].igmpg_group));
        //Modefine by sammy@2018/7/31
        /* Find the group, and if not present, add it */
        //if (NULL == (gp = igmp_interface_group_add(router, ifp, report->igmpr_group[i].igmpg_group, igmp_from)))
        if (NULL == (gp = igmp_interface_group_add(router, ifp, igmpv3_group, igmp_from)))
            return;

        gp->igmpg_mode = IGMP_MODE_SNOOPING;
        gp->igmpg_version = IGMP_VERSION_3;
        
        /* find the source of the report and add it if not present*/
        /*if (src.s_addr != ifp->igmpi_addr.s_addr) */
        //rep=igmp_group_rep_add(gp,src);
        
        rep=ts_igmp_group_rep_add(gp
            , src
            , ifp->igmpi_from
            , (unsigned short)ifp->igmpi_socket);
        //Cancel by sammy@2018/7/31
        /* Find the group record type */
        //type   = (u_char)report->igmpr_group[i].igmpg_type;
        //numsrc = ntohs(report->igmpr_group[i].igmpg_numsrc);
        #ifdef IGMP_MLD_DEBUG 
        print_debug("type=%d, numsrc=%d, gp->fmode = %d \n", type, numsrc,gp->igmpg_fmode);
        gp->igmpg_fmode = type;
        print_debug("type=%d, numsrc=%d, gp->fmode = %d \n", type, numsrc,gp->igmpg_fmode);
        #endif
            
        switch(type) {
        case 1 : /* an IS_IN report */
          igmp_group_handle_isin(router,ifp,gp,numsrc,igmpg_src);
          break;
        case 2 : /* an IS_EX report */
          igmp_group_handle_isex(router,ifp,gp,numsrc,igmpg_src);
          break;
        case 3: /* an TO_IN report */
          igmp_group_handle_toin(router,ifp,gp,numsrc,igmpg_src);
          break;
        case 4: /* an TO_EX report */
          igmp_group_handle_toex(router,ifp,gp,numsrc,igmpg_src);
          break;
        case 5: /* an ALLOW report */
          igmp_group_handle_allow(router,ifp,gp,numsrc,igmpg_src);
          break;
        case 6: /* an BLOCK report */
          igmp_group_handle_block(router,ifp,gp,numsrc,igmpg_src);
          break;
        default:
          print_err("igmp_interface_membership_report_v3: group record type undefined");
          break;
        }
        #endif

        
    }
    /* snooping, 把数据发送到网络侧 */
    igmp_sw_snooping_send_packet(ifp->igmpi_buf, igmp_len, ifp->igmpi_socket, ifp->igmpi_from);
    //zon_snd_igmp_data_to_system(ifp->igmpi_buf, igmp_len, ifp->igmpi_socket, ifp->igmpi_from);

}

/* 此函数处理igmp V2的leave报文 */
void
igmp_snooping_interface_membership_leave_v2(
    igmp_router_t* router,    
    igmp_interface_t* ifp,
    struct in_addr src,
    igmpr_t* report,
    int len,
    unsigned int igmp_from,
    unsigned int igmp_len)
{
    igmp_group_t* gp = NULL;
    igmp_rep_t *rep  = NULL;
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("src=0x%x, igmpr_type=0x%x, len=%d\n", src.s_addr, report->igmpr_type, len);
    print_debug("report->igmpr_group=0x%x, igmp_from=0x%x\n", report->igmpr_group.s_addr, igmp_from);
    #endif
    
    /* Ignore a report for a non-multicast address */
    /* 不是组播地址，丢弃返回 */
    /* IN_MULTICAST = ((((long int) (a)) & 0xf0000000) == 0xe0000000) */
    if (! IN_MULTICAST(ntohl(report->igmpr_group.s_addr))){
        print_err("Error : The address is not a multicast address!\n");
        return;
    }

    
    /* 查找这个组播组在这个VLAN ID中，如果不存在，不处理这个消息报 */
    gp = igmp_interface_group_lookup(ifp, report->igmpr_group);
    if(NULL == gp) 
	    return;
    
    /* find the member and add it if not present*/
    //notes by king zhu, src表示是哪个主机报告的
    ts_igmp_group_snooping_rep_del_v2(gp,src, igmp_from, ifp->igmpi_socket);
    //rep=igmp_group_rep_add(gp,src);

    #ifdef IGMP_MLD_DEBUG
    zon_igmp_debug(LOG_DEBUG, "%s %d\n", __func__, __LINE__);
    #endif
    //usleep(1000);    

    /* Consider this to be a v3 is_in{} report */
    igmp_group_handle_isin(router,ifp, gp, 0, NULL);

    #ifdef IGMP_MLD_DEBUG
    zon_igmp_debug(LOG_DEBUG, "%s %d\n", __func__, __LINE__);
    #endif

    /* snooping, 把数据发送到网络侧 */
    igmp_sw_snooping_send_packet(ifp->igmpi_buf, igmp_len, ifp->igmpi_socket, ifp->igmpi_from);

    //Add by sammy@2018/7/24 for check the leave port is/not the leave under this group
    //igmp_port_pon_look_leave(gp, igmp_from, ifp->igmpi_socket);

    return;
}


