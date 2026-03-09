/*
	Create by Bert.lee at 20181130
*/
#include <stdio.h>
#include <stdlib.h>
#include <log.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

#include <pthread.h>
#include <app_types.h>
#include <ipc_global.h>
#include <port_parse.h>
#include <app_global.h>
#include <switch.h>
#include <switch_err.h>
#include <time_stamp.h>

#include <dhcp/ts_dhcp.h>
#include <dhcp/ts_dhcpPkt.h>
#include <bcm/error.h>
#include <bcm/switch.h>
#include <bcm/l2.h>

#include <dhcp/inet.h>
#include <sw_dhcpv4.h>
#include <dhcp/ts_dhcpGlobal.h>
#include <dhcp/dhcp.h>
#include <semaphore.h>
#include <sw_bound.h>
#include <err.h>
#include <pon_config.h>
#include <pon_onu_cmd.h>

/*
	Define
*/
#ifndef sal_memset
#define sal_memset(a, b, c)     memset(a, b, c)
#endif

/*
	global variable
*/
dhcp_logger_t					g_dhcpPkrt_logging;
ts_dhcp_global_config 			g_ts_DhcpGlobalConfig;
//ts_DhcpPktGlobalConf			g_ts_DhcpPktGlbConfig;
ts_dhcp_option60Config  g_ts_DhcpOp60Data[];
/* flag: 0--disable, 1--server, 2--relay */
int g_dhcpv4_server_relay_flag = 0;
int g_dhcpv4_group_id = -1;
int g_dhcpv4_dstport67_entry_id = -1;
int g_dhcpv4_dstport68_entry_id = -1;
int g_relay4_sock = -1;

ts_dhcpv4_relay_client_entry * g_relay4_client_list=NULL;
ts_dhcpv4_relay_upstream * g_relay4_upstream_list=NULL;

ts_dhcpv4_relay_server_entry g_relay4_server_entry={0};

extern const char *g_inband_ifname;
//char * g_default_dhcpv6_server_relay_address = "FF02::1:2";

sem_t g_relay4_client_sem;
extern switch_mng g_switch_data;

int sw_core_get_dhcpv4_mode(void)
{
    return g_dhcpv4_server_relay_flag;
}

/*
	fucntion
*/
int ts_DhcpPtkLogOffOnSet(int flags)
{
	g_dhcpPkrt_logging = flags;
	return 0;
}

int ts_DhcpPtkLogOffOnGet(void)
{
	return g_dhcpPkrt_logging;
}

int ts_CheckDhcpRelayState(void)
{
	return 	g_ts_DhcpGlobalConfig.dhcp_relay_st;
}
int ts_CheckDhcpSnoopingState(void)
{
	return 	g_ts_DhcpGlobalConfig.dhcp_snooping_st;
}
#if defined(TSCH_TS8008) || defined(TSCH_TS8004)
int DhcpLocalServerTimer_PON1(void)
{
	int port_id = 1;
	int ippool_i = 0;
	unsigned char client_ip[4] = {0};
	unsigned char minip=0,maxip=0;
	struct tm *ptr;
	time_t lt;
	ts_dhcpTimerdata nowTimer;
	int year,mon,mday,hour,min,sec;
	int debug_i = 0;
	
	memset(&nowTimer,0,sizeof(ts_dhcpTimerdata));
	while(TS_DHCP_TRUE)
	{
		sleep(1);
		//printf("\r\nport_id(%d), state(%d) \r\n",port_id,g_ts_DhcpGlobalConfig.local_server[port_id].state);
		if(g_ts_DhcpGlobalConfig.local_server[port_id].state == TS_DHCP_STATE_ENABLED)
		{
			minip = g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[3];
			maxip = g_ts_DhcpGlobalConfig.local_server[port_id].end_ip[3];

			
			for(ippool_i=minip; ippool_i<=maxip; ippool_i++)
			{	//printf("\r\nippool_i(%d), flags(%d) \r\n",ippool_i,g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags);
		
				if(g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags == TS_DHCP_TRUE)
				{
					lt =time(NULL);
					ptr=localtime(&lt);
					
					nowTimer.year		= ptr->tm_year+1900;
					nowTimer.mon		= ptr->tm_mon+1;
					nowTimer.mday		= ptr->tm_mday;
					nowTimer.hour		= ptr->tm_hour;
					nowTimer.min		= ptr->tm_min;
					nowTimer.sec		= ptr->tm_sec;
					
					year = nowTimer.year - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.year;
					mon  = nowTimer.mon  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mon;
					mday = nowTimer.mday - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mday;
					hour = nowTimer.hour - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.hour;
					min  = nowTimer.min  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.min;
					sec  = nowTimer.sec  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.sec;

					g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = year*365*24*3600 + mon*31*24*3600 + mday*24*3600 + hour*3600 + min*60 + sec;

					//printf("\r\nippool_i(%d), change_time(%d) \r\n",ippool_i,g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time);
		
					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == 0xffffffff)
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = 0xffffffff;
					}
					else
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time;
					}
					
					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time == g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time )
					{
						/* 清除对应的client地址�?*/
						memset(&g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i],0,sizeof(dhcp_remote_client_info));
						/* 客户端释放后, IP池置�?*/
						memset(&g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i],0x0,sizeof(ts_dhcpIPpoolTable));
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags = TS_DHCP_FLASE;
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time = g_ts_DhcpGlobalConfig.local_server[port_id].leaseTime;
						
						memset(&g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time,0,sizeof(ts_dhcpTimerdata));
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = TS_DHCP_FLASE;
					}
					
				}
			}
			
		}
		
	}
	return TS_DHCP_PKT_OK;
}

int DhcpLocalServerTimer_PON2(void)
{
	int port_id = 2;
	int ippool_i = 0;
	unsigned char client_ip[4] = {0};
	unsigned char minip=0,maxip=0;
	struct tm *ptr;
	time_t lt;
	ts_dhcpTimerdata nowTimer;
	int year,mon,mday,hour,min,sec;
	
	memset(&nowTimer,0,sizeof(ts_dhcpTimerdata));
	while(TS_DHCP_TRUE)
	{
		sleep(1);
		if(g_ts_DhcpGlobalConfig.local_server[port_id].state == TS_DHCP_STATE_ENABLED)
		{
			minip = g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[4];
			maxip = g_ts_DhcpGlobalConfig.local_server[port_id].end_ip[4];

			
			
			for(ippool_i=minip; ippool_i<=maxip; ippool_i++)
			{
				if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == TS_DHCP_PORT_LOCAL_SERVER_LEASE_TIME_UNLIMIT )
				{
					continue;
				}
				
				if(g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags == TS_DHCP_TRUE)
				{
					lt =time(NULL);
					ptr=localtime(&lt);
					
					nowTimer.year		= ptr->tm_year+1900;
					nowTimer.mon		= ptr->tm_mon+1;
					nowTimer.mday		= ptr->tm_mday;
					nowTimer.hour		= ptr->tm_hour;
					nowTimer.min		= ptr->tm_min;
					nowTimer.sec		= ptr->tm_sec;
					
					year = nowTimer.year - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.year;
					mon  = nowTimer.mon  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mon;
					mday = nowTimer.mday - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mday;
					hour = nowTimer.hour - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.hour;
					min  = nowTimer.min  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.min;
					sec  = nowTimer.sec  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.sec;

					g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = year*365*24*3600 + mon*31*24*3600 + mday*24*3600 + hour*3600 + min*60 + sec;

					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == 0xffffffff)
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = 0xffffffff;
					}
					else
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time;
					}
					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time == g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time )
					{
						/* 清除对应的client地址�?*/
						memset(&g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i],0,sizeof(dhcp_remote_client_info));
						/* 客户端释放后, IP池置�?*/
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags = TS_DHCP_FLASE;
						memset(&g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time,0,sizeof(ts_dhcpTimerdata));
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = TS_DHCP_FLASE;
					}
					
				}
				
			}
			
		}
		
	}
	return TS_DHCP_PKT_OK;
}

int DhcpLocalServerTimer_PON3(void)
{
	int port_id = 3;
	int ippool_i = 0;
	unsigned char client_ip[4] = {0};
	unsigned char minip=0,maxip=0;
	struct tm *ptr;
	time_t lt;
	ts_dhcpTimerdata nowTimer;
	int year,mon,mday,hour,min,sec;
	
	memset(&nowTimer,0,sizeof(ts_dhcpTimerdata));
	while(TS_DHCP_TRUE)
	{
		sleep(1);
		if(g_ts_DhcpGlobalConfig.local_server[port_id].state == TS_DHCP_STATE_ENABLED)
		{
			minip = g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[4];
			maxip = g_ts_DhcpGlobalConfig.local_server[port_id].end_ip[4];

			
			
			for(ippool_i=minip; ippool_i<=maxip; ippool_i++)
			{
				if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == TS_DHCP_PORT_LOCAL_SERVER_LEASE_TIME_UNLIMIT )
				{
					continue;
				}
				
				if(g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags == TS_DHCP_TRUE)
				{
					lt =time(NULL);
					ptr=localtime(&lt);
					
					nowTimer.year		= ptr->tm_year+1900;
					nowTimer.mon		= ptr->tm_mon+1;
					nowTimer.mday		= ptr->tm_mday;
					nowTimer.hour		= ptr->tm_hour;
					nowTimer.min		= ptr->tm_min;
					nowTimer.sec		= ptr->tm_sec;
					
					year = nowTimer.year - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.year;
					mon  = nowTimer.mon  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mon;
					mday = nowTimer.mday - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mday;
					hour = nowTimer.hour - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.hour;
					min  = nowTimer.min  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.min;
					sec  = nowTimer.sec  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.sec;

					g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = year*365*24*3600 + mon*31*24*3600 + mday*24*3600 + hour*3600 + min*60 + sec;

					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == 0xffffffff)
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = 0xffffffff;
					}
					else
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time;
					}
					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time == g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time )
					{
						/* 清除对应的client地址�?*/
						memset(&g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i],0,sizeof(dhcp_remote_client_info));
						/* 客户端释放后, IP池置�?*/
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags = TS_DHCP_FLASE;
						memset(&g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time,0,sizeof(ts_dhcpTimerdata));
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = TS_DHCP_FLASE;
					}
					
				}
				
			}
			
		}
		
	}
	return TS_DHCP_PKT_OK;
}

int DhcpLocalServerTimer_PON4(void)
{
	int port_id = 4;
	int ippool_i = 0;
	unsigned char client_ip[4] = {0};
	unsigned char minip=0,maxip=0;
	struct tm *ptr;
	time_t lt;
	ts_dhcpTimerdata nowTimer;
	int year,mon,mday,hour,min,sec;
	
	memset(&nowTimer,0,sizeof(ts_dhcpTimerdata));
	while(TS_DHCP_TRUE)
	{
		sleep(1);
		if(g_ts_DhcpGlobalConfig.local_server[port_id].state == TS_DHCP_STATE_ENABLED)
		{
			minip = g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[4];
			maxip = g_ts_DhcpGlobalConfig.local_server[port_id].end_ip[4];

			if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == TS_DHCP_PORT_LOCAL_SERVER_LEASE_TIME_UNLIMIT )
			{
				continue;
			}
			
			for(ippool_i=minip; ippool_i<=maxip; ippool_i++)
			{
				if(g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags == TS_DHCP_TRUE)
				{
					lt =time(NULL);
					ptr=localtime(&lt);
					
					nowTimer.year		= ptr->tm_year+1900;
					nowTimer.mon		= ptr->tm_mon+1;
					nowTimer.mday		= ptr->tm_mday;
					nowTimer.hour		= ptr->tm_hour;
					nowTimer.min		= ptr->tm_min;
					nowTimer.sec		= ptr->tm_sec;
					
					year = nowTimer.year - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.year;
					mon  = nowTimer.mon  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mon;
					mday = nowTimer.mday - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mday;
					hour = nowTimer.hour - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.hour;
					min  = nowTimer.min  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.min;
					sec  = nowTimer.sec  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.sec;

					g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = year*365*24*3600 + mon*31*24*3600 + mday*24*3600 + hour*3600 + min*60 + sec;

					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == 0xffffffff)
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = 0xffffffff;
					}
					else
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time;
					}
					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time == g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time )
					{
						/* 清除对应的client地址�?*/
						memset(&g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i],0,sizeof(dhcp_remote_client_info));
						/* 客户端释放后, IP池置�?*/
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags = TS_DHCP_FLASE;
						memset(&g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time,0,sizeof(ts_dhcpTimerdata));
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = TS_DHCP_FLASE;
					}
					
				}
			}
			
		}
		
	}
	return TS_DHCP_PKT_OK;
}

int DhcpLocalServerTimer_PON5(void)
{
	int port_id = 5;
	int ippool_i = 0;
	unsigned char client_ip[4] = {0};
	unsigned char minip=0,maxip=0;
	struct tm *ptr;
	time_t lt;
	ts_dhcpTimerdata nowTimer;
	int year,mon,mday,hour,min,sec;
	
	memset(&nowTimer,0,sizeof(ts_dhcpTimerdata));
	while(TS_DHCP_TRUE)
	{
		sleep(1);
		if(g_ts_DhcpGlobalConfig.local_server[port_id].state == TS_DHCP_STATE_ENABLED)
		{
			minip = g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[4];
			maxip = g_ts_DhcpGlobalConfig.local_server[port_id].end_ip[4];

			if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == TS_DHCP_PORT_LOCAL_SERVER_LEASE_TIME_UNLIMIT )
			{
				continue;
			}
			
			for(ippool_i=minip; ippool_i<=maxip; ippool_i++)
			{
				if(g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags == TS_DHCP_TRUE)
				{
					lt =time(NULL);
					ptr=localtime(&lt);
					
					nowTimer.year		= ptr->tm_year+1900;
					nowTimer.mon		= ptr->tm_mon+1;
					nowTimer.mday		= ptr->tm_mday;
					nowTimer.hour		= ptr->tm_hour;
					nowTimer.min		= ptr->tm_min;
					nowTimer.sec		= ptr->tm_sec;
					
					year = nowTimer.year - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.year;
					mon  = nowTimer.mon  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mon;
					mday = nowTimer.mday - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mday;
					hour = nowTimer.hour - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.hour;
					min  = nowTimer.min  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.min;
					sec  = nowTimer.sec  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.sec;

					g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = year*365*24*3600 + mon*31*24*3600 + mday*24*3600 + hour*3600 + min*60 + sec;

					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == 0xffffffff)
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = 0xffffffff;
					}
					else
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time;
					}
					
					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time == g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time )
					{
						/* 清除对应的client地址�?*/
						memset(&g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i],0,sizeof(dhcp_remote_client_info));
						/* 客户端释放后, IP池置�?*/
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags = TS_DHCP_FLASE;
						memset(&g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time,0,sizeof(ts_dhcpTimerdata));
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = TS_DHCP_FLASE;
					}
					
				}
			}
			
		}
		
	}
	return TS_DHCP_PKT_OK;
}

int DhcpLocalServerTimer_PON6(void)
{
	int port_id = 6;
	int ippool_i = 0;
	unsigned char client_ip[4] = {0};
	unsigned char minip=0,maxip=0;
	struct tm *ptr;
	time_t lt;
	ts_dhcpTimerdata nowTimer;
	int year,mon,mday,hour,min,sec;
	
	memset(&nowTimer,0,sizeof(ts_dhcpTimerdata));
	while(TS_DHCP_TRUE)
	{
		sleep(1);
		if(g_ts_DhcpGlobalConfig.local_server[port_id].state == TS_DHCP_STATE_ENABLED)
		{
			minip = g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[4];
			maxip = g_ts_DhcpGlobalConfig.local_server[port_id].end_ip[4];

			if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == TS_DHCP_PORT_LOCAL_SERVER_LEASE_TIME_UNLIMIT )
			{
				continue;
			}
			
			for(ippool_i=minip; ippool_i<=maxip; ippool_i++)
			{
				if(g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags == TS_DHCP_TRUE)
				{
					lt =time(NULL);
					ptr=localtime(&lt);
					
					nowTimer.year		= ptr->tm_year+1900;
					nowTimer.mon		= ptr->tm_mon+1;
					nowTimer.mday		= ptr->tm_mday;
					nowTimer.hour		= ptr->tm_hour;
					nowTimer.min		= ptr->tm_min;
					nowTimer.sec		= ptr->tm_sec;
					
					year = nowTimer.year - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.year;
					mon  = nowTimer.mon  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mon;
					mday = nowTimer.mday - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mday;
					hour = nowTimer.hour - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.hour;
					min  = nowTimer.min  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.min;
					sec  = nowTimer.sec  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.sec;

					g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = year*365*24*3600 + mon*31*24*3600 + mday*24*3600 + hour*3600 + min*60 + sec;

					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == 0xffffffff)
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = 0xffffffff;
					}
					else
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time;
					}
					
					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time == g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time )
					{
						/* 清除对应的client地址�?*/
						memset(&g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i],0,sizeof(dhcp_remote_client_info));
						/* 客户端释放后, IP池置�?*/
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags = TS_DHCP_FLASE;
						memset(&g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time,0,sizeof(ts_dhcpTimerdata));
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = TS_DHCP_FLASE;
					}
					
				}
			}
			
		}
		
	}
	return TS_DHCP_PKT_OK;
}

int DhcpLocalServerTimer_PON7(void)
{
	int port_id = 7;
	int ippool_i = 0;
	unsigned char client_ip[4] = {0};
	unsigned char minip=0,maxip=0;
	struct tm *ptr;
	time_t lt;
	ts_dhcpTimerdata nowTimer;
	int year,mon,mday,hour,min,sec;
	
	memset(&nowTimer,0,sizeof(ts_dhcpTimerdata));
	while(TS_DHCP_TRUE)
	{
		sleep(1);
		if(g_ts_DhcpGlobalConfig.local_server[port_id].state == TS_DHCP_STATE_ENABLED)
		{
			minip = g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[4];
			maxip = g_ts_DhcpGlobalConfig.local_server[port_id].end_ip[4];

			if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == TS_DHCP_PORT_LOCAL_SERVER_LEASE_TIME_UNLIMIT )
			{
				continue;
			}
			
			for(ippool_i=minip; ippool_i<=maxip; ippool_i++)
			{
				if(g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags == TS_DHCP_TRUE)
				{
					lt =time(NULL);
					ptr=localtime(&lt);
					
					nowTimer.year		= ptr->tm_year+1900;
					nowTimer.mon		= ptr->tm_mon+1;
					nowTimer.mday		= ptr->tm_mday;
					nowTimer.hour		= ptr->tm_hour;
					nowTimer.min		= ptr->tm_min;
					nowTimer.sec		= ptr->tm_sec;
					
					year = nowTimer.year - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.year;
					mon  = nowTimer.mon  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mon;
					mday = nowTimer.mday - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mday;
					hour = nowTimer.hour - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.hour;
					min  = nowTimer.min  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.min;
					sec  = nowTimer.sec  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.sec;

					g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = year*365*24*3600 + mon*31*24*3600 + mday*24*3600 + hour*3600 + min*60 + sec;

					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == 0xffffffff)
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = 0xffffffff;
					}
					else
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time;
					}
					
					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time == g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time )
					{
						/* 清除对应的client地址�?*/
						memset(&g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i],0,sizeof(dhcp_remote_client_info));
						/* 客户端释放后, IP池置�?*/
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags = TS_DHCP_FLASE;
						memset(&g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time,0,sizeof(ts_dhcpTimerdata));
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = TS_DHCP_FLASE;
					}
					
				}
			}
			
		}
		
	}
	return TS_DHCP_PKT_OK;
}

