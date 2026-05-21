#ifndef PRIORITY_CONFIG_H
#define PRIORITY_CONFIG_H

#include <stdint.h>
#include "FreeRTOS.h"

/*
 * Lab switch:
 *   0 = use a binary semaphore.  This demonstrates priority inversion.
 *   1 = use a FreeRTOS mutex.  This demonstrates priority inheritance.
 *
 * Task B asks students to edit the code from semaphore to mutex.  Keeping the
 * switch here makes the two versions easy to build and compare.
 */
#define DEMO_USE_MUTEX                  0

/* The demo repeats once per period.  Increase if using very large workloads. */
#define DEMO_PERIOD_MS                  4000U

/* Offsets ensure Task3_LOW takes the resource before Task1_HIGH asks for it. */
#define HIGH_TASK_START_OFFSET_MS       20U
#define MEDIUM_TASK_START_OFFSET_MS     30U

/*
 * SysCtlDelay(count) consumes approximately 3 CPU cycles per count.  At
 * 120 MHz this macro gives roughly one millisecond of CPU-bound computation.
 */
#define WORK_ITERATIONS_PER_MS          ( configCPU_CLOCK_HZ / 3000U )

/* Low task holds the shared resource long enough for the other tasks to arrive. */
#define LOW_CRITICAL_WORK_ITERATIONS    ( WORK_ITERATIONS_PER_MS * 180U )

/* High task's own critical-section work is intentionally short. */
#define HIGH_CRITICAL_WORK_ITERATIONS   ( WORK_ITERATIONS_PER_MS * 20U )

/*
 * Task B: edit this value by factors 0.5, 2, 4, and 8.
 * Examples:
 *   0.5x: ( WORK_ITERATIONS_PER_MS * 100U )
 *   2x:   ( WORK_ITERATIONS_PER_MS * 400U )
 *   4x:   ( WORK_ITERATIONS_PER_MS * 800U )
 *   8x:   ( WORK_ITERATIONS_PER_MS * 1600U )
 */
#define MEDIUM_WORK_ITERATIONS          ( WORK_ITERATIONS_PER_MS * 200U )

#endif /* PRIORITY_CONFIG_H */
