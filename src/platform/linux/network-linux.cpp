/*
  RPCEmu - An Acorn system emulator

  Copyright (C) 2005-2010 Sarah Walker

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 */

/* RPCemu networking */

#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <arpa/inet.h>
#include <fcntl.h>
#include <grp.h>
#include <linux/if_tun.h>
#include <linux/sockios.h>
#include <net/if.h>
#include <netinet/in.h>
#include <pwd.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

#include "mem.h"
#include "network.h"
#include "podules.h"
#include "rpcemu.h"

#define HEADERLEN 18

// The opened tunnel device
static int tunfd = -1;

// Pointer to a word in RMA, used as the IRQ status register
static uint32_t irqstatus;

// Max packet is 1500 bytes plus headers
static uint8_t buffer[1522];

/**
 * Given a system username, lookup their uid and gid
 *
 * @param user username
 * @param uid
 * @param gid
 * @return 0 on failure (username not found), 1 otherwise
 */
static int nametouidgid(const char *user, uid_t *uid, gid_t *gid)
{
    const struct passwd *pw = getpwnam(user);

    if (pw != NULL)
    {
        *uid = pw->pw_uid;
        if (gid != NULL)
        {
            *gid = pw->pw_gid;
        }
        return 1;
    }
    return 0;
}

static int dropprivileges(uid_t uid, gid_t gid)
{
    if (setgid(gid) != 0 || setuid(uid) != 0)
    {
        return -1;
    }
    return 0;
}

/**
 * Open and configure the tunnel device
 */
static int tun_alloc(void)
{
    struct ifreq ifr;
    struct sockaddr_in *addr;
    int fd;
    int sd;

    assert(configuration.network_type == NetworkType::EthernetBridging || configuration.network_type == NetworkType::IPTunnelling);

    if (configuration.network_type == NetworkType::IPTunnelling && strlen(configuration.ip_address) > 0)
    {
        error("IP address not configured");
        return -1;
    }

    if (configuration.network_type == NetworkType::EthernetBridging && strlen(configuration.bridge_name) > 0)
    {
        error("Network bridge name not configured");
        return -1;
    }

    if ((fd = open("/dev/net/tun", O_RDWR)) < 0)
    {
        error("Error opening /dev/net/tun device: %s", strerror(errno));
        return -1;
    }

    memset(&ifr, 0, sizeof(ifr));
    ifr.ifr_flags = IFF_TAP;

    if (ioctl(fd, TUNSETIFF, &ifr) < 0)
    {
        error("Error setting TAP on tunnel device: %s", strerror(errno));
        return -1;
    }

    ioctl(fd, TUNSETNOCSUM, 1);

    if ((sd = socket(PF_INET, SOCK_DGRAM, 0)) == -1)
    {
        error("Error getting socket: %s", strerror(errno));
        return -1;
    }

    if (configuration.network_type == NetworkType::IPTunnelling)
    {
        addr = (struct sockaddr_in *) (&ifr.ifr_addr);
        addr->sin_family = AF_INET;
        addr->sin_port = 0;
        inet_aton(configuration.ip_address, &(addr->sin_addr));
        if (ioctl(sd, SIOCSIFADDR, &ifr) == -1)
        {
            error("Error assigning %s addr: %s", ifr.ifr_name, strerror(errno));
            return -1;
        }
    }
    else if (configuration.network_type == NetworkType::EthernetBridging)
    {
        struct ifreq brifr;

        if (ioctl(sd, SIOCGIFINDEX, &ifr) == -1)
        {
            error("Error interface index for %s: %s", ifr.ifr_name, strerror(errno));
            return -1;
        }
        strncpy(brifr.ifr_name, configuration.bridge_name, IFNAMSIZ);
        brifr.ifr_name[IFNAMSIZ - 1] = '\0';
        brifr.ifr_ifindex = ifr.ifr_ifindex;
        if (ioctl(sd, SIOCBRADDIF, &brifr) == -1)
        {
            error("Error adding %s to bridge: %s", ifr.ifr_name, strerror(errno));
            return -1;
        }
    }

    // Get the current flags
    if (ioctl(sd, SIOCGIFFLAGS, &ifr) == -1)
    {
        error("Error getting %s flags: %s", ifr.ifr_name, strerror(errno));
        return -1;
    }

    // Turn on the UP flag
    ifr.ifr_flags |= IFF_UP;
    if (ioctl(sd, SIOCSIFFLAGS, &ifr) == -1)
    {
        error("Error setting %s flags: %s", ifr.ifr_name, strerror(errno));
        return -1;
    }

    if (strlen(configuration.mac_address) > 0)
    {
        // Parse supplied MAC address
        if (!network_macaddress_parse(configuration.mac_address, network_hwaddr))
        {
            error("Unable to parse '%s' as a MAC address", configuration.mac_address);
            return -1;
        }
    }
    else
    {
        // Get the hardware address
        if (ioctl(sd, SIOCGIFHWADDR, &ifr) == -1)
        {
            error("Error getting %s hardware address: %s", ifr.ifr_name, strerror(errno));
            return -1;
        }

        // Calculate the emulated hardware address
        network_hwaddr[0] = 0x02;
        network_hwaddr[1] = 0x00;
        network_hwaddr[2] = 0xa4;
        network_hwaddr[3] = ifr.ifr_hwaddr.sa_data[3];
        network_hwaddr[4] = ifr.ifr_hwaddr.sa_data[4];
        network_hwaddr[5] = ifr.ifr_hwaddr.sa_data[5];
    }

    close(sd);

    if (fcntl(fd, F_SETFL, O_NONBLOCK) == -1)
    {
        error("Error setting %s non-blocking: %s", ifr.ifr_name, strerror(errno));
        return -1;
    }

    return fd;
}

