#include "Player.hpp"
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <string>

static constexpr float PLAYER_SPEED        = 460.f;
static constexpr float SHOOT_COOLDOWN      = 0.13f;
static constexpr float INVINCIBLE_DURATION = 2.5f;
static constexpr int   START_LIVES         = 5;
static constexpr float COLLISION_RADIUS    = 14.f;
static constexpr float BOUNDARY_MARGIN     = 30.f;

// Compact procedural fallback/effect size.
static constexpr float S = 0.72f;

// Dedicated rendered sprite scale by level. Gameplay collision/hitbox remains unchanged.
// Kept file-local because only Player.cpp is being modified.
static float getCurrentShipScaleForLevel(int level)
{
    switch (std::clamp(level, 1, 5))
    {
        case 1: return 0.26f;
        case 2: return 0.21f;
        case 3: return 0.24f;
        case 4: return 0.27f;
        case 5: return 0.30f;
        default: return 0.12f;
    }
}

static constexpr float BREATHE_SPEED = 1.10f;
static constexpr float BREATHE_MIN   = 0.992f;
static constexpr float BREATHE_MAX   = 1.010f;

namespace pal
{
    static const sf::Color shadow      {2, 4, 10, 235};
    static const sf::Color navyPanel   {13, 30, 58, 255};
    static const sf::Color steel       {52, 88, 135, 248};
    static const sf::Color silver      {126, 171, 218, 245};
    static const sf::Color brightEdge  {190, 220, 245, 235};

    static const sf::Color gold        {238, 128, 28, 170};
    static const sf::Color goldBright  {255, 164, 42, 210};

    static const sf::Color cyan        {0, 220, 255, 220};
    static const sf::Color cyanDim     {0, 170, 255, 105};
    static const sf::Color coreBlue    {50, 190, 255, 245};
    static const sf::Color coreWhite   {235, 250, 255, 255};

    static const sf::Color flameBlue   {0, 145, 255, 215};
    static const sf::Color flameWhite  {190, 245, 255, 255};
}

static void setConvex(sf::ConvexShape& shape, std::initializer_list<sf::Vector2f> pts)
{
    shape.setPointCount(pts.size());
    std::size_t i = 0;
    for (const auto& p : pts)
        shape.setPoint(i++, p);
}

Player::Player(float startX, float startY)
    : m_position(startX, startY)
    , m_speed(PLAYER_SPEED)
    , m_collisionRadius(COLLISION_RADIUS)
    , m_lives(START_LIVES)
    , m_invincible(false)
    , m_invincibleTimer(0.f)
    , m_shootCooldown(SHOOT_COOLDOWN)
    , m_shootTimer(0.f)
    , m_totalTime(0.f)
    , m_thrusterFlicker(0.f)
    , m_breatheScale(1.f)
    , m_shipLevel(1)
    , m_shipSprite(m_shipTextures[0])  // will be reassigned after load
{
    // Load all 5 ship textures
    m_textureLoaded.fill(false);
    for (int i = 0; i < 5; ++i)
    {
        std::string path = "assets/player/player_level" + std::to_string(i + 1) + ".png";
        if (m_shipTextures[i].loadFromFile(path))
        {
            m_textureLoaded[i] = true;
        }
        else
        {
            std::cerr << "[Player] Warning: Failed to load texture: " << path << "\n";
        }
    }

    // Apply level 1 texture to the sprite if available
    if (m_textureLoaded[0])
    {
        m_shipSprite = sf::Sprite(m_shipTextures[0]);
        applyShipTexture();
    }

    buildShipShape();
}

// --------------------------------------------------------------------------
// Ship level API
// --------------------------------------------------------------------------

void Player::setShipLevel(int level)
{
    m_shipLevel = std::clamp(level, 1, 5);
    applyShipTexture();
}

int Player::getShipLevel() const
{
    return m_shipLevel;
}

int Player::getWeaponLevel() const
{
    return m_shipLevel;
}

void Player::applyShipTexture()
{
    int idx = m_shipLevel - 1;
    if (!m_textureLoaded[idx])
        return; // fallback: keep whatever was set previously (or the procedural ship)

    m_shipSprite.setTexture(m_shipTextures[idx]);

    // Reset origin to center of the texture
    sf::Vector2u texSize = m_shipTextures[idx].getSize();
    m_shipSprite.setOrigin({static_cast<float>(texSize.x) / 2.f,
                            static_cast<float>(texSize.y) / 2.f});

    // Apply dedicated sprite size while preserving breathing animation.
    float scale = getCurrentShipScaleForLevel(m_shipLevel) * m_breatheScale;
    m_shipSprite.setScale({scale, scale});

    // Position to current player position
    m_shipSprite.setPosition(m_position);
}

