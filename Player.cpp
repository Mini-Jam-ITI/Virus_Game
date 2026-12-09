#include "Player.h"
#include <algorithm>

Player::Player(sf::Vector2f startPos, sf::Vector2f size, float speed,
               float jumpSpeed, float gravity)
    : m_shape(size), m_speed(speed), m_jumpSpeed(jumpSpeed), m_gravity(gravity)
{
    m_shape.setFillColor(sf::Color::Green);
    m_shape.setPosition(startPos);
}

float Player::getHorizontalInput() const
{
    float dirX = 0.f;

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
        dirX -= 1.f;

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
        dirX += 1.f;

    return dirX;
}

bool Player::isJumpKeyPressed() const
{
    return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space) ||
           sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ||
           sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up);
}

bool Player::tryJump()
{
    bool jumpDown = isJumpKeyPressed();
    bool jumped = false;

    if (jumpDown && !m_jumpKeyWasPressed && m_isGrounded)
    {
        m_velocityY = -m_jumpSpeed;
        m_isGrounded = false;
        jumped = true;
    }

    m_jumpKeyWasPressed = jumpDown;
    return jumped;
}

void Player::applyGravity(float dt)
{
    constexpr float MAX_FALL_SPEED = 900.f;
    m_velocityY = std::min(m_velocityY + m_gravity * dt, MAX_FALL_SPEED);
}

void Player::update(float dt, sf::Vector2u windowSize)
{
    tryJump();
    applyGravity(dt);

    float dirX = getHorizontalInput();
    if (dirX > 0.f) setFacingRight(true);
    else if (dirX < 0.f) setFacingRight(false);

    float moveX = dirX * m_speed * dt;
    float moveY = m_velocityY * dt;
    m_shape.move({ moveX, moveY });

    // Keep inside the window
    sf::Vector2f pos = m_shape.getPosition();
    sf::Vector2f size = m_shape.getSize();
    float maxX = static_cast<float>(windowSize.x) - size.x;
    float maxY = static_cast<float>(windowSize.y) - size.y;

    if (pos.x < 0.f) pos.x = 0.f;
    if (pos.x > maxX) pos.x = maxX;

    if (pos.y < 0.f)
    {
        pos.y = 0.f;
        m_velocityY = 0.f;
    }

    if (pos.y >= maxY)
    {
        pos.y = maxY;
        m_velocityY = 0.f;
        m_isGrounded = true;
    }
    else
    {
        m_isGrounded = false;
    }

    m_shape.setPosition(pos);
}

void Player::draw(sf::RenderTarget& target) const
{
    target.draw(m_shape);
}

bool Player::loadTexture(const std::filesystem::path& path)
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

sf::FloatRect Player::getHitboxAt(sf::Vector2f pos) const
{
    sf::Vector2f size = m_shape.getSize();
    float padX = 14.f;
    float padTop = 10.f;
    float padBottom = 4.f;

    return sf::FloatRect(
        { pos.x + padX, pos.y + padTop },
        { size.x - padX * 2.f, size.y - padTop - padBottom }
    );
}

sf::FloatRect Player::getHitbox() const
{
    return getHitboxAt(m_shape.getPosition());
}

sf::Vector2f Player::getPosition() const
{
    return m_shape.getPosition();
}

sf::Vector2f Player::getSize() const
{
    return m_shape.getSize();
}

float Player::getSpeed() const
{
    return m_speed;
}

float Player::getVelocityY() const
{
    return m_velocityY;
}

bool Player::isGrounded() const
{
    return m_isGrounded;
}

void Player::setPosition(sf::Vector2f pos)
{
    m_shape.setPosition(pos);
}

void Player::move(sf::Vector2f offset)
{
    m_shape.move(offset);
}

void Player::setVelocityY(float vy)
{
    m_velocityY = vy;
}

void Player::setGrounded(bool grounded)
{
    m_isGrounded = grounded;
}

void Player::setFacingRight(bool facingRight)
{
    if (m_facingRight == facingRight)
    {
        return;
    }

    m_facingRight = facingRight;
    updateTextureFacing();
}

void Player::updateTextureFacing()
{
    sf::Vector2u texSize = m_texture.getSize();
    if (texSize.x == 0 || texSize.y == 0)
    {
        return;
    }

    int w = static_cast<int>(texSize.x);
    int h = static_cast<int>(texSize.y);

    // hero.png faces left by default; flip horizontally when facing right
    if (m_facingRight)
    {
        m_shape.setTextureRect(sf::IntRect({ w, 0 }, { -w, h }));
    }
    else
    {
        m_shape.setTextureRect(sf::IntRect({ 0, 0 }, { w, h }));
    }
}
