#include "CollisionSystem.hpp"
#include <cmath>
#include <algorithm>

namespace CollisionSystem {

bool checkOverlap(const Entity& a, const Entity& b) noexcept {
    if (!a.active || !b.active) return false;
    return a.bounds().intersects(b.bounds());
}

void integrateAndResolveMap(Entity& entity, float dt, const TileMap& map) noexcept {
    if (!entity.active || dt <= 0.0f) return;

    // --- Axis X ---
    entity.body.position.x += entity.body.velocity.x * dt;
    AABB bX = entity.bounds();

    int minCol = static_cast<int>(std::floor(bX.min.x / TILE_SIZE));
    int maxCol = static_cast<int>(std::floor(bX.max.x / TILE_SIZE));
    int minRow = static_cast<int>(std::floor(bX.min.y / TILE_SIZE));
    int maxRow = static_cast<int>(std::floor(bX.max.y / TILE_SIZE));

    for (int r = minRow; r <= maxRow; ++r) {
        for (int c = minCol; c <= maxCol; ++c) {
            if (map.isWall(c, r)) {
                AABB wallBox{
                    Vector2D(c * TILE_SIZE, r * TILE_SIZE),
                    Vector2D((c + 1) * TILE_SIZE, (r + 1) * TILE_SIZE)
                };
                if (bX.intersects(wallBox)) {
                    if (entity.body.velocity.x > 0.0f) {
                        entity.body.position.x = wallBox.min.x - entity.collision.halfExtents.x - 0.01f;
                    } else if (entity.body.velocity.x < 0.0f) {
                        entity.body.position.x = wallBox.max.x + entity.collision.halfExtents.x + 0.01f;
                    }
                    entity.body.velocity.x = 0.0f;
                    bX = entity.bounds();
                }
            }
        }
    }

    // --- Axis Y ---
    entity.body.position.y += entity.body.velocity.y * dt;
    AABB bY = entity.bounds();

    minCol = static_cast<int>(std::floor(bY.min.x / TILE_SIZE));
    maxCol = static_cast<int>(std::floor(bY.max.x / TILE_SIZE));
    minRow = static_cast<int>(std::floor(bY.min.y / TILE_SIZE));
    maxRow = static_cast<int>(std::floor(bY.max.y / TILE_SIZE));

    for (int r = minRow; r <= maxRow; ++r) {
        for (int c = minCol; c <= maxCol; ++c) {
            if (map.isWall(c, r)) {
                AABB wallBox{
                    Vector2D(c * TILE_SIZE, r * TILE_SIZE),
                    Vector2D((c + 1) * TILE_SIZE, (r + 1) * TILE_SIZE)
                };
                if (bY.intersects(wallBox)) {
                    if (entity.body.velocity.y > 0.0f) {
                        entity.body.position.y = wallBox.min.y - entity.collision.halfExtents.y - 0.01f;
                    } else if (entity.body.velocity.y < 0.0f) {
                        entity.body.position.y = wallBox.max.y + entity.collision.halfExtents.y + 0.01f;
                    }
                    entity.body.velocity.y = 0.0f;
                    bY = entity.bounds();
                }
            }
        }
    }
}

bool resolveEntityCollision(Entity& a, Entity& b, bool bIsImmovable) noexcept {
    if (!a.active || !b.active) return false;

    AABB boxA = a.bounds();
    AABB boxB = b.bounds();

    if (!boxA.intersects(boxB)) return false;

    float dx = a.body.position.x - b.body.position.x;
    float dy = a.body.position.y - b.body.position.y;

    float totalHalfX = a.collision.halfExtents.x + b.collision.halfExtents.x;
    float totalHalfY = a.collision.halfExtents.y + b.collision.halfExtents.y;

    float overlapX = totalHalfX - std::abs(dx);
    float overlapY = totalHalfY - std::abs(dy);

    if (overlapX <= 0.0f || overlapY <= 0.0f) return false;

    // Resolve along the axis with smallest penetration
    if (overlapX < overlapY) {
        float signX = (dx >= 0.0f) ? 1.0f : -1.0f;
        if (bIsImmovable) {
            a.body.position.x += signX * overlapX;
            a.body.velocity.x = 0.0f;
        } else {
            a.body.position.x += signX * (overlapX * 0.5f);
            b.body.position.x -= signX * (overlapX * 0.5f);
            a.body.velocity.x = 0.0f;
            b.body.velocity.x = 0.0f;
        }
    } else {
        float signY = (dy >= 0.0f) ? 1.0f : -1.0f;
        if (bIsImmovable) {
            a.body.position.y += signY * overlapY;
            a.body.velocity.y = 0.0f;
        } else {
            a.body.position.y += signY * (overlapY * 0.5f);
            b.body.position.y -= signY * (overlapY * 0.5f);
            a.body.velocity.y = 0.0f;
            b.body.velocity.y = 0.0f;
        }
    }

    return true;
}

void resolveEntityListCollision(Entity& entity, std::vector<Entity*>& others) noexcept {
    for (Entity* other : others) {
        if (other && other != &entity) {
            resolveEntityCollision(entity, *other, true);
        }
    }
}

void drawDebugAABB(sf::RenderTarget& target, const AABB& box, sf::Color color) {
    float width = box.max.x - box.min.x;
    float height = box.max.y - box.min.y;

    sf::RectangleShape rect(sf::Vector2f(width, height));
    rect.setPosition({box.min.x, box.min.y});
    rect.setFillColor(sf::Color::Transparent);
    rect.setOutlineColor(color);
    rect.setOutlineThickness(1.5f);

    target.draw(rect);
}

} // namespace CollisionSystem