#pragma once
#include "RenderContext.h"
#include "Theme.h"
#include "registry/GameRegistry.h"
#include "renderers/IBoardRenderer.h"
#include <functional>
#include <string>
#include <vector>
#include <memory>

class GameHubScreen {
public:
    std::function<void(const GameDescriptor&)> onSelectGame;

    void handleEvent(const UIEvent& ev, int winW, int /*winH*/) {
        const auto& games = GameRegistry::instance().getAllGames();
        auto rects = computeCardRects(winW, static_cast<int>(games.size()));

        if (ev.type == UIEvent::Type::MouseMove) {
            hoveredIndex_ = -1;
            for (size_t i = 0; i < rects.size(); ++i) {
                if (rects[i].contains(static_cast<int>(ev.mouseX), static_cast<int>(ev.mouseY))) {
                    hoveredIndex_ = static_cast<int>(i);
                    break;
                }
            }
        } else if (ev.type == UIEvent::Type::MouseClick) {
            for (size_t i = 0; i < rects.size(); ++i) {
                if (rects[i].contains(static_cast<int>(ev.mouseX), static_cast<int>(ev.mouseY))) {
                    if (games[i].isAvailable && onSelectGame) onSelectGame(games[i]);
                    break;
                }
            }
        }
    }

    void render(RenderContext& ctx) {
        ctx.drawText(L"FCAI Board Games Platform", { 0, 20, ctx.width(), 42 }, Theme::TextPrimary, 30.0f, true);
        ctx.drawText(L"Select a game to configure players and start playing",
                     { 0, 60, ctx.width(), 24 }, Theme::TextSecondary, 14.0f, false);

        const auto& games = GameRegistry::instance().getAllGames();
        auto rects = computeCardRects(ctx.width(), static_cast<int>(games.size()));

        for (size_t i = 0; i < games.size(); ++i) {
            const auto& g = games[i];
            const Rect& r = rects[i];
            bool hovered = (static_cast<int>(i) == hoveredIndex_) && g.isAvailable;

            ctx.drawShadow(r, 14.0f, hovered ? 6 : 4, hovered ? 110 : 75);
            ctx.drawRoundedRectGradient(
                r, 14.0f,
                hovered ? Theme::SurfaceHover : Theme::SurfaceTop,
                Theme::Surface,
                hovered ? Theme::Accent : Theme::Border,
                hovered ? 2.2f : 1.2f
            );

            ctx.drawText(Theme::toWide(g.title), { r.x + 14, r.y + 18, r.width - 28, 30 },
                         Theme::TextPrimary, 19.0f, true);

            // Badge pill + category
            Rect pill{ r.x + r.width / 2 - 78, r.y + 58, 156, 26 };
            ctx.drawRoundedRect(pill, 13.0f,
                                Theme::withAlpha(Theme::Accent, 45),
                                Theme::withAlpha(Theme::Player1, 130), 1.0f);
            std::string sub = g.badge + "  |  " + g.category;
            ctx.drawText(Theme::toWide(sub), pill, Theme::Player1, 13.0f, true);
        }
    }

private:
    std::vector<Rect> computeCardRects(int winW, int count) const {
        std::vector<Rect> rects;
        int cols = 4, margin = 26, gap = 16;
        int cardW = (winW - margin * 2 - gap * (cols - 1)) / cols;
        int cardH = 108, startY = 100;
        for (int i = 0; i < count; ++i) {
            rects.push_back({
                margin + (i % cols) * (cardW + gap),
                startY + (i / cols) * (cardH + gap),
                cardW, cardH
            });
        }
        return rects;
    }

    int hoveredIndex_ = -1;
};

class PlayerSetupModal {
public:
    std::function<void(const GameDescriptor&, const PlayerSetupConfig&, const PlayerSetupConfig&)> onStart;
    std::function<void()> onCancel;

    void open(const GameDescriptor& game) {
        game_ = &game;
        p1NameW_ = L"Player 1";
        p2NameW_ = L"Player 2";
        p1_ = { "Player 1", 0 };
        p2_ = { "Player 2", 0 };
        activeField_ = 0;
        hoveredBtn_ = 0;
    }

