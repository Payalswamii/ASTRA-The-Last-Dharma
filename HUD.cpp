#include "HUD.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace
{
    constexpr float PI = 3.14159265f;

    sf::Color withAlpha(sf::Color c, int alpha)
    {
        c.a = static_cast<std::uint8_t>(std::clamp(alpha, 0, 255));
        return c;
    }

    float smoothPulse(float time, float speed = 1.f)
    {
        return 0.5f + 0.5f * std::sin(time * speed);
    }
}

HUD::HUD(const sf::Font& font, unsigned int windowWidth, unsigned int windowHeight)
    : m_windowWidth(windowWidth)
    , m_windowHeight(windowHeight)
    , m_score(0)
    , m_lastScore(0)
    , m_lives(5)
    , m_wave(1)
    , m_level(1)
    , m_livesLabel(font, "LIVES", 12)
    , m_scoreLabel(font, "SOULS LIBERATED", 11)
    , m_scoreText(font, "0", 24)
    , m_levelText(font, "LEVEL 1 - AWAKENING", 20)
    , m_waveText(font, "WAVE 1", 13)
    , m_weaponLabel(font, "DIVINE ARMAMENT", 10)
    , m_weaponText(font, "CELESTIAL BURST", 15)
    , m_titleText(font, "ASTRA", 13)
    , m_gameOverText(font, "GAME OVER", 58)
    , m_finalScoreText(font, "FINAL SCORE: 0", 28)
    , m_restartText(font, "Press ENTER to restart", 19)
    , m_levelIntroActive(false)
    , m_levelIntroTimer(0.f)
    , m_levelIntroDuration(2.35f)
    , m_introTitleText(font, "LEVEL 1 - AWAKENING", 42)
    , m_introSubtitleText(font, "Memory lost. Dharma fading.", 18)
    , m_introWaveText(font, "A dying universe called for its final protector.", 15)
    , m_introThirdText(font, "Kalpavimana awakening...", 16)
{
    const float w = static_cast<float>(windowWidth);
    const float h = static_cast<float>(windowHeight);

    setupText(m_livesLabel, sf::Color(225, 220, 205, 210), 1.35f);
    setupText(m_scoreLabel, sf::Color(225, 220, 205, 205), 1.35f);
    setupText(m_scoreText, sf::Color(255, 214, 105, 235), 1.08f);

    setupText(m_levelText, sf::Color(238, 233, 218, 235), 1.42f);
    m_levelText.setStyle(sf::Text::Bold);

    setupText(m_waveText, sf::Color(85, 225, 255, 210), 1.25f);

    setupText(m_weaponLabel, sf::Color(120, 230, 250, 175), 1.45f);
    setupText(m_weaponText, sf::Color(248, 235, 205, 220), 1.18f);

    setupText(m_titleText, sf::Color(255, 195, 80, 55), 1.f);
    m_titleText.setStyle(sf::Text::Bold);
    m_titleText.setPosition({w - 68.f, h - 28.f});

    setupText(m_gameOverText, sf::Color(255, 75, 75), 1.f);
    m_gameOverText.setStyle(sf::Text::Bold);
    centerText(m_gameOverText, w / 2.f, h / 2.f - 65.f);

    setupText(m_finalScoreText, sf::Color(225, 225, 230), 1.f);
    centerText(m_finalScoreText, w / 2.f, h / 2.f + 10.f);

    setupText(m_restartText, sf::Color(150, 155, 175), 1.f);
    centerText(m_restartText, w / 2.f, h / 2.f + 65.f);

    setupText(m_introTitleText, sf::Color(255, 226, 150, 0), 1.24f);
    m_introTitleText.setStyle(sf::Text::Bold);

    setupText(m_introSubtitleText, sf::Color(145, 235, 255, 0), 1.18f);
    setupText(m_introWaveText, sf::Color(255, 205, 95, 0), 1.18f);
    setupText(m_introThirdText, sf::Color(255, 220, 145, 0), 1.28f);

    buildGeometry();
    rebuildText();
}

