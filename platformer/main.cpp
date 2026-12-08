#include <fstream>
#include <sstream>
#include <unordered_map>
#include <memory>
#include <vector>
#include <cstdlib>
#include <ctime>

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
#include "LevelTransitionSystem.h"
#include "LevelCameraSystem.h"
#include "HUDSystem.h"
#include "MainMenuSystem.h"
#include "MenuAction.h"
#include "PauseSystem.h"
#include "PauseMenuSystem.h"
#include "GameOverMenuSystem.h"
#include "VictoryMenuSystem.h"
#include "FootstepSystem.h"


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

// Configuration for each level.
struct LevelInfo {
    std::string mapFile;
    ECSEngine::Point2D playerSpawn;
    int initialAmmo;
    std::string hint;
};

// All playable levels in progression order.
const std::vector<LevelInfo> levels = {
    {"level01.map", {128.0f, 384.0f}, 8, "Move around the wall to change shooting direction. Supplies give extra ammo."},
    {"level02.map", {128.0f, 576.0f}, 24, "Fill the deepest storage target first. Keep the shared entrance clear."},
    {"level03.map", {128.0f, 448.0f}, 28, "Break the supply box blocking the tunnel, clear the enemy, then transport both crates."},
    {"level04.map", {128.0f, 640.0f}, 30, "Red targets open permanent doors. Take back the opening crate for the green targets."},
    {"level05.map", {128.0f, 640.0f}, 62, "Red opens the first door; purple opens the return route. Recover both crates for green targets."}
};

// Select a random floor texture with weighted probabilities.
std::string GetRandomFloorTexture() {
    int roll = std::rand() % 100;

    // 65%: plain floor.
    if (roll < 65) {
        return "environment/Tile_39.png";
    }

    // 25%: patterned floor.
    if (roll < 90) {
        std::vector<std::string> patterns = {
            "environment/Tile_34.png",
            "environment/Tile_35.png"
        };

        return patterns[std::rand() % patterns.size()];
    }

    // 10%: damaged floor.
    std::vector<std::string> damaged = {
        "environment/Tile_21.png",
        "environment/Tile_22.png",
        "environment/Tile_36.png",
        "environment/Tile_46.png",
        "environment/Tile_47.png"
    };

    return damaged[std::rand() % damaged.size()];
}

// Check whether a map symbol represents a wall.
bool IsWall(char symbol) {
    return symbol == '#' ||
           symbol == 'T' ||
           symbol == 'B' ||
           symbol == 'L' ||
           symbol == 'R' ||
           symbol == '1' ||
           symbol == '2' ||
           symbol == '3' ||
           symbol == '4';
}

// Randomize straight wall textures while preserving orientation.
std::string GetRandomWallTexture(char symbol) {
    std::vector<std::string> textures;

    if (symbol == 'T') {
        textures = {
            "environment/Tile_04.png",
            "environment/Tile_05.png",
            "environment/Tile_06.png"
        };
    }
    else if (symbol == 'B') {
        textures = {
            "environment/Tile_58.png",
            "environment/Tile_59.png",
            "environment/Tile_60.png"
        };
    }
    else if (symbol == 'L') {
        textures = {
            "environment/Tile_19.png",
            "environment/Tile_33.png",
            "environment/Tile_44.png"
        };
    }
    else if (symbol == 'R') {
        textures = {
            "environment/Tile_23.png",
            "environment/Tile_37.png",
            "environment/Tile_48.png"
        };
    }

    if (textures.empty()) {
        return "";
    }

    // Prefer the standard wall texture.
    int roll = std::rand() % 100;

    if (roll < 60) {
        return textures[0];
    }
    else if (roll < 85) {
        return textures[1];
    }
    else {
        return textures[2];
    }
}

// Register animation frames for one facing direction.
void RegisterDirectionAnimation(
    ECSEngine::SpriteManager& spriteManager,
    const std::string& texturePath,
    ECSEngine::DirectionAnimation& animation,
    int directionRow,
    bool hasAttack) {

    // Register one static standing frame.
    animation.idle = spriteManager.RegisterTexture(
        texturePath,
        {{0.0f, directionRow * 32.0f}, 32.0f, 32.0f}
    );

    // Register six walking frames.
    for (int i = 0; i < 6; i++) {
        animation.walk.push_back(
            spriteManager.RegisterTexture(
                texturePath,
                {{i * 32.0f, (directionRow + 6) * 32.0f},
                 32.0f, 32.0f}
            )
        );
    }

    // Register eight death frames.
    for (int i = 0; i < 8; i++) {
        animation.death.push_back(
            spriteManager.RegisterTexture(
                texturePath,
                {{i * 32.0f, (directionRow + 9) * 32.0f},
                 32.0f, 32.0f}
            )
        );
    }

    // Only the player needs attack animation.
    if (hasAttack) {
        for (int i = 0; i < 4; i++) {
            animation.attack.push_back(
                spriteManager.RegisterTexture(
                    texturePath,
                    {{i * 32.0f, (directionRow + 12) * 32.0f},
                     32.0f, 32.0f}
                )
            );
        }
    }
}

