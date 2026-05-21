#!/usr/bin/env python3
"""Capture REPORT lines from Lab 6 UART output."""
import re
import sys
import time

import serial

PORT = "/dev/cu.usbmodem0F00C4E41"
BAUD = 115200
TIMEOUT_S = float(sys.argv[1]) if len(sys.argv) > 1 else 18.0

REPORT_RE = re.compile(
    r"REPORT pass (\d+): Task1_HIGH request-to-release=(\d+) ms, "
    r"wait=(\d+) ms, own-critical-work=(\d+) ms"
)

def main():
    ser = serial.Serial(PORT, BAUD, timeout=0.2)
    ser.reset_input_buffer()
    deadline = time.time() + TIMEOUT_S
    reports = []
    while time.time() < deadline:
        line = ser.readline().decode("utf-8", errors="replace").strip()
        if not line:
            continue
        print(line)
        m = REPORT_RE.search(line)
        if m:
            reports.append(
                {
                    "pass": int(m.group(1)),
                    "request_to_release": int(m.group(2)),
                    "wait": int(m.group(3)),
                    "own_critical_work": int(m.group(4)),
                }
            )
    ser.close()
    print("\n=== REPORT SUMMARY ===")
    for r in reports:
        print(r)
    return 0 if reports else 1

if __name__ == "__main__":
    sys.exit(main())
