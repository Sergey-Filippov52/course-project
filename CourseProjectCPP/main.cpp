#include "Game.hpp"
#include <iostream>

int main() {
    setlocale(LC_ALL, "Russian");
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    chess::Game game;
    game.Setup();
    game.Run();

    return 0;
}