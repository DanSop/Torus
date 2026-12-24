/// @file
/// @brief Board NVIC setup and vector handler declarations
///
/// SVC_Handler, PendSV_Handler, and SysTick_Handler are provided by FreeRTOS via FreeRTOSConfig.h.

#ifndef BSP_INTERRUPTS_H_
#define BSP_INTERRUPTS_H_

// Board wiring
#include "Bsp_Board.h"

/// @brief Configure NVIC priorities and enable driver IRQs (peripheral-level IT enables remain in each driver)
void Bsp_Interrupts_Init(void);

/// @brief Fault vector handlers (all trap into Bsp_Mcu_Halt())
void NMI_Handler(void);
void HardFault_Handler(void);
void MemManage_Handler(void);
void BusFault_Handler(void);
void UsageFault_Handler(void);

/// @brief Console USART ISR dispatcher
void BSP_BOARD_CONSOLE_IRQ_HANDLER(void);

/// @brief 1 ms HAL tick timer ISR dispatcher
void BSP_BOARD_TICK_IRQ_HANDLER(void);

#endif // BSP_INTERRUPTS_H_
