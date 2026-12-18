#include "Game.hpp"
#include "Collision.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <cstdint>
#include <string>
#include <array>
#include <iostream>
#include <filesystem>
#include <system_error>

namespace
{
    float g_screenShakeTimer = 0.f;
    float g_screenShakeDuration = 0.f;
    float g_screenShakeIntensity = 0.f;

    void addCombatShake(float duration, float intensity)
    {
        g_screenShakeTimer = std::max(g_screenShakeTimer, duration);
        g_screenShakeDuration = std::max(g_screenShakeDuration, duration);
        g_screenShakeIntensity = std::max(g_screenShakeIntensity, intensity);
    }

    sf::Vector2f getCombatShakeOffset()
    {
        if (g_screenShakeTimer <= 0.f || g_screenShakeDuration <= 0.f)
            return {0.f, 0.f};

        float t = std::clamp(g_screenShakeTimer / g_screenShakeDuration, 0.f, 1.f);
        float strength = g_screenShakeIntensity * t * t;
        float waveA = std::sin(g_screenShakeTimer * 88.f);
        float waveB = std::cos(g_screenShakeTimer * 71.f);

        return {waveA * strength, waveB * strength * 0.65f};
    }

    const char* audioStatusName(sf::SoundSource::Status status)
    {
        switch (status)
        {
            case sf::SoundSource::Status::Playing:
                return "Playing";
            case sf::SoundSource::Status::Paused:
                return "Paused";
            case sf::SoundSource::Status::Stopped:
            default:
                return "Stopped";
        }
    }

    void logMusicPlayStatus(const std::string& label, const sf::Music& music)
    {
        const auto status = music.getStatus();
        std::cout << "[AUDIO] Music play status (" << label << "): " << audioStatusName(status) << std::endl;

        if (status == sf::SoundSource::Status::Playing)
        {
            std::cout << "[SUCCESS] Music is playing: " << label << std::endl;
        }
        else
        {
            std::cerr << "[ERROR] Music did not start playing: " << label << std::endl;
        }
    }
}

Game::Game()
: m_window(sf::VideoMode({WINDOW_WIDTH, WINDOW_HEIGHT}), "KALKI")
, m_resources()
, m_background(WINDOW_WIDTH, WINDOW_HEIGHT)
, m_starfield(WINDOW_WIDTH, WINDOW_HEIGHT)
, m_player(static_cast<float>(WINDOW_WIDTH) / 2.f,
           static_cast<float>(WINDOW_HEIGHT) - 100.f)
, m_hud(m_resources.getFont("main"), WINDOW_WIDTH, WINDOW_HEIGHT)
, m_input()
, m_state(State::Intro)
, m_introTimer(0.f)
, m_menuTimer(0.f)
, m_menuSelection(0)
, m_score(0)
, m_wave(1)
, m_currentLevel(1)
, m_lastIntroLevel(0)
, m_spawnTimer(0.f)
, m_spawnInterval(1.8f)
, m_asteroidTimer(0.f)
, m_asteroidInterval(6.5f)
, m_waveTimer(0.f)
, m_difficultyMultiplier(1.f)
, m_rng(std::random_device{}())
{
    m_window.setVerticalSyncEnabled(true);

    loadAudio();
    if (m_menuMusicLoaded)
    {
        m_menuMusic.play();
        logMusicPlayStatus("main_menu", m_menuMusic);
    }

    loadIntroAssets();
    loadMainMenuAssets();
    loadBossAssets();

    m_playerBullets.reserve(96);
    m_enemyBeams.reserve(48);
    m_bossProjectiles.reserve(64);
    m_enemies.reserve(32);
    m_asteroids.reserve(14);
    m_explosions.reserve(48);
    m_sparks.reserve(140);

    m_background.setLevel(m_currentLevel);
    m_player.setShipLevel(m_currentLevel);
}

void Game::run()
{
    sf::Clock clock;
    const sf::Time timeStep = sf::seconds(1.f / 60.f);
    sf::Time accumulator{};

    while (m_window.isOpen())
    {
        sf::Time frameDt = clock.restart();

        if (frameDt.asSeconds() > 0.1f)
            frameDt = sf::seconds(0.1f);

        accumulator += frameDt;

        processEvents();

        while (accumulator >= timeStep)
        {
            update(timeStep);
            accumulator -= timeStep;
        }

        render();
    }
}

void Game::processEvents()
{
    while (const auto event = m_window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            m_window.close();
            return;
        }

        if (event->is<sf::Event::FocusLost>())
        {
            m_input = {};
        }

        if (const auto* key = event->getIf<sf::Event::KeyPressed>())
        {
            if (key->code == sf::Keyboard::Key::Escape)
            {
                if (m_state == State::Playing)
                {
                    m_state = State::MainMenu;
                    m_input = {};
                    stopAllMusic();
                    if (m_menuMusicLoaded)
                    {
                        m_menuMusic.play();
                        logMusicPlayStatus("main_menu", m_menuMusic);
                    }
                }
                else
                {
                    m_window.close();
                }
                return;
            }

            if (m_state == State::Intro)
            {
                if (key->code == sf::Keyboard::Key::Enter ||
                    key->code == sf::Keyboard::Key::Space)
                {
                    m_state = State::MainMenu;
                    m_introTimer = 21.8f;
                    m_input = {};
                    playMenuSelectSound();
                }
                return;
            }

            if (m_state == State::MainMenu)
            {
                if (key->code == sf::Keyboard::Key::W || key->code == sf::Keyboard::Key::Up)
                {
                    m_menuSelection = (m_menuSelection + 2) % 3;
                    playMenuSelectSound();
                }
                else if (key->code == sf::Keyboard::Key::S || key->code == sf::Keyboard::Key::Down)
                {
                    m_menuSelection = (m_menuSelection + 1) % 3;
                    playMenuSelectSound();
                }
                else if (key->code == sf::Keyboard::Key::Enter || key->code == sf::Keyboard::Key::Space)
                {
                    playMenuSelectSound();
                    if (m_menuSelection == 0)
                    {
                        resetGame();
                    }
                    else if (m_menuSelection == 2)
                    {
                        m_window.close();
                    }
                }
                return;
            }

            if (m_state == State::Victory)
            {
                if (key->code == sf::Keyboard::Key::Enter &&
                    m_victoryPhase == VictoryPhase::SoulsFreed)
                {
                    m_state = State::MainMenu;
                    m_menuSelection = 0;
                    m_menuTimer = 0.f;
                    m_input = {};
                    stopAllMusic();
                    if (m_menuMusicLoaded)
                    {
                        m_menuMusic.play();
                        logMusicPlayStatus("main_menu", m_menuMusic);
                    }
                }
                return;
            }

            switch (key->code)
            {
                case sf::Keyboard::Key::W:
                case sf::Keyboard::Key::Up:
                    m_input.up = true;
                    break;

                case sf::Keyboard::Key::S:
                case sf::Keyboard::Key::Down:
                    m_input.down = true;
                    break;

                case sf::Keyboard::Key::A:
                case sf::Keyboard::Key::Left:
                    m_input.left = true;
                    break;

                case sf::Keyboard::Key::D:
                case sf::Keyboard::Key::Right:
                    m_input.right = true;
                    break;

                case sf::Keyboard::Key::Space:
                    m_input.shoot = true;
                    break;

                case sf::Keyboard::Key::E:
                    m_input.brahmastra = true;
                    break;

                case sf::Keyboard::Key::Enter:
                    if (m_state == State::GameOver)
                        resetGame();
                    break;

                default:
                    break;
            }
        }

        if (const auto* key = event->getIf<sf::Event::KeyReleased>())
        {
            if (m_state != State::Playing && m_state != State::GameOver)
                continue;

            switch (key->code)
            {
                case sf::Keyboard::Key::W:
                case sf::Keyboard::Key::Up:
                    m_input.up = false;
                    break;

                case sf::Keyboard::Key::S:
                case sf::Keyboard::Key::Down:
                    m_input.down = false;
                    break;

                case sf::Keyboard::Key::A:
                case sf::Keyboard::Key::Left:
                    m_input.left = false;
                    break;

                case sf::Keyboard::Key::D:
                case sf::Keyboard::Key::Right:
                    m_input.right = false;
                    break;

                case sf::Keyboard::Key::Space:
                    m_input.shoot = false;
                    break;

                case sf::Keyboard::Key::E:
                    m_input.brahmastra = false;
                    break;

                default:
                    break;
            }
        }
    }
}

void Game::update(sf::Time dt)
{
    m_background.update(dt);

    if (m_state == State::Intro || m_state == State::MainMenu)
    {
        updateIntroAndMenu(dt);
        return;
    }

    m_hud.updateLevelIntro(dt);

    if (m_state == State::Victory)
    {
        updateVictoryEnding(dt);
        return;
    }

    if (m_state != State::Playing)
        return;

    float seconds = dt.asSeconds();

    if (g_screenShakeTimer > 0.f)
    {
        g_screenShakeTimer = std::max(0.f, g_screenShakeTimer - seconds);
        if (g_screenShakeTimer <= 0.f)
        {
            g_screenShakeDuration = 0.f;
            g_screenShakeIntensity = 0.f;
        }
    }

    m_player.update(dt, m_window.getSize(), m_input);

    if (m_input.shoot && m_player.canShoot())
    {
        firePlayerWeapon();
        m_player.resetShootCooldown();
    }

    updateBrahmastra(dt);

    if (m_currentLevel >= 5 &&
        !m_hud.isLevelIntroActive() &&
        !m_boss.active &&
        !m_boss.defeated)
    {
        startBossFight();
    }

    updateBoss(dt);

    for (auto& bullet : m_playerBullets)
        bullet.update(dt);

    for (auto& enemy : m_enemies)
        enemy.update(dt);

    for (auto& asteroid : m_asteroids)
    {
        if (!asteroid.active)
            continue;

        asteroid.position += asteroid.velocity * seconds;
        asteroid.rotation += asteroid.rotationSpeed * seconds;

        if (asteroid.position.y > static_cast<float>(WINDOW_HEIGHT) + asteroid.radius * 3.f ||
            asteroid.position.x < -asteroid.radius * 4.f ||
            asteroid.position.x > static_cast<float>(WINDOW_WIDTH) + asteroid.radius * 4.f)
        {
            asteroid.active = false;
        }
    }

    for (auto& beam : m_enemyBeams)
    {
        if (!beam.active)
            continue;

        beam.position += beam.velocity * seconds;
        beam.life -= seconds;

        if (beam.life <= 0.f ||
            beam.position.y > static_cast<float>(WINDOW_HEIGHT) + 60.f ||
            beam.position.y < -60.f ||
            beam.position.x < -60.f ||
            beam.position.x > static_cast<float>(WINDOW_WIDTH) + 60.f)
        {
            beam.active = false;
        }
    }

    for (auto& bossShot : m_bossProjectiles)
    {
        if (!bossShot.active)
            continue;

        bossShot.position += bossShot.velocity * seconds;
        bossShot.life -= seconds;

        if (bossShot.life <= 0.f ||
            bossShot.position.y > static_cast<float>(WINDOW_HEIGHT) + 80.f ||
            bossShot.position.x < -80.f ||
            bossShot.position.x > static_cast<float>(WINDOW_WIDTH) + 80.f)
        {
            bossShot.active = false;
        }
    }

    for (auto& enemy : m_enemies)
    {
        if (!enemy.isActive() || m_boss.active)
            continue;

        if (enemy.getType() == Enemy::Type::Fighter && enemy.canShoot())
        {
            sf::Vector2f start = enemy.getGunPosition();
            sf::Vector2f target = m_player.getPosition();

            sf::Vector2f direction = target - start;
            float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);

            if (length > 0.f)
            {
                direction.x /= length;
                direction.y /= length;
            }
            else
            {
                direction = {0.f, 1.f};
            }

            auto spawnJealousyBolt = [&](sf::Vector2f origin, sf::Vector2f shotDirection)
            {
                float shotLength = std::sqrt(shotDirection.x * shotDirection.x + shotDirection.y * shotDirection.y);

                if (shotLength > 0.f)
                    shotDirection /= shotLength;
                else
                    shotDirection = {0.f, 1.f};

                EnemyBeam beam;
                beam.position = origin;
                beam.velocity = shotDirection * 560.f;
                beam.life = 2.15f;
                beam.radius = 4.8f;
                beam.active = true;

                m_enemyBeams.push_back(beam);
            };

            const bool doubleShot = (m_wave >= 4);

            if (doubleShot)
            {
                sf::Vector2f leftStart = start + sf::Vector2f{-8.f, 2.f};
                sf::Vector2f rightStart = start + sf::Vector2f{8.f, 2.f};

                spawnJealousyBolt(leftStart,  direction + sf::Vector2f{-0.035f, 0.015f});
                spawnJealousyBolt(rightStart, direction + sf::Vector2f{ 0.035f, 0.015f});
            }
            else
            {
                spawnJealousyBolt(start, direction);
            }

            enemy.resetShootCooldown();
        }
    }

    const bool waitingForKaliIntro =
        (m_currentLevel >= 5 && !m_boss.active && !m_boss.defeated);

    if (!m_boss.active && !waitingForKaliIntro)
    {
        m_spawnTimer += seconds;

        if (m_spawnTimer >= m_spawnInterval)
        {
            m_spawnTimer = 0.f;
            spawnEnemy();
        }
    }

    m_asteroidTimer += seconds;

    if (m_asteroidTimer >= m_asteroidInterval)
    {
        m_asteroidTimer = 0.f;
        spawnAsteroid();

        float levelPressure = std::max(0.f, static_cast<float>(m_currentLevel - 1) * 0.35f);
        m_asteroidInterval = std::max(3.2f, 7.2f - levelPressure - static_cast<float>(m_wave) * 0.06f);
    }

    m_waveTimer += seconds;

    if (m_waveTimer >= 25.f)
    {
        m_waveTimer = 0.f;
        m_wave++;

        int newLevel = calculateLevelFromWave(m_wave);
        const bool levelChanged = (newLevel != m_currentLevel);

        if (levelChanged)
        {
            m_currentLevel = newLevel;
            m_background.setLevel(m_currentLevel);
            m_player.setShipLevel(m_currentLevel);

            if (m_lastIntroLevel != m_currentLevel)
            {
                m_hud.triggerLevelIntro(m_currentLevel, m_wave);
                m_lastIntroLevel = m_currentLevel;
            }
        }

        m_difficultyMultiplier = 1.f
            + static_cast<float>(m_currentLevel - 1) * 0.22f
            + static_cast<float>(m_wave - 1) * 0.045f;

        m_spawnInterval = getSpawnIntervalForLevel(m_currentLevel);
    }

    handleCollisions();

    for (auto& ex : m_explosions)
    {
        ex.radius += seconds;

        float lifeLeft = 1.f - (ex.radius / ex.maxRadius);
        ex.alpha = std::max(0.f, lifeLeft * 255.f);
    }

    for (auto& spark : m_sparks)
    {
        spark.position += spark.velocity * seconds;
        spark.velocity *= std::max(0.f, 1.f - 5.5f * seconds);
        spark.life -= seconds;
    }

    cleanupInactiveObjects();

    m_hud.update(m_score, m_player.getLives(), m_wave, m_currentLevel);

    if (!m_player.isAlive())
    {
        m_state = State::GameOver;
        m_hud.setGameOverScore(m_score);
    }
}