    void handleEvent(const UIEvent& ev, int winW, int winH) {
        if (!game_) return;
        Rect m = getModalRect(winW, winH);
        Rect p1Name   { m.x + 30,  m.y + 118, 220, 38 };
        Rect p1Type   { m.x + 266, m.y + 118, 174, 38 };
        Rect p2Name   { m.x + 30,  m.y + 198, 220, 38 };
        Rect p2Type   { m.x + 266, m.y + 198, 174, 38 };
        Rect cancelBtn{ m.x + 30,  m.y + 298, 190, 44 };
        Rect startBtn { m.x + 250, m.y + 298, 190, 44 };

        if (ev.type == UIEvent::Type::MouseMove) {
            int mx = static_cast<int>(ev.mouseX), my = static_cast<int>(ev.mouseY);
            hoveredBtn_ = 0;
            if (p1Type.contains(mx, my)) hoveredBtn_ = 1;
            else if (p2Type.contains(mx, my)) hoveredBtn_ = 2;
            else if (cancelBtn.contains(mx, my)) hoveredBtn_ = 3;
            else if (startBtn.contains(mx, my)) hoveredBtn_ = 4;
            return;
        }

        if (ev.type == UIEvent::Type::MouseClick) {
            int mx = static_cast<int>(ev.mouseX), my = static_cast<int>(ev.mouseY);
            if (p1Name.contains(mx, my)) activeField_ = 0;
            else if (p2Name.contains(mx, my)) activeField_ = 1;
            else if (p1Type.contains(mx, my)) p1_.typeIndex = (p1_.typeIndex + 1) % 3;
            else if (p2Type.contains(mx, my)) p2_.typeIndex = (p2_.typeIndex + 1) % 3;
            else if (startBtn.contains(mx, my) && onStart) {
                p1_.name = Theme::toUtf8(p1NameW_);
                p2_.name = Theme::toUtf8(p2NameW_);
                onStart(*game_, p1_, p2_);
            } else if (cancelBtn.contains(mx, my) && onCancel) {
                onCancel();
            }
        } else if (ev.type == UIEvent::Type::KeyPress) {
            std::wstring& target = (activeField_ == 0) ? p1NameW_ : p2NameW_;
            if (ev.keyChar == L'\b') {
                if (!target.empty()) target.pop_back();
            } else if (ev.keyChar == L'\r' && onStart) {
                p1_.name = Theme::toUtf8(p1NameW_);
                p2_.name = Theme::toUtf8(p2NameW_);
                onStart(*game_, p1_, p2_);
            } else if (ev.keyChar == 27 && onCancel) {
                onCancel();
            } else if (ev.keyChar >= 32 && ev.keyChar != 127 && target.size() < 18) {
                target.push_back(ev.keyChar);
            }
        }
    }