void HUD::setupText(sf::Text& text, sf::Color color, float spacing)
{
    text.setFillColor(color);
    text.setLetterSpacing(spacing);
}

void HUD::centerText(sf::Text& text, float x, float y)
{
    auto b = text.getLocalBounds();
    text.setOrigin({b.position.x + b.size.x / 2.f,
                    b.position.y + b.size.y / 2.f});
    text.setPosition({x, y});
}

std::string HUD::getLevelName(int level) const
{
    switch (std::clamp(level, 1, 5))
    {
        case 1: return "AWAKENING";
        case 2: return "ENVY SPIRAL";
        case 3: return "GOLDEN CORRUPTION";
        case 4: return "INNER WAR";
        case 5: return "FINAL DHARMA TRIAL";
        default: return "AWAKENING";
    }
}

std::string HUD::getLevelIntroLine1(int level) const
{
    switch (std::clamp(level, 1, 5))
    {
        case 1: return "A dying universe called for its final protector.";
        case 2: return "Jealousy poisoned the stars.";
        case 3: return "Greed consumed entire worlds.";
        case 4: return "Kali no longer attacks your ship.";
        case 5: return "The last light of Earth flickers.";
        default: return "A dying universe called for its final protector.";
    }
}

std::string HUD::getLevelIntroLine2(int level) const
{
    switch (std::clamp(level, 1, 5))
    {
        case 1: return "Memory lost. Dharma fading.";
        case 2: return "Brother turned against brother.";
        case 3: return "Civilizations traded their souls for power.";
        case 4: return "He attacks your mind.";
        case 5: return "The age of darkness reaches its end.";
        default: return "Memory lost. Dharma fading.";
    }
}

std::string HUD::getLevelIntroLine3(int level) const
{
    switch (std::clamp(level, 1, 5))
    {
        case 1: return "Kalpavimana awakening...";
        case 2: return "Adharma spreads through division.";
        case 3: return "The universe burns in golden corruption.";
        case 4: return "Remember who you are.";
        case 5: return "ASTRA... AWAKENS.";
        default: return "Kalpavimana awakening...";
    }
}

void HUD::buildShipIcon(sf::ConvexShape& ship, float x, float y, float scale)
{
    ship.setPointCount(5);
    ship.setPoint(0, {0.f, -10.f * scale});
    ship.setPoint(1, {6.5f * scale, 6.5f * scale});
    ship.setPoint(2, {2.f * scale, 3.5f * scale});
    ship.setPoint(3, {0.f, 8.5f * scale});
    ship.setPoint(4, {-6.5f * scale, 6.5f * scale});

    ship.setPosition({x, y});
    ship.setFillColor(sf::Color(255, 205, 90, 225));
    ship.setOutlineColor(sf::Color(255, 240, 175, 165));
    ship.setOutlineThickness(0.9f);
}

