// Merged from Password Protection/Password.cpp (Marina Magdy)

#include "Password.h"
#include "WindowRecognition.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <optional>

namespace
{
	// Dimensions of Art/Desktop/Folders/Enter Password.png
	constexpr unsigned int kArtWidth = 715u;
	constexpr unsigned int kArtHeight = 412u;

	// Position of the write space that follows the baked-in "PASSWORD:" label
	constexpr float kArtInputX = 282.f;
	constexpr float kArtInputTop = 282.f;

	// The baked-in label was drawn at this font size, so typed text matches it
	constexpr unsigned int kArtFontSize = 46u;
}

bool isPasswordCorrect(const std::string& input, const std::string& expected)
{
	return expected.compare(input) == 0;
}

bool PasswordDialog::loadFont(const std::string& fontPath)
{
	if (m_font.openFromFile(fontPath))
	{
		m_hasFont = true;
		return true;
	}

	const std::array<const char*, 3> fallbacks = {
		"C:/Windows/Fonts/consola.ttf",
		"C:/Windows/Fonts/segoeui.ttf",
		"C:/Windows/Fonts/arial.ttf"
	};
	for (const char* path : fallbacks)
	{
		if (m_font.openFromFile(path))
		{
			m_hasFont = true;
			return true;
		}
	}

	std::cerr << "Failed to load password font: " << fontPath << std::endl;
	return false;
}

void PasswordDialog::open(sf::RenderWindow& ownerWindow,
                          const std::string& expectedPassword,
                          const std::string& windowTitle,
                          const std::string& prompt,
                          unsigned int charSize,
                          std::size_t maxLength)
{
	close();

	if (!m_hasFont)
	{
		loadFont();
	}

	if (!m_hasBackground)
	{
		if (m_backgroundTex.loadFromFile("Art/Desktop/Folders/Enter Password.png"))
		{
			m_backgroundTex.setSmooth(true);
			m_backgroundSprite.emplace(m_backgroundTex);
			m_hasBackground = true;
		}
		else
		{
			std::cerr << "Failed to load password background art" << std::endl;
		}
	}

	m_expectedPassword = expectedPassword;
	m_prompt = prompt;
	m_maxLength = maxLength;
	m_password.clear();
	m_isShaking = false;
	m_clearPasswordAfterShake = false;
	m_blinkClock.restart();

	const sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;

	unsigned int winW = 540u;
	unsigned int winH = 150u;
	m_uiScale = 1.f;
	m_charSize = charSize;

	std::uint32_t windowStyle = sf::Style::Titlebar | sf::Style::Close;
	if (m_hasBackground)
	{
		// Fit the art inside the desktop while keeping its exact aspect ratio
		m_uiScale = std::min(1.f, std::min(
			(static_cast<float>(desktop.x) * 0.85f) / static_cast<float>(kArtWidth),
			(static_cast<float>(desktop.y) * 0.85f) / static_cast<float>(kArtHeight)
		));
		winW = std::max(1u, static_cast<unsigned int>(std::lround(static_cast<float>(kArtWidth) * m_uiScale)));
		winH = std::max(1u, static_cast<unsigned int>(std::lround(static_cast<float>(kArtHeight) * m_uiScale)));
		m_charSize = std::max(8u, static_cast<unsigned int>(std::lround(static_cast<float>(kArtFontSize) * m_uiScale)));
		// Keep typed text inside the art's write space
		m_maxLength = std::min<std::size_t>(maxLength, 15u);
		// The art is the whole dialog UI
		//windowStyle = sf::Style::None;
	}

	m_window.create(sf::VideoMode({ winW, winH }), windowTitle, windowStyle);
	m_window.setPosition({
		static_cast<int>((desktop.x - winW) / 2u),
		static_cast<int>((desktop.y - winH) / 2u)
	});
	m_window.setFramerateLimit(60);
	SetWindowOwner(m_window, ownerWindow);
	m_window.requestFocus();
}

void PasswordDialog::close()
{
	if (m_window.isOpen())
	{
		m_window.close();
	}
	m_password.clear();
	m_isShaking = false;
	m_clearPasswordAfterShake = false;
}

bool PasswordDialog::isOpen() const
{
	return m_window.isOpen();
}

