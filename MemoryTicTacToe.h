

#ifndef BOARD_GAMES_MEMORYTICTACTOE_H
#define BOARD_GAMES_MEMORYTICTACTOE_H
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class MemoryTicTacToe : public bgf::Board<char>   {
    public:
    MemoryTicTacToe() : bgf::Board<char>(3, 3 , ' ' ) {};
    bool update_board(const bgf::Move<char>&) override;
    bool is_win(const bgf::Player<char> &player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<std::vector<char>> get_display_matrix() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

};
class MemoryConsoleUI : public bgf::ConsoleUI<char> {
public:
    std::array<std::shared_ptr<bgf::Player<char>>, 2>
        setup_players() override;

    std::optional<bgf::Move<char>>
        get_human_move(const bgf::Player<char>& player) override;
};



























#endif //BOARD_GAMES_MEMORYTICTACTOE_H
