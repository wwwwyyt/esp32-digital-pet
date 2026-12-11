from __future__ import annotations

import argparse
import os
import sys

from PIL import Image


def pack_bits(mask, w: int, h: int) -> bytes:
    stride = (w + 7) // 8
    data = bytearray(stride * h)
    for y in range(h):
        row = y * stride
        mrow = mask[y]
        for x in range(w):
            if mrow[x]:
                data[row + (x >> 3)] |= 0x80 >> (x & 7)
    return bytes(data)


def unpack_bits(data: bytes, w: int, h: int):
    stride = (w + 7) // 8
    out = [[False] * w for _ in range(h)]
    for y in range(h):
        row = y * stride
        for x in range(w):
            out[y][x] = bool(data[row + (x >> 3)] & (0x80 >> (x & 7)))
    return out


def to_mask(img: Image.Image, w: int, h: int, threshold: int, invert: bool):
    gray = img.convert("L")
    if gray.size != (w, h):
        gray = gray.resize((w, h), Image.NEAREST)
    px = gray.load()
    fg_dark = invert

    mask = [[False] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            dark = px[x, y] < threshold
            mask[y][x] = dark if fg_dark else not dark
    return mask


def compute_bbox(mask, w: int, h: int):
    x0, y0, x1, y1 = w, h, -1, -1
    for y in range(h):
        row = mask[y]
        if any(row):
            if y < y0:
                y0 = y
            y1 = y
            for x in range(w):
                if row[x]:
                    if x < x0:
                        x0 = x
                    if x > x1:
                        x1 = x
    return None if x1 < 0 else (x0, y0, x1, y1)


def format_bytes(data: bytes, per_line: int = 16) -> str:
    lines = []
    for i in range(0, len(data), per_line):
        chunk = data[i : i + per_line]
        lines.append("    " + ", ".join(f"0x{b:02X}" for b in chunk) + ",")
    return "\n".join(lines)


HEADER_TMPL = """/**
 * \\file    {name}.h
 * \\brief   单色图案数据：{Name}（{w}x{h}，1bpp）。
 *
 * \\details
 * 由 `tools/mono2c.py` 生成，**请勿手工修改**。
 * - 源文件：`{src}`（第 {frame} 帧）
 * - 尺寸：{w} x {h} 像素，行跨度 stride = {stride} 字节，数据共 {nbytes} 字节
 * - 格式：1bpp、MSB 优先、行字节对齐；位 1 = 前景，位 0 = 背景
 *
 * \\see gfx::MonoImage, gfx::Pose
 * \\warning 格式与 `mono2c.py` 强耦合，手改会导致位序或行跨度与解码侧不一致。
 */
#pragma once

#include <cstdint>

#include "gfx/mono_image.h"

namespace gfx::images
{{
    /// \\brief {Name} 的图案数据（{w}x{h}，1bpp，PROGMEM）。
    extern const MonoImage k{Name};

}} // namespace gfx::images
"""

SOURCE_TMPL = """/**
 * \\file    {name}.cpp
 * \\brief   {Name} 的位数据定义（由 `tools/mono2c.py` 生成，请勿手改）。
 *
 * \\details 源文件 `{src}`（第 {frame} 帧），{w}x{h}，stride={stride}，共 {nbytes} 字节。
 */
#include "{name}.h"

// 固件里 PROGMEM 把数据放进 flash（放得下，且 C3 可直接按字节读）；
// 宿主端预览没有这个宏，退化成普通只读数据。
#ifndef PROGMEM
#define PROGMEM
#endif

namespace gfx::images
{{
    namespace
    {{
        /// \\brief {Name} 的原始位图。
        /// \\details 1bpp，MSB 优先，行字节对齐：像素 (x,y) 位于
        ///          bits[y * {stride} + (x >> 3)] 的 (0x80 >> (x & 7)) 位。
        const std::uint8_t k{Name}Bits[{nbytes}] PROGMEM = {{
{hex}
        }};
    }} // namespace

    const MonoImage k{Name} = {{ {w}, {h}, {stride}, k{Name}Bits }};

}} // namespace gfx::images
"""


def sanitize_name(name: str) -> str:
    cleaned = "".join(c if c.isalnum() or c == "_" else "_" for c in name)
    parts = [p for p in cleaned.split("_") if p]
    return "".join(p[:1].upper() + p[1:] for p in parts) or "Image"


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description="2 色图片 → 1bpp C 数组")
    ap.add_argument("image", help="输入图片（GIF/BMP/PNG）；GIF 只取一帧")
    ap.add_argument("--frame", type=int, default=0, help="取第几帧（默认 0 = 第一帧）")
    ap.add_argument("--width", type=int, default=0, help="目标宽度；为 0 时自动")
    ap.add_argument("--height", type=int, default=0, help="目标高度；为 0 时自动")
    ap.add_argument("--name", default="", help="C 标识符名（默认取文件名）")
    ap.add_argument("--out", default="src/gfx/images", help="输出目录")
    ap.add_argument("--threshold", type=int, default=128, help="二值化阈值（默认 128）")
    ap.add_argument("--invert", action="store_true", help="反转前景/背景")
    ap.add_argument("--no-preview", action="store_true", help="不生成预览 PNG")
    args = ap.parse_args(argv)

    src = args.image
    if not os.path.isfile(src):
        print(f"[错误] 找不到输入文件: {src}", file=sys.stderr)
        return 1

    im = Image.open(src)
    im.seek(args.frame) if getattr(im, "n_frames", 1) > 1 else None
    frame = im.convert("L").copy()
    ow, oh = frame.size


    if args.width and args.height:
        w, h = args.width, args.height
    elif args.width:
        w, h = args.width, max(1, round(oh * args.width / ow))
    elif args.height:
        w, h = max(1, round(ow * args.height / oh)), args.height
    else:
        w, h = ow, oh

    stride = (w + 7) // 8
    mask = to_mask(frame, w, h, args.threshold, args.invert)
    bits = pack_bits(mask, w, h)


    decoded = unpack_bits(bits, w, h)
    if decoded != mask:
        print("[错误] 自检失败：回读结果与期望位图不一致", file=sys.stderr)
        return 2

    bbox = compute_bbox(mask, w, h)
    fg = sum(sum(1 for v in row if v) for row in mask)
    name = args.name or os.path.splitext(os.path.basename(src))[0]
    cname = sanitize_name(name)

    os.makedirs(args.out, exist_ok=True)
    base = os.path.join(args.out, name)
    fields = dict(
        src=os.path.basename(src), frame=args.frame, w=w, h=h, stride=stride,
        nbytes=len(bits), hex=format_bytes(bits), name=name, Name=cname,
    )
    with open(base + ".h", "w", encoding="utf-8", newline="\n") as f:
        f.write(HEADER_TMPL.format(**fields))
    with open(base + ".cpp", "w", encoding="utf-8", newline="\n") as f:
        f.write(SOURCE_TMPL.format(**fields))

    print(f"输入   : {src}  原始 {ow}x{oh}")
    print(f"输出   : {w}x{h}  stride={stride}  数据 {len(bits)} B ({len(bits)/1024:.2f} KB)")
    print(f"前景   : {fg} px ({fg / (w * h) * 100:.1f}%)   bbox={bbox}")
    print(f"生成   : {base}.h / {base}.cpp")

    if not args.no_preview:
        prev = Image.new("L", (w, h), 0)
        pp = prev.load()
        for y in range(h):
            for x in range(w):
                pp[x, y] = 255 if mask[y][x] else 0
        prev = prev.resize((w * 4, h * 4), Image.NEAREST)
        prev_path = base + "_preview.png"
        prev.save(prev_path)
        print(f"预览   : {prev_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
