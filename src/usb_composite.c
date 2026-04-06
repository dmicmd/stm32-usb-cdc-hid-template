#include "usb_composite.h"

#include <libopencm3/stm32/desig.h>
#include <libopencm3/usb/cdc.h>
#include <libopencm3/usb/hid.h>
#include <libopencm3/usb/usbd.h>

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define USB_VID 0x1209
#define USB_PID 0x1030
#define USB_BCD_DEVICE 0x0101

#define EP_CDC_NOTIFY 0x81
#define EP_CDC_OUT 0x02
#define EP_CDC_IN 0x83
#define EP_HID_KBD_IN 0x84
#define EP_HID_MOUSE_IN 0x85
#define EP_HID_GENERIC_IN 0x86
#define EP_HID_GENERIC_OUT 0x06

#define HID_KBD_REPORT_ID 0x01
#define HID_MOUSE_REPORT_ID 0x02
#define HID_GENERIC_REPORT_ID 0x03

#define CDC_DATA_SIZE 64U
#define CDC_RX_RING_SIZE 256U
#define HID_GENERIC_SIZE 64U

static usbd_device *g_usb_dev;
static bool g_configured;

static uint8_t g_control_buffer[256];
static char g_serial_string[25];

static uint8_t g_cdc_rx_ring[CDC_RX_RING_SIZE];
static size_t g_cdc_rx_head;
static size_t g_cdc_rx_tail;
static size_t g_cdc_rx_count;

static const uint8_t hid_keyboard_report_descriptor[] = {
    0x05, 0x01, 0x09, 0x06, 0xA1, 0x01, 0x85, HID_KBD_REPORT_ID, 0x05, 0x07, 0x19, 0xE0,
    0x29, 0xE7, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x08, 0x81, 0x02, 0x95, 0x01,
    0x75, 0x08, 0x81, 0x03, 0x95, 0x06, 0x75, 0x08, 0x15, 0x00, 0x25, 0x65, 0x05, 0x07,
    0x19, 0x00, 0x29, 0x65, 0x81, 0x00, 0xC0,
};

static const uint8_t hid_mouse_report_descriptor[] = {
    0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x85, HID_MOUSE_REPORT_ID, 0x09, 0x01, 0xA1, 0x00,
    0x05, 0x09, 0x19, 0x01, 0x29, 0x03, 0x15, 0x00, 0x25, 0x01, 0x95, 0x03, 0x75, 0x01,
    0x81, 0x02, 0x95, 0x01, 0x75, 0x05, 0x81, 0x03, 0x05, 0x01, 0x09, 0x30, 0x09, 0x31,
    0x09, 0x38, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x03, 0x81, 0x06, 0xC0, 0xC0,
};

static const uint8_t hid_generic_report_descriptor[] = {
    0x06, 0x00, 0xFF, 0x09, 0x01, 0xA1, 0x01, 0x85, HID_GENERIC_REPORT_ID, 0x09, 0x02, 0x15,
    0x00, 0x26, 0xFF, 0x00, 0x75, 0x08, 0x95, HID_GENERIC_SIZE, 0x81, 0x02, 0x09, 0x03,
    0x15, 0x00, 0x26, 0xFF, 0x00, 0x75, 0x08, 0x95, HID_GENERIC_SIZE, 0x91, 0x02, 0xC0,
};

static const struct usb_device_descriptor dev = {
    .bLength = USB_DT_DEVICE_SIZE,
    .bDescriptorType = USB_DT_DEVICE,
    .bcdUSB = 0x0200,
    .bDeviceClass = USB_CLASS_MISCELLANEOUS,
    .bDeviceSubClass = 0x02,
    .bDeviceProtocol = 0x01,
    .bMaxPacketSize0 = 64,
    .idVendor = USB_VID,
    .idProduct = USB_PID,
    .bcdDevice = USB_BCD_DEVICE,
    .iManufacturer = 1,
    .iProduct = 2,
    .iSerialNumber = 3,
    .bNumConfigurations = 1,
};

static const struct usb_endpoint_descriptor cdc_comm_endpoints[] = {{
    .bLength = USB_DT_ENDPOINT_SIZE,
    .bDescriptorType = USB_DT_ENDPOINT,
    .bEndpointAddress = EP_CDC_NOTIFY,
    .bmAttributes = USB_ENDPOINT_ATTR_INTERRUPT,
    .wMaxPacketSize = 16,
    .bInterval = 10,
}};

