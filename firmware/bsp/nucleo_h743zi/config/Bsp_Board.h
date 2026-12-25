/// @file
/// @brief Private hardware mapping for NUCLEO-H743ZI (pins, peripherals, clocks, IRQ priorities)

#ifndef BSP_BOARD_H_
#define BSP_BOARD_H_

// Vendor HAL
#include "stm32h7xx_hal.h"

#define BSP_BOARD_LED_HEARTBEAT_PORT GPIOB ///< LD1 (green)
#define BSP_BOARD_LED_HEARTBEAT_PIN  GPIO_PIN_0
#define BSP_BOARD_LED_FAULT_PORT     GPIOB ///< LD3 (red)
#define BSP_BOARD_LED_FAULT_PIN      GPIO_PIN_14
#define BSP_BOARD_LED_CLOCK_ENABLE() __HAL_RCC_GPIOB_CLK_ENABLE()

/// ST-LINK VCP (USART3, default APB1 clock; update BSP_BOARD_CONSOLE_CLOCK_HZ() if moving to APB2)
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

/// Dedicated 1 ms HAL tick timer (SysTick is owned by FreeRTOS)
#define BSP_BOARD_TICK_TIMER                TIM6
#define BSP_BOARD_TICK_IRQ                  TIM6_DAC_IRQn
#define BSP_BOARD_TICK_IRQ_HANDLER          TIM6_DAC_IRQHandler
#define BSP_BOARD_TICK_TIMER_CLOCK_ENABLE() __HAL_RCC_TIM6_CLK_ENABLE()

/// NVIC preemption priorities (0 = highest; RTOS-calling ISRs must be >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY)
#define BSP_BOARD_CONSOLE_IRQ_PRIORITY 6U

#endif // BSP_BOARD_H_
