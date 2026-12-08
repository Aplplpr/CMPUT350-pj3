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

// Manages transitions between gameplay and pause, game-over,
// and victory menus using a shared MenuAction state.
// Preserves the current gameplay scene while a menu scene is active.
template <typename... Components>
class PauseSystem : public System<Components...> {
public:
    // Creates a gameplay scene for a zero-based level index.
    using LevelFactory = std::shared_ptr<SceneView<Components...>> (*)(
        EngineView<Components...>&, int
    );

    // Creates a pause menu with a shared action state.
    using PauseFactory = std::shared_ptr<SceneView<Components...>> (*)(
        EngineView<Components...>&,
        std::shared_ptr<MenuAction>
    );

    // Creates a game-over menu with the current level index
    // and a shared action state.
    using GameOverFactory = std::shared_ptr<SceneView<Components...>> (*)(
        EngineView<Components...>&,
        int,
        std::shared_ptr<MenuAction>
    );

    // Creates a victory menu with a shared action state.
    using VictoryFactory = std::shared_ptr<SceneView<Components...>> (*)(
        EngineView<Components...>&,
        std::shared_ptr<MenuAction>
    );

    // playerID identifies the player in the current gameplay scene.
    // levelIndex is zero-based; levelCount is the total number of levels.
    // All factory functions must remain valid throughout the system's lifetime.
    // Initializes a shared MenuAction for communication with menu scenes.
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

    // Returns the system name with static lifetime.
    const std::string& GetName() const override {
        static const std::string name("PauseSystem");
        return name;
    }

    // Processes pending menu actions, victory, player death, and pause input.
    // Queues menu scenes without removing the underlying gameplay scene.
    // Returns kExit when leaving or replacing the current gameplay scene.
    // Returns kContinue when preserving or resuming the current scene.
    // The engine and current scene must remain valid during this call.
    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {

        // Process actions after a menu scene has exited.
        // Clear the shared action immediately to prevent repeated processing.
        if (*mAction != MenuAction::None) {

            MenuAction action = *mAction;
            *mAction = MenuAction::None;

            // Remove the gameplay scene to reveal the existing main menu.
            if (action == MenuAction::MainMenu) {
                return kExit;
            }

            // Restart recreates the current level, while PlayAgain
            // recreates the first level.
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

            // Resume requires no scene replacement.
            return kContinue;
        }

        auto& manager = scene->GetEntityManager();

        // Open the victory menu only when the final exit
        // of the last level has been completed.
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

                // Delay the game-over menu until the directional
                // death animation has finished. Players without
                // directional animation do not require this delay.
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

                // Prevent pause input while the player is dead.
                return kContinue;
            }
        }

        // Check whether the player has a valid input component.
        if (!manager.IsValidEntity(mPlayerID) ||
            !manager.template HasComponent<InputComponent>(mPlayerID)) {

            return kContinue;
        }

        const auto& input =
            manager.template GetComponent<InputComponent>(mPlayerID);

        int escapeKey =
            static_cast<int>(sf::Keyboard::Scancode::Escape);

        // Detect a new Escape press rather than a held key
        // to avoid repeatedly opening the pause menu.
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

    // Shared ownership keeps the action state valid across scene transitions.
    // Menu systems write requests, and PauseSystem consumes them.
    std::shared_ptr<MenuAction> mAction;
};

}  // namespace ECSEngine