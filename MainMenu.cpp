#include "MainMenu.h"
#include "WindowRecognition.h"
#include "CustomCursor.hpp"

#include <algorithm>
#include <iostream>

namespace {
	// Adjust these paths to match your exact filenames
	constexpr const char* DESKTOP_BG_PATH = "Art/menu_assets/desktop.png";
	constexpr const char* SHIELD_ICON_PATH = "Art/menu_assets/sheild.png";
	constexpr const char* ARROW_ICON_PATH = "Art/menu_assets/arrow.png";
	constexpr const char* TERMINAL_BG_PATH = "Art/menu_assets/mainmenu panel.png";

	// Taskbar icon placement in 1920x1080 reference coordinates (just left of "ENG")
	constexpr float TASKBAR_HEIGHT_1080 = 62.f;   // Matches the yellow taskbar height
	constexpr float ENG_LEFT_X_1080 = 1530.f; // Just to the left of "ENG"
	constexpr float TRAY_ICON_SIZE_1080 = 30.f;   // Matches the other tray icons
	constexpr float TRAY_ICON_GAP_1080 = 16.f;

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

bool MainMenu::load(const std::string& assetsDir, sf::Vector2f desktopSize) {
	bool ok = true;

	// 1. Desktop background + taskbar tray icons
	if (!m_desktopTexture.loadFromFile(DESKTOP_BG_PATH)) {
		std::cerr << "Failed to load: " << DESKTOP_BG_PATH << std::endl;
		ok = false;
	}
	m_desktopTexture.setSmooth(true);
	m_desktopSprite.emplace(m_desktopTexture);

	if (!m_shieldTexture.loadFromFile(SHIELD_ICON_PATH)) {
		std::cerr << "Failed to load: " << SHIELD_ICON_PATH << std::endl;
		ok = false;
	}
	m_shieldTexture.setSmooth(true);
	m_shieldSprite.emplace(m_shieldTexture);

	if (!m_arrowTexture.loadFromFile(ARROW_ICON_PATH)) {
		std::cerr << "Failed to load: " << ARROW_ICON_PATH << std::endl;
		ok = false;
	}
	m_arrowTexture.setSmooth(true);
	m_arrowSprite.emplace(m_arrowTexture);

	// 2. Terminal background (determines the terminal window size)
	if (!m_terminalBgTexture.loadFromFile(TERMINAL_BG_PATH)) {
		std::cerr << "Failed to load: " << TERMINAL_BG_PATH << std::endl;
		ok = false;
	}
	m_terminalBgTexture.setSmooth(true);
	m_terminalBgSprite.emplace(m_terminalBgTexture);

	const sf::Vector2u bgSize = m_terminalBgTexture.getSize();
	if (bgSize.x > 0u && bgSize.y > 0u) {
		// Fit inside desktop if the PNG is larger than the screen
		const float maxW = desktopSize.x * 0.9f;
		const float maxH = desktopSize.y * 0.9f;
		const float fitScale = std::min({ 1.f, maxW / static_cast<float>(bgSize.x), maxH / static_cast<float>(bgSize.y) });
		m_terminalSize = {
			static_cast<unsigned int>(bgSize.x * fitScale),
			static_cast<unsigned int>(bgSize.y * fitScale)
		};
	}

	// 3. Title + buttons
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

	const std::array<ButtonSpec, 4> specs = { {
		{ MenuAction::Play,     "btn_play.png",     "btn_play_hover.png" },
		{ MenuAction::Settings, "btn_settings.png", "btn_settings_hover.png" },
		{ MenuAction::Credits,  "btn_credits.png",  "btn_credits_hover.png" },
		{ MenuAction::Exit,     "btn_exit.png",     "btn_exit_hover.png" }
	} };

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
		btn.click.setOnClick([this, i, action]() {
			m_selectedIndex = i;
			m_pendingAction = action;
			});
	}

	// 4. Settings page (same-sized panel art) + sound icon layers
	if (!m_settingsBgTexture.loadFromFile(assetsDir + "settings panel.png")) {
		std::cerr << "Failed to load: " << assetsDir << "settings panel.png" << std::endl;
		ok = false;
		m_settingsBgSprite.emplace(m_terminalBgTexture); // fall back to the main panel
	}
	else {
		m_settingsBgTexture.setSmooth(true);
		m_settingsBgSprite.emplace(m_settingsBgTexture);
	}

