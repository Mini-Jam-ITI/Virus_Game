#include <iostream>
#include <SFML/Graphics.hpp>
#include <math.h>
#include <cmath>
#include <array> 

#include "WindowRecognition.h"
#include "Window.h"
#include "Player.h"
#include "ClickDetector.hpp"
#include "HoverDetector.hpp"
#include "MainMenu.h"

using namespace sf;
using namespace std;

const float M_PI = 3.14159265358979323846;
constexpr float PPM = 100.0f;

struct Vec2 {
	float x, y;

	// Construction
	Vec2(float x = 0, float y = 0) : x(x), y(y) {}

	// Arithmetic operators
	Vec2 operator+(const Vec2& o) const { return { x + o.x, y + o.y }; }
	Vec2 operator-(const Vec2& o) const { return { x - o.x, y - o.y }; }
	Vec2 operator*(float s)       const { return { x * s, y * s }; }
	Vec2& operator+=(const Vec2& o) { x += o.x; y += o.y; return *this; }
	Vec2& operator-=(const Vec2& o) { x -= o.x; y -= o.y; return *this; }

	// Length and normalization
	float LengthSq() const { return x * x + y * y; }
	float Length()   const { return std::sqrt(LengthSq()); }
	Vec2  Normalized() const {
		float len = Length();
		return len > 0.0001f ? Vec2{ x / len, y / len } : Vec2{};
	}

	// Dot product: >0 same dir, =0 perp, <0 opposite
	float Dot(const Vec2& o) const { return x * o.x + y * o.y; }
	float Cross(const Vec2& o) const { return x * o.y - y * o.x; }
};

struct RigidBody {
	Vec2 prevPosition;
	Vec2 position;
	Vec2 velocity;
	Vec2 acceleration;
	Vec2 forceAccum;
	float mass, invMass;
	float restitution = 0.6f;
	float linearDamping = 0.99f;

	// Angular
	float angle = 0.f;
	float angularVelocity = 0.f;
	float torqueAccum = 0.f;
	float lastTorque = 0.f;
	float inertia, invInertia;

	void AddForce(Vec2 f) { forceAccum += f; }
	void AddForceAtPoint(Vec2 f, Vec2 point) {
		forceAccum += f;
		Vec2 r = point - position;
		torqueAccum += r.Cross(f);
	}
	void ApplyDownwardForceAtPoint(Vec2 worldClickPoint, float downwardMagnitude) {
		Vec2 r = worldClickPoint - position;

		if (std::abs(r.x) < 3.0f) {
			r.x = 0.0f;
		}

		Vec2 F = { 0.0f, downwardMagnitude };
		float torque = r.Cross(F);
		AddTorque(torque);
	}
	void SetInertia(float I) {
		inertia = I;
		invInertia = (I != 0.0f) ? 1.0f / I : 0.0f;
	}

	void AddTorque(float t) {
		torqueAccum += t;
		lastTorque = t;
	}
};

struct AABB {
	Vec2 min, max;
	AABB(Vec2 min, Vec2 max) {
		this->min = min;
		this->max = max;
	}
};

constexpr float FIXED_DT = 1.0f / 60.0f;
constexpr float GROUNDY = 560.0f;
constexpr float RADIUS = 15.f;

vector<RigidBody> bodies;

void ApplyForces(RigidBody& b, float dt) {
	if (b.invMass == 0.f) return;

	b.AddForce({ 0.f, b.mass * 9.81f });

	const float k = 0.02f;
	b.AddForce(b.velocity * -k);

	Vec2 accel = b.forceAccum * b.invMass;
	b.velocity += accel * dt;
	b.position += b.velocity * dt;

	b.velocity = b.velocity * b.linearDamping;

	b.forceAccum = {};
}

float BounceVelocity(float impactVel, float e) {
	return -impactVel * e;
}

void ApplyImpulse(RigidBody& a, RigidBody& b, Vec2 impulse) {
	a.velocity += impulse * a.invMass;
	b.velocity -= impulse * b.invMass;
}

