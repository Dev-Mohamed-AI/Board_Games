//
// Created by river on 12/4/2026.
//
#include "BoardGame_Framework.h"
#include "NumericalTicTacToe.h"

bool NumericalTicTacToe::update_board(const bgf::Move<int> &move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    if (!in_bounds(x,y) || num < 1 || num > 9 || board[x][y] != 0 || used[num]) {
        return false;
    }

    bool turnPlayer1 = (n_moves % 2 == 0);
    if (turnPlayer1 && (num%2 == 0))return false;
    if (!turnPlayer1 && (num%2 != 0))return false;

    used[num] = true;
    board[x][y] = num;
    n_moves++;
    return true;
}

bool NumericalTicTacToe::is_win(const bgf::Player<int> &player) const {
    int sum , cnt;
    bool end = false;

    for (int i = 0; i < 3; ++i) {
        sum = cnt = 0;
        for (int j = 0; j < 3; ++j) {
            sum += board[i][j];
            if (board[i][j] > 0)cnt++;
        }
        if (sum == 15 && cnt == 3){end = true; break;}
    }
    if (!end) {
        for (int j = 0; j < 3; ++j) {
            sum = cnt = 0;
            for (int i = 0; i < 3; ++i) {
                sum += board[i][j];
                if (board[i][j] > 0)cnt++;
            }
            if (sum == 15 && cnt == 3){end = true; break;}
        }
    }
    if (!end) {
        sum = cnt = 0;
        for (int i = 0 , j = 0; i < 3; ++i,++j) {
            sum += board[i][j];
            if (board[i][j] > 0)cnt++;
        }
        if (sum == 15 && cnt == 3)end = true;
        else {
            sum = cnt = 0;
            for (int i = 2, j = 0; i >= 0; i--,j++) {
                sum += board[i][j];
                if (board[i][j] > 0)cnt++;
            }
            if (sum == 15 && cnt == 3)end = true;
        }
    }
    return end;
}

bool NumericalTicTacToe::is_draw(const bgf::Player<int> &player) const {
    return n_moves == 9 && !is_win(player);
}

std::vector<bgf::Move<int>> NumericalTicTacToe::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;

    int expected_player = (symbol == 1)? 1 : 0;

    for (int num = 1; num <= 9; ++num) {
        if (!used[num] && expected_player == (num % 2)) {
            for (int i = 0; i < rows; ++i) {
                for (int j = 0; j < columns; ++j) {
                    if (board[i][j] == 0) {
                        moves.emplace_back(i,j,num);
                    }
                }
            }
        }
    }
    return moves;
}

std::array<std::shared_ptr<bgf::Player<int> >, 2> NumericalConsolUI::setup_players() {
    auto create_player = [this](const std::string& label , int symbol) -> std::shared_ptr<bgf::Player<int>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType kind = prompt_player_type(label);

        if (kind == bgf::PlayerType::AI) {
            std::cout << "AI is not available , using random instead. \n";
            kind = bgf::PlayerType::RANDOM;
        }

        switch (kind) {
            case bgf::PlayerType::RANDOM :
                return std::make_shared<bgf::RandomPlayer<int>>(name,symbol);
            case bgf::PlayerType::HUMAN :
                default:
                return std::make_shared<bgf::Player<int>>(name,symbol,bgf::PlayerType::HUMAN);
        }
    };

    return{
        create_player("first" , 1),
        create_player("second" , 2)
    };
}


std::optional<bgf::Move<int> > NumericalConsolUI::get_human_move(const bgf::Player<int> &player) {
    int x,y;
    std::cout << '\n' << player.get_name() << " (" << player.get_symbol()
    << "), Enter a row and a column (from 0 to 2): ";

    while (!(std::cin>>x>>y) || x > 2 || x < 0 || y > 2 || y < 0) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize> :: max() , '\n');
        std::cout << "Invalid inputs. Please enter two numbers from 0 to 2: ";
    }

    int value;

    if (player.get_symbol() == 1) {
        std::cout << '\n' << "Enter odd Value between (1 : 9) : ";
        while (!(std::cin>>value) || value % 2 == 0 || value > 9 || value < 1 || used[value]) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max() , '\n');
            std::cout << "Invalid input. enter odd number between (1 : 9): ";
        }
        used[value] = true;
    }
    else if (player.get_symbol() == 2) {
        std::cout << '\n' << "Enter even Value between (2 : 8) : ";
        while (!(std::cin>>value) || value % 2 == 1 || value > 8 || value < 2 || used[value]) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max() , '\n');
            std::cout << "Invalid input. enter even number between (2 : 8): ";
        }
        used[value] = true;
    }

    return bgf::Move<int>(x,y,value);
}








