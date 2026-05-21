# Percepio View — Install & Open Project (Mac + Lab)

## Important: your Mac (Apple Silicon)

Percepio View **does not run natively on macOS** or on **ARM Macs** (M1/M2/M3/M4).

Official support: **Windows** or **Linux x86-64** only.  
Source: [Getting Started — Percepio View on FreeRTOS](https://traceviewer.io/getting-started-freertos-view/)

**You cannot install the GUI on this Mac like a normal Mac app.** Use one of the options below.

---

## Option A — QUT lab / Windows PC (recommended)

1. On a **Windows x86-64** PC, open:  
   https://traceviewer.io/get-view/?target=freertos  
2. Download the **Windows installer** and run it.
3. Copy your trace files from this Mac (USB/cloud):
   - `trace_sem.bin`
   - `trace_mutex.bin`
4. In Percepio View: **File → Open → Open File** → select each `.bin`.

Your traces are **already captured** on the board — you only need the viewer on Windows.

---

## Option B — Linux x86-64 VM on Mac (UTM / Parallels)

1. Install **UTM** or **Parallels** with **Ubuntu 22.04 x86_64** (not ARM Ubuntu).
2. In the VM, download from:  
   https://traceviewer.io/get-view/?target=freertos  
   → Linux archive (standalone).
3. Extract and run:
   ```bash
   ./launch-tz.sh
   ```
4. Share the project folder with the VM and open `trace_sem.bin` / `trace_mutex.bin`.

---

## Option C — Already done on your Mac (no Percepio GUI)

| Step | Status |
|------|--------|
| TraceRecorder in project | Done (`src/trace_recorder/`) |
| Trace build env | `lptm4c1294ncpdt_trace` |
| Capture script | `tools/capture_trace.sh` |
| Semaphore trace file | `trace_sem.bin` |
| Mutex trace file | `trace_mutex.bin` |
| Written Task C answers | `TASK_C_ANSWERS.md` |

Capture again (board plugged in):

```bash
cd "/Users/dungxdayyyy/Desktop/EGH456/Assignment 1/ComputerLab-6/priority_inversion_trace"
bash tools/capture_trace.sh 0
bash tools/capture_trace.sh 1
```

---

## Step 2 — Open project in VS Code / Cursor

**From terminal:**

```bash
cursor "/Users/dungxdayyyy/Desktop/EGH456/Assignment 1/ComputerLab-6/priority_inversion_trace"
```

or:

```bash
code "/Users/dungxdayyyy/Desktop/EGH456/Assignment 1/ComputerLab-6/priority_inversion_trace"
```

**From Finder:**  
`Desktop → EGH456 → Assignment 1 → ComputerLab-6 → priority_inversion_trace`  
→ right-click → **Open with Cursor** (or VS Code).

**In the IDE:**

1. PlatformIO environment: **`lptm4c1294ncpdt_trace`** (Task C) or **`lptm4c1294ncpdt`** (Tasks A/B UART).
2. Run & Debug → **PIO Debug (Trace) — Task C** (added in `.vscode/launch.json`).

---

## Percepio capture (VS Code + board) — recap

1. `priority_config.h`: `DEMO_USE_MUTEX` **0** or **1**
2. Build/upload: **`lptm4c1294ncpdt_trace`**
3. Serial monitor: 115200 — confirm `REPORT` lines
4. **PIO Debug (Trace)** → run ~12 s → **Pause**
5. Debug Console:
   ```gdb
   -exec dump binary memory trace_sram.bin 0x20000000 0x20040000
   ```
6. Open `trace_sram.bin` in **Percepio View on Windows/Linux** (not on Mac).

**Automated (Mac terminal, no Percepio GUI):**

```bash
bash tools/capture_trace.sh 0
bash tools/capture_trace.sh 1
```

---

## Tutor evidence without Mac Percepio

- Show **`trace_sem.bin`** and **`trace_mutex.bin`** on a **lab Windows PC** with Percepio View, **or**
- Show **`TASK_C_ANSWERS.md`** + UART logs from Tasks A/B + explain you captured traces on Mac and view on Windows.

---

## Links

- Download: https://traceviewer.io/get-view/?target=freertos  
- Getting started: https://traceviewer.io/getting-started-freertos-view/  
- Project trace guide: `TRACE_RECORDER_INTEGRATION.md`
