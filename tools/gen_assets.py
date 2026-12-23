#!/usr/bin/env python3
"""
Generate high-contrast 1-bit sprite assets (64x64) including solid silhouettes
and bitmap fonts (ASCII 12x24 + Simplified Chinese 24x24) for the Kindle PW4
baby game suite.

Automatically scans src/ (excluding src/assets/) so every single UTF-8 non-ASCII
character used in any game or UI screen is guaranteed to exist in font_simple.h.
"""
from collections import deque
import math
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
SRC_DIR = ROOT / "src"
OUT_ASSETS = SRC_DIR / "assets"
OUT_PREVIEW = ROOT / "build" / "preview"

SUPERSAMPLE = 4
SPR_SIZE = 64
CANVAS_SIZE = SPR_SIZE * SUPERSAMPLE  # 256x256

BLACK = 0
WHITE = 255


def new_canvas():
    img = Image.new("L", (CANVAS_SIZE, CANVAS_SIZE), WHITE)
    return img, ImageDraw.Draw(img)


def thicken_line(draw, pts, width, fill=BLACK):
    draw.line(pts, fill=fill, width=width, joint="curve")
    r = width // 2
    for x, y in pts:
        draw.ellipse((x - r, y - r, x + r, y + r), fill=fill)


def ellipse_pts(cx, cy, rx, ry, start_deg=0, end_deg=360, steps=48):
    pts = []
    for i in range(steps + 1):
        a = math.radians(start_deg + (end_deg - start_deg) * i / steps)
        pts.append((cx + rx * math.cos(a), cy + ry * math.sin(a)))
    return pts


def draw_cat():
    img, d = new_canvas()
    tail = [(178, 198), (206, 188), (222, 162), (218, 132), (202, 118), (192, 128)]
    thicken_line(d, tail, 18, BLACK)
    d.polygon([(64, 112), (56, 36), (114, 72)], fill=BLACK)
    d.polygon([(192, 112), (200, 36), (142, 72)], fill=BLACK)
    d.polygon([(74, 98), (70, 56), (102, 78)], fill=WHITE)
    d.polygon([(182, 98), (186, 56), (154, 78)], fill=WHITE)
    d.ellipse((64, 146, 192, 232), fill=BLACK)
    d.ellipse((86, 208, 122, 236), fill=WHITE, outline=BLACK, width=6)
    d.ellipse((134, 208, 170, 236), fill=WHITE, outline=BLACK, width=6)
    d.ellipse((50, 58, 206, 186), fill=BLACK)
    d.ellipse((80, 98, 116, 134), fill=WHITE)
    d.ellipse((140, 98, 176, 134), fill=WHITE)
    d.ellipse((92, 108, 108, 128), fill=BLACK)
    d.ellipse((148, 108, 164, 128), fill=BLACK)
    d.polygon([(128, 140), (116, 128), (140, 128)], fill=WHITE)
    thicken_line(d, [(128, 140), (120, 152), (108, 150)], 5, WHITE)
    thicken_line(d, [(128, 140), (136, 152), (148, 150)], 5, WHITE)
    for y0, y1 in [(126, 116), (138, 138), (150, 160)]:
        thicken_line(d, [(66, y0), (16, y1)], 7, BLACK)
        thicken_line(d, [(190, y0), (240, y1)], 7, BLACK)
    return img


def draw_whale():
    img, d = new_canvas()
    thicken_line(d, [(112, 92), (106, 52), (88, 34)], 11, BLACK)
    thicken_line(d, [(112, 92), (118, 52), (136, 34)], 11, BLACK)
    d.ellipse((74, 24, 94, 44), fill=BLACK)
    d.ellipse((130, 24, 150, 44), fill=BLACK)
    d.ellipse((102, 14, 122, 34), fill=BLACK)
    d.pieslice((26, 86, 200, 212), start=180, end=360, fill=BLACK)
    d.rectangle((26, 148, 186, 198), fill=BLACK)
    d.pieslice((26, 146, 174, 214), start=0, end=180, fill=BLACK)
    d.polygon([(164, 160), (218, 130), (206, 176), (160, 196)], fill=BLACK)
    d.polygon([(208, 134), (186, 98), (222, 108), (244, 88), (232, 134)], fill=BLACK)
    d.chord((32, 166, 146, 218), start=0, end=180, fill=WHITE)
    thicken_line(d, ellipse_pts(92, 182, 54, 16, 10, 165), 6, WHITE)
    d.ellipse((62, 126, 86, 150), fill=WHITE)
    d.ellipse((66, 132, 78, 144), fill=BLACK)
    d.ellipse((106, 166, 146, 196), fill=WHITE, outline=BLACK, width=5)
    thicken_line(d, [(32, 168), (52, 178), (78, 174)], 6, WHITE)
    return img


