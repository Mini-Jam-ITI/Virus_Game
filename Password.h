#pragma once

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <optional>
#include <string>

enum class PasswordDialogResult
{
	Pending,
	Accepted,
	Cancelled
};

bool isPasswordCorrect(const std::string& input, const std::string& expected);

class PasswordDialog
{
public:
	PasswordDialog() = default;
	PasswordDialog(const PasswordDialog&) = delete;
	PasswordDialog& operator=(const PasswordDialog&) = delete;
	PasswordDialog(PasswordDialog&&) = delete;
	PasswordDialog& operator=(PasswordDialog&&) = delete;

	bool loadFont(const std::string& fontPath = "BlockCraft.otf");

	void open(sf::RenderWindow& ownerWindow,
	          const std::string& expectedPassword,
	          const std::string& windowTitle = "Administrator Password",
	          const std::string& prompt = "Password: ",
	          unsigned int charSize = 26,
	          std::size_t maxLength = 32);

	void close();
	[[nodiscard]] bool isOpen() const;

	PasswordDialogResult pollEvents(sf::RenderWindow& ownerWindow);
	void render();

private:
	sf::RenderWindow m_window;
	sf::Font m_font;
	bool m_hasFont = false;

	// Password-window art (Art/Desktop/Folders/Enter Password.png)
	sf::Texture m_backgroundTex;
	std::optional<sf::Sprite> m_backgroundSprite;
	bool m_hasBackground = false;
	float m_uiScale = 1.f;

	std::string m_expectedPassword;
	std::string m_prompt = "Password: ";
	std::string m_password;
	sf::Vector2f m_startPos{ 32.f, 58.f };
	unsigned int m_charSize = 26;
	std::size_t m_maxLength = 32;

	sf::Clock m_blinkClock;
	bool m_isShaking = false;
	bool m_clearPasswordAfterShake = false;
	sf::Clock m_shakeClock;
};
