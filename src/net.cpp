#include "net.h"
#include <errno.h>
#include <cassert>
#include <stdio.h>
#include "netcompatibility.h"
#include "log.h"

sendbytesresult sendbytes(sockhandle s,socksize_t tosend,circularwritebuffer& buf) {
    sendbytesresult res;
    socksize_t bytessent = send(s, reinterpret_cast<const char *>(buf.getfirstunconsumedbytepointer()),tosend,tcpsendflag);
    if (bytessent == sockerr) {
        int errnum = getlastsockerror();
        res.errcode = errnum;
        if (errnum == sockeagain || errnum == sockewouldblock) res.status = sendbytesstatus::SENDBUFFERFULL;
        else res.status = sendbytesstatus::ERR;

        return res;
    }

    res.status = sendbytesstatus::BYTESSENT;
    res.bytessent = static_cast<size_t>(bytessent); //In case of no error, bytessent is always non negative
    return res;
}

flushresult flushbytes(sockhandle s,circularwritebuffer& buf) {
    flushresult flushres;
    if (buf.count == 0) {
        flushres.status = flushstatus::FULLFLUSH;
        return flushres;
    }
    bool firstsegmentsent = false;
    while (true) {
        size_t cslots = buf.totalcontiguousfilledslots();
        sendbytesresult sendres = sendbytes(s,cslots,buf);

        switch(sendres.status) {
            case sendbytesstatus::ERR : {
                flushres.status = flushstatus::ERR;
                flushres.errcode = sendres.errcode;
                return flushres;
            }
            case sendbytesstatus::SENDBUFFERFULL : {
                if (firstsegmentsent) flushres.status = flushstatus::PARTIALFLUSH;
                else flushres.status = flushstatus::SOSENDBUFFERFULL;
                return flushres;
            }
            case sendbytesstatus::BYTESSENT : {
                size_t filledslotstemp = buf.count;
                buf.consumeslots(sendres.bytessent);

                if (sendres.bytessent < cslots) {
                    flushres.status = flushstatus::PARTIALFLUSH;
                    return flushres;
                }
                //all contiguous slots have been sent
                else if (cslots == filledslotstemp) {
                    flushres.status = flushstatus::FULLFLUSH;
                    return flushres;
                }

                SERVERASSERT(buf.consumeindex == 0,"Consume index not at front despite first contiguous chunk being cleared");
                firstsegmentsent = true;
                break;
            }
            default : {
                SERVERFAIL("Invalid return status for sendres");
            }
        }
    }
}

readresult fillreadbuffer(sockhandle s,networkreadbuffer& readbuf) {
    readresult r;
    while (true) {
        size_t remaining = readbuf.getremainingslots();
        if (remaining == 0) {
            r.status = readstatus::READBUFFERFULL;
            return r;
        }

        socksize_t bytesfilled = recv(s,reinterpret_cast<char *>(readbuf.buf + readbuf.produceindex),static_cast<int>(remaining),0);
        if (bytesfilled == sockerr) {
            int errnum = getlastsockerror();
            if (errnum == sockeagain || errnum == sockewouldblock) {
                r.status = readstatus::DONE;
                return r;
            }
            else {
                r.status = readstatus::ERR;
                r.errcode = errnum;
                return r;
            }
        }
        else if (bytesfilled == 0) {
            r.status = readstatus::SOCKETFIN;
            return r;
        }

        readbuf.produceindex += static_cast<size_t>(bytesfilled);
    }
}

void closefd(int fd) {
    #if defined(_WIN32) || defined(_WIN64)
        _close(fd);
    #else
        close(fd);
    #endif
}

void closesockethandle(sockhandle s) {
    #if defined(_WIN32) || defined(_WIN64) 
        closesocket(s);
    #else
        close(s);
    #endif
}

std::optional<sockhandle> getsockhandle(socktype type,const char * port) {
    addrinfo hints,*res,*p;
    memset(&hints,0,sizeof hints);

    hints.ai_family = AF_INET;
    if (type == socktype::TCP) hints.ai_socktype = SOCK_STREAM;
    else if (type == socktype::UDP) hints.ai_socktype = SOCK_DGRAM;

    hints.ai_flags = AI_PASSIVE;
    int status;

    if ((status = getaddrinfo(nullptr,port,&hints,&res)) != 0) {
        LOGERROR("gaierr: %s",gai_strerror(status));
        return std::nullopt;
    }

    sockhandle finalsocket;
    int yes = 1;

    int errnum;
    for (p = res; p != nullptr; p = p->ai_next) {
        if ((finalsocket = socket(p->ai_family,p->ai_socktype,p->ai_protocol)) == invalidsocket) {
            errnum = getlastsockerror();
            LOGWARNINGNUM(errnum,"socket() call failed");
            continue;
        }
        //windows has the 4th argument as const char *

        if (setsockopt(finalsocket,SOL_SOCKET,reuseaddroption,reinterpret_cast<const char *>(&yes),sizeof yes) == sockerr) {
            int errnum = getlastsockerror();
            LOGWARNINGNUM(errnum, "setsockopt() failed");
            closesockethandle(finalsocket);
            continue;
        }
        if (bind(finalsocket,p->ai_addr,p->ai_addrlen) == sockerr) {
            int errnum = getlastsockerror();
            LOGWARNINGNUM(errnum,"bind() failed");
            closesockethandle(finalsocket);
            continue;
        }

        break;
    }

    if (p == nullptr) {
        freeaddrinfo(res);
        return std::nullopt;
    }

    freeaddrinfo(res);
    return finalsocket;
}

int sockinit() {
    #if defined(_WIN32) || defined(_WIN64)
        WSADATA dat;
        return WSAStartup(MAKEWORD(2,2),&dat);

    #else
        return 0;
    #endif
}

void sockcleanup() {
    #if defined(_WIN32) || defined(_WIN64)
        WSACleanup();
    #else
        return;
    #endif
}

bool sockerristimedout(int errnum) {
    #if defined(_WIN32) || defined(_WIN64)
        return (errnum == WSAETIMEDOUT || errnum == WSAEWOULDBLOCK);
    #else
        return (errnum == EAGAIN || errnum == EWOULDBLOCK);
    #endif
}

setnbresult setnb(sockhandle s) {
    setnbresult res;
    #if defined(_WIN32) || defined(_WIN64)
        u_long yes = 1;
        int status = ioctlsocket(s,FIONBIO,&yes);
        if (status == sockerr) {
            res.errcode = WSAGetLastError();
            res.success = false;
        }
        else res.success = true;
        return res;
    #else 
        int flags;
        if ((flags = fcntl(s,F_GETFL,0)) == sockerr) {
            res.errcode = errno;
            res.success = false;
            return res;
        }

        if (fcntl(s,F_SETFL,flags | O_NONBLOCK) == sockerr) {
            res.errcode = errno;
            res.success = false;
            return res;
        }

        res.success = true;
    #endif
    return res;
}

