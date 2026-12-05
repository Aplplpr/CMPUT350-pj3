#include <fstream>
#include <sstream>
#include <unordered_map>
#include <memory>
#include <vector>

#include "CameraSystem.h"
#include "CollisionComponent.h"
#include "CollisionLateSystem.h"
#include "CollisionSystem.h"
#include "ECSEngine.h"
#include "EntityManager.h"
#include "GravitySystem.h"
#include "InputComponent.h"
#include "TopDownInputSystem.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "MovementSystem.h"
#include "ScoreComponent.h"
#include "ScoreSystem.h"
#include "SpawnComponent.h"
#include "SpawnSystem.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SpriteSystem.h"
#include "CollisionEvents.h"
#include "CollisionEventSystem.h"

#include "ShootingComponent.h"
#include "BulletComponent.h"
#include "ShootingSystem.h"
#include "BulletSystem.h"
#include "CrateComponent.h"
#include "GoalComponent.h"
#include "ExitComponent.h"
#include "GoalSystem.h"
#include "LevelResetSystem.h"
#include "HealthComponent.h"
#include "EnemyComponent.h"
#include "SupplyComponent.h"
#include "PickupComponent.h"
#include "DestructibleComponent.h"
#include "EnemySystem.h"
#include "ContactDamageSystem.h"
#include "HealthSystem.h"
#include "PickupSystem.h"

std::string gResourcePath = "../assets/";
#define COMPONENTS \
    ECSEngine::LocationComponent, ECSEngine::MovementComponent, \
    ECSEngine::CollisionComponent, ECSEngine::SpriteComponent, \
    ECSEngine::SpawnComponent, ECSEngine::CameraComponent, \
    ECSEngine::CameraFollower, ECSEngine::InputComponent, \
    ECSEngine::GravityComponent, ECSEngine::CameraShake, \
    ECSEngine::ScoreComponent, ECSEngine::RespawnComponent, \
    ECSEngine::ShootingComponent, ECSEngine::BulletComponent, \
    ECSEngine::CrateComponent, \
    ECSEngine::GoalComponent, ECSEngine::ExitComponent, \
    ECSEngine::HealthComponent, ECSEngine::EnemyComponent, \
    ECSEngine::SupplyComponent, ECSEngine::PickupComponent, \
    ECSEngine::DestructibleComponent
using Engine = ECSEngine::ECSEngine<COMPONENTS>;
using Scene = ECSEngine::SceneView<COMPONENTS>;
struct TileInfo {
    std::string texturePath;
    ECSEngine::Rect sourceRect;
    ECSEngine::Rect collisionRect;
};

// Create an enemy or a destructible supply box.
void CreateDestructible(Scene& scene,
                        const ECSEngine::Point2D& position,
                        ECSEngine::SpriteID spriteID,
                        float width, float height,
                        bool isEnemy) {

    auto& entityManager = scene.GetEntityManager();

    ECSEngine::EntityID id = entityManager.CreateEntity(
        isEnemy ? "Enemy" : "Supply"
    );

    // Initial position
    ECSEngine::LocationComponent location;
    location.loc = position;
    entityManager.AddComponent(id, location);

    ECSEngine::RespawnComponent respawn;
    respawn.loc = position;
    entityManager.AddComponent(id, respawn);

    // Sprite
    ECSEngine::SpriteComponent sprite;
    sprite.textureID = spriteID;
    sprite.bounds = {{0.0f, 0.0f}, width, height};
    sprite.worldSpace = true;
    sprite.animated = false;
    sprite.layer = isEnemy ? 10 : 1;

    entityManager.AddComponent(id, sprite);

    // Collision
    ECSEngine::CollisionComponent collision;

    if (isEnemy) {
        collision.kind = ECSEngine::CollisionKind::Other;
        collision.staticEntity = false;
        collision.collisionBox = {
            {8.0f, 8.0f}, width - 16.0f, height - 16.0f
        };
    }
    else {
        collision.kind = ECSEngine::CollisionKind::Terrain;
        collision.staticEntity = true;
        collision.collisionBox = {
            {0.0f, 0.0f}, width, height
        };
    }

    entityManager.AddComponent(id, collision);

    // Health
    ECSEngine::HealthComponent health;
    health.maxHealth = isEnemy ? 2 : 1;
    health.health = health.maxHealth;

    entityManager.AddComponent(id, health);

    // Save components for level reset.
    ECSEngine::DestructibleComponent destructible;
    destructible.originalSprite = sprite;
    destructible.originalCollision = collision;

    entityManager.AddComponent(id, destructible);

    if (isEnemy) {
        ECSEngine::MovementComponent movement;
        movement.velocity = ECSEngine::Point2D(0.0f, 0.0f);
        entityManager.AddComponent(id, movement);

        ECSEngine::EnemyComponent enemy;
        entityManager.AddComponent(id, enemy);
    }
    else {
        ECSEngine::SupplyComponent supply;
        entityManager.AddComponent(id, supply);
    }
}

