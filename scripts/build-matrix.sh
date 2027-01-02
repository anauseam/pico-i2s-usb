#!/usr/bin/env bash
# Build matrix for pico-i2s-usb: builds every supported configuration, and checks
# that each config check stops a bad configuration with its message. A
# configuration is a set of src/audio_config.h settings passed through CMake's
# AUDIO_CONFIG_DEFINES, and a codec passed through AUDIO_CODEC; the source tree is
# never edited.
#
# Usage: scripts/build-matrix.sh            run every case
#        scripts/build-matrix.sh NAME ...   run only the named cases
#        scripts/build-matrix.sh --list     list the cases
#        scripts/build-matrix.sh --no-tidy [NAME ...]
#                                           leave out clang-tidy
#
# A compiler warning in the project's own code fails a case that must build. clang-tidy
# checks the same code with the rules in .clang-tidy and adds what it finds to the note.
#
# Each case gets a fresh build folder, build/matrix/NAME, and a log,
# build/matrix/NAME.log. The exit status is 1 if any case doesn't match its
# expectation.

set -u

ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
OUT="$ROOT/build/matrix"
JOBS=$(nproc 2>/dev/null || echo 4)

# --- The cases ----------------------------------------------------------------
# build_case NAME PLATFORM SETTINGS [TEXT]
# fail_case  NAME PLATFORM SETTINGS EXPECTED-MESSAGE [MESSAGE-THAT-MUST-NOT-APPEAR]
# These change the preceding case:
#   codec PATH            use this AUDIO_CODEC
#   codec_copy SED [FILE] use a copy of examples/codec_custom changed by SED, without FILE.
#                         Each edit in SED, separated by ';', must change something.
#   board NAME            use this PICO_BOARD
# SETTINGS are NAME=VALUE pairs separated by ';'. TEXT must appear in the built
# firmware (pico-i2s-usb.elf), or, starting with '!', must not: it proves that
# an #if around that code chose the right branch.

