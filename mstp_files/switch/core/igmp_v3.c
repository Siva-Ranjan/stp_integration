
/******************************************************************************
 * Fichier Module :zon_igmpv3.c - An IGMPv3-router implementation
 ******************************************************************************
 * Fichier    : igmpv3.c
 * Description: Implementation de differentes routines du protocole IGMPv3-router
 *               en se basant sur le "draft-ietf-idmr-igmp-v3-07.txt", Mars 2001
 * Date       : May 18, 2000
 * Auteurs    : lahmadi@loria.fr
 *              Anis.Ben-Hellel@loria.fr
 * Last Modif : juin 10,  2002
 *
 *****************************************************************************/
#include <app_types.h>
#include <port_parse.h>
#include <semaphore.h>
#include <mqueue.h>
    
#include <igmp_conf.h>
#include <igmp_prt.h>
#include <igmp_ip.h>
#include <err.h>

#include <log.h> //Add by sammy@2018/8/1
#include <pon_config.h>//Add by sammy@2018/8/4

unsigned long upstream;
int forward_upstream;
extern int g_igmp_query_v2_flag;

void
ts_igmprt_snd_leave(igmp_router_t* igmprt, igmp_interface_t* ifp,
    struct in_addr *group, struct in_addr *sources, int numsrc, 
    unsigned char igmp_type, unsigned int igmp_from)
{
    char buf[12], *pbuf = NULL, *p_datav3=NULL, *ptmp=NULL, *psnd=NULL;
    igmpr_t *report_v12=NULL;
    igmp_report_t *report_v3=NULL;
    struct eth_mac_header *mac_header=NULL;
    struct ip *ip_header=NULL;
    struct vlan_header *vlan_header=NULL;
    int size=  0, vlan_size = 0;;
    struct sockaddr_in sin;
    int i, igmplen, version = ifp->igmpi_version;
    unsigned long host_ip;
    int rv;
    igmp_group_t* gp=NULL;
    igmp_src_t *src=NULL;
    struct in_addr  igmpg_sources[64];
    unsigned long group_addr;
    uint16 vlan_num = 0, igmp_otmv = 0, igmp_ov = 0, igmp_iv =0,temp =0;
    uint8 flag_gem = FALSE; 
    struct vlan_header2 *vlan_header2=NULL;
    struct vlan_header3 *vlan_header3=NULL;
        
    if(NULL==ifp || NULL==igmprt || NULL==group){
        print_err("Error : ts_igmprt_snd_leave parameter error!");
        return;
    }

    //目的+源MAC
    mac_header = malloc(sizeof(struct eth_mac_header));
    if (mac_header == NULL){
        print_err("Error : malloc eth_mac_header fail!");   
        goto proxy_leave_free;
    }

    memset(mac_header, 0x00, sizeof(struct eth_mac_header));
    ts_igmp_get_eth3_mac_addr(mac_header->src_mac);
    
    group_addr = ntohl(group->s_addr);
    
    mac_header->dst_mac[0] = ZON_IGMP_MAC_ADDR0;
    mac_header->dst_mac[1] = ZON_IGMP_MAC_ADDR1;
    mac_header->dst_mac[2] = ZON_IGMP_MAC_ADDR2;
    mac_header->dst_mac[3] = (unsigned char)((group_addr>>16)&0x7f);
    mac_header->dst_mac[4] = (unsigned char)((group_addr>>8)&0xff);
    mac_header->dst_mac[5] = (unsigned char)(group_addr&0xff);
    //Modefine by sammy@2018/8/4 test
    //mac_header->data_type  = ZON_IGMP_VLAN_TYPE;

    #ifdef IGMP_MLD_DEBUG 
    ts_igmp_dump_packet(LOG_DEBUG, (uint8*)mac_header, sizeof(struct eth_mac_header));  
    #endif
    
    //vlan    Modefine by sammy@2018/8/4
    if(FALSE == ts_igmp_check_vlan(ifp->igmpi_buf, &vlan_num, &igmp_otmv, &igmp_ov, &igmp_iv, &flag_gem))
       goto proxy_leave_free;
    
    vlan_size = vlan_num*4;
    if(1 == vlan_num){
        vlan_header = malloc(sizeof(struct vlan_header));
        if (vlan_header == NULL){
            print_err("Error : malloc vlan_header fail!");//king zhu debugs
            goto proxy_leave_free;
        }
        memset(vlan_header, 0x00, sizeof(struct vlan_header));
        //带的单层VLAN也可能是gem
        //ntohs转换是应为short大小端转换储存
        if(TRUE == flag_gem){
            vlan_header->data_type    = ntohs(PON_US_OTAG_DIRECT_TPID);
            vlan_header->data_vlan    = ntohs(igmp_otmv);
            vlan_header->vlan_ip_type = ntohs(ZON_IGMP_IP_TYPE);
        }else{
            vlan_header->data_type    = ntohs(ZON_IGMP_VLAN_TYPE);
            vlan_header->data_vlan    = ntohs(ifp->igmpi_socket);
            vlan_header->vlan_ip_type = ntohs(ZON_IGMP_IP_TYPE);
        }
    }else if(2 == vlan_num){
        vlan_header2 = malloc(sizeof(struct vlan_header2));
        if (vlan_header2 == NULL){
            print_err("Error : malloc vlan_header2 fail!");
            goto proxy_leave_free;
        }
        memset(vlan_header2, 0x00, sizeof(struct vlan_header2));

        if(TRUE == flag_gem){
            vlan_header2->data_type = ntohs(PON_US_OTAG_DIRECT_TPID);
            vlan_header2->data_vlan = ntohs(igmp_otmv);
        
            vlan_header2->data_type1 = ntohs(ZON_IGMP_VLAN_TYPE);
            vlan_header2->data_vlan1 = ntohs(igmp_ov);
            
            vlan_header2->vlan_ip_type = ntohs(ZON_IGMP_IP_TYPE);
            
        }else{
            vlan_header2->data_type  = ntohs(ZON_IGMP_VLAN_TYPE);
            vlan_header2->data_vlan  = ntohs(igmp_ov);

            vlan_header2->data_type1 = ntohs(ZON_IGMP_VLAN_TYPE);
            vlan_header2->data_vlan1 = ntohs(igmp_iv);
            
            vlan_header2->vlan_ip_type = ntohs(ZON_IGMP_IP_TYPE);
        }
    }else if(3 == vlan_num){
        vlan_header3 = malloc(sizeof(struct vlan_header3));
        if (vlan_header3 == NULL){
            print_err("Error : malloc vlan_header3 fail!");
            goto proxy_leave_free;
        }
        memset(vlan_header3, 0x00, sizeof(struct vlan_header3));

        vlan_header3->data_type = ntohs(PON_US_OTAG_DIRECT_TPID);
        vlan_header3->data_vlan = ntohs(igmp_otmv);

        vlan_header3->data_type1 = ntohs(ZON_IGMP_VLAN_TYPE);
        vlan_header3->data_vlan1 = ntohs(igmp_ov);

        vlan_header3->data_type2 = ntohs(ZON_IGMP_VLAN_TYPE);
        vlan_header3->data_vlan2 = ntohs(igmp_iv);

        vlan_header3->vlan_ip_type = ntohs(ZON_IGMP_IP_TYPE);
    
    }
    #ifdef IGMP_MLD_DEBUG 
    print_debug("igmp_from=0x%x\n", igmp_from);
    print_debug("vlan_num = %d,  igmp_otmv = %d, igmp_ov = %d, igmp_iv = %d, flag_gem = %d"
        ,vlan_num, igmp_otmv, igmp_ov, igmp_iv, flag_gem);
    if(1 == vlan_num)
        ts_igmp_dump_packet(LOG_DEBUG, (uint8*)vlan_header, sizeof(struct vlan_header));
    else if(2 == vlan_num)
        ts_igmp_dump_packet(LOG_DEBUG, (uint8*)vlan_header2, sizeof(struct vlan_header2));
    else if(3 == vlan_num)
        ts_igmp_dump_packet(LOG_DEBUG, (uint8*)vlan_header3, sizeof(struct vlan_header3));
    #endif
    //IP头
    ip_header = malloc(sizeof(struct ip));
    if (ip_header == NULL){
        goto proxy_leave_free;
    }
    memset(ip_header, 0x00, sizeof(struct ip));
    ip_header->ip_v     = 4;
    ip_header->ip_hl    = sizeof(struct ip)>>2;
    ip_header->ip_tos   = 0;
    srand ((unsigned) time(NULL));
    ip_header->ip_id = ntohl((unsigned short) rand ());
    //ip_header->ip_id  = 0;
    ip_header->ip_off   = ntohl(IP_DF);
    ip_header->ip_ttl   = 64;
    ip_header->ip_p     = ZON_IGMP_PRO_TYPE;
    /* 这儿是配置的host ip地址 */
    if(FALSE == ts_igmp_get_vlan_host_ip(ifp->igmpi_socket, &host_ip))
        goto proxy_leave_free;
    
    ip_header->ip_src.s_addr = htonl(host_ip);
    if(IGMP_VERSION_3 == igmp_type){
        ip_header->ip_dst.s_addr=ZON_IGMP_ALL_ROUTER_V3;
    }else{        
        ip_header->ip_dst.s_addr = group->s_addr;
    }
    #ifdef IGMP_MLD_DEBUG 
    ts_igmp_dump_packet(LOG_DEBUG, (uint8*)ip_header, sizeof(struct ip));  
    print_debug("igmp_type =0x%x",igmp_type);
    #endif

    switch (igmp_type) {
        case IGMP_VERSION_2:
            igmplen = 8;
            report_v12 = (igmpr_t *) malloc(sizeof(igmpr_t));
            memset(report_v12, 0x00, sizeof(igmpr_t));
            if (report_v12 == NULL){
                goto proxy_leave_free;
            }
            //report_v12 = (igmpr_t *) pbuf;
            
            report_v12->igmpr_type = IGMP_V2_MEMBERSHIP_LEAVE;
            report_v12->igmpr_code = 200;
            report_v12->igmpr_group.s_addr = group->s_addr;
            /* Checksum */
            report_v12->igmpr_cksum = in_cksum((unsigned short*) report_v12, igmplen);
            
            ip_header->ip_len = ntohs(igmplen + sizeof(struct ip));
            ip_header->ip_sum = in_cksum((unsigned short*)ip_header, sizeof(struct ip));

            size = sizeof(struct eth_mac_header)
                + vlan_size
                + sizeof(struct ip) + igmplen + 1;
            
            if(size<64)
                size = 64;
            #ifdef IGMP_MLD_DEBUG 
            print_debug("size=%d\n",  size);//king zhu debugs
            ts_igmp_dump_packet(LOG_DEBUG, (uint8*)report_v12, sizeof(igmpr_t));
            #endif
            
            pbuf = (char *)malloc(size);
            if(NULL == pbuf){
                goto proxy_leave_free;
            }
            memset(pbuf, 0x00, size);
            psnd = pbuf;
            memcpy(pbuf, mac_header, sizeof(struct eth_mac_header));
            pbuf += sizeof(struct eth_mac_header);
            /*Modefine by sammy@2018/8/7 
            memcpy(pbuf, vlan_header, sizeof(struct vlan_header));
            pbuf += sizeof(struct vlan_header);
            */
            
            //拷贝VLAN
            if(1 == vlan_num){
                memcpy(pbuf, vlan_header, sizeof(struct vlan_header));
                pbuf += sizeof(struct vlan_header);
            }else if(2 == vlan_num){
                memcpy(pbuf, vlan_header2, sizeof(struct vlan_header2));
                pbuf += sizeof(struct vlan_header2);
            }else if(3 == vlan_num){
                memcpy(pbuf, vlan_header3, sizeof(struct vlan_header3));
                pbuf += sizeof(struct vlan_header3);
            }
            
            memcpy(pbuf, ip_header, sizeof(struct ip));
            pbuf += sizeof(struct ip);
            memcpy(pbuf, report_v12, igmplen);
            
            break;
        case IGMP_VERSION_3:
             igmplen = 14;
            /* 给igmp V3的report报文申请内存 */
            report_v3 = (igmp_report_t *) malloc(sizeof(igmp_report_t));
            if (NULL== report_v3){
                print_err("Error : malloc igmp_report_t v3 fail!");
                goto proxy_leave_free;
            }
            memset(report_v3, 0x00, sizeof(igmp_report_t));
            
            report_v3->igmpr_type = IGMP_V3_MEMBERSHIP_REPORT;
            report_v3->igmpr_code = 0;
            report_v3->igmpr_rsv  = 0;
            /* 我们的系统只报告一个igmp组播组 */
            report_v3->igmpr_numgrps = ntohs(1);
            gp = igmp_interface_group_lookup(ifp, *group);
            if (NULL == gp)
                goto proxy_leave_free;

            report_v3->igmpr_group[0].igmpg_datalen = 0;
            report_v3->igmpr_group[0].igmpg_group.s_addr = group->s_addr;
            report_v3->igmpr_group[0].igmpg_numsrc = 0;
            i=0;
          
            /*  Change by sammy@2018/9/8
             *  现在暂不支持V3源选择，则加入组播组的时候，proxy上报一个TO_IN(G,{})表示接收所有源
             *  所以numsrc =0
             */      
#if 0            
            /* 查找并赋值igmp source IP address */
            for (src=gp->igmpg_sources;src;src=(igmp_src_t *)src->igmps_next){
                report_v3->igmpr_group[0].igmpg_numsrc++;
                igmpg_sources[i++].s_addr = src->igmps_source.s_addr;
                //report_v3->igmpr_group.igmpg_sources.s_addr = src->igmps_source.s_addr;
            }
            /* 给结构体中的第一个igmp source IP address赋值*/
            if(report_v3->igmpr_group[0].igmpg_numsrc>=1){
                report_v3->igmpr_group[0].igmpg_sources[0].s_addr = igmpg_sources[0].s_addr;
            }
            /* 赋值报告类型 */
            switch(gp->igmpg_fmode)
            {
                case 1: /* an IS_IN report */
                    report_v3->igmpr_group[0].igmpg_type = 1;
                    
                    break;
                case 2: /* an IS_EX report */
                    report_v3->igmpr_group[0].igmpg_type = 2;
                    break;
                case 3: /* an TO_IN report */
                    report_v3->igmpr_group[0].igmpg_type = 3;
                    break;
                case 4: /* an TO_EX report */
                    report_v3->igmpr_group[0].igmpg_type = 4;
                    break;
                case 5: /* an ALLOW report */
                    report_v3->igmpr_group[0].igmpg_type = 5;
                    break;
                case 6: /* an BLOCK report */
                    report_v3->igmpr_group[0].igmpg_type = 6;
                    break;
            }
#else
            report_v3->igmpr_group[0].igmpg_type = 3;
#endif
            /* 决定V3 report报文的拷贝长度 */
            if(report_v3->igmpr_group[0].igmpg_numsrc == 0){
                igmplen = sizeof(igmp_report_t) - sizeof(struct in_addr);
                size= sizeof(struct eth_mac_header)
                    + sizeof(vlan_header->data_type)
                    + vlan_size
                    + sizeof(struct ip) 
                    + igmplen ;
                #ifdef IGMP_MLD_DEBUG 
                print_debug("size0 = %d",size);
                #endif
            }
            else if(report_v3->igmpr_group[0].igmpg_numsrc <= 1){
                size = sizeof(struct eth_mac_header)
                    + sizeof(vlan_header->data_type)
                    + vlan_size
                    + sizeof(struct ip) 
                    + sizeof(igmp_report_t);
                igmplen = sizeof(igmp_report_t);
                #ifdef IGMP_MLD_DEBUG 
                print_debug("size1 = %d",size);
                #endif
            }else{
                size = sizeof(struct eth_mac_header)
                    + sizeof(vlan_header->data_type)
                    + vlan_size
                    + sizeof(struct ip) 
                    + sizeof(igmp_report_t) 
                    + sizeof(struct in_addr)*(report_v3->igmpr_group[0].igmpg_numsrc-1);
                    igmplen = sizeof(igmp_report_t)
                        + sizeof(struct in_addr)*(report_v3->igmpr_group[0].igmpg_numsrc-1);
                #ifdef IGMP_MLD_DEBUG 
                print_debug("size2 = %d, igmplen =%d, vlan_size =%d, ip len=%d, igmp_report_t =%d"
                    ,size, igmplen, vlan_size, sizeof(struct ip), sizeof(igmp_report_t) );
                #endif
            }
            
            temp = report_v3->igmpr_group[0].igmpg_numsrc;
            //report_v3->igmpr_group[0].igmpg_numsrc = ntohs(temp);
            #ifdef IGMP_MLD_DEBUG 
            print_debug("temp = %04x",temp);
            print_debug("report_v3->igmpr_group[0].igmpg_numsrc = %04x",report_v3->igmpr_group[0].igmpg_numsrc);
            ts_igmp_dump_packet(LOG_DEBUG, (uint8*)report_v3, sizeof(igmp_report_t)); 
            #endif

            if(64 > size)
                size = 64;

             /* 为了技术report报文的check sum 值 */
            p_datav3 = (char *)malloc(igmplen);
            if(NULL == p_datav3){
                goto proxy_leave_free;
            }
            
            memset(p_datav3, 0x00, igmplen);
            
            ptmp = p_datav3;
            memcpy(p_datav3, report_v3, sizeof(igmp_report_t));
            p_datav3 += sizeof(igmp_report_t);
            if(report_v3->igmpr_group[0].igmpg_numsrc > 1){
                for(i=1; i<report_v3->igmpr_group[0].igmpg_numsrc; i++)
                {
                    memcpy(p_datav3, &igmpg_sources[i].s_addr, sizeof(struct in_addr));
                    p_datav3 += sizeof(struct in_addr);
                }
            }

            #ifdef IGMP_MLD_DEBUG 
            ts_igmp_dump_packet(LOG_DEBUG, (uint8*)ptmp, igmplen); 
            #endif

            
             /* Checksum */
            //Change by sammy@2018/8/11
            //report_v3->igmpr_cksum = in_cksum((unsigned short*) ptmp, igmplen);
            temp = in_cksum((unsigned short*) ptmp, igmplen);
            memcpy(ptmp + sizeof(report_v3->igmpr_type) + sizeof(report_v3->igmpr_code),
                &temp , sizeof(report_v3->igmpr_cksum) );

            ip_header->ip_len = ntohs(igmplen + sizeof(struct ip));
            ip_header->ip_sum = in_cksum((unsigned short*)ip_header, sizeof(struct ip));

            #ifdef IGMP_MLD_DEBUG 
            print_debug("igmplen = %d", igmplen);
            ts_igmp_dump_packet(LOG_DEBUG, (uint8*)ptmp, igmplen); 
            #endif
            
            pbuf = (char *)malloc(size);
            if(NULL == pbuf){
                goto proxy_leave_free;
            }

            memset(pbuf, 0x00, size);
            psnd = pbuf;

            memcpy(pbuf, mac_header, sizeof(struct eth_mac_header));
            pbuf += sizeof(struct eth_mac_header);
            /* Change by sammy@2018/8/11
            memcpy(pbuf, vlan_header, sizeof(struct vlan_header));
            pbuf += sizeof(struct vlan_header);
            */
             //拷贝VLAN
            if(1 == vlan_num){
                memcpy(pbuf, vlan_header, sizeof(struct vlan_header));
                pbuf += sizeof(struct vlan_header);
            }else if(2 == vlan_num){
                memcpy(pbuf, vlan_header2, sizeof(struct vlan_header2));
                pbuf += sizeof(struct vlan_header2);
            }else if(3 == vlan_num){
                memcpy(pbuf, vlan_header3, sizeof(struct vlan_header3));
                pbuf += sizeof(struct vlan_header3);
            }
            memcpy(pbuf, ip_header, sizeof(struct ip));
            pbuf += sizeof(struct ip);
            memcpy(pbuf, ptmp, igmplen);
            
            break;
        default:
            printf("%s unkown igmp version 0x%x\n", __func__, ifp->igmpi_version);
            goto proxy_leave_free;
    }

    #ifdef IGMP_MLD_DEBUG
    printf("%s %d socket=%d, size=%d\n", __func__, __LINE__
        , ifp->igmpi_socket, size);//king zhu debugs
    ts_igmp_dump_packet(LOG_DEBUG, psnd, size);
    #endif
    
    
    
    //rv = zon_send_igmp_data(ifp->igmpi_socket, igmp_from, ZON_IGMP_TO_UP, psnd, size);
    ts_proxy_send_data((char *)psnd, size, ifp->igmpi_socket, igmp_from);
   
proxy_leave_free:    
    if (mac_header){
        free(mac_header);
        mac_header = NULL;
    }
    if(vlan_header){    
        free(vlan_header);
        vlan_header = NULL;
    }
    if(vlan_header2){
        free(vlan_header2);
        vlan_header2 = NULL;
    }
    if(vlan_header3){        
        free(vlan_header3);
        vlan_header3 = NULL;
    }
    
    if (ip_header){
        free(ip_header);
        ip_header = NULL;
    }
    if (report_v12){
        free(report_v12);
        report_v12 = NULL;
    }
    if (psnd){
        free(psnd);
        psnd = NULL;
    }
    
    return;
}

