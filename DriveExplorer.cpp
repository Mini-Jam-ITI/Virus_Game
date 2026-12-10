#include "DriveExplorer.h"
#include "WindowRecognition.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>

namespace {
	struct HoverIconMetrics {
		sf::Vector2f hoverSize{ 603.f, 536.f };
		sf::Vector2f contentOffset{ 0.f, 0.f };
	};

	HoverIconMetrics InspectHoverIcon(const std::string& path, sf::Vector2f fallbackOffset) {
		HoverIconMetrics metrics;
		metrics.contentOffset = fallbackOffset;

		sf::Image img;
		if (!img.loadFromFile(path)) {
			return metrics;
		}

		const sf::Vector2u size = img.getSize();
		if (size.x <= 10u || size.y <= 10u) {
			return metrics;
		}

		metrics.hoverSize = sf::Vector2f(size);

		const sf::Color bg = img.getPixel({ 5u, 5u });
		unsigned int minX = size.x;
		unsigned int minY = size.y;
		bool found = false;

		for (unsigned int y = 5u; y < size.y - 5u; ++y) {
			for (unsigned int x = 5u; x < size.x - 5u; ++x) {
				const sf::Color p = img.getPixel({ x, y });
				const int diff =
					std::abs(static_cast<int>(p.r) - static_cast<int>(bg.r)) +
					std::abs(static_cast<int>(p.g) - static_cast<int>(bg.g)) +
					std::abs(static_cast<int>(p.b) - static_cast<int>(bg.b));
				if (diff > 20) {
					minX = std::min(minX, x);
					minY = std::min(minY, y);
					found = true;
				}
			}
		}

		if (found) {
			metrics.contentOffset = { static_cast<float>(minX), static_cast<float>(minY) };
		}

		return metrics;
	}

	void DrawLeftAlignedText(
		sf::RenderWindow& window,
		const sf::Font& font,
		const std::string& str,
		unsigned int charSize,
		sf::Color color,
		sf::Vector2f leftCenter,
		sf::Text::Style style = sf::Text::Regular)
	{
		sf::Text text(font, str, charSize);
		text.setFillColor(color);
		text.setStyle(style);
		const sf::FloatRect lb = text.getLocalBounds();
		text.setOrigin({ lb.position.x, lb.position.y + lb.size.y * 0.5f });
		text.setPosition(leftCenter);
		window.draw(text);
	}
}

