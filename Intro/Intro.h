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
    void reset();
    void update(float dt);
    void draw(sf::RenderTarget& target);

    // True once the final message has finished typing
    [[nodiscard]] bool isFinished() const;

    // --- Virus-only helpers (used after the intro returns to the desktop) ---
    [[nodiscard]] bool hasVirus() const { return m_virusSprite.has_value(); }
    [[nodiscard]] sf::Vector2f getVirusSize() const;
    void drawVirus(sf::RenderTarget& target) const;
    void drawVirusAt(sf::RenderTarget& target, sf::Vector2f position) const;

    // --- Virus dialogue inside the This PC window (speech bubble + typewriter) ---
    void startDialogue(sf::Vector2f viewSize);
    void stopDialogue();
    void updateDialogue(float dt);
    [[nodiscard]] bool isDialogueActive() const { return m_dialogueActive; }
    void drawDialogue(sf::RenderTarget& target, sf::Vector2f virusPosition,
                      sf::Vector2f virusSize, sf::Vector2f viewSize) const;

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

    // --- This PC dialogue state ---
    std::vector<std::string>  m_dialogueMessages;
    std::string               m_dialogueWrapped;
    std::string               m_dialogueVisible;
    unsigned int              m_dialogueFontSize = 30;
    float                     m_dialogueBubbleScale = 1.f;
    std::size_t               m_dialogueIndex = 0;
    std::size_t               m_dialogueChars = 0;
    float                     m_dialogueTypeTimer = 0.f;
    float                     m_dialogueReadTimer = 0.f;
    float                     m_dialogueElapsed = 0.f;
    bool                      m_dialogueActive = false;

    std::string wrapDialogueText(const std::string& message, unsigned int fontSize, float maxWidth) const;
    void prepareDialogueMessage();
};
