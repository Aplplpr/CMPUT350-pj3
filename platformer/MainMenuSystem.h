#pragma once

#include "ECSEngine.h"
#include "Scene.h"
#include "SystemManager.h"
#include "InputComponent.h"
#include "UIRenderer.h"

namespace ECSEngine {

// Handles main menu navigation, game startup, and application exit.
// The main menu remains in the scene stack while gameplay is active.
template <typename... Components>
class MainMenuSystem : public System<Components...> {
public:
    // Creates a gameplay scene using the engine and a zero-based level index.
    // Returns a shared pointer to the created scene.
    using SceneFactory = std::shared_ptr<SceneView<Components...>> (*)(
        EngineView<Components...>&, int
    );

    // fontPath specifies the font owned by the internal UIRenderer.
    // inputID must identify an entity with InputComponent in this scene.
    // createLevelScene must remain a valid factory function while in use.
    MainMenuSystem(const std::string& fontPath,
                   EntityID inputID,
                   SceneFactory createLevelScene)
        : mUI(fontPath),
          mInputID(inputID),
          mCreateLevelScene(createLevelScene) {}

    // Returns the system name with static lifetime.
    const std::string& GetName() const override {
        static const std::string name("MainMenuSystem");
        return name;
    }

    // Processes menu input and renders the main menu.
    // Starting a game queues a new gameplay scene without removing this scene.
    // Returns kExit when quitting, or kContinue otherwise.
    // The engine, scene, and input entity must remain valid during this call.
    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {

        auto& manager = scene->GetEntityManager();

        const auto& input =
            manager.template GetComponent<InputComponent>(mInputID);

        // Navigate between the two menu options.
        if (KeyPressed(input, sf::Keyboard::Scancode::Up) ||
            KeyPressed(input, sf::Keyboard::Scancode::W)) {

            mSelected = (mSelected + 1) % 2;
        }

        if (KeyPressed(input, sf::Keyboard::Scancode::Down) ||
            KeyPressed(input, sf::Keyboard::Scancode::S)) {

            mSelected = (mSelected + 1) % 2;
        }

        // Confirm the selected option.
        if (KeyPressed(input, sf::Keyboard::Scancode::Enter)) {

            // Create the first gameplay scene while preserving
            // the main menu underneath it in the scene stack.
            if (mSelected == 0) {
                auto levelScene = mCreateLevelScene(*engine, 0);

                if (levelScene) {
                    engine->AddScene(levelScene);
                }
            }

            // Close the shared window and end the main menu scene.
            else {
                scene->GetWindowManager().GetWindow()->close();
                return kExit;
            }
        }

        DrawMenu(scene);

        return kContinue;
    }

private:
    UIRenderer mUI;
    EntityID mInputID;
    SceneFactory mCreateLevelScene;

    int mSelected = 0;

    // Returns true only when the key changes from released to pressed.
    // key must be a valid scancode for the input component's key arrays.
    // Does not modify the input state.
    bool KeyPressed(const InputComponent& input,
                    sf::Keyboard::Scancode key) const {

        int index = static_cast<int>(key);

        return input.keydown[index] &&
               !input.lastKeydown[index];
    }

    // Renders the main menu using logical window coordinates.
    // The scene and its window must remain valid during the call.
    // Does not process input, modify gameplay state, or call display().
    void DrawMenu(SceneView<Components...>* scene) {

        auto& windowManager = scene->GetWindowManager();
        auto window = windowManager.GetWindow();

        auto size = windowManager.GetLogicalSize();

        float width = static_cast<float>(size.x);
        float height = static_cast<float>(size.y);

        float centerX = width / 2.0f;
        float centerY = height / 2.0f;

        // Background.
        mUI.DrawPanel(
            *window, 0.0f, 0.0f,
            width, height,
            sf::Color(20, 20, 25)
        );

        // Main menu panel.
        mUI.DrawBorderedPanel(
            *window,
            centerX - 400.0f,
            centerY - 280.0f,
            800.0f, 560.0f
        );

        // Game title.
        mUI.DrawCenteredText(
            *window, "Dungeon Puzzle",
            centerX, centerY - 190.0f,
            72
        );

        mUI.DrawCenteredText(
            *window, "by Group 13",
            centerX, centerY - 115.0f,
            28, sf::Color(190, 200, 220)
        );

        // Menu buttons.
        mUI.DrawButton(
            *window, "START GAME",
            centerX, centerY,
            mSelected == 0
        );

        mUI.DrawButton(
            *window, "QUIT",
            centerX, centerY + 90.0f,
            mSelected == 1
        );

        // Navigation instructions.
        mUI.DrawCenteredText(
            *window,
            "W/S or UP/DOWN: Select   |   ENTER: Confirm",
            centerX, centerY + 220.0f,
            24, sf::Color(190, 200, 220)
        );
    }
};

}  // namespace ECSEngine