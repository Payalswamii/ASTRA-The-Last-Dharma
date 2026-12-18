#include "ResourceManager.hpp"
#include <iostream>

ResourceManager::ResourceManager()
{
    loadDefaultFonts();
}

void ResourceManager::loadDefaultFonts()
{
    const std::vector<std::string> fontPaths = {
        "assets/fonts/main.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
        "/Library/Fonts/Arial Unicode.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "C:\\Windows\\Fonts\\arial.ttf"
    };

    auto& font = m_fonts["main"];
    for (const auto& path : fontPaths) {
        if (font.openFromFile(path)) {
            std::cout << "[ResourceManager] Loaded font: " << path << "\n";
            return;
        }
    }
    std::cerr << "[ResourceManager] WARNING: No system font found. HUD text will not render.\n";
}

bool ResourceManager::loadFont(const std::string& id, const std::string& filepath)
{
    auto& font = m_fonts[id];
    if (font.openFromFile(filepath)) {
        std::cout << "[ResourceManager] Loaded font '" << id << "': " << filepath << "\n";
        return true;
    }
    std::cerr << "[ResourceManager] Failed to load font: " << filepath << "\n";
    return false;
}

sf::Font& ResourceManager::getFont(const std::string& id)
{
    return m_fonts.at(id);
}

const sf::Font& ResourceManager::getFont(const std::string& id) const
{
    return m_fonts.at(id);
}

bool ResourceManager::hasFont(const std::string& id) const
{
    return m_fonts.count(id) > 0;
}