void Game::render()
{
    m_window.clear();

    if (m_state == State::Intro)
    {
        drawCinematicIntro();
        m_window.display();
        return;
    }

    if (m_state == State::MainMenu)
    {
        drawMainMenu();
        m_window.display();
        return;
    }

    m_background.drawBackground(m_window);

    sf::View gameplayView = m_window.getDefaultView();
    gameplayView.move(getCombatShakeOffset());
    m_window.setView(gameplayView);

    for (const auto& enemy : m_enemies)
        enemy.draw(m_window);

    drawBoss();

    for (const auto& bullet : m_playerBullets)
        bullet.draw(m_window);

    for (const auto& ex : m_explosions)
    {
        if (ex.alpha <= 0.f)
            continue;

        float t = ex.alpha / 255.f;
        float age = ex.radius;
        float lifetime = ex.maxRadius;
        float grow = 1.f - std::exp(-age * 5.5f);
        sf::Color fxColor = ex.color;
        sf::Color hotCore(
            static_cast<uint8_t>(std::min(255, static_cast<int>(fxColor.r) + 65)),
            static_cast<uint8_t>(std::min(255, static_cast<int>(fxColor.g) + 65)),
            static_cast<uint8_t>(std::min(255, static_cast<int>(fxColor.b) + 65)),
            255
        );

        float ringRadius = 22.f + grow * 28.f;
        float ringAlpha = std::clamp(t * 135.f, 0.f, 135.f);

        float glowRadius = ringRadius + 10.f;

        sf::CircleShape glow(glowRadius);
        glow.setOrigin({glowRadius, glowRadius});
        glow.setPosition(ex.position);
        glow.setFillColor(sf::Color(fxColor.r, fxColor.g, fxColor.b,
            static_cast<uint8_t>(std::clamp(t * 34.f, 0.f, 34.f))));
        m_window.draw(glow);

        sf::CircleShape ring(ringRadius);
        ring.setOrigin({ringRadius, ringRadius});
        ring.setPosition(ex.position);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(1.6f);
        ring.setOutlineColor(sf::Color(hotCore.r, hotCore.g, hotCore.b,
            static_cast<uint8_t>(ringAlpha)));
        m_window.draw(ring);

        if (t > 0.65f)
        {
            float coreT = (t - 0.65f) / 0.35f;
            float coreRadius = 5.f + coreT * 8.f;

            sf::CircleShape core(coreRadius);
            core.setOrigin({coreRadius, coreRadius});
            core.setPosition(ex.position);
            core.setFillColor(sf::Color(hotCore.r, hotCore.g, hotCore.b,
                static_cast<uint8_t>(std::clamp(coreT * 150.f, 0.f, 150.f))));
            m_window.draw(core);
        }

        constexpr int PARTICLE_COUNT = 10;

        unsigned seed =
            static_cast<unsigned>(std::abs(ex.position.x) * 73856093) ^
            static_cast<unsigned>(std::abs(ex.position.y) * 19349663);

        auto rand01 = [](unsigned& s) -> float
        {
            s ^= s << 13;
            s ^= s >> 17;
            s ^= s << 5;
            return static_cast<float>(s & 0xFFFFu) / 65535.f;
        };

        for (int i = 0; i < PARTICLE_COUNT; ++i)
        {
            float randomA = rand01(seed);
            float randomB = rand01(seed);
            float randomC = rand01(seed);

            float angle = randomA * 6.2831853f;
            float distance = (18.f + randomB * 38.f) * grow;

            sf::Vector2f pos =
            {
                ex.position.x + std::cos(angle) * distance,
                ex.position.y + std::sin(angle) * distance - age * 8.f
            };

            float sparkleRadius = 1.2f + randomC * 1.8f;
            float sparkleAlpha = std::clamp(t * 95.f, 0.f, 95.f);

            sf::CircleShape sparkle(sparkleRadius);
            sparkle.setOrigin({sparkleRadius, sparkleRadius});
            sparkle.setPosition(pos);
            sparkle.setFillColor(sf::Color(hotCore.r, hotCore.g, hotCore.b,
                static_cast<uint8_t>(sparkleAlpha)));

            m_window.draw(sparkle);
        }

        float rise = age / lifetime;
        sf::Vector2f soulPos =
        {
            ex.position.x,
            ex.position.y - rise * 38.f
        };

        sf::CircleShape soul(2.5f);
        soul.setOrigin({2.5f, 2.5f});
        soul.setPosition(soulPos);
        soul.setFillColor(sf::Color(hotCore.r, hotCore.g, hotCore.b,
            static_cast<uint8_t>(std::clamp(t * 115.f, 0.f, 115.f))));
        m_window.draw(soul);
    }

    for (const auto& beam : m_enemyBeams)
    {
        if (!beam.active)
            continue;

        float angle = std::atan2(beam.velocity.y, beam.velocity.x) * 180.f / 3.14159265f + 90.f;

        sf::CircleShape outer(beam.radius + 5.f);
        outer.setOrigin({beam.radius + 5.f, beam.radius + 5.f});
        outer.setPosition(beam.position);
        outer.setScale({0.75f, 2.8f});
        outer.setRotation(sf::degrees(angle));
        outer.setFillColor(sf::Color(0, 255, 105, 46));
        m_window.draw(outer);

        sf::CircleShape middle(beam.radius + 2.f);
        middle.setOrigin({beam.radius + 2.f, beam.radius + 2.f});
        middle.setPosition(beam.position);
        middle.setScale({0.55f, 2.35f});
        middle.setRotation(sf::degrees(angle));
        middle.setFillColor(sf::Color(35, 255, 125, 132));
        m_window.draw(middle);

        for (int i = 1; i <= 2; ++i)
        {
            sf::Vector2f trailPos = beam.position - (beam.velocity * (0.018f * static_cast<float>(i)));
            float trailRadius = std::max(1.2f, beam.radius * (0.55f - 0.12f * static_cast<float>(i)));

            sf::CircleShape trail(trailRadius, 12);
            trail.setOrigin({trailRadius, trailRadius});
            trail.setPosition(trailPos);
            trail.setFillColor(sf::Color(65, 255, 150, static_cast<std::uint8_t>(72 - i * 22)));
            m_window.draw(trail);
        }

        sf::CircleShape core(beam.radius);
        core.setOrigin({beam.radius, beam.radius});
        core.setPosition(beam.position);
        core.setScale({0.38f, 2.05f});
        core.setRotation(sf::degrees(angle));
        core.setFillColor(sf::Color(205, 255, 225, 228));
        m_window.draw(core);
    }

    for (const auto& bossShot : m_bossProjectiles)
    {
        if (!bossShot.active)
            continue;

        sf::CircleShape outer(bossShot.radius + 9.f, 32);
        outer.setOrigin({outer.getRadius(), outer.getRadius()});
        outer.setPosition(bossShot.position);
        outer.setFillColor(sf::Color(255, 0, 25, 45));
        m_window.draw(outer);

        sf::CircleShape middle(bossShot.radius + 3.f, 28);
        middle.setOrigin({middle.getRadius(), middle.getRadius()});
        middle.setPosition(bossShot.position);
        middle.setFillColor(sf::Color(210, 12, 35, 150));
        m_window.draw(middle);

        sf::CircleShape core(bossShot.radius * 0.55f, 24);
        core.setOrigin({core.getRadius(), core.getRadius()});
        core.setPosition(bossShot.position);
        core.setFillColor(sf::Color(255, 185, 155, 230));
        m_window.draw(core);
    }

    m_player.draw(m_window);

    drawBrahmastra();

    for (const auto& asteroid : m_asteroids)
    {
        if (asteroid.active)
            drawAsteroid(asteroid);
    }

    for (const auto& spark : m_sparks)
    {
        if (spark.life <= 0.f)
            continue;

        float t = spark.life / spark.maxLife;
        float radius = std::max(1.f, spark.size * t);

        sf::CircleShape dot(radius);
        dot.setOrigin({radius, radius});
        dot.setPosition(spark.position);

        uint8_t alpha = static_cast<uint8_t>(std::clamp(t * 170.f, 0.f, 170.f));

        dot.setFillColor(sf::Color(185, 245, 255, alpha));
        m_window.draw(dot);
    }

    m_window.setView(m_window.getDefaultView());

    m_background.drawVignette(m_window);

    m_hud.draw(m_window);
    drawBossHealthBar();
    drawBossWarning();
    m_hud.drawLevelIntro(m_window);

    if (m_state == State::GameOver)
        m_hud.drawGameOver(m_window);

    if (m_state == State::Victory)
        drawVictoryScreen();

    m_window.display();
}



std::string Game::findAssetPath(const std::string& relativePath)
{
    namespace fs = std::filesystem;

    std::error_code cwdError;
    const fs::path cwd = fs::current_path(cwdError);

    if (cwdError)
    {
        std::cerr << "[AUDIO] Current working directory: <unavailable> (" << cwdError.message() << ")" << std::endl;
    }
    else
    {
        std::cout << "[AUDIO] Current working directory: " << cwd.string() << std::endl;
    }

    std::vector<std::string> relativeVariants;
    relativeVariants.push_back(relativePath);

    const std::string musicPrefix = "assets/audio/music/";
    const std::string sfxPrefix = "assets/audio/sfx/";

    if (relativePath.rfind(musicPrefix, 0) == 0)
    {
        relativeVariants.push_back("assets/music/" + relativePath.substr(musicPrefix.size()));
    }
    else if (relativePath.rfind(sfxPrefix, 0) == 0)
    {
        relativeVariants.push_back("assets/sfx/" + relativePath.substr(sfxPrefix.size()));
    }

    const std::vector<fs::path> bases =
    {
        "",
        "..",
        "../..",
        "../../..",
        "../../../..",
        "../../../../..",
        "KalkiGame",
        "../KalkiGame",
        "../../KalkiGame",
        "../../../KalkiGame",
        "../Resources",
        "../../Resources",
        "../../../Resources",
        "../../../../Resources",
        "../../../../../Resources"
    };

    std::cout << "[AUDIO] Resolving asset: " << relativePath << std::endl;

    for (const auto& variant : relativeVariants)
    {
        for (const auto& base : bases)
        {
            fs::path candidate = base.empty() ? fs::path(variant) : base / variant;
            std::error_code existsError;
            const bool exists = fs::exists(candidate, existsError);

            std::cout << "[AUDIO] Checking: " << candidate.string();
            if (existsError)
            {
                std::cout << " -> ERROR: " << existsError.message() << std::endl;
            }
            else
            {
                std::cout << " -> " << (exists ? "FOUND" : "missing") << std::endl;
            }

            if (exists)
            {
                std::cout << "[AUDIO] Using asset path: " << candidate.string() << std::endl;
                return candidate.string();
            }
        }
    }

    std::cerr << "[ERROR] Could not resolve asset path: " << relativePath << std::endl;
    std::cerr << "[ERROR] Check that assets folder is copied next to the executable or working directory is project root." << std::endl;
    return relativePath;
}

