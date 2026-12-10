#include "MainMenu.h"

#include <algorithm>
#include <iostream>

namespace {
	struct HoverImageMetrics {
		sf::Vector2f size{ 908.f, 94.f };
		sf::Vector2f textOffset{ 19.f, 24.f };
	};

	HoverImageMetrics InspectHoverImage(const std::string& path) {
		HoverImageMetrics metrics;
		sf::Image img;
		if (!img.loadFromFile(path)) {
			return metrics;
		}

		const sf::Vector2u imgSize = img.getSize();
		if (imgSize.x == 0u || imgSize.y == 0u) {
			return metrics;
		}

		metrics.size = sf::Vector2f(imgSize);

		const sf::Color bg = img.getPixel({ 0u, 0u });
		unsigned int minX = imgSize.x;
		unsigned int minY = imgSize.y;
		bool found = false;

		for (unsigned int y = 0; y < imgSize.y; ++y) {
			for (unsigned int x = 0; x < imgSize.x; ++x) {
				if (img.getPixel({ x, y }) != bg) {
					minX = std::min(minX, x);
					minY = std::min(minY, y);
					found = true;
				}
			}
		}

		if (found) {
			metrics.textOffset = { static_cast<float>(minX), static_cast<float>(minY) };
		}

		return metrics;
	}
}

bool MainMenu::load(const std::string& assetsDir, sf::Vector2f windowSize) {
	bool ok = true;

	if (!m_titleTexture.loadFromFile(assetsDir + "title.png")) {
		std::cerr << "Failed to load: " << assetsDir << "title.png" << std::endl;
		ok = false;
	}
	m_titleTexture.setSmooth(true);
	m_titleSprite.emplace(m_titleTexture);

	struct ButtonSpec {
		MenuAction action;
		const char* normalFile;
		const char* hoverFile;
	};

	const std::array<ButtonSpec, 4> specs = {{
		{ MenuAction::Play,     "btn_play.png",     "btn_play_hover.png" },
		{ MenuAction::Settings, "btn_settings.png", "btn_settings_hover.png" },
		{ MenuAction::Credits,  "btn_credits.png",  "btn_credits_hover.png" },
		{ MenuAction::Exit,     "btn_exit.png",     "btn_exit_hover.png" }
	}};

	const float uiScale = std::min(windowSize.x / 1920.f, windowSize.y / 1080.f);
	const float titleScale = 0.85f * uiScale;
	const float btnScale = 0.85f * uiScale;

	const sf::Vector2f titleSize(m_titleTexture.getSize());
	const float scaledTitleW = titleSize.x * titleScale;
	const float scaledTitleH = titleSize.y * titleScale;

	for (std::size_t i = 0; i < m_buttons.size(); ++i) {
		MenuButton& btn = m_buttons[i];
		btn.action = specs[i].action;

		const std::string normalPath = assetsDir + specs[i].normalFile;
		const std::string hoverPath = assetsDir + specs[i].hoverFile;

		if (!btn.normalTexture.loadFromFile(normalPath)) {
			std::cerr << "Failed to load: " << normalPath << std::endl;
			ok = false;
		}
		btn.normalTexture.setSmooth(true);
		btn.normalSprite.emplace(btn.normalTexture);

		if (!btn.hover.loadHoverPng(hoverPath)) {
			std::cerr << "Failed to load: " << hoverPath << std::endl;
			ok = false;
		}

		const HoverImageMetrics metrics = InspectHoverImage(hoverPath);
		btn.hoverSize = metrics.size;
		btn.textOffset = metrics.textOffset;

		const MenuAction action = btn.action;
		btn.click.setOnClick([this, action]() {
			m_pendingAction = action;
		});
	}

	const float titleToButtonsGap = 90.f * uiScale;
	const float buttonSpacing = 22.f * uiScale;
	const float rowWidth = m_buttons[0].hoverSize.x * btnScale;
	const float rowHeight = m_buttons[0].hoverSize.y * btnScale;

	const float buttonsTotalH =
		static_cast<float>(m_buttons.size()) * rowHeight +
		static_cast<float>(m_buttons.size() - 1) * buttonSpacing;
	const float totalHeight = scaledTitleH + titleToButtonsGap + buttonsTotalH;

	const float topY = (windowSize.y - totalHeight) * 0.45f;

	m_titleSprite->setScale({ titleScale, titleScale });
	m_titleSprite->setPosition({ (windowSize.x - scaledTitleW) * 0.5f, topY });

	const float barX = (windowSize.x - rowWidth) * 0.5f;
	const float firstBtnY = topY + scaledTitleH + titleToButtonsGap;

	for (std::size_t i = 0; i < m_buttons.size(); ++i) {
		MenuButton& btn = m_buttons[i];
		const float barY = firstBtnY + static_cast<float>(i) * (rowHeight + buttonSpacing);
		const sf::Vector2f scaledRowSize(btn.hoverSize.x * btnScale, btn.hoverSize.y * btnScale);

		btn.rowBounds = sf::FloatRect({ barX, barY }, scaledRowSize);
		btn.normalSprite->setScale({ btnScale, btnScale });
		btn.normalSprite->setPosition({
			barX + btn.textOffset.x * btnScale,
			barY + btn.textOffset.y * btnScale
		});
	}

	return ok;
}

MenuAction MainMenu::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
	if (event.is<sf::Event::MouseLeft>()) {
		resetHover();
		return MenuAction::None;
	}

	m_pendingAction = MenuAction::None;
	for (MenuButton& btn : m_buttons) {
		if (btn.click.handleEventBounds(event, btn.rowBounds, window)) {
			break;
		}
	}

	MenuAction triggered = m_pendingAction;
	m_pendingAction = MenuAction::None;
	return triggered;
}

void MainMenu::update(const sf::RenderWindow& window) {
	const sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
	const sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos);

	for (MenuButton& btn : m_buttons) {
		btn.hover.updateBounds(btn.rowBounds, worldPos);
	}
}

void MainMenu::draw(sf::RenderWindow& window) const {
	if (m_titleSprite) {
		window.draw(*m_titleSprite);
	}

	for (const MenuButton& btn : m_buttons) {
		if (btn.hover.isHovered() && btn.hover.hasHoverPng()) {
			btn.hover.drawOverlay(window);
		}
		else if (btn.normalSprite) {
			window.draw(*btn.normalSprite);
		}
	}
}

void MainMenu::resetHover() {
	for (MenuButton& btn : m_buttons) {
		btn.hover.reset();
	}
}
