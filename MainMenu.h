#pragma once

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <functional>
#include <optional>
#include <string>

#include "ClickDetector.hpp"
#include "HoverDetector.hpp"

class CustomCursor;

enum class MenuAction {
	None,
	Play,
	Settings,
	Credits,
	Exit
};

class MainMenu {
public:
	// Settings/Credits are pages inside the same terminal window (same size,
	// position and desktop background as the main menu), not fullscreen screens.
	enum class Page {
		Main,
		Settings,
		Credits
	};

	MainMenu() = default;
	MainMenu(const MainMenu&) = delete;
	MainMenu& operator=(const MainMenu&) = delete;
	MainMenu(MainMenu&&) = delete;
	MainMenu& operator=(MainMenu&&) = delete;

	bool load(const std::string& assetsDir, sf::Vector2f desktopSize);

	void openTerminalWindow(sf::RenderWindow& mainWindow);
	void closeTerminalWindow();
	bool isTerminalOpen() const { return m_terminalWindow.isOpen(); }

	// Optional custom cursor drawn inside the terminal window as well.
	void setCustomCursor(CustomCursor* cursor) { m_customCursor = cursor; }

	Page page() const { return m_page; }
	void showPage(Page page);

	// Settings page: 0 = mute, 1..4 = speaker + that many arcs (owned by caller,
	// which also owns the actual global volume via setOnSoundIconClicked).
	void setSoundLevel(std::size_t level) { m_soundLevel = std::min<std::size_t>(level, m_soundSprites.size() - 1); }
	void setOnSoundIconClicked(std::function<void()> callback) { m_onSoundIconClicked = std::move(callback); }

	// Handle keyboard navigation if focus is on the fullscreen desktop window
	MenuAction handleDesktopEvent(const sf::Event& event);

	// Poll all events for the terminal window (mouse clicks, WASD/Arrows, Enter, close)
	MenuAction pollTerminalEvents(sf::Keyboard::Key* outUnhandledKey = nullptr);

	void update();
	void drawDesktop(sf::RenderWindow& mainWindow) const;
	void drawTerminal();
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

	void layoutDesktopUI(sf::Vector2f desktopSize);
	void layoutTerminalUI(sf::Vector2f terminalSize);
	MenuAction handleNavigationKey(sf::Keyboard::Key key);
	void syncSelectionToHover();

	// Desktop background + taskbar tray icons (drawn on mainWindow)
	sf::Texture m_desktopTexture;
	std::optional<sf::Sprite> m_desktopSprite;
	sf::Texture m_shieldTexture;
	std::optional<sf::Sprite> m_shieldSprite;
	sf::Texture m_arrowTexture;
	std::optional<sf::Sprite> m_arrowSprite;

	// Separate terminal window + its contents
	sf::RenderWindow m_terminalWindow;
	CustomCursor* m_customCursor = nullptr;
	sf::Texture m_terminalBgTexture;
	std::optional<sf::Sprite> m_terminalBgSprite;
	sf::Vector2u m_terminalSize{ 960u, 600u };

	sf::Texture m_titleTexture;
	std::optional<sf::Sprite> m_titleSprite;
	std::array<MenuButton, 4> m_buttons;

	// Settings page (same window frame as the main menu, its own titlebar art)
	sf::Texture m_settingsBgTexture;
	std::optional<sf::Sprite> m_settingsBgSprite;
	std::array<sf::Texture, 5> m_soundTextures; // mute, sound1, 2, 3, 4
	std::array<std::optional<sf::Sprite>, 5> m_soundSprites;
	sf::FloatRect m_soundClickArea{};
	std::size_t m_soundLevel = 1;
	std::function<void()> m_onSoundIconClicked;

	// Credits page (art fitted inside the same window frame)
	sf::Texture m_creditsTexture;
	std::optional<sf::Sprite> m_creditsSprite;

	Page m_page = Page::Main;

	std::size_t m_selectedIndex = 0;
	sf::Vector2i m_lastMousePos{ -1, -1 };
	MenuAction m_pendingAction = MenuAction::None;
};