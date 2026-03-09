/*
 * FileName:         -sw_core_api.c
 * 
 * Description:    This software is licensed for use according to the terms 
 *        set by the Shenzhen Taishan Technologies Co., Ltd  license agreement.
 * 
 * Author:           Mandy,  Date: 2019-06-10
 * 
 */

#include <app_types.h>
#include <err.h>
#include <log.h>

#include <bcm/pkt.h>
#include <soc/enet.h>
#include <pon_config.h>
#include <mqueue.h>
#include <igmp_conf.h>


int sw_core_tx_api(int phy_portId, unsigned char *pkt_data, int len, UINT16 vlanId, UINT8 pri)
{
    int rv = 0;
    bcm_pkt_t pkt;
    enet_hdr_t *ep = NULL;
    int pktSize;

    bcm_pkt_t_init(&pkt);
    pktSize = len;

    pkt.alloc_ptr = (uint8 *)soc_cm_salloc(TS_UNIT, pktSize, "TX"); 
    if (pkt.alloc_ptr == NULL) {        
        print_err("==>[Error]: Could not alloc tx buffer. Memory error.\r\n");    
        return ERR_MEMORY;
    }
    else{
        pkt._pkt_data.data = pkt.alloc_ptr;        
        pkt.pkt_data = &pkt._pkt_data;        
        pkt.blk_count = 1;        
        pkt._pkt_data.len = pktSize;
    }
    memset(pkt.pkt_data[0].data, 0, pkt.pkt_data[0].len);        
    ep = (enet_hdr_t *)(pkt.pkt_data[0].data);
    
    pkt.flags &= ~BCM_TX_CRC_FLD;    
    //pkt.flags |= BCM_TX_CRC_REGEN;
    pkt.flags |= BCM_TX_CRC_APPEND; 
    if(0 == vlanId){    //untag
        pkt.flags |= BCM_PKT_F_NO_VTAG; 
    }
    else{   //tag
        ep->en_tag_ctrl = soc_ntohs(VLAN_CTRL(pri, 0, vlanId));        
        ep->en_tag_len  = soc_ntohs(pktSize);        
        ep->en_tag_tpid = soc_ntohs(0x8100);
    }
    
    BCM_PBMP_PORT_SET(pkt.tx_pbmp, phy_portId);
    BCM_PBMP_PORT_SET(pkt.tx_upbmp, phy_portId);

    memcpy(pkt.pkt_data[0].data, pkt_data, pktSize);
    
    rv = bcm_tx(TS_UNIT, &pkt, NULL);
    if(rv != 0){
        print_warn("==> bcm_tx fail, phy_portId = %d, vlan_id = %d, pktSize = %d, rv = %d!", phy_portId, vlanId, pktSize, rv);
    }
    soc_cm_sfree(TS_UNIT, pkt.alloc_ptr);
    
    return rv; 
}

int ts_sw_core_tx_api(int phy_portId, unsigned char *pkt_data, int len, UINT16 vlanId, UINT8 pri, UINT8 del_tag)
{
    int rv = 0;
    bcm_pkt_t pkt;
    enet_hdr_t *ep = NULL;
    int pktSize;

    bcm_pkt_t_init(&pkt);
    pktSize = len;

    pkt.alloc_ptr = (uint8 *)soc_cm_salloc(TS_UNIT, pktSize, "TX"); 
    if (pkt.alloc_ptr == NULL) {        
        print_err("==>[Error]: Could not alloc tx buffer. Memory error.\r\n");    
        return ERR_MEMORY;
    }
    else{
        pkt._pkt_data.data = pkt.alloc_ptr;        
        pkt.pkt_data = &pkt._pkt_data;        
        pkt.blk_count = 1;        
        pkt._pkt_data.len = pktSize;
    }
    memset(pkt.pkt_data[0].data, 0, pkt.pkt_data[0].len);        
    ep = (enet_hdr_t *)(pkt.pkt_data[0].data);
    
    pkt.flags &= ~BCM_TX_CRC_FLD;    
//    pkt.flags |= BCM_TX_CRC_REGEN; 
    pkt.flags |= BCM_TX_CRC_APPEND;

 
    if(0 == vlanId){    //untag
        pkt.flags |= BCM_PKT_F_NO_VTAG; 
    }
    else{   //tag
        ep->en_tag_ctrl = soc_ntohs(VLAN_CTRL(pri, 0, vlanId));        
        ep->en_tag_len  = soc_ntohs(pktSize);        
        ep->en_tag_tpid = soc_ntohs(0x8100);
    }
    
    BCM_PBMP_PORT_SET(pkt.tx_pbmp, phy_portId);
    
    if(1 == del_tag){    //untag
        BCM_PBMP_PORT_SET(pkt.tx_upbmp, phy_portId);
    }    

    memcpy(pkt.pkt_data[0].data, pkt_data, pktSize);
    
    rv = bcm_tx(TS_UNIT, &pkt, NULL);
    if(rv != 0){
        print_warn("==> bcm_tx fail, phy_portId = %d, vlan_id = %d, pktSize = %d, rv = %d!", phy_portId, vlanId, pktSize, rv);
    }
    soc_cm_sfree(TS_UNIT, pkt.alloc_ptr);
    
    return rv; 
}

