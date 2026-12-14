#pragma once
#include "BoardGame_Framework.h"
#include <string>
#include <unordered_set>

// ==================== Board ====================

// Word Tic-Tac-Toe: players place letters on a 3x3 grid.
// The first player to make a valid 3-letter word (row, column or diagonal) wins.
class WordBoard : public bgf::Board<char> {
private:
    static constexpr char EMPTY_CELL = ' ';
    static constexpr int TOTAL_CELLS = 9;

    std::unordered_set<std::string> dictionary;   // valid words loaded from dic.txt

    bool is_word(char a, char b, char c) const;

public:
    explicit WordBoard(const std::string& dictionary_file = "dic.txt");

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// ==================== Smart AI Player ====================

// Smart AI: minimax search on a cloned board, looking two moves ahead
// (my move, then the opponent's reply).
class WordPlayer : public bgf::Player<char> {
private:
    static constexpr int SEARCH_DEPTH = 2;

    int minimax(bgf::Board<char>& sim_board, int depth_left, bool is_maximizing) const;

public:
    WordPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// ==================== Console UI ====================

class WordConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
