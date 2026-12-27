#pragma once

#include <vector>

namespace chess
{
class Board;

enum class Color { White, Black };
enum class PieceType : char
{
    Pawn = 'p', Knight = 'n', Bishop = 'b', Rook = 'r', Queen = 'q', King = 'k'
};

struct Move
{
    int from;
    int to;
    char promotion = 0; // Lowercase q, r, b or n in coordinate notation.
};

class Piece
{
public:
    Piece(PieceType type, Color color, int square, bool moved = false)
        : type_(type), color_(color), square_(square), moved_(moved) {}

    PieceType type() const { return type_; }
    Color color() const { return color_; }
    int square() const { return square_; } // a8 = 0, h1 = 63
    char file() const { return static_cast<char>('a' + square_ % 8); }
    int rank() const { return 8 - square_ / 8; }
    bool hasMoved() const { return moved_; }
    char symbol() const;

    // Attacks include defended squares, even when the piece is pinned.
    bool attacks(const Board& board, int to) const;
    std::vector<Move> legalMoves(const Board& board) const;

private:
    PieceType type_;
    Color color_;
    int square_;
    bool moved_;

    bool canReach(const Board& board, int to) const;
};
}
