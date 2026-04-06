#include "core/event_queue.h"

void event_queue_init(event_queue_t *queue, app_event_t *storage, size_t capacity)
{
    queue->buffer = storage;
    queue->capacity = capacity;
    queue->head = 0U;
    queue->tail = 0U;
    queue->count = 0U;
}

bool event_queue_push(event_queue_t *queue, const app_event_t *event)
{
    if ((queue == 0) || (event == 0) || (queue->count >= queue->capacity)) {
        return false;
    }

    queue->buffer[queue->head] = *event;
    queue->head = (queue->head + 1U) % queue->capacity;
    queue->count++;
    return true;
}

bool event_queue_pop(event_queue_t *queue, app_event_t *event)
{
    if ((queue == 0) || (event == 0) || (queue->count == 0U)) {
        return false;
    }

    *event = queue->buffer[queue->tail];
    queue->tail = (queue->tail + 1U) % queue->capacity;
    queue->count--;
    return true;
}

bool event_queue_is_empty(const event_queue_t *queue)
{
    return (queue == 0) || (queue->count == 0U);
}

size_t event_queue_size(const event_queue_t *queue)
{
    return (queue == 0) ? 0U : queue->count;
}
