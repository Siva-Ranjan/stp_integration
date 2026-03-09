/*added by Mandy @20201120*/

#include <dhcpd.h>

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




//#include <dhcp/inet.h>
#include <sw_dhcpv4.h>
#include <dhcp/ts_dhcpGlobal.h>
//#include <dhcp/dhcp.h>
#include <semaphore.h>
#include <sw_bound.h>
#include <err.h>
#include <pon_config.h>
#include <pon_onu_cmd.h>

#include <tsapp_macros.h>
#include <err.h>


static sem_t g_dhcpSnoop_client_sem;

sw_dhcp_snoop_cfg_t g_dhcpSnoopingCfg = {0};
sw_dhcpSnoopDb_table_t g_dhcpSnoopDbTable = {0};
sw_dhcpSnoop_client_list_entry *g_dhcpSnoop_client_list = NULL;
static unsigned int g_dhcpSnoop_client_num = 0;



///////////////////////////////////////////////////////////////

sw_dhcp_snoop_port_cfg_t *sw_core_get_dhcpSnoopPortCfg(int portId)
{
    if(portId >= SYS_PORT_MAX)
        return NULL;
        
    return &g_dhcpSnoopingCfg.port[portId];
}


///////////////////////////////////////////////////////////////
//dhcpSnoopDb

sw_dhcpSnoopDb_table_t *ts_sw_core_get_dhcpSnoopDbTable(void)
{
    return &g_dhcpSnoopDbTable;
}

sw_dhcpSnoopDb_entry_t *ts_allocateDhcpSnoopDbEntry(void)
{
    UINT16 index;

    for(index = 0; index < TS_DHCP_SNOOP_DB_MAX_NUM; index++){
        if(TRUE != g_dhcpSnoopDbTable.entry[index].valid){
            return &g_dhcpSnoopDbTable.entry[index];
        }
    }

    print_err("==>[Error] no resource");
    return NULL;
}

void ts_linkDhcpSnoopDbEntry(sw_dhcpSnoopDb_entry_t *dhcpSnoopDbEntry)
{
    dhcpSnoopDbEntry->valid = TRUE;

	g_dhcpSnoopDbTable.num++;
}

void ts_clearDhcpSnoopDbEntry(sw_dhcpSnoopDb_entry_t *dhcpSnoopDbEntry)
{
    memset(dhcpSnoopDbEntry, 0x00, sizeof(sw_dhcpSnoopDb_entry_t));
}

void ts_deleteDhcpSnoopDbEntry(sw_dhcpSnoopDb_entry_t *dhcpSnoopDbEntry)
{
    if(FALSE == dhcpSnoopDbEntry->valid)
        return;
    
    ts_clearDhcpSnoopDbEntry(dhcpSnoopDbEntry);
    if(g_dhcpSnoopDbTable.num > 0)
        g_dhcpSnoopDbTable.num--;
}

void ts_deleteDhcpSnoopDbEntryList(void)
{
    memset(&g_dhcpSnoopDbTable, 0x00, sizeof(sw_dhcpSnoopDb_table_t));
}

sw_dhcpSnoopDb_entry_t *ts_searchDhcpSnoopDbEntry_by_mac(char *mac)
{
    sw_dhcpSnoopDb_entry_t *dhcpSnoopDbEntry;
    UINT16 index, num = 0, total_num;

    if(!mac)
        return NULL;
        
    total_num = g_dhcpSnoopDbTable.num;
    for(index = 0, num = 0; index < TS_DHCP_SNOOP_DB_MAX_NUM; index++){
        if(num >= total_num)
            return NULL;
        dhcpSnoopDbEntry = &g_dhcpSnoopDbTable.entry[index];
        if(TRUE != dhcpSnoopDbEntry->valid)
            continue;

        if(!memcmp(dhcpSnoopDbEntry->mac, mac, 6)){
            return dhcpSnoopDbEntry;
        }
        num++;
    }

    return NULL;
}

///////////////////////////////////////////////////////////////

sw_dhcpSnoop_client_list_entry *ts_allocateClientListEntry(void)
{
    sw_dhcpSnoop_client_list_entry *clientListEntry = NULL;

    clientListEntry = (sw_dhcpSnoop_client_list_entry *)malloc(sizeof(sw_dhcpSnoop_client_list_entry));
    if(clientListEntry != NULL){
        memset(clientListEntry, 0x0, sizeof(sw_dhcpSnoop_client_list_entry));
    }

    return clientListEntry;
}

