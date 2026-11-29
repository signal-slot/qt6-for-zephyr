// Stage 1 stand-in for Zephyr's POSIX network headers (WITH_NETWORK=1 in
// build-qt-zephyr-rpi4.sh).
//
// Stage 1 compiles Qt against the SDK's picolibc, which has no <sys/socket.h>,
// <netinet/in.h>, <netdb.h> and so on; Zephyr's own versions need the
// application's Kconfig and cannot be used there.  This header declares what
// QtNetwork needs with Zephyr v4.5.0's layouts and values (include/zephyr/net/
// net_ip.h, socket.h), so the objects Qt builds work with Zephyr's socket code
// in Stage 2.  The constants were taken mechanically from the real headers
// (preprocessed, CONFIG_NET_IPV4=y, CONFIG_NET_IPV6=y, no packet sockets); the
// structs were written by hand.  The struct layouts are checked on both sides
// (zephyr_net_shim_layout.h); the constants are not.  Moving to another Zephyr
// version means taking them again.
#ifndef ZEPHYR_NET_SHIM_H
#define ZEPHYR_NET_SHIM_H
#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned short sa_family_t;
typedef uint32_t socklen_t;
typedef uint16_t in_port_t;
typedef uint32_t in_addr_t;

struct in_addr { union { uint8_t s4_addr[4]; uint16_t s4_addr16[2]; uint32_t s4_addr32[1]; uint32_t s_addr; }; };
struct in6_addr { union { uint8_t s6_addr[16]; uint16_t s6_addr16[8]; uint32_t s6_addr32[4]; }; };
struct sockaddr_in6 { sa_family_t sin6_family; uint16_t sin6_port; struct in6_addr sin6_addr; uint8_t sin6_scope_id; };
struct sockaddr_in { sa_family_t sin_family; uint16_t sin_port; struct in_addr sin_addr; };
#define ZNS_SOCKADDR_SIZE (sizeof(struct sockaddr_in6))
struct sockaddr { sa_family_t sa_family; char data[ZNS_SOCKADDR_SIZE - sizeof(sa_family_t)]; } __attribute__((aligned(4)));
struct sockaddr_storage { sa_family_t ss_family; char data[ZNS_SOCKADDR_SIZE - sizeof(sa_family_t)]; } __attribute__((aligned(4)));
struct sockaddr_un { sa_family_t sun_family; char sun_path[ZNS_SOCKADDR_SIZE - sizeof(sa_family_t)]; };

struct iovec { void *iov_base; size_t iov_len; };
struct msghdr { void *msg_name; socklen_t msg_namelen; struct iovec *msg_iov; size_t msg_iovlen; void *msg_control; size_t msg_controllen; int msg_flags; };
struct cmsghdr { socklen_t cmsg_len; int cmsg_level; int cmsg_type; max_align_t cmsg_data[]; };
struct linger { int l_onoff; int l_linger; };
struct ip_mreq { struct in_addr imr_multiaddr; struct in_addr imr_interface; };
struct ip_mreqn { struct in_addr imr_multiaddr; struct in_addr imr_address; int imr_ifindex; };
struct ipv6_mreq { struct in6_addr ipv6mr_multiaddr; int ipv6mr_ifindex; };
struct in6_pktinfo { struct in6_addr ipi6_addr; unsigned int ipi6_ifindex; };
struct in_pktinfo { unsigned int ipi_ifindex; struct in_addr ipi_spec_dst; struct in_addr ipi_addr; };

// Only the fields up to ai_canonname; Zephyr's struct continues with storage Qt never touches.
struct addrinfo { struct addrinfo *ai_next; int ai_flags; int ai_family; int ai_socktype; int ai_protocol; int ai_eflags; socklen_t ai_addrlen; struct sockaddr *ai_addr; char *ai_canonname; };

extern const struct in6_addr in6addr_any;
extern const struct in6_addr in6addr_loopback;
#define INADDR_LOOPBACK_VALUE 0x7f000001u

// Zephyr's network byte order helpers are macros over inline functions; aarch64 is little endian.
#define htons(x) __builtin_bswap16((uint16_t)(x))
#define ntohs(x) __builtin_bswap16((uint16_t)(x))
#define htonl(x) __builtin_bswap32((uint32_t)(x))
#define ntohl(x) __builtin_bswap32((uint32_t)(x))

