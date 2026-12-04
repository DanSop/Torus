/// @file
/// @brief Declares every interrupt handler of the board and the function that sets the interrupt priorities
///
/// The vector table in the vendor startup file refers to the handlers by name. The SVC, PendSV and SysTick handlers
/// are not declared here, because the RTOS kernel provides them

#ifndef BSP_INTERRUPTS_H_
#define BSP_INTERRUPTS_H_

// Board wiring
#include "Bsp_Board.h"

/// @brief Sets the priority of every driver interrupt and enables it in the interrupt controller
/// @note A driver still has to enable the interrupt sources of its own peripheral
void Bsp_Interrupts_Init(void);

/// @brief Handles the non-maskable interrupt by halting the firmware
void NMI_Handler(void);

/// @brief Handles a hard fault by halting the firmware
void HardFault_Handler(void);

/// @brief Handles a memory management fault by halting the firmware
void MemManage_Handler(void);

/// @brief Handles a bus fault by halting the firmware
void BusFault_Handler(void);

/// @brief Handles a usage fault by halting the firmware
void UsageFault_Handler(void);

/// @brief Handles the console UART interrupt
void BSP_BOARD_CONSOLE_IRQ_HANDLER(void);

/// @brief Handles the HAL tick timer interrupt, which occurs once every millisecond
void BSP_BOARD_TICK_IRQ_HANDLER(void);

#endif // BSP_INTERRUPTS_H_
