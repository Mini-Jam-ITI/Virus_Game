// Merged from Password Protection/Password.cpp (Marina Magdy)

#include "Password.h"
#include "WindowRecognition.h"

#include <array>
#include <cmath>
#include <iostream>
#include <optional>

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

	m_expectedPassword = expectedPassword;
	m_prompt = prompt;
	m_charSize = charSize;
	m_maxLength = maxLength;
	m_password.clear();
	m_isShaking = false;
	m_clearPasswordAfterShake = false;
	m_blinkClock.restart();

	const unsigned int winW = 540u;
	const unsigned int winH = 150u;
	const sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;

	m_window.create(sf::VideoMode({ winW, winH }), windowTitle, sf::Style::Titlebar | sf::Style::Close);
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

	sf::Text promptText(m_font, m_prompt, m_charSize);
	promptText.setPosition(m_startPos);
	promptText.setFillColor(sf::Color::White);

	const float inputX = m_startPos.x + promptText.getLocalBounds().size.x + 14.f;

	m_window.clear(sf::Color(20, 20, 20));
	m_window.draw(promptText);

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
	inputText.setPosition({ inputX + xOffset, m_startPos.y });
	inputText.setFillColor(sf::Color::White);
	m_window.draw(inputText);

	const float cursorX = inputX + inputText.getLocalBounds().size.x + 4.f;

	// Draw the cursor if blinking or shaking
	if (m_isShaking || (m_blinkClock.getElapsedTime().asMilliseconds() % 1000 < 500))
	{
		sf::RectangleShape cursor({ 2.f, static_cast<float>(m_charSize) });
		cursor.setPosition({ cursorX + xOffset, m_startPos.y + 2.f });
		cursor.setFillColor(sf::Color::White);
		m_window.draw(cursor);
	}

	m_window.display();
}
