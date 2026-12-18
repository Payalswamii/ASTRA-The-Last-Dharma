#include "BackgroundRenderer.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>

static constexpr int FAR_STAR_COUNT     = 760;
static constexpr int MID_STAR_COUNT     = 240;
static constexpr int NEAR_STAR_COUNT    = 18;
static constexpr int DUST_COUNT         = 420;
static constexpr int NEBULA_DUST_COUNT  = 1500;
static constexpr int METEOR_COUNT       = 4;

namespace
{
    float randFloat(std::mt19937& rng, float min, float max)
    {
        return std::uniform_real_distribution<float>(min, max)(rng);
    }

    std::uint8_t toAlpha(float value)
    {
        return static_cast<std::uint8_t>(std::clamp(value, 0.f, 255.f));
    }

    sf::Vector2f normalize(sf::Vector2f v)
    {
        const float length = std::sqrt(v.x * v.x + v.y * v.y);
        if (length <= 0.001f)
            return {0.f, 1.f};

        return {v.x / length, v.y / length};
    }
}

BackgroundRenderer::BackgroundRenderer(unsigned int width, unsigned int height)
    : m_gradient(sf::PrimitiveType::TriangleStrip, 6)
    , m_vignette(sf::PrimitiveType::TriangleFan)
    , m_backgroundSprite(m_backgroundTextures[0])
    , m_dustVertices(sf::PrimitiveType::Points)
    , m_nebulaVertices(sf::PrimitiveType::Points)
    , m_width(width)
    , m_height(height)
    , m_elapsed(0.f)
    , m_currentLevel(1)
    , m_rng(std::random_device{}())
{
    const float w = static_cast<float>(width);
    const float h = static_cast<float>(height);

    const std::array<std::string, 5> paths =
    {
        "assets/background/level1_bg.png",
        "assets/background/level2_bg.png",
        "assets/background/level3_bg.png",
        "assets/background/level4_bg.png",
        "assets/background/level5_bg.png"
    };

    for (std::size_t i = 0; i < paths.size(); ++i)
    {
        if (!m_backgroundTextures[i].loadFromFile(paths[i]))
            std::cerr << "Failed to load background: " << paths[i] << std::endl;
        else
            m_backgroundTextures[i].setSmooth(true);
    }

    m_gradient[0].position = {0.f, 0.f};
    m_gradient[1].position = {w, 0.f};
    m_gradient[2].position = {0.f, h * 0.48f};
    m_gradient[3].position = {w, h * 0.48f};
    m_gradient[4].position = {0.f, h};
    m_gradient[5].position = {w, h};

    const sf::Color edge(0, 0, 0, 145);
    const sf::Color corner(0, 0, 0, 225);

    m_vignette.append(sf::Vertex{{w * 0.5f, h * 0.5f}, sf::Color::Transparent});
    m_vignette.append(sf::Vertex{{0.f, 0.f}, corner});
    m_vignette.append(sf::Vertex{{w * 0.25f, 0.f}, edge});
    m_vignette.append(sf::Vertex{{w * 0.5f, 0.f}, sf::Color(0, 0, 0, 80)});
    m_vignette.append(sf::Vertex{{w * 0.75f, 0.f}, edge});
    m_vignette.append(sf::Vertex{{w, 0.f}, corner});
    m_vignette.append(sf::Vertex{{w, h * 0.25f}, edge});
    m_vignette.append(sf::Vertex{{w, h * 0.5f}, edge});
    m_vignette.append(sf::Vertex{{w, h * 0.75f}, edge});
    m_vignette.append(sf::Vertex{{w, h}, corner});
    m_vignette.append(sf::Vertex{{w * 0.75f, h}, edge});
    m_vignette.append(sf::Vertex{{w * 0.5f, h}, sf::Color(0, 0, 0, 95)});
    m_vignette.append(sf::Vertex{{w * 0.25f, h}, edge});
    m_vignette.append(sf::Vertex{{0.f, h}, corner});
    m_vignette.append(sf::Vertex{{0.f, h * 0.75f}, edge});
    m_vignette.append(sf::Vertex{{0.f, h * 0.5f}, edge});
    m_vignette.append(sf::Vertex{{0.f, h * 0.25f}, edge});
    m_vignette.append(sf::Vertex{{0.f, 0.f}, corner});

    auto makeStars = [&](std::vector<Star>& stars,
                         int count,
                         float minRadius,
                         float maxRadius,
                         float minSpeed,
                         float maxSpeed,
                         float minAlpha,
                         float maxAlpha)
    {
        stars.resize(count);

        for (auto& s : stars)
        {
            s.position = {randFloat(m_rng, 0.f, w), randFloat(m_rng, 0.f, h)};
            s.radius = randFloat(m_rng, minRadius, maxRadius);
            s.speed = randFloat(m_rng, minSpeed, maxSpeed);
            s.alpha = randFloat(m_rng, minAlpha, maxAlpha);
            s.phase = randFloat(m_rng, 0.f, 6.28318f);
        }
    };

    makeStars(m_farStars, FAR_STAR_COUNT, 0.20f, 0.65f, 1.5f, 5.5f, 14.f, 72.f);
    makeStars(m_midStars, MID_STAR_COUNT, 0.50f, 1.15f, 8.f, 24.f, 35.f, 120.f);
    makeStars(m_nearStars, NEAR_STAR_COUNT, 1.05f, 2.10f, 26.f, 50.f, 60.f, 155.f);

    m_dust.resize(DUST_COUNT);
    m_dustVertices.resize(DUST_COUNT);

    for (auto& d : m_dust)
    {
        d.position = {randFloat(m_rng, 0.f, w), randFloat(m_rng, 0.f, h)};
        d.velocity = {randFloat(m_rng, -8.f, 8.f), randFloat(m_rng, 12.f, 38.f)};
        d.alpha = randFloat(m_rng, 35.f, 125.f);
        d.phase = randFloat(m_rng, 0.f, 6.28318f);
    }

    m_nebulaDust.resize(NEBULA_DUST_COUNT);
    m_nebulaVertices.resize(NEBULA_DUST_COUNT);

    for (auto& d : m_nebulaDust)
    {
        const float x = randFloat(m_rng, 0.f, w);

        const float waveCenter =
            h * 0.36f +
            std::sin((x / w) * 6.28318f * 1.05f) * h * 0.18f +
            std::sin((x / w) * 6.28318f * 2.15f) * h * 0.09f;

        d.position = {x, waveCenter + randFloat(m_rng, -h * 0.32f, h * 0.32f)};
        d.velocity = {randFloat(m_rng, -3.0f, 3.0f), randFloat(m_rng, 1.f, 9.f)};
        d.alpha = randFloat(m_rng, 22.f, 95.f);
        d.phase = randFloat(m_rng, 0.f, 6.28318f);
    }

    m_meteors.resize(METEOR_COUNT);

    for (auto& m : m_meteors)
    {
        m.position = {randFloat(m_rng, -w * 0.10f, w * 1.05f),
                      randFloat(m_rng, -h * 0.50f, h * 0.50f)};

        m.velocity = {randFloat(m_rng, -12.f, 10.f), randFloat(m_rng, 55.f, 105.f)};
        m.length = randFloat(m_rng, 38.f, 75.f);
        m.alpha = randFloat(m_rng, 18.f, 45.f);
        m.phase = randFloat(m_rng, 0.f, 6.28318f);
    }

    applyPalette();
    setLevel(1);
}

