#pragma once
#include "IBoardRenderer.h"
#include "../Theme.h"
#include <algorithm>

class FourXFourRenderer : public IBoardRenderer {
public:
    FourXFourRenderer() { symbolFont_ = Theme::createFont(40, FW_BOLD); }
    ~FourXFourRenderer() override { DeleteObject(symbolFont_); }

    void render(RenderContext& ctx, const Rect& bounds, const BoardSnapshot& state,
                const std::vector<LegalMoveHint>& legalHints, const std::vector<std::string>&, bool isHumanTurn) override {
        if (state.rows == 0 || state.cols == 0) return;

        int cellSize = std::min(bounds.width / state.cols, bounds.height / state.rows);
        int startX = bounds.x + (bounds.width - cellSize * state.cols) / 2;
        int startY = bounds.y + (bounds.height - cellSize * state.rows) / 2;

        for (int r = 0; r < state.rows; ++r) {
            for (int c = 0; c < state.cols; ++c) {
                Rect cr{ startX + c * cellSize + 4, startY + r * cellSize + 4, cellSize - 8, cellSize - 8 };
                bool isSel = isHumanTurn && selPos_.has_value() && selPos_->first == r && selPos_->second == c;
                bool isHint = false;
                if (isHumanTurn) {
                    for (const auto& h : legalHints) {
                        if (h.to.first == r && h.to.second == c) { isHint = true; break; }
                    }
                }

                COLORREF border = isSel ? Theme::Accent : (isHint ? Theme::LegalMove : Theme::Border);
                ctx.drawRoundedRect(cr, 10, Theme::Surface, border, (isSel || isHint) ? 3 : 1);

                if (state.cells[r][c].state == CellState::Occupied) {
                    COLORREF col = (state.cells[r][c].ownerIndex == 0) ? Theme::Player1 : Theme::Player2;
                    ctx.drawText(Theme::toWide(state.cells[r][c].displayText), cr, col, symbolFont_);
                }
            }
        }
    }

    std::optional<MoveInput> handleInput(const UIEvent& ev, const Rect& bounds, const BoardSnapshot& state,
                                         const std::vector<std::string>&, bool isHumanTurn) override {
        if (!isHumanTurn || ev.type != UIEvent::Type::MouseClick) return std::nullopt;

        int cellSize = std::min(bounds.width / state.cols, bounds.height / state.rows);
        int startX = bounds.x + (bounds.width - cellSize * state.cols) / 2;
        int startY = bounds.y + (bounds.height - cellSize * state.rows) / 2;

        int col = (static_cast<int>(ev.mouseX) - startX) / cellSize;
        int row = (static_cast<int>(ev.mouseY) - startY) / cellSize;
        if (ev.mouseX < startX || ev.mouseY < startY || row < 0 || row >= state.rows || col < 0 || col >= state.cols) {
            return std::nullopt;
        }

        if (!selPos_.has_value()) {
            if (state.cells[row][col].state == CellState::Occupied) {
                selPos_ = { row, col };
            }
            return std::nullopt;
        }

        if (selPos_->first == row && selPos_->second == col) {
            selPos_.reset();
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
    void clearSelection() override { selPos_.reset(); }

private:
    HFONT symbolFont_;
    std::optional<std::pair<int, int>> selPos_;
};
