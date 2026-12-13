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

bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int row = move.get_x();
    int col = move.get_y();

    if (!in_bounds(row, col) || board[row][col] == EMPTY_CELL) return false;

    board[row][col] = EMPTY_CELL;
    --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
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

// ==================== Smart AI Player ====================

FiveByFivePlayer::FiveByFivePlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FiveByFivePlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int FiveByFivePlayer::evaluate(const bgf::Board<char>& sim_board) const {
    const FiveByFiveBoard& board = static_cast<const FiveByFiveBoard&>(sim_board);
    return board.count_sequences(symbol) - board.count_sequences(opponent_symbol());
}

int FiveByFivePlayer::minimax(bgf::Board<char>& sim_board, int depth_left, bool is_maximizing) const {
    char current = is_maximizing ? symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(current);

    if (depth_left == 0 || moves.empty()) return evaluate(sim_board);

    int best_score = is_maximizing ? std::numeric_limits<int>::min()
                                   : std::numeric_limits<int>::max();

    for (const auto& move : moves) {
        sim_board.update_board(move);
        int score = minimax(sim_board, depth_left - 1, !is_maximizing);
        sim_board.undo_move(move);

        if (is_maximizing) best_score = std::max(best_score, score);
        else               best_score = std::min(best_score, score);
    }
    return best_score;
}

std::optional<bgf::Move<char>> FiveByFivePlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, SEARCH_DEPTH - 1, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}


FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM)
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);

        if (type == bgf::PlayerType::AI)
            return std::make_shared<FiveByFivePlayer>(name, symbol);

        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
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
