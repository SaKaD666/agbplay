#include "agbplay_c.h"

#include "MP2KContext.hpp"
#include "Rom.hpp"
#include "Types.hpp"

#include <algorithm>
#include <cstring>
#include <memory>
#include <span>
#include <vector>

namespace {

struct AgbplayState {
    Rom rom;
    std::unique_ptr<MP2KContext> ctx;
    std::vector<sample> leftover;
    size_t leftoverPos = 0;

    float fadeGain = 1.0f;
    float fadeStep = 0.0f;
    int fadePlayer = -1;
    bool fadeOutActive = false;

    explicit AgbplayState(Rom &&r) : rom(std::move(r)) {}
};

std::unique_ptr<AgbplayState> g_state;

ResamplerType ToResamplerType(uint8_t type)
{
    switch (type) {
    case 0:
        return ResamplerType::NEAREST;
    case 1:
        return ResamplerType::LINEAR;
    case 2:
        return ResamplerType::SINC;
    case 3:
        return ResamplerType::BLEP;
    case 4:
        return ResamplerType::BLAMP;
    default:
        return ResamplerType::LINEAR;
    }
}

CGBPolyphony ToCgbPolyphony(uint8_t poly)
{
    switch (poly) {
    case 1:
        return CGBPolyphony::MONO_SMOOTH;
    case 2:
        return CGBPolyphony::POLY;
    default:
        return CGBPolyphony::MONO_STRICT;
    }
}

} // namespace

int agbplay_init(const uint8_t *rom_data, size_t rom_size, const AgbplayConfig *cfg)
{
    if (!rom_data || rom_size == 0 || !cfg)
        return -1;

    try {
        agbplay_shutdown();

        std::span<uint8_t> romSpan(const_cast<uint8_t *>(rom_data), rom_size);
        Rom rom = Rom::LoadFromBufferRef(romSpan);
        auto state = std::make_unique<AgbplayState>(std::move(rom));

        MP2KSoundMode mp2kMode{};
        mp2kMode.vol = cfg->pcm_vol ? cfg->pcm_vol : 15;
        mp2kMode.rev = cfg->reverb_level;
        mp2kMode.freq = cfg->pcm_freq ? cfg->pcm_freq : 4; /* 4 = 13379 Hz */

        AgbplaySoundMode agbMode{};
        agbMode.resamplerTypeNormal = ToResamplerType(cfg->resampler_type_normal);
        agbMode.resamplerTypeFixed = ToResamplerType(cfg->resampler_type_fixed);
        agbMode.accurateCh3Quantization = (cfg->accurate_ch3_quantization != 0);
        agbMode.accurateCh3Volume = (cfg->accurate_ch3_volume != 0);
        agbMode.emulateCgbSustainBug = (cfg->emulate_cgb_sustain_bug != 0);
        agbMode.cgbPolyphony = ToCgbPolyphony(cfg->cgb_polyphony);

        SongTableInfo songTable{};
        songTable.pos = cfg->song_table_pos;
        songTable.count = cfg->song_count;

        PlayerTableInfo playerTable(4);
        for (auto &p : playerTable)
            p.maxTracks = 16;

        state->ctx = std::make_unique<MP2KContext>(
            cfg->sample_rate ? cfg->sample_rate : 48000,
            cfg->max_loops,
            state->rom,
            mp2kMode,
            agbMode,
            songTable,
            playerTable
        );

        g_state = std::move(state);
        return 0;
    } catch (...) {
        g_state.reset();
        return -1;
    }
}

void agbplay_apply_config(const AgbplayConfig *cfg)
{
    if (!g_state || !g_state->ctx || !cfg)
        return;

    g_state->ctx->agbplaySoundMode.resamplerTypeNormal = ToResamplerType(cfg->resampler_type_normal);
    g_state->ctx->agbplaySoundMode.resamplerTypeFixed = ToResamplerType(cfg->resampler_type_fixed);
    g_state->ctx->agbplaySoundMode.accurateCh3Quantization = (cfg->accurate_ch3_quantization != 0);
    g_state->ctx->agbplaySoundMode.accurateCh3Volume = (cfg->accurate_ch3_volume != 0);
    g_state->ctx->agbplaySoundMode.emulateCgbSustainBug = (cfg->emulate_cgb_sustain_bug != 0);
    g_state->ctx->agbplaySoundMode.cgbPolyphony = ToCgbPolyphony(cfg->cgb_polyphony);
    g_state->ctx->m4aSoundModePCMFreq(cfg->pcm_freq ? cfg->pcm_freq : 4);
}

