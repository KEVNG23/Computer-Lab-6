# Percepio TraceRecorder source files go here

The priority inversion project is prepared for Percepio View / Tracealyzer, but
TraceRecorder itself is not bundled here.  Copy the TraceRecorder source files
from the Percepio View installation directory or from the Apache-2.0
`percepio/TraceRecorderSource` repository.

Use this folder layout:

```text
src/trace_recorder/
  trc*.c                                  copied from TraceRecorder root
  include/*.h                             copied from TraceRecorder/include
  config/trcConfig.h                      provided by this project
  kernelports/FreeRTOS/trcKernelPort.c    copied from TraceRecorder/kernelports/FreeRTOS
  kernelports/FreeRTOS/include/*.h        copied from TraceRecorder/kernelports/FreeRTOS/include
  kernelports/FreeRTOS/config/trcKernelPortConfig.h  provided by this project
  streamports/RingBuffer/include/*.h      copied from TraceRecorder/streamports/RingBuffer/include
  streamports/RingBuffer/config/trcStreamPortConfig.h provided by this project
```

Do not overwrite the three config files supplied by this project unless you are
intentionally changing the recorder setup.

After copying the source, enable tracing by building the `lptm4c1294ncpdt_trace`
PlatformIO environment.  The trace environment sets:

```ini
-DENABLE_PERCEPIO_TRACE=1
```

The project uses RingBuffer snapshot recording so students can pause the target
and export SRAM to a `.bin` file for Percepio View.