void ts_freeClientListEntry(sw_dhcpSnoop_client_list_entry *clientListEntry)
{
    if(!clientListEntry)
        return;

    free(clientListEntry);
}

void ts_clearClientListEntry(sw_dhcpSnoop_client_list_entry *clientListEntry)
{
    if(!clientListEntry)
        return;

    memset(clientListEntry, 0x0, sizeof(sw_dhcpSnoop_client_list_entry));
}

void ts_linkClientListEntry(sw_dhcpSnoop_client_list_entry *clientListEntry)
{
    if(!clientListEntry)
        return;

    clientListEntry->next = g_dhcpSnoop_client_list;
    g_dhcpSnoop_client_list = clientListEntry;

    g_dhcpSnoop_client_num++;
}

void ts_unlinkClientListEntry(sw_dhcpSnoop_client_list_entry *clientListEntry)
{
    sw_dhcpSnoop_client_list_entry *previous = NULL, *current = NULL;

    if(!clientListEntry)
        return;

    current = g_dhcpSnoop_client_list;
    previous = current;

    while(NULL != current){
        if(current == clientListEntry){
            if(clientListEntry == g_dhcpSnoop_client_list){
                g_dhcpSnoop_client_list = clientListEntry->next;
            }
            else{
                previous->next = clientListEntry->next;
            }

            clientListEntry->next = NULL;
            if(g_dhcpSnoop_client_num > 0){
                g_dhcpSnoop_client_num--;
            }
            
            return;
        }
        previous = current;
        current = current->next;
    }

}

void ts_deleteClientListEntry(sw_dhcpSnoop_client_list_entry *clientListEntry)
{
    if(!clientListEntry)
        return;

    ts_unlinkClientListEntry(clientListEntry);
    ts_clearClientListEntry(clientListEntry);
    ts_freeClientListEntry(clientListEntry);
}

void ts_deleteClientListEntryList(void)
{
    sw_dhcpSnoop_client_list_entry *clientListEntry = NULL, *nextLineProfileEntry = NULL;

    clientListEntry = g_dhcpSnoop_client_list;
    while(clientListEntry != NULL){
        nextLineProfileEntry = clientListEntry->next;
        ts_deleteClientListEntry(clientListEntry);
        clientListEntry = nextLineProfileEntry;
    }
}

sw_dhcpSnoop_client_list_entry *ts_searchClientListEntry(char *mac)
{
    sw_dhcpSnoop_client_list_entry *clientListEntry = NULL;

    if(!mac)
        return NULL;
        
    clientListEntry = g_dhcpSnoop_client_list;
    while(clientListEntry != NULL){
        if(!memcmp(clientListEntry->entry.mac, mac, 6)){
            return clientListEntry;
        }
        clientListEntry = clientListEntry->next;
    }

    return NULL;
}

///////////////////////////////////////////////////////////////