void Game::loadAudio()
{
    namespace fs = std::filesystem;

    bool allLoaded = true;

    std::error_code cwdError;
    const fs::path cwd = fs::current_path(cwdError);

    std::cout << "========== AUDIO DEBUG START ==========" << std::endl;
    if (cwdError)
    {
        std::cerr << "[AUDIO] Current working directory: <unavailable> (" << cwdError.message() << ")" << std::endl;
    }
    else
    {
        std::cout << "[AUDIO] Current working directory: " << cwd.string() << std::endl;
    }

    auto pathExists = [](const std::string& path)
    {
        std::error_code existsError;
        const bool exists = fs::exists(path, existsError);

        if (existsError)
        {
            std::cerr << "[ERROR] Could not check audio path: " << path << " (" << existsError.message() << ")" << std::endl;
            return false;
        }

        std::cout << "[AUDIO] Exists before load: " << path << " -> " << (exists ? "yes" : "no") << std::endl;
        return exists;
    };

    auto loadMusic = [&](sf::Music& music, bool& loadedFlag, const std::string& relativePath, float volume)
    {
        const std::string path = findAssetPath(relativePath);
        std::cout << "[AUDIO] Attempting music: " << relativePath << std::endl;
        std::cout << "[AUDIO] Resolved music path: " << path << std::endl;

        if (!pathExists(path))
        {
            std::cerr << "[ERROR] Failed to load music: " << relativePath << std::endl;
            loadedFlag = false;
            allLoaded = false;
            return;
        }

        loadedFlag = music.openFromFile(path);
        if (loadedFlag)
        {
            music.setLooping(true);
            music.setVolume(volume);
            std::cout << "[SUCCESS] Loaded music: " << relativePath << " (" << path << ")" << std::endl;
        }
        else
        {
            std::cerr << "[ERROR] Failed to load music: " << relativePath << " (" << path << ")" << std::endl;
            allLoaded = false;
        }
    };

    auto loadSfx = [&](sf::SoundBuffer& buffer, std::optional<sf::Sound>& sound, const std::string& relativePath, float volume)
    {
        const std::string path = findAssetPath(relativePath);
        std::cout << "[AUDIO] Attempting SFX: " << relativePath << std::endl;
        std::cout << "[AUDIO] Resolved SFX path: " << path << std::endl;

        if (!pathExists(path))
        {
            std::cerr << "[ERROR] Failed to load SFX: " << relativePath << std::endl;
            allLoaded = false;
            return;
        }

        if (buffer.loadFromFile(path))
        {
            sound.emplace(buffer);
            sound->setVolume(volume);
            std::cout << "[SUCCESS] Loaded SFX: " << relativePath << " (" << path << ")" << std::endl;
        }
        else
        {
            std::cerr << "[ERROR] Failed to load SFX: " << relativePath << " (" << path << ")" << std::endl;
            allLoaded = false;
        }
    };

    m_audioLoaded = false;
    m_menuMusicLoaded = false;
    m_gameplayMusicLoaded = false;
    m_endingMusicLoaded = false;

    m_bulletSound.reset();
    m_brahmastraSound.reset();
    m_enemyHitSound.reset();
    m_bossIntroSound.reset();
    m_menuSelectSound.reset();

    loadMusic(m_menuMusic, m_menuMusicLoaded, "assets/audio/music/main_menu.ogg", 30.f);
    loadMusic(m_gameplayMusic, m_gameplayMusicLoaded, "assets/audio/music/gameplay.ogg", 25.f);
    loadMusic(m_endingMusic, m_endingMusicLoaded, "assets/audio/music/ending.ogg", 32.f);

    loadSfx(m_bulletBuffer, m_bulletSound, "assets/audio/sfx/bullet.wav", 55.f);
    loadSfx(m_brahmastraBuffer, m_brahmastraSound, "assets/audio/sfx/brahmastra.wav", 80.f);
    loadSfx(m_enemyHitBuffer, m_enemyHitSound, "assets/audio/sfx/enemy_hit.wav", 50.f);
    loadSfx(m_bossIntroBuffer, m_bossIntroSound, "assets/audio/sfx/boss_intro.wav", 85.f);
    loadSfx(m_menuSelectBuffer, m_menuSelectSound, "assets/audio/sfx/menu_select.wav", 45.f);

    m_audioLoaded = allLoaded;

    if (m_audioLoaded)
    {
        std::cout << "[AUDIO SYSTEM READY]" << std::endl;
    }
    else
    {
        std::cerr << "[ERROR] Audio system is NOT ready." << std::endl;
        std::cerr << "Check that assets folder is copied next to the executable or working directory is project root." << std::endl;
    }

    std::cout << "=========== AUDIO DEBUG END ===========" << std::endl;
}

void Game::stopAllMusic()
{
    m_menuMusic.stop();
    m_gameplayMusic.stop();
    m_endingMusic.stop();
}

void Game::playBulletSound()
{
    if (!m_bulletSound)
        return;

    m_bulletSound->stop();
    m_bulletSound->play();
}

void Game::playBrahmastraSound()
{
    if (!m_brahmastraSound)
        return;

    m_brahmastraSound->stop();
    m_brahmastraSound->play();
}

void Game::playEnemyHitSound()
{
    if (!m_enemyHitSound)
        return;

    m_enemyHitSound->stop();
    m_enemyHitSound->play();
}

void Game::playBossIntroSound()
{
    if (!m_bossIntroSound)
        return;

    m_bossIntroSound->stop();
    m_bossIntroSound->play();
}

void Game::playMenuSelectSound()
{
    if (!m_menuSelectSound)
        return;

    m_menuSelectSound->stop();
    m_menuSelectSound->play();
}

void Game::updateIntroAndMenu(sf::Time dt)
{
    const float seconds = dt.asSeconds();

    if (m_state == State::Intro)
    {
        m_introTimer += seconds;
        if (m_introTimer >= 21.8f)
        {
            m_state = State::MainMenu;
            m_input = {};
        }
    }
    else if (m_state == State::MainMenu)
    {
        m_menuTimer += seconds;
    }
}

void Game::drawSacredDiamond(sf::RenderWindow& window, sf::Vector2f position, float radius, sf::Color color, float rotation)
{
    sf::ConvexShape diamond(4);
    diamond.setPoint(0, {0.f, -radius});
    diamond.setPoint(1, {radius, 0.f});
    diamond.setPoint(2, {0.f, radius});
    diamond.setPoint(3, {-radius, 0.f});
    diamond.setOrigin({0.f, 0.f});
    diamond.setPosition(position);
    diamond.setRotation(sf::degrees(rotation));
    diamond.setFillColor(sf::Color::Transparent);
    diamond.setOutlineColor(color);
    diamond.setOutlineThickness(1.2f);
    window.draw(diamond);
}

void Game::loadIntroAssets()
{
    m_introBackgroundLoaded = m_introBackgroundTexture.loadFromFile("assets/story/intro_bg.png");

    if (m_introBackgroundLoaded)
    {
        m_introBackgroundSprite.emplace(m_introBackgroundTexture);

        const auto textureSize = m_introBackgroundTexture.getSize();

        if (textureSize.x > 0 && textureSize.y > 0)
        {
            const float scaleX = static_cast<float>(WINDOW_WIDTH) / static_cast<float>(textureSize.x);
            const float scaleY = static_cast<float>(WINDOW_HEIGHT) / static_cast<float>(textureSize.y);
            m_introBackgroundSprite->setScale({scaleX, scaleY});
        }
    }

    m_introNarrationFontLoaded = m_introNarrationFont.openFromFile("assets/fonts/Orbitron-SemiBold.ttf");
    m_introTitleFontLoaded = m_introTitleFont.openFromFile("assets/fonts/Orbitron-Bold.ttf");

}

void Game::loadMainMenuAssets()
{
    m_menuBackgroundLoaded = m_menuBackgroundTexture.loadFromFile("assets/menu/main_menu_bg.png");

    if (m_menuBackgroundLoaded)
    {
        m_menuBackgroundSprite.emplace(m_menuBackgroundTexture);

        const auto textureSize = m_menuBackgroundTexture.getSize();

        if (textureSize.x > 0 && textureSize.y > 0)
        {
            const float scaleX = static_cast<float>(WINDOW_WIDTH) / static_cast<float>(textureSize.x);
            const float scaleY = static_cast<float>(WINDOW_HEIGHT) / static_cast<float>(textureSize.y);
            m_menuBackgroundSprite->setScale({scaleX, scaleY});
        }
    }

    m_menuTitleFontLoaded = m_menuTitleFont.openFromFile("assets/fonts/Orbitron-Bold.ttf");
    m_menuOptionFontLoaded = m_menuOptionFont.openFromFile("assets/fonts/Orbitron-SemiBold.ttf");
}

void Game::drawCinematicIntro()
{
    const sf::Font& narrationFont = m_introNarrationFontLoaded
        ? m_introNarrationFont
        : m_resources.getFont("main");

    const sf::Font& titleFont = m_introTitleFontLoaded
        ? m_introTitleFont
        : narrationFont;

    const float w = static_cast<float>(WINDOW_WIDTH);
    const float h = static_cast<float>(WINDOW_HEIGHT);
    const float t = m_introTimer;

    auto clamp01 = [](float v)
    {
        return std::clamp(v, 0.f, 1.f);
    };

    auto smooth01 = [&](float v)
    {
        v = clamp01(v);
        return v * v * (3.f - 2.f * v);
    };

    auto alphaColor = [](sf::Color c, float a)
    {
        c.a = static_cast<std::uint8_t>(std::clamp(a, 0.f, 255.f));
        return c;
    };

    auto setCentered = [](sf::Text& text, float x, float y)
    {
        auto b = text.getLocalBounds();
        text.setOrigin({b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f});
        text.setPosition({x, y});
    };

    auto fadeWindow = [&](float start, float fadeInEnd, float fadeOutStart, float end)
    {
        const float in = smooth01((t - start) / (fadeInEnd - start));
        const float out = 1.f - smooth01((t - fadeOutStart) / (end - fadeOutStart));
        return std::clamp(in * out, 0.f, 1.f);
    };

    if (m_introBackgroundLoaded && m_introBackgroundSprite.has_value())
    {
        sf::Sprite introBg = *m_introBackgroundSprite;

        const auto textureSize = m_introBackgroundTexture.getSize();
        const float zoom = 1.f + std::min(t, 21.8f) * 0.0019f;

        introBg.setOrigin({
            static_cast<float>(textureSize.x) * 0.5f,
            static_cast<float>(textureSize.y) * 0.5f
        });
        introBg.setPosition({w * 0.5f, h * 0.5f});

        const auto baseScale = m_introBackgroundSprite->getScale();
        introBg.setScale({baseScale.x * zoom, baseScale.y * zoom});

        m_window.draw(introBg);
    }
    else
    {
        sf::RectangleShape fallback({w, h});
        fallback.setFillColor(sf::Color(3, 8, 18));
        m_window.draw(fallback);
    }

    const float openingFade = 1.f - smooth01(t / 1.35f);
    const float endingFade = smooth01((t - 20.95f) / 0.85f);
    const float dimAlpha = 64.f + openingFade * 92.f + endingFade * 145.f;

    sf::RectangleShape cinematicDim({w, h});
    cinematicDim.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(std::clamp(dimAlpha, 0.f, 230.f))));
    m_window.draw(cinematicDim);

    const int gradientSteps = 18;
    for (int i = 0; i < gradientSteps; ++i)
    {
        const float k = static_cast<float>(i) / static_cast<float>(gradientSteps - 1);
        const float y = 485.f + k * 190.f;
        const float a = (1.f - k) * 62.f + 14.f;

        sf::RectangleShape strip({w, 190.f / static_cast<float>(gradientSteps)});
        strip.setPosition({0.f, y});
        strip.setFillColor(sf::Color(0, 6, 18, static_cast<std::uint8_t>(std::clamp(a, 0.f, 76.f))));
        m_window.draw(strip);
    }

    sf::RectangleShape bottomVignette({w, 140.f});
    bottomVignette.setPosition({0.f, h - 140.f});
    bottomVignette.setFillColor(sf::Color(0, 0, 0, 52));
    m_window.draw(bottomVignette);

    struct StoryLine
    {
        const char* text;
        float start;
        float typeDuration;
        float holdDuration;
    };

    const std::array<StoryLine, 6> lines = {{
        {"In the final age of the cosmos...", 0.65f, 1.95f, 1.05f},
        {"Humanity's rage, greed, and jealousy...", 3.45f, 2.25f, 1.10f},
        {"...corrupted the stars.", 6.55f, 1.70f, 1.00f},
        {"Ancient civilizations fell into silence.", 9.15f, 2.35f, 1.05f},
        {"When hope vanished...", 12.35f, 1.55f, 1.00f},
        {"A final celestial warrior awakened.", 14.75f, 2.20f, 1.15f}
    }};

    const float narrationY = 570.f;
    const float pulse = 0.5f + 0.5f * std::sin(t * 2.8f);

    for (const auto& line : lines)
    {
        const float fadeInEnd = line.start + 0.34f;
        const float visibleEnd = line.start + line.typeDuration + line.holdDuration;
        const float end = visibleEnd + 0.50f;
        const float alpha = fadeWindow(line.start, fadeInEnd, visibleEnd, end);

        if (alpha <= 0.f)
            continue;

        const float typeT = clamp01((t - line.start) / line.typeDuration);
        const std::string fullText(line.text);
        const std::size_t visibleChars = static_cast<std::size_t>(
            std::round(static_cast<float>(fullText.size()) * smooth01(typeT))
        );
        const std::string visibleText = fullText.substr(0, std::min(visibleChars, fullText.size()));

        sf::Text glow(narrationFont, visibleText, 28);
        glow.setLetterSpacing(1.45f);
        glow.setFillColor(alphaColor(sf::Color(55, 210, 255), (56.f + pulse * 18.f) * alpha));
        setCentered(glow, w * 0.5f, narrationY + 1.5f);
        m_window.draw(glow);

        sf::Text softShadow(narrationFont, visibleText, 28);
        softShadow.setLetterSpacing(1.45f);
        softShadow.setFillColor(alphaColor(sf::Color(0, 0, 0), 125.f * alpha));
        setCentered(softShadow, w * 0.5f + 1.5f, narrationY + 2.5f);
        m_window.draw(softShadow);

        sf::Text text(narrationFont, visibleText, 28);
        text.setLetterSpacing(1.45f);
        text.setFillColor(alphaColor(sf::Color(226, 247, 255), 238.f * alpha));
        setCentered(text, w * 0.5f, narrationY);
        m_window.draw(text);
    }

    const float titleAlpha = fadeWindow(17.25f, 18.35f, 20.65f, 21.45f);

    if (titleAlpha > 0.f)
    {
        const float titlePulse = 0.5f + 0.5f * std::sin(t * 2.15f);

        sf::Text titleGlow(titleFont, "KALKI", 82);
        titleGlow.setLetterSpacing(1.6f);
        titleGlow.setStyle(sf::Text::Bold);
        titleGlow.setFillColor(alphaColor(sf::Color(255, 197, 68), (45.f + titlePulse * 35.f) * titleAlpha));
        setCentered(titleGlow, w * 0.5f, 308.f);
        m_window.draw(titleGlow);

        sf::Text title(titleFont, "KALKI", 82);
        title.setLetterSpacing(1.6f);
        title.setStyle(sf::Text::Bold);
        title.setFillColor(alphaColor(sf::Color(255, 219, 111), 255.f * titleAlpha));
        setCentered(title, w * 0.5f, 306.f);
        m_window.draw(title);

        sf::Text subtitle(narrationFont, "DEFENDER OF DHARMA", 21);
        subtitle.setLetterSpacing(2.05f);
        subtitle.setFillColor(alphaColor(sf::Color(115, 228, 255), 220.f * titleAlpha));
        setCentered(subtitle, w * 0.5f, 370.f);
        m_window.draw(subtitle);

        sf::RectangleShape leftLine({210.f, 1.35f});
        leftLine.setOrigin({210.f, 0.675f});
        leftLine.setPosition({w * 0.5f - 158.f, 349.f});
        leftLine.setFillColor(alphaColor(sf::Color(255, 215, 100), 115.f * titleAlpha));
        m_window.draw(leftLine);

        sf::RectangleShape rightLine({210.f, 1.35f});
        rightLine.setOrigin({0.f, 0.675f});
        rightLine.setPosition({w * 0.5f + 158.f, 349.f});
        rightLine.setFillColor(alphaColor(sf::Color(255, 215, 100), 115.f * titleAlpha));
        m_window.draw(rightLine);

        drawSacredDiamond(
            m_window,
            {w * 0.5f, 424.f},
            5.f,
            alphaColor(sf::Color(255, 222, 126), 135.f * titleAlpha),
            45.f + t * 18.f
        );
    }

    sf::Text skip(narrationFont, "ENTER / SPACE  •  SKIP", 13);
    skip.setLetterSpacing(1.35f);
    skip.setFillColor(sf::Color(188, 208, 220, static_cast<std::uint8_t>(72.f + pulse * 32.f)));
    setCentered(skip, w * 0.5f, h - 31.f);
    m_window.draw(skip);
}