// Initialize directional animation for a character.
void RegisterCharacterAnimation(
    ECSEngine::SpriteManager& spriteManager,
    ECSEngine::SpriteComponent& sprite,
    const std::string& texturePath,
    bool hasAttack) {

    RegisterDirectionAnimation(
        spriteManager, texturePath,
        sprite.downAnimation, 0, hasAttack
    );

    RegisterDirectionAnimation(
        spriteManager, texturePath,
        sprite.upAnimation, 1, hasAttack
    );

    RegisterDirectionAnimation(
        spriteManager, texturePath,
        sprite.sideAnimation, 2, hasAttack
    );

    sprite.directionalAnimation = true;

    // Disable the legacy animation system.
    sprite.animated = false;

    sprite.facing = ECSEngine::FacingDirection::Down;
    sprite.animationState = ECSEngine::AnimationState::Idle;

    sprite.animationFrame = 0;
    sprite.frameTimer = 0;
    sprite.animationFinished = false;
    sprite.flipX = false;

    sprite.textureID = sprite.downAnimation.idle;
}

// Create an enemy or a destructible supply box.
void CreateDestructible(Scene& scene,
                        const ECSEngine::Point2D& position,
                        ECSEngine::SpriteID spriteID,
                        float width, float height,
                        bool isEnemy,
                        const std::string& path) {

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
    sprite.worldSpace = true;

    if (isEnemy) {
        auto& spriteManager = scene.GetSpriteManager();

        RegisterCharacterAnimation(
            spriteManager,
            sprite,
            path + "enemy/enemyGoblin.png",
            false
        );

        sprite.bounds = {
            {-32.0f, -24.0f}, 128.0f, 128.0f
        };

        sprite.layer = 10;
        sprite.walkFrameDuration = 6;
        sprite.deathFrameDuration = 6;
    }
    else {
        sprite.bounds = {{6.0f, 4.0f}, 52.0f, 56.0f};
        sprite.animated = false;
        sprite.layer = 1;
    }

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
            int goalGroup = 0;
            int exitGroup = -1;
            bool finalExit = true;

            if (symbol >= 'a' && symbol <= 'c') {
                goalGroup = symbol - 'a' + 1;
                symbol = 'G';
            }
            else if (symbol == 'd' || symbol == 'h') {
                exitGroup = symbol == 'd' ? 1 : 2;
                finalExit = false;
                symbol = 'E';
            }
            else if (symbol == 'X') {
                exitGroup = 3;
                symbol = 'E';
            }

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

            if (IsWall(symbol)) {
                entityName = "Wall";
            }
            else if (symbol == 'G') {
                entityName = "Goal";
            }
            else if (symbol == 'E') {
                entityName = finalExit ? "Exit" : "Door";
            }

            ECSEngine::EntityID id = entityManager.CreateEntity(entityName);

            ECSEngine::LocationComponent location;
            location.loc = ECSEngine::Point2D(
                originX + col * tileWidth,
                originY + row * tileHeight
            );
            entityManager.AddComponent(id, location);

            ECSEngine::SpriteComponent sprite;

            // Randomized floor textures.
            if (symbol == 'F') {
                sprite.textureID = spriteManager.RegisterTexture(
                    path + GetRandomFloorTexture(),
                    {{0.0f, 0.0f}, 16.0f, 16.0f}
                );
            }

            else if (symbol == 'G' && goalGroup > 0) {
                ECSEngine::Rect source = tile.sourceRect;
                source.topLeft.x = goalGroup == 1 ? 18.0f : goalGroup == 2 ? 36.0f : 72.0f;
                sprite.textureID = spriteManager.RegisterTexture(path + tile.texturePath, source);
            }

            // Randomized straight wall textures.
            else if (symbol == 'T' || symbol == 'B' ||
                    symbol == 'L' || symbol == 'R') {

                sprite.textureID = spriteManager.RegisterTexture(
                    path + GetRandomWallTexture(symbol),
                    {{0.0f, 0.0f}, 16.0f, 16.0f}
                );
            }

            // Fixed textures for corners and other tiles.
            else {
                sprite.textureID = spriteManager.RegisterTexture(
                    path + tile.texturePath, tile.sourceRect
                );
            }

            sprite.bounds = {{0, 0}, tileWidth, tileHeight};
            sprite.worldSpace = true;
            
            sprite.layer = IsWall(symbol) ? 1 : 0;
            sprite.parallaxFactor = 1.0f;

            entityManager.AddComponent(id, sprite);

            // Goal tiles are non-solid.
            if (symbol == 'G') {
                ECSEngine::GoalComponent goal;
                goal.group = goalGroup;
                entityManager.AddComponent(id, goal);
            }

            // Exits start locked.
            if (symbol == 'E') {
                ECSEngine::ExitComponent exit;
                exit.finalExit = finalExit;
                exit.group = exitGroup;

                exit.lockedSpriteID = sprite.textureID;

                exit.unlockedSpriteID = spriteManager.RegisterTexture(
                    path + "environment/ButtonsMap.png",
                    {{90.0f, 18.0f}, 16.0f, 16.0f}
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
            sprite.bounds = {{6.0f, 2.0f}, 52.0f, 60.0f};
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
            path + "enemy/enemyGoblin.png",
            {{0.0f, 0.0f}, 32.0f, 32.0f}
        );

        for (const auto& position : enemyPositions) {
            CreateDestructible(
                scene, position, enemySpriteID,
                tileWidth, tileHeight, true, path
            );
        }
    }

    // Create destructible supply boxes.
    if (!supplyPositions.empty()) {
        ECSEngine::SpriteID supplySpriteID = spriteManager.RegisterTexture(
            path + "environment/lootBox.png",
            {{0.0f, 0.0f}, 13.0f, 14.0f}
        );

        for (const auto& position : supplyPositions) {
            CreateDestructible(
                scene, position, supplySpriteID,
                tileWidth, tileHeight, false, path
            );
        }
    }
}

