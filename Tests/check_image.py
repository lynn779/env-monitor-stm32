"""Verify this target's Keil map and Intel HEX. Reads files only."""
import hashlib
import re
import struct
import sys
from pathlib import Path

BASE = 0x08000000
RAM = 0x20000000


def require(condition, label):
    if not condition:
        raise ValueError(label)


def load_hex(path):
    image = bytearray()
    upper = 0
    ended = False
    for n, row in enumerate(path.read_text(encoding="ascii").splitlines(), 1):
        require(row.startswith(":") and not ended, f"unexpected record at {n}")
        data = bytes.fromhex(row[1:])
        require(len(data) >= 5 and len(data) == data[0] + 5 and sum(data) % 256 == 0,
                f"length/checksum at {n}")
        address, kind = struct.unpack(">HB", data[1:4])
        payload = data[4:-1]
        if kind == 4:
            require(len(payload) == 2, "extended address")
            upper = int.from_bytes(payload, "big") << 16
        elif kind == 0:
            require(upper + address == BASE + len(image), f"unexpected load address at {n}")
            image.extend(payload)
        elif kind == 1:
            require(not payload, "invalid EOF")
            ended = True
        else:
            require(kind == 5 and len(payload) == 4, f"unsupported record at {n}")
    require(ended and 8 <= len(image) <= 65536, "invalid image size or missing EOF")
    sp, pc = struct.unpack_from("<II", image)
    require(RAM < sp <= RAM + 20480 and sp % 8 == 0, "initial stack")
    require(BASE <= pc < BASE + len(image) and pc & 1, "Thumb reset vector")
    print(f"HEX bytes={len(image)} initial_sp={sp:#010x} reset={pc:#010x}")
    return image


def verify(folder):
    path = folder / "env_monitor.hex"
    image = load_hex(path)
    text = (folder / "env_monitor.map").read_text(encoding="ascii", errors="replace")
    for kind, limit in [("ROM", 65536), ("RW", 20480)]:
        match = re.search(r"Total " + kind + r"\s+Size .*?\)\s+(\d+)", text)
        require(match, f"missing {kind} size")
        size = int(match[1])
        require(size <= limit, f"{kind} overflow")
        if kind == "ROM":
            require(size == len(image), "map and HEX size mismatch")
        print(f"{kind}={size}/{limit} remaining={limit-size}")
    for module in ("env_logic", "env_state", "env_bus", "env_sensors", "env_report"):
        require(re.search(r"Code\s+RO .*?\b" + module + r"\.o\b", text), module)
    for name in ("SensorADC_Init", "HAL_ADC_Start_DMA"):
        require(not re.search(r"Code\s+RO .*?i\." + name + r"\s", text), name)
    print("PASS linked modules, ADC DMA inactive, SHA256", hashlib.sha256(path.read_bytes()).hexdigest())


if __name__ == "__main__":
    try:
        verify(Path(sys.argv[1]) if len(sys.argv) > 1 else Path("MDK-ARM/env_monitor"))
    except (OSError, ValueError) as exc:
        sys.exit(str(exc))