static const struct usb_endpoint_descriptor cdc_data_endpoints[] = {
    {
        .bLength = USB_DT_ENDPOINT_SIZE,
        .bDescriptorType = USB_DT_ENDPOINT,
        .bEndpointAddress = EP_CDC_OUT,
        .bmAttributes = USB_ENDPOINT_ATTR_BULK,
        .wMaxPacketSize = CDC_DATA_SIZE,
        .bInterval = 1,
    },
    {
        .bLength = USB_DT_ENDPOINT_SIZE,
        .bDescriptorType = USB_DT_ENDPOINT,
        .bEndpointAddress = EP_CDC_IN,
        .bmAttributes = USB_ENDPOINT_ATTR_BULK,
        .wMaxPacketSize = CDC_DATA_SIZE,
        .bInterval = 1,
    },
};

static const struct {
    struct usb_cdc_header_descriptor header;
    struct usb_cdc_call_management_descriptor call_mgmt;
    struct usb_cdc_acm_descriptor acm;
    struct usb_cdc_union_descriptor union_desc;
} __attribute__((packed)) cdc_functional_descriptors = {
    .header = {
        .bFunctionLength = sizeof(struct usb_cdc_header_descriptor),
        .bDescriptorType = CS_INTERFACE,
        .bDescriptorSubtype = USB_CDC_TYPE_HEADER,
        .bcdCDC = 0x0110,
    },
    .call_mgmt = {
        .bFunctionLength = sizeof(struct usb_cdc_call_management_descriptor),
        .bDescriptorType = CS_INTERFACE,
        .bDescriptorSubtype = USB_CDC_TYPE_CALL_MANAGEMENT,
        .bmCapabilities = 0,
        .bDataInterface = 1,
    },
    .acm = {
        .bFunctionLength = sizeof(struct usb_cdc_acm_descriptor),
        .bDescriptorType = CS_INTERFACE,
        .bDescriptorSubtype = USB_CDC_TYPE_ACM,
        .bmCapabilities = 0,
    },
    .union_desc = {
        .bFunctionLength = sizeof(struct usb_cdc_union_descriptor),
        .bDescriptorType = CS_INTERFACE,
        .bDescriptorSubtype = USB_CDC_TYPE_UNION,
        .bMasterInterface0 = 0,
        .bSlaveInterface0 = 1,
    },
};

static const struct usb_iface_assoc_descriptor cdc_iad = {
    .bLength = USB_DT_INTERFACE_ASSOCIATION_SIZE,
    .bDescriptorType = USB_DT_INTERFACE_ASSOCIATION,
    .bFirstInterface = 0,
    .bInterfaceCount = 2,
    .bFunctionClass = USB_CLASS_CDC,
    .bFunctionSubClass = USB_CDC_SUBCLASS_ACM,
    .bFunctionProtocol = USB_CDC_PROTOCOL_AT,
};

static const struct usb_hid_descriptor hid_kbd_desc = {
    .bLength = sizeof(struct usb_hid_descriptor),
    .bDescriptorType = HID_DT_HID,
    .bcdHID = 0x0111,
    .bNumDescriptors = 1,
    .desc = {{.bDescriptorType = HID_DT_REPORT, .wDescriptorLength = sizeof(hid_keyboard_report_descriptor)}},
};

static const struct usb_hid_descriptor hid_mouse_desc = {
    .bLength = sizeof(struct usb_hid_descriptor),
    .bDescriptorType = HID_DT_HID,
    .bcdHID = 0x0111,
    .bNumDescriptors = 1,
    .desc = {{.bDescriptorType = HID_DT_REPORT, .wDescriptorLength = sizeof(hid_mouse_report_descriptor)}},
};

static const struct usb_hid_descriptor hid_generic_desc = {
    .bLength = sizeof(struct usb_hid_descriptor),
    .bDescriptorType = HID_DT_HID,
    .bcdHID = 0x0111,
    .bNumDescriptors = 1,
    .desc = {{.bDescriptorType = HID_DT_REPORT, .wDescriptorLength = sizeof(hid_generic_report_descriptor)}},
};

static const struct usb_endpoint_descriptor hid_kbd_eps[] = {{
    .bLength = USB_DT_ENDPOINT_SIZE,
    .bDescriptorType = USB_DT_ENDPOINT,
    .bEndpointAddress = EP_HID_KBD_IN,
    .bmAttributes = USB_ENDPOINT_ATTR_INTERRUPT,
    .wMaxPacketSize = 9,
    .bInterval = 1,
}};

