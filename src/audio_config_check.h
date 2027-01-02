#ifndef AUDIO_CONFIG_CHECK_H
#define AUDIO_CONFIG_CHECK_H

// Checks of the settings in audio_config.h. A failed check stops the build with
// a message that names the setting to change. GCC reports every failed
// check; the first message is the cause. Don't include this file directly;
// include audio_config.h.
//
// A pin is checked only while it is in use:
//   PIN_I2S_DIN, PIN_I2S_BCLK, PIN_I2S_LRCK   always
//   PIN_MCLK                                  MCLK_SOURCE is MCLK_SOURCE_PICO
//   PIN_I2C_SDA, PIN_I2C_SCL                  the codec has an I2C bus
//   every other pin                           when set (not PIN_NONE)
//
// Keep the start of each #error message, up to the colon, on its first line:
// scripts/build-matrix.sh matches that part.
//
// Page numbers refer to the RP2350 datasheet.

#include "pico.h" // IWYU pragma: keep (chip and board facts: PICO_RP2350A, board and console pins)

// #if reads an undefined word as 0, so without this a flag set to YES would count as off.
#pragma GCC diagnostic push
#pragma GCC diagnostic error "-Wundef"

// =============================================================================
// Helpers
// =============================================================================

#define CFG_USES_MCLK (MCLK_SOURCE == MCLK_SOURCE_PICO)
#define CFG_USES_I2C ((CODEC_HAL_BUS) == CODEC_HAL_BUS_I2C)

// GPIOs of this chip: 30 on QFN-60 chips (PICO_RP2350A is 1), 48 on QFN-80
// chips. Not the SDK's NUM_BANK0_GPIOS: it is unsigned, and comparing PIN_NONE
// with it makes GCC warn even where the comparison isn't evaluated.
#if PICO_RP2350A
#define CFG_NUM_GPIOS 30
#else
#define CFG_NUM_GPIOS 48
#endif

#define CFG_PIN_VALID(pin) ((pin) >= 0 && (pin) < CFG_NUM_GPIOS)
#define CFG_PIN_SET(pin) ((pin) != PIN_NONE)
#define CFG_IS_FLAG(value) ((value) == 0 || (value) == 1)

// "& 63" keeps the shift defined for out-of-range pins, which a check below reports.
#define CFG_PIN_BIT(pin) ((pin) == PIN_NONE ? 0 : (1ULL << ((pin) & 63)))

// =============================================================================
// Every setting holds a known value
// =============================================================================
// The value names start at 1, so a misspelt name, which #if reads as 0, fails.

#if I2S_ROLE != I2S_ROLE_TARGET && I2S_ROLE != I2S_ROLE_CONTROLLER
#error "I2S_ROLE must be I2S_ROLE_TARGET or I2S_ROLE_CONTROLLER"
#endif
#if MCLK_SOURCE != MCLK_SOURCE_EXTERNAL && MCLK_SOURCE != MCLK_SOURCE_PICO
#error "MCLK_SOURCE must be MCLK_SOURCE_EXTERNAL or MCLK_SOURCE_PICO"
#endif
#if (CODEC_HAL_BUS) != CODEC_HAL_BUS_NONE && (CODEC_HAL_BUS) != CODEC_HAL_BUS_I2C
#error "capabilities.h must define CODEC_HAL_BUS as CODEC_HAL_BUS_NONE or CODEC_HAL_BUS_I2C"
#endif
#if !defined(CODEC_HAL_HAS_INPUT_GAIN) || !CFG_IS_FLAG(CODEC_HAL_HAS_INPUT_GAIN)
#error "capabilities.h must define CODEC_HAL_HAS_INPUT_GAIN as 0 or 1"
#endif
#if !defined(CODEC_HAL_HAS_VOLUME) || !CFG_IS_FLAG(CODEC_HAL_HAS_VOLUME)
#error "capabilities.h must define CODEC_HAL_HAS_VOLUME as 0 or 1"
#endif
#if !defined(CODEC_HAL_HAS_MUTE) || !CFG_IS_FLAG(CODEC_HAL_HAS_MUTE)
#error "capabilities.h must define CODEC_HAL_HAS_MUTE as 0 or 1"
#endif
#if !defined(CODEC_HAL_POWER_OFF_MS) || (CODEC_HAL_POWER_OFF_MS) < 0
#error "capabilities.h must define CODEC_HAL_POWER_OFF_MS as 0 or more"
#endif
#ifndef CODEC_HAL_CLOCK_OK
#error "capabilities.h must define CODEC_HAL_CLOCK_OK(mclk_hz, rate_hz)"
#define CODEC_HAL_CLOCK_OK(mclk_hz, rate_hz) 1 // the clock check below still has to parse
#endif
#if AVDD_STARTUP_US < 0
#error "AVDD_STARTUP_US must be 0 or more"
#endif

