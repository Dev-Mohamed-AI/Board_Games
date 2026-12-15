#pragma once
#include "../adapters/IGameAdapter.h"
#include "../RenderContext.h"
#include <optional>
#include <vector>
#include <string>
#include <utility>

struct UIEvent {
    enum class Type { None, MouseMove, MouseClick, KeyPress };
    Type type = Type::None;
    float mouseX = 0.0f;
    float mouseY = 0.0f;
    wchar_t keyChar = L'\0';
};

class IBoardRenderer {
public:
    virtual ~IBoardRenderer() = default;

    virtual void render(RenderContext& ctx,
                        const Rect& bounds,
                        const BoardSnapshot& state,
                        const std::vector<LegalMoveHint>& legalHints,
                        const std::vector<std::string>& availablePayloads,
                        bool isHumanTurn,
                        int currentPlayerIndex,
                        std::optional<std::pair<int, int>> lastMove) = 0;

    virtual std::optional<MoveInput> handleInput(const UIEvent& event,
                                                 const Rect& bounds,
                                                 const BoardSnapshot& state,
                                                 const std::vector<std::string>& availablePayloads,
                                                 bool isHumanTurn,
                                                 int currentPlayerIndex,
                                                 std::string* feedbackOut = nullptr) = 0;

    virtual std::optional<std::pair<int, int>> getSelectedCell() const {
        return std::nullopt;
    }

    virtual void clearSelection() {}

    // ---- Optional hooks. Every one has a harmless default, so a renderer that
    // ---- does not override them behaves exactly as before.

    // A number that changes whenever the hover target changes. The window only
    // repaints on mouse move when this number (or a button hover) changed.
    virtual long long hoverKey() const { return 0; }

    // True if a click at (mx, my) would do something, so the window can show the
    // hand cursor. It must not change any state.
    virtual bool wantsHandCursor(int /*mx*/, int /*my*/,
                                 const Rect& /*bounds*/,
                                 const BoardSnapshot& /*state*/,
                                 const std::vector<std::string>& /*availablePayloads*/,
                                 bool /*isHumanTurn*/,
                                 int /*currentPlayerIndex*/) const {
        return false;
    }

    // Cells that formed the winning combination, drawn in the winner's colour.
    void setWinningCells(const std::vector<std::pair<int, int>>& cells, const Gdiplus::Color& color) {
        winCells_ = cells;
        winColor_ = color;
    }

    void clearWinningCells() { winCells_.clear(); }

protected:
    bool isWinCell(int r, int c) const {
        for (const auto& p : winCells_) {
            if (p.first == r && p.second == c) return true;
        }
        return false;
    }

    const Gdiplus::Color& winColor() const { return winColor_; }

private:
    std::vector<std::pair<int, int>> winCells_;
    Gdiplus::Color winColor_ = Gdiplus::Color(255, 250, 204, 21);
};
