#include "MemoryTicTacToe.h"
#include <limits>
#include <iostream>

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

std::vector<std::vector<char>> MemoryTicTacToe::get_display_matrix() const
{
    std::vector<std::vector<char>> display = board;  

    for (int _x = 0; _x < rows; ++_x) {                 
        for (int _y = 0; _y < columns; ++_y) {          
            if (display[_x][_y] != ' ') {              
                display[_x][_y] = '*';                
            }
        }
    }
    return display;                                  
}

std::vector<bgf::Move<char>> MemoryTicTacToe::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves);

    for (int _x = 0; _x < rows; ++_x) {
        for (int _y= 0; _y< columns; ++_y) {
            if (board[_x][_y] == ' ') {
                moves.emplace_back(_x, _y, symbol);
            }
        }
    }
    return moves;
}

std::optional<bgf::Move<char>> MemoryConsoleUI::get_human_move(const bgf::Player<char>& player)
{
    int _x, _y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter The row and Columns from (0 to 2): ";

    while (!(std::cin >> _x >> _y) || _x < 0 || _x > 2 || _y < 0 || _y > 2) {
        if (std::cin.eof() || std::cin.bad() ){
            return std::nullopt;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers from 0 and 2: ";
    }

    return bgf::Move<char>(_x,_y, player.get_symbol());
}

std::array<std::shared_ptr<bgf::Player<char>>, 2>
MemoryConsoleUI::setup_players()
{
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>>
    {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::AI)
        {
            std::cout <<"AI is not available in Memory, using Random instead.\n";

            type = bgf::PlayerType::RANDOM;
        }

        switch (type)
        {
            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

            case bgf::PlayerType::HUMAN:
            default:
                return std::make_shared<bgf::Player<char>>(
                    name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}
