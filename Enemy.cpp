#include "Enemy.h"
#include <algorithm>
#include <cmath>

Enemy::Enemy(std::size_t windowIndex, sf::Vector2f localPos, sf::Vector2f size,
             float speed, bool textureFacesRight)
    : m_windowIndex(windowIndex),
      m_shape(size),
      m_speed(speed),
      m_textureFacesRight(textureFacesRight)
{
    m_shape.setFillColor(sf::Color::Red);
    m_shape.setPosition(localPos);
}

Enemy::Enemy(Enemy&& other) noexcept
    : m_windowIndex(other.m_windowIndex),
      m_texture(std::move(other.m_texture)),
      m_shape(std::move(other.m_shape)),
      m_speed(other.m_speed),
      m_facingRight(other.m_facingRight),
      m_textureFacesRight(other.m_textureFacesRight),
      m_alive(other.m_alive)
{
    if (m_texture.getSize().x > 0 && m_texture.getSize().y > 0)
    {
        m_shape.setTexture(&m_texture, false);
    }
}

Enemy& Enemy::operator=(Enemy&& other) noexcept
{
    if (this != &other)
    {
        m_windowIndex = other.m_windowIndex;
        m_texture = std::move(other.m_texture);
        m_shape = std::move(other.m_shape);
        m_speed = other.m_speed;
        m_facingRight = other.m_facingRight;
        m_textureFacesRight = other.m_textureFacesRight;
        m_alive = other.m_alive;

        if (m_texture.getSize().x > 0 && m_texture.getSize().y > 0)
        {
            m_shape.setTexture(&m_texture, false);
        }
    }
    return *this;
}

void Enemy::spawnOnWindowFloor(std::size_t windowIndex, const sf::RenderWindow& win,
                               const sf::Image* levelImage, float spawnXRatio)
{
    m_windowIndex = windowIndex;
    m_alive = true;

    sf::Vector2f winSize(win.getSize());
    sf::Vector2f size = m_shape.getSize();
    float spawnX = std::clamp(winSize.x * spawnXRatio - size.x * 0.5f, 0.f, winSize.x - size.x);
    float floorY = winSize.y;

    if (levelImage)
    {
        sf::Vector2u texSize = levelImage->getSize();
        if (texSize.x > 0 && texSize.y > 0)
        {
            float scale = winSize.x / static_cast<float>(texSize.x);
            float drawHeight = static_cast<float>(texSize.y) * scale;
            float imgTopLocalY = winSize.y - drawHeight;

            unsigned int sampleX = static_cast<unsigned int>(
                std::clamp((spawnX + size.x * 0.5f) / scale, 0.f, static_cast<float>(texSize.x - 1))
            );

            int y = static_cast<int>(texSize.y) - 1;
            // Skip any thin transparent margin at the bottom edge of the image
            while (y >= 0 && levelImage->getPixel({ sampleX, static_cast<unsigned int>(y) }).a <= 128)
            {
                --y;
            }

            const int requiredHeadroomPx = std::max(1, static_cast<int>(std::ceil(size.y / scale)));
            while (y >= 0)
            {
                while (y >= 0 && levelImage->getPixel({ sampleX, static_cast<unsigned int>(y) }).a > 128)
                {
                    --y;
                }

                // Ensure the open region above this surface fits the enemy height (skips thin border slits)
                int openCount = 0;
                int checkY = y;
                while (checkY >= 0 && openCount < requiredHeadroomPx &&
                       levelImage->getPixel({ sampleX, static_cast<unsigned int>(checkY) }).a <= 128)
                {
                    ++openCount;
                    --checkY;
                }

                if (openCount >= requiredHeadroomPx || checkY < 0)
                {
                    floorY = imgTopLocalY + static_cast<float>(y + 1) * scale;
                    break;
                }

                y = checkY;
            }
        }
    }

    m_shape.setPosition({ spawnX, floorY - size.y });
}

void Enemy::update(float dt, const sf::RenderWindow& win,
                   const std::function<bool(const sf::FloatRect&)>& hitsSolid)
{
    if (!m_alive || !win.isOpen())
        return;

    sf::Vector2f winSize(win.getSize());
    sf::Vector2f pos = m_shape.getPosition();
    sf::Vector2f size = m_shape.getSize();

    float dir = m_facingRight ? 1.f : -1.f;
    float nextX = pos.x + dir * m_speed * dt;
    sf::Vector2f nextPos(nextX, pos.y);

    if (nextX < 0.f)
    {
        m_shape.setPosition({ 0.f, pos.y });
        setFacingRight(true);
        return;
    }

    if (nextX + size.x > winSize.x)
    {
        m_shape.setPosition({ winSize.x - size.x, pos.y });
        setFacingRight(false);
        return;
    }

    if (hitsSolid && hitsSolid(getDesktopHitboxAt(win, nextPos)))
    {
        setFacingRight(!m_facingRight);
        return;
    }

    sf::FloatRect nextDesktopHb = getDesktopHitboxAt(win, nextPos);
    float footProbeX = m_facingRight
        ? (nextDesktopHb.position.x + nextDesktopHb.size.x)
        : nextDesktopHb.position.x;

    sf::FloatRect floorProbe(
        { footProbeX - 2.f, nextDesktopHb.position.y + nextDesktopHb.size.y + 2.f },
        { 4.f, 8.f }
    );

    bool atWindowBottom = (nextPos.y + size.y >= winSize.y - 2.f);
    if (!atWindowBottom && hitsSolid && !hitsSolid(floorProbe))
    {
        setFacingRight(!m_facingRight);
        return;
    }

    m_shape.setPosition(nextPos);
}

