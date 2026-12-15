#pragma once
#include "IBoardRenderer.h"
#include "../Theme.h"
#include <algorithm>

class GridBoardRenderer : public IBoardRenderer {
public:
    void render(RenderContext& ctx, const Rect& bounds, const BoardSnapshot& state,
                const std::vector<LegalMoveHint>&, const std::vector<std::string>&,
                bool isHumanTurn, int /*currentPlayerIndex*/,
                std::optional<std::pair<int, int>> lastMove) override {
        if (state.rows <= 0 || state.cols <= 0) return;

        int cellSize = (std::min)(bounds.width / state.cols, bounds.height / state.rows);
        if (cellSize <= 0) return;

        int startX = bounds.x + (bounds.width - cellSize * state.cols) / 2;
        int startY = bounds.y + (bounds.height - cellSize * state.rows) / 2;
        int gap = (cellSize > 60) ? 8 : 5;
        float radius = (cellSize > 60) ? 12.0f : 8.0f;
        float symSize = (std::max)(18.0f, static_cast<float>(cellSize) * 0.48f);

        for (int r = 0; r < state.rows; ++r) {
            for (int c = 0; c < state.cols; ++c) {
                const CellView& cell = state.cells[r][c];
                if (cell.state == CellState::Unplayable) continue;

                Rect cr{
                    startX + c * cellSize + gap / 2,
                    startY + r * cellSize + gap / 2,
                    cellSize - gap,
                    cellSize - gap
                };
                bool hovered = isHumanTurn && (r == hoverRow_ && c == hoverCol_ && cell.state == CellState::Empty);
                bool isLast  = lastMove.has_value() && lastMove->first == r && lastMove->second == c;

                if (cell.state == CellState::Blocked) {
                    ctx.drawRoundedRect(cr, radius, Theme::BlockedCell, Gdiplus::Color(255, 51, 65, 85), 1.5f);
                    ctx.drawText(L"#", cr, Theme::TextSecondary, symSize * 0.85f, true);
                    continue;
                }

                Gdiplus::Color border = Theme::Border;
                float borderW = 1.2f;
                if (hovered) {
                    border = Theme::Accent;
                    borderW = 2.2f;
                } else if (isLast) {
                    border = Theme::Warning;
                    borderW = 2.4f;
                }

                ctx.drawShadow(cr, radius, 3, 60);
                if (hovered) {
                    ctx.drawRoundedRectGradient(cr, radius, Theme::SurfaceHover, Theme::Surface, border, borderW);
                } else {
                    ctx.drawRoundedRectGradient(cr, radius, Theme::SurfaceTop, Theme::Surface, border, borderW);
                }

                // Winning line: tint + outline in the winner's colour.
                if (isWinCell(r, c)) {
                    ctx.drawRoundedRect(cr, radius, Theme::withAlpha(winColor(), 60), winColor(), 3.4f);
                }

                if (cell.state == CellState::Occupied && !cell.displayText.empty()) {
                    Gdiplus::Color col = (cell.ownerIndex == 0) ? Theme::Player1 : Theme::Player2;
                    ctx.drawText(Theme::toWide(cell.displayText), cr, col, symSize, true);
                } else if (cell.state == CellState::Hidden) {
                    ctx.drawText(L"?", cr, Theme::Accent, symSize, true);
                }
            }
        }
    }

    std::optional<MoveInput> handleInput(const UIEvent& ev, const Rect& bounds, const BoardSnapshot& state,
                                         const std::vector<std::string>&, bool isHumanTurn,
                                         int /*currentPlayerIndex*/, std::string* feedbackOut) override {
        if (!isHumanTurn || state.rows <= 0 || state.cols <= 0) return std::nullopt;

        int cellSize = (std::min)(bounds.width / state.cols, bounds.height / state.rows);
        if (cellSize <= 0) return std::nullopt;

        int startX = bounds.x + (bounds.width - cellSize * state.cols) / 2;
        int startY = bounds.y + (bounds.height - cellSize * state.rows) / 2;

        int col = (static_cast<int>(ev.mouseX) - startX) / cellSize;
        int row = (static_cast<int>(ev.mouseY) - startY) / cellSize;
        bool inGrid = (ev.mouseX >= startX && ev.mouseY >= startY &&
                       row >= 0 && row < state.rows && col >= 0 && col < state.cols &&
                       state.cells[row][col].state != CellState::Unplayable);

        if (ev.type == UIEvent::Type::MouseMove) {
            hoverRow_ = inGrid ? row : -1;
            hoverCol_ = inGrid ? col : -1;
            return std::nullopt;
        }
        if (ev.type == UIEvent::Type::MouseClick && inGrid) {
            if (state.cells[row][col].state != CellState::Empty) {
                if (feedbackOut) *feedbackOut = "Cell is already occupied!";
                return std::nullopt;
            }
            MoveInput m;
            m.targetRow = row;
            m.targetCol = col;
            return m;
        }
        return std::nullopt;
    }

    long long hoverKey() const override {
        return static_cast<long long>(hoverRow_ + 1) * 1000 + (hoverCol_ + 1);
    }

    // Hand cursor over empty playable cells only.
    bool wantsHandCursor(int mx, int my, const Rect& bounds, const BoardSnapshot& state,
                         const std::vector<std::string>&, bool isHumanTurn,
                         int /*currentPlayerIndex*/) const override {
        if (!isHumanTurn || state.rows <= 0 || state.cols <= 0) return false;

        int cellSize = (std::min)(bounds.width / state.cols, bounds.height / state.rows);
        if (cellSize <= 0) return false;

        int startX = bounds.x + (bounds.width - cellSize * state.cols) / 2;
        int startY = bounds.y + (bounds.height - cellSize * state.rows) / 2;
        if (mx < startX || my < startY) return false;

        int col = (mx - startX) / cellSize;
        int row = (my - startY) / cellSize;
        if (row >= state.rows || col >= state.cols) return false;
        return state.cells[row][col].state == CellState::Empty;
    }

    void clearSelection() override { hoverRow_ = hoverCol_ = -1; }

private:
    int hoverRow_ = -1;
    int hoverCol_ = -1;
};
