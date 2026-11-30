#include "game.h"
#include "clientsettings.h"
#include <SFML/Graphics.hpp>
#include "net.h"
#include "state.h"


Game::Game() : window(sf::VideoMode({config::screenwidth,config::screenheight}),"Game",sf::Style::Titlebar | sf::Style::Close) {
    window.setFramerateLimit(120);
    window.setVerticalSyncEnabled(true);
    sockinit();
    currentstate = std::make_unique<Init>(stateident::INIT);
};

void Game::changestate(transitionrequest& t) {
    if (currentstate->identifier != t.from) return;
    if (t.from == stateident::INIT) {
        switch (t.to) {
            case stateident::AUTH : {
                currentstate = std::make_unique<Auth>();
            }
        }
    }
}

void Game::checkerr() {
    if (err == clienterr::NONE) return;
    const char * msg;
    switch (err) {
        case clienterr::NETWORK : {
            msg = "Some network error occured.";
            break;
        }
        case clienterr::SERVERDOWN : {
            msg = "Server down.";
            break;
        }
        default : {
            CLIENTFAIL("UNKNOWN err state set");
        }
    }

    currentstate = std::make_unique<Error>(msg,stateident::ERR);
}
void Game::run() {
    while (window.isOpen()) {
        checkerr();
        
        if (currentstate->pendingrequest) {
            changestate(currentstate->pendingrequest.value());
        }
        while (auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
            currentstate->handlevents(event,window);
        }

        currentstate->handlelogic(window);
        currentstate->handledisplay(window);
        window.display();
    }
}

//Init not needed, will update
bool Game::init() {
    std::optional<sockhandle> udphandle = getsockhandle(socktype::UDP,config::updbroadcastport);
    if (!udphandle) return false;
    UDPbroadcastfd = *udphandle;
    return true;
}

Game::~Game() {
    if (logfd >= 0) {
        closefd(logfd);
    }
    if (UDPbroadcastfd >= 0) {
        closesockethandle(UDPbroadcastfd);
    }
    sockcleanup();
}