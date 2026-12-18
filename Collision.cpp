#include "Collision.hpp"

namespace Collision
{
    bool circleTest(sf::Vector2f pos1, float r1, sf::Vector2f pos2, float r2)
    {
        float dx = pos2.x - pos1.x;
        float dy = pos2.y - pos1.y;
        float distSquared = dx * dx + dy * dy;
        float radiiSum = r1 + r2;
        return distSquared <= radiiSum * radiiSum;
    }

    float distanceSq(sf::Vector2f a, sf::Vector2f b)
    {
        float dx = b.x - a.x;
        float dy = b.y - a.y;
        return dx * dx + dy * dy;
    }
}
