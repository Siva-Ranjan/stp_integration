/*
 * FileName:         -sw_service_port.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           
 * 
 */

#include <log.h>

#include <app_types.h>
#include <ipc_global.h>
#include <port_parse.h>
#include <app_global.h>

#include <bcm/types.h>
#include <soc/types.h>

#include <bcm/switch.h>
#include <bcm/mcast.h>
#include <bcm/l2.h>
#include <bcm/field.h>
#include <bcm/error.h>

#include <appl/diag/dport.h>
#include <appl/diag/shell.h>

#include <mqueue.h>
#include <igmp_conf.h>

#include <switch.h>
#include <switch_err.h>
#include <sw_service_port.h>
#include <err.h>
#define GPON_OMCI_BROADCAST_GEMPORT    4093
static int ds_bcast_enable[SYS_PON_PORT_MAX];
/* list head init */ 
Node *head_init(Node *head)
{
	Node *tmp = NULL;
	tmp = head;
	
	tmp->next = NULL;

	return tmp;
}


/*Create
*function	：create list.	
*input		：node data.		
*return		：point head.
*/
Node *list_serpcreate()
{
	PNode PHead = (PNode)malloc(sizeof(Node));    
	//创建分配一个头节点内存空间
	//头节点相当于链表的哨兵，不存放数据，指向首节点（第一个节点）
    if (PHead == NULL)
    {
        printf("malloc failed.\n");
        exit(-1);
    }
	
	return PHead;
}

/*遍历一个链表，打印链表中每个元素所包含的数�?
* head : 表示要遍历的链表的头部的指针 
*/ 

void list_print_all(struct ListNode *head)
{
	struct ListNode *tmp = NULL;
	tmp = head;
	printf("list information :\n");  
	while(tmp){
		printf("%-10s %s %d  \n","id", ":", tmp->id);
		printf("%-10s %s %d  \n","gem id", ":", tmp->gem_idx);
		printf("%-10s %s 0x%x  \n","port", ":", tmp->port);
		printf("%-10s %s 0/%d  \n","pon port", ":", tmp->pon);
		printf("%-10s %s %d  \n","ge port", ":", tmp->ge);
		printf("%-10s %s %d  \n","vlan", ":", tmp->uni_vid);
		printf("%-10s %s %d  \n","user vlan", ":", tmp->nni_vid);
		tmp = tmp->next;
	}
}


/* 将指定元素插入到链表尾部 
*head    : 表示要插入元素的链表的头部的地址 
*list    : 表示要插入到链表中的元素 
*/  

Node *  list_add(struct ListNode *head, struct ListNode *list)
{

	struct ListNode *tmp;

	if(head == NULL){
		head = list;
		head->next = NULL;
	}else{
		tmp = head;  
		while(tmp){
			if(NULL == tmp->next){
				tmp->next = list;
				list->next = NULL;
			}	
			tmp = tmp->next;			
		}
	}
	
	return head;		
}



/** 将指定元素从链表尾部删除 
*head    : 表示要删除元素的链表的头部的地址 
*id      : 表示要删除元素的标识 
*返回�? : 0-成功�?1-失败 
*/  
static int list_del(struct ListNode *head, int id)  
{ 
	
	struct ListNode *tmp , *p = NULL;
	tmp = head;
	
	/* 链表为空 */  
	if(tmp == NULL){		
		printf("Error: list id null\n");
		return -1;
	}
	
	/* 判断匹配的元素是否为链表头部的元�?*/ 
	if(id == tmp->id){ /* 是链表头�?*/ 
		head = tmp->next;
		return 0;
	}else{ /* 不是链表头部 */  
		while(tmp->next){
			p = tmp;
			tmp = tmp->next;
			if(id == tmp->id){
				p->next = tmp->next;
				return 0;
			}		 	
		}
		printf("Error: list id(%d) is not exist\n", id);
		return -1; 
	}

	printf("Error: list is not exist\n");
	return -1; 
	
}

/** 将指定id的元素所定义的内容进行修�?
  * head    : 表示要改变元素的链表的头部的地址 
  * id      : 表示要改变元素的标识 
  * content : 表示要改变的内容 
  * 返回�?	: 0-成功�?1-失败 
  */  

static int list_change(struct ListNode *head, int id, char *content)  
{
	struct ListNode *tmp = NULL;
	tmp = head;/* 将链表的头部赋值给临时链表变量 */ 
	/* 链表为空 */  
	if(tmp == NULL){		
		printf("Error: list is null\n");
		return -1;
	}

	/* 根据id对链表进行轮�?并进行修�?*/
	while(tmp)
	{		
		if(id == tmp->id){
			return 0;
		}

		tmp = tmp->next;
	}

	printf("Error: list id(%s) is not exist\n", id);
	return -1;	

}

/** 将指定id的元素所定义的内容进行查�?
  * head    : 表示要查询元素的链表的头部的地址 
  * id      : 表示要查询元素的标识 
  * 返回�?  	: 0-成功�?1-失败 
  */  

static int list_query(struct ListNode *head, int id)  
{  
	struct ListNode *tmp = NULL;
	tmp = head;/* 将链表的头部赋值给临时链表变量 */ 
	
	/* 链表为空 */  
	if(tmp == NULL){		
		printf("Error: list is null\n");
		return -1;
	}

	/* 根据id对链表进行轮�?*/
	while(tmp){

		if(id == tmp->id)  
        {  
            return tmp->id;  
        } 
		tmp = tmp->next; 
	}
	/* 没有找到元素 */  
	printf("nothig find\n"); 

	return -1;
}

//cint_reset();
extern switch_mng g_switch_data;
extern sw_service_bcast_tbl_t g_vport_bcast[SYS_PON_PORT_MAX];

#define LLVID_TPID 0x9200
#define OUTER_VID_TPID 0x8100
#define INNER_VID_TPID 0x88a8


/* 为了保证每一个链表元素的id不同，特意把id定义成一个全局静态变�?*/  
extern sw_service_port_tbl_t g_Vport[V_PORT_MAX];
extern igmp_groupaddr_vlan_config_info *g_igmp_groupaddr_vlan_config[MAX_IGMP_GROUPADDR];
//cint_reset();

#define MEASUREMENT_PRODUCTION_GEM_MAX 400
#define MEASUREMENT_PRODUCTION_GEM_MIN 256
//#define MPRODUCT_BY_PON_VP_IDX_MAX 145
//sw_mp_vp_tbl_t g_mproduct_vp_max[SYS_PON_PORT_MAX];

int cint_lltag_conf_set(int unit, int lltagTpid, int noLltagDrop2cpu, int lltagDrop2cpu)
{
    int rv = 0;
    
    rv += bcm_switch_control_set(unit, bcmSwitchSubportPktTagEthertype, lltagTpid);
    rv += bcm_switch_control_set(unit, bcmSwitchSubportPktTagToCpu, noLltagDrop2cpu);
    rv += bcm_switch_control_set(unit, bcmSwitchNonSubportPktTagToCpu, lltagDrop2cpu);    

    printf("rv = %d cint_lltag_conf_set\r\n", rv);

    return rv;
}
int cint_lltag_conf_reset(int unit)
{
    int rv = 0;
    
    rv += bcm_switch_control_set(unit, bcmSwitchSubportPktTagEthertype, 0);
    rv += bcm_switch_control_set(unit, bcmSwitchSubportPktTagToCpu, 0);
    rv += bcm_switch_control_set(unit, bcmSwitchNonSubportPktTagToCpu, 0);    

    printf("rv = %d cint_lltag_conf_reset\r\n", rv);

    return rv;
}
int cint_port_tpid_set(int unit, bcm_port_t port, unsigned short oTpid, unsigned short iTpid) 
{
    int rv = 0;

    rv  +=  bcm_port_tpid_set(unit, port, oTpid);
    rv  +=  bcm_port_inner_tpid_set(unit, port, iTpid);

    printf("rv = %d cint_port_lltag_init\r\n", rv);

    return rv;
}
int cint_port_tpid_vt_show(int unit, bcm_port_t port) 
{
    int rv = 0; 
    short oTpid;
    short iTpid;
    int firstKey;
    int secondKey;
    bcm_gport_t guni;
    bcm_pbmp_t             pbm, ubm;
	
    BCM_GPORT_LOCAL_SET(guni, port);
	
    rv += bcm_port_tpid_get(unit, guni, &oTpid);
    rv += bcm_port_inner_tpid_get(unit, guni, &iTpid);
    rv += bcm_vlan_control_port_get(unit, guni, bcmVlanPortTranslateKeyFirst, &firstKey);
    rv += bcm_vlan_control_port_get(unit, guni, bcmVlanPortTranslateKeySecond, &secondKey);

    printf("rv = %d port %d oTpid:0x%04x iTpid:0x%04x\r\n", rv, port, 0xffff&oTpid, 0xffff&iTpid);
    printf("1st key:%d, 2nd key:%d\r\n", firstKey, secondKey);

    return rv;
}
int cint_port_vt_key_set(int unit, int port, bcm_vlan_translate_key_t firstKey, bcm_vlan_translate_key_t secondKey)
{
    int rv = 0;
    
    rv  +=  bcm_vlan_control_port_set(unit, port, bcmVlanPortTranslateKeyFirst, firstKey);   
    rv  +=  bcm_vlan_control_port_set(unit, port, bcmVlanPortTranslateKeySecond, secondKey);   

    printf("rv = %d cint_port_vt_key_set\r\n", rv);

    return rv;
}
int cint_lltag_con_show(int unit)
{
    int rv = 0;
    int lltagTpid;
    int noLltagDrop2cpu;
    int lltagDrop2cpu;
    
    rv  +=  bcm_switch_control_get(unit, bcmSwitchSubportPktTagEthertype, &lltagTpid);
    rv  +=  bcm_switch_control_get(unit, bcmSwitchSubportPktTagToCpu, &lltagDrop2cpu);
    rv  +=  bcm_switch_control_get(unit, bcmSwitchNonSubportPktTagToCpu, &noLltagDrop2cpu);    

    printf("rv %d \r\n", rv);
    printf("lltagTpid             0x%04x \r\n", lltagTpid);
    printf("lltagDrop2cpu        %d \r\n", lltagDrop2cpu);
    printf("noLltagDrop2cpu    %d \r\n", noLltagDrop2cpu);
    
    return rv;
}


