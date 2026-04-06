#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "services/svc_bridge_uart_cdc.h"

typedef struct {
    uint8_t rx[32];
    size_t rx_len;
    size_t rx_pos;
    uint8_t tx[32];
    size_t tx_len;
} fake_stream_t;

static bool fake_available(void *ctx)
{
    fake_stream_t *s = (fake_stream_t *)ctx;
    return s->rx_pos < s->rx_len;
}

static size_t fake_read(void *ctx, uint8_t *data, size_t max_len)
{
    fake_stream_t *s = (fake_stream_t *)ctx;
    size_t n = 0U;
    while ((n < max_len) && (s->rx_pos < s->rx_len)) {
        data[n++] = s->rx[s->rx_pos++];
    }
    return n;
}

static bool fake_write(void *ctx, const uint8_t *data, size_t len)
{
    fake_stream_t *s = (fake_stream_t *)ctx;
    if ((s->tx_len + len) > sizeof(s->tx)) {
        return false;
    }
    memcpy(&s->tx[s->tx_len], data, len);
    s->tx_len += len;
    return true;
}

int main(void)
{
    fake_stream_t uart = {.rx = {0x10, 0x11, 0x12}, .rx_len = 3};
    fake_stream_t cdc = {.rx = {0xA0, 0xA1}, .rx_len = 2};

    byte_stream_if_t uart_if = {.available = fake_available, .read = fake_read, .write = fake_write, .ctx = &uart};
    byte_stream_if_t cdc_if = {.available = fake_available, .read = fake_read, .write = fake_write, .ctx = &cdc};

    svc_bridge_uart_cdc_t svc;
    svc_bridge_uart_cdc_init(&svc, uart_if, cdc_if);
    svc_bridge_uart_cdc_process(&svc);

    assert(cdc.tx_len == 3U);
    assert(cdc.tx[0] == 0x10 && cdc.tx[1] == 0x11 && cdc.tx[2] == 0x12);
    assert(uart.tx_len == 2U);
    assert(uart.tx[0] == 0xA0 && uart.tx[1] == 0xA1);

    return 0;
}
