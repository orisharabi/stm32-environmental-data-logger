import argparse
import csv
import math
import serial

from datetime import datetime
from pathlib import Path
from typing import Optional

BAUD_RATE = 115200
TIMEOUT = 2
MAX_SAMPLE_ID = 0xFFFFFFFF
OUTPUT_DIR = Path(__file__).resolve().parent


def parse_measurement(
    line: str
) -> Optional[tuple[int, float, float, float]]:
    """Parse and validate an STM32 measurement message."""

    parts = line.split(",")

    if len(parts) != 5 or parts[0] != "DATA":
        return None

    try:
        sample_id = int(parts[1])
        temperature = float(parts[2])
        humidity = float(parts[3])
        pressure = float(parts[4])
    except ValueError:
        return None

    if not 0 <= sample_id <= MAX_SAMPLE_ID:
        return None

    if not all(math.isfinite(value) for value in
               (temperature, humidity, pressure)):
        return None

    return sample_id, temperature, humidity, pressure


def run_logger(port: str) -> None:
    """Read serial messages and log valid measurements."""

    with serial.Serial(port, BAUD_RATE, timeout=TIMEOUT) as ser:

        session_id = datetime.now().strftime("%Y%m%d_%H%M%S_%f")
        csv_file = OUTPUT_DIR / f"measurements_{session_id}.csv"

        with open(csv_file, "x", newline="", encoding="utf-8") as file:
            writer = csv.writer(file)

            writer.writerow([
                "timestamp",
                "sample_id",
                "temperature_c",
                "humidity_percent",
                "pressure_hpa"
            ])
            file.flush()

            print(f"[INFO] Connected to {port}")
            print(f"[INFO] Logging to {csv_file}")

            while True:
                raw_line = ser.readline()

                if not raw_line:
                    print("[WARNING] Serial read timeout")
                    continue

                if not raw_line.endswith(b"\n"):
                    print("[WARNING] Incomplete message")
                    continue

                try:
                    line = raw_line.decode("ascii").strip()
                except UnicodeDecodeError:
                    print("[WARNING] Invalid encoding")
                    continue

                if line.startswith("ERROR,"):
                    print(f"[STM32 ERROR] {line}")
                    continue

                measurement = parse_measurement(line)

                if measurement is None:
                    print(f"[WARNING] Invalid message: {line}")
                    continue

                timestamp = datetime.now().astimezone().isoformat(
                    timespec="seconds"
                )

                writer.writerow([timestamp, *measurement])
                file.flush()

                print(timestamp, measurement)


def main() -> int:
    """Parse command-line arguments and manage logger execution."""

    parser = argparse.ArgumentParser(
        description="STM32 Environmental Data Logger"
    )

    parser.add_argument(
        "--port",
        required=True,
        help="Serial port (e.g. /dev/cu.usbmodem11303 or COM3)"
    )

    args = parser.parse_args()

    try:
        run_logger(args.port)
    except KeyboardInterrupt:
        print("\n[INFO] Logger stopped by user")
    except serial.SerialException as error:
        print(f"[ERROR] Serial communication failed: {error}")
        return 1
    except OSError as error:
        print(f"[ERROR] File operation failed: {error}")
        return 1

    return 0


if __name__ == "__main__":
    raise SystemExit(main())