#include "Game.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <string_view>

namespace chess
{
namespace
{
constexpr float tile = 72.f;
constexpr float edge = 24.f;
const sf::FloatRect board{{edge, edge}, {8 * tile, 8 * tile}};
const sf::FloatRect undoButton{{632, 492}, {184, 44}};
const sf::FloatRect newButton{{632, 548}, {184, 52}};
const sf::FloatRect picker{{168, 276}, {4 * tile, tile}};
constexpr std::string_view promotions = "qrbn";
constexpr sf::Color ink{27, 35, 39};
constexpr sf::Color paper{242, 238, 221};
constexpr sf::Color muted{169, 186, 186};
constexpr sf::Color accent{236, 187, 104};

sf::Vector2f squarePosition(int index)
{
    return {edge + (index % 8) * tile, edge + (index / 8) * tile};
}

std::string coordinate(int index)
{
    return {static_cast<char>('a' + index % 8), static_cast<char>('8' - index / 8)};
}

std::string notation(Move move)
{
    std::string text = coordinate(move.from) + "-" + coordinate(move.to);
    if (move.promotion)
        text += static_cast<char>(std::toupper(move.promotion));
    return text;
}
}

Game::Game(const std::filesystem::path& assets)
    : window(sf::VideoMode({840, 624}), "Chess  |  Local two-player", sf::Style::Titlebar | sf::Style::Close),
      font(assets / "tuffy.ttf")
{
    const std::array<std::string, 6> names{"king", "queen", "rook", "bishop", "knight", "pawn"};
    constexpr std::string_view symbols = "kqrbnp";
    for (std::size_t i = 0; i < names.size(); ++i)
    {
        textures.try_emplace(symbols[i], assets / "pieces" / ("black-" + names[i] + ".png"));
        textures.try_emplace(static_cast<char>(std::toupper(symbols[i])),
                             assets / "pieces" / ("white-" + names[i] + ".png"));
    }
    for (auto& entry : textures)
        entry.second.setSmooth(true);
}

void Game::run()
{
    window.setKeyRepeatEnabled(false);
    draw();
    while (const auto event = window.waitEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            window.close();
            return;
        }
        if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>())
        {
            if (mouse->button == sf::Mouse::Button::Left)
                click(window.mapPixelToCoords(mouse->position));
            else if (mouse->button == sf::Mouse::Button::Right)
                clearSelection();
        }
        else if (const auto* pressed = event->getIf<sf::Event::KeyPressed>())
            key(pressed->code);
        else if (!event->is<sf::Event::FocusGained>() && !event->is<sf::Event::Resized>())
            continue;
        draw();
    }
}

void Game::clearSelection()
{
    choices.clear();
    selected = -1;
    promotion.reset();
}

void Game::promote(char type)
{
    promotion->promotion = type;
    game.play(*promotion);
    clearSelection();
}

void Game::key(sf::Keyboard::Key code)
{
    using Key = sf::Keyboard::Key;
    if (code == Key::Escape)
        clearSelection();
    else if (promotion)
    {
        if (code == Key::Q) promote('q');
        if (code == Key::R) promote('r');
        if (code == Key::B) promote('b');
        if (code == Key::N) promote('n');
    }
    else if (code == Key::U || code == Key::R)
    {
        clearSelection();
        if (code == Key::U)
            game.undo();
        else
            game = Chess{};
    }
}

void Game::click(sf::Vector2f point)
{
    if (promotion)
    {
        if (picker.contains(point))
            promote(promotions[static_cast<int>((point.x - picker.position.x) / tile)]);
        return;
    }
    if (undoButton.contains(point))
        return key(sf::Keyboard::Key::U);
    if (newButton.contains(point))
        return key(sf::Keyboard::Key::R);
    if (!board.contains(point))
        return clearSelection();

    const int square = static_cast<int>((point.y - edge) / tile) * 8 +
                       static_cast<int>((point.x - edge) / tile);
    for (Move move : choices)
    {
        if (move.to != square)
            continue;
        if (move.promotion)
            promotion = move;
        else
        {
            game.play(move);
            clearSelection();
        }
        return;
    }
    const bool deselect = selected == square;
    clearSelection();
    if (!deselect)
    {
        choices = game.legalMoves(square);
        if (!choices.empty())
            selected = square;
    }
}

void Game::rectangle(sf::FloatRect bounds, sf::Color color)
{
    sf::RectangleShape shape(bounds.size);
    shape.setPosition(bounds.position);
    shape.setFillColor(color);
    window.draw(shape);
}

void Game::label(const std::string& text, sf::Vector2f pos, unsigned size, sf::Color color)
{
    sf::Text line(font, text, size);
    line.setPosition(pos);
    line.setFillColor(color);
    window.draw(line);
}

