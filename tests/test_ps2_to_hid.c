#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "services/svc_ps2_to_hid.h"

typedef struct {
    uint8_t last_kbd[8];
    uint8_t last_mouse[4];
    size_t kbd_calls;
    size_t mouse_calls;
} fake_hid_t;

static bool fake_kbd_send(void *ctx, const uint8_t report[8])
{
    fake_hid_t *h = (fake_hid_t *)ctx;
    for (size_t i = 0; i < 8; ++i) {
        h->last_kbd[i] = report[i];
    }
    h->kbd_calls++;
    return true;
}

static bool fake_mouse_send(void *ctx, const uint8_t report[4])
{
    fake_hid_t *h = (fake_hid_t *)ctx;
    for (size_t i = 0; i < 4; ++i) {
        h->last_mouse[i] = report[i];
    }
    h->mouse_calls++;
    return true;
}

int main(void)
{
    fake_hid_t hid = {0};

    svc_ps2_to_hid_t svc;
    hid_keyboard_if_t kbd = {.send_report = fake_kbd_send, .ctx = &hid};
    hid_mouse_if_t mouse = {.send_report = fake_mouse_send, .ctx = &hid};
    svc_ps2_to_hid_init(&svc, kbd, mouse);

    app_event_t key_down = {.type = EVENT_PS2_KBD_SCANCODE};
    key_down.data.ps2_kbd.scancode = 0x1C; /* A */
    key_down.data.ps2_kbd.released = 0;
    svc_ps2_to_hid_handle_event(&svc, &key_down);

    assert(hid.kbd_calls == 1U);
    assert(hid.last_kbd[2] == 0x04);

    app_event_t key_up = {.type = EVENT_PS2_KBD_SCANCODE};
    key_up.data.ps2_kbd.scancode = 0x1C;
    key_up.data.ps2_kbd.released = 1;
    svc_ps2_to_hid_handle_event(&svc, &key_up);

    assert(hid.kbd_calls == 2U);
    assert(hid.last_kbd[2] == 0x00);

    app_event_t mouse_ev = {.type = EVENT_PS2_MOUSE_PACKET};
    mouse_ev.data.ps2_mouse.buttons = 0x01;
    mouse_ev.data.ps2_mouse.dx = 5;
    mouse_ev.data.ps2_mouse.dy = -3;
    mouse_ev.data.ps2_mouse.wheel = 0;
    svc_ps2_to_hid_handle_event(&svc, &mouse_ev);

    assert(hid.mouse_calls == 1U);
    assert(hid.last_mouse[0] == 0x01);
    assert(hid.last_mouse[1] == 5U);
    assert(hid.last_mouse[2] == (uint8_t)-3);

    return 0;
}