#define CFG_ALL_RATES (AUDIO_RATE_44100 | AUDIO_RATE_48000 | AUDIO_RATE_96000)
#if (AUDIO_RATES) == 0 || ((AUDIO_RATES) & ~CFG_ALL_RATES)
#error "AUDIO_RATES must list at least one AUDIO_RATE_* value, and nothing else"
#endif

#if AUDIO_CHANNELS != 1 && AUDIO_CHANNELS != 2
#error "AUDIO_CHANNELS must be 1 or 2"
#endif
#if AUDIO_BUFFER_FRAMES < 1
#error "AUDIO_BUFFER_FRAMES must be at least 1"
#endif
#if !CFG_IS_FLAG(MUTE_BUTTON_ACTIVE_LOW)
#error "MUTE_BUTTON_ACTIVE_LOW must be 0 or 1"
#endif
#if !CFG_IS_FLAG(MUTE_LED_ACTIVE_LOW)
#error "MUTE_LED_ACTIVE_LOW must be 0 or 1"
#endif
#if !CFG_IS_FLAG(MUTE_SWITCH_ACTIVE_LOW)
#error "MUTE_SWITCH_ACTIVE_LOW must be 0 or 1"
#endif
#if !CFG_IS_FLAG(MUTE_SWITCH_CUTS_AUDIO)
#error "MUTE_SWITCH_CUTS_AUDIO must be 0 or 1"
#endif
#if !CFG_IS_FLAG(USB_SUSPEND_POWER_DOWN)
#error "USB_SUSPEND_POWER_DOWN must be 0 or 1"
#endif
#if !CFG_IS_FLAG(AUDIO_DEBUG_LOGGING)
#error "AUDIO_DEBUG_LOGGING must be 0 or 1"
#endif

// =============================================================================
// Each in-use pin can do its job
// =============================================================================

