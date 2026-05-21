# EGH456 Lab 6: Percepio View Trace Guide

This guide explains how to use the trace-enabled Lab 6 project with **Percepio View for FreeRTOS**.

The TraceRecorder source files and configuration have already been added to this project. You do not need to copy TraceRecorder into the project.

## Why use a trace tool?

The UART output gives timing numbers such as:

```text
REPORT pass 2: Task1_HIGH request-to-release=397 ms, wait=377 ms, own-critical-work=20 ms
```

Percepio View shows the same behaviour visually. You can see:

- which task is running
- when tasks block
- when tasks become ready
- when context switches occur
- when the binary semaphore or mutex is taken or given

This helps explain why priority inversion occurs and why the mutex version behaves differently.

## Build environments

This project has two useful PlatformIO environments:

| Environment | Use |
|---|---|
| `lptm4c1294ncpdt` | UART-only build |
| `lptm4c1294ncpdt_trace` | Percepio trace-enabled build |

For Task C, use:

```text
lptm4c1294ncpdt_trace
```

This environment enables the trace code using:

```c
ENABLE_PERCEPIO_TRACE=1
```

## Step 1: install Percepio View

Install **Percepio View for FreeRTOS** on your computer.

Percepio View is sufficient for this lab because the project uses a snapshot trace. A snapshot trace stores events in RAM on the microcontroller. After running the program, you halt the target and export the RAM contents to a `.bin` file.

## Step 2: choose semaphore or mutex mode

Open:

```text
src/priority_config.h
```

For the binary semaphore case, use:

```c
#define DEMO_USE_MUTEX 0
```

For the mutex case, use:

```c
#define DEMO_USE_MUTEX 1
```

Build and capture traces for both cases.

## Step 3: build and upload the trace version

In PlatformIO, select:

```text
lptm4c1294ncpdt_trace
```

Then build and upload the project.

You can also open the serial terminal at:

```text
115200 baud, 8-N-1
```

The UART output is still useful for checking that the program is running correctly.

## Step 4: start a debug session

Start a PlatformIO debug session in VS Code.

Let the program run for a few passes. You should see several `REPORT` lines in the UART terminal.

Then halt or suspend the target.

The target must be halted before exporting the snapshot trace. Otherwise the trace buffer may continue changing while it is being copied.

## Step 5: dump the trace snapshot from GDB

In the VS Code Debug Console, run:

```gdb
-exec dump binary memory trace_sram.bin 0x20000000 0x20040000
```

This exports the full 256 KiB SRAM range of the TM4C1294 to:

```text
trace_sram.bin
```

This full-SRAM dump is the simplest method for this lab.

The project also exposes these symbols:

```c
g_pvPercepioTraceBuffer
g_ui32PercepioTraceBufferSize
```

Advanced users can use these symbols to dump only the trace buffer, but this is not required for the lab.

## Step 6: open the trace in Percepio View

Open Percepio View.

Select:

```text
File -> Open -> Open File
```

Open:

```text
trace_sram.bin
```

If the file opens correctly, you should see the Trace View with task rows and an event log.

## What the task names mean

Percepio View should show several tasks:

| Trace name | Meaning |
|---|---|
| `Task1_HIGH` | High-priority task that is delayed by the shared resource |
| `Task2_MED` | Medium-priority CPU-bound task |
| `Task3_LOW` | Low-priority task that takes the shared resource first |
| `Logger` | Low-priority task that prints UART messages |
| `IDLE` | FreeRTOS idle task |
| `TzCtrl` | Percepio trace control task |

`TzCtrl` is not part of the priority inversion example. It is created by the tracing system.

The UART output may call the medium task:

```text
Task2_MEDIUM
```

The trace view may call it:

```text
Task2_MED
```

These refer to the same task.

## Useful object names

The shared resource has different names depending on the mode:

| Mode | Shared object name |
|---|---|
| Binary semaphore | `SharedSem` |
| Mutex | `SharedMutex` |

You can use the Percepio event filter to search for:

```text
SharedSem
SharedMutex
Task1_HIGH
Task2_MED
Task3_LOW
```



## Useful custom trace events

The project adds Lab 6 user events to make the trace easier to read.

Useful events include:

```text
LOW wants pass=...
LOW acquired pass=...
HIGH request pass=...
MED start pass=... iterations=...
MED end pass=...
LOW release pass=... priority=... heldMs=... shared=...
HIGH acquired pass=... waitMs=...
REPORT pass=... totalMs=... waitMs=... ownMs=...
```

The most useful one for comparing semaphore and mutex behaviour is:

```text
LOW release pass=... priority=... heldMs=... shared=...
```

In semaphore mode, the low task should release the resource at its normal low priority.

In mutex mode, the low task should release the mutex while temporarily running at the inherited high priority.



## Troubleshooting

### Percepio View shows `Time moved backwards`

This usually means the wrong memory range was dumped, the target was not halted, or the trace buffer was captured while still changing.

Try this:

1. Run the program for a few passes.
2. Halt or suspend the target.
3. Dump SRAM again:

```gdb
-exec dump binary memory trace_sram.bin 0x20000000 0x20040000
```

4. Reopen the new file in Percepio View.

### The trace opens but contains too many events

Use the event filter in Percepio View and search for:

```text
Task1_HIGH
Task2_MED
Task3_LOW
SharedSem
SharedMutex
```

You can also zoom into a single pass of the program.

### I only see `TzCtrl`, `IDLE`, or `Logger`

Let the program run for longer before halting. The priority inversion sequence repeats approximately every few seconds.

Also check that you built the correct environment:

```text
lptm4c1294ncpdt_trace
```

### The trace file does not open

Check that:

1. You used the trace build environment.
2. The target was halted before dumping memory.
3. The GDB command included `-exec` when typed into the VS Code Debug Console:

```gdb
-exec dump binary memory trace_sram.bin 0x20000000 0x20040000
```

4. You opened the generated `.bin` file in Percepio View.

### UART output works but no trace appears

Check that the trace build environment is selected:

```text
lptm4c1294ncpdt_trace
```

The normal environment:

```text
lptm4c1294ncpdt
```

does not enable Percepio tracing.

## Summary

The UART output gives the timing evidence.

The Percepio trace gives the scheduling evidence.

Together, they should show:

| Mode | Expected result |
|---|---|
| Binary semaphore | `Task2_MED` extends the time that `Task1_HIGH` waits |
| Mutex | `Task3_LOW` inherits priority, so `Task2_MED` does not extend the wait in the same way |

This is the key comparison for Lab 6.