// --------------------------------------------------------------------------

void Player::buildShipShape()
{
    m_softAura.setRadius(34.f * S);
    m_softAura.setOrigin({34.f * S, 34.f * S});
    m_softAura.setFillColor(sf::Color(0, 150, 255, 7));

    m_coreGlow.setRadius(15.f * S);
    m_coreGlow.setOrigin({15.f * S, 15.f * S});
    m_coreGlow.setFillColor(sf::Color(0, 175, 255, 35));

    m_thrusterGlow.setRadius(18.f * S);
    m_thrusterGlow.setOrigin({18.f * S, 18.f * S});
    m_thrusterGlow.setFillColor(sf::Color(0, 150, 255, 38));

    setConvex(m_thrusterOuter, {
        {-5.2f*S, 31.f*S}, {5.2f*S, 31.f*S}, {2.8f*S, 39.f*S}, {-2.8f*S, 39.f*S}
    });
    m_thrusterOuter.setFillColor(pal::flameBlue);

    setConvex(m_thrusterInner, {
        {-2.2f*S, 31.f*S}, {2.2f*S, 31.f*S}, {1.1f*S, 36.5f*S}, {-1.1f*S, 36.5f*S}
    });
    m_thrusterInner.setFillColor(pal::flameWhite);

    setConvex(m_leftWingShadow, {
        {-8.f*S, -2.f*S}, {-54.f*S, 24.f*S}, {-42.f*S, 54.f*S},
        {-18.f*S, 34.f*S}, {-8.f*S, 13.f*S}
    });
    m_leftWingShadow.setFillColor(pal::shadow);

    setConvex(m_rightWingShadow, {
        {8.f*S, -2.f*S}, {54.f*S, 24.f*S}, {42.f*S, 54.f*S},
        {18.f*S, 34.f*S}, {8.f*S, 13.f*S}
    });
    m_rightWingShadow.setFillColor(pal::shadow);

    setConvex(m_leftWing, {
        {-14.f*S, 3.f*S}, {-48.f*S, 24.f*S}, {-39.f*S, 45.f*S}, {-19.f*S, 30.f*S}
    });
    m_leftWing.setFillColor(pal::steel);

    setConvex(m_rightWing, {
        {14.f*S, 3.f*S}, {48.f*S, 24.f*S}, {39.f*S, 45.f*S}, {19.f*S, 30.f*S}
    });
    m_rightWing.setFillColor(pal::steel);

    setConvex(m_leftWingHighlight, {
        {-19.f*S, 8.f*S}, {-40.f*S, 24.f*S}, {-34.f*S, 30.f*S}, {-21.f*S, 20.f*S}
    });
    m_leftWingHighlight.setFillColor(sf::Color(190, 205, 225, 150));

    setConvex(m_rightWingHighlight, {
        {19.f*S, 8.f*S}, {40.f*S, 24.f*S}, {34.f*S, 30.f*S}, {21.f*S, 20.f*S}
    });
    m_rightWingHighlight.setFillColor(sf::Color(210, 225, 240, 155));

    setConvex(m_leftCyanStrip, {
        {-28.f*S, 30.f*S}, {-43.f*S, 38.f*S}, {-41.f*S, 41.f*S}, {-27.f*S, 34.f*S}
    });
    m_leftCyanStrip.setFillColor(pal::goldBright);

    setConvex(m_rightCyanStrip, {
        {28.f*S, 30.f*S}, {43.f*S, 38.f*S}, {41.f*S, 41.f*S}, {27.f*S, 34.f*S}
    });
    m_rightCyanStrip.setFillColor(pal::goldBright);

    setConvex(m_bodyShadow, {
        {0.f, -63.f*S}, {18.f*S, -28.f*S}, {16.f*S, 20.f*S},
        {8.f*S, 48.f*S}, {0.f, 58.f*S}, {-8.f*S, 48.f*S},
        {-16.f*S, 20.f*S}, {-18.f*S, -28.f*S}
    });
    m_bodyShadow.setFillColor(sf::Color(1, 3, 9, 245));

    setConvex(m_bodyMain, {
        {0.f, -60.f*S}, {14.f*S, -27.f*S}, {13.f*S, 18.f*S},
        {6.5f*S, 42.f*S}, {0.f, 51.f*S}, {-6.5f*S, 42.f*S},
        {-13.f*S, 18.f*S}, {-14.f*S, -27.f*S}
    });
    m_bodyMain.setFillColor(pal::navyPanel);
    m_bodyMain.setOutlineColor(sf::Color(0, 180, 255, 95));
    m_bodyMain.setOutlineThickness(0.7f);

    setConvex(m_bodySilver, {
        {0.f, -50.f*S}, {8.f*S, -20.f*S}, {6.5f*S, 7.f*S},
        {0.f, 20.f*S}, {-6.5f*S, 7.f*S}, {-8.f*S, -20.f*S}
    });
    m_bodySilver.setFillColor(pal::silver);

    setConvex(m_centerGoldSpine, {
        {0.f, -58.f*S}, {3.5f*S, -28.f*S}, {2.5f*S, 33.f*S},
        {0.f, 45.f*S}, {-2.5f*S, 33.f*S}, {-3.5f*S, -28.f*S}
    });
    m_centerGoldSpine.setFillColor(sf::Color(24, 88, 150, 210));

    setConvex(m_centerEnergyLine, {
        {0.f, -37.f*S}, {1.5f*S, -8.f*S}, {1.2f*S, 27.f*S},
        {0.f, 37.f*S}, {-1.2f*S, 27.f*S}, {-1.5f*S, -8.f*S}
    });
    m_centerEnergyLine.setFillColor(sf::Color(0, 220, 255, 135));

    setConvex(m_leftCrown, {
        {-5.5f*S, -30.f*S}, {-14.f*S, -57.f*S}, {-11.f*S, -25.f*S}, {-7.f*S, 3.f*S}
    });
    m_leftCrown.setFillColor(sf::Color(70, 130, 195, 220));
    m_leftCrown.setOutlineColor(sf::Color(210, 165, 62, 90));
    m_leftCrown.setOutlineThickness(0.45f);

    setConvex(m_rightCrown, {
        {5.5f*S, -30.f*S}, {14.f*S, -57.f*S}, {11.f*S, -25.f*S}, {7.f*S, 3.f*S}
    });
    m_rightCrown.setFillColor(sf::Color(70, 130, 195, 220));
    m_rightCrown.setOutlineColor(sf::Color(210, 165, 62, 90));
    m_rightCrown.setOutlineThickness(0.45f);

    setConvex(m_noseSpear, {
        {0.f, -72.f*S}, {7.f*S, -53.f*S}, {0.f, -42.f*S}, {-7.f*S, -53.f*S}
    });
    m_noseSpear.setFillColor(sf::Color(230, 140, 28, 230));

    setConvex(m_noseCrystal, {
        {0.f, -63.f*S}, {4.f*S, -55.f*S}, {0.f, -48.f*S}, {-4.f*S, -55.f*S}
    });
    m_noseCrystal.setFillColor(pal::cyan);

    m_coreOuter.setRadius(8.f * S);
    m_coreOuter.setOrigin({8.f * S, 8.f * S});
    m_coreOuter.setFillColor(sf::Color(5, 18, 45, 235));
    m_coreOuter.setOutlineColor(sf::Color(245, 195, 75, 135));
    m_coreOuter.setOutlineThickness(0.8f);

    m_coreInner.setRadius(5.f * S);
    m_coreInner.setOrigin({5.f * S, 5.f * S});
    m_coreInner.setFillColor(pal::coreBlue);

    m_coreHotspot.setRadius(1.8f * S);
    m_coreHotspot.setOrigin({1.8f * S, 1.8f * S});
    m_coreHotspot.setFillColor(pal::coreWhite);

    m_shieldRing.setRadius(31.f * S);
    m_shieldRing.setOrigin({31.f * S, 31.f * S});
    m_shieldRing.setPointCount(64);
    m_shieldRing.setFillColor(sf::Color::Transparent);
    m_shieldRing.setOutlineColor(sf::Color(80, 210, 255, 100));
    m_shieldRing.setOutlineThickness(2.f);

    syncPositions();
}

