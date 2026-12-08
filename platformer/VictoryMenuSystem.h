#pragma once

#include <memory>
#include "ECSEngine.h"
#include "Scene.h"
#include "SystemManager.h"
#include "InputComponent.h"
#include "UIRenderer.h"
#include "MenuAction.h"

namespace ECSEngine {

// Handles victory menu navigation and rendering after all levels
// have been completed. Sends action requests to PauseSystem without
// directly modifying the gameplay scene.
template <typename... Components>
class VictoryMenuSystem : public System<Components...> {
public:
    // fontPath specifies the font owned by the internal UIRenderer.
    // inputID must identify an entity with InputComponent in this scene.
    // action must be a non-null shared pointer shared with PauseSystem.
    VictoryMenuSystem(const std::string& fontPath,
                      EntityID inputID,
                      std::shared_ptr<MenuAction> action)
        : mUI(fontPath),
          mInputID(inputID),
          mAction(action) {}

    // Returns the system name with static lifetime.
    const std::string& GetName() const override {
        static const std::string name("VictoryMenuSystem");
        return name;
    }

    // Processes keyboard navigation and renders the victory menu.
    // Writes a PlayAgain or MainMenu request to the shared MenuAction.
    // Returns kExit after confirmation to remove the victory menu scene.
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

        // Send the selected action to PauseSystem.
        // PlayAgain starts a new game from the first level,
        // while MainMenu returns to the existing main menu scene.
        if (KeyPressed(input, sf::Keyboard::Scancode::Enter)) {

            if (mSelected == 0) {
                *mAction = MenuAction::PlayAgain;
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

    // Shared ownership keeps the action available after the menu exits.
    std::shared_ptr<MenuAction> mAction;

    // Zero-based index of the selected menu option.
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

    // Renders the victory menu using logical window coordinates.
    // Displays the completion message and highlights the selected button.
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

        // Victory menu panel.
        mUI.DrawBorderedPanel(
            *window,
            centerX - 350.0f,
            centerY - 260.0f,
            700.0f, 520.0f
        );

        // Victory title.
        mUI.DrawCenteredText(
            *window, "VICTORY",
            centerX, centerY - 185.0f,
            72, sf::Color(120, 210, 150)
        );

        mUI.DrawCenteredText(
            *window, "ALL LEVELS COMPLETED",
            centerX, centerY - 110.0f,
            32, sf::Color(190, 200, 220)
        );

        mUI.DrawCenteredText(
            *window, "Congratulations!",
            centerX, centerY - 65.0f,
            24
        );

        // Menu buttons.
        mUI.DrawButton(
            *window, "PLAY AGAIN",
            centerX, centerY + 15.0f,
            mSelected == 0
        );

        mUI.DrawButton(
            *window, "MAIN MENU",
            centerX, centerY + 105.0f,
            mSelected == 1
        );

        // Navigation instructions.
        mUI.DrawCenteredText(
            *window,
            "W/S or UP/DOWN: Select | ENTER: Confirm",
            centerX, centerY + 210.0f,
            24, sf::Color(190, 200, 220)
        );
    }
};

}  // namespace ECSEngine