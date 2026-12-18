#include "Bullet.hpp"
#include <cmath>
#include <algorithm>
#include <cstdint>

static constexpr float TRAIL_INTERVAL  = 0.010f;
static constexpr float TRAIL_FADE_RATE = 430.f;
static constexpr float SPAWN_SCALE_DUR = 0.055f;

Bullet::Bullet(sf::Vector2f position, sf::Vector2f velocity, Owner owner, Style style)
    : m_position(position)
    , m_velocity(velocity)
    , m_collisionRadius(owner == Owner::Player ? 5.f : 6.f)
    , m_active(true)
    , m_owner(owner)
    , m_style(style)
    , m_totalTime(0.f)
{
    applyStyle();

    m_body.setPosition(m_position);
    m_glow.setPosition(m_position);
    m_glowOuter.setPosition(m_position);
    m_coreStripe.setPosition(m_position);
    m_divineStreak.setPosition(m_position);
    m_tip.setPosition({m_position.x, m_position.y - 7.f});
    m_flashInner.setPosition(m_position);
    m_flashOuter.setPosition(m_position);
}

void Bullet::applyStyle()
{
    if (m_owner == Owner::Enemy)
    {
        m_bodyColor      = sf::Color(200, 40, 50, 235);
        m_coreColor      = sf::Color(255, 120, 100, 155);
        m_glowColor      = sf::Color(255, 35, 35, 45);
        m_outerGlowColor = sf::Color(180, 15, 20, 14);
        m_tipColor       = sf::Color::Transparent;
        m_trailColor     = sf::Color(255, 70, 55, 62);

        m_body.setSize({6.f, 15.f});
        m_body.setOrigin({3.f, 7.5f});
        m_coreStripe.setSize({2.f, 10.f});
        m_coreStripe.setOrigin({1.f, 5.f});

        m_tip.setPointCount(3);
        m_tip.setPoint(0, {0.f, 0.f});
        m_tip.setPoint(1, {0.f, 0.f});
        m_tip.setPoint(2, {0.f, 0.f});

        m_glow.setRadius(9.f);
        m_glow.setOrigin({9.f, 9.f});
        m_glowOuter.setRadius(14.f);
        m_glowOuter.setOrigin({14.f, 14.f});

        m_flashInner.setRadius(6.f);
        m_flashInner.setOrigin({6.f, 6.f});
        m_flashOuter.setRadius(12.f);
        m_flashOuter.setOrigin({12.f, 12.f});
    }
    else
    {
        (void)m_style;

        m_bodyColor      = sf::Color(248, 214, 86, 238);
        m_coreColor      = sf::Color(235, 252, 255, 235);
        m_glowColor      = sf::Color(255, 190, 56, 48);
        m_outerGlowColor = sf::Color(255, 150, 34, 14);
        m_tipColor       = sf::Color(255, 248, 205, 220);
        m_trailColor     = sf::Color(255, 205, 82, 54);

        // Slim compressed plasma bolt, not a rocket body.
        m_body.setSize({3.1f, 13.5f});
        m_body.setOrigin({1.55f, 6.75f});

        m_coreStripe.setSize({1.05f, 10.5f});
        m_coreStripe.setOrigin({0.525f, 5.25f});

        m_tip.setPointCount(3);
        m_tip.setPoint(0, {0.f, -3.2f});
        m_tip.setPoint(1, {1.75f, 0.f});
        m_tip.setPoint(2, {-1.75f, 0.f});

        m_glow.setRadius(8.2f);
        m_glow.setOrigin({8.2f, 8.2f});
        m_glowOuter.setRadius(13.5f);
        m_glowOuter.setOrigin({13.5f, 13.5f});

        m_divineStreak.setSize({1.05f, 24.f});
        m_divineStreak.setOrigin({0.525f, 12.f});
        m_divineStreak.setFillColor(sf::Color(m_trailColor.r, m_trailColor.g, m_trailColor.b, 24));

        m_flashInner.setRadius(5.5f);
        m_flashInner.setOrigin({5.5f, 5.5f});
        m_flashOuter.setRadius(10.f);
        m_flashOuter.setOrigin({10.f, 10.f});
    }

    m_body.setFillColor(m_bodyColor);
    m_coreStripe.setFillColor(m_coreColor);
    m_tip.setFillColor(m_tipColor);
    m_glow.setFillColor(m_glowColor);
    m_glowOuter.setFillColor(m_outerGlowColor);

    for (int i = 0; i < TRAIL_COUNT; ++i)
    {
        m_trail[i].shape.setSize({1.35f, 8.5f});
        m_trail[i].shape.setOrigin({0.675f, 4.25f});
        m_trail[i].shape.setFillColor(sf::Color(m_trailColor.r, m_trailColor.g, m_trailColor.b, 0));
        m_trail[i].color = m_trailColor;
        m_trail[i].alpha = 0.f;
        m_trail[i].valid = false;
    }

    m_flashInner.setFillColor(sf::Color(m_coreColor.r, m_coreColor.g, m_coreColor.b, 150));
    m_flashOuter.setFillColor(sf::Color(m_glowColor.r, m_glowColor.g, m_glowColor.b, 42));
}