void Player::syncPositions()
{
    sf::Vector2f p = m_position;
    sf::Vector2f sc(m_breatheScale, m_breatheScale);

    auto apply = [&](sf::Shape& s, sf::Vector2f pos) {
        s.setPosition(pos);
        s.setScale(sc);
    };

    apply(m_softAura, p);

    apply(m_thrusterGlow, {p.x, p.y + 36.f * S});
    apply(m_thrusterOuter, p);
    apply(m_thrusterInner, p);

    apply(m_leftWingShadow, p);
    apply(m_rightWingShadow, p);
    apply(m_leftWing, p);
    apply(m_rightWing, p);
    apply(m_leftWingHighlight, p);
    apply(m_rightWingHighlight, p);
    apply(m_leftCyanStrip, p);
    apply(m_rightCyanStrip, p);

    apply(m_leftCrown, p);
    apply(m_rightCrown, p);

    apply(m_bodyShadow, p);
    apply(m_bodyMain, p);
    apply(m_bodySilver, p);
    apply(m_centerGoldSpine, p);
    apply(m_centerEnergyLine, p);

    apply(m_coreGlow, {p.x, p.y + 8.f * S});
    apply(m_coreOuter, {p.x, p.y + 8.f * S});
    apply(m_coreInner, {p.x, p.y + 8.f * S});
    apply(m_coreHotspot, {p.x, p.y + 8.f * S});
    ;
    apply(m_noseSpear, p);
    apply(m_noseCrystal, p);

    apply(m_shieldRing, p);

    // Sync sprite position and scale
    int idx = m_shipLevel - 1;
    if (m_textureLoaded[idx])
    {
        m_shipSprite.setPosition(p);
        float scale = getCurrentShipScaleForLevel(m_shipLevel) * m_breatheScale;
        m_shipSprite.setScale({scale, scale});
    }
}

