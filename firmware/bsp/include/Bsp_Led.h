/// @file
/// @brief Board LED interface (logical IDs mapped per board in Bsp_Board.h)

#ifndef BSP_LED_H_
#define BSP_LED_H_

// Standard library
#include <stdbool.h>

/// @brief Logical LED identifiers
typedef enum Bsp_Led_Id
{
    BSP_LED_HEARTBEAT,
    BSP_LED_FAULT,
    BSP_LED_COUNT,
} Bsp_Led_Id_t;

/// @brief Configure LED GPIOs as push-pull outputs, initially off (idempotent)
void Bsp_Led_Init(void);

/// @brief Drive an LED on or off
void Bsp_Led_Set(Bsp_Led_Id_t led, bool isOn);

/// @brief Toggle an LED
void Bsp_Led_Toggle(Bsp_Led_Id_t led);

#endif // BSP_LED_H_
