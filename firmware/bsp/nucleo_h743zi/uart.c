// Own header
#include "uart.h"

// Board wiring
#include "board.h"

// Utilities
#include "ringbuf.h"

// Vendor HAL and LL drivers
#include "stm32h7xx_hal.h"
#include "stm32h7xx_ll_usart.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// NOTE: ringbuf needs sizes that are a power of two
#define RX_BUFFER_SIZE 256U
#define TX_BUFFER_SIZE 2048U

static uint8_t g_rxStorage[RX_BUFFER_SIZE];
static uint8_t g_txStorage[TX_BUFFER_SIZE];

// Shared with the interrupt handler: it fills the receive ring and drains the transmit ring
static ringbuf_t g_rxRing;
static ringbuf_t g_txRing;
static volatile uint32_t g_rxDroppedBytes; // Read from the debugger: growing means the reader is too slow
static uart_rx_callback_t g_rxCallback;

static bool g_isInitialised;

void BOARD_CONSOLE_IRQ_HANDLER(void)
{
    bool hasNewData = false;
    uint8_t value;

    // An overrun keeps the interrupt pending until its flag is cleared
    if (LL_USART_IsActiveFlag_ORE(BOARD_CONSOLE_USART) != 0U)
    {
        LL_USART_ClearFlag_ORE(BOARD_CONSOLE_USART);
        g_rxDroppedBytes++;
    }

    if (LL_USART_IsActiveFlag_RXNE_RXFNE(BOARD_CONSOLE_USART) != 0U)
    {
        value = LL_USART_ReceiveData8(BOARD_CONSOLE_USART);

        if (ringbuf_push(&g_rxRing, value))
        {
            hasNewData = true;
        }
        else
        {
            g_rxDroppedBytes++;
        }
    }

    if ((LL_USART_IsEnabledIT_TXE_TXFNF(BOARD_CONSOLE_USART) != 0U) &&
        (LL_USART_IsActiveFlag_TXE_TXFNF(BOARD_CONSOLE_USART) != 0U))
    {
        if (ringbuf_pop(&g_txRing, &value))
        {
            LL_USART_TransmitData8(BOARD_CONSOLE_USART, value);
        }
        else
        {
            LL_USART_DisableIT_TXE_TXFNF(BOARD_CONSOLE_USART);
        }
    }

    if (hasNewData && (g_rxCallback != NULL))
    {
        g_rxCallback();
    }
}

bool uart_init(void)
{
    GPIO_InitTypeDef pinConfig = {0};

    if (!ringbuf_init(&g_rxRing, g_rxStorage, RX_BUFFER_SIZE)) return false;
    if (!ringbuf_init(&g_txRing, g_txStorage, TX_BUFFER_SIZE)) return false;

    BOARD_CONSOLE_PORT_CLOCK_ENABLE();
    BOARD_CONSOLE_CLOCK_ENABLE();

    pinConfig.Pin       = BOARD_CONSOLE_TX_PIN | BOARD_CONSOLE_RX_PIN;
    pinConfig.Mode      = GPIO_MODE_AF_PP;
    pinConfig.Pull      = GPIO_PULLUP;
    pinConfig.Speed     = GPIO_SPEED_FREQ_LOW;
    pinConfig.Alternate = BOARD_CONSOLE_PIN_FUNCTION;
    HAL_GPIO_Init(BOARD_CONSOLE_PORT, &pinConfig);

    LL_USART_Disable(BOARD_CONSOLE_USART);
    LL_USART_SetTransferDirection(BOARD_CONSOLE_USART, LL_USART_DIRECTION_TX_RX);
    LL_USART_ConfigCharacter(BOARD_CONSOLE_USART, LL_USART_DATAWIDTH_8B, LL_USART_PARITY_NONE, LL_USART_STOPBITS_1);
    // After reset this UART is clocked from its peripheral bus
    LL_USART_SetBaudRate(BOARD_CONSOLE_USART, HAL_RCC_GetPCLK1Freq(), LL_USART_PRESCALER_DIV1, LL_USART_OVERSAMPLING_16,
                         BOARD_CONSOLE_BAUD);
    LL_USART_Enable(BOARD_CONSOLE_USART);
    LL_USART_EnableIT_RXNE_RXFNE(BOARD_CONSOLE_USART);

    HAL_NVIC_SetPriority(BOARD_CONSOLE_IRQ, BOARD_CONSOLE_IRQ_PRIORITY, 0U);
    HAL_NVIC_EnableIRQ(BOARD_CONSOLE_IRQ);

    g_isInitialised = true;

    return true;
}

void uart_set_rx_callback(uart_rx_callback_t callback)
{
    g_rxCallback = callback;
}

size_t uart_write(const uint8_t *data, size_t length)
{
    size_t queued = 0U;

    while ((queued < length) && ringbuf_push(&g_txRing, data[queued]))
    {
        queued++;
    }

    if (queued > 0U)
    {
        LL_USART_EnableIT_TXE_TXFNF(BOARD_CONSOLE_USART);
    }

    return queued;
}

size_t uart_read(uint8_t *data, size_t maxLength)
{
    size_t count = 0U;

    while ((count < maxLength) && ringbuf_pop(&g_rxRing, &data[count]))
    {
        count++;
    }

    return count;
}

void uart_write_blocking(const char *text)
{
    if (!g_isInitialised) return;

    for (const char *cursor = text; *cursor != '\0'; cursor++)
    {
        while (LL_USART_IsActiveFlag_TXE_TXFNF(BOARD_CONSOLE_USART) == 0U)
        {
        }
        LL_USART_TransmitData8(BOARD_CONSOLE_USART, (uint8_t)*cursor);
    }

    while (LL_USART_IsActiveFlag_TC(BOARD_CONSOLE_USART) == 0U)
    {
    }
}
