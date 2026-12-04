/// @file
/// @brief Implements the LED driver with the vendor HAL

// Own header
#include "Bsp_Led.h"

// Board wiring
#include "Bsp_Board.h"

// Vendor HAL
#include "stm32h7xx_hal.h"

// Standard library
#include <stdbool.h>
#include <stdint.h>

typedef struct Bsp_Led_Pin
{
    GPIO_TypeDef *port;
    uint16_t pin;
} Bsp_Led_Pin_t;

// ---- Private variables ----

static const Bsp_Led_Pin_t g_leds[BSP_LED_COUNT] = {
    [BSP_LED_HEARTBEAT] = {BSP_BOARD_LED_HEARTBEAT_PORT, BSP_BOARD_LED_HEARTBEAT_PIN},
    [BSP_LED_FAULT]     = {BSP_BOARD_LED_FAULT_PORT, BSP_BOARD_LED_FAULT_PIN},
};

// ---- Public functions ----

void Bsp_Led_Init(void)
{
    GPIO_InitTypeDef pinConfig = {0};

    BSP_BOARD_LED_CLOCK_ENABLE();

    pinConfig.Mode  = GPIO_MODE_OUTPUT_PP;
    pinConfig.Pull  = GPIO_NOPULL;
    pinConfig.Speed = GPIO_SPEED_FREQ_LOW;

    for (uint32_t i = 0U; i < BSP_LED_COUNT; i++)
    {
        HAL_GPIO_WritePin(g_leds[i].port, g_leds[i].pin, GPIO_PIN_RESET);
        pinConfig.Pin = g_leds[i].pin;
        HAL_GPIO_Init(g_leds[i].port, &pinConfig);
    }
}

void Bsp_Led_Set(Bsp_Led_Id_t led, bool isOn)
{
    GPIO_PinState state = isOn ? GPIO_PIN_SET : GPIO_PIN_RESET;

    if (led >= BSP_LED_COUNT) return;

    HAL_GPIO_WritePin(g_leds[led].port, g_leds[led].pin, state);
}

void Bsp_Led_Toggle(Bsp_Led_Id_t led)
{
    if (led >= BSP_LED_COUNT) return;

    HAL_GPIO_TogglePin(g_leds[led].port, g_leds[led].pin);
}
