/*
 * led_task.c
 *
 * Three-task priority inversion demonstration for EGH456 Lab 6.
 *
 * Intended observations:
 *   1. With DEMO_USE_MUTEX = 0, Task1_HIGH blocks on a binary semaphore held by
 *      Task3_LOW. Task2_MEDIUM then pre-empts Task3_LOW and extends the time
 *      Task1_HIGH spends waiting for the shared resource.
 *
 *   2. With DEMO_USE_MUTEX = 1, the same xSemaphoreTake/Give calls operate on
 *      a mutex. When Task1_HIGH blocks on that mutex, Task3_LOW temporarily
 *      inherits Task1_HIGH's priority and is not pre-empted by Task2_MEDIUM.
 *
 * A low-priority logger task is used so UART printing does not change the
 * scheduling order being demonstrated. The demo tasks enqueue small timestamped
 * events; the logger prints the events later when the CPU is otherwise idle.
 *
 * LED mapping:
 *   D1 = Task3_LOW is inside the shared-resource critical section.
 *   D2 = Task2_MEDIUM is doing non-critical computation.
 *   D3 = Task1_HIGH is inside the shared-resource critical section.
 *   D4 = toggles when a pass completes.
 */

#include <stdbool.h>
#include <stdint.h>

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "queue.h"

#include "driverlib/sysctl.h"
#include "drivers/rtos_hw_drivers.h"
#include "utils/uartstdio.h"

#include "priority_config.h"
#include "trace_lab.h"

/* Task priorities: higher numeric value means higher FreeRTOS priority. */
#define TASK3_LOW_PRIORITY              ( tskIDLE_PRIORITY + 1U )
#define TASK2_MEDIUM_PRIORITY           ( tskIDLE_PRIORITY + 2U )
#define TASK1_HIGH_PRIORITY             ( tskIDLE_PRIORITY + 3U )
#define LOG_TASK_PRIORITY               ( tskIDLE_PRIORITY )

#define TASK_STACK_WORDS                ( configMINIMAL_STACK_SIZE + 256U )
#define LOG_QUEUE_LENGTH                ( 48U )

/* Log event identifiers.  The logger formats these into UART messages. */
typedef enum
{
    LOG_LOW_WANTS = 0,
    LOG_LOW_ACQUIRED,
    LOG_LOW_RELEASED,
    LOG_MEDIUM_START,
    LOG_MEDIUM_END,
    LOG_HIGH_REQUEST,
    LOG_HIGH_ACQUIRED,
    LOG_HIGH_LEAVE,
    LOG_HIGH_REPORT
} LogEventId_t;

typedef struct
{
    LogEventId_t eEvent;
    uint32_t ui32TimeMs;
    uint32_t ui32Pass;
    uint32_t ui32Arg1;
    uint32_t ui32Arg2;
    uint32_t ui32Arg3;
} LogEvent_t;

static SemaphoreHandle_t xSharedResourceLock = NULL;
static QueueHandle_t xLogQueue = NULL;

/* A dummy shared resource. Only Task1_HIGH and Task3_LOW may access it, and
 * only after taking xSharedResourceLock. */
static volatile uint32_t ulSharedResource = 0U;

/* Separate sink used only to stop the compiler discarding CPU-bound work. */
static volatile uint32_t ulComputationSink = 0U;

static void prvTask1High( void *pvParameters );
static void prvTask2Medium( void *pvParameters );
static void prvTask3Low( void *pvParameters );
static void prvLoggerTask( void *pvParameters );
static void prvCpuWork( uint32_t ui32Iterations, uint32_t ui32Salt );
static uint32_t prvTicksToMs( TickType_t xTicks );
static void prvPrintBanner( void );
static void prvLogEvent( LogEventId_t eEvent,
                         TickType_t xEventTick,
                         uint32_t ui32Pass,
                         uint32_t ui32Arg1,
                         uint32_t ui32Arg2,
                         uint32_t ui32Arg3 );

