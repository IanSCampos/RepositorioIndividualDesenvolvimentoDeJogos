#ifndef GAME_PROJECTILE_HPP
#define GAME_PROJECTILE_HPP

#include <SFML/Graphics.hpp>
#include "Entity.hpp"
#include "TileMap.hpp"

/**
 * @file Projectile.hpp
 * @brief Projectiles shot by Player or hostile NPCs.
 */
struct Projectile : public Entity {
    bool fromPlayer{false};
    float lifetime{4.0f};
    float speed{520.0f};

    Projectile(Vector2D startPos, Vector2D dir, bool playerOwned, float projSpeed = 520.0f);

    /// Updates projectile motion and checks collisions with map walls.
    void update(float dt, const TileMap& map);

    /// Renders the projectile.
    void draw(sf::RenderTarget& target) const;
};

#endif // GAME_PROJECTILE_HPP
