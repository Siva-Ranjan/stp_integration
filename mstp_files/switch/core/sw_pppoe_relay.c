/*
 * FileName:         -sw_igmp.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:          Date: 2018-03-20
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
#include <sw_pppoe_relay.h>
#include <time_stamp.h>
#include <pthread.h>
#include <err.h>


#include <port_parse.h>
#include <pon_config.h>

#include <bcm/policer.h>
#include <bcm/port.h>


static int pppoe_enabel_flag = DISABLE;
static int thread_flag = DISABLE;

pppoe_relay_conf pppoer_conf;
//pppoe_relay_self_conf   p_self_conf[SYS_PON_PORT_MAX];
pppoe_pkt_port_record port_record[PPPOE_RECORF_MAX_NUM];
static int port_record_num = 0;

//Add by sammy@2019/1/14
extern int TS_BSL_CLI_PRINTF_FLAG;



int sw_pppoe_relay_ctrl_able(int resp_mod, int cmd, char *data, int len)
{
        pppoe_relay_msg *msg = NULL;
        ipc_t rc = IPC_OK;
        int rv =0;
        bool flag = FALSE;

        bcm_field_qset_t qset;
        int unit = 0;
        bcm_field_group_t fp_group  = PPPOE_DEFAULT_ACL_GROUP;
        bcm_field_entry_t fp_entry  = PPPOE_DEFAULT_ACL_ENTRY;

        if(NULL == data){                  
        print_err("==>[Error] data = NULL!\n");        
        return IPC_ERROR;
        }   
        msg = (pppoe_relay_msg *)data;

        flag = (bool)msg->msg_data[0] ;

        if(pppoe_enabel_flag == flag){
        return IPC_OK;
        }

        if(ENABLE == flag){

        //fp qset add EtherType
        BCM_FIELD_QSET_INIT(qset);
        BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyEtherType);

        //fp group create 1
        rv = bcm_field_group_create(unit, qset, BCM_FIELD_GROUP_PRIO_ANY, &fp_group);
        if (rv != BCM_E_NONE){
            print_err("bcm_field_group_create(): %s (%d)", bcm_errmsg(rv), rv);
            return RT_ERR;
        }

        //fp entry create 1 1
        rv = bcm_field_entry_create(unit, fp_group, &fp_entry);    
        if (rv != BCM_E_NONE){
            print_err("bcm_field_entry_create(): %s (%d)", bcm_errmsg(rv), rv);
            return RT_ERR;
        }
        
        //fp qual 1 EtherType 0x8863 0xffff
        rv = bcm_field_qualify_EtherType(unit, PPPOE_DEFAULT_ACL_ENTRY, 
                                    PPPOE_DEFAULT_ETH_TYPE, PPPOE_DEFAULT_ETH_TYPE_MSK);
        if (rv != BCM_E_NONE){
            print_err("bcm_field_qualify_EtherType(): %s (%d)", bcm_errmsg(rv), rv);
            return RT_ERR;
        }

        //fp action add 1 ToCpu 0 0
        rv = bcm_field_action_add(unit, PPPOE_DEFAULT_ACL_ENTRY, bcmFieldActionTimeStampToCpu, 0, 0);    
        if (rv != BCM_E_NONE){
            print_err("bcm_field_action_add(): %s (%d)", bcm_errmsg(rv), rv);
            return RT_ERR;
        }

        //fp install 1
        rv = bcm_field_entry_install(unit, PPPOE_DEFAULT_ACL_ENTRY); 
        if (rv != BCM_E_NONE){
            print_err("bcm_field_entry_install(): %s (%d)", bcm_errmsg(rv), rv);
            return RT_ERR;
        }
        
        pppoe_enabel_flag = ENABLE;
        
    }else{
        rv = bcm_field_action_delete(unit, PPPOE_DEFAULT_ACL_ENTRY, bcmFieldActionCopyToCpu, 0, 0);    
        if (rv != BCM_E_NONE){
            print_err("bcm_field_action_delete(): %s (%d)", bcm_errmsg(rv), rv);
            return RT_ERR;
        }
        
        rv = bcm_field_entry_remove(unit, PPPOE_DEFAULT_ACL_ENTRY);
        if (rv != BCM_E_NONE){
            print_err("bcm_field_entry_remove(): %s (%d)", bcm_errmsg(rv), rv);
            return RT_ERR;
        }

        rv = bcm_field_entry_destroy(unit, PPPOE_DEFAULT_ACL_ENTRY);
        if (rv != BCM_E_NONE){
            print_err("bcm_field_entry_destroy(): %s (%d)", bcm_errmsg(rv), rv);
            return RT_ERR;
        }

        rv = bcm_field_group_remove(unit, PPPOE_DEFAULT_ACL_GROUP);    
        if (rv != BCM_E_NONE){
            print_err("bcm_field_group_remove(): %s (%d)", bcm_errmsg(rv), rv);
            return RT_ERR;
        }

        rv = bcm_field_group_destroy(unit, PPPOE_DEFAULT_ACL_GROUP); 
        if (rv != BCM_E_NONE){
            print_err("bcm_field_group_destroy(): %s (%d)", bcm_errmsg(rv), rv);
            return RT_ERR;
        }

        pppoe_enabel_flag = DISABLE;
    }
   

    return rc;
    
}

int pppoe_relay_set_type(int         type){

    if(PPPOE_RELAY_TYPE_STANDARD == type){        
        pppoer_conf.p_type = PPPOE_RELAY_TYPE_STANDARD;
    }else if(PPPOE_RELAY_TYPE_HUAWEI == type){
        pppoer_conf.p_type = PPPOE_RELAY_TYPE_HUAWEI;
    }else if(PPPOE_RELAY_TYPE_SELF == type){
        pppoer_conf.p_type = PPPOE_RELAY_TYPE_SELF;
    }else{
        return FALSE;
    }
    return TRUE;
}

int pppoe_relay_set_format(int          format){

    if(PPPOE_RELAY_FORMAT_BIN == format){        
        pppoer_conf.p_format = PPPOE_RELAY_FORMAT_BIN;
    }else if(PPPOE_RELAY_FORMAT_ASCII == format){
        pppoer_conf.p_format = PPPOE_RELAY_FORMAT_ASCII;
    }else{
        return FALSE;
    }
    return TRUE;
}

int pppoe_relay_set_delimiter(int           delimiter){

    if(PPPOE_RELAY_DELIMITER_COLON == delimiter){        
        pppoer_conf.p_delimiter = PPPOE_RELAY_DELIMITER_COLON;
    }else if(PPPOE_RELAY_DELIMITER_DOT == delimiter){
        pppoer_conf.p_delimiter = PPPOE_RELAY_DELIMITER_DOT;
    }else if(PPPOE_RELAY_DELIMITER_SLASH == delimiter){
        pppoer_conf.p_delimiter = PPPOE_RELAY_DELIMITER_SLASH;
    }else if(PPPOE_RELAY_DELIMITER_SPACE == delimiter){
        pppoer_conf.p_delimiter = PPPOE_RELAY_DELIMITER_SPACE;
    }else{
        return FALSE;
    }
    return TRUE;
}



int sw_pppoe_relay_set_conf(int resp_mod, int cmd, char *data, int len)
{
    pppoe_relay_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    int rv =0;
    pppoe_relay_conf *p_conf = NULL;

    if(NULL == data){                  
        print_err("==>[Error] data = NULL!\n");        
        return IPC_ERROR;
    }   
    msg = (pppoe_relay_msg *)data;

    p_conf = (pppoe_relay_conf*)msg->msg_data;
    print_debug("Debug, msg->msg_data = %d\r\n",msg->flag);
    if(PPPOE_RELAY_SET_TYPE == msg->flag){
        rv = pppoe_relay_set_type(p_conf->p_type);
        if(FALSE == rv){
            print_err("==>  Error: pppoe relay set type fail!\n");        
            return FALSE;
        }
    }else if(PPPOE_RELAY_SET_FORMAT == msg->flag){
        print_debug("Debug, p_conf->p_format = %d\r\n",p_conf->p_format);
        rv = pppoe_relay_set_format(p_conf->p_format);
        if(FALSE == rv){
            print_err("==>  Error: pppoe relay set format fail!\n");        
            return FALSE;
        }
    }
    else if(PPPOE_RELAY_SET_DELIMITER == msg->flag){
        print_debug("Debug, p_conf->p_delimiter = %d\r\n",p_conf->p_delimiter);
        rv = pppoe_relay_set_delimiter(p_conf->p_delimiter);
        if(FALSE == rv){
            print_err("==>  Error: pppoe relay set format fail!\n");        
            return FALSE;
        }
    }
    
    print_debug("Debug, pppoer_conf.p_type = %d\r\n",pppoer_conf.p_type);
    print_debug("Debug, pppoer_conf.p_format = %d\r\n",pppoer_conf.p_format);
    print_debug("Debug, pppoer_conf.p_delimiter = %d\r\n",pppoer_conf.p_delimiter);
    
    return rc;
}

int sw_pppoe_relay_show_conf(int resp_mod, int cmd, char *data, int len)
{
    pppoe_relay_msg msg;
    ipc_t rc = IPC_OK;
    int rv =0;
    void *shm = NULL;    
    int shmid = -1;
    
    if(NULL == data){                  
        print_err("==>[Error] data = NULL!\n");        
        return IPC_ERROR;
    }   

    memset(&msg,0x00,sizeof(pppoe_relay_msg));
    
    /*
    memcpy(msg.msg_data,&pppoer_conf,sizeof(pppoe_relay_conf));
    msg.flag = pppoe_enabel_flag;
    ipc_ack(resp_mod, cmd, (char *)&msg, sizeof(pppoe_relay_msg), &rc);
    */

    
    shmid = shmget((key_t)KEY_SW_PPPOE_RELAY_CONFIG, sizeof(pppoe_relay_conf), 0666);
    if (-1 == shmid){
        rc = ERR_SHMGET_FAIL;
        rv = ipc_ack(resp_mod, cmd, (unsigned char *)&msg, sizeof(pppoe_relay_msg), &rc);
        return rv;               
    }

    
    shm = shmat(shmid, NULL, 0);
    if (-1 == (int)shm){
        rc = ERR_SHMAT_FAIL;
        rv = ipc_ack(resp_mod, cmd, (unsigned char *)&msg, sizeof(pppoe_relay_msg), &rc);
        return rv;          
    }else{
        memcpy(shm, &pppoer_conf ,sizeof(pppoe_relay_conf));
        msg.flag = pppoe_enabel_flag;

    }    
    
    if (shmdt((void *)shm) == -1){
        rc = ERR_SHMDT_FAIL;
    }
    
    rv = ipc_ack(resp_mod, cmd, (unsigned char *)&msg, sizeof(pppoe_relay_msg), &rc);
    
    return rc;
}

