// main.cpp
// BirdEscape - updated: falling downward spikes + front obstacles + diamonds + XP shield + HUD + countdown + game over menu
// Paths based on your project layout

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <algorithm>
#include <iostream>

struct Obstacle {
    sf::Sprite sprite;
    float speed = 0.f;
    bool fallDown = false;
    bool swing = false;
    float swingPhase = 0.f;
    float swingAmp = 0.f;
};

struct Diamond {
    sf::Sprite sprite;
    float speed = 0.f;
    bool taken = false;
    float bouncePhase = 0.f;
    float bounceAmp = 0.f;
};

struct Booster {
    sf::Sprite sprite;
    float speed = 0.f;
    bool taken = false;
    float duration = 5.f;
};

const float START_GAME_SPEED = 200.f;
const float MIN_OBSTACLE_SPACING = 600.f;

int main() {
    std::srand(static_cast<unsigned>(std::time(nullptr)));

    sf::RenderWindow window(sf::VideoMode(900, 600), "Bird Escape");
    window.setFramerateLimit(60);

    // -------------------------
    // BACKGROUND
    // -------------------------
    sf::Texture bgTex;
    bgTex.loadFromFile("resources/backgrounds/parallax-mountain-bg.png");
    sf::Sprite bg(bgTex);
    if (bgTex.getSize().x > 0) {
        bg.setScale(
            window.getSize().x / float(bgTex.getSize().x),
            window.getSize().y / float(bgTex.getSize().y)
        );
    }

    // -------------------------
    // FONT
    // -------------------------
    sf::Font font;
    font.loadFromFile("resources/fonts/OpenSans-Regular.ttf");

    // -------------------------
    // AUDIO
    // -------------------------
    sf::Music bgMusic;
    if (bgMusic.openFromFile("resources/audio/c64_happy_loop.wav")) {
        bgMusic.setLoop(true);
        bgMusic.setVolume(32.f);
        bgMusic.play();
    }

    sf::SoundBuffer bCoin, bBoost, bHit, bGameOver;
    bCoin.loadFromFile("resources/audio/coin.wav");
    bBoost.loadFromFile("resources/audio/Power Up.wav");
    bHit.loadFromFile("resources/audio/playerhit.wav");
    bGameOver.loadFromFile("resources/audio/GameOver.wav");

    sf::Sound sCoin(bCoin), sBoost(bBoost), sHit(bHit), sGameOver(bGameOver);

    // -------------------------
    // Bird animation
    // -------------------------
    const int NUM_FRAMES = 4;
    sf::Texture birdFrames[NUM_FRAMES];
    for (int i = 0; i < NUM_FRAMES; i++)
        birdFrames[i].loadFromFile("resources/sprites/Bird/frame-" + std::to_string(i + 1) + ".png");

    sf::Sprite bird(birdFrames[0]);
    bird.setScale(0.12f, 0.12f);
    bird.setPosition(200.f, 300.f);

    int birdFrame = 0;
    sf::Clock birdAnimClock;
    const float birdFrameTime = 0.10f;

    float birdVelY = 0;
    const float flapImpulse = -6.5f;
    const float gravity = 0.35f;

    // -------------------------
    // HUD TEXTURES
    // -------------------------
    sf::Texture heartTex, diamondIconTex;
    heartTex.loadFromFile("resources/sprites/HUD/hud_heartFull.png");
    diamondIconTex.loadFromFile("resources/sprites/power-booster/Diamond_4.png");

    sf::Sprite heartSprite(heartTex);
    heartSprite.setScale(0.6f, 0.6f);

    sf::Sprite diamondIcon(diamondIconTex);
    diamondIcon.setScale(0.45f, 0.45f);
    diamondIcon.setPosition(18.f, 62.f);

    // -------------------------
    // OBSTACLE TEXTURES
    // -------------------------
    sf::Texture t_spike1, t_spike2, t_blade1, t_blade2, t_blade3;
    sf::Texture t_chain_long, t_rope_long, t_med_rope, t_small_rope;

    t_spike1.loadFromFile("resources/sprites/rotating_blades/spikes_1.png");
    t_spike2.loadFromFile("resources/sprites/rotating_blades/spikes_2.png");
    t_blade1.loadFromFile("resources/sprites/rotating_blades/blade_1.png");
    t_blade2.loadFromFile("resources/sprites/rotating_blades/blade_2.png");
    t_blade3.loadFromFile("resources/sprites/rotating_blades/blade_3.png");
    t_chain_long.loadFromFile("resources/sprites/rotating_blades/long_chain_piece.png");
    t_rope_long.loadFromFile("resources/sprites/rotating_blades/long_rope_piece.png");
    t_med_rope.loadFromFile("resources/sprites/rotating_blades/med_rope_piece.png");
    t_small_rope.loadFromFile("resources/sprites/rotating_blades/small_rope_piece.png");

    // DIAMOND & BOOSTER
    sf::Texture t_diamond, t_booster;
    t_diamond.loadFromFile("resources/sprites/power-booster/Diamond_4.png");
    t_booster.loadFromFile("resources/sprites/power-booster/Xp.png");

    // -------------------------
    // CONTAINERS
    // -------------------------
    std::vector<Obstacle> obstacles;
    std::vector<Diamond> diamonds;
    std::vector<Booster> boosters;

    // TIMERS
    sf::Clock spawnClock, diamondSpawnClock, boosterSpawnClock;
    sf::Clock dtClock;
    sf::Clock countdownClock;

    float spawnInterval = 2.2f;
    float spacingAccumulator = MIN_OBSTACLE_SPACING + 10.f;

    float gameSpeed = START_GAME_SPEED;
    float elapsedGameTime = 0.f;

    int lives = 3;
    int diamondCount = 0;
    int bestScore = 0;

    bool shieldActive = false;
    float shieldTimer = 0.f;

    bool countdownDone = false;
    bool isGameOver = false;

    // -------------------------
    // HUD TEXT
    // -------------------------
    sf::Text txtLives, txtDiamonds, txtBest, txtTime;

    txtLives.setFont(font);
    txtDiamonds.setFont(font);
    txtBest.setFont(font);
    txtTime.setFont(font);

    txtLives.setCharacterSize(20);
    txtDiamonds.setCharacterSize(20);
    txtBest.setCharacterSize(18);
    txtTime.setCharacterSize(18);

    txtLives.setFillColor(sf::Color::White);
    txtDiamonds.setFillColor(sf::Color::White);
    txtBest.setFillColor(sf::Color(255, 180, 0));
    txtTime.setFillColor(sf::Color::White);

    txtLives.setPosition(20.f, 18.f);
    txtDiamonds.setPosition(70.f, 62.f);
    txtBest.setPosition(760.f, 18.f);
    txtTime.setPosition(760.f, 46.f);

    // -------------------------
    // GAME OVER TEXT
    // -------------------------
    sf::Text gameOverTitle, gameOverHint;
    gameOverTitle.setFont(font);
    gameOverHint.setFont(font);

    gameOverTitle.setString("Game Over");
    gameOverTitle.setCharacterSize(64);
    gameOverHint.setString("Press R to Play Again  •  Esc to Exit");
    gameOverHint.setCharacterSize(22);

    sf::FloatRect bt = gameOverTitle.getLocalBounds();
    gameOverTitle.setPosition((900 - bt.width) / 2.f - bt.left, 160.f);
    sf::FloatRect bh = gameOverHint.getLocalBounds();
    gameOverHint.setPosition((900 - bh.width) / 2.f - bh.left, 260.f);

    // -------------------------
    // SPAWN OBSTACLE LAMBDA
    // -------------------------
    auto spawnObstacle = [&](int kind) {
        Obstacle o;

        if (kind == 0) {
            // Falling spike
            o.sprite.setTexture((rand() % 2) ? t_spike1 : t_spike2);
            o.sprite.setScale(0.14f, 0.14f);
            float sx = 300.f + rand() % 480;
            o.sprite.setPosition(sx, -150.f - rand() % 200);
            o.sprite.setRotation(180.f);
            o.fallDown = true;
            o.speed = 220.f + rand() % 160;
        }
        else if (kind == 1) {
            // Horizontal blade from the RIGHT (random height)
            sf::Texture* bladeTex[3] = { &t_blade1, &t_blade2, &t_blade3 };
            o.sprite.setTexture(*bladeTex[rand() % 3]);
            o.sprite.setScale(0.12f, 0.12f);

            float randY = 50.f + rand() % 500;
            o.sprite.setPosition(window.getSize().x + 100.f + rand() % 150, randY);

            o.fallDown = false;
            o.speed = gameSpeed + 30.f + rand() % 60;
        }
        else {
            // Swinging rope from RIGHT
            sf::Texture* ropeTex[4] = { &t_chain_long, &t_rope_long, &t_med_rope, &t_small_rope };
            o.sprite.setTexture(*ropeTex[rand() % 4]);
            o.sprite.setScale(0.18f, 0.18f);

            float randY = 80.f + rand() % 420;
            o.sprite.setPosition(window.getSize().x + 100.f + rand() % 150, randY);

            o.fallDown = false;
            o.speed = gameSpeed + 10.f;
            o.swing = true;
            o.swingPhase = float(rand() % 100) / 10.f;
            o.swingAmp = 20.f + rand() % 30;
        }

        obstacles.push_back(o);
    };

    // ---------------------------------------------------
    // MAIN LOOP
    // ---------------------------------------------------
    while (window.isOpen()) {

        // EVENTS
        sf::Event e;
        while (window.pollEvent(e)) {
            if (e.type == sf::Event::Closed)
                window.close();
        }

        float dt = dtClock.restart().asSeconds();

        // ---------------------------------------------------
        // COUNTDOWN
        // ---------------------------------------------------
        if (!countdownDone) {
            float t = countdownClock.getElapsedTime().asSeconds();

            window.clear();
            window.draw(bg);
            window.draw(bird);

            if (t < 1.f) {
                sf::Text c("3", font, 96);
                c.setPosition(430, 250);
                window.draw(c);
            }
            else if (t < 2.f) {
                sf::Text c("2", font, 96);
                c.setPosition(430, 250);
                window.draw(c);
            }
            else if (t < 3.f) {
                sf::Text c("1", font, 96);
                c.setPosition(430, 250);
                window.draw(c);
            }
            else {
                countdownDone = true;
                spawnClock.restart();
                diamondSpawnClock.restart();
                boosterSpawnClock.restart();
                dtClock.restart();
            }

            window.display();
            continue;
        }

        // ---------------------------------------------------
        // GAME OVER SCREEN
        // ---------------------------------------------------
        if (isGameOver) {
            window.clear();
            window.draw(bg);
            window.draw(gameOverTitle);
            window.draw(gameOverHint);
            window.display();

            if (sf::Keyboard::isKeyPressed(sf::Keyboard::R)) {
                obstacles.clear();
                diamonds.clear();
                boosters.clear();

                lives = 3;
                diamondCount = 0;
                gameSpeed = START_GAME_SPEED;
                shieldActive = false;
                shieldTimer = 0.f;
                elapsedGameTime = 0;

                spacingAccumulator = MIN_OBSTACLE_SPACING + 10.f;
                spawnInterval = 2.2f;

                bird.setPosition(200, 300);
                birdVelY = 0;

                isGameOver = false;
                countdownDone = false;
                countdownClock.restart();
            }

            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Escape))
                window.close();

            continue;
        }

        // ---------------------------------------------------
        // PLAYER INPUT
        // ---------------------------------------------------
        bool flap = sf::Keyboard::isKeyPressed(sf::Keyboard::Up) ||
            sf::Keyboard::isKeyPressed(sf::Keyboard::Space);
        if (flap) birdVelY = flapImpulse;

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left)) bird.move(-180.f * dt, 0);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right)) bird.move(180.f * dt, 0);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down)) bird.move(0, 180.f * dt);

        // GRAVITY
        birdVelY += gravity;
        bird.move(0, birdVelY);

        // CLAMP
        if (bird.getPosition().y < 10) {
            bird.setPosition(bird.getPosition().x, 10);
            birdVelY = 0;
        }
        if (bird.getPosition().y > 560) {
            bird.setPosition(bird.getPosition().x, 560);
            birdVelY = 0;
        }

        // BIRD TILT
        float tilt = 0;
        if (flap) tilt = -25;
        else if (birdVelY > 4) tilt = 20;
        else tilt = birdVelY * 2;
        bird.setRotation(tilt);

        // ANIMATION
        if (birdAnimClock.getElapsedTime().asSeconds() >= birdFrameTime) {
            birdFrame = (birdFrame + 1) % NUM_FRAMES;
            bird.setTexture(birdFrames[birdFrame]);
            birdAnimClock.restart();
        }

        elapsedGameTime += dt;

        // ---------------------------------------------------
        // SPAWNING LOGIC
        // ---------------------------------------------------
        spacingAccumulator += gameSpeed * dt;

        if (spawnClock.getElapsedTime().asSeconds() >= spawnInterval &&
            spacingAccumulator >= MIN_OBSTACLE_SPACING) {

            int r = rand() % 100;
            if (r < 40) spawnObstacle(0);
            else if (r < 75) spawnObstacle(1);
            else spawnObstacle(2);

            spawnClock.restart();
            spacingAccumulator = 0;
        }

        // Diamonds spawn
        if (diamondSpawnClock.getElapsedTime().asSeconds() >= 3.f) {
            Diamond d;
            d.sprite.setTexture(t_diamond);
            d.sprite.setScale(0.45f, 0.45f);
            float px = 620.f + rand() % 200;
            float py = 100.f + rand() % 360;
            d.sprite.setPosition(px, py);
            d.speed = gameSpeed - 60.f;
            d.bouncePhase = float(rand() % 100) / 10.f;
            d.bounceAmp = 8.f + rand() % 8;
            diamonds.push_back(d);
            diamondSpawnClock.restart();
        }

        // Boosters spawn
        if (boosterSpawnClock.getElapsedTime().asSeconds() >= 9.f) {
            Booster b;
            b.sprite.setTexture(t_booster);
            b.sprite.setScale(0.28f, 0.28f);
            b.sprite.setPosition(900 + 60.f, 120.f + rand() % 360);
            b.speed = gameSpeed - 50.f;
            boosters.push_back(b);
            boosterSpawnClock.restart();
        }

        // ---------------------------------------------------
        // MOVE OBJECTS
        // ---------------------------------------------------
        for (auto& o : obstacles) {
            if (o.fallDown) {
                o.sprite.move(0, o.speed * dt);
            }
            else {
                o.sprite.move(-o.speed * dt, 0);

                if (o.swing) {
                    o.swingPhase += dt * 3.f;
                    float sx = std::sin(o.swingPhase) * o.swingAmp * dt * 6.f;
                    o.sprite.move(sx, 0);
                }
            }
        }

        for (auto& d : diamonds) {
            d.sprite.move(-d.speed * dt, 0);
            d.bouncePhase += dt * 6.f;
            float bounce = std::sin(d.bouncePhase) * d.bounceAmp;
            d.sprite.move(0, bounce * dt * 30.f);
        }

        for (auto& b : boosters)
            b.sprite.move(-b.speed * dt, 0);

        // REMOVE OFF-SCREEN
        obstacles.erase(std::remove_if(obstacles.begin(), obstacles.end(),
            [&](auto& o) {
                auto p = o.sprite.getPosition();
                return p.x < -300 || p.y > 900;
            }), obstacles.end());

        diamonds.erase(std::remove_if(diamonds.begin(), diamonds.end(),
            [&](auto& d) { return d.taken || d.sprite.getPosition().x < -200; }), diamonds.end());

        boosters.erase(std::remove_if(boosters.begin(), boosters.end(),
            [&](auto& b) { return b.taken || b.sprite.getPosition().x < -200; }), boosters.end());

        // ---------------------------------------------------
        // COLLISIONS: OBSTACLES
        // ---------------------------------------------------
        for (auto it = obstacles.begin(); it != obstacles.end();) {
            if (bird.getGlobalBounds().intersects(it->sprite.getGlobalBounds())) {

                if (!shieldActive) {
                    lives--;
                    sHit.play();
                    bird.setPosition(200, 300);
                    birdVelY = 0;
                }
                else {
                    shieldActive = false;
                    shieldTimer = 0;
                }

                it = obstacles.erase(it);

                if (lives <= 0) {
                    sGameOver.play();
                    bestScore = std::max(bestScore, diamondCount);
                    isGameOver = true;
                }

                continue;
            }
            ++it;
        }

        // ---------------------------------------------------
        // COLLISIONS: DIAMONDS
        // ---------------------------------------------------
        for (auto& d : diamonds) {
            if (!d.taken && bird.getGlobalBounds().intersects(d.sprite.getGlobalBounds())) {
                d.taken = true;
                diamondCount++;
                sCoin.play();
            }
        }

        // ---------------------------------------------------
        // COLLISIONS: BOOSTERS (SHIELD)
        // ---------------------------------------------------
        for (auto& b : boosters) {
            if (!b.taken && bird.getGlobalBounds().intersects(b.sprite.getGlobalBounds())) {

                b.taken = true;
                shieldActive = true;
                shieldTimer = b.duration;

                sBoost.play();
            }
        }

        // SHIELD TIMER
        if (shieldActive) {
            shieldTimer -= dt;
            if (shieldTimer <= 0) {
                shieldActive = false;
                shieldTimer = 0;
            }
        }

        // ---------------------------------------------------
        // HUD UPDATE
        // ---------------------------------------------------
        txtLives.setString("Lives: " + std::to_string(lives));
        txtDiamonds.setString(std::to_string(diamondCount));
        txtBest.setString("Best: " + std::to_string(bestScore));
        txtTime.setString("Time: " + std::to_string(int(elapsedGameTime)));

        // ---------------------------------------------------
        // DRAW
        // ---------------------------------------------------
        window.clear();
        window.draw(bg);

        window.draw(bird);

        for (auto& o : obstacles) window.draw(o.sprite);
        for (auto& d : diamonds) window.draw(d.sprite);
        for (auto& b : boosters) window.draw(b.sprite);

        window.draw(heartSprite);
        window.draw(diamondIcon);
        window.draw(txtLives);
        window.draw(txtDiamonds);
        window.draw(txtBest);
        window.draw(txtTime);

        window.display();
    }

    return 0;
}