def draw_dog():
    img, d = new_canvas()
    d.ellipse((24, 72, 84, 186), fill=BLACK)
    d.ellipse((172, 72, 232, 186), fill=BLACK)
    d.ellipse((74, 156, 182, 236), fill=BLACK)
    d.ellipse((100, 178, 156, 236), fill=WHITE)
    d.ellipse((58, 48, 198, 182), fill=BLACK)
    d.ellipse((86, 114, 170, 172), fill=WHITE)
    d.ellipse((82, 80, 112, 110), fill=WHITE)
    d.ellipse((144, 80, 174, 110), fill=WHITE)
    d.ellipse((92, 88, 106, 104), fill=BLACK)
    d.ellipse((150, 88, 164, 104), fill=BLACK)
    d.ellipse((110, 120, 146, 144), fill=BLACK)
    thicken_line(d, [(128, 140), (128, 154)], 6, BLACK)
    thicken_line(d, [(108, 152), (120, 160), (128, 154), (136, 160), (148, 152)], 6, BLACK)
    d.ellipse((86, 210, 118, 238), fill=BLACK)
    d.ellipse((138, 210, 170, 238), fill=BLACK)
    return img


def draw_duck():
    img, d = new_canvas()
    d.polygon([(180, 152), (232, 120), (212, 178)], fill=BLACK)
    d.ellipse((52, 118, 214, 212), fill=BLACK)
    thicken_line(d, ellipse_pts(144, 164, 38, 24, 15, 200), 10, WHITE)
    d.ellipse((46, 44, 134, 132), fill=BLACK)
    d.ellipse((82, 28, 104, 54), fill=BLACK)
    d.ellipse((96, 32, 114, 54), fill=BLACK)
    d.polygon([(52, 82), (16, 98), (56, 114)], fill=BLACK)
    thicken_line(d, [(24, 98), (50, 98)], 5, WHITE)
    d.ellipse((74, 70, 98, 94), fill=WHITE)
    d.ellipse((78, 76, 90, 88), fill=BLACK)
    for cx in [58, 112, 166]:
        thicken_line(d, ellipse_pts(cx, 224, 26, 8, 190, 350), 9, BLACK)
    thicken_line(d, [(32, 226), (222, 226)], 10, BLACK)
    return img


def draw_car():
    img, d = new_canvas()
    d.rounded_rectangle((58, 68, 198, 146), radius=34, fill=BLACK)
    d.rounded_rectangle((74, 84, 122, 126), radius=10, fill=WHITE)
    d.rounded_rectangle((134, 84, 182, 126), radius=10, fill=WHITE)
    d.rounded_rectangle((20, 118, 236, 184), radius=24, fill=BLACK)
    d.ellipse((24, 140, 44, 162), fill=WHITE)
    d.ellipse((212, 140, 232, 162), fill=WHITE)
    d.ellipse((42, 152, 108, 218), fill=WHITE)
    d.ellipse((148, 152, 214, 218), fill=WHITE)
    d.ellipse((50, 160, 100, 210), fill=BLACK)
    d.ellipse((156, 160, 206, 210), fill=BLACK)
    d.ellipse((65, 175, 85, 195), fill=WHITE)
    d.ellipse((171, 175, 191, 195), fill=WHITE)
    return img


def draw_apple():
    img, d = new_canvas()
    thicken_line(d, [(128, 86), (134, 52), (146, 36)], 14, BLACK)
    d.polygon([(142, 54), (174, 22), (210, 38), (178, 66)], fill=BLACK)
    thicken_line(d, [(148, 52), (194, 38)], 5, WHITE)
    d.ellipse((34, 76, 150, 224), fill=BLACK)
    d.ellipse((106, 76, 222, 224), fill=BLACK)
    d.ellipse((108, 208, 148, 240), fill=WHITE)
    d.ellipse((108, 60, 148, 96), fill=WHITE)
    thicken_line(d, ellipse_pts(92, 138, 34, 48, 140, 220), 14, WHITE)
    return img


def draw_fish():
    img, d = new_canvas()
    d.polygon([(176, 128), (236, 68), (222, 128), (236, 188)], fill=BLACK)
    d.polygon([(94, 80), (142, 34), (170, 92)], fill=BLACK)
    d.polygon([(108, 176), (148, 218), (168, 166)], fill=BLACK)
    d.ellipse((24, 68, 194, 188), fill=BLACK)
    d.polygon([(20, 126), (52, 136), (20, 146)], fill=WHITE)
    d.ellipse((54, 96, 86, 128), fill=WHITE)
    d.ellipse((58, 104, 74, 120), fill=BLACK)
    thicken_line(d, ellipse_pts(108, 128, 16, 46, 115, 245), 9, WHITE)
    thicken_line(d, ellipse_pts(144, 128, 14, 34, 120, 240), 9, WHITE)
    return img