void vCreatePriorityInversionTasks( void )
{
    xLogQueue = xQueueCreate( LOG_QUEUE_LENGTH, sizeof( LogEvent_t ) );

    if( xLogQueue == NULL )
    {
        UARTprintf( "Failed to create logger queue\r\n" );
        return;
    }

#if ( DEMO_USE_MUTEX != 0 )
    xSharedResourceLock = xSemaphoreCreateMutex();
#else
    xSharedResourceLock = xSemaphoreCreateBinary();
#endif

    if( xSharedResourceLock == NULL )
    {
        UARTprintf( "Failed to create shared resource lock\r\n" );
        return;
    }

    vTraceLabRegisterObjects( xSharedResourceLock, xLogQueue );

#if ( DEMO_USE_MUTEX == 0 )
    /* Binary semaphores are created empty, so give once to make the resource
     * initially available. Mutexes are created available and must not be
     * manually given before they have been taken. */
    xSemaphoreGive( xSharedResourceLock );
#endif

    prvPrintBanner();

    xTaskCreate( prvLoggerTask,
                 "Logger",
                 TASK_STACK_WORDS,
                 NULL,
                 LOG_TASK_PRIORITY,
                 NULL );

    xTaskCreate( prvTask3Low,
                 "Task3_LOW",
                 TASK_STACK_WORDS,
                 NULL,
                 TASK3_LOW_PRIORITY,
                 NULL );

    xTaskCreate( prvTask2Medium,
                 "Task2_MED",
                 TASK_STACK_WORDS,
                 NULL,
                 TASK2_MEDIUM_PRIORITY,
                 NULL );

    xTaskCreate( prvTask1High,
                 "Task1_HIGH",
                 TASK_STACK_WORDS,
                 NULL,
                 TASK1_HIGH_PRIORITY,
                 NULL );
}

static void prvPrintBanner( void )
{
    UARTprintf( "\r\n----------------------------------------\r\n" );
    UARTprintf( "EGH456 Lab 6: Priority inversion demo\r\n" );
#if ( DEMO_USE_MUTEX != 0 )
    UARTprintf( "Lock type: FreeRTOS MUTEX (priority inheritance enabled)\r\n" );
#else
    UARTprintf( "Lock type: binary SEMAPHORE (priority inversion visible)\r\n" );
#endif
    UARTprintf( "Task priorities: Task1_HIGH=%u Task2_MEDIUM=%u Task3_LOW=%u\r\n",
                ( unsigned int ) TASK1_HIGH_PRIORITY,
                ( unsigned int ) TASK2_MEDIUM_PRIORITY,
                ( unsigned int ) TASK3_LOW_PRIORITY );
    UARTprintf( "Medium iterations: %u\r\n",
                ( unsigned int ) MEDIUM_WORK_ITERATIONS );
    UARTprintf( "Change MEDIUM_WORK_ITERATIONS in priority_config.h for Task B.\r\n" );
    UARTprintf( "----------------------------------------\r\n\r\n" );
}

static void prvTask3Low( void *pvParameters )
{
    TickType_t xLastWakeTime;
    TickType_t xWantTick;
    TickType_t xEnterTick;
    TickType_t xReleaseTick;
    uint32_t ui32Pass;

    ( void ) pvParameters;

    ui32Pass = 1U;
    xLastWakeTime = xTaskGetTickCount();

    for( ;; )
    {
        /* Take the resource immediately.  Do not print to UART first, because
         * slow UART output can let Task1_HIGH run before Task3_LOW owns the
         * shared resource. */
        xWantTick = xTaskGetTickCount();
        prvLogEvent( LOG_LOW_WANTS, xWantTick, ui32Pass, 0U, 0U, 0U );

        if( xSemaphoreTake( xSharedResourceLock, portMAX_DELAY ) == pdTRUE )
        {
            xEnterTick = xTaskGetTickCount();
            prvLogEvent( LOG_LOW_ACQUIRED,
                         xEnterTick,
                         ui32Pass,
                         ( uint32_t ) uxTaskPriorityGet( NULL ),
                         0U,
                         0U );

            LEDWrite( LED_D1, LED_D1 );

            ulSharedResource = ui32Pass;
            prvCpuWork( LOW_CRITICAL_WORK_ITERATIONS, 0x30000000U + ui32Pass );
            ulSharedResource += 1000U;

            LEDWrite( LED_D1, 0U );
            xReleaseTick = xTaskGetTickCount();

            /* Queue the release event before giving the lock so the printed
             * event order matches the actual order.  The give occurs
             * immediately after this queue operation. */
            prvLogEvent( LOG_LOW_RELEASED,
                         xReleaseTick,
                         ui32Pass,
                         prvTicksToMs( xReleaseTick - xEnterTick ),
                         ( uint32_t ) ulSharedResource,
                         ( uint32_t ) uxTaskPriorityGet( NULL ) );

            xSemaphoreGive( xSharedResourceLock );
        }

        ui32Pass++;
        vTaskDelayUntil( &xLastWakeTime, pdMS_TO_TICKS( DEMO_PERIOD_MS ) );
    }
}