void Game::drawMainMenu()
{
    const sf::Font& titleFont = m_menuTitleFontLoaded
        ? m_menuTitleFont
        : m_resources.getFont("main");

    const sf::Font& optionFont = m_menuOptionFontLoaded
        ? m_menuOptionFont
        : titleFont;

    const float w = static_cast<float>(WINDOW_WIDTH);
    const float h = static_cast<float>(WINDOW_HEIGHT);
    const float t = m_menuTimer;

    auto alphaColor = [](sf::Color c, float a)
    {
        c.a = static_cast<std::uint8_t>(std::clamp(a, 0.f, 255.f));
        return c;
    };

    auto setCentered = [](sf::Text& text, float x, float y)
    {
        auto b = text.getLocalBounds();
        text.setOrigin({b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f});
        text.setPosition({x, y});
    };

    if (m_menuBackgroundLoaded && m_menuBackgroundSprite.has_value())
    {
        m_window.draw(*m_menuBackgroundSprite);
    }
    else
    {
        sf::RectangleShape fallback({w, h});
        fallback.setFillColor(sf::Color(4, 8, 18));
        m_window.draw(fallback);
    }

    sf::RectangleShape cinematicDim({w, h});
    cinematicDim.setFillColor(sf::Color(0, 0, 0, 28));
    m_window.draw(cinematicDim);

    const std::array<const char*, 3> items =
    {
        "START GAME",
        "SETTINGS",
        "EXIT"
    };

    const std::array<float, 3> yPositions =
    {
        500.f,
        550.f,
        600.f
    };

    for (int i = 0; i < 3; ++i)
    {
        const bool selected = (m_menuSelection == i);

        const float pulse = 0.5f + 0.5f * std::sin(t * 3.25f);
        const float floatY = selected ? std::sin(t * 2.15f) * 2.0f : 0.f;
        const float y = yPositions[static_cast<std::size_t>(i)] + floatY;

        sf::Text item(optionFont, items[static_cast<std::size_t>(i)], selected ? 27u : 24u);
        item.setLetterSpacing(selected ? 1.72f : 1.55f);
        item.setStyle(selected ? sf::Text::Bold : sf::Text::Regular);

        if (selected)
        {
            item.setFillColor(alphaColor(sf::Color(255, 222, 125), 226.f + pulse * 24.f));

            sf::Text cyanGlow(optionFont, items[static_cast<std::size_t>(i)], 27);
            cyanGlow.setLetterSpacing(1.72f);
            cyanGlow.setStyle(sf::Text::Bold);
            cyanGlow.setFillColor(sf::Color(55, 225, 255, static_cast<std::uint8_t>(36.f + pulse * 34.f)));
            setCentered(cyanGlow, w * 0.5f, y + 1.5f);
            m_window.draw(cyanGlow);

            sf::Text goldGlow(optionFont, items[static_cast<std::size_t>(i)], 27);
            goldGlow.setLetterSpacing(1.72f);
            goldGlow.setStyle(sf::Text::Bold);
            goldGlow.setFillColor(sf::Color(255, 205, 80, static_cast<std::uint8_t>(24.f + pulse * 28.f)));
            setCentered(goldGlow, w * 0.5f, y - 1.0f);
            m_window.draw(goldGlow);

            drawSacredDiamond(
                m_window,
                {w * 0.5f - 150.f, y},
                4.5f,
                sf::Color(255, 224, 130, static_cast<std::uint8_t>(135.f + pulse * 65.f)),
                45.f + t * 20.f
            );

            drawSacredDiamond(
                m_window,
                {w * 0.5f + 150.f, y},
                4.5f,
                sf::Color(255, 224, 130, static_cast<std::uint8_t>(135.f + pulse * 65.f)),
                45.f - t * 20.f
            );
        }
        else
        {
            item.setFillColor(sf::Color(232, 226, 205, 165));
        }

        setCentered(item, w * 0.5f, y);
        m_window.draw(item);
    }

    sf::Text hint(titleFont, "UP / DOWN  •  ENTER  •  ESC", 13);
    hint.setLetterSpacing(1.25f);
    hint.setFillColor(sf::Color(205, 214, 222, 92));
    setCentered(hint, w * 0.5f, h - 32.f);
    m_window.draw(hint);
}


Bullet::Style Game::getBulletStyleForLevel(int level) const
{
    (void)level;
    return Bullet::Style::Golden;
}
float Game::getBulletSpeedForLevel(int level) const
{
    switch (level)
    {
        case 2:
            return 940.f;
        case 3:
            return 900.f;
        case 4:
            return 880.f;
        case 5:
            return 930.f;
        case 1:
        default:
            return 860.f;
    }
}

void Game::firePlayerWeapon()
{
    playBulletSound();

    int level = std::clamp(m_player.getWeaponLevel(), 1, 5);
    Bullet::Style style = getBulletStyleForLevel(level);
    float speed = getBulletSpeedForLevel(level);

    auto addBullet = [&](sf::Vector2f position, sf::Vector2f direction)
    {
        float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
        if (length > 0.f)
            direction /= length;
        else
            direction = {0.f, -1.f};

        m_playerBullets.emplace_back(
            position,
            direction * speed,
            Bullet::Owner::Player,
            style
        );
    };

    if (level <= 2)
    {
        addBullet(m_player.getGunPosition(), {0.f, -1.f});
    }
    else if (level == 3)
    {
        addBullet(m_player.getLeftGunPosition(),  {0.f, -1.f});
        addBullet(m_player.getRightGunPosition(), {0.f, -1.f});
    }
    else
    {
        float spread = (level == 5) ? 0.20f : 0.18f;
        addBullet(m_player.getGunPosition(),      {0.f, -1.f});
        addBullet(m_player.getLeftGunPosition(),  {-spread, -1.f});
        addBullet(m_player.getRightGunPosition(), { spread, -1.f});
    }
}

void Game::updateBrahmastra(sf::Time dt)
{
    static constexpr float CHARGE_TIME = 1.20f;
    static constexpr float FIRE_DURATION = 0.46f;
    static constexpr float COOLDOWN_TIME = 6.00f;
    static constexpr float BEAM_HALF_WIDTH = 36.f;
    static constexpr int   BEAM_DAMAGE = 8;

    float seconds = dt.asSeconds();
    bool keyHeld = m_input.brahmastra;
    bool keyReleased = (!keyHeld && m_brahmastra.keyHeldLastFrame);

    if (m_brahmastra.cooldownTimer > 0.f)
    {
        m_brahmastra.cooldownTimer = std::max(0.f, m_brahmastra.cooldownTimer - seconds);
        if (m_brahmastra.cooldownTimer <= 0.f)
            m_brahmastra.ready = true;
    }

    if (m_currentLevel < 5)
    {
        m_brahmastra.charging = false;
        m_brahmastra.firing = false;
        m_brahmastra.ready = true;
        m_brahmastra.chargeTimer = 0.f;
        m_brahmastra.fireTimer = 0.f;
        m_brahmastra.damageTickTimer = 0.f;
        m_brahmastra.damageApplied = false;
        m_brahmastra.keyHeldLastFrame = keyHeld;
        return;
    }

    if (keyHeld && m_brahmastra.ready && !m_brahmastra.charging && !m_brahmastra.firing)
    {
        m_brahmastra.charging = true;
        m_brahmastra.chargeTimer = 0.f;
        m_brahmastra.fireTimer = 0.f;
        m_brahmastra.damageTickTimer = 0.f;
        m_brahmastra.damageApplied = false;
        m_brahmastra.origin = m_player.getGunPosition();
        addCombatShake(0.05f, 0.9f);
    }

    if (m_brahmastra.charging)
    {
        m_brahmastra.origin = m_player.getGunPosition();
        m_brahmastra.chargeTimer = std::min(CHARGE_TIME, m_brahmastra.chargeTimer + seconds);
        m_brahmastra.pulse += seconds * 8.f;

        if (keyReleased)
        {
            if (m_brahmastra.chargeTimer >= CHARGE_TIME)
            {
                m_brahmastra.charging = false;
                m_brahmastra.firing = true;
                m_brahmastra.ready = false;
                m_brahmastra.fireTimer = FIRE_DURATION;
                m_brahmastra.cooldownTimer = COOLDOWN_TIME;
                m_brahmastra.damageTickTimer = 0.f;
                m_brahmastra.damageApplied = false;
                m_brahmastra.origin = m_player.getGunPosition();
                playBrahmastraSound();
                addCombatShake(0.18f, 4.8f);
            }
            else
            {
                m_brahmastra.charging = false;
                m_brahmastra.ready = true;
                m_brahmastra.chargeTimer = 0.f;
                m_brahmastra.damageTickTimer = 0.f;
                m_brahmastra.damageApplied = false;
            }
        }
    }

    if (m_brahmastra.firing)
    {
        m_brahmastra.origin = m_player.getGunPosition();
        m_brahmastra.fireTimer = std::max(0.f, m_brahmastra.fireTimer - seconds);
        m_brahmastra.pulse += seconds * 18.f;
        m_brahmastra.damageTickTimer -= seconds;

        if (m_brahmastra.damageTickTimer <= 0.f)
        {
            m_brahmastra.damageTickTimer = 0.12f;

            for (auto& enemy : m_enemies)
            {
                if (!enemy.isActive())
                    continue;

                sf::Vector2f enemyPos = enemy.getPosition();
                bool inBeam =
                    std::abs(enemyPos.x - m_brahmastra.origin.x) <= BEAM_HALF_WIDTH + enemy.getCollisionRadius() &&
                    enemyPos.y <= m_brahmastra.origin.y &&
                    enemyPos.y >= -90.f;

                if (!inBeam)
                    continue;

                enemy.takeDamage(BEAM_DAMAGE);

                sf::Color color = enemy.getColor();
                m_explosions.push_back({
                    enemyPos,
                    0.f,
                    0.42f,
                    210.f,
                    sf::Color(color.r, color.g, color.b, 230)
                });

                for (int i = 0; i < 5; ++i)
                {
                    float angle = -1.5707963f + (static_cast<float>(i) - 2.f) * 0.45f;
                    float speed = 95.f + static_cast<float>(i) * 24.f;

                    ImpactSpark spark;
                    spark.position = enemyPos;
                    spark.velocity = {std::cos(angle) * speed, std::sin(angle) * speed};
                    spark.life = 0.20f + static_cast<float>(i) * 0.025f;
                    spark.maxLife = spark.life;
                    spark.size = 2.2f;
                    m_sparks.push_back(spark);
                }

                if (!enemy.isActive())
                    m_score += enemy.getScoreValue();
            }
        }

        if (m_brahmastra.fireTimer <= 0.f)
        {
            m_brahmastra.firing = false;
            m_brahmastra.fireTimer = 0.f;
        }
    }

    m_brahmastra.keyHeldLastFrame = keyHeld;
}
void Game::drawBrahmastra()
{
    if (!m_brahmastra.charging && !m_brahmastra.firing)
        return;

    static constexpr float CHARGE_TIME = 1.20f;
    static constexpr float FIRE_DURATION = 0.46f;

    sf::Vector2f origin = m_brahmastra.origin;

    if (m_brahmastra.charging)
    {
        float t = std::clamp(m_brahmastra.chargeTimer / CHARGE_TIME, 0.f, 1.f);
        float pulse = 0.5f + 0.5f * std::sin(m_brahmastra.pulse * 4.f);

        sf::CircleShape outer(24.f + 22.f * t + 3.f * pulse, 72);
        outer.setOrigin({outer.getRadius(), outer.getRadius()});
        outer.setPosition(origin);
        outer.setFillColor(sf::Color(0, 210, 255, static_cast<std::uint8_t>(22.f + 48.f * t)));
        m_window.draw(outer);

        sf::CircleShape gold(13.f + 18.f * t, 56);
        gold.setOrigin({gold.getRadius(), gold.getRadius()});
        gold.setPosition(origin);
        gold.setFillColor(sf::Color(255, 205, 75, static_cast<std::uint8_t>(35.f + 74.f * t)));
        m_window.draw(gold);

        sf::CircleShape ring(34.f + 11.f * t + 2.f * pulse, 80);
        ring.setOrigin({ring.getRadius(), ring.getRadius()});
        ring.setPosition(origin);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(1.4f + 1.6f * t);
        ring.setOutlineColor(sf::Color(255, 228, 120, static_cast<std::uint8_t>(50.f + 115.f * t)));
        m_window.draw(ring);

        sf::CircleShape core(4.f + 8.f * t, 40);
        core.setOrigin({core.getRadius(), core.getRadius()});
        core.setPosition(origin);
        core.setFillColor(sf::Color(235, 250, 255, static_cast<std::uint8_t>(110.f + 115.f * t)));
        m_window.draw(core);
        return;
    }

    float remaining = std::clamp(m_brahmastra.fireTimer / FIRE_DURATION, 0.f, 1.f);
    float fade = std::sin(remaining * 3.14159265f);
    float pulse = 0.5f + 0.5f * std::sin(m_brahmastra.pulse * 3.0f);

    sf::RectangleShape screenLight({static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)});
    screenLight.setPosition({0.f, 0.f});
    screenLight.setFillColor(sf::Color(40, 170, 255, static_cast<std::uint8_t>(std::clamp(18.f * fade, 0.f, 24.f))));
    m_window.draw(screenLight);

    float beamHeight = origin.y + 100.f;

    sf::RectangleShape outer({92.f + 12.f * pulse, beamHeight});
    outer.setOrigin({outer.getSize().x * 0.5f, beamHeight});
    outer.setPosition(origin);
    outer.setFillColor(sf::Color(0, 175, 255, static_cast<std::uint8_t>(62.f * fade)));
    m_window.draw(outer);

    sf::RectangleShape goldLayer({58.f + 8.f * pulse, beamHeight});
    goldLayer.setOrigin({goldLayer.getSize().x * 0.5f, beamHeight});
    goldLayer.setPosition(origin);
    goldLayer.setFillColor(sf::Color(255, 205, 70, static_cast<std::uint8_t>(92.f * fade)));
    m_window.draw(goldLayer);

    sf::RectangleShape cyanCore({24.f + 4.f * pulse, beamHeight});
    cyanCore.setOrigin({cyanCore.getSize().x * 0.5f, beamHeight});
    cyanCore.setPosition(origin);
    cyanCore.setFillColor(sf::Color(218, 252, 255, static_cast<std::uint8_t>(220.f * fade)));
    m_window.draw(cyanCore);

    sf::CircleShape baseGlow(34.f + 8.f * pulse, 64);
    baseGlow.setOrigin({baseGlow.getRadius(), baseGlow.getRadius()});
    baseGlow.setPosition(origin);
    baseGlow.setFillColor(sf::Color(255, 225, 115, static_cast<std::uint8_t>(120.f * fade)));
    m_window.draw(baseGlow);

    for (int i = 0; i < 10; ++i)
    {
        float phase = static_cast<float>(i) * 0.73f + m_brahmastra.pulse;
        float side = (i % 2 == 0) ? -1.f : 1.f;
        float x = origin.x + side * (20.f + std::sin(phase) * 18.f);
        float y = origin.y - 36.f - static_cast<float>(i) * 58.f + std::cos(phase * 0.8f) * 10.f;

        sf::CircleShape particle(2.0f + static_cast<float>(i % 3), 14);
        particle.setOrigin({particle.getRadius(), particle.getRadius()});
        particle.setPosition({x, y});
        particle.setFillColor(sf::Color(255, 238, 145, static_cast<std::uint8_t>(120.f * fade)));
        m_window.draw(particle);
    }
}


