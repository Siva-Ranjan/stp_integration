/* dhcrelay.c

   DHCP/BOOTP Relay Agent. */

/*
 * Copyright(c) 2004-2018 by Internet Systems Consortium, Inc.("ISC")
 * Copyright(c) 1997-2003 by Internet Software Consortium
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND ISC DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS.  IN NO EVENT SHALL ISC BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT
 * OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *   Internet Systems Consortium, Inc.
 *   950 Charter Street
 *   Redwood City, CA 94063
 *   <info@isc.org>
 *   https://www.isc.org/
 *
 */

#include <dhcpd.h>
#include <syslog.h>
#include <signal.h>
#include <sys/time.h>
#include <isc/file.h>
#include <log.h>
#include <sw_dhcpv6.h>
#include <netinet/ip6.h>
#include <semaphore.h>
#include <sw_dhcpv4.h>
#include <linux/ip.h>
#include <netinet/udp.h>
#include <app_types.h>
#include <sw_bound.h>
#include <sw_service_port.h>

extern int g_relay6_sock;
extern ts_dhcpv6_relay_client_entry * g_relay6_client_list;
extern const char *g_inband_ifname;
extern char * g_default_dhcpv6_server_relay_address;
extern sem_t g_relay6_client_sem;
extern ts_dhcpv6_relay_server_entry g_relay6_server_entry;
extern ts_dhcpv6_relay_upstream * g_relay6_upstream_list;
extern int g_relay4_sock;
extern sem_t g_relay4_client_sem;
extern ts_dhcpv4_relay_client_entry * g_relay4_client_list;
extern ts_dhcpv4_relay_upstream * g_relay4_upstream_list;

extern ts_dhcpv4_relay_server_entry g_relay4_server_entry;
extern sw_service_port_tbl_t g_Vport[V_PORT_MAX];

static unsigned short g_ipv4_header_identification=0;

TIME default_lease_time = 43200; /* 12 hours... */
TIME max_lease_time = 86400; /* 24 hours... */
struct tree_cache *global_options[256];

struct option *requested_opts[2];

/* Needed to prevent linking against conflex.c. */
int lexline;
int lexchar;
char *token_line;
char *tlname;

const char *path_dhcrelay_pid = _PATH_DHCRELAY_PID;
isc_boolean_t no_dhcrelay_pid = ISC_FALSE;
/* False (default) => we write and use a pid file */
isc_boolean_t no_pid_file = ISC_FALSE;

int bogus_agent_drops = 0;	/* Packets dropped because agent option
				   field was specified and we're not relaying
				   packets that already have an agent option
				   specified. */
int bogus_giaddr_drops = 0;	/* Packets sent to us to relay back to a
				   client, but with a bogus giaddr. */
int client_packets_relayed = 0;	/* Packets relayed from client to server. */
int server_packet_errors = 0;	/* Errors sending packets to servers. */
int server_packets_relayed = 0;	/* Packets relayed from server to client. */
int client_packet_errors = 0;	/* Errors sending packets to clients. */

int add_agent_options = 0;	/* If nonzero, add relay agent options. */
int add_rfc3527_suboption = 0;	/* If nonzero, add RFC3527 link selection sub-option. */

int agent_option_errors = 0;    /* Number of packets forwarded without
				   agent options because there was no room. */
int drop_agent_mismatches = 1;	/* If nonzero, drop server replies that
				   don't have matching circuit-id's. */
int corrupt_agent_options = 0;	/* Number of packets dropped because
				   relay agent information option was bad. */
int missing_agent_option = 0;	/* Number of packets dropped because no
				   RAI option matching our ID was found. */
int bad_circuit_id = 0;		/* Circuit ID option in matching RAI option
				   did not match any known circuit ID. */
int missing_circuit_id = 0;	/* Circuit ID option in matching RAI option
				   was missing. */
int max_hop_count = 10;		/* Maximum hop count */

int no_daemon = 0;
int dfd[2] = { -1, -1 };

#ifdef DHCPv6
	/* Force use of DHCPv6 interface-id option. */
isc_boolean_t use_if_id = ISC_FALSE;
#endif

	/* Maximum size of a packet with agent options added. */
int dhcp_max_agent_option_packet_length = DHCP_MTU_MIN;

	/* What to do about packets we're asked to relay that
	   already have a relay option: */
enum { forward_and_append,	/* Forward and append our own relay option. */
       forward_and_replace,	/* Forward, but replace theirs with ours. */
       forward_untouched,	/* Forward without changes. */
       discard } agent_relay_mode = forward_and_replace;

u_int16_t local_port;
u_int16_t remote_port;

/* Relay agent server list. */
struct server_list {
	struct server_list *next;
	struct sockaddr_in to;
} *servers;

struct interface_info *uplink = NULL;

#ifdef DHCPv6
struct stream_list {
	struct stream_list *next;
	struct interface_info *ifp;
	struct sockaddr_in6 link;
	int id;
} *downstreams, *upstreams;

static struct stream_list *parse_downstream(char *);
static struct stream_list *parse_upstream(char *);
static void setup_streams(void);
static void   *control_buf = NULL;
static size_t  control_buf_len = 0;

/*
 * A pointer to a subscriber id to add to the message we forward.
 * This is primarily for testing purposes as we only have one id
 * for the entire relay and don't determine one per client which
 * would be more useful.
 */
char *dhcrelay_sub_id = NULL;
#endif

static void do_relay4(struct interface_info *, struct dhcp_packet *,
	              unsigned int, unsigned int, struct iaddr,
		      struct hardware *);
static int add_relay_agent_options(struct dhcp_packet *packet, unsigned length, ts_dhcpv4_relay_client_entry * client_entry);
static int find_interface_by_agent_option(struct dhcp_packet *packet,
			       u_int8_t *buf, int len, ts_dhcpv4_relay_client_entry * client_entry);
static int strip_relay_agent_options(		  struct dhcp_packet *packet, unsigned length, ts_dhcpv4_relay_client_entry * client_entry);

static void request_v4_interface(const char* name, int flags);

static const char copyright[] =
"Copyright 2004-2018 Internet Systems Consortium.";
static const char arr[] = "All rights reserved.";
static const char message[] =
"Internet Systems Consortium DHCP Relay Agent";
static const char url[] =
"For info, please visit https://www.isc.org/software/dhcp/";

char *progname;

#ifdef DHCPv6
#ifdef RELAY_PORT
#define DHCRELAY_USAGE \
"Usage: %s [-4] [-d] [-q] [-a] [-D]\n" \
"                     [-A <length>] [-c <hops>]\n" \
"                     [-p <port> | -rp <relay-port>]\n" \
"                     [-pf <pid-file>] [--no-pid]\n"\
"                     [-m append|replace|forward|discard]\n" \
"                     [-i interface0 [ ... -i interfaceN]\n" \
"                     [-iu interface0 [ ... -iu interfaceN]\n" \
"                     [-id interface0 [ ... -id interfaceN]\n" \
"                     [-U interface]\n" \
"                     server0 [ ... serverN]\n\n" \
"       %s -6   [-d] [-q] [-I] [-c <hops>]\n" \
"                     [-p <port> | -rp <relay-port>]\n" \
"                     [-pf <pid-file>] [--no-pid]\n" \
"                     [-s <subscriber-id>]\n" \
"                     -l lower0 [ ... -l lowerN]\n" \
"                     -u upper0 [ ... -u upperN]\n" \
"           lower (client link): [address%%]interface[#index]\n" \
"           upper (server link): [address%%]interface\n\n" \
"       %s {--version|--help|-h}"
#else
#define DHCRELAY_USAGE \
"Usage: %s [-4] [-d] [-q] [-a] [-D]\n" \
"                     [-A <length>] [-c <hops>] [-p <port>]\n" \
"                     [-pf <pid-file>] [--no-pid]\n"\
"                     [-m append|replace|forward|discard]\n" \
"                     [-i interface0 [ ... -i interfaceN]\n" \
"                     [-iu interface0 [ ... -iu interfaceN]\n" \
"                     [-id interface0 [ ... -id interfaceN]\n" \
"                     [-U interface]\n" \
"                     server0 [ ... serverN]\n\n" \
"       %s -6   [-d] [-q] [-I] [-c <hops>] [-p <port>]\n" \
"                     [-pf <pid-file>] [--no-pid]\n" \
"                     [-s <subscriber-id>]\n" \
"                     -l lower0 [ ... -l lowerN]\n" \
"                     -u upper0 [ ... -u upperN]\n" \
"           lower (client link): [address%%]interface[#index]\n" \
"           upper (server link): [address%%]interface\n\n" \
"       %s {--version|--help|-h}"
#endif
#else /* !DHCPv6 */
#ifdef RELAY_PORT
#define DHCRELAY_USAGE \
"Usage: %s [-d] [-q] [-a] [-D] [-A <length>] [-c <hops>]\n" \
"                [-p <port> | -rp <relay-port>]\n" \
"                [-pf <pid-file>] [--no-pid]\n" \
"                [-m append|replace|forward|discard]\n" \
"                [-i interface0 [ ... -i interfaceN]\n" \
"                [-iu interface0 [ ... -iu interfaceN]\n" \
"                [-id interface0 [ ... -id interfaceN]\n" \
"                [-U interface]\n" \
"                server0 [ ... serverN]\n\n" \
"       %s {--version|--help|-h}"
#else
#define DHCRELAY_USAGE \
"Usage: %s [-d] [-q] [-a] [-D] [-A <length>] [-c <hops>] [-p <port>]\n" \
"                [-pf <pid-file>] [--no-pid]\n" \
"                [-m append|replace|forward|discard]\n" \
"                [-i interface0 [ ... -i interfaceN]\n" \
"                [-iu interface0 [ ... -iu interfaceN]\n" \
"                [-id interface0 [ ... -id interfaceN]\n" \
"                [-U interface]\n" \
"                server0 [ ... serverN]\n\n" \
"       %s {--version|--help|-h}"
#endif
#endif

/*!
 *
 * \brief Print the generic usage message
 *
 * If the user has provided an incorrect command line print out
 * the description of the command line.  The arguments provide
 * a way for the caller to request more specific information about
 * the error be printed as well.  Mostly this will be that some
 * comamnd doesn't include its argument.
 *
 * \param sfmt - The basic string and format for the specific error
 * \param sarg - Generally the offending argument from the comamnd line.
 *
 * \return Nothing
 */
static const char use_noarg[] = "No argument for command: %s";
#ifdef RELAY_PORT
static const char use_port_defined[] = "Port already set, %s inappropriate";
#if !defined (USE_BPF_RECEIVE) && !defined (USE_LPF_RECEIVE)
static const char bpf_sock_support[] = "Only LPF and BPF are supported: %s";
#endif
#endif
#ifdef DHCPv6
static const char use_badproto[] = "Protocol already set, %s inappropriate";
static const char use_v4command[] = "Command not used for DHCPv6: %s";
static const char use_v6command[] = "Command not used for DHCPv4: %s";
#endif

static void
usage(const char *sfmt, const char *sarg) {
	log_info("%s %s", message, PACKAGE_VERSION);
	log_info(copyright);
	log_info(arr);
	log_info(url);

	/* If desired print out the specific error message */
#ifdef PRINT_SPECIFIC_CL_ERRORS
	if (sfmt != NULL)
		log_error(sfmt, sarg);
#endif

	log_fatal(DHCRELAY_USAGE,
#ifdef DHCPv6
		  isc_file_basename(progname),
#endif
		  isc_file_basename(progname),
		  isc_file_basename(progname));
}
#if 1
int dhcpv6_relay_init(void) {
	isc_result_t status;
	struct servent *ent;
	struct server_list *sp = NULL;
	char *service_local = NULL, *service_remote = NULL;
	u_int16_t port_local = 0, port_remote = 0;
	int quiet = 0;
	int fd;
	int i;
#ifdef RELAY_PORT
	int port_defined = 0;
#endif
#ifdef DHCPv6
	struct stream_list *sl = NULL;
	int local_family_set = 0;
#endif


	/* Set up the OMAPI. */
	status = omapi_init();
	if (status != ISC_R_SUCCESS){
		print_err("Can't initialize OMAPI: %s",
			   isc_result_totext(status));
		return -1;
	}



	/* Set default port */
	local_family = AF_INET6;
	if (local_family == AF_INET) {
 		service_local = "bootps";
 		service_remote = "bootpc";
		port_local = htons(67);
 		port_remote = htons(68);
	}
#ifdef DHCPv6
	else {
		service_local = "dhcpv6-server";
		service_remote = "dhcpv6-client";
		port_local = htons(547);
		port_remote = htons(546);
	}
#endif

	if (!local_port) {
		ent = getservbyname(service_local, "udp");
		if (ent)
			local_port = ent->s_port;
		else
			local_port = port_local;

		ent = getservbyname(service_remote, "udp");
		if (ent)
			remote_port = ent->s_port;
		else
			remote_port = port_remote;

		//endservent();
	}

	if (local_family == AF_INET) {
		/* We need at least one server */
		if (servers == NULL) {
			log_fatal("No servers specified.");
		}


		/* Set up the server sockaddrs. */
		for (sp = servers; sp; sp = sp->next) {
			sp->to.sin_port = local_port;
			sp->to.sin_family = AF_INET;
#ifdef HAVE_SA_LEN
			sp->to.sin_len = sizeof sp->to;
#endif
		}
	}
#ifdef DHCPv6
	else {
		unsigned code;
#if 0
		/* We need at least one upstream and one downstream interface */
		if (upstreams == NULL || downstreams == NULL) {
			log_info("Must specify at least one lower "
				 "and one upper interface.\n");
			usage(NULL, NULL);
		}
#endif
		/* Set up the initial dhcp option universe. */
		initialize_common_option_spaces();

		/* Check requested options. */
		code = D6O_RELAY_MSG;
		if (!option_code_hash_lookup(&requested_opts[0],
					     dhcpv6_universe.code_hash,
					     &code, 0, MDL)){
 			print_err("Unable to find the RELAY_MSG option definition.");
			return -2;
		}
		code = D6O_INTERFACE_ID;
		if (!option_code_hash_lookup(&requested_opts[1],
					     dhcpv6_universe.code_hash,
					     &code, 0, MDL)){
			print_err("Unable to find the INTERFACE_ID option definition.");
			return -2;
		}
	}
#endif

	/* Get the current time... */
	gettimeofday(&cur_tv, NULL);

	/* Discover all the network interfaces. */
	//discover_interfaces(DISCOVER_RELAY);

#ifdef DHCPv6
	//if (local_family == AF_INET6)
		//setup_streams();
#endif


	return (0);
}
#endif
static void
do_relay4(struct interface_info *ip, struct dhcp_packet *packet,
	  unsigned int length, unsigned int from_port, struct iaddr from,
	  struct hardware *hfrom) {
	struct server_list *sp;
	struct sockaddr_in to;
	struct interface_info *out;
	struct hardware hto, *htop;

	if (packet->hlen > sizeof packet->chaddr) {
		log_info("Discarding packet with invalid hlen, received on "
			 "%s interface.", ip->name);
		return;
	}
	if (ip->address_count < 1 || ip->addresses == NULL) {
		log_info("Discarding packet received on %s interface that "
			 "has no IPv4 address assigned.", ip->name);
		return;
	}

	/* Find the interface that corresponds to the giaddr
	   in the packet. */
	if (packet->giaddr.s_addr) {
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
	} else {
		out = NULL;
	}

	/* If it's a bootreply, forward it to the client. */
	if (packet->op == BOOTREPLY) {
		if (!(ip->flags & INTERFACE_UPSTREAM)) {
			log_debug("Dropping reply received on %s", ip->name);
			return;
		}

		if (!(packet->flags & htons(BOOTP_BROADCAST)) &&
			can_unicast_without_arp(out)) {
			to.sin_addr = packet->yiaddr;
			to.sin_port = remote_port;

			/* and hardware address is not broadcast */
			htop = &hto;
		} else {
			to.sin_addr.s_addr = htonl(INADDR_BROADCAST);
			to.sin_port = remote_port;

			/* hardware address is broadcast */
			htop = NULL;
		}
		to.sin_family = AF_INET;
#ifdef HAVE_SA_LEN
		to.sin_len = sizeof to;
#endif

		memcpy(&hto.hbuf[1], packet->chaddr, packet->hlen);
		hto.hbuf[0] = packet->htype;
		hto.hlen = packet->hlen + 1;

		/* Wipe out the agent relay options and, if possible, figure
		   out which interface to use based on the contents of the
		   option that we put on the request to which the server is
		   replying. */
		   /**
		if (!(length =
		      strip_relay_agent_options(ip, &out, packet, length)))
			return;
		**/
		if (!out) {
			log_error("Packet to bogus giaddr %s.\n",
			      inet_ntoa(packet->giaddr));
			++bogus_giaddr_drops;
			return;
		}

		if (send_packet(out, NULL, packet, length, out->addresses[0],
				&to, htop) < 0) {
			++server_packet_errors;
		} else {
			log_debug("Forwarded BOOTREPLY for %s to %s",
			       print_hw_addr(packet->htype, packet->hlen,
					      packet->chaddr),
			       inet_ntoa(to.sin_addr));

			++server_packets_relayed;
		}
		return;
	}

	/* If giaddr matches one of our addresses, ignore the packet -
	   we just sent it. */
	if (out)
		return;

	if (!(ip->flags & INTERFACE_DOWNSTREAM)) {
		log_debug("Dropping request received on %s", ip->name);
		return;
	}

	/* Add relay agent options if indicated.   If something goes wrong,
	 * drop the packet.  Note this may set packet->giaddr if RFC3527
	 * is enabled. */
	 /**
	if (!(length = add_relay_agent_options(ip, packet, length,
					       ip->addresses[0])))
		return;
	**/
	/* If giaddr is not already set, Set it so the server can
	   figure out what net it's from and so that we can later
	   forward the response to the correct net.    If it's already
	   set, the response will be sent directly to the relay agent
	   that set giaddr, so we won't see it. */
	if (!packet->giaddr.s_addr)
		packet->giaddr = ip->addresses[0];
	if (packet->hops < max_hop_count)
		packet->hops = packet->hops + 1;
	else
		return;

	/* Otherwise, it's a BOOTREQUEST, so forward it to all the
	   servers. */
	for (sp = servers; sp; sp = sp->next) {
		if (send_packet((fallback_interface
				 ? fallback_interface : interfaces),
				 NULL, packet, length, ip->addresses[0],
				 &sp->to, NULL) < 0) {
			++client_packet_errors;
		} else {
			log_debug("Forwarded BOOTREQUEST for %s to %s",
			       print_hw_addr(packet->htype, packet->hlen,
					      packet->chaddr),
			       inet_ntoa(sp->to.sin_addr));
			++client_packets_relayed;
		}
	}
				 
}