int cint_vlan_port_base_llvid(int unit)
{
    int rv = 0;
    int uni = 1;
    int nni = 27;

		int lTpid = 0x9200;
    int oTpid = 0x8100;
    int iTpid = 0x88a8;
    int iMatchTunnel = 256;
    int iSvlan = 100;   
    int eSvlan = 100; 
	
    bcm_gport_t guni;
    bcm_gport_t gnni;

    bcm_vlan_port_t vlan_port;
    bcm_vlan_action_set_t action;

	bcm_pbmp_t             tag_pbm, untag_ubm;
	
    BCM_GPORT_LOCAL_SET(guni, uni);
    BCM_GPORT_LOCAL_SET(gnni, nni);
	/*guni 4000001 gnni 400001b*/	
    printf("guni %x gnni %x\r\n", guni, gnni);    

	BCM_PBMP_CLEAR(tag_pbm);
	BCM_PBMP_CLEAR(untag_ubm);
	BCM_PBMP_PORT_SET(tag_pbm, nni);
	BCM_PBMP_PORT_ADD(tag_pbm, uni);
	
    rv = bcm_vlan_port_add(unit, iSvlan, tag_pbm, untag_ubm);
	printf("rv = %d bcm_vlan_port_add \n", rv); 
			
    rv += cint_lltag_conf_set(unit, lTpid, 1, 1);
    rv += cint_port_tpid_set(unit, guni,  oTpid, iTpid);
    rv += cint_port_tpid_set(unit, gnni,  oTpid, iTpid);
    rv += cint_port_vt_key_set(unit, guni, bcmVlanTranslateKeyPortPonTunnel, bcmVlanTranslateKeyPortPonTunnelOuter);
	rv += bcm_vlan_control_port_set(unit,guni, bcmVlanTranslateIngressEnable, 1);
	printf("rv = %d bcm_vlan_port_add \n", rv); 

	bcm_vlan_port_t_init(&vlan_port);
    
	vlan_port.criteria = BCM_VLAN_PORT_MATCH_PORT_PON_TUNNEL;	
    vlan_port.match_tunnel_value = iMatchTunnel;
	
    vlan_port.port = guni;
	vlan_port.vlan_port_id = 0;

    rv = bcm_switch_control_port_set(unit, guni, bcmSwitchL3EgressMode, 1);
    rv = bcm_vlan_port_create(unit, &vlan_port);
    printf("rv = %d bcm_vlan_port_create\r\n", rv);

    bcm_vlan_action_set_t_init(&action);

	//up packet from PON to GE outer vid=1
	action.new_outer_vlan = 1;// PON/GE port pvid

    action.dt_outer = bcmVlanActionNone;   
    action.dt_inner = bcmVlanActionNone;
    
    action.ot_outer = bcmVlanActionNone;
    action.ot_inner = bcmVlanActionNone;

    action.it_outer = bcmVlanActionNone;
    action.it_inner = bcmVlanActionNone;

    action.ut_outer = bcmVlanActionAdd;
    action.ut_inner = bcmVlanActionNone;

    #if 0
		printf("eSvlan:%d iSvlan:%d\r\n", eSvlan, iSvlan);
		rv = bcm_vlan_translate_action_delete(unit, vlan_port.vlan_port_id, bcmVlanTranslateKeyPortPonTunnel, 0, 0);
    printf("rv = %d bcm_vlan_translate_action_delete\r\n", rv);
    #endif
    
    rv = bcm_vlan_translate_action_add(unit, vlan_port.vlan_port_id, bcmVlanTranslateKeyPortPonTunnel, 0, 0, &action);
    printf("rv = %d bcm_vlan_translate_action_add\r\n", rv);

    return rv;
    
}


/*
  * In this case, we will create a VLAN port by qualifying source physical port(5)+llvid(2000):
  * Then injecting four streams to port#5, the MAC of each stream should be learnt in L2 as
  *    SVP+SMAC:
  * Stream1: LLVID#2000
  * Stream2: LLVID#2000, OVID#100
  * Stream3: LLVID#2000, IVID#40
  * Stream4: LLVID#2000, OVID#100,IVID#40
  *
  * Expected behavior:
  *     All four SMAC shoud be learnt in L2 as SVP+SMAC+SVLAN#1000
  */

//cint_vlan_port_base_llvid(0);

int sw_cmd_service_port_test()
{
	int rv = 0;
	PRINT_LOG(PRINT_VAL, "service port test...");

	rv = cint_vlan_port_base_llvid(0);
	rv = cint_lltag_con_show(0);
	return rv;
}

int sw_service_port_measurement_production_single_del(
			bcm_port_t pon_id, int gemport_id)
{
    int rv = RT_OK; 
    int unit = 0;
    int iMatchTunnel = 0;/*gemport vid*/
    int i = 0;
    bcm_gport_t guni;
    bcm_vlan_port_t vlan_port;
    bcm_vlan_control_vlan_t vlan_control;
    	
    bcm_pbmp_t pbm;
    pbm.pbits[0] = 0xfe0001fe;/*low bit*/
    pbm.pbits[1] = 0x1ff;/*high bit*/
    //PRINT_LOG(PRINT_VAL, "pbm:0x%x 0x%x%x", pbm.pbits, pbm.pbits[1], pbm.pbits[0]);

    /*Create Vlan port*/
    bcm_vlan_port_t_init(&vlan_port);
    	
    BCM_GPORT_LOCAL_SET(guni, pon_id);
    iMatchTunnel = gemport_id;

    /*find the pon and gem to delete*/
    for(i = 0; i < V_PORT_MAX; i++)
    {
    	if(g_Vport[i].id < 0)
    		continue;
    		
    	if(pon_id != g_Vport[i].pon_id)
    		continue;

    	if(g_Vport[i].gemport_id != iMatchTunnel)
    		continue;

    	vlan_port.criteria						= BCM_VLAN_PORT_MATCH_PORT_PON_TUNNEL;
    	vlan_port.flags 							= BCM_VLAN_PORT_WITH_ID;
    	vlan_port.match_tunnel_value	= iMatchTunnel;
    	vlan_port.port								= guni; 	
    	vlan_port.vlan_port_id				= g_Vport[i].gport;

        #if 0
    	rv = bcm_vlan_translate_action_delete(unit, vlan_port.vlan_port_id, bcmVlanTranslateKeyPortPonTunnel, PVID_DEFAULT, 0);
    	if(rv)
    		print_warn("Delete vlan translate action failed. (%d)", rv);
        #endif
        
        rv = bcm_vlan_port_destroy(unit, vlan_port.vlan_port_id); 
        if(rv){
            print_warn("==> vlan_port_destroy fail, vlan_port_id = 0x%x, %s!", vlan_port.vlan_port_id, bcm_errmsg(rv));
        }

    	memset(&g_Vport[i], 0x00, sizeof(sw_service_port_tbl_t));
    	g_Vport[i].id					= -1;
    	g_Vport[i].flag 			= -1;
    	g_Vport[i].gport 			= -1;
    	g_Vport[i].gemport_id = -1;
    	g_Vport[i].pon_id 		= -1;
        
    }

    return rv;
}

int sw_service_port_measurement_production_del(bcm_port_t pon_id)
{
	int rv = RT_OK;
	int gemport_id = 0;
	int gemport_min = MEASUREMENT_PRODUCTION_GEM_MIN;
	int gemport_max = MEASUREMENT_PRODUCTION_GEM_MAX+1;
	int port_min = SYS_PON_PORT_MIN;
	int port_max = SYS_PON_PORT_MAX+1;
	int portid = 0;
	if(pon_id == 0){
		Foreach(pon_id, port_min, port_max)		
		//for(portid=1;portid<=16;portid++)
		{
			Foreach(gemport_id, gemport_min, gemport_max)
			{		
				rv = sw_service_port_measurement_production_single_del(pon_id, gemport_id);
				if(rv)
					print_debug("measurement production del failed.(%d)", rv);
			}

		}
				
	}else if(pon_id >= 1 && pon_id <=16){
		Foreach(gemport_id, gemport_min, gemport_max)
		{		
			rv = sw_service_port_measurement_production_single_del(pon_id, gemport_id);
			if(rv)
				print_debug("measurement production del failed.(%d)", rv);
		}
	}else
		print_debug("pon(%d) is not exist.", pon_id);

	return rv;
}


/*
* Function:
*   sw_service_port_transparent
* Purpose:
*   handle packet from PON to GE port.
* 	transparent for gemvid from 256 to 383
* Parameters:
*	unit							- StrataSwitch unit #.		
* service_port_idx	- service port index.
* pon_id						- GPON port index.
*	gemport_id				- llvid, gemport index to vid.
*	vlan							- user-vlan, for pon and onu.
* Returns:
*    0 success.
*/
int sw_service_port_measurement_production_transparent(
		bcm_port_t pon_id, int gemport_id)
{
    int rv = 0;
    int unit = 0;
    int uni = 0;
    int sp_idx = 0;
    int iMatchTunnel = 0;
    bcm_vlan_port_t vlan_port;
    bcm_vlan_action_set_t action;

    bcm_gport_t guni = 0, gnni = 0;
    uni = ponif_panel_to_sw(pon_id);//PON

    /*gemportvid 256 to 400*/
    /*gemport id ==> vlan id = iMatchTunnel*/
    iMatchTunnel = gemport_id;

    BCM_GPORT_LOCAL_SET(guni, uni);
    	
    /*Create Vlan port(service port)*/
    bcm_vlan_port_t_init(&vlan_port);

    sp_idx = sw_service_port_index_incre();

    vlan_port.criteria 						= BCM_VLAN_PORT_MATCH_PORT_PON_TUNNEL;
    vlan_port.flags 							= BCM_VLAN_PORT_WITH_ID;
    vlan_port.match_tunnel_value 	= iMatchTunnel ;
    vlan_port.port 								= guni;	
    vlan_port.vlan_port_id 				= 0x44000001 + sp_idx;/*service port index*/

    rv = bcm_vlan_port_destroy(unit, vlan_port.vlan_port_id);

    rv = bcm_vlan_port_create(unit, &vlan_port);    
    if(rv){
        print_warn("==> vlan_port_create fail, vlan_port_id = 0x%x, %s!", vlan_port.vlan_port_id, bcm_errmsg(rv));
    }

    bcm_vlan_action_set_t_init(&action);

    action.new_outer_vlan = PVID_DEFAULT;
    
    action.dt_outer = bcmVlanActionNone;
    action.dt_inner = bcmVlanActionNone;

    action.ot_outer = bcmVlanActionNone;
    action.ot_inner = bcmVlanActionNone;

    action.it_outer = bcmVlanActionNone;
    action.it_inner = bcmVlanActionNone;

    action.ut_outer = bcmVlanActionAdd;
    action.ut_inner = bcmVlanActionNone;

#if 0
    rv = bcm_vlan_translate_action_delete(unit, vlan_port.vlan_port_id, bcmVlanTranslateKeyPortPonTunnel, 0, 0);
    //if(rv)
    	//print_debug("rv=%d vlan translate action delete failed.", rv);
#endif

    rv = bcm_vlan_translate_action_add(unit, vlan_port.vlan_port_id, bcmVlanTranslateKeyPortPonTunnel, 0, 0, &action);	
    if(rv){
        print_warn("==> translate_action_add fail, vlan_port_id = 0x%x, %s!", vlan_port.vlan_port_id, bcm_errmsg(rv));
    }

    /*Do not check VLAN for downstream*/
    unsigned int flag = 0;
    rv = bcm_port_vlan_member_get(unit, uni, &flag);
    if(rv)	
    	print_warn("Get VLAN member failed.(%d)", rv);

    if(flag != 0){
    	rv = bcm_port_vlan_member_set(unit, uni, 0);		
    	if(rv)	
    		print_warn("Set VLAN member failed.(%d)", rv);
    }

    g_Vport[sp_idx].id					= sp_idx;
    g_Vport[sp_idx].gemport_id	= gemport_id;
    g_Vport[sp_idx].pon_id			= pon_id;
    g_Vport[sp_idx].gport				= vlan_port.vlan_port_id;
    g_Vport[sp_idx].flag				= SW_VP_TRANSPARENT_ALL;

    return rv;
}

/*
* Function:
*   sw_service_port_Measurement_production
* Purpose:
*   handle packet from PON to GE port.
* 	transparent for gemvid from 256 to 383
* Parameters:
*	unit							- StrataSwitch unit #.		
* service_port_idx	- service port index.
* pon_id						- GPON port index.
*	gemport_id				- llvid, gemport index to vid.
*	vlan							- user-vlan, for pon and onu.
* Returns:
*    0 success.
*/


int sw_service_port_measurement_production(bcm_port_t pon_id)
{
	int rv = RT_OK;
	int gemport_id = 0;
	int gemport_min = MEASUREMENT_PRODUCTION_GEM_MIN;
	int gemport_max = MEASUREMENT_PRODUCTION_GEM_MAX+1;
	int port_min = SYS_PON_PORT_MIN;
	int port_max = SYS_PON_PORT_MAX+1;
	int portid = 0;
	if(pon_id == 0){
		Foreach(pon_id, port_min, port_max)
		//for(portid = 1;portid <= 16;portid++)
		{
			Foreach(gemport_id, gemport_min, gemport_max)
			{		
				rv = sw_service_port_measurement_production_transparent(pon_id, gemport_id);
				if(rv)
					print_debug("measurement production failed.(%d)", rv);

			}
			
		}
				
	}else if(pon_id >= port_min && pon_id < port_max){
		Foreach(gemport_id, gemport_min, gemport_max)
		{		
			rv = sw_service_port_measurement_production_transparent(pon_id, gemport_id);
			if(rv)
				print_debug("measurement production failed.(%d)", rv);
		}

	}else
		print_debug("pon[%d] is not exist.", pon_id);

	return rv;
}
		



