/// @file
/// @brief Configures the FreeRTOS kernel. The kernel includes this file by name
///
/// All kernel objects are statically allocated. There is no kernel heap, so a task or a mutex only exists if its
/// memory was reserved at build time. Application code does not use these settings directly. It uses Osal.h

#ifndef FREERTOSCONFIG_H_
#define FREERTOSCONFIG_H_

// Standard library
#include <stdint.h>

/// @brief Returns the frequency of the CPU clock that drives the tick timer, as it was passed to Osal_Init()
uint32_t Osal_CpuClockHz(void);

/// @brief Stops the firmware through the fatal error handler after a failed kernel assertion
_Noreturn void Osal_AssertFailed(void);

#define configUSE_PREEMPTION                    1
#define configUSE_TIME_SLICING                  1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 1
#define configUSE_TICKLESS_IDLE                 0
#define configCPU_CLOCK_HZ                      (Osal_CpuClockHz())
#define configTICK_RATE_HZ                      1000U
#define configTICK_TYPE_WIDTH_IN_BITS           TICK_TYPE_WIDTH_32_BITS
#define configMAX_PRIORITIES                    8
#define configMINIMAL_STACK_SIZE                256 ///< The stack size of the idle task in words
#define configMAX_TASK_NAME_LEN                 16
#define configIDLE_SHOULD_YIELD                 1

#define configUSE_TASK_NOTIFICATIONS  1
#define configUSE_MUTEXES             1
#define configUSE_RECURSIVE_MUTEXES   1
#define configUSE_COUNTING_SEMAPHORES 1
#define configQUEUE_REGISTRY_SIZE     0
#define configUSE_TIMERS              1
#define configUSE_EVENT_GROUPS        1
#define configUSE_STREAM_BUFFERS      0

#define configTIMER_TASK_PRIORITY    (configMAX_PRIORITIES - 1) ///< The timer task outranks every application task
#define configTIMER_TASK_STACK_DEPTH 512                        ///< The stack size of the timer task in words
#define configTIMER_QUEUE_LENGTH     8 ///< The number of timer requests that can wait for the timer task

#define configSUPPORT_STATIC_ALLOCATION     1
#define configSUPPORT_DYNAMIC_ALLOCATION    0
#define configKERNEL_PROVIDED_STATIC_MEMORY 1 ///< The kernel reserves the memory of the idle task itself

#define configUSE_IDLE_HOOK                  0
#define configUSE_TICK_HOOK                  0
#define configUSE_MALLOC_FAILED_HOOK         0
#define configCHECK_FOR_STACK_OVERFLOW       2
#define configUSE_TRACE_FACILITY             1 ///< This is needed to list the tasks and their stack use
#define configGENERATE_RUN_TIME_STATS        0
#define configUSE_STATS_FORMATTING_FUNCTIONS 0

#define configASSERT(condition) ((condition) ? (void)0 : Osal_AssertFailed())

/// These are the Cortex-M interrupt priorities. Priority 0 is the most urgent and the STM32H7 implements 4
/// priority bits. Handlers that are more urgent than the syscall limit are never masked by the kernel and must
/// not call it
#define configPRIO_BITS                              4U
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY      15U
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5U
#define configKERNEL_INTERRUPT_PRIORITY              (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8U - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8U - configPRIO_BITS))

/// The kernel handlers are placed directly in the vector table under the names that the vendor startup file uses
#define configCHECK_HANDLER_INSTALLATION 1
#define vPortSVCHandler                  SVC_Handler
#define xPortPendSVHandler               PendSV_Handler
#define xPortSysTickHandler              SysTick_Handler

#define INCLUDE_vTaskDelete                 1
#define INCLUDE_vTaskDelay                  1
#define INCLUDE_xTaskDelayUntil             1
#define INCLUDE_vTaskSuspend                1 ///< This is needed to block without a timeout
#define INCLUDE_xTaskGetSchedulerState      1
#define INCLUDE_xTaskGetCurrentTaskHandle   1
#define INCLUDE_uxTaskGetStackHighWaterMark 1
#define INCLUDE_eTaskGetState               1
#define INCLUDE_xTaskGetIdleTaskHandle      1
#define INCLUDE_xTimerPendFunctionCall      1 ///< This is needed to set event flags from an interrupt handler

#endif // FREERTOSCONFIG_H_
