//added by mandy @20191104 for service-port ds-traffic

#include <log.h>
#include <app_types.h>
#include <ipc_global.h>
#include <port_parse.h>
#include <app_global.h>
#include <err.h>

#include <bcm/cosq.h>
#include <sw_cosq.h>


sw_eh_queue_table_t g_eh_queue[SYS_PON_PORT_MAX];


int ts_sw_eh_queue_allocate(UINT8 pon_id)
{
    int index;
    int queue_max_num;

    if(pon_id >= SYS_PON_PORT_MAX){
        printf("==>%s():[Error] pon_id = %d, out of range!\r\n", __func__, pon_id);
        return ERR_OUT_OF_RANGE;
    }

    if(g_eh_queue[pon_id].num > TS_EH_QUEUE_MAX_NUM_PER_PORT)
        queue_max_num = TS_EH_QUEUE_MAX_NUM_PER_PORT;
    else
        queue_max_num = g_eh_queue[pon_id].num;

    for(index = 0; index < queue_max_num; index++)
    {
        if(0 == g_eh_queue[pon_id].entry[index].in_used)
        {
            g_eh_queue[pon_id].entry[index].in_used = 1;
            return index+1;
        }
    }
    print_warn("==>[Error] g_eh_queue[%d].num = %d, No resources!", pon_id, g_eh_queue[pon_id].num);
    
    return ERR_NO_RESOURCE;
}

// 0 < index <= TS_EH_QUEUE_MAX_NUM_PER_PORT
void ts_sw_eh_queue_free(UINT8 pon_id, UINT16 index)
{
    if(pon_id >= SYS_PON_PORT_MAX){
        printf("==>%s():[Error] pon_id = %d, out of range!\r\n", __func__, pon_id);
        return ;
    }
    if(0 == index || index > TS_EH_QUEUE_MAX_NUM_PER_PORT){
        printf("==>%s():[Error] index = %d, out of range!\r\n", __func__, index);
        return ;
    }
    index -= 1;
    
    g_eh_queue[pon_id].entry[index].in_used = 0;
    
}

int ts_sw_eh_queue_get_by_index(UINT8 pon_id, UINT16 index)
{
    if(pon_id >= SYS_PON_PORT_MAX){
        printf("==>%s():[Error] pon_id = %d, out of range!\r\n", __func__, pon_id);
        return ERR_OUT_OF_RANGE;
    }
    if(0 == index || index > TS_EH_QUEUE_MAX_NUM_PER_PORT){
        printf("==>%s():[Error] index = %d, out of range!\r\n", __func__, index);
        return ERR_OUT_OF_RANGE;
    }
    index -= 1;

    return g_eh_queue[pon_id].entry[index].eh_queue;
}

int ts_sw_eh_queue_link(UINT8 pon_id, int eh_queue)
{
    int index;

    if(pon_id >= SYS_PON_PORT_MAX){
        printf("==>%s():[Error] pon_id = %d, out of range!\r\n", __func__, pon_id);
        return ERR_OUT_OF_RANGE;
    }
    
    if(g_eh_queue[pon_id].num >= TS_EH_QUEUE_MAX_NUM_PER_PORT)
    {
        printf("==>%s():[Error] out of range!\r\n", __func__);
        return ERR_OUT_OF_RANGE;
    }
    index = g_eh_queue[pon_id].num;
    
    g_eh_queue[pon_id].entry[index].eh_queue = eh_queue;
    g_eh_queue[pon_id].entry[index].in_used = 0;
    g_eh_queue[pon_id].num++;
    
    //printf("==> g_eh_queue[%d]: num = %d, entry[%d].eh_queue = 0x%x\r\n", g_eh_queue[pon_id].num, index, entry[index].eh_queue);

    return 0;
}


