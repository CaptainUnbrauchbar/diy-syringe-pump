"""Builds the portfolio images in docs/portfolio/images/ from the project files.

Run from anywhere:  python docs/portfolio/tools/make_images.py
Needs Pillow. Fonts: Segoe UI (Windows).
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageOps

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / "docs/portfolio/images"
OUT.mkdir(parents=True, exist_ok=True)
FONTS = Path("C:/Windows/Fonts")


def bold(size):
    return ImageFont.truetype(str(FONTS / "segoeuib.ttf"), size)


def regular(size):
    return ImageFont.truetype(str(FONTS / "segoeui.ttf"), size)


def trim_white(im, pad=20):
    """Crop the white border around a render."""
    mask = ImageOps.invert(im.convert("L")).point(lambda v: 255 if v > 12 else 0)
    box = mask.getbbox()
    if not box:
        return im
    x0, y0, x1, y1 = box
    return im.crop((max(0, x0 - pad), max(0, y0 - pad),
                    min(im.width, x1 + pad), min(im.height, y1 + pad)))


def design_evolution():
    src = ROOT / "docs/archiv/CAD_Entwicklung"
    gens = [
        ("01_2026-06-01_Laborpumpe_vorn_links.png", "Gen 1 · Jun 2026", "Open lab pump, Arduino, touch display"),
        ("02_2026-09-29_Kastengehaeuse_vorn_links.png", "Gen 2 · Sep 2026", "Rebuilt from macros, box housing"),
        ("03_2026-10-13_Geneigte_Front_vorn_links.png", "Gen 3 · Oct 2026", "Tilted panel, battery, 169 mm"),
        ("04_2026-10-21_Flachpult_vorn_links.png", "Gen 4 · Oct 2026", "Flat desk housing, 70 mm high"),
    ]
    cw, ch, gap = 700, 480, 40
    im = Image.new("RGB", (cw * 4 + gap * 5, ch + 130), "white")
    d = ImageDraw.Draw(im)
    for i, (name, title, sub) in enumerate(gens):
        p = trim_white(Image.open(src / name).convert("RGB"))
        p.thumbnail((cw, ch), Image.LANCZOS)
        x = gap + i * (cw + gap)
        im.paste(p, (x + (cw - p.width) // 2, (ch - p.height) // 2))
        d.text((x + cw // 2, ch + 35), title, font=bold(40), fill="#1a1a1a", anchor="mm")
        d.text((x + cw // 2, ch + 90), sub, font=regular(32), fill="#555555", anchor="mm")
        if i < 3:
            d.text((x + cw + gap // 2, ch // 2 + 20), "›", font=bold(90), fill="#2f6fd0", anchor="mm")
    im.save(OUT / "design_evolution.png", optimize=True)


def firmware_screens():
    src = ROOT / "firmware/tools/ui_preview/out/frames"
    screens = [
        ("24_review.png", "Check before start"),
        ("26_running.png", "Infusion running"),
        ("43_alarm_occlusion.png", "Occlusion alarm"),
        ("213_alarm_power_failure.png", "Power-loss alarm"),
        ("229_battery_screen_on_battery.png", "Battery operation"),
    ]
    tiles = [(Image.open(src / f).convert("RGB"), c) for f, c in screens]
    w, h = tiles[0][0].size
    tw, th = w * 2, h * 2
    gap = 40
    im = Image.new("RGB", (len(tiles) * tw + (len(tiles) + 1) * gap, th + 2 * gap + 70), "white")
    d = ImageDraw.Draw(im)
    for i, (p, caption) in enumerate(tiles):
        x = gap + i * (tw + gap)
        d.rounded_rectangle((x - 10, gap - 10, x + tw + 10, gap + th + 10), 18, fill="#222222")
        im.paste(p.resize((tw, th), Image.NEAREST), (x, gap))
        d.text((x + tw // 2, gap + th + 50), caption, font=bold(30), fill="#1a1a1a", anchor="mm")
    im.save(OUT / "firmware_screens.png", optimize=True)


def pcb_render():
    p = Image.open(ROOT / "pcb/berichte/Siebdruck_Vorschau_2026-10-17.png").convert("RGB")
    p.thumbnail((2400, 2400), Image.LANCZOS)
    p.save(OUT / "pcb_v2_render.png", optimize=True)


def photos():
    src = ROOT / "docs/bilder"
    # source file -> (target name, crop box in pixels or None)
    jobs = {
        "WhatsApp Image 2026-10-26 at 13.59.22(1).jpeg": ("hero.jpg", (100, 395, 2040, 1090)),
        "WhatsApp Image 2026-10-26 at 13.59.22.jpeg": ("open_board.jpg", (0, 330, 2040, 1400)),
        "WhatsApp Image 2026-10-26 at 13.59.22(2).jpeg": ("drive_head.jpg", None),
        "WhatsApp Image 2026-10-26 at 13.59.22(3).jpeg": ("prototype_side.jpg", None),
        "WhatsApp Image 2026-10-26 at 13.59.22(4).jpeg": ("power_inlet.jpg", (120, 700, 1536, 2040)),
        "WhatsApp Image 2026-10-26 at 14.05.53.jpeg": ("assembly_open.jpg", (150, 380, 2040, 1330)),
    }
    for name, (target, box) in jobs.items():
        p = ImageOps.exif_transpose(Image.open(src / name)).convert("RGB")
        if box:
            p = p.crop(box)
        p.save(OUT / target, quality=88)


if __name__ == "__main__":
    design_evolution()
    firmware_screens()
    pcb_render()
    photos()
    for f in sorted(OUT.iterdir()):
        print(f.name, Image.open(f).size)
