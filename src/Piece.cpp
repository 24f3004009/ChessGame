#include "Piece.hpp"
#include "Board.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <string_view>

namespace chess
{
char Piece::symbol() const
{
    const char letter = static_cast<char>(type_);
    return color_ == Color::White ? static_cast<char>(std::toupper(letter)) : letter;
}

bool Piece::attacks(const Board& board, int to) const
{
    if (to < 0 || to >= 64 || square_ == to)
        return false;

    const int dx = to % 8 - square_ % 8;
    const int dy = to / 8 - square_ / 8;
    const int x = std::abs(dx), y = std::abs(dy);
    switch (type_)
    {
        case PieceType::Pawn:
            return x == 1 && dy == (color_ == Color::White ? -1 : 1);
        case PieceType::Knight:
            return x * y == 2;
        case PieceType::King:
            return std::max(x, y) == 1;
        case PieceType::Bishop:
            if (x != y) return false;
            break;
        case PieceType::Rook:
            if (x && y) return false;
            break;
        case PieceType::Queen:
            if (x && y && x != y) return false;
            break;
    }

    const int step = std::clamp(dx, -1, 1) + 8 * std::clamp(dy, -1, 1);
    for (int i = square_ + step; i != to; i += step)
        if (board.at(i))
            return false;
    return true;
}

bool Piece::canReach(const Board& board, int to) const
{
    const Piece* target = board.at(to);
    if (target && (target->color() == color_ || target->type() == PieceType::King))
        return false;

    if (type_ == PieceType::Pawn)
    {
        if (target || to == board.enPassant)
            return attacks(board, to);
        const int step = color_ == Color::White ? -8 : 8;
        return to == square_ + step ||
               (!moved_ && to == square_ + 2 * step && !board.at(square_ + step));
    }

    if (type_ == PieceType::King && !moved_ && std::abs(to - square_) == 2)
        return board.canCastle(color_, to > square_);

    return attacks(board, to);
}

std::vector<Move> Piece::legalMoves(const Board& board) const
{
    const Piece* actual = board.at(square_);
    if (color_ != board.turn() || !actual || actual->color() != color_ ||
        actual->type() != type_ || actual->hasMoved() != moved_)
        return {};

    std::vector<Move> moves;
    for (int to = 0; to < 64; ++to)
    {
        if (!canReach(board, to))
            continue;

        // Simulate the entire move, including the captured en passant pawn or
        // castling rook. All four promotion choices occupy the same square.
        Board next = board;
        next.applyUnchecked({square_, to});
        if (next.inCheck(color_))
            continue;

        if (type_ == PieceType::Pawn && (to < 8 || to >= 56))
        {
            for (char promotion : std::string_view("qrbn"))
                moves.push_back({square_, to, promotion});
        }
        else
            moves.push_back({square_, to});
    }
    return moves;
}
}
