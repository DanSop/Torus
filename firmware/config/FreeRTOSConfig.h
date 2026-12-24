/// @file
/// @brief FreeRTOS kernel configuration (static allocation only, no kernel heap)

#ifndef FREERTOSCONFIG_H_
#define FREERTOSCONFIG_H_

// Standard library
#include <stdint.h>

/// @brief CPU clock driving SysTick, supplied via Osal_Init()
uint32_t Osal_CpuClockHz(void);

/// @brief Fatal trap invoked by configASSERT()
_Noreturn void Osal_AssertFailed(void);

#define configUSE_PREEMPTION                    1
#define configUSE_TIME_SLICING                  1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 1
#define configUSE_TICKLESS_IDLE                 0
#define configCPU_CLOCK_HZ                      (Osal_CpuClockHz())
#define configTICK_RATE_HZ                      1000U
#define configTICK_TYPE_WIDTH_IN_BITS           TICK_TYPE_WIDTH_32_BITS
#define configMAX_PRIORITIES                    8
#define configMINIMAL_STACK_SIZE                256 ///< Idle task stack in words
#define configMAX_TASK_NAME_LEN                 16
#define configIDLE_SHOULD_YIELD                 1

#define configUSE_TASK_NOTIFICATIONS  1
#define configUSE_MUTEXES             1
#define configUSE_RECURSIVE_MUTEXES   0
#define configUSE_COUNTING_SEMAPHORES 1
#define configQUEUE_REGISTRY_SIZE     0
#define configUSE_TIMERS              1
#define configUSE_EVENT_GROUPS        1
#define configUSE_STREAM_BUFFERS      0

#define configTIMER_TASK_PRIORITY    (configMAX_PRIORITIES - 1) ///< Outranks all application tasks
#define configTIMER_TASK_STACK_DEPTH 512                        ///< Timer daemon stack in words
#define configTIMER_QUEUE_LENGTH     8                          ///< Pending timer command queue depth

#define configSUPPORT_STATIC_ALLOCATION     1
#define configSUPPORT_DYNAMIC_ALLOCATION    0
#define configKERNEL_PROVIDED_STATIC_MEMORY 1 ///< Kernel provides idle/timer task buffers statically

#define configUSE_IDLE_HOOK                  0
#define configUSE_TICK_HOOK                  0
#define configUSE_MALLOC_FAILED_HOOK         0
#define configCHECK_FOR_STACK_OVERFLOW       2
#define configUSE_TRACE_FACILITY             1 ///< Required for vTaskGetInfo() / `tasks` CLI command
#define configGENERATE_RUN_TIME_STATS        0
#define configUSE_STATS_FORMATTING_FUNCTIONS 0

#define configASSERT(condition) ((condition) ? (void)0 : Osal_AssertFailed())

/// Cortex-M NVIC priorities (0 = highest; adjust configPRIO_BITS if target MCU implements != 4 bits). ISRs <
/// MAX_SYSCALL (0..4) are never masked by FreeRTOS and must not call RTOS APIs.
#define configPRIO_BITS                              4U
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY      15U
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5U
#define configKERNEL_INTERRUPT_PRIORITY              (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8U - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8U - configPRIO_BITS))

/// Map FreeRTOS handlers directly onto CMSIS vector table names
#define configCHECK_HANDLER_INSTALLATION 1
#define vPortSVCHandler                  SVC_Handler
#define xPortPendSVHandler               PendSV_Handler
#define xPortSysTickHandler              SysTick_Handler

#define INCLUDE_vTaskDelete                 1
#define INCLUDE_vTaskDelay                  1
#define INCLUDE_xTaskDelayUntil             1
#define INCLUDE_vTaskSuspend                1 ///< Required for portMAX_DELAY blocking
#define INCLUDE_xTaskGetSchedulerState      1
#define INCLUDE_xTaskGetCurrentTaskHandle   1
#define INCLUDE_uxTaskGetStackHighWaterMark 1
#define INCLUDE_eTaskGetState               1
#define INCLUDE_xTaskGetIdleTaskHandle      1
#define INCLUDE_xTimerPendFunctionCall      1 ///< Required for xEventGroupSetBitsFromISR()

#endif // FREERTOSCONFIG_H_
