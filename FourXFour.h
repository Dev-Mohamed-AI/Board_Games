

#ifndef BOARD_GAMES_FOURXFOUR_H
#define BOARD_GAMES_FOURXFOUR_H
#include "BoardGame_Framework.h"
#include <array>

class FourXFourBoard  : public bgf::Board<char> {
    public:
    FourXFourBoard(): bgf::Board<char>(4 , 4 , ' ' ) {
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                if (i==0) {
                    if (j==0||j==2) {
                        board[i][j] = 'O';
                    }
                    else {
                        board[i][j] = 'X';
                    }
                }
                       if (i == 3) {
                           if (j==0||j==2) {
                               board[i][j] = 'X';
                           }
                           else {
                               board[i][j] = 'O';
                           }
                       }

            }
        }
    }
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};
class FourXFourConsoleUI : public bgf::ConsoleUI<char> {
public:
    std::optional<bgf::Move<char>>
        get_human_move(const bgf::Player<char>& player) override;

    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override;

};

#endif //BOARD_GAMES_FOURXFOUR_H
