/******************************************************************************
 * Fichier main :igmprt - An IGMP Proxy implementation
 ******************************************************************************
 * Fichier    : igmprt.c
 * Description: Implementation d'un proxy IGMP en se basant sur
 *              l'internet draft "draft-ietf-idmr-igmp-v3-07.txt", Mars 2001
 *              et "draft-ietf-idmr-igmp-proxy-01.txt", Janvier 2002
 * Date       : May 18, 2000
 * Auteurs    : wilbertdg@hetnet.nl
 *              lahmadi@loria.fr
 *              Anis.Ben-Hellel@loria.fr
 * Last Modif : Juin 10, 2002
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
#include <log.h>

#include <time_stamp.h>

#include <pon_config.h> //Add by sammy@2018/7/5

#include <stdio.h>  //Add by sammy@2018/9/26




/*version and isquerier variable from the config file*/
#define BUF_CMD    100

igmp_router_t router;
int go_on = 1;
char* pidfile = DEFAULT_PID_FILE_NAME;


int igmp_version=IGMP_VERSION_2,querier;
//unsigned long upstream;
extern vifi_t     numvifs;
extern unsigned long upstream;
extern int forward_upstream;

//extern zon_igmp_ctl_entry g_igmp_data[ZON_MAX_IGMP_DATA_INDEX];
extern unsigned char g_passoft_module_status;
extern sem_t g_igmp_data_semaphore;
extern int g_igmp_query_v2_flag;

void ts_igmp_dump_packet(int level, const unsigned char *buf, int n)
{
    int i, j;
		printf("\r\n");

    if (level > log_level)
        return;
    
    for (i = 0; i < n; i += 16) {
        for (j = 0; j < 16 && i + j < n; j++)
            printf(" %02x", buf[i + j]);
        printf("\n");
    }
    printf("\r\n");
    fflush(stdout);
}

void igmp_info_print(igmp_router_t *router){
    
    igmp_interface_t *ifp;
    igmp_group_t *gp;
    igmp_src_t *src;
    igmp_rep_t *rep;
    printf("\nIGMP Table\n");
    printf("-----------------\n");
    printf("\n%-14s %-9s %-14s %-5s %-14s %-14s\n","interface","version","groups","mode","source","Membres");
    for (ifp=router->igmprt_interfaces;ifp;ifp=(igmp_interface_t *)ifp->igmpi_next){
        printf("%-14s 0x%x\n",inet_ntoa(ifp->igmpi_addr),ifp->igmpi_version);
        if (ifp->igmpi_groups != NULL){
            for(gp=ifp->igmpi_groups;gp;gp=(igmp_group_t*)gp->igmpg_next){
                printf("%32s %11s\n",inet_ntoa(gp->igmpg_addr),(gp->igmpg_fmode == IGMP_FMODE_INCLUDE)? "INCLUDE":"EXCLUDE");
                if (gp->igmpg_sources != NULL)
                     for (src=gp->igmpg_sources;src;src=(igmp_src_t *)src->igmps_next)
                    printf("%50s\n",inet_ntoa(src->igmps_source));
                if (gp->igmpg_members != NULL)
                    for (rep=gp->igmpg_members;rep;rep=(igmp_rep_t *)rep->igmpr_next)
                        /*if (gp->igmpg_sources != NULL)
                            printf("%17s\n",inet_ntoa(rep->igmpr_addr));
                        else*/ 
                            printf("%70s\n",inet_ntoa(rep->igmpr_addr));
                else printf("\n");
            }
        }else
            printf("\n");
        
    }


}

/****************************************************************************
 *
 * LDAP communication
 *
 ***************************************************************************/
int validate(){

/* validation du report provenant d'un membre d'un groupe*/

}

/****************************************************************************
 *
 * Routines pour les enregistrements des membres: Ceci n'a pas ete specifie
 * dans le draft, mais pour se rendre compte vite q'un membre viend de quitter 
 * un groupe, ou pour garder trace du membres on peut utiliser ces routines
 *
 ***************************************************************************/
            
/*
 * igmp_rep_t* igmp_rep_create()
 *
 * Cree un enregistrement d'un membre d'un groupe
 */
igmp_rep_t*
igmp_rep_create(
    struct in_addr srcaddr)
{
    igmp_rep_t* rep;

    if (rep = (igmp_rep_t*) malloc(sizeof(*rep))) {
          rep->igmpr_addr.s_addr = srcaddr.s_addr;
          rep->igmpr_next  = NULL;
    }
    return rep;
}

/*
 * igmp_rep_t* zon_igmp_rep_create()
 *
 * Creat up registrement downstream member's group
 */
igmp_rep_t*
ts_igmp_rep_create(
    struct in_addr srcaddr,
    unsigned int igmp_from)
{
    igmp_rep_t* rep = NULL;

    if (rep = (igmp_rep_t*) malloc(sizeof(*rep))) {
      rep->igmpr_addr.s_addr = srcaddr.s_addr;
      rep->igmpr_from = igmp_from;
      rep->igmpr_next  = NULL;
    }
    
    if(NULL != rep)
        return rep;
    else
        return NULL;
}

/*
 * void ts_igmp_rep_cleanup()
 *
 * 删除一个igmp的报告位置，及哪个ONU报告，删除 
 */
void
 ts_igmp_rep_cleanup(igmp_group_t * gp,igmp_rep_t *rep,unsigned int igmp_from) 
{ 
    igmp_rep_t *re = NULL; 
    if(NULL == rep || NULL == gp)  
        return; 
   
    if (rep != gp->igmpg_members){ 
        for (re=gp->igmpg_members 
            ; (igmp_rep_t *)re->igmpr_next != rep 
            ; re=(igmp_rep_t *)re->igmpr_next){ 
            ; } 
        re->igmpr_next = rep->igmpr_next; 
        #ifdef IGMP_MLD_DEBUG     
        print_debug("! igmp_rep_cleanup: %s igmp_from=0x%x\n", inet_ntoa(rep->igmpr_addr), igmp_from); 
        #endif 
        if(NULL != rep) 
            free(rep); 
        rep = NULL;        
    }else{ 
        /*delete the head*/ 
        #ifdef IGMP_MLD_DEBUG 
        print_debug("igmp_rep_cleanup: %s igmp_from=0x%x\n", inet_ntoa(rep->igmpr_addr), igmp_from); 
        #endif 
        re=gp->igmpg_members; 
        gp->igmpg_members = (igmp_rep_t *)re->igmpr_next; 
        #ifdef IGMP_MLD_DEBUG 
        printf("igmpr=%p\n", rep);   
        printf("re=%p\n", re);    
        printf("gp->igmpg_members=%p\n", gp->igmpg_members); 
        #endif 
        if(NULL != re) 
            free(re); 
        rep = NULL; 
    } 
}
 
//Add by sammy@2018/8/20
 void ts_igmp_rep_cleanup_timer(igmp_group_t * gp,igmp_rep_t **repp,unsigned int igmp_from)
 { 
    igmp_rep_t *re = NULL; 
    igmp_rep_t *rep = *repp;
    if(NULL == rep || NULL == gp)  
        return; 
   
    if (rep != gp->igmpg_members){ 
        for (re=gp->igmpg_members 
            ; (igmp_rep_t *)re->igmpr_next != rep 
            ; re=(igmp_rep_t *)re->igmpr_next){ 
            ; } 
        re->igmpr_next = rep->igmpr_next; 
        #ifdef IGMP_MLD_DEBUG     
        print_debug("! igmp_rep_cleanup: %s igmp_from=0x%x\n", inet_ntoa(rep->igmpr_addr), igmp_from); 
        #endif 
        if(NULL != rep) 
            free(rep); 
        *repp = NULL;   

    }else{ 
        /*delete the head*/ 
        #ifdef IGMP_MLD_DEBUG 
        print_debug("igmp_rep_cleanup: %s igmp_from=0x%x\n", inet_ntoa(rep->igmpr_addr), igmp_from); 
        #endif 
        re=gp->igmpg_members; 
        gp->igmpg_members = (igmp_rep_t *)re->igmpr_next; 

        if(NULL != re) {
            free(re); 
            *repp = NULL; 
        }
    } 
}


/*
 * void igmp_rep_cleanup()
 *
 * Effacer un enregistrement d'un membre 
 */
void
igmp_rep_cleanup(
    igmp_group_t *gp,
    igmp_rep_t * rep)
{
    igmp_rep_t *re;

    #if 0
    assert(rep != NULL);
    assert (gp != NULL);
    #endif
    if(NULL == rep || NULL == gp) return;
    
    if (rep != gp->igmpg_members){
      for (re=gp->igmpg_members;(igmp_rep_t *)re->igmpr_next != rep;re=(igmp_rep_t *)re->igmpr_next);        
      re->igmpr_next = rep->igmpr_next;
      #if 0
      zon_igmp_debug(LOG_DEBUG, "igmp_rep_cleanup: %s from 0x%x\n"
            , inet_ntoa(re->igmpr_addr), rep->igmpr_from);
      #endif
      free(rep);
    }else{
      /*delete the head*/
      re=gp->igmpg_members;
      gp->igmpg_members = (igmp_rep_t *)re->igmpr_next;
      #if 0
      zon_igmp_debug(LOG_DEBUG, "igmp_rep_cleanup: %s from 0x%x\n"
            , inet_ntoa(re->igmpr_addr), re->igmpr_from);
      #endif
      free(re);
    }
}

int 
ts_igmp_rep_cleanup_pon_onu(
    igmp_group_t *gp,
    unsigned int igmp_from,
    unsigned short igmp_vlan)
{
    igmp_rep_t *re = NULL;
    unsigned short phy_port, onu_id, pon_id;
    int rv=0;
    
    if(NULL == gp) 
        return -1;
    #ifdef IGMP_MLD_DEBUG
    print_debug("igmp_from = 0x%x, igmp_vlan =%d, ",igmp_from, igmp_vlan);
    #endif
    
    phy_port = (igmp_from>>16)&0xff;
    onu_id = (igmp_from>>8)&0xff;
    //add by stephen, 20150610
    rv = igmp_sw_get_logic_port_by_phy_port(phy_port);
    if(rv < 0){
        print_err("Error : IGMP get logic id of port fail!");
        return ERR_EXIT;
    }
    pon_id = rv;
    #ifdef IGMP_MLD_DEBUG
    print_debug("pon_id = %d, onu_id = %d, phy_port = %d",pon_id, onu_id, phy_port);
    #endif
    
    re=gp->igmpg_members;
    if(NULL  == re)
        print_debug("re =NULL");
    
    //Cancel by sammy@2018/8/8
    #if 0
    print_debug("-\n");
    rv = ts_igmp_onu_port_vlan_del(gp->igmpg_addr.s_addr, 
                igmp_vlan, igmp_from, &port_valid);
    if(0 != rv){
        zon_igmp_debug(LOG_DEBUG, "%s %d, rv=%d\n", __func__, __LINE__, rv);
        //return -3;
    }
    print_debug("-\n");
        
    /* 表示下面没有任何的ONU有这个组播组了 
    
    if(NULL==re){
        rv = zon_bcm_igmp_group_pon_port_del(gp->igmpg_addr.s_addr, 
                igmp_vlan, igmp_from);
        if(0 != rv) {
            print_debug("-\n");
            return;
        }
        return;
    }

    */
    #endif

    
    for (re=gp->igmpg_members
        ; (igmp_rep_t *)re
        ; re=(igmp_rep_t *)re->igmpr_next){
        if(NULL != re){
            /* 表示这个PON下还有ONU占用这个组播组 */
            #ifdef IGMP_MLD_DEBUG
            print_debug("re->igmpr_from =0x%x",re->igmpr_from);
            #endif
            if(((re->igmpr_from>>16)&0xff)==phy_port){
	      print_debug(" Detected that same port still has a active igmp join member,entry not deleted re->igmpr_from =0x%x",re->igmpr_from);
                return -4;
            }
        }
    }
    #ifdef IGMP_MLD_DEBUG
    if(NULL != gp->igmpg_members)
        print_debug("members.from=0x%x, igmp_from=0x%x\n",gp->igmpg_members->igmpr_from, igmp_from);
    #endif
    rv = ts_bcm_igmp_group_ge_pon_port_del(ntohl(gp->igmpg_addr.s_addr), igmp_vlan,igmp_from);
    if(0 != rv) {
        print_err("Error : IGMP PON port delete from multicast group fail,rv =%d",rv);
        return -5;
    }
    
    return 0;
}


/*
 * void igmp_rep_print()
 *
 * Imprimer un enregistrement d'un membre
 */
void
igmp_rep_print(
    igmp_rep_t* rep)
{
  printf("\t\tmembre:%-16s\n", 
     inet_ntoa(rep->igmpr_addr));
}
/*
 * igmp_rep_t* igmp_group_rep_lookup()
 *
 * Lookup a member in the sourcetable of a group
 */
 /* the following "rep" means report, king zhu*/
/* 查找一个源IP是否在这个组中 */
igmp_rep_t*
igmp_group_rep_lookup(
    igmp_group_t *gp,
    struct in_addr srcaddr)
{
  igmp_rep_t *rep;

    if(NULL == gp){
        return NULL;
    }
    //assert(gp != NULL);
    for (rep = (igmp_rep_t *) gp->igmpg_members; rep; 
        rep = (igmp_rep_t *)rep->igmpr_next){
        if (rep->igmpr_addr.s_addr == srcaddr.s_addr)
            return rep;
    }
    return NULL; 
}

/*
 * igmp_rep_t* zon_igmp_group_rep_lookup()
 *
 * Lookup a member in the sourcetable of a group
 */
 /* the following "rep" means report, king zhu*/
igmp_rep_t*
ts_igmp_group_rep_lookup(
    igmp_group_t *gp,
    struct in_addr srcaddr,
    unsigned int igmp_from)
{
    igmp_rep_t *rep = NULL;

    if(NULL == gp){
        return NULL;
    }
    
    for (rep = (igmp_rep_t *) gp->igmpg_members
        ; rep
        ; rep = (igmp_rep_t *)rep->igmpr_next){
        #ifdef IGMP_MLD_DEBUG
        print_debug("rep->igmpr_addr.s_addr=0x%x,srcaddr.s_addr=0x%x,rep->igmpr_from=0x%x,leave_from=0x%x\n"
            ,  rep->igmpr_addr.s_addr, srcaddr.s_addr,rep->igmpr_from, igmp_from);
        #endif
        if (rep->igmpr_addr.s_addr == srcaddr.s_addr
            && rep->igmpr_from == igmp_from){
            return rep;
        }
    }
    #ifdef IGMP_MLD_DEBUG
    zon_igmp_debug(LOG_DEBUG, "zon_igmp_group_rep_lookup done \n");
    #endif

    return NULL; 
}


#if 0
/*
 * igmp_rep_t* igmp_group_rep_add()
 *
 * Add a member to the set of sources of a group
 */
igmp_rep_t*
zon_igmp_group_rep_add(
    igmp_group_t *gp,
    struct in_addr srcaddr)
{
    igmp_rep_t* rep;

    print_debug("-\n");
    zon_igmp_debug(LOG_DEBUG, "srcaddr=0x%x\n", srcaddr.s_addr);
    //assert(gp != NULL);
    if(NULL == gp){
        return NULL;        
    }
    /* Return the source if it's already present */
    if (rep = igmp_group_rep_lookup(gp, srcaddr))
      return rep;
    /* Create the source and add to the set */ 
    if (rep = igmp_rep_create(srcaddr)) {
      rep->igmpr_next = (igmp_rep_t *)gp->igmpg_members;
      gp->igmpg_members = rep;
    }
    return rep;
}
#endif


/*
 * igmp_rep_t* igmp_group_rep_add()
 *
 * Add a member to the set of sources of a group
 */
igmp_rep_t*
igmp_group_rep_add(
    igmp_group_t *gp,
    struct in_addr srcaddr)
{
    igmp_rep_t* rep;

    print_debug("-\n");
    zon_igmp_debug(LOG_DEBUG, "srcaddr=0x%x\n", srcaddr.s_addr);
    //assert(gp != NULL);
    if(NULL == gp){
        return NULL;        
    }
    /* Return the source if it's already present */
    if (rep = igmp_group_rep_lookup(gp, srcaddr))
          return rep;
    /* Create the source and add to the set */ 
    if (rep = igmp_rep_create(srcaddr)) {
          rep->igmpr_next = (igmp_rep_t *)gp->igmpg_members;
          gp->igmpg_members = rep;
    }
    return rep;
}

/*
 * 
 * proxy 模式
 * 处理igmp V2的leave报文
 */
int
ts_igmp_group_rep_del_v2(
    igmp_group_t *gp,
    struct in_addr srcaddr,
    unsigned int igmp_from,
    unsigned short igmp_vlan)
{
    igmp_rep_t* rep = NULL;
    int rv = 0;
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("srcaddr=0x%x, igmp_from=0x%x\n", srcaddr.s_addr,igmp_from);
    #endif
    
    if(NULL == gp){
        print_err("Error : IGMP proxy rep del fail!");
        return -1;        
    }
    
    /* 查找这个report位置是否存在，如果不存在，不处理 */
    rep = ts_igmp_group_rep_lookup(gp, srcaddr, igmp_from);
    if(NULL == rep) {
        //print_err("Error : IGMP proxy group rep delete fail!");
        return -1;
    }
    #ifdef IGMP_MLD_DEBUG
    print_debug(" rep=0x%x,rep_igmp_from=0x%x,leave_igmp_from=0x%x\n"
        ,  rep->igmpr_addr.s_addr, rep->igmpr_from, igmp_from);
    #endif
    //usleep(1000);
    ts_igmp_rep_cleanup(gp, rep, igmp_from);
    
    rv = ts_igmp_rep_cleanup_pon_onu(gp, igmp_from, igmp_vlan);
    if(0 != rv){
        print_err("Error : IGMP clean up pon fail,rv = %d",rv);
        return -1;
    }
    
    #if 0
    rv = zon_bcm_igmp_group_pon_port_del(gp->igmpg_addr.s_addr, 
            igmp_vlan, igmp_from);
    if(0 != rv) {
        print_debug("-\n");
        return -2;
    }
    
    rv = zon_bcm_igmp_group_ge_port_del(gp->igmpg_addr.s_addr, 
            igmp_vlan, igmp_from);
    if(0 != rv) {
        print_debug("-\n");
        return -3;
    }
    #endif

    return 0;
}

/*
 * int zon_igmp_group_snooping_rep_del_v2()
 *
 * 处理igmp snooping V2的leave报文
 */
int
ts_igmp_group_snooping_rep_del_v2(
    igmp_group_t *gp,
    struct in_addr srcaddr,
    unsigned int igmp_from,
    unsigned short igmp_vlan)
{
    igmp_rep_t* rep = NULL;
    int rv = 0;
    #ifdef IGMP_MLD_DEBUG
    print_debug("srcaddr=0x%x\n", srcaddr.s_addr);
    #endif
    
    if(NULL == gp){
        print_err("Error : IGMP v2 snooping rep del fail!");
        return 0;        
    }
    /* 查找这个report位置是否存在，如果不存在，不处理 */
    rep = ts_igmp_group_rep_lookup(gp, srcaddr, igmp_from);
    if(NULL == rep) {
        return 0;
    }
    #ifdef IGMP_MLD_DEBUG
    zon_igmp_debug(LOG_DEBUG, "%s %d rep=0x%x\n", __func__, __LINE__, rep->igmpr_addr.s_addr);
    #endif
    //usleep(1000);
    ts_igmp_rep_cleanup(gp, rep, igmp_from);
    ts_igmp_rep_cleanup_pon_onu(gp, igmp_from, igmp_vlan);
    #ifdef IGMP_MLD_DEBUG
    print_debug("-\n");
    #endif
    return 0;
}


/*
 * igmp_rep_t* zon_igmp_group_rep_add()
 *
 * Add a member to the set of sources of a group
 */
igmp_rep_t* 
ts_igmp_group_rep_add(
    igmp_group_t *gp,
    struct in_addr srcaddr,
    unsigned int igmp_from,
    unsigned short igmp_vlan)
{
    igmp_rep_t* rep = NULL;
    int rv;
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("srcaddr=0x%x, igmp_from=0x%x, igmp_vlan=%d", srcaddr.s_addr, igmp_from, igmp_vlan);
    #endif
    
    if(NULL == gp){
        print_err("Error : IGMP group rep add fail,because igmp_group_t = NULL.");
        return NULL;        
    }


    
    /* Return the source if it's already present */
    if (rep = ts_igmp_group_rep_lookup(gp, srcaddr, igmp_from)){
        /* 如果这个port(即igmp_from从哪个pon口输入，则要把这个pon端口加入) */
	#if 0
        rv = ts_bcm_igmp_group_pon_port_add(ntohl(gp->igmpg_addr.s_addr), 
            igmp_vlan, igmp_from);
        if(0 != rv){
            print_err("Error : IGMP group rep add fail!");
            return NULL;
        }
        //rv = ts_igmp_onu_port_vlan_add(gp->igmpg_addr.s_addr, igmp_vlan, igmp_from);
	#endif
        return rep;
    }
    
 
    
    /* Create the source and add to the set */ 
    if (rep = ts_igmp_rep_create(srcaddr, igmp_from)) {
        if(NULL == rep){
            print_err("Error : IGMP group rep create fail!");
            return NULL;
        }
        #ifdef IGMP_MLD_DEBUG
        print_debug("ts_igmp_rep_create start");
        #endif
            
        rep->igmpr_next = (igmp_rep_t *)gp->igmpg_members;
        gp->igmpg_members = rep;
        /* 如果这个port(即igmp_from从哪个pon口输入，则要把这个pon端口加入) */
	#if 0
        rv = ts_bcm_igmp_group_pon_port_add(ntohl(gp->igmpg_addr.s_addr),  
            igmp_vlan, igmp_from);
        if(0 != rv){
            print_err("Error : IGMP group rep add fail!");
            return NULL;
        }

        //rv = ts_igmp_onu_port_vlan_add(gp->igmpg_addr.s_addr, igmp_vlan, igmp_from);
        #endif
    }
    return rep;
}