bool DriveExplorer::load(const std::string& desktopDir, sf::Vector2f mainSize) {
	m_mainSize = mainSize;
	m_uiScale = mainSize.x / 1755.f;
	m_scaleX = mainSize.x / 1920.f;
	m_scaleY = mainSize.y / 1080.f;

	bool ok = true;

	// Main File Explorer background (with address bar space)
	const std::string bgPath = desktopDir + "main bg.png";
	if (!m_mainBgTex.loadFromFile(bgPath)) {
		std::cerr << "Failed to load: " << bgPath << std::endl;
		ok = false;
	}
	m_mainBgTex.setSmooth(true);
	m_mainBg.setSize(mainSize);
	m_mainBg.setTexture(&m_mainBgTex, true);

	// Per-drive icons:
	// - Uncompleted (blue bar): Art/Desktop/drivers uncompleted/
	// - Completed / beaten (red bar): Art/Desktop/Drives/
	const std::string uncompletedDrivesDir = "Art/Desktop/drivers uncompleted/";
	const std::string completedDrivesDir   = "Art/Desktop/Drives/";
	const std::array<std::pair<const char*, const char*>, 3> driveArt = {{
		{ "driver c default.png", "driver c hovered.png" },
		{ "driver d default.png", "driver d hovered.png" },
		{ "driver e default.png", "driver e hovered.png" }
	}};

	for (std::size_t i = 0; i < m_driveIcons.size(); ++i) {
		const std::string blueDefPath = uncompletedDrivesDir + driveArt[i].first;
		const std::string blueHovPath = uncompletedDrivesDir + driveArt[i].second;
		const std::string redDefPath  = completedDrivesDir   + driveArt[i].first;
		const std::string redHovPath  = completedDrivesDir   + driveArt[i].second;

		if (!m_driveIcons[i].uncompletedDefaultTex.loadFromFile(blueDefPath)) {
			std::cerr << "Failed to load: " << blueDefPath << std::endl;
			ok = false;
		}
		m_driveIcons[i].uncompletedDefaultTex.setSmooth(true);

		if (!m_driveIcons[i].completedDefaultTex.loadFromFile(redDefPath)) {
			std::cerr << "Failed to load: " << redDefPath << std::endl;
			ok = false;
		}
		m_driveIcons[i].completedDefaultTex.setSmooth(true);

		// Start all drives with the blue uncompleted texture
		m_driveIcons[i].sprite.emplace(m_driveIcons[i].uncompletedDefaultTex);

		if (!m_driveIcons[i].uncompletedHover.loadHoverPng(blueHovPath)) {
			std::cerr << "Failed to load: " << blueHovPath << std::endl;
			ok = false;
		}
		if (!m_driveIcons[i].completedHover.loadHoverPng(redHovPath)) {
			std::cerr << "Failed to load: " << redHovPath << std::endl;
			ok = false;
		}
	}

	// Address bar path pills from Art/Desktop/Paths/
	const std::string pathsDir = "Art/Desktop/Paths/";
	auto loadPathPill = [&](PathPill& pill, const std::string& defFile, const std::string& hovFile) {
		if (!pill.defaultTex.loadFromFile(pathsDir + defFile)) {
			std::cerr << "Failed to load: " << pathsDir << defFile << std::endl;
			ok = false;
		}
		pill.defaultTex.setSmooth(true);
		pill.sprite.emplace(pill.defaultTex);

		if (!pill.hover.loadHoverPng(pathsDir + hovFile)) {
			std::cerr << "Failed to load: " << pathsDir << hovFile << std::endl;
			ok = false;
		}
	};

	loadPathPill(m_pathThisPc,   "this PC default.png",      "this PC hoverd.png");
	loadPathPill(m_pathDrives[0], "OS C DEFAULT.png",         "OS C HOVERD.png");
	loadPathPill(m_pathDrives[1], "new volume d default.png", "new volume d hoverd.png");
	loadPathPill(m_pathDrives[2], "windows e default.png",    "windows e hoverd.png");

	const std::string pathPassFile = pathsDir + "PASSWORD text.png";
	sf::Image pathPassImg;
	if (pathPassImg.loadFromFile(pathPassFile)) {
		if (m_pathPasswordTex.loadFromImage(pathPassImg)) {
			m_pathPasswordTex.setSmooth(true);
			m_pathPasswordSprite.emplace(m_pathPasswordTex);
		}
		// Extract the exact '>' chevron (left 14px) from PASSWORD text.png to use between path pills
		const unsigned int chevW = std::min(14u, pathPassImg.getSize().x);
		const unsigned int chevH = pathPassImg.getSize().y;
		if (chevW > 0u && chevH > 0u &&
			m_pathChevronTex.loadFromImage(pathPassImg, false, sf::IntRect({ 0, 0 }, { static_cast<int>(chevW), static_cast<int>(chevH) })))
		{
			m_pathChevronTex.setSmooth(true);
			m_pathChevronSprite.emplace(m_pathChevronTex);
		}
	}
	else {
		std::cerr << "Failed to load: " << pathPassFile << std::endl;
		ok = false;
	}

	// Folder & file icons from Art/Desktop/Folders/
	const std::string foldersDir = "Art/Desktop/Folders/";
	const std::string folderNormalPath   = foldersDir + "PASSWORD.png";
	const std::string folderHoverPath    = foldersDir + "PASSWORD_With_OutLiner.png";
	const std::string fileNormalPath     = foldersDir + "ADMINISTRATOR.png";
	const std::string fileHoverPath      = foldersDir + "ADMINISTRATOR With Outliner.png";
	const std::string passFileNormalPath = foldersDir + "PASSWORD02.png";
	const std::string passFileHoverPath  = foldersDir + "PASSWORD02OUTINER.png";

	if (!m_folderNormalTex.loadFromFile(folderNormalPath)) {
		std::cerr << "Failed to load: " << folderNormalPath << std::endl;
		ok = false;
	}
	m_folderNormalTex.setSmooth(true);

	if (!m_fileNormalTex.loadFromFile(fileNormalPath)) {
		std::cerr << "Failed to load: " << fileNormalPath << std::endl;
		ok = false;
	}
	m_fileNormalTex.setSmooth(true);

	if (!m_passwordFileNormalTex.loadFromFile(passFileNormalPath)) {
		std::cerr << "Failed to load: " << passFileNormalPath << std::endl;
		ok = false;
	}
	m_passwordFileNormalTex.setSmooth(true);

	m_folderItem.normalSprite.emplace(m_folderNormalTex);
	if (!m_folderItem.hover.loadHoverPng(folderHoverPath)) {
		std::cerr << "Failed to load: " << folderHoverPath << std::endl;
		ok = false;
	}
	const HoverIconMetrics folderMetrics = InspectHoverIcon(folderHoverPath, { 41.f, 54.f });
	m_folderItem.hoverSize = folderMetrics.hoverSize;
	m_folderItem.contentOffset = folderMetrics.contentOffset;

	m_fileItem.normalSprite.emplace(m_fileNormalTex);
	if (!m_fileItem.hover.loadHoverPng(fileHoverPath)) {
		std::cerr << "Failed to load: " << fileHoverPath << std::endl;
		ok = false;
	}
	const HoverIconMetrics fileMetrics = InspectHoverIcon(fileHoverPath, { 102.f, 29.f });
	m_fileItem.hoverSize = fileMetrics.hoverSize;
	m_fileItem.contentOffset = fileMetrics.contentOffset;

	m_folderInnerFile.normalSprite.emplace(m_passwordFileNormalTex);
	if (!m_folderInnerFile.hover.loadHoverPng(passFileHoverPath)) {
		std::cerr << "Failed to load: " << passFileHoverPath << std::endl;
		ok = false;
	}
	const HoverIconMetrics passFileMetrics = InspectHoverIcon(passFileHoverPath, { 133.f, 29.f });
	m_folderInnerFile.hoverSize = passFileMetrics.hoverSize;
	m_folderInnerFile.contentOffset = passFileMetrics.contentOffset;

	// Notepad text file content art for PASSWORD.TXT
	if (m_noteDDriveTex.loadFromFile(foldersDir + "2011.png")) {
		m_noteDDriveTex.setSmooth(true);
	}
	if (m_noteCDriveTex.loadFromFile(foldersDir + "Fsociety.png")) {
		m_noteCDriveTex.setSmooth(true);
	}

	m_passwordDialog.loadFont("BlockCraft.otf");

	// Load a standard Windows UI font for the Windows right-click context menu
	const std::array<const char*, 3> fontCandidates = {
		"C:/Windows/Fonts/segoeui.ttf",
		"C:/Windows/Fonts/arial.ttf",
		"C:/Windows/Fonts/consola.ttf"
	};
	for (const char* path : fontCandidates) {
		if (m_font.openFromFile(path)) {
			m_hasFont = true;
			break;
		}
	}

	// Configure the 3 drives: 0 = C:, 1 = D:, 2 = E:
	// E: single level, only ADMINISTRATOR (no password). Deleting it unlocks D:.
	// D: Level 1 -> PASSWORD folder (Level 2 -> PASSWORD02 -> 2011.png) + ADMINISTRATOR (password "2011"). Deleting it unlocks C:.
	// C: same password-protected structure (password "Fsociety" from Fsociety.png).
	m_drives[0] = {
		"C:", "OS (C:)", "PASSWORD", "ADMINISTRATOR",
		"Art/Levels/C Drive/Level 1/", "Art/Levels/C Drive/Level 2/",
		"Fsociety",
		true, false, false, false, false
	};
	m_drives[1] = {
		"D:", "New volume (D:)", "PASSWORD", "ADMINISTRATOR",
		"Art/Levels/D Drive/Level 1/", "Art/Levels/D Drive/Level 2/",
		"2011",
		true, false, false, false, false
	};
	m_drives[2] = {
		"E:", "Windows (E:)", "", "ADMINISTRATOR",
		"Art/Levels/E Drive/Level 1/", "",
		"",
		false, true, false, false, false
	};

	buildLayouts();
	return ok;
}

