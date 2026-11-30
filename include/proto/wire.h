#pragma once
#include <stdint.h>
#include "settings.h"

namespace messages {
    #pragma pack(push,1)
    struct authpacket {
        uint8_t type = 2;
        char username[network::maxcredentialsize + 1];
        char password[network::maxcredentialsize + 1];
    };
    struct signuppacket {
        uint8_t type = 1;
        char username[network::maxcredentialsize + 1]; 
        char password[network::maxcredentialsize + 1];
        char email[network::maxemailsize + 1];
    };

    struct serversignupresponse {
        uint8_t type = 5;
        uint8_t result = 0;
        serversignupresponse(network::servresponse response) {
            result = static_cast<uint8_t>(response);
        }
    };
    struct serverloginresponse {
        uint8_t type = 6;
        uint8_t result;
        serverloginresponse(network::servresponse response) {
            result = static_cast<uint8_t>(response);
        }
    };

    struct servershutdownpacket {
        uint8_t type = 10;
    };

    struct servernewconntakeoverpacket {
        uint8_t type = 11;
    };

    struct serversessiontokenpacket {
        uint8_t type = 12;
        uint8_t token[32];
    };

    struct serverlobbyinfo {
        char username[network::maxcredentialsize + 1];
        char email[network::maxemailsize + 1];
        uint64_t emblems;
    };

    struct clientudpdiscoverypacket {
        uint8_t type = 20;
    };

    struct serverudpresponse {
        uint8_t type = 21;
    };

    #pragma pack(pop)
}