int DhcpLocalServerTimer_PON8(void)
{
	int port_id = 8;
	int ippool_i = 0;
	unsigned char client_ip[4] = {0};
	unsigned char minip=0,maxip=0;
	struct tm *ptr;
	time_t lt;
	ts_dhcpTimerdata nowTimer;
	int year,mon,mday,hour,min,sec;
	
	memset(&nowTimer,0,sizeof(ts_dhcpTimerdata));
	while(TS_DHCP_TRUE)
	{
		sleep(1);
		if(g_ts_DhcpGlobalConfig.local_server[port_id].state == TS_DHCP_STATE_ENABLED)
		{
			minip = g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[4];
			maxip = g_ts_DhcpGlobalConfig.local_server[port_id].end_ip[4];

			if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == TS_DHCP_PORT_LOCAL_SERVER_LEASE_TIME_UNLIMIT )
			{
				continue;
			}
			
			for(ippool_i=minip; ippool_i<=maxip; ippool_i++)
			{
				if(g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags == TS_DHCP_TRUE)
				{
					lt =time(NULL);
					ptr=localtime(&lt);
					
					nowTimer.year		= ptr->tm_year+1900;
					nowTimer.mon		= ptr->tm_mon+1;
					nowTimer.mday		= ptr->tm_mday;
					nowTimer.hour		= ptr->tm_hour;
					nowTimer.min		= ptr->tm_min;
					nowTimer.sec		= ptr->tm_sec;
					
					year = nowTimer.year - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.year;
					mon  = nowTimer.mon  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mon;
					mday = nowTimer.mday - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mday;
					hour = nowTimer.hour - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.hour;
					min  = nowTimer.min  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.min;
					sec  = nowTimer.sec  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.sec;

					g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = year*365*24*3600 + mon*31*24*3600 + mday*24*3600 + hour*3600 + min*60 + sec;

					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == 0xffffffff)
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = 0xffffffff;
					}
					else
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time;
					}
					
					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time == g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time )
					{
						/* 清除对应的client地址�?*/
						memset(&g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i],0,sizeof(dhcp_remote_client_info));
						/* 客户端释放后, IP池置�?*/
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags = TS_DHCP_FLASE;
						memset(&g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time,0,sizeof(ts_dhcpTimerdata));
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = TS_DHCP_FLASE;
					}
					
				}
			}
			
		}
		
	}
	return TS_DHCP_PKT_OK;
}

int DhcpLocalServerTimer_GE1(void)
{
	int port_id = 9;
	int ippool_i = 0;
	unsigned char client_ip[4] = {0};
	unsigned char minip=0,maxip=0;
	struct tm *ptr;
	time_t lt;
	ts_dhcpTimerdata nowTimer;
	int year,mon,mday,hour,min,sec;
	
	memset(&nowTimer,0,sizeof(ts_dhcpTimerdata));
	while(TS_DHCP_TRUE)
	{
		sleep(1);
		if(g_ts_DhcpGlobalConfig.local_server[port_id].state == TS_DHCP_STATE_ENABLED)
		{
			minip = g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[4];
			maxip = g_ts_DhcpGlobalConfig.local_server[port_id].end_ip[4];

			if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == TS_DHCP_PORT_LOCAL_SERVER_LEASE_TIME_UNLIMIT )
			{
				continue;
			}
			
			for(ippool_i=minip; ippool_i<=maxip; ippool_i++)
			{
				if(g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags == TS_DHCP_TRUE)
				{
					lt =time(NULL);
					ptr=localtime(&lt);
					
					nowTimer.year		= ptr->tm_year+1900;
					nowTimer.mon		= ptr->tm_mon+1;
					nowTimer.mday		= ptr->tm_mday;
					nowTimer.hour		= ptr->tm_hour;
					nowTimer.min		= ptr->tm_min;
					nowTimer.sec		= ptr->tm_sec;
					
					year = nowTimer.year - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.year;
					mon  = nowTimer.mon  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mon;
					mday = nowTimer.mday - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mday;
					hour = nowTimer.hour - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.hour;
					min  = nowTimer.min  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.min;
					sec  = nowTimer.sec  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.sec;

					g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = year*365*24*3600 + mon*31*24*3600 + mday*24*3600 + hour*3600 + min*60 + sec;

					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == 0xffffffff)
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = 0xffffffff;
					}
					else
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time;
					}
					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time == g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time )
					{
						/* 清除对应的client地址�?*/
						memset(&g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i],0,sizeof(dhcp_remote_client_info));
						/* 客户端释放后, IP池置�?*/
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags = TS_DHCP_FLASE;
						memset(&g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time,0,sizeof(ts_dhcpTimerdata));
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = TS_DHCP_FLASE;
					}
					
				}
			}
			
		}
		
	}
	return TS_DHCP_PKT_OK;
}

int DhcpLocalServerTimer_GE2(void)
{
	int port_id = 10;
	int ippool_i = 0;
	unsigned char client_ip[4] = {0};
	unsigned char minip=0,maxip=0;
	struct tm *ptr;
	time_t lt;
	ts_dhcpTimerdata nowTimer;
	int year,mon,mday,hour,min,sec;
	
	memset(&nowTimer,0,sizeof(ts_dhcpTimerdata));
	while(TS_DHCP_TRUE)
	{
		sleep(1);
		if(g_ts_DhcpGlobalConfig.local_server[port_id].state == TS_DHCP_STATE_ENABLED)
		{
			minip = g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[4];
			maxip = g_ts_DhcpGlobalConfig.local_server[port_id].end_ip[4];

			if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == TS_DHCP_PORT_LOCAL_SERVER_LEASE_TIME_UNLIMIT )
			{
				continue;
			}
			
			for(ippool_i=minip; ippool_i<=maxip; ippool_i++)
			{
				if(g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags == TS_DHCP_TRUE)
				{
					lt =time(NULL);
					ptr=localtime(&lt);
					
					nowTimer.year		= ptr->tm_year+1900;
					nowTimer.mon		= ptr->tm_mon+1;
					nowTimer.mday		= ptr->tm_mday;
					nowTimer.hour		= ptr->tm_hour;
					nowTimer.min		= ptr->tm_min;
					nowTimer.sec		= ptr->tm_sec;
					
					year = nowTimer.year - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.year;
					mon  = nowTimer.mon  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mon;
					mday = nowTimer.mday - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mday;
					hour = nowTimer.hour - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.hour;
					min  = nowTimer.min  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.min;
					sec  = nowTimer.sec  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.sec;

					g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = year*365*24*3600 + mon*31*24*3600 + mday*24*3600 + hour*3600 + min*60 + sec;

					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == 0xffffffff)
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = 0xffffffff;
					}
					else
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time;
					}
					
					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time == g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time )
					{
						/* 清除对应的client地址�?*/
						memset(&g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i],0,sizeof(dhcp_remote_client_info));
						/* 客户端释放后, IP池置�?*/
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags = TS_DHCP_FLASE;
						memset(&g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time,0,sizeof(ts_dhcpTimerdata));
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = TS_DHCP_FLASE;
					}
					
				}
			}
			
		}
		
	}
	return TS_DHCP_PKT_OK;
}

int DhcpLocalServerTimer_GE3(void)
{
	int port_id = 11;
	int ippool_i = 0;
	unsigned char client_ip[4] = {0};
	unsigned char minip=0,maxip=0;
	struct tm *ptr;
	time_t lt;
	ts_dhcpTimerdata nowTimer;
	int year,mon,mday,hour,min,sec;
	
	memset(&nowTimer,0,sizeof(ts_dhcpTimerdata));
	while(TS_DHCP_TRUE)
	{
		sleep(1);
		if(g_ts_DhcpGlobalConfig.local_server[port_id].state == TS_DHCP_STATE_ENABLED)
		{
			minip = g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[4];
			maxip = g_ts_DhcpGlobalConfig.local_server[port_id].end_ip[4];

			if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == TS_DHCP_PORT_LOCAL_SERVER_LEASE_TIME_UNLIMIT )
			{
				continue;
			}
			
			for(ippool_i=minip; ippool_i<=maxip; ippool_i++)
			{
				if(g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags == TS_DHCP_TRUE)
				{
					lt =time(NULL);
					ptr=localtime(&lt);
					
					nowTimer.year		= ptr->tm_year+1900;
					nowTimer.mon		= ptr->tm_mon+1;
					nowTimer.mday		= ptr->tm_mday;
					nowTimer.hour		= ptr->tm_hour;
					nowTimer.min		= ptr->tm_min;
					nowTimer.sec		= ptr->tm_sec;
					
					year = nowTimer.year - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.year;
					mon  = nowTimer.mon  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mon;
					mday = nowTimer.mday - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mday;
					hour = nowTimer.hour - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.hour;
					min  = nowTimer.min  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.min;
					sec  = nowTimer.sec  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.sec;

					g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = year*365*24*3600 + mon*31*24*3600 + mday*24*3600 + hour*3600 + min*60 + sec;

					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == 0xffffffff)
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = 0xffffffff;
					}
					else
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time;
					}
					
					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time == g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time )
					{
						/* 清除对应的client地址�?*/
						memset(&g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i],0,sizeof(dhcp_remote_client_info));
						/* 客户端释放后, IP池置�?*/
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags = TS_DHCP_FLASE;
						memset(&g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time,0,sizeof(ts_dhcpTimerdata));
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = TS_DHCP_FLASE;
					}
					
				}
			}
			
		}
		
	}
	return TS_DHCP_PKT_OK;
}
int DhcpLocalServerTimer_GE4(void)
{
	int port_id = 12;
	int ippool_i = 0;
	unsigned char client_ip[4] = {0};
	unsigned char minip=0,maxip=0;
	struct tm *ptr;
	time_t lt;
	ts_dhcpTimerdata nowTimer;
	int year,mon,mday,hour,min,sec;
	
	memset(&nowTimer,0,sizeof(ts_dhcpTimerdata));
	while(TS_DHCP_TRUE)
	{
		sleep(1);
		if(g_ts_DhcpGlobalConfig.local_server[port_id].state == TS_DHCP_STATE_ENABLED)
		{
			minip = g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[4];
			maxip = g_ts_DhcpGlobalConfig.local_server[port_id].end_ip[4];

			if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == TS_DHCP_PORT_LOCAL_SERVER_LEASE_TIME_UNLIMIT )
			{
				continue;
			}
			
			for(ippool_i=minip; ippool_i<=maxip; ippool_i++)
			{
				if(g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags == TS_DHCP_TRUE)
				{
					lt =time(NULL);
					ptr=localtime(&lt);
					
					nowTimer.year		= ptr->tm_year+1900;
					nowTimer.mon		= ptr->tm_mon+1;
					nowTimer.mday		= ptr->tm_mday;
					nowTimer.hour		= ptr->tm_hour;
					nowTimer.min		= ptr->tm_min;
					nowTimer.sec		= ptr->tm_sec;
					
					year = nowTimer.year - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.year;
					mon  = nowTimer.mon  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mon;
					mday = nowTimer.mday - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mday;
					hour = nowTimer.hour - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.hour;
					min  = nowTimer.min  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.min;
					sec  = nowTimer.sec  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.sec;

					g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = year*365*24*3600 + mon*31*24*3600 + mday*24*3600 + hour*3600 + min*60 + sec;

					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == 0xffffffff)
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = 0xffffffff;
					}
					else
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time;
					}
					
					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time == g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time )
					{
						/* 清除对应的client地址�?*/
						memset(&g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i],0,sizeof(dhcp_remote_client_info));
						/* 客户端释放后, IP池置�?*/
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags = TS_DHCP_FLASE;
						memset(&g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time,0,sizeof(ts_dhcpTimerdata));
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = TS_DHCP_FLASE;
					}
					
				}
			}
			
		}
		
	}
	return TS_DHCP_PKT_OK;
}
#ifdef XGE_SUPPORT
int DhcpLocalServerTimer_XGE1(void)
{
	int port_id = 13;
	int ippool_i = 0;
	unsigned char client_ip[4] = {0};
	unsigned char minip=0,maxip=0;
	struct tm *ptr;
	time_t lt;
	ts_dhcpTimerdata nowTimer;
	int year,mon,mday,hour,min,sec;
	
	memset(&nowTimer,0,sizeof(ts_dhcpTimerdata));
	while(TS_DHCP_TRUE)
	{
		sleep(1);
		if(g_ts_DhcpGlobalConfig.local_server[port_id].state == TS_DHCP_STATE_ENABLED)
		{
			minip = g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[4];
			maxip = g_ts_DhcpGlobalConfig.local_server[port_id].end_ip[4];

			if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == TS_DHCP_PORT_LOCAL_SERVER_LEASE_TIME_UNLIMIT )
			{
				continue;
			}
			
			for(ippool_i=minip; ippool_i<=maxip; ippool_i++)
			{
				if(g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags == TS_DHCP_TRUE)
				{
					lt =time(NULL);
					ptr=localtime(&lt);
					
					nowTimer.year		= ptr->tm_year+1900;
					nowTimer.mon		= ptr->tm_mon+1;
					nowTimer.mday		= ptr->tm_mday;
					nowTimer.hour		= ptr->tm_hour;
					nowTimer.min		= ptr->tm_min;
					nowTimer.sec		= ptr->tm_sec;
					
					year = nowTimer.year - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.year;
					mon  = nowTimer.mon  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mon;
					mday = nowTimer.mday - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mday;
					hour = nowTimer.hour - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.hour;
					min  = nowTimer.min  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.min;
					sec  = nowTimer.sec  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.sec;

					g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = year*365*24*3600 + mon*31*24*3600 + mday*24*3600 + hour*3600 + min*60 + sec;

					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == 0xffffffff)
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = 0xffffffff;
					}
					else
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time;
					}

					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time == g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time )
					{
						/* 清除对应的client地址�?*/
						memset(&g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i],0,sizeof(dhcp_remote_client_info));
						/* 客户端释放后, IP池置�?*/
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags = TS_DHCP_FLASE;
						memset(&g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time,0,sizeof(ts_dhcpTimerdata));
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = TS_DHCP_FLASE;
					}
					
				}
			}
			
		}
		
	}
	return TS_DHCP_PKT_OK;
}

int DhcpLocalServerTimer_XGE2(void)
{
	int port_id = 14;
	int ippool_i = 0;
	unsigned char client_ip[4] = {0};
	unsigned char minip=0,maxip=0;
	struct tm *ptr;
	time_t lt;
	ts_dhcpTimerdata nowTimer;
	int year,mon,mday,hour,min,sec;
	
	memset(&nowTimer,0,sizeof(ts_dhcpTimerdata));
	while(TS_DHCP_TRUE)
	{
		sleep(1);
		if(g_ts_DhcpGlobalConfig.local_server[port_id].state == TS_DHCP_STATE_ENABLED)
		{
			minip = g_ts_DhcpGlobalConfig.local_server[port_id].start_ip[4];
			maxip = g_ts_DhcpGlobalConfig.local_server[port_id].end_ip[4];

			if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == TS_DHCP_PORT_LOCAL_SERVER_LEASE_TIME_UNLIMIT )
			{
				continue;
			}
			
			for(ippool_i=minip; ippool_i<=maxip; ippool_i++)
			{
				if(g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags == TS_DHCP_TRUE)
				{
					lt =time(NULL);
					ptr=localtime(&lt);
					
					nowTimer.year		= ptr->tm_year+1900;
					nowTimer.mon		= ptr->tm_mon+1;
					nowTimer.mday		= ptr->tm_mday;
					nowTimer.hour		= ptr->tm_hour;
					nowTimer.min		= ptr->tm_min;
					nowTimer.sec		= ptr->tm_sec;
					
					year = nowTimer.year - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.year;
					mon  = nowTimer.mon  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mon;
					mday = nowTimer.mday - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.mday;
					hour = nowTimer.hour - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.hour;
					min  = nowTimer.min  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.min;
					sec  = nowTimer.sec  - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time.sec;

					g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = year*365*24*3600 + mon*31*24*3600 + mday*24*3600 + hour*3600 + min*60 + sec;

					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time == 0xffffffff)
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = 0xffffffff;
					}
					else
					{
						g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i].lease_time = g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time - g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time;
					}
					
					if( g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time == g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].total_time )
					{
						/* 清除对应的client地址�?*/
						memset(&g_ts_DhcpGlobalConfig.Remote_client[port_id][ippool_i],0,sizeof(dhcp_remote_client_info));
						/* 客户端释放后, IP池置�?*/
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].flags = TS_DHCP_FLASE;
						memset(&g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].curr_time,0,sizeof(ts_dhcpTimerdata));
						g_ts_DhcpGlobalConfig.ipPool[port_id][ippool_i].change_time = TS_DHCP_FLASE;
					}
					
				}
			}
			
		}
		
	}
	return TS_DHCP_PKT_OK;
}
#endif /*XGE_SUPPORT*/
#endif /*TSCH_TS8008*/

void ts_MacaddressTranslate(unsigned char *s_mac, unsigned char *d_mac)
{
	d_mac[0]	= s_mac[0];
	d_mac[1]	= s_mac[1];
	d_mac[2]	= s_mac[2];
	d_mac[3]	= s_mac[3];
	d_mac[4]	= s_mac[4];
	d_mac[5]	= s_mac[5];
}

void ts_IPaddressTranslate(unsigned char *s_ip, unsigned char *d_ip)
{
	if (d_ip != NULL &&  s_ip !=NULL)
	{
	d_ip[0]	= s_ip[0];
	d_ip[1]	= s_ip[1];
	d_ip[2]	= s_ip[2];
	d_ip[3]	= s_ip[3];
	}
}

int sw_dhcp_ipstr_to_numeric (const char* _str, int * _addr)
{      
	const char* index;     
 	unsigned char* addr = (unsigned char*) _addr;     
 	int isnumeric = 1;      
	int i = 3;     
 	*_addr = 0;            
 	index = _str;       
	while  ((*index) && (isnumeric)) 
 	{             
 		if (isdigit  ((unsigned char) *index))                    
  			addr [i] = addr [i] * 10 + (*index  - '0');  
		// big-endian               
		else if (*index == '.') 
		{                     
			 i --;                      
			if (i == -1) 
			isnumeric = 0;              
 		} 
		else                      
			 isnumeric = 0;              
			 index ++;       
	}              
		 if (isnumeric && i)  return -1;   // error       
		 if (isnumeric)  return 0; // successful 

}

