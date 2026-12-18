#include "Enemy.hpp"
#include <cmath>
#include <algorithm>

static sf::Color darken(sf::Color c, int amount)
{
    return sf::Color(
        static_cast<uint8_t>(std::max(0, static_cast<int>(c.r) - amount)),
        static_cast<uint8_t>(std::max(0, static_cast<int>(c.g) - amount)),
        static_cast<uint8_t>(std::max(0, static_cast<int>(c.b) - amount)),
        c.a
    );
}

static sf::Color lighten(sf::Color c, int amount, uint8_t alpha = 255)
{
    return sf::Color(
        static_cast<uint8_t>(std::min(255, static_cast<int>(c.r) + amount)),
        static_cast<uint8_t>(std::min(255, static_cast<int>(c.g) + amount)),
        static_cast<uint8_t>(std::min(255, static_cast<int>(c.b) + amount)),
        alpha
    );
}

static sf::Color blend(sf::Color a, sf::Color b, float t)
{
    t = std::clamp(t, 0.f, 1.f);

    return sf::Color(
        static_cast<uint8_t>(a.r + t * (b.r - a.r)),
        static_cast<uint8_t>(a.g + t * (b.g - a.g)),
        static_cast<uint8_t>(a.b + t * (b.b - a.b)),
        static_cast<uint8_t>(a.a + t * (b.a - a.a))
    );
}

Enemy::Enemy(Type type, sf::Vector2f position, float speedMultiplier)
    : m_type(type)
    , m_position(position)
    , m_speed(120.f)
    , m_collisionRadius(16.f)
    , m_health(1)
    , m_maxHealth(1)
    , m_scoreValue(100)
    , m_active(true)
    , m_sineAmplitude(40.f)
    , m_sineFrequency(3.f)
    , m_timeAlive(0.f)
    , m_startX(position.x)
    , m_hitFlashTimer(0.f)
    , m_idleWobble(0.f)
    , m_visualScale(1.f)
    , m_shootTimer(0.f)
    , m_shootCooldown(999.f)
    , m_color(sf::Color::White)
    , m_colorDark(sf::Color::White)
    , m_colorLight(sf::Color::White)
    , m_colorFlash(sf::Color::White)
{
    switch (m_type)
    {
        case Type::Drone: // ANGER
            m_health = 1;
            m_maxHealth = 1;
            m_scoreValue = 100;
            m_collisionRadius = 32.f;
            m_speed = 185.f * speedMultiplier;
            m_sineAmplitude = 42.f;
            m_sineFrequency = 4.2f;
            m_visualScale = 1.30f;
            m_shootCooldown = 999.f; // temporarily disabled
            m_color = sf::Color(255, 25, 15);
            break;

        case Type::Fighter: // JEALOUSY
            m_health = 2;
            m_maxHealth = 2;
            m_scoreValue = 250;
            m_collisionRadius = 32.f;
            m_speed = 118.f * speedMultiplier;
            m_sineAmplitude = 80.f;
            m_sineFrequency = 1.6f;
            m_visualScale = 1.08f;
            // JEALOUSY attacks: starts after a brief staggered delay so the
            // whole wave does not shoot at the exact same moment.
            m_shootCooldown = 1.20f + std::fmod(std::abs(position.x * 0.013f + position.y * 0.021f), 0.80f);
            m_color = sf::Color(35, 255, 100);
            break;

        case Type::Tank: // GREED
            m_health = 4;
            m_maxHealth = 4;
            m_scoreValue = 500;
            m_collisionRadius = 24.f;
            m_speed = 75.f * speedMultiplier;
            m_sineAmplitude = 22.f;
            m_sineFrequency = 0.7f;
            m_visualScale = 1.f;
            m_shootCooldown = 999.f;
            m_color = sf::Color(224, 158, 38);
            break;
    }

    m_colorDark = darken(m_color, 100);
    m_colorLight = lighten(m_color, 70, 170);
    m_colorFlash = lighten(m_color, 110, 240);

    buildShape();
}

