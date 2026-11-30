/* qzephyr_netif_list(): Zephyr's network interfaces for QNetworkInterface.
 *
 * QtNetwork is compiled without Zephyr's headers (Stage 1), so its
 * qnetworkinterface_zephyr.cpp asks for the list through this function,
 * which it declares weak.  The structs are defined once, in qtbase's
 * src/network/kernel/qnetworkinterface_zephyr_p.h; the copy installed with
 * the Qt being linked is used, so both sides see the same definition.
 * Compiled with CONFIG_QT_NETWORK (zephyr/CMakeLists.txt).
 *
 * Read with Zephyr's public interface API (Zephyr v4.5.0); the address
 * iterations take the interface lock themselves.
 */

#include <zephyr/net/net_if.h>
#include <zephyr/net/net_ip.h>
#include <zephyr/net/net_l2.h>

#include <stdbool.h>
#include <string.h>

#include <QtNetwork/private/qnetworkinterface_zephyr_p.h>

struct qz_list_ctx {
    struct qzephyr_netif *out;
    int max;
    int count;
};

static uint8_t qz_prefix_from_mask(uint32_t mask_be)
{
    const uint32_t mask = net_ntohl(mask_be);
    uint8_t len = 0;

    while (len < 32 && (mask & (0x80000000u >> len))) {
        len++;
    }
    /* A mask with a gap after the leading ones is not a prefix. */
    if (len < 32 && (mask << len) != 0) {
        return QZEPHYR_NETIF_PREFIX_UNKNOWN;
    }
    return len;
}

static void qz_add_addr(struct qzephyr_netif *nif, uint8_t family, const void *addr,
                        size_t size, uint8_t prefix_len)
{
    struct qzephyr_netif_addr *a;

    if (nif->addr_count >= QZEPHYR_NETIF_ADDR_MAX) {
        return;
    }
    a = &nif->addrs[nif->addr_count++];
    a->family = family;
    a->prefix_len = prefix_len;
    memcpy(a->addr, addr, size);
}

#if defined(CONFIG_NET_IPV4)
static void qz_ipv4_cb(struct net_if *iface, struct net_if_addr *addr, void *user_data)
{
    struct qzephyr_netif *nif = user_data;
    /* The address's own netmask.  net_if_ipv4_get_netmask_by_addr() would
     * return the netmask of the first entry whose subnet holds the address,
     * which can be another entry's.  The callback gets the ipv4 member of
     * struct net_if_addr_ipv4 (net_if_ipv4_addr_foreach() in
     * subsys/net/ip/net_if.c) and runs with the interface locked. */
    const struct net_in_addr mask =
        CONTAINER_OF(addr, struct net_if_addr_ipv4, ipv4)->netmask;
    /* An unspecified netmask means the address has none. */
    const uint8_t prefix = mask.s_addr == 0 ? QZEPHYR_NETIF_PREFIX_UNKNOWN
                                            : qz_prefix_from_mask(mask.s_addr);

    qz_add_addr(nif, QZEPHYR_NETIF_IPV4, addr->address.in_addr.s4_addr, 4, prefix);
}
#endif

#if defined(CONFIG_NET_IPV6)
static void qz_ipv6_cb(struct net_if *iface, struct net_if_addr *addr, void *user_data)
{
    struct qzephyr_netif *nif = user_data;
    uint8_t prefix = QZEPHYR_NETIF_PREFIX_UNKNOWN;

    /* The length of the longest matching prefix in Zephyr's prefix list, which
     * gets entries from router advertisements, DHCPv6 prefix delegation and
     * net_if_ipv6_prefix_add(); link-local and static addresses usually match
     * none.  net_if_ipv6_prefix_get() is defined only with
     * CONFIG_NET_NATIVE_IPV6. */
#if defined(CONFIG_NET_NATIVE_IPV6)
    struct net_if_ipv6_prefix *p = net_if_ipv6_prefix_get(iface, &addr->address.in6_addr);

    if (p != NULL) {
        prefix = p->len;
    }
#else
    ARG_UNUSED(iface);
#endif
    qz_add_addr(nif, QZEPHYR_NETIF_IPV6, addr->address.in6_addr.s6_addr, 16, prefix);
}
#endif

