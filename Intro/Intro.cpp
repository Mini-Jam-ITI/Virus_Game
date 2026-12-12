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
#include <sstream>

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
    
    
    // 4. Load Font & Text (fall back to the game's root font)
    const std::string fontPath = assetDir + "BlockCraft.otf";
    if (!m_font.openFromFile(fontPath) && !m_font.openFromFile("BlockCraft.otf")) {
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

    reset();
    return true;
}

void Intro::reset() {
    m_elapsed = 0.f;
    m_currentMsgIndex = 0;
    m_readDelayTimer = 0.f;
    m_charsDisplayed = 0;
    m_typeTimer = 0.f;
    stopDialogue();

    if (m_popupSprite) m_popupSprite->setPosition(m_popupStart);
    if (m_virusSprite) m_virusSprite->setPosition(m_virusStart);
    if (m_bubbleSprite) m_bubbleSprite->setScale({ 0.f, 0.f });
    if (m_text) m_text->setString("");
}

bool Intro::isFinished() const {
    if (m_messages.empty()) return true;
    if (m_currentMsgIndex >= m_messages.size()) return true;

    // The final message is considered done once every character is shown
    return m_currentMsgIndex + 1 == m_messages.size() &&
           m_charsDisplayed >= m_messages.back().size();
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

void Intro::draw(sf::RenderTarget& target) {
    
    if (m_bubbleSprite && m_elapsed > 2.2f)
        target.draw(*m_bubbleSprite);

    if (m_popupSprite)
        target.draw(*m_popupSprite);
    
    if (m_virusSprite)
        target.draw(*m_virusSprite);
    
    if (m_text && m_elapsed > 2.7f)
        target.draw(*m_text);
}

sf::Vector2f Intro::getVirusSize() const {
    if (!m_virusSprite) {
        return {};
    }

    const sf::Vector2u textureSize = m_virusTexture.getSize();
    const sf::Vector2f scale = m_virusSprite->getScale();
    return {
        static_cast<float>(textureSize.x) * scale.x,
        static_cast<float>(textureSize.y) * scale.y
    };
}

void Intro::drawVirus(sf::RenderTarget& target) const {
    if (m_virusSprite) {
        target.draw(*m_virusSprite);
    }
}

void Intro::drawVirusAt(sf::RenderTarget& target, sf::Vector2f position) const {
    if (!m_virusSprite) {
        return;
    }

    sf::Sprite virus(m_virusTexture);
    virus.setScale(m_virusSprite->getScale());
    virus.setOrigin(m_virusSprite->getOrigin());
    virus.setRotation(m_virusSprite->getRotation());
    virus.setPosition(position);
    target.draw(virus);
}

std::string Intro::wrapDialogueText(const std::string& message, unsigned int fontSize, float maxWidth) const {
    auto textWidth = [&](const std::string& s) {
        sf::Text probe(m_font, s, fontSize);
        return probe.getLocalBounds().size.x;
    };

    // Split into words, hard-splitting any single word wider than the bubble.
    std::vector<std::string> words;
    std::stringstream stream(message);
    std::string word;
    while (stream >> word) {
        while (textWidth(word) > maxWidth && word.size() > 1) {
            std::size_t fit = 1;
            for (std::size_t i = 1; i < word.size(); ++i) {
                if (textWidth(word.substr(0, i)) <= maxWidth) {
                    fit = i;
                }
                else {
                    break;
                }
            }
            words.push_back(word.substr(0, fit));
            word = word.substr(fit);
        }
        if (!word.empty()) {
            words.push_back(word);
        }
    }

    std::string result;
    std::string line;
    for (const std::string& w : words) {
        if (line.empty()) {
            line = w;
        }
        else if (textWidth(line + " " + w) <= maxWidth) {
            line += " " + w;
        }
        else {
            if (!result.empty()) result += "\n";
            result += line;
            line = w;
        }
    }
    if (!line.empty()) {
        if (!result.empty()) result += "\n";
        result += line;
    }
    return result;
}

void Intro::prepareDialogueMessage() {
    m_dialogueChars = 0;
    m_dialogueTypeTimer = 0.f;
    m_dialogueReadTimer = 0.f;
    m_dialogueVisible.clear();
    m_dialogueWrapped.clear();
    m_dialogueFontSize = 30;
    if (m_dialogueMessages.empty() || m_dialogueIndex >= m_dialogueMessages.size()) {
        return;
    }

    const float bubbleWidth = static_cast<float>(m_bubbleTexture.getSize().x) * m_dialogueBubbleScale;
    const float maxWidth = bubbleWidth * 0.76f;
    const std::string& message = m_dialogueMessages[m_dialogueIndex];

    // Shrink the font (like the intro's fixed 30px, downwards) until the
    // wrapped message fits inside the bubble in at most 4 lines.
    for (unsigned int fontSize = 30; fontSize >= 14; fontSize -= 2) {
        std::string wrapped = wrapDialogueText(message, fontSize, maxWidth);
        const std::size_t lines = 1 + static_cast<std::size_t>(std::count(wrapped.begin(), wrapped.end(), '\n'));
        m_dialogueWrapped = wrapped;
        m_dialogueFontSize = fontSize;
        if (lines <= 4 || fontSize == 14) {
            break;
        }
    }
}

void Intro::startDialogue(sf::Vector2f viewSize) {
    stopDialogue();
    if (!m_bubbleSprite || m_bubbleTexture.getSize().x == 0u) {
        return;
    }

    m_dialogueMessages = {
        "I have to delete the administration file in each drive, but some are password protected!",
        "To get to that file, I have to bypass the antivirus firewall!"
    };
    m_dialogueBubbleScale = (viewSize.x * 0.34f) / static_cast<float>(m_bubbleTexture.getSize().x);
    m_dialogueIndex = 0;
    m_dialogueElapsed = 0.f;
    m_dialogueActive = true;
    prepareDialogueMessage();
}

void Intro::stopDialogue() {
    m_dialogueActive = false;
    m_dialogueVisible.clear();
    m_dialogueElapsed = 0.f;
}

void Intro::updateDialogue(float dt) {
    if (!m_dialogueActive) {
        return;
    }
    m_dialogueElapsed += dt;

    if (m_dialogueChars < m_dialogueWrapped.size()) {
        m_dialogueTypeTimer += dt;
        while (m_dialogueTypeTimer >= 0.05f && m_dialogueChars < m_dialogueWrapped.size()) {
            m_dialogueTypeTimer -= 0.05f;
            m_dialogueChars++;
        }
        m_dialogueVisible = m_dialogueWrapped.substr(0, m_dialogueChars);
    }
    else {
        m_dialogueReadTimer += dt;
        const bool isLast = m_dialogueMessages.empty() ||
            m_dialogueIndex + 1 >= m_dialogueMessages.size();
        const float readPause = isLast ? 4.f : 2.5f;
        if (m_dialogueReadTimer >= readPause) {
            if (isLast) {
                // Both messages have been shown: hide the bubble instead of looping.
                stopDialogue();
            }
            else {
                m_dialogueIndex++;
                prepareDialogueMessage();
            }
        }
    }
}

void Intro::drawDialogue(sf::RenderTarget& target, sf::Vector2f virusPosition,
                         sf::Vector2f virusSize, sf::Vector2f viewSize) const {
    if (!m_dialogueActive || !m_bubbleSprite) {
        return;
    }

    const sf::Vector2u bubbleTexSize = m_bubbleTexture.getSize();
    if (bubbleTexSize.x == 0u || bubbleTexSize.y == 0u) {
        return;
    }

    // Pop the bubble open over 0.5s, exactly like the intro.
    const float t = std::clamp(m_dialogueElapsed / 0.5f, 0.f, 1.f);
    const float scale = m_dialogueBubbleScale * EaseOutBack(t);
    if (scale <= 0.001f) {
        return;
    }
    const sf::Vector2f displayedSize = {
        static_cast<float>(bubbleTexSize.x) * scale,
        static_cast<float>(bubbleTexSize.y) * scale
    };

    // Bottom-right of the bubble sits just above the virus's head, kept
    // inside the view (the virus rests at the view's bottom-right corner).
    const sf::Vector2f anchor = {
        std::min(viewSize.x - 12.f, virusPosition.x + virusSize.x + 12.f),
        virusPosition.y + 10.f
    };

    // Flipped horizontally: the texture's tail sits 40% from its left edge,
    // which would point well left of the virus in the corner. Mirroring it
    // puts the tail 40% from the right edge, just above the virus's head,
    // while the bubble still extends leftwards from the anchor.
    sf::Sprite bubble(m_bubbleTexture);
    bubble.setOrigin({ 0.f, static_cast<float>(bubbleTexSize.y) });
    bubble.setScale({ -scale, scale });
    bubble.setPosition(anchor);
    target.draw(bubble);

    sf::Text text(m_font, m_dialogueVisible, m_dialogueFontSize);
    text.setFillColor(sf::Color::Black);
    text.setLineSpacing(1.05f);
    text.setPosition({
        anchor.x - displayedSize.x + displayedSize.x * 0.12f,
        anchor.y - displayedSize.y + displayedSize.y * 0.16f
    });
    target.draw(text);
}

