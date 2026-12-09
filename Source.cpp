#include <iostream>
#include <SFML/Graphics.hpp>
#include <math.h>
#include <cmath>
#include <array> 

#include "WindowRecognition.h"
#include "Window.h"
#include "Player.h"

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
};

void LoadLevel(LevelAssets& level, const std::string& levelDir, std::size_t windowCount) {
	if (!level.bgTexture.loadFromFile(levelDir + "bg.png")) {
		cerr << "Failed to load: " << levelDir << "bg.png" << endl;
	}
	level.bgTexture.setSmooth(true);

	level.levelTextures.resize(windowCount);
	for (std::size_t i = 0; i < windowCount; ++i) {
		std::string path = levelDir + std::to_string(i + 1) + ".png";
		if (!level.levelTextures[i].loadFromFile(path)) {
			cerr << "Failed to load: " << path << endl;
		}
		level.levelTextures[i].setSmooth(true);
	}
}

void RenderLevel(
	std::vector<sf::RenderWindow>& windows,
	const LevelAssets& level,
	sf::RenderWindow* currentWindow,
	const Player& player)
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
			}
		}

		sf::FloatRect desktopRect(
			sf::Vector2f(win.getPosition()),
			winSize
		);
		win.setView(sf::View(desktopRect));

		if (&win == currentWindow) {
			player.draw(win);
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
		winPos.y + winSize.y - playerSize.y
	);

	player.setPosition(spawnPos);
	player.setVelocityY(0.f);
	player.setGrounded(true);
}

int main() {
	auto windows = createRandomWindows(
		4,
		{ "AntiVirus 1", "AntiVirus 2", "AntiVirus 3", "AntiVirus 4" },
		{ 500u, 500u }
	);

	sf::RenderWindow* currentWindow = nullptr;
	sf::Vector2i lastWindowPos(0, 0);
	bool allowWindowSwitch = false;

	sf::Vector2f playerSize(80.f, 70.f);
	Player player({ 0.f, 0.f }, playerSize, 300.f);
	if (!player.loadTexture("Art/Characters/hero.png")) {
		cerr << "Failed to load player texture: Art/Characters/hero.png" << endl;
	}

	SpawnPlayerInWindow0(windows, player, currentWindow, lastWindowPos, allowWindowSwitch);

	LevelAssets currentLevel;
	LoadLevel(currentLevel, "Art/Levels/E Drive/Level 1/", windows.size());

	sf::Clock clock;

	windows[0].setFramerateLimit(60);
	while (true) {
		bool anyOpen = false;
		for (sf::RenderWindow& win : windows) {
			if (!win.isOpen()) continue;
			anyOpen = true;

			while (const auto event = win.pollEvent()) {
				if (event->is<sf::Event::Closed>()) {
					win.close();
				}
			}
		}
		if (!anyOpen) break;

		// If the user drags the current window, keep the player moving with it
		if (currentWindow && currentWindow->isOpen()) {
			sf::Vector2i winPos = currentWindow->getPosition();
			if (winPos != lastWindowPos) {
				player.move(sf::Vector2f(winPos - lastWindowPos));
				lastWindowPos = winPos;
			}
		}

		// Update
		float dt = std::min(clock.restart().asSeconds(), 0.05f);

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

			sf::Vector2f size = player.getSize();
			sf::Vector2f curPos(currentWindow->getPosition());
			sf::Vector2f curSize(currentWindow->getSize());

			float minX = curPos.x;
			float maxX = curPos.x + curSize.x - size.x;
			float minY = curPos.y;
			float maxY = curPos.y + curSize.y - size.y;

			if (nextPos.x >= minX && nextPos.x <= maxX &&
				nextPos.y >= minY && nextPos.y <= maxY) {
				player.setPosition(nextPos);
				if (axisDir.y != 0.f) {
					player.setGrounded(false);
				}
				return;
			}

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
				currentWindow = nextWin;
				SetLockedWindow(currentWindow);
				lastWindowPos = currentWindow->getPosition();
				sf::Vector2f nPos(nextWin->getPosition());
				sf::Vector2f nSize(nextWin->getSize());
				player.setPosition({
					std::clamp(nextPos.x, nPos.x, nPos.x + nSize.x - size.x),
					std::clamp(nextPos.y, nPos.y, nPos.y + nSize.y - size.y)
				});
				if (axisDir.y != 0.f) {
					player.setGrounded(false);
				}
			}
			else {
				player.setPosition({
					std::clamp(nextPos.x, minX, maxX),
					std::clamp(nextPos.y, minY, maxY)
				});
				if (axisDir.y > 0.f) {
					player.setVelocityY(0.f);
					player.setGrounded(true);
				}
				else if (axisDir.y < 0.f) {
					player.setVelocityY(0.f);
				}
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

		// Render
		RenderLevel(windows, currentLevel, currentWindow, player);
	}
}