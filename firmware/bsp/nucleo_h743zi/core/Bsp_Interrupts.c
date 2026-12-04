/// @file
/// @brief Holds every interrupt handler of the board and the priority of every driver interrupt
///
/// Each handler only passes the interrupt on to the module that owns it, so this file shows the whole interrupt map
/// of the firmware

// Own header
#include "Bsp_Interrupts.h"

// Board wiring
#include "Bsp_Board.h"

// Board support
#include "Bsp_HalTick.h"
#include "Bsp_Mcu.h"
#include "Bsp_Uart.h"

// Vendor HAL
#include "stm32h7xx_hal.h"

// Standard library
#include <stddef.h>
#include <stdint.h>

#define IRQ_CONFIG_COUNT (sizeof(g_irqConfigs) / sizeof(g_irqConfigs[0]))

typedef struct IrqConfig
{
    IRQn_Type irq;
    uint32_t priority; // Priority 0 is the most urgent
} IrqConfig_t;

// ---- Private variables ----

// The HAL tick timer is not in this table, because the HAL sets its priority when it starts the tick
static const IrqConfig_t g_irqConfigs[] = {
    {BSP_BOARD_CONSOLE_IRQ, BSP_BOARD_CONSOLE_IRQ_PRIORITY},
};

// ---- Public functions ----

void Bsp_Interrupts_Init(void)
{
    for (size_t i = 0U; i < IRQ_CONFIG_COUNT; i++)
    {
        HAL_NVIC_SetPriority(g_irqConfigs[i].irq, g_irqConfigs[i].priority, 0U);
        HAL_NVIC_EnableIRQ(g_irqConfigs[i].irq);
    }
}

void NMI_Handler(void)
{
    Bsp_Mcu_Halt();
}

void HardFault_Handler(void)
{
    Bsp_Mcu_Halt();
}

void MemManage_Handler(void)
{
    Bsp_Mcu_Halt();
}

void BusFault_Handler(void)
{
    Bsp_Mcu_Halt();
}

void UsageFault_Handler(void)
{
    Bsp_Mcu_Halt();
}

void BSP_BOARD_CONSOLE_IRQ_HANDLER(void)
{
    Bsp_Uart_IrqHandler();
}

void BSP_BOARD_TICK_IRQ_HANDLER(void)
{
    Bsp_HalTick_IrqHandler();
}
