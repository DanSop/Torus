// Own header
#include "console.h"

// Application
#include "commands.h"

// Services
#include "cli.h"
#include "log.h"

// OS layer
#include "os.h"

// Board support
#include "uart.h"

// Standard library
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define TX_RETRY_DELAY_MS 1U
#define LINE_END          "\r\n"
#define LINE_END_LENGTH   2U

// Guards the terminal: the line being edited and everything written to the UART
static os_mutex_t g_lock;

// Given by the UART interrupt when received bytes are waiting
static os_sem_t g_rxSem;

// Runs in interrupt context
static void rx_callback(void)
{
    os_sem_give_from_isr(&g_rxSem);
}

// Sends bytes unchanged, waiting whenever the transmit buffer is full
static void write_raw(const char *data, size_t length)
{
    size_t sent = 0U;

    while (sent < length)
    {
        sent += uart_write((const uint8_t *)&data[sent], length - sent);

        if (sent < length)
        {
            os_delay_ms(TX_RETRY_DELAY_MS);
        }
    }
}

static void log_sink(const char *line, size_t length)
{
    os_mutex_lock(&g_lock);
    cli_hide_line();
    console_write(line, length);
    cli_show_line();
    os_mutex_unlock(&g_lock);
}

static void handle_byte(char value)
{
    bool isLineReady;

    os_mutex_lock(&g_lock);
    isLineReady = cli_input(value);
    os_mutex_unlock(&g_lock);

    if (!isLineReady) return;

    // The command runs without the lock, so a slow command does not hold up other tasks' log lines
    cli_execute();

    os_mutex_lock(&g_lock);
    cli_start();
    os_mutex_unlock(&g_lock);
}

bool console_init(void)
{
    const cli_command_t *commands;
    size_t commandCount;

    if (!os_mutex_create(&g_lock)) return false;
    if (!os_sem_create(&g_rxSem)) return false;

    commands = commands_get(&commandCount);
    cli_init(commands, commandCount, console_write);
    log_init(log_sink);
    uart_set_rx_callback(rx_callback);

    return true;
}

void console_task(void *argument)
{
    uint8_t value;

    os_mutex_lock(&g_lock);
    cli_start();
    os_mutex_unlock(&g_lock);

    for (;;)
    {
        os_sem_take(&g_rxSem, OS_WAIT_FOREVER);

        while (uart_read(&value, 1U) == 1U)
        {
            handle_byte((char)value);
        }
    }
}

void console_write(const char *data, size_t length)
{
    size_t start = 0U;

    os_mutex_lock(&g_lock);

    for (size_t i = 0U; i < length; i++)
    {
        if (data[i] != '\n') continue;

        write_raw(&data[start], i - start);
        write_raw(LINE_END, LINE_END_LENGTH);
        start = i + 1U;
    }
    write_raw(&data[start], length - start);

    os_mutex_unlock(&g_lock);
}
