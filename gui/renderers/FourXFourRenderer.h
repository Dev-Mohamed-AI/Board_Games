#pragma once
#include "IBoardRenderer.h"
#include "../Theme.h"
#include <algorithm>

class FourXFourRenderer : public IBoardRenderer {
public:
    void render(RenderContext& ctx, const Rect& bounds, const BoardSnapshot& state,
                const std::vector<LegalMoveHint>& legalHints, const std::vector<std::string>&,
                bool isHumanTurn, int /*currentPlayerIndex*/,
                std::optional<std::pair<int, int>> lastMove) override {
        if (state.rows <= 0 || state.cols <= 0) return;

        int cellSize = (std::min)(bounds.width / state.cols, bounds.height / state.rows);
        if (cellSize <= 0) return;

        int startX = bounds.x + (bounds.width - cellSize * state.cols) / 2;
        int startY = bounds.y + (bounds.height - cellSize * state.rows) / 2;
        float symSize = (std::max)(22.0f, static_cast<float>(cellSize) * 0.48f);

        for (int r = 0; r < state.rows; ++r) {
            for (int c = 0; c < state.cols; ++c) {
                Rect cr{ startX + c * cellSize + 5, startY + r * cellSize + 5, cellSize - 10, cellSize - 10 };
                bool isSel  = isHumanTurn && selPos_.has_value() && selPos_->first == r && selPos_->second == c;
                bool isHov  = isHumanTurn && (r == hoverRow_ && c == hoverCol_);
                bool isLast = lastMove.has_value() && lastMove->first == r && lastMove->second == c;
                bool isHint = false;
                if (isHumanTurn) {
                    for (const auto& h : legalHints) {
                        if (h.to.first == r && h.to.second == c) { isHint = true; break; }
                    }
                }

                Gdiplus::Color border = isSel ? Theme::Accent : (isHint ? Theme::LegalMove : (isLast ? Theme::Warning : Theme::Border));
                float borderW = (isSel || isHint) ? 2.8f : (isLast ? 2.2f : 1.2f);

                ctx.drawShadow(cr, 12.0f, 3, 55);
                if (isSel) {
                    ctx.drawRoundedRectGradient(cr, 12.0f, Gdiplus::Color(255, 48, 56, 102), Theme::Surface, border, borderW);
                } else if (isHint && isHov) {
                    ctx.drawRoundedRectGradient(cr, 12.0f, Gdiplus::Color(255, 25, 68, 54), Theme::Surface, border, borderW);
                } else {
                    ctx.drawRoundedRectGradient(cr, 12.0f, isHov ? Theme::SurfaceHover : Theme::SurfaceTop, Theme::Surface, border, borderW);
                }

                // Winning line: tint + outline in the winner's colour.
                if (isWinCell(r, c)) {
                    ctx.drawRoundedRect(cr, 12.0f, Theme::withAlpha(winColor(), 60), winColor(), 3.4f);
                }

                if (state.cells[r][c].state == CellState::Occupied) {
                    Gdiplus::Color col = (state.cells[r][c].ownerIndex == 0) ? Theme::Player1 : Theme::Player2;
                    ctx.drawText(Theme::toWide(state.cells[r][c].displayText), cr, col, symSize, true);
                } else if (isHint) {
                    float cx = static_cast<float>(cr.x + cr.width / 2);
                    float cy = static_cast<float>(cr.y + cr.height / 2);
                    ctx.drawCircle(cx, cy, (std::max)(5.0f, static_cast<float>(cellSize) * 0.11f),
                                   Theme::withAlpha(Theme::LegalMove, 185), Theme::LegalMove, 1.0f);
                }
            }
        }
    }

