#pragma once

#include <iostream>
#include <memory>
#include "ECSEngine.h"
#include "Scene.h"
#include "SystemManager.h"
#include "ExitComponent.h"

namespace ECSEngine {

template <typename... Components>
class LevelTransitionSystem : public System<Components...> {
public:
    using SceneFactory = std::shared_ptr<SceneView<Components...>> (*)(
        EngineView<Components...>&, int //Function Pointer, suggested by AI.
    );

    LevelTransitionSystem(int levelIndex, int levelCount,
                          SceneFactory createLevelScene)
        : mLevelIndex(levelIndex),
          mLevelCount(levelCount),
          mCreateLevelScene(createLevelScene) {}

    const std::string& GetName() const override {
        static const std::string name("LevelTransitionSystem");
        return name;
    }

    bool IsGameWon() const {
        return mGameWon;
    }

    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {

        auto& manager = scene->GetEntityManager();

        auto& exits =
            manager.template GetComponentStorage<ExitComponent>();

        bool levelCompleted = false;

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

        // Process completion only once.
        if (mCompletionHandled) {
            return kContinue;
        }

        mCompletionHandled = true;

        int nextLevel = mLevelIndex + 1;

        // Handle the final level.
        if (nextLevel >= mLevelCount) {
            mGameWon = true;
            scene->GetSoundManager().GetSound("win_jingle_alt").play();

            std::cout << "All levels completed!\n";
            std::cout << "Congratulations!\n";
            std::cout << "Press R to restart the final level.\n";

            return kContinue;
        }

        // Create the next gameplay scene.
        auto nextScene = mCreateLevelScene(*engine, nextLevel);

        if (!nextScene) {
            std::cerr << "Failed to load next level.\n";
            return kContinue;
        }

        std::cout << "Entering Level " << nextLevel + 1 << "\n";

        nextScene->GetSoundManager().GetSound("win_short").play();
        engine->AddScene(nextScene);

        // End the current gameplay scene.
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