// qt_poll() for QtCore's qt_safe_poll() (qcore_unix.cpp), which QtNetwork's
// socket engine calls.
//
// QtCore is compiled in Stage 1, where picolibc has no <poll.h> and Qt takes
// struct pollfd and nfds_t (unsigned long) from its own
// qtbase/src/corelib/kernel/qpoll_p.h (QT_NO_NATIVE_POLL).  The call is
// qt_poll(struct pollfd *, unsigned long, const struct timespec *), mangled
// _Z7qt_pollP6pollfdmPK8timespec.  qtbase's own qpoll.cpp, which would define
// it, is built only for UNIX.  This file is compiled in Stage 2, where
// Zephyr's <poll.h> turns pollfd into zsock_pollfd (zvfs_pollfd) and makes
// nfds_t unsigned int (include/zephyr/posix/poll.h).  Including <poll.h> here
// gave qt_poll(zvfs_pollfd *, unsigned int, ...), which nothing calls, and the
// link failed.  So the Stage 1 types are spelled out here, without <poll.h>.

#include <zephyr/sys/fdtable.h>

#include <stddef.h>
#include <time.h>

// Stage 1's struct pollfd (qpoll_p.h); the same layout as Zephyr's struct zvfs_pollfd.
struct pollfd {
    int fd;
    short events;
    short revents;
};
static_assert(sizeof(pollfd) == sizeof(zvfs_pollfd), "pollfd and zvfs_pollfd differ");
static_assert(offsetof(pollfd, fd) == offsetof(zvfs_pollfd, fd), "pollfd and zvfs_pollfd differ");
static_assert(offsetof(pollfd, events) == offsetof(zvfs_pollfd, events), "pollfd and zvfs_pollfd differ");
static_assert(offsetof(pollfd, revents) == offsetof(zvfs_pollfd, revents), "pollfd and zvfs_pollfd differ");

extern "C" int poll(struct pollfd *fds, int nfds, int timeout);

int qt_poll(struct pollfd *fds, unsigned long nfds, const struct timespec *timeout_ts)
{
    int timeout_ms = -1;
    if (timeout_ts) {
        timeout_ms = static_cast<int>(timeout_ts->tv_sec * 1000
                                      + timeout_ts->tv_nsec / 1000000);
    }
    return ::poll(fds, static_cast<int>(nfds), timeout_ms);
}
