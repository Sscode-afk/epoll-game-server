#pragma once
#include <optional>
#if defined(_WIN32) || defined(_WIN64)
    #define WIN32_LEAN_AND_MEAN
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <iphlpapi.h> //ip helper api for enumeration
    #include <basetsd.h>
    #include <io.h>

    constexpr int sockewouldblock = WSAEWOULDBLOCK;
    constexpr int sockeintr = WSAEINTR;
    constexpr int sockeagain = -1;
    constexpr int socktimedout = WSAETIMEDOUT;

    using socksize_t = int;
    using sockhandle = SOCKET;

    constexpr sockhandle invalidsocket = INVALID_SOCKET;
    constexpr int sockerr = SOCKET_ERROR;

    inline int getlastsockerror() {
        return WSAGetLastError();
    }

    inline constexpr int reuseaddroption = SO_EXCLUSIVEADDRUSE;
    inline constexpr int tcpsendflag = 0;
#else
    #include <sys/socket.h>
    #include <errno.h>
    #include <netdb.h>
    #include <unistd.h>
    #include <arpa/inet.h>
    #include <fcntl.h>
    #include <net/if.h>
    #include <ifaddrs.h>

    constexpr int sockewouldblock = EWOULDBLOCK;
    constexpr int sockeagain = EAGAIN;
    constexpr int sockeintr = EINTR;
    constexpr int socktimedout = ETIMEDOUT;

    using socksize_t = ssize_t;
    using sockhandle = int;
    constexpr sockhandle invalidsocket = -1;
    constexpr int sockerr = -1;

    inline int getlastsockerror() {
        return errno;
    }

    inline constexpr int reuseaddroption = SO_REUSEADDR;
    inline constexpr int tcpsendflag = MSG_NOSIGNAL;

#endif

int sockinit();
void sockcleanup();
enum class socktype {TCP,UDP};

struct setnbresult {
    bool success = false;
    int errcode = -1;
};

enum class recvstatus {SOCKBUFFERFULL, INTERRUPTED, ERR, SOCKFIN, TIMEDOUT, OK};
struct sockrecvresult {
    recvstatus status = recvstatus::OK;
    socksize_t bytesreceived = 0;
    int errcode = -1;
}; 

void closefd(int fd);
void closesockethandle(sockhandle s);
sockrecvresult sockrecv(sockhandle s,void * buf,socksize_t totalbytes);
bool sockerristimedout(int errnum);