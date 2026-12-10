
#include "PyramidTicTacToe.h"
#include <iostream>
bool PyramidTicTacToe::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();
    if (!in_bounds(x, y) || board[x][y] != ' ') {
        return false;
    }
    if (sym != 'X' &&  sym != 'O' ) {
        return false;
    }
    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool PyramidTicTacToe::is_win(const bgf::Player<char> &player) const {
    char s = player.get_symbol();

}
bool PyramidTicTacToe::is_draw(const bgf::Player<char> &player) const
{
    return n_moves == 9 && !is_win(player);
}