void Enemy::buildShape()
{
    m_auraOuter.setRadius(38.f);
    m_auraOuter.setOrigin({38.f, 38.f});
    m_auraOuter.setFillColor(sf::Color(m_color.r, m_color.g, m_color.b, 8));

    m_auraInner.setRadius(25.f);
    m_auraInner.setOrigin({25.f, 25.f});
    m_auraInner.setFillColor(sf::Color(m_color.r, m_color.g, m_color.b, 16));

    if (m_type == Type::Drone)
    {
        // ANGER: sharp black-red attacker
        m_bodyOuter.setPointCount(7);
        m_bodyOuter.setPoint(0, {0.f, 34.f});
        m_bodyOuter.setPoint(1, {9.f, 14.f});
        m_bodyOuter.setPoint(2, {8.f, -13.f});
        m_bodyOuter.setPoint(3, {0.f, -41.f});
        m_bodyOuter.setPoint(4, {-8.f, -13.f});
        m_bodyOuter.setPoint(5, {-9.f, 14.f});
        m_bodyOuter.setPoint(6, {0.f, 34.f});
        m_bodyOuter.setFillColor(sf::Color(4, 4, 8));
        m_bodyOuter.setOutlineColor(sf::Color(150, 20, 20, 140));
        m_bodyOuter.setOutlineThickness(1.1f);

        m_body.setPointCount(7);
        m_body.setPoint(0, {0.f, 28.f});
        m_body.setPoint(1, {6.5f, 11.f});
        m_body.setPoint(2, {5.5f, -11.f});
        m_body.setPoint(3, {0.f, -34.f});
        m_body.setPoint(4, {-5.5f, -11.f});
        m_body.setPoint(5, {-6.5f, 11.f});
        m_body.setPoint(6, {0.f, 28.f});
        m_body.setFillColor(sf::Color(18, 16, 22));
        m_body.setOutlineColor(sf::Color(240, 45, 30, 125));
        m_body.setOutlineThickness(0.9f);

        m_bodyInner.setPointCount(4);
        m_bodyInner.setPoint(0, {0.f, 22.f});
        m_bodyInner.setPoint(1, {3.5f, 0.f});
        m_bodyInner.setPoint(2, {0.f, -28.f});
        m_bodyInner.setPoint(3, {-3.5f, 0.f});
        m_bodyInner.setFillColor(sf::Color(58, 48, 58, 210));

        m_leftWing.setPointCount(5);
        m_leftWing.setPoint(0, {-4.f, 2.f});
        m_leftWing.setPoint(1, {-18.f, -4.f});
        m_leftWing.setPoint(2, {-47.f, 17.f});
        m_leftWing.setPoint(3, {-22.f, -14.f});
        m_leftWing.setPoint(4, {-6.f, -10.f});
        m_leftWing.setFillColor(sf::Color(8, 7, 12));
        m_leftWing.setOutlineColor(sf::Color(190, 25, 25, 100));
        m_leftWing.setOutlineThickness(0.9f);

        m_rightWing.setPointCount(5);
        m_rightWing.setPoint(0, {4.f, 2.f});
        m_rightWing.setPoint(1, {18.f, -4.f});
        m_rightWing.setPoint(2, {47.f, 17.f});
        m_rightWing.setPoint(3, {22.f, -14.f});
        m_rightWing.setPoint(4, {6.f, -10.f});
        m_rightWing.setFillColor(sf::Color(8, 7, 12));
        m_rightWing.setOutlineColor(sf::Color(190, 25, 25, 100));
        m_rightWing.setOutlineThickness(0.9f);

        m_leftBlade.setPointCount(4);
        m_leftBlade.setPoint(0, {-7.f, 10.f});
        m_leftBlade.setPoint(1, {-25.f, 31.f});
        m_leftBlade.setPoint(2, {-13.f, 4.f});
        m_leftBlade.setPoint(3, {-3.f, 3.f});
        m_leftBlade.setFillColor(sf::Color(7, 5, 9));
        m_leftBlade.setOutlineColor(sf::Color(230, 35, 25, 90));
        m_leftBlade.setOutlineThickness(0.8f);

        m_rightBlade.setPointCount(4);
        m_rightBlade.setPoint(0, {7.f, 10.f});
        m_rightBlade.setPoint(1, {25.f, 31.f});
        m_rightBlade.setPoint(2, {13.f, 4.f});
        m_rightBlade.setPoint(3, {3.f, 3.f});
        m_rightBlade.setFillColor(sf::Color(7, 5, 9));
        m_rightBlade.setOutlineColor(sf::Color(230, 35, 25, 90));
        m_rightBlade.setOutlineThickness(0.8f);

        m_topSpear.setPointCount(3);
        m_topSpear.setPoint(0, {0.f, -48.f});
        m_topSpear.setPoint(1, {5.5f, -14.f});
        m_topSpear.setPoint(2, {-5.5f, -14.f});
        m_topSpear.setFillColor(sf::Color(9, 8, 13));

        m_lowerBlade.setPointCount(3);
        m_lowerBlade.setPoint(0, {0.f, 45.f});
        m_lowerBlade.setPoint(1, {7.f, 15.f});
        m_lowerBlade.setPoint(2, {-7.f, 15.f});
        m_lowerBlade.setFillColor(sf::Color(9, 4, 6));

        m_heartAuraOuter.setRadius(15.f);
        m_heartAuraOuter.setOrigin({15.f, 15.f});
        m_heartAuraOuter.setFillColor(sf::Color(255, 0, 0, 70));

        m_heartAuraMid.setRadius(10.f);
        m_heartAuraMid.setOrigin({10.f, 10.f});
        m_heartAuraMid.setFillColor(sf::Color(255, 25, 10, 115));

        m_heartAuraInner.setRadius(6.f);
        m_heartAuraInner.setOrigin({6.f, 6.f});
        m_heartAuraInner.setFillColor(sf::Color(255, 90, 40, 175));

        m_redCrackCenter.setPointCount(4);
        m_redCrackCenter.setPoint(0, {0.f, 20.f});
        m_redCrackCenter.setPoint(1, {3.f, 5.f});
        m_redCrackCenter.setPoint(2, {0.f, -6.f});
        m_redCrackCenter.setPoint(3, {-3.f, 5.f});
        m_redCrackCenter.setFillColor(sf::Color(255, 20, 5, 230));

        m_redCrackLeft.setPointCount(3);
        m_redCrackLeft.setPoint(0, {-5.f, 5.f});
        m_redCrackLeft.setPoint(1, {-20.f, 12.f});
        m_redCrackLeft.setPoint(2, {-9.f, 1.f});
        m_redCrackLeft.setFillColor(sf::Color(255, 25, 10, 170));

        m_redCrackRight.setPointCount(3);
        m_redCrackRight.setPoint(0, {5.f, 5.f});
        m_redCrackRight.setPoint(1, {20.f, 12.f});
        m_redCrackRight.setPoint(2, {9.f, 1.f});
        m_redCrackRight.setFillColor(sf::Color(255, 25, 10, 170));

        m_coreGlow.setRadius(9.f);
        m_coreGlow.setOrigin({9.f, 9.f});
        m_coreGlow.setFillColor(sf::Color(255, 20, 5, 120));

        m_coreDot.setRadius(3.8f);
        m_coreDot.setOrigin({3.8f, 3.8f});
        m_coreDot.setFillColor(sf::Color(255, 90, 45, 245));

        m_leftRedGlow.setRadius(3.3f);
        m_leftRedGlow.setOrigin({3.3f, 3.3f});
        m_leftRedGlow.setFillColor(sf::Color(255, 25, 15, 150));

        m_rightRedGlow.setRadius(3.3f);
        m_rightRedGlow.setOrigin({3.3f, 3.3f});
        m_rightRedGlow.setFillColor(sf::Color(255, 25, 15, 150));
    }
    else if (m_type == Type::Fighter)
    {
        // JEALOUSY: readable dark green spacecraft, not abstract blob

        m_auraOuter.setRadius(34.f);
        m_auraOuter.setOrigin({34.f, 34.f});
        m_auraOuter.setFillColor(sf::Color(0, 255, 90, 9));

        m_auraInner.setRadius(23.f);
        m_auraInner.setOrigin({23.f, 23.f});
        m_auraInner.setFillColor(sf::Color(0, 255, 90, 18));

        // Main outer body: pointed spacecraft facing downward
        m_bodyOuter.setPointCount(7);
        m_bodyOuter.setPoint(0, {0.f, 34.f});      // nose toward player
        m_bodyOuter.setPoint(1, {13.f, 12.f});
        m_bodyOuter.setPoint(2, {10.f, -12.f});
        m_bodyOuter.setPoint(3, {0.f, -26.f});
        m_bodyOuter.setPoint(4, {-10.f, -12.f});
        m_bodyOuter.setPoint(5, {-13.f, 12.f});
        m_bodyOuter.setPoint(6, {0.f, 34.f});
        m_bodyOuter.setFillColor(sf::Color(4, 8, 6));
        m_bodyOuter.setOutlineColor(sf::Color(0, 255, 110, 110));
        m_bodyOuter.setOutlineThickness(1.0f);

        m_body.setPointCount(7);
        m_body.setPoint(0, {0.f, 27.f});
        m_body.setPoint(1, {9.f, 9.f});
        m_body.setPoint(2, {7.f, -10.f});
        m_body.setPoint(3, {0.f, -21.f});
        m_body.setPoint(4, {-7.f, -10.f});
        m_body.setPoint(5, {-9.f, 9.f});
        m_body.setPoint(6, {0.f, 27.f});
        m_body.setFillColor(sf::Color(14, 20, 16));
        m_body.setOutlineColor(sf::Color(80, 255, 140, 130));
        m_body.setOutlineThickness(0.8f);

        // Central toxic eye/core panel
        m_bodyInner.setPointCount(6);
        m_bodyInner.setPoint(0, {0.f, -12.f});
        m_bodyInner.setPoint(1, {9.f, -4.f});
        m_bodyInner.setPoint(2, {8.f, 8.f});
        m_bodyInner.setPoint(3, {0.f, 16.f});
        m_bodyInner.setPoint(4, {-8.f, 8.f});
        m_bodyInner.setPoint(5, {-9.f, -4.f});
        m_bodyInner.setFillColor(sf::Color(35, 165, 75, 200));

        // Big crescent/scythe wings
        m_leftWing.setPointCount(5);
        m_leftWing.setPoint(0, {-6.f, -4.f});
        m_leftWing.setPoint(1, {-25.f, -21.f});
        m_leftWing.setPoint(2, {-50.f, -14.f});
        m_leftWing.setPoint(3, {-33.f, 4.f});
        m_leftWing.setPoint(4, {-8.f, 9.f});
        m_leftWing.setFillColor(sf::Color(5, 11, 8));
        m_leftWing.setOutlineColor(sf::Color(0, 255, 100, 85));
        m_leftWing.setOutlineThickness(0.9f);

        m_rightWing.setPointCount(5);
        m_rightWing.setPoint(0, {6.f, -4.f});
        m_rightWing.setPoint(1, {25.f, -21.f});
        m_rightWing.setPoint(2, {50.f, -14.f});
        m_rightWing.setPoint(3, {33.f, 4.f});
        m_rightWing.setPoint(4, {8.f, 9.f});
        m_rightWing.setFillColor(sf::Color(5, 11, 8));
        m_rightWing.setOutlineColor(sf::Color(0, 255, 100, 85));
        m_rightWing.setOutlineThickness(0.9f);

        // Lower claw fins
        m_leftBlade.setPointCount(4);
        m_leftBlade.setPoint(0, {-8.f, 9.f});
        m_leftBlade.setPoint(1, {-28.f, 28.f});
        m_leftBlade.setPoint(2, {-14.f, 6.f});
        m_leftBlade.setPoint(3, {-4.f, 2.f});
        m_leftBlade.setFillColor(sf::Color(4, 9, 7));
        m_leftBlade.setOutlineColor(sf::Color(0, 230, 90, 70));
        m_leftBlade.setOutlineThickness(0.7f);

        m_rightBlade.setPointCount(4);
        m_rightBlade.setPoint(0, {8.f, 9.f});
        m_rightBlade.setPoint(1, {28.f, 28.f});
        m_rightBlade.setPoint(2, {14.f, 6.f});
        m_rightBlade.setPoint(3, {4.f, 2.f});
        m_rightBlade.setFillColor(sf::Color(4, 9, 7));
        m_rightBlade.setOutlineColor(sf::Color(0, 230, 90, 70));
        m_rightBlade.setOutlineThickness(0.7f);

        // Top dark spike
        m_topSpear.setPointCount(3);
        m_topSpear.setPoint(0, {0.f, -34.f});
        m_topSpear.setPoint(1, {6.f, -11.f});
        m_topSpear.setPoint(2, {-6.f, -11.f});
        m_topSpear.setFillColor(sf::Color(5, 10, 8));

        // Bottom toxic blade
        m_lowerBlade.setPointCount(3);
        m_lowerBlade.setPoint(0, {0.f, 40.f});
        m_lowerBlade.setPoint(1, {7.f, 13.f});
        m_lowerBlade.setPoint(2, {-7.f, 13.f});
        m_lowerBlade.setFillColor(sf::Color(4, 12, 7));

        // Toxic green heart glow
        m_heartAuraOuter.setRadius(15.f);
        m_heartAuraOuter.setOrigin({15.f, 15.f});
        m_heartAuraOuter.setFillColor(sf::Color(0, 255, 90, 55));

        m_heartAuraMid.setRadius(10.f);
        m_heartAuraMid.setOrigin({10.f, 10.f});
        m_heartAuraMid.setFillColor(sf::Color(80, 255, 130, 115));

        m_heartAuraInner.setRadius(6.f);
        m_heartAuraInner.setOrigin({6.f, 6.f});
        m_heartAuraInner.setFillColor(sf::Color(200, 255, 220, 180));

        // Toxic cracks
        m_redCrackCenter.setPointCount(4);
        m_redCrackCenter.setPoint(0, {0.f, 18.f});
        m_redCrackCenter.setPoint(1, {2.5f, 4.f});
        m_redCrackCenter.setPoint(2, {0.f, -7.f});
        m_redCrackCenter.setPoint(3, {-2.5f, 4.f});
        m_redCrackCenter.setFillColor(sf::Color(20, 255, 100, 210));

        m_redCrackLeft.setPointCount(3);
        m_redCrackLeft.setPoint(0, {-5.f, 4.f});
        m_redCrackLeft.setPoint(1, {-17.f, 11.f});
        m_redCrackLeft.setPoint(2, {-8.f, 0.f});
        m_redCrackLeft.setFillColor(sf::Color(40, 255, 120, 155));

        m_redCrackRight.setPointCount(3);
        m_redCrackRight.setPoint(0, {5.f, 4.f});
        m_redCrackRight.setPoint(1, {17.f, 11.f});
        m_redCrackRight.setPoint(2, {8.f, 0.f});
        m_redCrackRight.setFillColor(sf::Color(40, 255, 120, 155));

        m_coreGlow.setRadius(11.f);
        m_coreGlow.setOrigin({11.f, 11.f});
        m_coreGlow.setFillColor(sf::Color(0, 255, 100, 95));

        m_coreDot.setRadius(4.3f);
        m_coreDot.setOrigin({4.3f, 4.3f});
        m_coreDot.setFillColor(sf::Color(210, 255, 225, 240));

        m_leftRedGlow.setRadius(3.f);
        m_leftRedGlow.setOrigin({3.f, 3.f});
        m_leftRedGlow.setFillColor(sf::Color(0, 255, 110, 140));

        m_rightRedGlow.setRadius(3.f);
        m_rightRedGlow.setOrigin({3.f, 3.f});
        m_rightRedGlow.setFillColor(sf::Color(0, 255, 110, 140));
    }
    else
    {
        // GREED: corrupted golden war fortress, heavy and readable at speed.
        m_auraOuter.setRadius(37.f);
        m_auraOuter.setOrigin({37.f, 37.f});
        m_auraOuter.setFillColor(sf::Color(255, 176, 38, 9));

        m_auraInner.setRadius(25.f);
        m_auraInner.setOrigin({25.f, 25.f});
        m_auraInner.setFillColor(sf::Color(255, 190, 64, 18));

        m_leftWing.setPointCount(5);
        m_leftWing.setPoint(0, {-15.f, -15.f});
        m_leftWing.setPoint(1, {-36.f, -19.f});
        m_leftWing.setPoint(2, {-47.f, 4.f});
        m_leftWing.setPoint(3, {-32.f, 20.f});
        m_leftWing.setPoint(4, {-14.f, 13.f});
        m_leftWing.setFillColor(sf::Color(8, 7, 9));
        m_leftWing.setOutlineColor(sf::Color(190, 132, 34, 150));
        m_leftWing.setOutlineThickness(1.1f);

        m_rightWing.setPointCount(5);
        m_rightWing.setPoint(0, {15.f, -15.f});
        m_rightWing.setPoint(1, {36.f, -19.f});
        m_rightWing.setPoint(2, {47.f, 4.f});
        m_rightWing.setPoint(3, {32.f, 20.f});
        m_rightWing.setPoint(4, {14.f, 13.f});
        m_rightWing.setFillColor(sf::Color(8, 7, 9));
        m_rightWing.setOutlineColor(sf::Color(190, 132, 34, 150));
        m_rightWing.setOutlineThickness(1.1f);

        m_bodyOuter.setPointCount(8);
        m_bodyOuter.setPoint(0, {0.f, -37.f});
        m_bodyOuter.setPoint(1, {25.f, -28.f});
        m_bodyOuter.setPoint(2, {36.f, -8.f});
        m_bodyOuter.setPoint(3, {31.f, 21.f});
        m_bodyOuter.setPoint(4, {0.f, 37.f});
        m_bodyOuter.setPoint(5, {-31.f, 21.f});
        m_bodyOuter.setPoint(6, {-36.f, -8.f});
        m_bodyOuter.setPoint(7, {-25.f, -28.f});
        m_bodyOuter.setFillColor(sf::Color(4, 4, 6));
        m_bodyOuter.setOutlineColor(sf::Color(244, 176, 45, 165));
        m_bodyOuter.setOutlineThickness(1.2f);

        m_body.setPointCount(8);
        m_body.setPoint(0, {0.f, -30.f});
        m_body.setPoint(1, {20.f, -22.f});
        m_body.setPoint(2, {28.f, -6.f});
        m_body.setPoint(3, {23.f, 17.f});
        m_body.setPoint(4, {0.f, 29.f});
        m_body.setPoint(5, {-23.f, 17.f});
        m_body.setPoint(6, {-28.f, -6.f});
        m_body.setPoint(7, {-20.f, -22.f});
        m_body.setFillColor(sf::Color(13, 11, 13));
        m_body.setOutlineColor(sf::Color(154, 102, 26, 185));
        m_body.setOutlineThickness(1.0f);

        m_bodyInner.setPointCount(6);
        m_bodyInner.setPoint(0, {0.f, -23.f});
        m_bodyInner.setPoint(1, {13.f, -10.f});
        m_bodyInner.setPoint(2, {10.f, 13.f});
        m_bodyInner.setPoint(3, {0.f, 23.f});
        m_bodyInner.setPoint(4, {-10.f, 13.f});
        m_bodyInner.setPoint(5, {-13.f, -10.f});
        m_bodyInner.setFillColor(sf::Color(96, 67, 22, 225));
        m_bodyInner.setOutlineColor(sf::Color(255, 190, 58, 150));
        m_bodyInner.setOutlineThickness(0.8f);

        m_leftBlade.setPointCount(4);
        m_leftBlade.setPoint(0, {-26.f, 14.f});
        m_leftBlade.setPoint(1, {-40.f, 30.f});
        m_leftBlade.setPoint(2, {-22.f, 25.f});
        m_leftBlade.setPoint(3, {-13.f, 10.f});
        m_leftBlade.setFillColor(sf::Color(10, 8, 10));
        m_leftBlade.setOutlineColor(sf::Color(210, 150, 42, 130));
        m_leftBlade.setOutlineThickness(0.8f);

        m_rightBlade.setPointCount(4);
        m_rightBlade.setPoint(0, {26.f, 14.f});
        m_rightBlade.setPoint(1, {40.f, 30.f});
        m_rightBlade.setPoint(2, {22.f, 25.f});
        m_rightBlade.setPoint(3, {13.f, 10.f});
        m_rightBlade.setFillColor(sf::Color(10, 8, 10));
        m_rightBlade.setOutlineColor(sf::Color(210, 150, 42, 130));
        m_rightBlade.setOutlineThickness(0.8f);

        m_topSpear.setPointCount(4);
        m_topSpear.setPoint(0, {0.f, -45.f});
        m_topSpear.setPoint(1, {10.f, -27.f});
        m_topSpear.setPoint(2, {0.f, -22.f});
        m_topSpear.setPoint(3, {-10.f, -27.f});
        m_topSpear.setFillColor(sf::Color(25, 19, 12));
        m_topSpear.setOutlineColor(sf::Color(225, 164, 47, 130));
        m_topSpear.setOutlineThickness(0.7f);

        m_lowerBlade.setPointCount(3);
        m_lowerBlade.setPoint(0, {0.f, 42.f});
        m_lowerBlade.setPoint(1, {10.f, 21.f});
        m_lowerBlade.setPoint(2, {-10.f, 21.f});
        m_lowerBlade.setFillColor(sf::Color(8, 6, 8));
        m_lowerBlade.setOutlineColor(sf::Color(210, 145, 37, 120));
        m_lowerBlade.setOutlineThickness(0.7f);

        m_heartAuraOuter.setRadius(15.f);
        m_heartAuraOuter.setOrigin({15.f, 15.f});
        m_heartAuraOuter.setFillColor(sf::Color(255, 155, 18, 48));

        m_heartAuraMid.setRadius(10.f);
        m_heartAuraMid.setOrigin({10.f, 10.f});
        m_heartAuraMid.setFillColor(sf::Color(255, 185, 44, 92));

        m_heartAuraInner.setRadius(5.8f);
        m_heartAuraInner.setOrigin({5.8f, 5.8f});
        m_heartAuraInner.setFillColor(sf::Color(255, 219, 111, 160));

        m_redCrackCenter.setPointCount(5);
        m_redCrackCenter.setPoint(0, {-1.7f, -18.f});
        m_redCrackCenter.setPoint(1, {2.6f, -7.f});
        m_redCrackCenter.setPoint(2, {-1.f, 1.f});
        m_redCrackCenter.setPoint(3, {3.f, 14.f});
        m_redCrackCenter.setPoint(4, {-2.8f, 4.f});
        m_redCrackCenter.setFillColor(sf::Color(255, 190, 45, 220));

        m_redCrackLeft.setPointCount(4);
        m_redCrackLeft.setPoint(0, {-8.f, -8.f});
        m_redCrackLeft.setPoint(1, {-24.f, -4.f});
        m_redCrackLeft.setPoint(2, {-13.f, 1.f});
        m_redCrackLeft.setPoint(3, {-22.f, 10.f});
        m_redCrackLeft.setFillColor(sf::Color(255, 172, 36, 155));

        m_redCrackRight.setPointCount(4);
        m_redCrackRight.setPoint(0, {8.f, -8.f});
        m_redCrackRight.setPoint(1, {24.f, -4.f});
        m_redCrackRight.setPoint(2, {13.f, 1.f});
        m_redCrackRight.setPoint(3, {22.f, 10.f});
        m_redCrackRight.setFillColor(sf::Color(255, 172, 36, 155));

        m_coreGlow.setRadius(12.f);
        m_coreGlow.setOrigin({12.f, 12.f});
        m_coreGlow.setFillColor(sf::Color(255, 156, 24, 92));

        m_coreDot.setRadius(4.6f);
        m_coreDot.setOrigin({4.6f, 4.6f});
        m_coreDot.setFillColor(sf::Color(255, 224, 126, 230));

        m_leftRedGlow.setRadius(3.2f);
        m_leftRedGlow.setOrigin({3.2f, 3.2f});
        m_leftRedGlow.setFillColor(sf::Color(255, 176, 40, 115));

        m_rightRedGlow.setRadius(3.2f);
        m_rightRedGlow.setOrigin({3.2f, 3.2f});
        m_rightRedGlow.setFillColor(sf::Color(255, 176, 40, 115));
    }

    syncPositions();
}