int ts_igmp_pon_leave(igmp_group_t *gp, unsigned short vlan_id)
{
    igmp_rep_t      *igmpr = NULL; 
    unsigned int    igmpr_from; 
    int rv=0;

    igmp_rep_t *p_rep = NULL; //Add by sammy@2018/8/18
    
    if(NULL==gp) 
        return -1;
    //Change by sammy@2018/8/20
    //for (igmpr=gp->igmpg_members; NULL != igmpr;igmpr=(igmp_rep_t *)igmpr->igmpr_next){
    for (igmpr=gp->igmpg_members; NULL != igmpr; ){

        igmpr_from = igmpr->igmpr_from;
        
        p_rep = igmpr->igmpr_next; //Add by sammy@2018/8/18
  
        //Add by sammy@2018/8/18
        ts_igmp_rep_cleanup_timer(gp,&igmpr,igmpr_from);
        
        rv=ts_igmp_rep_cleanup_pon_onu(gp, igmpr_from, vlan_id);
        if(0 != rv){
            print_err("Error : ts_igmp_rep_cleanup_pon_onu fail, rv=%d !\n", rv);
            return rv;
        }
    
        //Add by sammy@2018/8/18
        igmpr  = p_rep;
        if(igmpr == NULL)
            break;
        
    }

    return 0;
}


