#ifndef USB_COMPOSITE_H
#define USB_COMPOSITE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "core/interfaces.h"

void usb_composite_init(void);
void usb_composite_poll(void);

byte_stream_if_t usb_cdc_as_stream(void);
hid_keyboard_if_t usb_hid_keyboard_as_if(void);
hid_mouse_if_t usb_hid_mouse_as_if(void);

bool usb_hid_generic_send(const uint8_t *report, size_t len);

#endif /* USB_COMPOSITE_H */
