#pragma once
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include "../adapters/IGameAdapter.h"
#include "../renderers/IBoardRenderer.h"

struct GameDescriptor {
    std::string id;
    std::string title;
    std::string category;
    std::string badge;
    std::string shortRules;
    bool isAvailable = true;

    std::function<std::unique_ptr<IGameAdapter>()> createAdapter;
    std::function<std::unique_ptr<IBoardRenderer>()> createRenderer;
};

class GameRegistry {
public:
    static GameRegistry& instance() {
        static GameRegistry reg;
        return reg;
    }

    void registerGame(GameDescriptor desc) {
        games_.push_back(std::move(desc));
    }

    const std::vector<GameDescriptor>& getAllGames() const {
        return games_;
    }

private:
    std::vector<GameDescriptor> games_;
};
