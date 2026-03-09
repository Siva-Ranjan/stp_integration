/*
 * FileName:         -sw_acl.c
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
#include <appl/diag/dport.h>
#include <appl/diag/shell.h>

#include <bcm/field.h>
#include <bcm/error.h>

#include <switch.h>
#include <switch_err.h>
#include <sw_acl.h>
#include <bcm/switch.h>
#include <bcm/types.h>


//bcm_field_qset_t qset;
void sw_acl_test(void)
{
	PRINT_LOG(PRINT_VAL, "ACL init...");

//	cint_reset();
	int unit = 0;
	int rv = 0;

	bcm_field_qset_t qset;
	//bcm_field_qualify_t	qual_type;
	//bcm_field_action_t	action_type;	
	rv = bcm_field_init(unit);
    CHECK_BCM_RETURN_VALUE(rv)


	BCM_FIELD_QSET_INIT(qset);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyEtherType);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyIpProtocol);

	bcm_field_group_t fp_group;
	rv = bcm_field_group_create(unit, qset, BCM_FIELD_GROUP_PRIO_ANY, &fp_group);
	printf("bcm_field_group_create() rv=%d, fp_group=%d", rv, fp_group);

	bcm_field_entry_t fp_entry;
	rv = bcm_field_entry_create(unit, fp_group, &fp_entry);
	printf("bcm_field_entry_create() rv=%d, fp_group=%d, fp_entry=%d", rv, fp_group, fp_entry);

	rv = bcm_field_qualify_EtherType(unit, fp_entry, 0x0800, 0xffff);
	printf("bcm_field_qualify_EtherType() rv=%d", rv);

	rv = bcm_field_qualify_IpProtocol(unit, fp_entry, 0xfb, 0xff);
	printf("bcm_field_qualify_IpProtocol() rv=%d", rv);

	rv = bcm_field_action_add(unit, fp_entry, bcmFieldActionRedirectPort, 0, 3);
	printf("bcm_field_action_add() rv=%d, fp_entry=%d", rv, fp_entry);

	rv = bcm_field_entry_install(unit, fp_entry);
	printf("bcm_field_entry_install() rv=%d, fp_entry=%d", rv, fp_entry);

	PRINT_LOG(PRINT_VAL, "ACL init done...");
}


int sw_acl_cmd_test()
{
	int rv = 0;
	sw_acl_test();
	if (rv != BCM_E_NONE){
		print_err("sw_acl_init(): %s (%d)", bcm_errmsg(rv), rv);
		return RT_ERR;
	}

	
	return rv;
}

int sw_acl_cmd_init()
{
	int unit = 0;
	int rv = 0;
	
	rv = bcm_field_init(unit);
	if (rv != BCM_E_NONE){
		print_err("Error, %s (%d)", bcm_errmsg(rv), rv);
		return RT_ERR;
	}
	return 0;
}

int sw_acl_cmd_qset_add(int type)
{
	int unit = 0;
	int rv = 0;

	bcm_field_qset_t qset;
	
	BCM_FIELD_QSET_INIT(qset);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyEtherType);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyIpProtocol);
	
	PRINT_LOG(PRINT_VAL, "cmd acl qset init done... ");
	return rv;

}

int sw_acl_cmd_create_group_entry(bcm_field_group_t fp_group, bcm_field_entry_t fp_entry)
{
	int unit = 0;
	int rv = 0;
	//bcm_field_group_t fp_group;
	bcm_field_qset_t qset;
	rv = bcm_field_group_create(unit, qset, BCM_FIELD_GROUP_PRIO_ANY, &fp_group);
	if (rv != BCM_E_NONE){
		print_err("bcm_field_group_create(): %s (%d)", bcm_errmsg(rv), rv);
		return RT_ERR;
	}
	PRINT_LOG(PRINT_VAL,"rv=%d, fp_group=%d", rv, fp_group);
	
	//bcm_field_entry_t fp_entry;
	rv = bcm_field_entry_create(unit, fp_group, &fp_entry);	
	if (rv != BCM_E_NONE){
		print_err("bcm_field_entry_create(): %s (%d)", bcm_errmsg(rv), rv);
		return RT_ERR;
	}
	PRINT_LOG(PRINT_VAL,"rv=%d, fp_group=%d, fp_entry=%d", rv, fp_group, fp_entry);
	
	return rv;
}

int sw_acl_cmd_qualify_conf(bcm_field_entry_t entry_idx, int type_idx, uint16 data, uint16 mask)
{

	int unit = 0;
	int rv = 0;
	//_field_entry_t * * f_ent;
	
	PRINT_LOG(PRINT_VAL,"entry_idx[%d] data[0x%x] mask[0x%x]", entry_idx, data, mask);
	//_bcm_field_entry_get_by_id(unit, entry_idx, f_ent);

	rv = bcm_field_qualify_EtherType(unit, entry_idx, 0x0800, 0xffff);
	if (rv != BCM_E_NONE){
		print_err("bcm_field_qualify_EtherType(): %s (%d)", bcm_errmsg(rv), rv);
		return RT_ERR;
	}
	
	PRINT_LOG(PRINT_VAL,"bcm_field_qualify_EtherType() rv=%d", rv);

	rv = bcm_field_qualify_IpProtocol(unit, entry_idx, 0xfb, 0xff);
	if (rv != BCM_E_NONE){
		print_err("bcm_field_qualify_IpProtocol(): %s (%d)", bcm_errmsg(rv), rv);
		return RT_ERR;
	}
	
	PRINT_LOG(PRINT_VAL, "bcm_field_qualify_IpProtocol() rv=%d", rv);
	
	return rv;

}


int sw_acl_cmd_action_add(bcm_field_entry_t entry_idx, int ac_type, uint32 param0, uint32 param1)
{

	int unit = 0;
	int rv = 0;

	rv = bcm_field_action_add(unit, entry_idx, ac_type, param0, param1);	
	if (rv != BCM_E_NONE){
		print_err("bcm_field_action_add(): %s (%d)", bcm_errmsg(rv), rv);
		return RT_ERR;
	}
	
	return rv;
}



int sw_acl_cmd_field_entry_install(bcm_field_entry_t entry)
{
	int unit = 0;
	int rv = 0;

	rv = bcm_field_entry_install(unit, entry); 
	if (rv != BCM_E_NONE){
		print_err("bcm_field_entry_install(): %s (%d)", bcm_errmsg(rv), rv);
		return RT_ERR;
	}
	
	return rv;
}



//int sw_acl_cmd_field_group_entry_del(sw_acl_config_msg *acl_msg)
int sw_acl_cmd_field_group_entry_del(bcm_field_group_t group,	bcm_field_entry_t entry)

{
	int unit = 0;
	int rv = 0;

	//bcm_field_action_remove(int unit, bcm_field_entry_t entry, bcm_field_action_t action)
	#if 0
	rv = bcm_field_action_remove_all(unit, entry);	
	if (rv != BCM_E_NONE){
		print_err("bcm_field_action_remove_all(): %s (%d)", bcm_errmsg(rv), rv);
		return RT_ERR;
	}
	#endif
	rv = bcm_field_action_delete(unit, entry, 29, 0, 3);	
	if (rv != BCM_E_NONE){
		print_err("bcm_field_action_delete(): %s (%d)", bcm_errmsg(rv), rv);
		return RT_ERR;
	}
	
	rv = bcm_field_entry_remove(unit, entry);
	if (rv != BCM_E_NONE){
		print_err("bcm_field_entry_remove(): %s (%d)", bcm_errmsg(rv), rv);
		return RT_ERR;
	}

	rv = bcm_field_entry_destroy(unit, entry);
	if (rv != BCM_E_NONE){
		print_err("bcm_field_entry_destroy(): %s (%d)", bcm_errmsg(rv), rv);
		return RT_ERR;
	}

	rv = bcm_field_group_remove(unit, group);	
	if (rv != BCM_E_NONE){
		print_err("bcm_field_group_remove(): %s (%d)", bcm_errmsg(rv), rv);
		return RT_ERR;
	}

	rv = bcm_field_group_destroy(unit, group); 
	if (rv != BCM_E_NONE){
		print_err("bcm_field_group_destroy(): %s (%d)", bcm_errmsg(rv), rv);
		return RT_ERR;
	}




	return rv;

}

int sw_acl_cmd_field_group_get(bcm_field_group_t gid
	, char *qset_str)
{
	int unit = 0;
	int rv = 0;
	bcm_field_qset_t qset;
			
	rv = bcm_field_group_get(unit, gid, &qset);
	if (rv != BCM_E_NONE){
		print_err("bcm_field_group_get(): %s (%d)", bcm_errmsg(rv), rv);
		return RT_ERR;
	}

	memcpy(qset_str, (char *)(&qset), sizeof(bcm_field_qset_t));
	
	return RT_OK;
}




int sw_acl_cmd_field_action_get(bcm_field_entry_t entry_idx, bcm_field_action_t action_idx, uint32 *p0, uint32 *p1)
{

	int unit = 0;
	int rv = 0;

	uint32 param0 = 0; 
	uint32 param1 = 0;
	
	rv = bcm_field_action_get(unit, entry_idx, action_idx, &param0, &param1);
	if (rv != BCM_E_NONE){
		print_err("bcm_field_action_get(): %s (%d)", bcm_errmsg(rv), rv);
		return RT_ERR;
	}
	
	*p0 = param0;
	*p1 = param1;

	return rv;
}







int g_qual_id;
bcm_field_qset_t *g_qset;
bcm_udf_id_t udf_id = 1000;


ts_mem_stat g_mem_stat[TS_MODLE_MAX_NUM];

char *ts_vos_strdup (const char *strSource)
{
	void *result;

	result = (char *)strdup(strSource);
	return (char *)result;
}
void ts_mem_stat_init()
{
	int i;
    
	for(i=0; i<TS_MODLE_MAX_NUM; i++){
		g_mem_stat[i].mem_module = TS_MODULE_SYSTEM+i;
        g_mem_stat[i].mem_alloc = 0;
    }
}
/* Increment allocation counter. */
void ts_alloc_inc (int module)
{
	int i;
    PRINT_LOG(PRINT_VAL, "module=%d", module);   
    
	for(i=0; i<TS_MODLE_MAX_NUM; i++){
        if(module == g_mem_stat[i].mem_module){
			g_mem_stat[i].mem_alloc++;
            return;
        }
    }

    print_err("unkown module[0x%x] alloc memory", module);   
    return;
}

/* Decrement allocation counter. */
static void ts_alloc_dec (int module, void *ptr)
{
	int i;
    
	for(i=0; i<TS_MODLE_MAX_NUM; i++){
        if(module == g_mem_stat[i].mem_module){
            if(g_mem_stat[i].mem_alloc>0){
				g_mem_stat[i].mem_alloc--;
            }else{
                printf("the module[0x%x] free too many pointer[%p]", module, ptr);
            }
            return;
        }
    }
    
    printf("module[0x%x] free unknown pointer[%p]", module, ptr);
    
    return;
}

/* Fatal memory allocation error occured. */
static void ts_mem_error (const char *fname, int module_id, size_t size)
{
  fprintf (stderr, "Error! %s : can't allocate memory for `0x%lx' size %d", 
	    fname, module_id, (int)size);
  //abort();
}

/* Memory allocation. */
void *ts_malloc (int module, size_t size)
{
	void *memory;

	memory = malloc (size);

	if (memory == NULL)
		ts_mem_error ("malloc", module, size);


	ts_alloc_inc(module);

	return memory;
}

/* Memory allocation with num * size with cleared. */
void *ts_calloc (int module, size_t size)
{
	void *memory;


	memory = calloc (1, size);

	if (memory == NULL)
		ts_mem_error ("calloc", module, size);

	ts_alloc_inc(module);

	return memory;
}

/* Memory reallocation. */
void *ts_realloc (int module, void *ptr, size_t size)
{
	void *memory;

	memory = realloc (ptr, size);
	if (memory == NULL)
	    ts_mem_error("realloc", module, size);
    
	return memory;
}

/* Memory free. */
void ts_free (int module, void *ptr)
{
	if(NULL != ptr)
	{
		ts_alloc_dec (module, ptr);
		free (ptr);
	}
    else
	{
		printf("Error, bad pointer, 0x%lx %p", module, ptr);
	}
}

/* String duplication. */
char *ts_strdup (int module, const char *str)
{
	void *dup;

	dup = (void *)ts_vos_strdup(str);
	if (dup == NULL){
		ts_mem_error ("strdup", module, strlen (str));
	}
    
	ts_alloc_inc (module);
	return dup;
}


extern char *policermode_text[];
/*
const char *policermode_text[] = {"SrTcm", "Committed", "Invalid", "TrTcm",
	"TrTcmDs", "Green", "PassThrough", "SrTcmModified", "CoupledTrTcmDs",
	"Invalid", "Invalid", "Invalid", "SrTcmTsn", NULL};
*/

#define ACL_GROUP_MAX 16
#define ACL_ENTRY_MAX 256

int g_acl_group[ACL_GROUP_MAX] = {0};
int g_acl_entry[ACL_ENTRY_MAX] = {0};


struct acl_group_entry_count g_acl_group_id;
struct acl_time_range_entry g_acl_time_range[MAX_ACL_TIME_RANGE];

extern struct acl_entry g_acl_array[MAX_ACL_NUM_ID];
struct packet_filter_entry g_packet_filter_acl_array[MAX_PACKET_FILTER_NUM];

const unsigned short g_brcm_phy_num_map[ACL_MAX_PORT_NUM]
									= {	1, 2, 3, 4,
										  5, 6, 7, 8,
									   25, 35, 36, 37,
									   26, 38, 39, 40,
									   27, 32, 33, 34,
									   28, 30};

const char *g_brcm_pannel_order_port[ACL_MAX_PORT_NUM] = 
									{"PON01", "PON02", "PON03", "PON04",
									 "PON05", "PON06", "PON07", "PON08",
									 "PON09", "PON10", "PON11", "PON12",
									 "PON13", "PON14", "PON15", "PON16",
									 "GE01",  "GE02",  "GE03",  "GE04",
									 "XE01",  "XE02"};

const char *g_brcm_init_port[ACL_MAX_PORT_NUM] = 
    										{"ge0", "ge1", "ge2", "ge3",
											 "ge4", "ge5", "ge6", "ge7",
											 "ge8", "ge9", "ge14", "ge15",
											 "ge16", "ge17", "ge18", "ge19",
										     "ge10", "ge11", "ge12", "ge13",
										     "xe0", "xe1"};



int g_ts_frame_max[ACL_MAX_PORT_NUM] = {1600, 1600, 1600, 1600,
										 1600, 1600, 1600, 1600,
										 1600, 1600, 1600, 1600,
										 1600, 1600, 1600, 1600,
										 1600, 1600, 1600, 1600,
										 1600, 1600};
unsigned int g_brcm_pvid[ACL_MAX_PORT_NUM] 
    		= { 1,1,1,1,
    			1,1,1,1,
    		    1,1,1,1,
    		    1,1,1,1,
    		    1,1,1,1,
    		    1,1};

int switch_get_phy_convert_by_port(unsigned int port, char * converted)
{
	int i;
	for(i = 0; i < ACL_MAX_PORT_NUM; i++){
		if(port == g_brcm_phy_num_map[i]){
			strcpy(converted, g_brcm_init_port[i]);
			break;
		}
	}

	return RT_OK;

}

int switch_get_port_phy_num_by_id(unsigned short id)
{
	return g_brcm_phy_num_map[id];
	return RT_OK;
}


int switch_get_port_convert_by_port(unsigned int port, char * converted)
{
	int i;
	for(i = 0; i < ACL_MAX_PORT_NUM; i++){
		if(port == g_brcm_phy_num_map[i]){
			strcpy(converted, g_brcm_pannel_order_port[i]);
			break;
		}
	}
	return RT_OK;

}

int switch_parse_pbm_to_port(unsigned int temp, char *order)
{
   
   unsigned int i, d, data = temp;
   //char st[20];
   char convert[ACL_SW_MAX_LENGTH_STRING];
   char buffer[ACL_SW_MAX_LENGTH_STRING*32]; 

   if (NULL == order)
	   return 0;
   
   if (temp == 0) {
	   strcpy(order, "none");
	   return 0;
   }
   memset(buffer, 0, sizeof(buffer));
   strcpy(buffer, " ");

   for(i = 0; i < ACL_MAX_SWITCH_PORT_ID; i++){
	   if(data == 0)
		   break;
	   
	   d = data & 0x01;
	   data >>= 0x1;
	   if(d>0){
		   //if((i<11 && i>6)||(i>11 && i<16)||(i>23 && i<33)){
		   //printf("port = %s num = %d ", convert, i+1);
			   switch_get_port_convert_by_port(i+1, convert);
			   
			   strcat(buffer, convert);
			   strcat(buffer, " ");
		   //}
	   }
   }

   strcpy(order, buffer);
   
   if(strlen(order) < 1) {
	   strcpy(order, "none");
   }


   PRINT_LOG(PRINT_VAL, "order=%s", order);

   return 0;
   
}

//struct acl_entry g_acl_array[MAX_ACL_NUM_ID];

int sw_acl_get_group_id(int acl_id)
{
	int group_id = -1;
	
	if((MIN_ACL_BASE_NUM_ID <= acl_id  ) && ( MAX_ACL_BASE_NUM_ID >= acl_id))
		group_id = sw_core_acl_base_ip_group_get();
	else if((MIN_ACL_ADV_NUM_ID <= acl_id	) && ( MAX_ACL_ADV_NUM_ID >= acl_id))
		group_id = sw_core_acl_adv_ip_group_get();
	else if((MIN_ACL_LINK_NUM_ID <= acl_id  ) && ( MAX_ACL_LINK_NUM_ID >= acl_id))
		group_id = sw_core_acl_adv_ip_group_get();
	else if((MIN_ACL_USER_NUM_ID <= acl_id  ) && ( MAX_ACL_USER_NUM_ID >= acl_id))
		group_id = sw_core_acl_user_group_get();
	else{
		print_err("==>[Error] acl_id = %d, out of range!", acl_id);
		group_id = -1;
	}

	return group_id;
}

int switch_acl_get_id_by_index(
	int acl_index, int *acl_id)
{
	*acl_id = g_acl_array[acl_index-1].acl_id;
	PRINT_LOG(PRINT_VAL, "acl_id=%d acl_id=%d", g_acl_array[acl_index-1].acl_id, *acl_id);
	return RT_OK;
}

int switch_acl_set_id_via_index(
	int acl_index, int acl_id)
{
	int gid = 0;

	if(acl_id >= MIN_ACL_USER_NUM_ID && acl_id <= MAX_ACL_USER_NUM_ID)
	{
		print_warn("==>[Warning] acl_id = %d, not support!", acl_id);
		return -75;
	}
	
	if(acl_id > 0)
	{
		gid = sw_acl_get_group_id(acl_id);
		if(gid < 0)
		{
			print_err("==> acl_id = %d!", acl_id);
			return RT_ERR;
		}
	}

	g_acl_array[acl_index-1].acl_gp_id = gid;
	g_acl_array[acl_index-1].acl_id = acl_id;
	PRINT_LOG(PRINT_VAL, "acl_id=%d acl_id=%d", g_acl_array[acl_index-1].acl_id, acl_id);
    return RT_OK;
}

int switch_acl_time_range_get_id_by_index(
	int acl_index, int *time_range_id)
{

	*time_range_id = g_acl_time_range[acl_index-1].time_range_id;

	return RT_OK;
}

int switch_acl_time_range_set_id_via_index(
	int acl_index, int time_range_id)
{
	g_acl_time_range[acl_index-1].time_range_id = time_range_id;

    return RT_OK;
}

int switch_acl_time_range_get_pointer_null_by_index(
	int acl_index, int *time_pointer)
{
#if 0	
	if(NULL != g_acl_time_range[acl_index-1].time_pointer)
		*time_pointer = TRUE;
	else
		*time_pointer = FALSE;
#endif

	if(TIME_RANGE_ORIGIN_NUM_ID != g_acl_time_range[acl_index-1].time_range_id)
		*time_pointer = TRUE;
	else
		*time_pointer = FALSE;
	
	return RT_OK;
}

#if 1 /**add by witter #20180920*/
// set time range entry
int switch_time_range_set_entry_via_idx(sw_acl_config_msg *msg)
{

	int time_idx;
	
	if(NULL == msg || (msg->rsv) < 1)
		return RT_ERR_PARAM;

#if 0
	time_idx = time_range_id - 1;

	
	printf("%s[%d]. time_range_id=%d \n",__func__,__LINE__, time_range_id);
	


	entry = (acl_time_from_to_entry_t *)pAclTime;
	printf("%s[%d]. p1=%p, p2=%p \n",__func__,__LINE__, entry, pAclTime);
	printf("%s[%d]. entry year=%d \n",__func__,__LINE__, entry->time_start_minute);


	if(NULL != g_acl_time_range[time_idx].time_pointer){
		struct acl_time_from_to_entry *entry_temp = NULL;
		entry_temp = (acl_time_from_to_entry_t *)g_acl_time_range[time_idx].time_pointer;

		entry_temp->time_period_day = entry->time_period_day;

		entry_temp->time_start_year = entry->time_start_year;
		entry_temp->time_start_month = entry->time_start_month;
		entry_temp->time_start_day = entry->time_start_day;
		entry_temp->time_start_hour = entry->time_start_hour;
		entry_temp->time_start_minute = entry->time_start_minute;
		entry_temp->time_start_second = entry->time_start_second;

		
		entry_temp->time_stop_year = entry->time_stop_year;
		entry_temp->time_stop_month = entry->time_stop_month;
		entry_temp->time_stop_day = entry->time_stop_day;
		entry_temp->time_stop_hour = entry->time_stop_hour;
		entry_temp->time_stop_minute = entry->time_stop_minute;
		entry_temp->time_stop_second = entry->time_stop_second;

		printf("%s[%d]. p1=%p, p2=%p \n",__func__,__LINE__, entry_temp, g_acl_time_range[time_idx].time_pointer);

	}else{
		struct acl_time_from_to_entry entry_temp;
		memset(&entry_temp, 0x00, sizeof(acl_time_from_to_entry_t));
		
		entry_temp.time_period_day = entry->time_period_day;

		entry_temp.time_start_year = entry->time_start_year;
		entry_temp.time_start_month = entry->time_start_month;
		entry_temp.time_start_day = entry->time_start_day;
		entry_temp.time_start_hour = entry->time_start_hour;
		entry_temp.time_start_minute = entry->time_start_minute;
		entry_temp.time_start_second = entry->time_start_second;

		
		entry_temp.time_stop_year = entry->time_stop_year;
		entry_temp.time_stop_month = entry->time_stop_month;
		entry_temp.time_stop_day = entry->time_stop_day;
		entry_temp.time_stop_hour = entry->time_stop_hour;
		entry_temp.time_stop_minute = entry->time_stop_minute;
		entry_temp.time_stop_second = entry->time_stop_second;		

		g_acl_time_range[time_idx].time_pointer = &entry_temp;

		printf("%s[%d]. p1=%p, p2=%p \n",__func__,__LINE__, &entry_temp, g_acl_time_range[time_idx].time_pointer);
	}


	g_acl_time_range[time_idx].time_range_id = time_range_id;
#endif

	time_idx = msg->rsv - 1;

	memcpy(g_acl_time_range[time_idx].acl_time_range_pointer, (void *)msg->msg, sizeof(acl_time_from_to_entry_t)); 

	g_acl_time_range[time_idx].time_range_id = time_idx + 1;

#if 0
	acl_time_from_to_entry_t *entry = NULL;

	entry = (acl_advance_rule_src_ip_entry_t *)g_acl_time_range[time_idx].acl_time_range_pointer;
				

	printf("%s[%d]. start_year = %d \n",__func__,__LINE__, entry->time_start_year);
	printf("%s[%d]. start_mouth = %d \n",__func__,__LINE__, entry->time_start_month);
	printf("%s[%d]. start_day = %d \n",__func__,__LINE__, entry->time_start_day);
#endif

    return RT_OK;
}

int switch_time_range_set_entry_null_via_idx(
	int time_range_id)
{
	int time_idx;
	
	if(time_range_id < 1)
		return RT_ERR_PARAM;

	time_idx = time_range_id - 1;
#if 0	
	if(NULL != g_acl_time_range[time_idx].time_pointer){
		g_acl_time_range[time_idx].time_pointer = NULL;
	}
#endif

	memset(g_acl_time_range[time_idx].acl_time_range_pointer, 0x00, 26*sizeof(char));
	g_acl_time_range[time_idx].time_range_id = TIME_RANGE_ORIGIN_NUM_ID;

	return RT_OK;
}

int switch_time_range_get_pointer_null_by_idx(
	int time_range_id, int *time_pointer)
{

	if(time_range_id < 1)
		return RT_ERR_PARAM;
#if 0
	if(NULL != g_acl_time_range[time_range_id-1].time_pointer)
		*time_pointer = TRUE;
	else
		*time_pointer = FALSE;
#endif


	if(TIME_RANGE_ORIGIN_NUM_ID != g_acl_time_range[time_range_id-1].time_range_id)
		*time_pointer = TRUE;
	else
		*time_pointer = FALSE;

	return RT_OK;
}

int switch_acl_time_range_get_id_by_idx(
	int acl_index, int *time_range_id)
{

	*time_range_id = g_acl_array[acl_index-1].acl_time_range_id;

	return RT_OK;
}

int switch_acl_time_range_set_id_via_idx(
	int acl_index, int time_range_id)
{

	g_acl_array[acl_index-1].acl_time_range_id = time_range_id;

    return RT_OK;
}
	
#endif


int switch_acl_get_installed_flag_by_index(
	int acl_index, int *install_flag)
{
	
	*install_flag = g_acl_array[acl_index-1].install_flag;

	return RT_OK;
}

int switch_acl_set_installed_flag_via_index(
	int acl_index, char flag)
{
	g_acl_array[acl_index-1].install_flag = flag;

	return RT_OK;
}



int switch_acl_get_install_mode_by_index(
	int acl_index, int *acl_install_mode)
{
	*acl_install_mode = g_acl_array[acl_index-1].acl_install_mode;
	PRINT_LOG(PRINT_VAL, "acl_index=%d install_mode=%d", acl_index, *acl_install_mode);
	return RT_OK;
}
	
int switch_acl_set_install_mode_via_index(
		int acl_index, int install_mode)
{
	g_acl_array[acl_index-1].acl_install_mode = install_mode;
	PRINT_LOG(PRINT_VAL, "acl_index=%d install_mode=%d", acl_index, install_mode);
	return RT_OK;
}

int switch_acl_get_install_port_bit_by_index(
	int acl_index, int port, int *port_bit)
{

	*port_bit = GET_BIT(g_acl_array[acl_index-1].acl_port_install, port);

	PRINT_LOG(PRINT_VAL, "acl_index=%d port=%d port_bit=%d", acl_index, port, *port_bit);
	return RT_OK;
}

int switch_acl_set_install_port_bit_via_index(
	int acl_index, int port)
{
	int rv = 0;
	int eid;
	int rule_id;
	int port_id;
	int install_port = 0;
	bcm_port_t bcm_port;
	bcm_pbmp_t	InPorts_data;
	bcm_pbmp_t  InPorts_mask;

	install_port = SET_BIT(g_acl_array[acl_index-1].acl_port_install, port);
	
    BCM_PBMP_CLEAR(InPorts_mask);
    BCM_PBMP_NEGATE(InPorts_mask, InPorts_mask);
    BCM_PBMP_CLEAR(InPorts_data);

	ForeachAllPort(port_id)
	{
		if(GET_BIT(install_port, port_id))
		{
			bcm_port = if_panel_to_sw(port_id);
			BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
		}
	}
	
	for(rule_id = 0; rule_id < MAX_ACL_RULE_LIST; rule_id++)
	{
		eid = g_acl_array[acl_index - 1].acl_rule[rule_id].acl_rule_entry_id;
		if(eid <= 0) continue;

		rv = bcm_field_qualify_InPorts(0, eid, InPorts_data, InPorts_mask);
		if(rv != 0){
			fprintf(stderr,"==>%s():[Error] qualify_InPorts fail, rv = %d!\r\n", __func__, rv);
			return rv;
		}

	    rv = bcm_field_entry_install(0, eid);
	    if(rv != 0){
	        print_err("==>[Error] entry_install fail, rv = %d!\r\n", rv);
	        return rv;
	    }

	}
	
	g_acl_array[acl_index - 1].acl_port_install = install_port;
	
	return RT_OK;
}

int switch_acl_get_install_port_num_by_index(
	int acl_index, int *port_install)
{
	*port_install = g_acl_array[acl_index-1].acl_port_install;
	return RT_OK;
}

int switch_acl_set_install_port_num_via_index(
	int acl_index, int port_install)
{
	g_acl_array[acl_index-1].acl_port_install = port_install;

	return RT_OK;
}

int switch_acl_check_port_install(
	int acl_index, int *port_install)
{
	int port_num;
	if (0 == switch_acl_get_install_port_num_by_index(acl_index, &port_num)){
		*port_install = port_num;
	}else{
		*port_install = 0;
	}
	
	return RT_OK;
}


int switch_get_id_by_port(unsigned int port)
{
	int i = 0;	
	
	for(i = 0; i < ACL_MAX_PORT_NUM; i++){
		if(port == g_brcm_phy_num_map[i])			
			return i;
	}
	
	return RT_OK;
}

int switch_acl_cos_check_install_mode(
	int acl_index, int *install_mode)
{
	
	if (ACL_QOS_COS_MODE == g_acl_array[acl_index - 1].acl_install_mode){
		*install_mode = TRUE;
	}else{
		*install_mode = FALSE;
	}
	return RT_OK;
}

int switch_acl_get_ratelimit_rate_by_index(
	int acl_index, int *rate)
{
	*rate = g_acl_array[acl_index-1].RateLimit.rate;
	return RT_OK;
}	
	
int switch_acl_set_ratelimit_rate_via_index(
	int acl_index, unsigned int ratelimit_rate,sw_acl_config_msg *msg)
{
	g_acl_array[acl_index-1].RateLimit.rate = ratelimit_rate;
	g_acl_array[acl_index-1].RateLimit.pir = msg->pir;
	g_acl_array[acl_index-1].RateLimit.pbs = msg->pbs;
	g_acl_array[acl_index-1].RateLimit.cbs = msg->cbs;
	g_acl_array[acl_index-1].RateLimit.cir = msg->cir;
	g_acl_array[acl_index-1].RateLimit.conform_action = msg->conform_action;
	g_acl_array[acl_index-1].RateLimit.exceed_action = msg->exceed_action;
	g_acl_array[acl_index-1].RateLimit.violate_action = msg->violate_action;
	g_acl_array[acl_index-1].RateLimit.conform_dscp = msg->conform_dscp;
	g_acl_array[acl_index-1].RateLimit.exceed_dscp = msg->exceed_dscp;
	g_acl_array[acl_index-1].RateLimit.violate_dscp = msg->violate_dscp;

	return 0;
}

int switch_acl_get_ratelimit_burst_by_index(
	int acl_index, int *ratelimit_burst)
{
	*ratelimit_burst = g_acl_array[acl_index-1].RateLimit.burst;
	return RT_OK;
}	

int switch_acl_set_ratelimit_burst_via_index(
	int acl_index, int ratelimit_burst)
{
	g_acl_array[acl_index-1].RateLimit.burst = ratelimit_burst;

	return RT_OK;
}

int switch_acl_outvlan_check_install_mode(
	int aclID, int *mode)
{
	if (ACL_QOS_OUTERVLAN_MODE == g_acl_array[aclID - 1].acl_install_mode){
		*mode = TRUE;
	}else{
		*mode = FALSE;
	}

	return RT_OK;
}
int switch_acl_get_outer_vlan_by_index(
	int acl_index, int *vlanid)
{
	*vlanid = g_acl_array[acl_index - 1].vlanatt.vlanid;
	return RT_OK;
}

	
int switch_acl_set_outer_vlan_via_index(
	int acl_index, int vlan_id)
{
	g_acl_array[acl_index - 1].vlanatt.vlanid = vlan_id;

	return RT_OK;
}
	
/*	fp meter setc 10 100 10   <eid> [<rate>] [<burst>]*/ 
int broadcom_fp_setc_meter_set(unsigned int eid, unsigned long rate, unsigned long burst)
{
	int rv = 0;
	int unit = 0;
	bcm_field_entry_t fp_entry;
	bcm_port_t port; 
	uint32 kbits_sec; 
	uint32 kbits_burst;

	//	fp_entry = eid & 0xff;
	fp_entry = eid;
	kbits_sec = rate;
	kbits_burst = burst;


	if (rv != 0)
		return RT_ERR;
	else 
		return RT_OK;

}
	
int switch_acl_reconfig_ratelimit(
 	int aclID, unsigned long rate, unsigned long burst)
{
	int i;
	int rv;
	unsigned int eid;

	for (i = 0; i < MAX_ACL_RULE_LIST; i++) {  /*action add*/
		
		if ((ACL_RULE_INDEX_ORIG 
			!= g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_index)
			&& (NULL != g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer))
		{
            eid = switch_get_entry_id(aclID, i+1);     
            if (eid != 0 && switch_acl_check_action_not_none(aclID, i+1))
            {
    			rv = broadcom_fp_setc_meter_set(eid, rate, burst);
    			if (rv != 0) {
    				print_err(" ratelimit reconfig failed. (%d) ", rv);
    				return RT_ERR;
    			}

    			rv = broadcom_fp_rule_install(eid);
    			if (rv != 0) {
    				print_err(" ratelimit reinstall failed. (%d) ", rv);
    				return RT_ERR;
    			}
            }

		}
	}

	return RT_OK;
		
}


