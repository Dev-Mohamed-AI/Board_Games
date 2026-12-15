#pragma once
// Finds the cells that form the winning combination of a finished round.
//
// It works only from a BoardSnapshot (the same data the renderers draw), so it
// needs no access to the game classes, the adapters or the framework. It has no
// Windows dependency, which keeps it easy to test.
//
// Games with no single winning line (SUS, Misere, Memory) return an empty list:
//   * SUS    - the winner is decided by a score, not by one line.
//   * Misere - the line that ends the round belongs to the LOSER.
//   * Memory - the snapshot hides every played mark, so the owner is unknown.
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <set>
#include <string>
#include <utility>
#include <vector>
#include "adapters/IGameAdapter.h"

namespace WinLine {

using Cell  = std::pair<int, int>;
using Cells = std::vector<Cell>;

// A maximal straight run of cells that belong to one player.
struct Run {
    Cells cells;
    int dir = 0;   // 0 horizontal, 1 vertical, 2 main diagonal, 3 anti-diagonal
};

inline bool ownedBy(const BoardSnapshot& s, int r, int c, int owner) {
    if (r < 0 || c < 0 || r >= s.rows || c >= s.cols) return false;
    if (r >= static_cast<int>(s.cells.size())) return false;
    if (c >= static_cast<int>(s.cells[r].size())) return false;
    const CellView& v = s.cells[r][c];
    return v.state == CellState::Occupied && v.ownerIndex == owner;
}

inline void addUnique(Cells& out, const Cells& add) {
    for (const Cell& c : add) {
        if (std::find(out.begin(), out.end(), c) == out.end()) out.push_back(c);
    }
}

// Every maximal run of consecutive cells owned by `owner`, in all four directions.
inline std::vector<Run> collectRuns(const BoardSnapshot& s, int owner) {
    static const int dr[4] = { 0, 1, 1, 1 };
    static const int dc[4] = { 1, 0, 1, -1 };

    std::vector<Run> runs;
    for (int r = 0; r < s.rows; ++r) {
        for (int c = 0; c < s.cols; ++c) {
            if (!ownedBy(s, r, c, owner)) continue;
            for (int d = 0; d < 4; ++d) {
                // Only start a run where the previous cell in this direction is not owned.
                if (ownedBy(s, r - dr[d], c - dc[d], owner)) continue;

                Run run;
                run.dir = d;
                int rr = r, cc = c;
                while (ownedBy(s, rr, cc, owner)) {
                    run.cells.push_back({ rr, cc });
                    rr += dr[d];
                    cc += dc[d];
                }
                runs.push_back(run);
            }
        }
    }
    return runs;
}

// Union of every run that has at least `minLen` cells.
inline Cells longRuns(const BoardSnapshot& s, int owner, int minLen) {
    Cells out;
    for (const Run& run : collectRuns(s, owner)) {
        if (static_cast<int>(run.cells.size()) >= minLen) addUnique(out, run.cells);
    }
    return out;
}

// The 7 winning lines of the Pyramid board (same table as PyramidTicTacToe::is_win).
inline Cells pyramidLines(const BoardSnapshot& s, int owner) {
    static const int lines[7][3][2] = {
        { {2, 0}, {2, 1}, {2, 2} },
        { {2, 1}, {2, 2}, {2, 3} },
        { {2, 2}, {2, 3}, {2, 4} },
        { {1, 1}, {1, 2}, {1, 3} },
        { {0, 2}, {1, 2}, {2, 2} },
        { {0, 2}, {1, 1}, {2, 0} },
        { {0, 2}, {1, 3}, {2, 4} }
    };
    Cells out;
    for (const auto& line : lines) {
        bool all = true;
        for (const auto& p : line) all = all && ownedBy(s, p[0], p[1], owner);
        if (!all) continue;
        Cells cells;
        for (const auto& p : line) cells.push_back({ p[0], p[1] });
        addUnique(out, cells);
    }
    return out;
}

// Diamond: a 3-line (or 5-line) in one direction plus a 4-line (or 5-line) in a
// different direction, exactly as DiamondTicTacToe::is_win decides it.
inline Cells diamondLines(const BoardSnapshot& s, int owner) {
    std::vector<Run> runs = collectRuns(s, owner);
    Cells out;
    for (size_t i = 0; i < runs.size(); ++i) {
        for (size_t j = 0; j < runs.size(); ++j) {
            if (i == j || runs[i].dir == runs[j].dir) continue;
            int a = static_cast<int>(runs[i].cells.size());
            int b = static_cast<int>(runs[j].cells.size());
            if ((a == 3 || a == 5) && (b == 4 || b == 5)) {
                addUnique(out, runs[i].cells);
                addUnique(out, runs[j].cells);
            }
        }
    }
    return out;
}

// The 8 lines of a 3x3 board: three rows, three columns and the two diagonals.
inline std::vector<Cells> threeByThreeLines() {
    std::vector<Cells> lines;
    for (int i = 0; i < 3; ++i) {
        lines.push_back({ {i, 0}, {i, 1}, {i, 2} });
        lines.push_back({ {0, i}, {1, i}, {2, i} });
    }
    lines.push_back({ {0, 0}, {1, 1}, {2, 2} });
    lines.push_back({ {0, 2}, {1, 1}, {2, 0} });
    return lines;
}

// Numerical: a full line whose three numbers add up to 15.
inline Cells numericalLines(const BoardSnapshot& s) {
    Cells out;
    if (s.rows != 3 || s.cols != 3) return out;
    for (const Cells& line : threeByThreeLines()) {
        int sum = 0, filled = 0;
        for (const Cell& p : line) {
            const CellView& v = s.cells[p.first][p.second];
            if (v.state == CellState::Occupied) {
                sum += std::atoi(v.displayText.c_str());
                ++filled;
            }
        }
        if (filled == 3 && sum == 15) addUnique(out, line);
    }
    return out;
}

// Word: a line whose three letters spell a word found in dic.txt.
// dic.txt is only read here (the same file the Word board reads).
inline const std::set<std::string>& dictionary() {
    static std::set<std::string> words;
    static bool loaded = false;
    if (!loaded) {
        loaded = true;
        std::ifstream file("dic.txt");
        std::string w;
        while (file >> w) words.insert(w);
    }
    return words;
}

inline Cells wordLines(const BoardSnapshot& s) {
    Cells out;
    if (s.rows != 3 || s.cols != 3) return out;
    const std::set<std::string>& dict = dictionary();
    for (const Cells& line : threeByThreeLines()) {
        std::string word;
        for (const Cell& p : line) {
            const CellView& v = s.cells[p.first][p.second];
            word += (v.state == CellState::Occupied && !v.displayText.empty()) ? v.displayText[0] : ' ';
        }
        if (dict.count(word) > 0) addUnique(out, line);
    }
    return out;
}

// gameId is the id used in GameRegistry ("c4", "pyramid", "4x4", ...).
// winnerIdx is 0 for Player 1 and 1 for Player 2.
inline Cells find(const std::string& gameId, const BoardSnapshot& s, int winnerIdx) {
    if (winnerIdx < 0 || winnerIdx > 1) return {};

    if (gameId == "c4")        return longRuns(s, winnerIdx, 4);
    if (gameId == "obstacles") return longRuns(s, winnerIdx, 4);
    if (gameId == "4x4")       return longRuns(s, winnerIdx, 3);
    if (gameId == "5x5")       return longRuns(s, winnerIdx, 3);  // the winner's scoring sequences
    if (gameId == "pyramid")   return pyramidLines(s, winnerIdx);
    if (gameId == "diamond")   return diamondLines(s, winnerIdx);
    if (gameId == "numerical") return numericalLines(s);
    if (gameId == "word")      return wordLines(s);

    return {};  // sus, misere, memory: no single winning line can be shown
}

} // namespace WinLine
