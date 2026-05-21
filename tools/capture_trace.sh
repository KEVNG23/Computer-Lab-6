#!/bin/bash
# Build trace firmware, upload, run, halt, dump SRAM for Percepio View.
# Usage: ./tools/capture_trace.sh [0|1]
set -euo pipefail

MUTEX="${1:-0}"
PROJECT="/Users/dungxdayyyy/Desktop/EGH456/Assignment 1/ComputerLab-6/priority_inversion_trace"
CONFIG="$PROJECT/src/priority_config.h"
PIO="$HOME/.platformio/penv/bin/pio"
OPENOCD="$HOME/.platformio/packages/tool-openocd/bin/openocd"
OPENOCD_SCRIPTS="$HOME/.platformio/packages/tool-openocd/scripts"
PORT="/dev/cu.usbmodem0F00C4E41"
ENV="lptm4c1294ncpdt_trace"
RUN_SEC=16

if [ "$MUTEX" = "1" ]; then
  OUT="$PROJECT/trace_mutex.bin"
  LABEL="mutex"
else
  OUT="$PROJECT/trace_sem.bin"
  LABEL="semaphore"
fi

cd "$PROJECT"
sed -i '' "s/^#define DEMO_USE_MUTEX.*/#define DEMO_USE_MUTEX                  ${MUTEX}/" "$CONFIG"

echo "=== Task C trace capture: ${LABEL} (DEMO_USE_MUTEX=${MUTEX}) ==="
"$PIO" run -e "$ENV" -t upload --upload-port "$PORT"

echo "Running on target for ${RUN_SEC}s (trace recording to RAM)..."
sleep "$RUN_SEC"

echo "Halting and dumping SRAM to ${OUT} ..."
TMP_OUT="/tmp/lab6_trace_capture.bin"
"$OPENOCD" -s "$OPENOCD_SCRIPTS" -f board/ek-tm4c1294xl.cfg \
  -c "init" -c "halt" \
  -c "dump_image ${TMP_OUT} 0x20000000 0x40000" \
  -c "shutdown" 2>&1 | tail -5
cp -f "$TMP_OUT" "$OUT"

BYTES=$(wc -c < "$OUT" | tr -d ' ')
if [ "$BYTES" != "262144" ]; then
  echo "ERROR: expected 262144 bytes, got $BYTES" >&2
  exit 1
fi

echo "OK: ${OUT} (${BYTES} bytes)"
echo "Open in Percepio View: File -> Open"