/****************************************************************************************
Function	: sw_cmd_dhcp_init
Describe	: init 
Author		: Bert.lee
Date		: 2018/11/30
*****************************************************************************************/
int ts_sw_dhcp_init(void)
{
	int dhcs_gid = 0;  //dhcp server group id
	int port_id = 1;
	int i=0;
    ts_uint32 temp_ip;
	ts_uint8 temp_str[20] = {0};
	
	//#ifdef TSCH_TS8008
	#if 0
	pthread_t   dhcp_client_timer_pon1; 
	pthread_t   dhcp_client_timer_pon2; 
	pthread_t   dhcp_client_timer_pon3; 
	pthread_t   dhcp_client_timer_pon4; 
	pthread_t   dhcp_client_timer_pon5; 
	pthread_t   dhcp_client_timer_pon6; 
	pthread_t   dhcp_client_timer_pon7; 
	pthread_t   dhcp_client_timer_pon8; 
	pthread_t	dhcp_client_timer_ge1;
	pthread_t	dhcp_client_timer_ge2;
	pthread_t	dhcp_client_timer_ge3;
	pthread_t	dhcp_client_timer_ge4;
	#ifdef XGE_SUPPORT
		pthread_t	dhcp_client_timer_xge1;
		pthread_t	dhcp_client_timer_xge2;
	#endif /*XGE_SUPPORT*/	
	#endif /*TSCH_TS8008*/
	
	g_dhcpPkrt_logging = DCHP_LOGGING_OUTPUT_OFF;
	
	memset(&g_ts_DhcpGlobalConfig,0,sizeof(ts_dhcp_global_config));

	bcm_switch_control_set(0, bcmSwitchDhcpPktToCpu, DISABLE);
	bcm_switch_control_set(0, bcmSwitchDhcpPktDrop, DISABLE);

	/*thread*/
	
	
	//default configuration
	g_ts_DhcpGlobalConfig.dhcp_mode_fd 			= TS_DHCP_MODE_L2_FORWARD;
	g_ts_DhcpGlobalConfig.dhcp_snooping_st		= TS_DHCP_STATE_DISABLED;
	g_ts_DhcpGlobalConfig.dhcp_relay_st			= TS_DHCP_STATE_DISABLED;
	//ts_dhcp_global_config
	
	memset(g_ts_DhcpGlobalConfig.dhcs_ip,0,sizeof(ts_dhcp_server_group));
	
	for( dhcs_gid=DHCP_MIN_V1; dhcs_gid<=DHCP_SERVER_IP_GROUP_MAX_INDEX; dhcs_gid++ )
	{
		g_ts_DhcpGlobalConfig.dhcs_ip[dhcs_gid].flags = TS_DHCP_SERVER_GROUPID_NONE;
	}

	//memset(&g_ts_DhcpPktGlbConfig,0,sizeof(ts_DhcpPktGlobalConf));

	/* INIT Global option82 action default keep*/
	g_ts_DhcpGlobalConfig.dop82_mode	= TS_DOP82_MODE_KEEP;

	/* INIT option60 action default keep*/
	for(port_id=1;port_id<=TS_ALL_PORT_MAX_NUMBER;port_id++){
		g_ts_DhcpGlobalConfig.dhoption[port_id].op60_act = TS_DHOP_ACTION_KEEP;
	}

	/* dhcpRelay option60 default keep*/
	memset(&g_ts_DhcpGlobalConfig.RelayOp,0,sizeof(ts_dhcp_optionConfig));
	g_ts_DhcpGlobalConfig.RelayOp.op_act = TS_DHOP_ACTION_KEEP;
	

	/* dhcpSnooping option82 default keep*/
	memset(&g_ts_DhcpGlobalConfig.SnoopingOp,0,sizeof(ts_dhcp_optionConfig));
	g_ts_DhcpGlobalConfig.SnoopingOp.op_act = TS_DHOP_ACTION_KEEP;
	
	/* init dhcp snooping trust disable*/
		for(port_id=1;port_id<=TS_ALL_PORT_MAX_NUMBER;port_id++){
			
			g_ts_DhcpGlobalConfig.dhcp_snooping[port_id].trust_en = DHCP_SNOOPING_TRUST_DISABLED;
			//ts_dhcpSnoopingTrustSet(port_id, DHCP_SNOOPING_TRUST_DISABLED);
		}

	//printf("111dhcp_snooping[14].trust_en(%d)\r\n",g_ts_DhcpGlobalConfig.dhcp_snooping[14].trust_en);
	/* init local port dhcp server*/
	for(port_id=1;port_id<=TS_ALL_PORT_MAX_NUMBER;port_id++){
		memset(&g_ts_DhcpGlobalConfig.local_server[port_id],0,sizeof(ts_dhcpConfigPortLocalServer));
		sprintf(g_ts_DhcpGlobalConfig.local_server[port_id].domain_name,"%s", "ts8008.name");
		g_ts_DhcpGlobalConfig.local_server[port_id].dnsMode = TS_DHCP_DNS_MODE_MANUAL;
		g_ts_DhcpGlobalConfig.local_server[port_id].leaseTime = TS_DHCP_PORT_LOCAL_SERVER_LEASE_TIME_UNLIMIT;

		g_ts_DhcpGlobalConfig.local_server[port_id].dhs1[0] = 0x8;
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs1[1] = 0x8;
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs1[2] = 0x8;
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs1[3] = 0x8;

		g_ts_DhcpGlobalConfig.local_server[port_id].dhs2[0] = 0x6;
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs2[1] = 0x6;
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs2[2] = 0x6;
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs2[3] = 0x6;

		g_ts_DhcpGlobalConfig.local_server[port_id].dhs3[0] = 0x3;
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs3[1] = 0x3;
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs3[2] = 0x3;
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs3[3] = 0x3;
#if 0
	#if 0
		sscanf(TS_DHCP_PORT_LOCAL_SERVER_DNS1_DEFAULT,"%d.%d.%d.%d", &g_ts_DhcpGlobalConfig.local_server[port_id].dhs1[0],
				&g_ts_DhcpGlobalConfig.local_server[port_id].dhs1[1],
				&g_ts_DhcpGlobalConfig.local_server[port_id].dhs1[2],
				&g_ts_DhcpGlobalConfig.local_server[port_id].dhs1[3]);
	#endif
		temp_ip = 0x0;
		memset(temp_str,0,20);
		sprintf(temp_str,"%s",TS_DHCP_PORT_LOCAL_SERVER_DNS1_DEFAULT);
		ts_ipstr_to_numeric(temp_str,&temp_ip);
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs1[0] = (temp_ip>>24)0xff;
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs1[1] = (temp_ip>>16)0xff;
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs1[2] = (temp_ip>>8)0xff;
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs1[3] = (temp_ip)0xff;
		
	#if 0	
		sscanf(TS_DHCP_PORT_LOCAL_SERVER_DNS2_DEFAULT,"%d.%d.%d.%d", &g_ts_DhcpGlobalConfig.local_server[port_id].dhs1[0],
				&g_ts_DhcpGlobalConfig.local_server[port_id].dhs2[1],
				&g_ts_DhcpGlobalConfig.local_server[port_id].dhs2[2],
				&g_ts_DhcpGlobalConfig.local_server[port_id].dhs2[3]);
	#endif
		temp_ip = 0x0;
		ts_ipstr_to_numeric(TS_DHCP_PORT_LOCAL_SERVER_DNS2_DEFAULT,&temp_ip);
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs2[0] = (temp_ip>>24)0xff;
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs2[1] = (temp_ip>>16)0xff;
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs2[2] = (temp_ip>>8)0xff;
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs2[3] = (temp_ip)0xff;

	#if 0	
		sscanf(TS_DHCP_PORT_LOCAL_SERVER_DNS3_DEFAULT,"%d.%d.%d.%d", &g_ts_DhcpGlobalConfig.local_server[port_id].dhs1[0],
				&g_ts_DhcpGlobalConfig.local_server[port_id].dhs3[1],
				&g_ts_DhcpGlobalConfig.local_server[port_id].dhs3[2],
				&g_ts_DhcpGlobalConfig.local_server[port_id].dhs3[3]);
	#endif
		temp_ip = 0x0;
		ts_ipstr_to_numeric(TS_DHCP_PORT_LOCAL_SERVER_DNS3_DEFAULT,&temp_ip);
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs3[0] = (temp_ip>>24)0xff;
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs3[1] = (temp_ip>>16)0xff;
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs3[2] = (temp_ip>>8)0xff;
		g_ts_DhcpGlobalConfig.local_server[port_id].dhs3[3] = (temp_ip)0xff;
#endif

		
	}

	

	/*init ip pool table*/
	for(port_id=1;port_id<=TS_ALL_PORT_MAX_NUMBER;port_id++){
		
		//memset(g_ts_DhcpGlobalConfig.ipPool[port_id],0,sizeof(ts_dhcpIPpoolTable));
		for(i=1;i<TS_DHCP_PORT_IP_POOL_MAX_LEN;i++)
		{	
			/*1-254*/
			memset(&g_ts_DhcpGlobalConfig.ipPool[port_id][i],0,sizeof(ts_dhcpIPpoolTable));
			g_ts_DhcpGlobalConfig.ipPool[port_id][i].flags = TS_DHCP_FLASE;
		}
	}
	//printf("555dhcp_snooping[14].trust_en(%d)\r\n",g_ts_DhcpGlobalConfig.dhcp_snooping[14].trust_en);
	
	/*Init Remate client */
	for(port_id=1;port_id<=TS_ALL_PORT_MAX_NUMBER;port_id++)
	{	
		for(i=1;i<TS_DHCP_PORT_IP_POOL_MAX_LEN;i++)
		{
			memset(&g_ts_DhcpGlobalConfig.Remote_client[port_id][i],0,sizeof(dhcp_remote_client_info));
		}
	}

	//printf("666dhcp_snooping[14].trust_en(%d)\r\n",g_ts_DhcpGlobalConfig.dhcp_snooping[14].trust_en);


	//#ifdef TSCH_TS8008
	#if 0
	printf("\r\nDhcp client timer thread init...");

		if (0 != pthread_create(&dhcp_client_timer_pon1, NULL, (void*)DhcpLocalServerTimer_PON1, (void*)NULL))
		{
				printf("pthread_create(dhcp_client_timer_pon1) failed.");
		}
		if (0 != pthread_create(&dhcp_client_timer_pon2, NULL, (void*)DhcpLocalServerTimer_PON2, (void*)NULL))
		{
				printf("pthread_create(dhcp_client_timer_pon2) failed.");
		}
		if (0 != pthread_create(&dhcp_client_timer_pon3, NULL, (void*)DhcpLocalServerTimer_PON3, (void*)NULL))
		{
				printf("pthread_create(dhcp_client_timer_pon3) failed.");
		}
		if (0 != pthread_create(&dhcp_client_timer_pon4, NULL, (void*)DhcpLocalServerTimer_PON4, (void*)NULL))
		{
				printf("pthread_create(dhcp_client_timer_pon4) failed.");
		}
		if (0 != pthread_create(&dhcp_client_timer_pon5, NULL, (void*)DhcpLocalServerTimer_PON5, (void*)NULL))
		{
				printf("pthread_create(dhcp_client_timer_pon5) failed.");
		}
		if (0 != pthread_create(&dhcp_client_timer_pon6, NULL, (void*)DhcpLocalServerTimer_PON6, (void*)NULL))
		{
				printf("pthread_create(dhcp_client_timer_pon6) failed.");
		}
		if (0 != pthread_create(&dhcp_client_timer_pon7, NULL, (void*)DhcpLocalServerTimer_PON7, (void*)NULL))
		{
				printf("pthread_create(dhcp_client_timer_pon7) failed.");
		}
		if (0 != pthread_create(&dhcp_client_timer_pon8, NULL, (void*)DhcpLocalServerTimer_PON8, (void*)NULL))
		{
				printf("pthread_create(dhcp_client_timer_pon8) failed.");
		}
		if (0 != pthread_create(&dhcp_client_timer_ge1, NULL, (void*)DhcpLocalServerTimer_GE1, (void*)NULL))
		{
				printf("pthread_create(dhcp_client_timer_ge1) failed.");
		}
		if (0 != pthread_create(&dhcp_client_timer_ge2, NULL, (void*)DhcpLocalServerTimer_GE2, (void*)NULL))
		{
				printf("pthread_create(dhcp_client_timer_ge2) failed.");
		}
		if (0 != pthread_create(&dhcp_client_timer_ge3, NULL, (void*)DhcpLocalServerTimer_GE3, (void*)NULL))
		{
				printf("pthread_create(dhcp_client_timer_ge3) failed.");
		}
		if (0 != pthread_create(&dhcp_client_timer_ge4, NULL, (void*)DhcpLocalServerTimer_GE4, (void*)NULL))
		{
				printf("pthread_create(dhcp_client_timer_ge4) failed.");
		}
		#ifdef XGE_SUPPORT
		if (0 != pthread_create(&dhcp_client_timer_xge1, NULL, (void*)DhcpLocalServerTimer_XGE1, (void*)NULL))
		{
				printf("pthread_create(dhcp_client_timer_xge1) failed.");
		}
		if (0 != pthread_create(&dhcp_client_timer_xge2, NULL, (void*)DhcpLocalServerTimer_XGE2, (void*)NULL))
		{
				printf("pthread_create(dhcp_client_timer_xge2) failed.");
		}
		#endif /*XGE_SUPPORT*/
	printf("[Done]\r\n");	
	#endif /*TSCH_TS8008*/
	
	//printf("999dhcp_snooping[14].trust_en(%d)\r\n",g_ts_DhcpGlobalConfig.dhcp_snooping[14].trust_en);
	//
	return RT_OK;
	
}
int ts_ArpReplyforwardModeGet(ts_int32 *arp_mode)
{
	ipc_t rc = IPC_OK;
	bcm_switch_control_t type;
	int unit = 0;
	
	type = bcmSwitchArpReplyToCpu;
		
	rc = bcm_switch_control_get(  unit, type ,  arp_mode);
	if(rc !=BCM_E_NONE)
	{
		print_err("Error: Get arp reply mode faild. (rc(%d)",rc);
		return IPC_ERROR;
	}
	
	return RT_OK;
}
#if 0

int ts_sw_dhcpv4_packet_redirect_to_uplink()
{
	int rv = 0;
	int  ether_data, ether_mask;
	bcm_pbmp_t	InPorts_data;
	bcm_pbmp_t	InPorts_mask;
	bcm_pbmp_t	redirectPorts_data;
	bcm_pbmp_t	redirectPorts_mask;
	bcm_port_t	bcm_port;
	bcm_mac_t	mac_data, mac_mask;
	UINT8 port;

	if(g_dhcpv4_server_relay_flag != 0 && g_dhcpv4_entry_id != -1){
		rv = bcm_field_entry_destroy(0, g_dhcpv4_entry_id);
		if(rv != 0){
			fprintf(stderr,"==>%s():[Error] entry_destroy fail, rv = %d!\r\n", __func__, rv);
			return rv;
		}

		g_dhcpv4_entry_id = -1;
	}

	if(g_dhcpv4_server_relay_flag == 0 && g_dhcpv4_entry_id != -1){		
		print_debug("g_dhcpv4_entry_id already existed,g_dhcpv4_server_relay_flag=%d,g_dhcpv4_entry_id=%d", g_dhcpv4_server_relay_flag, g_dhcpv4_entry_id);
		return 0;
	}

	rv = bcm_field_entry_create(0, g_dhcpv4_group_id, &g_dhcpv4_entry_id);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] entry_create fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	BCM_PBMP_CLEAR(InPorts_mask);
	BCM_PBMP_NEGATE(InPorts_mask, InPorts_mask);
	BCM_PBMP_CLEAR(InPorts_data);
	//gpon port
	for(port = 1; port <= SYS_PON_PORT_MAX; port++){
		bcm_port = ponif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
	}

	BCM_PBMP_CLEAR(redirectPorts_data);
	BCM_PBMP_NEGATE(redirectPorts_mask, redirectPorts_mask);
	BCM_PBMP_CLEAR(redirectPorts_data);
	//ge
	for(port = 1; port <= SYS_SW_GE_PORT_MAX; port++){
		bcm_port = geif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(redirectPorts_data, bcm_port);
	}
	//xge
	for(port = 1; port <= SYS_SW_XGE_PORT_MAX; port++){
		bcm_port = xgeif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(redirectPorts_data, bcm_port);
	}

	rv = bcm_field_qualify_InPorts(0, g_dhcpv4_entry_id, InPorts_data, InPorts_mask);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] qualify_InPorts fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	mac_data[0] = 0x33;
	mac_data[1] = 0x33;
	mac_data[2] = 0x00;
	mac_data[3] = 0x01;
	mac_data[4] = 0x00;
	mac_data[5] = 0x02;

	mac_mask[0] = 0xFF;
	mac_mask[1] = 0xFF;
	mac_mask[2] = 0xFF;
	mac_mask[3] = 0xFF;
	mac_mask[4] = 0xFF;
	mac_mask[5] = 0xFF;
	rv = bcm_field_qualify_DstMac(0, g_dhcpv4_entry_id, mac_data, mac_mask);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] qualify_DstMac fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	rv = bcm_field_action_ports_add(0, g_dhcpv4_entry_id, bcmFieldActionRedirectPbmp, redirectPorts_data);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] action_add fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	rv = bcm_field_entry_install(0, g_dhcpv4_entry_id);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] entry_install fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	return 0;
}
#endif

/*
1. client(68) --> server(67)
2. server(67) --> relay agent(67)
*/
int cancel_ts_sw_dhcpv4_dstport67_packet_to_cpu(void)
{
	int rv = 0;
	if(g_dhcpv4_dstport67_entry_id != -1){
		rv = bcm_field_entry_destroy(0, g_dhcpv4_dstport67_entry_id);
		if(rv != 0){
			print_err("[Error] bcm_field_entry_destroy fail, rv = %d,%s!\r\n", rv, bcm_errmsg(rv));
			return rv;
		}
		g_dhcpv4_dstport67_entry_id = -1;
	}
	
	return rv;
}

/*
server(67) --> client(68)
*/
int cancel_ts_sw_dhcpv4_dstport68_packet_to_cpu(void)
{
	int rv = 0;
	if(g_dhcpv4_dstport68_entry_id != -1){
		rv = bcm_field_entry_destroy(0, g_dhcpv4_dstport68_entry_id);
		if(rv != 0){
			print_err("[Error] bcm_field_entry_destroy fail, rv = %d,%s!\r\n", rv, bcm_errmsg(rv));
			return rv;
		}
		g_dhcpv4_dstport68_entry_id = -1;
	}
	
	return rv;
}

/*
1. client(68) --> server(67)
2. server(67) --> relay agent(67)
*/
int ts_sw_dhcpv4_dstport67_packet_to_cpu(void)
{
	int rv = 0;
	bcm_pbmp_t	InPorts_data;
	bcm_pbmp_t	InPorts_mask;
	bcm_pbmp_t	redirectPorts_data;
	bcm_pbmp_t	redirectPorts_mask;
	bcm_port_t	bcm_port;
	bcm_mac_t	mac_data, mac_mask;
	UINT8	port, prot, prot_mask;
	uint16	ether_type, ether_mask;
	bcm_l4_port_t l4Port_data, l4Port_mask;
	
	if(g_dhcpv4_server_relay_flag == 0 && g_dhcpv4_dstport67_entry_id != -1){
		rv = bcm_field_entry_destroy(0, g_dhcpv4_dstport67_entry_id);
		if(rv != 0){
			print_err("[Error] bcm_field_entry_destroy fail, rv = %d,%s!\r\n", rv, bcm_errmsg(rv));
			return rv;
		}

		g_dhcpv4_dstport67_entry_id = -1;
	}

	if(g_dhcpv4_server_relay_flag != 0 && g_dhcpv4_dstport67_entry_id != -1){
		print_debug("g_dhcpv4_dstport67_entry_id already existed,g_dhcpv4_server_relay_flag=%d,g_dhcpv4_dstport67_entry_id=%d", g_dhcpv4_server_relay_flag, g_dhcpv4_dstport67_entry_id);
		return 0;
	}

	rv = bcm_field_entry_create(0, g_dhcpv4_group_id, &g_dhcpv4_dstport67_entry_id);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] entry_create fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	BCM_PBMP_CLEAR(InPorts_mask);
	BCM_PBMP_NEGATE(InPorts_mask, InPorts_mask);
	BCM_PBMP_CLEAR(InPorts_data);
	//gpon port
	for(port = 1; port <= SYS_PON_PORT_MAX; port++){
		bcm_port = ponif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
	}
	for(port = 1; port <= SYS_SW_GE_PORT_MAX; port++){
		bcm_port = geif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
	}
    //xge
	for(port = 1; port <= SYS_SW_XGE_PORT_MAX; port++){
		bcm_port = xgeif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
	}
	
	rv = bcm_field_qualify_InPorts(0, g_dhcpv4_dstport67_entry_id, InPorts_data, InPorts_mask);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] bcm_field_qualify_InPorts fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	ether_type = 0x0800;
	ether_mask = 0xFFFF;
	rv = bcm_field_qualify_EtherType(0, g_dhcpv4_dstport67_entry_id, ether_type, ether_mask);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] bcm_field_qualify_EtherType fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}
#if 0	
	prot = 17;	//udp
	prot_mask = 0xFF;
	rv = bcm_field_qualify_IpProtocol(0, g_dhcpv4_entry_id, prot, prot_mask);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] bcm_field_qualify_IpProtocol fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}
#endif	
	//l4Port_data = 68;	//dhcp client
	l4Port_data = 67;	//dhcp server
	l4Port_mask = 0xFFFFFFFF;
	rv = bcm_field_qualify_L4DstPort(0, g_dhcpv4_dstport67_entry_id, l4Port_data, l4Port_mask);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] bcm_field_qualify_L4DstPort fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}
/**
	//l4Port_data = 68;	//dhcp client
	l4Port_data = 67;	//dhcp server
	l4Port_mask = 0xFFFFFFFF;
	rv = bcm_field_qualify_L4SrcPort(0, g_dhcpv4_entry_id, l4Port_data, l4Port_mask);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] bcm_field_qualify_L4SrcPort fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}
**/
#if 0
	rv = bcm_field_action_add(0, g_dhcpv4_entry_id, bcmFieldActionCopyToCpu, 0, 0);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] action_add fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}
#else
	rv = bcm_field_action_add(0, g_dhcpv4_dstport67_entry_id, bcmFieldActionCosQCpuNew, 7, 0);	//queue 7 for dhcp relay
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] action_add fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}
#endif

	rv = bcm_field_entry_install(0, g_dhcpv4_dstport67_entry_id);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] entry_install fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}
/**
	rv = bcm_switch_control_set(0, bcmSwitchDhcpPktToCpu, ENABLE);
    if(rv != BCM_E_NONE){
		//bcm_field_entry_remove(int unit, bcm_field_entry_t entry);
		bcm_field_entry_destroy(0, g_dhcpv4_entry_id);
		g_dhcpv4_entry_id = -1;
        print_err("bcmSwitchDhcpPktToCpu failed[%d].", rv);
        return IPC_ERROR;
    }
**/
	return 0;
}

