#ifndef CODEC_HAL_H
#define CODEC_HAL_H

#include "audio_config.h"
#include <stdbool.h>
#include <stdint.h>

// Implemented by the driver.c in the codec's folder, or by pin_controlled.c for a codec with
// nothing to control. The folder's capabilities.h states what the codec can do.
//
// The codec must send standard I2S: 64 BCLK per frame in two 32-bit slots, left while LRCK
// is low, each sample MSB first from one BCLK after LRCK changes, in the slot's top 24 bits.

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