void agbplay_shutdown(void)
{
    g_state.reset();
}

void agbplay_play_song(uint16_t song_id)
{
    if (g_state && g_state->ctx) {
        g_state->fadeGain = 1.0f;
        g_state->fadeStep = 0.0f;
        g_state->fadeOutActive = false;
        g_state->ctx->m4aSongNumStart(song_id);
    }
}

void agbplay_play_song_or_change(uint16_t song_id)
{
    if (g_state && g_state->ctx) {
        g_state->fadeGain = 1.0f;
        g_state->fadeStep = 0.0f;
        g_state->fadeOutActive = false;
        g_state->ctx->m4aSongNumStartOrChange(song_id);
    }
}

void agbplay_stop_song(uint16_t song_id)
{
    if (g_state && g_state->ctx)
        g_state->ctx->m4aSongNumStop(song_id);
}

void agbplay_stop_all(void)
{
    if (g_state && g_state->ctx)
        g_state->ctx->m4aMPlayAllStop();
}

void agbplay_continue_all(void)
{
    if (g_state && g_state->ctx) {
        for (size_t i = 0; i < g_state->ctx->players.size(); i++)
            g_state->ctx->m4aMPlayContinue(static_cast<uint8_t>(i));
    }
}

void agbplay_mplay_stop(int player_idx)
{
    if (g_state && g_state->ctx && player_idx >= 0)
        g_state->ctx->m4aMPlayStop(static_cast<uint8_t>(player_idx));
}

void agbplay_mplay_continue(int player_idx)
{
    if (g_state && g_state->ctx && player_idx >= 0)
        g_state->ctx->m4aMPlayContinue(static_cast<uint8_t>(player_idx));
}

void agbplay_mplay_fadeout(int player_idx, uint16_t speed)
{
    if (!g_state || !g_state->ctx || player_idx < 0)
        return;
    if (static_cast<size_t>(player_idx) >= g_state->ctx->players.size())
        return;
    auto &player = g_state->ctx->players[static_cast<size_t>(player_idx)];
    if (speed == 0) {
        g_state->ctx->m4aMPlayStop(static_cast<uint8_t>(player_idx));
        player.fadeVol = 1.0f;
        player.fadeStep = 0.0f;
        player.fadeOutActive = false;
        return;
    }
    player.fadeStep = -1.0f / (static_cast<float>(speed) * 64.0f);
    player.fadeOutActive = true;
}

void agbplay_mplay_fadein(int player_idx, uint16_t speed)
{
    if (!g_state || !g_state->ctx || player_idx < 0)
        return;
    if (static_cast<size_t>(player_idx) >= g_state->ctx->players.size())
        return;
    auto &player = g_state->ctx->players[static_cast<size_t>(player_idx)];
    g_state->ctx->m4aMPlayContinue(static_cast<uint8_t>(player_idx));
    if (speed == 0) {
        player.fadeVol = 1.0f;
        player.fadeStep = 0.0f;
        player.fadeOutActive = false;
        return;
    }
    player.fadeVol = 0.0f;
    player.fadeStep = 1.0f / (static_cast<float>(speed) * 64.0f);
    player.fadeOutActive = false;
}

void agbplay_mplay_volume(int player_idx, uint16_t track_bits, uint16_t volume)
{
    if (!g_state || !g_state->ctx || player_idx < 0)
        return;
    if (static_cast<size_t>(player_idx) >= g_state->ctx->players.size())
        return;
    auto &tracks = g_state->ctx->players[static_cast<size_t>(player_idx)].tracks;
    uint8_t vol = static_cast<uint8_t>(std::min<uint16_t>(volume >> 1, 127));
    for (size_t i = 0; i < tracks.size() && i < 16; i++) {
        if (track_bits & (1u << i))
            tracks[i].vol = vol;
    }
}

