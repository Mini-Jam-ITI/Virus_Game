//
//  Window.cpp
//  SFML_FirstProject
//
//  Created by Marina Magdy on 09/12/2026.
//



#include "Window.h"
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <stdexcept>

std::vector<sf::RenderWindow> createRandomWindows(
    std::size_t count,
    const std::vector<std::string>& texts,
                                                  
    const sf::RenderWindow& parent,
    sf::Vector2u windowSize)
{
    if (texts.size() != count)
        throw std::invalid_argument("texts.size() must equal count");

    static bool seeded = false;
    if (!seeded) {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
        seeded = true;
    }

    std::vector<sf::RenderWindow> windows;
    windows.reserve(count);

    // Parent's screen position + client size = the "allowed area" for children.
    const sf::Vector2i origin = parent.getPosition();   // screen coords
    const sf::Vector2u area   = parent.getSize();       // client size

    const int maxX = std::max(0, static_cast<int>(area.x) - static_cast<int>(windowSize.x));
    const int maxY = std::max(0, static_cast<int>(area.y) - static_cast<int>(windowSize.y));

    for (std::size_t i = 0; i < count; ++i) {
        const int offX = (maxX > 0) ? (std::rand() % (maxX + 1)) : 0;
        const int offY = (maxY > 0) ? (std::rand() % (maxY + 1)) : 0;

        windows.emplace_back(
            sf::VideoMode(windowSize),
            texts[i],
            sf::Style::Titlebar | sf::Style::Close);

        // Screen position = parent's screen position + random offset inside it
        windows.back().setPosition({origin.x + offX, origin.y + offY});
    }

    return windows;
}

