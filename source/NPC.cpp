#include "NPC.hpp"
#include "CollisionSystem.hpp"
#include <cmath>

namespace {
constexpr float GUARD_ORBIT_RADIUS = 90.0f;
constexpr float GUARD_ORBIT_SPEED  = 0.85f; // radians/sec

void drawSegmentedHealthBar(sf::RenderTarget& target,
                            const Vector2D& pos,
                            float radius,
                            int health,
                            int maxHealth,
                            float barW,
                            sf::Color fillColor) {
    const float barH = 7.0f;
    const float barX = pos.x - barW * 0.5f;
    const float barY = pos.y - radius - 16.0f;

    sf::RectangleShape bg(sf::Vector2f(barW, barH));
    bg.setPosition({barX, barY});
    bg.setFillColor(sf::Color(40, 40, 40, 220));
    bg.setOutlineColor(sf::Color::Black);
    bg.setOutlineThickness(1.0f);
    target.draw(bg);

    float fillRatio = static_cast<float>(health) / static_cast<float>(maxHealth);
    sf::RectangleShape fill(sf::Vector2f(barW * fillRatio, barH));
    fill.setPosition({barX, barY});
    fill.setFillColor(fillColor);
    target.draw(fill);

    for (int i = 1; i < maxHealth; ++i) {
        sf::RectangleShape sep(sf::Vector2f(1.0f, barH));
        sep.setPosition({barX + i * (barW / maxHealth), barY});
        sep.setFillColor(sf::Color::Black);
        target.draw(sep);
    }
}
} // namespace

NPC::NPC(NPCType npcType, Vector2D pos, float initialAngle)
    : type(npcType), guardAngle(initialAngle) {
    active = true;
    body.position = pos;
    animTimer = static_cast<float>(std::rand() % 100) / 100.0f * 6.28f;

    if (type == NPCType::Boss) {
        id = 999;
        maxHealth = 10;
        health = 10;
        speed = 95.0f;
        shootInterval = 0.75f;
        collision.halfExtents = Vector2D(28.0f, 28.0f);
        detectionRadius = 1000.0f;
    } else if (type == NPCType::BossGuard) {
        id = 950;
        maxHealth = 3;
        health = 3;
        speed = 160.0f;
        shootInterval = 1.6f;
        collision.halfExtents = Vector2D(20.0f, 20.0f);
        detectionRadius = 900.0f;
    } else if (type == NPCType::Common) {
        id = INITIAL_ENTITY_ID;
        maxHealth = 3;
        health = 3;
        speed = 130.0f;
        shootInterval = 2.4f;
        collision.halfExtents = Vector2D(18.0f, 18.0f);
        detectionRadius = 750.0f;
    } else if (type == NPCType::ExtraLife) {
        id = 2100;
        maxHealth = 1;
        health = 1;
        speed = 0.0f;
        collision.halfExtents = Vector2D(14.0f, 14.0f);
    } else if (type == NPCType::DoubleShot) {
        id = 2200;
        maxHealth = 1;
        health = 1;
        speed = 0.0f;
        collision.halfExtents = Vector2D(14.0f, 14.0f);
    }

    shootTimer = static_cast<float>(std::rand() % 100) / 100.0f * shootInterval;
}

void NPC::takeDamage(int amount) {
    if (!active) return;
    if (type == NPCType::ExtraLife || type == NPCType::DoubleShot) return;

    health -= amount;
    hitFlashTimer = 0.15f;
    if (health <= 0) {
        health = 0;
        active = false;
    }
}

void NPC::update(float dt,
                 const Vector2D& playerPos,
                 const TileMap& map,
                 std::vector<Projectile>& projectiles,
                 const Vector2D* bossPos) {
    if (!active || dt <= 0.0f) return;

    animTimer += dt * 3.0f;

    if (type == NPCType::ExtraLife || type == NPCType::DoubleShot) {
        body.velocity = Vector2D(0.0f, 0.0f);
        return;
    }

    if (hitFlashTimer > 0.0f) {
        hitFlashTimer -= dt;
    }

    Vector2D toPlayer = playerPos - body.position;
    float dist = toPlayer.length();

    if (type == NPCType::BossGuard && bossPos != nullptr) {
        // Orbit around the Boss
        guardAngle += GUARD_ORBIT_SPEED * dt;
        Vector2D orbitSlot(
            bossPos->x + std::cos(guardAngle) * GUARD_ORBIT_RADIUS,
            bossPos->y + std::sin(guardAngle) * GUARD_ORBIT_RADIUS
        );
        Vector2D toSlot = orbitSlot - body.position;
        float slotDist = toSlot.length();

        if (slotDist > 6.0f) {
            body.velocity = toSlot.normalized() * std::min(speed, slotDist * 4.0f);
        } else {
            body.velocity = Vector2D(0.0f, 0.0f);
        }

        if (dist < detectionRadius && dist > 1.0f) {
            facing = toPlayer.normalized();
            shootTimer += dt;
            if (shootTimer >= shootInterval) {
                shootTimer = 0.0f;
                Vector2D spawnPos = body.position + facing * (collision.halfExtents.x + 8.0f);
                projectiles.emplace_back(spawnPos, facing, /*playerOwned=*/false, 420.0f);
            }
        }
    } else if (dist < detectionRadius && dist > 1.0f) {
        facing = toPlayer.normalized();

        const float stopDist = (type == NPCType::Boss) ? 140.0f : 100.0f;
        if (dist > stopDist) {
            body.velocity = facing * speed;
        } else {
            body.velocity = Vector2D(0.0f, 0.0f);
        }

        shootTimer += dt;
        if (shootTimer >= shootInterval) {
            shootTimer = 0.0f;
            Vector2D spawnPos = body.position + facing * (collision.halfExtents.x + 8.0f);
            projectiles.emplace_back(spawnPos, facing, /*playerOwned=*/false, 420.0f);
        }
    } else {
        body.velocity = Vector2D(0.0f, 0.0f);
    }

    CollisionSystem::integrateAndResolveMap(*this, dt, map);
}

