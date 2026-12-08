#include "SoundManager.h"

using namespace std;

// Author: Nisma
SoundManager::SoundManager() : currentTrack(MusicTrack::None) {}

filesystem::path SoundManager::resolveSoundPath(const string& filename) {
    const filesystem::path candidates[3] = {
        filesystem::path("Gravity_Sokoban") / "sounds" / filename,
        filesystem::path("sounds") / filename,
        filesystem::path("..") / "Gravity_Sokoban" / "sounds" / filename
    };

    for (const auto& path : candidates) {
        if (filesystem::exists(path)) {
            return path;
        }
    }
    return candidates[0];
}

bool SoundManager::loadAll() {
    const char* files[6] = {
        "hole_drop.mp3",
        "goal_chime.mp3",
        "teleport.ogg",
        "lift_jump.ogg",
        "lava.ogg",
        "water.ogg"
    };

    bool ok = true;
    for (int i = 0; i < 6; ++i) {
        if (buffers[i].loadFromFile(resolveSoundPath(files[i]))) {
            sounds[i].emplace(buffers[i]);
            sounds[i]->setVolume(80.f);
        } else {
            ok = false;
        }
    }

    if (baseMusic.openFromFile(resolveSoundPath("bgm_main.mp3"))) {
        baseMusic.setLooping(true);
        baseMusic.setVolume(32.f);
    } else {
        ok = false;
    }

    if (upperLayerMusic.openFromFile(resolveSoundPath("bgm_upper_layer.mp3"))) {
        upperLayerMusic.setLooping(true);
        upperLayerMusic.setVolume(35.f);
    } else {
        ok = false;
    }

    return ok;
}

void SoundManager::playMusic(MusicTrack track) {
    if (currentTrack == track) {
        return;
    }
    currentTrack = track;
    baseMusic.stop();
    upperLayerMusic.stop();

    if (track == MusicTrack::Base && baseMusic.getDuration() > sf::Time::Zero) {
        baseMusic.play();
    } else if (track == MusicTrack::UpperLayer && upperLayerMusic.getDuration() > sf::Time::Zero) {
        upperLayerMusic.play();
    }
}

void SoundManager::playEffect(Effect effect) {
    auto& slot = sounds[static_cast<int>(effect)];
    if (slot.has_value()) {
        slot->play();
    }
}
