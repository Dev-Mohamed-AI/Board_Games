#include "FourXFour.h"
#include <cmath>

bool FourXFourBoard::update_board(const bgf::Move<char>& move) {
    int to_x = move.get_x();
    int to_y = move.get_y();
    char sym = move.get_symbol();

    if (!move.has_origin()) {
        return false;
    }

    int from_x = move.get_from_x().value();
    int from_y = move.get_from_y().value();

    if ( (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) || (board[from_x][from_y]!=sym) || (board[to_x][to_y]!=' ') || (std::abs(from_x-to_x)+std::abs(from_y-to_y)) != 1) {
        return false;
    }
    board[from_x][from_y] = ' ';
    board[to_x][to_y] = sym;
    ++n_moves;
    return true;
}

bool FourXFourBoard::is_win(const bgf::Player<char> &player) const {
    char s = player.get_symbol();
    std::array<std::array<std::pair<int, int>, 3>, 24> win_positions{{
        // Horizontal (8)
        {{{0,0}, {0,1}, {0,2}}},
        {{{0,1}, {0,2}, {0,3}}},
        {{{1,0}, {1,1}, {1,2}}},
        {{{1,1}, {1,2}, {1,3}}},
        {{{2,0}, {2,1}, {2,2}}},
        {{{2,1}, {2,2}, {2,3}}},
        {{{3,0}, {3,1}, {3,2}}},
        {{{3,1}, {3,2}, {3,3}}},

        // Vertical (8)
        {{{0,0}, {1,0}, {2,0}}},
        {{{1,0}, {2,0}, {3,0}}},
        {{{0,1}, {1,1}, {2,1}}},
        {{{1,1}, {2,1}, {3,1}}},
        {{{0,2}, {1,2}, {2,2}}},
        {{{1,2}, {2,2}, {3,2}}},
        {{{0,3}, {1,3}, {2,3}}},
        {{{1,3}, {2,3}, {3,3}}},

        // Diagonal (8)
        {{{0,0}, {1,1}, {2,2}}},
        {{{1,1}, {2,2}, {3,3}}},
        {{{0,1}, {1,2}, {2,3}}},
        {{{1,0}, {2,1}, {3,2}}},
        {{{0,2}, {1,1}, {2,0}}},
        {{{1,3}, {2,2}, {3,1}}},
        {{{0,3}, {1,2}, {2,1}}},
        {{{1,2}, {2,1}, {3,0}}}
    }};
    for (int x = 0; x < 24; x++) {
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
bool FourXFourBoard::is_draw(const bgf::Player<char>& player) const {
    return !is_win(player)&&get_valid_moves(player.get_symbol() =='X'?'O':'X').empty();
}

std::vector<bgf::Move<char> > FourXFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char> > valid_moves;
    for (int x = 0; x < 4; x++) {
        for (int y = 0; y < 4; y++) {
            int from_x = x;
            int from_y = y;
            if (board[x][y] == symbol) {
                int to_x = x - 1;
                int to_y = y;
                if (in_bounds(to_x, to_y)) {
                    if (board[to_x][to_y] == ' ') {
                        valid_moves.push_back(bgf::Move<char>(to_x, to_y, symbol, from_x, from_y));
                    }
                }
                    to_x = x + 1;
                    to_y = y;
                    if (in_bounds(to_x, to_y)) {
                        if (board[to_x][to_y] == ' ') {
                            valid_moves.push_back(bgf::Move<char>(to_x, to_y, symbol, from_x, from_y));
                        }
                    }
                         to_x = x;
                         to_y = y-1;
                        if (in_bounds(to_x, to_y)) {
                            if (board[to_x][to_y] == ' ') {
                                valid_moves.push_back(bgf::Move<char>(to_x, to_y, symbol, from_x, from_y));
                            }
                        }
                     to_x = x ;
                     to_y = y+1;
                    if (in_bounds(to_x, to_y)) {
                        if (board[to_x][to_y] == ' ') {
                            valid_moves.push_back(bgf::Move<char>(to_x, to_y, symbol, from_x, from_y));
                        }
                    }
            }
        }
    }
    return valid_moves;
}
std::optional<bgf::Move<char>> FourXFourConsoleUI::get_human_move(const bgf::Player<char>& player)
{
    int from_x, from_y;
    int to_x, to_y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter the source row and column, then the destination row and column (0-3): ";
    while (!(std::cin >> from_x >> from_y >> to_x >> to_y) ||from_x < 0 || from_x > 3 ||from_y < 0 || from_y > 3 ||to_x < 0 || to_x > 3 ||to_y < 0 || to_y > 3) {
        if (std::cin.eof() || std::cin.bad() ){
            return std::nullopt;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); //to ignore the wrong input.
        std::cout << "Invalid input. Please enter four integers: source row, source column, destination row, and destination column (0-3): ";
    }
    return bgf::Move<char>(to_x,to_y, player.get_symbol(),from_x,from_y);
}
std::array<std::shared_ptr<bgf::Player<char> >, 2> FourXFourConsoleUI::setup_players() {


    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>>
    {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::AI)
        {
            std::cout <<"AI is not available in FourXFour, using Random instead.\n";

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