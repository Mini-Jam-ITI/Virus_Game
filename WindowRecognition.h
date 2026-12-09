#pragma once
#include <SFML/Graphics.hpp>
#include <vector>

sf::RenderWindow* GetCurrentWindow(std::vector<sf::RenderWindow>& windows, sf::Vector2f playerPos);
void SetLockedWindow(sf::RenderWindow* window);