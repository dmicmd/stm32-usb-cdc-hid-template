#include "drivers/uart_ring.h"

static bool push(uint8_t *buf, size_t cap, size_t *head, size_t *count, uint8_t byte)
{
    if (*count >= cap) {
        return false;
    }

    buf[*head] = byte;
    *head = (*head + 1U) % cap;
    (*count)++;
    return true;
}

static bool pop(uint8_t *buf, size_t cap, size_t *tail, size_t *count, uint8_t *byte)
{
    if (*count == 0U) {
        return false;
    }

    *byte = buf[*tail];
    *tail = (*tail + 1U) % cap;
    (*count)--;
    return true;
}

void uart_ring_init(uart_ring_t *uart,
                    uint8_t *rx_storage,
                    size_t rx_capacity,
                    uint8_t *tx_storage,
                    size_t tx_capacity)
{
    uart->rx_buf = rx_storage;
    uart->rx_capacity = rx_capacity;
    uart->rx_head = 0U;
    uart->rx_tail = 0U;
    uart->rx_count = 0U;

    uart->tx_buf = tx_storage;
    uart->tx_capacity = tx_capacity;
    uart->tx_head = 0U;
    uart->tx_tail = 0U;
    uart->tx_count = 0U;
}

bool uart_ring_isr_push_rx(uart_ring_t *uart, uint8_t byte)
{
    return push(uart->rx_buf, uart->rx_capacity, &uart->rx_head, &uart->rx_count, byte);
}

bool uart_ring_pop_tx(uart_ring_t *uart, uint8_t *byte)
{
    return pop(uart->tx_buf, uart->tx_capacity, &uart->tx_tail, &uart->tx_count, byte);
}

bool uart_ring_available(void *ctx)
{
    uart_ring_t *uart = (uart_ring_t *)ctx;
    return (uart->rx_count > 0U);
}

size_t uart_ring_read(void *ctx, uint8_t *data, size_t max_len)
{
    uart_ring_t *uart = (uart_ring_t *)ctx;
    size_t n = 0U;
    while ((n < max_len) && pop(uart->rx_buf, uart->rx_capacity, &uart->rx_tail, &uart->rx_count, &data[n])) {
        n++;
    }
    return n;
}

bool uart_ring_write(void *ctx, const uint8_t *data, size_t len)
{
    uart_ring_t *uart = (uart_ring_t *)ctx;
    for (size_t i = 0U; i < len; ++i) {
        if (!push(uart->tx_buf, uart->tx_capacity, &uart->tx_head, &uart->tx_count, data[i])) {
            return false;
        }
    }
    return true;
}

byte_stream_if_t uart_ring_as_stream(uart_ring_t *uart)
{
    byte_stream_if_t stream = {
        .available = uart_ring_available,
        .read = uart_ring_read,
        .write = uart_ring_write,
        .ctx = uart,
    };
    return stream;
}