// Forward declaration for the pause scene factory.
std::shared_ptr<Scene> CreatePauseScene(
    ECSEngine::EngineView<COMPONENTS>& engine,
    std::shared_ptr<ECSEngine::MenuAction> action
);

// Create the Game Over menu scene.
std::shared_ptr<Scene> CreateGameOverScene(
    ECSEngine::EngineView<COMPONENTS>& engine,
    int levelIndex,
    std::shared_ptr<ECSEngine::MenuAction> action) {

    auto scene = engine.MakeScene();

    auto& entityManager = scene->GetEntityManager();

    // Create a menu input entity.
    ECSEngine::EntityID inputID =
        entityManager.CreateEntity("GameOverMenuInput");

    ECSEngine::InputComponent menuInput(inputID);
    entityManager.AddComponent(inputID, menuInput);

    // Register Game Over menu system.
    auto& sm = scene->GetSystemManager();

    sm.AddSystem(
        std::make_unique<ECSEngine::GameOverMenuSystem<COMPONENTS>>(
            gResourcePath + "Merchant Copy.ttf",
            inputID,
            levelIndex,
            action
        )
    );

    return scene;
}

// Create the victory menu scene.
std::shared_ptr<Scene> CreateVictoryScene(
    ECSEngine::EngineView<COMPONENTS>& engine,
    std::shared_ptr<ECSEngine::MenuAction> action) {

    auto scene = engine.MakeScene();

    auto& entityManager = scene->GetEntityManager();

    // Create a menu input entity.
    ECSEngine::EntityID inputID =
        entityManager.CreateEntity("VictoryMenuInput");

    ECSEngine::InputComponent menuInput(inputID);
    entityManager.AddComponent(inputID, menuInput);

    // Register victory menu system.
    auto& sm = scene->GetSystemManager();

    sm.AddSystem(
        std::make_unique<ECSEngine::VictoryMenuSystem<COMPONENTS>>(
            gResourcePath + "Merchant Copy.ttf",
            inputID,
            action
        )
    );

    return scene;
}

