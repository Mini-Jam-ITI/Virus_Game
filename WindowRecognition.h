#pragma once
#include <SFML/Graphics.hpp>
#include <vector>

sf::RenderWindow* GetCurrentWindow(std::vector<sf::RenderWindow>& windows, sf::Vector2f playerPos);
void SetLockedWindow(sf::RenderWindow* window);
void SetWindowOwner(sf::RenderWindow& popup, sf::RenderWindow& owner);
void HideConsoleWindow();
void BringWindowToFront(sf::RenderWindow& window);