void IntegrateRigidBody(RigidBody& b, float dt) {
	if (b.invMass == 0.f) return;

	Vec2 accel = b.forceAccum * b.invMass;
	b.velocity += accel * dt;
	b.position += b.velocity * dt;

	float angAccel = b.torqueAccum * b.invInertia;
	b.angularVelocity += angAccel * dt;
	b.angle += b.angularVelocity * dt;

	b.forceAccum = {};
	b.torqueAccum = 0.f;
}

float RectInertia(float m, float w, float h) {
	return m * (w * w + h * h) / 12.0f;
}

void PhysicsStep(float dt) {
	for (auto& body : bodies) {
		body.prevPosition = body.position;
		ApplyForces(body, dt);

		if (body.position.y + RADIUS > GROUNDY && body.velocity.y > 0) {
			body.position.y = GROUNDY - RADIUS;
			body.velocity.y = BounceVelocity(body.velocity.y, body.restitution);
		}
	}
}

void Render(RenderWindow& window, vector<RectangleShape>& shapes, float alpha) {
	window.clear(Color(30, 30, 30));
	for (size_t i = 0; i < bodies.size(); i++)
	{
		float renderX = bodies[i].prevPosition.x + (bodies[i].position.x - bodies[i].prevPosition.x) * alpha;
		float renderY = bodies[i].prevPosition.y + (bodies[i].position.y - bodies[i].prevPosition.y) * alpha;
		shapes[i].setPosition(Vector2f{ renderX, renderY });
		window.draw(shapes[i]);
	}
	window.display();
}

bool checkCollision(Vector2f c1, float r1, Vector2f c2, float r2) {
	float dx = c2.x - c1.x;
	float dy = c2.y - c1.y;
	float distSq = dx * dx + dy * dy;
	float radiusSum = r1 + r2;
	return distSq < radiusSum * radiusSum;
}

bool CircleCircle(Vec2 p1, float r1, Vec2 p2, float r2) {
	float dist2 = (p2 - p1).LengthSq();
	float rSum = r1 + r2;
	return dist2 <= rSum * rSum;
}

bool AABBvsAABB(const AABB& a, const AABB& b) {
	if (a.max.x < b.min.x || a.min.x > b.max.x) return false;
	if (a.max.y < b.min.y || a.min.y > b.max.y) return false;
	return true;
}

bool CircleAABB(Vec2 c, float r, const AABB& b) {
	Vec2 closest = {
		clamp(c.x, b.min.x, b.max.x),
		clamp(c.y, b.min.y, b.max.y)
	};
	return (closest - c).LengthSq() <= r * r;
}
//__________________________________________________________________________________________________

struct LevelAssets {
	sf::Texture bgTexture;
	std::vector<sf::Texture> levelTextures;
	std::vector<sf::Image> levelImages;
	std::vector<sf::Texture> levelHitboxOutlines;
};

sf::Image BuildHitboxOutline(const sf::Image& src, unsigned int thickness = 2) {
	sf::Vector2u size = src.getSize();
	sf::Image outline(size, sf::Color::Transparent);
	if (size.x == 0 || size.y == 0) return outline;

	auto isSolid = [&](int x, int y) {
		if (x < 0 || y < 0 || x >= static_cast<int>(size.x) || y >= static_cast<int>(size.y)) {
			return false;
		}
		return src.getPixel({ static_cast<unsigned int>(x), static_cast<unsigned int>(y) }).a > 128;
	};

	const int t = static_cast<int>(thickness);
	for (unsigned int y = 0; y < size.y; ++y) {
		for (unsigned int x = 0; x < size.x; ++x) {
			if (!isSolid(static_cast<int>(x), static_cast<int>(y))) continue;

			bool onEdge = false;
			for (int dy = -t; dy <= t && !onEdge; ++dy) {
				for (int dx = -t; dx <= t; ++dx) {
					if (dx == 0 && dy == 0) continue;
					if (!isSolid(static_cast<int>(x) + dx, static_cast<int>(y) + dy)) {
						onEdge = true;
						break;
					}
				}
			}

			if (onEdge) {
				outline.setPixel({ x, y }, sf::Color::Red);
			}
		}
	}

	return outline;
}