/**
 * Transmit data to the network
 *
 * @param errbuf    Address of buffer to return error string
 * @param mbufs     Address of mbuf chain containing data to send
 * @param dest      Address of destination MAC address
 * @param src       Address of source MAC address, or 0 to use default
 * @param frametype EtherType of frame
 *
 * @return errbuf on error, else zero
 */
uint32_t network_plt_tx(uint32_t errbuf, uint32_t mbufs, uint32_t dest, uint32_t src, uint32_t frametype)
{
    uint8_t *buf = buffer;
    struct ro_mbuf_part txb;
    size_t packet_length;
    int ret;
    int i;

    if (tunfd == -1)
    {
        strcpyfromhost(errbuf, "RPCEmu: Networking not available");
        return errbuf;
    }

    /* Ethernet packet is
       4 bytes preamble
       6 bytes destination MAC address
       6 bytes source MAC address
       2 bytes frame type (Ethernet II) or length (IEEE 802.3)
       up to 1500 bytes payload
    */

    for (i = 0; i < 4; i++)
    {
        *buf++ = 0;
    }

    memcpytohost(buf, dest, 6);
    buf += 6;

    if (src != 0)
    {
        memcpytohost(buf, src, 6);
    }
    else
    {
        memcpy(buf, network_hwaddr, 6);
    }
    buf += 6;

    *buf++ = (uint8_t) (frametype >> 8);
    *buf++ = (uint8_t) frametype;

    packet_length = HEADERLEN;

    // Copy the mbuf chain as the payload
    while (mbufs != 0)
    {
        memcpytohost(&txb, mbufs, sizeof(txb));
        packet_length += txb.m_len;
        if (packet_length > sizeof(buffer))
        {
            strcpyfromhost(errbuf, "RPCEmu: Packet too large to send");
            return errbuf;
        }
        memcpytohost(buf, mbufs + txb.m_off, txb.m_len);
        buf += txb.m_len;
        mbufs = txb.m_next;
    }

    do
    {
        ret = write(tunfd, buffer, packet_length);
    } while ((ret == -1) && (errno == EAGAIN));
    if (ret == -1)
    {
        strcpyfromhost(errbuf, strerror(errno));
        return errbuf;
    }

    return 0;
}

/**
 * Receive data from the network
 *
 * @param errbuf     Address of buffer to return error string
 * @param mbuf       Address of mbuf to hold received payload
 * @param rxhdr      Address of mbuf to hold received header
 * @param data_avail Address of flag to return indication of data available
 *
 * @return errbuf on error, else zero
 */
