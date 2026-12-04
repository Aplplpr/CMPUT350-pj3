#include <fstream>
#include <sstream>
#include <unordered_map>
#include <memory>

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

std::string gResourcePath = "../assets/";
#define COMPONENTS                                                                             \
    ECSEngine::LocationComponent, ECSEngine::MovementComponent, ECSEngine::CollisionComponent, \
        ECSEngine::SpriteComponent, ECSEngine::SpawnComponent, ECSEngine::CameraComponent,     \
        ECSEngine::CameraFollower, ECSEngine::InputComponent, ECSEngine::GravityComponent,     \
        ECSEngine::CameraShake, ECSEngine::ScoreComponent, ECSEngine::RespawnComponent
using Engine = ECSEngine::ECSEngine<COMPONENTS>;
using Scene = ECSEngine::SceneView<COMPONENTS>;
struct TileInfo {
    std::string texturePath;
    ECSEngine::Rect sourceRect;
    ECSEngine::Rect collisionRect;
};

void LoadMap(Scene& scene, const std::string& path, const std::string& file) {    std::ifstream mapFile(path + file);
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

    auto& entityManager = scene.GetEntityManager();
    auto& spriteManager = scene.GetSpriteManager();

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
            else if (symbol == 'C') {
                entityName = "Crate";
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
            entityManager.AddComponent(id, sprite);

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
    LoadMap(*scene, gResourcePath, "test.map");

    // Place player
    auto& entityManager = scene->GetEntityManager();
    auto& spriteManager = scene->GetSpriteManager();

    ECSEngine::EntityID playerID = entityManager.CreateEntity("Player");

    ECSEngine::LocationComponent playerLocation;
    playerLocation.loc = ECSEngine::Point2D(480.0f, 352.0f);
    entityManager.AddComponent(playerID, playerLocation);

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

    entityManager.AddComponent(playerID, playerSprite);


    ECSEngine::InputComponent playerInput(playerID);
    entityManager.AddComponent(playerID, playerInput);

    // Add gameplay systems
    auto& sm = scene->GetSystemManager();

    sm.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::TopDownInputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    
    engine.Run();
    return 0;
}
