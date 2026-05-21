# EGH456 Lab 6: Priority Inversion Example

This project is used for **EGH456 Laboratory Exercise 6: Priority Inversion**.

The aim of this lab is to observe how a high-priority task can be delayed by a lower-priority task holding a shared resource, and how a FreeRTOS mutex can reduce this problem using priority inheritance.

The project has two related versions:

| Build environment | Purpose |
|---|---|
| `lptm4c1294ncpdt` | UART-only version for Tasks A and B |
| `lptm4c1294ncpdt_trace` | Trace-enabled version for Task C using Percepio View |

The trace-enabled version includes the Percepio TraceRecorder source files and configuration required for this lab.

## What the example demonstrates

The program creates three main FreeRTOS tasks:

| Task | Priority | Uses shared resource? | Purpose |
|---|---:|---|---|
| `Task1_HIGH` | High | Yes | Requests the shared resource after the low-priority task already has it. This is the task whose delay is measured. |
| `Task2_MEDIUM` | Medium | No | Performs CPU-bound work. In semaphore mode, it delays the low-priority task from releasing the shared resource. |
| `Task3_LOW` | Low | Yes | Takes the shared resource first and performs work while holding it. |

There is also a low-priority `Logger` task used to print UART messages without changing the timing of the three demonstration tasks.

## LEDs

| LED | Meaning |
|---|---|
| D1 | `Task3_LOW` is inside the protected critical section |
| D2 | `Task2_MEDIUM` is doing non-critical computation |
| D3 | `Task1_HIGH` is inside the protected critical section |
| D4 | Toggles after each high-priority pass |

## Important configuration file

Most lab settings are in:

```text
src/priority_config.h
```

The main switch is:

```c
#define DEMO_USE_MUTEX 0
```

Use:

```c
#define DEMO_USE_MUTEX 0
```

for the binary semaphore version.

Use:

```c
#define DEMO_USE_MUTEX 1
```

for the mutex version with priority inheritance.

## Running the UART-only version

Use this build environment:

```text
lptm4c1294ncpdt
```

Steps:

1. Open the project in VS Code with PlatformIO.
2. Build and upload using `lptm4c1294ncpdt`.
3. Open a serial terminal at:

```text
115200 baud, 8-N-1
```

4. Watch the lines beginning with:

```text
REPORT pass ...
```

Example:

```text
REPORT pass 2: Task1_HIGH request-to-release=397 ms, wait=377 ms, own-critical-work=20 ms
```

These values mean:

| Field | Meaning |
|---|---|
| `request-to-release` | Total time from when `Task1_HIGH` requested the shared resource until it finished its own critical-section work |
| `wait` | Time `Task1_HIGH` spent blocked waiting for the shared resource |
| `own-critical-work` | Time `Task1_HIGH` spent doing its own work after it acquired the resource |

The priority inversion delay is mainly visible in the `wait` and `request-to-release` values.

## Task A: semaphore behaviour

Start with:

```c
#define DEMO_USE_MUTEX 0
```



## Task B: changing the medium task workload

Edit this macro in `src/priority_config.h`:

```c
#define MEDIUM_WORK_ITERATIONS ( WORK_ITERATIONS_PER_MS * 200U )
```

Try the workload factors required in the lab:

```c
// 0.5x
#define MEDIUM_WORK_ITERATIONS ( WORK_ITERATIONS_PER_MS * 100U )

// 1x
#define MEDIUM_WORK_ITERATIONS ( WORK_ITERATIONS_PER_MS * 200U )

// 2x
#define MEDIUM_WORK_ITERATIONS ( WORK_ITERATIONS_PER_MS * 400U )

// 4x
#define MEDIUM_WORK_ITERATIONS ( WORK_ITERATIONS_PER_MS * 800U )

// 8x
#define MEDIUM_WORK_ITERATIONS ( WORK_ITERATIONS_PER_MS * 1600U )
```

For each value, rebuild, run the program, and record the `Task1_HIGH` timing from the `REPORT` lines.

In binary semaphore mode, increasing `MEDIUM_WORK_ITERATIONS` should increase the time that `Task1_HIGH` waits.

## Switching to a mutex

Change:

```c
#define DEMO_USE_MUTEX 1
```

This creates the shared-resource lock using:

```c
xSemaphoreCreateMutex()
```


```

## Running the Percepio trace version

Use this build environment:

```text
lptm4c1294ncpdt_trace
```

The trace build records:

- FreeRTOS task switches
- semaphore and mutex events
- queue events
- custom Lab 6 trace events

The useful object names in Percepio View are:

| Name | Meaning |
|---|---|
| `Task1_HIGH` | High-priority task |
| `Task2_MED` | Medium-priority task in the trace view |
| `Task3_LOW` | Low-priority task |
| `Logger` | UART logging task |
| `TzCtrl` | Percepio trace control task |
| `SharedSem` | Shared binary semaphore |
| `SharedMutex` | Shared mutex |

Note: `Task2_MED` in Percepio View is the same task printed as `Task2_MEDIUM` in the UART output.

`TzCtrl` is part of the Percepio tracing system. It is not one of the three priority inversion tasks.

## Suggested trace evidence

For Task C, capture one trace with:

```c
#define DEMO_USE_MUTEX 0
```

and one trace with:

```c
#define DEMO_USE_MUTEX 1
```

In the semaphore trace, look for:

```text
Task3_LOW holds SharedSem
Task1_HIGH blocks on SharedSem
Task2_MED runs while Task1_HIGH is blocked
Task3_LOW releases SharedSem
Task1_HIGH runs
```

In the mutex trace, look for:

```text
Task3_LOW holds SharedMutex
Task1_HIGH blocks on SharedMutex
Task3_LOW inherits the higher priority
Task2_MED does not run ahead of Task3_LOW
Task3_LOW releases SharedMutex
Task1_HIGH runs
```

A useful custom event is:

```text
LOW release pass=... priority=... heldMs=... shared=...
```

In semaphore mode, this should show the low task releasing at its normal low priority.

In mutex mode, this should show the low task releasing while it has temporarily inherited the higher priority.

## Files of interest

| File | Purpose |
|---|---|
| `src/main.c` | Hardware setup, UART setup, trace setup, and FreeRTOS startup |
| `src/led_task.c` | Main priority inversion task implementation |
| `src/led_task.h` | Task creation function declaration |
| `src/priority_config.h` | Lab configuration switches and workload constants |
| `src/trace_lab.c` | Lab-specific Percepio trace setup and user events |
| `src/trace_lab.h` | Trace helper declarations |
| `TRACE_RECORDER_INTEGRATION.md` | Detailed student guide for Percepio trace capture |
| `tools/percepio_snapshot_gdb.txt` | Useful GDB commands for exporting trace data |
