#pragma once

#include "ECSEngine.h"
#include "Scene.h"
#include "SystemManager.h"
#include "InputComponent.h"
#include "UIRenderer.h"

namespace ECSEngine {

template <typename... Components>
class MainMenuSystem : public System<Components...> {
public:
    using SceneFactory = std::shared_ptr<SceneView<Components...>> (*)(
        EngineView<Components...>&, int
    );

    MainMenuSystem(const std::string& fontPath,
                   EntityID inputID,
                   SceneFactory createLevelScene)
        : mUI(fontPath),
          mInputID(inputID),
          mCreateLevelScene(createLevelScene) {}

    const std::string& GetName() const override {
        static const std::string name("MainMenuSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine,
                      SceneView<Components...>* scene) override {

        auto& manager = scene->GetEntityManager();

        const auto& input =
            manager.template GetComponent<InputComponent>(mInputID);

        // Navigate between menu options.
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

            // Start game.
            if (mSelected == 0) {
                auto levelScene = mCreateLevelScene(*engine, 0);

                if (levelScene) {
                    engine->AddScene(levelScene);
                }
            }

            // Quit game.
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

    // Detect a single key press.
    bool KeyPressed(const InputComponent& input,
                    sf::Keyboard::Scancode key) const {

        int index = static_cast<int>(key);

        return input.keydown[index] &&
               !input.lastKeydown[index];
    }

    // Draw the main menu.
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
            *window, "GAME TITLE",
            centerX, centerY - 190.0f,
            72
        );

        mUI.DrawCenteredText(
            *window, "A SHOOTING PUZZLE GAME",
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