void Game::spawnEnemy()
{
    if (m_boss.active)
        return;

    std::uniform_real_distribution<float> xDist(
        60.f,
        static_cast<float>(WINDOW_WIDTH) - 60.f
    );

    Enemy::Type type = Enemy::Type::Drone;

    float roll = std::uniform_real_distribution<float>(0.f, 1.f)(m_rng);

    switch (m_currentLevel)
    {
        case 1:
            type = Enemy::Type::Drone;
            break;

        case 2:
            type = (roll < 0.65f)
                ? Enemy::Type::Drone
                : Enemy::Type::Fighter;
            break;

        case 3:
            if (roll < 0.45f)
                type = Enemy::Type::Drone;
            else if (roll < 0.85f)
                type = Enemy::Type::Fighter;
            else
                type = Enemy::Type::Tank;
            break;

        case 4:
            if (roll < 0.34f)
                type = Enemy::Type::Drone;
            else if (roll < 0.72f)
                type = Enemy::Type::Fighter;
            else
                type = Enemy::Type::Tank;
            break;

        default:
            if (roll < 0.30f)
                type = Enemy::Type::Drone;
            else if (roll < 0.64f)
                type = Enemy::Type::Fighter;
            else
                type = Enemy::Type::Tank;
            break;
    }

    m_enemies.emplace_back(
        type,
        sf::Vector2f{xDist(m_rng), -45.f},
        m_difficultyMultiplier
    );
}


void Game::spawnAsteroid()
{
    if (m_asteroids.size() >= 12)
        return;

    std::uniform_real_distribution<float> xDist(90.f, static_cast<float>(WINDOW_WIDTH) - 90.f);
    std::uniform_real_distribution<float> sideDist(0.f, 1.f);
    std::uniform_real_distribution<float> radiusDist(16.f, 38.f);
    std::uniform_real_distribution<float> speedDist(55.f, 115.f);
    std::uniform_real_distribution<float> driftDist(-38.f, 38.f);
    std::uniform_real_distribution<float> rotationDist(-42.f, 42.f);
    std::uniform_real_distribution<float> phaseDist(0.f, 6.2831853f);
    std::uniform_int_distribution<int> pointDist(8, 13);

    AsteroidObstacle asteroid;

    asteroid.radius = radiusDist(m_rng);
    asteroid.points = pointDist(m_rng);
    asteroid.rotation = std::uniform_real_distribution<float>(0.f, 360.f)(m_rng);
    asteroid.rotationSpeed = rotationDist(m_rng);
    asteroid.phase = phaseDist(m_rng);
    asteroid.alpha = std::uniform_real_distribution<float>(175.f, 235.f)(m_rng);
    asteroid.active = true;

    float levelSpeed = 1.f + static_cast<float>(m_currentLevel - 1) * 0.10f;
    float waveSpeed = 1.f + static_cast<float>(m_wave - 1) * 0.018f;

    asteroid.velocity =
    {
        driftDist(m_rng),
        speedDist(m_rng) * levelSpeed * waveSpeed
    };

    if (sideDist(m_rng) < 0.78f)
    {
        asteroid.position =
        {
            xDist(m_rng),
            -asteroid.radius * 3.f
        };
    }
    else
    {
        bool fromLeft = sideDist(m_rng) < 0.5f;

        asteroid.position =
        {
            fromLeft ? -asteroid.radius * 3.f : static_cast<float>(WINDOW_WIDTH) + asteroid.radius * 3.f,
            std::uniform_real_distribution<float>(80.f, 280.f)(m_rng)
        };

        asteroid.velocity.x = fromLeft
            ? std::abs(asteroid.velocity.x) + 28.f
            : -std::abs(asteroid.velocity.x) - 28.f;
    }

    m_asteroids.push_back(asteroid);
}

void Game::drawAsteroid(const AsteroidObstacle& asteroid)
{
    sf::Color baseColor;

    switch (m_currentLevel)
    {
        case 2:
            baseColor = sf::Color(42, 72, 48, static_cast<uint8_t>(asteroid.alpha));
            break;
        case 3:
            baseColor = sf::Color(92, 66, 42, static_cast<uint8_t>(asteroid.alpha));
            break;
        case 4:
            baseColor = sf::Color(80, 48, 62, static_cast<uint8_t>(asteroid.alpha));
            break;
        case 5:
            baseColor = sf::Color(72, 78, 92, static_cast<uint8_t>(asteroid.alpha));
            break;
        default:
            baseColor = sf::Color(55, 72, 88, static_cast<uint8_t>(asteroid.alpha));
            break;
    }

    sf::Color rimColor(
        static_cast<uint8_t>(std::min(255, static_cast<int>(baseColor.r) + 45)),
        static_cast<uint8_t>(std::min(255, static_cast<int>(baseColor.g) + 45)),
        static_cast<uint8_t>(std::min(255, static_cast<int>(baseColor.b) + 55)),
        120
    );

    sf::ConvexShape rock;
    rock.setPointCount(static_cast<std::size_t>(asteroid.points));

    for (int i = 0; i < asteroid.points; ++i)
    {
        float angle = (static_cast<float>(i) / static_cast<float>(asteroid.points)) * 6.2831853f;

        float roughness =
            0.78f
            + 0.18f * std::sin(angle * 2.7f + asteroid.phase)
            + 0.12f * std::sin(angle * 5.1f + asteroid.phase * 1.6f);

        rock.setPoint(
            static_cast<std::size_t>(i),
            {
                std::cos(angle) * asteroid.radius * roughness,
                std::sin(angle) * asteroid.radius * roughness
            }
        );
    }

    rock.setPosition(asteroid.position);
    rock.setRotation(sf::degrees(asteroid.rotation));
    rock.setFillColor(baseColor);
    rock.setOutlineThickness(1.2f);
    rock.setOutlineColor(rimColor);

    sf::CircleShape softShadow(asteroid.radius * 1.18f, 26);
    softShadow.setOrigin({asteroid.radius * 1.18f, asteroid.radius * 1.18f});
    softShadow.setPosition({asteroid.position.x + asteroid.radius * 0.25f, asteroid.position.y + asteroid.radius * 0.18f});
    softShadow.setFillColor(sf::Color(0, 0, 0, 92));
    m_window.draw(softShadow);

    m_window.draw(rock);

    sf::CircleShape highlight(asteroid.radius * 0.34f, 18);
    highlight.setOrigin({asteroid.radius * 0.34f, asteroid.radius * 0.34f});
    highlight.setPosition({
        asteroid.position.x - asteroid.radius * 0.26f,
        asteroid.position.y - asteroid.radius * 0.24f
    });
    highlight.setFillColor(sf::Color(180, 220, 255, 30));
    m_window.draw(highlight);

    const int craterCount = 4;
    for (int i = 0; i < craterCount; ++i)
    {
        float angle = asteroid.phase + static_cast<float>(i) * 1.71f;
        float distance = asteroid.radius * (0.18f + 0.12f * static_cast<float>(i % 3));
        float craterRadius = asteroid.radius * (0.08f + 0.025f * static_cast<float>(i));

        sf::CircleShape crater(craterRadius, 12);
        crater.setOrigin({craterRadius, craterRadius});
        crater.setPosition({
            asteroid.position.x + std::cos(angle) * distance,
            asteroid.position.y + std::sin(angle) * distance
        });
        crater.setFillColor(sf::Color(0, 0, 0, 55));
        m_window.draw(crater);
    }
}


void Game::loadBossAssets()
{
    m_boss.textureLoaded = m_boss.texture.loadFromFile("assets/boss/boss_enemy.png");

    if (!m_boss.textureLoaded)
        return;

    m_boss.texture.setSmooth(true);
    m_boss.sprite.emplace(m_boss.texture);

    const auto size = m_boss.texture.getSize();
    if (size.x > 0 && size.y > 0)
    {
        m_boss.sprite->setOrigin({static_cast<float>(size.x) * 0.5f,
                                  static_cast<float>(size.y) * 0.5f});
        float scale = 255.f / static_cast<float>(size.x);
        m_boss.sprite->setScale({scale, scale});
    }
}

void Game::startBossFight()
{
    m_boss.active = true;
    m_boss.intro = true;
    m_boss.defeated = false;
    m_boss.hp = m_boss.maxHp;
    m_boss.introTimer = 0.f;
    m_boss.attackTimer = 1.4f;
    m_boss.hitFlashTimer = 0.f;
    m_boss.ragePulse = 0.f;
    m_boss.defeatTimer = 0.f;
    m_boss.rageMode = false;
    m_boss.position = {static_cast<float>(WINDOW_WIDTH) * 0.5f, -170.f};
    m_boss.velocity = {0.f, 0.f};

    m_enemies.clear();
    m_enemyBeams.clear();
    m_asteroids.clear();
    m_bossProjectiles.clear();
    m_spawnTimer = 0.f;
    m_asteroidTimer = 0.f;

    stopAllMusic();
    playBossIntroSound();

    addCombatShake(0.25f, 3.8f);
}

