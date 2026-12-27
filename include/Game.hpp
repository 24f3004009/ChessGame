#pragma once

#include "Chess.hpp"

#include <SFML/Graphics.hpp>
#include <filesystem>
#include <map>
#include <string>

namespace chess
{
class Game
{
public:
    explicit Game(const std::filesystem::path& assets);
    void run();

private:
    sf::RenderWindow window;
    sf::Font font;
    std::map<char, sf::Texture> textures;
    Chess game;
    int selected = -1;
    std::vector<Move> choices;
    std::optional<Move> promotion;

    void click(sf::Vector2f point);
    void key(sf::Keyboard::Key code);
    void clearSelection();
    void promote(char type);
    void draw();
    void drawBoard();
    void drawPanel();
    void rectangle(sf::FloatRect bounds, sf::Color color);
    void label(const std::string& text, sf::Vector2f pos, unsigned size, sf::Color color);
    void drawPiece(char piece, sf::Vector2f pos);
};
}
