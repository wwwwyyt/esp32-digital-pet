from __future__ import annotations

import argparse
import csv
import os
import sys

from PIL import Image


WIDE_EAW = {"W", "F", "A"}


MIN_ADVANCE = 4


def pack_bits(rows, w: int, h: int) -> bytes:
    stride = (w + 7) // 8
    data = bytearray(stride * h)
    for y in range(h):
        for x in range(w):
            if rows[y][x]:
                data[y * stride + (x >> 3)] |= 0x80 >> (x & 7)
    return bytes(data)


def format_bytes(data: bytes, per_line: int = 16) -> str:
    lines = []
    for i in range(0, len(data), per_line):
        chunk = data[i : i + per_line]
        lines.append("    " + ", ".join(f"0x{b:02X}" for b in chunk) + ",")
    return "\n".join(lines)


def load_mask(png_path: str) -> Image.Image:
    img = Image.open(png_path).convert("RGBA")
    return img.getchannel("A")


def build(font_prefix: str, threshold: int, wide_advance: int):
    csv_path = font_prefix + ".csv"
    png_path = font_prefix + "_white.png"
    for p in (csv_path, png_path):
        if not os.path.isfile(p):
            sys.exit(f"缺少输入文件：{p}")

    mask = load_mask(png_path)
    px = mask.load()

    records = []
    with open(csv_path, "r", encoding="utf-8-sig", newline="") as f:
        for row in csv.DictReader(f):
            ch = row["char"]
            if ch == "":
                continue
            cp = int(row["unicode"].replace("U+", ""), 16)
            cx = int(row["pixel_x"])
            cy = int(row["pixel_y"])
            cw = int(row["width"])
            chh = int(row["height"])
            eaw = row["eaw"]


            x0, y0, x1, y1 = cw, chh, -1, -1
            for y in range(chh):
                for x in range(cw):
                    if px[cx + x, cy + y] >= threshold:
                        if x < x0:
                            x0 = x
                        if x > x1:
                            x1 = x
                        if y < y0:
                            y0 = y
                        if y > y1:
                            y1 = y

            has_ink = x1 >= x0 and y1 >= y0
            if has_ink:
                bw = x1 - x0 + 1
                bh = y1 - y0 + 1
                rows = [
                    [px[cx + x, cy + y] >= threshold for x in range(x0, x1 + 1)]
                    for y in range(y0, y1 + 1)
                ]
            else:
                bw = bh = 0
                rows = []


            if eaw in WIDE_EAW:
                advance = wide_advance
            else:
                advance = max(MIN_ADVANCE, bw + 1) if has_ink else MIN_ADVANCE + 2

            bearing_x = x0 if has_ink else 0
            advance_field = row.get("advance", "")
            if advance_field:
                try:
                    font_advance = int(round(float(advance_field)))
                except ValueError:
                    font_advance = 0
                if font_advance > 0:
                    if eaw not in WIDE_EAW:
                        advance = font_advance
                    bearing_x = int(round(bearing_x - (cw - font_advance) / 2.0))

            records.append(
                {
                    "cp": cp,
                    "w": bw,
                    "h": bh,
                    "bx": bearing_x,
                    "by": y0 if has_ink else 0,
                    "adv": advance,
                    "bits": pack_bits(rows, bw, bh) if has_ink else b"",
                    "char": ch,
                }
            )

    records.sort(key=lambda r: r["cp"])
    return records


def main(argv=None):
    ap = argparse.ArgumentParser(description="图集 PNG+CSV → 1bpp 字库 C 数组")
    ap.add_argument("font_prefix", help="图集前缀，例如 assets/font/hud")
    ap.add_argument("--out", default="src/gfx/fonts/font16", help="输出文件前缀")
    ap.add_argument("--name", default="kFont16", help="C 标识符名")
    ap.add_argument("--threshold", type=int, default=128, help="alpha 二值化阈值")
    ap.add_argument("--line-height", type=int, default=16, help="生成 Font 的行高，默认 16")
    ap.add_argument("--wide-advance", type=int, default=16, help="全角字符的 advance，默认 16")
    args = ap.parse_args(argv)

    if args.wide_advance < 1:
        sys.exit("wide-advance 必须 >= 1")
    records = build(args.font_prefix, args.threshold, args.wide_advance)
    if not records:
        sys.exit("没有解析到任何字形")


    blob = bytearray()
    offsets = []
    for r in records:
        offsets.append(len(blob))
        blob += r["bits"]

    line_height = args.line_height
    if line_height < 1:
        sys.exit("line-height 必须 >= 1")
    out_dir = os.path.dirname(args.out)
    if out_dir:
        os.makedirs(out_dir, exist_ok=True)

    name = args.name
    guard = os.path.basename(args.out).upper().replace("-", "_") + "_H"

    header = f"""// 由 tools/font2c.py 生成，请勿手改。
// 字形 {len(records)} 个，位图 {len(blob)} 字节，行高 {line_height} px
#pragma once

#include "gfx/font.h"

namespace gfx::fonts
{{
    extern const Font {name};
}} // namespace gfx::fonts
"""

    glyph_rows = []
    for r, off in zip(records, offsets):
        label = r["char"]
        if label == " ":
            label = "space"
        elif label == "\\":
            label = "backslash"
        glyph_rows.append(
            f"        {{0x{r['cp']:04X}, {off}, {r['w']}, {r['h']}, "
            f"{r['bx']}, {r['by']}, {r['adv']}}}, // {label}"
        )

    source = f"""// 由 tools/font2c.py 生成，请勿手改。
// 字形 {len(records)} 个，位图 {len(blob)} 字节
#include "{os.path.basename(args.out)}.h"

#ifndef PROGMEM
#define PROGMEM
#endif

namespace gfx::fonts
{{
    namespace
    {{
        // 字形描述表：码位升序，供二分查找
        const Glyph {name}Glyphs[{len(records)}] PROGMEM = {{
{chr(10).join(glyph_rows)}
        }};

        // 所有字形位图拼接：1bpp、MSB 优先、行字节对齐
        const std::uint8_t {name}Bits[{max(1, len(blob))}] PROGMEM = {{
{format_bytes(bytes(blob))}
        }};
    }} // namespace

    const Font {name} = {{
        {name}Glyphs,
        {len(records)},
        {name}Bits,
        {line_height},
    }};

}} // namespace gfx::fonts
"""

    with open(args.out + ".h", "w", encoding="utf-8", newline="\n") as f:
        f.write(header)
    with open(args.out + ".cpp", "w", encoding="utf-8", newline="\n") as f:
        f.write(source)

    wide = sum(1 for r in records if r["adv"] >= 16)
    print(f"字形数      : {len(records)}（全角 {wide}，半角 {len(records) - wide}）")
    print(f"位图数据    : {len(blob)} 字节 ({len(blob) / 1024:.2f} KB)")
    print(f"字形表      : {len(records) * 12} 字节 ({len(records) * 12 / 1024:.2f} KB)")
    print(f"合计        : {(len(blob) + len(records) * 12) / 1024:.2f} KB")
    print(f"输出        : {args.out}.h / {args.out}.cpp")


if __name__ == "__main__":
    main()