/*check IGMP(Multicast) Address*/
int sw_service_port_check_mac_igmp(bcm_mcast_addr_t *mcaddr, bcm_vlan_t vlanid)
{
	int i = RT_OK;
	ulong igmp_addr = 0;	
	int mac_addr = 0;
	
	for(i = 0;i < MAX_IGMP_VLANID;i++){
		mcaddr->cos_dst = 0;
		mcaddr->l2mc_index = -1;
		if(g_igmp_groupaddr_vlan_config[i] == NULL)
			continue;
						
		if(g_igmp_groupaddr_vlan_config[i]->igmp_groupadd_start_ip == 0)
			continue;

		igmp_addr = g_igmp_groupaddr_vlan_config[i]->igmp_groupadd_start_ip;		
		PRINT_LOG(PRINT_VAL, "i=%d igmp_groupadd_vlan_id=%d", i, g_igmp_groupaddr_vlan_config[i]->igmp_groupadd_vlan_id);
		if(igmp_addr >> 16 & 0xff){
			mac_addr = igmp_addr >> 16 & 0xff;
			PRINT_LOG(PRINT_VAL, "i=%d mac_addr=0x%x", i, mac_addr);			
			if(mac_addr >= 0 && mac_addr <= 255){
				mcaddr->mac[3] = mac_addr;
			}else 
				continue;
		}
		
		if(igmp_addr >> 8 & 0xff){
			mac_addr = igmp_addr >> 8 & 0xff;
			PRINT_LOG(PRINT_VAL, "i=%d mac_addr=0x%x", i, mac_addr);			
			if(mac_addr >= 0 && mac_addr <= 255){
				mcaddr->mac[4] = mac_addr;
			}else 
				continue;
		}
		
		if(igmp_addr >> 0 & 0xff){
			mac_addr = igmp_addr >> 0 & 0xff;
			PRINT_LOG(PRINT_VAL, "i=%d mac_addr=0x%x", i, mac_addr);			
			if(mac_addr > 0 && mac_addr < 255){
				mcaddr->mac[5] = mac_addr;
			}else 
				continue;
		}

		/*check VLAN for multicast vlan*/		
		if(g_igmp_groupaddr_vlan_config[i]->igmp_groupadd_vlan_id > 0
			&& g_igmp_groupaddr_vlan_config[i]->igmp_groupadd_vlan_id < 4095)
			if(vlanid == g_igmp_groupaddr_vlan_config[i]->igmp_groupadd_vlan_id){
				mcaddr->vid = vlanid;
				PRINT_LOG(PRINT_VAL, "i=%d igmp_groupadd_vlan_id=%d", i, g_igmp_groupaddr_vlan_config[i]->igmp_groupadd_vlan_id);
				return TRUE;
			}
		else
			continue;

		PRINT_LOG(PRINT_VAL, "mcaddr=0x%02x:%02x:%02x:%02x:%02x:%02x",mcaddr->mac[0],mcaddr->mac[1],mcaddr->mac[2],mcaddr->mac[3],mcaddr->mac[4],mcaddr->mac[5]);

	}


	return FALSE;

}

/*Increment automatically*/
int sw_service_port_index_incre()
{
	int vp_index = -1;
	int i = 0;

	for(i = V_PORT_MIN;i < V_PORT_MAX;i++){
		if(g_Vport[i].id == -1){
			vp_index = i;
			break;
		}
	}
	
	return vp_index;
}

int sw_service_port_check_exist(int vp_mode, int index, sw_service_port_vlan_func_t *p_service_port_vlan_func)
{
    int32	sp_idx;
    int32 pon_id;
    int32	gem_idx;
    int32	gem_id;
    int32 onu_id;
    int32 vlan;
    int32 cvlan;
    int32 svlan;
    int gport;
    uint8 flag;
    int i = 0;
    
    sp_idx 	= index;
    pon_id 	= p_service_port_vlan_func->pon_id;
    onu_id 	= p_service_port_vlan_func->onu_id;
    gem_idx = p_service_port_vlan_func->gem_idx;
    gem_id 	= p_service_port_vlan_func->gemport_id;
    vlan 		= p_service_port_vlan_func->vlan;
    cvlan 	= p_service_port_vlan_func->cvlan;
    svlan 	= p_service_port_vlan_func->svlan;

    switch(vp_mode)
    {
        case SW_VP_TRANSPARENT_ALL:
            for(i = V_PORT_MIN;i < V_PORT_MAX;i++)
            {
                if(-1 == g_Vport[i].id)
                    continue;
                if(sp_idx == g_Vport[i].id)
                    return SW_VP_EXIST;
                //same
                if((pon_id == g_Vport[i].pon_id) 
                        && (onu_id == g_Vport[i].onu_id)
                        && (gem_idx == g_Vport[i].gem_idx)
                        && (SW_VP_TRANSPARENT_ALL == g_Vport[i].flag))
                    return SW_VP_CONF_USED;
                //conflicted vp mode
                if((pon_id == g_Vport[i].pon_id) 
                        && (onu_id == g_Vport[i].onu_id)
                        && (gem_idx == g_Vport[i].gem_idx))
                    return SW_VP_CONF_USED_TRANSLATE;
            }
            
            break;
        case SW_VP_TRANSLATE_UNTAG_TO_SVLAN:
            for(i = V_PORT_MIN;i < V_PORT_MAX;i++)
            {
                if(-1 == g_Vport[i].id)
                    continue;
                if(sp_idx == g_Vport[i].id)
                    return SW_VP_EXIST;
                //conflicted vp mode
                if((pon_id == g_Vport[i].pon_id) 
                        && (onu_id == g_Vport[i].onu_id)
                        && (gem_idx == g_Vport[i].gem_idx)
                        && (SW_VP_TRANSPARENT_ALL == g_Vport[i].flag))
                    return SW_VP_CONF_USED_TRANSPARENT;
                //same
                if((pon_id == g_Vport[i].pon_id) 
                        && (onu_id == g_Vport[i].onu_id)
                        && (gem_idx == g_Vport[i].gem_idx)
                        && (SW_VP_TRANSLATE_UNTAG_TO_SVLAN == g_Vport[i].flag))
                    return SW_VP_CONF_USED;

            }

            break;
        case SW_VP_TRANSLATE_VLAN_TO_SVLAN:
            for(i = V_PORT_MIN;i < V_PORT_MAX;i++)
            {
                if(-1 == g_Vport[i].id)
                    continue;
                if(sp_idx == g_Vport[i].id)
                    return SW_VP_EXIST;
                //conflicted vp mode
                if((pon_id == g_Vport[i].pon_id) 
                        && (onu_id == g_Vport[i].onu_id)
                        && (gem_idx == g_Vport[i].gem_idx)
                        && (SW_VP_TRANSPARENT_ALL == g_Vport[i].flag))
                    return SW_VP_CONF_USED_TRANSPARENT;
                //same
                if((pon_id == g_Vport[i].pon_id) 
                        && (onu_id == g_Vport[i].onu_id)
                        && (gem_idx == g_Vport[i].gem_idx)
                        && (SW_VP_TRANSLATE_VLAN_TO_SVLAN == g_Vport[i].flag)
                        && (vlan == g_Vport[i].vlan)
                        && (svlan == g_Vport[i].svlan))
                    return SW_VP_CONF_USED;
                //conflicted user-vlan
                if((pon_id == g_Vport[i].pon_id)
                        && (onu_id == g_Vport[i].onu_id)
                        && (gem_idx == g_Vport[i].gem_idx)
                        && (vlan == g_Vport[i].vlan))
                    return SW_VP_USER_VLAN_USED;
                
            }
            
            break;
        case SW_VP_TRANSLATE_VLAN_TO_CVLAN_SVLAN:
            for(i = V_PORT_MIN;i < V_PORT_MAX;i++)
            {
                if(-1 == g_Vport[i].id)
                    continue;
                if(sp_idx == g_Vport[i].id)
                    return SW_VP_EXIST;
                //conflicted vp mode
                if((pon_id == g_Vport[i].pon_id) 
                        && (onu_id == g_Vport[i].onu_id)
                        && (gem_idx == g_Vport[i].gem_idx)
                        && (SW_VP_TRANSPARENT_ALL == g_Vport[i].flag))
                    return SW_VP_CONF_USED_TRANSPARENT;
                //same
                if((pon_id == g_Vport[i].pon_id) 
                        && (onu_id == g_Vport[i].onu_id)
                        && (gem_idx == g_Vport[i].gem_idx)
                        && (SW_VP_TRANSLATE_VLAN_TO_CVLAN_SVLAN == g_Vport[i].flag)
                        && (vlan == g_Vport[i].vlan)
                        && (cvlan == g_Vport[i].cvlan)
                        && (svlan == g_Vport[i].svlan))
                    return SW_VP_CONF_USED;
                //conflicted user-vlan
                if((pon_id == g_Vport[i].pon_id)
                        && (onu_id == g_Vport[i].onu_id)
                        && (gem_idx == g_Vport[i].gem_idx)
                        && (vlan == g_Vport[i].vlan))
                    return SW_VP_USER_VLAN_USED;
                
            }
            
            break;
        default:
            break;
    }

    return RT_OK;
}

int sw_service_port_vlan_control_init(bcm_vlan_control_vlan_t *vlan_control, bcm_vlan_t vlan)
{
	bcm_vlan_control_vlan_t_init(vlan_control);
	vlan_control->ingress_if	= vlan;
	vlan_control->outer_tpid	= 0x8100;
	vlan_control->flags 			= 0x10d00800;
	vlan_control->ip6_mcast_flood_mode 	= BCM_VLAN_MCAST_FLOOD_UNKNOWN;
	vlan_control->ip4_mcast_flood_mode 	= BCM_VLAN_MCAST_FLOOD_UNKNOWN;
	vlan_control->l2_mcast_flood_mode		= BCM_VLAN_MCAST_FLOOD_UNKNOWN;
	vlan_control->protocol_pkt.mmrp_action 	= BCM_VLAN_PROTO_PKT_FORWARD_ENABLE;
	vlan_control->protocol_pkt.srp_action		= BCM_VLAN_PROTO_PKT_FORWARD_ENABLE;
	vlan_control->protocol_pkt.igmp_unknown_msg_action	= BCM_VLAN_PROTO_PKT_FORWARD_ENABLE;
	vlan_control->protocol_pkt.mld_report_done_action 	= BCM_VLAN_PROTO_PKT_FORWARD_ENABLE;
	vlan_control->protocol_pkt.mld_query_action 	= BCM_VLAN_PROTO_PKT_FORWARD_ENABLE;
	vlan_control->protocol_pkt.ip4_rsvd_mc_action = BCM_VLAN_PROTO_PKT_FORWARD_ENABLE;
	vlan_control->protocol_pkt.ip6_rsvd_mc_action = BCM_VLAN_PROTO_PKT_FORWARD_ENABLE;
	vlan_control->protocol_pkt.ip4_mc_router_adv_action = BCM_VLAN_PROTO_PKT_FORWARD_ENABLE;
	vlan_control->protocol_pkt.ip6_mc_router_adv_action = BCM_VLAN_PROTO_PKT_FORWARD_ENABLE;

	/*
	**copy protocol packet to cpu for igmp
	**the default is BCM_VLAN_PROTO_PKT_TOCPU_ENABLE
	*/
	vlan_control->protocol_pkt.igmp_report_leave_action = BCM_VLAN_PROTO_PKT_TOCPU_ENABLE;
	vlan_control->protocol_pkt.igmp_query_action = BCM_VLAN_PROTO_PKT_TOCPU_ENABLE;

}

