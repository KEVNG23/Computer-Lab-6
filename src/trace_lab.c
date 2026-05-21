/*
 * trace_lab.c
 *
 * Thin wrapper around Percepio TraceRecorder user events for the EGH456 Lab 6
 * priority inversion demonstration.
 *
 * This file deliberately compiles without TraceRecorder installed.  When
 * ENABLE_PERCEPIO_TRACE is 0, all trace functions are no-ops except queue
 * registry naming.  When ENABLE_PERCEPIO_TRACE is 1, the functions emit
 * Percepio View / Tracealyzer user events that line up with the UART messages.
 */

#include <stdint.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"

#include "trace_lab.h"
#include "priority_config.h"

volatile void *g_pvPercepioTraceBuffer = ( void * ) 0;
volatile uint32_t g_ui32PercepioTraceBufferSize = 0U;

#if ( ENABLE_PERCEPIO_TRACE != 0 )
#include "trcRecorder.h"

static TraceStringHandle_t xLab6TaskChannel = 0;
static TraceStringHandle_t xLab6ReportChannel = 0;
static TraceStringHandle_t xLab6ConfigChannel = 0;
static uint32_t ui32TraceReady = 0U;

static void prvRefreshTraceBufferInfo( void )
{
    void *pvBuffer = ( void * ) 0;
    TraceUnsignedBaseType_t uxBufferSize = 0;

    if( xTraceGetEventBuffer( &pvBuffer, &uxBufferSize ) == TRC_SUCCESS )
    {
        g_pvPercepioTraceBuffer = pvBuffer;
        g_ui32PercepioTraceBufferSize = ( uint32_t ) uxBufferSize;
    }
}
#endif /* ENABLE_PERCEPIO_TRACE */

void vTraceLabInit( void )
{
#if ( ENABLE_PERCEPIO_TRACE != 0 )
    /* Must be called after the clock/timestamp source is configured and before
     * any FreeRTOS object creation.  In RingBuffer snapshot mode, TRC_START
     * records immediately into target RAM. */
    if( xTraceEnable( TRC_START ) == TRC_SUCCESS )
    {
        ui32TraceReady = 1U;

        ( void ) xTraceStringRegister( "Lab6 Tasks", &xLab6TaskChannel );
        ( void ) xTraceStringRegister( "Lab6 Reports", &xLab6ReportChannel );
        ( void ) xTraceStringRegister( "Lab6 Config", &xLab6ConfigChannel );

#if ( DEMO_USE_MUTEX != 0 )
        ( void ) xTracePrintF( xLab6ConfigChannel,
                               "TRACE START lock=MUTEX priority inheritance enabled" );
#else
        ( void ) xTracePrintF( xLab6ConfigChannel,
                               "TRACE START lock=BINARY SEMAPHORE priority inversion visible" );
#endif
        ( void ) xTracePrintF( xLab6ConfigChannel,
                               "Medium iterations %u",
                               ( TraceUnsignedBaseType_t ) MEDIUM_WORK_ITERATIONS );
        prvRefreshTraceBufferInfo();
    }
#endif
}

void vTraceLabRegisterObjects( SemaphoreHandle_t xSharedLock,
                               QueueHandle_t xLoggerQueue )
{
    /* Queue registry names are used by FreeRTOS-aware debuggers and by trace
     * tools to label queues, mutexes, and semaphores. */
#if ( configQUEUE_REGISTRY_SIZE > 0 )
    if( xSharedLock != NULL )
    {
#if ( DEMO_USE_MUTEX != 0 )
        vQueueAddToRegistry( ( QueueHandle_t ) xSharedLock, "SharedMutex" );
#else
        vQueueAddToRegistry( ( QueueHandle_t ) xSharedLock, "SharedSem" );
#endif
    }

    if( xLoggerQueue != NULL )
    {
        vQueueAddToRegistry( xLoggerQueue, "LoggerQ" );
    }
#else
    ( void ) xSharedLock;
    ( void ) xLoggerQueue;
#endif
}

