#pragma once

#include <SFML/Graphics.hpp>
#include <array>
#include <optional>
#include <string>
#include <vector>

#include "ClickDetector.hpp"
#include "HoverDetector.hpp"

enum class ExplorerView {
	ThisPC,
	DriveRoot,
	FolderView
};

struct LevelLaunchRequest {
	int driveIndex = -1;  // 0 = C:, 1 = D:, 2 = E:
	int levelNumber = 0;  // 1 = opening drive, 2 = opening internal folder
	std::string levelDir;
	std::string fallbackDir;
	std::string windowTitlePrefix;
};

struct DriveState {
	std::string letter;       // "C:", "D:", "E:"
	std::string displayName;  // "OS (C:)", "Data (D:)", "Local Disk (E:)"
	std::string folderName;   // Internal folder label
	std::string fileName;     // File to delete
	std::string level1Dir;
	std::string level2Dir;
	bool hasFolder = false;
	bool unlocked = false;
	bool level1Cleared = false;
	bool level2Cleared = false;
	bool fileDeleted = false;
};

class DriveExplorer {
public:
	DriveExplorer() = default;
	DriveExplorer(const DriveExplorer&) = delete;
	DriveExplorer& operator=(const DriveExplorer&) = delete;
	DriveExplorer(DriveExplorer&&) = delete;
	DriveExplorer& operator=(DriveExplorer&&) = delete;

	bool load(const std::string& desktopDir, sf::Vector2f mainSize);

	// Handle events on mainWindow; returns a level launch request if the user clicked a locked level trigger.
	std::optional<LevelLaunchRequest> handleMainEvent(const sf::Event& event, sf::RenderWindow& mainWindow);

	// Poll and handle events on the Windows-style right-click context menu window (if open).
	void pollContextMenuEvents(sf::RenderWindow& mainWindow);

	// Update hover states for the active explorer view and context menu window.
	void update(const sf::RenderWindow& mainWindow);

	// Draw the active explorer view onto mainWindow and render the context menu window if open.
	void drawMain(sf::RenderWindow& mainWindow) const;
	void drawContextMenu();

	// Called by Source.cpp when the player touches the firewall in Level 1 or Level 2.
	void onLevelCompleted(int driveIndex, int levelNumber);

	void resetAllHovers();
	void closeContextMenu();
	[[nodiscard]] bool isContextMenuOpen() const;
	[[nodiscard]] ExplorerView getView() const noexcept { return m_view; }

private:
	struct DriveIcon {
		sf::Sprite sprite;
		HoverDetector hover;
		ClickDetector click;

		explicit DriveIcon(const sf::Texture& tex)
			: sprite(tex), click(sf::Mouse::Button::Left) {}
	};

	struct SpriteItem {
		std::optional<sf::Sprite> normalSprite;
		std::optional<sf::Sprite> hoverSprite;
		HoverDetector hover;
		ClickDetector leftClick{ sf::Mouse::Button::Left };
		sf::FloatRect bounds{};
		sf::Vector2f hoverSize{ 603.f, 536.f };
		sf::Vector2f contentOffset{ 0.f, 0.f };
		std::string caption;
	};

	struct ContextMenuItem {
		std::string label;
		bool isSeparator = false;
		bool isDelete = false;
		bool enabled = true;
		sf::FloatRect bounds{};
		HoverDetector hover;
		ClickDetector click{ sf::Mouse::Button::Left };
	};

	void buildLayouts();
	void layoutDriveRootItems();
	void openContextMenu(sf::RenderWindow& mainWindow, sf::Vector2i desktopClickPos);
	void deleteCurrentDriveFile();
	void drawHeaderBar(sf::RenderWindow& window) const;
	void drawSpriteItem(sf::RenderWindow& window, const SpriteItem& item) const;

	sf::Vector2f m_mainSize{};
	float m_uiScale = 1.f;

	sf::Texture m_thisPcTex;
	sf::Texture m_driveNormalTex;
	sf::Texture m_folderNormalTex;
	sf::Texture m_fileNormalTex;
	sf::Texture m_textFileNormalTex;
	sf::Texture m_textFileHoverTex;
	sf::RectangleShape m_thisPcBg;

	sf::Font m_font;
	bool m_hasFont = false;

	ExplorerView m_view = ExplorerView::ThisPC;
	int m_currentDrive = -1;

	std::array<DriveState, 3> m_drives;
	std::vector<DriveIcon> m_driveIcons;

	// Header back button (used in DriveRoot and FolderView)
	sf::FloatRect m_backButtonBounds{};
	HoverDetector m_backHover;
	ClickDetector m_backClick{ sf::Mouse::Button::Left };

	// DriveRoot items (PASSWORD folder + ADMINISTRATOR file)
	SpriteItem m_folderItem;
	SpriteItem m_fileItem;

	// FolderView component item using real art asset
	SpriteItem m_folderInnerFile;

	// Windows-style right-click context menu popup window
	sf::RenderWindow m_contextWindow;
	std::vector<ContextMenuItem> m_contextItems;
	bool m_contextMenuClicked = false;
	bool m_contextDeleteRequested = false;

	std::optional<LevelLaunchRequest> m_pendingLaunch;
};