//////////////////////////////////////////////////////////
//new

int sw_core_bcm_tx(int phy_portId, unsigned char *pkt_data, int len, UINT16 vlanId, UINT8 pri, UINT16 tpid, UINT32 flags)
{
    int rv = 0;
    bcm_pkt_t pkt;
    enet_hdr_t *ep = NULL;
    int pktSize;

    bcm_pkt_t_init(&pkt);
    pktSize = len;

    pkt.alloc_ptr = (uint8 *)soc_cm_salloc(TS_UNIT, pktSize, "TX"); 
    if (pkt.alloc_ptr == NULL) {        
        print_warn("==>[Error]: Could not alloc tx buffer. Memory error.\r\n");    
        return ERR_MEMORY;
    }
    else{
        pkt._pkt_data.data = pkt.alloc_ptr;        
        pkt.pkt_data = &pkt._pkt_data;        
        pkt.blk_count = 1;        
        pkt._pkt_data.len = pktSize;
    }
    memset(pkt.pkt_data[0].data, 0, pkt.pkt_data[0].len); 

    memcpy(pkt.pkt_data[0].data, pkt_data, pktSize);

    ep = (enet_hdr_t *)(pkt.pkt_data[0].data);
      
    pkt.flags = flags;

    BCM_PBMP_PORT_SET(pkt.tx_pbmp, phy_portId);

    switch(vlanId){
        case 0: //untag
            //pkt.flags |= BCM_PKT_F_NO_VTAG;
            BCM_PBMP_PORT_SET(pkt.tx_upbmp, phy_portId);
            break;
        case 4096: //transparent
            //none
            break;
        default:  //replace vlan
            ep->en_tag_ctrl = htons(VLAN_CTRL(pri, 0, vlanId));
            break;
    }
    if(tpid != 0){  //replace tpid
        ep->en_tag_tpid = htons(tpid);
    }
 
    rv = bcm_tx(TS_UNIT, &pkt, NULL);
    if(rv != 0){
        print_warn("==> bcm_tx fail, phy_portId = %d, vlan_id = %d, pktSize = %d, rv = %d!", phy_portId, vlanId, pktSize, rv);
    }
    soc_cm_sfree(TS_UNIT, pkt.alloc_ptr);
    
    return rv; 
}

int sw_core_bcm_tx_addvlan(int phy_portId, unsigned char *pkt_data, int len, UINT16 vlanId, UINT8 pri, UINT16 tpid, UINT32 flags)
{
    int rv = 0;
    unsigned char data_buf[2048];
    unsigned char *src, *dst;
    int send_data_len = 0;
    UINT16 eth_type = 0;

    if(!pkt_data)
        return ERR_POINTER_NULL;
    if(sizeof(data_buf) < (len+4)){
        print_warn("==>[Error] len = %d!", len);
        return ERR_OUT_OF_RANGE;
    }

    memset(data_buf, 0x0, sizeof(data_buf));

    dst = data_buf;
    src = pkt_data;
    send_data_len = 0;
    
    memcpy(dst, src, 12);
    send_data_len += 12;
    src += 12;
    dst += 12;
    #if 0
    enet_hdr_t *ep = NULL;
    ep = (enet_hdr_t *)data_buf;
    ep->en_tag_ctrl = htons(VLAN_CTRL(pri, 0, vlanId));
    ep->en_tag_tpid = htons(tpid);
    #endif
    send_data_len += 4;
    dst += 4;
    memcpy(dst, src, len - (src - pkt_data));
    send_data_len += len - (src - pkt_data);
    #if 1
    if(send_data_len < 64)
       send_data_len = 64;
    #endif

    rv = sw_core_bcm_tx(phy_portId, data_buf, send_data_len, vlanId, pri, tpid, flags);

    return rv;
}