int sw_dhcp_get_option(struct dhcp_packet *packet, unsigned char option, void *outData)
{
	int is_dhcp = 0, mms;
	u_int8_t *op, *nextop, *sp, *max, *end_pad = NULL;

    if(!outData)
        return -1;
	/* If there's no cookie, it's a bootp packet, so we should just
	   forward it unchanged. */
	if (memcmp(packet->options, DHCP_OPTIONS_COOKIE, 4)){
		print_debug("There's no cookie, it's a bootp packet");
		return -3;
	}

	max = ((u_int8_t *)packet) + DHCP_MTU_MIN;

	/* Commence processing after the cookie. */
	sp = op = &packet->options[4];

	while (op < max) {
		switch(*op) {
			/* Skip padding... */
		      case DHO_PAD:
			/* Remember the first pad byte so we can commandeer
			 * padded space.
			 *
			 * XXX: Is this really a good idea?  Sure, we can
			 * seemingly reduce the packet while we're looking,
			 * but if the packet was signed by the client then
			 * this padding is part of the checksum(RFC3118),
			 * and its nonpresence would break authentication.
			 */
			if (end_pad == NULL)
				end_pad = sp;

			if (sp != op)
				*sp++ = *op++;
			else
				sp = ++op;

			continue;

			/* If we see a message type, it's a DHCP packet. */
		      case DHO_DHCP_MESSAGE_TYPE:
			    is_dhcp = 1;
			    if(DHO_DHCP_MESSAGE_TYPE == option)
			    {
			        unsigned char *message_type = outData;
                    *message_type = *(op + 2);
                    return 0;
			    }
			    goto skip;
              case DHO_DHCP_LEASE_TIME:
			    if(DHO_DHCP_LEASE_TIME == option)
			    {
			        unsigned int *leaseTime = outData;
                    *leaseTime = *(unsigned int *)(op + 2);
                    *leaseTime = ntohl(*leaseTime);
                    return 0;
			    }
                goto skip;
			/*
			 * If there's a maximum message size option, we
			 * should pay attention to it
			 */
		      case DHO_DHCP_MAX_MESSAGE_SIZE:
			mms = ntohs(*(op + 2));
			goto skip;

			/* Quit immediately if we hit an End option. */
		      case DHO_END:
			goto out;

		      case DHO_DHCP_AGENT_OPTIONS:
			/* We shouldn't see a relay agent option in a
			   packet before we've seen the DHCP packet type,
			   but if we do, we have to leave it alone. */
			if (!is_dhcp)
				goto skip;

			end_pad = NULL;

			/* There's already a Relay Agent Information option
			   in this packet.   How embarrassing.   Decide what
			   to do based on the mode the user specified. */
			goto skip;

			/* Skip over the agent option and start copying
			   if we aren't copying already. */
			op += op[1] + 2;	//when forward_and_replace, go here;after here sp != op
			break;

		      skip:
			/* Skip over other options. */
		      default:
			/* Fail if processing this option will exceed the
			 * buffer(op[1] is malformed).
			 */
			nextop = op + op[1] + 2;
			if (nextop > max)
				return (-2);

			end_pad = NULL;

			if (sp != op) {		//when forward_and_replace, we should move behind option to replace it 
				memmove(sp, op, op[1] + 2);
				sp += op[1] + 2;
				op = nextop;
			} else		//when forward_and_append,we just append ours behind thirs,don't change thirs
				op = sp = nextop;

			break;
		}
	}
      out:
      
    return -1;
}