int switch_acl_get_qos_cos_by_index(
	int acl_index, int *acl_qos_cos)
{
	*acl_qos_cos = g_acl_array[acl_index-1].acl_qos.acl_qos_cos;
	return RT_OK;
}

int switch_acl_set_qos_cos_via_index(
	int acl_index, unsigned short acl_qos_cos)
{

	g_acl_array[acl_index-1].acl_qos.acl_qos_cos = acl_qos_cos;

	return RT_OK;
}

int broadcom_fp_action_newcosq_del(uint32 eID, unsigned short cosq)
{
	int rv;
	int unit = 0;
	bcm_field_entry_t fp_entry;
	bcm_field_action_t fp_action;
	uint32 param0;
	uint32 param1;
	
//	fp_entry 	= eID & 0xff;
	fp_entry = eID;
	fp_action	= bcmFieldActionCosQNew;
	PRINT_LOG(PRINT_VAL, "fp_entry=%d fp_action=%d", fp_entry, fp_action);
	rv = bcm_field_action_remove(unit, fp_entry, fp_action);
    CHECK_BCM_RETURN_VALUE(rv)


	
	param0 = cosq;
	param1 = 0;
	rv = bcm_field_action_delete(unit, fp_entry, fp_action, param0, param1);
    CHECK_BCM_RETURN_VALUE(rv)
	
	return RT_OK;
	
}

int switch_acl_reconfig_action(unsigned int aclID, unsigned short cosq)
{
	/*the first setp is to delete the init action*/
	/*the second step is create new action*/
	int i;
	int rv;
	unsigned int eid;

	for (i = 0; i < MAX_ACL_RULE_LIST; i++) {  /*action add*/
		
		if ((ACL_RULE_INDEX_ORIG 
			!= g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_index)
			&& (NULL != g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer))
		{
            eid = switch_get_entry_id(aclID, i+1);     
            if (eid != 0 && switch_acl_check_action_not_none(aclID, i+1))
            {          
    			rv = broadcom_fp_action_newcosq_del(eid, cosq);
    			if (rv != 0) {
    				print_err(" action delete failed !");
    				return RT_ERR;
    			}

    			rv = broadcom_fp_action_newcosq(eid, cosq);
    			if (rv != 0) {
    				print_err(" action reconfig failed !");
    				return RT_ERR;
    			}

    			rv = broadcom_fp_rule_install(eid);
    			if (rv != 0) {
    				print_err(" action reinstall failed !");
    				return RT_ERR;
    			}
            }
		}
	}

	return 0;
		
}

int switch_acl_get_qos_dscp_by_index(
	int acl_index, int *acl_qos_dscp)
{

	*acl_qos_dscp = g_acl_array[acl_index-1].acl_qos.acl_qos_dscp;

	return RT_OK;
}

int switch_acl_set_qos_dscp_via_index(
	int acl_index, int acl_qos_dscp)
{

	g_acl_array[acl_index-1].acl_qos.acl_qos_dscp = acl_qos_dscp;

	return RT_OK;
}

	
int broadcom_fp_action_add_dscp(
	int eID, int acl_qos_dscp)
{
	int rv;
	int unit = 0;
	bcm_field_entry_t	fp_entry; 
	bcm_field_action_t	action;
	uint32				param0;
	uint32				param1;
	
//	fp_entry	= eID & 0xff;
	fp_entry	= eID;
	action	= bcmFieldActionDscpNew;
	param0	= acl_qos_dscp;
	param1	= 0;
	rv = bcm_field_action_add(unit, fp_entry, action, param0, param1);
    CHECK_BCM_RETURN_VALUE(rv)


	return 0;
	
}

int switch_acl_reconfig_action_dscp(
	int aclID, int acl_qos_dscp)
{
	int i;
	int rv;
	unsigned int eid;

	for (i = 0; i < MAX_ACL_RULE_LIST; i++) {  
		/*action add*/
		if ((ACL_RULE_INDEX_ORIG 
			!= g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_index)
			&& (NULL != g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer))
		{
            eid = switch_get_entry_id(aclID, i+1);     
            if (eid != 0 && switch_acl_check_action_not_none(aclID, i+1))
            { 
    			rv = broadcom_fp_action_add_dscp(eid, acl_qos_dscp);
    			if (rv != 0) {
    				print_err(" DSCP reconfig failed. (%d) ", rv);
    				return RT_ERR;
    			}

    			rv = broadcom_fp_rule_install(eid);
    			if (rv != 0) {
    				print_err(" DSCP reinstall failed. (%d) ", rv);
    				return RT_ERR;
    			}
            }

		}
	}

	return RT_OK;
		
}
	

int switch_acl_get_qos_ipprecedence_by_index(
	int acl_index, int *acl_qos_ipprecedence)
{

	*acl_qos_ipprecedence = g_acl_array[acl_index-1].acl_qos.acl_qos_ipprecedence;

	return RT_OK;
}

int switch_acl_set_qos_ipprecedence_via_index(
	int acl_index, int acl_qos_ipprecedence)
{

	g_acl_array[acl_index-1].acl_qos.acl_qos_ipprecedence = acl_qos_ipprecedence;

	return RT_OK;
}

int broadcom_fp_action_add_ippre(
	int eID, int acl_qos_ipprecedence)
{
	int rv;
	int unit = 0;
	bcm_field_entry_t	fp_entry; 
	bcm_field_action_t	action;
	uint32				param0;
	uint32				param1;
	
//	fp_entry	= eID & 0xff;
	fp_entry	= eID;
	action	= bcmFieldActionGpTosPrecedenceNew;
	param0	= acl_qos_ipprecedence;
	param1	= 0;
	rv = bcm_field_action_add(unit, fp_entry, action, param0, param1);
    CHECK_BCM_RETURN_VALUE(rv)


	return 0;
	
}

int switch_acl_reconfig_action_ippre(
	int aclID, int acl_qos_ipprecedence)
{
	int i;
	int rv;
	unsigned int eid;

	for (i = 0; i < MAX_ACL_RULE_LIST; i++) {  
		/*action add*/
		if ((ACL_RULE_INDEX_ORIG 
			!= g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_index)
			&& (NULL != g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer))
		{
            eid = switch_get_entry_id(aclID, i+1);     
            if (eid != 0 && switch_acl_check_action_not_none(aclID, i+1))
            {  
    			rv = broadcom_fp_action_add_ippre(eid, acl_qos_ipprecedence);
    			if (rv != 0) {
    				print_err(" IPPrecedence reconfig failed. (%d) ", rv);
    				return RT_ERR;
    			}

    			rv = broadcom_fp_rule_install(eid);
    			if (rv != 0) {
    				print_err(" IPPrecedence reinstall failed. (%d) ", rv);
    				return RT_ERR;
    			}
            }
		}
	}

	return RT_OK;
		
}
	

int switch_acl_get_qos_redirect_by_index(
	int acl_index, int *acl_qos_redirect)
{
	*acl_qos_redirect = g_acl_array[acl_index-1].acl_qos.acl_qos_redirect;

	return RT_OK;
}


int switch_acl_set_qos_redirect_via_index(
	int acl_index, int acl_qos_redirect)
{
	g_acl_array[acl_index-1].acl_qos.acl_qos_redirect = acl_qos_redirect;
	PRINT_LOG(PRINT_VAL, "usRedirect=0x%x", acl_qos_redirect);
	return RT_OK;
}

int broadcom_fp_action_add_redirect(
	int eID, int acl_qos_redirect)
{
	int rv;
	int unit = 0;
	bcm_field_entry_t	fp_entry; 
	bcm_field_action_t	action;
	uint32				param0;
	uint32				param1;
	bcm_pbmp_t	RedirectPbmp_data;
    int         redirectport;
    
//	fp_entry	= eID & 0xff;
#if 0
	fp_entry	= eID;
	action	= bcmFieldActionRedirectPort;
	param0	= 0;
	param1	= acl_qos_redirect;
	rv = bcm_field_action_add(unit, fp_entry, action, param0, param1);
    CHECK_BCM_RETURN_VALUE(rv)
#endif
    
	fp_entry  = eID;
	action	= bcmFieldActionRedirectPbmp;

	redirectport = if_panel_to_sw(acl_qos_redirect);    
    PRINT_LOG(PRINT_VAL, "redirectport = %d, acl_qos_redirect = %d", redirectport, acl_qos_redirect);
    
    BCM_PBMP_CLEAR(RedirectPbmp_data);    
	BCM_PBMP_PORT_ADD(RedirectPbmp_data, redirectport);    

        
    rv = bcm_field_action_ports_add(0, fp_entry, action, RedirectPbmp_data);
    CHECK_BCM_RETURN_VALUE(rv)
        
	return 0;
	
}

int switch_acl_reconfig_action_redirect(
	int aclID, int acl_qos_redirect)
{
	int i;
	int rv;
	unsigned int eid;

	for (i = 0; i < MAX_ACL_RULE_LIST; i++) {  
		/*action add*/
		if ((ACL_RULE_INDEX_ORIG 
			!= g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_index)
			&& (NULL != g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer))
		{
            eid = switch_get_entry_id(aclID, i+1);     
            if (eid != 0 && switch_acl_check_action_not_none(aclID, i+1))
            { 
    			rv = broadcom_fp_action_add_redirect(eid, acl_qos_redirect);
    			if (rv != 0) {
    				print_err(" redirect reconfig failed. (%d) ", rv);
    				return RT_ERR;
    			}

    			rv = broadcom_fp_rule_install(eid);
    			if (rv != 0) {
    				print_err(" redirect reinstall failed. (%d) ", rv);
    				return RT_ERR;
    			}
            }

		}
	}

	return RT_OK;
		
}

int switch_acl_get_qos_mirror_by_index(
	int acl_index, int *acl_qos_mirror)
{
	*acl_qos_mirror = g_acl_array[acl_index - 1].acl_qos.acl_qos_mirror;

	return RT_OK;
}
	


int switch_acl_set_qos_mirror_via_index(
	int acl_index, int acl_qos_mirror)
{
	g_acl_array[acl_index - 1].acl_qos.acl_qos_mirror = acl_qos_mirror;

	return RT_OK;
}

int broadcom_fp_action_add_mirror(
	int eID, int acl_qos_mirror)
{
	int rv;
	int unit = 0;
	bcm_field_entry_t	fp_entry; 
	bcm_field_action_t	action;
	uint32				param0;
	uint32				param1;
	int     mirroredport;

	fp_entry	= eID;
    mirroredport = if_panel_to_sw(acl_qos_mirror);    
    PRINT_LOG(PRINT_VAL, "mirroredport = %d, acl_qos_mirror = %d", mirroredport, acl_qos_mirror);
    
    action  = bcmFieldActionMirrorIngress;       
	rv = bcm_field_action_add(unit, fp_entry, action, 0, mirroredport);
    CHECK_BCM_RETURN_VALUE(rv)
        
    action  = bcmFieldActionMirrorEgress;       
	rv = bcm_field_action_add(unit, fp_entry, action, 0, mirroredport);    
    CHECK_BCM_RETURN_VALUE(rv)

	return 0;
	
}

int switch_acl_reconfig_action_mirror(
	int aclID, int acl_qos_mirror)
{
	int i;
	int rv;
	unsigned int eid;

	for (i = 0; i < MAX_ACL_RULE_LIST; i++) {  
		/*action add*/
		if ((ACL_RULE_INDEX_ORIG 
			!= g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_index)
			&& (NULL != g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer))
		{
            eid = switch_get_entry_id(aclID, i+1);     
            if (eid != 0 && switch_acl_check_action_not_none(aclID, i+1))
            {  
    			rv = broadcom_fp_action_add_mirror(eid, acl_qos_mirror);
    			if (rv != 0) {
    				print_err(" mirror reconfig failed. (%d) ", rv);
    				return RT_ERR;
    			}

    			rv = broadcom_fp_rule_install(eid);
    			if (rv != 0) {
    				print_err(" mirror reinstall failed. (%d) ", rv);
    				return RT_ERR;
    			}
            }
		}
	}

	return RT_OK;
		
}


int switch_acl_rule_get_id_by_index(
	int acl_index, int rule_index, int *rule_match_index)
{

	*rule_match_index = g_acl_array[acl_index - 1].acl_rule[rule_index-1].acl_rule_match_index;
	
	return 0;
}

int switch_acl_rule_set_id_via_index(
	unsigned int acl_index, unsigned int rule_index, unsigned int match_index)
{
	int rv = 0;
	int eid;

	switch(match_index)
	{
		case ACL_RULE_INDEX_ORIG:
			eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
			if(eid > 0)
			{
				rv = bcm_field_entry_destroy(0, eid);
				if(rv != 0){
					print_err("==>[Error] entry_destroy fail, rv = %d!\r\n", rv);
					return rv;
				}
			}
			g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id = 0;
			break;
		case ACL_RULE_INDEX_READY:
			rv = bcm_field_entry_create(0, g_acl_array[acl_index-1].acl_gp_id, &eid);
			if(rv != 0){
				print_err("==>[Error] entry_create fail, rv = %d!\r\n", rv);
				return rv;
			}
			rv = bcm_field_entry_prio_set(0, eid, 2);
			if(rv != 0){
				print_err("==>[Error] prio_set fail, rv = %d!\r\n", rv);
				//return rv;
			}
			g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id = eid;
			break;
		default:
			print_warn("==> match_index = %d", match_index);
			break;
	}

	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = match_index;
	
	return 0;
}	

int switch_acl_rule_return_pointer_by_index(
	int acl_index, int rule_index, int rulemode, void *rule_match_pointer)
{
	struct acl_advance_rule_tos_entry *pAclRuleTos = NULL;
	struct acl_advance_rule_src_port_entry *pAclRuleSrcPort = NULL;
	struct acl_advance_rule_src_ip_entry *pAclRuleSrcIP = NULL;
	struct acl_advance_rule_ip_protocol_entry	*pAclRuleIpPro = NULL;
	struct acl_advance_rule_ip_precedence_entry *pAclRuleIpPreced = NULL;
	struct acl_advance_rule_dst_ip_entry	*pAclRuleDstIp = NULL;
	struct acl_advance_rule_dst_port_entry	*pAclRuleDstPort = NULL;
	struct acl_advance_rule_dscp_entry	*pAclRuleDscp = NULL;
	struct acl_link_rule_vlan_entry *pAclRuleLinkVlan = NULL;
	struct acl_link_rule_src_mac_entry	*pAclRuleLinkSrcMac = NULL;
	struct acl_link_rule_dst_mac_entry	*pAclRuleLinkDstMac = NULL;
	struct acl_base_rule_entry	*pAclRuleBase = NULL;
    struct acl_base_rule_src_ip6_entry *pAclRuleSrcIP6 = NULL;
    struct acl_adv_rule_src_ip6_entry *pAclRuleAdvSrcIP6 = NULL;
    struct acl_adv_rule_dst_ip6_entry *pAclRuleDstIP6 = NULL;
	struct acl_link_rule_eth_type_entry *pAclRuleEthType = NULL;
	struct acl_link_vlan_attribute	 *pAclRuleVlanAtt = NULL;

	switch(rulemode){
		case ACL_RULE_INDEX_ADV_TOS:	
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_advance_rule_tos_entry_t)));
			break;
		case ACL_RULE_INDEX_ADV_SRC_PORT:
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_advance_rule_src_port_entry_t)));
			break;
		case ACL_RULE_INDEX_ADV_SRC_IP:
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_advance_rule_src_ip_entry_t)));
			break;
		case ACL_RULE_INDEX_ADV_IP_PROTOCOL:
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_advance_rule_ip_protocol_entry_t)));
			break;
		case ACL_RULE_INDEX_ADV_IP_PROTOCOL_IPADDR:
                       memcpy(rule_match_pointer
                                , g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
                                ,(sizeof(acl_advance_rule_ip_protocol_entry_t)));
                        break;
                case ACL_RULE_INDEX_ADV_IP_PROTOCOL_MACADDR:
                       memcpy(rule_match_pointer
                                , g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
                                ,(sizeof(acl_advance_rule_ip_protocol_entry_t)));
                        break;
		case ACL_RULE_INDEX_ADV_IP_PRECEDENCE:
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_advance_rule_ip_precedence_entry_t)));
			break;
		case ACL_RULE_INDEX_ADV_DST_PORT:
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_advance_rule_dst_port_entry_t)));
			break;
		case ACL_RULE_INDEX_ADV_DST_IP:
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_advance_rule_dst_ip_entry_t)));
			break;
		case ACL_RULE_INDEX_ADV_DSCP:
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_advance_rule_dscp_entry_t)));
			break;
		case ACL_RULE_INDEX_LNK_VLAN:
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_link_rule_vlan_entry_t)));
			break;
		case ACL_RULE_INDEX_LNK_SRC_MAC:
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_link_rule_src_mac_entry_t)));
			break;
		case ACL_RULE_INDEX_LNK_DST_MAC:
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_link_rule_dst_mac_entry_t)));
			break;
		case ACL_RULE_INDEX_LNK_ETH_TYPE:
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_link_rule_eth_type_entry_t)));
			break;
		case ACL_RULE_INDEX_BAS_SRC_IP:
			pAclRuleBase = (acl_base_rule_entry_t *)g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer;
			if(pAclRuleBase == NULL){
				
				PRINT_LOG(PRINT_VAL, "pAclRuleBase is NULL!");
				return RT_OK;
			}else{
				PRINT_LOG(PRINT_VAL, "rule_base_match_src_ip=0x%x", pAclRuleBase->rule_base_match_src_ip);

			}
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_base_rule_entry_t)));
			break;
		case ACL_RULE_INDEX_BAS_SRC_IP6:
			pAclRuleSrcIP6 = (acl_base_rule_src_ip6_entry_t*)g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer;
			if(pAclRuleSrcIP6 == NULL){
				
				PRINT_LOG(PRINT_VAL, "pAclRuleBase is NULL!");
				return RT_OK;
			}else{
                unsigned char ip6_string[INET6_ADDRSTRLEN]={0};

				PRINT_LOG(PRINT_VAL, "rule_base_match_src_ip6=%s", 
                        inet_ntop(AF_INET6,&pAclRuleSrcIP6->ip6_address, ip6_string, INET6_ADDRSTRLEN));

			}
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_base_rule_src_ip6_entry_t)));
			break;      

		case ACL_RULE_INDEX_ADV_SRC_IP6:
			pAclRuleAdvSrcIP6 = (acl_adv_rule_src_ip6_entry_t*)g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer;
			if(pAclRuleAdvSrcIP6 == NULL){
				
				PRINT_LOG(PRINT_VAL, "pAclRuleBase is NULL!");
				return RT_OK;
			}else{
                unsigned char ip6_string[INET6_ADDRSTRLEN]={0};

				PRINT_LOG(PRINT_VAL, "rule_adv_match_src_ip6=%s", 
                        inet_ntop(AF_INET6,&pAclRuleAdvSrcIP6->ip6_address, ip6_string, INET6_ADDRSTRLEN));

			}
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_adv_rule_src_ip6_entry_t)));
			break;       

		case ACL_RULE_INDEX_ADV_DST_IP6:
			pAclRuleDstIP6 = (acl_adv_rule_dst_ip6_entry_t*)g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer;
			if(pAclRuleDstIP6 == NULL){
				
				PRINT_LOG(PRINT_VAL, "pAclRuleBase is NULL!");
				return RT_OK;
			}else{
                unsigned char ip6_string[INET6_ADDRSTRLEN]={0};

				PRINT_LOG(PRINT_VAL, "rule_adv_match_dst_ip6=%s", 
                        inet_ntop(AF_INET6,&pAclRuleDstIP6->ip6_address, ip6_string, INET6_ADDRSTRLEN));

			}
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_adv_rule_dst_ip6_entry_t)));
			break;    
		case ACL_RULE_INDEX_USER_DEFINED:
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_user_rule_entry_t)));
			break;            
		case ACL_RULE_INDEX_LNK_OUT_VLAN_ID:
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_link_vlan_attribute_t)));
			break;
		case ACL_RULE_INDEX_LNK_OUT_VLAN_PRI:
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_link_vlan_attribute_t)));
			break;
		case ACL_RULE_INDEX_LNK_INN_VLAN_ID:
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_link_vlan_attribute_t)));
			break;
		case ACL_RULE_INDEX_LNK_INN_VLAN_PRI:
			memcpy(rule_match_pointer
				, g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
				,(sizeof(acl_link_vlan_attribute_t)));
			break;
		default:
			break;
	}


	return RT_OK;
}
	

int switch_acl_check_rule_match_pointer(
	int acl_id, int rule_id, int *data)
{
	if (NULL != g_acl_array[acl_id-1].acl_rule[rule_id-1].acl_rule_match_pointer){
		*data = TRUE;
	}else{
		*data = FALSE;
	}

	return RT_OK;
}

int switch_acl_rule_free_pointer_via_index(
	unsigned int acl_index, unsigned int rule_index)
{
	int rv = 0;
	int eid;
	
	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	if(eid > 0)
	{
		rv = bcm_field_qualify_clear(0, eid);
		if(rv != 0){
			 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
			 return rv;
		}
	}

	int size = sizeof(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer);
	memset(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, 0x00, size);

	return RT_OK;
}
	
int switch_acl_rule_get_action_by_index(
	int acl_index, int rule_index, int *rule_action)
{
	*rule_action = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_action;	
	return RT_OK;
}

int switch_acl_rule_set_action_via_index(
	int acl_index, int rule_index, short rule_action)
{
	int rv = 0;
	int eid;
	int action;
        int unit =0;

        eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	if(eid > 0 && rule_action != g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_action)
	{
               rv = bcm_field_action_remove_all(unit, eid);
               if (rv != BCM_E_NONE){
                       print_err("bcm_field_action_remove_all(): %s (%d)", bcm_errmsg(rv), rv);
                       return RT_ERR;
                }

		if(ACL_RULE_ACTION_DENY == rule_action)
		{
			rv = bcm_field_action_add(0, eid, bcmFieldActionDrop, 0, 0);
			if(rv != 0){
				print_err("==>[Error] action_add fail, rv = %d!\r\n", rv);
				return rv;
			}
		}
		else
		{
			rv = bcm_field_action_add(0, eid,bcmFieldActionCopyToCpu, 0, 0);
			if(rv != 0){
				print_err("==>[Error] action_delete fail, rv = %d!\r\n", rv);
				//return rv;
			}
		}
	}
	
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_action = rule_action;

	return RT_OK;
}

int switch_acl_check_id_exist(unsigned int acl_index, unsigned int *acl_id) 
{
	*acl_id = g_acl_array[acl_index-1].acl_id;

	return RT_OK;
}
int check_ethernet_type_valid(char *ethertype)
{
	char address[ETHERNET_TYPE_LEN + 1];
	int i;

	if (NULL == ethertype)
		return RT_ERR;
	if (strlen(ethertype) != ETHERNET_TYPE_LEN )  /*0x0800 the length is 6*/
		return RT_ERR;
	strncpy(address, ethertype, ETHERNET_TYPE_LEN);
	if ((address[0] != '0') || (address[1] != 'x'))
		return RT_ERR;
	if ((address[2] == '0') && (address[3] == '0')
		 && (address[4] == '0') && (address[5] == '0'))
		 return RT_ERR;
	for (i = 2; i < ETHERNET_TYPE_LEN; i++) {  /*except 0x*/
		if ((address[i] >= '0') && (address[i] <= 'f')) {
			if ((address[i] > '9') && (address[i] < 'A'))
				return RT_ERR;
			if ((address[i] > 'F') && (address[i] < 'a'))
				return RT_ERR;
		} else {
			return RT_ERR;
		}		
	}
	return 0;
	
}	

#if 0
int switch_acl_rule_malloc_pointer_adv_base_ip_via_index(
	int acl_index, int rule_index, void *paclrulesrcip)
{
    struct acl_base_rule_entry *pAclRuleSrcIP;
    
    pAclRuleSrcIP = (struct acl_base_rule_entry *)
        ts_malloc(TS_MODULE_SWITCH, sizeof(struct acl_base_rule_entry));
    if(NULL == pAclRuleSrcIP) {
        paclrulesrcip = NULL;
		return RT_QUEUE_EMPTY;
    }
    
    g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
        =   pAclRuleSrcIP;
    g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index 
        =   ACL_RULE_INDEX_BAS_SRC_IP;

    PRINT_LOG(PRINT_VAL, "%X", g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index);	
	paclrulesrcip = (void *)pAclRuleSrcIP;

	return RT_OK;
}



int switch_acl_rule_malloc_pointer_tos_via_index(
	int acl_index, int rule_index, void *paclruletos)
{
	struct acl_advance_rule_tos_entry *pAclRuleTos;
	
	pAclRuleTos = (struct acl_advance_rule_tos_entry *)
		ts_malloc(TS_MODULE_SWITCH, sizeof(struct acl_advance_rule_tos_entry));

	if(NULL == pAclRuleTos){
		paclruletos = NULL;
		return RT_QUEUE_EMPTY;
	}
	
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
		=	pAclRuleTos;
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index 
		=	ACL_RULE_INDEX_ADV_TOS;

		 
	PRINT_LOG(PRINT_VAL, "%d", g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index);	
	paclruletos = (void *)pAclRuleTos;
	return RT_OK;
}


int switch_acl_rule_malloc_pointer_src_port_via_index(
	int acl_index, int rule_index, void *paclrulesrcp)
{
	struct acl_advance_rule_src_port_entry *pAclRuleSrcP;
	
	pAclRuleSrcP = (struct acl_advance_rule_src_port_entry *)
		ts_malloc(TS_MODULE_SWITCH, sizeof(struct acl_advance_rule_src_port_entry));
	
	if(NULL == pAclRuleSrcP){
		paclrulesrcp = NULL;
		return RT_QUEUE_EMPTY;
	}
	
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
		=	pAclRuleSrcP;
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index 
		=	ACL_RULE_INDEX_ADV_SRC_PORT;
	PRINT_LOG(PRINT_VAL, "%d", g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index);
	paclrulesrcp = (void *)pAclRuleSrcP;
	return RT_OK;
}


int switch_acl_rule_malloc_pointer_dst_port_via_index(
	int acl_index, int rule_index, void *paclruledscp)
{
	struct acl_advance_rule_dst_port_entry *pAclRuleDstP;
	
	pAclRuleDstP = (struct acl_advance_rule_dst_port_entry *)
		ts_malloc(TS_MODULE_SWITCH, sizeof(struct acl_advance_rule_dst_port_entry));
	if(NULL == pAclRuleDstP) {		
		paclruledscp = NULL;
		return RT_QUEUE_EMPTY;
	}
	
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
		=	pAclRuleDstP;
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index 
		=	ACL_RULE_INDEX_ADV_DST_PORT;

	PRINT_LOG(PRINT_VAL, "%d", g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index);
	paclruledscp = (void *)pAclRuleDstP;
	return RT_OK;
}

int switch_acl_rule_malloc_pointer_ip_precedence_via_index(
	int acl_index, int rule_index, void *paclruleippre)
{
	struct acl_advance_rule_ip_precedence_entry *pAclRuleIpPrecedence;
	
	pAclRuleIpPrecedence = (struct acl_advance_rule_ip_precedence_entry *)
		ts_malloc(TS_MODULE_SWITCH, sizeof(struct acl_advance_rule_ip_precedence_entry));
	if(NULL == pAclRuleIpPrecedence) {
		paclruleippre = NULL;
		return RT_QUEUE_EMPTY;
	}
	
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
		=	pAclRuleIpPrecedence;
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index 
		=	ACL_RULE_INDEX_ADV_IP_PRECEDENCE;
	PRINT_LOG(PRINT_VAL, "%d", g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index);
	paclruleippre = (void *)pAclRuleIpPrecedence;
	return RT_OK;
}



int switch_acl_rule_malloc_pointer_ip_protocol_via_index(
	int acl_index, int rule_index, void *paclruleippro)
{

	struct acl_advance_rule_ip_protocol_entry *pAclRuleIpProtocol;
	pAclRuleIpProtocol = (struct acl_advance_rule_ip_protocol_entry *)
		ts_malloc(TS_MODULE_SWITCH, sizeof(struct acl_advance_rule_ip_protocol_entry));
	
	if(NULL == pAclRuleIpProtocol){
		paclruleippro = NULL;		
		return RT_QUEUE_EMPTY;
	}
	
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
		=	pAclRuleIpProtocol;
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index 
		=	ACL_RULE_INDEX_ADV_IP_PROTOCOL;
	PRINT_LOG(PRINT_VAL, "%d", g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index);
	paclruleippro = (void *)pAclRuleIpProtocol;

	return RT_OK;
}



int switch_acl_rule_malloc_pointer_dscp_via_index(
	int acl_index, int rule_index, void **paclruledscp)
{
	struct acl_advance_rule_dscp_entry *pAclRuleDscp = NULL;
	#if 1
	pAclRuleDscp = (struct acl_advance_rule_dscp_entry *)
		ts_malloc(TS_MODULE_SWITCH, sizeof(struct acl_advance_rule_dscp_entry));
	
	if(NULL == pAclRuleDscp)
		return RT_QUEUE_EMPTY;
	
	PRINT_LOG(PRINT_VAL, "pAclRuleDscp=0x%x", pAclRuleDscp);
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
		=	pAclRuleDscp;
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index 
		=	ACL_RULE_INDEX_ADV_DSCP;

	
	paclruledscp = (void **)&pAclRuleDscp;
	PRINT_LOG(PRINT_VAL, "pAclRuleDscp=0x%x paclruledscp=0x%x", pAclRuleDscp, paclruledscp);
	#else

	paclruledscp = (struct acl_advance_rule_dscp_entry *)
		ts_malloc(TS_MODULE_SWITCH, sizeof(struct acl_advance_rule_dscp_entry));
	if(NULL == paclruledscp)
		return RT_QUEUE_EMPTY;
	
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
		=	paclruledscp;
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index 
		=	ACL_RULE_INDEX_ADV_DSCP;

	
	#endif
	return RT_OK;
}


int switch_acl_rule_malloc_pointer_src_ip_via_index(
	int acl_index, int rule_index, void *paclrulesrcip)
{
	struct acl_advance_rule_src_ip_entry *pAclRuleSrcIP = NULL;
	
	pAclRuleSrcIP = (struct acl_advance_rule_src_ip_entry *)
		ts_malloc(TS_MODULE_SWITCH, sizeof(struct acl_advance_rule_src_ip_entry));
	if(NULL == pAclRuleSrcIP) {
		paclrulesrcip = NULL;		
		return RT_QUEUE_EMPTY;
	}
	
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
		=	pAclRuleSrcIP;
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index 
		=	ACL_RULE_INDEX_ADV_SRC_IP;

	PRINT_LOG(PRINT_VAL, "%d", g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index);
	paclrulesrcip = (void *)pAclRuleSrcIP;
	return RT_OK;
}


int switch_acl_rule_malloc_pointer_dst_ip_via_index(
	int acl_index, int rule_index, void *paclruledstip)
{
	struct acl_advance_rule_dst_ip_entry *pAclRuleDstIP;
	
	pAclRuleDstIP = (struct acl_advance_rule_dst_ip_entry *)
		ts_malloc(TS_MODULE_SWITCH, sizeof(struct acl_advance_rule_dst_ip_entry));
	if(NULL == pAclRuleDstIP) {
		paclruledstip = NULL;		
		return RT_QUEUE_EMPTY;
	}
	
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
		=	pAclRuleDstIP;
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index 
		=	ACL_RULE_INDEX_ADV_DST_IP;

	PRINT_LOG(PRINT_VAL, "%d", g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index);
	paclruledstip = (void *)pAclRuleDstIP;
	return RT_OK;
}

int switch_acl_rule_malloc_pointer_outer_vlan_id_via_index(
	int acl_index, int rule_index, void *paclrulevlanatt)
{
	struct acl_link_vlan_attribute *pAclRuleVlanAtt;
	
	pAclRuleVlanAtt = (struct acl_link_vlan_attribute *)
		ts_malloc(TS_MODULE_SWITCH, sizeof(struct acl_link_vlan_attribute));
	if(NULL == pAclRuleVlanAtt) {
		paclrulevlanatt = NULL;		
		return RT_QUEUE_EMPTY;
	}
	
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
		=	pAclRuleVlanAtt;
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index 
		=	ACL_RULE_INDEX_LNK_OUT_VLAN_ID;

	PRINT_LOG(PRINT_VAL, "%d", g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index);
	paclrulevlanatt = (void *)pAclRuleVlanAtt;
	return RT_OK;
}

int switch_acl_rule_malloc_pointer_outer_vlan_pri_via_index(
	int acl_index, int rule_index, void *paclrulevlanatt)
{
	struct acl_link_vlan_attribute *pAclRuleVlanAtt;
	
	pAclRuleVlanAtt = (struct acl_link_vlan_attribute *)
		ts_malloc(TS_MODULE_SWITCH, sizeof(struct acl_link_vlan_attribute));
	if(NULL == pAclRuleVlanAtt) {
		paclrulevlanatt = NULL;	
		return RT_QUEUE_EMPTY;
	}
	
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
		=	pAclRuleVlanAtt;
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index 
		=	ACL_RULE_INDEX_LNK_OUT_VLAN_PRI;

	PRINT_LOG(PRINT_VAL, "%d", g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index);
	paclrulevlanatt = (void *)pAclRuleVlanAtt;
	return RT_OK;
}

int switch_acl_rule_malloc_pointer_inner_vlan_id_via_index(
	int acl_index, int rule_index, void *paclrulevlanatt)
{
	struct acl_link_vlan_attribute *pAclRuleVlanAtt;
	
	pAclRuleVlanAtt = (struct acl_link_vlan_attribute *)
		ts_malloc(TS_MODULE_SWITCH, sizeof(struct acl_link_vlan_attribute));
	if(NULL == pAclRuleVlanAtt) {
		paclrulevlanatt = NULL;	
		return RT_QUEUE_EMPTY;
	}
	
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
		=	pAclRuleVlanAtt;
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index 
		=	ACL_RULE_INDEX_LNK_INN_VLAN_ID;

	PRINT_LOG(PRINT_VAL, "%d", g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index);
	paclrulevlanatt = (void *)pAclRuleVlanAtt;
	return RT_OK;
}