NAMES=() PLATFORMS=() SETTINGS=() EXPECTED=() FORBIDDEN=() TEXT=()
CODEC=() CODEC_SED=() CODEC_DROP=() BOARD=()
build_case() { NAMES+=("$1") PLATFORMS+=("$2") SETTINGS+=("$3") EXPECTED+=("") FORBIDDEN+=("") TEXT+=("${4:-}"); }
fail_case() { NAMES+=("$1") PLATFORMS+=("$2") SETTINGS+=("$3") EXPECTED+=("$4") FORBIDDEN+=("${5:-}") TEXT+=(""); }
codec() { CODEC[${#NAMES[@]}-1]="$1"; }
codec_copy() { CODEC_SED[${#NAMES[@]}-1]="$1" CODEC_DROP[${#NAMES[@]}-1]="${2:-}"; }
board() { BOARD[${#NAMES[@]}-1]="$1"; }

CUSTOM="$ROOT/examples/codec_custom"
I2C="PIN_I2C_SDA=16;PIN_I2C_SCL=17"
MCLK_24M="MCLK_SOURCE=MCLK_SOURCE_EXTERNAL;MCLK_EXTERNAL_HZ=24576000"
MCLK_12M="MCLK_SOURCE=MCLK_SOURCE_EXTERNAL;MCLK_EXTERNAL_HZ=12288000"
MCLK_11M="MCLK_SOURCE=MCLK_SOURCE_EXTERNAL;MCLK_EXTERNAL_HZ=11289600"
BAD_CLOCK="The codec can't run at AUDIO_RATES from this MCLK frequency"
ONE_RATE="A pin-strapped ADC that drives BCLK and LRCK runs at one rate"

# Configurations that must build.
build_case default rp2350 "" "Generating MCLK"
build_case default-riscv rp2350-riscv ""
build_case avdd-en rp2350 "PIN_AVDD_EN=3"
build_case custom rp2350 "$I2C"
codec "$CUSTOM"
build_case custom-controls rp2350 "$I2C"
codec_copy "s/\\(HAS_[A-Z_]*\\) 0/\\1 1/"
build_case custom-no-bus rp2350 ""
codec_copy "s/CODEC_HAL_BUS_I2C/CODEC_HAL_BUS_NONE/"
# Facts that depend on a setting, written without parentheses.
build_case custom-optional-bus rp2350 "$I2C;PIN_AVDD_EN=3"
codec_copy "s/BUS CODEC_HAL_BUS_I2C/BUS PIN_I2C_SDA != PIN_NONE ? CODEC_HAL_BUS_I2C : CODEC_HAL_BUS_NONE/;s/OFF_MS 0/OFF_MS PIN_AVDD_EN != PIN_NONE ? 100 : 0/"
build_case debug rp2350 "AUDIO_DEBUG_LOGGING=1" "[Audio Data]"
build_case mclk-external rp2350 "$MCLK_12M" "!Generating MCLK"
build_case mclk-384fs rp2350 "MCLK_SOURCE=MCLK_SOURCE_EXTERNAL;MCLK_EXTERNAL_HZ=18432000"
build_case mclk-512fs rp2350 "$MCLK_24M"
build_case rate-96k rp2350 "$MCLK_24M;AUDIO_RATES=AUDIO_RATE_96000"
build_case rate-44k1 rp2350 "$MCLK_11M;AUDIO_RATES=AUDIO_RATE_44100"
build_case rate-44k1-codec-pll rp2350 "$I2C;AUDIO_RATES=AUDIO_RATE_44100"
codec_copy "s/((mclk_hz) == 256 \* (rate_hz))/((mclk_hz) == 12288000)/"
build_case tin-can-pins rp2350 "PIN_I2S_DIN=18;PIN_I2S_BCLK=19;PIN_I2S_LRCK=20;MCLK_SOURCE=MCLK_SOURCE_PICO;PIN_MCLK=21;$I2C"
codec "$CUSTOM"
build_case din-on-idle-sda rp2350 "$I2C;PIN_I2S_DIN=16"
# PICO_BOARD=none names no board pins and no chip package.
build_case bare-chip rp2350 "PIN_MCLK=23;PICO_RP2350A=1"
board none
build_case bare-chip-48-gpio rp2350 "PIN_MCLK=23;PICO_RP2350A=0;PIN_AVDD_EN=47"
board none
build_case loose-pins rp2350 "PIN_I2S_BCLK=6;PIN_I2S_LRCK=9;MCLK_SOURCE=MCLK_SOURCE_PICO;PIN_MCLK=15"
build_case console-moved rp2350 "PICO_DEFAULT_UART=1;PICO_DEFAULT_UART_TX_PIN=4;PICO_DEFAULT_UART_RX_PIN=5;PIN_I2S_DIN=0"
build_case buffer-min rp2350 "AUDIO_BUFFER_FRAMES=48"
build_case buffer-max rp2350 "AUDIO_BUFFER_FRAMES=240"
build_case buffer-max-96k rp2350 "$MCLK_24M;AUDIO_RATES=AUDIO_RATE_96000;AUDIO_BUFFER_FRAMES=192"
build_case buffer-max-44k1 rp2350 "$MCLK_11M;AUDIO_RATES=AUDIO_RATE_44100;AUDIO_BUFFER_FRAMES=256"

# Configurations that must fail: one case per branch of each check.
fail_case role-typo rp2350 "I2S_ROLE=I2S_ROLE_CONTROLER" \
    "I2S_ROLE must be I2S_ROLE_TARGET or I2S_ROLE_CONTROLLER"
fail_case mclk-typo rp2350 "MCLK_SOURCE=MCLK_SOURCE_PCIO" \
    "MCLK_SOURCE must be MCLK_SOURCE_EXTERNAL or MCLK_SOURCE_PICO"
fail_case codec-typo rp2350 "" "AUDIO_CODEC: no capabilities.h in"
codec pcm1880
fail_case codec-bus-typo rp2350 "$I2C" "capabilities.h must define CODEC_HAL_BUS as"
codec_copy "s/CODEC_HAL_BUS_I2C/CODEC_HAL_BUS_12C/"
for fact in BUS HAS_INPUT_GAIN HAS_VOLUME HAS_MUTE POWER_OFF_MS CLOCK_OK; do
    fail_case "codec-no-$fact" rp2350 "$I2C" "capabilities.h must define CODEC_HAL_$fact"
    codec_copy "/define CODEC_HAL_$fact/d"
done
for flag in HAS_INPUT_GAIN HAS_VOLUME HAS_MUTE; do
    fail_case "codec-bad-$flag" rp2350 "$I2C" "capabilities.h must define CODEC_HAL_$flag as 0 or 1"
    codec_copy "s/$flag 0/$flag 2/"
done
fail_case codec-undefined-word rp2350 "$I2C" "\"YES\" is not defined, evaluates to 0 [-Werror=undef]"
codec_copy "s/HAS_MUTE 0/HAS_MUTE YES/"
fail_case codec-power-off-negative rp2350 "$I2C" "capabilities.h must define CODEC_HAL_POWER_OFF_MS as 0 or more"
codec_copy "s/POWER_OFF_MS 0/POWER_OFF_MS -1/"
fail_case codec-bus-no-driver rp2350 "$I2C" "so its folder needs a driver.c"
codec_copy "" driver.c
for flag in HAS_INPUT_GAIN HAS_VOLUME HAS_MUTE; do
    fail_case "codec-$flag-no-driver" rp2350 "" "so its folder needs a driver.c"
    codec_copy "s/BUS_I2C/BUS_NONE/;s/$flag 0/$flag 1/" driver.c
done
fail_case codec-expression-no-driver rp2350 "$I2C" "so its folder needs a driver.c"
codec_copy "s/HAS_MUTE 0/HAS_MUTE CODEC_HAL_BUS == CODEC_HAL_BUS_NONE ? 0 : 1/" driver.c
for name in set_gain set_mute sleep wake; do
    fail_case "codec-no-$name" rp2350 "$I2C" "required symbol \`codec_hal_$name' not defined"
    codec_copy "s/codec_hal_$name(/other_$name(/"
done
fail_case avdd-startup-negative rp2350 "AVDD_STARTUP_US=-1" "AVDD_STARTUP_US must be 0 or more"
fail_case no-rate rp2350 "AUDIO_RATES=0" \
    "AUDIO_RATES must list at least one AUDIO_RATE_* value"
fail_case bad-channels rp2350 "AUDIO_CHANNELS=3" \
    "AUDIO_CHANNELS must be 1 or 2"
fail_case zero-frames rp2350 "AUDIO_BUFFER_FRAMES=0" \
    "AUDIO_BUFFER_FRAMES must be at least 1"
fail_case bad-flag rp2350 "MUTE_SWITCH_CUTS_AUDIO=2" \
    "MUTE_SWITCH_CUTS_AUDIO must be 0 or 1"
fail_case undefined-word rp2350 "AUDIO_DEBUG_LOGGING=YES" \
    "\"YES\" is not defined, evaluates to 0 [-Werror=undef]"
fail_case pin-range rp2350 "PIN_I2S_DIN=30" \
    "PIN_I2S_DIN must be a GPIO number of this chip"
fail_case pin-range-other rp2350 "PIN_MUTE_BUTTON=30" \
    "PIN_MUTE_BUTTON must be a GPIO number of this chip"
for pin in PIN_I2S_DIN PIN_I2S_BCLK PIN_I2S_LRCK; do
    fail_case "unset-$pin" rp2350 "$pin=PIN_NONE" "$pin must be GPIO 0 to 31"
done
fail_case pio-window rp2350 "PIN_MCLK=23;PICO_RP2350A=0;PIN_I2S_DIN=32" \
    "PIN_I2S_DIN must be GPIO 0 to 31" "PIN_I2S_DIN must be a GPIO number of this chip"
board none
fail_case mclk-wrong-pin rp2350 "MCLK_SOURCE=MCLK_SOURCE_PICO;PIN_MCLK=22" \
    "PIN_MCLK must be a clock-output pin"
fail_case sda-wrong-pin rp2350 "PIN_I2C_SDA=17;PIN_I2C_SCL=18" \
    "PIN_I2C_SDA must be an I2C SDA pin"
codec "$CUSTOM"
fail_case scl-wrong-block rp2350 "PIN_I2C_SDA=16;PIN_I2C_SCL=19" \
    "PIN_I2C_SCL must be an SCL pin of the same I2C block as PIN_I2C_SDA"
codec "$CUSTOM"
fail_case pot-not-adc rp2350 "PIN_POT=22" \
    "PIN_POT must be an ADC pin"
fail_case board-pin rp2350 "MCLK_SOURCE=MCLK_SOURCE_PICO;PIN_MCLK=23" \
    "PIN_MCLK is on a GPIO the board itself uses"
# Each PIN_* setting in turn on a console pin, so one missing from the pin list fails here.
ALL_PINS=$(sed -n 's/^#ifndef \(PIN_[A-Z0-9_]*\)$/\1/p' "$ROOT/src/audio_config.h")
[ -n "$ALL_PINS" ] || { echo "no PIN_* settings found in src/audio_config.h" >&2; exit 2; }
for pin in $ALL_PINS; do
    other=$(tr ';' '\n' <<<"$I2C" | grep -v "^$pin=" | paste -sd ';')
    fail_case "console-$pin" rp2350 "$other;$pin=0" "$pin is on the debug console UART pins"
    codec "$CUSTOM"
done
fail_case shared-pin rp2350 "PIN_I2S_LRCK=10" \
    "PIN_I2S_LRCK uses the same GPIO as another pin setting"
fail_case sda-on-din rp2350 "$I2C;PIN_I2S_DIN=16" \
    "PIN_I2C_SDA uses the same GPIO as another pin setting"
codec "$CUSTOM"
fail_case two-rates rp2350 "AUDIO_RATES=AUDIO_RATE_48000|AUDIO_RATE_96000" "$ONE_RATE"
fail_case two-rates-one-bad rp2350 "$I2C;AUDIO_RATES=AUDIO_RATE_48000|AUDIO_RATE_96000" "$BAD_CLOCK" "$ONE_RATE"
codec "$CUSTOM"
fail_case rate-96k-pico-mclk rp2350 "AUDIO_RATES=AUDIO_RATE_96000" "$BAD_CLOCK"
fail_case rate-48k-wrong-mclk rp2350 "$MCLK_11M" "$BAD_CLOCK"
fail_case rate-44k1-wrong-mclk rp2350 "$MCLK_12M;AUDIO_RATES=AUDIO_RATE_44100" "$BAD_CLOCK"
fail_case clock-no-parentheses rp2350 "$I2C;AUDIO_RATES=AUDIO_RATE_96000" "$BAD_CLOCK"
codec_copy "s/((mclk_hz) == 256 \* (rate_hz))/(mclk_hz) == 256 * (rate_hz)/"
fail_case mclk-no-frequency rp2350 "MCLK_SOURCE=MCLK_SOURCE_EXTERNAL" \
    "MCLK_SOURCE_EXTERNAL needs MCLK_EXTERNAL_HZ" "$BAD_CLOCK"
fail_case 44k1-pico-mclk rp2350 "MCLK_SOURCE=MCLK_SOURCE_PICO;AUDIO_RATES=AUDIO_RATE_44100" \
    "AUDIO_RATE_44100 needs MCLK_SOURCE_EXTERNAL" "$BAD_CLOCK"
fail_case async-mclk rp2350 "I2S_ROLE=I2S_ROLE_CONTROLLER;$MCLK_12M" \
    "With I2S_ROLE_CONTROLLER, MCLK_SOURCE can't be MCLK_SOURCE_EXTERNAL"
fail_case mclk-pin-unset rp2350 "MCLK_SOURCE=MCLK_SOURCE_PICO;PIN_MCLK=PIN_NONE" \
    "MCLK_SOURCE_PICO needs PIN_MCLK"
fail_case i2c-pins-unset rp2350 "" \
    "This codec needs PIN_I2C_SDA and PIN_I2C_SCL"
codec "$CUSTOM"
fail_case i2c-sda-unset rp2350 "PIN_I2C_SCL=17" \
    "This codec needs PIN_I2C_SDA and PIN_I2C_SCL"
codec "$CUSTOM"
fail_case i2c-scl-unset rp2350 "PIN_I2C_SDA=16" \
    "This codec needs PIN_I2C_SDA and PIN_I2C_SCL"
codec "$CUSTOM"
fail_case buffer-too-large rp2350 "$MCLK_11M;AUDIO_RATES=AUDIO_RATE_44100;AUDIO_BUFFER_FRAMES=257" \
    "AUDIO_BUFFER_FRAMES is too large for the USB FIFO" "$BAD_CLOCK"
fail_case buffer-flow-48k rp2350 "AUDIO_BUFFER_FRAMES=241" \
    "AUDIO_BUFFER_FRAMES is too large for flow control"
fail_case buffer-flow-96k rp2350 "$MCLK_24M;AUDIO_RATES=AUDIO_RATE_96000;AUDIO_BUFFER_FRAMES=193" \
    "AUDIO_BUFFER_FRAMES is too large for flow control" "$BAD_CLOCK"
fail_case buffer-too-small rp2350 "AUDIO_BUFFER_FRAMES=47" \
    "AUDIO_BUFFER_FRAMES is too small"
fail_case mono rp2350 "AUDIO_CHANNELS=1" \
    "AUDIO_CHANNELS 1 (mono) is not implemented yet"
fail_case controller rp2350 "I2S_ROLE=I2S_ROLE_CONTROLLER;MCLK_SOURCE=MCLK_SOURCE_PICO" \
    "I2S_ROLE_CONTROLLER is not implemented yet"
fail_case two-rates-with-bus rp2350 "$I2C;AUDIO_RATES=AUDIO_RATE_48000|AUDIO_RATE_96000" \
    "AUDIO_RATES with more than one rate is not implemented yet" "$ONE_RATE"
codec "$CUSTOM"
fail_case two-rates-controller rp2350 "I2S_ROLE=I2S_ROLE_CONTROLLER;AUDIO_RATES=AUDIO_RATE_48000|AUDIO_RATE_96000" \
    "AUDIO_RATES with more than one rate is not implemented yet" "$ONE_RATE"
fail_case mute-button rp2350 "PIN_MUTE_BUTTON=22" \
    "PIN_MUTE_BUTTON is set, but the mute button is not implemented yet"
fail_case led-on-board-led rp2350 "PIN_MUTE_LED=25" \
    "PIN_MUTE_LED is set, but the mute LED is not implemented yet" \
    "PIN_MUTE_LED is on a GPIO the board itself uses"
fail_case usb-suspend rp2350 "USB_SUSPEND_POWER_DOWN=1" \
    "USB_SUSPEND_POWER_DOWN is not implemented yet"

# --- Running a case -----------------------------------------------------------

# Prints the extra CMake arguments the RISC-V compiler needs, or fails if none is
# installed. The SDK looks for riscv32-unknown-elf or riscv32-corev-elf; Arch
# Linux names its compiler riscv64-elf.
riscv_args() {
    if command -v riscv32-unknown-elf-gcc >/dev/null || command -v riscv32-corev-elf-gcc >/dev/null; then
        return 0
    elif command -v riscv64-elf-gcc >/dev/null; then
        echo "-DPICO_GCC_TRIPLE=riscv64-elf"
    elif command -v riscv64-unknown-elf-gcc >/dev/null; then
        echo "-DPICO_GCC_TRIPLE=riscv64-unknown-elf"
    else
        return 1
    fi
}

# -Wundef: an #if that reads an undefined name (a renamed setting) warns.
WARNINGS="-Wall -Wextra -Wundef -Wconversion -Wstrict-prototypes -Wmissing-prototypes"

# Other versions have other rules, so an update could fail unchanged code.
CLANG_TIDY_VERSION=23.1.7
CLANG_TIDY=${CLANG_TIDY:-clang-tidy}

check_clang_tidy() {
    local found
    found=$("$CLANG_TIDY" --version 2>/dev/null | sed -n 's/.*version \([0-9.]*\).*/\1/p')
    if [ "$found" != "$CLANG_TIDY_VERSION" ]; then
        echo "needs clang-tidy $CLANG_TIDY_VERSION, found ${found:-none}. Install it with" \
            "'pipx install clang-tidy==$CLANG_TIDY_VERSION', set CLANG_TIDY to its path, or use --no-tidy." >&2
        return 1
    fi
    "$CLANG_TIDY" --verify-config --config-file="$ROOT/.clang-tidy" >/dev/null
}

# Runs clang-tidy on the project's C files in a finished build, with that build's flags.
run_clang_tidy() { # BUILD-FOLDER CODEC-FOLDER
    local compiler target=arm-none-eabi own args file include pid pids=() status=0
    compiler=$(sed -n 's/^CMAKE_C_COMPILER:[^=]*=//p' "$1/CMakeCache.txt")
    [[ $compiler == *riscv* ]] && target=riscv32-unknown-elf
    own=$(printf '%s\n' "$ROOT/src" "$2" | sed 's/[][\.*^$+?(){}|]/\\&/g' | paste -sd '|')
    args=(--quiet -p "$1" --config-file="$ROOT/.clang-tidy" --header-filter="^($own)/"
        --extra-arg=--target=$target)
    # clang doesn't know the compiler's own header folders.
    while read -r include; do
        args+=(--extra-arg=-isystem"$include")
    done < <("$compiler" -E -v -xc /dev/null 2>&1 |
        sed -n '/search starts here/,/End of search/s/^ //p')
    while read -r file; do
        case $file in
        "$ROOT"/src/*.c | "$2"/*.c)
            "$CLANG_TIDY" "${args[@]}" "$file" >"$1/${file##*/}.tidy" 2>&1 &
            pids+=($!)
            ;;
        esac
    done < <(sed -n 's/^ *"file": "\(.*\)",\{0,1\}$/\1/p' "$1/compile_commands.json")
    [ ${#pids[@]} -gt 0 ] || return 1
    for pid in "${pids[@]}"; do
        wait "$pid" || status=1
    done
    cat "$1"/*.tidy
    return $status
}

PASSED=0 FAILED=0 SKIPPED=0

report() { # NAME EXPECTATION RESULT SECONDS NOTE
    printf '%-30s %-7s %-8s %4ss  %s\n' "$1" "$2" "$3" "$4" "$5"
}

run_case() {
    local i=$1
    local name=${NAMES[$i]} platform=${PLATFORMS[$i]} settings=${SETTINGS[$i]}
    local expected=${EXPECTED[$i]} forbidden=${FORBIDDEN[$i]} text=${TEXT[$i]}
    local dir="$OUT/$name" log="$OUT/$name.log" kind=builds extra=() start=$SECONDS
    [ -n "$expected" ] && kind=fails
    [ -n "${BOARD[$i]:-}" ] && extra+=("-DPICO_BOARD=${BOARD[$i]}")
    local codec=${CODEC[$i]:-}
    if [ -n "${CODEC_SED[$i]+set}" ]; then
        codec="$OUT/$name.codec"
        rm -rf "$codec" && cp -r "$ROOT/examples/codec_custom" "$codec"
        local edits edit before
        IFS=';' read -ra edits <<<"${CODEC_SED[$i]}"
        for edit in "${edits[@]}"; do
            before=$(cat "$codec"/*)
            sed -i "$edit" "$codec"/*
            if [ "$(cat "$codec"/*)" = "$before" ]; then
                report "$name" "$kind" FAIL 0 "this edit changed nothing in the codec: $edit"
                FAILED=$((FAILED + 1))
                return
            fi
        done
        [ -n "${CODEC_DROP[$i]}" ] && rm "$codec/${CODEC_DROP[$i]}"
    fi
    [ -n "$codec" ] && extra+=("-DAUDIO_CODEC=$codec")

    if [ "$platform" = rp2350-riscv ]; then
        local arg
        if ! arg=$(riscv_args); then
            report "$name" "$kind" SKIPPED 0 "no RISC-V compiler on PATH"
            SKIPPED=$((SKIPPED + 1))
            return
        fi
        [ -n "$arg" ] && extra+=("$arg")
    fi

    rm -rf "$dir"
    {
        CFLAGS="$WARNINGS" cmake -S "$ROOT" -B "$dir" -DPICO_PLATFORM="$platform" \
            "-DAUDIO_CONFIG_DEFINES=$settings" "${extra[@]}" &&
            cmake --build "$dir" -j"$JOBS"
    } >"$log" 2>&1
    local status=$? result=PASS note=""
    local first_error
    first_error=$(grep -m1 -E 'error:|Error' "$log" | sed 's/^.*error: //')
    # pioasm copies the C code in a .pio file into a header in the build folder. A warning inside
    # an SDK macro names the SDK's file, and then a note names the line of ours that uses it.
    local own=(-e "$ROOT/src/" -e "${codec:-$ROOT/src}/") pio warnings
    for pio in "$ROOT"/src/*.pio; do
        own+=(-e "$dir/${pio##*/}.h:")
    done
    warnings=$(grep -F "${own[@]}" "$log" | grep -E 'warning: |note: in expansion of macro')
    local tidy="" tidy_status=0 findings
    if [ $TIDY = 1 ] && [ "$kind" = builds ] && [ $status -eq 0 ]; then
        tidy=$(run_clang_tidy "$dir" "${codec:-$ROOT/src}")
        tidy_status=$?
        echo "$tidy" >>"$log"
    fi
    # A finding in a header repeats for every file that includes it.
    findings=$(grep -E '^/.*:[0-9]+: error: ' <<<"$tidy" | sort -u | wc -l)

    if [ "$kind" = builds ]; then
        if [ $status -ne 0 ] || [ ! -f "$dir/pico-i2s-usb.uf2" ]; then
            result=FAIL note="build failed: ${first_error:-see the log}"
        elif [ -n "$warnings" ]; then
            local first_warning=${warnings%%$'\n'*}
            result=FAIL note="compiler warning: ${first_warning#"$ROOT/"}"
        elif [ -n "$text" ] && [ "${text:0:1}" != "!" ] &&
            ! grep -qaF -- "$text" "$dir/pico-i2s-usb.elf"; then
            result=FAIL note="the firmware lacks \"$text\": an #if left that code out"
        elif [ "${text:0:1}" = "!" ] && grep -qaF -- "${text:1}" "$dir/pico-i2s-usb.elf"; then
            result=FAIL note="the firmware contains \"${text:1}\": an #if kept that code in"
        elif [ $tidy_status -ne 0 ] && [ "$findings" -eq 0 ]; then
            result=FAIL note="clang-tidy failed, see the log"
        elif [ "$findings" -gt 0 ]; then
            note="clang-tidy: $findings findings, see the log"
        fi
    else
        if [ $status -eq 0 ]; then
            result=FAIL note="built, but should have stopped with: $expected"
        elif ! grep -qF -- "$expected" "$log"; then
            result=FAIL note="stopped without the expected message; first error: ${first_error:-see the log}"
        elif [ -n "$forbidden" ] && grep -qF -- "$forbidden" "$log"; then
            result=FAIL note="also stopped with: $forbidden"
        fi
    fi

    if [ "$result" = PASS ]; then
        PASSED=$((PASSED + 1))
    else
        FAILED=$((FAILED + 1))
    fi
    report "$name" "$kind" "$result" $((SECONDS - start)) "$note"
}

# --- Main ---------------------------------------------------------------------

if [ "${1:-}" = --list ]; then
    printf '%s\n' "${NAMES[@]}"
    exit 0
fi

TIDY=1
if [ "${1:-}" = --no-tidy ]; then
    TIDY=0
    shift
fi

SELECTED=()
if [ $# -eq 0 ]; then
    SELECTED=("${!NAMES[@]}")
else
    for want in "$@"; do
        found=""
        for i in "${!NAMES[@]}"; do
            [ "${NAMES[$i]}" = "$want" ] && found=$i
        done
        if [ -z "$found" ]; then
            echo "unknown case: $want (scripts/build-matrix.sh --list shows them)" >&2
            exit 2
        fi
        SELECTED+=("$found")
    done
fi

[ $TIDY = 0 ] || check_clang_tidy || exit 2

mkdir -p "$OUT"
echo "Logs: $OUT/<case>.log"
printf '%-30s %-7s %-8s %5s  %s\n' case expect result time note
for i in "${SELECTED[@]}"; do
    run_case "$i"
done
echo "$PASSED passed, $FAILED failed, $SKIPPED skipped"
[ $FAILED -eq 0 ]
