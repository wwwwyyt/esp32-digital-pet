import argparse
import os

from PIL import Image

BLACK = (0, 0, 0)
WHITE = (255, 255, 255)

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
DEFAULT_IN = os.path.join(ROOT, "assets", "fish.gif")
DEFAULT_OUT = os.path.join(ROOT, "assets", "fish_bw.gif")


PALETTE_IMG = Image.new("P", (1, 1))
PALETTE_IMG.putpalette(list(BLACK) + list(WHITE) + [0] * 762)


def binarize(frame: Image.Image, threshold: int) -> Image.Image:
    if frame.mode in ("RGBA", "LA", "PA") or "transparency" in frame.info:
        rgba = frame.convert("RGBA")
        base = Image.new("RGBA", rgba.size, BLACK + (255,))
        frame = Image.alpha_composite(base, rgba)

    gray = frame.convert("L")

    line_mask = gray.point(lambda v: 0 if v >= threshold else 255)
    return line_mask.convert("1")


def main() -> None:
    ap = argparse.ArgumentParser(description="fish.gif -> 黑底白线 2 色图")
    ap.add_argument("src", nargs="?", default=DEFAULT_IN)
    ap.add_argument("dst", nargs="?", default=DEFAULT_OUT)
    ap.add_argument("--threshold", type=int, default=128,
                    help="二值化阈值 0-255，默认 128；线断了就调高")
    ap.add_argument("--preview", action="store_true", help="同时导出每帧 PNG")
    args = ap.parse_args()

    im = Image.open(args.src)
    n_frames = getattr(im, "n_frames", 1)
    print(f"输入: {args.src}  {im.size[0]}x{im.size[1]}  {n_frames} 帧  mode={im.mode}")

    frames = []
    durations = []
    for i in range(n_frames):
        im.seek(i)
        bw = binarize(im, args.threshold)

        bw = bw.convert("RGB").quantize(palette=PALETTE_IMG, dither=Image.Dither.NONE)
        frames.append(bw)
        durations.append(im.info.get("duration", 100))

        if args.preview or n_frames == 1:
            stem = os.path.splitext(args.dst)[0]
            png = f"{stem}_f{i}.png" if n_frames > 1 else f"{stem}.png"
            bw.convert("RGB").save(png)
            print(f"  帧 {i}: {png}")

    save_kw = dict(format="GIF", optimize=False)
    if n_frames > 1:
        save_kw.update(save_all=True, append_images=frames[1:],
                       duration=durations, loop=im.info.get("loop", 0))
    frames[0].save(args.dst, **save_kw)
    print(f"输出: {args.dst}")
    print("完成。")


if __name__ == "__main__":
    main()