    void render(RenderContext& ctx) {
        if (!game_) return;

        // Translucent backdrop scrim
        ctx.fillRect({ 0, 0, ctx.width(), ctx.height() }, Theme::ModalScrim);

        Rect m = getModalRect(ctx.width(), ctx.height());
        ctx.drawShadow(m, 18.0f, 10, 145);
        ctx.drawRoundedRectGradient(m, 18.0f, Theme::SurfaceTop, Theme::Surface, Theme::Accent, 2.0f);

        ctx.drawText(Theme::toWide("Setup: " + game_->title),
                     { m.x + 20, m.y + 18, m.width - 40, 34 }, Theme::TextPrimary, 24.0f, true);
        ctx.drawText(Theme::toWide(game_->shortRules),
                     { m.x + 20, m.y + 56, m.width - 40, 28 }, Theme::TextSecondary, 14.0f, false);

        auto typeLabel = [](int idx) -> std::wstring {
            if (idx == 1) return L"Type: Random AI";
            if (idx == 2) return L"Smart AI -> Random";
            return L"Type: Human";
        };

        // Player 1 row
        ctx.drawText(L"Player 1", { m.x + 30, m.y + 90, 120, 24 }, Theme::Player1, 16.0f, true, TextAlign::Left);
        ctx.drawRoundedRect({ m.x + 30, m.y + 118, 220, 38 }, 9.0f, Theme::Background,
                            activeField_ == 0 ? Theme::Player1 : Theme::Border, activeField_ == 0 ? 2.0f : 1.2f);
        std::wstring p1Display = p1NameW_ + (activeField_ == 0 ? L"|" : L"");
        ctx.drawText(p1Display, { m.x + 42, m.y + 118, 198, 38 }, Theme::TextPrimary, 15.0f, false, TextAlign::Left);

        ctx.drawRoundedRect({ m.x + 266, m.y + 118, 174, 38 }, 9.0f,
                            hoveredBtn_ == 1 ? Theme::SurfaceHover : Theme::Background,
                            hoveredBtn_ == 1 ? Theme::Accent : Theme::Border, 1.3f);
        ctx.drawText(typeLabel(p1_.typeIndex), { m.x + 266, m.y + 118, 174, 38 }, Theme::TextPrimary, 14.0f, true);

        // Player 2 row
        ctx.drawText(L"Player 2", { m.x + 30, m.y + 170, 120, 24 }, Theme::Player2, 16.0f, true, TextAlign::Left);
        ctx.drawRoundedRect({ m.x + 30, m.y + 198, 220, 38 }, 9.0f, Theme::Background,
                            activeField_ == 1 ? Theme::Player2 : Theme::Border, activeField_ == 1 ? 2.0f : 1.2f);
        std::wstring p2Display = p2NameW_ + (activeField_ == 1 ? L"|" : L"");
        ctx.drawText(p2Display, { m.x + 42, m.y + 198, 198, 38 }, Theme::TextPrimary, 15.0f, false, TextAlign::Left);

        ctx.drawRoundedRect({ m.x + 266, m.y + 198, 174, 38 }, 9.0f,
                            hoveredBtn_ == 2 ? Theme::SurfaceHover : Theme::Background,
                            hoveredBtn_ == 2 ? Theme::Accent : Theme::Border, 1.3f);
        ctx.drawText(typeLabel(p2_.typeIndex), { m.x + 266, m.y + 198, 174, 38 }, Theme::TextPrimary, 14.0f, true);

        if (p1_.typeIndex == 2 || p2_.typeIndex == 2) {
            ctx.drawText(L"Note: Smart AI is not available in this game; Random AI will be used.",
                         { m.x + 20, m.y + 250, m.width - 40, 26 }, Theme::Warning, 13.5f, false);
        }

        // Action Buttons
        ctx.drawRoundedRect({ m.x + 30, m.y + 298, 190, 44 }, 11.0f,
                            hoveredBtn_ == 3 ? Theme::SurfaceHover : Theme::Background,
                            hoveredBtn_ == 3 ? Theme::TextSecondary : Theme::Border, 1.4f);
        ctx.drawText(L"Cancel", { m.x + 30, m.y + 298, 190, 44 }, Theme::TextPrimary, 16.0f, true);

        ctx.drawRoundedRectGradient({ m.x + 250, m.y + 298, 190, 44 }, 11.0f,
                                    hoveredBtn_ == 4 ? Gdiplus::Color(255, 118, 121, 250) : Theme::Accent,
                                    Theme::AccentDark, Theme::Accent, 1.4f);
        ctx.drawText(L"Start Game", { m.x + 250, m.y + 298, 190, 44 }, Theme::TextPrimary, 16.0f, true);
    }

private:
    Rect getModalRect(int winW, int winH) const {
        return { (winW - 470) / 2, (winH - 368) / 2, 470, 368 };
    }

    const GameDescriptor* game_ = nullptr;
    std::wstring p1NameW_, p2NameW_;
    PlayerSetupConfig p1_, p2_;
    int activeField_ = 0;
    int hoveredBtn_ = 0;
};

class GameArenaScreen {
public:
    std::function<void()> onBackToHub;
    std::function<void(const GameDescriptor&)> onChangePlayers;

    void start(const GameDescriptor& game, const PlayerSetupConfig& p1, const PlayerSetupConfig& p2) {
        currentGame_ = &game;
        gameTitle_ = game.title;
        adapter_ = game.createAdapter();
        renderer_ = game.createRenderer();
        adapter_->initialize(p1, p2);

        p1Wins_ = 0;
        p2Wins_ = 0;
        draws_ = 0;
        roundRecorded_ = false;
        lastMove_.reset();
        toastMsg_.clear();
        hoveredTopBtn_ = 0;
    }

    bool tickAI() {
        bool needRepaint = false;
        if (!toastMsg_.empty() && (GetTickCount() - toastStartTime_) >= 2000u) {
            toastMsg_.clear();
            needRepaint = true;
        }

        if (!adapter_ || adapter_->getOutcome() != GameOutcome::Ongoing) return needRepaint;
        if (!isHumanTurn()) {
            BoardSnapshot before = adapter_->getBoardState();
            bool moved = adapter_->stepAI();
            if (moved) {
                updateLastMove(before, adapter_->getBoardState());
                checkAndRecordOutcome();
                needRepaint = true;
            }
        }
        return needRepaint;
    }