static void prvTask2Medium( void *pvParameters )
{
    TickType_t xLastWakeTime;
    TickType_t xStartTick;
    TickType_t xEndTick;
    uint32_t ui32Pass;

    ( void ) pvParameters;

    vTaskDelay( pdMS_TO_TICKS( MEDIUM_TASK_START_OFFSET_MS ) );
    xLastWakeTime = xTaskGetTickCount();
    ui32Pass = 1U;

    for( ;; )
    {
        xStartTick = xTaskGetTickCount();
        prvLogEvent( LOG_MEDIUM_START,
                     xStartTick,
                     ui32Pass,
                     MEDIUM_WORK_ITERATIONS,
                     0U,
                     0U );

        LEDWrite( LED_D2, LED_D2 );
        prvCpuWork( MEDIUM_WORK_ITERATIONS, 0x20000000U + ui32Pass );
        LEDWrite( LED_D2, 0U );

        xEndTick = xTaskGetTickCount();
        prvLogEvent( LOG_MEDIUM_END, xEndTick, ui32Pass, 0U, 0U, 0U );

        ui32Pass++;
        vTaskDelayUntil( &xLastWakeTime, pdMS_TO_TICKS( DEMO_PERIOD_MS ) );
    }
}

static void prvTask1High( void *pvParameters )
{
    TickType_t xLastWakeTime;
    TickType_t xRequestTick;
    TickType_t xAcquireTick;
    TickType_t xReleaseTick;
    uint32_t ui32Pass;
    static bool bLed4On = false;

    ( void ) pvParameters;

    vTaskDelay( pdMS_TO_TICKS( HIGH_TASK_START_OFFSET_MS ) );
    xLastWakeTime = xTaskGetTickCount();
    ui32Pass = 1U;

    for( ;; )
    {
        xRequestTick = xTaskGetTickCount();
        prvLogEvent( LOG_HIGH_REQUEST, xRequestTick, ui32Pass, 0U, 0U, 0U );

        if( xSemaphoreTake( xSharedResourceLock, portMAX_DELAY ) == pdTRUE )
        {
            xAcquireTick = xTaskGetTickCount();
            prvLogEvent( LOG_HIGH_ACQUIRED,
                         xAcquireTick,
                         ui32Pass,
                         prvTicksToMs( xAcquireTick - xRequestTick ),
                         0U,
                         0U );

            LEDWrite( LED_D3, LED_D3 );

            ulSharedResource += 1U;
            prvCpuWork( HIGH_CRITICAL_WORK_ITERATIONS, 0x10000000U + ui32Pass );
            ulSharedResource += 10U;

            LEDWrite( LED_D3, 0U );
            xReleaseTick = xTaskGetTickCount();

            prvLogEvent( LOG_HIGH_LEAVE,
                         xReleaseTick,
                         ui32Pass,
                         ( uint32_t ) ulSharedResource,
                         0U,
                         0U );

            prvLogEvent( LOG_HIGH_REPORT,
                         xReleaseTick,
                         ui32Pass,
                         prvTicksToMs( xReleaseTick - xRequestTick ),
                         prvTicksToMs( xAcquireTick - xRequestTick ),
                         prvTicksToMs( xReleaseTick - xAcquireTick ) );

            xSemaphoreGive( xSharedResourceLock );

            bLed4On = !bLed4On;
            LEDWrite( LED_D4, bLed4On ? LED_D4 : 0U );
        }

        ui32Pass++;
        vTaskDelayUntil( &xLastWakeTime, pdMS_TO_TICKS( DEMO_PERIOD_MS ) );
    }
}

