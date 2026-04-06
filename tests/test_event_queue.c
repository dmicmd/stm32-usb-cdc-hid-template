#include <assert.h>

#include "core/event_queue.h"

int main(void)
{
    app_event_t storage[2];
    event_queue_t q;
    event_queue_init(&q, storage, 2U);

    app_event_t e1 = {.type = EVENT_UART_RX};
    e1.data.uart_rx.byte = 0x11;
    app_event_t e2 = {.type = EVENT_UART_RX};
    e2.data.uart_rx.byte = 0x22;

    assert(event_queue_push(&q, &e1));
    assert(event_queue_push(&q, &e2));
    assert(!event_queue_push(&q, &e2));
    assert(event_queue_size(&q) == 2U);

    app_event_t out = {0};
    assert(event_queue_pop(&q, &out));
    assert(out.data.uart_rx.byte == 0x11);
    assert(event_queue_pop(&q, &out));
    assert(out.data.uart_rx.byte == 0x22);
    assert(event_queue_is_empty(&q));

    return 0;
}
