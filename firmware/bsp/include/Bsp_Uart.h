/// @file
/// @brief Interrupt-driven, ring-buffered console UART driver (RTOS-agnostic)
///
/// Tasks blocking on RX register an ISR callback via Bsp_Uart_SetRxCallback() to signal themselves

#ifndef BSP_UART_H_
#define BSP_UART_H_

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// @brief RX notification callback invoked when bytes enter the RX ring
/// @warning Runs in ISR context
typedef void (*Bsp_Uart_RxCallback_t)(void);

/// @brief Initialize rings, GPIO alternate functions, USART 8N1 config, and RXNE interrupt
/// @return false on ring buffer init failure
bool Bsp_Uart_Init(void);

/// @brief USART ISR handler (RXNE/TXE ring transfer and ORE/FE/NE handling)
/// @warning Called exclusively from the board's USART vector in Bsp_Interrupts.c
void Bsp_Uart_IrqHandler(void);

/// @brief Register or clear (NULL) the RX ISR callback
void Bsp_Uart_SetRxCallback(Bsp_Uart_RxCallback_t callback);

/// @brief Non-blocking enqueue into the TX ring buffer
/// @return Bytes queued (may be < length if TX ring is full)
/// @warning Single writer only; callers must serialize access
size_t Bsp_Uart_Write(const uint8_t *data, size_t length);

/// @brief Synchronous polled TX bypassing the TX ring and TXE interrupt
/// @warning Use only when Bsp_Uart_Write() is inactive (e.g., pre-scheduler startup or fatal drain)
void Bsp_Uart_WritePolled(const uint8_t *data, size_t length);

/// @brief Non-blocking read from the RX ring buffer
/// @return Bytes copied (0 if empty)
/// @warning Single reader only
size_t Bsp_Uart_Read(uint8_t *data, size_t maxLength);

/// @brief Check whether the TX ring is empty and the last byte has left the shift register
bool Bsp_Uart_IsTxIdle(void);

#endif // BSP_UART_H_