void Game::drawPiece(char piece, sf::Vector2f pos)
{
    sf::Sprite sprite(textures.at(piece));
    const auto size = sprite.getLocalBounds().size;
    const float scale = (tile - 8) / std::max(size.x, size.y);
    sprite.setScale({scale, scale});
    sprite.setPosition(pos + (sf::Vector2f{tile, tile} - size * scale) / 2.f);
    window.draw(sprite);
}

void Game::drawBoard()
{
    const bool check = game.inCheck();
    for (int i = 0; i < 64; ++i)
    {
        const auto pos = squarePosition(i);
        const Piece* piece = game.board().at(i);
        const bool dark = (i / 8 + i % 8) % 2 != 0;
        sf::Color color = dark ? sf::Color{92, 139, 130} : paper;
        if (!game.moves().empty())
        {
            const auto last = game.moves().back();
            if (last.from == i || last.to == i)
                color = dark ? sf::Color{166, 174, 102} : sf::Color{239, 222, 143};
        }
        if (i == selected)
            color = accent;
        if (check && piece && piece->type() == PieceType::King && piece->color() == game.board().turn())
            color = {223, 102, 85};
        rectangle({pos, {tile, tile}}, color);
        if (piece)
            drawPiece(piece->symbol(), pos);
        if (i % 8 == 0)
            label(coordinate(i).substr(1), {8, pos.y + 26}, 14, muted);
        if (i / 8 == 7)
            label(coordinate(i).substr(0, 1), {pos.x + 32, 602}, 14, muted);
    }

    for (Move move : choices)
    {
        if (move.promotion && move.promotion != 'q')
            continue;
        const bool capture = game.board().at(move.to) != nullptr;
        const float radius = capture ? 31.f : 10.f;
        sf::CircleShape marker(radius);
        marker.setPosition(squarePosition(move.to) + sf::Vector2f{36 - radius, 36 - radius});
        marker.setFillColor(capture ? sf::Color::Transparent : sf::Color{26, 54, 52, 125});
        if (capture)
        {
            marker.setOutlineThickness(4);
            marker.setOutlineColor({146, 65, 38, 200});
        }
        window.draw(marker);
    }
}

void Game::drawPanel()
{
    label("CHESS", {632, 16}, 32, paper);
    label("LOCAL  /  TWO PLAYERS", {633, 61}, 14, muted);
    std::string status = game.whiteTurn() ? "White to move" : "Black to move";
    std::string detail = game.inCheck() ? "Check" : "Select a piece";
    if (selected != -1 && !game.inCheck())
        detail = "Choose a destination";
    switch (game.result())
    {
        case Result::Playing: break;
        case Result::Checkmate:
            status = game.whiteTurn() ? "Black wins" : "White wins";
            detail = "Checkmate";
            break;
        case Result::Stalemate: status = "Draw"; detail = "Stalemate"; break;
        case Result::Material: status = "Draw"; detail = "Insufficient material"; break;
        case Result::Repetition: status = "Draw"; detail = "Threefold repetition"; break;
        case Result::FiftyMoves: status = "Draw"; detail = "50-move rule"; break;
    }
    label(status, {632, 104}, 24, accent);
    label(detail, {632, 142}, 17, paper);
    rectangle({{632, 186}, {184, 1}}, {66, 83, 87});
    label("RECENT MOVES", {632, 201}, 14, muted);
    const auto& moves = game.moves();
    const int rows = static_cast<int>((moves.size() + 1) / 2);
    float y = 234;
    for (int row = std::max(0, rows - 8); row < rows; ++row, y += 29)
    {
        label(std::to_string(row + 1) + ".", {632, y}, 15, muted);
        label(notation(moves[2 * row]), {669, y}, 16, paper);
        if (2 * row + 1 < static_cast<int>(moves.size()))
            label(notation(moves[2 * row + 1]), {748, y}, 16, paper);
    }
    rectangle(undoButton, {49, 65, 70});
    label("Undo move     U", {658, 502}, 18, moves.empty() ? muted : paper);
    rectangle(newButton, accent);
    label("New game     R", {658, 562}, 18, ink);
}

void Game::draw()
{
    window.clear(ink);
    drawBoard();
    drawPanel();
    if (promotion)
    {
        rectangle({{0, 0}, {840, 624}}, {10, 16, 20, 165});
        rectangle({{156, 224}, {312, 168}}, ink);
        label("Promote pawn", {234, 232}, 23, paper);
        rectangle(picker, paper);
        for (int i = 0; i < 4; ++i)
        {
            const char type = promotions[i];
            drawPiece(game.whiteTurn() ? static_cast<char>(std::toupper(type)) : type,
                      picker.position + sf::Vector2f{i * tile, 0});
        }
        label("Q, R, B, N   /   Esc to cancel", {201, 357}, 17, muted);
    }
    window.display();
}
}