void Enemy::syncPositions()
{
    float s = (m_type == Type::Drone || m_type == Type::Fighter) ? m_visualScale : 1.f;

    m_auraOuter.setPosition(m_position);
    m_auraInner.setPosition(m_position);

    m_bodyOuter.setPosition(m_position);
    m_body.setPosition(m_position);
    m_bodyInner.setPosition(m_position);

    m_leftWing.setPosition(m_position);
    m_rightWing.setPosition(m_position);

    m_leftBlade.setPosition(m_position);
    m_rightBlade.setPosition(m_position);
    m_lowerBlade.setPosition(m_position);
    m_topSpear.setPosition(m_position);

    m_heartAuraOuter.setPosition(m_position);
    m_heartAuraMid.setPosition(m_position);
    m_heartAuraInner.setPosition(m_position);

    m_redCrackCenter.setPosition(m_position);
    m_redCrackLeft.setPosition(m_position);
    m_redCrackRight.setPosition(m_position);

    m_coreGlow.setPosition(m_position);
    m_coreDot.setPosition(m_position);

    if (m_type == Type::Drone)
    {
        m_leftRedGlow.setPosition({m_position.x - 19.f * s, m_position.y + 7.f * s});
        m_rightRedGlow.setPosition({m_position.x + 19.f * s, m_position.y + 7.f * s});
    }
    else if (m_type == Type::Fighter)
    {
        m_leftRedGlow.setPosition({m_position.x - 18.f * s, m_position.y + 7.f * s});
        m_rightRedGlow.setPosition({m_position.x + 18.f * s, m_position.y + 7.f * s});
    }
    else
    {
        m_leftRedGlow.setPosition({m_position.x - 23.f * s, m_position.y - 2.f * s});
        m_rightRedGlow.setPosition({m_position.x + 23.f * s, m_position.y - 2.f * s});
    }

    m_auraOuter.setScale({s, s});
    m_auraInner.setScale({s, s});

    m_bodyOuter.setScale({s, s});
    m_body.setScale({s, s});
    m_bodyInner.setScale({s, s});

    m_leftWing.setScale({s, s});
    m_rightWing.setScale({s, s});

    m_leftBlade.setScale({s, s});
    m_rightBlade.setScale({s, s});
    m_lowerBlade.setScale({s, s});
    m_topSpear.setScale({s, s});

    m_heartAuraOuter.setScale({s, s});
    m_heartAuraMid.setScale({s, s});
    m_heartAuraInner.setScale({s, s});

    m_redCrackCenter.setScale({s, s});
    m_redCrackLeft.setScale({s, s});
    m_redCrackRight.setScale({s, s});

    m_coreGlow.setScale({s, s});
    m_coreDot.setScale({s, s});
    m_leftRedGlow.setScale({s, s});
    m_rightRedGlow.setScale({s, s});
}