/******************************************************************************
 *
 * igmp source routines 
 * 
 *****************************************************************************/
/*
 * igm_src_t* igmp_src_create()
 *
 * Cree un enregistrement d'une source
 */
igmp_src_t*
igmp_src_create(
    struct in_addr srcaddr)
{
    igmp_src_t* src;

    if (src = (igmp_src_t*) malloc(sizeof(*src))) {
      src->igmps_source.s_addr = srcaddr.s_addr;
      src->igmps_timer = 0;
      src->igmps_fstate = TRUE;
      src->igmps_next  = NULL;
    }
    return src;
}

/*
 * void igmp_src_cleanup()
 *
 * Effacer un enregistrement d'une source
 */
void
igmp_src_cleanup(
    igmp_group_t *gp,
    igmp_src_t * src)
{
    igmp_src_t *sr;

    //assert(src != NULL);
    //assert (gp != NULL);
    if(NULL == gp || NULL == src){
        return;
    }
    if (src != gp->igmpg_sources){
      for (sr=gp->igmpg_sources;(igmp_src_t *)sr->igmps_next != src;sr=(igmp_src_t *)sr->igmps_next);        
      sr->igmps_next = src->igmps_next;
      free(src);
    }else{
      /*delete the head*/
      sr=gp->igmpg_sources;
      gp->igmpg_sources = (igmp_src_t *)sr->igmps_next;
      free(sr);
    }
    LOG((LOG_DEBUG, "igmp_src_cleanup: %s\n", inet_ntoa(src->igmps_source)));
}

/*
 * void igmp_src_print()
 *
 * Imprimer un enregistrement d'une source
 */
void
igmp_src_print(
    igmp_src_t* src)
{
  printf("\t\tsource:%-16s  %d\n", 
     inet_ntoa(src->igmps_source),src->igmps_timer);
}
/*
 * igmp_src_t* igmp_group_src_lookup()
 *
 * Lookup a source in the sourcetable of a group
 */
igmp_src_t*
igmp_group_src_lookup(
    igmp_group_t *gp,
    struct in_addr srcaddr)
{
  igmp_src_t *src;
  
 if (gp != NULL){
  for (src = gp->igmpg_sources; src != NULL; src = (igmp_src_t *)src->igmps_next){
    if (src->igmps_source.s_addr == srcaddr.s_addr)
      return src;
  }
  }
  return NULL; 
}

/*
 * igmp_src_t* igmp_group_src_add()
 *
 * Add a source to the set of sources of a group
 */
igmp_src_t*
igmp_group_src_add(
    igmp_group_t *gp,
    struct in_addr srcaddr)
{
    igmp_src_t* src;

    //assert(gp != NULL);
    if(NULL == gp){
        return NULL;
    }
        
    /* Return the source if it's already present */
    if (src = igmp_group_src_lookup(gp, srcaddr))
      return src;
    /* Create the source and add to the set */ 
    if (src = igmp_src_create(srcaddr)) {
      src->igmps_next = (igmp_src_t *)gp->igmpg_sources;
      gp->igmpg_sources = src;
    }
    return src;
}



/******************************************************************************
 *
 * igmp group routines 
 *
 *****************************************************************************/

/*
 * igmp_group_t* igmp_group_create()
 *
 * Create a group record
 */
igmp_group_t*
igmp_group_create(
    struct in_addr groupaddr)
{
    igmp_group_t* gp = NULL;
    #ifdef IGMP_MLD_DEBUG
    print_debug("groupaddr.s_addr=0x%x\n", groupaddr.s_addr);
    #endif
    if (gp = (igmp_group_t*) malloc(sizeof(*gp))) {
        gp->igmpg_addr.s_addr = groupaddr.s_addr;
        gp->igmpg_fmode = IGMP_FMODE_INCLUDE;
        //gp->igmpg_version = IGMP_VERSION_3;/*default version is V3*/
        gp->igmpg_version = IGMP_VERSION_2;/*default version is V2*/
        gp->igmpg_timer = 0;
        gp->igmpg_suppresser_timer = 0;
        gp->igmpg_sources = NULL;
        gp->igmpg_members = NULL;
        gp->igmpg_next = NULL;
        return gp;
    }else
        return NULL;
    
}


/*
 * igmp_group_t* igmp_group_create()
 *
 * Create a group record
 */
igmp_group_t*
zon_igmp_group_create(
    struct in_addr groupaddr,
    unsigned char igmp_mode)
{
    igmp_group_t* gp;

    zon_igmp_debug(LOG_DEBUG, "%s %d, groupaddr.s_addr=0x%x\n"
        , __func__, __LINE__, groupaddr.s_addr);
    if (gp = (igmp_group_t*) malloc(sizeof(*gp))) {
        gp->igmpg_addr.s_addr = groupaddr.s_addr;
        gp->igmpg_fmode = IGMP_FMODE_INCLUDE;
        gp->igmpg_version = IGMP_VERSION_3;/*default version is V3*/
        
        gp->igmpg_timer = 0;
        gp->igmpg_sources = NULL;
        gp->igmpg_members = NULL;
        gp->igmpg_next = NULL;
        return gp;
    }else
        return NULL;
    
}

void
ts_igmp_group_cleanup_snd_leave_v2(
    igmp_router_t* router,
    igmp_interface_t *ifp,
    igmp_group_t* gp,
    unsigned int igmp_from)
{
    igmp_group_t *g=NULL;
    int rv;

    if(NULL == ifp || NULL == gp) 
        return;
    #ifdef IGMP_MLD_DEBUG
    print_debug("ifp->igmpi_groups=%p,  gp=%p\n",ifp->igmpi_groups, gp);
    #endif
    
    if (ifp->igmpi_groups != gp){
        g=ifp->igmpi_groups;
        while((igmp_group_t *)g != gp)    //Modified by Stephen, 20140425, g->igmpg_next   to   g
            g=(igmp_group_t *)g->igmpg_next;
        
        #ifdef IGMP_MLD_DEBUG
        print_debug("ifp->igmpi_groups=%p,gp=%p\n", g, gp);
        #endif
        
        /* 表示没有成员在这个组下面了,删除组 */
        if(NULL == g->igmpg_members){
            #ifdef IGMP_MLD_DEBUG
            print_debug("%s %d\n", __func__, __LINE__);
            #endif
            //modified by king zhu @20140218 for mistake parameter
            rv = ts_bcm_igmp_group_ge_port_del(ntohl(gp->igmpg_addr.s_addr), 
                    ifp->igmpi_socket);
            #if 0
            rv = zon_bcm_igmp_group_ge_port_del(gp->igmpg_addr.s_addr, 
                    ifp->igmpi_socket, igmp_from);
            #endif
            if(0 != rv) {
                print_err("Error : IGMP GE port leave form multicast group!");
                return;
            }
            
            ts_igmprt_snd_leave(router, ifp, &gp->igmpg_addr, NULL, 0
                , IGMP_VERSION_2,  igmp_from);
            
            igmp_group_cleanup(ifp, gp);
        }else{
            #ifdef IGMP_MLD_DEBUG
            print_debug("igmpr_addr=0x%x,igmpr_from=0x%x\n"
                ,g->igmpg_members->igmpr_addr.s_addr
                ,g->igmpg_members->igmpr_from);
            #endif

        }
    }else{/*delete the head*/
        g=ifp->igmpi_groups;
        /* 表示没有成员在这个组下面了，删除组 */
        if(NULL == g->igmpg_members){
            #ifdef IGMP_MLD_DEBUG
            print_debug("There are no members in this group.");
            #endif
            //modified by king zhu @20140218 for mistake parameter
            rv = ts_bcm_igmp_group_ge_port_del(ntohl(gp->igmpg_addr.s_addr), 
                   ifp->igmpi_socket);
            #if 0
            rv = zon_bcm_igmp_group_ge_port_del(gp->igmpg_addr.s_addr, 
                    ifp->igmpi_socket, igmp_from);
            #endif
            if(0 != rv) {
                print_err("Error : IGMP GE port leave form multicast group!");
                return;
            }
            
            ts_igmprt_snd_leave(router, ifp, &gp->igmpg_addr, NULL, 0
                , IGMP_VERSION_2,  igmp_from);
            igmp_group_cleanup(ifp, gp);
        }else{
            #ifdef IGMP_MLD_DEBUG
            print_debug("igmpr_addr=0x%x,igmpr_from=0x%x\n"
                ,g->igmpg_members->igmpr_addr.s_addr
                ,g->igmpg_members->igmpr_from);
            #endif
        }
    } 
}

void
ts_igmprt_timer_snd_leave(igmp_router_t* igmprt, igmp_interface_t* ifp,
    struct in_addr *group, struct in_addr *sources, int numsrc, 
    unsigned char igmp_type, unsigned int igmp_from)
{
    #ifdef IGMP_MLD_DEBUG
    print_debug("ts_igmprt_timer_snd_leaves tart");
    print_debug(" numsrc =%d,  igmp_type=%d, igmp_from = 0x%x, group->s_addr  = %x"
        , numsrc, igmp_type, igmp_from,group->s_addr);
    #endif
    ts_igmprt_snd_leave(igmprt, ifp, group, sources, numsrc, igmp_type, igmp_from);
}

/*
 * void igmp_group_cleanup()
 *
 * Cleanup a group record
 */
void
igmp_group_cleanup(
    igmp_interface_t *ifp,
    igmp_group_t* gp)
{
    igmp_group_t *g;
    igmp_rep_t *rep, *rep1;
    igmp_src_t *src, *src1;
    
    if(NULL == ifp || NULL == gp) 
        return;
    #ifdef IGMP_MLD_DEBUG
    print_debug("-\n");
    #endif
#if 0
    assert(gp != NULL);
    assert(ifp != NULL);
#endif
    if (ifp->igmpi_groups != gp){
        g=ifp->igmpi_groups;
        while((igmp_group_t *)g->igmpg_next != gp)        
        g=(igmp_group_t *)g->igmpg_next;
        
        g->igmpg_next=gp->igmpg_next;
        
        rep = gp->igmpg_members;
        while(NULL != rep){
            rep1 = rep->igmpr_next;
            igmp_rep_cleanup(gp, rep);
            rep = rep1;
        }
        
        src = gp->igmpg_sources;
        while(NULL != src){
            src1 = src->igmps_next;
            igmp_src_cleanup(gp, src);
            src = src1;
        }
        
        free(gp);
    }else{/*delete the head*/
        g=ifp->igmpi_groups;
        ifp->igmpi_groups = (igmp_group_t *)g->igmpg_next;

        rep = g->igmpg_members;
        while(NULL != rep){
            rep1 = rep->igmpr_next;
            igmp_rep_cleanup(gp, rep);
            rep = rep1;
        }
        
        src = g->igmpg_sources;
        while(NULL != src){
            src1 = src->igmps_next;
            igmp_src_cleanup(gp, src);
            src = src1;
        }

        free(g);
    } 
}

/*
 * void igmp_group_print()
 *
 * Print a group record
 */
void
igmp_group_print(
    igmp_group_t* gp)
{
  igmp_src_t *src;
  igmp_rep_t *rep;
  zon_igmp_debug(LOG_DEBUG, "  %-16s %s %d\n", 
     inet_ntoa(gp->igmpg_addr),
     (gp->igmpg_fmode == IGMP_FMODE_EXCLUDE) ? "exclude" : "include",
     gp->igmpg_timer);

	 PRINT_LOG(PRINT_VAL, "	%-16s %s %d", 
		inet_ntoa(gp->igmpg_addr),
		(gp->igmpg_fmode == IGMP_FMODE_EXCLUDE) ? "exclude" : "include",
		gp->igmpg_timer);
  //?????????????????????
  #if 0
  if (gp->igmpg_sources != NULL)
    for (src=gp->igmpg_sources;src;src=(igmp_src_t *)src->igmps_next)
      printf("source : %s timer : %d\n",inet_ntoa(src->igmps_source.s_addr),src->igmps_timer);
   if (gp->igmpg_members != NULL)
    for (rep=gp->igmpg_members;rep;rep=(igmp_rep_t *)rep->igmpr_next)
      printf("member : %s \n",inet_ntoa(rep->igmpr_addr.s_addr));
  #endif
}

/******************************************************************************
 *
 * igmp interface routines 
 *
 *****************************************************************************/
/*
 * interface_t* 
 zon_igmprt_upstreamaddr_lookup_by_vlan()
 *
 * Lookup a upstream IP address, identified by VLAN ID
 */
unsigned long
ts_igmprt_upstreamaddr_lookup_by_vlan(
    igmp_router_t* igmprt, 
    unsigned short vlan_id)
{
    igmp_interface_t *ifp = NULL;

    //printf("%s %d\n", __func__, __LINE__);//king zhu debugs

    for (ifp = igmprt->igmprt_interfaces; ifp; ifp = ifp->igmpi_next)
        if (ifp->igmp_vlan == vlan_id){
            //return ifp->igmpi_addr.s_addr;
            return ifp->igmpi_router_addr.s_addr;
        }
        
    return 0;
}


/*
 * igmp_interface_t* zon_igmp_interface_create_by_vlan()
 *
 * Create and initialize interface record
 */
igmp_interface_t*
ts_igmp_interface_create_by_vlan(
    unsigned short vlan_id,
    char *ifname,
    unsigned short index,
    unsigned char up_or_down)
{
    igmp_interface_t* ifp;
    struct ip_mreq mreq;
    char ra[4];
    int i, prom;
    short flags;
  
      //printf("%s %d\n", __func__, __LINE__);//king zhu debugs
    if (((ifp = (igmp_interface_t*) malloc(sizeof(*ifp)))) == NULL){
        return NULL;
    }

    /* Allocate a buffer to receive igmp messages */ 
    ifp->igmpi_bufsize = MAX_MSGBUFSIZE/2;
    
    /* XXX Should make buffer slightly bigger for ip header */
    if ((ifp->igmpi_buf = (char*) malloc(ifp->igmpi_bufsize)) == NULL) {
        free(ifp);
        return NULL;
    }    

    /* Create a raw igmp socket */
    ifp->igmpi_socket = vlan_id;
    if (ifp->igmpi_socket <= 0 || ifp->igmpi_socket>4095) {
        printf("can't create socket,vlan=%d\n", vlan_id);
         free(ifp->igmpi_buf);
        free(ifp);
        return NULL;
    }
    /* Initialize all fields */
    //ifp->igmpi_addr.s_addr = ifaddr.s_addr;
    //king zhu, the parameter is evaluated VLAN ID temporarily
    ifp->igmpi_addr.s_addr = vlan_id;
    
    strncpy(ifp->igmpi_name, ifname, IFNAMSIZ);
    ifp->igmpi_groups = NULL;
    ifp->sch_group_query = NULL;
    
    #if 0
    if (ifp->igmpi_addr.s_addr == upstream){
        ifp->igmpi_type = UPSTREAM;
    }else{
       ifp->igmpi_type = DOWNSTREAM;
    }
    #endif
    #if 0
    if (up_or_down == UPSTREAM){
        ifp->igmpi_type = UPSTREAM;
    }else{
       ifp->igmpi_type = DOWNSTREAM;
    }
    #endif
    
    ifp->igmpi_isquerier = TRUE;
    ifp->igmpi_version = igmp_version; /*IGMP_VERSION_3;*/
    ifp->igmpi_qi = IGMP_DEF_QI;
    ifp->igmpi_qri = IGMP_DEF_QRI;
    ifp->igmpi_rv = IGMP_DEF_RV;
		ifp->igmpi_gmi = ifp->igmpi_rv * ifp->igmpi_qi + ifp->igmpi_qri;
    
    ifp->igmpi_ti_qi = 0;
    ifp->igmpi_next = NULL;

    #if 0
    /* Set router alert */
    ra[0] = 148;
    ra[1] = 4;
    ra[2] = 0;
    ra[3] = 0;
    setsockopt(ifp->igmpi_socket, IPPROTO_IP, IP_OPTIONS, ra, 4);
    #endif


    #if 0
    /* Set reuseaddr, ttl, loopback and set outgoing interface */
    i = 1;
    setsockopt(ifp->igmpi_socket, SOL_SOCKET, SO_REUSEADDR, 
        (void*)&i, sizeof(i));
    i = 1;
    setsockopt(ifp->igmpi_socket, IPPROTO_IP, IP_MULTICAST_TTL, 
        (void*)&i, sizeof(i));
    i = 1;
    setsockopt(ifp->igmpi_socket, IPPROTO_IP, IP_MULTICAST_LOOP, 
        (void*)&i, sizeof(i));
    setsockopt(ifp->igmpi_socket, IPPROTO_IP, IP_MULTICAST_IF, 
        (void*)&ifaddr, sizeof(ifaddr));
    #endif

    //setsockopt(ifp->igmpi_socket, IPPROTO_IP, IP_RECVIF, &i, sizeof(i));
    /* Add membership to ALL_ROUTERS and ALL_ROUTERS_V3 on this interface */
    #if 0
    mreq.imr_multiaddr.s_addr = inet_addr(IGMP_ALL_ROUTERS);
    mreq.imr_interface.s_addr = ifaddr.s_addr;/*htonl(0);*/
    setsockopt(ifp->igmpi_socket, IPPROTO_IP, IP_ADD_MEMBERSHIP, 
        (void*)&mreq, sizeof(mreq));
    mreq.imr_multiaddr.s_addr = inet_addr(IGMP_ALL_ROUTERS_V3);
    mreq.imr_interface.s_addr = ifaddr.s_addr;/*htonl(0);*/
    setsockopt(ifp->igmpi_socket, IPPROTO_IP, IP_ADD_MEMBERSHIP, 
        (void*)&mreq, sizeof(mreq));
    #endif

    /* Tell the kernel this interface belongs to a multicast router */
    //mrouter_onoff(ifp->igmpi_socket,1);
    ifp->igmpi_index = index;
    
    /* Set the interface flags to receive all multicast packets */
    #if 0
    ifp->igmpi_save_flags = get_interface_flags(ifname);
    if (ifp->igmpi_save_flags != -1) {
        set_interface_flags(ifname, ifp->igmpi_save_flags | IFF_ALLMULTI | IFF_PROMISC);
    }
    #endif
      //printf("%s %d\n", __func__, __LINE__);//stephen debugs
    return ifp;
}

/******************************************************************************
 *
 * igmp interface routines 
 *
 *****************************************************************************/

/*
 * igmp_interface_t* igmp_interface_create()
 *
 * Create and initialize interface record
 */
