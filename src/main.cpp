#include "AudioPlayer.h"
#include <iostream>
#include <string>

int main() {
    std::string filename;

    std::cout << "Enter audio file path: ";
    std::getline(std::cin, filename);

    if (filename.empty()) {
        std::cerr << "No file specified\n";
        return 1;
    }

    std::cout << "Starting audio player...\n";

    AudioPlayer player;
    player.play(filename);

    std::cout << "Press Enter to exit...";
    std::cin.get();

    return 0;
}
