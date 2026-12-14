#pragma once
#include <string>
#include <vector>
#include <optional>
#include <utility>

enum class CellState {
    Empty,
    Occupied,
    Hidden,      // Memory Tic-Tac-Toe
    Blocked,     // Obstacles Tic-Tac-Toe
    Unplayable   // Cells outside Pyramid or Diamond shape
};

struct CellView {
    int row = 0;
    int col = 0;
    std::string displayText;
    int ownerIndex = -1; // -1: none, 0: Player 1, 1: Player 2
    CellState state = CellState::Empty;
};

struct BoardSnapshot {
    int rows = 0;
    int cols = 0;
    std::vector<std::vector<CellView>> cells;
};

struct PlayerInfo {
    std::string name;
    std::string symbol;
    int score = 0;
    bool isAI = false;
    bool isCurrentTurn = false;
};

struct PlayerSetupConfig {
    std::string name;
    int typeIndex = 0; // 0: Human, 1: Random AI, 2: Smart AI (fallback to Random if unavailable)
};

struct MoveInput {
    int targetRow = -1;
    int targetCol = -1;
    std::optional<std::pair<int, int>> sourcePos; // For FourXFour
    std::optional<std::string> payload;           // For Numerical (1-9) or Word (A-Z)
};

struct LegalMoveHint {
    std::optional<std::pair<int, int>> from;
    std::pair<int, int> to;
};

enum class GameOutcome {
    Ongoing,
    Player1Win,
    Player2Win,
    Draw
};

class IGameAdapter {
public:
    virtual ~IGameAdapter() = default;

    virtual void initialize(const PlayerSetupConfig& p1, const PlayerSetupConfig& p2) = 0;
    virtual void reset() = 0;

    virtual bool submitMove(const MoveInput& input) = 0;
    virtual bool stepAI() = 0;

    virtual BoardSnapshot getBoardState() const = 0;
    virtual std::vector<PlayerInfo> getPlayersInfo() const = 0;
    virtual int getCurrentPlayerIndex() const = 0;
    virtual GameOutcome getOutcome() const = 0;
    virtual std::string getStatusMessage() const = 0;

    // Optional: for games with legal move highlighting (e.g., FourXFour)
    virtual std::vector<LegalMoveHint> getLegalMoves(std::optional<std::pair<int, int>> /*selectedCell*/) const {
        return {};
    }

    // Optional: for games with constrained input payloads (e.g., Numerical available numbers)
    virtual std::vector<std::string> getAvailablePayloads() const {
        return {};
    }
};
