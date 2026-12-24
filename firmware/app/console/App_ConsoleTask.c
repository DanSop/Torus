/// @file
/// @brief Console task and single-writer serial terminal implementation

// Own header
#include "App_ConsoleTask.h"

// Application
#include "App_BootScreen.h"
#include "App_ConsoleCommands.h"
#include "App_Task.h"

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
#include <stdio.h>

#define TX_RETRY_DELAY_MS 1U
#define LINE_END          "\r\n"
#define LINE_END_LENGTH   2U
#define PROMPT_SIZE       48U

// ---- Private variables ----

static App_Task_Context_t g_context;
static Osal_Stack_t g_stack[CFG_TASK_CONSOLE_STACK_WORDS];

// Signaled by UART RX ISR and Srv_Log producer notify callback
static Osal_Sem_t g_wakeSem;

static char g_prompt[PROMPT_SIZE];

// False until Run() begins (early startup uses polled UART; once running, this task is sole UART writer)
static bool g_isTaskRunning;

// ---- Private functions ----

// ISR context
static void OnRxData(void)
{
    Osal_SemGiveFromIsr(&g_wakeSem);
}

static void OnLogQueued(void)
{
    Osal_SemGive(&g_wakeSem);
}

// Polled TX before task startup; interrupt-driven TX with backpressure retry once running
static void WriteRaw(const char *data, size_t length)
{
    size_t sent = 0U;

    if (!g_isTaskRunning)
    {
        Bsp_Uart_WritePolled((const uint8_t *)data, length);
        return;
    }

    while (sent < length)
    {
        sent += Bsp_Uart_Write((const uint8_t *)&data[sent], length - sent);

        if (sent < length)
        {
            Osal_DelayMs(TX_RETRY_DELAY_MS);
        }
    }
}

// Write text with LF -> CRLF translation
static void WriteText(const char *data, size_t length)
{
    size_t start = 0U;

    for (size_t i = 0U; i < length; i++)
    {
        if (data[i] != '\n') continue;

        WriteRaw(&data[start], i - start);
        WriteRaw(LINE_END, LINE_END_LENGTH);
        start = i + 1U;
    }
    WriteRaw(&data[start], length - start);
}

static void LogSink(const char *line, size_t length)
{
    Srv_Cli_HideLine();
    WriteText(line, length);
    Srv_Cli_ShowLine();
}

static void HandleByte(char value)
{
    Srv_Cli_Status_t status = SRV_CLI_STATUS_OK;

    if (!Srv_Cli_Input(value)) return;

    // Queued log lines stay buffered during execution so they never interleave with command output
    status = Srv_Cli_Execute();
    if (status != SRV_CLI_STATUS_OK)
    {
        g_context.errorCount++;
    }

    Srv_Cli_Start();
}

static void HandleReceivedBytes(void)
{
    uint8_t value = 0U;

    while (Bsp_Uart_Read(&value, 1U) == 1U)
    {
        HandleByte((char)value);
    }
}

static void Run(void *argument)
{
    g_context.state = APP_TASK_STATE_RUNNING;
    g_isTaskRunning = true;

    // Flush startup logs above the initial prompt
    while (Srv_Log_SendNext())
    {
    }
    Srv_Cli_Start();

    // Drain before first wait to pick up RX bytes that arrived before OnRxData() was registered
    for (;;)
    {
        App_Task_MarkActive(&g_context);

        // Interleave RX handling with each log line so the CLI stays responsive under heavy logging
        do
        {
            HandleReceivedBytes();
        } while (Srv_Log_SendNext());

        Osal_SemTake(&g_wakeSem, OSAL_WAIT_FOREVER);
    }
}

// ---- Public functions ----

void App_ConsoleTask_EarlyInit(void)
{
    const Srv_Version_Info_t *version = Srv_Version_Get();
    const Srv_Cli_Command_t *commands = NULL;
    size_t commandCount               = 0U;

    snprintf(g_prompt, sizeof(g_prompt), "%s> ", version->name);

    commands = App_ConsoleCommands_Get(&commandCount);
    Srv_Cli_Init(g_prompt, commands, commandCount, WriteText);
    Srv_Log_Init(LogSink);

    App_BootScreen_Print();
}

bool App_ConsoleTask_Init(void)
{
    g_context.state = APP_TASK_STATE_INIT_START;

    if (!Osal_SemCreate(&g_wakeSem)) return false;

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

    Bsp_Uart_SetRxCallback(OnRxData);

    if (!Osal_TaskCreate(&def, NULL)) return false;

    // Subsequent tasks in the registry may log concurrently; switch logger to queued mode now
    Srv_Log_StartQueue(OnLogQueued);

    g_context.state = APP_TASK_STATE_START_DONE;

    return true;
}

const App_Task_Context_t *App_ConsoleTask_Context(void)
{
    return &g_context;
}
