#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct AgbplayConfig {
    uint32_t sample_rate;
    uint32_t song_table_pos;
    uint32_t cry_table_pos;
    uint16_t song_count;
    int8_t max_loops;
    uint8_t reverb_level;   /* 0-127, default 0 */
    uint8_t pcm_vol;        /* 0-15, default 15 */
    uint8_t pcm_freq;       /* 1-12, 0=default(4=13379Hz) */
    uint8_t resampler_type_normal; /* 0=nearest, 1=linear, 2=sinc, 3=blep, 4=blamp */
    uint8_t resampler_type_fixed;  /* 0=nearest, 1=linear, 2=sinc, 3=blep, 4=blamp */
    uint8_t accurate_ch3_quantization; /* 0 or 1 */
    uint8_t accurate_ch3_volume;       /* 0 or 1 */
    uint8_t emulate_cgb_sustain_bug;   /* 0 or 1 */
    uint8_t cgb_polyphony;             /* 0=mono_strict, 1=mono_smooth, 2=poly */
} AgbplayConfig;

/* Initialize agbplay engine from a GBA ROM buffer in memory.
 * Returns 0 on success, -1 on error. */
int agbplay_init(const uint8_t *rom_data, size_t rom_size, const AgbplayConfig *cfg);

/* Apply updated audio config live without reloading ROM. */
void agbplay_apply_config(const AgbplayConfig *cfg);

/* Free all agbplay resources. */
void agbplay_shutdown(void);

/* Playback control. */
void agbplay_play_song(uint16_t song_id);
void agbplay_play_song_or_change(uint16_t song_id);
void agbplay_stop_song(uint16_t song_id);
void agbplay_stop_all(void);
void agbplay_continue_all(void);
void agbplay_mplay_stop(int player_idx);
void agbplay_mplay_continue(int player_idx);
void agbplay_mplay_fadeout(int player_idx, uint16_t speed);
void agbplay_mplay_fadein(int player_idx, uint16_t speed);
void agbplay_mplay_volume(int player_idx, uint16_t track_bits, uint16_t volume);
void agbplay_mplay_tempo(int player_idx, uint16_t tempo);
void agbplay_mplay_pitch(int player_idx, uint16_t track_bits, int16_t pitch);
void agbplay_mplay_panpot(int player_idx, uint16_t track_bits, int8_t pan);
void agbplay_mplay_mod_depth(int player_idx, uint16_t track_bits, uint8_t mod_depth);
void agbplay_mplay_lfo_speed(int player_idx, uint16_t track_bits, uint8_t lfo_speed);
void agbplay_sound_mode(uint32_t mode);
int agbplay_mplay_is_playing(int player_idx);
int agbplay_is_initialized(void);
int agbplay_get_song_player(uint16_t song_id);

/* Pokémon cry playback (reads sample directly from ROM gCryTable). */
void agbplay_play_cry(uint16_t cry_id,
                      int8_t pan, int8_t volume, uint8_t priority,
                      uint8_t reverse, uint32_t length, uint32_t release,
                      uint32_t pitch, uint32_t chorus);
void agbplay_stop_cry(void);
int agbplay_is_cry_playing(void);

/* Generate `frames` stereo float32 samples into `out_lr` (2 * frames floats).
 * Returns 0 on success, -1 if not initialized. */
int agbplay_process(float *out_lr, size_t frames);

#ifdef __cplusplus
}
#endif