void DriveExplorer::buildLayouts() {
	// 1. This PC drive icons (all 319x82)
	const sf::Vector2f driveTexSize(m_driveIcons[0].uncompletedDefaultTex.getSize());
	const float startX = m_mainSize.x * 0.18f + (driveTexSize.x * m_uiScale) * 0.5f;
	const float rowY = m_mainSize.y * 0.19f + (driveTexSize.y * m_uiScale) * 0.5f;
	const float spacingX = 370.f * m_uiScale;

	for (std::size_t i = 0; i < m_driveIcons.size(); ++i) {
		if (m_driveIcons[i].sprite) {
			const sf::Vector2f sz(m_driveIcons[i].uncompletedDefaultTex.getSize());
			m_driveIcons[i].sprite->setOrigin(sz * 0.5f);
			m_driveIcons[i].sprite->setScale({ m_uiScale, m_uiScale });
			m_driveIcons[i].sprite->setPosition({ startX + static_cast<float>(i) * spacingX, rowY });
		}

		const int driveIdx = static_cast<int>(i);
		m_driveIcons[i].click.setOnClick([this, driveIdx]() {
			const DriveState& d = m_drives[driveIdx];
			if (!d.unlocked) return;

			if (!d.level1Cleared) {
				m_pendingLaunch = LevelLaunchRequest{
					driveIdx,
					1,
					d.level1Dir,
					"Art/Levels/E Drive/Level 1/",
					(driveIdx == 2) ? "AntiVirus " : (d.letter + " Firewall ")
				};
			}
			else {
				m_currentDrive = driveIdx;
				m_view = ExplorerView::DriveRoot;
				layoutDriveRootItems();
				layoutAddressBar();
				resetAllHovers();
			}
		});
	}

	// 2. Address bar path pill click handlers
	m_pathThisPc.click.setOnClick([this]() {
		if (m_view == ExplorerView::ThisPC) return;
		closeContextMenu();
		m_view = ExplorerView::ThisPC;
		m_currentDrive = -1;
		layoutAddressBar();
		resetAllHovers();
	});

	for (std::size_t i = 0; i < m_pathDrives.size(); ++i) {
		const int driveIdx = static_cast<int>(i);
		m_pathDrives[i].click.setOnClick([this, driveIdx]() {
			if (m_view == ExplorerView::FolderView && m_currentDrive == driveIdx) {
				if (m_contextWindow.isOpen()) {
					m_contextWindow.close();
				}
				m_contextItems.clear();
				m_passwordDialog.close();
				m_passwordTargetDrive = -1;
				m_view = ExplorerView::DriveRoot;
				layoutDriveRootItems();
				layoutAddressBar();
				resetAllHovers();
			}
		});
	}

	// 3. Inside-Drive & Inside-Folder click handlers and layouts
	const float contentLeft = m_mainSize.x * 0.17f;
	const float itemScale = 0.36f * m_uiScale;
	const float tilesTop = m_mainSize.y * 0.21f;

	m_folderItem.leftClick.setOnClick([this]() {
		if (m_currentDrive < 0 || m_currentDrive >= static_cast<int>(m_drives.size())) return;
		const DriveState& d = m_drives[m_currentDrive];
		if (!d.hasFolder) return;

		closeContextMenu();
		if (!d.level2Cleared && !d.level2Dir.empty()) {
			m_pendingLaunch = LevelLaunchRequest{
				m_currentDrive,
				2,
				d.level2Dir,
				"Art/Levels/D Drive/Level 2/",
				d.letter + " Level 2 - "
			};
		}
		else {
			m_view = ExplorerView::FolderView;
			layoutAddressBar();
			resetAllHovers();
		}
	});

	layoutDriveRootItems();
	layoutAddressBar();

	// 4. Inside-Folder layout (PASSWORD02 text file inside PASSWORD folder)
	m_folderInnerFile.bounds = sf::FloatRect({ contentLeft, tilesTop }, m_folderInnerFile.hoverSize * itemScale);
	if (m_folderInnerFile.normalSprite) {
		m_folderInnerFile.normalSprite->setScale({ itemScale, itemScale });
		m_folderInnerFile.normalSprite->setPosition(
			sf::Vector2f(contentLeft, tilesTop) + m_folderInnerFile.contentOffset * itemScale
		);
	}
}

