//
// Created by CliCk on 12/14/2026.
//

#include "ObstaclesTicTacToe.h"

#include <algorithm>

#include "DiamondTicTacToe.h"

ObstaclesTicTacToe::ObstaclesTicTacToe() : bgf::Board<char>(6, 6, ' ') {
}

bool ObstaclesTicTacToe::update_board(const bgf::Move<char> &move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != ' ') {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    if (n_moves % 2 == 0) {
        std::vector<bgf::Move<char> > empty_cells;
        empty_cells.reserve(36 - n_moves);

        for (int i = 0; i < rows; ++i) {
            for (int j = 0; j < columns; ++j) {
                if (board[i][j] == ' ') {
                    empty_cells.push_back({i, j, '#'});
                }
            }
        }
        std::shuffle(empty_cells.begin(), empty_cells.end(), rng);
        int count = std::min<int>(2, empty_cells.size());
        for (int k = 0; k < count; ++k) {
            board[empty_cells[k].get_x()][empty_cells[k].get_y()] = '#';
            n_moves++;
        }
    }

    return true;
}

bool ObstaclesTicTacToe::is_win(const bgf::Player<char> &player) const {
    char s = player.get_symbol();
    bool h4{}, d4{}, v4{}, a4{};

    int cnt;

    auto is_playable = [&](int r, int c) {
        return in_bounds(r, c);
    };

    auto record_steak = [](int cnt, bool &has4) {
        if (cnt >= 4)has4 = true;
    };


    for (int r = 0; r <= 5; ++r) {
        cnt = 0;
        for (int c = 0; c < columns; ++c) {
            if (is_playable(r, c) && board[r][c] == s)cnt++;
            else {
                record_steak(cnt, h4);
                cnt = 0;
            }
        }
        record_steak(cnt, h4);
    }

    for (int diff = -2; diff <= 2; ++diff) {
        cnt = 0;
        for (int r = 0; r < rows; ++r) {
            int c = r - diff;
            if (is_playable(r, c) && board[r][c] == s)cnt++;
            else {
                record_steak(cnt, d4);
                cnt = 0;
            }
        }
        record_steak(cnt, d4);
    }

    for (int c = 0; c <= 5; ++c) {
        cnt = 0;
        for (int r = 0; r < rows; ++r) {
            if (is_playable(r, c) && board[r][c] == s)cnt++;
            else {
                record_steak(cnt, v4);
                cnt = 0;
            }
        }
        record_steak(cnt, v4);
    }

    for (int sum = 3; sum <= 7; ++sum) {
        cnt = 0;
        for (int r = 0; r < rows; ++r) {
            int c = sum - r;
            if (is_playable(r, c) && board[r][c] == s)cnt++;
            else {
                record_steak(cnt, a4);
                cnt = 0;
            }
        }
        record_steak(cnt, a4);
    }

    return h4 || v4 || d4 || a4;
}

bool ObstaclesTicTacToe::is_draw(const bgf::Player<char> &player) const {
    return n_moves == 36 && !is_win(player);
}

std::vector<bgf::Move<char> > ObstaclesTicTacToe::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char> > moves;
    moves.reserve(36 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == ' ') {
                moves.push_back({i, j, symbol});
            }
        }
    }
    return moves;
}

ObstaclesConsolUI::ObstaclesConsolUI()
    : bgf::ConsoleUI<char>(6) {
}

std::array<std::shared_ptr<bgf::Player<char> >, 2> ObstaclesConsolUI::setup_players() {
    auto create_player = [this](const std::string &label, char symbol) -> std::shared_ptr<bgf::Player<char> > {
        std::string name = prompt_player_name(label);
        bgf::PlayerType kind = prompt_player_type(label);

        if (kind == bgf::PlayerType::AI) {
            std::cout << "AI is not available , using random instead. \n";
            kind = bgf::PlayerType::RANDOM;
        }

        switch (kind) {
            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char> >(name, symbol);
            case bgf::PlayerType::HUMAN:
            default:
                return std::make_shared<bgf::Player<char> >(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}


std::optional<bgf::Move<char> > ObstaclesConsolUI::get_human_move(const bgf::Player<char> &player) {
    int x, y;
    std::cout << '\n' << player.get_name() << " (" << player.get_symbol()
            << "), Enter a row and a column (from 0 to 5): ";

    while (!(std::cin >> x >> y) || x > 5 || x < 0 || y > 5 || y < 0) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid inputs. Please enter two numbers from 0 to 5: ";
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    return bgf::Move<char>(x, y, player.get_symbol());
}
