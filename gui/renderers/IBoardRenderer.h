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
};