/* Strip any Relay Agent Information options from the DHCP packet
   option buffer.   If there is a circuit ID suboption, look up the
   outgoing interface based upon it. */

static int
strip_relay_agent_options(		  struct dhcp_packet *packet, unsigned length, ts_dhcpv4_relay_client_entry * client_entry) 
{
	int is_dhcp = 0;
	u_int8_t *op, *nextop, *sp, *max;
	int good_agent_option = 0;
	int status;
	int has_option82 = 0;

	/* If we're not adding agent options to packets, we're not taking
	   them out either. */
	if (!g_relay4_server_entry.option82_state)
		return (length);

	/* If there's no cookie, it's a bootp packet, so we should just
	   forward it unchanged. */
	if (memcmp(packet->options, DHCP_OPTIONS_COOKIE, 4))
		return (length);

	max = ((u_int8_t *)packet) + length;
	sp = op = &packet->options[4];

	while (op < max) {
		switch(*op) {
			/* Skip padding... */
		      case DHO_PAD:
			if (sp != op)
				*sp = *op;
			++op;
			++sp;
			continue;

			/* If we see a message type, it's a DHCP packet. */
		      case DHO_DHCP_MESSAGE_TYPE:
			is_dhcp = 1;
			goto skip;
			break;

			/* Quit immediately if we hit an End option. */
		      case DHO_END:
			if (sp != op)
				*sp++ = *op++;
			goto out;

		      case DHO_DHCP_AGENT_OPTIONS:
			/* We shouldn't see a relay agent option in a
			   packet before we've seen the DHCP packet type,
			   but if we do, we have to leave it alone. */
			if (!is_dhcp)
				goto skip;

			has_option82 = 1;
			/* Do not process an agent option if it exceeds the
			 * buffer.  Fail this packet.
			 */
			nextop = op + op[1] + 2;
			if (nextop > max)
				return (0);
			//print_debug("client_entry=%p", client_entry);
			status = find_interface_by_agent_option(packet,op + 2, op[1], client_entry);
			if (status == -1 && drop_agent_mismatches)
				return (0);
            //print_debug("status=%d", status);
			if (status)
				good_agent_option = 1;
			op = nextop;
			break;

		      skip:
			/* Skip over other options. */
		      default:
			/* Fail if processing this option will exceed the
			 * buffer(op[1] is malformed).
			 */
			nextop = op + op[1] + 2;
			if (nextop > max)
				return (0);

			if (sp != op) {		//we have found option82,and want to strip it
				memmove(sp, op, op[1] + 2);
				sp += op[1] + 2;
				op = nextop;
			} else		//we haven't found option82 yet
				op = sp = nextop;

			break;
		}
	}
      out:

	/* If it's not a DHCP packet, we're not supposed to touch it. */
	if (!is_dhcp)
		return (length);

	/* If none of the agent options we found matched, or if we didn't
	   find any agent options, count this packet as not having any
	   matching agent options, and if we're relying on agent options
	   to determine the outgoing interface, drop the packet. */

	if (!good_agent_option && has_option82) {	//have option82 and option82 is not good
		++missing_agent_option;
		if (drop_agent_mismatches)
			return (0);
	}

	/* Adjust the length... */
	if (sp != op) {		//the packet contains option82
		length = sp -((u_int8_t *)packet);

		/* Make sure the packet isn't short(this is unlikely,
		   but WTH) */
		if (length < BOOTP_MIN_LEN) {
			memset(sp, DHO_PAD, BOOTP_MIN_LEN - length);
			length = BOOTP_MIN_LEN;
		}
	}
	return (length);
}


/* Find an interface that matches the circuit ID specified in the
   Relay Agent Information option.   If one is found, store it through
   the pointer given; otherwise, leave the existing pointer alone.

   We actually deviate somewhat from the current specification here:
   if the option buffer is corrupt, we suggest that the caller not
   respond to this packet.  If the circuit ID doesn't match any known
   interface, we suggest that the caller to drop the packet.  Only if
   we find a circuit ID that matches an existing interface do we tell
   the caller to go ahead and process the packet. */

static int
find_interface_by_agent_option(struct dhcp_packet *packet,
			       u_int8_t *buf, int len, ts_dhcpv4_relay_client_entry * client_entry) {
	int i = 0;
	u_int8_t *circuit_id = 0;
	u_int8_t default_circuit[10] = {0};
	u_int8_t default_circuit_len;
	u_int16_t shValue;
	unsigned circuit_id_len = 0;
	struct interface_info *ip;

	//print_debug("client_entry=%p", client_entry);
	while (i < len) {
		/* If the next agent option overflows the end of the
		   packet, the agent option buffer is corrupt. */
		if (i + 1 == len ||
		    i + buf[i + 1] + 2 > len) {
			++corrupt_agent_options;
			return (-1);
		}
		switch(buf[i]) {
			/* Remember where the circuit ID is... */
		      case RAI_CIRCUIT_ID:
			circuit_id = &buf[i + 2];
			circuit_id_len = buf[i + 1];
			i += circuit_id_len + 2;
			continue;

		      default:
			i += buf[i + 1] + 2;	//next sub option
			break;
		}
	}

	/* If there's no circuit ID, it's not really ours, tell the caller
	   it's no good. */
	if (!circuit_id) {
		++missing_circuit_id;
		return (-1);
	}

	/* Scan the interface list looking for an interface whose
	   name matches the one specified in circuit_id. */
/**
	for (ip = interfaces; ip; ip = ip->next) {
		if (ip->circuit_id &&
		    ip->circuit_id_len == circuit_id_len &&
		    !memcmp(ip->circuit_id, circuit_id, circuit_id_len))
			break;
	}
**/
	if(g_relay4_server_entry.option82_state && 
		(g_relay4_server_entry.option82_mode==ACT_FORWARD_APPEND ||g_relay4_server_entry.option82_mode==ACT_FORWARD_REPLACE)){
		if(!g_relay4_server_entry.circuit_default){
			if(g_relay4_server_entry.circuit_id_len == circuit_id_len &&
			    !memcmp(g_relay4_server_entry.circuit_id, circuit_id, circuit_id_len)){
					//hit
					return 1;
				}			
		}else{
			default_circuit_len = 5;/*moidfied by vincent*/
			default_circuit[0] = 0;	//dev_id
			default_circuit[1] = if_sw_to_panel(client_entry->port_id);	//port_id
			default_circuit[2] = ts_get_onu_id(client_entry->port_id,client_entry->gem_id);//onu id
			shValue = htons(client_entry->vlan_id);		
			memcpy(default_circuit+3, &shValue, sizeof(shValue));
			if(default_circuit_len == circuit_id_len &&
			    !memcmp(default_circuit, circuit_id, circuit_id_len)){
				//hit
				return 1;
			}
		}
	}else if(g_relay4_server_entry.option82_state && (g_relay4_server_entry.option82_mode==ACT_FORWARD_UNCHANGE)){
		return 1;
	}
	/* If we got a match, use it. */
	/**
	if (ip) {
		*out = ip;
		return (1);
	}
	**/

	/* If we didn't get a match, the circuit ID was bogus. */
	++bad_circuit_id;
	return (-1);
}

/*
 * Examine a packet to see if it's a candidate to have a Relay
 * Agent Information option tacked onto its tail.   If it is, tack
 * the option on.
 */
