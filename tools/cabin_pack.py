#!/usr/bin/env python3
"""cabin_pack.py PICTURE FOLDER: cuts one car's cabin photograph (1920 by 722) into the pieces that move in it.

cabin.png    the cabin, its side windows without the door mirrors
front.png    the same with the windscreen cut out, along the dashboard, the clock and the steering wheel: it stands before what
             moves behind the glass
mirror.png   the right door mirror, whole; its foot is at the lower left. heat.png: its glass when it is heated
inner.png, wiper.png   drawn here, in the photograph's light
The numbers are this photograph's. What it makes stays out of the repository, as the photograph does.
"""
import sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
from scipy import ndimage as nd

src, out = sys.argv[1], sys.argv[2]
photo = np.asarray(Image.open(src).convert("RGB")).astype(float)
H, W = photo.shape[:2]
assert (W, H) == (1920, 722)
rng = np.random.default_rng(1)
yy, xx = np.mgrid[0:H, 0:W].astype(float)


def lift(rgb): return 140 * (np.clip(rgb, 0, None) / 140) ** 0.8      # it was made for a brighter screen than its place here


def save(name, rgb, alpha=None):
    rgb = np.clip(rgb, 0, 255)
    if alpha is not None:
        rgb = np.dstack([rgb, np.clip(alpha, 0, 1) * 255])
    Image.fromarray(np.round(rgb).astype("uint8")).save(f"{out}/{name}")


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def polygon(points, size, blur=0.8):
    big = Image.new("L", (size[0] * 4, size[1] * 4))
    ImageDraw.Draw(big).polygon([(x * 4, y * 4) for x, y in points], fill=255)
    return nd.gaussian_filter(np.asarray(big.resize(size, Image.LANCZOS)) / 255.0, blur)


# --- the windscreen: down each column to where the light first falls off
grey = nd.gaussian_filter(photo.mean(2), 0.8)
glass = np.zeros((H, W))
left = np.interp(np.arange(H), [8, 182, 215], [429, 537, 560])
right = np.interp(np.arange(H), [8, 112, 175, 200, 215], [1492, 1430, 1390, 1358, 1330])
for x in range(429, 1493):
    end = 0
    for y in range(12, 215):
        if not left[y] < x < right[y]:
            if end: break
            continue
        if end and grey[y, x] < grey[y - 3, x] - 5: break
        end = y
    if end: glass[4:max(4, end - 1), x] = 1
inside = (xx > left[:, None]) & (xx < right[:, None])
glass = nd.median_filter(glass * inside, 5)
glass = nd.gaussian_filter(glass, 0.9)

# --- the door mirror: the picture ends in the middle of it, so its outer half is its inner half turned round
def at(x, y): return (1430 + (x - 890) / 3, y / 3)
END = 1684
inner = [at(*p) for p in [(1268, 590), (1290, 522), (1330, 480), (1390, 437), (1450, 402), (1500, 382), (1580, 371), (1652, 366), (1652, 722), (1480, 719), (1440, 713), (1248, 697)]]
rim = [at(*p) for p in [(1652, 366), (1580, 371), (1500, 382), (1462, 410), (1440, 455), (1431, 520), (1434, 640), (1450, 690), (1480, 719), (1652, 722)]]
x0, y0, h = 1540, 110, 134
wide = 2 * (END - x0)
a = polygon([(x - x0, y - y0) for x, y in inner], (wide, h))
b = polygon([(2 * (END - x0) - (x - x0), y - y0) for x, y in rim], (wide, h))
half = photo[y0:y0 + h, x0:END]
# the photograph gets dark towards its edge; the mirror itself does not
gain = np.interp(np.arange(x0, END), [1600, 1684], [1.0, 1.55])[None, :, None]
rgb = np.concatenate([half * gain, (half * gain)[:, ::-1]], 1)
seam = END - x0
soft = nd.gaussian_filter1d(rgb, 5, axis=1)
mix = np.exp(-((np.arange(wide) - seam) / 7.0) ** 2)[None, :, None]
rgb = rgb * (1 - mix) + soft * mix
# what is seen in it: the photograph's own light from top to bottom, without the piece of door that is cut off
seen = polygon([(x - x0, y - y0) for x, y in [at(1652, 374), at(1590, 378), at(1520, 390), at(1478, 418), at(1458, 460), at(1450, 520), at(1452, 640), at(1466, 690), at(1490, 716), at(1652, 720)]], (wide, h), 1.4)
seen = np.maximum(seen * (np.arange(wide) <= seam), seen[:, ::-1] * (np.arange(wide) > seam))
rows = nd.gaussian_filter1d(half[:, 1630 - x0:1662 - x0].mean(1), 2.5, axis=0)
rows[:26] = rows[26:40].mean(0)
light = (1.25 - 0.35 * np.arange(wide) / wide)[None, :, None]
rgb = rgb * (1 - seen[..., None]) + rows[:, None] * light * seen[..., None]
save("mirror.png", lift(rgb * 3.0), np.maximum(a * (np.arange(wide) <= seam), b * (np.arange(wide) > seam)))

