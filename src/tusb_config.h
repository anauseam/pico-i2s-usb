#ifndef _TUSB_CONFIG_H_
#define _TUSB_CONFIG_H_

#include "audio_config.h"

#ifdef __cplusplus
extern "C" {
#endif

// --- System / Core ---
#define CFG_TUSB_RHPORT0_MODE OPT_MODE_DEVICE
#define CFG_TUSB_OS OPT_OS_PICO
#ifdef CFG_TUSB_DEBUG
#undef CFG_TUSB_DEBUG
#endif
#define CFG_TUSB_DEBUG 0 // Disable debug logging on UART to prevent audio bottleneck
#define CFG_TUD_ENDPOINT0_SIZE 64

// --- Enabled USB Classes ---
#define CFG_TUD_AUDIO 1

// --- Audio Class Configuration ---
// Descriptor length for our 2-channel microphone Audio Function (includes IAD).
#define TUD_AUDIO_MIC_TWO_CH_DESC_LEN                                                              \
    (TUD_AUDIO20_DESC_IAD_LEN + TUD_AUDIO20_DESC_STD_AC_LEN + TUD_AUDIO20_DESC_CS_AC_LEN +         \
     TUD_AUDIO20_DESC_CLK_SRC_LEN + TUD_AUDIO20_DESC_INPUT_TERM_LEN +                              \
     TUD_AUDIO20_DESC_OUTPUT_TERM_LEN + TUD_AUDIO20_DESC_FEATURE_UNIT_LEN(2) +                     \
     TUD_AUDIO20_DESC_STD_AS_LEN + TUD_AUDIO20_DESC_STD_AS_LEN + TUD_AUDIO20_DESC_CS_AS_INT_LEN +  \
     TUD_AUDIO20_DESC_TYPE_I_FORMAT_LEN + TUD_AUDIO20_DESC_STD_AS_ISO_EP_LEN +                     \
     TUD_AUDIO20_DESC_CS_AS_ISO_EP_LEN)

#define CFG_TUD_AUDIO_CTRL_BUF_SZ 64

#define CFG_TUD_AUDIO_ENABLE_EP_IN 1

#define USB_BYTES_PER_SAMPLE 4 // 32-bit container

// Isochronous Endpoint settings
// In bytes. A USB frame lasts 1 ms; the extra audio frame (+ 1) carries 44.1 kHz's
// 45-frame packets and lets the device catch up when the ADC runs slightly fast.
#define CFG_TUD_AUDIO_FUNC_1_EP_IN_SZ_MAX                                                          \
    (((AUDIO_RATE_MAX / 1000) + 1) * AUDIO_CHANNELS * USB_BYTES_PER_SAMPLE)
// TinyUSB's FIFO between the DMA buffers and the USB packets (ep_in_ff), in bytes.
#define CFG_TUD_AUDIO_FUNC_1_EP_IN_SW_BUF_SZ 4096

// Flow control keeps the FIFO about half full, so the level peaks at half the FIFO plus half
// a DMA buffer; this keeps one packet of room above that peak. A stream starts with the FIFO
// empty and the host's first read a few ms later, so two buffers must fit.
#if AUDIO_BUFFER_SIZE * USB_BYTES_PER_SAMPLE + 2 * CFG_TUD_AUDIO_FUNC_1_EP_IN_SZ_MAX >             \
        CFG_TUD_AUDIO_FUNC_1_EP_IN_SW_BUF_SZ ||                                                    \
    2 * AUDIO_BUFFER_SIZE * USB_BYTES_PER_SAMPLE > CFG_TUD_AUDIO_FUNC_1_EP_IN_SW_BUF_SZ
#error "AUDIO_BUFFER_FRAMES is too large for the USB FIFO"
#endif

// When the FIFO holds one frame less than a nominal packet during flow control's blackout,
// TinyUSB sends a nominal packet anyway, and its last frame is a copy of an earlier one
// (audio_device.c:1870-1886, :545-546). Right after a DMA buffer arrives the FIFO holds about
// half its size less one frame; until the next buffer, each 1 ms poll takes at most rate/1000 + 1
// frames, and the level must stay at rate/1000 frames or more. At 44.1 kHz the small and nominal
// packets are the same size, so this can't happen.
#define USB_FRAME_BYTES (AUDIO_CHANNELS * USB_BYTES_PER_SAMPLE)
#define USB_POLLS_PER_BUFFER(rate) ((AUDIO_BUFFER_FRAMES * 1000 + (rate) - 1) / (rate))
#define USB_BUFFER_TOO_LARGE(rate)                                                                 \
    ((USB_POLLS_PER_BUFFER(rate) - 1) * ((rate) / 1000 + 1) + (rate) / 1000 >                      \
     CFG_TUD_AUDIO_FUNC_1_EP_IN_SW_BUF_SZ / 2 / USB_FRAME_BYTES - 1)
#if (((AUDIO_RATES) & AUDIO_RATE_48000) && USB_BUFFER_TOO_LARGE(48000)) ||                         \
    (((AUDIO_RATES) & AUDIO_RATE_96000) && USB_BUFFER_TOO_LARGE(96000))
#error "AUDIO_BUFFER_FRAMES is too large for flow control: at most 240 at 48 kHz, 192 at 96 kHz"
#endif

#ifdef __cplusplus
}
#endif

#endif // _TUSB_CONFIG_H_