int sw_pppoe_relay_set_port_strategy(int resp_mod, int cmd, char *data, int len)
{
    pppoe_relay_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    int rv =0;
    pppoe_relay_conf *p_conf = NULL;

    if(NULL == data){                  
        print_err("==>[Error] data = NULL!\n");        
        return IPC_ERROR;
    }   
    msg = (pppoe_relay_msg *)data;

    if(PPPOE_RELAY_SET_PORT_PON_CONF == msg->flag){
        pppoer_conf.prt_stra.p_pon[msg->port_id-1] = (PPPOE_RELAY_PORT_STRATEGY_t)msg->msg_data[0];
        print_debug("Debug, pon[%d] = %d\r\n",msg->port_id-1,pppoer_conf.prt_stra.p_pon[msg->port_id-1]);
    }
#if 0    
    if(PPPOE_RELAY_SET_PORT_GE_CONF == msg->flag){
        pppoer_conf.prt_stra.p_ge[msg->port_id-1] = (PPPOE_RELAY_PORT_STRATEGY_t)msg->msg_data[0];
        print_debug("Debug, ge[%d] = %d\r\n",msg->port_id-1,pppoer_conf.prt_stra.p_ge[msg->port_id-1]);
    }
    
#ifdef XGE_SUPPORT
    if(PPPOE_RELAY_SET_PORT_XGE_CONF == msg->flag){
        pppoer_conf.prt_stra.p_xge[msg->port_id-1] = (PPPOE_RELAY_PORT_STRATEGY_t)msg->msg_data[0];
        print_debug("Debug, xge[%d] = %d\r\n",msg->port_id-1,pppoer_conf.prt_stra.p_xge[msg->port_id-1]);
    }
#endif    
#endif

    
    return rc;
}

int sw_pppoe_relay_set_port_able(int resp_mod, int cmd, char *data, int len)
{
    pppoe_relay_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    int rv =0;
    pppoe_relay_conf *p_conf = NULL;

    if(NULL == data){                  
        print_err("==>[Error] data = NULL!\n");        
        return IPC_ERROR;
    }   
    msg = (pppoe_relay_msg *)data;

    if(PPPOE_RELAY_SET_PORT_PON_CONF == msg->flag){
        pppoer_conf.port_able.pon_enable[msg->port_id-1] = msg->msg_data[0];
        print_debug("Debug, pon_able[%d] = %d\r\n",msg->port_id-1,pppoer_conf.port_able.pon_enable[msg->port_id-1]);
    }
    
    if(PPPOE_RELAY_SET_PORT_GE_CONF == msg->flag){
         pppoer_conf.port_able.ge_enable[msg->port_id-1] = (PPPOE_RELAY_PORT_STRATEGY_t)msg->msg_data[0];
        print_debug("Debug, ge_able[%d] = %d\r\n",msg->port_id-1,pppoer_conf.port_able.ge_enable[msg->port_id-1]);
    }
    
#ifdef XGE_SUPPORT
    if(PPPOE_RELAY_SET_PORT_XGE_CONF == msg->flag){
        pppoer_conf.port_able.xge_enable[msg->port_id-1] = (PPPOE_RELAY_PORT_STRATEGY_t)msg->msg_data[0];
        print_debug("Debug, xge_able[%d] = %d\r\n",msg->port_id-1,pppoer_conf.port_able.xge_enable[msg->port_id-1]);
    }
#endif    


    
    return rc;
}



int sw_pppoe_relay_set_port_cid(int resp_mod, int cmd, char *data, int len)
{
    pppoe_relay_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    int rv =0;
    int port_id = 0 ;
    int s_len = 0;  //str len

    if(NULL == data){                  
        print_err("==>[Error] data = NULL!\n");        
        return IPC_ERROR;
    }   
    msg = (pppoe_relay_msg *)data;
    port_id = msg->port_id;
    s_len = msg->flag;
    memcpy(pppoer_conf.pon_cid_data[port_id-1],msg->msg_data,s_len);
    pppoer_conf.pon_cid_data[port_id-1][s_len] = '\0';
        
    print_debug("cid=%s\r\n",pppoer_conf.pon_cid_data[port_id-1]);

    
    return rc;
}

//Add by sammy@2019/1/14
int sw_sdk_cli_print_flag_set(int resp_mod, int cmd, char *data, int len)
{
    pppoe_relay_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    int rv =0;
    int port_id = 0 ;
    int s_len = 0;  //str len

    if(NULL == data){                  
        print_err("==>[Error] data = NULL!\n");        
        return IPC_ERROR;
    }   
    msg = (pppoe_relay_msg *)data;
    if(ENABLE == msg->flag){
        TS_BSL_CLI_PRINTF_FLAG = TRUE;
    }else{  
        TS_BSL_CLI_PRINTF_FLAG = FALSE;
    }
    
   
    //printf("TS_BSL_CLI_PRINTF_FLAG = %d\r\n",TS_BSL_CLI_PRINTF_FLAG);

    
    return rc;
}








