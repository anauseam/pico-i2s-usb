#ifndef CODEC_HAL_H
#define CODEC_HAL_H

#include "audio_config.h"
#include <stdbool.h>
#include <stdint.h>

#if CODEC == CODEC_PIN_CONTROLLED
#include "codec_drivers/pin_controlled.h"
#elif CODEC == CODEC_CUSTOM
#define CODEC_HAL_HAS_INPUT_GAIN CODEC_CUSTOM_HAS_INPUT_GAIN
#define CODEC_HAL_HAS_VOLUME CODEC_CUSTOM_HAS_VOLUME
#define CODEC_HAL_HAS_MUTE CODEC_CUSTOM_HAS_MUTE
#define CODEC_HAL_POWER_OFF_MS CODEC_CUSTOM_POWER_OFF_MS
#else
// audio_config_check.h already rejected CODEC. Avoid a second, unrelated error in main.c.
#define CODEC_HAL_POWER_OFF_MS 0
#endif

typedef struct codec_hal_eq_profile codec_hal_eq_profile_t;

// Boot only, may block. Pass NULL for flat EQ. False if the codec didn't answer.
bool codec_hal_init(const codec_hal_eq_profile_t *eq);

// Setters only store targets. Unmuting restores the latest levels.
// UAC2 units are 1/256 dB. INT16_MIN for volume means silence.
void codec_hal_set_gain(int16_t input_gain_db256, int16_t volume_db256);
void codec_hal_set_mute(bool mute);

// At most one register write per call. True while writes remain.
bool codec_hal_task(void);

// Both may block and require a stopped stream. Sleep preserves register settings.
bool codec_hal_sleep(void);
bool codec_hal_wake(void);

#endif // CODEC_HAL_H
