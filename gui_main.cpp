#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>

#include "gui/Theme.h"
#include "gui/RenderContext.h"
#include "gui/Screens.h"
#include "gui/Sound.h"
#include "gui/registry/GameRegistry.h"

#include "SUS.h"
#include "connect_four.h"
#include "FiveByFiveTicTacToe.h"
#include "WordTicTacToe.h"
#include "MisereTicTacToe.h"
#include "DiamondTicTacToe.h"
#include "FourXFour.h"
#include "PyramidTicTacToe.h"
#include "NumericalTicTacToe.h"
#include "MemoryTicTacToe.h"
#include "ObstaclesTicTacToe.h"

#include "gui/adapters/StandardCharAdapter.h"
#include "gui/adapters/FourXFourAdapter.h"
#include "gui/adapters/NumericalAdapter.h"
#include "gui/adapters/WordAdapter.h"

#include "gui/renderers/GridBoardRenderer.h"
#include "gui/renderers/PyramidRenderer.h"
#include "gui/renderers/ConnectFourRenderer.h"
#include "gui/renderers/NumericalRenderer.h"
#include "gui/renderers/WordRenderer.h"
#include "gui/renderers/FourXFourRenderer.h"

enum class ActiveView { Hub, Arena };

struct AppState {
    ActiveView view = ActiveView::Hub;
    bool showSetup = false;
    GameHubScreen hub;
    PlayerSetupModal setup;
    GameArenaScreen arena;
};

static AppState* g_app = nullptr;

