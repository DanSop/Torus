// Board wiring
#include "board.h"

// Board support
#include "system.h"

// Vendor device header
#include "stm32h7xx.h"

// Standard library
#include <stdint.h>
#include <stdio.h>

#define MESSAGE_SIZE 96U

// Layout of the frame the CPU pushes on exception entry
typedef struct exception_frame
{
    uint32_t r0;
    uint32_t r1;
    uint32_t r2;
    uint32_t r3;
    uint32_t r12;
    uint32_t lr;
    uint32_t pc;
    uint32_t psr;
} exception_frame_t;

// Kept after the fault so a debugger can read them
static volatile exception_frame_t g_faultFrame;
static volatile uint32_t g_faultStatus;
static char g_message[MESSAGE_SIZE];

// Entered from HardFault_Handler with the stack pointer that was active when the fault hit
__attribute__((used, noinline)) static void fault_report(const exception_frame_t *frame)
{
    g_faultFrame  = *frame;
    g_faultStatus = SCB->CFSR;

    snprintf(g_message, sizeof(g_message), "HardFault pc=0x%08lX lr=0x%08lX cfsr=0x%08lX hfsr=0x%08lX",
             (unsigned long)frame->pc, (unsigned long)frame->lr, (unsigned long)SCB->CFSR, (unsigned long)SCB->HFSR);

    system_fault(g_message);
}

__attribute__((naked)) void HardFault_Handler(void)
{
    // Bit 2 of the exception return value says whether the faulting code ran on the main or the process stack
    __asm volatile("tst lr, #4\n"
                   "ite eq\n"
                   "mrseq r0, msp\n"
                   "mrsne r0, psp\n"
                   "b fault_report\n");
}
