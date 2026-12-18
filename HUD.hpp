#pragma once

#include <SFML/Graphics.hpp>
#include <array>
#include <string>

class HUD
{
public:
    HUD(const sf::Font& font, unsigned int windowWidth, unsigned int windowHeight);

    void update(int score, int lives, int wave);
    void update(int score, int lives, int wave, int level);

    void setGameOverScore(int score);

    void triggerLevelIntro(int level, int wave);
    void updateLevelIntro(sf::Time dt);
    bool isLevelIntroActive() const;

    void draw(sf::RenderWindow& window) const;
    void drawGameOver(sf::RenderWindow& window) const;
    void drawLevelIntro(sf::RenderWindow& window) const;

private:
    std::string getLevelName(int level) const;
    std::string getLevelIntroLine1(int level) const;
    std::string getLevelIntroLine2(int level) const;
    std::string getLevelIntroLine3(int level) const;

    void setupText(sf::Text& text, sf::Color color, float spacing = 1.f);
    void centerText(sf::Text& text, float x, float y);

    void buildGeometry();
    void rebuildText();
    void buildShipIcon(sf::ConvexShape& ship, float x, float y, float scale);

private:
    unsigned int m_windowWidth;
    unsigned int m_windowHeight;

    int m_score;
    int m_lastScore;
    int m_lives;
    int m_wave;
    int m_level;

    sf::Clock m_animationClock;
    sf::Clock m_scorePulseClock;

    sf::Text m_livesLabel;
    std::array<sf::ConvexShape, 5> m_lifeShips;

    sf::Text m_scoreLabel;
    sf::Text m_scoreText;

    sf::Text m_levelText;
    sf::Text m_waveText;

    sf::Text m_weaponLabel;
    sf::Text m_weaponText;

    sf::Text m_titleText;

    sf::Text m_gameOverText;
    sf::Text m_finalScoreText;
    sf::Text m_restartText;

    sf::RectangleShape m_leftPanelBack;
    sf::RectangleShape m_rightPanelBack;
    sf::RectangleShape m_bottomPanelBack;

    sf::RectangleShape m_topGlowLine;
    sf::RectangleShape m_topLine;
    sf::RectangleShape m_topLineCore;

    sf::RectangleShape m_leftTopLine;
    sf::RectangleShape m_rightTopLine;

    sf::RectangleShape m_centerLineLeft;
    sf::RectangleShape m_centerLineRight;
    sf::RectangleShape m_centerGoldLeft;
    sf::RectangleShape m_centerGoldRight;
    sf::CircleShape m_centerGlyphLeft;
    sf::CircleShape m_centerGlyphRight;

    sf::RectangleShape m_waveLine;

    sf::RectangleShape m_bottomLineLeft;
    sf::RectangleShape m_bottomLineRight;
    sf::RectangleShape m_bottomCyanLeft;
    sf::RectangleShape m_bottomCyanRight;

    sf::RectangleShape m_leftCornerTop;
    sf::RectangleShape m_leftCornerSide;
    sf::RectangleShape m_rightCornerTop;
    sf::RectangleShape m_rightCornerSide;

    sf::CircleShape m_bottomCoreGlow;
    sf::CircleShape m_bottomCoreRing;
    sf::CircleShape m_bottomCoreInnerRing;
    sf::CircleShape m_bottomCoreDot;

    std::array<sf::RectangleShape, 4> m_weaponTicks;

    sf::RectangleShape m_overlay;

    bool m_levelIntroActive;
    float m_levelIntroTimer;
    float m_levelIntroDuration;

    sf::RectangleShape m_introDimmer;
    sf::RectangleShape m_introPanelGlow;
    sf::RectangleShape m_introGoldLineLeft;
    sf::RectangleShape m_introGoldLineRight;
    sf::RectangleShape m_introCyanLineLeft;
    sf::RectangleShape m_introCyanLineRight;
    sf::CircleShape m_introGlyphLeft;
    sf::CircleShape m_introGlyphRight;

    sf::Text m_introTitleText;
    sf::Text m_introSubtitleText;
    sf::Text m_introWaveText;
    sf::Text m_introThirdText;
};