void BackgroundRenderer::setLevel(int level)
{
    m_currentLevel = std::clamp(level, 1, 5);
    applyPalette();
    updateBackgroundSprite();
}

void BackgroundRenderer::updateBackgroundSprite()
{
    const int index = std::clamp(m_currentLevel, 1, 5) - 1;

    m_backgroundSprite.setTexture(m_backgroundTextures[index], true);
    m_backgroundSprite.setPosition({0.f, 0.f});

    const sf::Vector2u textureSize = m_backgroundTextures[index].getSize();

    if (textureSize.x > 0 && textureSize.y > 0)
    {
        const float scaleX = static_cast<float>(m_width) / static_cast<float>(textureSize.x);
        const float scaleY = static_cast<float>(m_height) / static_cast<float>(textureSize.y);
        m_backgroundSprite.setScale({scaleX, scaleY});
    }

    // Cinematic matte: visible image, but dark enough for gameplay readability.
    m_backgroundSprite.setColor(sf::Color(255, 255, 255, 135));
}

int BackgroundRenderer::getCurrentLevel() const
{
    return m_currentLevel;
}

sf::Color BackgroundRenderer::getAccentColor() const
{
    if (m_currentLevel == 2) return sf::Color(90, 230, 90);
    if (m_currentLevel == 3) return sf::Color(255, 165, 55);
    if (m_currentLevel == 4) return sf::Color(255, 65, 110);
    if (m_currentLevel == 5) return sf::Color(170, 190, 230);
    return sf::Color(70, 190, 255);
}

