#pragma once

#include <memory>
#include "ECSEngine.h"
#include "Scene.h"
#include "SystemManager.h"
#include "InputComponent.h"
#include "UIRenderer.h"
#include "MenuAction.h"

namespace ECSEngine {

template <typename... Components>
class VictoryMenuSystem : public System<Components...> {
public:
    VictoryMenuSystem(const std::string& fontPath,
                      EntityID inputID,
                      std::shared_ptr<MenuAction> action)
        : mUI(fontPath),
          mInputID(inputID),
          mAction(action) {}

    const std::string& GetName() const override {
        static const std::string name("VictoryMenuSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*,
                      SceneView<Components...>* scene) override {

        auto& manager = scene->GetEntityManager();

        const auto& input =
            manager.template GetComponent<InputComponent>(mInputID);

        // Navigate between menu options.
        if (KeyPressed(input, sf::Keyboard::Scancode::Up) ||
            KeyPressed(input, sf::Keyboard::Scancode::Down) ||
            KeyPressed(input, sf::Keyboard::Scancode::W) ||
            KeyPressed(input, sf::Keyboard::Scancode::S)) {

            mSelected = (mSelected + 1) % 2;
        }

        // Confirm the selected option.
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
    std::shared_ptr<MenuAction> mAction;

    int mSelected = 0;

    bool KeyPressed(const InputComponent& input,
                    sf::Keyboard::Scancode key) const {

        int index = static_cast<int>(key);

        return input.keydown[index] &&
               !input.lastKeydown[index];
    }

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