void Player::updateThruster(float seconds)
{
    m_thrusterFlicker += seconds * 32.f;

    float f1 = std::sin(m_thrusterFlicker);
    float f2 = std::sin(m_thrusterFlicker * 2.7f);
    float f3 = std::sin(m_thrusterFlicker * 4.2f);

    float outerLen = (39.f + 1.8f * f1 + 0.8f * f3) * S;
    float innerLen = (36.5f + 1.2f * f2) * S;

    m_thrusterOuter.setPoint(2, {2.8f*S, outerLen});
    m_thrusterOuter.setPoint(3, {-2.8f*S, outerLen});

    m_thrusterInner.setPoint(2, {1.1f*S, innerLen});
    m_thrusterInner.setPoint(3, {-1.1f*S, innerLen});

    int outerAlpha = static_cast<int>(195.f + 42.f * f1);
    m_thrusterOuter.setFillColor(sf::Color(0, 145, 255,
        static_cast<std::uint8_t>(std::clamp(outerAlpha, 140, 235))));

    int innerAlpha = static_cast<int>(230.f + 22.f * f3);
    m_thrusterInner.setFillColor(sf::Color(190, 245, 255,
        static_cast<std::uint8_t>(std::clamp(innerAlpha, 200, 255))));

    float glow = 30.f + 18.f * f1 + 6.f * f3;
    m_thrusterGlow.setFillColor(sf::Color(0, 150, 255,
        static_cast<std::uint8_t>(std::clamp(glow, 10.f, 58.f))));
}

void Player::update(sf::Time dt, const sf::Vector2u& windowSize, const InputState& input)
{
    float seconds = dt.asSeconds();
    m_totalTime += seconds;

    sf::Vector2f dir(0.f, 0.f);
    if (input.up) dir.y -= 1.f;
    if (input.down) dir.y += 1.f;
    if (input.left) dir.x -= 1.f;
    if (input.right) dir.x += 1.f;

    float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
    if (len > 0.f) {
        dir.x /= len;
        dir.y /= len;
        m_position.x += dir.x * m_speed * seconds;
        m_position.y += dir.y * m_speed * seconds;
    }

    float w = static_cast<float>(windowSize.x);
    float h = static_cast<float>(windowSize.y);
    m_position.x = std::clamp(m_position.x, BOUNDARY_MARGIN, w - BOUNDARY_MARGIN);
    m_position.y = std::clamp(m_position.y, BOUNDARY_MARGIN, h - BOUNDARY_MARGIN);

    float breathe = std::sin(m_totalTime * BREATHE_SPEED * 2.f * 3.14159f);
    m_breatheScale = BREATHE_MIN + (BREATHE_MAX - BREATHE_MIN) * (breathe * 0.5f + 0.5f);

    syncPositions();
    updateThruster(seconds);

    float auraAlpha = 5.f + 3.f * std::sin(m_totalTime * 2.0f);
    m_softAura.setFillColor(sf::Color(0, 150, 255,
        static_cast<std::uint8_t>(std::clamp(auraAlpha, 2.f, 10.f))));

    float corePulse = 220.f + 35.f * std::sin(m_totalTime * 4.4f);
    m_coreInner.setFillColor(sf::Color(50, 190, 255,
        static_cast<std::uint8_t>(std::clamp(corePulse, 180.f, 255.f))));

    float coreGlow = 28.f + 16.f * std::sin(m_totalTime * 3.1f);
    m_coreGlow.setFillColor(sf::Color(0, 175, 255,
        static_cast<std::uint8_t>(std::clamp(coreGlow, 10.f, 52.f))));

    float crystalA = 185.f + 45.f * std::sin(m_totalTime * 5.5f);
    m_noseCrystal.setFillColor(sf::Color(0, 220, 255,
        static_cast<std::uint8_t>(std::clamp(crystalA, 145.f, 255.f))));

    float lineA = 105.f + 55.f * std::sin(m_totalTime * 2.3f);
    m_centerEnergyLine.setFillColor(sf::Color(0, 220, 255,
        static_cast<std::uint8_t>(std::clamp(lineA, 70.f, 165.f))));

    if (m_shootTimer > 0.f)
        m_shootTimer -= seconds;

    if (m_invincible) {
        m_invincibleTimer -= seconds;
        if (m_invincibleTimer <= 0.f)
            m_invincible = false;

        float shieldAlpha = 75.f + 65.f * std::sin(m_totalTime * 9.f);
        m_shieldRing.setOutlineColor(sf::Color(80, 210, 255,
            static_cast<std::uint8_t>(std::clamp(shieldAlpha, 0.f, 255.f))));
    }
}

