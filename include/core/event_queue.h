#ifndef CORE_EVENT_QUEUE_H
#define CORE_EVENT_QUEUE_H

#include <stdbool.h>
#include <stddef.h>

#include "core/events.h"

typedef struct {
    app_event_t *buffer;
    size_t capacity;
    size_t head;
    size_t tail;
    size_t count;
} event_queue_t;

void event_queue_init(event_queue_t *queue, app_event_t *storage, size_t capacity);
bool event_queue_push(event_queue_t *queue, const app_event_t *event);
bool event_queue_pop(event_queue_t *queue, app_event_t *event);
bool event_queue_is_empty(const event_queue_t *queue);
size_t event_queue_size(const event_queue_t *queue);

#endif /* CORE_EVENT_QUEUE_H */