def draw_sun():
    img, d = new_canvas()
    cx, cy = 128, 128
    n = 12
    for i in range(n):
        ang = math.radians(i * 360 / n)
        a1 = ang - math.radians(10)
        a2 = ang + math.radians(10)
        r_in = 74
        r_out = 114 if i % 2 == 0 else 104
        pts = [
            (cx + r_in * math.cos(a1), cy + r_in * math.sin(a1)),
            (cx + r_out * math.cos(ang), cy + r_out * math.sin(ang)),
            (cx + r_in * math.cos(a2), cy + r_in * math.sin(a2)),
        ]
        d.polygon(pts, fill=BLACK)
    d.ellipse((cx - 66, cy - 66, cx + 66, cy + 66), fill=WHITE)
    d.ellipse((cx - 60, cy - 60, cx + 60, cy + 60), fill=BLACK)
    d.ellipse((cx - 30, cy - 22, cx - 10, cy - 2), fill=WHITE)
    d.ellipse((cx + 10, cy - 22, cx + 30, cy - 2), fill=WHITE)
    thicken_line(d, ellipse_pts(cx, cy + 4, 32, 26, 20, 160), 10, WHITE)
    return img


def draw_umbrella():
    img, d = new_canvas()
    thicken_line(d, [(128, 22), (128, 56)], 14, BLACK)
    d.pieslice((22, 42, 234, 212), start=180, end=360, fill=BLACK)
    for cx in [58, 128, 198]:
        d.ellipse((cx - 36, 114, cx + 36, 152), fill=WHITE)
    thicken_line(d, ellipse_pts(128, 126, 36, 78, 180, 360), 7, WHITE)
    thicken_line(d, [(128, 120), (128, 202)], 16, BLACK)
    thicken_line(d, ellipse_pts(106, 202, 22, 22, 0, 180), 16, BLACK)
    return img


def draw_banana():
    img, d = new_canvas()
    outer = [(60, 206), (108, 226), (162, 214), (206, 174), (222, 114), (212, 54), (190, 30)]
    inner = [(178, 42), (176, 92), (154, 144), (110, 176), (52, 186)]
    d.polygon(outer + inner, fill=BLACK)
    d.polygon([(180, 32), (202, 18), (214, 34), (194, 52)], fill=BLACK)
    d.ellipse((34, 182, 66, 212), fill=BLACK)
    thicken_line(d, [(84, 198), (126, 204), (166, 182), (194, 140), (202, 92)], 8, WHITE)
    return img


def draw_house():
    img, d = new_canvas()
    d.rectangle((164, 46, 196, 108), fill=BLACK)
    d.polygon([(18, 126), (128, 30), (238, 126)], fill=BLACK)
    d.rectangle((46, 120, 210, 226), fill=BLACK)
    d.rounded_rectangle((106, 152, 150, 228), radius=14, fill=WHITE)
    d.ellipse((136, 186, 146, 196), fill=BLACK)
    d.rectangle((60, 142, 92, 176), fill=WHITE)
    d.rectangle((164, 142, 196, 176), fill=WHITE)
    thicken_line(d, [(76, 142), (76, 176)], 5, BLACK)
    thicken_line(d, [(60, 159), (92, 159)], 5, BLACK)
    thicken_line(d, [(180, 142), (180, 176)], 5, BLACK)
    thicken_line(d, [(164, 159), (196, 159)], 5, BLACK)
    d.ellipse((110, 74, 146, 110), fill=WHITE)
    thicken_line(d, [(26, 226), (230, 226)], 14, BLACK)
    return img


def draw_bird():
    img, d = new_canvas()
    d.polygon([(180, 134), (236, 94), (222, 156)], fill=BLACK)
    d.ellipse((62, 92, 196, 198), fill=BLACK)
    d.ellipse((44, 48, 128, 132), fill=BLACK)
    d.polygon([(52, 76), (14, 92), (52, 108)], fill=BLACK)
    d.ellipse((68, 70, 94, 96), fill=WHITE)
    d.ellipse((72, 76, 84, 88), fill=BLACK)
    thicken_line(d, ellipse_pts(136, 142, 34, 24, 15, 200), 10, WHITE)
    d.ellipse((86, 30, 106, 56), fill=BLACK)
    thicken_line(d, [(112, 192), (112, 232)], 10, BLACK)
    thicken_line(d, [(96, 232), (124, 232)], 9, BLACK)
    thicken_line(d, [(148, 192), (148, 232)], 10, BLACK)
    thicken_line(d, [(132, 232), (160, 232)], 9, BLACK)
    return img


