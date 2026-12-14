#pragma once
#include "IBoardRenderer.h"
#include "../Theme.h"
#include <algorithm>

class GridBoardRenderer : public IBoardRenderer {
public:
    GridBoardRenderer() { symbolFont_ = Theme::createFont(38, FW_BOLD); }
    ~GridBoardRenderer() override { if (symbolFont_) DeleteObject(symbolFont_); }

    void render(RenderContext& ctx, const Rect& bounds, const BoardSnapshot& state,
                const std::vector<LegalMoveHint>&, const std::vector<std::string>&, bool isHumanTurn) override {
        if (state.rows == 0 || state.cols == 0) return;

        int cellSize = std::min(bounds.width / state.cols, bounds.height / state.rows);
        int startX = bounds.x + (bounds.width - cellSize * state.cols) / 2;
        int startY = bounds.y + (bounds.height - cellSize * state.rows) / 2;
        int gap = (cellSize > 60) ? 8 : 4;

        for (int r = 0; r < state.rows; ++r) {
            for (int c = 0; c < state.cols; ++c) {
                const CellView& cell = state.cells[r][c];
                if (cell.state == CellState::Unplayable) continue;

                Rect cr{ startX + c * cellSize + gap / 2, startY + r * cellSize + gap / 2, cellSize - gap, cellSize - gap };
                bool hovered = isHumanTurn && (r == hoverRow_ && c == hoverCol_ && cell.state == CellState::Empty);

                COLORREF bg = Theme::Surface;
                COLORREF border = Theme::Border;
                if (cell.state == CellState::Blocked) {
                    bg = Theme::BlockedCell;
                    border = RGB(51, 65, 85);
                } else if (hovered) {
                    bg = Theme::SurfaceHover;
                    border = Theme::Accent;
                }

                ctx.drawRoundedRect(cr, 10, bg, border, hovered ? 2 : 1);

                if (cell.state == CellState::Occupied && !cell.displayText.empty()) {
                    COLORREF col = (cell.ownerIndex == 0) ? Theme::Player1 : Theme::Player2;
                    ctx.drawText(Theme::toWide(cell.displayText), cr, col, symbolFont_);
                } else if (cell.state == CellState::Hidden) {
                    ctx.drawText(L"?", cr, Theme::Accent, symbolFont_);
                } else if (cell.state == CellState::Blocked) {
                    ctx.drawText(L"#", cr, Theme::TextSecondary, symbolFont_);
                }
            }
        }
    }

    std::optional<MoveInput> handleInput(const UIEvent& ev, const Rect& bounds, const BoardSnapshot& state,
                                         const std::vector<std::string>&, bool isHumanTurn) override {
        if (!isHumanTurn || state.rows == 0 || state.cols == 0) return std::nullopt;

        int cellSize = std::min(bounds.width / state.cols, bounds.height / state.rows);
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
            MoveInput m;
            m.targetRow = row;
            m.targetCol = col;
            return m;
        }
        return std::nullopt;
    }

    void clearSelection() override { hoverRow_ = hoverCol_ = -1; }

private:
    HFONT symbolFont_ = nullptr;
    int hoverRow_ = -1, hoverCol_ = -1;
};
