#pragma once
#include "IGameAdapter.h"
#include "../../BoardGame_Framework.h"
#include "../../WordTicTacToe.h"
#include <memory>
#include <array>
#include <cctype>

class WordAdapter : public IGameAdapter {
public:
    void initialize(const PlayerSetupConfig& p1, const PlayerSetupConfig& p2) override {
        p1Config_ = p1;
        p2Config_ = p2;
        reset();
    }

    void reset() override {
        board_ = std::make_shared<WordBoard>("dic.txt");
        auto makePlayer = [](const PlayerSetupConfig& cfg, char sym, const std::string& fb)
            -> std::shared_ptr<bgf::Player<char>>
        {
            std::string name = cfg.name.empty() ? fb : cfg.name;
            if (cfg.typeIndex == 1 || cfg.typeIndex == 2) {
                return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
            }
            return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
        };
        players_ = { makePlayer(p1Config_, 'X', "Player 1"), makePlayer(p2Config_, 'O', "Player 2") };
        engine_ = std::make_unique<bgf::GameEngine<char>>(board_, players_, nullptr);
    }

    bool submitMove(const MoveInput& input) override {
        if (!engine_ || engine_->get_status() != bgf::GameStatus::IN_PROGRESS) return false;
        if (!input.payload.has_value() || input.payload->empty()) return false;
        char letter = static_cast<char>(std::toupper(static_cast<unsigned char>((*input.payload)[0])));
        return engine_->submit_move(bgf::Move<char>(input.targetRow, input.targetCol, letter));
    }

    bool stepAI() override {
        return engine_ && engine_->get_status() == bgf::GameStatus::IN_PROGRESS && engine_->step_ai();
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
                char ch = mat[r][c];
                snap.cells[r][c].row = r;
                snap.cells[r][c].col = c;
                if (ch != ' ') {
                    snap.cells[r][c].state = CellState::Occupied;
                    snap.cells[r][c].displayText = std::string(1, ch);
                    snap.cells[r][c].ownerIndex = -1;
                }
            }
        }
        return snap;
    }

    std::vector<PlayerInfo> getPlayersInfo() const override {
        if (!engine_) return {};
        char cur = engine_->get_current_player().get_symbol();
        return {
            { players_[0]->get_name(), "A-Z", 0, players_[0]->get_type() != bgf::PlayerType::HUMAN, cur == 'X' },
            { players_[1]->get_name(), "A-Z", 0, players_[1]->get_type() != bgf::PlayerType::HUMAN, cur == 'O' }
        };
    }

    int getCurrentPlayerIndex() const override {
        return (engine_ && engine_->get_current_player().get_symbol() == 'O') ? 1 : 0;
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

private:
    PlayerSetupConfig p1Config_, p2Config_;
    std::shared_ptr<WordBoard> board_;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players_;
    std::unique_ptr<bgf::GameEngine<char>> engine_;
};