def draw_cup():
    img, d = new_canvas()
    thicken_line(d, [(90, 74), (78, 52), (92, 32)], 10, BLACK)
    thicken_line(d, [(124, 70), (112, 46), (126, 24)], 10, BLACK)
    thicken_line(d, [(158, 74), (146, 52), (160, 32)], 10, BLACK)
    d.ellipse((158, 104, 230, 178), fill=BLACK)
    d.ellipse((172, 120, 212, 162), fill=WHITE)
    d.rounded_rectangle((46, 90, 184, 198), radius=22, fill=BLACK)
    d.rectangle((46, 90, 184, 126), fill=BLACK)
    d.ellipse((58, 98, 172, 114), fill=WHITE)
    thicken_line(d, [(58, 150), (172, 150)], 10, WHITE)
    d.rounded_rectangle((28, 206, 202, 228), radius=10, fill=BLACK)
    return img


def draw_rabbit():
    img, d = new_canvas()
    d.ellipse((74, 14, 118, 118), fill=BLACK)
    d.ellipse((138, 14, 182, 118), fill=BLACK)
    d.ellipse((86, 30, 106, 102), fill=WHITE)
    d.ellipse((150, 30, 170, 102), fill=WHITE)
    d.ellipse((172, 176, 214, 218), fill=BLACK)
    d.ellipse((64, 152, 192, 236), fill=BLACK)
    d.ellipse((96, 172, 160, 232), fill=WHITE)
    d.ellipse((58, 78, 198, 186), fill=BLACK)
    d.ellipse((84, 112, 114, 142), fill=WHITE)
    d.ellipse((142, 112, 172, 142), fill=WHITE)
    d.ellipse((94, 120, 108, 136), fill=BLACK)
    d.ellipse((148, 120, 162, 136), fill=BLACK)
    d.ellipse((118, 144, 138, 158), fill=WHITE)
    thicken_line(d, [(128, 158), (118, 168), (108, 164)], 5, WHITE)
    thicken_line(d, [(128, 158), (138, 168), (148, 164)], 5, WHITE)
    d.ellipse((78, 216, 118, 240), fill=BLACK)
    d.ellipse((138, 216, 178, 240), fill=BLACK)
    return img


def draw_carrot():
    img, d = new_canvas()
    d.polygon([(164, 76), (140, 24), (168, 20), (178, 72)], fill=BLACK)
    d.polygon([(172, 82), (186, 18), (212, 32), (184, 86)], fill=BLACK)
    d.polygon([(176, 92), (230, 56), (238, 84), (182, 104)], fill=BLACK)
    d.polygon([(38, 222), (124, 62), (204, 140)], fill=BLACK)
    d.ellipse((120, 56, 208, 144), fill=BLACK)
    d.ellipse((28, 208, 56, 236), fill=BLACK)
    thicken_line(d, [(134, 112), (166, 134)], 8, WHITE)
    thicken_line(d, [(102, 148), (128, 166)], 8, WHITE)
    thicken_line(d, [(74, 182), (94, 196)], 7, WHITE)
    return img


def draw_eraser():
    img, d = new_canvas()
    thicken_line(d, [(32, 214), (224, 214)], 14, BLACK)
    d.polygon([(40, 164), (146, 48), (218, 114), (112, 210)], fill=BLACK)
    d.polygon([(104, 112), (148, 66), (198, 112), (154, 158)], fill=WHITE)
    d.ellipse((32, 190, 48, 206), fill=BLACK)
    d.ellipse((188, 188, 204, 204), fill=BLACK)
    return img


# --- 8 NEW SPRITES ---

def draw_bone():
    img, d = new_canvas()
    # Thick diagonal dog bone
    thicken_line(d, [(66, 188), (190, 68)], 46, BLACK)
    for cx, cy in [(46, 168), (82, 204), (174, 52), (210, 88)]:
        d.ellipse((cx - 28, cy - 28, cx + 28, cy + 28), fill=BLACK)
    # Crisp inner white highlight along shaft
    thicken_line(d, [(86, 168), (168, 90)], 10, WHITE)
    return img


def draw_monkey():
    img, d = new_canvas()
    # Big round ears on both sides
    d.ellipse((16, 78, 86, 148), fill=BLACK)
    d.ellipse((170, 78, 240, 148), fill=BLACK)
    d.ellipse((34, 96, 72, 134), fill=WHITE)
    d.ellipse((184, 96, 222, 134), fill=WHITE)
    # Round head + body tuft
    d.ellipse((54, 46, 202, 188), fill=BLACK)
    d.ellipse((68, 174, 188, 236), fill=BLACK)
    d.ellipse((96, 188, 160, 236), fill=WHITE)
    # Little hair curl on top
    thicken_line(d, [(128, 52), (120, 24), (144, 22)], 12, BLACK)
    # Heart-shaped white monkey face mask
    d.ellipse((74, 82, 132, 138), fill=WHITE)
    d.ellipse((124, 82, 182, 138), fill=WHITE)
    d.ellipse((78, 118, 178, 178), fill=WHITE)
    # Eyes
    d.ellipse((94, 98, 116, 120), fill=BLACK)
    d.ellipse((140, 98, 162, 120), fill=BLACK)
    d.ellipse((100, 102, 108, 110), fill=WHITE)
    d.ellipse((146, 102, 154, 110), fill=WHITE)
    # Cute nose & big grin
    d.ellipse((120, 130, 136, 140), fill=BLACK)
    thicken_line(d, ellipse_pts(128, 142, 26, 18, 20, 160), 7, BLACK)
    return img


