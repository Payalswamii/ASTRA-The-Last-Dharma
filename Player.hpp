#pragma once

#include <SFML/Graphics.hpp>
#include <array>

struct InputState
{
    bool up = false;
    bool down = false;
    bool left = false;
    bool right = false;
    bool shoot = false;
    bool brahmastra = false;
};

class Player
{
public:
    Player(float startX, float startY);

    void update(sf::Time dt, const sf::Vector2u& windowSize, const InputState& input);
    void draw(sf::RenderWindow& window) const;

    sf::Vector2f getPosition() const;
    sf::Vector2f getGunPosition() const;
    sf::Vector2f getLeftGunPosition() const;
    sf::Vector2f getRightGunPosition() const;
    float getCollisionRadius() const;

    bool canShoot() const;
    void resetShootCooldown();

    void hit();
    bool isAlive() const;
    bool isInvincible() const;
    int getLives() const;

    void reset(float x, float y);

    // Ship level API
    void setShipLevel(int level);
    int  getShipLevel() const;
    int  getWeaponLevel() const;

private:
    void buildShipShape();
    void syncPositions();
    void updateThruster(float seconds);
    void applyShipTexture();

private:
    sf::Vector2f m_position;
    float m_speed;
    float m_collisionRadius;

    int m_lives;
    bool m_invincible;
    float m_invincibleTimer;

    float m_shootCooldown;
    float m_shootTimer;

    float m_totalTime;
    float m_thrusterFlicker;
    float m_breatheScale;

    // Ship level
    int m_shipLevel = 1;
    std::array<sf::Texture, 5> m_shipTextures;
    sf::Sprite m_shipSprite;
    std::array<bool, 5> m_textureLoaded;

    sf::CircleShape m_softAura;
    sf::CircleShape m_coreGlow;
    sf::CircleShape m_thrusterGlow;

    sf::ConvexShape m_thrusterOuter;
    sf::ConvexShape m_thrusterInner;

    sf::ConvexShape m_leftWingShadow;
    sf::ConvexShape m_rightWingShadow;
    sf::ConvexShape m_leftWing;
    sf::ConvexShape m_rightWing;
    sf::ConvexShape m_leftWingHighlight;
    sf::ConvexShape m_rightWingHighlight;
    sf::ConvexShape m_leftCyanStrip;
    sf::ConvexShape m_rightCyanStrip;

    sf::ConvexShape m_bodyShadow;
    sf::ConvexShape m_bodyMain;
    sf::ConvexShape m_bodySilver;
    sf::ConvexShape m_centerGoldSpine;
    sf::ConvexShape m_centerEnergyLine;

    sf::ConvexShape m_leftCrown;
    sf::ConvexShape m_rightCrown;
    sf::ConvexShape m_noseSpear;
    sf::ConvexShape m_noseCrystal;

    sf::CircleShape m_coreOuter;
    sf::CircleShape m_coreInner;
    sf::CircleShape m_coreHotspot;

    sf::CircleShape m_shieldRing;
};
