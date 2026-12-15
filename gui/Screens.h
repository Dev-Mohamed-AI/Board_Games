#pragma once
#include "RenderContext.h"
#include "Theme.h"
#include "Sound.h"
#include "WinLine.h"
#include "registry/GameRegistry.h"
#include "renderers/IBoardRenderer.h"
#include <algorithm>
#include <functional>
#include <string>
#include <vector>
#include <memory>

// Every handleEvent() below returns true when something changed that needs a repaint.
// For mouse moves that is only the case when the hover target really changed.

class GameHubScreen {
public:
    std::function<void(const GameDescriptor&)> onSelectGame;

    bool handleEvent(const UIEvent& ev, int winW, int /*winH*/) {
        const auto& games = GameRegistry::instance().getAllGames();
        auto rects = computeCardRects(winW, static_cast<int>(games.size()));

        if (ev.type == UIEvent::Type::MouseMove) {
            int newHover = -1;
            for (size_t i = 0; i < rects.size(); ++i) {
                if (rects[i].contains(static_cast<int>(ev.mouseX), static_cast<int>(ev.mouseY))) {
                    newHover = static_cast<int>(i);
                    break;
                }
            }
            bool changed = (newHover != hoveredIndex_);
            hoveredIndex_ = newHover;
            return changed;
        } else if (ev.type == UIEvent::Type::MouseClick) {
            for (size_t i = 0; i < rects.size(); ++i) {
                if (rects[i].contains(static_cast<int>(ev.mouseX), static_cast<int>(ev.mouseY))) {
                    if (games[i].isAvailable && onSelectGame) {
                        SoundManager::play(Sfx::Click);
                        onSelectGame(games[i]);
                    }
                    break;
                }
            }
            return true;
        }
        return false;
    }

