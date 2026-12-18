#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <random>

class Starfield
{
public:
    Starfield(unsigned int width, unsigned int height);

    void update(sf::Time dt);
    void draw(sf::RenderWindow& window) const;

private:
    struct Star
    {
        sf::CircleShape shape;
        float speed;
        float baseAlpha;
        float twinkleSpeed;
        float twinklePhase;
    };

    void initStar(Star& star, bool randomY);

    std::vector<Star> m_stars;
    unsigned int m_width;
    unsigned int m_height;
    float m_elapsed;
    std::mt19937 m_rng;
};
