/**
 * @file main.cpp
 * @brief Entry point: orquestra janela, câmera e loop principal usando MapSystem, WorldSystem e HUD.
 *
 * Controles:
 *   W/A/S/D ou Setas – Move o personagem
 *   Espaço           – Dispara projétil (ou disparo duplo se coletado)
 *   +/-              – Zoom in/out da câmera
 *   R                – Reinicia / Gera nova dungeon com novos inimigos e power-ups
 *   Escape           – Fecha o jogo
 */

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <chrono>
#include <string>
#include <vector>

#include "Dungeon2D.hpp"
#include "HUD.hpp"
#include "MapSystem.hpp"
#include "NPC.hpp"
#include "Obstacle.hpp"
#include "Player.hpp"
#include "Projectile.hpp"
#include "TileMap.hpp"
#include "WorldSystem.hpp"

int main() {
    sf::RenderWindow window(
        sf::VideoMode({1280u, 720u}),
        "Dungeon 2D - Power-ups, Terrenos de Lama e Chefao",
        sf::Style::Default
    );
    window.setFramerateLimit(60);

    unsigned seed = static_cast<unsigned>(
        std::chrono::steady_clock::now().time_since_epoch().count()
    );

    TileMap   tileMap;
    Dungeon2D dungeon(MapSystem::DUNGEON_W, MapSystem::DUNGEON_H);
    MapSystem::buildMap(tileMap, dungeon, seed);
    sf::VertexArray mapVertices = MapSystem::buildVertices(tileMap);

    Player                  player;
    std::vector<NPC>        npcs;
    std::vector<Obstacle>   obstacles;
    std::vector<Projectile> projectiles;
    WorldSystem::spawnEntities(tileMap, dungeon, seed, player, npcs, obstacles);

    MapSystem::Minimap minimap;
    minimap.init(tileMap, player.body.position);

    HUD hud;
    hud.init();

    int score = 0;

    sf::View camera;
    camera.setSize({1280.0f * 1.5f, 720.0f * 1.5f});
    camera.setCenter({player.body.position.x, player.body.position.y});

    sf::View hudView(sf::FloatRect({0.0f, 0.0f}, {1280.0f, 720.0f}));
    sf::Clock clock;

    while (window.isOpen()) {
        const float dt = clock.restart().asSeconds();
        hud.update(dt);

        // ---- Eventos ----
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }

            if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                switch (keyPressed->code) {
                    case sf::Keyboard::Key::Escape:
                        window.close();
                        break;

                    case sf::Keyboard::Key::R: {
                        seed = static_cast<unsigned>(
                            std::chrono::steady_clock::now().time_since_epoch().count()
                        );
                        MapSystem::buildMap(tileMap, dungeon, seed);
                        mapVertices = MapSystem::buildVertices(tileMap);
                        projectiles.clear();
                        score = 0;
                        hud.reset();
                        WorldSystem::spawnEntities(tileMap, dungeon, seed, player, npcs, obstacles);
                        minimap.init(tileMap, player.body.position);
                        camera.setCenter({player.body.position.x, player.body.position.y});
                        break;
                    }

                    case sf::Keyboard::Key::Add:
                    case sf::Keyboard::Key::Equal:
                        camera.zoom(0.85f);
                        break;

                    case sf::Keyboard::Key::Subtract:
                    case sf::Keyboard::Key::Hyphen:
                        camera.zoom(1.15f);
                        break;

                    default:
                        break;
                }
            }
        }

        // ---- Atualização do Mundo ----
        std::string msg = WorldSystem::updateWorld(
            dt, tileMap, player, npcs, obstacles, projectiles, minimap, score
        );
        hud.showMessage(msg);

        // ---- Câmera segue o jogador ----
        if (player.active) {
            sf::Vector2f targetCenter(player.body.position.x, player.body.position.y);
            sf::Vector2f currentCenter = camera.getCenter();
            sf::Vector2f newCenter = currentCenter + (targetCenter - currentCenter) * std::min(1.0f, dt * 8.0f);
            camera.setCenter(newCenter);
        }

        // ---- Renderização ----
        window.clear(MapSystem::COLOR_BG);
        window.setView(camera);
        WorldSystem::drawWorld(window, mapVertices, obstacles, npcs, projectiles, player);

        window.setView(hudView);
        hud.draw(window, player, score, WorldSystem::isBossAlive(npcs));
        minimap.draw(window, player, npcs, hud.fontPtr());

        window.display();
    }

    return 0;
}