static void prvLoggerTask( void *pvParameters )
{
    LogEvent_t xEvent;

    ( void ) pvParameters;

    for( ;; )
    {
        if( xQueueReceive( xLogQueue, &xEvent, portMAX_DELAY ) == pdTRUE )
        {
            switch( xEvent.eEvent )
            {
                case LOG_LOW_WANTS:
                    UARTprintf( "[%u ms] Task3_LOW    pass %u wants shared resource\r\n",
                                ( unsigned int ) xEvent.ui32TimeMs,
                                ( unsigned int ) xEvent.ui32Pass );
                    break;

                case LOG_LOW_ACQUIRED:
                    UARTprintf( "[%u ms] Task3_LOW    pass %u ACQUIRED shared resource\r\n",
                                ( unsigned int ) xEvent.ui32TimeMs,
                                ( unsigned int ) xEvent.ui32Pass );
                    break;

                case LOG_LOW_RELEASED:
                    UARTprintf( "[%u ms] Task3_LOW    pass %u RELEASED critical section held=%u ms shared=%u\r\n",
                                ( unsigned int ) xEvent.ui32TimeMs,
                                ( unsigned int ) xEvent.ui32Pass,
                                ( unsigned int ) xEvent.ui32Arg1,
                                ( unsigned int ) xEvent.ui32Arg2 );
                    break;

                case LOG_MEDIUM_START:
                    UARTprintf( "[%u ms] Task2_MEDIUM pass %u START non-critical computation iterations=%u\r\n",
                                ( unsigned int ) xEvent.ui32TimeMs,
                                ( unsigned int ) xEvent.ui32Pass,
                                ( unsigned int ) xEvent.ui32Arg1 );
                    break;

                case LOG_MEDIUM_END:
                    UARTprintf( "[%u ms] Task2_MEDIUM pass %u END non-critical computation\r\n",
                                ( unsigned int ) xEvent.ui32TimeMs,
                                ( unsigned int ) xEvent.ui32Pass );
                    break;

                case LOG_HIGH_REQUEST:
                    UARTprintf( "[%u ms] Task1_HIGH   pass %u ENTER/request critical section\r\n",
                                ( unsigned int ) xEvent.ui32TimeMs,
                                ( unsigned int ) xEvent.ui32Pass );
                    break;

                case LOG_HIGH_ACQUIRED:
                    UARTprintf( "[%u ms] Task1_HIGH   pass %u ACQUIRED after waiting %u ms\r\n",
                                ( unsigned int ) xEvent.ui32TimeMs,
                                ( unsigned int ) xEvent.ui32Pass,
                                ( unsigned int ) xEvent.ui32Arg1 );
                    break;

                case LOG_HIGH_LEAVE:
                    UARTprintf( "[%u ms] Task1_HIGH   pass %u LEAVE critical section shared=%u\r\n",
                                ( unsigned int ) xEvent.ui32TimeMs,
                                ( unsigned int ) xEvent.ui32Pass,
                                ( unsigned int ) xEvent.ui32Arg1 );
                    break;

                case LOG_HIGH_REPORT:
                    UARTprintf( "REPORT pass %u: Task1_HIGH request-to-release=%u ms, wait=%u ms, own-critical-work=%u ms\r\n\r\n",
                                ( unsigned int ) xEvent.ui32Pass,
                                ( unsigned int ) xEvent.ui32Arg1,
                                ( unsigned int ) xEvent.ui32Arg2,
                                ( unsigned int ) xEvent.ui32Arg3 );
                    break;

                default:
                    UARTprintf( "Logger received unknown event\r\n" );
                    break;
            }
        }
    }
}

static void prvLogEvent( LogEventId_t eEvent,
                         TickType_t xEventTick,
                         uint32_t ui32Pass,
                         uint32_t ui32Arg1,
                         uint32_t ui32Arg2,
                         uint32_t ui32Arg3 )
{
    LogEvent_t xEvent;

    xEvent.eEvent = eEvent;
    xEvent.ui32TimeMs = prvTicksToMs( xEventTick );
    xEvent.ui32Pass = ui32Pass;
    xEvent.ui32Arg1 = ui32Arg1;
    xEvent.ui32Arg2 = ui32Arg2;
    xEvent.ui32Arg3 = ui32Arg3;

    vTraceLabLogEvent( ( TraceLabEventId_t ) eEvent,
                       ui32Pass,
                       ui32Arg1,
                       ui32Arg2,
                       ui32Arg3 );

    if( xLogQueue != NULL )
    {
        ( void ) xQueueSend( xLogQueue, &xEvent, 0U );
    }
}

static void prvCpuWork( uint32_t ui32Iterations, uint32_t ui32Salt )
{
    uint32_t ui32Index;
    volatile uint32_t ui32Accumulator;

    /* The arithmetic is deliberately simple. SysCtlDelay provides predictable
     * CPU-bound work on TM4C devices and still allows interrupts, including the
     * FreeRTOS tick, to occur. */
    SysCtlDelay( ui32Iterations );

    /* Extra volatile operation so each call leaves a visible side effect. */
    ui32Accumulator = ulComputationSink ^ ui32Salt ^ ui32Iterations;
    for( ui32Index = 0U; ui32Index < 32U; ui32Index++ )
    {
        ui32Accumulator = ( ui32Accumulator * 1664525U ) + 1013904223U + ui32Index;
    }
    ulComputationSink = ui32Accumulator;
}

static uint32_t prvTicksToMs( TickType_t xTicks )
{
    return ( uint32_t ) ( xTicks * portTICK_PERIOD_MS );
}