int no_vlan_check_ds_for_pon(bcm_port_t uni)
{
	int unit = 0;
	int flag = 0;
	int rv = 0;
	rv = bcm_port_vlan_member_get(unit, uni, &flag);
	if(rv)
		print_warn("Get VLAN member failed.(%d)", rv);
		
	if(flag != 0){
		flag = 0;
		rv = bcm_port_vlan_member_set(unit, uni, flag);
		if(rv)
			print_warn("Set VLAN member failed.(%d)", rv);
	}
	
	return rv;
}

/*Vport transparent mode*/
int sw_service_port_transparent_all(sw_service_port_vlan_func_t *p_service_port_vlan_func)
{
	int rv = 0;
    int ret = 0;
	int unit = 0;
	int uni = 0;
	bcm_vlan_t port_pvid;
	int iMatchTunnel = 0;
	bcm_vlan_port_t vlan_port;
	bcm_vlan_action_set_t action;
	sw_service_port_tbl_t serp_conf;
	uint32 sp_idx = 0;
	uint32 gem_id = 0, gem_idx = 0;
	uint32 pon_id = 0, onu_id = 0;
	uint32 user_vlan = 0, svlan = 0;
	bcm_gport_t guni, gnni;
    int queue_index = 0;
    int eh_queue = 0;
    UINT32 kbits_sec_min, kbits_sec_max;

	memset(&serp_conf, 0x00, sizeof(sw_service_port_tbl_t));

	/*Increment automatically*/
	sp_idx	= p_service_port_vlan_func->serv_port_idx;
	if(sp_idx == -1)
		sp_idx = sw_service_port_index_incre();

	rv = sw_service_port_check_exist(SW_VP_TRANSPARENT_ALL, sp_idx, p_service_port_vlan_func);
	if(rv)
		return rv;
	
	gem_idx		= p_service_port_vlan_func->gem_idx;
	gem_id		= p_service_port_vlan_func->gemport_id;
	pon_id		= p_service_port_vlan_func->pon_id;
	onu_id		= p_service_port_vlan_func->onu_id;

	/*PON*/
	uni = ponif_panel_to_sw(pon_id);
	/*gemport id ==> vlan id = iMatchTunnel*/
	iMatchTunnel = gem_id;
	BCM_GPORT_LOCAL_SET(guni, uni);

	/*Create Vlan port(service port)*/
	bcm_vlan_port_t_init(&vlan_port);

	vlan_port.criteria = BCM_VLAN_PORT_MATCH_PORT_PON_TUNNEL;
	vlan_port.flags = BCM_VLAN_PORT_WITH_ID;
	vlan_port.match_tunnel_value = iMatchTunnel ;

    queue_index = 0;
    if(1 == p_service_port_vlan_func->ds_traffic){
        queue_index = ts_sw_eh_queue_allocate(pon_id-1);
        if(queue_index <= 0){
            print_warn("==>[Error] queue_index = %d!", queue_index);
            return ERR_NO_RESOURCE;
        }
        eh_queue = ts_sw_eh_queue_get_by_index(pon_id-1, queue_index);
        vlan_port.port = eh_queue;
        //printf("==> eh_queue = 0x%x\r\n", eh_queue);
    }
    else{
        vlan_port.port = guni;
    }

    vlan_port.vlan_port_id = 0x44000001 + sp_idx;

    rv = bcm_vlan_port_create(unit, &vlan_port);    
    if(rv){
        print_warn("==> bcm_vlan_port_create fail, %s!", bcm_errmsg(rv));
        ret = SW_VP_ERR;
        goto FREE_EH_QUEUE;
    }

	bcm_vlan_action_set_t_init(&action);
	
	action.new_outer_vlan = PVID_DEFAULT;
		
	action.dt_outer = bcmVlanActionNone;
	action.dt_inner = bcmVlanActionNone;

	action.ot_outer = bcmVlanActionNone;
	action.ot_inner = bcmVlanActionNone;

	action.it_outer = bcmVlanActionNone;
	action.it_inner = bcmVlanActionNone;

	action.ut_outer = bcmVlanActionAdd;
	action.ut_inner = bcmVlanActionNone;

    rv = bcm_vlan_translate_action_add(unit, vlan_port.vlan_port_id, bcmVlanTranslateKeyPortPonTunnel,0, 0, &action);	
    if(rv){
        print_warn("==> translate_action_add fail, %s!", bcm_errmsg(rv));
        ret = SW_VP_TRANSLATE_VLAN_ACTION_ADD_FAIL;
        goto DESTROY_VLAN_PORT;
    }

    if(1 == p_service_port_vlan_func->ds_traffic){
        kbits_sec_min = p_service_port_vlan_func->min_bw;
        kbits_sec_max = p_service_port_vlan_func->max_bw;
        //printf("==> kbits_sec_min = %d, kbits_sec_max = %d\r\n", kbits_sec_min, kbits_sec_max);
        
        rv = bcm_cosq_gport_bandwidth_set(unit, eh_queue, -1, kbits_sec_min, kbits_sec_max, 0x0);
        if(rv != 0){
            print_warn("==>[Error] bandwidth_set fail, rv = %d, %s!\r\n", rv, bcm_errmsg(rv));
            ret = rv;
            goto DEL_TRANSLATE_ACT;
        }
    }

    g_Vport[sp_idx].id				= sp_idx;
    g_Vport[sp_idx].gem_idx		= gem_idx;
    g_Vport[sp_idx].gemport_id	= gem_id;
    g_Vport[sp_idx].pon_id		= pon_id;
    g_Vport[sp_idx].onu_id		= onu_id;
    g_Vport[sp_idx].vlan		= 0;
    g_Vport[sp_idx].cvlan		= 0;
    g_Vport[sp_idx].svlan		= 0;
    g_Vport[sp_idx].flag		= SW_VP_TRANSPARENT_ALL;
    g_Vport[sp_idx].gport		= 0x44000001 + sp_idx;
    g_Vport[sp_idx].ds_traffic      = p_service_port_vlan_func->ds_traffic;
    g_Vport[sp_idx].queue_index     = queue_index;
    g_Vport[sp_idx].min_bw          = p_service_port_vlan_func->min_bw;
    g_Vport[sp_idx].max_bw          = p_service_port_vlan_func->max_bw;


    /*Do not check VLAN for downstream*/
    no_vlan_check_ds_for_pon(uni);

    return RT_OK;

    DEL_TRANSLATE_ACT:
    #if 0   //vlan_port_destroy will delete vlan_translate_action automatically(must masked for 8pon)
    rv = bcm_vlan_translate_action_delete(unit, vlan_port.vlan_port_id, bcmVlanTranslateKeyPortPonTunnel, 0, 0);
    if(rv != 0)
        print_warn("==> translate_action_delete fail, %s!", bcm_errmsg(rv));
    #endif
    DESTROY_VLAN_PORT:
    rv = bcm_vlan_port_destroy(unit, vlan_port.vlan_port_id);
    if(rv != 0)
        print_warn("==> vlan_port_destroy fail, %s!", bcm_errmsg(rv));

    FREE_EH_QUEUE:
    if(queue_index > 0)
        ts_sw_eh_queue_free(pon_id-1, queue_index);

    return ret;
}

/*
* Function:
*   sw_service_port_translate_untag_to_svlan
* Purpose:
*   handle VLAN from PON to GE port.
* Parameters:
*	unit							- StrataSwitch unit #.		
* service_port_idx	- service port index.
* pon_id						- GPON port index.
*	gemport_id				- llvid, gemport index to vid.
*	vlan							- user-vlan, for pon and onu.
* Returns:
*    0 success.
*/
int sw_service_port_translate_untag_to_svlan(sw_service_port_vlan_func_t *p_service_port_vlan_func)
{
	int rv = RT_OK, flag = 0;
    int ret = 0;
	int unit = 0;
	int uni = 0, nni;	
	uint32 phy_port = 0;
	int iMatchTunnel = 0;
	bcm_vlan_port_t vlan_port;
	bcm_vlan_action_set_t action;
	sw_service_port_tbl_t serp_conf;
	bcm_gport_t guni, gnni;
	
	int32 sp_idx = 0;
	int32 gem_id = 0, gem_idx = 0;
	int32 pon_id = 0, onu_id = 0;
	int32 user_vlan = 0, svlan = 0;
    int queue_index = 0;
    int eh_queue = 0;
    UINT32 kbits_sec_min, kbits_sec_max;

	memset(&serp_conf, 0x00, sizeof(sw_service_port_tbl_t));

	/*service port index*/
	sp_idx = p_service_port_vlan_func->serv_port_idx;
	if(sp_idx == -1)
		sp_idx = sw_service_port_index_incre();
		
	rv = sw_service_port_check_exist(SW_VP_TRANSLATE_UNTAG_TO_SVLAN, sp_idx, p_service_port_vlan_func);
	if(rv)
		return rv;
		
	gem_idx		= p_service_port_vlan_func->gem_idx;
	gem_id		= p_service_port_vlan_func->gemport_id;
	pon_id		= p_service_port_vlan_func->pon_id;
	onu_id		= p_service_port_vlan_func->onu_id;
	svlan		  = p_service_port_vlan_func->svlan;
	
	uni = ponif_panel_to_sw(pon_id);	
    BCM_GPORT_LOCAL_SET(guni, uni);

	/*gemport id ==> vlan id = iMatchTunnel*/
	iMatchTunnel = gem_id;
	PRINT_LOG(PRINT_VAL, "gem_id=%d", gem_id);
	
	/*Create Vlan port(service port)*/
	bcm_vlan_port_t_init(&vlan_port);

	vlan_port.criteria 						= BCM_VLAN_PORT_MATCH_PORT_PON_TUNNEL;
	vlan_port.flags 							= BCM_VLAN_PORT_WITH_ID;
	vlan_port.match_tunnel_value 	= iMatchTunnel;

    queue_index = 0;
    if(1 == p_service_port_vlan_func->ds_traffic){
        queue_index = ts_sw_eh_queue_allocate(pon_id-1);
        if(queue_index <= 0){
            print_warn("==>[Error] queue_index = %d!", queue_index);
            return ERR_NO_RESOURCE;
        }
        eh_queue = ts_sw_eh_queue_get_by_index(pon_id-1, queue_index);
        vlan_port.port = eh_queue;
        //printf("==> eh_queue = 0x%x\r\n", eh_queue);
    }
    else{
        vlan_port.port = guni;
    }

    vlan_port.vlan_port_id 				= 0x44000001 + sp_idx;

    rv = bcm_vlan_port_create(unit, &vlan_port);    
    if(rv){
        print_warn("==> bcm_vlan_port_create fail, %s!", bcm_errmsg(rv));
        ret = SW_VP_ERR;
        goto FREE_EH_QUEUE;
    }

	bcm_vlan_action_set_t_init(&action);

	action.new_outer_vlan = svlan;

	action.dt_outer = bcmVlanActionNone;
	action.dt_inner = bcmVlanActionNone;

	action.ot_outer = bcmVlanActionNone;//bcmVlanActionReplace
	action.ot_inner = bcmVlanActionNone;

	action.it_outer = bcmVlanActionNone;
	action.it_inner = bcmVlanActionNone;

	action.ut_outer = bcmVlanActionAdd;
	action.ut_inner = bcmVlanActionNone;
    
    rv = bcm_vlan_translate_action_add(unit, vlan_port.vlan_port_id, bcmVlanTranslateKeyPortPonTunnel,0, 0, &action);	
    if(rv){
        print_warn("==> translate_action_add fail, %s!", bcm_errmsg(rv));
        ret = SW_VP_TRANSLATE_VLAN_ACTION_ADD_FAIL;
        goto DESTROY_VLAN_PORT;
    }

	/* Create EGR_VLAN_XLATE based on DVP+SVLAN+CVLAN -> SVLAN'+CVLAN' */
	bcm_vlan_action_set_t_init(&action);

	action.dt_outer = bcmVlanActionNone;
	action.dt_inner = bcmVlanActionNone;

	action.ot_outer = bcmVlanActionDelete;
	action.ot_inner = bcmVlanActionNone;

	action.it_outer = bcmVlanActionNone;
	action.it_inner = bcmVlanActionNone;

	action.ut_outer = bcmVlanActionNone;
	action.ut_inner = bcmVlanActionNone;
    
    rv = bcm_vlan_translate_egress_action_add(unit, vlan_port.vlan_port_id, svlan, 0, &action);
    if(rv){
        print_warn("==> translate_egress_action_add fail, %s!", bcm_errmsg(rv));
        ret = SW_VP_TRANSLATE_VLAN_EGRESS_ACTION_ADD_FAIL;
        goto DEL_TRANSLATE_ACT;
    }

    if(1 == p_service_port_vlan_func->ds_traffic){
        kbits_sec_min = p_service_port_vlan_func->min_bw;
        kbits_sec_max = p_service_port_vlan_func->max_bw;
        //printf("==> kbits_sec_min = %d, kbits_sec_max = %d\r\n", kbits_sec_min, kbits_sec_max);
        
        rv = bcm_cosq_gport_bandwidth_set(unit, eh_queue, -1, kbits_sec_min, kbits_sec_max, 0x0);
        if(rv != 0){
            print_warn("==>[Error] bandwidth_set fail, rv = %d, %s!\r\n", rv, bcm_errmsg(rv));
            ret = rv;
            goto DEL_TRANSLATE_EGR_ACT;
        }
    }

    g_Vport[sp_idx].id					= sp_idx;
    g_Vport[sp_idx].gem_idx			= gem_idx;	
    g_Vport[sp_idx].gemport_id	= gem_id;
    g_Vport[sp_idx].pon_id			= pon_id;
    g_Vport[sp_idx].onu_id			= onu_id;
    g_Vport[sp_idx].vlan				= 0;
    g_Vport[sp_idx].cvlan				= 0;
    g_Vport[sp_idx].svlan				= svlan;
    g_Vport[sp_idx].flag				= SW_VP_TRANSLATE_UNTAG_TO_SVLAN;
    g_Vport[sp_idx].gport 			= 0x44000001 + sp_idx;
    g_Vport[sp_idx].ds_traffic      = p_service_port_vlan_func->ds_traffic;
    g_Vport[sp_idx].queue_index     = queue_index;
    g_Vport[sp_idx].min_bw          = p_service_port_vlan_func->min_bw;
    g_Vport[sp_idx].max_bw          = p_service_port_vlan_func->max_bw;

    /*Do not check VLAN with gpon for downstream*/
    no_vlan_check_ds_for_pon(uni);

    return RT_OK;

    DEL_TRANSLATE_EGR_ACT:
    rv = bcm_vlan_translate_egress_action_delete(unit, vlan_port.vlan_port_id, svlan, 0);
    if(rv != 0)
        print_warn("==> egress_action_delete fail, %s!", bcm_errmsg(rv));
    
    DEL_TRANSLATE_ACT:
    #if 0   //vlan_port_destroy will delete vlan_translate_action automatically(must masked for 8pon)
    rv = bcm_vlan_translate_action_delete(unit, vlan_port.vlan_port_id, bcmVlanTranslateKeyPortPonTunnel, 0, 0);
    if(rv != 0)
        print_warn("==> translate_action_delete fail, %s!", bcm_errmsg(rv));
    #endif
    DESTROY_VLAN_PORT:
    rv = bcm_vlan_port_destroy(unit, vlan_port.vlan_port_id);
    if(rv != 0)
        print_warn("==> vlan_port_destroy fail, %s!", bcm_errmsg(rv));

    FREE_EH_QUEUE:
    if(queue_index > 0)
        ts_sw_eh_queue_free(pon_id-1, queue_index);

    return ret;
}

