#include <iostream>
#include <SFML/Graphics.hpp>
#include <math.h>
#include <cmath>
#include <array>
#include <filesystem>

#include "WindowRecognition.h"
#include "Window.h"
#include "Player.h"
#include "Enemy.h"
#include "ClickDetector.hpp"
#include "HoverDetector.hpp"
#include "MainMenu.h"
#include "Intro/Intro.h"
#include "DriveExplorer.h"
#include "DesktopIcons.h"
#include "CustomCursor.hpp"
#include "sound.h"

using namespace sf;
using namespace std;

const float M_PI = 3.14159265358979323846;
constexpr float PPM = 100.0f;

const float blueDuration = 3.f;
const float outroDelayDuration = 2.5f;
float creditsTimer = 0.f;
bool pendingOutro = false;
float outroDelayTimer = 0.f;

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

namespace
{
	bool IsLevelWindowFileName(const std::filesystem::path& path, std::size_t windowNumber)
	{
		if (path.extension() != ".png") return false;

		const std::string stem = path.stem().string();
		const std::string prefix = std::to_string(windowNumber);
		if (stem.size() < prefix.size()) return false;
		if (stem.compare(0, prefix.size(), prefix) != 0) return false;

		// Accept "4.png" as well as descriptive names like "4 upper right.png",
		// but never treat "40.png" as window 4.
		return stem.size() == prefix.size() ||
			stem[prefix.size()] < '0' ||
			stem[prefix.size()] > '9';
	}
}

std::string FindLevelWindowPath(const std::string& levelDir, std::size_t windowNumber) {
	const std::string exactPath = levelDir + std::to_string(windowNumber) + ".png";
	if (std::filesystem::exists(exactPath)) {
		return exactPath;
	}

	// Some level folders use descriptive names (e.g. C Drive Level 1's
	// "4 upper right.png" and "5 lower right.png"), so fall back to any PNG
	// whose name starts with the window number.
	std::error_code ec;
	for (const std::filesystem::directory_entry& entry :
		std::filesystem::directory_iterator(levelDir, std::filesystem::directory_options::skip_permission_denied, ec)) {
		if (ec) break;
		if (!entry.is_regular_file(ec)) continue;
		if (IsLevelWindowFileName(entry.path(), windowNumber)) {
			return entry.path().string();
		}
	}

	return {};
}

std::size_t CountLevelWindows(const std::string& levelDir) {
	std::size_t count = 0;
	while (!FindLevelWindowPath(levelDir, count + 1).empty()) {
		++count;
	}
	return count;
}

