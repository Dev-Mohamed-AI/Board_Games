#pragma once
#include "IBoardRenderer.h"
#include "../Theme.h"
#include <algorithm>
#include <cctype>

class WordRenderer : public IBoardRenderer {
public:
    void render(RenderContext& ctx, const Rect& bounds, const BoardSnapshot& state,
                const std::vector<LegalMoveHint>&, const std::vector<std::string>&,
                bool isHumanTurn, int /*currentPlayerIndex*/,
                std::optional<std::pair<int, int>> lastMove) override {
        if (state.rows <= 0 || state.cols <= 0) return;

        int gridH = bounds.height - 42;
        if (gridH <= 0) return;

        int cellSize = (std::min)(bounds.width / state.cols, gridH / state.rows);
        if (cellSize <= 0) return;

        int startX = bounds.x + (bounds.width - cellSize * state.cols) / 2;
        int startY = bounds.y + (gridH - cellSize * state.rows) / 2;
        float symSize = (std::max)(24.0f, static_cast<float>(cellSize) * 0.50f);

        for (int r = 0; r < state.rows; ++r) {
            for (int c = 0; c < state.cols; ++c) {
                Rect cr{ startX + c * cellSize + 5, startY + r * cellSize + 5, cellSize - 10, cellSize - 10 };
                bool selected = isHumanTurn && (r == selRow_ && c == selCol_);
                bool hovered  = isHumanTurn && (r == hoverRow_ && c == hoverCol_ && state.cells[r][c].state == CellState::Empty);
                bool isLast   = lastMove.has_value() && lastMove->first == r && lastMove->second == c;

                Gdiplus::Color border = selected ? Theme::LegalMove : (hovered ? Theme::Accent : (isLast ? Theme::Warning : Theme::Border));
                float borderW = selected ? 3.0f : ((hovered || isLast) ? 2.2f : 1.2f);

                ctx.drawShadow(cr, 12.0f, 3, 55);
                ctx.drawRoundedRectGradient(cr, 12.0f,
                                            hovered ? Theme::SurfaceHover : Theme::SurfaceTop,
                                            Theme::Surface, border, borderW);

                // Winning line: tint + outline in the winner's colour.
                if (isWinCell(r, c)) {
                    ctx.drawRoundedRect(cr, 12.0f, Theme::withAlpha(winColor(), 60), winColor(), 3.4f);
                }

                if (state.cells[r][c].state == CellState::Occupied) {
                    ctx.drawText(Theme::toWide(state.cells[r][c].displayText), cr, Theme::TextPrimary, symSize, true);
                } else if (selected) {
                    ctx.drawText(L"_", cr, Theme::LegalMove, symSize * 0.8f, true);
                }
            }
        }

        if (isHumanTurn) {
            std::wstring hint = (selRow_ >= 0)
                ? L"Type a letter (A-Z) to place it in the selected cell"
                : L"Click an empty cell, then type a letter (A-Z)";
            ctx.drawText(hint, { bounds.x, bounds.y + bounds.height - 32, bounds.width, 28 },
                         (selRow_ >= 0) ? Theme::LegalMove : Theme::TextSecondary, 15.0f, false);
        }
    }

    std::optional<MoveInput> handleInput(const UIEvent& ev, const Rect& bounds, const BoardSnapshot& state,
                                         const std::vector<std::string>&, bool isHumanTurn,
                                         int /*currentPlayerIndex*/, std::string* feedbackOut) override {
        if (!isHumanTurn || state.rows <= 0 || state.cols <= 0) return std::nullopt;

        int gridH = bounds.height - 42;
        if (gridH <= 0) return std::nullopt;

        int cellSize = (std::min)(bounds.width / state.cols, gridH / state.rows);
        if (cellSize <= 0) return std::nullopt;

        int startX = bounds.x + (bounds.width - cellSize * state.cols) / 2;
        int startY = bounds.y + (gridH - cellSize * state.rows) / 2;

        if (ev.type == UIEvent::Type::MouseMove) {
            int col = (static_cast<int>(ev.mouseX) - startX) / cellSize;
            int row = (static_cast<int>(ev.mouseY) - startY) / cellSize;
            bool inGrid = (ev.mouseX >= startX && ev.mouseY >= startY &&
                           row >= 0 && row < state.rows && col >= 0 && col < state.cols);
            hoverRow_ = inGrid ? row : -1;
            hoverCol_ = inGrid ? col : -1;
            return std::nullopt;
        }

        if (ev.type == UIEvent::Type::MouseClick) {
            int col = (static_cast<int>(ev.mouseX) - startX) / cellSize;
            int row = (static_cast<int>(ev.mouseY) - startY) / cellSize;
            if (ev.mouseX >= startX && ev.mouseY >= startY &&
                row >= 0 && row < state.rows && col >= 0 && col < state.cols) {
                if (state.cells[row][col].state != CellState::Empty) {
                    if (feedbackOut) *feedbackOut = "Cell is already occupied!";
                    return std::nullopt;
                }
                selRow_ = row;
                selCol_ = col;
            }
        } else if (ev.type == UIEvent::Type::KeyPress && selRow_ >= 0) {
            if ((ev.keyChar >= L'A' && ev.keyChar <= L'Z') || (ev.keyChar >= L'a' && ev.keyChar <= L'z')) {
                MoveInput m;
                m.targetRow = selRow_;
                m.targetCol = selCol_;
                char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(ev.keyChar)));
                m.payload = std::string(1, upper);
                selRow_ = selCol_ = -1;
                return m;
            } else if (feedbackOut && ev.keyChar >= 32) {
                *feedbackOut = "Please enter an English letter (A-Z)!";
            }
        }
        return std::nullopt;
    }

    // Lets the window play a "select" sound when a cell gets selected.
    std::optional<std::pair<int, int>> getSelectedCell() const override {
        if (selRow_ >= 0 && selCol_ >= 0) return std::make_pair(selRow_, selCol_);
        return std::nullopt;
    }

    long long hoverKey() const override {
        return static_cast<long long>(hoverRow_ + 1) * 1000 + (hoverCol_ + 1);
    }

    // Hand cursor over empty cells.
    bool wantsHandCursor(int mx, int my, const Rect& bounds, const BoardSnapshot& state,
                         const std::vector<std::string>&, bool isHumanTurn,
                         int /*currentPlayerIndex*/) const override {
        if (!isHumanTurn || state.rows <= 0 || state.cols <= 0) return false;

        int gridH = bounds.height - 42;
        if (gridH <= 0) return false;

        int cellSize = (std::min)(bounds.width / state.cols, gridH / state.rows);
        if (cellSize <= 0) return false;

        int startX = bounds.x + (bounds.width - cellSize * state.cols) / 2;
        int startY = bounds.y + (gridH - cellSize * state.rows) / 2;
        if (mx < startX || my < startY) return false;

        int col = (mx - startX) / cellSize;
        int row = (my - startY) / cellSize;
        if (row >= state.rows || col >= state.cols) return false;
        return state.cells[row][col].state == CellState::Empty;
    }

    void clearSelection() override {
        selRow_ = selCol_ = -1;
        hoverRow_ = hoverCol_ = -1;
    }

private:
    int selRow_ = -1, selCol_ = -1;
    int hoverRow_ = -1, hoverCol_ = -1;
};