int switch_acl_rule_malloc_pointer_inner_vlan_pri_via_index(
	int acl_index, int rule_index, void *paclrulevlanatt)
{
	struct acl_link_vlan_attribute *pAclRuleVlanAtt;
	
	pAclRuleVlanAtt = (struct acl_link_vlan_attribute *)
		ts_malloc(TS_MODULE_SWITCH, sizeof(struct acl_link_vlan_attribute));
	if(NULL == pAclRuleVlanAtt) {
		paclrulevlanatt = NULL;	
		return RT_QUEUE_EMPTY;
	}
	
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
		=	pAclRuleVlanAtt;
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index 
		=	ACL_RULE_INDEX_LNK_INN_VLAN_PRI;

	PRINT_LOG(PRINT_VAL, "%d", g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index);
	paclrulevlanatt = (void *)pAclRuleVlanAtt;
	return RT_OK;
}



int switch_acl_rule_malloc_pointer_vlan_via_index(
	int acl_index, int rule_index, void *paclrulevlan)
{
	struct acl_link_rule_vlan_entry *pAclRuleVlan;
	
	pAclRuleVlan = (struct acl_link_rule_vlan_entry *)
		ts_malloc(TS_MODULE_SWITCH, sizeof(struct acl_link_rule_vlan_entry));
	if(NULL == pAclRuleVlan) {
		paclrulevlan = NULL;	
		return RT_QUEUE_EMPTY;
	}
	
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
		=	pAclRuleVlan;
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index 
		=	ACL_RULE_INDEX_LNK_VLAN;

	PRINT_LOG(PRINT_VAL, "%d", g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index);
	paclrulevlan = (void *)pAclRuleVlan;
	return RT_OK;
}
	

int switch_acl_rule_malloc_pointer_eth_type_via_index(
	int acl_index, int rule_index, void *paclruleethtype)
{
	struct acl_link_rule_eth_type_entry *pAclRuleEthType;
	
	pAclRuleEthType = (struct acl_link_rule_eth_type_entry *)
		ts_malloc(TS_MODULE_SWITCH, sizeof(struct acl_link_rule_eth_type_entry));
	if(NULL == pAclRuleEthType) {
		paclruleethtype = NULL;	
		return RT_QUEUE_EMPTY;
	}
	
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
		=	pAclRuleEthType;
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index 
		=	ACL_RULE_INDEX_LNK_ETH_TYPE;

	PRINT_LOG(PRINT_VAL, "%d", g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index);
	paclruleethtype = (void *)pAclRuleEthType;
	return RT_OK;
}

int switch_acl_rule_malloc_pointer_src_mac_via_index(
	int acl_index, int rule_index, void *paclrulesrcmac)
{
	struct acl_link_rule_src_mac_entry *pAclRuleSrcMac;
	
	pAclRuleSrcMac = (struct acl_link_rule_src_mac_entry *)
		ts_malloc(TS_MODULE_SWITCH, sizeof(struct acl_link_rule_src_mac_entry));
	if(NULL == pAclRuleSrcMac) {
		paclrulesrcmac = NULL;	
		return RT_QUEUE_EMPTY;
	}
	
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
		=	pAclRuleSrcMac;
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index 
		=	ACL_RULE_INDEX_LNK_SRC_MAC;

	PRINT_LOG(PRINT_VAL, "%d", g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index);
	paclrulesrcmac = (void *)pAclRuleSrcMac;
	return RT_OK;
}

int switch_acl_rule_malloc_pointer_dst_mac_via_index(
	int acl_index,int rule_index, void *paclruledstmac)
{
	struct acl_link_rule_dst_mac_entry *pAclRuleDstMac;
	
	pAclRuleDstMac = (struct acl_link_rule_dst_mac_entry *)
		ts_malloc(TS_MODULE_SWITCH, sizeof(struct acl_link_rule_dst_mac_entry));
	if(NULL == pAclRuleDstMac) {
		paclruledstmac = NULL;
		return RT_QUEUE_EMPTY;
	}
	
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer
		=	pAclRuleDstMac;
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index 
		=	ACL_RULE_INDEX_LNK_DST_MAC;

	PRINT_LOG(PRINT_VAL, "%d", g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index);
	paclruledstmac = (void *)pAclRuleDstMac;
	return RT_OK;
}

#endif