int sw_service_port_translate_user_vlan_to_svlan(sw_service_port_vlan_func_t *p_service_port_vlan_func)
{

	int rv = RT_OK, flags = 0;
    int ret = 0;
	int unit = 0;
	bcm_vlan_port_t vlan_port;
	bcm_vlan_action_set_t action;
	sw_service_port_tbl_t serp_conf;
	uint32 phy_port = 0, uni = 0, nni = 0;
	bcm_gport_t guni, gnni;
	int iMatchTunnel = 0;

	int32 sp_idx = 0;
	int32 gem_id = 0, gem_idx;
	int32 pon_id = 0, onu_id = 0;
	int32 vlan = 0, svlan = 0;

	uint8 igmp_flag;
	bcm_multicast_t bc_group = 0;
	bcm_if_t encap_id = 0;
	bcm_vlan_control_vlan_t vlan_control;
	bcm_mcast_addr_t mcaddr;
    int queue_index = 0;
    int eh_queue = 0;
    UINT32 kbits_sec_min, kbits_sec_max;
    
	memset(&serp_conf, 0x00, sizeof(sw_service_port_tbl_t));

	/*Get index*/
	sp_idx = p_service_port_vlan_func->serv_port_idx;	
	if(sp_idx == -1)
		sp_idx = sw_service_port_index_incre();

	rv = sw_service_port_check_exist(SW_VP_TRANSLATE_VLAN_TO_SVLAN, sp_idx, p_service_port_vlan_func);	
	if(rv)
		return rv;

	gem_idx	= p_service_port_vlan_func->gem_idx;
	gem_id 	= p_service_port_vlan_func->gemport_id;
	pon_id 	= p_service_port_vlan_func->pon_id;
	onu_id	= p_service_port_vlan_func->onu_id;
	vlan	= p_service_port_vlan_func->vlan;
	svlan	= p_service_port_vlan_func->svlan;
	PRINT_LOG(PRINT_VAL, "pon_id=%d", pon_id);
	/* 
	**handle unicast packet for down streams   
	**Create EGR_VLAN_XLATE based on 
	**DVP+SVLAN+CVLAN -> SVLAN'+CVLAN' 
	*/
			
	iMatchTunnel = gem_id;//gemport id ==> vlan id = iMatchTunnel
	//iMatchTunnel = MCAST_GEM_ID;
	/*Create Vlan port*/
	bcm_vlan_port_t_init(&vlan_port);
	
	uni = ponif_panel_to_sw(pon_id);
	
	PRINT_LOG(PRINT_VAL, "uni=%d svlan=%d vlan=%d", uni, svlan, vlan);
	BCM_GPORT_LOCAL_SET(guni, uni);

	vlan_port.criteria = BCM_VLAN_PORT_MATCH_PORT_PON_TUNNEL_VLAN;
	vlan_port.flags = BCM_VLAN_PORT_WITH_ID;

    queue_index = 0;
    if(1 == p_service_port_vlan_func->ds_traffic){
        queue_index = ts_sw_eh_queue_allocate(pon_id-1);
        if(queue_index <= 0){
            print_warn("==>[Error] queue_index = %d!", queue_index);
            return ERR_NO_RESOURCE;
        }
        eh_queue = ts_sw_eh_queue_get_by_index(pon_id-1, queue_index);
        vlan_port.port = eh_queue;
        //printf("==> eh_queue = 0x%x\r\n", eh_queue);
    }
    else{
        vlan_port.port = guni;
    }
    
	vlan_port.vlan_port_id = 0x44000001 + sp_idx;
	
	vlan_port.match_tunnel_value = iMatchTunnel;
	vlan_port.match_vlan = vlan;
	
	vlan_port.egress_tunnel_value = iMatchTunnel;
	vlan_port.egress_vlan = svlan;

    rv = bcm_vlan_port_create(unit, &vlan_port);
    if(rv){
        print_warn("==> bcm_vlan_port_create fail, %s!", bcm_errmsg(rv));
        ret = SW_VP_ERR;
        goto FREE_EH_QUEUE;
    }

	bcm_vlan_action_set_t_init(&action);
		
	action.new_outer_vlan = svlan;
		
	action.dt_outer = bcmVlanActionNone;
	action.dt_inner = bcmVlanActionNone;
	
	action.ot_outer = bcmVlanActionReplace;
	action.ot_inner = bcmVlanActionNone;
	
	action.it_outer = bcmVlanActionNone;
	action.it_inner = bcmVlanActionNone;
	
	action.ut_outer = bcmVlanActionNone;
	action.ut_inner = bcmVlanActionNone;
    
    /*up stream translate vlan to svlan*/
    rv = bcm_vlan_translate_action_add(unit, vlan_port.vlan_port_id, bcmVlanTranslateKeyPortPonTunnelOuter, vlan, 0, &action);
    if(rv){
        print_warn("==> translate_action_add fail, %s!", bcm_errmsg(rv));
        ret = SW_VP_TRANSLATE_VLAN_ACTION_ADD_FAIL;
        goto DESTROY_VLAN_PORT;
    }

	bcm_vlan_action_set_t_init(&action);
		
	action.new_outer_vlan = vlan;
	
	action.dt_outer = bcmVlanActionNone;
	action.dt_inner = bcmVlanActionNone;
	
	action.ot_outer = bcmVlanActionReplace;
//	action.dt_outer_prio = bcmVlanActionReplace;
	action.ot_inner = bcmVlanActionNone;
	
	action.it_outer = bcmVlanActionNone;
	action.it_inner = bcmVlanActionNone;
	
	action.ut_outer = bcmVlanActionNone;
	action.ut_inner = bcmVlanActionNone;
    
    /*down stream translate svlan to vlan*/
    rv = bcm_vlan_translate_egress_action_add(unit, vlan_port.vlan_port_id, svlan, 0, &action);
    if(rv){
        print_warn("==> translate_egress_action_add fail, %s!", bcm_errmsg(rv));
        ret = SW_VP_TRANSLATE_VLAN_EGRESS_ACTION_ADD_FAIL;
        goto DEL_TRANSLATE_ACT;
    }

    if(1 == p_service_port_vlan_func->ds_traffic){
        kbits_sec_min = p_service_port_vlan_func->min_bw;
        kbits_sec_max = p_service_port_vlan_func->max_bw;
        //printf("==> kbits_sec_min = %d, kbits_sec_max = %d\r\n", kbits_sec_min, kbits_sec_max);
        
        rv = bcm_cosq_gport_bandwidth_set(unit, eh_queue, -1, kbits_sec_min, kbits_sec_max, 0x0);
        if(rv != 0){
            print_warn("==>[Error] bandwidth_set fail, rv = %d, %s!\r\n", rv, bcm_errmsg(rv));
            ret = rv;
            goto DEL_TRANSLATE_EGR_ACT;
        }
    }

    g_Vport[sp_idx].id					= sp_idx;
    g_Vport[sp_idx].gem_idx 		= gem_idx;
    g_Vport[sp_idx].gemport_id	= gem_id;
    g_Vport[sp_idx].pon_id			= pon_id;
    g_Vport[sp_idx].onu_id			= onu_id;
    g_Vport[sp_idx].vlan				= vlan;
    g_Vport[sp_idx].cvlan 			= 0;
    g_Vport[sp_idx].svlan 			= svlan;
    g_Vport[sp_idx].flag				= SW_VP_TRANSLATE_VLAN_TO_SVLAN;
    g_Vport[sp_idx].gport 			= 0x44000001 + sp_idx;
    g_Vport[sp_idx].bc_group 		= bc_group;
    g_Vport[sp_idx].encap_id 		= encap_id;
    g_Vport[sp_idx].ds_traffic      = p_service_port_vlan_func->ds_traffic;
    g_Vport[sp_idx].queue_index     = queue_index;
    g_Vport[sp_idx].min_bw          = p_service_port_vlan_func->min_bw;
    g_Vport[sp_idx].max_bw          = p_service_port_vlan_func->max_bw;

    /*Do not check VLAN for downstream*/
    no_vlan_check_ds_for_pon(uni);

    return RT_OK;

    DEL_TRANSLATE_EGR_ACT:
    rv = bcm_vlan_translate_egress_action_delete(unit, vlan_port.vlan_port_id, svlan, 0);
    if(rv != 0)
        print_warn("==> egress_action_delete fail, %s!", bcm_errmsg(rv));
    
    DEL_TRANSLATE_ACT:
    #if 0   //vlan_port_destroy will delete vlan_translate_action automatically(must masked for 8pon)
    rv = bcm_vlan_translate_action_delete(unit, vlan_port.vlan_port_id, bcmVlanTranslateKeyPortPonTunnelOuter, vlan, 0);
    if(rv != 0)
        print_warn("==> translate_action_delete fail, %s!", bcm_errmsg(rv));
    #endif
    DESTROY_VLAN_PORT:
    rv = bcm_vlan_port_destroy(unit, vlan_port.vlan_port_id);
    if(rv != 0)
        print_warn("==> vlan_port_destroy fail, %s!", bcm_errmsg(rv));

    FREE_EH_QUEUE:
    if(queue_index > 0)
        ts_sw_eh_queue_free(pon_id-1, queue_index);

    return ret;
}

