#pragma once

// Bonus: sound effects and background music (miniaudio library, one header).
void initAudio();
void playSound(const char* name);   // plays assets/sounds/<name>.wav once
void startMusic();                  // background music, loops forever
void setMusicVolume(float volume);
void closeAudio();
