#pragma once

#include "Scene.h"
#include "SystemManager.h"
#include "UIRenderer.h"
#include "ShootingComponent.h"
#include "GoalComponent.h"
#include "ExitComponent.h"

namespace ECSEngine {

template <typename... Components>
class HUDSystem : public System<Components...> {
public:
    HUDSystem(const std::string& fontPath, int levelIndex,
            EntityID playerID, SpriteID ammoSpriteID)
        : mUI(fontPath),
        mLevelIndex(levelIndex),
        mPlayerID(playerID),
        mAmmoSpriteID(ammoSpriteID) {}

    const std::string& GetName() const override {
        static const std::string name("HUDSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*,
                      SceneView<Components...>* scene) override {

        auto& windowManager = scene->GetWindowManager();
        auto window = windowManager.GetWindow();

        auto windowSize = windowManager.GetLogicalSize();

        float width = static_cast<float>(windowSize.x);
        float height = static_cast<float>(windowSize.y);

        // Read the player's current ammo.
        auto& entityManager = scene->GetEntityManager();
        auto& spriteManager = scene->GetSpriteManager();

        if (entityManager.IsValidEntity(mPlayerID) &&
            entityManager.template HasComponent<ShootingComponent>(mPlayerID)) {

            const auto& shooting =
                entityManager.template GetComponent<ShootingComponent>(mPlayerID);

            int ammo = shooting.ammo;

            // Draw ammo panel.
            mUI.DrawBorderedPanel(*window, 16.0f, 16.0f, 160.0f, 64.0f);

            // Draw ammo icon.
            mUI.DrawIcon(
                *window,
                spriteManager.GetSprite(mAmmoSpriteID),
                28.0f, 28.0f,
                40.0f, 40.0f
            );

            // Format the ammo number.
            std::string ammoText = std::to_string(ammo);

            if (ammo < 10 && ammo >= 0) {
                ammoText = "0" + ammoText;
            }

            // Use red text when out of ammo.
            sf::Color ammoColor = sf::Color::White;

            if (ammo == 0) {
                ammoColor = sf::Color(240, 100, 100);
            }

            mUI.DrawText(
                *window, "x " + ammoText,
                80.0f, 28.0f, 36, ammoColor
            );
        }

        // Count the final goal progress.
        int occupiedGoals = 0;
        int totalGoals = 0;

        CountFinalGoals(entityManager, occupiedGoals, totalGoals);

        // Count the number of mechanism doors.
        auto& exits =
            entityManager.template GetComponentStorage<ExitComponent>();

        int doorCount = 0;

        for (const auto& exit : exits.mStorage) {
            if (!exit.finalExit) {
                doorCount++;
            }
        }

        // Level information panel.
        float panelX = width - 256.0f;
        float panelY = 16.0f;
        float panelHeight = 112.0f;

        // Reserve extra space only when doors exist.
        if (doorCount > 0) {
            panelHeight += 16.0f + doorCount * 36.0f;
        }

        mUI.DrawBorderedPanel(*window, panelX, panelY, 240.0f, panelHeight);

        // Draw level number.
        std::string levelNumber = std::to_string(mLevelIndex + 1);

        if (mLevelIndex + 1 < 10) {
            levelNumber = "0" + levelNumber;
        }

        mUI.DrawText(
            *window, "LEVEL " + levelNumber,
            panelX + 12.0f, panelY + 6.0f, 28,
            sf::Color(190, 200, 220)
        );

        // Draw final goal progress.
        std::string goalText =
            "Goals: " + std::to_string(occupiedGoals) +
            " / " + std::to_string(totalGoals);

        sf::Color goalColor = sf::Color::White;

        if (totalGoals > 0 && occupiedGoals == totalGoals) {
            goalColor = sf::Color(120, 210, 150);
        }

        mUI.DrawText(
            *window, goalText,
            panelX + 12.0f, panelY + 42.0f, 28,
            goalColor
        );

        // Draw segmented goal progress bar.
        if (totalGoals > 0) {
            float barWidth = 216.0f;
            float gap = 4.0f;

            float segmentWidth =
                (barWidth - gap * (totalGoals - 1)) / totalGoals;

            for (int i = 0; i < totalGoals; i++) {
                sf::Color segmentColor = sf::Color(65, 70, 80);

                if (i < occupiedGoals) {
                    segmentColor = sf::Color(120, 210, 150);
                }

                mUI.DrawPanel(
                    *window,
                    panelX + 12.0f + i * (segmentWidth + gap),
                    panelY + 90.0f,
                    segmentWidth,
                    8.0f,
                    segmentColor
                );
            }
        }

        // Draw mechanism door status.
        if (doorCount > 0) {

            // Draw a separator below the goal progress.
            mUI.DrawPanel(
                *window,
                panelX + 12.0f,
                panelY + 112.0f,
                216.0f, 2.0f,
                sf::Color(80, 85, 100)
            );

            float doorY = panelY + 124.0f;

            for (const auto& exit : exits.mStorage) {
                // Ignore the final exit.
                if (exit.finalExit) {
                    continue;
                }

                sf::Color doorColor = GetDoorColor(exit.group);

                // Draw a colored indicator.
                mUI.DrawPanel(
                    *window,
                    panelX + 12.0f, doorY + 8.0f,
                    12.0f, 12.0f,
                    doorColor
                );

                // Draw door number.
                std::string doorText =
                    "DOOR " + std::to_string(exit.group);

                mUI.DrawText(
                    *window, doorText,
                    panelX + 34.0f, doorY,
                    24, doorColor
                );

                // Draw current door state.
                std::string statusText = "LOCKED";
                sf::Color statusColor = sf::Color(200, 205, 215);

                if (exit.unlocked) {
                    statusText = "OPEN";
                    statusColor = sf::Color(120, 210, 150);
                }

                mUI.DrawRightAlignedText(
                    *window, statusText,
                    panelX + 228.0f, doorY,
                    24, statusColor
                );

                doorY += 36.0f;
            }
        }

        // Draw controls at the bottom of the screen.
        float controlsHeight = 40.0f;
        float controlsY = height - controlsHeight - 16.0f;

        mUI.DrawBorderedPanel(
            *window,
            16.0f, controlsY,
            width - 32.0f, controlsHeight
        );

        mUI.DrawCenteredText(
            *window,
            "WASD: Move   |   Arrows: Shoot   |   R: Restart",
            width / 2.0f,
            controlsY + controlsHeight / 2.0f,
            24,
            sf::Color(220, 225, 235)
        );

        return kContinue;
    }

private:
    UIRenderer mUI;
    int mLevelIndex;

    EntityID mPlayerID;
    SpriteID mAmmoSpriteID;

    // Count only the goals required by the final exit.
    void CountFinalGoals(EntityManager<Components...>& manager,
                        int& occupied, int& total) {

        occupied = 0;
        total = 0;

        auto& exits =
            manager.template GetComponentStorage<ExitComponent>();

        auto& goals =
            manager.template GetComponentStorage<GoalComponent>();

        // Find the final exit.
        for (const auto& exit : exits.mStorage) {
            if (!exit.finalExit) {
                continue;
            }

            // Count the goals required by this exit.
            for (const auto& goal : goals.mStorage) {
                if (exit.group < 0 || goal.group == exit.group) {
                    total++;

                    if (goal.occupied) {
                        occupied++;
                    }
                }
            }

            return;
        }
    }

    // Return the HUD color for each door group.
    sf::Color GetDoorColor(int group) const {
        if (group == 1) {
            return sf::Color(220, 126, 125);
        }

        if (group == 2) {
            return sf::Color(181, 138, 215);
        }

        return sf::Color::White;
    }
};

}  // namespace ECSEngine