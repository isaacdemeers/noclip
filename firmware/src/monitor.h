/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
/* Local output only. Leave the USB recording and stored patches unchanged. */
enum { MON_SYNTH, MON_USB, MON_COUNT };
static volatile uint8_t monitor_pct[MON_COUNT] = {100, 100};
/* Source selection affects only the monitor gains, never the saved levels. */
enum { MON_BOTH = MON_COUNT };
static volatile uint8_t monitor_source = MON_SYNTH;
static inline int monitor_enabled(unsigned channel)
{
    uint8_t source = monitor_source;
    return source == MON_BOTH || source == channel;
}
static volatile uint8_t monitor_open;
/* A navigation press already consumed by the mixer cannot also start a layer. */
static volatile uint32_t monitor_consumed;
static inline int32_t monitor_target(unsigned channel)
{
    if (!monitor_enabled(channel)) return 0;
    return (monitor_pct[channel] * 4096 + 50) / 100;
}
static inline int32_t monitor_ramp(int32_t gain, int32_t target)
{
    int32_t d = target - gain;
    return gain + (d > 32 ? 32 : d < -32 ? -32 : d);
}
static void monitor_synth(int32_t *out, uint32_t frames)
{
    static int32_t gain = 4096;
    int32_t target = monitor_target(MON_SYNTH);
    if (gain == 4096 && target == 4096)
        return;
    for (uint32_t i = 0; i < frames; i++) {
        gain = monitor_ramp(gain, target);
        out[2*i] = out[2*i] * gain >> 12;
        out[2*i+1] = out[2*i+1] * gain >> 12;
    }
}