void HUD::buildGeometry()
{
    const float w = static_cast<float>(m_windowWidth);
    const float h = static_cast<float>(m_windowHeight);

    m_leftPanelBack.setSize({220.f, 70.f});
    m_leftPanelBack.setPosition({16.f, 16.f});
    m_leftPanelBack.setFillColor(sf::Color(3, 8, 18, 36));

    m_rightPanelBack.setSize({220.f, 70.f});
    m_rightPanelBack.setPosition({w - 236.f, 16.f});
    m_rightPanelBack.setFillColor(sf::Color(3, 8, 18, 36));

    m_bottomPanelBack.setSize({330.f, 58.f});
    m_bottomPanelBack.setOrigin({165.f, 29.f});
    m_bottomPanelBack.setPosition({w / 2.f, h - 60.f});
    m_bottomPanelBack.setFillColor(sf::Color(3, 8, 18, 42));

    m_topGlowLine.setSize({w - 70.f, 5.f});
    m_topGlowLine.setPosition({35.f, 59.f});
    m_topGlowLine.setFillColor(sf::Color(0, 210, 255, 18));

    m_topLine.setSize({w - 66.f, 2.2f});
    m_topLine.setPosition({33.f, 60.f});
    m_topLine.setFillColor(sf::Color(255, 190, 82, 92));

    m_topLineCore.setSize({w - 220.f, 1.f});
    m_topLineCore.setPosition({110.f, 60.6f});
    m_topLineCore.setFillColor(sf::Color(255, 226, 150, 120));

    m_leftTopLine.setSize({150.f, 1.2f});
    m_leftTopLine.setPosition({24.f, 14.f});
    m_leftTopLine.setFillColor(sf::Color(255, 190, 82, 80));

    m_rightTopLine.setSize({150.f, 1.2f});
    m_rightTopLine.setPosition({w - 174.f, 14.f});
    m_rightTopLine.setFillColor(sf::Color(255, 190, 82, 80));

    m_centerLineLeft.setSize({150.f, 1.f});
    m_centerLineLeft.setOrigin({150.f, 0.5f});
    m_centerLineLeft.setPosition({w / 2.f - 170.f, 78.f});
    m_centerLineLeft.setFillColor(sf::Color(0, 210, 245, 60));

    m_centerLineRight.setSize({150.f, 1.f});
    m_centerLineRight.setOrigin({0.f, 0.5f});
    m_centerLineRight.setPosition({w / 2.f + 170.f, 78.f});
    m_centerLineRight.setFillColor(sf::Color(0, 210, 245, 60));

    m_centerGoldLeft.setSize({54.f, 1.4f});
    m_centerGoldLeft.setOrigin({54.f, 0.7f});
    m_centerGoldLeft.setPosition({w / 2.f - 132.f, 78.f});
    m_centerGoldLeft.setFillColor(sf::Color(255, 205, 95, 105));

    m_centerGoldRight.setSize({54.f, 1.4f});
    m_centerGoldRight.setOrigin({0.f, 0.7f});
    m_centerGoldRight.setPosition({w / 2.f + 132.f, 78.f});
    m_centerGoldRight.setFillColor(sf::Color(255, 205, 95, 105));

    m_centerGlyphLeft.setRadius(2.2f);
    m_centerGlyphLeft.setOrigin({2.2f, 2.2f});
    m_centerGlyphLeft.setPosition({w / 2.f - 118.f, 78.f});
    m_centerGlyphLeft.setFillColor(sf::Color(255, 220, 130, 130));

    m_centerGlyphRight.setRadius(2.2f);
    m_centerGlyphRight.setOrigin({2.2f, 2.2f});
    m_centerGlyphRight.setPosition({w / 2.f + 118.f, 78.f});
    m_centerGlyphRight.setFillColor(sf::Color(255, 220, 130, 130));

    m_waveLine.setSize({92.f, 1.f});
    m_waveLine.setOrigin({46.f, 0.5f});
    m_waveLine.setPosition({w / 2.f, 101.f});
    m_waveLine.setFillColor(sf::Color(0, 215, 245, 72));

    m_bottomLineLeft.setSize({126.f, 1.4f});
    m_bottomLineLeft.setOrigin({126.f, 0.7f});
    m_bottomLineLeft.setPosition({w / 2.f - 52.f, h - 60.f});
    m_bottomLineLeft.setFillColor(sf::Color(255, 190, 82, 80));

    m_bottomLineRight.setSize({126.f, 1.4f});
    m_bottomLineRight.setOrigin({0.f, 0.7f});
    m_bottomLineRight.setPosition({w / 2.f + 52.f, h - 60.f});
    m_bottomLineRight.setFillColor(sf::Color(255, 190, 82, 80));

    m_bottomCyanLeft.setSize({72.f, 1.f});
    m_bottomCyanLeft.setOrigin({72.f, 0.5f});
    m_bottomCyanLeft.setPosition({w / 2.f - 78.f, h - 48.f});
    m_bottomCyanLeft.setFillColor(sf::Color(0, 215, 245, 54));

    m_bottomCyanRight.setSize({72.f, 1.f});
    m_bottomCyanRight.setOrigin({0.f, 0.5f});
    m_bottomCyanRight.setPosition({w / 2.f + 78.f, h - 48.f});
    m_bottomCyanRight.setFillColor(sf::Color(0, 215, 245, 54));

    m_leftCornerTop.setSize({38.f, 1.4f});
    m_leftCornerTop.setPosition({12.f, 12.f});
    m_leftCornerTop.setFillColor(sf::Color(255, 190, 82, 75));

    m_leftCornerSide.setSize({1.4f, 34.f});
    m_leftCornerSide.setPosition({12.f, 12.f});
    m_leftCornerSide.setFillColor(sf::Color(255, 190, 82, 62));

    m_rightCornerTop.setSize({38.f, 1.4f});
    m_rightCornerTop.setPosition({w - 50.f, 12.f});
    m_rightCornerTop.setFillColor(sf::Color(255, 190, 82, 75));

    m_rightCornerSide.setSize({1.4f, 34.f});
    m_rightCornerSide.setPosition({w - 13.4f, 12.f});
    m_rightCornerSide.setFillColor(sf::Color(255, 190, 82, 62));

    for (int i = 0; i < 5; ++i)
        buildShipIcon(m_lifeShips[static_cast<std::size_t>(i)], 28.f + i * 19.f, 48.f, 0.95f);

    m_bottomCoreGlow.setRadius(33.f);
    m_bottomCoreGlow.setOrigin({33.f, 33.f});
    m_bottomCoreGlow.setPosition({w / 2.f, h - 60.f});
    m_bottomCoreGlow.setFillColor(sf::Color(0, 210, 255, 20));

    m_bottomCoreRing.setRadius(25.f);
    m_bottomCoreRing.setOrigin({25.f, 25.f});
    m_bottomCoreRing.setPosition({w / 2.f, h - 60.f});
    m_bottomCoreRing.setPointCount(72);
    m_bottomCoreRing.setFillColor(sf::Color::Transparent);
    m_bottomCoreRing.setOutlineThickness(1.4f);
    m_bottomCoreRing.setOutlineColor(sf::Color(0, 220, 255, 115));

    m_bottomCoreInnerRing.setRadius(17.f);
    m_bottomCoreInnerRing.setOrigin({17.f, 17.f});
    m_bottomCoreInnerRing.setPosition({w / 2.f, h - 60.f});
    m_bottomCoreInnerRing.setPointCount(48);
    m_bottomCoreInnerRing.setFillColor(sf::Color::Transparent);
    m_bottomCoreInnerRing.setOutlineThickness(1.f);
    m_bottomCoreInnerRing.setOutlineColor(sf::Color(255, 205, 95, 90));

    m_bottomCoreDot.setRadius(4.4f);
    m_bottomCoreDot.setOrigin({4.4f, 4.4f});
    m_bottomCoreDot.setPosition({w / 2.f, h - 60.f});
    m_bottomCoreDot.setFillColor(sf::Color(255, 220, 105, 190));

    for (int i = 0; i < 4; ++i)
    {
        m_weaponTicks[static_cast<std::size_t>(i)].setSize({10.f, 1.2f});
        m_weaponTicks[static_cast<std::size_t>(i)].setOrigin({5.f, 0.6f});
        m_weaponTicks[static_cast<std::size_t>(i)].setFillColor(sf::Color(255, 220, 120, 100));
    }

    m_weaponTicks[0].setPosition({w / 2.f, h - 91.f});
    m_weaponTicks[1].setPosition({w / 2.f + 31.f, h - 60.f});
    m_weaponTicks[2].setPosition({w / 2.f, h - 29.f});
    m_weaponTicks[3].setPosition({w / 2.f - 31.f, h - 60.f});

    m_weaponTicks[1].setRotation(sf::degrees(90.f));
    m_weaponTicks[3].setRotation(sf::degrees(90.f));

    m_overlay.setSize({w, h});
    m_overlay.setFillColor(sf::Color(0, 0, 0, 175));

    m_introDimmer.setSize({w, h});
    m_introDimmer.setFillColor(sf::Color(0, 0, 0, 0));

    m_introPanelGlow.setSize({780.f, 168.f});
    m_introPanelGlow.setOrigin({390.f, 84.f});
    m_introPanelGlow.setPosition({w / 2.f, h / 2.f - 6.f});
    m_introPanelGlow.setFillColor(sf::Color(3, 12, 26, 0));

    m_introGoldLineLeft.setSize({250.f, 2.f});
    m_introGoldLineLeft.setOrigin({250.f, 1.f});
    m_introGoldLineLeft.setPosition({w / 2.f - 120.f, h / 2.f - 58.f});
    m_introGoldLineLeft.setFillColor(sf::Color(255, 205, 95, 0));

    m_introGoldLineRight.setSize({250.f, 2.f});
    m_introGoldLineRight.setOrigin({0.f, 1.f});
    m_introGoldLineRight.setPosition({w / 2.f + 120.f, h / 2.f - 58.f});
    m_introGoldLineRight.setFillColor(sf::Color(255, 205, 95, 0));

    m_introCyanLineLeft.setSize({155.f, 1.f});
    m_introCyanLineLeft.setOrigin({155.f, 0.5f});
    m_introCyanLineLeft.setPosition({w / 2.f - 85.f, h / 2.f + 58.f});
    m_introCyanLineLeft.setFillColor(sf::Color(70, 225, 255, 0));

    m_introCyanLineRight.setSize({155.f, 1.f});
    m_introCyanLineRight.setOrigin({0.f, 0.5f});
    m_introCyanLineRight.setPosition({w / 2.f + 85.f, h / 2.f + 58.f});
    m_introCyanLineRight.setFillColor(sf::Color(70, 225, 255, 0));

    m_introGlyphLeft.setRadius(3.f);
    m_introGlyphLeft.setOrigin({3.f, 3.f});
    m_introGlyphLeft.setPosition({w / 2.f - 105.f, h / 2.f + 58.f});
    m_introGlyphLeft.setFillColor(sf::Color(255, 220, 130, 0));

    m_introGlyphRight.setRadius(3.f);
    m_introGlyphRight.setOrigin({3.f, 3.f});
    m_introGlyphRight.setPosition({w / 2.f + 105.f, h / 2.f + 58.f});
    m_introGlyphRight.setFillColor(sf::Color(255, 220, 130, 0));
}


