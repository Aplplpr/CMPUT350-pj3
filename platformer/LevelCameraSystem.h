#pragma once

#include "Scene.h"
#include "SystemManager.h"
#include "LocationComponent.h"
#include "CollisionComponent.h"
#include "CameraComponent.h"

namespace ECSEngine {

// Provides smooth camera following with map boundary constraints.
// Centers small maps and follows the player within larger maps.
template <typename... Components>
class LevelCameraSystem : public System<Components...> {
public:
    // playerID and cameraID must refer to entities in the current scene.
    // The player requires LocationComponent, and the camera requires
    // CameraComponent. Both IDs must remain valid while in use.
    // mapBounds is copied and stored in world coordinates.
    LevelCameraSystem(EntityID playerID, EntityID cameraID,
                      const Rect& mapBounds)
        : mPlayerID(playerID),
          mCameraID(cameraID),
          mMapBounds(mapBounds) {}

    // Returns the system name with static lifetime.
    const std::string& GetName() const override {
        static const std::string name("LevelCameraSystem");
        return name;
    }

    // Calculates the desired camera center and smoothly updates its position.
    // Updates CameraComponent and the scene's WindowManager while
    // preserving the existing world scale.
    // Component references are not retained between frames.
    // Returns kContinue regardless of whether the camera is updated.
    tSystemReturn Run(EngineView<Components...>*,
                      SceneView<Components...>* scene) override {

        auto& manager = scene->GetEntityManager();
        auto& windowManager = scene->GetWindowManager();

        if (!manager.IsValidEntity(mPlayerID) ||
            !manager.template HasComponent<LocationComponent>(mPlayerID) ||
            !manager.template HasComponent<CameraComponent>(mCameraID)) {
            return kContinue;
        }

        const auto& location =
            manager.template GetComponent<LocationComponent>(mPlayerID);

        // Follow the center of the player collider rather than the
        // entity's origin. Fall back to its location if no collider exists.
        Point2D target = location.loc;

        if (manager.template HasComponent<CollisionComponent>(mPlayerID)) {
            const auto& collision =
                manager.template GetComponent<CollisionComponent>(mPlayerID);

            const auto& box = collision.collisionBox;

            target.x += box.topLeft.x + box.width / 2.0f;
            target.y += box.topLeft.y + box.height / 2.0f;
        }

        // Preserve the original world scale and convert the logical
        // window dimensions from pixels to world units.
        auto& camera =
            manager.template GetComponent<CameraComponent>(mCameraID);

        float scale = camera.worldUnitsPerPixel;
        auto windowSize = windowManager.GetLogicalSize();

        float viewWidth = windowSize.x * scale;
        float viewHeight = windowSize.y * scale;

        // Calculate camera constraints independently on each axis.
        // This allows a map to remain centered horizontally while
        // supporting vertical scrolling, or vice versa.
        Point2D desired;
        desired.x = CalculateCameraAxis(
            target.x, mMapBounds.topLeft.x,
            mMapBounds.width, viewWidth
        );

        desired.y = CalculateCameraAxis(
            target.y, mMapBounds.topLeft.y,
            mMapBounds.height, viewHeight
        );

        // Initialize the camera directly at its desired position
        // to avoid unwanted movement when entering a new level.
        if (!mStarted) {
            camera.position = desired;
            mStarted = true;
        }
        else {
            // Interpolate toward the desired position each frame.
            // camera.speed controls the fraction of the remaining
            // distance covered during each update.
            camera.position.x += (desired.x - camera.position.x) * camera.speed;
            camera.position.y += (desired.y - camera.position.y) * camera.speed;
        }

        // Apply the camera transform for subsequent world-space rendering.
        windowManager.SetWorldScale(scale);
        windowManager.SetWorldCenter(camera.position);

        return kContinue;
    }

private:
    EntityID mPlayerID;
    EntityID mCameraID;
    Rect mMapBounds;
    bool mStarted = false;

    // Calculates the desired camera center along a single axis.
    // target is the player's desired center coordinate.
    // mapStart and mapSize define the map's extent along that axis.
    // viewSize is the visible extent. All values are in world units.
    // Returns the map center for small maps, or the target clamped
    // to the valid camera range for larger maps.
    float CalculateCameraAxis(float target, float mapStart,
                              float mapSize, float viewSize) {

        // Center maps smaller than the visible area.
        if (mapSize <= viewSize) {
            return mapStart + mapSize / 2.0f;
        }

        // Restrict the camera center so that the visible area
        // does not extend beyond the map boundaries.
        float minCenter = mapStart + viewSize / 2.0f;
        float maxCenter = mapStart + mapSize - viewSize / 2.0f;

        if (target < minCenter) {
            return minCenter;
        }

        if (target > maxCenter) {
            return maxCenter;
        }

        return target;
    }
};

}  // namespace ECSEngine