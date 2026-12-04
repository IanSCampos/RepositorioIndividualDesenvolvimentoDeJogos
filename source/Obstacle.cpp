#include "Obstacle.hpp"

Obstacle::Obstacle(float posX, float posY, float halfW, float halfH) {
    id = 2000;
    active = true;
    body.position = Vector2D(posX, posY);
    collision.halfExtents = Vector2D(halfW, halfH);
}

void Obstacle::draw(sf::RenderTarget& target) const {
    if (!active) return;
    AABB b = bounds();
    float w = b.max.x - b.min.x;
    float h = b.max.y - b.min.y;

    sf::RectangleShape box(sf::Vector2f(w, h));
    box.setPosition({b.min.x, b.min.y});
    box.setFillColor(isColliding ? sf::Color(220, 140, 65) : sf::Color(145, 90, 40));
    box.setOutlineColor(isColliding ? sf::Color::Yellow : sf::Color(70, 40, 18));
    box.setOutlineThickness(2.0f);

    target.draw(box);

    // Inner crate cross reinforcement
    sf::Vertex cross[] = {
        sf::Vertex{sf::Vector2f(b.min.x, b.min.y), sf::Color(80, 45, 20)},
        sf::Vertex{sf::Vector2f(b.max.x, b.max.y), sf::Color(80, 45, 20)},
        sf::Vertex{sf::Vector2f(b.max.x, b.min.y), sf::Color(80, 45, 20)},
        sf::Vertex{sf::Vector2f(b.min.x, b.max.y), sf::Color(80, 45, 20)}
    };
    target.draw(cross, 4, sf::PrimitiveType::Lines);
}