	const std::array<const char*, 5> soundFiles = { "mute.png", "sound1.png", "2.png", "3.png", "4.png" };
	for (std::size_t i = 0; i < m_soundTextures.size(); ++i) {
		const std::string path = assetsDir + soundFiles[i];
		if (!m_soundTextures[i].loadFromFile(path)) {
			std::cerr << "Failed to load: " << path << std::endl;
			ok = false;
		}
		m_soundTextures[i].setSmooth(true);
		m_soundSprites[i].emplace(m_soundTextures[i]);
	}

	// 5. Credits page art (filename case/ext varies, like the old loader in Source.cpp)
	bool creditsLoaded = false;
	for (const char* ext : { ".jpeg", ".jpg", ".png", ".JPEG", ".JPG", ".PNG" }) {
		if (m_creditsTexture.loadFromFile(assetsDir + "CREDITS" + ext)) {
			creditsLoaded = true;
			break;
		}
	}
	if (!creditsLoaded) {
		std::cerr << "Failed to load: " << assetsDir << "CREDITS.*" << std::endl;
		ok = false;
	}
	m_creditsTexture.setSmooth(true);
	m_creditsSprite.emplace(m_creditsTexture);

	layoutDesktopUI(desktopSize);
	layoutTerminalUI(sf::Vector2f(m_terminalSize));

	m_selectedIndex = 0;
	syncSelectionToHover();

	return ok;
}

void MainMenu::layoutDesktopUI(sf::Vector2f desktopSize) {
	if (m_desktopSprite && m_desktopTexture.getSize().x > 0u && m_desktopTexture.getSize().y > 0u) {
		const sf::Vector2f texSize(m_desktopTexture.getSize());
		m_desktopSprite->setScale({ desktopSize.x / texSize.x, desktopSize.y / texSize.y });
		m_desktopSprite->setPosition({ 0.f, 0.f });
	}

	const float sx = desktopSize.x / 1920.f;
	const float sy = desktopSize.y / 1080.f;
	const float iconTargetH = TRAY_ICON_SIZE_1080 * sy;
	const float taskbarTopY = desktopSize.y - TASKBAR_HEIGHT_1080 * sy;
	const float iconY = taskbarTopY + (TASKBAR_HEIGHT_1080 * sy - iconTargetH) * 0.5f;
	const float gap = TRAY_ICON_GAP_1080 * sx;

	float rightEdgeX = ENG_LEFT_X_1080 * sx;

	auto placeTrayIcon = [&](std::optional<sf::Sprite>& sprite, const sf::Texture& tex) {
		if (!sprite || tex.getSize().x == 0u || tex.getSize().y == 0u) return;
		const sf::Vector2f tSize(tex.getSize());
		const float scale = iconTargetH / tSize.y;
		const float drawW = tSize.x * scale;
		rightEdgeX -= drawW;
		sprite->setScale({ scale, scale });
		sprite->setPosition({ rightEdgeX, iconY });
		rightEdgeX -= gap;
		};

	// Right-to-left next to ENG: [arrow] [shield] [ENG]
	placeTrayIcon(m_shieldSprite, m_shieldTexture);
	placeTrayIcon(m_arrowSprite, m_arrowTexture);
}

