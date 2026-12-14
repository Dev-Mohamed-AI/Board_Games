//
// Created by CliCk on 12/14/2026.
//

#ifndef TWO_GAMES_OBSTACLES_H
#define TWO_GAMES_OBSTACLES_H

#include "BoardGame_Framework.h"

class ObstaclesTicTacToe : public bgf::Board<char> {
private:
    std::mt19937 rng{std::random_device{}()};

public:
    ObstaclesTicTacToe();

    bool update_board(const bgf::Move<char> &move) override;

    bool is_win(const bgf::Player<char> &player) const override;

    bool is_draw(const bgf::Player<char> &player) const override;

    std::vector<bgf::Move<char> > get_valid_moves(char symbol) const override;
};

class ObstaclesConsolUI : public bgf::ConsoleUI<char> {
public:
    ObstaclesConsolUI();

    std::array<std::shared_ptr<bgf::Player<char> >, 2> setup_players() override;

    std::optional<bgf::Move<char> > get_human_move(const bgf::Player<char> &player) override;
};

#endif //TWO_GAMES_OBSTACLES_H
