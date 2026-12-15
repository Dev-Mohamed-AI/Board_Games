#pragma once
#include "IBoardRenderer.h"
#include "../Theme.h"
#include <algorithm>

class NumericalRenderer : public IBoardRenderer {
public:
    void render(RenderContext& ctx, const Rect& bounds, const BoardSnapshot& state,
                const std::vector<LegalMoveHint>&, const std::vector<std::string>& availablePayloads,
                bool isHumanTurn, int currentPlayerIndex,
                std::optional<std::pair<int, int>> lastMove) override {
        if (state.rows <= 0 || state.cols <= 0) return;

        int gridH = bounds.height - 74;
        if (gridH <= 0) return;

        int cellSize = (std::min)(bounds.width / state.cols, gridH / state.rows);
        if (cellSize <= 0) return;

        int startX = bounds.x + (bounds.width - cellSize * state.cols) / 2;
        int startY = bounds.y + (gridH - cellSize * state.rows) / 2;
        float symSize = (std::max)(22.0f, static_cast<float>(cellSize) * 0.48f);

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
                    Gdiplus::Color col = (state.cells[r][c].ownerIndex == 0) ? Theme::Player1 : Theme::Player2;
                    ctx.drawText(Theme::toWide(state.cells[r][c].displayText), cr, col, symSize, true);
                }
            }
        }

        if (isHumanTurn && !availablePayloads.empty()) {
            auto btnRects = computeNumberButtons(bounds, static_cast<int>(availablePayloads.size()));
            Gdiplus::Color activeCol = (currentPlayerIndex == 0) ? Theme::Player1 : Theme::Player2;
            for (size_t i = 0; i < availablePayloads.size(); ++i) {
                bool isSel = (selectedPayload_ == availablePayloads[i]);
                bool isHov = (static_cast<int>(i) == hoverBtn_);
                Gdiplus::Color topFill = isSel ? Theme::Accent : (isHov ? Theme::SurfaceHover : Theme::SurfaceTop);
                Gdiplus::Color botFill = isSel ? Theme::AccentDark : Theme::Surface;
                Gdiplus::Color border  = isSel ? activeCol : (isHov ? Theme::Accent : Theme::Border);

                ctx.drawShadow(btnRects[i], 10.0f, 2, 55);
                ctx.drawRoundedRectGradient(btnRects[i], 10.0f, topFill, botFill, border, isSel ? 2.2f : 1.2f);
                ctx.drawText(Theme::toWide(availablePayloads[i]), btnRects[i], Theme::TextPrimary, 21.0f, true);
            }
        }
    }

    std::optional<MoveInput> handleInput(const UIEvent& ev, const Rect& bounds, const BoardSnapshot& state,
                                         const std::vector<std::string>& availablePayloads, bool isHumanTurn,
                                         int /*currentPlayerIndex*/, std::string* feedbackOut) override {
        if (!isHumanTurn || state.rows <= 0 || state.cols <= 0) return std::nullopt;

        int gridH = bounds.height - 74;
        if (gridH <= 0) return std::nullopt;

        int cellSize = (std::min)(bounds.width / state.cols, gridH / state.rows);
        if (cellSize <= 0) return std::nullopt;

        int startX = bounds.x + (bounds.width - cellSize * state.cols) / 2;
        int startY = bounds.y + (gridH - cellSize * state.rows) / 2;
        int mx = static_cast<int>(ev.mouseX);
        int my = static_cast<int>(ev.mouseY);

        if (ev.type == UIEvent::Type::MouseMove) {
            hoverRow_ = hoverCol_ = -1;
            hoverBtn_ = -1;
            auto btnRects = computeNumberButtons(bounds, static_cast<int>(availablePayloads.size()));
            for (size_t i = 0; i < btnRects.size(); ++i) {
                if (btnRects[i].contains(mx, my)) { hoverBtn_ = static_cast<int>(i); break; }
            }
            int col = (mx - startX) / cellSize;
            int row = (my - startY) / cellSize;
            if (mx >= startX && my >= startY && row >= 0 && row < state.rows && col >= 0 && col < state.cols) {
                hoverRow_ = row;
                hoverCol_ = col;
            }
            return std::nullopt;
        }

        if (ev.type == UIEvent::Type::MouseClick) {
            auto btnRects = computeNumberButtons(bounds, static_cast<int>(availablePayloads.size()));
            for (size_t i = 0; i < btnRects.size(); ++i) {
                if (btnRects[i].contains(mx, my)) {
                    selectedPayload_ = availablePayloads[i];
                    if (selRow_ >= 0 && selCol_ >= 0) {
                        MoveInput m;
                        m.targetRow = selRow_;
                        m.targetCol = selCol_;
                        m.payload = selectedPayload_;
                        clearSelection();
                        return m;
                    }
                    return std::nullopt;
                }
            }

            int col = (mx - startX) / cellSize;
            int row = (my - startY) / cellSize;
            if (mx >= startX && my >= startY && row >= 0 && row < state.rows && col >= 0 && col < state.cols) {
                if (state.cells[row][col].state != CellState::Empty) {
                    if (feedbackOut) *feedbackOut = "Cell is already occupied!";
                    return std::nullopt;
                }
                selRow_ = row;
                selCol_ = col;
                if (!selectedPayload_.empty()) {
                    MoveInput m;
                    m.targetRow = selRow_;
                    m.targetCol = selCol_;
                    m.payload = selectedPayload_;
                    clearSelection();
                    return m;
                }
            }
        } else if (ev.type == UIEvent::Type::KeyPress && selRow_ >= 0 && ev.keyChar >= L'1' && ev.keyChar <= L'9') {
            std::string typed(1, static_cast<char>(ev.keyChar));
            if (std::find(availablePayloads.begin(), availablePayloads.end(), typed) != availablePayloads.end()) {
                MoveInput m;
                m.targetRow = selRow_;
                m.targetCol = selCol_;
                m.payload = typed;
                clearSelection();
                return m;
            } else if (feedbackOut) {
                *feedbackOut = "Number not available for current player!";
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
        return (static_cast<long long>(hoverRow_ + 1) * 100 + (hoverCol_ + 1)) * 100 + (hoverBtn_ + 1);
    }

    // Hand cursor over the number buttons and over empty cells.
    bool wantsHandCursor(int mx, int my, const Rect& bounds, const BoardSnapshot& state,
                         const std::vector<std::string>& availablePayloads, bool isHumanTurn,
                         int /*currentPlayerIndex*/) const override {
        if (!isHumanTurn || state.rows <= 0 || state.cols <= 0) return false;

        int gridH = bounds.height - 74;
        if (gridH <= 0) return false;

        auto btnRects = computeNumberButtons(bounds, static_cast<int>(availablePayloads.size()));
        for (const Rect& b : btnRects) {
            if (b.contains(mx, my)) return true;
        }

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
        hoverBtn_ = -1;
        selectedPayload_.clear();
    }

private:
    std::vector<Rect> computeNumberButtons(const Rect& bounds, int count) const {
        std::vector<Rect> rects;
        if (count <= 0) return rects;
        int btnW = 50, btnH = 44, gap = 10;
        int totalW = count * btnW + (count - 1) * gap;
        int startX = bounds.x + (bounds.width - totalW) / 2;
        int y = bounds.y + bounds.height - 54;
        for (int i = 0; i < count; ++i) {
            rects.push_back({ startX + i * (btnW + gap), y, btnW, btnH });
        }
        return rects;
    }

    int selRow_ = -1, selCol_ = -1;
    int hoverRow_ = -1, hoverCol_ = -1;
    int hoverBtn_ = -1;
    std::string selectedPayload_;
};
