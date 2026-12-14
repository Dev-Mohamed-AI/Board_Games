#pragma once
#include "IGameAdapter.h"
#include "../../BoardGame_Framework.h"
#include <memory>
#include <array>

template <typename BoardT>
class StandardCharAdapter : public IGameAdapter {
public:
    StandardCharAdapter(char sym1, char sym2,
                        char unplayableChar = '\0',
                        char blockedChar = '\0',
                        char hiddenChar = '\0')
        : sym1_(sym1), sym2_(sym2),
          unplayableChar_(unplayableChar),
          blockedChar_(blockedChar),
          hiddenChar_(hiddenChar) {}

    void initialize(const PlayerSetupConfig& p1, const PlayerSetupConfig& p2) override {
        p1Config_ = p1;
        p2Config_ = p2;
        reset();
    }

    void reset() override {
        board_ = std::make_shared<BoardT>();

        auto makePlayer = [](const PlayerSetupConfig& cfg, char sym, const std::string& fallback)
            -> std::shared_ptr<bgf::Player<char>>
        {
            std::string name = cfg.name.empty() ? fallback : cfg.name;
            if (cfg.typeIndex == 1 || cfg.typeIndex == 2) {
                return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
            }
            return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
        };

        players_ = {
            makePlayer(p1Config_, sym1_, std::string("Player ") + sym1_),
            makePlayer(p2Config_, sym2_, std::string("Player ") + sym2_)
        };

        engine_ = std::make_unique<bgf::GameEngine<char>>(board_, players_, nullptr);
    }

    bool submitMove(const MoveInput& input) override {
        if (!engine_ || engine_->get_status() != bgf::GameStatus::IN_PROGRESS) return false;
        char sym = engine_->get_current_player().get_symbol();
        return engine_->submit_move(bgf::Move<char>(input.targetRow, input.targetCol, sym));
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
                char ch = mat[r][c];

                if (unplayableChar_ != '\0' && ch == unplayableChar_) {
                    cell.state = CellState::Unplayable;
                } else if (blockedChar_ != '\0' && ch == blockedChar_) {
                    cell.state = CellState::Blocked;
                    cell.displayText = "#";
                } else if (hiddenChar_ != '\0' && ch == hiddenChar_) {
                    cell.state = CellState::Hidden;
                    cell.displayText = "?";
                } else if (ch == ' ') {
                    cell.state = CellState::Empty;
                } else {
                    cell.state = CellState::Occupied;
                    cell.displayText = std::string(1, ch);
                    cell.ownerIndex = (ch == sym1_) ? 0 : 1;
                }
            }
        }
        return snap;
    }

    std::vector<PlayerInfo> getPlayersInfo() const override {
        if (!engine_) return {};
        char currentSym = engine_->get_current_player().get_symbol();
        return {
            { players_[0]->get_name(), std::string(1, sym1_), 0, players_[0]->get_type() != bgf::PlayerType::HUMAN, currentSym == sym1_ },
            { players_[1]->get_name(), std::string(1, sym2_), 0, players_[1]->get_type() != bgf::PlayerType::HUMAN, currentSym == sym2_ }
        };
    }

    int getCurrentPlayerIndex() const override {
        if (!engine_) return 0;
        return (engine_->get_current_player().get_symbol() == sym1_) ? 0 : 1;
    }

    GameOutcome getOutcome() const override {
        if (!engine_) return GameOutcome::Ongoing;
        auto st = engine_->get_status();
        if (st == bgf::GameStatus::IN_PROGRESS) return GameOutcome::Ongoing;
        if (st == bgf::GameStatus::DRAW) return GameOutcome::Draw;

        // GameEngine keeps current_turn on the player who made the final move
        int lastMover = getCurrentPlayerIndex();
        if (st == bgf::GameStatus::WIN)  return (lastMover == 0) ? GameOutcome::Player1Win : GameOutcome::Player2Win;
        if (st == bgf::GameStatus::LOSE) return (lastMover == 0) ? GameOutcome::Player2Win : GameOutcome::Player1Win;
        return GameOutcome::Ongoing;
    }

    std::string getStatusMessage() const override {
        return engine_ ? engine_->get_status_message() : "";
    }

protected:
    // Minimal controlled access for specialized subclasses (e.g., FourXFourAdapter)
    bgf::GameEngine<char>* getEngine() const { return engine_.get(); }

private:
    char sym1_, sym2_;
    char unplayableChar_, blockedChar_, hiddenChar_;
    PlayerSetupConfig p1Config_, p2Config_;
    std::shared_ptr<BoardT> board_;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players_;
    std::unique_ptr<bgf::GameEngine<char>> engine_;
};
