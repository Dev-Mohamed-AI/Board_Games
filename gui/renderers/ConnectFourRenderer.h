#pragma once
#include "IBoardRenderer.h"
#include "../Theme.h"
#include <algorithm>

class ConnectFourRenderer : public IBoardRenderer {
public:
    void render(RenderContext& ctx, const Rect& bounds, const BoardSnapshot& state,
                const std::vector<LegalMoveHint>&, const std::vector<std::string>&,
                bool isHumanTurn, int currentPlayerIndex,
                std::optional<std::pair<int, int>> lastMove) override {
        if (state.rows <= 0 || state.cols <= 0) return;

        int previewBand = 34;
        int availH = bounds.height - previewBand;
        if (availH <= 0) return;

        int cellSize = (std::min)(bounds.width / state.cols, availH / state.rows);
        if (cellSize <= 0) return;

        int boardW = cellSize * state.cols;
        int boardH = cellSize * state.rows;
        int startX = bounds.x + (bounds.width - boardW) / 2;
        int startY = bounds.y + previewBand + (availH - boardH) / 2;

        // Floating preview disc above hovered column
        if (isHumanTurn && hoverCol_ >= 0 && hoverCol_ < state.cols &&
            state.cells[0][hoverCol_].state == CellState::Empty) {
            float px = static_cast<float>(startX + hoverCol_ * cellSize + cellSize / 2);
            float py = static_cast<float>(startY - 20);
            float pr = (std::max)(8.0f, static_cast<float>(cellSize) * 0.28f);
            Gdiplus::Color pCol = (currentPlayerIndex == 0) ? Theme::Player1 : Theme::Player2;
            ctx.drawDisc(px, py, pr, Theme::withAlpha(pCol, 215), Theme::TextPrimary, 1.5f);
        }

        // Board Frame
        Rect frame{ startX - 10, startY - 10, boardW + 20, boardH + 20 };
        ctx.drawShadow(frame, 18.0f, 6, 100);
        ctx.drawRoundedRectGradient(frame, 18.0f,
                                    Gdiplus::Color(255, 30, 48, 108),
                                    Gdiplus::Color(255, 19, 31, 74),
                                    Theme::Accent, 2.0f);

        // Hovered column highlight
        if (isHumanTurn && hoverCol_ >= 0 && hoverCol_ < state.cols) {
            Rect colRect{ startX + hoverCol_ * cellSize + 2, startY, cellSize - 4, boardH };
            ctx.drawRoundedRect(colRect, 10.0f,
                                Gdiplus::Color(70, 99, 102, 241),
                                Theme::withAlpha(Theme::Accent, 180), 1.2f);
        }

        float radius = (std::max)(5.0f, static_cast<float>(cellSize) * 0.40f);
        for (int r = 0; r < state.rows; ++r) {
            for (int c = 0; c < state.cols; ++c) {
                float cx = static_cast<float>(startX + c * cellSize + cellSize / 2);
                float cy = static_cast<float>(startY + r * cellSize + cellSize / 2);
                bool isLast = lastMove.has_value() && lastMove->first == r && lastMove->second == c;

                if (state.cells[r][c].state == CellState::Occupied) {
                    Gdiplus::Color fill = (state.cells[r][c].ownerIndex == 0) ? Theme::Player1 : Theme::Player2;
                    ctx.drawDisc(cx, cy, radius, fill,
                                 isLast ? Theme::Warning : Theme::withAlpha(Theme::Background, 140),
                                 isLast ? 3.0f : 1.5f);

                    // Winning line: a ring in the winner's colour around each disc of the four.
                    if (isWinCell(r, c)) {
                        float ring = radius + (std::min)(5.0f, static_cast<float>(cellSize) * 0.08f);
                        ctx.drawCircle(cx, cy, ring, Gdiplus::Color(0, 0, 0, 0), winColor(), 3.5f);
                    }
                } else {
                    ctx.drawCircle(cx, cy, radius, Theme::BackgroundDeep, Gdiplus::Color(255, 45, 65, 118), 1.5f);
                }
            }
        }
    }

    std::optional<MoveInput> handleInput(const UIEvent& ev, const Rect& bounds, const BoardSnapshot& state,
                                         const std::vector<std::string>&, bool isHumanTurn,
                                         int /*currentPlayerIndex*/, std::string* feedbackOut) override {
        if (!isHumanTurn || state.rows <= 0 || state.cols <= 0) return std::nullopt;

        int previewBand = 34;
        int availH = bounds.height - previewBand;
        if (availH <= 0) return std::nullopt;

        int cellSize = (std::min)(bounds.width / state.cols, availH / state.rows);
        if (cellSize <= 0) return std::nullopt;

        int boardW = cellSize * state.cols;
        int boardH = cellSize * state.rows;
        int startX = bounds.x + (bounds.width - boardW) / 2;
        int startY = bounds.y + previewBand + (availH - boardH) / 2;

        int col = (static_cast<int>(ev.mouseX) - startX) / cellSize;
        bool inCols = (ev.mouseX >= startX && col >= 0 && col < state.cols &&
                       ev.mouseY >= startY - previewBand && ev.mouseY <= startY + boardH);

        if (ev.type == UIEvent::Type::MouseMove) {
            hoverCol_ = inCols ? col : -1;
            return std::nullopt;
        }
        if (ev.type == UIEvent::Type::MouseClick && inCols) {
            if (state.cells[0][col].state != CellState::Empty) {
                if (feedbackOut) *feedbackOut = "Column is full!";
                return std::nullopt;
            }
            MoveInput m;
            m.targetRow = 0;
            m.targetCol = col;
            return m;
        }
        return std::nullopt;
    }

    long long hoverKey() const override { return static_cast<long long>(hoverCol_ + 1); }

    // Hand cursor over a column that still has room.
    bool wantsHandCursor(int mx, int my, const Rect& bounds, const BoardSnapshot& state,
                         const std::vector<std::string>&, bool isHumanTurn,
                         int /*currentPlayerIndex*/) const override {
        if (!isHumanTurn || state.rows <= 0 || state.cols <= 0) return false;

        int previewBand = 34;
        int availH = bounds.height - previewBand;
        if (availH <= 0) return false;

        int cellSize = (std::min)(bounds.width / state.cols, availH / state.rows);
        if (cellSize <= 0) return false;

        int boardW = cellSize * state.cols;
        int boardH = cellSize * state.rows;
        int startX = bounds.x + (bounds.width - boardW) / 2;
        int startY = bounds.y + previewBand + (availH - boardH) / 2;

        if (mx < startX) return false;
        int col = (mx - startX) / cellSize;
        bool inCols = (col >= 0 && col < state.cols &&
                       my >= startY - previewBand && my <= startY + boardH);
        return inCols && state.cells[0][col].state == CellState::Empty;
    }

    void clearSelection() override { hoverCol_ = -1; }

private:
    int hoverCol_ = -1;
};
