#ifndef SOUND_MANAGER_H
#define SOUND_MANAGER_H

#include <SFML/Audio.hpp>
#include <filesystem>
#include <optional>
#include <string>

using namespace std;

// Author: Nisma
class SoundManager {
public:
    enum class MusicTrack {
        None,
        Base,
        UpperLayer
    };

    enum class Effect {
        HoleDrop = 0,
        GoalChime,
        Teleport,
        LiftJump,
        Lava,
        Water
    };

private:
    sf::SoundBuffer buffers[6];
    optional<sf::Sound> sounds[6];
    sf::Music baseMusic;
    sf::Music upperLayerMusic;
    MusicTrack currentTrack;

    static filesystem::path resolveSoundPath(const string& filename);

public:
    SoundManager();

    bool loadAll();
    void playMusic(MusicTrack track);
    void playEffect(Effect effect);
};

#endif