ipc_t sw_l3_pppoe_relay_cmd(int resp_mod, int cmd, char *data, int len)
{
    pppoe_relay_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    
    msg = (pppoe_relay_msg *)data;
    if(len != sizeof(pppoe_relay_msg)){
        print_err("%s %d, unknown length, %d\n", __func__, __LINE__, len);
        return IPC_ERR_LEN;
    }
    
    PRINT_LOG(PRINT_VAL, "msg->action:%d", msg->action);
    switch(msg->action){
        case CMD_SWITCH_PPPOE_REALY_CTRL_ABLE:
            rc = sw_pppoe_relay_ctrl_able(resp_mod, cmd, data, len);
            break;
        case CMD_SWITCH_PPPOE_REALY_SET_CONF:
            rc = sw_pppoe_relay_set_conf(resp_mod, cmd, data, len);
            break;
        case CMD_SWITCH_PPPOE_REALY_GET_CONF:
            rc = sw_pppoe_relay_show_conf(resp_mod, cmd, data, len);
            break;
        case CMD_SWITCH_PPPOE_REALY_SET_PORT_STRATEGY:
            rc = sw_pppoe_relay_set_port_strategy(resp_mod, cmd, data, len);
            break;
        case CMD_SWITCH_PPPOE_REALY_SET_PORT_ABLE:
            rc = sw_pppoe_relay_set_port_able(resp_mod, cmd, data, len);
            break;
        case CMD_SWITCH_PPPOE_REALY_SET_CID:
            rc = sw_pppoe_relay_set_port_cid(resp_mod, cmd, data, len);
            break;
        case CMD_SWITCH_SDK_CLI_PRINT_FLAG_SET:
            rc = sw_sdk_cli_print_flag_set(resp_mod, cmd, data, len);
            break;
        default:
            print_debug("%s %d, unknown command, %d\n", __func__, __LINE__, msg->action);
            break;
    }
    return rc;
}



void ts_pppoe_relay_init(void){

    int i = 0; 
    unsigned char *temp = "--";
    
    memset(&pppoer_conf,0x00,sizeof(pppoe_relay_conf));
    //memset(p_self_conf,0x00,sizeof(p_self_conf));
    
    
    pppoer_conf.p_type       = PPPOE_RELAY_TYPE_STANDARD;
    pppoer_conf.p_format     = PPPOE_RELAY_FORMAT_ASCII;
    pppoer_conf.p_delimiter =  PPPOE_RELAY_DELIMITER_SLASH;

    for(i=0;i<SYS_PON_PORT_MAX;i++){
        pppoer_conf.prt_stra.p_pon[i] = PPPOE_RELAY_STRATEGY_KEEP;
        pppoer_conf.port_able.pon_enable[i] = DISABLE;
        memcpy(pppoer_conf.pon_cid_data[i],temp,strlen(temp));
        pppoer_conf.pon_cid_data[i][strlen(temp)] = '\0';
    }
    for(i=0;i<SYS_SW_GE_PORT_MAX;i++){
        //pppoer_conf.prt_stra.p_ge[i] = PPPOE_RELAY_STRATEGY_KEEP;
        pppoer_conf.port_able.ge_enable[i] = DISABLE;
    }
#ifdef XGE_SUPPORT
    for(i=0;i<SYS_SW_XGE_PORT_MAX;i++){
        //pppoer_conf.prt_stra.p_xge[i] = PPPOE_RELAY_STRATEGY_KEEP;
        pppoer_conf.port_able.xge_enable[i] = DISABLE;
    }
#endif
    
}





































uint64 change_num(unsigned char *str, int length)
{
   char revstr[128] = {0}; //根据十六进制字符串的长度，这里注意数组不要越界
   uint64 num[128] = {0};
   uint64 count = 1;
   uint64 result = 0;
   int i = 0;
   strcpy(revstr, str);

   for( i = length - 1; i >= 0; i--)
   {
      if((revstr[i] >= '0') && (revstr[i] <= '9'))
      {
         num[i] = revstr[i] - 48;   //字符0的ASCII值为48
      }
      else if((revstr[i] >= 'a') && (revstr[i] <= 'f'))
      {
         num[i] = revstr[i] - 'a' + 10;
      }
      else if((revstr[i] >= 'A') && (revstr[i] <= 'F'))
      {
         num[i] = revstr[i] - 'A' + 10;
      }
      else
      {
         num[i] = 0;
      }

      result += num[i] * count;
      count *= 16; //十六进制(如果是八进制就在这里乘以8)
   }

   return result;
}






int ts_get_portpm_by_vid(uint32 id, uint64 *tagPm, uint64 *untagPm)
{
    ipc_t rc = IPC_OK;
    int count = 0,unit = 0,i=0;
    uint64 tgp,utgp;
    bcm_vlan_data_t *list;
    char pfmtp[_SHR_PBMP_FMT_LEN],pfmtu[_SHR_PBMP_FMT_LEN];

    rc = bcm_vlan_list(unit, &list, &count);
    if( rc < 0 )
    {
        printf("ts_debugvlanshow==> bcm_vlan_list return [rc(%d)] \r\n",rc);
        return rc;
    }
    for (i = 0; i < count; i++) 
    {
        if ( list[i].vlan_tag == id) {
            _SHR_PBMP_FMT(list[i].port_bitmap, pfmtp);
            _SHR_PBMP_FMT(list[i].ut_port_bitmap, pfmtu);
 
            tgp = change_num(pfmtp, strlen(pfmtp));
            utgp = change_num(pfmtu, strlen(pfmtu));
            break;
        }
    }
    
    bcm_vlan_list_destroy(unit, list, count);
    
    *tagPm = tgp;
    *untagPm = utgp; 

    
    //print_debug("i=%d,  rc(%d),*tagPm(0x%x), *untagPm(0x%x) \r\n",i,rc,*tagPm,*untagPm);
    return rc;
}












void pppoe_relay_dump_packet( const unsigned char *buf, int n)
{
    int i, j;
    
    for (i = 0; i < n; i += 16) {
        for (j = 0; j < 16 && i + j < n; j++)
            printf(" %02x", buf[i + j]);
        printf("\n");
    }
    printf("\n");
    fflush(stdout);
}