void Enemy::update(sf::Time dt)
{
    if (!m_active)
        return;

    float seconds = dt.asSeconds();
    m_timeAlive += seconds;

    // Only the Level 2 JEALOUSY fighter currently uses active attacks.
    // Anger and Greed remain movement-only to avoid changing their balance.
    if (m_type == Type::Fighter)
        m_shootTimer += seconds;

    m_position.y += m_speed * seconds;

    if (m_type == Type::Drone)
    {
        float angerTwitch = std::sin(m_timeAlive * 9.5f) * 6.f;
        m_position.x = m_startX
            + m_sineAmplitude * std::sin(m_timeAlive * m_sineFrequency)
            + angerTwitch;
    }
    else if (m_type == Type::Fighter)
    {
        float stalk =
            std::sin(m_timeAlive * 2.2f) * 50.f +
            std::sin(m_timeAlive * 4.8f) * 14.f;

        m_position.x = m_startX + stalk;
    }
    else
    {
        m_position.x = m_startX
            + m_sineAmplitude * std::sin(m_timeAlive * m_sineFrequency);
    }

    syncPositions();

    float wobbleRange =
        (m_type == Type::Drone) ? 6.f :
        (m_type == Type::Fighter) ? 7.f : 2.5f;

    float wobbleSpeed =
        (m_type == Type::Drone) ? 6.4f :
        (m_type == Type::Fighter) ? 2.6f : 1.5f;

    m_idleWobble = wobbleRange * std::sin(m_timeAlive * wobbleSpeed);
    sf::Angle rot = sf::degrees(m_idleWobble);

    m_bodyOuter.setRotation(rot);
    m_body.setRotation(rot);
    m_bodyInner.setRotation(rot);

    m_leftWing.setRotation(rot);
    m_rightWing.setRotation(rot);

    m_leftBlade.setRotation(rot);
    m_rightBlade.setRotation(rot);
    m_lowerBlade.setRotation(rot);
    m_topSpear.setRotation(rot);

    m_redCrackCenter.setRotation(rot);
    m_redCrackLeft.setRotation(rot);
    m_redCrackRight.setRotation(rot);

    float pulse = 0.5f + 0.5f * std::sin(m_timeAlive * 7.5f);
    float hardPulse = 0.5f + 0.5f * std::sin(m_timeAlive * 12.f);

    if (m_type == Type::Drone)
    {
        m_auraOuter.setFillColor(sf::Color(m_color.r, m_color.g, m_color.b,
            static_cast<uint8_t>(8.f + pulse * 13.f)));

        m_auraInner.setFillColor(sf::Color(m_color.r, m_color.g, m_color.b,
            static_cast<uint8_t>(15.f + pulse * 24.f)));

        m_heartAuraOuter.setFillColor(sf::Color(255, 0, 0,
            static_cast<uint8_t>(45.f + pulse * 60.f)));

        m_heartAuraMid.setFillColor(sf::Color(255, 25, 10,
            static_cast<uint8_t>(75.f + pulse * 95.f)));

        m_heartAuraInner.setFillColor(sf::Color(255, 95, 45,
            static_cast<uint8_t>(125.f + hardPulse * 105.f)));

        m_coreGlow.setFillColor(sf::Color(255, 20, 5,
            static_cast<uint8_t>(100.f + pulse * 110.f)));

        m_coreDot.setFillColor(sf::Color(255, 115, 70,
            static_cast<uint8_t>(190.f + hardPulse * 65.f)));

        m_leftRedGlow.setFillColor(sf::Color(255, 30, 15,
            static_cast<uint8_t>(95.f + pulse * 95.f)));

        m_rightRedGlow.setFillColor(sf::Color(255, 30, 15,
            static_cast<uint8_t>(95.f + pulse * 95.f)));
    }
    else if (m_type == Type::Fighter)
    {
        float toxicPulse = 0.5f + 0.5f * std::sin(m_timeAlive * 4.6f);

        m_auraOuter.setFillColor(sf::Color(0, 255, 90,
            static_cast<uint8_t>(6.f + toxicPulse * 13.f)));

        m_auraInner.setFillColor(sf::Color(0, 255, 90,
            static_cast<uint8_t>(14.f + toxicPulse * 22.f)));

        m_heartAuraOuter.setFillColor(sf::Color(0, 255, 90,
            static_cast<uint8_t>(38.f + toxicPulse * 58.f)));

        m_heartAuraMid.setFillColor(sf::Color(80, 255, 130,
            static_cast<uint8_t>(68.f + toxicPulse * 82.f)));

        m_heartAuraInner.setFillColor(sf::Color(200, 255, 220,
            static_cast<uint8_t>(115.f + toxicPulse * 95.f)));

        m_coreGlow.setFillColor(sf::Color(0, 255, 110,
            static_cast<uint8_t>(80.f + toxicPulse * 85.f)));

        m_coreDot.setFillColor(sf::Color(220, 255, 230,
            static_cast<uint8_t>(170.f + toxicPulse * 75.f)));

        m_leftRedGlow.setFillColor(sf::Color(0, 255, 120,
            static_cast<uint8_t>(85.f + toxicPulse * 65.f)));

        m_rightRedGlow.setFillColor(sf::Color(0, 255, 120,
            static_cast<uint8_t>(85.f + toxicPulse * 65.f)));
    }
    else
    {
        float goldPulse = 0.5f + 0.5f * std::sin(m_timeAlive * 3.2f);
        float corePulse = 0.5f + 0.5f * std::sin(m_timeAlive * 8.4f);

        m_auraOuter.setFillColor(sf::Color(255, 170, 32,
            static_cast<uint8_t>(6.f + goldPulse * 14.f)));

        m_auraInner.setFillColor(sf::Color(255, 190, 64,
            static_cast<uint8_t>(14.f + goldPulse * 24.f)));

        m_heartAuraOuter.setFillColor(sf::Color(255, 150, 20,
            static_cast<uint8_t>(34.f + goldPulse * 50.f)));

        m_heartAuraMid.setFillColor(sf::Color(255, 185, 44,
            static_cast<uint8_t>(66.f + goldPulse * 70.f)));

        m_heartAuraInner.setFillColor(sf::Color(255, 220, 112,
            static_cast<uint8_t>(125.f + corePulse * 90.f)));

        m_coreGlow.setFillColor(sf::Color(255, 155, 24,
            static_cast<uint8_t>(82.f + goldPulse * 85.f)));

        m_coreDot.setFillColor(sf::Color(255, 226, 128,
            static_cast<uint8_t>(180.f + corePulse * 70.f)));

        m_leftRedGlow.setFillColor(sf::Color(255, 176, 40,
            static_cast<uint8_t>(72.f + goldPulse * 72.f)));

        m_rightRedGlow.setFillColor(sf::Color(255, 176, 40,
            static_cast<uint8_t>(72.f + goldPulse * 72.f)));
    }

    if (m_hitFlashTimer > 0.f)
    {
        m_hitFlashTimer -= seconds;

        float flashT = std::clamp(m_hitFlashTimer / 0.145f, 0.f, 1.f);
        sf::Color flashColor = blend(m_color, m_colorFlash, flashT);

        m_body.setFillColor(flashColor);
        m_bodyInner.setFillColor(lighten(flashColor, 50, 220));
        m_coreDot.setFillColor(sf::Color(255, 255, 230, 255));
        m_auraInner.setFillColor(sf::Color(m_colorFlash.r, m_colorFlash.g, m_colorFlash.b,
            static_cast<uint8_t>(45.f + flashT * 95.f)));
        m_auraOuter.setFillColor(sf::Color(m_colorFlash.r, m_colorFlash.g, m_colorFlash.b,
            static_cast<uint8_t>(18.f + flashT * 45.f)));
    }
    else
    {
        if (m_type == Type::Drone)
        {
            m_body.setFillColor(sf::Color(18, 16, 22));
            m_bodyInner.setFillColor(sf::Color(58, 48, 58, 210));
        }
        else if (m_type == Type::Fighter)
        {
            m_body.setFillColor(sf::Color(14, 20, 16));
            m_bodyInner.setFillColor(sf::Color(35, 165, 75, 200));
        }
        else
        {
            m_body.setFillColor(sf::Color(13, 11, 13));
            m_bodyInner.setFillColor(sf::Color(96, 67, 22, 225));
        }
    }

    if (m_position.y > 800.f)
        m_active = false;
}

