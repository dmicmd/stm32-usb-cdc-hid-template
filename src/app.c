#include "app.h"

#include "services/svc_bridge_uart_cdc.h"
#include "services/svc_ps2_to_hid.h"
#include "usb_composite.h"

#include "drivers/uart_ring.h"

static svc_bridge_uart_cdc_t g_bridge;
static svc_ps2_to_hid_t g_ps2_to_hid;

static uint8_t g_uart_rx_storage[128];
static uint8_t g_uart_tx_storage[128];
static uart_ring_t g_uart;

bool app_post_event(app_context_t *ctx, const app_event_t *event)
{
    if ((ctx == 0) || (ctx->queue == 0)) {
        return false;
    }

    return event_queue_push(ctx->queue, event);
}

void app_init(app_context_t *ctx)
{
    (void)ctx;

    uart_ring_init(
        &g_uart,
        g_uart_rx_storage,
        sizeof(g_uart_rx_storage),
        g_uart_tx_storage,
        sizeof(g_uart_tx_storage));

    svc_bridge_uart_cdc_init(&g_bridge, uart_ring_as_stream(&g_uart), usb_cdc_as_stream());
    svc_ps2_to_hid_init(&g_ps2_to_hid, usb_hid_keyboard_as_if(), usb_hid_mouse_as_if());
}

void app_process(app_context_t *ctx)
{
    svc_bridge_uart_cdc_process(&g_bridge);

    if ((ctx == 0) || (ctx->queue == 0)) {
        return;
    }

    app_event_t event;
    while (event_queue_pop(ctx->queue, &event)) {
        if ((event.type == EVENT_PS2_KBD_SCANCODE) || (event.type == EVENT_PS2_MOUSE_PACKET)) {
            svc_ps2_to_hid_handle_event(&g_ps2_to_hid, &event);
        }
    }
}
