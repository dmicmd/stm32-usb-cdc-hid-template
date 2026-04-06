#ifndef SERVICES_SVC_BRIDGE_UART_CDC_H
#define SERVICES_SVC_BRIDGE_UART_CDC_H

#include <stddef.h>
#include <stdint.h>

#include "core/interfaces.h"

typedef struct {
    byte_stream_if_t uart;
    byte_stream_if_t cdc;
    uint8_t scratch[64];
} svc_bridge_uart_cdc_t;

void svc_bridge_uart_cdc_init(svc_bridge_uart_cdc_t *svc, byte_stream_if_t uart, byte_stream_if_t cdc);
void svc_bridge_uart_cdc_process(svc_bridge_uart_cdc_t *svc);

#endif /* SERVICES_SVC_BRIDGE_UART_CDC_H */
