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
    default:
        return ResamplerType::LINEAR;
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

        AgbplaySoundMode agbMode{};
        agbMode.resamplerTypeFixed = ToResamplerType(cfg->resampler_type);

        SongTableInfo songTable{};
        songTable.pos = cfg->song_table_pos;
        songTable.count = cfg->song_count;

        PlayerTableInfo playerTable{};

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

void agbplay_shutdown(void)
{
    g_state.reset();
}

void agbplay_play_song(uint16_t song_id)
{
    if (g_state && g_state->ctx)
        g_state->ctx->m4aSongNumStart(song_id);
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
