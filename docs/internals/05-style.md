# Code Style & Language Rules

## 5.1 — Formatting is `clang-format`

Formatting is defined in `.clang-format` at the repo root. The relevant
settings:

- `BasedOnStyle: LLVM`
- `IndentWidth: 4`
- `TabWidth: 4`
- `UseTab: Never`
- `BreakBeforeBraces: Attach`
- `ColumnLimit: 100`
- `AllowShortIfStatementsOnASingleLine: false`
- `AllowShortFunctionsOnASingleLine: None`

All new code should conform to this style.

## 5.2 — Language standard

- C: `CMAKE_C_STANDARD 11` (set in `CMakeLists.txt`). New code should be
  valid C11.
- C++: `CMAKE_CXX_STANDARD 17` is configured for SDK compatibility, but
  this is a C project. Do not add `.cpp` files without an explicit reason.

## 5.3 — Headers

- Include guards in the form `#ifndef MODULE_H` / `#define MODULE_H` /
  `#endif // MODULE_H` (see 1.4).
- `#pragma once` is avoided.
- Keep headers minimal: declare only the public API. File-scope
  implementation details stay in `.c`.

## 5.4 — Preserve `// IWYU pragma: keep`

The pragma `// IWYU pragma: keep` is used to preserve intentionally-named
SDK headers (e.g. `pico/stdlib.h` in `main.c`, `i2s_audio.c`,
`dma_audio.c`; `tusb.h` in `usb_descriptors.c`) whose symbols are pulled
in transitively but whose explicit `#include` documents intent.

Removing these pragmas or the headers they protect should be avoided unless
the plan explicitly justifies it.

## 5.5 — Concurrency annotations

State that is written from one execution context (ISR, USB callback) and
read from another (main loop, second core) should be declared `volatile`.
Examples in the existing code:

- `buffer_a_ready`, `buffer_b_ready` in `dma_audio.c` — written in ISR,
  read in main loop.
- `overrun_count` in `dma_audio.c` — incremented in the ISR when a filled
  buffer is overwritten, read by `dma_audio_get_overrun_count` from the main
  loop diagnostic printer.
- `overflow_count` in `usb_audio.c` — incremented inside
  `usb_audio_submit_buffer` on each dropped buffer, read by
  `usb_audio_get_overflow_count` from the main loop diagnostic printer.

`volatile` is necessary but not sufficient for ordering — combine with
`__dmb()` (DMB memory barrier) for ISR/main hand-offs. See `02-audio-pipeline.md`.

## 5.6 — Comments

- Block comments explaining hardware contracts, workarounds, or
  TinyUSB quirks are part of the source code and should not be deleted as
  cleanup. They are the only documentation of why specific code paths
  exist.
- Trivial line comments restating what the code obviously does are
  discouraged.
- TODO/FIXME comments are acceptable when they reference a specific architectural limitation documented in `ARCHITECTURE.md`.

## 5.7 — Build system

`src/CMakeLists.txt` does not exist; everything is in the root
`CMakeLists.txt`. New `.c` files should be added to the `add_executable`
list, except a codec's `driver.c`, which `AUDIO_CODEC` picks. New `.pio` files should get a `pico_generate_pio_header` entry. New
SDK library dependencies go in `target_link_libraries`.

Do not introduce subdirectory `CMakeLists.txt` files without a plan that
explicitly justifies the split.

## 5.8 — Names

A module that owns a hardware block is named `<block>_<job>`: `dma_audio`, `i2s_audio`, `i2c_codec`, `usb_audio`. A module without a block names what it serves first: `audio_config`, `codec_hal`, `analog_power`. Its exported functions and macros start with the module name. The second word keeps them clear of the SDK's prefixes (`dma_`, `i2c_`, `pio_`, `gpio_`, `usb_hw`) and TinyUSB's (`tud_`, `tu_`, `tusb_`). File names fixed by a library keep their name (`tusb_config.h`). A `.pio` program sits next to its module's `.c` and starts with the module's first word. The drivers that implement one interface share one folder, `codec_drivers/`, with a folder per chip inside it: `capabilities.h` states what the chip can do, and `driver.c` implements the interface. A chip with nothing to control has no `driver.c` and uses `pin_controlled.c`. Both files use the interface's prefix, `codec_hal_`. The audio_config files are the exception: their settings and derived values are named after the setting they belong to.

## 5.9 — Static checks

`scripts/build-matrix.sh` runs clang-tidy on the project's C files in every configuration that must build, on ARM and RISC-V, with the flags of that build.

- **Version.** The script accepts only the clang-tidy version it names, because other versions have other rules. CI installs that version. To update, change `CLANG_TIDY_VERSION` in the script and fix the new findings in the same change.
- **Rules.** `.clang-tidy` turns on whole groups. A rule is off only if it works against the Pico SDK or TinyUSB, or can't pass on correct code:

| Rule that is off | Reason |
| --- | --- |
| `misc-include-cleaner` | SDK headers include each other by design. |
| `bugprone-signed-bitwise` | It flags the SDK's and TinyUSB's own types and macros. |
| `bugprone-easily-swappable-parameters` | It flags a function for having two similar parameters, even if every call is right. |
| `clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling` | It asks for `memcpy_s` and `snprintf_s`, which newlib doesn't have. |
| `readability-math-missing-parentheses` | It flags TinyUSB's macros. |
| `readability-non-const-parameter` | TinyUSB sets the callbacks' signatures. |

- **`NOLINT`** is for false alarms only. Use `NOLINTNEXTLINE(rule-name)` for one line, with the reason in the comment above it.
- **Not covered:** clang-tidy skips the C part of `src/i2s_rx_target.pio`, because it ends up in a generated header. The compiler warnings in the build matrix do cover it.
