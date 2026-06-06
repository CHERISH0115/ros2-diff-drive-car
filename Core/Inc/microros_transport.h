#ifndef __MICROROS_TRANSPORT_H
#define __MICROROS_TRANSPORT_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define UART_RX_BUF_SIZE  2048

void transport_init(void);
void transport_rx_callback(uint8_t byte);

bool serial_transport_open(void *transport);
bool serial_transport_close(void *transport);
size_t serial_transport_write(void *transport, const uint8_t *buf, size_t len, uint8_t *err);
size_t serial_transport_read(void *transport, uint8_t *buf, size_t len, int timeout_ms, uint8_t *err);

#endif