void
ts_igmprt_query_snd_report(igmp_interface_t* ifp,
    struct in_addr *group, struct in_addr *sources, int numsrc, 
    unsigned char igmp_type, unsigned int igmp_from)
{
    char buf[12], *pbuf = NULL, *p_datav3=NULL, *ptmp=NULL, *psnd=NULL;
    igmpr_t *report_v12 = NULL;
    igmp_report_t *report_v3 = NULL;
    struct eth_mac_header *mac_header = NULL;
    struct ip *ip_header = NULL;
    struct vlan_header *vlan_header = NULL;
    struct vlan_header2 *vlan_header2 = NULL;
    struct vlan_header3 *vlan_header3 = NULL;
    int size=  0, vlan_size = 0;
    int i, igmplen, version;
    unsigned long host_ip;
    int rv;
    igmp_group_t* gp = NULL;
    igmp_src_t *src = NULL;
    struct in_addr  igmpg_sources[64];
    unsigned long group_addr;
    uint16 vlan_num = 0, igmp_otmv = 0, igmp_ov = 0, igmp_iv =0, temp =0;
    uint8 flag_gem = FALSE;    
    unsigned char *p = NULL;

    if(NULL==ifp || NULL==group){
        print_err("Error : IGMP proxy send packet fail!");//king zhu debugs
        return;
    }
    version = ifp->igmpi_version;
    //重新组包
    //源地址+目的地址
    mac_header = (struct eth_mac_header *)malloc(sizeof(struct eth_mac_header));
    if (NULL == mac_header){
        print_err("Error : malloc eth_mac_header fail!");   
        goto proxy_report_free;
    }
    memset(mac_header, 0x00, sizeof(struct eth_mac_header));
    ts_igmp_get_eth3_mac_addr(mac_header->src_mac);

    group_addr = ntohl(group->s_addr);
    
    mac_header->dst_mac[0] = ZON_IGMP_MAC_ADDR0;
    mac_header->dst_mac[1] = ZON_IGMP_MAC_ADDR1;
    mac_header->dst_mac[2] = ZON_IGMP_MAC_ADDR2;
    mac_header->dst_mac[3] = (unsigned char)((group_addr>>16)&0x7f);
    mac_header->dst_mac[4] = (unsigned char)((group_addr>>8)&0xff);
    mac_header->dst_mac[5] = (unsigned char)(group_addr&0xff);
    //Modefine by sammy@2018/8/4 
    //mac_header->data_type  = ZON_IGMP_VLAN_TYPE;

    
    //vlan    Modefine by sammy@2018/8/4
    if(FALSE == ts_igmp_check_vlan(ifp->igmpi_buf, &vlan_num, &igmp_otmv, &igmp_ov, &igmp_iv, &flag_gem)){
        print_err("Error : IGMP check vlan fail!");   
        goto proxy_report_free;
    }
    vlan_size = vlan_num*4;
    if(1 == vlan_num){
        vlan_header = malloc(sizeof(struct vlan_header));
        if (NULL == vlan_header){
            print_err("Error : malloc vlan_header fail!");
            goto proxy_report_free;
        }
        memset(vlan_header, 0x00, sizeof(struct vlan_header));
        //带的单层VLAN也可能是gem
        //ntohs转换是应为short大小端转换储存
        if(TRUE == flag_gem){
            vlan_header->data_type    = ntohs(PON_US_OTAG_DIRECT_TPID);
            vlan_header->data_vlan    = ntohs(igmp_otmv);
            vlan_header->vlan_ip_type = ntohs(ZON_IGMP_IP_TYPE);
        }else{
            vlan_header->data_type    = ntohs(ZON_IGMP_VLAN_TYPE);
            vlan_header->data_vlan    = ntohs(ifp->igmpi_socket);
            vlan_header->vlan_ip_type = ntohs(ZON_IGMP_IP_TYPE);
        }
    }else if(2 == vlan_num){
        vlan_header2 = malloc(sizeof(struct vlan_header2));
        if ( NULL == vlan_header2 ){   
            print_err("Error : malloc vlan_header2 fail!");
            goto proxy_report_free;
        }
        memset(vlan_header2, 0x00, sizeof(struct vlan_header2));

        if(TRUE == flag_gem){
            vlan_header2->data_type = ntohs(PON_US_OTAG_DIRECT_TPID);
            vlan_header2->data_vlan = ntohs(igmp_otmv);
        
            vlan_header2->data_type1 = ntohs(ZON_IGMP_VLAN_TYPE);
            vlan_header2->data_vlan1 = ntohs(igmp_ov);
            
            vlan_header2->vlan_ip_type = ntohs(ZON_IGMP_IP_TYPE);
            
        }else{
            vlan_header2->data_type  = ntohs(ZON_IGMP_VLAN_TYPE);
            vlan_header2->data_vlan  = ntohs(igmp_ov);

            vlan_header2->data_type1 = ntohs(ZON_IGMP_VLAN_TYPE);
            vlan_header2->data_vlan1 = ntohs(igmp_iv);
            
            vlan_header2->vlan_ip_type = ntohs(ZON_IGMP_IP_TYPE);
        }
    }else if(3 == vlan_num){
        vlan_header3 = malloc(sizeof(struct vlan_header3));
        if ( NULL == vlan_header3 ){
            print_err("Error : malloc vlan_header3 fail!");
            goto proxy_report_free;
        }
        memset(vlan_header3, 0x00, sizeof(struct vlan_header3));

        vlan_header3->data_type = ntohs(PON_US_OTAG_DIRECT_TPID);
        vlan_header3->data_vlan = ntohs(igmp_otmv);

        vlan_header3->data_type1 = ntohs(ZON_IGMP_VLAN_TYPE);
        vlan_header3->data_vlan1 = ntohs(igmp_ov);

        vlan_header3->data_type2 = ntohs(ZON_IGMP_VLAN_TYPE);
        vlan_header3->data_vlan2 = ntohs(igmp_iv);

        vlan_header3->vlan_ip_type = ntohs(ZON_IGMP_IP_TYPE);
    
    }
#ifdef IGMP_MLD_DEBUG 
    print_debug("vlan_num = %d,  igmp_otmv = %d, igmp_ov = %d, igmp_iv = %d, flag_gem = %d"
        ,vlan_num, igmp_otmv, igmp_ov, igmp_iv, flag_gem);
    if(1 == vlan_num)
        ts_igmp_dump_packet(LOG_DEBUG, (uint8*)vlan_header, sizeof(struct vlan_header));
    else if(2 == vlan_num)
        ts_igmp_dump_packet(LOG_DEBUG, (uint8*)vlan_header2, sizeof(struct vlan_header2));
    else if(3 == vlan_num)
        ts_igmp_dump_packet(LOG_DEBUG, (uint8*)vlan_header3, sizeof(struct vlan_header3));
    
#endif

    //IP头
    ip_header = malloc(sizeof(struct ip));
    if (ip_header == NULL){
        print_err("Error : malloc ip fail!");
        goto proxy_report_free;
    }
    memset(ip_header, 0x00, sizeof(struct ip));
    ip_header->ip_v     = 4;
    ip_header->ip_hl     = sizeof(struct ip)>>2;
    ip_header->ip_tos     = 0;
    srand ((unsigned) time(NULL));
    ip_header->ip_id = ntohs((unsigned short) rand ());
    //ip_header->ip_id    = 0;
    ip_header->ip_off   = ntohs(IP_DF);
    ip_header->ip_ttl   = 64;
    ip_header->ip_p        = ZON_IGMP_PRO_TYPE;
    /* 这儿是配置的host ip地址 */
    if(FALSE == ts_igmp_get_vlan_host_ip(ifp->igmpi_socket, &host_ip)){
        print_err("Error : IGMP proxy get host ip fail!");
        goto proxy_report_free;
    }
    ip_header->ip_src.s_addr = htonl(host_ip);
    if(IGMP_VERSION_3 == igmp_type){
        ip_header->ip_dst.s_addr=ntohl(ZON_IGMP_ALL_ROUTER_V3);
    }else{        
        ip_header->ip_dst.s_addr = group->s_addr;
    }

#ifdef IGMP_MLD_DEBUG 
    ts_igmp_dump_packet(LOG_DEBUG, (uint8*)ip_header, sizeof(struct ip)); 
#endif

    switch (igmp_type) {
        /*cannel by sammy@2018/9/8 because not support igmp v1
        case IGMP_VERSION_1:
            igmplen = 8;
            query->igmpq_code = 0;
            break;
        */
        case IGMP_VERSION_2:
            igmplen = 8;
            report_v12 = (igmpr_t *) malloc(sizeof(igmpr_t));
            if (report_v12 == NULL){
                print_err("Error : malloc igmpr_t fail!");
                goto proxy_report_free;
            }
            memset(report_v12, 0x00, sizeof(igmpr_t));
            //report_v12 = (igmpr_t *) pbuf;
            
            report_v12->igmpr_type = IGMP_V2_MEMBERSHIP_REPORT;
            report_v12->igmpr_code = 200;
            report_v12->igmpr_group.s_addr = group->s_addr;
            /* Checksum */
            report_v12->igmpr_cksum = in_cksum((unsigned short*) report_v12, igmplen);
            
            ip_header->ip_len = ntohs(igmplen + sizeof(struct ip));
            ip_header->ip_sum = in_cksum((unsigned short*)ip_header, sizeof(struct ip));

            size = sizeof(struct eth_mac_header)
                + sizeof(vlan_header->data_type)
                + vlan_size
                + sizeof(struct ip) + igmplen;
            
            if(size<64)
                size = 64;
        #ifdef IGMP_MLD_DEBUG 
            ts_igmp_dump_packet(LOG_DEBUG, (uint8*)ip_header, sizeof(struct ip)); 
            ts_igmp_dump_packet(LOG_DEBUG, (uint8*)report_v12, sizeof(igmpr_t));        
            print_debug("size=%d\n", size);//king zhu debugs
        #endif
            
            pbuf = (char *)malloc(size);
            if(NULL == pbuf){                
                print_err("Error : malloc data buff fail!");
                goto proxy_report_free;
            }
            memset(pbuf, 0x00, size);
            psnd = pbuf;
            //拷贝源和目的mac
            memcpy(pbuf, mac_header, sizeof(struct eth_mac_header));
            pbuf += sizeof(struct eth_mac_header);
            //拷贝VLAN
            if(1 == vlan_num){
                memcpy(pbuf, vlan_header, sizeof(struct vlan_header));
                pbuf += sizeof(struct vlan_header);
            }else if(2 == vlan_num){
                memcpy(pbuf, vlan_header2, sizeof(struct vlan_header2));
                pbuf += sizeof(struct vlan_header2);
            }else if(3 == vlan_num){
                memcpy(pbuf, vlan_header3, sizeof(struct vlan_header3));
                pbuf += sizeof(struct vlan_header3);
            }
            
            //拷贝IP头
            memcpy(pbuf, ip_header, sizeof(struct ip));
            pbuf += sizeof(struct ip);
            //拷贝IGMP报文
            memcpy(pbuf, report_v12, igmplen);

            
            break;
        case IGMP_VERSION_3:
            igmplen = 14;
            /* 给igmp V3的report报文申请内存 */
            report_v3 = (igmp_report_t *) malloc(sizeof(igmp_report_t));
            if (NULL== report_v3){
                print_err("Error : malloc igmp_report_t v3 fail!");
                goto proxy_report_free;
            }
            
            memset(report_v3, 0x00, sizeof(igmp_report_t));
            
            report_v3->igmpr_type = IGMP_V3_MEMBERSHIP_REPORT;
            report_v3->igmpr_code = 0;
            report_v3->igmpr_rsv  = 0;
            /* 我们的系统只报告一个igmp组播组 */
            report_v3->igmpr_numgrps = ntohs(1);
            gp = igmp_interface_group_lookup(ifp, *group);
            if (NULL == gp)
                goto proxy_report_free;
            
        #ifdef IGMP_MLD_DEBUG 
            print_debug("gp->igmpg_addr = %x ",gp->igmpg_addr.s_addr);
            print_debug("gp->igmpg_fmode = %d ",gp->igmpg_fmode);
            print_debug("gp->igmpg_version = %d ",gp->igmpg_version);
            print_debug("gp->igmpg_mode = %d ",gp->igmpg_mode);
            ts_igmp_dump_packet(LOG_DEBUG, (uint8*)report_v3, sizeof(igmp_report_t)); 
        #endif
            
            report_v3->igmpr_group[0].igmpg_datalen = 0;
            report_v3->igmpr_group[0].igmpg_group.s_addr = group->s_addr;
            report_v3->igmpr_group[0].igmpg_numsrc = 0;
            i=0;
            
            /* 查找并赋值igmp source IP address */
            /* Change by sammy@2018/8/15
            for (src=gp->igmpg_sources;src;src=(igmp_src_t *)src->igmps_next){
                printf("%s %d",__func__,__LINE__);
                report_v3->igmpr_group[0].igmpg_numsrc++;
                igmpg_sources[i++].s_addr = src->igmps_source.s_addr;
                //report_v3->igmpr_group.igmpg_sources.s_addr = src->igmps_source.s_addr;
            }
            */
                        
            report_v3->igmpr_group[0].igmpg_numsrc = numsrc;
        #ifdef IGMP_MLD_DEBUG 
            print_debug("numsrc = %d ",numsrc);
            print_debug("sources = %p ",sources);
            print_debug("report_v3->igmpr_group[0].igmpg_numsrc = 0x%x ",report_v3->igmpr_group[0].igmpg_numsrc);
        #endif
            for (i=0; i<numsrc; i++){
                //igmpg_sources[i++].s_addr = src->igmps_source.s_addr;
                memcpy(&igmpg_sources[i].s_addr,sources, sizeof(struct in_addr));
                sources++;
            #ifdef IGMP_MLD_DEBUG 
                print_debug("i = %d ",i);
                print_debug("sources = %p ",sources);
            #endif
            }
            

            /* 给结构体中的第一个igmp source IP address赋值*/
            if(report_v3->igmpr_group[0].igmpg_numsrc>=1){
                report_v3->igmpr_group[0].igmpg_sources[0].s_addr = igmpg_sources[0].s_addr;
            }


            
            /*  Change by sammy@2018/9/8
             *  现在暂不支持V3源选择，则加入组播组的时候，proxy上报一个IS_EX(G,{})表示接收所有源
             *  所以numsrc =0
             */
#if 0
            /* 赋值报告类型 */
            switch(gp->igmpg_fmode)
            {
                case 1: /* an IS_IN report */
                    report_v3->igmpr_group[0].igmpg_type = 1;
                    
                    break;
                case 2: /* an IS_EX report */
                    report_v3->igmpr_group[0].igmpg_type = 2;
                    break;
                case 3: /* an TO_IN report */
                    report_v3->igmpr_group[0].igmpg_type = 3;
                    break;
                case 4: /* an TO_EX report */
                    report_v3->igmpr_group[0].igmpg_type = 4;
                    break;
                case 5: /* an ALLOW report */
                    report_v3->igmpr_group[0].igmpg_type = 5;
                    break;
                case 6: /* an BLOCK report */
                    report_v3->igmpr_group[0].igmpg_type = 6;
                    break;
            }
#else   
            report_v3->igmpr_group[0].igmpg_type = 2;
#endif
            #ifdef IGMP_MLD_DEBUG 
            print_debug("gp->igmpg_fmode = %d ",gp->igmpg_fmode);
            print_debug("report_v3->igmpr_group[0].igmpg_type = %02x ",report_v3->igmpr_group[0].igmpg_type);
            ts_igmp_dump_packet(LOG_DEBUG, (uint8*)report_v3, sizeof(igmp_report_t)); 
            #endif
            
            /* 决定V3 report报文的拷贝长度 */
            if(report_v3->igmpr_group[0].igmpg_numsrc == 0){
                igmplen = sizeof(igmp_report_t) - sizeof(struct in_addr);
                size= sizeof(struct eth_mac_header)
                    + sizeof(vlan_header->data_type)
                    + vlan_size
                    + sizeof(struct ip) 
                    + igmplen ;
                #ifdef IGMP_MLD_DEBUG 
                print_debug("size0 = %d",size);
                #endif
            }
            else if(report_v3->igmpr_group[0].igmpg_numsrc <= 1){
                size = sizeof(struct eth_mac_header)
                    + sizeof(vlan_header->data_type)
                    + vlan_size
                    + sizeof(struct ip) 
                    + sizeof(igmp_report_t);
                igmplen = sizeof(igmp_report_t);
                #ifdef IGMP_MLD_DEBUG 
                print_debug("size1 = %d",size);
                #endif
            }else{
                size = sizeof(struct eth_mac_header)
                    + sizeof(vlan_header->data_type)
                    + vlan_size
                    + sizeof(struct ip) 
                    + sizeof(igmp_report_t) 
                    + sizeof(struct in_addr)*(report_v3->igmpr_group[0].igmpg_numsrc-1);
                    igmplen = sizeof(igmp_report_t)
                        + sizeof(struct in_addr)*(report_v3->igmpr_group[0].igmpg_numsrc-1);
                #ifdef IGMP_MLD_DEBUG 
                print_debug("size2 = %d, igmplen =%d, vlan_size =%d, ip len=%d, igmp_report_t =%d"
                    ,size, igmplen, vlan_size, sizeof(struct ip), sizeof(igmp_report_t) );
                #endif
            }
            
            temp = report_v3->igmpr_group[0].igmpg_numsrc;
            //report_v3->igmpr_group[0].igmpg_numsrc = ntohs(temp);
        #ifdef IGMP_MLD_DEBUG 
            print_debug("temp = %04x",temp);
            print_debug("report_v3->igmpr_group[0].igmpg_numsrc = %04x",report_v3->igmpr_group[0].igmpg_numsrc);
            ts_igmp_dump_packet(LOG_DEBUG, (uint8*)report_v3, sizeof(igmp_report_t)); 
        #endif

            if(64 > size)
                size = 64;
            
            
            /* 为了技术report报文的check sum 值 */
            p_datav3 = (char *)malloc(igmplen);
            if(NULL == p_datav3){
                print_err("Error : malloc p_datav3 v3 fail!");
                goto proxy_report_free;
            }
            
            memset(p_datav3, 0x00, igmplen);
            
            ptmp = p_datav3;
            memcpy(p_datav3, report_v3, sizeof(igmp_report_t));
            p_datav3 += sizeof(igmp_report_t);
            if(report_v3->igmpr_group[0].igmpg_numsrc > 1){
                for(i=1; i<report_v3->igmpr_group[0].igmpg_numsrc; i++)
                {
                    memcpy(p_datav3, &igmpg_sources[i].s_addr, sizeof(struct in_addr));
                    p_datav3 += sizeof(struct in_addr);
                }
            }
            
        #ifdef IGMP_MLD_DEBUG 
            ts_igmp_dump_packet(LOG_DEBUG, (uint8*)ptmp, igmplen); 
        #endif
            
            /* Checksum */
            //Change by sammy@2018/8/11
            //report_v3->igmpr_cksum = in_cksum((unsigned short*) ptmp, igmplen);
            temp = in_cksum((unsigned short*) ptmp, igmplen);
            memcpy(ptmp + sizeof(report_v3->igmpr_type) + sizeof(report_v3->igmpr_code),
                &temp , sizeof(report_v3->igmpr_cksum) );

                
            ip_header->ip_len = ntohs(igmplen + sizeof(struct ip));
            ip_header->ip_sum = in_cksum((unsigned short*)ip_header, sizeof(struct ip));

            
        #ifdef IGMP_MLD_DEBUG 
            print_debug("igmplen = %d", igmplen);
            ts_igmp_dump_packet(LOG_DEBUG, (uint8*)ptmp, igmplen); 
        #endif
            
            
            pbuf = (char *)malloc(size);
            if(NULL == pbuf){
                print_err("Error : malloc pbuf v3 fail!");
                goto proxy_report_free;
            }

            memset(pbuf, 0x00, size);
            psnd = pbuf;

            memcpy(pbuf, mac_header, sizeof(struct eth_mac_header));
            pbuf += sizeof(struct eth_mac_header);
            /* Change by sammy@2018/8/11
            memcpy(pbuf, vlan_header, sizeof(struct vlan_header));
            pbuf += sizeof(struct vlan_header);
            */
             //拷贝VLAN
            if(1 == vlan_num){
                memcpy(pbuf, vlan_header, sizeof(struct vlan_header));
                pbuf += sizeof(struct vlan_header);
            }else if(2 == vlan_num){
                memcpy(pbuf, vlan_header2, sizeof(struct vlan_header2));
                pbuf += sizeof(struct vlan_header2);
            }else if(3 == vlan_num){
                memcpy(pbuf, vlan_header3, sizeof(struct vlan_header3));
                pbuf += sizeof(struct vlan_header3);
            }
            
            memcpy(pbuf, ip_header, sizeof(struct ip));
            pbuf += sizeof(struct ip);
            memcpy(pbuf, ptmp, igmplen);
            
            
        #if 0
            query->igmpq_code = ifp->igmpi_qri;
        #if 0
            if (SRSP == TRUE) /*set supress router-side Processing*/
                query->igmpq_misc=(ifp->igmpi_rv | 0x08);
            else
                query->igmpq_misc = ifp->igmpi_rv;
            
        #endif
            query->igmpq_qqi = ifp->igmpi_qi;
            query->igmpq_numsrc = htons(numsrc);
            for (i=0; i<numsrc; i++){
                query->igmpq_sources[i].s_addr = sources[i].s_addr;
            }
        #endif
            break;
        default:
            print_err("unkown igmp version 0x%x\n", ifp->igmpi_version);
            goto proxy_report_free;
    }

    
#ifdef IGMP_MLD_DEBUG 
    print_debug("socket=%d, size=%d\n", ifp->igmpi_socket, size);//king zhu debugs
    ts_igmp_dump_packet(LOG_DEBUG, psnd, size);
#endif
    
    
    ts_proxy_send_data(psnd, size, ifp->igmpi_socket, igmp_from);
    
proxy_report_free:    
    
    if (mac_header){
        free(mac_header);
        mac_header = NULL;
    }
    /*Modefine by sammy@2018/8/4
    if (vlan_header){
        free(vlan_header);
        vlan_header = NULL;
    }
    */
    if(NULL != vlan_header){
        free(vlan_header);
        vlan_header = NULL;
    }

    if(NULL != vlan_header2){
        free(vlan_header2);
        vlan_header2= NULL;
    }
    
    if(NULL != vlan_header3){
        free(vlan_header3);
        vlan_header3 = NULL;
    }
    
    if (ip_header){
        free(ip_header);
        ip_header = NULL;
    }
    if (report_v12){
        free(report_v12);
        report_v12 = NULL;
    }
    if (report_v3){
        free(report_v3);
        report_v3 = NULL;
    }
    if (ptmp){
        p_datav3 = ptmp;
        free(p_datav3);
        ptmp = NULL;
        p_datav3 = NULL;
    }
    
    if (psnd){
        pbuf = psnd;
        free(pbuf);
        psnd = NULL;
    }

    return;
}



