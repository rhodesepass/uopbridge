#!/usr/bin/env python3
"""Rasterize the recovery gear."""

import argparse
import math
from pathlib import Path


def gear() -> bytes:
    tooth_pitch = math.tau / 8
    rows = []
    for y in range(80):
        row = 0
        for x in range(64):
            dx, dy = x - 31.5, y - 39.5
            angle = abs((math.atan2(dy, dx) + tooth_pitch / 2) % tooth_pitch - tooth_pitch / 2)
            radius = 30 if angle <= tooth_pitch * 0.24 else 24
            if 10 ** 2 <= dx * dx + dy * dy <= radius ** 2:
                row |= 1 << (63 - x)
        rows.append(row.to_bytes(8, "big"))
    return b"".join(rows)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.write_bytes(gear())


if __name__ == "__main__":
    main()
