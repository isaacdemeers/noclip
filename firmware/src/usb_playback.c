/* SPDX-License-Identifier: GPL-3.0-only
 * USB host -> headphone monitor. TIMER5 produces stereo PCM frames, ALNK consumes
 * them. Interface and rate changes run only outside the audio ISR. */
#include "monitor.h"
#define PLAY_N 1024u
#define PLAY_TARGET (PLAY_N / 2u)
_Static_assert((PLAY_N & (PLAY_N - 1u)) == 0, "power-of-two playback ring");
_Static_assert(HALF_FRAMES * 110u / 100u + 3u <= PLAY_TARGET, "enough PCM for one render");
static uint32_t play_ring[PLAY_N];
static volatile uint32_t play_w, play_r;
static volatile uint8_t play_alt, play_48, play_running;
static uint32_t play_phase, play_step, play_seen;
static int32_t play_gain;

/* UAC1 master controls for the host playback path only. Volume is signed
 * 1/256 dB on the wire, -64..0 dB in 1 dB steps. */
#define PLAY_MIN_DB (-64 * 256)
static int16_t play_db;
static volatile uint8_t play_mute;
static volatile uint32_t play_level = 32768u;

static void play_volume(int16_t value)
{
    int32_t db = value > 0 ? 0 : value < PLAY_MIN_DB ? PLAY_MIN_DB : value;
    uint32_t steps = (uint32_t)(128 - db) >> 8, level = 32768u;
    play_db = -(int32_t)steps * 256;
    /* 10^(-1/20) in Q16, evaluated only on a control change. */
    while (steps--)
        level = (level * 58409u + 32768u) >> 16;
    play_level = level;
}

static int16_t play_control(uint8_t selector, uint8_t request)
{
    if (selector == 1)
        return play_mute;
    if (request == 0x82) return PLAY_MIN_DB;
    if (request == 0x83) return 0;
    if (request == 0x84) return 256;
    return play_db;
}

static void play_reset(uint8_t alt)
{
    play_alt = alt;
    play_seen = play_w = play_r = play_phase = play_running = play_gain = 0;
}

static void play_packet(const uint32_t *pcm, uint32_t bytes)
{
    uint32_t i, n = bytes / 4u, w = play_w;
    if ((bytes & 3u) || bytes > UAC_MAXP || w - play_r > PLAY_N - n)
        return;
    for (i = 0; i < n; i++)
        play_ring[(w + i) & (PLAY_N - 1u)] = pcm[i];
    RING_PUBLISH();
    play_w = w + n;
}

/* Once per 256-frame render. Track the independent I2S and USB clocks by
 * gently varying the interpolation step around the nominal ratio (Q16). */
static void play_start(void)
{
    uint32_t w = play_w, fill = w - play_r;
    /* Discard a partial tail after a silent USB interval, even if the host
     * never deselects alt 1. Never discard packets arriving after the snapshot. */
    if (!play_alt || w == play_seen) {
        play_r = w;
        fill = 0;
    }
    play_seen = w;
    if (fill < (play_running ? (HALF_FRAMES * 110u / 100u + 3u) : PLAY_TARGET)) {
        play_running = 0;
        play_gain = 0;
        play_phase = 0;
        return;
    }
    play_running = 1;
    play_step = (play_48 ? 71332 : 65536) + ((int32_t)fill - (int32_t)PLAY_TARGET) / 2;
}

/* Consume once per audio block, at most HALF_FRAMES between play_start calls.
 * Returns zero when idle (dst untouched). Otherwise dst contains interleaved
 * signed Q15 stereo at the synth clock, before volume, mute and MASTER. */
static int play_read(int32_t *dst, uint32_t n)
{
    uint32_t i, r = play_r;
    if (!play_running)
        return 0;
    for (i = 0; i < n; i++) {
        uint32_t a = play_ring[r & (PLAY_N - 1u)], b = play_ring[(r + 1u) & (PLAY_N - 1u)];
        int32_t f = (int32_t)(play_phase >> 1);
        for (uint32_t ch = 0; ch < 2; ch++) {
            int32_t x = (int16_t)(a >> (16 * ch)), y = (int16_t)(b >> (16 * ch));
            *dst++ = x + (((y - x) * f) >> 15);
        }
        play_phase += play_step;
        r += play_phase >> 16;
        play_phase &= 65535u;
    }
    RING_PUBLISH();
    play_r = r;
    return 1;
}

static void play_mix(int32_t *out, const int32_t *pcm, uint32_t n, uint32_t master)
{
    uint32_t level = play_mute ? 0 : play_level;
    int32_t target = (int32_t)((master * level + 16384u) >> 15);
    target = (target * monitor_target(MON_USB) + 2048) >> 12;
    for (uint32_t i = 0; i < n; i++) {
        play_gain = monitor_ramp(play_gain, target);
        for (uint32_t ch = 0; ch < 2; ch++) {
            int32_t sum = *out + ((*pcm++ * play_gain) >> 12);
            *out++ = sum > 32767 ? 32767 : sum < -32768 ? -32768 : sum;
        }
    }
}