static int
add_relay_agent_options(struct dhcp_packet *packet, unsigned length, ts_dhcpv4_relay_client_entry * client_entry) {
	int is_dhcp = 0, mms;
	unsigned optlen=0;
	unsigned short shValue;
	u_int8_t *op, *nextop, *sp, *max, *end_pad = NULL;
	int adding_link_select;
	int has_option82=0;
	int i = 0;
    FILE* fp = NULL;
    char* pmatch = NULL;
    char cmd[512] = {0};
    char mac[6] = {0};
    sw_bound_msg data = {0};

	print_debug("option82_state=%d,option82_mode=%d", g_relay4_server_entry.option82_state, g_relay4_server_entry.option82_mode);
	/* If we're not adding agent options to packets, we can skip
	   this. */
	if (!g_relay4_server_entry.option82_state)
		return (length);

	/* If there's no cookie, it's a bootp packet, so we should just
	   forward it unchanged. */
	if (memcmp(packet->options, DHCP_OPTIONS_COOKIE, 4)){
		print_debug("There's no cookie, it's a bootp packet");
		return (length);
	}

	max = ((u_int8_t *)packet) + dhcp_max_agent_option_packet_length;

	/* Add link selection suboption if enabled and we're the first relay */
	adding_link_select = (add_rfc3527_suboption
			      && (packet->giaddr.s_addr == 0));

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
			goto skip;

			/*
			 * If there's a maximum message size option, we
			 * should pay attention to it
			 */
		      case DHO_DHCP_MAX_MESSAGE_SIZE:
			mms = ntohs(*(op + 2));
			if (mms < dhcp_max_agent_option_packet_length &&
			    mms >= DHCP_MTU_MIN)
				max = ((u_int8_t *)packet) + mms;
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
			has_option82 = 1;
			/* There's already a Relay Agent Information option
			   in this packet.   How embarrassing.   Decide what
			   to do based on the mode the user specified. */

			switch(g_relay4_server_entry.option82_mode) {
			      case ACT_FORWARD_APPEND:
				goto skip;
			      case ACT_FORWARD_UNCHANGE:
				return (length);
			      case ACT_DROP:
				return (0);
			      case ACT_FORWARD_REPLACE:
			      default:
				break;
			}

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
				return (0);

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

	/* If it's not a DHCP packet, we're not supposed to touch it. */
	if (!is_dhcp)
		return (length);

	/* If the packet was padded out, we can store the agent option
	   at the beginning of the padding. */

	if (end_pad != NULL)
		sp = end_pad;

#if 0
	/* Remember where the end of the packet was after parsing
	   it. */
	op = sp;
#endif

    /* if the packet not contains option82 */
    if(has_option82==0 && (g_relay4_server_entry.option82_mode == ACT_FORWARD_UNCHANGE || g_relay4_server_entry.option82_mode == ACT_DROP)){
        return length;
    }
    switch(g_relay4_server_entry.circuit_key)
    {
        case 1:break;
        case 2:     //sysip
            sw_outbound_ipaddr_show(&data);
            memcpy(g_relay4_server_entry.circuit_id, data.ip_addr, sizeof(data.ip_addr));
            g_relay4_server_entry.circuit_id_len = sizeof(data.ip_addr);
            break;
        case 3:     //sysname
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd, sizeof(cmd), "hostname");
            fp = popen(cmd, "r");
            if (fp == NULL){
                print_debug(" Error: Can't execute \"%s\"!\n", cmd);
                break;
            }
            while(fgets(cmd, sizeof(cmd), fp) != NULL){
                break;
            }
            pclose(fp);
            if(strlen(cmd) >= sizeof(g_relay4_server_entry.circuit_id)){
                strncpy(g_relay4_server_entry.circuit_id, cmd, sizeof(g_relay4_server_entry.circuit_id) - 1);
                g_relay4_server_entry.circuit_id_len = sizeof(g_relay4_server_entry.circuit_id);
            }else{
                strncpy(g_relay4_server_entry.circuit_id, cmd, strlen(cmd));
                g_relay4_server_entry.circuit_id_len = strlen(cmd);
            }
            break;
        case 4:     //svlan
            print_debug(" pon_id[%d] onu_id[%d] gem_id[%d]\n", client_entry->pon_id, client_entry->onu_id, client_entry->gem_idx);
            print_debug(" pon_id[%d] onu_id[%d] gem_id[%d]\n", g_Vport[0].pon_id, g_Vport[0].onu_id, g_Vport[0].gem_idx);
            for(i = 0; i < V_PORT_MAX; i++)
            {
                if(client_entry->pon_id != g_Vport[i].pon_id || client_entry->onu_id != g_Vport[i].onu_id || client_entry->gem_idx != g_Vport[i].gem_idx)
                    continue;
                print_debug(" svlan[%d]\n", g_Vport[i].svlan);
                if(g_Vport[i].svlan < 256){
                    print_debug(" svlan[%d]\n", g_Vport[i].svlan);
                    g_relay4_server_entry.circuit_id[0] = g_Vport[i].svlan;
                    g_relay4_server_entry.circuit_id_len = 1;
                }else if(g_Vport[i].svlan <= 4095){
                    print_debug(" svlan[%d]\n", g_Vport[i].svlan);
                    g_relay4_server_entry.circuit_id[0] = (g_Vport[i].svlan >> 8) & 0xff;
                    g_relay4_server_entry.circuit_id[1] = (g_Vport[i].svlan) & 0xff;
                    g_relay4_server_entry.circuit_id_len = 2;
                }else{
                    print_debug(" svlan[%d]\n", g_Vport[i].svlan);
                    g_relay4_server_entry.circuit_id[0] = 1;
                    g_relay4_server_entry.circuit_id_len = 1;
                }
                break;
            }
            if(i == V_PORT_MAX){
                g_relay4_server_entry.circuit_id[0] = 1;
                g_relay4_server_entry.circuit_id_len = 1;
            }
            break;
        case 5:     //cvlan
            print_debug(" pon_id[%d] onu_id[%d] gem_id[%d]\n", client_entry->pon_id, client_entry->onu_id, client_entry->gem_idx);
            print_debug(" pon_id[%d] onu_id[%d] gem_id[%d]\n", g_Vport[0].pon_id, g_Vport[0].onu_id, g_Vport[0].gem_idx);
            for(i = 0; i < V_PORT_MAX; i++)
            {
                if(client_entry->pon_id != g_Vport[i].pon_id || client_entry->onu_id != g_Vport[i].onu_id || client_entry->gem_idx != g_Vport[i].gem_idx)
                    continue;
                print_debug(" cvlan[%d]\n", g_Vport[i].cvlan);
                if(g_Vport[i].cvlan < 256){
                    g_relay4_server_entry.circuit_id[0] = g_Vport[i].cvlan;
                    g_relay4_server_entry.circuit_id_len = 1;
                }else if(g_Vport[i].cvlan <= 4095){
                    g_relay4_server_entry.circuit_id[0] = (g_Vport[i].cvlan >> 8) & 0xff;
                    g_relay4_server_entry.circuit_id[1] = (g_Vport[i].cvlan) & 0xff;
                    g_relay4_server_entry.circuit_id_len = 2;
                }else{
                    g_relay4_server_entry.circuit_id[0] = 1;
                    g_relay4_server_entry.circuit_id_len = 1;
                }
                break;
            }
            if(i == V_PORT_MAX){
                g_relay4_server_entry.circuit_id[0] = 1;
                g_relay4_server_entry.circuit_id_len = 1;
            }
            break;
        case 6:     //slot
            g_relay4_server_entry.circuit_id[0] = 0;
            g_relay4_server_entry.circuit_id_len = 1;
            break;
        case 7:     //subslot
            g_relay4_server_entry.circuit_id[0] = 0;
            g_relay4_server_entry.circuit_id_len = 1;
            break;
        case 8:     //device mac
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd, sizeof(cmd), "ifconfig eth0");
            fp = popen(cmd, "r");
            if (fp == NULL){
                print_debug(" Error: Can't execute \"%s\"!\n", cmd);
                break;
            }
            while(fgets(cmd, sizeof(cmd), fp) != NULL){
                if ((pmatch = strstr(cmd, "HWaddr ")) != NULL){
                    if (sscanf(pmatch, "HWaddr %x:%x:%x:%x:%x:%x"
                    , &mac[0], &mac[1], &mac[2]
                    , &mac[3], &mac[4], &mac[5]) != 6){
                        break;
                    }
                }
                memset(cmd, 0, sizeof(cmd));
            }
            pclose(fp);
            memcpy(g_relay4_server_entry.circuit_id, mac, 6);
            g_relay4_server_entry.circuit_id_len = 6;
            print_debug("mac[%02X:%02X:%02X:%02X:%02X:%02X]", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
            print_debug("circuit_id[%02X:%02X:%02X:%02X:%02X:%02X]", g_relay4_server_entry.circuit_id[0], g_relay4_server_entry.circuit_id[1]
             , g_relay4_server_entry.circuit_id[2], g_relay4_server_entry.circuit_id[3], g_relay4_server_entry.circuit_id[4], g_relay4_server_entry.circuit_id[5]);
            break;
        case 9:     //port id
            g_relay4_server_entry.circuit_id[0] = (client_entry->port_id) & 0xff;
            g_relay4_server_entry.circuit_id_len = 1;
            print_debug("port_id=%d", client_entry->port_id);
            break;
        case 10:    //port name
            snprintf(g_relay4_server_entry.circuit_id, sizeof(g_relay4_server_entry.circuit_id), "PON%d", if_sw_to_panel(client_entry->port_id));
            g_relay4_server_entry.circuit_id_len = strlen(g_relay4_server_entry.circuit_id);
            print_debug("port_id=%d, circuit_id[%s], len[%d]", client_entry->port_id, g_relay4_server_entry.circuit_id, g_relay4_server_entry.circuit_id_len);
            break;
        case 11:    //client mac
            memcpy(g_relay4_server_entry.circuit_id, client_entry->mac, 6);
            g_relay4_server_entry.circuit_id_len = 6;
            break;
        case 12:    //onu id
            g_relay4_server_entry.circuit_id[0] = client_entry->onu_id;
            g_relay4_server_entry.circuit_id_len = 1;
            break;
        case 13:    //pon id
            g_relay4_server_entry.circuit_id[0] = client_entry->pon_id;
            g_relay4_server_entry.circuit_id_len = 1;
            break;
        case 14:    //gponsn
            memcpy(g_relay4_server_entry.circuit_id, client_entry->sn, 12);
            print_debug("sn=%s", g_relay4_server_entry.circuit_id);
            g_relay4_server_entry.circuit_id_len = 12;
            break;
        case 15:    //gemport
            g_relay4_server_entry.circuit_id[0] = (client_entry->gem_id >> 8) & 0xff;
            g_relay4_server_entry.circuit_id[1] = (client_entry->gem_id) & 0xff;
            g_relay4_server_entry.circuit_id_len = 2;
            print_debug("port_id=%d", client_entry->port_id);
            break;
        default:
            print_debug("circuit_key=%d", g_relay4_server_entry.circuit_key);
            break;
    }
    switch(g_relay4_server_entry.remote_key)
    {
        case 1:break;
        case 2:     //sysip
            sw_outbound_ipaddr_show(&data);
            memcpy(g_relay4_server_entry.remote_id, data.ip_addr, sizeof(data.ip_addr));
            g_relay4_server_entry.remote_id_len = sizeof(data.ip_addr);
            break;
        case 3:     //sysname
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd, sizeof(cmd), "hostname");
            fp = popen(cmd, "r");
            if (fp == NULL){
                print_debug(" Error: Can't execute \"%s\"!\n", cmd);
                break;
            }
            while(fgets(cmd, sizeof(cmd), fp) != NULL){
                break;
            }
            pclose(fp);
            if(strlen(cmd) >= sizeof(g_relay4_server_entry.remote_id)){
                strncpy(g_relay4_server_entry.remote_id, cmd, sizeof(g_relay4_server_entry.remote_id) - 1);
                g_relay4_server_entry.remote_id_len = sizeof(g_relay4_server_entry.remote_id);
            }else{
                strncpy(g_relay4_server_entry.remote_id, cmd, strlen(cmd));
                g_relay4_server_entry.remote_id_len = strlen(cmd);
            }
            break;
        case 4:     //svlan
            print_debug(" pon_id[%d] onu_id[%d] gem_id[%d]\n", client_entry->pon_id, client_entry->onu_id, client_entry->gem_idx);
            print_debug(" pon_id[%d] onu_id[%d] gem_id[%d]\n", g_Vport[0].pon_id, g_Vport[0].onu_id, g_Vport[0].gem_idx);
            for(i = 0; i < V_PORT_MAX; i++)
            {
                if(client_entry->pon_id != g_Vport[i].pon_id || client_entry->onu_id != g_Vport[i].onu_id || client_entry->gem_idx != g_Vport[i].gem_idx)
                    continue;
                if(g_Vport[i].svlan < 256){
                    g_relay4_server_entry.remote_id[0] = g_Vport[i].svlan;
                    g_relay4_server_entry.remote_id_len = 1;
                }else if(g_Vport[i].svlan <= 4095){
                    g_relay4_server_entry.remote_id[0] = (g_Vport[i].svlan >> 8) & 0xff;
                    g_relay4_server_entry.remote_id[1] = (g_Vport[i].svlan) & 0xff;
                    g_relay4_server_entry.remote_id_len = 2;
                }else{
                    g_relay4_server_entry.remote_id[0] = 1;
                    g_relay4_server_entry.remote_id_len = 1;
                }
                break;
            }
            if(i == V_PORT_MAX){
                g_relay4_server_entry.remote_id[0] = 1;
                g_relay4_server_entry.remote_id_len = 1;
            }
            break;
        case 5:     //cvlan
            print_debug(" pon_id[%d] onu_id[%d] gem_id[%d]\n", client_entry->pon_id, client_entry->onu_id, client_entry->gem_idx);
            print_debug(" pon_id[%d] onu_id[%d] gem_id[%d]\n", g_Vport[0].pon_id, g_Vport[0].onu_id, g_Vport[0].gem_idx);
            for(i = 0; i < V_PORT_MAX; i++)
            {
                if(client_entry->pon_id != g_Vport[i].pon_id || client_entry->onu_id != g_Vport[i].onu_id || client_entry->gem_idx != g_Vport[i].gem_idx)
                    continue;
                if(g_Vport[i].cvlan < 256){
                    g_relay4_server_entry.remote_id[0] = g_Vport[i].cvlan;
                    g_relay4_server_entry.remote_id_len = 1;
                }else if(g_Vport[i].cvlan <= 4095){
                    g_relay4_server_entry.remote_id[0] = (g_Vport[i].cvlan >> 8) & 0xff;
                    g_relay4_server_entry.remote_id[1] = (g_Vport[i].cvlan) & 0xff;
                    g_relay4_server_entry.remote_id_len = 2;
                }else{
                    g_relay4_server_entry.remote_id[0] = 1;
                    g_relay4_server_entry.remote_id_len = 1;
                }
                break;
            }
            if(i == V_PORT_MAX){
                g_relay4_server_entry.remote_id[0] = 1;
                g_relay4_server_entry.remote_id_len = 1;
            }
            break;
        case 6:     //slot
            g_relay4_server_entry.remote_id[0] = 0;
            g_relay4_server_entry.remote_id_len = 1;
            break;
        case 7:     //subslot
            g_relay4_server_entry.remote_id[0] = 0;
            g_relay4_server_entry.remote_id_len = 1;
            break;
        case 8:     //device mac
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd, sizeof(cmd), "ifconfig eth0");
            fp = popen(cmd, "r");
            if (fp == NULL){
                print_debug(" Error: Can't execute \"%s\"!\n", cmd);
                break;
            }
            while(fgets(cmd, sizeof(cmd), fp) != NULL){
                if ((pmatch = strstr(cmd, "HWaddr ")) != NULL){
                    if (sscanf(pmatch, "HWaddr %x:%x:%x:%x:%x:%x"
                    , &mac[0], &mac[1], &mac[2]
                    , &mac[3], &mac[4], &mac[5]) != 6){
                        break;
                    }
                }
                memset(cmd, 0, sizeof(cmd));
            }
            pclose(fp);
            memcpy(g_relay4_server_entry.remote_id, mac, 6);
            g_relay4_server_entry.remote_id_len = 6;
            print_debug("mac[%02X:%02X:%02X:%02X:%02X:%02X]", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
            print_debug("remote_id[%02X:%02X:%02X:%02X:%02X:%02X]", g_relay4_server_entry.remote_id[0], g_relay4_server_entry.remote_id[1]
             , g_relay4_server_entry.remote_id[2], g_relay4_server_entry.remote_id[3], g_relay4_server_entry.remote_id[4], g_relay4_server_entry.remote_id[5]);
            break;
        case 9:     //port id
            g_relay4_server_entry.remote_id[0] = (client_entry->port_id) & 0xff;
            g_relay4_server_entry.remote_id_len = 1;
            print_debug("port_id=%d", client_entry->port_id);
            break;
        case 10:    //port name
            snprintf(g_relay4_server_entry.remote_id, sizeof(g_relay4_server_entry.remote_id), "PON%d", if_sw_to_panel(client_entry->port_id));
            g_relay4_server_entry.remote_id_len = strlen(g_relay4_server_entry.remote_id);
            print_debug("port_id=%d, remote_id[%s], len[%d]", client_entry->port_id, g_relay4_server_entry.remote_id, g_relay4_server_entry.remote_id_len);
            break;
        case 11:    //client mac
            memcpy(g_relay4_server_entry.remote_id, client_entry->mac, 6);
            g_relay4_server_entry.remote_id_len = 6;
            break;
        case 12:    //onu id
            g_relay4_server_entry.remote_id[0] = client_entry->onu_id;
            g_relay4_server_entry.remote_id_len = 1;
            break;
        case 13:    //pon id
            g_relay4_server_entry.remote_id[0] = client_entry->pon_id;
            g_relay4_server_entry.remote_id_len = 1;
            break;
        case 14:    //gponsn
            memcpy(g_relay4_server_entry.remote_id, client_entry->sn, 12);
            print_debug("sn=%s", g_relay4_server_entry.remote_id);
            g_relay4_server_entry.remote_id_len = 12;
            break;
        case 15:    //gemport
            g_relay4_server_entry.remote_id[0] = (client_entry->gem_id >> 8) & 0xff;
            g_relay4_server_entry.remote_id[1] = (client_entry->gem_id) & 0xff;
            g_relay4_server_entry.remote_id_len = 2;
            print_debug("port_id=%d", client_entry->port_id);
            break;
        default:
            print_debug("remote_key=%d", g_relay4_server_entry.remote_key);
            break;
    }
    /* Sanity check.  Had better not ever happen. */
    if(g_relay4_server_entry.circuit_default){
        optlen = 5 + 2;/*slot+port+onuid+vlan:1+1+1+2*/
        print_debug("use default circuit_id,optlen=%d", optlen);
    }else{
        if ((g_relay4_server_entry.circuit_id_len > 255) ||(g_relay4_server_entry.circuit_id_len < 1)){
            print_err("Circuit ID length %d out of range [1-255] \n", g_relay4_server_entry.circuit_id_len);				
            //return (0);
        }else{
            optlen = g_relay4_server_entry.circuit_id_len + 2;            /* RAI_CIRCUIT_ID + len */
        }
    }

    if (g_relay4_server_entry.remote_id_len > 0) {
        if ((g_relay4_server_entry.remote_id_len > 255) ||(g_relay4_server_entry.remote_id_len < 1)){
            print_err("Remote ID length %d out of range [1-255] \n", g_relay4_server_entry.remote_id_len);				
            //return (0);
        }else{
            optlen += g_relay4_server_entry.remote_id_len + 2;            /* RAI_REMOTE_ID + len */
        }
    }

    if (adding_link_select) {
        optlen += 6;
    }

#ifdef RELAY_PORT
    if (relay_port) {
        optlen += 2;
    }
#endif

    /* We do not support relay option fragmenting(multiple options to
    * support an option data exceeding 255 bytes).
    */
    if ((optlen < 3) ||(optlen > 255)){
        print_err("Total agent option length(%u) out of range [3 - 255]\n", optlen);
        return 0;
    }

    /*
    * Is there room for the option, its code+len, and DHO_END?
    * If not, forward without adding the option.
    */
    if (max - sp >= optlen + 3) {
        print_debug("Adding %d-byte relay agent option", optlen + 3);

        /* Okay, cons up *our* Relay Agent Information option. */
        *sp++ = DHO_DHCP_AGENT_OPTIONS;
        *sp++ = optlen;

        if(g_relay4_server_entry.circuit_id_len > 0){
            /* Copy in the circuit id... */
            *sp++ = RAI_CIRCUIT_ID;
            if(!g_relay4_server_entry.circuit_default){
                *sp++ = g_relay4_server_entry.circuit_id_len;
                memcpy(sp, g_relay4_server_entry.circuit_id, g_relay4_server_entry.circuit_id_len);
                sp += g_relay4_server_entry.circuit_id_len;
            }else{
                //*sp++ = 4;	//optlen
                *sp++ = 5;
                *sp++ = 0;	//dev_id;
                *sp++ = if_sw_to_panel(client_entry->port_id);	//port_id;
                *sp++ = ts_get_onu_id(client_entry->port_id,client_entry->gem_id);/*add by Vincent*/
                shValue = htons(client_entry->vlan_id);
                memcpy(sp, &shValue, sizeof(shValue));
                sp += 2;
            }
        }

        /* Copy in remote ID... */
        if (g_relay4_server_entry.remote_id_len > 0) {
            *sp++ = RAI_REMOTE_ID;
            *sp++ = g_relay4_server_entry.remote_id_len;
            memcpy(sp, g_relay4_server_entry.remote_id, g_relay4_server_entry.remote_id_len);
            sp += g_relay4_server_entry.remote_id_len;
        }

        /* RFC3527: Use the inbound packet's interface address in
         * the link selection suboption and set the outbound giaddr
         * to the uplink address. */
        if (adding_link_select) {
            *sp++ = RAI_LINK_SELECT;
            *sp++ = 4u;
            memcpy(sp, &g_relay4_server_entry.if_addr.s_addr, 4);
            sp += 4;
            packet->giaddr = g_relay4_server_entry.if_addr;
            //print_debug ("Adding link selection suboption"
            //	   " with addr: %s", inet_ntoa(giaddr));
        }

#ifdef RELAY_PORT
		/* draft-ietf-dhc-relay-port-10.txt section 5.1 */
		if (relay_port) {
			*sp++ = RAI_RELAY_PORT;
			*sp++ = 0u;
		}
#endif
	} else {
		++agent_option_errors;
		print_err("No room in packet (used %d of %d) "
			  "for %d-byte relay agent option: omitted",
			   (int) (sp - ((u_int8_t *) packet)),
			   (int) (max - ((u_int8_t *) packet)),
			   optlen + 3);
	}

	/*
	 * Deposit an END option unless the packet is full (shouldn't
	 * be possible).
	 */
	if (sp < max)
		*sp++ = DHO_END;

	/* Recalculate total packet length. */
	length = sp -((u_int8_t *)packet);

	/* Make sure the packet isn't short(this is unlikely, but WTH) */
	if (length < BOOTP_MIN_LEN) {
		memset(sp, DHO_PAD, BOOTP_MIN_LEN - length);
		return (BOOTP_MIN_LEN);
	}

	return (length);
}