void MainMenu::layoutTerminalUI(sf::Vector2f terminalSize) {
	if (m_terminalBgSprite && m_terminalBgTexture.getSize().x > 0u && m_terminalBgTexture.getSize().y > 0u) {
		const sf::Vector2f bgSize(m_terminalBgTexture.getSize());
		m_terminalBgSprite->setScale({ terminalSize.x / bgSize.x, terminalSize.y / bgSize.y });
		m_terminalBgSprite->setPosition({ 0.f, 0.f });
	}

	const sf::Vector2f titleSize(m_titleTexture.getSize());
	const float baseRowW = m_buttons[0].hoverSize.x;
	const float baseRowH = m_buttons[0].hoverSize.y;
	const float baseGap = 70.f;
	const float baseSpacing = 22.f;

	const float baseTotalW = std::max(titleSize.x, baseRowW);
	const float baseTotalH =
		titleSize.y + baseGap +
		static_cast<float>(m_buttons.size()) * baseRowH +
		static_cast<float>(m_buttons.size() - 1) * baseSpacing;

	// Auto-fit title & buttons cleanly inside the terminal window
	const float contentScale = std::min(
		(terminalSize.x * 0.80f) / std::max(1.f, baseTotalW),
		(terminalSize.y * 0.72f) / std::max(1.f, baseTotalH)
	);

	const float scaledTitleW = titleSize.x * contentScale;
	const float scaledTitleH = titleSize.y * contentScale;
	const float titleToButtonsGap = baseGap * contentScale;
	const float buttonSpacing = baseSpacing * contentScale;
	const float rowWidth = baseRowW * contentScale;
	const float rowHeight = baseRowH * contentScale;

	const float totalHeight =
		scaledTitleH + titleToButtonsGap +
		static_cast<float>(m_buttons.size()) * rowHeight +
		static_cast<float>(m_buttons.size() - 1) * buttonSpacing;

	// Slight downward bias to stay clear of any terminal header bar at the top
	const float topY = (terminalSize.y - totalHeight) * 0.75f;

	m_titleSprite->setScale({ contentScale, contentScale });
	m_titleSprite->setPosition({ (terminalSize.x - scaledTitleW) * 0.5f, topY });

	const float barX = (terminalSize.x - rowWidth) * 0.5f;
	const float firstBtnY = topY + scaledTitleH + titleToButtonsGap;

	for (std::size_t i = 0; i < m_buttons.size(); ++i) {
		MenuButton& btn = m_buttons[i];
		const float barY = firstBtnY + static_cast<float>(i) * (rowHeight + buttonSpacing);
		const sf::Vector2f scaledRowSize(btn.hoverSize.x * contentScale, btn.hoverSize.y * contentScale);

		btn.rowBounds = sf::FloatRect({ barX, barY }, scaledRowSize);
		btn.normalSprite->setScale({ contentScale, contentScale });
		btn.normalSprite->setPosition({
			barX + btn.textOffset.x * contentScale,
			barY + btn.textOffset.y * contentScale
			});
	}

	// --- Settings & Credits pages: laid out in the same terminal window ---
	if (m_settingsBgSprite && m_settingsBgSprite->getTexture().getSize().x > 0u) {
		const sf::Vector2f bgSize(m_settingsBgSprite->getTexture().getSize());
		m_settingsBgSprite->setScale({ terminalSize.x / bgSize.x, terminalSize.y / bgSize.y });
		m_settingsBgSprite->setPosition({ 0.f, 0.f });
	}

	// Credits art goes below the panel's titlebar (top ~61/751 of the panel art),
	// fitted with its aspect preserved so it keeps the main menu's perspective.
	if (m_creditsSprite && m_creditsTexture.getSize().x > 0u && m_creditsTexture.getSize().y > 0u) {
		const sf::Vector2f texSize(m_creditsTexture.getSize());
		const float titlebarH = terminalSize.y * (61.f / 751.f);
		const float availW = terminalSize.x * 0.92f;
		const float availH = (terminalSize.y - titlebarH) * 0.92f;
		const float scale = std::min(availW / texSize.x, availH / texSize.y);
		m_creditsSprite->setScale({ scale, scale });
		m_creditsSprite->setPosition({
			(terminalSize.x - texSize.x * scale) * 0.5f,
			titlebarH + ((terminalSize.y - titlebarH) - texSize.y * scale) * 0.5f
			});
	}

	// Sound icon (speaker + arcs, or mute), centered in the window and scaled
	// to fit it the same way the title/buttons are.
	const float rawArcGap = 6.f;
	float rawTotalW = 0.f;
	float rawMaxH = 0.f;
	for (std::size_t i = 1; i < m_soundTextures.size(); ++i) {
		const sf::Vector2u sz = m_soundTextures[i].getSize();
		rawTotalW += static_cast<float>(sz.x) + (i > 1 ? rawArcGap : 0.f);
		rawMaxH = std::max(rawMaxH, static_cast<float>(sz.y));
	}
	if (!m_soundSprites[0] || m_soundTextures[0].getSize().y == 0u) {
		rawMaxH = std::max(rawMaxH, static_cast<float>(m_soundTextures[1].getSize().y));
	}
	else {
		rawMaxH = std::max(rawMaxH, static_cast<float>(m_soundTextures[0].getSize().y));
	}

	if (rawTotalW > 0.f && rawMaxH > 0.f) {
		const float s = std::min(
			(terminalSize.x * 0.65f) / rawTotalW,
			(terminalSize.y * 0.55f) / rawMaxH);
		const float gap = rawArcGap * s;
		const sf::Vector2f center = terminalSize * 0.5f;
		float x = center.x - rawTotalW * s * 0.5f;

		auto placeLayer = [&](std::size_t i, float layerX) {
			if (!m_soundSprites[i] || m_soundTextures[i].getSize().x == 0u) return;
			const sf::Vector2f sz = sf::Vector2f(m_soundTextures[i].getSize()) * s;
			m_soundSprites[i]->setScale({ s, s });
			m_soundSprites[i]->setPosition({ layerX, center.y - sz.y * 0.5f });
		};

		placeLayer(1, x); // speaker
		placeLayer(0, x); // mute sits where the speaker is
		float cursorX = x + static_cast<float>(m_soundTextures[1].getSize().x) * s;
		for (std::size_t i = 2; i < m_soundSprites.size(); ++i) {
			cursorX += gap;
			placeLayer(i, cursorX);
			cursorX += static_cast<float>(m_soundTextures[i].getSize().x) * s;
		}

		m_soundClickArea = {
			{ x, center.y - rawMaxH * s * 0.5f },
			{ rawTotalW * s, rawMaxH * s }
		};
	}
}

