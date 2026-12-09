#pragma once
#include <SFML/Graphics.hpp>
#include <vector>

void CreateWindow();
sf::RenderWindow* GetCurrentWindow(const std::vector<sf::RenderWindow*>& windows, sf::Vector2f playerPos);