#if 0
int sw_kt2_eh_queue_create(UINT8 pon_id, int l0_node_num, int l1_node_num, int queue_count, int is_sub)
{
    int unit = 0;
    bcm_gport_t eh_queue;
    bcm_error_t rv;
    bcm_gport_t gport;
    bcm_gport_t l0_sched;
    bcm_gport_t l1_sched;
    bcm_gport_t port_sched;
    int         cos;
    int         queue = 0;
    uint32      queue_type;
    int l1_node;
    bcm_port_t egr_port;

    egr_port = ponif_panel_to_sw(pon_id);
    
    //printf("==> egr_port = %d, l0_node_num = %d, l1_node_num = %d, queue_count = %d\r\n", egr_port, l0_node_num, l1_node_num, queue_count);

    if (BCM_FAILURE(rv = bcm_port_gport_get(unit, egr_port, &gport))) {
        printf("bcm_port_gport_get(PORT=%d) FAILED %s\n", egr_port, bcm_errmsg(rv));
        return rv;
    }

    if (BCM_FAILURE(rv = bcm_cosq_gport_add(unit, gport, l0_node_num, 0, &port_sched))) {
        printf("bcm_cosq_gport_add(port schedule node; GPORT=%08X) FAILED %s\n", gport,
               bcm_errmsg(rv));
        return rv;
    }

    if (BCM_FAILURE(rv = bcm_cosq_gport_add(unit, gport, l1_node_num, BCM_COSQ_GPORT_SCHEDULER, &l0_sched))) 
    {
        printf("bcm_cosq_gport_add(L0 schedule node; GPORT=%08X) FAILED %s\n", gport,
               bcm_errmsg(rv));
        return rv;
    }

    if (BCM_FAILURE(rv = bcm_cosq_gport_attach(unit, l0_sched, port_sched, -1))) {
        printf("bcm_cosq_gport_attach(L0 to port) FAILED %s\n", bcm_errmsg(rv));
        return rv;
    }

    //printf(" l0_sched = 0x%x ==> port_sched = 0x%x\r\n", l0_sched, port_sched);
    
    queue = 0;
    for(l1_node = 0; l1_node < l1_node_num; l1_node++)
    {
        if (BCM_FAILURE(rv = bcm_cosq_gport_add(unit, gport, queue_count, BCM_COSQ_GPORT_SCHEDULER, &l1_sched))) 
        {
            printf("bcm_cosq_gport_add(L1 schedule node; GPORT=%08X) FAILED %s\n", gport,
                   bcm_errmsg(rv));
            return rv;
        }

        if (BCM_FAILURE(rv = bcm_cosq_gport_attach(unit, l1_sched, l0_sched, -1))) {
            printf("bcm_cosq_gport_attach(L1 to L0) FAILED %s\n", bcm_errmsg(rv));
            return rv;
        }
        
        //printf(" l1_sched[%d] = 0x%x ==> l0_sched = 0x%x\r\n", l1_node, l1_sched, l0_sched);
        
        for (cos = 0; cos < queue_count; cos++)
        {
            if(0 == is_sub)
                queue_type = BCM_COSQ_GPORT_UCAST_QUEUE_GROUP;
            else if(2 == is_sub && 0 == l1_node && cos < 4)
                queue_type = BCM_COSQ_GPORT_UCAST_QUEUE_GROUP;
            else
                queue_type = BCM_COSQ_GPORT_SUBSCRIBER;
        
            if (BCM_FAILURE(rv = bcm_cosq_gport_add(unit, gport, 1, queue_type, &eh_queue))) 
            {
                printf("bcm_cosq_gport_add(Queue %d; GPORT=%08X) FAILED %s\n",
                            cos, gport, bcm_errmsg(rv));
                return rv;
            }
            
            if (BCM_FAILURE(rv = bcm_cosq_gport_attach(unit, eh_queue, l1_sched, cos))) 
            {
                printf("bcm_cosq_gport_attach(queue to L1 at cos %d) FAILED %s\n",cos, bcm_errmsg(rv));
                return rv;
            }
            
            //printf("  eh_queue[%d] = 0x%x, queue_type = %d ==> l1_sched[%d] = 0x%x, cos = %d\r\n", queue, eh_queue, queue_type, l1_node, l1_sched, cos);
            
            ts_sw_eh_queue_link(pon_id-1, eh_queue);
            
            queue++;
        }
    }

    return 0;
}


int sw_kt2_eh_queue_create_per_port(UINT8 pon_id)
{
    int l0_node_num = 16;
    int l0_node;
    int rv;
    
    for(l0_node = 1; l0_node < l0_node_num; l0_node++)
    {
        //printf("==> l0_node = %d\r\n", l0_node);
        
        if((l0_node+1) == l0_node_num)
            rv = sw_kt2_eh_queue_create(pon_id, 512, 2, 4, 2);
        else
            rv = sw_kt2_eh_queue_create(pon_id, 512, 4, 4, 1);
        if(rv != 0){
            printf("==> fail, l0_node = %d, rv = %d\r\n", l0_node, rv);
            return rv;
        }
        
    }

    printf("==> g_eh_queue[%d]: num = %d\r\n", pon_id-1, g_eh_queue[pon_id-1].num);
    
    return 0;
}

int sw_kt2_eh_queue_create_all_port()
{
    int l0_node;
    int rv;
    UINT8 pon_id;
    
    for(pon_id = 1; pon_id <= SYS_PON_PORT_MAX; pon_id++)
    {
        printf("==> pon_id = %d\r\n", pon_id);
        
        rv = sw_kt2_eh_queue_create_per_port(pon_id);
        if(rv != 0){
            printf("==> fail, pon_id = %d, rv = %d\r\n", pon_id, rv);
            return rv;
        }
    }

    return 0;
}

#else