    void handleEvent(const UIEvent& ev, int winW, int winH) {
        if (!adapter_ || !renderer_) return;

        Rect backBtn         { 24,          18, 104, 38 };
        Rect changePlayersBtn{ winW - 294,  18, 150, 38 };
        Rect restartBtn      { winW - 134,  18, 110, 38 };

        if (ev.type == UIEvent::Type::MouseMove) {
            int mx = static_cast<int>(ev.mouseX), my = static_cast<int>(ev.mouseY);
            hoveredTopBtn_ = 0;
            if (backBtn.contains(mx, my)) hoveredTopBtn_ = 1;
            else if (changePlayersBtn.contains(mx, my)) hoveredTopBtn_ = 2;
            else if (restartBtn.contains(mx, my)) hoveredTopBtn_ = 3;
        } else if (ev.type == UIEvent::Type::MouseClick) {
            int mx = static_cast<int>(ev.mouseX), my = static_cast<int>(ev.mouseY);
            if (backBtn.contains(mx, my) && onBackToHub) { onBackToHub(); return; }
            if (changePlayersBtn.contains(mx, my) && currentGame_ && onChangePlayers) {
                onChangePlayers(*currentGame_);
                return;
            }
            if (restartBtn.contains(mx, my)) {
                adapter_->reset();
                renderer_->clearSelection();
                roundRecorded_ = false;
                lastMove_.reset();
                toastMsg_.clear();
                return;
            }
        }

        if (adapter_->getOutcome() != GameOutcome::Ongoing) return;

        bool human = isHumanTurn();
        int curPlayerIdx = adapter_->getCurrentPlayerIndex();
        auto payloads = human ? adapter_->getAvailablePayloads() : std::vector<std::string>{};
        std::string feedback;
        BoardSnapshot before = adapter_->getBoardState();

        auto move = renderer_->handleInput(ev, getBoardBounds(winW, winH), before, payloads, human, curPlayerIdx, &feedback);
        if (!feedback.empty()) {
            showToast(feedback);
        }
        if (move.has_value()) {
            if (adapter_->submitMove(*move)) {
                toastMsg_.clear();
                updateLastMove(before, adapter_->getBoardState());
                checkAndRecordOutcome();
            } else {
                showToast("Invalid move!");
            }
        }
    }

    void render(RenderContext& ctx) {
        if (!adapter_ || !renderer_) return;

        // Top Bar: Hub | Title | Change Players | Restart
        ctx.drawRoundedRect({ 24, 18, 104, 38 }, 9.0f,
                            hoveredTopBtn_ == 1 ? Theme::SurfaceHover : Theme::Surface,
                            hoveredTopBtn_ == 1 ? Theme::Accent : Theme::Border, 1.3f);
        ctx.drawText(L"<- Hub", { 24, 18, 104, 38 }, Theme::TextPrimary, 14.5f, true);

        ctx.drawText(Theme::toWide(gameTitle_), { 138, 18, ctx.width() - 444, 38 }, Theme::TextPrimary, 23.0f, true);

        ctx.drawRoundedRect({ ctx.width() - 294, 18, 150, 38 }, 9.0f,
                            hoveredTopBtn_ == 2 ? Theme::Accent : Theme::SurfaceHover,
                            Theme::Accent, 1.3f);
        ctx.drawText(L"Change Players", { ctx.width() - 294, 18, 150, 38 }, Theme::TextPrimary, 14.5f, true);

        ctx.drawRoundedRect({ ctx.width() - 134, 18, 110, 38 }, 9.0f,
                            hoveredTopBtn_ == 3 ? Theme::SurfaceHover : Theme::Surface,
                            hoveredTopBtn_ == 3 ? Theme::Accent : Theme::Border, 1.3f);
        ctx.drawText(L"Restart", { ctx.width() - 134, 18, 110, 38 }, Theme::TextPrimary, 14.5f, true);

        // Players HUD + Session Scoreboard
        auto players = adapter_->getPlayersInfo();
        bool ongoing = (adapter_->getOutcome() == GameOutcome::Ongoing);
        if (players.size() == 2) {
            Rect p1Card   { 24,                  72, 260, 58 };
            Rect scoreCard{ ctx.width() / 2 - 92, 75, 184, 52 };
            Rect p2Card   { ctx.width() - 284,   72, 260, 58 };

            bool p1Active = ongoing && players[0].isCurrentTurn;
            bool p2Active = ongoing && players[1].isCurrentTurn;

            ctx.drawShadow(p1Card, 12.0f, 3, 60);
            ctx.drawRoundedRectGradient(p1Card, 12.0f, Theme::SurfaceTop, Theme::Surface,
                                        p1Active ? Theme::Player1 : Theme::Border, p1Active ? 2.4f : 1.2f);
            ctx.drawText(Theme::toWide(players[0].name + " (" + players[0].symbol + ")"),
                         p1Card, Theme::Player1, 16.5f, true);

            ctx.drawShadow(scoreCard, 12.0f, 3, 55);
            ctx.drawRoundedRectGradient(scoreCard, 12.0f, Theme::SurfaceTop, Theme::Surface, Theme::Border, 1.2f);
            std::string scoreText = std::to_string(p1Wins_) + "  -  " + std::to_string(draws_) + "  -  " + std::to_string(p2Wins_);
            ctx.drawText(Theme::toWide(scoreText), scoreCard, Theme::TextPrimary, 17.0f, true);

            ctx.drawShadow(p2Card, 12.0f, 3, 60);
            ctx.drawRoundedRectGradient(p2Card, 12.0f, Theme::SurfaceTop, Theme::Surface,
                                        p2Active ? Theme::Player2 : Theme::Border, p2Active ? 2.4f : 1.2f);
            ctx.drawText(Theme::toWide(players[1].name + " (" + players[1].symbol + ")"),
                         p2Card, Theme::Player2, 16.5f, true);
        }

        // Board
        bool human = ongoing && isHumanTurn();
        int curPlayerIdx = adapter_->getCurrentPlayerIndex();
        auto hints = human ? adapter_->getLegalMoves(renderer_->getSelectedCell()) : std::vector<LegalMoveHint>{};
        auto payloads = human ? adapter_->getAvailablePayloads() : std::vector<std::string>{};

        renderer_->render(ctx, getBoardBounds(ctx.width(), ctx.height()),
                          adapter_->getBoardState(), hints, payloads, human, curPlayerIdx, lastMove_);

        // End-of-round Banner OR Toast Notification
        if (!ongoing) {
            Rect banner{ ctx.width() / 2 - 225, ctx.height() - 68, 450, 48 };
            ctx.drawShadow(banner, 14.0f, 4, 110);
            ctx.drawRoundedRectGradient(banner, 14.0f, Theme::Accent, Theme::AccentDark, Theme::TextPrimary, 2.0f);
            ctx.drawText(Theme::toWide(adapter_->getStatusMessage()), banner, Theme::TextPrimary, 20.0f, true);
        } else if (!toastMsg_.empty() && (GetTickCount() - toastStartTime_) < 2000u) {
            Rect toast{ ctx.width() / 2 - 195, ctx.height() - 56, 390, 38 };
            ctx.drawShadow(toast, 10.0f, 3, 80);
            ctx.drawRoundedRect(toast, 10.0f, Theme::WarningBg, Theme::Warning, 1.4f);
            ctx.drawText(Theme::toWide(toastMsg_), toast, Theme::Warning, 14.5f, true);
        }
    }

private:
    void showToast(const std::string& msg) {
        toastMsg_ = msg;
        toastStartTime_ = GetTickCount();
    }