void Enemy::draw(sf::RenderWindow& window) const
{
    if (!m_active)
        return;

    window.draw(m_auraOuter);
    window.draw(m_auraInner);

    if (m_type == Type::Drone || m_type == Type::Fighter || m_type == Type::Tank)
    {
        window.draw(m_leftWing);
        window.draw(m_rightWing);
        window.draw(m_leftBlade);
        window.draw(m_rightBlade);
        window.draw(m_topSpear);
        window.draw(m_lowerBlade);
    }

    window.draw(m_bodyOuter);
    window.draw(m_body);
    window.draw(m_bodyInner);

    if (m_type == Type::Drone || m_type == Type::Fighter || m_type == Type::Tank)
    {
        window.draw(m_heartAuraOuter);
        window.draw(m_heartAuraMid);
        window.draw(m_heartAuraInner);

        window.draw(m_redCrackLeft);
        window.draw(m_redCrackRight);
        window.draw(m_redCrackCenter);

        window.draw(m_leftRedGlow);
        window.draw(m_rightRedGlow);
    }

    window.draw(m_coreGlow);
    window.draw(m_coreDot);
}

sf::Vector2f Enemy::getPosition() const
{
    return m_position;
}

float Enemy::getCollisionRadius() const
{
    return m_collisionRadius;
}