int accept(int sock, struct sockaddr *addr, socklen_t *addrlen);
int bind(int sock, const struct sockaddr *addr, socklen_t addrlen);
int connect(int sock, const struct sockaddr *addr, socklen_t addrlen);
int getpeername(int sock, struct sockaddr *addr, socklen_t *addrlen);
int getsockname(int sock, struct sockaddr *addr, socklen_t *addrlen);
int getsockopt(int sock, int level, int optname, void *optval, socklen_t *optlen);
int listen(int sock, int backlog);
ssize_t recv(int sock, void *buf, size_t max_len, int flags);
ssize_t recvfrom(int sock, void *buf, size_t max_len, int flags, struct sockaddr *src_addr, socklen_t *addrlen);
ssize_t recvmsg(int sock, struct msghdr *msg, int flags);
ssize_t send(int sock, const void *buf, size_t len, int flags);
ssize_t sendmsg(int sock, const struct msghdr *message, int flags);
ssize_t sendto(int sock, const void *buf, size_t len, int flags, const struct sockaddr *dest_addr, socklen_t addrlen);
int setsockopt(int sock, int level, int optname, const void *optval, socklen_t optlen);
int shutdown(int sock, int how);
int socket(int family, int type, int proto);
int getaddrinfo(const char *host, const char *service, const struct addrinfo *hints, struct addrinfo **res);
void freeaddrinfo(struct addrinfo *ai);
const char *gai_strerror(int errcode);
int getnameinfo(const struct sockaddr *addr, socklen_t addrlen, char *host, socklen_t hostlen, char *serv, socklen_t servlen, int flags);
int inet_pton(int family, const char *src, void *dst);
const char *inet_ntop(int family, const void *src, char *dst, size_t size);


// ancillary data (copied from Zephyr's NET_CMSG_* with ROUND_UP spelled out)
#define ZNS_ROUND_UP(x, a) ((((x) + ((a) - 1)) / (a)) * (a))
#define ZNS_ALIGN_H(x) ZNS_ROUND_UP(x, __alignof__(struct cmsghdr))
#define ZNS_ALIGN_D(x) ZNS_ROUND_UP(x, __alignof__(max_align_t))
#define CMSG_FIRSTHDR(m) ((m)->msg_controllen >= sizeof(struct cmsghdr) ? (struct cmsghdr *)((m)->msg_control) : NULL)
#define CMSG_NXTHDR(m, c) (((c) == NULL) ? CMSG_FIRSTHDR(m) : \
    (((c)->cmsg_len < sizeof(struct cmsghdr) || \
      (c)->cmsg_len > (size_t)((uint8_t *)((m)->msg_control) + (m)->msg_controllen - (uint8_t *)(c)) || \
      (uint8_t *)(c) + ZNS_ALIGN_H((c)->cmsg_len) + ZNS_ALIGN_D(sizeof(struct cmsghdr)) > \
      (uint8_t *)((m)->msg_control) + (m)->msg_controllen) ? NULL : \
     (struct cmsghdr *)((uint8_t *)(c) + ZNS_ALIGN_H((c)->cmsg_len))))
#define CMSG_DATA(c) ((uint8_t *)(c) + ZNS_ALIGN_D(sizeof(struct cmsghdr)))
#define CMSG_SPACE(l) (ZNS_ALIGN_D(sizeof(struct cmsghdr)) + ZNS_ALIGN_H(l))
#define CMSG_LEN(l) (ZNS_ALIGN_D(sizeof(struct cmsghdr)) + (l))

// <sys/ioctl.h> of Zephyr: FIONREAD = ZFD_IOCTL_FIONREAD (0x541B), FIONBIO = ZFD_IOCTL_FIONBIO (0x5421)
int ioctl(int fd, unsigned long request, ...);
#ifndef FIONREAD
#define FIONREAD 0x541B
#endif
#ifndef FIONBIO
#define FIONBIO 0x5421
#endif
// Zephyr has no MSG_EOR; the flag is only ever passed to sendmsg()/recvmsg() checks.
#ifndef MSG_EOR
#define MSG_EOR 0
#endif
// Zephyr's field is ipv6mr_ifindex; Qt uses the POSIX name.
#define ipv6mr_interface ipv6mr_ifindex
#ifdef __cplusplus
}
#endif