void MainMenu::showPage(Page page) {
	m_page = page;
	resetHover();
	m_selectedIndex = 0;
	m_lastMousePos = { -1, -1 };
	syncSelectionToHover();
	if (m_terminalWindow.isOpen()) {
		m_terminalWindow.requestFocus();
	}
}

void MainMenu::openTerminalWindow(sf::RenderWindow& mainWindow) {
	if (m_terminalWindow.isOpen()) {
		m_terminalWindow.requestFocus();
		return;
	}

	// Swap to sf::Style::None if terminal_bg.png already includes its own titlebar
	m_terminalWindow.create(
		sf::VideoMode(m_terminalSize),
		"Terminal",
		sf::Style::Titlebar | sf::Style::Close
	);
	m_terminalWindow.setFramerateLimit(60);

	if (m_customCursor) {
		m_customCursor->hideSystemCursor(m_terminalWindow);
	}

	const sf::Vector2u desktop = mainWindow.getSize();
	const int posX = std::max(0, static_cast<int>(desktop.x - m_terminalSize.x) / 2);
	const int posY = std::max(0, static_cast<int>(desktop.y - m_terminalSize.y) / 2);
	m_terminalWindow.setPosition({ posX, posY });

	SetWindowOwner(m_terminalWindow, mainWindow);
	m_terminalWindow.requestFocus();

	m_selectedIndex = 0;
	m_lastMousePos = { -1, -1 };
	syncSelectionToHover();
}

void MainMenu::closeTerminalWindow() {
	if (m_terminalWindow.isOpen()) {
		m_terminalWindow.close();
	}
	m_page = Page::Main; // next time the window opens it shows the main menu
	resetHover();
}

MenuAction MainMenu::handleNavigationKey(sf::Keyboard::Key key) {
	if (m_page != Page::Main) return MenuAction::None; // hidden buttons stay inert on sub-pages
	const std::size_t count = m_buttons.size();
	if (key == sf::Keyboard::Key::W || key == sf::Keyboard::Key::Up ||
		key == sf::Keyboard::Key::A || key == sf::Keyboard::Key::Left)
	{
		m_selectedIndex = (m_selectedIndex + count - 1) % count;
		syncSelectionToHover();
		return MenuAction::None;
	}
	if (key == sf::Keyboard::Key::S || key == sf::Keyboard::Key::Down ||
		key == sf::Keyboard::Key::D || key == sf::Keyboard::Key::Right)
	{
		m_selectedIndex = (m_selectedIndex + 1) % count;
		syncSelectionToHover();
		return MenuAction::None;
	}
	if (key == sf::Keyboard::Key::Enter) {
		return m_buttons[m_selectedIndex].action;
	}
	return MenuAction::None;
}

MenuAction MainMenu::handleDesktopEvent(const sf::Event& event) {
	if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>()) {
		return handleNavigationKey(keyPressed->code);
	}
	return MenuAction::None;
}

