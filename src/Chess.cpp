#include "Chess.hpp"

#include <algorithm>

namespace chess
{
char Chess::piece(int square) const
{
    const auto* occupant = current.at(square);
    return occupant ? occupant->symbol() : '.';
}

std::vector<Move> Chess::legalMoves(int from) const
{
    if (outcome != Result::Playing)
        return {};
    return current.legalMoves(from);
}

bool Chess::play(Move move)
{
    if (outcome != Result::Playing)
        return false;

    Board next = current;
    if (!next.play(move))
        return false;

    previous.push_back(current);
    history.push_back(move);
    current = next;
    outcome = evaluate();
    return true;
}

void Chess::undo()
{
    if (previous.empty())
        return;
    current = previous.back();
    previous.pop_back();
    history.pop_back();
    outcome = Result::Playing;
}

Result Chess::evaluate() const
{
    bool hasMove = false;
    for (int i = 0; i < 64 && !hasMove; ++i)
        hasMove = !current.legalMoves(i).empty();
    if (!hasMove)
        return inCheck() ? Result::Checkmate : Result::Stalemate;

    if (current.insufficientMaterial())
        return Result::Material;
    if (current.quietPlies() >= 100)
        return Result::FiftyMoves;
    if (std::count_if(previous.begin(), previous.end(), [this](const Board& past) {
            return current.samePosition(past);
        }) >= 2)
        return Result::Repetition;
    return Result::Playing;
}
}
