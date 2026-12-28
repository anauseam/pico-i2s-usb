#include "codec_hal.h"
#include "hardware/i2c.h" // IWYU pragma: keep

// At boot, configure the codec before USB starts. NULL selects flat EQ.
// Return false if the codec doesn't answer.
bool codec_hal_init(const codec_hal_eq_profile_t *eq) {
    (void)eq;
    return true;
}

// Store the latest knob gain and host attenuation in 1/256 dB, even after a failed init.
// INT16_MIN for volume means silence. Leave register writes to codec_hal_task().
void codec_hal_set_gain(int16_t input_gain_db256, int16_t volume_db256) {
    (void)input_gain_db256;
    (void)volume_db256;
}

// Store the mute target without losing the levels to restore on unmute.
void codec_hal_set_mute(bool mute) {
    (void)mute;
}

// After a successful init, make at most one timed write per call. Return true if more
// work remains. After three consecutive failures, wait for another setter call.
bool codec_hal_task(void) {
    return false;
}

// Sleep only with the stream stopped. Preserve register settings.
bool codec_hal_sleep(void) {
    return true;
}

// May block until the codec is ready, before streaming resumes.
bool codec_hal_wake(void) {
    return true;
}