void
ts_igmprt_snd_report(igmp_router_t* igmprt, igmp_interface_t* ifp,
    struct in_addr *group, struct in_addr *sources, int numsrc, 
    unsigned char igmp_type, unsigned int igmp_from)
{
    char buf[12], *pbuf = NULL, *p_datav3=NULL, *ptmp=NULL, *psnd=NULL;
    igmpr_t *report_v12 = NULL;
    igmp_report_t *report_v3 = NULL;
    struct eth_mac_header *mac_header = NULL;
    struct ip *ip_header = NULL;
    struct vlan_header *vlan_header = NULL;
    struct vlan_header2 *vlan_header2 = NULL;
    struct vlan_header3 *vlan_header3 = NULL;
    int size=  0, vlan_size = 0;
    int i, igmplen, version;
    unsigned long host_ip;
    int rv;
    igmp_group_t* gp = NULL;
    igmp_src_t *src = NULL;
    struct in_addr  igmpg_sources[64];
    unsigned long group_addr;
    uint16 vlan_num = 0, igmp_otmv = 0, igmp_ov = 0, igmp_iv =0, temp =0;
    uint8 flag_gem = FALSE;    
    unsigned char *p = NULL;

    if(NULL==ifp || NULL==igmprt || NULL==group){
        print_err("Error : IGMP proxy send packet fail!");//king zhu debugs
        return;
    }
    version = ifp->igmpi_version;
    //重新组包
    //源地址+目的地址
    mac_header = (struct eth_mac_header *)malloc(sizeof(struct eth_mac_header));
    if (NULL == mac_header){
        print_err("Error : malloc eth_mac_header fail!");   
        goto proxy_report_free;
    }
    memset(mac_header, 0x00, sizeof(struct eth_mac_header));
    ts_igmp_get_eth3_mac_addr(mac_header->src_mac);

    group_addr = ntohl(group->s_addr);
    
    mac_header->dst_mac[0] = ZON_IGMP_MAC_ADDR0;
    mac_header->dst_mac[1] = ZON_IGMP_MAC_ADDR1;
    mac_header->dst_mac[2] = ZON_IGMP_MAC_ADDR2;
    mac_header->dst_mac[3] = (unsigned char)((group_addr>>16)&0x7f);
    mac_header->dst_mac[4] = (unsigned char)((group_addr>>8)&0xff);
    mac_header->dst_mac[5] = (unsigned char)(group_addr&0xff);
    //Modefine by sammy@2018/8/4 
    //mac_header->data_type  = ZON_IGMP_VLAN_TYPE;

    
    //vlan    Modefine by sammy@2018/8/4
    if(FALSE == ts_igmp_check_vlan(ifp->igmpi_buf, &vlan_num, &igmp_otmv, &igmp_ov, &igmp_iv, &flag_gem)){
        print_err("Error : IGMP check vlan fail!");   
        goto proxy_report_free;
    }
    vlan_size = vlan_num*4;
    if(1 == vlan_num){
        vlan_header = malloc(sizeof(struct vlan_header));
        if (NULL == vlan_header){
            print_err("Error : malloc vlan_header fail!");
            goto proxy_report_free;
        }
        memset(vlan_header, 0x00, sizeof(struct vlan_header));
        //带的单层VLAN也可能是gem
        //ntohs转换是应为short大小端转换储存
        if(TRUE == flag_gem){
            vlan_header->data_type    = ntohs(PON_US_OTAG_DIRECT_TPID);
            vlan_header->data_vlan    = ntohs(igmp_otmv);
            vlan_header->vlan_ip_type = ntohs(ZON_IGMP_IP_TYPE);
        }else{
            vlan_header->data_type    = ntohs(ZON_IGMP_VLAN_TYPE);
            vlan_header->data_vlan    = ntohs(ifp->igmpi_socket);
            vlan_header->vlan_ip_type = ntohs(ZON_IGMP_IP_TYPE);
        }
    }else if(2 == vlan_num){
        vlan_header2 = malloc(sizeof(struct vlan_header2));
        if ( NULL == vlan_header2 ){   
            print_err("Error : malloc vlan_header2 fail!");
            goto proxy_report_free;
        }
        memset(vlan_header2, 0x00, sizeof(struct vlan_header2));

        if(TRUE == flag_gem){
            vlan_header2->data_type = ntohs(PON_US_OTAG_DIRECT_TPID);
            vlan_header2->data_vlan = ntohs(igmp_otmv);
        
            vlan_header2->data_type1 = ntohs(ZON_IGMP_VLAN_TYPE);
            vlan_header2->data_vlan1 = ntohs(igmp_ov);
            
            vlan_header2->vlan_ip_type = ntohs(ZON_IGMP_IP_TYPE);
            
        }else{
            vlan_header2->data_type  = ntohs(ZON_IGMP_VLAN_TYPE);
            vlan_header2->data_vlan  = ntohs(igmp_ov);

            vlan_header2->data_type1 = ntohs(ZON_IGMP_VLAN_TYPE);
            vlan_header2->data_vlan1 = ntohs(igmp_iv);
            
            vlan_header2->vlan_ip_type = ntohs(ZON_IGMP_IP_TYPE);
        }
    }else if(3 == vlan_num){
        vlan_header3 = malloc(sizeof(struct vlan_header3));
        if ( NULL == vlan_header3 ){
            print_err("Error : malloc vlan_header3 fail!");
            goto proxy_report_free;
        }
        memset(vlan_header3, 0x00, sizeof(struct vlan_header3));

        vlan_header3->data_type = ntohs(PON_US_OTAG_DIRECT_TPID);
        vlan_header3->data_vlan = ntohs(igmp_otmv);

        vlan_header3->data_type1 = ntohs(ZON_IGMP_VLAN_TYPE);
        vlan_header3->data_vlan1 = ntohs(igmp_ov);

        vlan_header3->data_type2 = ntohs(ZON_IGMP_VLAN_TYPE);
        vlan_header3->data_vlan2 = ntohs(igmp_iv);

        vlan_header3->vlan_ip_type = ntohs(ZON_IGMP_IP_TYPE);
    
    }
    #ifdef IGMP_MLD_DEBUG 
    print_debug("vlan_num = %d,  igmp_otmv = %d, igmp_ov = %d, igmp_iv = %d, flag_gem = %d"
        ,vlan_num, igmp_otmv, igmp_ov, igmp_iv, flag_gem);
    if(1 == vlan_num)
        ts_igmp_dump_packet(LOG_DEBUG, (uint8*)vlan_header, sizeof(struct vlan_header));
    else if(2 == vlan_num)
        ts_igmp_dump_packet(LOG_DEBUG, (uint8*)vlan_header2, sizeof(struct vlan_header2));
    else if(3 == vlan_num)
        ts_igmp_dump_packet(LOG_DEBUG, (uint8*)vlan_header3, sizeof(struct vlan_header3));
    
    #endif

    //IP头
    ip_header = malloc(sizeof(struct ip));
    if (ip_header == NULL){
        print_err("Error : malloc ip fail!");
        goto proxy_report_free;
    }
    memset(ip_header, 0x00, sizeof(struct ip));
    ip_header->ip_v     = 4;
    ip_header->ip_hl     = sizeof(struct ip)>>2;
    ip_header->ip_tos     = 0;
    srand ((unsigned) time(NULL));
    ip_header->ip_id = ntohs((unsigned short) rand ());
    //ip_header->ip_id    = 0;
    ip_header->ip_off   = ntohs(IP_DF);
    ip_header->ip_ttl   = 64;
    ip_header->ip_p        = ZON_IGMP_PRO_TYPE;
    /* 这儿是配置的host ip地址 */
    if(FALSE == ts_igmp_get_vlan_host_ip(ifp->igmpi_socket, &host_ip)){
        print_err("Error : IGMP proxy get host ip fail!");
        goto proxy_report_free;
    }
    ip_header->ip_src.s_addr = htonl(host_ip);
    if(IGMP_VERSION_3 == igmp_type){
        ip_header->ip_dst.s_addr=ntohl(ZON_IGMP_ALL_ROUTER_V3);
    }else{        
        ip_header->ip_dst.s_addr = group->s_addr;
    }

    #ifdef IGMP_MLD_DEBUG 
    ts_igmp_dump_packet(LOG_DEBUG, (uint8*)ip_header, sizeof(struct ip)); 
    #endif

    switch (igmp_type) {
        /*cannel by sammy@2018/9/8 because not support igmp v1
        case IGMP_VERSION_1:
            igmplen = 8;
            query->igmpq_code = 0;
            break;
        */
        case IGMP_VERSION_2:
            igmplen = 8;
            report_v12 = (igmpr_t *) malloc(sizeof(igmpr_t));
            if (report_v12 == NULL){
                print_err("Error : malloc igmpr_t fail!");
                goto proxy_report_free;
            }
            memset(report_v12, 0x00, sizeof(igmpr_t));
            //report_v12 = (igmpr_t *) pbuf;
            
            report_v12->igmpr_type = IGMP_V2_MEMBERSHIP_REPORT;
            report_v12->igmpr_code = 200;
            report_v12->igmpr_group.s_addr = group->s_addr;
            /* Checksum */
            report_v12->igmpr_cksum = in_cksum((unsigned short*) report_v12, igmplen);
            
            ip_header->ip_len = ntohs(igmplen + sizeof(struct ip));
            ip_header->ip_sum = in_cksum((unsigned short*)ip_header, sizeof(struct ip));

            size = sizeof(struct eth_mac_header)
                + sizeof(vlan_header->data_type)
                + vlan_size
                + sizeof(struct ip) + igmplen;
            
            if(size<64)
                size = 64;
            #ifdef IGMP_MLD_DEBUG 
            ts_igmp_dump_packet(LOG_DEBUG, (uint8*)ip_header, sizeof(struct ip)); 
            ts_igmp_dump_packet(LOG_DEBUG, (uint8*)report_v12, sizeof(igmpr_t));        
            print_debug("size=%d\n", size);//king zhu debugs
            #endif
            
            pbuf = (char *)malloc(size);
            if(NULL == pbuf){                
                print_err("Error : malloc data buff fail!");
                goto proxy_report_free;
            }
            memset(pbuf, 0x00, size);
            psnd = pbuf;
            //拷贝源和目的mac
            memcpy(pbuf, mac_header, sizeof(struct eth_mac_header));
            pbuf += sizeof(struct eth_mac_header);
            //拷贝VLAN
            if(1 == vlan_num){
                memcpy(pbuf, vlan_header, sizeof(struct vlan_header));
                pbuf += sizeof(struct vlan_header);
            }else if(2 == vlan_num){
                memcpy(pbuf, vlan_header2, sizeof(struct vlan_header2));
                pbuf += sizeof(struct vlan_header2);
            }else if(3 == vlan_num){
                memcpy(pbuf, vlan_header3, sizeof(struct vlan_header3));
                pbuf += sizeof(struct vlan_header3);
            }
            
            //拷贝IP头
            memcpy(pbuf, ip_header, sizeof(struct ip));
            pbuf += sizeof(struct ip);
            //拷贝IGMP报文
            memcpy(pbuf, report_v12, igmplen);

            
            break;
        case IGMP_VERSION_3:
            igmplen = 14;
            /* 给igmp V3的report报文申请内存 */
            report_v3 = (igmp_report_t *) malloc(sizeof(igmp_report_t));
            if (NULL== report_v3){
                print_err("Error : malloc igmp_report_t v3 fail!");
                goto proxy_report_free;
            }
            
            memset(report_v3, 0x00, sizeof(igmp_report_t));
            
            report_v3->igmpr_type = IGMP_V3_MEMBERSHIP_REPORT;
            report_v3->igmpr_code = 0;
            report_v3->igmpr_rsv  = 0;
            /* 我们的系统只报告一个igmp组播组 */
            report_v3->igmpr_numgrps = ntohs(1);
            gp = igmp_interface_group_lookup(ifp, *group);
            if (NULL == gp)
                goto proxy_report_free;
            
            #ifdef IGMP_MLD_DEBUG 
            print_debug("gp->igmpg_addr = %x ",gp->igmpg_addr.s_addr);
            print_debug("gp->igmpg_fmode = %d ",gp->igmpg_fmode);
            print_debug("gp->igmpg_version = %d ",gp->igmpg_version);
            print_debug("gp->igmpg_mode = %d ",gp->igmpg_mode);
            ts_igmp_dump_packet(LOG_DEBUG, (uint8*)report_v3, sizeof(igmp_report_t)); 
            #endif
            
            report_v3->igmpr_group[0].igmpg_datalen = 0;
            report_v3->igmpr_group[0].igmpg_group.s_addr = group->s_addr;
            report_v3->igmpr_group[0].igmpg_numsrc = 0;
            i=0;
            
            /* 查找并赋值igmp source IP address */
            /* Change by sammy@2018/8/15
            for (src=gp->igmpg_sources;src;src=(igmp_src_t *)src->igmps_next){
                printf("%s %d",__func__,__LINE__);
                report_v3->igmpr_group[0].igmpg_numsrc++;
                igmpg_sources[i++].s_addr = src->igmps_source.s_addr;
                //report_v3->igmpr_group.igmpg_sources.s_addr = src->igmps_source.s_addr;
            }
            */
                        
            report_v3->igmpr_group[0].igmpg_numsrc = numsrc;
            #ifdef IGMP_MLD_DEBUG 
            print_debug("numsrc = %d ",numsrc);
            print_debug("sources = %p ",sources);
            print_debug("report_v3->igmpr_group[0].igmpg_numsrc = 0x%x ",report_v3->igmpr_group[0].igmpg_numsrc);
            #endif
            for (i=0; i<numsrc; i++){
                //igmpg_sources[i++].s_addr = src->igmps_source.s_addr;
                memcpy(&igmpg_sources[i].s_addr,sources, sizeof(struct in_addr));
                sources++;
                #ifdef IGMP_MLD_DEBUG 
                print_debug("i = %d ",i);
                print_debug("sources = %p ",sources);
                #endif
            }
            

            /* 给结构体中的第一个igmp source IP address赋值*/
            if(report_v3->igmpr_group[0].igmpg_numsrc>=1){
                report_v3->igmpr_group[0].igmpg_sources[0].s_addr = igmpg_sources[0].s_addr;
            }


            
            /*  Change by sammy@2018/9/8
             *  现在暂不支持V3源选择，则加入组播组的时候，proxy上报一个IS_EX(G,{})表示接收所有源
             *  所以numsrc =0
             */
#if 0
            /* 赋值报告类型 */
            switch(gp->igmpg_fmode)
            {
                case 1: /* an IS_IN report */
                    report_v3->igmpr_group[0].igmpg_type = 1;
                    
                    break;
                case 2: /* an IS_EX report */
                    report_v3->igmpr_group[0].igmpg_type = 2;
                    break;
                case 3: /* an TO_IN report */
                    report_v3->igmpr_group[0].igmpg_type = 3;
                    break;
                case 4: /* an TO_EX report */
                    report_v3->igmpr_group[0].igmpg_type = 4;
                    break;
                case 5: /* an ALLOW report */
                    report_v3->igmpr_group[0].igmpg_type = 5;
                    break;
                case 6: /* an BLOCK report */
                    report_v3->igmpr_group[0].igmpg_type = 6;
                    break;
            }
#else   
            report_v3->igmpr_group[0].igmpg_type = 2;
#endif
            #ifdef IGMP_MLD_DEBUG 
            print_debug("gp->igmpg_fmode = %d ",gp->igmpg_fmode);
            print_debug("report_v3->igmpr_group[0].igmpg_type = %02x ",report_v3->igmpr_group[0].igmpg_type);
            ts_igmp_dump_packet(LOG_DEBUG, (uint8*)report_v3, sizeof(igmp_report_t)); 
            #endif
            
            /* 决定V3 report报文的拷贝长度 */
            if(report_v3->igmpr_group[0].igmpg_numsrc == 0){
                igmplen = sizeof(igmp_report_t) - sizeof(struct in_addr);
                size= sizeof(struct eth_mac_header)
                    + sizeof(vlan_header->data_type)
                    + vlan_size
                    + sizeof(struct ip) 
                    + igmplen ;
                #ifdef IGMP_MLD_DEBUG 
                print_debug("size0 = %d",size);
                #endif
            }
            else if(report_v3->igmpr_group[0].igmpg_numsrc <= 1){
                size = sizeof(struct eth_mac_header)
                    + sizeof(vlan_header->data_type)
                    + vlan_size
                    + sizeof(struct ip) 
                    + sizeof(igmp_report_t);
                igmplen = sizeof(igmp_report_t);
                #ifdef IGMP_MLD_DEBUG 
                print_debug("size1 = %d",size);
                #endif
            }else{
                size = sizeof(struct eth_mac_header)
                    + sizeof(vlan_header->data_type)
                    + vlan_size
                    + sizeof(struct ip) 
                    + sizeof(igmp_report_t) 
                    + sizeof(struct in_addr)*(report_v3->igmpr_group[0].igmpg_numsrc-1);
                    igmplen = sizeof(igmp_report_t)
                        + sizeof(struct in_addr)*(report_v3->igmpr_group[0].igmpg_numsrc-1);
                #ifdef IGMP_MLD_DEBUG 
                print_debug("size2 = %d, igmplen =%d, vlan_size =%d, ip len=%d, igmp_report_t =%d"
                    ,size, igmplen, vlan_size, sizeof(struct ip), sizeof(igmp_report_t) );
                #endif
            }
            
            temp = report_v3->igmpr_group[0].igmpg_numsrc;
            //report_v3->igmpr_group[0].igmpg_numsrc = ntohs(temp);
            #ifdef IGMP_MLD_DEBUG 
            print_debug("temp = %04x",temp);
            print_debug("report_v3->igmpr_group[0].igmpg_numsrc = %04x",report_v3->igmpr_group[0].igmpg_numsrc);
            ts_igmp_dump_packet(LOG_DEBUG, (uint8*)report_v3, sizeof(igmp_report_t)); 
            #endif

            if(64 > size)
                size = 64;
            
            
            /* 为了技术report报文的check sum 值 */
            p_datav3 = (char *)malloc(igmplen);
            if(NULL == p_datav3){
                print_err("Error : malloc p_datav3 v3 fail!");
                goto proxy_report_free;
            }
            
            memset(p_datav3, 0x00, igmplen);
            
            ptmp = p_datav3;
            memcpy(p_datav3, report_v3, sizeof(igmp_report_t));
            p_datav3 += sizeof(igmp_report_t);
            if(report_v3->igmpr_group[0].igmpg_numsrc > 1){
                for(i=1; i<report_v3->igmpr_group[0].igmpg_numsrc; i++)
                {
                    memcpy(p_datav3, &igmpg_sources[i].s_addr, sizeof(struct in_addr));
                    p_datav3 += sizeof(struct in_addr);
                }
            }
            
            #ifdef IGMP_MLD_DEBUG 
            ts_igmp_dump_packet(LOG_DEBUG, (uint8*)ptmp, igmplen); 
            #endif
            
            /* Checksum */
            //Change by sammy@2018/8/11
            //report_v3->igmpr_cksum = in_cksum((unsigned short*) ptmp, igmplen);
            temp = in_cksum((unsigned short*) ptmp, igmplen);
            memcpy(ptmp + sizeof(report_v3->igmpr_type) + sizeof(report_v3->igmpr_code),
                &temp , sizeof(report_v3->igmpr_cksum) );

                
            ip_header->ip_len = ntohs(igmplen + sizeof(struct ip));
            ip_header->ip_sum = in_cksum((unsigned short*)ip_header, sizeof(struct ip));

            
            #ifdef IGMP_MLD_DEBUG 
            print_debug("igmplen = %d", igmplen);
            ts_igmp_dump_packet(LOG_DEBUG, (uint8*)ptmp, igmplen); 
            #endif
            
            
            pbuf = (char *)malloc(size);
            if(NULL == pbuf){
                print_err("Error : malloc pbuf v3 fail!");
                goto proxy_report_free;
            }

            memset(pbuf, 0x00, size);
            psnd = pbuf;

            memcpy(pbuf, mac_header, sizeof(struct eth_mac_header));
            pbuf += sizeof(struct eth_mac_header);
            /* Change by sammy@2018/8/11
            memcpy(pbuf, vlan_header, sizeof(struct vlan_header));
            pbuf += sizeof(struct vlan_header);
            */
             //拷贝VLAN
            if(1 == vlan_num){
                memcpy(pbuf, vlan_header, sizeof(struct vlan_header));
                pbuf += sizeof(struct vlan_header);
            }else if(2 == vlan_num){
                memcpy(pbuf, vlan_header2, sizeof(struct vlan_header2));
                pbuf += sizeof(struct vlan_header2);
            }else if(3 == vlan_num){
                memcpy(pbuf, vlan_header3, sizeof(struct vlan_header3));
                pbuf += sizeof(struct vlan_header3);
            }
            
            memcpy(pbuf, ip_header, sizeof(struct ip));
            pbuf += sizeof(struct ip);
            memcpy(pbuf, ptmp, igmplen);
            
            
            #if 0
            query->igmpq_code = ifp->igmpi_qri;
            #if 0
            if (SRSP == TRUE) /*set supress router-side Processing*/
                query->igmpq_misc=(ifp->igmpi_rv | 0x08);
            else
                query->igmpq_misc = ifp->igmpi_rv;
            
            #endif
            query->igmpq_qqi = ifp->igmpi_qi;
            query->igmpq_numsrc = htons(numsrc);
            for (i=0; i<numsrc; i++){
                query->igmpq_sources[i].s_addr = sources[i].s_addr;
            }
            #endif
            break;
        default:
            print_err("unkown igmp version 0x%x\n", ifp->igmpi_version);
            goto proxy_report_free;
    }

    
    #ifdef IGMP_MLD_DEBUG 
    print_debug("socket=%d, size=%d\n", ifp->igmpi_socket, size);//king zhu debugs
    ts_igmp_dump_packet(LOG_DEBUG, psnd, size);
    #endif
    
    
    ts_proxy_send_data(psnd, size, ifp->igmpi_socket, igmp_from);
    
proxy_report_free:    
    
    if (mac_header){
        free(mac_header);
        mac_header = NULL;
    }
    /*Modefine by sammy@2018/8/4
    if (vlan_header){
        free(vlan_header);
        vlan_header = NULL;
    }
    */
    if(NULL != vlan_header){
        free(vlan_header);
        vlan_header = NULL;
    }

    if(NULL != vlan_header2){
        free(vlan_header2);
        vlan_header2= NULL;
    }
    
    if(NULL != vlan_header3){
        free(vlan_header3);
        vlan_header3 = NULL;
    }
    
    if (ip_header){
        free(ip_header);
        ip_header = NULL;
    }
    if (report_v12){
        free(report_v12);
        report_v12 = NULL;
    }
    if (report_v3){
        free(report_v3);
        report_v3 = NULL;
    }
    if (ptmp){
        p_datav3 = ptmp;
        free(p_datav3);
        ptmp = NULL;
        p_datav3 = NULL;
    }
    
    if (psnd){
        pbuf = psnd;
        free(pbuf);
        psnd = NULL;
    }

    return;
}