#ifndef AF_CAN
#define AF_CAN ((4))
#endif
#ifndef AF_INET
#define AF_INET ((1))
#endif
#ifndef AF_INET6
#define AF_INET6 ((2))
#endif
#ifndef AF_LOCAL
#define AF_LOCAL ((6))
#endif
#ifndef AF_NET_MGMT
#define AF_NET_MGMT ((5))
#endif
#ifndef AF_PACKET
#define AF_PACKET ((3))
#endif
#ifndef AF_UNIX
#define AF_UNIX (((6)))
#endif
#ifndef AF_UNSPEC
#define AF_UNSPEC ((0))
#endif
#ifndef AI_ADDRCONFIG
#define AI_ADDRCONFIG ((0x20))
#endif
#ifndef AI_ALL
#define AI_ALL ((0x10))
#endif
#ifndef AI_CANONNAME
#define AI_CANONNAME ((0x2))
#endif
#ifndef AI_EXTFLAGS
#define AI_EXTFLAGS ((0x800))
#endif
#ifndef AI_NUMERICHOST
#define AI_NUMERICHOST ((0x4))
#endif
#ifndef AI_NUMERICSERV
#define AI_NUMERICSERV ((0x400))
#endif
#ifndef AI_PASSIVE
#define AI_PASSIVE ((0x1))
#endif
#ifndef AI_V4MAPPED
#define AI_V4MAPPED ((0x8))
#endif
#ifndef INADDR_ANY
#define INADDR_ANY ((0))
#endif
#ifndef INADDR_BROADCAST
#define INADDR_BROADCAST ((0xffffffff))
#endif
#ifndef INET6_ADDRSTRLEN
#define INET6_ADDRSTRLEN ((46))
#endif
#ifndef INET_ADDRSTRLEN
#define INET_ADDRSTRLEN ((16))
#endif
#ifndef IPV6_ADDR_PREFERENCES
#define IPV6_ADDR_PREFERENCES ((72))
#endif
#ifndef IPV6_ADD_MEMBERSHIP
#define IPV6_ADD_MEMBERSHIP ((20))
#endif
#ifndef IPV6_DROP_MEMBERSHIP
#define IPV6_DROP_MEMBERSHIP ((21))
#endif
#ifndef IPV6_HOPLIMIT
#define IPV6_HOPLIMIT ((52))
#endif
#ifndef IPV6_JOIN_GROUP
#define IPV6_JOIN_GROUP ((20))
#endif
#ifndef IPV6_LEAVE_GROUP
#define IPV6_LEAVE_GROUP ((21))
#endif
#ifndef IPV6_MTU
#define IPV6_MTU ((24))
#endif
#ifndef IPV6_MULTICAST_HOPS
#define IPV6_MULTICAST_HOPS ((18))
#endif
#ifndef IPV6_MULTICAST_IF
#define IPV6_MULTICAST_IF ((17))
#endif
#ifndef IPV6_MULTICAST_LOOP
#define IPV6_MULTICAST_LOOP ((19))
#endif
#ifndef IPV6_PKTINFO
#define IPV6_PKTINFO ((50))
#endif
#ifndef IPV6_PREFER_SRC_CGA
#define IPV6_PREFER_SRC_CGA ((0x0008))
#endif
#ifndef IPV6_PREFER_SRC_COA
#define IPV6_PREFER_SRC_COA ((0x0004))
#endif
#ifndef IPV6_PREFER_SRC_HOME
#define IPV6_PREFER_SRC_HOME ((0x0400))
#endif
#ifndef IPV6_PREFER_SRC_NONCGA
#define IPV6_PREFER_SRC_NONCGA ((0x0800))
#endif
#ifndef IPV6_PREFER_SRC_PUBLIC
#define IPV6_PREFER_SRC_PUBLIC ((0x0002))
#endif
#ifndef IPV6_PREFER_SRC_PUBTMP_DEFAULT
#define IPV6_PREFER_SRC_PUBTMP_DEFAULT ((0x0100))
#endif
#ifndef IPV6_PREFER_SRC_TMP
#define IPV6_PREFER_SRC_TMP ((0x0001))
#endif
#ifndef IPV6_RECVHOPLIMIT
#define IPV6_RECVHOPLIMIT ((51))
#endif
#ifndef IPV6_RECVPKTINFO
#define IPV6_RECVPKTINFO ((49))
#endif
#ifndef IPV6_TCLASS
#define IPV6_TCLASS ((67))
#endif
#ifndef IPV6_UNICAST_HOPS
#define IPV6_UNICAST_HOPS ((16))
#endif
#ifndef IPV6_V6ONLY
#define IPV6_V6ONLY ((26))
#endif
#ifndef IP_ADD_MEMBERSHIP
#define IP_ADD_MEMBERSHIP ((35))
#endif
#ifndef IP_DROP_MEMBERSHIP
#define IP_DROP_MEMBERSHIP ((36))
#endif
#ifndef IP_LOCAL_PORT_RANGE
#define IP_LOCAL_PORT_RANGE ((51))
#endif
#ifndef IP_MTU
#define IP_MTU ((14))
#endif
#ifndef IP_MULTICAST_IF
#define IP_MULTICAST_IF ((32))
#endif
#ifndef IP_MULTICAST_LOOP
#define IP_MULTICAST_LOOP ((34))
#endif
#ifndef IP_MULTICAST_TTL
#define IP_MULTICAST_TTL ((33))
#endif
#ifndef IP_PKTINFO
#define IP_PKTINFO ((8))
#endif
#ifndef IP_RECVTTL
#define IP_RECVTTL ((12))
#endif
#ifndef IP_TOS
#define IP_TOS ((1))
#endif
#ifndef IP_TTL
#define IP_TTL ((2))
#endif
#ifndef MSG_DONTWAIT
#define MSG_DONTWAIT ((0x40))
#endif
#ifndef MSG_PEEK
#define MSG_PEEK ((0x02))
#endif
#ifndef MSG_TRUNC
#define MSG_TRUNC ((0x20))
#endif
#ifndef MSG_WAITALL
#define MSG_WAITALL ((0x100))
#endif
#ifndef NI_DGRAM
#define NI_DGRAM ((16))
#endif
#ifndef NI_MAXHOST
#define NI_MAXHOST ((64))
#endif
#ifndef NI_MAXSERV
#define NI_MAXSERV (32)
#endif
#ifndef NI_NAMEREQD
#define NI_NAMEREQD ((8))
#endif
#ifndef NI_NOFQDN
#define NI_NOFQDN ((4))
#endif
#ifndef NI_NUMERICHOST
#define NI_NUMERICHOST ((1))
#endif
#ifndef NI_NUMERICSERV
#define NI_NUMERICSERV ((2))
#endif
#ifndef PF_CAN
#define PF_CAN ((4))
#endif
#ifndef PF_INET
#define PF_INET ((1))
#endif
#ifndef PF_INET6
#define PF_INET6 ((2))
#endif
#ifndef PF_LOCAL
#define PF_LOCAL ((6))
#endif
#ifndef PF_NET_MGMT
#define PF_NET_MGMT ((5))
#endif
#ifndef PF_PACKET
#define PF_PACKET ((3))
#endif
#ifndef PF_UNIX
#define PF_UNIX (((6)))
#endif
#ifndef PF_UNSPEC
#define PF_UNSPEC ((0))
#endif
#ifndef SHUT_RD
#define SHUT_RD ((0))
#endif
#ifndef SHUT_RDWR
#define SHUT_RDWR ((2))
#endif
#ifndef SHUT_WR
#define SHUT_WR ((1))
#endif
#ifndef SOL_PACKET
#define SOL_PACKET ((263))
#endif
#ifndef SOL_SOCKET
#define SOL_SOCKET ((1))
#endif
#ifndef SOL_TLS
#define SOL_TLS ((282))
#endif
#ifndef SOMAXCONN
#define SOMAXCONN ((128))
#endif
#ifndef SO_ACCEPTCONN
#define SO_ACCEPTCONN ((30))
#endif
#ifndef SO_BINDTODEVICE
#define SO_BINDTODEVICE ((25))
#endif
#ifndef SO_BROADCAST
#define SO_BROADCAST ((6))
#endif
#ifndef SO_DEBUG
#define SO_DEBUG ((1))
#endif
#ifndef SO_DOMAIN
#define SO_DOMAIN ((39))
#endif
#ifndef SO_DONTROUTE
#define SO_DONTROUTE ((5))
#endif
#ifndef SO_ERROR
#define SO_ERROR ((4))
#endif
#ifndef SO_KEEPALIVE
#define SO_KEEPALIVE ((9))
#endif
#ifndef SO_LINGER
#define SO_LINGER ((13))
#endif
#ifndef SO_OOBINLINE
#define SO_OOBINLINE ((10))
#endif
#ifndef SO_PRIORITY
#define SO_PRIORITY ((12))
#endif
#ifndef SO_PROTOCOL
#define SO_PROTOCOL ((38))
#endif
#ifndef SO_RCVBUF
#define SO_RCVBUF ((8))
#endif
#ifndef SO_RCVLOWAT
#define SO_RCVLOWAT ((18))
#endif
#ifndef SO_RCVTIMEO
#define SO_RCVTIMEO ((20))
#endif
#ifndef SO_REUSEADDR
#define SO_REUSEADDR ((2))
#endif
#ifndef SO_REUSEPORT
#define SO_REUSEPORT ((15))
#endif
#ifndef SO_SNDBUF
#define SO_SNDBUF ((7))
#endif
#ifndef SO_SNDLOWAT
#define SO_SNDLOWAT ((19))
#endif
#ifndef SO_SNDTIMEO
#define SO_SNDTIMEO ((21))
#endif
#ifndef SO_SOCKS5
#define SO_SOCKS5 ((60))
#endif
#ifndef SO_TIMESTAMPING
#define SO_TIMESTAMPING ((37))
#endif
#ifndef SO_TXTIME
#define SO_TXTIME ((61))
#endif
#ifndef SO_TYPE
#define SO_TYPE ((3))
#endif
#ifndef TCP_KEEPCNT
#define TCP_KEEPCNT ((4))
#endif
#ifndef TCP_KEEPIDLE
#define TCP_KEEPIDLE ((2))
#endif
#ifndef TCP_KEEPINTVL
#define TCP_KEEPINTVL ((3))
#endif
#ifndef TCP_NODELAY
#define TCP_NODELAY ((1))
#endif
#ifndef EAI_AGAIN
#define EAI_AGAIN (-3)
#endif
#ifndef EAI_BADFLAGS
#define EAI_BADFLAGS (-1)
#endif
#ifndef EAI_FAIL
#define EAI_FAIL (-4)
#endif
#ifndef EAI_FAMILY
#define EAI_FAMILY (-6)
#endif
#ifndef EAI_MEMORY
#define EAI_MEMORY (-10)
#endif
#ifndef EAI_NODATA
#define EAI_NODATA (-5)
#endif
#ifndef EAI_NONAME
#define EAI_NONAME (-2)
#endif
#ifndef EAI_OVERFLOW
#define EAI_OVERFLOW (-12)
#endif
#ifndef EAI_SERVICE
#define EAI_SERVICE (-8)
#endif
#ifndef EAI_SOCKTYPE
#define EAI_SOCKTYPE (-7)
#endif
#ifndef EAI_SYSTEM
#define EAI_SYSTEM (-11)
#endif
#ifndef IPPROTO_DTLS_1_0
#define IPPROTO_DTLS_1_0 (272)
#endif
#ifndef IPPROTO_DTLS_1_2
#define IPPROTO_DTLS_1_2 (273)
#endif
#ifndef IPPROTO_ETH_P_ALL
#define IPPROTO_ETH_P_ALL (3)
#endif
#ifndef IPPROTO_ICMP
#define IPPROTO_ICMP (1)
#endif
#ifndef IPPROTO_ICMPV6
#define IPPROTO_ICMPV6 (58)
#endif
#ifndef IPPROTO_IGMP
#define IPPROTO_IGMP (2)
#endif
#ifndef IPPROTO_IP
#define IPPROTO_IP (0)
#endif
#ifndef IPPROTO_IPIP
#define IPPROTO_IPIP (4)
#endif
#ifndef IPPROTO_IPV6
#define IPPROTO_IPV6 (41)
#endif
#ifndef IPPROTO_RAW
#define IPPROTO_RAW (255)
#endif
#ifndef IPPROTO_TCP
#define IPPROTO_TCP (6)
#endif
#ifndef IPPROTO_TLS_1_0
#define IPPROTO_TLS_1_0 (256)
#endif
#ifndef IPPROTO_TLS_1_1
#define IPPROTO_TLS_1_1 (257)
#endif
#ifndef IPPROTO_TLS_1_2
#define IPPROTO_TLS_1_2 (258)
#endif
#ifndef IPPROTO_TLS_1_3
#define IPPROTO_TLS_1_3 (259)
#endif
#ifndef IPPROTO_UDP
#define IPPROTO_UDP (17)
#endif
#ifndef SOCK_DGRAM
#define SOCK_DGRAM (2)
#endif
#ifndef SOCK_RAW
#define SOCK_RAW (3)
#endif
#ifndef SOCK_STREAM
#define SOCK_STREAM (1)
#endif
#ifndef INADDR_LOOPBACK
#define INADDR_LOOPBACK INADDR_LOOPBACK_VALUE
#endif

// The layouts this header promises (checked in Stage 2 too, against Zephyr).
#include "zephyr_net_shim_layout.h"
#ifdef __cplusplus
#define ZNS_STATIC_ASSERT static_assert
#else
#define ZNS_STATIC_ASSERT _Static_assert
#endif
#define ZNS_CHECK_EQUAL(expr, value) ZNS_STATIC_ASSERT((expr) == (value), #expr " differs from Zephyr's");
ZNS_LAYOUT_EXACT(ZNS_CHECK_EQUAL)
ZNS_LAYOUT_AT_MOST(ZNS_CHECK_EQUAL)
#undef ZNS_CHECK_EQUAL
#undef ZNS_STATIC_ASSERT
#endif
