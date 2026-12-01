#ifndef GAME_HUD_HPP
#define GAME_HUD_HPP

#include <SFML/Graphics.hpp>
#include <string>
#include "Player.hpp"

/**
 * @file HUD.hpp
 * @brief Interface fixa na tela: barra de vidas, pontuação, indicadores de status e telas de fim de jogo.
 */
class HUD {
public:
    /// Carrega a fonte do sistema usada nos textos da interface.
    void init();

    /// Exibe uma notificação temporária na tela (ex.: power-up coletado).
    void showMessage(const std::string& msg, float duration = 3.0f);

    /// Limpa mensagens temporárias ativas.
    void reset();

    /// Atualiza os temporizadores de mensagens na tela.
    void update(float dt);

    /// Retorna ponteiro para a fonte carregada (ou nullptr se indisponível).
    [[nodiscard]] const sf::Font* fontPtr() const noexcept;

    /// Desenha toda a interface fixa na tela.
    void draw(sf::RenderTarget& target,
              const Player& player,
              int score,
              bool bossAlive) const;

private:
    sf::Font    m_font;
    bool        m_hasFont{false};
    std::string m_message;
    float       m_msgTimer{0.0f};
};

#endif // GAME_HUD_HPP