def draw_sleep_cat():
    img, d = new_canvas()
    # Curled tail
    tail = [(178, 198), (206, 188), (222, 162), (218, 132), (202, 118), (192, 128)]
    thicken_line(d, tail, 18, BLACK)
    # Ears
    d.polygon([(64, 112), (56, 36), (114, 72)], fill=BLACK)
    d.polygon([(192, 112), (200, 36), (142, 72)], fill=BLACK)
    d.polygon([(74, 98), (70, 56), (102, 78)], fill=WHITE)
    d.polygon([(182, 98), (186, 56), (154, 78)], fill=WHITE)
    # Body + paws
    d.ellipse((64, 146, 192, 232), fill=BLACK)
    d.ellipse((86, 208, 122, 236), fill=WHITE, outline=BLACK, width=6)
    d.ellipse((134, 208, 170, 236), fill=WHITE, outline=BLACK, width=6)
    # Head
    d.ellipse((50, 58, 206, 186), fill=BLACK)
    # Happy CLOSED sleeping eyes (curved white arcs)
    thicken_line(d, ellipse_pts(98, 114, 18, 12, 15, 165), 8, WHITE)
    thicken_line(d, ellipse_pts(158, 114, 18, 12, 15, 165), 8, WHITE)
    # Tiny nose + peaceful smile
    d.polygon([(128, 140), (118, 130), (138, 130)], fill=WHITE)
    thicken_line(d, [(128, 140), (120, 150), (110, 148)], 5, WHITE)
    thicken_line(d, [(128, 140), (136, 150), (146, 148)], 5, WHITE)
    # Whiskers
    for y0, y1 in [(126, 116), (138, 138), (150, 160)]:
        thicken_line(d, [(66, y0), (16, y1)], 7, BLACK)
        thicken_line(d, [(190, y0), (240, y1)], 7, BLACK)
    # Bold "Z" floating top-right
    thicken_line(d, [(198, 24), (234, 24), (198, 60), (234, 60)], 9, BLACK)
    return img


def draw_cloud():
    img, d = new_canvas()
    d.rounded_rectangle((30, 118, 226, 198), radius=40, fill=BLACK)
    d.ellipse((22, 108, 110, 196), fill=BLACK)
    d.ellipse((74, 58, 178, 162), fill=BLACK)
    d.ellipse((142, 92, 234, 184), fill=BLACK)
    # Inner white puffs for cheerful cloud look
    d.rounded_rectangle((46, 132, 210, 182), radius=24, fill=WHITE)
    d.ellipse((38, 124, 98, 180), fill=WHITE)
    d.ellipse((88, 74, 164, 150), fill=WHITE)
    d.ellipse((152, 108, 218, 170), fill=WHITE)
    # Cute cloud smile
    d.ellipse((100, 126, 114, 140), fill=BLACK)
    d.ellipse((142, 126, 156, 140), fill=BLACK)
    thicken_line(d, ellipse_pts(128, 142, 20, 14, 20, 160), 6, BLACK)
    return img


def draw_heart():
    img, d = new_canvas()
    d.ellipse((26, 40, 136, 150), fill=BLACK)
    d.ellipse((120, 40, 230, 150), fill=BLACK)
    d.polygon([(36, 120), (220, 120), (128, 224)], fill=BLACK)
    # Glossy white highlight arc on left lobe
    thicken_line(d, ellipse_pts(80, 92, 26, 26, 180, 255), 11, WHITE)
    return img


def draw_flower():
    img, d = new_canvas()
    cx, cy = 128, 100
    # Stem & leaves
    thicken_line(d, [(128, 150), (128, 234)], 16, BLACK)
    d.polygon([(128, 210), (74, 178), (64, 208), (118, 228)], fill=BLACK)
    d.polygon([(128, 210), (182, 178), (192, 208), (138, 228)], fill=BLACK)
    # 6 big rounded petals
    for i in range(6):
        ang = math.radians(i * 60 - 90)
        px = cx + int(54 * math.cos(ang))
        py = cy + int(54 * math.sin(ang))
        d.ellipse((px - 36, py - 36, px + 36, py + 36), fill=BLACK)
    # Bright white center ring + happy dark center
    d.ellipse((cx - 34, cy - 34, cx + 34, cy + 34), fill=WHITE)
    d.ellipse((cx - 24, cy - 24, cx + 24, cy + 24), fill=BLACK)
    d.ellipse((cx - 10, cy - 8, cx - 2, cy), fill=WHITE)
    d.ellipse((cx + 2, cy - 8, cx + 10, cy), fill=WHITE)
    return img


