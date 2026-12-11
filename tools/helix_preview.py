import math
import os

from PIL import Image

W, H = 128, 160


DEFAULTS = dict(
    axis="vertical",
    direction=-1,
    amplitude=44.0,
    wavelength=70.0,
    speed=70.0,
    thickness=3.0,
    color=(0x40, 0xE0, 0xFF),
    amplitude_taper=0.0,
    wavelength_taper=0.45,
    fade=0.85,
    background=(0, 0, 0),
)

MIN_WAVELENGTH = 6.0
MIN_BRUSH = 0.5


def pack565(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def rgb_of(c):
    return (((c >> 11) & 0x1F) << 3, ((c >> 5) & 0x3F) << 2, (c & 0x1F) << 3)


def shade565(c, b):
    r = int(((c >> 11) & 0x1F) * b + 0.5)
    g = int(((c >> 5) & 0x3F) * b + 0.5)
    bl = int((c & 0x1F) * b + 0.5)
    return (r << 11) | (g << 5) | bl


def clamp01(v):
    return 0.0 if v < 0.0 else (1.0 if v > 1.0 else v)


def render(t, **overrides):
    cfg = dict(DEFAULTS)
    cfg.update(overrides)

    bg = rgb_of(pack565(*cfg["background"]))
    px = [bg] * (W * H)

    def plot(x, y, rgb):
        if 0 <= x < W and 0 <= y < H:
            px[y * W + x] = rgb

    def draw_dot(cx, cy, radius, rgb):
        rad = int(radius)
        if rad < 1:
            plot(cx, cy, rgb)
            return
        r2 = radius * radius
        for dy in range(-rad, rad + 1):
            for dx in range(-rad, rad + 1):
                if dx * dx + dy * dy <= r2:
                    plot(cx + dx, cy + dy, rgb)

    def draw_segment(x0, y0, x1, y1, radius, rgb):
        ix0, iy0 = int(x0 + 0.5), int(y0 + 0.5)
        ix1, iy1 = int(x1 + 0.5), int(y1 + 0.5)
        dx, dy = abs(ix1 - ix0), abs(iy1 - iy0)
        sx = 1 if ix0 < ix1 else -1
        sy = 1 if iy0 < iy1 else -1
        err = dx - dy
        while True:
            draw_dot(ix0, iy0, radius, rgb)
            if ix0 == ix1 and iy0 == iy1:
                break
            e2 = 2 * err
            if e2 > -dy:
                err -= dy
                ix0 += sx
            if e2 < dx:
                err += dx
                iy0 += sy

    horizontal = cfg["axis"] == "horizontal"
    length = float(W if horizontal else H)
    center = (H if horizontal else W) * 0.5

    lam0 = max(cfg["wavelength"], MIN_WAVELENGTH)
    lam_end = max(lam0 * cfg["wavelength_taper"], MIN_WAVELENGTH)
    chirp = lam0 / lam_end - 1.0
    k0 = 2 * math.pi / lam0

    amp0 = cfg["amplitude"]
    taper_a = cfg["amplitude_taper"]
    fade = cfg["fade"]

    fade_band = max(0.5, amp0 * 0.2)

    omega = k0 * cfg["speed"]
    radius = cfg["thickness"] * 0.5
    base = pack565(*cfg["color"])

    steps = max(1, int(length))
    prev = None

    for i in range(steps + 1):
        u = i / steps
        ue = u if cfg["direction"] > 0 else 1.0 - u

        amp = amp0 * (1.0 - (1.0 - taper_a) * ue)
        phase = k0 * length * (ue + 0.5 * chirp * ue * ue) - omega * t
        off = amp * math.sin(phase)

        x = u * length if horizontal else center + off
        y = center + off if horizontal else u * length

        visible = clamp01(amp / fade_band)
        brightness = (1.0 - fade * ue) * visible

        if visible <= 0.01:
            prev = None
            continue

        rgb = rgb_of(shade565(base, brightness))
        if prev is None:
            draw_dot(int(x + 0.5), int(y + 0.5), radius, rgb)
        else:
            draw_segment(prev[0], prev[1], x, y, radius, rgb)
        prev = (x, y)

    return px


def main():
    here = os.path.dirname(os.path.abspath(__file__))


    rows = [
        [(f"t={t:.1f}", dict(), t) for t in (0.0, 0.2, 0.4, 0.6)],
        [
            ("horizontal", dict(axis="horizontal", direction=1), 0.5),
            ("no taper", dict(amplitude_taper=1.0, wavelength_taper=1.0, fade=0.0), 0.5),
            ("strong λ decay", dict(wavelength_taper=0.18), 0.5),
            ("reverse dir", dict(direction=1), 0.5),
        ],
    ]

    sheet = Image.new("RGB", (W * 4, H * len(rows)))
    for r, variants in enumerate(rows):
        for c, (name, cfg, t) in enumerate(variants):
            img = Image.new("RGB", (W, H))
            img.putdata(render(t, **cfg))
            sheet.paste(img, (c * W, r * H))

    out = os.path.join(here, "preview.png")
    sheet.resize((sheet.width * 2, sheet.height * 2), Image.NEAREST).save(out)
    print(out)


if __name__ == "__main__":
    main()
