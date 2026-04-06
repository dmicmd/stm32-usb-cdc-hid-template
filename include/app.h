#ifndef APP_H
#define APP_H

#include <stdbool.h>

#include "core/event_queue.h"

typedef struct {
    event_queue_t *queue;
} app_context_t;

void app_init(app_context_t *ctx);
void app_process(app_context_t *ctx);
bool app_post_event(app_context_t *ctx, const app_event_t *event);

#endif /* APP_H */