int sw_service_port_translate_user_vlan_to_cvlan_svlan(sw_service_port_vlan_func_t *p_service_port_vlan_func)
{
    int rv = RT_OK, flag = 0;
    int ret = 0;
    int unit = 0;
    int uni = 0;
    uint32 phy_port = 0;
    int iMatchTunnel = 0;
    bcm_vlan_port_t vlan_port;
    bcm_vlan_action_set_t action;
    sw_service_port_tbl_t serp_conf;
    bcm_gport_t guni, gnni;

    int32 sp_idx = 0;
    int32 gem_id = 0, gem_idx;
    int32 pon_id = 0, onu_id = 0;
    int32 vlan = 0, cvlan = 0, svlan = 0;
    int queue_index = 0;
    int eh_queue = 0;
    UINT32 kbits_sec_min, kbits_sec_max;

	memset(&serp_conf, 0x00, sizeof(sw_service_port_tbl_t));

	sp_idx 	= p_service_port_vlan_func->serv_port_idx;
	if(sp_idx == -1)
		sp_idx = sw_service_port_index_incre();

	rv = sw_service_port_check_exist(SW_VP_TRANSLATE_VLAN_TO_CVLAN_SVLAN, sp_idx, p_service_port_vlan_func);
	if(rv)
		return rv;
		
	gem_idx	= p_service_port_vlan_func->gem_idx;
	gem_id 	= p_service_port_vlan_func->gemport_id;
	pon_id 	= p_service_port_vlan_func->pon_id;
	onu_id	= p_service_port_vlan_func->onu_id;
	vlan	= p_service_port_vlan_func->vlan;
	cvlan	= p_service_port_vlan_func->cvlan;
	svlan	= p_service_port_vlan_func->svlan;
	PRINT_LOG(PRINT_VAL, "pon_id=%d", pon_id);

	uni = ponif_panel_to_sw(pon_id);
	BCM_GPORT_LOCAL_SET(guni, uni);

	iMatchTunnel = gem_id;//gemport id ==> vlan id = iMatchTunnel

	/*Create Vlan port*/
	bcm_vlan_port_t_init(&vlan_port);

	vlan_port.criteria 						= BCM_VLAN_PORT_MATCH_PORT_PON_TUNNEL_VLAN;
	vlan_port.flags 							= BCM_VLAN_PORT_WITH_ID;
    
    queue_index = 0;
    if(1 == p_service_port_vlan_func->ds_traffic){
        queue_index = ts_sw_eh_queue_allocate(pon_id-1);
        if(queue_index <= 0){
            print_warn("==>[Error] queue_index = %d!", queue_index);
            return ERR_NO_RESOURCE;
        }
        eh_queue = ts_sw_eh_queue_get_by_index(pon_id-1, queue_index);
        vlan_port.port = eh_queue;
        //printf("==> eh_queue = 0x%x\r\n", eh_queue);
    }
    else{
        vlan_port.port = guni;
    }

	vlan_port.vlan_port_id 				= 0x44000001 + sp_idx;
	vlan_port.match_tunnel_value 	= iMatchTunnel;
    vlan_port.match_vlan = vlan;
    
    rv = bcm_vlan_port_create(unit, &vlan_port);
    if(rv){
        print_warn("==> bcm_vlan_port_create fail, %s!", bcm_errmsg(rv));
        ret = SW_VP_CREATE_FAIL;
        goto FREE_EH_QUEUE;
    }

	bcm_vlan_action_set_t_init(&action);

	action.new_outer_vlan = svlan;
	action.new_inner_vlan = cvlan;
	
	action.dt_outer = bcmVlanActionNone;
	action.dt_inner = bcmVlanActionNone;

	action.ot_outer = bcmVlanActionReplace;
	action.ot_inner = bcmVlanActionAdd;

	action.it_outer = bcmVlanActionNone;
	action.it_inner = bcmVlanActionNone;

	action.ut_outer = bcmVlanActionNone;
	action.ut_inner = bcmVlanActionNone;

    rv = bcm_vlan_translate_action_add(unit, vlan_port.vlan_port_id, bcmVlanTranslateKeyPortPonTunnelOuter, vlan, 0, &action);
    if(rv){
        print_warn("==> translate_action_add fail, %s!", bcm_errmsg(rv));
        ret = SW_VP_TRANSLATE_VLAN_ACTION_ADD_FAIL;
        goto DESTROY_VLAN_PORT;
    }

	/* Create EGR_VLAN_XLATE based on DVP+SVLAN+CVLAN -> SVLAN'+CVLAN' */
	bcm_vlan_action_set_t_init(&action);

	action.new_outer_vlan = vlan;

	action.dt_outer = bcmVlanActionReplace;
	action.dt_inner = bcmVlanActionDelete;//bcmVlanActionAdd

	action.ot_outer = bcmVlanActionNone;//bcmVlanActionReplace
	action.ot_inner = bcmVlanActionNone;//bcmVlanActionDelete

	action.it_outer = bcmVlanActionNone;
	action.it_inner = bcmVlanActionNone;

	action.ut_outer = bcmVlanActionNone;
	action.ut_inner = bcmVlanActionNone;

    rv = bcm_vlan_translate_egress_action_add(unit, vlan_port.vlan_port_id, svlan, cvlan, &action);
    if(rv){
        print_warn("==> translate_egress_action_add fail, %s!", bcm_errmsg(rv));
        ret = SW_VP_TRANSLATE_VLAN_EGRESS_ACTION_ADD_FAIL;
        goto DEL_TRANSLATE_ACT;
    }

    if(1 == p_service_port_vlan_func->ds_traffic){
        kbits_sec_min = p_service_port_vlan_func->min_bw;
        kbits_sec_max = p_service_port_vlan_func->max_bw;
        //printf("==> kbits_sec_min = %d, kbits_sec_max = %d\r\n", kbits_sec_min, kbits_sec_max);
        
        rv = bcm_cosq_gport_bandwidth_set(unit, eh_queue, -1, kbits_sec_min, kbits_sec_max, 0x0);
        if(rv != 0){
            print_warn("==>[Error] bandwidth_set fail, rv = %d, %s!\r\n", rv, bcm_errmsg(rv));
            ret = rv;
            goto DEL_TRANSLATE_EGR_ACT;
        }
    }

    g_Vport[sp_idx].id					= sp_idx;
    g_Vport[sp_idx].gem_idx			= gem_idx;
    g_Vport[sp_idx].gemport_id	= gem_id;
    g_Vport[sp_idx].pon_id			= pon_id;
    g_Vport[sp_idx].onu_id			= onu_id;
    g_Vport[sp_idx].vlan				= vlan;
    g_Vport[sp_idx].cvlan				= cvlan;
    g_Vport[sp_idx].svlan				= svlan;
    g_Vport[sp_idx].flag				= SW_VP_TRANSLATE_VLAN_TO_CVLAN_SVLAN;
    g_Vport[sp_idx].gport 			= 0x44000001 + sp_idx;
    g_Vport[sp_idx].ds_traffic      = p_service_port_vlan_func->ds_traffic;
    g_Vport[sp_idx].queue_index     = queue_index;
    g_Vport[sp_idx].min_bw          = p_service_port_vlan_func->min_bw;
    g_Vport[sp_idx].max_bw          = p_service_port_vlan_func->max_bw;

    /*Do not check VLAN for downstream*/
    no_vlan_check_ds_for_pon(uni);

    return RT_OK;

    DEL_TRANSLATE_EGR_ACT:
    rv = bcm_vlan_translate_egress_action_delete(unit, vlan_port.vlan_port_id, svlan, cvlan);
    if(rv != 0)
        print_warn("==> egress_action_delete fail, %s!", bcm_errmsg(rv));
    
    DEL_TRANSLATE_ACT:
    #if 0   //vlan_port_destroy will delete vlan_translate_action automatically(must masked for 8pon)
    rv = bcm_vlan_translate_action_delete(unit, vlan_port.vlan_port_id, bcmVlanTranslateKeyPortPonTunnelOuter, vlan, 0);
    if(rv != 0)
        print_warn("==> translate_action_delete fail, %s!", bcm_errmsg(rv));
    #endif
    DESTROY_VLAN_PORT:
    rv = bcm_vlan_port_destroy(unit, vlan_port.vlan_port_id);
    if(rv != 0)
        print_warn("==> vlan_port_destroy fail, %s!", bcm_errmsg(rv));

    FREE_EH_QUEUE:
    if(queue_index > 0)
        ts_sw_eh_queue_free(pon_id-1, queue_index);

    return ret;
}

