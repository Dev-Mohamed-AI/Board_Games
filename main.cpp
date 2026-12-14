#include "BoardGame_Framework.h"
#include <iostream>
#include "MemoryTicTacToe.h"
#include "NumericalTicTacToe.h"
#include <limits>
#include "SUS.h"
#include "connect_four.h"
#include "DiamondTicTacToe.h"
#include "PyramidTicTacToe.h"
#include "FourXFour.h"
#include "MisereTicTacToe.h"
#include "FiveByFiveTicTacToe.h"
#include "ObstaclesTicTacToe.h"
#include "WordTicTacToe.h"


void play_SUS() {
    std::shared_ptr<bgf::Board<char> > board = std::make_shared<SUSBoard>();
    std::shared_ptr<bgf::UI<char> > ui = std::make_shared<SUSConsoleUI>();
    std::array<std::shared_ptr<bgf::Player<char> >, 2> players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Diamond() {
    auto ui = std::make_shared<DiamondConsolUI>();
    auto board = std::make_shared<DiamondTicTacToe>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_Obstacles() {
    auto ui = std::make_shared<ObstaclesConsolUI>();
    auto board = std::make_shared<ObstaclesTicTacToe>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_connect_four() {
    std::shared_ptr<bgf::Board<char> > board = std::make_shared<connect_four_Board>();
    std::shared_ptr<bgf::UI<char> > ui = std::make_shared<connect_four_ConsoleUI>();
    std::array<std::shared_ptr<bgf::Player<char> >, 2> players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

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

void play_FiveByFive() {
    auto ui = std::make_shared<FiveByFiveConsoleUI>();
    auto board = std::make_shared<FiveByFiveBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}


void play_Word() {
    auto ui = std::make_shared<WordConsoleUI>();
    auto board = std::make_shared<WordBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}


int main() {
    while (true) {
        std::cout << "\n==============================\n"
                << "   FCAI Board Games Menu\n"
                << "==============================\n"
                << "1.SUS (3x3)\n"
                << "2.Four-in-a-row (6x7)\n"
                << "3.FIveByFive\n"
                << "4.Word\n"
                << "5.Misere Tic Tac Toe\n"
                << "6.Diamond Tic Tac Toe\n"
                << "7.FourXFour\n"
                << "8.Pyramid\n"
                << "9.Numerical Tic Tac Toe (3x3)\n"
                << "10.MemoryTicTacToe (3x3)\n"
                << "11.Obstacles Tic Tac Toe (6x6)\n"
                << "0. Exit\n"
                << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            if (std::cin.eof())break;
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
            case 1:
                play_SUS();
                break;
            case 2:
                play_connect_four();
                break;
            case 3:
                play_FiveByFive();
                break;
            case 4:
                play_Word();
                break;
            case 5:
                play_misere();
                break;
            case 6:
                play_Diamond();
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
            case 10:
                play_memory();
                break;
            case 11:
                play_Obstacles();
                break;
            default:
                std::cout << "Invalid choice. Try again.\n";
                break;
        }
    }
    return 0;
}
