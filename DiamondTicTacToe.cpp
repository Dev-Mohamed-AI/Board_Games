//
// Created by CliCk on 12/12/2026.
//

#include "DiamondTicTacToe.h"

DiamondTicTacToe::DiamondTicTacToe() : bgf::Board<char>(7, 7, ' ') {
    for (int i = 0; i < rows; ++i)
        for (int j = 0; j < columns; ++j) {
            int m = abs(i - 3) + abs(j - 3);
            if (m > 3)board[i][j] = '.';
        }
}

bool DiamondTicTacToe::update_board(const bgf::Move<char> &move) {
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

bool DiamondTicTacToe::is_win(const bgf::Player<char> &player) const {
    int m;
    char s = player.get_symbol();
    bool h3{}, h4{}, d3{}, d4{}, v3{}, v4{}, a3{}, a4{};

    int cnt;

    auto is_playable = [&](int r, int c) {
        return in_bounds(r, c) && (std::abs(r - 3) + std::abs(c - 3) <= 3);
    };

    auto record_steak = [](int cnt, bool &has3, bool &has4) {
        if (cnt == 5)has3 = has4 = true;
        else if (cnt == 3)has3 = true;
        else if (cnt == 4)has4 = true;
    };


    for (int r = 1; r <= 5; ++r) {
        cnt = 0;
        for (int c = 0; c < columns; ++c) {
            if (is_playable(r, c) && board[r][c] == s)cnt++;
            else {
                record_steak(cnt, h3, h4);
                cnt = 0;
            }
        }
        record_steak(cnt, h3, h4);
    }

    for (int diff = -3; diff <= 3; ++diff) {
        cnt = 0;
        for (int r = 0; r < rows; ++r) {
            int c = r - diff;
            if (is_playable(r, c) && board[r][c] == s)cnt++;
            else {
                record_steak(cnt, d3, d4);
                cnt = 0;
            }
        }
        record_steak(cnt, d3, d4);
    }

    for (int c = 1; c <= 5; ++c) {
        cnt = 0;
        for (int r = 0; r < rows; ++r) {
            if (is_playable(r, c) && board[r][c] == s)cnt++;
            else {
                record_steak(cnt, v3, v4);
                cnt = 0;
            }
        }
        record_steak(cnt, v3, v4);
    }

    for (int sum = 3; sum <= 9; ++sum) {
        cnt = 0;
        for (int r = 0; r < rows; ++r) {
            int c = sum - r;
            if (is_playable(r, c) && board[r][c] == s)cnt++;
            else {
                record_steak(cnt, a3, a4);
                cnt = 0;
            }
        }
        record_steak(cnt, a3, a4);
    }

    return (h3 && d4) || (h3 && v4)
           || (h3 && a4) || (h4 && a3)
           || (h4 && d3) || (h4 && v3)
           || (v3 && d4) || (v3 && a4)
           || (v4 && d3) || (v4 && a3)
           || (d3 && a4) || (d4 && a3);
}

bool DiamondTicTacToe::is_draw(const bgf::Player<char> &player) const {
    return n_moves == 25 && !is_win(player);
}

std::vector<bgf::Move<char> > DiamondTicTacToe::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char> > moves;
    moves.reserve(25 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            int mov = abs(i - 3) + abs(j - 3);
            if (mov <= 3 && board[i][j] == ' ') {
                moves.push_back({i, j, symbol});
            }
        }
    }
    return moves;
}

DiamondConsolUI::DiamondConsolUI()
    : bgf::ConsoleUI<char>(7) {
}

std::array<std::shared_ptr<bgf::Player<char> >, 2> DiamondConsolUI::setup_players() {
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


std::optional<bgf::Move<char> > DiamondConsolUI::get_human_move(const bgf::Player<char> &player) {
    int x, y;
    std::cout << '\n' << player.get_name() << " (" << player.get_symbol()
            << "), Enter a row and a column (from 0 to 6): ";

    while (!(std::cin >> x >> y) || x > 6 || x < 0 || y > 6 || y < 0 || (abs(x - 3) + abs(y - 3) > 3)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid inputs. Please enter two numbers from 0 to 6: ";
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    return bgf::Move<char>(x, y, player.get_symbol());
}
