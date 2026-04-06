#ifndef CORE_EVENTS_H
#define CORE_EVENTS_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    EVENT_NONE = 0,
    EVENT_TICK,
    EVENT_UART_RX,
    EVENT_CDC_RX,
    EVENT_PS2_KBD_SCANCODE,
    EVENT_PS2_MOUSE_PACKET,
    EVENT_USB_CONFIGURED,
} event_type_t;

typedef struct {
    event_type_t type;
    union {
        struct {
            uint8_t byte;
        } uart_rx;
        struct {
            uint8_t bytes[64];
            size_t len;
        } cdc_rx;
        struct {
            uint8_t scancode;
            uint8_t released;
        } ps2_kbd;
        struct {
            int8_t dx;
            int8_t dy;
            int8_t wheel;
            uint8_t buttons;
        } ps2_mouse;
    } data;
} app_event_t;

#endif /* CORE_EVENTS_H */