igmp_interface_t*
igmp_interface_create(
    struct in_addr ifaddr,
    char *ifname,
    vifi_t index)
{
  igmp_interface_t* ifp;
  struct ip_mreq mreq;
  char ra[4];
  int i, prom;
  short flags;
  
    if (((ifp = (igmp_interface_t*) malloc(sizeof(*ifp)))) == NULL)
        return NULL;

    /* Allocate a buffer to receive igmp messages */ 
    ifp->igmpi_bufsize = MAX_MSGBUFSIZE/2;
    #if 0
    ifp->igmpi_bufsize = get_interface_mtu(ifname);
    if (ifp->igmpi_bufsize == -1)
        ifp->igmpi_bufsize = MAX_MSGBUFSIZE;
    #endif
    
    /* XXX Should make buffer slightly bigger for ip header */
    if ((ifp->igmpi_buf = (char*) malloc(ifp->igmpi_bufsize)) == NULL) {
        free(ifp);
        return NULL;
    }    

    /* Create a raw igmp socket */
    ifp->igmpi_socket = socket(AF_INET, SOCK_RAW, IPPROTO_IGMP);
    if (ifp->igmpi_socket == -1) {
        printf("can't create socket \n");
         free(ifp->igmpi_buf);
        free(ifp);
        return NULL;
    }
    /* Initialize all fields */
    ifp->igmpi_addr.s_addr = ifaddr.s_addr;
    strncpy(ifp->igmpi_name, ifname, IFNAMSIZ);
    ifp->igmpi_groups = NULL;
    ifp->sch_group_query = NULL;
    if (ifp->igmpi_addr.s_addr == upstream){
        ifp->igmpi_type = UPSTREAM;
    }else{
       ifp->igmpi_type = DOWNSTREAM;
    }
    ifp->igmpi_isquerier = TRUE;
      ifp->igmpi_version = igmp_version; /*IGMP_VERSION_3;*/
    ifp->igmpi_qi = IGMP_DEF_QI;
    ifp->igmpi_qri = IGMP_DEF_QRI;
    ifp->igmpi_rv = IGMP_DEF_RV;
    ifp->igmpi_gmi = ifp->igmpi_rv * ifp->igmpi_qi + ifp->igmpi_qri;
    ifp->igmpi_ti_qi = 0;
    ifp->igmpi_next = NULL;

    /* Set router alert */
    ra[0] = 148;
    ra[1] = 4;
    ra[2] = 0;
    ra[3] = 0;
    setsockopt(ifp->igmpi_socket, IPPROTO_IP, IP_OPTIONS, ra, 4);


    /* Set reuseaddr, ttl, loopback and set outgoing interface */
    i = 1;
    setsockopt(ifp->igmpi_socket, SOL_SOCKET, SO_REUSEADDR, 
        (void*)&i, sizeof(i));
    i = 1;
    setsockopt(ifp->igmpi_socket, IPPROTO_IP, IP_MULTICAST_TTL, 
        (void*)&i, sizeof(i));
    i = 1;
    setsockopt(ifp->igmpi_socket, IPPROTO_IP, IP_MULTICAST_LOOP, 
        (void*)&i, sizeof(i));
    setsockopt(ifp->igmpi_socket, IPPROTO_IP, IP_MULTICAST_IF, 
        (void*)&ifaddr, sizeof(ifaddr));

    //setsockopt(ifp->igmpi_socket, IPPROTO_IP, IP_RECVIF, &i, sizeof(i));
    /* Add membership to ALL_ROUTERS and ALL_ROUTERS_V3 on this interface */
    mreq.imr_multiaddr.s_addr = inet_addr(IGMP_ALL_ROUTERS);
    mreq.imr_interface.s_addr = ifaddr.s_addr;/*htonl(0);*/
    setsockopt(ifp->igmpi_socket, IPPROTO_IP, IP_ADD_MEMBERSHIP, 
        (void*)&mreq, sizeof(mreq));
    mreq.imr_multiaddr.s_addr = inet_addr(IGMP_ALL_ROUTERS_V3);
    mreq.imr_interface.s_addr = ifaddr.s_addr;/*htonl(0);*/
    setsockopt(ifp->igmpi_socket, IPPROTO_IP, IP_ADD_MEMBERSHIP, 
        (void*)&mreq, sizeof(mreq));

    /* Tell the kernel this interface belongs to a multicast router */
    mrouter_onoff(ifp->igmpi_socket,1);
    ifp->igmpi_index = index;
    
    /* Set the interface flags to receive all multicast packets */
    ifp->igmpi_save_flags = get_interface_flags(ifname);
    if (ifp->igmpi_save_flags != -1) {
        set_interface_flags(ifname, ifp->igmpi_save_flags | IFF_ALLMULTI | IFF_PROMISC);
    }

    return ifp;
}


/*
 * void igmp_interface_cleanup()
 *
 * Cleanup an interface 
 */
void
igmp_interface_cleanup(igmp_interface_t* ifp)
{
    igmp_group_t* gp,*gp2;

    assert(ifp != NULL);
    LOG((LOG_DEBUG, "igmp_interface_cleanup: %s\n", inet_ntoa(ifp->igmpi_addr)));

    /* Cleanup all groups */
    gp=ifp->igmpi_groups;
    ifp->igmpi_groups = NULL;
    while(gp != NULL){
        gp2=gp;
        gp=gp->igmpg_next;
        free(gp2);
    }
    /* Tell the kernel the multicast router is no more */
    mrouter_onoff(ifp->igmpi_socket, 0);
    close(ifp->igmpi_socket);

    if(NULL != ifp->igmpi_buf){
         free(ifp->igmpi_buf);
    }

    /* If we managed to get/set the interface flags, revert */
    if (ifp->igmpi_save_flags != -1)
        set_interface_flags(ifp->igmpi_name, ifp->igmpi_save_flags);
    free(ifp);
}

/*
 * void zon_igmp_interface_cleanup()
 *
 * Cleanup an interface 
 */
void
zon_igmp_interface_cleanup(igmp_interface_t* ifp)
{
    igmp_group_t* gp,*gp2;

    if(NULL == ifp){
        return;
    }
      //printf("%s %d\n", __func__, __LINE__);//king zhu debugs

    /* Cleanup all groups */
    gp=ifp->igmpi_groups;
    ifp->igmpi_groups = NULL;
    while(gp != NULL){
        gp2=gp;
        gp=gp->igmpg_next;
        free(gp2);
    }
      //printf("%s %d\n", __func__, __LINE__);//king zhu debugs
    usleep(10);

    if(NULL != ifp->igmpi_buf)
         free(ifp->igmpi_buf);
      //printf("%s %d\n", __func__, __LINE__);//king zhu debugs
    usleep(10);

    free(ifp);
      //printf("%s %d\n", __func__, __LINE__);//king zhu debugs
    usleep(10);

    return;
}


void
zon_igmp_cli_interface_cleanup(igmp_interface_t* ifp)
{
    igmp_router_t* igmprt;
    igmp_interface_t* ifp1;

    igmprt = &router;
    
    if(ifp != igmprt->igmprt_interfaces){
        for (ifp1 = igmprt->igmprt_interfaces
            ; ifp1->igmpi_next != ifp 
            ; ifp1=ifp1->igmpi_next) {;}
            printf("%s %d\n", __func__, __LINE__);//king zhu debugs
            //sleep(1);
            ifp1->igmpi_next = ifp->igmpi_next;
            zon_igmp_interface_cleanup(ifp);
            printf("%s %d\n", __func__, __LINE__);//king zhu debugs
            //sleep(1);
            return;
    }else{
        printf("%s %d\n", __func__, __LINE__);//king zhu debugs
        //sleep(1);
        ifp1 = igmprt->igmprt_interfaces;
        igmprt->igmprt_interfaces = ifp1->igmpi_next;
        zon_igmp_interface_cleanup(ifp);
        
        return;
    }

    #if 0
    igmp_group_t* gp,*gp2;
    igmp_rep_t *gm, *gm2;
    igmp_src_t    *gs, *gs2;
    sch_query_t    *sch, *sch2;             

    //LOG((LOG_DEBUG, "igmp_interface_cleanup: %s\n", inet_ntoa(ifp->igmpi_addr)));
    zon_igmp_debug(LOG_DEBUG,"%s %d\n", __func__, __LINE__); 
    if(NULL == ifp){
        return;
    }

    /* Cleanup all groups */
    gp=ifp->igmpi_groups;
    ifp->igmpi_groups = NULL;
    while(gp != NULL){
        gp2=gp;
        gp=gp->igmpg_next;
        
        #if 0
        gm = gp2->igmpg_members;
        while(gm != NULL){
            gm2 = gm;
            gm = gm->igmpr_next;

            zon_bcm_igmp_group_pon_port_del(gp2->igmpg_addr.s_addr
                , ifp->igmpi_socket, gm->igmpr_from);
            
            zon_igmp_debug(LOG_DEBUG,"%s %d\n", __func__, __LINE__); 
            free(gm2);
        }
        
        gs = gp2->igmpg_sources;
        while(gs != NULL){
            gs2 = gs;
            gs = gs->igmps_next;
            free(gs2);
        }
        zon_igmp_debug(LOG_DEBUG,"%s %d\n", __func__, __LINE__); 
        
        zon_bcm_igmp_group_ge_port_del(gp2->igmpg_addr.s_addr, ifp->igmpi_socket);

        zon_igmp_debug(LOG_DEBUG,"%s %d\n", __func__, __LINE__); 
#endif
        free(gp2);
    }

    zon_igmp_debug(LOG_DEBUG,"%s %d\n", __func__, __LINE__); 

    #if 0
    sch = ifp->sch_group_query;
    ifp->sch_group_query = NULL;
    while(sch != NULL){
        sch2=sch;
        sch=sch->sch_next;
        
        free(sch2);
    }
    zon_igmp_debug(LOG_DEBUG,"%s %d\n", __func__, __LINE__); 
    #endif

    if(NULL != ifp->igmpi_buf){
         free(ifp->igmpi_buf);
    }
    zon_igmp_debug(LOG_DEBUG,"%s %d\n", __func__, __LINE__); 

    free(ifp);

    ifp=NULL;
    zon_igmp_debug(LOG_DEBUG,"%s %d\n", __func__, __LINE__); 
    #endif
    
    return;
}

/*
 * igmp_group_t* zon_igmp_interface_group_add()
 *
 * Add a group to the set of groups of an interface
 */
igmp_group_t*
ts_igmp_interface_group_add(
    igmp_router_t* router,
    igmp_interface_t *ifp,
    struct in_addr groupaddr,
    unsigned int igmp_from,
    unsigned char *igmp_first)
{
    igmp_group_t* gp = NULL;
    struct ip_mreq mreq;
    igmp_interface_t* upstream_interface = NULL;
    struct in_addr up;
    unsigned long igmp_upstream;
    unsigned char mac_address[6];
    unsigned short vlan_id;
    int rv;    

    if(NULL == ifp || NULL == router)
    {
        return NULL;
    }
    
    /* Return the group if it's already present */
    //检查上行GE口是否加入组播组
    if (NULL != (gp = igmp_interface_group_lookup(ifp, groupaddr))){
        rv = igmp_sw_group_ge_pon_port_add(ntohl(groupaddr.s_addr), ifp->igmpi_socket,igmp_from);
        if(0 != rv){
            print_err("rv=%d, the GE port not join in multicast group!\n",rv);
            return NULL;
        }
        return gp;
    }

    
    /* Create the group and add to the set */ 
    if (gp = igmp_group_create(groupaddr)) {
            if(NULL == gp)
                return NULL;
            gp->igmpg_next = ifp->igmpi_groups;
            ifp->igmpi_groups = gp;
            /* 看switch的组播记录中有没有建立组播组 */
            rv = igmp_sw_group_lookup_creat(ntohl(groupaddr.s_addr), ifp->igmpi_socket);
            if(0 != rv){
                print_err("rv=%d , group lookup creat fail!\n", rv);
                return NULL;
            }
            
            /* 在这要将上行的GE/XGE口的端口加入这个组播组 */
            rv = igmp_sw_group_ge_pon_port_add(ntohl(groupaddr.s_addr), ifp->igmpi_socket,igmp_from);
            if(0 != rv){
                print_err("rv=%d , group lookup join fail!\n", rv);
                return NULL;
            }
        *igmp_first = TRUE;
        return gp;
    }
}


#if 0    
/*
 *  Add by sammy@2018/8/8 for proxy report IGMP V3
*/
igmp_group_t*
igmp_proxy_interface_group_add_v3(
    igmp_router_t* router,
    igmp_interface_t *ifp,
    struct in_addr groupaddr,
    unsigned int igmp_from,
    unsigned char *igmp_first)
{
    igmp_group_t* gp = NULL;
    struct ip_mreq mreq;
    igmp_interface_t* upstream_interface = NULL;
    struct in_addr up;
    unsigned long igmp_upstream;
    unsigned char mac_address[6];
    unsigned short vlan_id;
    int rv;    

    if(NULL == ifp || NULL == router)
    {
        return NULL;
    }
    
    /* Return the group if it's already present */
    //检查上行GE口是否加入组播组
    if (NULL != (gp = igmp_interface_group_lookup(ifp, groupaddr))){
        rv = igmp_sw_group_ge_port_add(ntohl(groupaddr.s_addr), ifp->igmpi_socket);
        if(0 != rv){
            print_err("rv=%d, the GE port not join in multicast group!\n",rv);
            return NULL;
        }
        return gp;
    }

    
    /* Create the group and add to the set */ 
    if (gp = igmp_group_create(groupaddr)) {
            if(NULL == gp)
                return NULL;
            gp->igmpg_next = ifp->igmpi_groups;
            ifp->igmpi_groups = gp;
            /* 看switch的组播记录中有没有建立组播组 */
            rv = igmp_sw_group_lookup_creat(ntohl(groupaddr.s_addr), ifp->igmpi_socket);
            if(0 != rv){
                print_err("rv=%d , group lookup creat fail!\n", rv);
                return NULL;
            }
            
            /* 在这要将上行的GE口的端口加入这个组播组 */
            rv = igmp_sw_group_ge_port_add(ntohl(groupaddr.s_addr), ifp->igmpi_socket);
            if(0 != rv){
                print_err("rv=%d , group lookup join fail!\n", rv);
                return NULL;
            }
        *igmp_first = TRUE;
        return gp;
    }
}
#endif

    
igmp_group_t*
igmp_interface_group_add(
    igmp_router_t* router,
    igmp_interface_t *ifp,
    struct in_addr groupaddr,
    unsigned int igmp_from)
{
    igmp_group_t* gp;
    struct ip_mreq mreq;
    igmp_interface_t* upstream_interface;
    struct in_addr up;
    unsigned long igmp_upstream;
    unsigned char mac_address[6];
    unsigned short vlan_id;
    int rv;    

    //print_debug("-\n");
    //assert(ifp != NULL);
    if(NULL == ifp || NULL == router)
    {
        return NULL;
    }
    
    print_debug("-\n");
    /* Return the group if it's already present */
    if (gp = igmp_interface_group_lookup(ifp, groupaddr))
        return gp;
    print_debug("-\n");
    /* Create the group and add to the set */ 
    if (gp = igmp_group_create(groupaddr)) {
        if( NULL == gp ){
            print_err("Error : IGMP v3 create group fail!");
            return NULL;
        }
        gp->igmpg_next = ifp->igmpi_groups;
        ifp->igmpi_groups = gp;

        /* 看switch的组播记录中有没有建立组播组(这个建立必须和swich进行联动，
            即这个记录表示switch的真实情况) */
        //Modefine by sammy@2018/7/31 
        //rv = ts_bcm_igmp_group_lookup_creat(groupaddr.s_addr, ifp->igmpi_socket);
        rv = igmp_sw_group_lookup_creat(ntohl(groupaddr.s_addr), ifp->igmpi_socket);
        if(0 != rv){
            print_err("Error : IGMP add group fail!");
            return NULL;
        }
        /* 在这要将上行的GE口的端口加入这个组播组 */
        //Modefine by sammy@2018/7/31 
        //rv = ts_bcm_igmp_group_ge_port_add(groupaddr.s_addr, ifp->igmpi_socket);
        rv = igmp_sw_group_ge_port_add(ntohl(groupaddr.s_addr), ifp->igmpi_socket);
        if(0 != rv){
            print_err("Error : IGMP join group fail!");
            return NULL;
        }
        #if 0
        vlan_id = ifp->igmpi_socket;
        igmp_upstream = zon_igmprt_upstreamaddr_lookup_by_vlan(router, vlan_id);

        zon_igmp_debug(LOG_DEBUG, "%s %d, igmp_upstream=0x%x, vlan_id=%d\n", __func__, __LINE__
            , igmp_upstream, vlan_id);

        /*add group to the set of groups of upstream interface*/
        mreq.imr_multiaddr.s_addr = groupaddr.s_addr;
        //mreq.imr_interface.s_addr = upstream;  
        mreq.imr_interface.s_addr = igmp_upstream;
        print_debug("-\n");
        #if 0
        if ((VALID_ADDR(mreq.imr_multiaddr)) 
            && (ifp->igmpi_addr.s_addr != upstream)) {
        #endif
        //notes by king zhu: 看这个接口是不是上行接口，如果不是，
        //要更新上行接口的组播路由表
        //还要foward这个消息???
        if ((VALID_ADDR(mreq.imr_multiaddr)) 
            && (ifp->igmpi_addr.s_addr != igmp_upstream)) {
          //up.s_addr = upstream;
          up.s_addr = igmp_upstream;
          upstream_interface = igmprt_interface_lookup(router,up);
          print_debug("-\n");
          if(NULL == igmp_interface_group_lookup(upstream_interface,mreq.imr_multiaddr)) {
              print_debug("-\n");
              usleep(100000);

                
              //at here, need to add a mroute in BCM56334
              rv = broadcom_mcast_group_create(vlan_id, mac_address);
              if(0 != rv){
                return NULL;
              }
                
            #if 0
            if (setsockopt(router->igmprt_up_socket, IPPROTO_IP, IP_ADD_MEMBERSHIP, (void *) &mreq, sizeof(mreq)) < 0) { 
              perror("setsockopt - IP_ADD_MEMBERSHIP");
              exit(1);
            }
            #endif
          }
        } 
    }
#endif
    return gp;
}
}

/*
 * igmp_group_t* igmp_interface_group_lookup()
 *
 * Lookup a group in the grouptable of an interface
 */
igmp_group_t*
igmp_interface_group_lookup(
    igmp_interface_t *ifp,
    struct in_addr groupaddr)
{
    igmp_group_t* gp = NULL;

    if(NULL == ifp){
        return NULL; 
    }
    #ifdef IGMP_MLD_DEBUG
    print_debug(" groupaddr.s_addr=0x%x\n",groupaddr.s_addr);
    #endif
    
    for (gp = ifp->igmpi_groups; gp; gp = gp->igmpg_next){
        if (gp->igmpg_addr.s_addr == groupaddr.s_addr){
            #ifdef IGMP_MLD_DEBUG
            print_debug(" igmpg_addr.s_addr=0x%x\n", gp->igmpg_addr.s_addr);
            #endif
            return gp;
        }
    }
    #ifdef IGMP_MLD_DEBUG
    print_debug("igmp_interface_group_lookup done!\n");
    #endif 
    return NULL; 
}

/*
 * void igmp_interface_membership_report_v12()
 *
 * Process a v1/v2 membership report
 */
void
igmp_interface_membership_report_v12(
    igmp_router_t* router,    
    igmp_interface_t* ifp,
    struct in_addr src,
    igmpr_t* report,
    int len)
{
    igmp_group_t* gp = 0;
    igmp_rep_t *rep;

    print_debug("-\n");
    zon_igmp_debug(LOG_DEBUG, "src=0x%x, igmpr_type=0x%x, len=%d\n"
        , src.s_addr, report->igmpr_type, len);
    zon_igmp_debug(LOG_DEBUG, "report->igmpr_group=0x%x\n"
        , report->igmpr_group.s_addr);

    /* Ignore a report for a non-multicast address */ 
    if (! IN_MULTICAST(ntohl(report->igmpr_group.s_addr))){
        print_debug("-\n");
        //usleep(1000);    
        return;
    }
    print_debug("-\n");
    //usleep(1000);    
    /* Find the group, and if not present, add it */
    //if (NULL == (gp = igmp_interface_group_add(router,ifp, report->igmpr_group))){
    //    print_debug("-\n");
    //    usleep(1000);    
    //    return;
    //}
    print_debug("-\n");
    //usleep(1000);    
    /* find the member and add it if not present*/
    //notes by king zhu, src表示是哪个主机报告的
    rep=igmp_group_rep_add(gp,src);

    print_debug("-\n");
    //usleep(1000);    

    /* Consider this to be a v3 is_ex{} report */
    igmp_group_handle_isex(router,ifp, gp, 0, NULL);

    print_debug("-\n");
    //usleep(1000);    
}

/* 
porxy mode:
此函数处理igmp V2的leave报文 
*/
void
ts_igmp_interface_membership_leave_v2(
    igmp_router_t* router,    
    igmp_interface_t* ifp,
    struct in_addr src,
    igmpr_t* report,
    int len,
    unsigned int igmp_from)
{
    igmp_group_t* gp = NULL;
    igmp_rep_t *rep = NULL;
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("src=0x%x, igmpr_type=0x%x, len=%d\n", src.s_addr, report->igmpr_type, len);
    print_debug("report->igmpr_group=0x%x\n", report->igmpr_group.s_addr);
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
    if(NULL == gp){
        return;
    }
    
    /* find the member and add it if not present*/
    //notes by king zhu, src表示是哪个主机报告的
    ts_igmp_group_rep_del_v2(gp,src, igmp_from, ifp->igmpi_socket);
    //rep=igmp_group_rep_add(gp,src);
    

    //usleep(1000);
    /* Consider this to be a v3 is_in{} report */
    igmp_group_handle_isin(router,ifp, gp, 0, NULL);

    ts_igmp_group_cleanup_snd_leave_v2(router,ifp, gp, igmp_from);
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("-\n");
    #endif
}

/*
 * void igmp_interface_membership_report_v12()
 *
 * Process a v1/v2 membership report
 */