void Game::updateBoss(sf::Time dt)
{
    if (!m_boss.active)
        return;

    const float seconds = dt.asSeconds();
    m_boss.introTimer += seconds;
    m_boss.ragePulse += seconds;
    m_boss.hitFlashTimer = std::max(0.f, m_boss.hitFlashTimer - seconds);

    if (m_boss.intro)
    {
        const float targetY = 145.f;
        const float approach = std::min(1.f, seconds * 0.95f);
        m_boss.position.y += (targetY - m_boss.position.y) * approach;
        m_boss.position.x = static_cast<float>(WINDOW_WIDTH) * 0.5f;

        const float bossIntroSoundDuration = m_bossIntroBuffer.getDuration().asSeconds();
        const float introHoldDuration = std::max(3.2f, bossIntroSoundDuration);

        if (m_boss.introTimer >= introHoldDuration && std::abs(m_boss.position.y - targetY) < 4.f)
        {
            m_boss.intro = false;
            m_boss.attackTimer = 0.7f;
            stopAllMusic();
            if (m_gameplayMusicLoaded)
            {
                m_gameplayMusic.play();
                logMusicPlayStatus("gameplay", m_gameplayMusic);
            }
        }
    }
    else
    {
        const float hoverX = std::sin(m_boss.ragePulse * 0.72f) * 165.f;
        const float hoverY = std::sin(m_boss.ragePulse * 1.15f) * 18.f;
        m_boss.position.x = static_cast<float>(WINDOW_WIDTH) * 0.5f + hoverX;
        m_boss.position.y = 150.f + hoverY;

        m_boss.rageMode = (m_boss.hp <= m_boss.maxHp * 0.40f);
        m_boss.attackTimer -= seconds;

        if (m_boss.attackTimer <= 0.f)
        {
            fireBossAttackPattern();
            m_boss.attackTimer = m_boss.rageMode ? 0.62f : 1.05f;
        }
    }

    if (m_boss.sprite.has_value())
    {
        float pulse = 1.f + std::sin(m_boss.ragePulse * (m_boss.rageMode ? 5.0f : 2.5f)) * (m_boss.rageMode ? 0.026f : 0.014f);
        const auto textureSize = m_boss.texture.getSize();
        if (textureSize.x > 0)
        {
            float baseScale = 255.f / static_cast<float>(textureSize.x);
            m_boss.sprite->setScale({baseScale * pulse, baseScale * pulse});
        }
        m_boss.sprite->setPosition(m_boss.position);
    }
}

void Game::spawnBossProjectile(sf::Vector2f position, sf::Vector2f velocity, float radius)
{
    BossProjectile shot;
    shot.position = position;
    shot.velocity = velocity;
    shot.radius = radius;
    shot.life = 4.2f;
    shot.active = true;
    m_bossProjectiles.push_back(shot);
}

void Game::fireBossAttackPattern()
{
    if (!m_boss.active || m_boss.intro)
        return;

    const sf::Vector2f origin = m_boss.position + sf::Vector2f{0.f, 88.f};
    const float speed = m_boss.rageMode ? 360.f : 295.f;
    const float targetSpread = m_boss.rageMode ? 0.52f : 0.38f;

    sf::Vector2f toPlayer = m_player.getPosition() - origin;
    float len = std::sqrt(toPlayer.x * toPlayer.x + toPlayer.y * toPlayer.y);
    if (len > 0.f)
        toPlayer /= len;
    else
        toPlayer = {0.f, 1.f};

    spawnBossProjectile(origin, toPlayer * (speed + 35.f), m_boss.rageMode ? 9.f : 8.f);

    const int sideCount = m_boss.rageMode ? 4 : 2;
    for (int i = -sideCount; i <= sideCount; ++i)
    {
        if (i == 0)
            continue;

        sf::Vector2f dir{static_cast<float>(i) * targetSpread, 1.f};
        float dLen = std::sqrt(dir.x * dir.x + dir.y * dir.y);
        dir /= dLen;
        spawnBossProjectile(origin + sf::Vector2f{static_cast<float>(i) * 18.f, 0.f}, dir * speed, 7.5f);
    }

    addCombatShake(0.055f, m_boss.rageMode ? 2.1f : 1.25f);
}

sf::FloatRect Game::getBossBounds() const
{
    if (m_boss.sprite.has_value())
        return m_boss.sprite->getGlobalBounds();

    return sf::FloatRect({m_boss.position.x - 125.f, m_boss.position.y - 90.f}, {250.f, 180.f});
}

void Game::handleBossCollisions()
{
    if (!m_boss.active || m_boss.defeated || m_boss.intro)
        return;

    const sf::FloatRect bounds = getBossBounds();
    const sf::Vector2f bossCenter = m_boss.position;
    const float bossRadius = std::max(bounds.size.x, bounds.size.y) * 0.43f;

    std::uniform_real_distribution<float> angleDist(0.f, 2.f * 3.14159265f);
    std::uniform_real_distribution<float> speedDist(80.f, 255.f);

    for (auto& bullet : m_playerBullets)
    {
        if (!bullet.isActive())
            continue;

        bool hit = Collision::circleTest(
            bullet.getPosition(),
            bullet.getCollisionRadius(),
            bossCenter,
            bossRadius
        );

        if (!hit)
            continue;

        const sf::Vector2f impact = bullet.getPosition();
        bullet.deactivate();
        m_boss.hp = std::max(0.f, m_boss.hp - 8.f);
        m_boss.hitFlashTimer = 0.10f;

        m_explosions.push_back({impact, 0.f, 0.28f, 175.f, sf::Color(255, 35, 35, 220)});

        for (int i = 0; i < 6; ++i)
        {
            float angle = angleDist(m_rng);
            float speed = speedDist(m_rng);
            ImpactSpark spark;
            spark.position = impact;
            spark.velocity = {std::cos(angle) * speed, std::sin(angle) * speed};
            spark.life = 0.18f + static_cast<float>(i) * 0.018f;
            spark.maxLife = spark.life;
            spark.size = 2.2f;
            m_sparks.push_back(spark);
        }

        addCombatShake(0.045f, 1.6f);
    }

    if (m_brahmastra.firing && m_brahmastra.damageTickTimer > 0.110f)
    {
        const float beamHalfWidth = 42.f;
        const bool inBeam =
            std::abs(m_boss.position.x - m_brahmastra.origin.x) <= beamHalfWidth + bossRadius &&
            m_boss.position.y <= m_brahmastra.origin.y &&
            m_boss.position.y >= -120.f;

        if (inBeam)
        {
            m_boss.hp = std::max(0.f, m_boss.hp - 34.f);
            m_boss.hitFlashTimer = 0.14f;
            m_explosions.push_back({m_boss.position + sf::Vector2f{0.f, 45.f}, 0.f, 0.36f, 220.f, sf::Color(255, 210, 75, 235)});
            addCombatShake(0.08f, 2.6f);
        }
    }

    if (!m_player.isInvincible())
    {
        for (auto& shot : m_bossProjectiles)
        {
            if (!shot.active)
                continue;

            if (Collision::circleTest(shot.position, shot.radius, m_player.getPosition(), m_player.getCollisionRadius()))
            {
                shot.active = false;
                m_player.hit();
                m_explosions.push_back({m_player.getPosition(), 0.f, 0.82f, 255.f, sf::Color(255, 30, 45)});
                addCombatShake(0.16f, 4.4f);
                break;
            }
        }
    }

    if (m_boss.hp <= 0.f)
    {
        m_boss.active = false;
        m_boss.defeated = true;
        m_bossProjectiles.clear();
        m_enemyBeams.clear();
        m_score += 5000;
        m_victoryTimer = 0.f;

        for (int ring = 0; ring < 5; ++ring)
        {
            m_explosions.push_back({
                m_boss.position + sf::Vector2f{std::sin(static_cast<float>(ring)) * 52.f, static_cast<float>(ring) * 14.f},
                0.f,
                1.15f + static_cast<float>(ring) * 0.16f,
                255.f,
                sf::Color(255, 55, 45, 255)
            });
        }

        for (int i = 0; i < 46; ++i)
        {
            float angle = angleDist(m_rng);
            float speed = std::uniform_real_distribution<float>(110.f, 430.f)(m_rng);
            float life = std::uniform_real_distribution<float>(0.45f, 1.10f)(m_rng);
            ImpactSpark spark;
            spark.position = m_boss.position;
            spark.velocity = {std::cos(angle) * speed, std::sin(angle) * speed - 35.f};
            spark.life = life;
            spark.maxLife = life;
            spark.size = std::uniform_real_distribution<float>(2.0f, 5.0f)(m_rng);
            m_sparks.push_back(spark);
        }

        addCombatShake(0.65f, 8.5f);
        startVictoryEnding();
    }
}

void Game::drawBoss()
{
    if (!m_boss.active || m_hud.isLevelIntroActive())
        return;

    if (m_boss.sprite.has_value())
    {
        if (m_boss.hitFlashTimer > 0.f)
            m_boss.sprite->setColor(sf::Color(255, 120, 120, 255));
        else if (m_boss.rageMode)
            m_boss.sprite->setColor(sf::Color(255, 210, 225, 255));
        else
            m_boss.sprite->setColor(sf::Color::White);

        const float glowPulse = 0.5f + 0.5f * std::sin(m_boss.ragePulse * (m_boss.rageMode ? 6.0f : 2.4f));
        sf::CircleShape aura(m_boss.rageMode ? 154.f + glowPulse * 18.f : 132.f + glowPulse * 9.f, 96);
        aura.setOrigin({aura.getRadius(), aura.getRadius()});
        aura.setPosition(m_boss.position);
        aura.setFillColor(sf::Color(180, 0, 35, static_cast<std::uint8_t>(m_boss.rageMode ? 42.f : 25.f)));
        m_window.draw(aura);

        m_window.draw(*m_boss.sprite);
    }
    else
    {
        sf::CircleShape fallback(120.f, 6);
        fallback.setOrigin({120.f, 120.f});
        fallback.setPosition(m_boss.position);
        fallback.setRotation(sf::degrees(30.f + m_boss.ragePulse * 14.f));
        fallback.setFillColor(sf::Color(35, 0, 12, 230));
        fallback.setOutlineThickness(3.f);
        fallback.setOutlineColor(sf::Color(255, 35, 35, 185));
        m_window.draw(fallback);
    }
}

void Game::drawBossHealthBar()
{
    if (!m_boss.active || m_hud.isLevelIntroActive())
        return;

    const float w = 520.f;
    const float h = 18.f;
    const float x = (static_cast<float>(WINDOW_WIDTH) - w) * 0.5f;
    const float y = 116.f;
    const float ratio = std::clamp(m_boss.hp / m_boss.maxHp, 0.f, 1.f);

    sf::RectangleShape shadow({w + 18.f, h + 18.f});
    shadow.setPosition({x - 9.f, y - 9.f});
    shadow.setFillColor(sf::Color(0, 0, 0, 120));
    m_window.draw(shadow);

    sf::RectangleShape frame({w, h});
    frame.setPosition({x, y});
    frame.setFillColor(sf::Color(18, 2, 8, 210));
    frame.setOutlineThickness(2.f);
    frame.setOutlineColor(sf::Color(255, 198, 78, 180));
    m_window.draw(frame);

    sf::RectangleShape fill({std::max(0.f, (w - 6.f) * ratio), h - 6.f});
    fill.setPosition({x + 3.f, y + 3.f});
    fill.setFillColor(m_boss.rageMode ? sf::Color(255, 20, 36, 230) : sf::Color(190, 18, 38, 225));
    m_window.draw(fill);

    sf::Text label(m_resources.getFont("main"), "KALI", 16);
    label.setLetterSpacing(1.8f);
    label.setStyle(sf::Text::Bold);
    label.setFillColor(sf::Color(255, 220, 135, 230));
    auto b = label.getLocalBounds();
    label.setOrigin({b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f});
    label.setPosition({static_cast<float>(WINDOW_WIDTH) * 0.5f, y - 18.f});
    m_window.draw(label);
}

void Game::drawBossWarning()
{
    if (!m_boss.active || !m_boss.intro || m_hud.isLevelIntroActive())
        return;

    const float t = m_boss.introTimer;
    const float fadeIn = std::clamp(t / 0.55f, 0.f, 1.f);
    const float fadeOut = 1.f - std::clamp((t - 2.35f) / 0.65f, 0.f, 1.f);
    const float alpha = std::clamp(fadeIn * fadeOut, 0.f, 1.f);

    sf::RectangleShape dim({static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)});
    dim.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(70.f * alpha)));
    m_window.draw(dim);

    auto centerText = [&](sf::Text& text, float y)
    {
        auto b = text.getLocalBounds();
        text.setOrigin({b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f});
        text.setPosition({static_cast<float>(WINDOW_WIDTH) * 0.5f, y});
    };

    sf::Text title(m_resources.getFont("main"), "KALI AWAKENS", 46);
    title.setLetterSpacing(1.7f);
    title.setStyle(sf::Text::Bold);
    title.setFillColor(sf::Color(255, 70, 60, static_cast<std::uint8_t>(245.f * alpha)));
    centerText(title, 318.f);
    m_window.draw(title);

    sf::Text sub(m_resources.getFont("main"), "THE FINAL CORRUPTION", 20);
    sub.setLetterSpacing(2.0f);
    sub.setFillColor(sf::Color(255, 218, 140, static_cast<std::uint8_t>(215.f * alpha)));
    centerText(sub, 366.f);
    m_window.draw(sub);
}