void registerAllGames() {
    auto& reg = GameRegistry::instance();

    reg.registerGame({"sus", "SUS", "Puzzle", "3x3",
        "Form S-U-S sequences. Highest score after 9 moves wins.", true,
        [](){ return std::make_unique<StandardCharAdapter<SUSBoard>>('S', 'U'); },
        [](){ return std::make_unique<GridBoardRenderer>(); }});

    reg.registerGame({"c4", "Connect Four", "Strategy", "6x7",
        "Drop discs into columns to connect 4 in a row.", true,
        [](){ return std::make_unique<StandardCharAdapter<connect_four_Board>>('X', 'O'); },
        [](){ return std::make_unique<ConnectFourRenderer>(); }});

    reg.registerGame({"5x5", "Five By Five", "Classic", "5x5",
        "Most 3-in-a-row sequences after 24 moves wins.", true,
        [](){ return std::make_unique<StandardCharAdapter<FiveByFiveBoard>>('X', 'O'); },
        [](){ return std::make_unique<GridBoardRenderer>(); }});

    reg.registerGame({"word", "Word Tic-Tac-Toe", "Puzzle", "Words",
        "Place letters to form a valid 3-letter word from dic.txt.", true,
        [](){ return std::make_unique<WordAdapter>(); },
        [](){ return std::make_unique<WordRenderer>(); }});

    reg.registerGame({"misere", "Misere", "Classic", "3x3",
        "Reverse rules: avoid making 3 in a row!", true,
        [](){ return std::make_unique<StandardCharAdapter<MisereTicTacToe>>('X', 'O'); },
        [](){ return std::make_unique<GridBoardRenderer>(); }});

    reg.registerGame({"diamond", "Diamond", "Special Grid", "7x7",
        "Form both a 3-line and a 4-line in different directions.", true,
        [](){ return std::make_unique<StandardCharAdapter<DiamondTicTacToe>>('X', 'O', '.'); },
        [](){ return std::make_unique<GridBoardRenderer>(); }});

    reg.registerGame({"4x4", "Four X Four", "Strategy", "4x4",
        "Select your piece and move it to an adjacent cell to make 3 in a row.", true,
        [](){ return std::make_unique<FourXFourAdapter>(); },
        [](){ return std::make_unique<FourXFourRenderer>(); }});

    reg.registerGame({"pyramid", "Pyramid", "Special Grid", "3x5",
        "Make 3 in a row on the pyramid board.", true,
        [](){ return std::make_unique<StandardCharAdapter<PyramidTicTacToe>>('X', 'O', '*'); },
        [](){ return std::make_unique<PyramidRenderer>(); }});

    reg.registerGame({"numerical", "Numerical", "Puzzle", "1-9",
        "Make a line summing to 15 (Player 1: Odd, Player 2: Even).", true,
        [](){ return std::make_unique<NumericalAdapter>(); },
        [](){ return std::make_unique<NumericalRenderer>(); }});

    reg.registerGame({"memory", "Memory", "Classic", "3x3",
        "Marks are hidden after placement. Remember where you played!", true,
        [](){ return std::make_unique<StandardCharAdapter<MemoryTicTacToe>>('X', 'O', '\0', '\0', '*'); },
        [](){ return std::make_unique<GridBoardRenderer>(); }});

    reg.registerGame({"obstacles", "Obstacles", "Special Grid", "6x6",
        "Make 4 in a row while random obstacles (#) appear.", true,
        [](){ return std::make_unique<StandardCharAdapter<ObstaclesTicTacToe>>('X', 'O', '\0', '#'); },
        [](){ return std::make_unique<GridBoardRenderer>(); }});
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;

    switch (msg) {
    case WM_GETMINMAXINFO: {
        auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
        mmi->ptMinTrackSize.x = 840;
        mmi->ptMinTrackSize.y = 640;
        return 0;
    }

    case WM_TIMER:
        if (g_app && !g_app->showSetup && g_app->view == ActiveView::Arena && g_app->arena.tickAI()) {
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;

    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_CHAR: {
        if (!g_app) break;
        UIEvent ev;
        if (msg == WM_MOUSEMOVE) {
            ev.type = UIEvent::Type::MouseMove;
            ev.mouseX = static_cast<float>(GET_X_LPARAM(lParam));
            ev.mouseY = static_cast<float>(GET_Y_LPARAM(lParam));
        } else if (msg == WM_LBUTTONDOWN) {
            ev.type = UIEvent::Type::MouseClick;
            ev.mouseX = static_cast<float>(GET_X_LPARAM(lParam));
            ev.mouseY = static_cast<float>(GET_Y_LPARAM(lParam));
        } else {
            ev.type = UIEvent::Type::KeyPress;
            ev.keyChar = static_cast<wchar_t>(wParam);
        }

        // Each screen returns true only when something visible changed. A mouse move
        // that does not change the hover target therefore costs no repaint at all.
        bool needsRepaint;
        if (g_app->showSetup) needsRepaint = g_app->setup.handleEvent(ev, w, h);
        else if (g_app->view == ActiveView::Hub) needsRepaint = g_app->hub.handleEvent(ev, w, h);
        else needsRepaint = g_app->arena.handleEvent(ev, w, h);

        if (needsRepaint) InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_SETCURSOR: {
        // Only decide the cursor inside the client area; borders keep the system cursor.
        if (g_app && LOWORD(lParam) == HTCLIENT) {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);

            bool hand;
            if (g_app->showSetup) hand = g_app->setup.wantsHandCursor(pt.x, pt.y, w, h);
            else if (g_app->view == ActiveView::Hub) hand = g_app->hub.wantsHandCursor(pt.x, pt.y, w, h);
            else hand = g_app->arena.wantsHandCursor(pt.x, pt.y, w, h);

            SetCursor(LoadCursor(nullptr, hand ? IDC_HAND : IDC_ARROW));
            return TRUE;
        }
        break;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        if (w > 0 && h > 0) {
            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
            HGDIOBJ oldBmp = SelectObject(memDC, memBmp);

            {
                RenderContext ctx(memDC, w, h);
                ctx.clearGradient(Theme::Background, Theme::BackgroundDeep);

                if (g_app) {
                    if (g_app->view == ActiveView::Hub) g_app->hub.render(ctx);
                    else g_app->arena.render(ctx);

                    if (g_app->showSetup) g_app->setup.render(ctx);
                }
            }

            BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
            SelectObject(memDC, oldBmp);
            DeleteObject(memBmp);
            DeleteDC(memDC);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_DESTROY:
        KillTimer(hwnd, 1);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE /*hPrev*/, LPSTR /*lpCmd*/, int nCmdShow) {
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken = 0;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr);

    // Build the six sound effects in memory once (no files needed).
    SoundManager::init();

    {
        registerAllGames();

        AppState app;
        g_app = &app;

        app.hub.onSelectGame = [&](const GameDescriptor& g) {
            app.setup.open(g);
            app.showSetup = true;
        };
        app.setup.onCancel = [&]() { app.showSetup = false; };
        app.setup.onStart = [&](const GameDescriptor& g, const PlayerSetupConfig& p1, const PlayerSetupConfig& p2) {
            app.showSetup = false;
            app.arena.start(g, p1, p2);
            app.view = ActiveView::Arena;
        };
        app.arena.onBackToHub = [&]() { app.view = ActiveView::Hub; };
        app.arena.onChangePlayers = [&](const GameDescriptor& g) {
            app.setup.open(g);
            app.showSetup = true;
        };

        WNDCLASSW wc{};
        wc.lpfnWndProc = WndProc;
        wc.hInstance = hInst;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.lpszClassName = L"FCAIBoardGamesPlatform";
        RegisterClassW(&wc);

        HWND hwnd = CreateWindowExW(
            0, wc.lpszClassName, L"FCAI Board Games Platform",
            WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1040, 760,
            nullptr, nullptr, hInst, nullptr
        );

        ShowWindow(hwnd, nCmdShow);
        SetTimer(hwnd, 1, 350, nullptr);

        MSG msg;
        while (GetMessageW(&msg, nullptr, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }

        g_app = nullptr;
    }

    // Cached GDI+ fonts must be destroyed before GDI+ itself is shut down.
    FontCache::release();

    Gdiplus::GdiplusShutdown(gdiplusToken);
    return 0;
}