static int add_relay_option_16(unsigned char *packet, unsigned *packet_len, unsigned char *vendor_class, unsigned vendor_class_len)
{
    unsigned len = *packet_len;
    unsigned option_len = 4 + vendor_class_len;
    unsigned hton_len = htons(option_len);
    unsigned char *op = packet + len;

    *packet_len += option_len + 4;

    op[0] = 0;
    op[1] = 16;
    op += 2;
    memcpy(op, &hton_len, 2);
    op += 2;
    op[0] = 0;
    op[1] = 0;
    op[2] = 0;
    op[3] = 0x0d;
    op += 4;
    memcpy(op, vendor_class, vendor_class_len);

    return 0;
}

static int add_relay_option_18(unsigned char *packet, unsigned *packet_len, unsigned char *interface_id, unsigned interface_id_len)
{
    unsigned len = *packet_len;
    unsigned option_len = interface_id_len;
    unsigned hton_len = htons(option_len);
    unsigned char *op = packet + len;

    *packet_len += option_len + 4;

    op[0] = 0;
    op[1] = 18;
    op += 2;
    memcpy(op, &hton_len, 2);
    op += 2;
    memcpy(op, interface_id, interface_id_len);

    return 0;
}

static int add_relay_option_37(unsigned char *packet, unsigned *packet_len)
{
    unsigned remote_id[6] = {0};
    unsigned len = *packet_len;
    unsigned option_len = 10;
    unsigned hton_len = htons(option_len);
    unsigned char *op = packet + len;
    sw_vlan_inband_virtual_if_mac_gen(remote_id);

    *packet_len += option_len + 4;

    op[0] = 0;
    op[1] = 37;
    op += 2;
    memcpy(op, &hton_len, 2);
    op += 2;
    op[0] = 0;
    op[1] = 0;
    op[2] = 0;
    op[3] = 0x0d;
    op += 4;
    memcpy(op, remote_id, 6);

    return 0;
}

#ifdef DHCPv6
/*
 * Parse a downstream argument: [address%]interface[#index].
 */
static struct stream_list *
parse_downstream(char *arg) {
	struct stream_list *dp, *up;
	struct interface_info *ifp = NULL;
	char *ifname, *addr, *iid;
	isc_result_t status;

	if (!supports_multiple_interfaces(ifp) &&
	    (downstreams != NULL))
		log_fatal("No support for multiple interfaces.");

	/* Decode the argument. */
	ifname = strchr(arg, '%');
	if (ifname == NULL) {
		ifname = arg;
		addr = NULL;
	} else {
		*ifname++ = '\0';
		addr = arg;
	}
	iid = strchr(ifname, '#');
	if (iid != NULL) {
		*iid++ = '\0';
	}
	if (strlen(ifname) >= sizeof(ifp->name)) {
		usage("Interface name '%s' too long", ifname);
	}

	/* Don't declare twice. */
	for (dp = downstreams; dp; dp = dp->next) {
		if (strcmp(ifname, dp->ifp->name) == 0)
			log_fatal("Down interface '%s' declared twice.",
				  ifname);
	}

	/* Share with up side? */
	for (up = upstreams; up; up = up->next) {
		if (strcmp(ifname, up->ifp->name) == 0) {
			log_info("parse_downstream: Interface '%s' is "
				 "both down and up.", ifname);
			ifp = up->ifp;
			break;
		}
	}

	/* New interface. */
	if (ifp == NULL) {
		status = interface_allocate(&ifp, MDL);
		if (status != ISC_R_SUCCESS)
			log_fatal("%s: interface_allocate: %s",
				  arg, isc_result_totext(status));
		strcpy(ifp->name, ifname);
		if (interfaces) {
			interface_reference(&ifp->next, interfaces, MDL);
			interface_dereference(&interfaces, MDL);
		}
		interface_reference(&interfaces, ifp, MDL);
	}
	ifp->flags |= INTERFACE_REQUESTED | INTERFACE_DOWNSTREAM;

	/* New downstream. */
	dp = (struct stream_list *) dmalloc(sizeof(*dp), MDL);
	if (!dp)
		log_fatal("No memory for downstream.");
	dp->ifp = ifp;
	if (iid != NULL) {
		dp->id = atoi(iid);
	} else {
		dp->id = -1;
	}
	/* !addr case handled by setup. */
	if (addr && (inet_pton(AF_INET6, addr, &dp->link.sin6_addr) <= 0))
		log_fatal("Bad link address '%s'", addr);

	return dp;
}

/*
 * Parse an upstream argument: [address]%interface.
 */
static struct stream_list *
parse_upstream(char *arg) {
	struct stream_list *up, *dp;
	struct interface_info *ifp = NULL;
	char *ifname, *addr;
	isc_result_t status;

	/* Decode the argument. */
	ifname = strchr(arg, '%');
	if (ifname == NULL) {
		ifname = arg;
		addr = All_DHCP_Servers;
	} else {
		*ifname++ = '\0';
		addr = arg;
	}
	if (strlen(ifname) >= sizeof(ifp->name)) {
		log_fatal("Interface name '%s' too long", ifname);
	}

	/* Shared up interface? */
	for (up = upstreams; up; up = up->next) {
		if (strcmp(ifname, up->ifp->name) == 0) {
			ifp = up->ifp;
			break;
		}
	}
	for (dp = downstreams; dp; dp = dp->next) {
		if (strcmp(ifname, dp->ifp->name) == 0) {
			log_info("parse_upstream: Interface '%s' is "
				 "both down and up.", ifname);
			ifp = dp->ifp;
			break;
		}
	}

	/* New interface. */
	if (ifp == NULL) {
		status = interface_allocate(&ifp, MDL);
		if (status != ISC_R_SUCCESS)
			log_fatal("%s: interface_allocate: %s",
				  arg, isc_result_totext(status));
		strcpy(ifp->name, ifname);
		if (interfaces) {
			interface_reference(&ifp->next, interfaces, MDL);
			interface_dereference(&interfaces, MDL);
		}
		interface_reference(&interfaces, ifp, MDL);
	}
	ifp->flags |= INTERFACE_REQUESTED | INTERFACE_UPSTREAM;

	/* New upstream. */
	up = (struct stream_list *) dmalloc(sizeof(*up), MDL);
	if (up == NULL)
		log_fatal("No memory for upstream.");

	up->ifp = ifp;

	if (inet_pton(AF_INET6, addr, &up->link.sin6_addr) <= 0)
		log_fatal("Bad address %s", addr);

	return up;
}

/*
 * Setup downstream interfaces.
 */
static void
setup_streams(void) {
	struct stream_list *dp, *up;
	int i;
	isc_boolean_t link_is_set;

	for (dp = downstreams; dp; dp = dp->next) {
		/* Check interface */
		if (dp->ifp->v6address_count == 0)
			log_fatal("Interface '%s' has no IPv6 addresses.",
				  dp->ifp->name);

		/* Check/set link. */
		if (IN6_IS_ADDR_UNSPECIFIED(&dp->link.sin6_addr))
			link_is_set = ISC_FALSE;
		else
			link_is_set = ISC_TRUE;
		for (i = 0; i < dp->ifp->v6address_count; i++) {
			if (IN6_IS_ADDR_LINKLOCAL(&dp->ifp->v6addresses[i]))
				continue;
			if (!link_is_set)
				break;
			if (!memcmp(&dp->ifp->v6addresses[i],
				    &dp->link.sin6_addr,
				    sizeof(dp->link.sin6_addr)))
				break;
		}
		if (i == dp->ifp->v6address_count)
			log_fatal("Interface %s does not have global IPv6 "
				  "address assigned.", dp->ifp->name);
		if (!link_is_set)
			memcpy(&dp->link.sin6_addr,
			       &dp->ifp->v6addresses[i],
			       sizeof(dp->link.sin6_addr));

		/* Set interface-id. */
		if (dp->id == -1)
			dp->id = dp->ifp->index;
	}

	for (up = upstreams; up; up = up->next) {
		up->link.sin6_port = local_port;
		up->link.sin6_family = AF_INET6;
#ifdef HAVE_SA_LEN
		up->link.sin6_len = sizeof(up->link);
#endif

		if (up->ifp->v6address_count == 0)
			log_fatal("Interface '%s' has no IPv6 addresses.",
				  up->ifp->name);

		/* RFC 3315 Sec 20 - "If the relay agent relays messages to
		 * the All_DHCP_Servers address or other multicast addresses,
		 * it sets the Hop Limit field to 32." */
		if (IN6_IS_ADDR_MULTICAST(&up->link.sin6_addr)) {
			set_multicast_hop_limit(up->ifp, HOP_COUNT_LIMIT);
		}
	}
}

/*
 * Add DHCPv6 agent options here.
 */
static const int required_forw_opts[] = {
	D6O_INTERFACE_ID,
	D6O_SUBSCRIBER_ID,
#if defined(RELAY_PORT)
	D6O_RELAY_SOURCE_PORT,
#endif
	D6O_RELAY_MSG,
	0
};

#ifndef CMSG_SPACE
static size_t CMSG_SPACE(size_t len) {
	struct msghdr msg;
	struct cmsghdr *cmsgp;

	/*
	 * XXX: The buffer length is an ad-hoc value, but should be enough
	 * in a practical sense.
	 */
	union {
		struct cmsghdr cmsg_sizer;
		u_int8_t pktinfo_sizer[sizeof(struct cmsghdr) + 1024];
	} dummybuf;

	memset(&msg, 0, sizeof(msg));
	msg.msg_control = &dummybuf;
	msg.msg_controllen = sizeof(dummybuf);

	cmsgp = (struct cmsghdr *)&dummybuf;
	cmsgp->cmsg_len = CMSG_LEN(len);

	cmsgp = CMSG_NXTHDR(&msg, cmsgp);
	if (cmsgp != NULL) {
		return (char *)cmsgp - (char *)msg.msg_control;
	} else {
		return 0;
	}
}
#endif /* !CMSG_SPACE */
static void
allocate_cmsg_cbuf(void) {
	control_buf_len = CMSG_SPACE(sizeof(struct in6_pktinfo));
	control_buf = dmalloc(control_buf_len, MDL);
	return;
}

ssize_t ts_send_packet6(    const unsigned char *raw, size_t len, struct sockaddr_in6 *to)
{
	struct msghdr m;
	struct iovec v;
	struct sockaddr_in6 dst;
	struct sockaddr_in6 local_addr={0};
	int result;
	struct in6_pktinfo *pktinfo;
	struct cmsghdr *cmsg;
	unsigned int ifindex;
	unsigned char dev_name[12]={0};
	char ipbuf[40]={0}, tobuf[40]={0};

	//inet_pton(AF_INET6, "2001:470:1f1b:5b3::100", (void *)&local_addr.sin6_addr);
	//inet_pton(AF_INET6, "2019:8::9527:100", (void *)&local_addr.sin6_addr);
	
	/*
	 * If necessary allocate space for the control message header.
	 * The space is common between send and receive.
	 */

	if (control_buf == NULL) {
		allocate_cmsg_cbuf();
		if (control_buf == NULL) {
			print_err("send_packet6: unable to allocate cmsg header");
			return(ENOMEM);
		}
	}
	memset(control_buf, 0, control_buf_len);

	/*
	 * Initialize our message header structure.
	 */
	memset(&m, 0, sizeof(m));

	/*
	 * Set the target address we're sending to.
	 * Enforce the scope ID for bogus BSDs.
	 */
	memcpy(&dst, to, sizeof(dst));
	m.msg_name = &dst;
	m.msg_namelen = sizeof(dst);
	sprintf(dev_name, "%s.%hu", g_inband_ifname, g_relay6_server_entry.vlan_id);
	ifindex = if_nametoindex(dev_name);
	//if (no_global_v6_socket)
	dst.sin6_scope_id = ifindex;

	/*
	 * Set the data buffer we're sending. (Using this wacky 
	 * "scatter-gather" stuff... we only have a single chunk 
	 * of data to send, so we declare a single vector entry.)
	 */
	v.iov_base = (char *)raw;
	v.iov_len = len;
	m.msg_iov = &v;
	m.msg_iovlen = 1;
	//debug_print_array(raw, len);
	/*
	 * Setting the interface is a bit more involved.
	 * 
	 * We have to create a "control message", and set that to 
	 * define the IPv6 packet information. We could set the
	 * source address if we wanted, but we can safely let the
	 * kernel decide what that should be. 
	 */
	m.msg_control = control_buf;
	m.msg_controllen = control_buf_len;
	cmsg = CMSG_FIRSTHDR(&m);
	INSIST(cmsg != NULL);
	cmsg->cmsg_level = IPPROTO_IPV6;
	cmsg->cmsg_type = IPV6_PKTINFO;
	cmsg->cmsg_len = CMSG_LEN(sizeof(*pktinfo));
	pktinfo = (struct in6_pktinfo *)CMSG_DATA(cmsg);
	memset(pktinfo, 0, sizeof(*pktinfo));
	//pktinfo->ipi6_addr = local_address6;
	pktinfo->ipi6_addr = g_relay6_server_entry.if_addr;
	pktinfo->ipi6_ifindex = ifindex;
	//debug_print_array(control_buf, control_buf_len);
	result = sendmsg(g_relay6_sock, &m, 0);
	if (result < 0) {
		print_debug("send_packet6: %m");
		return result;
	}
	print_debug("Send %d byte(s) success,msg_len=%lu, ctr_len=%lu, from %s to %s\n\n",result,len,control_buf_len,
		inet_ntop(AF_INET6, (void*)&local_addr.sin6_addr, ipbuf, sizeof(ipbuf)), inet_ntop(AF_INET6, (void*)&to->sin6_addr, tobuf, sizeof(tobuf)));
	return result;
}


/*
 * Process a packet upwards, i.e., from client to server.
 */