void HUD::rebuildText()
{
    const float w = static_cast<float>(m_windowWidth);
    const float h = static_cast<float>(m_windowHeight);

    m_livesLabel.setPosition({24.f, 21.f});

    for (int i = 0; i < 5; ++i)
    {
        if (i < m_lives)
        {
            m_lifeShips[static_cast<std::size_t>(i)].setFillColor(sf::Color(255, 205, 90, 225));
            m_lifeShips[static_cast<std::size_t>(i)].setOutlineColor(sf::Color(255, 240, 175, 165));
        }
        else
        {
            m_lifeShips[static_cast<std::size_t>(i)].setFillColor(sf::Color(45, 48, 60, 130));
            m_lifeShips[static_cast<std::size_t>(i)].setOutlineColor(sf::Color(120, 115, 100, 70));
        }
    }

    m_scoreLabel.setPosition({w - 214.f, 21.f});

    m_scoreText.setString(std::to_string(m_score));
    auto scoreBounds = m_scoreText.getLocalBounds();
    m_scoreText.setOrigin({scoreBounds.position.x + scoreBounds.size.x, scoreBounds.position.y});
    m_scoreText.setPosition({w - 26.f, 39.f});

    m_levelText.setString("LEVEL " + std::to_string(m_level) + " - " + getLevelName(m_level));
    centerText(m_levelText, w / 2.f, 76.f);

    m_waveText.setString("WAVE " + std::to_string(m_wave));
    centerText(m_waveText, w / 2.f, 96.f);

    centerText(m_weaponLabel, w / 2.f, h - 93.f);
    centerText(m_weaponText, w / 2.f, h - 26.f);
}

