#ifndef GAME_WORLDSYSTEM_HPP
#define GAME_WORLDSYSTEM_HPP

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

#include "Dungeon2D.hpp"
#include "MapSystem.hpp"
#include "NPC.hpp"
#include "Obstacle.hpp"
#include "Player.hpp"
#include "Projectile.hpp"
#include "TileMap.hpp"

/**
 * @file WorldSystem.hpp
 * @brief Funções relacionadas ao spawn, simulação de combate/colisões e renderização das entidades do mundo.
 */
namespace WorldSystem {

constexpr int NUM_OBSTACLES = 16;

/// Posiciona o jogador em uma sala segura, o Boss na sala mais distante,
/// 3 a 5 inimigos comuns nas demais salas, obstáculos e 3 a 5 power-ups.
void spawnEntities(const TileMap& map,
                   const Dungeon2D& dungeon,
                   unsigned seed,
                   Player& player,
                   std::vector<NPC>& npcs,
                   std::vector<Obstacle>& obstacles);

/// Atualiza jogador, NPCs, coleta de power-ups, projéteis e colisões.
/// Retorna uma mensagem de notificação caso um power-up tenha sido coletado neste frame.
std::string updateWorld(float dt,
                        const TileMap& tileMap,
                        Player& player,
                        std::vector<NPC>& npcs,
                        std::vector<Obstacle>& obstacles,
                        std::vector<Projectile>& projectiles,
                        MapSystem::Minimap& minimap,
                        int& score);

/// Verifica se o Boss ainda está ativo.
[[nodiscard]] bool isBossAlive(const std::vector<NPC>& npcs) noexcept;

/// Desenha o cenário, obstáculos, NPCs, projéteis e jogador.
void drawWorld(sf::RenderTarget& target,
               const sf::VertexArray& mapVertices,
               const std::vector<Obstacle>& obstacles,
               const std::vector<NPC>& npcs,
               const std::vector<Projectile>& projectiles,
               const Player& player);

} // namespace WorldSystem

#endif // GAME_WORLDSYSTEM_HPP