void pppoe_relay_flushout_pppoe_entry(pppoe_pkt_entry *pppoe_entry)
{
    
#ifdef PPPOE_DEBUG
    printf("\r\n");
    printf("pppoe_entry:"
                "\r\n ip_type           : 0x%04x ,"
                "\r\n vlan_num          : %d,"
                "\r\n gem_vlan          : %d,"
                "\r\n outer_vlan        : %d,"
                "\r\n inner_vlan        : %d,"
                "\r\n phy_port          : %d,"
                "\r\n form port id      : %d,"
                "\r\n form port type    : %d,"
                "\r\n path              : %d\r\n"
            ,pppoe_entry->ip_type
            ,pppoe_entry->vlan_num
            ,pppoe_entry->gem_vlan
            ,pppoe_entry->outer_vlan
            ,pppoe_entry->inner_vlan
            ,pppoe_entry->phy_port
            ,pppoe_entry->f_port_id
            ,pppoe_entry->f_port_type
            ,pppoe_entry->path);
    
    printf("\r\n");
    //time_wait(TIME_DELAY_1S);
    printf("pppoe_entry_data:"
                 "\r\n dst mac           :%02x:%02x:%02x:%02x:%02x:%02x"
                 "\r\n src mac           :%02x:%02x:%02x:%02x:%02x:%02x"
                 "\r\n ip type           :0x%04x"
                 "\r\n pppoe version     :0x%x"
                 "\r\n pppoe type        :0x%x"
                 "\r\n pppoe code        :0x%02x"
                 "\r\n pppoe session_id  :0x%04x"
                 "\r\n pppoe payload_len :%d\r\n"
                 ,pppoe_entry->pppoe_mac_header.dst_mac[0]
                 ,pppoe_entry->pppoe_mac_header.dst_mac[1]
                 ,pppoe_entry->pppoe_mac_header.dst_mac[2]
                 ,pppoe_entry->pppoe_mac_header.dst_mac[3]
                 ,pppoe_entry->pppoe_mac_header.dst_mac[4]
                 ,pppoe_entry->pppoe_mac_header.dst_mac[5]
                 ,pppoe_entry->pppoe_mac_header.src_mac[0]
                 ,pppoe_entry->pppoe_mac_header.src_mac[1]
                 ,pppoe_entry->pppoe_mac_header.src_mac[2]
                 ,pppoe_entry->pppoe_mac_header.src_mac[3]
                 ,pppoe_entry->pppoe_mac_header.src_mac[4]
                 ,pppoe_entry->pppoe_mac_header.src_mac[5]
                 ,pppoe_entry->ip_type
                 ,pppoe_entry->pppoe_data.version
                 ,pppoe_entry->pppoe_data.type
                 ,pppoe_entry->pppoe_data.code
                 ,pppoe_entry->pppoe_data.session_id
                 ,pppoe_entry->pppoe_data.payload_len
                 );

     printf("\r\n");



#endif
}



int ts_pppoe_relay_recvfrom(
      uint8 *pppoer_buf
    , int *pppoer_bufsize
    , unsigned int *from_port)
{
    sw_packet_msg *msg = NULL;
    int real_len;
    int i,j, length, rv = 0;

    rv = msg_q_rcv(sw_get_pppoe_relay_queue_id(), &msg, sizeof(sw_packet_msg*), &real_len);
    if(rv != 0 || !msg){
        print_err("==>[Error] msg_q_rcv fail, rv = %d!", rv);
        return -1;
    }

    if(PPPOE_DATA_SIZE_MAX <= msg->len){
        print_err("==>[Error] len = %d, Pkt len too long!", msg->len);
        pfree(msg);
        return -2;
    }
    
    *pppoer_bufsize = msg->len;
    *from_port = msg->port;
    memcpy(pppoer_buf,msg->msg,msg->len);

    
    #ifdef PPPOE_DEBUG
    pppoe_relay_dump_packet(msg->msg, msg->len);
    print_debug("pppoe_pkt_len=%d, pppoe_pkt_from_port=%d ",msg->len,msg->port);
    #endif

    if(msg){
        pfree(msg);
        msg = NULL;  
    }
    return *pppoer_bufsize;
}


/************************** Get from port id ***********************************/
int ts_pppoe_relay_get_port_id(int *port_id,
    PPPOE_PKT_PORT_FROM *port_type,unsigned int from_phyport,pppoe_pkt_entry *pppoe_entry)
{

    if((NULL == port_id )||(NULL == port_type)){
        print_err("Error : Parameter error!");
        return FALSE;
    }
    pppoe_entry->phy_port = from_phyport;
    *port_id = if_sw_to_panel(from_phyport);
    if((*port_id>=SYS_PON_PORT_MIN)&&(*port_id<=SYS_PON_PORT_MAX)){
        *port_type = PKT_FROM_PON;
        //pppoe_entry->f_port_type = PKT_FROM_PON;
        //pppoe_entry->f_port_id = *port_id;
        pppoe_entry->path = PKT_UP;
    }
    else if((*port_id>=SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MIN)&&(*port_id<=SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX)){
        *port_type = PKT_FROM_GE;
        *port_id = *port_id-SYS_PON_PORT_MAX;
        //pppoe_entry->f_port_type = PKT_FROM_GE;
        //pppoe_entry->f_port_id = *port_id;
        //pppoe_entry->f_port_id -= SYS_PON_PORT_MAX
        pppoe_entry->path = PKT_DOWN;
    }
#ifdef XGE_SUPPORT
    else if((*port_id>=SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MIN)&&
            (*port_id<=SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX+SYS_SW_XGE_PORT_MAX)){
        *port_type = PKT_FROM_XGE;
        *port_id = *port_id-SYS_PON_PORT_MAX-SYS_SW_GE_PORT_MAX;
        //pppoe_entry->f_port_type = PKT_FROM_XGE;
        //pppoe_entry->f_port_id = *port_id;
        //pppoe_entry->f_port_id = pppoe_entry->f_port_id - SYS_PON_PORT_MAX - SYS_SW_GE_PORT_MAX ;
        pppoe_entry->path = PKT_DOWN;
    }
#endif  
    else{
        print_err("Error : PKT from port err!");
        return FALSE;
    }
    return TRUE;
}


/************************** Check port pppoe enable ***********************************/
int ts_pppoe_relay_check_port_enable(int port_id,PPPOE_PKT_PORT_FROM port_type)
{   
    if(PKT_FROM_PON == port_type){
        if(ENABLE != pppoer_conf.port_able.pon_enable[port_id-1]){
            print_debug("Debug: PON port pppoe-relay is disable");
            return FALSE;
        }
    }else if(PKT_FROM_GE == port_type){
        if(ENABLE != pppoer_conf.port_able.ge_enable[port_id-1]){
            print_debug("Debug: Ge port pppoe-relay is disable");
            return FALSE;
        }
    }
#ifdef XGE_SUPPORT
    else if(PKT_FROM_XGE == port_type){
        if(ENABLE != pppoer_conf.port_able.xge_enable[port_id-1]){
            print_debug("Debug: XGE port pppoe-relay is disable");
            return FALSE;
        }
    }
#endif
    return TRUE;
}

/************************** Get port pppoe strategy ***********************************/
PPPOE_RELAY_PORT_STRATEGY_t ts_pppoe_relay_get_port_strategy(int port_id,
    PPPOE_PKT_PORT_FROM port_type)
{   
    if(PKT_FROM_PON == port_type){
        return pppoer_conf.prt_stra.p_pon[port_id-1];
           
    }
/*
    else if(PKT_FROM_GE == port_type){
        return pppoer_conf.prt_stra.p_ge[port_id-1];
    }
#ifdef XGE_SUPPORT
    else if(PKT_FROM_XGE == port_type){
        return pppoer_conf.prt_stra.p_xge[port_id-1];
    }
#endif
*/    
}




int ts_pppoe_relay_sysHWAddrGet(char *ifname, unsigned char *macAddr)
{
    struct ifreq ifreq;
    int sock;
  
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0)     
    {
        printf("open sock error.\n");
        return FALSE;
    }
   memset(&ifreq,0,sizeof(ifreq));
   snprintf(ifreq.ifr_name,sizeof(ifreq.ifr_name), "%s",ifname);
    if (ioctl(sock, SIOCGIFHWADDR, &ifreq) < 0)
    {
        close(sock);
        return FALSE;
    }
    macAddr[0] = ifreq.ifr_hwaddr.sa_data[0];
    macAddr[1] = ifreq.ifr_hwaddr.sa_data[1] & 0x000000ff;
    macAddr[2] = ifreq.ifr_hwaddr.sa_data[2];
    macAddr[3] = (ifreq.ifr_hwaddr.sa_data[3]<<24)>>24;
    macAddr[4] = ifreq.ifr_hwaddr.sa_data[4];
    macAddr[5] = ifreq.ifr_hwaddr.sa_data[5];

  //tmpIpAddr = (char *)inet_ntoa(psLocalAddr->sin_addr);
    close(sock);
    return TRUE;
}

