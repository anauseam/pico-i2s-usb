#include "codec_hal.h"

#if (CODEC_HAL_BUS) != CODEC_HAL_BUS_NONE || (CODEC_HAL_HAS_INPUT_GAIN) ||                         \
    (CODEC_HAL_HAS_VOLUME) || (CODEC_HAL_HAS_MUTE)
#error "This codec has a bus or a control, so its folder needs a driver.c"
#endif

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
