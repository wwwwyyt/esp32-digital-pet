#!/usr/bin/env python3
# -*- coding: utf-8 -*-


import argparse
import csv
import math
import sys
import unicodedata
from pathlib import Path

try:
    from PIL import Image, ImageDraw, ImageFont
except ImportError:
    sys.exit("缺少 Pillow 库，请先运行： pip install Pillow")


ASCII_PRINTABLE = [chr(c) for c in range(0x20, 0x7F)]

SKIP_CHARS = {"\r", "\n", "\t", "\ufeff", "\u200b", "\u200c", "\u200d"}


def parse_args(argv=None):
    parser = argparse.ArgumentParser(
        description="从系统字体生成复古游戏风格的位图字库（透明背景 PNG + 对照表）",
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    parser.add_argument("text_file",
                        help="包含所需字符的文本文件（UTF-8 编码）")
    parser.add_argument("-o", "--output", default="font",
                        help="输出文件前缀，默认 font（生成 font_black.png / font_white.png / font.csv）")
    parser.add_argument("--font", default="simsun.ttc",
                        help="字体文件完整路径、系统字体名，或 .bdf 点阵字体，默认 simsun.ttc")
    parser.add_argument("--font-index", type=int, default=0,
                        help="ttc / otc 字体集合中的索引，默认 0")
    parser.add_argument("--size", type=int, default=16,
                        help="每个全角字符格子的边长（像素），默认 16")
    parser.add_argument("--font-size", type=int, default=None,
                        help="TTF/OTF 的固定渲染字号；默认自动适配格子")
    parser.add_argument("--cols", type=int, default=16,
                        help="图集每行放多少个格子，默认 16")
    parser.add_argument("--threshold", type=int, default=128,
                        help="灰度二值化阈值 0-255，默认 128（仅对 TTF/OTF 有效）")
    parser.add_argument("--baseline", type=float, default=None,
                        help="手动指定基线 y 坐标（相对格子顶部），默认自动计算（仅对 TTF/OTF 有效）")
    parser.add_argument("--sort", choices=("codepoint", "frequency"),
                        default="codepoint",
                        help="字符排序方式：codepoint=按码位（默认），frequency=按首次出现顺序")
    parser.add_argument("--table", choices=("csv", "xlsx", "both", "none"),
                        default="csv",
                        help="对照表输出格式，默认 csv")
    parser.add_argument("--preview", action="store_true",
                        help="额外输出 4 倍放大的 PNG 预览图（白底黑字），便于肉眼检查")
    parser.add_argument("--no-ascii", action="store_true",
                        help="不强制包含 ASCII 可打印字符（默认会强制包含）")
    args = parser.parse_args(argv)

    if args.size < 1:
        parser.error("--size 必须 >= 1")
    if args.cols < 1:
        parser.error("--cols 必须 >= 1")
    if not 0 <= args.threshold <= 255:
        parser.error("--threshold 必须在 0~255 之间")

    return args


def load_characters(path: str, sort_mode: str, ensure_ascii: bool = True):
    try:
        text = Path(path).read_text(encoding="utf-8")
    except FileNotFoundError:
        sys.exit(f"找不到文本文件：{path}")
    except UnicodeDecodeError:
        sys.exit(f"文本文件 {path} 不是 UTF-8 编码，请先转换编码。")

    seen = set()
    first_seen = {}


    for i, ch in enumerate(text):
        if ch in seen or ch in SKIP_CHARS:
            continue

        if ch != " " and not ch.isprintable():
            continue
        seen.add(ch)
        first_seen[ch] = i


    if ensure_ascii:
        base = len(text) + 1
        for j, ch in enumerate(ASCII_PRINTABLE):
            if ch not in seen:
                seen.add(ch)
                first_seen[ch] = base + j

    chars = list(seen)
    if sort_mode == "frequency":
        chars.sort(key=lambda c: first_seen[c])
    else:
        chars.sort(key=ord)
    return chars


def measure_vertical_extent(chars, font):
    max_ascent = 0.0
    max_descent = 0.0
    for ch in chars:
        try:
            bbox = font.getbbox(ch, anchor="ls")
        except Exception:
            continue
        if not bbox:
            continue
        max_ascent = max(max_ascent, -bbox[1])
        max_descent = max(max_descent, bbox[3])
    return max_ascent, max_descent


def fit_font_to_cell(chars, font_spec, index, cell, min_size=4):
    size = cell
    while size >= min_size:
        font = ImageFont.truetype(font_spec, size, index=index)
        asc, desc = measure_vertical_extent(chars, font)
        if asc + desc <= cell:
            return font, size, asc, desc
        needed = int(size * cell / (asc + desc) * 0.98)
        size = needed if needed < size else size - 1


    font = ImageFont.truetype(font_spec, min_size, index=index)
    asc, desc = measure_vertical_extent(chars, font)
    return font, min_size, asc, desc


def render_glyph(ch: str, font, cell: int, baseline: float, threshold: int) -> Image.Image:
    img = Image.new("L", (cell, cell), 0)
    draw = ImageDraw.Draw(img)

    try:
        advance = font.getlength(ch)
    except Exception:
        advance = float(cell)

    x = (cell - advance) / 2.0
    draw.text((x, baseline), ch, font=font, fill=255, anchor="ls")

    lut = [0] * threshold + [255] * (256 - threshold)
    return img.point(lut)


def build_atlas(chars, font, args):
    cell = args.size
    cols = args.cols
    rows = math.ceil(len(chars) / cols)

    atlas = Image.new("L", (cols * cell, rows * cell), 0)
    baseline = args.baseline
    if baseline is None:
        baseline = cell * 0.8

    records = []
    for i, ch in enumerate(chars):
        col = i % cols
        row = i // cols
        px, py = col * cell, row * cell

        glyph = render_glyph(ch, font, cell, baseline, args.threshold)
        atlas.paste(glyph, (px, py))

        try:
            advance = int(round(font.getlength(ch)))
        except Exception:
            advance = 0

        records.append({
            "index": i,
            "char": ch,
            "unicode": "U+{:04X}".format(ord(ch)),
            "eaw": unicodedata.east_asian_width(ch),
            "pixel_x": px,
            "pixel_y": py,
            "col": col,
            "row": row,
            "width": cell,
            "height": cell,
            "advance": advance,
        })

    return atlas, records, rows, baseline


def parse_bdf(path):
    glyphs = {}
    with open(path, "r", encoding="latin-1") as f:
        lines = f.read().splitlines()

    i = 0
    while i < len(lines):
        if lines[i].startswith("STARTCHAR"):
            encoding = None
            bbx = None
            dwidth = None
            rows = []
            i += 1
            while i < len(lines) and not lines[i].startswith("ENDCHAR"):
                l = lines[i].strip()
                if l.startswith("ENCODING"):
                    encoding = int(l.split()[1])
                elif l.startswith("BBX"):
                    parts = l.split()
                    bbx = tuple(int(x) for x in parts[1:5])
                elif l.startswith("DWIDTH"):
                    parts = l.split()
                    if len(parts) > 1:
                        dwidth = int(parts[1])
                elif l.startswith("BITMAP"):
                    i += 1
                    while i < len(lines) and not lines[i].startswith("ENDCHAR"):
                        hexrow = lines[i].strip()
                        if hexrow and bbx is not None:
                            val = int(hexrow, 16)
                            nbits = len(hexrow) * 4

                            bits = [(val >> (nbits - 1 - b)) & 1
                                    for b in range(bbx[0])]
                            rows.append(bits)
                        i += 1
                    break
                i += 1
            if encoding is not None and encoding >= 0 and bbx is not None:
                glyphs[encoding] = (*bbx, rows, dwidth)
        i += 1
    return glyphs


def build_atlas_from_bdf(chars, bdf_path, args):
    glyphs = parse_bdf(bdf_path)
    if not glyphs:
        sys.exit(f"BDF 文件 {bdf_path} 中没有解析到任何字形。")

    cell = args.size
    cols = args.cols


    heights = [g[1] for g in glyphs.values() if g[1] > 0]
    if not heights:
        sys.exit("BDF 中没有有效的字形高度信息。")
    ref_h = max(set(heights), key=heights.count)

    print(f"BDF 解析成功  : {len(glyphs)} 个字形，典型高度 {ref_h}px（格子 {cell}px）")
    if ref_h > cell:
        print(f"警告：BDF 字形高度 {ref_h} 超过格子 {cell}，底部可能被裁切。")

    rows_total = math.ceil(len(chars) / cols)
    atlas = Image.new("L", (cols * cell, rows_total * cell), 0)

    missing = []
    records = []
    for i, ch in enumerate(chars):
        col, row = i % cols, i // cols
        px, py = col * cell, row * cell

        cp = ord(ch)
        if cp in glyphs:
            gw, gh, gx, gy, bmp, advance = glyphs[cp]

            ox = (cell - gw) // 2
            oy = (cell - gh) // 2
            for ry, bits in enumerate(bmp):
                for rx, v in enumerate(bits):
                    if v:
                        x = px + ox + rx
                        y = py + oy + ry
                        if 0 <= x < atlas.width and 0 <= y < atlas.height:
                            atlas.putpixel((x, y), 255)
            if advance is None:
                advance = 0
        else:
            missing.append(ch)
            advance = 0

        records.append({
            "index": i,
            "char": ch,
            "unicode": "U+{:04X}".format(ord(ch)),
            "eaw": unicodedata.east_asian_width(ch),
            "pixel_x": px,
            "pixel_y": py,
            "col": col,
            "row": row,
            "width": cell,
            "height": cell,
            "advance": advance,
        })

    if missing:
        preview = "".join(missing[:30])
        more = "" if len(missing) <= 30 else f" ... 等 {len(missing)} 个"
        print(f"警告：BDF 中缺少 {len(missing)} 个字符，已留空：{preview}{more}")

    return atlas, records, rows_total


def mask_to_rgba(mask: Image.Image, color=(0, 0, 0)) -> Image.Image:
    rgba = Image.new("RGBA", mask.size, tuple(color) + (0,))
    rgba.putalpha(mask)
    return rgba


def write_csv(records, path: Path):
    with open(path, "w", newline="", encoding="utf-8-sig") as f:
        writer = csv.DictWriter(f, fieldnames=list(records[0].keys()))
        writer.writeheader()
        writer.writerows(records)


def write_xlsx(records, path: Path):
    try:
        from openpyxl import Workbook
    except ImportError:
        sys.exit("输出 xlsx 需要 openpyxl，请先运行： pip install openpyxl")

    wb = Workbook()
    ws = wb.active
    ws.title = "font"

    headers = list(records[0].keys())
    ws.append(headers)
    for rec in records:
        ws.append([rec[h] for h in headers])

    for col_idx, header in enumerate(headers, start=1):
        width = max(len(header) + 2, 10)
        ws.column_dimensions[ws.cell(row=1, column=col_idx).column_letter].width = width

    wb.save(path)


def main(argv=None):
    args = parse_args(argv)

    chars = load_characters(args.text_file, args.sort,
                            ensure_ascii=not args.no_ascii)
    if not chars:
        sys.exit("文本文件中没有找到任何可用字符。")

    is_bdf = args.font.lower().endswith(".bdf")


    if is_bdf:
        atlas, records, rows = build_atlas_from_bdf(chars, args.font, args)
    else:
        if args.font_size is not None:
            if args.font_size < 1:
                sys.exit("font-size 必须 >= 1")
            font = ImageFont.truetype(args.font, args.font_size, index=args.font_index)
            actual_size = args.font_size
            max_ascent, max_descent = measure_vertical_extent(chars, font)
        else:
            font, actual_size, max_ascent, max_descent = fit_font_to_cell(
                chars, args.font, args.font_index, args.size
            )
        if max_ascent + max_descent > args.size:
            print(f"警告：固定字号 {actual_size}px 的上下伸 {max_ascent + max_descent:.1f}px 超过格子 {args.size}px，字形可能被裁切。")
        if args.baseline is None:
            args.baseline = max_ascent + (args.size - max_ascent - max_descent) / 2.0
        atlas, records, rows, baseline = build_atlas(chars, font, args)


    out_prefix = Path(args.output)
    if out_prefix.parent and str(out_prefix.parent) != ".":
        out_prefix.parent.mkdir(parents=True, exist_ok=True)
    base = str(out_prefix)


    png_black = Path(f"{base}_black.png")
    png_white = Path(f"{base}_white.png")
    mask_to_rgba(atlas, (0, 0, 0)).save(png_black, "PNG")
    mask_to_rgba(atlas, (255, 255, 255)).save(png_white, "PNG")


    table_paths = []
    if args.table in ("csv", "both"):
        p = Path(base + ".csv")
        write_csv(records, p)
        table_paths.append(p)
    if args.table in ("xlsx", "both"):
        p = Path(base + ".xlsx")
        write_xlsx(records, p)
        table_paths.append(p)


    preview_path = None
    if args.preview:
        scale = 4
        big = atlas.resize(
            (atlas.width * scale, atlas.height * scale), Image.NEAREST
        )
        canvas = Image.new("RGBA", big.size, (255, 255, 255, 255))
        preview = Image.alpha_composite(canvas, mask_to_rgba(big, (0, 0, 0)))
        preview_path = Path(base + "_preview.png")
        preview.convert("RGB").save(preview_path)


    print(f"字符数        : {len(chars)}")
    print(f"图集尺寸      : {atlas.width} x {atlas.height} px  ({args.cols} 列 x {rows} 行)")
    print(f"格子尺寸      : {args.size} x {args.size} px")
    print(f"字体来源      : {args.font}")
    if is_bdf:
        print(f"渲染方式      : BDF 直接位图（无抗锯齿、无基线计算）")
    else:
        print(f"渲染方式      : TTF/OTF 矢量栅格化")
        print(f"字体尺寸      : {actual_size}px（请求 {args.size}px）")
        print(f"上伸/下伸     : {max_ascent:.1f} / {max_descent:.1f} px")
        print(f"基线 y        : {baseline:.2f}")
    print(f"ASCII 强制包含: {'是' if not args.no_ascii else '否'}")
    print(f"字库 PNG 黑字 : {png_black}  (透明背景)")
    print(f"字库 PNG 白字 : {png_white}  (透明背景)")
    for p in table_paths:
        print(f"对照表        : {p}")
    if preview_path:
        print(f"预览图        : {preview_path}  (白底黑字，4x)")


if __name__ == "__main__":
    main()
