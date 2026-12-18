#pragma once
#include <SFML/System/Vector2.hpp>

namespace Collision
{
    bool circleTest(sf::Vector2f pos1, float r1, sf::Vector2f pos2, float r2);
    float distanceSq(sf::Vector2f a, sf::Vector2f b);
}