/*
 * int check_src_set(src,set)
 * check if a source is in a set
 *
 */
int check_src_set (
        struct in_addr src,
        igmp_src_t *set)
{
    igmp_src_t *sr;
    for (sr=set;sr;sr=(igmp_src_t *)sr->igmps_next){
        if (sr->igmps_source.s_addr == src.s_addr)
            return TRUE;
    }
    return FALSE;
}
/*
 * int check_src (
 *    struct in_addr src,
 *      struct in_addr *sources,    
 *    int numsrc)    
 */        
int check_src (     
        struct in_addr src, 
        struct in_addr *sources, int numsrc)
{
    int i;
    for (i=0;i< numsrc; i++){
        if (src.s_addr == sources[i].s_addr)
            return TRUE;
    }
    return FALSE;
}

/*
 * void igmp_group_handle_allow
 * handle an allow report for a group
 *
 */

/* 
ALLOW：表示在现有状态的基础上，还希望从某些组播源接收数据。
如果当前的对应关系为INCLUDE，则向现有组播源列表中添加这些组播源；
如果当前的对应关系为EXCLUDE，则从现有的组播源列表中删除这些组播源
*/
void igmp_group_handle_allow(
            igmp_router_t *router,
            igmp_interface_t *ifp,
            igmp_group_t *gp,
            int numsrc,
            struct in_addr *sources)
{
    igmp_src_t *src;
    int i,num;
    struct in_addr set_src[MAX_ADDRS];
    igmp_group_t *gp1;
    membership_db* member;

    /* state INCLUDE(A+B)*/
    for (i=0;i<numsrc;i++) {
          src=igmp_group_src_add(gp,sources[i]);
          #if 0
          if (ifp->igmpi_addr.s_addr == upstream)
             k_proxy_chg_mfc(router->igmprt_socket,sources[i].s_addr,gp->igmpg_addr.s_addr,ifp->igmpi_index,forward_upstream);
          else
             k_proxy_chg_mfc(router->igmprt_socket,sources[i].s_addr,gp->igmpg_addr.s_addr,ifp->igmpi_index,1);
          #endif
    }

    /* (B) = GMI */
    num =0;
    gp1 = gp;
    for (src=gp->igmpg_sources;src;src=(igmp_src_t *)src->igmps_next){
      if (check_src(src->igmps_source,sources,numsrc) == TRUE){
				src->igmps_timer = IGMP_GMI;
        src->igmps_fstate= FALSE;
      }
      set_src[num].s_addr = src->igmps_source.s_addr;
      num = num+1;
    }
    gp = gp1;
    member = (membership_db*)update_multi(router,gp->igmpg_addr,gp->igmpg_fmode,num,set_src);         
    #if 0
    if (ifp->igmpi_addr.s_addr != upstream){
      member = (membership_db*)update_multi(router,gp->igmpg_addr,gp->igmpg_fmode,num,set_src);         
      set_source_filter(router,gp,upstream,member->membership.fmode,member->membership.numsources,member->membership.sources);
    }
    #endif
}

/*
 * void igmp_group_handle_block
 * handle a block report for a group
 *
 */
/* 
BLOCK：表示在现有状态的基础上，不再希望从某些组播源接收组播数据。
如果当前的对应关系为INCLUDE，则从现有的组播源列表中删除这些组播源；
如果当前的对应关系为EXCLUDE，则向现有组播源列表中添加这些组播源
*/
void igmp_group_handle_block(
            igmp_router_t *router,
            igmp_interface_t *ifp,
            igmp_group_t *gp,
            int numsrc,
            struct in_addr *sources)
{
    igmp_src_t *sr,*old_src_set;
    struct in_addr set_src[MAX_ADDRS];
    int i,num;
    igmp_group_t *gp1;
    membership_db* member;

    old_src_set = gp->igmpg_sources;
    if (gp->igmpg_fmode ==IGMP_FMODE_INCLUDE){
        /* send Q(G,A*B) */
        num=0;
        gp1=gp;
        for (sr=gp->igmpg_sources;sr;sr=(igmp_src_t *)sr->igmps_next){
              if ((check_src_set(sr->igmps_source,old_src_set) == TRUE)&& (check_src(sr->igmps_source,sources,numsrc) == TRUE)){
                 set_src[num].s_addr = sr->igmps_source.s_addr;
                num = num+1;
             }
        }
        send_group_src_specific_q(router,ifp,gp,set_src,num);
        gp=gp1;

        num=0;
        gp1=gp;
        for (sr=gp->igmpg_sources;sr;sr=(igmp_src_t *)sr->igmps_next){
               if (check_src_set(sr->igmps_source,old_src_set) == TRUE) {
               set_src[num].s_addr=sr->igmps_source.s_addr;
               num = num+1;
            }
        }
        gp=gp1;
        
        member = (membership_db*)update_multi(router,gp->igmpg_addr,gp->igmpg_fmode,num,set_src);         
        #if 0
        if (ifp->igmpi_addr.s_addr != upstream){
              member = (membership_db*)update_multi(router,gp->igmpg_addr,gp->igmpg_fmode,num,set_src);         
              set_source_filter(router,gp,upstream,member->membership.fmode,member->membership.numsources,member->membership.sources);
        }        
        #endif

    }else{
      /* EXCLUDE MODE*/
          /* add source to group source table*/
          for (i=0;i<numsrc;i++){
            sr=igmp_group_src_add(gp,sources[i]);
            /*(A-X-Y)=group_timer*/
            if ((check_src_set(sr->igmps_source,old_src_set) == FALSE) && (check_src(sr->igmps_source,sources,numsrc) == TRUE)){
                  sr->igmps_timer= gp->igmpg_timer;
                sr->igmps_fstate = FALSE;
            }
        }
        /* send Q(G,A-Y) */
        num=0;
        gp1=gp;
        for (sr=gp->igmpg_sources;sr;sr=(igmp_src_t *)sr->igmps_next){
            if ((check_src(sr->igmps_source,sources,numsrc) == TRUE) && (sr->igmps_timer == 0)){
                 set_src[num].s_addr=sr->igmps_source.s_addr;
                 num = num+1;
              }
        }
        gp=gp1;
        send_group_src_specific_q(router,ifp,gp,set_src,num);    

        num=0;
        gp1=gp;
        for (sr=gp->igmpg_sources;sr;sr=(igmp_src_t *)sr->igmps_next){
              if (check_src_set(sr->igmps_source,old_src_set) == TRUE) {
                set_src[num].s_addr=sr->igmps_source.s_addr;
                num = num+1;
              }
        }
        gp=gp1;
        
        member = (membership_db*)update_multi(router,gp->igmpg_addr,gp->igmpg_fmode,num,set_src);         
        #if 0
        if (ifp->igmpi_addr.s_addr != upstream){
          member = (membership_db*)update_multi(router,gp->igmpg_addr,gp->igmpg_fmode,num,set_src);         
          set_source_filter(router,gp,upstream,member->membership.fmode,member->membership.numsources,member->membership.sources);
        }            
        #endif
    }
}

/*
 * void igmp_group_toex()
 * Handle a to_ex{} report for a group
 */
/* 
TO_EX：表示组播组和组播源列表之间的过滤模式由INCLUDE转变为EXCLUDE
*/
void igmp_group_handle_toex(
                igmp_router_t *router,
                igmp_interface_t *ifp,
                igmp_group_t *gp,
                int numsrc,
                struct in_addr *sources)
{
        igmp_src_t *src,*sr,*old_src_set;
    struct in_addr set_src[MAX_ADDRS];
    igmp_group_t *gp1;
    int i,num;
    membership_db* member;

    old_src_set=(igmp_src_t *)gp->igmpg_sources;
    if (gp->igmpg_fmode = IGMP_FMODE_INCLUDE){
      for(i=0;i<numsrc;i++){
        src=igmp_group_src_add(gp,sources[i]);
        if ((check_src_set(src->igmps_source,old_src_set) == FALSE) && check_src(src->igmps_source,sources,numsrc) == TRUE) {
          src->igmps_timer=0;
            }
        if ((check_src_set(src->igmps_source,old_src_set) == TRUE) && check_src(src->igmps_source,sources,numsrc) == FALSE){
          igmp_src_cleanup(gp,src);
          //k_proxy_del_mfc (router->igmprt_socket, src->igmps_source.s_addr, gp->igmpg_addr.s_addr);
        }        
      }
    }else{ /*EXCLUDE filter mode*/
      for (i=0;i<numsrc;i++){
        src=igmp_group_src_add(gp,sources[i]);
        /*(A-X-Y)=group timer*/
        if ((check_src_set(src->igmps_source,old_src_set) == FALSE) && (check_src(src->igmps_source,sources,numsrc) == TRUE)){
          src->igmps_timer= gp->igmpg_timer;
          src->igmps_fstate = FALSE;
         }
        /*delete( X-A) delete (Y-A)*/
        if ((check_src(src->igmps_source,sources,numsrc) == FALSE) && (check_src_set(src->igmps_source,old_src_set) == TRUE)){
              igmp_src_cleanup(gp,src);
            //k_proxy_del_mfc (router->igmprt_socket, src->igmps_source.s_addr, gp->igmpg_addr.s_addr);
         }
      }
    }
    /*group timer = GMI*/  
		src->igmps_timer = IGMP_GMI;
    /*send querry Q(G,A-Y) or A*B */
    num=0;
    gp1=gp;
    for (sr=gp->igmpg_sources;sr!=NULL;sr=(igmp_src_t *)sr->igmps_next){
      if (sr->igmps_timer > 0) {
        set_src[num].s_addr=sr->igmps_source.s_addr;
        num = num+1;
      }
    }
    gp=gp1;
    send_group_src_specific_q(router,ifp,gp,set_src,num);
    /* group filter mode : EXCLUDE*/ 
    gp->igmpg_fmode = IGMP_FMODE_EXCLUDE;

    member = (membership_db*)update_multi(router,gp->igmpg_addr,gp->igmpg_fmode,num,set_src);         
    #if 0
    if (ifp->igmpi_addr.s_addr != upstream){
      member = (membership_db*)update_multi(router,gp->igmpg_addr,gp->igmpg_fmode,num,set_src);         
      set_source_filter(router,gp,upstream,member->membership.fmode,member->membership.numsources,member->membership.sources);
    }        
    #endif

}


/* 
 * void igmp_group_toin()
 * handle to_in{} report for a group
 */
/* 
TO_IN：表示组播组和组播源列表之间的过滤模式由EXCLUDE转变为INCLUDE
*/
void igmp_group_handle_toin(
                igmp_router_t *router,
                igmp_interface_t *ifp,
                igmp_group_t *gp,
                int numsrc,
                struct in_addr *sources)
{
    igmp_src_t *src,*old_src_set,*sr;
    struct in_addr set_src[MAX_ADDRS];
    int i,num;
    igmp_group_t *gp1;
    membership_db* member;

    old_src_set=(igmp_src_t *)gp->igmpg_sources;
    for (i=0;i<numsrc;i++){
        src=igmp_group_src_add(gp,sources[i]);
          if(NULL == src){
            return;
        }
        
        /* 
                GMI(Group Membership Interval) 设置老化定时器的初始值。
                当端口收到Report 时，GMI = ((Robustness Variable)*( Query Interval)) + (Query
            Response Interval)。更新老化定时器值为GMI 值。
            当端口收到Leave 报文时，GMI = (robust-value*lastmember-queryinterval) 。
            如果老化定时器的剩余值大于GMI，则更新老化定时器值为GMI 值。
        */
        /*(B) = GMI*/
        if ((check_src(src->igmps_source,sources,numsrc) == TRUE) 
            && (check_src_set(src->igmps_source,old_src_set) == FALSE)){

						src->igmps_timer = IGMP_GMI;
            src->igmps_fstate = FALSE;
            
            /* 在这儿，如果是上行收到的，则要foward一份到其它的端口 */
            /* 如果不是上行收到的，则要为这个组播建立一条路由 */
            #if 0
            if (ifp->igmpi_addr.s_addr == upstream){
               k_proxy_chg_mfc(router->igmprt_socket
                       , sources[i].s_addr
                       , gp->igmpg_addr.s_addr
                       , ifp->igmpi_index
                       , forward_upstream);
            }
            else{
                   k_proxy_chg_mfc(router->igmprt_socket
                    , sources[i].s_addr
                    , gp->igmpg_addr.s_addr
                    , ifp->igmpi_index
                    , 1);
            }
            #endif
        }
    }
    