/*
server(67) --> client(68)
*/
int ts_sw_dhcpv4_dstport68_packet_to_cpu(void)
{
	int rv = 0;
	bcm_pbmp_t	InPorts_data;
	bcm_pbmp_t	InPorts_mask;
	bcm_pbmp_t	redirectPorts_data;
	bcm_pbmp_t	redirectPorts_mask;
	bcm_port_t	bcm_port;
	bcm_mac_t	mac_data, mac_mask;
	UINT8	port, prot, prot_mask;
	uint16	ether_type, ether_mask;
	bcm_l4_port_t l4Port_data, l4Port_mask;
	
	if(g_dhcpv4_server_relay_flag == 0 && g_dhcpv4_dstport68_entry_id != -1){
		rv = bcm_field_entry_destroy(0, g_dhcpv4_dstport68_entry_id);
		if(rv != 0){
			print_err("[Error] bcm_field_entry_destroy fail, rv = %d,%s!\r\n", rv, bcm_errmsg(rv));
			return rv;
		}

		g_dhcpv4_dstport68_entry_id = -1;
	}

	if(g_dhcpv4_server_relay_flag != 0 && g_dhcpv4_dstport68_entry_id != -1){
		print_debug("g_dhcpv4_dstport67_entry_id already existed,g_dhcpv4_server_relay_flag=%d,g_dhcpv4_dstport67_entry_id=%d", g_dhcpv4_server_relay_flag, g_dhcpv4_dstport67_entry_id);
		return 0;
	}

	rv = bcm_field_entry_create(0, g_dhcpv4_group_id, &g_dhcpv4_dstport68_entry_id);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] entry_create fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	BCM_PBMP_CLEAR(InPorts_mask);
	BCM_PBMP_NEGATE(InPorts_mask, InPorts_mask);
	BCM_PBMP_CLEAR(InPorts_data);
#if 0
	//gpon port
	for(port = 1; port <= SYS_PON_PORT_MAX; port++){
		bcm_port = ponif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
	}
#endif
	for(port = 1; port <= SYS_SW_GE_PORT_MAX; port++){
		bcm_port = geif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
	}
    //xge
	for(port = 1; port <= SYS_SW_XGE_PORT_MAX; port++){
		bcm_port = xgeif_panel_to_sw(port);
		BCM_PBMP_PORT_ADD(InPorts_data, bcm_port);
	}

	rv = bcm_field_qualify_InPorts(0, g_dhcpv4_dstport68_entry_id, InPorts_data, InPorts_mask);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] bcm_field_qualify_InPorts fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	ether_type = 0x0800;
	ether_mask = 0xFFFF;
	rv = bcm_field_qualify_EtherType(0, g_dhcpv4_dstport68_entry_id, ether_type, ether_mask);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] bcm_field_qualify_EtherType fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}
#if 0	
	prot = 17;	//udp
	prot_mask = 0xFF;
	rv = bcm_field_qualify_IpProtocol(0, g_dhcpv4_entry_id, prot, prot_mask);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] bcm_field_qualify_IpProtocol fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}
#endif	
	l4Port_data = 68;	//dhcp client
	//l4Port_data = 67;	//dhcp server
	l4Port_mask = 0xFFFFFFFF;
	rv = bcm_field_qualify_L4DstPort(0, g_dhcpv4_dstport68_entry_id, l4Port_data, l4Port_mask);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] bcm_field_qualify_L4DstPort fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}
/**
	//l4Port_data = 68;	//dhcp client
	l4Port_data = 67;	//dhcp server
	l4Port_mask = 0xFFFFFFFF;
	rv = bcm_field_qualify_L4SrcPort(0, g_dhcpv4_entry_id, l4Port_data, l4Port_mask);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] bcm_field_qualify_L4SrcPort fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}
**/
#if 0
	rv = bcm_field_action_add(0, g_dhcpv4_entry_id, bcmFieldActionCopyToCpu, 0, 0);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] action_add fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}
#else
	rv = bcm_field_action_add(0, g_dhcpv4_dstport68_entry_id, bcmFieldActionCosQCpuNew, 7, 0);	//queue 7 for dhcp relay
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] action_add fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}
#endif

	rv = bcm_field_entry_install(0, g_dhcpv4_dstport68_entry_id);
	if(rv != 0){
		fprintf(stderr,"==>%s():[Error] entry_install fail, rv = %d!\r\n", __func__, rv);
		return rv;
	}

	return 0;
}



int ts_dhcpv4_group_create(void)
{
	int rv = 0;
    bcm_field_qset_t    qset;
    bcm_field_qualify_t qual;
    bcm_field_group_t   gid;

	#if 0
    BCM_FIELD_QSET_INIT(qset);
    BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyInPorts);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyEtherType);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyIpProtocol);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyL4SrcPort);
	BCM_FIELD_QSET_ADD(qset, bcmFieldQualifyL4DstPort);	
	
    rv = bcm_field_group_create(0, qset, BCM_FIELD_GROUP_PRIO_ANY, &gid);
    if(rv != 0){
        print_err("[Error] group_create fail, rv = %d,%s!\r\n", rv, bcm_errmsg(rv));
        return rv;
    }
    g_dhcpv4_group_id = gid;
	#else
	g_dhcpv4_group_id = sw_core_acl_internal_group_get();
	#endif
	print_debug("dhcpv4 group create success,g_dhcpv4_group_id=%d", g_dhcpv4_group_id);

	return 0;
}

/*delete gem field*/
uint32 ts_pkt_del_gem(uint8 *data_buf, uint32 *data_len)
{
    uint8 *pbuf = NULL, *pbuf_out = NULL;
    uint8 data_out[2048] = {0};
    uint32 len_temp = 0;
    
    if(NULL == data_buf || NULL == data_len ){
        print_err("==>Error, delete packet gem fail.");
        return FALSE;
    } 
    
    pbuf = data_buf;
    pbuf_out = data_out;
    len_temp = *data_len;
    print_debug("len_temp = %d",len_temp);
    
    memcpy(pbuf_out, pbuf, 12);// mac
    pbuf += 12;
    pbuf_out += 12;
    
    if( 0x92==data_buf[12] && 0x00==data_buf[13]){
        pbuf +=4;
        len_temp -= 4;
        print_debug("len_temp = %d",len_temp);
    }
    
    memcpy(pbuf_out, pbuf, len_temp-12);
    memcpy(data_buf, data_out, len_temp);
    *data_len = len_temp;

    print_debug("data_len = %d",*data_len);
    
    return TRUE;
}

uint32 ts_pkt_add_gem(uint8 *data_src, uint32 *data_len, uint8 *data_dst)
{
    uint8 *psrc = NULL, *pdst = NULL;
    uint32 len_temp = 0;
    
    if( (NULL == data_src)  || (NULL == data_dst) || NULL == data_len ){
        print_err("==>Error, add packet gem fail.");
        return FALSE;
    } 
    
    psrc = data_src;
    pdst = data_dst;
    len_temp = *data_len;
    
    memcpy(pdst, psrc, 12);// mac
    psrc += 12;
    pdst += 12;

    memset(pdst++, 0x92, 1);
    memset(pdst++, 0x00, 1);
    memset(pdst++, 0x0f, 1);
    memset(pdst++, 0xff, 1);     
    len_temp += 4;
    
    memcpy(pdst, psrc, len_temp-12);
    *data_len = len_temp;
    
    return TRUE;
}



void * sw_DHCPv4_relay_thread(void * arg)
{
	int ret, len, payload, dhcp4_len;
	unsigned short srcport;
	struct iaddr srcip4={0};
	unsigned char dhcpv4_data[SW_PKT_PROTOCOL_MSG_LEN] = {0};
	unsigned int  dhcpv4_size;
	sw_packet_msg *msg = NULL;
	ts_dhcpv4_relay_client_entry *temp, *next;
	ts_dhcpv4_relay_client_entry relay_entry;
	ts_dhcpv4_relay_upstream * upstream;
    unsigned int dhcp_len;
	
	print_debug("sw_DHCPv4_relay_thread start");
#if 1
	while(250){
		if(g_dhcpv4_server_relay_flag == 0){
			time_wait(TIME_DELAY_1S);
			continue;
		}

		memset(&relay_entry, 0, sizeof(relay_entry));
		ret = DHCPv4_common_queue_receive(dhcpv4_data, &dhcpv4_size, &relay_entry);
		if(ret <= 0){
			time_wait(TIME_DELAY_100MS);
			continue;
		}		
		print_debug("DHCPv4_common_queue_receive success,ret=%d", ret);

        if(g_dhcpv4_server_relay_flag == TS_DHCP_MODE_L3_RELAY)//l3 relay
        {
            print_debug("dhcp l3 relay\r\n");
            
    		if(g_relay4_sock < 0){
    			print_debug("relay4 socket not init,just drop the DHCPv4 packet");
    			time_wait(TIME_DELAY_100MS);
    			continue;
    		}
    		
    		//srcmac
    		memcpy(&relay_entry.mac, dhcpv4_data+6, 6);

    		//srcip
    		srcip4.len = 4;
    		memcpy(srcip4.iabuf, dhcpv4_data+34, 4);
    		relay_entry.srcip = srcip4;
    		//print_debug("entry.srcip=%s,srcip=%s", piaddr(relay_entry.srcip), piaddr(srcip6));

    		//flowlabel
    		//relay_entry.flowlabel = dhcpv6_data[22]<<24 | dhcpv6_data[23]<<16 | dhcpv6_data[24]<<8 | dhcpv6_data[25];

    		//srcport
    		//srcport = dhcpv6_data[62]<<8 | dhcpv6_data[63];
    		srcport = *((unsigned short*)(dhcpv4_data+42));
    		
    		//payload len
    		payload = dhcpv4_data[46]<<8 | dhcpv4_data[47];
    		dhcp4_len = payload - 8;	//8:udp header

    		//dhcpv6 packet
    		//memset(dhcpv6_pkt, 0, sizeof(dhcpv6_pkt));		
    		//memcpy(dhcpv6_pkt, dhcpv6_data+70, dhcp6_len);
    		//print_debug("Going to wait semaphore");
    		/**/
    		semaphore_wait(&g_relay4_client_sem);
    		
    		for(temp=g_relay4_client_list; temp; temp=temp->next){
    			if(!memcmp(temp->mac, relay_entry.mac, sizeof(relay_entry.mac))){
    				print_debug("hit client_list(%p),mac=%02X:%02X:%02X:%02X:%02X:%02X,srcip=%s,oldip=%s", temp, 
    						temp->mac[0], temp->mac[1], temp->mac[2], temp->mac[3], temp->mac[4], temp->mac[5], 
    						piaddr(relay_entry.srcip), piaddr(temp->srcip));
    				relay_entry.next = temp->next;
    				memcpy(temp, &relay_entry, sizeof(relay_entry));
    				//temp->next = next;
    				temp->refcount++;
    				temp->timeout = 0;
    				break;
    			}
    		}		

    		if(NULL == temp){
    			temp = (ts_dhcpv4_relay_client_entry*)malloc(sizeof(ts_dhcpv4_relay_client_entry));
    			if(temp == NULL){
    				print_err("dhcpv4 packet malloc failed");
    				time_wait(TIME_DELAY_100MS);			
    				semaphore_post(&g_relay4_client_sem);
    				continue;
    			}			
    			memset(temp, 0, sizeof(ts_dhcpv4_relay_client_entry));
    			memcpy(temp, &relay_entry, sizeof(ts_dhcpv4_relay_client_entry));
    			temp->refcount = 1;
    			temp->next = g_relay4_client_list;
    			g_relay4_client_list = temp;			
    			print_debug("new client(%p),gem=%hu,srcip=%s,oldip=%s", temp, temp->inner_vlan, piaddr(relay_entry.srcip), piaddr(temp->srcip));
    		}

    		semaphore_post(&g_relay4_client_sem);
    		/**/
#if 0
    		upstream = (ts_dhcpv4_relay_upstream*)malloc(sizeof(ts_dhcpv4_relay_upstream));
    		if(upstream == NULL){
    			print_err("dhcpv4 packet malloc failed");
    			time_wait(TIME_DELAY_100MS);
    			continue;
    		}
    		memset(upstream, 0, sizeof(ts_dhcpv4_relay_upstream));
    		
    		upstream->data = (unsigned char*)malloc(dhcp4_len*sizeof(unsigned char));
    		if(NULL == upstream->data){
    			print_err("dhcpv6 packet malloc failed");
    			free(upstream);
    			time_wait(TIME_DELAY_100MS);
    			continue;
    		}
    		memset(upstream->data, 0, dhcp4_len*sizeof(unsigned char));

    		memcpy(upstream->data, dhcpv4_data+50, dhcp4_len);
    		upstream->data_len = dhcp4_len;
    		upstream->src_port = srcport;
    		upstream->src_addr = srcip4;
    		//upstream->client = temp;
    		
    		upstream->next = g_relay4_upstream_list;
    		g_relay4_upstream_list = upstream;
#endif
    		ts_do_relay4(dhcpv4_data+50, dhcp4_len, srcport, srcip4, temp);
        }
        else if(g_dhcpv4_server_relay_flag == TS_DHCP_MODE_L2_RELAY)//l2 relay
        {
            print_debug("dhcp l2 relay\r\n");
            print_debug("dhcpv4_size  = %d", dhcpv4_size);
            print_debug("gem_id  = %d, port_id = %d", relay_entry.gem_id, relay_entry.port_id);
            
            //ts_pkt_del_gem(dhcpv4_data, &dhcpv4_size);
    		//payload len
    		//payload = dhcpv4_data[46]<<8 | dhcpv4_data[47];
    		//dhcp4_len = payload - 8;	//8:udp header

            if(relay_entry.gem_id)/*from ONU*/
            {
                //srcmac
        		memcpy(&relay_entry.mac, dhcpv4_data+6, 6);

        		//srcip
        		srcip4.len = 4;
        		memcpy(srcip4.iabuf, dhcpv4_data+34, 4);
        		relay_entry.srcip = srcip4;
        		//print_debug("entry.srcip=%s,srcip=%s", piaddr(relay_entry.srcip), piaddr(srcip6));

        		//flowlabel
        		//relay_entry.flowlabel = dhcpv6_data[22]<<24 | dhcpv6_data[23]<<16 | dhcpv6_data[24]<<8 | dhcpv6_data[25];

        		//srcport
        		//srcport = dhcpv6_data[62]<<8 | dhcpv6_data[63];
        		srcport = *((unsigned short*)(dhcpv4_data+42));
        		
        		//payload len
        		payload = dhcpv4_data[46]<<8 | dhcpv4_data[47];
        		dhcp4_len = payload - 8;	//8:udp header

        		//dhcpv6 packet
        		//memset(dhcpv6_pkt, 0, sizeof(dhcpv6_pkt));		
        		//memcpy(dhcpv6_pkt, dhcpv6_data+70, dhcp6_len);
        		//print_debug("Going to wait semaphore");
        		/**/
        		semaphore_wait(&g_relay4_client_sem);
        		
        		for(temp=g_relay4_client_list; temp; temp=temp->next){
        			if(!memcmp(temp->mac, relay_entry.mac, sizeof(relay_entry.mac))){
        				print_debug("hit client_list(%p),mac=%02X:%02X:%02X:%02X:%02X:%02X,srcip=%s,oldip=%s", temp, 
        						temp->mac[0], temp->mac[1], temp->mac[2], temp->mac[3], temp->mac[4], temp->mac[5], 
        						piaddr(relay_entry.srcip), piaddr(temp->srcip));
        				relay_entry.next = temp->next;
        				memcpy(temp, &relay_entry, sizeof(relay_entry));
        				//temp->next = next;
        				temp->refcount++;
        				temp->timeout = 0;
        				break;
        			}
        		}		

        		if(NULL == temp){
        			temp = (ts_dhcpv4_relay_client_entry*)malloc(sizeof(ts_dhcpv4_relay_client_entry));
        			if(temp == NULL){
        				print_err("dhcpv4 packet malloc failed");
        				time_wait(TIME_DELAY_100MS);			
        				semaphore_post(&g_relay4_client_sem);
        				continue;
        			}			
        			memset(temp, 0, sizeof(ts_dhcpv4_relay_client_entry));
        			memcpy(temp, &relay_entry, sizeof(ts_dhcpv4_relay_client_entry));
        			temp->refcount = 1;
        			temp->next = g_relay4_client_list;
        			g_relay4_client_list = temp;			
        			print_debug("new client(%p),gem=%hu,srcip=%s,oldip=%s", temp, temp->inner_vlan, piaddr(relay_entry.srcip), piaddr(temp->srcip));
        		}

        		semaphore_post(&g_relay4_client_sem);    
                
                ts_do_l2_relay_to_server(dhcpv4_data, dhcpv4_size, &relay_entry);
            }
            else
                ts_do_l2_relay_to_client(dhcpv4_data, dhcpv4_size, &relay_entry);
            

#if 0
            print_debug("payload dhcp4_len  = %d", dhcp4_len);
    		
            if(g_relay4_server_entry.option82_state){
                if (!(dhcp_len = add_relay_agent_options(dhcpv4_data+50, dhcp4_len, &relay_entry)))
                    return;
            }

            print_debug("add_relay_agent_options dhcp_len  = %d", dhcp_len);

            
            dhcpv4_size = dhcpv4_size + dhcp_len -dhcp4_len - 28 - 4;
            print_debug("before ts_pkt_del_gem dhcpv4_size  = %d", dhcpv4_size);
            
            ts_pkt_del_gem(dhcpv4_data, &dhcpv4_size);
            print_debug("after  ts_pkt_del_gem dhcpv4_size  = %d", dhcpv4_size);
            
            int port ;
            int phy_port;
            for(port = SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MIN; port <= SYS_PON_PORT_MAX+SYS_SW_GE_PORT_MAX; port++)
            {
                phy_port = if_panel_to_sw(port);
               	ret = ts_sw_core_tx_api(phy_port, dhcpv4_data, dhcpv4_size, relay_entry.vlan_id, 0, 1);
            	print_debug("tx packet complete,port_id=%d,phy_port=%d,vlan_id=%d,ret=%d", port,phy_port,relay_entry.vlan_id, ret);           
                 
            }
#endif
        }
		else if(g_dhcpv4_server_relay_flag == TS_DHCP_MODE_SNOOPING)    //dhcp snooping
		{
            sw_dhcpSnoopDb_entry_t dhcpSnoopDbEntry = {0};

		    dhcpSnoopDbEntry.gem_id = relay_entry.gem_id;
		    dhcpSnoopDbEntry.inner_vlan = relay_entry.inner_vlan;
		    dhcpSnoopDbEntry.vlan_id = relay_entry.vlan_id;
		    dhcpSnoopDbEntry.port_id = relay_entry.port_id;
		    
            print_debug("[DHCPv4] gem_id=%d,inner_vlan=%d,vlan_id=%d,port_id=%d"
                        , relay_entry.gem_id,relay_entry.inner_vlan,relay_entry.vlan_id,relay_entry.port_id);

            sw_dhcp_snoop_packet_process(dhcpv4_data, dhcpv4_size, &dhcpSnoopDbEntry);
		}
	}
#endif
	return (void *)0;
}

int ts_close_relay4_socket(void)
{
	if(g_relay4_sock > 0){
		close(g_relay4_sock);
		g_relay4_sock = -1;
	}

	return 0;
}

