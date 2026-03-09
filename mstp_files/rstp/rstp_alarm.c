/*
 * FileName:         -system_alarm.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           King Zhu,  Date: 2018-05-20
 * 
 */

#include "app_types.h"
#include "alarm/alarm_core.h"
#include "ipc_global.h"
#include <time.h>
#include <uid_stp.h>

/*
alarm_id:  system alarm id in alarm_core.h
e.g. ALARM_ID_SYSTEM_INIT_OK ( 0x00001002 )
alarm_recover_flag:     TS_ALARM_DISPLAY(show in cli)/TS_ALARM_RECOVER(recover alarm)
*/                        
//int push_event_alarm_system(int alarm_id, char *desc), unsigned int alarm_recover_flag
int push_event_alarm_rstp(int alarm_id, char *desc)
{
    alarm_history_entry *entry = NULL;

    int alarm_len = 0;
    //Add by sammy@2018/6/21 
    time_t rawtime;
    struct tm * timeinfo = NULL;

    if(desc)
      alarm_len  = sizeof(alarm_history_entry) + strlen(desc) + 1;
    else
      alarm_len  = sizeof(alarm_history_entry);
 
    entry = pmalloc(alarm_len);
    if(!entry){
        printf("pmalloc failed. memory error.");
        return -1;
    }
    memset(entry, 0x00, alarm_len);
    
    //entry->alarm_recover_flag = alarm_recover_flag;
    
    entry->alarm_id = alarm_id;
        
    entry->alarm_location = 0xff000000;

    /*Modefine by sammy@2018/6/21
    gettimeofday(&entry->record_stamp, NULL);
    */
    if(desc)
      strcpy(entry->data, desc);
    time ( &rawtime );
    timeinfo = localtime ( &rawtime );
   
    entry->alarm_year = (timeinfo->tm_year) + 1900;
    entry->alarm_mon  = timeinfo->tm_mon + 1;
    entry->alarm_mday = timeinfo->tm_mday;
    entry->alarm_hour = timeinfo->tm_hour;
    entry->alarm_min  = timeinfo->tm_min;
    entry->alarm_sec  = timeinfo->tm_sec;
    
    ipc_push_event(PUSH_EVENT_RSTP_PORT_STATUS_CHANGE, entry, alarm_len);

    pfree(entry);
    
    return RT_OK;
}

static char *
TS_Stp_State2str (RSTP_PORT_STATE stp_port_state, int detail)
{
  if (detail) {               
  switch (stp_port_state) {
    case UID_PORT_DISABLED: return "Disabled";
    case UID_PORT_DISCARDING: return "Discarding";
    case UID_PORT_LEARNING: return "Learning";
    case UID_PORT_FORWARDING: return "Forwarding";
    case UID_PORT_NON_STP:  return "NoStp";
    default:          return "Unknown";
  }
  }

  switch (stp_port_state) {
  case UID_PORT_DISABLED:   return "Dis";
  case UID_PORT_DISCARDING: return "Blk";
  case UID_PORT_LEARNING:   return "Lrn";
  case UID_PORT_FORWARDING: return "Fwd";
  case UID_PORT_NON_STP:    return "Non";
  default:          return "Unk";
  }
}
