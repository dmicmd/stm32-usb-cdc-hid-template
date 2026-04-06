#ifndef DRIVERS_UART_RING_H
#define DRIVERS_UART_RING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "core/interfaces.h"

typedef struct {
    uint8_t *rx_buf;
    size_t rx_capacity;
    size_t rx_head;
    size_t rx_tail;
    size_t rx_count;

    uint8_t *tx_buf;
    size_t tx_capacity;
    size_t tx_head;
    size_t tx_tail;
    size_t tx_count;
} uart_ring_t;

void uart_ring_init(uart_ring_t *uart,
                    uint8_t *rx_storage,
                    size_t rx_capacity,
                    uint8_t *tx_storage,
                    size_t tx_capacity);

bool uart_ring_isr_push_rx(uart_ring_t *uart, uint8_t byte);
bool uart_ring_pop_tx(uart_ring_t *uart, uint8_t *byte);

bool uart_ring_available(void *ctx);
size_t uart_ring_read(void *ctx, uint8_t *data, size_t max_len);
bool uart_ring_write(void *ctx, const uint8_t *data, size_t len);

byte_stream_if_t uart_ring_as_stream(uart_ring_t *uart);

#endif /* DRIVERS_UART_RING_H */