void LoadLevel(LevelAssets& level, const std::string& levelDir, std::size_t windowCount) {
	std::string bgPath = std::filesystem::exists(levelDir + "bg.png")
		? (levelDir + "bg.png")
		: "Art/Levels/E Drive/Level 1/bg.png";

	if (!level.bgTexture.loadFromFile(bgPath)) {
		cerr << "Failed to load: " << bgPath << endl;
	}
	level.bgTexture.setSmooth(true);

	level.levelImages.resize(windowCount);
	level.levelTextures.resize(windowCount);
	level.levelHitboxOutlines.resize(windowCount);
	for (std::size_t i = 0; i < windowCount; ++i) {
		std::string path = FindLevelWindowPath(levelDir, i + 1);
		if (path.empty() || !level.levelImages[i].loadFromFile(path)) {
			cerr << "Failed to load: " << (path.empty() ? levelDir + std::to_string(i + 1) + ".png" : path) << endl;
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

	// Exact 1px perimeter scan eliminates even/odd pixel parity snags on hand-drawn edges
	for (int x = x0; x <= x1; ++x) {
		if (img.getPixel({ static_cast<unsigned int>(x), static_cast<unsigned int>(y0) }).a > 128 ||
			img.getPixel({ static_cast<unsigned int>(x), static_cast<unsigned int>(y1) }).a > 128) {
			return true;
		}
	}
	for (int y = y0 + 1; y < y1; ++y) {
		if (img.getPixel({ static_cast<unsigned int>(x0), static_cast<unsigned int>(y) }).a > 128 ||
			img.getPixel({ static_cast<unsigned int>(x1), static_cast<unsigned int>(y) }).a > 128) {
			return true;
		}
	}
	for (int y = y0 + 2; y < y1; y += 2) {
		for (int x = x0 + 2; x < x1; x += 2) {
			if (img.getPixel({ static_cast<unsigned int>(x), static_cast<unsigned int>(y) }).a > 128) {
				return true;
			}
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
				// Skip any thin transparent margin at the bottom edge of the image
				while (y >= 0 && img.getPixel({ sampleX, static_cast<unsigned int>(y) }).a <= 128) {
					--y;
				}
				if (y >= 0) {
					while (y >= 0 && img.getPixel({ sampleX, static_cast<unsigned int>(y) }).a > 128) {
						--y;
					}
					floorY = imgTopLocalY + static_cast<float>(y + 1) * scale;
				}
			}
		}

		localPos = { x, floorY - size.y };
	}

	sf::FloatRect getDesktopHitbox(const sf::RenderWindow& lastWin) const {
		sf::Vector2f winPos(lastWin.getPosition());
		return sf::FloatRect(winPos + localPos, size);
	}
};

struct SpikeSpec {
	std::size_t windowIndex = 0;
	std::string filename;
	sf::IntRect srcRect{};    // Sub-rect in the spike PNG (all zeroes = full image)
	sf::Vector2f imgPos{};    // Top-left position in the window's level image space (500x448)
	sf::Vector2f imgSize{};   // Drawn size in the window's level image space
};

struct SpikeHazard {
	std::size_t windowIndex = 0;
	sf::Image image;
	sf::Texture texture;
	sf::Texture hitboxOutline;
	sf::Vector2f localPos{};
	sf::Vector2f size{};
};

std::vector<SpikeSpec> GetSpikesForLevel(int driveIndex, int levelNumber) {
	// D Drive - Level 2 (matches Art/Levels/D Drive/Level 2/layout ref.png)
	if (driveIndex == 1 && levelNumber == 2) {
		return {
			// Window 2 (index 1): spike 1 on ceiling
			{ 1, "spike 1.png",{ { 0, 0 },{ 97, 55 } },{ 312.f, 47.f },{ 86.f,  49.f } },
			// Window 3 (index 2): spike 2 & 3 on floor, spike 4 (left portion) on right ceiling
			{ 2, "spike 2.png",{ { 0, 0 },{ 100, 58 } },{ -1.f,  354.f },{ 90.f,  52.f } },
			{ 2, "spike 3.png",{ { 0, 0 },{ 66, 38 } },{ 206.f, 362.f },{ 60.f,  35.f } },
			{ 2, "spike 4.png",{ { 0, 0 },{ 246, 45 } },{ 247.f, 209.f },{ 253.f, 42.f } },
			// Window 4 (index 3): spike 4 (right portion) on left ceiling, spike 5 on floor, spike 6 (top tip) on bottom-right wall
			{ 3, "spike 4.png",{ { 246, 0 },{ 105, 45 } },{ 0.f,   177.f },{ 109.f, 42.f } },
			{ 3, "spike 5.png",{ { 0, 0 },{ 66, 45 } },{ 239.f, 355.f },{ 69.f,  46.f } },
			{ 3, "spike 6.png",{ { 0, 0 },{ 43, 40 } },{ 335.f, 411.f },{ 37.f,  37.f } },
			// Window 5 (index 4): spike 6 (main vertical strip) on top-left wall
			{ 4, "spike 6.png",{ { 0, 38 },{ 43, 193 } },{ 15.f,  0.f },{ 38.f,  189.f } }
		};
	}

	return {};
}

void LoadLevelSpikes(
	std::vector<SpikeHazard>& spikes,
	const std::vector<sf::RenderWindow>& windows,
	const LevelAssets& level,
	const std::string& levelDir,
	int driveIndex,
	int levelNumber)
{
	spikes.clear();
	std::vector<SpikeSpec> specs = GetSpikesForLevel(driveIndex, levelNumber);

	for (const SpikeSpec& spec : specs) {
		if (spec.windowIndex >= windows.size() || spec.windowIndex >= level.levelImages.size()) {
			continue;
		}

		sf::Image fullImg;
		std::string fullPath = levelDir + spec.filename;
		if (!fullImg.loadFromFile(fullPath)) {
			cerr << "Failed to load spike: " << fullPath << endl;
			continue;
		}

		sf::Vector2u fullSize = fullImg.getSize();
		if (fullSize.x == 0u || fullSize.y == 0u) continue;

		sf::IntRect rect = spec.srcRect;
		if (rect.size.x <= 0 || rect.size.y <= 0) {
			rect = sf::IntRect({ 0, 0 }, { static_cast<int>(fullSize.x), static_cast<int>(fullSize.y) });
		}
		int x0 = std::clamp(rect.position.x, 0, static_cast<int>(fullSize.x));
		int y0 = std::clamp(rect.position.y, 0, static_cast<int>(fullSize.y));
		int w = std::clamp(rect.size.x, 0, static_cast<int>(fullSize.x) - x0);
		int h = std::clamp(rect.size.y, 0, static_cast<int>(fullSize.y) - y0);
		if (w <= 0 || h <= 0) continue;

		SpikeHazard hazard;
		hazard.windowIndex = spec.windowIndex;
		hazard.image = sf::Image({ static_cast<unsigned int>(w), static_cast<unsigned int>(h) }, sf::Color::Transparent);
		for (int py = 0; py < h; ++py) {
			for (int px = 0; px < w; ++px) {
				hazard.image.setPixel(
					{ static_cast<unsigned int>(px), static_cast<unsigned int>(py) },
					fullImg.getPixel({ static_cast<unsigned int>(x0 + px), static_cast<unsigned int>(y0 + py) })
				);
			}
		}

		if (!hazard.texture.loadFromImage(hazard.image)) {
			cerr << "Failed to create spike texture: " << fullPath << endl;
			continue;
		}
		hazard.texture.setSmooth(true);

		sf::Image outlineImg = BuildHitboxOutline(hazard.image, 2);
		(void)hazard.hitboxOutline.loadFromImage(outlineImg);

		sf::Vector2f winSize(windows[spec.windowIndex].getSize());
		sf::Vector2u levelImgSize = level.levelImages[spec.windowIndex].getSize();
		float scale = (levelImgSize.x > 0u) ? (winSize.x / static_cast<float>(levelImgSize.x)) : 1.f;
		float drawHeight = static_cast<float>(levelImgSize.y) * scale;
		float imgTopLocalY = winSize.y - drawHeight;

		hazard.localPos = { spec.imgPos.x * scale, imgTopLocalY + spec.imgPos.y * scale };
		hazard.size = { spec.imgSize.x * scale, spec.imgSize.y * scale };

		spikes.push_back(std::move(hazard));
	}
}

bool HitsLevelSpikes(
	const sf::RenderWindow& win,
	std::size_t winIndex,
	const std::vector<SpikeHazard>& spikes,
	const sf::FloatRect& desktopHitbox)
{
	sf::Vector2f winPos(win.getPosition());
	sf::FloatRect localHitbox(desktopHitbox.position - winPos, desktopHitbox.size);

	for (const SpikeHazard& spike : spikes) {
		if (spike.windowIndex != winIndex) continue;

		sf::FloatRect spikeRect(spike.localPos, spike.size);
		auto overlapOpt = localHitbox.findIntersection(spikeRect);
		if (!overlapOpt.has_value()) continue;

		sf::Vector2u texSize = spike.image.getSize();
		if (texSize.x == 0u || texSize.y == 0u || spike.size.x <= 0.f || spike.size.y <= 0.f) continue;

		const sf::FloatRect& ov = *overlapOpt;
		float scaleX = static_cast<float>(texSize.x) / spike.size.x;
		float scaleY = static_cast<float>(texSize.y) / spike.size.y;

		int x0 = std::max(0, static_cast<int>(std::floor((ov.position.x - spike.localPos.x) * scaleX)));
		int x1 = std::min(static_cast<int>(texSize.x) - 1, static_cast<int>(std::floor((ov.position.x + ov.size.x - spike.localPos.x) * scaleX)));
		int y0 = std::max(0, static_cast<int>(std::floor((ov.position.y - spike.localPos.y) * scaleY)));
		int y1 = std::min(static_cast<int>(texSize.y) - 1, static_cast<int>(std::floor((ov.position.y + ov.size.y - spike.localPos.y) * scaleY)));

		if (x0 > x1 || y0 > y1) continue;

		for (int y = y0; y <= y1; y += 2) {
			for (int x = x0; x <= x1; x += 2) {
				if (spike.image.getPixel({ static_cast<unsigned int>(x), static_cast<unsigned int>(y) }).a > 128) {
					return true;
				}
			}
		}
		for (int x = x0; x <= x1; x += 2) {
			if (spike.image.getPixel({ static_cast<unsigned int>(x), static_cast<unsigned int>(y1) }).a > 128) {
				return true;
			}
		}
		for (int y = y0; y <= y1; y += 2) {
			if (spike.image.getPixel({ static_cast<unsigned int>(x1), static_cast<unsigned int>(y) }).a > 128) {
				return true;
			}
		}
	}

	return false;
}

// Central enemy spawn table per drive & level.
// driveIndex: 2 = E:, 1 = D:, 0 = C:
// levelNumber: 1 = Drive Level 1, 2 = Folder Level 2
// Adjust windowIndex (0-based), spawnXRatio (0.0..1.0), and speed here, or add entries for future levels.
std::vector<EnemySpawnSpec> GetEnemySpawnsForLevel(int driveIndex, int levelNumber) {
	// Level 1: E Drive - Level 1 (4 windows)
	if (driveIndex == 2 && levelNumber == 1) {
		return {
			{ 2, 0.5f, 120.f }   // Window 3 (index 2), center floor
		};
	}

	// Level 2: D Drive - Level 1 (5 windows)
	if (driveIndex == 1 && levelNumber == 1) {
		return {
			{ 2, 0.5f, 120.f },  // Window 3 (index 2), center floor
			{ 3, 0.5f, 130.f }   // Window 4 (index 3), center floor
		};
	}

	// Level 3: D Drive - Level 2 (5 windows)
	if (driveIndex == 1 && levelNumber == 2) {
		return {
			{ 1, 0.45f, 125.f }, // Window 2 (index 1), center-left floor
			{ 3, 0.30f, 135.f }  // Window 4 (index 3), left floor (clear of spike 5)
		};
	}

	// Level 4: C Drive - Level 1
	if (driveIndex == 0 && levelNumber == 1) {
		return {
			{ 3, 0.5f, 130.f },  // Window 4 (index 3), center floor
			{ 4, 0.45f, 135.f }  // Window 5 (index 4), center-left floor
		};
	}

	// Future Level 5: C Drive - Level 2
	if (driveIndex == 0 && levelNumber == 2) {
		return {
			{ 2, 0.5f, 135.f }
		};
	}

	// Default fallback for any newly added level
	return {
		{ 2, 0.5f, 120.f }
	};
}

void RenderLevel(
	std::vector<sf::RenderWindow>& windows,
	const LevelAssets& level,
	sf::RenderWindow* currentWindow,
	const Player& player,
	const FireGoal& fire,
	const std::vector<Enemy>& enemies,
	const std::vector<SpikeHazard>& spikes,
	CustomCursor& cursor)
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

		// Draw spikes belonging to window i
		for (const SpikeHazard& spike : spikes) {
			if (spike.windowIndex != i) continue;

			sf::RectangleShape spikeRect(spike.size);
			spikeRect.setTexture(&spike.texture, true);
			spikeRect.setPosition(spike.localPos);
			win.draw(spikeRect);

			if (spike.hitboxOutline.getSize().x > 0u) {
				sf::RectangleShape spikeOutline(spike.size);
				spikeOutline.setTexture(&spike.hitboxOutline, true);
				spikeOutline.setPosition(spike.localPos);
				win.draw(spikeOutline);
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

		// Draw alive enemies belonging to window i
		for (const Enemy& enemy : enemies) {
			if (enemy.getWindowIndex() == i) {
				enemy.draw(win, true);
			}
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
		cursor.draw(win);
		win.display();
	}
}

void SpawnPlayerInWindow0(
	std::vector<sf::RenderWindow>& windows,
	const LevelAssets& level,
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

	// If the default spawn overlaps a ceiling/wall, scan downward for clear space
	if (HitsLevelSolid(*currentWindow, 0, level, player.getHitboxAt(spawnPos))) {
		float maxY = winPos.y + winSize.y - playerSize.y;
		for (float y = winPos.y + 84.f; y <= maxY; y += 4.f) {
			sf::Vector2f candidate(spawnPos.x, y);
			if (!HitsLevelSolid(*currentWindow, 0, level, player.getHitboxAt(candidate))) {
				spawnPos = candidate;
				break;
			}
		}
	}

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

	CustomCursor cursor;
	const bool customCursorLoaded = cursor.load("Art/Desktop/cursor.png", { 0.f, 0.f }, 1.f);
	if (customCursorLoaded) {
		cursor.hideSystemCursor(mainWindow);
	}
	else {
		cerr << "Failed to load cursor texture: Art/Desktop/cursor.png" << endl;
	}

	SoundPlayer startSound;
	startSound.play("Art/menu_assets/Gameloop.mp3", true, 100.f);

	std::vector<sf::RenderWindow> windows;
	sf::RenderWindow* currentWindow = nullptr;
	sf::Vector2i lastWindowPos(0, 0);
	bool allowWindowSwitch = false;
	int activeDrive = -1;       // -1 = no level active, 2 = E:, 1 = D:, 0 = C:
	int activeLevelNumber = 0;  // 1 = opening drive, 2 = opening internal folder

	sf::Vector2f playerSize(80.f, 70.f);
	Player player({ 0.f, 0.f }, playerSize, 300.f);
	if (!player.loadTexture("Art/Characters/hero.png")) {
		cerr << "Failed to load player texture: Art/Characters/hero.png" << endl;
	}

	LevelAssets currentLevel;
	FireGoal fireGoal;
	fireGoal.load("Art/Animation/Fire/");

	std::vector<Enemy> enemies;
	std::vector<SpikeHazard> spikes;

	sf::Vector2f mainSize(mainWindow.getSize());

	enum class ScreenState {
		MainMenu,
		Intro,
		Desktop,
		Outro,
		Credits,
		SoundMenu
	};
	ScreenState screenState = ScreenState::MainMenu;
	float introEndTimer = 0.f;
	float outroTimer = 0.f;

	sf::Texture blueScreenTexture;
	if (!blueScreenTexture.loadFromFile("Art/menu_assets/Blue Screen.png")) {
		cerr << "Failed to load: Art/menu_assets/Blue Screen.png" << endl;
	}
	blueScreenTexture.setSmooth(true);

	sf::Texture redScreenTexture;
	if (!redScreenTexture.loadFromFile("Art/menu_assets/Red Screen.png")) {
		cerr << "Failed to load: Art/menu_assets/Red Screen.png" << endl;
	}
	redScreenTexture.setSmooth(true);

	sf::RectangleShape blueScreenRect(mainSize);
	blueScreenRect.setTexture(&blueScreenTexture, true);

	sf::RectangleShape redScreenRect(mainSize);
	redScreenRect.setTexture(&redScreenTexture, true);

	auto loadMenuAsset = [](sf::Texture& tex, const std::string& baseName) -> bool {
		const std::string dir = "Art/menu_assets/";
		for (const char* ext : { ".jpeg", ".jpg", ".png", ".JPEG", ".JPG", ".PNG" }) {
			if (std::filesystem::exists(dir + baseName + ext)) {
				if (tex.loadFromFile(dir + baseName + ext)) {
					tex.setSmooth(true);
					return true;
				}
			}
		}
		std::error_code ec;
		for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
			if (!entry.is_regular_file(ec)) continue;
			std::string stem = entry.path().stem().string();
			std::transform(stem.begin(), stem.end(), stem.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			std::string target = baseName;
			std::transform(target.begin(), target.end(), target.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			if (stem == target && tex.loadFromFile(entry.path())) {
				tex.setSmooth(true);
				return true;
			}
		}
		cerr << "Failed to load menu asset: " << dir << baseName << endl;
		return false;
		};

	sf::Texture creditsScreenTexture;
	loadMenuAsset(creditsScreenTexture, "CREDITS");

	sf::RectangleShape creditsScreenRect(mainSize);
	creditsScreenRect.setTexture(&creditsScreenTexture, true);

	sf::Texture itiScreenTexture;
	loadMenuAsset(itiScreenTexture, "itiscreen");

	MainMenu mainMenu;
	mainMenu.load("Art/menu_assets/", mainSize);
	mainMenu.setCustomCursor(customCursorLoaded ? &cursor : nullptr);
	mainMenu.openTerminalWindow(mainWindow);

	DriveExplorer driveExplorer;
	driveExplorer.load("Art/Desktop/This PC/", mainSize);

	Intro intro;
	const bool introLoaded = intro.load("Art/Intro/", mainSize);
	if (!introLoaded) {
		cerr << "Failed to load intro assets from Art/Intro/" << endl;
	}

	DesktopIcons desktopIcons;
	desktopIcons.load("Art/Icons/", mainSize);

	// The real, separate This PC window.  It is created only when the desktop
	// "THIS PC" icon is clicked.
	sf::RenderWindow thisPcWindow;
	const sf::FloatRect thisPcCloseBounds({ mainSize.x - 64.f, 8.f }, { 56.f, 56.f });
	const sf::Vector2f thisPcCloseCenter = thisPcCloseBounds.position + thisPcCloseBounds.size * 0.5f;
	bool virusOnDesktop = false;
	bool virusInThisPc = false;
	bool virusJumpActive = false;
	bool virusDialoguePending = false;
	float virusJumpTime = 0.f;
	constexpr float kVirusJumpDuration = 0.8f;

	// Separate popup window for the desktop ITI icon (Art/menu_assets/itiscreen.png)
	sf::RenderWindow itiWindow;
	const sf::FloatRect itiCloseBounds({ mainSize.x - 64.f, 8.f }, { 56.f, 56.f });
	const sf::Vector2f itiCloseCenter = itiCloseBounds.position + itiCloseBounds.size * 0.5f;

	auto enterDesktop = [&](bool introFinishedNaturally) {
		screenState = ScreenState::Desktop;
		virusOnDesktop = introFinishedNaturally && intro.hasVirus();
		virusInThisPc = false;
		virusJumpActive = false;
		virusDialoguePending = false;
		intro.stopDialogue();
		virusJumpTime = 0.f;
		if (thisPcWindow.isOpen()) {
			thisPcWindow.close();
		}
		if (itiWindow.isOpen()) {
			itiWindow.close();
		}
		driveExplorer.closeContextMenu();
		driveExplorer.resetAllHovers();
		desktopIcons.resetHovers();
		mainWindow.requestFocus();
		};

	auto openItiWindow = [&]() {
		if (itiWindow.isOpen()) {
			itiWindow.requestFocus();
			return;
		}
		if (itiScreenTexture.getSize().x == 0u || itiScreenTexture.getSize().y == 0u) {
			return;
		}

		const sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;
		const sf::Vector2u texSz = itiScreenTexture.getSize();
		const float maxW = static_cast<float>(desktop.x) * 0.65f;
		const float maxH = static_cast<float>(desktop.y) * 0.72f;
		const float scale = std::min({ 1.f, maxW / static_cast<float>(texSz.x), maxH / static_cast<float>(texSz.y) });
		const unsigned int winW = std::max(1u, static_cast<unsigned int>(std::round(static_cast<float>(texSz.x) * scale)));
		const unsigned int winH = std::max(1u, static_cast<unsigned int>(std::round(static_cast<float>(texSz.y) * scale)));

		itiWindow.create(sf::VideoMode({ winW, winH }), "ITI", sf::Style::None);
		const sf::Vector2u actualSize = itiWindow.getSize();
		itiWindow.setPosition({
			static_cast<int>((desktop.x - actualSize.x) / 2u),
			static_cast<int>((desktop.y - actualSize.y) / 2u)
			});
		itiWindow.setFramerateLimit(60);

		sf::View itiView;
		itiView.setCenter(mainSize * 0.5f);
		itiView.setSize(mainSize);
		itiWindow.setView(itiView);

		SetWindowOwner(itiWindow, mainWindow);
		if (customCursorLoaded) {
			cursor.hideSystemCursor(itiWindow);
		}
		desktopIcons.resetHovers();
		itiWindow.requestFocus();
		};

	auto closeItiWindow = [&]() {
		if (!itiWindow.isOpen()) {
			return;
		}
		itiWindow.close();
		desktopIcons.resetHovers();
		mainWindow.requestFocus();
		};

	// Play the intro before entering the desktop; skip it if its assets are missing.
	auto beginIntro = [&]() {
		mainMenu.closeTerminalWindow();
		if (!introLoaded) {
			enterDesktop(false);
			return;
		}
		intro.reset();
		introEndTimer = 0.f;
		screenState = ScreenState::Intro;
		virusOnDesktop = false;
		virusInThisPc = false;
		virusJumpActive = false;
		virusDialoguePending = false;
		mainWindow.requestFocus();
		};

	auto openThisPcWindow = [&](bool animateVirus) {
		if (thisPcWindow.isOpen()) {
			thisPcWindow.requestFocus();
			return;
		}

		const sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;
		const sf::Vector2u windowSize(1280u, 720u);
		thisPcWindow.create(sf::VideoMode(windowSize), "This PC", sf::Style::None);

		// On DPI-scaled displays the real client size can differ from the
		// requested size, so center using what was actually created.
		const sf::Vector2u actualSize = thisPcWindow.getSize();
		thisPcWindow.setPosition({
			static_cast<int>((desktop.x - actualSize.x) / 2u),
			static_cast<int>((desktop.y - actualSize.y) / 2u)
			});
		thisPcWindow.setFramerateLimit(60);

		// The explorer art and layout are authored for the desktop resolution.
		// Use that as the window's view so everything scales into 1280x720.
		sf::View explorerView;
		explorerView.setCenter(mainSize * 0.5f);
		explorerView.setSize(mainSize);
		thisPcWindow.setView(explorerView);

		SetWindowOwner(thisPcWindow, mainWindow);
		if (customCursorLoaded) {
			cursor.hideSystemCursor(thisPcWindow);
		}

		driveExplorer.closeContextMenu();
		driveExplorer.resetAllHovers();
		desktopIcons.resetHovers();

		if (animateVirus && virusOnDesktop && intro.hasVirus()) {
			virusOnDesktop = false;
			virusInThisPc = true;
			virusJumpActive = true;
			virusJumpTime = 0.f;
			// The speech-bubble dialogue starts once the jump lands.
			virusDialoguePending = true;
			intro.stopDialogue();
		}

		thisPcWindow.requestFocus();
		};

	auto closeThisPcWindow = [&](bool returnVirusToDesktop) {
		if (!thisPcWindow.isOpen()) {
			return;
		}
		if (activeDrive != -1) {
			// Keep the explorer window alive while a level is running.
			return;
		}

		driveExplorer.closeContextMenu();
		driveExplorer.resetAllHovers();
		thisPcWindow.close();
		virusJumpActive = false;
		virusDialoguePending = false;
		intro.stopDialogue();
		if (virusInThisPc) {
			virusInThisPc = false;
			virusOnDesktop = returnVirusToDesktop;
		}
		desktopIcons.resetHovers();
		mainWindow.requestFocus();
		};

	auto spawnLevelEnemies = [&](int driveIndex, int levelNumber) {
		enemies.clear();
		std::vector<EnemySpawnSpec> specs = GetEnemySpawnsForLevel(driveIndex, levelNumber);

		for (const EnemySpawnSpec& spec : specs) {
			if (spec.windowIndex >= windows.size()) continue;

			const sf::Image* levelImg = (spec.windowIndex < currentLevel.levelImages.size())
				? &currentLevel.levelImages[spec.windowIndex]
				: nullptr;

			Enemy enemy(spec.windowIndex, { 0.f, 0.f }, spec.size, spec.speed, false);
			enemy.loadTexture("Art/Characters/enemy.png");
			enemy.spawnOnWindowFloor(spec.windowIndex, windows[spec.windowIndex], levelImg, spec.spawnXRatio);
			enemy.setFacingRight(spec.startFacingRight);
			enemies.push_back(std::move(enemy));
		}
		};

	auto closeActiveLevel = [&]() {
		SetLockedWindow(nullptr);
		for (sf::RenderWindow& win : windows) {
			if (win.isOpen()) {
				win.close();
			}
		}
		windows.clear();
		enemies.clear();
		spikes.clear();
		currentWindow = nullptr;
		activeDrive = -1;
		activeLevelNumber = 0;
		};

	auto launchLevel = [&](const LevelLaunchRequest& req) {
		if (activeDrive != -1) return;
		activeDrive = req.driveIndex;
		activeLevelNumber = req.levelNumber;

		driveExplorer.closeContextMenu();
		driveExplorer.resetAllHovers();

		// Use the target level folder if its art exists; otherwise fall back to E Drive art
		std::string dirToLoad = std::filesystem::exists(req.levelDir + "1.png")
			? req.levelDir
			: req.fallbackDir;

		std::size_t windowCount = CountLevelWindows(dirToLoad);
		if (windowCount == 0) {
			windowCount = 4;
		}

		std::vector<std::string> titles;
		titles.reserve(windowCount);
		for (std::size_t i = 0; i < windowCount; ++i) {
			titles.push_back(req.windowTitlePrefix + std::to_string(i + 1));
		}

		windows = createRandomWindows(titles.size(), titles, { 500u, 500u });
		sf::RenderWindow& levelOwner = thisPcWindow.isOpen() ? thisPcWindow : mainWindow;
		for (sf::RenderWindow& win : windows) {
			SetWindowOwner(win, levelOwner);
			if (customCursorLoaded) {
				cursor.hideSystemCursor(win);
			}
		}

		// D Drive Level 2 only: spawn the first window near bottom-middle, slightly left and slightly above the bottom
		if (req.driveIndex == 1 && req.levelNumber == 2 && !windows.empty()) {
			sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;
			sf::Vector2u win0Size = windows[0].getSize();
			int posX = std::max(0, static_cast<int>((static_cast<float>(desktop.x) - static_cast<float>(win0Size.x)) * 0.5f - static_cast<float>(desktop.x) * 0.08f));
			int posY = std::max(0, static_cast<int>(desktop.y) - static_cast<int>(win0Size.y) - static_cast<int>(static_cast<float>(desktop.y) * 0.11f));
			windows[0].setPosition({ posX, posY });
		}

		// C Drive Level 1 (Level 4) only: start at the lower-left of the desktop
		if (req.driveIndex == 0 && req.levelNumber == 1 && !windows.empty()) {
			sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;
			sf::Vector2u win0Size = windows[0].getSize();
			int maxX = std::max(0, static_cast<int>(desktop.x) - static_cast<int>(win0Size.x));
			int maxY = std::max(0, static_cast<int>(desktop.y) - static_cast<int>(win0Size.y));
			int posX = std::clamp(static_cast<int>(static_cast<float>(desktop.x) * 0.10f), 0, maxX);
			int posY = std::clamp(static_cast<int>(static_cast<float>(desktop.y) * 0.60f), 0, maxY);
			windows[0].setPosition({ posX, posY });
		}

		LoadLevel(currentLevel, dirToLoad, windows.size());
		LoadLevelSpikes(spikes, windows, currentLevel, dirToLoad, req.driveIndex, req.levelNumber);
		SpawnPlayerInWindow0(windows, currentLevel, player, currentWindow, lastWindowPos, allowWindowSwitch);

		fireGoal.currentFrame = 0;
		fireGoal.timer = 0.f;
		fireGoal.placeAtEndOfLastWindow(windows.back(), currentLevel, windows.size() - 1);

		spawnLevelEnemies(req.driveIndex, req.levelNumber);
		};

	auto tryHandleDebugShortcut = [&](sf::Keyboard::Key code) -> bool {
		int mode = 0;
		if (code == sf::Keyboard::Key::J) mode = 1;
		else if (code == sf::Keyboard::Key::K) mode = 2;
		else if (code == sf::Keyboard::Key::L) mode = 3;
		else return false;

		const ScreenState previousState = screenState;

		mainMenu.closeTerminalWindow();
		pendingOutro = false;
		outroDelayTimer = 0.f;
		screenState = ScreenState::Desktop;
		closeActiveLevel();
		screenState = ScreenState::Desktop;

		// Jumping out of the intro behaves like a skip: no leftover virus.
		if (previousState == ScreenState::Intro) {
			virusOnDesktop = false;
			virusInThisPc = false;
			virusJumpActive = false;
			virusDialoguePending = false;
			intro.stopDialogue();
		}

		if (auto req = driveExplorer.applyDebugShortcut(mode)) {
			openThisPcWindow(true);
			launchLevel(*req);
		}
		else {
			openThisPcWindow(true);
			thisPcWindow.requestFocus();
		}
		return true;
		};

	// ---------- Settings page assets (ported from the older Sound/ version) ----------
	std::size_t soundLevel = 1;

	sf::Texture panelTexture;
	if (!panelTexture.loadFromFile("Art/menu_assets/mainmenu panel.png"))
	{
		cerr << "Failed to load: Art/menu_assets/mainmenu panel.png" << endl;
	}
	panelTexture.setSmooth(true);

	sf::RectangleShape settingsPanel(mainSize);
	settingsPanel.setTexture(&panelTexture, true);
	// The older version loaded sound2.png/sound3.png/sound4.png for the arcs;
	// those arcs already exist here as 2.png/3.png/4.png.
	const std::array<std::string, 5> soundFiles = {
		"mute.png", "sound1.png", "2.png", "3.png", "4.png"
	};

	std::array<sf::Texture, 5> soundTexture;
	for (std::size_t i = 0; i < soundTexture.size(); ++i)
	{
		std::string path = "Art/menu_assets/" + soundFiles[i];
		if (!soundTexture[i].loadFromFile(path)) {
			cerr << "Failed to load: " << path << endl;
		}
		soundTexture[i].setSmooth(true);
	}

	// ---- Layout (tweak these two) ----
	const float soundScale = 1.0f;   // make the whole icon bigger/smaller
	const float arcGap = 6.f;    // space between arcs

	std::array<sf::RectangleShape, 5> soundLayers;
	for (std::size_t i = 0; i < soundLayers.size(); ++i) {
		sf::Vector2f sz = sf::Vector2f(soundTexture[i].getSize()) * soundScale;
		soundLayers[i].setSize(sz);
		soundLayers[i].setTexture(&soundTexture[i], true);
	}

	// Total width = speaker + all arcs, so the whole icon is centered on screen
	float totalW = soundLayers[1].getSize().x;
	for (int i = 2; i <= 4; ++i) totalW += arcGap + soundLayers[i].getSize().x;

	sf::Vector2f center = mainSize * 0.5f;
	float x = center.x - totalW * 0.5f;
	float centerY = center.y;

	// Speaker first, then each arc to its right, all vertically centered
	soundLayers[1].setPosition({ x, centerY - soundLayers[1].getSize().y * 0.5f });
	float cursorX = x + soundLayers[1].getSize().x;
	for (int i = 2; i <= 4; ++i) {
		cursorX += arcGap;
		soundLayers[i].setPosition({ cursorX, centerY - soundLayers[i].getSize().y * 0.5f });
		cursorX += soundLayers[i].getSize().x;
	}

	// Mute icon sits where the speaker is
	soundLayers[0].setPosition({ x, centerY - soundLayers[0].getSize().y * 0.5f });

	// Clickable area covers the whole icon
	sf::FloatRect soundClickArea({ x, centerY - 100.f }, { totalW, 200.f });


	float volume = 50.f;
	sf::Listener::setGlobalVolume(volume);

	auto updateSoundIcon = [&]() {
		if (volume <= 0.f)       soundLevel = 0;   // mute icon
		else if (volume <= 25.f) soundLevel = 1;   // speaker + 1 dot
		else if (volume <= 50.f) soundLevel = 2;   // + sound2 dots
		else if (volume <= 75.f) soundLevel = 3;   // + sound3 dots
		else                     soundLevel = 4;   // + sound4 dots
		};
	updateSoundIcon();   // set the correct icon at startup
	auto openSettings = [&]() {
		mainMenu.closeTerminalWindow();
		screenState = ScreenState::SoundMenu;
		mainWindow.requestFocus();
		};

	sf::Clock clock;

	while (mainWindow.isOpen()) {
		// Poll main fullscreen window events
		while (const auto event = mainWindow.pollEvent()) {
			if (event->is<sf::Event::Closed>()) {
				mainWindow.close();
			}
			else if (event->is<sf::Event::MouseLeft>()) {
				desktopIcons.resetHovers();
				if (screenState == ScreenState::Desktop) {
					driveExplorer.resetAllHovers();
				}
			}
			else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
				if (keyPressed->code == sf::Keyboard::Key::Escape) {
					if (screenState == ScreenState::SoundMenu)
					{
						screenState = ScreenState::MainMenu;
						mainMenu.openTerminalWindow(mainWindow);
					}
					else if (screenState == ScreenState::Credits || screenState == ScreenState::Outro) {
						screenState = ScreenState::MainMenu;
						mainMenu.resetHover();
						mainMenu.openTerminalWindow(mainWindow);
					}
					else if (screenState == ScreenState::Desktop && itiWindow.isOpen()) {
						closeItiWindow();
					}
					else if (screenState == ScreenState::Desktop && thisPcWindow.isOpen()) {
						if (driveExplorer.isContextMenuOpen()) {
							driveExplorer.closeContextMenu();
						}
						else {
							closeThisPcWindow(true);
						}
					}
					else if (screenState == ScreenState::Desktop && driveExplorer.isContextMenuOpen()) {
						driveExplorer.closeContextMenu();
					}
					else {
						mainMenu.closeTerminalWindow();
						mainWindow.close();
					}
				}
				else if (screenState != ScreenState::Credits &&
					screenState != ScreenState::Outro &&
					!(screenState == ScreenState::Desktop && driveExplorer.isContextMenuOpen())) {
					if (itiWindow.isOpen()) closeItiWindow();
					tryHandleDebugShortcut(keyPressed->code);
				}
			}

			// Click or Space/Enter skips the intro (Escape keeps its global exit behavior)
			if (screenState == ScreenState::Intro) {
				bool skipIntro = false;
				if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
					if (mouse->button == sf::Mouse::Button::Left) skipIntro = true;
				}
				if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
					if (key->code == sf::Keyboard::Key::Space || key->code == sf::Keyboard::Key::Enter) {
						skipIntro = true;
					}
				}
				if (skipIntro) {
					enterDesktop(false);
					continue;
				}
			}

			if (screenState == ScreenState::MainMenu) {
				MenuAction action = mainMenu.handleDesktopEvent(*event);
				if (action == MenuAction::Play) {
					beginIntro();
				}
				else if (action == MenuAction::Credits) {
					mainMenu.closeTerminalWindow();
					mainMenu.resetHover();
					creditsTimer = 0.f;
					screenState = ScreenState::Credits;
				}
				else if (action == MenuAction::Exit) {
					mainMenu.closeTerminalWindow();
					mainWindow.close();
				}
				else if (action == MenuAction::Settings)
				{
					openSettings();
				}
			}
			else if (screenState == ScreenState::SoundMenu)
			{
				if (const auto* click = event->getIf<sf::Event::MouseButtonPressed>()) {
					sf::Vector2f mouse = mainWindow.mapPixelToCoords(click->position);

					if (click->button == sf::Mouse::Button::Left && soundClickArea.contains(mouse))
					{
						volume = (volume >= 100.f) ? 0.f : volume + 10.f;
						sf::Listener::setGlobalVolume(volume);
						updateSoundIcon();

					}
				}
			}
			else if (screenState == ScreenState::Desktop && activeDrive == -1 && !thisPcWindow.isOpen() && !itiWindow.isOpen() && !pendingOutro) {
				const auto iconAction = desktopIcons.handleEvent(*event, mainWindow);
				if (iconAction == DesktopIcons::Action::OpenThisPc) {
					openThisPcWindow(true);
				}
				else if (iconAction == DesktopIcons::Action::OpenIti) {
					openItiWindow();
				}
			}
		}

		if (!mainWindow.isOpen()) break;

		if (screenState == ScreenState::MainMenu) {
			clock.restart();

			sf::Keyboard::Key unhandledKey = sf::Keyboard::Key::Unknown;
			MenuAction action = mainMenu.pollTerminalEvents(&unhandledKey);

			if (unhandledKey == sf::Keyboard::Key::Escape) {
				mainMenu.closeTerminalWindow();
				mainWindow.close();
				break;
			}
			else if (unhandledKey != sf::Keyboard::Key::Unknown && tryHandleDebugShortcut(unhandledKey)) {
				continue;
			}

			if (action == MenuAction::Play) {
				beginIntro();
				continue;
			}
			else if (action == MenuAction::Credits) {
				mainMenu.closeTerminalWindow();
				mainMenu.resetHover();
				creditsTimer = 0.f;
				screenState = ScreenState::Credits;
				continue;
			}
			else if (action == MenuAction::Exit) {
				mainMenu.closeTerminalWindow();
				mainWindow.close();
				break;
			}
			else if (action == MenuAction::Settings)
			{
				openSettings();
				continue;
			}

			mainMenu.update();

			mainWindow.clear(sf::Color::Black);
			mainMenu.drawDesktop(mainWindow);
			cursor.draw(mainWindow);
			mainWindow.display();

			mainMenu.drawTerminal();
			continue;
		}

		if (screenState == ScreenState::SoundMenu)
		{
			clock.restart();
			mainWindow.clear(sf::Color::Black);
			mainWindow.draw(settingsPanel);

			if (soundLevel == 0) {
				mainWindow.draw(soundLayers[0]);                  // mute
			}
			else {
				for (std::size_t i = 1; i <= soundLevel; ++i)     // speaker + arcs
					mainWindow.draw(soundLayers[i]);
			}

			cursor.draw(mainWindow);
			mainWindow.display();
			continue;
		}

		if (screenState == ScreenState::Intro) {
			const float dt = std::min(clock.restart().asSeconds(), 0.05f);
			intro.update(dt);

			// Wait 2 seconds after the final message before entering the desktop
			if (intro.isFinished()) {
				introEndTimer += dt;
			}
			else {
				introEndTimer = 0.f;
			}

			if (introEndTimer >= 2.f) {
				enterDesktop(true);
				continue;
			}

			desktopIcons.update(mainWindow);
			mainWindow.clear(sf::Color::Black);
			mainMenu.drawDesktop(mainWindow);
			desktopIcons.draw(mainWindow);
			intro.draw(mainWindow);
			cursor.draw(mainWindow);
			mainWindow.display();
			continue;
		}

		if (screenState == ScreenState::Credits) {
			clock.restart();

			mainWindow.clear(sf::Color::Black);
			if (creditsScreenTexture.getSize().x > 0u) {
				mainWindow.draw(creditsScreenRect);
			}
			cursor.draw(mainWindow);
			mainWindow.display();
			continue;
		}

		if (screenState == ScreenState::Outro) {
			outroTimer += clock.restart().asSeconds();

			mainWindow.clear(sf::Color::Black);
			if (outroTimer < blueDuration) {
				if (blueScreenTexture.getSize().x > 0u) {
					mainWindow.draw(blueScreenRect);
				}
			}
			else if (redScreenTexture.getSize().x > 0u) {
				mainWindow.draw(redScreenRect);
			}
			cursor.draw(mainWindow);
			mainWindow.display();
			continue;
		}

		// Poll the separate ITI popup window
		if (itiWindow.isOpen()) {
			while (const auto event = itiWindow.pollEvent()) {
				if (event->is<sf::Event::Closed>()) {
					closeItiWindow();
					break;
				}
				if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
					if (keyPressed->code == sf::Keyboard::Key::Escape) {
						closeItiWindow();
						break;
					}
					else if (tryHandleDebugShortcut(keyPressed->code)) {
						closeItiWindow();
						break;
					}
				}
				if (const auto* pressed = event->getIf<sf::Event::MouseButtonPressed>()) {
					if (pressed->button == sf::Mouse::Button::Left &&
						itiCloseBounds.contains(itiWindow.mapPixelToCoords(pressed->position))) {
						closeItiWindow();
						break;
					}
				}
			}
		}

		// Poll the separate This PC window (explorer, close button, its own keys)
		if (thisPcWindow.isOpen()) {
			while (const auto event = thisPcWindow.pollEvent()) {
				if (event->is<sf::Event::Closed>()) {
					// The OS closed the window.  Tear down anything it owned.
					if (activeDrive != -1) {
						closeActiveLevel();
					}
					driveExplorer.closeContextMenu();
					driveExplorer.resetAllHovers();
					virusJumpActive = false;
					virusDialoguePending = false;
					intro.stopDialogue();
					if (virusInThisPc) {
						virusInThisPc = false;
						virusOnDesktop = true;
					}
					mainWindow.requestFocus();
					break;
				}

				if (event->is<sf::Event::MouseLeft>()) {
					driveExplorer.resetAllHovers();
				}

				bool eventHandled = false;
				if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
					if (keyPressed->code == sf::Keyboard::Key::Escape) {
						if (driveExplorer.isContextMenuOpen()) {
							driveExplorer.closeContextMenu();
						}
						else if (activeDrive == -1) {
							closeThisPcWindow(true);
							eventHandled = true;
						}
					}
					else if (activeDrive == -1 && tryHandleDebugShortcut(keyPressed->code)) {
						eventHandled = true;
					}
				}
				if (eventHandled || !thisPcWindow.isOpen()) {
					break;
				}

				if (activeDrive == -1) {
					// Check the close button before the explorer so an address
					// bar or icon hit test cannot swallow the click.
					if (const auto* pressed = event->getIf<sf::Event::MouseButtonPressed>()) {
						const sf::Vector2f clickWorld = thisPcWindow.mapPixelToCoords(pressed->position);
						if (pressed->button == sf::Mouse::Button::Left &&
							thisPcCloseBounds.contains(clickWorld)) {
							closeThisPcWindow(true);
							break;
						}

						// Absorb clicks on the virus helper so clicking it doesn't pass through to the explorer
						if (virusInThisPc && intro.hasVirus()) {
							const sf::Vector2f vSize = intro.getVirusSize();
							const sf::FloatRect virusBounds(
								{ mainSize.x - vSize.x - 24.f, mainSize.y - vSize.y - 12.f },
								vSize
							);
							if (virusBounds.contains(clickWorld)) {
								continue;
							}
						}
					}

					if (auto req = driveExplorer.handleMainEvent(*event, thisPcWindow)) {
						launchLevel(*req);
						break;
					}
				}
			}
		}

		if (activeDrive == -1 && thisPcWindow.isOpen()) {
			driveExplorer.pollContextMenuEvents(thisPcWindow);
		}

		// Poll AntiVirus windows events
		bool shortcutTriggeredInSub = false;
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
					else if (tryHandleDebugShortcut(keyPressed->code)) {
						shortcutTriggeredInSub = true;
						break;
					}
				}
			}
			if (shortcutTriggeredInSub) break;
		}

		if (!mainWindow.isOpen()) break;

		// If user manually closed all level windows, return to the This PC window without unlocking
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
				enemies.clear();
				spikes.clear();
				currentWindow = nullptr;
				activeDrive = -1;
				activeLevelNumber = 0;
				if (thisPcWindow.isOpen()) {
					thisPcWindow.requestFocus();
				}
				else {
					mainWindow.requestFocus();
				}
			}
		}

		float dt = std::min(clock.restart().asSeconds(), 0.05f);

		if (pendingOutro) {
			outroDelayTimer += dt;
			if (outroDelayTimer >= outroDelayDuration) {
				pendingOutro = false;
				outroDelayTimer = 0.f;
				driveExplorer.closeContextMenu();
				if (thisPcWindow.isOpen()) {
					thisPcWindow.close();
				}
				if (itiWindow.isOpen()) {
					itiWindow.close();
				}
				virusInThisPc = false;
				virusOnDesktop = false;
				virusJumpActive = false;
				virusDialoguePending = false;
				intro.stopDialogue();
				outroTimer = 0.f;
				screenState = ScreenState::Outro;
				mainWindow.requestFocus();
				continue;
			}
		}

		// Update the explorer while its real window is open.
		if (activeDrive == -1 && thisPcWindow.isOpen()) {
			driveExplorer.update(thisPcWindow);
		}

		// Desktop icon hover is only meaningful when This PC and ITI windows are closed.
		if (activeDrive == -1 && !thisPcWindow.isOpen() && !itiWindow.isOpen()) {
			desktopIcons.update(mainWindow);
		}
		else {
			desktopIcons.resetHovers();
		}

		// Animate the virus jumping into the This PC window.
		if (virusJumpActive) {
			virusJumpTime += dt;
			if (virusJumpTime >= kVirusJumpDuration) {
				virusJumpTime = kVirusJumpDuration;
				virusJumpActive = false;
				// Landed: bring its speech bubble back for the This PC briefing.
				if (virusDialoguePending && virusInThisPc) {
					virusDialoguePending = false;
					intro.startDialogue(mainSize);
				}
			}
		}

		if (!virusJumpActive && virusInThisPc && activeDrive == -1 && intro.isDialogueActive()) {
			intro.updateDialogue(dt);
		}

		// Render the desktop wallpaper + icons (+ the virus before This PC opens).
		mainWindow.clear(sf::Color(20, 20, 30));
		mainMenu.drawDesktop(mainWindow);
		desktopIcons.draw(mainWindow);
		if (virusOnDesktop) {
			intro.drawVirus(mainWindow);
		}
		cursor.draw(mainWindow);
		mainWindow.display();

		// Render the ITI thank-you window on top of the desktop when open.
		if (itiWindow.isOpen()) {
			itiWindow.clear(sf::Color(220, 220, 220));

			sf::RectangleShape itiRect(mainSize);
			itiRect.setTexture(&itiScreenTexture, true);
			itiWindow.draw(itiRect);

			const sf::Vector2f closeMouse = itiWindow.mapPixelToCoords(sf::Mouse::getPosition(itiWindow));
			const bool closeHovered = itiCloseBounds.contains(closeMouse);

			sf::CircleShape closeCircle(20.f);
			closeCircle.setOrigin({ 20.f, 20.f });
			closeCircle.setPosition(itiCloseCenter);
			closeCircle.setFillColor(closeHovered ? sf::Color(225, 70, 70) : sf::Color(175, 45, 45));
			closeCircle.setOutlineThickness(2.f);
			closeCircle.setOutlineColor(sf::Color(255, 255, 255, 210));
			itiWindow.draw(closeCircle);

			sf::RectangleShape closeX({ 19.f, 3.f });
			closeX.setOrigin({ 9.5f, 1.5f });
			closeX.setPosition(itiCloseCenter);
			closeX.setFillColor(sf::Color::White);
			closeX.setRotation(sf::degrees(45.f));
			itiWindow.draw(closeX);
			closeX.setRotation(sf::degrees(-45.f));
			itiWindow.draw(closeX);

			cursor.draw(itiWindow);
			itiWindow.display();
		}

		// Render the real This PC window on top of the desktop.
		if (thisPcWindow.isOpen()) {
			// Cream matching the explorer art, so nothing behind the
			// (now edge-filled) background image can show through black.
			thisPcWindow.clear(sf::Color(246, 244, 221));
			driveExplorer.drawMain(thisPcWindow);

			if (virusInThisPc && intro.hasVirus()) {
				const sf::Vector2f virusSize = intro.getVirusSize();
				const sf::Vector2f restPosition = {
					mainSize.x - virusSize.x - 24.f,
					mainSize.y - virusSize.y - 12.f
				};
				sf::Vector2f drawPosition = restPosition;

				if (virusJumpActive) {
					const float t = std::clamp(virusJumpTime / kVirusJumpDuration, 0.f, 1.f);
					const float ease = 1.f - std::pow(1.f - t, 3.f);
					const sf::Vector2f startPosition = {
						restPosition.x + 90.f,
						mainSize.y + virusSize.y * 0.55f
					};
					drawPosition = startPosition + (restPosition - startPosition) * ease;
					drawPosition.y -= std::sin(t * 3.14159265358979323846f) * 80.f;
				}

				intro.drawVirusAt(thisPcWindow, drawPosition);

				if (!virusJumpActive && intro.isDialogueActive()) {
					intro.drawDialogue(thisPcWindow, restPosition, virusSize, mainSize);
				}
			}

			// Borderless-window close button, drawn in the explorer view space.
			const sf::Vector2f closeMouse = thisPcWindow.mapPixelToCoords(sf::Mouse::getPosition(thisPcWindow));
			const bool closeHovered = activeDrive == -1 && thisPcCloseBounds.contains(closeMouse);

			sf::CircleShape closeCircle(20.f);
			closeCircle.setOrigin({ 20.f, 20.f });
			closeCircle.setPosition(thisPcCloseCenter);
			closeCircle.setFillColor(activeDrive == -1
				? (closeHovered ? sf::Color(225, 70, 70) : sf::Color(175, 45, 45))
				: sf::Color(110, 110, 110));
			closeCircle.setOutlineThickness(2.f);
			closeCircle.setOutlineColor(sf::Color(255, 255, 255, 210));
			thisPcWindow.draw(closeCircle);

			sf::RectangleShape closeX({ 19.f, 3.f });
			closeX.setOrigin({ 9.5f, 1.5f });
			closeX.setPosition(thisPcCloseCenter);
			closeX.setFillColor(sf::Color::White);
			closeX.setRotation(sf::degrees(45.f));
			thisPcWindow.draw(closeX);
			closeX.setRotation(sf::degrees(-45.f));
			thisPcWindow.draw(closeX);

			cursor.draw(thisPcWindow);
			thisPcWindow.display();

			if (activeDrive == -1) {
				driveExplorer.drawContextMenu();
			}
		}

		if (activeDrive == -1) {
			continue;
		}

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

		// Safety un-embed: if the player is slightly embedded in a hand-drawn floor edge, lift out cleanly
		if (currentWindow && currentWindow->isOpen()) {
			std::size_t curIndex = static_cast<std::size_t>(currentWindow - windows.data());
			sf::Vector2f curPos = player.getPosition();
			if (HitsLevelSolid(*currentWindow, curIndex, currentLevel, player.getHitboxAt(curPos))) {
				float minWinY = static_cast<float>(currentWindow->getPosition().y);
				for (int lift = 1; lift <= 16; ++lift) {
					sf::Vector2f lifted(curPos.x, std::max(minWinY, curPos.y - static_cast<float>(lift)));
					if (!HitsLevelSolid(*currentWindow, curIndex, currentLevel, player.getHitboxAt(lifted))) {
						player.setPosition(lifted);
						break;
					}
				}
			}
		}

		// Update
		bool wasGrounded = player.isGrounded();
		float horiz = player.getHorizontalInput();
		if (horiz > 0.f) player.setFacingRight(true);
		else if (horiz < 0.f) player.setFacingRight(false);

		bool tryingToMove = (horiz != 0.f) || player.isJumpKeyPressed();
		if (tryingToMove) allowWindowSwitch = true;

		bool jumpedThisFrame = player.tryJump();
		player.applyGravity(dt);

		sf::Vector2f delta(horiz * player.getSpeed() * dt, player.getVelocityY() * dt);

		constexpr float MAX_SLOPE_STEP_UP = 14.f;
		constexpr float MAX_SLOPE_SNAP_DOWN = 10.f;
		constexpr float MAX_WINDOW_SEAM_STEP_UP = 24.f;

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
				if (axisDir.x != 0.f) {
					// Horizontal move with smooth pixel-by-pixel slope step-up & downhill snap
					float totalDist = std::abs(nextPos.x - startPos.x);
					int steps = static_cast<int>(std::ceil(totalDist));
					sf::Vector2f cur = startPos;

					for (int s = 1; s <= steps; ++s) {
						float targetX = (s == steps)
							? nextPos.x
							: (startPos.x + axisDir.x * static_cast<float>(s));
						sf::Vector2f cand(targetX, cur.y);

						if (!HitsLevelSolid(*currentWindow, curIndex, currentLevel, player.getHitboxAt(cand))) {
							cur = cand;
							// Keep smoothly grounded when walking down a gentle hand-drawn slope
							if (wasGrounded && !jumpedThisFrame && player.getVelocityY() >= 0.f) {
								sf::Vector2f probe1(cur.x, std::min(maxY, cur.y + 1.f));
								if (!HitsLevelSolid(*currentWindow, curIndex, currentLevel, player.getHitboxAt(probe1))) {
									for (int drop = 2; drop <= static_cast<int>(MAX_SLOPE_SNAP_DOWN); ++drop) {
										float testY = cur.y + static_cast<float>(drop);
										if (testY > maxY) break;
										if (HitsLevelSolid(*currentWindow, curIndex, currentLevel, player.getHitboxAt({ cur.x, testY }))) {
											cur.y = testY - 1.f;
											break;
										}
									}
								}
							}
						}
						else {
							// Try stepping up small floor unevenness / hand-drawn slopes (up to MAX_SLOPE_STEP_UP px)
							bool stepped = false;
							for (int up = 1; up <= static_cast<int>(MAX_SLOPE_STEP_UP); ++up) {
								float testY = cur.y - static_cast<float>(up);
								if (testY < minY) break;
								sf::Vector2f steppedPos(targetX, testY);
								if (!HitsLevelSolid(*currentWindow, curIndex, currentLevel, player.getHitboxAt(steppedPos))) {
									cur = steppedPos;
									stepped = true;
									break;
								}
							}
							if (!stepped) {
								break;
							}
						}
					}

					player.setPosition(cur);
					return;
				}

				if (!HitsLevelSolid(*currentWindow, curIndex, currentLevel, player.getHitboxAt(nextPos))) {
					player.setPosition(nextPos);
					if (axisDir.y != 0.f) {
						player.setGrounded(false);
					}
				}
				else {
					float dist = std::abs(nextPos.y - startPos.y);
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

				bool canEnter = !HitsLevelSolid(*nextWin, nextIndex, currentLevel, player.getHitboxAt(clampedNext));
				// Forgive small manual vertical alignment offsets when crossing horizontally between windows
				if (!canEnter && axisDir.x != 0.f) {
					for (int up = 1; up <= static_cast<int>(MAX_WINDOW_SEAM_STEP_UP); ++up) {
						float testY = clampedNext.y - static_cast<float>(up);
						if (testY < nPos.y) break;
						sf::Vector2f liftedNext(clampedNext.x, testY);
						if (!HitsLevelSolid(*nextWin, nextIndex, currentLevel, player.getHitboxAt(liftedNext))) {
							clampedNext = liftedNext;
							canEnter = true;
							break;
						}
					}
				}

				if (canEnter) {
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

		// Move enemies left/right and turn at window edges, walls, ledges, and spikes
		for (Enemy& enemy : enemies) {
			std::size_t idx = enemy.getWindowIndex();
			if (idx >= windows.size() || !windows[idx].isOpen()) continue;

			enemy.update(dt, windows[idx], [&](const sf::FloatRect& desktopHb) {
				return HitsLevelSolid(windows[idx], idx, currentLevel, desktopHb) ||
					HitsLevelSpikes(windows[idx], idx, spikes, desktopHb);
				});
		}

		// Touching a spike kills and respawns the player AND all level enemies (just like an enemy)
		bool playerRespawned = false;
		if (currentWindow && currentWindow->isOpen()) {
			std::size_t curIdx = static_cast<std::size_t>(currentWindow - windows.data());
			if (HitsLevelSpikes(*currentWindow, curIdx, spikes, player.getHitbox())) {
				SpawnPlayerInWindow0(windows, currentLevel, player, currentWindow, lastWindowPos, allowWindowSwitch);
				spawnLevelEnemies(activeDrive, activeLevelNumber);
				playerRespawned = true;
			}
		}

		// Stomping kills the enemy; touching from the side respawns the player AND all level enemies
		if (!playerRespawned && currentWindow && currentWindow->isOpen()) {
			std::size_t curIdx = static_cast<std::size_t>(currentWindow - windows.data());
			for (Enemy& enemy : enemies) {
				if (!enemy.isAlive() || enemy.getWindowIndex() != curIdx) continue;
				if (enemy.checkPlayerCollision(*currentWindow, player) == EnemyCollisionResult::PlayerKilled) {
					SpawnPlayerInWindow0(windows, currentLevel, player, currentWindow, lastWindowPos, allowWindowSwitch);
					spawnLevelEnemies(activeDrive, activeLevelNumber);
					break;
				}
			}
		}

		// Check if the player reached the fire goal in the last window (requires all enemies killed)
		if (!windows.empty() && currentWindow == &windows.back() && windows.back().isOpen()) {
			bool allEnemiesKilled = std::none_of(
				enemies.begin(),
				enemies.end(),
				[](const Enemy& enemy) { return enemy.isAlive(); }
			);

			if (allEnemiesKilled &&
				player.getHitbox().findIntersection(fireGoal.getDesktopHitbox(windows.back())).has_value())
			{
				int completedDrive = activeDrive;
				int completedLevel = activeLevelNumber;

				SetLockedWindow(nullptr);
				for (sf::RenderWindow& win : windows) {
					if (win.isOpen()) {
						win.close();
					}
				}
				windows.clear();
				enemies.clear();
				spikes.clear();
				currentWindow = nullptr;
				activeDrive = -1;
				activeLevelNumber = 0;

				// Level 1 -> open drive interior; Level 2 -> open internal folder components
				driveExplorer.onLevelCompleted(completedDrive, completedLevel);

				if (completedDrive == 0 && completedLevel == 2) {
					pendingOutro = true;
					outroDelayTimer = 0.f;
				}

				// Return to the This PC window, now showing the updated explorer.
				openThisPcWindow(true);
				thisPcWindow.requestFocus();
				continue;
			}
		}

		// Render AntiVirus windows
		RenderLevel(windows, currentLevel, currentWindow, player, fireGoal, enemies, spikes, cursor);
	}

	mainMenu.closeTerminalWindow();
	driveExplorer.closeContextMenu();
	if (thisPcWindow.isOpen()) {
		thisPcWindow.close();
	}
	if (itiWindow.isOpen()) {
		itiWindow.close();
	}
	for (sf::RenderWindow& win : windows) {
		if (win.isOpen()) {
			win.close();
		}
	}
}
