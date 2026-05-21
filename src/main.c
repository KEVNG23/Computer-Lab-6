/*
 * priority_inversion
 *
 * EGH456 Laboratory Exercise 6 support project.
 *
 * This project demonstrates priority inversion in FreeRTOS using three tasks:
 *   Task1_HIGH   - high priority task that needs a shared resource.
 *   Task2_MEDIUM - medium priority CPU-bound task that does not use the resource.
 *   Task3_LOW    - low priority task that takes the shared resource first.
 *
 * Start with DEMO_USE_MUTEX set to 0 in priority_config.h.  This creates a
 * binary semaphore and demonstrates unbounded priority inversion.  Then set
 * DEMO_USE_MUTEX to 1 to create a FreeRTOS mutex and observe priority
 * inheritance.
 *
 * Open a serial terminal at 115200 8-N-1 to observe the timing messages.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* Kernel includes. */
#include "FreeRTOS.h"
#include "task.h"

/* Hardware includes. */
#include "inc/hw_memmap.h"
#include "driverlib/gpio.h"
#include "driverlib/interrupt.h"
#include "driverlib/pin_map.h"
#include "driverlib/rom_map.h"
#include "driverlib/sysctl.h"
#include "driverlib/uart.h"
#include "drivers/rtos_hw_drivers.h"
#include "utils/uartstdio.h"

#include "led_task.h"
#include "trace_lab.h"

/* The system clock frequency. */
uint32_t g_ui32SysClock;

static void prvSetupHardware( void );
static void prvConfigureUART( void );

int main( void )
{
    prvSetupHardware();

    /* Start the optional Percepio TraceRecorder before creating RTOS objects.
     * This call is a no-op unless ENABLE_PERCEPIO_TRACE is set to 1. */
    vTraceLabInit();

    vCreatePriorityInversionTasks();

    vTaskStartScheduler();

    /* Execution should never reach here unless there was insufficient heap. */
    for( ;; );
}

static void prvConfigureUART( void )
{
    SysCtlPeripheralEnable( SYSCTL_PERIPH_GPIOA );
    SysCtlPeripheralEnable( SYSCTL_PERIPH_UART0 );

    GPIOPinConfigure( GPIO_PA0_U0RX );
    GPIOPinConfigure( GPIO_PA1_U0TX );

    UARTClockSourceSet( UART0_BASE, UART_CLOCK_PIOSC );
    GPIOPinTypeUART( GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1 );

    UARTStdioConfig( 0, 115200, 16000000 );
}

static void prvSetupHardware( void )
{
    /* Run from the PLL at configCPU_CLOCK_HZ. */
    g_ui32SysClock = MAP_SysCtlClockFreqSet( ( SYSCTL_XTAL_25MHZ |
                                               SYSCTL_OSC_MAIN |
                                               SYSCTL_USE_PLL |
                                               SYSCTL_CFG_VCO_240 ),
                                             configCPU_CLOCK_HZ );

    /* Configure board pins, buttons, and LEDs. */
    PinoutSet( false, false );
    LEDWrite( LED_D1 | LED_D2 | LED_D3 | LED_D4, 0 );

    prvConfigureUART();
}

void vApplicationMallocFailedHook( void )
{
    IntMasterDisable();
    for( ;; );
}

void vApplicationIdleHook( void )
{
}

void vApplicationStackOverflowHook( TaskHandle_t pxTask, char *pcTaskName )
{
    ( void ) pcTaskName;
    ( void ) pxTask;

    IntMasterDisable();
    for( ;; );
}

void *malloc( size_t xSize )
{
    ( void ) xSize;

    /* FreeRTOS heap_4.c is used by the kernel.  Trap accidental libc malloc(). */
    IntMasterDisable();
    for( ;; );
}