int pppoe_relay_untag_pkt_delete_vlan(uint8 *pppoer_data,uint32 *data_len)
{
    uint8 data_temp[PPPOE_DATA_SIZE_MAX] = {0};
    uint8 *p = NULL;
    uint8 len_temp = 0;
    if((*data_len>=PPPOE_DATA_SIZE_MAX) || (NULL == pppoer_data)){
        print_err("==>Error, pppoe relay untag pkt delete vlan fail.");
        return FALSE;
    } 
    
    p = pppoer_data;
    len_temp = *data_len;
    
    memcpy(data_temp,pppoer_data,sizeof(struct mac_header_entry));
    p += sizeof(struct mac_header_entry);
    if( (0x81==pppoer_data[12] && 0x00==pppoer_data[13]) || 
        (0x88==pppoer_data[12] && 0xe8==pppoer_data[13]) ){  
        
        p +=4;
        len_temp -= 4;
        if( (0x81==pppoer_data[16]) && (0x00==pppoer_data[17])  ){
          p +=4;
          len_temp -= 4;
        }
       
    }
    
    memcpy(data_temp+sizeof(struct mac_header_entry),p,len_temp-sizeof(struct mac_header_entry));
    
    memcpy(pppoer_data,data_temp,len_temp+sizeof(struct mac_header_entry));
    *data_len = len_temp;
    
    return TRUE;
}






int sw_pppoe_relay_send_packet(unsigned char *pppoe_data, unsigned int len, 
    uint32 vlan_id,PPPOE_PKT_PATH path,int port_id,PPPOE_PKT_PORT_FROM port_type,uint32 gem_id)
{
    int rv, i, j;
    char *sh_cmd[PPPOE_CMD_SIZE_MAX]={0}, data_str[PPPOE_DATA_SIZE_MAX]={0}, tmp_str[16]={0}, prt_str[64]={0};
    char data_temp[PPPOE_DATA_SIZE_MAX] = {0};
    u8_t *p = NULL ,*temp = NULL;
    PPPOE_RELAY_PORT_STRATEGY_t port_stra;
    uint64 v_port = 0;          //vlan all port 
    uint64 untag_port = 0;      //vlan untag port 
    uint32 phy_port = 0, link = 0;
    uint64 port_temp = 0x01;
    
    if(len>PPPOE_DATA_SIZE_MAX || !pppoe_data){
        return ERR_PARAMETER;
    }
    
    rv =  ts_get_portpm_by_vid(vlan_id,&v_port,&untag_port);
    if(IPC_OK != rv){
        print_err("Error, Get port tag flag fail(rv=%d).", rv);
        return FALSE;
    }
    
    if(PKT_UP == path){
        
        p = pppoe_data;
        temp = pppoe_data + 1;
        for(i=0, j=0; i<len; i++)
        {
            if( ((PON_US_OTAG_DIRECT_TPID>>8) == *p &&  (PON_US_OTAG_DIRECT_TPID&0x00ff)  == *temp) ){ 
                p +=4;
                temp +=4;
                i +=3;
                continue;
            }
            sprintf(tmp_str, "%02x", *p);
            strcat(data_str, tmp_str);
            data_temp[j] = *p;
            j++;
            p++;
            temp++;
        }
        if(len <68){
            
            p = data_str + len;
            for(i=0; i< 68 -len; i++)
            {
                strcat(data_str, "00");
                p++;
            }
            len = 68;
        }
        

        if(PKT_FROM_GE == port_type){
            sprintf(prt_str, "ge1%d",port_id-1); //ge port
            phy_port = if_panel_to_sw(port_id+SYS_PON_PORT_MAX);
        }
        else if(PKT_FROM_XGE == port_type){
            sprintf(prt_str, "xge%d",port_id-1); //xge port
            phy_port = if_panel_to_sw(port_id+SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX);
        }
       
        bcm_port_link_status_get(0, phy_port, &link);
        if(PORT_STATUS_LINK_UP != link){
            print_debug("Debug, Port is not link up.(phy=%d)",phy_port);
            return TRUE;
        }
        
        
        if(!(v_port & (port_temp<<phy_port))){
            print_err("==>Error, Port is not configured in the vlan.");
            return FALSE;
        }

        
        
        if (untag_port & (port_temp<<phy_port)){
            //untag
            sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=%s  UntagBitMap=%s  DATA=%s  Length=%d VLantag=%d", prt_str, prt_str,data_str,len, vlan_id);
        }
        else{
            //tag
            sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=%s  UntagBitMap=none  DATA=%s Length=%d VLantag=%d", prt_str, data_str,len, vlan_id);
        }
        
        print_debug("sh_cmd= %s",sh_cmd);
        
        rv = sh_process_command(0, sh_cmd);
        if(RT_OK != rv){
            print_err("error, rv=%d", rv);
            return FALSE;
        }


    }else{

        

        if(1 == port_id)
            sprintf(prt_str, "ge0"); //pon1 port
        else if(2 == port_id)
            sprintf(prt_str, "ge1"); //pon2 port
        else if(3 == port_id)
            sprintf(prt_str, "ge2"); //pon3 port
        else if(4 == port_id)
            sprintf(prt_str, "ge3"); //pon4 port
        else if(5 == port_id)
            sprintf(prt_str, "ge4"); //pon5 port
        else if(6 == port_id)
            sprintf(prt_str, "ge5"); //pon6 port
        else if(7 == port_id)
            sprintf(prt_str, "ge6"); //pon7 port
        else if(8 == port_id)
            sprintf(prt_str, "ge7"); //pon8 port
#ifdef XGE_SUPPORT            
        else if(9 == port_id)
            sprintf(prt_str, "ge8"); //pon9 port
        else if(10 == port_id)
            sprintf(prt_str, "ge9"); //pon10 port
        else if(11 == port_id)
            sprintf(prt_str, "ge14"); //pon11 port
        else if(12 == port_id)
            sprintf(prt_str, "ge15"); //pon12 port
        else if(13 == port_id)
            sprintf(prt_str, "ge16"); //pon13 port
        else if(14 == port_id)
            sprintf(prt_str, "ge17"); //pon14 port
        else if(15 == port_id)
            sprintf(prt_str, "ge18"); //pon15 port
        else if(16 == port_id)
            sprintf(prt_str, "ge19"); //pon16 port
#endif
        phy_port = if_panel_to_sw(port_id);
        bcm_port_link_status_get(0, phy_port, &link);
        if(PORT_STATUS_LINK_UP != link){
            print_debug("Debug, Port is not link up.(phy=%d)",phy_port);
            return TRUE;
        }

        if(!(v_port & (port_temp<<phy_port))){
            print_err("==>Error, Port is not configured in the vlan.", rv);
            return FALSE;
        }

        
        if (untag_port & (port_temp<<phy_port)){
            rv = pppoe_relay_untag_pkt_delete_vlan(pppoe_data,&len);
            if(TRUE!=rv){
                print_err("==>Error, pppoe relay untag pkt delete vlan fail.");
                return FALSE;
            }
        }
        
        p = pppoe_data;
        //len + 4 is for add gem id
        for(i=0; i<len+4; i++)
        {
            if(12==i){
                sprintf(tmp_str, "%02x", PON_US_OTAG_DIRECT_TPID>>8);
                strcat(data_str, tmp_str);
            }else if(13==i){
                sprintf(tmp_str, "%02x",(PON_US_OTAG_DIRECT_TPID&0x00ff));
                strcat(data_str, tmp_str);
            }else if(14==i){
                sprintf(tmp_str, "%02x", gem_id>>8);
                strcat(data_str, tmp_str);
            }else if(15==i){
                sprintf(tmp_str, "%02x", (gem_id&0x00ff));
                strcat(data_str, tmp_str);
            }
            else{
                sprintf(tmp_str, "%02x", *p);    
                strcat(data_str, tmp_str);
                p++;
            }
        }
        //Add 4 is gem id
        if(len+4 <68){
            p = data_str + len+4;
            for(i=0; i< 68 -len; i++)
            {
                strcat(data_str, "00");
                p++;
            }
            len = 68;
        }else{
            len +=4; //for add gem len
        }

            
        sprintf(sh_cmd, "tx 1 TXUnit=0 Untagged=no PortBitMap=%s  UntagBitMap=none  DATA=%s  Length=%d VLantag=%d", prt_str,data_str,len, vlan_id);
      
        
        print_debug("sh_cmd= %s",sh_cmd);
        
        rv = sh_process_command(0, sh_cmd);
        if(RT_OK != rv){
            print_err("error, rv=%d", rv);
            return FALSE;
        }
    }
    
    
    return TRUE;
}


