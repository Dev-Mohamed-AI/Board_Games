#pragma once
#include "IBoardRenderer.h"
#include "../Theme.h"
#include <algorithm>
#include <vector>

class PyramidRenderer : public IBoardRenderer {
public:
    PyramidRenderer() { symbolFont_ = Theme::createFont(42, FW_BOLD); }
    ~PyramidRenderer() override { if (symbolFont_) DeleteObject(symbolFont_); }

    void render(RenderContext& ctx, const Rect& bounds, const BoardSnapshot& state,
                const std::vector<LegalMoveHint>&, const std::vector<std::string>&, bool isHumanTurn) override {
        if (state.rows != 3 || state.cols != 5) return;

        int cellSize = std::min(bounds.width / 5, bounds.height / 3);
        int totalH = cellSize * 3;
        int startY = bounds.y + (bounds.height - totalH) / 2;
        int centerX = bounds.x + bounds.width / 2;
        constexpr int gap = 10;

        // Draw subtle pyramid backdrop triangle
        POINT tri[3] = {
            { centerX, startY - 14 },
            { centerX - (cellSize * 5) / 2 - 16, startY + totalH + 10 },
            { centerX + (cellSize * 5) / 2 + 16, startY + totalH + 10 }
        };
        HBRUSH bgBrush = CreateSolidBrush(RGB(22, 32, 54));
        HPEN bgPen = CreatePen(PS_SOLID, 2, Theme::Border);
        HGDIOBJ oldB = SelectObject(ctx.raw(), bgBrush);
        HGDIOBJ oldP = SelectObject(ctx.raw(), bgPen);
        Polygon(ctx.raw(), tri, 3);
        SelectObject(ctx.raw(), oldB);
        SelectObject(ctx.raw(), oldP);
        DeleteObject(bgBrush);
        DeleteObject(bgPen);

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
                COLORREF fill = hovered ? Theme::SurfaceHover : Theme::Surface;
                COLORREF border = hovered ? Theme::Accent : Theme::Border;

                ctx.drawRoundedRect(cr, 12, fill, border, hovered ? 2 : 1);
                if (cell.state == CellState::Occupied && !cell.displayText.empty()) {
                    COLORREF col = (cell.ownerIndex == 0) ? Theme::Player1 : Theme::Player2;
                    ctx.drawText(Theme::toWide(cell.displayText), cr, col, symbolFont_);
                }
            }
        }
    }

    std::optional<MoveInput> handleInput(const UIEvent& ev, const Rect& bounds, const BoardSnapshot& state,
                                         const std::vector<std::string>&, bool isHumanTurn) override {
        if (!isHumanTurn || state.rows != 3 || state.cols != 5) return std::nullopt;

        int cellSize = std::min(bounds.width / 5, bounds.height / 3);
        int startY = bounds.y + (bounds.height - cellSize * 3) / 2;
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
                    hitR = r; hitC = c;
                    break;
                }
            }
        }

        if (ev.type == UIEvent::Type::MouseMove) {
            hoverRow_ = hitR; hoverCol_ = hitC;
            return std::nullopt;
        }
        if (ev.type == UIEvent::Type::MouseClick && hitR != -1) {
            MoveInput m;
            m.targetRow = hitR;
            m.targetCol = hitC;
            return m;
        }
        return std::nullopt;
    }

    void clearSelection() override { hoverRow_ = hoverCol_ = -1; }

private:
    HFONT symbolFont_ = nullptr;
    int hoverRow_ = -1, hoverCol_ = -1;
};
