"""Save board output to CSV:  python log_serial.py PORT run1.csv   (needs pyserial)"""
import sys, serial
with serial.Serial(sys.argv[1], 115200, timeout=2) as s, open(sys.argv[2], "w") as f:
    print("Ctrl+C to stop")
    while True:
        line = s.readline().decode(errors="ignore").strip()
        if line.startswith("ms,") or line[:1].isdigit():
            f.write(line + "\n"); f.flush(); print(line)