void Bullet::update(sf::Time dt)
{
    if (!m_active)
        return;

    float seconds = dt.asSeconds();
    m_totalTime += seconds;
    m_spawnAge += seconds;

    m_position += m_velocity * seconds;

    float angle = std::atan2(m_velocity.y, m_velocity.x) * 180.f / 3.14159265f + 90.f;

    float t = std::min(m_spawnAge / SPAWN_SCALE_DUR, 1.f);
    float sc = 1.f + 0.13f * (1.f - t * t);
    sf::Vector2f scale(sc, sc);

    sf::Vector2f forward = m_velocity;
    float len = std::sqrt(forward.x * forward.x + forward.y * forward.y);
    if (len > 0.f)
        forward /= len;
    else
        forward = {0.f, -1.f};

    m_body.setPosition(m_position);
    m_body.setScale(scale);
    m_body.setRotation(sf::degrees(angle));

    m_coreStripe.setPosition(m_position);
    m_coreStripe.setScale(scale);
    m_coreStripe.setRotation(sf::degrees(angle));

    m_tip.setPosition(m_position + forward * 6.7f * sc);
    m_tip.setScale(scale);
    m_tip.setRotation(sf::degrees(angle));

    m_glow.setPosition(m_position);
    m_glow.setScale(scale);

    m_glowOuter.setPosition(m_position);
    m_glowOuter.setScale(scale);

    m_divineStreak.setPosition(m_position - forward * 10.5f);
    m_divineStreak.setRotation(sf::degrees(angle));

    if (m_owner == Owner::Player)
    {
        m_trailTimer += seconds;
        if (m_trailTimer >= TRAIL_INTERVAL)
        {
            m_trailTimer -= TRAIL_INTERVAL;

            auto& seg = m_trail[m_trailIndex];
            seg.shape.setPosition(m_position - forward * 8.5f);
            seg.shape.setRotation(sf::degrees(angle));
            seg.alpha = static_cast<float>(m_trailColor.a);
            seg.valid = true;

            m_trailIndex = (m_trailIndex + 1) % TRAIL_COUNT;
        }

        for (auto& seg : m_trail)
        {
            if (!seg.valid)
                continue;

            seg.alpha -= TRAIL_FADE_RATE * seconds;
            if (seg.alpha <= 0.f)
            {
                seg.valid = false;
                seg.alpha = 0.f;
            }
            else
            {
                seg.shape.setFillColor(sf::Color(
                    seg.color.r,
                    seg.color.g,
                    seg.color.b,
                    static_cast<std::uint8_t>(std::clamp(seg.alpha, 0.f, 255.f))
                ));
            }
        }

        float pulse = std::sin(m_totalTime * 26.f);

        m_glow.setFillColor(sf::Color(
            m_glowColor.r,
            m_glowColor.g,
            m_glowColor.b,
            static_cast<std::uint8_t>(std::clamp(static_cast<float>(m_glowColor.a) + 7.f * pulse, 20.f, 72.f))
        ));

        m_glowOuter.setFillColor(sf::Color(
            m_outerGlowColor.r,
            m_outerGlowColor.g,
            m_outerGlowColor.b,
            static_cast<std::uint8_t>(std::clamp(static_cast<float>(m_outerGlowColor.a) + 4.f * pulse, 5.f, 28.f))
        ));
    }
    else
    {
        float pulse = std::sin(m_totalTime * 12.f);
        m_glow.setFillColor(sf::Color(255, 35, 35,
            static_cast<std::uint8_t>(std::clamp(40.f + 10.f * pulse, 20.f, 70.f))));
    }

    if (m_position.y < -50.f || m_position.y > 790.f ||
        m_position.x < -50.f || m_position.x > 1350.f)
    {
        m_active = false;
    }
}

void Bullet::draw(sf::RenderWindow& window) const
{
    if (m_showFlash)
    {
        window.draw(m_flashOuter);
        window.draw(m_flashInner);
        return;
    }

    if (!m_active)
        return;

    if (m_owner == Owner::Player)
    {
        for (const auto& seg : m_trail)
        {
            if (seg.valid)
                window.draw(seg.shape);
        }

        window.draw(m_divineStreak);
        window.draw(m_glowOuter);
        window.draw(m_glow);
        window.draw(m_body);
        window.draw(m_coreStripe);
        window.draw(m_tip);
    }
    else
    {
        window.draw(m_glowOuter);
        window.draw(m_glow);
        window.draw(m_body);
        window.draw(m_coreStripe);
    }
}

void Bullet::deactivate()
{
    m_active = false;
    m_showFlash = true;
    m_flashInner.setPosition(m_position);
    m_flashOuter.setPosition(m_position);
}

sf::Vector2f Bullet::getPosition() const        { return m_position; }
float        Bullet::getCollisionRadius() const { return m_collisionRadius; }
bool         Bullet::isActive() const           { return m_active; }
Bullet::Owner Bullet::getOwner() const          { return m_owner; }