void
ts_igmp_interface_membership_report_v12(
    igmp_router_t* router,    
    igmp_interface_t* ifp,
    struct in_addr src,
    igmpr_t* report,
    int len,    
    unsigned int igmp_from)
{
    igmp_group_t* gp = NULL;
    igmp_rep_t *rep = NULL;
    unsigned char igmp_first=FALSE;
    unsigned char onu_auth_mode;
    int rv;
    int pon_id, onu_id, port_id;
    unsigned long host_ip; //Add by sammy@2018/8/9
    
    #ifdef IGMP_MLD_DEBUG    
    print_debug("src=0x%x, igmpr_type=0x%x, len=%d\n", src.s_addr, report->igmpr_type, len);
    print_debug("igmp_from=0x%x report->igmpr_group=0x%x\n", igmp_from, report->igmpr_group.s_addr);
    #endif
    
    /* Ignore a report for a non-multicast address */
    /* IN_MULTICAST = ((((long int) (a)) & 0xf0000000) == 0xe0000000) */
    if (! IN_MULTICAST(ntohl(report->igmpr_group.s_addr))){
        return;
    }
    
    //Add by sammy@2018/8/10 for check host_ip config
    if(FALSE == ts_igmp_get_vlan_host_ip(ifp->igmpi_socket, &host_ip)){
        print_err("Error : IGMP proxy host ip is not configured!");
        return;
    }
    
    /* Find the group, and if not present, add it */
    if (NULL == (gp = ts_igmp_interface_group_add(router, ifp
        , report->igmpr_group, igmp_from, &igmp_first))){
        print_err("Error : IGMP group add fail!s");
        return;
    }

    /* find the member(ONU) and add it if not present*/
    rep=ts_igmp_group_rep_add(gp,src, igmp_from, ifp->igmpi_socket);
  
    /* Consider this to be a v3 is_ex{} report */
    igmp_group_handle_isex(router,ifp, gp, 0, NULL);
    
    
    /* first report ,and send to GE/XGE */
    if(TRUE == igmp_first){
        ts_igmprt_snd_report(router, ifp, &gp->igmpg_addr
            , NULL, 0, IGMP_VERSION_2, igmp_from);
    }

}

/*
 * void igmp_interface_membership_report_v3()
 *
 * Process a v3 membership report :only a group record in the report
 * len :will be used in the Baal implementation
 */
void
igmp_interface_membership_report_v3(
                    igmp_router_t* router,
                    igmp_interface_t* ifp,
                    struct in_addr src,/* addresse membre */
                    igmp_report_t* report,
                    int len)
{
    igmp_group_t* gp;
    igmp_rep_t *rep;
    u_short numsrc;
    u_short numgrps;
    u_char type;
    int i;
    unsigned short vlan_id;
    unsigned long igmp_upstream;

    print_debug("-\n");
    
    vlan_id = ifp->igmpi_socket;
    igmp_upstream = ts_igmprt_upstreamaddr_lookup_by_vlan(router, vlan_id);
    
    if ((ifp->igmpi_addr.s_addr == igmp_upstream) 
        && (src.s_addr != igmp_upstream) 
        && (VALID_ADDR(report->igmpr_group[0].igmpg_group))){
        forward_upstream = 1;
    }
    
    #if 0
    if ((ifp->igmpi_addr.s_addr == upstream) 
        && (src.s_addr != upstream) 
        && (VALID_ADDR(report->igmpr_group[0].igmpg_group))){
       forward_upstream = 1;
    }
    #endif
    
    numgrps = ntohs(report->igmpr_numgrps);
    zon_igmp_debug(LOG_DEBUG, "%s %d, numgrps=%d\n", __func__, __LINE__, numgrps);
    for (i=0; i < numgrps;i++){
        /* Ignore a report for a non-multicast address */ 
        if (! IN_MULTICAST(ntohl(report->igmpr_group[i].igmpg_group.s_addr)))
            return;
        //printf("group :%s\n",inet_ntoa(report->igmpr_group[i].igmpg_group));
        /* Find the group, and if not present, add it */
        //if ((gp = igmp_interface_group_add(router,ifp, report->igmpr_group[i].igmpg_group)) == NULL)
        //    return;
            /* find the source of the report and add it if not present*/
        /*if (src.s_addr != ifp->igmpi_addr.s_addr) */
        rep=igmp_group_rep_add(gp,src);
        /* Find the group record type */
        type   = (u_char)report->igmpr_group[i].igmpg_type;
        numsrc = ntohs(report->igmpr_group[i].igmpg_numsrc);
        zon_igmp_debug(LOG_DEBUG, "%s %d, type=%d, numsrc=%d\n", __func__, __LINE__
            , type, numsrc);
        switch(type) {
        case 1 : /* an IS_IN report */
          igmp_group_handle_isin(router,ifp,gp,numsrc,(struct in_addr *) &report->igmpr_group[i].igmpg_sources);
          break;
        case 2 : /* an IS_EX report */
          igmp_group_handle_isex(router,ifp,gp,numsrc,(struct in_addr *) &report->igmpr_group[i].igmpg_sources);
          break;
        case 3: /* an TO_IN report */
          igmp_group_handle_toin(router,ifp,gp,numsrc,(struct in_addr *)&report->igmpr_group[i].igmpg_sources);
          break;
        case 4: /* an TO_EX report */
          igmp_group_handle_toex(router,ifp,gp,numsrc,(struct in_addr *)&report->igmpr_group[i].igmpg_sources);
          break;
        case 5: /* an ALLOW report */
          igmp_group_handle_allow(router,ifp,gp,numsrc,(struct in_addr *)&report->igmpr_group[i].igmpg_sources);
          break;
        case 6: /* an BLOCK report */
          igmp_group_handle_block(router,ifp,gp,numsrc,(struct in_addr *)&report->igmpr_group[i].igmpg_sources);
          break;
        default:
          LOG((LOG_INFO, "igmp_interface_membership_report_v3: group record type undefined"));
          break;
        }
    }

}


/* Add by sammy@2018/9/7 for igmp-v3 report ,
 * because v3 source filtering not support now.
 * Function :void ts_igmp_group_cleanup_snd_leave_v3()
 */
void
ts_igmp_group_cleanup_snd_leave_v3(
    igmp_router_t* router,
    igmp_interface_t *ifp,
    igmp_group_t* gp,
    unsigned int igmp_from,
    struct in_addr *igmpg_src,
    u_short numsrc)
{
    igmp_group_t *g=NULL;
    int rv;

    if(NULL == ifp || NULL == gp || NULL == igmpg_src ||NULL == gp) 
        return;
    
    if (ifp->igmpi_groups != gp){
        g=ifp->igmpi_groups;
        while((igmp_group_t *)g != gp)    
            g=(igmp_group_t *)g->igmpg_next;
        
        if(NULL == g->igmpg_members){

            rv = ts_bcm_igmp_group_ge_port_del(ntohl(gp->igmpg_addr.s_addr), 
                    ifp->igmpi_socket);
            if(0 != rv) {
                print_err("Error : IGMP GE port leave form multicast group!");
                return;
            }
            /*  Change by sammy@2018/9/8
             *  现在暂不支持V3源选择，则加入组播组的时候，proxy上报一个TO_IN(G,{})表示leave所有源
             *  所以numsrc =0
            */
            ts_igmprt_snd_leave(router, ifp, &gp->igmpg_addr, igmpg_src, 0
                , IGMP_VERSION_3,  igmp_from);
            
            igmp_group_cleanup(ifp, gp);
        }else{
#ifdef IGMP_MLD_DEBUG
            print_debug("igmpr_addr=0x%x,igmpr_from=0x%x\n"
                ,g->igmpg_members->igmpr_addr.s_addr
                ,g->igmpg_members->igmpr_from);
#endif

        }
    }else{/*delete the head*/
        g=ifp->igmpi_groups;
        if(NULL == g->igmpg_members){
            rv = ts_bcm_igmp_group_ge_port_del(ntohl(gp->igmpg_addr.s_addr), 
                   ifp->igmpi_socket);

            if(0 != rv) {
                print_err("Error : IGMP GE port leave form multicast group!");
                return;
            }
            
             ts_igmprt_snd_leave(router, ifp, &gp->igmpg_addr, igmpg_src, numsrc
                , IGMP_VERSION_3,  igmp_from);
            igmp_group_cleanup(ifp, gp);
        }else{
#ifdef IGMP_MLD_DEBUG
            print_debug("igmpr_addr=0x%x,igmpr_from=0x%x\n"
                ,g->igmpg_members->igmpr_addr.s_addr
                ,g->igmpg_members->igmpr_from);
#endif
        }
    } 
}


/* Add by sammy@2018/9/7 for igmp-v3 report ,
 * because v3 source filtering not support now.
 * Function :void ts_igmp_proxy_report_v3_join/leave_group()
 */
void ts_igmp_proxy_report_v3_join_group(
    igmp_router_t* router,    
    igmp_interface_t* ifp,
    struct in_addr src,
    struct in_addr igmp_group,   
    unsigned int igmp_from,
    struct in_addr *igmpg_src,
    u_short numsrc)
{
    igmp_group_t* gp = NULL;
    igmp_rep_t *rep = NULL;
    unsigned char igmp_first=FALSE;
    int rv = 0;
    unsigned long host_ip; //Add by sammy@2018/8/9


    if(FALSE == ts_igmp_get_vlan_host_ip(ifp->igmpi_socket, &host_ip)){
        print_err("Error : IGMP proxy host ip is not configured!");
        return;
    }
    
    if (NULL == (gp = ts_igmp_interface_group_add(router, ifp
        , igmp_group, igmp_from, &igmp_first))){
        print_err("Error : IGMP group add fail!s");
        return;
    }

    rep=ts_igmp_group_rep_add(gp,src, igmp_from, ifp->igmpi_socket);
  
    igmp_group_handle_isex(router,ifp, gp, 0, NULL);
    
    if(TRUE == igmp_first){
         /*  Change by sammy@2018/9/8
          *  现在暂不支持V3源选择，则加入组播组的时候，proxy上报一个IS_EX(G,{})表示接收所有源
          *  所以numsrc =0
         */
        ts_igmprt_snd_report(router, ifp, &gp->igmpg_addr
            , igmpg_src, 0, IGMP_VERSION_3, igmp_from);
    }

}

void ts_igmp_proxy_report_v3_leave_group(
    igmp_router_t* router,    
    igmp_interface_t* ifp,
    struct in_addr src,
    struct in_addr igmp_group,   
    unsigned int igmp_from,
    struct in_addr *igmpg_src,
    u_short numsrc)
{
    igmp_group_t* gp = NULL;
    igmp_rep_t *rep = NULL;
    unsigned char igmp_first=FALSE;
    int rv = 0;
    unsigned long host_ip; //Add by sammy@2018/8/9

    gp = igmp_interface_group_lookup(ifp, igmp_group);
    if(NULL == gp){
        return;
    }

    ts_igmp_group_rep_del_v2(gp,src, igmp_from, ifp->igmpi_socket);

    igmp_group_handle_isin(router,ifp, gp, 0, NULL);

    print_debug("router=%p, ifp=%p,igmp_from=0x%x,igmpg_src=%p,numsrc=%d"
        ,router,ifp,igmp_from,igmpg_src,numsrc);

    ts_igmp_group_cleanup_snd_leave_v3(router,ifp, gp, igmp_from,igmpg_src,numsrc);

}





/*
 * void igmp_interface_membership_report_v3()
 *
 * Process a v3 membership report :only a group record in the report
 * len :will be used in the Baal implementation
 */
void
ts_igmp_interface_membership_report_v3(
                    igmp_router_t* router,
                    igmp_interface_t* ifp,
                    struct in_addr src,/* addresse membre */
                    igmp_report_t* report,
                    int len,
                    unsigned int igmp_from)
{
    igmp_group_t* gp = NULL;
    igmp_rep_t *rep = NULL;
    u_short numsrc;
    u_short numgrps;
    u_char type;
    int i;
    unsigned short vlan_id;
    unsigned long igmp_upstream;
    unsigned char igmp_first = FALSE;

    //Add by sammy@2018/8/14
    struct in_addr  igmpv3_group, *igmpg_src = NULL;
    unsigned char *pgroup = NULL, *p_temp = NULL;
    unsigned int aux_len = 0;

    #ifdef IGMP_MLD_DEBUG    
    print_debug("src=0x%x, igmpr_type=0x%x, len=%d\n"
        , src.s_addr, report->igmpr_type, len);
    print_debug("igmp_from=0x%x, report->igmpr_group.igmpg_sources[0].s_addr=0x%x \n"
        , igmp_from, report->igmpr_group[0].igmpg_sources[0].s_addr);
    #endif
    
    #if 0
    vlan_id = ifp->igmpi_socket;
    igmp_upstream = zon_igmprt_upstreamaddr_lookup_by_vlan(router, vlan_id);
    
    if ((ifp->igmpi_addr.s_addr == igmp_upstream) 
        && (src.s_addr != igmp_upstream) 
        && (VALID_ADDR(report->igmpr_group[0].igmpg_group))){
        forward_upstream = 1;
    }
    #endif
    
    #if 0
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
        return;
    }

    pgroup = report->igmpr_group;
    
    #ifdef IGMP_MLD_DEBUG 
    print_debug(" numgrps=%d\n", numgrps);
    #endif
    
    for (i=0; i < numgrps;i++){
        
        p_temp = pgroup;
        type = *pgroup;
        aux_len = *(pgroup+1);
        numsrc = *(pgroup+2)<<8 |  *(pgroup+3);
        memcpy(&igmpv3_group, pgroup+4, 4);
        igmpg_src = pgroup + 8;
        if(numgrps-1 != i)
            pgroup = p_temp + 8 + numsrc*4 + aux_len*4;

        #ifdef IGMP_MLD_DEBUG    
        print_debug(" pgroup = %p\n",  pgroup);
        print_debug(" p_temp = %p\n",  p_temp);
        print_debug(" type = 0x%x\n",  type);
        print_debug(" aux_len = %d\n",  aux_len);
        print_debug(" numsrc = %d\n",  numsrc);
        #endif

//Change by sammy@2018/9/6 because v3 source filtering not support now
#if 1
        if (!IN_MULTICAST(ntohl(*(unsigned long *)&igmpv3_group)))     
            return;
        //igmp_first = FALSE;
        
        print_debug("type=%d",type);
        print_debug("router=%p, ifp=%p,igmp_from=0x%x,igmpg_src=%p,numsrc=%d"
                ,router,ifp,igmp_from,igmpg_src,numsrc);
        switch(type){
        case 1 : /* an IS_IN report */
            if(numsrc>0)
                ts_igmp_proxy_report_v3_join_group(router,ifp,src,igmpv3_group,igmp_from,igmpg_src,numsrc);
            else
                ts_igmp_proxy_report_v3_leave_group(router,ifp,src,igmpv3_group,igmp_from,igmpg_src,numsrc);
            break;
        case 2 : /* an IS_EX report */
            ts_igmp_proxy_report_v3_join_group(router,ifp,src,igmpv3_group,igmp_from,igmpg_src,numsrc);
            break;
        case 3: /* an TO_IN report */
            if(numsrc>0)
                ts_igmp_proxy_report_v3_join_group(router,ifp,src,igmpv3_group,igmp_from,igmpg_src,numsrc);
            else
                ts_igmp_proxy_report_v3_leave_group(router,ifp,src,igmpv3_group,igmp_from,igmpg_src,numsrc);
            break;
        case 4: /* an TO_EX report */
            ts_igmp_proxy_report_v3_join_group(router,ifp,src,igmpv3_group,igmp_from,igmpg_src,numsrc);
            break;
        case 5: /* an ALLOW report */
            ts_igmp_proxy_report_v3_join_group(router,ifp,src,igmpv3_group,igmp_from,igmpg_src,numsrc);
            break;
        case 6: /* an BLOCK report */
            ts_igmp_proxy_report_v3_join_group(router,ifp,src,igmpv3_group,igmp_from,igmpg_src,numsrc);
            break;
        default:
          print_err("igmp_interface_membership_report_v3: group record type undefined");
          break;
        }

      
        
#else
        
        /* Ignore a report for a non-multicast address */ 
        //Change by sammy@2018/8/14
        //if (! IN_MULTICAST(ntohl(report->igmpr_group[i].igmpg_group.s_addr)))
        if (! IN_MULTICAST(ntohl(*(unsigned long *)&igmpv3_group)))     
            return;
        
        igmp_first = FALSE;
        
        //printf("group :%s\n",inet_ntoa(report->igmpr_group[i].igmpg_group));
        /* Find the group, and if not present, add it */
        /* Change by sammy@2018/8/10
        if (NULL == (gp = igmp_interface_group_add(router, ifp
            , report->igmpr_group[i].igmpg_group, igmp_from)))
            return;
        */
        if (NULL == (gp = ts_igmp_interface_group_add(router, ifp
            , igmpv3_group, igmp_from, &igmp_first)))
            return;
        
        gp->igmpg_fmode = type;
        gp->igmpg_mode = IGMP_MODE_PROXY;
        gp->igmpg_version = IGMP_VERSION_3;
            
        /* find the source of the report and add it if not present*/
        /*if (src.s_addr != ifp->igmpi_addr.s_addr) */
        //rep=igmp_group_rep_add(gp,src);
        rep=ts_igmp_group_rep_add(gp,src, ifp->igmpi_from, ifp->igmpi_socket);
        
        /* Find the group record type */      
        switch(type) {
        case 1 : /* an IS_IN report */
          //Change by sammy@2018/8/14
          //igmp_group_handle_isin(router,ifp,gp,numsrc,(struct in_addr *) &report->igmpr_group[i].igmpg_sources);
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
          LOG((LOG_INFO, "igmp_interface_membership_report_v3: group record type undefined"));
          break;
        }
        
        gp->igmpg_fmode = type;
        /* 这儿是具体的igmp组播组第一次从下行报告上来
        ，这儿需要进行一个向上报告的机制 */
        if(TRUE == igmp_first){
            ts_igmprt_snd_report(router, ifp, &gp->igmpg_addr
                , igmpg_src, numsrc, IGMP_VERSION_3, igmp_from);
        }
#endif
    }

}

/*
 * void igmp_interface_print()
 *
 * Print status of an interface 
 */
void
igmp_interface_print(
    igmp_interface_t* ifp)
{
    igmp_group_t* gp;

    printf(" interface %s, %s ver=0x%x\n",
        inet_ntoa(ifp->igmpi_addr),(ifp->igmpi_type == UPSTREAM)?"UPSTREAM":"DOWNSTREAM", ifp->igmpi_version);
    for (gp = ifp->igmpi_groups; gp; gp = gp->igmpg_next)
        igmp_group_print(gp);
}

/******************************************************************************
 *
 * igmp router routines
 *
 *****************************************************************************/

/*
 * int igmprt_init()
 *
 * Initialize igmp router
 */
int
igmprt_init(
    igmp_router_t* igmprt)
{
    igmprt->igmprt_interfaces = NULL;
    igmprt->igmprt_thr_timer = igmprt->igmprt_thr_input = (pthread_t)NULL;
    igmprt->igmprt_flag_timer = 0;
    igmprt->igmprt_flag_input = 0;
    
    //Change by sammy
    #if 0 
    /*create datagram socket to tell igmpv3 host about reports to send on upstream interface*/
    igmprt->igmprt_up_socket = socket( AF_INET, SOCK_DGRAM, 0 );

    //king zhu modified, 20121229
    //igmprt->igmprt_up_socket = zon_socket_igmp_upstream();
        if( igmprt->igmprt_up_socket < 0) {
      perror("can't open upstream socket");
      exit (1);
    }
        
    /*create raw socket to update mfc and vif table*/
    igmprt->igmprt_socket = socket(AF_INET, SOCK_RAW, IPPROTO_IGMP);

    //igmprt->igmprt_socket = zon_socket_igmp_upstream();
    if (igmprt->igmprt_socket < 0) 
      perror("can't open igmp socket");
    #endif
    igmprt->igmprt_up_socket = 0;
    igmprt->igmprt_socket = 0;
    forward_upstream = 0;
    return 1;
}

/*
 * void igmprt_destroy()
 *
 * Cleanup the router 
 */
void
igmprt_destroy(igmp_router_t* igmprt)
{
    igmp_interface_t *ifp, *ifp2;
    igmp_group_t *gp;
    igmp_src_t *sp;

    for (ifp = igmprt->igmprt_interfaces; ifp;) {
        ifp2 = ifp;
        ifp = ifp->igmpi_next;
        igmp_interface_cleanup(ifp2);
    }
    LOG((LOG_DETAIL, "destroy igmp router ...\n"));
    igmprt_stop(igmprt);
    
}

/*
 * interface_t* ts_igmprt_interface_lookup_by_vlan()
 *
 * Lookup a group, identified by VLAN ID
 */
igmp_interface_t*
ts_igmprt_interface_lookup_by_vlan(
    igmp_router_t* igmprt, 
    unsigned short vlan_id)
{
    igmp_interface_t *ifp;

    for (ifp = igmprt->igmprt_interfaces; ifp; ifp = ifp->igmpi_next)
        if (ifp->igmpi_socket == vlan_id)
            return ifp;
        
    return NULL;
}

/*
 * interface_t* igmprt_interface_lookup()
 *
 * Lookup a group, identified by the interface address
 */
igmp_interface_t*
igmprt_interface_lookup(
    igmp_router_t* igmprt, 
    struct in_addr ifaddr)
{
    igmp_interface_t *ifp;

    for (ifp = igmprt->igmprt_interfaces; ifp; ifp = ifp->igmpi_next)
        if (ifp->igmpi_addr.s_addr == ifaddr.s_addr)
            return ifp;
    return NULL;
}

/*
 * interface_t* igmprt_interface_lookup_index()
 *
 * Lookup a group, identified by the interface index
 */
igmp_interface_t*
igmprt_interface_lookup_index(
    igmp_router_t* igmprt, 
    int ifp_index)
{
    igmp_interface_t *ifp;

    for (ifp = igmprt->igmprt_interfaces; ifp; ifp = ifp->igmpi_next)
        if (ifp->igmpi_index == ifp_index)
            return ifp;
    return NULL;
}