// Create a gameplay scene using the selected level configuration.
std::shared_ptr<Scene> CreateLevelScene(
    ECSEngine::EngineView<COMPONENTS>& engine,
    int levelIndex) {

    // Validate the level index.
    if (levelIndex < 0 ||
        levelIndex >= static_cast<int>(levels.size())) {
        std::cerr << "Invalid level index: " << levelIndex << "\n";
        return nullptr;
    }

    const LevelInfo& level = levels[levelIndex];

    auto scene = engine.MakeScene();
    auto& soundManager = scene->GetSoundManager();
    const std::pair<const char*, float> sounds[] = {
        {"shoot", 25.f}, {"crate_push_alt", 40.f}, {"crate_break", 45.f},
        {"hit", 45.f}, {"death", 50.f}, {"enemy_down", 45.f},
        {"door_open", 40.f}, {"door_unlock", 40.f}, {"ammo_pickup", 40.f},
        {"goal", 35.f}, {"empty", 25.f}, {"menu_confirm", 35.f},
        {"win_short", 50.f}, {"win_jingle_alt", 55.f},
        {"footstep_1", 12.f}, {"footstep_2", 12.f}
    };
    for (const auto& sound : sounds) {
        soundManager.RegisterSound(gResourcePath + "audio/" + sound.first + ".ogg", sound.first);
        soundManager.GetSound(sound.first).setVolume(sound.second);
    }

    std::cout << "Loading Level " << levelIndex + 1 << "\n";

    // Load the selected level.
    ECSEngine::Rect mapBounds{};
    LoadMap(*scene, gResourcePath, level.mapFile, mapBounds);

    // Check whether the map was loaded.
    if (mapBounds.width <= 0.0f || mapBounds.height <= 0.0f) {
        std::cerr << "Failed to load level: " << level.mapFile << "\n";
        return nullptr;
    }

    // Place player.
    auto& entityManager = scene->GetEntityManager();
    auto& spriteManager = scene->GetSpriteManager();

    ECSEngine::EntityID playerID = entityManager.CreateEntity("Player");

    ECSEngine::LocationComponent playerLocation;
    playerLocation.loc = level.playerSpawn;
    entityManager.AddComponent(playerID, playerLocation);

    // Save the initial player position.
    ECSEngine::RespawnComponent playerRespawn;
    playerRespawn.loc = playerLocation.loc;
    entityManager.AddComponent(playerID, playerRespawn);

    // Player movement.
    ECSEngine::MovementComponent playerMovement;
    playerMovement.velocity = ECSEngine::Point2D(0.0f, 0.0f);
    entityManager.AddComponent(playerID, playerMovement);

    // Player collision.
    ECSEngine::CollisionComponent playerCollision;
    playerCollision.kind = ECSEngine::CollisionKind::Player;
    playerCollision.staticEntity = false;
    playerCollision.collisionBox = {{8.0f, 8.0f}, 48.0f, 48.0f};
    entityManager.AddComponent(playerID, playerCollision);

    // Player sprites and directional animations.
    ECSEngine::SpriteComponent playerSprite;

    RegisterCharacterAnimation(
        spriteManager,
        playerSprite,
        gResourcePath + "player/player.png",
        true
    );

    playerSprite.bounds = {
        {-32.0f, -20.0f}, 128.0f, 128.0f
    };

    playerSprite.worldSpace = true;
    playerSprite.layer = 10;

    playerSprite.walkFrameDuration = 6;
    playerSprite.attackFrameDuration = 3;
    playerSprite.deathFrameDuration = 6;

    entityManager.AddComponent(playerID, playerSprite);

    // Player input.
    ECSEngine::InputComponent playerInput(playerID);
    entityManager.AddComponent(playerID, playerInput);

    // Initialize player shooting and level-specific ammo.
    ECSEngine::ShootingComponent playerShooting;
    playerShooting.initialAmmo = level.initialAmmo;
    playerShooting.ammo = level.initialAmmo;
    entityManager.AddComponent(playerID, playerShooting);

    // Initialize player health.
    ECSEngine::HealthComponent playerHealth;
    playerHealth.maxHealth = 3;
    playerHealth.health = playerHealth.maxHealth;
    entityManager.AddComponent(playerID, playerHealth);

    // Create a level camera.
    ECSEngine::EntityID cameraID =
        entityManager.CreateEntity("LevelCamera");

    ECSEngine::CameraComponent camera{};

    camera.position = ECSEngine::Point2D(
        mapBounds.topLeft.x + mapBounds.width / 2.0f,
        mapBounds.topLeft.y + mapBounds.height / 2.0f
    );

    camera.worldUnitsPerPixel = 1.0f;
    camera.speed = 0.12f;

    entityManager.AddComponent(cameraID, camera);

    // Register bullet sprite.
    ECSEngine::SpriteID bulletSpriteID = spriteManager.RegisterTexture(
        gResourcePath + "environment/bulletMap.png",
        {{42.0f, 0.0f}, 4.0f, 12.0f}
    );

    // Register ammo sprite.
    ECSEngine::SpriteID pickupSpriteID = spriteManager.RegisterTexture(
        gResourcePath + "ui/bulletIcon.png",
        {{0.0f, 0.0f}, 10.0f, 10.0f}
    );

    // Register the heart icon for the HUD.
    ECSEngine::SpriteID heartSpriteID = spriteManager.RegisterTexture(
        gResourcePath + "ui/heartIcon.png",
        {{0.0f, 0.0f}, 10.0f, 10.0f}
    );

    // Add gameplay systems.
    auto& sm = scene->GetSystemManager();

    // Handle pause requests before gameplay updates.
    sm.AddSystem(
        std::make_unique<ECSEngine::PauseSystem<COMPONENTS>>(
            playerID,
            levelIndex,
            static_cast<int>(levels.size()),
            CreateLevelScene,
            CreatePauseScene,
            CreateGameOverScene,
            CreateVictoryScene
        )
    );

    sm.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());

    sm.AddSystem(std::make_unique<ECSEngine::TopDownInputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::EnemySystem<COMPONENTS>>());

    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ContactDamageSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::FootstepSystem<COMPONENTS>>());

    sm.AddSystem(std::make_unique<ECSEngine::ShootingSystem<COMPONENTS>>(bulletSpriteID));
    sm.AddSystem(std::make_unique<ECSEngine::BulletSystem<COMPONENTS>>(mapBounds));

    sm.AddSystem(std::make_unique<ECSEngine::HealthSystem<COMPONENTS>>(pickupSpriteID));
    sm.AddSystem(std::make_unique<ECSEngine::PickupSystem<COMPONENTS>>());

    sm.AddSystem(std::make_unique<ECSEngine::LevelResetSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::GoalSystem<COMPONENTS>>());

    sm.AddSystem(
        std::make_unique<ECSEngine::LevelTransitionSystem<COMPONENTS>>(
            levelIndex,
            static_cast<int>(levels.size()),
            CreateLevelScene
        )
    );

    sm.AddSystem(std::make_unique<ECSEngine::LevelCameraSystem<COMPONENTS>>(playerID, cameraID, mapBounds));
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());

    sm.AddSystem(
        std::make_unique<ECSEngine::HUDSystem<COMPONENTS>>(
            gResourcePath + "Merchant Copy.ttf",
            levelIndex,
            playerID,
            pickupSpriteID,
            heartSpriteID
        )
);

    return scene;
}