int ts_create_relay4_socket(struct in_addr ipaddr)
{
	int rv=0,opt;
	unsigned char ipbuf[40]={0};
	struct timeval tv;
	struct sockaddr_in addr={0};
	
	g_relay4_sock = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
	if (g_relay4_sock < 0) {
		print_err("Can't create dhcp socket");
		return -1;
	}
	print_debug("sockfd=%d,Going to band ip:%s", g_relay4_sock, inet_ntop(AF_INET, (const void *)&ipaddr, ipbuf, sizeof(ipbuf)));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(67);
	addr.sin_addr = ipaddr;
	
	if(rv = bind(g_relay4_sock, (struct sockaddr *)&addr, sizeof(struct sockaddr_in)) < 0){
		print_err("bind failed:%m");
		close(g_relay4_sock);
		g_relay4_sock = -1;
		return rv;
	}
	
	opt = 1;
	rv = setsockopt(g_relay4_sock, SOL_SOCKET, SO_BROADCAST, &opt, sizeof(opt));
	if(rv < 0){
		print_err("setsockopt failed:%m");
		close(g_relay4_sock);
		g_relay4_sock = -1;
		return rv;
	}
	
#if 0
	int on = 1;
#ifdef IPV6_RECVPKTINFO
	/* RFC3542 */
	if (0 != (rv=setsockopt(g_relay6_sock, IPPROTO_IPV6, IPV6_RECVPKTINFO, &on, sizeof(on)))) {
		print_err("setsockopt: IPV6_RECVPKTINFO: %m");
		close(g_relay6_sock);
		g_relay6_sock = -1;
		return rv;
	}
#else
	/* RFC2292 */
	if (0 != (rv=setsockopt(g_relay6_sock, IPPROTO_IPV6, IPV6_PKTINFO, &on, sizeof(on)))) {
		print_err("setsockopt: IPV6_PKTINFO: %m");
		close(g_relay6_sock);
		g_relay6_sock = -1;
		return rv;
	}
#endif
#endif
	memset(&tv, 0, sizeof(struct timeval));
	tv.tv_sec  = 3;  
    tv.tv_usec = 0;
    rv = setsockopt(g_relay4_sock, SOL_SOCKET, SO_SNDTIMEO, (char*)&tv, sizeof(tv));
    if(rv){
        //print_err("==>[Error] setsockopt SO_SNDTIMEO fail, rv = %d!", rv);
        goto SOCK_EXIT;
    }
	//print_err("22222222222222222222222");
	rv = setsockopt(g_relay4_sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    if(rv){
        //print_err("==>[Error] setsockopt SO_RCVTIMEO fail, rv = %d!", rv);
        goto SOCK_EXIT;
    }

	return rv;

SOCK_EXIT:
	close(g_relay4_sock);
	g_relay4_sock = -1;
	return rv;

}

void * sw_DHCPv4_relay_receive_task(void * arg)
{
	int result;
	struct sockaddr_in from={0};
	struct in_addr to={0};
	struct iaddr ifrom={0};
	unsigned int if_idx = 0;
	unsigned char buf[2000]={0};
	struct dhcp_packet * packet;
	ts_dhcpv4_relay_client_entry client={0};
	ts_dhcpv4_relay_client_entry *next, *prev;

	while(250){
		if(g_dhcpv4_server_relay_flag == 0 || g_relay4_sock < 0){
			//print_debug("relay4 socket not init,just drop the DHCPv4 packet");
			time_wait(TIME_DELAY_100MS);
			continue;
		}
		memset(buf, 0, sizeof(buf));
		result = ts_receive_packet(buf, sizeof(buf), &from, &to, &if_idx);
		if (result <= 0) {
			//print_err("ts_receive_packet() failed on %m");
			continue;
		}
		print_debug("receive packet success,sin_port=%u", ntohs(from.sin_port));

		packet = (struct dhcp_packet*)buf;
		semaphore_wait(&g_relay4_client_sem);
	
		if(g_relay4_client_list == NULL){
			print_debug("no client yet");
			semaphore_post(&g_relay4_client_sem);
			continue;
		}
		
		if(!memcmp(g_relay4_client_list->mac, &packet->chaddr, sizeof(g_relay4_client_list->mac))){
			memcpy(&client, g_relay4_client_list, sizeof(ts_dhcpv4_relay_client_entry));

		}else{
			for(prev=g_relay4_client_list,next=prev->next; next; prev=prev->next,next=prev->next){
				if(!memcmp(next->mac, &packet->chaddr, sizeof(g_relay4_client_list->mac))){
					memcpy(&client, next, sizeof(ts_dhcpv4_relay_client_entry));
					break;
				}
			}

			if(client.inner_vlan == 0){
				print_debug("not found that client");
				semaphore_post(&g_relay4_client_sem);
				continue;
			}
		}	

		semaphore_post(&g_relay4_client_sem);
		ifrom.len = 4;
		memcpy(ifrom.iabuf, &from.sin_addr, ifrom.len);
		ts_do_relay4(buf, result, from.sin_port, ifrom, &client);
		//ts_do_packet6(buf, result, from.sin6_port, &ifrom);
	}
	
	return (void *)0;
}

void * sw_DHCPv4_relay_send_task(void * arg)
{
	ts_dhcpv4_relay_upstream *prev, *next;

	while(250){
		if(g_dhcpv4_server_relay_flag == 0 || g_relay4_sock < 0){
			//print_debug("relay6 socket not init,just drop the DHCPv6 packet");
			time_wait(TIME_DELAY_100MS);
			continue;
		}

		if(NULL == g_relay4_upstream_list){
			time_wait(TIME_DELAY_100MS);
			continue;
		}

		if(g_relay4_upstream_list->next == NULL){	//just one
			prev = g_relay4_upstream_list;
			ts_do_relay4((struct dhcp_packet*)prev->data, prev->data_len, prev->src_port, prev->src_addr, NULL);			
			free(g_relay4_upstream_list);
			g_relay4_upstream_list = NULL;
		}else{	//tow or more
			for(prev=g_relay4_upstream_list,next=prev->next; next->next; prev=prev->next,next=next->next){
				//do nothing
			}

			ts_do_relay4((struct dhcp_packet*)next->data, next->data_len, next->src_port, next->src_addr, NULL);
			free(next);
			prev->next = NULL;
		}		
	}

	return (void *)0;
}


int ts_sw_dhcpv4_init()
{
    int rv = 0;
	unsigned remote_id[6] = {0};
    int thread_id, send_thread, recv_thread;

    sw_dhcp_snooping_init();

	rv = semaphore_init_with_true(&g_relay4_client_sem);
	if(rv < 0){
		print_err("ts_sw_dhcpv4_init failed");
		return -1;
	}
	
	rv = ts_dhcpv4_group_create();
	if(rv != 0){
        print_err("==>:[Error] group_create fail, rv = %d!\r\n", rv);
        return rv;
    }
#if 0
	memset(&g_relay4_server_entry, 0, sizeof(g_relay4_server_entry));
	sw_vlan_inband_virtual_if_mac_gen(remote_id);
	memcpy(g_relay4_server_entry.remote_id, remote_id, sizeof(remote_id));
	g_relay4_server_entry.remote_id_len = sizeof(remote_id);
	g_relay4_server_entry.circuit_default = 1;
#endif
    if ((rv = pthread_create(&thread_id, NULL, sw_DHCPv4_relay_thread, NULL)) != 0){		
        print_err("couldn't start sw_DHCPv4_relay_thread\n");
    }
	print_debug("ts_sw_dhcpv4_init success");
#if 0
	if ((rv = pthread_create(&send_thread, NULL, sw_DHCPv4_relay_send_task, NULL)) != 0){		//upsteam
        print_err("couldn't start sw_DHCPv4_relay_send_task\n");
    }
#endif
	if ((rv = pthread_create(&recv_thread, NULL, sw_DHCPv4_relay_receive_task, NULL)) != 0){		//downstream
        print_err("couldn't start sw_DHCPv4_relay_receive_task\n");
    }
    return 0;
}



/****************************************************************************************
Function	: ts_DhcpModeSet
Describe	: set 
			  forward l2/l3
Author		: Bert.lee
Date		: 2018/11/30
*****************************************************************************************/
int ts_DhcpModeSet(int resp_mod, int cmd, char *data, int len)
{
    ts_dhcp_msg *msg = NULL;
    ipc_t rc = IPC_OK;
	struct in_addr ipaddr={0};
	
    if(NULL == data){                  
        print_err("Error:  ts_DhcpModeSet data = NULL!\n");        
        return IPC_ERROR;
    }
	
    msg = (ts_dhcp_msg *)data;
    
	//printf("ts_DhcpModeSet ==> ts_DhcpModeSet mode = %d \r\n",msg->msg[0]);
    g_ts_DhcpGlobalConfig.dhcp_mode_fd = msg->msg[0];
    //debug
	print_debug("ts_DhcpModeSet==> g_ts_DhcpGlobalConfig.dhcp_mode_fd = %d",g_ts_DhcpGlobalConfig.dhcp_mode_fd);
	
	switch(g_ts_DhcpGlobalConfig.dhcp_mode_fd)
	{
			case TS_DHCP_MODE_L2_FORWARD:
			#if 0
				rc =  bcm_switch_control_set(0, bcmSwitchDhcpPktToCpu, DISABLE);
				rc |= bcm_switch_control_set(0, bcmSwitchDhcpPktDrop, DISABLE);
				if(rc !=BCM_E_NONE)
				{
					print_err("Error: bcm_switch_control_set bcmSwitchDhcpPktToCpu disable failed[%d].", rc);
					return IPC_ERROR;
				}
				//rc = bcm_switch_control_set(0, bcmSwitchArpDhcpToCpu, DISABLE);
				//if(rc !=BCM_E_NONE)
				//{
					//print_err("Error: bcm_switch_control_set bcmSwitchArpDhcpToCpu disable failed[%d].", rc);
					//return IPC_ERROR;
				//}
			#else
				if(g_dhcpv4_server_relay_flag == 0){
					return rc;
				}
                
				rc = cancel_ts_sw_dhcpv4_dstport67_packet_to_cpu();
				if(rc != 0){
		            print_err("==>[Error] cancel ts_sw_dhcpv4_dstport67_packet_to_cpu fail, rc = %d,%s!", rc, bcm_errmsg(rc));
		            return rc;
		        }               
				
				rc = ts_sw_dhcpv4_dstport67_packet_to_api_destroy();
				if(rc != 0){
				    print_err("==>[Error] ts_sw_dhcpv4_dstport67_packet_to_api_destroy fail, rc = %d,%s!", rc, bcm_errmsg(rc));
				    return rc;
				}  
                rc = ts_sw_dhcpv4_2_dstport67_packet_to_api_destroy();
				if(rc != 0){
				    print_err("==>[Error] dhcpv4_2_dstport67_packet_to_api_destroy fail, rc = %d,%s!", rc, bcm_errmsg(rc));
				    return rc;
				}

				ts_close_relay4_socket();

                rc = cancel_ts_sw_dhcpv4_dstport68_packet_to_cpu();
                if(rc != 0){
                    print_err("==>[Error] cancel ts_sw_dhcpv4_dstport68_packet_to_cpu fail, rc = %d,%s!", rc, bcm_errmsg(rc));
                    return rc;
                }    

				rc = ts_sw_dhcpv4_dstport68_packet_to_api_destroy();
				if(rc != 0){
				    print_err("==>[Error] ts_sw_dhcpv4_dstport68_packet_to_api_destroy fail, rc = %d,%s!", rc, bcm_errmsg(rc));
				    return rc;
				}   


				g_dhcpv4_server_relay_flag = 0;
				g_relay4_server_entry.valid = 0;                
			
			#endif
				break;

            case TS_DHCP_MODE_L2_RELAY:
				if(g_dhcpv4_server_relay_flag == TS_DHCP_MODE_L2_RELAY){
					return rc;
				}
                rc = ts_sw_dhcpv4_2_dstport67_packet_to_api_destroy();
				if(rc != 0){
				    print_err("==>[Error] dhcpv4_2_dstport67_packet_to_api_destroy fail, rc = %d,%s!", rc, bcm_errmsg(rc));
				    return rc;
				}
				rc = ts_sw_dhcpv4_dstport67_packet_to_cpu();
				if(rc != 0){
		            print_err("==>[Error] ts_sw_dhcpv4_dstport67_packet_to_cpu fail, rc = %d,%s!", rc, bcm_errmsg(rc));
		            return rc;
		        }

				rc = ts_sw_dhcpv4_dstport67_packet_to_api(g_dhcpv4_dstport67_entry_id);
				if(rc != 0){
				    print_err("==>[Error] ts_sw_dhcpv4_dstport67_packet_to_api fail, rc = %d,%s!", rc, bcm_errmsg(rc));
				    return rc;
				}                

#if 1
				rc = ts_sw_dhcpv4_dstport68_packet_to_cpu();
				if(rc != 0){
		            print_err("==>[Error] ts_sw_dhcpv4_dstport68_packet_to_cpu fail, rc = %d,%s!", rc, bcm_errmsg(rc));
		            return rc;
		        }

				rc = ts_sw_dhcpv4_dstport68_packet_to_api(g_dhcpv4_dstport68_entry_id);
				if(rc != 0){
				    print_err("==>[Error] ts_sw_dhcpv4_dstport68_packet_to_api fail, rc = %d,%s!", rc, bcm_errmsg(rc));
				    return rc;
				}
#endif
				g_dhcpv4_server_relay_flag = TS_DHCP_MODE_L2_RELAY;

				break;                
#if 0
			case TS_DHCP_FORWARD_MODE_L3:
				//rc = bcm_switch_control_set(0, bcmSwitchArpDhcpToCpu, DISABLE);
				//if(rc !=BCM_E_NONE)
				//{
					//print_err("Error: bcm_switch_control_set bcmSwitchArpDhcpToCpu disable failed[%d].", rc);
					//return IPC_ERROR;
				//}
				rc = bcm_switch_control_set(0, bcmSwitchDhcpPktToCpu, ENABLE);
				rc |= bcm_switch_control_set(0, bcmSwitchDhcpPktDrop, ENABLE);
				
				if(rc !=BCM_E_NONE)
				{
					print_err("Error: bcm_switch_control_set bcmSwitchDhcpPktToCpu enable failed[%d].", rc);
					return IPC_ERROR;
				}
				
				break;
			case TS_DHCP_ARP_FORWARD_MODE_L3:
				rc = bcm_switch_control_set(0, bcmSwitchDhcpPktToCpu, DISABLE);
				if(rc !=BCM_E_NONE)
				{
					print_err("Error: bcm_switch_control_set bcmSwitchDhcpPktToCpu disable failed[%d].", rc);
					return IPC_ERROR;
				}
				rc = bcm_switch_control_set(0, bcmSwitchArpDhcpToCpu, ENABLE);
				if(rc !=BCM_E_NONE)
				{
					print_err("Error: bcm_switch_control_set bcmSwitchArpDhcpToCpu enable failed[%d].", rc);
					return IPC_ERROR;
				}
				break;
#endif
			case TS_DHCP_MODE_L3_RELAY:
				if(g_dhcpv4_server_relay_flag == TS_DHCP_MODE_L3_RELAY){
					return rc;
				}
                rc = cancel_ts_sw_dhcpv4_dstport68_packet_to_cpu();
                if(rc != 0){
                    print_err("==>[Error] cancel ts_sw_dhcpv4_dstport68_packet_to_cpu fail, rc = %d,%s!", rc, bcm_errmsg(rc));
                    return rc;
                }    
				rc = ts_sw_dhcpv4_dstport68_packet_to_api_destroy();
				if(rc != 0){
				    print_err("==>[Error] ts_sw_dhcpv4_dstport68_packet_to_api_destroy fail, rc = %d,%s!", rc, bcm_errmsg(rc));
				    return rc;
				} 
                rc = ts_sw_dhcpv4_2_dstport67_packet_to_api_destroy();
				if(rc != 0){
				    print_err("==>[Error] dhcpv4_2_dstport67_packet_to_api_destroy fail, rc = %d,%s!", rc, bcm_errmsg(rc));
				    return rc;
				}

				rc = ts_sw_dhcpv4_dstport67_packet_to_cpu();
				if(rc != 0){
		            print_err("==>[Error] ts_sw_dhcpv4_dstport67_packet_to_cpu fail, rc = %d,%s!", rc, bcm_errmsg(rc));
		            return rc;
		        }
				rc = ts_sw_dhcpv4_dstport67_packet_to_api(g_dhcpv4_dstport67_entry_id);
				if(rc != 0){
				    print_err("==>[Error] ts_sw_dhcpv4_dstport67_packet_to_api fail, rc = %d,%s!", rc, bcm_errmsg(rc));
				    return rc;
				}
				
			    g_dhcpv4_server_relay_flag = TS_DHCP_MODE_L3_RELAY;
				break;
            case TS_DHCP_MODE_SNOOPING:
                if(g_dhcpv4_server_relay_flag == TS_DHCP_MODE_SNOOPING){
                    return rc;
                }
                //dstport 67
                rc = ts_sw_dhcpv4_dstport67_packet_to_cpu();
                if(rc != 0){
                    print_err("==>[Error] ts_sw_dhcpv4_dstport67_packet_to_cpu fail, rc = %d,%s!", rc, bcm_errmsg(rc));
                    return rc;
                }
                rc = ts_sw_dhcpv4_dstport67_packet_to_api(g_dhcpv4_dstport67_entry_id);
                if(rc != 0){
                    print_err("==>[Error] ts_sw_dhcpv4_dstport67_packet_to_api fail, rc = %d,%s!", rc, bcm_errmsg(rc));
                    return rc;
                }                
                rc = ts_sw_dhcpv4_2_dstport67_packet_to_api();
                if(rc != 0){
                    print_err("==>[Error] dhcpv4_2_dstport67 fail, rc = %d,%s!", rc, bcm_errmsg(rc));
                    return rc;
                }   

                //dstport 68
                rc = ts_sw_dhcpv4_dstport68_packet_to_cpu();
                if(rc != 0){
                    print_err("==>[Error] ts_sw_dhcpv4_dstport68_packet_to_cpu fail, rc = %d,%s!", rc, bcm_errmsg(rc));
                    return rc;
                }
                rc = ts_sw_dhcpv4_dstport68_packet_to_api(g_dhcpv4_dstport68_entry_id);
                if(rc != 0){
                    print_err("==>[Error] ts_sw_dhcpv4_dstport68_packet_to_api fail, rc = %d,%s!", rc, bcm_errmsg(rc));
                    return rc;
                }
                g_dhcpv4_server_relay_flag = TS_DHCP_MODE_SNOOPING;
                break;
			default:
				print_err("Error: Not Support(%hhu)!", g_ts_DhcpGlobalConfig.dhcp_mode_fd);
	}
    //printf("\r\nts_DhcpModeSet  rc = %d \r\n",rc);
    return rc;	
}

/****************************************************************************************
Function	: ts_DhcpModeGet
Describe	: set 
			  forward l2/l3
Author		: Bert.lee
Date		: 2018/11/30
*****************************************************************************************/
int ts_DhcpModeGet(int resp_mod, int cmd, char *data, int len)
{
    ts_dhcp_msg *msg = (ts_dhcp_msg *)data;
    ipc_t rc = IPC_OK;
	
    if(NULL == data){                  
        print_err("Error:  ts_DhcpModeGet data = NULL!\n");        
        return IPC_ERROR;
    }
	//msg->msg[0] = g_ts_DhcpGlobalConfig.dhcp_mode_fd;
	msg->msg[0] = g_dhcpv4_server_relay_flag;
    ipc_ack(resp_mod, cmd, (char *)msg, sizeof(ts_dhcp_msg), &rc);
 
    return rc;	
}

/****************************************************************************************
Function	: ts_DhcpRelayStateSet/Get
Describe	: Dhcp relay 
			  state disable/enable
Author		: Bert.lee
Date		: 2018/11/30
*****************************************************************************************/
int ts_DhcpRelayStateSet(int resp_mod, int cmd, char *data, int len)
{
	ts_dhcp_msg *msg = NULL;
    ipc_t rc = IPC_OK;
	int temp_state ;
	
    if(NULL == data){                  
        print_err("Error:  ts_DhcpRelayStateSet data = NULL!\n");        
        return IPC_ERROR;
    }
	
	temp_state = ts_CheckDhcpSnoopingState();
	//printf("ts_DhcpRelayStateSet==>[%s,%d] temp_state = %d \r\n",__func__,__LINE__,temp_state);
	if( temp_state == TS_DHCP_STATE_ENABLED )
	{
		print_err("Error:  dhcp snooping state enable exist !\n");
		return TS_DHCP_RE_SNOOPING_STATE_EXIST;
	}
    msg = (ts_dhcp_msg *)data;
	//printf("ts_DhcpRelayStateSet==> msg->msg[0] = %d \r\n",msg->msg[0]);
	 g_ts_DhcpGlobalConfig.dhcp_relay_st = msg->msg[0];
    //debug
	//printf("ts_DhcpRelayStateSet==> g_ts_DhcpGlobalConfig.dhcp_relay_st = %d \r\n",g_ts_DhcpGlobalConfig.dhcp_relay_st);
	
	switch(g_ts_DhcpGlobalConfig.dhcp_relay_st)
	{
			case TS_DHCP_STATE_DISABLED:
				//g_ts_DhcpGlobalConfig.dhcp_relay_st = (TS_DHCP_STATE)msg[0];
				
				break;
			case TS_DHCP_STATE_ENABLED:
				//g_ts_DhcpGlobalConfig.dhcp_relay_st = (TS_DHCP_STATE)msg->msg[0];
				
				break;
			
			default:
				printf("Error: Not Support!");
	}
   
    return rc;	
	
}

int ts_DhcpRelayStateGet(int resp_mod, int cmd, char *data, int len)
{
    ts_dhcp_msg *msg = (ts_dhcp_msg *)data;
    ipc_t rc = IPC_OK;
	
    if(NULL == data){                  
        print_err("Error:  ts_DhcpRelayStateGet data = NULL!\n");        
        return IPC_ERROR;
    }
	msg->msg[0] = g_ts_DhcpGlobalConfig.dhcp_relay_st;
	
    ipc_ack(resp_mod, cmd, (char *)msg, sizeof(ts_dhcp_msg), &rc);
 
    return rc;		

}

/****************************************************************************************
Function	: ts_DhcpSnoopingStateSet/Get
Describe	: Dhcp snooping 
			  state disable/enable
Author		: Bert.lee
Date		: 2018/11/30
*****************************************************************************************/
int ts_DhcpSnoopingStateSet(int resp_mod, int cmd, char *data, int len)
{
	ts_dhcp_msg *msg = NULL;
    ipc_t rc = IPC_OK;
	int temp_state;
	
    if(NULL == data){                  
        print_err("Error:  ts_DhcpSnoopingStateSet data = NULL!\n");        
        return IPC_ERROR;
    }
	temp_state = ts_CheckDhcpRelayState();
	//printf("ts_DhcpSnoopingStateSet ===> temp_state = %d \r\n",temp_state);
	if( temp_state == TS_DHCP_STATE_ENABLED )
	{
		print_err("Error:  dhcp relay state enable exist !\n");
		return TS_DHCP_RE_RELAY_STATE_EXIST;
	}
    msg = (ts_dhcp_msg *)data;
	//printf("ts_DhcpSnoopingStateSet==> msg->msg[0] = %d \r\n",msg->msg[0]);
	 g_ts_DhcpGlobalConfig.dhcp_snooping_st = msg->msg[0];
    //debug
	//printf("ts_DhcpSnoopingStateSet==> g_ts_DhcpGlobalConfig.dhcp_snooping_st = %d \r\n",g_ts_DhcpGlobalConfig.dhcp_snooping_st);
	
	switch(g_ts_DhcpGlobalConfig.dhcp_snooping_st)
	{
			case TS_DHCP_STATE_DISABLED:
				//g_ts_DhcpGlobalConfig.dhcp_snooping_st = (TS_DHCP_STATE)msg->msg[0];
				
				break;
			case TS_DHCP_STATE_ENABLED:
				//g_ts_DhcpGlobalConfig.dhcp_snooping_st = (TS_DHCP_STATE)msg->msg[0];
				
				break;
			
			default:
				printf("Error: Not Support!");
	}
   
    return rc;	
}

int ts_DhcpSnoopingStateGet(int resp_mod, int cmd, char *data, int len)
{
	ts_dhcp_msg *msg = (ts_dhcp_msg *)data;
    ipc_t rc = IPC_OK;
	
    if(NULL == data){                  
        print_err("Error:  ts_DhcpSnoopingStateGet data = NULL!\n");        
        return IPC_ERROR;
    }
	msg->msg[0] = g_ts_DhcpGlobalConfig.dhcp_snooping_st;
	
    ipc_ack(resp_mod, cmd, (char *)msg, sizeof(ts_dhcp_msg), &rc);
 
    return rc;	
}

/***********************************************************************************************
DHCP server group set/get/del

************************************************************************************************/
int ts_DhcpServerIpSet(int resp_mod, int cmd, char *data, int len)
{
	ts_dhcp_msg *msg = NULL;
    ipc_t rc = IPC_OK;
	
	if(NULL == data){                  
        print_err("Error: ts_DhcpServerIpSet data = NULL!\n");        
        return IPC_ERROR;
    }
	
	msg = (ts_dhcp_msg *)data;

	
	//printf("ts_DhcpServerIpSet==>msg->groupID = %d,  msg->msg= %s \r\n",msg->groupID,msg->msg);
	#if 0
	sscanf(msg->msg,"%d.%d.%d.%d",&g_ts_DhcpGlobalConfig.dhcs_ip[msg->groupID][0],
			&g_ts_DhcpGlobalConfig.dhcs_ip[msg->groupID][1],
			&g_ts_DhcpGlobalConfig.dhcs_ip[msg->groupID][2],
			&g_ts_DhcpGlobalConfig.dhcs_ip[msg->groupID][3]);
	
	#endif
	//printf("ts_DhcpServerIpSet==> sizeof(msg->msg) = %d\r\n",sizeof(msg->msg));
	strcpy(g_ts_DhcpGlobalConfig.dhcs_ip[msg->groupID].dhcpSer_ip,msg->msg);
	//printf("ts_DhcpServerIpSet==> dhcpSer_ip= %s \r\n",g_ts_DhcpGlobalConfig.dhcs_ip[msg->groupID].dhcpSer_ip);
	
	g_ts_DhcpGlobalConfig.dhcs_ip[msg->groupID].flags = TS_DHCP_SERVER_GROUPID_EXIST;
	
	 return rc;	
}

int ts_DhcpServerIpGet(int resp_mod, int cmd, char *data, int len)
{
	ipc_t rc = IPC_OK;
	ts_dhcp_msg *msg = NULL;

	ts_dhcp_server_group ip_info;
    if(NULL == data){                  
        print_err("Error:  ts_DhcpServerIpGet data = NULL!\n");        
        return IPC_ERROR;
     }

	memset(&ip_info,0,sizeof(ts_dhcp_server_group));
	 msg = (ts_dhcp_msg *)data;
	 //printf("ts_DhcpServerIpGet==> msg->groupID = %d \r\n",msg->groupID);
	ip_info.flags = g_ts_DhcpGlobalConfig.dhcs_ip[msg->groupID].flags;
	if( ip_info.flags == TS_DHCP_SERVER_GROUPID_EXIST )
	{
		strcpy(ip_info.dhcpSer_ip,g_ts_DhcpGlobalConfig.dhcs_ip[msg->groupID].dhcpSer_ip);
	}
	//printf("ts_DhcpServerIpGet==> flags = %d \r\n",ip_info.flags );
	//printf("ts_DhcpServerIpGet==> dhcpSer_ip = %s \r\n",ip_info.dhcpSer_ip );
	memcpy(msg->msg,&ip_info,sizeof(ts_dhcp_server_group));

	ipc_ack(resp_mod, cmd, (char *)msg, sizeof(ts_dhcp_msg), &rc);
	
	 return rc;	
}

int ts_DhcpServerIpDel(int resp_mod, int cmd, char *data, int len)
{
	ipc_t rc = IPC_OK;
	ts_dhcp_msg *msg = NULL;

	
	 if(NULL == data){                  
        print_err("Error:  ts_DhcpServerIpDel data = NULL!\n");        
        return IPC_ERROR;
     }
	  msg = (ts_dhcp_msg *)data;
	// printf("ts_DhcpServerIpDel==> msg->groupID = %d \r\n",msg->groupID);
	 memset(&g_ts_DhcpGlobalConfig.dhcs_ip[msg->groupID],0,sizeof(ts_dhcp_server_group));
	 g_ts_DhcpGlobalConfig.dhcs_ip[msg->groupID].flags = TS_DHCP_SERVER_GROUPID_NONE;

	return rc;		
}

/*************************************************************************************************
DHCP Option60 string config
**************************************************************************************************/

int ts_DhcpOption60StrSet(oltport pbmp, u8_t *data, u32_t port_id)
{
	ipc_t rc = IPC_OK;
	//ts_dhcp_msg *msg = NULL;
	u8_t *tmp_data = data;
	if(NULL == data){                  
        print_err("Error:  ts_DhcpOption60StrSet data = NULL!\n");        
        return IPC_ERROR;
     }
	//msg = (ts_dhcp_msg *)data;	
	//printf("\r\n### ts_DhcpOption60StrSet ## \r\n");
	//printf("\r\n### ts_DhcpOption60StrSet data: %s ## \r\n",tmp_data);
	strcpy(g_ts_DhcpGlobalConfig.dhoption[port_id].op60_data.str,tmp_data);
	//printf("\r\nts_DhcpOption60StrSet string: %s\r\n",g_ts_DhcpGlobalConfig.dhoption[port_id].op60_data.str);

	//
	
	return rc;
}
int ts_DhcpOption60StrGet(oltport pbmp, u8_t *data, u32_t port_id)
{
	ipc_t rc = IPC_OK;
	u8_t *tmp_data = data;
	if(NULL == data){                  
        print_err("Error:  ts_DhcpOption60StrGet data = NULL!\n");        
        return IPC_ERROR;
     }
	
	printf("\r\n### ts_DhcpOption60StrGet ## \r\n");
	printf("\r\ts_DhcpOption60StrGet string: %s\r\n",g_ts_DhcpGlobalConfig.dhoption[port_id].op60_data.str);
	tmp_data = g_ts_DhcpGlobalConfig.dhoption[port_id].op60_data.str;
	printf("\r\n### ts_DhcpOption60StrGet data1: %s ## \r\n",tmp_data);
	printf("\r\n### ts_DhcpOption60StrGet data2: %s ## \r\n",data);
	return rc;
}

int ts_DhcpPortOp60ActionSet(oltport pbmp, TS_DHOP_ACTION_T act, u32_t port_id)
{
	ipc_t rc = IPC_OK;

	printf("ts_DhcpPortOp60ActionSet==>act: %d \r\n",act);
	printf("ts_DhcpPortOp60ActionSet==>port_id: %d \r\n",port_id);
	g_ts_DhcpGlobalConfig.dhoption[port_id].op60_act = act;
	
	return rc;
}
int ts_DhcpPortOp60ActionGet(oltport pbmp, TS_DHOP_ACTION_T act, u32_t port_id)
{
	ipc_t rc = IPC_OK;

	printf("ts_DhcpPortOp60ActionGet==>op60_act: %d \r\n",g_ts_DhcpGlobalConfig.dhoption[port_id].op60_act);
	printf("ts_DhcpPortOp60ActionGet==>port_id: %d \r\n",port_id);
	 act = g_ts_DhcpGlobalConfig.dhoption[port_id].op60_act;
	printf("ts_DhcpPortOp60ActionGet==>act: %d \r\n",act);
	return rc;
}
/*************************************************************************************************
DHCP Option82 strategy set/get default keep
**************************************************************************************************/
int ts_DhcpOption82StrategySet(int resp_mod, int cmd, char *data, int len)
{
	ipc_t rc = IPC_OK;
	ts_dhcp_msg *msg = NULL;

	if(NULL == data){                  
        print_err("Error:  ts_DhcpOption82StrategySet data = NULL!\n");        
        return IPC_ERROR;
     }
	msg = (ts_dhcp_msg *)data;	
	g_ts_DhcpGlobalConfig.dop82_mode = msg->msg[0];
		
	//
	
	return rc;
}
int ts_DhcpOption82StrategyGet(int resp_mod, int cmd, char *data, int len)
{
	ipc_t rc = IPC_OK;
	ts_dhcp_msg *msg = NULL;

	if(NULL == data){                  
        print_err("Error:  ts_DhcpOption82StrategySet data = NULL!\n");        
        return IPC_ERROR;
     }
	msg = (ts_dhcp_msg *)data;
	msg->msg[0] = g_ts_DhcpGlobalConfig.dop82_mode;
	
	ipc_ack(resp_mod, cmd, (char *)msg, sizeof(ts_dhcp_msg), &rc);
	
	return rc;
}

/****************************************************************************************
Function	: sw_dhcp_global_config_
Describe	: global set/get
Author		: Bert.lee
Date		: 2018/11/30
*****************************************************************************************/
int sw_dhcp_global_config_set(int resp_mod, int cmd, char *data, int len)
{
	ts_dhcp_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    
    msg = (ts_dhcp_msg *)data;
    //check data length
    if(len != sizeof(ts_dhcp_msg))
	{
        print_err("unknown length, %d\n", len);
        return IPC_ERR_LEN;
	}
	
	switch(msg->sub_action){        
        case CMD_DHCP_MODE_SET:
            rc = ts_DhcpModeSet(resp_mod, cmd, data, len);
            break;
        case CMD_DHCP_RELAY_STATE_SET:
			rc = ts_DhcpRelayStateSet(resp_mod, cmd, data, len);
			break;
		case CMD_DHCP_SNOOPING_STATE_SET:
			rc = ts_DhcpSnoopingStateSet(resp_mod, cmd, data, len);
			break;
		case CMD_DHCP_SERVER_IPADDR_SET:
			rc = ts_DhcpServerIpSet(resp_mod, cmd, data, len);
			break;
		case CMD_DHCP_OPTION82_STRATEGY_SET:
			rc = ts_DhcpOption82StrategySet(resp_mod, cmd, data, len);
			break;

        default:
            print_debug("unknown command, %d\n", msg->sub_action);
            break;
    }
}
int sw_dhcp_global_config_get(int resp_mod, int cmd, char *data, int len)
{
	ts_dhcp_msg *msg = NULL;
    ipc_t rc = IPC_OK;
    
    msg = (ts_dhcp_msg *)data;
    //check data length
    if(len != sizeof(ts_dhcp_msg))
	{
        print_err("unknown length, %d\n", len);
        return IPC_ERR_LEN;
	}
	
	switch(msg->sub_action){        
        case CMD_DHCP_MODE_GET:
            rc = ts_DhcpModeGet(resp_mod, cmd, data, len);
            break;
        case CMD_DHCP_RELAY_STATE_GET:
			rc = ts_DhcpRelayStateGet(resp_mod, cmd, data, len);
			break;
		case CMD_DHCP_SNOOPING_STATE_GET:
			rc = ts_DhcpSnoopingStateGet(resp_mod, cmd, data, len);
			break;
		case CMD_DHCP_SERVER_IPADDR_GET:
			rc = ts_DhcpServerIpGet(resp_mod, cmd, data, len);
			break;
		case CMD_DHCP_OPTION82_STRATEGY_GET:
			rc = ts_DhcpOption82StrategyGet(resp_mod, cmd, data, len);
			break;
        default:
            print_debug("unknown command, %d\n", msg->sub_action);
            break;
    }
}

ts_debugmacGETPORT(int unit,char *mac_addr)
{

	ipc_t rc = IPC_OK;	
	bcm_l2_auth_addr_t addr;
        

	memset(&addr,0,sizeof(bcm_l2_auth_addr_t));
	if(mac_addr!=NULL){
	addr.sa_mac[0] = mac_addr[0];
	addr.sa_mac[1] = mac_addr[1];
	addr.sa_mac[2] = mac_addr[2];
	addr.sa_mac[3] = mac_addr[3];
	addr.sa_mac[4] = mac_addr[4];
	addr.sa_mac[5] = mac_addr[5];
	}
	rc = bcm_l2_auth_get(unit,&addr);
	printf("\r\nts_debugmacGETPORT==> rc = %d \r\n",rc);
	printf("\r\nts_debugmacGETPORT==> src_port = %d \r\n",addr.src_port);
	printf("\r\nts_debugmacGETPORT==> flags = %d \r\n",addr.flags);
	printf("\r\nts_debugmacGETPORT==> vlan = %d \r\n",addr.vlan);
	return rc;
}

int ts_dhcpRelayServeripSet(ts_dhcp_msg * msg)
{
	ipc_t rv = IPC_OK;
	ipc_t rc = IPC_OK;
	sw_inbandCfg_entry_t * p_inband = NULL;
	
	ts_dhcpv4_relay_server_entry * p_relay_server;
#if 0
	//printf("\r\ndebug==> \r\n");
	//printf("\r\nts_dhcpRelayServeripSet==>ipaddr:  %s \r\n",ipaddr);

	sscanf(ipaddr,"%d.%d.%d.%d",&g_ts_DhcpGlobalConfig.dhcp_Reley.serverIp[0],&g_ts_DhcpGlobalConfig.dhcp_Reley.serverIp[1],
		&g_ts_DhcpGlobalConfig.dhcp_Reley.serverIp[2],&g_ts_DhcpGlobalConfig.dhcp_Reley.serverIp[3]);
	//printf("\r\nts_dhcpRelayServeripSet==>dhcr_ser_ip: %d.%d.%d.%d \r\n",g_ts_DhcpGlobalConfig.dhcp_Reley.serverIp[0],
	//g_ts_DhcpGlobalConfig.dhcp_Reley.serverIp[1],
	//g_ts_DhcpGlobalConfig.dhcp_Reley.serverIp[2],
	//g_ts_DhcpGlobalConfig.dhcp_Reley.serverIp[3]);
#else
	if(g_dhcpv4_server_relay_flag != TS_DHCP_MODE_L3_RELAY){
		return SW_RT_DHCPV4_RELAY_NOT_L3_RELAY_MODE;
	}

	if(g_relay4_server_entry.valid){
		print_err("DHCPv4 server already existed.");
		return SW_RT_DHCPV4_RELAY_SERVER_EXIST;
	}

	//p_relay_server = (ts_dhcpv4_relay_server_entry*)msg->msg;
	if(NULL == (p_inband = ts_searchInbandCfgEntry_by_vid(msg->vlan_id))){
		print_err("vlanif-%hhu not configured IPv4 address yet.", msg->vlan_id);
		return SW_RT_DHCPV4_RELAY_INBAND_NOT_EXIST;
	}
	
	g_relay4_server_entry.if_addr.s_addr = htonl(p_inband->ip);
	g_relay4_server_entry.server_addr = msg->server;
	g_relay4_server_entry.vlan_id = msg->vlan_id;
	g_relay4_server_entry.valid = 1;
	print_debug("vlan_id=%hu", g_relay4_server_entry.vlan_id);

	//UINT8 ipbuf[46]={0};
	//print_debug("inband IPv6 address:%s", inet_ntop(AF_INET6, (const void *)&p_inband->ip6_addr, ipbuf, sizeof(ipbuf)));
	//UINT8 cmdbuf[40]={0};
	//sprintf(cmdbuf, "ifconfig eth1.%hu up", p_relay_server->vlan_id);
	//system(cmdbuf);
	rv = ts_create_relay4_socket(g_relay4_server_entry.if_addr);
	if(rv){
		print_err("init relay4 sock failed,rv=%d",rv);
		g_relay4_server_entry.valid = 0;
		//memset(&g_relay4_server_entry, 0, sizeof(ts_dhcpv4_relay_server_entry));
	}

	return rv;
	
#endif
	return rc;
}

int ts_dhcpRelayServeripGet(ts_dhcp_msg * msg)
{
	ipc_t rc = IPC_OK;	
#if 0
	ipaddr[0] = g_ts_DhcpGlobalConfig.dhcp_Reley.serverIp[0];
	ipaddr[1] = g_ts_DhcpGlobalConfig.dhcp_Reley.serverIp[1];
	ipaddr[2] = g_ts_DhcpGlobalConfig.dhcp_Reley.serverIp[2];
	ipaddr[3] = g_ts_DhcpGlobalConfig.dhcp_Reley.serverIp[3];
#else
	memcpy(msg->msg, &g_relay4_server_entry, sizeof(g_relay4_server_entry));
#endif
	return rc;
}

int ts_dhcpRelayServeripDel(ts_dhcp_msg * msg)
{
	ipc_t rv = IPC_OK;
	sw_inbandCfg_entry_t * p_inband = NULL;

	rv = ts_close_relay4_socket();
	if(rv){
		print_err("close relay4 sock failed,rv=%d",rv);
		return rv;
	}
	
	g_relay4_server_entry.valid = 0;
	g_relay4_server_entry.vlan_id = 0;
	memset(&g_relay4_server_entry.if_addr, 0, sizeof(struct in_addr));
	memset(&g_relay4_server_entry.server_addr, 0, sizeof(struct in_addr));

	return rv;
}


int  ts_dhcpRelayEgreePortSet(int32	portid)
{
	ipc_t rc = IPC_OK;	

	//printf(" ts_dhcpRelayEgreePortSet==> portid: %d \r\n",portid);
	//g_ts_DhcpGlobalConfig.dhcp_Reley.egress_port = portid;
	g_relay4_server_entry.portid = portid;
	
	
	return rc;
}

int  ts_dhcpRelayEgreePortGet(int32	*portid)
{
	ipc_t rc = IPC_OK;	

	//printf(" ts_dhcpRelayEgreePortGet==> egress_port: %d \r\n",g_ts_DhcpGlobalConfig.dhcp_Reley.egress_port);
	*portid = g_relay4_server_entry.portid;
	
	return rc;
}



/*dhcp snooping trust*/
int ts_dhcpSnoopingTrustSet(ts_int32 portid,ts_uint32 trust)
{
	ipc_t rc = IPC_OK;	
	//printf("ts_dhcpSnoopingTrustSet==> portid=%d,trust=%d \r\n",portid,trust);
	g_ts_DhcpGlobalConfig.dhcp_snooping[portid].trust_en = trust;
	return rc;
}

int ts_dhcpSnoopingTrustGet(ts_int32 portid,ts_uint32 *trust)
{
	ipc_t rc = IPC_OK;	
	//printf("ts_dhcpSnoopingTrustGet==> portid=%d,trust_en=%d \r\n",portid,g_ts_DhcpGlobalConfig.dhcp_snooping[portid].trust_en);
	*trust = g_ts_DhcpGlobalConfig.dhcp_snooping[portid].trust_en;
	return rc;
}

int ts_dhcpRelayOption60Set(ts_dhcp_optionConfig ptr)
{
	ipc_t rc = IPC_OK;
	int len;
	//printf("ts_dhcpRelayOption60StrSet====> \r\n");
	g_ts_DhcpGlobalConfig.RelayOp.op_act			= ptr.op_act;
	g_ts_DhcpGlobalConfig.RelayOp.op_len			= ptr.op_len;
	//printf("ts_dhcpRelayOption60StrSet111====> %s\r\n",ptr.op_data.str);
	strcpy(g_ts_DhcpGlobalConfig.RelayOp.op_data.str,ptr.op_data.str);
	//printf("ts_dhcpRelayOption60StrSet222====> %s\r\n",g_ts_DhcpGlobalConfig.RelayOp.op_data.str);
	
	//printf("ts_dhcpRelayOption60StrSet====> end\r\n");

	return rc;
}

int ts_dhcpRelayOption60Get(ts_dhcp_optionConfig *ptr)
{
	ipc_t rc = IPC_OK;

	if( ptr == NULL )
	{
		printf("ts_dhcpRelayOption60Get: ptr == NULL\r\n");
		return IPC_ERROR;
	}

	ptr->op_act = g_ts_DhcpGlobalConfig.RelayOp.op_act;
	ptr->op_len =  g_ts_DhcpGlobalConfig.RelayOp.op_len;
	strcpy(ptr->op_data.str,g_ts_DhcpGlobalConfig.RelayOp.op_data.str);
	return rc;
}

int ts_dhcpSnoopingInfomationSet(        ts_dhcp_optionConfig  *Pstr)
{
	ipc_t rc = IPC_OK;


	g_ts_DhcpGlobalConfig.SnoopingOp.op_act		= Pstr->op_act;
	g_ts_DhcpGlobalConfig.SnoopingOp.op_len		= Pstr->op_len;
	//printf("ts_dhcpSnoopingInfomationSet ==>Pstr->op_data.str: %s",Pstr->op_data.str);
	strcpy(g_ts_DhcpGlobalConfig.SnoopingOp.op_data.str,Pstr->op_data.str);
	//printf("ts_dhcpSnoopingInfomationSet ==>g_ts_DhcpGlobalConfig:  %s",g_ts_DhcpGlobalConfig.SnoopingOp.op_data.str);
	return rc;
}


int ts_dhcpSnoopingInfomationGet(ts_dhcp_optionConfig *Pstr)
{
	ipc_t rc = IPC_OK;

	if( Pstr == NULL )
	{
		printf("ts_dhcpSnoopingInfomationGet: ptr == NULL\r\n");
		return IPC_ERROR;
	}

	Pstr->op_act = g_ts_DhcpGlobalConfig.SnoopingOp.op_act;
	Pstr->op_len =  g_ts_DhcpGlobalConfig.SnoopingOp.op_len;
	//printf("ts_dhcpSnoopingInfomationGet ==> %s",g_ts_DhcpGlobalConfig.SnoopingOp.op_data.str);
	strcpy(Pstr->op_data.str,g_ts_DhcpGlobalConfig.SnoopingOp.op_data.str);
	
	return rc;
	
}


int ts_dhcpLocalServerStateSet(ts_uint32 port, ts_uint32 state)
{
	ipc_t rc = IPC_OK;

	
	g_ts_DhcpGlobalConfig.local_server[port].state = state;
	
	return rc;
}

int ts_dhcpLocalServerStateGet(ts_uint32 port, ts_uint32 *state)
{
	ipc_t rc = IPC_OK;

	
	*state = g_ts_DhcpGlobalConfig.local_server[port].state;
	
	return rc;
}


int ts_dhcpLocalServerIpSet(ts_uint32 port, ts_uint8 *ipaddr)
{
	ipc_t rc = IPC_OK;

	g_ts_DhcpGlobalConfig.local_server[port].server_ip[0] = ipaddr[0];
	g_ts_DhcpGlobalConfig.local_server[port].server_ip[1] = ipaddr[1];
	g_ts_DhcpGlobalConfig.local_server[port].server_ip[2] = ipaddr[2];
	g_ts_DhcpGlobalConfig.local_server[port].server_ip[3] = ipaddr[3];
	
	return rc;
}

int ts_dhcpLocalServerIppoolSet(ts_uint32 port, ts_uint8 *startIp, ts_uint8 *endIp, ts_uint8 *netMask)
{
	ipc_t rc = IPC_OK;

	g_ts_DhcpGlobalConfig.local_server[port].start_ip[0] = startIp[0];
	g_ts_DhcpGlobalConfig.local_server[port].start_ip[1] = startIp[1];
	g_ts_DhcpGlobalConfig.local_server[port].start_ip[2] = startIp[2];
	g_ts_DhcpGlobalConfig.local_server[port].start_ip[3] = startIp[3];

	g_ts_DhcpGlobalConfig.local_server[port].end_ip[0] = endIp[0];
	g_ts_DhcpGlobalConfig.local_server[port].end_ip[1] = endIp[1];
	g_ts_DhcpGlobalConfig.local_server[port].end_ip[2] = endIp[2];
	g_ts_DhcpGlobalConfig.local_server[port].end_ip[3] = endIp[3];

	g_ts_DhcpGlobalConfig.local_server[port].subnet_mask[0] = netMask[0];
	g_ts_DhcpGlobalConfig.local_server[port].subnet_mask[1] = netMask[1];
	g_ts_DhcpGlobalConfig.local_server[port].subnet_mask[2] = netMask[2];
	g_ts_DhcpGlobalConfig.local_server[port].subnet_mask[3] = netMask[3];
	
	return rc;
}

int ts_dhcpLocalServerLeaseTimeSet(ts_uint32 port, ts_uint32 ltime)
{
	ipc_t rc = IPC_OK;
	int i = 0;
	g_ts_DhcpGlobalConfig.local_server[port].leaseTime = ltime;
	for(i=1;i<255;i++)
	{
		g_ts_DhcpGlobalConfig.ipPool[port][i].total_time = g_ts_DhcpGlobalConfig.local_server[port].leaseTime;
	}

	return rc;
}

int ts_dhcpLocalServerDomainNameSet(ts_uint32 port, ts_uint8 *name)
{
	ipc_t rc = IPC_OK;

    strcpy(g_ts_DhcpGlobalConfig.local_server[port].domain_name,name);
	
	return rc;
}

int ts_dhcpLocalServerGWaddressSet(ts_uint32 port, ts_uint8 *gw_addr)
{
	ipc_t rc = IPC_OK;

    g_ts_DhcpGlobalConfig.local_server[port].gw_addr[0] = gw_addr[0];
	g_ts_DhcpGlobalConfig.local_server[port].gw_addr[1] = gw_addr[1];
	g_ts_DhcpGlobalConfig.local_server[port].gw_addr[2] = gw_addr[2];
	g_ts_DhcpGlobalConfig.local_server[port].gw_addr[3] = gw_addr[3];

	if( g_ts_DhcpGlobalConfig.local_server[port].dnsMode == TS_DHCP_DNS_MODE_AUTOMATIC  )
	{
		g_ts_DhcpGlobalConfig.local_server[port].dhs[0] = g_ts_DhcpGlobalConfig.local_server[port].gw_addr[0];
		g_ts_DhcpGlobalConfig.local_server[port].dhs[1] = g_ts_DhcpGlobalConfig.local_server[port].gw_addr[1];
		g_ts_DhcpGlobalConfig.local_server[port].dhs[2] = g_ts_DhcpGlobalConfig.local_server[port].gw_addr[2];
		g_ts_DhcpGlobalConfig.local_server[port].dhs[3] = g_ts_DhcpGlobalConfig.local_server[port].gw_addr[3];
		
	}
	
	return rc;
}

int ts_dhcpLocalServerDnsModeSet(ts_uint32 port, ts_uint32 dhs_mode)
{
	ipc_t rc = IPC_OK;
	
	g_ts_DhcpGlobalConfig.local_server[port].dnsMode = dhs_mode;

	if( dhs_mode == TS_DHCP_DNS_MODE_AUTOMATIC )
	{
		if( g_ts_DhcpGlobalConfig.local_server[port].gw_addr[0] != 0x0 && g_ts_DhcpGlobalConfig.local_server[port].gw_addr[3] != 0x0)
		{
			g_ts_DhcpGlobalConfig.local_server[port].dhs[0] = g_ts_DhcpGlobalConfig.local_server[port].gw_addr[0];
			g_ts_DhcpGlobalConfig.local_server[port].dhs[1] = g_ts_DhcpGlobalConfig.local_server[port].gw_addr[1];
			g_ts_DhcpGlobalConfig.local_server[port].dhs[2] = g_ts_DhcpGlobalConfig.local_server[port].gw_addr[2];
			g_ts_DhcpGlobalConfig.local_server[port].dhs[3] = g_ts_DhcpGlobalConfig.local_server[port].gw_addr[3];
		}
	}

	return rc;

}

int ts_dhcpLocalServerDnsManuslSet(ts_uint32 port, ts_uint8 *dns1, ts_uint8 *dns2, ts_uint8 *dns3)
{
	ipc_t rc = IPC_OK;

	g_ts_DhcpGlobalConfig.local_server[port].dhs1[0] = dns1[0];
	g_ts_DhcpGlobalConfig.local_server[port].dhs1[1] = dns1[1];
	g_ts_DhcpGlobalConfig.local_server[port].dhs1[2] = dns1[2];
	g_ts_DhcpGlobalConfig.local_server[port].dhs1[3] = dns1[3];

	g_ts_DhcpGlobalConfig.local_server[port].dhs2[0] = dns2[0];
	g_ts_DhcpGlobalConfig.local_server[port].dhs2[1] = dns2[1];
	g_ts_DhcpGlobalConfig.local_server[port].dhs2[2] = dns2[2];
	g_ts_DhcpGlobalConfig.local_server[port].dhs2[3] = dns2[3];

	g_ts_DhcpGlobalConfig.local_server[port].dhs3[0] = dns3[0];
	g_ts_DhcpGlobalConfig.local_server[port].dhs3[1] = dns3[1];
	g_ts_DhcpGlobalConfig.local_server[port].dhs3[2] = dns3[2];
	g_ts_DhcpGlobalConfig.local_server[port].dhs3[3] = dns3[3];

	return rc;
}

	

int ts_dhcpLocalServerInfoGet(ts_uint32 port, ts_dhcpConfigPortLocalServer  *ptr)
{
	
	ipc_t rc = IPC_OK;

	ptr->state = g_ts_DhcpGlobalConfig.local_server[port].state;

	ts_IPaddressTranslate(g_ts_DhcpGlobalConfig.local_server[port].server_ip, ptr->server_ip);
	
	ts_IPaddressTranslate(g_ts_DhcpGlobalConfig.local_server[port].subnet_mask, ptr->subnet_mask);

	ptr->leaseTime = g_ts_DhcpGlobalConfig.local_server[port].leaseTime;
	
	strcpy(ptr->domain_name,g_ts_DhcpGlobalConfig.local_server[port].domain_name);

	ts_IPaddressTranslate(g_ts_DhcpGlobalConfig.local_server[port].gw_addr, ptr->gw_addr);

	ts_IPaddressTranslate(g_ts_DhcpGlobalConfig.local_server[port].start_ip, ptr->start_ip);

	ts_IPaddressTranslate(g_ts_DhcpGlobalConfig.local_server[port].end_ip, ptr->end_ip);

	ptr->dnsMode = g_ts_DhcpGlobalConfig.local_server[port].dnsMode;

	if( ptr->dnsMode == TS_DHCP_DNS_MODE_AUTOMATIC )
	{
		ts_IPaddressTranslate(g_ts_DhcpGlobalConfig.local_server[port].dhs, ptr->dhs);
	}
	else
	{
		ts_IPaddressTranslate(g_ts_DhcpGlobalConfig.local_server[port].dhs1, ptr->dhs1);
		ts_IPaddressTranslate(g_ts_DhcpGlobalConfig.local_server[port].dhs2, ptr->dhs2);
		ts_IPaddressTranslate(g_ts_DhcpGlobalConfig.local_server[port].dhs3, ptr->dhs3);
	}

	
	return rc;

}

int ts_dhcpRemoteClientInfoGet(ts_uint32 port,ts_uint32 ipPool_i,dhcp_remote_client_info *ptr, ts_uint32 *flags)
{
	ipc_t rc = IPC_OK;

	
	if( g_ts_DhcpGlobalConfig.ipPool[port][ipPool_i].flags == TS_DHCP_TRUE)
	{
		//printf("\r\n ts_dhcpRemoteClientInfoGet==>port(%d),ipPool_i(%d)\r\n",port,ipPool_i);
		*flags = TS_DHCP_TRUE;
		ts_IPaddressTranslate(g_ts_DhcpGlobalConfig.Remote_client[port][ipPool_i].client_ip,ptr->client_ip);
		ts_MacaddressTranslate(g_ts_DhcpGlobalConfig.Remote_client[port][ipPool_i].client_mac,ptr->client_mac);
		
		ptr->lease_time	 = 	g_ts_DhcpGlobalConfig.Remote_client[port][ipPool_i].lease_time;
		//printf("\r\n ts_dhcpRemoteClientInfoGet==>client_mac(%02x:%02x:%02x:%02x:%02x:%02x)\r\n",ptr->client_mac[0],ptr->client_mac[1],ptr->client_mac[2],ptr->client_mac[3],ptr->client_mac[4],ptr->client_mac[5]);
		//printf("\r\n ts_dhcpRemoteClientInfoGet==>client_ip(%d.%d.%d.%d)\r\n",ptr->client_ip[0],ptr->client_ip[1],ptr->client_ip[2],ptr->client_ip[3]);
		//printf("\r\n ts_dhcpRemoteClientInfoGet==>ptr->lease_time(%d)\r\n",ptr->lease_time);
	}
	else
	{
		*flags = TS_DHCP_FLASE;
	}
	
	
	//printf("\r\n ts_dhcpRemoteClientInfoGet==>*flags(%d)\r\n",*flags);
	
	return rc;
}
long long ts_change_num(unsigned char *str, int length)
{
   char revstr[128] = {0}; //根据十六进制字符串的长度，这里注意数组不要越�?
   long long num[128] = {0};
   long long count = 1;
   long long result = 0;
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


int ts_debugfindportpmbyvid(ts_uint32 id, ts_uint32 *tagPm, ts_uint32 *untagPm)
{
	ipc_t rc = IPC_OK;
	int count = 0,unit = 0,i=0;
	ts_uint32 tgp,utgp;
	bcm_vlan_data_t *list;
	char pfmtp[_SHR_PBMP_FMT_LEN],pfmtu[_SHR_PBMP_FMT_LEN];
	
	rc = bcm_vlan_list(unit, &list, &count);
	if( rc < 0 )
	{
		printf("ts_debugvlanshow==> bcm_vlan_list return [rc(%d)] \r\n",rc);
		return rc;
	}
	//printf("ts_debugvlanshow==> id(%d), count(%d), _SHR_PBMP_FMT_LEN67(%d),_SHR_PBMP_WORD_MAX8(%d)\r\n",id,count,_SHR_PBMP_FMT_LEN,_SHR_PBMP_WORD_MAX);
	for (i = 0; i < count; i++) 
	{
		//printf("111==>i=%d�?vlan_tag(%d) \r\n",i,list[i].vlan_tag);
            if ( list[i].vlan_tag == id) {
					//*tagPm 		= list[i].port_bitmap;
					//*untagPm 	= list[i].ut_port_bitmap;
				_SHR_PBMP_FMT(list[i].port_bitmap, pfmtp);
                _SHR_PBMP_FMT(list[i].ut_port_bitmap, pfmtu);
			//printf("i(%d),port_bitmap(%s), ut_port_bitmap(%s)\r\n",i,pfmtp,pfmtu);
				
				tgp = ts_change_num(pfmtp, strlen(pfmtp));
				utgp = ts_change_num(pfmtu, strlen(pfmtu));
				break;
            }
     }
	//printf("222==>i=%d,  rc(%d),tgp(0x%x), utgp(0x%x) \r\n",i,rc,tgp,utgp);
	bcm_vlan_list_destroy(unit, list, count);
 
	*tagPm = tgp;
	*untagPm = utgp; 
		//printf("333==>i=%d,  rc(%d),*tagPm(0x%x), *untagPm(0x%x) \r\n",i,rc,*tagPm,*untagPm);
	return rc;
}

/****************************************************************************************
Function	: sw_dhcp_cmd
Describe	: dhcp cmd call
Author		: Bert.lee
Date		: 2018/11/30
*****************************************************************************************/
ipc_t sw_dhcp_cmd(int resp_mod, int cmd, char *data, int len)
{
	ipc_t rc = IPC_OK;

	ts_dhcp_msg *msg = NULL;
	msg = (ts_dhcp_msg *)data;
	
	//check data length    
	PRINT_LOG(PRINT_VAL, "len[%d] data[%d]", sizeof(ts_dhcp_msg), strlen(data));	
	PRINT_LOG(PRINT_VAL, "msg->msg[%s] data[%s]", msg->msg, data); 
	if(len != sizeof(ts_dhcp_msg)){
		print_err("unknown length, %d \r\n", len);
		return IPC_ERR_LEN;
	}
	
	PRINT_LOG(PRINT_VAL, "msg->action[%d]", msg->action);
	switch(msg->action){
		case CMD_SWITCH_DHCP_INIT:
			rc = ts_sw_dhcp_init();
			break;
		case CMD_DHCP_GLOBAL_CONFIG_SET:
			rc = sw_dhcp_global_config_set(resp_mod, cmd, data, len);
			break;
		case CMD_DHCP_GLOBAL_CONFIG_GET:
			rc = sw_dhcp_global_config_get(resp_mod, cmd, data, len);
			break;
		case CMD_SW_DHCP_SNOOPING_SET:
            rc = sw_cmd_dhcp_snooping_set(resp_mod, cmd, data, len);
		    break;
		case CMD_SW_DHCP_SNOOPING_GET_ALL:
            rc = sw_cmd_dhcp_snooping_get_all(resp_mod, cmd, data, len);
		    break;

		default:
		  print_err("unknown command, %d\n", msg->action);
		  break;
	}

	return rc;
}

int ts_dhcpRelayOption82Set(void * data)
{
    int rv=0;
    unsigned char remote_id[6]={0};
    ts_dhcp_msg * msg = (ts_dhcp_msg *)data;

    if(g_relay4_server_entry.option82_state == 0)
    {
    return SW_RT_DHCPV4_RELAY_OPTION82_NOT_ENABLE;
    }

    g_relay4_server_entry.option82_mode = msg->relay_action;
#if 0
    g_relay4_server_entry.option_mode = msg->option_mode;
    if(1 == msg->option_mode)
    {
        g_relay4_server_entry.circuit_mode = msg->circuit_mode;
        if(msg->relay_action == ACT_DROP || msg->relay_action == ACT_FORWARD_UNCHANGE)
        {
            g_relay4_server_entry.circuit_default = 0;
            g_relay4_server_entry.circuit_id_len = 0;
            memset(g_relay4_server_entry.circuit_id, 0, sizeof(g_relay4_server_entry.circuit_id));
        }else if(msg->relay_action == ACT_FORWARD_APPEND || msg->relay_action == ACT_FORWARD_REPLACE)
        {
            g_relay4_server_entry.circuit_default = msg->circuit_default;
            if(!msg->circuit_default){
                g_relay4_server_entry.circuit_default = 0;
                g_relay4_server_entry.circuit_id_len = msg->circuit_id_len;
                memcpy(g_relay4_server_entry.circuit_id, msg->circuit_id, msg->circuit_id_len);
            }else{
                g_relay4_server_entry.circuit_default = 1;
                g_relay4_server_entry.circuit_id_len = 0;
                memset(g_relay4_server_entry.circuit_id, 0, sizeof(g_relay4_server_entry.circuit_id));
            }
        }else
        {
            print_err("Invalid dhcp-relay option82 action[%u]", msg->relay_action);
            return -1;
        }
    }else if(2 == msg->option_mode)
    {
        g_relay4_server_entry.remote_mode = msg->remote_mode;
        if(msg->relay_action == ACT_DROP || msg->relay_action == ACT_FORWARD_UNCHANGE)
        {
            g_relay4_server_entry.remote_default = 0;
            g_relay4_server_entry.remote_id_len = 0;
            memset(g_relay4_server_entry.remote_id, 0, sizeof(g_relay4_server_entry.remote_id));	
        }else if(msg->relay_action == ACT_FORWARD_APPEND || msg->relay_action == ACT_FORWARD_REPLACE)
        {
            g_relay4_server_entry.remote_default = msg->remote_default;
            if(!msg->remote_default){
                g_relay4_server_entry.remote_default = 0;
                g_relay4_server_entry.remote_id_len = msg->remote_id_len;
                memcpy(g_relay4_server_entry.remote_id, msg->remote_id, msg->remote_id_len);
            }else{
                g_relay4_server_entry.remote_default = 1;
                sw_vlan_inband_virtual_if_mac_gen(remote_id);
                memcpy(g_relay4_server_entry.remote_id, remote_id, sizeof(remote_id));
                g_relay4_server_entry.remote_id_len = sizeof(remote_id);
            }
        }else
        {
            print_err("Invalid dhcp-relay option82 action[%u]", msg->relay_action);
            return -1;
        }
    }else
    {
        print_err("Invalid dhcp-relay option82 option_mode[%u]", msg->option_mode);
        return -1;
    }
#endif

return rv;
}

int ts_dhcpRelayOption82SetCircuitID(void * data)
{
    int rv=0;
    unsigned char remote_id[6]={0};
    ts_dhcp_msg * msg = (ts_dhcp_msg *)data;

    if(g_relay4_server_entry.option82_state == 0){
        return SW_RT_DHCPV4_RELAY_OPTION82_NOT_ENABLE;
    }

    if(g_relay4_server_entry.option82_mode == ACT_DROP || g_relay4_server_entry.option82_mode == ACT_FORWARD_UNCHANGE){
        g_relay4_server_entry.circuit_key = 0;
        g_relay4_server_entry.circuit_default = 0;
        g_relay4_server_entry.circuit_id_len = 0;
        memset(g_relay4_server_entry.circuit_id, 0, sizeof(g_relay4_server_entry.circuit_id));
        return SW_RT_DHCPV4_RELAY_OPTION82_DROP_UNCHANGE;
    }else if(g_relay4_server_entry.option82_mode == ACT_FORWARD_APPEND || g_relay4_server_entry.option82_mode == ACT_FORWARD_REPLACE){
        g_relay4_server_entry.circuit_default = 0;
        g_relay4_server_entry.circuit_mode = 0;
        g_relay4_server_entry.circuit_key = msg->circuit_key;
        print_debug("Invalid dhcp-relay option82 circuit_key[%d]", g_relay4_server_entry.circuit_key);
        if(g_relay4_server_entry.circuit_key == 1){      //string
            g_relay4_server_entry.circuit_id_len = msg->circuit_id_len;
            memcpy(g_relay4_server_entry.circuit_id, msg->circuit_id, msg->circuit_id_len);
        }else{
            g_relay4_server_entry.circuit_id_len = 0;
            memset(g_relay4_server_entry.circuit_id, 0, sizeof(g_relay4_server_entry.circuit_id));
        }
    }else{
        print_err("Invalid dhcp-relay option82 action[%u]", g_relay4_server_entry.option82_mode);
        return -1;
    }

    return rv;
}

int ts_dhcpRelayOption82SetRemoteID(void * data)
{
    int rv=0;
    unsigned char remote_id[6]={0};
    ts_dhcp_msg * msg = (ts_dhcp_msg *)data;

    if(g_relay4_server_entry.option82_state == 0){
        return SW_RT_DHCPV4_RELAY_OPTION82_NOT_ENABLE;
    }

    if(g_relay4_server_entry.option82_mode == ACT_DROP || g_relay4_server_entry.option82_mode == ACT_FORWARD_UNCHANGE){
        g_relay4_server_entry.remote_key = 0;
        g_relay4_server_entry.remote_default = 0;
        g_relay4_server_entry.remote_id_len = 0;
        memset(g_relay4_server_entry.remote_id, 0, sizeof(g_relay4_server_entry.remote_id));
        return SW_RT_DHCPV4_RELAY_OPTION82_DROP_UNCHANGE;
    }else if(g_relay4_server_entry.option82_mode == ACT_FORWARD_APPEND || g_relay4_server_entry.option82_mode == ACT_FORWARD_REPLACE){
        g_relay4_server_entry.remote_default = 0;
        g_relay4_server_entry.remote_mode = 0;
        g_relay4_server_entry.remote_key = msg->remote_key;
        print_debug("Invalid dhcp-relay option82 remote_key[%d]", g_relay4_server_entry.remote_key);
        if(g_relay4_server_entry.remote_key == 1){      //string
            g_relay4_server_entry.remote_id_len = msg->remote_id_len;
            memcpy(g_relay4_server_entry.remote_id, msg->remote_id, msg->remote_id_len);
        }else{
            g_relay4_server_entry.remote_id_len = 0;
            memset(g_relay4_server_entry.remote_id, 0, sizeof(g_relay4_server_entry.remote_id));
        }
    }else{
        print_err("Invalid dhcp-relay option82 action[%u]", g_relay4_server_entry.option82_mode);
        return -1;
    }

    return rv;
}

int ts_dhcpRelayOption82Get(void * data)
{
	int rv=0;
	ts_dhcp_msg * msg = (ts_dhcp_msg *)data;	

	msg->relay_action = g_relay4_server_entry.option82_mode;
	msg->circuit_mode = g_relay4_server_entry.circuit_mode;
	msg->circuit_default = g_relay4_server_entry.circuit_default;
	msg->circuit_id_len = g_relay4_server_entry.circuit_id_len;
	memcpy(msg->circuit_id, g_relay4_server_entry.circuit_id, g_relay4_server_entry.circuit_id_len);	
	msg->remote_default = g_relay4_server_entry.remote_default;
	msg->remote_id_len = g_relay4_server_entry.remote_id_len;
	memcpy(msg->remote_id, g_relay4_server_entry.remote_id, g_relay4_server_entry.remote_id_len);
	
	return rv;
}

int ts_dhcpRelayOption82Del(void * data)
{
	int rv=0;
	ts_dhcp_msg * msg = (ts_dhcp_msg *)data;

	g_relay4_server_entry.option82_mode = 0;
	g_relay4_server_entry.circuit_mode = 0;
	g_relay4_server_entry.circuit_default = 1;
	g_relay4_server_entry.circuit_id_len = 0;
	memset(g_relay4_server_entry.circuit_id, 0, sizeof(g_relay4_server_entry.circuit_id));
	
	return rv;
}

int ts_dhcpRelayOption82StateSet(void * data)
{
	int rv=0;
	ts_dhcp_msg * msg = (ts_dhcp_msg *)data;
	ts_dhcpv4_relay_server_entry * server_entry;

	server_entry = (ts_dhcpv4_relay_server_entry *)msg->msg;

	g_relay4_server_entry.option82_state = 	server_entry->option82_state;
	
	return rv;
}

int ts_dhcpRelayInformationShow(void * data)
{
	int rv=0;
	ts_dhcp_msg * msg = (ts_dhcp_msg *)data;
	ts_dhcpv4_relay_server_entry * server_entry;	

	server_entry = (ts_dhcpv4_relay_server_entry *)msg->msg;

	if(g_dhcpv4_server_relay_flag != 0){		//relay
		msg->rsv = 1;
	}else{
		msg->rsv = 0;
	}

	memcpy(server_entry, &g_relay4_server_entry, sizeof(g_relay4_server_entry));
	
	return rv;
}


ipc_t sw_dhcpPortConfig_cmd(int resp_mod, int cmd, char *data, int len)
{
	ts_dhcp_msg *msg = NULL;

	u32_t  port_id = 0;
	ipc_t rc = IPC_OK;
	oltport pbm;
	u8_t buf[256] = {0};
	int unit = 0;
	u8_t smac_addr[6] = {0};
	u8_t ip_addr[4] = {0};
	ts_dhcp_optionConfig Relay_op60_info;
	ts_dhcp_optionConfig Snooping_op82_info;
	ts_uint8 start_ip[4] = {0};
	ts_uint8 end_ip[4] = {0};
	ts_uint8 net_mask[4] = {0};
	ts_uint8 gw_addr[4] = {0};
	ts_uint8 dns1[4] = {0};
	ts_uint8 dns2[4] = {0};
	ts_uint8 dns3[4] = {0};
	//ts_dhcpConfigPortLocalServer local_server;
	
	clear_oltport(pbm);
	
	memset(buf, 0x00, sizeof(buf));
	memset(&Relay_op60_info,0x0,sizeof(ts_dhcp_optionConfig));
	memset(&Snooping_op82_info,0x0,sizeof(ts_dhcp_optionConfig));
	//memset(&local_server,0x0,sizeof(ts_dhcpConfigPortLocalServer));
	
	msg = (ts_dhcp_msg *)data;	
	switch(msg->action){
		case CMD_DHCP_OP60_ACTION_SET:
			rc = ts_DhcpPortOp60ActionSet(msg->pbmp, msg->dhcp_act, msg->portid);
		    break;
			
		case CMD_DHCP_OP60_ACTION_GET:
			rc = ts_DhcpPortOp60ActionGet(msg->pbmp, msg->dhcp_act, msg->portid);
		    if(rc){
		        print_err("[dhcpPortConfig] dhcp get failed.%s", format_panel_tagport(buf, msg->pbmp, pbm));
		    }
		    ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(ts_dhcp_msg), &rc);
			break;
		case CMD_DHCP_SMAC_ADDR_PORT_GET:
			//printf("\r\nmsg->msg: %s \r\n",msg->msg);
			sscanf(msg->msg,"%x:%x:%x:%x:%x:%x",&smac_addr[0],&smac_addr[1],&smac_addr[2],&smac_addr[3],&smac_addr[4],&smac_addr[5]);
			//printf("\r\nsmac_addr: %02x:%02x:%02x:%02x:%02x:%02x \r\n",smac_addr[0],smac_addr[1],smac_addr[2],smac_addr[3],smac_addr[4],smac_addr[5]);
			
			rc = ts_debugmacGETPORT( unit,smac_addr);
			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(ts_dhcp_msg), &rc);
			break;
		case CMD_DHCP_RELAY_SERVER_IP_SET:
			//printf("\r\nmsg->msg: %s \r\n",msg->msg);
			rc = ts_dhcpRelayServeripSet(msg);
			break;
		case CMD_DHCP_RELAY_SERVER_IP_GET:
			rc = ts_dhcpRelayServeripGet(msg);
			//printf("\r\nip_addr: %d.%d.%d.%d \r\n",ip_addr[0],ip_addr[1],ip_addr[2],ip_addr[3]);
			//sprintf(msg->msg,"%d.%d.%d.%d",ip_addr[0],ip_addr[1],ip_addr[2],ip_addr[3]);
			//printf("\r\nmsg->msg: %s \r\n",msg->msg);
			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(ts_dhcp_msg), &rc);
			break;
		case CMD_DHCP_RELAY_SERVER_IP_DEL:
			rc = ts_dhcpRelayServeripDel(msg);
			break;
		case CMD_DHCP_RELAY_EGRESS_PORT_SET:
			rc = ts_dhcpRelayEgreePortSet(msg->portid);
			break;
		case CMD_DHCP_RELAY_EGRESS_PORT_GET:
			rc = ts_dhcpRelayEgreePortGet(&msg->portid);
			//printf("CMD_DHCP_RELAY_EGRESS_PORT_GET==> msg->portid: %d\r\n",msg->portid);
			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(ts_dhcp_msg), &rc);
			break;
		case CMD_DHCP_SNOOPING_TRUST_SET:
			rc = ts_dhcpSnoopingTrustSet(msg->portid,msg->flags);
			break;
		case CMD_DHCP_SNOOPING_TRUST_GET:
			rc = ts_dhcpSnoopingTrustGet(msg->portid,&msg->flags);
		//	printf("CMD_DHCP_SNOOPING_TRUST_GET�?=> msg->portid: %d,msg->flags=%d\r\n",msg->portid,msg->flags);
			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(ts_dhcp_msg), &rc);
			break;
		case CMD_DHCP_RELAY_OPTION60_SET:
			Relay_op60_info.op_act		= msg->dhcp_act;
			Relay_op60_info.op_len		= msg->flags;
			strcpy(Relay_op60_info.op_data.str,msg->msg);
			rc = ts_dhcpRelayOption60Set(Relay_op60_info);
			break;

		case CMD_DHCP_RELAY_OPTION60_GET:
			rc = ts_dhcpRelayOption60Get(&Relay_op60_info);
			
			msg->dhcp_act = Relay_op60_info.op_act;
			msg->flags	  = Relay_op60_info.op_len;
			strcpy(msg->msg,Relay_op60_info.op_data.str);
			
			//printf("CMD_DHCP_RELAY_OPTION60_GET msg->dhcp_act(%d)",msg->dhcp_act);
			//printf("CMD_DHCP_RELAY_OPTION60_GET msg->flags(%d)",msg->flags);
			//printf("CMD_DHCP_RELAY_OPTION60_GET msg->msg(%s)",msg->msg);
			
			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(ts_dhcp_msg), &rc);
			break;
		case CMD_DHCP_SNOOPING_OP82_INFOMATION_SET:
			
			Snooping_op82_info.op_act		= msg->dhcp_act;
			Snooping_op82_info.op_len		= msg->flags;
			strcpy(Snooping_op82_info.op_data.str,msg->msg);
			rc = ts_dhcpSnoopingInfomationSet(&Snooping_op82_info);
			break;
		case CMD_DHCP_SNOOPING_OP82_INFOMATION_GET:
			rc = ts_dhcpSnoopingInfomationGet(&Snooping_op82_info);
			
			msg->dhcp_act = Snooping_op82_info.op_act;
			msg->flags	  = Snooping_op82_info.op_len;
			strcpy(msg->msg,Snooping_op82_info.op_data.str);
			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(ts_dhcp_msg), &rc);
			break;
		case CMD_DHCP_LOCAL_SERVER_STATE_SET:
			rc = ts_dhcpLocalServerStateSet(msg->portid, msg->flags);
			break;
		case CMD_DHCP_LOCAL_SERVER_IPADDR_SET:
			sscanf(msg->msg, "%d.%d.%d.%d", &ip_addr[0],&ip_addr[1],&ip_addr[2],&ip_addr[3]);
			rc = ts_dhcpLocalServerIpSet(msg->portid, ip_addr);
			break;
		case CMD_DHCP_LOCAL_SERVER_IPPOOL_SET:
			//printf("======> msg->msg: %s\r\n",msg->msg);
			#if 0
			sscanf(msg->msg, "%d.%d.%d.%d,%d.%d.%d.%d,%d.%d.%d.%d", &start_ip[0],&start_ip[1],&start_ip[2],&start_ip[3],
					&end_ip[0],&end_ip[1],&end_ip[2],&end_ip[3],
					&net_mask[0],&net_mask[1],&net_mask[2],&net_mask[3]);
			#endif
			ts_IPaddressTranslate(msg->lser.start_ip, start_ip);
			ts_IPaddressTranslate(msg->lser.end_ip, end_ip);
			ts_IPaddressTranslate(msg->lser.subnet_mask, net_mask);
			rc = ts_dhcpLocalServerIppoolSet(msg->portid, start_ip, end_ip, net_mask);
			break;
		case CMD_DHCP_LOCAL_SERVER_DNS_MODE_SET:
			if( msg->flags == TS_DHCP_DNS_MODE_MANUAL)
			{
				rc = ts_dhcpLocalServerDnsModeSet(msg->portid, msg->flags);
				#if 0
				sscanf(msg->msg,"%d.%d.%d.%d,%d.%d.%d.%d,%d.%d.%d.%d",&dns1[0],&dns1[1],&dns1[2],&dns1[3],
						&dns2[0],&dns2[1],&dns2[2],&dns2[3]
						,&dns3[0],&dns3[1],&dns3[2],&dns3[3]);
				#endif
				ts_IPaddressTranslate(msg->lser.dhs1, dns1);
				ts_IPaddressTranslate(msg->lser.dhs2, dns2);
				ts_IPaddressTranslate(msg->lser.dhs3, dns3);
				rc |= ts_dhcpLocalServerDnsManuslSet(msg->portid, dns1, dns2, dns3);
			}
			else
			{
				rc = ts_dhcpLocalServerDnsModeSet(msg->portid, msg->flags);
			}
			break;
		case CMD_DHCP_LOCAL_SERVER_DOMAIN_NAME_SET:
			
			rc = ts_dhcpLocalServerDomainNameSet(msg->portid, msg->msg);
			
			break;
		case CMD_DHCP_LOCAL_SERVER_GWADDR_SET:
			sscanf(msg->msg,"%d.%d.%d.%d",&gw_addr[0],&gw_addr[1],&gw_addr[2],&gw_addr[3]);
			
			rc = ts_dhcpLocalServerGWaddressSet(msg->portid, gw_addr);
		
			break;
		case CMD_DHCP_LOCAL_SERVER_LEASE_TIME_SET:
			rc = ts_dhcpLocalServerLeaseTimeSet(msg->portid, msg->flags);
			
			break;
		case CMD_DHCP_LOCAL_SERVER_INFO_GET:
			rc = ts_dhcpLocalServerInfoGet(msg->portid,&msg->lser);
			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(ts_dhcp_msg), &rc);
			break;
		case CMD_DHCP_REMOTE_CLIENT_INFO_GET:
			rc = ts_dhcpRemoteClientInfoGet(msg->portid,msg->groupID,&msg->rclient,&msg->flags);
			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(ts_dhcp_msg), &rc);
			break;
		case CMD_TS_DEBUG_VLAN_SHOW:
			rc = ts_debugfindportpmbyvid(msg->vlan_id, &msg->tagPm, &msg->untagPm);
			//printf("resp_mod vlan_id(%d), tagPm(0x%x), untagPm(0x%x)\r\n",msg->vlan_id,msg->tagPm,msg->untagPm);
			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(ts_dhcp_msg), &rc);
			break;
		case CMD_DHCP_RELAY_OPT82_SET:
			rc = ts_dhcpRelayOption82Set((void *)data);
			break;
		case CMD_DHCP_RELAY_OPT82_SET_CIRCUIT_ID:
		    rc = ts_dhcpRelayOption82SetCircuitID((void *)data);
		    break;
		case CMD_DHCP_RELAY_OPT82_SET_REMOTE_ID:
			rc = ts_dhcpRelayOption82SetRemoteID((void *)data);
			break;
		case CMD_DHCP_RELAY_OPT82_GET:
			rc = ts_dhcpRelayOption82Get((void *)data);
			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(ts_dhcp_msg), &rc);
			break;
		case CMD_DHCP_RELAY_OPT82_DEL:
			rc = ts_dhcpRelayOption82Del((void *)data);
			//ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(ts_dhcp_msg), &rc);
			break;
		case CMD_DHCP_RELAY_OPT82_STATE_SET:
			rc = ts_dhcpRelayOption82StateSet((void *)data);
			break;
		case CMD_DHCP_RELAY_INFO_SHOW:
			rc = ts_dhcpRelayInformationShow((void *)data);
			ipc_ack(resp_mod, cmd, (u8_t *)msg, sizeof(ts_dhcp_msg), &rc);
			rc = RT_HAS_SEND_ACK;
			break;
	    default:
	        print_err("unknown command, %d\n", msg->action);
	        break;
	    }
	return rc;
}