/*
 * interface_t* zon_igmprt_interface_lookup_vlanid()
 *
 * Lookup a group, identified by the interface vlan id
 */
igmp_interface_t*
zon_igmprt_interface_lookup_vlanid(
    igmp_router_t* igmprt, 
    int vlan_id)
{
    igmp_interface_t *ifp;

    if(NULL == igmprt){
        return NULL;
    }
    for (ifp = igmprt->igmprt_interfaces; ifp; ifp = ifp->igmpi_next)
        if (ifp->igmpi_socket == vlan_id)
            return ifp;
        
    return NULL;
}


/*
 * igmp_entry_t* igmprt_group_lookup() 
 *
 * Lookup a group, identified by the interface and group address
 */
igmp_group_t*
igmprt_group_lookup(
    igmp_router_t* igmprt, 
    struct in_addr ifaddr, 
    struct in_addr groupaddr)
{
    igmp_interface_t *ifp; 

    if (ifp = igmprt_interface_lookup(igmprt, ifaddr))
        return igmp_interface_group_lookup(ifp, groupaddr);
    return NULL;
}

/*
 * struct igmp_interface_t* igmprt_interface_add()
 *
 * Add an interface to the interfacetable
 */
igmp_interface_t*
igmprt_interface_add(
    igmp_router_t* igmprt, 
    struct in_addr ifaddr,
    char *ifname,
    vifi_t index)
{
    igmp_interface_t *ifp;

    /* Return the interface if it's already in the set */
    if (ifp = igmprt_interface_lookup(igmprt, ifaddr))
        return ifp;
    /* Create the interface and add to the set */
    if (ifp = igmp_interface_create(ifaddr, ifname,index)) {
        ifp->igmpi_next = igmprt->igmprt_interfaces;
        igmprt->igmprt_interfaces = ifp;
    }
    return ifp;
}

/*
 * struct igmp_interface_t* zon_igmprt_interface_vlan_add()
 *
 * Add an VLAN interface to the interfacetable
 */
igmp_interface_t *
ts_igmprt_interface_vlan_add(
    igmp_router_t* igmprt, 
    unsigned short vlan_id,
    char *ifname,
    unsigned short index,
    unsigned char up_or_down)
{
    igmp_interface_t *ifp;

    /* Return the interface if it's already in the set */
    if (ifp = ts_igmprt_interface_lookup_by_vlan((igmp_router_t*)igmprt, vlan_id)){
        return ifp;
    }
    
    /* Create the interface and add to the set */
    if (ifp = ts_igmp_interface_create_by_vlan(vlan_id, (char *)ifname,index, up_or_down)) {
        ifp->igmpi_next = igmprt->igmprt_interfaces;
        igmprt->igmprt_interfaces = ifp;
    }
    
    return ifp;
}

/*
 * bool zon_igmprt_interface_vlan_del()
 *
 * delete an VLAN interface to the interface table
 */
bool
ts_igmprt_interface_vlan_del(
    igmp_router_t* igmprt, 
    unsigned short vlan_id)
{
    igmp_interface_t *ifp, *ifp1, *ifp2;

    /* Return the interface if it's already in the set */
    ifp = ts_igmprt_interface_lookup_by_vlan(igmprt, vlan_id);
    if (NULL == ifp){
        return FALSE;
    }

    if(ifp != igmprt->igmprt_interfaces){
        for (ifp1 = igmprt->igmprt_interfaces
            ; ifp1->igmpi_next != ifp 
            ; ifp1=ifp1->igmpi_next) {;}
            //printf("%s %d\n", __func__, __LINE__);//king zhu debugs
            //sleep(1);
            ifp1->igmpi_next = ifp->igmpi_next;
            zon_igmp_interface_cleanup(ifp);
            //printf("%s %d\n", __func__, __LINE__);//king zhu debugs
            //sleep(1);
            return TRUE;
    }else{
        //printf("%s %d\n", __func__, __LINE__);//king zhu debugs
        //sleep(1);
        ifp1 = igmprt->igmprt_interfaces;
        igmprt->igmprt_interfaces = ifp1->igmpi_next;
        return TRUE;
    }
    
#if 0
if (rep != gp->igmpg_members){
        for (re=gp->igmpg_members
            ; (igmp_rep_t *)re->igmpr_next != rep
            ; re=(igmp_rep_t *)re->igmpr_next){
            ; }
        re->igmpr_next = rep->igmpr_next;
        LOG((LOG_DEBUG, "zon_igmp_rep_cleanup: %s\n", inet_ntoa(rep->igmpr_addr)));
        free(rep);
    }else{
        /*delete the head*/
        LOG((LOG_DEBUG, "zon_igmp_rep_cleanup: %s\n", inet_ntoa(rep->igmpr_addr)));
        re=gp->igmpg_members;
        gp->igmpg_members = (igmp_rep_t *)re->igmpr_next;
        free(re);
    }
    #endif
    
    return FALSE;
}

/*
 * struct igmp_interface_t* zon_igmprt_interface_vlan_add()
 *
 * Add an VLAN interface to the interfacetable
 */
bool ts_igmprt_interface_modefied_parameter(
    igmp_router_t* igmprt, 
    unsigned short vlan_id,
    unsigned int para_type,
    unsigned int para_value)
{
    igmp_interface_t *ifp;

    /* Return the interface if it's already in existence */
    ifp = ts_igmprt_interface_lookup_by_vlan(igmprt, vlan_id);
    if(NULL == ifp)
        return FALSE;
    
#ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_id = %d",vlan_id);
    print_debug("Debug,igmp_version = %d",ifp->igmpi_version);
    print_debug("Debug,ifp->igmpi_addr.s_addr = %x",ifp->igmpi_addr.s_addr);
    print_debug("Debug,ifp->igmpi_gmi = %d",ifp->igmpi_gmi);
    print_debug("Debug,ifp->igmpi_qi = %d",ifp->igmpi_qi);
    print_debug("Debug,ifp->igmpi_qri = %d",ifp->igmpi_qri);
    print_debug("Debug,ifp->igmpi_rv = %d",ifp->igmpi_rv);
    print_debug("Debug,ifp->igmpi_router_addr.s_addr = %x",ifp->igmpi_router_addr.s_addr);
#endif

    switch(para_type)
    {
        case IGMP_PROXY_QUERY_RESP:
            ifp->igmpi_qri = para_value;
            break;
        case IGMP_PROXY_QUERY_INTERVAL:
            ifp->igmpi_qi = para_value;
            break;
        case IGMP_PROXY_QUERY_LASTMEM_INTERVAL:
            ifp->igmpi_gmi = para_value;
            break;
        case IGMP_PROXY_HOST_IP:
            ifp->igmpi_addr.s_addr = para_value;
            break;
        case IGMP_PROXY_ROUTER_IP:
            ifp->igmpi_router_addr.s_addr = para_value;
            break;
        case IGMP_PROXY_QUERY_ROBUSTNESS:
            ifp->igmpi_rv = para_value;
            break;
        case IGMP_PROXY_VERSION:
            ifp->igmpi_version = para_value;
            break;
            
        default:
            printf("receiving unkown para type:0x%x->0x%x"
                , para_type, para_value);
            return FALSE;
    }

#ifdef IGMP_MLD_DEBUG       
    print_debug("Debug,igmp_version = %d",ifp->igmpi_version);
    print_debug("Debug,ifp->igmpi_addr.s_addr = %x",ifp->igmpi_addr.s_addr);
    print_debug("Debug,ifp->igmpi_gmi = %d",ifp->igmpi_gmi);
    print_debug("Debug,ifp->igmpi_qi = %d",ifp->igmpi_qi);
    print_debug("Debug,ifp->igmpi_qri = %d",ifp->igmpi_qri);
    print_debug("Debug,ifp->igmpi_rv = %d",ifp->igmpi_rv);
   print_debug("Debug,ifp->igmpi_router_addr.s_addr = %x",ifp->igmpi_router_addr.s_addr);
#endif

    return TRUE;
}

/*
 * igmp_group_t* igmprt_group_add()
 *
 * Add a group to the grouptable of some interface
 */
igmp_group_t*
igmprt_group_add(
    igmp_router_t* igmprt, 
    struct in_addr ifaddr, 
    struct in_addr groupaddr)
{
    igmp_interface_t *ifp; 
    igmp_group_t *gp; 

    if (ifp = igmprt_interface_lookup(igmprt, ifaddr))
        return NULL;
    //return igmp_interface_group_add(igmprt,ifp, groupaddr);
}


/*
 * void igmprt_timergroup(igmp_router_t* igmprt)
 *
 * Decrement timers and handle whatever has to be done when one expires
 */
void
igmprt_timer(igmp_router_t* igmprt)
{
    igmp_interface_t* ifp = NULL;
    igmp_group_t* gp = NULL;
    struct in_addr zero;
    int igmp_mode;

    zero.s_addr = 0;

    /* Handle every interface */
    for (ifp = igmprt->igmprt_interfaces; ifp; ifp = ifp->igmpi_next){ 
      igmp_mode = igmp_mode_config_get(ifp->igmpi_socket);
      //printf("^^^^^^^^^^^^^igmp mode is %d^^^^^^^^^^^^^^^^^^^^^^^\n", igmp_mode);//king zhu debugs
      //modified by king zhu, 20130701, for supporting snooping
      //if(ZON_IGMP_MODE_PROXY == igmp_mode && NULL != ifp)
      if(NULL != ifp)
      {
          
          //zon_igmp_debug(LOG_DEBUG, "%s %d igmpi_isquerier=%d\n", __func__, __LINE__, ifp->igmpi_isquerier);
          /* If we're the querier for this network, handle all querier duties */
          /* 这个是尽心查询器选举的操作，在EPON系统中，
              是应该没有这些查询器选举的 */
              
					//PRINT_LOG(PRINT_VAL, "igmpi_isquerier=%d igmp_mode=%d", ifp->igmpi_isquerier, igmp_mode);
					//PRINT_LOG(PRINT_VAL, "igmpi_ti_qi=%d igmpi_qi=%d", ifp->igmpi_ti_qi, ifp->igmpi_qi);
          if (ifp->igmpi_isquerier == TRUE) {
              #if 0
              zon_igmp_debug(LOG_DEBUG, "%s %d igmpi_socket=%d, igmpi_ti_qi=%d\n"
                      , __func__, __LINE__, ifp->igmpi_socket, ifp->igmpi_ti_qi);
              #endif
                /* Deal with the general query */
                if (--ifp->igmpi_ti_qi <= 0) {
                  ifp->igmpi_ti_qi = ifp->igmpi_qi;
                  if(IGMP_MODE_PROXY == igmp_mode){
                      if(IGMP_VERSION_3 == ifp->igmpi_version){
                          igmprt_membership_query(igmprt, ifp, &zero, NULL, 0, 0);
                      }else{                            
                          /*Modefine by sammy@2018/9/26
                          for(gp=ifp->igmpi_groups;gp;gp=gp->igmpg_next){
                              zero.s_addr = gp->igmpg_addr.s_addr;
                              igmprt_membership_query(igmprt, ifp, &zero, NULL, 0, 0);
                          }
                          */
                          
                          igmprt_membership_query(igmprt, ifp, &zero, NULL, 0, 0);
                      }
                  }

                  if(g_igmp_query_v2_flag)
										igmprt_membership_query(igmprt, ifp, &zero, NULL, 0, 0);

                }
          }
          else{
             /* If not the querier, deal with other-querier-present timer*/
             igmprt_timer_querier(ifp);
          }
          

          /*handle group timer*/
          /*LOG((LOG_DEBUG, "handle timer group\n"));*/
          //igmprt_timer_group(igmprt, ifp, igmp_mode);
          
          /*handle source timer*/
          /*LOG((LOG_DEBUG, "handle timer source\n"));*/
          //Cannel by sammy@20018/9/3 brcause not support igmp-v3 now
          //igmprt_timer_source(igmprt,ifp);
          
          //added by king zhu, 20130701, only proxy needs the process
          if(IGMP_MODE_PROXY == igmp_mode){
              /*handle scheduled query*/
              send_sh_query(igmprt,ifp);

              ts_igmprt_onu_preview(ifp);
          }
         
      }
  }
}

/*
 * void* igmprt_timer_thread(void* arg)
 *
 * The thread that deals with the timer 
 */
void*
igmprt_timer_thread(void* arg)
{
    igmp_router_t* igmprt = (igmp_router_t*) arg;

    while (1) {
        if(!igmp_mld_global_control_get()){
            time_wait(TIME_DELAY_1S*2);
        }
        else{
            while (igmprt->igmprt_flag_timer){            
            #ifdef TS_IGMP_TIMER            
              	igmprt_timer(igmprt);
            #endif
                /* Should be changed to take care of drifting */
                usleep(1000000);
            }
         
            pthread_exit(NULL);
            return NULL;
        }
    }
}

void igmp_data_free(int index)
{
    #if 0
    //printf("%s %d\n", __func__, __LINE__);//king zhu debugs
    if(NULL != g_igmp_data[index].igmp_data){
        free(g_igmp_data[index].igmp_data);
        g_igmp_data[index].igmp_data_enable = DISABLE;
        g_igmp_data[index].igmp_data_length = 0;
        g_igmp_data[index].igmp_no_process_count = 0;
        g_igmp_data[index].igmp_olt_id = 0;
        g_igmp_data[index].igmp_from_port = 0;
        g_igmp_data[index].igmp_onu_id = 0;
    }
    #endif
    
    return;    
}

