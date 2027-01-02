#include "analog_power.h"
#include "audio_config.h"
#include "hardware/gpio.h"
#include "pico/time.h"

void analog_power_init(uint32_t off_ms) {
#if PIN_AVDD_EN != PIN_NONE
    // A watchdog reset can leave EN high (RP2350 datasheet p. 589).
    // gpio_init clears the output latch before we enable the driver.
    gpio_init(PIN_AVDD_EN);
    gpio_set_dir(PIN_AVDD_EN, (bool)GPIO_OUT);
    sleep_ms(off_ms);
    gpio_put(PIN_AVDD_EN, true);
    sleep_us(AVDD_STARTUP_US);
#else
    (void)off_ms;
#endif
}