void LoadLevel(LevelAssets& level, const std::string& levelDir, std::size_t windowCount) {
	if (!level.bgTexture.loadFromFile(levelDir + "bg.png")) {
		cerr << "Failed to load: " << levelDir << "bg.png" << endl;
	}
	level.bgTexture.setSmooth(true);

	level.levelImages.resize(windowCount);
	level.levelTextures.resize(windowCount);
	level.levelHitboxOutlines.resize(windowCount);
	for (std::size_t i = 0; i < windowCount; ++i) {
		std::string path = levelDir + std::to_string(i + 1) + ".png";
		if (!level.levelImages[i].loadFromFile(path)) {
			cerr << "Failed to load: " << path << endl;
			continue;
		}
		if (!level.levelTextures[i].loadFromImage(level.levelImages[i])) {
			cerr << "Failed to create texture from: " << path << endl;
		}
		level.levelTextures[i].setSmooth(true);

		sf::Image outlineImg = BuildHitboxOutline(level.levelImages[i], 2);
		if (!level.levelHitboxOutlines[i].loadFromImage(outlineImg)) {
			cerr << "Failed to create hitbox outline for: " << path << endl;
		}
	}
}

bool HitsLevelSolid(
	const sf::RenderWindow& win,
	std::size_t winIndex,
	const LevelAssets& level,
	const sf::FloatRect& desktopHitbox)
{
	if (winIndex >= level.levelImages.size()) return false;

	const sf::Image& img = level.levelImages[winIndex];
	sf::Vector2u texSize = img.getSize();
	if (texSize.x == 0 || texSize.y == 0) return false;

	sf::Vector2f winPos(win.getPosition());
	sf::Vector2f winSize(win.getSize());

	float scale = winSize.x / static_cast<float>(texSize.x);
	float drawHeight = static_cast<float>(texSize.y) * scale;
	float imgTopLocalY = winSize.y - drawHeight;

	float left = desktopHitbox.position.x - winPos.x;
	float top = desktopHitbox.position.y - winPos.y;
	float right = left + desktopHitbox.size.x;
	float bottom = top + desktopHitbox.size.y;

	int x0 = std::max(0, static_cast<int>(std::floor(left / scale)));
	int x1 = std::min(static_cast<int>(texSize.x) - 1, static_cast<int>(std::floor(right / scale)));
	int y0 = std::max(0, static_cast<int>(std::floor((top - imgTopLocalY) / scale)));
	int y1 = std::min(static_cast<int>(texSize.y) - 1, static_cast<int>(std::floor((bottom - imgTopLocalY) /
		scale)));

	if (x0 > x1 || y0 > y1) return false;

	for (int y = y0; y <= y1; y += 2) {
		for (int x = x0; x <= x1; x += 2) {
			if (img.getPixel({ static_cast<unsigned int>(x), static_cast<unsigned int>(y) }).a > 128) {
				return true;
			}
		}
	}
	
	for (int x = x0; x <= x1; x += 2) {
		if (img.getPixel({ static_cast<unsigned int>(x), static_cast<unsigned int>(y1) }).a > 128) {
			return true;
		}
	}
	for (int y = y0; y <= y1; y += 2) {
		if (img.getPixel({ static_cast<unsigned int>(x1), static_cast<unsigned int>(y) }).a > 128) {
			return true;
		}
	}

	return false;
}

struct FireGoal {
	std::array<sf::Texture, 3> frames;
	std::size_t currentFrame = 0;
	float timer = 0.f;
	float frameDuration = 0.12f;
	sf::Vector2f size{ 65.f, 100.f };
	sf::Vector2f localPos{ 0.f, 0.f };

	void load(const std::string& fireDir) {
		for (std::size_t i = 0; i < frames.size(); ++i) {
			std::string path = fireDir + std::to_string(i + 1) + ".png";
			if (!frames[i].loadFromFile(path)) {
				cerr << "Failed to load fire frame: " << path << endl;
			}
			frames[i].setSmooth(true);
		}
	}

	void update(float dt) {
		timer += dt;
		while (timer >= frameDuration) {
			timer -= frameDuration;
			currentFrame = (currentFrame + 1) % frames.size();
		}
	}