static const struct usb_endpoint_descriptor hid_mouse_eps[] = {{
    .bLength = USB_DT_ENDPOINT_SIZE,
    .bDescriptorType = USB_DT_ENDPOINT,
    .bEndpointAddress = EP_HID_MOUSE_IN,
    .bmAttributes = USB_ENDPOINT_ATTR_INTERRUPT,
    .wMaxPacketSize = 5,
    .bInterval = 1,
}};

static const struct usb_endpoint_descriptor hid_generic_eps[] = {
    {
        .bLength = USB_DT_ENDPOINT_SIZE,
        .bDescriptorType = USB_DT_ENDPOINT,
        .bEndpointAddress = EP_HID_GENERIC_IN,
        .bmAttributes = USB_ENDPOINT_ATTR_INTERRUPT,
        .wMaxPacketSize = HID_GENERIC_SIZE + 1,
        .bInterval = 1,
    },
    {
        .bLength = USB_DT_ENDPOINT_SIZE,
        .bDescriptorType = USB_DT_ENDPOINT,
        .bEndpointAddress = EP_HID_GENERIC_OUT,
        .bmAttributes = USB_ENDPOINT_ATTR_INTERRUPT,
        .wMaxPacketSize = HID_GENERIC_SIZE + 1,
        .bInterval = 1,
    },
};

static const struct usb_interface_descriptor if_desc[] = {
    {.bLength = USB_DT_INTERFACE_SIZE,
     .bDescriptorType = USB_DT_INTERFACE,
     .bInterfaceNumber = 0,
     .bNumEndpoints = 1,
     .bInterfaceClass = USB_CLASS_CDC,
     .bInterfaceSubClass = USB_CDC_SUBCLASS_ACM,
     .bInterfaceProtocol = USB_CDC_PROTOCOL_AT,
     .endpoint = cdc_comm_endpoints,
     .extra = &cdc_functional_descriptors,
     .extralen = sizeof(cdc_functional_descriptors)},
    {.bLength = USB_DT_INTERFACE_SIZE,
     .bDescriptorType = USB_DT_INTERFACE,
     .bInterfaceNumber = 1,
     .bNumEndpoints = 2,
     .bInterfaceClass = USB_CLASS_DATA,
     .endpoint = cdc_data_endpoints},
    {.bLength = USB_DT_INTERFACE_SIZE,
     .bDescriptorType = USB_DT_INTERFACE,
     .bInterfaceNumber = 2,
     .bNumEndpoints = 1,
     .bInterfaceClass = USB_CLASS_HID,
     .bInterfaceSubClass = 1,
     .bInterfaceProtocol = 1,
     .endpoint = hid_kbd_eps,
     .extra = &hid_kbd_desc,
     .extralen = sizeof(hid_kbd_desc)},
    {.bLength = USB_DT_INTERFACE_SIZE,
     .bDescriptorType = USB_DT_INTERFACE,
     .bInterfaceNumber = 3,
     .bNumEndpoints = 1,
     .bInterfaceClass = USB_CLASS_HID,
     .bInterfaceSubClass = 1,
     .bInterfaceProtocol = 2,
     .endpoint = hid_mouse_eps,
     .extra = &hid_mouse_desc,
     .extralen = sizeof(hid_mouse_desc)},
    {.bLength = USB_DT_INTERFACE_SIZE,
     .bDescriptorType = USB_DT_INTERFACE,
     .bInterfaceNumber = 4,
     .bNumEndpoints = 2,
     .bInterfaceClass = USB_CLASS_HID,
     .endpoint = hid_generic_eps,
     .extra = &hid_generic_desc,
     .extralen = sizeof(hid_generic_desc)},
};

static const struct usb_interface ifaces[] = {{.num_altsetting = 5, .altsetting = if_desc, .iface_assoc = &cdc_iad}};

static const struct usb_config_descriptor cfg = {
    .bLength = USB_DT_CONFIGURATION_SIZE,
    .bDescriptorType = USB_DT_CONFIGURATION,
    .bNumInterfaces = 5,
    .bConfigurationValue = 1,
    .bmAttributes = 0x80,
    .bMaxPower = 0x32,
    .interface = ifaces,
};