void Player::draw(sf::RenderWindow& window) const
{
    if (m_invincible)
        window.draw(m_shieldRing);

    window.draw(m_softAura);

    window.draw(m_thrusterGlow);

    // Draw sprite hull if texture loaded; else fall through to procedural shapes.
    // The procedural flame geometry is only used with the fallback ship so it
    // cannot create long vertical cyan rods beneath imported sprite ships.
    int idx = m_shipLevel - 1;
    if (m_textureLoaded[idx])
    {
        window.draw(m_shipSprite);
    }
    else
    {
        window.draw(m_thrusterOuter);
        window.draw(m_thrusterInner);

        window.draw(m_leftWingShadow);
        window.draw(m_rightWingShadow);
        window.draw(m_leftWing);
        window.draw(m_rightWing);
        window.draw(m_leftWingHighlight);
        window.draw(m_rightWingHighlight);
        window.draw(m_leftCyanStrip);
        window.draw(m_rightCyanStrip);

        window.draw(m_leftCrown);
        window.draw(m_rightCrown);

        window.draw(m_bodyShadow);
        window.draw(m_bodyMain);
        window.draw(m_bodySilver);
        window.draw(m_centerGoldSpine);
        window.draw(m_centerEnergyLine);

        window.draw(m_noseSpear);
        window.draw(m_noseCrystal);
    }

    window.draw(m_coreGlow);
    window.draw(m_coreOuter);
    window.draw(m_coreInner);
    window.draw(m_coreHotspot);
}

sf::Vector2f Player::getPosition() const        { return m_position; }
sf::Vector2f Player::getGunPosition() const     { return {m_position.x, m_position.y - 68.f * S}; }
sf::Vector2f Player::getLeftGunPosition() const { return {m_position.x - 20.f * S, m_position.y - 54.f * S}; }
sf::Vector2f Player::getRightGunPosition() const{ return {m_position.x + 20.f * S, m_position.y - 54.f * S}; }
float        Player::getCollisionRadius() const { return m_collisionRadius; }
bool         Player::canShoot() const           { return m_shootTimer <= 0.f; }

void Player::resetShootCooldown()
{
    switch (m_shipLevel)
    {
        case 2:
            m_shootTimer = 0.105f;
            break;
        case 3:
            m_shootTimer = 0.145f;
            break;
        case 4:
            m_shootTimer = 0.18f;
            break;
        case 5:
            m_shootTimer = 0.155f;
            break;
        case 1:
        default:
            m_shootTimer = SHOOT_COOLDOWN;
            break;
    }
}

void Player::hit()
{
    if (m_invincible) return;
    m_lives--;

    if (m_lives > 0) {
        m_invincible = true;
        m_invincibleTimer = INVINCIBLE_DURATION;
    }
}

bool Player::isAlive() const      { return m_lives > 0; }
bool Player::isInvincible() const { return m_invincible; }
int  Player::getLives() const     { return m_lives; }

void Player::reset(float x, float y)
{
    m_position = {x, y};
    m_lives = START_LIVES;
    m_invincible = false;
    m_invincibleTimer = 0.f;
    m_shootTimer = 0.f;
    m_breatheScale = 1.f;
    syncPositions();
}
