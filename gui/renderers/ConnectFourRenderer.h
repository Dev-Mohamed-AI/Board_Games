#pragma once
#include "IBoardRenderer.h"
#include "../Theme.h"
#include <algorithm>

class ConnectFourRenderer : public IBoardRenderer {
public:
    void render(RenderContext& ctx, const Rect& bounds, const BoardSnapshot& state,
                const std::vector<LegalMoveHint>&, const std::vector<std::string>&, bool isHumanTurn) override {
        if (state.rows == 0 || state.cols == 0) return;

        int cellSize = std::min(bounds.width / state.cols, bounds.height / state.rows);
        int boardW = cellSize * state.cols;
        int boardH = cellSize * state.rows;
        int startX = bounds.x + (bounds.width - boardW) / 2;
        int startY = bounds.y + (bounds.height - boardH) / 2;

        ctx.drawRoundedRect({startX - 8, startY - 8, boardW + 16, boardH + 16}, 16, RGB(23, 37, 84), Theme::Accent, 2);

        if (isHumanTurn && hoverCol_ >= 0 && hoverCol_ < state.cols) {
            ctx.drawRoundedRect({startX + hoverCol_ * cellSize, startY, cellSize, boardH}, 8, RGB(30, 58, 138), Theme::Accent, 1);
        }

        int radius = (cellSize / 2) - 6;
        for (int r = 0; r < state.rows; ++r) {
            for (int c = 0; c < state.cols; ++c) {
                int cx = startX + c * cellSize + cellSize / 2;
                int cy = startY + r * cellSize + cellSize / 2;
                COLORREF fill = Theme::Background;
                if (state.cells[r][c].state == CellState::Occupied) {
                    fill = (state.cells[r][c].ownerIndex == 0) ? Theme::Player1 : Theme::Player2;
                }
                ctx.drawCircle(cx, cy, radius, fill, Theme::Border, 1);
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
        bool inCols = (ev.mouseX >= startX && col >= 0 && col < state.cols &&
                       ev.mouseY >= startY && ev.mouseY <= startY + cellSize * state.rows);

        if (ev.type == UIEvent::Type::MouseMove) {
            hoverCol_ = inCols ? col : -1;
            return std::nullopt;
        }
        if (ev.type == UIEvent::Type::MouseClick && inCols) {
            MoveInput m;
            m.targetRow = 0; // connect_four_Board uses column only
            m.targetCol = col;
            return m;
        }
        return std::nullopt;
    }

    void clearSelection() override { hoverCol_ = -1; }

private:
    int hoverCol_ = -1;
};