void Enemy::setLocalPosition(sf::Vector2f pos)
{
    m_shape.setPosition(pos);
}

void Enemy::setFacingRight(bool facingRight)
{
    if (m_facingRight == facingRight)
        return;

    m_facingRight = facingRight;
    updateTextureFacing();
}

void Enemy::kill()
{
    m_alive = false;
}

bool Enemy::isAlive() const
{
    return m_alive;
}

bool Enemy::isFacingRight() const
{
    return m_facingRight;
}

std::size_t Enemy::getWindowIndex() const
{
    return m_windowIndex;
}

float Enemy::getSpeed() const
{
    return m_speed;
}

sf::Vector2f Enemy::getLocalPosition() const
{
    return m_shape.getPosition();
}

sf::Vector2f Enemy::getSize() const
{
    return m_shape.getSize();
}

sf::FloatRect Enemy::getLocalHitboxAt(sf::Vector2f localPos) const
{
    sf::Vector2f size = m_shape.getSize();
    float padX = 10.f;
    float padTop = 8.f;
    float padBottom = 4.f;

    return sf::FloatRect(
        { localPos.x + padX, localPos.y + padTop },
        { size.x - padX * 2.f, size.y - padTop - padBottom }
    );
}

sf::FloatRect Enemy::getDesktopHitboxAt(const sf::RenderWindow& win, sf::Vector2f localPos) const
{
    sf::FloatRect localHb = getLocalHitboxAt(localPos);
    sf::Vector2f winPos(win.getPosition());
    return sf::FloatRect(winPos + localHb.position, localHb.size);
}

sf::FloatRect Enemy::getDesktopHitbox(const sf::RenderWindow& win) const
{
    return getDesktopHitboxAt(win, m_shape.getPosition());
}

bool Enemy::loadTexture(const std::filesystem::path& path)
{
    bool loaded = m_texture.loadFromFile(path);
    if (!loaded)
    {
        loaded = m_texture.loadFromFile(std::filesystem::path("../..") / path);
    }

    if (!loaded)
    {
        return false;
    }

    m_texture.setSmooth(true);
    m_shape.setTexture(&m_texture, true);
    m_shape.setFillColor(sf::Color::White);
    updateTextureFacing();
    return true;
}

void Enemy::draw(sf::RenderTarget& target, bool drawHitbox) const
{
    if (!m_alive)
        return;

    target.draw(m_shape);

    if (drawHitbox)
    {
        sf::FloatRect ehb = getLocalHitboxAt(m_shape.getPosition());
        sf::RectangleShape outline(ehb.size);
        outline.setPosition(ehb.position);
        outline.setFillColor(sf::Color::Transparent);
        outline.setOutlineColor(sf::Color::Red);
        outline.setOutlineThickness(2.f);
        target.draw(outline);
    }
}

EnemyCollisionResult Enemy::checkPlayerCollision(
    const sf::RenderWindow& win,
    Player& player,
    float bounceVelocity)
{
    if (!m_alive)
        return EnemyCollisionResult::None;

    sf::FloatRect playerBox = player.getHitbox();
    sf::FloatRect enemyBox = getDesktopHitbox(win);

    if (!playerBox.findIntersection(enemyBox).has_value())
        return EnemyCollisionResult::None;

    float playerBottom = playerBox.position.y + playerBox.size.y;
    float enemyTop = enemyBox.position.y;
    float stompMargin = std::max(20.f, enemyBox.size.y * 0.45f);

    if (player.getVelocityY() > 0.f && playerBottom <= enemyTop + stompMargin)
    {
        m_alive = false;
        player.setVelocityY(bounceVelocity);
        player.setGrounded(false);
        return EnemyCollisionResult::EnemyKilled;
    }

    return EnemyCollisionResult::PlayerKilled;
}

void Enemy::updateTextureFacing()
{
    sf::Vector2u texSize = m_texture.getSize();
    if (texSize.x == 0 || texSize.y == 0)
        return;

    int w = static_cast<int>(texSize.x);
    int h = static_cast<int>(texSize.y);

    bool shouldFlip = (m_facingRight != m_textureFacesRight);
    if (shouldFlip)
    {
        m_shape.setTextureRect(sf::IntRect({ w, 0 }, { -w, h }));
    }
    else
    {
        m_shape.setTextureRect(sf::IntRect({ 0, 0 }, { w, h }));
    }
}
