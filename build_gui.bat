@echo off
echo Compiling FCAI Board Games Win32 GUI (GDI+)...
g++ -std=c++17 gui_main.cpp SUS.cpp connect_four.cpp FiveByFiveTicTacToe.cpp WordTicTacToe.cpp MisereTicTacToe.cpp DiamondTicTacToe.cpp FourXFour.cpp PyramidTicTacToe.cpp NumericalTicTacToe.cpp MemoryTicTacToe.cpp ObstaclesTicTacToe.cpp -o BoardGamesGUI.exe -lgdi32 -luser32 -lgdiplus -lwinmm -mwindows
if %errorlevel% neq 0 (
    echo Build FAILED!
    pause
    exit /b %errorlevel%
)
echo Build SUCCEEDED! Run BoardGamesGUI.exe
pause