/*check port vlan configuration*/
bool ts_port_is_vlan_member(int port, unsigned short vlan)
{
	if( oltport_is_member(port, g_switch_data.vlan.vlan_tab[vlan-1].tagged_pbmp))
	{
		return TRUE;
	}

	return FALSE;
}

bool ts_port_is_vlan_untag(int port, unsigned short vlan)
{
	if(oltport_is_member(port, g_switch_data.vlan.vlan_tab[vlan-1].untagged_pbmp))
	{
		return TRUE;
	}

	return FALSE;
}

unsigned char
ts_get_onu_id(int phyport, int gem_id)
{
    unsigned char onu_id;
	int rv = 0;
	gpon_plat_msg msg;
	unsigned char *p_onu_id = NULL;
    
    print_debug(" phyport = %d gem_id = %d ", phyport, gem_id);

    /*get onu id*/	
	memset(&msg, 0x00, sizeof(gpon_plat_msg));
	msg.dev_id = GPON_DEVICE_DEFAULT_ID;
	msg.pon_id = if_sw_to_panel(phyport) - 1;
	msg.gem_port_id = gem_id;
	
	rv = bsp_sw2gpon_get_oun_id_by_gem_id(&msg);
	if(0 != rv){
		if(GPON_GEMPORT_RT_GEMPORT_NOT_CONFIGURED == rv){
			print_debug("  Failure: The gemport not configured!");
		}
		else{
			print_debug("  Error: Operation fail[%d]!", rv);
		}
		return -1;
	}
	
	p_onu_id = (UINT8 *)&msg;
	onu_id = *p_onu_id;	

    print_debug("  onu id = %d !", onu_id);

	return onu_id;
}