int sw_dhcp_snoop_send_bootRequest_to_server(unsigned char *dhcpv4_data, unsigned int total_len,
                                        sw_dhcpSnoopDb_entry_t *dhcpSnoopDbEntry)
{
    int rv = 0;
    struct server_list *sp;
    struct sockaddr_in to;
    struct interface_info *out;
    struct hardware hto, *htop;
    unsigned char ipbuf[40]={0};
    int result;
    int len_added;
    unsigned int dhcp4_len,dhcp4_len2;
    unsigned short iph_checksum, udph_checksum;
    sw_dhcpSnoopDb_entry_t *p_dhcpSnoopDb;

    struct dhcp_packet *dhcp;
    struct iphdr *iph;
    struct udphdr *udph;
    int portid,phy_port;

    if(!dhcpSnoopDbEntry)
        return -1;
    iph = dhcpv4_data + 14 + 4;//4:vlan field
    udph = (unsigned char*)iph + 20;
    dhcp = (unsigned char*)udph + 8;
    
    if (dhcp->hlen > sizeof dhcp->chaddr) {
        print_warn("Discarding packet with invalid hlen, received on interface.");
        return -2;
    }

    /* Find the interface that corresponds to the giaddr
       in the packet. */
    if (dhcp->giaddr.s_addr) {
        print_debug("giaddr is %s", inet_ntop(AF_INET, (const void *)&dhcp->giaddr.s_addr, ipbuf, sizeof(ipbuf)));
        /**
        for (out = interfaces; out; out = out->next) {
            int i;

            for (i = 0 ; i < out->address_count ; i++ ) {
                if (out->addresses[i].s_addr ==
                    packet->giaddr.s_addr) {
                    i = -1;
                    break;
                }
            }

            if (i == -1)
                break;
        }
        **/
    } else {
        out = NULL;
    }

    unsigned char message_type;
    sw_dhcpSnoop_client_list_entry *clientListEntry;

    if(sw_dhcp_get_option(dhcp, DHO_DHCP_MESSAGE_TYPE, &message_type) != 0)
    {
        print_warn("==>[Error] get_messageType fail");
        return ERR_EXIT;
    }
    print_debug("==> message_type = %d", message_type);

    semaphore_wait(&g_dhcpSnoop_client_sem);
    switch(message_type)
    {
        case DHCPDISCOVER:
        case DHCPREQUEST:
            clientListEntry = ts_searchClientListEntry(dhcp->chaddr);
            if(!clientListEntry)
            {
                clientListEntry = ts_allocateClientListEntry();
                if(!clientListEntry)
                {
                    print_err("==>[Error] clientListEntry = NULL!");
                    semaphore_post(&g_dhcpSnoop_client_sem);
                    return ERR_MEMORY;
                }
                clientListEntry->entry.gem_id = dhcpSnoopDbEntry->gem_id;
                clientListEntry->entry.inner_vlan = dhcpSnoopDbEntry->inner_vlan;
                clientListEntry->entry.vlan_id = dhcpSnoopDbEntry->vlan_id;
                clientListEntry->entry.port_id = dhcpSnoopDbEntry->port_id;
                clientListEntry->entry.timeout = 180;
                memcpy(clientListEntry->entry.mac, dhcp->chaddr, 6);
                
                ts_linkClientListEntry(clientListEntry);
            }
            else
            {
                clientListEntry->entry.gem_id = dhcpSnoopDbEntry->gem_id;
                clientListEntry->entry.inner_vlan = dhcpSnoopDbEntry->inner_vlan;
                clientListEntry->entry.vlan_id = dhcpSnoopDbEntry->vlan_id;
                clientListEntry->entry.port_id = dhcpSnoopDbEntry->port_id;
                clientListEntry->entry.timeout = 180;
            }
            p_dhcpSnoopDb = ts_searchDhcpSnoopDbEntry_by_mac(clientListEntry->entry.mac);
            if(p_dhcpSnoopDb)
            {
                p_dhcpSnoopDb->gem_id = clientListEntry->entry.gem_id;
                p_dhcpSnoopDb->inner_vlan = clientListEntry->entry.inner_vlan;
                p_dhcpSnoopDb->vlan_id = clientListEntry->entry.vlan_id;
                p_dhcpSnoopDb->port_id = clientListEntry->entry.port_id;
                p_dhcpSnoopDb->lg_port_id = if_sw_to_panel(p_dhcpSnoopDb->port_id);
            }
            break;
        case DHCPRELEASE:
            clientListEntry = ts_searchClientListEntry(dhcp->chaddr);
            if(clientListEntry)
            {
                ts_deleteClientListEntry(clientListEntry);
            }
            p_dhcpSnoopDb = ts_searchDhcpSnoopDbEntry_by_mac(dhcp->chaddr);
            if(p_dhcpSnoopDb)
            {
                ts_deleteDhcpSnoopDbEntry(p_dhcpSnoopDb);
            }
            break;
        default:
            print_warn("==>[Warning] message_type = %d", message_type);
            break;
    }
    semaphore_post(&g_dhcpSnoop_client_sem);

    int deletetag;
    sw_dhcp_snoop_port_cfg_t *p_portCfg;

    for(portid = SYS_PON_PORT_MAX+1; portid <= SYS_PORT_MAX; portid++)
    {
        if(sw_core_get_dhcpv4_mode() != TS_DHCP_MODE_SNOOPING)
            return 0;
        p_portCfg = sw_core_get_dhcpSnoopPortCfg(portid - 1);
        if(!p_portCfg)
            continue;
        if(p_portCfg->trust != DHCP_SNOOPING_TRUST_ENABLED)
            continue;
        phy_port = if_panel_to_sw(portid);
        if(phy_port == dhcpSnoopDbEntry->port_id)
            continue;
        if(!ts_port_is_vlan_member(portid, dhcpSnoopDbEntry->vlan_id))
            continue;

        if(ts_port_is_vlan_untag(portid, dhcpSnoopDbEntry->vlan_id))
            deletetag = 1;
        else
            deletetag = 0;

        rv = ts_sw_core_tx_api(phy_port, dhcpv4_data, total_len, dhcpSnoopDbEntry->vlan_id, 0, deletetag);
        if(rv != 0)
        {
            print_warn("==>[Error] tx_api fail , rv = %d, portid = %d, phy_port = %d, vlan_id = %d!", portid, phy_port, dhcpSnoopDbEntry->vlan_id, rv);
        }
        else
        {
            print_debug("==> tx_api success, portid = %d, phy_port = %d, vlan_id = %d", portid, phy_port, dhcpSnoopDbEntry->vlan_id);
        }
    }

    return rv;
}

