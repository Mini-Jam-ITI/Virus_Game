//kareem oraby
#pragma once

#include <SFML/Graphics.hpp>
#include <functional>

class ClickDetector
{
public:
    using Callback = std::function<void()>;

    explicit ClickDetector(sf::Mouse::Button button = sf::Mouse::Button::Left) noexcept
        : m_button(button)
    {
    }

    void setButton(sf::Mouse::Button button) noexcept { m_button = button; }
    void setOnClick(Callback cb) { m_onClick = std::move(cb); }

    template <typename DrawableT>
    bool handleEvent(const sf::Event& event,
        const DrawableT& target,
        const sf::RenderWindow& window)
    {
        return handleEventBounds(event, target.getGlobalBounds(), window);
    }

    bool handleEventBounds(const sf::Event& event,
        const sf::FloatRect& bounds,
        const sf::RenderWindow& window)
    {
        const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>();
        if (!pressed || pressed->button != m_button)
            return false;

        const sf::Vector2f worldPos = window.mapPixelToCoords(pressed->position);
        if (!bounds.contains(worldPos))
            return false;

        if (m_onClick)
            m_onClick();

        return true;
    }

private:
    sf::Mouse::Button m_button;
    Callback m_onClick;
};