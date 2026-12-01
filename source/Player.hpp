#ifndef GAME_PLAYER_HPP
#define GAME_PLAYER_HPP

#include <SFML/Graphics.hpp>
#include <vector>
#include "Entity.hpp"
#include "TileMap.hpp"
#include "Projectile.hpp"

/**
 * @file Player.hpp
 * @brief Playable character entity with double shot and mud slowdown.
 */
struct Player : public Entity {
    Vector2D facing{1.0f, 0.0f};
    float baseSpeed{360.0f};
    float speed{360.0f};
    bool wantShoot{false};
    float shootCooldown{0.0f};
    float shootInterval{0.25f};
    int health{5};
    int maxHealth{5};
    float hitFlashTimer{0.0f};
    bool inMud{false};
    bool hasDoubleShot{false};

    Player();

    void handleInput();
    void update(float dt, const TileMap& map, std::vector<Projectile>& projectiles);
    void spawn(const TileMap& map);
    void takeDamage(int amount = 1);
    void draw(sf::RenderTarget& target) const;
};

#endif // GAME_PLAYER_HPP