sf::Color BackgroundRenderer::getNebulaColor() const
{
    if (m_currentLevel == 2) return sf::Color(45, 170, 75);
    if (m_currentLevel == 3) return sf::Color(230, 135, 38);
    if (m_currentLevel == 4) return sf::Color(210, 55, 130);
    if (m_currentLevel == 5) return sf::Color(115, 140, 190);
    return sf::Color(45, 180, 235);
}

void BackgroundRenderer::applyPalette()
{
    if (m_currentLevel == 2)
    {
        m_gradient[0].color = sf::Color(0, 7, 4);
        m_gradient[1].color = sf::Color(0, 4, 2);
        m_gradient[2].color = sf::Color(2, 16, 8);
        m_gradient[3].color = sf::Color(1, 11, 6);
        m_gradient[4].color = sf::Color(0, 2, 1);
        m_gradient[5].color = sf::Color(0, 3, 1);

        for (auto& s : m_farStars) s.color = sf::Color(60, 100, 70);
        for (auto& s : m_midStars) s.color = sf::Color(115, 195, 105);
        for (auto& s : m_nearStars) s.color = sf::Color(175, 255, 135);
        for (auto& d : m_dust) d.color = sf::Color(85, 230, 90);
        for (auto& d : m_nebulaDust) d.color = sf::Color(55, 190, 85);
    }
    else if (m_currentLevel == 3)
    {
        m_gradient[0].color = sf::Color(10, 6, 2);
        m_gradient[1].color = sf::Color(7, 4, 1);
        m_gradient[2].color = sf::Color(31, 18, 5);
        m_gradient[3].color = sf::Color(22, 12, 4);
        m_gradient[4].color = sf::Color(7, 3, 1);
        m_gradient[5].color = sf::Color(9, 4, 1);

        for (auto& s : m_farStars) s.color = sf::Color(110, 78, 40);
        for (auto& s : m_midStars) s.color = sf::Color(210, 140, 58);
        for (auto& s : m_nearStars) s.color = sf::Color(255, 200, 92);
        for (auto& d : m_dust) d.color = sf::Color(255, 165, 45);
        for (auto& d : m_nebulaDust) d.color = sf::Color(240, 135, 42);
    }
    else if (m_currentLevel == 4)
    {
        m_gradient[0].color = sf::Color(15, 2, 7);
        m_gradient[1].color = sf::Color(8, 1, 9);
        m_gradient[2].color = sf::Color(36, 6, 16);
        m_gradient[3].color = sf::Color(26, 5, 30);
        m_gradient[4].color = sf::Color(7, 1, 5);
        m_gradient[5].color = sf::Color(10, 2, 11);

        for (auto& s : m_farStars) s.color = sf::Color(110, 45, 65);
        for (auto& s : m_midStars) s.color = sf::Color(210, 70, 100);
        for (auto& s : m_nearStars) s.color = sf::Color(255, 115, 165);
        for (auto& d : m_dust) d.color = sf::Color(255, 65, 110);
        for (auto& d : m_nebulaDust) d.color = sf::Color(220, 60, 140);
    }
    else if (m_currentLevel == 5)
    {
        m_gradient[0].color = sf::Color(0, 1, 7);
        m_gradient[1].color = sf::Color(0, 0, 5);
        m_gradient[2].color = sf::Color(5, 9, 18);
        m_gradient[3].color = sf::Color(2, 5, 13);
        m_gradient[4].color = sf::Color(0, 0, 4);
        m_gradient[5].color = sf::Color(0, 0, 6);

        for (auto& s : m_farStars) s.color = sf::Color(75, 88, 115);
        for (auto& s : m_midStars) s.color = sf::Color(145, 165, 195);
        for (auto& s : m_nearStars) s.color = sf::Color(230, 235, 245);
        for (auto& d : m_dust) d.color = sf::Color(155, 175, 220);
        for (auto& d : m_nebulaDust) d.color = sf::Color(120, 145, 200);
    }
    else
    {
        m_gradient[0].color = sf::Color(0, 5, 16);
        m_gradient[1].color = sf::Color(0, 3, 12);
        m_gradient[2].color = sf::Color(2, 13, 30);
        m_gradient[3].color = sf::Color(1, 9, 24);
        m_gradient[4].color = sf::Color(0, 1, 7);
        m_gradient[5].color = sf::Color(0, 1, 9);

        for (auto& s : m_farStars) s.color = sf::Color(65, 100, 155);
        for (auto& s : m_midStars) s.color = sf::Color(120, 180, 235);
        for (auto& s : m_nearStars) s.color = sf::Color(205, 235, 255);
        for (auto& d : m_dust) d.color = sf::Color(70, 180, 255);
        for (auto& d : m_nebulaDust) d.color = sf::Color(55, 190, 245);
    }
}

