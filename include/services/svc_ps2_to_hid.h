#ifndef SERVICES_SVC_PS2_TO_HID_H
#define SERVICES_SVC_PS2_TO_HID_H

#include <stdint.h>

#include "core/events.h"
#include "core/interfaces.h"

typedef struct {
    hid_keyboard_if_t keyboard;
    hid_mouse_if_t mouse;
    uint8_t keyboard_report[8];
} svc_ps2_to_hid_t;

void svc_ps2_to_hid_init(svc_ps2_to_hid_t *svc, hid_keyboard_if_t keyboard, hid_mouse_if_t mouse);
void svc_ps2_to_hid_handle_event(svc_ps2_to_hid_t *svc, const app_event_t *event);

#endif /* SERVICES_SVC_PS2_TO_HID_H */