MenuAction MainMenu::pollTerminalEvents(sf::Keyboard::Key* outUnhandledKey) {
	if (!m_terminalWindow.isOpen()) {
		return MenuAction::None;
	}

	MenuAction triggered = MenuAction::None;
	while (const auto event = m_terminalWindow.pollEvent()) {
		if (event->is<sf::Event::Closed>()) {
			if (m_page != Page::Main) {
				// Sub-pages have no window of their own to close: X goes back
				// to the main page, exactly like Escape.
				showPage(Page::Main);
				continue;
			}
			m_terminalWindow.close();
			return MenuAction::Exit;
		}

		if (m_page != Page::Main) {
			if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
				if (keyPressed->code == sf::Keyboard::Key::Escape) {
					showPage(Page::Main);
				}
				else if (m_page == Page::Settings && outUnhandledKey != nullptr) {
					*outUnhandledKey = keyPressed->code; // keep debug shortcuts working, as before
				}
				// Credits swallows other keys (it previously blocked shortcuts too)
				continue;
			}
			if (m_page == Page::Settings) {
				if (const auto* pressed = event->getIf<sf::Event::MouseButtonPressed>();
					pressed && pressed->button == sf::Mouse::Button::Left &&
					m_soundClickArea.contains(m_terminalWindow.mapPixelToCoords(pressed->position)) &&
					m_onSoundIconClicked) {
					m_onSoundIconClicked();
				}
			}
			continue;
		}

		if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
			MenuAction navAction = handleNavigationKey(keyPressed->code);
			if (navAction != MenuAction::None) {
				triggered = navAction;
			}
			else if (outUnhandledKey != nullptr) {
				*outUnhandledKey = keyPressed->code;
			}
		}

		m_pendingAction = MenuAction::None;
		for (MenuButton& btn : m_buttons) {
			if (btn.click.handleEventBounds(*event, btn.rowBounds, m_terminalWindow)) {
				break;
			}
		}
		if (m_pendingAction != MenuAction::None) {
			triggered = m_pendingAction;
			m_pendingAction = MenuAction::None;
		}
	}

	return triggered;
}

void MainMenu::update() {
	if (!m_terminalWindow.isOpen() || m_page != Page::Main) return;

	// Only let mouse override keyboard selection when the cursor actually moves
	const sf::Vector2i pixelPos = sf::Mouse::getPosition(m_terminalWindow);
	if (pixelPos != m_lastMousePos) {
		m_lastMousePos = pixelPos;
		const sf::Vector2f worldPos = m_terminalWindow.mapPixelToCoords(pixelPos);

		for (std::size_t i = 0; i < m_buttons.size(); ++i) {
			if (m_buttons[i].rowBounds.contains(worldPos)) {
				m_selectedIndex = i;
				break;
			}
		}
	}

	syncSelectionToHover();
}

void MainMenu::syncSelectionToHover() {
	for (std::size_t i = 0; i < m_buttons.size(); ++i) {
		if (i == m_selectedIndex) {
			const sf::Vector2f center =
				m_buttons[i].rowBounds.position + m_buttons[i].rowBounds.size * 0.5f;
			m_buttons[i].hover.updateBounds(m_buttons[i].rowBounds, center);
		}
		else {
			m_buttons[i].hover.reset();
		}
	}
}

void MainMenu::drawDesktop(sf::RenderWindow& mainWindow) const {
	if (m_desktopSprite) {
		mainWindow.draw(*m_desktopSprite);
	}
	if (m_arrowSprite) {
		mainWindow.draw(*m_arrowSprite);
	}
	if (m_shieldSprite) {
		mainWindow.draw(*m_shieldSprite);
	}
}

void MainMenu::drawTerminal() {
	if (!m_terminalWindow.isOpen()) return;

	m_terminalWindow.clear(sf::Color::Black);

	// Same window frame/background on every page; only the contents change.
	if (m_page == Page::Settings && m_settingsBgSprite) {
		m_terminalWindow.draw(*m_settingsBgSprite);
	}
	else if (m_terminalBgSprite) {
		m_terminalWindow.draw(*m_terminalBgSprite);
	}

	if (m_page == Page::Settings) {
		if (m_soundLevel == 0) {
			if (m_soundSprites[0]) m_terminalWindow.draw(*m_soundSprites[0]); // mute
		}
		else {
			for (std::size_t i = 1; i <= m_soundLevel && i < m_soundSprites.size(); ++i) {
				if (m_soundSprites[i]) m_terminalWindow.draw(*m_soundSprites[i]); // speaker + arcs
			}
		}
	}
	else if (m_page == Page::Credits) {
		if (m_creditsSprite && m_creditsTexture.getSize().x > 0u) {
			m_terminalWindow.draw(*m_creditsSprite);
		}
	}
	else {
		if (m_titleSprite) {
			m_terminalWindow.draw(*m_titleSprite);
		}

		for (const MenuButton& btn : m_buttons) {
			if (btn.hover.isHovered() && btn.hover.hasHoverPng()) {
				btn.hover.drawOverlay(m_terminalWindow);
			}
			else if (btn.normalSprite) {
				m_terminalWindow.draw(*btn.normalSprite);
			}
		}
	}

	if (m_customCursor) {
		m_customCursor->draw(m_terminalWindow);
	}

	m_terminalWindow.display();
}

void MainMenu::resetHover() {
	for (MenuButton& btn : m_buttons) {
		btn.hover.reset();
	}
}