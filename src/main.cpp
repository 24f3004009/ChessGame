#include "Game.hpp"

#include <exception>
#include <filesystem>
#include <iostream>

int main(int argc, char** argv)
{
    try
    {
        const auto directory = argc ? std::filesystem::absolute(argv[0]).parent_path()
                                    : std::filesystem::current_path();
        chess::Game game(directory / "assets");
        game.run();
    }
    catch (const std::exception& error)
    {
        std::cerr << "Could not start Chess: " << error.what() << '\n';
        return 1;
    }
}
