
#include "PyramidTicTacToe.h"
#include <iostream>
#include <array>
#include <utility>
#include <limits>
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
    std::array<std::array<std::pair<int, int>, 3>, 7>win_positions{{
        {{ {2, 0} , {2 ,1} , {2, 2} }},
        {{ {2, 3} , {2 ,2} , {2, 1} }},
        {{ {2, 4} , {2 ,3} , {2, 2} }},
        {{ {1, 3} , {1 ,2} , {1, 1} }},
        {{ {2, 2} , {1, 2} , {0, 2} }},
        {{ {2, 0} , {1, 1} , {0, 2} }},
        {{ {2, 4} , {1, 3} , {0, 2} }}
        }};
    for (int x = 0; x < 7; x++) {
        int count = 0;
        for (int y = 0; y < 3; y++) {
            int row , col;
            row = win_positions[x][y].first;
            col = win_positions[x][y].second;
            if (board[row][col] == s)
                count++;
        }
        if (count == 3) {
            return true;
        }
    }
    return false;
}
bool PyramidTicTacToe::is_draw(const bgf::Player<char> &player) const
{
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<char> > PyramidTicTacToe::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char> > valid_moves;
    for (int x = 0; x < 3; x++) {
        for (int y = 0; y < 5; y++) {
            if (board[x][y] == ' ') {
                valid_moves.push_back(bgf::Move<char>(x , y, symbol));
            }
        }
    }
        return valid_moves;
}
std::vector<std::vector<char>> PyramidTicTacToe::get_display_matrix()const {
    return board;
}
std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player)
{
    int  x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter the row (0 to 2) and column (0 to 4): ";
    while (!(std::cin >> x >> y )|| x < 0 || x > 2 || y < 0 || y > 4) {
        if (std::cin.eof() || std::cin.bad() ){
            return std::nullopt;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); //to ignore the wrong input.
        std::cout << "Invalid input. Please enter row (0-2) and column (0-4) : ";
    }
    return bgf::Move<char>(x,y, player.get_symbol());
}

std::array<std::shared_ptr<bgf::Player<char> >, 2> PyramidConsoleUI::setup_players() {


    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>>
    {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::AI)
        {
            std::cout <<"AI is not available in Pyramid, using Random instead.\n";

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
