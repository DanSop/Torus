/// @file
/// @brief STM32H7 LL console UART driver backed by SPSC RX/TX ring buffers

// Own header
#include "Bsp_Uart.h"

// Board wiring
#include "Bsp_Board.h"

// Utilities
#include "Util_RingBuffer.h"

// Vendor HAL and LL drivers
#include "stm32h7xx_hal.h"
#include "stm32h7xx_ll_usart.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Must be powers of two for Util_RingBuffer
#define RX_BUFFER_SIZE 256U
#define TX_BUFFER_SIZE 2048U

// ---- Private variables ----

static uint8_t g_rxStorage[RX_BUFFER_SIZE];
static uint8_t g_txStorage[TX_BUFFER_SIZE];

// Shared between task context and USART ISR
static Util_RingBuffer_t g_rxRing;
static Util_RingBuffer_t g_txRing;
static volatile uint32_t g_rxDroppedBytes; // Incremented on ORE or RX ring overflow
static volatile Bsp_Uart_RxCallback_t g_rxCallback;

// ---- Public functions ----

void Bsp_Uart_IrqHandler(void)
{
    // Snapshot once so NULL check and call see the same pointer
    Bsp_Uart_RxCallback_t callback = g_rxCallback;
    bool hasNewData                = false;
    uint8_t value                  = 0U;

    // ORE keeps the interrupt pending until cleared
    if (LL_USART_IsActiveFlag_ORE(BSP_BOARD_CONSOLE_USART) != 0U)
    {
        LL_USART_ClearFlag_ORE(BSP_BOARD_CONSOLE_USART);
        g_rxDroppedBytes++;
    }

    // Clear latched framing/noise flags; keep received byte visible on console
    LL_USART_ClearFlag_FE(BSP_BOARD_CONSOLE_USART);
    LL_USART_ClearFlag_NE(BSP_BOARD_CONSOLE_USART);

    if (LL_USART_IsActiveFlag_RXNE_RXFNE(BSP_BOARD_CONSOLE_USART) != 0U)
    {
        value = LL_USART_ReceiveData8(BSP_BOARD_CONSOLE_USART);

        if (Util_RingBuffer_Push(&g_rxRing, value))
        {
            hasNewData = true;
        }
        else
        {
            g_rxDroppedBytes++;
        }
    }

    if ((LL_USART_IsEnabledIT_TXE_TXFNF(BSP_BOARD_CONSOLE_USART) != 0U) &&
        (LL_USART_IsActiveFlag_TXE_TXFNF(BSP_BOARD_CONSOLE_USART) != 0U))
    {
        if (Util_RingBuffer_Pop(&g_txRing, &value))
        {
            LL_USART_TransmitData8(BSP_BOARD_CONSOLE_USART, value);
        }
        else
        {
            LL_USART_DisableIT_TXE_TXFNF(BSP_BOARD_CONSOLE_USART);
        }
    }

    if (hasNewData && (callback != NULL))
    {
        callback();
    }
}

bool Bsp_Uart_Init(void)
{
    GPIO_InitTypeDef pinConfig = {0};

    if (!Util_RingBuffer_Init(&g_rxRing, g_rxStorage, RX_BUFFER_SIZE)) return false;
    if (!Util_RingBuffer_Init(&g_txRing, g_txStorage, TX_BUFFER_SIZE)) return false;

    BSP_BOARD_CONSOLE_PORT_CLOCK_ENABLE();
    BSP_BOARD_CONSOLE_CLOCK_ENABLE();

    pinConfig.Pin       = BSP_BOARD_CONSOLE_TX_PIN | BSP_BOARD_CONSOLE_RX_PIN;
    pinConfig.Mode      = GPIO_MODE_AF_PP;
    pinConfig.Pull      = GPIO_PULLUP;
    pinConfig.Speed     = GPIO_SPEED_FREQ_LOW;
    pinConfig.Alternate = BSP_BOARD_CONSOLE_PIN_FUNCTION;
    HAL_GPIO_Init(BSP_BOARD_CONSOLE_PORT, &pinConfig);

    LL_USART_Disable(BSP_BOARD_CONSOLE_USART);
    LL_USART_SetTransferDirection(BSP_BOARD_CONSOLE_USART, LL_USART_DIRECTION_TX_RX);
    LL_USART_ConfigCharacter(BSP_BOARD_CONSOLE_USART, LL_USART_DATAWIDTH_8B, LL_USART_PARITY_NONE, LL_USART_STOPBITS_1);
    LL_USART_SetBaudRate(BSP_BOARD_CONSOLE_USART, BSP_BOARD_CONSOLE_CLOCK_HZ(), LL_USART_PRESCALER_DIV1,
                         LL_USART_OVERSAMPLING_16, BSP_BOARD_CONSOLE_BAUD);
    LL_USART_Enable(BSP_BOARD_CONSOLE_USART);
    LL_USART_EnableIT_RXNE_RXFNE(BSP_BOARD_CONSOLE_USART);

    return true;
}

void Bsp_Uart_SetRxCallback(Bsp_Uart_RxCallback_t callback)
{
    g_rxCallback = callback;
}

size_t Bsp_Uart_Write(const uint8_t *data, size_t length)
{
    size_t queued = 0U;

    while ((queued < length) && Util_RingBuffer_Push(&g_txRing, data[queued]))
    {
        queued++;
    }

    if (queued > 0U)
    {
        LL_USART_EnableIT_TXE_TXFNF(BSP_BOARD_CONSOLE_USART);
    }

    return queued;
}

void Bsp_Uart_WritePolled(const uint8_t *data, size_t length)
{
    for (size_t i = 0U; i < length; i++)
    {
        while (LL_USART_IsActiveFlag_TXE_TXFNF(BSP_BOARD_CONSOLE_USART) == 0U)
        {
        }

        LL_USART_TransmitData8(BSP_BOARD_CONSOLE_USART, data[i]);
    }
}

size_t Bsp_Uart_Read(uint8_t *data, size_t maxLength)
{
    size_t count = 0U;

    while ((count < maxLength) && Util_RingBuffer_Pop(&g_rxRing, &data[count]))
    {
        count++;
    }

    return count;
}

bool Bsp_Uart_IsTxIdle(void)
{
    bool isRingEmpty = (Util_RingBuffer_Count(&g_txRing) == 0U);
    bool isTxIrqOff  = (LL_USART_IsEnabledIT_TXE_TXFNF(BSP_BOARD_CONSOLE_USART) == 0U);
    bool isComplete  = (LL_USART_IsActiveFlag_TC(BSP_BOARD_CONSOLE_USART) != 0U);
    return isRingEmpty && isTxIrqOff && isComplete;
}