void BackgroundRenderer::update(sf::Time dt)
{
    const float s = dt.asSeconds();
    m_elapsed += s;

    const float w = static_cast<float>(m_width);
    const float h = static_cast<float>(m_height);

    const float drift = std::sin(m_elapsed * 0.05f) * 0.35f;

    auto updateStars = [&](std::vector<Star>& stars, float sideDrift, float ambient)
    {
        for (auto& star : stars)
        {
            const float cx = (star.position.x - w * 0.5f) / (w * 0.5f);

            star.position.x += cx * sideDrift * s;
            star.position.y += star.speed * s;
            star.position.x += (drift + std::sin(m_elapsed * 0.09f + star.phase) * 0.08f) * ambient;
            star.position.y += std::cos(m_elapsed * 0.07f + star.phase) * 0.04f * ambient;

            if (star.position.y > h + 10.f)
            {
                star.position.y = -10.f;
                star.position.x = randFloat(m_rng, 0.f, w);
            }

            if (star.position.x < -20.f) star.position.x = w + 20.f;
            if (star.position.x > w + 20.f) star.position.x = -20.f;
        }
    };

    updateStars(m_farStars, 0.45f, 0.25f);
    updateStars(m_midStars, 2.8f, 0.55f);
    updateStars(m_nearStars, 5.8f, 0.85f);

    for (auto& d : m_dust)
    {
        d.position.x += (d.velocity.x + std::sin(m_elapsed * 0.5f + d.phase) * 5.f) * s;
        d.position.y += d.velocity.y * s;

        if (d.position.y > h + 12.f)
        {
            d.position.y = -12.f;
            d.position.x = randFloat(m_rng, 0.f, w);
        }

        if (d.position.x < -12.f) d.position.x = w + 12.f;
        if (d.position.x > w + 12.f) d.position.x = -12.f;
    }

    for (auto& d : m_nebulaDust)
    {
        d.position.x += d.velocity.x * s + std::sin(m_elapsed * 0.08f + d.phase) * 0.10f;
        d.position.y += d.velocity.y * s * 0.20f;

        if (d.position.y > h + 20.f)
        {
            d.position.y = -20.f;
            d.position.x = randFloat(m_rng, 0.f, w);
        }

        if (d.position.x < -20.f) d.position.x = w + 20.f;
        if (d.position.x > w + 20.f) d.position.x = -20.f;
    }

    for (auto& m : m_meteors)
    {
        m.position.x += m.velocity.x * s;
        m.position.y += m.velocity.y * s;

        if (m.position.y > h + m.length || m.position.x < -m.length || m.position.x > w + m.length)
        {
            m.position = {randFloat(m_rng, -w * 0.10f, w * 1.05f),
                          randFloat(m_rng, -h * 0.55f, -30.f)};

            m.velocity = {randFloat(m_rng, -14.f, 12.f), randFloat(m_rng, 55.f, 105.f)};
            m.length = randFloat(m_rng, 38.f, 75.f);
            m.alpha = randFloat(m_rng, 18.f, 45.f);
        }
    }
}

