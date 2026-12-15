cmake_minimum_required(VERSION 3.16)
project(BoardGames LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


set(GAME_SOURCES
        SUS.cpp
        connect_four.cpp
        FiveByFiveTicTacToe.cpp
        WordTicTacToe.cpp
        MisereTicTacToe.cpp
        DiamondTicTacToe.cpp
        FourXFour.cpp
        PyramidTicTacToe.cpp
        NumericalTicTacToe.cpp
        MemoryTicTacToe.cpp
        ObstaclesTicTacToe.cpp
)

# نسخ ملف القاموس dic.txt تلقائياً لمجلد التشغيل عشان لعبة Word تشتغل فوراً
configure_file(${CMAKE_SOURCE_DIR}/dic.txt ${CMAKE_CURRENT_BINARY_DIR}/dic.txt COPYONLY)

# 1. نسخة الـ Console الأصلية
add_executable(BoardGamesConsole main.cpp ${GAME_SOURCES})

# 2. نسخة الـ GUI الجديدة (Win32 API)
add_executable(BoardGamesGUI WIN32 gui_main.cpp ${GAME_SOURCES})
target_link_libraries(BoardGamesGUI PRIVATE gdi32 user32 gdiplus winmm)