int sw_dhcp_snoop_send_bootReply_to_client(unsigned char *dhcpv4_data, unsigned int total_len,
                                        sw_dhcpSnoopDb_entry_t *dhcpSnoopDbEntry)
{
    int rv = 0;
    struct server_list *sp;
    struct sockaddr_in to;
    struct interface_info *out;
    struct hardware hto, *htop;
    unsigned char ipbuf[40]={0};
    unsigned char sendbuf[1500]={0};
    int result;
    int len_added;
    unsigned int dhcp4_len,dhcp4_len2;
    unsigned short iph_checksum, udph_checksum;
	ts_dhcpv4_relay_client_entry client={0};
	ts_dhcpv4_relay_client_entry *temp, *prev, *next;
    struct dhcp_packet *dhcp;
    struct iphdr *iph;
    struct udphdr *udph;
    int portid,phy_port;
    sw_dhcpSnoopDb_entry_t *p_dhcpSnoopDb;
    unsigned int lease_time;

    if(!dhcpSnoopDbEntry)
        return -1;

    iph = dhcpv4_data + 14 + 4;//4:vlan field
    udph = (unsigned char*)iph + 20;
    dhcp = (unsigned char*)udph + 8;
    
    memset(&client, 0, sizeof(client));

    unsigned char message_type;
    sw_dhcpSnoop_client_list_entry client_temp = {0}, *clientListEntry;

    if(sw_dhcp_get_option(dhcp, DHO_DHCP_MESSAGE_TYPE, &message_type) != 0)
    {
        print_warn("==>[Error] get_messageType fail");
        return ERR_EXIT;
    }
    print_debug("==> message_type = %d", message_type);

    semaphore_wait(&g_dhcpSnoop_client_sem);
    print_debug("==>chaddr= %02x:%02x:%02x:%02x:%02x:%02x, yiaddr = %s!"
                                            ,dhcp->chaddr[0],dhcp->chaddr[1],dhcp->chaddr[2]
                                            ,dhcp->chaddr[3],dhcp->chaddr[4],dhcp->chaddr[5]
                                            ,inet_ntoa(dhcp->yiaddr));
    
    clientListEntry = ts_searchClientListEntry(dhcp->chaddr);
    if(!clientListEntry)
    {
        print_warn("==>[Warning] not found in ClientList!");
        p_dhcpSnoopDb = ts_searchDhcpSnoopDbEntry_by_mac(dhcp->chaddr);
        if(!p_dhcpSnoopDb)
        {
            print_warn("==>[Warning] not found in DhcpSnoopDb, chaddr= %02x:%02x:%02x:%02x:%02x:%02x!",dhcp->chaddr[0],dhcp->chaddr[1],dhcp->chaddr[2]
                                                    ,dhcp->chaddr[3],dhcp->chaddr[4],dhcp->chaddr[5]);
            semaphore_post(&g_dhcpSnoop_client_sem);
            return ERR_EXIT;
        }
        print_warn("==> found in DhcpSnoopDb!");
        client_temp.entry.gem_id = p_dhcpSnoopDb->gem_id;
        client_temp.entry.inner_vlan = p_dhcpSnoopDb->inner_vlan;
        client_temp.entry.vlan_id = p_dhcpSnoopDb->vlan_id;
        client_temp.entry.port_id = p_dhcpSnoopDb->port_id;
        memcpy(client_temp.entry.mac, p_dhcpSnoopDb->mac, 6);
        client_temp.entry.ip = p_dhcpSnoopDb->ip;
    }
    else
    {
        if(DHCPACK == message_type && 0 != dhcp->yiaddr.s_addr)
        {
            if(sw_dhcp_get_option(dhcp, DHO_DHCP_LEASE_TIME, &lease_time) == 0)
            {
                print_debug("==> lease_time = 0x%x(%d)", lease_time, lease_time);
                clientListEntry->entry.leaseTime = lease_time;
            }
            clientListEntry->entry.ip = dhcp->yiaddr.s_addr;
            clientListEntry->entry.ip = ntohl(clientListEntry->entry.ip);
            
            p_dhcpSnoopDb = ts_searchDhcpSnoopDbEntry_by_mac(clientListEntry->entry.mac);
            if(!p_dhcpSnoopDb)
            {
                p_dhcpSnoopDb = ts_allocateDhcpSnoopDbEntry();
                if(!p_dhcpSnoopDb)
                {
                    print_err("==>[Error] p_dhcpSnoopDb = NULL!");
                    semaphore_post(&g_dhcpSnoop_client_sem);
                    return ERR_MEMORY;
                }
                p_dhcpSnoopDb->gem_id = clientListEntry->entry.gem_id;
                p_dhcpSnoopDb->inner_vlan = clientListEntry->entry.inner_vlan;
                p_dhcpSnoopDb->vlan_id = clientListEntry->entry.vlan_id;
                p_dhcpSnoopDb->port_id = clientListEntry->entry.port_id;
                p_dhcpSnoopDb->lg_port_id = if_sw_to_panel(p_dhcpSnoopDb->port_id);
                memcpy(p_dhcpSnoopDb->mac, clientListEntry->entry.mac, 6);
                p_dhcpSnoopDb->ip = clientListEntry->entry.ip;
                p_dhcpSnoopDb->leaseTime = clientListEntry->entry.leaseTime;
                ts_linkDhcpSnoopDbEntry(p_dhcpSnoopDb);
                print_debug("==> linkDhcpSnoopDbEntry 999, ip = 0x%08x", p_dhcpSnoopDb->ip);
            }
            else
            {
                p_dhcpSnoopDb->gem_id = clientListEntry->entry.gem_id;
                p_dhcpSnoopDb->inner_vlan = clientListEntry->entry.inner_vlan;
                p_dhcpSnoopDb->vlan_id = clientListEntry->entry.vlan_id;
                p_dhcpSnoopDb->port_id = clientListEntry->entry.port_id;
                p_dhcpSnoopDb->lg_port_id = if_sw_to_panel(p_dhcpSnoopDb->port_id);
                memcpy(p_dhcpSnoopDb->mac, clientListEntry->entry.mac, 6);
                p_dhcpSnoopDb->ip = clientListEntry->entry.ip;
                p_dhcpSnoopDb->leaseTime = clientListEntry->entry.leaseTime;
            }
        }
        memcpy(&client_temp, clientListEntry, sizeof(sw_dhcpSnoop_client_list_entry));
    }
    
    print_debug("==> ip = 0x%08x", client_temp.entry.ip);

    semaphore_post(&g_dhcpSnoop_client_sem);

    print_debug("==>client, port_id = %d,vlan_id = %d, gem_id = %d", client_temp.entry.port_id, client_temp.entry.vlan_id,client_temp.entry.gem_id);
    if(is_pon_port(client_temp.entry.port_id))
    {
        UINT16 gemport;
        if((dhcpv4_data[0] & 0x01) == 0)
            gemport = client_temp.entry.gem_id;
        else
            gemport = 0xfff;
        rv = sw_core_bcm_tx_api_pon(client_temp.entry.port_id, dhcpv4_data, total_len, gemport, 0, 1);
        if(rv != 0)
        {
            print_warn("==>[Error][pon] tx_api fail, port_id = %d, vlan_id = %d, gemport = %d!", client_temp.entry.port_id,client_temp.entry.vlan_id,gemport);
        }
        else
        {
            print_debug("==>[pon] tx_api success, port_id = %d, vlan_id = %d, gemport = %d!", client_temp.entry.port_id,client_temp.entry.vlan_id,gemport);
        }
    }
    else
    {
        rv = ts_sw_core_tx_api(client_temp.entry.port_id, sendbuf, total_len, client_temp.entry.vlan_id, 0, 0);
        if(rv != 0)
        {
            print_warn("==>[Error] tx_api fail, port_id = %d, vlan_id = %d!", client_temp.entry.port_id,client_temp.entry.vlan_id);
        }
        else
        {
            print_debug("==> tx_api success, port_id = %d, vlan_id = %d!", client_temp.entry.port_id,client_temp.entry.vlan_id);
        }
    }

    return rv;
}


