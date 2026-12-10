#include "sound.h"
#include <iostream>

bool SoundPlayer::play(const std::string& path, bool loop, float volume)
{
    m_sound.reset();   // stop and release any previous sound before replacing the buffer

    if (!m_buffer.loadFromFile(path)) {
        std::cerr << "Failed to load sound: " << path << std::endl;
        return false;
    }

    m_sound.emplace(m_buffer);
    m_sound->setLooping(true);
    m_sound->setVolume(volume);   // 0 to 100
    m_sound->play();
    return true;
}

void SoundPlayer::stop()
{
    if (m_sound)
        m_sound->stop();
}

bool SoundPlayer::isPlaying() const
{
    return m_sound && m_sound->getStatus() == sf::Sound::Status::Playing;
}