void HUD::update(int score, int lives, int wave)
{
    update(score, lives, wave, m_level);
}

void HUD::update(int score, int lives, int wave, int level)
{
    const int newScore = std::max(0, score);

    if (newScore != m_score)
    {
        m_lastScore = m_score;
        m_scorePulseClock.restart();
    }

    m_score = newScore;
    m_lives = std::clamp(lives, 0, 5);
    m_wave = std::max(1, wave);
    m_level = std::clamp(level, 1, 5);

    rebuildText();
}

void HUD::triggerLevelIntro(int level, int wave)
{
    m_levelIntroActive = true;
    m_levelIntroTimer = 0.f;

    int safeLevel = std::clamp(level, 1, 5);
    int safeWave = std::max(1, wave);

    m_introTitleText.setString("LEVEL " + std::to_string(safeLevel) + " - " + getLevelName(safeLevel));
    m_introWaveText.setString(getLevelIntroLine1(safeLevel));
    m_introSubtitleText.setString(getLevelIntroLine2(safeLevel));
    m_introThirdText.setString(getLevelIntroLine3(safeLevel));

    const float w = static_cast<float>(m_windowWidth);
    const float h = static_cast<float>(m_windowHeight);

    centerText(m_introWaveText, w / 2.f, h / 2.f - 72.f);
    centerText(m_introTitleText, w / 2.f, h / 2.f - 24.f);
    centerText(m_introSubtitleText, w / 2.f, h / 2.f + 24.f);
    centerText(m_introThirdText, w / 2.f, h / 2.f + 58.f);
}

