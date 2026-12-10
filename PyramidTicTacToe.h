

#ifndef BOARD_GAMES_PYRAMIDTICTACTOE_H
#define BOARD_GAMES_PYRAMIDTICTACTOE_H
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class PyramidTicTacToe : public bgf::Board<char> {
public:
    PyramidTicTacToe(): bgf::Board<char>(3 , 5 , ' ' ) {
       for (int i = 0; i < 3; i++) {
           for (int j = 0; j < 5; j++) {
               if (i==0) {
                   if ((j != 2) )
                      board [i] [j] = '*';
               }
               else if ((i==1 && j == 0 ) || (i==1 && j == 4)) {
                   board [i] [j] = '*';
               }
           }
       }
    }
    bool update_board(const bgf::Move<char>&) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::vector<std::vector<char>> get_display_matrix() const override;
};

class PyramidConsoleUI : public bgf::ConsoleUI<char> {
public:
    std::optional<bgf::Move<char>>
        get_human_move(const bgf::Player<char>& player) override;

    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override;

};

#endif //BOARD_GAMES_PYRAMIDTICTACTOE_H