int sw_pppoe_relay_add_VSA(uint8 *pppoe_data, uint8 *new_len,
    uint8 *new_data, pppoe_pkt_entry *pppoe_entry)
{
    int s_len = 0;       //src data len 
    int n_len = 0;       //new data len 
    uint8 cid_len = 0;
    uint8 *cid = NULL; 
    uint8 *p =  NULL;
    uint8 *p_len =  NULL;
    uint8 temp_8 = 0;    //temp for 8 bit
    uint16 temp_16 = 0; //temp for 16 bit
    uint32 temp_32 = 0; //temp for 32 bit
    uint8 macAddr[PPPOE_MAX_MAC_LENGTH];
    

    
    if(!pppoe_data || !new_len || !new_data  || !pppoe_entry){
        print_err("Error : Parameter error!");
        return FALSE;
    }
    memset(macAddr,0x00,sizeof(macAddr));
    //Copy src data
    s_len =sizeof(pppoe_entry->pppoe_mac_header)+sizeof(pppoe_entry->ip_type)+(pppoe_entry->vlan_num*4) +
                sizeof(pppoe_entry->pppoe_data)+pppoe_entry->pppoe_data.payload_len;
    
    memcpy(new_data,pppoe_data,s_len);
    n_len = s_len;
    p = new_data ;
    
    #ifdef PPPOE_DEBUG
    print_debug("SRC PKT:");
    pppoe_relay_dump_packet(new_data,s_len);
    #endif
    

    //Add vendor id type
    p +=s_len;
    temp_16 = htons(PPPOE_TAG_TYPE);
    memcpy(p,&temp_16,sizeof(temp_16));
    n_len += sizeof(temp_16);

    //Add tag data new len
    p +=sizeof(temp_16);
    temp_16 = 0;  
    memcpy(p,&temp_16,sizeof(temp_16));
    n_len += sizeof(temp_16);

    //Add vendor id
    p +=sizeof(temp_16);
    temp_32 = htonl(PPPOE_TAG_VENDOR_ID);
    memcpy(p,&temp_32,sizeof(temp_32));
    n_len += sizeof(temp_32);
    
    //Add cid type
    p +=sizeof(temp_32);
    temp_8 = PPPOE_TAG_CID_TYPE;
    memcpy(p,&temp_8,sizeof(temp_8));
    n_len += sizeof(temp_8);

    //Add cid len
    p +=sizeof(temp_8);
    cid_len = strlen(pppoer_conf.pon_cid_data[pppoe_entry->f_port_id-1]);
    memcpy(p,&cid_len,sizeof(temp_8));
    n_len += sizeof(temp_8);

    //Add cid data
    p += sizeof(temp_8);
    memcpy(p,pppoer_conf.pon_cid_data[pppoe_entry->f_port_id-1],cid_len);
    n_len += cid_len;

    //Add remote type
    p +=cid_len;
    temp_8 = PPPOE_TAG_RID_TYPE;
    memcpy(p,&temp_8,sizeof(temp_8));
    n_len += sizeof(temp_8);

    //Add remote type
    p +=sizeof(temp_8);
    temp_8 = PPPOE_TAG_RID_LEN;
    memcpy(p,&temp_8,sizeof(temp_8));
    n_len += sizeof(temp_8);


    //Add remote data (switch mac)
    ts_pppoe_relay_sysHWAddrGet("eth0",macAddr);
    p +=sizeof(temp_8);
    memcpy(p,macAddr,sizeof(macAddr));
    n_len += sizeof(macAddr);

    //Update new len
    p_len =new_data + s_len + sizeof(temp_16); //src data + vendor id type 
    temp_16 = n_len - s_len - sizeof(temp_16)-sizeof(temp_16);  //-sizeof(temp_16) for vendor id type & tag data new len
    temp_16 = htons(temp_16);
    memcpy(p_len,&temp_16,sizeof(temp_16));




    #ifdef PPPOE_DEBUG
    print_debug("NEW PKT: len=%d",n_len);
    pppoe_relay_dump_packet(new_data,n_len);
    #endif

    
    *new_len = n_len;
    return TRUE;
}

/************************** Parse pppoe pkt ***********************************/
void ts_pppoe_relay_record_pkt_port(pppoe_pkt_entry *pppoe_entry)
{
    int i ,rv = FALSE,flag = FALSE;
    if(port_record_num >= PPPOE_RECORF_MAX_NUM)
        port_record_num = 0;

    for(i=0;i<PPPOE_RECORF_MAX_NUM;i++){
        rv = ts_array_cmp(port_record[i].src_mac,pppoe_entry->pppoe_mac_header.src_mac,PPPOE_MAX_MAC_LENGTH);
        if(TRUE == rv){
            flag = TRUE;
            break;
        }
    }
    
    if(TRUE == flag){
         memcpy(port_record[i].src_mac, pppoe_entry->pppoe_mac_header.src_mac,sizeof(port_record[i].src_mac));
        port_record[i].pon_phyport    = pppoe_entry->phy_port;
        port_record[i].src_gem        = pppoe_entry->gem_vlan;

    }else{
        memcpy(port_record[port_record_num].src_mac, pppoe_entry->pppoe_mac_header.src_mac,sizeof(port_record[port_record_num].src_mac));
        port_record[port_record_num].pon_phyport    = pppoe_entry->phy_port;
        port_record[port_record_num].src_gem        = pppoe_entry->gem_vlan;
    }


    return ;
}


