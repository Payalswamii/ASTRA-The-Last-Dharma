#include "Starfield.hpp"
#include <cmath>
#include <algorithm>

Starfield::Starfield(unsigned int width, unsigned int height)
    : m_width(width)
    , m_height(height)
    , m_elapsed(0.f)
    , m_rng(std::random_device{}())
{
    // Three parallax layers: far (dim, slow, small), mid, near (bright, fast, large)
    const int   layerCounts[] = { 90, 55, 35 };
    const float layerSpeeds[] = { 28.f, 72.f, 150.f };
    const float layerSizes[]  = { 0.7f, 1.3f, 2.0f };
    const float layerAlphas[] = { 70.f, 135.f, 210.f };

    // Subtle color tints per layer
    const sf::Color layerTints[] = {
        sf::Color(180, 200, 255),   // far: cool blue
        sf::Color(255, 240, 220),   // mid: warm white
        sf::Color(255, 255, 255)    // near: pure white
    };

    for (int layer = 0; layer < 3; ++layer) {
        std::uniform_real_distribution<float> xDist(0.f, static_cast<float>(m_width));
        std::uniform_real_distribution<float> yDist(0.f, static_cast<float>(m_height));
        std::uniform_real_distribution<float> twinkleDist(0.4f, 3.5f);
        std::uniform_real_distribution<float> phaseDist(0.f, 6.2832f);
        std::uniform_real_distribution<float> alphaVar(-15.f, 15.f);
        std::uniform_real_distribution<float> sizeVar(-0.2f, 0.3f);

        for (int i = 0; i < layerCounts[layer]; ++i) {
            Star star;
            float radius = std::max(0.4f, layerSizes[layer] + sizeVar(m_rng));

            star.shape.setRadius(radius);
            star.shape.setOrigin({radius, radius});
            star.shape.setPosition({xDist(m_rng), yDist(m_rng)});

            float alpha = std::clamp(layerAlphas[layer] + alphaVar(m_rng), 25.f, 255.f);
            star.baseAlpha = alpha;

            const auto& tint = layerTints[layer];
            star.shape.setFillColor(sf::Color(
                tint.r, tint.g, tint.b, static_cast<uint8_t>(alpha)));

            star.speed       = layerSpeeds[layer];
            star.twinkleSpeed = twinkleDist(m_rng);
            star.twinklePhase = phaseDist(m_rng);

            m_stars.push_back(std::move(star));
        }
    }
}

void Starfield::initStar(Star& star, bool randomY)
{
    std::uniform_real_distribution<float> xDist(0.f, static_cast<float>(m_width));
    float y = randomY
        ? std::uniform_real_distribution<float>(0.f, static_cast<float>(m_height))(m_rng)
        : -5.f;
    star.shape.setPosition({xDist(m_rng), y});
}

void Starfield::update(sf::Time dt)
{
    float seconds = dt.asSeconds();
    m_elapsed += seconds;

    for (auto& star : m_stars) {
        sf::Vector2f pos = star.shape.getPosition();
        pos.y += star.speed * seconds;

        // Wrap star to top when it falls below screen
        if (pos.y > static_cast<float>(m_height) + 5.f) {
            std::uniform_real_distribution<float> xDist(0.f, static_cast<float>(m_width));
            pos.x = xDist(m_rng);
            pos.y = -5.f;
        }

        star.shape.setPosition(pos);

        // Smooth sinusoidal twinkle
        float twinkle = star.baseAlpha
            + 35.f * std::sin(m_elapsed * star.twinkleSpeed + star.twinklePhase);
        twinkle = std::clamp(twinkle, 15.f, 255.f);

        auto col = star.shape.getFillColor();
        star.shape.setFillColor(sf::Color(col.r, col.g, col.b, static_cast<uint8_t>(twinkle)));
    }
}

void Starfield::draw(sf::RenderWindow& window) const
{
    for (const auto& star : m_stars) {
        window.draw(star.shape);
    }
}
