#pragma once
#include <chrono>
#include <stdint.h>
#include "log.h"
#include <inttypes.h>

enum class timerprecision {MILLI,MICRO};
inline uint64_t now(timerprecision type = timerprecision::MILLI) {
    auto timesincestart = std::chrono::steady_clock::now().time_since_epoch();
    if (type == timerprecision::MILLI) return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(timesincestart).count());
    return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(timesincestart).count());
}

struct measure_t {
    public:
        uint64_t current;
        timerprecision mtype;
        const char * val;

        bool logged = false;
        measure_t(const char * task,timerprecision type = timerprecision::MILLI) {
            current = now(type);
            mtype = type;
            val = task;
        }
        ~measure_t() {
            if (!logged) log();
        }
        void end() {
            log();
            logged = true;
        }
        void log() {
            current = now(mtype) - current;
            const char * unit = (mtype == timerprecision::MILLI ? "ms":"µs");
            LOGINFO("%s took: %" PRIu64 " %s.",val,current,unit);
        }
};