int sw_dhcp_snoop_packet_process(unsigned char *dhcpv4_data, unsigned int length,
                                        sw_dhcpSnoopDb_entry_t *dhcpSnoopDbEntry)
{
    int rv = 0;
    struct server_list *sp;
    struct sockaddr_in to;
    struct interface_info *out;
    struct hardware hto, *htop;
    unsigned char ipbuf[40]={0};
    int result;
    int len_added;
    unsigned int dhcp4_len,dhcp4_len2;
    unsigned int total_len;
    unsigned short iph_checksum, udph_checksum;

    struct dhcp_packet *dhcp;
    struct iphdr *iph;
    struct udphdr *udph;
    int portid,phy_port;
    sw_dhcp_snoop_port_cfg_t *p_portCfg;

    if(!dhcpSnoopDbEntry)
        return -1;
    total_len = length - 4;//4:check sum;
    if(dhcpSnoopDbEntry->gem_id > 0)
        ts_pkt_del_gem(dhcpv4_data, &total_len);
    iph = dhcpv4_data + 14 + 4;//4:vlan field
    udph = (unsigned char*)iph + 20;
    dhcp = (unsigned char*)udph + 8;

    if (dhcp->hlen > sizeof dhcp->chaddr) {
        print_warn("Discarding packet with invalid hlen, received on interface.");
        return -2;
    }

    /* Find the interface that corresponds to the giaddr
       in the packet. */
    if (dhcp->giaddr.s_addr) {
        print_debug("giaddr is %s", inet_ntop(AF_INET, (const void *)&dhcp->giaddr.s_addr, ipbuf, sizeof(ipbuf)));
        /**
        for (out = interfaces; out; out = out->next) {
            int i;

            for (i = 0 ; i < out->address_count ; i++ ) {
                if (out->addresses[i].s_addr ==
                    packet->giaddr.s_addr) {
                    i = -1;
                    break;
                }
            }

            if (i == -1)
                break;
        }
        **/
    } else {
        out = NULL;
    }
    print_debug("dhcp.op=%hhu", dhcp->op);
    /* If it's a bootreply, forward it to the client. */
    
    switch(dhcp->op)
    {
        case BOOTREQUEST:
            rv = sw_dhcp_snoop_send_bootRequest_to_server(dhcpv4_data, total_len, dhcpSnoopDbEntry);
            break;
        case BOOTREPLY:
            p_portCfg = sw_core_get_dhcpSnoopPortCfg(if_sw_to_panel(dhcpSnoopDbEntry->port_id));
            if(!p_portCfg)
                return -5;
            if(DHCP_SNOOPING_TRUST_ENABLED == p_portCfg->trust)
            {
                print_debug("==> port_id = %d, trust port, Drop!", dhcpSnoopDbEntry->port_id);
                return -6;
            }
            rv = sw_dhcp_snoop_send_bootReply_to_client(dhcpv4_data, total_len, dhcpSnoopDbEntry);
            break;
        default:
            print_warn("==>[Error] dhcp->op = %d!", dhcp->op);
            rv = -3;
            break;
    }

    return rv;
}