int ts_igmp_recvfrom(
    unsigned short *vlan_id
    , uint8 *igmpi_buf
    , int igmpi_bufsize
    , unsigned int *igmpi_from)
{
    int i, length, rv = 0;
    unsigned short *data_type = NULL;
    long int msg_type = 5;
    int msg_q;
    struct msg_st data;
    uint32 pon_id=0, onu_id=0;
    uint16 port_id = 0,vlan_temp = 0,vlan_num = 0;
    igmp_data_info_entry igmp_info;
    igmp_v2_data_entry *igmp_data = NULL,igmp_rcv_data;
    uint8 igmp_buff[MAX_MSGBUFSIZE];
    uint8 flag_gem = 0;
    uint16  igmp_iv = 0;        //inter_vlan
    uint16  igmp_ov = 0;        //outer_vlan
    uint16  igmp_otmv = 0;     //outermost_vlan
    char *p = NULL;
    uint16 total_len = 0, head_len =0, temp = 0;
    igmp_v3_data_entry_head igmpv3_rcv_head,*igmpv3_head = NULL;
    igmp_report_t igmpv3_report;
    igmpv3q_t igmpv3_query;
    unsigned long *p_group = NULL;
    int logic_portId = 0;
    
    if((NULL==igmpi_buf)||(NULL == vlan_id)){
        //printf("%s %d\n", __func__, __LINE__);//king zhu debugs
        return 0;
    }
    rv = igmp_common_queue_receive(igmpi_buf, &igmpi_bufsize, &igmp_info);
    if(rv <= 0){
        print_err("==>[Error] igmp_common_queue_receive fail, rv = %d!", rv);
        return ERR_EXIT;
    }
    if(rv >=MAX_IGMP_DATA_SIZE){
        print_err("Error : IGMP commonqueue receive data length is too long!");
        return ERR_EXIT;
    }
    length = rv;
    memcpy(igmp_buff, igmpi_buf, length);

    SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> Receive package from phy_port %d : ", igmp_info.phy_port);
    SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> outer_vlan=%d, inner_vlan=%d, length=%d", igmp_info.outer_vlan, igmp_info.inner_vlan, length);
    if(TS_SW_DEBUG_FLAG(SW_DEBUG_IGMP_DUMP)){
        debug_print_array(igmp_buff, length);
    }

    if(FALSE == ts_igmp_check_vlan(igmp_buff, &vlan_num, &igmp_otmv, &igmp_ov, &igmp_iv, &flag_gem)){
        return ERR_EXIT;
    }
    SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> vlan_num=%d, igmp_otmv=%d, igmp_ov=%d, igmp_iv=%d", vlan_num, igmp_otmv, igmp_ov, igmp_iv);
    
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,length = %d\n",length);
    ts_igmp_dump_packet(LOG_DEBUG, (uint8*)igmpi_buf, length);
    print_debug("Debug,vlan_num = %d, igmp_otmv = %d, igmp_ov = %d, igmp_iv = %d,\n",vlan_num, igmp_otmv, igmp_ov, igmp_iv);
    #endif

    p = igmp_buff;
    p = p +(14+vlan_num*4);
    head_len = *p;  
    head_len = head_len&0x0f; 
    head_len *= 4;
  
    p = p+2;
    temp = *p;
    p = p+1;
    total_len = *p;    
    total_len = (temp<<8) | total_len; 

    memset(&igmp_rcv_data, 0x00, sizeof(igmp_v2_data_entry));
    memset(&igmpv3_rcv_head, 0x00, sizeof(igmp_v3_data_entry_head));
    memset(&igmpv3_report, 0x00, sizeof(igmp_report_t));
    memset(&igmpv3_query, 0x00, sizeof(igmpv3q_t));

    SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> total_len=%d, head_len=%d", total_len, head_len);
    
    //IGMP-V2
    if(IGMP_MINLEN == total_len - head_len){
                
        /*去除cpu收到的包尾添加的字节
        temp = length;
        length = sizeof(igmp_rcv_data.igmp_mac_header) + vlan_num*4 + sizeof(igmp_rcv_data.ip_type) + total_len;
        igmpi_bufsize = length;
        memset(igmpi_buf+length, 0x00,temp-length);
        */
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "IGMP-V2:");
        
        memcpy(&igmp_rcv_data.igmp_mac_header, igmp_buff, sizeof(igmp_rcv_data.igmp_mac_header));   
        /*Modefine by sammy@2018/11/9 for ip_header option*/
        #if 0
        memcpy(&igmp_rcv_data.ip_type, &igmp_buff[12+vlan_num*4], 
                sizeof(igmp_rcv_data.ip_type)+sizeof(igmp_rcv_data.igmp_ip_header)+sizeof(igmp_rcv_data.igmp_content));
        #else
        memcpy(&igmp_rcv_data.ip_type, &igmp_buff[12+vlan_num*4], 
            sizeof(igmp_rcv_data.ip_type)+sizeof(igmp_rcv_data.igmp_ip_header));
				
        memcpy(&igmp_rcv_data.igmp_content, &igmp_buff[12+vlan_num*4+sizeof(igmp_rcv_data.ip_type)+head_len], sizeof(igmp_rcv_data.igmp_content));
        #endif
        igmp_rcv_data.phy_port = igmp_info.phy_port;
        igmp_data = (igmp_v2_data_entry *)&igmp_rcv_data;
        igmp_rcv_data.igmp_outermost_vlan = igmp_otmv;
        igmp_rcv_data.igmp_outer_vlan = igmp_ov;
        igmp_rcv_data.igmp_inner_vlan = igmp_iv;

        if(NULL == igmp_data){
            print_err("Error: igmp_data = NULL, IGMP packet processing fail.");
            return ERR_EXIT;
        }     
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> phy_port=%d, igmp_outermost_vlan=%d, igmp_outer_vlan=%d, igmp_inner_vlan=%d"
                            , igmp_data->phy_port, igmp_data->igmp_outermost_vlan
                            , igmp_data->igmp_outer_vlan,igmp_data->igmp_inner_vlan);

        #if 1
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> src_mac= 0x %02x%02x%02x%02x%02x%02x"
                        ,igmp_data->igmp_mac_header.src_mac[0]
                        ,igmp_data->igmp_mac_header.src_mac[1]
                        ,igmp_data->igmp_mac_header.src_mac[2]
                        ,igmp_data->igmp_mac_header.src_mac[3]
                        ,igmp_data->igmp_mac_header.src_mac[4]
                        ,igmp_data->igmp_mac_header.src_mac[5]);
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> dst_mac= 0x %02x%02x%02x%02x%02x%02x"
                        ,igmp_data->igmp_mac_header.dst_mac[0]
                        ,igmp_data->igmp_mac_header.dst_mac[1]
                        ,igmp_data->igmp_mac_header.dst_mac[2]
                        ,igmp_data->igmp_mac_header.dst_mac[3]
                        ,igmp_data->igmp_mac_header.dst_mac[4]
                        ,igmp_data->igmp_mac_header.dst_mac[5]);

        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> src_ip= %d.%d.%d.%d"
                        , igmp_data->igmp_ip_header.ip_src[0]
                        , igmp_data->igmp_ip_header.ip_src[1]
                        , igmp_data->igmp_ip_header.ip_src[2]
                        , igmp_data->igmp_ip_header.ip_src[3]);
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> ip_dst= %d.%d.%d.%d"
                        , igmp_data->igmp_ip_header.ip_dst[0]
                        , igmp_data->igmp_ip_header.ip_dst[1]
                        , igmp_data->igmp_ip_header.ip_dst[2]
                        , igmp_data->igmp_ip_header.ip_dst[3]);

        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> ip_type= 0x%04x",igmp_data->ip_type);
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp_type= 0x%02x",igmp_data->igmp_content.igmp_type);
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp_code= 0x%02x",igmp_data->igmp_content.igmp_code);
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp_cksum= 0x%04x",igmp_data->igmp_content.igmp_cksum);
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp_group = %d.%d.%d.%d"
                                ,igmp_data->igmp_content.igmp_group[0]
                                ,igmp_data->igmp_content.igmp_group[1]
                                ,igmp_data->igmp_content.igmp_group[2]
                                ,igmp_data->igmp_content.igmp_group[3]);
        #endif 
        
        switch(igmp_data->igmp_content.igmp_type){
            case IGMP_MEMBERSHIP_QUERY:
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> IGMP Query:");
                break;
            case IGMP_V1_MEMBERSHIP_REPORT:
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> IGMP V1 Rpeort:");
                break;
            case IGMP_V2_MEMBERSHIP_REPORT:
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> IGMP V2 Rpeort:");
                break;
            case IGMP_V2_MEMBERSHIP_LEAVE:
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> IGMP V2 Leave:");
                break;
            case IGMP_V3_MEMBERSHIP_REPORT:
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> IGMP V3 Rpeort:");
                break;
            default:
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==>[Warning] igmp_type Unknown!");
                break;
        }

        if((IGMP_MEMBERSHIP_QUERY==igmp_data->igmp_content.igmp_type) && 
            (0==igmp_data->igmp_content.igmp_group[0])  &&
            (0==igmp_data->igmp_content.igmp_group[1])  &&
            (0==igmp_data->igmp_content.igmp_group[2])  &&
            (0==igmp_data->igmp_content.igmp_group[3])){

            *vlan_id = igmp_ov;
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> query package, vlan_id=%d!", *vlan_id);
        }
        else{
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> ntohl(igmp_group)= 0x%08x", ntohl(*(unsigned long *)igmp_data->igmp_content.igmp_group));
            rv = igmp_get_group_addr_config_vlan( ntohl(*(unsigned long *)igmp_data->igmp_content.igmp_group));
            if(rv  < 0){
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> not in config group addr, Drop!");
                return ERR_EXIT;
            }
            *vlan_id = rv;
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> found, multicast vlan_id = %d!", *vlan_id);
        }
        *igmpi_from = 0;
        logic_portId = if_sw_to_panel(igmp_data->phy_port);
        
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> logic_portId = %d!", logic_portId);
        
        if(logic_portId >= SYS_PON_PORT_MIN && logic_portId <= SYS_PON_PORT_MAX){   //PON
            pon_id = logic_portId;
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> Package from PON%d!", pon_id);
        
            *igmpi_from = IGMP_FROM_DOWN<<24;
            *igmpi_from |= igmp_data->phy_port<<16;
           
            rv = igmp_get_onu_id_port_id_by_vlan_id(
                                pon_id, igmp_data->igmp_outermost_vlan, &onu_id, &port_id);
            if(FALSE ==rv){
                #if 0
                rv = ts_onu_get_onu_id_by_flow_id(pon_id, igmp_data->igmp_outer_vlan, &onu_id);
                if(rv < 0){
                    print_debug("by flow: get onu id err.outer vlan=%d\n"
                        , igmp_data->igmp_outer_vlan);
                    return ERR_EXIT;
                }
                
                *igmpi_from |= onu_id<<8;
                if(igmp_data->igmp_inner_vlan){
                    *igmpi_from |= igmp_data->igmp_inner_vlan;
                }
                #endif
                print_err("Error : get onu id fail!\n");
                return ERR_EXIT;
            }
            
            *igmpi_from |= onu_id<<8;
            *igmpi_from |= port_id;
        }
        else if(logic_portId > SYS_PON_PORT_MAX && logic_portId <= SYS_PORT_MAX){  //GE/XGE
            if(logic_portId-SYS_PON_PORT_MAX <= SYS_SW_GE_PORT_MAX)
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> Package from GE%d!", logic_portId-SYS_PON_PORT_MAX);
            else
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> Package from XGE%d!", logic_portId-SYS_PON_PORT_MAX-SYS_SW_GE_PORT_MAX);
                
            *igmpi_from = ZON_IGMP_FROM_UP<<24;
            *igmpi_from |= igmp_data->phy_port<<16;
            if(igmp_data->igmp_outer_vlan != *vlan_id){
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp_outer_vlan=%d,*vlan_id=%d, mismatch, Drop!", igmp_data->igmp_outer_vlan,*vlan_id);
                return ERR_EXIT;
            }
        }else{
            print_err("PHY port err: %d\n",igmp_data->phy_port);
            return ERR_EXIT;
        }
        return length;     
    }
    else{  //IGMP-V3
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "IGMP-V3:");
        
        memcpy(&igmpv3_rcv_head.igmp_mac_header, igmp_buff, sizeof(igmpv3_rcv_head.igmp_mac_header));   
        memcpy(&igmpv3_rcv_head.ip_type, &igmp_buff[12+vlan_num*4], 
                sizeof(igmpv3_rcv_head.ip_type)+sizeof(igmpv3_rcv_head.igmp_ip_header));
         
        igmpv3_rcv_head.phy_port = igmp_info.phy_port;
        igmpv3_head = (igmp_v3_data_entry_head *)&igmpv3_rcv_head;
        igmpv3_rcv_head.igmp_outermost_vlan = igmp_otmv;
        igmpv3_rcv_head.igmp_outer_vlan = igmp_ov;
        igmpv3_rcv_head.igmp_inner_vlan = igmp_iv;


        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> phy_port=%d, igmp_outermost_vlan=%d, igmp_outer_vlan=%d,igmp_inner_vlan=%d"
                            , igmpv3_head->phy_port
                            , igmpv3_head->igmp_outermost_vlan
                            , igmpv3_head->igmp_outer_vlan
                            , igmpv3_head->igmp_inner_vlan);

        #if 1
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> dst_mac= %x%x%x%x%x%x \n"
                        ,igmpv3_head->igmp_mac_header.dst_mac[0]
                        ,igmpv3_head->igmp_mac_header.dst_mac[1]
                        ,igmpv3_head->igmp_mac_header.dst_mac[2]
                        ,igmpv3_head->igmp_mac_header.dst_mac[3]
                        ,igmpv3_head->igmp_mac_header.dst_mac[4]
                        ,igmpv3_head->igmp_mac_header.dst_mac[5]);
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> src_mac= %x%x%x%x%x%x \n"
                        ,igmpv3_head->igmp_mac_header.src_mac[0]
                        ,igmpv3_head->igmp_mac_header.src_mac[1]
                        ,igmpv3_head->igmp_mac_header.src_mac[2]
                        ,igmpv3_head->igmp_mac_header.src_mac[3]
                        ,igmpv3_head->igmp_mac_header.src_mac[4]
                        ,igmpv3_head->igmp_mac_header.src_mac[5]);
        
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> ip_type= %04x \n",igmpv3_head->ip_type);

        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> src_ip= %d.%d.%d.%d \n"
                        ,igmpv3_head->igmp_ip_header.ip_src[0]
                        ,igmpv3_head->igmp_ip_header.ip_src[1]
                        ,igmpv3_head->igmp_ip_header.ip_src[2]
                        ,igmpv3_head->igmp_ip_header.ip_src[3]);
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> src_ip= %d.%d.%d.%d \n"
                        ,igmpv3_head->igmp_ip_header.ip_dst[0]
                        ,igmpv3_head->igmp_ip_header.ip_dst[1]
                        ,igmpv3_head->igmp_ip_header.ip_dst[2]
                        ,igmpv3_head->igmp_ip_header.ip_dst[3]);
        #endif
        p = igmp_buff;
        p = p +(sizeof(igmpv3_head->igmp_mac_header) + vlan_num*4 + sizeof(igmpv3_head->ip_type) + head_len);

        /*去除cpu收到的包尾添加的字节
        temp = length;
        length = sizeof(igmpv3_head->igmp_mac_header) + vlan_num*4 + sizeof(igmpv3_head->ip_type) + total_len;
        igmpi_bufsize = length;
        memset(igmpi_buf+length, 0x00,temp-length);
        */

        
        //report 
        if(IGMP_V3_MEMBERSHIP_REPORT == *p){
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> IGMP V3 Rpeort:");
            
            memcpy(&igmpv3_report, p  ,sizeof(igmp_report_t));            
            p_group = (unsigned long *)&(igmpv3_report.igmpr_group[0].igmpg_group);
        
            #if 1
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmpr_type= 0x%x",igmpv3_report.igmpr_type);
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmpr_code= 0x%x",igmpv3_report.igmpr_code);
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmpr_cksum= 0x%x",igmpv3_report.igmpr_cksum);
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmpr_rsv= 0x%x",igmpv3_report.igmpr_rsv);
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmpr_numgrps= %04x",igmpv3_report.igmpr_numgrps);
            #endif
            
            temp = ntohs(igmpv3_report.igmpr_numgrps);
            igmpv3_report.igmpr_numgrps = temp;

            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmpr_numgrps= %d \n",igmpv3_report.igmpr_numgrps);

            if(0 >= igmpv3_report.igmpr_numgrps){
                print_err("IGMP v3 report multicast address count is zero!");
                return ERR_EXIT;
            }
            
        }
        else{
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> *p = 0x%x", *p);
            
            memcpy(&igmpv3_query, p  ,sizeof(igmpv3q_t));
            
            #if 1 
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmpq_type= 0x%x \n",igmpv3_query.igmpq_type);
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmpq_code= 0x%x \n",igmpv3_query.igmpq_code);
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmpq_cksum= 0x%x \n",igmpv3_query.igmpq_cksum);
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmpq_misc= 0x%x \n",igmpv3_query.igmpq_misc);
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmpq_qqi= 0x%x \n",igmpv3_query.igmpq_qqi);
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmpq_numsrc= 0x%x \n",igmpv3_query.igmpq_numsrc);
            #endif
            
            p_group = (unsigned long *)&(igmpv3_query.igmpq_group);

        }
        
        if((IGMP_MEMBERSHIP_QUERY == *p)&&
            (0==igmpv3_query.igmpq_group.s_addr)&&
            (0==igmpv3_query.igmpq_numsrc)){
            
            *vlan_id = igmp_ov;
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> query package, vlan_id=%d!", *vlan_id);
        }else {
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> ntohl(*p_group)= 0x%08x", ntohl(*p_group));
            rv = igmp_get_group_addr_config_vlan(ntohl(*p_group));
            if(rv  < 0){
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> not in config group addr, Drop!");
                return ERR_EXIT;
            }
            *vlan_id = rv;
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> found, multicast vlan_id = %d!", *vlan_id);
        }

        *igmpi_from = 0;
         logic_portId = if_sw_to_panel(igmpv3_head->phy_port);

         SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> logic_portId = %d!", logic_portId);
         
         if(logic_portId >= SYS_PON_PORT_MIN && logic_portId <= SYS_PON_PORT_MAX){   //PON
             pon_id = logic_portId;
             SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> Package from PON%d!", pon_id);

            *igmpi_from = IGMP_FROM_DOWN<<24;
            *igmpi_from |= igmpv3_head->phy_port<<16;
           
            rv = igmp_get_onu_id_port_id_by_vlan_id(
                                pon_id, igmpv3_head->igmp_outermost_vlan, &onu_id, &port_id);
            if(FALSE ==rv){
                print_err("Error : get onu id fail!\n");
                return ERR_EXIT;
            }
            
            *igmpi_from |= onu_id<<8;
            *igmpi_from |= port_id;
            
        }
        else if(logic_portId > SYS_PON_PORT_MAX && logic_portId <= SYS_PORT_MAX){  //GE/XGE
            if(logic_portId-SYS_PON_PORT_MAX <= SYS_SW_GE_PORT_MAX)
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> Package from GE%d!", logic_portId-SYS_PON_PORT_MAX);
            else
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> Package from XGE%d!", logic_portId-SYS_PON_PORT_MAX-SYS_SW_GE_PORT_MAX);

            *igmpi_from = ZON_IGMP_FROM_UP<<24;
            *igmpi_from |= igmpv3_head->phy_port<<16;
            if(igmpv3_head->igmp_outer_vlan != *vlan_id){
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp_outer_vlan=%d,*vlan_id=%d, mismatch, Drop!", igmpv3_head->igmp_outer_vlan,*vlan_id);
                return ERR_EXIT;
            }
        }else{
            print_err("PHY port err: %d\n",igmpv3_head->phy_port);
            return ERR_EXIT;
        }
     
        return length;
        
    }
    
    
    
    
    #if 0
    print_debug("Mac: %x:%x:%x:%x:%x:%x\n"
        , igmp_data->igmp_mac_header.src_mac[0]
        , igmp_data->igmp_mac_header.src_mac[1]
        , igmp_data->igmp_mac_header.src_mac[2]
        , igmp_data->igmp_mac_header.src_mac[3]
        , igmp_data->igmp_mac_header.src_mac[4]
        , igmp_data->igmp_mac_header.src_mac[5]);
    print_debug("ip:%d.%d.%d.%d\n"
        , igmp_data->igmp_ip_header.ip_dst[0]
        , igmp_data->igmp_ip_header.ip_dst[1]
        , igmp_data->igmp_ip_header.ip_dst[2]
        , igmp_data->igmp_ip_header.ip_dst[3]);
    print_debug("multicast ip:%d.%d.%d.%d\n"
        , igmp_data->igmp_content.igmp_group[0]
        , igmp_data->igmp_content.igmp_group[1]
        , igmp_data->igmp_content.igmp_group[2]
        , igmp_data->igmp_content.igmp_group[3]);
    //printf("ddddd:0x%x\n", *(int *)igmp_data->igmp_content.igmp_group);

    print_debug("gem_vlan=%d, outer_vlan=%d, inner_vlan=%d, phy_port=%d\n"
        , igmp_data->igmp_outermost_vlan
        , igmp_data->igmp_outer_vlan
        , igmp_data->igmp_inner_vlan
        , igmp_data->phy_port);
    
#if 1
    printf("outer_vlan=%d,inner_vlan=%d, phy_port=%d\n"
        , igmp_data->igmp_outer_vlan
        , igmp_data->igmp_inner_vlan
        , igmp_data->phy_port);
#endif
    print_debug("igmp_from=0x%x\n"
        , *igmpi_from);
    #endif
    
    return length;
}

/*
 * void zon_igmpt_input()
 *
 * Process an incoming igmp message
 */
