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

	void DrawCenteredText(
		sf::RenderWindow& window,
		const sf::Font& font,
		const std::string& str,
		unsigned int charSize,
		sf::Color color,
		sf::Vector2f center,
		sf::Text::Style style = sf::Text::Regular)
	{
		sf::Text text(font, str, charSize);
		text.setFillColor(color);
		text.setStyle(style);
		const sf::FloatRect lb = text.getLocalBounds();
		text.setOrigin({ lb.position.x + lb.size.x * 0.5f, lb.position.y + lb.size.y * 0.5f });
		text.setPosition(center);
		window.draw(text);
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

	bool ok = true;

	if (!m_thisPcTex.loadFromFile(desktopDir + "this pc.png")) {
		std::cerr << "Failed to load: " << desktopDir << "this pc.png" << std::endl;
		ok = false;
	}
	m_thisPcTex.setSmooth(true);

	if (!m_driveNormalTex.loadFromFile(desktopDir + "driver 1.png")) {
		std::cerr << "Failed to load: " << desktopDir << "driver 1.png" << std::endl;
		ok = false;
	}
	m_driveNormalTex.setSmooth(true);

	const std::string foldersDir = "Art/Desktop/Folders/";
	const std::string folderNormalPath = foldersDir + "PASSWORD.png";
	const std::string folderHoverPath  = foldersDir + "PASSWORD_With_OutLiner.png";
	const std::string fileNormalPath   = foldersDir + "ADMINISTRATOR.png";
	const std::string fileHoverPath    = foldersDir + "ADMINISTRATOR With Outliner.png";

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

	// Build the PASSWORD folder's text file sprites exclusively from Art/Desktop/Folders assets
	// (uses the document icon from ADMINISTRATOR.png and hover highlight from ADMINISTRATOR With Outliner.png,
	// without the baked-in "ADMINISTRATOR" text at the bottom so it reads as a text file)
	sf::Image adminImg;
	if (adminImg.loadFromFile(fileNormalPath)) {
		const unsigned int iconH = std::min(430u, adminImg.getSize().y);
		if (m_textFileNormalTex.loadFromImage(adminImg, false, sf::IntRect({ 0, 0 }, { static_cast<int>(adminImg.getSize().x), static_cast<int>(iconH) }))) {
			m_textFileNormalTex.setSmooth(true);
			m_folderInnerFile.normalSprite.emplace(m_textFileNormalTex);
		}
	}
	sf::Image adminHoverImg;
	if (adminHoverImg.loadFromFile(fileHoverPath)) {
		const sf::Vector2u hSize = adminHoverImg.getSize();
		if (hSize.x > 10u && hSize.y > 10u) {
			const sf::Color bg = adminHoverImg.getPixel({ 5u, 5u });
			const unsigned int clearStartY = std::min(468u, hSize.y);
			const unsigned int clearEndY = std::min(526u, hSize.y);
			for (unsigned int y = clearStartY; y < clearEndY; ++y) {
				for (unsigned int x = 5u; x < hSize.x - 5u; ++x) {
					adminHoverImg.setPixel({ x, y }, bg);
				}
			}
			if (m_textFileHoverTex.loadFromImage(adminHoverImg)) {
				m_textFileHoverTex.setSmooth(true);
				m_folderInnerFile.hoverSprite.emplace(m_textFileHoverTex);
			}
		}
	}
	if (!m_folderInnerFile.normalSprite) {
		m_folderInnerFile.normalSprite.emplace(m_fileNormalTex);
	}
	m_folderInnerFile.hoverSize = fileMetrics.hoverSize;
	m_folderInnerFile.contentOffset = fileMetrics.contentOffset;
	m_folderInnerFile.caption = "password.txt";

	m_thisPcBg.setSize(mainSize);
	m_thisPcBg.setTexture(&m_thisPcTex, true);

	// Load a standard Windows UI font for authentic File Explorer header & context menu text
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
	if (!m_hasFont) {
		std::cerr << "Warning: Could not load a Windows system font for DriveExplorer UI." << std::endl;
	}

	// Configure the 3 drives: 0 = C:, 1 = D:, 2 = E:
	// Start with only E: unlocked (single level, only ADMINISTRATOR file).
	// Deleting E:'s ADMINISTRATOR unlocks D: (Level 1 in D Drive -> PASSWORD folder + ADMINISTRATOR file).
	// Deleting D:'s ADMINISTRATOR unlocks C:.
	m_drives[0] = {
		"C:", "OS (C:)", "PASSWORD", "ADMINISTRATOR",
		"Art/Levels/C Drive/Level 1/", "Art/Levels/C Drive/Level 2/",
		true, false, false, false, false
	};
	m_drives[1] = {
		"D:", "Data (D:)", "PASSWORD", "ADMINISTRATOR",
		"Art/Levels/D Drive/Level 1/", "Art/Levels/D Drive/Level 2/",
		true, false, false, false, false
	};
	m_drives[2] = {
		"E:", "Local Disk (E:)", "", "ADMINISTRATOR",
		"Art/Levels/E Drive/Level 1/", "",
		false, true, false, false, false
	};

	m_driveIcons.clear();
	m_driveIcons.reserve(m_drives.size());
	for (std::size_t i = 0; i < m_drives.size(); ++i) {
		m_driveIcons.emplace_back(m_driveNormalTex);
		if (!m_driveIcons[i].hover.loadHoverPng(desktopDir + "driver 1 hoverd.png")) {
			std::cerr << "Failed to load: " << desktopDir << "driver 1 hoverd.png" << std::endl;
			ok = false;
		}
	}

	buildLayouts();
	return ok;
}

