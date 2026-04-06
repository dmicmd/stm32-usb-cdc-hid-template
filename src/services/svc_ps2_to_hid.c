#include "services/svc_ps2_to_hid.h"

#include <string.h>

#include "drivers/ps2.h"

void svc_ps2_to_hid_init(svc_ps2_to_hid_t *svc, hid_keyboard_if_t keyboard, hid_mouse_if_t mouse)
{
    svc->keyboard = keyboard;
    svc->mouse = mouse;
    memset(svc->keyboard_report, 0, sizeof(svc->keyboard_report));
}

static void set_key_state(uint8_t report[8], uint8_t usage, uint8_t pressed)
{
    if (usage == 0U) {
        return;
    }

    for (size_t i = 2U; i < 8U; ++i) {
        if (report[i] == usage) {
            if (!pressed) {
                report[i] = 0U;
            }
            return;
        }
    }

    if (pressed) {
        for (size_t i = 2U; i < 8U; ++i) {
            if (report[i] == 0U) {
                report[i] = usage;
                return;
            }
        }
    }
}

void svc_ps2_to_hid_handle_event(svc_ps2_to_hid_t *svc, const app_event_t *event)
{
    if (event->type == EVENT_PS2_KBD_SCANCODE) {
        const uint8_t usage = ps2_scancode_to_hid_usage(event->data.ps2_kbd.scancode);
        const uint8_t pressed = (uint8_t)(event->data.ps2_kbd.released == 0U);

        set_key_state(svc->keyboard_report, usage, pressed);

        if (svc->keyboard.send_report != 0) {
            (void)svc->keyboard.send_report(svc->keyboard.ctx, svc->keyboard_report);
        }
        return;
    }

    if ((event->type == EVENT_PS2_MOUSE_PACKET) && (svc->mouse.send_report != 0)) {
        uint8_t report[4];
        report[0] = event->data.ps2_mouse.buttons;
        report[1] = (uint8_t)event->data.ps2_mouse.dx;
        report[2] = (uint8_t)event->data.ps2_mouse.dy;
        report[3] = (uint8_t)event->data.ps2_mouse.wheel;
        (void)svc->mouse.send_report(svc->mouse.ctx, report);
    }
}