void HUD::updateLevelIntro(sf::Time dt)
{
    if (!m_levelIntroActive)
        return;

    m_levelIntroTimer += dt.asSeconds();

    if (m_levelIntroTimer >= m_levelIntroDuration)
    {
        m_levelIntroTimer = m_levelIntroDuration;
        m_levelIntroActive = false;
    }
}

bool HUD::isLevelIntroActive() const
{
    return m_levelIntroActive;
}

void HUD::setGameOverScore(int score)
{
    m_finalScoreText.setString("FINAL SCORE: " + std::to_string(score));
    centerText(m_finalScoreText,
               static_cast<float>(m_windowWidth) / 2.f,
               static_cast<float>(m_windowHeight) / 2.f + 10.f);
}

void HUD::draw(sf::RenderWindow& window) const
{
    const float t = m_animationClock.getElapsedTime().asSeconds();

    const float breath = smoothPulse(t, 1.8f);
    const float shimmer = smoothPulse(t, 3.4f);
    const float weaponPulse = smoothPulse(t, 2.1f);

    const float scoreAge = m_scorePulseClock.getElapsedTime().asSeconds();
    const float scorePulse = std::max(0.f, 1.f - scoreAge * 2.8f);

    sf::RectangleShape animatedTopGlow = m_topGlowLine;
    animatedTopGlow.setFillColor(sf::Color(0, 210, 255, static_cast<std::uint8_t>(14 + breath * 18)));

    sf::RectangleShape animatedTopCore = m_topLineCore;
    animatedTopCore.setFillColor(sf::Color(255, 226, 150, static_cast<std::uint8_t>(105 + shimmer * 45)));

    sf::Text animatedLevel = m_levelText;
    animatedLevel.setFillColor(sf::Color(238, 233, 218, static_cast<std::uint8_t>(220 + breath * 28)));

    sf::Text animatedWave = m_waveText;
    animatedWave.setFillColor(sf::Color(85, 225, 255, static_cast<std::uint8_t>(170 + breath * 55)));

    sf::Text animatedScore = m_scoreText;
    animatedScore.setFillColor(sf::Color(
        255,
        static_cast<std::uint8_t>(214 + scorePulse * 28),
        static_cast<std::uint8_t>(105 + scorePulse * 35),
        235
    ));

    sf::CircleShape animatedGlow = m_bottomCoreGlow;
    animatedGlow.setScale({1.f + weaponPulse * 0.12f, 1.f + weaponPulse * 0.12f});
    animatedGlow.setFillColor(sf::Color(0, 210, 255, static_cast<std::uint8_t>(16 + weaponPulse * 18)));

    sf::CircleShape animatedRing = m_bottomCoreRing;
    animatedRing.setScale({1.f + weaponPulse * 0.04f, 1.f + weaponPulse * 0.04f});
    animatedRing.setRotation(sf::degrees(t * 12.f));
    animatedRing.setOutlineColor(sf::Color(0, 220, 255, static_cast<std::uint8_t>(90 + weaponPulse * 45)));

    sf::CircleShape animatedInnerRing = m_bottomCoreInnerRing;
    animatedInnerRing.setRotation(sf::degrees(-t * 18.f));
    animatedInnerRing.setOutlineColor(sf::Color(255, 205, 95, static_cast<std::uint8_t>(70 + weaponPulse * 35)));

    sf::CircleShape animatedDot = m_bottomCoreDot;
    animatedDot.setFillColor(sf::Color(255, 220, 105, static_cast<std::uint8_t>(165 + weaponPulse * 55)));

    window.draw(m_leftCornerTop);
    window.draw(m_leftCornerSide);
    window.draw(m_rightCornerTop);
    window.draw(m_rightCornerSide);

    window.draw(animatedTopGlow);
    window.draw(m_topLine);
    window.draw(animatedTopCore);

    window.draw(m_leftPanelBack);
    window.draw(m_rightPanelBack);
    window.draw(m_bottomPanelBack);

    window.draw(m_leftTopLine);
    window.draw(m_rightTopLine);

    window.draw(m_centerLineLeft);
    window.draw(m_centerLineRight);
    window.draw(m_centerGoldLeft);
    window.draw(m_centerGoldRight);
    window.draw(m_centerGlyphLeft);
    window.draw(m_centerGlyphRight);
    window.draw(m_waveLine);

    window.draw(m_livesLabel);
    for (const auto& ship : m_lifeShips)
        window.draw(ship);

    window.draw(animatedLevel);
    window.draw(animatedWave);

    window.draw(m_scoreLabel);
    window.draw(animatedScore);

    window.draw(m_bottomLineLeft);
    window.draw(m_bottomLineRight);
    window.draw(m_bottomCyanLeft);
    window.draw(m_bottomCyanRight);

    window.draw(animatedGlow);
    window.draw(animatedRing);
    window.draw(animatedInnerRing);
    window.draw(animatedDot);

    for (const auto& tick : m_weaponTicks)
        window.draw(tick);

    window.draw(m_weaponLabel);
    window.draw(m_weaponText);

    window.draw(m_titleText);
}

