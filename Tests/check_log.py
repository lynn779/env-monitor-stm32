"""Summarize one USART1 CSV capture without opening a serial port."""
import csv
import sys
from pathlib import Path

MIN_FIELDS = "heap_min_B ctrl_B sensor_B display_B uart_B".split()
MAX_FIELDS = "bus_max_ms page_max_ms refresh_max_ms".split()
COUNTERS = ("sht_err crc_err bh_err oled_err drop reject bus_timeout "
            "bus_reset bus_reset_err uart_err").split()


def summarize(path):
    with path.open(encoding="utf-8-sig", newline="") as source:
        reader = csv.DictReader(source)
        expected = MIN_FIELDS + MAX_FIELDS + COUNTERS + ["ms", "mode", "pwm_pct", "status"]
        if not reader.fieldnames or set(expected).difference(reader.fieldnames):
            raise ValueError("Start capture before reset. Include the unmodified CSV header.")
        minimum, maximum = {}, {}
        previous = None
        duration = gaps = restarts = violations = samples = 0
        for row in reader:
            if row["ms"] == "ms":
                restarts += 1
                previous = None
                continue
            if None in row or None in row.values():
                raise ValueError(f"Malformed CSV at line {reader.line_num}")
            ms = int(row["ms"])
            if previous is not None:
                delta = (ms - previous) & 0xffffffff
                if delta >= 0x80000000:
                    restarts += 1
                else:
                    duration += delta
                    gaps += delta > 1500
            previous = ms
            samples += 1
            for key in MIN_FIELDS:
                minimum[key] = min(minimum.get(key, 0xffffffff), int(row[key]))
            for key in MAX_FIELDS + COUNTERS:
                maximum[key] = max(maximum.get(key, 0), int(row[key]))
            if row["mode"] == "AUTO" and row["status"] in (
                "WAIT SHT", "SHT ERROR", "SHT EXPIRED", "SHT 1/2"
            ) and int(row["pwm_pct"]) != 0:
                print(f"Unexpected AUTO output at line {reader.line_num}")
                violations += 1
    if not samples:
        raise ValueError("No data rows")
    print(f"rows={samples} elapsed_ms={duration} gaps_over_1500ms={gaps} "
          f"possible_restarts={restarts} auto_violations={violations}")
    print("Minima", minimum)
    print("Peaks", maximum)
    return int(bool(violations or gaps or restarts))


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("Usage: python Tests/check_log.py capture.csv")
    try:
        sys.exit(summarize(Path(sys.argv[1])))
    except (OSError, ValueError, csv.Error) as exc:
        sys.exit(str(exc))
