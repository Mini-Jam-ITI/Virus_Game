//
//  Window.cpp
//  SFML_FirstProject
//
//  Created by Marina Magdy on 09/12/2026.
//



#include "Window.h"
std::vector<sf::RenderWindow> createRandomWindows(
    std::size_t count,
    const std::vector<std::string>& texts,
    sf::Vector2u windowSize)
{
    if (texts.size() != count)
        throw std::invalid_argument("texts.size() must equal count");

    std::vector<sf::RenderWindow> windows;
    windows.reserve(count);

    std::mt19937 rng(std::random_device{}());

    const sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;

    const int maxX = std::max(
        0,
        static_cast<int>(desktop.x) - static_cast<int>(windowSize.x));

    const int maxY = std::max(
        0,
        static_cast<int>(desktop.y) - static_cast<int>(windowSize.y));

    std::uniform_int_distribution<int> randomX(0, maxX);
    std::uniform_int_distribution<int> randomY(0, maxY);

    for (std::size_t i = 0; i < count; ++i)
    {
        windows.emplace_back(sf::VideoMode(windowSize), texts[i], sf::Style::Titlebar | sf::Style::Close);

        if (i == 0)
        {
            windows.back().setPosition({0, 0});
        }
        else
        {
            windows.back().setPosition({randomX(rng), randomY(rng)});
        }
    }

    return windows;
}
