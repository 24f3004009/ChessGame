#pragma once

#include "Board.hpp"

namespace chess
{
enum class Result { Playing, Checkmate, Stalemate, Material, Repetition, FiftyMoves };

class Chess
{
public:
    const Board& board() const { return current; }
    char piece(int square) const; // Text representation for existing callers.
    bool whiteTurn() const { return current.turn() == Color::White; }
    bool inCheck() const { return current.inCheck(current.turn()); }
    std::vector<Move> legalMoves(int from) const;
    bool play(Move move);
    void undo();
    Result result() const { return outcome; }
    const std::vector<Move>& moves() const { return history; }

private:
    Board current;
    std::vector<Board> previous;
    std::vector<Move> history;
    Result outcome = Result::Playing;

    Result evaluate() const;
};
}
