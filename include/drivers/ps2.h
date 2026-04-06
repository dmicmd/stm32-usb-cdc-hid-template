#ifndef DRIVERS_PS2_H
#define DRIVERS_PS2_H

#include <stdbool.h>
#include <stdint.h>

#include "core/events.h"
#include "core/event_queue.h"

typedef struct {
    uint8_t mouse_packet[3];
    uint8_t mouse_index;
    bool kbd_break;
} ps2_driver_t;

void ps2_driver_init(ps2_driver_t *drv);

bool ps2_driver_feed_kbd_byte(ps2_driver_t *drv, event_queue_t *queue, uint8_t byte);
bool ps2_driver_feed_mouse_byte(ps2_driver_t *drv, event_queue_t *queue, uint8_t byte);

uint8_t ps2_scancode_to_hid_usage(uint8_t scancode);

#endif /* DRIVERS_PS2_H */
