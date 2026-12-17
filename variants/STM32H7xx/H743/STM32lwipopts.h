#ifndef _OPENPLC_STM32LWIPOPTS_H_
#define _OPENPLC_STM32LWIPOPTS_H_

#include "lwipopts_default.h"

#undef NO_SYS
#define NO_SYS 1

#undef LWIP_DHCP
#define LWIP_DHCP 1

#undef LWIP_DNS
#define LWIP_DNS 1

#undef LWIP_UDP
#define LWIP_UDP 1

#undef MEM_SIZE
#define MEM_SIZE 131048

/* Match Cube H7 no-RTOS profile.
 * 0x30000000 is the base of RAM_D2 and the start of the 128K MPU region that
 * marks the heap non-cacheable; the ETH descriptors and the RX pool follow at
 * 0x30020000. See the .lwip_sec block in ldscript.ld for the full layout and
 * why the heap has to come first. MEM_SIZE 131048 + lwIP's two 12-byte sentinel
 * headers is exactly 128K, so this fills the region and must not be raised on
 * its own. */
#undef LWIP_RAM_HEAP_POINTER
#define LWIP_RAM_HEAP_POINTER 0x30000000

#undef LWIP_SUPPORT_CUSTOM_PBUF
#define LWIP_SUPPORT_CUSTOM_PBUF 1

#undef LWIP_ETHERNET
#define LWIP_ETHERNET 1

/* TCP at full 100 Mbit/s, the bootloader's and the fixture firmware's values
 * (OpenPLC_BootLoader LWIP/Target/lwipopts.h, decision 254): a 44-segment
 * window and send buffer, which take nothing fixed -- they live in the 128K
 * heap above -- plus the segments and pbufs lwIP needs for them. Compared by
 * case P2 (OpenPLC_Test tools/check_mirror_sync.py). */
#undef TCP_MSS
#define TCP_MSS 1460

#undef TCP_WND
#define TCP_WND 64240

#undef TCP_SND_BUF
#define TCP_SND_BUF 64240

#undef TCP_SND_QUEUELEN
#define TCP_SND_QUEUELEN 88

#undef MEMP_NUM_TCP_SEG
#define MEMP_NUM_TCP_SEG 104

#undef MEMP_NUM_PBUF
#define MEMP_NUM_PBUF 64

#undef MEMP_NUM_TCP_PCB
#define MEMP_NUM_TCP_PCB 16

/* Out-of-order segments are kept, at most 8 pbufs per connection: without the
 * cap the segments queued after one loss can take every Rx pool buffer and the
 * missing one never arrives (decision 254). */
#undef TCP_QUEUE_OOSEQ
#define TCP_QUEUE_OOSEQ 1

#undef TCP_OOSEQ_MAX_PBUFS
#define TCP_OOSEQ_MAX_PBUFS 8

/* No PBUF_POOL: received frames go into ethernetif.c's own RX_POOL, and nothing
 * compiled here allocates from PBUF_POOL (only PPP, SLIP and 6LoWPAN would);
 * each of its buffers took ~1.5 KB of AXI SRAM for nothing (decision 254). */
#undef PBUF_POOL_SIZE
#define PBUF_POOL_SIZE 0

#undef LWIP_STATS
#define LWIP_STATS 0

/* Also the bootloader's: ICMP checksums made in software, as many listening
 * PCBs, no raw API (nothing here uses it; echo replies do not need it), no
 * DHCP host name. */
#undef CHECKSUM_GEN_ICMP
#define CHECKSUM_GEN_ICMP 1

#undef MEMP_NUM_TCP_PCB_LISTEN
#define MEMP_NUM_TCP_PCB_LISTEN 8

#undef LWIP_RAW
#define LWIP_RAW 0

#undef LWIP_NETIF_HOSTNAME
#define LWIP_NETIF_HOSTNAME 0

#undef PBUF_POOL_BUFSIZE
#define PBUF_POOL_BUFSIZE 1524

#undef MEMP_NUM_UDP_PCB
#define MEMP_NUM_UDP_PCB 16

#undef MEMP_NUM_SYS_TIMEOUT
#define MEMP_NUM_SYS_TIMEOUT 20

#undef ETHERNET_RMII_MODE_CONFIGURATION
#define ETHERNET_RMII_MODE_CONFIGURATION 1

/* ETH HAL v2 Rx buffer size for H7 new driver */
#undef ETH_RX_BUFFER_SIZE
#define ETH_RX_BUFFER_SIZE 1536

#undef LWIP_IGMP
#define LWIP_IGMP 1

#undef MEMP_NUM_IGMP_GROUP
#define MEMP_NUM_IGMP_GROUP 8

#undef LWIP_MULTICAST_TX_OPTIONS
#define LWIP_MULTICAST_TX_OPTIONS 1

#endif
