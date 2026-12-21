#include <stdbool.h>
#include <string.h>
#include <zephyr/sys/util.h>
#include <zephyr/irq.h>

#include <spektrum/spektrum.h>

// Silence longer than this means a new frame starts.
// At 115200 baud one byte (10 bits) takes ~0.09 ms, so a 16-byte frame takes ~1.4 ms.
// Frames come every 22 ms, leaving ~20.6 ms of silence between them.
// 5 ms sits safely between the two, and well above the 1 ms resolution of the uptime clock.
#define FRAME_GAP_MS 5

#define SPEKTRUM_US_OFFSET 988 // Raw 512 (center) + 988 = 1500 µs

static uint8_t frame[SPEKTRUM_FRAME_SIZE]; // Bytes of the frame being received
static uint8_t pos; // Where the next byte goes in frame[]
static uint32_t last_byte_ms; // Uptime when the last byte arrived
static struct spektrum_state state; // Latest decoded frame, handed out by spektrum_get()

// Turns the 16 collected bytes into channel values and stores them in state
static void decode(uint32_t now_ms) {
    bool hi_res = IS_ENABLED(CONFIG_SPEKTRUM_11BIT); // Format is set in Kconfig, not guessed from byte 1

    // Skip the 2 header bytes, then read 2 bytes per channel
    for (int i = 2; i < SPEKTRUM_FRAME_SIZE; i += 2) {
        uint16_t w = ((uint16_t)frame[i] << 8) | frame[i + 1]; // Join two bytes into one 16-bit word

        // Check for empty slots in the frame
        if (w == 0xFFFF) {
            continue; // Unused slot (transmitters with fewer than 7 channels)
        }

        uint8_t ch;
        uint16_t us;

        // If 11 bit controller
        if (hi_res) {
            ch = (w >> 11) & 0x0F; // Bits 11-14: channel number
            us = SPEKTRUM_US_OFFSET + (w & 0x07FF) / 2; // Bits 0-10: value, 0.5 µs steps
        } else { // If 10 bit controller
            ch = (w >> 10) & 0x0F; // Bits 10-13: channel number
            us = SPEKTRUM_US_OFFSET + (w & 0x03FF); // Bits 0-9: value, 1 µs steps
        }

        if (ch < SPEKTRUM_MAX_CHANNELS) {
            state.us[ch] = us; // Channel number decides the slot, so order doesn't matter
        }
    }

    state.system = frame[1]; // Header byte, for debugging
    memcpy(state.raw, frame, SPEKTRUM_FRAME_SIZE); // Copy of the whole frame, for debugging
    state.last_frame_ms = now_ms;
    state.frames++;
}

// Collect one byte, decode when a full frame is in
void spektrum_feed(uint8_t byte, uint32_t now_ms) {
    if ((now_ms - last_byte_ms) > FRAME_GAP_MS) {
        pos = 0; // Long silence, so this byte starts a new frame
    }
    last_byte_ms = now_ms;

    frame[pos++] = byte; // Store the byte, then move to the next slot

    if (pos == SPEKTRUM_FRAME_SIZE) {
        decode(now_ms); // All 16 bytes are in
        pos = 0;
    }
}

// Copy the latest state to *out. Safe to call from a thread, the copy is always one complete frame.
void spektrum_get(struct spektrum_state *out) {
    unsigned int key = irq_lock(); // Stop the UART ISR from changing state during the copy
    *out = state;
    irq_unlock(key);
}