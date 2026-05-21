# EGH456 Lab 6 — Task C Answers (Percepio View)

Use environment **`lptm4c1294ncpdt_trace`** and `DEMO_USE_MUTEX` 0 then 1.  
Trace files (after capture): `trace_sem.bin`, `trace_mutex.bin`.

---

## Setup checklist (VS Code)

1. `src/priority_config.h` → `#define DEMO_USE_MUTEX 0` (then `1` for second trace)
2. PlatformIO environment → **`lptm4c1294ncpdt_trace`**
3. **Upload** (board connected)
4. **PIO Debug (Trace)** — run a few passes (~12 s), see `REPORT` on serial 115200
5. **Pause/Halt** the debugger
6. Debug Console:
   ```gdb
   -exec dump binary memory trace_sram.bin 0x20000000 0x20040000
   ```
7. **Percepio View** → File → Open → `trace_sram.bin` (or `trace_sem.bin` / `trace_mutex.bin`)

Automated capture (board connected):
```bash
bash tools/capture_trace.sh 0   # semaphore → trace_sem.bin
bash tools/capture_trace.sh 1   # mutex     → trace_mutex.bin
```

---

## Question 1 — Binary semaphore trace (1.0 mark)

**Show:** `DEMO_USE_MUTEX 0`, object **`SharedSem`**.

**Mark on trace (one pass, zoom ~4 s period):**

| When | What to mark |
|------|----------------|
| **A** | `Task3_LOW` running, takes/holds **SharedSem** (LED D1 / `LOW acquired`) |
| **B** | `Task1_HIGH` blocks on **SharedSem** (`HIGH request … no boost`) — **not running** |
| **C** | While B: **`Task2_MED` runs** — gap where HIGH is blocked but MED has CPU |
| **D** | `Task3_LOW` releases **SharedSem** at **low priority** (`LOW release … priority=1`) |
| **E** | `Task1_HIGH` runs, short critical section, `HIGH acquired` |

**UART match (your board, 1× medium):** wait **360 ms**, `Task2_MEDIUM` START/END between HIGH request and LOW release.

**Evidence for tutor:** Screenshot with labels A–E on timeline + filter `SharedSem` or `Task1_HIGH`.

---

## Question 2 — Mutex trace (0.5 mark)

**Show:** `DEMO_USE_MUTEX 1`, object **`SharedMutex`**.

**Mark where priority inheritance changes scheduling:**

| When | What to mark |
|------|----------------|
| **1** | `Task3_LOW` holds **SharedMutex** |
| **2** | `Task1_HIGH` blocks on **SharedMutex** → **`Task3_LOW` inherits high priority** (runs at priority 3, not 1) |
| **3** | **`Task2_MED` does not run** between HIGH block and LOW release (or only after release) |
| **4** | `LOW release … priority=3` (inherited) then `HIGH acquired` with short wait (~**160 ms** on your board) |

**Key custom event:** `LOW release pass=… priority=…`  
- Semaphore: **priority=1** (low)  
- Mutex: **priority=3** (inherited from Task1_HIGH)

---

## Question 3 — Main difference (1.0 mark)

| | Binary semaphore (`SharedSem`) | Mutex (`SharedMutex`) |
|---|-------------------------------|------------------------|
| Priority inheritance | **No** | **Yes** — `Task3_LOW` boosted to HIGH’s priority |
| While HIGH blocked | **Task2_MED runs** and preempts LOW | **Task2_MED cannot** preempt boosted LOW |
| HIGH wait time (your board) | **~360 ms** (1× medium) | **~160 ms** |
| Why MED extends delay | MED preempts LOW → LOW cannot release → HIGH stays blocked | LOW finishes at inherited priority → MED waits until after release |

**One sentence:** In semaphore mode the medium task indirectly blocks the high task by delaying the low holder; in mutex mode inheritance lets the low holder finish first, so medium work no longer adds to the high task’s wait.

---

## Question 4 — TzCtrl vs Task2_MED (0.5 mark)

| | **TzCtrl** | **Task2_MED** |
|---|------------|----------------|
| Purpose | Percepio **trace recorder control** (flush/buffer) | Lab **medium-priority demo task** (CPU work, no shared resource) |
| Part of inversion demo? | **No** | **Yes** — causes inversion in semaphore mode |
| UART name | Not printed on UART | Printed as **Task2_MEDIUM** |
| Trace name | **TzCtrl** | **Task2_MED** (same task) |

**Trace vs UART:** UART `REPORT` gives **380/360/20 ms** (semaphore) and **180/160/20 ms** (mutex). Trace shows **why**: MED running in the gap (semaphore) vs MED starting **after** HIGH acquires (mutex, see UART lines at 4200 ms: HIGH done, then `Task2_MEDIUM START`).

**Do not confuse** `TzCtrl` activity with medium-task computation — filter **`Task2_MED`** for Task C evidence.

---

## Tutor evidence summary

| Required | File / action |
|----------|----------------|
| Semaphore trace | Screenshot or `trace_sem.bin` + Percepio demo |
| Mutex trace | Screenshot or `trace_mutex.bin` + Percepio demo |
| Both `DEMO_USE_MUTEX` values | Two captures |

---

## Annotated timeline (semaphore — conceptual)

```
Task3_LOW  [====holds SharedSem====........release]
Task1_HIGH      [blocked.................][run]
Task2_MED            [===CPU work===]
                      ^ Task2_MED runs while Task1_HIGH blocked
```

## Annotated timeline (mutex — conceptual)

```
Task3_LOW  [====holds SharedMutex @ inherited HIGH prio====release]
Task1_HIGH      [blocked][run]
Task2_MED                              [===CPU after release===]
```
