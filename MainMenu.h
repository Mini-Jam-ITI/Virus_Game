#pragma once

#include <SFML/Graphics.hpp>
#include <array>
#include <optional>
#include <string>

#include "ClickDetector.hpp"
#include "HoverDetector.hpp"

enum class MenuAction {
	None,
	Play,
	Settings,
	Credits,
	Exit
};

class MainMenu {
public:
	MainMenu() = default;
	MainMenu(const MainMenu&) = delete;
	MainMenu& operator=(const MainMenu&) = delete;
	MainMenu(MainMenu&&) = delete;
	MainMenu& operator=(MainMenu&&) = delete;

	bool load(const std::string& assetsDir, sf::Vector2f windowSize);
	MenuAction handleEvent(const sf::Event& event, const sf::RenderWindow& window);
	void update(const sf::RenderWindow& window);
	void draw(sf::RenderWindow& window) const;
	void resetHover();

private:
	struct MenuButton {
		MenuAction action = MenuAction::None;
		sf::Texture normalTexture;
		std::optional<sf::Sprite> normalSprite;
		HoverDetector hover;
		ClickDetector click{ sf::Mouse::Button::Left };
		sf::FloatRect rowBounds{};
		sf::Vector2f textOffset{ 19.f, 24.f };
		sf::Vector2f hoverSize{ 908.f, 94.f };
	};

	sf::Texture m_titleTexture;
	std::optional<sf::Sprite> m_titleSprite;
	std::array<MenuButton, 4> m_buttons;
	MenuAction m_pendingAction = MenuAction::None;
};
