#include "services/svc_bridge_uart_cdc.h"

void svc_bridge_uart_cdc_init(svc_bridge_uart_cdc_t *svc, byte_stream_if_t uart, byte_stream_if_t cdc)
{
    svc->uart = uart;
    svc->cdc = cdc;
}

static void pump(byte_stream_if_t from, byte_stream_if_t to, uint8_t *scratch, size_t size)
{
    if ((from.available == 0) || (from.read == 0) || (to.write == 0)) {
        return;
    }

    if (!from.available(from.ctx)) {
        return;
    }

    size_t n = from.read(from.ctx, scratch, size);
    if (n > 0U) {
        (void)to.write(to.ctx, scratch, n);
    }
}

void svc_bridge_uart_cdc_process(svc_bridge_uart_cdc_t *svc)
{
    pump(svc->uart, svc->cdc, svc->scratch, sizeof(svc->scratch));
    pump(svc->cdc, svc->uart, svc->scratch, sizeof(svc->scratch));
}