void DriveExplorer::buildLayouts() {
	// 1. This PC drive icons (exact same placement as before)
	const sf::Vector2f normalSize(m_driveNormalTex.getSize());
	const float startX = m_mainSize.x * 0.18f + (normalSize.x * m_uiScale) * 0.5f;
	const float rowY = m_mainSize.y * 0.19f + (normalSize.y * m_uiScale) * 0.5f;
	const float spacingX = 370.f * m_uiScale;

	for (std::size_t i = 0; i < m_driveIcons.size(); ++i) {
		m_driveIcons[i].sprite.setOrigin(normalSize * 0.5f);
		m_driveIcons[i].sprite.setScale({ m_uiScale, m_uiScale });
		m_driveIcons[i].sprite.setPosition({ startX + static_cast<float>(i) * spacingX, rowY });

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
				resetAllHovers();
			}
		});
	}

	// 2. Content area inside the File Explorer window
	const float contentLeft = m_mainSize.x * 0.17f;
	const float headerY = m_mainSize.y * 0.155f;

	m_backButtonBounds = sf::FloatRect(
		{ contentLeft, headerY },
		{ 140.f * m_uiScale, 42.f * m_uiScale }
	);
	m_backClick.setOnClick([this]() {
		closeContextMenu();
		resetAllHovers();
		if (m_view == ExplorerView::FolderView) {
			m_view = ExplorerView::DriveRoot;
		}
		else if (m_view == ExplorerView::DriveRoot) {
			m_view = ExplorerView::ThisPC;
			m_currentDrive = -1;
		}
	});

	// 3. Inside-Drive & Inside-Folder click handlers and layouts
	const float itemScale = 0.36f * m_uiScale;
	const float tilesTop = m_mainSize.y * 0.24f;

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
			resetAllHovers();
		}
	});

	layoutDriveRootItems();

	// 4. Inside-Folder layout (text file inside PASSWORD folder using Art/Desktop/Folders assets)
	m_folderInnerFile.bounds = sf::FloatRect({ contentLeft, tilesTop }, m_folderInnerFile.hoverSize * itemScale);
	if (m_folderInnerFile.normalSprite) {
		m_folderInnerFile.normalSprite->setScale({ itemScale, itemScale });
		m_folderInnerFile.normalSprite->setPosition(
			sf::Vector2f(contentLeft, tilesTop) + m_folderInnerFile.contentOffset * itemScale
		);
	}
	if (m_folderInnerFile.hoverSprite) {
		m_folderInnerFile.hoverSprite->setScale({ itemScale, itemScale });
		m_folderInnerFile.hoverSprite->setPosition({ contentLeft, tilesTop });
	}
}

void DriveExplorer::layoutDriveRootItems() {
	const float contentLeft = m_mainSize.x * 0.17f;
	const float itemScale = 0.36f * m_uiScale;
	const float tileW = m_folderItem.hoverSize.x * itemScale;
	const float tileGap = 45.f * m_uiScale;
	const float tilesTop = m_mainSize.y * 0.24f;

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

	if (m_view == ExplorerView::ThisPC) {
		for (std::size_t i = 0; i < m_driveIcons.size(); ++i) {
			if (m_drives[i].unlocked) {
				if (m_driveIcons[i].click.handleEvent(event, m_driveIcons[i].sprite, mainWindow)) {
					break;
				}
			}
		}
	}
	else if (m_view == ExplorerView::DriveRoot) {
		if (m_backClick.handleEventBounds(event, m_backButtonBounds, mainWindow)) {
			return m_pendingLaunch;
		}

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
		m_backClick.handleEventBounds(event, m_backButtonBounds, mainWindow);
	}

	return m_pendingLaunch;
}

