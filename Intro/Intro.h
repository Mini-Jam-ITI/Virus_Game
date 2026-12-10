//
//  Intro.h
//  SFML_FirstProject
//
//  Created by Marina Magdy on 10/12/2026.
//

#pragma once
#include <SFML/Graphics.hpp>
#include <optional>
#include <string>
#include <vector>

class Intro {
public:
    bool load(const std::string& assetDir, sf::Vector2f screenSize);
    void update(float dt);
    void draw(sf::RenderWindow& window);

private:
    // --- Popup ---
    sf::Texture               m_popupTexture;
    std::optional<sf::Sprite> m_popupSprite;
    sf::Vector2f m_popupStart{};
    sf::Vector2f m_popupEnd{};

    // --- Virus Character ---
    sf::Texture               m_virusTexture;
    std::optional<sf::Sprite> m_virusSprite;
    sf::Vector2f m_virusStart{};
    sf::Vector2f m_virusEnd{};

    // --- Speech Bubble ---
    sf::Texture               m_bubbleTexture;
    std::optional<sf::Sprite> m_bubbleSprite;
    sf::Vector2f m_bubblePos{};
    float m_bubbleTargetScale = 1.f;
    
    // --- Text ---
    sf::Font                  m_font;
    std::optional<sf::Text>   m_text;
    
    
    std::vector<std::string>  m_messages;
    std::size_t               m_currentMsgIndex = 0;
    float                     m_readDelayTimer = 0.f;

    std::size_t               m_charsDisplayed = 0;
    float                     m_typeTimer = 0.f;

    // --- Timing ---
    float m_elapsed = 0.f;
};
