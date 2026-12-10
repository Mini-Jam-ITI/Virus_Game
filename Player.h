#pragma once
#include <SFML/Graphics.hpp>
#include <filesystem>

class Player
{
public:
    Player(sf::Vector2f startPos, sf::Vector2f size, float speed,
           float jumpSpeed = 500.f, float gravity = 1300.f);

    // Reads keyboard, applies gravity/jump, moves the player, keeps it inside the given bounds
    void update(float dt, sf::Vector2u windowSize);
    void draw(sf::RenderTarget& target) const;
    bool loadTexture(const std::filesystem::path& path);

    float getHorizontalInput() const;
    bool isJumpKeyPressed() const;
    bool tryJump();
    void applyGravity(float dt);

    sf::Vector2f getPosition() const;
    sf::FloatRect getHitboxAt(sf::Vector2f pos) const;
    sf::FloatRect getHitbox() const;
    sf::Vector2f getSize() const;
    float getSpeed() const;
    float getVelocityY() const;
    bool isGrounded() const;

    void setPosition(sf::Vector2f pos);
    void move(sf::Vector2f offset);
    void setVelocityY(float vy);
    void setGrounded(bool grounded);
    void setFacingRight(bool facingRight);

private:
    void updateTextureFacing();

    sf::Texture m_texture;
    sf::RectangleShape m_shape;
    float m_speed;
    float m_jumpSpeed;
    float m_gravity;
    float m_velocityY = 0.f;
    bool m_isGrounded = false;
    bool m_jumpKeyWasPressed = false;
    bool m_facingRight = false;
};
