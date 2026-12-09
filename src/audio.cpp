#include "audio.h"
#include <iostream>
#include <string>

#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio/miniaudio.h>

static ma_engine engine;
static ma_sound music;
static bool audioReady = false;
static bool musicReady = false;

void initAudio()
{
    if (ma_engine_init(NULL, &engine) != MA_SUCCESS) {
        std::cout << "Could not start audio (the game still runs without sound)" << std::endl;
        return;
    }
    audioReady = true;
}

void playSound(const char* name)
{
    if (!audioReady) return;
    std::string path = std::string("assets/sounds/") + name + ".wav";
    ma_engine_play_sound(&engine, path.c_str(), NULL);   // several sounds can play at the same time
}

void startMusic()
{
    if (!audioReady) return;
    if (ma_sound_init_from_file(&engine, "assets/sounds/music.wav", 0, NULL, NULL, &music) != MA_SUCCESS) {
        std::cout << "Could not load the music" << std::endl;
        return;
    }
    musicReady = true;
    ma_sound_set_looping(&music, MA_TRUE);
    ma_sound_start(&music);
}

void setMusicVolume(float volume)
{
    if (musicReady) ma_sound_set_volume(&music, volume);
}

void closeAudio()
{
    if (musicReady) ma_sound_uninit(&music);
    if (audioReady) ma_engine_uninit(&engine);
}
