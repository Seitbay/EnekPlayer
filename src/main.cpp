#include "Player.h"
#include <iostream>

int main() {
    Player player;

    std::cout << "Commands:\n";
    std::cout << "  o <file>  - open\n";
    std::cout << "  p         - play\n";
    std::cout << "  e         - pause\n";
    std::cout << "  s         - stop\n";
    std::cout << "  q         - quit\n";

    bool running = true;

    while (running) {
        std::string cmd;
        std::cin >> cmd;

        if (cmd == "o") {
            std::string file;
            std::cin >> file;
            player.open(file);
        }/**/
        else if (cmd == "p") {
            player.play();
        }
        else if (cmd == "e") {
            player.pause();
        }
        else if (cmd == "s") {
            player.stop();
        }
        else if (cmd == "q") {
            running = false;
        }
    }

    std::cout << "END\n";
    std::cin.get();

    return 0;
}
