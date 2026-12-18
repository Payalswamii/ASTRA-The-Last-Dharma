#pragma once
#include <SFML/Graphics.hpp>
#include <array>

class Bullet
{
public:
    enum class Owner { Player, Enemy };
    enum class Style { Cyan, Envy, Golden, InnerWar, Dharma };

    Bullet(sf::Vector2f position, sf::Vector2f velocity, Owner owner, Style style = Style::Cyan);

    void update(sf::Time dt);
    void draw(sf::RenderWindow& window) const;

    sf::Vector2f getPosition() const;
    float getCollisionRadius() const;
    bool isActive() const;
    void deactivate();
    Owner getOwner() const;

private:
    void applyStyle();

private:
    sf::RectangleShape m_body;
    sf::RectangleShape m_coreStripe;
    sf::RectangleShape m_divineStreak;
    sf::ConvexShape m_tip;
    sf::CircleShape m_glow;
    sf::CircleShape m_glowOuter;

    static constexpr int TRAIL_COUNT = 8;
    struct TrailSegment
    {
        sf::RectangleShape shape;
        sf::Color color;
        float alpha = 0.f;
        bool valid = false;
    };

    std::array<TrailSegment, TRAIL_COUNT> m_trail;
    int m_trailIndex = 0;
    float m_trailTimer = 0.f;

    sf::CircleShape m_flashInner;
    sf::CircleShape m_flashOuter;
    bool m_showFlash = false;

    float m_spawnAge = 0.f;

    sf::Vector2f m_position;
    sf::Vector2f m_velocity;
    float m_collisionRadius;
    bool m_active;
    Owner m_owner;
    Style m_style;
    float m_totalTime;

    sf::Color m_bodyColor;
    sf::Color m_coreColor;
    sf::Color m_glowColor;
    sf::Color m_outerGlowColor;
    sf::Color m_tipColor;
    sf::Color m_trailColor;
};
