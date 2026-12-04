/// @file
/// @brief Drives the console UART. The driver is interrupt-driven and buffers data in both directions
///
/// The driver does not depend on the RTOS. A task that needs to sleep until data arrives registers a callback and
/// signals itself from that callback

#ifndef UART_H_
#define UART_H_

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// @brief Callback that is called when received bytes are waiting for uart_read()
/// @warning The callback runs in interrupt context
typedef void (*uart_rx_callback_t)(void);

/// @brief Configures the pins and the UART and enables its interrupt
/// @return false if the driver could not be set up
bool uart_init(void);

/// @brief Sets the function that is called after bytes have been received. Passing NULL removes the callback
void uart_set_rx_callback(uart_rx_callback_t callback);

/// @brief Queues bytes for transmission without blocking
/// @return The number of bytes queued. This is less than length when the transmit buffer is full
/// @warning Only one writer may call this function at a time. The callers must serialise their access
size_t uart_write(const uint8_t *data, size_t length);

/// @brief Takes received bytes out of the receive buffer
/// @return The number of bytes copied to data, or 0 when no bytes are waiting
/// @warning Only one reader may call this function at a time
size_t uart_read(uint8_t *data, size_t maxLength);

#endif // UART_H_
