#include "BoardGame_Framework.h"
#include <iostream>
#include "MemoryTicTacToe.h"
#include "NumericalTicTacToe.h"
#include <limits>
#include "PyramidTicTacToe.h"
#include "FourXFour.h"
#include "MisereTicTacToe.h"

void play_numerical() {
    auto ui = std::make_shared<NumericalConsolUI>();
    auto board = std::make_shared<NumericalTicTacToe>();
    auto players = ui->setup_players();
    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_misere() {
    auto ui = std::make_shared<MisereConsolUI>();
    auto board = std::make_shared<MisereTicTacToe>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_memory() {
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto board = std::make_shared<MemoryTicTacToe>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_FourXFourBoard() {
    auto ui = std::make_shared<FourXFourConsoleUI>();
    auto board = std::make_shared<FourXFourBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Pyramid() {
    auto ui = std::make_shared<PyramidConsoleUI>();
    auto board = std::make_shared<PyramidTicTacToe>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
                << "   FCAI Board Games Menu\n"
                << "==============================\n"
                << "7.FourXFour\n"
                << "5.Misere Tic Tac Toe\n"
                << "8.Pyramid\n"
                << "9.Numerical Tic Tac Toe (3x3)\n"
                << "13.MemoryTicTacToe (3x3)\n"
                << "0. Exit\n"
                << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
            case 5:
                play_misere();
                break;
            case 7:
                play_FourXFourBoard();
                break;
            case 8:
                play_Pyramid();
                break;
            case 9:
                play_numerical();
                break;
            case 13:
                play_memory();
                break;
            default:
                std::cout << "Invalid choice. Try again.\n";
                break;
        }
    }
    return 0;
}