int sw_kt2_eh_queue_create(UINT8 pon_id, int queue_count)
{
    int unit = 0;
    const int   l1_node_count = (queue_count + 7) / 8;
    bcm_error_t rv;
    bcm_gport_t gport;
    bcm_gport_t l0_sched;
    bcm_gport_t l1_sched[l1_node_count];
    bcm_gport_t port_sched;
    int         cos;
    int         remaining_nodes;
    int         l1_node;
    int         queue;
    bcm_gport_t eh_queue;
    bcm_port_t egr_port;
    
    egr_port = ponif_panel_to_sw(pon_id);

    //printf("Configure port %d for %d EH queues\n", egr_port, queue_count);

    if (BCM_FAILURE(rv = bcm_port_gport_get(unit, egr_port, &gport))) {
        printf("==>[Error] bcm_port_gport_get(PORT=%d) FAILED %s!\r\n", egr_port, bcm_errmsg(rv));
        return rv;
    }

    if (BCM_FAILURE(rv = bcm_cosq_gport_delete(unit, gport))) {
        printf("==>[Error] bcm_cosq_gport_delete(GPORT=%08X) FAILED %s!\r\n", gport, bcm_errmsg(rv));
        return rv;
    }

    if (BCM_FAILURE(rv = bcm_cosq_gport_add(unit, gport, 1, 0, &port_sched))) {
        printf("==>[Error] bcm_cosq_gport_add(port schedule node; GPORT=%08X) FAILED %s!\r\n", gport, bcm_errmsg(rv));
        return rv;
    }

    if (BCM_FAILURE(rv = bcm_cosq_gport_add(unit, gport, l1_node_count, BCM_COSQ_GPORT_SCHEDULER, &l0_sched))) 
    {
        printf("==>[Error] bcm_cosq_gport_add(L0 schedule node; GPORT=%08X) FAILED %s!\r\n", gport, bcm_errmsg(rv));
        return rv;
    }

    if (BCM_FAILURE(rv = bcm_cosq_gport_attach(unit, l0_sched, port_sched, 0))) {
        printf("==>[Error] bcm_cosq_gport_attach(L0 to port) FAILED %s!\r\n", bcm_errmsg(rv));
        return rv;
    }

    remaining_nodes = queue_count;
    queue = 0;
    for (l1_node = 0; l1_node < l1_node_count; l1_node++) {
        const int   cos_count = (remaining_nodes > 8) ? 8 : remaining_nodes;
        uint32      queue_type;

        remaining_nodes -= cos_count;
        queue_type = ((queue_count - remaining_nodes) <= 8) ? 
                        BCM_COSQ_GPORT_UCAST_QUEUE_GROUP : BCM_COSQ_GPORT_SUBSCRIBER;
        
        if (BCM_FAILURE(rv = bcm_cosq_gport_add(unit, gport, cos_count, BCM_COSQ_GPORT_SCHEDULER, &l1_sched[l1_node]))) 
        {
            printf("==>[Error] bcm_cosq_gport_add(L1 schedule node; GPORT=%08X) FAILED %s!\r\n", gport, bcm_errmsg(rv));
            return rv;
        }

        if (BCM_FAILURE(rv = bcm_cosq_gport_attach(unit, l1_sched[l1_node], l0_sched, l1_node))) 
        {
            printf("==>[Error] bcm_cosq_gport_attach(L1.%d to L0) FAILED %s!\r\n", l1_node, bcm_errmsg(rv));
            return rv;
        }

        for (cos = 0; cos < cos_count; cos++)
        {
            if (BCM_FAILURE(rv = bcm_cosq_gport_add(unit, gport, 1, queue_type, &eh_queue))) 
            {
                printf("==>[Error] bcm_cosq_gport_add(Queue %d; GPORT=%08X) FAILED %s!\r\n", cos, gport, bcm_errmsg(rv));
                return rv;
            }

            if (BCM_FAILURE(rv = bcm_cosq_gport_attach(unit, eh_queue, l1_sched[l1_node],cos))) 
            {
                printf("==>[Error] bcm_cosq_gport_attach(queue to L1 at cos %d) FAILED %s!\r\n", cos, bcm_errmsg(rv));
                return rv;
            }
            //printf("    Queue %2d; type=%d; %08X (attach to L1 Node-%02d, 0x%08X)\n", queue, queue_type, eh_queue, l1_node, l1_sched[l1_node]);

            if(queue_type != BCM_COSQ_GPORT_UCAST_QUEUE_GROUP)
                ts_sw_eh_queue_link(pon_id-1, eh_queue);
            
            queue++;
        }
    }

    //printf("==> g_eh_queue[%d]: num = %d\r\n", pon_id-1, g_eh_queue[pon_id-1].num);
    
    if (BCM_FAILURE(rv = bcm_port_control_set(unit, egr_port, bcmPortControlCustomerQueuing, 1))) 
    {
        printf("==>[Error] bcm_port_control_set fail, egr_port = %d, %s!\r\n", egr_port, bcm_errmsg(rv));
        return rv;
    }
    
    return 0;
}

int sw_kt2_eh_queue_create_all_port()
{
    int rv;
    UINT8 pon_id;
    
    for(pon_id = 1; pon_id <= SYS_PON_PORT_MAX; pon_id++)
    {
        //printf("==> pon_id = %d\r\n", pon_id);

        rv = sw_kt2_eh_queue_create(pon_id, TS_EH_QUEUE_MAX_NUM_PER_PORT);
        if(rv != 0){
            printf("==>%s()%d:[Error] pon_id = %d, rv = %d!\r\n", __func__, __LINE__, pon_id, rv);
            //return rv;
            continue;
        }
    }

    return 0;
}

#endif

int ts_sw_cosq_init(void)
{

    sw_kt2_eh_queue_create_all_port();
    
}