PasswordDialogResult PasswordDialog::pollEvents(sf::RenderWindow& ownerWindow)
{
	if (!m_window.isOpen())
	{
		return PasswordDialogResult::Pending;
	}

	while (const std::optional event = m_window.pollEvent())
	{
		if (event->is<sf::Event::Closed>())
		{
			close();
			ownerWindow.requestFocus();
			return PasswordDialogResult::Cancelled;
		}

		// Handle control keys
		if (const auto* key = event->getIf<sf::Event::KeyPressed>())
		{
			if (key->code == sf::Keyboard::Key::Enter)
			{
				if (isPasswordCorrect(m_password, m_expectedPassword))
				{
					close();
					ownerWindow.requestFocus();
					return PasswordDialogResult::Accepted;
				}
				else
				{
					// Don't clear immediately. Let the shake finish first.
					m_clearPasswordAfterShake = true;
					m_isShaking = true;
					m_shakeClock.restart();
				}
			}
			else if (key->code == sf::Keyboard::Key::Backspace)
			{
				if (!m_password.empty() && !m_isShaking)
				{
					m_password.pop_back();
				}
			}
			else if (key->code == sf::Keyboard::Key::Escape)
			{
				close();
				ownerWindow.requestFocus();
				return PasswordDialogResult::Cancelled;
			}
		}

		// Handle typing
		if (const auto* te = event->getIf<sf::Event::TextEntered>())
		{
			const char32_t c = te->unicode;

			// Only allow typing if we aren't currently shaking
			if (c >= 32 && c < 127 && m_password.size() < m_maxLength && !m_isShaking)
			{
				m_password.push_back(static_cast<char>(c));
			}
		}
	}

	return PasswordDialogResult::Pending;
}

void PasswordDialog::render()
{
	if (!m_window.isOpen() || !m_hasFont)
	{
		return;
	}

	m_window.clear(sf::Color::Black);

	const bool usingArt = m_hasBackground && m_backgroundSprite.has_value();

	// Where the typed password begins (art space is scaled to the window)
	float inputX = m_startPos.x;
	if (usingArt)
	{
		m_backgroundSprite->setScale({ m_uiScale, m_uiScale });
		m_window.draw(*m_backgroundSprite);
		inputX = kArtInputX * m_uiScale;
	}
	else
	{
		sf::Text promptText(m_font, m_prompt, m_charSize);
		promptText.setPosition(m_startPos);
		promptText.setFillColor(sf::Color::White);
		m_window.draw(promptText);
		inputX = m_startPos.x + promptText.getLocalBounds().size.x + 14.f;
	}

	// Shake and clear logic (exact math from Password Protection/Password.cpp)
	float xOffset = 0.f;
	if (m_isShaking)
	{
		float elapsed = m_shakeClock.getElapsedTime().asSeconds();
		const float shakeDuration = 0.4f;
		const float shakeIntensity = 15.f;

		if (elapsed < shakeDuration)
		{
			xOffset = std::sin(elapsed * 100.f) * shakeIntensity * (1.0f - (elapsed / shakeDuration));
		}
		else
		{
			m_isShaking = false;

			if (m_clearPasswordAfterShake)
			{
				m_password.clear();
				m_blinkClock.restart();
				m_clearPasswordAfterShake = false;
			}
		}
	}

	// Draw the password (still visible while shaking)
	sf::Text inputText(m_font, m_password, m_charSize);
	inputText.setFillColor(sf::Color::White);

	const sf::FloatRect inputBounds = inputText.getLocalBounds();

	float textTop = m_startPos.y;
	float cursorTop = m_startPos.y + 2.f;
	float cursorHeight = static_cast<float>(m_charSize);
	float cursorGap = 4.f;

	if (usingArt)
	{
		// Align typed text with the baked-in "PASSWORD:" label
		const float glyphTop = kArtInputTop * m_uiScale;
		float glyphHeight = inputBounds.size.y;
		if (glyphHeight <= 0.f)
		{
			sf::Text sample(m_font, "A", m_charSize);
			glyphHeight = sample.getLocalBounds().size.y;
		}
		textTop = glyphTop - inputBounds.position.y;
		cursorTop = glyphTop;
		cursorHeight = std::max(2.f, glyphHeight);
		cursorGap = 4.f * m_uiScale;
	}

	inputText.setPosition({ inputX - inputBounds.position.x + xOffset, textTop });
	m_window.draw(inputText);

	const float cursorX = inputX + inputBounds.size.x + cursorGap;

	// Draw the cursor if blinking or shaking
	if (m_isShaking || (m_blinkClock.getElapsedTime().asMilliseconds() % 1000 < 500))
	{
		sf::RectangleShape cursor({ usingArt ? std::max(2.f, 2.f * m_uiScale) : 2.f, cursorHeight });
		cursor.setPosition({ cursorX + xOffset, cursorTop });
		cursor.setFillColor(sf::Color::White);
		m_window.draw(cursor);
	}

	m_window.display();
}
