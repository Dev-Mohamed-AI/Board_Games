#pragma once
#include "IGameAdapter.h"
#include "../../BoardGame_Framework.h"
#include "../../NumericalTicTacToe.h"
#include <memory>
#include <array>
#include <set>

class NumericalAdapter : public IGameAdapter {
public:
    void initialize(const PlayerSetupConfig& p1, const PlayerSetupConfig& p2) override {
        p1Config_ = p1;
        p2Config_ = p2;
        reset();
    }

    void reset() override {
        board_ = std::make_shared<NumericalTicTacToe>();

        auto makePlayer = [](const PlayerSetupConfig& cfg, int sym, const std::string& fallback)
            -> std::shared_ptr<bgf::Player<int>>
        {
            std::string name = cfg.name.empty() ? fallback : cfg.name;
            if (cfg.typeIndex == 1 || cfg.typeIndex == 2) {
                return std::make_shared<bgf::RandomPlayer<int>>(name, sym);
            }
            return std::make_shared<bgf::Player<int>>(name, sym, bgf::PlayerType::HUMAN);
        };

        players_ = {
            makePlayer(p1Config_, 1, "Player 1 (Odd)"),
            makePlayer(p2Config_, 2, "Player 2 (Even)")
        };

        engine_ = std::make_unique<bgf::GameEngine<int>>(board_, players_, nullptr);
    }

    bool submitMove(const MoveInput& input) override {
        if (!engine_ || engine_->get_status() != bgf::GameStatus::IN_PROGRESS) return false;
        if (!input.payload.has_value() || input.payload->empty()) return false;

        try {
            int num = std::stoi(*input.payload);
            return engine_->submit_move(bgf::Move<int>(input.targetRow, input.targetCol, num));
        } catch (...) {
            return false;
        }
    }

    bool stepAI() override {
        if (!engine_ || engine_->get_status() != bgf::GameStatus::IN_PROGRESS) return false;
        return engine_->step_ai();
    }

    BoardSnapshot getBoardState() const override {
        BoardSnapshot snap;
        if (!engine_) return snap;

        const auto& mat = engine_->get_board().get_display_matrix();
        snap.rows = engine_->get_board().get_rows();
        snap.cols = engine_->get_board().get_columns();
        snap.cells.assign(snap.rows, std::vector<CellView>(snap.cols));

        for (int r = 0; r < snap.rows; ++r) {
            for (int c = 0; c < snap.cols; ++c) {
                CellView& cell = snap.cells[r][c];
                cell.row = r;
                cell.col = c;
                int val = mat[r][c];
                if (val == 0) {
                    cell.state = CellState::Empty;
                } else {
                    cell.state = CellState::Occupied;
                    cell.displayText = std::to_string(val);
                    cell.ownerIndex = (val % 2 != 0) ? 0 : 1;
                }
            }
        }
        return snap;
    }

    std::vector<PlayerInfo> getPlayersInfo() const override {
        if (!engine_) return {};
        int curSym = engine_->get_current_player().get_symbol();
        return {
            { players_[0]->get_name(), "Odd",  0, players_[0]->get_type() != bgf::PlayerType::HUMAN, curSym == 1 },
            { players_[1]->get_name(), "Even", 0, players_[1]->get_type() != bgf::PlayerType::HUMAN, curSym == 2 }
        };
    }

    int getCurrentPlayerIndex() const override {
        if (!engine_) return 0;
        return (engine_->get_current_player().get_symbol() == 1) ? 0 : 1;
    }

    GameOutcome getOutcome() const override {
        if (!engine_) return GameOutcome::Ongoing;
        auto st = engine_->get_status();
        if (st == bgf::GameStatus::IN_PROGRESS) return GameOutcome::Ongoing;
        if (st == bgf::GameStatus::DRAW) return GameOutcome::Draw;

        int lastMover = getCurrentPlayerIndex();
        if (st == bgf::GameStatus::WIN)  return (lastMover == 0) ? GameOutcome::Player1Win : GameOutcome::Player2Win;
        if (st == bgf::GameStatus::LOSE) return (lastMover == 0) ? GameOutcome::Player2Win : GameOutcome::Player1Win;
        return GameOutcome::Ongoing;
    }

    std::string getStatusMessage() const override {
        return engine_ ? engine_->get_status_message() : "";
    }

    std::vector<std::string> getAvailablePayloads() const override {
        if (!engine_ || engine_->get_status() != bgf::GameStatus::IN_PROGRESS) return {};
        int sym = engine_->get_current_player().get_symbol();
        auto moves = engine_->get_board().get_valid_moves(sym);
        std::set<int> uniqueNums;
        for (const auto& m : moves) uniqueNums.insert(m.get_symbol());

        std::vector<std::string> res;
        for (int n : uniqueNums) res.push_back(std::to_string(n));
        return res;
    }

private:
    PlayerSetupConfig p1Config_, p2Config_;
    std::shared_ptr<NumericalTicTacToe> board_;
    std::array<std::shared_ptr<bgf::Player<int>>, 2> players_;
    std::unique_ptr<bgf::GameEngine<int>> engine_;
};
