#pragma once

#include <SFML/Graphics.hpp>
#include <array>
#include <vector>
#include <random>

class BackgroundRenderer
{
public:
    BackgroundRenderer(unsigned int width, unsigned int height);

    void update(sf::Time dt);
    void drawBackground(sf::RenderWindow& window) const;
    void drawVignette(sf::RenderWindow& window) const;

    void setLevel(int level);
    int getCurrentLevel() const;

private:
    struct Star
    {
        sf::Vector2f position;
        float speed = 0.f;
        float radius = 0.f;
        float alpha = 0.f;
        float phase = 0.f;
        sf::Color color = sf::Color::White;
    };

    struct Dust
    {
        sf::Vector2f position;
        sf::Vector2f velocity;
        float alpha = 0.f;
        float phase = 0.f;
        sf::Color color = sf::Color::White;
    };

    struct Meteor
    {
        sf::Vector2f position;
        sf::Vector2f velocity;
        float length = 0.f;
        float alpha = 0.f;
        float phase = 0.f;
    };

private:
    void applyPalette();
    void updateBackgroundSprite();

    sf::Color getAccentColor() const;
    sf::Color getNebulaColor() const;

    void drawNebulaDust(sf::RenderWindow& window) const;
    void drawDust(sf::RenderWindow& window) const;
    void drawStars(sf::RenderWindow& window, const std::vector<Star>& stars) const;
    void drawMeteors(sf::RenderWindow& window) const;

private:
    sf::VertexArray m_gradient;
    sf::VertexArray m_vignette;

    std::array<sf::Texture, 5> m_backgroundTextures;
    sf::Sprite m_backgroundSprite;

    std::vector<Star> m_farStars;
    std::vector<Star> m_midStars;
    std::vector<Star> m_nearStars;

    std::vector<Dust> m_dust;
    std::vector<Dust> m_nebulaDust;
    std::vector<Meteor> m_meteors;

    mutable sf::VertexArray m_dustVertices;
    mutable sf::VertexArray m_nebulaVertices;

    unsigned int m_width;
    unsigned int m_height;
    float m_elapsed;
    int m_currentLevel;

    std::mt19937 m_rng;
};
