#pragma once
#include <SFML/Graphics.hpp>
#include <filesystem>
#include <optional>

class CustomCursor
{
public:
    bool load(const std::filesystem::path& path, sf::Vector2f hotspot = { 0.f, 0.f }, float scale = 1.f)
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
        m_sprite.emplace(m_texture);
        m_sprite->setOrigin(hotspot);
        m_sprite->setScale({ scale, scale });
        return true;
    }

    void hideSystemCursor(sf::RenderWindow& window) const
    {
        window.setMouseCursorVisible(false);
    }

    void showSystemCursor(sf::RenderWindow& window) const
    {
        window.setMouseCursorVisible(true);
    }

    void setScale(float scale)
    {
        if (m_sprite)
        {
            m_sprite->setScale({ scale, scale });
        }
    }

    void setHotspot(sf::Vector2f hotspot)
    {
        if (m_sprite)
        {
            m_sprite->setOrigin(hotspot);
        }
    }

    void draw(sf::RenderWindow& window)
    {
        if (!m_sprite || !window.isOpen())
        {
            return;
        }

        const sf::Vector2i mousePos = sf::Mouse::getPosition(window);
        const sf::Vector2u winSize = window.getSize();

        if (mousePos.x < 0 || mousePos.y < 0 ||
            mousePos.x >= static_cast<int>(winSize.x) ||
            mousePos.y >= static_cast<int>(winSize.y))
        {
            return;
        }

        const sf::View previousView = window.getView();
        window.setView(window.getDefaultView());

        m_sprite->setPosition(sf::Vector2f(mousePos));
        window.draw(*m_sprite);

        window.setView(previousView);
    }

private:
    sf::Texture m_texture;
    std::optional<sf::Sprite> m_sprite;
};