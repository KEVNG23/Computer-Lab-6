#ifndef TRACE_LAB_H
#define TRACE_LAB_H

#include <stdint.h>

#include "FreeRTOS.h"
#include "semphr.h"
#include "queue.h"

/*
 * Optional Percepio View / Tracealyzer integration for EGH456 Lab 6.
 *
 * Default builds do not require TraceRecorder.  To enable tracing, copy the
 * Percepio TraceRecorder source into src/trace_recorder and set
 * -DENABLE_PERCEPIO_TRACE=1 in platformio.ini.
 */
#ifndef ENABLE_PERCEPIO_TRACE
#define ENABLE_PERCEPIO_TRACE 0
#endif

typedef enum
{
    TRACE_LAB_LOW_WANTS = 0,
    TRACE_LAB_LOW_ACQUIRED,
    TRACE_LAB_LOW_RELEASED,
    TRACE_LAB_MEDIUM_START,
    TRACE_LAB_MEDIUM_END,
    TRACE_LAB_HIGH_REQUEST,
    TRACE_LAB_HIGH_ACQUIRED,
    TRACE_LAB_HIGH_LEAVE,
    TRACE_LAB_HIGH_REPORT
} TraceLabEventId_t;

void vTraceLabInit( void );
void vTraceLabRegisterObjects( SemaphoreHandle_t xSharedLock,
                               QueueHandle_t xLoggerQueue );
void vTraceLabLogEvent( TraceLabEventId_t eEvent,
                        uint32_t ui32Pass,
                        uint32_t ui32Arg1,
                        uint32_t ui32Arg2,
                        uint32_t ui32Arg3 );

/* Visible debugger symbols for snapshot extraction.  When TraceRecorder is
 * enabled, vTraceLabInit() attempts to fill these using xTraceGetEventBuffer().
 * If they remain zero with your TraceRecorder version, dump all SRAM instead.
 */
extern volatile void *g_pvPercepioTraceBuffer;
extern volatile uint32_t g_ui32PercepioTraceBufferSize;

#endif /* TRACE_LAB_H */
