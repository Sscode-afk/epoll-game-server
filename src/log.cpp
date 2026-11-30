#include "log.h"
#include "timer.h"
#include <stdio.h>
#include <cstring>
#include <mutex>
#include <netcompatibility.h>
#include <cstdarg>
#include <ctime>

#if defined(_WIN32) || defined(_WIN64)
    #include <io.h>
    #include <windows.h>
#else
    #ifndef _GNU_SOURCE
        #define _GNU_SOURCE
    #endif
    #include <unistd.h>
#endif

static std::mutex logmtx;

void setloglevel(loglevel lvl) {
    std::lock_guard<std::mutex> lck(logmtx);
    lglvl = lvl;
}

void setlogfd(int fd) {
    std::lock_guard<std::mutex> lck(logmtx);
    logfd = fd;
}

const char * getloglevel(loglevel lvl) {
    switch(lvl) {
        case loglevel::ERR : {
            return "ERROR";
        }
        case loglevel::WARNING : {
            return "WARNING";
        }
        case loglevel::INFO : {
            return "INFO";
        }
        case loglevel::DEBUG : {
            return "DEBUG";
        }
    }

    return "?";
}

struct appender {
    private:
        char buf[1024];
        size_t n = 0;
        size_t cap = sizeof buf - 1;

    public:
        size_t getcap() {
            return cap;
        }

        LOGFORMAT(2,3) //2-3 because in a member function, 1st parameter becomes 'this'
        void append(const char * fmt,...) {
            if (n >= cap) return; //runs only if space left

            va_list args;
            va_start(args,fmt);

            int k = vsnprintf(buf + n,cap - n,fmt,args);
            va_end(args);

            if (k > 0) n += static_cast<size_t>(k);
        }

        void append_v(const char * fmt,va_list args) {
            if (n >= cap) return;

            int k = vsnprintf(buf+n,cap-n,fmt,args);

            if (k > 0) n+= static_cast<size_t>(k);
        }

        void done() {
            if (n>=cap) {
                n = cap;
                const char * ellipses = "...";
                size_t count = 3;

                if (cap < 3) count = cap;
                memcpy(buf + n - count,ellipses,count);
            }

            buf[n] = '\n';
            #if defined(_WIN32) || defined(_WIN64)
                int written = _write(logfd,buf,static_cast<unsigned int>(n+1));
            #else
                int written = write(logfd,buf,n+1);
            #endif
        }
};

void errcodeformattedstring(int errnum,appender& a) {
    //in accordance with GNU, strerror_r returns a const char *, POSIX based environments return an int
    //for errors not in the internal error string table, the temp buffer is filled with unknown err string
    char tempbuf[256];
    #if defined(_WIN32) || defined(_WIN64)
        uint32_t len = FormatMessageA(
            FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
            nullptr,
            static_cast<uint32_t>(errnum),
            MAKELANGID(LANG_NEUTRAL,SUBLANG_DEFAULT),
            tempbuf,
            static_cast<uint32_t>(sizeof tempbuf),
            nullptr
        );

        if (len == 0) {
            snprintf(tempbuf,sizeof tempbuf,"Unknown winsock error with code: %d",errnum);
        }
        else {
            while (len > 0 && (tempbuf[len - 1] == '\r' || tempbuf[len - 1] == '\n')) {
                len--;
            }
            tempbuf[len] = '\0';
        }

        a.append(" (%d: %s)",errnum,tempbuf);
    #else 
        #if defined(__GLIBC__) && defined(__USE_GNU)
            a.append(" (%d: %s)",errnum,strerror_r(errnum,tempbuf,sizeof tempbuf));
        #else
            int errwrite = strerror_r(errnum,tempbuf,sizeof tempbuf);
            if (errwrite != 0) {
                snprintf(tempbuf,sizeof tempbuf,"Could not specify error");
            }
            a.append(" (%d: %s)",errnum,tempbuf);
        #endif
    #endif    
}

bool getlocaltime(tm& buf) {
    time_t now = time(nullptr);
    #if defined(_WIN32) || defined(_WIN64)
        //returns 0 on success and an error code otherwise
        return localtime_s(&buf,&now) == 0;
    #else
        //returns nullptr on failure
        return localtime_r(&now,&buf);
    #endif
}

void vlog_write(loglevel lvl,int errnum,const char * file,int line,const char * fmt,va_list args) {
    appender log;

    if (log.getcap() <=0) {
        fprintf(stderr,"Invalid buffer cap size: %zu",log.getcap());
        return;
    }

    tm tmbuf;
    if (getlocaltime(tmbuf)) {
        //small time buffer
        char timechar[32];
        size_t z = strftime(timechar,sizeof timechar,"%d/%m/%Y, %H:%M:%S ",&tmbuf);

        if (z == 0) {
            log.append("Time(?) ");
        }

        else {
            log.append("%s",timechar);
        }        

    }
    else log.append("Time(?) ");

    log.append("%s - %s:%d ",getloglevel(lvl),file,line);
    log.append_v(fmt,args);

    if (errnum > 0) {
        errcodeformattedstring(errnum,log);
    }

    log.done();
}

void log_write(loglevel lvl,const char * file,int line,const char * fmt,...) {
    va_list args;
    va_start(args,fmt);

    {
        std::lock_guard<std::mutex> lck(logmtx);
        vlog_write(lvl,-1,file,line,fmt,args);
    }

    va_end(args);
}

void log_write(loglevel lvl,int errnum,const char * file,int line,const char * fmt,...) {
    va_list args;
    va_start(args,fmt);
    {
        std::lock_guard<std::mutex> lck(logmtx);
        vlog_write(lvl,errnum,file,line,fmt,args);
    }
    va_end(args);
}