static const char *const usb_strings[] = {
    "Template Vendor",
    "STM32 USB CDC+HID Composite",
    g_serial_string,
};

static bool cdc_ring_push(uint8_t byte)
{
    if (g_cdc_rx_count >= CDC_RX_RING_SIZE) {
        return false;
    }

    g_cdc_rx_ring[g_cdc_rx_head] = byte;
    g_cdc_rx_head = (g_cdc_rx_head + 1U) % CDC_RX_RING_SIZE;
    g_cdc_rx_count++;
    return true;
}

static bool cdc_ring_pop(uint8_t *byte)
{
    if (g_cdc_rx_count == 0U) {
        return false;
    }

    *byte = g_cdc_rx_ring[g_cdc_rx_tail];
    g_cdc_rx_tail = (g_cdc_rx_tail + 1U) % CDC_RX_RING_SIZE;
    g_cdc_rx_count--;
    return true;
}

static void cdc_out_cb(usbd_device *dev, uint8_t ep)
{
    (void)ep;
    uint8_t buf[CDC_DATA_SIZE];
    const int len = usbd_ep_read_packet(dev, EP_CDC_OUT, buf, sizeof(buf));
    for (int i = 0; i < len; ++i) {
        (void)cdc_ring_push(buf[i]);
    }
}

static enum usbd_request_return_codes ctrl_cb(usbd_device *dev,
                                              struct usb_setup_data *req,
                                              uint8_t **buf,
                                              uint16_t *len,
                                              void (**complete)(usbd_device *, struct usb_setup_data *))
{
    (void)dev;
    (void)complete;

    if ((req->bmRequestType == 0x21U) && (req->bRequest == USB_CDC_REQ_SET_CONTROL_LINE_STATE)) {
        return USBD_REQ_HANDLED;
    }

    if ((req->bmRequestType == 0x21U) && (req->bRequest == USB_CDC_REQ_SET_LINE_CODING)) {
        return (*len >= sizeof(struct usb_cdc_line_coding)) ? USBD_REQ_HANDLED : USBD_REQ_NOTSUPP;
    }

    if ((req->bmRequestType == 0x81U) && (req->bRequest == USB_REQ_GET_DESCRIPTOR) && ((req->wValue >> 8) == HID_DT_REPORT)) {
        switch (req->wIndex & 0xFFU) {
        case 2:
            *buf = (uint8_t *)hid_keyboard_report_descriptor;
            *len = sizeof(hid_keyboard_report_descriptor);
            return USBD_REQ_HANDLED;
        case 3:
            *buf = (uint8_t *)hid_mouse_report_descriptor;
            *len = sizeof(hid_mouse_report_descriptor);
            return USBD_REQ_HANDLED;
        case 4:
            *buf = (uint8_t *)hid_generic_report_descriptor;
            *len = sizeof(hid_generic_report_descriptor);
            return USBD_REQ_HANDLED;
        default:
            break;
        }
    }

    if ((req->bmRequestType == 0x21U) && (req->bRequest == HID_REQ_SET_IDLE)) {
        return USBD_REQ_HANDLED;
    }

    return USBD_REQ_NEXT_CALLBACK;
}

static void set_cfg_cb(usbd_device *dev, uint16_t cfg_value)
{
    (void)cfg_value;
    usbd_ep_setup(dev, EP_CDC_NOTIFY, USB_ENDPOINT_ATTR_INTERRUPT, 16, 0);
    usbd_ep_setup(dev, EP_CDC_OUT, USB_ENDPOINT_ATTR_BULK, CDC_DATA_SIZE, cdc_out_cb);
    usbd_ep_setup(dev, EP_CDC_IN, USB_ENDPOINT_ATTR_BULK, CDC_DATA_SIZE, 0);

    usbd_ep_setup(dev, EP_HID_KBD_IN, USB_ENDPOINT_ATTR_INTERRUPT, 9, 0);
    usbd_ep_setup(dev, EP_HID_MOUSE_IN, USB_ENDPOINT_ATTR_INTERRUPT, 5, 0);
    usbd_ep_setup(dev, EP_HID_GENERIC_IN, USB_ENDPOINT_ATTR_INTERRUPT, HID_GENERIC_SIZE + 1U, 0);
    usbd_ep_setup(dev, EP_HID_GENERIC_OUT, USB_ENDPOINT_ATTR_INTERRUPT, HID_GENERIC_SIZE + 1U, 0);

    usbd_register_control_callback(dev,
                                  USB_REQ_TYPE_STANDARD | USB_REQ_TYPE_INTERFACE,
                                  USB_REQ_TYPE_TYPE | USB_REQ_TYPE_RECIPIENT,
                                  ctrl_cb);
    usbd_register_control_callback(dev,
                                  USB_REQ_TYPE_CLASS | USB_REQ_TYPE_INTERFACE,
                                  USB_REQ_TYPE_TYPE | USB_REQ_TYPE_RECIPIENT,
                                  ctrl_cb);

    g_configured = true;
}