// Create a pause menu scene.
std::shared_ptr<Scene> CreatePauseScene(
    ECSEngine::EngineView<COMPONENTS>& engine,
    std::shared_ptr<ECSEngine::MenuAction> action) {

    auto scene = engine.MakeScene();

    auto& entityManager = scene->GetEntityManager();

    // Create a menu input entity.
    ECSEngine::EntityID inputID =
        entityManager.CreateEntity("PauseMenuInput");

    ECSEngine::InputComponent menuInput(inputID);
    entityManager.AddComponent(inputID, menuInput);

    // Register the pause menu system.
    auto& sm = scene->GetSystemManager();

    sm.AddSystem(
        std::make_unique<ECSEngine::PauseMenuSystem<COMPONENTS>>(
            gResourcePath + "Merchant Copy.ttf",
            inputID,
            action
        )
    );

    return scene;
}

// Create the main menu scene.
std::shared_ptr<Scene> CreateMainMenuScene(
    ECSEngine::EngineView<COMPONENTS>& engine) {

    auto scene = engine.MakeScene();

    auto& entityManager = scene->GetEntityManager();

    // Menu input entity.
    ECSEngine::EntityID inputID =
        entityManager.CreateEntity("MainMenuInput");

    ECSEngine::InputComponent menuInput(inputID);
    entityManager.AddComponent(inputID, menuInput);

    // Register menu system.
    auto& sm = scene->GetSystemManager();

    sm.AddSystem(
        std::make_unique<ECSEngine::MainMenuSystem<COMPONENTS>>(
            gResourcePath + "Merchant Copy.ttf",
            inputID,
            CreateLevelScene
        )
    );

    return scene;
}

int main(int argc, char* argv[]) {
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    if (argc >= 3 && argv[1] == std::string("-path")) {
        gResourcePath = argv[2];
    }

    std::cout << "Usage: " << argv[0] << " [-path resource_path]\n";
    std::cout << "Using resource path: " << gResourcePath << "\n";

    // Initialize the engine.
    Engine engine(1024, 768, "Test Engine");

    // Create the first level.
    auto scene = CreateMainMenuScene(engine);

    if (!scene) {
        return 1;
    }

    engine.AddScene(scene);

    engine.Run();

    return 0;
}