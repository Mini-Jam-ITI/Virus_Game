#include <SFML/Graphics.hpp>
#include <iostream>
#include <algorithm>
#include "Intro.h"

int main() {
    sf::RenderWindow mainWindow(
        sf::VideoMode::getDesktopMode(),
        "Virus Game - Intro",
        sf::Style::None
    );
    mainWindow.setPosition({ 0, 0 });
    mainWindow.setFramerateLimit(60);

    sf::Vector2f mainSize(mainWindow.getSize());

    Intro intro;
    if (!intro.load("/Users/marinamagdy/Downloads/", mainSize)) {
        std::cerr << "Failed to load /Users/marinamagdy/Downloads/Warning.png\n";
    }

    sf::Clock clock;

    while (mainWindow.isOpen()) {
        while (const auto event = mainWindow.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                mainWindow.close();
            }
            else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                if (keyPressed->code == sf::Keyboard::Key::Escape) {
                    mainWindow.close();
                }
            }
        }

        float dt = std::min(clock.restart().asSeconds(), 0.05f);
        intro.update(dt);

        mainWindow.clear(sf::Color(30, 80, 180)); // blue bg
        intro.draw(mainWindow);
        mainWindow.display();
    }

    return 0;
}
