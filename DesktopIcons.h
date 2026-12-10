#pragma once

#include <SFML/Graphics.hpp>
#include <array>
#include <string>

// The 6 clickable-looking icons that sit on the desktop wallpaper.
// Layout mirrors Art/Icons/ref.jpeg:
//   [THIS PC] [ITI]
//   [RECYCLE BIN]
//   [TOR]
//   [MAYA 2024]
//   [UNREAL ENGINE]
class DesktopIcons {
public:
	enum class Action {
		None,
		OpenThisPc,
		OpenIti
	};

	bool load(const std::string& assetDir, sf::Vector2f screenSize);

	void update(const sf::RenderWindow& window);
	Action handleEvent(const sf::Event& event, const sf::RenderWindow& window);
	void draw(sf::RenderTarget& target) const;
	void resetHovers();

private:
	struct Icon {
		sf::Texture normalTexture;
		sf::Texture hoverTexture;
		sf::Vector2f position{};
		sf::Vector2f size{};
		sf::Vector2f normalContentOffset{};
		sf::Vector2f hoverContentOffset{};
		sf::FloatRect bounds{};
		float scale = 1.f;
		bool hovered = false;
		Action action = Action::None;
	};

	std::array<Icon, 6> m_icons;
};
