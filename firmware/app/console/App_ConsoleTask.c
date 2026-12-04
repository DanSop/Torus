/// @file
/// @brief Implements the console task and the terminal output that the command line and the log share

// Own header
#include "App_ConsoleTask.h"

// Application
#include "App_ConsoleCommands.h"

// Task priorities and stack sizes
#include "Cfg_Tasks.h"

// Services
#include "Srv_Cli.h"
#include "Srv_Log.h"
#include "Srv_Version.h"

// OS layer
#include "Osal.h"

// Board support
#include "Bsp_Uart.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define TX_RETRY_DELAY_MS 1U
#define LINE_END          "\r\n"
#define LINE_END_LENGTH   2U

// ---- Private variables ----

// The kernel uses these while the task runs
static Osal_Stack_t g_stack[CFG_TASK_CONSOLE_STACK_WORDS];
static Osal_Task_t g_task;

// This mutex guards the terminal, which covers the line being edited and everything written to the UART
static Osal_Mutex_t g_lock;

// The UART interrupt gives this semaphore when received bytes are waiting
static Osal_Sem_t g_rxSem;

// ---- Private functions ----

// This function runs in interrupt context
static void OnRxData(void)
{
    Osal_SemGiveFromIsr(&g_rxSem);
}

// Sends the bytes unchanged and waits whenever the transmit buffer is full
static void WriteRaw(const char *data, size_t length)
{
    size_t sent = 0U;

    while (sent < length)
    {
        sent += Bsp_Uart_Write((const uint8_t *)&data[sent], length - sent);

        if (sent < length)
        {
            Osal_DelayMs(TX_RETRY_DELAY_MS);
        }
    }
}

static void LogSink(const char *line, size_t length)
{
    Osal_MutexLock(&g_lock);
    Srv_Cli_HideLine();
    App_ConsoleTask_Write(line, length);
    Srv_Cli_ShowLine();
    Osal_MutexUnlock(&g_lock);
}

static void HandleByte(char value)
{
    bool isLineReady = false;

    Osal_MutexLock(&g_lock);
    isLineReady = Srv_Cli_Input(value);
    Osal_MutexUnlock(&g_lock);

    if (!isLineReady) return;

    // The command runs without the lock so that a slow command does not delay the log lines of other tasks
    Srv_Cli_Execute();

    Osal_MutexLock(&g_lock);
    Srv_Cli_Start();
    Osal_MutexUnlock(&g_lock);
}

static void Run(void *argument)
{
    uint8_t value = 0U;

    Osal_MutexLock(&g_lock);
    Srv_Cli_Start();
    Osal_MutexUnlock(&g_lock);

    for (;;)
    {
        Osal_SemTake(&g_rxSem, OSAL_WAIT_FOREVER);

        while (Bsp_Uart_Read(&value, 1U) == 1U)
        {
            HandleByte((char)value);
        }
    }
}

// ---- Public functions ----

bool App_ConsoleTask_Init(void)
{
    const Srv_Cli_Command_t *commands = NULL;
    size_t commandCount               = 0U;

    if (!Osal_MutexCreate(&g_lock)) return false;
    if (!Osal_SemCreate(&g_rxSem)) return false;

    commands = App_ConsoleCommands_Get(&commandCount);
    Srv_Cli_Init(commands, commandCount, App_ConsoleTask_Write);

    return true;
}

bool App_ConsoleTask_Start(void)
{
    const Osal_TaskDef_t def = {
        .name       = "console",
        .entry      = Run,
        .priority   = CFG_TASK_CONSOLE_PRIORITY,
        .stack      = g_stack,
        .stackWords = CFG_TASK_CONSOLE_STACK_WORDS,
        .task       = &g_task,
    };
    const Srv_Version_Info_t *version = Srv_Version_Get();

    if (!Bsp_Uart_Init()) return false;

    Bsp_Uart_SetRxCallback(OnRxData);
    Srv_Log_Init(LogSink);

    // The banner is printed here so that it appears before the first log line
    Srv_Cli_Printf("\nTorus %s %s\n", version->string, version->board);

    return Osal_TaskCreate(&def, NULL);
}

void App_ConsoleTask_Write(const char *data, size_t length)
{
    size_t start = 0U;

    Osal_MutexLock(&g_lock);

    for (size_t i = 0U; i < length; i++)
    {
        if (data[i] != '\n') continue;

        WriteRaw(&data[start], i - start);
        WriteRaw(LINE_END, LINE_END_LENGTH);
        start = i + 1U;
    }
    WriteRaw(&data[start], length - start);

    Osal_MutexUnlock(&g_lock);
}
