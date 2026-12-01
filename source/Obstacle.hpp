#ifndef GAME_OBSTACLE_HPP
#define GAME_OBSTACLE_HPP

#include <SFML/Graphics.hpp>
#include "Entity.hpp"

/**
 * @file Obstacle.hpp
 * @brief Solid physical obstacle in the dungeon (e.g. wooden crates/blocks) for entity-entity collisions.
 */
struct Obstacle : public Entity {
    bool isColliding{false};

    Obstacle(float posX = 0.0f, float posY = 0.0f, float halfW = 22.0f, float halfH = 22.0f);

    /// Renders the obstacle crate on the target.
    void draw(sf::RenderTarget& target) const;
};

#endif // GAME_OBSTACLE_HPP