void DriveExplorer::layoutDriveRootItems() {
	const float contentLeft = m_mainSize.x * 0.17f;
	const float itemScale = 0.36f * m_uiScale;
	const float tileW = m_folderItem.hoverSize.x * itemScale;
	const float tileGap = 45.f * m_uiScale;
	const float tilesTop = m_mainSize.y * 0.21f;

	auto positionSpriteItem = [&](SpriteItem& item, sf::Vector2f topLeft) {
		item.bounds = sf::FloatRect(topLeft, item.hoverSize * itemScale);
		if (item.normalSprite) {
			item.normalSprite->setScale({ itemScale, itemScale });
			item.normalSprite->setPosition(topLeft + item.contentOffset * itemScale);
		}
	};

	const bool showFolder = (m_currentDrive >= 0 && m_currentDrive < static_cast<int>(m_drives.size()))
		? m_drives[m_currentDrive].hasFolder
		: false;

	if (showFolder) {
		positionSpriteItem(m_folderItem, { contentLeft, tilesTop });
		positionSpriteItem(m_fileItem, { contentLeft + tileW + tileGap, tilesTop });
	}
	else {
		positionSpriteItem(m_fileItem, { contentLeft, tilesTop });
	}
}

void DriveExplorer::layoutAddressBar() {
	// White address bar in main bg.png (1920x1080): x = 303..1517, y = 66..106 (center Y = 86)
	const float barStartX = 315.f * m_scaleX;
	const float barCenterY = 86.f * m_scaleY;
	const float gapX = 10.f * m_scaleX;

	auto placePill = [&](PathPill& pill, float x) -> float {
		const sf::Vector2f sz(pill.defaultTex.getSize());
		const sf::Vector2f scaled(sz.x * m_scaleX, sz.y * m_scaleY);
		const float y = barCenterY - scaled.y * 0.5f;
		pill.bounds = sf::FloatRect({ x, y }, scaled);
		if (pill.sprite) {
			pill.sprite->setScale({ m_scaleX, m_scaleY });
			pill.sprite->setPosition({ x, y });
		}
		return x + scaled.x;
	};

	float curX = placePill(m_pathThisPc, barStartX);

	if (m_pathChevronSprite) {
		const sf::Vector2f chevSz(m_pathChevronTex.getSize());
		const sf::Vector2f chevScaled(chevSz.x * m_scaleX, chevSz.y * m_scaleY);
		curX += gapX;
		m_pathChevronSprite->setScale({ m_scaleX, m_scaleY });
		m_pathChevronSprite->setPosition({ curX, barCenterY - chevScaled.y * 0.5f });
		curX += chevScaled.x + gapX;
	}
	else {
		curX += gapX * 2.f;
	}

	if (m_currentDrive >= 0 && m_currentDrive < static_cast<int>(m_pathDrives.size())) {
		curX = placePill(m_pathDrives[m_currentDrive], curX);
	}

	if (m_pathPasswordSprite) {
		const sf::Vector2f passSz(m_pathPasswordTex.getSize());
		const sf::Vector2f passScaled(passSz.x * m_scaleX, passSz.y * m_scaleY);
		m_pathPasswordSprite->setScale({ m_scaleX, m_scaleY });
		m_pathPasswordSprite->setPosition({ curX + gapX, barCenterY - passScaled.y * 0.5f });
	}
}

std::optional<LevelLaunchRequest> DriveExplorer::handleMainEvent(const sf::Event& event, sf::RenderWindow& mainWindow) {
	m_pendingLaunch.reset();

	if (event.is<sf::Event::MouseLeft>()) {
		resetAllHovers();
		return std::nullopt;
	}

	// Clicking anywhere on mainWindow while context menu is open dismisses the context menu first
	if (m_contextWindow.isOpen()) {
		if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>()) {
			closeContextMenu();
			// If the user right-clicked the target file again, immediately reopen at the new position
			if (pressed->button == sf::Mouse::Button::Right &&
				m_view == ExplorerView::DriveRoot &&
				m_currentDrive >= 0 &&
				!m_drives[m_currentDrive].fileDeleted)
			{
				const sf::Vector2f worldPos = mainWindow.mapPixelToCoords(pressed->position);
				if (m_fileItem.bounds.contains(worldPos)) {
					openContextMenu(mainWindow, mainWindow.getPosition() + pressed->position);
				}
			}
			return std::nullopt;
		}
	}

	// Handle clickable path breadcrumbs in the address bar
	if (m_view != ExplorerView::ThisPC) {
		if (m_pathThisPc.click.handleEventBounds(event, m_pathThisPc.bounds, mainWindow)) {
			return m_pendingLaunch;
		}
	}
	if (m_view == ExplorerView::FolderView && m_currentDrive >= 0 && m_currentDrive < static_cast<int>(m_pathDrives.size())) {
		if (m_pathDrives[m_currentDrive].click.handleEventBounds(event, m_pathDrives[m_currentDrive].bounds, mainWindow)) {
			return m_pendingLaunch;
		}
	}

	if (m_view == ExplorerView::ThisPC) {
		for (std::size_t i = 0; i < m_driveIcons.size(); ++i) {
			if (m_drives[i].unlocked && m_driveIcons[i].sprite) {
				if (m_driveIcons[i].click.handleEvent(event, *m_driveIcons[i].sprite, mainWindow)) {
					break;
				}
			}
		}
	}
	else if (m_view == ExplorerView::DriveRoot) {
		if (m_currentDrive >= 0 && m_drives[m_currentDrive].hasFolder) {
			if (m_folderItem.leftClick.handleEventBounds(event, m_folderItem.bounds, mainWindow)) {
				return m_pendingLaunch;
			}
		}

		if (m_currentDrive >= 0 && !m_drives[m_currentDrive].fileDeleted) {
			if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>()) {
				if (pressed->button == sf::Mouse::Button::Right) {
					const sf::Vector2f worldPos = mainWindow.mapPixelToCoords(pressed->position);
					if (m_fileItem.bounds.contains(worldPos)) {
						openContextMenu(mainWindow, mainWindow.getPosition() + pressed->position);
					}
				}
			}
		}
	}
	else if (m_view == ExplorerView::FolderView) {
		if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>()) {
			if (pressed->button == sf::Mouse::Button::Left) {
				const sf::Vector2f worldPos = mainWindow.mapPixelToCoords(pressed->position);
				if (m_folderInnerFile.bounds.contains(worldPos)) {
					openPasswordNoteWindow(mainWindow);
				}
			}
		}
	}

	return m_pendingLaunch;
}