/*
********************************************************************
*
* vlanId   : 0 ==> untag, 4096 ==> transparent, other ==> replace vlan
* tpid     : 0 ==> none, other ==> replace tpid
* add_vlan : 1 ==> add vlan, 0 ==> none
*
********************************************************************
*/
int sw_core_bcm_tx_api(int phy_portId, unsigned char *pkt_data, int len, UINT16 vlanId, UINT8 pri, UINT8 crc_append, UINT8 add_vlan)
{
    int rv = 0;
    UINT32 flags = 0;
    
    flags &= ~BCM_TX_CRC_FLD;   
    if(1 == crc_append)
        flags |= BCM_TX_CRC_APPEND;
    else
        flags |= BCM_TX_CRC_REGEN; 

    if(1 == add_vlan){
        rv = sw_core_bcm_tx_addvlan(phy_portId, pkt_data, len, vlanId, pri, 0x8100, flags);
    }
    else{
        rv = sw_core_bcm_tx(phy_portId, pkt_data, len, vlanId, pri, 0, flags);
    }

    return rv;
}

int sw_core_bcm_tx_api_pon(int phy_portId, unsigned char *pkt_data, int len, UINT16 vlanId, UINT8 pri, UINT8 crc_append)
{
    int rv = 0;
    UINT32 flags = 0;

    flags &= ~BCM_TX_CRC_FLD;   
    if(1 == crc_append)
        flags |= BCM_TX_CRC_APPEND;
    else
        flags |= BCM_TX_CRC_REGEN;

    rv = sw_core_bcm_tx_addvlan(phy_portId, pkt_data, len, vlanId, pri, PON_US_OTAG_DIRECT_TPID, flags);

    return rv;
}

int sw_core_bcm_tx_api_pon_mc(int phy_portId, unsigned char *pkt_data, int len, UINT8 crc_append)
{
    int rv = 0;
    UINT16 vlanId = IGMP_PON_OTAG_DIRECT_VLAN;
    UINT8 pri = 0;

    rv = sw_core_bcm_tx_api_pon(phy_portId, pkt_data, len, vlanId, pri, crc_append);

    return rv;
}

//////////////////////////////////////////////////////////

void sw_core_pkt_remove_pon_vlan(const char *pkt_data, int pkt_len, const char *buf_data, int buf_len, int *out_len)
{
    char *src, *dst;
    UINT16 pkg_vlan = 0;
    UINT16 pkg_vid = 0;
    UINT8 pkg_pri = 0;
    int send_data_len = 0;
    UINT16 eth_type;

    if(!pkt_data || !buf_data)
        return ;
    if(buf_len < pkt_len || pkt_len < 16 || buf_len < 16)
        return ;
        
    dst = buf_data;
    src = pkt_data;
    send_data_len = 0;
    
    memcpy(dst, src, 12);
    send_data_len += 12;
    src += 12;
    dst += 12;
    eth_type = ((*src)<<8) + (*(src+1));
    if(PON_US_OTAG_DIRECT_TPID == eth_type){
        src += 4;
    }
    #if 0
    eth_type = ((*src)<<8) + (*(src+1));
    if(0x8100 == eth_type || 0x88a8 == eth_type){
        pkg_vlan = ((*(src+2)) << 8) + (*(src+3));
        pkg_vid = pkg_vlan & 0x0fff;
        pkg_pri = (pkg_vlan >> 13) & 0x7;
    }
    #endif
    memcpy(dst, src, pkt_len - (src - pkt_data));
    send_data_len += pkt_len - (src - pkt_data);
    #if 0
    if(send_data_len < 64)
       send_data_len = 64;
    #endif

    *out_len = send_data_len;
    
}

void sw_core_pkt_add_pon_vlan(const char *pkt_data, int pkt_len, const char *buf_data, int buf_len, int *out_len)
{
    char *src, *dst;
    UINT16 pkg_vlan = 0;
    UINT16 pkg_vid = 0;
    UINT8 pkg_pri = 0;
    int send_data_len = 0;
    UINT16 eth_type;

    if(!pkt_data || !buf_data)
        return ;
    if(buf_len < (pkt_len+4) || pkt_len < 16 || buf_len < 16)
        return ;
        
    dst = buf_data;
    src = pkt_data;
    send_data_len = 0;
    
    memcpy(dst, src, 12);
    send_data_len += 12;
    src += 12;
    dst += 12;
    *dst = PON_US_OTAG_DIRECT_TPID >> 8;
    *(dst+1) = PON_US_OTAG_DIRECT_TPID & 0xff;
    *(dst+2) = IGMP_PON_OTAG_DIRECT_VLAN >> 8;
    *(dst+3) = IGMP_PON_OTAG_DIRECT_VLAN & 0xff;
    dst += 4;
    send_data_len += 4;
    memcpy(dst, src, pkt_len - (src - pkt_data));
    send_data_len += pkt_len - (src - pkt_data);
    #if 0
    if(send_data_len < 64)
       send_data_len = 64;
    #endif

    *out_len = send_data_len;

}



