#include "WordTicTacToe.h"
#include <fstream>

WordBoard::WordBoard(const std::string& dictionary_file)
    : bgf::Board<char>(3, 3, EMPTY_CELL) {
    std::ifstream file(dictionary_file);
    std::string word;
    while (file >> word) dictionary.insert(word);
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int row = move.get_x();
    int col = move.get_y();
    char letter = move.get_symbol();

    if (!in_bounds(row, col) || board[row][col] != EMPTY_CELL) return false;
    if (letter < 'A' || letter > 'Z') return false;

    board[row][col] = letter;
    ++n_moves;
    return true;
}



bool WordBoard::is_word(char a, char b, char c) const {
    return dictionary.count(std::string{ a, b, c }) > 0;
}

bool WordBoard::is_win(const bgf::Player<char>& player) const {
    for (int i = 0; i < 3; ++i) {
        if (is_word(board[i][0], board[i][1], board[i][2])) return true;  
        if (is_word(board[0][i], board[1][i], board[2][i])) return true;   
    }
    return is_word(board[0][0], board[1][1], board[2][2]) ||               
           is_word(board[0][2], board[1][1], board[2][0]);                 
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == TOTAL_CELLS && !is_win(player);
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char) const {
    std::vector<bgf::Move<char>> moves;

    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c)
            if (board[r][c] == EMPTY_CELL)
                for (char letter = 'A'; letter <= 'Z'; ++letter)
                    moves.push_back(bgf::Move<char>(r, c, letter));
    return moves;
}




WordConsoleUI::WordConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType user = prompt_player_type(label);

        
        if (user == bgf::PlayerType::AI){
        std:: cout << "There is not AI in this game using a Random Player\n";
           user = bgf::PlayerType::RANDOM;
        }

        switch (user){
            case bgf::PlayerType::RANDOM:
                return std::make_shared<bgf::RandomPlayer<char> >(name, symbol);
            case bgf::PlayerType::HUMAN:
            default:
                return std::make_shared<bgf::Player<char> >(name, symbol, bgf::PlayerType::HUMAN);
        }
        
        };

    return {
        create_player("Player 1", 'X'),
        create_player("Player 2", 'O')
    };
}

std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int row, col;
    char letter;
    std::cout << "\n" << player.get_name()
        << ", enter row, column  from(0 to 2) and a capital letter: ";

    while (!(std::cin >> row >> col >> letter) || row < 0 || row > 2 || col < 0 || col > 2) {
         if (std::cin.eof() || std::cin.bad() ){
            return std::nullopt;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Wrong input. Enter row from (0-2),from column (0-2) and a letter: ";
    }

    return bgf::Move<char>(row, col, letter);
}