void DriveExplorer::openPasswordNoteWindow(sf::RenderWindow& mainWindow) {
	closePasswordNoteWindow();

	const sf::Texture* noteTex = (m_currentDrive == 0) ? &m_noteCDriveTex : &m_noteDDriveTex;
	if (noteTex->getSize().x == 0u || noteTex->getSize().y == 0u) return;

	m_noteDriveIndex = m_currentDrive;

	const sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;
	const float noteScale = std::min(0.68f, std::min(
		(desktop.x * 0.65f) / static_cast<float>(noteTex->getSize().x),
		(desktop.y * 0.65f) / static_cast<float>(noteTex->getSize().y)
	));
	const unsigned int winW = static_cast<unsigned int>(noteTex->getSize().x * noteScale);
	const unsigned int winH = static_cast<unsigned int>(noteTex->getSize().y * noteScale);

	m_noteWindow.create(sf::VideoMode({ winW, winH }), "PASSWORD.TXT", sf::Style::Titlebar | sf::Style::Close);
	m_noteWindow.setPosition({
		static_cast<int>((desktop.x - winW) / 2u),
		static_cast<int>((desktop.y - winH) / 2u)
	});
	m_noteWindow.setFramerateLimit(60);
	SetWindowOwner(m_noteWindow, mainWindow);
	m_noteWindow.requestFocus();
}

void DriveExplorer::closePasswordNoteWindow() {
	if (m_noteWindow.isOpen()) {
		m_noteWindow.close();
	}
	m_noteDriveIndex = -1;
}

void DriveExplorer::openContextMenu(sf::RenderWindow& mainWindow, sf::Vector2i desktopClickPos) {
	if (m_contextWindow.isOpen()) {
		m_contextWindow.close();
	}
	m_contextItems.clear();

	const float menuScale = std::clamp(m_uiScale, 0.85f, 1.3f);
	const unsigned int menuW = static_cast<unsigned int>(215.f * menuScale);
	const float padY = 6.f * menuScale;
	const float itemH = 30.f * menuScale;
	const float sepH = 11.f * menuScale;

	struct ItemDef {
		const char* label;
		bool isSep;
		bool isDelete;
		bool enabled;
	};

	const std::array<ItemDef, 10> defs = {{
		{ "Open",          false, false, false },
		{ "Open with...",  false, false, false },
		{ "",              true,  false, false },
		{ "Cut",           false, false, false },
		{ "Copy",          false, false, false },
		{ "",              true,  false, false },
		{ "Delete",        false, true,  true  },
		{ "Rename",        false, false, false },
		{ "",              true,  false, false },
		{ "Properties",    false, false, false }
	}};

	m_contextItems.reserve(defs.size());

	float curY = padY;
	for (const ItemDef& def : defs) {
		ContextMenuItem item;
		item.label = def.label;
		item.isSeparator = def.isSep;
		item.isDelete = def.isDelete;
		item.enabled = def.enabled;

		const float h = def.isSep ? sepH : itemH;
		item.bounds = sf::FloatRect(
			{ 4.f * menuScale, curY },
			{ static_cast<float>(menuW) - 8.f * menuScale, h }
		);

		if (!def.isSep) {
			const bool isDel = def.isDelete;
			item.click.setOnClick([this, isDel]() {
				m_contextMenuClicked = true;
				if (isDel) {
					m_contextDeleteRequested = true;
				}
			});
		}

		m_contextItems.push_back(std::move(item));
		curY += h;
	}

	const unsigned int menuH = static_cast<unsigned int>(curY + padY);

	// Clamp popup position inside desktop bounds
	const sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;
	int posX = desktopClickPos.x;
	int posY = desktopClickPos.y;
	if (posX + static_cast<int>(menuW) > static_cast<int>(desktop.x)) {
		posX = std::max(0, static_cast<int>(desktop.x) - static_cast<int>(menuW));
	}
	if (posY + static_cast<int>(menuH) > static_cast<int>(desktop.y)) {
		posY = std::max(0, static_cast<int>(desktop.y) - static_cast<int>(menuH));
	}

	m_contextWindow.create(sf::VideoMode({ menuW, menuH }), "File Options", sf::Style::None);
	m_contextWindow.setPosition({ posX, posY });
	m_contextWindow.setFramerateLimit(60);
	SetWindowOwner(m_contextWindow, mainWindow);
	m_contextWindow.requestFocus();
}