static bool cdc_available(void *ctx)
{
    (void)ctx;
    return g_configured && (g_cdc_rx_count > 0U);
}

static size_t cdc_read(void *ctx, uint8_t *data, size_t max_len)
{
    (void)ctx;
    size_t i = 0U;
    for (; i < max_len; ++i) {
        if (!cdc_ring_pop(&data[i])) {
            break;
        }
    }
    return i;
}

static bool cdc_write(void *ctx, const uint8_t *data, size_t len)
{
    (void)ctx;
    if (!g_configured || (len == 0U)) {
        return false;
    }

    return usbd_ep_write_packet(g_usb_dev, EP_CDC_IN, data, len) == (int)len;
}

static bool hid_kbd_send(void *ctx, const uint8_t report[8])
{
    (void)ctx;
    uint8_t packet[9];
    packet[0] = HID_KBD_REPORT_ID;
    memcpy(&packet[1], report, 8);
    return g_configured && (usbd_ep_write_packet(g_usb_dev, EP_HID_KBD_IN, packet, sizeof(packet)) == (int)sizeof(packet));
}

static bool hid_mouse_send(void *ctx, const uint8_t report[4])
{
    (void)ctx;
    uint8_t packet[5];
    packet[0] = HID_MOUSE_REPORT_ID;
    memcpy(&packet[1], report, 4);
    return g_configured && (usbd_ep_write_packet(g_usb_dev, EP_HID_MOUSE_IN, packet, sizeof(packet)) == (int)sizeof(packet));
}

void usb_composite_init(void)
{
    uint32_t uid[3];
    desig_get_unique_id((uint8_t *)uid);
    (void)snprintf(g_serial_string, sizeof(g_serial_string), "%08lX%08lX%08lX", uid[0], uid[1], uid[2]);

    g_cdc_rx_head = 0U;
    g_cdc_rx_tail = 0U;
    g_cdc_rx_count = 0U;
    g_configured = false;

#if defined(STM32F1)
    g_usb_dev = usbd_init(&st_usbfs_v1_usb_driver, &dev, &cfg, usb_strings, 3, g_control_buffer, sizeof(g_control_buffer));
#elif defined(STM32F4)
    g_usb_dev = usbd_init(&otgfs_usb_driver, &dev, &cfg, usb_strings, 3, g_control_buffer, sizeof(g_control_buffer));
#else
#error Unsupported MCU family
#endif

    usbd_register_set_config_callback(g_usb_dev, set_cfg_cb);
}

void usb_composite_poll(void)
{
    usbd_poll(g_usb_dev);
}

byte_stream_if_t usb_cdc_as_stream(void)
{
    byte_stream_if_t stream = {
        .available = cdc_available,
        .read = cdc_read,
        .write = cdc_write,
        .ctx = 0,
    };
    return stream;
}

hid_keyboard_if_t usb_hid_keyboard_as_if(void)
{
    hid_keyboard_if_t iface = {
        .send_report = hid_kbd_send,
        .ctx = 0,
    };
    return iface;
}

hid_mouse_if_t usb_hid_mouse_as_if(void)
{
    hid_mouse_if_t iface = {
        .send_report = hid_mouse_send,
        .ctx = 0,
    };
    return iface;
}

bool usb_hid_generic_send(const uint8_t *report, size_t len)
{
    if (!g_configured || (report == 0) || (len == 0U) || (len > HID_GENERIC_SIZE)) {
        return false;
    }

    uint8_t packet[HID_GENERIC_SIZE + 1U] = {0};
    packet[0] = HID_GENERIC_REPORT_ID;
    memcpy(&packet[1], report, len);

    return usbd_ep_write_packet(g_usb_dev, EP_HID_GENERIC_IN, packet, len + 1U) == (int)(len + 1U);
}
