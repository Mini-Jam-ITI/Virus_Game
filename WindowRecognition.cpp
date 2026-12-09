// Youstina Mitsho
#include "WindowRecognition.h"
#include <SFML/Graphics.hpp>

sf::RenderWindow* GetCurrentWindow(std::vector<sf::RenderWindow>& windows, sf::Vector2f playerPos) {
    for (sf::RenderWindow& window : windows) {
        if (!window.isOpen()) continue;

        sf::FloatRect bounds(
            sf::Vector2f(window.getPosition()),
            sf::Vector2f(window.getSize())
        );

        if (bounds.contains(playerPos)) {
            return &window;
        }
    }
    return nullptr;
}