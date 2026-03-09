/*
 * FileName:		 -switch_acl_vty.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *		set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:		   
 * 
 */

#include <zebra.h>
#include <thread.h>
#include <command.h>
#include <global.h>
#include <log.h>

#include <app_types.h>
#include <port_parse.h>
#include <app_global.h>
#include <vty_switch_err.h>

#include <bcm/types.h>
#include <bcm/error.h>
#include <soc/types.h>
#include <bcm/switch.h>
#include <bcm/field.h>

#include <shared/bitop.h>
#include <shared/bsl.h>
#include <sw_bound.h>
#include <sw_acl.h>

#include <ts_cli_parsing.h>
#include <cmd_help.h>

#define MAC_ADDR 17
#define CREATE_ACL_RULE

const unsigned short g_phy_num_map[ACL_MAX_PORT_NUM]
									= {	1, 2, 3, 4, 
										5, 6, 7, 8, 
									   25, 26, 35, 36, 
									   37, 38, 39, 40, 
									   27, 32, 33, 34,
									   28, 30};

const char *g_pannel_order_port[ACL_MAX_PORT_NUM] = 
									{"PON01", "PON02", "PON03", "PON04",
									 "PON05", "PON06", "PON07", "PON08",
									 "PON09", "PON10", "PON11", "PON12",
									 "PON13", "PON14", "PON15", "PON16",
									 "GE01",  "GE02",  "GE03",  "GE04",
									 "XE01",  "XE02"};

void convertSubnetToWildcardString(char *subnetMaskStr, char *wildCardMaskStr) {
    unsigned char byte1, byte2, byte3, byte4;                                       

    // Convert the subnet mask string to four bytes (octets)                        
    if (sscanf(subnetMaskStr, "%hhd.%hhd.%hhd.%hhd", &byte1, &byte2, &byte3, &byte4) == 4) { 
        // Calculate the wildcard mask by subtracting each byte of the subnet mask from 255
        sprintf(wildCardMaskStr, "%u.%u.%u.%u", (255 - byte1), (255 - byte2), (255 - byte3), (255 - byte4));
    } else {                                                                                                            
        strcpy(wildCardMaskStr, "0.0.0.0"); // Default to "0.0.0.0" if invalid  
    }                                                                               
}   


char *vty_field_qual_name(bcm_field_qualify_t qid)
{
	 /* Text names of the enumerated qualifier IDs. */
	 static char *qual_text[bcmFieldQualifyCount] = BCM_FIELD_QUALIFY_STRINGS;
	 static char *_qual_text[_bcmFieldQualifyCount - bcmFieldQualifyCount] =
												   _BCM_FIELD_QUALIFY_STRINGS;

	 if (qid < bcmFieldQualifyCount) {
		 return qual_text[qid];
	 } else if ((int)qid < _bcmFieldQualifyCount) {
		 return _qual_text[qid - bcmFieldQualifyCount];
	 }
	 return "UnknownQualifier";
}

char *vty_field_action_name(bcm_field_action_t action)
{
    /* Text names of Actions. These are used for debugging output and CLIs.
     * Note that the order needs to match the bcm_field_action_t enum order.
     */
    static char *action_text[] = BCM_FIELD_ACTION_STRINGS;
    assert(COUNTOF(action_text)     == bcmFieldActionCount);

    return (action >= bcmFieldActionCount ? "??" : action_text[action]);
}

int ts_switch_acl_check_ethernet_type_valid(char *ethertype)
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
	for (i = 2; i < ETHERNET_TYPE_LEN; i++)
	{  /*except 0x*/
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


/************************
 *	 parse ip and mac	*
 ************************/

int ts_switch_parse_mac_addr_from_string( char *mac_addr_string,
										  mac_address_t mac_address)
{
	char			 mac_addr_token[] = ":";
	char			*byte_parameter = NULL;
	short int		 counter = 0;
	int 			 sscanf_result; 
	unsigned int	 i; 
	unsigned short	 byte_of_mac_addr;
 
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

	while( byte_parameter != NULL && counter < BYTES_IN_MAC_ADDR)
	{
		sscanf_result = sscanf( byte_parameter, "%hx", &byte_of_mac_addr);
		if( (sscanf_result == EOF) || (sscanf_result == 0) ) 
		{
			return (RT_ERR);
		}
		mac_address[counter++] = (unsigned char) byte_of_mac_addr;
		byte_parameter = strtok( NULL, mac_addr_token);
	}
	if (counter == BYTES_IN_MAC_ADDR)
	  return (EXIT_OK);
	else
	  return (RT_ERR);
}

int ts_switch_check_mac_address_valid(const char *macaddress)
{
	unsigned char len, i;

	len = strlen(macaddress);
	if(!(len == MAC_ADDR))
	{
		#if 0
		log_print(LOG_PRINT_MODULE_SWITCH, FILE, FUNC, LINE
			, ZONLOG_SEVERITY_ERR
			, "Bad Mac Address :length\n");
		#else 
		  PRINT_LOG(PRINT_VAL, "Bad Mac Address :length");
		#endif
		return -1;
	}

	for(i = 0; i<len; i++)
	if(macaddress[i] >= '0' && macaddress[i] <= '9' ||
	macaddress[i] >= 'A' && macaddress[i] <= 'F' ||
	macaddress[i] >= 'a' && macaddress[i] <= 'f' ||
	macaddress[i] == ':'){
		//printf("Valid Mac Address\n")
	}else{
		#if 0
		log_print(LOG_PRINT_MODULE_SWITCH, FILE, FUNC, LINE
			, ZONLOG_SEVERITY_ERR
			, "Bad Mac Address :charactor\n");
		#else 
		  PRINT_LOG(PRINT_VAL, "Bad Mac Address :charactor");
		#endif
		
		return -1;
	}

	for(i = 0; i <16; i += 3)
	{   
		if(macaddress[i] == ':' || macaddress[i + 1] == ':')
		{
		#if 0
		  log_print(LOG_PRINT_MODULE_SWITCH, FILE, FUNC, LINE
			  , ZONLOG_SEVERITY_ERR
			  , "Bad Mac Address :charactor\n");
		#else 
		  PRINT_LOG(PRINT_VAL, "Bad Mac Address :charactor");
		#endif
		  return -1;
		}
	}

	for(i = 2; i < 15; i += 3)
	{
		if(!(macaddress[i] == ':'))
		{
#if 0	  	
		  log_print(LOG_PRINT_MODULE_SWITCH, FILE, FUNC, LINE
			  , ZONLOG_SEVERITY_ERR
			  , "Bad Mac Address :charactor(:)\n");
#else
			PRINT_LOG(PRINT_VAL, "Bad Mac Address :charactor(:)");
#endif
			return -1;
		}
	}

	return 0;
}
int switch_vty_rate_limit(const char *conform, const char *exceed,const char *Violate, sw_acl_config_msg *msg_snd)
{
	if(!strcmp("drop",conform)) {
		msg_snd->conform_action = DROP;
	} else if(!strcmp("copy-to-cpu",conform)) {
		msg_snd->conform_action = COPY_TO_COPY;
	} else if(!strcmp("transmit",conform)) {
		msg_snd->conform_action = TRANSMIT;
	} else {
		msg_snd->conform_action = SET_DSCP_VALUE;
		msg_snd->conform_dscp = atoi(conform);
	}


	if(!strcmp("drop",exceed)) {
		msg_snd->exceed_action = DROP;
	} else if(!strcmp("copy-to-cpu",exceed)) {
		msg_snd->exceed_action = COPY_TO_COPY;
	} else if(!strcmp("transmit",exceed)) {
		msg_snd->exceed_action = TRANSMIT;
	} else {
		msg_snd->exceed_action = SET_DSCP_VALUE;
		msg_snd->exceed_dscp = atoi(exceed);
	}


	if(!strcmp("drop",Violate)) {
		msg_snd->violate_action = DROP;
	} else if(!strcmp("copy-to-cpu",Violate)) {
		msg_snd->violate_action = COPY_TO_COPY;
	} else if(!strcmp("transmit",Violate)) {
		msg_snd->violate_action = TRANSMIT;
	} else {
		msg_snd->violate_action = SET_DSCP_VALUE;
		msg_snd->violate_dscp = atoi(Violate);
	}

	return RT_OK;
}
int switch_vty_port_convert_by_port_get(int port, char * converted)
{
	int i;
	
	for(i = 0; i < ACL_MAX_PORT_NUM; i++){
		if(port == g_phy_num_map[i]){
			PRINT_LOG(PRINT_VAL,"i=%d port=%d %d", i, port, g_phy_num_map[i]);
			strcpy(converted, g_pannel_order_port[i]);
			break;
		}
	}
	return RT_OK;

}

int switch_vty_parse_pbm_to_port(unsigned int temp, char *order)
{
   
   unsigned int i, d, data = temp;
   uint32 phy_port = 0;
   //char st[20];
   char convert[ACL_SW_MAX_LENGTH_STRING] = {0};
   char buffer[ACL_SW_MAX_LENGTH_STRING*32] = {0}; 

   if (NULL == order)
	   return 0;
   
   if (temp == 0) {
	   strcpy(order, "none");
	   return 0;
   }
   memset(buffer, 0, sizeof(buffer));
   strcpy(buffer, " ");

   for(i = 0; i <= ACL_MAX_SWITCH_PORT_ID; i++){
	   if(data == 0)
		   break;
	   
	   d = data & 0x01;
	   data >>= 0x1;
	   if(d>0){
		PRINT_LOG(PRINT_VAL, "i=%d", i);
		phy_port = if_panel_to_sw(i);
		//switch_vty_port_convert_by_port_get(phy_port, convert);
		convert_port_phy_id_to_str(convert, phy_port);

		strcat(buffer, convert);
		strcat(buffer, " ");
	   }
   }

   strcpy(order, buffer);
   
   if(strlen(order) < 1) {
	   strcpy(order, "none");
   }


   PRINT_LOG(PRINT_VAL, "order=%s", order);

   return 0;
   
}


int ts_parse_port(char *dest ,char *source[])
{
    int i = 0;
    while( dest[i] != '\0' )
    {
        if(!isdigit(dest[i]))
        {
            if( i == 0 || ( dest[i] != '/') || ( !isdigit(dest[i+1]) ))
            {
                return -1;
            }
        }
        i++;
    }
    sscanf(dest,"%[^/]/%[^:]",source[0],source[1]);
    if(source[1][0] == '\0')
    {
        return -2;
    }
    i = 0;
    while( source[1][i] != '\0' )
    {
        if(!isdigit(source[1][i]))
        {
            return -3;
        }
        i++;
    }

    return EXIT_OK;
}


DEFUN (acl_init,
     acl_init_cmd,
     "acl init",
     "ACL configuration.\n"
     "ACL init configuration.\n"
     )
{
    int rv = RT_OK;
	
	rv = bsp_acl_cmd_field_init();
	if (rv != BCM_E_NONE)
		vty_out(vty, "  Error, cmd init acl fialed. (%d)%s", rv, VTY_NEWLINE);
    
    return CMD_SUCCESS;
}

DEFUN (acl_qset_add,
     acl_qset_add_cmd,
     "acl qset add type INDEX",// {(EtherType |IpProtocol)}",
     "ACL configuration.\n"
     "ACL qset configuration.\n"
     "ACL qset add.\n"
     "ACL qset add qualify type.\n"
     "<0-743> qualify type index.\n"
     )
{
    int rv = 0;
	int idx = atoi(argv[0]);
	rv = bsp_acl_cmd_qset_add(idx);
	if (rv != BCM_E_NONE)
		vty_out(vty, "  Error, cmd init acl qset fialed. (%d)%s", rv, VTY_NEWLINE);
    return CMD_SUCCESS;
}




DEFUN (acl_qset_get,
	  acl_qset_get_cmd,
	  "acl qset show type INDEX",// {(EtherType |IpProtocol)}",
	  "ACL configuration.\n"
	  "ACL qset configuration.\n"
	  "ACL qset show.\n"
	  "ACL qset show qualify type.\n"
	  "<0-743> qualify type index.\n"
	  )
{
	int rv = 0;
	int idx = atoi(argv[0]);
	//rv = bsp_acl_cmd_qset_show(idx);
	//if (rv != BCM_E_NONE)
		//vty_out(vty, "Showing acl qset fialed. (%d)%s", rv, VTY_NEWLINE);

	return CMD_SUCCESS;
}


DEFUN (acl_group_entry_create,
     acl_group_entry_create_cmd,
     "acl create group INDEX entry INDEX",
     "ACL configuration.\n"
     "ACL create configuration.\n"
     "ACL create entry configuration.\n"
     "<1-100>.\n"
     "ACL create group configuration.\n"
     "<1-100>.\n"
     )
{
    int rv = 0, qual;
	int first_qual = 1;
	bcm_field_group_t acl_group = atoi(argv[0]);
	bcm_field_entry_t acl_entry = atoi(argv[1]);
	PRINT_LOG(PRINT_VAL, "acl_group[%d] acl_entry[%d]", acl_group, acl_entry);
	rv = bsp_acl_cmd_create_group_entry(acl_group, acl_entry);
	if (rv != BCM_E_NONE)    
		vty_out(vty, "  Error, cmd create acl group/entry fialed. (%d)%s", rv, VTY_NEWLINE);

	return CMD_SUCCESS;
}

DEFUN (acl_group_entry_destroy,
	acl_group_entry_destroy_cmd,
	"acl del group INDEX entry INDEX",
	"ACL configuration.\n"
	"ACL del configuration.\n"
	"ACL del group configuration.\n"	
	"<1-100> index.\n"
	"ACL del entry configuration.\n"
	"<1-100> index.\n"
	)
{
	int rv  = 0;
	bcm_field_group_t gid = 0;
	bcm_field_group_t eid = 0;
	gid = atoi(argv[0]);
	eid = atoi(argv[1]);
	PRINT_LOG(PRINT_VAL, "gid[%d] eid[%d]", gid, eid);
		rv = bsp_acl_field_group_entry_destroy(gid, eid);
	if (rv != BCM_E_NONE)    
		vty_out(vty, "  Error, delet acl group[%d] fialed. (%d)%s", gid, rv, VTY_NEWLINE);

	return CMD_SUCCESS;

}

DEFUN (acl_group_entry_get,
	 acl_group_entry_get_cmd,
	 "acl get (group |entry) INDEX",
	 "ACL configuration.\n"
	 "ACL get configuration.\n"
	 "ACL get group configuration.\n"	 
	 "ACL get entry configuration.\n"
	 "<1-100> index.\n"
	 )
{
	int rv = 0;
	int idx = 0;
	sw_acl_config_msg msg;	
	memset(&msg, 0x00, sizeof(sw_acl_config_msg));

	if(!strcmp(argv[0], "group"))
		idx = atoi(argv[1]);
	else if(!strcmp(argv[0], "entry"))
		idx = atoi(argv[1]);
	
	//eg. acl action_type:bcmFieldActionRedirectPort
	rv = bsp_acl_cmd_field_group_get(idx, &msg);
	if (rv != BCM_E_NONE){
		vty_out(vty, " Error, Error, Getting acl group failed. (%d)%s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	vty_out(vty, "-----------------------------------------------%s",VTY_NEWLINE);
	vty_out(vty, "%-6s %s %d %s", "Group", ":", idx, VTY_NEWLINE); 

	int qual = 0;
	int first_qual = 1, first_udf_id = 1;
	bcm_field_qset_t *qset = NULL;
	qset = (bcm_field_qset_t *)msg.msg;
	
	vty_out(vty, "-----------------------------------------------%s",VTY_NEWLINE);
	vty_out(vty, "%-6s %s %s", "Qset", ":", VTY_NEWLINE); 
	for (qual = 0; qual < _bcmFieldQualifyCount; qual++) {
		if (BCM_FIELD_QSET_TEST(*qset, qual)) {					
			vty_out(vty, "%s%s", (first_qual ? " " : ", "), vty_field_qual_name(qual));
		}
	}
	//bcm_field_entry_dump(0, 1);
	

	for (idx = 0; idx < BCM_FIELD_USER_NUM_UDFS; idx++) {
		if (!SHR_BITGET(qset->udf_map, idx)) {
			continue;
		}
		vty_out(vty,"%s%d",
			(first_udf_id ? " : udf_id={" : ", "), idx);
			first_udf_id = 0;
	}

	return CMD_SUCCESS;
}




DEFUN (acl_qual_add,
   acl_qual_add_cmd,
   "acl qual add entry INDEX type INDEX DATA MASK",
   "ACL configuration.\n"
   "ACL qual configuration.\n"
   "ACL qual add configuration.\n"
   "ACL entry configuration.\n"
   "<1-100> entry index.\n"
   "ACL field type.\n"
   "<0-743> field type index eg. ethernet type(29).\n"
   "eg. 0x0800.\n"
   "eg. 0xffff.\n"
   )
{
	int rv = 0;
	bcm_field_entry_t acl_entry_idx = atoi(argv[0]);
	int type_idx = atoi(argv[1]);
	uint16_t data = atoi(argv[2]);
	uint16_t mask = atoi(argv[3]);

	PRINT_LOG(PRINT_VAL, "data[0x%x] mask[0x%x]", atoi(argv[2]), atoi(argv[3]));  
	PRINT_LOG(PRINT_VAL, "data[0x%x] mask[0x%x]", data, mask);
	
	rv = bsp_acl_cmd_qualify_conf(acl_entry_idx, type_idx, data, mask);
	if (rv != BCM_E_NONE)
		vty_out(vty, "  Error, cmd set acl qualify config fialed. (%d)%s", rv, VTY_NEWLINE);
  return CMD_SUCCESS;
}


DEFUN (acl_action_add,
  acl_action_add_cmd,
  "acl action add INDEX type INDEX INDEX INDEX",
  "ACL configuration.\n"
  "ACL action configuration.\n"
  "ACL action add configuration.\n"
  "<1-100> entry index.\n"
  "ACL add action type configuration.\n"
  "<1-100> action type index.\n"
  "<1-100> param.\n"
  "<1-100> param.\n"
  )
{
 int rv = 0;
 int entry_idx = atoi(argv[0]);
 int action_type_idx = atoi(argv[1]);
 uint32 p0_idx = atoi(argv[2]);
 uint32 p1_idx = atoi(argv[3]);

 rv = bsp_acl_cmd_action_add(entry_idx, action_type_idx, p0_idx, p1_idx);
 if (rv != BCM_E_NONE)
	vty_out(vty, "  Error, cmd add acl entry action failed. (%d)%s", rv, VTY_NEWLINE);
 
 return CMD_SUCCESS;
}


DEFUN (acl_action_get,
	acl_action_get_cmd,
	"acl get action  entry INDEX type INDEX",
	"ACL configuration.\n"
	"ACL get configuration.\n"
	"ACL get action configuration.\n"	
	"ACL action get entry configuration.\n"
	"<1-100> entry index.\n"
	"ACL get action type configuration.\n"
	"<1-100> action type index.\n"
	)
{
	int rv = 0;
	int entry_idx = atoi(argv[0]);
	int action_type = atoi(argv[1]);
	sw_acl_config_msg msg;

	memset(&msg, 0x00, sizeof(sw_acl_config_msg));

	//eg. acl action_type:bcmFieldActionRedirectPort
	rv = bsp_acl_cmd_field_action_get(entry_idx, action_type, &msg);
	if (rv != BCM_E_NONE){
	   vty_out(vty, "  Error, Getting acl action failed. (%d)%s", rv, VTY_NEWLINE);
	   return CMD_SUCCESS;
	}

	vty_out(vty, "-----------------------------------------------%s", VTY_NEWLINE);
	vty_out(vty, "Action	: %d %s", action_type, VTY_NEWLINE);

	vty_out(vty, "act=%s, param0=%d(%#x), param1=%d(%#x) %s"
		, vty_field_action_name(action_type)
		, msg.acl_p0, msg.acl_p0
		, msg.acl_p1, msg.acl_p1
		//, (fa->flags & _FP_ACTION_VALID) ? "" : ", Dirty")
		, VTY_NEWLINE);
	vty_out(vty, "-----------------------------------------------%s",VTY_NEWLINE);
	
	return CMD_SUCCESS;
}


DEFUN (acl_install,
	acl_install_cmd,
	"acl install IDX",
	"ACL configuration.\n"
	"ACL install configuration.\n"
	"<1-100> entry index.\n"
  )

{
	int rv = 0;
	bcm_field_entry_t entry_idx = atoi(argv[0]);

	rv = bsp_acl_cmd_entry_install(entry_idx);
	if (rv != BCM_E_NONE)
		vty_out(vty, "  Error, cmd install acl entry  failed. (%d)%s\n", rv, VTY_NEWLINE);

	return CMD_SUCCESS;
}


DEFUN (show_acl_field,
  show_acl_field_cmd,
  "show acl entry INDEX",
  "show configuration.\n"
  "ACL configuration.\n"
  "ACL entry configuration.\n"
  "entry index.\n"
)

{
	int rv = 0;

	return CMD_SUCCESS;
}
	 

/*
 fp init
 fp qset add EtherType
 fp qset add IpProtocol
 fp group create 1
 fp entry create 1 1
 fp qual 1 EtherType 0x0800 0xffff
 fp qual 1 IpProtocol 0xfb 0xff
 fp action add 1 RedirectPort 0 3
 fp install 1
*/

/********************ACL configuration********************/

#if 0
DEFUN(create_acl_listid,
    create_acl_listid_cmd,
    "acl <2000-5999> [<2001-5999>]",
    "Create ACL(s)\n"
    "ACL ID start. base:2000-2999; adv:3000-3999; link:4000-4999; user:5000-5999\n"
    "ACL ID end. base:2000-2999; adv:3000-3999; link:4000-4999; user:5000-5999\n")
#else
DEFUN(create_acl_listid,
    create_acl_listid_cmd,
    "acl <2000-4999> [<2001-4999>]",
    "Create ACL(s)\n"
    "ACL ID start. base:2000-2999; adv:3000-3999; link:4000-4999\n"
    "ACL ID end. base:2000-2999; adv:3000-3999; link:4000-4999\n")
#endif
{
	unsigned int i = 0, acl_total_num = 0;
    unsigned short acl_id=0, usACL_ID_Start = 0, usACL_ID_End = 0 ;
	int rv;
	
	sw_acl_config_msg msg_snd;
	sw_acl_config_msg msg_rsv;
	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	memset(&msg_rsv, 0x00, sizeof(sw_acl_config_msg));

	if(ACL_ARGC_IS_ONE == argc){
		PARSE_ACL_COMMAND_PARAMETER(argv[0]);
        if((acl_id > MAX_ACL_NUM_ID )||( ACL_ORIGIN_NUM_ID == acl_id)){
            vty_out(vty, "  ERROR, the ACL ID  is illegal %s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }else{
            usACL_ID_Start = acl_id;
            usACL_ID_End = acl_id;
        }
	}else if(ACL_ARGC_IS_TWO == argc){
		PARSE_ACL_COMMAND_PARAMETER(argv[0]);
        if(acl_id > MAX_ACL_NUM_ID || ACL_ORIGIN_NUM_ID == acl_id){
            vty_out(vty, "  ERROR, the ACL ID  parameters is greater than %d %s", MAX_ACL_NUM_ID, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        usACL_ID_Start = acl_id;

    	PARSE_ACL_COMMAND_PARAMETER(argv[1]);
        if(acl_id > MAX_ACL_NUM_ID || ACL_ORIGIN_NUM_ID == acl_id){
            vty_out(vty, "  ERROR, the ACL ID  parameters is greater than %d %s", MAX_ACL_NUM_ID, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        usACL_ID_End = acl_id;

        if(usACL_ID_Start > MAX_ACL_NUM_ID 
            || ACL_ORIGIN_NUM_ID == usACL_ID_Start
            || usACL_ID_End > MAX_ACL_NUM_ID 
            || ACL_ORIGIN_NUM_ID == usACL_ID_End){
            vty_out(vty, "  ERROR, the ACL ID  is illegal %s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }

        if(usACL_ID_Start > usACL_ID_End){
            vty_out(vty, "  ERROR, The first parameter could not be greater than the second.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
	}else{
		vty_out(vty, "ERROR, the length of parameters is illegal", VTY_NEWLINE);
	}

	
	acl_total_num = 0;
	for(i = usACL_ID_Start; i<= usACL_ID_End; i++){
		msg_snd.acl_index = i;
		rv = bsp_switch_acl_get_id_by_index(&msg_snd);		
		PRINT_LOG(PRINT_VAL, "acl_id = %d rsv:%d rv=%d", acl_id, msg_snd.rsv, rv);
		if(rv){
			vty_out(vty, "  ERROR, get ACL id failed. %s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}else
			acl_id = msg_snd.rsv;
		if((MAX_ACL_NUM_ID <= acl_id) 
			|| (acl_id >= MIN_ACL_NUM_ID)){
			//vty_out(vty, "  ACL %d already exists %s", i, VTY_NEWLINE);
		}else{
			acl_total_num++;
			msg_snd.acl_index = i;
			msg_snd.rsv = i;

			rv = bsp_switch_acl_set_id_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  ERROR, set ACL id failed. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}
	}

	if(argc == ACL_ARGC_IS_ONE){
		vty->env.acl_id = usACL_ID_Start;
		if((MIN_ACL_BASE_NUM_ID <= usACL_ID_Start)&&
			(MAX_ACL_BASE_NUM_ID >= usACL_ID_Start)){
				vty->node = CONFIG_ACL_BASE_NODE;/*2000-2999*/
		}else if((MIN_ACL_ADV_NUM_ID <= usACL_ID_Start)&&
			(MAX_ACL_ADV_NUM_ID >= usACL_ID_Start)){
				vty->node = CONFIG_ACL_ADV_NODE;/*3000-3999*/ 
		}else if((MIN_ACL_LINK_NUM_ID <= usACL_ID_Start)&&
			(MAX_ACL_LINK_NUM_ID >= usACL_ID_Start)){
				vty->node = CONFIG_ACL_LINK_NODE;/*4000-4999*/ 
		}else if((MIN_ACL_USER_NUM_ID <= usACL_ID_Start)&&
			(MAX_ACL_USER_NUM_ID >= usACL_ID_Start)){
				vty->node = CONFIG_ACL_USER_NODE;/*5000-5999*/ 
		}
		
	}

	return CMD_SUCCESS;


}

DEFUN(delete_acl_listid,
    delete_acl_listid_cmd,
    "no acl <2000-5999> [<2001-5999>]",
    NO_STR
    "Config ACL\n"
    "ACL ID start\n"
    "ACL ID end\n")
{
	unsigned int i=0, j=0, acl_total_num=0;
	unsigned short acl_id=0, usACL_ID_Start=0, usACL_ID_End=0;
	unsigned int install_flag;
	int rv;
	
	sw_acl_config_msg msg_snd;
	sw_acl_config_msg msg_rsv;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	memset(&msg_rsv, 0x00, sizeof(sw_acl_config_msg));
	if(argc == ACL_ARGC_IS_ONE){
		PARSE_ACL_COMMAND_PARAMETER(argv[0]);
		if(acl_id > MAX_ACL_NUM_ID ||acl_id < MIN_ACL_NUM_ID){
			vty_out(vty,"  ERROR, the ACL ID  is illegal %s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		usACL_ID_Start = acl_id;
		usACL_ID_End = acl_id;
	}else if(argc == ACL_ARGC_IS_TWO){
		PARSE_ACL_COMMAND_PARAMETER(argv[0]);
		if(acl_id > MAX_ACL_NUM_ID ||acl_id < MIN_ACL_NUM_ID){
			vty_out(vty,"  ERROR, the ACL ID  is illegal %s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		usACL_ID_Start = acl_id;
		
		if(acl_id > MAX_ACL_NUM_ID ||acl_id < MIN_ACL_NUM_ID){
			vty_out(vty,"  ERROR, the ACL ID  is illegal %s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}

		PARSE_ACL_COMMAND_PARAMETER(argv[1]);
		usACL_ID_End = acl_id;
		
		if(acl_id > MAX_ACL_NUM_ID ||acl_id < MIN_ACL_NUM_ID){
			vty_out(vty,"  ERROR, the ACL ID  is illegal %s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		if(usACL_ID_Start > usACL_ID_End){
			vty_out(vty, "  ERROR, The first parameter could not be greater than the second.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}

	}

		acl_total_num = 0;
		for(i = usACL_ID_Start; i<= usACL_ID_End; i++){
			msg_snd.acl_index = i;
			rv = bsp_switch_acl_get_id_by_index(&msg_snd);
			if(rv){
				vty_out(vty, "  ERROR, get ACL id failed. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}else
				acl_id = msg_snd.rsv;
			
			if(acl_id > MIN_ACL_NUM_ID && acl_id < MAX_ACL_NUM_ID){				
				msg_snd.acl_index = i;			
				rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);				
				if(rv){
					vty_out(vty, "  ERROR, get ACL id failed. %s", VTY_NEWLINE);
					return CMD_SUCCESS;
				}else
					install_flag = msg_snd.rsv;
				
				if(install_flag ==  ALREADY_INSTALLED_ACL){
					vty_out(vty, "  Error, ACL %d is installed and can't be removed%s", i, VTY_NEWLINE);
					continue;
				}
			}

			acl_total_num++;
			
			msg_snd.acl_index = acl_id;
			msg_snd.rsv = 0;
			rv = bsp_switch_acl_set_ratelimit_rate_via_index(&msg_snd);			
			if(rv){
				vty_out(vty, "  Error, ACL set ratelimit failed. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}

			rv = bsp_switch_acl_set_ratelimit_burst_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, ACL set ratelimit burst failed. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			
			msg_snd.rsv = ORIG_ACL_QOS_COS;
			rv = bsp_switch_acl_set_qos_cos_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, ACL set qos cos failed. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}

			msg_snd.rsv = ORIG_ACL_QOS_DSCP;
			rv = bsp_switch_acl_set_qos_dscp_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, ACL set qos dscp failed. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			
			msg_snd.rsv = ORIG_ACL_QOS_IPPRECEDENCE;
			rv = bsp_switch_acl_set_qos_ipprecedence_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, ACL set qos ipprecedence failed. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			
			msg_snd.rsv = ORIG_ACL_QOS_REDIRECT;
			rv = bsp_switch_acl_set_qos_redirect_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, ACL set qos redirect failed. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			
			
			msg_snd.acl_index = acl_id;
			msg_snd.rsv = ORIG_ACL_QOS_MIRROR;
			rv = bsp_switch_acl_set_qos_mirror_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, ACL set qos mirror failed. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			

			for(j = MIN_RULE_NUM_ID; j <= MAX_RULE_NUM_ID; j++){
				msg_snd.rule_index = j;
				rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);	
				if(rv){
					vty_out(vty, "  Error, ACL rule get id failed. %s", VTY_NEWLINE);
					return CMD_SUCCESS;
				}
				
				if(msg_snd.rsv != ACL_RULE_INDEX_ORIG){
					rv = bsp_switch_acl_check_rule_match_pointer(&msg_snd);
					if(rv){
						vty_out(vty, "  Error, ACL check rule match pointer failed. %s", VTY_NEWLINE);
						return CMD_SUCCESS;
					}
					
					if(msg_snd.rsv == TRUE){
						rv = bsp_switch_acl_rule_free_pointer_via_index(&msg_snd);
						if(rv){
							vty_out(vty, "  Error, ACL rule free pointer failed. %s", VTY_NEWLINE);
							return CMD_SUCCESS;
						}
					}

					msg_snd.rsv = ACL_RULE_INDEX_ORIG;
					rv = bsp_switch_acl_rule_set_id_via_index(&msg_snd);					
					if(rv){
						vty_out(vty, "  Error, ACL rule set pointer id failed. %s", VTY_NEWLINE);
						return CMD_SUCCESS;
					}

					msg_snd.rsv = ACL_RULE_ACTION_NONE;
					rv = bsp_switch_acl_rule_set_action_via_index(&msg_snd);
					if(rv){
						vty_out(vty, "  Error, ACL rule set action failed. %s", VTY_NEWLINE);
						return CMD_SUCCESS;
					}
				}
			}
			
			msg_snd.rsv = ACL_ORIGIN_NUM_ID;
			rv = bsp_switch_acl_set_id_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, ACL set id. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}
	}

	vty_out(vty, "  Removed %d ACL(s) success %s", acl_total_num, VTY_NEWLINE);

	return CMD_SUCCESS;

}

DEFUN(delete_acl_all_listid,
	delete_acl_all_listid_cmd,
	"no acl all",
	NO_STR
	"Config ACL\n"
	"All ACLs\n")
{
	#if 0
	unsigned int i, j, acl_total_num, rv;
	unsigned int acl_id = 0;
	unsigned char installed_flag = 0;
	unsigned short	rule_index = 0;
	bool pointer_flag = FALSE;	

	acl_total_num = 0;
	sw_acl_config_msg msg_snd;
	sw_acl_config_msg msg_rsv;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	memset(&msg_rsv, 0x00, sizeof(sw_acl_config_msg));
	for(i = MIN_ACL_NUM_ID; i <= MAX_ACL_NUM_ID; i++){
		msg_snd.acl_index = i;
		rv = bsp_switch_acl_check_id_exist(&msg_snd);		
		PRINT_LOG(PRINT_VAL, "rv:%d rsv:%d", rv, msg_snd.rsv);
		if((rv == 0) && msg_snd.rsv){
			msg_snd.acl_index = i;
			rv = bsp_switch_acl_get_id_by_index(&msg_snd);
			if(rv){
				vty_out(vty, "  ERROR, get ACL id failed. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}else
				acl_id = msg_snd.rsv;

			rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);				
			if(rv){
				vty_out(vty, "  ERROR, get ACL installed failed. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}else
				installed_flag = msg_snd.rsv;
			
			if(installed_flag == ALREADY_INSTALLED_ACL ){
				vty_out(vty, "  Error, ACL %d is installed and can't be removed%s", i, VTY_NEWLINE);
				continue;
			}
			acl_total_num++;
			
			msg_snd.acl_index = acl_id;
			msg_snd.rsv = 0;
			rv = bsp_switch_acl_set_ratelimit_rate_via_index(&msg_snd);			
			if(rv){
				vty_out(vty, "  Error, ACL set ratelimit failed. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			
			rv = bsp_switch_acl_set_ratelimit_burst_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, ACL set ratelimit burst failed. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			
			msg_snd.rsv = ORIG_ACL_QOS_COS;
			rv = bsp_switch_acl_set_qos_cos_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, ACL set qos cos failed. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}

			msg_snd.rsv = ORIG_ACL_QOS_DSCP;
			rv = bsp_switch_acl_set_qos_dscp_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, ACL set qos dscp failed. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			
			msg_snd.rsv = ORIG_ACL_QOS_IPPRECEDENCE;
			rv = bsp_switch_acl_set_qos_ipprecedence_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, ACL set qos ipprecedence failed. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			
			msg_snd.rsv = ORIG_ACL_QOS_REDIRECT;
			rv = bsp_switch_acl_set_qos_redirect_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, ACL set qos redirect failed. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			
			
			msg_snd.acl_index = acl_id;
			msg_snd.rsv = ORIG_ACL_QOS_MIRROR;
			rv = bsp_switch_acl_set_qos_mirror_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, ACL set qos mirror failed. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			
			for(j = MIN_RULE_NUM_ID; j <= MAX_RULE_NUM_ID; j++){
				msg_snd.rule_index = j;
				rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);	
				if(rv){
					vty_out(vty, "  Error, ACL rule get id failed. %s", VTY_NEWLINE);
					return CMD_SUCCESS;
				}
				
				if(msg_snd.rsv != ACL_RULE_INDEX_ORIG){
					rv = bsp_switch_acl_check_rule_match_pointer(&msg_snd);
					if(rv){
						vty_out(vty, "  Error, ACL check rule match pointer failed. %s", VTY_NEWLINE);
						return CMD_SUCCESS;
					}
					
					if(msg_snd.rsv == TRUE){
						rv = bsp_switch_acl_rule_free_pointer_via_index(&msg_snd);
						if(rv){
							vty_out(vty, "  Error, ACL rule free pointer failed. %s", VTY_NEWLINE);
							return CMD_SUCCESS;
						}
					}

					msg_snd.rsv = ACL_RULE_INDEX_ORIG;
					rv = bsp_switch_acl_rule_set_id_via_index(&msg_snd);					
					if(rv){
						vty_out(vty, "  Error, ACL rule set pointer id failed. %s", VTY_NEWLINE);
						return CMD_SUCCESS;
					}

					msg_snd.rsv = ACL_RULE_ACTION_NONE;
					rv = bsp_switch_acl_rule_set_action_via_index(&msg_snd);
					if(rv){
						vty_out(vty, "  Error, ACL rule set action failed. %s", VTY_NEWLINE);
						return CMD_SUCCESS;
					}
				}
			}
			
			msg_snd.rsv = ACL_ORIGIN_NUM_ID;
			rv = bsp_switch_acl_set_id_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, ACL set id. %s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}

		}

	}

	#endif
	int i = 0, rv = 0, shmid = 0;
	int acl_total_num = 0;
	int acl_id = 0;
	acl_entry_t *acl_tmp = NULL;
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	
		
	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	rv = bsp_switch_acl_all_del(&msg_snd);
//	check_
	//vty_out(vty, "  Removed %d ACL(s) success %s", acl_total_num, VTY_NEWLINE);
	
	
	return CMD_SUCCESS;
}

DEFUN(acl_rule_time_range_on_acl_node,
	acl_rule_time_range_on_acl_node_cmd,
	"time-range <1-1000>",
	"Select time range\n"
	"Time range id\n")
{
	int i=0, rv=0;
	unsigned short acl_id=0, usAclID=0;
	unsigned short usTimeRangeID=0, range_id=0;
	bool pointer_flag=0;
	sw_acl_config_msg msg_snd;
	sw_acl_config_msg msg_rsv;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	memset(&msg_rsv, 0x00, sizeof(sw_acl_config_msg));
	

	PARSE_ACL_COMMAND_PARAMETER(argv[0]);
	usTimeRangeID =  acl_id;

	if(usTimeRangeID < MIN_ACL_TIME_RANGE
		||usTimeRangeID > MAX_ACL_TIME_RANGE)
	{
		vty_out(vty, "	Error, The parameter is illegal.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	sprintf(msg_snd.msg, "%d", usTimeRangeID);		
	PRINT_LOG(PRINT_VAL, "acl_id = %d msg:%s", acl_id, msg_rsv.msg);
	rv = bsp_switch_acl_time_range_get_id_by_index(&msg_rsv);	
	if(rv){
		vty_out(vty, "	Error, get ACL time range id failed. %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	range_id = msg_rsv.rsv;

	sprintf(msg_snd.msg, "%d", usTimeRangeID);		
	PRINT_LOG(PRINT_VAL, "acl_id = %d msg:%s", acl_id, msg_rsv.msg);
	rv = bsp_switch_acl_time_range_get_pointer_null_by_index(&msg_rsv);
	if(rv){
		vty_out(vty, "	Error, set ACL time range id failed. %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	pointer_flag = msg_rsv.rsv;
	
	if(TIME_RANGE_ORIGIN_NUM_ID == range_id || TRUE != pointer_flag){
		vty_out(vty, "	Error, The time range ID is not recode!%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	usAclID = vty->env.acl_id;

   // g_acl_array[usAclID-1].acl_time_range_id = usTimeRangeID;
	
	return CMD_SUCCESS;
}

#if 0

DEFUN(show_acl_listid,
	show_acl_listid_cmd,
	"show list",
	SHOW_STR
	"ACL list\n")
{
	unsigned int i, j, k, num, rv;
	unsigned int port, installed_mode;
	unsigned short usAclID, acl_id;
	unsigned char ucPermitOrDelay[MAX_ACL_STRING_LENGTH/4];
	unsigned char ucTmp[MAX_ACL_STRING_LENGTH];
	unsigned int installPort;
	unsigned char ucACLPort[MAX_ACL_STRING_LENGTH*2];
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
    struct acl_base_rule_src_ip6_entry	*pAclRuleSrcIP6;
    struct acl_adv_rule_src_ip6_entry	*pAclRuleAdvSrcIP6;
    struct acl_adv_rule_dst_ip6_entry	*pAclRuleDstIP6;
	struct acl_link_rule_eth_type_entry *pAclRuleEthType;
	struct acl_link_vlan_attribute	 *pAclRuleVlanAtt;
	short int rule_match_index;
	unsigned short rule_action;
	void *pAclRuleTmp = NULL;
    unsigned char ip6_string[INET6_ADDRSTRLEN]={0};

	unsigned short aclIDInteger, aclIDPointer;
	sw_acl_config_msg msg_snd;
	sw_acl_config_msg msg_rsv;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	memset(&msg_rsv, 0x00, sizeof(sw_acl_config_msg));
	usAclID = vty->env.acl_id;
	msg_snd.acl_index = usAclID;
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(acl_id != usAclID){
		vty_out(vty, "	Warning, ACL: unkown%s", VTY_NEWLINE);
	}else{
		vty_out(vty, "  ACL: %d%s", usAclID, VTY_NEWLINE);
	}
	
	//that have a problem  weiber marked
	msg_snd.acl_index = usAclID;

	rv = bsp_switch_acl_get_install_mode_by_index(&msg_snd);
	installed_mode = msg_snd.rsv;

	if (ACL_QOS_RATELIMIT_MODE == installed_mode){
		msg_snd.acl_port = 0;//port 
		rv = bsp_switch_acl_get_install_port_bit_by_index(&msg_snd);
		port = msg_snd.rsv;
		if(!rv){
			rv = bsp_switch_acl_get_ratelimit_rate_by_index(&msg_snd);
			vty_out(vty, "	 limit rate : %d %s", msg_snd.value0, VTY_NEWLINE);
			rv = bsp_switch_acl_get_ratelimit_burst_by_index(&msg_snd);
			vty_out(vty, "	  burst: %d %s", msg_snd.value1, VTY_NEWLINE);
		}
	}


	rv = bsp_switch_acl_get_install_port_num_by_index(&msg_snd);
	if(msg_snd.rsv == 0){
		vty_out(vty, "	Installed on: no port install.%s", VTY_NEWLINE);
	}else{
		memset(ucACLPort, 0, sizeof(ucACLPort));
		installPort = 0;
		if (PACKET_FILTER_MODE == installed_mode){
			//printf ("PACKET_FILTER_MODE %d\n", __LINE__);//weiber debugging
			aclIDInteger = usAclID / (sizeof(unsigned int) * 8);
			aclIDPointer = usAclID % (sizeof(unsigned int) * 8); 
			
			for (k = 0; k < MAX_PACKET_FILTER_NUM; k++) {	
				msg_rsv.acl_port = k+1;
				msg_rsv.acl_tbl_idx = aclIDInteger+1;
				msg_rsv.acl_index = aclIDPointer;
				rv = bsp_switch_acl_packet_filter_get_table_bit_by_index(&msg_rsv);
				//if (GET_BIT(g_packet_filter_acl_array[k].packet_filter_acl_table[aclIDInteger], aclIDPointer))
				if(msg_rsv.rsv){
					installPort = SET_BIT(installPort, k);
				}
			}
		}else{
			 rv = bsp_switch_acl_get_install_port_num_by_index(&msg_snd);
			 installPort = msg_snd.rsv;	
			 installPort >>= 2;
		}
		
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
		memset(&msg_rsv, 0x00, sizeof(sw_acl_config_msg));
		msg_rsv.acl_index = usAclID;
		msg_rsv.acl_port = installPort;
		
		rv = bsp_switch_parse_pbm_to_port(&msg_rsv);
		memcpy(ucACLPort, msg_rsv.msg, sizeof(ucACLPort));

		vty_out(vty, "	Installed on: %s %s", ucACLPort, VTY_NEWLINE);
	}
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	memset(&msg_rsv, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index = usAclID;
	msg_rsv.acl_index = usAclID;
	for(i=0; i<MAX_ACL_RULE_LIST; i++)
	{
		
		msg_rsv.rule_index = i+1;
		rv = bsp_switch_acl_rule_get_id_by_index(&msg_rsv);
		rule_match_index = msg_rsv.rsv;
		
		if (ACL_RULE_INDEX_ORIG != rule_match_index){			
			 
			rv = bsp_switch_acl_rule_get_action_by_index(&msg_rsv);
			rule_action = msg_rsv.rsv;
			if(ACL_RULE_ACTION_PERMIT == rule_action){
				strcpy((char *)ucPermitOrDelay, ACL_RULE_PERMIT_STR);
			}else if(ACL_RULE_ACTION_DENY == rule_action){
				strcpy((char *)ucPermitOrDelay, ACL_RULE_DENY_STR);
			}else{						  
				strcpy((char *)ucPermitOrDelay, ACL_RULE_NONE_STR);
			}

			vty_out(vty, "Rule %d action: %s %s"
						 , i+1
						 , ucPermitOrDelay
						 , VTY_NEWLINE);
			rv = bsp_switch_acl_check_rule_match_pointer(&msg_rsv);
			if((ACL_RULE_INDEX_ORIG != rule_match_index)
				&&(NULL != (void *)msg_rsv.rsv))
			{
				rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_rsv);
				pAclRuleTmp = (void *)msg_rsv.msg;
				switch(rule_match_index)
				{
					case ACL_RULE_INDEX_ADV_TOS:
						pAclRuleTos = (struct acl_advance_rule_tos_entry *)pAclRuleTmp;
						if(NULL != pAclRuleTos){
							vty_out(vty, "		Match: TOS value  %d %s"
								, pAclRuleTos->rule_adv_match_tos
								, VTY_NEWLINE);
						}else{
							vty_out(vty, "		Match: TOS value  NULL %s"
								, VTY_NEWLINE);
						}
					break;
				
					case ACL_RULE_INDEX_ADV_SRC_PORT:
						pAclRuleSrcPort = (struct acl_advance_rule_src_port_entry *)pAclRuleTmp;
						if(NULL != pAclRuleSrcPort){						
							vty_out(vty, "		  Match: Source port:  %05d %s"
								, pAclRuleSrcPort->rule_adv_match_src_port_start
								, VTY_NEWLINE);
						 }else{
							vty_out(vty, "		  Match: Source port:  NULL %s"
								, VTY_NEWLINE);
						 }
					break;
				
					case ACL_RULE_INDEX_ADV_SRC_IP:
						pAclRuleSrcIP = (struct acl_advance_rule_src_ip_entry *)pAclRuleTmp;
						if(NULL != pAclRuleSrcIP){
							vty_out(vty, "		Match: source ip address:%d.%d.%d.%d %s"
								, (pAclRuleSrcIP->rule_adv_match_src_ip>>24)&0x000000ff
								, (pAclRuleSrcIP->rule_adv_match_src_ip>>16)&0x000000ff
								, (pAclRuleSrcIP->rule_adv_match_src_ip>>8)&0x000000ff
								, pAclRuleSrcIP->rule_adv_match_src_ip&0x000000ff
								, VTY_NEWLINE);
							vty_out(vty, "		  wild card ip address:%d.%d.%d.%d %s"
								, (pAclRuleSrcIP->rule_adv_match_src_wild_ip>>24)&0x000000ff
								, (pAclRuleSrcIP->rule_adv_match_src_wild_ip>>16)&0x000000ff
								, (pAclRuleSrcIP->rule_adv_match_src_wild_ip>>8)&0x000000ff
								, pAclRuleSrcIP->rule_adv_match_src_wild_ip&0x000000ff
								, VTY_NEWLINE);
						}else{
							vty_out(vty, "		Match: source ip address: NULL %s"
								, VTY_NEWLINE);
							vty_out(vty, "		  wild card ip address: NULL %s"
								, VTY_NEWLINE);
						}
					break;
				
					case ACL_RULE_INDEX_ADV_IP_PROTOCOL:
						pAclRuleIpPro = (struct acl_advance_rule_ip_protocol_entry *)pAclRuleTmp;
						if(NULL != pAclRuleIpPro){
							if(IP_PROTOCOL_EGP 
								== pAclRuleIpPro->rule_adv_match_ip_protocol){
								strcpy((char *)ucTmp, "egp");
							}else if(IP_PROTOCOL_ICMP 
								== pAclRuleIpPro->rule_adv_match_ip_protocol){
								strcpy((char *)ucTmp, "icmp");
							}else if(IP_PROTOCOL_IGMP 
								== pAclRuleIpPro->rule_adv_match_ip_protocol){
								strcpy((char *)ucTmp, "igmp");
							}else if(IP_PROTOCOL_TCP 
								== pAclRuleIpPro->rule_adv_match_ip_protocol){
								strcpy((char *)ucTmp, "tcp");
							}else if(IP_PROTOCOL_UDP 
								== pAclRuleIpPro->rule_adv_match_ip_protocol){
								strcpy((char *)ucTmp, "UDP");
							}else if(IP_PROTOCOL_ICMPV6
								== pAclRuleIpPro->rule_adv_match_ip_protocol){
								strcpy((char *)ucTmp, "icmpv6");
							}else{
								//strcpy((char *)ucTmp, "Unkown");
								sprintf(ucTmp,"0x%02x",pAclRuleIpPro->rule_adv_match_ip_protocol);
							}
								
							
							vty_out(vty, "		Match: ip protocol %s %s"
								, ucTmp
								, VTY_NEWLINE);
						}else{
							vty_out(vty, "		Match: ip protocol NULL %s"
								, VTY_NEWLINE);
						}
					break;
				
					case ACL_RULE_INDEX_ADV_IP_PRECEDENCE:
						pAclRuleIpPreced = (struct acl_advance_rule_ip_precedence_entry *)pAclRuleTmp;
						if(NULL != pAclRuleIpPreced){
							vty_out(vty, "		Match: ip precedence %d %s"
								, pAclRuleIpPreced->rule_adv_match_ip_precedence
								, VTY_NEWLINE);
						}else{
							vty_out(vty, "		Match: ip precedence NULL %s"
								, VTY_NEWLINE);
						}
					break;
					
					case ACL_RULE_INDEX_ADV_DST_PORT:
						pAclRuleDstPort = (struct acl_advance_rule_dst_port_entry *)pAclRuleTmp;
							  
						if(NULL != pAclRuleDstPort){
							vty_out(vty, "		Match: destination port:  %05d %s"
								, pAclRuleDstPort->rule_adv_match_dst_port_start
								, VTY_NEWLINE);
						}else{
							vty_out(vty, "		Match: destination port:  NULL %s"
								, VTY_NEWLINE);
						}
						 
					break;
				
					case ACL_RULE_INDEX_ADV_DST_IP:
						pAclRuleDstIp = (struct acl_advance_rule_dst_ip_entry *)pAclRuleTmp;						 
						if(NULL != pAclRuleDstIp){
							vty_out(vty, "		 Match: destination ip address:%d.%d.%d.%d %s"
								, (pAclRuleDstIp->rule_adv_match_dst_ip>>24)&0x000000ff
								, (pAclRuleDstIp->rule_adv_match_dst_ip>>16)&0x000000ff
								, (pAclRuleDstIp->rule_adv_match_dst_ip>>8)&0x000000ff
								, pAclRuleDstIp->rule_adv_match_dst_ip&0x000000ff
								, VTY_NEWLINE);
							vty_out(vty, "		 wild card ip address:%d.%d.%d.%d %s"
								, (pAclRuleDstIp->rule_adv_match_dst_wild_ip>>24)&0x000000ff
								, (pAclRuleDstIp->rule_adv_match_dst_wild_ip>>16)&0x000000ff
								, (pAclRuleDstIp->rule_adv_match_dst_wild_ip>>8)&0x000000ff
								, pAclRuleDstIp->rule_adv_match_dst_wild_ip&0x000000ff
								, VTY_NEWLINE);
						}else{
							vty_out(vty, "		 Match: destination ip address: NULL%s"
								, (pAclRuleDstIp->rule_adv_match_dst_ip>>24)&0x000000ff
								, (pAclRuleDstIp->rule_adv_match_dst_ip>>16)&0x000000ff
								, (pAclRuleDstIp->rule_adv_match_dst_ip>>8)&0x000000ff
								, pAclRuleDstIp->rule_adv_match_dst_ip&0x000000ff
								, VTY_NEWLINE);
							vty_out(vty, "		 wild card ip address: NULL%s"
								, (pAclRuleDstIp->rule_adv_match_dst_wild_ip>>24)&0x000000ff
								, (pAclRuleDstIp->rule_adv_match_dst_wild_ip>>16)&0x000000ff
								, (pAclRuleDstIp->rule_adv_match_dst_wild_ip>>8)&0x000000ff
								, pAclRuleDstIp->rule_adv_match_dst_wild_ip&0x000000ff
								, VTY_NEWLINE);
						}
					break;
				
					case ACL_RULE_INDEX_ADV_DSCP:
						pAclRuleDscp = (struct acl_advance_rule_dscp_entry *)pAclRuleTmp;
							 
						if(NULL != pAclRuleDscp){
							vty_out(vty, "		Match: DSCP value  %d %s"
								, pAclRuleDscp->rule_adv_match_dscp
								, VTY_NEWLINE);
						}else{
							vty_out(vty, "		Match: DSCP value  NULL %s"
								, VTY_NEWLINE);
						}
					break;
				
					case ACL_RULE_INDEX_LNK_VLAN:
						pAclRuleLinkVlan = (struct acl_link_rule_vlan_entry *)pAclRuleTmp;

						if(NULL != pAclRuleLinkVlan){
							vty_out(vty, "		Match: VLAN  %04d %s"
							 , pAclRuleLinkVlan->rule_link_match_vlan_start
							 , VTY_NEWLINE);
						}else{
							vty_out(vty, "		Match: VLAN  NULL %s"
							 , VTY_NEWLINE);
						}
					break;
				
					case ACL_RULE_INDEX_LNK_SRC_MAC:
						pAclRuleLinkSrcMac = (struct acl_link_rule_src_mac_entry *)pAclRuleTmp;
						if(NULL != pAclRuleLinkSrcMac){
							vty_out(vty, "		Match: source MAC address:%02x:%02x:%02x:%02x:%02x:%02x %s"
								, pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[0]
								, pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[1]
								, pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[2]
								, pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[3]
								, pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[4]
								, pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[5]
								, VTY_NEWLINE);
							vty_out(vty, "		source MAC mask:%02x:%02x:%02x:%02x:%02x:%02x %s"
								, pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[0]
								, pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[1]
								, pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[2]
								, pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[3]
								, pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[4]
								, pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[5]
								, VTY_NEWLINE);
						}else{
							vty_out(vty, "		Match: source MAC address: NULL %s"
								, VTY_NEWLINE);
							vty_out(vty, "		source MAC mask: NULL %s"
								, VTY_NEWLINE);
						}
					break;
				
					case ACL_RULE_INDEX_LNK_DST_MAC:
						pAclRuleLinkDstMac = (struct acl_link_rule_dst_mac_entry *)pAclRuleTmp;
						if(NULL != pAclRuleLinkDstMac){
							vty_out(vty, "		  Match: destination MAC address:%02x:%02x:%02x:%02x:%02x:%02x %s"
								, pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[0]
								, pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[1]
								, pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[2]
								, pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[3]
								, pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[4]
								, pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[5]
								, VTY_NEWLINE);
							vty_out(vty, "		 destination MAC mask:%02x:%02x:%02x:%02x:%02x:%02x %s"
								, pAclRuleLinkDstMac->rule_link_match_dst_mac_mask[0]
								, pAclRuleLinkDstMac->rule_link_match_dst_mac_mask[1]
								, pAclRuleLinkDstMac->rule_link_match_dst_mac_mask[2]
								, pAclRuleLinkDstMac->rule_link_match_dst_mac_mask[3]
								, pAclRuleLinkDstMac->rule_link_match_dst_mac_mask[4]
								, pAclRuleLinkDstMac->rule_link_match_dst_mac_mask[5]
								, VTY_NEWLINE);
						}else{
							vty_out(vty, "		  Match: destination MAC address: NULL%s"
								, VTY_NEWLINE);
							vty_out(vty, "		 destination MAC mask: NULL %s"
								, VTY_NEWLINE);
						}
					break;

					
					case ACL_RULE_INDEX_LNK_ETH_TYPE:
						pAclRuleEthType = (struct acl_link_rule_eth_type_entry *)pAclRuleTmp;
						if(NULL != pAclRuleEthType){
							vty_out(vty, "		Match eth-type: 0x%04x %s", 
									pAclRuleEthType->rule_link_match_eth_type, VTY_NEWLINE);
						}else{
							vty_out(vty, "		Match eth-type: NULL%s", VTY_NEWLINE);
						}
					break;
				
					case ACL_RULE_INDEX_BAS_SRC_IP:
						pAclRuleBase = (struct acl_base_rule_entry *)pAclRuleTmp;
						if(NULL != pAclRuleBase){
							vty_out(vty, "		Match: source ip address:%d.%d.%d.%d %s"
								, (pAclRuleBase->rule_base_match_src_ip>>24)&0x000000ff
								, (pAclRuleBase->rule_base_match_src_ip>>16)&0x000000ff
								, (pAclRuleBase->rule_base_match_src_ip>>8)&0x000000ff
								, pAclRuleBase->rule_base_match_src_ip&0x000000ff
								, VTY_NEWLINE);
							vty_out(vty, "		 wild card ip address:%d.%d.%d.%d %s"
								, (pAclRuleBase->rule_base_match_src_wild_ip>>24)&0x000000ff
								, (pAclRuleBase->rule_base_match_src_wild_ip>>16)&0x000000ff
								, (pAclRuleBase->rule_base_match_src_wild_ip>>8)&0x000000ff
								, pAclRuleBase->rule_base_match_src_wild_ip&0x000000ff
								, VTY_NEWLINE);
						}else{
							vty_out(vty, "		Match: source ip address: NULL%s"
								, VTY_NEWLINE);
							vty_out(vty, "		 wild card ip address: NULL%s"
								, VTY_NEWLINE);
						}
					break;

					case ACL_RULE_INDEX_BAS_SRC_IP6:
						pAclRuleSrcIP6 = (struct acl_base_rule_src_ip6_entry *)pAclRuleTmp;
						if(NULL != pAclRuleSrcIP6){
							vty_out(vty, "		Match: source ip6 address:%s %s"
                                , inet_ntop(AF_INET6,&pAclRuleSrcIP6->ip6_address, ip6_string, INET6_ADDRSTRLEN)
								, VTY_NEWLINE);
							vty_out(vty, "		prefix len:%d %s"
                                , pAclRuleSrcIP6->prefix_len
								, VTY_NEWLINE);
						}else{
							vty_out(vty, "		Match: source ip6 address: NULL%s"
								, VTY_NEWLINE);
							vty_out(vty, "		prefix len: NULL%s"
								, VTY_NEWLINE);
						}
					break;  

					case ACL_RULE_INDEX_ADV_SRC_IP6:
						pAclRuleAdvSrcIP6 = (struct acl_adv_rule_src_ip6_entry *)pAclRuleTmp;
						if(NULL != pAclRuleAdvSrcIP6){
							vty_out(vty, "		Match: source ip6 address:%s %s"
                                , inet_ntop(AF_INET6,&pAclRuleAdvSrcIP6->ip6_address, ip6_string, INET6_ADDRSTRLEN)
								, VTY_NEWLINE);
							vty_out(vty, "		prefix len:%d %s"
                                , pAclRuleAdvSrcIP6->prefix_len
								, VTY_NEWLINE);
						}else{
							vty_out(vty, "		Match: source ip6 address: NULL%s"
								, VTY_NEWLINE);
							vty_out(vty, "		prefix len: NULL%s"
								, VTY_NEWLINE);
						}
					break;  

					case ACL_RULE_INDEX_ADV_DST_IP6:
						pAclRuleDstIP6 = (struct acl_adv_rule_dst_ip6_entry *)pAclRuleTmp;
						if(NULL != pAclRuleDstIP6){
							vty_out(vty, "		Match: destination ip6 address:%s %s"
                                , inet_ntop(AF_INET6,&pAclRuleDstIP6->ip6_address, ip6_string, INET6_ADDRSTRLEN)
								, VTY_NEWLINE);
							vty_out(vty, "		prefix len:%d %s"
                                , pAclRuleDstIP6->prefix_len
								, VTY_NEWLINE);
						}else{
							vty_out(vty, "		Match: destination ip6 address: NULL%s"
								, VTY_NEWLINE);
							vty_out(vty, "		prefix len: NULL%s"
								, VTY_NEWLINE);
						}
					break;                      

					case ACL_RULE_INDEX_LNK_OUT_VLAN_ID:
						pAclRuleVlanAtt = (struct acl_link_vlan_attribute *)pAclRuleTmp;
						if(NULL != pAclRuleVlanAtt){
							vty_out(vty, "		Match: outer-vlan-id: %d %s", 
									pAclRuleVlanAtt->vlanID, VTY_NEWLINE);
						}else{
							vty_out(vty, "		Match: outer-vlan-id: NULL %s", VTY_NEWLINE);
						}
						break;
						
					case ACL_RULE_INDEX_LNK_OUT_VLAN_PRI:
						pAclRuleVlanAtt = (struct acl_link_vlan_attribute *)pAclRuleTmp;
						if(NULL != pAclRuleVlanAtt){
							vty_out(vty, "		Match: outer-vlan-pri: %d %s", 
									pAclRuleVlanAtt->vlanPri, VTY_NEWLINE);
						}else{
							vty_out(vty, "		Match: outer-vlan-pri: NULL %s", VTY_NEWLINE);
						}
						break;
						
					case ACL_RULE_INDEX_LNK_INN_VLAN_ID:
						pAclRuleVlanAtt = (struct acl_link_vlan_attribute *)pAclRuleTmp;
						if(NULL != pAclRuleVlanAtt){
							vty_out(vty, "		Match: inner-vlan-id: %d %s", 
									pAclRuleVlanAtt->vlanPri, VTY_NEWLINE);
						}else{
							vty_out(vty, "		Match: inner-vlan-id: NULL %s", VTY_NEWLINE);
						}
						break;
						
					case ACL_RULE_INDEX_LNK_INN_VLAN_PRI:
						pAclRuleVlanAtt = (struct acl_link_vlan_attribute *)pAclRuleTmp;
						if(NULL != pAclRuleVlanAtt){
							vty_out(vty, "		Match: inner-vlan-pri: %d %s", 
									pAclRuleVlanAtt->vlanPri, VTY_NEWLINE);
						}else{
							vty_out(vty, "		Match: inner-vlan-pri: NULL %s", VTY_NEWLINE);
						}
						break;

					
					default:
						vty_out(vty, "illegal %d %d %s"
							, i+1
							, rule_match_index
							, VTY_NEWLINE);
					break;
				}
				
			}
		}
	}
	
	return CMD_SUCCESS;
}
#endif

DEFUN(show_acl, show_acl_cmd,
	"show acl (<2000-5999> |all)",
	SHOW_STR
	"ACL status\n"
	"ACL ID\n"
	"All ACL\n")
{
	unsigned int i=0, j=0, k=0, rv=0;
	unsigned int aclFlags = 0;
	unsigned short usAclID=0, usAClENDid=0, acl_id=0, ruleID=0;
	char ucPermitOrDelay[MAX_ACL_STRING_LENGTH/4];
	unsigned char ucTmp[MAX_ACL_STRING_LENGTH];
	unsigned int installPort = 0;
	unsigned char ucACLPort[MAX_ACL_STRING_LENGTH*2];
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
	struct acl_link_rule_eth_type_entry *pAclRuleEthType = NULL;
	struct acl_link_vlan_attribute	 *pAclRuleVlanAtt = NULL;
	unsigned int port_install=0, install_mode=0;
	int rule_match_index=0;
	unsigned short aclIDInteger=0, aclIDPointer=0;
	unsigned short	rule_action=0;
	int shmid = 0;
	acl_entry_t *acl_tmp = NULL;
    unsigned char ip6_string[INET6_ADDRSTRLEN]={0};
    struct acl_base_rule_src_ip6_entry    *pAclRuleSrcIP6;
    struct acl_adv_rule_src_ip6_entry    *pAclRuleAdvSrcIP6;
    struct acl_adv_rule_dst_ip6_entry    *pAclRuleDstIP6;
    struct acl_user_rule_entry    *pAclRuleUserData;
    char wildCardMaskStr[16]={0};
    char wildCardMaskStrTmp[16]={0};

	sw_acl_config_msg msg_snd;
	sw_acl_config_msg msg_rsv;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	memset(&msg_rsv, 0x00, sizeof(sw_acl_config_msg));
	
#if 1
	acl_tmp = (acl_entry_t *)get_share_memory(&shmid, (key_t)KEY_GET_ACL_ALL, MAX_ACL_NUM_ID*sizeof(acl_entry_t));	
#endif

#if 0
	shmid = shmget((key_t)KEY_GET_ACL_ALL, MAX_ACL_NUM_ID*sizeof(acl_entry_t), 0666|IPC_CREAT);

	printf("get_share_memory. shmid=%d \n",shmid);

	acl_tmp = (acl_entry_t*)shmat(shmid, (void *)0, 0);

	printf("get_share_memory, acl_tmp=%p \n",acl_tmp);
#endif

	rv = bsp_switch_acl_qos_conf_show(&msg_snd);	
	if(rv != BCM_E_NONE)
		return CMD_SUCCESS;
	if(strcmp(argv[0],"all") == 0){
		usAclID = 1;
		usAClENDid = MAX_ACL_NUM_ID;		
	}else{
		PARSE_ACL_COMMAND_PARAMETER(argv[0]);
		if (acl_id < MIN_ACL_NUM_ID|| acl_id > MAX_ACL_NUM_ID){
			vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		usAclID = acl_id;
		usAClENDid = acl_id;
	}
	
	PRINT_LOG(PRINT_VAL, "usAclID=%d usAClENDid=%d", usAclID, usAClENDid);
	do{
		//msg_snd.acl_index = usAclID;			
		acl_id = acl_tmp[usAclID-1].acl_id;
		if(acl_id == usAclID){			
			aclFlags = 1;
			vty_out(vty,"--------------------------------------------%s",VTY_NEWLINE);
			vty_out(vty,"ACL: %d %s", acl_id, VTY_NEWLINE);

			installPort = acl_tmp[usAclID-1].acl_port_install;
			PRINT_LOG(PRINT_VAL, "installPort=0x%x", installPort);
			if(installPort == 0){
				vty_out(vty," Install Port: no port install %s", VTY_NEWLINE);
			}else{		
				//msg_snd.acl_data = installPort;
				//rv = bsp_switch_parse_pbm_to_port(&msg_snd);
				switch_vty_parse_pbm_to_port(installPort, ucACLPort);
				//memcpy(ucACLPort, msg_snd.msg, sizeof(ucACLPort));
				vty_out(vty, " Installed on: %s %s", ucACLPort, VTY_NEWLINE);	
					
			}

			//memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
			//memset(&msg_rsv, 0x00, sizeof(sw_acl_config_msg));
			//msg_snd.acl_index = usAclID;
			for(i = 0; i < MAX_RULE_NUM_ID; i++){
				ruleID = i + 1;
				//msg_snd.rule_index = ruleID;
				//rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);				
				rule_match_index = acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_index;

				//4096 0x1000
				if(rule_match_index != ACL_RULE_INDEX_ORIG){
					//rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
					//rule_action = bsp_switch_acl_rule_get_action_by_index(&msg_snd);
					//rule_action = msg_snd.rsv;
					rule_action = acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_action;
					if(rule_action == ACL_RULE_ACTION_PERMIT){
						strcpy(ucPermitOrDelay ,ACL_RULE_PERMIT_STR);
					}else if(rule_action == ACL_RULE_ACTION_DENY){
						strcpy(ucPermitOrDelay ,ACL_RULE_DENY_STR);
					}else{
						strcpy(ucPermitOrDelay ,ACL_RULE_NONE_STR);
					}
					vty_out(vty, " Rule: %d %s", ruleID, VTY_NEWLINE);
					vty_out(vty, "  Action: %s %s" , ucPermitOrDelay, VTY_NEWLINE);
                    vty_out(vty, "  Match: %s",  VTY_NEWLINE);
					PRINT_LOG(PRINT_VAL, "rule_match_index=0x%x", rule_match_index);
					switch(rule_match_index){				
						case ACL_RULE_INDEX_ADV_TOS:
							//msg_snd.rsv = ACL_RULE_INDEX_ADV_TOS;
							//rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
							//pAclRuleTos = (struct acl_advance_rule_tos_entry *)msg_snd.msg;
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}
							pAclRuleTos = (acl_advance_rule_tos_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
							if(pAclRuleTos != NULL){
								vty_out(vty, "   Tos: %d %s",
									pAclRuleTos->rule_adv_match_tos, VTY_NEWLINE);
							}else{
								vty_out(vty, "   Tos: none %s", VTY_NEWLINE);
							}
							break;
						case ACL_RULE_INDEX_ADV_SRC_PORT:
							//msg_snd.rsv = ACL_RULE_INDEX_ADV_SRC_PORT;
							//rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
							//pAclRuleSrcPort = (struct acl_advance_rule_src_port_entry *)msg_snd.msg;
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}
							pAclRuleSrcPort = (acl_advance_rule_src_port_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
							if(pAclRuleSrcPort != NULL){
								vty_out(vty, "   Source Port:  %d %s",
										pAclRuleSrcPort->rule_adv_match_src_port_start, VTY_NEWLINE);
							}else{
								vty_out(vty, "   Source Port:  none %s", VTY_NEWLINE);
							}
							break;						
						case ACL_RULE_INDEX_ADV_SRC_IP:
							//msg_snd.rsv = ACL_RULE_INDEX_ADV_SRC_IP;
							//rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
							//pAclRuleSrcIP = (acl_advance_rule_src_ip_entry_t *)msg_snd.msg;
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}
							pAclRuleSrcIP = (acl_advance_rule_src_ip_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
							PRINT_LOG(PRINT_VAL, "rule_adv_match_src_ip=%X rule_adv_match_src_wild_ip=%X"
									, pAclRuleSrcIP->rule_adv_match_src_ip
									, pAclRuleSrcIP->rule_adv_match_src_wild_ip);
							if(pAclRuleSrcIP != NULL){
								vty_out(vty, "   Source Ip: ");
								
								vty_out(vty, "%d.%d.%d.%d	%s",
									(pAclRuleSrcIP->rule_adv_match_src_ip>>24)&0x000000ff,
									(pAclRuleSrcIP->rule_adv_match_src_ip>>16)&0x000000ff,
									(pAclRuleSrcIP->rule_adv_match_src_ip>>8)&0x000000ff,
									(pAclRuleSrcIP->rule_adv_match_src_ip>>0)&0x000000ff,
									VTY_NEWLINE);
								
								sprintf(wildCardMaskStrTmp,"%d.%d.%d.%d",
									(pAclRuleSrcIP->rule_adv_match_src_wild_ip>>24)&0x000000ff,
									(pAclRuleSrcIP->rule_adv_match_src_wild_ip>>16)&0x000000ff,
									(pAclRuleSrcIP->rule_adv_match_src_wild_ip>>8)&0x000000ff,
									(pAclRuleSrcIP->rule_adv_match_src_wild_ip>>0)&0x000000ff);

                                convertSubnetToWildcardString(wildCardMaskStrTmp, wildCardMaskStr);
                                vty_out(vty,"   Wildcard: %s %s",wildCardMaskStr,VTY_NEWLINE);
								
							}else{
								vty_out(vty, " malloc failed. %s", VTY_NEWLINE);
								vty_out(vty, "   Source Ip:	none %s", VTY_NEWLINE);
								vty_out(vty, "   Wildcard:  none %s", VTY_NEWLINE);
							}
							break;
							
						case ACL_RULE_INDEX_ADV_IP_PROTOCOL:	
							//msg_snd.rsv = ACL_RULE_INDEX_ADV_IP_PROTOCOL;
							//rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd); 						
							//pAclRuleIpPro = (struct acl_advance_rule_ip_protocol_entry *)msg_snd.msg;
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}
							pAclRuleIpPro = (acl_advance_rule_ip_protocol_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
							if(pAclRuleIpPro != NULL){
								vty_out(vty,"   Ip Protocol: ");
								PRINT_LOG(PRINT_VAL,"Ip protocol:%d(0x%x)",pAclRuleIpPro->rule_adv_match_ip_protocol,pAclRuleIpPro->rule_adv_match_ip_protocol);
								switch(pAclRuleIpPro->rule_adv_match_ip_protocol){
										case IP_PROTOCOL_EGP:
											vty_out(vty," EGP %s",VTY_NEWLINE);
											break;
										case IP_PROTOCOL_ICMP:
											vty_out(vty," ICMP %s",VTY_NEWLINE);
											break;										
										case IP_PROTOCOL_IGMP:
											vty_out(vty," IGMP %s",VTY_NEWLINE);
											break;
										case IP_PROTOCOL_TCP:
											vty_out(vty," TCP %s",VTY_NEWLINE);
											break;								
										case IP_PROTOCOL_UDP:
											vty_out(vty," UDP %s",VTY_NEWLINE);
											break;
										case IP_PROTOCOL_ICMPV6:
											vty_out(vty," ICMPV6 %s",VTY_NEWLINE);
											break;                                        
										default:
											vty_out(vty," %d(0x%02x) %s",pAclRuleIpPro->rule_adv_match_ip_protocol,
                                                        pAclRuleIpPro->rule_adv_match_ip_protocol,VTY_NEWLINE);
											break;
									}
							}
							break;
							
                        case ACL_RULE_INDEX_ADV_IP_PROTOCOL_IPADDR:                         
                            //msg_snd.rsv = ACL_RULE_INDEX_ADV_IP_PROTOCOL;     
                            //rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);                       
                            //pAclRuleIpPro = (struct acl_advance_rule_ip_protocol_entry *)msg_snd.msg;
                            if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
                                PRINT_LOG(PRINT_VAL, "pointer is NULL");             
                                return CMD_SUCCESS;                                  
                            }                                                        
                            pAclRuleIpPro = (acl_advance_rule_ip_protocol_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
                            if(pAclRuleIpPro != NULL){                               
                                vty_out(vty,"   Ip Protocol: ");                     
                                PRINT_LOG(PRINT_VAL,"Ip protocol:%d(0x%x)",pAclRuleIpPro->rule_adv_match_ip_protocol,pAclRuleIpPro->rule_adv_match_ip_protocol);
                                switch(pAclRuleIpPro->rule_adv_match_ip_protocol){
                                    case IP_PROTOCOL_EGP:                        
                                        vty_out(vty," EGP %s",VTY_NEWLINE); 
                                        if (pAclRuleIpPro->src_ip != 0 || pAclRuleIpPro->src_ip_mask != 0){
                                            vty_out(vty, "   Source Ip: ");     

                                            vty_out(vty, "%d.%d.%d.%d       %s",
                                                    (pAclRuleIpPro->src_ip>>24)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip>>16)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip>>8)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip>>0)&0x000000ff,
                                                    VTY_NEWLINE);               

                                            sprintf(wildCardMaskStrTmp,"%d.%d.%d.%d",
                                                    (pAclRuleIpPro->src_ip_mask>>24)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip_mask>>16)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip_mask>>8)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip_mask>>0)&0x000000ff);
                                            convertSubnetToWildcardString(wildCardMaskStrTmp, wildCardMaskStr);
                                            vty_out(vty,"   Wildcard: %s %s",wildCardMaskStr,VTY_NEWLINE);
                                        }                                   

                                        if (pAclRuleIpPro->dst_ip != 0 || pAclRuleIpPro->dst_ip_mask != 0){
                                            vty_out(vty,"   Destination Ip: %d.%d.%d.%d %s",
                                                    (pAclRuleIpPro->dst_ip>>24)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip>>16)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip>>8)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip>>0)&0x000000ff,
                                                    VTY_NEWLINE);
                                            sprintf(wildCardMaskStrTmp,"%d.%d.%d.%d",       
                                                    (pAclRuleIpPro->dst_ip_mask>>24)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip_mask>>16)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip_mask>>8)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip_mask>>0)&0x000000ff);

                                            convertSubnetToWildcardString(wildCardMaskStrTmp, wildCardMaskStr);
                                            vty_out(vty,"   Wildcard: %s %s",wildCardMaskStr,VTY_NEWLINE);
                                        }                                     

                                        break;                                   
                                    case IP_PROTOCOL_ICMP:                       
                                        vty_out(vty," ICMP %s",VTY_NEWLINE);
                                        if (pAclRuleIpPro->src_ip != 0 || pAclRuleIpPro->src_ip_mask != 0){

                                            vty_out(vty, "   Source Ip: ");     

                                            vty_out(vty, "%d.%d.%d.%d       %s",
                                                    (pAclRuleIpPro->src_ip>>24)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip>>16)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip>>8)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip>>0)&0x000000ff,
                                                    VTY_NEWLINE);               

                                            sprintf(wildCardMaskStrTmp,"%d.%d.%d.%d",
                                                    (pAclRuleIpPro->src_ip_mask>>24)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip_mask>>16)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip_mask>>8)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip_mask>>0)&0x000000ff);
                                            convertSubnetToWildcardString(wildCardMaskStrTmp, wildCardMaskStr);
                                            vty_out(vty,"   Wildcard: %s %s",wildCardMaskStr,VTY_NEWLINE);
                                        }                                   

                                        if (pAclRuleIpPro->dst_ip != 0 || pAclRuleIpPro->dst_ip_mask != 0){                                     
                                            vty_out(vty,"   Destination Ip: %d.%d.%d.%d %s",
                                                    (pAclRuleIpPro->dst_ip>>24)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip>>16)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip>>8)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip>>0)&0x000000ff,
                                                    VTY_NEWLINE);
                                            sprintf(wildCardMaskStrTmp,"%d.%d.%d.%d",       
                                                    (pAclRuleIpPro->dst_ip_mask>>24)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip_mask>>16)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip_mask>>8)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip_mask>>0)&0x000000ff);

                                            convertSubnetToWildcardString(wildCardMaskStrTmp, wildCardMaskStr);
                                            vty_out(vty,"   Wildcard: %s %s",wildCardMaskStr,VTY_NEWLINE);
                                        }                                     
                                        break;                                      
                                    case IP_PROTOCOL_IGMP:                       
                                        vty_out(vty," IGMP %s",VTY_NEWLINE);
                                        if (pAclRuleIpPro->src_ip != 0 || pAclRuleIpPro->src_ip_mask != 0){
                                            vty_out(vty, "   Source Ip: ");     

                                            vty_out(vty, "%d.%d.%d.%d       %s",
                                                    (pAclRuleIpPro->src_ip>>24)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip>>16)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip>>8)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip>>0)&0x000000ff,
                                                    VTY_NEWLINE);               

                                            sprintf(wildCardMaskStrTmp,"%d.%d.%d.%d",
                                                    (pAclRuleIpPro->src_ip_mask>>24)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip_mask>>16)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip_mask>>8)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip_mask>>0)&0x000000ff);
                                            convertSubnetToWildcardString(wildCardMaskStrTmp, wildCardMaskStr);
                                            vty_out(vty,"   Wildcard: %s %s",wildCardMaskStr,VTY_NEWLINE);
                                        }                                   

                                        if (pAclRuleIpPro->dst_ip != 0 || pAclRuleIpPro->dst_ip_mask != 0){                                     
                                            vty_out(vty,"   Destination Ip: %d.%d.%d.%d %s",
                                                    (pAclRuleIpPro->dst_ip>>24)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip>>16)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip>>8)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip>>0)&0x000000ff,
                                                    VTY_NEWLINE);
                                            sprintf(wildCardMaskStrTmp,"%d.%d.%d.%d",       
                                                    (pAclRuleIpPro->dst_ip_mask>>24)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip_mask>>16)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip_mask>>8)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip_mask>>0)&0x000000ff);

                                            convertSubnetToWildcardString(wildCardMaskStrTmp, wildCardMaskStr);
                                            vty_out(vty,"   Wildcard: %s %s",wildCardMaskStr,VTY_NEWLINE);
                                        }                                     
                                        break;                                   
                                    case IP_PROTOCOL_TCP:                        
                                        vty_out(vty," TCP %s",VTY_NEWLINE); 
                                        if (pAclRuleIpPro->src_ip != 0 || pAclRuleIpPro->src_ip_mask != 0){
                                            vty_out(vty, "   Source Ip: ");     

                                            vty_out(vty, "%d.%d.%d.%d       %s",
                                                    (pAclRuleIpPro->src_ip>>24)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip>>16)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip>>8)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip>>0)&0x000000ff,
                                                    VTY_NEWLINE);               

                                            sprintf(wildCardMaskStrTmp,"%d.%d.%d.%d",
                                                    (pAclRuleIpPro->src_ip_mask>>24)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip_mask>>16)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip_mask>>8)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip_mask>>0)&0x000000ff);
                                            convertSubnetToWildcardString(wildCardMaskStrTmp, wildCardMaskStr);
                                            vty_out(vty,"   Wildcard: %s %s",wildCardMaskStr,VTY_NEWLINE);
                                        }                                   

                                        if (pAclRuleIpPro->dst_ip != 0 || pAclRuleIpPro->dst_ip_mask != 0){                                     
                                            vty_out(vty,"   Destination Ip: %d.%d.%d.%d %s",
                                                    (pAclRuleIpPro->dst_ip>>24)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip>>16)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip>>8)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip>>0)&0x000000ff,
                                                    VTY_NEWLINE); 
                                            sprintf(wildCardMaskStrTmp,"%d.%d.%d.%d",       
                                                    (pAclRuleIpPro->dst_ip_mask>>24)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip_mask>>16)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip_mask>>8)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip_mask>>0)&0x000000ff);

                                            convertSubnetToWildcardString(wildCardMaskStrTmp, wildCardMaskStr);
                                            vty_out(vty,"   Wildcard: %s %s",wildCardMaskStr,VTY_NEWLINE);
                                        }                                     
                                        break;                              
                                    case IP_PROTOCOL_UDP:                        
                                        vty_out(vty," UDP %s",VTY_NEWLINE); 
                                        if (pAclRuleIpPro->src_ip != 0 || pAclRuleIpPro->src_ip_mask != 0){
                                            vty_out(vty, "   Source Ip: ");     

                                            vty_out(vty, "%d.%d.%d.%d       %s",
                                                    (pAclRuleIpPro->src_ip>>24)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip>>16)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip>>8)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip>>0)&0x000000ff,
                                                    VTY_NEWLINE);               

                                            sprintf(wildCardMaskStrTmp,"%d.%d.%d.%d",
                                                    (pAclRuleIpPro->src_ip_mask>>24)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip_mask>>16)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip_mask>>8)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip_mask>>0)&0x000000ff);
                                            convertSubnetToWildcardString(wildCardMaskStrTmp, wildCardMaskStr);
                                            vty_out(vty,"   Wildcard: %s %s",wildCardMaskStr,VTY_NEWLINE);
                                        }                                   

                                        if (pAclRuleIpPro->dst_ip != 0 || pAclRuleIpPro->dst_ip_mask != 0){                                     
                                            vty_out(vty,"   Destination Ip: %d.%d.%d.%d %s",
                                                    (pAclRuleIpPro->dst_ip>>24)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip>>16)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip>>8)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip>>0)&0x000000ff,
                                                    VTY_NEWLINE); 
                                            sprintf(wildCardMaskStrTmp,"%d.%d.%d.%d",       
                                                    (pAclRuleIpPro->dst_ip_mask>>24)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip_mask>>16)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip_mask>>8)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip_mask>>0)&0x000000ff);

                                            convertSubnetToWildcardString(wildCardMaskStrTmp, wildCardMaskStr);
                                            vty_out(vty,"   Wildcard: %s %s",wildCardMaskStr,VTY_NEWLINE);
                                        }                                     
                                        break;                                   
                                    case IP_PROTOCOL_ICMPV6:                
                                        vty_out(vty," ICMPV6 %s",VTY_NEWLINE);
                                        if (pAclRuleIpPro->src_ip != 0 || pAclRuleIpPro->src_ip_mask != 0){
                                            vty_out(vty, "   Source Ip: ");     

                                            vty_out(vty, "%d.%d.%d.%d       %s",
                                                    (pAclRuleIpPro->src_ip>>24)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip>>16)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip>>8)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip>>0)&0x000000ff,
                                                    VTY_NEWLINE);               

                                            sprintf(wildCardMaskStrTmp,"%d.%d.%d.%d",
                                                    (pAclRuleIpPro->src_ip_mask>>24)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip_mask>>16)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip_mask>>8)&0x000000ff,
                                                    (pAclRuleIpPro->src_ip_mask>>0)&0x000000ff);
                                            convertSubnetToWildcardString(wildCardMaskStrTmp, wildCardMaskStr);
                                            vty_out(vty,"   Wildcard: %s %s",wildCardMaskStr,VTY_NEWLINE);
                                        }                                   

                                        if (pAclRuleIpPro->dst_ip != 0 || pAclRuleIpPro->dst_ip_mask != 0){                                     
                                            vty_out(vty,"   Destination Ip: %d.%d.%d.%d %s",
                                                    (pAclRuleIpPro->dst_ip>>24)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip>>16)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip>>8)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip>>0)&0x000000ff,
                                                    VTY_NEWLINE); 
                                            sprintf(wildCardMaskStrTmp,"%d.%d.%d.%d",       
                                                    (pAclRuleIpPro->dst_ip_mask>>24)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip_mask>>16)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip_mask>>8)&0x000000ff,
                                                    (pAclRuleIpPro->dst_ip_mask>>0)&0x000000ff);

                                            convertSubnetToWildcardString(wildCardMaskStrTmp, wildCardMaskStr);
                                            vty_out(vty,"   Wildcard: %s %s",wildCardMaskStr,VTY_NEWLINE);
                                        }                                     
                                        break;                              
                                    default:                                
                                        vty_out(vty," %d(0x%02x) %s",pAclRuleIpPro->rule_adv_match_ip_protocol,
                                                pAclRuleIpPro->rule_adv_match_ip_protocol,VTY_NEWLINE);
                                        break;                              
                                }                                           
                            }                                                   
                            break; 

                        case ACL_RULE_INDEX_ADV_IP_PROTOCOL_MACADDR:                    
                            //msg_snd.rsv = ACL_RULE_INDEX_ADV_IP_PROTOCOL;     
                            //rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);                       
                            //pAclRuleIpPro = (struct acl_advance_rule_ip_protocol_entry *)msg_snd.msg;
                            if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
                                PRINT_LOG(PRINT_VAL, "pointer is NULL");        
                                return CMD_SUCCESS;                             
                            }                                                   
                            pAclRuleIpPro = (acl_advance_rule_ip_protocol_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
                            if(pAclRuleIpPro != NULL){                          
                                vty_out(vty,"   Ip Protocol: ");                
                                PRINT_LOG(PRINT_VAL,"Ip protocol:%d(0x%x)",pAclRuleIpPro->rule_adv_match_ip_protocol,pAclRuleIpPro->rule_adv_match_ip_protocol);
                                switch(pAclRuleIpPro->rule_adv_match_ip_protocol){
                                    case IP_PROTOCOL_EGP:                   
                                        vty_out(vty," EGP %s",VTY_NEWLINE); 
                                        if (memcmp(pAclRuleIpPro->src_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                            vty_out(vty,"   Source Mac: ");                 

                                            vty_out(vty," %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                    pAclRuleIpPro->src_mac[0],                           
                                                    pAclRuleIpPro->src_mac[1],                           
                                                    pAclRuleIpPro->src_mac[2],                           
                                                    pAclRuleIpPro->src_mac[3],                           
                                                    pAclRuleIpPro->src_mac[4],                           
                                                    pAclRuleIpPro->src_mac[5],                           

                                                    VTY_NEWLINE);                                   

                                            vty_out(vty,"   Mask: %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                    pAclRuleIpPro->src_mac_mask[0],                      
                                                    pAclRuleIpPro->src_mac_mask[1],                      
                                                    pAclRuleIpPro->src_mac_mask[2],                      
                                                    pAclRuleIpPro->src_mac_mask[3],                      
                                                    pAclRuleIpPro->src_mac_mask[4],                      
                                                    pAclRuleIpPro->src_mac_mask[5],                      
                                                    VTY_NEWLINE);                                   
                                        }                                               
                                        if (memcmp(pAclRuleIpPro->dst_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {                                                                                                                  vty_out(vty,"   Destination Mac: ");
                                            vty_out(vty," %02x:%02x:%02x:%02x:%02x:%02x %s",    
                                                    pAclRuleIpPro->dst_mac[0],                               
                                                    pAclRuleIpPro->dst_mac[1],                               
                                                    pAclRuleIpPro->dst_mac[2],                               
                                                    pAclRuleIpPro->dst_mac[3],                          
                                                    pAclRuleIpPro->dst_mac[4],                          
                                                    pAclRuleIpPro->dst_mac[5],                          

                                                    VTY_NEWLINE);                                            

                                            vty_out(vty,"   Mask:%02x:%02x:%02x:%02x:%02x:%02x %s",
                                                    pAclRuleIpPro->dst_mac_mask[0],                     
                                                    pAclRuleIpPro->dst_mac_mask[1],                     
                                                    pAclRuleIpPro->dst_mac_mask[2],                     
                                                    pAclRuleIpPro->dst_mac_mask[3],                     
                                                    pAclRuleIpPro->dst_mac_mask[4],                     
                                                    pAclRuleIpPro->dst_mac_mask[5],                     
                                                    VTY_NEWLINE);                                       
                                        }                                                   
                                        break;                              
                                    case IP_PROTOCOL_ICMP:                  
                                        vty_out(vty," ICMP %s",VTY_NEWLINE);
                                        if (memcmp(pAclRuleIpPro->src_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                            vty_out(vty,"   Source Mac: ");                 

                                            vty_out(vty," %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                    pAclRuleIpPro->src_mac[0],                      
                                                    pAclRuleIpPro->src_mac[1],                      
                                                    pAclRuleIpPro->src_mac[2],                      
                                                    pAclRuleIpPro->src_mac[3],                      
                                                    pAclRuleIpPro->src_mac[4],                      
                                                    pAclRuleIpPro->src_mac[5],                      

                                                    VTY_NEWLINE);
                                            vty_out(vty,"   Mask: %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                    pAclRuleIpPro->src_mac_mask[0],                 
                                                    pAclRuleIpPro->src_mac_mask[1],                 
                                                    pAclRuleIpPro->src_mac_mask[2],                 
                                                    pAclRuleIpPro->src_mac_mask[3],                 
                                                    pAclRuleIpPro->src_mac_mask[4],                 
                                                    pAclRuleIpPro->src_mac_mask[5],                 
                                                    VTY_NEWLINE);                                   
                                        }                                               

                                        if (memcmp(pAclRuleIpPro->dst_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                            vty_out(vty,"   Destination Mac: ");                     

                                            vty_out(vty," %02x:%02x:%02x:%02x:%02x:%02x %s",    
                                                    pAclRuleIpPro->dst_mac[0],                          
                                                    pAclRuleIpPro->dst_mac[1],                          
                                                    pAclRuleIpPro->dst_mac[2],                          
                                                    pAclRuleIpPro->dst_mac[3],                          
                                                    pAclRuleIpPro->dst_mac[4],                          
                                                    pAclRuleIpPro->dst_mac[5],                          

                                                    VTY_NEWLINE);                                            

                                            vty_out(vty,"   Mask:%02x:%02x:%02x:%02x:%02x:%02x %s",
                                                    pAclRuleIpPro->dst_mac_mask[0],                     
                                                    pAclRuleIpPro->dst_mac_mask[1],                     
                                                    pAclRuleIpPro->dst_mac_mask[2],                     
                                                    pAclRuleIpPro->dst_mac_mask[3],                     
                                                    pAclRuleIpPro->dst_mac_mask[4],                     
                                                    pAclRuleIpPro->dst_mac_mask[5],                     
                                                    VTY_NEWLINE);                                       
                                        }                                                   

                                        break;                                      
                                    case IP_PROTOCOL_IGMP:                  
                                        vty_out(vty," IGMP %s",VTY_NEWLINE);
                                        if (memcmp(pAclRuleIpPro->src_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {

                                            vty_out(vty,"   Source Mac: ");
                                            vty_out(vty," %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                    pAclRuleIpPro->src_mac[0],                      
                                                    pAclRuleIpPro->src_mac[1],                      
                                                    pAclRuleIpPro->src_mac[2],                      
                                                    pAclRuleIpPro->src_mac[3],                      
                                                    pAclRuleIpPro->src_mac[4],                      
                                                    pAclRuleIpPro->src_mac[5],                      

                                                    VTY_NEWLINE);                                   

                                            vty_out(vty,"   Mask: %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                    pAclRuleIpPro->src_mac_mask[0],                 
                                                    pAclRuleIpPro->src_mac_mask[1],                 
                                                    pAclRuleIpPro->src_mac_mask[2],                 
                                                    pAclRuleIpPro->src_mac_mask[3],                 
                                                    pAclRuleIpPro->src_mac_mask[4],                 
                                                    pAclRuleIpPro->src_mac_mask[5],                 
                                                    VTY_NEWLINE);                                   
                                        }                                               

                                        if (memcmp(pAclRuleIpPro->dst_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                            vty_out(vty,"   Destination Mac: ");                     

                                            vty_out(vty," %02x:%02x:%02x:%02x:%02x:%02x %s",    
                                                    pAclRuleIpPro->dst_mac[0],                          
                                                    pAclRuleIpPro->dst_mac[1],                          
                                                    pAclRuleIpPro->dst_mac[2],                          
                                                    pAclRuleIpPro->dst_mac[3],                          
                                                    pAclRuleIpPro->dst_mac[4],                          
                                                    pAclRuleIpPro->dst_mac[5],                          

                                                    VTY_NEWLINE);                                            

                                            vty_out(vty,"   Mask:%02x:%02x:%02x:%02x:%02x:%02x %s",

                                                    pAclRuleIpPro->dst_mac_mask[0],                     
                                                    pAclRuleIpPro->dst_mac_mask[1],                     
                                                    pAclRuleIpPro->dst_mac_mask[2],                     
                                                    pAclRuleIpPro->dst_mac_mask[3],                     
                                                    pAclRuleIpPro->dst_mac_mask[4],                     
                                                    pAclRuleIpPro->dst_mac_mask[5],                     
                                                    VTY_NEWLINE);                                       
                                        }                                                   

                                        break;                              
                                    case IP_PROTOCOL_TCP:                   
                                        vty_out(vty," TCP %s",VTY_NEWLINE); 

                                        if (memcmp(pAclRuleIpPro->src_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                            vty_out(vty,"   Source Mac: ");                 

                                            vty_out(vty," %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                    pAclRuleIpPro->src_mac[0],                      
                                                    pAclRuleIpPro->src_mac[1],                      
                                                    pAclRuleIpPro->src_mac[2],                      
                                                    pAclRuleIpPro->src_mac[3],                      
                                                    pAclRuleIpPro->src_mac[4],                      
                                                    pAclRuleIpPro->src_mac[5],                      

                                                    VTY_NEWLINE);                                   

                                            vty_out(vty,"   Mask: %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                    pAclRuleIpPro->src_mac_mask[0],                 
                                                    pAclRuleIpPro->src_mac_mask[1],                 
                                                    pAclRuleIpPro->src_mac_mask[2],                 
                                                    pAclRuleIpPro->src_mac_mask[3],                 
                                                    pAclRuleIpPro->src_mac_mask[4],                 
                                                    pAclRuleIpPro->src_mac_mask[5],                 
                                                    VTY_NEWLINE);                                   
                                        }                                               

                                        if (memcmp(pAclRuleIpPro->dst_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                            vty_out(vty,"   Destination Mac: "); 
                                            vty_out(vty," %02x:%02x:%02x:%02x:%02x:%02x %s",    
                                                    pAclRuleIpPro->dst_mac[0],                          
                                                    pAclRuleIpPro->dst_mac[1],                          
                                                    pAclRuleIpPro->dst_mac[2],                          
                                                    pAclRuleIpPro->dst_mac[3],                          
                                                    pAclRuleIpPro->dst_mac[4],                          
                                                    pAclRuleIpPro->dst_mac[5],                          

                                                    VTY_NEWLINE);                                            

                                            vty_out(vty,"   Mask:%02x:%02x:%02x:%02x:%02x:%02x %s",
                                                    pAclRuleIpPro->dst_mac_mask[0],                     
                                                    pAclRuleIpPro->dst_mac_mask[1],                     
                                                    pAclRuleIpPro->dst_mac_mask[2],                     
                                                    pAclRuleIpPro->dst_mac_mask[3],                     
                                                    pAclRuleIpPro->dst_mac_mask[4],                     
                                                    pAclRuleIpPro->dst_mac_mask[5],                     
                                                    VTY_NEWLINE);                                       
                                        }                                                   


                                        break;                              
                                    case IP_PROTOCOL_UDP:                   
                                        vty_out(vty," UDP %s",VTY_NEWLINE); 

                                        if (memcmp(pAclRuleIpPro->src_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                            vty_out(vty,"   Source Mac: ");                 

                                            vty_out(vty," %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                    pAclRuleIpPro->src_mac[0],                      
                                                    pAclRuleIpPro->src_mac[1],                      
                                                    pAclRuleIpPro->src_mac[2],                      
                                                    pAclRuleIpPro->src_mac[3],                      
                                                    pAclRuleIpPro->src_mac[4],                      
                                                    pAclRuleIpPro->src_mac[5],                      

                                                    VTY_NEWLINE); 
                                            vty_out(vty,"   Mask: %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                    pAclRuleIpPro->src_mac_mask[0],                 
                                                    pAclRuleIpPro->src_mac_mask[1],                 
                                                    pAclRuleIpPro->src_mac_mask[2],                 
                                                    pAclRuleIpPro->src_mac_mask[3],                 
                                                    pAclRuleIpPro->src_mac_mask[4],                 
                                                    pAclRuleIpPro->src_mac_mask[5],                 
                                                    VTY_NEWLINE);                                   
                                        }                                               

                                        if (memcmp(pAclRuleIpPro->dst_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                            vty_out(vty,"   Destination Mac: ");                     

                                            vty_out(vty," %02x:%02x:%02x:%02x:%02x:%02x %s",    
                                                    pAclRuleIpPro->dst_mac[0],                          
                                                    pAclRuleIpPro->dst_mac[1],                          
                                                    pAclRuleIpPro->dst_mac[2],                          
                                                    pAclRuleIpPro->dst_mac[3],                          
                                                    pAclRuleIpPro->dst_mac[4],                          
                                                    pAclRuleIpPro->dst_mac[5],                          

                                                    VTY_NEWLINE);                                            

                                            vty_out(vty,"   Mask:%02x:%02x:%02x:%02x:%02x:%02x %s",
                                                    pAclRuleIpPro->dst_mac_mask[0],                     
                                                    pAclRuleIpPro->dst_mac_mask[1],                     
                                                    pAclRuleIpPro->dst_mac_mask[2],                     
                                                    pAclRuleIpPro->dst_mac_mask[3],                     
                                                    pAclRuleIpPro->dst_mac_mask[4],                     
                                                    pAclRuleIpPro->dst_mac_mask[5],                     
                                                    VTY_NEWLINE);                                       
                                        }                                                   

                                        break;                              
                                    case IP_PROTOCOL_ICMPV6:                
                                        vty_out(vty," ICMPV6 %s",VTY_NEWLINE);

                                        if (memcmp(pAclRuleIpPro->src_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                            vty_out(vty,"   Source Mac: "); 
                                            vty_out(vty," %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                    pAclRuleIpPro->src_mac[0],                      
                                                    pAclRuleIpPro->src_mac[1],                      
                                                    pAclRuleIpPro->src_mac[2],                      
                                                    pAclRuleIpPro->src_mac[3],                      
                                                    pAclRuleIpPro->src_mac[4],                      
                                                    pAclRuleIpPro->src_mac[5],                      

                                                    VTY_NEWLINE);                                   

                                            vty_out(vty,"   Mask: %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                    pAclRuleIpPro->src_mac_mask[0],                 
                                                    pAclRuleIpPro->src_mac_mask[1],                 
                                                    pAclRuleIpPro->src_mac_mask[2],                 
                                                    pAclRuleIpPro->src_mac_mask[3],                 
                                                    pAclRuleIpPro->src_mac_mask[4],                 
                                                    pAclRuleIpPro->src_mac_mask[5],                 
                                                    VTY_NEWLINE);                                   
                                        }                                               

                                        if (memcmp(pAclRuleIpPro->dst_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                            vty_out(vty,"   Destination Mac: ");                     

                                            vty_out(vty," %02x:%02x:%02x:%02x:%02x:%02x %s",    
                                                    pAclRuleIpPro->dst_mac[0],                          
                                                    pAclRuleIpPro->dst_mac[1],                          
                                                    pAclRuleIpPro->dst_mac[2],                          
                                                    pAclRuleIpPro->dst_mac[3],                          
                                                    pAclRuleIpPro->dst_mac[4],                          
                                                    pAclRuleIpPro->dst_mac[5],                          

                                                    VTY_NEWLINE);
                                            vty_out(vty,"   Mask:%02x:%02x:%02x:%02x:%02x:%02x %s",
                                                    pAclRuleIpPro->dst_mac_mask[0],                     
                                                    pAclRuleIpPro->dst_mac_mask[1],                     
                                                    pAclRuleIpPro->dst_mac_mask[2],                     
                                                    pAclRuleIpPro->dst_mac_mask[3],                     
                                                    pAclRuleIpPro->dst_mac_mask[4],                     
                                                    pAclRuleIpPro->dst_mac_mask[5],                     
                                                    VTY_NEWLINE);                                       
                                        }                                                   

                                        break;                                        
                                    default:                                
                                        vty_out(vty," %d(0x%02x) %s",pAclRuleIpPro->rule_adv_match_ip_protocol,
                                                pAclRuleIpPro->rule_adv_match_ip_protocol,VTY_NEWLINE);
                                        break;                              
                                }                                           
                            }                                                   
                            break;  

						case ACL_RULE_INDEX_ADV_IP_PRECEDENCE:
							//msg_snd.rsv = ACL_RULE_INDEX_ADV_IP_PRECEDENCE;
							//rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd); 						
							//pAclRuleIpPreced = (struct acl_advance_rule_ip_precedence_entry *)msg_snd.msg;
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}
							pAclRuleIpPreced = (acl_advance_rule_ip_precedence_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
							if(pAclRuleIpPreced != NULL){
								vty_out(vty,"   Ip Precedence: %d %s", 
									pAclRuleIpPreced->rule_adv_match_ip_precedence, 
									VTY_NEWLINE);
							}else{
								vty_out(vty,"   Ip Precedence:none %s", VTY_NEWLINE);
							}
							break;
							
						case ACL_RULE_INDEX_ADV_DST_PORT:
							//msg_snd.rsv = ACL_RULE_INDEX_ADV_DST_PORT;								
							//rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd); 						
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}
							//pAclRuleDstPort = (struct acl_advance_rule_dst_port_entry *)msg_snd.msg;					
							pAclRuleDstPort = (acl_advance_rule_dst_port_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
							if(pAclRuleDstPort != NULL){
								vty_out(vty,"   Destination Port: %05d %s", 
									pAclRuleDstPort->rule_adv_match_dst_port_start,
									VTY_NEWLINE);
								
							}else{
								vty_out(vty,"   Destination Port: none %s", VTY_NEWLINE);
							}
							
							break;
							
						case ACL_RULE_INDEX_ADV_DST_IP:	
							//msg_snd.rsv = ACL_RULE_INDEX_ADV_DST_IP;
							//rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd); 						
							//pAclRuleDstIp = (struct acl_advance_rule_dst_ip_entry *)msg_snd.msg;							
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}
							pAclRuleDstIp = (acl_advance_rule_dst_ip_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
							if(pAclRuleDstIp != NULL){
								vty_out(vty,"   Destination Ip: %d.%d.%d.%d %s", 
									(pAclRuleDstIp->rule_adv_match_dst_ip>>24)&0x000000ff,
									(pAclRuleDstIp->rule_adv_match_dst_ip>>16)&0x000000ff,
									(pAclRuleDstIp->rule_adv_match_dst_ip>>8)&0x000000ff,
									(pAclRuleDstIp->rule_adv_match_dst_ip>>0)&0x000000ff,
									VTY_NEWLINE);
								
								sprintf(wildCardMaskStrTmp,"%d.%d.%d.%d",
									(pAclRuleDstIp->rule_adv_match_dst_wild_ip>>24)&0x000000ff,
									(pAclRuleDstIp->rule_adv_match_dst_wild_ip>>16)&0x000000ff,
									(pAclRuleDstIp->rule_adv_match_dst_wild_ip>>8)&0x000000ff,
									(pAclRuleDstIp->rule_adv_match_dst_wild_ip>>0)&0x000000ff);

                                convertSubnetToWildcardString(wildCardMaskStrTmp, wildCardMaskStr);
                                vty_out(vty,"   Wildcard: %s %s",wildCardMaskStr,VTY_NEWLINE);
							}else{
								vty_out(vty,"   Destination Ip:none %s", VTY_NEWLINE);
								vty_out(vty,"   Wildcard: none  %s", VTY_NEWLINE);
							}
							break;
							
						case ACL_RULE_INDEX_ADV_DSCP:
							//msg_snd.rsv = ACL_RULE_INDEX_ADV_DSCP;
							//rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd); 						
							//pAclRuleDscp = (struct acl_advance_rule_dscp_entry *)msg_snd.msg;
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}
							pAclRuleDscp = (acl_advance_rule_dscp_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
							if(pAclRuleDscp != NULL){
								vty_out(vty,"   DSCP: %d %s",
									pAclRuleDscp->rule_adv_match_dscp, VTY_NEWLINE);
							}else{
								vty_out(vty,"   DSCP: none %s",VTY_NEWLINE);
							}
							break;
									
						case ACL_RULE_INDEX_LNK_VLAN:
							//msg_snd.rsv = ACL_RULE_INDEX_LNK_VLAN;
							//rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd); 						
							//pAclRuleLinkVlan = (struct acl_link_rule_vlan_entry *)msg_snd.msg;
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}
							pAclRuleLinkVlan = (acl_link_rule_vlan_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
							if(pAclRuleLinkVlan != NULL){
								vty_out(vty,"   Vlan: %d %s", pAclRuleLinkVlan->rule_link_match_vlan_start, VTY_NEWLINE);
							}else{
								vty_out(vty,"   Vlan: none %s",VTY_NEWLINE);
							}
							break;
						case ACL_RULE_INDEX_LNK_SRC_MAC:
							//msg_snd.rsv = ACL_RULE_INDEX_LNK_SRC_MAC;
							//rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd); 						
							//pAclRuleLinkSrcMac = (struct acl_link_rule_src_mac_entry *)msg_snd.msg;							
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}
							pAclRuleLinkSrcMac = (acl_link_rule_src_mac_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
							if(pAclRuleLinkSrcMac != NULL){
								vty_out(vty,"   Source Mac: ");
							
								vty_out(vty," %02x:%02x:%02x:%02x:%02x:%02x	%s",
								pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[0],
								pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[1],
								pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[2],
								pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[3],
								pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[4],
								pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[5],
								
								VTY_NEWLINE);
							
								vty_out(vty,"   Mask: %02x:%02x:%02x:%02x:%02x:%02x %s",
								pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[0],
								pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[1],
								pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[2],
								pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[3],
								pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[4],
								pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[5],
								VTY_NEWLINE);
							}else{
								vty_out(vty,"   Source Mac: none %s",VTY_NEWLINE);
								vty_out(vty,"   Mask: none %s",VTY_NEWLINE);
							}
							break;
						case ACL_RULE_INDEX_LNK_DST_MAC: 
							//msg_snd.rsv = ACL_RULE_INDEX_LNK_DST_MAC;
							//rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd); 						
							//pAclRuleLinkDstMac = (struct acl_link_rule_dst_mac_entry *)msg_snd.msg;							
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}
							pAclRuleLinkDstMac = (acl_link_rule_dst_mac_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
							if(pAclRuleLinkDstMac != NULL){
							vty_out(vty,"   Destination Mac: ");
						
							vty_out(vty," %02x:%02x:%02x:%02x:%02x:%02x	%s",
							pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[0],
							pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[1],
							pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[2],
							pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[3],
							pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[4],
							pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[5],
							
							VTY_NEWLINE);
							
							vty_out(vty,"   Mask:%02x:%02x:%02x:%02x:%02x:%02x %s",
							pAclRuleLinkDstMac->rule_link_match_dst_mac_mask[0],
							pAclRuleLinkDstMac->rule_link_match_dst_mac_mask[1],
							pAclRuleLinkDstMac->rule_link_match_dst_mac_mask[2],
							pAclRuleLinkDstMac->rule_link_match_dst_mac_mask[3],
							pAclRuleLinkDstMac->rule_link_match_dst_mac_mask[4],
							pAclRuleLinkDstMac->rule_link_match_dst_mac_mask[5],
							VTY_NEWLINE);
							}else{
								vty_out(vty,"   Destination Mac: none %s",VTY_NEWLINE);
								vty_out(vty,"   Mask: none %s",VTY_NEWLINE);
							}
							break;
						case ACL_RULE_INDEX_LNK_ETH_TYPE:
							//msg_snd.rsv = ACL_RULE_INDEX_LNK_ETH_TYPE;
							//rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd); 						
							//pAclRuleEthType = (struct acl_link_rule_eth_type_entry *)msg_snd.msg;
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}
							pAclRuleEthType = (acl_link_rule_eth_type_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;							
							if(pAclRuleEthType != NULL){
								vty_out(vty,"   Ethernet Type: 0x%04x %s", 
									pAclRuleEthType->rule_link_match_eth_type,
									VTY_NEWLINE);
								
							}else{
								vty_out(vty,"   Ethernet Type:none %s", VTY_NEWLINE);
							}
							break;
									
						case ACL_RULE_INDEX_LNK_OUT_VLAN_ID:
							//msg_snd.rsv = ACL_RULE_INDEX_LNK_OUT_VLAN_ID;
							//rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd); 						
							//pAclRuleVlanAtt = (struct acl_link_vlan_attribute *)msg_snd.msg;
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}
							pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
							if(pAclRuleVlanAtt != NULL){
								vty_out(vty,"   Outer Vlan ID: %d %s", pAclRuleVlanAtt->vlanID, VTY_NEWLINE);
							}else{
								vty_out(vty,"   Outer Vlan ID:none %s", VTY_NEWLINE);
							}							
							break;
							
						case ACL_RULE_INDEX_LNK_OUT_VLAN_PRI:
							//msg_snd.rsv = ACL_RULE_INDEX_LNK_OUT_VLAN_PRI;
							//rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd); 						
							//pAclRuleVlanAtt = (struct acl_link_vlan_attribute *)msg_snd.msg;
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}
							pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
							if(pAclRuleVlanAtt != NULL){
								vty_out(vty,"   Outer Vlan Priority: %d %s", 
									pAclRuleVlanAtt->vlanPri,
									VTY_NEWLINE);
							}else{
								vty_out(vty,"   Outer Vlan Priority:none %s", VTY_NEWLINE);
							}							

							break;
						case ACL_RULE_INDEX_LNK_INN_VLAN_ID:
							//msg_snd.rsv = ACL_RULE_INDEX_LNK_INN_VLAN_ID;
							//rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd); 						
							//pAclRuleVlanAtt = (struct acl_link_vlan_attribute *)msg_snd.msg;
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}
							pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
							if(pAclRuleVlanAtt != NULL){
 								vty_out(vty,"   Inner Vlan ID: %d %s", pAclRuleVlanAtt->vlanID, VTY_NEWLINE);
							}else{
								vty_out(vty,"   Inner Vlan ID:none %s", VTY_NEWLINE);
							}							
							break;
							
						case ACL_RULE_INDEX_LNK_INN_VLAN_PRI:
							//msg_snd.rsv = ACL_RULE_INDEX_LNK_INN_VLAN_PRI;
							//rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd); 						
							//pAclRuleVlanAtt = (struct acl_link_vlan_attribute *)msg_snd.msg;
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}
							pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
							if(pAclRuleVlanAtt != NULL){
								vty_out(vty,"   Inner Vlan Pri: %d %s", pAclRuleVlanAtt->vlanPri, VTY_NEWLINE);
							}else{
								vty_out(vty,"   Inner Vlan Pri: none %s", VTY_NEWLINE);
							}	
							break;
															
						case ACL_RULE_INDEX_BAS_SRC_IP:
							//msg_snd.rsv = ACL_RULE_INDEX_BAS_SRC_IP;
							//rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd); 													
							//pAclRuleBase = (struct acl_base_rule_entry *)msg_snd.msg;
							
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}
							
							pAclRuleBase = (acl_base_rule_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;							
							PRINT_LOG(PRINT_VAL, "pAclRuleBase=%p ptr=%p ",pAclRuleBase, acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer);
							if(pAclRuleBase != NULL){
								vty_out(vty,"   Source IP: %d.%d.%d.%d %s", 
									(pAclRuleBase->rule_base_match_src_ip>>24)&0x000000ff,
									(pAclRuleBase->rule_base_match_src_ip>>16)&0x000000ff,
									(pAclRuleBase->rule_base_match_src_ip>>8)&0x000000ff,
									(pAclRuleBase->rule_base_match_src_ip>>0)&0x000000ff,
									VTY_NEWLINE);
                                  
								sprintf(wildCardMaskStrTmp,"%d.%d.%d.%d",
									(pAclRuleBase->rule_base_match_src_wild_ip>>24)&0x000000ff,
									(pAclRuleBase->rule_base_match_src_wild_ip>>16)&0x000000ff,
									(pAclRuleBase->rule_base_match_src_wild_ip>>8)&0x000000ff,
									(pAclRuleBase->rule_base_match_src_wild_ip>>0)&0x000000ff);

                                convertSubnetToWildcardString(wildCardMaskStrTmp, wildCardMaskStr);
                                vty_out(vty,"   Wildcard: %s %s",wildCardMaskStr,VTY_NEWLINE);
							}else{
								vty_out(vty,"   Source IP: none %s", VTY_NEWLINE);
								vty_out(vty,"   Wildcard: none %s", VTY_NEWLINE);
							}
							break;
    					case ACL_RULE_INDEX_BAS_SRC_IP6:
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}         
                            pAclRuleSrcIP6 = (acl_base_rule_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
    						if(NULL != pAclRuleSrcIP6){
    							vty_out(vty, "   Source IP6:%s %s"
                                    , inet_ntop(AF_INET6,&pAclRuleSrcIP6->ip6_address, ip6_string, INET6_ADDRSTRLEN)
    								, VTY_NEWLINE);
    							vty_out(vty, "   Prefix Length:%d %s"
                                    , pAclRuleSrcIP6->prefix_len
    								, VTY_NEWLINE);
    						}else{
    							vty_out(vty, "   Source IP6: NULL%s"
    								, VTY_NEWLINE);
    							vty_out(vty, "   Prefix Length: NULL%s"
    								, VTY_NEWLINE);
    						}
    					break;   

    					case ACL_RULE_INDEX_ADV_SRC_IP6:
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}         
                            pAclRuleAdvSrcIP6 = (acl_adv_rule_src_ip6_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
    						if(NULL != pAclRuleAdvSrcIP6){
    							vty_out(vty, "   Source IP6:%s %s"
                                    , inet_ntop(AF_INET6,&pAclRuleAdvSrcIP6->ip6_address, ip6_string, INET6_ADDRSTRLEN)
    								, VTY_NEWLINE);
    							vty_out(vty, "   Prefix Length:%d %s"
                                    , pAclRuleAdvSrcIP6->prefix_len
    								, VTY_NEWLINE);
    						}else{
    							vty_out(vty, "   Source IP6: NULL%s"
    								, VTY_NEWLINE);
    							vty_out(vty, "   Prefix Length: NULL%s"
    								, VTY_NEWLINE);
    						}
    					break;  

    					case ACL_RULE_INDEX_ADV_DST_IP6:
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}         
                            pAclRuleDstIP6 = (acl_adv_rule_dst_ip6_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
    						if(NULL != pAclRuleDstIP6){
    							vty_out(vty, "   Destination IP6:%s %s"
                                    , inet_ntop(AF_INET6,&pAclRuleDstIP6->ip6_address, ip6_string, INET6_ADDRSTRLEN)
    								, VTY_NEWLINE);
    							vty_out(vty, "   Prefix Length:%d %s"
                                    , pAclRuleDstIP6->prefix_len
    								, VTY_NEWLINE);
    						}else{
    							vty_out(vty, "   Destination IP6: NULL%s"
    								, VTY_NEWLINE);
    							vty_out(vty, "   Prefix Length: NULL%s"
    								, VTY_NEWLINE);
    						}
    					break; 
    					case ACL_RULE_INDEX_USER_DEFINED:
							if(acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer == NULL){
								PRINT_LOG(PRINT_VAL, "pointer is NULL");
								return CMD_SUCCESS;
							}         
                            pAclRuleUserData = (acl_user_rule_entry_t *)acl_tmp[usAclID-1].acl_rule[ruleID-1].acl_rule_match_pointer;
    						if(NULL != pAclRuleUserData){
                                vty_out(vty, "   Rule Data: ");
                                for(j = 0; j < pAclRuleUserData->datalen; j++)
                                {
        							vty_out(vty, " 0x%02x", pAclRuleUserData->ruledata[j]);
                                }
                                vty_out(vty, " %s",VTY_NEWLINE);
                                
    							vty_out(vty, "   Data Length:%d %s"
                                    , pAclRuleUserData->datalen
    								, VTY_NEWLINE);
    							vty_out(vty, "   Offset:%d %s"
                                    , pAclRuleUserData->offset
    								, VTY_NEWLINE);                                
    						}else{
    							vty_out(vty, "   Rule Data: NULL%s"
    								, VTY_NEWLINE);
    							vty_out(vty, "   Offset: NULL%s"
    								, VTY_NEWLINE);
    						}
    					break;                             
						default:
							vty_out(vty," None %s", VTY_NEWLINE);
							break;

					}
				}
				
			} 

		}

		usAclID++;
	}while(usAclID <= usAClENDid);


	PRINT_LOG(PRINT_VAL, "acl_id=%d usAclID=%d %d", acl_id, usAclID, atoi(argv[0]));
	if(aclFlags == 0){
		if(usAclID <= usAClENDid)
			vty_out(vty, "  Error, There is no acl exist.%s", VTY_NEWLINE);
		else				
			vty_out(vty, "  Error, ACL(%d) is not exist.%s", atoi(argv[0]), VTY_NEWLINE);
	}


	share_memory_remove(acl_tmp);
	share_memory_delete(shmid);
	return CMD_SUCCESS;
}

DEFUN(no_create_acl_rule_all,
	no_create_acl_rule_all_cmd,
	"no rule all",
	NO_STR
	"Config rule\n"
	"All rules\n")
{
	int i=0, rule_total_num=0, rv=0;
	unsigned short acl_id=0, usAcl_id=0;
	unsigned short usRule_id=0, usRule_id_start=0, usRule_id_end=0;
	short int rule_match_index=0;
	unsigned char install_flag=0;
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	usAcl_id = vty->env.acl_id;
	
	msg_snd.acl_index = usAcl_id;
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	rule_total_num = 0;

	for(i = MIN_RULE_NUM_ID; i<= MAX_RULE_NUM_ID; i++){
		msg_snd.acl_index = usAcl_id;
		msg_snd.rule_index = i;
		rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
		rule_match_index = msg_snd.rsv;		
		if(rule_match_index != ACL_RULE_INDEX_ORIG){
			rule_total_num++;
			rv = bsp_switch_acl_rule_free_pointer_via_index(&msg_snd);
			msg_snd.rsv = ACL_RULE_INDEX_ORIG;
			rv = bsp_switch_acl_rule_set_id_via_index(&msg_snd);
			msg_snd.rsv = ACL_RULE_ACTION_NONE;
			rv = bsp_switch_acl_rule_set_action_via_index(&msg_snd);
		}
	}
	vty_out(vty, "  Remove %d rule(s) success.%s", rule_total_num, VTY_NEWLINE);
		   
	return CMD_SUCCESS;


}

DEFUN(acl_rule_match_src_ip,
	acl_rule_match_src_ip_cmd,
	"rule <1-16> match src-ip A.B.C.D A.B.C.D",
	"Create rule(s) for current ACL\n"
	"Rule ID start\n"
	"Set rule's match condition\n"
	"Source IP address\n"
	"Match the source IP address\n"
	"Wild Card IP address\n")
{
	int i=0, rv=0;
	short int usRuleID=0, acl_id=0, usAcl_id=0;
	unsigned long	src_ip_address=0, wild_card_ip_address=0;
	struct acl_base_rule_entry *pAclRuleSrcIP;
	short int rule_match_index=0;
	unsigned char install_flag=0;
    char wildCardMaskStr[16]={0};
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	usAcl_id = vty->env.acl_id;
	
	PARSE_ACL_COMMAND_PARAMETER(argv[0]);
	usRuleID =	acl_id;
	if(usRuleID > MAX_RULE_NUM_ID ||usRuleID < MIN_RULE_NUM_ID){
		vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
		
		return CMD_SUCCESS;
	}
	
	TS_PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(argv[1], src_ip_address, src_ip_address);
	PRINT_LOG(PRINT_VAL, "argv[1]=%s src_ip_address=%X", argv[1], src_ip_address);
	if((IP_ADDRESS_ILLEGAL == src_ip_address)
		||(IP_ADDRESS_LOCAL == src_ip_address)){
		vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
		
		return CMD_SUCCESS;
	}

    convertSubnetToWildcardString(argv[2], wildCardMaskStr);
    TS_PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(wildCardMaskStr, wild_card_ip_address, wild_card_ip_address);
	PRINT_LOG(PRINT_VAL, "argv[2]=%s wild_card_ip_address=%X", argv[2], wild_card_ip_address);
	
	msg_snd.acl_index = usAcl_id;	
	/*SWITCH_ACL_GET_ID*/
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	/*SWITCH_ACL_INSTALLED_VALID*/	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
		vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	/*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/ 
	msg_snd.rule_index = usRuleID;
	rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
	rule_match_index = msg_snd.rsv;
	PRINT_LOG(PRINT_VAL, "rule_match_index=0x%x", rule_match_index);
	
	if(ACL_RULE_INDEX_ORIG == rule_match_index){
		vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);	
		return CMD_SUCCESS;
	}
		
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
	PRINT_LOG(PRINT_VAL, "rule_match_index=0x%x", rule_match_index);

/*deleted by Vincent, the pointer malloced is not freed after used. 
to fix the preblem, I can free it after used, 
but I prefre don't user the malloc method in this situation*/
#if 0
	pAclRuleSrcIP = malloc(sizeof(acl_base_rule_entry_t));
	if(NULL == pAclRuleSrcIP) {
		vty_out(vty, " Error, malloc failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif    

	if(rule_match_index == ACL_RULE_INDEX_READY){
        pAclRuleSrcIP = (acl_base_rule_entry_t *)msg_snd.msg;/*added by Vincent*/
		pAclRuleSrcIP->rule_base_match_src_ip = src_ip_address;
		pAclRuleSrcIP->rule_base_match_src_wild_ip = wild_card_ip_address;
//		memcpy(msg_snd.msg, (char *)pAclRuleSrcIP, sizeof(acl_base_rule_entry_t));/*deleted by Vincent*/
		PRINT_LOG(PRINT_VAL, "rule_base_match_src_ip=0x%x", pAclRuleSrcIP->rule_base_match_src_ip);		
		rv = bsp_switch_acl_rule_set_pointer_base_src_ip_via_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error, set base src ipaddr failed.(%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
			
	}else if(rule_match_index == ACL_RULE_INDEX_BAS_SRC_IP){

		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		pAclRuleSrcIP = (acl_base_rule_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleSrcIP){
			
			PRINT_LOG(PRINT_VAL, "rule_base_match_src_ip=0x%x", pAclRuleSrcIP->rule_base_match_src_ip);
			pAclRuleSrcIP->rule_base_match_src_ip = src_ip_address;
			pAclRuleSrcIP->rule_base_match_src_wild_ip = wild_card_ip_address;
//			memcpy(msg_snd.msg, (char *)pAclRuleSrcIP, sizeof(acl_base_rule_entry_t));/*deleted by Vincent*/
			rv = bsp_switch_acl_rule_set_pointer_base_src_ip_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, set base src ipaddr failed(%d).%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}else{
			vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
		}
	
	
	
	}else if(rule_match_index != ACL_RULE_INDEX_BAS_SRC_IP){	
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		pAclRuleSrcIP = (acl_base_rule_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleSrcIP){
			vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else{
		vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);	   
		return CMD_SUCCESS;
	}
	

	return CMD_SUCCESS;
}


DEFUN(acl_rule_match_src_ip6,
    acl_rule_match_src_ip6_cmd,
    "rule <1-16> match src-ip6 X:X::X:X <8-128>",
    "Create rule(s) for current ACL\n"
    "Rule ID start\n"
    "Set rule's match condition\n"
    "IPV6 Source IP address\n"
    "Match the source IP6 address\n"
    "prefix-len of IP6 address\n")
{
    int i=0, rv=0;
    short int usRuleID=0, acl_id=0, usAcl_id=0;
   // unsigned long   src_ip_address, wild_card_ip_address;
    struct in6_addr src_ip6_address;
    int ip6_prefix_len=0;
    struct acl_base_rule_src_ip6_entry *pAclRuleSrcIP6;
    short int rule_match_index=0;
    unsigned char install_flag=0;
    sw_acl_config_msg msg_snd;
    memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));  
    usAcl_id = vty->env.acl_id;
    
    PARSE_ACL_COMMAND_PARAMETER(argv[0]);
    usRuleID =  acl_id;
    if(usRuleID > MAX_RULE_NUM_ID ||usRuleID < MIN_RULE_NUM_ID){
        vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
        
        return CMD_SUCCESS;
    }

	if(1 != inet_pton(AF_INET6,argv[1],&src_ip6_address))//1:successfully
	{
		vty_out(vty, "	Error: The source ip6 is invalid.%s", VTY_NEWLINE);
		return CMD_SUCCESS;		
	}

    unsigned char ip6_string[INET6_ADDRSTRLEN]={0};
    

    ip6_prefix_len = atoi(argv[2]);
    if(0 != ip6_prefix_len%8)
    {
        ip6_prefix_len = 8*((ip6_prefix_len/8)+1);
        vty_out(vty, "  Warning, the prefix len should be times of 8, it is set to %d. %s", ip6_prefix_len, VTY_NEWLINE);        
    }
    
    msg_snd.acl_index = usAcl_id;   
    /*SWITCH_ACL_GET_ID*/
    rv = bsp_switch_acl_get_id_by_index(&msg_snd);
    acl_id = msg_snd.rsv;
    if(usAcl_id != acl_id){
        vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
    /*SWITCH_ACL_INSTALLED_VALID*/  
    rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
    install_flag = msg_snd.rsv;
    if (install_flag == ALREADY_INSTALLED_ACL){
        vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    /*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/ 
    msg_snd.rule_index = usRuleID;
    rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
    rule_match_index = msg_snd.rsv;
    PRINT_LOG(PRINT_VAL, "rule_match_index=0x%x", rule_match_index);
    
    if(ACL_RULE_INDEX_ORIG == rule_match_index){
        vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);   
        return CMD_SUCCESS;
    }
        
    memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
    msg_snd.acl_index = usAcl_id;
    msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
    PRINT_LOG(PRINT_VAL, "rule_match_index=0x%x", rule_match_index);

#if 0
    pAclRuleSrcIP6 = malloc(sizeof(acl_base_rule_src_ip6_entry_t));
    if(NULL == pAclRuleSrcIP6) {
        vty_out(vty, " Error, malloc failed.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
#endif

    if(rule_match_index == ACL_RULE_INDEX_READY){
        pAclRuleSrcIP6 = (acl_base_rule_src_ip6_entry_t *)msg_snd.msg;/*add by Vincent*/
        memcpy(&pAclRuleSrcIP6->ip6_address, &src_ip6_address, sizeof(src_ip6_address));
        pAclRuleSrcIP6->prefix_len = ip6_prefix_len;
//        memcpy(msg_snd.msg, (char *)pAclRuleSrcIP6, sizeof(acl_base_rule_src_ip6_entry_t));/*del by Vincent*/
        PRINT_LOG(PRINT_VAL, "rule_base_match_src_ip=%s", 
            inet_ntop(AF_INET6,&pAclRuleSrcIP6->ip6_address, ip6_string, INET6_ADDRSTRLEN));     
        rv = bsp_switch_acl_rule_set_pointer_base_src_ip6_via_index(&msg_snd);
        if(rv){
            vty_out(vty, "  Error, set base src ipaddr failed.(%d) %s", rv, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
            
    }else if(rule_match_index == ACL_RULE_INDEX_BAS_SRC_IP6){

        rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
        if(rv){
            vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        
        pAclRuleSrcIP6 = (acl_base_rule_src_ip6_entry_t *)msg_snd.msg;
        if(NULL != pAclRuleSrcIP6){
            
            //PRINT_LOG(PRINT_VAL, "rule_base_match_src_ip=0x%x", pAclRuleSrcIP6->rule_base_match_src_ip);
            memcpy(&pAclRuleSrcIP6->ip6_address, &src_ip6_address, sizeof(src_ip6_address));
            pAclRuleSrcIP6->prefix_len = ip6_prefix_len;
//            memcpy(msg_snd.msg, (char *)pAclRuleSrcIP6, sizeof(acl_base_rule_src_ip6_entry_t));/*del by Vincent*/
            rv = bsp_switch_acl_rule_set_pointer_base_src_ip6_via_index(&msg_snd);
            if(rv){
                vty_out(vty, "  Error, set base src ip6 addr failed(%d).%s", rv, VTY_NEWLINE);
                return CMD_SUCCESS;
            }
        }else{
            vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
        }
    
    
    
    }else if(rule_match_index != ACL_RULE_INDEX_BAS_SRC_IP6){    
        rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
        pAclRuleSrcIP6 = (acl_base_rule_src_ip6_entry_t *)msg_snd.msg;
        if(NULL != pAclRuleSrcIP6){
            vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }else{
        vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);      
        return CMD_SUCCESS;
    }
    

    return CMD_SUCCESS;
}




DEFUN(acl_rule_match_adv_tos,
	acl_rule_match_adv_tos_cmd,
	"rule <1-16> match tos <0-15>",
	ACL_RULE_STR
	ACL_RULE_ID_START_STR
	ACL_RULE_MATCH_STR
	"Match the Tos\n"
	"Tos value\n")
{
	int i=0, rv=0;
	short int usRuleID=0, usTosValue=0, acl_id=0, usAcl_id=0, rule_match_index=0;
	struct acl_advance_rule_tos_entry *pAclRuleTos;
	unsigned char install_flag=0;
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	
	usAcl_id = vty->env.acl_id;

	PARSE_ACL_COMMAND_PARAMETER(argv[0]);
	if(acl_id < MIN_RULE_NUM_ID || MAX_RULE_NUM_ID < acl_id){
		 vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	usRuleID = acl_id;
	
	PARSE_ACL_COMMAND_PARAMETER(argv[1]);
	if(acl_id < 0 || MAX_RULE_TOS_VALUE < acl_id){
		 vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	usTosValue = acl_id;

	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	msg_snd.acl_index = usAcl_id;
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
	    vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
	    return CMD_SUCCESS;
	}

	msg_snd.rule_index = usRuleID;
	rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
	rule_match_index = msg_snd.rsv;
	if(ACL_RULE_INDEX_ORIG == rule_match_index){
		vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);	
		return CMD_SUCCESS;
	}

	msg_snd.acl_index = usAcl_id;
	msg_snd.rule_index = usRuleID;	
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/

#if 0    
	pAclRuleTos = malloc(sizeof(acl_advance_rule_tos_entry_t));
	if(NULL == pAclRuleTos) {
		vty_out(vty, "  Error, malloc failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif

	if(rule_match_index == ACL_RULE_INDEX_READY){
        pAclRuleTos = (acl_advance_rule_tos_entry_t *)msg_snd.msg;
		pAclRuleTos->rule_adv_match_tos = usTosValue;
		//memcpy(msg_snd.msg, (char *)pAclRuleTos, sizeof(acl_advance_rule_tos_entry_t));
		PRINT_LOG(PRINT_VAL, "usTosValue=0x%x", pAclRuleTos->rule_adv_match_tos);		
		rv = bsp_switch_acl_rule_set_pointer_adv_tos_via_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error, set advanced tos failed.(%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
			
	}else if(rule_match_index == ACL_RULE_INDEX_ADV_TOS){

		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		pAclRuleTos = (acl_advance_rule_tos_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleTos){
			pAclRuleTos->rule_adv_match_tos = usTosValue;
			//memcpy(msg_snd.msg, (char *)pAclRuleTos, sizeof(acl_advance_rule_tos_entry_t));
			rv = bsp_switch_acl_rule_set_pointer_adv_tos_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, set advanced tos failed(%d).%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}else{
			vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
		}
	
	
	
	}else if(rule_match_index != ACL_RULE_INDEX_ADV_TOS){	
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		pAclRuleTos = (acl_advance_rule_tos_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleTos){
			vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else{
		vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);	   
		return CMD_SUCCESS;
	}
	
	
	return CMD_SUCCESS;

}

DEFUN(acl_rule_match_adv_src_port,
	acl_rule_match_adv_src_port_cmd,
	"rule <1-16> match src-port <0-65535>",
	ACL_RULE_STR
	ACL_RULE_ID_START_STR
	ACL_RULE_MATCH_STR
	"Match the source protocol port\n"
	"Protocol port number\n")
{
	int i=0, rv=0;
	short int usRuleID=0, acl_id=0, usAcl_id=0;
	unsigned long ulong_id=0, usSrcStartPValue=0, usSrcEndPValue=0;
	struct acl_advance_rule_src_port_entry *pAclRuleSrcP;
	short int rule_match_index=0;
	unsigned char install_flag=0;
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	
	usAcl_id = vty->env.acl_id;

	PARSE_ACL_COMMAND_PARAMETER(argv[0]);
	if(acl_id <= 0 || acl_id > MAX_RULE_NUM_ID){
		vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	usRuleID = acl_id;
	
	TS_PARSE_LONG_COMMAND_PARAMETER(argv[1]);
	if(ulong_id > MAX_RULE_SRC_PORT_VALUE){
		vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	usSrcStartPValue =	ulong_id;
	usSrcEndPValue = 0;

	msg_snd.acl_index = usAcl_id;
	
	/*SWITCH_ACL_GET_ID*/
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	msg_snd.acl_index = usAcl_id;
	
	/*SWITCH_ACL_INSTALLED_VALID*/
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
	    vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
	    return CMD_SUCCESS;
	}

	/*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/
	
	msg_snd.rule_index = usRuleID;
	rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
	rule_match_index = msg_snd.rsv;
	if(ACL_RULE_INDEX_ORIG == rule_match_index){
		vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);	
		return CMD_SUCCESS;
	}

	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/

#if 0
	pAclRuleSrcP = malloc(sizeof(acl_advance_rule_src_port_entry_t));
	if(NULL == pAclRuleSrcP) {
		vty_out(vty, "  Error, malloc failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif

	if(rule_match_index == ACL_RULE_INDEX_READY){
        pAclRuleSrcP = (acl_advance_rule_src_port_entry_t *)msg_snd.msg;
		pAclRuleSrcP->rule_adv_match_src_port_start= usSrcStartPValue;
		pAclRuleSrcP->rule_adv_match_src_port_end= usSrcEndPValue;
		//memcpy(msg_snd.msg, (char *)pAclRuleSrcP, sizeof(acl_advance_rule_src_port_entry_t));
		PRINT_LOG(PRINT_VAL, "rule_adv_match_src_port_start=0x%x", pAclRuleSrcP->rule_adv_match_src_port_start);		
		rv = bsp_switch_acl_rule_set_pointer_adv_srcp_via_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error, set advanced src port failed.(%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
			
	}else if(rule_match_index == ACL_RULE_INDEX_ADV_SRC_PORT){

		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		pAclRuleSrcP = (acl_advance_rule_src_port_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleSrcP){
			pAclRuleSrcP->rule_adv_match_src_port_start= usSrcStartPValue;
			pAclRuleSrcP->rule_adv_match_src_port_end= usSrcEndPValue;
			//memcpy(msg_snd.msg, (char *)pAclRuleSrcP, sizeof(acl_advance_rule_src_port_entry_t));
			rv = bsp_switch_acl_rule_set_pointer_adv_srcp_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, set advanced src port failed(%d).%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}else{
			vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
		}
	
	
	
	}else if(rule_match_index != ACL_RULE_INDEX_ADV_SRC_PORT){	
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		pAclRuleSrcP = (acl_advance_rule_src_port_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleSrcP){
			vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else{
		vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);	   
		return CMD_SUCCESS;
	}
	
	return CMD_SUCCESS;

}

DEFUN(acl_rule_match_adv_dst_port,
	acl_rule_match_adv_dst_port_cmd,
	"rule <1-16> match dst-port <0-65535>",
	ACL_RULE_STR
	ACL_RULE_ID_START_STR
	ACL_RULE_MATCH_STR
	"Match the destination protocol port\n"
	"Protocol port number\n")
{
	int i=0, rv=0;
	short int usRuleID=0, acl_id=0, usAcl_id=0;
	unsigned long usDstStartPValue=0, usDstEndPValue=0, ulong_id=0;
	struct acl_advance_rule_dst_port_entry *pAclRuleDstP;
	short int rule_match_index=0;
	unsigned char install_flag=0;
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	usAcl_id = vty->env.acl_id;
	
	PARSE_ACL_COMMAND_PARAMETER(argv[0])
	usRuleID =	acl_id;
	if(usRuleID > MAX_RULE_NUM_ID ||usRuleID < MIN_RULE_NUM_ID){
		vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
		
		return CMD_SUCCESS;
	}
	TS_PARSE_LONG_COMMAND_PARAMETER(argv[1]);
	usDstStartPValue =	ulong_id;
	if(usDstStartPValue > MAX_RULE_SRC_PORT_VALUE){
		vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
		
		return CMD_SUCCESS;
	}
	
	usDstEndPValue = 0;
	if(argc>=3){
		TS_PARSE_LONG_COMMAND_PARAMETER(argv[2]);
		usDstEndPValue =  ulong_id;
		if(usDstEndPValue > MAX_RULE_SRC_PORT_VALUE 
			|| usDstEndPValue<MIN_RULE_SRC_PORT_VALUE+1){
			vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
			
			return CMD_SUCCESS;
		}

		if(usDstEndPValue<usDstStartPValue){
			vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
			
			return CMD_SUCCESS;
		}
	}
	
	msg_snd.acl_index = usAcl_id;
	/*SWITCH_ACL_GET_ID*/
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	/*SWITCH_ACL_INSTALLED_VALID*/	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
		vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	/*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/
	
	msg_snd.rule_index = usRuleID;
	rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
	rule_match_index = msg_snd.rsv;
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);
	
	if(ACL_RULE_INDEX_ORIG == rule_match_index){
		vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);	
		return CMD_SUCCESS;
	}

	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
    
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);

#if 0    
	pAclRuleDstP = malloc(sizeof(acl_advance_rule_dst_port_entry_t));
	if(NULL == pAclRuleDstP) {
		vty_out(vty, "  Error, malloc failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif

	if(rule_match_index == ACL_RULE_INDEX_READY){
        pAclRuleDstP = (acl_advance_rule_dst_port_entry_t *)msg_snd.msg;
		pAclRuleDstP->rule_adv_match_dst_port_start = usDstStartPValue;
		pAclRuleDstP->rule_adv_match_dst_port_end = usDstEndPValue;
		//memcpy(msg_snd.msg, (char *)pAclRuleDstP, sizeof(acl_advance_rule_dst_port_entry_t));
		PRINT_LOG(PRINT_VAL, "rule_adv_match_dst_port_start=0x%x", pAclRuleDstP->rule_adv_match_dst_port_start);		
		rv = bsp_switch_acl_rule_set_pointer_dstp_via_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error, set dest port failed.(%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
			
	}else if(rule_match_index == ACL_RULE_INDEX_ADV_DST_PORT){

		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		pAclRuleDstP = (acl_advance_rule_dst_port_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleDstP){
			pAclRuleDstP->rule_adv_match_dst_port_start = usDstStartPValue;
			pAclRuleDstP->rule_adv_match_dst_port_end = usDstEndPValue;
			//memcpy(msg_snd.msg, (char *)pAclRuleDstP, sizeof(acl_advance_rule_dst_port_entry_t));
			rv = bsp_switch_acl_rule_set_pointer_dstp_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, set dest port failed(%d).%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}else{
			vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
		}
	
	
	
	}else if(rule_match_index != ACL_RULE_INDEX_ADV_DST_PORT){	
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		pAclRuleDstP = (acl_advance_rule_dst_port_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleDstP){
			vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else{
		vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);	   
		return CMD_SUCCESS;
	}
	return CMD_SUCCESS;
}

DEFUN(acl_rule_match_adv_ip_protocol,
	acl_rule_match_adv_ip_protocol_cmd,
	"rule <1-16> match ip-protocol (egp|icmp|igmp|tcp|udp|icmpv6|<0-255>)",
	ACL_RULE_STR
	ACL_RULE_ID_START_STR
	ACL_RULE_MATCH_STR
	"Match the ip protocol type\n"
	"EGP protocol packet\n"
	"ICMP protocol packet\n"
	"IGMP protocol packet\n"
	"TCP protocol packet\n"
	"UDP protocol packet\n"
	"ICMPV6 protocol packet\n"
	"self-define protocol packet(e.g 17 for udp)\n")
{
	int i=0, rv=0;
	short int usRuleID, acl_id=0, usAcl_id=0;
	unsigned short usIpProtocol=0;
	struct acl_advance_rule_ip_protocol_entry *pAclRuleIpProtocol;
	short int rule_match_index=0;
	unsigned char install_flag=0;
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	usAcl_id = vty->env.acl_id;

	PARSE_ACL_COMMAND_PARAMETER(argv[0]);
	if(acl_id < MIN_RULE_NUM_ID  || acl_id >MAX_RULE_NUM_ID){
		vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	usRuleID = acl_id;

	if(strcmp(argv[1],"egp") == 0){
		usIpProtocol = IP_PROTOCOL_EGP;
	}else if(strcmp(argv[1],"icmp") == 0){
		usIpProtocol = IP_PROTOCOL_ICMP;
	}else if(strcmp(argv[1],"igmp") == 0){
		usIpProtocol = IP_PROTOCOL_IGMP;
	}else if(strcmp(argv[1],"tcp") == 0){
		usIpProtocol = IP_PROTOCOL_TCP;
	}else if(strcmp(argv[1],"udp") == 0){
		usIpProtocol = IP_PROTOCOL_UDP;
	}else if(strcmp(argv[1],"icmpv6") == 0){
		usIpProtocol = IP_PROTOCOL_ICMPV6;
	}else{
        usIpProtocol = strtoul(argv[1], NULL, 0);
        //if(usIpProtocol)
    }

	msg_snd.acl_index = usAcl_id;
	
	/*SWITCH_ACL_GET_ID*/
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	/*SWITCH_ACL_INSTALLED_VALID*/	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
	    vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
	    return CMD_SUCCESS;
	}
	
	/*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/
	
	msg_snd.rule_index = usRuleID;
	rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
	rule_match_index = msg_snd.rsv;
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);
	
	if(ACL_RULE_INDEX_ORIG == rule_match_index){
		vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);	
		return CMD_SUCCESS;
	}

	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);
#if 0
	pAclRuleIpProtocol = malloc(sizeof(acl_advance_rule_ip_protocol_entry_t));
	if(NULL == pAclRuleIpProtocol) {
		vty_out(vty, "  Error, malloc failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif

	if(rule_match_index == ACL_RULE_INDEX_READY){
        pAclRuleIpProtocol = (acl_advance_rule_ip_protocol_entry_t *)msg_snd.msg;
		pAclRuleIpProtocol->rule_adv_match_ip_protocol = usIpProtocol;
		//memcpy(msg_snd.msg, (char *)pAclRuleIpProtocol, sizeof(acl_advance_rule_ip_protocol_entry_t));
		PRINT_LOG(PRINT_VAL, "rule_adv_match_ip_protocol=0x%x", pAclRuleIpProtocol->rule_adv_match_ip_protocol);		
		rv = bsp_switch_acl_rule_set_pointer_ip_pro_via_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error, set ip precedence failed.(%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
			
	}else if(rule_match_index == ACL_RULE_INDEX_ADV_IP_PROTOCOL){

		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		pAclRuleIpProtocol = (acl_advance_rule_ip_protocol_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleIpProtocol){
			pAclRuleIpProtocol->rule_adv_match_ip_protocol = usIpProtocol;
			//memcpy(msg_snd.msg, (char *)pAclRuleIpProtocol, sizeof(acl_advance_rule_ip_protocol_entry_t));
			rv = bsp_switch_acl_rule_set_pointer_ip_pro_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, set ip precedence failed(%d).%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}else{
			vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
		}

	}else if(rule_match_index != ACL_RULE_INDEX_ADV_IP_PROTOCOL){	
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		pAclRuleIpProtocol = (acl_advance_rule_ip_protocol_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleIpProtocol){
			vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else{
		vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);	   
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;

}

DEFUN(acl_rule_match_adv_ip_protocol_ipaddr,
        acl_rule_match_adv_ip_protocol_ipaddr_cmd,
        "rule <1-16> match ip-protocol (egp|icmp|igmp|tcp|udp|icmpv6|<0-255>) (src-ip A.B.C.D A.B.C.D) (dst-ip A.B.C.D A.B.C.D)",
        ACL_RULE_STR
        ACL_RULE_ID_START_STR
        ACL_RULE_MATCH_STR
        "Match the IP protocol type\n"
        "EGP protocol packet\n"
        "ICMP protocol packet\n"
        "IGMP protocol packet\n"
        "TCP protocol packet\n"
        "UDP protocol packet\n"
        "ICMPV6 protocol packet\n"
        "Self-define protocol packet (e.g., 17 for UDP)\n"
        "Source IP\n"
        "Source IP mask\n"
        "Destination IP\n"
        "Destination IP mask\n")
{ 
    int rv=0, i=0;
    short int usRuleID=0, acl_id=0, usAcl_id=0, rule_match_index=0;
    unsigned short usIpProtocol=0;
    struct acl_advance_rule_ip_protocol_entry *pAclRuleIpProtocol=0;
    unsigned long src_ip=0, dst_ip=0, src_ip_mask=0, dst_ip_mask=0;
    unsigned char src_ip_flag = 0, dst_ip_flag = 0;
    char wildCardMaskStr[16]={0};
    sw_acl_config_msg msg_snd;
    unsigned char install_flag=0;
    memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
    usAcl_id = vty->env.acl_id;

    PARSE_ACL_COMMAND_PARAMETER(argv[0]);
    if (acl_id < MIN_RULE_NUM_ID || acl_id > MAX_RULE_NUM_ID) {
    vty_out(vty, "  Error, The parameter is illegal.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    usRuleID = acl_id;
    if (strcmp(argv[1], "egp") == 0) {
        usIpProtocol = IP_PROTOCOL_EGP;
    } else if (strcmp(argv[1], "icmp") == 0) {
        usIpProtocol = IP_PROTOCOL_ICMP;
    } else if (strcmp(argv[1], "igmp") == 0) {
        usIpProtocol = IP_PROTOCOL_IGMP;
    } else if (strcmp(argv[1], "tcp") == 0) {
        usIpProtocol = IP_PROTOCOL_TCP;
    } else if (strcmp(argv[1], "udp") == 0) {
        usIpProtocol = IP_PROTOCOL_UDP;
    } else if (strcmp(argv[1], "icmpv6") == 0) {
        usIpProtocol = IP_PROTOCOL_ICMPV6;
    } else {
        usIpProtocol = strtoul(argv[1], NULL, 0);
    }

    msg_snd.acl_index = usAcl_id;

    if (argc == 8) {

        if (strcmp(argv[2], "src-ip") == 0) {
            src_ip_flag = 1;
            TS_PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(argv[3], src_ip, src_ip);
            convertSubnetToWildcardString(argv[4], wildCardMaskStr);
            TS_PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(wildCardMaskStr, src_ip_mask, src_ip_mask);
        }
        if (strcmp(argv[5], "dst-ip") == 0) {
            dst_ip_flag = 1;
            TS_PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(argv[6], dst_ip, dst_ip);
            convertSubnetToWildcardString(argv[7], wildCardMaskStr);
            TS_PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(wildCardMaskStr, dst_ip_mask, dst_ip_mask);
        }
    }

   if (argc == 5) {

        if (strcmp(argv[2], "src-ip") == 0) {
            src_ip_flag = 1;
            TS_PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(argv[3], src_ip, src_ip);
            convertSubnetToWildcardString(argv[4], wildCardMaskStr);
            TS_PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(wildCardMaskStr, src_ip_mask, src_ip_mask);
        } else if (strcmp(argv[2], "dst-ip") == 0) {
            dst_ip_flag = 1;
            TS_PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(argv[3], dst_ip, dst_ip);
            convertSubnetToWildcardString(argv[4], wildCardMaskStr);
            TS_PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(wildCardMaskStr, dst_ip_mask, dst_ip_mask);
        }
    }

    rv = bsp_switch_acl_get_id_by_index(&msg_snd);
    acl_id = msg_snd.rsv;
    if (usAcl_id != acl_id) {
        vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
    /*SWITCH_ACL_INSTALLED_VALID*/
    rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
    install_flag = msg_snd.rsv;
    if (install_flag == ALREADY_INSTALLED_ACL) {
        vty_out(vty, "  Warning, current ACL is installed and can't be changed.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    /*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/
    msg_snd.rule_index = usRuleID;
    rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
    rule_match_index = msg_snd.rsv;

    if (ACL_RULE_INDEX_ORIG == rule_match_index) {
        vty_out(vty, "  The rule %d is non-existent, please add rule first.%s",
                usRuleID, VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
    msg_snd.acl_index = usAcl_id;
    msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/

    vty_out(vty, "rule_adv_match_ip_protocol: %u, %s\n", rule_match_index, VTY_NEWLINE);

    if (rule_match_index == ACL_RULE_INDEX_READY) {
        pAclRuleIpProtocol = (acl_advance_rule_ip_protocol_entry_t *)msg_snd.msg;
        pAclRuleIpProtocol->rule_adv_match_ip_protocol = usIpProtocol;

        if (src_ip_flag) {
            pAclRuleIpProtocol->src_ip = src_ip;
            pAclRuleIpProtocol->src_ip_mask = src_ip_mask;
        }
        if (dst_ip_flag) {
            pAclRuleIpProtocol->dst_ip = dst_ip;
            pAclRuleIpProtocol->dst_ip_mask = dst_ip_mask;
        }

        rv = bsp_switch_acl_rule_set_pointer_ip_pro_ipaddr_via_index(&msg_snd);
        if (rv) {
            vty_out(vty, "  Error, setting protocol failed (%d).%s", rv, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    } else if (rule_match_index == ACL_RULE_INDEX_ADV_IP_PROTOCOL_IPADDR) {
        rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
        pAclRuleIpProtocol = (acl_advance_rule_ip_protocol_entry_t *)msg_snd.msg;

        if (NULL != pAclRuleIpProtocol) {
            pAclRuleIpProtocol->rule_adv_match_ip_protocol = usIpProtocol;
            if (src_ip_flag) {
                pAclRuleIpProtocol->src_ip = src_ip;
                pAclRuleIpProtocol->src_ip_mask = src_ip_mask;
            }
            if (dst_ip_flag) {
                pAclRuleIpProtocol->dst_ip = dst_ip;
                pAclRuleIpProtocol->dst_ip_mask = dst_ip_mask;
            }
            rv = bsp_switch_acl_rule_set_pointer_ip_pro_ipaddr_via_index(&msg_snd);
            if (rv) {
                vty_out(vty, "  Error, updating protocol failed (%d).%s", rv, VTY_NEWLINE);
                return CMD_SUCCESS;
            }
        }
    }  else if (rule_match_index != ACL_RULE_INDEX_ADV_IP_PROTOCOL_IPADDR) {
	     if (pAclRuleIpProtocol == NULL) {
            vty_out(vty, "Error: IP protocol rule not found.%s", VTY_NEWLINE);
           return CMD_SUCCESS;
	}
        //vty_out(vty, "rule_adv_match_ip_protocol: %u, %s\n", pAclRuleIpProtocol->rule_adv_match_ip_protocol, VTY_NEWLINE);
        vty_out(vty, "rule_adv_match_ip_protocol: %u, %s\n", pAclRuleIpProtocol->rule_adv_match_ip_protocol, VTY_NEWLINE);
           rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
           pAclRuleIpProtocol = (acl_advance_rule_ip_protocol_entry_t *)msg_snd.msg;
           if (pAclRuleIpProtocol != NULL) {
               vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
               return CMD_SUCCESS;
           }
    } else {
        vty_out(vty, "  Error, No record found.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

ALIAS (acl_rule_match_adv_ip_protocol_ipaddr,
        acl_rule_match_adv_ip_protocol_src_ipaddr_cmd,
        "rule <1-16> match ip-protocol (egp|icmp|igmp|tcp|udp|icmpv6|<0-255>) (src-ip A.B.C.D A.B.C.D)",
        ACL_RULE_STR
        ACL_RULE_ID_START_STR
        ACL_RULE_MATCH_STR
        "Match the IP protocol type\n"
        "EGP protocol packet\n"
        "ICMP protocol packet\n"
        "IGMP protocol packet\n"
        "TCP protocol packet\n"
        "UDP protocol packet\n"
        "ICMPV6 protocol packet\n"
        "Self-define protocol packet (e.g., 17 for UDP)\n"
        "Source IP\n"
        "Source IP mask\n")

ALIAS(acl_rule_match_adv_ip_protocol_ipaddr,
        acl_rule_match_adv_ip_protocol_dst_ipaddr_cmd,
        "rule <1-16> match ip-protocol (egp|icmp|igmp|tcp|udp|icmpv6|<0-255>) (dst-ip A.B.C.D A.B.C.D)",
        ACL_RULE_STR
        ACL_RULE_ID_START_STR
        ACL_RULE_MATCH_STR
        "Match the IP protocol type\n"
        "EGP protocol packet\n"
        "ICMP protocol packet\n"
        "IGMP protocol packet\n"
        "TCP protocol packet\n"
        "UDP protocol packet\n"
        "ICMPV6 protocol packet\n"
        "Self-define protocol packet (e.g., 17 for UDP)\n"
        "Destination IP\n"
        "Destination IP mask\n")

DEFUN(acl_rule_match_adv_ip_protocol_macaddr,
        acl_rule_match_adv_ip_protocol_macaddr_cmd,
        "rule <1-16> match ip-protocol (egp|icmp|igmp|tcp|udp|icmpv6|<0-255>) (src-mac AA:BB:CC:DD:EE:FF AA:BB:CC:DD:EE:FF) (dst-mac AA:BB:CC:DD:EE:FF AA:BB:CC:DD:EE:FF)",
        ACL_RULE_STR
        ACL_RULE_ID_START_STR
        ACL_RULE_MATCH_STR
        "Match the IP protocol type\n"
        "EGP protocol packet\n"
        "ICMP protocol packet\n"
        "IGMP protocol packet\n"
        "TCP protocol packet\n"
        "UDP protocol packet\n"
        "ICMPV6 protocol packet\n"
        "Self-define protocol packet (e.g., 17 for UDP)\n"
        "Source MAC\n"
        "Source MAC mask\n"
        "Destination MAC\n"
        "Destination MAC mask\n")
{
    int rv=0, i=0;
    short int usRuleID=0, acl_id=0, usAcl_id=0, rule_match_index=0;
    unsigned short usIpProtocol=0;
    struct acl_advance_rule_ip_protocol_entry *pAclRuleIpProtocol;
    unsigned char src_mac_flag = 0, dst_mac_flag = 0;
    unsigned long mac_set_flag=0;
    mac_address_t mac_address;
    char mac_addr_string[32];
    mac_address_t src_macc, dst_macc;
    mac_address_t src_mac_maskk, dst_mac_maskk;
    sw_acl_config_msg msg_snd;
    unsigned char install_flag=0;
    memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
    usAcl_id = vty->env.acl_id;

    PARSE_ACL_COMMAND_PARAMETER(argv[0]);
    if (acl_id < MIN_RULE_NUM_ID || acl_id > MAX_RULE_NUM_ID) {
    vty_out(vty, "  Error, The parameter is illegal.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    usRuleID = acl_id;
    if (strcmp(argv[1], "egp") == 0) {
        usIpProtocol = IP_PROTOCOL_EGP;
   } else if (strcmp(argv[1], "icmp") == 0) {
        usIpProtocol = IP_PROTOCOL_ICMP;
    } else if (strcmp(argv[1], "igmp") == 0) {
        usIpProtocol = IP_PROTOCOL_IGMP;
    } else if (strcmp(argv[1], "tcp") == 0) {
        usIpProtocol = IP_PROTOCOL_TCP;
    } else if (strcmp(argv[1], "udp") == 0) {
        usIpProtocol = IP_PROTOCOL_UDP;
    } else if (strcmp(argv[1], "icmpv6") == 0) {
        usIpProtocol = IP_PROTOCOL_ICMPV6;
    } else {
        usIpProtocol = strtoul(argv[1], NULL, 0);
    }

    msg_snd.acl_index = usAcl_id;

    if (argc == 8) {

        if (strcmp(argv[2], "src-mac") == 0) {
        src_mac_flag = 1;
        PARSE_STRING_COMMAND_PARAMETER_AND_CHECK_LENGTH(argv[3], &mac_addr_string, mac_address,17 );
        rv = ts_switch_parse_mac_addr_from_string(mac_addr_string, mac_address);

        for(i=0; i<BYTES_IN_MAC_ADDRESS; i++){
            src_macc[i] = mac_address[i];
        }
        PARSE_STRING_COMMAND_PARAMETER_AND_CHECK_LENGTH(argv[4],  &mac_addr_string, mac_address,17 );
        rv = ts_switch_parse_mac_addr_from_string( mac_addr_string, mac_address );

        for(i=0; i<BYTES_IN_MAC_ADDRESS; i++){
            src_mac_maskk[i] = mac_address[i];
        }
}
        if (strcmp(argv[5], "dst-mac") == 0) {
        dst_mac_flag = 1;
        PARSE_STRING_COMMAND_PARAMETER_AND_CHECK_LENGTH(argv[6],  &mac_addr_string, mac_address,17 );
        rv = ts_switch_parse_mac_addr_from_string(mac_addr_string, mac_address);

            for(i=0; i<BYTES_IN_MAC_ADDRESS; i++){
                dst_macc[i] = mac_address[i];
            }
        PARSE_STRING_COMMAND_PARAMETER_AND_CHECK_LENGTH(argv[7],  &mac_addr_string, mac_address,17 );
        rv = ts_switch_parse_mac_addr_from_string(mac_addr_string, mac_address);

            for(i=0; i<BYTES_IN_MAC_ADDRESS; i++){
                dst_mac_maskk[i] = mac_address[i];
            }
    }
}
    if (argc == 5) {

        if (strcmp(argv[2], "src-mac") == 0) {
        src_mac_flag = 1;
        PARSE_STRING_COMMAND_PARAMETER_AND_CHECK_LENGTH(argv[3], &mac_addr_string, mac_address,17 );
        rv = ts_switch_parse_mac_addr_from_string(mac_addr_string, mac_address);

        for(i=0; i<BYTES_IN_MAC_ADDRESS; i++){
            src_macc[i] = mac_address[i];
        }
        PARSE_STRING_COMMAND_PARAMETER_AND_CHECK_LENGTH(argv[4],  &mac_addr_string, mac_address,17 );
        rv = ts_switch_parse_mac_addr_from_string( mac_addr_string, mac_address );

        for(i=0; i<BYTES_IN_MAC_ADDRESS; i++){
            src_mac_maskk[i] = mac_address[i];
        }
}
       else if (strcmp(argv[2], "dst-mac") == 0) {
        dst_mac_flag = 1;
        PARSE_STRING_COMMAND_PARAMETER_AND_CHECK_LENGTH(argv[3],  &mac_addr_string, mac_address,17 );
        rv = ts_switch_parse_mac_addr_from_string(mac_addr_string, mac_address);

            for(i=0; i<BYTES_IN_MAC_ADDRESS; i++){
                dst_macc[i] = mac_address[i];
            }
        PARSE_STRING_COMMAND_PARAMETER_AND_CHECK_LENGTH(argv[4],  &mac_addr_string, mac_address,17 );
        rv = ts_switch_parse_mac_addr_from_string(mac_addr_string, mac_address);

            for(i=0; i<BYTES_IN_MAC_ADDRESS; i++){
                dst_mac_maskk[i] = mac_address[i];
            }
    }
}

    rv = bsp_switch_acl_get_id_by_index(&msg_snd);
    acl_id = msg_snd.rsv;
    if (usAcl_id != acl_id) {
        vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
    /*SWITCH_ACL_INSTALLED_VALID*/
    rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
    install_flag = msg_snd.rsv;
    if (install_flag == ALREADY_INSTALLED_ACL) {
        vty_out(vty, "  Warning, current ACL is installed and can't be changed.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    /*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/
msg_snd.rule_index = usRuleID;
    rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
    rule_match_index = msg_snd.rsv;

    if (ACL_RULE_INDEX_ORIG == rule_match_index) {
        vty_out(vty, "  The rule %d is non-existent, please add rule first.%s",
                usRuleID, VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
    msg_snd.acl_index = usAcl_id;
    msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/

    if (rule_match_index == ACL_RULE_INDEX_READY) {
        pAclRuleIpProtocol = (acl_advance_rule_ip_protocol_entry_t *)msg_snd.msg;
        pAclRuleIpProtocol->rule_adv_match_ip_protocol = usIpProtocol;

        if (src_mac_flag) {
            for (i = 0; i < BYTES_IN_MAC_ADDRESS; i++) {
                pAclRuleIpProtocol->src_mac[i] = src_macc[i];
                pAclRuleIpProtocol->src_mac_mask[i] = src_mac_maskk[i];
            }
        }
        if (dst_mac_flag) {
            for (i = 0; i < BYTES_IN_MAC_ADDRESS; i++) {
                pAclRuleIpProtocol->dst_mac[i] = dst_macc[i];
                pAclRuleIpProtocol->dst_mac_mask[i] = dst_mac_maskk[i];
            }
        }
     mac_set_flag = 1;
        rv = bsp_switch_acl_rule_set_pointer_ip_pro_macaddr_via_index(&msg_snd);
        if (rv) {
            vty_out(vty, "  Error, setting protocol failed (%d).%s", rv, VTY_NEWLINE);
            return CMD_SUCCESS;
      }
     } else if (rule_match_index == ACL_RULE_INDEX_ADV_IP_PROTOCOL_MACADDR && mac_set_flag == 0) {
        rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
        pAclRuleIpProtocol = (acl_advance_rule_ip_protocol_entry_t *)msg_snd.msg;

        if (NULL != pAclRuleIpProtocol) {
            pAclRuleIpProtocol->rule_adv_match_ip_protocol = usIpProtocol;
            if (src_mac_flag) {
            for (i = 0; i < BYTES_IN_MAC_ADDRESS; i++) {
                pAclRuleIpProtocol->src_mac[i] = src_macc[i];
                pAclRuleIpProtocol->src_mac_mask[i] = src_mac_maskk[i];
            }
        }
        if (dst_mac_flag) {
            for (i = 0; i < BYTES_IN_MAC_ADDRESS; i++) {
                pAclRuleIpProtocol->dst_mac[i] = dst_macc[i];
                pAclRuleIpProtocol->dst_mac_mask[i] = dst_mac_maskk[i];
            }
        }
        mac_set_flag = 1;
            rv = bsp_switch_acl_rule_set_pointer_ip_pro_macaddr_via_index(&msg_snd);
            if (rv) {
                vty_out(vty, "  Error, updating protocol failed (%d).%s", rv, VTY_NEWLINE);
                return CMD_SUCCESS;
            }
        }

    }  else if (rule_match_index != ACL_RULE_INDEX_ADV_IP_PROTOCOL_MACADDR  || mac_set_flag == 1 ) {
           rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
           pAclRuleIpProtocol = (acl_advance_rule_ip_protocol_entry_t *)msg_snd.msg;
           if (pAclRuleIpProtocol != NULL) {
               vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
               return CMD_SUCCESS;
           }
    } else {
        vty_out(vty, "  Error, No record found.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    return CMD_SUCCESS;
}

ALIAS (acl_rule_match_adv_ip_protocol_macaddr,
        acl_rule_match_adv_ip_protocol_src_macaddr_cmd,
        "rule <1-16> match ip-protocol (egp|icmp|igmp|tcp|udp|icmpv6|<0-255>) (src-mac AA:BB:CC:DD:EE:FF AA:BB:CC:DD:EE:FF)",
        ACL_RULE_STR
        ACL_RULE_ID_START_STR
        ACL_RULE_MATCH_STR
        "Match the IP protocol type\n"
        "EGP protocol packet\n"
        "ICMP protocol packet\n"
        "IGMP protocol packet\n"
        "TCP protocol packet\n"
        "UDP protocol packet\n"
        "ICMPV6 protocol packet\n"
        "Self-define protocol packet (e.g., 17 for UDP)\n"
        "Source MAC\n"
        "Source MAC mask\n")

ALIAS(acl_rule_match_adv_ip_protocol_macaddr,
        acl_rule_match_adv_ip_protocol_dst_macaddr_cmd,
        "rule <1-16> match ip-protocol (egp|icmp|igmp|tcp|udp|icmpv6|<0-255>) (dst-mac AA:BB:CC:DD:EE:FF AA:BB:CC:DD:EE:FF)",
        ACL_RULE_STR
        ACL_RULE_ID_START_STR
        ACL_RULE_MATCH_STR
        "Match the IP protocol type\n"
        "EGP protocol packet\n"
        "ICMP protocol packet\n"
        "IGMP protocol packet\n"
        "TCP protocol packet\n"
        "UDP protocol packet\n"
        "ICMPV6 protocol packet\n"
        "Self-define protocol packet (e.g., 17 for UDP)\n"
        "Destination MAC\n"
        "Destination MAC mask\n")

DEFUN(acl_rule_match_adv_ip_precedence,
	acl_rule_match_adv_ip_precedence_cmd,
	"rule <1-16> match ip-precedence <0-7>",
	ACL_RULE_STR
	ACL_RULE_ID_START_STR
	ACL_RULE_MATCH_STR
	"Match the ip precedence\n"
	"Ip precedence\n")
{
	int i=0, rv=0;
	short int usRuleID=0, acl_id=0, usAcl_id=0;
	unsigned short usIpPrecedence=0;
	struct acl_advance_rule_ip_precedence_entry *pAclRuleIpPrecedence;
	short int rule_match_index=0;
	unsigned char install_flag=0;
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	usAcl_id = vty->env.acl_id;

	PARSE_ACL_COMMAND_PARAMETER(argv[0]);
	if(acl_id < MIN_RULE_NUM_ID  || acl_id >MAX_RULE_NUM_ID){
		vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	usRuleID = acl_id;

	PARSE_ACL_COMMAND_PARAMETER(argv[1]);
	if(acl_id < 0  || acl_id >MAX_RULE_IP_PRECE_VALUE){
		vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	usIpPrecedence = acl_id;

	msg_snd.acl_index = usAcl_id;
	/*SWITCH_ACL_GET_ID*/
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	/*SWITCH_ACL_INSTALLED_VALID*/	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
	    vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
	    return CMD_SUCCESS;
	}
	
	/*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/
	
	msg_snd.rule_index = usRuleID;
	rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
	rule_match_index = msg_snd.rsv;
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);
	
	if(ACL_RULE_INDEX_ORIG == rule_match_index){
		vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);	
		return CMD_SUCCESS;
	}

	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);

#if 0
	pAclRuleIpPrecedence = malloc(sizeof(acl_advance_rule_ip_precedence_entry_t));
	if(NULL == pAclRuleIpPrecedence) {
		vty_out(vty, "  Error, malloc failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif

	if(rule_match_index == ACL_RULE_INDEX_READY){
        pAclRuleIpPrecedence = (acl_advance_rule_ip_precedence_entry_t *)msg_snd.msg;
		pAclRuleIpPrecedence->rule_adv_match_ip_precedence = usIpPrecedence;
		//memcpy(msg_snd.msg, (char *)pAclRuleIpPrecedence, sizeof(acl_advance_rule_ip_precedence_entry_t));
		PRINT_LOG(PRINT_VAL, "rule_adv_match_ip_precedence=0x%x", pAclRuleIpPrecedence->rule_adv_match_ip_precedence);		
		rv = bsp_switch_acl_rule_set_pointer_ip_precedence_via_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error, set ip precedence failed.(%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
			
	}else if(rule_match_index == ACL_RULE_INDEX_ADV_IP_PRECEDENCE){

		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		pAclRuleIpPrecedence = (acl_advance_rule_ip_precedence_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleIpPrecedence){
			pAclRuleIpPrecedence->rule_adv_match_ip_precedence = usIpPrecedence;
			//memcpy(msg_snd.msg, (char *)pAclRuleIpPrecedence, sizeof(acl_advance_rule_ip_precedence_entry_t));
			rv = bsp_switch_acl_rule_set_pointer_ip_precedence_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, set ip precedence failed(%d).%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}else{
			vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
		}
	
	
	
	}else if(rule_match_index != ACL_RULE_INDEX_ADV_IP_PRECEDENCE){	
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		pAclRuleIpPrecedence = (acl_advance_rule_ip_precedence_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleIpPrecedence){
			vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else{
		vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);	   
		return CMD_SUCCESS;
	}
	
	return CMD_SUCCESS;	

}

DEFUN(acl_rule_match_adv_dscp,
	acl_rule_match_adv_dscp_cmd,
	"rule <1-16> match dscp <0-63>",
	ACL_RULE_STR
	ACL_RULE_ID_START_STR
	ACL_RULE_MATCH_STR
	"Match the DSCP\n"
	"DSCP value\n")
{
	int i=0, rv=0;
	short int usRuleID=0, usDscpValue=0, acl_id=0, usAcl_id=0;
	struct acl_advance_rule_dscp_entry *pAclRuleDscp = NULL;
	short int rule_match_index=0;
	unsigned char install_flag=0;
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	usAcl_id = vty->env.acl_id;
	
	PARSE_ACL_COMMAND_PARAMETER(argv[0])
	usRuleID =	acl_id;
	if(usRuleID > MAX_RULE_NUM_ID ||usRuleID < MIN_RULE_NUM_ID){
		vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
		
		return CMD_SUCCESS;
	}
	PARSE_ACL_COMMAND_PARAMETER(argv[1])
	usDscpValue =  acl_id;
	if(usDscpValue > MAX_RULE_DSCP_VALUE){
		vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
		
		return CMD_SUCCESS;
	}

	msg_snd.acl_index = usAcl_id;
	/*SWITCH_ACL_GET_ID*/
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	/*SWITCH_ACL_INSTALLED_VALID*/	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
	    vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
	    return CMD_SUCCESS;
	}
	
	/*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/		
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index	= usAcl_id;
	msg_snd.rule_index	= usRuleID;
	rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
	rule_match_index = msg_snd.rsv;
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);

	if(ACL_RULE_INDEX_ORIG == rule_match_index){
		vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);	
		return CMD_SUCCESS;
	}
	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
	PRINT_LOG(PRINT_VAL, "rule_match_index=0x%x usDscpValue=%d", rule_match_index, usDscpValue);
#if 0	
	pAclRuleDscp = malloc(sizeof(acl_advance_rule_dscp_entry_t));
	if(NULL == pAclRuleDscp) {
		vty_out(vty, "  Error, malloc failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif

	if(ACL_RULE_INDEX_READY == rule_match_index){
		#if 1		
        pAclRuleDscp = (acl_advance_rule_dscp_entry_t *)msg_snd.msg;
		pAclRuleDscp->rule_adv_match_dscp = usDscpValue;
		//memcpy(msg_snd.msg, (char *)pAclRuleDscp, sizeof(acl_advance_rule_src_ip_entry_t));
		PRINT_LOG(PRINT_VAL, "rule_adv_match_dscp=0x%x", pAclRuleDscp->rule_adv_match_dscp);		
		rv = bsp_switch_acl_rule_set_pointer_dscp_via_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error, set dscp failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		#else
		rv = bsp_switch_acl_rule_malloc_pointer_dscp_via_index(&msg_snd);
		if(rv){
			vty_out(vty, " Error, maclloc failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
			
		pAclRuleDscp = (struct acl_advance_rule_dscp_entry *)msg_snd.acl_ptr;
		if(NULL == pAclRuleDscp) {
			vty_out(vty, " Error, Assigned Rule ID failed.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}

		pAclRuleDscp->rule_adv_match_dscp = usDscpValue;
		
		PRINT_LOG(PRINT_VAL, "rule_adv_match_dscp=0x%x", pAclRuleDscp->rule_adv_match_dscp);		

		#endif
	}else if(ACL_RULE_INDEX_ADV_DSCP == rule_match_index){
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		pAclRuleDscp = (acl_advance_rule_dscp_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleDscp){
			pAclRuleDscp->rule_adv_match_dscp = usDscpValue;
			//memcpy(msg_snd.msg, (char *)pAclRuleDscp, sizeof(acl_advance_rule_src_ip_entry_t));
			PRINT_LOG(PRINT_VAL, "rule_adv_match_dscp=0x%x", pAclRuleDscp->rule_adv_match_dscp);		
			rv = bsp_switch_acl_rule_set_pointer_dscp_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, set dscp failed(%d).%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}else{
			vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
		}

	}else if(ACL_RULE_INDEX_ADV_DSCP != rule_match_index){
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		pAclRuleDscp = (acl_advance_rule_dscp_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleDscp){
			vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else{
		vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);
		
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;
}

DEFUN(acl_rule_match_adv_src_ip,
	acl_rule_match_adv_src_ip_cmd,
	"rule <1-16> match src-ip A.B.C.D A.B.C.D",
	ACL_RULE_STR
	ACL_RULE_ID_START_STR
	ACL_RULE_MATCH_STR
	"Source IP address\n"
	"Match the source IP address\n"
	"Wild Card IP address\n")
{
	int i=0, rv=0;
	short int usRuleID=0, acl_id=0, usAcl_id=0, rule_match_index=0;
	unsigned long	src_ip_address=0, wild_card_ip_address=0;
	struct acl_advance_rule_src_ip_entry *pAclRuleSrcIP;
	unsigned char install_flag=0;
    char wildCardMaskStr[16]={0};
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	usAcl_id = vty->env.acl_id;
	PARSE_ACL_COMMAND_PARAMETER(argv[0]);
	
	if(acl_id <= 0 || acl_id > MAX_RULE_NUM_ID){
		vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	usRuleID = acl_id;

	TS_PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(argv[1],src_ip_address,src_ip_address);
	if((src_ip_address == IP_ADDRESS_ILLEGAL )||
		(src_ip_address == IP_ADDRESS_LOCAL)){
		vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	convertSubnetToWildcardString(argv[2], wildCardMaskStr);
    TS_PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(wildCardMaskStr, wild_card_ip_address, wild_card_ip_address);
	PRINT_LOG(PRINT_VAL, "argv[1]=%s argv[2]=%s", argv[1], argv[2]);
	PRINT_LOG(PRINT_VAL, "src_ip_address=%X wild_card_ip_address=%X", src_ip_address, wild_card_ip_address);
	
	msg_snd.acl_index = usAcl_id;
	/*SWITCH_ACL_GET_ID*/
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	/*SWITCH_ACL_INSTALLED_VALID*/	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
		vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	/*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/
	
	msg_snd.rule_index = usRuleID;
	rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
	rule_match_index = msg_snd.rsv;
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);
	
	if(ACL_RULE_INDEX_ORIG == rule_match_index){
		vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);	
		return CMD_SUCCESS;
	}
	
	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);
#if 0
	pAclRuleSrcIP = malloc(sizeof(acl_advance_rule_src_ip_entry_t));
	if(NULL == pAclRuleSrcIP) {
		vty_out(vty, "  Error, malloc failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif    
	if(rule_match_index == ACL_RULE_INDEX_READY){
        pAclRuleSrcIP = (acl_advance_rule_src_ip_entry_t *)msg_snd.msg;
		pAclRuleSrcIP->rule_adv_match_src_ip = src_ip_address;
		pAclRuleSrcIP->rule_adv_match_src_wild_ip = wild_card_ip_address;
		//memcpy(msg_snd.msg, (char *)pAclRuleSrcIP, sizeof(acl_advance_rule_src_ip_entry_t));
		PRINT_LOG(PRINT_VAL, "rule_adv_match_src_ip=0x%x", pAclRuleSrcIP->rule_adv_match_src_ip);		
		rv = bsp_switch_acl_rule_set_pointer_adv_srcip_via_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error, set src ip failed.(%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		
		PRINT_LOG(PRINT_VAL, "acl %d rule %d srcip = %X  mask = %X ",usAcl_id, usRuleID, 
			pAclRuleSrcIP->rule_adv_match_src_ip
			, pAclRuleSrcIP->rule_adv_match_src_wild_ip );	

		return CMD_SUCCESS;
	
	}else if(rule_match_index == ACL_RULE_INDEX_ADV_SRC_IP){
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	
		pAclRuleSrcIP = (acl_advance_rule_src_ip_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleSrcIP){
			pAclRuleSrcIP->rule_adv_match_src_ip = src_ip_address;
			pAclRuleSrcIP->rule_adv_match_src_wild_ip = wild_card_ip_address;
			//memcpy(msg_snd.msg, (char *)pAclRuleSrcIP, sizeof(acl_advance_rule_src_ip_entry_t));
			rv = bsp_switch_acl_rule_set_pointer_adv_srcip_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, set src ip failed(%d).%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}else{
			vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
		}
		return CMD_SUCCESS;
	}else if(rule_match_index != ACL_RULE_INDEX_ADV_SRC_IP){
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		pAclRuleSrcIP = (acl_advance_rule_src_ip_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleSrcIP){
			vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else{
		vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);	   
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;


}

DEFUN(acl_rule_match_adv_dst_ip,
	acl_rule_match_adv_dst_ip_cmd,
	"rule <1-16> match dst-ip A.B.C.D A.B.C.D",
	ACL_RULE_STR
	ACL_RULE_ID_START_STR
	ACL_RULE_MATCH_STR
	"Destination IP address\n"
	"Match the destination IP address\n"
	"Wild Card IP address\n")
{
	int i=0, rv=0;
	short int usRuleID=0, acl_id=0, usAcl_id=0;
	unsigned long	dst_ip_address=0, wild_card_ip_address=0;
	struct acl_advance_rule_dst_ip_entry *pAclRuleDstIP;
	short int rule_match_index=0;
	unsigned char install_flag=0;
    char wildCardMaskStr[16]={0};
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	usAcl_id = vty->env.acl_id;
	PARSE_ACL_COMMAND_PARAMETER(argv[0])
	usRuleID =	acl_id;
	if(usRuleID > MAX_RULE_NUM_ID ||usRuleID < MIN_RULE_NUM_ID){
		vty_out(vty, "  There parameter is illegal.%s", VTY_NEWLINE);		
		return CMD_SUCCESS;
	}
	
	TS_PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(argv[1], dst_ip_address, dst_ip_address);

	if((IP_ADDRESS_ILLEGAL == dst_ip_address)
		||(IP_ADDRESS_LOCAL == dst_ip_address)){
		vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
		
		return CMD_SUCCESS;
	}

    convertSubnetToWildcardString(argv[2], wildCardMaskStr);
    TS_PARSE_IP_STRING_2_ULONG_COMMAND_PARAMETER(wildCardMaskStr, wild_card_ip_address, wild_card_ip_address);
	msg_snd.acl_index = usAcl_id;
	/*SWITCH_ACL_GET_ID*/
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	/*SWITCH_ACL_INSTALLED_VALID*/	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
		vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	/*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/
	
	msg_snd.rule_index = usRuleID;
	rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
	rule_match_index = msg_snd.rsv;
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);
	
	if(ACL_RULE_INDEX_ORIG == rule_match_index){
		vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);	
		return CMD_SUCCESS;
	}
	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);
  
#if 0
	pAclRuleDstIP = malloc(sizeof(acl_advance_rule_src_ip_entry_t));
	if(NULL == pAclRuleDstIP) {
		vty_out(vty, "  Error, malloc failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif


	if(ACL_RULE_INDEX_READY == rule_match_index){
        pAclRuleDstIP = (acl_advance_rule_dst_ip_entry_t *)msg_snd.msg;
		pAclRuleDstIP->rule_adv_match_dst_ip = dst_ip_address;
		pAclRuleDstIP->rule_adv_match_dst_wild_ip = wild_card_ip_address;
		//memcpy(msg_snd.msg, (char *)pAclRuleDstIP, sizeof(acl_advance_rule_dst_ip_entry_t));
		PRINT_LOG(PRINT_VAL, "rule_adv_match_dst_ip=0x%x", pAclRuleDstIP->rule_adv_match_dst_ip);		
		rv = bsp_switch_acl_rule_set_pointer_adv_dstip_via_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error, set src ip failed.(%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
				
	}else if(ACL_RULE_INDEX_ADV_DST_IP == rule_match_index){
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		pAclRuleDstIP = (acl_advance_rule_dst_ip_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleDstIP){
			pAclRuleDstIP->rule_adv_match_dst_ip = dst_ip_address;
			pAclRuleDstIP->rule_adv_match_dst_wild_ip = wild_card_ip_address;
			//memcpy(msg_snd.msg, (char *)pAclRuleDstIP, sizeof(acl_advance_rule_dst_ip_entry_t));
			rv = bsp_switch_acl_rule_set_pointer_adv_dstip_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, set dst ip failed(%d).%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}else{
			vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
		}
	
	}else if(ACL_RULE_INDEX_ADV_DST_IP != rule_match_index){
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		pAclRuleDstIP = (acl_advance_rule_dst_ip_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleDstIP){
			vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
	}else{
		vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);
		
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;
}


DEFUN(acl_rule_match_adv_src_ip6,
	acl_rule_match_adv_src_ip6_cmd,
    "rule <1-16> match src-ip6 X:X::X:X <8-128>",
    "Create rule(s) for current ACL\n"
    "Rule ID start\n"
    "Set rule's match condition\n"
    "IPV6 Source IP address\n"
    "Match the source IP6 address\n"
    "prefix-len of IP6 address\n")
{
    int i=0, rv=0;
    short int usRuleID=0, acl_id=0, usAcl_id=0;
    struct in6_addr src_ip6_address;
    int ip6_prefix_len=0;
    struct acl_adv_rule_src_ip6_entry *pAclRuleSrcIP6;
    short int rule_match_index=0;
    unsigned char install_flag=0;
    sw_acl_config_msg msg_snd;
    memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));  
    usAcl_id = vty->env.acl_id;
    
    PARSE_ACL_COMMAND_PARAMETER(argv[0]);
    usRuleID =  acl_id;
    if(usRuleID > MAX_RULE_NUM_ID ||usRuleID < MIN_RULE_NUM_ID){
        vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
        
        return CMD_SUCCESS;
    }   


    if(1 != inet_pton(AF_INET6,argv[1],&src_ip6_address))//1:successfully
    {
        vty_out(vty, "  Error: The source ip6 is invalid.%s", VTY_NEWLINE);
        return CMD_SUCCESS;     
    }

    unsigned char ip6_string[INET6_ADDRSTRLEN]={0};
    

    ip6_prefix_len = atoi
(argv[2]);
    if(0 != ip6_prefix_len%8)
    {
        ip6_prefix_len = 8*((ip6_prefix_len/8)+1);
        vty_out(vty, "  Warning, the prefix len should be times of 8, it is set to %d. %s", ip6_prefix_len, VTY_NEWLINE);        
    }
    
    msg_snd.acl_index = usAcl_id;   
    /*SWITCH_ACL_GET_ID*/
    rv = bsp_switch_acl_get_id_by_index(&msg_snd);
    acl_id = msg_snd.rsv;
    if(usAcl_id != acl_id){
        vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
    /*SWITCH_ACL_INSTALLED_VALID*/  
    rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
    install_flag = msg_snd.rsv;
    if (install_flag == ALREADY_INSTALLED_ACL){
        vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    /*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/ 
    msg_snd.rule_index = usRuleID;
    rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
    rule_match_index = msg_snd.rsv;
    PRINT_LOG(PRINT_VAL, "rule_match_index=0x%x", rule_match_index);
    
    if(ACL_RULE_INDEX_ORIG == rule_match_index){
        vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);   
        return CMD_SUCCESS;
    }
        
    memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
    msg_snd.acl_index = usAcl_id;
    msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
    PRINT_LOG(PRINT_VAL, "rule_match_index=0x%x", rule_match_index);

#if 0
    pAclRuleSrcIP6 = malloc(sizeof(acl_adv_rule_src_ip6_entry_t));
    if(NULL == pAclRuleSrcIP6) {
        vty_out(vty, " Error, malloc failed.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
#endif

    if(rule_match_index == ACL_RULE_INDEX_READY){
        pAclRuleSrcIP6 = (acl_adv_rule_src_ip6_entry_t *)msg_snd.msg;
        memcpy(&pAclRuleSrcIP6->ip6_address, &src_ip6_address, sizeof(src_ip6_address));
        pAclRuleSrcIP6->prefix_len = ip6_prefix_len;
        //memcpy(msg_snd.msg, (char *)pAclRuleSrcIP6, sizeof(acl_adv_rule_src_ip6_entry_t));
        PRINT_LOG(PRINT_VAL, "rule_adv_match_src_ip=%s", 
            inet_ntop(AF_INET6,&pAclRuleSrcIP6->ip6_address, ip6_string, INET6_ADDRSTRLEN));     
        rv = bsp_switch_acl_rule_set_pointer_adv_src_ip6_via_index(&msg_snd);
        if(rv){
            vty_out(vty, "  Error, set adv src ipaddr failed.(%d) %s", rv, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
            
    }else if(rule_match_index == ACL_RULE_INDEX_ADV_SRC_IP6){

        rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
        if(rv){
            vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        
        pAclRuleSrcIP6 = (acl_adv_rule_src_ip6_entry_t *)msg_snd.msg;
        if(NULL != pAclRuleSrcIP6){
            
            //PRINT_LOG(PRINT_VAL, "rule_base_match_src_ip=0x%x", pAclRuleSrcIP6->rule_base_match_src_ip);
            memcpy(&pAclRuleSrcIP6->ip6_address, &src_ip6_address, sizeof(src_ip6_address));
            pAclRuleSrcIP6->prefix_len = ip6_prefix_len;
            //memcpy(msg_snd.msg, (char *)pAclRuleSrcIP6, sizeof(acl_adv_rule_src_ip6_entry_t));
            rv = bsp_switch_acl_rule_set_pointer_adv_src_ip6_via_index(&msg_snd);
            if(rv){
                vty_out(vty, "  Error, set adv src ip6 addr failed(%d).%s", rv, VTY_NEWLINE);
                return CMD_SUCCESS;
            }
        }else{
            vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
        }
    
    
    
    }else if(rule_match_index != ACL_RULE_INDEX_ADV_SRC_IP6){    
        rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
        pAclRuleSrcIP6 = (acl_adv_rule_src_ip6_entry_t *)msg_snd.msg;
        if(NULL != pAclRuleSrcIP6){
            vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }else{
        vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);      
        return CMD_SUCCESS;
    }
    

    return CMD_SUCCESS;
}

DEFUN(acl_rule_match_adv_dst_ip6,
	acl_rule_match_adv_dst_ip6_cmd,
    "rule <1-16> match dst-ip6 X:X::X:X <8-128>",
    "Create rule(s) for current ACL\n"
    "Rule ID start\n"
    "Set rule's match condition\n"
    "IPV6 destination IP address\n"
    "Match the destination IP6 address\n"
    "prefix-len of IP6 address\n")
{
    int i=0, rv=0;
    short int usRuleID=0, acl_id=0, usAcl_id=0;
    struct in6_addr dst_ip6_address;
    int ip6_prefix_len=0;
    struct acl_adv_rule_dst_ip6_entry *pAclRuleDstIP6;
    short int rule_match_index=0;
    unsigned char install_flag=0;
    sw_acl_config_msg msg_snd;
    memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));  
    usAcl_id = vty->env.acl_id;
    
    PARSE_ACL_COMMAND_PARAMETER(argv[0]);
    usRuleID =  acl_id;
    if(usRuleID > MAX_RULE_NUM_ID ||usRuleID < MIN_RULE_NUM_ID){
        vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
        
        return CMD_SUCCESS;
    }   


    if(1 != inet_pton(AF_INET6,argv[1],&dst_ip6_address))//1:successfully
    {
        vty_out(vty, "  Error: The destination ip6 is invalid.%s", VTY_NEWLINE);
        return CMD_SUCCESS;     
    }

    unsigned char ip6_string[INET6_ADDRSTRLEN]={0};
    

    ip6_prefix_len = atoi
(argv[2]);
    if(0 != ip6_prefix_len%8)
    {
        ip6_prefix_len = 8*((ip6_prefix_len/8)+1);
        vty_out(vty, "  Warning, the prefix len should be times of 8, it is set to %d. %s", ip6_prefix_len, VTY_NEWLINE);        
    }
    
    msg_snd.acl_index = usAcl_id;   
    /*SWITCH_ACL_GET_ID*/
    rv = bsp_switch_acl_get_id_by_index(&msg_snd);
    acl_id = msg_snd.rsv;
    if(usAcl_id != acl_id){
        vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
    /*SWITCH_ACL_INSTALLED_VALID*/  
    rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
    install_flag = msg_snd.rsv;
    if (install_flag == ALREADY_INSTALLED_ACL){
        vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    /*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/ 
    msg_snd.rule_index = usRuleID;
    rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
    rule_match_index = msg_snd.rsv;
    PRINT_LOG(PRINT_VAL, "rule_match_index=0x%x", rule_match_index);
    
    if(ACL_RULE_INDEX_ORIG == rule_match_index){
        vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);   
        return CMD_SUCCESS;
    }
        
    memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
    msg_snd.acl_index = usAcl_id;
    msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
    PRINT_LOG(PRINT_VAL, "rule_match_index=0x%x", rule_match_index);

#if 0
    pAclRuleDstIP6 = malloc(sizeof(acl_adv_rule_dst_ip6_entry_t));
    if(NULL == pAclRuleDstIP6) {
        vty_out(vty, " Error, malloc failed.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
#endif

    if(rule_match_index == ACL_RULE_INDEX_READY){
        pAclRuleDstIP6 = (acl_adv_rule_dst_ip6_entry_t *)msg_snd.msg;
        memcpy(&pAclRuleDstIP6->ip6_address, &dst_ip6_address, sizeof(dst_ip6_address));
        pAclRuleDstIP6->prefix_len = ip6_prefix_len;
        //memcpy(msg_snd.msg, (char *)pAclRuleDstIP6, sizeof(acl_adv_rule_dst_ip6_entry_t));
        PRINT_LOG(PRINT_VAL, "rule_adv_match_dst_ip=%s", 
            inet_ntop(AF_INET6,&pAclRuleDstIP6->ip6_address, ip6_string, INET6_ADDRSTRLEN));     
        rv = bsp_switch_acl_rule_set_pointer_adv_dst_ip6_via_index(&msg_snd);
        if(rv){
            vty_out(vty, "  Error, set adv dst ipaddr failed.(%d) %s", rv, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
            
    }else if(rule_match_index == ACL_RULE_INDEX_ADV_DST_IP6){

        rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
        if(rv){
            vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        
        pAclRuleDstIP6 = (acl_adv_rule_dst_ip6_entry_t *)msg_snd.msg;
        if(NULL != pAclRuleDstIP6){
            
            //PRINT_LOG(PRINT_VAL, "rule_base_match_src_ip=0x%x", pAclRuleSrcIP6->rule_base_match_src_ip);
            memcpy(&pAclRuleDstIP6->ip6_address, &dst_ip6_address, sizeof(dst_ip6_address));
            pAclRuleDstIP6->prefix_len = ip6_prefix_len;
            //memcpy(msg_snd.msg, (char *)pAclRuleDstIP6, sizeof(acl_adv_rule_dst_ip6_entry_t));
            rv = bsp_switch_acl_rule_set_pointer_adv_dst_ip6_via_index(&msg_snd);
            if(rv){
                vty_out(vty, "  Error, set adv dst ip6 addr failed(%d).%s", rv, VTY_NEWLINE);
                return CMD_SUCCESS;
            }
        }else{
            vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
        }
    
    
    
    }else if(rule_match_index != ACL_RULE_INDEX_ADV_DST_IP6){    
        rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
        pAclRuleDstIP6 = (acl_adv_rule_dst_ip6_entry_t *)msg_snd.msg;
        if(NULL != pAclRuleDstIP6){
            vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }else{
        vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);      
        return CMD_SUCCESS;
    }
    

    return CMD_SUCCESS;

}    

DEFUN(acl_rule_match_user_defined,
    acl_rule_match_user_defined_cmd,
    "rule <1-16> match offset <0-80> rulestring WORD",
    "Create rule(s) for current ACL\n"
    "Rule ID start\n"
    "Set rule's match condition\n"
    "offset\n"
    "data offset\n"
    "rulestring\n"
    "rulestring, in hex format, must be even (e.g 010233ab for 0x01 0x02 0x33 0xab)\n")
{
    int i=0, rv=0;
    short int usRuleID=0, acl_id=0, usAcl_id=0;
    short int rule_match_index=0;
    unsigned char install_flag=0;
    sw_acl_config_msg msg_snd;
    memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));  
    usAcl_id = vty->env.acl_id;
    acl_user_rule_entry_t *AclUserRule;
    unsigned int offset=0;
    unsigned int datalen=0;
    unsigned char ruledata[32]={0};
    unsigned char ruledatastring[64]={0};
    uint8 data_temp;
    uint8 datastrlen;

    
    PARSE_ACL_COMMAND_PARAMETER(argv[0]);
    usRuleID =  acl_id;
    if(usRuleID > MAX_RULE_NUM_ID ||usRuleID < MIN_RULE_NUM_ID){
        vty_out(vty, "  Error, There parameter is illegal.%s", VTY_NEWLINE);
        
        return CMD_SUCCESS;
    } 
    
    offset = atoi(argv[1]);
    
    datastrlen = strlen(argv[2]);
    
    strcpy(ruledatastring, argv[2]);
    
    if(datastrlen%2)
    {
        vty_out(vty, "  Error, the length of the rulestring should be even.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }

    if(datastrlen > 64)
    {
        vty_out(vty, "  Error, the length of the rulestring should less than 64(32 Bytes).%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    PRINT_LOG(PRINT_VAL, "datastrlen = %d ", datastrlen);

    for(i = 0; i < datastrlen; i ++)
    {
        PRINT_LOG(PRINT_VAL, "data char[%d] = %d", i, ruledatastring[i]);
        
        if( ruledatastring[i] >= '0' && ruledatastring[i] <= '9'
)
        {
            data_temp = ruledatastring[i] - '0';
        }
        else if( ruledatastring[i] >= 'a' && ruledatastring[i] <= 'f')
        {
            data_temp = ruledatastring[i] - 'a' + 10;
        } 
        else if(ruledatastring[i] >= 'A' && ruledatastring[i] <= 'F'
)
        {
            data_temp = ruledatastring[i] - 'A' + 10;
        }               
        else
        {
            vty_out(vty, "  Error, the char should at [0-9|a-f|A-F].%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }

        if(0 == i%2)
            ruledata[i/2] = data_temp << 4;
        else
            ruledata[i/2] = ruledata[i/2] | data_temp;

        datalen = i/2 + 1;

        PRINT_LOG(PRINT_VAL, "0x%02x ", ruledata[i/2]);
        
    }

    PRINT_LOG(PRINT_VAL, "datalen = %d", datalen);
    
    msg_snd.acl_index = usAcl_id;   
    /*SWITCH_ACL_GET_ID*/
    rv = bsp_switch_acl_get_id_by_index(&msg_snd);
    acl_id = msg_snd.rsv;
    if(usAcl_id != acl_id){
        vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
    /*SWITCH_ACL_INSTALLED_VALID*/  
    rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
    install_flag = msg_snd.rsv;
    if (install_flag == ALREADY_INSTALLED_ACL){
        vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
    
    /*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/ 
    msg_snd.rule_index = usRuleID;
    rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
    rule_match_index = msg_snd.rsv;
    PRINT_LOG(PRINT_VAL, "rule_match_index=0x%x", rule_match_index);
    
    if(ACL_RULE_INDEX_ORIG == rule_match_index){
        vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);   
        return CMD_SUCCESS;
    }
        
    memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
    msg_snd.acl_index = usAcl_id;
    msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
    PRINT_LOG(PRINT_VAL, "rule_match_index=0x%x", rule_match_index);

#if 0
    pAclRuleDstIP6 = malloc(sizeof(acl_adv_rule_dst_ip6_entry_t));
    if(NULL == pAclRuleDstIP6) {
        vty_out(vty, " Error, malloc failed.%s", VTY_NEWLINE);
        return CMD_SUCCESS;
    }
#endif

    if(rule_match_index == ACL_RULE_INDEX_READY){
        AclUserRule = (acl_user_rule_entry_t *)msg_snd.msg;
        memcpy(&AclUserRule->ruledata, ruledata, datalen);
        AclUserRule->offset = offset;
        AclUserRule->datalen = datalen;
        //memcpy(msg_snd.msg, (char *)pAclRuleDstIP6, sizeof(acl_adv_rule_dst_ip6_entry_t));
        rv = bsp_switch_acl_rule_set_pointer_user_defined_data_index(&msg_snd);
        if(rv){
            vty_out(vty, "  Error, set user defined data failed.(%d) %s", rv, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
            
    }else if(rule_match_index == ACL_RULE_INDEX_USER_DEFINED){

        rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
        if(rv){
            vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
            return CMD_SUCCESS;
        }
        
        AclUserRule = (acl_user_rule_entry_t *)msg_snd.msg;
        if(NULL != AclUserRule){
            
            //PRINT_LOG(PRINT_VAL, "rule_base_match_src_ip=0x%x", pAclRuleSrcIP6->rule_base_match_src_ip);
            memcpy(&AclUserRule->ruledata, ruledata, datalen);
            AclUserRule->offset = offset;
            AclUserRule->datalen = datalen;
            //memcpy(msg_snd.msg, (char *)pAclRuleDstIP6, sizeof(acl_adv_rule_dst_ip6_entry_t));
            rv = bsp_switch_acl_rule_set_pointer_user_defined_data_index(&msg_snd);
            if(rv){
                vty_out(vty, "  Error, set user defined data failed(%d).%s", rv, VTY_NEWLINE);
                return CMD_SUCCESS;
            }
        }else{
            vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
        }
    
    
    
    }else if(rule_match_index != ACL_RULE_INDEX_USER_DEFINED){    
        rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
        AclUserRule = (acl_user_rule_entry_t *)msg_snd.msg;
        if(NULL != AclUserRule){
            vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
            return CMD_SUCCESS;
        }
    }else{
        vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);      
        return CMD_SUCCESS;
    }
    

    return CMD_SUCCESS;

}    

    

DEFUN(acl_rule_match_outer_vlan_id,
	acl_rule_match_outer_vlan_id_cmd,
	"rule <1-16> match outer-vlan-id <1-4094>",
	ACL_RULE_STR
	ACL_RULE_ID_START_STR
	ACL_RULE_MATCH_STR
	"outer vlan id\n"
	"value\n")
{
	int i=0;
	int rv=0;
	short int usRuleID=0, acl_id=0, usAcl_id=0;
	unsigned long ulong_id=0, vlanID=0;
	
	struct acl_link_vlan_attribute *pAclRuleVlanAtt;
	short int rule_match_index=0;
	unsigned char install_flag=0;
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	usAcl_id = vty->env.acl_id;
	PARSE_ACL_COMMAND_PARAMETER(argv[0])
	usRuleID = acl_id;
	
	if (usRuleID > MAX_RULE_NUM_ID || usRuleID < MIN_RULE_NUM_ID)
	{
		vty_out(vty, "  There parameter is illegal.%s", VTY_NEWLINE);
		
		return CMD_SUCCESS;
	}

	TS_PARSE_LONG_COMMAND_PARAMETER(argv[1])
	vlanID =  ulong_id;
	
	msg_snd.acl_index = usAcl_id;	
	/*SWITCH_ACL_GET_ID*/
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	/*SWITCH_ACL_INSTALLED_VALID*/	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
		vty_out(vty, "Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	/*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/
	
	msg_snd.rule_index = usRuleID;
	rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
	rule_match_index = msg_snd.rsv;
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);
	
	if(ACL_RULE_INDEX_ORIG == rule_match_index){
		vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);	
		return CMD_SUCCESS;
	}
		
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);

#if 0
	pAclRuleVlanAtt = malloc(sizeof(acl_link_vlan_attribute_t));
	if(NULL == pAclRuleVlanAtt) {
		vty_out(vty, "  Error, malloc failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif

	if(rule_match_index == ACL_RULE_INDEX_READY){
        pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)msg_snd.msg;
		pAclRuleVlanAtt->vlanID = vlanID;
		//memcpy(msg_snd.msg, (char *)pAclRuleVlanAtt, sizeof(acl_link_vlan_attribute_t));
		PRINT_LOG(PRINT_VAL, "vlanID=0x%x", pAclRuleVlanAtt->vlanID);		
		rv = bsp_switch_acl_rule_set_pointer_link_out_vlan_via_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error, set link out vlan failed.(%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
			
	}else if(rule_match_index == ACL_RULE_INDEX_LNK_OUT_VLAN_ID){

		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)msg_snd.msg;
		if(NULL != pAclRuleVlanAtt){
			pAclRuleVlanAtt->vlanID = vlanID;
			//memcpy(msg_snd.msg, (char *)pAclRuleVlanAtt, sizeof(acl_link_vlan_attribute_t));
			rv = bsp_switch_acl_rule_set_pointer_link_out_vlan_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, set link out vlan failed(%d).%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}else{
			vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
		}
	
	
	
	}else if(rule_match_index != ACL_RULE_INDEX_LNK_OUT_VLAN_ID){	
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)msg_snd.msg;
		if(NULL != pAclRuleVlanAtt){
			vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else{
		vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);	   
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;
	
}

DEFUN(acl_rule_match_outer_vlan_pri,
	acl_rule_match_outer_vlan_pri_cmd,
	"rule <1-16> match outer-vlan-pri <0-7>",
	ACL_RULE_STR
	ACL_RULE_ID_START_STR
	ACL_RULE_MATCH_STR
	"outer vlan priority\n"
	"priority of value\n")
{
	int i=0;
	int rv=0;
	short int usRuleID=0, acl_id=0, usAcl_id=0;
	unsigned char Priority=0;
	
	struct acl_link_vlan_attribute *pAclRuleVlanAtt;
	short int rule_match_index=0;
	unsigned char install_flag=0;
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	usAcl_id = vty->env.acl_id;
	PARSE_ACL_COMMAND_PARAMETER(argv[0])
	usRuleID = acl_id;
	
	if (usRuleID > MAX_RULE_NUM_ID || usRuleID < MIN_RULE_NUM_ID){
		vty_out(vty, "  There parameter is illegal.%s", VTY_NEWLINE);
		
		return CMD_SUCCESS;
	}

	PARSE_CHAR_HEX_COMMAND_PARAMETER(argv[1], &Priority, parse_priority)

	msg_snd.acl_index = usAcl_id;	
	/*SWITCH_ACL_GET_ID*/
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	/*SWITCH_ACL_INSTALLED_VALID*/	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
		vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	/*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/	
	msg_snd.rule_index = usRuleID;
	rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
	rule_match_index = msg_snd.rsv;
	
	if(ACL_RULE_INDEX_ORIG == rule_match_index){
		vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);	
		return CMD_SUCCESS;
	}
		
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
#if 0
	pAclRuleVlanAtt = malloc(sizeof(acl_link_vlan_attribute_t));
	if(NULL == pAclRuleVlanAtt) {
		vty_out(vty, "  Error, malloc failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif

	if(rule_match_index == ACL_RULE_INDEX_READY){
        pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)msg_snd.msg;
		pAclRuleVlanAtt->vlanPri = Priority;
		//memcpy(msg_snd.msg, (char *)pAclRuleVlanAtt, sizeof(acl_link_vlan_attribute_t));
		PRINT_LOG(PRINT_VAL, "vlanPri=0x%x", pAclRuleVlanAtt->vlanPri);		
		rv = bsp_switch_acl_rule_set_pointer_link_out_vlanpri_via_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error, set link out vlan priority failed.(%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
			
	}else if(rule_match_index == ACL_RULE_INDEX_LNK_OUT_VLAN_PRI){

		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)msg_snd.msg;
		if(NULL != pAclRuleVlanAtt){
			pAclRuleVlanAtt->vlanPri = Priority;
			//memcpy(msg_snd.msg, (char *)pAclRuleVlanAtt, sizeof(acl_link_vlan_attribute_t));
			rv = bsp_switch_acl_rule_set_pointer_link_out_vlanpri_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, set link out vlan priority failed(%d).%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}else{
			vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
		}
	
	
	
	}else if(rule_match_index != ACL_RULE_INDEX_LNK_OUT_VLAN_PRI){	
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)msg_snd.msg;
		if(NULL != pAclRuleVlanAtt){
			vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else{
		vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);	   
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;
	
}

DEFUN(acl_rule_match_inner_vlan_id,
	acl_rule_match_inner_vlan_id_cmd,
	"rule <1-16> match inner-vlan-id <1-4094>",
	ACL_RULE_STR
	ACL_RULE_ID_START_STR
	ACL_RULE_MATCH_STR
	"inner vlan id\n"
	"value\n")
{
	int i=0;
	int rv=0;
	short int usRuleID=0, acl_id=0, usAcl_id=0;
	unsigned long ulong_id=0, vlanID=0;
	
	struct acl_link_vlan_attribute *pAclRuleVlanAtt;
	short int rule_match_index=0;
	unsigned char install_flag=0;
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	usAcl_id = vty->env.acl_id;
	
	PARSE_ACL_COMMAND_PARAMETER(argv[0])
	usRuleID = acl_id;
	
	if (usRuleID > MAX_RULE_NUM_ID || usRuleID < MIN_RULE_NUM_ID){
		vty_out(vty, "  There parameter is illegal.%s", VTY_NEWLINE);
		
		return CMD_SUCCESS;
	}

	TS_PARSE_LONG_COMMAND_PARAMETER(argv[1])
	vlanID =  ulong_id;
	
	msg_snd.acl_index = usAcl_id;	
	/*SWITCH_ACL_GET_ID*/
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	/*SWITCH_ACL_INSTALLED_VALID*/	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
		vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	/*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/	
	msg_snd.rule_index = usRuleID;
	rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
	rule_match_index = msg_snd.rsv;
	
	if(ACL_RULE_INDEX_ORIG == rule_match_index){
		vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);	
		return CMD_SUCCESS;
	}
		
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	msg_snd.rule_index = usRuleID;
	msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
	
#if 0
	pAclRuleVlanAtt = malloc(sizeof(acl_link_vlan_attribute_t));
	if(NULL == pAclRuleVlanAtt) {
		vty_out(vty, "  Error, malloc failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif

	if(rule_match_index == ACL_RULE_INDEX_READY){
        pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)msg_snd.msg;
		pAclRuleVlanAtt->vlanID = vlanID;
		//memcpy(msg_snd.msg, (char *)pAclRuleVlanAtt, sizeof(acl_link_vlan_attribute_t));
		PRINT_LOG(PRINT_VAL, "vlanID=0x%x", pAclRuleVlanAtt->vlanID);		
		rv = bsp_switch_acl_rule_set_pointer_link_inner_vlan_via_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error, set link inner vlan failed.(%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
			
	}else if(rule_match_index == ACL_RULE_INDEX_LNK_INN_VLAN_ID){

		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)msg_snd.msg;
		if(NULL != pAclRuleVlanAtt){
			pAclRuleVlanAtt->vlanID = vlanID;
			//memcpy(msg_snd.msg, (char *)pAclRuleVlanAtt, sizeof(acl_link_vlan_attribute_t));
			rv = bsp_switch_acl_rule_set_pointer_link_inner_vlan_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, set link inner vlan failed(%d).%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}else{
			vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
		}
	
	
	
	}else if(rule_match_index != ACL_RULE_INDEX_LNK_INN_VLAN_ID){	
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)msg_snd.msg;
		if(NULL != pAclRuleVlanAtt){
			vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else{
		vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);	   
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;
}

DEFUN(acl_rule_match_inner_vlanpri,
	acl_rule_match_inner_vlan_pri_cmd,
	"rule <1-16> match inner-vlan-pri <0-7>",
	ACL_RULE_STR
	ACL_RULE_ID_START_STR
	ACL_RULE_MATCH_STR
	"inner vlan priority\n"
	"priority of value\n")
{
	int i=0;
	int rv=0;
	short int usRuleID=0, acl_id=0, usAcl_id=0;
	unsigned char Priority=0;
	struct acl_link_vlan_attribute *pAclRuleVlanAtt;
	short int rule_match_index=0;
	unsigned char install_flag=0;
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	usAcl_id = vty->env.acl_id;

	PARSE_ACL_COMMAND_PARAMETER(argv[0])
	usRuleID = acl_id;
	
	if (usRuleID > MAX_RULE_NUM_ID || usRuleID < MIN_RULE_NUM_ID){
		vty_out(vty, "  There parameter is illegal.%s", VTY_NEWLINE);
		
		return CMD_SUCCESS;
	}

	PARSE_CHAR_HEX_COMMAND_PARAMETER(argv[1], &Priority, Priority)

	msg_snd.acl_index = usAcl_id;	
	/*SWITCH_ACL_GET_ID*/
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	/*SWITCH_ACL_INSTALLED_VALID*/	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
		vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	/*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/	
	msg_snd.rule_index = usRuleID;
	rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
	rule_match_index = msg_snd.rsv;
	
	if(ACL_RULE_INDEX_ORIG == rule_match_index){
		vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);	
		return CMD_SUCCESS;
	}
		
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);
	
#if 0
	pAclRuleVlanAtt = malloc(sizeof(acl_link_vlan_attribute_t));
	if(NULL == pAclRuleVlanAtt) {
		vty_out(vty, "  Error, malloc failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif

	if(rule_match_index == ACL_RULE_INDEX_READY){
        pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)msg_snd.msg;
		pAclRuleVlanAtt->vlanPri = Priority;
		//memcpy(msg_snd.msg, (char *)pAclRuleVlanAtt, sizeof(acl_link_vlan_attribute_t));
		PRINT_LOG(PRINT_VAL, "vlanPri=0x%x", pAclRuleVlanAtt->vlanPri);		
		rv = bsp_switch_acl_rule_set_pointer_link_inner_vlanpri_via_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error, set link inner vlan priority failed.(%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
			
	}else if(rule_match_index == ACL_RULE_INDEX_LNK_INN_VLAN_PRI){

		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)msg_snd.msg;
		if(NULL != pAclRuleVlanAtt){
			pAclRuleVlanAtt->vlanPri = Priority;
			//memcpy(msg_snd.msg, (char *)pAclRuleVlanAtt, sizeof(acl_link_vlan_attribute_t));
			rv = bsp_switch_acl_rule_set_pointer_link_inner_vlanpri_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, set link inner vlan priority failed(%d).%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}else{
			vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
		}
	
	
	
	}else if(rule_match_index != ACL_RULE_INDEX_LNK_INN_VLAN_PRI){	
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		pAclRuleVlanAtt = (acl_link_vlan_attribute_t *)msg_snd.msg;
		if(NULL != pAclRuleVlanAtt){
			vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else{
		vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);	   
		return CMD_SUCCESS;
	}


	return CMD_SUCCESS;
}
//==================================
DEFUN(acl_rule_match_link_vlan,
	acl_rule_match_src_link_vlan_cmd,
	"rule <1-16> match vlan <1-4094>",
	ACL_RULE_STR
	ACL_RULE_ID_START_STR
	ACL_RULE_MATCH_STR
	"Match the vlan\n"
	"Vlan value\n")
{
	int i=0, rv=0;
	short int usRuleID=0, acl_id=0, usAcl_id=0;
	unsigned long ulong_id=0, usLinkStartVlan=0, usLinkEndVlan=0;
	struct acl_link_rule_vlan_entry *pAclRuleVlan;
	short int rule_match_index=0;
	unsigned char install_flag=0;
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	usAcl_id = vty->env.acl_id;
	
	PARSE_ACL_COMMAND_PARAMETER(argv[0])
	usRuleID =	acl_id;
	if(usRuleID > MAX_RULE_NUM_ID ||usRuleID < MIN_RULE_NUM_ID)
	{
		vty_out(vty, "  There parameter is illegal.%s", VTY_NEWLINE);
		
		return CMD_SUCCESS;
	}
	TS_PARSE_LONG_COMMAND_PARAMETER(argv[1])
	usLinkStartVlan =  ulong_id;
	if((usLinkStartVlan > MAX_RULE_LINK_VLAN_VALUE)
		||(usLinkStartVlan < MIN_RULE_LINK_VLAN_VALUE))
	{
		vty_out(vty, "  There parameter is illegal.%s", VTY_NEWLINE);
		
		return CMD_SUCCESS;
	}
	
	msg_snd.acl_index = usAcl_id;	
	/*SWITCH_ACL_GET_ID*/
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	/*SWITCH_ACL_INSTALLED_VALID*/	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
		vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	/*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/ 
	msg_snd.rule_index = usRuleID;
	rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
	rule_match_index = msg_snd.rsv;
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);
	
	if(ACL_RULE_INDEX_ORIG == rule_match_index){
		vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);	
		return CMD_SUCCESS;
	}
		
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);


#if 0
	pAclRuleVlan = malloc(sizeof(acl_link_rule_vlan_entry_t));
	if(NULL == pAclRuleVlan) {
		vty_out(vty, "  Error, malloc failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif

	if(rule_match_index == ACL_RULE_INDEX_READY){
        pAclRuleVlan = (acl_link_rule_vlan_entry_t *)msg_snd.msg;
		pAclRuleVlan->rule_link_match_vlan_start = usLinkStartVlan;
		//pAclRuleVlan->rule_link_match_vlan_end	 = usLinkEndVlan;
		//memcpy(msg_snd.msg, (char *)pAclRuleVlan, sizeof(acl_link_rule_vlan_entry_t));
		PRINT_LOG(PRINT_VAL, "vlanID=0x%x", pAclRuleVlan->rule_link_match_vlan_start);		
		rv = bsp_switch_acl_rule_set_pointer_link_vlan_via_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error, set link vlan failed.(%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
			
	}else if(rule_match_index == ACL_RULE_INDEX_LNK_VLAN){

		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		pAclRuleVlan = (acl_link_rule_vlan_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleVlan){
			pAclRuleVlan->rule_link_match_vlan_start = usLinkStartVlan;
			//pAclRuleVlan->rule_link_match_vlan_end	 = usLinkEndVlan;
			//memcpy(msg_snd.msg, (char *)pAclRuleVlan, sizeof(acl_link_rule_vlan_entry_t));
			rv = bsp_switch_acl_rule_set_pointer_link_vlan_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, set link vlan failed(%d).%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}else{
			vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
		}
	
	
	
	}else if(rule_match_index != ACL_RULE_INDEX_LNK_VLAN){	
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		pAclRuleVlan = (acl_link_rule_vlan_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleVlan){
			vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else{
		vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);	   
		return CMD_SUCCESS;
	}
	return CMD_SUCCESS;
}

DEFUN(acl_rule_match_link_eth_type,
	acl_rule_match_src_link_eth_type_cmd,
	"rule <1-16> match eth-type WORD",
	ACL_RULE_STR
	ACL_RULE_ID_START_STR
	ACL_RULE_MATCH_STR
	"Match the ethernet frame type\n"
	"Ether type value in hex(eg.IP-0x0800,ARP-0x0806,RARP-0x8035,SNMP-0x814C,IPV6-0x86DD,PPP-0x880B,PPPoE_DISC-0x8863,PPPoE_SESSION-0x8864)\n"
	)
{
	int i=0;
	int rv=0;
	short int usRuleID=0, acl_id=0, usAcl_id=0;
	unsigned long ulong_id=0, ulEthTypeValue=0;
	struct acl_link_rule_eth_type_entry *pAclRuleEthType;
	short int rule_match_index=0;
	unsigned char install_flag=0;
 
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	usAcl_id = vty->env.acl_id;
	
	PARSE_ACL_COMMAND_PARAMETER(argv[0])
	usRuleID =	acl_id;
	if(usRuleID > MAX_RULE_NUM_ID ||usRuleID < MIN_RULE_NUM_ID){
		vty_out(vty, "  There parameter is illegal.%s", VTY_NEWLINE);
		
		return CMD_SUCCESS;
	}
	
	msg_snd.acl_index = usAcl_id;
	sprintf(msg_snd.msg, "%s", (char *)argv[1]);
	rv = ts_switch_acl_check_ethernet_type_valid(argv[1]);
	if (rv != 0){
		vty_out(vty, "  Input ethernet type error.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	TS_PARSE_LONG_COMMAND_PARAMETER(argv[1])
	
	ulEthTypeValue =  ulong_id;

	msg_snd.acl_index = usAcl_id;	
	/*SWITCH_ACL_GET_ID*/
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	/*SWITCH_ACL_INSTALLED_VALID*/	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
		vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	/*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/	
	msg_snd.rule_index = usRuleID;
	rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
	rule_match_index = msg_snd.rsv;
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);
	
	if(ACL_RULE_INDEX_ORIG == rule_match_index){
		vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);	
		return CMD_SUCCESS;
	}
		
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);
	

#if 0
	pAclRuleEthType = malloc(sizeof(acl_link_rule_eth_type_entry_t));
	if(NULL == pAclRuleEthType) {
		vty_out(vty, "  Error, malloc failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif

	if(rule_match_index == ACL_RULE_INDEX_READY){
        pAclRuleEthType = (acl_link_rule_eth_type_entry_t *)msg_snd.msg;
		pAclRuleEthType->rule_link_match_eth_type = ulEthTypeValue;
		//memcpy(msg_snd.msg, (char *)pAclRuleEthType, sizeof(acl_link_rule_eth_type_entry_t));
		PRINT_LOG(PRINT_VAL, "rule_link_match_eth_type=0x%x", pAclRuleEthType->rule_link_match_eth_type);		
		rv = bsp_switch_acl_rule_set_pointer_link_ethtype_via_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error, set link ethernet type failed.(%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
			
	}else if(rule_match_index == ACL_RULE_INDEX_LNK_ETH_TYPE){

		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		pAclRuleEthType = (acl_link_rule_eth_type_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleEthType){
			pAclRuleEthType->rule_link_match_eth_type = ulEthTypeValue;
			//memcpy(msg_snd.msg, (char *)pAclRuleEthType, sizeof(acl_link_rule_eth_type_entry_t));
			rv = bsp_switch_acl_rule_set_pointer_link_ethtype_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, set link ethernet type failed(%d).%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}else{
			vty_out(vty, " Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
		}
	
	
	
	}else if(rule_match_index != ACL_RULE_INDEX_LNK_ETH_TYPE){	
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		pAclRuleEthType = (acl_link_rule_eth_type_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleEthType){
			vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else{
		vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);	   
		return CMD_SUCCESS;
	}


	return CMD_SUCCESS;
}


DEFUN(acl_rule_match_link_src_mac,
	acl_rule_match_src_link_src_mac_cmd,
	"rule <1-16> match src-mac AA:BB:CC:DD:EE:FF AA:BB:CC:DD:EE:FF",
	ACL_RULE_STR
	ACL_RULE_ID_START_STR
	ACL_RULE_MATCH_STR
	"Match the source MAC address\n"
	"MAC address\n"
	"MAC address mask\n")
{
	int i=0;
	int rv=0;
	short int usRuleID=0, acl_id=0, usAcl_id=0;
	char  mac_addr_string[32];
	mac_address_t mac_address;
	mac_address_t maSrcAddr, maSrcAddrMask;
	struct acl_link_rule_src_mac_entry *pAclRuleSrcMac;
	short int rule_match_index=0;
	unsigned char install_flag=0;

	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	usAcl_id = vty->env.acl_id;

	PARSE_ACL_COMMAND_PARAMETER(argv[0]);
	usRuleID =	acl_id;
	if(usRuleID > MAX_RULE_NUM_ID ||usRuleID < MIN_RULE_NUM_ID){
		vty_out(vty, "  There parameter is illegal.%s", VTY_NEWLINE);		
		return CMD_SUCCESS;
	}

	//Parse and validate MAC parameter
	PARSE_STRING_COMMAND_PARAMETER_AND_CHECK_LENGTH(argv[1], &mac_addr_string, mac_address, 17);

	/* save mac address for error printing */
	rv = ts_switch_parse_mac_addr_from_string(mac_addr_string, mac_address);
	if( EXIT_OK != rv){
		vty_out(vty,"  Error, reading MAC address parameter from the MAC address string, aborting%s", VTY_NEWLINE);
		return (CMD_SUCCESS);
	}

	
	rv = ts_switch_check_mac_address_valid(argv[1]);
	if (rv < 0){
		vty_out(vty, "  Error src mac address %s", VTY_NEWLINE);
		return (CMD_SUCCESS);
	}

	for(i=0; i<BYTES_IN_MAC_ADDRESS; i++){
		maSrcAddr[i] = mac_address[i];
	}

	//Parse and validate MAC parameter
	PARSE_STRING_COMMAND_PARAMETER_AND_CHECK_LENGTH(argv[2], &mac_addr_string, mac_address, 17);

	/* save mac address for error printing */
	rv = ts_switch_parse_mac_addr_from_string( mac_addr_string, mac_address );
	if( EXIT_OK != rv){
		vty_out(vty,"  Error, reading MAC address parameter from the MAC address string, aborting%s", VTY_NEWLINE);
		return (CMD_SUCCESS);
	}
	
	rv = ts_switch_check_mac_address_valid(argv[2]);
	if (rv < 0){
		vty_out(vty, "  Error src mac mask address %s", VTY_NEWLINE);
		return (CMD_SUCCESS);
	}

	for(i=0; i<BYTES_IN_MAC_ADDRESS; i++){
		maSrcAddrMask[i] = mac_address[i];
	}
	
	msg_snd.acl_index = usAcl_id;	
	/*SWITCH_ACL_GET_ID*/
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	/*SWITCH_ACL_INSTALLED_VALID*/	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
		vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	/*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/	
	msg_snd.rule_index = usRuleID;
	rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
	rule_match_index = msg_snd.rsv;
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);
	
	if(ACL_RULE_INDEX_ORIG == rule_match_index){
		vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);	
		return CMD_SUCCESS;
	}
		
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);
	
#if 0
	pAclRuleSrcMac = malloc(sizeof(acl_link_rule_src_mac_entry_t));
	if(NULL == pAclRuleSrcMac) {
		vty_out(vty, "  Error, malloc failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif

	if(rule_match_index == ACL_RULE_INDEX_READY){
        pAclRuleSrcMac = (acl_link_rule_src_mac_entry_t *)msg_snd.msg;
		for(i=0; i<BYTES_IN_MAC_ADDRESS; i++){
			pAclRuleSrcMac->rule_link_match_src_mac_addr[i] = maSrcAddr[i];
			pAclRuleSrcMac->rule_link_match_src_mac_mask[i] = maSrcAddrMask[i];
			
		}
		//memcpy(msg_snd.msg, (char *)pAclRuleSrcMac, sizeof(acl_link_rule_src_mac_entry_t));
		PRINT_LOG(PRINT_VAL, "rule_link_match_src_mac_addr=0x%x", pAclRuleSrcMac->rule_link_match_src_mac_addr);

		rv = bsp_switch_acl_rule_set_pointer_link_src_mac_via_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error, set link source MAC failed.(%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
			
	}else if(rule_match_index == ACL_RULE_INDEX_LNK_SRC_MAC){

		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		pAclRuleSrcMac = (acl_link_rule_src_mac_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleSrcMac){
			for(i=0; i<BYTES_IN_MAC_ADDRESS; i++){
				pAclRuleSrcMac->rule_link_match_src_mac_addr[i] = maSrcAddr[i];
				pAclRuleSrcMac->rule_link_match_src_mac_mask[i] = maSrcAddrMask[i];
				
			}
			//memcpy(msg_snd.msg, (char *)pAclRuleSrcMac, sizeof(acl_link_rule_src_mac_entry_t));
			rv = bsp_switch_acl_rule_set_pointer_link_src_mac_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, set link source MAC failed(%d).%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}else{
			vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
		}
	
	
	
	}else if(rule_match_index != ACL_RULE_INDEX_LNK_SRC_MAC){	
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		pAclRuleSrcMac = (acl_link_rule_src_mac_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleSrcMac){
			vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else{
		vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);	   
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;

}


DEFUN(acl_rule_match_link_dst_mac,
	acl_rule_match_src_link_dst_mac_cmd,
	"rule <1-16> match dst-mac AA:BB:CC:DD:EE:FF AA:BB:CC:DD:EE:FF",
	ACL_RULE_STR
	ACL_RULE_ID_START_STR
	ACL_RULE_MATCH_STR
	"Match the destination MAC address\n"
	"MAC address\n"
	"MAC address mask\n")
{
	int i=0;
	int rv=0;
	short int usRuleID=0, acl_id=0, usAcl_id=0;
	char  mac_addr_string[32];
	mac_address_t mac_address;
	mac_address_t maDstAddr, maDstAddrMask;
	struct acl_link_rule_dst_mac_entry *pAclRuleDstMac;
	short int rule_match_index=0;
	unsigned char install_flag=0;
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	usAcl_id = vty->env.acl_id;
	PARSE_ACL_COMMAND_PARAMETER(argv[0])
	usRuleID =	acl_id;
	if(usRuleID > MAX_RULE_NUM_ID ||usRuleID < MIN_RULE_NUM_ID){
		vty_out(vty, "  There parameter is illegal.%s", VTY_NEWLINE);
		
		return CMD_SUCCESS;
	}

	
	PARSE_STRING_COMMAND_PARAMETER_AND_CHECK_LENGTH(argv[1], &mac_addr_string, mac_address, 17);
	//Parse and validate MAC parameter
  //  PARSE_STRING_COMMAND_PARAMETER_AND_CHECK_LENGTH(argv[1], &mac_addr_string, mac_addr_string, 128);

	/* save mac address for error printing */
	//memcpy(saved_mac_addr_string, mac_addr_string, MAX_PARAM_LENGTH);
	if( EXIT_OK != ts_switch_parse_mac_addr_from_string( mac_addr_string, mac_address)){
		vty_out(vty,"  Error, reading MAC address parameter from the MAC address string, aborting%s", VTY_NEWLINE);
		return (CMD_SUCCESS);
	}

	rv = ts_switch_check_mac_address_valid(argv[1]);
	if (rv < 0) {
		vty_out(vty, "	Error dst mac address %s", VTY_NEWLINE);
		return (CMD_SUCCESS);
	}

	for(i=0; i<BYTES_IN_MAC_ADDRESS; i++){
		maDstAddr[i] = mac_address[i];
	}


	PARSE_STRING_COMMAND_PARAMETER_AND_CHECK_LENGTH(argv[2], &mac_addr_string,mac_addr_string,17);

	if(EXIT_OK!= ts_switch_parse_mac_addr_from_string(mac_addr_string, mac_address)){
		vty_out(vty,"  Error, reading MAC address parameter from the MAC address string, aborting%s", VTY_NEWLINE);
		return (CMD_SUCCESS);
	}	

	rv = ts_switch_check_mac_address_valid(argv[2]);
	if (rv < 0) {
		vty_out(vty, "	Error dst mac address %s", VTY_NEWLINE);
		return (CMD_SUCCESS);
	}
		
	for(i=0; i<BYTES_IN_MAC_ADDRESS; i++){
		maDstAddrMask[i] = mac_address[i];
	}


	msg_snd.acl_index = usAcl_id;	
	/*SWITCH_ACL_GET_ID*/
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	/*SWITCH_ACL_INSTALLED_VALID*/	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
		vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	/*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/	
	msg_snd.rule_index = usRuleID;
	rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
	rule_match_index = msg_snd.rsv;
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);
	
	if(ACL_RULE_INDEX_ORIG == rule_match_index){
		vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);	
		return CMD_SUCCESS;
	}
		
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	msg_snd.rule_index = usRuleID;
    msg_snd.rsv = rule_match_index;/*add by Vincent for bsp_switch_acl_rule_return_pointer_by_index()*/
	PRINT_LOG(PRINT_VAL, "rule_match_index=%d", rule_match_index);
	
#if 0
	pAclRuleDstMac = malloc(sizeof(acl_link_rule_dst_mac_entry_t));
	if(NULL == pAclRuleDstMac) {
		vty_out(vty, "  Error, malloc failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif

	if(rule_match_index == ACL_RULE_INDEX_READY){
        pAclRuleDstMac = (acl_link_rule_dst_mac_entry_t *)msg_snd.msg;
		for(i=0; i<BYTES_IN_MAC_ADDRESS; i++){
			pAclRuleDstMac->rule_link_match_dst_mac_addr[i] = maDstAddr[i];
			pAclRuleDstMac->rule_link_match_dst_mac_mask[i] = maDstAddrMask[i];
			
		}
		//memcpy(msg_snd.msg, (char *)pAclRuleDstMac, sizeof(acl_link_rule_dst_mac_entry_t));
		PRINT_LOG(PRINT_VAL, "rule_link_match_dst_mac_addr=0x%x", pAclRuleDstMac->rule_link_match_dst_mac_addr);		
		rv = bsp_switch_acl_rule_set_pointer_link_dst_mac_via_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error, set link dest MAC failed.(%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
			
	}else if(rule_match_index == ACL_RULE_INDEX_LNK_DST_MAC){

		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  Error,rule retrun failed(%d).%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		pAclRuleDstMac = (acl_link_rule_dst_mac_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleDstMac){
			for(i=0; i<BYTES_IN_MAC_ADDRESS; i++){
				pAclRuleDstMac->rule_link_match_dst_mac_addr[i] = maDstAddr[i];
				pAclRuleDstMac->rule_link_match_dst_mac_mask[i] = maDstAddrMask[i];
				
			}
			//memcpy(msg_snd.msg, (char *)pAclRuleDstMac, sizeof(acl_link_rule_dst_mac_entry_t));
			rv = bsp_switch_acl_rule_set_pointer_link_dst_mac_via_index(&msg_snd);
			if(rv){
				vty_out(vty, "  Error, set link dest MAC failed(%d).%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}else{
			vty_out(vty, "  Error, Assigned Rule Index NULL.%s", VTY_NEWLINE);
		}
	
	
	
	}else if(rule_match_index != ACL_RULE_INDEX_LNK_DST_MAC){	
		rv = bsp_switch_acl_rule_return_pointer_by_index(&msg_snd);
		pAclRuleDstMac = (acl_link_rule_dst_mac_entry_t *)msg_snd.msg;
		if(NULL != pAclRuleDstMac){
			vty_out(vty, "  Error, Rule config conflict.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else{
		vty_out(vty, "  Error, There is no record!.%s", VTY_NEWLINE);	   
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;


	
}


DEFUN(create_acl_rule,
	create_acl_rule_cmd,
	"rule <1-16> [<2-16>]",
	"Create rule(s) for current ACL\n"
	"Rule ID start\n"
	"Rule ID end\n")
{
	
	unsigned int i=0, rv=0, acl_total_num=0;
	unsigned short usRule_id=0, usRule_id_start=0, usRule_id_end=0;
	unsigned short acl_id=0, usAcl_id=0;
	unsigned int install_flag=0;
	int rule_total_num = 0;
	sw_acl_config_msg msg_snd;

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	usAcl_id = vty->env.acl_id;
	
	msg_snd.acl_index = usAcl_id;		
	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	
	/*SWITCH_ACL_INSTALLED_VALID*/
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
		vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	if(argc == ACL_ARGC_IS_ONE){
		PARSE_ACL_COMMAND_PARAMETER(argv[0]);
		usRule_id = acl_id;
		if((usRule_id < MIN_RULE_NUM_ID) || (usRule_id > MAX_RULE_NUM_ID)){
			vty_out(vty, "  ERROR, the Rule ID is illegal %s", VTY_NEWLINE);
			return CMD_SUCCESS;

		}else{
			usRule_id_start = usRule_id;
			usRule_id_end = usRule_id;
		}
	}

	if(argc == ACL_ARGC_IS_TWO){
		PARSE_ACL_COMMAND_PARAMETER(argv[0]);
		usRule_id = acl_id;
		if((usRule_id < MIN_RULE_NUM_ID) || (usRule_id > MAX_RULE_NUM_ID)){
			vty_out(vty, "  ERROR, the Rule ID is illegal %s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		usRule_id_start = usRule_id;

		PARSE_ACL_COMMAND_PARAMETER(argv[1]);
		usRule_id = acl_id;
		if((usRule_id < MIN_RULE_NUM_ID) || (usRule_id > MAX_RULE_NUM_ID)){
			vty_out(vty, "  ERROR, the Rule ID is illegal %s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		usRule_id_end = usRule_id;
		
		 if(usRule_id_start > usRule_id_end)
		{
			vty_out(vty, "  ERROR, The first parameter could not be greater than the second.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		 
	}

	rule_total_num = 0;
	for(i = usRule_id_start; i <= usRule_id_end; i++){
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));		
		msg_snd.acl_index = usAcl_id;
		msg_snd.rule_index = i;
		rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
		if(ACL_RULE_INDEX_ORIG != msg_snd.rsv){
			vty_out(vty, "  Rule %d already exists.%s", i, VTY_NEWLINE);
		}else{
			rule_total_num++;
			msg_snd.rsv = ACL_RULE_INDEX_READY;
			rv = bsp_switch_acl_rule_set_id_via_index(&msg_snd);
			if(rv)
				vty_out(vty, "  ACL rule set failed. %s", VTY_NEWLINE);
			rv = bsp_switch_acl_rule_free_pointer_via_index(&msg_snd);
			if(rv)
				vty_out(vty, "  Free failed. (%d) %s", rv, VTY_NEWLINE);

			
			//vty_out(vty, "  Created %d rule(s) success.%s", rule_total_num, VTY_NEWLINE);
		}
	}
	   
	return CMD_SUCCESS;

}

DEFUN(no_create_acl_rule,
	no_create_acl_rule_cmd,
	"no rule <1-16> [<2-16>]",
	NO_STR
	"Config rule\n"
	"Rule ID start\n"
	"Rule ID end\n")
{
	int i=0, rv=0, rule_total_num=0;
	unsigned short acl_id=0, usAcl_id=0;
	unsigned short usRule_id=0, usRule_id_start=0, usRule_id_end=0;
	short int rule_match_index=0;
	unsigned char install_flag=0;
	sw_acl_config_msg msg_snd;

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	usAcl_id = vty->env.acl_id;

	msg_snd.acl_index = usAcl_id;		
	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	/*SWITCH_ACL_INSTALLED_VALID*/	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
		vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	if(argc == ACL_ARGC_IS_ONE){
		PARSE_ACL_COMMAND_PARAMETER(argv[0]);
		if((acl_id < MIN_RULE_NUM_ID) || (acl_id > MAX_RULE_NUM_ID)){
			vty_out(vty, "  ERROR, the Rule ID is illegal %s", VTY_NEWLINE);
			return CMD_SUCCESS; 	
		}
		usRule_id_start = acl_id;
		usRule_id_end = acl_id;

	}else if(argc == ACL_ARGC_IS_TWO){
		PARSE_ACL_COMMAND_PARAMETER(argv[0]);
		if((acl_id < MIN_RULE_NUM_ID) || (acl_id > MAX_RULE_NUM_ID)){
			vty_out(vty, "  ERROR, the Rule ID is illegal %s", VTY_NEWLINE);
			return CMD_SUCCESS; 	
		}
		usRule_id_start = acl_id;

		PARSE_ACL_COMMAND_PARAMETER(argv[1]);
		if((acl_id < MIN_RULE_NUM_ID) || (acl_id > MAX_RULE_NUM_ID)){
			vty_out(vty, "  ERROR, the Rule ID is illegal %s", VTY_NEWLINE);
			return CMD_SUCCESS; 	
		}
		usRule_id_end = acl_id;

		if( usRule_id_start > usRule_id_end){
			vty_out(vty, "  ERROR, The first parameter could not be greater than the second.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}

	rule_total_num = 0;
	for(i = usRule_id_start; i<= usRule_id_end; i++){		
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));		
		msg_snd.acl_index = usAcl_id;
		msg_snd.rule_index = i;
		
		rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
		rule_match_index = msg_snd.rsv;
		if(ACL_RULE_INDEX_ORIG != rule_match_index){
			rule_total_num++;
			rv = bsp_switch_acl_rule_free_pointer_via_index(&msg_snd);
			msg_snd.rsv = ACL_RULE_INDEX_ORIG;
			rv = bsp_switch_acl_rule_set_id_via_index(&msg_snd);
			msg_snd.rsv = ACL_RULE_ACTION_NONE;
			rv = bsp_switch_acl_rule_set_action_via_index(&msg_snd);
			
		}
	}
	
	vty_out(vty, "  Remove %d rule(s) success.%s", rule_total_num, VTY_NEWLINE);
	   
	return CMD_SUCCESS;


}

DEFUN(acl_rule_action_permit_or_deny,
	acl_rule_action_permit_or_deny_cmd,
	"rule <1-16> action (permit|deny)",
	"Create rule(s) for current ACL\n"
	"Rule ID start\n"
	"Set rule's action\n"
	"Permit matched packet\n"
	"Deny matched packet\n")
{
	int i=0, rv=0;
	unsigned short acl_id=0, usAclAction=0;
	unsigned short usRuleID=0, usAcl_id=0;
	unsigned short install_flag=0,rule_match_index=0;
	sw_acl_config_msg msg_snd;

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	usAcl_id = vty->env.acl_id;
	
	PARSE_ACL_COMMAND_PARAMETER(argv[0]);
	usRuleID = acl_id;
	if(usRuleID > MAX_RULE_NUM_ID || usRuleID < MIN_RULE_NUM_ID ){
		vty_out(vty, " Warning,  There parameter is illegal.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}


	if(strcmp(argv[1], "permit") ==  0){
		usAclAction = ACL_RULE_ACTION_PERMIT;
	}else if(strcmp(argv[1], "deny") ==  0){
		usAclAction = ACL_RULE_ACTION_DENY;
	}else{
		vty_out(vty, "  Warning,  There parameter is illegal.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	msg_snd.acl_index = usAcl_id;	
	/*SWITCH_ACL_GET_ID*/
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	PRINT_LOG(PRINT_VAL, "usAcl_id=%d", usAcl_id);
	/*SWITCH_ACL_INSTALLED_VALID*/	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (install_flag == ALREADY_INSTALLED_ACL){
		vty_out(vty, "  Warning, current ACL is installed and can't be changed%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	/*SWITCH_ACL_RULE_MATCH_INDEX_IS_ORIG*/	
	msg_snd.rule_index = usRuleID;
	rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
	rule_match_index = msg_snd.rsv;
	PRINT_LOG(PRINT_VAL, "rule_match_index=0x%x", rule_match_index);
	
	if(ACL_RULE_INDEX_ORIG == rule_match_index){
		vty_out(vty, "  The rule %d is non-existent, please add rule first(rule %d).%s", 
                usRuleID, usRuleID, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
		
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	msg_snd.rule_index = usRuleID;
	msg_snd.rsv = usAclAction;

	rv = bsp_switch_acl_rule_set_action_via_index(&msg_snd);
	if(rv)
		vty_out(vty, "  Error, Set ACL rule action failed.%s", VTY_NEWLINE);
	
	return CMD_SUCCESS;
	
}

#if 0
DEFUN(acl_packet_filter_one,
	acl_packet_filter_cmd_one,
	"packet-filter <2000-5999> rulemerge (enable|disable)",
	"Filter packets base on ACL\n"
	"ACL ID\n"
	"Rulemerge enable or disable\n")
#else
DEFUN(acl_packet_filter_one,
	acl_packet_filter_cmd_one,
	"packet-filter <2000-5999>",
	"Filter packets base on ACL\n"
	"ACL ID\n")
#endif
{
	int i=0, j=0;
	int rv=0;
	unsigned int failedCount = 0;
	unsigned int eid=0;
	unsigned int port=0, phy_port=0;
	unsigned short acl_id=0, aclID=0, ruleID=0;
	unsigned short aclIDInteger=0, aclIDPointer=0;
	short int ruleID_MODE=0, total_num=0;
	unsigned int portbitmap=0;
	short int	rule_match_index=0;
	unsigned char install_flag=0;
	unsigned int install_mode=0;
	unsigned int ruleMerge=0;

	PARSE_ACL_COMMAND_PARAMETER(argv[0]);
	if(acl_id < MIN_ACL_NUM_ID 
		|| acl_id > MAX_ACL_NUM_ID){
		SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty,"  Warning, There parameter is illegal.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	sw_acl_config_msg msg_snd;

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	

	/*check ACL exist or not*/
	msg_snd.acl_index = acl_id;
	rv = bsp_switch_acl_check_id_exist(&msg_snd);
	if(msg_snd.rsv == FALSE){
		SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty,"  Warning, This acl is not exist.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	#if 0
	/*set ACL rule merge enable| disable*/
	if(strcasecmp(argv[1],"enable") == 0){
		rv = bsp_switch_acl_set_rule_merge_enable(&msg_snd);
	}else{
		rv = bsp_switch_acl_set_rule_merge_disable(&msg_snd);
	}
	
	/*check ACL rule merge enable| disable*/
	rv = bsp_switch_acl_get_rule_merge_state(&msg_snd);	
	ruleMerge = msg_snd.rsv;
	#endif

	aclID = acl_id;

	if(vty->node == GE_NODE)		
		port = geport_to_index(vty->env.ge_port_id);
#ifdef XGE_SUPPORT
	else if(vty->node == XGE_NODE)
		port = xgeport_to_index(vty->env.xge_port_id);
#endif
	else if(vty->node == GPON_OLT_NODE)
		port = ponport_to_index(vty->env.pon_port_id);
	else
		port = geport_to_index(vty->env.ge_port_id);
		
	PRINT_LOG(PRINT_VAL, "aclID=%d port=%d", aclID, port);
		
	aclIDInteger = aclID/(sizeof(int)*8);
	aclIDPointer = aclID%(sizeof(int)*8);
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index = aclID;

	/*get ACL installed state*/
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	PRINT_LOG(PRINT_VAL, "install_flag=%d", install_flag);
	if(install_flag == ALREADY_INSTALLED_ACL){
		msg_snd.acl_port = port;
		
		/*get ACL installed port bit*/
		rv = bsp_switch_acl_get_install_port_bit_by_index(&msg_snd);
		if(msg_snd.rsv){
			msg_snd.acl_index	= aclIDPointer;		
			msg_snd.acl_port 	= port;
			msg_snd.acl_tbl_idx	= aclIDInteger + 1;
			rv = bsp_switch_acl_packet_filter_get_table_bit_by_index(&msg_snd);
			if(msg_snd.rsv){
				SW_CHECK_MULTI_NODE_PORT_NUMBER_SHOW(vty->node);
				vty_out(vty,"  Warning, This ACL is install in this port.%s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}
		
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
		msg_snd.acl_index = aclID;
		rv = bsp_switch_acl_get_install_mode_by_index(&msg_snd);
		install_mode = msg_snd.rsv;
		if( (install_mode == ACL_QOS_COS_MODE)
			|| (install_mode == ACL_QOS_RATELIMIT_MODE)
			|| (install_mode == ACL_QOS_OUTERVLAN_MODE)
			|| (install_mode == ACL_QOS_REDIRECT_MODE)
			|| (install_mode == ACL_QOS_MIRROR_MODE)
			|| (install_mode == ACL_QOS_IPPRE_MODE)
			|| (install_mode == ACL_QOS_IPPRE_MODE)){			
				SW_CHECK_MULTI_NODE_PORT_NUMBER_SHOW(vty->node);
				vty_out(vty,"  Warning, This ACL is install in other mode(%d). %s", install_mode, VTY_NEWLINE);
				return CMD_SUCCESS;
		}
	}

	#if 0
	/*check rule and action*/
	for( i = 0; i < MAX_RULE_NUM_ID; i++){
		ruleID = i + 1;
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
		
		msg_snd.acl_index 	= aclID;
		msg_snd.rule_index	= ruleID;
		rv = bsp_switch_acl_check_rule_match_index(&msg_snd);
		if(msg_snd.rsv){
			rv = bsp_switch_acl_check_rule_match_pointer(&msg_snd);
			if(FALSE != msg_snd.rsv){				
				break;
			}

		}
	}

	if(i == MAX_RULE_NUM_ID){
		vty_out(vty,"  Warning, This ACL is no rule.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	for(i = 0; i < MAX_RULE_NUM_ID; i++){
		ruleID = i + 1;
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
		msg_snd.acl_index	= aclID;
		msg_snd.rule_index	= ruleID;
		rv = bsp_switch_acl_check_rule_match_index(&msg_snd);
		if(msg_snd.rsv){
			rv = bsp_switch_acl_check_rule_match_pointer(&msg_snd);
			if(FALSE != msg_snd.rsv){
				rv = bsp_switch_acl_rule_get_action_by_index(&msg_snd);
				//if(msg_snd.rsv != ACL_RULE_ACTION_NONE)
				if(msg_snd.rsv == ACL_RULE_ACTION_DENY)//only deal with deny action
					break;
			}
		}		
	}
	
	if(i == MAX_RULE_NUM_ID){
		vty_out(vty,"  Warning, Please set the rule action to deny.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	/*delete the init and reinstall*/
	portbitmap = 0;
	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index	= aclID;
	rv = bsp_user_get_packet_filter_install_port(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  Warning, Packet filter get install port failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	portbitmap = msg_snd.rsv;
	/*the acl had install in other port, so need delete*/
	if (0 != portbitmap) {	
		rv = bsp_switch_acl_user_delete_entry_and_group(&msg_snd);
		if (rv != 0) {
			vty_out(vty, "  Warning, Packet filter before delete of install failed.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}else{
			msg_snd.acl_index = aclID;
			rv = bsp_switch_acl_clear_group_id(&msg_snd); 
		}
	}
	
	/*delete the init and reinstall*/
	portbitmap = 0;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index	= aclID;
	rv = bsp_user_get_packet_filter_install_port(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  Warning, Packet filter get install port failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	portbitmap = msg_snd.rsv;
	//portbitmap = SET_BIT(portbitmap, port - 1);
	portbitmap = SET_BIT(portbitmap, port);
	PRINT_LOG(PRINT_VAL, "portbitmap 0x%x " , portbitmap);

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	
	msg_snd.acl_index	= aclID;
	msg_snd.acl_port	= port;
	msg_snd.actionFlag	= PACKET_FILTER_MODE;
	msg_snd.value0		= NO_COS_VALUE;
	msg_snd.value1		= 0;
	
	rv = bsp_switch_acl_user_install_entry_and_group(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  Warning, Packet filter install failed.(%d) %s", rv, VTY_NEWLINE);
		rv = bsp_user_clear_all_packer_filter(&msg_snd);
		
		return CMD_SUCCESS;
	}
	#endif

	/*acl list*/
	/*acl xxx has install*/
	/*acl xxx has install int port xxx*/
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index	= aclID;
	msg_snd.rsv			= PACKET_FILTER_MODE;
	rv = bsp_switch_acl_set_install_mode_via_index(&msg_snd);
	
	msg_snd.rsv = ALREADY_INSTALLED_ACL;
	rv = bsp_switch_acl_set_installed_flag_via_index(&msg_snd);

	msg_snd.acl_port = port;
	rv = bsp_switch_acl_set_install_port_bit_via_index(&msg_snd);


	/*one port has a packet filter list*/
	/*total_num	is	this port has install packet filter num*/
	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_port		= port;
	rv = bsp_switch_acl_packet_filter_get_table_total_by_index(&msg_snd);
	total_num = msg_snd.rsv;

	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));		
	msg_snd.acl_port	= port;
	msg_snd.rsv			= total_num+1;
	rv = bsp_switch_acl_packet_filter_set_table_total_via_index(&msg_snd);

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index	= aclIDPointer;
	msg_snd.acl_tbl_idx = aclIDInteger+1;
	msg_snd.acl_port	= port;
	rv = bsp_switch_acl_packet_filter_set_table_bit_via_index(&msg_snd);

	return CMD_SUCCESS;

}

DEFUN(acl_packet_filter_range_one,                                                    
    acl_packet_filter_range_cmd_one,                                                  
    "packet-filter <2000-5999>",                                                
    "Filter packets base on ACL\n"                                              
    "ACL ID\n")  
{
   int port = 0;
   if(GPON_MULTI_NODE == vty->node){
      for(port = vty->env.pon_id_s; port <= vty->env.pon_id_e; port++){
         vty->env.pon_port_id = port;
         acl_packet_filter_one(self, vty, argc, argv);
      }
   }      
   else if(GE_MULTI_NODE == vty->node){
      for(port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++){
         vty->env.ge_port_id = port;
         acl_packet_filter_one(self, vty, argc, argv);
      }
   }
#ifdef XGE_SUPPORT
   else if(XGE_MULTI_NODE == vty->node){
      for(port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++){
         vty->env.xge_port_id = port;
         acl_packet_filter_one(self, vty, argc, argv);
      }
   }
#endif
   
   return CMD_SUCCESS;
 }



DEFUN(no_acl_packet_filter,
	no_acl_packet_filter_cmd,
	"no packet-filter <2000-5999>",
	NO_STR
	"Filter packets base on ACL\n"
	"ID of ACL installed on current port\n")
{
	int i=0;
	unsigned short acl_id=0, usAcl_id=0;
	int rv=0;
	unsigned int eid=0;
	unsigned int port=0, phy_port=0, total_num=0;
	unsigned short aclIDInteger=0, aclIDPointer=0;
	unsigned int portbimap = 0;
	short int	rule_match_index=0;
	unsigned char install_flag=0;
	unsigned int install_mode=0;
	sw_acl_config_msg msg_snd;

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));		
	if(vty->node == GE_NODE)		
		port = geport_to_index(vty->env.ge_port_id);
#ifdef XGE_SUPPORT
	else if(vty->node == XGE_NODE)
		port = xgeport_to_index(vty->env.xge_port_id);
#endif
	else if(vty->node == GPON_OLT_NODE)
		port = ponport_to_index(vty->env.pon_port_id);
	else
		port = geport_to_index(vty->env.ge_port_id);
	//PARSE_ACL_COMMAND_PARAMETER(argv[0]);
	usAcl_id = atoi(argv[0]);
	PRINT_LOG(PRINT_VAL, "aclid = %d ", usAcl_id);

	/*SWITCH_ACL_GET_ID*/
	msg_snd.acl_index = usAcl_id;
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
		
	aclIDInteger = usAcl_id/(sizeof(int)*8);
	aclIDPointer = usAcl_id%(sizeof(int)*8);

	msg_snd.acl_index = usAcl_id;
	
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if(install_flag == ALREADY_INSTALLED_ACL ){
		rv = bsp_switch_acl_get_install_mode_by_index(&msg_snd);
		install_mode = msg_snd.rsv;
		if(install_mode  == PACKET_FILTER_MODE){
			memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
						
			msg_snd.acl_index	= usAcl_id;
			msg_snd.acl_port	= port;
			rv = bsp_switch_acl_get_install_port_bit_by_index(&msg_snd);
			if(msg_snd.rsv){
				memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
				msg_snd.acl_index	= aclIDPointer;
				msg_snd.acl_tbl_idx	= aclIDInteger + 1;
				msg_snd.acl_port	= port;
				rv = bsp_switch_acl_packet_filter_get_table_bit_by_index(&msg_snd);
				if(!msg_snd.rsv){
					SW_CHECK_MULTI_NODE_PORT_NUMBER_SHOW(vty->node);
					vty_out(vty, "  Warning, This ACL has installed in this port %s", VTY_NEWLINE);
					return CMD_SUCCESS;
				}
			}
			
		}else{
			SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
			vty_out(vty, "  Warning,This ACL is not installed in packet filter mode %s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}

	}else{
		SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty, "  This ACL is not installed %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	#if 0
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index	= usAcl_id;
	rv = bsp_user_get_packet_filter_install_port(&msg_snd);
	if(rv){
		vty_out(vty, "  Error, Packet filter get install port failed. %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	#endif
	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index	= usAcl_id;
	msg_snd.acl_port	= port;
	rv = bsp_switch_acl_clear_port_install(&msg_snd);
	if (rv) {
		SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty,"  Error, clear port install failed.(%d) %s", rv, VTY_NEWLINE); 		
		return CMD_SUCCESS;
	}
	rv = bsp_switch_acl_get_install_port_num_by_index(&msg_snd);
	if (rv) {
		SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty,"  Error, get intall flag port num failed.(%d) %s", rv, VTY_NEWLINE); 		
		return CMD_SUCCESS;
	}
	
	if (0 == msg_snd.rsv) {		
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
		msg_snd.acl_index	= usAcl_id;
		msg_snd.rsv			= NO_INSTALLED_ACL;
		rv = bsp_switch_acl_set_installed_flag_via_index(&msg_snd);		
		if (rv) {
			SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
			vty_out(vty,"  Error, set intall flag failed.(%d) %s", rv, VTY_NEWLINE);			
			return CMD_SUCCESS;
		}
	}

	msg_snd.acl_port = port;
	rv = bsp_switch_acl_packet_filter_get_table_total_by_index(&msg_snd);	
	total_num = msg_snd.rsv;
	if (rv) {
		SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty, "  Error, get packet filter total table failed.(%d) %s", rv, VTY_NEWLINE);			
		return CMD_SUCCESS;
	}
	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_port	= port;
	msg_snd.rsv			= total_num - 1;
	rv = bsp_switch_acl_packet_filter_set_table_total_via_index(&msg_snd);
	if (rv) {
		SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty, "  Error, set packet filter total table failed.(%d) %s", rv, VTY_NEWLINE);		
		return CMD_SUCCESS;
	}

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	
	msg_snd.acl_index	= aclIDPointer;
	msg_snd.acl_tbl_idx	= aclIDInteger+1;		
	msg_snd.acl_port	= port;
	rv = bsp_switch_acl_packet_filter_clear_table_bit_via_index(&msg_snd);
	if (rv) {
		SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
		vty_out(vty, "  Error, clear packet filter table bit failed.(%d) %s", rv, VTY_NEWLINE);			
		return CMD_SUCCESS;
	}

	#if 0
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index	= usAcl_id;
	rv = bsp_switch_acl_clear_group_id(&msg_snd);
	if (rv) {
		vty_out(vty, "  Error, clear group failed.(%d) %s", rv, VTY_NEWLINE);			
		return CMD_SUCCESS;
	}
	#endif
	
	return CMD_SUCCESS; 

}

DEFUN(no_acl_packet_filter_range,                                                     
    no_acl_packet_filter_range_cmd,                                                   
    "no packet-filter <2000-5999>",                                             
    NO_STR                                                                      
    "Filter packets base on ACL\n"                                              
    "ID of ACL installed on current port\n")
{ 
   int port = 0;
   if(GPON_MULTI_NODE == vty->node){
      for(port = vty->env.pon_id_s; port <= vty->env.pon_id_e; port++){
         vty->env.pon_port_id = port;
         no_acl_packet_filter(self, vty, argc, argv);
      }
   }      
   else if(GE_MULTI_NODE == vty->node){
      for(port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++){
         vty->env.ge_port_id = port;
         no_acl_packet_filter(self, vty, argc, argv);
      }
   }
#ifdef XGE_SUPPORT
   else if(XGE_MULTI_NODE == vty->node){
      for(port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++){
         vty->env.xge_port_id = port;
         no_acl_packet_filter(self, vty, argc, argv);
      }
   }
#endif   

   return CMD_SUCCESS;
}


DEFUN(no_acl_packet_filter_all,
	no_acl_packet_filter_all_cmd,
	"no packet-filter all",
	NO_STR
	"Filter packets base on ACL\n"
	"ALL installed on current port\n")
{
	int i=0, j=0;
	unsigned short acl_id=0;
	int rv=0;
	unsigned char flags = 0;
	unsigned int eid=0;
	unsigned int total_num=0;
	unsigned int port=0, phy_port=0;
	unsigned short aclIDInteger=0, aclIDPointer=0;
	unsigned int portbimap = 0;
	sw_acl_config_msg msg_snd;

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	if(vty->node == GE_NODE)		
		port = geport_to_index(vty->env.ge_port_id);
#ifdef XGE_SUPPORT
	else if(vty->node == XGE_NODE)
		port = xgeport_to_index(vty->env.xge_port_id);
#endif
	else if(vty->node == GPON_OLT_NODE)
		port = ponport_to_index(vty->env.pon_port_id);
	else
		port = geport_to_index(vty->env.ge_port_id);
	
	for(j=0; j< sizeof(unsigned int) * 8; j++){
		for(i = 0; i <= PACKET_FILTER_ARRAY_NUM; i++){
			// get aclid for install to this port			
			msg_snd.acl_index	= j;
			msg_snd.acl_port	= port;
			msg_snd.acl_tbl_idx	= i + 1;
			rv = bsp_switch_acl_packet_filter_get_table_bit_by_index(&msg_snd);
			if(rv){
				acl_id = i * (sizeof(unsigned int) * 8) + j;
			
				memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
				msg_snd.acl_index	= acl_id;
				msg_snd.acl_port	= port;
				rv = bsp_user_get_packet_filter_install_port(&msg_snd);
				if(rv != 0){
					SW_CHECK_MULTI_NODE_PORT_NUMBER(vty->node);
					vty_out(vty, "  Error, Packet filter get install port failed. %s", VTY_NEWLINE);
					return CMD_SUCCESS;
				}

				portbimap = msg_snd.rsv;			

				memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
				msg_snd.acl_index	= acl_id;
				msg_snd.acl_port	= port;
				rv = bsp_switch_acl_clear_port_install(&msg_snd);
				
				rv = bsp_switch_acl_get_install_port_num_by_index(&msg_snd);			
				if (0 == msg_snd.rsv) {
					memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
					msg_snd.acl_index	= acl_id;
					msg_snd.rsv			= NO_INSTALLED_ACL;
					rv = bsp_switch_acl_set_installed_flag_via_index(&msg_snd);
				}
			
				aclIDInteger = acl_id/(sizeof(int)*8);
				aclIDPointer = acl_id%(sizeof(int)*8);

				memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
				msg_snd.acl_index	= acl_id;
				msg_snd.acl_port	= port;
				rv = bsp_switch_acl_packet_filter_get_table_total_by_index(&msg_snd);
				total_num = msg_snd.rsv;

				memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
				msg_snd.acl_index	= acl_id;
				msg_snd.acl_port	= port;
				msg_snd.rsv			= total_num;
				rv = bsp_switch_acl_packet_filter_set_table_total_via_index(&msg_snd);

				memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
				msg_snd.acl_index	= aclIDPointer;
				msg_snd.acl_port	= port;
				msg_snd.acl_tbl_idx	= aclIDInteger+1;
				rv = bsp_switch_acl_packet_filter_clear_table_bit_via_index(&msg_snd);
				
			}
		}
	}


}

DEFUN(show_acl_packet_filter,
	show_acl_packet_filter_cmd,
	"show packet-filter",
	SHOW_STR
	"Packet filter status on current port.\n")
{
	int shmid=0;
	int i=0, j=0, rv=0;
	int port=0, phy_port=0, tbl_bit=0;
	unsigned int acl_id=0;
	unsigned int flag = 0;
	
	packet_filter_entry_t *acl_paf = NULL;
	sw_acl_config_msg msg_paf;
	memset(&msg_paf, 0x00, sizeof(sw_acl_config_msg));
	acl_paf = (packet_filter_entry_t *)get_share_memory(&shmid, (key_t)KEY_GET_PACKET_FILTER_ALL, MAX_PACKET_FILTER_NUM*sizeof(packet_filter_entry_t));
	if(!acl_paf)
		return CMD_SUCCESS;
	
	rv = bsp_switch_acl_packetfilter_conf_show(&msg_paf);	
	if(rv != BCM_E_NONE)
		return CMD_SUCCESS;
	
	if(vty->node == GE_NODE)		
		port = geport_to_index(vty->env.ge_port_id);
#ifdef XGE_SUPPORT
	else if(vty->node == XGE_NODE)
		port = xgeport_to_index(vty->env.xge_port_id);
#endif
	else if(vty->node == GPON_OLT_NODE)
		port = ponport_to_index(vty->env.pon_port_id);
	else
		port = geport_to_index(vty->env.ge_port_id);
	SW_CHECK_MULTI_NODE_PORT_NUMBER_SHOW(vty->node);
	vty_out(vty, "  ACL install on current port:%s  ", VTY_NEWLINE); 

#if 1
	/* packet_filter */
	//PACKET_FILTER_ARRAY_NUM 313
	for(j = 0; j < (sizeof(unsigned int)*8); j++){			
		for(i = 0; i < PACKET_FILTER_ARRAY_NUM; i++){			
			//tbl_bit = (GET_BIT(g_packet_filter_acl_array[port].packet_filter_acl_table[table_index-1], acl_index));
			tbl_bit = (GET_BIT(acl_paf[port].packet_filter_acl_table[i], j));
			if(tbl_bit != 0){				
				acl_id = i * (sizeof(unsigned int)*8) + j;
				vty_out(vty,"	%d ", acl_id);
				flag = 1;
			}

		}
	}
#else
	//PACKET_FILTER_ARRAY_NUM 313
	for(i = 0; i < PACKET_FILTER_ARRAY_NUM; i++){
		for(j = 0; j < (sizeof(unsigned int)*8); j++){
			
			memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
			msg_snd.acl_index = j;
			msg_snd.acl_port = port;
			msg_snd.acl_tbl_idx = i+1;
			
			rv = bsp_switch_acl_packet_filter_get_table_bit_by_index(&msg_snd);
			if(rv){
				print_err("ACL table bit get failed.(%d)", rv);
				return CMD_SUCCESS;
			}
				
			if(msg_snd.rsv){
				acl_id = i * (sizeof(unsigned int)*8) + j;
				vty_out(vty,"   %d ", acl_id);
				flag = 1;
			}

		}
	}
#endif
	if(flag == 1){
		vty_out(vty, " %s ", VTY_NEWLINE);
	}else{
		vty_out(vty, " none %s ", VTY_NEWLINE);
	}

	share_memory_remove(acl_paf);
	share_memory_delete(shmid);

	return CMD_SUCCESS;

}

DEFUN(show_acl_packet_filter_range,
        show_acl_packet_filter_range_cmd,
        "show packet-filter",
        SHOW_STR
        "Packet filter status on current port.\n"){
   int port = 0;
   if(GPON_MULTI_NODE == vty->node){
      for(port = vty->env.pon_id_s; port <= vty->env.pon_id_e; port++){
         vty->env.pon_port_id = port;
         show_acl_packet_filter(self, vty, argc, argv);
      }
   }      
   else if(GE_MULTI_NODE == vty->node){
      for(port = vty->env.ge_id_s; port <= vty->env.ge_id_e; port++){
         vty->env.ge_port_id = port;
         show_acl_packet_filter(self, vty, argc, argv);
      }
   }
#ifdef XGE_SUPPORT
   else if(XGE_MULTI_NODE == vty->node){
      for(port = vty->env.xge_id_s; port <= vty->env.xge_id_e; port++){
         vty->env.xge_port_id = port;
         show_acl_packet_filter(self, vty, argc, argv);
      }
   }
#endif   

   return CMD_SUCCESS;
}


DEFUN(acl_qos_add_outervlan,
	acl_qos_add_outervlan_cmd,
	"acl-qos <2000-5999> outer-vlan <1-4094>",
	ACL_QOS_STR
	ACL_LIST_NUM_STR
	"add outer vlan id\n"
	"vlan values\n")
{
	int i=0, rv=0;
	unsigned short acl_id=0, usAcl_id=0;
	unsigned long ulong_id=0;
	unsigned short vlanid=0;
	unsigned int port=0;
	unsigned int portbitmap = 0;
	short int rule_match_index=0;
	unsigned int install_mode=0;
	unsigned char flag=0;
	sw_acl_config_msg msg_snd;

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	
	PARSE_ACL_COMMAND_PARAMETER(argv[0]);
	usAcl_id = acl_id;
	
	if (usAcl_id > MAX_ACL_NUM_ID || MIN_ACL_NUM_ID > usAcl_id){
		vty_out(vty, "	Error, the ACL ID is illegal %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	/*SWITCH_ACL_GET_ID*/
	msg_snd.acl_index = usAcl_id;
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	if(rv){
		vty_out(vty, "  Error, ACL get failed. (%d) %s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	vlanid = atoi(argv[1]);
	
	if(vty->node == GE_NODE)		
		port = geport_to_index(vty->env.ge_port_id);
#ifdef XGE_SUPPORT
	else if(vty->node == XGE_NODE)
		port = xgeport_to_index(vty->env.xge_port_id);
#endif
	else if(vty->node == GPON_OLT_NODE)
		port = ponport_to_index(vty->env.pon_port_id);
	else
		port = geport_to_index(vty->env.ge_port_id);
	
	/*check rule exist*/
	for (i = 0; i < MAX_ACL_RULE_LIST; i++)  
	{
		msg_snd.rule_index = i+1;
		rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
		if(rv){
			vty_out(vty, " ACL get id failed.(%d) %s", rv, VTY_NEWLINE);
			return (CMD_SUCCESS);
		}
		rule_match_index = msg_snd.rsv;
		if(ACL_RULE_INDEX_ORIG != rule_match_index){
			rv = bsp_switch_acl_check_rule_match_pointer(&msg_snd);
			if(rv){
				vty_out(vty, " ACL check rule match failed.(%d) %s", rv, VTY_NEWLINE);
				return (CMD_SUCCESS);
			}
			if(TRUE == msg_snd.rsv)
				break;	  
		}

			
	}

	
	/*if no rule exist of one acl, return*/
	if (i == MAX_ACL_RULE_LIST) { 
		vty_out(vty, "	Error, ACL %d no rule exist.%s", usAcl_id, VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	
	/*check rule action exist*/
	for (i = 0; i < MAX_ACL_RULE_LIST; i++)  
	{
		rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
		if(rv){
			vty_out(vty, " ACL rule get failed.(%d) %s", rv, VTY_NEWLINE);
			return (CMD_SUCCESS);
		}
		rule_match_index = msg_snd.rsv;
			
		if (ACL_RULE_INDEX_ORIG != rule_match_index){
			rv = bsp_switch_acl_check_rule_match_pointer(&msg_snd);
			if(rv){
				vty_out(vty, " ACL check rule match failed.(%d) %s", rv, VTY_NEWLINE);
				return (CMD_SUCCESS);
			}
			if(TRUE == msg_snd.rsv){
				rv = bsp_switch_acl_rule_get_action_by_index(&msg_snd);
				if(rv){
					vty_out(vty, " ACL rule get action failed.(%d) %s", rv, VTY_NEWLINE);
					return (CMD_SUCCESS);
				}
				if(ACL_RULE_ACTION_PERMIT == msg_snd.rsv)
					break;	  
			}

		}
			
	}
	
	/*if no rule exist of one acl, return*/
	if (i == MAX_ACL_RULE_LIST) { 
		vty_out(vty,"  Warning, Please set the rule action to permit.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	if(rv){
		vty_out(vty, " ACL get installed flag failed.(%d) %s", rv, VTY_NEWLINE);
		return (CMD_SUCCESS);
	}
	flag = msg_snd.rsv;
	
	rv = bsp_switch_acl_get_install_mode_by_index(&msg_snd);
	if(rv){
		vty_out(vty, " ACL get install mode failed.(%d) %s", rv, VTY_NEWLINE);
		return (CMD_SUCCESS);
	}
	install_mode = msg_snd.rsv;
	if (ALREADY_INSTALLED_ACL == flag) {
		if (ACL_QOS_OUTERVLAN_MODE != install_mode){
			vty_out(vty, " This ACl had used for another mode,please choose another.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}

		msg_snd.acl_port = port;
		rv = bsp_switch_acl_get_install_port_bit_by_index(&msg_snd);
		if(rv){
			vty_out(vty, " ACL get install portbit failed.(%d) %s", rv, VTY_NEWLINE);
			return (CMD_SUCCESS);
		}
		
		if (!msg_snd.rsv) {
			vty_out(vty, " This acl qos had installed another port, please choose a new ACl.%s", VTY_NEWLINE);
			return (CMD_SUCCESS);
		}

		rv = bsp_switch_acl_get_outervlan_by_index(&msg_snd);
		if(rv){
			vty_out(vty, " ACL get outer vlan failed.(%d) %s", rv, VTY_NEWLINE);
			return (CMD_SUCCESS);
		}
		if(vlanid == msg_snd.rsv){
			return (CMD_SUCCESS);
		}else{
			rv = bsp_switch_acl_reconfig_outvlanid(&msg_snd);
			if (rv != 0) {
				vty_out(vty, " Reconfig outervlan failed.%s", VTY_NEWLINE);
				return (CMD_SUCCESS);
			}
		}
			
	}
	else {		
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
		msg_snd.acl_index	= usAcl_id;
		msg_snd.acl_port	= port;
		msg_snd.actionFlag	= ACL_QOS_OUTERVLAN_MODE;
		msg_snd.value0		= vlanid;
		msg_snd.value1		= 0;
		// fp qual inport port, so not need portbitmap 
		rv = bsp_switch_acl_user_install_entry_and_group(&msg_snd);
		if (rv != 0) {
			vty_out(vty, " outvlan set failed.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}		
	}
	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index	= usAcl_id;
	msg_snd.rsv			= ACL_QOS_OUTERVLAN_MODE;
	rv = bsp_switch_acl_set_install_mode_via_index(&msg_snd);
	if(rv){
		vty_out(vty, " ACL set install mode failed.(%d) %s", rv, VTY_NEWLINE);
		return (CMD_SUCCESS);
	}

	msg_snd.rsv = vlanid;
	rv = bsp_switch_acl_set_outervlan_via_index(&msg_snd);
	if(rv){
		vty_out(vty, " ACL set outervlan failed.(%d) %s", rv, VTY_NEWLINE);
		return (CMD_SUCCESS);
	}

	msg_snd.rsv = ALREADY_INSTALLED_ACL;
	rv = bsp_switch_acl_set_installed_flag_via_index(&msg_snd);
	if(rv){
		vty_out(vty, " ACL set installed flag failed.(%d) %s", rv, VTY_NEWLINE);
		return (CMD_SUCCESS);
	}
	
	msg_snd.acl_port = port;
	rv = bsp_switch_acl_set_install_port_bit_via_index(&msg_snd);
	if(rv){
		vty_out(vty, " ACL set install portbit failed.(%d) %s", rv, VTY_NEWLINE);
		return (CMD_SUCCESS);
	}

	return CMD_SUCCESS;
}


/* <1-1000000> <1-1000000> */
DEFUN(acl_qos_rate_limit,
	acl_qos_rate_limit_cmd,
	"acl-qos <2000-5999> rate-limit two-rate-policer cir <64-1048512> cbs <4-16384> pir <64-1048512> pbs <4-16384> conform-action (drop|copy-to-cpu|transmit)  exceed-action (drop|copy-to-cpu|transmit) violate-action (drop|copy-to-cpu|transmit)",
	ACL_QOS_STR
	ACL_LIST_NUM_STR
	"rate-limit config\n"
	"rate-limit number(in unit of kbps)\n"
	"rate-limit burst(in unit of kbps)\n")
{
	int i=0, rv=0;
	unsigned short acl_id=0, usAcl_id=0;
	unsigned long ulong_id=0;
	unsigned int usRateLimit=0, usburst=0;
	unsigned int port=0;
	unsigned int portbitmap = 0;
	unsigned char flag=0;
	short int rule_match_index=0;
	unsigned int install_mode=0;
	sw_acl_config_msg msg_snd;

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	if ((strlen(argv[0]) > MAX_ACL_STRING_LENGTH/8) 
			|| (strlen(argv[1])> MAX_ACL_STRING_LENGTH/8)
			||(strlen(argv[2]) > MAX_ACL_STRING_LENGTH/8))
	{
		vty_out(vty, "  Error, the length of parameters is large %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	PARSE_ACL_COMMAND_PARAMETER(argv[0]);
	usAcl_id = acl_id;
	if (usAcl_id > MAX_ACL_NUM_ID || MIN_ACL_NUM_ID > usAcl_id)
	{
		vty_out(vty, "  Error, the ACL ID is illegal %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}


	/*SWITCH_ACL_GET_ID*/
	msg_snd.acl_index = usAcl_id;
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	if(rv){
		vty_out(vty, "  ACL get failed. (%d) %s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}


	TS_PARSE_LONG_COMMAND_PARAMETER(argv[1]);
	usRateLimit = ulong_id;
	TS_PARSE_LONG_COMMAND_PARAMETER(argv[2]);
	usburst = ulong_id;

	if(vty->node == GE_NODE)		
		port = geport_to_index(vty->env.ge_port_id);
#ifdef XGE_SUPPORT
	else if(vty->node == XGE_NODE)
		port = xgeport_to_index(vty->env.xge_port_id);
#endif
	else if(vty->node == GPON_OLT_NODE)
		port = ponport_to_index(vty->env.pon_port_id);
	else
		port = geport_to_index(vty->env.ge_port_id);

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index = usAcl_id;
	for (i = 0; i < MAX_ACL_RULE_LIST; i++) 		
	{
		/*check rule exist*/
		msg_snd.rule_index = i + 1;
		rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL rule get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		rule_match_index = msg_snd.rsv;
		if (ACL_RULE_INDEX_ORIG != rule_match_index){			
			rv = bsp_switch_acl_check_rule_match_pointer(&msg_snd);
			if(rv){
				vty_out(vty, "  ACL rule check match pointer failed. (%d) %s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			if(FALSE != msg_snd.rsv)
				break;

		}
	}

	if (i == MAX_ACL_RULE_LIST) { 
		/*if no rule exist of one acl, return*/
		vty_out(vty, "  ACL %d no rule exist.%s", usAcl_id, VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index = usAcl_id;

	for (i = 0; i < MAX_ACL_RULE_LIST; i++)  
	{
		/*check rule action exist*/

		msg_snd.rule_index = i + 1;
		rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL rule get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		rule_match_index = msg_snd.rsv;
		if (ACL_RULE_INDEX_ORIG != rule_match_index){
			rv = bsp_switch_acl_check_rule_match_pointer(&msg_snd);
			if(rv){
				vty_out(vty, "  ACL rule check match pointer failed. (%d) %s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			if(FALSE != msg_snd.rsv){
				rv = bsp_switch_acl_rule_get_action_by_index(&msg_snd);
				if(rv){
					vty_out(vty, "  ACL rule get action failed. (%d) %s", rv, VTY_NEWLINE);
					return CMD_SUCCESS;
				}
				if (ACL_RULE_ACTION_PERMIT == msg_snd.rsv)
					break;
			}
		}
	}

	if (i == MAX_ACL_RULE_LIST) { 
		/*if no rule exist of one acl, return*/
		vty_out(vty,"  Warning, Please set the rule action to permit.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	/**/
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	if(rv){
		vty_out(vty, "  ACL installed flag get failed. (%d) %s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	flag = msg_snd.rsv;

	if (ALREADY_INSTALLED_ACL == flag){

		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
		msg_snd.acl_index = usAcl_id;
		rv = bsp_switch_acl_get_install_mode_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL install mode get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		install_mode = msg_snd.rsv;
		if (ACL_QOS_RATELIMIT_MODE != install_mode){
			vty_out(vty, "  This ACl had used for another mode,please choose another.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}


		msg_snd.acl_port = port;
		rv = bsp_switch_acl_get_install_port_bit_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL install port bit get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}

		if(!msg_snd.rsv){
			vty_out(vty, "  This ACL qos had installed another port, please choose a new ACl.%s", VTY_NEWLINE);
			return (CMD_SUCCESS);
		}


		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
		msg_snd.acl_index = usAcl_id;
		rv = bsp_switch_acl_get_ratelimit_rate_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL rate-limite rate get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		if (usRateLimit == msg_snd.value0){
			rv = bsp_switch_acl_get_ratelimit_burst_by_index(&msg_snd);
			if(rv){
				vty_out(vty, "  ACL rate-limite burst get failed. (%d) %s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			if(usburst == msg_snd.value1)	
				return (CMD_SUCCESS);

		}else{
			memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
			msg_snd.acl_index = usAcl_id;
			msg_snd.value0 = usRateLimit;
			msg_snd.value1 = usburst;			
			msg_snd.cir = atoi(argv[1]);
			msg_snd.cbs = atoi(argv[2]);
			msg_snd.pir = atoi(argv[3]);
			msg_snd.pbs = atoi(argv[4]);
			rv = switch_vty_rate_limit(argv[5],argv[6],argv[7], &msg_snd);
			if (rv != 0) {
				vty_out(vty, "  ACL rate-limit reconfig failed.%s", VTY_NEWLINE);
				return (CMD_SUCCESS);
			}
			rv = bsp_switch_acl_reconfig_ratelimit(&msg_snd);
			if (rv != 0) {
				vty_out(vty, "  ACL rate-limit reconfig failed.%s", VTY_NEWLINE);
				return (CMD_SUCCESS);
			}
		}

	}  else {		
		/* need to set the ratelimit */ 
		//		portbitmap = 0;
		//		portbitmap = SET_BIT(portbitmap, port);

		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
		msg_snd.acl_index 	= usAcl_id;
		msg_snd.acl_port	= port;
		msg_snd.actionFlag	= ACL_QOS_RATELIMIT_MODE;
		msg_snd.value0 		= usRateLimit;
		msg_snd.value1 		= usburst;			
		msg_snd.cir = atoi(argv[1]);
		msg_snd.cbs = atoi(argv[2]);
		msg_snd.pir = atoi(argv[3]);
		msg_snd.pbs = atoi(argv[4]);
		rv = switch_vty_rate_limit(argv[5],argv[6],argv[7], &msg_snd);
		if (rv != 0) {
			vty_out(vty, "  ACL rate-limit reconfig failed.%s", VTY_NEWLINE);
			return (CMD_SUCCESS);
		}
		rv = bsp_switch_acl_user_install_entry_and_group(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL install failed.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}		
	}

	msg_snd.acl_index       = usAcl_id;
	msg_snd.rsv			= ACL_QOS_RATELIMIT_MODE;
	rv = bsp_switch_acl_set_install_mode_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  ACL install mode set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}	

	msg_snd.acl_index	= usAcl_id;
	msg_snd.value0		= usRateLimit;
	rv = bsp_switch_acl_set_ratelimit_rate_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  ACL rate-limit rate set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}	

	msg_snd.value1 = usburst;
	rv = bsp_switch_acl_set_ratelimit_burst_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  ACL rate-limit burst set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}	

	msg_snd.rsv = ALREADY_INSTALLED_ACL;
	rv = bsp_switch_acl_set_installed_flag_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  ACL install flag set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}	
	msg_snd.acl_port = port;
	rv = bsp_switch_acl_set_install_port_bit_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  ACL install port bit set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	return CMD_SUCCESS;

}

ALIAS(acl_qos_rate_limit,
	acl_qos_rate_limit_set_dscp_value_cmd,
	"acl-qos <2000-5999> rate-limit two-rate-policer cir <64-1048512> cbs <4-16384> pir <64-1048512> pbs <4-16384> conform-action set_dscp_value <0-63>  exceed-action set_dscp_value <0-63> violate-action set_dscp_value <0-63> ",
	ACL_QOS_STR
	ACL_LIST_NUM_STR
	"rate-limit config\n"
	"rate-limit number(in unit of kbps)\n"
	"rate-limit burst(in unit of kbps)\n");

ALIAS(acl_qos_rate_limit,
	acl_qos_rate_limit_violate_action_cmd,
	"acl-qos <2000-5999> rate-limit two-rate-policer cir <64-1048512> cbs <4-16384> pir <64-1048512> pbs <4-16384> conform-action set_dscp_value <0-63>  exceed-action set_dscp_value <0-63> violate-action (drop|copy-to-cpu|transmit) ",
	ACL_QOS_STR
	ACL_LIST_NUM_STR
	"rate-limit config\n"
	"rate-limit number(in unit of kbps)\n"
	"rate-limit burst(in unit of kbps)\n");

ALIAS(acl_qos_rate_limit,
	acl_qos_rate_limit_exceed_action_cmd,
	"acl-qos <2000-5999> rate-limit two-rate-policer cir <64-1048512> cbs <4-16384> pir <64-1048512> pbs <4-16384> conform-action set_dscp_value <0-63>  exceed-action (drop|copy-to-cpu|transmit) violate-action set_dscp_value <0-63> ",
	ACL_QOS_STR
	ACL_LIST_NUM_STR
	"rate-limit config\n"
	"rate-limit number(in unit of kbps)\n"
	"rate-limit burst(in unit of kbps)\n");

ALIAS(acl_qos_rate_limit,
	acl_qos_rate_limit_conform_action_set_dscp_cmd,
	"acl-qos <2000-5999> rate-limit two-rate-policer cir <64-1048512> cbs <4-16384> pir <64-1048512> pbs <4-16384> conform-action set_dscp_value <0-63>  exceed-action (drop|copy-to-cpu|transmit) violate-action (drop|copy-to-cpu|transmit) ",
	ACL_QOS_STR
	ACL_LIST_NUM_STR
	"rate-limit config\n"
	"rate-limit number(in unit of kbps)\n"
	"rate-limit burst(in unit of kbps)\n");

ALIAS(acl_qos_rate_limit,
	acl_qos_rate_limit_conform_action_cmd,
	"acl-qos <2000-5999> rate-limit two-rate-policer cir <64-1048512> cbs <4-16384> pir <64-1048512> pbs <4-16384> conform-action  (drop|copy-to-cpu|transmit)  exceed-action set_dscp_value <0-63> violate-action set_dscp_value <0-63> ",
	ACL_QOS_STR
	ACL_LIST_NUM_STR
	"rate-limit config\n"
	"rate-limit number(in unit of kbps)\n"
	"rate-limit burst(in unit of kbps)\n");

ALIAS(acl_qos_rate_limit,
	acl_qos_rate_limit_exceed_action_set_dscp_value_cmd,
	"acl-qos <2000-5999> rate-limit two-rate-policer cir <64-1048512> cbs <4-16384> pir <64-1048512> pbs <4-16384> conform-action (drop|copy-to-cpu|transmit)  exceed-action set_dscp_value <0-63> violate-action  (drop|copy-to-cpu|transmit) ",
	ACL_QOS_STR
	ACL_LIST_NUM_STR
	"rate-limit config\n"
	"rate-limit number(in unit of kbps)\n"
	"rate-limit burst(in unit of kbps)\n");

ALIAS(acl_qos_rate_limit,
	acl_qos_rate_limit_violate_action_set_dscp_value_cmd,
	"acl-qos <2000-5999> rate-limit two-rate-policer cir <64-1048512> cbs <4-16384> pir <64-1048512> pbs <4-16384> conform-action (drop|copy-to-cpu|transmit) exceed-action (drop|copy-to-cpu|transmit) violate-action set_dscp_value <0-63> ",
	ACL_QOS_STR
	ACL_LIST_NUM_STR
	"rate-limit config\n"
	"rate-limit number(in unit of kbps)\n"
	"rate-limit burst(in unit of kbps)\n");

ALIAS(acl_qos_rate_limit,
	acl_qos_rate_limit_conform_action_violate_action_set_dscp_value_cmd,
	"acl-qos <2000-5999> rate-limit two-rate-policer cir <64-1048512> cbs <4-16384> pir <64-1048512> pbs <4-16384> conform-action set_dscp_value <0-63>  exceed-action (drop|copy-to-cpu|transmit) violate-action set_dscp_value <0-63> ",
	ACL_QOS_STR
	ACL_LIST_NUM_STR
	"rate-limit config\n"
	"rate-limit number(in unit of kbps)\n"
	"rate-limit burst(in unit of kbps)\n");

DEFUN(acl_qos_cos,
	acl_qos_cos_cmd,
	"acl-qos <2000-5999> cos <0-7>",
	ACL_QOS_STR
	ACL_LIST_NUM_STR
	"Cos config\n"
	"Cos number\n")
{
	int i=0;
	int rv=0;
	int acl_id=0, usAcl_id=0;
	int usCos=0;
	unsigned int port=0;
	unsigned int portbitmap = 0;
	int rule_match_index=0;
	unsigned char install_flag=0;
	unsigned int install_mode=0;
	sw_acl_config_msg msg_snd;

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	
	if (ACL_ARGC_IS_TWO < argc){
		vty_out(vty, "  Error, the number of parameters is greater than %d %s", ACL_ARGC_IS_TWO, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
		
	if (ACL_ARGC_IS_TWO == argc 
		&& ((strlen(argv[0]) > MAX_ACL_STRING_LENGTH/8)
		||(strlen(argv[1]) > MAX_ACL_STRING_LENGTH/16))){
		vty_out(vty, "  Error, the length of parameters is large %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	PARSE_ACL_COMMAND_PARAMETER(argv[0]);
	usAcl_id = acl_id;
	
	if (usAcl_id > MAX_ACL_NUM_ID || MIN_ACL_NUM_ID > usAcl_id){
		vty_out(vty, "	ERROR, the ACL ID is illegal %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	usCos = atoi(argv[1]);
	msg_snd.acl_index = usAcl_id;
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	usAcl_id = msg_snd.rsv;
	if (usAcl_id != acl_id){
		vty_out(vty, " The ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	if(vty->node == GE_NODE)		
		port = geport_to_index(vty->env.ge_port_id);
#ifdef XGE_SUPPORT
	else if(vty->node == XGE_NODE)
		port = xgeport_to_index(vty->env.xge_port_id);
#endif
	else if(vty->node == GPON_OLT_NODE)
		port = ponport_to_index(vty->env.pon_port_id);
	else
		port = geport_to_index(vty->env.ge_port_id);

	for (i = 0; i < MAX_ACL_RULE_LIST; i++){  
		/*check rule exist*/
		msg_snd.rule_index = i+1;
		rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
		rule_match_index = msg_snd.rsv;

		if (ACL_RULE_INDEX_ORIG != rule_match_index){
			rv = bsp_switch_acl_check_rule_match_pointer(&msg_snd);
			if(FALSE != msg_snd.rsv)
				break;
		}	
	}
	
	if (i == MAX_ACL_RULE_LIST) { 
		/*if no rule exist of one acl, return*/
		vty_out(vty, "	Error, ACL %d no rule exist.%s", usAcl_id, VTY_NEWLINE);
		return CMD_SUCCESS;
	}


	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	for (i = 0; i < MAX_ACL_RULE_LIST; i++){  
		/*check rule action exist*/
		msg_snd.rule_index = i+1;
		rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
		rule_match_index = msg_snd.rsv;			
		if(ACL_RULE_INDEX_ORIG != rule_match_index){
			rv = bsp_switch_acl_check_rule_match_pointer(&msg_snd);
			if(FALSE != msg_snd.rsv){
				rv = bsp_switch_acl_rule_get_action_by_index(&msg_snd);
				if (ACL_RULE_ACTION_PERMIT == msg_snd.rsv)
					break;	  
			}
		}
			
	}
	
	if (i == MAX_ACL_RULE_LIST) { 
		/*if no rule exist of one acl, return*/
		vty_out(vty,"  Warning, Please set the rule action to permit.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index = usAcl_id;
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	install_flag = msg_snd.rsv;
	if (ALREADY_INSTALLED_ACL == install_flag) {
		rv = bsp_switch_acl_get_install_mode_by_index(&msg_snd);
		install_mode = msg_snd.rsv;
		if (ACL_QOS_COS_MODE != install_mode) {
			vty_out(vty, " This ACL had used for another mode,please choose another acl.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}

		msg_snd.acl_port = port;
		rv = bsp_switch_acl_get_install_port_bit_by_index(&msg_snd);
		if (!msg_snd.rsv) {
			vty_out(vty, " This acl qos had installed another port, please choose a new ACl.%s", VTY_NEWLINE);
			return (CMD_SUCCESS);
		}

		rv = bsp_switch_acl_get_qos_cos_by_index(&msg_snd);	
		if (rv) {
			vty_out(vty, " ACL qos cos get failed. (%d) %s", rv, VTY_NEWLINE);				
			return (CMD_SUCCESS);			
		}
		PRINT_LOG(PRINT_VAL, "msg_snd.rsv=%d", msg_snd.rsv);
		if(usCos == msg_snd.rsv){
			/*the acl had installed to this port and the COS hadn't changed*/
			vty_out(vty, " ACL has installed to this port and the COS hadn't changed. %s", VTY_NEWLINE);				
			return (CMD_SUCCESS);			
		}else{
			/*TODO: just reconfig the action and need to reinstall the acl*/		
			rv = bsp_switch_acl_reconfig_action(&msg_snd);
			if (rv) {
				vty_out(vty, " Reconfig cos failed.%s", VTY_NEWLINE);				
				return (CMD_SUCCESS);			
			}
		}
		 
	}else{	
//		portbitmap = 0;
//		portbitmap = SET_BIT(portbitmap, port); // klaus
//		PRINT_LOG(PRINT_VAL,"acl cos port = %d bitmap = 0x%x ", port, portbitmap);

		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
		msg_snd.acl_index 	= usAcl_id;
		msg_snd.acl_port	= port;//portbitmap;
		msg_snd.actionFlag	= ACL_QOS_COS_MODE;
		msg_snd.value0 		= usCos;
		msg_snd.value1 		= 0;			
		
		rv = bsp_switch_acl_user_install_entry_and_group(&msg_snd);
		if (rv) {
			vty_out(vty, " Acl-qos install failed.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	msg_snd.acl_index	= usAcl_id;
	msg_snd.rsv			= ACL_QOS_COS_MODE;
	rv = bsp_switch_acl_set_install_mode_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, " Acl-qos install mode set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	msg_snd.rsv			= usCos;
	rv = bsp_switch_acl_set_qos_cos_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, " Acl-qos cos set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	msg_snd.rsv			= ALREADY_INSTALLED_ACL;
	rv = bsp_switch_acl_set_installed_flag_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, " Acl-qos installed flag set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	msg_snd.acl_port	= port;
	rv = bsp_switch_acl_set_install_port_bit_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, " Acl-qos install port bit set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}


	return CMD_SUCCESS;
}


DEFUN(acl_qos_redirect,
	acl_qos_redirect_cmd,
	"acl-qos <2000-5999> redirect (ge | pon | xge) WORD",
	ACL_QOS_STR
	ACL_LIST_NUM_STR
	"redirect config\n"
    "GE port\n"
    "PON port\n"
    "XGE port\n"
    "Interface number,[x/y] x slot, y port pon:<1-16> ge:<1-4> xge:<1-2>\n")
{
	int i=0, rv=0;
	unsigned acl_id=0, usAcl_id=0;
	unsigned usRedirectPort=0;
	int rule_match_index=0;
	unsigned char flag=0;
	unsigned int portbitmap = 0;
	unsigned int install_mode=0;
	sw_acl_config_msg msg_snd;    
	unsigned int initPort=0, port=0;


	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	
	if((ACL_ARGC_IS_ONE == argc) 
		&& (strlen(argv[0])> MAX_ACL_STRING_LENGTH/8))
	{
		vty_out(vty, "  Error, the length of parameters is large %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
        
#if 0
	if(ACL_ARGC_IS_THTRR == argc 
		&& ((strlen(argv[0]) > MAX_ACL_STRING_LENGTH/8)
		|| (strlen(argv[1]) > MAX_ACL_STRING_LENGTH/8)))
	{
		vty_out(vty, "  Error, the length of parameters is large %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif

	PARSE_ACL_COMMAND_PARAMETER(argv[0]);
	usAcl_id = acl_id;
	if(usAcl_id > MAX_ACL_NUM_ID || MIN_ACL_NUM_ID > usAcl_id)
	{
		vty_out(vty, "  Error, the ACL ID is illegal %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

#if 0
	PARSE_ACL_COMMAND_PARAMETER(argv[1]);
	usRedirectSlot = acl_id;
	if(usRedirectSlot > MAX_ACL_QOS_REDIRECT_SLOT
		|| MIN_ACL_QOS_REDIRECT_SLOT> usRedirectSlot)
	{
		vty_out(vty, "  Error, the redirect port is illegal %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	PARSE_ACL_COMMAND_PARAMETER(argv[2]);
	usRedirectPort = acl_id;
	if(usRedirectPort > MAX_ACL_QOS_REDIRECT_PORT
		|| MIN_ACL_QOS_REDIRECT_PORT > usRedirectPort)
	{
		vty_out(vty, "  Error, the redirect port is illegal %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	usRedirect = usRedirectSlot<<8 |usRedirectPort;
	PRINT_LOG(PRINT_VAL, "usRedirect=0x%x usRedirectSlot=0x%x usRedirectPort=0x%x", usRedirect, usRedirectSlot, usRedirectPort);
#endif


	if(vty->node == GE_NODE)
		port = geport_to_index(vty->env.ge_port_id);
#ifdef XGE_SUPPORT
	else if(vty->node == XGE_NODE)
		port = xgeport_to_index(vty->env.xge_port_id);
#endif
	else if(vty->node == GPON_OLT_NODE)
		port = ponport_to_index(vty->env.pon_port_id);
	else
		port = geport_to_index(vty->env.ge_port_id);   


	initPort = atoi(argv[2]);

	//port: pon ~  ge ~ xge 
	if(0 == strcmp(argv[1], "pon") || 0 == strcmp(argv[1], "PON"))
	{
		if((initPort > SYS_PON_PORT_MAX)||(initPort < SYS_PON_PORT_MIN)){
			vty_out(vty,"  Error: PON port error!%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		usRedirectPort = initPort ;
	}
	else if(0 == strcmp(argv[1], "ge") || 0 == strcmp(argv[1], "GE"))
	{
		if((initPort > SYS_SW_GE_PORT_MAX)||(initPort < SYS_SW_GE_PORT_MIN)){
			vty_out(vty,"  Error: GE port error!%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		usRedirectPort = initPort + SYS_PON_PORT_MAX; 	
	}
	else
	{
		if((initPort > SYS_SW_XGE_PORT_MAX)||(initPort < SYS_SW_XGE_PORT_MIN)){
			vty_out(vty,"  Error: XGE port error!%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		usRedirectPort = initPort + SYS_PON_PORT_MAX + SYS_PON_PORT_MIN;
	}

    if(port == usRedirectPort)
    {
        vty_out(vty, "  Error: Can't Redirect to the port itself!%s", VTY_NEWLINE);
        return;
    }
    
	/*SWITCH_ACL_GET_ID*/
	msg_snd.acl_index = usAcl_id;
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	if(rv){
		vty_out(vty, "  ACL get failed. (%d) %s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  Warning, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}


	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index = usAcl_id;
	for (i = 0; i < MAX_ACL_RULE_LIST; i++) 		
	{
		/*check rule exist*/
		msg_snd.rule_index = i + 1;
		rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL rule get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		rule_match_index = msg_snd.rsv;
		if (ACL_RULE_INDEX_ORIG != rule_match_index){			
			rv = bsp_switch_acl_check_rule_match_pointer(&msg_snd);
			if(rv){
				vty_out(vty, "  ACL rule check match pointer failed. (%d) %s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			if(FALSE != msg_snd.rsv)
				break;

		}
	}
	
	if (i == MAX_ACL_RULE_LIST) { 
		/*if no rule exist of one acl, return*/
		vty_out(vty, "  ACL %d no rule exist.%s", usAcl_id, VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index = usAcl_id;

	for (i = 0; i < MAX_ACL_RULE_LIST; i++)  
	{
	
		/*check rule action exist*/
		msg_snd.rule_index = i + 1;
		rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL rule get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		rule_match_index = msg_snd.rsv;
		if (ACL_RULE_INDEX_ORIG != rule_match_index){
			rv = bsp_switch_acl_check_rule_match_pointer(&msg_snd);
			if(rv){
				vty_out(vty, "  ACL rule check match pointer failed. (%d) %s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			if(FALSE != msg_snd.rsv){
				rv = bsp_switch_acl_rule_get_action_by_index(&msg_snd);
				if(rv){
					vty_out(vty, "  ACL rule get action failed. (%d) %s", rv, VTY_NEWLINE);
					return CMD_SUCCESS;
				}
				if (ACL_RULE_ACTION_PERMIT == msg_snd.rsv)
					break;
			}
		}
	}
	
	if (i == MAX_ACL_RULE_LIST) { 
		/*if no rule exist of one acl, return*/
		vty_out(vty,"  Warning, Please set the rule action to permit.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	/**/
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	if(rv){
		vty_out(vty, "  ACL installed flag get failed. (%d) %s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	flag = msg_snd.rsv;
	
	if (ALREADY_INSTALLED_ACL == flag){
		
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
		msg_snd.acl_index = usAcl_id;
		rv = bsp_switch_acl_get_install_mode_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL isntall mode get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		install_mode = msg_snd.rsv;
		if (ACL_QOS_REDIRECT_MODE != install_mode){
			vty_out(vty, "  This ACl had used for other mdoe,please choose another.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}

		
		msg_snd.acl_port = port;
		rv = bsp_switch_acl_get_install_port_bit_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL install port bit get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		if(!msg_snd.rsv){
			vty_out(vty, "  This ACL qos had installed another port, please choose a new ACl.%s", VTY_NEWLINE);
			return (CMD_SUCCESS);
		}

		
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
		msg_snd.acl_index = usAcl_id;
		rv = bsp_switch_acl_get_qos_redirect_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL qos redirect get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		if (usRedirectPort == msg_snd.rsv){
			return (CMD_SUCCESS);			
		}else{
			msg_snd.acl_index = usAcl_id;
			rv = bsp_switch_acl_reconfig_redirect(&msg_snd);
			if (rv != 0) {
				vty_out(vty, "  ACL qos redirect reconfig failed.%s", VTY_NEWLINE);
				return (CMD_SUCCESS);
			}
		}
			
	}  else {		
		/* need to set the */ 
//		portbitmap = 0;
//		portbitmap = SET_BIT(portbitmap, port);
		
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
		msg_snd.acl_index 	= usAcl_id;
		msg_snd.acl_port	= port;//portbitmap;
		msg_snd.actionFlag	= ACL_QOS_REDIRECT_MODE;
		msg_snd.value0		= usRedirectPort;
		msg_snd.value1		= 0;
		rv = bsp_switch_acl_user_install_entry_and_group(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL install failed.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}		
	}


	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index	= usAcl_id;	
	msg_snd.rsv			= ACL_QOS_REDIRECT_MODE;
	rv = bsp_switch_acl_set_install_mode_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  ACL install mode set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index	= usAcl_id;	
	msg_snd.rsv 		= usRedirectPort;
	rv = bsp_switch_acl_set_qos_redirect_via_index(&msg_snd);
	if(rv){
		vty_out(vty, "  ACL set qos redirect failed. (%d) %s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	msg_snd.rsv = ALREADY_INSTALLED_ACL;
	rv = bsp_switch_acl_set_installed_flag_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  ACL install flag set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}	

	
	msg_snd.acl_port = port;
	rv = bsp_switch_acl_set_install_port_bit_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  ACL install port bit set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	return CMD_SUCCESS;
}

	
DEFUN(acl_qos_mirror,
	acl_qos_mirror_cmd,
	"acl-qos <2000-5999> mirror (ge | pon | xge) WORD",
	ACL_QOS_STR
	ACL_LIST_NUM_STR
	"mirror config\n"
    "GE port\n"
    "PON port\n"
    "XGE port\n"
    "Interface number,[x/y] x slot, y port pon:<1-16> ge:<1-4> xge:<1-2>\n")
{
	int i=0, rv=0;
	int acl_id=0, usAcl_id=0;
	int usMirrorSlot=0, usMirrorPort=0, usMirror=0;
	int rule_match_index=0;
	unsigned char flag=0;
	unsigned int port=0;
	unsigned int portbitmap = 0;
	unsigned int install_mode=0;
	sw_acl_config_msg msg_snd;
    unsigned int initPort=0;

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));


	if(ACL_ARGC_IS_THTRR < argc){
		vty_out(vty, "  Error, the number of parameters is greater than %d %s", ACL_ARGC_IS_TWO, VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	if((ACL_ARGC_IS_ONE == argc) && (strlen(argv[0])> MAX_ACL_STRING_LENGTH/8)){
		vty_out(vty, "  Error, the length of parameters is large %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#if 0
	if(ACL_ARGC_IS_TWO == argc 
		&& ((strlen(argv[0]) > MAX_ACL_STRING_LENGTH/8)
		|| (strlen(argv[1]) > MAX_ACL_STRING_LENGTH/8))){
		vty_out(vty, "  Error, the length of parameters is large %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
#endif

	PARSE_ACL_COMMAND_PARAMETER(argv[0])
	usAcl_id = acl_id;
	if(usAcl_id > MAX_ACL_NUM_ID || MIN_ACL_NUM_ID > usAcl_id){
		vty_out(vty, "  Error, the ACL ID is illegal %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

#if 0
	PARSE_ACL_COMMAND_PARAMETER(argv[1])
	usMirrorSlot = acl_id;
	if(usMirrorSlot > MAX_ACL_QOS_MIRROR_SLOT
		|| MIN_ACL_QOS_MIRROR_SLOT > usMirrorSlot){
		vty_out(vty, "  Error, the mirror slot is illegal %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	PARSE_ACL_COMMAND_PARAMETER(argv[2])
	usMirrorPort = acl_id;
	if(usMirrorPort > MAX_ACL_QOS_MIRROR_PORT
		|| MIN_ACL_QOS_MIRROR_PORT > usMirrorPort){
		vty_out(vty, "  Error, the mirror port is illegal %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	usMirror = usMirrorSlot<<8 |usMirrorPort;
		
	PRINT_LOG(PRINT_VAL, "usMirror=0x%x", usMirror);
#endif
	
	if(vty->node == GE_NODE)		
		port = geport_to_index(vty->env.ge_port_id);
#ifdef XGE_SUPPORT
	else if(vty->node == XGE_NODE)
		port = xgeport_to_index(vty->env.xge_port_id);
#endif
	else if(vty->node == GPON_OLT_NODE)
		port = ponport_to_index(vty->env.pon_port_id);
	else
		port = geport_to_index(vty->env.ge_port_id);

	initPort = atoi(argv[2]);

	//port: pon ~  ge ~ xge 
	if(0 == strcmp(argv[1], "pon") || 0 == strcmp(argv[1], "PON"))
	{
		if((initPort > SYS_PON_PORT_MAX)||(initPort < SYS_PON_PORT_MIN)){
			vty_out(vty,"  Error: PON port error!%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		usMirror = initPort ;
	}
	else if(0 == strcmp(argv[1], "ge") || 0 == strcmp(argv[1], "GE"))
	{
		if((initPort > SYS_SW_GE_PORT_MAX)||(initPort < SYS_SW_GE_PORT_MIN)){
			vty_out(vty,"  Error: GE port error!%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		usMirror = initPort + SYS_PON_PORT_MAX; 	
	}
	else
	{
		if((initPort > SYS_SW_XGE_PORT_MAX)||(initPort < SYS_SW_XGE_PORT_MIN)){
			vty_out(vty,"  Error: XGE port error!%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		usMirror = initPort + SYS_PON_PORT_MAX + SYS_PON_PORT_MIN;
	}

    if(port == usMirror)
    {
        vty_out(vty, "  Error: Can't Redirect to the port itself!%s", VTY_NEWLINE);
        return;
    }    

    
	/*SWITCH_ACL_GET_ID*/
	msg_snd.acl_index = usAcl_id;
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  The ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index = usAcl_id;
	for (i = 0; i < MAX_ACL_RULE_LIST; i++) 		
	{
		/*check rule exist*/
		msg_snd.rule_index = i + 1;
		rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL rule get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		rule_match_index = msg_snd.rsv;
		if (ACL_RULE_INDEX_ORIG != rule_match_index){			
			rv = bsp_switch_acl_check_rule_match_pointer(&msg_snd);
			if(rv){
				vty_out(vty, "  ACL rule check match pointer failed. (%d) %s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			if(FALSE != msg_snd.rsv)
				break;

		}
	}
	
	if (i == MAX_ACL_RULE_LIST) { 
		/*if no rule exist of one acl, return*/
		vty_out(vty, "  ACL %d no rule exist.%s", usAcl_id, VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index = usAcl_id;

	for (i = 0; i < MAX_ACL_RULE_LIST; i++)  
	{
	
		/*check rule action exist*/	
		msg_snd.rule_index = i + 1;
		rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL rule get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		rule_match_index = msg_snd.rsv;
		if (ACL_RULE_INDEX_ORIG != rule_match_index){
			rv = bsp_switch_acl_check_rule_match_pointer(&msg_snd);
			if(rv){
				vty_out(vty, "  ACL rule check match pointer failed. (%d) %s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			if(FALSE != msg_snd.rsv){
				rv = bsp_switch_acl_rule_get_action_by_index(&msg_snd);
				if(rv){
					vty_out(vty, "  ACL rule get action failed. (%d) %s", rv, VTY_NEWLINE);
					return CMD_SUCCESS;
				}
				if (ACL_RULE_ACTION_PERMIT == msg_snd.rsv)
					break;
			}
		}
	}
	
	if (i == MAX_ACL_RULE_LIST) { 
		/*if no rule exist of one acl, return*/
		vty_out(vty,"  Warning, Please set the rule action to permit.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	/**/
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	if(rv){
		vty_out(vty, "  ACL installed flag get failed. (%d) %s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	flag = msg_snd.rsv;
	
	if (ALREADY_INSTALLED_ACL == flag){
		
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
		msg_snd.acl_index = usAcl_id;
		rv = bsp_switch_acl_get_install_mode_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL isntall mode get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		install_mode = msg_snd.rsv;
        PRINT_LOG(PRINT_VAL, "install_mode = %d",install_mode);
		if (ACL_QOS_MIRROR_MODE != install_mode){
			vty_out(vty, "  This ACl had used for other mode,please choose another.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		msg_snd.acl_port = port;
		rv = bsp_switch_acl_get_install_port_bit_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL install port bit get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		if(!msg_snd.rsv){
			vty_out(vty, "  This ACL qos had installed another port, please choose a new ACl.%s", VTY_NEWLINE);
			return (CMD_SUCCESS);
		}

		
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
		msg_snd.acl_index = usAcl_id;
		rv = bsp_switch_acl_get_qos_mirror_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL qos mirror get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		if (usMirror == msg_snd.rsv){
			return CMD_SUCCESS;
		}else{
			msg_snd.acl_index = usAcl_id;
			rv = bsp_switch_acl_reconfig_mirror(&msg_snd);
			if (rv != 0) {
				vty_out(vty, "  ACL qos mirror reconfig failed.%s", VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}
			
	}  else {		
		/* need to set the */ 
//		portbitmap = 0;
//		portbitmap = SET_BIT(portbitmap, port);
		
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
		msg_snd.acl_index 	= usAcl_id;
		msg_snd.acl_port	= port;//portbitmap;
		msg_snd.actionFlag	= ACL_QOS_MIRROR_MODE;
		msg_snd.value0		= usMirror;
		msg_snd.value1		= 0;
		rv = bsp_switch_acl_user_install_entry_and_group(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL install failed.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}		
	}


	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index	= usAcl_id;	
	msg_snd.rsv = usMirror;
	rv = bsp_switch_acl_set_qos_mirror_via_index(&msg_snd);
	if(rv){
		vty_out(vty, "  ACL set qos mirror failed. (%d) %s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index	= usAcl_id;	
	msg_snd.rsv			= ACL_QOS_MIRROR_MODE;
	rv = bsp_switch_acl_set_install_mode_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  ACL install mode set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}	
	

	msg_snd.rsv = ALREADY_INSTALLED_ACL;
	rv = bsp_switch_acl_set_installed_flag_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  ACL install flag set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}	


	msg_snd.acl_port = port;
	rv = bsp_switch_acl_set_install_port_bit_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  ACL install port bit set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	return CMD_SUCCESS;
}
	

DEFUN(acl_qos_ipprecedence,
	acl_qos_ipprecedence_cmd,
	"acl-qos <2000-5999> ipprecedence <0-7>",
	ACL_QOS_STR
	ACL_LIST_NUM_STR
	"IpPrecedence config\n"
	"IpPrecedence number\n")
{
	int i=0, rv=0;
	unsigned short acl_id=0, usAcl_id=0;
	unsigned short usIpPrecedence=0;
	short int rule_match_index=0;
	unsigned char flag=0;
	unsigned int port=0;
	unsigned int portbitmap = 0;
	unsigned int install_mode=0;
	sw_acl_config_msg msg_snd;


	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	if(ACL_ARGC_IS_TWO < argc){
		vty_out(vty, "  Error, the number of parameters is greater than %d %s", ACL_ARGC_IS_TWO, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
		
	if((ACL_ARGC_IS_ONE == argc) && (strlen(argv[0])> MAX_ACL_STRING_LENGTH/8)){
		vty_out(vty, "  Error, the length of parameters is large %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	if(ACL_ARGC_IS_TWO == argc 
		&& ((strlen(argv[0]) > MAX_ACL_STRING_LENGTH/8)
		||(strlen(argv[1]) > MAX_ACL_STRING_LENGTH/32))){
		vty_out(vty, "  Error, the length of parameters is large %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	PARSE_ACL_COMMAND_PARAMETER(argv[0])
	usAcl_id = acl_id;
	if(usAcl_id > MAX_ACL_NUM_ID || MIN_ACL_NUM_ID > usAcl_id){
		vty_out(vty, "  Error, the ACL ID is illegal %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	

	PARSE_ACL_COMMAND_PARAMETER(argv[1])
	usIpPrecedence = acl_id;
	if(usIpPrecedence > MAX_ACL_QOS_IPPRECEDENCE){
		vty_out(vty, "  Error, The IpPrecedence is illegal %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	if(vty->node == GE_NODE)		
		port = geport_to_index(vty->env.ge_port_id);
#ifdef XGE_SUPPORT
	else if(vty->node == XGE_NODE)
		port = xgeport_to_index(vty->env.xge_port_id);
#endif
	else if(vty->node == GPON_OLT_NODE)
		port = ponport_to_index(vty->env.pon_port_id);
	else
		port = geport_to_index(vty->env.ge_port_id);

	PRINT_LOG(PRINT_VAL, "port=%d", port);
	/*SWITCH_ACL_GET_ID*/
	msg_snd.acl_index = usAcl_id;
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  The ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}


	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index = usAcl_id;
	for (i = 0; i < MAX_ACL_RULE_LIST; i++) 		
	{
		/*check rule exist*/
		msg_snd.rule_index = i + 1;
		rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL rule get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		rule_match_index = msg_snd.rsv;
		if (ACL_RULE_INDEX_ORIG != rule_match_index){			
			rv = bsp_switch_acl_check_rule_match_pointer(&msg_snd);
			if(rv){
				vty_out(vty, "  ACL rule check match pointer failed. (%d) %s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			if(FALSE != msg_snd.rsv)
				break;

		}
	}
	
	if (i == MAX_ACL_RULE_LIST) { 
		/*if no rule exist of one acl, return*/
		vty_out(vty, "  ACL %d no rule exist.%s", usAcl_id, VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index = usAcl_id;

	for (i = 0; i < MAX_ACL_RULE_LIST; i++)  
	{
	
		/*check rule action exist*/
	
		msg_snd.rule_index = i + 1;
		rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL rule get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		rule_match_index = msg_snd.rsv;
		if (ACL_RULE_INDEX_ORIG != rule_match_index){
			rv = bsp_switch_acl_check_rule_match_pointer(&msg_snd);
			if(rv){
				vty_out(vty, "  ACL rule check match pointer failed. (%d) %s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			if(FALSE != msg_snd.rsv){
				rv = bsp_switch_acl_rule_get_action_by_index(&msg_snd);
				if(rv){
					vty_out(vty, "  ACL rule get action failed. (%d) %s", rv, VTY_NEWLINE);
					return CMD_SUCCESS;
				}
				if (ACL_RULE_ACTION_PERMIT == msg_snd.rsv)
					break;
			}
		}
	}
	
	if (i == MAX_ACL_RULE_LIST) { 
		/*if no rule exist of one acl, return*/
		vty_out(vty,"  Warning, Please set the rule action to permit.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	/**/
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	if(rv){
		vty_out(vty, "  ACL installed flag get failed. (%d) %s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	flag = msg_snd.rsv;
	
	if (ALREADY_INSTALLED_ACL == flag){
		
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
		msg_snd.acl_index = usAcl_id;
		rv = bsp_switch_acl_get_install_mode_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL isntall mode get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		install_mode = msg_snd.rsv;
		if (ACL_QOS_IPPRE_MODE != install_mode){
			vty_out(vty, "  This ACl had used for other mode,please choose another.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}

		
		msg_snd.acl_port = port;
		rv = bsp_switch_acl_get_install_port_bit_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL install port bit get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		if(!msg_snd.rsv){
			vty_out(vty, "  This ACL qos had installed another port, please choose a new ACl.%s", VTY_NEWLINE);
			return (CMD_SUCCESS);
		}

		
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
		msg_snd.acl_index = usAcl_id;
		rv = bsp_switch_acl_get_qos_ipprecedence_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL qos ipprecedence get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		if (usIpPrecedence == msg_snd.rsv){
			return (CMD_SUCCESS);			
		}else{
			msg_snd.acl_index = usAcl_id;
			rv = bsp_switch_acl_reconfig_ippre(&msg_snd);
			if (rv != 0) {
				vty_out(vty, "  ACL qos ipprecedence reconfig failed.%s", VTY_NEWLINE);
				return (CMD_SUCCESS);
			}
		}
			
	}  else {		
		/* need to set the */ 
//		portbitmap = 0;
//		portbitmap = SET_BIT(portbitmap, port);		
//		PRINT_LOG(PRINT_VAL, "portbitmap=0x%x", portbitmap);

		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
		msg_snd.acl_index 	= usAcl_id;
		msg_snd.acl_port	= port;//portbitmap;
		msg_snd.actionFlag	= ACL_QOS_IPPRE_MODE;
		msg_snd.value0		= usIpPrecedence;
		msg_snd.value1		= 0;
		rv = bsp_switch_acl_user_install_entry_and_group(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL install failed.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}		
	}


	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index	= usAcl_id;	
	msg_snd.rsv = usIpPrecedence;
	rv = bsp_switch_acl_set_qos_ipprecedence_via_index(&msg_snd);
	if(rv){
		vty_out(vty, "  ACL set qos ipprecedence failed. (%d) %s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index	= usAcl_id;	
	msg_snd.rsv			= ACL_QOS_IPPRE_MODE;
	rv = bsp_switch_acl_set_install_mode_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  ACL install mode set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}	
	

	msg_snd.rsv = ALREADY_INSTALLED_ACL;
	rv = bsp_switch_acl_set_installed_flag_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  ACL install flag set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}	


	msg_snd.acl_port = port;
	rv = bsp_switch_acl_set_install_port_bit_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  ACL install port bit set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	return CMD_SUCCESS;
}



DEFUN(acl_qos_dscp,
	acl_qos_dscp_cmd,
	"acl-qos <2000-5999> dscp <0-63>",
	ACL_QOS_STR
	ACL_LIST_NUM_STR
	"dscp config\n"
	"dscp number\n")
{
	int i=0, rv=0;
	unsigned short acl_id=0, usAcl_id=0;
	unsigned short usDscp=0;
	short int rule_match_index=0;
	unsigned char flag=0;
	unsigned int port=0;
//	unsigned int portbitmap = 0;
	unsigned int install_mode=0;
	sw_acl_config_msg msg_snd;

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	if(ACL_ARGC_IS_TWO < argc){
		vty_out(vty, "  Error, the number of parameters is greater than %d %s", ACL_ARGC_IS_TWO, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
		
	if(ACL_ARGC_IS_TWO == argc 
		&& ((strlen(argv[0]) > MAX_ACL_STRING_LENGTH/8)
		||(strlen(argv[1]) > MAX_ACL_STRING_LENGTH/16))){
		vty_out(vty, "  Error, the length of parameters is large %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	PARSE_ACL_COMMAND_PARAMETER(argv[0])
	usAcl_id = acl_id;
	if(usAcl_id > MAX_ACL_NUM_ID || MIN_ACL_NUM_ID > usAcl_id)
	{
		vty_out(vty, "  Error, the ACL ID is illegal %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	

	PARSE_ACL_COMMAND_PARAMETER(argv[1])
	usDscp = acl_id;
	if(usDscp > MAX_RULE_DSCP_VALUE){
		vty_out(vty, "  Error, The dscp value is illegal %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	if(vty->node == GE_NODE)		
		port = geport_to_index(vty->env.ge_port_id);
#ifdef XGE_SUPPORT
	else if(vty->node == XGE_NODE)
		port = xgeport_to_index(vty->env.xge_port_id);
#endif
	else if(vty->node == GPON_OLT_NODE)
		port = ponport_to_index(vty->env.pon_port_id);
	else
		port = geport_to_index(vty->env.ge_port_id);

	
	PRINT_LOG(PRINT_VAL, "port=%d", port);
	/*SWITCH_ACL_GET_ID*/
	msg_snd.acl_index = usAcl_id;
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if(usAcl_id != acl_id){
		vty_out(vty, "  The ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index = usAcl_id;
	for (i = 0; i < MAX_ACL_RULE_LIST; i++) 		
	{
		/*check rule exist*/
		msg_snd.rule_index = i + 1;
		rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL rule get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		rule_match_index = msg_snd.rsv;
		if (ACL_RULE_INDEX_ORIG != rule_match_index){			
			rv = bsp_switch_acl_check_rule_match_pointer(&msg_snd);
			if(rv){
				vty_out(vty, "  ACL rule check match pointer failed. (%d) %s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			if(FALSE != msg_snd.rsv)
				break;

		}
	}
	
	if (i == MAX_ACL_RULE_LIST) { 
		/*if no rule exist of one acl, return*/
		vty_out(vty, "  ACL %d no rule exist.%s", usAcl_id, VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index = usAcl_id;

	for (i = 0; i < MAX_ACL_RULE_LIST; i++)  
	{
	
		/*check rule action exist*/
	
		msg_snd.rule_index = i + 1;
		rv = bsp_switch_acl_rule_get_id_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL rule get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		rule_match_index = msg_snd.rsv;
		if (ACL_RULE_INDEX_ORIG != rule_match_index){
			rv = bsp_switch_acl_check_rule_match_pointer(&msg_snd);
			if(rv){
				vty_out(vty, "  ACL rule check match pointer failed. (%d) %s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			if(FALSE != msg_snd.rsv){
				rv = bsp_switch_acl_rule_get_action_by_index(&msg_snd);
				if(rv){
					vty_out(vty, "  ACL rule get action failed. (%d) %s", rv, VTY_NEWLINE);
					return CMD_SUCCESS;
				}
				if (ACL_RULE_ACTION_PERMIT == msg_snd.rsv)
					break;
			}
		}
	}
	
	if (i == MAX_ACL_RULE_LIST) { 
		/*if no rule exist of one acl, return*/
		vty_out(vty,"  Warning, Please set the rule action to permit.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	/**/
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
	if(rv){
		vty_out(vty, "  ACL installed flag get failed. (%d) %s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	flag = msg_snd.rsv;
	
	if (ALREADY_INSTALLED_ACL == flag){
		
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
		msg_snd.acl_index = usAcl_id;
		rv = bsp_switch_acl_get_install_mode_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL isntall mode get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		install_mode = msg_snd.rsv;
        PRINT_LOG(PRINT_VAL, "install_mode = %d",install_mode);
		if (ACL_QOS_DSCP_MODE != install_mode){
			vty_out(vty, "  This ACl had used for other mode,please choose another.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}

		
		msg_snd.acl_port = port;
		rv = bsp_switch_acl_get_install_port_bit_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL install port bit get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		if(!msg_snd.rsv){
			vty_out(vty, "  This ACL qos had installed another port, please choose a new ACl.%s", VTY_NEWLINE);
			return (CMD_SUCCESS);
		}

		
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
		msg_snd.acl_index = usAcl_id;
		rv = bsp_switch_acl_get_qos_dscp_by_index(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL qos dscp get failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		
		if (usDscp == msg_snd.rsv){
			return (CMD_SUCCESS);			
		}else{
			msg_snd.acl_index = usAcl_id;
			rv = bsp_switch_acl_reconfig_dscp(&msg_snd);
			if (rv != 0) {
				vty_out(vty, "  ACL qos dscp reconfig failed.%s", VTY_NEWLINE);
				return (CMD_SUCCESS);
			}
		}
			
	}  else {		
		/* need to set the */ 
//		portbitmap = 0;
//		portbitmap = SET_BIT(portbitmap, port);
		
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
		msg_snd.acl_index 	= usAcl_id;
		msg_snd.acl_port	= port;//portbitmap;//modified by Vincent
		msg_snd.actionFlag	= ACL_QOS_DSCP_MODE;
		msg_snd.value0		= usDscp;
		msg_snd.value1		= 0;
		rv = bsp_switch_acl_user_install_entry_and_group(&msg_snd);
		if(rv){
			vty_out(vty, "  ACL install failed.%s", VTY_NEWLINE);
			return CMD_SUCCESS;
		}		
	}


	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index	= usAcl_id;	
	msg_snd.rsv 		= usDscp;
	rv = bsp_switch_acl_set_qos_dscp_via_index(&msg_snd);
	if(rv){
		vty_out(vty, "  ACL qos dscp set failed. (%d) %s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index	= usAcl_id;	
	msg_snd.rsv			= ACL_QOS_DSCP_MODE;
	rv = bsp_switch_acl_set_install_mode_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  ACL install mode set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}	
	

	msg_snd.rsv = ALREADY_INSTALLED_ACL;
	rv = bsp_switch_acl_set_installed_flag_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  ACL install flag set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	msg_snd.acl_port = port;
	rv = bsp_switch_acl_set_install_port_bit_via_index(&msg_snd);
	if (rv != 0) {
		vty_out(vty, "  ACL install port bit set failed.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	return CMD_SUCCESS;
}


DEFUN(no_acl_qos,
	no_acl_qos_cmd,
	"no acl-qos <2000-5999>",
	NO_STR
	ACL_QOS_STR
	ACL_LIST_NUM_STR)
{
	int i=0;
	int rv=0;
	unsigned short acl_id=0, usAcl_id=0;
	unsigned int port=0;
	unsigned int portbitmap = 0;
	short int	rule_match_index=0;
	unsigned char install_flag=0;
	unsigned int install_mode=0, port_install=0;
	sw_acl_config_msg msg_snd;

	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	PRINT_LOG(PRINT_VAL, "argc=%d", argc);
	if (ACL_ARGC_IS_TWO < argc){
		vty_out(vty, "	Error, the number of parameters is greater than %d %s", ACL_ARGC_IS_TWO, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
		
	if (ACL_ARGC_IS_TWO == argc 
		&& (strlen(argv[0]) > MAX_ACL_STRING_LENGTH/8)){
		vty_out(vty, "	Error, the length of parameters is large %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	PARSE_ACL_COMMAND_PARAMETER(argv[0]);
	usAcl_id = acl_id;
	if (usAcl_id > MAX_ACL_NUM_ID || MIN_ACL_NUM_ID > usAcl_id){
		vty_out(vty, "	Error, the ACL ID is illegal %s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	msg_snd.acl_index = usAcl_id;
	rv = bsp_switch_acl_get_id_by_index(&msg_snd);
	acl_id = msg_snd.rsv;
	if (usAcl_id != acl_id){
		vty_out(vty, "	Error, the ACL ID is non-existent.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}
		
	if(vty->node == GE_NODE)		
		port = geport_to_index(vty->env.ge_port_id);
#ifdef XGE_SUPPORT
	else if(vty->node == XGE_NODE)
		port = xgeport_to_index(vty->env.xge_port_id);
#endif
	else if(vty->node == GPON_OLT_NODE)
		port = ponport_to_index(vty->env.pon_port_id);
	else
		port = geport_to_index(vty->env.ge_port_id);
	rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);	
	if(rv){
		vty_out(vty, "	Error, ACL installed flag get failed. (%d)%s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	install_flag = msg_snd.rsv;
	if (ALREADY_INSTALLED_ACL == install_flag) {
		rv = bsp_switch_acl_get_install_mode_by_index(&msg_snd);
		if (rv){
			vty_out(vty, "	Error, ACL install mode get failed. (%d)%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		install_mode = msg_snd.rsv;
		if ((install_mode == ACL_QOS_COS_MODE) 
			|| (install_mode == ACL_QOS_RATELIMIT_MODE)
			|| (install_mode == ACL_QOS_OUTERVLAN_MODE)
			|| (install_mode == ACL_QOS_REDIRECT_MODE)
			|| (install_mode == ACL_QOS_MIRROR_MODE)
			|| (install_mode == ACL_QOS_IPPRE_MODE)
			|| (install_mode == ACL_QOS_DSCP_MODE)) {
			rv = bsp_switch_acl_get_install_port_num_by_index(&msg_snd);
			if (rv){
				vty_out(vty, "	Error, ACL install port num get failed. (%d)%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
			port_install = msg_snd.rsv; 			
			if (ORIGIN_PORT_INSTALL != port_install){
				msg_snd.acl_port = port;
				rv = bsp_switch_acl_get_install_port_bit_by_index(&msg_snd);
				if(rv){
					vty_out(vty, " There is no acl-qos cos installed to this port.%s", VTY_NEWLINE);
					return (CMD_SUCCESS);
				}
			}
			
			
			//rv = switch_acl_user_delete_entry_and_group(usAcl_id);
			rv = bsp_switch_acl_user_delete_entry_and_group(&msg_snd);
			if (rv) {
				vty_out(vty, " Acl cos before delete of install failed. (%d)%s", rv, VTY_NEWLINE);
				return CMD_SUCCESS;
			}
		}else {
			vty_out(vty, " There is no acl-qos installed to this port.%s", VTY_NEWLINE);
			return (CMD_SUCCESS);
		}
	}	else {
		vty_out(vty, " The ACL hadn't installed to this port.%s", VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	rv = bsp_switch_acl_get_install_mode_by_index(&msg_snd);
	if(rv){
		vty_out(vty, " Acl install mode get failed. (%d) %s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	
	install_mode = msg_snd.rsv;
	if (ACL_QOS_COS_MODE == install_mode){
		msg_snd.rsv = 0;
		rv = bsp_switch_acl_set_qos_cos_via_index(&msg_snd);
		if(rv){
			vty_out(vty, " Acl qos cos set failed. (%d) %s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else if(ACL_QOS_RATELIMIT_MODE == install_mode){
		msg_snd.value0 = 0;
		rv = bsp_switch_acl_set_ratelimit_rate_via_index(&msg_snd);
		if(rv){
			vty_out(vty, " Acl rate-limit rate set failed. (%d)%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
		msg_snd.value1 = 0;
		rv = bsp_switch_acl_set_ratelimit_burst_via_index(&msg_snd);
		if(rv){
			vty_out(vty, " Acl rate-limit burst set failed. (%d)%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else if(ACL_QOS_OUTERVLAN_MODE == install_mode){
		msg_snd.rsv = 0;
		rv = bsp_switch_acl_set_outervlan_via_index(&msg_snd);
		if(rv){
			vty_out(vty, " Acl outer vlan set failed. (%d)%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else if(ACL_QOS_REDIRECT_MODE == install_mode){
		msg_snd.rsv = 0;
		rv = bsp_switch_acl_set_qos_redirect_via_index(&msg_snd);
		if(rv){
			vty_out(vty, " Acl redirect set failed. (%d)%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else if(ACL_QOS_MIRROR_MODE == install_mode){
		msg_snd.rsv = 0;
		rv = bsp_switch_acl_set_qos_mirror_via_index(&msg_snd);
		if(rv){
			vty_out(vty, " Acl mirror set failed. (%d)%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else if(ACL_QOS_IPPRE_MODE == install_mode){
		msg_snd.rsv = 0;
		rv = bsp_switch_acl_set_qos_ipprecedence_via_index(&msg_snd);
		if(rv){
			vty_out(vty, " Acl ipprecedence set failed. (%d)%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else if(ACL_QOS_DSCP_MODE == install_mode){
		msg_snd.rsv = 0;
		rv = bsp_switch_acl_set_qos_dscp_via_index(&msg_snd);
		if(rv){
			vty_out(vty, " Acl dscp set failed. (%d)%s", rv, VTY_NEWLINE);
			return CMD_SUCCESS;
		}
	}else{

		/* now do nothing, can extend by later*/
	}

	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));	
	msg_snd.acl_index	= usAcl_id;
	msg_snd.rsv 		= ACL_INIT_MODE;
	rv = bsp_switch_acl_set_install_mode_via_index(&msg_snd);
	if(rv){
		vty_out(vty, " Acl install mode set failed. (%d)%s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	msg_snd.rsv 		= NO_INSTALLED_ACL;
	rv = bsp_switch_acl_set_installed_flag_via_index(&msg_snd);
	if(rv){
		vty_out(vty, " Acl installed flag set failed. (%d)%s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	msg_snd.rsv 		= ORIGIN_PORT_INSTALL;
	rv = bsp_switch_acl_set_install_port_num_via_index(&msg_snd);
	if(rv){
		vty_out(vty, " Acl install port num set failed. (%d)%s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}

	rv = bsp_switch_acl_clear_group_id(&msg_snd);
	if(rv){
		vty_out(vty, " Acl clear group failed. (%d)%s", rv, VTY_NEWLINE);
		return CMD_SUCCESS;
	}
	return CMD_SUCCESS;
}


DEFUN(show_acl_qos,
	show_acl_qos_cmd,
	"show acl-qos",
	SHOW_STR
	ACL_QOS_STR)
{
	int rv=0;
	unsigned int i=0, j=0, uiPortID=0, uiQosID=0;
	unsigned int port=0, port_bit=0;
	unsigned char flags = 0;
	unsigned char install_flag=0;
	unsigned int install_mode=0;
	unsigned int acl_qos_data=0;
	unsigned int rate=0;
	unsigned int burst=0;
	int shmid=0;

	acl_entry_t *acl_tmp = NULL;
	sw_acl_config_msg msg_snd;
	
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	if(vty->node == GE_NODE)		
		port = geport_to_index(vty->env.ge_port_id);
#ifdef XGE_SUPPORT
	else if(vty->node == XGE_NODE)
		port = xgeport_to_index(vty->env.xge_port_id);
#endif
	else if(vty->node == GPON_OLT_NODE)
		port = ponport_to_index(vty->env.pon_port_id);
	else
		port = geport_to_index(vty->env.ge_port_id);

	acl_tmp = (acl_entry_t *)get_share_memory(&shmid, (key_t)KEY_GET_ACL_ALL, MAX_ACL_NUM_ID*sizeof(acl_entry_t));	
	rv = bsp_switch_acl_qos_conf_show(&msg_snd);	
	if(rv != BCM_E_NONE)
		return CMD_SUCCESS;
	for (i = 0; i < MAX_ACL_USER_NUM_ID; i++) {
		msg_snd.acl_index = i+1;
		install_flag = acl_tmp[i].install_flag;
		if(ALREADY_INSTALLED_ACL == install_flag) { 		
			install_mode = acl_tmp[i].acl_install_mode; 
			port_bit = GET_BIT(acl_tmp[i].acl_port_install, port);				
			if(port_bit){
				switch(install_mode){
					case ACL_QOS_COS_MODE:
						flags = 1;
						vty_out(vty, " ACL %d install this port:%s", i + 1, VTY_NEWLINE);
						acl_qos_data = acl_tmp[i].acl_qos.acl_qos_cos;
						vty_out(vty, "	cos: %d %s", acl_qos_data, VTY_NEWLINE);
						break;
					case ACL_QOS_RATELIMIT_MODE:
						flags = 1;
						vty_out(vty, " ACL %d install this port:%s", i + 1, VTY_NEWLINE);
						rate = acl_tmp[i].RateLimit.rate;
						burst = acl_tmp[i].RateLimit.burst;
						vty_out(vty, "	limit rate : %d %s", rate, VTY_NEWLINE);
						vty_out(vty, "	burst: %d %s", burst, VTY_NEWLINE);
						break;
					case ACL_QOS_OUTERVLAN_MODE:
						flags = 1;
						vty_out(vty, " ACL %d install this port:%s", i + 1, VTY_NEWLINE);
						acl_qos_data = acl_tmp[i].vlanatt.vlanid;
						vty_out(vty, "	Outervlan ID : %d %s", acl_qos_data, VTY_NEWLINE);
						break;
					case ACL_QOS_REDIRECT_MODE:
						flags = 1;
						vty_out(vty, " ACL %d install this port:%s", i + 1, VTY_NEWLINE);
						acl_qos_data = acl_tmp[i].acl_qos.acl_qos_redirect;
						vty_out(vty, "	Redirect : 0x%x %s", acl_qos_data, VTY_NEWLINE);
						break;
					case ACL_QOS_IPPRE_MODE:
						flags = 1;
						vty_out(vty, " ACL %d install this port:%s", i + 1, VTY_NEWLINE);
						acl_qos_data = acl_tmp[i].acl_qos.acl_qos_mirror;
						vty_out(vty, "	Mirror : %d %s", acl_qos_data, VTY_NEWLINE);
						break;
					case ACL_QOS_MIRROR_MODE:
						flags = 1;
						vty_out(vty, " ACL %d install this port:%s", i + 1, VTY_NEWLINE);
						acl_qos_data = acl_tmp[i].acl_qos.acl_qos_ipprecedence;
						vty_out(vty, "	IPPrecedence : %d %s", acl_qos_data, VTY_NEWLINE);
						break;
					case ACL_QOS_DSCP_MODE:
						flags = 1;
						vty_out(vty, " ACL %d install this port:%s", i + 1, VTY_NEWLINE);
						acl_qos_data = acl_tmp[i].acl_qos.acl_qos_dscp;
						vty_out(vty, "	DSCP : %d %s", acl_qos_data, VTY_NEWLINE);
						break;
					default:
						break;
				}
			}
		}

	}  
	
#if 0
	for (i = 0; i < MAX_ACL_USER_NUM_ID; i++) {
		msg_snd.acl_index = i+1;
		rv = bsp_switch_acl_get_installed_flag_by_index(&msg_snd);
		if (rv) {
			vty_out(vty, "	ACL installed flag get failed. (%d) %s", rv, VTY_NEWLINE); 
			return CMD_SUCCESS;
		}
		
		install_flag = msg_snd.rsv;
		//PRINT_LOG(PRINT_VAL, "install_flag=%d", install_flag);
		if(ALREADY_INSTALLED_ACL == install_flag) {
			rv = bsp_switch_acl_get_install_mode_by_index(&msg_snd);
			if (rv) {
				vty_out(vty, "	ACL install mode get failed. (%d) %s", rv, VTY_NEWLINE); 
				return CMD_SUCCESS;
			}
			
			install_mode = msg_snd.rsv;
			
			msg_snd.acl_port = port;
			if(ACL_QOS_COS_MODE == install_mode){
				rv = bsp_switch_acl_get_install_port_bit_by_index(&msg_snd);
				if (rv) {
					vty_out(vty, "	ACL install port bit get failed. (%d) %s", rv, VTY_NEWLINE); 
					return CMD_SUCCESS;
				}
				
				if(msg_snd.rsv){
					flags = 1;
					vty_out(vty, " ACL %d install this port:%s", i + 1, VTY_NEWLINE);
					rv = bsp_switch_acl_get_qos_cos_by_index(&msg_snd);
					if(rv){
						vty_out(vty, "  ACL qos cos get failed. (%d) %s", rv, VTY_NEWLINE); 
						return CMD_SUCCESS;
					}
					vty_out(vty, "  cos: %d %s", msg_snd.rsv, VTY_NEWLINE);
				}
				continue;
			}
			
			if(ACL_QOS_RATELIMIT_MODE == install_mode){
				rv = bsp_switch_acl_get_install_port_bit_by_index(&msg_snd);
				if(rv){
					vty_out(vty, "  ACL install port bit get failed. (%d) %s", rv, VTY_NEWLINE); 
					return CMD_SUCCESS;
				}
				
				if(msg_snd.rsv){
					flags = 1;
					vty_out(vty, " ACL %d install this port:%s", i + 1, VTY_NEWLINE); 
					rv = bsp_switch_acl_get_ratelimit_rate_by_index(&msg_snd);
					if(rv){
						vty_out(vty, "  ACL rate-limit rate get failed. (%d) %s", rv, VTY_NEWLINE); 
						return CMD_SUCCESS;
					}
					vty_out(vty, "  limit rate : %d %s", msg_snd.value0, VTY_NEWLINE);
					rv = bsp_switch_acl_get_ratelimit_burst_by_index(&msg_snd);
					if(rv){
						vty_out(vty, "  ACL rate-limit burst get failed. (%d) %s", rv, VTY_NEWLINE); 
						return CMD_SUCCESS;
					}
					vty_out(vty, "  burst: %d %s", msg_snd.value1, VTY_NEWLINE);
				}
			}

			if(ACL_QOS_OUTERVLAN_MODE == install_mode){
				rv = bsp_switch_acl_get_install_port_bit_by_index(&msg_snd);
				if(rv){
					vty_out(vty, "  ACL install port bit get failed. (%d) %s", rv, VTY_NEWLINE); 
					return CMD_SUCCESS;
				}
				if (msg_snd.rsv) {
					flags = 1;
					vty_out(vty, " ACL %d install this port:%s", i + 1, VTY_NEWLINE); 
					rv = bsp_switch_acl_get_outervlan_by_index(&msg_snd);
					if(rv){
						vty_out(vty, " Acl outervlan get failed. (%d) %s", rv, VTY_NEWLINE); 
						return CMD_SUCCESS;
					}
					vty_out(vty, "  Outervlan ID : %d %s", msg_snd.rsv, VTY_NEWLINE);
				}
			}

			if (ACL_QOS_REDIRECT_MODE == install_mode){
				PRINT_LOG(PRINT_VAL, "install_mode=%d port=%d", install_mode, port);
				rv = bsp_switch_acl_get_install_port_bit_by_index(&msg_snd);
				if(rv){
					vty_out(vty, "  ACL install port bit get failed. (%d) %s", rv, VTY_NEWLINE); 
					return CMD_SUCCESS;
				}
				if(msg_snd.rsv){
					flags = 1;
					vty_out(vty, " ACL %d install this port:%s", i + 1, VTY_NEWLINE); 
					rv = bsp_switch_acl_get_qos_redirect_by_index(&msg_snd);
					if(rv){
						vty_out(vty, "	ACL qos redirect get failed. (%d) %s", rv, VTY_NEWLINE); 
						return CMD_SUCCESS;
					}
					vty_out(vty, "  Redirect : 0x%x %s", msg_snd.rsv, VTY_NEWLINE);
				}
			}

			if (ACL_QOS_MIRROR_MODE == install_mode){
				PRINT_LOG(PRINT_VAL, "install_mode=%d port=%d", install_mode, port);
				rv = bsp_switch_acl_get_install_port_bit_by_index(&msg_snd);
				if(rv){
					vty_out(vty, "  ACL install port bit get failed. (%d) %s", rv, VTY_NEWLINE); 
					return CMD_SUCCESS;
				}
				
				if(msg_snd.rsv){
					flags = 1;
					vty_out(vty, " ACL %d install this port:%s", i + 1, VTY_NEWLINE); 
					rv = bsp_switch_acl_get_qos_mirror_by_index(&msg_snd);
					if(rv){
						vty_out(vty, "  ACL qos mirror get failed. (%d) %s", rv, VTY_NEWLINE); 
						return CMD_SUCCESS;
					}
					vty_out(vty, "  Mirror : %d %s", msg_snd.rsv, VTY_NEWLINE);
				}
			}

			if (ACL_QOS_IPPRE_MODE == install_mode){
				rv = bsp_switch_acl_get_install_port_bit_by_index(&msg_snd);
				if(rv){
					vty_out(vty, "	ACL install port bit get failed. (%d) %s", rv, VTY_NEWLINE); 
					return CMD_SUCCESS;
				}
				
				if(msg_snd.rsv){
					flags = 1;
					vty_out(vty, " ACL %d install this port:%s", i + 1, VTY_NEWLINE); 
					rv = bsp_switch_acl_get_qos_ipprecedence_by_index(&msg_snd);
					if(rv){
						vty_out(vty, "	ACL qos ipprecedence get failed. (%d) %s", rv, VTY_NEWLINE); 
						return CMD_SUCCESS;
					}
					vty_out(vty, "  IPPrecedence : %d %s", msg_snd.rsv, VTY_NEWLINE);
				}
			}

			if (ACL_QOS_DSCP_MODE == install_mode){
				rv = bsp_switch_acl_get_install_port_bit_by_index(&msg_snd);
				if(rv){
					vty_out(vty, "	ACL install port bit get failed. (%d) %s", rv, VTY_NEWLINE); 
					return CMD_SUCCESS;
				}
				
				if(msg_snd.rsv){
					flags = 1;
					vty_out(vty, " ACL %d install this port:%s", i + 1, VTY_NEWLINE); 
					rv = bsp_switch_acl_get_qos_dscp_by_index(&msg_snd);
					if(rv){
						vty_out(vty, "	ACL qos dscp get failed. (%d) %s", rv, VTY_NEWLINE); 
						return CMD_SUCCESS;
					}
					vty_out(vty, "  DSCP : %d %s", msg_snd.rsv, VTY_NEWLINE);
				}
			}

		}
	}  
#endif

	if(flags == 0){
		vty_out(vty, "  There is no ACL installed to this port.%s", VTY_NEWLINE); 
	}

	share_memory_remove(acl_tmp);
	share_memory_delete(shmid);

	return CMD_SUCCESS;

}

int switch_acl_qos_config_write(struct vty *vty)
{
	
	int i=0, j=0, shmid_pk=0, shmid_qos=0;
	int rv = CMD_SUCCESS;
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
	struct acl_link_rule_eth_type_entry *pAclRuleEthType = NULL;
	struct acl_link_vlan_attribute	 *pAclRuleVlanAtt = NULL;
	char acl_buf[8] = {0};
	char acl_ipstr[16] = {0};
    char acl_src_ipstr[16] = {0};
    char acl_dst_ipstr[16] = {0};
	char acl_wild_ipstr[16] = {0};
    char acl_wild_src_ipstr[16] = {0};
    char acl_wild_dst_ipstr[16] = {0};
	char acl_macstr[6] = {0};
	char acl_macmaskstr[6] = {0};
        char violate[32] = {'\0'}, exceed[32] = {'\0'}, conform[32] = {'\0'}, command[512] = {'\0'};
	char acl_ippro=0;
	char install_flag=0, install_mode=0;
	unsigned int usRule_id=0;
	unsigned int acl_id=0, usAcl_id=0;
	unsigned int rule_match_index=0;
	int port=0, phy_port=0, port_idx=0, port_bit=0;
	unsigned int acl_qos_rate=0;
	unsigned int acl_qos_burst=0;
	unsigned int acl_qos_data=0;
    char wildCardMaskStr[16]={0};
    char wildCardMaskSrcStr[16] = {0};
    char wildCardMaskDstStr[16] = {0};

	acl_entry_t *acl_tmp = NULL;
	sw_acl_config_msg msg_snd;
	memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));
	acl_tmp = (acl_entry_t *)get_share_memory(&shmid_qos, (key_t)KEY_GET_ACL_ALL, MAX_ACL_NUM_ID*sizeof(acl_entry_t));
	if(!acl_tmp)
	{
		vty_out(vty, "![Error] GET_ACL_ALL!%s", VTY_NEWLINE);
		goto _DETACH_ACL;
	}
	rv = bsp_switch_acl_qos_conf_show(&msg_snd);	
	if(rv != BCM_E_NONE)
	{
		vty_out(vty, "![Error] acl_qos!%s", VTY_NEWLINE);
		goto _DETACH_ACL;
	}

	packet_filter_entry_t *acl_paf = NULL;
	sw_acl_config_msg msg_paf;
	memset(&msg_paf, 0x00, sizeof(sw_acl_config_msg));
	acl_paf = (packet_filter_entry_t *)get_share_memory(&shmid_pk, (key_t)KEY_GET_PACKET_FILTER_ALL, MAX_PACKET_FILTER_NUM*sizeof(packet_filter_entry_t));
	if(!acl_paf)
	{
		vty_out(vty, "![Error] GET_PACKET_FILTER_ALL!%s", VTY_NEWLINE);
		goto _DETACH_PACKET;
	}
	rv = bsp_switch_acl_packetfilter_conf_show(&msg_paf);	
	if(rv != BCM_E_NONE)
	{
		vty_out(vty, "![Error] GET_PACKET_FILTER_ALL!%s", VTY_NEWLINE);
		goto _DETACH_PACKET;
	}
	
	for(i = 0;i < MAX_ACL_NUM_ID; i++)
	{
		
		/*Create ACL XXXX*/
		if(acl_tmp[i].acl_id){			
			usAcl_id = i + 1;			
			vty_out(vty, " acl %d %s", acl_tmp[i].acl_id, VTY_NEWLINE);
			
			for(j = 0;j < MAX_ACL_RULE_LIST; j++){
				/*Create ACL rule XXXX*/
				rule_match_index = acl_tmp[i].acl_rule[j].acl_rule_match_index;
				if(rule_match_index){				
					usRule_id = j + 1;
					vty_out(vty, " rule %d %s", usRule_id, VTY_NEWLINE);
				
					/*config rule action*/
					if(acl_tmp[i].acl_rule[j].acl_rule_action == ACL_RULE_ACTION_PERMIT){				
						vty_out(vty, " rule %d action permit %s", usRule_id, VTY_NEWLINE);
					}else if(acl_tmp[i].acl_rule[j].acl_rule_action == ACL_RULE_ACTION_DENY){
						vty_out(vty, " rule %d action deny %s", usRule_id, VTY_NEWLINE);
					}

					/*config rule match*/
					if(rule_match_index != ACL_RULE_INDEX_ORIG){
						msg_snd.acl_index	= usAcl_id;
						msg_snd.rule_index	= usRule_id;
						switch(rule_match_index){
							case ACL_RULE_INDEX_BAS_SRC_IP:
								pAclRuleBase = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
								if(pAclRuleBase != NULL){
									sprintf(acl_ipstr, "%d.%d.%d.%d"
											, pAclRuleBase->rule_base_match_src_ip>>24 &0x000000ff
											, pAclRuleBase->rule_base_match_src_ip>>16 &0x000000ff
											, pAclRuleBase->rule_base_match_src_ip>>8 &0x000000ff
											, pAclRuleBase->rule_base_match_src_ip>>0 &0x000000ff);
									sprintf(acl_wild_ipstr, "%d.%d.%d.%d"
											, pAclRuleBase->rule_base_match_src_wild_ip>>24 &0x000000ff
											, pAclRuleBase->rule_base_match_src_wild_ip>>16 &0x000000ff
											, pAclRuleBase->rule_base_match_src_wild_ip>>8 &0x000000ff
											, pAclRuleBase->rule_base_match_src_wild_ip>>0 &0x000000ff);

                                    convertSubnetToWildcardString(acl_wild_ipstr, wildCardMaskStr);
									vty_out(vty, " rule %d match src-ip %s %s %s", usRule_id, acl_ipstr,wildCardMaskStr, VTY_NEWLINE);
								}
								break;
							case ACL_RULE_INDEX_ADV_TOS:
								pAclRuleTos = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
								if(pAclRuleTos != NULL){
									vty_out(vty, " rule %d match tos %d %s", usRule_id, pAclRuleTos->rule_adv_match_tos, VTY_NEWLINE);
								}
								break;
							case ACL_RULE_INDEX_ADV_SRC_PORT:
								pAclRuleSrcPort = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
								if(pAclRuleSrcPort != NULL){
									vty_out(vty, " rule %d match src-port %d %s", usRule_id, pAclRuleSrcPort->rule_adv_match_src_port_start, VTY_NEWLINE);
								}
								break;
							
							case ACL_RULE_INDEX_ADV_DST_PORT:
								pAclRuleDstPort = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
								if(pAclRuleDstPort != NULL){
									vty_out(vty, " rule %d match dst-port %d %s", usRule_id, pAclRuleDstPort->rule_adv_match_dst_port_start, VTY_NEWLINE);
								}
								break;
							case ACL_RULE_INDEX_ADV_SRC_IP:
								pAclRuleSrcIP = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
								if(pAclRuleSrcIP != NULL){
									sprintf(acl_ipstr, "%d.%d.%d.%d"
											, pAclRuleSrcIP->rule_adv_match_src_ip>>24 &0x000000ff
											, pAclRuleSrcIP->rule_adv_match_src_ip>>16 &0x000000ff
											, pAclRuleSrcIP->rule_adv_match_src_ip>>8 &0x000000ff
											, pAclRuleSrcIP->rule_adv_match_src_ip>>0 &0x000000ff);
									sprintf(acl_wild_ipstr, "%d.%d.%d.%d"
											, pAclRuleSrcIP->rule_adv_match_src_wild_ip>>24 &0x000000ff
											, pAclRuleSrcIP->rule_adv_match_src_wild_ip>>16 &0x000000ff
											, pAclRuleSrcIP->rule_adv_match_src_wild_ip>>8 &0x000000ff
											, pAclRuleSrcIP->rule_adv_match_src_wild_ip>>0 &0x000000ff);
                                    convertSubnetToWildcardString(acl_wild_ipstr, wildCardMaskStr);
									vty_out(vty, " rule %d match src-ip %s %s %s", usRule_id, acl_ipstr,wildCardMaskStr, VTY_NEWLINE);
								}
								break;
							case ACL_RULE_INDEX_ADV_DST_IP:
								pAclRuleDstIp = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
								if(pAclRuleDstIp != NULL){
									sprintf(acl_ipstr, "%d.%d.%d.%d"
											, pAclRuleDstIp->rule_adv_match_dst_ip>>24 &0x000000ff
											, pAclRuleDstIp->rule_adv_match_dst_ip>>16 &0x000000ff
											, pAclRuleDstIp->rule_adv_match_dst_ip>>8 &0x000000ff
											, pAclRuleDstIp->rule_adv_match_dst_ip>>0 &0x000000ff);
									sprintf(acl_wild_ipstr, "%d.%d.%d.%d"
											, pAclRuleDstIp->rule_adv_match_dst_wild_ip>>24 &0x000000ff
											, pAclRuleDstIp->rule_adv_match_dst_wild_ip>>16 &0x000000ff
											, pAclRuleDstIp->rule_adv_match_dst_wild_ip>>8 &0x000000ff
											, pAclRuleDstIp->rule_adv_match_dst_wild_ip>>0 &0x000000ff);
                                    convertSubnetToWildcardString(acl_wild_ipstr, wildCardMaskStr);
									vty_out(vty, " rule %d match dst-ip %s %s %s", usRule_id, acl_ipstr,wildCardMaskStr, VTY_NEWLINE);
								}
								break;
							case ACL_RULE_INDEX_ADV_IP_PROTOCOL:
								pAclRuleIpPro = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
								if(pAclRuleIpPro != NULL){
									acl_ippro = pAclRuleIpPro->rule_adv_match_ip_protocol;
									switch(acl_ippro){
										case IP_PROTOCOL_EGP:
											vty_out(vty," rule %d match ip-protocol egp %s", usRule_id, VTY_NEWLINE);
											break;
										case IP_PROTOCOL_ICMP:
											vty_out(vty," rule %d match ip-protocol icmp %s", usRule_id, VTY_NEWLINE);
											break;										
										case IP_PROTOCOL_IGMP:
											vty_out(vty," rule %d match ip-protocol igmp %s", usRule_id, VTY_NEWLINE);
											break;
										case IP_PROTOCOL_TCP:
											vty_out(vty," rule %d match ip-protocol tcp %s", usRule_id, VTY_NEWLINE);
											break;								
										case IP_PROTOCOL_UDP:
											vty_out(vty," rule %d match ip-protocol udp %s", usRule_id, VTY_NEWLINE);
											break;
										case IP_PROTOCOL_ICMPV6:
											vty_out(vty," rule %d match ip-protocol icmpv6 %s", usRule_id, VTY_NEWLINE);
											break;                                        
										default:
											vty_out(vty," rule %d match ip-protocol %d %s", usRule_id, acl_ippro, VTY_NEWLINE);
											break;
									}
								}
								break;
                            case ACL_RULE_INDEX_ADV_IP_PROTOCOL_IPADDR:                    
                                pAclRuleIpPro = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
                                if(pAclRuleIpPro != NULL){                          
                                    acl_ippro = pAclRuleIpPro->rule_adv_match_ip_protocol;
                                    switch(acl_ippro){                              
                                        case IP_PROTOCOL_EGP:                   

                                            if ((pAclRuleIpPro->src_ip != 0 || pAclRuleIpPro->src_ip_mask != 0) && 
                                                    (pAclRuleIpPro->dst_ip != 0 || pAclRuleIpPro->dst_ip_mask != 0)) {  
                                                sprintf(acl_src_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->src_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->src_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_src_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->src_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->src_ip_mask >> 0 & 0x000000ff);              
                                                convertSubnetToWildcardString(acl_wild_src_ipstr, wildCardMaskSrcStr);

                                                sprintf(acl_dst_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->dst_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->dst_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_dst_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->dst_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->dst_ip_mask >> 0 & 0x000000ff);              
                                                convertSubnetToWildcardString(acl_wild_dst_ipstr, wildCardMaskDstStr);

                                                vty_out(vty, " rule %d match ip-protocol egp src-ip %s %s dst-ip %s %s %s", 
                                                        usRule_id, acl_src_ipstr, wildCardMaskSrcStr, acl_dst_ipstr, wildCardMaskDstStr, VTY_NEWLINE);
                                            }                                                                       

                                            else if (pAclRuleIpPro->src_ip != 0 || pAclRuleIpPro->src_ip_mask != 0) {    
                                                sprintf(acl_src_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->src_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->src_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_src_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->src_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->src_ip_mask >> 0 & 0x000000ff);              

                                                convertSubnetToWildcardString(acl_wild_src_ipstr, wildCardMaskSrcStr);

                                                vty_out(vty, " rule %d match ip-protocol egp src-ip %s %s %s", usRule_id, acl_src_ipstr, wildCardMaskSrcStr, VTY_NEWLINE);
                                            }                                                                       

                                            else if (pAclRuleIpPro->dst_ip != 0 || pAclRuleIpPro->dst_ip_mask != 0) {
                                                sprintf(acl_dst_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->dst_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->dst_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_dst_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->dst_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->dst_ip_mask >> 0 & 0x000000ff);              

                                                convertSubnetToWildcardString(acl_wild_dst_ipstr, wildCardMaskDstStr);

                                                vty_out(vty, " rule %d match ip-protocol egp dst-ip %s %s %s", usRule_id, acl_dst_ipstr, wildCardMaskDstStr, VTY_NEWLINE);
                                            }
                                            break;                                  
                                        case IP_PROTOCOL_ICMP:                  
                                            if ((pAclRuleIpPro->src_ip != 0 ) && (pAclRuleIpPro->dst_ip != 0 )) {

                                                printf("Inside if\n");                                              
                                                printf("Source IP: %d.%d.%d.%d\n",                                  
                                                        pAclRuleIpPro->src_ip >> 24 & 0xFF, pAclRuleIpPro->src_ip >> 16 & 0xFF, 
                                                        pAclRuleIpPro->src_ip >> 8 & 0xFF, pAclRuleIpPro->src_ip & 0xFF);    

                                                printf("Destination IP: %d.%d.%d.%d\n",                                     
                                                        pAclRuleIpPro->dst_ip >> 24 & 0xFF, pAclRuleIpPro->dst_ip >> 16 & 0xFF, 
                                                        pAclRuleIpPro->dst_ip >> 8 & 0xFF, pAclRuleIpPro->dst_ip & 0xFF);    

                                                sprintf(acl_src_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->src_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->src_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_src_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->src_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->src_ip_mask >> 0 & 0x000000ff);              
                                                convertSubnetToWildcardString(acl_wild_src_ipstr, wildCardMaskSrcStr);

                                                sprintf(acl_dst_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->dst_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->dst_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_dst_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->dst_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->dst_ip_mask >> 0 & 0x000000ff);              
                                                convertSubnetToWildcardString(acl_wild_dst_ipstr, wildCardMaskDstStr);
                                                vty_out(vty, " Siva rule %d match ip-protocol icmp src-ip %s %s dst-ip %s %s %s", 
                                                        usRule_id, acl_src_ipstr, wildCardMaskSrcStr, acl_dst_ipstr, wildCardMaskDstStr, VTY_NEWLINE);
                                            }                                                                        
                                            else if (pAclRuleIpPro->src_ip != 0 || pAclRuleIpPro->src_ip_mask != 0) {    
                                                sprintf(acl_src_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->src_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->src_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_src_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->src_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->src_ip_mask >> 0 & 0x000000ff);              

                                                convertSubnetToWildcardString(acl_wild_src_ipstr, wildCardMaskSrcStr);

                                                vty_out(vty, " rule %d match ip-protocol icmp src-ip %s %s %s", usRule_id, acl_src_ipstr, wildCardMaskSrcStr, VTY_NEWLINE);
                                            }                                                                       

                                            else if (pAclRuleIpPro->dst_ip != 0 || pAclRuleIpPro->dst_ip_mask != 0) {
                                                sprintf(acl_dst_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->dst_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->dst_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_dst_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->dst_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->dst_ip_mask >> 0 & 0x000000ff);              

                                                convertSubnetToWildcardString(acl_wild_dst_ipstr, wildCardMaskDstStr);
                                                vty_out(vty, " rule %d match ip-protocol icmp dst-ip %s %s %s", usRule_id, acl_dst_ipstr, wildCardMaskDstStr, VTY_NEWLINE);
                                            }                                                                       

                                            break;                                      
                                        case IP_PROTOCOL_IGMP:                  

                                            if ((pAclRuleIpPro->src_ip != 0 || pAclRuleIpPro->src_ip_mask != 0) && 
                                                    (pAclRuleIpPro->dst_ip != 0 || pAclRuleIpPro->dst_ip_mask != 0)) {  
                                                sprintf(acl_src_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->src_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->src_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_src_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->src_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->src_ip_mask >> 0 & 0x000000ff);              
                                                convertSubnetToWildcardString(acl_wild_src_ipstr, wildCardMaskSrcStr);

                                                sprintf(acl_dst_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->dst_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->dst_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_dst_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->dst_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->dst_ip_mask >> 0 & 0x000000ff);              
                                                convertSubnetToWildcardString(acl_wild_dst_ipstr, wildCardMaskDstStr);

                                                vty_out(vty, " rule %d match ip-protocol igmp src-ip %s %s dst-ip %s %s %s", 
                                                        usRule_id, acl_src_ipstr, wildCardMaskSrcStr, acl_dst_ipstr, wildCardMaskDstStr, VTY_NEWLINE);                                                                     
                                            }
                                            else if (pAclRuleIpPro->src_ip != 0 || pAclRuleIpPro->src_ip_mask != 0) {    
                                                sprintf(acl_src_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->src_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->src_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_src_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->src_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->src_ip_mask >> 0 & 0x000000ff);              

                                                convertSubnetToWildcardString(acl_wild_src_ipstr, wildCardMaskSrcStr);

                                                vty_out(vty, " rule %d match ip-protocol igmp src-ip %s %s %s", usRule_id, acl_src_ipstr, wildCardMaskSrcStr, VTY_NEWLINE);
                                            }                                                                       

                                            else if (pAclRuleIpPro->dst_ip != 0 || pAclRuleIpPro->dst_ip_mask != 0) {
                                                sprintf(acl_dst_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->dst_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->dst_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_dst_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->dst_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->dst_ip_mask >> 0 & 0x000000ff);              

                                                convertSubnetToWildcardString(acl_wild_dst_ipstr, wildCardMaskDstStr);

                                                vty_out(vty, " rule %d match ip-protocol igmp dst-ip %s %s %s", usRule_id, acl_dst_ipstr, wildCardMaskDstStr, VTY_NEWLINE);
                                            }                                                                       
                                            break;
                                        case IP_PROTOCOL_TCP:                   

                                            if ((pAclRuleIpPro->src_ip != 0 || pAclRuleIpPro->src_ip_mask != 0) && 
                                                    (pAclRuleIpPro->dst_ip != 0 || pAclRuleIpPro->dst_ip_mask != 0)) {  
                                                sprintf(acl_src_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->src_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->src_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_src_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->src_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->src_ip_mask >> 0 & 0x000000ff);              
                                                convertSubnetToWildcardString(acl_wild_src_ipstr, wildCardMaskSrcStr);

                                                sprintf(acl_dst_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->dst_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->dst_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_dst_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->dst_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->dst_ip_mask >> 0 & 0x000000ff);              
                                                convertSubnetToWildcardString(acl_wild_dst_ipstr, wildCardMaskDstStr);

                                                vty_out(vty, " rule %d match ip-protocol tcp src-ip %s %s dst-ip %s %s %s", 
                                                        usRule_id, acl_src_ipstr, wildCardMaskSrcStr, acl_dst_ipstr, wildCardMaskDstStr, VTY_NEWLINE);
                                            }                                                                       

                                            else if (pAclRuleIpPro->src_ip != 0 || pAclRuleIpPro->src_ip_mask != 0) {    
                                                sprintf(acl_src_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->src_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->src_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_src_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->src_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->src_ip_mask >> 0 & 0x000000ff);              

                                                convertSubnetToWildcardString(acl_wild_src_ipstr, wildCardMaskSrcStr);

                                                vty_out(vty, " rule %d match ip-protocol tcp src-ip %s %s %s", usRule_id, acl_src_ipstr, wildCardMaskSrcStr, VTY_NEWLINE);
                                            }                                                                       

                                            else if (pAclRuleIpPro->dst_ip != 0 || pAclRuleIpPro->dst_ip_mask != 0) {
                                                sprintf(acl_dst_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->dst_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->dst_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_dst_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->dst_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->dst_ip_mask >> 0 & 0x000000ff);              

                                                convertSubnetToWildcardString(acl_wild_dst_ipstr, wildCardMaskDstStr);

                                                vty_out(vty, " rule %d match ip-protocol tcp dst-ip %s %s %s", usRule_id, acl_dst_ipstr, wildCardMaskDstStr, VTY_NEWLINE);
                                            }                                                                       
                                            break;
                                        case IP_PROTOCOL_UDP:                   

                                            if ((pAclRuleIpPro->src_ip != 0 || pAclRuleIpPro->src_ip_mask != 0) && 
                                                    (pAclRuleIpPro->dst_ip != 0 || pAclRuleIpPro->dst_ip_mask != 0)) {  
                                                sprintf(acl_src_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->src_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->src_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_src_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->src_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->src_ip_mask >> 0 & 0x000000ff);              
                                                convertSubnetToWildcardString(acl_wild_src_ipstr, wildCardMaskSrcStr);

                                                sprintf(acl_dst_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->dst_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->dst_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_dst_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->dst_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->dst_ip_mask >> 0 & 0x000000ff);              
                                                convertSubnetToWildcardString(acl_wild_dst_ipstr, wildCardMaskDstStr);

                                                vty_out(vty, " rule %d match ip-protocol udp src-ip %s %s dst-ip %s %s %s", 
                                                        usRule_id, acl_src_ipstr, wildCardMaskSrcStr, acl_dst_ipstr, wildCardMaskDstStr, VTY_NEWLINE);
                                            }
                                            else if (pAclRuleIpPro->src_ip != 0 || pAclRuleIpPro->src_ip_mask != 0) {    
                                                sprintf(acl_src_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->src_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->src_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_src_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->src_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->src_ip_mask >> 0 & 0x000000ff);              

                                                convertSubnetToWildcardString(acl_wild_src_ipstr, wildCardMaskSrcStr);

                                                vty_out(vty, " rule %d match ip-protocol udp src-ip %s %s %s", usRule_id, acl_src_ipstr, wildCardMaskSrcStr, VTY_NEWLINE);
                                            }                                                                       

                                            else if (pAclRuleIpPro->dst_ip != 0 || pAclRuleIpPro->dst_ip_mask != 0) {
                                                sprintf(acl_dst_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->dst_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->dst_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_dst_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->dst_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->dst_ip_mask >> 0 & 0x000000ff);              

                                                convertSubnetToWildcardString(acl_wild_dst_ipstr, wildCardMaskDstStr);

                                                vty_out(vty, " rule %d match ip-protocol udp dst-ip %s %s %s", usRule_id, acl_dst_ipstr, wildCardMaskDstStr, VTY_NEWLINE);                                                 
                                            }                                                                       
                                            break;
                                        case IP_PROTOCOL_ICMPV6:                

                                            if ((pAclRuleIpPro->src_ip != 0 || pAclRuleIpPro->src_ip_mask != 0) && 
                                                    (pAclRuleIpPro->dst_ip != 0 || pAclRuleIpPro->dst_ip_mask != 0)) {  
                                                sprintf(acl_src_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->src_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->src_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_src_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->src_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->src_ip_mask >> 0 & 0x000000ff);              
                                                convertSubnetToWildcardString(acl_wild_src_ipstr, wildCardMaskSrcStr);

                                                sprintf(acl_dst_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->dst_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->dst_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_dst_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->dst_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->dst_ip_mask >> 0 & 0x000000ff);              
                                                convertSubnetToWildcardString(acl_wild_dst_ipstr, wildCardMaskDstStr);

                                                vty_out(vty, " rule %d match ip-protocol icmpv6 src-ip %s %s dst-ip %s %s %s", 
                                                        usRule_id, acl_src_ipstr, wildCardMaskSrcStr, acl_dst_ipstr, wildCardMaskDstStr, VTY_NEWLINE);
                                            }
                                            else if (pAclRuleIpPro->src_ip != 0 || pAclRuleIpPro->src_ip_mask != 0) {    
                                                sprintf(acl_src_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->src_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->src_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->src_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_src_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->src_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->src_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->src_ip_mask >> 0 & 0x000000ff);              

                                                convertSubnetToWildcardString(acl_wild_src_ipstr, wildCardMaskSrcStr);

                                                vty_out(vty, " rule %d match ip-protocol icmpv6 src-ip %s %s %s", usRule_id, acl_src_ipstr, wildCardMaskSrcStr, VTY_NEWLINE);
                                            }                                                                       

                                            else if (pAclRuleIpPro->dst_ip != 0 || pAclRuleIpPro->dst_ip_mask != 0) {
                                                sprintf(acl_dst_ipstr, "%d.%d.%d.%d",                               
                                                        pAclRuleIpPro->dst_ip >> 24 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 16 & 0x000000ff,                   
                                                        pAclRuleIpPro->dst_ip >> 8 & 0x000000ff,                    
                                                        pAclRuleIpPro->dst_ip >> 0 & 0x000000ff);                   

                                                sprintf(acl_wild_dst_ipstr, "%d.%d.%d.%d",                          
                                                        pAclRuleIpPro->dst_ip_mask >> 24 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 16 & 0x000000ff,              
                                                        pAclRuleIpPro->dst_ip_mask >> 8 & 0x000000ff,               
                                                        pAclRuleIpPro->dst_ip_mask >> 0 & 0x000000ff);              

                                                convertSubnetToWildcardString(acl_wild_dst_ipstr, wildCardMaskDstStr);

                                                vty_out(vty, " rule %d match ip-protocol icmpv6 dst-ip %s %s %s", usRule_id, acl_dst_ipstr, wildCardMaskDstStr, VTY_NEWLINE);
                                            }                                                                       
                                            break;
                                        default:                                    
                                            vty_out(vty," rule %d match ip-protocol %d %s", usRule_id, acl_ippro, VTY_NEWLINE);
                                            break;                              
                                    }                                           
                                }                                               
                                break; 
                            case ACL_RULE_INDEX_ADV_IP_PROTOCOL_MACADDR:                    
                                pAclRuleIpPro = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
                                if(pAclRuleIpPro != NULL){                          
                                    acl_ippro = pAclRuleIpPro->rule_adv_match_ip_protocol;
                                    switch(acl_ippro){                              
                                        case IP_PROTOCOL_EGP:                   
                                            if (memcmp(pAclRuleIpPro->src_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0 && 
                                                    memcmp(pAclRuleIpPro->dst_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                                vty_out(vty, " rule %d match ip-protocol egp src-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x dst-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                        usRule_id,                                                  
                                                        pAclRuleIpPro->src_mac[0], pAclRuleIpPro->src_mac[1], pAclRuleIpPro->src_mac[2],
                                                        pAclRuleIpPro->src_mac[3], pAclRuleIpPro->src_mac[4], pAclRuleIpPro->src_mac[5],
                                                        pAclRuleIpPro->src_mac_mask[0], pAclRuleIpPro->src_mac_mask[1], pAclRuleIpPro->src_mac_mask[2],
                                                        pAclRuleIpPro->src_mac_mask[3], pAclRuleIpPro->src_mac_mask[4], pAclRuleIpPro->src_mac_mask[5],
                                                        pAclRuleIpPro->dst_mac[0], pAclRuleIpPro->dst_mac[1], pAclRuleIpPro->dst_mac[2],
                                                        pAclRuleIpPro->dst_mac[3], pAclRuleIpPro->dst_mac[4], pAclRuleIpPro->dst_mac[5],
                                                        pAclRuleIpPro->dst_mac_mask[0], pAclRuleIpPro->dst_mac_mask[1], pAclRuleIpPro->dst_mac_mask[2],
                                                        pAclRuleIpPro->dst_mac_mask[3], pAclRuleIpPro->dst_mac_mask[4], pAclRuleIpPro->dst_mac_mask[5],
                                                        VTY_NEWLINE);                                               
                                            }                                                                       
                                            else if (memcmp(pAclRuleIpPro->src_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                                vty_out(vty, " rule %d match ip-protocol egp src-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                        usRule_id,                                                  
                                                        pAclRuleIpPro->src_mac[0], pAclRuleIpPro->src_mac[1], pAclRuleIpPro->src_mac[2],
                                                        pAclRuleIpPro->src_mac[3], pAclRuleIpPro->src_mac[4], pAclRuleIpPro->src_mac[5],
                                                        pAclRuleIpPro->src_mac_mask[0], pAclRuleIpPro->src_mac_mask[1], pAclRuleIpPro->src_mac_mask[2],
                                                        pAclRuleIpPro->src_mac_mask[3], pAclRuleIpPro->src_mac_mask[4], pAclRuleIpPro->src_mac_mask[5],
                                                        VTY_NEWLINE);                                               
                                            }                                                                       
                                            else if (memcmp(pAclRuleIpPro->dst_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                                vty_out(vty, " rule %d match ip-protocol egp dst-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                        usRule_id,                                                  
                                                        pAclRuleIpPro->dst_mac[0], pAclRuleIpPro->dst_mac[1], pAclRuleIpPro->dst_mac[2],
                                                        pAclRuleIpPro->dst_mac[3], pAclRuleIpPro->dst_mac[4], pAclRuleIpPro->dst_mac[5],
                                                        pAclRuleIpPro->dst_mac_mask[0], pAclRuleIpPro->dst_mac_mask[1], pAclRuleIpPro->dst_mac_mask[2],
                                                        pAclRuleIpPro->dst_mac_mask[3], pAclRuleIpPro->dst_mac_mask[4], pAclRuleIpPro->dst_mac_mask[5],
                                                        VTY_NEWLINE);
                                            }                                                                       
                                            break;                                  
                                        case IP_PROTOCOL_ICMP:                  
                                            if (memcmp(pAclRuleIpPro->src_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0 && 
                                                    memcmp(pAclRuleIpPro->dst_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                                vty_out(vty, " rule %d match ip-protocol icmp src-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x dst-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                        usRule_id,                                                  
                                                        pAclRuleIpPro->src_mac[0], pAclRuleIpPro->src_mac[1], pAclRuleIpPro->src_mac[2],
                                                        pAclRuleIpPro->src_mac[3], pAclRuleIpPro->src_mac[4], pAclRuleIpPro->src_mac[5],
                                                        pAclRuleIpPro->src_mac_mask[0], pAclRuleIpPro->src_mac_mask[1], pAclRuleIpPro->src_mac_mask[2],
                                                        pAclRuleIpPro->src_mac_mask[3], pAclRuleIpPro->src_mac_mask[4], pAclRuleIpPro->src_mac_mask[5],
                                                        pAclRuleIpPro->dst_mac[0], pAclRuleIpPro->dst_mac[1], pAclRuleIpPro->dst_mac[2],
                                                        pAclRuleIpPro->dst_mac[3], pAclRuleIpPro->dst_mac[4], pAclRuleIpPro->dst_mac[5],
                                                        pAclRuleIpPro->dst_mac_mask[0], pAclRuleIpPro->dst_mac_mask[1], pAclRuleIpPro->dst_mac_mask[2],
                                                        pAclRuleIpPro->dst_mac_mask[3], pAclRuleIpPro->dst_mac_mask[4], pAclRuleIpPro->dst_mac_mask[5],
                                                        VTY_NEWLINE);                                               
                                            }                                                                       
                                            else if (memcmp(pAclRuleIpPro->src_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                                vty_out(vty, " rule %d match ip-protocol icmp src-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                        usRule_id,                                                  
                                                        pAclRuleIpPro->src_mac[0], pAclRuleIpPro->src_mac[1], pAclRuleIpPro->src_mac[2],
                                                        pAclRuleIpPro->src_mac[3], pAclRuleIpPro->src_mac[4], pAclRuleIpPro->src_mac[5],
                                                        pAclRuleIpPro->src_mac_mask[0], pAclRuleIpPro->src_mac_mask[1], pAclRuleIpPro->src_mac_mask[2],
                                                        pAclRuleIpPro->src_mac_mask[3], pAclRuleIpPro->src_mac_mask[4], pAclRuleIpPro->src_mac_mask[5],
                                                        VTY_NEWLINE);                                               
                                            }                                                                       
                                            else if (memcmp(pAclRuleIpPro->dst_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                                vty_out(vty, " rule %d match ip-protocol icmp dst-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                        usRule_id,                                                  
                                                        pAclRuleIpPro->dst_mac[0], pAclRuleIpPro->dst_mac[1], pAclRuleIpPro->dst_mac[2],
                                                        pAclRuleIpPro->dst_mac[3], pAclRuleIpPro->dst_mac[4], pAclRuleIpPro->dst_mac[5],
                                                        pAclRuleIpPro->dst_mac_mask[0], pAclRuleIpPro->dst_mac_mask[1], pAclRuleIpPro->dst_mac_mask[2],
                                                        pAclRuleIpPro->dst_mac_mask[3], pAclRuleIpPro->dst_mac_mask[4], pAclRuleIpPro->dst_mac_mask[5],
                                                        VTY_NEWLINE);                                               
                                            }                                                                       
                                            break;
                                        case IP_PROTOCOL_IGMP:                      
                                            if (memcmp(pAclRuleIpPro->src_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0 && 
                                                    memcmp(pAclRuleIpPro->dst_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                                vty_out(vty, " rule %d match ip-protocol igmp src-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x dst-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                        usRule_id,                                                  
                                                        pAclRuleIpPro->src_mac[0], pAclRuleIpPro->src_mac[1], pAclRuleIpPro->src_mac[2],
                                                        pAclRuleIpPro->src_mac[3], pAclRuleIpPro->src_mac[4], pAclRuleIpPro->src_mac[5],
                                                        pAclRuleIpPro->src_mac_mask[0], pAclRuleIpPro->src_mac_mask[1], pAclRuleIpPro->src_mac_mask[2],
                                                        pAclRuleIpPro->src_mac_mask[3], pAclRuleIpPro->src_mac_mask[4], pAclRuleIpPro->src_mac_mask[5],
                                                        pAclRuleIpPro->dst_mac[0], pAclRuleIpPro->dst_mac[1], pAclRuleIpPro->dst_mac[2],
                                                        pAclRuleIpPro->dst_mac[3], pAclRuleIpPro->dst_mac[4], pAclRuleIpPro->dst_mac[5],
                                                        pAclRuleIpPro->dst_mac_mask[0], pAclRuleIpPro->dst_mac_mask[1], pAclRuleIpPro->dst_mac_mask[2],
                                                        pAclRuleIpPro->dst_mac_mask[3], pAclRuleIpPro->dst_mac_mask[4], pAclRuleIpPro->dst_mac_mask[5],
                                                        VTY_NEWLINE);                                               
                                            }                                                                       
                                            else if (memcmp(pAclRuleIpPro->src_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                                vty_out(vty, " rule %d match ip-protocol igmp src-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                        usRule_id,                                                  
                                                        pAclRuleIpPro->src_mac[0], pAclRuleIpPro->src_mac[1], pAclRuleIpPro->src_mac[2],
                                                        pAclRuleIpPro->src_mac[3], pAclRuleIpPro->src_mac[4], pAclRuleIpPro->src_mac[5],
                                                        pAclRuleIpPro->src_mac_mask[0], pAclRuleIpPro->src_mac_mask[1], pAclRuleIpPro->src_mac_mask[2],
                                                        pAclRuleIpPro->src_mac_mask[3], pAclRuleIpPro->src_mac_mask[4], pAclRuleIpPro->src_mac_mask[5],
                                                        VTY_NEWLINE);                                               
                                            }                                                                       
                                            else if (memcmp(pAclRuleIpPro->dst_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                                vty_out(vty, " rule %d match ip-protocol igmp dst-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                        usRule_id,                                                  
                                                        pAclRuleIpPro->dst_mac[0], pAclRuleIpPro->dst_mac[1], pAclRuleIpPro->dst_mac[2],
                                                        pAclRuleIpPro->dst_mac[3], pAclRuleIpPro->dst_mac[4], pAclRuleIpPro->dst_mac[5],
                                                        pAclRuleIpPro->dst_mac_mask[0], pAclRuleIpPro->dst_mac_mask[1], pAclRuleIpPro->dst_mac_mask[2],
                                                        pAclRuleIpPro->dst_mac_mask[3], pAclRuleIpPro->dst_mac_mask[4], pAclRuleIpPro->dst_mac_mask[5],
                                                        VTY_NEWLINE);                                               
                                            }                                                                       

                                            break; 
                                        case IP_PROTOCOL_TCP:                       
                                            if (memcmp(pAclRuleIpPro->src_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0 && 
                                                    memcmp(pAclRuleIpPro->dst_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                                vty_out(vty, " rule %d match ip-protocol tcp src-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x dst-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                        usRule_id,                                                  
                                                        pAclRuleIpPro->src_mac[0], pAclRuleIpPro->src_mac[1], pAclRuleIpPro->src_mac[2],
                                                        pAclRuleIpPro->src_mac[3], pAclRuleIpPro->src_mac[4], pAclRuleIpPro->src_mac[5],
                                                        pAclRuleIpPro->src_mac_mask[0], pAclRuleIpPro->src_mac_mask[1], pAclRuleIpPro->src_mac_mask[2],
                                                        pAclRuleIpPro->src_mac_mask[3], pAclRuleIpPro->src_mac_mask[4], pAclRuleIpPro->src_mac_mask[5],
                                                        pAclRuleIpPro->dst_mac[0], pAclRuleIpPro->dst_mac[1], pAclRuleIpPro->dst_mac[2],
                                                        pAclRuleIpPro->dst_mac[3], pAclRuleIpPro->dst_mac[4], pAclRuleIpPro->dst_mac[5],
                                                        pAclRuleIpPro->dst_mac_mask[0], pAclRuleIpPro->dst_mac_mask[1], pAclRuleIpPro->dst_mac_mask[2],
                                                        pAclRuleIpPro->dst_mac_mask[3], pAclRuleIpPro->dst_mac_mask[4], pAclRuleIpPro->dst_mac_mask[5],
                                                        VTY_NEWLINE);                                               
                                            }                                                                       
                                            else if (memcmp(pAclRuleIpPro->src_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                                vty_out(vty, " rule %d match ip-protocol tcp src-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                        usRule_id,                                                  
                                                        pAclRuleIpPro->src_mac[0], pAclRuleIpPro->src_mac[1], pAclRuleIpPro->src_mac[2],
                                                        pAclRuleIpPro->src_mac[3], pAclRuleIpPro->src_mac[4], pAclRuleIpPro->src_mac[5],
                                                        pAclRuleIpPro->src_mac_mask[0], pAclRuleIpPro->src_mac_mask[1], pAclRuleIpPro->src_mac_mask[2],
                                                        pAclRuleIpPro->src_mac_mask[3], pAclRuleIpPro->src_mac_mask[4], pAclRuleIpPro->src_mac_mask[5],
                                                        VTY_NEWLINE);                                               
                                            }                                                                       
                                            else if (memcmp(pAclRuleIpPro->dst_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                                vty_out(vty, " rule %d match ip-protocol tcp dst-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                        usRule_id,                                                  
                                                        pAclRuleIpPro->dst_mac[0], pAclRuleIpPro->dst_mac[1], pAclRuleIpPro->dst_mac[2],
                                                        pAclRuleIpPro->dst_mac[3], pAclRuleIpPro->dst_mac[4], pAclRuleIpPro->dst_mac[5],
                                                        pAclRuleIpPro->dst_mac_mask[0], pAclRuleIpPro->dst_mac_mask[1], pAclRuleIpPro->dst_mac_mask[2],
                                                        pAclRuleIpPro->dst_mac_mask[3], pAclRuleIpPro->dst_mac_mask[4], pAclRuleIpPro->dst_mac_mask[5],
                                                        VTY_NEWLINE);                                               
                                            }                                                                       

                                            break;
                                        case IP_PROTOCOL_UDP:                       
                                            if (memcmp(pAclRuleIpPro->src_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0 && 
                                                    memcmp(pAclRuleIpPro->dst_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                                vty_out(vty, " rule %d match ip-protocol udp src-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x dst-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                        usRule_id,                                                  
                                                        pAclRuleIpPro->src_mac[0], pAclRuleIpPro->src_mac[1], pAclRuleIpPro->src_mac[2],
                                                        pAclRuleIpPro->src_mac[3], pAclRuleIpPro->src_mac[4], pAclRuleIpPro->src_mac[5],
                                                        pAclRuleIpPro->src_mac_mask[0], pAclRuleIpPro->src_mac_mask[1], pAclRuleIpPro->src_mac_mask[2],
                                                        pAclRuleIpPro->src_mac_mask[3], pAclRuleIpPro->src_mac_mask[4], pAclRuleIpPro->src_mac_mask[5],
                                                        pAclRuleIpPro->dst_mac[0], pAclRuleIpPro->dst_mac[1], pAclRuleIpPro->dst_mac[2],
                                                        pAclRuleIpPro->dst_mac[3], pAclRuleIpPro->dst_mac[4], pAclRuleIpPro->dst_mac[5],
                                                        pAclRuleIpPro->dst_mac_mask[0], pAclRuleIpPro->dst_mac_mask[1], pAclRuleIpPro->dst_mac_mask[2],
                                                        pAclRuleIpPro->dst_mac_mask[3], pAclRuleIpPro->dst_mac_mask[4], pAclRuleIpPro->dst_mac_mask[5],
                                                        VTY_NEWLINE);                                               
                                            }                                                                       
                                            else if (memcmp(pAclRuleIpPro->src_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                                vty_out(vty, " rule %d match ip-protocol udp src-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                        usRule_id,                                                  
                                                        pAclRuleIpPro->src_mac[0], pAclRuleIpPro->src_mac[1], pAclRuleIpPro->src_mac[2],
                                                        pAclRuleIpPro->src_mac[3], pAclRuleIpPro->src_mac[4], pAclRuleIpPro->src_mac[5],
                                                        pAclRuleIpPro->src_mac_mask[0], pAclRuleIpPro->src_mac_mask[1], pAclRuleIpPro->src_mac_mask[2],
                                                        pAclRuleIpPro->src_mac_mask[3], pAclRuleIpPro->src_mac_mask[4], pAclRuleIpPro->src_mac_mask[5],
                                                        VTY_NEWLINE);                                               
                                            }                                                                       
                                            else if (memcmp(pAclRuleIpPro->dst_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                                vty_out(vty, " rule %d match ip-protocol udp dst-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                        usRule_id,                                                  
                                                        pAclRuleIpPro->dst_mac[0], pAclRuleIpPro->dst_mac[1], pAclRuleIpPro->dst_mac[2],
                                                        pAclRuleIpPro->dst_mac[3], pAclRuleIpPro->dst_mac[4], pAclRuleIpPro->dst_mac[5],
                                                        pAclRuleIpPro->dst_mac_mask[0], pAclRuleIpPro->dst_mac_mask[1], pAclRuleIpPro->dst_mac_mask[2],
                                                        pAclRuleIpPro->dst_mac_mask[3], pAclRuleIpPro->dst_mac_mask[4], pAclRuleIpPro->dst_mac_mask[5],
                                                        VTY_NEWLINE);                                               
                                            }                                                                       

                                            break; 
                                        case IP_PROTOCOL_ICMPV6:                
                                            if (memcmp(pAclRuleIpPro->src_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0 && 
                                                    memcmp(pAclRuleIpPro->dst_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                                vty_out(vty, " rule %d match ip-protocol icmpv6 src-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x dst-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                        usRule_id,                                                  
                                                        pAclRuleIpPro->src_mac[0], pAclRuleIpPro->src_mac[1], pAclRuleIpPro->src_mac[2],
                                                        pAclRuleIpPro->src_mac[3], pAclRuleIpPro->src_mac[4], pAclRuleIpPro->src_mac[5],
                                                        pAclRuleIpPro->src_mac_mask[0], pAclRuleIpPro->src_mac_mask[1], pAclRuleIpPro->src_mac_mask[2],
                                                        pAclRuleIpPro->src_mac_mask[3], pAclRuleIpPro->src_mac_mask[4], pAclRuleIpPro->src_mac_mask[5],
                                                        pAclRuleIpPro->dst_mac[0], pAclRuleIpPro->dst_mac[1], pAclRuleIpPro->dst_mac[2],
                                                        pAclRuleIpPro->dst_mac[3], pAclRuleIpPro->dst_mac[4], pAclRuleIpPro->dst_mac[5],
                                                        pAclRuleIpPro->dst_mac_mask[0], pAclRuleIpPro->dst_mac_mask[1], pAclRuleIpPro->dst_mac_mask[2],
                                                        pAclRuleIpPro->dst_mac_mask[3], pAclRuleIpPro->dst_mac_mask[4], pAclRuleIpPro->dst_mac_mask[5],
                                                        VTY_NEWLINE);                                               
                                            }                                                                       
                                            else if (memcmp(pAclRuleIpPro->src_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                                vty_out(vty, " rule %d match ip-protocol icmpv6 src-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                        usRule_id,                                                  
                                                        pAclRuleIpPro->src_mac[0], pAclRuleIpPro->src_mac[1], pAclRuleIpPro->src_mac[2],
                                                        pAclRuleIpPro->src_mac[3], pAclRuleIpPro->src_mac[4], pAclRuleIpPro->src_mac[5],
                                                        pAclRuleIpPro->src_mac_mask[0], pAclRuleIpPro->src_mac_mask[1], pAclRuleIpPro->src_mac_mask[2],
                                                        pAclRuleIpPro->src_mac_mask[3], pAclRuleIpPro->src_mac_mask[4], pAclRuleIpPro->src_mac_mask[5],
                                                        VTY_NEWLINE);                                               
                                            }                                                                       
                                            else if (memcmp(pAclRuleIpPro->dst_mac, "\x00\x00\x00\x00\x00\x00", 6) != 0) {
                                                vty_out(vty, " rule %d match ip-protocol icmpv6 dst-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
                                                        usRule_id,                                                  
                                                        pAclRuleIpPro->dst_mac[0], pAclRuleIpPro->dst_mac[1], pAclRuleIpPro->dst_mac[2],
                                                        pAclRuleIpPro->dst_mac[3], pAclRuleIpPro->dst_mac[4], pAclRuleIpPro->dst_mac[5],
                                                        pAclRuleIpPro->dst_mac_mask[0], pAclRuleIpPro->dst_mac_mask[1], pAclRuleIpPro->dst_mac_mask[2],
                                                        pAclRuleIpPro->dst_mac_mask[3], pAclRuleIpPro->dst_mac_mask[4], pAclRuleIpPro->dst_mac_mask[5],
                                                        VTY_NEWLINE);                                               
                                            }                                                                       

                                            break; 
                                        default:                                    
                                            vty_out(vty," rule %d match ip-protocol %d %s", usRule_id, acl_ippro, VTY_NEWLINE);
                                            break;                              
                                    }                                           
                                } 
                                break;
							case ACL_RULE_INDEX_ADV_IP_PRECEDENCE:
								pAclRuleIpPreced = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
								vty_out(vty, " rule %d match ip-precedence %d %s", usRule_id, pAclRuleIpPreced->rule_adv_match_ip_precedence, VTY_NEWLINE);
								break;
							case ACL_RULE_INDEX_ADV_DSCP:
								pAclRuleDscp = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
								vty_out(vty, " rule %d match dscp %d %s", usRule_id, pAclRuleDscp->rule_adv_match_dscp, VTY_NEWLINE);
								break;
							case ACL_RULE_INDEX_LNK_VLAN:
								pAclRuleLinkVlan = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
								vty_out(vty, " rule %d match vlan %d %s", usRule_id, pAclRuleLinkVlan->rule_link_match_vlan_start, VTY_NEWLINE);
								break;
							case ACL_RULE_INDEX_LNK_SRC_MAC:
								pAclRuleLinkSrcMac = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;	
								vty_out(vty, " rule %d match src-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s", 
									usRule_id,					
									pAclRuleLinkSrcMac->rule_link_match_src_mac_addr[0],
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
									pAclRuleLinkSrcMac->rule_link_match_src_mac_mask[5],
									VTY_NEWLINE);						

								break;
							case ACL_RULE_INDEX_LNK_DST_MAC: 
								pAclRuleLinkDstMac = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;													
								vty_out(vty, " rule %d match dst-mac %02x:%02x:%02x:%02x:%02x:%02x %02x:%02x:%02x:%02x:%02x:%02x %s",
									usRule_id,					
									pAclRuleLinkDstMac->rule_link_match_dst_mac_addr[0],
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
								pAclRuleEthType = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
								vty_out(vty," rule %d match eth-type 0x%04x %s", usRule_id, pAclRuleEthType->rule_link_match_eth_type, VTY_NEWLINE);
								break;
										
							case ACL_RULE_INDEX_LNK_OUT_VLAN_ID:
								pAclRuleVlanAtt = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
								vty_out(vty," rule %d match outer-vlan-id %d %s", usRule_id, pAclRuleVlanAtt->vlanID, VTY_NEWLINE);						
								break;
								
							case ACL_RULE_INDEX_LNK_OUT_VLAN_PRI:
								pAclRuleVlanAtt = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
								vty_out(vty," rule %d match outer-vlan-pri %d %s", usRule_id, pAclRuleVlanAtt->vlanPri, VTY_NEWLINE);						

								break;
							case ACL_RULE_INDEX_LNK_INN_VLAN_ID:
								pAclRuleVlanAtt = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
								vty_out(vty," rule %d match inner-vlan-id %d %s", usRule_id, pAclRuleVlanAtt->vlanID, VTY_NEWLINE);					
								break;
								
							case ACL_RULE_INDEX_LNK_INN_VLAN_PRI:
								pAclRuleVlanAtt = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
								vty_out(vty," rule %d match inner-vlan-pri %d %s", usRule_id, pAclRuleVlanAtt->vlanPri, VTY_NEWLINE);
								break;														
							case ACL_RULE_INDEX_BAS_SRC_IP6:
								{
								acl_base_rule_src_ip6_entry_t *pAclRuleSrcIP6;
								unsigned char ip6_string[INET6_ADDRSTRLEN]={0};
							
								pAclRuleSrcIP6 = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
  								vty_out(vty," rule %d match src-ip6 %s %d %s", usRule_id
													, inet_ntop(AF_INET6,&pAclRuleSrcIP6->ip6_address, ip6_string, INET6_ADDRSTRLEN)
													, pAclRuleSrcIP6->prefix_len, VTY_NEWLINE);
								}
								break;
							case ACL_RULE_INDEX_ADV_SRC_IP6:
								{
								acl_adv_rule_src_ip6_entry_t *pAclRuleAdvSrcIP6;
								unsigned char ip6_string[INET6_ADDRSTRLEN]={0};
								
								pAclRuleAdvSrcIP6 = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
  								vty_out(vty," rule %d match src-ip6 %s %d %s", usRule_id
												, inet_ntop(AF_INET6,&pAclRuleAdvSrcIP6->ip6_address, ip6_string, INET6_ADDRSTRLEN)
												, pAclRuleAdvSrcIP6->prefix_len, VTY_NEWLINE);
								}
								break;	
							case ACL_RULE_INDEX_ADV_DST_IP6:
								{
								acl_adv_rule_dst_ip6_entry_t *pAclRuleDstIP6;
								unsigned char ip6_string[INET6_ADDRSTRLEN]={0};

								pAclRuleDstIP6 = acl_tmp[i].acl_rule[j].acl_rule_match_pointer;
  								vty_out(vty," rule %d match dst-ip6 %s %d %s", usRule_id
												, inet_ntop(AF_INET6,&pAclRuleDstIP6->ip6_address, ip6_string, INET6_ADDRSTRLEN)
												, pAclRuleDstIP6->prefix_len, VTY_NEWLINE);
								}
								break;
							default:
								break;
								
						}

						
					}
					
				}
				
			}

			vty_out(vty, "exit %s",VTY_NEWLINE);

		}

		/*Config ACL qos*/
		//#if 0
		memset(&msg_snd, 0x00, sizeof(sw_acl_config_msg));		
		usAcl_id = i + 1;			
		install_flag = acl_tmp[i].install_flag;
		if(ALREADY_INSTALLED_ACL == install_flag) {			
			install_mode = acl_tmp[i].acl_install_mode;
			for(port = SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MIN; port <= SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MAX; port++){
				port_bit = GET_BIT(acl_tmp[i].acl_port_install, port);
				if(port_bit && !acl_tmp[i].ruleMergeFlag){
					if(port <= SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX)
						vty_out(vty, " interface ge 0/%d %s", port-SYS_PON_PORT_MAX, VTY_NEWLINE); 
					else if(port <= SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX+SYS_SW_GE_PORT_MAX)
						vty_out(vty, " interface xge 0/%d %s", port-(SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX), VTY_NEWLINE);
					if(ACL_QOS_COS_MODE == install_mode){				
						acl_qos_data = acl_tmp[i].acl_qos.acl_qos_cos;
						if(acl_qos_data){
							vty_out(vty, "  acl-qos %d cos %d %s", usAcl_id, acl_qos_data, VTY_NEWLINE); 
						}
					}else if(ACL_QOS_RATELIMIT_MODE == install_mode){
						acl_qos_rate = acl_tmp[i].RateLimit.rate;
						acl_qos_burst = acl_tmp[i].RateLimit.burst;
                        if(0 <= acl_tmp[i].RateLimit.conform_dscp)
                        sprintf(conform,"set_dscp_value %d ",acl_tmp[i].RateLimit.conform_dscp);
                    if(0 <= acl_tmp[i].RateLimit.exceed_dscp)
                        sprintf(exceed,"set_dscp_value %d ",acl_tmp[i].RateLimit.exceed_dscp);
                    if(0 <= acl_tmp[i].RateLimit.violate_dscp)
                        sprintf(violate,"set_dscp_value %d ",acl_tmp[i].RateLimit.violate_dscp);
						if(acl_qos_rate && acl_qos_burst){
                            sprintf(command,"acl-qos %d rate-limit two-rate-policer cir  %d cbs %d pir %d pbs %d conform-action %s exceed-action %s violate-action %s", usAcl_id,acl_tmp[i].RateLimit.cir, acl_tmp[i].RateLimit.cbs,acl_tmp[i].RateLimit.pir,
                            acl_tmp[i].RateLimit.pbs,
                            acl_tmp[i].RateLimit.conform_action == DROP?"drop"
                            :acl_tmp[i].RateLimit.conform_action ==TRANSMIT?"transmit"
                           :acl_tmp[i].RateLimit.conform_action == COPY_TO_COPY?"copy-to-cpu":conform,
                            acl_tmp[i].RateLimit.exceed_action == DROP?"drop"
                            :acl_tmp[i].RateLimit.exceed_action ==TRANSMIT?"transmit"
                            :acl_tmp[i].RateLimit.exceed_action == COPY_TO_COPY?"copy-to-cpu":exceed,
                            acl_tmp[i].RateLimit.violate_action == DROP?"drop"
                            :acl_tmp[i].RateLimit.violate_action ==TRANSMIT?"transmit"
                            :acl_tmp[i].RateLimit.violate_action == COPY_TO_COPY?"copy-to-cpu":violate);
                vty_out(vty,"%s %s",command,VTY_NEWLINE);
						}
								
					}else if(ACL_QOS_OUTERVLAN_MODE == install_mode){
						acl_qos_data = acl_tmp[i].vlanatt.vlanid;
						if(acl_qos_data){
							vty_out(vty, "  acl-qos %d outer-vlan %d %s", usAcl_id, acl_qos_data, VTY_NEWLINE); 
						}
					
					}else if(ACL_QOS_REDIRECT_MODE == install_mode){
						acl_qos_data = acl_tmp[i].acl_qos.acl_qos_redirect;
						if(acl_qos_data){
							vty_out(vty, "  acl-qos %d redirect %d %d %s", usAcl_id, acl_qos_data>>8 & 0x00ff, acl_qos_data>>0 & 0x00ff, VTY_NEWLINE); 
						}
					}else if(ACL_QOS_MIRROR_MODE == install_mode){
						acl_qos_data = acl_tmp[i].acl_qos.acl_qos_mirror;
						if(acl_qos_data){
							vty_out(vty, "  acl-qos %d mirror %d %d %s", usAcl_id, acl_qos_data>>8 & 0x00ff, acl_qos_data>>0 & 0x00ff, VTY_NEWLINE); 
						}
						
					}else if(ACL_QOS_IPPRE_MODE == install_mode){
						acl_qos_data = acl_tmp[i].acl_qos.acl_qos_ipprecedence;
						if(acl_qos_data){
							vty_out(vty, "  acl-qos %d ipprecedence %d %s", usAcl_id, acl_qos_data, VTY_NEWLINE); 
						}
						
					}else if(ACL_QOS_DSCP_MODE == install_mode){
						acl_qos_data = acl_tmp[i].acl_qos.acl_qos_dscp;
						if(acl_qos_data){
							vty_out(vty, "  acl-qos %d dscp %d %s", usAcl_id, acl_qos_data, VTY_NEWLINE); 
						}
					}					
					else{						
						/*do nothing*/
												
					}

					
					vty_out(vty, "exit %s",VTY_NEWLINE);
				}

			}
		}
		//#endif
	}

	//interface
	int port_id = 0;
	int num;
	int tbl_bit;
	ForeachAllPort(port_id)
	{
		if(0 == acl_paf[port_id].packet_filter_acl_total)
			continue;
		
		if(port_id <= SYS_PON_PORT_MAX)
		{
			port = index_to_ponport(port_id);		
			vty_out(vty, "interface gpon-olt 0/%d %s", port, VTY_NEWLINE);
		}
		else if(port_id <= (SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX))
		{
			port = index_to_geport(port_id);
			vty_out(vty, "interface ge 0/%d %s", port, VTY_NEWLINE);
		}
		else if(port_id <= SYS_PORT_MAX)
		{
			port = index_to_xgeport(port_id);
			vty_out(vty, "interface xge 0/%d %s", port, VTY_NEWLINE);
		}
		else
		{
			continue;
		}

		num = 0;
		for(j = 0; j < (sizeof(unsigned int)*8); j++)
		{
			if(num >= acl_paf[port_id].packet_filter_acl_total)
				goto _out;

			for(i = 0; i < PACKET_FILTER_ARRAY_NUM; i++)
			{
				if(num >= acl_paf[port_id].packet_filter_acl_total)
					goto _out;
				tbl_bit = (GET_BIT(acl_paf[port_id].packet_filter_acl_table[i], j));
				if(tbl_bit != 0)
				{				
					acl_id = i * (sizeof(unsigned int)*8) + j;
					#if 0
					msg_paf.acl_index = acl_id;
					rv = bsp_switch_acl_get_rule_merge_state(&msg_paf);
					if(msg_paf.rsv)
						vty_out(vty, " packet-filter %d rulemerge enable %s", acl_id, VTY_NEWLINE); 
					else
						vty_out(vty, " packet-filter %d rulemerge disable %s", acl_id, VTY_NEWLINE);
					#else
					vty_out(vty, " packet-filter %d %s", acl_id, VTY_NEWLINE);
					#endif
					num++;
				}
			}
		}

	_out:
	
		vty_out(vty, "exit %s",VTY_NEWLINE);
	}


_DETACH_PACKET:
	share_memory_remove(acl_paf);
	share_memory_delete(shmid_pk);

_DETACH_ACL:
	share_memory_remove(acl_tmp);
	share_memory_delete(shmid_qos);
	
	return CMD_SUCCESS;
}

int switch_acl_packetfilter_config_write(struct vty *vty)
{
	int i, j, shmid;
	int port, tbl_bit;
	int acl_id;
	int rv=CMD_SUCCESS;
	unsigned int port_id;
	int num;

	return 0;
	
	packet_filter_entry_t *acl_paf = NULL;
	sw_acl_config_msg msg_paf;
	memset(&msg_paf, 0x00, sizeof(sw_acl_config_msg));
	acl_paf = (packet_filter_entry_t *)get_share_memory(&shmid, (key_t)KEY_GET_PACKET_FILTER_ALL, MAX_PACKET_FILTER_NUM*sizeof(packet_filter_entry_t));
	if(!acl_paf)
		return CMD_SUCCESS;
	
	rv = bsp_switch_acl_packetfilter_conf_show(&msg_paf);	
	if(rv != BCM_E_NONE)
		return CMD_SUCCESS;

	ForeachAllPort(port_id)
	{
		if(0 == acl_paf[port_id].packet_filter_acl_total)
			continue;
		
		if(port_id <= SYS_PON_PORT_MAX)
		{
			port = index_to_ponport(port_id);		
			vty_out(vty, "interface gpon-olt 0/%d %s", port, VTY_NEWLINE);
		}
		else if(port_id <= (SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX))
		{
			port = index_to_geport(port_id);
			vty_out(vty, "interface ge 0/%d %s", port, VTY_NEWLINE);
		}
		else if(port_id <= SYS_PORT_MAX)
		{
			port = index_to_xgeport(port_id);
			vty_out(vty, "interface xge 0/%d %s", port, VTY_NEWLINE);
		}
		else
		{
			continue;
		}

		num = 0;
		for(j = 0; j < (sizeof(unsigned int)*8); j++)
		{
			if(num >= acl_paf[port_id].packet_filter_acl_total)
				goto _out;

			for(i = 0; i < PACKET_FILTER_ARRAY_NUM; i++)
			{
				if(num >= acl_paf[port_id].packet_filter_acl_total)
					goto _out;
				tbl_bit = (GET_BIT(acl_paf[port_id].packet_filter_acl_table[i], j));
				if(tbl_bit != 0)
				{				
					acl_id = i * (sizeof(unsigned int)*8) + j;
					#if 0
					msg_paf.acl_index = acl_id;
					rv = bsp_switch_acl_get_rule_merge_state(&msg_paf);
					if(msg_paf.rsv)
						vty_out(vty, " packet-filter %d rulemerge enable %s", acl_id, VTY_NEWLINE); 
					else
						vty_out(vty, " packet-filter %d rulemerge disable %s", acl_id, VTY_NEWLINE);
					#else
					vty_out(vty, " packet-filter %d %s", acl_id, VTY_NEWLINE);
					#endif
					num++;
				}
			}
		}

	_out:
	
		vty_out(vty, "exit %s",VTY_NEWLINE);
	}

	share_memory_remove(acl_paf);
	share_memory_delete(shmid);
	
	return CMD_SUCCESS;
}

int switch_acl_config_write(struct vty *vty)
{

	vty_out(vty, "%s", VTY_NEWLINE);
	vty_out(vty, "! %s", VTY_NEWLINE);
	vty_out(vty, "![ACL configuration]%s", VTY_NEWLINE);
	vty_out(vty, "! %s", VTY_NEWLINE);
	
	switch_acl_qos_config_write(vty);
	//switch_acl_packetfilter_config_write(vty);
	
	vty_out(vty, "! %s", VTY_NEWLINE);
	return CMD_SUCCESS;
}

DEFUN (vty_acl_show_running_config_all,
    vty_acl_show_running_config_all_cmd,
    "show running-config acl",
    CMD_SHOW
    CMD_RUNNING_CONFIG_PROMPT
    CMD_ACL_CONFIG_PROMPT)
{

    switch_acl_config_write(vty);

    return CMD_SUCCESS;
}

void switch_acl_vty_init(void)
{

	install_element (DEBUG_NODE, &acl_init_cmd);	
	install_element (DEBUG_NODE, &acl_qset_add_cmd);	
	install_element (DEBUG_NODE, &acl_group_entry_create_cmd);
	install_element (DEBUG_NODE, &acl_group_entry_get_cmd);	
	install_element (DEBUG_NODE, &acl_group_entry_destroy_cmd);	 
	install_element (DEBUG_NODE, &acl_qual_add_cmd);	
	install_element (DEBUG_NODE, &acl_action_add_cmd);
	install_element (DEBUG_NODE, &acl_action_get_cmd);	
	install_element (DEBUG_NODE, &acl_install_cmd);
	install_element (DEBUG_NODE, &show_acl_field_cmd);

	/**ACL configuration**/
	install_element (CONFIG_NODE, &create_acl_listid_cmd);
	install_element (CONFIG_NODE, &delete_acl_listid_cmd);
	install_element (CONFIG_NODE, &delete_acl_all_listid_cmd);

	install_element (CONFIG_NODE, &show_acl_cmd);
	//	install_element (CONFIG_NODE, &show_acl_listid_cmd);

	//	install_element (CONFIG_NODE, &acl_rule_time_range_on_acl_node_cmd);
	//	install_element (CONFIG_ACL_BASE_NODE, 	&acl_rule_time_range_on_acl_node_cmd);
	//	install_element (CONFIG_ACL_ADV_NODE, 	&acl_rule_time_range_on_acl_node_cmd);
	//	install_element (CONFIG_ACL_LINK_NODE,	&acl_rule_time_range_on_acl_node_cmd);
	//	install_element (CONFIG_ACL_USER_NODE,	&acl_rule_time_range_on_acl_node_cmd);

	install_element (CONFIG_ACL_BASE_NODE,	&no_create_acl_rule_all_cmd);
	install_element (CONFIG_ACL_ADV_NODE,	&no_create_acl_rule_all_cmd);
	install_element (CONFIG_ACL_LINK_NODE,	&no_create_acl_rule_all_cmd);
	install_element (CONFIG_ACL_USER_NODE,	&no_create_acl_rule_all_cmd);

	/*2000-2999 base*/
	install_element (CONFIG_ACL_BASE_NODE, &acl_rule_match_src_ip_cmd);
	install_element (CONFIG_ACL_BASE_NODE, &acl_rule_match_src_ip6_cmd);
	/*3000-3999 adv*/
	install_element (CONFIG_ACL_ADV_NODE, &acl_rule_match_adv_tos_cmd);
	install_element (CONFIG_ACL_ADV_NODE, &acl_rule_match_adv_src_port_cmd);	
	install_element (CONFIG_ACL_ADV_NODE, &acl_rule_match_adv_dst_port_cmd);
	install_element (CONFIG_ACL_ADV_NODE, &acl_rule_match_adv_src_ip_cmd);
	install_element (CONFIG_ACL_ADV_NODE, &acl_rule_match_adv_dst_ip_cmd);
	install_element (CONFIG_ACL_ADV_NODE, &acl_rule_match_adv_src_ip6_cmd);/*added by Vincent*/
	install_element (CONFIG_ACL_ADV_NODE, &acl_rule_match_adv_dst_ip6_cmd);/*added by Vincent*/
	install_element (CONFIG_ACL_ADV_NODE, &acl_rule_match_adv_dscp_cmd);
	install_element (CONFIG_ACL_ADV_NODE, &acl_rule_match_adv_ip_protocol_cmd);
    install_element (CONFIG_ACL_ADV_NODE, &acl_rule_match_adv_ip_protocol_ipaddr_cmd);
    install_element (CONFIG_ACL_ADV_NODE, &acl_rule_match_adv_ip_protocol_src_ipaddr_cmd);
    install_element (CONFIG_ACL_ADV_NODE, &acl_rule_match_adv_ip_protocol_dst_ipaddr_cmd);
	install_element (CONFIG_ACL_ADV_NODE, &acl_rule_match_adv_ip_precedence_cmd);

	/*4000-4999 link*/	
	install_element (CONFIG_ACL_LINK_NODE, &acl_rule_match_outer_vlan_id_cmd);
	install_element (CONFIG_ACL_LINK_NODE, &acl_rule_match_outer_vlan_pri_cmd);
	install_element (CONFIG_ACL_LINK_NODE, &acl_rule_match_inner_vlan_id_cmd);
	install_element (CONFIG_ACL_LINK_NODE, &acl_rule_match_inner_vlan_pri_cmd);
	install_element (CONFIG_ACL_LINK_NODE, &acl_rule_match_src_link_vlan_cmd);
	install_element (CONFIG_ACL_LINK_NODE, &acl_rule_match_src_link_eth_type_cmd);
	install_element (CONFIG_ACL_LINK_NODE, &acl_rule_match_src_link_src_mac_cmd);
	install_element (CONFIG_ACL_LINK_NODE, &acl_rule_match_src_link_dst_mac_cmd);
    install_element (CONFIG_ACL_LINK_NODE, &acl_rule_match_adv_ip_protocol_macaddr_cmd);
    install_element (CONFIG_ACL_LINK_NODE, &acl_rule_match_adv_ip_protocol_src_macaddr_cmd);
    install_element (CONFIG_ACL_LINK_NODE, &acl_rule_match_adv_ip_protocol_dst_macaddr_cmd);

	/*5000-5999 user*/	   
	install_element (CONFIG_ACL_USER_NODE, &acl_rule_match_user_defined_cmd);/*added by Vincent*/


	install_element (CONFIG_ACL_BASE_NODE, &create_acl_rule_cmd);
	install_element (CONFIG_ACL_BASE_NODE, &no_create_acl_rule_cmd);
	install_element (CONFIG_ACL_BASE_NODE, &show_acl_cmd);
	install_element (CONFIG_ACL_BASE_NODE, &acl_rule_action_permit_or_deny_cmd);

	install_element (CONFIG_ACL_ADV_NODE, &create_acl_rule_cmd);
	install_element (CONFIG_ACL_ADV_NODE, &no_create_acl_rule_cmd);
	install_element (CONFIG_ACL_ADV_NODE, &show_acl_cmd);
	install_element (CONFIG_ACL_ADV_NODE, &acl_rule_action_permit_or_deny_cmd);

	install_element (CONFIG_ACL_LINK_NODE, &create_acl_rule_cmd);
	install_element (CONFIG_ACL_LINK_NODE, &no_create_acl_rule_cmd);
	install_element (CONFIG_ACL_LINK_NODE, &show_acl_cmd);
	install_element (CONFIG_ACL_LINK_NODE, &acl_rule_action_permit_or_deny_cmd);

	install_element (CONFIG_ACL_USER_NODE, &create_acl_rule_cmd);
	install_element (CONFIG_ACL_USER_NODE, &no_create_acl_rule_cmd);
	install_element (CONFIG_ACL_USER_NODE, &show_acl_cmd);
	install_element (CONFIG_ACL_USER_NODE, &acl_rule_action_permit_or_deny_cmd);


	install_element (GE_NODE, &acl_packet_filter_cmd_one);
	install_element (GE_MULTI_NODE, &acl_packet_filter_range_cmd_one);
	install_element (GE_NODE, &no_acl_packet_filter_cmd);
	install_element (GE_MULTI_NODE, &no_acl_packet_filter_range_cmd);
	//install_element (GE_NODE, &no_acl_packet_filter_all_cmd);
	install_element (GE_NODE, &show_acl_packet_filter_cmd);
	install_element (GE_MULTI_NODE, &show_acl_packet_filter_range_cmd);
#ifdef XGE_SUPPORT
	install_element (XGE_NODE, &acl_packet_filter_cmd_one);
	install_element (XGE_MULTI_NODE, &acl_packet_filter_range_cmd_one);
	install_element (XGE_NODE, &no_acl_packet_filter_cmd);
	install_element (XGE_MULTI_NODE, &no_acl_packet_filter_range_cmd);
	//install_element (XGE_NODE, &no_acl_packet_filter_all_cmd);
	install_element (XGE_NODE, &show_acl_packet_filter_cmd);
	install_element (XGE_MULTI_NODE, &show_acl_packet_filter_range_cmd);
#endif
	/*added by Vincent*/
	install_element (GPON_OLT_NODE, &acl_packet_filter_cmd_one);
	install_element (GPON_MULTI_NODE, &acl_packet_filter_range_cmd_one);
	install_element (GPON_OLT_NODE, &no_acl_packet_filter_cmd);
	install_element (GPON_MULTI_NODE, &no_acl_packet_filter_range_cmd);
	//	install_element (GPON_OLT_NODE, &no_acl_packet_filter_all_cmd);
	install_element (GPON_OLT_NODE, &show_acl_packet_filter_cmd);
	install_element (GPON_MULTI_NODE, &show_acl_packet_filter_range_cmd);

	//Added by Sriram@2023/4/25
	install_element (COMMON_NODE, &show_acl_field_cmd);
	install_element (COMMON_NODE, &show_acl_cmd);
	install_element (COMMON_NODE, &show_acl_packet_filter_cmd);

	install_element (GE_NODE,  &acl_qos_add_outervlan_cmd);
	install_element (GE_NODE,  &acl_qos_rate_limit_cmd);	
	install_element (GE_NODE,  &acl_qos_rate_limit_set_dscp_value_cmd);
	install_element (GE_NODE,  &acl_qos_rate_limit_violate_action_cmd);
	install_element (GE_NODE,  &acl_qos_rate_limit_exceed_action_cmd);
	install_element (GE_NODE,  &acl_qos_rate_limit_conform_action_set_dscp_cmd);
	install_element (GE_NODE,  &acl_qos_rate_limit_conform_action_cmd);
	install_element (GE_NODE,  &acl_qos_rate_limit_exceed_action_set_dscp_value_cmd);
	install_element (GE_NODE,  &acl_qos_rate_limit_violate_action_set_dscp_value_cmd);
	install_element (GE_NODE,  &acl_qos_rate_limit_conform_action_violate_action_set_dscp_value_cmd);
	install_element (GE_NODE,  &acl_qos_cos_cmd);
	install_element (GE_NODE,  &acl_qos_redirect_cmd);
	install_element (GE_NODE,  &acl_qos_mirror_cmd);
	//	install_element (GE_NODE,  &acl_qos_ipprecedence_cmd);//this is not support 
	install_element (GE_NODE,  &acl_qos_dscp_cmd);

	install_element (GE_NODE,  &no_acl_qos_cmd);
	install_element (GE_NODE,  &show_acl_qos_cmd);

#ifdef XGE_SUPPORT
	install_element (XGE_NODE,  &acl_qos_add_outervlan_cmd);
	install_element (XGE_NODE,  &acl_qos_cos_cmd);
	install_element (XGE_NODE,  &acl_qos_redirect_cmd);
	install_element (XGE_NODE,  &acl_qos_mirror_cmd);
	//	install_element (XGE_NODE,  &acl_qos_ipprecedence_cmd);//this is not support 
	install_element (XGE_NODE,  &acl_qos_dscp_cmd);

	install_element (XGE_NODE,  &no_acl_qos_cmd);
	install_element (XGE_NODE,  &show_acl_qos_cmd);	
#endif
	install_element (GPON_OLT_NODE,  &acl_qos_add_outervlan_cmd);
	install_element (GPON_OLT_NODE,  &acl_qos_cos_cmd);
	install_element (GPON_OLT_NODE,  &acl_qos_redirect_cmd);
	install_element (GPON_OLT_NODE,  &acl_qos_mirror_cmd);
	//	install_element (GPON_OLT_NODE,  &acl_qos_ipprecedence_cmd);//this is not support 
	install_element (GPON_OLT_NODE,  &acl_qos_dscp_cmd);

	install_element (GPON_OLT_NODE,  &no_acl_qos_cmd);
	install_element (GPON_OLT_NODE,  &show_acl_qos_cmd);	    
	install_element (ENABLE_NODE,  &vty_acl_show_running_config_all_cmd);
	install_element (CONFIG_NODE,  &vty_acl_show_running_config_all_cmd);
	install_element (CONFIG_ACL_BASE_NODE,  &vty_acl_show_running_config_all_cmd);
	install_element (CONFIG_ACL_ADV_NODE,  &vty_acl_show_running_config_all_cmd);
	install_element (CONFIG_ACL_LINK_NODE,  &vty_acl_show_running_config_all_cmd);
	install_element (CONFIG_ACL_USER_NODE,  &vty_acl_show_running_config_all_cmd);

}