void ts_igmprt_input(igmp_router_t* igmprt, igmp_interface_t* ifp)
{
    struct ip *iph = NULL;
    unsigned char *ptype = NULL;
    int n, len, igmplen;
    igmp_report_t *report = NULL;
    igmpv3q_t *query = NULL;
    struct in_addr src;
    int srsp;
    igmp_interface_t *ifpi = NULL;
    short int vlan_id;
    int igmp_mode;
    char *igmp_data = NULL;
    igmpr_t *igmp_report_v12 = NULL;

    igmp_v2_data_entry igmp_rcv_data;
    char buff[16] = {'\0'};
    unsigned long igmp_addr;
    igmpr_t *query_v2 = NULL;
    uint16 vlan_num = 0;
    uint16  igmp_iv = 0;        //inter_vlan
	uint16  igmp_ov = 0;        //outer_vlan
	uint16  igmp_otmv = 0;     //gem_vlan
	char *p = NULL;
	uint16 total_len = 0, head_len =0, temp = 0;   
    uint8 flag_gem = 0;

    /* 由于取来的数据包含MAC/VLAN头，必须处理一下 */
    igmp_data = (char *)ifp->igmpi_buf;
    n = ifp->igmpi_bufsize;

    memset(&igmp_rcv_data, 0x00, sizeof(igmp_v2_data_entry));
    if(FALSE == ts_igmp_check_vlan(igmp_data, &vlan_num, &igmp_otmv, &igmp_ov, &igmp_iv, &flag_gem)){
        return ;
    }
    SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> vlan_num=%d, igmp_otmv=%d, igmp_ov=%d, igmp_iv=%d", vlan_num, igmp_otmv, igmp_ov, igmp_iv);
    
    //获取ipv4头里的total和head长度，以此判定来的包是V2还是V3
    p = igmp_data;    //指针偏移到ipv4头开始处，目的地址(6)+原地址(6)+VLAN字节长度+类型(2)
    p = p +(14+vlan_num*4);
    head_len = *p;  
    head_len = head_len&0x0f; 
    head_len *= 4; //head 实际长度要乘4
  
    p = p+2;
    temp = *p;
    p = p+1;
    total_len = *p;    
    total_len = (temp<<8) | total_len; 
    #ifdef IGMP_MLD_DEBUG
    print_debug("Debug,vlan_num = %d\n",vlan_num);
    print_debug("Debug,head_len = %d\n",head_len);
    print_debug("Debug,total_len = 0x%x\n",total_len);
    #endif
    
    if(IGMP_MINLEN == total_len - head_len){ 
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "igmp v2:");
        //IGMP-V2
        memcpy(&igmp_rcv_data.igmp_mac_header, igmp_data, sizeof(igmp_rcv_data.igmp_mac_header));
        /*Modified by sammy@2018/11/9 for ip_header option*/
        #if 0
        memcpy(&igmp_rcv_data.ip_type, igmp_data+(12+vlan_num*4), 
        				sizeof(igmp_rcv_data.ip_type)+sizeof(igmp_rcv_data.igmp_ip_header)+sizeof(igmp_rcv_data.igmp_content));
        #else
        memcpy(&igmp_rcv_data.ip_type, igmp_data+(12+vlan_num*4), 
        		sizeof(igmp_rcv_data.ip_type)+sizeof(igmp_rcv_data.igmp_ip_header));
        memcpy(&igmp_rcv_data.igmp_content, igmp_data+(12+vlan_num*4)+sizeof(igmp_rcv_data.ip_type)+head_len,sizeof(igmp_rcv_data.igmp_content));
        #endif

        ptype = &igmp_rcv_data.igmp_content.igmp_type;
        sprintf(buff, "%d.%d.%d.%d",igmp_rcv_data.igmp_ip_header.ip_src[0]
                                   ,igmp_rcv_data.igmp_ip_header.ip_src[1]
                                   ,igmp_rcv_data.igmp_ip_header.ip_src[2]
                                   ,igmp_rcv_data.igmp_ip_header.ip_src[3]);

        igmp_addr = inet_addr(buff);
        memcpy(&src, &igmp_addr, 4);
        igmplen = sizeof(igmpr_t);
        iph = (struct ip*)(igmp_data+(12+vlan_num*4)+sizeof(igmp_rcv_data.ip_type));
    
    }
    else{ 
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "igmp v3:");
        //IGMP-V3
        iph = (struct ip*)(igmp_data+(12+vlan_num*4)+sizeof(igmp_rcv_data.ip_type));
        ptype = igmp_data + (12+vlan_num*4) + sizeof(igmp_rcv_data.ip_type) + head_len;
        memcpy(&src, &iph->ip_src, 4);
        igmplen = n - (12+vlan_num*4) - sizeof(igmp_rcv_data.ip_type) - head_len;
    }

    
    /*lookup the network interface by vlan id from which the packet arrived*/
    vlan_id = ifp->igmpi_socket;
    ifpi = ifp;//zon_igmprt_interface_lookup_vlanid(igmprt,vlan_id);

    igmp_mode = igmp_mode_config_get(vlan_id);
    
    SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> vlan_id = %d, n= %d, *ptype=%d",vlan_id,n, *ptype);
    SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> src = %s",inet_ntoa(src));
    //print_debug("ptype = 0x%x, src= %s,igmplen =%d",*ptype ,inet_ntoa(src), igmplen);
    SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp_mode=%d", igmp_mode);//king zhu debugs
    
    if(0 >= igmp_mode){
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp_mode disable!");
        return;
    }
    else if(IGMP_MODE_SNOOPING ==  igmp_mode){
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp_mode snooping!");
        /* Handle the message */
        switch (*ptype) {
            case IGMP_MEMBERSHIP_QUERY:
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp query:");
                /* if the data is received by illegal port, aborting */
                if(ZON_IGMP_FROM_NULL == ((ifp->igmpi_from>>24)&0xff)){
                    print_debug("Received a unknowable port IGMP data, aborting!");
                    return;
                }

                /* 如果收到的消息是从PON下行发上来的，则应该丢弃，
                    因为我们的PON不是ROUTER，暂时不支持双向的操作 */
                if((ZON_IGMP_FROM_UP) != ((ifp->igmpi_from>>24)&0xff)){
                    print_debug("Received a downstream port[%02d/%02d] IGMP data, Drop!"
                            , (ifp->igmpi_from>>16)&0xff
                            , (ifp->igmpi_from>>8)&0xff);
                    break;
                }
                //Chanel by sammy@2018/7/23 NO IGMP-V1
                #if 0 
                query = (igmpv3q_t *)(igmp_data + (iph->ip_hl << 2));
                
                /* notes by king zhu, srsp当被设置成1的时候，
                    S标志表示任何接收路由器禁止更新它们在收到查询时要更新的那些定时器。
                    即路由器不对该报文进行处理。
                    但它不禁止查询者选举或者普通的在路由器上执行的主机端的查询处理 */
                srsp=IGMP_SRSP(query);
                
                if (query->igmpq_code == 0){
                    /*version 1 query*/
                    LOG((LOG_DEBUG, "igmpv1 query \n"));
                    /* 这个是收到IGMP V1的查询包 */
                    //receive_membership_query(ifpi,query->igmpq_group,NULL,src.s_addr,0,srsp);
                    igmp_snooping_receive_membership_query(ifpi, query->igmpq_group
                            ,NULL,src.s_addr,0,srsp, ifp->igmpi_from, n, IGMP_VERSION_1);
                }else 
                #endif
                
                if (igmplen == 8){
                    SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp query: v2");
                    /*version 2 query*/
                    //receive_membership_query(ifpi,query->igmpq_group,NULL,src.s_addr,0,srsp);
                    /* 这个是收到IGMP V2的查询包 */
                    /* Modefine by sammy@2018/7/23
                    igmp_snooping_receive_membership_query(ifpi, query->igmpq_group
                            , NULL, src.s_addr, 0, srsp, ifp->igmpi_from, n, IGMP_VERSION_2);
                    */
                    
                    query_v2 = (igmpr_t *)(igmp_data + (12+vlan_num*4) + sizeof(igmp_rcv_data.ip_type)+head_len);
                    igmp_snooping_receive_membership_query(ifpi, query_v2->igmpr_group
                            , NULL, src.s_addr, 0, FALSE, ifp->igmpi_from, n, IGMP_VERSION_2);
                    
                }else if (igmplen >= 12){
                    SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp query: v3");
                    
                    query = (igmpv3q_t *)(igmp_data + (12+vlan_num*4) + sizeof(igmp_rcv_data.ip_type)+head_len);
                    srsp=IGMP_SRSP(query);
                    //IGMPv3携带源地址的查询：
                    //普遍组查询报文中，既不携带组地址，也不携带源地址；
                    //特定组查询报文中，携带组地址，但不携带源地址；
                    //特定源组查询报文中，既携带组地址，还携带一个或多个源地址
                    /*version 3 query*/
                    //receive_membership_query(ifpi,query->igmpq_group,query->igmpq_sources,src.s_addr,query->igmpq_numsrc,srsp);
                    igmp_snooping_receive_membership_query(ifpi, query->igmpq_group
                            , query->igmpq_sources, src.s_addr, query->igmpq_numsrc
                            , srsp, ifp->igmpi_from, n, IGMP_VERSION_3);
                }
                break;
            //Chanel by sammy@2018/8/16 暂不支持v1
            //case IGMP_V1_MEMBERSHIP_REPORT:
            case IGMP_V2_MEMBERSHIP_REPORT:
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp v2 report:");
                /* if the data is received by illegal port, aborting */
                if(ZON_IGMP_FROM_NULL == ifp->igmpi_from){
                    print_debug("Received a unknowable port IGMP data, aborting!");
                    return;
                }

                if((ZON_IGMP_FROM_UP) == ((ifp->igmpi_from>>24)&0xff)){
                    SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> Report package from uplink port, Drop skipped!");
                    //return;
                }
                
                igmp_snooping_interface_membership_report_v12(igmprt, ifpi,src
                        , (igmpr_t*) ptype, igmplen, ifp->igmpi_from, n);

                break;
            case IGMP_V3_MEMBERSHIP_REPORT:
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp v3 report:");
                /* if the data is received by illegal port, aborting */
                if(ZON_IGMP_FROM_NULL == ((ifp->igmpi_from>>24)&0xff)){
                    print_debug("Received a unknowable port IGMP data, aborting!");
                    return;
                }

                if((ZON_IGMP_FROM_UP) == ((ifp->igmpi_from>>24)&0xff)){
                    SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> Report package from uplink port, Drop skipped!");
                    //return;
                }
                //Modefine by sammy@2018/7/13
                //printf("report source %s",inet_ntoa(src));
                //report = (igmp_report_t *)(ifpi->igmpi_buf + (iph->ip_hl << 2));
                //igmp_interface_membership_report_v3(igmprt,ifpi,src,report,sizeof(report));
                report = (igmp_report_t *)(ifpi->igmpi_buf + (12+vlan_num*4+2) + head_len);
                igmp_snooping_interface_membership_report_v3(igmprt, ifpi, src
                      , report, sizeof(report), ifp->igmpi_from, n, ifp->igmpi_bufsize);
                break;
            case IGMP_V2_MEMBERSHIP_LEAVE:
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp v2 leave:");
                /* if the data is received by illegal port, aborting */
                if(ZON_IGMP_FROM_NULL == ((ifp->igmpi_from>>24)&0xff)){
                    print_debug("Received a unknowable port IGMP data, aborting!");
                    return;
                }

                if((ZON_IGMP_FROM_UP) == ((ifp->igmpi_from>>24)&0xff)){
                    SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> Leave package from uplink port, Drop skipped!");
                    //return;
                }
                
                igmp_snooping_interface_membership_leave_v2(igmprt, 
                        (igmp_interface_t *)ifpi, src
                          , (igmpr_t*) ptype, igmplen, ifp->igmpi_from, n);
                break;
            default:
                print_err("Receive unkown IGMP type: 0x%x\n", *ptype);
                break;
            }
        /* 在这里处理snooping mode */
        //zon_igmp_snooping_process_packet(igmprt,ifp, n);
        
    }
    else{//这里处理proxy
        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp_mode proxy!");
        
        #ifdef IGMP_MLD_DEBUG
        print_debug("igmp proxy type is 0x%x\n", *ptype);
        #endif
        switch (*ptype) {
        case IGMP_MEMBERSHIP_QUERY:
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp query:");
        
            /* if the data is received by illegal port, aborting */
            if(ZON_IGMP_FROM_NULL == ((ifp->igmpi_from>>24)&0xff)){
                print_debug("Received a unknowable port IGMP data, aborting!\n");
                return;
            }
            
            /* if the packet is form PON , aborting */
            if((ZON_IGMP_FROM_UP) != ((ifp->igmpi_from>>24)&0xff)){
                print_debug("Received a downstream port[%02d/%02d] IGMP data, aborting!\n"
                        , (ifp->igmpi_from>>16)&0xff
                        , (ifp->igmpi_from>>8)&0xff);
                break;
            }
            
            //Chanel by sammy@2018/08/16 不支持v1
             #if 0
            //query = (igmpv3q_t *)(ifp->igmpi_buf + (iph->ip_hl << 2));
            query = (igmpv3q_t *)(igmp_data + (iph->ip_hl << 2));
            /* notes by king zhu, srsp当被设置成1的时候，
                S标志表示任何接收路由器禁止更新它们在收到查询时要更新的那些定时器。
                即路由器不对该报文进行处理。
                但它不禁止查询者选举或者普通的在路由器上执行的主机端的查询处理 */
            srsp=IGMP_SRSP(query);
            if (query->igmpq_code == 0){
                /*version 1 query*/
                zon_igmp_debug(LOG_DEBUG, "igmpv1 query \n");
                /* 这个是收到IGMP V1的查询包 */
                //receive_membership_query(ifpi,query->igmpq_group,NULL,src.s_addr,0,srsp);
                ts_receive_membership_query(ifpi, query->igmpq_group
                        ,NULL,src.s_addr,0,srsp, ifp->igmpi_from, IGMP_VERSION_1);
            }else 
            #endif
            if (igmplen == 8){
                /*version 2 query*/
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp query: v2");
                
                //Change by sammy@2018/8/13
                //ts_receive_membership_query(ifpi, query->igmpq_group, NULL, src.s_addr, 0, srsp, ifp->igmpi_from, IGMP_VERSION_2);
                query_v2 = (igmpr_t *)(igmp_data + (12+vlan_num*4) + sizeof(igmp_rcv_data.ip_type)+head_len);
                ts_receive_membership_query(ifpi, query_v2->igmpr_group, NULL, src.s_addr, 0, FALSE, ifp->igmpi_from, IGMP_VERSION_2);
                
            }else if (igmplen >= 12){
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp query: v3");
                
                //IGMPv3携带源地址的查询：
                //普遍组查询报文中，既不携带组地址，也不携带源地址；
                //特定组查询报文中，携带组地址，但不携带源地址；
                //特定源组查询报文中，既携带组地址，还携带一个或多个源地址

                //Add by sammy@2018/08/16
                query = (igmpv3q_t *)(igmp_data + (12+vlan_num*4) + sizeof(igmp_rcv_data.ip_type)+head_len);
                srsp=IGMP_SRSP(query);
                
                /*version 3 query*/
                //receive_membership_query(ifpi,query->igmpq_group,query->igmpq_sources,src.s_addr,query->igmpq_numsrc,srsp);
                ts_receive_membership_query(ifpi, query->igmpq_group
                        , query->igmpq_sources, src.s_addr, query->igmpq_numsrc
                        , srsp, ifp->igmpi_from, IGMP_VERSION_3);
            }
            break;
        //Chanel by sammy@2018/8/16 暂不支持v1
        //case IGMP_V1_MEMBERSHIP_REPORT:
        case IGMP_V2_MEMBERSHIP_REPORT:
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp v2 report:");
            
            /* if the data is received by illegal port, aborting */
            if(ZON_IGMP_FROM_NULL == ((ifp->igmpi_from>>24)&0xff)){
                print_debug("Received a unknowable port IGMP data, aborting!\n");
                return;
            }

            if((ZON_IGMP_FROM_UP) == ((ifp->igmpi_from>>24)&0xff)){
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> Report package from uplink port, Drop!");
                return;
            }
            //igmp_interface_membership_report_v12(igmprt,ifpi,src, (igmpr_t*) ptype, igmplen);
            ts_igmp_interface_membership_report_v12(igmprt, ifpi,src
                    , (igmpr_t*) ptype, igmplen, ifp->igmpi_from);
            break;
        case IGMP_V3_MEMBERSHIP_REPORT:
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp v3 report:");
            
            /* if the data is received by illegal port, aborting */
            if(ZON_IGMP_FROM_NULL == ifp->igmpi_from){
                print_debug("Received a unknowable port IGMP data, aborting!\n");
                return;
            }

            if((ZON_IGMP_FROM_UP) == ((ifp->igmpi_from>>24)&0xff)){
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> Report package from uplink port, Drop!");
                return;
            }
            
              //printf("report source %s",inet_ntoa(src));
              //report = (igmp_report_t *)(ifpi->igmpi_buf + (iph->ip_hl << 2));
              //Change by sammy@2018/8/10
              //report = (igmp_report_t *)(igmp_data + (iph->ip_hl << 2));
              //igmp_interface_membership_report_v3(igmprt,ifpi,src,report,sizeof(report));
              report = (igmp_report_t *)(ifpi->igmpi_buf + (12+vlan_num*4+2) + head_len);
              ts_igmp_interface_membership_report_v3(igmprt, ifpi, src
                      , report, sizeof(report), ifp->igmpi_from);
            break;
        case IGMP_V2_MEMBERSHIP_LEAVE:
            SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> igmp v2 leave:");
            
            /* if the data is received by illegal port, aborting */
            /* 不知道从哪儿来的包，丢弃 */
            if(ZON_IGMP_FROM_NULL == ((ifp->igmpi_from>>24)&0xff)){
                print_debug("Received a unknowable port IGMP data, aborting!\n");
                return;
            }
            
            /* 从上行来的leave报文，丢弃 */
            if((ZON_IGMP_FROM_UP) == ((ifp->igmpi_from>>24)&0xff)){
                SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> Leave package from uplink port, Drop!");
                return;
            }
            ts_igmp_interface_membership_leave_v2((igmp_router_t *)igmprt
                    , (igmp_interface_t *)ifpi
                    , src
                    , (igmpr_t*) ptype
                    , sizeof(report)
                    , (unsigned int)ifp->igmpi_from);
            break;
        default:
            print_debug("Receive unkown IGMP type: 0x%x\n", *ptype);
            break;
        }
    }
    return;
}

/*
 * void igmprt_input()
 *
 * Process an incoming igmp message
 */
void
igmprt_input(igmp_router_t* igmprt, igmp_interface_t* ifp)
{

    /*struct msghdr msg;
    struct iovec iov;
    struct cmsghdr *cmsg;
    char *ctrl = (char *)malloc(MAXCTRLSIZE);*/
    
    int if_index;
    struct sockaddr_in sin;
    struct ip *iph;
    unsigned char *ptype;
    int n, len, igmplen;
    igmp_report_t *report;
    igmpv3q_t *query;
        struct in_addr src;
    int srsp;
    igmp_interface_t *ifpi;

    /* Read the igmp message */
    /*iov.iov_base = (char *)ifp->igmpi_buf;
    iov.iov_len = ifp->igmpi_bufsize;
    msg.msg_iov = &iov;
    msg.msg_iovlen= 1;
    msg.msg_control = ctrl;
    msg.msg_controllen = MAXCTRLSIZE;*/

    /*n=recvmsg(ifp->igmpi_socket,&msg,0);*/

    //for(cmsg=CMSG_FIRSTHDR(&msg); cmsg != NULL;cmsg =CMSG_NXTHDR(&msg,cmsg)) {
        /*if (cmsg->cmsg_type == IP_RECVIF){
            if_index = CMSG_IFINDEX(cmsg);*//* returns 1 or 2*/
            //if_index --; /* for us interfaces are 0 or 1*/

        //}
    //}
    
    len = sizeof(sin);

    //要建立1024个VLAN socket，从PMC中读取相应VLAN的数据

    //如果收到的包不是任何配置VLAN的数据，在每次去g_igmp_data取数据时
    //把后面收到的数据的没处理次数加1，当发现收到的数据没有处理次数太多，丢弃这个数据
    n = recvfrom(ifp->igmpi_socket, ifp->igmpi_buf, ifp->igmpi_bufsize, 0,
        (struct sockaddr*)&sin, (socklen_t *)&len);

    if (n <= sizeof(*iph))
        return;

    /* Set pointer to start of report */
    iph = (struct ip*) ifp->igmpi_buf;
    if ((igmplen = n - (iph->ip_hl << 2)) < IGMP_MINLEN)
        return;
    
    src=iph->ip_src;
     ptype = (uint8*)(ifp->igmpi_buf + (iph->ip_hl << 2));
    /*lookup the network interface from which the packet arrived*/
    if_index =  ifp->igmpi_index;
    ifpi = igmprt_interface_lookup_index(igmprt,if_index);
    /* Handle the message */
    switch (*ptype) {
    case IGMP_MEMBERSHIP_QUERY:
        query = (igmpv3q_t *)(ifp->igmpi_buf + (iph->ip_hl << 2));
        srsp=IGMP_SRSP(query);
        if (query->igmpq_code == 0){
            /*version 1 query*/
            LOG((LOG_DEBUG, "igmpv1 query \n"));
            receive_membership_query(ifpi,query->igmpq_group,NULL,src.s_addr,0,srsp);
        }else if (igmplen == 8){
            /*version 2 query*/
            LOG((LOG_DEBUG, "igmpv2 query \n"));
            receive_membership_query(ifpi,query->igmpq_group,NULL,src.s_addr,0,srsp);
        }else if (igmplen >= 12){
            /*version 3 query*/
            receive_membership_query(ifpi,query->igmpq_group,query->igmpq_sources,src.s_addr,query->igmpq_numsrc,srsp);
        }
        break;
    case IGMP_V1_MEMBERSHIP_REPORT:
    case IGMP_V2_MEMBERSHIP_REPORT:
        igmp_interface_membership_report_v12(igmprt,ifpi,src, (igmpr_t*) ptype, igmplen);
        break;
    case IGMP_V3_MEMBERSHIP_REPORT:
      //printf("report source %s",inet_ntoa(src));
      report = (igmp_report_t *)(ifpi->igmpi_buf + (iph->ip_hl << 2));
      igmp_interface_membership_report_v3(igmprt,ifpi,src,report,sizeof(report));
            break;
    default:
        break;
    }
}

/*
 * void* igmprt_input_thread(void* arg)
 *
 * Wait on all interfaces for packets to arrive
 */
void*
igmprt_input_thread(void* arg)
{
    igmp_router_t* igmprt = (igmp_router_t*) arg;    
    igmp_interface_t* ifp = NULL, buffer;
    uint8 buff[MAX_MSGBUFSIZE];
    int n;
    uint16 vlan_socket = 0;
    uint32 igmpi_from = 0;
    int length = MAX_MSGBUFSIZE/2;


    /* Wait for data on all sockets */
    while(1){
        #if 0   //masked by mandy @20200112
        if(!igmp_mld_global_control_get()){
            time_wait(TIME_DELAY_100MS);
            continue;
        }
        #endif
        
        n=0;
        igmprt = (igmp_router_t *)&router;
        memset(buff, 0x00, MAX_MSGBUFSIZE);
        n = ts_igmp_recvfrom(&vlan_socket
                            , buff
                            , length
                            , (unsigned int *)&igmpi_from);
        if(n <= 0){
            //time_wait(TIME_DELAY_10MS);
            continue;
        }

        SW_PRINT_DEBUG(SW_DEBUG_IGMP_DUMP, "==> vlan_socket=%d, n=%d, igmpi_from=0x%08x", vlan_socket, n, igmpi_from);
        
        #ifdef IGMP_MLD_DEBUG
        print_debug("Debug,vlan_socket = %d", vlan_socket);
        print_debug("Debug,length = %d", length);
        print_debug("Debug,igmpi_from = %X", igmpi_from);
        printf("igmp packet:n=%d, sizeof(struct ip)=%d\n", n, sizeof(struct ip)); //king zhu debugs
        ts_igmp_dump_packet(LOG_DEBUG, (uint8*)buff, n);
        #endif
        
       
        if (n <= sizeof(struct ip)){
            //time_wait(TIME_DELAY_10MS);
            continue;
        }

        //用所带组播组在的组播vlan，从router表中获取到该组播Vlan的配置
        for (ifp = igmprt->igmprt_interfaces; ifp; ifp = ifp->igmpi_next) {
            #ifdef IGMP_MLD_DEBUG
            print_debug("socket=%d, vlan_socket=%d\n",ifp->igmpi_socket, vlan_socket);
            print_debug("igmpi_from=0x%x\n", ifp->igmpi_from);
            #endif
            if(vlan_socket == ifp->igmpi_socket){
                
                memcpy(ifp->igmpi_buf,buff,n);
                ifp->igmpi_from = igmpi_from;
                ifp->igmpi_bufsize = n;
                ts_igmprt_input(igmprt, ifp);
                
                //time_wait(TIME_DELAY_10MS);
            }else{
                //time_wait(TIME_DELAY_10MS);
            }

        } 
        //time_wait(TIME_DELAY_10MS);   //masked by mandy @20190531
    }

    print_err("Error : igmprt_input_thread quit!\r\n");
    return NULL;
}

/*
 * void igmprt_start(igmp_router_t* igmprt)
 *
 * Start the threads of this router 
 */
void
igmprt_start(igmp_router_t* igmprt)
{
    int err;

    /* Return if already running */
    if (igmprt->igmprt_running)
        return;
    
    /* Create and start the timer handling (thread) */
    igmprt->igmprt_flag_timer = 1;
    igmprt->igmprt_thr_timer = (pthread_t)NULL;
    
    //stephen, 20150604
    #if 1
    if ((err = pthread_create(&igmprt->igmprt_thr_timer, NULL, 
        igmprt_timer_thread, (void*) igmprt)) != 0)
        print_err("couldn't start timer thread\n");
    #endif

    /* Create and start input handling (thread) */
    igmprt->igmprt_flag_input = 1;
    igmprt->igmprt_thr_input = (pthread_t)NULL;
    if ((err = pthread_create(&igmprt->igmprt_thr_input, NULL, 
        igmprt_input_thread, (void*) igmprt)) != 0)
        print_err("couldn't start input thread\n");
    
    
    igmprt->igmprt_running = 1;
}

/*
 * void igmprt_stop(igmp_router_t* igmprt)
 *
 * Stop the threads of this router 
 */
void
igmprt_stop(igmp_router_t* igmprt)
{
    igmp_interface_t* ifp;
    int i=0;

    /* Return if not running */ 
    if (! igmprt->igmprt_running)
        return;

    k_stop_proxy(igmprt->igmprt_socket);

    /* Signal threads to stop */
    igmprt->igmprt_flag_timer = 0;
    igmprt->igmprt_flag_input = 0;

    /* Wait for the threads to finish */
    /* XXX Should use attach */ 
    igmprt->igmprt_running = 0;
    /* Make sure select of  input-thread wakes up */    
    /*if ((ifp = igmprt->igmprt_interfaces))
        write(ifp->igmpi_socket, &i, sizeof(i));*/
    sleep(3);
}

/*
 * void igmprt_print()
 *
 * Print the status of the igmpv3 proxy/router
 */
void
igmprt_print(igmp_router_t* igmprt)
{
    igmp_interface_t* ifp;

    assert(igmprt != NULL);
    printf("igmp router:\n");
    for (ifp = igmprt->igmprt_interfaces; ifp; ifp = ifp->igmpi_next)
        igmp_interface_print(ifp);
}

/******************************************************************************
 *
 * The application
 *
 *****************************************************************************/

void
write_pid()
{
    FILE *fp = fopen(pidfile, "w");
    if (fp) {
        fprintf(fp, "%d\n", getpid());
        fclose(fp);
    }
}

void
done(int sig)
{
    igmprt_destroy(&router);
    unlink(pidfile);
    exit(0);
}