int ts_pppoe_relay_handle(uint8 *pppoer_data,pppoe_pkt_entry *pppoe_entry)
{
    PPPOE_RELAY_PORT_STRATEGY_t s_port_stra,d_port_stra;
    int i=0,rv=FALSE;
    uint8 buff[PPPOE_DATA_SIZE_MAX];
    uint8 new_data_len = 0;
    int flag = FALSE;
    int port_id=0;
    
    if((NULL == pppoer_data )||(NULL == pppoe_entry)){
        print_err("Error : Parameter error!");
        return FALSE;
    }
    memset(buff,0x00,sizeof(buff));
    
    if(PADI == pppoe_entry->pkt_type){
        if(PKT_DOWN == pppoe_entry->path){
            print_debug("Received a downstream phy_port[%02d] data, aborting!",pppoe_entry->phy_port);
            return TRUE;
        }
    
        s_port_stra = ts_pppoe_relay_get_port_strategy(pppoe_entry->f_port_id,pppoe_entry->f_port_type);

        if(PPPOE_RELAY_STRATEGY_KEEP==s_port_stra){
            //check ge port enable & strategy
            for(i=SYS_SW_GE_PORT_MIN; i<SYS_SW_GE_PORT_MAX; i++){
                
                rv = ts_pppoe_relay_check_port_enable(i,PKT_FROM_GE);
                if(TRUE != rv)
                    continue;
                //send src pppoer_data
                sw_pppoe_relay_send_packet(pppoer_data, pppoe_entry->pkt_len-4,
                        pppoe_entry->outer_vlan ,pppoe_entry->path,i,PKT_FROM_GE,0);
               
            }

            //check xge port enable & strategy
            for(i=SYS_SW_XGE_PORT_MIN; i<SYS_SW_XGE_PORT_MAX; i++){
                
                rv = ts_pppoe_relay_check_port_enable(i,PKT_FROM_XGE);
                if(TRUE != rv)
                    continue;
                //send src pppoer_data
                sw_pppoe_relay_send_packet(pppoer_data, pppoe_entry->pkt_len-4,
                        pppoe_entry->outer_vlan ,pppoe_entry->path,i,PKT_FROM_XGE,0);
             
            }

        }else if(PPPOE_RELAY_STRATEGY_REPLACE==s_port_stra){
        
            //add VSA
            rv = sw_pppoe_relay_add_VSA(pppoer_data,&new_data_len,buff,pppoe_entry);
            if(TRUE != rv)
                return;
            //check ge port enable & strategy
            for(i=SYS_SW_GE_PORT_MIN; i<SYS_SW_GE_PORT_MAX; i++){
                rv = ts_pppoe_relay_check_port_enable(i,PKT_FROM_GE);
                if(TRUE != rv)
                    continue;

                sw_pppoe_relay_send_packet(buff, new_data_len,
                    pppoe_entry->outer_vlan ,pppoe_entry->path,i,PKT_FROM_GE,0);
                
            }

            //check xge port enable & strategy
            for(i=SYS_SW_XGE_PORT_MIN; i<SYS_SW_XGE_PORT_MAX; i++){
                rv = ts_pppoe_relay_check_port_enable(i,PKT_FROM_XGE);
                if(TRUE != rv)
                    continue;
                sw_pppoe_relay_send_packet(buff, new_data_len,
                    pppoe_entry->outer_vlan ,pppoe_entry->path,i,PKT_FROM_XGE,0);
            }  
        }
        
        ts_pppoe_relay_record_pkt_port(pppoe_entry);
        
    }else if((PADO == pppoe_entry->pkt_type)||(PADS == pppoe_entry->pkt_type)){
        if(PKT_UP == pppoe_entry->path){
            print_debug("Received a downstream phy_port[%02d] data, aborting!",pppoe_entry->phy_port);
            return TRUE;
        }
        
        for(i=0;i<PPPOE_RECORF_MAX_NUM;i++){
            rv = ts_array_cmp(port_record[i].src_mac,pppoe_entry->pppoe_mac_header.dst_mac,PPPOE_MAX_MAC_LENGTH);
            if(TRUE == rv){
                flag = TRUE;
                break;
            }
        }
        
        if(TRUE != flag){
            print_err("Error : PKT PADO no destination port!");
            return FALSE;
        }
        port_record[i].up_phyport = pppoe_entry->phy_port;
        port_id = if_sw_to_panel(port_record[i].pon_phyport);
        rv = ts_pppoe_relay_check_port_enable(port_id,PKT_FROM_PON);
        if(TRUE != rv)
            return;
        sw_pppoe_relay_send_packet(pppoer_data, pppoe_entry->pkt_len-4,
            pppoe_entry->outer_vlan ,pppoe_entry->path,port_id,PKT_FROM_PON,port_record[i].src_gem);

    }else if((PADR == pppoe_entry->pkt_type)||(PADT == pppoe_entry->pkt_type)){

         if(PKT_DOWN == pppoe_entry->path){
            print_debug("Received a downstream phy_port[%02d] data, aborting!",pppoe_entry->phy_port);
            return TRUE;
        }
        s_port_stra = ts_pppoe_relay_get_port_strategy(pppoe_entry->f_port_id,pppoe_entry->f_port_type);
        for(i=0;i<PPPOE_RECORF_MAX_NUM;i++){
            rv = ts_array_cmp(port_record[i].src_mac,pppoe_entry->pppoe_mac_header.src_mac,PPPOE_MAX_MAC_LENGTH);
            if(TRUE == rv){
                flag = TRUE;
                break;
            }
        }
        if(TRUE != flag){
            print_err("Error : PKT PADR no destination port!");
            return FALSE;
        }
        
        if(PPPOE_RELAY_STRATEGY_KEEP==s_port_stra){
            
            port_id = if_sw_to_panel(port_record[i].up_phyport);    
            if((SYS_PON_PORT_MAX<port_id) && ((SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX)>=port_id)){
                rv = ts_pppoe_relay_check_port_enable(port_id-SYS_PON_PORT_MAX,PKT_FROM_GE);
                if(TRUE != rv)
                    return;
                sw_pppoe_relay_send_packet(pppoer_data, pppoe_entry->pkt_len-4,
                        pppoe_entry->outer_vlan ,pppoe_entry->path,port_id-SYS_PON_PORT_MAX,PKT_FROM_GE,0);
            }else{
                rv = ts_pppoe_relay_check_port_enable(port_id-SYS_PON_PORT_MAX-SYS_SW_GE_PORT_MAX,PKT_FROM_XGE);
                if(TRUE != rv)
                    return;
                sw_pppoe_relay_send_packet(pppoer_data, pppoe_entry->pkt_len-4,
                        pppoe_entry->outer_vlan ,pppoe_entry->path,port_id-SYS_PON_PORT_MAX-SYS_SW_GE_PORT_MAX,PKT_FROM_GE,0);

            }


        }else if(PPPOE_RELAY_STRATEGY_REPLACE==s_port_stra){

        
            //add VSA
            rv = sw_pppoe_relay_add_VSA(pppoer_data,&new_data_len,buff,pppoe_entry);
            if(TRUE != rv){
                print_err("==>Error, PPPOE_realy pkt add tag fail.");
                return;
            }
            
           port_id = if_sw_to_panel(port_record[i].up_phyport);
           if((SYS_PON_PORT_MAX<port_id) && (SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX>=port_id)){
               rv = ts_pppoe_relay_check_port_enable(port_id-SYS_PON_PORT_MAX,PKT_FROM_GE);
               if(TRUE != rv)
                    return;
                
                sw_pppoe_relay_send_packet(buff, new_data_len,
                pppoe_entry->outer_vlan ,pppoe_entry->path,port_id-SYS_PON_PORT_MAX,PKT_FROM_GE,0);
           }else{
               rv = ts_pppoe_relay_check_port_enable(port_id-SYS_PON_PORT_MAX-SYS_SW_GE_PORT_MAX,PKT_FROM_XGE);
               if(TRUE != rv)
                   return;
               sw_pppoe_relay_send_packet(buff, new_data_len,
                 pppoe_entry->outer_vlan ,pppoe_entry->path,port_id-SYS_PON_PORT_MAX-SYS_SW_GE_PORT_MAX,PKT_FROM_XGE,0);
              
           }
            
        }


    }else{
        print_err("Error : PKT is't pppoe discovery!");
        return FALSE;
    }

    
    return TRUE;
}








