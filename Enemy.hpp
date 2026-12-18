#pragma once

#include <SFML/Graphics.hpp>

class Enemy
{
public:
    enum class Type
    {
        Drone,    // ANGER
        Fighter,  // JEALOUSY
        Tank      // GREED placeholder
    };

    Enemy(Type type, sf::Vector2f position, float speedMultiplier = 1.f);

    void update(sf::Time dt);
    void draw(sf::RenderWindow& window) const;

    sf::Vector2f getPosition() const;
    float getCollisionRadius() const;

    bool isActive() const;
    void deactivate();

    void takeDamage(int damage);

    int getHealth() const;
    int getScoreValue() const;
    Type getType() const;
    sf::Color getColor() const;

    bool canShoot() const;
    void resetShootCooldown();
    sf::Vector2f getGunPosition() const;

private:
    void buildShape();
    void syncPositions();

private:
    Type m_type;

    sf::Vector2f m_position;
    float m_speed;
    float m_collisionRadius;

    int m_health;
    int m_maxHealth;
    int m_scoreValue;

    bool m_active;

    float m_sineAmplitude;
    float m_sineFrequency;
    float m_timeAlive;
    float m_startX;

    float m_hitFlashTimer;
    float m_idleWobble;
    float m_visualScale;

    float m_shootTimer;
    float m_shootCooldown;

    sf::Color m_color;
    sf::Color m_colorDark;
    sf::Color m_colorLight;
    sf::Color m_colorFlash;

    sf::CircleShape m_auraOuter;
    sf::CircleShape m_auraInner;

    sf::CircleShape m_heartAuraOuter;
    sf::CircleShape m_heartAuraMid;
    sf::CircleShape m_heartAuraInner;

    sf::CircleShape m_coreGlow;
    sf::CircleShape m_coreDot;

    sf::ConvexShape m_bodyOuter;
    sf::ConvexShape m_body;
    sf::ConvexShape m_bodyInner;

    sf::ConvexShape m_leftWing;
    sf::ConvexShape m_rightWing;

    sf::ConvexShape m_leftBlade;
    sf::ConvexShape m_rightBlade;
    sf::ConvexShape m_lowerBlade;
    sf::ConvexShape m_topSpear;

    sf::ConvexShape m_redCrackCenter;
    sf::ConvexShape m_redCrackLeft;
    sf::ConvexShape m_redCrackRight;

    sf::CircleShape m_leftRedGlow;
    sf::CircleShape m_rightRedGlow;

    sf::CircleShape m_armorRing;
    sf::CircleShape m_armorRingInner;
    sf::ConvexShape m_turret;
};
