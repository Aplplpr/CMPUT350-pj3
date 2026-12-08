#pragma once

#include <memory>
#include "ECSEngine.h"
#include "Scene.h"
#include "SystemManager.h"
#include "InputComponent.h"
#include "HealthComponent.h"
#include "SpriteComponent.h"
#include "ExitComponent.h"
#include "MenuAction.h"

namespace ECSEngine {

template <typename... Components>
class PauseSystem : public System<Components...> {
public:
    using LevelFactory = std::shared_ptr<SceneView<Components...>> (*)(
        EngineView<Components...>&, int
    );

    using PauseFactory = std::shared_ptr<SceneView<Components...>> (*)(
        EngineView<Components...>&,
        std::shared_ptr<MenuAction>
    );

    using GameOverFactory = std::shared_ptr<SceneView<Components...>> (*)(
        EngineView<Components...>&,
        int,
        std::shared_ptr<MenuAction>
    );

    using VictoryFactory = std::shared_ptr<SceneView<Components...>> (*)(
        EngineView<Components...>&,
        std::shared_ptr<MenuAction>
    );

    PauseSystem(EntityID playerID,
                int levelIndex,
                int levelCount,
                LevelFactory createLevelScene,
                PauseFactory createPauseScene,
                GameOverFactory createGameOverScene,
                VictoryFactory createVictoryScene)
        : mPlayerID(playerID),
          mLevelIndex(levelIndex),
          mLevelCount(levelCount),
          mCreateLevelScene(createLevelScene),
          mCreatePauseScene(createPauseScene),
          mCreateGameOverScene(createGameOverScene),
          mCreateVictoryScene(createVictoryScene),
          mAction(std::make_shared<MenuAction>(MenuAction::None)) {}

    const std::string& GetName() const override {
        static const std::string name("PauseSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {

        // Handle actions returned by menu scenes.
        if (*mAction != MenuAction::None) {

            MenuAction action = *mAction;
            *mAction = MenuAction::None;

            // Return to the existing main menu.
            if (action == MenuAction::MainMenu) {
                return kExit;
            }

            // Restart the current level or start a new game.
            if (action == MenuAction::Restart ||
                action == MenuAction::PlayAgain) {

                int targetLevel = mLevelIndex;

                if (action == MenuAction::PlayAgain) {
                    targetLevel = 0;
                }

                auto newScene = mCreateLevelScene(*engine, targetLevel);

                if (newScene) {
                    engine->AddScene(newScene);
                    return kExit;
                }
            }

            return kContinue;
        }

        auto& manager = scene->GetEntityManager();

        // Check whether the final level has been completed.
        if (mLevelIndex == mLevelCount - 1) {

            auto& exits =
                manager.template GetComponentStorage<ExitComponent>();

            for (const auto& exit : exits.mStorage) {

                if (exit.finalExit && exit.completed) {

                    auto victoryScene =
                        mCreateVictoryScene(*engine, mAction);

                    if (victoryScene) {
                        engine->AddScene(victoryScene);
                    }

                    return kContinue;
                }
            }
        }

        // Check whether the player has died.
        if (manager.IsValidEntity(mPlayerID) &&
            manager.template HasComponent<HealthComponent>(mPlayerID)) {

            const auto& health =
                manager.template GetComponent<HealthComponent>(mPlayerID);

            if (health.dead) {

                bool deathAnimationFinished = true;

                // Wait for the death animation to finish.
                if (manager.template HasComponent<SpriteComponent>(mPlayerID)) {

                    const auto& sprite =
                        manager.template GetComponent<SpriteComponent>(mPlayerID);

                    if (sprite.directionalAnimation) {
                        deathAnimationFinished =
                            sprite.animationState == AnimationState::Death &&
                            sprite.animationFinished;
                    }
                }

                if (deathAnimationFinished) {

                    auto gameOverScene =
                        mCreateGameOverScene(*engine, mLevelIndex, mAction);

                    if (gameOverScene) {
                        engine->AddScene(gameOverScene);
                    }
                }

                return kContinue;
            }
        }

        // Check whether the player has an input component.
        if (!manager.IsValidEntity(mPlayerID) ||
            !manager.template HasComponent<InputComponent>(mPlayerID)) {

            return kContinue;
        }

        const auto& input =
            manager.template GetComponent<InputComponent>(mPlayerID);

        int escapeKey =
            static_cast<int>(sf::Keyboard::Scancode::Escape);

        // Open the pause menu on a single Escape press.
        if (input.keydown[escapeKey] &&
            !input.lastKeydown[escapeKey]) {

            auto pauseScene =
                mCreatePauseScene(*engine, mAction);

            if (pauseScene) {
                engine->AddScene(pauseScene);
            }
        }

        return kContinue;
    }

private:
    EntityID mPlayerID;
    int mLevelIndex;
    int mLevelCount;

    LevelFactory mCreateLevelScene;
    PauseFactory mCreatePauseScene;
    GameOverFactory mCreateGameOverScene;
    VictoryFactory mCreateVictoryScene;

    std::shared_ptr<MenuAction> mAction;
};

}  // namespace ECSEngine