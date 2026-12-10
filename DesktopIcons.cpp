#include "DesktopIcons.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>

namespace {
	struct AlphaBounds {
		sf::Vector2u offset{};
		sf::Vector2u size{};
		bool found = false;
	};

	AlphaBounds FindAlphaBounds(const sf::Image& image, std::uint8_t threshold) {
		AlphaBounds result;
		const sf::Vector2u imageSize = image.getSize();
		if (imageSize.x == 0u || imageSize.y == 0u) {
			return result;
		}

		unsigned int minX = imageSize.x;
		unsigned int minY = imageSize.y;
		unsigned int maxX = 0u;
		unsigned int maxY = 0u;

		for (unsigned int y = 0u; y < imageSize.y; ++y) {
			for (unsigned int x = 0u; x < imageSize.x; ++x) {
				if (image.getPixel({ x, y }).a > threshold) {
					minX = std::min(minX, x);
					minY = std::min(minY, y);
					maxX = std::max(maxX, x);
					maxY = std::max(maxY, y);
					result.found = true;
				}
			}
		}

		if (result.found) {
			result.offset = { minX, minY };
			result.size = { maxX - minX + 1u, maxY - minY + 1u };
		}

		return result;
	}

	struct IconSpec {
		const char* normalFile;
		const char* hoverFile;
		float x = 0.f;
		int row = 0;
		bool centerHorizontally = true;
		DesktopIcons::Action action = DesktopIcons::Action::None;
	};
}

bool DesktopIcons::load(const std::string& assetDir, sf::Vector2f screenSize) {
	bool ok = true;

	// The reference uses ~80px tall icons on a 1080p desktop.  Scale all
	// spacing from the screen height so higher-resolution desktops match it.
	const float uiScale = (screenSize.y > 0.f) ? (screenSize.y / 1080.f) : 1.f;
	const float iconHeight = 80.f * uiScale;
	const float topMargin = 20.f * uiScale;
	const float rowStep = 100.f * uiScale;
	const float leftColumnCenter = 92.5f * uiScale;
	const float rightColumnLeft = 148.f * uiScale;

	const std::array<IconSpec, 6> specs = { {
		{ "THIS PC.png",       "THIS PC02.png",       leftColumnCenter, 0, true,  DesktopIcons::Action::OpenThisPc },
		{ "ITI.png",           "ITI02.png",           rightColumnLeft,  0, false, DesktopIcons::Action::OpenIti },
		{ "RECYCLE BIN.png",   "RECYCLE BIN02.png",   leftColumnCenter, 1, true,  DesktopIcons::Action::None },
		{ "TOR.png",           "TOR02.png",           leftColumnCenter, 2, true,  DesktopIcons::Action::None },
		{ "MAYA 2024.png",     "MAYA 2024 02_.png",   leftColumnCenter, 3, true,  DesktopIcons::Action::None },
		{ "UNREAL ENGINE.png", "UNREAL ENGINE02.png", leftColumnCenter, 4, true,  DesktopIcons::Action::None }
	} };

	for (std::size_t i = 0; i < m_icons.size(); ++i) {
		Icon& icon = m_icons[i];
		const IconSpec& spec = specs[i];

		const std::string normalPath = assetDir + spec.normalFile;
		if (!icon.normalTexture.loadFromFile(normalPath)) {
			std::cerr << "Failed to load desktop icon: " << normalPath << std::endl;
			ok = false;
			continue;
		}
		icon.normalTexture.setSmooth(true);

		sf::Image normalImage;
		if (normalImage.loadFromFile(normalPath)) {
			const AlphaBounds normalBounds = FindAlphaBounds(normalImage, 10u);
			if (normalBounds.found) {
				icon.normalContentOffset = sf::Vector2f(normalBounds.offset);
			}
		}

		const std::string hoverPath = assetDir + spec.hoverFile;
		sf::Image hoverImage;
		if (!hoverImage.loadFromFile(hoverPath) || !icon.hoverTexture.loadFromImage(hoverImage)) {
			std::cerr << "Failed to load desktop icon hover: " << hoverPath << std::endl;
			ok = false;
		}
		else {
			icon.hoverTexture.setSmooth(true);
			const AlphaBounds hoverBounds = FindAlphaBounds(hoverImage, 200u);
			if (hoverBounds.found) {
				icon.hoverContentOffset = sf::Vector2f(hoverBounds.offset);
			}
		}

		const sf::Vector2f textureSize(icon.normalTexture.getSize());
		if (textureSize.y > 0.f) {
			icon.scale = iconHeight / textureSize.y;
		}
		icon.size = textureSize * icon.scale;

		icon.position.y = topMargin + static_cast<float>(spec.row) * rowStep;
		if (spec.centerHorizontally) {
			icon.position.x = spec.x - icon.size.x * 0.5f;
		}
		else {
			icon.position.x = spec.x;
		}

		icon.bounds = sf::FloatRect(icon.position, icon.size);
		icon.action = spec.action;
	}

	return ok;
}

void DesktopIcons::update(const sf::RenderWindow& window) {
	const sf::Vector2f mouseWorld = window.mapPixelToCoords(sf::Mouse::getPosition(window));

	for (Icon& icon : m_icons) {
		icon.hovered = icon.normalTexture.getSize().x > 0u && icon.bounds.contains(mouseWorld);
	}
}

DesktopIcons::Action DesktopIcons::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
	if (event.is<sf::Event::MouseLeft>()) {
		resetHovers();
		return Action::None;
	}

	const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>();
	if (!pressed || pressed->button != sf::Mouse::Button::Left) {
		return Action::None;
	}

	const sf::Vector2f mouseWorld = window.mapPixelToCoords(pressed->position);
	for (Icon& icon : m_icons) {
		if (icon.action == Action::None || icon.normalTexture.getSize().x == 0u) {
			continue;
		}
		if (icon.bounds.contains(mouseWorld)) {
			return icon.action;
		}
	}

	return Action::None;
}

void DesktopIcons::draw(sf::RenderTarget& target) const {
	// Draw every normal icon first, then the hovered variant so an outline
	// from one icon is never covered by its neighbour.
	for (const Icon& icon : m_icons) {
		if (icon.hovered || icon.normalTexture.getSize().x == 0u) {
			continue;
		}

		sf::Sprite sprite(icon.normalTexture);
		sprite.setScale({ icon.scale, icon.scale });
		sprite.setPosition(icon.position);
		target.draw(sprite);
	}

	for (const Icon& icon : m_icons) {
		if (!icon.hovered || icon.normalTexture.getSize().x == 0u) {
			continue;
		}

		if (icon.hoverTexture.getSize().x == 0u) {
			sf::Sprite sprite(icon.normalTexture);
			sprite.setScale({ icon.scale, icon.scale });
			sprite.setPosition(icon.position);
			target.draw(sprite);
			continue;
		}

		// The 02 hover PNGs have a transparent canvas around the actual
		// artwork.  Align the opaque artwork with the normal icon's pixels.
		const sf::Vector2f alignment =
			(icon.normalContentOffset - icon.hoverContentOffset) * icon.scale;

		sf::Sprite sprite(icon.hoverTexture);
		sprite.setScale({ icon.scale, icon.scale });
		sprite.setPosition(icon.position + alignment);
		target.draw(sprite);
	}
}

void DesktopIcons::resetHovers() {
	for (Icon& icon : m_icons) {
		icon.hovered = false;
	}
}