void DriveExplorer::pollContextMenuEvents(sf::RenderWindow& mainWindow) {
	if (m_passwordDialog.isOpen()) {
		PasswordDialogResult res = m_passwordDialog.pollEvents(mainWindow);
		if (res == PasswordDialogResult::Accepted) {
			deleteDriveFile(m_passwordTargetDrive);
			m_passwordTargetDrive = -1;
		}
		else if (res == PasswordDialogResult::Cancelled) {
			m_passwordTargetDrive = -1;
		}
	}

	if (m_noteWindow.isOpen()) {
		while (const auto event = m_noteWindow.pollEvent()) {
			if (event->is<sf::Event::Closed>()) {
				closePasswordNoteWindow();
				mainWindow.requestFocus();
				break;
			}
			else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
				if (keyPressed->code == sf::Keyboard::Key::Escape) {
					closePasswordNoteWindow();
					mainWindow.requestFocus();
					break;
				}
			}
		}
	}

	if (!m_contextWindow.isOpen()) return;

	while (const auto event = m_contextWindow.pollEvent()) {
		if (event->is<sf::Event::Closed>()) {
			m_contextWindow.close();
			m_contextItems.clear();
			return;
		}
		else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
			if (keyPressed->code == sf::Keyboard::Key::Escape) {
				m_contextWindow.close();
				m_contextItems.clear();
				mainWindow.requestFocus();
				return;
			}
		}
		else if (event->is<sf::Event::MouseLeft>()) {
			for (ContextMenuItem& item : m_contextItems) {
				item.hover.reset();
			}
		}

		m_contextMenuClicked = false;
		m_contextDeleteRequested = false;
		for (ContextMenuItem& item : m_contextItems) {
			if (!item.isSeparator) {
				if (item.click.handleEventBounds(*event, item.bounds, m_contextWindow)) {
					break;
				}
			}
		}

		if (m_contextMenuClicked) {
			bool shouldDelete = m_contextDeleteRequested;
			m_contextMenuClicked = false;
			m_contextDeleteRequested = false;
			m_contextWindow.close();
			m_contextItems.clear();

			if (shouldDelete && m_currentDrive >= 0 && m_currentDrive < static_cast<int>(m_drives.size())) {
				const DriveState& d = m_drives[m_currentDrive];
				if (!d.requiredPassword.empty()) {
					m_passwordTargetDrive = m_currentDrive;
					m_passwordDialog.open(mainWindow, d.requiredPassword, "Delete " + d.fileName);
					return;
				}
				else {
					deleteDriveFile(m_currentDrive);
				}
			}
			mainWindow.requestFocus();
			return;
		}
	}
}

void DriveExplorer::deleteDriveFile(int driveIndex) {
	if (driveIndex < 0 || driveIndex >= static_cast<int>(m_drives.size())) return;

	DriveState& d = m_drives[driveIndex];
	if (d.fileDeleted) return;

	d.fileDeleted = true;
	m_fileItem.hover.reset();

	// Deleting the drive's file completes the drive and unlocks the next drive (E -> D -> C)
	if (driveIndex - 1 >= 0) {
		m_drives[driveIndex - 1].unlocked = true;
	}

	// Return to This PC immediately so the beaten drive turns red and the next drive is shown unlocked
	closePasswordNoteWindow();
	m_view = ExplorerView::ThisPC;
	m_currentDrive = -1;
	layoutAddressBar();
	resetAllHovers();
}

void DriveExplorer::onLevelCompleted(int driveIndex, int levelNumber) {
	if (driveIndex < 0 || driveIndex >= static_cast<int>(m_drives.size())) return;

	DriveState& d = m_drives[driveIndex];
	m_currentDrive = driveIndex;

	if (levelNumber == 1) {
		d.level1Cleared = true;
		m_view = ExplorerView::DriveRoot;
		layoutDriveRootItems();
	}
	else if (levelNumber == 2) {
		d.level2Cleared = true;
		m_view = ExplorerView::FolderView;
	}

	layoutAddressBar();
	closeContextMenu();
	resetAllHovers();
}

std::optional<LevelLaunchRequest> DriveExplorer::applyDebugShortcut(int shortcutMode) {
	closeContextMenu();

	// Reset all drives to a clean baseline before applying the target progression state
	for (DriveState& d : m_drives) {
		d.unlocked = false;
		d.level1Cleared = false;
		d.level2Cleared = false;
		d.fileDeleted = false;
	}

	// Drive E is always completed for J, K, and L
	m_drives[2].unlocked = true;
	m_drives[2].level1Cleared = true;
	m_drives[2].fileDeleted = true;

	if (shortcutMode == 1) {
		// J: Drive E won, start Drive D Level 1
		m_drives[1].unlocked = true;
		m_view = ExplorerView::ThisPC;
		m_currentDrive = -1;
		layoutAddressBar();
		resetAllHovers();

		const DriveState& d = m_drives[1];
		return LevelLaunchRequest{
			1,
			1,
			d.level1Dir,
			"Art/Levels/E Drive/Level 1/",
			d.letter + " Firewall "
		};
	}
	else if (shortcutMode == 2) {
		// K: Drive E won + Drive D Level 1 won -> inside Drive D (PASSWORD folder + ADMINISTRATOR file)
		m_drives[1].unlocked = true;
		m_drives[1].level1Cleared = true;
		m_currentDrive = 1;
		m_view = ExplorerView::DriveRoot;
		layoutDriveRootItems();
		layoutAddressBar();
		resetAllHovers();
		return std::nullopt;
	}
	else if (shortcutMode == 3) {
		// L: Drives E and D both won -> This PC with Drive C unlocked
		m_drives[1].unlocked = true;
		m_drives[1].level1Cleared = true;
		m_drives[1].level2Cleared = true;
		m_drives[1].fileDeleted = true;
		m_drives[0].unlocked = true;

		m_view = ExplorerView::ThisPC;
		m_currentDrive = -1;
		layoutAddressBar();
		resetAllHovers();
		return std::nullopt;
	}

	return std::nullopt;
}

