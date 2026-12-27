#pragma once

#include "Piece.hpp"

#include <array>
#include <optional>

namespace chess
{
// A value snapshot: copying the board preserves every right needed for undo.
class Board
{
public:
    Board();

    const Piece* at(int square) const;
    const Piece* at(char file, int rank) const;
    Color turn() const { return sideToMove; }
    int quietPlies() const { return halfmoveClock; }
    bool inCheck(Color side) const;
    bool insufficientMaterial() const;
    bool samePosition(const Board& other) const;

    std::vector<Move> legalMoves(int from) const;
    bool play(Move move);

private:
    friend class Piece;

    std::array<std::optional<Piece>, 64> squares;
    Color sideToMove = Color::White;
    int enPassant = -1;
    int halfmoveClock = 0;

    bool attacked(int square, Color by) const;
    bool castlingRight(Color side, bool kingSide) const;
    bool canCastle(Color side, bool kingSide) const;
    void applyUnchecked(Move move);
    bool hasEnPassantCapture() const;
};
}
