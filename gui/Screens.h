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
    GameHubScreen() {
        titleFont_     = Theme::createFont(30, FW_BOLD);
        cardTitleFont_ = Theme::createFont(19, FW_SEMIBOLD);
        badgeFont_     = Theme::createFont(14, FW_NORMAL);
    }
    ~GameHubScreen() {
        DeleteObject(titleFont_);
        DeleteObject(cardTitleFont_);
        DeleteObject(badgeFont_);
    }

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
        ctx.drawText(L"FCAI Board Games Platform", {0, 20, ctx.width(), 48}, Theme::TextPrimary, titleFont_);

        const auto& games = GameRegistry::instance().getAllGames();
        auto rects = computeCardRects(ctx.width(), static_cast<int>(games.size()));

        for (size_t i = 0; i < games.size(); ++i) {
            const auto& g = games[i];
            const Rect& r = rects[i];
            bool hovered = (static_cast<int>(i) == hoveredIndex_) && g.isAvailable;

            COLORREF bg = hovered ? Theme::SurfaceHover : Theme::Surface;
            COLORREF border = hovered ? Theme::Accent : Theme::Border;
            ctx.drawRoundedRect(r, 12, bg, border, hovered ? 2 : 1);

            ctx.drawText(Theme::toWide(g.title), {r.x + 12, r.y + 18, r.width - 24, 30}, Theme::TextPrimary, cardTitleFont_);
            std::string sub = g.badge + "  |  " + g.category;
            ctx.drawText(Theme::toWide(sub), {r.x + 12, r.y + 56, r.width - 24, 24}, Theme::Player1, badgeFont_);
        }
    }

private:
    std::vector<Rect> computeCardRects(int winW, int count) const {
        std::vector<Rect> rects;
        int cols = 4, margin = 24, gap = 16;
        int cardW = (winW - margin * 2 - gap * (cols - 1)) / cols;
        int cardH = 104, startY = 90;
        for (int i = 0; i < count; ++i) {
            rects.push_back({ margin + (i % cols) * (cardW + gap), startY + (i / cols) * (cardH + gap), cardW, cardH });
        }
        return rects;
    }

    HFONT titleFont_, cardTitleFont_, badgeFont_;
    int hoveredIndex_ = -1;
};

class PlayerSetupModal {
public:
    PlayerSetupModal() {
        titleFont_ = Theme::createFont(25, FW_BOLD);
        labelFont_ = Theme::createFont(18, FW_SEMIBOLD);
        smallFont_ = Theme::createFont(15, FW_NORMAL);
    }
    ~PlayerSetupModal() {
        DeleteObject(titleFont_);
        DeleteObject(labelFont_);
        DeleteObject(smallFont_);
    }

    std::function<void(const GameDescriptor&, const PlayerSetupConfig&, const PlayerSetupConfig&)> onStart;
    std::function<void()> onCancel;

    void open(const GameDescriptor& game) {
        game_ = &game;
        p1NameW_ = L"Player 1";
        p2NameW_ = L"Player 2";
        p1_ = {"Player 1", 0};
        p2_ = {"Player 2", 0};
        activeField_ = 0;
    }

