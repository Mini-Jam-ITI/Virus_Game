// Youstina Mitsho
#include "WindowRecognition.h"
#include <SFML/Graphics.hpp>

void CreateWindow() {
    sf::RenderWindow window(sf::VideoMode({ 800, 600 }), "SFML Window");
    window.setFramerateLimit(60);

    while (window.isOpen()) {
        while (const auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
        }

        window.clear(sf::Color(30, 30, 30));
        // Render your shapes here
        window.display();
    }
}

sf::RenderWindow* GetCurrentWindow(const std::vector<sf::RenderWindow*>& windows, sf::Vector2f playerPos) {
    for (sf::RenderWindow* window : windows) {
        if (!window || !window->isOpen()) {
            continue;
        }

        sf::FloatRect bounds(
            sf::Vector2f(window->getPosition()),
            sf::Vector2f(window->getSize())
        );

        if (bounds.contains(playerPos)) {
            return window;
        }
    }

    return nullptr;
}