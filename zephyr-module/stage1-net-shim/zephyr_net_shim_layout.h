// The struct layouts that zephyr_net_shim.h promises, in one place.
//
// Qt is compiled in Stage 1 against zephyr_net_shim.h, then linked in Stage 2
// against Zephyr's real socket code.  The two must agree on every struct that
// crosses the boundary, so the same lists are checked on both sides:
//   - Stage 1: zephyr_net_shim.h checks its own structs (every Qt compile that
//     includes a socket header);
//   - Stage 2: zephyr-module/src/qzephyr_network_abi_check.cpp checks
//     Zephyr's structs, with the application's Kconfig (CONFIG_QT_NETWORK).
// The values are Zephyr v4.5.0's, for aarch64, with CONFIG_NET_IPV4=y and
// CONFIG_NET_IPV6=y.
//
// Each entry is X(expression, value).

#ifndef ZEPHYR_NET_SHIM_LAYOUT_H
#define ZEPHYR_NET_SHIM_LAYOUT_H

// Must be equal on both sides.
#define ZNS_LAYOUT_EXACT(X) \
    X(sizeof(struct in_addr), 4) \
    X(sizeof(struct in6_addr), 16) \
    X(sizeof(struct sockaddr_in), 8) \
    X(sizeof(struct sockaddr_in6), 24) \
    X(sizeof(struct iovec), 16) \
    X(sizeof(struct msghdr), 56) \
    X(sizeof(struct cmsghdr), 16) \
    X(sizeof(struct linger), 8) \
    X(sizeof(struct ip_mreq), 8) \
    X(sizeof(struct ip_mreqn), 12) \
    X(sizeof(struct ipv6_mreq), 20) \
    X(sizeof(struct in_pktinfo), 12) \
    X(offsetof(struct sockaddr_in, sin_port), 2) \
    X(offsetof(struct sockaddr_in, sin_addr), 4) \
    X(offsetof(struct sockaddr_in6, sin6_port), 2) \
    X(offsetof(struct sockaddr_in6, sin6_addr), 4) \
    X(offsetof(struct sockaddr_in6, sin6_scope_id), 20) \
    X(offsetof(struct msghdr, msg_name), 0) \
    X(offsetof(struct msghdr, msg_namelen), 8) \
    X(offsetof(struct msghdr, msg_iov), 16) \
    X(offsetof(struct msghdr, msg_iovlen), 24) \
    X(offsetof(struct msghdr, msg_control), 32) \
    X(offsetof(struct msghdr, msg_controllen), 40) \
    X(offsetof(struct msghdr, msg_flags), 48) \
    X(offsetof(struct cmsghdr, cmsg_level), 4) \
    X(offsetof(struct cmsghdr, cmsg_type), 8) \
    X(offsetof(struct addrinfo, ai_next), 0) \
    X(offsetof(struct addrinfo, ai_flags), 8) \
    X(offsetof(struct addrinfo, ai_family), 12) \
    X(offsetof(struct addrinfo, ai_socktype), 16) \
    X(offsetof(struct addrinfo, ai_protocol), 20) \
    X(offsetof(struct addrinfo, ai_addrlen), 28) \
    X(offsetof(struct addrinfo, ai_addr), 32) \
    X(offsetof(struct addrinfo, ai_canonname), 40) \
    X(offsetof(struct ip_mreqn, imr_ifindex), 8) \
    X(offsetof(struct in_pktinfo, ipi_addr), 8) \
    X(__alignof__(struct cmsghdr), 16) \
    X(__alignof__(struct in6_addr), 4) \
    X(__alignof__(struct msghdr), 8)

// Qt's generic socket addresses are buffers that Zephyr writes into.  In
// Zephyr their size follows the configuration (8 bytes with IPv4 only, 24
// with IPv6, more with CONFIG_NET_NATIVE_OFFLOADED_SOCKETS), so Stage 2 only
// requires that Zephyr's fit in Qt's: value is the shim's, and Stage 2 checks
// expression <= value.  Stage 1 checks expression == value.
#define ZNS_LAYOUT_AT_MOST(X) \
    X(sizeof(struct sockaddr), 24) \
    X(sizeof(struct sockaddr_storage), 24) \
    X(sizeof(struct sockaddr_un), 24) \
    X(__alignof__(struct sockaddr), 4) \
    X(__alignof__(struct sockaddr_storage), 4)

#endif
