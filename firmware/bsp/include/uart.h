/// @file
/// @brief Console UART: interrupt-driven, buffered in both directions
///
/// The driver has no RTOS dependency. A task that wants to sleep until data arrives registers a callback and
/// signals itself from it

#ifndef UART_H_
#define UART_H_

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// @brief Called when received bytes are waiting for uart_read()
/// @warning Runs in interrupt context
typedef void (*uart_rx_callback_t)(void);

/// @brief Configures the pins and the UART and enables its interrupt
/// @return false when the driver could not be set up
bool uart_init(void);

/// @brief Sets the function called after bytes were received. NULL removes it
void uart_set_rx_callback(uart_rx_callback_t callback);

/// @brief Queues bytes for transmission without blocking
/// @return Number of bytes queued, less than length when the transmit buffer is full
/// @warning One writer at a time. Callers serialise their access
size_t uart_write(const uint8_t *data, size_t length);

/// @brief Takes received bytes out of the receive buffer
/// @return Number of bytes copied to data, 0 when nothing is waiting
/// @warning One reader at a time
size_t uart_read(uint8_t *data, size_t maxLength);

/// @brief Sends a string by polling, bypassing the transmit buffer
/// @warning Only for the fault path with interrupts masked. Does nothing before uart_init()
void uart_write_blocking(const char *text);

#endif // UART_H_
