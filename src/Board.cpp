#include "Board.hpp"

#include <algorithm>
#include <cstdlib>

namespace chess
{
namespace
{
Color opposite(Color side)
{
    return side == Color::White ? Color::Black : Color::White;
}

int homeRow(Color side)
{
    return side == Color::White ? 56 : 0;
}
}

Board::Board()
{
    constexpr PieceType backRank[] = {
        PieceType::Rook, PieceType::Knight, PieceType::Bishop, PieceType::Queen,
        PieceType::King, PieceType::Bishop, PieceType::Knight, PieceType::Rook
    };
    for (Color side : {Color::Black, Color::White})
    {
        for (int file = 0; file < 8; ++file)
        {
            const int home = homeRow(side) + file;
            const int pawn = home + (side == Color::White ? -8 : 8);
            squares[home].emplace(backRank[file], side, home);
            squares[pawn].emplace(PieceType::Pawn, side, pawn);
        }
    }
}

const Piece* Board::at(int square) const
{
    if (square < 0 || square >= 64 || !squares[square])
        return nullptr;
    return &*squares[square];
}

const Piece* Board::at(char file, int rank) const
{
    if (file < 'a' || file > 'h' || rank < 1 || rank > 8)
        return nullptr;
    return at((8 - rank) * 8 + (file - 'a'));
}

bool Board::attacked(int square, Color by) const
{
    for (const auto& piece : squares)
        if (piece && piece->color() == by && piece->attacks(*this, square))
            return true;
    return false;
}

bool Board::inCheck(Color side) const
{
    for (const auto& piece : squares)
        if (piece && piece->color() == side && piece->type() == PieceType::King)
            return attacked(piece->square(), opposite(side));
    return false;
}

bool Board::castlingRight(Color side, bool kingSide) const
{
    const auto* king = at(homeRow(side) + 4);
    const auto* rook = at(homeRow(side) + (kingSide ? 7 : 0));
    return king && king->color() == side && king->type() == PieceType::King && !king->hasMoved() &&
           rook && rook->color() == side && rook->type() == PieceType::Rook && !rook->hasMoved();
}

bool Board::canCastle(Color side, bool kingSide) const
{
    if (!castlingRight(side, kingSide) || inCheck(side))
        return false;

    const int king = homeRow(side) + 4;
    const int rook = homeRow(side) + (kingSide ? 7 : 0);
    const int step = kingSide ? 1 : -1;
    for (int i = king + step; i != rook; i += step)
        if (at(i))
            return false;

    // The destination is tested by the normal king-safety simulation.
    return !attacked(king + step, opposite(side));
}

std::vector<Move> Board::legalMoves(int from) const
{
    if (const auto* piece = at(from))
        return piece->legalMoves(*this);
    return {};
}

void Board::applyUnchecked(Move move)
{
    const auto [from, to, promotion] = move;
    const PieceType type = at(from)->type();
    const bool pawn = type == PieceType::Pawn;
    halfmoveClock = pawn || at(to) ? 0 : halfmoveClock + 1;

    if (pawn && to == enPassant)
        squares[to + (sideToMove == Color::White ? 8 : -8)].reset();

    if (type == PieceType::King && std::abs(to - from) == 2)
    {
        const int rook = homeRow(sideToMove) + (to > from ? 7 : 0);
        const int destination = (from + to) / 2;
        squares[rook].reset();
        squares[destination].emplace(PieceType::Rook, sideToMove, destination, true);
    }

    squares[from].reset();
    squares[to].emplace(promotion ? static_cast<PieceType>(promotion) : type, sideToMove, to, true);
    enPassant = pawn && std::abs(to - from) == 16 ? (from + to) / 2 : -1;
    sideToMove = opposite(sideToMove);
}

bool Board::hasEnPassantCapture() const
{
    const int pawn = enPassant + (sideToMove == Color::White ? 8 : -8);
    for (int from : {pawn - 1, pawn + 1})
    {
        const auto* candidate = at(from);
        if (from / 8 != pawn / 8 || !candidate || candidate->type() != PieceType::Pawn)
            continue;
        for (Move move : legalMoves(from))
            if (move.to == enPassant)
                return true;
    }
    return false;
}

bool Board::play(Move move)
{
    const auto choices = legalMoves(move.from);
    if (std::none_of(choices.begin(), choices.end(), [move](Move candidate) {
            return candidate.to == move.to && candidate.promotion == move.promotion;
        }))
        return false;

    applyUnchecked(move);
    // Only an available capture makes a position distinct for repetition.
    if (enPassant != -1 && !hasEnPassantCapture())
        enPassant = -1;
    return true;
}

bool Board::samePosition(const Board& other) const
{
    if (sideToMove != other.sideToMove || enPassant != other.enPassant)
        return false;

    // A knight returning home has moved, but that does not change its rights.
    for (Color side : {Color::White, Color::Black})
        for (bool kingSide : {false, true})
            if (castlingRight(side, kingSide) != other.castlingRight(side, kingSide))
                return false;

    for (int i = 0; i < 64; ++i)
    {
        const auto* a = at(i);
        const auto* b = other.at(i);
        if (!a || !b)
        {
            if (a != b) return false;
        }
        else if (a->type() != b->type() || a->color() != b->color())
            return false;
    }
    return true;
}

bool Board::insufficientMaterial() const
{
    int knights = 0;
    std::optional<int> bishopColor;
    for (const auto& piece : squares)
    {
        if (!piece || piece->type() == PieceType::King)
            continue;
        if (piece->type() == PieceType::Knight)
            ++knights;
        else if (piece->type() == PieceType::Bishop)
        {
            const int i = piece->square();
            const int color = (i / 8 + i % 8) % 2;
            if (bishopColor && *bishopColor != color)
                return false;
            bishopColor = color;
        }
        else
            return false;
    }
    return knights == 0 || (knights == 1 && !bishopColor);
}
}