int sw_service_port_ds_traffic(sw_service_port_vlan_func_t *p_vlan_func)
{
    int rv = RT_OK, ret = 0; 
    int unit = TS_UNIT;
    int uni;
    bcm_gport_t guni;
    bcm_vlan_port_t vlan_port;
    bcm_vlan_control_vlan_t vlan_control;
    int service_port_idx;
    int pon_id;
    int eh_queue;
    int queue_index;
    UINT32 kbits_sec_min, kbits_sec_max;

    service_port_idx = p_vlan_func->serv_port_idx;

    if(g_Vport[service_port_idx].id == -1)  
        return SW_CORE_RT_SERVICE_PORT_NOT_EXIST;

    bcm_vlan_port_t_init(&vlan_port);
    vlan_port.vlan_port_id = 0x44000001 + g_Vport[service_port_idx].id;
    rv = bcm_vlan_port_find(unit, &vlan_port);
    if(rv != 0){
        print_warn("==>[Error] bcm_vlan_port_find fail, %s!", bcm_errmsg(rv));
        return rv;
    }

    pon_id = g_Vport[service_port_idx].pon_id;
    uni = ponif_panel_to_sw(pon_id);
    BCM_GPORT_LOCAL_SET(guni, uni);
    vlan_port.flags |= BCM_VLAN_PORT_REPLACE;

    kbits_sec_min = p_vlan_func->min_bw;
    kbits_sec_max = p_vlan_func->max_bw;

    if(1 == p_vlan_func->ds_traffic)    //set ds-traffic
    {
        if(1 == g_Vport[service_port_idx].ds_traffic)
        {
            queue_index = g_Vport[service_port_idx].queue_index;
            eh_queue = ts_sw_eh_queue_get_by_index(pon_id-1, queue_index);
            rv = bcm_cosq_gport_bandwidth_set(unit, eh_queue, -1, kbits_sec_min, kbits_sec_max, 0x0);
            if(rv != 0){
                print_warn("==>[Error] bandwidth_set fail, rv = %d, %s!\r\n", rv, bcm_errmsg(rv));
                return rv;
            }
            g_Vport[service_port_idx].min_bw      = p_vlan_func->min_bw;
            g_Vport[service_port_idx].max_bw      = p_vlan_func->max_bw;

            return EXIT_OK;
        }
        else
        {
            queue_index = ts_sw_eh_queue_allocate(pon_id-1);
            if(queue_index < 0){
                print_warn("==>[Error] queue_index = %d!", queue_index);
                return queue_index;
            }
            eh_queue = ts_sw_eh_queue_get_by_index(pon_id-1, queue_index);
            //printf("==> eh_queue = 0x%x\r\n", eh_queue);
            vlan_port.port = eh_queue;
            rv = bcm_vlan_port_create(unit, &vlan_port);
            if(rv != 0){
                print_warn("==>[Error] bcm_vlan_port_create fail, %s!", bcm_errmsg(rv));
                ret = rv;
                goto FREE_EH_QUEUE;
            }
            rv = bcm_cosq_gport_bandwidth_set(unit, eh_queue, -1, kbits_sec_min, kbits_sec_max, 0x0);
            if(rv != 0){
                print_warn("==>[Error] bandwidth_set fail, rv = %d, %s!\r\n", rv, bcm_errmsg(rv));
                return rv;
            }

            g_Vport[service_port_idx].ds_traffic  = p_vlan_func->ds_traffic;
            g_Vport[service_port_idx].queue_index = queue_index;
            g_Vport[service_port_idx].min_bw      = p_vlan_func->min_bw;
            g_Vport[service_port_idx].max_bw      = p_vlan_func->max_bw;

            return EXIT_OK;
            
            FREE_EH_QUEUE:
            if(queue_index > 0)
                ts_sw_eh_queue_free(pon_id-1, queue_index);
            
            return ret;
        }
    }
    else    //no ds-traffic
    {
        if(1 == g_Vport[service_port_idx].ds_traffic)
        {
            vlan_port.port = guni;
            rv = bcm_vlan_port_create(unit, &vlan_port);
            if(rv != 0){
                print_warn("==>[Error] bcm_vlan_port_create fail, %s!", bcm_errmsg(rv));
                return rv;
            }
            queue_index = g_Vport[service_port_idx].queue_index;
            if(queue_index > 0){
                eh_queue = ts_sw_eh_queue_get_by_index(pon_id-1, queue_index);
                bcm_cosq_gport_bandwidth_set(unit, eh_queue, -1, 0, 0, 0x0);
                ts_sw_eh_queue_free(pon_id-1, queue_index);
            }
            g_Vport[service_port_idx].ds_traffic = 0;
            g_Vport[service_port_idx].queue_index = 0;
            g_Vport[service_port_idx].min_bw = 0;
            g_Vport[service_port_idx].max_bw = 0;

            return EXIT_OK;
        }
        else
        {
            return SW_CORE_RT_DS_TRAFFIC_NOT_EXIST;
        }
    }

    return RT_OK;
}


int sw_service_port_delete_single(int service_port_idx)
{
    int rv = RT_OK; 
    int unit = 0;
    int uni;
    bcm_vlan_t vlan, cvlan, svlan = 0;
    int pon_id;
    bcm_gport_t vlan_port_id;
    int flag;


    if(g_Vport[service_port_idx].id == -1)
        return RT_OK;

    pon_id = g_Vport[service_port_idx].pon_id;
    vlan_port_id = 0x44000001 + g_Vport[service_port_idx].id;
    vlan = g_Vport[service_port_idx].vlan;
    svlan = g_Vport[service_port_idx].svlan;
    cvlan = g_Vport[service_port_idx].cvlan;
    flag = g_Vport[service_port_idx].flag;
    
    switch(flag){
        case SW_VP_TRANSPARENT_ALL:
            #if 0   //vlan_port_destroy will delete vlan_translate_action automatically(must masked for 8pon)
            rv = bcm_vlan_translate_action_delete(unit, vlan_port_id, bcmVlanTranslateKeyPortPonTunnel, 0, 0);
            if(rv != 0)
                print_warn("==> translate_action_delete fail, %s!", bcm_errmsg(rv));
            #endif
            break;
        case SW_VP_TRANSLATE_UNTAG_TO_SVLAN:
            rv = bcm_vlan_translate_egress_action_delete(unit, vlan_port_id, svlan, 0);
            if(rv != 0)
                print_warn("==> egress_action_delete fail, %s!", bcm_errmsg(rv));
            #if 0   //vlan_port_destroy will delete vlan_translate_action automatically(must masked for 8pon)
            rv = bcm_vlan_translate_action_delete(unit, vlan_port_id, bcmVlanTranslateKeyPortPonTunnel, 0, 0);
            if(rv != 0)
                print_warn("==> translate_action_delete fail, %s!", bcm_errmsg(rv));
            #endif
            break;
        case SW_VP_TRANSLATE_VLAN_TO_SVLAN:
            rv = bcm_vlan_translate_egress_action_delete(unit, vlan_port_id, svlan, 0);
            if(rv != 0)
                print_warn("==> egress_action_delete fail, %s!", bcm_errmsg(rv));
            #if 0   //vlan_port_destroy will delete vlan_translate_action automatically(must masked for 8pon)
            rv = bcm_vlan_translate_action_delete(unit, vlan_port_id, bcmVlanTranslateKeyPortPonTunnelOuter, vlan, 0);
            if(rv != 0)
                print_warn("==> translate_action_delete fail, %s!", bcm_errmsg(rv));
            #endif
            break;
        case SW_VP_TRANSLATE_VLAN_TO_CVLAN_SVLAN:
            rv = bcm_vlan_translate_egress_action_delete(unit, vlan_port_id, svlan, cvlan);
            if(rv != 0)
                print_warn("==> egress_action_delete fail, %s!", bcm_errmsg(rv));
            #if 0   //vlan_port_destroy will delete vlan_translate_action automatically(must masked for 8pon)
            rv = bcm_vlan_translate_action_delete(unit, vlan_port_id, bcmVlanTranslateKeyPortPonTunnelOuter, vlan, 0);
            if(rv != 0)
                print_warn("==> translate_action_delete fail, %s!", bcm_errmsg(rv));
            #endif
            break;
        default:
            print_warn("==>[Warning] flag = %d, unknown!", flag);
            return SW_VP_ERR;
    }

    rv = bcm_vlan_port_destroy(unit, vlan_port_id);
    if(0 == rv){
        //ok
    }
    else if(BCM_E_NOT_FOUND == rv){
        print_warn("==>[Warning] destroy fail, not found, id = %d, %s!", g_Vport[service_port_idx].id, bcm_errmsg(rv));
        rv = 0;
    }
    else{
        print_warn("==>[Error] bcm_vlan_port_destroy fail, id = %d, %s!", g_Vport[service_port_idx].id, bcm_errmsg(rv));       
        return SW_VP_DEL_FAIL;
    }

    if(1 == g_Vport[service_port_idx].ds_traffic)
    {
        int eh_queue;
        int queue_index = g_Vport[service_port_idx].queue_index;
        
        if(queue_index > 0){
            eh_queue = ts_sw_eh_queue_get_by_index(pon_id-1, queue_index);
            bcm_cosq_gport_bandwidth_set(unit, eh_queue, -1, 0, 0, 0x0);
            ts_sw_eh_queue_free(pon_id-1, queue_index);
        }
        g_Vport[service_port_idx].ds_traffic = 0;
        g_Vport[service_port_idx].queue_index = 0;
        g_Vport[service_port_idx].min_bw = 0;
        g_Vport[service_port_idx].max_bw = 0;
    }
    
    memset(&g_Vport[service_port_idx], 0x00, sizeof(sw_service_port_tbl_t));
    g_Vport[service_port_idx].id					= -1; 	
    g_Vport[service_port_idx].flag 				= -1; 	
    g_Vport[service_port_idx].gport				= -1;
    g_Vport[service_port_idx].gem_idx			= -1;
    g_Vport[service_port_idx].gemport_id 	= -1;
    g_Vport[service_port_idx].pon_id 			= -1;
    g_Vport[service_port_idx].onu_id 			= -1;
    g_Vport[service_port_idx].vlan 				= 0;
    g_Vport[service_port_idx].cvlan				= 0;
    g_Vport[service_port_idx].svlan				= 0;
    g_Vport[service_port_idx].bc_group		= 0;
    g_Vport[service_port_idx].encap_id		= 0;

    return 0;
}

/*delete vlan action all from 2 to 4094*/
int sw_service_port_delete_all(void)
{
    int rv = RT_OK; 
    int i;
    
    for(i = 0; i < V_PORT_MAX; i++){
        if(g_Vport[i].id == -1)
            continue;

        rv = sw_service_port_delete_single(i);
        if(rv != 0){
            print_warn("==>[Error] delete_single fail, index = %d!", i);
        }
    }

    return 0;
}

//Add by sammy@2018/12/3
int sw_service_port_delete_by_port(int pon_port_idx)
{
    int rv = RT_OK; 
    int i;
  
    for(i = 0; i < V_PORT_MAX; i++){
        if(g_Vport[i].id == -1)
            continue;
        if(pon_port_idx != g_Vport[i].pon_id)
            continue;

        rv = sw_service_port_delete_single(i);
        if(rv != 0){
            print_warn("==>[Error] delete_single fail, index = %d!", i);
        }
    }

    return 0;
}

int sw_service_port_delete_by_onu(UINT8 pon_id, UINT8 onu_id)
{
    int rv = RT_OK; 
    int i;
  
    for(i = 0; i < V_PORT_MAX; i++){
        if(g_Vport[i].id == -1)
            continue;
        if(pon_id != g_Vport[i].pon_id || onu_id != g_Vport[i].onu_id)
            continue;

        rv = sw_service_port_delete_single(i);
        if(rv != 0){
            print_warn("==>[Error] delete_single fail, index = %d!", i);
        }
    }

    return 0;
}

int sw_service_port_delete_by_gemindex(UINT8 pon_id, UINT8 onu_id, UINT8 gem_index)
{
    int rv = RT_OK; 
    int i;
  
    for(i = 0; i < V_PORT_MAX; i++){
        if(g_Vport[i].id == -1)
            continue;
        if(pon_id != g_Vport[i].pon_id || onu_id != g_Vport[i].onu_id || gem_index != g_Vport[i].gem_idx)
            continue;

        rv = sw_service_port_delete_single(i);
        if(rv != 0){
            print_warn("==>[Error] delete_single fail, index = %d!", i);
        }
    }

    return 0;
}

int sw_service_port_cmd_delete(char *data)
{
    int rv = RT_OK; 
    sw_service_port_msg *st = NULL; 
    sw_service_port_vlan_func_t *p_service_port;
    UINT8 pon_id;
    UINT8 onu_id;
    int cmd;
    int index;

    st = (sw_service_port_msg *)data;
    cmd = st->rsv;
    p_service_port = (sw_service_port_vlan_func_t *)st->msg;
    pon_id = p_service_port->pon_id;
    onu_id = p_service_port->onu_id;
    
    switch(cmd){
        case SW_SERVICEPORT_CMD_DELETE_BY_PON:
            rv = sw_service_port_delete_by_port(pon_id);
            break;
        case SW_SERVICEPORT_CMD_DELETE_BY_ONU:
            rv = sw_service_port_delete_by_onu(pon_id, onu_id);
            break;
        case SW_SERVICEPORT_CMD_DELETE_BY_INDEX:
            index = p_service_port->serv_port_idx;
            rv = sw_service_port_delete_single(index);
            break;
        case SW_SERVICEPORT_CMD_DELETE_BY_ALL:
            rv = sw_service_port_delete_all();
            break;
        case SW_SERVICEPORT_CMD_DELETE_BY_GEMINDEX:
            rv = sw_service_port_delete_by_gemindex(pon_id, onu_id, p_service_port->gem_idx);
            break;
        default:
            print_warn("==>[Error] cmd = %d, unknown!", cmd);
            return ERR_PARAMETER;
    }

    return rv;
}