	void placeAtEndOfLastWindow(const sf::RenderWindow& lastWin, const LevelAssets& level, std::size_t lastIndex) {
		sf::Vector2f winSize(lastWin.getSize());
		float x = winSize.x - size.x - 16.f;
		float floorY = winSize.y;

		if (lastIndex < level.levelImages.size()) {
			const sf::Image& img = level.levelImages[lastIndex];
			sf::Vector2u texSize = img.getSize();
			if (texSize.x > 0 && texSize.y > 0) {
				float scale = winSize.x / static_cast<float>(texSize.x);
				float drawHeight = static_cast<float>(texSize.y) * scale;
				float imgTopLocalY = winSize.y - drawHeight;

				unsigned int sampleX = static_cast<unsigned int>(
					std::clamp((x + size.x * 0.5f) / scale, 0.f, static_cast<float>(texSize.x - 1))
				);

				int y = static_cast<int>(texSize.y) - 1;
				while (y >= 0 && img.getPixel({ sampleX, static_cast<unsigned int>(y) }).a > 128) {
					--y;
				}
				floorY = imgTopLocalY + static_cast<float>(y + 1) * scale;
			}
		}

		localPos = { x, floorY - size.y };
	}

	sf::FloatRect getDesktopHitbox(const sf::RenderWindow& lastWin) const {
		sf::Vector2f winPos(lastWin.getPosition());
		return sf::FloatRect(winPos + localPos, size);
	}
};

void RenderLevel(
	std::vector<sf::RenderWindow>& windows,
	const LevelAssets& level,
	sf::RenderWindow* currentWindow,
	const Player& player,
	const FireGoal& fire)
{
	for (std::size_t i = 0; i < windows.size(); ++i) {
		sf::RenderWindow& win = windows[i];
		if (!win.isOpen()) continue;

		win.clear(sf::Color(30, 30, 30));

		win.setView(win.getDefaultView());
		sf::Vector2f winSize(win.getSize());

		sf::RectangleShape bgRect(winSize);
		bgRect.setTexture(&level.bgTexture, true);
		win.draw(bgRect);

		if (i < level.levelTextures.size()) {
			sf::Vector2u texSize = level.levelTextures[i].getSize();
			if (texSize.x > 0 && texSize.y > 0) {
				float scale = winSize.x / static_cast<float>(texSize.x);
				float drawHeight = static_cast<float>(texSize.y) * scale;

				sf::RectangleShape levelRect({ winSize.x, drawHeight });
				levelRect.setTexture(&level.levelTextures[i], true);
				levelRect.setPosition({ 0.f, winSize.y - drawHeight });
				win.draw(levelRect);

				if (i < level.levelHitboxOutlines.size() && level.levelHitboxOutlines[i].getSize().x > 0) {
					sf::RectangleShape outlineRect({ winSize.x, drawHeight });
					outlineRect.setTexture(&level.levelHitboxOutlines[i], true);
					outlineRect.setPosition({ 0.f, winSize.y - drawHeight });
					win.draw(outlineRect);
				}
			}
		}

		if (i == windows.size() - 1 && fire.frames[fire.currentFrame].getSize().x > 0) {
			sf::RectangleShape fireRect(fire.size);
			fireRect.setTexture(&fire.frames[fire.currentFrame], true);
			fireRect.setPosition(fire.localPos);
			win.draw(fireRect);

			sf::RectangleShape fireHitboxOutline(fire.size);
			fireHitboxOutline.setPosition(fire.localPos);
			fireHitboxOutline.setFillColor(sf::Color::Transparent);
			fireHitboxOutline.setOutlineColor(sf::Color::Red);
			fireHitboxOutline.setOutlineThickness(2.f);
			win.draw(fireHitboxOutline);
		}

		sf::FloatRect desktopRect(
			sf::Vector2f(win.getPosition()),
			winSize
		);
		win.setView(sf::View(desktopRect));

		if (&win == currentWindow) {
			player.draw(win);

			sf::FloatRect hb = player.getHitbox();
			sf::RectangleShape playerHitboxOutline(hb.size);
			playerHitboxOutline.setPosition(hb.position);
			playerHitboxOutline.setFillColor(sf::Color::Transparent);
			playerHitboxOutline.setOutlineColor(sf::Color::Red);
			playerHitboxOutline.setOutlineThickness(2.f);
			win.draw(playerHitboxOutline);
		}
		win.display();
	}
}