void DriveExplorer::update(const sf::RenderWindow& mainWindow) {
	const sf::Vector2i mousePixel = sf::Mouse::getPosition(mainWindow);
	const sf::Vector2f mouseWorld = mainWindow.mapPixelToCoords(mousePixel);

	// Update address bar breadcrumb hover states
	if (m_view != ExplorerView::ThisPC && m_pathThisPc.sprite) {
		m_pathThisPc.hover.updateBounds(m_pathThisPc.bounds, mouseWorld);
	}
	else {
		m_pathThisPc.hover.reset();
	}

	for (std::size_t i = 0; i < m_pathDrives.size(); ++i) {
		if (m_view == ExplorerView::FolderView && m_currentDrive == static_cast<int>(i)) {
			m_pathDrives[i].hover.updateBounds(m_pathDrives[i].bounds, mouseWorld);
		}
		else {
			m_pathDrives[i].hover.reset();
		}
	}

	if (m_view == ExplorerView::ThisPC) {
		for (std::size_t i = 0; i < m_driveIcons.size(); ++i) {
			if (!m_driveIcons[i].sprite) continue;
			const bool completed = m_drives[i].fileDeleted;
			const sf::Texture& activeDefaultTex = completed
				? m_driveIcons[i].completedDefaultTex
				: m_driveIcons[i].uncompletedDefaultTex;
			HoverDetector& activeHover = completed
				? m_driveIcons[i].completedHover
				: m_driveIcons[i].uncompletedHover;
			HoverDetector& inactiveHover = completed
				? m_driveIcons[i].uncompletedHover
				: m_driveIcons[i].completedHover;
			inactiveHover.reset();

			if (m_drives[i].unlocked) {
				activeHover.updateSwap(*m_driveIcons[i].sprite, activeDefaultTex, mainWindow, true);
				m_driveIcons[i].sprite->setOrigin(sf::Vector2f(m_driveIcons[i].sprite->getTexture().getSize()) * 0.5f);
				m_driveIcons[i].sprite->setColor(sf::Color::White);
			}
			else {
				activeHover.resetSwap(*m_driveIcons[i].sprite, activeDefaultTex, true);
				m_driveIcons[i].sprite->setOrigin(sf::Vector2f(m_driveIcons[i].sprite->getTexture().getSize()) * 0.5f);
				m_driveIcons[i].sprite->setColor(sf::Color(185, 185, 185, 180));
			}
		}
	}
	else if (m_view == ExplorerView::DriveRoot) {
		if (m_currentDrive >= 0 && m_drives[m_currentDrive].hasFolder) {
			m_folderItem.hover.updateBounds(m_folderItem.bounds, mouseWorld);
		}
		else {
			m_folderItem.hover.reset();
		}
		if (m_currentDrive >= 0 && !m_drives[m_currentDrive].fileDeleted) {
			m_fileItem.hover.updateBounds(m_fileItem.bounds, mouseWorld);
		}
		else {
			m_fileItem.hover.reset();
		}
	}
	else if (m_view == ExplorerView::FolderView) {
		m_folderInnerFile.hover.updateBounds(m_folderInnerFile.bounds, mouseWorld);
	}

	if (m_contextWindow.isOpen()) {
		const sf::Vector2i ctxMouse = sf::Mouse::getPosition(m_contextWindow);
		const sf::Vector2f ctxWorld = m_contextWindow.mapPixelToCoords(ctxMouse);
		for (ContextMenuItem& item : m_contextItems) {
			if (!item.isSeparator) {
				item.hover.updateBounds(item.bounds, ctxWorld);
			}
		}
	}
}

void DriveExplorer::drawAddressBar(sf::RenderWindow& window) const {
	auto drawPill = [&](const PathPill& pill) {
		if (pill.hover.isHovered() && pill.hover.hasHoverPng()) {
			pill.hover.drawOverlay(window);
		}
		else if (pill.sprite) {
			window.draw(*pill.sprite);
		}
	};

	drawPill(m_pathThisPc);

	if (m_view == ExplorerView::DriveRoot || m_view == ExplorerView::FolderView) {
		if (m_pathChevronSprite) {
			window.draw(*m_pathChevronSprite);
		}
		if (m_currentDrive >= 0 && m_currentDrive < static_cast<int>(m_pathDrives.size())) {
			drawPill(m_pathDrives[m_currentDrive]);
		}
	}

	if (m_view == ExplorerView::FolderView && m_pathPasswordSprite) {
		window.draw(*m_pathPasswordSprite);
	}
}

void DriveExplorer::drawMain(sf::RenderWindow& mainWindow) const {
	mainWindow.draw(m_mainBg);
	drawAddressBar(mainWindow);

	if (m_view == ExplorerView::ThisPC) {
		for (const DriveIcon& icon : m_driveIcons) {
			if (icon.sprite) {
				mainWindow.draw(*icon.sprite);
			}
		}
	}
	else if (m_view == ExplorerView::DriveRoot) {
		if (m_currentDrive >= 0 && m_drives[m_currentDrive].hasFolder) {
			drawSpriteItem(mainWindow, m_folderItem);
		}

		if (m_currentDrive >= 0 && !m_drives[m_currentDrive].fileDeleted) {
			drawSpriteItem(mainWindow, m_fileItem);
		}
	}
	else if (m_view == ExplorerView::FolderView) {
		drawSpriteItem(mainWindow, m_folderInnerFile);
	}
}

