#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <unordered_map>
#include <vector>

class ResourceManager
{
public:
    ResourceManager();

    bool loadFont(const std::string& id, const std::string& filepath);
    sf::Font& getFont(const std::string& id);
    const sf::Font& getFont(const std::string& id) const;
    bool hasFont(const std::string& id) const;

private:
    void loadDefaultFonts();
    std::unordered_map<std::string, sf::Font> m_fonts;
};
