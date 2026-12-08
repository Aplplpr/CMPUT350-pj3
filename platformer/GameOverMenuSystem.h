#pragma once

#include <memory>
#include "ECSEngine.h"
#include "Scene.h"
#include "SystemManager.h"
#include "InputComponent.h"
#include "UIRenderer.h"
#include "MenuAction.h"

namespace ECSEngine {

// Handles game-over menu navigation and rendering.
// Sends restart or main menu requests to PauseSystem without
// directly modifying or replacing the gameplay scene.
template <typename... Components>
class GameOverMenuSystem : public System<Components...> {
public:
    // fontPath specifies the font owned by the internal UIRenderer.
    // inputID must identify an entity with InputComponent in this scene.
    // levelIndex is the zero-based index of the failed level.
    // action must be a non-null shared pointer shared with PauseSystem.
    GameOverMenuSystem(const std::string& fontPath,
                       EntityID inputID,
                       int levelIndex,
                       std::shared_ptr<MenuAction> action)
        : mUI(fontPath),
          mInputID(inputID),
          mLevelIndex(levelIndex),
          mAction(action) {}

    // Returns the system name with static lifetime.
    const std::string& GetName() const override {
        static const std::string name("GameOverMenuSystem");
        return name;
    }

    // Processes keyboard navigation and renders the game-over menu.
    // Writes the selected request to the shared MenuAction.
    // Returns kExit after confirmation to remove the menu scene.
    // Returns kContinue while the menu remains active.
    tSystemReturn Run(EngineView<Components...>*,
                      SceneView<Components...>* scene) override {

        auto& manager = scene->GetEntityManager();

        const auto& input =
            manager.template GetComponent<InputComponent>(mInputID);

        // Toggle between the two menu options using any navigation key.
        if (KeyPressed(input, sf::Keyboard::Scancode::Up) ||
            KeyPressed(input, sf::Keyboard::Scancode::Down) ||
            KeyPressed(input, sf::Keyboard::Scancode::W) ||
            KeyPressed(input, sf::Keyboard::Scancode::S)) {

            mSelected = (mSelected + 1) % 2;
        }

        // Send the selected action to PauseSystem, which processes
        // the request after this menu scene exits.
        if (KeyPressed(input, sf::Keyboard::Scancode::Enter)) {

            if (mSelected == 0) {
                *mAction = MenuAction::Restart;
            }
            else {
                *mAction = MenuAction::MainMenu;
            }

            return kExit;
        }

        DrawMenu(scene);

        return kContinue;
    }

private:
    UIRenderer mUI;
    EntityID mInputID;
    int mLevelIndex;

    // Shared ownership keeps the action available after the menu exits.
    std::shared_ptr<MenuAction> mAction;

    // Zero-based index of the selected option.
    int mSelected = 0;

    // Returns true only when the specified key is newly pressed.
    // key must be a valid scancode for the input component's key arrays.
    // Does not modify the input state.
    bool KeyPressed(const InputComponent& input,
                    sf::Keyboard::Scancode key) const {

        int index = static_cast<int>(key);

        return input.keydown[index] &&
               !input.lastKeydown[index];
    }

    // Renders the game-over menu using logical window coordinates.
    // Displays the failed level and highlights the selected button.
    // The scene and its window must remain valid during the call.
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

        // Menu panel.
        mUI.DrawBorderedPanel(
            *window,
            centerX - 300.0f,
            centerY - 240.0f,
            600.0f, 480.0f
        );

        // Game Over title.
        mUI.DrawCenteredText(
            *window, "GAME OVER",
            centerX, centerY - 165.0f,
            64, sf::Color(240, 100, 100)
        );

        // Convert the zero-based level index to a player-facing number.
        std::string levelNumber = std::to_string(mLevelIndex + 1);

        if (mLevelIndex + 1 < 10) {
            levelNumber = "0" + levelNumber;
        }

        mUI.DrawCenteredText(
            *window, "LEVEL " + levelNumber,
            centerX, centerY - 95.0f,
            28, sf::Color(190, 200, 220)
        );

        // Menu buttons.
        mUI.DrawButton(
            *window, "RETRY",
            centerX, centerY,
            mSelected == 0
        );

        mUI.DrawButton(
            *window, "MAIN MENU",
            centerX, centerY + 90.0f,
            mSelected == 1
        );

        // Navigation instructions.
        mUI.DrawCenteredText(
            *window,
            "W/S or UP/DOWN: Select | ENTER: Confirm",
            centerX, centerY + 190.0f,
            24, sf::Color(190, 200, 220)
        );
    }
};

}  // namespace ECSEngine