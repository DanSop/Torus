/// @file
/// @brief Describes the wiring of the NUCLEO-H743ZI: the pins, peripherals and interrupts and the job of each one
///
/// This file is private to this board folder. The drivers in this folder refer to pins and peripherals by their
/// job, so a new board only needs a new folder with its own version of this file

#ifndef BSP_BOARD_H_
#define BSP_BOARD_H_

// Vendor HAL
#include "stm32h7xx_hal.h"

/// The heartbeat LED is the green LED LD1
#define BSP_BOARD_LED_HEARTBEAT_PORT GPIOB
#define BSP_BOARD_LED_HEARTBEAT_PIN  GPIO_PIN_0

/// The fault LED is the red LED LD3
#define BSP_BOARD_LED_FAULT_PORT GPIOB
#define BSP_BOARD_LED_FAULT_PIN  GPIO_PIN_14

#define BSP_BOARD_LED_CLOCK_ENABLE() __HAL_RCC_GPIOB_CLK_ENABLE()

/// USART3 is wired to the ST-LINK virtual COM port. After reset it is clocked from its peripheral bus, which is APB1.
/// Another USART can be on another bus, so the clock must be changed together with the USART
#define BSP_BOARD_CONSOLE_USART               USART3
#define BSP_BOARD_CONSOLE_BAUD                115200U
#define BSP_BOARD_CONSOLE_IRQ                 USART3_IRQn
#define BSP_BOARD_CONSOLE_IRQ_HANDLER         USART3_IRQHandler
#define BSP_BOARD_CONSOLE_PORT                GPIOD
#define BSP_BOARD_CONSOLE_TX_PIN              GPIO_PIN_8
#define BSP_BOARD_CONSOLE_RX_PIN              GPIO_PIN_9
#define BSP_BOARD_CONSOLE_PIN_FUNCTION        GPIO_AF7_USART3
#define BSP_BOARD_CONSOLE_CLOCK_ENABLE()      __HAL_RCC_USART3_CLK_ENABLE()
#define BSP_BOARD_CONSOLE_CLOCK_HZ()          HAL_RCC_GetPCLK1Freq()
#define BSP_BOARD_CONSOLE_PORT_CLOCK_ENABLE() __HAL_RCC_GPIOD_CLK_ENABLE()

/// TIM6 drives the HAL millisecond tick, because SysTick belongs to the RTOS
#define BSP_BOARD_TICK_TIMER                TIM6
#define BSP_BOARD_TICK_IRQ                  TIM6_DAC_IRQn
#define BSP_BOARD_TICK_IRQ_HANDLER          TIM6_DAC_IRQHandler
#define BSP_BOARD_TICK_TIMER_CLOCK_ENABLE() __HAL_RCC_TIM6_CLK_ENABLE()

/// These are the interrupt priorities, where 0 is the most urgent. A handler that calls the RTOS must not be more
/// urgent than the syscall limit that is set in FreeRTOSConfig.h
#define BSP_BOARD_CONSOLE_IRQ_PRIORITY 6U

#endif // BSP_BOARD_H_
