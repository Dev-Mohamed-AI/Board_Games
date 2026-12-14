#pragma once
#include "IBoardRenderer.h"
#include "../Theme.h"
#include <algorithm>

class NumericalRenderer : public IBoardRenderer {
public:
    NumericalRenderer() {
        symbolFont_ = Theme::createFont(42, FW_BOLD);
        btnFont_    = Theme::createFont(22, FW_BOLD);
        hintFont_   = Theme::createFont(15, FW_NORMAL);
    }
    ~NumericalRenderer() override {
        DeleteObject(symbolFont_);
        DeleteObject(btnFont_);
        DeleteObject(hintFont_);
    }

    void render(RenderContext& ctx, const Rect& bounds, const BoardSnapshot& state,
                const std::vector<LegalMoveHint>&, const std::vector<std::string>& availablePayloads,
                bool isHumanTurn) override {
        if (state.rows == 0 || state.cols == 0) return;

        int gridH = bounds.height - 70;
        int cellSize = std::min(bounds.width / state.cols, gridH / state.rows);
        int startX = bounds.x + (bounds.width - cellSize * state.cols) / 2;
        int startY = bounds.y + (gridH - cellSize * state.rows) / 2;

        for (int r = 0; r < state.rows; ++r) {
            for (int c = 0; c < state.cols; ++c) {
                Rect cr{ startX + c * cellSize + 4, startY + r * cellSize + 4, cellSize - 8, cellSize - 8 };
                bool selected = isHumanTurn && (r == selRow_ && c == selCol_);
                ctx.drawRoundedRect(cr, 10, Theme::Surface, selected ? Theme::LegalMove : Theme::Border, selected ? 3 : 1);

                if (state.cells[r][c].state == CellState::Occupied) {
                    COLORREF col = (state.cells[r][c].ownerIndex == 0) ? Theme::Player1 : Theme::Player2;
                    ctx.drawText(Theme::toWide(state.cells[r][c].displayText), cr, col, symbolFont_);
                }
            }
        }

        // Draw clickable available number buttons ONLY on human turn
        if (isHumanTurn && !availablePayloads.empty()) {
            auto btnRects = computeNumberButtons(bounds, static_cast<int>(availablePayloads.size()));
            for (size_t i = 0; i < availablePayloads.size(); ++i) {
                bool isSel = (selectedPayload_ == availablePayloads[i]);
                ctx.drawRoundedRect(btnRects[i], 8, isSel ? Theme::Accent : Theme::SurfaceHover,
                                    isSel ? Theme::LegalMove : Theme::Border, isSel ? 2 : 1);
                ctx.drawText(Theme::toWide(availablePayloads[i]), btnRects[i], Theme::TextPrimary, btnFont_);
            }
        }
    }

    std::optional<MoveInput> handleInput(const UIEvent& ev, const Rect& bounds, const BoardSnapshot& state,
                                         const std::vector<std::string>& availablePayloads, bool isHumanTurn) override {
        if (!isHumanTurn || state.rows == 0 || state.cols == 0) return std::nullopt;

        int gridH = bounds.height - 70;
        int cellSize = std::min(bounds.width / state.cols, gridH / state.rows);
        int startX = bounds.x + (bounds.width - cellSize * state.cols) / 2;
        int startY = bounds.y + (gridH - cellSize * state.rows) / 2;

        if (ev.type == UIEvent::Type::MouseClick) {
            int mx = static_cast<int>(ev.mouseX);
            int my = static_cast<int>(ev.mouseY);

            // 1. Check if user clicked one of the available number buttons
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

            // 2. Check if user clicked a board cell
            int col = (mx - startX) / cellSize;
            int row = (my - startY) / cellSize;
            if (mx >= startX && my >= startY && row >= 0 && row < state.rows && col >= 0 && col < state.cols) {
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
            // Only submit if it is in the engine's available payloads
            if (std::find(availablePayloads.begin(), availablePayloads.end(), typed) != availablePayloads.end()) {
                MoveInput m;
                m.targetRow = selRow_;
                m.targetCol = selCol_;
                m.payload = typed;
                clearSelection();
                return m;
            }
        }
        return std::nullopt;
    }

    void clearSelection() override {
        selRow_ = selCol_ = -1;
        selectedPayload_.clear();
    }

private:
    std::vector<Rect> computeNumberButtons(const Rect& bounds, int count) const {
        std::vector<Rect> rects;
        if (count <= 0) return rects;
        int btnW = 48, btnH = 44, gap = 10;
        int totalW = count * btnW + (count - 1) * gap;
        int startX = bounds.x + (bounds.width - totalW) / 2;
        int y = bounds.y + bounds.height - 52;
        for (int i = 0; i < count; ++i) {
            rects.push_back({ startX + i * (btnW + gap), y, btnW, btnH });
        }
        return rects;
    }

    HFONT symbolFont_, btnFont_, hintFont_;
    int selRow_ = -1, selCol_ = -1;
    std::string selectedPayload_;
};