/************************** Parse pppoe pkt ***********************************/
int ts_pppoe_relay_parse_pkt(uint8 *pppoer_data,pppoe_pkt_entry *pppoe_entry)
{   
    int vlan_temp=0,vlan_num=0;
    unsigned char *p_temp = NULL;
    unsigned char v_temp = 0x00;

    if((NULL == pppoer_data )||(NULL == pppoe_entry)){
        print_err("Error : Parameter error!");
        return FALSE;
    }

    /*************************************   check vlan ******************************************************/
    if( (PON_US_OTAG_DIRECT_TPID>>8)==pppoer_data[12] && (PON_US_OTAG_DIRECT_TPID&0x00ff)==pppoer_data[13]){
             
           vlan_temp = (pppoer_data[14]<<8) | pppoer_data[15];
           vlan_temp &= 0x0fff; 
           pppoe_entry->gem_vlan = vlan_temp;
           pppoe_entry->vlan_num ++;
           //pppoe_entry->path= PKT_UP;
           
           if( (0x81==pppoer_data[16] && 0x00==pppoer_data[17]) || 
            (0x88==pppoer_data[16] && 0xa8==pppoer_data[17]) ){
               
               vlan_temp = (pppoer_data[18]<<8) | pppoer_data[19];
               vlan_temp &= 0x0fff; 
               pppoe_entry->outer_vlan = vlan_temp;
               pppoe_entry->vlan_num ++;
                   
           }

           if( (0x81==pppoer_data[20] && 0x00==pppoer_data[21]) || 
            (0x88==pppoer_data[20] && 0xa8==pppoer_data[21]) ){
               
               vlan_temp = (pppoer_data[22]<<8) | pppoer_data[23];
               vlan_temp &= 0x0fff; 
               pppoe_entry->inner_vlan = vlan_temp;
               pppoe_entry->vlan_num ++;
               
           }
           
    }

    //no gem
    if( (0x81==pppoer_data[12] && 0x00==pppoer_data[13]) || 
        (0x88==pppoer_data[12] && 0xe8==pppoer_data[13]) ){  
        
       vlan_temp = (pppoer_data[14]<<8) | pppoer_data[15];
       vlan_temp &= 0x0fff; 
       pppoe_entry->outer_vlan = vlan_temp;
       pppoe_entry->vlan_num ++;
       
       if( (0x81==pppoer_data[16]) && (0x00==pppoer_data[17])  ){
           vlan_temp = (pppoer_data[18]<<8) | pppoer_data[19];
           vlan_temp &= 0x0fff; 
           pppoe_entry->inner_vlan = vlan_temp;
           pppoe_entry->vlan_num ++;
       }
       
    }

    //no vlan
    if( ((PON_US_OTAG_DIRECT_TPID>>8 !=pppoer_data[12]) && (PON_US_OTAG_DIRECT_TPID&0x00ff!=pppoer_data[13])) &&
    ((0x81==pppoer_data[12] && 0x00!=pppoer_data[13]) || (0x88==pppoer_data[12] && 0xa8!=pppoer_data[13])) ){
       pppoe_entry->vlan_num = 0;
    }



    /************************************* Get pppoe pkt data  **********************************/
    //copy mac header
    p_temp = pppoer_data;
    memcpy(&pppoe_entry->pppoe_mac_header,pppoer_data,sizeof(struct mac_header_entry));

    //copy ip type 
    p_temp = p_temp+sizeof(struct mac_header_entry)+(pppoe_entry->vlan_num*4);
    memcpy(&pppoe_entry->ip_type,p_temp,sizeof(pppoe_entry->ip_type));
    pppoe_entry->ip_type = ntohs(pppoe_entry->ip_type);
    

    //copy pppoe version & type
    p_temp +=  sizeof(pppoe_entry->ip_type);
    memcpy(&v_temp,p_temp,sizeof(v_temp));
    pppoe_entry->pppoe_data.version = (v_temp & 0xf0)>>4;
    pppoe_entry->pppoe_data.type     = (v_temp & 0x0f);
    
    //copy pppoe code
    p_temp +=  sizeof(v_temp);
    memcpy(&pppoe_entry->pppoe_data.code,p_temp,sizeof(pppoe_entry->pppoe_data.code));
    pppoe_entry->pkt_type = pppoe_entry->pppoe_data.code;
    
    //copy pppoe session_id
    p_temp +=  sizeof(pppoe_entry->pppoe_data.code);
    memcpy(&pppoe_entry->pppoe_data.session_id,p_temp,sizeof(pppoe_entry->pppoe_data.session_id));
    pppoe_entry->pppoe_data.session_id = ntohs(pppoe_entry->pppoe_data.session_id);

    
    //copy pppoe payload_len
    p_temp +=  sizeof(pppoe_entry->pppoe_data.session_id);
    memcpy(&pppoe_entry->pppoe_data.payload_len,p_temp,sizeof(pppoe_entry->pppoe_data.payload_len));
    pppoe_entry->pppoe_data.payload_len = ntohs(pppoe_entry->pppoe_data.payload_len);


    //tag data
    //pppoe_entry->pppoe_data.tag = p_temp +  sizeof(pppoe_entry->pppoe_data.payload_len);

    /************************  Debug  ***************************/
    pppoe_relay_flushout_pppoe_entry(pppoe_entry);
    
    if(PPPOE_DEFAULT_ETH_TYPE!= pppoe_entry->ip_type){
        print_err("Error : PKT is't  pppoe discovery pkt!");
        return FALSE;
    }

    return TRUE;
}



void ts_pppoe_relay_input(
      uint8 *pppoer_data
    , int pppoer_bufsize
    , unsigned int from_phyport)
{
    int port_id,rv = FALSE,vlan_num=0;
    PPPOE_PKT_PORT_FROM port_type;
    pppoe_pkt_entry pppoe_entry;

    memset(&pppoe_entry,0x00,sizeof(pppoe_pkt_entry));


    pppoe_entry.pkt_len = pppoer_bufsize;
    //Get from port id
    rv = ts_pppoe_relay_get_port_id(&port_id,&port_type,from_phyport,&pppoe_entry);
    if(TRUE != rv){
        print_debug("Error: PPPOE-Relay get port id fail!");
        return;
    }
    pppoe_entry.f_port_id = port_id;
    pppoe_entry.f_port_type = port_type;


    //Check form port pppoe enable
    rv = ts_pppoe_relay_check_port_enable(port_id,port_type);
    if(TRUE != rv){
        print_debug("Error: PPPOE-Relay pkt form port is disable!");
        return;
    }

    
#ifdef PPPOE_DEBUG
    print_debug("port_id=%d,port_type=%d",port_id,port_type);
#endif
    //Check form port pppoe strategy
    if(PPPOE_RELAY_STRATEGY_DROP == ts_pppoe_relay_get_port_strategy(port_id,port_type)){
        print_debug("Error: PPPOE-Relay pkt form port strategy is drop!");
        return;
    }

    
    //parse pkt
    rv =  ts_pppoe_relay_parse_pkt(pppoer_data,&pppoe_entry);
    if(TRUE != rv){
        print_debug("Error: PPPOE-Relay pkt parse fail!");
        return;
    }


    //handle pkt
    rv =  ts_pppoe_relay_handle(pppoer_data,&pppoe_entry);
    if(TRUE != rv){
        print_debug("Error: PPPOE-Relay handle fail!");
        return;
    }
    
    return;
}


void*
sw_pppoe_relay_thread(void)
{
    int rv =0;
    int pkt_len=0;
    unsigned char pkt_buf[SW_PKT_PROTOCOL_MSG_LEN];
    u16_t from_port = 0;

    ts_pppoe_relay_init();
    
    /* Wait for data on all sockets */
    while(1){
        #if 0   //masked by mandy @20190603 for cpu rate over high.
        if(DISABLE == pppoe_enabel_flag)
            continue;
        #endif  //ended
        
        rv = ts_pppoe_relay_recvfrom(pkt_buf,&pkt_len,&from_port);
        if(rv <= 0){    //modified by mandy @20190603
            print_err("==>[Error] rv = %d!", rv);
            usleep(1000*10);
            continue;
        }
        
        //print_debug("ts_pppoe_relay_recvfrom done!!");
        ts_pppoe_relay_input(pkt_buf,pkt_len,from_port);


        
    }

    print_err("Error : pppoe realy thread quit!\r\n");
    return NULL;
}



void sw_pppoe_relay_start(void)
{
    int err;
    pthread_t pppoe_relay_input = (pthread_t)NULL;;


    if (ENABLE == thread_flag){
        print_debug("Debug, sw_pppoe_relay_thread is enable!\r\n");
        return;
    }

#ifdef XGE_SUPPORT
    if ((err = pthread_create(&pppoe_relay_input, NULL, 
        sw_pppoe_relay_thread, (void*) NULL)) != 0)
        print_err("couldn't start pppoe realy thread\n");
#endif    
    
    thread_flag  = ENABLE;
    return;
}





