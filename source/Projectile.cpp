#include "Projectile.hpp"
#include <cmath>

Projectile::Projectile(Vector2D startPos, Vector2D dir, bool playerOwned, float projSpeed)
    : fromPlayer(playerOwned), speed(projSpeed) {
    id = playerOwned ? 500 : 600;
    active = true;
    body.position = startPos;
    if (dir.length_squared() > 0.0001f) {
        dir = dir.normalized();
    } else {
        dir = Vector2D(1.0f, 0.0f);
    }
    body.velocity = dir * speed;
    collision.halfExtents = Vector2D(6.0f, 6.0f);
}

void Projectile::update(float dt, const TileMap& map) {
    if (!active) return;
    lifetime -= dt;
    if (lifetime <= 0.0f) {
        active = false;
        return;
    }

    body.position.x += body.velocity.x * dt;
    body.position.y += body.velocity.y * dt;

    int col = static_cast<int>(std::floor(body.position.x / TILE_SIZE));
    int row = static_cast<int>(std::floor(body.position.y / TILE_SIZE));
    if (map.isWall(col, row)) {
        active = false;
    }
}

void Projectile::draw(sf::RenderTarget& target) const {
    if (!active) return;
    sf::CircleShape circle(collision.halfExtents.x);
    circle.setOrigin({collision.halfExtents.x, collision.halfExtents.y});
    circle.setPosition({body.position.x, body.position.y});
    if (fromPlayer) {
        circle.setFillColor(sf::Color(80, 220, 255));
        circle.setOutlineColor(sf::Color::White);
    } else {
        circle.setFillColor(sf::Color(255, 60, 60));
        circle.setOutlineColor(sf::Color(255, 230, 80));
    }
    circle.setOutlineThickness(1.5f);
    target.draw(circle);
}