void parse_option(void)
{
  
  FILE *f;
  char linebuf[100];
  char *w, *s;
  int option;
  
  if ((f=fopen(DEFAULT_CONF_FILE_PATH,"r")) == NULL){
	  print_err("can't open config file: DEFAULT_CONF_FILE_PATH\n");
	  return;
  }

  while(fgets(linebuf,sizeof(linebuf),f) != NULL){
    s=linebuf;
    w=(char *)next_word(&s);
    option=wordToOption(w);
    switch(option){
    case EMPTY:
      continue;
      break;
    case IGMPVERSION:
      print_debug("version :");
      if (EQUAL((w=(char *)next_word(&s))," ")){
    igmp_version= DEFAULT_VERSION;
    print_debug("version set to default :%d\n",DEFAULT_VERSION);
      }
      else if(sscanf(w,"%d",&igmp_version) == 1){
    print_debug("%d\n",igmp_version);
      }
      break;
    case IS_QUERIER:
      print_debug("isquerier : ");
      if (EQUAL((w=(char *)next_word(&s))," ")){
    querier=DEFAULT_ISQUERIER;
    print_debug("is_querier set to default :%d\n",DEFAULT_ISQUERIER);
      }
      else if(sscanf(w,"%d",&querier) == 1)
    print_debug("%d\n",querier);
    break;
     case UPSTREAM:
        w=(char *)next_word(&s);
        upstream = inet_addr(w);
    break;
    default:
      print_debug("unknown option\n");

    }
  }
  fclose(f);
}

int igmp_process_init(void)
{
    struct in_addr addr;
    struct sockaddr_in *psin;
    interface_list_t *ifl, *ifp;
    char cmd[BUF_CMD];
    char *i,*group,*str1;
    igmp_group_t *gp;
    struct in_addr gr,interface;
    vifi_t vifi;
    unsigned char up_or_down;

    #if 0
    /* log_level = LOG_INFO; */
    log_level = LOG_DEBUG;
    
    /* Initialize */
    signal(SIGUSR1, done);
    signal(SIGKILL, done);
    signal(SIGABRT, done);
    signal(SIGTERM, done);
    signal(SIGHUP, done);
    write_pid();
    #endif
    /*parse option on config file*/
    //parse_option();
    #if 0
    /* Create and initialize the router */
    igmprt_init(&router);
    
    //k_init_proxy(((igmp_router_t *) &router)->igmprt_socket);
    numvifs = 0;

    //return 0;
    /* Add all the multicast enabled ipv4 interfaces */
    #if 0
    ifl = get_interface_list(AF_INET, IFF_MULTICAST, IFF_LOOPBACK);
    
    for (vifi=0,ifp=ifl;ifp;ifp=ifp->ifl_next,vifi++) {
        psin = (struct sockaddr_in*) &ifp->ifl_addr;
        igmprt_interface_add(&router, psin->sin_addr, ifp->ifl_name,vifi);
        k_proxy_add_vif(((igmp_router_t *) &router)->igmprt_socket,psin->sin_addr.s_addr,vifi);
        numvifs++;
    }
    #endif
    
    unsigned short vlan_id=0;
    
    //igmprt_interface_add(&router, psin->sin_addr, ifp->ifl_name,vifi);
    zon_igmprt_interface_vlan_add(&router, vlan_id, ifp->ifl_name,vifi, up_or_down);
    
    #endif
    ts_igmp_proxy_macaddr_init();   //added by mandy @20200111
    
    //Add by sammy@2018/7/9 for init igmp var
    ts_igmp_init();
    
    //free_interface_list(ifl);
    /* Print the status of the router */
    igmprt_print(&router);
    
    /* Start the router */
    igmprt_start(&router);
    
#if 0
		while (go_on) {
		/* Read and process commands */
		printf("> ");
		fflush(stdout);
		if (fgets(cmd, BUF_CMD, stdin) != NULL)
		go_on=process_cmd(cmd);
		}

		/* Done */
		done(0);
#endif

    print_debug("ts_igmp_process_init start\n");
    return 0;
}
void print_usage()
{
    printf("g adress multicast:show a group state\n");
    printf("s adress unicast  :show a source state\n");
    printf("a          :show the IGMP table\n");
    printf("q          :quit\n");
}
/* Process a command */
int process_cmd (cmd)
    char *cmd;
{
    char *line;
    char group[20],i[20],source[20];
    igmp_group_t *gp;
    igmp_src_t *src;
    struct in_addr interface,gr,srcaddr;
    igmp_interface_t *ifp;
    /* skip white spaces */
    line = cmd + 1;
    while (isblank(*line)) line ++;
    switch (*cmd) {
        case '?':
            print_usage();
            return 1;
        case 'q':
            return 0;
        case 'g':
           /* print a group details*/
           if (sscanf(line,"%s",group) != 1){
            printf("-1\n");
            return 1;
           }
          /* interface.s_addr=inet_addr(i);*/
           gr.s_addr=inet_addr(group);
           for (ifp=(&router)->igmprt_interfaces;ifp;ifp=ifp->igmpi_next){
                gp=igmprt_group_lookup(&router,ifp->igmpi_addr,gr);
            if (gp != NULL){ 
                printf("interface: %s\n",inet_ntoa(ifp->igmpi_addr));    
                       igmp_group_print(gp);
            } else
               printf("unknown group\n");
           }
               return 1;
        case 's':
            /* print a source of a group details*/
            if (sscanf(line,"%s",source) !=1){    
            printf("-1\n");
            return 1;
            }
            gr.s_addr=inet_addr(group);
            srcaddr.s_addr=inet_addr(source);    
            for (ifp=(&router)->igmprt_interfaces;ifp;ifp=ifp->igmpi_next)
            for (gp=ifp->igmpi_groups;gp;gp=gp->igmpg_next)                
                if ((src=igmp_group_src_lookup(gp,srcaddr)) != NULL){
                    printf("interface : %s\n",inet_ntoa(ifp->igmpi_addr));
                    printf("\tgroup : %s\n",inet_ntoa(gp->igmpg_addr));
                    igmp_src_print(src);
                }
            return 1;
    
           case 'a' :
         /*print all details of the router*/
         /*igmprt_print(&router);   with this more details*/
         igmp_info_print(&router);  /* but this more beautiful*/
        return 1;
           default    :
          printf("-1\n");
          return 1;
               }
  return 1;
}        



#if 0
/*return = 0; no group exist, */
int zon_check_group_whether_exist(struct zon_mcast_group *datas, unsigned char macaddr[],
                                                                  unsigned int vlannum)
{
    struct zon_mcast_group *p1;
    
    if (NULL == datas)
        return R_NONE;

    p1 = datas;
    
    while (p1 != NULL) {
        
        if ((p1->macaddr[0] == macaddr[0] && 
            p1->macaddr[1] == macaddr[1] &&
            p1->macaddr[2] == macaddr[2] &&
            p1->macaddr[3] == macaddr[3] &&
            p1->macaddr[4] == macaddr[4] &&
            p1->macaddr[5] == macaddr[5]) && 
            (p1->vlanid == vlannum)) {
            return R_GROUP_EXIST;
        }
        p1 = p1->next;
    }
    return R_GROUP_NOT_EXIST;
    
}


int zon_get_multi_mac_addr_from_ip(unsigned int addr, unsigned char macaddr[])
{
    if (macaddr == NULL)
        return -1;
    
    macaddr[0] = 0x01;
    macaddr[1] = 0x0;
    macaddr[2] = 0x5e;

    macaddr[3] = (addr >> 16) & 0x7f;
    macaddr[4] = (addr >> 8) & 0xff;
    macaddr[5] = addr & 0xff; 

    return 0;
}

int add_port_to_group(unsigned int vlannm, unsigned char macaddr[], unsigned int port)
{

    struct mcast_group *p1;
    p1 = Mgroup.datas.next;
    
    while (p1 != NULL) {
        if ((p1->macaddr[0] == macaddr[0]) && 
            (p1->macaddr[1] == macaddr[1]) &&
            (p1->macaddr[2] == macaddr[2]) &&
            (p1->macaddr[3] == macaddr[3]) &&
            (p1->macaddr[4] == macaddr[4]) &&
            (p1->macaddr[5] == macaddr[5]) &&
            (p1->vlanid == vlannm)) {

            p1->portbit = SET_BIT(p1->portbit, port);
            return R_NONE;
        }
        p1 = p1->next;
    }
    
    return R_GROUP_NOT_EXIST;
    
}

int add_mcastgroup_to_list(struct zon_mcast_group *datas, unsigned char macaddr[],
                                                             unsigned int vlannum,
                                                             unsigned int port)
{
    struct zon_mcast_group *temp = NULL;
    struct zon_mcast_group *p1;

    if (NULL == (temp = (struct zon_mcast_group *)malloc(sizeof(struct zon_mcast_group)))) {
        printf("not enough memory for group save\n");
        return R_NOT_ENOUGH_MEMORY;
    }
    //printf("kevin %s,%d %d %d\n", __func__, __LINE__, vlannum, port);
    memset(temp, 0, sizeof(struct zon_mcast_group));
    temp->macaddr[0] = macaddr[0];
    temp->macaddr[1] = macaddr[1];
    temp->macaddr[2] = macaddr[2];
    temp->macaddr[3] = macaddr[3];
    temp->macaddr[4] = macaddr[4];
    temp->macaddr[5] = macaddr[5];

    temp->vlanid = vlannum;
    temp->next = NULL;

    temp->portbit = SET_BIT(temp->portbit, port);

    //printf("kevin %s,%d\n", __func__, __LINE__);
    
    p1 = datas;
    
    while (p1->next != NULL) {
        p1 = p1->next;
    }
    p1->next = temp;

    return R_NONE;
    
}

int zon_igmprt_snooping_thread(void)
{
    int igmpi_bufsize = MAX_MSGBUFSIZE/2, igmpi_socket, n;
    int igmplen;
    char *igmpi_buf, igmp_data;
    unsigned int     igmpi_from;
    struct ip *iph;
    struct in_addr src;
    unsigned char *ptype;
    short int vlan_id, *ip_type, vlan_hdr_len=0;
    struct zon_igmp_vlan_header_entry *vlan_hdr;
    igmpr_t* report;
    char macaddr[6] = {0x0,0x0,0x0,0x0,0x0,0x0};
    int rv;
    
    if ((igmpi_buf = (char*) malloc(igmpi_bufsize)) == NULL) {
        fprintf (stdout, "Error malloc igmpi_buf\n");
        perror("Error malloc igmpi_buf!\n");
        system("fw_setenv reboot_cause Error malloc igmpi_buf");
        usleep(100);
        system("reboot");
    }    
    
    if(PASSOFT_INIT_COMPLETE != g_passoft_module_status)
    {
        sleep(2);
    }else{
        while(TRUE){
            if(!zon_igmp_get_snooping_flag()){
                sleep(1);
            }else{
                memset(igmpi_buf, 0x00, igmpi_bufsize);
                n = zon_igmp_recvfrom(igmpi_socket
                                    , igmpi_buf
                                    , igmpi_bufsize
                                    , &igmpi_from);
                
                if(n<=0 || n <= sizeof(*iph)){
                    goto zon_snooping_err;
                }
                
                printf("********************************************\n"); //king zhu debugs
                //识别是否是带vlan数据
                ip_type = (short int *)(igmpi_buf + 
                    sizeof(struct zon_igmp_mac_header_entry));
                if(ZON_VLAN_TYPE == *ip_type){
                    vlan_hdr_len = sizeof(struct zon_igmp_vlan_header_entry);
                    vlan_hdr = (struct zon_igmp_vlan_header_entry *)(igmpi_buf 
                            + sizeof(struct zon_igmp_mac_header_entry));
                    vlan_id = vlan_hdr->vlan_id&0x0fff;
                }else{
                    vlan_hdr_len = 0;
                    vlan_id = 0;
                }
                
                iph = (struct ip*)(igmpi_buf 
                            + sizeof(struct zon_igmp_mac_header_entry)
                            + sizeof(struct zon_igmp_vlan_header_entry)+2);
                
                igmplen = n - (iph->ip_hl << 2)
                            - sizeof(struct zon_igmp_mac_header_entry)
                            - sizeof(struct zon_igmp_vlan_header_entry);
                igmp_data = (char *)(igmp_data 
                            + sizeof(struct zon_igmp_mac_header_entry)
                            + sizeof(struct zon_igmp_vlan_header_entry)+2);
                //if ((igmplen = n - (iph->ip_hl << 2)) < IGMP_MINLEN){
                if (igmplen < IGMP_MINLEN){
                    printf("%s %d igmplen=%d, n=%d, ip_hl=%d\n", __func__, __LINE__
                        , igmplen
                        , iph->ip_hl);//king zhu debugs
                    goto zon_snooping_err;
                }
                
                src=iph->ip_src;
                ptype = igmp_data + (iph->ip_hl << 2);
                igmplen = iph->ip_len - (iph->ip_hl << 2);

                  
                switch (*ptype) {
                    case IGMP_V1_MEMBERSHIP_REPORT:
                    case IGMP_V2_MEMBERSHIP_REPORT:
                        /* if the data is received by illegal port, aborting */
                        if(ZON_IGMP_FROM_NULL == igmpi_from){
                            printf("Received a unknowable port IGMP data, aborting!");
                            break;
                        }

                        if((ZON_IGMP_FROM_UP<<24) == igmpi_from){
                            printf("Received a upstream port IGMP data, aborting!");
                            break;
                        }
                        report = (igmpr_t*) ptype;
                        
                        memset(macaddr, 0x00, 6);
                        rv = zon_get_multi_mac_addr_from_ip(report->igmpr_group.s_addr, macaddr);
                        if(0 != rv){
                            break;
                        }
                        
                        if (((macaddr[3] == 0x0) && (macaddr[4] == 0x0) && (macaddr[5] == 0x01)) || 
                            ((macaddr[3] == 0x0) && (macaddr[4] == 0x0) && (macaddr[5] == 0x02)) || 
                            ((macaddr[3] == 0x0) && (macaddr[4] == 0x0) && (macaddr[5] == 0x16)))
                        {
                            break;   // it's speceal mcast address. needn't to process.
                        }
                        
                        rv = zon_check_group_whether_exist(&(g_mgroup.datas), macaddr, vlan_id); 
                        if (rv == R_GROUP_NOT_EXIST) {
                            if (g_mgroup.groupNum < MAX_MCAST_GROUP_NUM) {
                                rv = broadcom_mcast_group_create(vlan_id, macaddr);
                                if(0 != rv){
                                    printf(" create group %x:%x:%x:%x:%x:%x failed \n"
                                        , macaddr[0], macaddr[1]
                                        , macaddr[2], macaddr[3]
                                        , macaddr[4], macaddr[5]);
                                    break;
                                }

                                
                                rv = add_mcastgroup_to_list(&(g_mgroup.datas), macaddr, vlan_id, portnum);
                                if (rv != 0) {
                                    printf("add mcastgroup to list failed \n");
                                    return;
                                }
                                g_mgroup.groupNum += 1;

                                rv = broadcom_port_add_mcast_group(vlan_id, macaddr, portnum);
                                if (rv != 0) {
                                    printf(" port %d add group %x:%x:%x:%x:%x:%x failed \n", portnum, macaddrss[0], macaddrss[1],
                                                    macaddrss[2],macaddrss[3],macaddrss[4],macaddrss[5]);
                                    return;
                                }
                                rv = add_port_to_group(vlanid, macaddrss, portnum);
                                if (rv != R_NONE) {
                                    printf("add port %d to group %x:%x:%x:%x:%x:%x failed.\n", portnum,
                                                    macaddrss[0], macaddrss[1], macaddrss[2],macaddrss[3],macaddrss[4],macaddrss[5]);
                                    return;
                                }
                            }
                        }








                        //igmp_interface_membership_report_v12(igmprt,ifpi,src, (igmpr_t*) ptype, igmplen);
                        igmp_snooping_interface_membership_report_v12(igmprt, ifpi,src
                                , (igmpr_t*) ptype, igmplen, ifp->igmpi_from, n);
                        //igmp_report_v12 = (igmpr_t*) ptype;

                        //igmp_snooping_send_packet(ifp->igmpi_buf, n, ifp->igmpi_from, igmp_report_v12->igmpr_group.s_addr);
                        break;
                    case IGMP_MEMBERSHIP_QUERY:
                        /* if the data is received by illegal port, aborting */
                        if(ZON_IGMP_FROM_NULL == ifp->igmpi_from){
                            printf("Received a unknowable port IGMP data, aborting!");
                            return;
                        }

                        /* 如果收到的消息是从PON下行发上来的，则应该丢系，
                            因为我们的EPON不是ROUTER，暂时不支持双向的操作 */
                        if((ZON_IGMP_FROM_UP<<24) != ifp->igmpi_from){
                            printf("Received a downstream port[%02d/%02d] IGMP data, aborting!"
                                    , (ifp->igmpi_from>>16)&0xff
                                    , (ifp->igmpi_from>>8)&0xff);
                            break;
                        }
                        
                        query = (igmpv3q_t *)(igmp_data + (iph->ip_hl << 2));
                        //query = (igmpv3q_t *)(ifp->igmpi_buf + (iph->ip_hl << 2));
                        /* notes by king zhu, srsp当被设置成1的时候，
                            S标志表示任何接收路由器禁止更新它们在收到查询时要更新的那些定时器。
                            即路由器不对该报文进行处理。
                            但它不禁止查询者选举或者普通的在路由器上执行的主机端的查询处理 */
                        srsp=IGMP_SRSP(query);
                        if (query->igmpq_code == 0){
                            /*version 1 query*/
                            LOG((LOG_DEBUG, "igmpv1 query \n"));
                            /* 这个是收到IGMP V1的查询包 */
                            //receive_membership_query(ifpi,query->igmpq_group,NULL,src.s_addr,0,srsp);
                            igmp_snooping_receive_membership_query(ifpi, query->igmpq_group
                                    ,NULL,src.s_addr,0,srsp, ifp->igmpi_from, n, IGMP_VERSION_1);
                        }else if (igmplen == 8){
                            /*version 2 query*/
                            LOG((LOG_DEBUG, "igmpv2 query \n"));
                            //receive_membership_query(ifpi,query->igmpq_group,NULL,src.s_addr,0,srsp);
                            /* 这个是收到IGMP V2的查询包 */
                            igmp_snooping_receive_membership_query(ifpi, query->igmpq_group
                                    , NULL, src.s_addr, 0, srsp, ifp->igmpi_from, n, IGMP_VERSION_2);
                        }else if (igmplen >= 12){
                            /* 由于现在不支持V3，故返回不处理 */
                            return;
                            
                            //IGMPv3携带源地址的查询：
                            //普遍组查询报文中，既不携带组地址，也不携带源地址；
                            //特定组查询报文中，携带组地址，但不携带源地址；
                            //特定源组查询报文中，既携带组地址，还携带一个或多个源地址
                            /*version 3 query*/
                            //receive_membership_query(ifpi,query->igmpq_group,query->igmpq_sources,src.s_addr,query->igmpq_numsrc,srsp);
                            igmp_snooping_receive_membership_query(ifpi, query->igmpq_group
                                    , query->igmpq_sources, src.s_addr, query->igmpq_numsrc
                                    , srsp, ifp->igmpi_from, n, IGMP_VERSION_3);
                        }
                        break;
                    case IGMP_V3_MEMBERSHIP_REPORT:
                        /* 由于现在不支持V3，故返回不处理 */
                        break;
                        /* if the data is received by illegal port, aborting */
                        if(ZON_IGMP_FROM_NULL == ifp->igmpi_from){
                            printf("Received a unknowable port IGMP data, aborting!");
                            return;
                        }

                        if((ZON_IGMP_FROM_UP<<24) == ifp->igmpi_from){
                            printf("Received a upstream port IGMP data, aborting!");
                            return;
                        }
                        
                          //printf("report source %s",inet_ntoa(src));
                          report = (igmp_report_t *)(ifpi->igmpi_buf + (iph->ip_hl << 2));
                          //igmp_interface_membership_report_v3(igmprt,ifpi,src,report,sizeof(report));
                          zon_igmp_snooping_interface_membership_report_v3(igmprt, ifpi, src
                                  , report, sizeof(report), ifp->igmpi_from, n);
                        break;
                    case IGMP_V2_MEMBERSHIP_LEAVE:
                        /* if the data is received by illegal port, aborting */
                        /* 不知道从哪儿来的包，丢弃 */
                        if(ZON_IGMP_FROM_NULL == ifp->igmpi_from){
                            printf("Received a unknowable port IGMP data, aborting!");
                            return;
                        }
                        
                        /* 从上行来的leave报文，丢弃 */
                        if((ZON_IGMP_FROM_UP<<24) == ifp->igmpi_from){
                            printf("Received a upstream port IGMP data, aborting!");
                            return;
                        }
                        zon_igmp_snooping_interface_membership_leave_v2(igmprt, 
                                (igmp_interface_t *)ifpi, src
                                  , (igmpr_t*) ptype, sizeof(report), ifp->igmpi_from, n);
                        LOG((LOG_DEBUG, "Receive IGMP(V2) leave type: 0x%x\n", *ptype));
                        break;
                    default:
                        LOG((LOG_DEBUG, "Receive unkown IGMP type: 0x%x\n", *ptype));
                        break;
        }

zon_snooping_err:
                    
            }
        }
    }
}
#endif

