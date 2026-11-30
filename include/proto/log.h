#pragma once
#include <cstdarg>
#include <stdlib.h>
#if defined(__GNUC__) || defined(__clang__)
	#define LOGFORMAT(fmtindex,firstargindex) __attribute__((format(printf,fmtindex,firstargindex)))
#else
	#define LOGFORMAT(fmtindex,firstargindex)
#endif

#define LOGERROR(fmt,...) do { if(loglevel::ERR >= lglvl) { log_write(loglevel::ERR,__FILE__,__LINE__,fmt __VA_OPT__(,) __VA_ARGS__); } } while(0)
#define LOGERRORNUM(errnum,fmt,...) do { if(loglevel::ERR >= lglvl) { log_write(loglevel::ERR,(errnum),__FILE__,__LINE__,fmt __VA_OPT__(,) __VA_ARGS__); } } while(0)
#define LOGWARNING(fmt,...) do { if(loglevel::WARNING >= lglvl) { log_write(loglevel::WARNING,__FILE__,__LINE__,fmt __VA_OPT__(,) __VA_ARGS__); } } while(0)
#define LOGWARNINGNUM(errnum,fmt,...) do { if(loglevel::WARNING >= lglvl) { log_write(loglevel::WARNING,(errnum),__FILE__,__LINE__,fmt __VA_OPT__(,) __VA_ARGS__); } } while(0)
#define LOGINFO(fmt,...) do { if(loglevel::INFO >= lglvl) { log_write(loglevel::INFO,__FILE__,__LINE__,fmt __VA_OPT__(,) __VA_ARGS__); } } while(0) 
#define LOGDEBUG(fmt,...) do { if(loglevel::DEBUG >= lglvl) { log_write(loglevel::DEBUG,__FILE__,__LINE__,fmt __VA_OPT__(,) __VA_ARGS__); } } while(0)

//without ##__VA_ARGS__, if nothing is passed to the assert macro in its stead, it will fail to compile
#define SERVERASSERT(cond,fmt,...) do { if(!(cond)) { LOGERROR("Invariant failed ( %s ):" fmt,#cond __VA_OPT__(,) __VA_ARGS__); std::abort();}} while(0)
#define SERVERFAIL(...) do { LOGERROR(__VA_ARGS__); std::abort(); } while(0) 

enum class loglevel {DEBUG = 0, INFO = 1, WARNING = 2, ERR = 3};
inline loglevel lglvl = loglevel::DEBUG;

void setloglevel(loglevel lvl);
const char * getloglevel(loglevel lvl);

inline int logfd = 2;
void setlogfd(int fd);

void vlog_write(loglevel lvl,int errnum,const char * file,int line,const char * fmt,va_list args);

LOGFORMAT(4,5)
void log_write(loglevel lvl,const char * file,int line,const char * fmt,...);

LOGFORMAT(5,6)
void log_write(loglevel lvl,int errnum,const char * file,int line,const char * fmt,...);