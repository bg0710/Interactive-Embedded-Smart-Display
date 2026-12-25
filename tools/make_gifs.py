# Draws the four built-in 240x240 GIFs (heartbeat, cyber_loading, rain, hello)
# with one shared 48-colour palette each. DejaVu font paths are for Linux; change
# MONO/SANS to fonts on your system if needed.
import math, random, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter

S = 240          # output size
SS = 2           # supersample
W = S * SS
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "gifs")   # output folder
os.makedirs(OUT, exist_ok=True)
MONO = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf"
SANS = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

def finish(frames, name, ms):
    small = [f.resize((S, S), Image.LANCZOS) for f in frames]
    # one shared palette for the whole animation keeps it small + flicker-free
    strip = Image.new("RGB", (S, S * len(small)))
    for i, f in enumerate(small): strip.paste(f, (0, i * S))
    pal = strip.quantize(colors=48, method=Image.MEDIANCUT)
    q = [f.quantize(palette=pal, dither=Image.NONE) for f in small]
    path = os.path.join(OUT, name + ".gif")
    q[0].save(path, save_all=True, append_images=q[1:], duration=ms, loop=0, optimize=True, disposal=1)
    print(name, os.path.getsize(path), "bytes", len(q), "frames")

def heart_poly(cx, cy, s):
    pts = []
    for i in range(80):
        t = i / 80 * 2 * math.pi
        x = 16 * math.sin(t) ** 3
        y = 13 * math.cos(t) - 5 * math.cos(2*t) - 2 * math.cos(3*t) - math.cos(4*t)
        pts.append((cx + x * s, cy - y * s))
    return pts

# 1. heartbeat ---------------------------------------------------------
def heartbeat():
    frames = []
    N = 18
    for i in range(N):
        t = i / N
        beat = max(0, 1 - abs(t - 0.05) / 0.08) + 0.7 * max(0, 1 - abs(t - 0.25) / 0.08)
        im = Image.new("RGB", (W, W), (0, 0, 0)); d = ImageDraw.Draw(im)
        for k in range(3):                             # expanding glow rings
            r = (40 + ((t + k / 3) % 1) * 90) * SS
            a = 1 - ((t + k / 3) % 1)
            c = (int(120 * a), int(20 * a), int(70 * a))
            d.ellipse([W/2 - r, W/2 - r, W/2 + r, W/2 + r], outline=c, width=3 * SS)
        s = (3.6 + beat * 0.9) * SS
        d.polygon(heart_poly(W/2, W/2 + 6*SS, s), fill=(255, 60, 130))
        d.ellipse([W/2 - 34*SS, W/2 - 30*SS, W/2 - 20*SS, W/2 - 16*SS], fill=(255, 200, 225))
        frames.append(im)
    finish(frames, "heartbeat", 60)

# 2. cyber loading -----------------------------------------------------
def loading():
    frames = []
    N = 20
    font = ImageFont.truetype(MONO, 16 * SS)
    for i in range(N):
        t = i / N
        im = Image.new("RGB", (W, W), (0, 0, 0)); d = ImageDraw.Draw(im)
        r = 70 * SS
        d.ellipse([W/2-r, W/2-r, W/2+r, W/2+r], outline=(20, 50, 60), width=8*SS)
        start = t * 360
        d.arc([W/2-r, W/2-r, W/2+r, W/2+r], start, start + 110, fill=(140, 255, 255), width=8*SS)
        d.arc([W/2-r, W/2-r, W/2+r, W/2+r], start + 180, start + 230, fill=(0, 140, 255), width=8*SS)
        r2 = 92 * SS
        for k in range(12):
            a = k / 12 * 2 * math.pi - t * 2 * math.pi * 0.5
            on = (k + int(t * 12)) % 12 < 3
            x, y = W/2 + math.cos(a) * r2, W/2 + math.sin(a) * r2
            rr = (4 if on else 2) * SS
            d.ellipse([x-rr, y-rr, x+rr, y+rr], fill=(140, 255, 255) if on else (30, 70, 80))
        dots = "." * (1 + int(t * 3) % 3)
        txt = "LOADING" + dots
        tw = d.textlength("LOADING...", font=font)
        d.text((W/2 - tw/2, W/2 - 10*SS), txt, font=font, fill=(140, 255, 255))
        frames.append(im)
    finish(frames, "cyber_loading", 70)

# 3. rain --------------------------------------------------------------
def rain():
    random.seed(3)
    N = 24
    drops = [(random.uniform(30, 210), random.uniform(0, 1), random.uniform(0.8, 1.2)) for _ in range(14)]
    frames = []
    for i in range(N):
        t = i / N
        im = Image.new("RGB", (W, W), (2, 6, 14)); d = ImageDraw.Draw(im)
        for x, off, sp in drops:
            p = (t * sp * 2 + off) % 1
            y = 20 + p * 170
            if y < 185:
                d.line([(x*SS, y*SS), (x*SS, (y + 14)*SS)], fill=(120, 220, 255), width=3*SS)
            else:
                rr = (y - 185) * 2.2
                a = max(0, 1 - (y - 185) / 6)
                c = (int(120*a), int(220*a), int(255*a))
                d.ellipse([(x-rr)*SS, (192-rr/3)*SS, (x+rr)*SS, (192+rr/3)*SS], outline=c, width=2*SS)
        d.line([(40*SS, 194*SS), (200*SS, 194*SS)], fill=(20, 50, 70), width=2*SS)
        frames.append(im)
    finish(frames, "rain", 60)

# 4. hello -------------------------------------------------------------
def hello():
    N = 20
    font = ImageFont.truetype(SANS, 46 * SS)
    frames = []
    letters = "HELLO"
    widths = [ImageDraw.Draw(Image.new("RGB", (1, 1))).textlength(c, font=font) for c in letters]
    total = sum(widths) + 4 * SS * (len(letters) - 1)
    for i in range(N):
        t = i / N
        im = Image.new("RGB", (W, W), (0, 0, 0)); d = ImageDraw.Draw(im)
        x = W/2 - total/2
        for k, c in enumerate(letters):
            y = W/2 - 30*SS - abs(math.sin((t - k * 0.08) * 2 * math.pi)) * 16 * SS
            col = (140, 255, 255) if k % 2 == 0 else (255, 120, 190)
            d.text((x, y), c, font=font, fill=col)
            x += widths[k] + 4 * SS
        for k in range(4):                           # twinkles
            a = k / 4 * 2 * math.pi + t * 2 * math.pi
            px, py = W/2 + math.cos(a) * 95 * SS, W/2 + math.sin(a) * 95 * SS
            s = (3 + 3 * abs(math.sin(t * 6.28 + k))) * SS
            d.line([(px - s, py), (px + s, py)], fill=(255, 220, 120), width=2*SS)
            d.line([(px, py - s), (px, py + s)], fill=(255, 220, 120), width=2*SS)
        frames.append(im)
    finish(frames, "hello", 70)

heartbeat(); loading(); rain(); hello()
