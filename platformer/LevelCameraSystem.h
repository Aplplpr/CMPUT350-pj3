#pragma once

#include "Scene.h"
#include "SystemManager.h"
#include "LocationComponent.h"
#include "CollisionComponent.h"
#include "CameraComponent.h"

namespace ECSEngine {

template <typename... Components>
class LevelCameraSystem : public System<Components...> {
public:
    LevelCameraSystem(EntityID playerID, EntityID cameraID,
                      const Rect& mapBounds)
        : mPlayerID(playerID),
          mCameraID(cameraID),
          mMapBounds(mapBounds) {}

    const std::string& GetName() const override {
        static const std::string name("LevelCameraSystem");
        return name;
    }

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

        // Follow the center of the player collider.
        Point2D target = location.loc;

        if (manager.template HasComponent<CollisionComponent>(mPlayerID)) {
            const auto& collision =
                manager.template GetComponent<CollisionComponent>(mPlayerID);

            const auto& box = collision.collisionBox;

            target.x += box.topLeft.x + box.width / 2.0f;
            target.y += box.topLeft.y + box.height / 2.0f;
        }

        // Keep the original world scale.
        auto& camera =
            manager.template GetComponent<CameraComponent>(mCameraID);

        float scale = camera.worldUnitsPerPixel;
        auto windowSize = windowManager.GetLogicalSize();

        float viewWidth = windowSize.x * scale;
        float viewHeight = windowSize.y * scale;

        // Calculate the camera center independently on each axis.
        Point2D desired;
        desired.x = CalculateCameraAxis(
            target.x, mMapBounds.topLeft.x,
            mMapBounds.width, viewWidth
        );

        desired.y = CalculateCameraAxis(
            target.y, mMapBounds.topLeft.y,
            mMapBounds.height, viewHeight
        );

        if (!mStarted) {
            camera.position = desired;
            mStarted = true;
        }
        else {
            camera.position.x += (desired.x - camera.position.x) * camera.speed;
            camera.position.y += (desired.y - camera.position.y) * camera.speed;
        }

        windowManager.SetWorldScale(scale);
        windowManager.SetWorldCenter(camera.position);

        return kContinue;
    }

private:
    EntityID mPlayerID;
    EntityID mCameraID;
    Rect mMapBounds;
    bool mStarted = false;

    float CalculateCameraAxis(float target, float mapStart,
                              float mapSize, float viewSize) {

        // Center maps smaller than the visible area.
        if (mapSize <= viewSize) {
            return mapStart + mapSize / 2.0f;
        }

        // Prevent the camera from moving outside the map.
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