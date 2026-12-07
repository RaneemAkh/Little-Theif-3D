// Declares the audio interface used by the game for music and sound effects.
#pragma once

class Audio {
public:
    static void initialize();
    static void playMusic();
    static void stopMusic();
    static void playPickup();
};