void BackgroundRenderer::drawNebulaDust(sf::RenderWindow& window) const
{
    const sf::Color nebula = getNebulaColor();

    for (std::size_t i = 0; i < m_nebulaDust.size(); ++i)
    {
        const auto& d = m_nebulaDust[i];

        const float pulse =
            std::sin(m_elapsed * 0.18f + d.phase) * 13.f +
            std::sin(m_elapsed * 0.47f + d.phase * 1.7f) * 8.f;

        m_nebulaVertices[i].position = d.position;
        m_nebulaVertices[i].color = sf::Color(nebula.r, nebula.g, nebula.b, toAlpha(d.alpha + pulse));
    }

    window.draw(m_nebulaVertices);
}

void BackgroundRenderer::drawMeteors(sf::RenderWindow& window) const
{
    const sf::Color c = getAccentColor();

    for (const auto& m : m_meteors)
    {
        const float pulse = std::sin(m_elapsed * 0.8f + m.phase) * 8.f;
        const std::uint8_t a = toAlpha(m.alpha + pulse);

        const sf::Vector2f dir = normalize(m.velocity);
        const sf::Vector2f tail = {m.position.x - dir.x * m.length,
                                   m.position.y - dir.y * m.length};

        sf::VertexArray trail(sf::PrimitiveType::Lines, 2);
        trail[0].position = m.position;
        trail[0].color = sf::Color(c.r, c.g, c.b, a);
        trail[1].position = tail;
        trail[1].color = sf::Color(c.r, c.g, c.b, 0);

        window.draw(trail);
    }
}

void BackgroundRenderer::drawDust(sf::RenderWindow& window) const
{
    for (std::size_t i = 0; i < m_dust.size(); ++i)
    {
        const auto& d = m_dust[i];

        const float pulse = std::sin(m_elapsed * 0.85f + d.phase) * 18.f;

        m_dustVertices[i].position = d.position;
        m_dustVertices[i].color = sf::Color(d.color.r, d.color.g, d.color.b, toAlpha(d.alpha + pulse));
    }

    window.draw(m_dustVertices);
}

void BackgroundRenderer::drawStars(sf::RenderWindow& window, const std::vector<Star>& stars) const
{
    for (const auto& star : stars)
    {
        const float twinkle =
            star.alpha +
            std::sin(m_elapsed * 0.75f + star.phase) * 18.f +
            std::sin(m_elapsed * 1.27f + star.phase * 1.4f) * 6.f;

        const std::uint8_t a = toAlpha(twinkle);

        if (star.radius > 1.1f)
        {
            const float glowR = star.radius * 2.0f;

            sf::CircleShape glow(glowR, 16);
            glow.setOrigin({glowR, glowR});
            glow.setPosition(star.position);
            glow.setFillColor(sf::Color(star.color.r, star.color.g, star.color.b, toAlpha(a * 0.10f)));
            window.draw(glow);
        }

        sf::CircleShape dot(star.radius, 12);
        dot.setOrigin({star.radius, star.radius});
        dot.setPosition(star.position);
        dot.setFillColor(sf::Color(star.color.r, star.color.g, star.color.b, a));
        window.draw(dot);
    }
}

void BackgroundRenderer::drawBackground(sf::RenderWindow& window) const
{
    window.draw(m_gradient);
    window.draw(m_backgroundSprite);

    drawNebulaDust(window);
    drawMeteors(window);
    drawDust(window);

    drawStars(window, m_farStars);
    drawStars(window, m_midStars);
    drawStars(window, m_nearStars);

    window.draw(m_vignette);
}

void BackgroundRenderer::drawVignette(sf::RenderWindow& window) const
{
    // Vignette is already drawn inside drawBackground() to avoid double-darkening.
}
