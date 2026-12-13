"""Collects measurements from the Arduino into a CSV file.

Every time the LOG button is pressed, the Arduino prints a line like
    LOG,3,15234,29.8,NEAR
This script reads those lines and saves them together with the experiment
conditions (surface type and the real distance measured with a ruler).

Usage:
    pip install pyserial
    python tools/logger.py --port /dev/cu.usbmodem1101 --surface cardboard --true-cm 30
"""
import argparse
import csv
import datetime
import pathlib

FIELDS = ["timestamp", "surface", "true_cm", "sample", "time_ms", "measured_cm", "zone"]


def parse_line(line):
    """Returns a dict for a LOG line, or None for any other line."""
    parts = line.strip().split(",")
    if len(parts) != 5 or parts[0] != "LOG":
        return None
    _, sample, time_ms, measured, zone = parts
    return {
        "sample": int(sample),
        "time_ms": int(time_ms),
        "measured_cm": float(measured),
        "zone": zone,
    }


def append_row(path, row):
    path = pathlib.Path(path)
    is_new = not path.exists()
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("a", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=FIELDS)
        if is_new:
            writer.writeheader()
        writer.writerow(row)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--port", required=True, help="serial port of the Arduino")
    parser.add_argument("--surface", required=True, help="e.g. cardboard, fabric, glass, mirror")
    parser.add_argument("--true-cm", type=float, required=True, help="real distance (ruler)")
    parser.add_argument("--out", default="data/measurements.csv")
    args = parser.parse_args()

    import serial  # imported here so the parsing functions work without pyserial

    with serial.Serial(args.port, 9600, timeout=1) as port:
        print(f"Logging '{args.surface}' at {args.true_cm} cm. Press LOG on the device, Ctrl+C to stop.")
        try:
            while True:
                line = port.readline().decode(errors="ignore")
                data = parse_line(line)
                if data is None:
                    continue
                row = {
                    "timestamp": datetime.datetime.now().isoformat(timespec="seconds"),
                    "surface": args.surface,
                    "true_cm": args.true_cm,
                    **data,
                }
                append_row(args.out, row)
                print(f"saved #{data['sample']}: {data['measured_cm']} cm ({data['zone']})")
        except KeyboardInterrupt:
            print("\nStopped.")


if __name__ == "__main__":
    main()
