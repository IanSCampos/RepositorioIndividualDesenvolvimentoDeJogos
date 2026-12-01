#include "WorldSystem.hpp"
#include "CollisionSystem.hpp"
#include <algorithm>
#include <cmath>
#include <random>

namespace WorldSystem {

void spawnEntities(const TileMap& map,
                   const Dungeon2D& dungeon,
                   unsigned seed,
                   Player& player,
                   std::vector<NPC>& npcs,
                   std::vector<Obstacle>& obstacles) {
    std::mt19937 rng(seed + 12345);

    std::vector<Rect> rooms;
    MapSystem::collectRooms(dungeon.root.get(), rooms);
    if (rooms.empty()) {
        rooms.push_back(Rect{5, 5, 20, 20});
    }

    // 1. Sala inicial do jogador
    int playerRoomIdx = std::uniform_int_distribution<int>(0, static_cast<int>(rooms.size()) - 1)(rng);
    Rect pRoom = rooms[playerRoomIdx];
    int pCol = (pRoom.left + pRoom.right) / 2;
    int pRow = (pRoom.top + pRoom.bottom) / 2;

    player.spawn(map);
    player.body.position = map.toWorld(pCol, pRow);

    // 2. Sala mais distante para o Boss
    int bossRoomIdx = playerRoomIdx;
    float maxDistSq = -1.0f;
    Vector2D pCenter = player.body.position;

    for (int i = 0; i < static_cast<int>(rooms.size()); ++i) {
        if (i == playerRoomIdx) continue;
        int rCol = (rooms[i].left + rooms[i].right) / 2;
        int rRow = (rooms[i].top + rooms[i].bottom) / 2;
        Vector2D rCenter = map.toWorld(rCol, rRow);
        float dSq = (rCenter - pCenter).length_squared();
        if (dSq > maxDistSq) {
            maxDistSq = dSq;
            bossRoomIdx = i;
        }
    }

    npcs.clear();

    // 3. Spawna o Boss (10 de vida) e 3 guardas (3 de vida cada) ao redor dele
    Rect bRoom = rooms[bossRoomIdx];
    int bCol = (bRoom.left + bRoom.right) / 2;
    int bRow = (bRoom.top + bRoom.bottom) / 2;
    Vector2D bossPos = map.toWorld(bCol, bRow);
    npcs.emplace_back(NPCType::Boss, bossPos);

    constexpr int   NUM_BOSS_GUARDS = 3;
    constexpr float GUARD_DIST      = 90.0f;
    constexpr float TWO_PI          = 6.2831853f;
    for (int i = 0; i < NUM_BOSS_GUARDS; ++i) {
        float angle = (TWO_PI / NUM_BOSS_GUARDS) * static_cast<float>(i);
        Vector2D gPos(
            bossPos.x + std::cos(angle) * GUARD_DIST,
            bossPos.y + std::sin(angle) * GUARD_DIST
        );
        int gCol = static_cast<int>(std::floor(gPos.x / MapSystem::TILE_PX));
        int gRow = static_cast<int>(std::floor(gPos.y / MapSystem::TILE_PX));
        if (map.isWall(gCol, gRow)) {
            gPos = bossPos;
        }
        npcs.emplace_back(NPCType::BossGuard, gPos, angle);
    }

    // 4. Inimigos comuns: 3 a 5 por sala intermediária (zero nos corredores, sala do jogador e sala do Boss)
    std::uniform_int_distribution<int> enemyPerRoomDist(3, 5);
    for (int i = 0; i < static_cast<int>(rooms.size()); ++i) {
        if (i == playerRoomIdx || i == bossRoomIdx) {
            continue;
        }

        Rect eRoom = rooms[i];
        int countInRoom = enemyPerRoomDist(rng);

        int cMin = std::min(eRoom.left + 1, eRoom.right);
        int cMax = std::max(eRoom.left + 1, eRoom.right - 1);
        int rMin = std::min(eRoom.top + 1, eRoom.bottom);
        int rMax = std::max(eRoom.top + 1, eRoom.bottom - 1);

        int spawned = 0;
        for (int attempt = 0; attempt < 60 && spawned < countInRoom; ++attempt) {
            int col = std::uniform_int_distribution<int>(cMin, cMax)(rng);
            int row = std::uniform_int_distribution<int>(rMin, rMax)(rng);
            if (!map.isWall(col, row)) {
                npcs.emplace_back(NPCType::Common, map.toWorld(col, row));
                ++spawned;
            }
        }
    }

    // 5. Obstáculos físicos
    obstacles.clear();
    const float minObsDistSq = (MapSystem::TILE_PX * 2.5f) * (MapSystem::TILE_PX * 2.5f);
    for (int i = 0; i < NUM_OBSTACLES; ++i) {
        int col = 0, row = 0;
        map.randomEmptyCell(col, row);
        Vector2D pos = map.toWorld(col, row);
        if ((pos - player.body.position).length_squared() < minObsDistSq) {
            continue;
        }
        obstacles.emplace_back(pos.x, pos.y, 22.0f, 22.0f);
    }

    // 6. Power-ups (3 a 5 por dungeon)
    std::uniform_int_distribution<int> numPupsDist(3, 5);
    int numPups = numPupsDist(rng);
    for (int i = 0; i < numPups; ++i) {
        int col = 0, row = 0;
        map.randomEmptyCell(col, row);
        Vector2D pos = map.toWorld(col, row);
        NPCType pType = (i % 2 == 0) ? NPCType::ExtraLife : NPCType::DoubleShot;
        npcs.emplace_back(pType, pos);
    }
}

std::string updateWorld(float dt,
                        const TileMap& tileMap,
                        Player& player,
                        std::vector<NPC>& npcs,
                        std::vector<Obstacle>& obstacles,
                        std::vector<Projectile>& projectiles,
                        MapSystem::Minimap& minimap,
                        int& score) {
    std::string collectedMsg;

    if (player.active) {
        player.handleInput();
        player.update(dt, tileMap, projectiles);

        for (auto& obs : obstacles) {
            CollisionSystem::resolveEntityCollision(player, obs, true);
            obs.isColliding = CollisionSystem::checkOverlap(player, obs);
        }

        minimap.revealAround(player.body.position);
    }

    // Localiza posição atual do Boss caso esteja vivo (para os 3 guardas orbitarem ao redor dele)
    Vector2D bossPos;
    bool bossAlive = false;
    for (const auto& n : npcs) {
        if (n.type == NPCType::Boss && n.active) {
            bossPos = n.body.position;
            bossAlive = true;
            break;
        }
    }

    for (auto& npc : npcs) {
        if (!npc.active) continue;

        npc.update(dt, player.body.position, tileMap, projectiles, bossAlive ? &bossPos : nullptr);

        if (npc.type == NPCType::ExtraLife || npc.type == NPCType::DoubleShot) {
            if (player.active && CollisionSystem::checkOverlap(player, npc)) {
                if (npc.type == NPCType::ExtraLife) {
                    if (player.health < player.maxHealth) {
                        player.health += 1;
                    }
                    collectedMsg = "POWER-UP COLETADO: +1 VIDA EXTRA!";
                } else {
                    player.hasDoubleShot = true;
                    collectedMsg = "POWER-UP COLETADO: TIRO DUPLO ATIVADO!";
                }
                npc.active = false;
            }
            continue;
        }

        for (auto& obs : obstacles) {
            CollisionSystem::resolveEntityCollision(npc, obs, true);
        }

        if (player.active && CollisionSystem::checkOverlap(player, npc)) {
            CollisionSystem::resolveEntityCollision(player, npc, false);
            player.takeDamage(1);
        }
    }

    for (auto& p : projectiles) {
        if (!p.active) continue;
        p.update(dt, tileMap);
        if (!p.active) continue;

        if (p.fromPlayer) {
            for (auto& npc : npcs) {
                if (npc.active &&
                    (npc.type == NPCType::Common || npc.type == NPCType::BossGuard || npc.type == NPCType::Boss) &&
                    CollisionSystem::checkOverlap(p, npc)) {
                    npc.takeDamage(1);
                    p.active = false;
                    if (!npc.active) {
                        if (npc.type == NPCType::Boss) score += 500;
                        else if (npc.type == NPCType::BossGuard) score += 200;
                        else score += 100;
                    }
                    break;
                }
            }
        } else if (player.active && CollisionSystem::checkOverlap(p, player)) {
            player.takeDamage(1);
            p.active = false;
        }

        if (p.active) {
            for (const auto& obs : obstacles) {
                if (obs.active && CollisionSystem::checkOverlap(p, obs)) {
                    p.active = false;
                    break;
                }
            }
        }
    }

    projectiles.erase(
        std::remove_if(projectiles.begin(), projectiles.end(), [](const Projectile& p) {
            return !p.active;
        }),
        projectiles.end()
    );

    return collectedMsg;
}

bool isBossAlive(const std::vector<NPC>& npcs) noexcept {
    for (const auto& n : npcs) {
        if (n.type == NPCType::Boss && n.active) {
            return true;
        }
    }
    return false;
}

void drawWorld(sf::RenderTarget& target,
               const sf::VertexArray& mapVertices,
               const std::vector<Obstacle>& obstacles,
               const std::vector<NPC>& npcs,
               const std::vector<Projectile>& projectiles,
               const Player& player) {
    target.draw(mapVertices);

    for (const auto& obs : obstacles) {
        obs.draw(target);
    }
    for (const auto& npc : npcs) {
        npc.draw(target);
    }
    for (const auto& p : projectiles) {
        p.draw(target);
    }
    player.draw(target);
}

} // namespace WorldSystem
