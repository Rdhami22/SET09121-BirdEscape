#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <cstdlib>

int main()
{
    sf::RenderWindow window(sf::VideoMode(800, 600), "Bird Escape");

    // Load bird frames
    const int NUM_FRAMES = 4;
    sf::Texture birdTextures[NUM_FRAMES];
    for (int i = 0; i < NUM_FRAMES; i++)
    {
        std::string path = "resources/sprites/Bird/frame-" + std::to_string(i + 1) + ".png";
        if (!birdTextures[i].loadFromFile(path))
        {
            std::cerr << "Failed to load image: " << path << std::endl;
            return -1;
        }
    }

    sf::Sprite birdSprite;
    birdSprite.setTexture(birdTextures[0]);
    birdSprite.setScale(0.2f, 0.2f);
    birdSprite.setPosition(400, 300);

    int currentFrame = 0;
    sf::Clock frameClock;
    float frameTime = 0.2f;

    sf::Clock deltaClock;
    float speed = 400.f;

    // Load obstacle textures
    sf::Texture crateTexture;
    sf::Texture stoneTexture;
    sf::Texture spikeTexture;

    sf::Texture torchBaseTexture;        // no flame
    sf::Texture torchFlameTextures[2];   // flicker frames

    if (!crateTexture.loadFromFile("resources/sprites/Obstacles/crate.png") ||
        !stoneTexture.loadFromFile("resources/sprites/Obstacles/stone.png") ||
        !spikeTexture.loadFromFile("resources/sprites/Obstacles/spike.png") ||

        !torchBaseTexture.loadFromFile("resources/sprites/Obstacles/torch.png") ||
        !torchFlameTextures[0].loadFromFile("resources/sprites/Obstacles/tochLit.png") ||
        !torchFlameTextures[1].loadFromFile("resources/sprites/Obstacles/tochLit2.png"))
    {
        std::cerr << "Failed to load one or more obstacle textures!" << std::endl;
        return -1;
    }

    // Obstacle object
    struct Obstacle {
        sf::Sprite sprite;
        float speed;

        bool isTorch = false;
        int flameFrame = 0;
        sf::Clock flameClock;
    };

    std::vector<Obstacle> obstacles;
    sf::Clock spawnClock;
    float spawnInterval = 3.f;

    while (window.isOpen())
    {
        sf::Event event;
        while (window.pollEvent(event))
        {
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
        if (frameClock.getElapsedTime().asSeconds() >= frameTime)
        {
            currentFrame = (currentFrame + 1) % NUM_FRAMES;
            birdSprite.setTexture(birdTextures[currentFrame]);
            frameClock.restart();
        }

        // Spawn new obstacle
        if (spawnClock.getElapsedTime().asSeconds() >= spawnInterval)
        {
            int type = rand() % 4; // 0=crate, 1=stone, 2=spike, 3=torch
            Obstacle newObs;
            newObs.speed = 100.f;

            switch (type)
            {
            case 0:
                newObs.sprite.setTexture(crateTexture);
                break;
            case 1:
                newObs.sprite.setTexture(stoneTexture);
                break;
            case 2:
                newObs.sprite.setTexture(spikeTexture);
                break;
            case 3:
                newObs.sprite.setTexture(torchFlameTextures[0]); // start with flame frame 1
                newObs.isTorch = true;
                break;
            }

            newObs.sprite.setScale(0.80f, 0.80f);
            newObs.sprite.setPosition(800, rand() % 500);

            obstacles.push_back(newObs);
            spawnClock.restart();
        }

        // Move obstacles + handle torch flicker
        for (auto& obs : obstacles)
        {
            obs.sprite.move(-obs.speed * deltaTime, 0);

            if (obs.isTorch)
            {
                if (obs.flameClock.getElapsedTime().asSeconds() > 0.15f)
                {
                    obs.flameFrame = (obs.flameFrame + 1) % 2;
                    obs.sprite.setTexture(torchFlameTextures[obs.flameFrame]);
                    obs.flameClock.restart();
                }
            }
        }

        // Remove off-screen
        obstacles.erase(
            std::remove_if(obstacles.begin(), obstacles.end(),
                [](const Obstacle& o) { return o.sprite.getPosition().x < -50; }),
            obstacles.end()
        );

        // Collision check
        for (auto& obs : obstacles)
        {
            if (birdSprite.getGlobalBounds().intersects(obs.sprite.getGlobalBounds()))
            {
                std::cout << "Game Over!\n";
                window.close();
            }
        }

        window.clear(sf::Color::Cyan);

        window.draw(birdSprite);
        for (auto& obs : obstacles)
            window.draw(obs.sprite);

        window.display();
    }

    return 0;
}
