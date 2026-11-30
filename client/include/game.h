#include <SFML/Graphics.hpp>
#include "state.h"
#include "memory"
#include "netcompatibility.h"
class Game {
    public:
        sf::RenderWindow window;
        Game();
        ~Game();
        bool init();
        void run();
        void checkerr();
    private:
        sockhandle UDPbroadcastfd = 0;
        std::unique_ptr<State> currentstate;
        void changestate(transitionrequest& t);
};