// Compile-time check that Zephyr's socket structs, with this application's
// Kconfig, have the layouts QtNetwork was compiled with in Stage 1
// (zephyr-module/stage1-net-shim, WITH_NETWORK=1 in build-qt-zephyr-rpi4.sh).
//
// The lists are in zephyr_net_shim_layout.h; the shim checks its own structs
// against the same lists.  A failure here means the Qt build and the firmware
// would read each other's structs wrongly (a different Zephyr version, or a
// configuration such as CONFIG_NET_NATIVE_OFFLOADED_SOCKETS that makes
// struct sockaddr larger than Qt's buffers).  The file has no code.  The
// values are those of aarch64, so zephyr/CMakeLists.txt compiles it only with
// CONFIG_ARM64.

#include <zephyr/posix/sys/socket.h>
#include <zephyr/posix/netinet/in.h>
#include <zephyr/posix/arpa/inet.h>
#include <zephyr/posix/netdb.h>

#include <stddef.h>

#include "../stage1-net-shim/zephyr_net_shim_layout.h"

#define QZ_CHECK_EQUAL(expr, value) \
    static_assert((expr) == (value), #expr " differs from QtNetwork's (zephyr_net_shim_layout.h)");
#define QZ_CHECK_AT_MOST(expr, value) \
    static_assert((expr) <= (value), #expr " is larger than QtNetwork's (zephyr_net_shim_layout.h)");

ZNS_LAYOUT_EXACT(QZ_CHECK_EQUAL)
ZNS_LAYOUT_AT_MOST(QZ_CHECK_AT_MOST)
