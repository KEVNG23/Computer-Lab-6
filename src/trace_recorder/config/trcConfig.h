/*
 * trcConfig.h for EGH456 priority_inversion.
 * Intended for Percepio TraceRecorder v4.x with the FreeRTOS kernel port and
 * RingBuffer stream port.  Keep this file in the project when copying the
 * TraceRecorder source files.
 */
#ifndef TRC_CONFIG_H
#define TRC_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* TM4C1294 is a Cortex-M4.  TraceRecorder's ARM Cortex-M hardware port can use
 * DWT cycle timing on Cortex-M3/M4/M7.  If your local TraceRecorder/CMSIS setup
 * cannot resolve DWT/CoreDebug symbols, define TRC_CFG_ARM_CM_USE_SYSTICK in
 * the build flags to use SysTick timestamping instead. */

/* TivaWare does not ship standard CMSIS device headers, so __CORTEX_M and the
 * PRIMASK intrinsics are not available.  trcHardwarePort.h uses __CORTEX_M as
 * a presence check, and uses __get_PRIMASK/__set_PRIMASK for critical sections.
 * Provide them here for the TM4C1294NCPDT (Cortex-M4). */
#ifndef __CORTEX_M
#define __CORTEX_M 4

static inline unsigned int __get_PRIMASK(void)
{
    unsigned int result;
    __asm volatile ("MRS %0, primask" : "=r" (result) :: "memory");
    return result;
}

static inline void __set_PRIMASK(unsigned int priMask)
{
    __asm volatile ("MSR primask, %0" :: "r" (priMask) : "memory");
}
#endif /* __CORTEX_M */

#define TRC_CFG_HARDWARE_PORT                   TRC_HARDWARE_PORT_ARM_Cortex_M
/* TRC_CFG_ARM_CM_USE_SYSTICK intentionally NOT defined: use the DWT cycle
 * counter (0xE0001004) for high-resolution 120 MHz timestamps on Cortex-M4.
 * xTraceHardwarePortInitCortexM() enables DEMCR.TRCENA and DWT.CYCCNTENA
 * automatically when xTraceEnable() is called. */

#define TRC_CFG_SCHEDULING_ONLY                 0
#define TRC_CFG_INCLUDE_MEMMANG_EVENTS          1
#define TRC_CFG_INCLUDE_USER_EVENTS             1
#define TRC_CFG_INCLUDE_ISR_TRACING             1
#define TRC_CFG_INCLUDE_READY_EVENTS            1
#define TRC_CFG_INCLUDE_OSTICK_EVENTS           0

#define TRC_CFG_ENTRY_SLOTS                     96
#define TRC_CFG_ENTRY_SYMBOL_MAX_LENGTH         28

#define TRC_CFG_ENABLE_TASK_MONITOR             0
#define TRC_CFG_TASK_MONITOR_MAX_TASKS          10
#define TRC_CFG_ENABLE_STACK_MONITOR            0
#define TRC_CFG_STACK_MONITOR_MAX_TASKS         10
#define TRC_CFG_STACK_MONITOR_MAX_REPORTS       1
#define TRC_CFG_CTRL_TASK_PRIORITY              1
#define TRC_CFG_CTRL_TASK_DELAY                 10
#define TRC_CFG_CTRL_TASK_STACK_SIZE            256

#define TRC_CFG_RECORDER_BUFFER_ALLOCATION      TRC_RECORDER_BUFFER_ALLOCATION_STATIC
#define TRC_CFG_MAX_ISR_NESTING                 4
#define TRC_CFG_ISR_TAILCHAINING_THRESHOLD      0
#define TRC_CFG_RECORDER_DATA_INIT              1
#define TRC_CFG_RECORDER_DATA_ATTRIBUTE
#define TRC_CFG_USE_TRACE_ASSERT                0

#ifdef __cplusplus
}
#endif

#endif /* TRC_CONFIG_H */
