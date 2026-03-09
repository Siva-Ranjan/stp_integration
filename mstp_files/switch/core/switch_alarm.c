/*
 * FileName:         -system_alarm.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           Sammy,  Date: 2018-06-22
 * 
 */

#include "app_types.h"
#include "alarm/alarm_core.h"
#include "ipc_global.h"
#include <time.h>


                                
//int push_event_alarm_system(int alarm_id, char *desc)
int push_event_alarm_switch(unsigned long alarm_id,unsigned long location_type,
                unsigned long port)
{
    alarm_history_entry *entry = NULL;

    int alarm_len = 0;
    time_t rawtime;
    struct tm * timeinfo = NULL;

    if(ALARM_XGE_MASK == ((alarm_id>>24)&0x000000ff)){
        if((1 > port)||(port > ALARM_MAX_XGE_PORT)){
             printf("Erroe: XGE port id is error!\r\n");
             return RT_ERR;
        }
    }else if(ALARM_GE_MASK == ((alarm_id>>24)&0x000000ff)){
        if((1 > port)||(port > ALARM_MAX_GE_PORT)){
             printf("Erroe: GE port id is error!\r\n");
             return RT_ERR;
        }
    }

    alarm_len  = sizeof(alarm_history_entry);
 
    entry = pmalloc(alarm_len);
    if(!entry){
        printf("pmalloc failed. memory error.\r\n");
        return RT_ERR;
    }
    memset(entry, 0x00, alarm_len);

    if (alarm_id == ALARM_ID_SWITCH_PORT_LNK_UP)
       entry->status = 1;
    else
       entry->status = 0;
    
    entry->alarm_id = alarm_id;
    entry->alarm_location = ((location_type<<24)|(port<<16))&0xffff0000;

    time ( &rawtime );
    timeinfo = localtime ( &rawtime );
    /*
    printf("Debug, %s[%d] alarm_id =0x%02x%02x%02x%02x  \r\n",__FUNCTION__,__LINE__,
                                              (entry->alarm_id>>24&0x000000ff),
                                              (entry->alarm_id>>16&0x000000ff), 
                                              (entry->alarm_id>>8&0x000000ff),
                                              (entry->alarm_id&0x000000ff));
    
    printf("Debug, %s[%d] Location =0x%02x%02x%02x%02x  \r\n",__FUNCTION__,__LINE__,
                                              (entry->alarm_location>>24&0x000000ff),
                                              (entry->alarm_location>>16&0x000000ff), 
                                              (entry->alarm_location>>8&0x000000ff),
                                              (entry->alarm_location&0x000000ff));
    
    printf("Debug, time: %02d-%02d-%02d  %02d:%02d:%02d \r\n",timeinfo->tm_year + 1900,
                                                              timeinfo->tm_mon,
                                                              timeinfo->tm_mday,
                                                              timeinfo->tm_hour,
                                                              timeinfo->tm_min,
                                                              timeinfo->tm_sec);
    */
    entry->alarm_year = (timeinfo->tm_year) + 1900;
    entry->alarm_mon  = timeinfo->tm_mon + 1;
    entry->alarm_mday = timeinfo->tm_mday;
    entry->alarm_hour = timeinfo->tm_hour;
    entry->alarm_min  = timeinfo->tm_min;
    entry->alarm_sec  = timeinfo->tm_sec;
    
    ipc_push_event(PUSH_EVENT_ALARM_SWITCH, entry, alarm_len);

    pfree(entry);
    
    return RT_OK;
}