void vTraceLabLogEvent( TraceLabEventId_t eEvent,
                        uint32_t ui32Pass,
                        uint32_t ui32Arg1,
                        uint32_t ui32Arg2,
                        uint32_t ui32Arg3 )
{
#if ( ENABLE_PERCEPIO_TRACE != 0 )
    if( ui32TraceReady == 0U )
    {
        return;
    }

    switch( eEvent )
    {
        case TRACE_LAB_LOW_WANTS:
            ( void ) xTracePrintF( xLab6TaskChannel,
                                   "LOW wants pass=%u",
                                   ( TraceUnsignedBaseType_t ) ui32Pass );
            break;

        case TRACE_LAB_LOW_ACQUIRED:
            ( void ) xTracePrintF( xLab6TaskChannel,
                                   "LOW acquired pass=%u priority=%u",
                                   ( TraceUnsignedBaseType_t ) ui32Pass,
                                   ( TraceUnsignedBaseType_t ) ui32Arg1 );
            break;

        case TRACE_LAB_LOW_RELEASED:
            /* ui32Arg1 = held ms, ui32Arg2 = shared value, ui32Arg3 = current
             * low task priority immediately before releasing the lock.  With a
             * mutex, ui32Arg3 should be the inherited high priority. */
            ( void ) xTracePrintF( xLab6TaskChannel,
                                   "LOW release pass=%u priority=%u heldMs=%u shared=%u",
                                   ( TraceUnsignedBaseType_t ) ui32Pass,
                                   ( TraceUnsignedBaseType_t ) ui32Arg3,
                                   ( TraceUnsignedBaseType_t ) ui32Arg1,
                                   ( TraceUnsignedBaseType_t ) ui32Arg2 );
            break;

        case TRACE_LAB_MEDIUM_START:
            ( void ) xTracePrintF( xLab6TaskChannel,
                                   "MED start pass=%u iterations=%u",
                                   ( TraceUnsignedBaseType_t ) ui32Pass,
                                   ( TraceUnsignedBaseType_t ) ui32Arg1 );
            break;

        case TRACE_LAB_MEDIUM_END:
            ( void ) xTracePrintF( xLab6TaskChannel,
                                   "MED end pass=%u",
                                   ( TraceUnsignedBaseType_t ) ui32Pass );
            break;

        case TRACE_LAB_HIGH_REQUEST:
#if ( DEMO_USE_MUTEX != 0 )
            ( void ) xTracePrintF( xLab6TaskChannel,
                                   "HIGH request pass=%u; mutex should boost LOW",
                                   ( TraceUnsignedBaseType_t ) ui32Pass );
#else
            ( void ) xTracePrintF( xLab6TaskChannel,
                                   "HIGH request pass=%u; binary sem gives no boost",
                                   ( TraceUnsignedBaseType_t ) ui32Pass );
#endif
            break;

        case TRACE_LAB_HIGH_ACQUIRED:
            ( void ) xTracePrintF( xLab6TaskChannel,
                                   "HIGH acquired pass=%u waitMs=%u",
                                   ( TraceUnsignedBaseType_t ) ui32Pass,
                                   ( TraceUnsignedBaseType_t ) ui32Arg1 );
            break;

        case TRACE_LAB_HIGH_LEAVE:
            ( void ) xTracePrintF( xLab6TaskChannel,
                                   "HIGH leave pass=%u shared=%u",
                                   ( TraceUnsignedBaseType_t ) ui32Pass,
                                   ( TraceUnsignedBaseType_t ) ui32Arg1 );
            break;

        case TRACE_LAB_HIGH_REPORT:
            ( void ) xTracePrintF( xLab6ReportChannel,
                                   "REPORT pass=%u totalMs=%u waitMs=%u ownMs=%u",
                                   ( TraceUnsignedBaseType_t ) ui32Pass,
                                   ( TraceUnsignedBaseType_t ) ui32Arg1,
                                   ( TraceUnsignedBaseType_t ) ui32Arg2,
                                   ( TraceUnsignedBaseType_t ) ui32Arg3 );
            prvRefreshTraceBufferInfo();
            break;

        default:
            break;
    }
#else
    ( void ) eEvent;
    ( void ) ui32Pass;
    ( void ) ui32Arg1;
    ( void ) ui32Arg2;
    ( void ) ui32Arg3;
#endif
}
