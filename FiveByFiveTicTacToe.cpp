#include "FiveByFiveTicTacToe.h"


FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(5, 5, EMPTY_CELL) {
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int row = move.get_x();
    int col = move.get_y();

    if (!in_bounds(row, col) || board[row][col] != EMPTY_CELL) return false;

    board[row][col] = move.get_symbol();
    ++n_moves;
    return true;
}


int FiveByFiveBoard::count_sequences(char symbol) const {
    const int row_step[] = { 0, 1, 1, 1 };
    const int col_step[] = { 1, 0, 1, -1 };
    int total = 0;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            for (int d = 0; d < 4; ++d) { 
                int last_i = i + 2 * row_step[d];
                int last_j = j + 2 * col_step[d];
                if (!in_bounds(last_i, last_j)) continue;

                if (board[i][j] == symbol &&
                    board[i + row_step[d]][j + col_step[d]] == symbol &&
                    board[last_i][last_j] == symbol) {
                    ++total;
                }
            }
        }
    }
    return total;
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';
    return n_moves == MAX_MOVES && count_sequences(me) > count_sequences(opp);
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';
    return n_moves == MAX_MOVES && count_sequences(me) < count_sequences(opp);
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    char me = player.get_symbol();
    char opp = (me == 'X') ? 'O' : 'X';
    return n_moves == MAX_MOVES && count_sequences(me) == count_sequences(opp);
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves == MAX_MOVES) return moves;

    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c)
            if (board[r][c] == EMPTY_CELL)
                moves.push_back(bgf::Move<char>(r, c, symbol));
    return moves;
}


FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType user = prompt_player_type(label);


        if (user == bgf::PlayerType::AI){
       std:: cout << " There is not AI in this game using  a Random Player\n";
               user = bgf::PlayerType::RANDOM;
        }
        switch (user) {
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

std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row, col;
    std::cout << "\n" << player.get_name() << " [" << player.get_symbol()
        << "] choose a cell (row col, from 0 to 4): ";

    while (!(std::cin >> row >> col) || row < 0 || row > 4 || col < 0 || col > 4) {
         if (std::cin.eof() || std::cin.bad() ){
            return std::nullopt;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Wrong input. Enter row and column, each from 0 to 4: ";
    }

    return bgf::Move<char>(row, col, player.get_symbol());
}
