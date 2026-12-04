/// @file
/// @brief FreeRTOS kernel configuration. The kernel includes this file by name
///
/// Everything is statically allocated: there is no kernel heap, and a task or mutex only exists if its memory
/// was reserved at build time. Application code does not use these settings directly; it goes through os.h

#ifndef FREERTOSCONFIG_H_
#define FREERTOSCONFIG_H_

// Standard library
#include <stdint.h>

/// @brief CPU clock the tick timer runs from, as given to os_init()
uint32_t os_cpu_clock_hz(void);

/// @brief Reports a failed kernel assertion through the fatal error handler
_Noreturn void os_assert_failed(const char *file, int line);

#define configUSE_PREEMPTION                    1
#define configUSE_TIME_SLICING                  1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 1
#define configUSE_TICKLESS_IDLE                 0
#define configCPU_CLOCK_HZ                      (os_cpu_clock_hz())
#define configTICK_RATE_HZ                      1000U
#define configTICK_TYPE_WIDTH_IN_BITS           TICK_TYPE_WIDTH_32_BITS
#define configMAX_PRIORITIES                    8
#define configMINIMAL_STACK_SIZE                256 ///< Idle task stack in words
#define configMAX_TASK_NAME_LEN                 16
#define configIDLE_SHOULD_YIELD                 1

#define configUSE_TASK_NOTIFICATIONS  1
#define configUSE_MUTEXES             1
#define configUSE_RECURSIVE_MUTEXES   1
#define configUSE_COUNTING_SEMAPHORES 0
#define configQUEUE_REGISTRY_SIZE     0
#define configUSE_TIMERS              0
#define configUSE_STREAM_BUFFERS      0

#define configSUPPORT_STATIC_ALLOCATION     1
#define configSUPPORT_DYNAMIC_ALLOCATION    0
#define configKERNEL_PROVIDED_STATIC_MEMORY 1 ///< The kernel reserves the idle task's memory itself

#define configUSE_IDLE_HOOK                  0
#define configUSE_TICK_HOOK                  0
#define configUSE_MALLOC_FAILED_HOOK         0
#define configCHECK_FOR_STACK_OVERFLOW       2
#define configUSE_TRACE_FACILITY             1 ///< Needed to list tasks and their stack use
#define configGENERATE_RUN_TIME_STATS        0
#define configUSE_STATS_FORMATTING_FUNCTIONS 0

#define configASSERT(condition) ((condition) ? (void)0 : os_assert_failed(__FILE__, __LINE__))

/// Cortex-M interrupt priorities, 0 is the most urgent and the STM32H7 implements 4 bits. Handlers more urgent
/// than the syscall limit are never masked by the kernel and must not call it
#define configPRIO_BITS                              4
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY      15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5
#define configKERNEL_INTERRUPT_PRIORITY              (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

/// The kernel's handlers take the vector table slots directly, under the names the vendor startup file uses
#define configCHECK_HANDLER_INSTALLATION 1
#define vPortSVCHandler                  SVC_Handler
#define xPortPendSVHandler               PendSV_Handler
#define xPortSysTickHandler              SysTick_Handler

#define INCLUDE_vTaskDelete                 1
#define INCLUDE_vTaskDelay                  1
#define INCLUDE_xTaskDelayUntil             1
#define INCLUDE_vTaskSuspend                1 ///< Needed to block without a timeout
#define INCLUDE_xTaskGetSchedulerState      1
#define INCLUDE_xTaskGetCurrentTaskHandle   1
#define INCLUDE_uxTaskGetStackHighWaterMark 1
#define INCLUDE_eTaskGetState               1

#endif // FREERTOSCONFIG_H_