static void
process_up6(struct packet *packet) {
	char forw_data[65535];
	unsigned cursor;
	struct dhcpv6_relay_packet *relay;
	struct option_state *opts;
	struct stream_list *up;
	u_int16_t relay_client_port = 0;
	struct sockaddr_in6 local_addr={0};
	struct sockaddr_in6 remote_addr={0};
	//inet_pton(AF_INET6, "2001:470:1f1b:5b3::100", (void *)&local_addr.sin6_addr);
	//inet_pton(AF_INET6, "fe80::ec79:f200:6400:3", (void *)&local_addr.sin6_addr);
	//inet_pton(AF_INET6, "2019:8::9527:100", (void *)&local_addr.sin6_addr);

	/* Check if the message should be relayed to the server. */
	switch (packet->dhcpv6_msg_type) {
	      case DHCPV6_SOLICIT:
	      case DHCPV6_REQUEST:
	      case DHCPV6_CONFIRM:
	      case DHCPV6_RENEW:
	      case DHCPV6_REBIND:
	      case DHCPV6_RELEASE:
	      case DHCPV6_DECLINE:
	      case DHCPV6_INFORMATION_REQUEST:
	      case DHCPV6_RELAY_FORW:
	      case DHCPV6_LEASEQUERY:
	      case DHCPV6_DHCPV4_QUERY:
		print_debug("Relaying %s from %s port %d going up.",
			 dhcpv6_type_names[packet->dhcpv6_msg_type],
			 piaddr(packet->client_addr),
			 ntohs(packet->client_port));
		break;

	      case DHCPV6_ADVERTISE:
	      case DHCPV6_REPLY:
	      case DHCPV6_RECONFIGURE:
	      case DHCPV6_RELAY_REPL:
	      case DHCPV6_LEASEQUERY_REPLY:
	      case DHCPV6_DHCPV4_RESPONSE:
		print_debug("Discarding %s from %s port %d going up.",
			 dhcpv6_type_names[packet->dhcpv6_msg_type],
			 piaddr(packet->client_addr),
			 ntohs(packet->client_port));
		return;

	      default:
		print_debug("Unknown %d type from %s port %d going up.",
			 packet->dhcpv6_msg_type,
			 piaddr(packet->client_addr),
			 ntohs(packet->client_port));
		return;
	}

	/* Build the relay-forward header. */
	relay = (struct dhcpv6_relay_packet *) forw_data;
	cursor = offsetof(struct dhcpv6_relay_packet, options);
	relay->msg_type = DHCPV6_RELAY_FORW;
	if (packet->dhcpv6_msg_type == DHCPV6_RELAY_FORW) {
		if (packet->dhcpv6_hop_count >= max_hop_count) {
			print_debug("Hop count exceeded,");
			return;
		}
		relay->hop_count = packet->dhcpv6_hop_count + 1;
		#if 0
		if (dp) {
			memcpy(&relay->link_address, &dp->link.sin6_addr, 16);
		} else {
			/* On smart relay add: && !global. */
			if (!use_if_id && downstreams->next) {
				log_info("Shan't get back the interface.");
				return;
			}
			memset(&relay->link_address, 0, 16);
		}
		#else
		//memcpy(&relay->link_address, &local_addr.sin6_addr, 16);
		memset(&relay->link_address, 0, 16);
		#endif
		if (packet->client_port != htons(547)) {
			relay_client_port = packet->client_port;
		}
	} else {
		relay->hop_count = 0;
		//if (!dp)
		//	return;
		//memcpy(&relay->link_address, &local_addr.sin6_addr, 16);
		memcpy(&relay->link_address, &g_relay6_server_entry.link_addr, 16);
	}
	memcpy(&relay->peer_address, packet->client_addr.iabuf, 16);

	/* Get an option state. */
	opts = NULL;
	if (!option_state_allocate(&opts, MDL)) {
		print_err("No memory for upwards options.");
		return;
		//log_fatal("No memory for upwards options.");
	}
#if 0	
	/* Add an interface-id (if used). */
	if (use_if_id) {
		int if_id;

		if (dp) {
			if_id = dp->id;
		} else if (!downstreams->next) {
			if_id = downstreams->id;
		} else {
			log_info("Don't know the interface.");
			option_state_dereference(&opts, MDL);
			return;
		}

		if (!save_option_buffer(&dhcpv6_universe, opts,
					NULL, (unsigned char *) &if_id,
					sizeof(int),
					D6O_INTERFACE_ID, 0)) {
			log_error("Can't save interface-id.");
			option_state_dereference(&opts, MDL);
			return;
		}
	}
#endif
	/* Add a subscriber-id if desired. */
	/* This is for testing rather than general use */
	if (dhcrelay_sub_id != NULL) {
		if (!save_option_buffer(&dhcpv6_universe, opts, NULL,
					(unsigned char *) dhcrelay_sub_id,
					strlen(dhcrelay_sub_id),
					D6O_SUBSCRIBER_ID, 0)) {
			print_err("Can't save subsriber-id.");
			option_state_dereference(&opts, MDL);
			return;
		}
	}
		

#if defined(RELAY_PORT)
	/*
	 * If we use a non-547 UDP source port or if we have received
	 * from a downstream relay agent uses a non-547 port, we need
	 * to include the RELAY-SOURCE-PORT option. The "Downstream
	 * UDP Port" field value in the option allow us to send
	 * relay-reply message back to the downstream relay agent
	 * with the correct UDP source port.
        */
	if (relay_port || relay_client_port) {
		if (!save_option_buffer(&dhcpv6_universe, opts, NULL,
					(unsigned char *) &relay_client_port,
					sizeof(u_int16_t),
					D6O_RELAY_SOURCE_PORT, 0)) {
			print_err("Can't save relay-source-port.");
			option_state_dereference(&opts, MDL);
			return;
		}
	}
#else
	/* Avoid unused but set warning, */
	(void)(relay_client_port);
#endif
    /*Add option16*/
    if(g_relay6_server_entry.option16_state)
    {
        unsigned char buf[] = "hello test";
        add_relay_option_16((unsigned char *)packet->raw, &packet->packet_length, buf, sizeof(buf)-1);
    }
    if(g_relay6_server_entry.option18_state)
    {
        unsigned char buf[] = "hello this is test";
        add_relay_option_18((unsigned char *)packet->raw, &packet->packet_length, buf, sizeof(buf)-1);
    }
    if(g_relay6_server_entry.option37_state){
        add_relay_option_37((unsigned char *)packet->raw, &packet->packet_length);
    }

	/* Add the relay-msg carrying the packet. */
	if (!save_option_buffer(&dhcpv6_universe, opts,
				NULL, (unsigned char *) packet->raw,
				packet->packet_length,
				D6O_RELAY_MSG, 0)) {
		print_err("Can't save relay-msg.");
		option_state_dereference(&opts, MDL);
		return;
	}

	/* Finish the relay-forward message. */
	cursor += store_options6(forw_data + cursor,
				 sizeof(forw_data) - cursor,
				 opts, packet, 
				 required_forw_opts, NULL);
	option_state_dereference(&opts, MDL);

	/* Send it to all upstreams. */
	remote_addr.sin6_family = AF_INET6;
	remote_addr.sin6_port = htons(547);
	remote_addr.sin6_addr = g_relay6_server_entry.server_addr;
	//inet_pton(AF_INET6, "2001:470:1f1b:5b3::20", (void *)&remote_addr.sin6_addr);
	/* enqueue to send list */
	ts_send_packet6((unsigned char *) forw_data, (size_t) cursor, &remote_addr);

	return;
}
			     
/*
 * Process a packet downwards, i.e., from server to client.
 */
static void
process_down6(struct packet *packet) {
	struct stream_list *dp;
	struct option_cache *oc;
	struct data_string relay_msg;
	const struct dhcpv6_packet *msg;
	struct data_string if_id;
#if defined(RELAY_PORT)
	struct data_string down_port;
#endif
	struct sockaddr_in6 to;
	struct iaddr peer;
	int ret;
	unsigned char srcMac[6] = {0};
	unsigned char chkBuf[1500]={0};
	unsigned int intValue, intTemp;
	unsigned short checksum=0;
	unsigned short shValue, shTemp;	
	struct ip6_hdr iph={0};
	struct in6_addr tempIp={0};
	ts_dhcpv6_relay_client_entry client={0};
	ts_dhcpv6_relay_client_entry *temp, *prev, *next;

	/* The packet must be a relay-reply message. */
	if (packet->dhcpv6_msg_type != DHCPV6_RELAY_REPL) {
		if (packet->dhcpv6_msg_type < dhcpv6_type_name_max)
			print_debug("Discarding %s from %s port %d going down.",
				 dhcpv6_type_names[packet->dhcpv6_msg_type],
				 piaddr(packet->client_addr),
				 ntohs(packet->client_port));
		else
			print_debug("Unknown %d type from %s port %d going down.",
				 packet->dhcpv6_msg_type,
				 piaddr(packet->client_addr),
				 ntohs(packet->client_port));
		return;
	}

	/* Inits. */
	memset(&relay_msg, 0, sizeof(relay_msg));
	memset(&if_id, 0, sizeof(if_id));
#if defined(RELAY_PORT)
	memset(&down_port, 0, sizeof(down_port));
#endif
	memset(&to, 0, sizeof(to));
	to.sin6_family = AF_INET6;
#ifdef HAVE_SA_LEN
	to.sin6_len = sizeof(to);
#endif
	to.sin6_port = remote_port;
	peer.len = 16;

	/* Get the relay-msg option (carrying the message to relay). */
	oc = lookup_option(&dhcpv6_universe, packet->options, D6O_RELAY_MSG);
	if (oc == NULL) {
		print_err("No relay-msg.");
		return;
	}
	if (!evaluate_option_cache(&relay_msg, packet, NULL, NULL,
				   packet->options, NULL,
				   &global_scope, oc, MDL) ||
	    (relay_msg.len < offsetof(struct dhcpv6_packet, options))) {
		print_err("Can't evaluate relay-msg.");
		return;
	}
	msg = (const struct dhcpv6_packet *) relay_msg.data;
#if 0
	/* Get the interface-id (if exists) and the downstream. */
	oc = lookup_option(&dhcpv6_universe, packet->options,
			   D6O_INTERFACE_ID);
	if (oc != NULL) {
		int if_index;

		if (!evaluate_option_cache(&if_id, packet, NULL, NULL,
					   packet->options, NULL,
					   &global_scope, oc, MDL) ||
		    (if_id.len != sizeof(int))) {
			log_info("Can't evaluate interface-id.");
			goto cleanup;
		}
		memcpy(&if_index, if_id.data, sizeof(int));
		for (dp = downstreams; dp; dp = dp->next) {
			if (dp->id == if_index)
				break;
		}
	} else {
		if (use_if_id) {
			/* Require an interface-id. */
			log_info("No interface-id.");
			goto cleanup;
		}
		for (dp = downstreams; dp; dp = dp->next) {
			/* Get the first matching one. */
			if (!memcmp(&dp->link.sin6_addr,
				    &packet->dhcpv6_link_address,
				    sizeof(struct in6_addr)))
				break;
		}
	}
#endif
	#if 0
	/* Why bother when there is no choice. */
	if (!dp && downstreams && !downstreams->next)
		dp = downstreams;
	if (!dp) {
		log_info("Can't find the down interface.");
		goto cleanup;
	}
	#endif
	memcpy(peer.iabuf, &packet->dhcpv6_peer_address, peer.len);
	to.sin6_addr = packet->dhcpv6_peer_address;

	/* Check if we should relay the carried message. */
	switch (msg->msg_type) {
		/* Relay-Reply of for another relay, not a client. */
	      case DHCPV6_RELAY_REPL:
		to.sin6_port = local_port;


		/* Fall into: */

	      case DHCPV6_ADVERTISE:
	      case DHCPV6_REPLY:
	      case DHCPV6_RECONFIGURE:
	      case DHCPV6_RELAY_FORW:
	      case DHCPV6_LEASEQUERY_REPLY:
	      case DHCPV6_DHCPV4_RESPONSE:
		print_debug("Relaying %s to %s port %d down.",
			 dhcpv6_type_names[msg->msg_type],
			 piaddr(peer),
			 ntohs(to.sin6_port));
		break;

	      case DHCPV6_SOLICIT:
	      case DHCPV6_REQUEST:
	      case DHCPV6_CONFIRM:
	      case DHCPV6_RENEW:
	      case DHCPV6_REBIND:
	      case DHCPV6_RELEASE:
	      case DHCPV6_DECLINE:
	      case DHCPV6_INFORMATION_REQUEST:
	      case DHCPV6_LEASEQUERY:
	      case DHCPV6_DHCPV4_QUERY:
		print_debug("Discarding %s to %s port %d down.",
			 dhcpv6_type_names[msg->msg_type],
			 piaddr(peer),
			 ntohs(to.sin6_port));
		goto cleanup;

	      default:
		print_debug("Unknown %d type to %s port %d down.",
			 msg->msg_type,
			 piaddr(peer),
			 ntohs(to.sin6_port));
		goto cleanup;
	}

	/* Send the message to the downstream. */
	//send_packet6(dp->ifp, (unsigned char *) relay_msg.data,
	//	     (size_t) relay_msg.len, &to);
	//print_debug("Send the message to the downstream.");
	//debug_print_array(relay_msg.data, relay_msg.len);
	//ts_send_ds_packet6((unsigned char *) relay_msg.data, (size_t) relay_msg.len, &to);
	12+8+2+40+8+relay_msg.len;	//srcmac+dstmac, vlan, type, IPv6 header, udp header;
	unsigned char tx_buf[1000] = {0};
	unsigned char * ptr = tx_buf;

	memset(&client, 0, sizeof(client));
	semaphore_wait(&g_relay6_client_sem);
	
	if(g_relay6_client_list == NULL){
		print_debug("no client yet");
		semaphore_post(&g_relay6_client_sem);
		return;
	}

	if(!memcmp(g_relay6_client_list->srcip.iabuf, &packet->dhcpv6_peer_address, sizeof(packet->dhcpv6_peer_address))){
		memcpy(&client, g_relay6_client_list, sizeof(ts_dhcpv6_relay_client_entry));
		//print_debug("inner_vlan=%hu,vlan=%x,port=%hu,peer_addr=%s", g_relay6_client_list->inner_vlan, g_relay6_client_list->vlan_id, g_relay6_client_list->port_id, piaddr(g_relay6_client_list->srcip));
		if(g_relay6_client_list->refcount < 1){
			next = g_relay6_client_list->next;
			free(g_relay6_client_list);
			g_relay6_client_list = next;
		}else{
			g_relay6_client_list->refcount--;
		}
	}else{
		//unsigned char ipbuf[46]={0};
		//print_debug("srcip=%s,peer_addr=%s", piaddr(g_relay6_client_list->srcip), inet_ntop(AF_INET6, (const void *)&packet->dhcpv6_peer_address, ipbuf, sizeof(ipbuf)));
		for(prev=g_relay6_client_list,next=prev->next; next; prev=prev->next,next=prev->next){
			if(!memcmp(next->srcip.iabuf, &packet->dhcpv6_peer_address, sizeof(packet->dhcpv6_peer_address))){
				memcpy(&client, next, sizeof(ts_dhcpv6_relay_client_entry));
				//print_debug("inner_vlan=%hu,vlan=%x,port=%hu", next->inner_vlan, next->vlan_id, next->port_id);
				if(next->refcount < 1){
					prev->next = next->next;
					free(next);
				}else{
					next->refcount--;
				}

				break;
			}
		}

		if(client.inner_vlan == 0){
			print_debug("not found that client");
			semaphore_post(&g_relay6_client_sem);
			return;
		}
	}	

	semaphore_post(&g_relay6_client_sem);
	
	/* dest mac */
	memcpy(ptr, client.mac, sizeof(client.mac));
	ptr += sizeof(client.mac);
	
	/* src mac */
	sw_vlan_inband_virtual_if_mac_gen(srcMac);
	//18:60:24:7f:00:b1
	/**
	srcMac[0] = 0x18;
	srcMac[1] = 0x60;
	srcMac[2] = 0x24;
	srcMac[3] = 0x7f;
	srcMac[4] = 0x00;
	srcMac[5] = 0xb1;
	**/
	memcpy(ptr, srcMac, sizeof(srcMac));
	ptr += sizeof(srcMac);

	/* tpid 9200 --> gemport */
	shValue = htons(0x9200);
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	shValue = htons(client.inner_vlan);
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	/* tpid 8100 --> vlan */
	shValue = htons(0x8100);
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	shValue = htons(client.vlan_id);
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	/* type:IPv6 */
	shValue = htons(0x86dd);
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	/* 4bits:ip version, 8bits:traffic class, 20bits:flow label */
	//intValue = htonl(0x6<<28 | (0x0&0xFF)<<20 | (0x0&0xFFFFF));
	//intValue = htonl(0x600867d2);
	intValue = htonl(client.flowlabel);
	memcpy(ptr, &intValue, sizeof(intValue));
	ptr += sizeof(intValue);

	/* payload length */
	shTemp = relay_msg.len+8;		//dhcp msg + udp header
	shValue = htons(shTemp);
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	/* nextheader */
	*ptr++ = 0x11;		//UDP

	/* hoplimit */
	*ptr++ = 0x40;

	/* source IPv6 address */
	//inet_pton(AF_INET6, "fe80::ec79:f200:6400:3", (void *)&tempIp);
	//inet_pton(AF_INET6, "fe80::8a0f:faed:b8dc:cfbc", (void *)&tempIp);
	memcpy(ptr, &g_relay6_server_entry.local_addr, sizeof(struct in6_addr));
	ptr += sizeof(struct in6_addr);
	
	//memcpy(ptr, &packet->dhcpv6_link_address, sizeof(packet->dhcpv6_link_address));
	//ptr += sizeof(packet->dhcpv6_link_address);

	/* dest IPv6 address */
	memcpy(ptr, &packet->dhcpv6_peer_address, sizeof(packet->dhcpv6_peer_address));
	ptr += sizeof(packet->dhcpv6_peer_address);

	/* udp source port */
	shValue = htons(547);
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	/* udp dest port */
	shValue = htons(546);
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	/* length */
	shTemp = relay_msg.len+8;		//dhcp msg + udp header
	shValue = htons(shTemp);
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	/* checksum */
	//iph.ip6_src = packet->dhcpv6_link_address;
	iph.ip6_src = g_relay6_server_entry.local_addr;
	iph.ip6_dst = packet->dhcpv6_peer_address;
	memcpy(chkBuf, ptr-(3*sizeof(shValue)), 3*sizeof(shValue));
	memcpy(chkBuf+8, relay_msg.data, relay_msg.len);
	checksum = ipv6_checksum(&iph, IPPROTO_UDP, chkBuf, relay_msg.len+8);
	memcpy(ptr, &checksum, sizeof(checksum));
	ptr += sizeof(checksum);
	
	/* dhcpv6 message */
	memcpy(ptr, relay_msg.data, relay_msg.len);
	ptr += relay_msg.len;
	print_debug("Send the message to the downstream,checksum=0x%x,len=%d.", checksum, ptr-tx_buf);
	//debug_print_array(tx_buf, ptr-tx_buf);
	ret = ts_sw_core_tx_api(client.port_id, tx_buf, ptr-tx_buf, client.vlan_id, (client.vlan_id>>12)&0x0F, 0);
	print_debug("tx packet complete,port_id=%d,ret=%d", client.port_id, ret);

cleanup:
	if (relay_msg.data != NULL)
		data_string_forget(&relay_msg, MDL);
	if (if_id.data != NULL)
		data_string_forget(&if_id, MDL);
}

