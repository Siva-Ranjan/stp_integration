
#include <log.h>
#include <app_types.h>
#include <ipc_global.h>
#include <switch_cmd.h>

#include <dhcp/inet.h>
#include <sw_dhcpv6.h>




int bsp_dhcp6_enable(int value)
{

	int rv = RT_OK;
	ipc_t rc = 0;
	ts_dhcpv6_msg msg = {0};

	msg.action = CMD_SWITCH_DHCP6_ENABLE;
	msg.rsv = value;
	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_DHCPv6
					, (u8_t *)&msg, sizeof(ts_dhcpv6_msg), &rc);
	
	if(rv) return rv;
	return (int)rc;
}

int bsp_dhcp6_relay_set(ts_dhcpv6_msg * msg)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_DHCPv6
					, (u8_t *)msg, sizeof(ts_dhcpv6_msg), &rc);
	
	if(rv) return rv;
	return (int)rc;
}

int bsp_dhcp6_relay_del(ts_dhcpv6_msg * msg)
{
	int rv = RT_OK;
	ipc_t rc = 0;

	rv = ipc_set_exec(MODULE_SWITCH, CMD_SWITCH_DHCPv6
					, (u8_t *)msg, sizeof(ts_dhcpv6_msg), &rc);
	
	if(rv) return rv;
	return (int)rc;
}

int bsp_dhcp6_relay_show(ts_dhcpv6_msg * msg)
{
	int rv = RT_OK, len;
	ipc_t rc = 0;

	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_DHCPv6, 
			(u8_t *)msg, sizeof(ts_dhcpv6_msg), (u8_t *)msg, &len, &rc);
	
	if(rv) return rv;
	return (int)rc;
}


int bsp_dhcp6_mode_get(int * value)
{

	int rv = RT_OK, len;
	ipc_t rc = 0;
	ts_dhcpv6_msg msg = {0};

	msg.action = CMD_SWITCH_DHCP6_MODE_GET;
	rv = ipc_get_exec(MODULE_SWITCH, CMD_SWITCH_DHCPv6, 
			(u8_t *)&msg, sizeof(ts_dhcpv6_msg), (u8_t *)&msg, &len, &rc);
	
	if(rv) return rv;

	*value = msg.rsv;
	
	return (int)rc;
}


