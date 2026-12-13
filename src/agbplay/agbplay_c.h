#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct AgbplayConfig {
    uint32_t sample_rate;
    uint32_t song_table_pos;
    uint16_t song_count;
    int8_t max_loops;
    uint8_t reverb_level;   /* 0-127, default 0 */
    uint8_t pcm_vol;        /* 0-15, default 15 */
    uint8_t resampler_type; /* 0=nearest, 1=linear, 2=sinc, 3=blep */
} AgbplayConfig;

/* Initialize agbplay engine from a GBA ROM buffer in memory.
 * Returns 0 on success, -1 on error. */
int agbplay_init(const uint8_t *rom_data, size_t rom_size, const AgbplayConfig *cfg);

/* Free all agbplay resources. */
void agbplay_shutdown(void);

/* Playback control. */
void agbplay_play_song(uint16_t song_id);
void agbplay_stop_song(uint16_t song_id);
void agbplay_stop_all(void);

/* Generate `frames` stereo float32 samples into `out_lr` (2 * frames floats).
 * Returns 0 on success, -1 if not initialized. */
int agbplay_process(float *out_lr, size_t frames);

#ifdef __cplusplus
}
#endif
