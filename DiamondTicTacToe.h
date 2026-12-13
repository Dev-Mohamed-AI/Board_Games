//
// Created by CliCk on 12/12/2026.
//

#ifndef TWO_GAMES_DIAMONDTICTACTOE_H
#define TWO_GAMES_DIAMONDTICTACTOE_H

#include "BoardGame_Framework.h"

class DiamondTicTacToe : public bgf::Board<char> {
public:
    DiamondTicTacToe();

    bool update_board(const bgf::Move<char> &move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char> &player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class DiamondConsolUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsolUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char> &player) override;
};

#endif //TWO_GAMES_DIAMONDTICTACTOE_H
