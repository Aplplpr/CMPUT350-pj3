#pragma once

#include <memory>
#include "ECSEngine.h"
#include "Scene.h"
#include "SystemManager.h"
#include "InputComponent.h"
#include "UIRenderer.h"
#include "MenuAction.h"

namespace ECSEngine {

// Handles pause menu navigation and rendering.
// Communicates the selected action to PauseSystem through shared state
// without directly modifying the underlying gameplay scene.
template <typename... Components>
class PauseMenuSystem : public System<Components...> {
public:
    // fontPath specifies the font owned by the internal UIRenderer.
    // inputID must identify an entity with InputComponent in this scene.
    // action must be a non-null shared pointer shared with PauseSystem.
    PauseMenuSystem(const std::string& fontPath,
                    EntityID inputID,
                    std::shared_ptr<MenuAction> action)
        : mUI(fontPath),
          mInputID(inputID),
          mAction(action) {}

    // Returns the system name with static lifetime.
    const std::string& GetName() const override {
        static const std::string name("PauseMenuSystem");
        return name;
    }

    // Processes keyboard navigation and renders the pause menu.
    // Writes the selected request to the shared MenuAction.
    // Returns kExit after confirmation to remove the pause menu scene.
    // Returns kContinue while the menu remains active.
    tSystemReturn Run(EngineView<Components...>*,
                      SceneView<Components...>* scene) override {

        auto& manager = scene->GetEntityManager();

        const auto& input =
            manager.template GetComponent<InputComponent>(mInputID);

        // Escape provides a shortcut to resume gameplay.
        if (KeyPressed(input, sf::Keyboard::Scancode::Escape)) {
            *mAction = MenuAction::Resume;
            return kExit;
        }

        // Move the selection upward with wraparound.
        if (KeyPressed(input, sf::Keyboard::Scancode::Up) ||
            KeyPressed(input, sf::Keyboard::Scancode::W)) {

            mSelected = (mSelected + 2) % 3;
        }

        // Move the selection downward with wraparound.
        if (KeyPressed(input, sf::Keyboard::Scancode::Down) ||
            KeyPressed(input, sf::Keyboard::Scancode::S)) {

            mSelected = (mSelected + 1) % 3;
        }

        // Convert the selected option into a shared action request.
        // PauseSystem processes the request after this scene exits.
        if (KeyPressed(input, sf::Keyboard::Scancode::Enter)) {

            if (mSelected == 0) {
                *mAction = MenuAction::Resume;
            }
            else if (mSelected == 1) {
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

    // Shared ownership keeps the action available after the menu exits.
    std::shared_ptr<MenuAction> mAction;

    // Zero-based index of the currently selected menu option.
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

    // Renders the pause menu using logical window coordinates.
    // Highlights the selected button without processing input.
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

        // Pause menu panel.
        mUI.DrawBorderedPanel(
            *window,
            centerX - 300.0f,
            centerY - 260.0f,
            600.0f, 520.0f
        );

        mUI.DrawCenteredText(
            *window, "PAUSED",
            centerX, centerY - 180.0f,
            64
        );

        mUI.DrawButton(
            *window, "RESUME",
            centerX, centerY - 65.0f,
            mSelected == 0
        );

        mUI.DrawButton(
            *window, "RESTART LEVEL",
            centerX, centerY + 25.0f,
            mSelected == 1
        );

        mUI.DrawButton(
            *window, "MAIN MENU",
            centerX, centerY + 115.0f,
            mSelected == 2
        );

        mUI.DrawCenteredText(
            *window,
            "W/S or UP/DOWN: Select | ENTER: Confirm",
            centerX, centerY + 190.0f,
            24, sf::Color(190, 200, 220)
        );

        mUI.DrawCenteredText(
            *window,
            "ESC: Resume",
            centerX, centerY + 225.0f,
            24, sf::Color(190, 200, 220)
        );
    }
};

}  // namespace ECSEngine