/*
 * Called by the dispatch packet handler with a decoded packet.
 */
void
dhcpv6(struct packet *packet) {
	struct stream_list *dp;

	/* Try all relay-replies downwards. */
	if (packet->dhcpv6_msg_type == DHCPV6_RELAY_REPL) {
		process_down6(packet);
		return;
	}
	/* Others are candidates to go up if they come from down. */
	#if 0
	for (dp = downstreams; dp; dp = dp->next) {
		if (packet->interface != dp->ifp)
			continue;
		process_up6(packet, dp);
		return;
	}
	//#else
	
	
	/* Relay-forward could work from an unknown interface. */
	if (packet->dhcpv6_msg_type == DHCPV6_RELAY_FORW) {
		process_up6(packet, NULL);
		return;
	}
	#endif
	process_up6(packet);

	//print_debug("Can't process packet from interface '%s'.",
	//	 packet->interface ? packet->interface->name : "(nill)");
}
#endif

/* Stub routines needed for linking with DHCP libraries. */
void
bootp(struct packet *packet) {
	return;
}

void
dhcp(struct packet *packet) {
	return;
}

#if defined(DHCPv6) && defined(DHCP4o6)
isc_result_t dhcpv4o6_handler(omapi_object_t *h)
{
	return ISC_R_NOTIMPLEMENTED;
}
#endif

void
classify(struct packet *p, struct class *c) {
	return;
}

int
check_collection(struct packet *p, struct lease *l, struct collection *c) {
	return 0;
}

isc_result_t
find_class(struct class **class, const char *c1, const char *c2, int i) {
	return ISC_R_NOTFOUND;
}

int
parse_allow_deny(struct option_cache **oc, struct parse *p, int i) {
	return 0;
}

isc_result_t
dhcp_set_control_state(control_object_state_t oldstate,
		       control_object_state_t newstate) {
	char buf = 0;

	if (newstate != server_shutdown)
		return ISC_R_SUCCESS;

	if (no_pid_file == ISC_FALSE)
		(void) unlink(path_dhcrelay_pid);

	if (!no_daemon && dfd[0] != -1 && dfd[1] != -1) {
		IGNORE_RET(write(dfd[1], &buf, 1));
		(void) close(dfd[1]);
		dfd[0] = dfd[1] = -1;
	}
	exit(0);
}

/*!
 *
 * \brief Allocate an interface as requested with a given set of flags
 *
 * The requested interface is allocated, its flags field is set to
 * INTERFACE_REQUESTED OR'd with the given flags,  and then added to
 * the list of interfaces.
 *
 * \param name - name of the requested interface
 * \param flags - additional flags for the interface
 *
 * \return Nothing
 */
void request_v4_interface(const char* name, int flags) {
        struct interface_info *tmp = NULL;
        int len = strlen(name);
        isc_result_t status;

        if (len >= sizeof(tmp->name)) {
                log_fatal("%s: interface name too long (is %d)", name, len);
        }

        status = interface_allocate(&tmp, MDL);
        if (status != ISC_R_SUCCESS) {
                log_fatal("%s: interface_allocate: %s", name,
                          isc_result_totext(status));
        }

	log_debug("Requesting: %s as upstream: %c downstream: %c", name,
		  (flags & INTERFACE_UPSTREAM ? 'Y' : 'N'),
		  (flags & INTERFACE_DOWNSTREAM ? 'Y' : 'N'));

        strncpy(tmp->name, name, len);
        interface_snorf(tmp, (INTERFACE_REQUESTED | flags));
        interface_dereference(&tmp, MDL);
}

int ts_send_ds_packet6(unsigned char * raw, size_t len, struct sockaddr_in6 *to)
{
	struct msghdr m;
	struct iovec v;
	struct sockaddr_in6 dst;
	struct sockaddr_in6 local_addr={0};
	int result;
	struct in6_pktinfo *pktinfo;
	struct cmsghdr *cmsg;
	unsigned int ifindex;

	char ipbuf[40]={0}, tobuf[40]={0};
	inet_pton(AF_INET6, "2001:470:1f1b:5b3::100", (void *)&local_addr.sin6_addr);
	
	/*
	 * If necessary allocate space for the control message header.
	 * The space is common between send and receive.
	 */

	if (control_buf == NULL) {
		allocate_cmsg_cbuf();
		if (control_buf == NULL) {
			print_err("send_packet6: unable to allocate cmsg header");
			return(ENOMEM);
		}
	}
	memset(control_buf, 0, control_buf_len);

	/*
	 * Initialize our message header structure.
	 */
	memset(&m, 0, sizeof(m));

	/*
	 * Set the target address we're sending to.
	 * Enforce the scope ID for bogus BSDs.
	 */
	memcpy(&dst, to, sizeof(dst));
	m.msg_name = &dst;
	m.msg_namelen = sizeof(dst);
	ifindex = if_nametoindex("eth1.100");
	//if (no_global_v6_socket)
	dst.sin6_scope_id = ifindex;

	/*
	 * Set the data buffer we're sending. (Using this wacky 
	 * "scatter-gather" stuff... we only have a single chunk 
	 * of data to send, so we declare a single vector entry.)
	 */
	v.iov_base = (char *)raw;
	v.iov_len = len;
	m.msg_iov = &v;
	m.msg_iovlen = 1;
	//debug_print_array(raw, len);
	/*
	 * Setting the interface is a bit more involved.
	 * 
	 * We have to create a "control message", and set that to 
	 * define the IPv6 packet information. We could set the
	 * source address if we wanted, but we can safely let the
	 * kernel decide what that should be. 
	 */
	m.msg_control = control_buf;
	m.msg_controllen = control_buf_len;
	cmsg = CMSG_FIRSTHDR(&m);
	INSIST(cmsg != NULL);
	cmsg->cmsg_level = IPPROTO_IPV6;
	cmsg->cmsg_type = IPV6_PKTINFO;
	cmsg->cmsg_len = CMSG_LEN(sizeof(*pktinfo));
	pktinfo = (struct in6_pktinfo *)CMSG_DATA(cmsg);
	memset(pktinfo, 0, sizeof(*pktinfo));
	//pktinfo->ipi6_addr = local_address6;
	pktinfo->ipi6_addr = local_addr.sin6_addr;
	pktinfo->ipi6_ifindex = ifindex;
	//debug_print_array(control_buf, control_buf_len);
	result = sendmsg(g_relay6_sock, &m, 0);
	if (result < 0) {
		log_error("send_packet6: %m");
	}
	printf("Send %d byte(s) success,msg_len=%lu, ctr_len=%lu, from %s to %s\n\n",result,len,control_buf_len,
		inet_ntop(AF_INET6, (void*)&local_addr.sin6_addr, ipbuf, sizeof(ipbuf)), inet_ntop(AF_INET6, (void*)&to->sin6_addr, tobuf, sizeof(tobuf)));
	return result;
}


void ts_do_packet6(const char *packet, int len, int from_port, const struct iaddr from)
{
	unsigned char msg_type;
	const struct dhcpv6_packet *msg;
	const struct dhcpv6_relay_packet *relay;
	struct iaddr from_addr;

	memcpy(&from_addr, &from, sizeof(from));
	
        print_debug("==========>");	
	struct packet *decoded_packet;

	if (!packet6_len_okay(packet, len)) {
		print_debug("do_packet6: "
			 "short packet from %s port %d, len %d, dropped",
			 piaddr(from_addr), from_port, len);
		return;
	}

	decoded_packet = NULL;
	if (!packet_allocate(&decoded_packet, MDL)) {
		print_err("do_packet6: no memory for incoming packet.");
		return;
	}

	if (!option_state_allocate(&decoded_packet->options, MDL)) {
		print_err("do_packet6: no memory for options.");
		packet_dereference(&decoded_packet, MDL);
		return;
	}

	/* IPv4 information, already set to 0 */
	/* decoded_packet->packet_type = 0; */
	/* memset(&decoded_packet->haddr, 0, sizeof(decoded_packet->haddr)); */
	/* decoded_packet->circuit_id = NULL; */
	/* decoded_packet->circuit_id_len = 0; */
	/* decoded_packet->remote_id = NULL; */
	/* decoded_packet->remote_id_len = 0; */
	decoded_packet->raw = (struct dhcp_packet *)packet;
	decoded_packet->packet_length = (unsigned)len;
	decoded_packet->client_port = from_port;
	decoded_packet->client_addr = from;
	//interface_reference(&decoded_packet->interface, interface, MDL);

	//decoded_packet->unicast = was_unicast;

	msg_type = packet[0];
	if ((msg_type == DHCPV6_RELAY_FORW) ||
	    (msg_type == DHCPV6_RELAY_REPL)) {
		int relaylen = (int)(offsetof(struct dhcpv6_relay_packet, options));
		relay = (const struct dhcpv6_relay_packet *)packet;
		decoded_packet->dhcpv6_msg_type = relay->msg_type;

		/* relay-specific data */
		decoded_packet->dhcpv6_hop_count = relay->hop_count;
		memcpy(&decoded_packet->dhcpv6_link_address,
		       relay->link_address, sizeof(relay->link_address));
		memcpy(&decoded_packet->dhcpv6_peer_address,
		       relay->peer_address, sizeof(relay->peer_address));

		if (!parse_option_buffer(decoded_packet->options,
					 relay->options, len - relaylen,
					 &dhcpv6_universe)) {
			/* no logging here, as parse_option_buffer() logs all
			   cases where it fails */
			packet_dereference(&decoded_packet, MDL);
			return;
		}
	} else {
		int msglen = (int)(offsetof(struct dhcpv6_packet, options));
		msg = (const struct dhcpv6_packet *)packet;
		decoded_packet->dhcpv6_msg_type = msg->msg_type;

		/* message-specific data */
		memcpy(decoded_packet->dhcpv6_transaction_id,
		       msg->transaction_id,
		       sizeof(decoded_packet->dhcpv6_transaction_id));

		if (!parse_option_buffer(decoded_packet->options,
					 msg->options, len - msglen,
					 &dhcpv6_universe)) {
			/* no logging here, as parse_option_buffer() logs all
			   cases where it fails */
			packet_dereference(&decoded_packet, MDL);
			return;
		}
	}

	dhcpv6(decoded_packet);

	packet_dereference(&decoded_packet, MDL);

}

ssize_t ts_receive_packet6(unsigned char *buf, size_t len, 
		struct sockaddr_in6 *from, struct in6_addr *to_addr,
		unsigned int *if_idx)
{
	struct msghdr m;
	struct iovec v;
	int result, count;
	struct cmsghdr *cmsg;
	struct in6_pktinfo *pktinfo;
	ts_dhcpv6_relay_client_entry *temp, *prev, *next;

	/*
	 * If necessary allocate space for the control message header.
	 * The space is common between send and receive.
	 */
	if (control_buf == NULL) {
		allocate_cmsg_cbuf();
		if (control_buf == NULL) {
			print_err("receive_packet6: unable to allocate cmsg "
				  "header");
			return(ENOMEM);
		}
	}
	memset(control_buf, 0, control_buf_len);

	/*
	 * Initialize our message header structure.
	 */
	memset(&m, 0, sizeof(m));

	/*
	 * Point so we can get the from address.
	 */
	m.msg_name = from;
	m.msg_namelen = sizeof(*from);

	/*
	 * Set the data buffer we're receiving. (Using this wacky 
	 * "scatter-gather" stuff... but we that doesn't really make
	 * sense for us, so we use a single vector entry.)
	 */
	v.iov_base = buf;
	v.iov_len = len;
	m.msg_iov = &v;
	m.msg_iovlen = 1;

	/*
	 * Getting the interface is a bit more involved.
	 *
	 * We set up some space for a "control message". We have 
	 * previously asked the kernel to give us packet 
	 * information (when we initialized the interface), so we
	 * should get the destination address from that.
	 */
	m.msg_control = control_buf;
	m.msg_controllen = control_buf_len;

	result = recvmsg(g_relay6_sock, &m, 0);	
	if (result >= 0) {
		/*
		 * If we did read successfully, then we need to loop
		 * through the control messages we received and 
		 * find the one with our destination address.
		 */
		cmsg = CMSG_FIRSTHDR(&m);
		while (cmsg != NULL) {
			//print_debug("cmsg_level=%d,cmsg_type=%d level=%d,type=%d",cmsg->cmsg_level,cmsg->cmsg_type,IPPROTO_IPV6,IPV6_PKTINFO);
			if ((cmsg->cmsg_level == IPPROTO_IPV6) && 
			    (cmsg->cmsg_type == IPV6_PKTINFO)) {
				pktinfo = (struct in6_pktinfo *)CMSG_DATA(cmsg);
				*to_addr = pktinfo->ipi6_addr;
				*if_idx = pktinfo->ipi6_ifindex;

				return (result);
			}
			cmsg = CMSG_NXTHDR(&m, cmsg);
		}

		/*
		 * We didn't find the necessary control message
		 * flag is as an error
		 */
		result = -1;
		errno = EIO;
	}else if(result == -1 && errno == EAGAIN){
		//print_debug("recvmsg result=%d,errno=%d,egain=%d,client_list=%p",result,errno,EAGAIN,g_relay6_client_list);
		//if(errno == EAGAIN){	//timeout: 3s
		//print_debug("Going to wait semaphore");
		semaphore_wait(&g_relay6_client_sem);
		
		if(g_relay6_client_list == NULL){
			//print_debug("client list is NULL");
			semaphore_post(&g_relay6_client_sem);
			return result;
		}
		count = 0;
		for(prev=g_relay6_client_list,next=prev->next; next; prev=prev->next,next=next->next){
			//print_debug("next=%p,mac=%x,timeout=%d", next, next->mac[3]<<16 | next->mac[4]<<8 | next->mac[5], next->timeout);
			if(next->timeout > 60){
				//print_debug("Going to free next(%p),timeout=%d", next, next->timeout);
				prev->next = next->next;
				free(next);
				next = prev->next;
			}else{
				next->timeout++;
				count++;
			}
		}	
		//print_debug("g_relay6_client_list=%p,mac=%x,timeout=%d", g_relay6_client_list, g_relay6_client_list->mac[3]<<16 | g_relay6_client_list->mac[4]<<8 | g_relay6_client_list->mac[5], g_relay6_client_list->timeout);
		if(g_relay6_client_list->timeout > 60){
			//print_debug("Going to free g_relay6_client_list(%p),timeout=%d", g_relay6_client_list, g_relay6_client_list->timeout);
			temp = g_relay6_client_list;
			g_relay6_client_list = g_relay6_client_list->next;
			free(temp);
			temp = NULL;
		}else{
			g_relay6_client_list->timeout++;
			count++;
		}

		//print_debug("timeout,client count=%d", count);

		semaphore_post(&g_relay6_client_sem);
		//}else{
		//	print_debug("recvmsg result=%d,errno=%d,egain=%d,client_list=%p",result,errno,EAGAIN,g_relay6_client_list);
		//}
	}

	return (result);
}

