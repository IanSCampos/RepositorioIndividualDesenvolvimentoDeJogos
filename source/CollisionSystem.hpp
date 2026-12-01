#ifndef GAME_COLLISIONSYSTEM_HPP
#define GAME_COLLISIONSYSTEM_HPP

#include <vector>
#include <SFML/Graphics.hpp>
#include "Entity.hpp"
#include "TileMap.hpp"

/**
 * @file CollisionSystem.hpp
 * @brief Centralized collision detection, resolution, and debug rendering.
 */
namespace CollisionSystem {

    /// Checks if two active entities overlap using their AABBs.
    [[nodiscard]] bool checkOverlap(const Entity& a, const Entity& b) noexcept;

    /// Advances an entity's position by velocity*dt and resolves collisions against TileMap walls.
    /// Separation is performed per-axis to allow smooth sliding along walls.
    void integrateAndResolveMap(Entity& entity, float dt, const TileMap& map) noexcept;

    /// Resolves collision between two entities, pushing them apart along the minimum penetration axis.
    /// If bIsImmovable is true, only entity 'a' is displaced.
    bool resolveEntityCollision(Entity& a, Entity& b, bool bIsImmovable = false) noexcept;

    /// Resolves collision between one moving entity and a collection of other entities.
    void resolveEntityListCollision(Entity& entity, std::vector<Entity*>& others) noexcept;

    /// Renders an AABB bounding box on screen for visual collision debugging.
    void drawDebugAABB(sf::RenderTarget& target, const AABB& box, sf::Color color = sf::Color::Green);

} // namespace CollisionSystem

#endif // GAME_COLLISIONSYSTEM_HPP
