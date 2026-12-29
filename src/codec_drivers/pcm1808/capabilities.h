#ifndef CODEC_CAPABILITIES_H
#define CODEC_CAPABILITIES_H

#define CODEC_HAL_BUS CODEC_HAL_BUS_NONE
#define CODEC_HAL_HAS_INPUT_GAIN 0
#define CODEC_HAL_HAS_VOLUME 0
#define CODEC_HAL_HAS_MUTE 0
#define CODEC_HAL_POWER_OFF_MS 0 // the datasheet gives no minimum off-time

// MCLK is 256, 384 or 512 times the sample rate (SLES177B p. 14).
#define CODEC_HAL_CLOCK_OK(mclk_hz, rate_hz)                                                       \
    ((mclk_hz) == 256 * (rate_hz) || (mclk_hz) == 384 * (rate_hz) || (mclk_hz) == 512 * (rate_hz))

#endif // CODEC_CAPABILITIES_H
