#ifndef CORE_INTERFACES_H
#define CORE_INTERFACES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    bool (*available)(void *ctx);
    size_t (*read)(void *ctx, uint8_t *data, size_t max_len);
    bool (*write)(void *ctx, const uint8_t *data, size_t len);
    void *ctx;
} byte_stream_if_t;

typedef struct {
    bool (*send_report)(void *ctx, const uint8_t report[8]);
    void *ctx;
} hid_keyboard_if_t;

typedef struct {
    bool (*send_report)(void *ctx, const uint8_t report[4]);
    void *ctx;
} hid_mouse_if_t;

#endif /* CORE_INTERFACES_H */
