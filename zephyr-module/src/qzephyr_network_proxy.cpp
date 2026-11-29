// QNetworkProxyFactory::systemProxyForQuery() for Zephyr.
//
// QtNetwork declares it in qnetworkproxy.cpp and leaves the definition to a
// platform file.  qtbase/src/network/CMakeLists.txt adds the generic one
// (qnetworkproxy_generic.cpp, which reads http_proxy and friends) only when
// UNIX is set, and the Zephyr build is not UNIX, so the Stage 2 link failed
// with an undefined reference.  Zephyr has no system proxy settings: report
// none, as qnetworkproxy_generic.cpp does when no variable is set.

// A Qt configured without the networkproxy feature has no QNetworkProxyFactory.

#include <QtNetwork/qnetworkproxy.h>

#if QT_CONFIG(networkproxy)
QList<QNetworkProxy> QNetworkProxyFactory::systemProxyForQuery(const QNetworkProxyQuery &)
{
    return { QNetworkProxy(QNetworkProxy::NoProxy) };
}
#endif
