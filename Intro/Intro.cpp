//
//  Intro.cpp
//  SFML_FirstProject
//
//  Created by Marina Magdy on 10/12/2026.
//

#include "Intro.h"
#include <iostream>
#include <algorithm>
#include <cmath>

namespace {
    float EaseOutCubic(float t) {
        float u = 1.f - t;
        return 1.f - u * u * u;
    }

    float EaseOutBack(float t) {
        float c1 = 1.70158f;
        float c3 = c1 + 1.f;
        return 1.f + c3 * std::pow(t - 1.f, 3.f) + c1 * std::pow(t - 1.f, 2.f);
    }
}

bool Intro::load(const std::string& assetDir, sf::Vector2f screenSize) {
    // 1. Load Popup
    const std::string popPath = assetDir + "Warning.png";
    if (!m_popupTexture.loadFromFile(popPath)) return false;
    m_popupTexture.setSmooth(false);
    m_popupSprite.emplace(m_popupTexture);

    const float margin = 50.f;
    float scale = (screenSize.x * 0.20f) / static_cast<float>(m_popupTexture.getSize().x);
    m_popupSprite->setScale({ scale, scale });

    float pW = m_popupTexture.getSize().x * scale;
    float pH = m_popupTexture.getSize().y * scale;

    m_popupEnd   = { screenSize.x - pW - margin, screenSize.y - pH - margin };
    m_popupStart = { m_popupEnd.x, screenSize.y };
    m_popupSprite->setPosition(m_popupStart);

    // 2. Load Virus
    const std::string virPath = assetDir + "Layer 47 copy.png";
    if (!m_virusTexture.loadFromFile(virPath)) return false;
    m_virusTexture.setSmooth(true);
    m_virusSprite.emplace(m_virusTexture);

    float vScale = (screenSize.x * 0.08f) / static_cast<float>(m_virusTexture.getSize().x);
    m_virusSprite->setScale({ vScale, vScale });

    float vW = m_virusTexture.getSize().x * vScale;
    float vH = m_virusTexture.getSize().y * vScale;

    m_virusEnd = {
        (m_popupEnd.x + pW * 0.5f) - (vW * 0.5f),
        m_popupEnd.y - vH
    };
    m_virusStart = { m_virusEnd.x, screenSize.y };
    m_virusSprite->setPosition(m_virusStart);

    // 3. Load Speech Bubble
    const std::string bubblePath = assetDir + "speech bubble.png";
    if (!m_bubbleTexture.loadFromFile(bubblePath)) {
        std::cerr << "Intro: failed to load " << bubblePath << "\n";
        return false;
    }
    m_bubbleTexture.setSmooth(true);
    m_bubbleSprite.emplace(m_bubbleTexture);

    // Calculate scale
    m_bubbleTargetScale = (screenSize.x * 0.30f) / static_cast<float>(m_bubbleTexture.getSize().x);
    sf::Vector2u bSize = m_bubbleTexture.getSize();
    m_bubbleSprite->setOrigin({ static_cast<float>(bSize.x), static_cast<float>(bSize.y) });

    // Position it above and slightly to the left of the virus
    m_bubblePos = {
        m_virusEnd.x + vW * 0.5f + 190.f,  // Anchor to center of virus X
        m_virusEnd.y + 10.f        // Slightly above the virus head
    };
    m_bubbleSprite->setPosition(m_bubblePos);

    // Start completely shrunk (invisible)
    m_bubbleSprite->setScale({ 0.f, 0.f });
    
    
    // 4. Load Font & Text
    const std::string fontPath = assetDir + "BlockCraft.otf";
    if (!m_font.openFromFile(fontPath)) {
        std::cerr << "Intro: failed to load font " << fontPath << "\n";
        return false;
    }

   
    m_text.emplace(m_font, "", 30); // 24 is the font size, adjust as needed
    m_text->setFillColor(sf::Color::Black);

   
    m_messages = {
        "Hello human...",
        "I am a virus.",
        "Help me hack this device!",
        "Open ThisPC"
    };

    // Position the text inside the bubble...
    float paddingX = -170.f;
    float paddingY = 30.f;
    
    m_text->setPosition({ m_bubblePos.x - (m_bubbleTexture.getSize().x * m_bubbleTargetScale * 0.5f) + paddingX,
                          m_bubblePos.y - (m_bubbleTexture.getSize().y * m_bubbleTargetScale) + paddingY });
    m_text->setFillColor(sf::Color::Black);

    return true;
}

void Intro::update(float dt) {
    m_elapsed += dt;

    // Phase 1: Popup slides up (0.0s to 0.7s)
    if (m_popupSprite) {
        float t = std::clamp(m_elapsed / 0.7f, 0.f, 1.f);
        m_popupSprite->setPosition(m_popupStart + (m_popupEnd - m_popupStart) * EaseOutCubic(t));
    }

    // Phase 2: Virus bounces up (1.5s to 2.2s)
    if (m_elapsed > 1.5f && m_virusSprite) {
        float t = std::clamp((m_elapsed - 1.5f) / 0.7f, 0.f, 1.f);
        m_virusSprite->setPosition(m_virusStart + (m_virusEnd - m_virusStart) * EaseOutBack(t));
    }

    // Phase 3: Speech bubble pops open (2.2s onwards)
    if (m_elapsed > 2.2f && m_bubbleSprite) {
        // 0.5s duration for the pop effect
        float t = std::clamp((m_elapsed - 2.2f) / 0.5f, 0.f, 1.f);
        float currentScale = m_bubbleTargetScale * EaseOutBack(t);
        m_bubbleSprite->setScale({ currentScale, currentScale });
    }
    // Phase 4: Typewriter text sequence
    if (m_elapsed > 2.7f && m_text && m_currentMsgIndex < m_messages.size()) {
        const std::string& currentMsg = m_messages[m_currentMsgIndex];

        if (m_charsDisplayed < currentMsg.size()) {
            // Still typing the current message
            m_typeTimer += dt;
            
            if (m_typeTimer >= 0.05f) { // 0.05f = typing speed
                m_typeTimer -= 0.05f;
                m_charsDisplayed++;
                m_text->setString(currentMsg.substr(0, m_charsDisplayed));
            }
        }
        else {
            // Finished typing! Now wait a bit before showing the next message.
            m_readDelayTimer += dt;
            
            if (m_readDelayTimer >= 1.5f) { // 1.5 seconds to read
                m_currentMsgIndex++;         // Move to next message
                m_charsDisplayed = 0;        // Reset typing progress
                m_typeTimer = 0.f;
                m_readDelayTimer = 0.f;      // Reset the wait timer
                
                if (m_currentMsgIndex < m_messages.size()) {
                    // Clear the text so the next message starts fresh
                    m_text->setString("");
                } else {
                    // All messages are finished (you can trigger the next part of the intro here later)
                    //m_text->setString("");
                }
            }
        }
    }
}

void Intro::draw(sf::RenderWindow& window) {
    
    if (m_bubbleSprite && m_elapsed > 2.2f)
        window.draw(*m_bubbleSprite);

    if (m_popupSprite)
        window.draw(*m_popupSprite);
    
    if (m_virusSprite)
        window.draw(*m_virusSprite);
    
    if (m_text && m_elapsed > 2.7f)
        window.draw(*m_text);
}