    std::optional<MoveInput> handleInput(const UIEvent& ev, const Rect& bounds, const BoardSnapshot& state,
                                         const std::vector<std::string>&, bool isHumanTurn,
                                         int currentPlayerIndex, std::string* feedbackOut) override {
        if (!isHumanTurn || state.rows <= 0 || state.cols <= 0) return std::nullopt;

        int cellSize = (std::min)(bounds.width / state.cols, bounds.height / state.rows);
        if (cellSize <= 0) return std::nullopt;

        int startX = bounds.x + (bounds.width - cellSize * state.cols) / 2;
        int startY = bounds.y + (bounds.height - cellSize * state.rows) / 2;

        int col = (static_cast<int>(ev.mouseX) - startX) / cellSize;
        int row = (static_cast<int>(ev.mouseY) - startY) / cellSize;
        bool inGrid = (ev.mouseX >= startX && ev.mouseY >= startY &&
                       row >= 0 && row < state.rows && col >= 0 && col < state.cols);

        if (ev.type == UIEvent::Type::MouseMove) {
            hoverRow_ = inGrid ? row : -1;
            hoverCol_ = inGrid ? col : -1;
            return std::nullopt;
        }

        if (ev.type != UIEvent::Type::MouseClick || !inGrid) return std::nullopt;

        if (!selPos_.has_value()) {
            if (state.cells[row][col].state == CellState::Occupied) {
                if (state.cells[row][col].ownerIndex == currentPlayerIndex) {
                    selPos_ = { row, col };
                } else if (feedbackOut) {
                    *feedbackOut = "Select one of your own pieces!";
                }
            } else if (feedbackOut) {
                *feedbackOut = "Select one of your pieces first!";
            }
            return std::nullopt;
        }

        if (selPos_->first == row && selPos_->second == col) {
            selPos_.reset();
            return std::nullopt;
        }

        if (state.cells[row][col].state == CellState::Occupied &&
            state.cells[row][col].ownerIndex == currentPlayerIndex) {
            selPos_ = { row, col };
            return std::nullopt;
        }

        // An occupied cell that is not one of your own pieces: same specific message
        // as the other renderers (the selection still ends, as it did before).
        if (state.cells[row][col].state == CellState::Occupied) {
            selPos_.reset();
            if (feedbackOut) *feedbackOut = "Cell is already occupied!";
            return std::nullopt;
        }

        MoveInput m;
        m.sourcePos = selPos_;
        m.targetRow = row;
        m.targetCol = col;
        selPos_.reset();
        return m;
    }

    std::optional<std::pair<int, int>> getSelectedCell() const override { return selPos_; }

    long long hoverKey() const override {
        return static_cast<long long>(hoverRow_ + 1) * 1000 + (hoverCol_ + 1);
    }

    // Hand cursor over your own pieces, and (once a piece is selected) over empty cells.
    bool wantsHandCursor(int mx, int my, const Rect& bounds, const BoardSnapshot& state,
                         const std::vector<std::string>&, bool isHumanTurn,
                         int currentPlayerIndex) const override {
        if (!isHumanTurn || state.rows <= 0 || state.cols <= 0) return false;

        int cellSize = (std::min)(bounds.width / state.cols, bounds.height / state.rows);
        if (cellSize <= 0) return false;

        int startX = bounds.x + (bounds.width - cellSize * state.cols) / 2;
        int startY = bounds.y + (bounds.height - cellSize * state.rows) / 2;
        if (mx < startX || my < startY) return false;

        int col = (mx - startX) / cellSize;
        int row = (my - startY) / cellSize;
        if (row >= state.rows || col >= state.cols) return false;

        const CellView& cv = state.cells[row][col];
        if (cv.state == CellState::Occupied && cv.ownerIndex == currentPlayerIndex) return true;
        return selPos_.has_value() && cv.state == CellState::Empty;
    }

    void clearSelection() override {
        selPos_.reset();
        hoverRow_ = hoverCol_ = -1;
    }

private:
    std::optional<std::pair<int, int>> selPos_;
    int hoverRow_ = -1;
    int hoverCol_ = -1;
};