////////////////////////////////////////////////////////
//cmd

int sw_cmd_dhcp_snooping_set_port_trust(int resp_mod, int cmd, char *data, int len)
{
    ts_dhcp_msg *msg = data;
    ipc_t rc = IPC_OK;
	sw_dhcp_snoop_port_cfg_t *p_portCfg;
    u32_t portid = 0;

    p_portCfg = msg->msg;
    portid = msg->portid - 1;
    
    if(portid >= SYS_PORT_MAX)
        return ERR_EXIT;

    g_dhcpSnoopingCfg.port[portid].trust = p_portCfg->trust;

    return rc;
}

int sw_cmd_dhcp_snooping_binding_clear(int resp_mod, int cmd, char *data, int len)
{
    ts_dhcp_msg *msg = data;
    ipc_t rc = IPC_OK;

    semaphore_wait(&g_dhcpSnoop_client_sem);
    ts_deleteClientListEntryList();
    ts_deleteDhcpSnoopDbEntryList();
    semaphore_post(&g_dhcpSnoop_client_sem);
    
    return rc;
}

int sw_cmd_dhcp_snooping_set(int resp_mod, int cmd, char *data, int len)
{
    ts_dhcp_msg *msg = NULL;
    ipc_t rc = IPC_OK;
	struct in_addr ipaddr={0};
	
    if(NULL == data){                  
        return IPC_ERROR;
    }
	
    msg = (ts_dhcp_msg *)data;

    switch(msg->sub_action)
    {
        case CMD_DHCP_SNOOPING_TRUST_SET:
            rc = sw_cmd_dhcp_snooping_set_port_trust(resp_mod,cmd,data,len);
            break;
        case CMD_DHCP_SNOOPING_BINDING_CLEAR:
            rc = sw_cmd_dhcp_snooping_binding_clear(resp_mod,cmd,data,len);
            break;
        default:
            print_err("==>[Error] sub_action = %d", msg->sub_action);
            rc = ERR_PARAMETER;
            break;
    }

    return rc;
}

