/// @file
/// @brief Drives the console UART. The driver is interrupt-driven and buffers data in both directions
///
/// The driver does not depend on the RTOS. A task that needs to sleep until data arrives registers a callback and
/// signals itself from that callback

#ifndef BSP_UART_H_
#define BSP_UART_H_

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// @brief Callback that is called when received bytes are waiting for Bsp_Uart_Read()
/// @warning The callback runs in interrupt context
typedef void (*Bsp_Uart_RxCallback_t)(void);

/// @brief Configures the pins and the UART and enables its receive interrupt source
/// @return false if the driver could not be set up
bool Bsp_Uart_Init(void);

/// @brief Moves a received byte into the receive buffer and the next byte to send out of the transmit buffer
/// @warning This function runs in interrupt context. Only the UART interrupt handler of the board calls it
void Bsp_Uart_IrqHandler(void);

/// @brief Sets the function that is called after bytes have been received. Passing NULL removes the callback
void Bsp_Uart_SetRxCallback(Bsp_Uart_RxCallback_t callback);

/// @brief Queues bytes for transmission without blocking
/// @return The number of bytes queued. This is less than length when the transmit buffer is full
/// @warning Only one writer may call this function at a time. The callers must serialise their access
size_t Bsp_Uart_Write(const uint8_t *data, size_t length);

/// @brief Sends bytes by polling the UART, without the transmit buffer and without the transmit interrupt
/// @warning Use this function only while nothing is queued with Bsp_Uart_Write(), for example before the
/// scheduler runs. It blocks until the last byte has been handed to the UART
void Bsp_Uart_WritePolled(const uint8_t *data, size_t length);

/// @brief Takes received bytes out of the receive buffer
/// @return The number of bytes copied to data, or 0 when no bytes are waiting
/// @warning Only one reader may call this function at a time
size_t Bsp_Uart_Read(uint8_t *data, size_t maxLength);

#endif // BSP_UART_H_
