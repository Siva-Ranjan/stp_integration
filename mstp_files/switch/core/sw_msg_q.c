/*
******************************************
* Author: Mandy.yang
* Date  : 2019-07-01
******************************************
*/

#include "sw_msg_q.h"
#include <sys/ipc.h>
#include <stdio.h>
#include <string.h>
#include "app_global.h"
#include <log.h>



static int g_sw_msqid = -1;


int sw_msg_q_create(key_t key)
{
    return msgget(key, IPC_CREAT|0666);
}

int sw_msg_q_rev(sw_msgbuf_t *buf)
{
    int len;

    if(!buf){
        printf("==>[Error] buf = NULL!\r\n");
        return -1;
    }
    if(g_sw_msqid < 0){
        printf("==>[Error] g_sw_msqid = %d!\r\n", g_sw_msqid);
        return -1;
    }

    len = msgrcv(g_sw_msqid, buf, TS_SW_MSG_Q_REV_LEN, 0, 0);
    if(len < 0){
        perror("==>[Error] sw_msg_q_rev fail!") ;
        return -1;
    }
    
    return len;
}

int sw_ospf_msg_q_process(int cmd, int module,sw_zebra_route_t *sw_route)
{
    int rv = 0;

    if(!sw_route) return -1;
        
    switch(cmd){
        case TS_OSPF_CMD_ADD_ROUTE:
            rv = sw_cmd_zebra_route_add(module, sw_route);
            break;
        case TS_OSPF_CMD_DEL_ROUTE:
            rv = sw_cmd_zebra_route_del(sw_route);
            break;
        default:
            print_debug("==>[Warning] cmd = %d, unknown!", cmd);
            break;
    }
    
    return rv;
}


int sw_ospf6_msg_q_process(int cmd, int module,sw_zebra_route_ip6_t *sw_route)
{
    int rv = 0;

    if(!sw_route) return -1;
        
    switch(cmd){
        case TS_OSPFV3_CMD_ADD_ROUTE:
            rv = sw_cmd_zebra_route_ip6_add(module, sw_route);
            break;
        case TS_OSPFV3_CMD_DEL_ROUTE:
            rv = sw_cmd_zebra_route_ip6_del(sw_route);
            break;
        default:
            print_debug("==>[Warning] cmd = %d, unknown!", cmd);
            break;
    }
    
    return rv;
}



int sw_rip_msg_q_process(int cmd, int module,sw_zebra_route_t *sw_route)
{
    int rv = 0;

    if(!sw_route) return -1;
        
    switch(cmd){
        case TS_RIP_CMD_ADD_ROUTE:
            rv = sw_cmd_zebra_route_add(module, sw_route);
            break;
        case TS_RIP_CMD_DEL_ROUTE:
            rv = sw_cmd_zebra_route_del(sw_route);
            break;
        default:
            print_debug("==>[Warning] cmd = %d, unknown!", cmd);
            break;
    }
    
    return rv;
}


int sw_ripng_msg_q_process(int cmd, int module,sw_zebra_route_ip6_t *sw_route)
{
    int rv = 0;

    if(!sw_route) return -1;
        
    switch(cmd){
        case TS_RIPNG_CMD_ADD_ROUTE:
            rv = sw_cmd_zebra_route_ip6_add(module, sw_route);
            break;
        case TS_RIPNG_CMD_DEL_ROUTE:
            rv = sw_cmd_zebra_route_ip6_del(sw_route);
            break;
        default:
            print_debug("==>[Warning] cmd = %d, unknown!", cmd);
            break;
    }
    
    return rv;
}



//int sw_bgp_msg_q_process(int cmd, int module,sw_zebra_route_t *sw_route)
int sw_bgp_msg_q_process(sw_msgbuf_t *buf)
{
    int rv = 0;

    if(!buf) return -1;
        
    switch(buf->cmd){
        case TS_BGP_CMD_ADD_ROUTE:
            rv = sw_cmd_zebra_route_add(buf->module, buf->mtext);
            break;
        case TS_BGP_CMD_DEL_ROUTE:
            rv = sw_cmd_zebra_route_del(buf->mtext);
            break;
        case TS_BGP_CMD_ADD_ROUTE_IP6:
            rv = sw_cmd_zebra_route_ip6_add(buf->module, buf->mtext);
            break;
        case TS_BGP_CMD_DEL_ROUTE_IP6:
            rv = sw_cmd_zebra_route_ip6_del(buf->mtext);
            break;        
        default:
            print_debug("==>[Warning] cmd = %d, unknown!", buf->cmd);
            break;
    }
    
    return rv;
}

int sw_bgp_ip6_msg_q_process(int cmd, int module,sw_zebra_route_ip6_t *sw_route)
{
    int rv = 0;

    if(!sw_route) return -1;
        
    switch(cmd){
        case TS_BGP_CMD_ADD_ROUTE:
            rv = sw_cmd_zebra_route_ip6_add(module, sw_route);
            break;
        case TS_BGP_CMD_DEL_ROUTE:
            rv = sw_cmd_zebra_route_ip6_del(sw_route);
            break;
        default:
            print_debug("==>[Warning] cmd = %d, unknown!", cmd);
            break;
    }
    
    return rv;
}


void *sw_msg_q_handler(void *arg)
{
    int rv;
    sw_msgbuf_t buf;

    while(1)
    {
        memset(&buf, 0x0, sizeof(sw_msgbuf_t));
        rv = sw_msg_q_rev(&buf);
        if(rv < 0) continue;
        
        switch(buf.module){
            case TS_MSG_Q_MODULE_OSPF:
                sw_ospf_msg_q_process(buf.cmd, buf.module,buf.mtext);
                break;
            case TS_MSG_Q_MODULE_OSPFV3:
                sw_ospf6_msg_q_process(buf.cmd, buf.module,buf.mtext);
                break;
            case TS_MSG_Q_MODULE_RIP:
                sw_rip_msg_q_process(buf.cmd, buf.module,buf.mtext);
                break;
            case TS_MSG_Q_MODULE_RIPNG:
                sw_ripng_msg_q_process(buf.cmd, buf.module,buf.mtext);
                break;
            case TS_MSG_Q_MODULE_BGP:
                sw_bgp_msg_q_process(&buf);
                break;   
#if 0
            case TS_MSG_Q_MODULE_BGP_IP6:
                sw_bgp_ip6_msg_q_process(buf.cmd, buf.module,buf.mtext);
                break;                
#endif
            default:
                print_debug("==>[Warning] module = %d, unknown!", buf.module);
                break;
        }
    }

}


void sw_msg_q_init()
{
    pthread_t pth_id;

    g_sw_msqid = sw_msg_q_create(KEY_SW_MSG_QUEUE_PROCESS);
    if(g_sw_msqid < 0){
        perror("==>[SW] sw_msg_q_create fail!");
        return ;
    }
    
    if(pthread_create(&pth_id, NULL, sw_msg_q_handler, NULL) != 0){
        fprintf(stderr,"==>%s():[Error] pthread_create fail!", __func__);
        return ;
    }

}