      if (gp->igmpg_fmode == IGMP_FMODE_INCLUDE){
    /* 如果在下面的查找中，这个组的source已经存在，
            则吧这个饭在specify查询的链表下 */
    /*send querry Q(G,A-B)*/
    gp1=gp;
    num=0;
    for (sr=gp->igmpg_sources;sr;sr=(igmp_src_t *)sr->igmps_next){
          if ((check_src(sr->igmps_source,sources,numsrc) == FALSE) 
            && (check_src_set(sr->igmps_source,old_src_set) == TRUE )){
            set_src[num].s_addr=sr->igmps_source.s_addr;
            num = num+1;
          }
    }
    gp =gp1;
    send_group_src_specific_q(router,ifp,gp,set_src,num);
    gp->igmpg_fmode=IGMP_FMODE_INCLUDE;

    gp1=gp;
    num = 0;
    for (sr=gp->igmpg_sources;sr;sr=(igmp_src_t *)sr->igmps_next){
        set_src[num].s_addr=sr->igmps_source.s_addr;
        num = num+1;     
    }
    gp = gp1;

    member = (membership_db*)update_multi(router,gp->igmpg_addr,gp->igmpg_fmode,num,set_src);         
    #if 0
    if (ifp->igmpi_addr.s_addr != upstream){
    member = (membership_db*)update_multi(router,gp->igmpg_addr,gp->igmpg_fmode,num,set_src);         
    set_source_filter(router,gp,upstream,member->membership.fmode,member->membership.numsources,member->membership.sources);
      }        
    #endif
      
    }else{
        /*send Q(G,X-A)*/
        gp1=gp;
        num = 0;
        for (sr=gp->igmpg_sources;sr;sr=(igmp_src_t *)sr->igmps_next){
              if ((check_src(sr->igmps_source,sources,numsrc) == FALSE) 
                && (check_src_set(sr->igmps_source,old_src_set) == TRUE ) 
                && (sr->igmps_timer > 0)){
                set_src[num].s_addr=sr->igmps_source.s_addr;
                num = num+1;
              }      
        }
        gp=gp1;
        send_group_src_specific_q(router,ifp,gp,set_src,num);
        /*send Q(G)*/
        send_group_specific_query(router,ifp,gp);
        gp->igmpg_fmode=IGMP_FMODE_EXCLUDE;  

        gp1 = gp;
        num = 0;
        for (sr=gp->igmpg_sources;sr; sr=(igmp_src_t *)sr->igmps_next){
        set_src[num].s_addr=sr->igmps_source.s_addr;
        num = num+1;
    }
    gp = gp1;

    member = (membership_db*)update_multi(router
        , gp->igmpg_addr
        , gp->igmpg_fmode
        , num,set_src);         
    #if 0
    if (ifp->igmpi_addr.s_addr != upstream){
        member = (membership_db*)update_multi(router
            , gp->igmpg_addr
            , gp->igmpg_fmode
            , num,set_src);         
        set_source_filter(router
            , gp
            , upstream
            , member->membership.fmode
            , member->membership.numsources
            , member->membership.sources);
        }            
    #endif
      }
}
  
/*
 * void igmp_group_handle_isex()
 *
 * Handle a is_ex{A} report for a group 
 * the report have only one source
 */
 /* 
IS_EX：表示组播组和组播源列表之间的过滤模式为EXCLUDE，
即只接收从制定组播源列表之外发往该组播组的组播数据
*/
void
igmp_group_handle_isex(
        igmp_router_t* router,
    igmp_interface_t* ifp,
    igmp_group_t* gp,
    int numsrc,
    struct in_addr *sources)
{
    igmp_src_t *src,*sr,*old_src_set;
    int i;
    membership_db* member;
    unsigned long igmp_upstream;
    unsigned short vlan_id;

    /* Reset timer */
    /* ifp->igmpi_qi = GMI : GMI = (RBV * QI) + QRI */

		gp->igmpg_timer = IGMP_GMI;
    
    /* Do the v3 logic */
    old_src_set=gp->igmpg_sources;
    #ifdef IGMP_MLD_DEBUG 
    zon_igmp_debug(LOG_DEBUG, "%s %d gp->igmpg_fmode=%d\n"
        , __func__, __LINE__, gp->igmpg_fmode);
    #endif
    if (gp->igmpg_fmode == IGMP_FMODE_EXCLUDE) {
          /* $6.4.1: State = Excl(X,Y), Report = IS_EX(A) */
          for (i=0;i < numsrc;i++){
            src=igmp_group_src_add(gp,sources[i]);
            /* (A-X-Y) = GMI */
            if ((check_src_set(src->igmps_source,old_src_set) == FALSE) 
                && (check_src(src->igmps_source,sources,numsrc) == TRUE)){
                  src->igmps_timer = IGMP_GMI;
                  src->igmps_fstate = FALSE;
            }else{
                  /* delete ( X-A)  delete (Y-A) */
                  if ((check_src(src->igmps_source,sources,numsrc) == FALSE) 
                    && (check_src_set(src->igmps_source,old_src_set) == TRUE)){
                        igmp_src_cleanup(gp,sr);
                        //k_proxy_del_mfc (router->igmprt_socket, sr->igmps_source.s_addr, gp->igmpg_addr.s_addr);
                  }
            }
          }      
    }
    else {
          /* $6.4.1: State = Incl(X,Y), Report = IS_EX(A) */
          for (i=0;i< numsrc; i++){
            src=igmp_group_src_add(gp,sources[i]);
            if(NULL != src){//added the line by king zhu, 20130106
                if ((check_src_set(src->igmps_source,old_src_set) == FALSE) 
                    && (check_src(src->igmps_source,sources,numsrc) == TRUE)){  
                      /*(B-A) = 0*/
                      src->igmps_timer = 0;
                }else{
                      if ((check_src(src->igmps_source,sources,numsrc) == FALSE) 
                        && (check_src_set(src->igmps_source,old_src_set) == TRUE)){ 
                        /* delete (A-B)*/
                        igmp_src_cleanup(gp,src);
                        //k_proxy_del_mfc (router->igmprt_socket, src->igmps_source.s_addr, gp->igmpg_addr.s_addr);
                      } 
                }
            }
          }
    }
    gp->igmpg_fmode = IGMP_FMODE_EXCLUDE;

    
    //Cannel by sammy@2018/9/6 because v3 source filtering not support now 
    /* 记录是那些igmp组播源加入了这个组 */
    //member = (membership_db*)update_multi(router,gp->igmpg_addr,gp->igmpg_fmode,numsrc,sources);         
    
    #if 0
    //modified by king zhu, 20130106
    //notes by king zhu，这里要决定这个interface的s_addr是不是上联口的ip，如果不是，
    //要在上联口，在我们的系统中是BCM56334中建立一个组播的路由表
    vlan_id = ifp->igmpi_socket;
    igmp_upstream = zon_igmprt_upstreamaddr_lookup_by_vlan(router, vlan_id);
    
    if (ifp->igmpi_addr.s_addr != igmp_upstream){
      member = (membership_db*)update_multi(router,gp->igmpg_addr,gp->igmpg_fmode,numsrc,sources);         
      set_source_filter(router,gp,igmp_upstream,member->membership.fmode,member->membership.numsources,member->membership.sources);
    }            
    #endif
    #if 0
    if (ifp->igmpi_addr.s_addr != upstream){
      member = (membership_db*)update_multi(router,gp->igmpg_addr,gp->igmpg_fmode,numsrc,sources);         
      set_source_filter(router,gp,upstream,member->membership.fmode,member->membership.numsources,member->membership.sources);
    }            
    #endif
}

/*
 * void igmp_group_handle_isin()
 *
 * Handle a is_in{A} report for a group 
 * the report have only one source
 */
 /* 
 IS_IN：表示组播组和组播源列表之间的过滤模式为INCLUDE，
 即只接收从制定组播源列表发往该组播组的组播数据
 */
void
igmp_group_handle_isin(
    igmp_router_t* router,
    igmp_interface_t* ifp,
    igmp_group_t* gp,
    int numsrc,
    struct in_addr *sources)
{
    igmp_src_t *src,*sr; 
    struct in_addr *source;
    struct in_addr set_src[MAX_ADDRS];
    int i,num;
    igmp_group_t *gp1;
    membership_db* member;

    if(NULL == router || NULL == ifp || NULL == gp) return;
    
    /* Do the v3 logic */
    for (i=0;i < numsrc;i++){
        /*(A) = GMI*/
        src=igmp_group_src_add(gp,sources[i]);
        if (check_src(src->igmps_source,sources,numsrc) == TRUE){
            /* check_src函数是检查现在的列表中是否已经存在这个source IP 
                    , 如果存在则将timer重新赋值，另外将foward state赋为0 */
            src->igmps_timer = IGMP_GMI;
            src->igmps_fstate = FALSE;
            /* 这里需要将消息forward到上行接口??? */

            #if 0
            /* 在这儿我们是收不到上行来的report V3报文的
                        在这儿，我们的主要工作是要将组播路由设置到BCM56334中
                        ，另外，要不相应的端口加入这个组播组
                        ，另外，要将相应的ONU的端口进行设置 */
            zon_k_proxy_chg_mfc(router->igmprt_socket
                    , sources[i].s_addr
                    , gp->igmpg_addr.s_addr
                    , ifp->igmpi_index
                    , ifp->igmpi_from);
            #endif
            #if 0
            if (ifp->igmpi_addr.s_addr == upstream){
                k_proxy_chg_mfc(router->igmprt_socket,sources[i].s_addr,gp->igmpg_addr.s_addr,ifp->igmpi_index,forward_upstream);
            }
            else{
                k_proxy_chg_mfc(router->igmprt_socket,sources[i].s_addr,gp->igmpg_addr.s_addr,ifp->igmpi_index,1);
            }
            #endif
      }
    } 
    num=0;
    gp1=gp;
    for (sr=gp->igmpg_sources;sr;sr=(igmp_src_t *)sr->igmps_next){
      set_src[num].s_addr=sr->igmps_source.s_addr;
      num = num+1;
    }
    gp=gp1;    
    if (gp->igmpg_fmode == IGMP_FMODE_EXCLUDE) {
      /* $6.4.1: State = Excl(X,Y), Report = IS_IN(A) */
      gp->igmpg_fmode = IGMP_FMODE_EXCLUDE;
      
      //Cannel by sammy@2018/9/6 because v3 source filtering not support now 
      //member = (membership_db*)update_multi(router,gp->igmpg_addr,gp->igmpg_fmode,num,set_src);         
      #if 0
      if (ifp->igmpi_addr.s_addr != upstream){
        member = (membership_db*)update_multi(router,gp->igmpg_addr,gp->igmpg_fmode,num,set_src);         
        set_source_filter(router,gp,upstream,member->membership.fmode,member->membership.numsources,member->membership.sources);
      }          
      #endif
    }
    else {
      /* $6.4.1: State = Incl(A), Report = IS_IN(B) */
      gp->igmpg_fmode = IGMP_FMODE_INCLUDE;

    
      //Cannel by sammy@2018/9/6 because v3 source filtering not support now 
      //member = (membership_db*)update_multi(router,gp->igmpg_addr,gp->igmpg_fmode,num,set_src);         
      #if 0
      if (ifp->igmpi_addr.s_addr != upstream){      
        member = (membership_db*)update_multi(router,gp->igmpg_addr,gp->igmpg_fmode,num,set_src);         
        set_source_filter(router,gp,upstream,member->membership.fmode,member->membership.numsources,member->membership.sources);
      }        
      #endif
    }
}

/***************************************************************************/
/*                                       */
/*               Timer management routines                          */
/************************************************************************* */

/*
 * void igmprt_timer_querier(igmp_interface_t *ifp)
 * handle the other querier timer
 *
 */
 /* notes by king zhu, 这个函数是当现有的子网中现有的路由器在收到新路由器的
      General Query消息后，就检查源地址。如果它自身的IP地址更小，就继续发送查询 */
void igmprt_timer_querier(igmp_interface_t *ifp)
{
    if(NULL == ifp) return;
    /* 20130119, 在我们的EPON系统中，这个总是查询器 */
    ifp->igmpi_isquerier == TRUE;
    return;
    
    #if 0
    if (ifp->igmpi_oqp > 0)
        --ifp->igmpi_oqp;
    if (ifp->igmpi_oqp == 0)
        ifp->igmpi_isquerier == TRUE;
    return;
    #endif
}
/*
 * void igmprt_timer_group(igmp_router_t* router, igmp_interface_t *ifp)
 *
 * handle the  groups timers for this router
 *
 */
 /* 处理igmp group timer的函数 */
void igmprt_timer_group(igmp_router_t* router,igmp_interface_t *ifp, int igmp_mode)
{
    igmp_group_t *gp = NULL;
    igmp_src_t   *src = NULL;
    int delete_gr;
    int flag;
    struct ip_mreq mreq;
    igmp_interface_t* upstream_interface = NULL;
    struct in_addr up;
    igmp_router_t* igmprt = NULL;
    igmp_interface_t *ifp1 = NULL;
    int rv;
    //Add by sammy@2018/8/15
    unsigned int igmp_from  = 0;

    if(NULL == ifp || NULL == router) 
        return;

    for(gp=ifp->igmpi_groups;gp;gp=gp->igmpg_next){
      /*decrement group timer*/
      if(gp->igmpg_timer > 0)
        --gp->igmpg_timer;
			
      if(gp->igmpg_suppresser_timer>0)
          gp->igmpg_suppresser_timer=0;
      
      /*handle group timer*/
      if(gp->igmpg_fmode == IGMP_FMODE_EXCLUDE){
        if(gp->igmpg_timer == 0){        
          /* no more listeners to group */
          delete_gr = TRUE;
          for (src=gp->igmpg_sources;src;src=(igmp_src_t *)src->igmps_next){
            if (src->igmps_timer > 0){
              delete_gr = FALSE;
            }else{
                /* 在这儿将所有的组播源的IP删除,
                并且要将switch的组播路由删除*/
                /* 并且要求发送一个leave报文(V2)，或者Exclude的V3 report报文到上行接口 */
              igmp_src_cleanup(gp,src);
              #if 0
              k_proxy_del_mfc (router->igmprt_socket
                  , src->igmps_source.s_addr, gp->igmpg_addr.s_addr);
              #endif
            }

          }

		      if (delete_gr == TRUE){
		          //igmprt = router;
		          //added by king zhu, 20130701, only proxy needs send the query message
		          if(IGMP_MODE_PROXY == igmp_mode){
		              igmp_from = IGMP_FROM_DOWN<<24;
		              ts_igmprt_timer_snd_leave(router
		                  , ifp
		                  , &gp->igmpg_addr
		                  , NULL, 0, ifp->igmpi_version, igmp_from);
		          }   
		          
		          rv = ts_igmp_pon_leave(gp, ifp->igmpi_socket);
		          if(0 != rv){
		              print_err("Error: IGMP timer out,PON port leave group fail!\n");
		          }

		          //usleep(1000);
		          /* 在这，由于这个下行的组播组成员没有了，将要删除这个组播组 */
		          rv = ts_bcm_igmp_group_ge_port_del(ntohl(gp->igmpg_addr.s_addr), ifp->igmpi_socket);
		          if(0 != rv){
		              print_err("Erroe : IGMP timer out,GE port leave group fail!!");
		          }

		          /*all source timers expired*/
		          //LOG((LOG_DEBUG,"all source timer expired delete group\n"));
		          //usleep(1000);
		          
		          //zon_igmp_rep_cleanup(gp,rep,igmp_from);
		          igmp_group_cleanup(ifp,gp);

		          #if 0
		          ts_igmprt_snd_leave(router
		              , ifp
		              , gp->igmpg_addr
		              , NULL, 0, IGMP_VERSION_2, IGMP_FROM_DOWN);
		          #endif
		          
		          #if 0
		          /*deleate group from the set of groups of upstream interface if all downstream memberships are down*/
		          flag = TRUE;
		            for (ifp1 = router->igmprt_interfaces
		              ; ifp1; ifp1 = ifp1->igmpi_next)
		              if ((igmp_interface_group_lookup(ifp1,gp->igmpg_addr) != NULL) 
		                  && (ifp1->igmpi_addr.s_addr != upstream)){
		                    flag = FALSE;
		                }
		              
		                if (flag == TRUE) {
		                  mreq.imr_multiaddr.s_addr=gp->igmpg_addr.s_addr;
		                  mreq.imr_interface.s_addr=upstream;
		              if (VALID_ADDR(mreq.imr_multiaddr)) {
		                    up.s_addr = upstream;
		                    upstream_interface = igmprt_interface_lookup(router,up);
		                    if (igmp_interface_group_lookup(upstream_interface,mreq.imr_multiaddr) != NULL) 
		                  {
		                      if (setsockopt(router->igmprt_up_socket, IPPROTO_IP, IP_DROP_MEMBERSHIP
		                          , (void *) &mreq, sizeof(mreq)) < 0) { 
		                          perror("setsockopt - IP_DROP_MEMBERSHIP");
		                          exit(1);
		                      }
		                    }
		              } 
		            }
		          #endif
		            //router = igmprt;
		      }else{
	          /*switch to INCLUDE filter-mode with source list = sources with timer running*/
	          gp->igmpg_fmode = IGMP_FMODE_INCLUDE;
		      } 
		    }              
      }
   }
}
      