static uint32_t qz_type(struct net_if *iface)
{
    const struct net_l2 *l2 = net_if_l2(iface);

    /* The same tests as set_default_name() in subsys/net/ip/net_if.c. */
    if (net_if_is_wifi(iface)) {
        return QZEPHYR_NETIF_TYPE_WIFI;
    }
    if (IS_ENABLED(CONFIG_NET_L2_ETHERNET) && l2 == &NET_L2_GET_NAME(ETHERNET)) {
        return QZEPHYR_NETIF_TYPE_ETHERNET;
    }
    if (IS_ENABLED(CONFIG_NET_L2_IEEE802154) && l2 == &NET_L2_GET_NAME(IEEE802154)) {
        return QZEPHYR_NETIF_TYPE_IEEE802154;
    }
    if (IS_ENABLED(CONFIG_NET_L2_CANBUS_RAW) && l2 == &NET_L2_GET_NAME(CANBUS_RAW)) {
        return QZEPHYR_NETIF_TYPE_CANBUS;
    }
    if (IS_ENABLED(CONFIG_NET_L2_PPP) && l2 == &NET_L2_GET_NAME(PPP)) {
        return QZEPHYR_NETIF_TYPE_PPP;
    }
    if (IS_ENABLED(CONFIG_NET_L2_VIRTUAL) && l2 == &NET_L2_GET_NAME(VIRTUAL)) {
        return QZEPHYR_NETIF_TYPE_VIRTUAL;
    }
    /* drivers/net/loopback.c: a dummy-L2 device named "lo". */
    if (IS_ENABLED(CONFIG_NET_LOOPBACK) && IS_ENABLED(CONFIG_NET_L2_DUMMY)
        && l2 == &NET_L2_GET_NAME(DUMMY)) {
        const struct device *dev = net_if_get_device(iface);

        if (dev != NULL && dev->name != NULL && strcmp(dev->name, "lo") == 0) {
            return QZEPHYR_NETIF_TYPE_LOOPBACK;
        }
    }
    return QZEPHYR_NETIF_TYPE_UNKNOWN;
}

static void qz_fill(struct net_if *iface, struct qzephyr_netif *nif)
{
    const struct net_linkaddr *ll = net_if_get_link_addr(iface);

    memset(nif, 0, sizeof(*nif));
    nif->index = (uint32_t)net_if_get_by_iface(iface);
    nif->type = qz_type(iface);
    nif->mtu = net_if_get_mtu(iface);

    if (net_if_get_name(iface, nif->name, sizeof(nif->name)) < 0) {
        nif->name[0] = '\0';
    }
    nif->name[sizeof(nif->name) - 1] = '\0';

    if (ll != NULL && ll->len > 0 && ll->len <= QZEPHYR_NETIF_HWADDR_MAX) {
        nif->hwaddr_len = ll->len;
        memcpy(nif->hwaddr, ll->addr, ll->len);
    }

    if (net_if_is_admin_up(iface)) {
        nif->flags |= QZEPHYR_NETIF_UP;
    }
    /* Zephyr's "up": administratively up and running (carrier, dormant off). */
    if (net_if_is_up(iface)) {
        nif->flags |= QZEPHYR_NETIF_RUNNING;
    }
    switch (nif->type) {
    case QZEPHYR_NETIF_TYPE_ETHERNET:
    case QZEPHYR_NETIF_TYPE_WIFI:
        nif->flags |= QZEPHYR_NETIF_BROADCAST | QZEPHYR_NETIF_MULTICAST;
        break;
    case QZEPHYR_NETIF_TYPE_LOOPBACK:
        nif->flags |= QZEPHYR_NETIF_LOOPBACK;
        break;
    case QZEPHYR_NETIF_TYPE_PPP:
        nif->flags |= QZEPHYR_NETIF_POINTTOPOINT;
        break;
    default:
        break;
    }

#if defined(CONFIG_NET_IPV4)
    net_if_ipv4_addr_foreach(iface, qz_ipv4_cb, nif);
#endif
#if defined(CONFIG_NET_IPV6)
    net_if_ipv6_addr_foreach(iface, qz_ipv6_cb, nif);
#endif
}

static void qz_iface_cb(struct net_if *iface, void *user_data)
{
    struct qz_list_ctx *ctx = user_data;

    if (ctx->count < ctx->max) {
        qz_fill(iface, &ctx->out[ctx->count]);
    }
    ctx->count++;
}

int qzephyr_netif_list(struct qzephyr_netif *out, int max, uint32_t struct_size)
{
    struct qz_list_ctx ctx = { .out = out, .max = max, .count = 0 };

    if (struct_size != sizeof(struct qzephyr_netif)) {
        return -1;
    }
    if (out == NULL || max < 0) {
        ctx.max = 0;
    }
    net_if_foreach(qz_iface_cb, &ctx);
    return ctx.count;
}
