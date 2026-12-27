#include "Chess.hpp"

#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

using namespace chess;

void expect(bool ok, const std::string& message)
{
    if (!ok)
    {
        std::cerr << "Failed: " << message << '\n';
        std::exit(1);
    }
}

int square(const char* name)
{
    return ('8' - name[1]) * 8 + name[0] - 'a';
}

bool play(Chess& game, const std::string& text)
{
    return game.play({square(text.data()), square(text.data() + 2), text[4]});
}

Chess sequence(const std::string& moves)
{
    Chess game;
    std::istringstream input(moves);
    for (std::string text; input >> text;)
        expect(play(game, text), text + " in " + moves);
    return game;
}

int perft(Chess& game, int depth)
{
    int nodes = 0;
    for (int i = 0; i < 64; ++i)
    {
        const auto choices = game.legalMoves(i);
        if (depth == 1)
            nodes += static_cast<int>(choices.size());
        else
            for (Move move : choices)
            {
                expect(game.play(move), "generated move");
                nodes += perft(game, depth - 1);
                game.undo();
            }
    }
    return nodes;
}

int main()
{
    Chess game;
    const Board& board = game.board();
    int occupied = 0;
    for (int i = 0; i < 64; ++i)
    {
        if (const Piece* piece = board.at(i))
        {
            ++occupied;
            expect(piece->square() == i && board.at(piece->file(), piece->rank()) == piece,
                   "piece coordinates match board");
            expect(!piece->hasMoved(), "initial movement flags");
        }
    }
    expect(occupied == 32 && !board.at('i', 4) && !board.at('a', 0), "board boundaries");
    const Piece* pawn = board.at('e', 2);
    expect(pawn && pawn->type() == PieceType::Pawn && pawn->color() == Color::White &&
           pawn->legalMoves(board).size() == 2, "white pawn opening moves");
    expect(board.at('b', 8)->legalMoves(board).empty(), "wrong side to move");
    expect(play(game, "e2e4") && !board.at('e', 2) && board.at('e', 4)->hasMoved() &&
           board.at('e', 4)->rank() == 4, "piece relocation");
    game.undo();
    expect(!board.at('e', 2)->hasMoved() && !board.at('e', 4), "undo movement flags");

    expect(perft(game, 3) == 8902, "opening move tree");
    expect(!play(game, "e7e5") && !play(game, "a1a4"), "turn and blocked path");
    game = sequence("f2f3 e7e5 g2g4 d8h4");
    expect(game.result() == Result::Checkmate && !play(game, "a2a3"), "mate ends game");
    game.undo();
    expect(play(game, "d8h4"), "undo mate");

    game = sequence("e2e4 a7a6 e4e5 d7d5");
    expect(play(game, "e5d6") && game.piece(square("d5")) == '.', "en passant");
    game.undo();
    expect(play(game, "g1f3") && play(game, "a6a5") && !play(game, "e5d6"), "expired en passant");

    game = sequence("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 e1g1");
    expect(game.piece(square("f1")) == 'R' && game.piece(square("h1")) == '.', "castle");
    expect(board.at('f', 1)->hasMoved() && board.at('g', 1)->hasMoved(), "both castle pieces moved");
    game.undo();
    expect(play(game, "h1g1") && play(game, "a7a6") && play(game, "g1h1") &&
           play(game, "a6a5") && !play(game, "e1g1"), "rook cannot regain castling rights");

    game = sequence("a2a4 h7h5 a4a5 h5h4 a5a6 h4h3 a6b7 h3g2");
    expect(!play(game, "b7a8") && play(game, "b7a8n") && game.piece(0) == 'N', "underpromotion");
    expect(board.at('a', 8)->type() == PieceType::Knight && board.at('a', 8)->hasMoved(),
           "promotion updates piece type");
    game = sequence("g1f3 g8f6 f3g1 f6g8 g1f3 g8f6 f3g1 f6g8");
    expect(game.result() == Result::Repetition, "repetition");
    game = sequence("e2e3 a7a5 d1h5 a8a6 h5a5 h7h5 a5c7 a6h6 h2h4 f7f6 c7d7 e8f7 d7b7 d8d3 b7b8 d3h7 b8c8 f7g6 c8e6");
    expect(game.result() == Result::Stalemate, "stalemate");
    std::cout << "Chess tests passed\n";
}
