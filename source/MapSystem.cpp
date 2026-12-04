#include "MapSystem.hpp"
#include <algorithm>
#include <cmath>
#include <random>

namespace MapSystem {

void generateMudPatches(TileMap& map, unsigned seed, int count) {
    std::mt19937 rng(seed + 54321);
    std::uniform_int_distribution<int> distW(2, 4);
    std::uniform_int_distribution<int> distH(2, 4);
    std::uniform_int_distribution<int> distCol(2, map.width() - 6);
    std::uniform_int_distribution<int> distRow(2, map.height() - 6);

    int placed = 0;
    for (int attempt = 0; attempt < 400 && placed < count; ++attempt) {
        int pw = distW(rng);
        int ph = distH(rng);
        int startC = distCol(rng);
        int startR = distRow(rng);

        bool valid = true;
        for (int r = startR; r < startR + ph; ++r) {
            for (int c = startC; c < startC + pw; ++c) {
                if (map.isWall(c, r)) {
                    valid = false;
                    break;
                }
            }
            if (!valid) break;
        }

        if (valid) {
            for (int r = startR; r < startR + ph; ++r) {
                for (int c = startC; c < startC + pw; ++c) {
                    map.set(c, r, MUD_TILE);
                }
            }
            ++placed;
        }
    }
}

void buildMap(TileMap& tileMap, Dungeon2D& dungeon, unsigned seed) {
    dungeon = Dungeon2D(DUNGEON_W, DUNGEON_H);
    dungeon.generate(seed);
    tileMap.loadFromDungeon(dungeon);
    generateMudPatches(tileMap, seed);
}

void collectRooms(const BSPNode* node, std::vector<Rect>& rooms) {
    if (!node) return;
    if (node->isLeaf()) {
        rooms.push_back(node->room);
        return;
    }
    collectRooms(node->left.get(), rooms);
    collectRooms(node->right.get(), rooms);
}

sf::VertexArray buildVertices(const TileMap& tileMap) {
    const int W = tileMap.width();
    const int H = tileMap.height();

    sf::VertexArray va(sf::PrimitiveType::Triangles, static_cast<std::size_t>(W * H * 6));

    std::size_t idx = 0;
    for (int row = 0; row < H; ++row) {
        for (int col = 0; col < W; ++col) {
            sf::Color color;
            if (tileMap.isWall(col, row)) {
                color = COLOR_WALL;
            } else if (tileMap.isMud(col, row)) {
                color = COLOR_MUD;
            } else {
                color = COLOR_FLOOR;
            }

            const float x0 = static_cast<float>(col)     * TILE_PX;
            const float y0 = static_cast<float>(row)     * TILE_PX;
            const float x1 = static_cast<float>(col + 1) * TILE_PX;
            const float y1 = static_cast<float>(row + 1) * TILE_PX;

            va[idx++] = sf::Vertex{sf::Vector2f(x0, y0), color};
            va[idx++] = sf::Vertex{sf::Vector2f(x1, y0), color};
            va[idx++] = sf::Vertex{sf::Vector2f(x0, y1), color};
            va[idx++] = sf::Vertex{sf::Vector2f(x1, y0), color};
            va[idx++] = sf::Vertex{sf::Vector2f(x1, y1), color};
            va[idx++] = sf::Vertex{sf::Vector2f(x0, y1), color};
        }
    }
    return va;
}

sf::Texture buildSkullTexture() {
    static const char* pattern[13] = {
        "....OOOOO....",
        "..OOXXXXXOO..",
        ".OXXXXXXXXXO.",
        "OXXXXXXXXXXXO",
        "OXXXXXXXXXXXO",
        "OXEEEXXXEEEXO",
        "OXEEEXXXEEEXO",
        "OXXXXXOXXXXXO",
        ".OXXXXOXXXXO.",
        ".OOXXXXXXXOO.",
        "...OXOXOXO...",
        "...OXOXOXO...",
        "....OOOOO...."
    };

    sf::Image img({13u, 13u}, sf::Color::Transparent);
    for (unsigned y = 0; y < 13; ++y) {
        for (unsigned x = 0; x < 13; ++x) {
            char ch = pattern[y][x];
            if (ch == 'O') {
                img.setPixel({x, y}, sf::Color(15, 10, 15, 255));
            } else if (ch == 'X') {
                img.setPixel({x, y}, sf::Color(245, 240, 225, 255));
            } else if (ch == 'E') {
                img.setPixel({x, y}, sf::Color(210, 25, 45, 255));
            }
        }
    }

    sf::Texture tex;
    (void)tex.loadFromImage(img);
    tex.setSmooth(false);
    return tex;
}

void Minimap::init(const TileMap& tileMap, const Vector2D& playerPos) {
    m_width = tileMap.width();
    m_height = tileMap.height();
    const unsigned pxW = static_cast<unsigned>(m_width * SCALE);
    const unsigned pxH = static_cast<unsigned>(m_height * SCALE);

    m_clearImg.resize({static_cast<unsigned>(m_width), static_cast<unsigned>(m_height)}, sf::Color(25, 18, 20));
    for (int r = 0; r < m_height; ++r) {
        for (int c = 0; c < m_width; ++c) {
            sf::Vector2u pos{static_cast<unsigned>(c), static_cast<unsigned>(r)};
            if (tileMap.isWall(c, r)) {
                m_clearImg.setPixel(pos, sf::Color(25, 18, 20));
            } else if (tileMap.isMud(c, r)) {
                m_clearImg.setPixel(pos, sf::Color(82, 52, 26));
            } else {
                m_clearImg.setPixel(pos, sf::Color(165, 145, 112));
            }
        }
    }

    // Áreas inexploradas ficam totalmente ocultas até o jogador passar por perto
    m_displayImg.resize({pxW, pxH}, sf::Color(10, 10, 15));

    m_explored.assign(m_width * m_height, false);
    (void)m_texture.resize({pxW, pxH});
    m_texture.setSmooth(false);
    m_texture.update(m_displayImg);

    m_sprite.emplace(m_texture);
    m_sprite->setPosition({20.0f, 720.0f - static_cast<float>(pxH) - 20.0f});

    if (!m_skullReady) {
        m_skullTexture = buildSkullTexture();
        m_skullSprite.emplace(m_skullTexture);
        m_skullSprite->setOrigin({6.5f, 6.5f});
        m_skullSprite->setScale({1.25f, 1.25f});
        m_skullReady = true;
    }

    revealAround(playerPos);
}

void Minimap::revealAround(const Vector2D& worldPos) {
    int pCol = static_cast<int>(std::floor(worldPos.x / TILE_PX));
    int pRow = static_cast<int>(std::floor(worldPos.y / TILE_PX));
    int rad = static_cast<int>(std::ceil(REVEAL_RADIUS));
    float radSq = REVEAL_RADIUS * REVEAL_RADIUS;

    bool changed = false;
    int minR = std::max(0, pRow - rad);
    int maxR = std::min(m_height - 1, pRow + rad);
    int minC = std::max(0, pCol - rad);
    int maxC = std::min(m_width - 1, pCol + rad);

    for (int r = minR; r <= maxR; ++r) {
        for (int c = minC; c <= maxC; ++c) {
            float dc = static_cast<float>(c - pCol);
            float dr = static_cast<float>(r - pRow);
            if (dc * dc + dr * dr <= radSq && !m_explored[r * m_width + c]) {
                m_explored[r * m_width + c] = true;
                sf::Color crisp = m_clearImg.getPixel({static_cast<unsigned>(c), static_cast<unsigned>(r)});
                for (int dy = 0; dy < SCALE; ++dy) {
                    for (int dx = 0; dx < SCALE; ++dx) {
                        m_displayImg.setPixel(
                            {static_cast<unsigned>(c * SCALE + dx), static_cast<unsigned>(r * SCALE + dy)},
                            crisp
                        );
                    }
                }
                changed = true;
            }
        }
    }

    if (changed) {
        m_texture.update(m_displayImg);
    }
}

void Minimap::draw(sf::RenderTarget& target,
                   const Player& player,
                   const std::vector<NPC>& npcs,
                   const sf::Font* font) const {
    const float miniW = static_cast<float>(m_width * SCALE);
    const float miniH = static_cast<float>(m_height * SCALE);
    const float miniX = 20.0f;
    const float miniY = 720.0f - miniH - 20.0f;

    // Moldura e fundo
    sf::RectangleShape miniBorder(sf::Vector2f(miniW + 6.0f, miniH + 6.0f));
    miniBorder.setPosition({miniX - 3.0f, miniY - 3.0f});
    miniBorder.setFillColor(sf::Color(10, 10, 15, 230));
    miniBorder.setOutlineColor(sf::Color(190, 150, 80));
    miniBorder.setOutlineThickness(2.0f);
    target.draw(miniBorder);

    // Tiles do minimapa
    if (m_sprite) {
        target.draw(*m_sprite);
    }

    if (font) {
        sf::Text mapLabel(*font);
        mapLabel.setCharacterSize(12);
        mapLabel.setFillColor(sf::Color(220, 200, 160));
        mapLabel.setString("MAPA DA DUNGEON");
        mapLabel.setPosition({miniX, miniY - 17.0f});
        target.draw(mapLabel);
    }

    const float worldW = static_cast<float>(m_width) * TILE_PX;
    const float worldH = static_cast<float>(m_height) * TILE_PX;
    auto toMini = [&](float wx, float wy) -> sf::Vector2f {
        return sf::Vector2f(
            miniX + (wx / worldW) * miniW,
            miniY + (wy / worldH) * miniH
        );
    };

    // Caveira na localização do Boss (único marcador externo visível)
    if (m_skullSprite) {
        for (const auto& npc : npcs) {
            if (npc.active && npc.type == NPCType::Boss) {
                sf::Sprite skull = *m_skullSprite;
                skull.setPosition(toMini(npc.body.position.x, npc.body.position.y));
                target.draw(skull);
                break;
            }
        }
    }

    // Marcador do jogador e direção da mira
    if (player.active) {
        sf::Vector2f pPos = toMini(player.body.position.x, player.body.position.y);
        sf::CircleShape pDot(3.5f);
        pDot.setOrigin({3.5f, 3.5f});
        pDot.setPosition(pPos);
        pDot.setFillColor(sf::Color(60, 200, 255));
        pDot.setOutlineColor(sf::Color::White);
        pDot.setOutlineThickness(1.5f);
        target.draw(pDot);

        sf::Vertex dirLine[] = {
            sf::Vertex{pPos, sf::Color::White},
            sf::Vertex{pPos + sf::Vector2f(player.facing.x * 6.0f, player.facing.y * 6.0f), sf::Color::Yellow}
        };
        target.draw(dirLine, 2, sf::PrimitiveType::Lines);
    }
}

} // namespace MapSystem