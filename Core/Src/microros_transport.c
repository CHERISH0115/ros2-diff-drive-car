#include "microros_transport.h"
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"

static volatile uint8_t rx_buf[UART_RX_BUF_SIZE];
static volatile uint16_t rx_head;
static volatile uint16_t rx_tail;

void transport_init(void)
{
    rx_head = 0;
    rx_tail = 0;
}

void transport_rx_callback(uint8_t byte)
{
    uint16_t next = (rx_head + 1) % UART_RX_BUF_SIZE;
    if (next != rx_tail) {
        rx_buf[rx_head] = byte;
        rx_head = next;
    }
}

static uint16_t rx_available(void)
{
    return (rx_head - rx_tail + UART_RX_BUF_SIZE) % UART_RX_BUF_SIZE;
}

static uint8_t rx_read_byte(void)
{
    uint8_t b = rx_buf[rx_tail];
    rx_tail = (rx_tail + 1) % UART_RX_BUF_SIZE;
    return b;
}

bool serial_transport_open(void *transport)
{
    (void)transport;
    return true;
}

bool serial_transport_close(void *transport)
{
    (void)transport;
    return true;
}

size_t serial_transport_write(void *transport, const uint8_t *buf, size_t len, uint8_t *err)
{
    (void)transport;
    HAL_StatusTypeDef status = HAL_UART_Transmit(&huart2, (uint8_t *)buf, (uint16_t)len, 100);
    if (status == HAL_OK) {
        *err = 0;
        return len;
    }
    *err = 1;
    return 0;
}

size_t serial_transport_read(void *transport, uint8_t *buf, size_t len, int timeout_ms, uint8_t *err)
{
    (void)transport;
    TickType_t start = xTaskGetTickCount();
    TickType_t deadline = start + pdMS_TO_TICKS(timeout_ms);
    size_t read = 0;

    while (read < len) {
        if (rx_available() > 0) {
            buf[read++] = rx_read_byte();
        } else {
            if (xTaskGetTickCount() >= deadline) break;
            vTaskDelay(1);
        }
    }

    *err = (read > 0) ? 0 : 1;
    return read;
}
