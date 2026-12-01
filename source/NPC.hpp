#ifndef GAME_NPC_HPP
#define GAME_NPC_HPP

#include <SFML/Graphics.hpp>
#include <vector>
#include "Entity.hpp"
#include "TileMap.hpp"
#include "Projectile.hpp"

/**
 * @file NPC.hpp
 * @brief NPC entity: Common Enemy (3 HP), BossGuard (3 HP), Boss (10 HP), or Power-Ups.
 */
enum class NPCType {
    Common,
    BossGuard,
    Boss,
    ExtraLife,
    DoubleShot
};

struct NPC : public Entity {
    sf::Sprite sprite;
    NPCType type{NPCType::Common};
    int health{1};
    int maxHealth{1};
    float speed{120.0f};
    float shootInterval{2.2f};
    float shootTimer{0.0f};
    float detectionRadius{800.0f};
    Vector2D facing{0.0f, 1.0f};
    float hitFlashTimer{0.0f};
    float animTimer{0.0f};
    float guardAngle{0.0f};     ///< Current orbit angle around the Boss (for BossGuard)

    NPC(NPCType npcType = NPCType::Common, Vector2D pos = {0.0f, 0.0f}, float initialAngle = 0.0f);

    /// AI or Animation update; bossPos is used by BossGuard to stay around the Boss.
    void update(float dt,
                const Vector2D& playerPos,
                const TileMap& map,
                std::vector<Projectile>& projectiles,
                const Vector2D* bossPos = nullptr);

    void takeDamage(int amount = 1);

    void draw(sf::RenderTarget& target) const;
};

#endif // GAME_NPC_HPP
