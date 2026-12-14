#include "WordTicTacToe.h"
#include <fstream>

// ==================== Board ====================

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

bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int row = move.get_x();
    int col = move.get_y();

    if (!in_bounds(row, col) || board[row][col] == EMPTY_CELL) return false;

    board[row][col] = EMPTY_CELL;
    --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
}

// Empty cells make a string that is not in the dictionary, so no extra check is needed.
bool WordBoard::is_word(char a, char b, char c) const {
    return dictionary.count(std::string{ a, b, c }) > 0;
}

// Words are read left to right, top to bottom, and along both diagonals from the top.
// The game stops at the first word, so a word on the board belongs to the player who just moved.
bool WordBoard::is_win(const bgf::Player<char>& player) const {
    for (int i = 0; i < 3; ++i) {
        if (is_word(board[i][0], board[i][1], board[i][2])) return true;   // row i
        if (is_word(board[0][i], board[1][i], board[2][i])) return true;   // column i
    }
    return is_word(board[0][0], board[1][1], board[2][2]) ||               // main diagonal
           is_word(board[0][2], board[1][1], board[2][0]);                 // other diagonal
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == TOTAL_CELLS && !is_win(player);
}

// Any empty cell with any letter is a valid move (the symbol argument is not used here).
std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char) const {
    std::vector<bgf::Move<char>> moves;

    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < columns; ++c)
            if (board[r][c] == EMPTY_CELL)
                for (char letter = 'A'; letter <= 'Z'; ++letter)
                    moves.push_back(bgf::Move<char>(r, c, letter));
    return moves;
}

// ==================== Smart AI Player ====================

WordPlayer::WordPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

// Score: a word made by me is good, a word made by the opponent is bad (faster is better).
// Positions where nobody makes a word within the search depth score 0.
int WordPlayer::minimax(bgf::Board<char>& sim_board, int depth_left, bool is_maximizing) const {
    if (depth_left == 0) return 0;

    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(symbol);
    if (moves.empty()) return 0;

    int best_score = is_maximizing ? std::numeric_limits<int>::min()
                                   : std::numeric_limits<int>::max();

    for (const auto& move : moves) {
        sim_board.update_board(move);

        int score;
        if (sim_board.is_win(*this))
            score = is_maximizing ? 10 + depth_left : -(10 + depth_left);
        else
            score = minimax(sim_board, depth_left - 1, !is_maximizing);

        sim_board.undo_move(move);

        if (is_maximizing) best_score = std::max(best_score, score);
        else               best_score = std::min(best_score, score);
    }
    return best_score;
}

std::optional<bgf::Move<char>> WordPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);

        int score;
        if (sim_board->is_win(*this)) score = 10 + SEARCH_DEPTH;
        else                          score = minimax(*sim_board, SEARCH_DEPTH - 1, false);

        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

// ==================== Console UI ====================

WordConsoleUI::WordConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        if (type == bgf::PlayerType::AI)
            return std::make_shared<WordPlayer>(name, symbol);

        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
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