void DriveExplorer::drawSpriteItem(sf::RenderWindow& window, const SpriteItem& item) const {
	if (item.hover.isHovered() && item.hover.hasHoverPng()) {
		item.hover.drawOverlay(window);
	}
	else if (item.normalSprite) {
		window.draw(*item.normalSprite);
	}
}

void DriveExplorer::drawContextMenu() {
	if (m_passwordDialog.isOpen()) {
		m_passwordDialog.render();
	}

	if (m_noteWindow.isOpen()) {
		const sf::Texture* noteTex = (m_noteDriveIndex == 0) ? &m_noteCDriveTex : &m_noteDDriveTex;
		m_noteWindow.clear(sf::Color(200, 210, 220));
		if (noteTex->getSize().x > 0u && noteTex->getSize().y > 0u) {
			sf::RectangleShape noteRect(sf::Vector2f(m_noteWindow.getSize()));
			noteRect.setTexture(noteTex, true);
			m_noteWindow.draw(noteRect);
		}
		m_noteWindow.display();
	}

	if (!m_contextWindow.isOpen()) return;

	const float menuScale = std::clamp(m_uiScale, 0.85f, 1.3f);
	const sf::Vector2f winSize(m_contextWindow.getSize());

	m_contextWindow.clear(sf::Color(249, 249, 249));

	// Outer crisp Windows border
	sf::RectangleShape border({ winSize.x - 2.f, winSize.y - 2.f });
	border.setPosition({ 1.f, 1.f });
	border.setFillColor(sf::Color(249, 249, 249));
	border.setOutlineColor(sf::Color(180, 180, 180));
	border.setOutlineThickness(1.f);
	m_contextWindow.draw(border);

	const unsigned int fontSize = static_cast<unsigned int>(std::max(12.f, 15.f * menuScale));

	for (const ContextMenuItem& item : m_contextItems) {
		if (item.isSeparator) {
			sf::RectangleShape line({ item.bounds.size.x - 16.f * menuScale, 1.f });
			line.setPosition({
				item.bounds.position.x + 8.f * menuScale,
				item.bounds.position.y + item.bounds.size.y * 0.5f
			});
			line.setFillColor(sf::Color(215, 215, 215));
			m_contextWindow.draw(line);
			continue;
		}

		if (item.hover.isHovered()) {
			sf::RectangleShape highlight(item.bounds.size);
			highlight.setPosition(item.bounds.position);
			highlight.setFillColor(sf::Color(229, 243, 255));
			highlight.setOutlineColor(sf::Color(153, 209, 255));
			highlight.setOutlineThickness(1.f);
			m_contextWindow.draw(highlight);
		}

		if (m_hasFont) {
			sf::Color textColor = item.isDelete
				? sf::Color(25, 25, 25)
				: (item.enabled ? sf::Color(35, 35, 35) : sf::Color(120, 120, 120));

			DrawLeftAlignedText(
				m_contextWindow,
				m_font,
				item.label,
				fontSize,
				textColor,
				{ item.bounds.position.x + 28.f * menuScale, item.bounds.position.y + item.bounds.size.y * 0.5f },
				item.isDelete ? sf::Text::Bold : sf::Text::Regular
			);
		}

		if (item.isDelete) {
			const float gx = item.bounds.position.x + 10.f * menuScale;
			const float gy = item.bounds.position.y + item.bounds.size.y * 0.5f - 6.f * menuScale;
			sf::RectangleShape lid({ 12.f * menuScale, 2.f * menuScale });
			lid.setPosition({ gx, gy });
			lid.setFillColor(sf::Color(185, 45, 45));
			m_contextWindow.draw(lid);

			sf::RectangleShape bin({ 9.f * menuScale, 9.f * menuScale });
			bin.setPosition({ gx + 1.5f * menuScale, gy + 3.f * menuScale });
			bin.setFillColor(sf::Color::Transparent);
			bin.setOutlineColor(sf::Color(185, 45, 45));
			bin.setOutlineThickness(1.5f);
			m_contextWindow.draw(bin);
		}
	}

	m_contextWindow.display();
}

void DriveExplorer::resetAllHovers() {
	for (std::size_t i = 0; i < m_driveIcons.size(); ++i) {
		DriveIcon& icon = m_driveIcons[i];
		if (icon.sprite) {
			const sf::Texture& activeDefaultTex = m_drives[i].fileDeleted
				? icon.completedDefaultTex
				: icon.uncompletedDefaultTex;
			icon.uncompletedHover.reset();
			icon.completedHover.reset();
			icon.sprite->setTexture(activeDefaultTex, true);
			icon.sprite->setOrigin(sf::Vector2f(icon.sprite->getTexture().getSize()) * 0.5f);
		}
	}
	m_pathThisPc.hover.reset();
	for (PathPill& pill : m_pathDrives) {
		pill.hover.reset();
	}
	m_folderItem.hover.reset();
	m_fileItem.hover.reset();
	m_folderInnerFile.hover.reset();
	for (ContextMenuItem& item : m_contextItems) {
		item.hover.reset();
	}
}

void DriveExplorer::closeContextMenu() {
	if (m_contextWindow.isOpen()) {
		m_contextWindow.close();
	}
	m_contextItems.clear();
	m_passwordDialog.close();
	m_passwordTargetDrive = -1;
	closePasswordNoteWindow();
}

bool DriveExplorer::isContextMenuOpen() const {
	return m_contextWindow.isOpen() || m_noteWindow.isOpen() || m_passwordDialog.isOpen();
}
