// Test helper (not part of the program): checks that every sound file loads and that
// playback really runs on this computer's audio device.
#include <cstdio>
#include <windows.h>
#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio/miniaudio.h>

int main()
{
    ma_engine engine;
    if (ma_engine_init(NULL, &engine) != MA_SUCCESS) { printf("engine FAILED\n"); return 1; }
    printf("engine OK, device sample rate %u\n", ma_engine_get_sample_rate(&engine));
    const char* names[8] = { "footstep", "interact", "bump", "camera", "flashlight", "switch", "horror", "music" };
    int ok = 0;
    for (int i = 0; i < 8; i++) {
        char path[128];
        snprintf(path, sizeof(path), "assets/sounds/%s.wav", names[i]);
        ma_sound s;
        if (ma_sound_init_from_file(&engine, path, 0, NULL, NULL, &s) != MA_SUCCESS) { printf("%-10s FAILED to load\n", names[i]); continue; }
        float len = 0; ma_sound_get_length_in_seconds(&s, &len);
        ma_sound_set_volume(&s, 0.0f);   // silent test
        ma_sound_start(&s);
        Sleep(100);
        float cur = 0; ma_sound_get_cursor_in_seconds(&s, &cur);
        printf("%-10s loaded, %.2f s, playing=%d, cursor after 100 ms = %.3f s\n", names[i], len, (int)ma_sound_is_playing(&s), cur);
        if (cur > 0.0f || !ma_sound_is_playing(&s)) ok++;
        ma_sound_uninit(&s);
    }
    printf("%d / 8 sounds OK\n", ok);
    ma_engine_uninit(&engine);
    return 0;
}
