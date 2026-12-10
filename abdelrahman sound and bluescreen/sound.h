#pragma once
#pragma once
#include <SFML/Audio.hpp>
#include <optional>
#include <string>

class SoundPlayer
{
public:
    // Loads the file and starts playing it. Returns false if loading fails.
    bool play(const std::string& path, bool loop = false, float volume = 100.f);
    void stop();
    bool isPlaying() const;

private:
    sf::SoundBuffer m_buffer;          // must stay alive while the sound plays
    std::optional<sf::Sound> m_sound;  // sf::Sound has no default constructor in SFML 3
};