void agbplay_mplay_tempo(int player_idx, uint16_t tempo)
{
    if (!g_state || !g_state->ctx || player_idx < 0)
        return;
    if (static_cast<size_t>(player_idx) >= g_state->ctx->players.size())
        return;
    auto &player = g_state->ctx->players[static_cast<size_t>(player_idx)];
    if (player.bpm > 0)
        player.bpm = static_cast<uint16_t>((static_cast<uint32_t>(player.bpm) * tempo) >> 8);
}

void agbplay_mplay_pitch(int player_idx, uint16_t track_bits, int16_t pitch)
{
    if (!g_state || !g_state->ctx || player_idx < 0)
        return;
    if (static_cast<size_t>(player_idx) >= g_state->ctx->players.size())
        return;
    auto &tracks = g_state->ctx->players[static_cast<size_t>(player_idx)].tracks;
    for (size_t i = 0; i < tracks.size() && i < 16; i++) {
        if (track_bits & (1u << i))
            tracks[i].pitch = pitch;
    }
}

void agbplay_mplay_panpot(int player_idx, uint16_t track_bits, int8_t pan)
{
    if (!g_state || !g_state->ctx || player_idx < 0)
        return;
    if (static_cast<size_t>(player_idx) >= g_state->ctx->players.size())
        return;
    auto &tracks = g_state->ctx->players[static_cast<size_t>(player_idx)].tracks;
    for (size_t i = 0; i < tracks.size() && i < 16; i++) {
        if (track_bits & (1u << i))
            tracks[i].pan = pan;
    }
}

void agbplay_mplay_mod_depth(int player_idx, uint16_t track_bits, uint8_t mod_depth)
{
    if (!g_state || !g_state->ctx || player_idx < 0)
        return;
    if (static_cast<size_t>(player_idx) >= g_state->ctx->players.size())
        return;
    auto &tracks = g_state->ctx->players[static_cast<size_t>(player_idx)].tracks;
    for (size_t i = 0; i < tracks.size() && i < 16; i++) {
        if (track_bits & (1u << i))
            tracks[i].mod = mod_depth;
    }
}

void agbplay_mplay_lfo_speed(int player_idx, uint16_t track_bits, uint8_t lfo_speed)
{
    if (!g_state || !g_state->ctx || player_idx < 0)
        return;
    if (static_cast<size_t>(player_idx) >= g_state->ctx->players.size())
        return;
    auto &tracks = g_state->ctx->players[static_cast<size_t>(player_idx)].tracks;
    for (size_t i = 0; i < tracks.size() && i < 16; i++) {
        if (track_bits & (1u << i))
            tracks[i].lfos = lfo_speed;
    }
}

void agbplay_sound_mode(uint32_t mode)
{
    if (g_state && g_state->ctx)
        g_state->ctx->m4aSoundMode(mode);
}

int agbplay_mplay_is_playing(int player_idx)
{
    if (g_state && g_state->ctx && player_idx >= 0)
        return g_state->ctx->m4aMPlayIsPlaying(static_cast<uint8_t>(player_idx)) ? 1 : 0;
    return 0;
}

int agbplay_is_initialized(void)
{
    return (g_state && g_state->ctx) ? 1 : 0;
}

int agbplay_process(float *out_lr, size_t frames)
{
    if (!g_state || !g_state->ctx || !out_lr)
        return -1;

    size_t written = 0;
    while (written < frames) {
        if (g_state->leftoverPos >= g_state->leftover.size()) {
            g_state->ctx->m4aSoundMain();
            g_state->leftover = g_state->ctx->masterAudioBuffer;
            g_state->leftoverPos = 0;
            if (g_state->leftover.empty())
                break;
        }

        size_t avail = g_state->leftover.size() - g_state->leftoverPos;
        size_t toCopy = std::min(avail, frames - written);
        std::memcpy(
            out_lr + written * 2,
            g_state->leftover.data() + g_state->leftoverPos,
            toCopy * sizeof(sample)
        );
        g_state->leftoverPos += toCopy;
        written += toCopy;
    }

    if (written < frames)
        std::memset(out_lr + written * 2, 0, (frames - written) * 2 * sizeof(float));

    return 0;
}
