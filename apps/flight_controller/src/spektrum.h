#ifndef SPEKTRUM_H
#define SPEKTRUM_H

#include <stdint.h>

#define SPEKTRUM_FRAME_SIZE 16 // How many bytes in one frame
#define SPEKTRUM_MAX_CHANNELS 12 // Most channels the format can carry

// Spektrum channel order
#define SPEKTRUM_CH_THROTTLE 0
#define SPEKTRUM_CH_AILERON 1
#define SPEKTRUM_CH_ELEVATOR 2
#define SPEKTRUM_CH_RUDDER 3
#define SPEKTRUM_CH_GEAR 4
#define SPEKTRUM_CH_AUX1 5
#define SPEKTRUM_CH_AUX2 6

struct spektrum_state {
    uint16_t us[SPEKTRUM_MAX_CHANNELS]; // Channel values in microseconds
    uint32_t last_frame_ms; // Uptime when the last complete frame was decoded
    uint32_t frames; // Number of decoded frames
    uint8_t system; // Byte 1 of the frame
    uint8_t raw[SPEKTRUM_FRAME_SIZE]; // Whole frame
};

// Collect one byte, decode when a full frame is in
void spektrum_feed(uint8_t byte, uint32_t now_ms);

// Copy the latest state to *out
void spektrum_get(struct spektrum_state *out);

#endif // SPEKTRUM_H