    // Hand cursor over a game card that can be opened.
    bool wantsHandCursor(int mx, int my, int winW, int /*winH*/) const {
        const auto& games = GameRegistry::instance().getAllGames();
        auto rects = computeCardRects(winW, static_cast<int>(games.size()));
        for (size_t i = 0; i < rects.size(); ++i) {
            if (rects[i].contains(mx, my)) return games[i].isAvailable;
        }
        return false;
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
            int row = i / cols;
            int col = i % cols;

            // Full rows keep the normal margin. A short last row is centred.
            int inRow = (std::min)(cols, count - row * cols);
            int rowX = margin;
            if (inRow < cols) {
                int rowW = inRow * cardW + (inRow - 1) * gap;
                rowX = (winW - rowW) / 2;
            }

            rects.push_back({
                rowX + col * (cardW + gap),
                startY + row * (cardH + gap),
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

    bool handleEvent(const UIEvent& ev, int winW, int winH) {
        if (!game_) return false;
        Rect m = getModalRect(winW, winH);
        Rect p1Name   { m.x + 30,  m.y + 118, 220, 38 };
        Rect p1Type   { m.x + 266, m.y + 118, 174, 38 };
        Rect p2Name   { m.x + 30,  m.y + 198, 220, 38 };
        Rect p2Type   { m.x + 266, m.y + 198, 174, 38 };
        Rect cancelBtn{ m.x + 30,  m.y + 298, 190, 44 };
        Rect startBtn { m.x + 250, m.y + 298, 190, 44 };

        if (ev.type == UIEvent::Type::MouseMove) {
            int mx = static_cast<int>(ev.mouseX), my = static_cast<int>(ev.mouseY);
            int newHover = 0;
            if (p1Type.contains(mx, my)) newHover = 1;
            else if (p2Type.contains(mx, my)) newHover = 2;
            else if (cancelBtn.contains(mx, my)) newHover = 3;
            else if (startBtn.contains(mx, my)) newHover = 4;
            bool changed = (newHover != hoveredBtn_);
            hoveredBtn_ = newHover;
            return changed;
        }

        if (ev.type == UIEvent::Type::MouseClick) {
            int mx = static_cast<int>(ev.mouseX), my = static_cast<int>(ev.mouseY);
            if (p1Name.contains(mx, my)) activeField_ = 0;
            else if (p2Name.contains(mx, my)) activeField_ = 1;
            else if (p1Type.contains(mx, my)) {
                SoundManager::play(Sfx::Click);
                p1_.typeIndex = (p1_.typeIndex + 1) % 3;
            }
            else if (p2Type.contains(mx, my)) {
                SoundManager::play(Sfx::Click);
                p2_.typeIndex = (p2_.typeIndex + 1) % 3;
            }
            else if (startBtn.contains(mx, my) && onStart) {
                SoundManager::play(Sfx::Click);
                p1_.name = Theme::toUtf8(p1NameW_);
                p2_.name = Theme::toUtf8(p2NameW_);
                onStart(*game_, p1_, p2_);
            } else if (cancelBtn.contains(mx, my) && onCancel) {
                SoundManager::play(Sfx::Click);
                onCancel();
            }
        } else if (ev.type == UIEvent::Type::KeyPress) {
            std::wstring& target = (activeField_ == 0) ? p1NameW_ : p2NameW_;
            if (ev.keyChar == L'\b') {
                if (!target.empty()) target.pop_back();
            } else if (ev.keyChar == L'\r' && onStart) {
                SoundManager::play(Sfx::Click);
                p1_.name = Theme::toUtf8(p1NameW_);
                p2_.name = Theme::toUtf8(p2NameW_);
                onStart(*game_, p1_, p2_);
            } else if (ev.keyChar == 27 && onCancel) {
                SoundManager::play(Sfx::Click);
                onCancel();
            } else if (ev.keyChar >= 32 && ev.keyChar != 127 && target.size() < 18) {
                target.push_back(ev.keyChar);
            }
        }
        return true;
    }

    // Hand cursor over the player-type buttons, Cancel and Start Game.
    bool wantsHandCursor(int mx, int my, int winW, int winH) const {
        if (!game_) return false;
        Rect m = getModalRect(winW, winH);
        Rect p1Type   { m.x + 266, m.y + 118, 174, 38 };
        Rect p2Type   { m.x + 266, m.y + 198, 174, 38 };
        Rect cancelBtn{ m.x + 30,  m.y + 298, 190, 44 };
        Rect startBtn { m.x + 250, m.y + 298, 190, 44 };
        return p1Type.contains(mx, my) || p2Type.contains(mx, my) ||
               cancelBtn.contains(mx, my) || startBtn.contains(mx, my);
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
                // checkAndRecordOutcome plays the win/draw sound when the round just ended.
                if (!checkAndRecordOutcome()) SoundManager::play(Sfx::Move);
                needRepaint = true;
            }
        }
        return needRepaint;
    }

    bool handleEvent(const UIEvent& ev, int winW, int winH) {
        if (!adapter_ || !renderer_) return false;

        if (ev.type == UIEvent::Type::MouseMove) return handleMouseMove(ev, winW, winH);

        bool ended = (adapter_->getOutcome() != GameOutcome::Ongoing);

        if (ev.type == UIEvent::Type::MouseClick) {
            int mx = static_cast<int>(ev.mouseX), my = static_cast<int>(ev.mouseY);
            if (backBtnRect().contains(mx, my) && onBackToHub) {
                SoundManager::play(Sfx::Click);
                onBackToHub();
                return true;
            }
            if (changePlayersRect(winW).contains(mx, my) && currentGame_ && onChangePlayers) {
                SoundManager::play(Sfx::Click);
                onChangePlayers(*currentGame_);
                return true;
            }
            if (restartRect(winW).contains(mx, my)) {
                SoundManager::play(Sfx::Click);
                restartRound();
                return true;
            }
            if (muteRect(winW).contains(mx, my)) {
                SoundManager::toggleMute();
                if (!SoundManager::isMuted()) SoundManager::play(Sfx::Click);
                return true;
            }
            if (ended && playAgainRect(bannerRect(winW, winH)).contains(mx, my)) {
                SoundManager::play(Sfx::Click);
                restartRound();
                return true;
            }
        }

        if (ended) return true;

        bool human = isHumanTurn();
        int curPlayerIdx = adapter_->getCurrentPlayerIndex();
        auto payloads = human ? adapter_->getAvailablePayloads() : std::vector<std::string>{};
        std::string feedback;
        BoardSnapshot before = adapter_->getBoardState();
        auto selBefore = renderer_->getSelectedCell();

        auto move = renderer_->handleInput(ev, getBoardBounds(winW, winH), before, payloads, human, curPlayerIdx, &feedback);

        bool rejected = false;
        if (!feedback.empty()) {
            showToast(feedback);
            rejected = true;
        }
        if (move.has_value()) {
            if (adapter_->submitMove(*move)) {
                toastMsg_.clear();
                updateLastMove(before, adapter_->getBoardState());
                // checkAndRecordOutcome plays the win/draw sound when the round just ended.
                if (!checkAndRecordOutcome()) SoundManager::play(Sfx::Move);
                return true;
            }
            showToast("Invalid move!");
            rejected = true;
        }

        if (rejected) {
            // A rejected move must not leave the last-move highlight on a stale cell.
            lastMove_.reset();
            SoundManager::play(Sfx::Reject);
        } else {
            auto selAfter = renderer_->getSelectedCell();
            if (selAfter.has_value() && selAfter != selBefore) SoundManager::play(Sfx::Select);
        }
        return true;
    }

    // Hand cursor over the top-bar buttons, the Play Again button and playable cells.
    bool wantsHandCursor(int mx, int my, int winW, int winH) const {
        if (!adapter_ || !renderer_) return false;

        if (backBtnRect().contains(mx, my) || changePlayersRect(winW).contains(mx, my) ||
            restartRect(winW).contains(mx, my) || muteRect(winW).contains(mx, my)) {
            return true;
        }

        if (adapter_->getOutcome() != GameOutcome::Ongoing) {
            return playAgainRect(bannerRect(winW, winH)).contains(mx, my);
        }
        if (!isHumanTurn()) return false;

        auto payloads = adapter_->getAvailablePayloads();
        return renderer_->wantsHandCursor(mx, my, getBoardBounds(winW, winH),
                                          adapter_->getBoardState(), payloads,
                                          true, adapter_->getCurrentPlayerIndex());
    }

    void render(RenderContext& ctx) {
        if (!adapter_ || !renderer_) return;

        // Top Bar: Hub | Title | Sound | Change Players | Restart
        ctx.drawRoundedRect({ 24, 18, 104, 38 }, 9.0f,
                            hoveredTopBtn_ == 1 ? Theme::SurfaceHover : Theme::Surface,
                            hoveredTopBtn_ == 1 ? Theme::Accent : Theme::Border, 1.3f);
        ctx.drawText(L"<- Hub", { 24, 18, 104, 38 }, Theme::TextPrimary, 14.5f, true);

        ctx.drawText(Theme::toWide(gameTitle_), { 138, 18, ctx.width() - 496, 38 }, Theme::TextPrimary, 23.0f, true);

        drawMuteButton(ctx, muteRect(ctx.width()), hoveredTopBtn_ == 4);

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

        // End-of-round Banner (with Play Again) OR Toast Notification
        if (!ongoing) {
            Rect banner = bannerRect(ctx.width(), ctx.height());
            Rect playAgain = playAgainRect(banner);
            Rect textArea{ banner.x + 16, banner.y, playAgain.x - 12 - (banner.x + 16), banner.height };

            ctx.drawShadow(banner, 14.0f, 4, 110);
            ctx.drawRoundedRectGradient(banner, 14.0f, Theme::Accent, Theme::AccentDark, Theme::TextPrimary, 2.0f);
            ctx.drawText(Theme::toWide(adapter_->getStatusMessage()), textArea, Theme::TextPrimary, 20.0f, true);

            ctx.drawRoundedRect(playAgain, 9.0f,
                                hoveredTopBtn_ == 5 ? Gdiplus::Color(255, 226, 232, 240) : Theme::TextPrimary,
                                Theme::AccentDark, 1.4f);
            ctx.drawText(L"Play Again", playAgain, Theme::AccentDark, 15.0f, true);
        } else if (!toastMsg_.empty() && (GetTickCount() - toastStartTime_) < 2000u) {
            Rect toast{ ctx.width() / 2 - 195, ctx.height() - 56, 390, 38 };
            ctx.drawShadow(toast, 10.0f, 3, 80);
            ctx.drawRoundedRect(toast, 10.0f, Theme::WarningBg, Theme::Warning, 1.4f);
            ctx.drawText(Theme::toWide(toastMsg_), toast, Theme::Warning, 14.5f, true);
        }
    }

private:
    // ---- Layout helpers (shared by drawing, clicking and the hand cursor) ----
    static Rect backBtnRect()                 { return { 24, 18, 104, 38 }; }
    static Rect changePlayersRect(int winW)   { return { winW - 294, 18, 150, 38 }; }
    static Rect restartRect(int winW)         { return { winW - 134, 18, 110, 38 }; }
    static Rect muteRect(int winW)            { return { winW - 346, 18, 44, 38 }; }
    static Rect bannerRect(int winW, int winH){ return { winW / 2 - 300, winH - 68, 600, 48 }; }
    static Rect playAgainRect(const Rect& banner) {
        return { banner.x + banner.width - 164, banner.y + 7, 150, 34 };
    }

    // Mouse move: update the hover state and report whether anything changed.
    bool handleMouseMove(const UIEvent& ev, int winW, int winH) {
        int mx = static_cast<int>(ev.mouseX), my = static_cast<int>(ev.mouseY);
        int prevTopHover = hoveredTopBtn_;
        long long prevBoardHover = renderer_->hoverKey();

        bool ended = (adapter_->getOutcome() != GameOutcome::Ongoing);

        hoveredTopBtn_ = 0;
        if (backBtnRect().contains(mx, my)) hoveredTopBtn_ = 1;
        else if (changePlayersRect(winW).contains(mx, my)) hoveredTopBtn_ = 2;
        else if (restartRect(winW).contains(mx, my)) hoveredTopBtn_ = 3;
        else if (muteRect(winW).contains(mx, my)) hoveredTopBtn_ = 4;
        else if (ended && playAgainRect(bannerRect(winW, winH)).contains(mx, my)) hoveredTopBtn_ = 5;

        if (!ended) {
            bool human = isHumanTurn();
            int curPlayerIdx = adapter_->getCurrentPlayerIndex();
            auto payloads = human ? adapter_->getAvailablePayloads() : std::vector<std::string>{};
            std::string feedback;
            BoardSnapshot state = adapter_->getBoardState();
            renderer_->handleInput(ev, getBoardBounds(winW, winH), state, payloads, human, curPlayerIdx, &feedback);
        }

        return hoveredTopBtn_ != prevTopHover || renderer_->hoverKey() != prevBoardHover;
    }

    // Restart and Play Again do exactly the same thing. The session scoreboard is kept.
    void restartRound() {
        adapter_->reset();
        renderer_->clearSelection();
        renderer_->clearWinningCells();
        roundRecorded_ = false;
        lastMove_.reset();
        toastMsg_.clear();
    }

    // Speaker icon: waves when sound is on, a red cross when it is muted.
    void drawMuteButton(RenderContext& ctx, const Rect& r, bool hovered) {
        ctx.drawRoundedRect(r, 9.0f,
                            hovered ? Theme::SurfaceHover : Theme::Surface,
                            hovered ? Theme::Accent : Theme::Border, 1.3f);

        bool muted = SoundManager::isMuted();
        float cx = static_cast<float>(r.x + 15);
        float cy = static_cast<float>(r.y + r.height / 2);
        Gdiplus::Color ink = muted ? Theme::TextSecondary : Theme::TextPrimary;

        Gdiplus::PointF speaker[6] = {
            Gdiplus::PointF(cx - 8.0f, cy - 4.0f),
            Gdiplus::PointF(cx - 3.0f, cy - 4.0f),
            Gdiplus::PointF(cx + 3.0f, cy - 9.0f),
            Gdiplus::PointF(cx + 3.0f, cy + 9.0f),
            Gdiplus::PointF(cx - 3.0f, cy + 4.0f),
            Gdiplus::PointF(cx - 8.0f, cy + 4.0f)
        };
        ctx.drawPolygon(speaker, 6, ink, Gdiplus::Color(0, 0, 0, 0), 0.0f);

        if (muted) {
            ctx.drawLine(cx + 8.0f,  cy - 5.0f, cx + 16.0f, cy + 5.0f, Theme::Player2, 2.2f);
            ctx.drawLine(cx + 16.0f, cy - 5.0f, cx + 8.0f,  cy + 5.0f, Theme::Player2, 2.2f);
        } else {
            ctx.drawArc(cx + 3.0f, cy, 7.0f,  -45.0f, 90.0f, ink, 1.8f);
            ctx.drawArc(cx + 3.0f, cy, 12.0f, -45.0f, 90.0f, ink, 1.8f);
        }
    }

    void showToast(const std::string& msg) {
        toastMsg_ = msg;
        toastStartTime_ = GetTickCount();
    }

    // Records the result in the scoreboard the first time a round ends.
    // Returns true when the round has just ended (and plays the win/draw sound).
    bool checkAndRecordOutcome() {
        auto out = adapter_->getOutcome();
        if (out != GameOutcome::Ongoing && !roundRecorded_) {
            roundRecorded_ = true;
            if (out == GameOutcome::Player1Win) ++p1Wins_;
            else if (out == GameOutcome::Player2Win) ++p2Wins_;
            else if (out == GameOutcome::Draw) ++draws_;
            if (renderer_) renderer_->clearSelection();

            showWinningLine(out);
            SoundManager::play(out == GameOutcome::Draw ? Sfx::Draw : Sfx::Win);
            return true;
        }
        return false;
    }

    // Shades the cells that formed the win, in the winner's colour. Games with no
    // single winning line (SUS, Misere, Memory) simply show nothing.
    void showWinningLine(GameOutcome out) {
        if (!renderer_ || !currentGame_) return;
        if (out != GameOutcome::Player1Win && out != GameOutcome::Player2Win) return;

        int winner = (out == GameOutcome::Player1Win) ? 0 : 1;
        auto cells = WinLine::find(currentGame_->id, adapter_->getBoardState(), winner);
        if (!cells.empty()) {
            renderer_->setWinningCells(cells, winner == 0 ? Theme::Player1 : Theme::Player2);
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
    int hoveredTopBtn_ = 0;   // 1 Hub, 2 Change Players, 3 Restart, 4 Sound, 5 Play Again
};