def draw_elephant():
    img, d = new_canvas()
    # Tail on right
    thicken_line(d, [(204, 146), (232, 168), (226, 198)], 10, BLACK)
    # Sturdy legs
    d.rounded_rectangle((96, 170, 134, 228), radius=10, fill=BLACK)
    d.rounded_rectangle((158, 170, 196, 228), radius=10, fill=BLACK)
    # Big plump body
    d.ellipse((80, 96, 222, 196), fill=BLACK)
    # Head on left
    d.ellipse((40, 62, 144, 166), fill=BLACK)
    # Big iconic elephant ear (white outline separating it from head)
    d.ellipse((100, 56, 174, 152), fill=BLACK, outline=WHITE, width=7)
    # Long curling trunk on left
    trunk = [(52, 118), (30, 148), (24, 186), (40, 208), (62, 200)]
    thicken_line(d, trunk, 26, BLACK)
    # Cute white tusk
    d.polygon([(62, 136), (34, 152), (56, 162)], fill=WHITE)
    # Friendly eye
    d.ellipse((68, 92, 92, 116), fill=WHITE)
    d.ellipse((72, 98, 84, 110), fill=BLACK)
    return img


def draw_boat():
    img, d = new_canvas()
    # Mast
    thicken_line(d, [(126, 36), (126, 166)], 12, BLACK)
    # Big triangular main sail (right)
    d.polygon([(134, 42), (220, 154), (134, 154)], fill=BLACK)
    # Smaller jib sail (left)
    d.polygon([(116, 68), (48, 154), (116, 154)], fill=BLACK)
    # White stripe on main sail
    thicken_line(d, [(144, 128), (192, 128)], 7, WHITE)
    # Little pennant flag at top
    d.polygon([(126, 32), (82, 46), (126, 60)], fill=BLACK)
    # Boat hull
    d.polygon([(20, 166), (236, 166), (204, 214), (52, 214)], fill=BLACK)
    # Portholes
    for cx in [96, 128, 160]:
        d.ellipse((cx - 10, 178, cx + 10, 198), fill=WHITE)
    # Bold waves underneath
    thicken_line(d, [(22, 226), (234, 226)], 10, BLACK)
    return img


SPRITES = [
    ("SPRITE_CAT", draw_cat),
    ("SPRITE_WHALE", draw_whale),
    ("SPRITE_DOG", draw_dog),
    ("SPRITE_DUCK", draw_duck),
    ("SPRITE_CAR", draw_car),
    ("SPRITE_APPLE", draw_apple),
    ("SPRITE_FISH", draw_fish),
    ("SPRITE_SUN", draw_sun),
    ("SPRITE_UMBRELLA", draw_umbrella),
    ("SPRITE_BANANA", draw_banana),
    ("SPRITE_HOUSE", draw_house),
    ("SPRITE_BIRD", draw_bird),
    ("SPRITE_CUP", draw_cup),
    ("SPRITE_RABBIT", draw_rabbit),
    ("SPRITE_CARROT", draw_carrot),
    ("SPRITE_ERASER", draw_eraser),
    # 8 new sprites
    ("SPRITE_BONE", draw_bone),
    ("SPRITE_MONKEY", draw_monkey),
    ("SPRITE_SLEEP_CAT", draw_sleep_cat),
    ("SPRITE_CLOUD", draw_cloud),
    ("SPRITE_HEART", draw_heart),
    ("SPRITE_FLOWER", draw_flower),
    ("SPRITE_ELEPHANT", draw_elephant),
    ("SPRITE_BOAT", draw_boat),
]

SILHOUETTE_SOURCES = [
    "SPRITE_CAT",
    "SPRITE_CAR",
    "SPRITE_UMBRELLA",
    "SPRITE_HOUSE",
    "SPRITE_FISH",
    "SPRITE_ELEPHANT",
    "SPRITE_BOAT",
    "SPRITE_RABBIT",
]


def to_1bit_64(img):
    small = img.resize((SPR_SIZE, SPR_SIZE), Image.Resampling.LANCZOS)
    grid = [[0] * SPR_SIZE for _ in range(SPR_SIZE)]
    for y in range(SPR_SIZE):
        for x in range(SPR_SIZE):
            grid[y][x] = 1 if small.getpixel((x, y)) < 140 else 0
    return grid


