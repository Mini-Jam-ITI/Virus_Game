#pragma once
#include <SFML/Graphics.hpp>
#include <cstddef>
#include <filesystem>
#include <functional>
#include "Player.h"

enum class EnemyCollisionResult
{
    None,
    EnemyKilled,
    PlayerKilled
};

struct EnemySpawnSpec
{
    std::size_t windowIndex = 0;  // 0-based index into windows (0 = Window 1, 1 = Window 2, ...)
    float spawnXRatio = 0.5f;     // Horizontal spawn ratio within the window (0.0 = left, 1.0 = right)
    float speed = 120.f;          // Horizontal patrol speed (px/s)
    sf::Vector2f size{ 70.f, 65.f };
    bool startFacingRight = true;
};

class Enemy
{
public:
    Enemy(std::size_t windowIndex, sf::Vector2f localPos, sf::Vector2f size,
          float speed, bool textureFacesRight = false);

    Enemy(const Enemy&) = delete;
    Enemy& operator=(const Enemy&) = delete;
    Enemy(Enemy&& other) noexcept;
    Enemy& operator=(Enemy&& other) noexcept;

    void spawnOnWindowFloor(std::size_t windowIndex, const sf::RenderWindow& win,
                            const sf::Image* levelImage, float spawnXRatio = 0.5f);

    void update(float dt, const sf::RenderWindow& win,
                const std::function<bool(const sf::FloatRect&)>& hitsSolid);

    void setLocalPosition(sf::Vector2f pos);
    void setFacingRight(bool facingRight);
    void kill();

    bool isAlive() const;
    bool isFacingRight() const;
    std::size_t getWindowIndex() const;
    float getSpeed() const;
    sf::Vector2f getLocalPosition() const;
    sf::Vector2f getSize() const;

    sf::FloatRect getLocalHitboxAt(sf::Vector2f localPos) const;
    sf::FloatRect getDesktopHitboxAt(const sf::RenderWindow& win, sf::Vector2f localPos) const;
    sf::FloatRect getDesktopHitbox(const sf::RenderWindow& win) const;

    bool loadTexture(const std::filesystem::path& path);
    void draw(sf::RenderTarget& target, bool drawHitbox = false) const;

    EnemyCollisionResult checkPlayerCollision(
        const sf::RenderWindow& win,
        Player& player,
        float bounceVelocity = -360.f);

private:
    void updateTextureFacing();

    std::size_t m_windowIndex = 0;
    sf::Texture m_texture;
    sf::RectangleShape m_shape;
    float m_speed = 110.f;
    bool m_facingRight = true;
    bool m_textureFacesRight = false;
    bool m_alive = true;
};
