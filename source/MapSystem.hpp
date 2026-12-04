#ifndef GAME_MAPSYSTEM_HPP
#define GAME_MAPSYSTEM_HPP

#include <SFML/Graphics.hpp>
#include <optional>
#include <vector>

#include "Dungeon2D.hpp"
#include "Global.hpp"
#include "NPC.hpp"
#include "Player.hpp"
#include "TileMap.hpp"
#include "Vector2D.hpp"

/**
 * @file MapSystem.hpp
 * @brief Funções e estruturas relacionadas ao mapa da dungeon, terrenos, malha de renderização e minimapa.
 */
namespace MapSystem {

constexpr int   DUNGEON_W       = 80;
constexpr int   DUNGEON_H       = 80;
constexpr float TILE_PX         = TILE_SIZE;
constexpr int   NUM_MUD_PATCHES = 24;

inline const sf::Color COLOR_WALL  (28,  20,  22);
inline const sf::Color COLOR_FLOOR (120, 100, 75);
inline const sf::Color COLOR_MUD   (65,  44,  24);
inline const sf::Color COLOR_BG    (12,  12,  15);

/// Gera manchas de lama (>= 2x2 tiles) em áreas caminháveis do TileMap.
void generateMudPatches(TileMap& map, unsigned seed, int count = NUM_MUD_PATCHES);

/// Gera a dungeon BSP, preenche o TileMap e aplica terrenos de lama.
void buildMap(TileMap& tileMap, Dungeon2D& dungeon, unsigned seed);

/// Coleta recursivamente todas as salas (folhas) da árvore BSP.
void collectRooms(const BSPNode* node, std::vector<Rect>& rooms);

/// Constrói o VertexArray de triângulos para renderização rápida do mapa.
[[nodiscard]] sf::VertexArray buildVertices(const TileMap& tileMap);

/// Cria a textura 13x13 da caveira usada para marcar a posição do Boss no minimapa.
[[nodiscard]] sf::Texture buildSkullTexture();

/**
 * @brief Gerencia o minimapa com névoa escura nas áreas inexploradas e caveira no Boss.
 */
class Minimap {
public:
    static constexpr int   SCALE         = 2;
    static constexpr float REVEAL_RADIUS = 9.0f;

    /// Inicializa o minimapa ocultando áreas inexploradas e revelando ao redor do jogador.
    void init(const TileMap& tileMap, const Vector2D& playerPos);

    /// Revela o raio ao redor da posição atual do jogador.
    void revealAround(const Vector2D& worldPos);

    /// Desenha moldura, mapa explorado, rótulo, caveira do Boss e marcador do jogador.
    void draw(sf::RenderTarget& target,
              const Player& player,
              const std::vector<NPC>& npcs,
              const sf::Font* font) const;

private:
    int                       m_width{0};
    int                       m_height{0};
    sf::Image                 m_clearImg;
    sf::Image                 m_displayImg;
    sf::Texture               m_texture;
    std::optional<sf::Sprite> m_sprite;
    sf::Texture               m_skullTexture;
    std::optional<sf::Sprite> m_skullSprite;
    std::vector<bool>         m_explored;
    bool                      m_skullReady{false};
};

} // namespace MapSystem

#endif // GAME_MAPSYSTEM_HPP