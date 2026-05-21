#!/bin/bash
# Build, upload, and capture REPORT lines for Lab 6 Tasks A/B.
set -euo pipefail

PIO="$HOME/.platformio/penv/bin/pio"
PYTHON="$HOME/.platformio/penv/bin/python3"
PROJECT="/Users/dungxdayyyy/Desktop/EGH456/Assignment 1/ComputerLab-6/priority_inversion_trace"
CONFIG="$PROJECT/src/priority_config.h"
PORT="/dev/cu.usbmodem0F00C4E41"
CAPTURE="$PROJECT/tools/capture_uart.py"
OUT="$PROJECT/tools/measurement_results.txt"

cd "$PROJECT"
: > "$OUT"

patch_config() {
  local mutex="$1"
  local medium_mult="$2"
  sed -i '' "s/^#define DEMO_USE_MUTEX.*/#define DEMO_USE_MUTEX                  ${mutex}/" "$CONFIG"
  sed -i '' "s|^#define MEDIUM_WORK_ITERATIONS.*|#define MEDIUM_WORK_ITERATIONS          ( WORK_ITERATIONS_PER_MS * ${medium_mult}U )|" "$CONFIG"
}

run_case() {
  local label="$1"
  local mutex="$2"
  local medium_mult="$3"
  local capture_s="${4:-12}"

  echo "===== ${label} (mutex=${mutex}, medium=${medium_mult}) =====" | tee -a "$OUT"
  patch_config "$mutex" "$medium_mult"
  "$PIO" run -e lptm4c1294ncpdt -t upload --upload-port "$PORT" >/dev/null
  sleep 1
  "$PYTHON" "$CAPTURE" "$capture_s" 2>&1 | tee -a "$OUT"
  echo "" >> "$OUT"
}

echo "Lab 6 measurements $(date)" | tee "$OUT"

# Task A / B semaphore sweep
patch_config 0 200
run_case "TaskA_semaphore_1x_passes" 0 200 25

for mult in 100 200 400 800 1600; do
  factor=""
  case "$mult" in
    100) factor="0.5x" ;;
    200) factor="1x" ;;
    400) factor="2x" ;;
    800) factor="4x" ;;
    1600) factor="8x" ;;
  esac
  cap=15
  [ "$mult" -eq 1600 ] && cap=25
  run_case "TaskB_semaphore_${factor}" 0 "$mult" "$cap"
done

# Mutex at 1x and 8x medium (shows medium no longer matters)
run_case "TaskB_mutex_1x" 1 200 15
run_case "TaskB_mutex_8x" 1 1600 25

# Restore default lab settings
patch_config 0 200

echo "Done. Results in $OUT"
