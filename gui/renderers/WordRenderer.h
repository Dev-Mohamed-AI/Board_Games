#pragma once
#include "IBoardRenderer.h"
#include "../Theme.h"
#include <algorithm>
#include <cctype>

class WordRenderer : public IBoardRenderer {
public:
    WordRenderer() {
        symbolFont_ = Theme::createFont(44, FW_BOLD);
        hintFont_   = Theme::createFont(16, FW_NORMAL);
    }
    ~WordRenderer() override { DeleteObject(symbolFont_); DeleteObject(hintFont_); }

    void render(RenderContext& ctx, const Rect& bounds, const BoardSnapshot& state,
                const std::vector<LegalMoveHint>&, const std::vector<std::string>&, bool isHumanTurn) override {
        if (state.rows == 0 || state.cols == 0) return;

        int gridH = bounds.height - 36;
        int cellSize = std::min(bounds.width / state.cols, gridH / state.rows);
        int startX = bounds.x + (bounds.width - cellSize * state.cols) / 2;
        int startY = bounds.y + (gridH - cellSize * state.rows) / 2;

        for (int r = 0; r < state.rows; ++r) {
            for (int c = 0; c < state.cols; ++c) {
                Rect cr{ startX + c * cellSize + 4, startY + r * cellSize + 4, cellSize - 8, cellSize - 8 };
                bool selected = isHumanTurn && (r == selRow_ && c == selCol_);
                ctx.drawRoundedRect(cr, 10, Theme::Surface, selected ? Theme::LegalMove : Theme::Border, selected ? 3 : 1);
                if (state.cells[r][c].state == CellState::Occupied) {
                    ctx.drawText(Theme::toWide(state.cells[r][c].displayText), cr, Theme::TextPrimary, symbolFont_);
                }
            }
        }
        if (isHumanTurn) {
            ctx.drawText(L"Click a cell, then type a letter (A-Z)",
                         {bounds.x, bounds.y + bounds.height - 30, bounds.width, 28},
                         Theme::TextSecondary, hintFont_);
        }
    }

    std::optional<MoveInput> handleInput(const UIEvent& ev, const Rect& bounds, const BoardSnapshot& state,
                                         const std::vector<std::string>&, bool isHumanTurn) override {
        if (!isHumanTurn || state.rows == 0 || state.cols == 0) return std::nullopt;

        int gridH = bounds.height - 36;
        int cellSize = std::min(bounds.width / state.cols, gridH / state.rows);
        int startX = bounds.x + (bounds.width - cellSize * state.cols) / 2;
        int startY = bounds.y + (gridH - cellSize * state.rows) / 2;

        if (ev.type == UIEvent::Type::MouseClick) {
            int col = (static_cast<int>(ev.mouseX) - startX) / cellSize;
            int row = (static_cast<int>(ev.mouseY) - startY) / cellSize;
            if (ev.mouseX >= startX && ev.mouseY >= startY && row >= 0 && row < state.rows && col >= 0 && col < state.cols) {
                selRow_ = row; selCol_ = col;
            }
        } else if (ev.type == UIEvent::Type::KeyPress && selRow_ >= 0 && ((ev.keyChar >= L'A' && ev.keyChar <= L'Z') || (ev.keyChar >= L'a' && ev.keyChar <= L'z'))) {
            MoveInput m;
            m.targetRow = selRow_;
            m.targetCol = selCol_;
            char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(ev.keyChar)));
            m.payload = std::string(1, upper);
            selRow_ = selCol_ = -1;
            return m;
        }
        return std::nullopt;
    }

    void clearSelection() override { selRow_ = selCol_ = -1; }

private:
    HFONT symbolFont_, hintFont_;
    int selRow_ = -1, selCol_ = -1;
};
