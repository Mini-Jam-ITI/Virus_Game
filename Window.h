//
//  Window.h
//  SFML_FirstProject
//
//  Created by Marina Magdy on 09/12/2026.
//
#pragma once
#include <SFML/Graphics.hpp>

#include <algorithm>
#include <optional>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
std::vector<sf::RenderWindow> createRandomWindows(
    std::size_t count,
    const std::vector<std::string>& texts,
    sf::Vector2u windowSize = {500u, 500u});