def grid_to_rows_and_preview(grid):
    rows = []
    preview = Image.new("L", (SPR_SIZE, SPR_SIZE), WHITE)
    for y in range(SPR_SIZE):
        row_bytes = []
        for bx in range(SPR_SIZE // 8):
            byte = 0
            for bit in range(8):
                x = bx * 8 + bit
                if grid[y][x]:
                    byte |= (0x80 >> bit)
                    preview.putpixel((x, y), BLACK)
            row_bytes.append(byte)
        rows.append(row_bytes)
    return rows, preview


def make_silhouette_grid(grid):
    """Flood-fill background from border; fill every enclosed interior hole solid black."""
    h = len(grid)
    w = len(grid[0])
    outside = [[False] * w for _ in range(h)]
    q = deque()
    for x in range(w):
        for y in (0, h - 1):
            if grid[y][x] == 0 and not outside[y][x]:
                outside[y][x] = True
                q.append((x, y))
    for y in range(h):
        for x in (0, w - 1):
            if grid[y][x] == 0 and not outside[y][x]:
                outside[y][x] = True
                q.append((x, y))
    while q:
        cx, cy = q.popleft()
        for nx, ny in ((cx - 1, cy), (cx + 1, cy), (cx, cy - 1), (cx, cy + 1)):
            if 0 <= nx < w and 0 <= ny < h and not outside[ny][nx] and grid[ny][nx] == 0:
                outside[ny][nx] = True
                q.append((nx, ny))
    sil = [[0 if outside[y][x] else 1 for x in range(w)] for y in range(h)]
    return sil


def generate_sprites():
    OUT_ASSETS.mkdir(parents=True, exist_ok=True)
    OUT_PREVIEW.mkdir(parents=True, exist_ok=True)

    lines = [
        "#ifndef BABYGAME_SPRITES_1BIT_H",
        "#define BABYGAME_SPRITES_1BIT_H",
        "",
        "#include <stdint.h>",
        "",
        "/* Auto-generated by tools/gen_assets.py. Do not edit by hand. */",
        "/* 64x64 1-bit MSB-first row-major bitmaps (1 = foreground, 0 = background). */",
        "",
        "typedef struct {",
        "    int width;",
        "    int height;",
        "    const uint8_t *bitmap;",
        "} Sprite1Bit;",
        "",
    ]

    all_previews = []
    grids_by_name = {}

    for name, fn in SPRITES:
        img = fn()
        grid = to_1bit_64(img)
        grids_by_name[name] = grid
        bit_rows, prev = grid_to_rows_and_preview(grid)
        arr_name = "k_" + name.lower() + "_bits"
        lines.append(f"static const uint8_t {arr_name}[512] = {{")
        for r in bit_rows:
            hex_str = ", ".join(f"0x{b:02X}" for b in r)
            lines.append(f"    {hex_str},")
        lines.append("};")
        lines.append(f"static const Sprite1Bit {name} = {{ 64, 64, {arr_name} }};")
        lines.append("")
        all_previews.append((name, prev))

    # Generate solid silhouette variants
    for src_name in SILHOUETTE_SOURCES:
        sil_name = src_name.replace("SPRITE_", "SPRITE_SIL_")
        sil_grid = make_silhouette_grid(grids_by_name[src_name])
        bit_rows, prev = grid_to_rows_and_preview(sil_grid)
        arr_name = "k_" + sil_name.lower() + "_bits"
        lines.append(f"static const uint8_t {arr_name}[512] = {{")
        for r in bit_rows:
            hex_str = ", ".join(f"0x{b:02X}" for b in r)
            lines.append(f"    {hex_str},")
        lines.append("};")
        lines.append(f"static const Sprite1Bit {sil_name} = {{ 64, 64, {arr_name} }};")
        lines.append("")
        all_previews.append((sil_name, prev))

    lines.append("#endif /* BABYGAME_SPRITES_1BIT_H */")
    lines.append("")

    (OUT_ASSETS / "sprites_1bit.h").write_text("\n".join(lines), encoding="utf-8")

    # Contact sheet: 4 columns x 8 rows = 32 sprites
    cols = 4
    rows_n = (len(all_previews) + cols - 1) // cols
    cell_w, cell_h = 220, 236
    sheet = Image.new("L", (cols * cell_w, rows_n * cell_h), WHITE)
    sd = ImageDraw.Draw(sheet)
    for idx, (name, prev) in enumerate(all_previews):
        gx = (idx % cols) * cell_w
        gy = (idx // cols) * cell_h
        sd.rectangle((gx + 4, gy + 4, gx + cell_w - 4, gy + cell_h - 4), outline=180, width=2)
        up = prev.resize((192, 192), Image.Resampling.NEAREST)
        sheet.paste(up, (gx + 14, gy + 10))
        sd.text((gx + 12, gy + 208), name, fill=BLACK)
    sheet.save(OUT_PREVIEW / "sprites_sheet.png")
    print(f"Generated {len(SPRITES)} sprites + {len(SILHOUETTE_SOURCES)} silhouettes -> {OUT_ASSETS / 'sprites_1bit.h'}")


def find_sc_font(path, size):
    for idx in range(16):
        try:
            f = ImageFont.truetype(path, size, index=idx)
        except OSError:
            break
        family, style = f.getname()
        if "SC" in family or "SC" in style:
            print(f"Selected font index {idx}: {family} / {style}")
            return f
    raise RuntimeError(f"Simplified Chinese (SC) face not found in {path}")


def collect_non_ascii_chars():
    chars = set("0123456789：（）[]「」【】！？，。、；·—…/+-×÷")
    for ext in ("*.c", "*.h"):
        for path in SRC_DIR.rglob(ext):
            if "assets" in path.parts:
                continue
            text = path.read_text(encoding="utf-8")
            for ch in text:
                if ord(ch) >= 0x80:
                    chars.add(ch)
    return sorted(chars)


def rasterize_glyph(font, ch, w, h, threshold=110):
    canvas = Image.new("L", (w, h), WHITE)
    draw = ImageDraw.Draw(canvas)
    if ord(ch) < 0x80:
        baseline_y = h - 5
        draw.text((w // 2, baseline_y), ch, font=font, fill=BLACK, anchor="ms")
    else:
        bbox = draw.textbbox((0, 0), ch, font=font)
        gw = bbox[2] - bbox[0]
        gh = bbox[3] - bbox[1]
        ox = (w - gw) // 2 - bbox[0]
        oy = (h - gh) // 2 - bbox[1]
        draw.text((ox, oy), ch, font=font, fill=BLACK)

    row_bytes_len = (w + 7) // 8
    data = []
    preview = Image.new("L", (w, h), WHITE)
    for y in range(h):
        for bx in range(row_bytes_len):
            b = 0
            for bit in range(8):
                x = bx * 8 + bit
                if x < w and canvas.getpixel((x, y)) < threshold:
                    b |= (0x80 >> bit)
                    preview.putpixel((x, y), BLACK)
            data.append(b)
    return data, preview


def generate_font():
    font_path = "/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc"
    sc_24 = find_sc_font(font_path, 22)
    ascii_font_path = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
    en_24 = ImageFont.truetype(ascii_font_path, 19)

    cjk_chars = collect_non_ascii_chars()

    lines = [
        "#ifndef BABYGAME_FONT_SIMPLE_H",
        "#define BABYGAME_FONT_SIMPLE_H",
        "",
        "#include <stdint.h>",
        "",
        "/* Auto-generated by tools/gen_assets.py. Do not edit by hand. */",
        "/* ASCII: 12x24 (2 bytes/row = 48 bytes). CJK: 24x24 (3 bytes/row = 72 bytes). */",
        "",
        "#define FONT_ASCII_W 12",
        "#define FONT_ASCII_H 24",
        "#define FONT_CJK_W   24",
        "#define FONT_CJK_H   24",
        "",
        "typedef struct {",
        "    uint32_t codepoint;",
        "    uint8_t rows[72];",
        "} FontGlyph24;",
        "",
        "static const uint8_t k_ascii_font_12x24[95][48] = {",
    ]

    for code in range(0x20, 0x7F):
        ch = chr(code)
        data, _ = rasterize_glyph(en_24, ch, 12, 24, threshold=130)
        hex_str = ", ".join(f"0x{b:02X}" for b in data)
        esc = "\\" if ch == "\\" else ch
        lines.append(f"    {{ {hex_str} }}, /* '{esc}' */")
    lines.append("};")
    lines.append("")

    lines.append(f"static const FontGlyph24 k_cjk_glyphs[{len(cjk_chars)}] = {{")
    for ch in cjk_chars:
        cp = ord(ch)
        data, _ = rasterize_glyph(sc_24, ch, 24, 24, threshold=120)
        hex_str = ", ".join(f"0x{b:02X}" for b in data)
        lines.append(f"    {{ 0x{cp:04X}U, {{ {hex_str} }} }}, /* {ch} */")
    lines.append("};")
    lines.append(f"#define FONT_CJK_COUNT {len(cjk_chars)}")
    lines.append("")
    lines.append("#endif /* BABYGAME_FONT_SIMPLE_H */")
    lines.append("")

    (OUT_ASSETS / "font_simple.h").write_text("\n".join(lines), encoding="utf-8")
    print(f"Generated 95 ASCII + {len(cjk_chars)} CJK glyphs -> {OUT_ASSETS / 'font_simple.h'}")


def main():
    generate_sprites()
    generate_font()


if __name__ == "__main__":
    main()