    void handleEvent(const UIEvent& ev, int winW, int winH) {
        if (!game_) return;
        Rect m = getModalRect(winW, winH);
        Rect p1Name{ m.x + 30, m.y + 115, 220, 38 };
        Rect p1Type{ m.x + 270, m.y + 115, 170, 38 };
        Rect p2Name{ m.x + 30, m.y + 195, 220, 38 };
        Rect p2Type{ m.x + 270, m.y + 195, 170, 38 };
        Rect cancelBtn{ m.x + 30, m.y + 295, 190, 44 };
        Rect startBtn { m.x + 250, m.y + 295, 190, 44 };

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
            }
            else if (cancelBtn.contains(mx, my) && onCancel) onCancel();
        } else if (ev.type == UIEvent::Type::KeyPress) {
            std::wstring& target = (activeField_ == 0) ? p1NameW_ : p2NameW_;
            if (ev.keyChar == L'\b') {
                if (!target.empty()) target.pop_back();
            } else if (ev.keyChar >= 32 && ev.keyChar != 127 && target.size() < 18) {
                target.push_back(ev.keyChar);
            }
        }
    }

    void render(RenderContext& ctx) {
        if (!game_) return;
        Rect m = getModalRect(ctx.width(), ctx.height());
        ctx.drawRoundedRect(m, 16, Theme::Surface, Theme::Accent, 2);

        ctx.drawText(Theme::toWide("Setup: " + game_->title), {m.x + 20, m.y + 18, m.width - 40, 34}, Theme::TextPrimary, titleFont_);
        ctx.drawText(Theme::toWide(game_->shortRules), {m.x + 20, m.y + 56, m.width - 40, 30}, Theme::TextSecondary, smallFont_);

        auto typeLabel = [](int idx) -> std::wstring {
            if (idx == 1) return L"Type: Random AI";
            if (idx == 2) return L"Smart AI -> Random";
            return L"Type: Human";
        };

        ctx.drawText(L"Player 1", {m.x + 30, m.y + 88, 120, 24}, Theme::Player1, labelFont_, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        ctx.drawRoundedRect({m.x + 30, m.y + 115, 220, 38}, 8, Theme::Background, activeField_ == 0 ? Theme::Player1 : Theme::Border, 2);
        ctx.drawText(p1NameW_, {m.x + 40, m.y + 115, 200, 38}, Theme::TextPrimary, smallFont_, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        ctx.drawRoundedRect({m.x + 270, m.y + 115, 170, 38}, 8, Theme::SurfaceHover, Theme::Border, 1);
        ctx.drawText(typeLabel(p1_.typeIndex), {m.x + 270, m.y + 115, 170, 38}, Theme::TextPrimary, smallFont_);

        ctx.drawText(L"Player 2", {m.x + 30, m.y + 168, 120, 24}, Theme::Player2, labelFont_, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        ctx.drawRoundedRect({m.x + 30, m.y + 195, 220, 38}, 8, Theme::Background, activeField_ == 1 ? Theme::Player2 : Theme::Border, 2);
        ctx.drawText(p2NameW_, {m.x + 40, m.y + 195, 200, 38}, Theme::TextPrimary, smallFont_, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        ctx.drawRoundedRect({m.x + 270, m.y + 195, 170, 38}, 8, Theme::SurfaceHover, Theme::Border, 1);
        ctx.drawText(typeLabel(p2_.typeIndex), {m.x + 270, m.y + 195, 170, 38}, Theme::TextPrimary, smallFont_);

        if (p1_.typeIndex == 2 || p2_.typeIndex == 2) {
            ctx.drawText(L"Note: Smart AI is not available in this game; Random AI will be used.",
                         {m.x + 20, m.y + 248, m.width - 40, 26}, Theme::Warning, smallFont_);
        }

        ctx.drawRoundedRect({m.x + 30, m.y + 295, 190, 44}, 10, Theme::SurfaceHover, Theme::Border, 1);
        ctx.drawText(L"Cancel", {m.x + 30, m.y + 295, 190, 44}, Theme::TextPrimary, labelFont_);

        ctx.drawRoundedRect({m.x + 250, m.y + 295, 190, 44}, 10, Theme::Accent, Theme::Accent, 1);
        ctx.drawText(L"Start Game", {m.x + 250, m.y + 295, 190, 44}, Theme::TextPrimary, labelFont_);
    }

private:
    Rect getModalRect(int winW, int winH) const { return { (winW - 470) / 2, (winH - 365) / 2, 470, 365 }; }
    const GameDescriptor* game_ = nullptr;
    std::wstring p1NameW_, p2NameW_;
    PlayerSetupConfig p1_, p2_;
    int activeField_ = 0;
    HFONT titleFont_, labelFont_, smallFont_;
};

class GameArenaScreen {
public:
    GameArenaScreen() {
        titleFont_  = Theme::createFont(24, FW_BOLD);
        hudFont_    = Theme::createFont(18, FW_SEMIBOLD);
        btnFont_    = Theme::createFont(15, FW_SEMIBOLD);
        statusFont_ = Theme::createFont(22, FW_BOLD);
    }
    ~GameArenaScreen() {
        DeleteObject(titleFont_);
        DeleteObject(hudFont_);
        DeleteObject(btnFont_);
        DeleteObject(statusFont_);
    }

    std::function<void()> onBackToHub;
    std::function<void(const GameDescriptor&)> onChangePlayers;

    void start(const GameDescriptor& game, const PlayerSetupConfig& p1, const PlayerSetupConfig& p2) {
        currentGame_ = &game;
        gameTitle_ = game.title;
        adapter_ = game.createAdapter();
        renderer_ = game.createRenderer();
        adapter_->initialize(p1, p2);
    }

    bool tickAI() {
        if (!adapter_ || adapter_->getOutcome() != GameOutcome::Ongoing) return false;
        if (!isHumanTurn()) {
            bool moved = adapter_->stepAI();
            if (moved && adapter_->getOutcome() != GameOutcome::Ongoing && renderer_) {
                renderer_->clearSelection();
            }
            return moved;
        }
        return false;
    }

    void handleEvent(const UIEvent& ev, int winW, int winH) {
        if (!adapter_ || !renderer_) return;

        Rect backBtn{ 24, 18, 100, 38 };
        Rect changePlayersBtn{ winW - 294, 18, 150, 38 };
        Rect restartBtn{ winW - 134, 18, 110, 38 };

        if (ev.type == UIEvent::Type::MouseClick) {
            int mx = static_cast<int>(ev.mouseX), my = static_cast<int>(ev.mouseY);
            if (backBtn.contains(mx, my) && onBackToHub) { onBackToHub(); return; }
            if (changePlayersBtn.contains(mx, my) && currentGame_ && onChangePlayers) {
                onChangePlayers(*currentGame_);
                return;
            }
            if (restartBtn.contains(mx, my)) {
                adapter_->reset();
                renderer_->clearSelection();
                return;
            }
        }

        // Stop all board interactions once the round is over
        if (adapter_->getOutcome() != GameOutcome::Ongoing) return;

        bool human = isHumanTurn();
        auto payloads = human ? adapter_->getAvailablePayloads() : std::vector<std::string>{};
        auto move = renderer_->handleInput(ev, getBoardBounds(winW, winH), adapter_->getBoardState(), payloads, human);
        if (move.has_value()) {
            if (adapter_->submitMove(*move) && adapter_->getOutcome() != GameOutcome::Ongoing) {
                renderer_->clearSelection();
            }
        }
    }

    void render(RenderContext& ctx) {
        if (!adapter_ || !renderer_) return;

        // Top Bar: Hub | Title | Change Players | Restart
        ctx.drawRoundedRect({24, 18, 100, 38}, 8, Theme::Surface, Theme::Border, 1);
        ctx.drawText(L"<- Hub", {24, 18, 100, 38}, Theme::TextPrimary, btnFont_);

        ctx.drawText(Theme::toWide(gameTitle_), {134, 18, ctx.width() - 440, 38}, Theme::TextPrimary, titleFont_);

        ctx.drawRoundedRect({ctx.width() - 294, 18, 150, 38}, 8, Theme::SurfaceHover, Theme::Accent, 1);
        ctx.drawText(L"Change Players", {ctx.width() - 294, 18, 150, 38}, Theme::TextPrimary, btnFont_);

        ctx.drawRoundedRect({ctx.width() - 134, 18, 110, 38}, 8, Theme::Surface, Theme::Border, 1);
        ctx.drawText(L"Restart", {ctx.width() - 134, 18, 110, 38}, Theme::TextPrimary, btnFont_);

        // Players HUD
        auto players = adapter_->getPlayersInfo();
        bool ongoing = (adapter_->getOutcome() == GameOutcome::Ongoing);
        if (players.size() == 2) {
            Rect p1Card{ 24, 72, 240, 60 };
            Rect p2Card{ ctx.width() - 264, 72, 240, 60 };

            ctx.drawRoundedRect(p1Card, 10, Theme::Surface, (ongoing && players[0].isCurrentTurn) ? Theme::Player1 : Theme::Border, (ongoing && players[0].isCurrentTurn) ? 2 : 1);
            ctx.drawText(Theme::toWide(players[0].name + " (" + players[0].symbol + ")"), p1Card, Theme::Player1, hudFont_);

            ctx.drawRoundedRect(p2Card, 10, Theme::Surface, (ongoing && players[1].isCurrentTurn) ? Theme::Player2 : Theme::Border, (ongoing && players[1].isCurrentTurn) ? 2 : 1);
            ctx.drawText(Theme::toWide(players[1].name + " (" + players[1].symbol + ")"), p2Card, Theme::Player2, hudFont_);
        }

        // Board
        bool human = ongoing && isHumanTurn();
        auto hints = human ? adapter_->getLegalMoves(renderer_->getSelectedCell()) : std::vector<LegalMoveHint>{};
        auto payloads = human ? adapter_->getAvailablePayloads() : std::vector<std::string>{};

        renderer_->render(ctx, getBoardBounds(ctx.width(), ctx.height()), adapter_->getBoardState(), hints, payloads, human);

        // End-of-round Banner
        if (!ongoing) {
            Rect banner{ ctx.width() / 2 - 220, ctx.height() - 68, 440, 48 };
            ctx.drawRoundedRect(banner, 12, Theme::Accent, Theme::TextPrimary, 2);
            ctx.drawText(Theme::toWide(adapter_->getStatusMessage()), banner, Theme::TextPrimary, statusFont_);
        }
    }

private:
    bool isHumanTurn() const {
        if (!adapter_) return false;
        auto players = adapter_->getPlayersInfo();
        int idx = adapter_->getCurrentPlayerIndex();
        return idx >= 0 && idx < static_cast<int>(players.size()) && !players[idx].isAI;
    }

    Rect getBoardBounds(int winW, int winH) const {
        return { 40, 150, winW - 80, winH - 225 };
    }

    const GameDescriptor* currentGame_ = nullptr;
    std::string gameTitle_;
    std::unique_ptr<IGameAdapter> adapter_;
    std::unique_ptr<IBoardRenderer> renderer_;
    HFONT titleFont_, hudFont_, btnFont_, statusFont_;
};
