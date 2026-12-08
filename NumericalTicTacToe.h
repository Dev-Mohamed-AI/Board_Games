//
// Created by river on 12/4/2026.
//

#ifndef GAME_NUMERICALTICTACTOE_H
#define GAME_NUMERICALTICTACTOE_H

#include <queue>

#include "BoardGame_Framework.h"

class NumericalTicTacToe : public bgf::Board<int> {
private:
    std::array<bool , 10> used{};
public:
    NumericalTicTacToe() : bgf::Board<int>(3,3,0){}
    bool update_board(const bgf::Move<int> &move) override;
    bool is_win(const bgf::Player<int> &player) const override;
    bool is_draw(const bgf::Player<int> &player) const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class NumericalConsolUI : public bgf::ConsoleUI<int> {
private:
    std::array<bool , 10> used{};
public:
    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
    std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int> &player) override;
};

#endif //GAME_NUMERICALTICTACTOE_H
