#pragma once
#include "StandardCharAdapter.h"
#include "../../FourXFour.h"

class FourXFourAdapter : public StandardCharAdapter<FourXFourBoard> {
public:
    FourXFourAdapter() : StandardCharAdapter<FourXFourBoard>('X', 'O') {}

    bool submitMove(const MoveInput& input) override {
        auto* eng = getEngine();
        if (!eng || eng->get_status() != bgf::GameStatus::IN_PROGRESS) return false;
        if (!input.sourcePos.has_value()) return false;

        char sym = eng->get_current_player().get_symbol();
        bgf::Move<char> move(input.targetRow, input.targetCol, sym,
                             input.sourcePos->first, input.sourcePos->second);
        return eng->submit_move(move);
    }

    std::vector<LegalMoveHint> getLegalMoves(std::optional<std::pair<int, int>> selectedCell) const override {
        std::vector<LegalMoveHint> hints;
        auto* eng = getEngine();
        if (!eng || !selectedCell.has_value()) return hints;

        char sym = eng->get_current_player().get_symbol();
        for (const auto& m : eng->get_board().get_valid_moves(sym)) {
            if (m.has_origin() && m.get_origin().value() == *selectedCell) {
                hints.push_back({ *selectedCell, { m.get_x(), m.get_y() } });
            }
        }
        return hints;
    }
};