bool sw_service_port_is_exist_by_onu_with_gemIndex(void *data, int *rsv)
{
    #if 0   //modified by YCM @20180905
	int rv = RT_OK;
	int gemidx = 0, onuid;
	int i = 0;
	sw_service_port_onu_gem_index_t *msg = NULL;
	msg = (sw_service_port_onu_gem_index_t *)data;
	
	gemidx	= msg->gem_idx;
	onuid		= msg->onu_id;
	
	Foreach(i, V_PORT_MIN, V_PORT_MAX){
		if(onuid == g_Vport[i].onu_id 
			&& gemidx == g_Vport[i].gem_idx){
			*rsv = TRUE;
		}else{
			*rsv = FALSE;
		}
		break;
	}
    #else
    int rv = RT_OK;
    int i = 0;
    int ponid = 0, onuid;
    int gemidx = 0;
    sw_service_port_onu_gem_index_t *msg = NULL;
    
    msg = (sw_service_port_onu_gem_index_t *)data;
    ponid = msg->pon_id;
    onuid = msg->onu_id;
    gemidx = msg->gem_idx;

    *rsv = FALSE;
    Foreach(i, V_PORT_MIN, V_PORT_MAX){
        if(g_Vport[i].flag <= 0)
            continue;
        if(ponid == g_Vport[i].pon_id && onuid == g_Vport[i].onu_id && gemidx == g_Vport[i].gem_idx){
            *rsv = TRUE;
            break;
        }
    }
    #endif  //ended

    return rv;
}
  
bool sw_service_port_is_exist_by_onu(void *data, int *rsv)
{
    #if 0   //modified by YCM @20180905
	int rv = RT_OK;
	int i = 0;
	int onuid = 0;
	
	sw_service_port_onu_gem_index_t *msg = NULL;
	msg = (sw_service_port_onu_gem_index_t *)data;
	
	onuid	= msg->onu_id;
	Foreach(i, V_PORT_MIN, V_PORT_MAX){
		if(onuid == g_Vport[i].onu_id){
			*rsv = TRUE;
		}else{
			*rsv = FALSE;
		}
		break;
	}
    #else
    int rv = RT_OK;
    int i = 0;
    int ponid = 0, onuid;
    sw_service_port_onu_gem_index_t *msg = NULL;
    
    msg = (sw_service_port_onu_gem_index_t *)data;
    ponid = msg->pon_id;
    onuid = msg->onu_id;

    *rsv = FALSE;
    Foreach(i, V_PORT_MIN, V_PORT_MAX){
        if(g_Vport[i].flag <= 0)
            continue;
        if(ponid == g_Vport[i].pon_id && onuid == g_Vport[i].onu_id){
            *rsv = TRUE;
            break;
        }
    }
    #endif  //ended

    return rv;
}
  
  
bool sw_service_port_is_exist_by_pon(void *data, int *rsv)
{

    #if 0   //modified by YCM @20180905
	int rv = RT_OK;
	int ponid = 0, onuid;
	int i = 0;
	sw_service_port_onu_gem_index_t *msg = NULL;
	msg = (sw_service_port_onu_gem_index_t *)data;
	
	ponid	= msg->pon_id;
	onuid	= msg->onu_id;
	
	Foreach(i, V_PORT_MIN, V_PORT_MAX){
		if(ponid == g_Vport[i].pon_id 
			&& onuid == g_Vport[i].onu_id){
			
			*rsv = TRUE;
		}else{
			*rsv = FALSE;
		}
		
		break;
	}
    #else
    int rv = RT_OK;
    int i = 0;
    int ponid = 0, onuid;
    sw_service_port_onu_gem_index_t *msg = NULL;
    
    msg = (sw_service_port_onu_gem_index_t *)data;
    ponid = msg->pon_id;

    *rsv = FALSE;
    Foreach(i, V_PORT_MIN, V_PORT_MAX){
        if(g_Vport[i].flag <= 0)
            continue;
        if(ponid == g_Vport[i].pon_id){
            *rsv = TRUE;
            break;
        }
    }
    #endif  //ended

    return rv;
}
 
int sw_service_port_untagged_egress_bcast_ds(void * data,int enable)
{
    int unit = 0;
    int rv = 0;
    bcm_port_t phy_port = 0;
    bcm_vlan_action_set_t tagAction;
    bcm_port_t port;
    bcm_vlan_action_set_t_init(&tagAction);
    memcpy(&port, data, sizeof(bcm_port_t)); 
    if (port < SYS_PON_PORT_MIN|| port > SYS_PON_PORT_MAX)
    {
        print_err("[ERROR] Invalid port %d\n", port);
        return RT_ERR;
    }
    if (enable && ds_bcast_enable[port - 1]){
        return RT_OK;
    }
    if (!enable && !ds_bcast_enable[port - 1]){
        return RT_OK; 
    }
    phy_port = if_panel_to_sw(port);
     ds_bcast_enable[port-1] = enable ? 1 : 0;
    if (enable)
    { 
        /* ENABLE DS BCAST */
        tagAction.ot_outer = bcmVlanActionReplace;
        tagAction.new_outer_vlan = GPON_OMCI_BROADCAST_GEMPORT;

        rv = bcm_vlan_translate_egress_action_add(
                unit,
                phy_port,
                PVID_DEFAULT,
                0,
                &tagAction);

        if (rv)
        {
            print_err("%s: ENABLE DS-BCAST failed: port=%d rv=%d\n",__func__, port, rv);
            return rv;
        }
    }
    else
    {   
        /* DISABLE DS BCAST */

        rv = bcm_vlan_translate_egress_action_delete(
                unit,
                phy_port,
                PVID_DEFAULT,
                0);

        if (rv)
        {
            print_err("%s: DISABLE DS-BCAST failed: port=%d rv=%d\n",__func__, port, rv);
            return rv;
        }
    }

    return RT_OK;
}

int sw_service_port_untagged_egress_ds_bcast_running_config(void *data,int *rsv)
{    
    bcm_port_t port;
    if (!rsv)
        return RT_ERR;

   
   memcpy(data,ds_bcast_enable,SYS_PON_PORT_MAX * sizeof(int));
    *rsv = SYS_PON_PORT_MAX * sizeof(int);

    return RT_OK;
}


ipc_t sw_service_port_cmd(int resp_mod, int cmd, char *data, int len)
{
	ipc_t rc = IPC_OK;
	PNode vt = NULL;	
	int shmid = 0;
	
	sw_service_port_vlan_func_t *p_service_port_vlan_func = NULL;
	sw_service_port_msg *s_port_msg = NULL;       
	s_port_msg = (sw_service_port_msg *)data;

	/*check data length*/    
	if(len != sizeof(sw_service_port_msg)){
    print_warn(" unknown length, %d\n", len);
    return IPC_ERR_LEN;
	}
	
	switch(s_port_msg->action){
		case CMD_SWITCH_SERVICE_PORT_INIT:
			//rc = sw_cmd_service_port_test();
			break;
		case CMD_SWITCH_SERVICE_PORT_CONF:
			//rc = sw_cmd_service_port_add(s_port_msg->msg);			
			break;
		case CMD_SWITCH_SERVICE_PORT_CONF_DEL_ALL:
			rc = sw_service_port_delete_all();			
			break;
        case CMD_SWITCH_SERVICE_PORT_CONF_DEL_BY_PORT:  //Add by sammy@2018/12/3
			rc = sw_service_port_delete_by_port(s_port_msg->rsv);			
			break;
		case CMD_SWITCH_SERVICE_PORT_CONF_DEL_SINGLE:
			rc = sw_service_port_delete_single(s_port_msg->rsv);
			break;
        case CMD_SWITCH_SERVICE_PORT_CONF_DELETE:
            rc = sw_service_port_cmd_delete(data);
            break;
		case CMD_SWITCH_SERVICE_PORT_CONF_SHOW_ALL:
			vt = (sw_service_port_tbl_t *)get_share_memory(&shmid, (key_t)KEY_GET_SERVICE_PORT_ALL, V_PORT_MAX*sizeof(sw_service_port_tbl_t));
			PRINT_LOG(PRINT_VAL, "sw_service_port_tbl_t[%d] sw_service_port_msg[%d]", sizeof(sw_service_port_tbl_t), sizeof(sw_service_port_msg));
			memcpy(vt, g_Vport, V_PORT_MAX*sizeof(sw_service_port_tbl_t));
			ipc_ack(resp_mod, cmd, (u8_t *)s_port_msg, sizeof(sw_service_port_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			share_memory_remove(vt);
			break;
		case CMD_SWITCH_SERVICE_PORT_TRANSPRARENT_ALL:
			p_service_port_vlan_func = (sw_service_port_vlan_func_t *)s_port_msg->msg;
			rc = sw_service_port_transparent_all(p_service_port_vlan_func); 		
			break;
			/*added by YCM @20180718*/
		case CMD_SWITCH_SERVICE_PORT_TRANSLATE_UNTAG_TO_SVLAN:
			p_service_port_vlan_func = (sw_service_port_vlan_func_t *)s_port_msg->msg;
			rc = sw_service_port_translate_untag_to_svlan(p_service_port_vlan_func);			
			break;
		case CMD_SWITCH_SERVICE_PORT_TRANSLATE_USER_VLAN_TO_SVLAN:			
			p_service_port_vlan_func = (sw_service_port_vlan_func_t *)s_port_msg->msg;
			rc = sw_service_port_translate_user_vlan_to_svlan(p_service_port_vlan_func);
			break;
		case CMD_SWITCH_SERVICE_PORT_TRANSLATE_USER_VLAN_TO_CVLAN_SVLAN:
			p_service_port_vlan_func = (sw_service_port_vlan_func_t *)s_port_msg->msg;
			rc = sw_service_port_translate_user_vlan_to_cvlan_svlan(p_service_port_vlan_func);
			break;
			/*ended*/
        case CMD_SWITCH_SERVICE_PORT_DS_TRAFFIC:
            p_service_port_vlan_func = (sw_service_port_vlan_func_t *)s_port_msg->msg;
            rc = sw_service_port_ds_traffic(p_service_port_vlan_func);
            break;

		case CMD_SWITCH_SERVICE_PORT_GEM_IDX_CHECK:
			rc = sw_service_port_is_exist_by_onu_with_gemIndex(s_port_msg->msg, &s_port_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)s_port_msg, sizeof(sw_service_port_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_SERVICE_PORT_ONU_IDX_CHECK:
			rc = sw_service_port_is_exist_by_onu(s_port_msg->msg, &s_port_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)s_port_msg, sizeof(sw_service_port_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_SERVICE_PORT_PON_IDX_CHECK:
			rc = sw_service_port_is_exist_by_pon(s_port_msg->msg, &s_port_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)s_port_msg, sizeof(sw_service_port_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_SERVICE_PORT_MEASUREMENT_PRODUCTION:
			rc = sw_service_port_measurement_production(s_port_msg->rsv);			
			break;
		case CMD_SWITCH_SERVICE_PORT_MEASUREMENT_PRODUCTION_DEL:
			rc = sw_service_port_measurement_production_del(s_port_msg->rsv);
			break;
                case  CMD_SWITCH_SERVICE_PORT_DS_BCAST_CONFIGURE:
                         rc = sw_service_port_untagged_egress_bcast_ds(s_port_msg->msg,s_port_msg->rsv);
                        break;
                case CMD_SWITCH_SERVICE_PORT_DS_BCAST_RUNNING_CONFIG:
                       rc = sw_service_port_untagged_egress_ds_bcast_running_config(s_port_msg->msg, &s_port_msg->rsv);
                        ipc_ack(resp_mod, cmd, (u8_t *)s_port_msg, sizeof(sw_service_port_msg), &rc);
                        rc = RT_HAS_SEND_ACK;
                        break;
 

		default:
      print_debug("unknown command, %d\n", s_port_msg->action);
      break;
	}
	
	return rc;
}







