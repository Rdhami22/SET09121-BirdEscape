#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <cmath>

struct Obstacle {
    sf::Sprite sprite;
    float speed;
    bool isSwinging;
    float amplitude;
    float phase;
    bool isRotating;
    float rotationSpeed;
};

// Minimum horizontal distance between consecutive obstacles
const float MIN_OBSTACLE_SPACING = 250.f;

int main()
{
    sf::RenderWindow window(sf::VideoMode(800, 600), "Bird Escape");
    window.setFramerateLimit(60);
    srand(static_cast<unsigned int>(time(nullptr)));

    // Bird frames
    const int NUM_FRAMES = 4;
    sf::Texture birdTextures[NUM_FRAMES];
    for (int i = 0; i < NUM_FRAMES; i++) {
        std::string path = "resources/sprites/Bird/frame-" + std::to_string(i + 1) + ".png";
        if (!birdTextures[i].loadFromFile(path)) {
            std::cerr << "Failed to load image: " << path << std::endl;
            return -1;
        }
    }

    sf::Sprite birdSprite;
    birdSprite.setTexture(birdTextures[0]);
    birdSprite.setScale(0.15f, 0.15f);
    birdSprite.setPosition(200, 300);

    int currentFrame = 0;
    sf::Clock frameClock;
    float frameTime = 0.2f;
    sf::Clock deltaClock;
    float speed = 300.f;

    // Background
    sf::Texture bgTexture;
    if (!bgTexture.loadFromFile("resources/backgrounds/parallax-mountain-bg.png")) {
        std::cerr << "Failed to load background!" << std::endl;
        return -1;
    }
    sf::Sprite bgSprite(bgTexture);
    bgSprite.setScale(
        window.getSize().x / bgSprite.getLocalBounds().width,
        window.getSize().y / bgSprite.getLocalBounds().height
    );

    // Obstacles textures
    sf::Texture spikeTexture, bladeTexture, swingingTexture;
    sf::Texture longChainTexture, shortChainTexture, ropeTexture;
    if (!spikeTexture.loadFromFile("resources/sprites/rotating_blades/spikes_1.png") ||
        !bladeTexture.loadFromFile("resources/sprites/rotating_blades/blade_1.png") ||
        !swingingTexture.loadFromFile("resources/sprites/rotating_blades/swinging_blade.png") ||
        !longChainTexture.loadFromFile("resources/sprites/rotating_blades/long_chain_piece.png") ||
        !shortChainTexture.loadFromFile("resources/sprites/rotating_blades/short_chain_piece.png") ||
        !ropeTexture.loadFromFile("resources/sprites/rotating_blades/long_rope_piece.png")) {
        std::cerr << "Failed to load obstacle textures!" << std::endl;
        return -1;
    }

    std::vector<Obstacle> obstacles;
    sf::Clock spawnClock;
    float spawnInterval = 1.5f; // increase interval for more spacing
    float lastSpawnX = 800.f;

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();
        }

        float deltaTime = deltaClock.restart().asSeconds();

        // Bird movement
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left))
            birdSprite.move(-speed * deltaTime, 0);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right))
            birdSprite.move(speed * deltaTime, 0);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Up))
            birdSprite.move(0, -speed * deltaTime);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down))
            birdSprite.move(0, speed * deltaTime);

        // Bird animation
        if (frameClock.getElapsedTime().asSeconds() >= frameTime) {
            currentFrame = (currentFrame + 1) % NUM_FRAMES;
            birdSprite.setTexture(birdTextures[currentFrame]);
            frameClock.restart();
        }

        // Spawn obstacles only if enough space from last one
        if (spawnClock.getElapsedTime().asSeconds() >= spawnInterval && lastSpawnX >= MIN_OBSTACLE_SPACING) {
            Obstacle obs;
            int type = rand() % 6;
            switch (type) {
            case 0: obs.sprite.setTexture(spikeTexture); obs.isSwinging = false; obs.isRotating = false; break;
            case 1: obs.sprite.setTexture(bladeTexture); obs.isSwinging = false; obs.isRotating = true; obs.rotationSpeed = 100 + rand() % 100; break;
            case 2: obs.sprite.setTexture(swingingTexture); obs.isSwinging = true; obs.amplitude = 50 + rand() % 50; obs.phase = 0; obs.isRotating = true; obs.rotationSpeed = 50 + rand() % 50; break;
            case 3: obs.sprite.setTexture(longChainTexture); obs.isSwinging = true; obs.amplitude = 30 + rand() % 40; obs.phase = 0; obs.isRotating = false; break;
            case 4: obs.sprite.setTexture(shortChainTexture); obs.isSwinging = true; obs.amplitude = 20 + rand() % 30; obs.phase = 0; obs.isRotating = false; break;
            case 5: obs.sprite.setTexture(ropeTexture); obs.isSwinging = true; obs.amplitude = 40 + rand() % 50; obs.phase = 0; obs.isRotating = false; break;
            }

            obs.sprite.setScale(0.15f, 0.15f);
            obs.sprite.setPosition(800, 100 + rand() % 400);
            obs.speed = 150 + rand() % 100;
            obstacles.push_back(obs);
            spawnClock.restart();
            lastSpawnX = 0.f;
        }

        // Move obstacles
        for (auto& obs : obstacles) {
            obs.sprite.move(-obs.speed * deltaTime, 0);
            lastSpawnX += obs.speed * deltaTime;

            if (obs.isSwinging) {
                obs.phase += deltaTime * 2; // speed of swinging
                obs.sprite.setPosition(obs.sprite.getPosition().x,
                    obs.sprite.getPosition().y + std::sin(obs.phase) * obs.amplitude * deltaTime);
            }
            if (obs.isRotating) {
                obs.sprite.rotate(obs.rotationSpeed * deltaTime);
            }
        }

        // Remove off-screen obstacles
        obstacles.erase(
            std::remove_if(obstacles.begin(), obstacles.end(),
                [](const Obstacle& o) { return o.sprite.getPosition().x < -50; }),
            obstacles.end()
        );

        // Collision detection
        for (auto& obs : obstacles) {
            if (birdSprite.getGlobalBounds().intersects(obs.sprite.getGlobalBounds())) {
                std::cout << "Game Over!\n";
                window.close();
            }
        }

        // Draw everything
        window.clear();
        window.draw(bgSprite);
        for (auto& obs : obstacles) window.draw(obs.sprite);
        window.draw(birdSprite);
        window.display();
    }

    return 0;
}