/*
 * void igmprt_timer_source(igmp_router_t* router, igmp_interface_t *ifp)
 *
 * handle source timers
 */
void igmprt_timer_source (igmp_router_t* router,igmp_interface_t *ifp)
{
    igmp_group_t *gp;
    igmp_src_t   *src;
    int flag;
    struct ip_mreq mreq;
    igmp_interface_t* upstream_interface;
    struct in_addr up;
    igmp_router_t* igmprt;
    igmp_interface_t *ifp1;

  if(NULL == ifp || NULL == router) 
    return;

    for (gp=ifp->igmpi_groups;gp;gp=gp->igmpg_next){
        for (src=gp->igmpg_sources;src;src=(igmp_src_t *)src->igmps_next){
        
        /*decrement source timer*/
        if (src->igmps_timer > 0){
            --src->igmps_timer;
        }
      
        /*handle source timer*/
        switch(gp->igmpg_fmode){
              case IGMP_FMODE_INCLUDE:
                if (src->igmps_timer > 0 ){
                    /* suggest to forward traffic from source */
                    /* TO DO: add a flag to the source record*/    
                      if (src->igmps_fstate == FALSE){
                        src->igmps_fstate= TRUE;
                        printf("forward traffic from source: %s\n",inet_ntoa(src->igmps_source));
                        /*tell the kernel to forward traffic from this source */
                        //k_proxy_chg_mfc(router->igmprt_socket,src->igmps_source.s_addr,gp->igmpg_addr.s_addr,ifp->igmpi_index,1);
                        /* 在这儿要求Switch将igmp gourp建立好
                            ，并将相应的GE/PON/ONU相应的设置好 */
                        
                        /* 在这需要将Report消息给上层接口吗??? */
                      }
                }else {
                      if (src->igmps_timer == 0){
                        /*suggest to stop forwarding traffic from source*/
                        if (src->igmps_fstate == TRUE){
                              src->igmps_fstate = FALSE;
                              printf("stop forwarding traffic from source, timer = 0: %s\n",inet_ntoa(src->igmps_source));
                              /*tell the kernel to stop forwarding traffic from this source*/
                              //k_proxy_chg_mfc(router->igmprt_socket,src->igmps_source.s_addr,gp->igmpg_addr.s_addr,ifp->igmpi_index,0);
                            /* 在这儿要求Switch将igmp gourp中的某个igmp的IP源地址过滤掉
                                            ，并将相应的GE/PON/ONU相应的设置好 */
                        }
                        igmp_src_cleanup(gp,src);
                        k_proxy_del_mfc (router->igmprt_socket, src->igmps_source.s_addr, gp->igmpg_addr.s_addr);
                        if (gp->igmpg_sources == NULL) {        
                        /*delete group*/
                        igmp_group_cleanup(ifp,gp);

                        igmprt = router;
                        /*deleate group from the set of groups of upstream interface if all downstream memberships are down*/
                        flag = TRUE;
                        for (ifp1 = igmprt->igmprt_interfaces; ifp1; ifp1 = ifp1->igmpi_next)
                        if ((igmp_interface_group_lookup(ifp1,gp->igmpg_addr) != NULL) 
                            && (ifp1->igmpi_addr.s_addr != upstream))
                              flag = FALSE;
                        
                          if (flag == TRUE) {
                            mreq.imr_multiaddr.s_addr=gp->igmpg_addr.s_addr;
                            mreq.imr_interface.s_addr=upstream;
                            
                            if (VALID_ADDR(mreq.imr_multiaddr)) {
                                  up.s_addr = upstream;
                                  upstream_interface = igmprt_interface_lookup(router,up);
                                  if (igmp_interface_group_lookup(upstream_interface,mreq.imr_multiaddr) != NULL) {
                                    if (setsockopt(router->igmprt_up_socket, IPPROTO_IP, IP_DROP_MEMBERSHIP, (void *) &mreq, sizeof(mreq)) < 0) { 
                                          perror("setsockopt - IP_DROP_MEMBERSHIP");
                                          exit(1);
                                    }
                                  }
                            }
                          }
                      router = igmprt;
                    }                                    
                  }
            }    
                
            if (gp->igmpg_sources == NULL)/*TODO: (*,G) state source addr = ADRESSE_NONE*/
                  printf("not forward source\n");
        break;
          case IGMP_FMODE_EXCLUDE:
            if (src->igmps_timer > 0 ){
                  if (src->igmps_fstate == FALSE){    
                    src->igmps_fstate = TRUE;
                    printf("suggest to forward traffic from src: %s\n",inet_ntoa(src->igmps_source));
                    /*tell the kernel to forward traffic from this source */
                    k_proxy_chg_mfc(router->igmprt_socket,src->igmps_source.s_addr,gp->igmpg_addr.s_addr,ifp->igmpi_index,1);
                  }    
            }
            else{
                  if (src->igmps_timer == 0){
                    if (src->igmps_fstate == TRUE){
                          src->igmps_fstate = FALSE;
                          printf("not forward traffic from src: %s\n",inet_ntoa(src->igmps_source));
                          /*tell the kernel to stop forwarding traffic from this source*/
                          k_proxy_chg_mfc(router->igmprt_socket,src->igmps_source.s_addr,gp->igmpg_addr.s_addr,ifp->igmpi_index,0);    
                    }
                  }
                  if (gp->igmpg_sources == NULL)/*TODO: (*,G) state source addr = ADRESSE_NONE*/
                    printf("forward traffic from all sources\n");    

                break;
            }
          }
    }
    }
}

/*****************************************************************************
 *
 *                   Querry Routines
 *
 *****************************************************************************/
/*
 * sch_query_t * igmp_sch_create ( struct in_addr gp)
 * create a new scheduled entry
 */
sch_query_t *igmp_sch_create( struct in_addr gp)
{
    sch_query_t *sh;
    if (sh=(sch_query_t *)malloc(sizeof(*sh))){
        sh->gp_addr.s_addr = gp.s_addr;
        sh->sch_next = NULL;
    }
    return sh;    
}
/*
 * void sch_group_specq_add(router,ifp,gp,sources,numsrc)
 * add a scheduled query entry
 */
void sch_group_specq_add(
        igmp_interface_t *ifp,
        struct in_addr gp,
        struct in_addr *sources,
        int numsrc)
{
    sch_query_t* sch;
    int i;
    if (numsrc != 0){
     if (sources == NULL) {
            print_debug("Error: sources is NULL while numsrc = %d\n", numsrc);
            return 0;
        }

    /*create the schedule entry*/
    sch=igmp_sch_create(gp);
    /*set the retransmissions number*/
    sch->igmp_retnum = IGMP_DEF_RV - 1;
    sch->numsrc = numsrc;
    for (i=0;i<numsrc;i++)
        sch->sources[i].s_addr = sources[i].s_addr;
    sch->sch_next = (sch_query_t *)ifp->sch_group_query;
    ifp->sch_group_query = sch;
    }else
        return;
}
        

/*
 * void igmprt_membership_query()
 *
 * Send a membership query on the specified interface, to the specified group.
 * Include sources if they are specified and the router version of the 
 * interface is igmp version 3.
 */
void
igmprt_membership_query(igmp_router_t* igmprt, igmp_interface_t* ifp,
    struct in_addr *group, struct in_addr *sources, int numsrc, int SRSP)
{
    char buf[12], *pbuf = NULL;
    igmpv3q_t *query = NULL;
    int size;
    struct sockaddr_in sin;
    int i, igmplen, version;
    unsigned char mac_addr[6];
    bool ret;
    unsigned long router_ip_addr;

    

    if(NULL==ifp || NULL==igmprt || NULL==group){
        print_err("Error : Parameter error!");
        return;
    }
    version = ifp->igmpi_version;

    /* Allocate a buffer to build the query */ 
    if (numsrc != 0 && version == IGMP_VERSION_3) {
        pbuf = (char*) malloc(sizeof(*query) + numsrc * sizeof(struct in_addr));
        if (NULL == pbuf){
            print_err("Error : IGMP query pbuf malloc fail!");
            return;
        }
        query = (igmpv3q_t *) pbuf;
    }
    else
        query = (igmpv3q_t *) buf;

    /* Set the common fields */
    query->igmpq_type = IGMP_MEMBERSHIP_QUERY;
    query->igmpq_group.s_addr = group->s_addr; 
    query->igmpq_cksum = 0;
    
    #if 0
    printf("group->s_addr=%d:%d:%d:%d\n"
        , group->s_addr>>24&0xff        
        , group->s_addr>>16&0xff        
        , group->s_addr>>8&0xff        
        , group->s_addr&0xff);//king zhu debugs

    #endif
    /* Set the version specific fields */
		PRINT_LOG(PRINT_VAL, "igmpi_version=0x%x ", ifp->igmpi_version);
    switch (ifp->igmpi_version) {
        case IGMP_VERSION_1:
            igmplen = 8;
            query->igmpq_code = 0;
            size=igmplen;
            break;
        case IGMP_VERSION_2:
            igmplen = 8;
            query->igmpq_code = ifp->igmpi_qri;
            size=igmplen;
            break;
        case IGMP_VERSION_3:
            igmplen = 12;
            query->igmpq_code = ifp->igmpi_qri;
            if (SRSP == TRUE) /*set supress router-side Processing*/
                query->igmpq_misc=(ifp->igmpi_rv | 0x08);
            else
                query->igmpq_misc = ifp->igmpi_rv;
            
            query->igmpq_qqi = ifp->igmpi_qi;
            query->igmpq_numsrc = htons(numsrc);
	    if (sources != NULL) {
            	for (i=0; i<numsrc; i++){
                	query->igmpq_sources[i].s_addr = sources[i].s_addr;
            	}
	    }
            size=sizeof(*query)+(numsrc-1)*sizeof(struct in_addr);
            break;
        default:
            if (pbuf)
                free(pbuf);
            print_debug("Unkown igmp version 0x%x\n",ifp->igmpi_version);
            return;
    }

    /* Checksum */
    query->igmpq_cksum = in_cksum((unsigned short*) query, igmplen);
    #if 0
    /* Send out the query */
    sin.sin_family = AF_INET;
    if (group->s_addr == 0)
        sin.sin_addr.s_addr = htonl(INADDR_ALLHOSTS_GROUP);
    else
        sin.sin_addr.s_addr = group->s_addr;

    
    printf("%s %d socket=%d, size=%d\n", __func__, __LINE__
        , ifp->igmpi_socket, size);//king zhu debugs
    #endif
    //zon_igmp_dump_packet(LOG_DEBUG, query, size);

   PRINT_LOG(PRINT_VAL, "sin.sin_addr.s_addr=%d:%d:%d:%d"
        , sin.sin_addr.s_addr>>24&0xff        
        , sin.sin_addr.s_addr>>16&0xff        
        , sin.sin_addr.s_addr>>8&0xff        
        , sin.sin_addr.s_addr&0xff);//king zhu debugs

    ret = ts_igmp_get_eth3_mac_addr(mac_addr);
    PRINT_LOG(PRINT_VAL, "mac_addr=%02x:%02x:%02x:%02x:%02x:%02x"
        , mac_addr[0]        
        , mac_addr[1]        
        , mac_addr[2]        
        , mac_addr[3]
        , mac_addr[4]        
        , mac_addr[5]);//king zhu debugs
    if(FALSE == ret){
        goto query_over;
    }
    ret = ts_igmp_get_vlan_router_ip(ifp->igmpi_socket, &router_ip_addr);
    if(g_igmp_query_v2_flag){
	    router_ip_addr = 0xC0A80001;
	    ret = TRUE;
	  }
    PRINT_LOG(PRINT_VAL, "router_ip_addr=%d.%d.%d.%d"
        , router_ip_addr>>24&0xff
        , router_ip_addr>>16&0xff
        , router_ip_addr>>8&0xff
        , router_ip_addr&0xff);//king zhu debugs
    if(FALSE == ret){
        goto query_over;
    }
    #ifdef IGMP_MLD_DEBUG
    print_debug("ts_igmprt_send_query start");
    #endif 
    ts_igmprt_send_query(ifp->igmpi_socket
        , mac_addr
        , router_ip_addr
        , (unsigned char *)query
        , size
        , group->s_addr);  
    
   
    
    #if 0
    //king zhu, 这儿是发送igmp的data数据
    sendto(ifp->igmpi_socket, (void*) query, size, 0, 
        (struct sockaddr*)&sin, sizeof(sin));
    #endif

query_over:
    if (pbuf)
        free(pbuf);
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("ts_igmprt_send_query done");
    #endif 
}
/*
 * void send_group_specific_query()
 * send a query to a specific group
 *
 */
void send_group_specific_query(
        igmp_router_t *router,
        igmp_interface_t *ifp,
        igmp_group_t *gp)
{
    int SRSP=FALSE;
    if (gp->igmpg_timer > IGMP_TIMER_SCALE)
        SRSP = TRUE;
    else
        gp->igmpg_timer = IGMP_TIMER_SCALE;
    /*send a group specific query imediately*/
    printf("%s %d\n", __func__, __LINE__);//king zhu debugs
    igmprt_membership_query(router,ifp,&gp->igmpg_addr,NULL,0,SRSP);
    /*schedule retransmission*/
    sch_group_specq_add(ifp,gp->igmpg_addr,NULL,0); 
}

/*
 * void send_group_src_specific_q()
 * send a group and source specific query
 */
void send_group_src_specific_q(
            igmp_router_t *router,
            igmp_interface_t *ifp,
            igmp_group_t *gp,
            struct in_addr *sources,
            int numsrc)
{
    int i;
    igmp_src_t *src;

    if (gp != NULL){
    for (i=0;i < numsrc; i++){
        src=igmp_group_src_lookup(gp,sources[i]);
        if (src != NULL)
            src->igmps_timer = IGMP_TIMER_SCALE;
        else
           return;
    }
    /*schedule retransmission*/
    sch_group_specq_add(ifp,gp->igmpg_addr,sources,numsrc);
    }


}
/*
 * void sch_query_cleanup(ifp,sch)
 * cleanup a scheduled record query from an inteeface
 *
 */
void sch_query_cleanup(igmp_interface_t *ifp,
               sch_query_t *sch)
{
    sch_query_t *sh;
    if (sch != ifp->sch_group_query){
      for (sh=ifp->sch_group_query;sh->sch_next != sch;sh=sh->sch_next);
      sh->sch_next = sch->sch_next;
      free(sch);
    }else{ /*delete the head*/
      sh=ifp->sch_group_query;
      ifp->sch_group_query = sh->sch_next;
      free(sh);
    }
}    
/*
 * void construct_set()
 * construct two sets of sources with source timer lower than LMQI
 * et another with source timer greater than LMQI
 */
