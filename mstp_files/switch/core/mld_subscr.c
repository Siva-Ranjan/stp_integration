/*
* FileName:         mld_snooping.c
* 
* Description:      This software is licensed for use according to the terms 
*                   set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
* 
* Author:           Vincent.Zhu,  Date: 20190808
* 
*/


#include "mld.h"



void ts_mld_subscr_destroy(mld_subscr_s *subscr)
{
	/* Free the group subscr*/
	if(subscr){
		free(subscr);
		subscr = NULL;
	}
}


void ts_mld_subscr_init(mld_group_s *group)
{
	if(group){	
		group->subscr = list_new();
		group->subscr->del = (void(*)(void *)) ts_mld_subscr_destroy;	
	}
}