// The PIO's pin window. This also rejects PIN_NONE, which the pin list below skips.
#define CFG_CHECK_PIO_PIN(pin)                                                                     \
    _Static_assert((pin) >= 0 && (pin) <= 31, #pin " must be GPIO 0 to 31")
CFG_CHECK_PIO_PIN(PIN_I2S_DIN);
CFG_CHECK_PIO_PIN(PIN_I2S_BCLK);
CFG_CHECK_PIO_PIN(PIN_I2S_LRCK);

// Clock-output pins: pp. 18-19.
#if CFG_USES_MCLK && CFG_PIN_SET(PIN_MCLK) && PIN_MCLK != 13 && PIN_MCLK != 15 &&                  \
    PIN_MCLK != 21 && PIN_MCLK != 23 && PIN_MCLK != 24 && PIN_MCLK != 25
#error "PIN_MCLK must be a clock-output pin: GPIO 13, 15, 21, 23, 24 or 25"
#endif

// SDA pins are GPIO 0, 4, 8, ... (block I2C0) and 2, 6, 10, ... (block I2C1). Each
// block's SCL pins are its SDA pins + 1, and SCL may be any SCL pin of SDA's block
// (pp. 18, 589).
#if CFG_USES_I2C && CFG_PIN_SET(PIN_I2C_SDA) && PIN_I2C_SDA % 4 != 0 && PIN_I2C_SDA % 4 != 2
#error "PIN_I2C_SDA must be an I2C SDA pin (GPIO number % 4 is 0 or 2)"
#endif
#if CFG_USES_I2C && CFG_PIN_SET(PIN_I2C_SDA) && CFG_PIN_SET(PIN_I2C_SCL) &&                        \
    PIN_I2C_SCL % 4 != PIN_I2C_SDA % 4 + 1
#error "PIN_I2C_SCL must be an SCL pin of the same I2C block as PIN_I2C_SDA"
#endif

// The package decides the ADC pins: GPIO 26-29 on QFN-60 chips (PICO_RP2350A is 1),
// GPIO 40-47 on QFN-80 chips (p. 1067).
#if PICO_RP2350A && CFG_PIN_SET(PIN_POT) && (PIN_POT < 26 || PIN_POT > 29)
#error "PIN_POT must be an ADC pin: GPIO 26 to 29"
#endif
#if !PICO_RP2350A && CFG_PIN_SET(PIN_POT) && (PIN_POT < 40 || PIN_POT > 47)
#error "PIN_POT must be an ADC pin: GPIO 40 to 47"
#endif

// =============================================================================
// No pin clashes with the board, the debug console or another pin
// =============================================================================

// The board header that PICO_BOARD selects names the GPIOs the board itself uses
// (pico2.h: SMPS mode 23, VBUS sense 24, VSYS sense 29, LED 25); a bare-chip board
// header names none. The board's LED is allowed for PIN_MUTE_LED.
#ifdef PICO_SMPS_MODE_PIN
#define CFG_BOARD_SMPS_BIT CFG_PIN_BIT(PICO_SMPS_MODE_PIN)
#else
#define CFG_BOARD_SMPS_BIT 0
#endif
#ifdef PICO_VBUS_PIN
#define CFG_BOARD_VBUS_BIT CFG_PIN_BIT(PICO_VBUS_PIN)
#else
#define CFG_BOARD_VBUS_BIT 0
#endif
#ifdef PICO_VSYS_PIN
#define CFG_BOARD_VSYS_BIT CFG_PIN_BIT(PICO_VSYS_PIN)
#else
#define CFG_BOARD_VSYS_BIT 0
#endif
#ifdef PICO_DEFAULT_LED_PIN
#define CFG_BOARD_LED_BIT CFG_PIN_BIT(PICO_DEFAULT_LED_PIN)
#else
#define CFG_BOARD_LED_BIT 0
#endif
#define CFG_BOARD_MASK (CFG_BOARD_SMPS_BIT | CFG_BOARD_VBUS_BIT | CFG_BOARD_VSYS_BIT)
#define CFG_BOARD_MASK_WITH_LED (CFG_BOARD_MASK | CFG_BOARD_LED_BIT)

// The debug console's pins count while the console is on (pico_enable_stdio_uart in
// CMakeLists.txt). They come from the board header unless the build moves them with
// PICO_DEFAULT_UART_TX_PIN / _RX_PIN.
#if defined(LIB_PICO_STDIO_UART) && LIB_PICO_STDIO_UART && defined(PICO_DEFAULT_UART_TX_PIN)
#define CFG_CONSOLE_TX_BIT CFG_PIN_BIT(PICO_DEFAULT_UART_TX_PIN)
#else
#define CFG_CONSOLE_TX_BIT 0
#endif
#if defined(LIB_PICO_STDIO_UART) && LIB_PICO_STDIO_UART && defined(PICO_DEFAULT_UART_RX_PIN)
#define CFG_CONSOLE_RX_BIT CFG_PIN_BIT(PICO_DEFAULT_UART_RX_PIN)
#else
#define CFG_CONSOLE_RX_BIT 0
#endif
#define CFG_CONSOLE_MASK (CFG_CONSOLE_TX_BIT | CFG_CONSOLE_RX_BIT)

// Every PIN_* setting: when it is in use, its name, and the board GPIOs it can't take.
#define CFG_PINS(X, arg)                                                                           \
    X(arg, 1, PIN_I2S_DIN, CFG_BOARD_MASK_WITH_LED)                                                \
    X(arg, 1, PIN_I2S_BCLK, CFG_BOARD_MASK_WITH_LED)                                               \
    X(arg, 1, PIN_I2S_LRCK, CFG_BOARD_MASK_WITH_LED)                                               \
    X(arg, CFG_USES_MCLK, PIN_MCLK, CFG_BOARD_MASK_WITH_LED)                                       \
    X(arg, CFG_USES_I2C, PIN_I2C_SDA, CFG_BOARD_MASK_WITH_LED)                                     \
    X(arg, CFG_USES_I2C, PIN_I2C_SCL, CFG_BOARD_MASK_WITH_LED)                                     \
    X(arg, 1, PIN_POT, CFG_BOARD_MASK_WITH_LED)                                                    \
    X(arg, 1, PIN_MUTE_BUTTON, CFG_BOARD_MASK_WITH_LED)                                            \
    X(arg, 1, PIN_MUTE_LED, CFG_BOARD_MASK)                                                        \
    X(arg, 1, PIN_MUTE_SWITCH, CFG_BOARD_MASK_WITH_LED)                                            \
    X(arg, 1, PIN_AVDD_EN, CFG_BOARD_MASK_WITH_LED)

// Checking one pin needs the whole list again, to count the pins on its GPIO. The preprocessor
// doesn't expand a macro inside its own expansion, so CFG_EMPTY() holds the inner list back
// until CFG_EVAL scans the result once more.
#define CFG_EMPTY()
#define CFG_EVAL(...) __VA_ARGS__
#define CFG_PINS_AGAIN() CFG_PINS
// Parentheses around this term would turn the sum in CFG_USERS_OF into a call: 0(...).
// NOLINTNEXTLINE(bugprone-macro-parentheses)
#define CFG_COUNT_PIN(gpio, used, pin, board) +((used) && (pin) == (gpio))
#define CFG_USERS_OF(gpio) (0 CFG_PINS_AGAIN CFG_EMPTY()()(CFG_COUNT_PIN, gpio))

#define CFG_CHECK_PIN(arg, used, pin, board)                                                       \
    _Static_assert(!(used) || !CFG_PIN_SET(pin) || CFG_PIN_VALID(pin),                             \
                   #pin " must be a GPIO number of this chip");                                    \
    _Static_assert(!(used) || !(CFG_PIN_BIT(pin) & (board)),                                       \
                   #pin " is on a GPIO the board itself uses (see the board header)");             \
    _Static_assert(!(used) || !(CFG_PIN_BIT(pin) & CFG_CONSOLE_MASK),                              \
                   #pin " is on the debug console UART pins");                                     \
    _Static_assert(!(used) || !CFG_PIN_SET(pin) || CFG_USERS_OF(pin) == 1,                         \
                   #pin " uses the same GPIO as another pin setting");
CFG_EVAL(CFG_PINS(CFG_CHECK_PIN, 0))

// =============================================================================
// Settings that conflict
// =============================================================================
// The USB FIFO check is in tusb_config.h, which defines the FIFO size.

#if (CODEC_HAL_BUS) == CODEC_HAL_BUS_NONE && I2S_ROLE == I2S_ROLE_TARGET && AUDIO_RATE_COUNT != 1
#error "A pin-strapped ADC that drives BCLK and LRCK runs at one rate: set one rate in AUDIO_RATES"
#endif

#if MCLK_SOURCE == MCLK_SOURCE_EXTERNAL && MCLK_EXTERNAL_HZ <= 0
#error "MCLK_SOURCE_EXTERNAL needs MCLK_EXTERNAL_HZ"
#endif
#define CFG_RATE_BAD(flag, hz) (((AUDIO_RATES) & (flag)) && !(CODEC_HAL_CLOCK_OK(MCLK_HZ, hz)))
#if CFG_USES_MCLK && CFG_RATE_BAD(AUDIO_RATE_44100, 44100)
#error "AUDIO_RATE_44100 needs MCLK_SOURCE_EXTERNAL: 11.2896 MHz can't be " \
       "divided from the 12 MHz crystal"
#elif MCLK_HZ > 0 &&                                                                               \
    (CFG_RATE_BAD(AUDIO_RATE_44100, 44100) || CFG_RATE_BAD(AUDIO_RATE_48000, 48000) ||             \
     CFG_RATE_BAD(AUDIO_RATE_96000, 96000))
#error "The codec can't run at AUDIO_RATES from this MCLK frequency (see its capabilities.h)"
#endif

#if I2S_ROLE == I2S_ROLE_CONTROLLER && MCLK_SOURCE == MCLK_SOURCE_EXTERNAL
#error "With I2S_ROLE_CONTROLLER, MCLK_SOURCE can't be MCLK_SOURCE_EXTERNAL: an external " \
       "oscillator and the Pico's crystal are asynchronous, and the ADC needs MCLK and " \
       "LRCK synchronous"
#endif

#if CFG_USES_MCLK && !CFG_PIN_SET(PIN_MCLK)
#error "MCLK_SOURCE_PICO needs PIN_MCLK"
#endif
#if CFG_USES_I2C && (!CFG_PIN_SET(PIN_I2C_SDA) || !CFG_PIN_SET(PIN_I2C_SCL))
#error "This codec needs PIN_I2C_SDA and PIN_I2C_SCL"
#endif

#if AUDIO_BUFFER_FRAMES * 1000 < AUDIO_RATE_MAX
#error "AUDIO_BUFFER_FRAMES is too small: a buffer must hold at least 1 ms of audio"
#endif

// =============================================================================
// Settings whose feature is not implemented yet
// =============================================================================

#if AUDIO_CHANNELS == 1
#error "AUDIO_CHANNELS 1 (mono) is not implemented yet"
#endif
#if AUDIO_RATE_COUNT > 1
#error "AUDIO_RATES with more than one rate is not implemented yet"
#endif
#if I2S_ROLE == I2S_ROLE_CONTROLLER
#error "I2S_ROLE_CONTROLLER is not implemented yet"
#endif
#if CFG_PIN_SET(PIN_POT)
#error "PIN_POT is set, but the volume pot is not implemented yet"
#endif
#if CFG_PIN_SET(PIN_MUTE_BUTTON)
#error "PIN_MUTE_BUTTON is set, but the mute button is not implemented yet"
#endif
#if CFG_PIN_SET(PIN_MUTE_LED)
#error "PIN_MUTE_LED is set, but the mute LED is not implemented yet"
#endif
#if CFG_PIN_SET(PIN_MUTE_SWITCH)
#error "PIN_MUTE_SWITCH is set, but the mute switch is not implemented yet"
#endif
#if USB_SUSPEND_POWER_DOWN
#error "USB_SUSPEND_POWER_DOWN is not implemented yet"
#endif

#pragma GCC diagnostic pop

#endif // AUDIO_CONFIG_CHECK_H
