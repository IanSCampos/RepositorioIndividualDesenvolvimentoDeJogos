#include "HUD.hpp"

void HUD::init() {
    m_hasFont = m_font.loadFromFile("C:/Windows/Fonts/arial.ttf") ||
                m_font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
}

void HUD::showMessage(const std::string& msg, float duration) {
    if (!msg.empty()) {
        m_message = msg;
        m_msgTimer = duration;
    }
}

void HUD::reset() {
    m_message.clear();
    m_msgTimer = 0.0f;
}

void HUD::update(float dt) {
    if (m_msgTimer > 0.0f) {
        m_msgTimer -= dt;
    }
}

const sf::Font* HUD::fontPtr() const noexcept {
    return m_hasFont ? &m_font : nullptr;
}

void HUD::draw(sf::RenderTarget& target,
               const Player& player,
               int score,
               bool bossAlive) const {
    // Barra superior
    sf::RectangleShape hudBar(sf::Vector2f(1280.0f, 48.0f));
    hudBar.setFillColor(sf::Color(15, 15, 20, 210));
    target.draw(hudBar);

    // Blocos de vida do jogador
    for (int i = 0; i < player.maxHealth; ++i) {
        sf::RectangleShape hpBlock(sf::Vector2f(22.0f, 18.0f));
        hpBlock.setPosition(18.0f + i * 28.0f, 14.0f);
        hpBlock.setFillColor(i < player.health ? sf::Color(50, 220, 100) : sf::Color(60, 60, 60));
        hpBlock.setOutlineColor(sf::Color::Black);
        hpBlock.setOutlineThickness(1.5f);
        target.draw(hpBlock);
    }

    if (!m_hasFont) return;

    sf::Text txt;
    txt.setFont(m_font);
    txt.setCharacterSize(18);
    txt.setFillColor(sf::Color::White);

    // Pontuação
    txt.setString("PONTOS: " + std::to_string(score));
    txt.setPosition(180.0f, 12.0f);
    target.draw(txt);

    // Tiro Duplo ativo
    if (player.hasDoubleShot) {
        txt.setFillColor(sf::Color(255, 220, 40));
        txt.setString("[ TIRO DUPLO ATIVO ]");
        txt.setPosition(340.0f, 12.0f);
        target.draw(txt);
    }

    // Terreno de Lama
    if (player.inMud) {
        txt.setFillColor(sf::Color(255, 170, 50));
        txt.setString("[ LAMA (-60% VELOCIDADE) ]");
        txt.setPosition(550.0f, 12.0f);
        target.draw(txt);
    }

    // Notificação de coleta de Power-up
    if (m_msgTimer > 0.0f) {
        sf::Text notif;
        notif.setFont(m_font);
        notif.setCharacterSize(22);
        notif.setFillColor(sf::Color(100, 255, 150));
        notif.setOutlineColor(sf::Color::Black);
        notif.setOutlineThickness(2.0f);
        notif.setString(m_message);
        notif.setPosition(440.0f, 60.0f);
        target.draw(notif);
    }

    // Controles rápidos
    txt.setFillColor(sf::Color(180, 180, 180));
    txt.setCharacterSize(14);
    txt.setString("[WASD] Mover  [Espaco] Atirar  [R] Reiniciar");
    txt.setPosition(930.0f, 15.0f);
    target.draw(txt);

    // Telas de Fim de Jogo
    if (!player.active) {
        sf::RectangleShape overlay(sf::Vector2f(1280.0f, 720.0f));
        overlay.setFillColor(sf::Color(0, 0, 0, 170));
        target.draw(overlay);

        sf::Text overTxt;
        overTxt.setFont(m_font);
        overTxt.setCharacterSize(48);
        overTxt.setFillColor(sf::Color::Red);
        overTxt.setString("VOCE FOI DERROTADO!");
        overTxt.setPosition(380.0f, 280.0f);
        target.draw(overTxt);

        sf::Text subTxt;
        subTxt.setFont(m_font);
        subTxt.setCharacterSize(22);
        subTxt.setFillColor(sf::Color::White);
        subTxt.setString("Pressione [R] para reiniciar a dungeon");
        subTxt.setPosition(440.0f, 360.0f);
        target.draw(subTxt);
    } else if (!bossAlive) {
        sf::Text winBanner;
        winBanner.setFont(m_font);
        winBanner.setCharacterSize(20);
        winBanner.setFillColor(sf::Color::Yellow);
        winBanner.setString("VITORIA! O Boss foi derrotado! [R] Jogar Novamente");
        winBanner.setPosition(400.0f, 85.0f);
        target.draw(winBanner);
    }
}
