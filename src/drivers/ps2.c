#include "drivers/ps2.h"

void ps2_driver_init(ps2_driver_t *drv)
{
    drv->mouse_index = 0U;
    drv->kbd_break = false;
}

uint8_t ps2_scancode_to_hid_usage(uint8_t scancode)
{
    switch (scancode) {
    case 0x1C:
        return 0x04; /* A */
    case 0x32:
        return 0x05; /* B */
    case 0x21:
        return 0x06; /* C */
    case 0x23:
        return 0x07; /* D */
    case 0x24:
        return 0x08; /* E */
    case 0x2B:
        return 0x09; /* F */
    case 0x34:
        return 0x0A; /* G */
    case 0x33:
        return 0x0B; /* H */
    case 0x43:
        return 0x0C; /* I */
    case 0x3B:
        return 0x0D; /* J */
    case 0x42:
        return 0x0E; /* K */
    case 0x4B:
        return 0x0F; /* L */
    case 0x3A:
        return 0x10; /* M */
    case 0x31:
        return 0x11; /* N */
    case 0x44:
        return 0x12; /* O */
    case 0x4D:
        return 0x13; /* P */
    case 0x15:
        return 0x14; /* Q */
    case 0x2D:
        return 0x15; /* R */
    case 0x1B:
        return 0x16; /* S */
    case 0x2C:
        return 0x17; /* T */
    case 0x3C:
        return 0x18; /* U */
    case 0x2A:
        return 0x19; /* V */
    case 0x1D:
        return 0x1A; /* W */
    case 0x22:
        return 0x1B; /* X */
    case 0x35:
        return 0x1C; /* Y */
    case 0x1A:
        return 0x1D; /* Z */
    case 0x29:
        return 0x2C; /* Space */
    case 0x5A:
        return 0x28; /* Enter */
    case 0x66:
        return 0x2A; /* Backspace */
    default:
        return 0x00;
    }
}

bool ps2_driver_feed_kbd_byte(ps2_driver_t *drv, event_queue_t *queue, uint8_t byte)
{
    if (byte == 0xF0U) {
        drv->kbd_break = true;
        return true;
    }

    app_event_t event = {
        .type = EVENT_PS2_KBD_SCANCODE,
    };

    event.data.ps2_kbd.scancode = byte;
    event.data.ps2_kbd.released = drv->kbd_break ? 1U : 0U;
    drv->kbd_break = false;

    return event_queue_push(queue, &event);
}

bool ps2_driver_feed_mouse_byte(ps2_driver_t *drv, event_queue_t *queue, uint8_t byte)
{
    drv->mouse_packet[drv->mouse_index++] = byte;

    if (drv->mouse_index < 3U) {
        return true;
    }

    drv->mouse_index = 0U;

    int16_t dx = drv->mouse_packet[1];
    int16_t dy = drv->mouse_packet[2];

    if (drv->mouse_packet[0] & (1U << 4)) {
        dx -= 256;
    }

    if (drv->mouse_packet[0] & (1U << 5)) {
        dy -= 256;
    }

    app_event_t event = {
        .type = EVENT_PS2_MOUSE_PACKET,
    };

    event.data.ps2_mouse.dx = (int8_t)dx;
    event.data.ps2_mouse.dy = (int8_t)(-dy);
    event.data.ps2_mouse.wheel = 0;
    event.data.ps2_mouse.buttons = (uint8_t)(drv->mouse_packet[0] & 0x07U);

    return event_queue_push(queue, &event);
}