unsigned short ts_calc_ipv4_header_checksum(unsigned char * buf, int start, int end)
{
	int index;
	unsigned int checksum, tempsum;
	unsigned short temp, shValue;
	unsigned short realsum;

	for(checksum=0, index=start; index<end; index+=2){
		//temp = *((unsigned short*)(buf+index));
		//shValue = ntohs(temp);
		shValue = (buf[index]&0xFF)<<8 | (buf[index+1]&0xFF);
		checksum += shValue;
		//printf("index=%d,shValue=%04x,checksum=%x\n", index, shValue, checksum);
	}

	while(checksum > 0xFFFF){
		tempsum = (checksum >> 16) & 0xFFFF;
		checksum &= 0xFFFF;
		checksum += tempsum;
	}

	realsum = (unsigned short)checksum;

	realsum = ~realsum;
	if(realsum == 0){
		realsum = 0xFFFF;
	}
	//printf("checksum=%x,realsum=%04x\n", checksum, realsum);
	return realsum;
}

unsigned short ipv4_tcp_udp_checksum(struct iphdr * iph, const void * data, int length)
{
	struct {
		uint16_t length;
		uint16_t zero1;
		uint8_t zero2;
		uint8_t protocol;
	} pseudo;
	register uint32_t chksum = 0;

	pseudo.length = htons(length);
	pseudo.zero1 = 0;
	pseudo.zero2 = 0;
	pseudo.protocol = iph->protocol;

	/* IPv4 Source + Dest */
	chksum = inchksum(&iph->saddr, sizeof(iph->saddr) + sizeof(iph->daddr));
	chksum += inchksum(&pseudo, sizeof(pseudo));
	chksum += inchksum(data, length);

	/* Wrap in the carries to reduce chksum to 16 bits. */
	chksum = (chksum >> 16) + (chksum & 0xffff);
	chksum += (chksum >> 16);

	/* Take ones-complement and replace 0 with 0xFFFF. */
	chksum = (uint16_t) ~chksum;
	if (chksum == 0UL)
		chksum = 0xffffUL;
	return (uint16_t) chksum;
}

int ts_dhcpv4_send_pkt_to_onu(struct dhcp_packet *packet, unsigned int length, unsigned int from_port,	struct iaddr from)
{
	int ret;
	int ipheader_check_offset, ip_header_start, ip_header_end;
	unsigned char srcMac[6] = {0};
	unsigned char chkBuf[1500]={0};
	unsigned int intValue, intTemp;
	unsigned short checksum=0;
	unsigned short shValue, shTemp;	
	struct iphdr iph={0};
	struct in_addr tempIp={0};
	ts_dhcpv4_relay_client_entry client={0};
	ts_dhcpv4_relay_client_entry *temp, *prev, *next;
	
	unsigned char tx_buf[1000] = {0};
	unsigned char * ptr = tx_buf;
	
	memset(&client, 0, sizeof(client));
	semaphore_wait(&g_relay4_client_sem);
	
	if(g_relay4_client_list == NULL){
		print_debug("no client yet");
		semaphore_post(&g_relay4_client_sem);
		return;
	}
	//print_debug("11111111111111111111111");
	if(!memcmp(g_relay4_client_list->mac, &packet->chaddr, sizeof(g_relay4_client_list->mac))){
		memcpy(&client, g_relay4_client_list, sizeof(ts_dhcpv4_relay_client_entry));
		//print_debug("inner_vlan=%hu,vlan=%x,port=%hu", g_relay4_client_list->inner_vlan, g_relay4_client_list->vlan_id, g_relay4_client_list->port_id);
		if(g_relay4_client_list->refcount < 1){
			next = g_relay4_client_list->next;
			free(g_relay4_client_list);
			g_relay4_client_list = next;
		}else{
			g_relay4_client_list->refcount--;
		}
	}else{
		//unsigned char ipbuf[46]={0};
		//print_debug("srcip=%s,peer_addr=%s", piaddr(g_relay4_client_list->srcip), inet_ntop(AF_INET6, (const void *)&packet->dhcpv6_peer_address, ipbuf, sizeof(ipbuf)));
		for(prev=g_relay4_client_list,next=prev->next; next; prev=prev->next,next=prev->next){
			if(!memcmp(next->mac, &packet->chaddr, sizeof(g_relay4_client_list->mac))){
				memcpy(&client, next, sizeof(ts_dhcpv4_relay_client_entry));
				//print_debug("inner_vlan=%hu,vlan=%x,port=%hu", next->inner_vlan, next->vlan_id, next->port_id);
				if(next->refcount < 1){
					prev->next = next->next;
					free(next);
				}else{
					next->refcount--;
				}

				break;
			}
		}

		if(client.inner_vlan == 0){
			print_debug("not found that client");
			semaphore_post(&g_relay4_client_sem);
			return;
		}
	}	

	semaphore_post(&g_relay4_client_sem);
	//print_debug("22222222222222222222222");
	/* dest mac */
	memcpy(ptr, client.mac, sizeof(client.mac));
	ptr += sizeof(client.mac);
	
	/* src mac */
	sw_vlan_inband_virtual_if_mac_gen(srcMac);
	//18:60:24:7f:00:b1
	/**
	srcMac[0] = 0x18;
	srcMac[1] = 0x60;
	srcMac[2] = 0x24;
	srcMac[3] = 0x7f;
	srcMac[4] = 0x00;
	srcMac[5] = 0xb1;
	**/
	memcpy(ptr, srcMac, sizeof(srcMac));
	ptr += sizeof(srcMac);

	/* tpid 9200 --> gemport */
	shValue = htons(0x9200);
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	shValue = htons(client.inner_vlan);
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	/* tpid 8100 --> vlan */
	shValue = htons(0x8100);
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	shValue = htons(client.vlan_id);
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	//ip_header_start = ptr - tx_buf;

	/* type:IPv4 */
	shValue = htons(0x0800);
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	ip_header_start = ptr - tx_buf;
	
	/* version:4 header len:20 bytes */
	*ptr++ = 0x45;

	/* dscp */
	*ptr++ = 0x00;

	/* total length */
	shValue = htons(20 + 8 + length);	//header length + udp header + bootp length
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	/* identification */
	shValue = htons(g_ipv4_header_identification++);
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	/* flags */
	shValue = htons(0x4000);	//don't fragment
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	/* TTL, time to live */
	*ptr++ = 64;

	/* protocol */
	*ptr++ = 17;	//UDP	
	ipheader_check_offset = ptr - tx_buf;

	/* header checksum */	
	shValue = 0;
	memcpy(ptr, &shValue, sizeof(shValue));	
	ptr += sizeof(shValue);

	/* srcIP */
	memcpy(ptr, &g_relay4_server_entry.if_addr, sizeof(struct in_addr));
	ptr += sizeof(struct in_addr);

	/* dstIP */
	if(packet->flags & (0x1<<15)){		//broadcast
		inet_pton(AF_INET, "255.255.255.255", (void *)&tempIp);
		memcpy(ptr, &tempIp, sizeof(struct in_addr));
		ptr += sizeof(struct in_addr);		
	}else{		//unicast
		memcpy(ptr, &packet->yiaddr, sizeof(struct in_addr));
		ptr += sizeof(struct in_addr);
		tempIp = packet->yiaddr;
	}

	ip_header_end = ptr - tx_buf;
	//print_debug("33333333333333333333333");
	shValue = ts_calc_ipv4_header_checksum(tx_buf, ip_header_start, ip_header_end);
	checksum = htons(shValue);
	memcpy(tx_buf+ipheader_check_offset, &checksum, sizeof(shValue));	

	/* udp source port */
	shValue = htons(67);
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	/* udp dest port */
	shValue = htons(68);
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);

	/* length */
	shTemp = length+8;		//dhcp msg + udp header
	shValue = htons(shTemp);
	memcpy(ptr, &shValue, sizeof(shValue));
	ptr += sizeof(shValue);
	//print_debug("44444444444444444444444");
	/* udp checksum */	
	iph.protocol = IPPROTO_UDP;
	iph.saddr = g_relay4_server_entry.if_addr.s_addr;
	iph.daddr = tempIp.s_addr;
	memset(chkBuf, 0, sizeof(chkBuf));
	memcpy(chkBuf, ptr-(3*sizeof(shValue)), 3*sizeof(shValue));	//udp_header - checksum: 6 bytes
	memcpy(chkBuf+8, packet, length);
	checksum = ipv4_tcp_udp_checksum(&iph, chkBuf, length+8);
	memcpy(ptr, &checksum, sizeof(checksum));
	ptr += sizeof(checksum);
	//print_debug("55555555555555555555555");
	print_debug("transaction_id:0x%x", ntohl(packet->xid));

	/* dhcpv4 message */
	memcpy(ptr, packet, length);
	ptr += length;
	print_debug("Send the message to the downstream,checksum=0x%x,len=%d.", checksum, ptr-tx_buf);
	//debug_print_array(tx_buf, ptr-tx_buf);
	ret = ts_sw_core_tx_api(client.port_id, tx_buf, ptr-tx_buf, client.vlan_id, (client.vlan_id>>12)&0x0F, 0);
	print_debug("tx packet complete,port_id=%d,ret=%d", client.port_id, ret);
}

ssize_t ts_receive_packet (unsigned char *buf, size_t len, 
 		struct sockaddr_in *from, struct in_addr *to_addr, unsigned int *if_idx)
{
#if !(defined(IP_PKTINFO) && defined(IP_RECVPKTINFO) && defined(USE_V4_PKTINFO))
	SOCKLEN_T flen = sizeof *from;
#endif
	int result;
	int count;
	ts_dhcpv4_relay_client_entry *temp, *next, *prev;
	
	/*
	 * The normal Berkeley socket interface doesn't give us any way
	 * to know what hardware interface we received the message on,
	 * but we should at least make sure the structure is emptied.
	 */
	//memset(hfrom, 0, sizeof(*hfrom));

#ifdef IGNORE_HOSTUNREACH
	int retry = 0;
	do {
#endif

#if defined(IP_PKTINFO) && defined(IP_RECVPKTINFO) && defined(USE_V4_PKTINFO)
	struct msghdr m;
	struct iovec v;
	struct cmsghdr *cmsg;
	struct in_pktinfo *pktinfo;
	unsigned int ifindex;

	/*
	 * If necessary allocate space for the control message header.
	 * The space is common between send and receive.
	 */
	if (control_buf == NULL) {
		allocate_cmsg_cbuf();
		if (control_buf == NULL) {
			print_err("receive_packet: unable to allocate cmsg "
				  "header");
			return(ENOMEM);
		}
	}
	memset(control_buf, 0, control_buf_len);

	/*
	 * Initialize our message header structure.
	 */
	memset(&m, 0, sizeof(m));

	/*
	 * Point so we can get the from address.
	 */
	m.msg_name = from;
	m.msg_namelen = sizeof(*from);

	/*
	 * Set the data buffer we're receiving. (Using this wacky 
	 * "scatter-gather" stuff... but we that doesn't really make
	 * sense for us, so we use a single vector entry.)
	 */
	v.iov_base = buf;
	v.iov_len = len;
	m.msg_iov = &v;
	m.msg_iovlen = 1;

	/*
	 * Getting the interface is a bit more involved.
	 *
	 * We set up some space for a "control message". We have 
	 * previously asked the kernel to give us packet 
	 * information (when we initialized the interface), so we
	 * should get the interface index from that.
	 */
	m.msg_control = control_buf;
	m.msg_controllen = control_buf_len;

	result = recvmsg(g_relay4_sock, &m, 0);

	if (result >= 0) {
		/*
		 * If we did read successfully, then we need to loop
		 * through the control messages we received and 
		 * find the one with our inteface index.
		 */
		cmsg = CMSG_FIRSTHDR(&m);
		while (cmsg != NULL) {
			if ((cmsg->cmsg_level == IPPROTO_IP) && 
				(cmsg->cmsg_type == IP_PKTINFO)) {
				pktinfo = (struct in_pktinfo *)CMSG_DATA(cmsg);
				ifindex = pktinfo->ipi_ifindex;
				/*
				 * We pass the ifindex back to the caller 
				 * using the unused hfrom parameter avoiding
				 * interface changes between sockets and 
				 * the discover code.
				 */
				//memcpy(hfrom->hbuf, &ifindex, sizeof(ifindex));
				return (result);
			}
			cmsg = CMSG_NXTHDR(&m, cmsg);
		}

		/*
		 * We didn't find the necessary control message
		 * flag it as an error
		 */
		result = -1;
		errno = EIO;
	}
#else
		result = recvfrom(g_relay4_sock, (char *)buf, len, 0,
				  (struct sockaddr *)from, &flen);
#endif /* IP_PKTINFO ... */
#ifdef IGNORE_HOSTUNREACH
	} while (result < 0 &&
		 (errno == EHOSTUNREACH ||
		  errno == ECONNREFUSED) &&
		 retry++ < 10);
#endif

	if(result == -1 && errno == EAGAIN){
		//print_debug("recvmsg result=%d,errno=%d,egain=%d,client_list=%p",result,errno,EAGAIN,g_relay6_client_list);
		//if(errno == EAGAIN){	//timeout: 3s
		//print_debug("Going to wait semaphore");
		semaphore_wait(&g_relay4_client_sem);
		
		if(g_relay4_client_list == NULL){
			//print_debug("client list is NULL");
			semaphore_post(&g_relay4_client_sem);
			return result;
		}
		count = 0;
		for(prev=g_relay4_client_list,next=prev->next; next; prev=prev->next,next=next->next){
			//print_debug("next=%p,mac=%x,timeout=%d", next, next->mac[3]<<16 | next->mac[4]<<8 | next->mac[5], next->timeout);
			if(next->timeout > 60){
				//print_debug("Going to free next(%p),timeout=%d", next, next->timeout);
				prev->next = next->next;
				free(next);
				next = prev->next;
			}else{
				next->timeout++;
				count++;
			}
		}	
		//print_debug("g_relay6_client_list=%p,mac=%x,timeout=%d", g_relay6_client_list, g_relay6_client_list->mac[3]<<16 | g_relay6_client_list->mac[4]<<8 | g_relay6_client_list->mac[5], g_relay6_client_list->timeout);
		if(g_relay4_client_list->timeout > 60){
			//print_debug("Going to free g_relay6_client_list(%p),timeout=%d", g_relay6_client_list, g_relay6_client_list->timeout);
			temp = g_relay4_client_list;
			g_relay4_client_list = g_relay4_client_list->next;
			free(temp);
			temp = NULL;
		}else{
			g_relay4_client_list->timeout++;
			count++;
		}

		//print_debug("timeout,client count=%d", count);

		semaphore_post(&g_relay4_client_sem);
	}
	