void LoadMap(Scene& scene, const std::string& path, const std::string& file, ECSEngine::Rect& mapBounds)  {    
    std::ifstream mapFile(path + file);


    if (!mapFile.is_open()) {
        std::cerr << "Failed to open map: " << path + file << "\n";
        return;
    }

    std::string word;
    int dictionaryType;

    if (!(mapFile >> word >> dictionaryType) || word != "dictionary" || (dictionaryType != 1 && dictionaryType != 2)){
        std::cerr << "Invalid map dictionary\n";
        return;
    }

    std::unordered_map<char, TileInfo> dictionary;

    while (mapFile >> word) {
        if (word == "map") break;

        char symbol = word[0];
        TileInfo tile{};

        mapFile >> tile.texturePath;
        mapFile >> tile.sourceRect.topLeft.x >> tile.sourceRect.topLeft.y;
        mapFile >> tile.sourceRect.width >> tile.sourceRect.height;

        if (dictionaryType == 2) {
            mapFile >> tile.collisionRect.topLeft.x >> tile.collisionRect.topLeft.y;
            mapFile >> tile.collisionRect.width >> tile.collisionRect.height;
        }

        dictionary[symbol] = tile;
    }

    // Read map origin, tile dimensions, and grid size
    float originX, originY;
    float tileWidth, tileHeight;
    int gridWidth, gridHeight;
    std::string label;

    mapFile >> label >> originX >> originY;
    if (label != "origin") {
        std::cerr << "Invalid map origin\n";
        return;
    }

    mapFile >> label >> tileWidth >> tileHeight;
    if (label != "tile") {
        std::cerr << "Invalid tile size\n";
        return;
    }

    mapFile >> label >> gridWidth >> gridHeight;
    if (label != "size") {
        std::cerr << "Invalid map size\n";
        return;
    }

    if (!mapFile || gridWidth <= 0 || gridHeight <= 0 ||
        tileWidth <= 0 || tileHeight <= 0) {
        std::cerr << "Invalid map dimensions\n";
        return;
    }

    mapBounds = {
        {originX, originY},
        gridWidth * tileWidth,
        gridHeight * tileHeight
    };

    auto& entityManager = scene.GetEntityManager();
    auto& spriteManager = scene.GetSpriteManager();
    std::vector<ECSEngine::Point2D> cratePositions;

    std::vector<ECSEngine::Point2D> enemyPositions;
    std::vector<ECSEngine::Point2D> supplyPositions;

    // Read and create each tile
    for (int row = 0; row < gridHeight; row++) {
        std::string line;
        if (!(mapFile >> line) || line.size() != (size_t)gridWidth) {
            std::cerr << "Invalid map row: " << row << "\n";
            return;
        }

        for (int col = 0; col < gridWidth; col++) {
            char symbol = line[col];

            if (symbol == '.') continue;

            // Save entity positions and create floor tiles underneath them.
            ECSEngine::Point2D tilePosition(
                originX + col * tileWidth,
                originY + row * tileHeight
            );

            if (symbol == 'C') {
                cratePositions.push_back(tilePosition);
                symbol = 'F';
            }
            else if (symbol == 'N') {
                enemyPositions.push_back(tilePosition);
                symbol = 'F';
            }
            else if (symbol == 'S') {
                supplyPositions.push_back(tilePosition);
                symbol = 'F';
            }

            auto it = dictionary.find(symbol);
            if (it == dictionary.end()) {
                std::cerr << "Unknown tile: " << symbol << "\n";
                return;
            }

            TileInfo& tile = it->second;

            std::string entityName = "Floor";

            if (symbol == '#') {
                entityName = "Wall";
            }
            else if (symbol == 'G') {
                entityName = "Goal";
            }
            else if (symbol == 'E') {
                entityName = "Exit";
            }

            ECSEngine::EntityID id = entityManager.CreateEntity(entityName);

            ECSEngine::LocationComponent location;
            location.loc = ECSEngine::Point2D(
                originX + col * tileWidth,
                originY + row * tileHeight
            );
            entityManager.AddComponent(id, location);

            ECSEngine::SpriteComponent sprite;
            sprite.textureID = spriteManager.RegisterTexture(
                path + tile.texturePath, tile.sourceRect
            );
            sprite.bounds = {{0, 0}, tileWidth, tileHeight};
            sprite.worldSpace = true;
            sprite.layer = (symbol == '#') ? 1 : 0;
            sprite.parallaxFactor = 1.0f;
            entityManager.AddComponent(id, sprite);

            // Goal tiles are non-solid.
            if (symbol == 'G') {
                ECSEngine::GoalComponent goal;
                entityManager.AddComponent(id, goal);
            }

            // Exits start locked.
            if (symbol == 'E') {
                ECSEngine::ExitComponent exit;

                exit.lockedSpriteID = sprite.textureID;

                exit.unlockedSpriteID = spriteManager.RegisterTexture(
                    path + "spritesheet-tiles-default.png",
                    {{640.0f, 768.0f}, 64.0f, 64.0f}
                );

                exit.collisionBox = tile.collisionRect;

                entityManager.AddComponent(id, exit);
            }

            // Only solid tiles need collision components.
            if (dictionaryType == 2 &&
                tile.collisionRect.width > 0 &&
                tile.collisionRect.height > 0) {

                ECSEngine::CollisionComponent collision;
                collision.kind = ECSEngine::CollisionKind::Terrain;
                collision.staticEntity = true;
                collision.collisionBox = tile.collisionRect;
                entityManager.AddComponent(id, collision);
            }
        }
    }

    // Create crates after all floor and wall sprites.
    if (!cratePositions.empty()) {
        auto it = dictionary.find('C');

        if (it == dictionary.end()) {
            std::cerr << "Missing crate tile definition\n";
            return;
        }

        TileInfo& tile = it->second;

        ECSEngine::SpriteID crateSpriteID = spriteManager.RegisterTexture(
            path + tile.texturePath, tile.sourceRect
        );

        for (const auto& position : cratePositions) {
            ECSEngine::EntityID id = entityManager.CreateEntity("Crate");

            ECSEngine::LocationComponent location;
            location.loc = position;
            entityManager.AddComponent(id, location);

            // Save the initial crate position for level reset.
            ECSEngine::RespawnComponent respawn;
            respawn.loc = position;
            entityManager.AddComponent(id, respawn);

            ECSEngine::SpriteComponent sprite;
            sprite.textureID = crateSpriteID;
            sprite.bounds = {{0.0f, 0.0f}, tileWidth, tileHeight};
            sprite.worldSpace = true;
            sprite.layer = 1;
            entityManager.AddComponent(id, sprite);

            ECSEngine::CollisionComponent collision;
            collision.kind = ECSEngine::CollisionKind::Terrain;
            collision.staticEntity = true;
            collision.collisionBox = tile.collisionRect;
            entityManager.AddComponent(id, collision);

            ECSEngine::CrateComponent crate;
            crate.tileWidth = tileWidth;
            crate.tileHeight = tileHeight;
            entityManager.AddComponent(id, crate);
        }
    }

    // Create enemies after loading all map tiles.
    if (!enemyPositions.empty()) {
        ECSEngine::SpriteID enemySpriteID = spriteManager.RegisterTexture(
            path + "spritesheet-enemies-default.png",
            {{0.0f, 64.0f}, 64.0f, 64.0f}
        );

        for (const auto& position : enemyPositions) {
            CreateDestructible(
                scene, position, enemySpriteID,
                tileWidth, tileHeight, true
            );
        }
    }

    // Create destructible supply boxes.
    if (!supplyPositions.empty()) {
        ECSEngine::SpriteID supplySpriteID = spriteManager.RegisterTexture(
            path + "spritesheet-tiles-default.png",
            {{0.0f, 128.0f}, 64.0f, 64.0f}
        );

        for (const auto& position : supplyPositions) {
            CreateDestructible(
                scene, position, supplySpriteID,
                tileWidth, tileHeight, false
            );
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc >= 3 && argv[1] == std::string("-path")) {
        gResourcePath = argv[2];
    }
    std::cout << "Usage: " << argv[0] << " [-path resource_path]\n";
    std::cout << "Using resource path: " << gResourcePath << "\n";

    // Engine test code
    Engine engine(1024, 768, "Test Engine");
    auto scene = engine.MakeScene();
    engine.AddScene(scene);
    // Load sounds

    // Load maps

    // Load the collision test room.
    ECSEngine::Rect mapBounds{};
    LoadMap(*scene, gResourcePath, "test.map", mapBounds);

    // Place player
    auto& entityManager = scene->GetEntityManager();
    auto& spriteManager = scene->GetSpriteManager();

    ECSEngine::EntityID playerID = entityManager.CreateEntity("Player");

    ECSEngine::LocationComponent playerLocation;
    playerLocation.loc = ECSEngine::Point2D(480.0f, 352.0f);
    entityManager.AddComponent(playerID, playerLocation);

    // Save the initial player position.
    ECSEngine::RespawnComponent playerRespawn;
    playerRespawn.loc = playerLocation.loc;
    entityManager.AddComponent(playerID, playerRespawn);

    ECSEngine::MovementComponent playerMovement;
    playerMovement.velocity = ECSEngine::Point2D(0.0f, 0.0f);
    entityManager.AddComponent(playerID, playerMovement);

    ECSEngine::CollisionComponent playerCollision;
    playerCollision.kind = ECSEngine::CollisionKind::Player;
    playerCollision.staticEntity = false;
    playerCollision.collisionBox = {{8.0f, 8.0f}, 48.0f, 48.0f};
    entityManager.AddComponent(playerID, playerCollision);

    // Player Sprites
    ECSEngine::SpriteComponent playerSprite;

    std::string characterSheet =
        gResourcePath + "spritesheet-characters-default.png";

    // Register animation sprites
    playerSprite.idleSpriteID = spriteManager.RegisterTexture(
        characterSheet, {{0.0f, 0.0f}, 128.0f, 128.0f}
    );

    playerSprite.walkSpriteID1 = spriteManager.RegisterTexture(
        characterSheet, {{0.0f, 128.0f}, 128.0f, 128.0f}
    );

    playerSprite.walkSpriteID2 = spriteManager.RegisterTexture(
        characterSheet, {{0.0f, 384.0f}, 128.0f, 128.0f}
    );

    playerSprite.jumpSpriteID = spriteManager.RegisterTexture(
        characterSheet, {{0.0f, 256.0f}, 128.0f, 128.0f}
    );

    // Initialize player sprite
    playerSprite.textureID = playerSprite.idleSpriteID;
    playerSprite.bounds = {{0.0f, 0.0f}, 64.0f, 64.0f};
    playerSprite.worldSpace = true;
    playerSprite.animated = true;
    playerSprite.topDownAnimation = true;
    playerSprite.layer = 10;
    entityManager.AddComponent(playerID, playerSprite);


    ECSEngine::InputComponent playerInput(playerID);
    entityManager.AddComponent(playerID, playerInput);

    // Initialize player shooting and ammo
    ECSEngine::ShootingComponent playerShooting;
    entityManager.AddComponent(playerID, playerShooting);

    // Initialize player health.
    ECSEngine::HealthComponent playerHealth;
    playerHealth.maxHealth = 3;
    playerHealth.health = playerHealth.maxHealth;

    entityManager.AddComponent(playerID, playerHealth);

    // Register temporary bullet sprite
    ECSEngine::SpriteID bulletSpriteID = spriteManager.RegisterTexture(
        gResourcePath + "spritesheet-tiles-default.png",
        {{640.0f, 320.0f}, 64.0f, 64.0f}
    );

    // Register temporary ammo pickup sprite.
    ECSEngine::SpriteID pickupSpriteID = spriteManager.RegisterTexture(
        gResourcePath + "spritesheet-tiles-default.png",
        {{640.0f, 320.0f}, 64.0f, 64.0f}
    );

    // Add gameplay systems
    auto& sm = scene->GetSystemManager();

    sm.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());

    sm.AddSystem(std::make_unique<ECSEngine::TopDownInputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::EnemySystem<COMPONENTS>>());

    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ContactDamageSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>());

    sm.AddSystem(std::make_unique<ECSEngine::ShootingSystem<COMPONENTS>>(bulletSpriteID));
    sm.AddSystem(std::make_unique<ECSEngine::BulletSystem<COMPONENTS>>(mapBounds));

    sm.AddSystem(std::make_unique<ECSEngine::HealthSystem<COMPONENTS>>(pickupSpriteID));
    sm.AddSystem(std::make_unique<ECSEngine::PickupSystem<COMPONENTS>>());

    sm.AddSystem(std::make_unique<ECSEngine::LevelResetSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::GoalSystem<COMPONENTS>>());

    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());

    engine.Run();
    return 0;
}
