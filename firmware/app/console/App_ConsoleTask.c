/// @file
/// @brief Implements the console task and the terminal output that the command line and the log share

// Own header
#include "App_ConsoleTask.h"

// Application
#include "App_BootScreen.h"
#include "App_ConsoleCommands.h"
#include "App_Task.h"

// Project configuration
#include "Cfg_App.h"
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
#include <stdio.h>

#define TX_RETRY_DELAY_MS 1U
#define LINE_END          "\r\n"
#define LINE_END_LENGTH   2U
#define PROMPT_SIZE       48U

// ---- Private variables ----

// Only the console task and its Init and Start functions write the context
static App_Task_Context_t g_context;

// The kernel uses the stack while the task runs
static Osal_Stack_t g_stack[CFG_TASK_CONSOLE_STACK_WORDS];

// This mutex guards the terminal, which covers the line being edited and everything written to the UART
static Osal_Mutex_t g_lock;

// The UART interrupt gives this semaphore when received bytes are waiting
static Osal_Sem_t g_rxSem;

// The prompt shows the name and the version of the firmware. It is written once, in the Init function
static char g_prompt[PROMPT_SIZE];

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
    Srv_Cli_Status_t status = SRV_CLI_STATUS_OK;
    bool isLineReady        = false;

    Osal_MutexLock(&g_lock);
    isLineReady = Srv_Cli_Input(value);
    Osal_MutexUnlock(&g_lock);

    if (!isLineReady) return;

    // The command runs without the lock so that a slow command does not delay the log lines of other tasks
    status = Srv_Cli_Execute();
    if (status != SRV_CLI_STATUS_OK)
    {
        g_context.errorCount++;
    }

    Osal_MutexLock(&g_lock);
    Srv_Cli_Start();
    Osal_MutexUnlock(&g_lock);
}

static void Run(void *argument)
{
    uint8_t value = 0U;

    g_context.state = APP_TASK_STATE_RUNNING;

    Osal_MutexLock(&g_lock);
    Srv_Cli_Start();
    Osal_MutexUnlock(&g_lock);

    for (;;)
    {
        Osal_SemTake(&g_rxSem, OSAL_WAIT_FOREVER);
        App_Task_MarkActive(&g_context);

        while (Bsp_Uart_Read(&value, 1U) == 1U)
        {
            HandleByte((char)value);
        }
    }
}

// ---- Public functions ----

bool App_ConsoleTask_Init(void)
{
    const Srv_Version_Info_t *version = Srv_Version_Get();
    const Srv_Cli_Command_t *commands = NULL;
    size_t commandCount               = 0U;

    g_context.state = APP_TASK_STATE_INIT_START;

    if (!Osal_MutexCreate(&g_lock)) return false;
    if (!Osal_SemCreate(&g_rxSem)) return false;

    snprintf(g_prompt, sizeof(g_prompt), "%s-v%s> ", CFG_CLI_PROMPT_NAME, version->string);

    commands = App_ConsoleCommands_Get(&commandCount);
    Srv_Cli_Init(g_prompt, commands, commandCount, App_ConsoleTask_Write);

    g_context.state = APP_TASK_STATE_INIT_DONE;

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
        .task       = &g_context.task,
    };

    g_context.state = APP_TASK_STATE_START_START;

    if (!Bsp_Uart_Init()) return false;

    Bsp_Uart_SetRxCallback(OnRxData);
    Srv_Log_Init(LogSink);

    // The boot screen is printed here so that it appears before the first log line
    App_BootScreen_Print();

    if (!Osal_TaskCreate(&def, NULL)) return false;

    g_context.state = APP_TASK_STATE_START_DONE;

    return true;
}

const App_Task_Context_t *App_ConsoleTask_Context(void)
{
    return &g_context;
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