void HUD::drawLevelIntro(sf::RenderWindow& window) const
{
    if (!m_levelIntroActive && m_levelIntroTimer >= m_levelIntroDuration)
        return;

    float normalized = std::clamp(m_levelIntroTimer / m_levelIntroDuration, 0.f, 1.f);

    float fadeIn = std::clamp(normalized / 0.22f, 0.f, 1.f);
    float fadeOut = std::clamp((1.f - normalized) / 0.28f, 0.f, 1.f);
    float alphaT = std::min(fadeIn, fadeOut);

    alphaT = alphaT * alphaT * (3.f - 2.f * alphaT);

    float t = m_animationClock.getElapsedTime().asSeconds();
    float pulse = smoothPulse(t, 2.7f);
    float slide = (1.f - fadeIn) * 18.f;

    auto alpha = [](float value) -> std::uint8_t
    {
        return static_cast<std::uint8_t>(std::clamp(value, 0.f, 255.f));
    };

    sf::RectangleShape dimmer = m_introDimmer;
    dimmer.setFillColor(sf::Color(0, 0, 0, alpha(98.f * alphaT)));
    window.draw(dimmer);

    sf::RectangleShape panel = m_introPanelGlow;
    panel.setScale({1.f + 0.018f * pulse, 1.f});
    panel.setPosition({panel.getPosition().x, panel.getPosition().y + slide});
    panel.setFillColor(sf::Color(3, 12, 26, alpha(62.f * alphaT)));
    window.draw(panel);

    sf::RectangleShape goldLeft = m_introGoldLineLeft;
    sf::RectangleShape goldRight = m_introGoldLineRight;
    sf::RectangleShape cyanLeft = m_introCyanLineLeft;
    sf::RectangleShape cyanRight = m_introCyanLineRight;

    goldLeft.setPosition({goldLeft.getPosition().x - slide * 0.6f, goldLeft.getPosition().y + slide});
    goldRight.setPosition({goldRight.getPosition().x + slide * 0.6f, goldRight.getPosition().y + slide});
    cyanLeft.setPosition({cyanLeft.getPosition().x - slide * 0.35f, cyanLeft.getPosition().y + slide});
    cyanRight.setPosition({cyanRight.getPosition().x + slide * 0.35f, cyanRight.getPosition().y + slide});

    goldLeft.setFillColor(sf::Color(255, 205, 95, alpha((115.f + pulse * 55.f) * alphaT)));
    goldRight.setFillColor(sf::Color(255, 205, 95, alpha((115.f + pulse * 55.f) * alphaT)));
    cyanLeft.setFillColor(sf::Color(70, 225, 255, alpha((72.f + pulse * 44.f) * alphaT)));
    cyanRight.setFillColor(sf::Color(70, 225, 255, alpha((72.f + pulse * 44.f) * alphaT)));

    window.draw(goldLeft);
    window.draw(goldRight);
    window.draw(cyanLeft);
    window.draw(cyanRight);

    sf::CircleShape glyphLeft = m_introGlyphLeft;
    sf::CircleShape glyphRight = m_introGlyphRight;
    glyphLeft.setPosition({glyphLeft.getPosition().x - slide * 0.25f, glyphLeft.getPosition().y + slide});
    glyphRight.setPosition({glyphRight.getPosition().x + slide * 0.25f, glyphRight.getPosition().y + slide});
    glyphLeft.setFillColor(sf::Color(255, 225, 135, alpha((120.f + pulse * 75.f) * alphaT)));
    glyphRight.setFillColor(sf::Color(255, 225, 135, alpha((120.f + pulse * 75.f) * alphaT)));
    window.draw(glyphLeft);
    window.draw(glyphRight);

    sf::Text wave = m_introWaveText;
    sf::Text title = m_introTitleText;
    sf::Text subtitle = m_introSubtitleText;
    sf::Text third = m_introThirdText;

    wave.move({0.f, slide});
    title.move({0.f, slide});
    subtitle.move({0.f, slide});
    third.move({0.f, slide});

    wave.setFillColor(sf::Color(255, 205, 95, alpha(175.f * alphaT)));
    title.setFillColor(sf::Color(255, 232, 165, alpha(245.f * alphaT)));
    subtitle.setFillColor(sf::Color(145, 235, 255, alpha(205.f * alphaT)));
    third.setFillColor(sf::Color(255, 220, 145, alpha(215.f * alphaT)));

    window.draw(wave);
    window.draw(title);
    window.draw(subtitle);
    window.draw(third);
}

void HUD::drawGameOver(sf::RenderWindow& window) const
{
    window.draw(m_overlay);
    window.draw(m_gameOverText);
    window.draw(m_finalScoreText);
    window.draw(m_restartText);
}
