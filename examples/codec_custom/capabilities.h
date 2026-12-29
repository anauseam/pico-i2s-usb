#ifndef CODEC_CAPABILITIES_H
#define CODEC_CAPABILITIES_H

#define CODEC_HAL_BUS CODEC_HAL_BUS_I2C // or CODEC_HAL_BUS_NONE

// Set to 1 once driver.c handles that control.
#define CODEC_HAL_HAS_INPUT_GAIN 0
#define CODEC_HAL_HAS_VOLUME 0
#define CODEC_HAL_HAS_MUTE 0

#define CODEC_HAL_POWER_OFF_MS 0 // minimum time AVDD must stay off before re-enabling it

// True if the codec can run at rate_hz from mclk_hz, as driver.c sets it up.
#define CODEC_HAL_CLOCK_OK(mclk_hz, rate_hz) ((mclk_hz) == 256 * (rate_hz))

#endif // CODEC_CAPABILITIES_H
