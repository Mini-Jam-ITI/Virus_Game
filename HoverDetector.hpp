//kareem oraby
#pragma once

#include <SFML/Graphics.hpp>
#include <functional>
#include <string>

class HoverDetector
{
public:
    using Callback = std::function<void()>;

    void setOnEnter(Callback cb) { m_onEnter = std::move(cb); }
    void setOnExit(Callback cb) { m_onExit = std::move(cb); }

    // Load a PNG to use as an overlay when hovered (optional)
    bool loadHoverPng(const std::string& filePath)
    {
        m_hasHoverTexture = m_hoverTexture.loadFromFile(filePath);
        if (m_hasHoverTexture)
            m_hoverTexture.setSmooth(true);
        return m_hasHoverTexture;
    }

    void setOverlayTint(sf::Color color) noexcept { m_overlayTint = color; }

    // Standard hover update 
    template <typename DrawableT>
    void update(const DrawableT& target, const sf::RenderWindow& window)
    {
        const sf::Vector2i pixelPos = sf::Mouse::getPosition(window);
        const sf::Vector2f worldPos = window.mapPixelToCoords(pixelPos);
        updateBounds(target.getGlobalBounds(), worldPos);
    }

    // Swap mode
    void updateSwap(sf::Sprite& target,
        const sf::Texture& normalTexture,
        const sf::RenderWindow& window,
        bool resetRect = false)
    {
        update(target, window);

        if (justEntered() && m_hasHoverTexture)
            target.setTexture(m_hoverTexture, resetRect);
        else if (justExited())
            target.setTexture(normalTexture, resetRect);
    }

    // Update hover state using an explicit world-space rectangle
    void updateBounds(const sf::FloatRect& bounds, sf::Vector2f worldPos)
    {
        m_lastBounds = bounds;
        m_previousHovered = m_hovered;
        m_hovered = bounds.contains(worldPos);

        if (justEntered() && m_onEnter)
            m_onEnter();
        else if (justExited() && m_onExit)
            m_onExit();
    }

    // Overlay mode:
    void drawOverlay(sf::RenderWindow& window) const
    {
        if (!m_hovered || !m_hasHoverTexture)
            return;

        const sf::Vector2u texSize = m_hoverTexture.getSize();
        if (texSize.x == 0u || texSize.y == 0u || m_lastBounds.size.x <= 0.f || m_lastBounds.size.y <= 0.f)
            return;

        sf::Sprite overlay(m_hoverTexture);
        overlay.setPosition(m_lastBounds.position);
        overlay.setScale({
            m_lastBounds.size.x / static_cast<float>(texSize.x),
            m_lastBounds.size.y / static_cast<float>(texSize.y)
            });
        overlay.setColor(m_overlayTint);
        window.draw(overlay);
    }

    [[nodiscard]] bool isHovered() const noexcept { return m_hovered; }
    [[nodiscard]] bool justEntered() const noexcept { return m_hovered && !m_previousHovered; }
    [[nodiscard]] bool justExited() const noexcept { return !m_hovered && m_previousHovered; }
    [[nodiscard]] bool hasHoverPng() const noexcept { return m_hasHoverTexture; }

    void reset() noexcept
    {
        m_hovered = false;
        m_previousHovered = false;
    }

    // Helper for Swap mode when the cursor leaves the window (sf::Event::MouseLeft)
    void resetSwap(sf::Sprite& target, const sf::Texture& normalTexture, bool resetRect = false)
    {
        reset();
        target.setTexture(normalTexture, resetRect);
    }

private:
    bool m_hovered = false;
    bool m_previousHovered = false;
    bool m_hasHoverTexture = false;

    sf::Texture m_hoverTexture;
    sf::FloatRect m_lastBounds{};
    sf::Color m_overlayTint = sf::Color::White;

    Callback m_onEnter;
    Callback m_onExit;
};