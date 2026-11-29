# SPDX-License-Identifier: GPL-2.0-or-later
import argparse
from pathlib import Path


def embed(source: Path, output: Path) -> None:
    data = source.read_bytes()
    if not data:
        raise ValueError("empty font")
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("w", encoding="ascii", newline="\n") as f:
        f.write("// Generated from the pinned DejaVuSans.ttf.\n#pragma once\n")
        f.write("alignas(16) inline constexpr unsigned char sanctuary_font_ttf[] = {\n")
        for i in range(0, len(data), 16):
            f.write("    " + ",".join(f"0x{v:02x}" for v in data[i:i+16]) + ",\n")
        f.write("};\n")
        f.write("inline constexpr auto sanctuary_font_ttf_size = sizeof(sanctuary_font_ttf);\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    embed(args.source, args.output)