void NPC::draw(sf::RenderTarget& target) const {
    if (!active) return;

    const float radius = collision.halfExtents.x;

    // --- Render Power-Ups ---
    if (type == NPCType::ExtraLife) {
        float pulse = std::sin(animTimer) * 2.5f;

        sf::CircleShape glow(radius + 3.0f + pulse);
        glow.setOrigin({radius + 3.0f + pulse, radius + 3.0f + pulse});
        glow.setPosition({body.position.x, body.position.y});
        glow.setFillColor(sf::Color(50, 220, 100, 70));
        target.draw(glow);

        sf::CircleShape badge(radius);
        badge.setOrigin({radius, radius});
        badge.setPosition({body.position.x, body.position.y});
        badge.setFillColor(sf::Color(30, 200, 90));
        badge.setOutlineColor(sf::Color::White);
        badge.setOutlineThickness(2.0f);
        target.draw(badge);

        sf::RectangleShape hBar(sf::Vector2f(14.0f, 4.0f));
        hBar.setOrigin({7.0f, 2.0f});
        hBar.setPosition({body.position.x, body.position.y});
        hBar.setFillColor(sf::Color::White);
        target.draw(hBar);

        sf::RectangleShape vBar(sf::Vector2f(4.0f, 14.0f));
        vBar.setOrigin({2.0f, 7.0f});
        vBar.setPosition({body.position.x, body.position.y});
        vBar.setFillColor(sf::Color::White);
        target.draw(vBar);
        return;
    }

    if (type == NPCType::DoubleShot) {
        float pulse = std::sin(animTimer) * 2.5f;

        sf::CircleShape glow(radius + 3.0f + pulse);
        glow.setOrigin({radius + 3.0f + pulse, radius + 3.0f + pulse});
        glow.setPosition({body.position.x, body.position.y});
        glow.setFillColor(sf::Color(255, 215, 0, 70));
        target.draw(glow);

        sf::CircleShape badge(radius);
        badge.setOrigin({radius, radius});
        badge.setPosition({body.position.x, body.position.y});
        badge.setFillColor(sf::Color(245, 180, 20));
        badge.setOutlineColor(sf::Color::White);
        badge.setOutlineThickness(2.0f);
        target.draw(badge);

        sf::RectangleShape bar1(sf::Vector2f(3.5f, 14.0f));
        bar1.setOrigin({1.75f, 7.0f});
        bar1.setPosition({body.position.x - 4.0f, body.position.y});
        bar1.setFillColor(sf::Color(20, 30, 60));
        target.draw(bar1);

        sf::RectangleShape bar2(sf::Vector2f(3.5f, 14.0f));
        bar2.setOrigin({1.75f, 7.0f});
        bar2.setPosition({body.position.x + 4.0f, body.position.y});
        bar2.setFillColor(sf::Color(20, 30, 60));
        target.draw(bar2);
        return;
    }

    // --- Render Hostile Enemies (Boss / BossGuard / Common) ---
    sf::CircleShape bodyShape(radius);
    bodyShape.setOrigin({radius, radius});
    bodyShape.setPosition({body.position.x, body.position.y});

    if (hitFlashTimer > 0.0f) {
        bodyShape.setFillColor(sf::Color::White);
        bodyShape.setOutlineColor(sf::Color::Yellow);
    } else if (type == NPCType::Boss) {
        bodyShape.setFillColor(sf::Color(190, 25, 75));
        bodyShape.setOutlineColor(sf::Color(255, 215, 0));
    } else if (type == NPCType::BossGuard) {
        bodyShape.setFillColor(sf::Color(235, 110, 30));
        bodyShape.setOutlineColor(sf::Color(255, 215, 120));
    } else {
        bodyShape.setFillColor(sf::Color(220, 60, 50));
        bodyShape.setOutlineColor(sf::Color(80, 20, 20));
    }
    bodyShape.setOutlineThickness(type == NPCType::Boss ? 3.5f : 2.5f);
    target.draw(bodyShape);

    const float barrelLen = radius + (type == NPCType::Boss ? 12.0f : 8.0f);
    sf::Vertex gun[] = {
        sf::Vertex{sf::Vector2f(body.position.x, body.position.y), sf::Color::Black},
        sf::Vertex{
            sf::Vector2f(body.position.x + facing.x * barrelLen, body.position.y + facing.y * barrelLen),
            type == NPCType::Boss ? sf::Color(255, 215, 0) : sf::Color::Red
        }
    };
    target.draw(gun, 2, sf::PrimitiveType::Lines);

    if (type == NPCType::Boss) {
        drawSegmentedHealthBar(target, body.position, radius, health, maxHealth, 64.0f, sf::Color(255, 30, 70));
    } else if (type == NPCType::BossGuard) {
        drawSegmentedHealthBar(target, body.position, radius, health, maxHealth, 36.0f, sf::Color(255, 140, 40));
    } else {
        drawSegmentedHealthBar(target, body.position, radius, health, maxHealth, 32.0f, sf::Color(220, 60, 50));
    }
}