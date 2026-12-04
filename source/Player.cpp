#include "Player.hpp"
#include "CollisionSystem.hpp"
#include <cmath>

Player::Player() {
    id = PLAYER_ID;
    active = true;
    maxHealth = 5;
    health = 5;
    baseSpeed = 360.0f;
    speed = baseSpeed;
    collision.halfExtents = Vector2D(20.0f, 20.0f);
}

void Player::spawn(const TileMap& map) {
    int col = 0;
    int row = 0;
    map.randomEmptyCell(col, row);
    body.position = map.toWorld(col, row);
    body.velocity = Vector2D(0.0f, 0.0f);
    body.acceleration = Vector2D(0.0f, 0.0f);
    facing = Vector2D(1.0f, 0.0f);
    health = maxHealth;
    active = true;
    hitFlashTimer = 0.0f;
    shootCooldown = 0.0f;
    inMud = false;
    hasDoubleShot = false;
    speed = baseSpeed;
}

void Player::takeDamage(int amount) {
    if (!active) return;
    health -= amount;
    hitFlashTimer = 0.2f;
    if (health <= 0) {
        health = 0;
        active = false;
    }
}

void Player::handleInput() {
    if (!active) return;
    Vector2D moveDir(0.0f, 0.0f);

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) {
        moveDir.y -= 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) {
        moveDir.y += 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) {
        moveDir.x -= 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) {
        moveDir.x += 1.0f;
    }

    if (moveDir.length_squared() > 0.0001f) {
        moveDir = moveDir.normalized();
        facing = moveDir;
    }

    body.velocity = moveDir * speed;
    wantShoot = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);
}

void Player::update(float dt, const TileMap& map, std::vector<Projectile>& projectiles) {
    if (!active || dt <= 0.0f) return;

    if (hitFlashTimer > 0.0f) {
        hitFlashTimer -= dt;
    }

    if (shootCooldown > 0.0f) {
        shootCooldown -= dt;
    }

    // Spacebar shooting (Single or Double Shot)
    if (wantShoot && shootCooldown <= 0.0f) {
        shootCooldown = shootInterval;
        Vector2D centerSpawn = body.position + facing * (collision.halfExtents.x + 8.0f);

        if (hasDoubleShot) {
            // Perpendicular vector for parallel twin projectiles
            Vector2D perp(-facing.y, facing.x);
            Vector2D pos1 = centerSpawn + perp * 9.0f;
            Vector2D pos2 = centerSpawn - perp * 9.0f;
            projectiles.emplace_back(pos1, facing, /*playerOwned=*/true, 560.0f);
            projectiles.emplace_back(pos2, facing, /*playerOwned=*/true, 560.0f);
        } else {
            projectiles.emplace_back(centerSpawn, facing, /*playerOwned=*/true, 560.0f);
        }
    }

    // Mud check
    AABB pb = bounds();
    int minCol = static_cast<int>(std::floor(pb.min.x / TILE_SIZE));
    int maxCol = static_cast<int>(std::floor(pb.max.x / TILE_SIZE));
    int minRow = static_cast<int>(std::floor(pb.min.y / TILE_SIZE));
    int maxRow = static_cast<int>(std::floor(pb.max.y / TILE_SIZE));

    inMud = false;
    for (int r = minRow; r <= maxRow; ++r) {
        for (int c = minCol; c <= maxCol; ++c) {
            if (map.isMud(c, r)) {
                inMud = true;
                break;
            }
        }
        if (inMud) break;
    }

    speed = inMud ? (baseSpeed * 0.40f) : baseSpeed;

    CollisionSystem::integrateAndResolveMap(*this, dt, map);
}

void Player::draw(sf::RenderTarget& target) const {
    if (!active) return;

    const float radius = collision.halfExtents.x;

    if (inMud) {
        sf::CircleShape mudRing(radius + 4.0f);
        mudRing.setOrigin({radius + 4.0f, radius + 4.0f});
        mudRing.setPosition({body.position.x, body.position.y});
        mudRing.setFillColor(sf::Color(55, 38, 18, 200));
        mudRing.setOutlineColor(sf::Color(35, 22, 10));
        mudRing.setOutlineThickness(2.0f);
        target.draw(mudRing);
    }

    sf::CircleShape circle(radius);
    circle.setOrigin({radius, radius});
    circle.setPosition({body.position.x, body.position.y});

    if (hitFlashTimer > 0.0f) {
        circle.setFillColor(sf::Color::White);
    } else if (hasDoubleShot) {
        circle.setFillColor(sf::Color(50, 200, 255)); // Glowing cyan for double shot
    } else if (inMud) {
        circle.setFillColor(sf::Color(45, 130, 190));
    } else {
        circle.setFillColor(sf::Color(65, 175, 245));
    }
    circle.setOutlineColor(hasDoubleShot ? sf::Color(255, 230, 100) : sf::Color::White);
    circle.setOutlineThickness(hasDoubleShot ? 3.5f : 2.5f);

    const float barrelLen = radius + 10.0f;
    if (hasDoubleShot) {
        // Draw twin gun barrels
        Vector2D perp(-facing.y, facing.x);
        Vector2D b1Start = body.position + perp * 6.0f;
        Vector2D b1End = b1Start + facing * barrelLen;
        Vector2D b2Start = body.position - perp * 6.0f;
        Vector2D b2End = b2Start + facing * barrelLen;

        sf::Vertex lines[] = {
            sf::Vertex{sf::Vector2f(b1Start.x, b1Start.y), sf::Color(255, 220, 50)},
            sf::Vertex{sf::Vector2f(b1End.x, b1End.y), wantShoot ? sf::Color::Red : sf::Color(255, 220, 50)},
            sf::Vertex{sf::Vector2f(b2Start.x, b2Start.y), sf::Color(255, 220, 50)},
            sf::Vertex{sf::Vector2f(b2End.x, b2End.y), wantShoot ? sf::Color::Red : sf::Color(255, 220, 50)}
        };
        target.draw(circle);
        target.draw(lines, 4, sf::PrimitiveType::Lines);
    } else {
        sf::Vertex line[] = {
            sf::Vertex{sf::Vector2f(body.position.x, body.position.y), sf::Color::Yellow},
            sf::Vertex{
                sf::Vector2f(body.position.x + facing.x * barrelLen, body.position.y + facing.y * barrelLen),
                wantShoot ? sf::Color::Red : sf::Color::Yellow
            }
        };
        target.draw(circle);
        target.draw(line, 2, sf::PrimitiveType::Lines);
    }
}