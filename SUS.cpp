//
// Created by yousef on 12/12/2026.
//

#include "SUS.h"

SUSBoard::SUSBoard()
    :bgf::Board<char>(3,3,' '){}

int SUSBoard :: count_new_sus(int x, int y) const
{
    int count=0;
    if (board[x][0]=='S' && board[x][1]=='U' && board[x][2]=='S') count++;
    if (board[0][y]=='S' && board[1][y]=='U' && board[2][y]=='S') count++;
    if (x==y && board[0][0]=='S' && board[1][1]=='U' && board[2][2]=='S') count++;
    if (x+y==2 && board[0][2]=='S' && board[1][1]=='U' && board[2][0]=='S') count++;

    return count;
}
bool SUSBoard :: update_board(const bgf::Move<char>& move)
{
    int x=move.get_x();
    int y=move.get_y();
    char sym=move.get_symbol();

    if ( !in_bounds(x,y) || (sym != 'S' && sym != 'U') || board[x][y]!=' ')
    {
        return false;
    }
    board[x][y]=sym;
    if (sym=='S') Score_s += count_new_sus(x,y);
    else Score_u += count_new_sus(x,y);
    n_moves++;
    return true;
}

bool SUSBoard :: is_win(const bgf::Player<char>& player)const
{
    if (n_moves <9) return false;
    int my_score=0;
    int opp_score=0;
    if (player.get_symbol()=='S')
    {
        my_score=Score_s;
        opp_score=Score_u;
    }else
    {
        my_score=Score_u;
        opp_score=Score_s;
    }
    return my_score>opp_score;
}

bool SUSBoard :: is_lose(const bgf::Player<char>& player)const
{
    if (n_moves <9) return false;
    int my_score=0;
    int opp_score=0;
    if (player.get_symbol()=='S')
    {
        my_score=Score_s;
        opp_score=Score_u;
    }else
    {
        my_score=Score_u;
        opp_score=Score_s;
    }
    return opp_score > my_score;
}
bool SUSBoard :: is_draw(const bgf::Player<char>& player)const
{
    return n_moves==9 && Score_s == Score_u;
}

std::vector<bgf::Move<char>> SUSBoard :: get_valid_moves(char symbol)const
{
    std::vector<bgf::Move<char>> moves;
    if (symbol!='S' && symbol !='U') return moves;

    for (int i=0; i<rows; i++)
    {
        for (int j=0; j<columns ;j++)
        {
            if (board[i][j]==' ')
                moves.emplace_back(i,j,symbol);
        }
    }

    return moves;
}

SUSConsoleUI::SUSConsoleUI()
    :ConsoleUI<char>(3){}

std::array<std::shared_ptr<bgf::Player<char>>,2> SUSConsoleUI :: setup_players()
{
    auto create_player=[this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>>
    {
        std::string name =prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);
        if (type== bgf::PlayerType::AI)
        {
            std::cout <<"AI is not available in SUS, using Random instead.\n";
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
        create_player("Player S",'S'),
        create_player("Player U",'U')
    };
}

std::optional <bgf::Move<char>> SUSConsoleUI:: get_human_move(const bgf::Player<char>& player)
{
    int x ,y;
    std:: cout << player.get_name() << " (" << player.get_symbol() << ") ,enter x and y (0 to 2) : ";
    while (!(std::cin >> x >> y) || x<0 || x>2 || y<0 || y>2)
    {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(),'\n');
        std:: cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }
    return bgf::Move<char>(x,y,player.get_symbol());
}