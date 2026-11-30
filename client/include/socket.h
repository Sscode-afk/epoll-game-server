#include <errno.h>
#include "clienterror.h"
#include "settings.h"
#include <vector>
#include "netcompatibility.h"
#include "net.h"

inline std::vector<sockaddr_in> broadcastaddrs;

inline bool udpsetup(sockhandle& s,const char * port,int timeoutsecondssend,int timeoutsecondsreceive) {
    std::optional<sockhandle> udphandle = getsockhandle(socktype::UDP,port);
    //getsockhandle already logs
    if (!udphandle) return false;
    s = *udphandle;

    //on windows, the timeout is in milliseconds and is expected in DWORD for setsockopt
    //using just timeval in the setsockopt makes windows read the first 4 bytes only...and treat it as milliseconds,
    //leading to a very small timeout

    #if defined(_WIN32) || defined(_WIN64)
        DWORD tvSEND = timeoutsecondssend * 1000;
        DWORD tvRECV = timeoutsecondsreceive * 1000;
    #else
        timeval tvSEND, tvRECV;
        tvSEND.tv_sec = timeoutsecondssend;
        tvSEND.tv_usec = 0;
        tvRECV.tv_sec = timeoutsecondsreceive;
        tvRECV.tv_usec = 0;
    #endif
   

    if (setsockopt(s,SOL_SOCKET,SO_SNDTIMEO,reinterpret_cast<const char *>(&tvSEND),sizeof tvSEND) == -1) {
        int errnum = getlastsockerror();
        LOGWARNINGNUM(errnum,"UDPsocket send timeout setsockopt() failed");
        return false;
    }

    if (setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,reinterpret_cast<const char *>(&tvRECV),sizeof tvRECV) == -1) {
        int errnum = getlastsockerror();
        LOGWARNINGNUM(errnum,"UDPsocket recv timeout setsockopt() failed");
        return false;
    }

    int yes = 1;
    if (setsockopt(s,SOL_SOCKET,SO_BROADCAST,reinterpret_cast<const char *>(&yes),sizeof yes) == -1) {
        int errnum = getlastsockerror();
        LOGWARNINGNUM(errnum,"UDPsocket broadcast setsockopt() failed");
        return false;
    }

    return true;
}

inline void addbroadcastaddr(uint32_t mask,uint32_t ipaddr,std::vector<sockaddr_in>& broadcastaddresses) {
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = (ipaddr & mask) | (~mask); //getting the broadcast addr
    addr.sin_port = htons(network::SERVERUDPPORT);
    broadcastaddresses.push_back(addr); 
}

inline void buildbroadcastlist(std::vector<sockaddr_in>& interfacebroadcastaddrs) {
#if defined(_WIN32) || defined(_WIN64)
    ULONG size = 8 * 1024;
    std::vector<uint8_t> buf;
    ULONG rc = ERROR_BUFFER_OVERFLOW;
    int retry = 3;

    while (rc == ERROR_BUFFER_OVERFLOW && retry > 0) { //any other error, then stop
        buf.resize(size);
        rc = GetAdaptersAddresses(
            AF_INET,
            GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER,
            nullptr,
            reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buf.data()),
            &size
        );
        retry--;
    }

    if (rc != NO_ERROR) {
        CLIENTFAIL("getadapteraddresses() failure");
    }

    auto * adapter = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buf.data());
    for (; adapter != nullptr; adapter = adapter->Next) {
        if (adapter->OperStatus != IfOperStatusUp) continue; //same as !IFF_UP
        if (adapter->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue; //loopback interface rejected

        //each adapter node has a list of unicast addresses
        auto* unicastaddr = adapter->FirstUnicastAddress;
        for (; unicastaddr != nullptr; unicastaddr = unicastaddr->Next) {
            if (unicastaddr->Address.lpSockaddr->sa_family != AF_INET) continue;
            auto* sinaddr = reinterpret_cast<sockaddr_in*>(unicastaddr->Address.lpSockaddr);

            ULONG length = unicastaddr->OnLinkPrefixLength;
            uint32_t mask = 0;
            if (length > 0 && length <=32) {
                mask = htonl((~mask) << (32 - length));
            }

            addbroadcastaddr(mask,sinaddr->sin_addr.s_addr,interfacebroadcastaddrs);
        }
    }
#else
    ifaddrs *res,*p;
    int success;

    if ((success = getifaddrs(&res)) == -1) {
        int errnum = errno;
        CLIENTFAILNUM(errnum,"getifaddrs() failure");
        return;
    }

    for (p = res; p != nullptr; p = p->ifa_next) {
        if ((p->ifa_addr != nullptr) && (p->ifa_netmask != nullptr) && !(p->ifa_flags & IFF_LOOPBACK) && (p->ifa_flags & IFF_BROADCAST) && (p->ifa_flags & IFF_UP) && (p->ifa_addr->sa_family == AF_INET)){
            sockaddr_in * socknetmask = reinterpret_cast<sockaddr_in *>(p->ifa_netmask);
            sockaddr_in * sockinterface = reinterpret_cast<sockaddr_in *>(p->ifa_addr);

            uint32_t mask = socknetmask->sin_addr.s_addr;
            uint32_t IP = sockinterface->sin_addr.s_addr;
            addbroadcastaddr(mask,IP,interfacebroadcastaddrs);
        }
    }

    freeifaddrs(res);
#endif
}