warm = np.linspace(0.25, 0.85, h)[:, None] * nd.gaussian_filter(seen, 3)      # heated: warm from below, in the glass alone
save("heat.png", np.broadcast_to(np.array([255.0, 120, 50]), (h, wide, 3)), warm)

# --- the cabin without them: sky from above the mirror carried down behind it
plate = photo.copy()
box = (slice(100, 243), slice(1545, 1690))
top = nd.gaussian_filter(photo, (3, 3, 0))[100, 1545:1690]
fall = np.linspace(1.0, 1.6, 143)[:, None, None]
sky = np.maximum(top[None], 2) * fall
sky += nd.gaussian_filter(rng.normal(0, 1, sky.shape[:2]), 0.7)[..., None] * 1.2
hole = polygon([(x, y) for x, y in [at(1238, 706), at(1262, 590), at(1284, 505), at(1330, 462), at(1390, 418), at(1450, 384), at(1500, 364), at(1580, 352), (1692, 114), (1692, 241), at(1480, 722), at(1440, 717)]], (W, H), 4)
hole[242:] = 0
m = hole[box][..., None]
plate[box] = plate[box] * (1 - m) + sky * m
# it ends softly to the right, and to the left the same side is used turned round: there the photograph has no mirror's room
plate *= (1 - smooth(1636, 1688, xx))[..., None]
turned = plate[:, ::-1]
turned = np.roll(turned, 1926 - 1919, axis=1)
keep = smooth(352, 374, xx)[..., None]
plate = plate * keep + turned * (1 - keep)
save("cabin.png", lift(plate))
save("front.png", lift(plate), 1 - glass)

# --- drawn pieces, four times as large and then made small, slightly out of focus as things at that distance are
def big(w, h): return Image.new("L", (w * 4, h * 4)), w, h
def shape(w, h, draw, blur):
    im = Image.new("L", (w * 4, h * 4)); draw(ImageDraw.Draw(im)); return nd.gaussian_filter(np.asarray(im.resize((w, h), Image.LANCZOS)) / 255.0, blur)
def grain(rgb): return rgb + nd.gaussian_filter(rng.normal(0, 1, rgb.shape[:2]), 0.6)[..., None] * 1.0
tone = np.array([0.93, 0.97, 1.03])     # the photograph's cool grey

w, h = 300, 112
Y, X = np.mgrid[0:h, 0:w].astype(float)
def box4(d, x, y, x2, y2, r): d.rounded_rectangle([x * 4, y * 4, x2 * 4, y2 * 4], r * 4, fill=255)
stem = shape(w, h, lambda d: d.polygon([(4 * p, 4 * q) for p, q in [(122, 0), (178, 0), (163, 44), (137, 44)]], fill=255), 1.0)
body = shape(w, h, lambda d: box4(d, 14, 30, 286, 102, 22), 0.9)
face = shape(w, h, lambda d: box4(d, 19, 35, 281, 97, 18), 0.9)
rear = shape(w, h, lambda d: d.polygon([(4 * p, 4 * q) for p, q in [(58, 44), (242, 44), (268, 80), (32, 80)]], fill=255), 2.6)
heads = shape(w, h, lambda d: (box4(d, 64, 66, 108, 104, 13), box4(d, 192, 66, 236, 104, 13)), 2.6)
shade = np.interp(Y, [0, 44], [9, 26])
v = shade * stem
v = v * (1 - body) + body * np.interp(Y, [30, 36, 96, 102], [66, 24, 12, 30])
reflect = np.interp(Y, [35, 60, 97], [27, 21, 13]) * (1 + 0.15 * (X - 150) / 150)
reflect = reflect * (1 - rear) + rear * np.interp(Y, [44, 80], [44, 74])
reflect = reflect * (1 - heads * 0.92) + heads * 0.92 * 13
reflect += 9 * np.exp(-((X - 0.7 * Y - 205) / 22) ** 2)
v = v * (1 - face) + face * reflect
save("inner.png", lift(grain(v[..., None] * tone)), np.maximum(stem, body))

w, h = 400, 34      # its foot at (14, 20), the blade above the arm
Y, X = np.mgrid[0:h, 0:w].astype(float)
arm = shape(w, h, lambda d: d.polygon([(4 * p, 4 * q) for p, q in [(6, 13), (30, 12), (238, 12.5), (238, 16.5), (30, 23), (8, 25)]], fill=255), 0.8)
blade = shape(w, h, lambda d: d.polygon([(4 * p, 4 * q) for p, q in [(92, 8.5), (110, 6), (240, 4), (376, 6), (392, 8.5), (392, 11), (92, 11.5)]], fill=255), 0.8)
joint = shape(w, h, lambda d: box4(d, 224, 3, 256, 16, 4), 0.8)
v = 11 + 20 * np.exp(-((Y - 13.5) / 1.4) ** 2) * arm + 26 * np.exp(-((Y - 6.4) / 1.1) ** 2) * blade
save("wiper.png", grain(v[..., None] * tone), np.maximum(np.maximum(arm, blade), joint))
