#pragma once
#include "objects.h"
#include "settings.h"
#include "netcompatibility.h"

enum class readstatus {ERR,READBUFFERFULL,DONE,SOCKETFIN};
enum class sendbytesstatus {ERR,SENDBUFFERFULL,BYTESSENT};
enum class flushstatus {ERR,PARTIALFLUSH,FULLFLUSH,SOSENDBUFFERFULL};
enum class fillmessagestatus {APPLICATIONBUFFERFULL,SOCKETBUFFERFULL,PARTIALFLUSH,FULLFLUSH,ERR,INVALID};

struct sendbytesresult {
    sendbytesstatus status = sendbytesstatus::BYTESSENT;
    size_t bytessent = 0;
    int errcode = -1;
};

struct readresult {
    readstatus status;
    int errcode = -1;
};

struct flushresult {
    flushstatus status;
    int errcode = -1;
};

struct fillmessageresult {
    fillmessagestatus status;
    int errcode = -1;
};

readresult fillreadbuffer(sockhandle s,networkreadbuffer& readbuf);
sendbytesresult sendbytes(sockhandle s,socksize_t tosend,circularwritebuffer& buf);
flushresult flushbytes(sockhandle s,circularwritebuffer& buf);

template <typename Payload>
fillmessageresult fillwritebuffer(Payload& data,circularwritebuffer& buf,sockhandle s) {
    //all fields of data are trivially copyable. sender handles the endianness of data fields
    uint32_t payloadsize = sizeof data;
    fillmessageresult res;
    
    payloadsize = htonl(payloadsize);
    if (!buf.writebytes(&payloadsize,sizeof payloadsize) || !buf.writebytes(&data,sizeof data)) {
        res.status = fillmessagestatus::APPLICATIONBUFFERFULL;
        return res;
    }
    flushresult fres = flushbytes(s,buf);  

    switch(fres.status) {
        case flushstatus::ERR : {
            res.errcode = fres.errcode;
            res.status = fillmessagestatus::ERR;
            break;
        }
        case flushstatus::SOSENDBUFFERFULL : {
            res.status = fillmessagestatus::SOCKETBUFFERFULL;
            break;
        }
        case flushstatus::PARTIALFLUSH : {
            res.status = fillmessagestatus::PARTIALFLUSH;
            break;
        }
        case flushstatus::FULLFLUSH : {
            res.status = fillmessagestatus::FULLFLUSH;
            break;
        }
        default : {
            res.status = fillmessagestatus::INVALID;
            break;
        }
    }

    return res;
}

setnbresult setnb(sockhandle s);
std::optional<sockhandle> getsockhandle(socktype type,const char * port);