//
// Created by yousef on 12/12/2026.
//

#ifndef INC_3___XO_ASSIGNMENT_SUS_H
#define INC_3___XO_ASSIGNMENT_SUS_H

#include "BoardGame_Framework.h"

class SUSBoard : public bgf::Board<char>
{
private:
    int Score_s=0;
    int Score_u=0;
    int count_new_sus (int x, int y) const;
public:
    SUSBoard();
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    bool is_lose (const bgf::Player<char>& player) const override;
    std::vector <bgf::Move<char>> get_valid_moves(char symbol) const override;

};

class SUSConsoleUI : public bgf:: ConsoleUI<char>
{
public:
    SUSConsoleUI();
    std::array<std::shared_ptr <bgf::Player<char>> , 2> setup_players() override;
    std:: optional<bgf::Move<char>>get_human_move(const bgf::Player<char>& player) override;
};


#endif //INC_3___XO_ASSIGNMENT_SUS_H