uint32_t network_plt_rx(uint32_t errbuf, uint32_t mbuf, uint32_t rxhdr, uint32_t *data_avail)
{
    struct ro_mbuf_part rxb;
    struct rx_hdr hdr;
    int packet_length;

    *data_avail = 0;

    if (tunfd == -1)
    {
        // Networking not available
        return errbuf;
    }

    memset(&hdr, 0, sizeof(hdr));

    packet_length = read(tunfd, buffer, sizeof(buffer));
    if (packet_length == -1)
    {
        if (errno == EAGAIN)
        {
            // No data
            return 0;
        }
        // Other receive error
        return errbuf;
    }

    if (mbuf != 0 && packet_length > HEADERLEN)
    {
        const uint8_t *payload = buffer + HEADERLEN;

        // Fill in received header structure
        memcpy(hdr.rx_dst_addr, buffer + 4, 6);
        memcpy(hdr.rx_src_addr, buffer + 10, 6);
        hdr.rx_frame_type = (buffer[16] << 8) | buffer[17];
        hdr.rx_error_level = 0;
        memcpyfromhost(rxhdr, &hdr, sizeof(hdr));

        packet_length -= HEADERLEN;

        memcpytohost(&rxb, mbuf, sizeof(rxb));

        if ((size_t) packet_length > rxb.m_inilen)
        {
            // Mbuf too small for received packet
            return errbuf;
        }

        // Copy payload in to the mbuf
        rxb.m_off = rxb.m_inioff;
        memcpyfromhost(mbuf + rxb.m_off, payload, packet_length);
        rxb.m_len = packet_length;
        memcpyfromhost(mbuf, &rxb, sizeof(rxb));

        *data_avail = 1;
    }

    return 0;
}

static void sig_io(int sig)
{
    NOT_USED(sig);

    network_irq_raise();
}

/**
 * @param address
 */
void network_plt_setirqstatus(uint32_t address)
{
    struct sigaction sa;
    int flags;

    memset(&sa, 0, sizeof(sa));

    if ((flags = fcntl(tunfd, F_GETFL)) == -1)
    {
        error("Error getting flags for network device: %s", strerror(errno));
        return;
    }

    if (irqstatus != 0)
    {
        if (fcntl(tunfd, F_SETFL, flags & ~O_ASYNC) == -1)
        {
            error("Error disabling SIGIO for network device: %s", strerror(errno));
            return;
        }

        sa.sa_handler = SIG_DFL;

        if (sigaction(SIGIO, &sa, NULL) == -1)
        {
            error("Error uninstalling SIGIO handler: %s", strerror(errno));
            return;
        }
    }

    irqstatus = address;

    if (irqstatus != 0)
    {
        sa.sa_handler = sig_io;

        if (sigaction(SIGIO, &sa, NULL) == -1)
        {
            error("Error installing SIGIO handler: %s", strerror(errno));
            return;
        }

        if (fcntl(tunfd, F_SETFL, flags | O_ASYNC) == -1)
        {
            error("Error enabling SIGIO for network device: %s", strerror(errno));
            return;
        }
    }
}

int network_plt_init(void)
{
    tunfd = tun_alloc();

    /* After attempting to configure the network we no longer need root
       privileges, so drop them and refuse to carry on if we can't */

    /* At the moment we only support extended privilege gain via the setuid
       on the binary or running rpcemu with the sudo command, this should check
       for both of them */
    if (getuid() == 0 || geteuid() == 0)
    { /* Running as root */
        const char *user = configuration.user_name;
        uid_t uid = 0;
        gid_t gid = 0;

        /* Use configured username if available, otherwise see if
           we are running from a sudo command */
        if (user == NULL)
        {
            user = getenv("SUDO_USER");
        }

        if (user == NULL)
        {
            fatal("No username available to return to non privileged mode, "
                  "refusing to continue running as root");
        }

        if (!nametouidgid(user, &uid, &gid))
        {
            fatal("Could not find username '%s' on the system, or error", user);
        }

        if (dropprivileges(uid, gid) < 0)
        {
            fatal("Error dropping privileges: %s", strerror(errno));
        }

        rpclog("Networking: Dropping runtime privileges back to '%s'\n", user);
    }

    if (tunfd != -1)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

/**
 * Shutdown any running network components.
 *
 * Called on program shutdown and program reset after
 * configuration has changed.
 */
void network_plt_reset(void)
{
    if (tunfd != -1)
    {
        close(tunfd);
        tunfd = -1;
    }
}