int sw_cmd_dhcp_snooping_get_all(int resp_mod, int cmd, char *data, int len)
{
    int rv = EXIT_OK;
    ipc_t rc = EXIT_OK;
    ts_dhcp_msg *st = NULL;
    sw_dhcp_snoop_cfg_t *p_dhcpSnoopCfg_shm;
    sw_dhcpSnoopDb_table_t *p_dhcpSnoopDb_shm;
    UINT32 key = 0;
    UINT8 temp = 0;
    
    st = (ts_dhcp_msg *)data;
    key = st->rsv;
 
    TS_CORE_SHM_PARAM_DEFINE
    
    switch(key)
    {
        case KEY_SW_DHCP_SNOOP_CFG_GET:
            TS_CORE_SHM_GET(key, sizeof(sw_dhcp_snoop_cfg_t), p_dhcpSnoopCfg_shm)
            memcpy(p_dhcpSnoopCfg_shm, &g_dhcpSnoopingCfg, sizeof(sw_dhcp_snoop_cfg_t));
            TS_CORE_SHM_DETACH
            break;
        case KEY_SW_DHCP_SNOOP_GET_BINDING:
            print_debug("==> g_dhcpSnoop_client_num = %d", g_dhcpSnoop_client_num);
            TS_CORE_SHM_GET(key, sizeof(sw_dhcpSnoopDb_table_t), p_dhcpSnoopDb_shm)
            memcpy(p_dhcpSnoopDb_shm, &g_dhcpSnoopDbTable, sizeof(sw_dhcpSnoopDb_table_t));
            TS_CORE_SHM_DETACH
            break;
    }
    
    rv = ipc_ack(resp_mod, cmd, (unsigned char *)&temp, sizeof(UINT8), &rc);
    if(rv != EXIT_OK)
        print_err("==>[Error] rv = %d!", rv);

    return RT_HAS_SEND_ACK;
}

void *sw_dhcp_snoop_timer(void)
{
    int index, i;
    int num;
	sw_dhcpSnoopDb_entry_t *dhcpSnoopDbEntry;
    sw_dhcpSnoopDb_table_t *p_dhcpSnoopDbTable;
    sw_dhcpSnoop_client_list_entry *clientListEntry, *next_clientListEntry;

    while(1)
    {
        if(sw_core_get_dhcpv4_mode() != TS_DHCP_MODE_SNOOPING)
        {
            sleep(10);
            continue;
        }

        if(g_dhcpSnoop_client_list)
        {
            semaphore_wait(&g_dhcpSnoop_client_sem);
            clientListEntry = g_dhcpSnoop_client_list;
            while(clientListEntry != NULL){
                if(clientListEntry->entry.timeout > 0)
                    clientListEntry->entry.timeout--;
                next_clientListEntry = clientListEntry->next;
                if(0 == clientListEntry->entry.timeout)
                {
                    ts_deleteClientListEntry(clientListEntry);
                }
                clientListEntry = next_clientListEntry;
            }
            semaphore_post(&g_dhcpSnoop_client_sem);
        }

        if(g_dhcpSnoopDbTable.num > 0)
        {
            semaphore_wait(&g_dhcpSnoop_client_sem);
            num = g_dhcpSnoopDbTable.num;
            for(i = 0, index = 0; i < TS_DHCP_SNOOP_DB_MAX_NUM; i++){
                if(index >= num)
                    break;
                dhcpSnoopDbEntry = &g_dhcpSnoopDbTable.entry[i];
                if(TRUE != dhcpSnoopDbEntry->valid) continue;
                index++;
                if(dhcpSnoopDbEntry->leaseTime > 0)
                    dhcpSnoopDbEntry->leaseTime--;
                if(0 == dhcpSnoopDbEntry->leaseTime)
                {
                    ts_deleteDhcpSnoopDbEntry(dhcpSnoopDbEntry);
                }
            }
            semaphore_post(&g_dhcpSnoop_client_sem);
        }

        sleep(1);
    }

    return NULL;
}

int sw_dhcp_snooping_init(void)
{
    int rv = 0;
    pthread_t th1;

	rv = semaphore_init_with_true(&g_dhcpSnoop_client_sem);
	if(rv < 0){
		print_err("==>[Error] g_dhcpSnoop_client_sem fail!");
	}
	rv = pthread_create(&th1, NULL, (void *)sw_dhcp_snoop_timer, NULL);
    if(rv != 0)
    {
        printf("==>[Error] pthread_create(sw_dhcp_snoop_timer) fail, rv = %d!\r\n", rv);
    }

    return rv;
}

