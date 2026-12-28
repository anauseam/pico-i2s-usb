#ifndef CODEC_DRIVERS_PIN_CONTROLLED_H
#define CODEC_DRIVERS_PIN_CONTROLLED_H

// Wiring fixes the ADC settings. This driver assumes no minimum AVDD off-time.
#define CODEC_HAL_HAS_INPUT_GAIN 0
#define CODEC_HAL_HAS_VOLUME 0
#define CODEC_HAL_HAS_MUTE 0
#define CODEC_HAL_POWER_OFF_MS 0

#endif // CODEC_DRIVERS_PIN_CONTROLLED_H
