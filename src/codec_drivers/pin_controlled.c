#include "codec_hal.h"

#if CODEC == CODEC_PIN_CONTROLLED

bool codec_hal_init(const codec_hal_eq_profile_t *eq) {
    (void)eq;
    return true;
}

void codec_hal_set_gain(int16_t input_gain_db256, int16_t volume_db256) {
    (void)input_gain_db256;
    (void)volume_db256;
}

void codec_hal_set_mute(bool mute) {
    (void)mute;
}

bool codec_hal_task(void) {
    return false;
}

bool codec_hal_sleep(void) {
    return true;
}

bool codec_hal_wake(void) {
    return true;
}

#endif
