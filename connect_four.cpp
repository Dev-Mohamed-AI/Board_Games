//
// Created by yousef on 13/12/2026.
//

#include "connect_four.h"
connect_four_Board::connect_four_Board():bgf::Board<char>(6,7,' '){}

bool connect_four_Board:: update_board(const bgf::Move<char>& move)
{
    int y=move.get_y();
    if (y<0 || y>= columns) return false;
    int x=next_row[y];
    char sym=move.get_symbol();

    if ( (sym!='X' && sym!='O') || x<0)
    {
        return false;
    }
    board[x][y]=sym;
    next_row[y]--;
    n_moves++;
    return true;
}

bool connect_four_Board :: is_win(const bgf::Player<char>& player) const
{
    char sym=player.get_symbol();

    for (int r=0; r<rows-3;r++)
    {
        for (int c=0;c<columns;c++)
        {
            if (board[r][c]== sym &&
                board[r+1][c]== sym &&
                board[r+2][c]==sym &&
                board[r+3][c] == sym)
                return true;
        }
    }
    for (int c=0; c<columns-3;c++)
    {
        for (int r=0;r<rows;r++)
        {
            if (board[r][c]== sym &&
                board[r][c+1]== sym &&
                board[r][c+2]==sym &&
                board[r][c+3] == sym)
                return true;
        }
    }
    for (int c=0; c<columns-3;c++)
    {
        for (int r=0;r<rows-3;r++)
        {
            if (board[r][c]== sym &&
                board[r+1][c+1]== sym &&
                board[r+2][c+2]==sym &&
                board[r+3][c+3] == sym)
                return true;
        }
    }
    for (int c=columns-1; c>2;c--)
    {
        for (int r=0;r<rows-3;r++)
        {
            if (board[r][c]== sym &&
                board[r+1][c-1]== sym &&
                board[r+2][c-2]==sym &&
                board[r+3][c-3] == sym)
                return true;
        }
    }
    return false;
}

bool connect_four_Board :: is_draw(const bgf::Player<char>& player) const
{
    return n_moves==rows*columns && !is_win(player);
}

std::vector<bgf::Move<char>> connect_four_Board:: get_valid_moves(char symbol) const
{
    std:: vector <bgf::Move<char>> moves;
    if (symbol!='X' && symbol!='O') return moves;

    for (int c=0; c<columns;c++)
    {
        if (next_row[c]>=0)
            moves.emplace_back(next_row[c],c,symbol);
    }
    return moves;
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> connect_four_ConsoleUI:: setup_players()
{
    auto create_player =[this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>>
    {
        std::string name=prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::AI)
        {
            std::cout <<"AI is not available in Four-in-a-row, using Random instead.\n";
            type=bgf::PlayerType::RANDOM;
        }
        switch (type)
        {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name,symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name,symbol,bgf::PlayerType::HUMAN);
        }
    };
    return{
        create_player("Player X",'X'),
        create_player("Player O",'O')
    };
}

std::optional<bgf::Move<char>> connect_four_ConsoleUI:: get_human_move (const bgf::Player<char>& player)
{
    int y;
    std::cout << player.get_name() << " (" << player.get_symbol() << "), enter column number (0 to 6)";
    while (!(std::cin >> y) || y<0 || y>6)
    {
        std::cin.clear();
        std::cout << "Invalid input. Please enter number between 0 and 6: ";
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(),'\n');
    }
    return bgf::Move<char>(0,y,player.get_symbol());
}