void construct_set( igmp_interface_t *ifp,
            sch_query_t *sch,
            struct in_addr *src_inf_lmqi,
            struct in_addr *src_sup_lmqi,
            int *numsrc1,
            int *numsrc2)
{
    igmp_src_t *src;
    igmp_group_t *gp;
    int i,numsr1,numsr2;
    /*src_sup_lmqi=NULL;
    src_inf_lmqi=NULL;*/
    
    numsr1 = numsr2 = 0;
    
    for (i=0;i < sch->numsrc; i++){
        /*lookup the group of the source*/
        if ((gp=igmp_interface_group_lookup(ifp,sch->gp_addr))== NULL){
            *numsrc1 = numsr1;
            *numsrc1 = numsr2;
            return;
        }
        /*lookup the record source in the group*/
        if ((src=igmp_group_src_lookup(gp,sch->sources[i]))==NULL){
            *numsrc1 = numsr1;
            *numsrc1 = numsr2;
            return;
        }
        if (src->igmps_timer > IGMP_TIMER_SCALE){
            src_sup_lmqi[numsr1].s_addr=src->igmps_source.s_addr;
            numsr1++;
        }else{
            src_inf_lmqi[numsr2].s_addr=src->igmps_source.s_addr;
            numsr2++;
        }
    }
    
    *numsrc1 =numsr1;
    *numsrc2 =numsr2;
}
/*
 * send_sh_query(router,ifp)
 * send scheduled query on an interface
 *
 */        
void send_sh_query(igmp_router_t *router,
           igmp_interface_t *ifp)
{
    sch_query_t *sch;
    struct in_addr src_inf_lmqi;
    struct in_addr src_sup_lmqi;
    int numsrc1;
    int numsrc2;
    igmp_group_t *gp;

    if(NULL == ifp || NULL == router) return;

    if (ifp->sch_group_query != NULL){
        #ifdef IGMP_MLD_DEBUG
        print_debug("sch_group_query != NULL");
        #endif 
        for (sch=ifp->sch_group_query;sch;sch=sch->sch_next){
            /*trait query per query*/
            if (sch->numsrc == 0){
                /*group specifq query*/
                if (sch->igmp_retnum >0){ /*another query yet*/
                    if ((gp=igmp_interface_group_lookup(ifp,sch->gp_addr))==NULL){
                        return;
                    }
                    if (gp->igmpg_timer > IGMP_TIMER_SCALE){/* group timer > LMQI*/
                        igmprt_membership_query(router,ifp,&sch->gp_addr,NULL,0,1);
                    }
                    else{
                        igmprt_membership_query(router,ifp,&sch->gp_addr,NULL,0,0);
                    }
                    --sch->igmp_retnum; 
                }else{ /*number retransmission = 0*/
                    /*delete the query record*/
                    sch_query_cleanup(ifp,sch);
                }
            }else{
                /*group and source specifiq query*/
                if (sch->igmp_retnum > 0 ){
                    construct_set(ifp,sch,&src_inf_lmqi,&src_sup_lmqi,&numsrc1,&numsrc2);
                    /*send query of source with timer > LMQI*/
                    if (numsrc2 != 0){
                        printf("%s %d\n", __func__, __LINE__);//king zhu debugs
                        igmprt_membership_query(router,ifp,&sch->gp_addr,&src_inf_lmqi,numsrc2,0);    
                    }
                    if (numsrc1  != 0){
                        printf("%s %d\n", __func__, __LINE__);//king zhu debugs
                        igmprt_membership_query(router,ifp,&sch->gp_addr,&src_sup_lmqi,numsrc1,1);
                    }

                    --sch->igmp_retnum;
                }else /*retransmission =0*/
                    sch_query_cleanup(ifp,sch);    

            }
        }
    }    

} 
/*
 * void receive_membership_query()
 * handle a reception of membership query
 *
 */
void receive_membership_query(igmp_interface_t *ifp,
                  struct in_addr gp,
                  struct in_addr *sources,
                  u_long src_query,
                  int numsrc,
                  int srsp )
{
    igmp_group_t *gr;
    igmp_src_t *src;
    int i;

    zon_igmp_debug(LOG_DEBUG, "%s %d\n", __func__, __LINE__);
    zon_igmp_debug(LOG_DEBUG, "gp=0x%x, src_query=0x%x, srsp=%d\n"
        , gp.s_addr, src_query, srsp);
    
    //notes by king zhu，src_query这个参数表示是哪个ip来查询
    if (src_query < ifp->igmpi_addr.s_addr){ /* another querier is present with lower IP address*/
        zon_igmp_debug(LOG_DEBUG, "%s %d\n", __func__, __LINE__);
        ifp->igmpi_oqp=IGMP_OQPI;/*set the Other-Querier-Present timer to OQPI*/
        ifp->igmpi_isquerier = FALSE;
    }
    
    if ( srsp == FALSE){ /* Supress Router-Side Processing flag not set*/
        gr=igmp_interface_group_lookup(ifp,gp);
        if (gr != NULL){
            zon_igmp_debug(LOG_DEBUG, "%s %d\n", __func__, __LINE__);
            if (numsrc == 0){
                /*group specific query*/
                /* group timer is lowered to LMQI*/
                gr->igmpg_timer = IGMP_TIMER_SCALE;
            }else{
                /*group and source specific query*/
                for (i=0;i < numsrc; i++){
                    src=igmp_group_src_lookup(gr,sources[i]);
                    if (src != NULL)
                        src->igmps_timer= IGMP_TIMER_SCALE;
                }
        
            }
        }
    }

}


/*
 * void receive_membership_query()
 * handle a reception of membership query
 *
 */
void ts_receive_membership_query(igmp_interface_t *ifp,
                  struct in_addr gp,
                  struct in_addr *sources,
                  u_long src_query,
                  int numsrc,
                  int srsp, 
                  unsigned int igmp_from,
                  unsigned int igmp_v)
{
    igmp_group_t *gr = NULL;
    igmp_src_t *src = NULL;
    int i;
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("igmp_from=0x%x\n", igmp_from);
    print_debug("gp=0x%x, src_query=0x%x, srsp=%d\n", gp.s_addr, src_query, srsp);
    #endif
    
    //notes by king zhu，src_query这个参数表示是哪个ip来查询
    //20130110这儿就是有一个比现在设置的IP低的主机来查询，就重新赋值定时器???
    
    //这个是如果新的路由器收到新的路由器的General Query消息后，就检查源地址
    //如果它自身的IP地址更小，就继续发送查询。
    //如果发现该查询的路由器的源地址比自身小，该路由器就会变成非查询者
    //非查询者将会旁听这个IGMP的这个过程
    //所有非查询者路由器会启动一个查询定时器，如果一定时间内没有收到主查询器
    //的查询报文，就认为主查询路由器死掉了，那它就取代主查询器来承担这个网段的
    //下面组成员的有关查询。

    //notes by king zhu，我们这个不需要这个东东???
    #if 0
    if (src_query < ifp->igmpi_addr.s_addr){ /* another querier is present with lower IP address*/
        zon_igmp_debug(LOG_DEBUG, "%s %d\n", __func__, __LINE__);
        ifp->igmpi_oqp=IGMP_OQPI;/*set the Other-Querier-Present timer to OQPI*/
        ifp->igmpi_isquerier = FALSE;
    }
    #endif
    
    if ( srsp == FALSE){ /* Supress Router-Side Processing flag not set*/
        if((0 == gp.s_addr) && (0 ==numsrc)){
            //general query
            for(gr =ifp->igmpi_groups;gr;gr=gr->igmpg_next){
                if (IGMP_VERSION_2 == igmp_v){ 
                    gr->igmpg_query_version = igmp_v;
                    ts_igmprt_query_snd_report(ifp, &gr->igmpg_addr, NULL, 0, IGMP_VERSION_2, igmp_from);
                    gr->igmpg_suppresser_timer=1;

                }else{ /* 这里处理V3的查询 */
                    gr->igmpg_query_version = igmp_v;
                    //Add by sammy@2018/9/8 
                    ts_igmprt_query_snd_report(ifp, &gr->igmpg_addr, NULL, 0, IGMP_VERSION_3, igmp_from);
                    gr->igmpg_suppresser_timer=1;
                }

            }

        }else{  
            //special query
            
            gr=igmp_interface_group_lookup(ifp,gp);
            /* 只有这个igmp group address存在的情况下才进行查询的响应 */
            if (gr != NULL){
                #ifdef IGMP_MLD_DEBUG
                print_debug("numsrc=%d\n", numsrc);
                #endif
                /* 这里处理V1/V2的查询 */
                //if (numsrc == 0){ 
                if (IGMP_VERSION_2 == igmp_v){ 
                    gr->igmpg_query_version = igmp_v;
                    ts_igmprt_query_snd_report(ifp, &gp, NULL, 0, IGMP_VERSION_2, igmp_from);
                    gr->igmpg_suppresser_timer=1;

                }else{ /* 这里处理V3的查询 */
                    gr->igmpg_query_version = igmp_v;
                    //Add by sammy@2018/9/8 
                    ts_igmprt_query_snd_report(ifp, &gp, NULL, 0, IGMP_VERSION_3, igmp_from);
                    gr->igmpg_suppresser_timer=1;

                    
                    /*Cannel by sammy@2018/9/8 because not support source filtering now
                    //group and source specific query
                    for (i=0;i < numsrc; i++){
                        src=igmp_group_src_lookup(gr,sources[i]);
                        if (src != NULL)
                            src->igmps_timer= IGMP_TIMER_SCALE;
                    }
                    */
                }
            }
        }
        
    }
}

void
ts_igmprt_send_query(unsigned short vlan_id, unsigned char *mac_addr
    , unsigned long router_ip_addr, unsigned char *igmp_data, int size
    , unsigned long group_addr)
{
    struct igmp_mac_header_entry igmp_mac_hdr;
    struct igmp_ip_header_entry igmp_ip_hdr;
    struct igmp_vlan_header_entry igmp_vlan_hdr;
    unsigned long dst_ip_addr;
    uint16 ip_type;
    unsigned char *igmp_buf = NULL, *ptmp = NULL, *pip = NULL;
    int    igmp_len;
    unsigned short pon_id, onu_llid;
    unsigned int from = 0;
		PRINT_LOG(PRINT_VAL, "");
    if(NULL == mac_addr  || NULL == igmp_data){
			PRINT_LOG(PRINT_VAL, "");
			print_err("Error : Function ts_igmprt_send_query parameter error!");
			return;
    }
    
    PRINT_LOG(PRINT_VAL, "vlan_id = %d, router_ip_addr = 0x%x, size = %d, group_addr = 0x%x"
                ,vlan_id, router_ip_addr, size, group_addr);
    #ifdef IGMP_MLD_DEBUG
    print_debug("vlan_id = %d, router_ip_addr = 0x%x, size = %d, group_addr = 0x%x"
                ,vlan_id, router_ip_addr, size, group_addr);
    #endif
    
    igmp_vlan_hdr.vlan_type = htons (0x8100);
    igmp_vlan_hdr.vlan_id   = htons (vlan_id); 
    
    memcpy(igmp_mac_hdr.src_mac, mac_addr, 6);
    if(0 == group_addr)//表示是通用查询
    {    
        dst_ip_addr = htonl(INADDR_ALLHOSTS_GROUP);
    }else{
        dst_ip_addr = group_addr;
    }
    
    #if 0
    printf("igmp_mac_hdr.src_mac=%02x:%02x:%02x:%02x:%02x:%02x\n"
        , igmp_mac_hdr.src_mac[0]        
        , igmp_mac_hdr.src_mac[1]        
        , igmp_mac_hdr.src_mac[2]        
        , igmp_mac_hdr.src_mac[3]
        , igmp_mac_hdr.src_mac[4]        
        , igmp_mac_hdr.src_mac[5]);//king zhu debugs
    #endif
        
    ts_igmp_ip_to_eth_mac(ntohl (dst_ip_addr), igmp_mac_hdr.dst_mac);
    #if 0
    printf("igmp_mac_hdr.dst_mac=%02x:%02x:%02x:%02x:%02x:%02x\n"
        , igmp_mac_hdr.dst_mac[0]        
        , igmp_mac_hdr.dst_mac[1]        
        , igmp_mac_hdr.dst_mac[2]        
        , igmp_mac_hdr.dst_mac[3]
        , igmp_mac_hdr.dst_mac[4]        
        , igmp_mac_hdr.dst_mac[5]);//king zhu debugs
    #endif
    
    ip_type = ntohs (0x0800);
    //ip_version 和 ip_header_length 小端存取需要互换位置所以是先5后4
    igmp_ip_hdr.ip_version = 5;
    igmp_ip_hdr.ip_header_length = 4;
    igmp_ip_hdr.ip_tos = 0;
    igmp_ip_hdr.ip_total_length = ntohs(sizeof(struct igmp_ip_header_entry)+size);
    srand ((unsigned) time(NULL));
    igmp_ip_hdr.ip_identi = ntohl((unsigned short) rand ());
    igmp_ip_hdr.ip_frag_offset = 0;
    igmp_ip_hdr.ip_ttl = 1;    //modified by mandy @20191127: 64 to 1.
    igmp_ip_hdr.ip_protocol    = 2;
    igmp_ip_hdr.ip_check_sum  = 0;

    //igmp_ip_hdr.ip_src    = htonl(router_ip_addr);
    router_ip_addr = htonl(router_ip_addr);

    memcpy(&igmp_ip_hdr.ip_src[0], (unsigned char *)&router_ip_addr, 4);

    //igmp_ip_hdr.ip_dst    = htonl(dst_ip_addr);
    //dst_ip_addr = htonl(dst_ip_addr);

    memcpy(&igmp_ip_hdr.ip_dst[0], (unsigned char *)&dst_ip_addr, 4);


    pip = (unsigned char *)&igmp_ip_hdr;
    //Change by sammy@2018/8/20
    //pip +=2;
    //igmp_ip_hdr.ip_check_sum = in_cksum((unsigned short*)pip, sizeof(struct igmp_ip_header_entry)-2);
    igmp_ip_hdr.ip_check_sum = in_cksum((unsigned short*)pip, 
        sizeof(struct igmp_ip_header_entry));

    
    

    igmp_len = size + sizeof(struct igmp_mac_header_entry)
        + sizeof(struct igmp_vlan_header_entry)
        + sizeof(ip_type)
        + sizeof(struct igmp_ip_header_entry);
    //if(igmp_len<60) igmp_len = 64;

    #ifdef IGMP_MLD_DEBUG 
    print_debug("igmp_len = %d",igmp_len);
    ts_igmp_dump_packet(LOG_DEBUG, (uint8*)&igmp_ip_hdr, sizeof(struct igmp_ip_header_entry));
    #endif
    
    #if 0
    igmp_len = size + sizeof(struct igmp_mac_header_entry)
        + sizeof(struct igmp_ip_header_entry);
    if(igmp_len<60) igmp_len = 60;
    #endif
        
    igmp_buf = malloc(igmp_len);
    if(NULL==igmp_buf) 
        return;

    ptmp = igmp_buf;
    memset(ptmp, 0x00, igmp_len);
    memcpy(igmp_buf, (unsigned char *)&igmp_mac_hdr, sizeof(struct igmp_mac_header_entry));
    igmp_buf += sizeof(struct igmp_mac_header_entry);
    memcpy(igmp_buf, (unsigned char *)&igmp_vlan_hdr, sizeof(struct igmp_vlan_header_entry));
    igmp_buf += sizeof(struct igmp_vlan_header_entry);
    memcpy(igmp_buf, (unsigned char *)&ip_type, sizeof(uint16));
    igmp_buf += sizeof(uint16);
    memcpy(igmp_buf, (unsigned char *)&igmp_ip_hdr, sizeof(struct igmp_ip_header_entry));
    igmp_buf += sizeof(struct igmp_ip_header_entry);
    memcpy(igmp_buf, igmp_data, size);

    //Add by sammy@2018/8/20
    from = ZON_IGMP_FROM_UP<<24;
    
    #ifdef IGMP_MLD_DEBUG 
    ts_igmp_dump_packet(LOG_DEBUG, (uint8*)ptmp, igmp_len);
    #endif

    //zon_igmp_dump_packet(LOG_DEBUG, ptmp, igmp_len);
    ts_proxy_send_query_data(ptmp, igmp_len, vlan_id, from); 
    
    if(ptmp)
        free(ptmp);
    
    
    return;
}

