#pragma once
#include "IBoardRenderer.h"
#include "../Theme.h"
#include <algorithm>

class PyramidRenderer : public IBoardRenderer {
public:
    void render(RenderContext& ctx, const Rect& bounds, const BoardSnapshot& state,
                const std::vector<LegalMoveHint>&, const std::vector<std::string>&,
                bool isHumanTurn, int /*currentPlayerIndex*/,
                std::optional<std::pair<int, int>> lastMove) override {
        if (state.rows != 3 || state.cols != 5) return;

        int cellSize = (std::min)(bounds.width / 5, bounds.height / 3);
        if (cellSize <= 0) return;

        int totalH  = cellSize * 3;
        int startY  = bounds.y + (bounds.height - totalH) / 2;
        int centerX = bounds.x + bounds.width / 2;
        constexpr int gap = 10;
        float symSize = (std::max)(22.0f, static_cast<float>(cellSize) * 0.48f);

        Gdiplus::PointF tri[3] = {
            Gdiplus::PointF(static_cast<Gdiplus::REAL>(centerX), static_cast<Gdiplus::REAL>(startY - 16)),
            Gdiplus::PointF(static_cast<Gdiplus::REAL>(centerX - (cellSize * 5) / 2 - 20), static_cast<Gdiplus::REAL>(startY + totalH + 12)),
            Gdiplus::PointF(static_cast<Gdiplus::REAL>(centerX + (cellSize * 5) / 2 + 20), static_cast<Gdiplus::REAL>(startY + totalH + 12))
        };
        ctx.drawPolygon(tri, 3, Gdiplus::Color(220, 22, 32, 54), Theme::Border, 2.0f);

        for (int r = 0; r < 3; ++r) {
            int rowStartCol = 2 - r;
            int rowEndCol   = 2 + r;
            int rowCols     = rowEndCol - rowStartCol + 1;
            int rowStartX   = centerX - (rowCols * cellSize) / 2;

            for (int c = rowStartCol; c <= rowEndCol; ++c) {
                int localIdx = c - rowStartCol;
                Rect cr{
                    rowStartX + localIdx * cellSize + gap / 2,
                    startY + r * cellSize + gap / 2,
                    cellSize - gap,
                    cellSize - gap
                };

                const auto& cell = state.cells[r][c];
                bool hovered = isHumanTurn && (r == hoverRow_ && c == hoverCol_ && cell.state == CellState::Empty);
                bool isLast  = lastMove.has_value() && lastMove->first == r && lastMove->second == c;

                Gdiplus::Color border = hovered ? Theme::Accent : (isLast ? Theme::Warning : Theme::Border);
                float borderW = (hovered || isLast) ? 2.4f : 1.2f;

                ctx.drawShadow(cr, 12.0f, 3, 60);
                if (hovered) {
                    ctx.drawRoundedRectGradient(cr, 12.0f, Theme::SurfaceHover, Theme::Surface, border, borderW);
                } else {
                    ctx.drawRoundedRectGradient(cr, 12.0f, Theme::SurfaceTop, Theme::Surface, border, borderW);
                }

                // Winning line: tint + outline in the winner's colour.
                if (isWinCell(r, c)) {
                    ctx.drawRoundedRect(cr, 12.0f, Theme::withAlpha(winColor(), 60), winColor(), 3.4f);
                }

                if (cell.state == CellState::Occupied && !cell.displayText.empty()) {
                    Gdiplus::Color col = (cell.ownerIndex == 0) ? Theme::Player1 : Theme::Player2;
                    ctx.drawText(Theme::toWide(cell.displayText), cr, col, symSize, true);
                }
            }
        }
    }

    std::optional<MoveInput> handleInput(const UIEvent& ev, const Rect& bounds, const BoardSnapshot& state,
                                         const std::vector<std::string>&, bool isHumanTurn,
                                         int /*currentPlayerIndex*/, std::string* feedbackOut) override {
        if (!isHumanTurn || state.rows != 3 || state.cols != 5) return std::nullopt;

        int cellSize = (std::min)(bounds.width / 5, bounds.height / 3);
        if (cellSize <= 0) return std::nullopt;

        int startY  = bounds.y + (bounds.height - cellSize * 3) / 2;
        int centerX = bounds.x + bounds.width / 2;
        int mx = static_cast<int>(ev.mouseX);
        int my = static_cast<int>(ev.mouseY);

        int hitR = -1, hitC = -1;
        for (int r = 0; r < 3; ++r) {
            int rowStartCol = 2 - r;
            int rowEndCol   = 2 + r;
            int rowCols     = rowEndCol - rowStartCol + 1;
            int rowStartX   = centerX - (rowCols * cellSize) / 2;

            for (int c = rowStartCol; c <= rowEndCol; ++c) {
                int localIdx = c - rowStartCol;
                Rect cr{ rowStartX + localIdx * cellSize, startY + r * cellSize, cellSize, cellSize };
                if (cr.contains(mx, my)) {
                    hitR = r;
                    hitC = c;
                    break;
                }
            }
        }

        if (ev.type == UIEvent::Type::MouseMove) {
            hoverRow_ = hitR;
            hoverCol_ = hitC;
            return std::nullopt;
        }
        if (ev.type == UIEvent::Type::MouseClick && hitR != -1) {
            if (state.cells[hitR][hitC].state != CellState::Empty) {
                if (feedbackOut) *feedbackOut = "Cell is already occupied!";
                return std::nullopt;
            }
            MoveInput m;
            m.targetRow = hitR;
            m.targetCol = hitC;
            return m;
        }
        return std::nullopt;
    }

    long long hoverKey() const override {
        return static_cast<long long>(hoverRow_ + 1) * 1000 + (hoverCol_ + 1);
    }

    // Hand cursor over empty cells of the pyramid only.
    bool wantsHandCursor(int mx, int my, const Rect& bounds, const BoardSnapshot& state,
                         const std::vector<std::string>&, bool isHumanTurn,
                         int /*currentPlayerIndex*/) const override {
        if (!isHumanTurn || state.rows != 3 || state.cols != 5) return false;

        int cellSize = (std::min)(bounds.width / 5, bounds.height / 3);
        if (cellSize <= 0) return false;

        int startY  = bounds.y + (bounds.height - cellSize * 3) / 2;
        int centerX = bounds.x + bounds.width / 2;

        for (int r = 0; r < 3; ++r) {
            int rowStartCol = 2 - r;
            int rowEndCol   = 2 + r;
            int rowCols     = rowEndCol - rowStartCol + 1;
            int rowStartX   = centerX - (rowCols * cellSize) / 2;

            for (int c = rowStartCol; c <= rowEndCol; ++c) {
                int localIdx = c - rowStartCol;
                Rect cr{ rowStartX + localIdx * cellSize, startY + r * cellSize, cellSize, cellSize };
                if (cr.contains(mx, my)) {
                    return state.cells[r][c].state == CellState::Empty;
                }
            }
        }
        return false;
    }

    void clearSelection() override { hoverRow_ = hoverCol_ = -1; }

private:
    int hoverRow_ = -1;
    int hoverCol_ = -1;
};