    void checkAndRecordOutcome() {
        auto out = adapter_->getOutcome();
        if (out != GameOutcome::Ongoing && !roundRecorded_) {
            roundRecorded_ = true;
            if (out == GameOutcome::Player1Win) ++p1Wins_;
            else if (out == GameOutcome::Player2Win) ++p2Wins_;
            else if (out == GameOutcome::Draw) ++draws_;
            if (renderer_) renderer_->clearSelection();
        }
    }

    void updateLastMove(const BoardSnapshot& before, const BoardSnapshot& after) {
        if (before.rows != after.rows || before.cols != after.cols) return;
        for (int r = 0; r < after.rows; ++r) {
            for (int c = 0; c < after.cols; ++c) {
                if (after.cells[r][c].state != CellState::Empty &&
                    after.cells[r][c].state != CellState::Blocked &&
                    (before.cells[r][c].state != after.cells[r][c].state ||
                     before.cells[r][c].displayText != after.cells[r][c].displayText)) {
                    lastMove_ = { r, c };
                    return;
                }
            }
        }
    }

    bool isHumanTurn() const {
        if (!adapter_) return false;
        auto players = adapter_->getPlayersInfo();
        int idx = adapter_->getCurrentPlayerIndex();
        return idx >= 0 && idx < static_cast<int>(players.size()) && !players[idx].isAI;
    }

    Rect getBoardBounds(int winW, int winH) const {
        return { 40, 148, winW - 80, winH - 224 };
    }

    const GameDescriptor* currentGame_ = nullptr;
    std::string gameTitle_;
    std::unique_ptr<IGameAdapter> adapter_;
    std::unique_ptr<IBoardRenderer> renderer_;

    int p1Wins_ = 0, p2Wins_ = 0, draws_ = 0;
    bool roundRecorded_ = false;
    std::optional<std::pair<int, int>> lastMove_;
    std::string toastMsg_;
    DWORD toastStartTime_ = 0;
    int hoveredTopBtn_ = 0;
};
