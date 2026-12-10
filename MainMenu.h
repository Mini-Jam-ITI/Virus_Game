#pragma once

#include <SFML/Graphics.hpp>
#include <array>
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

	std::size_t m_selectedIndex = 0;
	sf::Vector2i m_lastMousePos{ -1, -1 };
	MenuAction m_pendingAction = MenuAction::None;
};