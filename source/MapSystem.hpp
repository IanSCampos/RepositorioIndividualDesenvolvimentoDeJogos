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

namespace MapSystem {

constexpr int   DUNGEON_W       = 80;
constexpr int   DUNGEON_H       = 80;
constexpr float TILE_PX         = TILE_SIZE;
constexpr int   NUM_MUD_PATCHES = 24;

inline const sf::Color COLOR_WALL  (28,  20,  22);
inline const sf::Color COLOR_FLOOR (120, 100, 75);
inline const sf::Color COLOR_MUD   (65,  44,  24);
inline const sf::Color COLOR_BG    (12,  12,  15);

void generateMudPatches(TileMap& map, unsigned seed, int count = NUM_MUD_PATCHES);
void buildMap(TileMap& tileMap, Dungeon2D& dungeon, unsigned seed);
void collectRooms(const BSPNode* node, std::vector<Rect>& rooms);
[[nodiscard]] sf::VertexArray buildVertices(const TileMap& tileMap);
[[nodiscard]] sf::Texture buildSkullTexture();

class Minimap {
public:
    static constexpr int   SCALE         = 2;
    static constexpr float REVEAL_RADIUS = 9.0f;

    void init(const TileMap& tileMap, const Vector2D& playerPos);
    void revealAround(const Vector2D& worldPos);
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