void DriveExplorer::openContextMenu(sf::RenderWindow& mainWindow, sf::Vector2i desktopClickPos) {
	closeContextMenu();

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

	m_contextItems.clear();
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
	if (!m_contextWindow.isOpen()) return;

	while (const auto event = m_contextWindow.pollEvent()) {
		if (event->is<sf::Event::Closed>()) {
			closeContextMenu();
			return;
		}
		else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
			if (keyPressed->code == sf::Keyboard::Key::Escape) {
				closeContextMenu();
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
			if (shouldDelete) {
				deleteCurrentDriveFile();
			}
			closeContextMenu();
			mainWindow.requestFocus();
			return;
		}
	}
}

void DriveExplorer::deleteCurrentDriveFile() {
	if (m_currentDrive < 0 || m_currentDrive >= static_cast<int>(m_drives.size())) return;

	DriveState& d = m_drives[m_currentDrive];
	if (d.fileDeleted) return;

	d.fileDeleted = true;
	m_fileItem.hover.reset();

	// Deleting the drive's file completes the drive and unlocks the next drive (E -> D -> C)
	if (m_currentDrive - 1 >= 0) {
		m_drives[m_currentDrive - 1].unlocked = true;
	}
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

	closeContextMenu();
	resetAllHovers();
}

void DriveExplorer::update(const sf::RenderWindow& mainWindow) {
	const sf::Vector2i mousePixel = sf::Mouse::getPosition(mainWindow);
	const sf::Vector2f mouseWorld = mainWindow.mapPixelToCoords(mousePixel);

	if (m_view == ExplorerView::ThisPC) {
		for (std::size_t i = 0; i < m_driveIcons.size(); ++i) {
			if (m_drives[i].unlocked) {
				m_driveIcons[i].hover.updateSwap(m_driveIcons[i].sprite, m_driveNormalTex, mainWindow, true);
				m_driveIcons[i].sprite.setOrigin(sf::Vector2f(m_driveIcons[i].sprite.getTexture().getSize()) * 0.5f);
				m_driveIcons[i].sprite.setColor(sf::Color::White);
			}
			else {
				m_driveIcons[i].hover.resetSwap(m_driveIcons[i].sprite, m_driveNormalTex, true);
				m_driveIcons[i].sprite.setOrigin(sf::Vector2f(m_driveIcons[i].sprite.getTexture().getSize()) * 0.5f);
				m_driveIcons[i].sprite.setColor(sf::Color(175, 175, 175, 185));
			}
		}
	}
	else if (m_view == ExplorerView::DriveRoot) {
		m_backHover.updateBounds(m_backButtonBounds, mouseWorld);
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
		m_backHover.updateBounds(m_backButtonBounds, mouseWorld);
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

void DriveExplorer::drawMain(sf::RenderWindow& mainWindow) const {
	mainWindow.draw(m_thisPcBg);

	if (m_view == ExplorerView::ThisPC) {
		for (std::size_t i = 0; i < m_driveIcons.size(); ++i) {
			mainWindow.draw(m_driveIcons[i].sprite);

			if (m_hasFont) {
				const sf::FloatRect gb = m_driveIcons[i].sprite.getGlobalBounds();
				const DriveState& d = m_drives[i];
				std::string status = d.fileDeleted ? "Completed" : (d.unlocked ? "Open" : "Locked");
				sf::Color statusColor = d.fileDeleted
					? sf::Color(35, 130, 55)
					: (d.unlocked ? sf::Color(30, 100, 175) : sf::Color(130, 130, 130));

				const unsigned int labelSize = static_cast<unsigned int>(std::max(13.f, 17.f * m_uiScale));
				DrawCenteredText(
					mainWindow,
					m_font,
					d.displayName + " - " + status,
					labelSize,
					statusColor,
					{ gb.position.x + gb.size.x * 0.5f, gb.position.y + gb.size.y + 18.f * m_uiScale },
					sf::Text::Bold
				);
			}
		}
	}
	else if (m_view == ExplorerView::DriveRoot) {
		drawHeaderBar(mainWindow);
		if (m_currentDrive >= 0 && m_drives[m_currentDrive].hasFolder) {
			drawSpriteItem(mainWindow, m_folderItem);
		}

		if (m_currentDrive >= 0 && !m_drives[m_currentDrive].fileDeleted) {
			drawSpriteItem(mainWindow, m_fileItem);
		}
	}
	else if (m_view == ExplorerView::FolderView) {
		drawHeaderBar(mainWindow);
		drawSpriteItem(mainWindow, m_folderInnerFile);
	}
}

void DriveExplorer::drawSpriteItem(sf::RenderWindow& window, const SpriteItem& item) const {
	if (item.hover.isHovered()) {
		if (item.hoverSprite) {
			window.draw(*item.hoverSprite);
		}
		else if (item.hover.hasHoverPng()) {
			item.hover.drawOverlay(window);
		}
		else if (item.normalSprite) {
			window.draw(*item.normalSprite);
		}
	}
	else if (item.normalSprite) {
		window.draw(*item.normalSprite);
	}

	if (!item.caption.empty() && m_hasFont) {
		const unsigned int fontSize = static_cast<unsigned int>(std::max(14.f, 19.f * m_uiScale));
		const float captionX = item.bounds.position.x + item.bounds.size.x * 0.5f;
		const float captionY = item.bounds.position.y + item.bounds.size.y * 0.92f;
		DrawCenteredText(window, m_font, item.caption, fontSize, sf::Color(20, 20, 20), { captionX, captionY }, sf::Text::Bold);
	}
}

void DriveExplorer::drawContextMenu() {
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

		// Subtle Windows trash icon indicator on the Delete row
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

void DriveExplorer::drawHeaderBar(sf::RenderWindow& window) const {
	// Back button
	sf::RectangleShape backRect(m_backButtonBounds.size);
	backRect.setPosition(m_backButtonBounds.position);
	if (m_backHover.isHovered()) {
		backRect.setFillColor(sf::Color(229, 243, 255));
		backRect.setOutlineColor(sf::Color(153, 209, 255));
	}
	else {
		backRect.setFillColor(sf::Color(248, 245, 224));
		backRect.setOutlineColor(sf::Color(195, 190, 165));
	}
	backRect.setOutlineThickness(1.5f);
	window.draw(backRect);

	const unsigned int fontSize = static_cast<unsigned int>(std::max(14.f, 18.f * m_uiScale));

	if (m_hasFont) {
		const std::string backLabel = (m_view == ExplorerView::FolderView && m_currentDrive >= 0)
			? ("<  " + m_drives[m_currentDrive].letter)
			: "<  This PC";

		DrawCenteredText(
			window,
			m_font,
			backLabel,
			fontSize,
			sf::Color(40, 40, 40),
			{
				m_backButtonBounds.position.x + m_backButtonBounds.size.x * 0.5f,
				m_backButtonBounds.position.y + m_backButtonBounds.size.y * 0.5f
			},
			sf::Text::Bold
		);

		// Breadcrumb path bar
		std::string breadcrumb = "This PC";
		if (m_currentDrive >= 0 && m_currentDrive < static_cast<int>(m_drives.size())) {
			const DriveState& d = m_drives[m_currentDrive];
			breadcrumb += "   >   " + d.displayName;
			if (m_view == ExplorerView::FolderView) {
				breadcrumb += "   >   " + d.folderName;
			}
			if (d.fileDeleted) {
				breadcrumb += "   [Drive Completed]";
			}
		}

		const float crumbX = m_backButtonBounds.position.x + m_backButtonBounds.size.x + 22.f * m_uiScale;
		const float crumbY = m_backButtonBounds.position.y + m_backButtonBounds.size.y * 0.5f;
		const sf::Color crumbColor = (m_currentDrive >= 0 && m_drives[m_currentDrive].fileDeleted)
			? sf::Color(30, 125, 50)
			: sf::Color(55, 55, 55);

		DrawLeftAlignedText(window, m_font, breadcrumb, fontSize, crumbColor, { crumbX, crumbY }, sf::Text::Bold);
	}
}

void DriveExplorer::resetAllHovers() {
	for (DriveIcon& icon : m_driveIcons) {
		icon.hover.resetSwap(icon.sprite, m_driveNormalTex, true);
		icon.sprite.setOrigin(sf::Vector2f(icon.sprite.getTexture().getSize()) * 0.5f);
	}
	m_backHover.reset();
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
}

bool DriveExplorer::isContextMenuOpen() const {
	return m_contextWindow.isOpen();
}