void SpawnPlayerInWindow0(
	std::vector<sf::RenderWindow>& windows,
	Player& player,
	sf::RenderWindow*& currentWindow,
	sf::Vector2i& lastWindowPos,
	bool& allowWindowSwitch)
{
	if (windows.empty()) return;

	currentWindow = &windows[0];
	SetLockedWindow(currentWindow);
	currentWindow->requestFocus();
	lastWindowPos = currentWindow->getPosition();
	allowWindowSwitch = false;

	sf::Vector2f winPos(currentWindow->getPosition());
	sf::Vector2f winSize(currentWindow->getSize());
	sf::Vector2f playerSize = player.getSize();

	sf::Vector2f spawnPos(
		winPos.x + (winSize.x - playerSize.x) * 0.5f,
		winPos.y + 80.f
	);

	player.setPosition(spawnPos);
	player.setVelocityY(0.f);
	player.setGrounded(false);
}

int main() {
	// Borderless fullscreen main window so AntiVirus windows can pop up cleanly on top
	sf::RenderWindow mainWindow(
		sf::VideoMode::getDesktopMode(),
		"Virus Game",
		sf::Style::None
	);
	mainWindow.setPosition({ 0, 0 });
	mainWindow.setFramerateLimit(60);

	std::vector<sf::RenderWindow> windows;
	sf::RenderWindow* currentWindow = nullptr;
	sf::Vector2i lastWindowPos(0, 0);
	bool allowWindowSwitch = false;
	int activeDrive = -1; // -1 = none open, 2 = E:, 1 = D:, 0 = C:

	sf::Vector2f playerSize(80.f, 70.f);
	Player player({ 0.f, 0.f }, playerSize, 300.f);
	if (!player.loadTexture("Art/Characters/hero.png")) {
		cerr << "Failed to load player texture: Art/Characters/hero.png" << endl;
	}

	LevelAssets currentLevel;
	FireGoal fireGoal;
	fireGoal.load("Art/Animation/Fire/");

	// Desktop "This PC" background and clickable drive icon
	const std::string desktopDir = "Art/Desktop/This PC/";

	sf::Texture thisPcTex;
	if (!thisPcTex.loadFromFile(desktopDir + "this pc.png")) {
		cerr << "Failed to load: " << desktopDir << "this pc.png" << endl;
	}
	thisPcTex.setSmooth(true);

	sf::Texture driveNormalTex;
	if (!driveNormalTex.loadFromFile(desktopDir + "driver 1.png")) {
		cerr << "Failed to load: " << desktopDir << "driver 1.png" << endl;
	}
	driveNormalTex.setSmooth(true);

	sf::Vector2f mainSize(mainWindow.getSize());

	enum class ScreenState {
		MainMenu,
		Desktop
	};
	ScreenState screenState = ScreenState::MainMenu;

	MainMenu mainMenu;
	mainMenu.load("Art/menu_assets/", mainSize);

	sf::RectangleShape thisPcBg(mainSize);
	thisPcBg.setTexture(&thisPcTex, true);

	struct DriveIcon {
		sf::Sprite sprite;
		HoverDetector hover;
		ClickDetector click;
		bool clickable = false;

		explicit DriveIcon(const sf::Texture& tex)
			: sprite(tex), click(sf::Mouse::Button::Left) {}
	};

	float uiScale = mainSize.x / 1755.f;
	sf::Vector2f normalSize(driveNormalTex.getSize());
	float startX = mainSize.x * 0.18f + (normalSize.x * uiScale) * 0.5f;
	float rowY = mainSize.y * 0.19f + (normalSize.y * uiScale) * 0.5f;
	float spacingX = 370.f * uiScale; // wider than hovered width (319px) so icons never overlap

	// 0 = C:, 1 = D:, 2 = E:
	std::array<DriveIcon, 3> drives = {
		DriveIcon(driveNormalTex),
		DriveIcon(driveNormalTex),
		DriveIcon(driveNormalTex)
	};

	for (std::size_t i = 0; i < drives.size(); ++i) {
		drives[i].sprite.setOrigin(normalSize * 0.5f);
		drives[i].sprite.setScale({ uiScale, uiScale });
		drives[i].sprite.setPosition({ startX + static_cast<float>(i) * spacingX, rowY });

		if (!drives[i].hover.loadHoverPng(desktopDir + "driver 1 hoverd.png")) {
			cerr << "Failed to load: " << desktopDir << "driver 1 hoverd.png" << endl;
		}
	}

	auto resetAllDriveHovers = [&]() {
		for (DriveIcon& drive : drives) {
			drive.hover.resetSwap(drive.sprite, driveNormalTex, true);
			drive.sprite.setOrigin(sf::Vector2f(drive.sprite.getTexture().getSize()) * 0.5f);
		}
	};

	auto openDriveLevel = [&](int driveIndex, const std::string& levelDir, const std::vector<std::string>& titles) {
		if (activeDrive != -1) return;
		activeDrive = driveIndex;

		resetAllDriveHovers();

		// Use the drive's own art folder if it exists; fall back to E Drive Level 1 until added
		std::string dirToLoad = std::filesystem::exists(levelDir + "bg.png")
			? levelDir
			: "Art/Levels/E Drive/Level 1/";

		windows = createRandomWindows(titles.size(), titles, { 500u, 500u });
		for (sf::RenderWindow& win : windows) {
			SetWindowOwner(win, mainWindow);
		}

		LoadLevel(currentLevel, dirToLoad, windows.size());
		SpawnPlayerInWindow0(windows, player, currentWindow, lastWindowPos, allowWindowSwitch);

		fireGoal.currentFrame = 0;
		fireGoal.timer = 0.f;
		fireGoal.placeAtEndOfLastWindow(windows.back(), currentLevel, windows.size() - 1);
	};

	// Start with only E: (2) clickable; completing E: unlocks D: (1), completing D: unlocks C: (0)
	drives[0].clickable = false;
	drives[0].click.setOnClick([&]() {
		openDriveLevel(0, "Art/Levels/C Drive/Level 1/", { "C Drive 1", "C Drive 2", "C Drive 3", "C Drive 4" });
	});

	drives[1].clickable = false;
	drives[1].click.setOnClick([&]() {
		openDriveLevel(1, "Art/Levels/D Drive/Level 1/", { "D Drive 1", "D Drive 2", "D Drive 3", "D Drive 4" });
	});

	drives[2].clickable = true;
	drives[2].click.setOnClick([&]() {
		openDriveLevel(2, "Art/Levels/E Drive/Level 1/", { "AntiVirus 1", "AntiVirus 2", "AntiVirus 3", "AntiVirus 4" });
	});

	sf::Clock clock;

	while (mainWindow.isOpen()) {
		// Poll main fullscreen window events
		while (const auto event = mainWindow.pollEvent()) {
			if (event->is<sf::Event::Closed>()) {
				mainWindow.close();
			}
			else if (event->is<sf::Event::MouseLeft>()) {
				if (screenState == ScreenState::MainMenu) {
					mainMenu.resetHover();
				}
				else {
					resetAllDriveHovers();
				}
			}
			else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
				if (keyPressed->code == sf::Keyboard::Key::Escape) {
					mainWindow.close();
				}
			}

			if (screenState == ScreenState::MainMenu) {
				MenuAction action = mainMenu.handleEvent(*event, mainWindow);
				if (action == MenuAction::Play) {
					mainMenu.resetHover();
					screenState = ScreenState::Desktop;
				}
				else if (action == MenuAction::Exit) {
					mainWindow.close();
				}
			}
			else if (activeDrive == -1) {
				for (DriveIcon& drive : drives) {
					if (drive.clickable) {
						drive.click.handleEvent(*event, drive.sprite, mainWindow);
					}
				}
			}
		}

		if (!mainWindow.isOpen()) break;

		if (screenState == ScreenState::MainMenu) {
			clock.restart();
			mainMenu.update(mainWindow);

			mainWindow.clear(sf::Color(0, 0, 0));
			mainMenu.draw(mainWindow);
			mainWindow.display();
			continue;
		}

		// Poll AntiVirus windows events
		for (sf::RenderWindow& win : windows) {
			if (!win.isOpen()) continue;

			while (const auto event = win.pollEvent()) {
				if (event->is<sf::Event::Closed>()) {
					win.close();
				}
				else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
					if (keyPressed->code == sf::Keyboard::Key::Escape) {
						mainWindow.close();
					}
				}
			}
		}

		if (!mainWindow.isOpen()) break;

		// If user manually closed all level windows, return to main screen
		if (activeDrive != -1) {
			bool anySubOpen = false;
			for (const sf::RenderWindow& win : windows) {
				if (win.isOpen()) {
					anySubOpen = true;
					break;
				}
			}
			if (!anySubOpen) {
				SetLockedWindow(nullptr);
				windows.clear();
				currentWindow = nullptr;
				activeDrive = -1;
				mainWindow.requestFocus();
			}
		}

		float dt = std::min(clock.restart().asSeconds(), 0.05f);

		// Update hover state on main fullscreen window
		if (activeDrive == -1) {
			for (DriveIcon& drive : drives) {
				drive.hover.updateSwap(drive.sprite, driveNormalTex, mainWindow, true);
				drive.sprite.setOrigin(sf::Vector2f(drive.sprite.getTexture().getSize()) * 0.5f);
			}
		}

		// Render main fullscreen window
		mainWindow.clear(sf::Color(20, 20, 30));
		mainWindow.draw(thisPcBg);
		for (const DriveIcon& drive : drives) {
			mainWindow.draw(drive.sprite);
		}
		mainWindow.display();

		if (activeDrive == -1) continue;

		// Animate the fire goal
		fireGoal.update(dt);

		// If the user drags the current window, keep the player moving with it
		if (currentWindow && currentWindow->isOpen()) {
			sf::Vector2i winPos = currentWindow->getPosition();
			if (winPos != lastWindowPos) {
				player.move(sf::Vector2f(winPos - lastWindowPos));
				lastWindowPos = winPos;
			}
		}

		// Update
		float horiz = player.getHorizontalInput();
		if (horiz > 0.f) player.setFacingRight(true);
		else if (horiz < 0.f) player.setFacingRight(false);

		bool tryingToMove = (horiz != 0.f) || player.isJumpKeyPressed();
		if (tryingToMove) allowWindowSwitch = true;

		player.tryJump();
		player.applyGravity(dt);

		sf::Vector2f delta(horiz * player.getSpeed() * dt, player.getVelocityY() * dt);

		auto tryMove = [&](sf::Vector2f nextPos, sf::Vector2f axisDir) {
			if (!currentWindow || !currentWindow->isOpen()) return;

			std::size_t curIndex = static_cast<std::size_t>(currentWindow - windows.data());
			sf::Vector2f startPos = player.getPosition();
			sf::Vector2f size = player.getSize();
			sf::Vector2f curPos(currentWindow->getPosition());
			sf::Vector2f curSize(currentWindow->getSize());

			float minX = curPos.x;
			float maxX = curPos.x + curSize.x - size.x;
			float minY = curPos.y;
			float maxY = curPos.y + curSize.y - size.y;

			// 1. Moving inside the current window
			if (nextPos.x >= minX && nextPos.x <= maxX &&
				nextPos.y >= minY && nextPos.y <= maxY) {
				if (!HitsLevelSolid(*currentWindow, curIndex, currentLevel, player.getHitboxAt(nextPos))) {
					player.setPosition(nextPos);
					if (axisDir.y != 0.f) {
						player.setGrounded(false);
					}
				}
				else {
					float dist = std::abs(axisDir.x != 0.f ? (nextPos.x - startPos.x) : (nextPos.y - startPos.y));
					sf::Vector2f bestPos = startPos;
					for (int s = 1; s <= static_cast<int>(std::ceil(dist)); ++s) {
						sf::Vector2f testPos = startPos + axisDir * static_cast<float>(s);
						if (HitsLevelSolid(*currentWindow, curIndex, currentLevel, player.getHitboxAt(testPos))) {
							break;
						}
						bestPos = testPos;
					}
					player.setPosition(bestPos);

					if (axisDir.y > 0.f) {
						player.setVelocityY(0.f);
						player.setGrounded(true);
					}
					else if (axisDir.y < 0.f) {
						player.setVelocityY(0.f);
					}
				}
				return;
			}

			// 2. Trying to cross out of the current window into a neighboring window
			sf::Vector2f nextCenter = nextPos + size * 0.5f;
			sf::Vector2f edgePoint = nextCenter + sf::Vector2f(
				axisDir.x * (size.x * 0.5f + 2.f),
				axisDir.y * (size.y * 0.5f + 2.f)
			);
			sf::Vector2f probe = nextCenter + sf::Vector2f(
				axisDir.x * (size.x * 0.5f + 45.f),
				axisDir.y * (size.y * 0.5f + 55.f)
			);

			sf::RenderWindow* nextWin = GetCurrentWindow(windows, edgePoint);
			if (!nextWin || nextWin == currentWindow) {
				nextWin = GetCurrentWindow(windows, probe);
			}

			if (allowWindowSwitch && nextWin && nextWin != currentWindow) {
				std::size_t nextIndex = static_cast<std::size_t>(nextWin - windows.data());
				sf::Vector2f nPos(nextWin->getPosition());
				sf::Vector2f nSize(nextWin->getSize());
				sf::Vector2f clampedNext(
					std::clamp(nextPos.x, nPos.x, nPos.x + nSize.x - size.x),
					std::clamp(nextPos.y, nPos.y, nPos.y + nSize.y - size.y)
				);

				if (!HitsLevelSolid(*nextWin, nextIndex, currentLevel, player.getHitboxAt(clampedNext))) {
					currentWindow = nextWin;
					SetLockedWindow(currentWindow);
					lastWindowPos = currentWindow->getPosition();
					player.setPosition(clampedNext);
					if (axisDir.y != 0.f) {
						player.setGrounded(false);
					}
					return;
				}
			}

			// 3. Blocked by the window border (fallback floor/wall)
			sf::Vector2f clampedCur(
				std::clamp(nextPos.x, minX, maxX),
				std::clamp(nextPos.y, minY, maxY)
			);
			if (!HitsLevelSolid(*currentWindow, curIndex, currentLevel, player.getHitboxAt(clampedCur))) {
				player.setPosition(clampedCur);
			}
			if (axisDir.y > 0.f) {
				player.setVelocityY(0.f);
				player.setGrounded(true);
			}
			else if (axisDir.y < 0.f) {
				player.setVelocityY(0.f);
			}
		};

		if (delta.x != 0.f) {
			sf::Vector2f pos = player.getPosition();
			tryMove({ pos.x + delta.x, pos.y }, { delta.x > 0.f ? 1.f : -1.f, 0.f });
		}
		if (delta.y != 0.f) {
			sf::Vector2f pos = player.getPosition();
			tryMove({ pos.x, pos.y + delta.y }, { 0.f, delta.y > 0.f ? 1.f : -1.f });
		}

		if (tryingToMove && currentWindow && currentWindow->isOpen() && !currentWindow->hasFocus()) {
			currentWindow->requestFocus();
		}

		// Check if the player reached the fire goal in the last window
		if (!windows.empty() && currentWindow == &windows.back() && windows.back().isOpen()) {
			if (player.getHitbox().findIntersection(fireGoal.getDesktopHitbox(windows.back())).has_value()) {
				int completedDrive = activeDrive;

				SetLockedWindow(nullptr);
				for (sf::RenderWindow& win : windows) {
					if (win.isOpen()) {
						win.close();
					}
				}
				windows.clear();
				currentWindow = nullptr;
				activeDrive = -1;

				// Mark completed drive done and unlock the next drive (E -> D -> C)
				if (completedDrive >= 0 && completedDrive < static_cast<int>(drives.size())) {
					drives[completedDrive].clickable = false;
					if (completedDrive - 1 >= 0) {
						drives[completedDrive - 1].clickable = true;
					}
				}

				mainWindow.requestFocus();
				continue;
			}
		}

		// Render AntiVirus windows
		RenderLevel(windows, currentLevel, currentWindow, player, fireGoal);
	}

	for (sf::RenderWindow& win : windows) {
		if (win.isOpen()) {
			win.close();
		}
	}
}