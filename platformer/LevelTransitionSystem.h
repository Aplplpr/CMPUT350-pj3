#pragma once

#include <iostream>
#include <memory>
#include "ECSEngine.h"
#include "Scene.h"
#include "SystemManager.h"
#include "ExitComponent.h"

namespace ECSEngine {

// Manages level progression by replacing completed gameplay scenes
// and recording victory when the final level is completed.
template <typename... Components>
class LevelTransitionSystem : public System<Components...> {
public:
    // Factory function that creates a gameplay scene for a given
    // zero-based level index. Returns a shared pointer to the new scene.
    using SceneFactory = std::shared_ptr<SceneView<Components...>> (*)(
        EngineView<Components...>&, int //Function Pointer, suggested by AI.
    );

    // levelIndex is the zero-based index of the current level.
    // levelCount is the total number of available levels.
    // createLevelScene must be a valid scene factory function
    // throughout the lifetime of this system.
    LevelTransitionSystem(int levelIndex, int levelCount,
                          SceneFactory createLevelScene)
        : mLevelIndex(levelIndex),
          mLevelCount(levelCount),
          mCreateLevelScene(createLevelScene) {}

    // Returns the system name with static lifetime.
    const std::string& GetName() const override {
        static const std::string name("LevelTransitionSystem");
        return name;
    }

    // Returns true if the final level has been completed.
    // The victory state is cleared when the level is reset.
    bool IsGameWon() const {
        return mGameWon;
    }

    // Checks final exit completion and handles level progression.
    // Creates and queues the next scene when a non-final level is completed.
    // Returns kExit to remove the current scene after a successful transition.
    // Returns kContinue if no transition occurs or the game is won.
    // The engine and current scene must remain valid throughout this call.
    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {

        auto& manager = scene->GetEntityManager();

        auto& exits =
            manager.template GetComponentStorage<ExitComponent>();

        bool levelCompleted = false;

        // Only final exits trigger level progression.
        // Opening a mechanism door does not complete the level.
        for (const auto& exit : exits.mStorage) {
            if (exit.finalExit && exit.completed) {
                levelCompleted = true;
                break;
            }
        }

        // Clear completion states after a level reset.
        if (!levelCompleted) {
            mCompletionHandled = false;
            mGameWon = false;
            return kContinue;
        }

        // Process completion only once to prevent duplicate scene creation
        // and repeated victory sounds.
        if (mCompletionHandled) {
            return kContinue;
        }

        mCompletionHandled = true;

        int nextLevel = mLevelIndex + 1;

        // Record victory without creating another gameplay scene.
        // The victory menu is handled separately by PauseSystem.
        if (nextLevel >= mLevelCount) {
            mGameWon = true;
            scene->GetSoundManager().GetSound("win_jingle_alt").play();

            std::cout << "All levels completed!\n";
            std::cout << "Congratulations!\n";

            return kContinue;
        }

        // Create the next gameplay scene through the factory function.
        // The new scene initializes and owns its own gameplay resources.
        auto nextScene = mCreateLevelScene(*engine, nextLevel);

        if (!nextScene) {
            std::cerr << "Failed to load next level.\n";
            return kContinue;
        }

        std::cout << "Entering Level " << nextLevel + 1 << "\n";

        nextScene->GetSoundManager().GetSound("win_short").play();

        // Pass shared ownership of the new scene to the engine.
        // The engine activates the queued scene in its main loop.
        engine->AddScene(nextScene);

        // End the current gameplay scene.
        // Its resources should not be accessed after destruction.
        return kExit;
    }

private:
    int mLevelIndex;
    int mLevelCount;

    SceneFactory mCreateLevelScene;

    bool mCompletionHandled = false;
    bool mGameWon = false;
};

}  // namespace ECSEngine