	return (result);
}

void ts_do_relay4(struct dhcp_packet *packet, unsigned int length, 
	unsigned int from_port,	struct iaddr from, ts_dhcpv4_relay_client_entry * client_entry) {
	struct server_list *sp;
	struct sockaddr_in to;
	struct interface_info *out;
	struct hardware hto, *htop;
	unsigned char ipbuf[40]={0};
	int result;

	if (packet->hlen > sizeof packet->chaddr) {
		print_warn("Discarding packet with invalid hlen, received on interface.");
		return;
	}
	/**
	if (ip->address_count < 1 || ip->addresses == NULL) {
		log_info("Discarding packet received on %s interface that "
			 "has no IPv4 address assigned.", ip->name);
		return;
	}
	**/

	/* Find the interface that corresponds to the giaddr
	   in the packet. */
	if (packet->giaddr.s_addr) {
		print_debug("giaddr is %s", inet_ntop(AF_INET, (const void *)&packet->giaddr.s_addr, ipbuf, sizeof(ipbuf)));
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
	print_debug("packet.op=%hhu", packet->op);
	/* If it's a bootreply, forward it to the client. */
	if (packet->op == BOOTREPLY) {
		/**
		if (!(ip->flags & INTERFACE_UPSTREAM)) {
			log_debug("Dropping reply received on %s", ip->name);
			return;
		}
		**/
		if (!(packet->flags & htons(BOOTP_BROADCAST)) &&
			can_unicast_without_arp(out)) {
			to.sin_addr = packet->yiaddr;
			//to.sin_port = remote_port;
			to.sin_port = 68;

			/* and hardware address is not broadcast */
			htop = &hto;
		} else {
			to.sin_addr.s_addr = htonl(INADDR_BROADCAST);
			//to.sin_port = remote_port;
			to.sin_port = 68;

			/* hardware address is broadcast */
			htop = NULL;
		}
		to.sin_family = AF_INET;
#ifdef HAVE_SA_LEN
		to.sin_len = sizeof to;
#endif

		memcpy(&hto.hbuf[1], packet->chaddr, packet->hlen);
		hto.hbuf[0] = packet->htype;
		hto.hlen = packet->hlen + 1;

		/* Wipe out the agent relay options and, if possible, figure
		   out which interface to use based on the contents of the
		   option that we put on the request to which the server is
		   replying. */
		/**/
		//print_debug("client_entry=%p", client_entry);
		if(!client_entry)
			return;
		
		if (!(length =
			  strip_relay_agent_options(packet, length, client_entry)))
			return;
		/**/
		if (!out) {
			print_err("Packet to bogus giaddr %s.\n",
				  inet_ntoa(packet->giaddr));
			++bogus_giaddr_drops;
			return;
		}

		print_debug("Going to send packet to ONU");
		//debug_print_array(packet, length);
		ts_dhcpv4_send_pkt_to_onu(packet, length, from_port, from);
/**
		if (send_packet(out, NULL, packet, length, out->addresses[0],
				&to, htop) < 0) {
			++server_packet_errors;
		} else {
			print_debug("Forwarded BOOTREPLY for %s to %s",
				   print_hw_addr(packet->htype, packet->hlen,
						  packet->chaddr),
				   inet_ntoa(to.sin_addr));

			++server_packets_relayed;
		}
**/
		return;
	}

	/* If giaddr matches one of our addresses, ignore the packet -
	   we just sent it. */
	if (out)
		return;
	/**
	if (!(ip->flags & INTERFACE_DOWNSTREAM)) {
		log_debug("Dropping request received on %s", ip->name);
		return;
	}
	**/
	/* Add relay agent options if indicated.   If something goes wrong,
	 * drop the packet.  Note this may set packet->giaddr if RFC3527
	 * is enabled. */
	 /**/
	if(g_relay4_server_entry.option82_state){
		if (!(length = add_relay_agent_options(packet, length, client_entry)))
			return;
	}
	/**/
	/* If giaddr is not already set, Set it so the server can
	   figure out what net it's from and so that we can later
	   forward the response to the correct net.    If it's already
	   set, the response will be sent directly to the relay agent
	   that set giaddr, so we won't see it. */
	if (!packet->giaddr.s_addr){
		//packet->giaddr = ip->addresses[0];
		//inet_pton(AF_INET, "10.10.10.10", (void *)&packet->giaddr);
		packet->giaddr = g_relay4_server_entry.if_addr;
	}
	
	if (packet->hops < max_hop_count)
		packet->hops = packet->hops + 1;
	else
		return;

	/* Otherwise, it's a BOOTREQUEST, so forward it to all the
	   servers. */
	/**
	for (sp = servers; sp; sp = sp->next) {
		if (send_packet((fallback_interface
				 ? fallback_interface : interfaces),
				 NULL, packet, length, ip->addresses[0],
				 &sp->to, NULL) < 0) {
			++client_packet_errors;
		} else {
			log_debug("Forwarded BOOTREQUEST for %s to %s",
				   print_hw_addr(packet->htype, packet->hlen,
						  packet->chaddr),
				   inet_ntoa(sp->to.sin_addr));
			++client_packets_relayed;
		}
	}
	**/
	print_debug("Goning to send DHCPv4 packet,sockfd=%d", g_relay4_sock);
	to.sin_family = AF_INET;
	//to.sin_addr.s_addr = htonl(INADDR_BROADCAST);
	//to.sin_port = remote_port;
#if 0
	inet_pton(AF_INET, "10.10.10.160", (void *)&to.sin_addr);
//#else
	to.sin_addr.s_addr = htonl(INADDR_BROADCAST);
#endif
	to.sin_port = htons(67);	//upstream to server
	to.sin_addr = g_relay4_server_entry.server_addr;
        print_debug("server_addr[%s]\n", inet_ntoa(g_relay4_server_entry.server_addr));
	result = sendto (g_relay4_sock, (char *)packet, length, 0,
				 (struct sockaddr *)&to, sizeof(to));
	if (result < 0) {
		print_err("send_packet: %m");
		if (errno == ENETUNREACH)
			print_err("send_packet: please consult README file%s",
				   " regarding broadcast address.");
	}else{
		print_debug("send %d bytes success", result);
	}
}


unsigned int ts_do_l2_relay_to_server(unsigned char *dhcpv4_data, unsigned int length,
ts_dhcpv4_relay_client_entry * client_entry) {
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
    
    total_len = length - 4;//4:check sum;
    ts_pkt_del_gem(dhcpv4_data, &total_len);
    print_debug("ts_pkt_del_gem total_len  = %d", total_len);

    iph = dhcpv4_data + 14 + 4;//4:vlan field
    udph = (unsigned char*)iph + 20;
    dhcp = (unsigned char*)udph + 8;
    
    if (dhcp->hlen > sizeof dhcp->chaddr) {
        print_warn("Discarding packet with invalid hlen, received on interface.");
        return;
    }
    /**
    if (ip->address_count < 1 || ip->addresses == NULL) {
        log_info("Discarding packet received on %s interface that "
             "has no IPv4 address assigned.", ip->name);
        return;
    }
    **/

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
    

    /* If giaddr matches one of our addresses, ignore the packet -
       we just sent it. */
#if 0
    if (out)
        return;
#endif
    /**
    if (!(ip->flags & INTERFACE_DOWNSTREAM)) {
        log_debug("Dropping request received on %s", ip->name);
        return;
    }
    **/
    /* Add relay agent options if indicated.   If something goes wrong,
     * drop the packet.  Note this may set packet->giaddr if RFC3527
     * is enabled. */
     /**/
#if 0
    if(g_relay4_server_entry.option82_state){
        if (!(length = add_relay_agent_options(packet, length, client_entry)))
            return;
    }
#endif
    /**/
#if 0
    /* If giaddr is not already set, Set it so the server can
       figure out what net it's from and so that we can later
       forward the response to the correct net.    If it's already
       set, the response will be sent directly to the relay agent
       that set giaddr, so we won't see it. */
    if (!packet->giaddr.s_addr){
        //packet->giaddr = ip->addresses[0];
        //inet_pton(AF_INET, "10.10.10.10", (void *)&packet->giaddr);
        packet->giaddr = g_relay4_server_entry.if_addr;
    }
#endif

    /*should add hops in l2 relay mode?*/
    if (dhcp->hops < max_hop_count)
        dhcp->hops = dhcp->hops + 1;
    else
        return;

    /* Otherwise, it's a BOOTREQUEST, so forward it to all the
       servers. */
    /**
    for (sp = servers; sp; sp = sp->next) {
        if (send_packet((fallback_interface
                 ? fallback_interface : interfaces),
                 NULL, packet, length, ip->addresses[0],
                 &sp->to, NULL) < 0) {
            ++client_packet_errors;
        } else {
            log_debug("Forwarded BOOTREQUEST for %s to %s",
                   print_hw_addr(packet->htype, packet->hlen,
                          packet->chaddr),
                   inet_ntoa(sp->to.sin_addr));
            ++client_packets_relayed;
        }
    }
    **/    
    

    if(g_relay4_server_entry.option82_state){
        dhcp4_len = htons(udph->len) - 8;//8:udp header
        print_debug("dhcp4_len = %d",dhcp4_len);
        
        if (!(dhcp4_len2 = add_relay_agent_options(dhcp, dhcp4_len, client_entry)))
            return;
        
        len_added = dhcp4_len2 - dhcp4_len;
        print_debug("len_added  = %d", len_added);     
    
        /*modify iph len and udp len*/
        //iph->tot_len = iph->tot_len + len_added;
        iph->tot_len = htons(htons(iph->tot_len) + len_added);
        udph->len = htons(htons(udph->len) + len_added);

        /*modify checksum */
        iph->check = 0x0000;
        iph->check = htons(ts_calc_ipv4_header_checksum((unsigned char *) iph, 0,20));

        udph->check = 0x0000;
        udph->check = ipv4_tcp_udp_checksum(iph, udph, htons(udph->len));            

        total_len = total_len+len_added;        
    } 

    //if(g_relay4_server_entry.portid < )

    portid = g_relay4_server_entry.portid;
    print_debug("Goning to send DHCPv4 packet to Server at port %d",portid);
    int deletetag;

    if(!ts_port_is_vlan_member(portid, client_entry->vlan_id))
    {
        print_err("port %d is not in vlan %d",portid, client_entry->vlan_id);
        return -1;
    }

    
    if(ts_port_is_vlan_untag(portid, client_entry->vlan_id))
        deletetag = 1;
    else
        deletetag = 0;
    
    phy_port = if_panel_to_sw(portid);
    result = ts_sw_core_tx_api(phy_port, dhcpv4_data, total_len, client_entry->vlan_id, 0, deletetag);
    
    print_debug("tx packet complete,port_id=%d,phy_port=%d,vlan_id=%d, deletetag=%d, ret=%d", 
                portid,phy_port,client_entry->vlan_id, deletetag, result);           
         

    
#if 0
    if (result < 0) {
        print_err("send_packet: %m");
        if (errno == ENETUNREACH)
            print_err("send_packet: please consult README file%s",
                   " regarding broadcast address.");
    }else{
        print_debug("send %d bytes success", result);
    }
#endif

}

unsigned int ts_do_l2_relay_to_client(unsigned char *dhcpv4_data, unsigned int length,
ts_dhcpv4_relay_client_entry * client_entry) {
    struct server_list *sp;
    struct sockaddr_in to;
    struct interface_info *out;
    struct hardware hto, *htop;
    unsigned char ipbuf[40]={0};
    unsigned char sendbuf[1500]={0};
    int result;
    int len_added;
    unsigned int dhcp4_len,dhcp4_len2;
    unsigned int total_len;
    unsigned short iph_checksum, udph_checksum;
	ts_dhcpv4_relay_client_entry client={0};
	ts_dhcpv4_relay_client_entry *temp, *prev, *next;
    struct dhcp_packet *dhcp;
    struct iphdr *iph;
    struct udphdr *udph;
    int portid,phy_port;
    
    
    total_len = length - 4;//4:check sum;

    iph = dhcpv4_data + 14 + 4;//4:vlan field
    udph = (unsigned char*)iph + 20;
    dhcp = (unsigned char*)udph + 8;
    
    memset(&client, 0, sizeof(client));
    semaphore_wait(&g_relay4_client_sem);
    
    if(g_relay4_client_list == NULL){
        print_debug("no client yet");
        semaphore_post(&g_relay4_client_sem);
        return;
    }
    //print_debug("11111111111111111111111");
    if(!memcmp(g_relay4_client_list->mac, &dhcp->chaddr, sizeof(g_relay4_client_list->mac))){
        memcpy(&client, g_relay4_client_list, sizeof(ts_dhcpv4_relay_client_entry));
        //print_debug("inner_vlan=%hu,vlan=%x,port=%hu", g_relay4_client_list->inner_vlan, g_relay4_client_list->vlan_id, g_relay4_client_list->port_id);
        if(g_relay4_client_list->refcount < 1){
            next = g_relay4_client_list->next;
            free(g_relay4_client_list);
            g_relay4_client_list = next;
        }else{
            g_relay4_client_list->refcount--;
        }
    }else{
        //unsigned char ipbuf[46]={0};
        //print_debug("srcip=%s,peer_addr=%s", piaddr(g_relay4_client_list->srcip), inet_ntop(AF_INET6, (const void *)&packet->dhcpv6_peer_address, ipbuf, sizeof(ipbuf)));
        for(prev=g_relay4_client_list,next=prev->next; next; prev=prev->next,next=prev->next){
            if(!memcmp(next->mac, &dhcp->chaddr, sizeof(g_relay4_client_list->mac))){
                memcpy(&client, next, sizeof(ts_dhcpv4_relay_client_entry));
                //print_debug("inner_vlan=%hu,vlan=%x,port=%hu", next->inner_vlan, next->vlan_id, next->port_id);
                if(next->refcount < 1){
                    prev->next = next->next;
                    free(next);
                }else{
                    next->refcount--;
                }

                break;
            }
        }

        if(client.inner_vlan == 0){
            print_debug("not found that client");
            semaphore_post(&g_relay4_client_sem);
            return;
        }
    }   

    semaphore_post(&g_relay4_client_sem);

    
    /* If it's a bootreply, forward it to the client. */
    print_debug("dhcp.op=%hhu", dhcp->op);
    if (dhcp->op != BOOTREPLY) {
        print_warn("not bootreply, discard!.");
        return;
    }  

    if(g_relay4_server_entry.option82_state){
        dhcp4_len = htons(udph->len) - 8;//8:udp header
        print_debug("dhcp4_len = %d",dhcp4_len);
        
        if (!(dhcp4_len2 = strip_relay_agent_options(dhcp, dhcp4_len, &client)))
            return;
        
        len_added = dhcp4_len - dhcp4_len2;
        print_debug("len_added  = %d", len_added);     
    
        /*modify iph len and udp len*/
        //iph->tot_len = iph->tot_len + len_added;
        iph->tot_len = htons(htons(iph->tot_len) - len_added);
        udph->len = htons(htons(udph->len) - len_added);

        /*modify checksum */
        iph->check = 0x0000;
        iph->check = htons(ts_calc_ipv4_header_checksum((unsigned char *) iph, 0,20));

        udph->check = 0x0000;
        udph->check = ipv4_tcp_udp_checksum(iph, udph, htons(udph->len));            

        total_len = total_len-len_added;        
    } 

    //if(g_relay4_server_entry.portid < )

    ts_pkt_add_gem(dhcpv4_data, &total_len, sendbuf);
   
    result = ts_sw_core_tx_api(client.port_id, sendbuf, total_len, client.vlan_id, 0, 0);
    
    print_debug("tx packet complete,phy_port=%d,vlan_id=%d, deletetag=%d, ret=%d", 
                client.port_id, client.vlan_id, 0, result);

}



