#include "MemoryTicTacToe.h"

bool MemoryTicTacToe::update_board(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();
    if (!in_bounds(x, y) || board[x][y] != ' ') {
        return false;
    }
    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool MemoryTicTacToe::is_win(const bgf::Player<char> &player) const
{
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
        (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool MemoryTicTacToe::is_draw(const bgf::Player<char> &player) const
{
    return n_moves == 9 && !is_win(player);
}