void Game::startVictoryEnding()
{
    m_state = State::Victory;
    m_victoryPhase = VictoryPhase::CorruptionDissolve;
    m_victoryTimer = 0.f;
    m_victoryPhaseTimer = 0.f;
    m_finalSoulsFreed = m_score;

    m_input = {};
    m_brahmastra = {};
    m_playerBullets.clear();
    m_enemyBeams.clear();
    m_bossProjectiles.clear();
    m_enemies.clear();
    m_asteroids.clear();

    m_hud.setGameOverScore(m_finalSoulsFreed);

    stopAllMusic();
    if (m_endingMusicLoaded)
    {
        m_endingMusic.play();
        logMusicPlayStatus("ending", m_endingMusic);
    }
}

void Game::updateVictoryEnding(sf::Time dt)
{
    const float seconds = dt.asSeconds();

    m_victoryTimer += seconds;
    m_victoryPhaseTimer += seconds;

    if (g_screenShakeTimer > 0.f)
    {
        g_screenShakeTimer = std::max(0.f, g_screenShakeTimer - seconds);
        if (g_screenShakeTimer <= 0.f)
        {
            g_screenShakeDuration = 0.f;
            g_screenShakeIntensity = 0.f;
        }
    }

    for (auto& ex : m_explosions)
    {
        ex.radius += seconds;
        float lifeLeft = 1.f - (ex.radius / ex.maxRadius);
        ex.alpha = std::max(0.f, lifeLeft * 255.f);
    }

    for (auto& spark : m_sparks)
    {
        spark.position += spark.velocity * seconds;
        spark.velocity *= std::max(0.f, 1.f - 2.7f * seconds);
        spark.life -= seconds;
    }

    cleanupInactiveObjects();

    if (m_victoryPhase == VictoryPhase::CorruptionDissolve && m_victoryPhaseTimer >= 1.5f)
    {
        m_victoryPhase = VictoryPhase::ChakraForming;
        m_victoryPhaseTimer = 0.f;
        addCombatShake(0.20f, 2.2f);
    }
    else if (m_victoryPhase == VictoryPhase::ChakraForming && m_victoryPhaseTimer >= 2.5f)
    {
        m_victoryPhase = VictoryPhase::DharmaRestored;
        m_victoryPhaseTimer = 0.f;
        addCombatShake(0.18f, 3.0f);
    }
    else if (m_victoryPhase == VictoryPhase::DharmaRestored && m_victoryPhaseTimer >= 2.0f)
    {
        m_victoryPhase = VictoryPhase::SoulsFreed;
        m_victoryPhaseTimer = 0.f;
    }
}

void Game::drawSudarshanChakra(float progress)
{
    constexpr float PI = 3.14159265f;

    const float w = static_cast<float>(WINDOW_WIDTH);
    const float h = static_cast<float>(WINDOW_HEIGHT);
    const sf::Vector2f center{w * 0.5f, h * 0.5f - 22.f};

    auto smooth01 = [](float v)
    {
        v = std::clamp(v, 0.f, 1.f);
        return v * v * (3.f - 2.f * v);
    };

    auto alphaColor = [](sf::Color c, float alpha)
    {
        c.a = static_cast<std::uint8_t>(std::clamp(alpha, 0.f, 255.f));
        return c;
    };

    const float t = smooth01(progress);
    const float pulse = 0.5f + 0.5f * std::sin(m_victoryTimer * 8.0f);
    const float scale = 0.20f + t * 0.86f + pulse * 0.018f * t;
    const float alpha = smooth01(progress * 1.35f) * 255.f;
    const float rotation = m_victoryTimer * (85.f + 180.f * t);

    for (int i = 0; i < 4; ++i)
    {
        const float radius = (94.f + static_cast<float>(i) * 22.f + pulse * 8.f) * scale;
        sf::CircleShape glow(radius, 96);
        glow.setOrigin({radius, radius});
        glow.setPosition(center);
        glow.setFillColor(alphaColor(sf::Color(255, 205, 80), alpha * (0.045f - i * 0.006f)));
        m_window.draw(glow);
    }

    sf::CircleShape outer(108.f * scale, 128);
    outer.setOrigin({outer.getRadius(), outer.getRadius()});
    outer.setPosition(center);
    outer.setFillColor(sf::Color::Transparent);
    outer.setOutlineThickness(3.0f * scale);
    outer.setOutlineColor(alphaColor(sf::Color(255, 205, 80), alpha * (0.82f + pulse * 0.12f)));
    outer.setRotation(sf::degrees(rotation));
    m_window.draw(outer);

    sf::CircleShape outerThin(91.f * scale, 128);
    outerThin.setOrigin({outerThin.getRadius(), outerThin.getRadius()});
    outerThin.setPosition(center);
    outerThin.setFillColor(sf::Color::Transparent);
    outerThin.setOutlineThickness(1.2f * scale);
    outerThin.setOutlineColor(alphaColor(sf::Color(255, 235, 155), alpha * 0.62f));
    outerThin.setRotation(sf::degrees(-rotation * 0.65f));
    m_window.draw(outerThin);

    sf::CircleShape inner(54.f * scale, 96);
    inner.setOrigin({inner.getRadius(), inner.getRadius()});
    inner.setPosition(center);
    inner.setFillColor(sf::Color::Transparent);
    inner.setOutlineThickness(2.0f * scale);
    inner.setOutlineColor(alphaColor(sf::Color(70, 225, 255), alpha * (0.72f + pulse * 0.15f)));
    inner.setRotation(sf::degrees(-rotation * 1.3f));
    m_window.draw(inner);

    const int spokeCount = 18;
    for (int i = 0; i < spokeCount; ++i)
    {
        const float angle = (static_cast<float>(i) / static_cast<float>(spokeCount)) * 360.f + rotation;
        sf::RectangleShape spoke({63.f * scale, 2.1f * scale});
        spoke.setOrigin({0.f, 1.05f * scale});
        spoke.setPosition(center);
        spoke.setRotation(sf::degrees(angle));
        spoke.setFillColor(alphaColor(i % 2 == 0 ? sf::Color(255, 218, 105) : sf::Color(90, 235, 255), alpha * 0.66f));
        m_window.draw(spoke);
    }

    const int bladeCount = 24;
    for (int i = 0; i < bladeCount; ++i)
    {
        const float angleRad = (static_cast<float>(i) / static_cast<float>(bladeCount)) * PI * 2.f + rotation * PI / 180.f;
        const float bladeDist = 110.f * scale;
        sf::ConvexShape blade(3);
        blade.setPoint(0, {0.f, -7.f * scale});
        blade.setPoint(1, {19.f * scale, 0.f});
        blade.setPoint(2, {0.f, 7.f * scale});
        blade.setOrigin({0.f, 0.f});
        blade.setPosition({center.x + std::cos(angleRad) * bladeDist, center.y + std::sin(angleRad) * bladeDist});
        blade.setRotation(sf::degrees(angleRad * 180.f / PI));
        blade.setFillColor(alphaColor(sf::Color(255, 205, 80), alpha * 0.70f));
        m_window.draw(blade);
    }

    const int particleCount = 42;
    for (int i = 0; i < particleCount; ++i)
    {
        const float fi = static_cast<float>(i);
        const float orbit = 128.f + std::sin(m_victoryTimer * 1.7f + fi) * 22.f;
        const float a = fi * 0.72f + m_victoryTimer * (1.25f + t * 2.2f);
        const float r = orbit * scale * (0.72f + 0.34f * t);
        const sf::Vector2f pos{center.x + std::cos(a) * r, center.y + std::sin(a) * r};
        const float pr = (1.5f + std::sin(a * 1.7f) * 0.55f) * scale;

        sf::CircleShape p(pr, 14);
        p.setOrigin({pr, pr});
        p.setPosition(pos);
        p.setFillColor(alphaColor(i % 3 == 0 ? sf::Color(70, 225, 255) : sf::Color(255, 218, 105), alpha * 0.68f));
        m_window.draw(p);
    }

    sf::CircleShape coreGlow(24.f * scale + pulse * 5.f * scale, 64);
    coreGlow.setOrigin({coreGlow.getRadius(), coreGlow.getRadius()});
    coreGlow.setPosition(center);
    coreGlow.setFillColor(alphaColor(sf::Color(255, 245, 205), alpha * 0.30f));
    m_window.draw(coreGlow);

    sf::CircleShape core(9.f * scale + pulse * 2.f * scale, 48);
    core.setOrigin({core.getRadius(), core.getRadius()});
    core.setPosition(center);
    core.setFillColor(alphaColor(sf::Color(245, 250, 255), alpha * 0.95f));
    m_window.draw(core);
}

void Game::drawVictoryText()
{
    const float w = static_cast<float>(WINDOW_WIDTH);
    const float h = static_cast<float>(WINDOW_HEIGHT);

    auto smooth01 = [](float v)
    {
        v = std::clamp(v, 0.f, 1.f);
        return v * v * (3.f - 2.f * v);
    };

    auto alphaColor = [](sf::Color c, float alpha)
    {
        c.a = static_cast<std::uint8_t>(std::clamp(alpha, 0.f, 255.f));
        return c;
    };

    auto centerText = [&](sf::Text& text, float y)
    {
        auto b = text.getLocalBounds();
        text.setOrigin({b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f});
        text.setPosition({w * 0.5f, y});
    };

    const sf::Font& font = m_resources.getFont("main");

    if (m_victoryPhase == VictoryPhase::CorruptionDissolve)
    {
        const float alpha = smooth01(m_victoryPhaseTimer / 0.45f) * (1.f - smooth01((m_victoryPhaseTimer - 1.05f) / 0.45f));
        sf::Text text(font, "THE CORRUPTION BREAKS", 34);
        text.setLetterSpacing(1.8f);
        text.setStyle(sf::Text::Bold);
        text.setFillColor(alphaColor(sf::Color(255, 108, 82), 235.f * alpha));
        centerText(text, h * 0.5f + 118.f);
        m_window.draw(text);
    }
    else if (m_victoryPhase == VictoryPhase::DharmaRestored)
    {
        const float inAlpha = smooth01(m_victoryPhaseTimer / 0.55f);
        const float pulse = 0.5f + 0.5f * std::sin(m_victoryTimer * 3.0f);

        sf::Text glow(font, "DHARMA RESTORED", 58);
        glow.setLetterSpacing(1.55f);
        glow.setStyle(sf::Text::Bold);
        glow.setFillColor(alphaColor(sf::Color(255, 205, 80), (42.f + pulse * 38.f) * inAlpha));
        centerText(glow, h * 0.5f + 142.f);
        m_window.draw(glow);

        sf::Text title(font, "DHARMA RESTORED", 58);
        title.setLetterSpacing(1.55f);
        title.setStyle(sf::Text::Bold);
        title.setFillColor(alphaColor(sf::Color(255, 222, 125), 250.f * inAlpha));
        centerText(title, h * 0.5f + 140.f);
        m_window.draw(title);

        sf::Text subtitle(font, "The final darkness has fallen.", 22);
        subtitle.setLetterSpacing(1.2f);
        subtitle.setFillColor(alphaColor(sf::Color(105, 232, 255), 215.f * inAlpha));
        centerText(subtitle, h * 0.5f + 198.f);
        m_window.draw(subtitle);
    }
    else if (m_victoryPhase == VictoryPhase::SoulsFreed)
    {
        const float inAlpha = smooth01(m_victoryPhaseTimer / 0.65f);
        const float pulse = 0.5f + 0.5f * std::sin(m_victoryTimer * 2.7f);

        sf::Text label(font, "SOULS FREED", 40);
        label.setLetterSpacing(2.0f);
        label.setStyle(sf::Text::Bold);
        label.setFillColor(alphaColor(sf::Color(105, 232, 255), 225.f * inAlpha));
        centerText(label, h * 0.5f + 112.f);
        m_window.draw(label);

        sf::Text value(font, std::to_string(m_finalSoulsFreed), 62);
        value.setLetterSpacing(1.25f);
        value.setStyle(sf::Text::Bold);
        value.setFillColor(alphaColor(sf::Color(255, 222, 125), (230.f + pulse * 25.f) * inAlpha));
        centerText(value, h * 0.5f + 174.f);
        m_window.draw(value);

        sf::Text hint(font, "Press ENTER to return to main menu", 18);
        hint.setLetterSpacing(1.1f);
        hint.setFillColor(alphaColor(sf::Color(220, 232, 235), (135.f + pulse * 55.f) * inAlpha));
        centerText(hint, h - 58.f);
        m_window.draw(hint);
    }
}

