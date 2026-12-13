#pragma once

#include <SFML/Graphics.hpp>
#include <array>
#include <optional>
#include <string>
#include <vector>

#include "ClickDetector.hpp"
#include "HoverDetector.hpp"
#include "Password.h"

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
	std::string windowTitle; // Shared by every level window, e.g. "C: Firewall"
};

struct DriveState {
	std::string letter;       // "C:", "D:", "E:"
	std::string displayName;  // "OS (C:)", "New volume (D:)", "Windows (E:)"
	std::string folderName;   // "PASSWORD"
	std::string fileName;     // "ADMINISTRATOR"
	std::string level1Dir;
	std::string level2Dir;
	std::string requiredPassword; // Empty = no password required (Drive E); non-empty = password dialog before delete (Drive D/C)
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

	// Poll and handle events on active explorer popup windows (right-click context menu & PASSWORD.TXT viewer).
	void pollContextMenuEvents(sf::RenderWindow& mainWindow);

	// Update hover states for the active explorer view and context menu window.
	void update(const sf::RenderWindow& mainWindow);

	// Draw the active explorer view onto mainWindow and render any open popup windows.
	void drawMain(sf::RenderWindow& mainWindow) const;
	void drawContextMenu();

	// Called by Source.cpp when the player touches the firewall in Level 1 or Level 2.
	void onLevelCompleted(int driveIndex, int levelNumber);

	// Secret debug shortcuts:
	// 1 (J): E won -> immediately start Drive D Level 1
	// 2 (K): E won + Drive D Level 1 won -> open inside Drive D
	// 3 (L): E & D both won -> return to This PC with Drive C unlocked
	std::optional<LevelLaunchRequest> applyDebugShortcut(int shortcutMode);

	void resetAllHovers();
	void closeContextMenu();
	[[nodiscard]] bool isContextMenuOpen() const;
	[[nodiscard]] ExplorerView getView() const noexcept { return m_view; }
	[[nodiscard]] bool isDriveDeleted(int driveIndex) const noexcept {
		return driveIndex >= 0 && driveIndex < static_cast<int>(m_drives.size()) && m_drives[driveIndex].fileDeleted;
	}

	// True once the drive's ADMINISTRATOR file has been deleted (0 = C:, 1 = D:, 2 = E:)
	[[nodiscard]] bool isFileDeleted(int driveIndex) const {
		return driveIndex >= 0 && driveIndex < static_cast<int>(m_drives.size()) &&
			m_drives[driveIndex].fileDeleted;
	}

private:
	struct DriveIcon {
		sf::Texture uncompletedDefaultTex;
		sf::Texture completedDefaultTex;
		std::optional<sf::Sprite> sprite;
		HoverDetector uncompletedHover;
		HoverDetector completedHover;
		ClickDetector click{ sf::Mouse::Button::Left };
	};

	struct PathPill {
		sf::Texture defaultTex;
		std::optional<sf::Sprite> sprite;
		HoverDetector hover;
		ClickDetector click{ sf::Mouse::Button::Left };
		sf::FloatRect bounds{};
	};

	struct SpriteItem {
		std::optional<sf::Sprite> normalSprite;
		HoverDetector hover;
		ClickDetector leftClick{ sf::Mouse::Button::Left };
		sf::FloatRect bounds{};
		sf::Vector2f hoverSize{ 603.f, 536.f };
		sf::Vector2f contentOffset{ 0.f, 0.f };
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
	void layoutAddressBar();
	void openContextMenu(sf::RenderWindow& mainWindow, sf::Vector2i desktopClickPos);
	void openPasswordNoteWindow(sf::RenderWindow& mainWindow);
	void closePasswordNoteWindow();
	void deleteDriveFile(int driveIndex);
	void drawAddressBar(sf::RenderWindow& window) const;
	void drawSpriteItem(sf::RenderWindow& window, const SpriteItem& item) const;

	sf::Vector2f m_mainSize{};
	float m_uiScale = 1.f;
	float m_scaleX = 1.f;
	float m_scaleY = 1.f;

	sf::Texture m_mainBgTex;
	sf::Texture m_folderNormalTex;
	sf::Texture m_fileNormalTex;
	sf::Texture m_passwordFileNormalTex;
	sf::Texture m_pathPasswordTex;
	sf::Texture m_pathChevronTex;
	sf::Texture m_noteDDriveTex;
	sf::Texture m_noteCDriveTex;
	sf::RectangleShape m_mainBg;

	std::optional<sf::Sprite> m_pathChevronSprite;
	std::optional<sf::Sprite> m_pathPasswordSprite;

	sf::Font m_font;
	bool m_hasFont = false;

	ExplorerView m_view = ExplorerView::ThisPC;
	int m_currentDrive = -1;

	std::array<DriveState, 3> m_drives;
	std::array<DriveIcon, 3> m_driveIcons;

	// Address bar path pills from Art/Desktop/Paths/
	PathPill m_pathThisPc;
	std::array<PathPill, 3> m_pathDrives; // 0 = C:, 1 = D:, 2 = E:

	// DriveRoot items (PASSWORD folder + ADMINISTRATOR file)
	SpriteItem m_folderItem;
	SpriteItem m_fileItem;

	// FolderView item (PASSWORD02 text file)
	SpriteItem m_folderInnerFile;

	// Windows-style right-click context menu popup window
	sf::RenderWindow m_contextWindow;
	std::vector<ContextMenuItem> m_contextItems;
	sf::Texture m_ctxNormalTex;
	sf::Texture m_ctxHoverTex;
	bool m_contextMenuClicked = false;
	bool m_contextDeleteRequested = false;

	// PASSWORD.TXT viewer popup window (2011.png / Fsociety.png)
	sf::RenderWindow m_noteWindow;
	int m_noteDriveIndex = -1;

	// Password protection dialog for deleting protected ADMINISTRATOR files (Drive D / C)
	PasswordDialog m_passwordDialog;
	int m_passwordTargetDrive = -1;

	std::optional<LevelLaunchRequest> m_pendingLaunch;
};
