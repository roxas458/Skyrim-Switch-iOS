#include "port/game_data.hpp"
#include <iostream>
int main(int argc, char** argv) {
    if (argc != 2) { std::cerr << "Usage: game_data_scan <extracted-data-directory>\n"; return 2; }
    try {
        auto m = port::scanGameData(std::filesystem::u8path(argv[1]));
        std::cout << port::manifestJson(m);
        return m.candidate() ? 0 : 1;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n'; return 2;
    }
}
