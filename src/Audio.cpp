// Implements the audio interface, using native sound playback on Windows.
#include "Audio.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <string>

namespace {
// Builds an audio file path relative to the game's assets directory.
std::string asset(const char* name) {
    return std::string("assets/audio/") + name;
}
}

// Initializes the audio system; the Windows implementation needs no extra setup.
void Audio::initialize() {}

// Plays the room music asynchronously and loops it until stopped.
void Audio::playMusic() {
    const auto path = asset("room_theme.wav");
    PlaySoundA(path.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_LOOP);
}

// Stops any sound that is currently playing.
void Audio::stopMusic() { PlaySoundA(nullptr, nullptr, 0); }

// Plays the coin pickup sound once without blocking the game.
void Audio::playPickup() {
    const auto path = asset("coin.wav");
    PlaySoundA(path.c_str(), nullptr, SND_FILENAME | SND_ASYNC);
}
#else
// Keeps the interface available on other platforms without playing audio.
void Audio::initialize() {}
void Audio::playMusic() {}
void Audio::stopMusic() {}
void Audio::playPickup() {}
#endif