bool Enemy::isActive() const
{
    return m_active;
}

void Enemy::deactivate()
{
    m_active = false;
}

void Enemy::takeDamage(int damage)
{
    m_health -= damage;

    if (m_health <= 0)
        m_active = false;
    else
        m_hitFlashTimer = 0.145f;
}

int Enemy::getHealth() const
{
    return m_health;
}

int Enemy::getScoreValue() const
{
    return m_scoreValue;
}

Enemy::Type Enemy::getType() const
{
    return m_type;
}

sf::Color Enemy::getColor() const
{
    return m_color;
}

bool Enemy::canShoot() const
{
    return m_active &&
           m_type == Type::Fighter &&
           m_timeAlive >= 1.10f &&
           m_position.y > 18.f &&
           m_shootTimer >= m_shootCooldown;
}

void Enemy::resetShootCooldown()
{
    m_shootTimer = 0.f;

    if (m_type == Type::Fighter)
    {
        // Lightweight deterministic timing variation: no extra RNG stored per enemy,
        // but still prevents synchronized robotic firing.
        float variation = std::fmod(
            std::abs(m_position.x * 0.017f + m_position.y * 0.011f + m_timeAlive * 0.37f),
            1.00f
        );

        m_shootCooldown = 1.50f + variation;
    }
}

sf::Vector2f Enemy::getGunPosition() const
{
    return {m_position.x, m_position.y + 48.f};
}