int switch_acl_rule_set_pointer_base_src_ip_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int acl_index = 0;
	int rule_index = 0;
	int eid;
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_base_rule_entry *pAclRuleSrcIP = NULL;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleSrcIP = (acl_base_rule_entry_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_ipaddrss(eid, 0,pAclRuleSrcIP->rule_base_match_src_ip,pAclRuleSrcIP->rule_base_match_src_wild_ip);
    if(rv != 0){
        print_err("==>[Error] ipaddrss fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_base_rule_entry_t)); 
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_BAS_SRC_IP; 
	
	return RT_OK;
}

int switch_acl_rule_set_pointer_base_src_ip6_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
    unsigned char ip6_string[INET6_ADDRSTRLEN]={0};
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_base_rule_src_ip6_entry *pAclRuleSrcIP6 = NULL;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleSrcIP6 = (acl_base_rule_src_ip6_entry_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_ip6addrss(eid, 0,pAclRuleSrcIP6->ip6_address,pAclRuleSrcIP6->prefix_len);
    if(rv != 0){
        print_err("==>[Error] ip6addrss fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_base_rule_src_ip6_entry_t)); 
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_BAS_SRC_IP6; 
	
	return RT_OK;
}

int switch_acl_rule_set_pointer_adv_src_ip6_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
    unsigned char ip6_string[INET6_ADDRSTRLEN]={0};
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_adv_rule_src_ip6_entry *pAclRuleSrcIP6 = NULL;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleSrcIP6 = (acl_adv_rule_src_ip6_entry_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_ip6addrss(eid, 0,pAclRuleSrcIP6->ip6_address,pAclRuleSrcIP6->prefix_len);
    if(rv != 0){
        print_err("==>[Error] ip6addrss fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_adv_rule_src_ip6_entry_t)); 
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_ADV_SRC_IP6; 
	
	return RT_OK;
}


int switch_acl_rule_set_pointer_adv_dst_ip6_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
    unsigned char ip6_string[INET6_ADDRSTRLEN]={0};
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_adv_rule_dst_ip6_entry *pAclRuleDstIP6 = NULL;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleDstIP6 = (acl_adv_rule_dst_ip6_entry_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_ip6addrss(eid, 1, pAclRuleDstIP6->ip6_address, pAclRuleDstIP6->prefix_len);
    if(rv != 0){
        print_err("==>[Error] ip6addrss fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_adv_rule_dst_ip6_entry_t)); 
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_ADV_DST_IP6; 
	
	return RT_OK;
}

int switch_acl_rule_set_pointer_user_def_data_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_user_rule_entry *pAclRuleUserData = NULL;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleUserData = (acl_user_rule_entry_t *)msg->msg;
	
	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_user_def_data(eid, 0, pAclRuleUserData);
	if(rv != 0){
		 print_err("==>[Error] user_def_data fail, rv = %d!\r\n", rv);
		 return rv;
	}

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_user_rule_entry_t)); 
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_USER_DEFINED; 
	
	return RT_OK;
}


int switch_acl_rule_set_pointer_adv_tos_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_advance_rule_tos_entry *pAclRuleTos;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleTos = (acl_advance_rule_tos_entry_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_tos(eid, pAclRuleTos);
    if(rv != 0){
        print_err("==>[Error] tos fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_advance_rule_tos_entry_t)); 
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_ADV_TOS; 

	return RT_OK;
}

int switch_acl_rule_set_pointer_adv_srcp_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_advance_rule_src_port_entry *pAclRuleSrcPort;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleSrcPort = (acl_advance_rule_src_port_entry_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_l4srcport(eid, pAclRuleSrcPort);
    if(rv != 0){
        print_err("==>[Error] l4srcport fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_advance_rule_src_port_entry_t)); 
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_ADV_SRC_PORT; 

	return RT_OK;
}



int switch_acl_rule_set_pointer_dstp_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_advance_rule_dst_port_entry	*pAclRuleDstPort;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleDstPort = (acl_advance_rule_dst_port_entry_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_l4dstport(eid, pAclRuleDstPort);
    if(rv != 0){
        print_err("==>[Error] l4dstport fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_advance_rule_dst_port_entry_t)); 
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index= ACL_RULE_INDEX_ADV_DST_PORT; 
	
	return RT_OK;
}

int switch_acl_rule_set_pointer_ip_protocol_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_advance_rule_ip_protocol_entry	*pAclRuleIpPro;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleIpPro = (acl_advance_rule_ip_protocol_entry_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_ipprotocol(eid, pAclRuleIpPro);
    if(rv != 0){
        print_err("==>[Error] ipprotocol fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_advance_rule_ip_protocol_entry_t)); 
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_ADV_IP_PROTOCOL;	

	return RT_OK;
}


int switch_acl_rule_set_pointer_ip_protocol_ipaddr_via_index(sw_acl_config_msg *msg)
{
    int rv = 0; 
    int eid;
    int acl_index = 0;
    int rule_index = 0;
 
    acl_index = msg->acl_index;
    rule_index = msg->rule_index;
 
    struct acl_advance_rule_ip_protocol_entry *pAclRuleIpPro;
 
    eid = g_acl_array[acl_index - 1].acl_rule[rule_index - 1].acl_rule_entry_id;
    pAclRuleIpPro = (acl_advance_rule_ip_protocol_entry_t *)msg->msg;

    rv = bcm_field_qualify_clear(0, eid);
    if(rv != 0){
        print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv); 
        return rv;
    } 
 
    rv = broadcom_fp_qual_ipprotocol(eid, pAclRuleIpPro);
    if (rv != 0) { 
        print_err("==>[Error] ipprotocol fail, rv = %d!\r\n", rv);
        return rv;
    }
    
   if (pAclRuleIpPro->src_ip != 0 && pAclRuleIpPro->src_ip_mask != 0) {        
        rv = broadcom_fp_qual_ipaddrss(eid, 0, pAclRuleIpPro->src_ip, pAclRuleIpPro->src_ip_mask);
        if (rv != 0) {                                                          
            print_err("==>[Error] Source IP qualification failed, rv = %d!\r\n", rv);
            return rv;                                                          
        }                                                                       
    }                                                                           
                                                                                
    if (pAclRuleIpPro->dst_ip != 0 && pAclRuleIpPro->dst_ip_mask != 0) {        
        rv = broadcom_fp_qual_ipaddrss(eid, 1, pAclRuleIpPro->dst_ip, pAclRuleIpPro->dst_ip_mask);
        if (rv != 0) {                                                          
            print_err("==>[Error] Destination IP qualification failed, rv = %d!\r\n", rv);
            return rv;                                                          
        }                                                                       
    } 
	memcpy(g_acl_array[acl_index - 1].acl_rule[rule_index - 1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_advance_rule_ip_protocol_entry_t));
    	g_acl_array[acl_index - 1].acl_rule[rule_index - 1].acl_rule_match_index = ACL_RULE_INDEX_ADV_IP_PROTOCOL_IPADDR;
 
    return RT_OK;
}


int switch_acl_rule_set_pointer_ip_protocol_macaddr_via_index(sw_acl_config_msg *msg)
{
    int rv = 0;
    int eid;
    int acl_index = 0;
    int rule_index = 0;

    acl_index = msg->acl_index;
    rule_index = msg->rule_index;

    struct acl_advance_rule_ip_protocol_entry *pAclRuleIpPro;

    eid = g_acl_array[acl_index - 1].acl_rule[rule_index - 1].acl_rule_entry_id;
    pAclRuleIpPro = (acl_advance_rule_ip_protocol_entry_t *)msg->msg;

    rv = bcm_field_qualify_clear(0, eid);
    if(rv != 0){
        print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
        return rv;
    }

    rv = broadcom_fp_qual_ipprotocol(eid, pAclRuleIpPro);
    if (rv != 0) {
        print_err("==>[Error] ipprotocol fail, rv = %d!\r\n", rv);
        return rv;
    }

   if (memcmp(pAclRuleIpPro->src_mac, "\0\0\0\0\0\0", sizeof(mac_address_t)) != 0 &&
        memcmp(pAclRuleIpPro->src_mac_mask, "\0\0\0\0\0\0", sizeof(mac_address_t)) != 0) {
        rv = broadcom_fp_qual_mac_address(eid, 0, pAclRuleIpPro);               
        if (rv != 0) {                                                          
            print_err("==>[Error] Source MAC qualification failed, rv = %d!\r\n", rv);
            return rv;                                                          
        }                                                                       
    }                                                                           
                                                                                
                                                                                
    if (memcmp(pAclRuleIpPro->dst_mac, "\0\0\0\0\0\0", sizeof(mac_address_t)) != 0 &&
        memcmp(pAclRuleIpPro->dst_mac_mask, "\0\0\0\0\0\0", sizeof(mac_address_t)) != 0) {
        rv = broadcom_fp_qual_mac_address(eid, 1, pAclRuleIpPro);               
        if (rv != 0) {                                                          
            print_err("==>[Error] Destination MAC qualification failed, rv = %d!\r\n", rv);
            return rv;                                                          
        }                                                                       
    } 
        memcpy(g_acl_array[acl_index - 1].acl_rule[rule_index - 1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_advance_rule_ip_protocol_entry_t));
        g_acl_array[acl_index - 1].acl_rule[rule_index - 1].acl_rule_match_index = ACL_RULE_INDEX_ADV_IP_PROTOCOL_MACADDR;

    return RT_OK;
}

int switch_acl_rule_set_pointer_ip_precedence_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_advance_rule_ip_precedence_entry *pAclRuleIpPreced;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleIpPreced = (acl_advance_rule_ip_precedence_entry_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_ipprecedence(eid, pAclRuleIpPreced);
    if(rv != 0){
        print_err("==>[Error] ipprecedence fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_advance_rule_ip_precedence_entry_t));
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_ADV_IP_PRECEDENCE;

	return RT_OK;
}


int switch_acl_rule_set_pointer_dscp_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_advance_rule_dscp_entry	*pAclRuleDscp;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleDscp = (acl_advance_rule_dscp_entry_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_dscp(eid, pAclRuleDscp);
    if(rv != 0){
        print_err("==>[Error] fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_advance_rule_dscp_entry_t));
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_ADV_DSCP;

	return RT_OK;
}



int switch_acl_rule_set_pointer_src_ip_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_advance_rule_src_ip_entry *pAclRuleSrcIP;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleSrcIP = (acl_advance_rule_src_ip_entry_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_ipaddrss(eid, 0, pAclRuleSrcIP->rule_adv_match_src_ip, pAclRuleSrcIP->rule_adv_match_src_wild_ip);
    if(rv != 0){
        print_err("==>[Error] fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_advance_rule_src_ip_entry_t)); 
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_ADV_SRC_IP;	

	return RT_OK;
}

int switch_acl_rule_set_pointer_dst_ip_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_advance_rule_dst_ip_entry *pAclRuleDstIP;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleDstIP = (acl_advance_rule_dst_ip_entry_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_ipaddrss(eid, 1, pAclRuleDstIP->rule_adv_match_dst_ip, pAclRuleDstIP->rule_adv_match_dst_wild_ip);
    if(rv != 0){
        print_err("==>[Error] fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_advance_rule_dst_ip_entry_t)); 
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_ADV_DST_IP;	

	return RT_OK;
}


int switch_acl_rule_set_pointer_link_out_vlan_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_link_vlan_attribute *pAclRuleVlanAtt;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_outervlanID(eid, pAclRuleVlanAtt);
    if(rv != 0){
        print_err("==>[Error] fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_link_vlan_attribute_t)); 
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_LNK_OUT_VLAN_ID;	

	return RT_OK;
}

int switch_acl_rule_set_pointer_link_out_vlanpri_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_link_vlan_attribute *pAclRuleVlanAtt;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_outervlan_Pri(eid, pAclRuleVlanAtt);
    if(rv != 0){
        print_err("==>[Error] fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_link_vlan_attribute_t)); 
 	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_LNK_OUT_VLAN_PRI;	

	return RT_OK;
}




int switch_acl_rule_set_pointer_link_inner_vlan_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_link_vlan_attribute *pAclRuleVlanAtt;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_innervlanID(eid, pAclRuleVlanAtt);
    if(rv != 0){
        print_err("==>[Error] fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_link_vlan_attribute_t)); 
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_LNK_INN_VLAN_ID;	

	return RT_OK;
}



int switch_acl_rule_set_pointer_link_inner_vlanpri_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_link_vlan_attribute *pAclRuleVlanAtt;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_innervlan_Pri(eid, pAclRuleVlanAtt);
    if(rv != 0){
        print_err("==>[Error] fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_link_vlan_attribute_t)); 
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_LNK_INN_VLAN_PRI;	

	return RT_OK;
}

int switch_acl_rule_set_pointer_link_vlan_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_link_rule_vlan_entry *pAclRuleLinkVlan;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleLinkVlan = (acl_link_rule_vlan_entry_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_outervlan(eid, pAclRuleLinkVlan);
    if(rv != 0){
        print_err("==>[Error] fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_link_rule_vlan_entry_t)); 
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_LNK_VLAN;	

	return RT_OK;
}

int switch_acl_rule_set_pointer_link_ethtype_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_link_rule_eth_type_entry *pAclRuleEthType;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleEthType = (acl_link_rule_eth_type_entry_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_ethernet_type(eid, pAclRuleEthType);
    if(rv != 0){
        print_err("==>[Error] fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_link_rule_eth_type_entry_t)); 
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_LNK_ETH_TYPE;	

	return RT_OK;
}

int switch_acl_rule_set_pointer_link_src_mac_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_link_rule_src_mac_entry	*pAclRuleLinkSrcMac;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleLinkSrcMac = (acl_link_rule_src_mac_entry_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_macaddress(eid, 0, pAclRuleLinkSrcMac);
    if(rv != 0){
        print_err("==>[Error] fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_link_rule_src_mac_entry_t)); 
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_LNK_SRC_MAC;	

	return RT_OK;
}

int switch_acl_rule_set_pointer_link_dst_mac_via_index(sw_acl_config_msg *msg)
{
	int rv = 0;
	int eid;
	int acl_index = 0;
	int rule_index = 0;
	acl_index = msg->acl_index;
	rule_index = msg->rule_index;
	struct acl_link_rule_src_mac_entry	*pAclRuleLinkSrcMac;

	eid = g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_entry_id;
	pAclRuleLinkSrcMac = (acl_link_rule_src_mac_entry_t *)msg->msg;

	rv = bcm_field_qualify_clear(0, eid);
	if(rv != 0){
		 print_err("==>[Error] qualify_clear fail, rv = %d!\r\n", rv);
		 return rv;
	}
	rv = broadcom_fp_qual_macaddress(eid, 1, pAclRuleLinkSrcMac);
    if(rv != 0){
        print_err("==>[Error] fail, rv = %d!\r\n", rv);
        return rv;
    }

	memcpy(g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_pointer, (void *)msg->msg, sizeof(acl_link_rule_dst_mac_entry_t)); 
	g_acl_array[acl_index-1].acl_rule[rule_index-1].acl_rule_match_index = ACL_RULE_INDEX_LNK_DST_MAC;	

	return RT_OK;
}

int switch_acl_get_rule_merge_state(int acl_index, uint32 *ruleMergeFlag)
{
	*ruleMergeFlag = g_acl_array[acl_index-1].ruleMergeFlag;
	return RT_OK;
}


int switch_acl_set_rule_merge_enable(int acl_index)
{
	g_acl_array[acl_index-1].ruleMergeFlag = 1;
	return RT_OK;
}

int switch_acl_set_rule_merge_disable(unsigned int acl_index)
{
	g_acl_array[acl_index-1].ruleMergeFlag = 0;
	return RT_OK;
}

int switch_acl_check_rule_match_index(
	int acl_id, int rule_id, int *rule_match_index)
{
	if(ACL_RULE_INDEX_ORIG != g_acl_array[acl_id-1].acl_rule[rule_id -1].acl_rule_match_index){
		*rule_match_index = TRUE;
	}else{
		*rule_match_index = FALSE;
	}
	return RT_OK;
}

int user_get_packet_filter_install_port(
	int aclID, int *bitmap)
{
	int i;
	unsigned short port, acl_id = aclID ;
	unsigned short aclIDInteger, aclIDPointer;
	unsigned int temp_bitmap = 0;

	return 0;
	
	if (NULL == bitmap)
		return RT_ERR;
	
	aclIDInteger = acl_id / (sizeof(unsigned int) * 8);
	aclIDPointer = acl_id % (sizeof(unsigned int) * 8); 

	
	for (i = 0; i < MAX_PACKET_FILTER_NUM; i++) {
		if (GET_BIT(g_packet_filter_acl_array[i].packet_filter_acl_table[aclIDInteger], aclIDPointer))
		{
			port = switch_get_port_phy_num_by_id(i);
			temp_bitmap = SET_BIT(temp_bitmap, port - 1); 
		}
	}

	*bitmap = temp_bitmap;
		
	return 0;
	
}

int switch_acl_check_action_not_none(unsigned int aclID, unsigned int ruleID)
{
	int rv;
	int rule_action;
	rv = switch_acl_rule_get_action_by_index(aclID, ruleID, &rule_action);
	if (ACL_RULE_ACTION_NONE != rule_action){
		return TRUE;
	}else{
		return FALSE;
	}
	return RT_OK;

}

int switch_get_group_id(int aclID)
{
	return g_acl_array[aclID - 1].acl_gp_id;
}

int switch_acl_clear_group_id(unsigned int acl_index)
{
	return 0;
	g_acl_array[acl_index-1].acl_gp_id = ORIGIN_GROUP_ID;//modified by Vincent 20190929

    return RT_OK;
}

int switch_set_entry_id(int aclID, int ruleId, int entryId)
{
//    unsigned int eid;
//	return eid;
    g_acl_array[aclID - 1].acl_rule[ruleId - 1].acl_rule_entry_id = entryId;
    return RT_OK;
}


int switch_get_entry_id(int aclID, int ruleId)
{
//    unsigned int eid;
//	return eid;
    return g_acl_array[aclID - 1].acl_rule[ruleId - 1].acl_rule_entry_id;
}

int switch_acl_clear_entry_id(int aclID, int ruleId)
{
//    unsigned int eid;
//	return eid;
    g_acl_array[aclID - 1].acl_rule[ruleId - 1].acl_rule_entry_id = 0;

    return 0;
}



int switch_acl_user_delete_entry_and_group(unsigned int aclID)
{
	int rv;
	int i, k;
	unsigned int eid;
	unsigned short usAcl_id = aclID;
	unsigned int group_id = 0;
	unsigned int ruleMergeFlag=0;
	int acl_install_mode = 0;

	return 0;
	
	rv = switch_acl_get_rule_merge_state(aclID, &ruleMergeFlag);
	
	/*entry destroy*/
	for (i = 0; i < MAX_ACL_RULE_LIST; i++) {
		ACL_CHECK_RULE_EXIST_FUNC
		{
			if(ruleMergeFlag)
				k=0;
			else
				k=i;	
            
             eid = switch_get_entry_id(aclID, i+1);		
			 if (eid != 0 && switch_acl_check_action_not_none(aclID, i+1))
			 {
				 //eid = ((usAcl_id - 1) * MAX_ACL_RULE_LIST) + (k + 1);	/*the eid is unique*/             
				 group_id = switch_get_group_id(aclID);
                 PRINT_LOG(PRINT_VAL,"AAA");
				 rv = broadcom_fp_entry_destroy(group_id, eid);
				 if (rv != 0) {
				 	print_err(" Error, entry %d destroy failed.", eid);
					//return RT_ERR;
				 }
                 switch_acl_clear_entry_id(aclID, k+1);
			 }
	 
			if(ruleMergeFlag){
				break;
			}				 
		}        
   }

	switch_acl_clear_group_id(aclID);

	return RT_OK;
}

int broadcom_fp_qset_add(
	bcm_field_qset_t *qset, 
	unsigned int modeNum)
{
	int rv = RT_OK;
	
	//BCM_FIELD_QSET_INIT(qset);
	/*eg. bcmFieldQualifyEtherType|bcmFieldQualifyIpProtocol*/
	/*bcmFieldQualifyDSCP 31*/
	PRINT_LOG(PRINT_VAL, "modeNum=%d", modeNum);
	BCM_FIELD_QSET_ADD(*qset, modeNum);	
	//BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyIpProtocol);
	return RT_OK;

}


int switch_fp_qset_add(
	bcm_field_qset_t *qset,
	unsigned int aclID,
	unsigned int actionFlag)
{
	int i; 
	int rv;
	short ruleID_MODE;
	int bcmfp;
    bcm_field_data_qualifier_t data_qual,data_qual_got;
    struct acl_user_rule_entry	*pAclRuleUserData;
    bcm_field_data_packet_format_t pDataPacketFormat;
    int qual_arr[512]={0}, qual_count;
    int j;
    bcm_udf_t udf_info;
    bcm_udf_pkt_format_info_t pkt_format;
    bcm_udf_alloc_hints_t hints;
    
	/*check rule action exist*/
	for (i = 0; i < MAX_ACL_RULE_LIST; i++)  
	{
		ACL_CHECK_RULE_EXIST_FUNC
		{
			if(switch_acl_check_action_not_none(aclID, i+1))
			{
				rv = switch_acl_rule_get_id_by_index(aclID, i+1, &ruleID_MODE);
				PRINT_LOG(PRINT_VAL, "ruleID_MODE=0x%x", ruleID_MODE);
				switch (ruleID_MODE){
					case ACL_RULE_INDEX_BAS_SRC_IP: /*source ip*/ //base 
					case ACL_RULE_INDEX_ADV_SRC_IP: /*source ip*/
						bcmfp = bcmFieldQualifySrcIp;
						BCM_FIELD_QSET_ADD(*qset, bcmfp);
						//rv = broadcom_fp_qset_add(*qset, bcmfp);
						if (rv != 0) {
							print_err("source ip qset add failed.");
							return -1;
						}
						break;
					case ACL_RULE_INDEX_BAS_SRC_IP6: /*source ip*/ //base 
					case ACL_RULE_INDEX_ADV_SRC_IP6: /*source ip*/
						bcmfp = bcmFieldQualifySrcIp6;
						BCM_FIELD_QSET_ADD(*qset, bcmfp);
						//rv = broadcom_fp_qset_add(*qset, bcmfp);
						if (rv != 0) {
							print_err("source ip6 qset add failed.");
							return -1;
						}
						break;  
					case ACL_RULE_INDEX_ADV_DST_IP6: /*dst ip*/ //adv 
						bcmfp = bcmFieldQualifyDstIp6;
						BCM_FIELD_QSET_ADD(*qset, bcmfp);
						//rv = broadcom_fp_qset_add(*qset, bcmfp);
						if (rv != 0) {
							print_err("source ip6 qset add failed.");
							return -1;
						}
						break;    
					case ACL_RULE_INDEX_USER_DEFINED:        
                        pAclRuleUserData = g_acl_array[aclID - 1].acl_rule[0].acl_rule_match_pointer;
                        PRINT_LOG(PRINT_VAL, "offset = %d, datalen = %d", 
                                            pAclRuleUserData->offset,pAclRuleUserData->datalen);
#if 0
                        bcm_field_data_qualifier_t_init(&data_qual);
                        //data_qual.qual_id = 0x10000;
                        data_qual.offset_base = 0;
                        data_qual.offset = pAclRuleUserData->offset;
                        data_qual.length = pAclRuleUserData->datalen;
                        
                        rv = bcm_field_data_qualifier_create(0, &data_qual);
                        CHECK_BCM_RETURN_VALUE(rv) 

                        PRINT_LOG(PRINT_VAL, "qual_id = %d", data_qual.qual_id);


                        bcm_field_data_packet_format_t_init(&pDataPacketFormat);
                        pDataPacketFormat.relative_offset = pAclRuleUserData->offset;
                        
                        //pDataPacketFormat.
                        PRINT_LOG(PRINT_VAL, "relative_offset = %d, l2 = 0x%x"
                                    ,pDataPacketFormat.relative_offset 
                                    ,pDataPacketFormat.l2);                        

                        rv = bcm_field_data_qualifier_packet_format_add(0,data_qual.qual_id, &pDataPacketFormat);
                        CHECK_BCM_RETURN_VALUE(rv) 

//                        rv = bcm_field_data_qualifier_get(0, data_qual.qual_id, &data_qual_got);
//                        CHECK_BCM_RETURN_VALUE(rv) 
//                        PRINT_LOG(PRINT_VAL, "qual_id = %d, offset_base=%d, offset=%d, length=%d",
//                                    data_qual_got.qual_id,data_qual_got.offset_base,
//                                    data_qual_got.offset,data_qual_got.length);

                        
                        rv = bcm_field_qset_data_qualifier_add(0, qset, data_qual.qual_id);
                        CHECK_BCM_RETURN_VALUE(rv)

            
                        rv = bcm_field_qset_data_qualifier_get(0, *qset, 32, qual_arr, &qual_count);
                        CHECK_BCM_RETURN_VALUE(rv)
                            
                        printf("\r\n");
                        for(j = 0; j < qual_count; j++)
                        {
                            printf("%x ", qual_arr[j]);
                        }
                        printf("\r\n");

                        g_qual_id = data_qual.qual_id;
#endif
						//bcmfp = bcmFieldQualifyL2PayLoad;// this feature is not available
						bcmfp = bcmFieldQualifyUdf;  // Feature unavailable too?
						BCM_FIELD_QSET_ADD(*qset, bcmfp);
						//rv = broadcom_fp_qset_add(*qset, bcmfp);
						if (rv != 0) {
							print_err("user defined data qset add failed.");
							return -1;
						}

#if 0
                        bcm_udf_t_init(&udf_info);
                        udf_info.layer = bcmUdfLayerL2Header;
                        udf_info.start = 0;
                        udf_info.width = pAclRuleUserData->datalen*8;
                        PRINT_LOG(PRINT_VAL, "flags = %d layer=%d start=%d width=%d ports = 0x%x", 
                            udf_info.flags, 
                            udf_info.layer, udf_info.start, udf_info.width,
                            udf_info.ports);                                
                        
                        bcm_udf_pkt_format_info_t_init(&pkt_format);
                        
                        rv = bcm_udf_init(0);
                        CHECK_BCM_RETURN_VALUE(rv)

                        //bcm_udf_alloc_hints_t_init(&hints);

                        rv = bcm_udf_create(0, &pkt_format, &udf_info, &udf_id);
                        CHECK_BCM_RETURN_VALUE(rv)                        
#endif
                        
						break;                             
					case ACL_RULE_INDEX_ADV_DST_IP: /*destination ip*/
						bcmfp = bcmFieldQualifyDstIp;
						BCM_FIELD_QSET_ADD(*qset, bcmfp);
						//rv = broadcom_fp_qset_add(*qset, bcmfp);
						if (rv != 0) {
							print_err("destination ip qset add failed.");
							return -1;
						}
						break;
					case ACL_RULE_INDEX_ADV_SRC_PORT:  /*source port*/
						bcmfp = bcmFieldQualifyL4SrcPort;
						BCM_FIELD_QSET_ADD(*qset, bcmfp);
						//rv = broadcom_fp_qset_add(*qset, bcmfp);
						if (rv != 0) {
							print_err("source port qset add failed.");
							return -1;
						}
						break;
					case ACL_RULE_INDEX_ADV_DST_PORT: /*destination port*/
						bcmfp = bcmFieldQualifyL4DstPort;
						BCM_FIELD_QSET_ADD(*qset, bcmfp);
						//rv = broadcom_fp_qset_add(*qset, bcmfp);
						if (rv != 0) {
							print_err("destination port qset add failed.");
							return -1;
						}
						break;
					case ACL_RULE_INDEX_ADV_IP_PROTOCOL:  /*ip protocol*/						
						bcmfp = bcmFieldQualifyIpProtocol;
						BCM_FIELD_QSET_ADD(*qset, bcmfp);
						//rv = broadcom_fp_qset_add(*qset, bcmfp);
						if (rv != 0) {
							print_err("Ip protocol qset add failed.");
							return -1;
						}
						break;
					case ACL_RULE_INDEX_ADV_DSCP:
						bcmfp = bcmFieldQualifyDSCP;
						BCM_FIELD_QSET_ADD(*qset, bcmfp);
						//rv = broadcom_fp_qset_add(*qset, bcmfp);
						if (rv != 0) {
							print_err("dscp qset add failed.");
							return -1;
						}
						break;
					case ACL_RULE_INDEX_ADV_TOS:
						bcmfp = bcmFieldQualifyTos;
						BCM_FIELD_QSET_ADD(*qset, bcmfp);
						//rv = broadcom_fp_qset_add(*qset, bcmfp);
						if (rv != 0) {
							print_err("tos qset add failed.");
							return -1;
						}
						break;
					case ACL_RULE_INDEX_LNK_SRC_MAC: /*source mac*/
						bcmfp = bcmFieldQualifySrcMac;
						BCM_FIELD_QSET_ADD(*qset, bcmfp);
						//rv = broadcom_fp_qset_add(*qset, bcmfp);
						if (rv != 0) {
							print_err("source mac qset add failed.");
							return -1;
						}
						break;
					case ACL_RULE_INDEX_LNK_DST_MAC: /*destination mac*/
						bcmfp = bcmFieldQualifyDstMac;
						BCM_FIELD_QSET_ADD(*qset, bcmfp);
						//rv = broadcom_fp_qset_add(*qset, bcmfp);
						if (rv != 0) {
							print_err("destination mac qset add failed.");
							return -1;
						}
						break;
					case ACL_RULE_INDEX_LNK_ETH_TYPE:  /*ethernet type*/
						bcmfp = bcmFieldQualifyEtherType;
						BCM_FIELD_QSET_ADD(*qset, bcmfp);
						//rv = broadcom_fp_qset_add(*qset, bcmfp);
						if (rv != 0) {
							print_err("ethernet type qset add failed.");
							return -1;
						}
						break;
					case ACL_RULE_INDEX_LNK_VLAN:  /*outervlan*/
						bcmfp = bcmFieldQualifyOuterVlan;
						BCM_FIELD_QSET_ADD(*qset, bcmfp);
						//rv = broadcom_fp_qset_add(*qset, bcmfp);
						if (rv != 0) {
							print_err("outervlan qset add failed.");
							return -1;
						}
						break;
					case ACL_RULE_INDEX_LNK_OUT_VLAN_ID: /*outervlan ID*/
						bcmfp = bcmFieldQualifyOuterVlanId;
						BCM_FIELD_QSET_ADD(*qset, bcmfp);
						//rv = broadcom_fp_qset_add(*qset, bcmfp);
						if (rv != 0) {
							print_err("outervlan ID qset add failed.");
							return -1;
						}
						break;
					case ACL_RULE_INDEX_LNK_OUT_VLAN_PRI:
						bcmfp = bcmFieldQualifyOuterVlanPri;
						BCM_FIELD_QSET_ADD(*qset, bcmfp);
						//rv = broadcom_fp_qset_add(*qset, bcmfp);
						if (rv != 0) {
							print_err("outervlan pri qset add failed.");
							return -1;
						}
						break;
					case ACL_RULE_INDEX_LNK_INN_VLAN_ID:
						bcmfp = bcmFieldQualifyInnerVlanId;
						BCM_FIELD_QSET_ADD(*qset, bcmfp);
						//rv = broadcom_fp_qset_add(*qset, bcmfp);
						if (rv != 0) {
							print_err("innervlan qset add failed.");
							return -1;
						}
						break;
					case ACL_RULE_INDEX_LNK_INN_VLAN_PRI:
						bcmfp = bcmFieldQualifyInnerVlanPri;
						BCM_FIELD_QSET_ADD(*qset, bcmfp);
						//rv = broadcom_fp_qset_add(*qset, bcmfp);
						if (rv != 0) {
							print_err("innervlan qset add failed.");
							return -1;
						}
						break;
					default:
						break;	
				}	

                /*modified by Vincent, other actions also have to check the inport */
				if (ACL_QOS_OUTERVLAN_MODE == actionFlag) 
                {
					bcmfp = bcmFieldQualifyInPort;/*modified by Vincent to support multiple ports*/
					BCM_FIELD_QSET_ADD(*qset, bcmfp);
					//rv = broadcom_fp_qset_add(*qset, bcmfp);
					if (rv != 0) {
						print_err(" Error, qset inport add failed.");
						return RT_ERR;
					}
                    
					bcmfp = bcmFieldQualifyStageLookup;
					BCM_FIELD_QSET_ADD(*qset, bcmfp);
					//rv = broadcom_fp_qset_add(*qset, bcmfp);
					if (rv != 0) {
						print_err(" Error, qset stagelookup add failed.");
						return RT_ERR;
					}                    
				}
                #if 1
                else
                {
					bcmfp = bcmFieldQualifyInPorts;/*support multiple ports*/
					BCM_FIELD_QSET_ADD(*qset, bcmfp);
					//rv = broadcom_fp_qset_add(*qset, bcmfp);
					if (rv != 0) {
						print_err(" Error, qset inport add failed.");
						return RT_ERR;
					}
                }
                #endif
			}
		}
	}

	return 0;

}


int switch_get_outervlan_group_id(unsigned int acl_id)
{
	if((MIN_ACL_BASE_NUM_ID <= acl_id  ) && ( MAX_ACL_BASE_NUM_ID >= acl_id)){
		return g_acl_group_id.base_id;
		
	}else if((MIN_ACL_ADV_NUM_ID <= acl_id	) && ( MAX_ACL_ADV_NUM_ID >= acl_id)){
		return g_acl_group_id.adv_id;
		
	}else if((MIN_ACL_LINK_NUM_ID <= acl_id  ) && ( MAX_ACL_LINK_NUM_ID >= acl_id)){
		return g_acl_group_id.link_id;
	
	}else if((MIN_ACL_USER_NUM_ID <= acl_id  ) && ( MAX_ACL_USER_NUM_ID >= acl_id)){
		
		return g_acl_group_id.user_id;
	}else{
		//printf("ACL ID ERROR.");
		return RT_ERR;
	}

	return RT_ERR;
}



int switch_set_group_id(
	int aclID, int group_id)
{
	g_acl_array[aclID - 1].acl_gp_id = group_id;
	return RT_OK;
}
	
bool switch_check_group_id(unsigned int aclID)
{
	if(ORIGIN_GROUP_ID == g_acl_array[aclID - 1].acl_gp_id)//modified by Vincent 20190929
		return TRUE;
	else
		return FALSE;
	return RT_OK;
}

int switch_set_outervlan_group_id(
	unsigned int acl_id, unsigned int grp_id)
{
	if((MIN_ACL_BASE_NUM_ID <= acl_id  ) && ( MAX_ACL_BASE_NUM_ID >= acl_id)){
		g_acl_group_id.base_id = grp_id;
		
	}else if((MIN_ACL_ADV_NUM_ID <= acl_id	) && ( MAX_ACL_ADV_NUM_ID >= acl_id)){
		g_acl_group_id.adv_id = grp_id;
		
	}else if((MIN_ACL_LINK_NUM_ID <= acl_id  ) && ( MAX_ACL_LINK_NUM_ID >= acl_id)){
		g_acl_group_id.link_id = grp_id;
	
	}else if((MIN_ACL_USER_NUM_ID <= acl_id  ) && ( MAX_ACL_USER_NUM_ID >= acl_id)){
		
		g_acl_group_id.user_id = grp_id;
	}else{
		//printf("ACL ID ERROR.");
		return RT_ERR;
	}

	return RT_OK;
}

int switch_user_from_bitmap_to_string(unsigned int temp, char *order)
 {
	
	unsigned int i, d, data = temp;
	//char st[20];
	char convert[SW_MAX_LENGTH_STRING];
	char buffer[SW_MAX_LENGTH_STRING*32]; 

	if (NULL == order)
		return 0;
	
	if (temp == 0) {
		strcpy(order, "none");
		return 0;
	}
	memset(buffer, 0, sizeof(buffer));
	//strcpy(buffer, " ");

	for(i = 0; i < MAX_SWITCH_PORT_ID; i++){
		if(data == 0)
			break;

		d = data & 0x0001;
		data >>= 0x1;
		if(d>0){
			//if((i<11 && i>6)||(i>11 && i<16)||(i>23 && i<33)){
				switch_get_phy_convert_by_port(i+1, convert);
			//s printf("port = %s num = %d	%d", convert, i+1, d);
				strcat(buffer, convert);
				if(data != 0)
					strcat(buffer, ",");
			//}
		}
	}

	strcpy(order, buffer);
	
	if(strlen(order) < 1) {
		strcpy(order, "none");
	}

	return 0;
	
 }



int broadcom_fp_group_create(
	bcm_field_qset_t *qset,
	int priority, 
	int groupID, 
	int modeId,  /*bcm56334 just support 0*/
	int portbitmap,
	int flag) /* like format 011100 stand for ge0-ge2, the list two bits is ignore*/
{
	int rv = RT_OK;
	int unit = 0;
	int pri;
	bcm_field_group_t fp_group;
	
	//fp_group	= groupID & 0xf;
	fp_group	= groupID;
	pri				= BCM_FIELD_GROUP_PRIO_ANY;//BCM_FIELD_GROUP_PRIO_ANY

	PRINT_LOG(PRINT_VAL, "groupID=%d pri=0x%x", fp_group, pri);
	rv = bcm_field_group_create_id(unit, *qset, pri, fp_group);
    CHECK_BCM_RETURN_VALUE(rv)



	return rv;

}
	
int broadcom_fp_group_destroy(int groupID)
{
	int unit = 0;
	int rv = RT_OK;
	bcm_field_group_t fp_group;
	
//	fp_group = groupID & 0xf;
	fp_group = groupID;
	rv = bcm_field_group_remove(unit, fp_group);	
    CHECK_BCM_RETURN_VALUE(rv)


	rv = bcm_field_group_destroy(unit, fp_group); 
    CHECK_BCM_RETURN_VALUE(rv)

	return RT_OK;

}


int switch_fp_group_create(	
	bcm_field_qset_t *qset,
	unsigned int acl_id, 
	unsigned int bitmap, 
	unsigned int actionFlag)
{
	int i,j;
	int rv;
	short int ruleID_MODE;
	unsigned int aclID,acl_rule_num=0;
	unsigned int acl_min = 0,acl_max = 0;
	unsigned int group_id = 0;

#if 0
	if(ACL_QOS_OUTERVLAN_MODE == actionFlag){
		group_id = switch_get_outervlan_group_id(acl_id);
        PRINT_LOG(PRINT_VAL, "groupid = %d",group_id);
		if((group_id != 0)&&(RT_ERR != group_id)){
			rv = switch_set_group_id(acl_id, group_id);
		}		
	}


	if(switch_check_group_id(acl_id)){
		if(ACL_QOS_OUTERVLAN_MODE == actionFlag)
			group_id = MAX_ACL_NUM_ID + acl_id;  // (the max of acl id) plus acl_id			
		else
			group_id = acl_id;

		
		/*create a group with priority= 0; mode=0, */
		rv = broadcom_fp_group_create(qset, 0, group_id, 0, bitmap, actionFlag);	
		if (rv != 0) {
			print_err(" Error, group(%d) create failed.", group_id);
			return RT_ERR;
		}else{
			rv = switch_set_group_id(acl_id, group_id);			
			if(ACL_QOS_OUTERVLAN_MODE == actionFlag)
				rv = switch_set_outervlan_group_id(acl_id, group_id);
		}
	}
#else

	if((MIN_ACL_BASE_NUM_ID <= acl_id  ) && ( MAX_ACL_BASE_NUM_ID >= acl_id))
		group_id = sw_core_acl_base_ip_group_get();
	else if((MIN_ACL_ADV_NUM_ID <= acl_id	) && ( MAX_ACL_ADV_NUM_ID >= acl_id))
		group_id = sw_core_acl_adv_ip_group_get();
	else if((MIN_ACL_LINK_NUM_ID <= acl_id  ) && ( MAX_ACL_LINK_NUM_ID >= acl_id))
		group_id = sw_core_acl_link_group_get();
	else if((MIN_ACL_USER_NUM_ID <= acl_id  ) && ( MAX_ACL_USER_NUM_ID >= acl_id))
		group_id = sw_core_acl_user_group_get();
	else{
		print_err("==>[Error] acl_id = %d, out of range!", acl_id);
		return RT_ERR;
	}

	switch_set_group_id(acl_id, group_id);	
	if(ACL_QOS_OUTERVLAN_MODE == actionFlag)
		switch_set_outervlan_group_id(acl_id, group_id);

#endif

	return RT_OK;
}



int broadcom_fp_entry_create(
	int groupId, int eID)
{
	int unit = 0;
	int rv = RT_OK;
	
	bcm_field_group_t fp_group;
	bcm_field_entry_t fp_entry;
	
//	fp_group = groupId & 0xf;
//	fp_entry = eID & 0xff;

	fp_group = groupId;
	fp_entry = eID;

	PRINT_LOG(PRINT_VAL, "groupID=%d eID=0x%x", groupId, eID);
	rv = bcm_field_entry_create_id(unit, groupId, eID);	
    CHECK_BCM_RETURN_VALUE(rv)
    
	return rv;
	
}

int broadcom_fp_entry_destroy(
	int groupId, int eID)
{
    PRINT_LOG(PRINT_VAL,"AAA");
	int unit = 0;
	int rv = RT_OK;
	bcm_field_entry_t fp_entry;
	
//	fp_entry = eID & 0xff;
	fp_entry = eID;
	rv = bcm_field_entry_remove(unit, fp_entry);
    CHECK_BCM_RETURN_VALUE(rv)

	rv = bcm_field_entry_destroy(unit, fp_entry);
    CHECK_BCM_RETURN_VALUE(rv)    
	
	return rv;

}

int switch_fp_entry_uninstall(
	unsigned int failedCount,
	unsigned int aclID,
	unsigned int actionFlag,
	unsigned int i)
{
	int j;
	unsigned int eid;
	unsigned int group_id;
	unsigned int rv;
	PRINT_LOG(PRINT_VAL,"failedCount = %d",failedCount);
	for (j = 0; j < failedCount; j++) {  /*entry uninstall*/
        PRINT_LOG(PRINT_VAL,"rule index = %d",j);
		if((ACL_RULE_INDEX_ORIG 
			!= g_acl_array[aclID - 1].acl_rule[j].acl_rule_match_index)
			&& (NULL != g_acl_array[aclID - 1].acl_rule[j].acl_rule_match_pointer))
		{
            eid = switch_get_entry_id(aclID, j+1);
			if (eid!=0 && switch_acl_check_action_not_none(aclID, j+1))
			{
				//eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (i + 1);	
				//eid = switch_get_entry_id(aclID, j+1);
				group_id = switch_get_group_id(aclID);
                PRINT_LOG(PRINT_VAL,"group_id = %d eid = 0x%x",group_id, eid);
				rv = broadcom_fp_entry_destroy(group_id, eid);
				if(RT_OK != rv){
					print_err(" Error, ACL entry(%d) destroy failed.", eid);
					return RT_ERR;
				}
                switch_acl_clear_entry_id(aclID, j+1);
			}
		}						
	}
	
	if(ACL_QOS_OUTERVLAN_MODE != actionFlag){
		group_id = switch_get_group_id(aclID);
		rv = broadcom_fp_group_destroy(group_id);
		if(rv != RT_OK){
			print_err(" Error, ACL group(%d) destroy failed.", group_id);
			return RT_ERR;
		}

		rv = switch_acl_clear_group_id(aclID);
	}
    
    PRINT_LOG(PRINT_VAL, "destroy qualifier g_qual_id=%d", g_qual_id);

    /*delete the data qualifier*/
    if(g_qset){
        bcm_field_qset_data_qualifier_delete(0, g_qset, g_qual_id);
        CHECK_BCM_RETURN_VALUE(rv)
    }
    g_qset = NULL;
    
    bcm_field_data_qualifier_destroy(0, g_qual_id);
    CHECK_BCM_RETURN_VALUE(rv)
	
	return RT_OK;

}

/*modified by Vincent to support multiple ports*/
int broadcom_fp_qual_inport(int eid, int port)
{
	int rv = RT_OK;
	int unit = 0;
	bcm_field_entry_t fp_entry;
    bcm_port_t data; 
    bcm_port_t mask;
    
	fp_entry = eid;
	data = if_panel_to_sw(port);
	mask = 0xff;
    
	rv = bcm_field_qualify_InPort(unit, fp_entry, data, mask);
    CHECK_BCM_RETURN_VALUE(rv)

	return rv;
}

/*modified by Vincent to support multiple ports*/
int broadcom_fp_qual_inports(int eid, int port)
{
	int rv = RT_OK;
	int unit = 0;
	bcm_field_entry_t fp_entry;
    bcm_pbmp_t    InPorts_data;
    bcm_pbmp_t    InPorts_mask; 
	bcm_port_t    bcm_port;
    
    BCM_PBMP_CLEAR(InPorts_mask);
    BCM_PBMP_NEGATE(InPorts_mask, InPorts_mask);
    BCM_PBMP_CLEAR(InPorts_data);
    
	fp_entry	= eid;
    bcm_port = if_panel_to_sw(port);    
    BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
    
    PRINT_LOG(PRINT_VAL, "eid = 0x%x port = %d bcm_port = %d InPorts_data=0x%x",eid, port, bcm_port, InPorts_data);

	rv = bcm_field_qualify_InPorts(unit, fp_entry, InPorts_data, InPorts_mask);
    CHECK_BCM_RETURN_VALUE(rv)


	return rv;
}


int broadcom_fp_qual_ipaddrss(
	int eid, int mode, /*0: srcip, 1: dstip*/
	unsigned long ipaddress, 
	unsigned long netmask)
	
{
	int rv = RT_OK;
	int unit = 0;
	bcm_field_entry_t fp_entry;
	bcm_ip_t data;
	bcm_ip_t mask;

	#if 0
	char ipaddressStr[32];
	char netmaskStr[32];
	
	sprintf(ipaddressStr, "%u.%u.%u.%u", 
			ipaddress >> 24 & 0xff,
			ipaddress >> 16 & 0xff,
			ipaddress >> 8 & 0xff,
			ipaddress & 0xff);

	
	sprintf(netmaskStr, "%u.%u.%u.%u", 	 
			netmask >> 24 & 0xff,
			netmask >> 16 & 0xff,
			netmask >> 8 & 0xff,
			netmask & 0xff);
	#endif
//	fp_entry	= eid & 0xff;
	fp_entry	= eid;
	data			= ipaddress;
	mask			= netmask;
	//mask		= 0xffff;
	
	//PRINT_LOG(PRINT_VAL, "eid=%d mode=%d data=%d", eid, mode, data);
	if(mode == 0){
		/*bcmFieldQualifySrcIp*/
		rv = bcm_field_qualify_SrcIp(unit, fp_entry, data, mask);
		CHECK_BCM_RETURN_VALUE(rv)
	}else if(mode == 1){		
		rv = bcm_field_qualify_DstIp(unit, fp_entry, data, mask);
		CHECK_BCM_RETURN_VALUE(rv)
	}else
		return RT_ERR;

	
	return rv;

}


int broadcom_fp_qual_ip6addrss(
    int eid, int mode, /*0: srcip, 1: dstip*/
    struct in6_addr ip6address, 
    unsigned int prefix_len)
    
{
    int rv = RT_OK;
    int unit = 0;
    bcm_field_entry_t fp_entry;
    bcm_ip6_t data;
    bcm_ip6_t mask;   
    unsigned char ip6_string[INET6_ADDRSTRLEN]={0};

    //inet_ntop(AF_INET6,&ip6address, ip6_string, INET6_ADDRSTRLEN);

    //PRINT_LOG(PRINT_VAL, "ip6_string=%s prefix_len=%d ", ip6_string, prefix_len);
    //PRINT_LOG(PRINT_VAL, "eid=%d mode=%d ", eid, mode);
    
//  fp_entry    = eid & 0xff;
    fp_entry    = eid;
    memset(&data, 0, sizeof(data));
    memcpy(&data, &ip6address, sizeof(ip6address));
    
    memset(&mask, 0, sizeof(mask));    
    memset(&mask, 0xff, prefix_len/8);    
    
    if(mode == 0){
        /*bcmFieldQualifySrcIp*/
        rv = bcm_field_qualify_SrcIp6(unit, fp_entry, data, mask);
        CHECK_BCM_RETURN_VALUE(rv)
    }else if(mode == 1){
        rv = bcm_field_qualify_DstIp6(unit, fp_entry, data, mask);
        CHECK_BCM_RETURN_VALUE(rv)
    }else
        return RT_ERR;

    
    return rv;

}

int broadcom_fp_qual_user_def_data(
    int eid, int qual_id, struct acl_user_rule_entry *aclUserDefData)
    
{
    int rv = RT_OK;
    int unit = 0;
    bcm_field_entry_t fp_entry;
    unsigned int offset, datalen;
    unsigned char data[32]={0};
    unsigned char mask[32]={0};   

	//TODO
	return 0;	//not support
	
    fp_entry = eid;
    datalen = aclUserDefData->datalen;
    offset =  aclUserDefData->offset;
    
    PRINT_LOG(PRINT_VAL, "offset=%d datalen=%d qual_id=%d", offset, datalen, qual_id);
    
    memcpy(data, &aclUserDefData->ruledata, datalen);    
    memset(&mask, 0xff, datalen); 

    int i;
    printf("\r\n\r\n");
    for(i = 0; i < 32; i ++)
    {
        printf("%02x ", data[i]);
    }
    printf("\r\n\r\n");
    for(i = 0; i < 32; i ++)
    {
        printf("%02x ", mask[i]);
    } 
    printf("\r\n\r\n");
   
      
#if 0
    rv = bcm_field_qualify_data(unit, fp_entry, qual_id, data, mask, datalen);
    CHECK_BCM_RETURN_VALUE(rv)
#endif


//    rv = bcm_field_qualify_L2PayLoad(0,fp_entry,datalen,data,mask);
//    CHECK_BCM_RETURN_VALUE(rv)

//    int unit, 
//    bcm_field_entry_t eid, 
//    bcm_udf_id_t udf_id, 
//    int length, 
//    uint8 *data, 
//    uint8 *mask);   

//BCM_UDF_F_ADJUST_IP4_OPTIONS
//bcmUdfLayerL2Header
#if 1
    bcm_udf_t udf_info;
    bcm_udf_pkt_format_info_t pkt_format;
    bcm_udf_id_t udf_id;
    bcm_udf_alloc_hints_t hints;

    bcm_udf_t_init(&udf_info);
    
    udf_info.layer = bcmUdfLayerL2Header;
    udf_info.start = 0;
    udf_info.width = aclUserDefData->datalen*8;
    
    PRINT_LOG(PRINT_VAL, "flags = %d layer=%d start=%d width=%d ports = 0x%x", 
        udf_info.flags, 
        udf_info.layer, udf_info.start, udf_info.width,
        udf_info.ports);                                
    
    bcm_udf_pkt_format_info_t_init(&pkt_format);
    
    rv = bcm_udf_init(0);
    CHECK_BCM_RETURN_VALUE(rv)
    
    //bcm_udf_alloc_hints_t_init(&hints);
    
    rv = bcm_udf_create(0, &pkt_format, &udf_info, &udf_id);
    CHECK_BCM_RETURN_VALUE(rv)    

#endif

    PRINT_LOG(PRINT_VAL, "udf_id=%d", udf_id);
    
    rv = bcm_field_qualify_udf(0, fp_entry, udf_id, datalen, data, mask);
    CHECK_BCM_RETURN_VALUE(rv)

    return rv;

}    


int broadcom_fp_qual_macaddress(
	int eid,  int mode,
	struct acl_link_rule_src_mac_entry *datas)
{
	int rv = RT_OK;
	int unit = 0;
	bcm_field_entry_t fp_entry;
	bcm_mac_t data; 
	bcm_mac_t mask;

	if (NULL == datas)
		return RT_ERR;

//	fp_entry = eid & 0xff;
	fp_entry = eid;
	memcpy(data, datas->rule_link_match_src_mac_addr, sizeof(bcm_mac_t));
	memcpy(mask, datas->rule_link_match_src_mac_mask, sizeof(bcm_mac_t));
	if(mode == 0){
		rv = bcm_field_qualify_SrcMac(unit, fp_entry, datas->rule_link_match_src_mac_addr, datas->rule_link_match_src_mac_mask);
        CHECK_BCM_RETURN_VALUE(rv)

	}else if(mode == 1){		
		rv = bcm_field_qualify_DstMac(unit, fp_entry, datas->rule_link_match_src_mac_addr, datas->rule_link_match_src_mac_mask);
        CHECK_BCM_RETURN_VALUE(rv)

	}else
		return RT_ERR;
	

	return rv;	
	
}

int broadcom_fp_qual_ethernet_type(
	int eid, struct acl_link_rule_eth_type_entry *datas)
{
	int rv = RT_OK;
	int unit = 0;	
	bcm_field_entry_t fp_entry;
    uint16 data;
    uint16 mask;
	if (NULL == datas)
		return RT_ERR;
	
//	fp_entry	= eid & 0xff;
	fp_entry	= eid;
	data 	= datas->rule_link_match_eth_type;
	mask 	= 0xffff;
	
	rv = bcm_field_qualify_EtherType(unit, fp_entry, data, mask);
    CHECK_BCM_RETURN_VALUE(rv)

	
	return rv;	
}

int broadcom_fp_qual_mac_address(                                               
        int eid, int mode, /*0: src-mac, 1: dst-mac*/                           
        struct acl_advance_rule_ip_protocol_entry *datas)                       
{                                                                               
    int rv = RT_OK;                                                             
    int i;                                                                      
    int unit = 0;                                                               
    bcm_field_entry_t fp_entry;                                                 
    bcm_mac_t data;                                                             
    bcm_mac_t mask;                                                             
                                                                                
    fp_entry = eid;                                                             
    memcpy(data, datas->src_mac, sizeof(bcm_mac_t));                            
    memcpy(mask, datas->src_mac_mask, sizeof(bcm_mac_t)); 
    if (mode == 0) {                                                            
        rv = bcm_field_qualify_SrcMac(unit, fp_entry, datas->src_mac, datas->src_mac_mask);
        CHECK_BCM_RETURN_VALUE(rv);                                             
    } else if (mode == 1) {                                                     
        rv = bcm_field_qualify_DstMac(unit, fp_entry, datas->dst_mac, datas->dst_mac_mask);
        CHECK_BCM_RETURN_VALUE(rv);                                             
    } else {                                                                    
        return RT_ERR;                                                          
    }                                                                           
                                                                                
    return rv;                                                                  
}

int broadcom_fp_qual_outervlan(
	int eid, struct acl_link_rule_vlan_entry *datas)
{
	int rv = RT_OK;
	int unit = 0;
	bcm_field_entry_t fp_entry;
    bcm_vlan_t data;
    bcm_vlan_t mask;
//	char outervlanStr[32];
//	char vlanMaskStr[32];
//	
//	sprintf(outervlanStr, "0x%x", datas->rule_link_match_vlan_start);
//	strcpy(vlanMaskStr, "0x0fff");	/*the mask must be 0x0fff 16bit*/

//	fp_entry	= eid & 0xff;
	fp_entry	= eid;
	data	= datas->rule_link_match_vlan_start;
	mask	= 0x0fff;

	rv = bcm_field_qualify_OuterVlan(unit, fp_entry, data, mask);
    CHECK_BCM_RETURN_VALUE(rv)
	
	return rv;	
}

int broadcom_fp_qual_outervlanID(
	int eid, struct acl_link_vlan_attribute *datas)
{
	int rv = RT_OK;
	int unit = 0;
	bcm_field_entry_t fp_entry;
    bcm_vlan_t data;
    bcm_vlan_t mask;
	//char outervlanIDStr[16];
	//char vlanMaskStr[32];

	//sprintf(outervlanIDStr, "0x%x", datas->vlanID);
	//strcpy(vlanMaskStr, "0x0fff");	/*the mask must be 12 bit*/
//	fp_entry	= eid & 0xff;
	fp_entry	= eid;
	data	= datas->vlanID;
	mask	= 0x0fff;

	rv = bcm_field_qualify_OuterVlanId(unit, fp_entry, data, mask);
    CHECK_BCM_RETURN_VALUE(rv)

	return rv;
	
}


int broadcom_fp_qual_outervlan_Pri(
	int eid, struct acl_link_vlan_attribute *datas)
{
	int rv = RT_OK;
	int unit = 0;
	bcm_field_entry_t fp_entry;
	uint8 data;
	uint8 mask;
	//char outervlanPriStr[16];
	//char vlanMaskStr[32];


	//sprintf(outervlanPriStr, "0x%x", datas->vlanPri);
	//strcpy(vlanMaskStr, "0x07");  /*3 bit mask*/
//	fp_entry	= eid & 0xff;
	fp_entry	= eid;
	data	= datas->vlanPri;
	mask	= 0x07;

	rv = bcm_field_qualify_OuterVlanPri(unit, fp_entry, data, mask);
    CHECK_BCM_RETURN_VALUE(rv)

		
	return rv;	
}


int broadcom_fp_qual_innervlanID(
 	int eid, struct acl_link_vlan_attribute *datas)
{
	int rv = RT_OK;
	int unit = 0;
	bcm_field_entry_t fp_entry;
	bcm_vlan_t data;
	bcm_vlan_t mask;
	//char innervlanIDStr[16];
	//char vlanMaskStr[32];

	//sprintf(innervlanIDStr, "0x%x", datas->vlanID);
	//strcpy(vlanMaskStr, "0xfff");  /*12 bit mask*/
//	fp_entry	= eid & 0xff;
	fp_entry	= eid;
	data	= datas->vlanID;
	mask	= 0x0fff;

	rv = bcm_field_qualify_InnerVlanId(unit, fp_entry, data, mask);
    CHECK_BCM_RETURN_VALUE(rv)

	return rv;
		
}

int broadcom_fp_qual_innervlan_Pri(
	int eid, struct acl_link_vlan_attribute *datas)
{
	int rv = RT_OK;
	int unit = 0;
	bcm_field_entry_t fp_entry;
	uint8 data;
	uint8 mask;
//	char innervlanPriStr[16];
//	char vlanMaskStr[32];
//
//	sprintf(innervlanPriStr, "0x%x", datas->vlanPri);
//	strcpy(vlanMaskStr, "0x07");  /*3 bit mask */
//	fp_entry	= eid & 0xff;
	fp_entry	= eid;
	data	= datas->vlanPri;
	mask	= 0x07;

	rv = bcm_field_qualify_InnerVlanPri(unit, fp_entry, data, mask);
    CHECK_BCM_RETURN_VALUE(rv)

	return rv;
}

int broadcom_fp_qual_dscp(
	int eid, struct acl_advance_rule_dscp_entry *datas)
{
	int rv = RT_OK;
	int unit = 0;
	bcm_field_entry_t fp_entry;
	uint8 data;
	uint8 mask;	

    PRINT_LOG(PRINT_VAL, "rule_adv_match_dscp = 0x%x", datas->rule_adv_match_dscp);
    
	fp_entry = eid;
	data = datas->rule_adv_match_dscp << 2;//modified by Vincent
	mask = 0xfc;    
    
    PRINT_LOG(PRINT_VAL, "data = 0x%x", data);

	rv = bcm_field_qualify_DSCP(unit, fp_entry, data, mask);
    CHECK_BCM_RETURN_VALUE(rv)

	return rv;
}

int broadcom_fp_qual_tos(
	int eid, struct acl_advance_rule_tos_entry *datas)
{
	int rv = RT_OK;
	int unit = 0;
	bcm_field_entry_t fp_entry;
	uint8 data;
	uint8 mask;
	char tosIdStr[32];
	char tospmask[32];

	//sprintf(tosIdStr, "%d", datas->rule_adv_match_tos);
	//strcpy(tospmask, "0xff");
	
//	fp_entry	= eid & 0xff;
	fp_entry	= eid;
	data			= datas->rule_adv_match_tos;
	mask			= 0xff;

	rv = bcm_field_qualify_Tos(unit, fp_entry, data, mask);
    CHECK_BCM_RETURN_VALUE(rv)

	
	return rv;
}

int broadcom_fp_qual_l4srcport(
	int eid, struct acl_advance_rule_src_port_entry *datas)
{
	int rv = RT_OK;
	int unit = 0;
	bcm_field_entry_t fp_entry;
	bcm_l4_port_t data;
	bcm_l4_port_t mask;
//	char srcportStr[32];
//	char portStr[32];
//	char portmaskStr[32];


//	strcpy(portStr, "l4srcport");
//	sprintf(srcportStr, "0x%x", datas->rule_adv_match_src_port_start);
//	strcpy(portmaskStr, "0xff");	
//	fp_entry	= eid & 0xff;

	fp_entry	= eid;
	data	= datas->rule_adv_match_src_port_start;
	mask	= 0xffff;//modified by Vincent

	rv = bcm_field_qualify_L4SrcPort(unit, fp_entry, data, mask);
    CHECK_BCM_RETURN_VALUE(rv)

	return rv;

}

int broadcom_fp_qual_l4dstport(
	int eid, struct acl_advance_rule_dst_port_entry *datas)
{
	int rv = RT_OK;
	int unit = 0;
	bcm_field_entry_t fp_entry;
	bcm_l4_port_t data;
	bcm_l4_port_t mask;
//	char portStr[32];
//	char dstportStr[32];
//	char portmaskStr[32];

//	strcpy(portStr, "l4dstport");
//	sprintf(dstportStr, "0x%x", datas->rule_adv_match_dst_port_start);
//	strcpy(portmaskStr, "0xff");
//	fp_entry	= eid & 0xff;

	fp_entry	= eid;
	data	= datas->rule_adv_match_dst_port_start;
	mask	= 0xffff;//modified by Vincent

	rv = bcm_field_qualify_L4DstPort(unit, fp_entry, data, mask);
    CHECK_BCM_RETURN_VALUE(rv)

	return rv;

	
}


int broadcom_fp_qual_ipprotocol(
	int eid, struct acl_advance_rule_ip_protocol_entry *datas)
{
	int rv = RT_OK;
	int unit = 0;
	bcm_field_entry_t fp_entry;
	uint8 data;
	uint8 mask;
	char iprotoclStr[32];
	char protocltypeStr[32];
	char protocltypeMskStr[32];

//	strcpy(iprotoclStr, "IpProtocol");
//	fp_entry	= eid & 0xff;
	fp_entry	= eid;
    data    = datas->rule_adv_match_ip_protocol;
	mask	= 0xff;
    #if 0
	switch (datas->rule_adv_match_ip_protocol){
		
		case ACL_RULE_ADV_IP_PROTOCOL_EGP:
			sprintf(protocltypeStr, "%d", IP_PROTOCOL_EGP);
			data = IP_PROTOCOL_EGP;
			break;
		case ACL_RULE_ADV_IP_PROTOCOL_ICMP:
			sprintf(protocltypeStr, "%d", IP_PROTOCOL_ICMP);
			data = IP_PROTOCOL_ICMP;
			break;
		case ACL_RULE_ADV_IP_PROTOCOL_IGMP:
			sprintf(protocltypeStr, "%d", IP_PROTOCOL_IGMP);
			data = IP_PROTOCOL_IGMP;
			break;
		case ACL_RULE_ADV_IP_PROTOCOL_TCP:
			sprintf(protocltypeStr, "%d", IP_PROTOCOL_TCP);			
			data = IP_PROTOCOL_TCP;
			break;
		case ACL_RULE_ADV_IP_PROTOCOL_UDP:
			sprintf(protocltypeStr, "%d", IP_PROTOCOL_UDP);
			data = IP_PROTOCOL_UDP;
			break;
		default:
            PRINT_LOG(PRINT_VAL,"rule_adv_match_ip_protocol = %d ",datas->rule_adv_match_ip_protocol);
			return RT_ERR;	
	}
    #endif
    
//	strcpy(protocltypeMskStr, "0xff");	/*the mask must be 0xff*/
	rv = bcm_field_qualify_IpProtocol(unit, fp_entry, data, mask);
	if(rv)
		print_err(" Error, Set qualify l4 ip protocol failed.");
	
	return rv;
}

int broadcom_fp_qual_ipprecedence(
	int eid, struct acl_advance_rule_ip_precedence_entry *datas)
{
	int rv = RT_OK;
	int unit = 0;
	bcm_field_entry_t fp_entry;
	bcm_l4_port_t data;
	bcm_l4_port_t mask;
	char iprotoclStr[32];
	char protocltypeStr[32];
	char protocltypeMskStr[32];


        PRINT_LOG(PRINT_VAL, "rule_adv_match_ip_precedence = 0x%x", datas->rule_adv_match_ip_precedence);
	
	strcpy(iprotoclStr, "IpPreced");
//	fp_entry	= eid & 0xff;
	fp_entry	= eid;
	data = datas->rule_adv_match_ip_precedence << 5; //added by sivaranjan 10/06/24
	mask	= 0xe0;

	strcpy(protocltypeMskStr, "0xe0");	/*the mask must be 0xe0*/
	
	rv = bcm_field_qualify_DSCP(unit, fp_entry, data, mask);
    CHECK_BCM_RETURN_VALUE(rv)

	return rv;
}

int switch_fp_qual_entry_add(
	unsigned int aclID,
	unsigned int actionFlag,
	unsigned int bitmap)
{
	
	char buf[4] = {0};
	int i,j, k;
	int rv;
	short int ruleID_MODE;
	unsigned int eid=0, group_id = 0;
	bcm_field_entry_t fp_entry;
	unsigned int failedCount = 0;
	struct acl_advance_rule_tos_entry *pAclRuleTos;
	struct acl_advance_rule_src_port_entry *pAclRuleSrcPort;
	struct acl_advance_rule_src_ip_entry *pAclRuleSrcIP;
	struct acl_advance_rule_ip_protocol_entry	*pAclRuleIpPro;
	struct acl_advance_rule_ip_precedence_entry *pAclRuleIpPreced;
	struct acl_advance_rule_dst_ip_entry	*pAclRuleDstIp;
	struct acl_advance_rule_dst_port_entry	*pAclRuleDstPort;
	struct acl_advance_rule_dscp_entry	*pAclRuleDscp;
	struct acl_link_rule_vlan_entry *pAclRuleLinkVlan;
	struct acl_link_rule_src_mac_entry	*pAclRuleLinkSrcMac;
	struct acl_link_rule_dst_mac_entry	*pAclRuleLinkDstMac;
	struct acl_base_rule_entry	*pAclRuleBase;
	struct acl_link_rule_eth_type_entry *pAclRuleEthType;
	unsigned int ruleMergeFlag=0;
	
	struct acl_link_vlan_attribute *pAclRuleVlanAtt;
    unsigned char ip6_string[INET6_ADDRSTRLEN]={0};
    struct acl_base_rule_src_ip6_entry	*pAclRuleSrcIP6;
    struct acl_adv_rule_dst_ip6_entry	*pAclRuleDstIP6;
    struct acl_user_rule_entry	*pAclRuleUserData;

	rv = switch_acl_get_rule_merge_state(aclID, &ruleMergeFlag);

	/*qual match*/
	for (i = 0; i < MAX_ACL_RULE_LIST; i++)  
	{
		ACL_CHECK_RULE_EXIST_FUNC
		{
			if(ruleMergeFlag)
				k=0;
			else
				k=i;
			eid = switch_get_entry_id(aclID, i+1);
            
			if (eid != 0 && switch_acl_check_action_not_none(aclID, i+1))
			{	
				ruleID_MODE = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_index;
				PRINT_LOG(PRINT_VAL, "acl_rule=%d ruleID_MODE=0x%x", i+1, ruleID_MODE);
				/* need to recall broadcom_fp_qual_inport if the mode is ACL_QOS_OUTERVLAN_MODE*/
                /*modified by Vincent , all actions shoud add inport qset*/
				if (ACL_QOS_OUTERVLAN_MODE == actionFlag) 
                {
					//eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1);
//					eid = switch_get_entry_id(aclID, k+1);
					rv = broadcom_fp_qual_inport(eid, bitmap);
					if (rv != 0) {		
						print_err(" Error, acl qual match inport failed."); 
						failedCount = MAX_ACL_RULE_LIST;
						goto entry_group_install;
					}
				}
                #if 1
                else
                {
//					eid = switch_get_entry_id(aclID, k+1);
					rv = broadcom_fp_qual_inports(eid, bitmap);
					if (rv != 0) {		
						print_err(" Error, acl qual match inports failed."); 
						failedCount = MAX_ACL_RULE_LIST;
						goto entry_group_install;
					}                    
                }
                #endif
                
//                eid = switch_get_entry_id(aclID, k+1);
                
				PRINT_LOG(PRINT_VAL, "ruleID_MODE=%X, eid = 0x%x ", ruleID_MODE, eid);
				switch (ruleID_MODE) {
					case ACL_RULE_INDEX_BAS_SRC_IP:  /*source ip*/
					case ACL_RULE_INDEX_ADV_SRC_IP: /*source ip*/
						pAclRuleSrcIP = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1); 
						rv = broadcom_fp_qual_ipaddrss(eid, 0, 
										   pAclRuleSrcIP->rule_adv_match_src_ip,
										   pAclRuleSrcIP->rule_adv_match_src_wild_ip);
						if(rv != 0){
								print_err(" Error, acl qual match source ip failed."); 
								failedCount = MAX_ACL_RULE_LIST;
								goto entry_group_install;
						} 
						break;

					case ACL_RULE_INDEX_BAS_SRC_IP6:  /*source ip*/
					case ACL_RULE_INDEX_ADV_SRC_IP6: /*source ip*/
						pAclRuleSrcIP6 = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1); 
						rv = broadcom_fp_qual_ip6addrss(eid, 0, 
										   pAclRuleSrcIP6->ip6_address,
										   pAclRuleSrcIP6->prefix_len);
						if(rv != 0){
								print_err(" Error, acl qual match ip6 address failed."); 
								failedCount = MAX_ACL_RULE_LIST;
								goto entry_group_install;
						} 
						break;    

					case ACL_RULE_INDEX_ADV_DST_IP6: /*dst ip*/
						pAclRuleDstIP6 = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1); 
						rv = broadcom_fp_qual_ip6addrss(eid, 1, 
										   pAclRuleDstIP6->ip6_address,
										   pAclRuleDstIP6->prefix_len);
						if(rv != 0){
								print_err(" Error, acl qual match ip6 address failed."); 
								failedCount = MAX_ACL_RULE_LIST;
								goto entry_group_install;
						} 
						break;   

					case ACL_RULE_INDEX_USER_DEFINED: /*dst ip*/
						pAclRuleUserData = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1); 
						rv = broadcom_fp_qual_user_def_data(eid, g_qual_id, pAclRuleUserData);
						if(rv != 0){
								print_err(" Error, acl qual match user defined data failed."); 
								failedCount = MAX_ACL_RULE_LIST;
								goto entry_group_install;
						} 
						break;                              
						
					case ACL_RULE_INDEX_ADV_DST_IP: /*destination ip*/
						
						pAclRuleSrcIP = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1); 
						rv = broadcom_fp_qual_ipaddrss(eid, 1, 
										   pAclRuleSrcIP->rule_adv_match_src_ip,
										   pAclRuleSrcIP->rule_adv_match_src_wild_ip);
						if (rv != 0) {
							print_err(" Error, acl qual match destination ip failed "); 
							failedCount = MAX_ACL_RULE_LIST;
							goto entry_group_install;
						} 
						break;
						
					case ACL_RULE_INDEX_LNK_SRC_MAC: /*source mac*/
						pAclRuleLinkSrcMac = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1); 
						rv = broadcom_fp_qual_macaddress(eid, 0, pAclRuleLinkSrcMac);
						if (rv != 0) {
							print_err(" Error, acl qual match source mac failed ."); 
							failedCount = MAX_ACL_RULE_LIST;
							goto entry_group_install;
						} 
						
						break;
						
					case ACL_RULE_INDEX_LNK_DST_MAC: /*destination mac*/
						pAclRuleLinkSrcMac = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1); 
						rv = broadcom_fp_qual_macaddress(eid, 1, pAclRuleLinkSrcMac);
						if (rv != 0) {
							print_err(" Error, acl qual match dst mac failed."); 
							failedCount = MAX_ACL_RULE_LIST;
							goto entry_group_install;
						} 

						break;
						
					case ACL_RULE_INDEX_LNK_ETH_TYPE:  /*ethernet type*/
						pAclRuleEthType = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1);
						rv = broadcom_fp_qual_ethernet_type(eid, pAclRuleEthType);
						if (rv != 0) {
							print_err(" Error, acl qual match ethernet type failed."); 
							failedCount = MAX_ACL_RULE_LIST;
							goto entry_group_install;
						}
						break;
						
					case ACL_RULE_INDEX_LNK_VLAN:  /*outervlan*/
						pAclRuleLinkVlan = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1);
						rv = broadcom_fp_qual_outervlan(eid, pAclRuleLinkVlan);
						if (rv != 0) {
							print_err(" Error, acl qual match outer vlan failed."); 
							failedCount = MAX_ACL_RULE_LIST;
							goto entry_group_install;
						}
						break;
					case ACL_RULE_INDEX_LNK_OUT_VLAN_ID:
						pAclRuleVlanAtt = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1);
												
						rv = broadcom_fp_qual_outervlanID(eid, pAclRuleVlanAtt);
						if (rv != 0) {
							print_err(" Error, acl qual match outer vlan id failed."); 
							failedCount = MAX_ACL_RULE_LIST;
							goto entry_group_install;
						}
						break;
						
					case ACL_RULE_INDEX_LNK_OUT_VLAN_PRI:
						pAclRuleVlanAtt = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1);
						rv = broadcom_fp_qual_outervlan_Pri(eid, pAclRuleVlanAtt);
						if (rv != 0) {
							print_err(" Error, acl qual match outer vlan priority failed."); 
							failedCount = MAX_ACL_RULE_LIST;
							goto entry_group_install;
						}
						break;
					case ACL_RULE_INDEX_LNK_INN_VLAN_ID:
						pAclRuleVlanAtt = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1);
						rv = broadcom_fp_qual_innervlanID(eid, pAclRuleVlanAtt);
						if (rv != 0) {
							print_err(" Error, acl qual match inner vlan ID failed."); 
							failedCount = MAX_ACL_RULE_LIST;
							goto entry_group_install;
						}
						break;
						
					case ACL_RULE_INDEX_LNK_INN_VLAN_PRI:	
						pAclRuleVlanAtt = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1);
						rv = broadcom_fp_qual_innervlan_Pri(eid, pAclRuleVlanAtt);
						if (rv != 0) {
							print_err(" Error, acl qual match inner vlan priority failed."); 
							failedCount = MAX_ACL_RULE_LIST;
							goto entry_group_install;
						}
						break;
					case ACL_RULE_INDEX_ADV_SRC_PORT:  /*source port*/
						pAclRuleSrcPort = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1);
						rv = broadcom_fp_qual_l4srcport(eid, pAclRuleSrcPort);
						if (rv != 0) {
							print_err(" Error, acl qual match srcport failed."); 
							failedCount = MAX_ACL_RULE_LIST;
							goto entry_group_install;
						}
						break;
						
					case ACL_RULE_INDEX_ADV_DST_PORT: /*destination port*/
						pAclRuleDstPort = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1);
						rv = broadcom_fp_qual_l4dstport(eid, pAclRuleDstPort);
						if (rv != 0) {
							print_err(" Error, acl qual match dstport failed."); 
							failedCount = MAX_ACL_RULE_LIST;
							goto entry_group_install;
						}
						break;
						
					case ACL_RULE_INDEX_ADV_IP_PROTOCOL:  /*ip protocol*/
						pAclRuleIpPro = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1);
						rv = broadcom_fp_qual_ipprotocol(eid, pAclRuleIpPro);
						if (rv != 0) {
							print_err(" Error, acl qual match ipprotocol failed."); 
							failedCount = MAX_ACL_RULE_LIST;
							goto entry_group_install;
						}
						break;
					case ACL_RULE_INDEX_ADV_IP_PRECEDENCE:
						pAclRuleIpPreced = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1);
						rv = broadcom_fp_qual_ipprecedence(eid, pAclRuleIpPreced);
						if (rv != 0) {
							print_err(" Error, acl qual match ipprecedence failed."); 
							failedCount = MAX_ACL_RULE_LIST;
							goto entry_group_install;
						}
						break;
					case ACL_RULE_INDEX_ADV_DSCP:  /*dscp*/
						pAclRuleDscp = (acl_advance_rule_dscp_entry_t *)g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1);
						rv = broadcom_fp_qual_dscp(eid, pAclRuleDscp);
						if (rv != 0) {
							print_err(" Error, acl qual match dscp failed."); 
							failedCount = MAX_ACL_RULE_LIST;
							goto entry_group_install;
						}
						break;						
					case ACL_RULE_INDEX_ADV_TOS:   /*tos*/
						pAclRuleTos = g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer;
//						eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (k + 1);
						rv = broadcom_fp_qual_tos(eid, pAclRuleTos);
						if (rv != 0) {
							print_err(" Error, acl qual match tos failed."); 
							failedCount = MAX_ACL_RULE_LIST;
							goto entry_group_install;
						}
						break;
						
					default:
						break;
						
				}	 
			}
		}
	}

	return rv;

entry_group_install:
	rv = switch_fp_entry_uninstall(failedCount,aclID,actionFlag,k);  //
	return rv;
}

int broadcom_fp_rule_install(int eid)
{
	int unit = 0;
	int rv = 0;
	bcm_field_entry_t fp_entry;
//	fp_entry = eid & 0xff;
	fp_entry = eid;
	rv = bcm_field_entry_install(unit, fp_entry); 
    CHECK_BCM_RETURN_VALUE(rv)
	
	return rv;
	
}

int broadcom_fp_action_drop(
	unsigned int eID)
{
	/*action drop bcmFieldActionDrop*/

	int rv = RT_OK;
	int unit = 0;
	bcm_field_entry_t fp_entry;
	bcm_field_action_t	action;
	uint32				param0;
	uint32				param1;
	
//	fp_entry	= eID & 0xff;
	fp_entry	= eID;
	action		= bcmFieldActionDrop;
	param0		= 0;
	param1		= 0;
	rv = bcm_field_action_add(unit, fp_entry, action, param0, param1);
    CHECK_BCM_RETURN_VALUE(rv)
        
	return RT_OK;
	
}

int broadcom_fp_action_newcosq(
	int eID, unsigned int CosQNew)
{
/* modify the priority field: PrioPktNew*/   // TODO: @2013/01/11
/* mapping to the different queue filed: CosQNew*/
	int rv;
	int unit = 0;
	
/*- modify cos -*/
/*-mapping-*/
	bcm_field_entry_t	fp_entry; 
	bcm_field_action_t	action;
    uint32 				param0;
    uint32				param1;
//	fp_entry	= eID & 0xff;
	fp_entry	= eID;
	action		= bcmFieldActionCosQNew;
	param0		= CosQNew;
	param1		= 0;
	rv = bcm_field_action_add(unit, fp_entry, action, param0, param1);
    CHECK_BCM_RETURN_VALUE(rv)

	return 0;

	
}
int broadcom_fp_action_add(unsigned int eID, bcm_field_action_t action, uint32 param0)
{
	int rv;
	int unit = 0;
	bcm_field_entry_t	fp_entry;
	//bcm_field_action_t	action;
	uint32				param1;
	//	fp_entry	= eID & 0xff;
	fp_entry	= eID;
	//action	= bcmFieldActionRpDrop;
	//param0	= 0;
	param1	= 0;
	rv = bcm_field_action_add(unit, fp_entry, action, param0, param1);
	CHECK_BCM_RETURN_VALUE(rv)

		return 0;

}

int broadcom_fp_action_add_rpdrop(unsigned int eID)
{
	int rv;
	int unit = 0;
	bcm_field_entry_t	fp_entry; 
	bcm_field_action_t	action;
	uint32				param0;
	uint32				param1;
//	fp_entry	= eID & 0xff;
	fp_entry	= eID;
	action	= bcmFieldActionRpDrop;
	param0	= 0;
	param1	= 0;
	rv = bcm_field_action_add(unit, fp_entry, action, param0, param1);
    CHECK_BCM_RETURN_VALUE(rv)

	return 0;
	
}


int broadcom_fp_action_add_outervlan(unsigned int eID, unsigned short vlanid)
{
	int rv;
	int unit = 0;
	bcm_field_entry_t	fp_entry; 
	bcm_field_action_t	action;
	uint32				param0;
	uint32				param1;
	
//	fp_entry	= eID & 0xff;
	fp_entry	= eID;
	action 	= bcmFieldActionOuterVlanAdd;
	param0	= vlanid;
	param1	= 0;
	rv = bcm_field_action_add(unit, fp_entry, action, param0, param1);
	if (rv != BCM_E_NONE){
		print_err(" Error, %s (%d)", bcm_errmsg(rv), rv);
		return RT_ERR;
	}

	return 0;
	
}

int switch_acl_reconfig_outvlanid(
	int aclID, short vlanid)
{
	int i;
	int rv;
	unsigned int eid;

	for (i = 0; i < MAX_ACL_RULE_LIST; i++) 
	{  
		/*action add*/
		
		if ((ACL_RULE_INDEX_ORIG 
			!= g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_index)
			&& (NULL != g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer))
		{
            eid = switch_get_entry_id(aclID, i+1);     
            if (eid != 0 && switch_acl_check_action_not_none(aclID, i+1))
            { 
    			rv = broadcom_fp_action_add_outervlan(eid, vlanid);
    			if (rv != 0) {
    				print_err(" outervlan reconfig failed!");
    				return RT_ERR;
    			}

    			rv = broadcom_fp_rule_install(eid);
    			if (rv != 0) {
    				print_err(" outervlan reinstall failed!");
    				return RT_ERR;
    			}
            }
		}
	}

	return 0;
		
}

/*eg. fp policer create pi=1 mode=trtcm cbs=12 cir=25 ebs=25 eir=25 PacketBased=0*/
int broadcom_fp_policer_create(
	int eid, int cir, int cbs, int pir, int pbs, int *polid_out)
{
	printf("cir=%d cbs=%d pir=%d pbs=%d,eid = %d,%s,%d,\r\n", cir, cbs, pir, pbs,eid,__func__,__LINE__);
	PRINT_LOG(PRINT_VAL, "cir=%d cbs=%d pir=%d pbs=%d", cir, cbs, pir, pbs);
	int rv;
	int unit = 0;
    parse_table_t           pt;
    bcm_policer_config_t    pol_cfg;
    bcm_policer_t           polid = -1;
    bcm_policer_mode_t      mode;
    int                     color_blind;
    int                     color_merge_or = 0;
    int                     packet_based = 0;
    int                     pool_id_given = 0;

    mode = bcmPolicerModeTrTcm;
    color_blind = 0;
    bcm_policer_config_t_init(&pol_cfg);
	polid = eid & 0xff;

	pol_cfg.ckbits_burst	= cbs;
	pol_cfg.ckbits_sec		= cir;
	pol_cfg.pkbits_burst	= pbs;
	pol_cfg.pkbits_sec		= pir;

    /* Parse command option arguments */
    parse_table_init(unit, &pt);
    parse_table_add(&pt, "PolId", PQ_DFL|PQ_INT, 0, &polid, NULL);
    parse_table_add(&pt, "ColorBlind", PQ_DFL|PQ_INT, 0, &color_blind, NULL);
    parse_table_add(&pt, "ColorMergeOr", PQ_DFL|PQ_INT, 0, 
                    &color_merge_or, NULL);
    parse_table_add(&pt, "PoolIdGiven", PQ_DFL|PQ_INT, 0, &pool_id_given, NULL);
    parse_table_add(&pt, "Mode", PQ_DFL | PQ_MULTI, 0,
                    (void *)&mode, policermode_text);
    parse_table_add(&pt, "cbs", PQ_DFL|PQ_INT, 0, 
                    &pol_cfg.ckbits_burst, NULL);
    parse_table_add(&pt, "cir", PQ_DFL|PQ_INT, 0, 
                    &pol_cfg.ckbits_sec, NULL);
    parse_table_add(&pt, "ebs", PQ_DFL|PQ_INT, 0, 
                    &pol_cfg.pkbits_burst, NULL);
    parse_table_add(&pt, "eir", PQ_DFL|PQ_INT, 0, &pol_cfg.pkbits_sec, NULL);
    parse_table_add(&pt, "PoolId", PQ_DFL|PQ_INT, 0, &pol_cfg.pool_id, NULL);
    parse_table_add(&pt, "PacketBased", PQ_DFL|PQ_INT, 0, &packet_based, NULL);

    if (mode == bcmPolicerModeCount) {
        print_err(" Error, Invalid policer mode(%d)", mode);

    } else {
        pol_cfg.mode = mode;
    }

    if (polid >= 0) {
        pol_cfg.flags |= (BCM_POLICER_WITH_ID | BCM_POLICER_REPLACE);
    }

    if (color_blind) {
        pol_cfg.flags |= (BCM_POLICER_COLOR_BLIND);
    }

    if (color_merge_or) {
        pol_cfg.flags |= (BCM_POLICER_COLOR_MERGE_OR);
    }

    if (packet_based) {
        pol_cfg.flags |= (BCM_POLICER_MODE_PACKETS);
    }
    if (pool_id_given) {
        pol_cfg.flags |= (BCM_POLICER_WITH_POOL_ID);
    }

	if((rv = bcm_policer_init(0)) != BCM_E_NONE){
        print_err(" Error, Policer init. (%d) (%s)", rv, bcm_errmsg(rv));
        return RT_ERR;
	}
		

    if ((rv = bcm_policer_create(unit, &pol_cfg, &polid)) != BCM_E_NONE) {
        print_err(" Error, Policer add failed. (%d) (%s)", rv, bcm_errmsg(rv));
        return RT_ERR;
    }

    if (!(pol_cfg.flags & BCM_POLICER_WITH_ID)) {
        print_err(" Error, Policer created with id: %d", polid);
		return RT_ERR;
    }

    *polid_out = polid;
    
	return RT_OK;

}




int broadcom_fp_policer_attach(unsigned int eid, int policer_id)
{

	int rv;
	int unit = 0;
	char                    *param;
	parse_table_t           pt;
	cmd_result_t            retCode;
	bcm_policer_t           polid = -1;
	bcm_field_entry_t       fp_entry = -1; 
	int                     level = 0;

//	fp_entry	= eid & 0xff;
//	polid		= eid & 0xff;
	fp_entry	= eid;
//	polid 	= eid;
    polid = policer_id;

	/* Parse command option arguments */
	parse_table_init(unit, &pt);
	parse_table_add(&pt, "PolId", PQ_DFL|PQ_INT, 0, &polid, NULL);
	parse_table_add(&pt, "entry", PQ_DFL|PQ_INT, 0, &fp_entry, NULL);
	parse_table_add(&pt, "level", PQ_DFL|PQ_INT, 0, &level, NULL);

    PRINT_LOG(PRINT_VAL,"policer_id = %d, level = %d",policer_id, level);

	if(polid < 0){
	    print_err(" Error,Invalid policer id specified");
	    return RT_ERR;
	}
	
  if(fp_entry< 0){
       print_err(" Error,Invalid entry id specified");
      return RT_ERR;
  }
  
  if((level >= _FP_POLICER_LEVEL_COUNT) || (level < 0)) {
       print_err(" Error,Invalid level specified");
      return RT_ERR;
  }

	rv = bcm_field_entry_policer_attach(unit, fp_entry, level, polid);
	if(rv != BCM_E_NONE) {
		print_err(" Error:eid=%d, level=%d, polid=%d failed [%s]", fp_entry, level, polid, bcm_errmsg(rv));
		return RT_ERR;
	}
	
	return 0;
}


int switch_acl_action_add(
	int actionFlag,
	int aclID,
	unsigned long value0, 
	unsigned long value1, sw_acl_config_msg *msg)
{

	int i,j, k;
	int rv, param0 = 0;
	short int ruleID_MODE;
	unsigned int eid=0, group_id = 0;
	unsigned int failedCount = 0;
	unsigned int ruleMergeFlag=0;
	unsigned long cir,cbs,pir,pbs;
	bcm_field_action_t action;

	pir         = msg->pir;
	pbs         = msg->pbs;

	rv = switch_acl_get_rule_merge_state(aclID, &ruleMergeFlag);
	if (actionFlag == PACKET_FILTER_MODE) {   
		/*just normal install  : deny or permit*/
		for (i = 0; i < MAX_ACL_RULE_LIST; i++) {  
			/*action add*/
			ACL_CHECK_RULE_EXIST_FUNC
			{
				eid = switch_get_entry_id(aclID, i+1);
				if (eid !=0 && switch_acl_check_action_not_none(aclID, i+1))
					/*just install action  deny */
					if (ACL_RULE_ACTION_DENY == g_acl_array[aclID - 1].acl_rule[i].acl_rule_action)
					{
						if(ruleMergeFlag){
							i = 0;
						}
						//eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (i + 1);                        

						rv = broadcom_fp_action_drop(eid);
						if (rv != 0) {
							print_err(" Error, fp action eid %d add failed ", i + 1); 
							failedCount = MAX_ACL_RULE_LIST;
							goto entry_group_install;
						}

						if(ruleMergeFlag){
							return RT_OK;
						}
					}
			}
		}
	}
	else if (actionFlag == ACL_QOS_COS_MODE) {	
		/* need change cosq*/
		for (i = 0; i < MAX_ACL_RULE_LIST; i++) {  
			/*action changed new cosq*/			
			ACL_CHECK_RULE_EXIST_FUNC
			{
				eid = switch_get_entry_id(aclID, i+1);
				if (eid !=0 && switch_acl_check_action_not_none(aclID, i+1))
					/*just install action  deny */
					//if (ACL_RULE_ACTION_DENY == g_acl_array[aclID - 1].acl_rule[i].acl_rule_action)
				{
					//					eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (i + 1);                     

					rv = broadcom_fp_action_newcosq(eid, value0);
					if (rv != 0) {
						//printf(" fp action eid %s add failed !");
						print_err(" Error, fp action eid %d changed new cosq failed ", i + 1); 
						failedCount = MAX_ACL_RULE_LIST;
						goto entry_group_install;
					}
				}
			}
		}

	}
	else if (actionFlag == ACL_QOS_RATELIMIT_MODE) {  
		/* set ratelimit */
		/* braodcom_fp_meter_create */
		for (i = 0; i < MAX_ACL_RULE_LIST; i++) { 

			ACL_CHECK_RULE_EXIST_FUNC
			{
				eid = switch_get_entry_id(aclID, i+1);
				if (eid !=0 && switch_acl_check_action_not_none(aclID, i+1))
				{
					//					eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (i + 1);

					int policer_id = -1;
					rv = broadcom_fp_policer_create(eid,value0, value1, pir, pbs, &policer_id);
					if (rv != 0) {
						print_err(" Error, policer create failed ");
						failedCount = MAX_ACL_RULE_LIST;
						goto entry_group_install;
					}
					switch(msg->conform_action) {
						case DROP:
							action = bcmFieldActionGpDrop;
							break;
						case COPY_TO_COPY:
							action = bcmFieldActionGpCopyToCpu;
							break;
						case TRANSMIT:
							action = bcmFieldActionGpDropCancel;
							break;
						default :
							action = bcmFieldActionGpDscpNew;
							param0 = msg->conform_dscp;
							break;
					}
					rv = broadcom_fp_action_add(eid,action,param0);
				        param0 = 0;

					switch(msg->exceed_action) {
						case DROP:
							action = bcmFieldActionYpDrop;
							break;
						case  COPY_TO_COPY:
							action  = bcmFieldActionYpCopyToCpu;
							break;
						case  TRANSMIT:
							action = bcmFieldActionYpDropCancel;
							break;
						default :
							action = bcmFieldActionYpDscpNew;
							param0 = msg->exceed_dscp;
							break;
					}
					rv = broadcom_fp_action_add(eid,action,param0);
				        param0 = 0;

					switch(msg->violate_action) {
						case DROP:
							action = bcmFieldActionRpDrop;
							break;
						case COPY_TO_COPY:
							action  = bcmFieldActionRpCopyToCpu;
							break;
						case TRANSMIT:
							action = bcmFieldActionRpDropCancel;
							break;
						default :
							action = bcmFieldActionRpDscpNew;
							param0 = msg->violate_dscp;
							break;
					}
					rv = broadcom_fp_action_add(eid,action,param0);
				        param0 = 0;

					PRINT_LOG(PRINT_VAL,"policer_id = %d",policer_id);

					rv = broadcom_fp_policer_attach(eid,policer_id);
					if (rv != 0) {
						print_err(" Error, policer attach failed. (%d)", rv);
						failedCount = MAX_ACL_RULE_LIST;
						goto entry_group_install;
					}

					/* if set the ratelimt, must add action rpdrop */
					//rv = broadcom_fp_action_add_rpdrop(eid);
					if (rv != 0) {
						print_err(" Error, fp rateLimit set eid %d rpdrop failed. (%d)", i + 1, rv); 
						failedCount = MAX_ACL_RULE_LIST;
						goto entry_group_install;
					}

				}
			}
		}
	}
	else if (actionFlag == ACL_QOS_OUTERVLAN_MODE) {  
		/* add outervlan*/
		for (i = 0; i < MAX_ACL_RULE_LIST; i++) { 

			ACL_CHECK_RULE_EXIST_FUNC
			{

				eid = switch_get_entry_id(aclID, i+1);
				if (eid !=0 && switch_acl_check_action_not_none(aclID, i+1))
				{
					//vlanid = g_acl_array[aclID - 1].vlanatt.vlanid;
					//					eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (i + 1);                      
					rv = broadcom_fp_action_add_outervlan(eid, value0);
					if (rv != 0) {
						print_err(" Error, fp action eid %d add outervlan failed ", i + 1); 
						failedCount = MAX_ACL_RULE_LIST;
						goto entry_group_install;
					}
					//printf("kevin %s,%d", __func__, __LINE__);
				}
			}
		}
	}
	else if(actionFlag == ACL_QOS_REDIRECT_MODE){
		/* action redirect port*/
		for (i = 0; i < MAX_ACL_RULE_LIST; i++) { 

			ACL_CHECK_RULE_EXIST_FUNC
			{
				eid = switch_get_entry_id(aclID, i+1);
				if (eid !=0 && switch_acl_check_action_not_none(aclID, i+1))
				{
					//vlanid = g_acl_array[aclID - 1].vlanatt.vlanid;
					//					eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (i + 1);                    
					rv = broadcom_fp_action_add_redirect(eid, value0);
					if (rv != 0) {
						print_err("Error, fp action eid(%d) redirect failed ", i + 1); 
						failedCount = MAX_ACL_RULE_LIST;
						goto entry_group_install;
					}
				}
			}
		}
	}
	else if(actionFlag == ACL_QOS_MIRROR_MODE){
		/* action redirect port*/
		for (i = 0; i < MAX_ACL_RULE_LIST; i++) { 

			ACL_CHECK_RULE_EXIST_FUNC
			{
				eid = switch_get_entry_id(aclID, i+1);
				if (eid !=0 && switch_acl_check_action_not_none(aclID, i+1))
				{
					//vlanid = g_acl_array[aclID - 1].vlanatt.vlanid;
					//					eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (i + 1); 

					rv = broadcom_fp_action_add_mirror(eid, value0);
					if (rv != 0) {
						print_err("Error, fp action eid(%d) redirect failed ", i + 1); 
						failedCount = MAX_ACL_RULE_LIST;
						goto entry_group_install;
					}
				}
			}
		}
	}
	else if(actionFlag == ACL_QOS_IPPRE_MODE){
		/* action redirect port*/
		for (i = 0; i < MAX_ACL_RULE_LIST; i++) { 

			ACL_CHECK_RULE_EXIST_FUNC
			{
				eid = switch_get_entry_id(aclID, i+1);
				if (eid !=0 && switch_acl_check_action_not_none(aclID, i+1))
				{
					//vlanid = g_acl_array[aclID - 1].vlanatt.vlanid;
					//					eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (i + 1); 

					rv = broadcom_fp_action_add_ippre(eid, value0);
					if (rv != 0) {
						print_err("Error, fp action eid(%d) redirect failed ", i + 1); 
						failedCount = MAX_ACL_RULE_LIST;
						goto entry_group_install;
					}
				}
			}
		}
	}
	else if(actionFlag == ACL_QOS_DSCP_MODE){
		/* action DSCP port*/
		for (i = 0; i < MAX_ACL_RULE_LIST; i++) { 

			ACL_CHECK_RULE_EXIST_FUNC
			{
				eid = switch_get_entry_id(aclID, i+1);
				if (eid !=0 && switch_acl_check_action_not_none(aclID, i+1))
				{
					//vlanid = g_acl_array[aclID - 1].vlanatt.vlanid;
					//					eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (i + 1); 

					rv = broadcom_fp_action_add_dscp(eid, value0);
					if (rv != 0) {
						print_err("Error, fp action eid(%d) redirect failed ", i + 1); 
						failedCount = MAX_ACL_RULE_LIST;
						goto entry_group_install;
					}
				}
			}
		}
	}
	else{	 // TODO: /*need to extend other functions*/
		/* now do nothing*/

	}

	return RT_OK;

entry_group_install:
	rv = switch_fp_entry_uninstall(failedCount, aclID, actionFlag, i);
	return rv;

}


/********************************************************
fp init
fp qset clear
	
#"EtherType" see BCM_FIELD_QUALIFY_STRINGS if field.h
fp qset add EtherType
	
#the first 1 is the priority, 
#the second 1 is gid
fp group create 1 1 	
			
	
#the first 1 is the gid, 
#the second 1 is eid -->entry ID
fp entry create 1 1 	
	
#the 1 is eid 
fp qual 1 EtherType 0x0800 0xffff
	
#the first 1 is eid, p0=0x1, p1=0x1, 
#action --> see BCM_FIELD_ACTION_STRINGS in field.h
fp action add 1 copytocpu 1 1		
	
#the  1 is eid -->entry ID
fp install 1						
********************************************************/

int switch_acl_user_install_entry_and_group(sw_acl_config_msg *msg)
{
	int i,j, k;
	int rv;
	short int ruleID_MODE;
	unsigned int eid=0, group_id = 0, fp_group, fp_entry;
	unsigned int failedCount = 0;
	unsigned int ruleMergeFlag = 0;
	unsigned int aclID;
	unsigned int bitmap;
	int actionFlag;
	unsigned long value0;
	unsigned long value1;
	unsigned long cir,cbs,pir,pbs;
	bcm_field_qset_t qset;

	//return 0;	//no use.

	aclID 		= msg->acl_index;
	bitmap		= msg->acl_port;
	actionFlag 	= msg->actionFlag;
	value0		= msg->value0;
	value1		= msg->value1;

#if 0
	BCM_FIELD_QSET_INIT(qset);

	/*eg. bcmFieldQualifyEtherType*/
	rv = switch_fp_qset_add(&qset, aclID, actionFlag);
	if (rv != 0) {
		print_err(" Error, ACL qset add failed.");
		return RT_ERR;
	}

	g_qset = &qset;
#endif

	/*create a group with priority= 0; mode=0*/
	rv = switch_fp_group_create(&qset, aclID, bitmap, actionFlag);
	if (rv != 0) {
		print_err(" Error, ACL group create failed.");
		return RT_ERR;
	}

	rv = switch_acl_get_rule_merge_state(aclID, &ruleMergeFlag);
	if(ruleMergeFlag){
		/*entry create*/
		for (i = 0; i < MAX_ACL_RULE_LIST; i++){  
			ACL_CHECK_RULE_EXIST_FUNC
			{
				if(switch_acl_check_action_not_none(aclID, i+1))
				{	
					if(actionFlag == PACKET_FILTER_MODE 
							&&ACL_RULE_ACTION_DENY != g_acl_array[aclID - 1].acl_rule[i].acl_rule_action)
					{                    
						print_err("Error, the rule action should be deny in the packet filter mode."); 
						continue;
					}  

					if(actionFlag != PACKET_FILTER_MODE 
							&&ACL_RULE_ACTION_PERMIT != g_acl_array[aclID - 1].acl_rule[i].acl_rule_action)
					{                    
						print_err("Error, the rule action should be permit in the qos mode."); 
						continue;
					}                          
					/*the eid is unique*/
					//					eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (0 + 1);
					//                  eid = switch_get_entry_id(aclID, i+1);//0+1????
					eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (i+1);  /*the eid is unique for all rules*/

					group_id = switch_get_group_id(aclID);					
					rv = broadcom_fp_entry_create(group_id, eid);
					if(rv){
						print_err(" Error, ACL entry(%d) create failed.", eid); 
#if 1
						failedCount = 0;
						rv = switch_fp_entry_uninstall(failedCount, aclID, actionFlag,i);
						if(rv){
							print_err(" Error, ACL entry(%d) uninstall failed.", eid); 
							return RT_ERR;
						}
#endif
						return RT_ERR;
					} 
					switch_set_entry_id(aclID, i+1, eid);                    

					break;
				}

			}

		}

	}else{
		/*entry create*/
		for (i = 0; i < MAX_ACL_RULE_LIST; i++) {
			ACL_CHECK_RULE_EXIST_FUNC
			{		
				if (switch_acl_check_action_not_none(aclID, i+1))
				{
					if(actionFlag == PACKET_FILTER_MODE 
							&&ACL_RULE_ACTION_DENY != g_acl_array[aclID - 1].acl_rule[i].acl_rule_action)
					{                    
						print_err("Error, the rule action should be deny in the packet filter mode."); 
						continue;
					} 

					if(actionFlag != PACKET_FILTER_MODE 
							&&ACL_RULE_ACTION_PERMIT != g_acl_array[aclID - 1].acl_rule[i].acl_rule_action)
					{                    
						print_err("Error, the rule action should be permit in the qos mode."); 
						continue;
					}                          
					//eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (i + 1);  /*the eid is unique*/
					//eid = switch_get_entry_id(aclID, i+1);  /*the eid is unique*/
					eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (i+1);  /*the eid is unique for all rules*/                    
					group_id = switch_get_group_id(aclID);
					rv = broadcom_fp_entry_create(group_id, eid);
					if (rv != 0) {
						print_err(" Error, ACL entry(%d) create failed.", eid); 
#if 1
						failedCount = 0;
						rv = switch_fp_entry_uninstall(failedCount, aclID, actionFlag,i);
						if(rv){
							print_err(" Error, ACL entry(%d) uninstall failed.", eid); 
							return RT_ERR;
						}
#endif
						return RT_ERR;
					}
					switch_set_entry_id(aclID, i+1, eid);
				}		    						
			}
		}
	}


	rv = switch_fp_qual_entry_add(aclID, actionFlag, bitmap);
	if (rv != 0) {
		print_err(" Error, ACL add qual failed.");
		return RT_ERR;
	}

	rv = switch_acl_action_add(actionFlag, aclID, value0, value1, msg);  
	if (rv != 0) {
		print_err(" Error, ACL add action failed.");
		return RT_ERR;
	}

	PRINT_LOG(PRINT_VAL, "rv=0x%x", rv);
	for (i = 0; i < MAX_ACL_RULE_LIST; i++) {  /*install */

		ACL_CHECK_RULE_EXIST_FUNC
		{
			eid = switch_get_entry_id(aclID, i+1);
			//rv = switch_acl_check_action_not_none(aclID, i+1);			
			if(eid && switch_acl_check_action_not_none(aclID, i+1))
			{
				if (actionFlag != PACKET_FILTER_MODE){  
					/*acl-qos*/					
					//eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (i + 1);	
					if (ACL_RULE_ACTION_PERMIT == g_acl_array[aclID - 1].acl_rule[i].acl_rule_action)
					{
						rv = broadcom_fp_rule_install(eid);
						if (rv != 0) {
							print_err("ACL entry(%d) install failed.", eid); 
							failedCount = MAX_ACL_RULE_LIST;
							goto entry_group_install;
						}
					}

				}else{
					/*packet-filter just install action deny */
					if (ACL_RULE_ACTION_DENY == g_acl_array[aclID - 1].acl_rule[i].acl_rule_action)
					{
						if(ruleMergeFlag){
							i = 0;
						}	
						//eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (i + 1);  
						rv = broadcom_fp_rule_install(eid);
						if (rv != 0) {
							print_err("ACL entry(%d) install failed.", eid); 
							failedCount = MAX_ACL_RULE_LIST;
							goto entry_group_install;
						}
						if(ruleMergeFlag){
							return 0;
						}	

					}
					//                    else if(ACL_RULE_ACTION_PERMIT == g_acl_array[aclID - 1].acl_rule[i].acl_rule_action){
					//                        print_err("Error, the rule action should be deny."); 
					//                        //goto entry_group_install;
					//                        failedCount = MAX_ACL_RULE_LIST;
					//                        switch_fp_entry_uninstall(failedCount, aclID, actionFlag, i);
					//                        return 1;
					//					}
					//                    else{
					//					}
				}
			}

		}
	}
	PRINT_LOG(PRINT_VAL, "rv=0x%x", rv);

	return rv;

entry_group_install:	
	rv = switch_fp_entry_uninstall(failedCount, aclID, actionFlag, i);
	if (rv) {
		print_err(" Error, ACL entry uninstall failed.");
		return RT_ERR;
	}
	return rv;
}


int user_clear_all_packer_filter(unsigned short aclID)
{
	int i;
	unsigned short acl_id = aclID;
	unsigned short aclIDInteger, aclIDPointer;
	unsigned short temp_bitmap = 0;

	return 0;
	
	aclIDInteger = acl_id / (sizeof(unsigned int) * 8);
	aclIDPointer = acl_id % (sizeof(unsigned int) * 8); 

	for (i = 0; i < MAX_PACKET_FILTER_NUM; i++) {

		g_packet_filter_acl_array[i].packet_filter_acl_table[aclIDInteger] = 
			CLR_BIT(g_packet_filter_acl_array[i].packet_filter_acl_table[aclIDInteger], aclIDPointer);
	}
	
	return 0;
}


int switch_acl_packet_filter_clear_table_bit_via_index(
	int acl_index, int table_index, int port)
{
	int id_index = switch_get_id_by_port(port);
	g_packet_filter_acl_array[port].packet_filter_acl_table[table_index-1] 
        = (CLR_BIT(g_packet_filter_acl_array[port].packet_filter_acl_table[table_index-1], acl_index));

	return RT_OK;	
}

int switch_acl_packet_filter_get_table_total_by_index(
	int port, int *acl_total)
{
	int id_index = switch_get_id_by_port(port);
	*acl_total = g_packet_filter_acl_array[port].packet_filter_acl_total;
	return RT_OK;
}

int switch_acl_packet_filter_set_table_total_via_index(
	int port, int num)
{
	int id_index = switch_get_id_by_port(port);
	g_packet_filter_acl_array[port].packet_filter_acl_total = num;

	return RT_OK;
}

int switch_acl_packet_filter_get_table_bit_by_index(
	int acl_index, int table_index, int port, int *tbl_bit)
{

	int id_index = switch_get_id_by_port(port);
	*tbl_bit = (GET_BIT(g_packet_filter_acl_array[port].packet_filter_acl_table[table_index-1], acl_index));

	
	PRINT_LOG(PRINT_VAL, "acl_index=%d table_index=%d", acl_index, table_index);
	if(*tbl_bit)	
		PRINT_LOG(PRINT_VAL, "port=%d tbl_bit=%d", port, *tbl_bit);
	return	RT_OK;
}

int switch_acl_packet_filter_set_table_bit_via_index(
	int acl_index, int table_index, int port)
{

	g_packet_filter_acl_array[port].packet_filter_acl_table[table_index-1] 
		= (SET_BIT(g_packet_filter_acl_array[port].packet_filter_acl_table[table_index-1], acl_index));

	return RT_OK;
}


int switch_acl_clear_port_install(
	int usAcl_id, int port)
{
	int rv = 0;
	int eid;
	int rule_id;
	int port_id;
	int install_port = 0;
	bcm_port_t bcm_port;
	bcm_pbmp_t	InPorts_data;
	bcm_pbmp_t  InPorts_mask;
	char flag;

	install_port = CLR_BIT(g_acl_array[usAcl_id - 1].acl_port_install, port);
	
    BCM_PBMP_CLEAR(InPorts_mask);
    BCM_PBMP_NEGATE(InPorts_mask, InPorts_mask);
    BCM_PBMP_CLEAR(InPorts_data);

	flag = 0;
	ForeachAllPort(port_id)
	{
		if(GET_BIT(install_port, port_id))
		{
			bcm_port = if_panel_to_sw(port_id);
			BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
			flag = 1;
		}
	}
	
	for(rule_id = 0; rule_id < MAX_ACL_RULE_LIST; rule_id++)
	{
		eid = g_acl_array[usAcl_id - 1].acl_rule[rule_id].acl_rule_entry_id;
		if(eid <= 0) continue;

		if(1 == flag)
		{
			rv = bcm_field_qualify_InPorts(0, eid, InPorts_data, InPorts_mask);
			if(rv != 0){
				print_err("==>[Error] qualify_InPorts fail, rv = %d!\r\n", rv);
				return rv;
			}
			rv = bcm_field_entry_install(0, eid);
			if(rv != 0){
				print_err("==>[Error] entry_install fail, rv = %d!\r\n", rv);
				return rv;
			}
		}
		else
		{
 			rv = bcm_field_qualifier_delete(0, eid, bcmFieldQualifyInPorts);
			if(rv != 0){
				print_err("==>[Error] qualifier_delete fail, rv = %d!\r\n", rv);
				return rv;
			}
			rv = bcm_field_entry_remove(0, eid);
			if(rv != 0){
				print_err("==>[Error] entry_remove fail, rv = %d!\r\n", rv);
				return rv;
			}
		}
	}

	g_acl_array[usAcl_id - 1].acl_port_install = install_port;
	
	return RT_OK;
}

void switch_clear_acl_install_flag (unsigned int usAcl_id)
{
	g_acl_array[usAcl_id - 1].install_flag = NO_INSTALLED_ACL;
}

int switch_acl_global_init(void)
{
	int i ,j;
	int rv = 0;
	int unit = 0;

    #if 0   //masked by mandy @20190517
	rv = bcm_field_init(unit);
	if (rv != BCM_E_NONE){
		print_err("Error, %s (%d)\n", bcm_errmsg(rv), rv);
		return RT_ERR;
	}
    #endif  //ended

	for( i = 0; i < MAX_ACL_NUM_ID; i++){
		g_acl_array[i].acl_id = ACL_ORIGIN_NUM_ID;
		g_acl_array[i].install_flag = NO_INSTALLED_ACL;
		g_acl_array[i].acl_time_range_id = TIME_RANGE_ORIGIN_NUM_ID;
		g_acl_array[i].acl_port_install = ORIGIN_PORT_INSTALL ;
		g_acl_array[i].acl_gp_id = ORIGIN_GROUP_ID;

		for(j = 0; j < MAX_RULE_NUM_ID; j++){
			g_acl_array[i].acl_rule[j].acl_rule_action = ACL_RULE_ACTION_NONE;
			g_acl_array[i].acl_rule[j].acl_rule_match_index =  ACL_RULE_INDEX_ORIG;
			#if 0
			g_acl_array[i].acl_rule[j].acl_rule_match_pointer = NULL;
			#else
            g_acl_array[i].acl_rule[j].acl_rule_entry_id =  0;
			memset(g_acl_array[i].acl_rule[j].acl_rule_match_pointer, 0x00, 16*sizeof(char));
			#endif
		}

		g_acl_array[i].acl_qos.acl_qos_cos = ORIG_ACL_QOS_COS;
		g_acl_array[i].acl_qos.acl_qos_dscp = ORIG_ACL_QOS_DSCP;
		g_acl_array[i].acl_qos.acl_qos_ipprecedence = ORIG_ACL_QOS_IPPRECEDENCE;
		g_acl_array[i].acl_qos.acl_qos_mirror = ORIG_ACL_QOS_MIRROR;
		g_acl_array[i].acl_qos.acl_qos_redirect = ORIG_ACL_QOS_REDIRECT;

		g_acl_array[i].RateLimit.burst = 0;
		g_acl_array[i].RateLimit.rate = 0;

		g_acl_array[i].vlanatt.vlanid =  0;
		g_acl_array[i].ruleMergeFlag = 0;

		
	}
	
	
	for(j=0; j<MAX_ACL_TIME_RANGE; j++){
		g_acl_time_range[j].time_range_id	= TIME_RANGE_ORIGIN_NUM_ID;
		#if 0 	/** update by witter #20180920 */
		g_acl_time_range[j].time_pointer	= NULL;
		#else
		memset(g_acl_time_range[j].acl_time_range_pointer, 0x00, 26*sizeof(char));
		#endif
	}


	memset(g_packet_filter_acl_array,0, sizeof(g_packet_filter_acl_array));


	return 0;

}

int switch_acl_packet_filter_all_del(void)
{
	int i, j = 0;
	int rv = 0;
	#if 0
	for( i = 0; i < MAX_ACL_NUM_ID; i++)
	{
		if(g_acl_array[i].acl_id != ACL_ORIGIN_NUM_ID){
			g_acl_array[i].acl_id = ACL_ORIGIN_NUM_ID;
			g_acl_array[i].install_flag = NO_INSTALLED_ACL;
			g_acl_array[i].acl_time_range_id = TIME_RANGE_ORIGIN_NUM_ID;
			g_acl_array[i].acl_port_install = ORIGIN_PORT_INSTALL ;
			g_acl_array[i].acl_gp_id = ORIGIN_GROUP_ID;

			for(j = 0; j < MAX_RULE_NUM_ID; j++){
				g_acl_array[i].acl_rule[j].acl_rule_action = ACL_RULE_ACTION_NONE;
				g_acl_array[i].acl_rule[j].acl_rule_match_index =  ACL_RULE_INDEX_ORIG;
				g_acl_array[i].acl_rule[j].acl_rule_match_pointer = NULL;
			}

			g_acl_array[i].acl_qos.acl_qos_cos = ORIG_ACL_QOS_COS;
			g_acl_array[i].acl_qos.acl_qos_dscp = ORIG_ACL_QOS_DSCP;
			g_acl_array[i].acl_qos.acl_qos_ipprecedence = ORIG_ACL_QOS_IPPRECEDENCE;
			g_acl_array[i].acl_qos.acl_qos_mirror = ORIG_ACL_QOS_MIRROR;
			g_acl_array[i].acl_qos.acl_qos_redirect = ORIG_ACL_QOS_REDIRECT;

			g_acl_array[i].RateLimit.burst = 0;
			g_acl_array[i].RateLimit.rate = 0;

			g_acl_array[i].vlanatt.vlanid =  0;
			g_acl_array[i].ruleMergeFlag = 0;	

		}
		else
			continue;
	}
		
	for(j=0; j<MAX_ACL_TIME_RANGE; j++){
		g_acl_time_range[j].time_range_id	= 0;
		g_acl_time_range[j].time_pointer	= NULL;
	}

	#endif
	memset(g_packet_filter_acl_array,0, sizeof(g_packet_filter_acl_array));

	return RT_OK;
}


int switch_acl_all_del(void)
{
	int i, j = 0;
	int rv = 0;
	int eid;
	
	for( i = 0; i < MAX_ACL_NUM_ID; i++)
	{
		if(g_acl_array[i].acl_id != ACL_ORIGIN_NUM_ID){
			g_acl_array[i].acl_id = ACL_ORIGIN_NUM_ID;
			g_acl_array[i].install_flag = NO_INSTALLED_ACL;
			g_acl_array[i].acl_time_range_id = TIME_RANGE_ORIGIN_NUM_ID;
			g_acl_array[i].acl_port_install = ORIGIN_PORT_INSTALL ;
			g_acl_array[i].acl_gp_id = ORIGIN_GROUP_ID;

			for(j = 0; j < MAX_RULE_NUM_ID; j++){
				eid = g_acl_array[i].acl_rule[j].acl_rule_entry_id;
				if(eid > 0)
				{
					rv = bcm_field_entry_destroy(0, eid);
					if(rv != 0){
						print_warn("==>[Error] acl[%d]rule[%d], entry_destroy fail, rv = %d!\r\n", i, j, rv);
						//return rv;
					}
					g_acl_array[i].acl_rule[j].acl_rule_entry_id = 0;
				}
				memset(&g_acl_array[i].acl_rule[j], 0x0, sizeof(acl_rule_entry_t));
				g_acl_array[i].acl_rule[j].acl_rule_action = ACL_RULE_ACTION_NONE;
				g_acl_array[i].acl_rule[j].acl_rule_match_index =  ACL_RULE_INDEX_ORIG;
				//g_acl_array[i].acl_rule[j].acl_rule_match_pointer = NULL;
				memset(g_acl_array[i].acl_rule[j].acl_rule_match_pointer, 0x00, sizeof(g_acl_array[i].acl_rule[j].acl_rule_match_pointer));
			}

			g_acl_array[i].acl_qos.acl_qos_cos = ORIG_ACL_QOS_COS;
			g_acl_array[i].acl_qos.acl_qos_dscp = ORIG_ACL_QOS_DSCP;
			g_acl_array[i].acl_qos.acl_qos_ipprecedence = ORIG_ACL_QOS_IPPRECEDENCE;
			g_acl_array[i].acl_qos.acl_qos_mirror = ORIG_ACL_QOS_MIRROR;
			g_acl_array[i].acl_qos.acl_qos_redirect = ORIG_ACL_QOS_REDIRECT;

			g_acl_array[i].RateLimit.burst = 0;
			g_acl_array[i].RateLimit.rate = 0;

			g_acl_array[i].vlanatt.vlanid =  0;
			g_acl_array[i].ruleMergeFlag = 0;	

		}
		else
			continue;
	}
		
	for(j=0; j<MAX_ACL_TIME_RANGE; j++){
		g_acl_time_range[j].time_range_id	= TIME_RANGE_ORIGIN_NUM_ID;
		#if 0	/** updata by witter #20180920 */
		g_acl_time_range[j].time_pointer	= NULL;
		#else
		memset(g_acl_time_range[j].acl_time_range_pointer, 0x00, 26*sizeof(char));
		#endif
	}

	memset(g_packet_filter_acl_array, 0x0, sizeof(g_packet_filter_acl_array));

	return RT_OK;
}

ipc_t sw_acl_cmd(int resp_mod, int cmd, char *data, int len)
{
	ipc_t rc = IPC_OK;
	acl_entry_t *vt = NULL;	
	packet_filter_entry_t *vt_paf = NULL;
    int shmid = 0;
	int shmid_paf = 0;
    
    sw_acl_config_msg *acl_msg = NULL;       
    acl_msg = (sw_acl_config_msg *)data;
	
    /*check data length*/
    if(len != sizeof(sw_acl_config_msg)){
        print_err("%s %d, unknown length, %d", __func__, __LINE__, len);
        return IPC_ERR_LEN;
    }

//	printf("%s[%d]. action=%d \n",__func__,__LINE__, acl_msg->action);
    switch(acl_msg->action){
	    case CMD_SWITCH_ACL_INIT:
			rc = sw_acl_cmd_init();
			break;
		case CMD_SWITCH_ACL_QSET_ADD:
			rc = sw_acl_cmd_qset_add(acl_msg->acl_ac_type);
			break;
		case CMD_SWITCH_ACL_CREATE_GROUP_ENTRY:
			rc = sw_acl_cmd_create_group_entry(acl_msg->acl_group, acl_msg->acl_entry);
			break;
		case CMD_SWITCH_ACL_QUALIFY_CONF:
			rc = sw_acl_cmd_qualify_conf(acl_msg->acl_entry, acl_msg->acl_ac_type, acl_msg->acl_data, acl_msg->acl_mask);
			break;
		case CMD_SWITCH_ACL_ACTION_ADD:
			rc = sw_acl_cmd_action_add(acl_msg->acl_entry, acl_msg->acl_ac_type, acl_msg->acl_p0, acl_msg->acl_p1);
			break;
		case CMD_SWITCH_ACL_INSTALL:
			rc = sw_acl_cmd_field_entry_install(acl_msg->acl_entry);
			break;
		case CMD_SWITCH_ACL_FIELD_GROUP_DEL:
			rc = sw_acl_cmd_field_group_entry_del(acl_msg->acl_group, acl_msg->acl_entry);
			break;
		case CMD_SWITCH_ACL_FIELD_GROUP_GET:
			rc = sw_acl_cmd_field_group_get(acl_msg->acl_group, acl_msg->msg);			
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_FIELD_ACTION_GET:
			rc = sw_acl_cmd_field_action_get(acl_msg->acl_entry, acl_msg->acl_ac_type, &acl_msg->acl_p0, &acl_msg->acl_p1);			
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case SWITCH_ACL_GLOBAL_INIT:
			rc = switch_acl_global_init();
			break;
		case CMD_SWITCH_ACL_ID_GET_BY_IDX:
			rc = switch_acl_get_id_by_index(acl_msg->acl_index, &acl_msg->rsv);			
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_ID_SET_VIA_IDX:
			rc = switch_acl_set_id_via_index(acl_msg->acl_index, acl_msg->rsv);
			break;
		case CMD_SWITCH_ACL_TIME_RANGE_GET_BY_IDX:			
			rc = switch_acl_time_range_get_id_by_index(acl_msg->acl_index, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_TIME_RANGE_SET_VIA_IDX:
			rc = switch_acl_time_range_set_id_via_index(acl_msg->acl_index, acl_msg->rsv);
			break;
		case CMD_SWITCH_ACL_TIME_RANGE_GET_POINTER_NULL_BY_IDX:
			rc = switch_acl_time_range_get_pointer_null_by_index(acl_msg->acl_index, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_GET_RATELIMIT_RATE_BY_IDX:
			rc = switch_acl_get_ratelimit_rate_by_index(acl_msg->acl_index, &acl_msg->value0);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_SET_RATELIMIT_RATE_VIA_IDX:
			rc = switch_acl_set_ratelimit_rate_via_index(acl_msg->acl_index, acl_msg->value0, acl_msg);
			break;
		case CMD_SWITCH_ACL_GET_RATELIMIT_BURST_BY_IDX:
			rc = switch_acl_get_ratelimit_burst_by_index(acl_msg->acl_index, &acl_msg->value1);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;			
		case CMD_SWITCH_ACL_SET_RATELIMIT_BURST_VIA_IDX:
			rc = switch_acl_set_ratelimit_burst_via_index(acl_msg->acl_index, acl_msg->value1);
			break;
		case CMD_SWITCH_ACL_RECONFIG_RATELIMIT_VIA_IDX:
			rc = switch_acl_reconfig_ratelimit(acl_msg->acl_index, acl_msg->value0, acl_msg->value1);
			break;
		case CMD_SWITCH_ACL_RECONFIG_ACTION_VIA_IDX:
			rc = switch_acl_reconfig_action(acl_msg->acl_index, acl_msg->rsv);
			break;
		case CMD_SWITCH_ACL_GET_OUTER_VLAN_BY_IDX:
			rc = switch_acl_get_outer_vlan_by_index(acl_msg->acl_index, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;		
		case CMD_SWITCH_ACL_SET_OUTER_VLAN_VIA_IDX:
			rc = switch_acl_set_outer_vlan_via_index(acl_msg->acl_index, acl_msg->rsv);
			break;
		case CMD_SWITCH_ACL_RECONFIG_OUTER_VLAN_VIA_IDX:
			rc = switch_acl_reconfig_outvlanid(acl_msg->acl_index, acl_msg->rsv);
			break;
		case CMD_SWITCH_ACL_GET_QOS_COS_BY_IDX:
			rc = switch_acl_get_qos_cos_by_index(acl_msg->acl_index, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;				
		case CMD_SWITCH_ACL_SET_QOS_COS_VIA_IDX:
			rc = switch_acl_set_qos_cos_via_index(acl_msg->acl_index, acl_msg->rsv);
			break;
			
		case CMD_SWITCH_ACL_GET_QOS_DSCP_BY_IDX:
			rc = switch_acl_get_qos_dscp_by_index(acl_msg->acl_index, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_SET_QOS_DSCP_VIA_IDX:
			rc = switch_acl_set_qos_dscp_via_index(acl_msg->acl_index, acl_msg->rsv);
			break;
		case CMD_SWITCH_ACL_RECONFIG_ACTION_DSCP_VIA_IDX:
			rc = switch_acl_reconfig_action_dscp(acl_msg->acl_index, acl_msg->rsv);
			break;
		case CMD_SWITCH_ACL_GET_QOS_IPPRECEDENCE_BY_IDX:
			rc = switch_acl_get_qos_ipprecedence_by_index(acl_msg->acl_index, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_SET_QOS_IPPRECEDENCE_VIA_IDX:
			rc = switch_acl_set_qos_ipprecedence_via_index(acl_msg->acl_index, acl_msg->rsv);
			break;
		case CMD_SWITCH_ACL_RECONFIG_ACTION_IPPRE_VIA_IDX:
			rc = switch_acl_reconfig_action_ippre(acl_msg->acl_index, acl_msg->rsv);
			break;
		case CMD_SWITCH_ACL_GET_QOS_REDIRECT_BY_IDX:
			rc = switch_acl_get_qos_redirect_by_index(acl_msg->acl_index, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_SET_QOS_REDIRECT_VIA_IDX:
			rc = switch_acl_set_qos_redirect_via_index(acl_msg->acl_index, acl_msg->rsv);
			break;
		case CMD_SWITCH_ACL_RECONFIG_ACTION_REDIRECT_VIA_IDX:
			rc = switch_acl_reconfig_action_redirect(acl_msg->acl_index, acl_msg->rsv);
			break;
		case CMD_SWITCH_ACL_GET_QOS_MIRROR_BY_IDX:
			rc = switch_acl_get_qos_mirror_by_index(acl_msg->acl_index, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;		
		case CMD_SWITCH_ACL_SET_QOS_MIRROR_VIA_IDX:
			rc = switch_acl_set_qos_mirror_via_index(acl_msg->acl_index, acl_msg->rsv);
			break;
		case CMD_SWITCH_ACL_RECONFIG_ACTION_MIRROR_VIA_IDX:
			rc = switch_acl_reconfig_action_mirror(acl_msg->acl_index, acl_msg->rsv);
			break;
		case CMD_SWITCH_ACL_RULE_GET_ID_BY_IDX:
			rc = switch_acl_rule_get_id_by_index(acl_msg->acl_index, acl_msg->rule_index, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_SET_ID_VIA_IDX:
			rc = switch_acl_rule_set_id_via_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->rsv);
			break;
		case CMD_SWITCH_ACL_CHECK_RULE_MATCH_POINTER:
			rc = switch_acl_check_rule_match_pointer(acl_msg->acl_index, acl_msg->rule_index, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_FREE_POINTER:
			rc = switch_acl_rule_free_pointer_via_index(acl_msg->acl_index, acl_msg->rule_index);
			break;
		case CMD_SWITCH_ACL_RULE_GET_ACTION_BY_IDX:
			rc = switch_acl_rule_get_action_by_index(acl_msg->acl_index, acl_msg->rule_index, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_SET_ACTION_VIA_IDX:
			rc = switch_acl_rule_set_action_via_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->rsv);
			break;
		case CMD_SWITCH_ACL_RULE_RETURN_POINTER_IDX:
			rc = switch_acl_rule_return_pointer_by_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->rsv, acl_msg->msg);			
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_CHECK_IDX_EXIST:
			rc = switch_acl_check_id_exist(acl_msg->acl_index, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		
		case CMD_SWITCH_ACL_RULE_MALLOC_POINTER_ADV_BASE_IP_VIA_IDX:			
			//rc = switch_acl_rule_malloc_pointer_adv_base_ip_via_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->acl_ptr);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_MALLOC_POINTER_TOS_VIA_IDX:			
			//rc = switch_acl_rule_malloc_pointer_tos_via_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->acl_ptr);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_MALLOC_POINTER_SRC_PORT_VIA_IDX:			
			//rc = switch_acl_rule_malloc_pointer_src_port_via_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->acl_ptr);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_MALLOC_POINTER_DST_PORT_VIA_IDX:
			//rc = switch_acl_rule_malloc_pointer_dst_port_via_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->acl_ptr);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_MALLOC_POINTER_IP_PRO_VIA_IDX:
			//rc = switch_acl_rule_malloc_pointer_ip_protocol_via_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->acl_ptr);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_MALLOC_POINTER_IP_PRE_VIA_IDX:
			//rc = switch_acl_rule_malloc_pointer_ip_precedence_via_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->acl_ptr);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
			break;
		case CMD_SWITCH_ACL_RULE_MALLOC_POINTER_SRC_IP_VIA_IDX:
			//rc = switch_acl_rule_malloc_pointer_src_ip_via_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->acl_ptr);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_MALLOC_POINTER_DST_IP_VIA_IDX:
			//rc = switch_acl_rule_malloc_pointer_dst_ip_via_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->acl_ptr);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_MALLOC_POINTER_DSCP_VIA_IDX:
			//rc = switch_acl_rule_malloc_pointer_dscp_via_index(acl_msg->acl_index, acl_msg->rule_index, &acl_msg->acl_ptr);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_MALLOC_POINTER_OUTER_VID_VIA_IDX:
			//rc = switch_acl_rule_malloc_pointer_outer_vlan_id_via_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->acl_ptr);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_MALLOC_POINTER_OUTER_VLAN_PRI_VIA_IDX:
			//rc = switch_acl_rule_malloc_pointer_outer_vlan_pri_via_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->acl_ptr);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_MALLOC_POINTER_INNER_VID_VIA_IDX:
			//rc = switch_acl_rule_malloc_pointer_inner_vlan_id_via_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->acl_ptr);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_MALLOC_POINTER_INNER_VLAN_PRI_VIA_IDX:
			//rc = switch_acl_rule_malloc_pointer_inner_vlan_pri_via_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->acl_ptr);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_MALLOC_POINTER_ETH_TYPE_VIA_IDX:
			//rc = switch_acl_rule_malloc_pointer_eth_type_via_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->acl_ptr);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_MALLOC_POINTER_SRC_MAC_VIA_IDX:
			//rc = switch_acl_rule_malloc_pointer_src_mac_via_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->acl_ptr);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_MALLOC_POINTER_DST_MAC_VIA_IDX:
			//rc = switch_acl_rule_malloc_pointer_dst_mac_via_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->acl_ptr);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_MALLOC_POINTER_VID_VIA_IDX:
			//rc = switch_acl_rule_malloc_pointer_vlan_via_index(acl_msg->acl_index, acl_msg->rule_index, acl_msg->acl_ptr);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_SET_POINTER_BASE_SRC_IP_VIA_IDX:
			rc = switch_acl_rule_set_pointer_base_src_ip_via_index(acl_msg);
			break;
		case CMD_SWITCH_ACL_RULE_SET_POINTER_BASE_SRC_IP6_VIA_IDX:
			rc = switch_acl_rule_set_pointer_base_src_ip6_via_index(acl_msg);
			break;  
		case CMD_SWITCH_ACL_RULE_SET_POINTER_ADV_SRC_IP6_VIA_IDX:
			rc = switch_acl_rule_set_pointer_adv_src_ip6_via_index(acl_msg);
			break;   
		case CMD_SWITCH_ACL_RULE_SET_POINTER_ADV_DST_IP6_VIA_IDX:
			rc = switch_acl_rule_set_pointer_adv_dst_ip6_via_index(acl_msg);
			break;    
		case CMD_SWITCH_ACL_RULE_SET_POINTER_USER_DEF_DATA_VIA_IDX:
			rc = switch_acl_rule_set_pointer_user_def_data_via_index(acl_msg);
			break;                 
		case CMD_SWITCH_ACL_RULE_SET_POINTER_ADV_TOS_VIA_IDX:
			rc = switch_acl_rule_set_pointer_adv_tos_via_index(acl_msg);
			break;	
		case CMD_SWITCH_ACL_RULE_SET_POINTER_ADV_SRCP_VIA_IDX:
			rc = switch_acl_rule_set_pointer_adv_srcp_via_index(acl_msg);
			break;	
		case CMD_SWITCH_ACL_RULE_SET_POINTER_DSTP_VIA_IDX:
			rc = switch_acl_rule_set_pointer_dstp_via_index(acl_msg);
			break;			
		case CMD_SWITCH_ACL_RULE_SET_POINTER_IP_PRO_VIA_IDX:
			rc = switch_acl_rule_set_pointer_ip_protocol_via_index(acl_msg);
			break;			
		case CMD_SWITCH_ACL_RULE_SET_POINTER_IP_PRO_IPADDR_VIA_IDX:
            rc = switch_acl_rule_set_pointer_ip_protocol_ipaddr_via_index(acl_msg);
            break;
		case CMD_SWITCH_ACL_RULE_SET_POINTER_IP_PRO_MACADDR_VIA_IDX:
            rc = switch_acl_rule_set_pointer_ip_protocol_macaddr_via_index(acl_msg);
            break;
        case CMD_SWITCH_ACL_RULE_SET_POINTER_IP_PRE_VIA_IDX:
			rc = switch_acl_rule_set_pointer_ip_precedence_via_index(acl_msg);
			break;			
		case CMD_SWITCH_ACL_RULE_SET_POINTER_DSCP_VIA_IDX:
			rc = switch_acl_rule_set_pointer_dscp_via_index(acl_msg);
			break;			
		case CMD_SWITCH_ACL_RULE_SET_POINTER_SRC_IP_VIA_IDX:
			rc = switch_acl_rule_set_pointer_src_ip_via_index(acl_msg);
			break;
		case CMD_SWITCH_ACL_RULE_SET_POINTER_DST_IP_VIA_IDX:
			rc = switch_acl_rule_set_pointer_dst_ip_via_index(acl_msg);
			break;
		case CMD_SWITCH_ACL_RULE_SET_POINTER_LINK_OUT_VLAN_VIA_IDX:
			rc = switch_acl_rule_set_pointer_link_out_vlan_via_index(acl_msg);
			break;
		case CMD_SWITCH_ACL_RULE_SET_POINTER_LINK_OUT_VLANPRI_VIA_IDX:
			rc = switch_acl_rule_set_pointer_link_out_vlanpri_via_index(acl_msg);
			break;
		case CMD_SWITCH_ACL_RULE_SET_POINTER_LINK_INNER_VLAN_VIA_IDX:
			rc = switch_acl_rule_set_pointer_link_inner_vlan_via_index(acl_msg);
			break;
		case CMD_SWITCH_ACL_RULE_SET_POINTER_LINK_INNER_VLANPRI_VIA_IDX:
			rc = switch_acl_rule_set_pointer_link_inner_vlanpri_via_index(acl_msg);
			break;		
		case CMD_SWITCH_ACL_RULE_SET_POINTER_LINK_VLAN_VIA_IDX:
			rc = switch_acl_rule_set_pointer_link_vlan_via_index(acl_msg);
			break;
		case CMD_SWITCH_ACL_RULE_SET_POINTER_LINK_ETHTYPE_VIA_IDX:
			rc = switch_acl_rule_set_pointer_link_ethtype_via_index(acl_msg);
			break;
		case CMD_SWITCH_ACL_RULE_SET_POINTER_LINK_SRC_MAC_VIA_IDX:
			rc = switch_acl_rule_set_pointer_link_src_mac_via_index(acl_msg);
			break;
		case CMD_SWITCH_ACL_RULE_SET_POINTER_LINK_DST_MAC_VIA_IDX:
			rc = switch_acl_rule_set_pointer_link_dst_mac_via_index(acl_msg);
			break;
		case CMD_SWITCH_ACL_GET_INSTALLED_FLAG_BY_IDX:
			rc = switch_acl_get_installed_flag_by_index(acl_msg->acl_index, &acl_msg->rsv);			
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_SET_INSTALLED_FLAG_VIA_IDX:
			rc = switch_acl_set_installed_flag_via_index(acl_msg->acl_index, acl_msg->rsv); 		
			break;			
		case CMD_SWITCH_ACL_GET_INSTALL_MODE_BY_IDX:
			rc = switch_acl_get_install_mode_by_index(acl_msg->acl_index, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_SET_INSTALL_MODE_VIA_IDX:
			rc = switch_acl_set_install_mode_via_index(acl_msg->acl_index, acl_msg->rsv);
			break;
		case CMD_SWITCH_ACL_GET_INSTALL_PORT_BIT_BY_IDX:
			rc = switch_acl_get_install_port_bit_by_index(acl_msg->acl_index, acl_msg->acl_port, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_SET_INSTALL_PORT_BIT_VIA_IDX:
			rc = switch_acl_set_install_port_bit_via_index(acl_msg->acl_index, acl_msg->acl_port); 		
			break;
		case CMD_SWITCH_ACL_PACKET_FILTER_GET_TABL_BIT_BY_IDX:
			rc = switch_acl_packet_filter_get_table_bit_by_index(acl_msg->acl_index, acl_msg->acl_tbl_idx, acl_msg->acl_port,  &acl_msg->rsv);			
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_GET_INSTALL_PORT_NUM_BY_IDX:
			rc = switch_acl_get_install_port_num_by_index(acl_msg->acl_index, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
		case CMD_SWITCH_ACL_SET_INSTALL_PORT_NUM_VIA_IDX:
			rc = switch_acl_set_install_port_num_via_index(acl_msg->acl_index, acl_msg->rsv);
			break;
		case CMD_SWITCH_ACL_PARSE_PBM_TO_PORT:
			rc = switch_parse_pbm_to_port(acl_msg->acl_port, acl_msg->msg);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_GET_MERGE_STATE:
			rc = switch_acl_get_rule_merge_state(acl_msg->acl_index, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_RULE_SET_MERGE_ENABLE:
			rc = switch_acl_set_rule_merge_enable(acl_msg->acl_index);
			break;		
		case CMD_SWITCH_ACL_RULE_SET_MERGE_DISABLE:
			rc = switch_acl_set_rule_merge_disable(acl_msg->acl_index);
			break;
		case CMD_SWITCH_ACL_CHECK_RULE_MATCH_IDX:
			rc = switch_acl_check_rule_match_index(acl_msg->acl_index, acl_msg->rule_index, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_USER_PACKET_FILTER_INSTALL_PORT_GET:			
			rc = user_get_packet_filter_install_port(acl_msg->acl_index, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_USER_ENTRY_GROUP_DEL:			
			rc = switch_acl_user_delete_entry_and_group(acl_msg->acl_index);
			break;
		case CMD_SWITCH_ACL_GROUP_ID_CLEAR:
			rc = switch_acl_clear_group_id(acl_msg->acl_index);
			break;
		case CMD_SWITCH_ACL_USER_ENTRY_GROUP_INSTALL:			
			rc = switch_acl_user_install_entry_and_group(acl_msg);
			break;
		case CMD_SWITCH_ACL_USER_PACKET_FILTER_ALL_CLEAR:
			rc = user_clear_all_packer_filter(acl_msg->acl_index);
			break;
		case CMD_SWITCH_ACL_PACKET_FILTER_GET_TBL_TOTAL_BY_IDX:
			rc = switch_acl_packet_filter_get_table_total_by_index(acl_msg->acl_port, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_PACKET_FILTER_SET_TBL_TOTAL_VIA_IDX:
			rc = switch_acl_packet_filter_set_table_total_via_index(acl_msg->acl_port, acl_msg->rsv);
			break;
		case CMD_SWITCH_ACL_PACKET_FILTER_SET_TBL_BIT_VIA_IDX:
			rc = switch_acl_packet_filter_set_table_bit_via_index(acl_msg->acl_index, acl_msg->acl_tbl_idx, acl_msg->acl_port);
			break;
		case CMD_SWITCH_ACL_PACKET_FILTER_CLEAR_TBL_BIT_VIA_IDX:
			rc = switch_acl_packet_filter_clear_table_bit_via_index(acl_msg->acl_index, acl_msg->acl_tbl_idx, acl_msg->acl_port);
			break;
		case CMD_SWITCH_ACL_PORT_INSTALL_CLEAR:
			rc = switch_acl_clear_port_install(acl_msg->acl_index, acl_msg->acl_port);
			break;
		case CMD_SWITCH_ACL_QOS_CONF_SHOW:
			vt = (acl_entry_t *)get_share_memory(&shmid, (key_t)KEY_GET_ACL_ALL, MAX_ACL_NUM_ID*sizeof(acl_entry_t));
     		memcpy(vt, g_acl_array, MAX_ACL_NUM_ID*sizeof(acl_entry_t));
			share_memory_remove(vt);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;	
		case CMD_SWITCH_ACL_PACKETFILTER_CONF_SHOW:			
			vt_paf = (packet_filter_entry_t *)get_share_memory(&shmid_paf, (key_t)KEY_GET_PACKET_FILTER_ALL, MAX_PACKET_FILTER_NUM*sizeof(packet_filter_entry_t));
			memcpy(vt_paf, g_packet_filter_acl_array, MAX_PACKET_FILTER_NUM*sizeof(packet_filter_entry_t));			
			share_memory_remove(vt_paf);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
		case CMD_SWITCH_ACL_ALL_DEL:
			rc = switch_acl_all_del();
			break;
		case CMD_SWITCH_ACL_PACKET_FILTER_ALL_DEL:
			rc = switch_acl_packet_filter_all_del();
			break;
         case CMD_SWITCH_ACL_SET_INSTALL_PORT_BIT_VIA_IDX_ALL:
              rc = switch_acl_set_install_port_bit_via_index_all(acl_msg);    
              break;


#if 1	/**add by witter #20180920*/
		case CMD_SWITCH_TIMERANGE_TABLE:		
			vt = (acl_entry_t *)get_share_memory(&shmid, (key_t)KEY_GET_TIMERANGE_ALL, MAX_ACL_TIME_RANGE*sizeof(acl_entry_t));

//			printf("%s[%d]. shmid=%d \n",__func__,__LINE__, shmid);
		
     		memcpy(vt, g_acl_time_range, MAX_ACL_TIME_RANGE*sizeof(acl_time_range_entry_t));
			share_memory_remove(vt);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;	

		case CMD_SWITCH_TIMERANGE_SET_ENTRY_VIA_IDX:
			rc = switch_time_range_set_entry_via_idx(acl_msg); 
			break;	
		case CMD_SWITCH_TIMERANGE_SET_ENTRY_NULL_VIA_IDX:
			rc = switch_time_range_set_entry_null_via_idx(acl_msg->rsv);
			break;	
		case CMD_SWITCH_TIMERANGE_GET_PONITER_NULL_BY_IDX:
			rc = switch_time_range_get_pointer_null_by_idx(acl_msg->rsv, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;	
		case CMD_SWITCH_ACL_TIMERANGE_GET_ID_BY_IDX:
			rc = switch_acl_time_range_get_id_by_idx(acl_msg->acl_index, &acl_msg->rsv);
			ipc_ack(resp_mod, cmd, (u8_t *)acl_msg, sizeof(sw_acl_config_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;				
		case CMD_SWITCH_ACL_TIMERANGE_SET_ID_VIA_IDX:
			rc = switch_acl_time_range_set_id_via_idx(acl_msg->acl_index, acl_msg->rsv);
			break;	
#endif

	    default:
	        print_debug("unknown command, %d", acl_msg->action);
	        break;
	}
	
    return rc;
}
#if 0


bool switch_acl_time_range_malloc_pointer_via_index(unsigned int id_index)
{
    if(NULL != g_acl_time_range[id_index-1].time_pointer){
		return TRUE;
    }
    
    g_acl_time_range[id_index-1].time_pointer  
        = (void *)malloc(MODULE_SWITCH, sizeof(struct acl_time_from_to_entry));
    if(NULL == g_acl_time_range[id_index-1].time_pointer){
        return FALSE;
    }

    memset(g_acl_time_range[id_index-1].time_pointer, 0
        , sizeof(struct acl_time_from_to_entry));
    
    return TRUE;
}


unsigned int switch_acl_packet_filter_get_table_num_by_index(unsigned int port
    , unsigned int table_index)
{
	int id_index = switch_get_id_by_port(port);
	return (g_packet_filter_acl_array[id_index].packet_filter_acl_table[table_index-1]);
}


void switch_acl_packet_filter_set_table_num_via_index(unsigned int port
    , unsigned int table_index, unsigned int num)
{
	int id_index = switch_get_id_by_port(port);
	g_packet_filter_acl_array[id_index].packet_filter_acl_table[table_index-1] 
        = num;
}

bool switch_acl_check_id_legal_by_two_arg(unsigned int start_aclindex, unsigned int end_aclindex)
{
	if( (start_aclindex > MAX_ACL_NUM_ID || start_aclindex < MIN_ACL_NUM_ID )
		||( end_aclindex > MAX_ACL_NUM_ID || end_aclindex < MIN_ACL_NUM_ID ) ){
		return FALSE;
	}else{
		return TRUE;
	} 
}

bool switch_acl_check_id_legal (unsigned int acl_id)
{
	if(  acl_id > MAX_ACL_TIME_RANGE ||  acl_id < MIN_ACL_TIME_RANGE ){
		return FALSE;
	}else{
		return TRUE;
	}
}

bool switch_acl_check_id_link_num_legal(unsigned int acl_ID)
{
	if( acl_ID > MAX_ACL_LINK_NUM_ID || acl_ID < MIN_ACL_LINK_NUM_ID ){
		return FALSE;
	}else{
		return TRUE;
	}
}


bool switch_acl_check_installed(unsigned int acl_id)
{
	if ( ALREADY_INSTALLED_ACL == g_acl_array[acl_id - 1].install_flag ){
		return TRUE;
	}else 
		return FALSE;
}

bool switch_acl_check_mode(unsigned int acl_id)
{
	if ( PACKET_FILTER_MODE == g_acl_array[acl_id-1].acl_install_mode ){
		return TRUE;
	}else 
		return FALSE;
}


void switch_acl_clear_via_index (unsigned int acl_id)
{
	g_acl_array[acl_id-1].acl_id  = ACL_ORIGIN_NUM_ID;
	g_acl_array[acl_id-1].acl_time_range_id = TIME_RANGE_ORIGIN_NUM_ID;
	g_acl_array[acl_id-1].acl_qos.acl_qos_cos = ORIG_ACL_QOS_COS;
	g_acl_array[acl_id-1].acl_qos.acl_qos_dscp = ORIG_ACL_QOS_DSCP;
	g_acl_array[acl_id-1].acl_qos.acl_qos_ipprecedence = ORIG_ACL_QOS_IPPRECEDENCE;
	g_acl_array[acl_id-1].acl_qos.acl_qos_mirror = ORIG_ACL_QOS_MIRROR;
			
	g_acl_array[acl_id-1].RateLimit.rate = 0;
	g_acl_array[acl_id-1].RateLimit.burst = 0;
			
	g_acl_array[acl_id-1].acl_qos.acl_qos_redirect = ORIG_ACL_QOS_REDIRECT;
	g_acl_array[acl_id-1].ruleMergeFlag = 0;
}

bool switch_acl_check_rule_legal(unsigned int rule_ID_start, unsigned int rule_ID_end)
{
	if ((rule_ID_start > MAX_RULE_NUM_ID || MIN_RULE_NUM_ID > rule_ID_start)
		|| (rule_ID_end > MAX_RULE_NUM_ID || MIN_RULE_NUM_ID > rule_ID_end)){
		return FALSE;
	}else{
		return TRUE;
	}
}

bool switch_acl_check_legal(unsigned int usAclID)
{
	if (MIN_ACL_NUM_ID <= g_acl_array[usAclID - 1].acl_id
					&& MAX_ACL_NUM_ID >= g_acl_array[usAclID - 1].acl_id){
		return TRUE;
	}else{
		return FALSE;
	}
}
bool switch_acl_check_rule_legal_one_agrc(unsigned int usRuleID)
{
	if(usRuleID > MAX_RULE_NUM_ID || usRuleID < MIN_RULE_NUM_ID){
		return FALSE;
	}else{
		return TRUE;
	}
}


void switch_acl_clear_rule_match_index(unsigned int usAcl_id, unsigned int rule_id)
{
	g_acl_array[usAcl_id-1].acl_rule[rule_id-1].acl_rule_match_index
					= ACL_RULE_INDEX_ORIG;
}

bool switch_acl_check_rule_match_index_ready(unsigned int usAcl_id, unsigned int usRuleID)
{
	if (ACL_RULE_INDEX_READY 
		== g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index){
		return TRUE;
	}else{
		return FALSE;
	}
}

bool switch_acl_check_rule_match_index_lnk_vlan(unsigned int usAcl_id, unsigned int usRuleID)
{
	if(ACL_RULE_INDEX_LNK_VLAN 
		== g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index){
		return TRUE;
	}else{
		return FALSE;
	}
}

bool switch_acl_check_rule_match_index_bas_src_ip(unsigned int usAcl_id, unsigned int usRuleID)
{
	if(ACL_RULE_INDEX_BAS_SRC_IP 
			== g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index){
		return TRUE;
	}else{
		return FALSE;
	}
}

bool switch_acl_check_rule_match_index_adv_dest_port(unsigned int usAcl_id, unsigned int usRuleID)
{
	if(ACL_RULE_INDEX_ADV_DST_PORT 
			== g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index){
		return TRUE;
	}else{
		return FALSE;
	}
}

bool switch_acl_check_rule_match_index_adv_ip_precedence(unsigned int usAcl_id, unsigned int usRuleID)
{
	if(ACL_RULE_INDEX_ADV_IP_PRECEDENCE 
			== g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index){
		return TRUE;
	}else{
		return FALSE;
	}
}

bool switch_acl_check_rule_match_pointer_ip_portocol(unsigned int usAcl_id, unsigned int usRuleID)
{
	if(ACL_RULE_INDEX_ADV_IP_PROTOCOL 
			== g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index){
		return TRUE;
	}else{
		return FALSE;
	}
}

bool switch_acl_check_rule_match_pointer_adv_tos(unsigned int usAcl_id, unsigned int usRuleID)
{
	if(ACL_RULE_INDEX_ADV_TOS 
			== g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index){
		return TRUE;
	}else{
		return FALSE;
	}
}

bool switch_acl_check_rule_match_point_link_src_mac(unsigned int usAcl_id, unsigned int usRuleID)
{
	if(ACL_RULE_INDEX_LNK_SRC_MAC 
			== g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index){
		return TRUE;
	}else{
		return FALSE;
	}
}
bool switch_acl_check_rule_match_point_link_dest_mac(unsigned int usAcl_id, unsigned int usRuleID)
{
	if(ACL_RULE_INDEX_LNK_DST_MAC 
			== g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index){
		return TRUE;
	}else{
		return FALSE;
	}
}

void switch_clear_acl_action (unsigned int usAcl_id, unsigned int rule_id)
{
	g_acl_array[usAcl_id-1].acl_rule[rule_id-1].acl_rule_action = ACL_RULE_ACTION_NONE;
}

short switch_get_acl_time_range_id(unsigned int acl_id)
{
	return g_acl_array[acl_id-1].acl_time_range_id;
}


void switch_set_acl_rule_ready(unsigned int acl_id, unsigned int rule_id)
{
	g_acl_array[acl_id-1].acl_rule[rule_id-1].acl_rule_match_index = ACL_RULE_INDEX_READY;
	g_acl_array[acl_id-1].acl_rule[rule_id-1].acl_rule_match_pointer = NULL;
}



void switch_set_acl_rule_link_vlan
(
unsigned int usAcl_id, 
unsigned int usRuleID, 
struct acl_link_rule_vlan_entry *pAclRuleVlan
)
{
	g_acl_array[usAcl_id-1].acl_rule[usRuleID].acl_rule_match_pointer
			=	pAclRuleVlan;
	g_acl_array[usAcl_id-1].acl_rule[usRuleID].acl_rule_match_index 
			=	ACL_RULE_INDEX_LNK_VLAN;
}

void  switch_get_acl_rule_match_pointer_vlan
(
unsigned int usAcl_id, 
unsigned int usRuleID,
struct acl_link_rule_vlan_entry **pAclRuleVlan
)
{
	*pAclRuleVlan = g_acl_array[usAcl_id-1].acl_rule[usRuleID].acl_rule_match_pointer;
}

void  switch_get_acl_rule_match_pointer_out_vlan_id
(
unsigned int usAclID, 
unsigned int usRuleID,
struct acl_link_vlan_attribute	 **pAclRuleVlanAtt
)
{
	*pAclRuleVlanAtt = g_acl_array[usAclID-1].acl_rule[usRuleID].acl_rule_match_pointer;
}

void  switch_get_acl_rule_match_pointer_ethtype
(
unsigned int usAcl_id, 
unsigned int usRuleID,
struct acl_link_rule_vlan_entry **pAclRuleEthType
)
{
	*pAclRuleEthType = g_acl_array[usAcl_id-1].acl_rule[usRuleID].acl_rule_match_pointer;
}

void  switch_get_acl_rule_match_pointer_src_ip
(
unsigned int usAcl_id, 
unsigned int usRuleID,
struct acl_base_rule_entry **pAclRuleSrcIP
)
{
	*pAclRuleSrcIP = g_acl_array[usAcl_id-1].acl_rule[usRuleID].acl_rule_match_pointer;
}


void  switch_get_acl_rule_match_pointer_src_port
(
unsigned int usAcl_id, 
unsigned int usRuleID,
struct acl_advance_rule_src_port_entry **pAclRuleSrcP
)
{
	*pAclRuleSrcP = g_acl_array[usAcl_id-1].acl_rule[usRuleID].acl_rule_match_pointer;
}

void switch_get_acl_rule_match_pointer_dst_port
(	
	unsigned int usAcl_id,
	unsigned int usRuleID,
	struct acl_advance_rule_dst_port_entry **pAclRuleDstP
)
{
	*pAclRuleDstP = g_acl_array[usAcl_id-1].acl_rule[usRuleID].acl_rule_match_pointer;
}
void  switch_get_acl_rule_match_pointer_dest_ip
(
unsigned int usAcl_id, 
unsigned int usRuleID,
struct acl_advance_rule_dst_ip_entry **pAclRuleDstIP
)
{
	*pAclRuleDstIP = g_acl_array[usAcl_id-1].acl_rule[usRuleID].acl_rule_match_pointer;
}


void  switch_get_acl_rule_match_pointer_dscp
(
unsigned int usAcl_id, 
unsigned int usRuleID,
struct acl_advance_rule_dscp_entry **pAclRuleDscp
)
{
	*pAclRuleDscp = g_acl_array[usAcl_id-1].acl_rule[usRuleID].acl_rule_match_pointer;
}

void switch_get_acl_rule_match_pointer_ip_precedence
(
unsigned int usAcl_id,
unsigned int usRuleID,
struct acl_advance_rule_ip_precedence_entry **pAclRuleIpPrecedence
)
{
	*pAclRuleIpPrecedence = g_acl_array[usAcl_id-1].acl_rule[usRuleID].acl_rule_match_pointer;
}

void switch_get_acl_rule_match_pointer_ip_protocol
(
unsigned int usAcl_id,
unsigned int usRuleID,
struct acl_advance_rule_ip_protocol_entry **pAclRuleIpProtocol
)
{
	*pAclRuleIpProtocol = g_acl_array[usAcl_id-1].acl_rule[usRuleID].acl_rule_match_pointer;

}

void switch_get_acl_rule_match_pointer_adv_tos
(
unsigned int usAcl_id,
unsigned int usRuleID,
struct acl_advance_rule_tos_entry **pAclRuleTos
)
{
	*pAclRuleTos = g_acl_array[usAcl_id-1].acl_rule[usRuleID].acl_rule_match_pointer;
}

void switch_get_acl_rule_match_pointer_src_mac
(
unsigned int usAcl_id,
unsigned int usRuleID,
struct acl_link_rule_src_mac_entry **pAclRuleSrcMac
)
{
	*pAclRuleSrcMac = g_acl_array[usAcl_id-1].acl_rule[usRuleID].acl_rule_match_pointer;
}

void switch_get_acl_rule_match_pointer_dst_mac
(
unsigned int usAcl_id,
unsigned int usRuleID,
struct acl_link_rule_dst_mac_entry **pAclRuleDstMac
)
{
	*pAclRuleDstMac = g_acl_array[usAcl_id-1].acl_rule[usRuleID].acl_rule_match_pointer;
}

void switch_set_acl_rule_ethtype
(
	unsigned int usAcl_id, 
	unsigned int usRuleID,
	struct acl_link_rule_eth_type_entry *pAclRuleEthType
)
{
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_pointer
				=	pAclRuleEthType;
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index 
				=	ACL_RULE_INDEX_LNK_ETH_TYPE;

}

bool switch_acl_check_rule_match_index_ethtype(unsigned int usAcl_id, unsigned int usRuleID)
{
	if(ACL_RULE_INDEX_LNK_ETH_TYPE 
			== g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index){
		return TRUE;
	}else{
		return FALSE;
	}
}

void switch_acl_set_rule_base_src_ip
(
unsigned int usAcl_id, 
unsigned int usRuleID,
struct acl_base_rule_entry *pAclRuleSrcIP
)
{
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_pointer
				=	pAclRuleSrcIP;
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index 
				=	ACL_RULE_INDEX_BAS_SRC_IP;
	return;
}

void switch_acl_set_rule_adv_src_ip
(
unsigned int usAcl_id,
unsigned int usRuleID,
struct acl_advance_rule_src_ip_entry *pAclRuleSrcIP
)
{
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_pointer
					= pAclRuleSrcIP;
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index 
					= ACL_RULE_INDEX_BAS_SRC_IP;

}

bool switch_acl_check_rule_index_adv_src_ip(unsigned int usAcl_id, unsigned int usRuleID)
{
	if(ACL_RULE_INDEX_ADV_SRC_IP 
		== g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index){
		return TRUE;
	}else{
		return FALSE;
	}
}

bool switch_acl_check_rule_index_adv_dst_ip(unsigned int usAcl_id, unsigned int usRuleID)
{
	if(ACL_RULE_INDEX_ADV_DST_IP 
		== g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index){
		return TRUE;
	}else{
		return FALSE;
	}
}

bool switch_acl_check_rule_DscpValue(unsigned int usDscpValue)
{
	if(usDscpValue > MAX_RULE_DSCP_VALUE || usDscpValue < MIN_RULE_DSCP_VALUE ){
		return FALSE;
	}else{
		return TRUE;
	}
}

void switch_acl_set_rule_adv_dsp_ip
(
unsigned int usAcl_id,
unsigned int usRuleID,
struct acl_advance_rule_dst_ip_entry *pAclRuleDstIP
)
{
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_pointer
				=	pAclRuleDstIP;
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index 
				=	ACL_RULE_INDEX_ADV_DST_IP;

}

void switch_acl_set_rule_adv_dest_ip
(
unsigned int usAcl_id,
unsigned int usRuleID,
struct acl_advance_rule_dscp_entry *pAclRuleDscp
)
{
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_pointer
				=	pAclRuleDscp;
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index 
				=	ACL_RULE_INDEX_ADV_DSCP;
}


void switch_acl_set_rule_ip_protocol
(
unsigned int usAcl_id,
unsigned int usRuleID,
struct acl_advance_rule_ip_protocol_entry *pAclRuleIpProtocol
)
{
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_pointer
				=	pAclRuleIpProtocol;
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index 
				=	ACL_RULE_INDEX_ADV_IP_PROTOCOL;
}


bool switch_acl_check_rule_match_adv_dscp(unsigned int usAcl_id, unsigned int usRuleID)
{
	if(ACL_RULE_INDEX_ADV_DSCP 
			== g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index){
		return TRUE;
	}else{
		return FALSE;
	}
}

bool switch_acl_check_rule_src_value_legal(unsigned int usSrcStartPValue)
{
	if (usSrcStartPValue > MAX_RULE_SRC_PORT_VALUE || 
				usSrcStartPValue < MIN_RULE_SRC_PORT_VALUE ){
		return FALSE;	
	}else{
		return TRUE;
	}
}

bool switch_acl_check_rule_src_value_legal_two_agrc(unsigned int usSrcStartPValue, unsigned int usSrcEndPValue)
{
	if( usSrcStartPValue > MAX_RULE_SRC_PORT_VALUE || 
				usSrcStartPValue < MIN_RULE_SRC_PORT_VALUE ||
				usSrcEndPValue > MAX_RULE_SRC_PORT_VALUE || 
				usSrcEndPValue < MIN_RULE_SRC_PORT_VALUE + 1 ){
		return FALSE;
	}else{
		return TRUE;
	}
}

bool switch_acl_check_rule_dest_port_value_legal_two_agrc
(
unsigned int usDstStartPValue, 
unsigned int usDstEndPValue
)
{
	if( usDstStartPValue > MAX_RULE_SRC_PORT_VALUE || 
				usDstStartPValue < MIN_RULE_SRC_PORT_VALUE ||
				usDstEndPValue > MAX_RULE_SRC_PORT_VALUE || 
				usDstEndPValue < MIN_RULE_SRC_PORT_VALUE + 1 ){
		return FALSE;
	}else{
		return TRUE;
	}
}

bool switch_acl_check_rule_dest_port_value_legal(unsigned int usDstStartPValue)
{
	if( usDstStartPValue > MAX_RULE_SRC_PORT_VALUE || 
				usDstStartPValue < MIN_RULE_SRC_PORT_VALUE ){
		return FALSE;
	}else{
		return TRUE;
	}
}

void switch_acl_set_rule_adv_src_port
(
unsigned int usAcl_id,
unsigned int usRuleID,
struct acl_advance_rule_src_port_entry *pAclRuleSrcP
)
{
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_pointer
				=	pAclRuleSrcP;
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index 
				=	ACL_RULE_INDEX_ADV_SRC_PORT;

}

void switch_acl_set_rule_adv_dest_port
(
unsigned int usAcl_id,
unsigned int usRuleID,
struct acl_advance_rule_dst_port_entry *pAclRuleDstP
)
{
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_pointer
				=	pAclRuleDstP;
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index 
				=	ACL_RULE_INDEX_ADV_DST_PORT;

}

void switch_acl_set_rule_adv_ip_Precedence
(
unsigned int usAcl_id,
unsigned int usRuleID,
struct acl_advance_rule_ip_precedence_entry *pAclRuleIpPrecedence
)

{
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_pointer
				=	pAclRuleIpPrecedence;
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index 
				=	ACL_RULE_INDEX_ADV_IP_PRECEDENCE;
}

void switch_acl_set_rule_adv_tos
(
unsigned int usAcl_id, 
unsigned int usRuleID,
struct acl_advance_rule_tos_entry *pAclRuleTos
)
{
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_pointer
				=	pAclRuleTos;
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index 
				=	ACL_RULE_INDEX_ADV_TOS;
}

void switch_acl_set_rule_src_mac
(
unsigned int usAcl_id,
unsigned int usRuleID,
struct acl_link_rule_src_mac_entry *pAclRuleSrcMac
)
{
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_pointer
				=	pAclRuleSrcMac;
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index 
				=	ACL_RULE_INDEX_LNK_SRC_MAC;

}

void switch_acl_set_rule_dest_mac
(
unsigned int usAcl_id,
unsigned int usRuleID,
struct acl_link_rule_dst_mac_entry *pAclRuleDstMac
)
{
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_pointer
				=	pAclRuleDstMac;
	g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index 
				=	ACL_RULE_INDEX_LNK_DST_MAC;  
}
bool switch_acl_check_rule_match_index_adv_src_port
(
unsigned int usAcl_id,
unsigned int usRuleID
)
{
	if(ACL_RULE_INDEX_ADV_SRC_PORT 
			== g_acl_array[usAcl_id-1].acl_rule[usRuleID-1].acl_rule_match_index){
		return TRUE;
	}else{
		return FALSE;
	}
}

bool switch_acl_check_installed_port_by_port(unsigned int usAcl_id, unsigned int port)

{
	if (GET_BIT(g_acl_array[usAcl_id - 1].acl_port_install, port - 1)){
		return TRUE;
	}else{
		return FALSE;
	}
}



void switch_set_packet_filter_acl_table(unsigned short aclIDInteger, 
										unsigned short aclIDPointer, unsigned int port)
{
	int id_index = switch_get_id_by_port(port);
	g_packet_filter_acl_array[id_index].packet_filter_acl_table[aclIDInteger] =
				SET_BIT(g_packet_filter_acl_array[id_index].packet_filter_acl_table[aclIDInteger], aclIDPointer);
}

void switch_clear_packet_filter_acl_table (unsigned short aclIDInteger, 
										unsigned short aclIDPointer, unsigned int port)
{
	int id_index = switch_get_id_by_port(port);
	g_packet_filter_acl_array[id_index].packet_filter_acl_table[aclIDInteger]  = 
				CLR_BIT(g_packet_filter_acl_array[id_index].packet_filter_acl_table[aclIDInteger], aclIDPointer);
}


bool switch_check_acl_install_flag_by_port(unsigned int aclID, unsigned int port)
{
	if (GET_BIT(g_acl_array[aclID - 1].acl_port_install, port - 1)){
		return TRUE;
	}else{
	return FALSE;
	}
}

bool switch_check_acl_qos_ratelimit_mode(unsigned int aclID)
{
	if (ACL_QOS_RATELIMIT_MODE == g_acl_array[aclID - 1].acl_install_mode){
		return TRUE;
		}else{
		return FALSE;
		}
}

bool switch_check_ACL_QOS_OUTERVLAN_MODE(unsigned int aclID)
{
	if ( ACL_QOS_OUTERVLAN_MODE == g_acl_array[aclID - 1].acl_install_mode ){
		return TRUE;
	}else{
		return FALSE;
	}
}
void switch_acl_clear_qos (unsigned int aclID)
{
	switch_acl_set_install_mode_via_index(aclID, ACL_INIT_MODE);
	switch_acl_set_installed_flag_via_index(aclID, NO_INSTALLED_ACL);
	switch_acl_set_install_port_num_via_index(aclID, ORIGIN_PORT_INSTALL);
	return ;
}


int user_clear_all_packer_filter(unsigned short aclID)
{
	int i;
	unsigned short acl_id = aclID;
	unsigned short aclIDInteger, aclIDPointer;
	unsigned short temp_bitmap = 0;
	
	aclIDInteger = acl_id / (sizeof(unsigned int) * 8);
	aclIDPointer = acl_id % (sizeof(unsigned int) * 8); 

	for (i = 0; i < MAX_PACKET_FILTER_NUM; i++) {

		g_packet_filter_acl_array[i].packet_filter_acl_table[aclIDInteger] = 
			CLR_BIT(g_packet_filter_acl_array[i].packet_filter_acl_table[aclIDInteger], aclIDPointer);
	}
	
	return 0;
}


short snmp_switch_get_int_ip_from_str(char *ip_address, unsigned long *int_ip)
{
	unsigned short parameter1,parameter2,parameter3,parameter4;
	unsigned long src_ip_address;
	
	char *ip_add = ip_address;
	
	if(NULL == ip_address)
	{
		return PARAMETER_IS_NULL;
	}

	int i = 0;
	while('\0' != ip_add[i])
	{
		if( (ip_add[i] < '0' || ip_add[i] > '9') && ( ip_add[i] != '.') )
		{
			return SNMP_IP_ADDRESS_ILLEGAL;
		}
		i++;
	}
	
	if('.' == ip_add[i - 1])
	{
		return SNMP_IP_ADDRESS_ILLEGAL;
	}
	
	if(sscanf( ip_add, "%hu.%hu.%hu.%hu", &parameter1, &parameter2, &parameter3, &parameter4) != 4 )
	{
		return SNMP_IP_ADDRESS_ILLEGAL;
	}

	if( parameter1 > 255 || parameter2 > 255
		|| parameter3 > 255 || parameter4 > 255 )
	{
		return SNMP_IP_ADDRESS_ILLEGAL;
	}
	
	src_ip_address = ((unsigned char)parameter1 << 24) + ((unsigned char)parameter2 << 16) + ((unsigned char)parameter3 << 8) + ((unsigned char)parameter4);

	*int_ip = src_ip_address;

	return 0;
}

short int snmp_cli_parse_mac_addr_from_string( char           *mac_addr_string,
			                              mac_address_t   mac_address)
{
    char             mac_addr_token[] = ":";
    char            *byte_parameter = NULL;
    short int        counter = 0;
    int		         sscanf_result;	
    unsigned int     i;	
    unsigned short   byte_of_mac_addr;
 
	for(i=0; i < strlen(mac_addr_string); i++)
    {
        if( (mac_addr_string[i] >= '0' && mac_addr_string[i] <= '9') ||
            (mac_addr_string[i] >= 'a' && mac_addr_string[i] <= 'f') ||
            (mac_addr_string[i] >= 'A' && mac_addr_string[i] <= 'F') ||
            (mac_addr_string[i] == ':') )
        {
           /* valid mac_addr */
        }
        else
            return (RT_ERR);
    }

    byte_parameter = strtok(mac_addr_string,mac_addr_token);

    while( byte_parameter !=  NULL && counter < BYTES_IN_MAC_ADDRESS)
    {
        sscanf_result = sscanf( byte_parameter, "%hx", &byte_of_mac_addr);
		if( (-1 == sscanf_result) || ( 0 == sscanf_result) ) 
        {
            return (RT_ERR);
        }
        mac_address[counter++] = (unsigned char) byte_of_mac_addr;
        byte_parameter = strtok( NULL, mac_addr_token);
    }
    if (counter == BYTES_IN_MAC_ADDRESS)
      return (RT_OK);
    else
      return (RT_ERR);
}





int switch_fp_entry_uninstall(unsigned int failedCount,
										unsigned int aclID,
										unsigned int actionFlag,
										unsigned int i)
{
	int j;
	unsigned short eid;
	unsigned short group_id;
	unsigned int rv;
	
	for (j = 0; j < failedCount; j++) {  /*entry uninstall*/
		if((ACL_RULE_INDEX_ORIG 
	        != g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_index)
	        && (NULL != g_acl_array[aclID - 1].acl_rule[i].acl_rule_match_pointer))
	    {
	    	if (switch_acl_check_action_not_none(aclID, i+1))
	    	{
				eid = ((aclID - 1) * MAX_ACL_RULE_LIST) + (i + 1);  
				group_id = switch_get_group_id(aclID);
	    		rv = broadcom_fg_entry_destroy(group_id, eid);
				if(RT_OK != rv){
					log_print(LOG_PRINT_MODULE_SWITCH, FILE, FUNC, LINE
								, tsLOG_SEVERITY_ERR
								, "fp group destroy failed.");
				}
			}
	    }  						
	}
	
	if(ACL_QOS_OUTERVLAN_MODE != actionFlag){
		rv = broadcom_fp_group_destroy(aclID);
		if(rv != RT_OK){
			//printf("Broadcom destroy group error.");
			log_print(LOG_PRINT_MODULE_SWITCH, FILE, FUNC, LINE
						, tsLOG_SEVERITY_ERR
						, "fp group destroy failed.");
		}
		switch_acl_clear_group_id(aclID);
	}
	return RT_ERR;


}



#define ACL_RUNING_CONFIG

int show_running_config_interface_acl (struct vty *vty,
									   unsigned int slotID, 
									   unsigned int pon_panel_id)
{

	unsigned short acl_id;
	unsigned int port, i, j, phy_port;
	//port = switch_get_pon_port_map(pon_panel_id);
	//port = pon_panel_id;
	//printf("interface_acl port = %d ", pon_panel_id);
	port = switch_get_id_by_port(pon_panel_id);
	port = port + 1;
	char violate[32] = {'\0'}, exceed[32] = {'\0'}, conform[32] = {'\0'}, command[512] = {'\0'};
	//printf("port id = %d ", port);
	for (i = 0; i < PACKET_FILTER_ARRAY_NUM; i++) {
		for (j = 0; j < sizeof(unsigned int) * 8; j++){
			if (GET_BIT(g_packet_filter_acl_array[port - 1].packet_filter_acl_table[i], j)){
				acl_id = (sizeof(unsigned int) * 8) * i + j;
				vty_out(vty, "packet-filter %d %s", acl_id, VTY_NEWLINE); 
			}
		}
	}

	port = pon_panel_id;

	for (i = 0; i < MAX_ACL_USER_NUM_ID; i++){
		if (ALREADY_INSTALLED_ACL == g_acl_array[i].install_flag ){ 
			//printf("acl[%d] install already", i);
			if (switch_acl_cos_check_install_mode (i + 1)){
				//printf("acl[%d] install already acl cos mode", i);
				if (GET_BIT(g_acl_array[i].acl_port_install, port-1)){

					vty_out(vty, "acl-qos %d cos %d %s", i + 1, g_acl_array[i].acl_qos.acl_qos_cos, VTY_NEWLINE);
				}
				continue;
			}

			if (switch_check_acl_qos_ratelimit_mode (i + 1)){
				//printf("acl[%d] install already acl rate limit mode", i);
				if (GET_BIT(g_acl_array[i].acl_port_install, port-1)){
					if(0 < g_acl_array[i].RateLimit.conform_dscp)
						sprintf(conform,"set_dscp_value %d ",g_acl_array[i].RateLimit.conform_dscp);
					if(0 < g_acl_array[i].RateLimit.exceed_dscp)
						sprintf(exceed,"set_dscp_value %d ",g_acl_array[i].RateLimit.exceed_dscp);
					if(0 < g_acl_array[i].RateLimit.violate_dscp)
						sprintf(violate,"set_dscp_value %d ",g_acl_array[i].RateLimit.violate_dscp);
					sprintf(command,"acl-qos %d rate-limit two-rate-policer cir  %d cbs %d pir %d pbs %d conform-action %s \
							exceed-action %s violate-action %s", i + 1,
							g_acl_array[i].RateLimit.cir, g_acl_array[i].RateLimit.cbs,g_acl_array[i].RateLimit.pir,
							g_acl_array[i].RateLimit.pbs,
							g_acl_array[i].RateLimit.conform_action == DROP?"drop"
							:g_acl_array[i].RateLimit.conform_action ==TRANSMIT?"transmit"
							:g_acl_array[i].RateLimit.conform_action == COPY_TO_COPY?"copy-to-cpu":conform,
							g_acl_array[i].RateLimit.exceed_action == DROP?"drop"
							:g_acl_array[i].RateLimit.exceed_action ==TRANSMIT?"transmit"
							:g_acl_array[i].RateLimit.exceed_action == COPY_TO_COPY?"copy-to-cpu":exceed,
							g_acl_array[i].RateLimit.violate_action == DROP?"drop"
							:g_acl_array[i].RateLimit.violate_action ==TRANSMIT?"transmit"
							:g_acl_array[i].RateLimit.violate_action == COPY_TO_COPY?"copy-to-cpu":violate);
					vty_out(vty,"%s %s",command,VTY_NEWLINE);
				}
				continue;
			}

			if (switch_check_ACL_QOS_OUTERVLAN_MODE (i+1)){
				//printf("acl[%d] install already acl outer vlan  mode", i);
				if (GET_BIT(g_acl_array[i].acl_port_install, port-1)){
					vty_out(vty, "acl-qos %d outer-vlan %d%s", i + 1, g_acl_array[i].vlanatt.vlanid, VTY_NEWLINE);
				}
			}	
		}
	}
	return RT_OK;


}

//=============================================
int acl_into_base_config_write(struct vty *vty)
{
	int usAclID, i;
	struct acl_base_rule_entry	*pAclRuleBase;
	
	for (usAclID = MIN_ACL_BASE_NUM_ID; usAclID < MAX_ACL_BASE_NUM_ID; usAclID++) {
		
		if ((ACL_ILLEGAL_NUM_ID == g_acl_array[usAclID - 1].acl_id)
            || (ACL_ORIGIN_NUM_ID == g_acl_array[usAclID - 1].acl_id))		
        {
			continue;
		}
		vty_out(vty, "acl %d%s", usAclID, VTY_NEWLINE); /*acl*/
		
		for(i = 0; i < MAX_ACL_RULE_LIST; i++) {
			if (g_acl_array[usAclID - 1].acl_rule[i].acl_rule_match_index != ACL_RULE_INDEX_ORIG)
			{
				vty_out(vty, "rule %d%s", i + 1, VTY_NEWLINE); /*rule*/
				
		 		if(ACL_RULE_ACTION_PERMIT == g_acl_array[usAclID - 1].acl_rule[i].acl_rule_action)
					vty_out(vty, "rule %d action permit %s", i + 1, VTY_NEWLINE);  /*rule action*/
				else if(ACL_RULE_ACTION_DENY == g_acl_array[usAclID - 1].acl_rule[i].acl_rule_action)
					vty_out(vty, "rule %d action deny %s", i + 1, VTY_NEWLINE); /*rule action*/
				else {}
			//---------------------------------------
				if(NULL != g_acl_array[usAclID - 1].acl_rule[i].acl_rule_match_pointer)
				{
					pAclRuleBase = g_acl_array[usAclID - 1].acl_rule[i].acl_rule_match_pointer;
					
					vty_out(vty, "rule %d match src-ip %d.%d.%d.%d %d.%d.%d.%d %s", i + 1, /*rule action*/
									(pAclRuleBase->rule_base_match_src_ip >> 24) & 0x000000ff,
									(pAclRuleBase->rule_base_match_src_ip >> 16) & 0x000000ff,
									(pAclRuleBase->rule_base_match_src_ip >> 8) & 0x000000ff,
									(pAclRuleBase->rule_base_match_src_ip) & 0x000000ff,
									(pAclRuleBase->rule_base_match_src_wild_ip >> 24) & 0x000000ff,
									(pAclRuleBase->rule_base_match_src_wild_ip >> 16) & 0x000000ff,
									(pAclRuleBase->rule_base_match_src_wild_ip >> 8) & 0x000000ff,
									(pAclRuleBase->rule_base_match_src_wild_ip) & 0x000000ff,
									VTY_NEWLINE);			
				}
			}
		}
		vty_out(vty, "exit%s", VTY_NEWLINE);
		
	}
	return 1;
	
}


int acl_into_adv_config_write(struct vty *vty)
{
	int usAclID, i;
	struct acl_advance_rule_tos_entry *pAclRuleTos;
	struct acl_advance_rule_src_port_entry *pAclRuleSrcPort;
	struct acl_advance_rule_src_ip_entry *pAclRuleSrcIP;
	struct acl_advance_rule_ip_protocol_entry	*pAclRuleIpPro;
	struct acl_advance_rule_ip_precedence_entry *pAclRuleIpPreced;
	struct acl_advance_rule_dst_ip_entry	*pAclRuleDstIp;
	struct acl_advance_rule_dst_port_entry	*pAclRuleDstPort;
	struct acl_advance_rule_dscp_entry	*pAclRuleDscp;
	
	for (usAclID = MIN_ACL_ADV_NUM_ID; usAclID < MAX_ACL_ADV_NUM_ID; usAclID++) 
	{
		if ((ACL_ILLEGAL_NUM_ID == g_acl_array[usAclID - 1].acl_id)
               || (ACL_ORIGIN_NUM_ID == g_acl_array[usAclID - 1].acl_id))		
        {
			continue;
		}
		
		vty_out(vty, "acl %d%s", usAclID, VTY_NEWLINE); /*acl*/
		
		for(i = 0; i < MAX_ACL_RULE_LIST; i++) 
		{
			
			if (g_acl_array[usAclID - 1].acl_rule[i].acl_rule_match_index != ACL_RULE_INDEX_ORIG)
			{
				vty_out(vty, "rule %d%s", i + 1, VTY_NEWLINE); /*rule*/
				
		 		if(ACL_RULE_ACTION_PERMIT == g_acl_array[usAclID - 1].acl_rule[i].acl_rule_action)
					vty_out(vty, "rule %d action permit %s", i + 1, VTY_NEWLINE);  /*rule action*/
				else if(ACL_RULE_ACTION_DENY == g_acl_array[usAclID - 1].acl_rule[i].acl_rule_action)
					vty_out(vty, "rule %d action deny %s", i + 1, VTY_NEWLINE); /*rule action*/
				else {}
			//---------------------------------------
				if(NULL != g_acl_array[usAclID - 1].acl_rule[i].acl_rule_match_pointer)
				{
					switch( g_acl_array[usAclID - 1].acl_rule[i].acl_rule_match_index)
					{
//-------------------------------------------------------
						case ACL_RULE_INDEX_ADV_TOS:
							
							pAclRuleTos = 
								g_acl_array[usAclID - 1].acl_rule[i].acl_rule_match_pointer;
							
							vty_out(vty, "rule %d match tos %d %s", 
								             i + 1, pAclRuleTos->rule_adv_match_tos, VTY_NEWLINE);
							break;
					
						case ACL_RULE_INDEX_ADV_SRC_PORT:
							pAclRuleSrcPort 
								= g_acl_array[usAclID - 1].acl_rule[i].acl_rule_match_pointer;
							vty_out(vty, "rule %d match src-port %d %s", i + 1,
								pAclRuleSrcPort->rule_adv_match_src_port_start, VTY_NEWLINE);	 
							break;
					
						case ACL_RULE_INDEX_ADV_SRC_IP:
							pAclRuleSrcIP 
								= g_acl_array[usAclID - 1].acl_rule[i].acl_rule_match_pointer;

							vty_out(vty, "rule %d match src-ip %d.%d.%d.%d  %d.%d.%d.%d %s", i + 1,
								(pAclRuleSrcIP->rule_adv_match_src_ip >> 24) & 0x000000ff, 
								(pAclRuleSrcIP->rule_adv_match_src_ip >> 16) & 0x000000ff,
								(pAclRuleSrcIP->rule_adv_match_src_ip >> 8) & 0x000000ff,
								(pAclRuleSrcIP->rule_adv_match_src_ip) & 0x000000ff,
								(pAclRuleSrcIP->rule_adv_match_src_wild_ip >> 24) & 0x000000ff,
								(pAclRuleSrcIP->rule_adv_match_src_wild_ip >> 16) & 0x000000ff,
								(pAclRuleSrcIP->rule_adv_match_src_wild_ip >> 8) & 0x000000ff,
								(pAclRuleSrcIP->rule_adv_match_src_wild_ip) & 0x000000ff, VTY_NEWLINE);
								
							break;
					
						case ACL_RULE_INDEX_ADV_IP_PROTOCOL:
							pAclRuleIpPro 
								= g_acl_array[usAclID - 1].acl_rule[i].acl_rule_match_pointer;
							
							if(ACL_RULE_ADV_IP_PROTOCOL_EGP == pAclRuleIpPro->rule_adv_match_ip_protocol)
							{
								vty_out(vty, "rule %d match ip-protocol egp %s", i + 1, VTY_NEWLINE);
							}
							else if(ACL_RULE_ADV_IP_PROTOCOL_ICMP == pAclRuleIpPro->rule_adv_match_ip_protocol)
							{
								vty_out(vty, "rule %d match ip-protocol icmp %s", i + 1, VTY_NEWLINE);
							}
							else if(ACL_RULE_ADV_IP_PROTOCOL_IGMP == pAclRuleIpPro->rule_adv_match_ip_protocol)
							{
								vty_out(vty, "rule %d match ip-protocol igmp %s", i + 1, VTY_NEWLINE);
							}
							else if(ACL_RULE_ADV_IP_PROTOCOL_TCP == pAclRuleIpPro->rule_adv_match_ip_protocol)
							{
								vty_out(vty, "rule %d match ip-protocol tcp %s", i + 1, VTY_NEWLINE);
							}
							else if(ACL_RULE_ADV_IP_PROTOCOL_UDP == pAclRuleIpPro->rule_adv_match_ip_protocol)
							{
								vty_out(vty, "rule %d match ip-protocol udp %s", i + 1, VTY_NEWLINE);
							}
							else {}
							
							break;
					
						case ACL_RULE_INDEX_ADV_IP_PRECEDENCE:
							pAclRuleIpPreced 
								= g_acl_array[usAclID-1].acl_rule[i].acl_rule_match_pointer;

							vty_out(vty, "rule %d match ip-precedence %d %s", i + 1, 
								pAclRuleIpPreced->rule_adv_match_ip_precedence, VTY_NEWLINE);
							
							break;
						
						case ACL_RULE_INDEX_ADV_DST_PORT:
							 pAclRuleDstPort
								= g_acl_array[usAclID-1].acl_rule[i].acl_rule_match_pointer;
							 vty_out(vty, "rule %d match dst-port %d %s", i + 1, 
							 	pAclRuleDstPort->rule_adv_match_dst_port_start, VTY_NEWLINE);
							break;
					
						case ACL_RULE_INDEX_ADV_DST_IP:
							 pAclRuleDstIp
								= g_acl_array[usAclID-1].acl_rule[i].acl_rule_match_pointer;	 

							 vty_out(vty, "rule %d match dst-ip %d.%d.%d.%d %d.%d.%d.%d %s", i + 1, 
							 	(pAclRuleDstIp->rule_adv_match_dst_ip >> 24) & 0x000000ff,
							 	(pAclRuleDstIp->rule_adv_match_dst_ip >> 16) & 0x000000ff,
							 	(pAclRuleDstIp->rule_adv_match_dst_ip >> 8) & 0x000000ff,
							 	(pAclRuleDstIp->rule_adv_match_dst_ip) & 0x000000ff,
							 	(pAclRuleDstIp->rule_adv_match_dst_wild_ip >> 24) & 0x000000ff,
							 	(pAclRuleDstIp->rule_adv_match_dst_wild_ip >> 16) & 0x000000ff,
							 	(pAclRuleDstIp->rule_adv_match_dst_wild_ip >> 8) & 0x000000ff,
							 	(pAclRuleDstIp->rule_adv_match_dst_wild_ip) & 0x000000ff, VTY_NEWLINE);
							break;
					
						case ACL_RULE_INDEX_ADV_DSCP:
							 pAclRuleDscp
								= g_acl_array[usAclID-1].acl_rule[i].acl_rule_match_pointer;
							vty_out(vty, "rule %d match dscp %d %s", 
								i + 1,	pAclRuleDscp->rule_adv_match_dscp, VTY_NEWLINE); 
							break;

						default:
							break;
//------------------------------------------------------
					}	
				}
			}
		}
		vty_out(vty, "exit%s", VTY_NEWLINE);
		
	}
	
	return 1;
	
}

int acl_into_link_config_write(struct vty *vty)
{
	int usAclID, i;
	struct acl_link_rule_vlan_entry *pAclRuleLinkVlan;
	struct acl_link_rule_src_mac_entry	*pAclRuleLinkSrcMac;
	struct acl_link_rule_dst_mac_entry	*pAclRuleLinkDstMac;
	struct acl_link_rule_eth_type_entry *pAclRuleEthType;

	struct acl_link_vlan_attribute 	*pAclRuleVlanAtt;


	for (usAclID = MIN_ACL_LINK_NUM_ID; usAclID < MAX_ACL_LINK_NUM_ID; usAclID++)
	{
		if ((ACL_ILLEGAL_NUM_ID == g_acl_array[usAclID - 1].acl_id)
               || (ACL_ORIGIN_NUM_ID == g_acl_array[usAclID - 1].acl_id))		
        {
			continue;
		}
		
		vty_out(vty, "acl %d%s", usAclID, VTY_NEWLINE); /*acl*/
		
		for(i = 0; i < MAX_ACL_RULE_LIST; i++) 
		{
			
			if (g_acl_array[usAclID - 1].acl_rule[i].acl_rule_match_index != ACL_RULE_INDEX_ORIG)
			{
				vty_out(vty, "rule %d%s", i + 1, VTY_NEWLINE); /*rule*/
				
		 		if(ACL_RULE_ACTION_PERMIT == g_acl_array[usAclID - 1].acl_rule[i].acl_rule_action)
					vty_out(vty, "rule %d action permit %s", i + 1, VTY_NEWLINE);  /*rule action*/
				else if(ACL_RULE_ACTION_DENY == g_acl_array[usAclID - 1].acl_rule[i].acl_rule_action)
					vty_out(vty, "rule %d action deny %s", i + 1, VTY_NEWLINE); /*rule action*/
				else {}

				
				if(NULL != g_acl_array[usAclID - 1].acl_rule[i].acl_rule_match_pointer)
				{
					switch( g_acl_array[usAclID - 1].acl_rule[i].acl_rule_match_index)
					{

					    case ACL_RULE_INDEX_LNK_VLAN:
							
							 pAclRuleLinkVlan
								= g_acl_array[usAclID-1].acl_rule[i].acl_rule_match_pointer;
							 
							 vty_out(vty, "rule %d match vlan %d %s", i + 1, 
							 	    pAclRuleLinkVlan->rule_link_match_vlan_start, VTY_NEWLINE); 
							break;
						
						case ACL_RULE_INDEX_LNK_SRC_MAC:
							 pAclRuleLinkSrcMac
								= g_acl_array[usAclID-1].acl_rule[i].acl_rule_match_pointer;  
							 vty_out(vty, "rule %d match src-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
							 	i + 1,  pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[0],
							 			pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[1],
							 			pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[2],
							 			pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[3],
							 			pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[4],
							 			pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[5],
							 			pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[0],
							 			pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[1],
							 			pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[2],
							 			pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[3],
							 			pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[4],
							 			pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[5], VTY_NEWLINE);
							break;
						
						case ACL_RULE_INDEX_LNK_DST_MAC:
							 pAclRuleLinkDstMac
								= g_acl_array[usAclID-1].acl_rule[i].acl_rule_match_pointer;
							 
							 vty_out(vty, "rule %d match dst-mac  %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
							 		i + 1,  pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[0],
							 				pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[1],
							 				pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[2],
							 				pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[3],
							 				pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[4],
							 				pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[5],
							 				pAclRuleLinkDstMac->rule_link_match_dst_mac_mask[0],
							 				pAclRuleLinkDstMac->rule_link_match_dst_mac_mask[1],
							 				pAclRuleLinkDstMac->rule_link_match_dst_mac_mask[2],
							 				pAclRuleLinkDstMac->rule_link_match_dst_mac_mask[3],
							 				pAclRuleLinkDstMac->rule_link_match_dst_mac_mask[4],
							 				pAclRuleLinkDstMac->rule_link_match_dst_mac_mask[5],
VTY_NEWLINE);
						
							break;
							
						case ACL_RULE_INDEX_LNK_ETH_TYPE:
							pAclRuleEthType = 
								g_acl_array[usAclID-1].acl_rule[i].acl_rule_match_pointer;
							
							  vty_out(vty, "rule %d match eth-type 0x%04x %s", i + 1, 
							  		pAclRuleEthType->rule_link_match_eth_type, VTY_NEWLINE);	
							break;


						case ACL_RULE_INDEX_LNK_OUT_VLAN_ID:
							pAclRuleVlanAtt = 
								  g_acl_array[usAclID-1].acl_rule[i].acl_rule_match_pointer;
								
								vty_out(vty, "rule %d match outer-vlan-id %d %s", i + 1, 
									  pAclRuleVlanAtt->vlanID, VTY_NEWLINE);	
							break;
						case ACL_RULE_INDEX_LNK_OUT_VLAN_PRI:
							pAclRuleVlanAtt = 
								  g_acl_array[usAclID-1].acl_rule[i].acl_rule_match_pointer;
								
								vty_out(vty, "rule %d match outer-vlan-pri %d %s", i + 1, 
									  pAclRuleVlanAtt->vlanPri, VTY_NEWLINE);	
							break;
						case ACL_RULE_INDEX_LNK_INN_VLAN_ID:
							pAclRuleVlanAtt = 
								  g_acl_array[usAclID-1].acl_rule[i].acl_rule_match_pointer;
								
								vty_out(vty, "rule %d match inner-vlan-id %d %s", i + 1, 
									  pAclRuleVlanAtt->vlanID, VTY_NEWLINE);	
							break;
						case ACL_RULE_INDEX_LNK_INN_VLAN_PRI:
							pAclRuleVlanAtt = 
								  g_acl_array[usAclID-1].acl_rule[i].acl_rule_match_pointer;
								
								vty_out(vty, "rule %d match inner-vlan-pri %d %s", i + 1, 
									  pAclRuleVlanAtt->vlanPri, VTY_NEWLINE);	
							break;						

						default:
							break;
						
					}
				}
			}
		}

		vty_out(vty, "exit%s", VTY_NEWLINE);
		
	}
	return 1;
}

int acl_into_user_config_write(struct vty *vty)
{
	return 1;
}
//==================================================

int acl_base_config_write(struct vty *vty)
{
	acl_into_base_config_write(vty);
	return 1;
}
int acl_adv_config_write(struct vty *vty)
{
	acl_into_adv_config_write(vty);
	return 1;
}

int acl_link_config_write(struct vty *vty)
{
	acl_into_link_config_write(vty);
	return 1;
}
int acl_user_config_write(struct vty *vty)
{
	acl_into_user_config_write(vty);
	return 1;
}


















void  switch_acl_global_variables_initailization(void)
{
	int i ,j;

	for( i = 0; i < MAX_ACL_NUM_ID; i++){
		g_acl_array[i].acl_id = ACL_ORIGIN_NUM_ID;
		g_acl_array[i].install_flag = NO_INSTALLED_ACL;
		g_acl_array[i].acl_time_range_id = TIME_RANGE_ORIGIN_NUM_ID;
		g_acl_array[i].acl_port_install = ORIGIN_PORT_INSTALL ;
		g_acl_array[i].acl_gp_id = ORIGIN_GROUP_ID;

		for(j = 0; j < MAX_RULE_NUM_ID; j++){
			g_acl_array[i].acl_rule[j].acl_rule_action = ACL_RULE_ACTION_NONE;
			g_acl_array[i].acl_rule[j].acl_rule_match_index =  ACL_RULE_INDEX_ORIG;
			g_acl_array[i].acl_rule[j].acl_rule_match_pointer = NULL;
		}

		g_acl_array[i].acl_qos.acl_qos_cos = ORIG_ACL_QOS_COS;
		g_acl_array[i].acl_qos.acl_qos_dscp = ORIG_ACL_QOS_DSCP;
		g_acl_array[i].acl_qos.acl_qos_ipprecedence = ORIG_ACL_QOS_IPPRECEDENCE;
		g_acl_array[i].acl_qos.acl_qos_mirror = ORIG_ACL_QOS_MIRROR;
		g_acl_array[i].acl_qos.acl_qos_redirect = ORIG_ACL_QOS_REDIRECT;

		g_acl_array[i].RateLimit.burst = 0;
		g_acl_array[i].RateLimit.rate = 0;

		g_acl_array[i].vlanatt.vlanid =  0;
		g_acl_array[i].ruleMergeFlag = 0;

		
	}
	
	
	for(j=0; j<MAX_ACL_TIME_RANGE; j++){
		g_acl_time_range[j].time_range_id	= 0;
		g_acl_time_range[j].time_pointer	= NULL;
	}


	memset(g_packet_filter_acl_array,0, sizeof(g_packet_filter_acl_array));

	return;

}

#endif

int switch_acl_set_install_port_bit_via_index_all(sw_acl_config_msg *acl_msg)
{
    int rc = CMD_SUCCESS;
    int *retrieved_port = (int *)acl_msg->msg;
    int i;
    int acl_port;
    int rv;
    int port_num=0;
    int acl_id = acl_msg->acl_index;
    for(i=0;i<SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MAX+1;i++)
    {
        unsigned short aclIDInteger;
        unsigned short aclIDPointer;
        acl_port=retrieved_port[i];
        if(acl_port!=0)
        {
            int rsv;
	    switch_acl_set_install_mode_via_index(acl_id,PACKET_FILTER_MODE);
            switch_acl_set_installed_flag_via_index(acl_id,ALREADY_INSTALLED_ACL);
            switch_acl_set_install_port_bit_via_index(acl_id,i);
            switch_acl_packet_filter_get_table_total_by_index(i, &rsv);
            rsv=rsv+1;
            switch_acl_packet_filter_set_table_total_via_index(i, rsv);
            aclIDInteger=acl_id/(sizeof(int)*8);
            aclIDPointer=acl_id%(sizeof(int)*8);
            aclIDInteger=aclIDInteger+1;
            switch_acl_packet_filter_set_table_bit_via_index(aclIDPointer,aclIDInteger,i);
        }
        else //disable packet filter for remaining ports
        {
            int rsv;
            if(i>0) 
            {
                switch_acl_get_installed_flag_by_index(acl_id,&rsv);
                int  install_flag = rsv;
                if(install_flag == ALREADY_INSTALLED_ACL )
                {
                    switch_acl_clear_port_install(acl_id,i);
                    switch_acl_packet_filter_get_table_total_by_index(i,&rsv);
                    rsv=rsv-1;
                    switch_acl_packet_filter_set_table_total_via_index(i,rsv);
                    aclIDInteger=acl_id/(sizeof(int)*8);                                        
                    aclIDPointer=acl_id%(sizeof(int)*8);                                      
                    aclIDInteger=aclIDInteger+1; 
                    switch_acl_packet_filter_clear_table_bit_via_index(aclIDPointer,aclIDInteger,i);
                }
                else{ 
                    continue; 
                }
            }
        }
    }
    
    //if no ports installed in acl ,set installed flag to null
    switch_acl_get_install_port_num_by_index(acl_id, &port_num);
    if (0 == port_num){
	    switch_acl_set_installed_flag_via_index(acl_id,NO_INSTALLED_ACL);
    }	    
    return rc;
}