void Game::drawVictoryScreen()
{
    constexpr float PI = 3.14159265f;

    const float w = static_cast<float>(WINDOW_WIDTH);
    const float h = static_cast<float>(WINDOW_HEIGHT);

    auto smooth01 = [](float v)
    {
        v = std::clamp(v, 0.f, 1.f);
        return v * v * (3.f - 2.f * v);
    };

    auto alphaColor = [](sf::Color c, float alpha)
    {
        c.a = static_cast<std::uint8_t>(std::clamp(alpha, 0.f, 255.f));
        return c;
    };

    const float globalPulse = 0.5f + 0.5f * std::sin(m_victoryTimer * 2.4f);
    const float corruptionFade = (m_victoryPhase == VictoryPhase::CorruptionDissolve)
        ? (1.f - smooth01(m_victoryPhaseTimer / 1.5f))
        : 0.f;

    sf::RectangleShape dim({w, h});
    dim.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(145.f + corruptionFade * 55.f)));
    m_window.draw(dim);

    if (corruptionFade > 0.f)
    {
        sf::RectangleShape redWash({w, h});
        redWash.setFillColor(alphaColor(sf::Color(145, 0, 18), 105.f * corruptionFade));
        m_window.draw(redWash);

        for (int i = 0; i < 48; ++i)
        {
            const float fi = static_cast<float>(i);
            const float a = fi * 12.9898f;
            const float x = std::fmod(std::sin(a) * 43758.5453f, 1.f);
            const float safeX = (x < 0.f ? x + 1.f : x) * w;
            const float yBase = h * 0.62f + std::fmod(std::cos(a * 1.71f) * 8912.33f, 1.f) * 180.f;
            const float drift = m_victoryPhaseTimer * (34.f + std::fmod(fi * 19.f, 42.f));
            const float radius = 1.4f + std::fmod(fi * 0.77f, 2.6f);

            sf::CircleShape ash(radius, 12);
            ash.setOrigin({radius, radius});
            ash.setPosition({safeX, yBase - drift});
            ash.setFillColor(alphaColor(sf::Color(255, 45, 35), 120.f * corruptionFade));
            m_window.draw(ash);
        }
    }

    float chakraProgress = 1.f;
    if (m_victoryPhase == VictoryPhase::CorruptionDissolve)
        chakraProgress = 0.f;
    else if (m_victoryPhase == VictoryPhase::ChakraForming)
        chakraProgress = m_victoryPhaseTimer / 2.5f;

    if (m_victoryPhase != VictoryPhase::CorruptionDissolve)
        drawSudarshanChakra(chakraProgress);

    if (m_victoryPhase == VictoryPhase::DharmaRestored && m_victoryPhaseTimer < 0.45f)
    {
        const float flash = 1.f - smooth01(m_victoryPhaseTimer / 0.45f);
        sf::RectangleShape goldFlash({w, h});
        goldFlash.setFillColor(alphaColor(sf::Color(255, 220, 110), 82.f * flash));
        m_window.draw(goldFlash);
    }

    if (m_victoryPhase == VictoryPhase::SoulsFreed)
    {
        for (int i = 0; i < 64; ++i)
        {
            const float fi = static_cast<float>(i);
            const float angle = fi * (PI * 2.f / 64.f) + m_victoryTimer * 0.55f;
            const float dist = 95.f + std::fmod(fi * 17.f, 245.f) + std::sin(m_victoryTimer + fi) * 14.f;
            const sf::Vector2f center{w * 0.5f, h * 0.5f - 20.f};
            const float radius = 1.2f + std::fmod(fi * 0.41f, 2.0f);

            sf::CircleShape soul(radius, 12);
            soul.setOrigin({radius, radius});
            soul.setPosition({center.x + std::cos(angle) * dist, center.y + std::sin(angle) * dist});
            soul.setFillColor(alphaColor(std::fmod(fi, 2.f) == 0.f ? sf::Color(70, 225, 255) : sf::Color(255, 222, 125), 70.f + globalPulse * 55.f));
            m_window.draw(soul);
        }
    }

    drawVictoryText();
}


void Game::handleCollisions()
{
    std::uniform_real_distribution<float> angleDist(0.f, 2.f * 3.14159265f);
    std::uniform_real_distribution<float> speedDist(85.f, 240.f);
    std::uniform_real_distribution<float> lifeDist(0.16f, 0.38f);
    std::uniform_real_distribution<float> sizeDist(1.5f, 3.4f);
    std::uniform_int_distribution<int> countDist(4, 7);

    handleBossCollisions();

    for (auto& bullet : m_playerBullets)
    {
        if (!bullet.isActive())
            continue;

        for (auto& enemy : m_enemies)
        {
            if (!enemy.isActive())
                continue;

            bool hit = Collision::circleTest(
                bullet.getPosition(),
                bullet.getCollisionRadius(),
                enemy.getPosition(),
                enemy.getCollisionRadius()
            );

            if (!hit)
                continue;

            sf::Vector2f impactPos = bullet.getPosition();

            int sparkCount = countDist(m_rng);
            sf::Color enemyColor = enemy.getColor();

            m_explosions.push_back({
                impactPos,
                0.f,
                0.24f,
                155.f,
                sf::Color(enemyColor.r, enemyColor.g, enemyColor.b, 210)
            });

            for (int i = 0; i < sparkCount; ++i)
            {
                float angle = angleDist(m_rng);
                float speed = speedDist(m_rng);
                float life = lifeDist(m_rng);

                ImpactSpark spark;
                spark.position = impactPos;
                spark.velocity =
                {
                    std::cos(angle) * speed,
                    std::sin(angle) * speed
                };
                spark.life = life;
                spark.maxLife = life;
                spark.size = sizeDist(m_rng);

                m_sparks.push_back(spark);
            }

            bullet.deactivate();
            enemy.takeDamage(1);
            playEnemyHitSound();

            if (!enemy.isActive())
            {
                m_score += enemy.getScoreValue();

                float lifetime = 0.85f;
                int deathSparkCount = 14;
                float shakePower = 2.0f;

                if (enemy.getType() == Enemy::Type::Fighter)
                {
                    deathSparkCount = 18;
                    shakePower = 2.6f;
                }
                else if (enemy.getType() == Enemy::Type::Tank)
                {
                    lifetime = 1.05f;
                    deathSparkCount = 24;
                    shakePower = 3.6f;
                }

                sf::Vector2f deathPos = enemy.getPosition();
                sf::Color deathColor = enemy.getColor();

                m_explosions.push_back({
                    deathPos,
                    0.f,
                    lifetime,
                    255.f,
                    deathColor
                });

                for (int i = 0; i < deathSparkCount; ++i)
                {
                    float angle = angleDist(m_rng);
                    float speed = std::uniform_real_distribution<float>(75.f, 290.f)(m_rng);
                    float life = std::uniform_real_distribution<float>(0.30f, 0.62f)(m_rng);

                    ImpactSpark spark;
                    spark.position = deathPos;
                    spark.velocity =
                    {
                        std::cos(angle) * speed,
                        std::sin(angle) * speed - 28.f
                    };
                    spark.life = life;
                    spark.maxLife = life;
                    spark.size = std::uniform_real_distribution<float>(1.4f, 3.7f)(m_rng);

                    m_sparks.push_back(spark);
                }

                addCombatShake(0.11f, shakePower);
            }

            break;
        }
    }

    if (!m_player.isInvincible())
    {
        for (auto& beam : m_enemyBeams)
        {
            if (!beam.active)
                continue;

            if (Collision::circleTest(
                    beam.position,
                    beam.radius,
                    m_player.getPosition(),
                    m_player.getCollisionRadius()))
            {
                beam.active = false;
                m_player.hit();

                m_explosions.push_back({
                    m_player.getPosition(),
                    0.f,
                    0.75f,
                    255.f,
                    sf::Color(35, 255, 120)
                });

                for (int i = 0; i < 5; ++i)
                {
                    float angle = -1.5707963f + (static_cast<float>(i) - 2.f) * 0.44f;
                    float speed = 70.f + static_cast<float>(i) * 18.f;

                    ImpactSpark spark;
                    spark.position = m_player.getPosition();
                    spark.velocity = {std::cos(angle) * speed, std::sin(angle) * speed};
                    spark.life = 0.18f + static_cast<float>(i) * 0.018f;
                    spark.maxLife = spark.life;
                    spark.size = 1.7f;
                    m_sparks.push_back(spark);
                }

                addCombatShake(0.11f, 2.6f);

                break;
            }
        }
    }

    if (!m_player.isInvincible())
    {
        for (auto& asteroid : m_asteroids)
        {
            if (!asteroid.active)
                continue;

            if (Collision::circleTest(
                    m_player.getPosition(),
                    m_player.getCollisionRadius(),
                    asteroid.position,
                    asteroid.radius * 0.78f))
            {
                asteroid.active = false;
                m_player.hit();

                m_explosions.push_back({
                    asteroid.position,
                    0.f,
                    0.95f,
                    255.f,
                    sf::Color(160, 210, 255)
                });

                int shardCount = countDist(m_rng) + 5;

                for (int i = 0; i < shardCount; ++i)
                {
                    float angle = angleDist(m_rng);
                    float speed = std::uniform_real_distribution<float>(70.f, 260.f)(m_rng);
                    float life = std::uniform_real_distribution<float>(0.22f, 0.48f)(m_rng);

                    ImpactSpark spark;
                    spark.position = asteroid.position;
                    spark.velocity =
                    {
                        std::cos(angle) * speed,
                        std::sin(angle) * speed
                    };
                    spark.life = life;
                    spark.maxLife = life;
                    spark.size = std::uniform_real_distribution<float>(1.4f, 3.2f)(m_rng);

                    m_sparks.push_back(spark);
                }

                addCombatShake(0.16f, 4.2f);
                break;
            }
        }
    }

    if (!m_player.isInvincible())
    {
        for (auto& enemy : m_enemies)
        {
            if (!enemy.isActive())
                continue;

            bool touched = Collision::circleTest(
                m_player.getPosition(),
                m_player.getCollisionRadius(),
                enemy.getPosition(),
                enemy.getCollisionRadius()
            );

            if (!touched)
                continue;

            m_player.hit();
            enemy.deactivate();

            m_explosions.push_back({
                enemy.getPosition(),
                0.f,
                1.05f,
                255.f,
                sf::Color(255, 190, 75)
            });

            addCombatShake(0.14f, 3.8f);

            break;
        }
    }
}

void Game::cleanupInactiveObjects()
{
    m_playerBullets.erase(
        std::remove_if(
            m_playerBullets.begin(),
            m_playerBullets.end(),
            [](const Bullet& bullet)
            {
                return !bullet.isActive();
            }
        ),
        m_playerBullets.end()
    );

    m_enemyBeams.erase(
        std::remove_if(
            m_enemyBeams.begin(),
            m_enemyBeams.end(),
            [](const EnemyBeam& beam)
            {
                return !beam.active;
            }
        ),
        m_enemyBeams.end()
    );

    m_bossProjectiles.erase(
        std::remove_if(
            m_bossProjectiles.begin(),
            m_bossProjectiles.end(),
            [](const BossProjectile& shot)
            {
                return !shot.active;
            }
        ),
        m_bossProjectiles.end()
    );

    m_enemies.erase(
        std::remove_if(
            m_enemies.begin(),
            m_enemies.end(),
            [](const Enemy& enemy)
            {
                return !enemy.isActive();
            }
        ),
        m_enemies.end()
    );

    m_asteroids.erase(
        std::remove_if(
            m_asteroids.begin(),
            m_asteroids.end(),
            [](const AsteroidObstacle& asteroid)
            {
                return !asteroid.active;
            }
        ),
        m_asteroids.end()
    );

    m_explosions.erase(
        std::remove_if(
            m_explosions.begin(),
            m_explosions.end(),
            [](const Explosion& explosion)
            {
                return explosion.alpha <= 0.f;
            }
        ),
        m_explosions.end()
    );

    m_sparks.erase(
        std::remove_if(
            m_sparks.begin(),
            m_sparks.end(),
            [](const ImpactSpark& spark)
            {
                return spark.life <= 0.f;
            }
        ),
        m_sparks.end()
    );
}

int Game::calculateLevelFromWave(int wave) const
{
    if (wave <= 2)
        return 1;
    if (wave <= 4)
        return 2;
    if (wave <= 6)
        return 3;
    if (wave <= 8)
        return 4;
    return 5;
}

float Game::getSpawnIntervalForLevel(int level) const
{
    switch (level)
    {
        case 1:
            return 1.80f;
        case 2:
            return 1.55f;
        case 3:
            return 1.25f;
        case 4:
            return 0.95f;
        default:
            return 0.72f;
    }
}

void Game::resetGame()
{
    m_player.reset(
        static_cast<float>(WINDOW_WIDTH) / 2.f,
        static_cast<float>(WINDOW_HEIGHT) - 100.f
    );

    m_playerBullets.clear();
    m_enemyBeams.clear();
    m_bossProjectiles.clear();
    m_enemies.clear();
    m_asteroids.clear();
    m_explosions.clear();
    m_sparks.clear();

    m_brahmastra = {};
    m_boss.active = false;
    m_boss.intro = false;
    m_boss.defeated = false;
    m_boss.hp = m_boss.maxHp;
    m_boss.position = {static_cast<float>(WINDOW_WIDTH) * 0.5f, -170.f};
    m_bossProjectiles.clear();
    m_victoryPhase = VictoryPhase::CorruptionDissolve;
    m_victoryTimer = 0.f;
    m_victoryPhaseTimer = 0.f;
    m_finalSoulsFreed = 0;

    g_screenShakeTimer = 0.f;
    g_screenShakeDuration = 0.f;
    g_screenShakeIntensity = 0.f;

    m_input = {};

    m_score = 0;
    m_wave = 1;
    m_currentLevel = 1;
    m_lastIntroLevel = 0;

    m_background.setLevel(m_currentLevel);
    m_player.setShipLevel(m_currentLevel);

    m_spawnTimer = 0.f;
    m_spawnInterval = getSpawnIntervalForLevel(m_currentLevel);

    m_asteroidTimer = 0.f;
    m_asteroidInterval = 6.5f;

    m_waveTimer = 0.f;
    m_difficultyMultiplier = 1.f;

    m_state = State::Playing;

    stopAllMusic();
    if (m_gameplayMusicLoaded)
    {
        m_gameplayMusic.play();
        logMusicPlayStatus("gameplay", m_gameplayMusic);
    }

    if (m_lastIntroLevel != m_currentLevel)
    {
        m_hud.triggerLevelIntro(m_currentLevel, m_wave);
        m_lastIntroLevel = m_currentLevel;
    }
}

