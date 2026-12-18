#pragma once

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <vector>
#include <random>
#include <optional>
#include <string>

#include "Player.hpp"
#include "Bullet.hpp"
#include "Enemy.hpp"
#include "HUD.hpp"
#include "Starfield.hpp"
#include "BackgroundRenderer.hpp"
#include "ResourceManager.hpp"

class Game
{
public:
    Game();

    void run();

private:
    enum class State
    {
        Intro,
        MainMenu,
        Playing,
        GameOver,
        Victory
    };

    enum class VictoryPhase
    {
        CorruptionDissolve,
        ChakraForming,
        DharmaRestored,
        SoulsFreed
    };

    struct Explosion
    {
        sf::Vector2f position;
        float radius;
        float maxRadius;
        float alpha;
        sf::Color color;
    };

    struct ImpactSpark
    {
        sf::Vector2f position;
        sf::Vector2f velocity;
        float life;
        float maxLife;
        float size;
    };

    struct EnemyBeam
    {
        sf::Vector2f position;
        sf::Vector2f velocity;
        float life;
        float radius;
        bool active;
    };

    struct AsteroidObstacle
    {
        sf::Vector2f position;
        sf::Vector2f velocity;
        float radius;
        float rotation;
        float rotationSpeed;
        float phase;
        float alpha;
        int points;
        bool active;
    };

    struct BrahmastraBeam
    {
        bool charging = false;
        bool firing = false;
        bool ready = true;
        sf::Vector2f origin;
        float chargeTimer = 0.f;
        float fireTimer = 0.f;
        float cooldownTimer = 0.f;
        float pulse = 0.f;
        float damageTickTimer = 0.f;
        bool damageApplied = false;
        bool keyHeldLastFrame = false;
    };

    struct BossProjectile
    {
        sf::Vector2f position;
        sf::Vector2f velocity;
        float radius = 8.f;
        float life = 4.f;
        bool active = false;
    };

    struct BossData
    {
        bool active = false;
        bool intro = false;
        bool defeated = false;
        bool textureLoaded = false;

        sf::Texture texture;
        std::optional<sf::Sprite> sprite;

        sf::Vector2f position{640.f, -180.f};
        sf::Vector2f velocity{0.f, 0.f};

        float hp = 1000.f;
        float maxHp = 1000.f;

        float introTimer = 0.f;
        float attackTimer = 0.f;
        float hitFlashTimer = 0.f;
        float ragePulse = 0.f;
        float defeatTimer = 0.f;

        bool rageMode = false;
    };

private:
    void processEvents();
    void update(sf::Time dt);
    void render();

    void updateIntroAndMenu(sf::Time dt);
    void loadIntroAssets();
    void loadMainMenuAssets();
    void drawCinematicIntro();
    void drawMainMenu();
    void drawSacredDiamond(sf::RenderWindow& window, sf::Vector2f position, float radius, sf::Color color, float rotation);

    void loadAudio();
    void stopAllMusic();
    std::string findAssetPath(const std::string& relativePath);
    void playBulletSound();
    void playBrahmastraSound();
    void playEnemyHitSound();
    void playBossIntroSound();
    void playMenuSelectSound();

    void spawnEnemy();
    void firePlayerWeapon();
    void updateBrahmastra(sf::Time dt);
    void drawBrahmastra();
    Bullet::Style getBulletStyleForLevel(int level) const;
    float getBulletSpeedForLevel(int level) const;
    void spawnAsteroid();
    void drawAsteroid(const AsteroidObstacle& asteroid);
    void handleCollisions();
    void cleanupInactiveObjects();

    void loadBossAssets();
    void startBossFight();
    void updateBoss(sf::Time dt);
    void drawBoss();
    void drawBossHealthBar();
    void drawBossWarning();
    void startVictoryEnding();
    void updateVictoryEnding(sf::Time dt);
    void drawVictoryScreen();
    void drawSudarshanChakra(float progress);
    void drawVictoryText();
    void spawnBossProjectile(sf::Vector2f position, sf::Vector2f velocity, float radius = 8.f);
    void fireBossAttackPattern();
    void handleBossCollisions();
    sf::FloatRect getBossBounds() const;

    void resetGame();

    int calculateLevelFromWave(int wave) const;
    float getSpawnIntervalForLevel(int level) const;

private:
    static constexpr unsigned WINDOW_WIDTH  = 1280;
    static constexpr unsigned WINDOW_HEIGHT = 720;

    sf::RenderWindow m_window;

    ResourceManager m_resources;

    BackgroundRenderer m_background;
    Starfield m_starfield;

    Player m_player;

    std::vector<Bullet> m_playerBullets;
    std::vector<Enemy>  m_enemies;
    std::vector<EnemyBeam> m_enemyBeams;
    std::vector<AsteroidObstacle> m_asteroids;

    std::vector<Explosion> m_explosions;
    std::vector<ImpactSpark> m_sparks;

    BrahmastraBeam m_brahmastra;
    BossData m_boss;
    std::vector<BossProjectile> m_bossProjectiles;
    VictoryPhase m_victoryPhase = VictoryPhase::CorruptionDissolve;
    float m_victoryTimer = 0.f;
    float m_victoryPhaseTimer = 0.f;
    int m_finalSoulsFreed = 0;

    HUD m_hud;

    InputState m_input;

    State m_state;

    float m_introTimer;
    float m_menuTimer;
    int m_menuSelection;

    sf::Texture m_menuBackgroundTexture;
    std::optional<sf::Sprite> m_menuBackgroundSprite;
    sf::Font m_menuTitleFont;
    sf::Font m_menuOptionFont;
    bool m_menuBackgroundLoaded = false;
    bool m_menuTitleFontLoaded = false;
    bool m_menuOptionFontLoaded = false;

    sf::Texture m_introBackgroundTexture;
    std::optional<sf::Sprite> m_introBackgroundSprite;
    sf::Font m_introNarrationFont;
    sf::Font m_introTitleFont;
    bool m_introBackgroundLoaded = false;
    bool m_introNarrationFontLoaded = false;
    bool m_introTitleFontLoaded = false;

    int m_score;
    int m_wave;
    int m_currentLevel;
    int m_lastIntroLevel;

    float m_spawnTimer;
    float m_spawnInterval;

    float m_asteroidTimer;
    float m_asteroidInterval;

    float m_waveTimer;
    float m_difficultyMultiplier;


    sf::Music m_menuMusic;
    sf::Music m_gameplayMusic;
    sf::Music m_endingMusic;

    sf::SoundBuffer m_bulletBuffer;
    sf::SoundBuffer m_brahmastraBuffer;
    sf::SoundBuffer m_enemyHitBuffer;
    sf::SoundBuffer m_bossIntroBuffer;
    sf::SoundBuffer m_menuSelectBuffer;

    std::optional<sf::Sound> m_bulletSound;
    std::optional<sf::Sound> m_brahmastraSound;
    std::optional<sf::Sound> m_enemyHitSound;
    std::optional<sf::Sound> m_bossIntroSound;
    std::optional<sf::Sound> m_menuSelectSound;

    bool m_audioLoaded = false;
    bool m_menuMusicLoaded = false;
    bool m_gameplayMusicLoaded = false;
    bool m_endingMusicLoaded = false;

    std::mt19937 m_rng;
};
