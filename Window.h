//
//  Window.h
//  SFML_FirstProject
//
//  Created by Marina Magdy on 09/12/2026.
//

#pragma once

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <string>
#include <vector>


std::vector<sf::RenderWindow> createRandomWindows(
    std::size_t count,
    const std::vector<std::string>& texts,
    const sf::RenderWindow& parent,
    sf::Vector2u windowSize = {400u, 300u});  

