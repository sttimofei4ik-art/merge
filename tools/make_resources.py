"""Build the mod resources for BUILD/merge (view models, sounds, menu sprites).

Sources:
  - GoldSrc view models and weapon sounds: Counter-Strike 1.6 (fallback source)
  - Menu icons: generated 64x32 GoldSrc sprites (one per buy-menu item)

Run: python tools/make_resources.py
"""
import os, shutil, struct, wave, math
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.join(ROOT, 'BUILD')
MOD = os.path.join(BUILD, 'merge')
CS = r'D:\games\Counter-Strike 1.6 Original\cstrike'

# ---------------------------------------------------------------------------
# 1. View models
# ---------------------------------------------------------------------------
VIEWMODELS = [
    'v_knife.mdl', 'v_glock18.mdl', 'v_usp.mdl', 'v_deagle.mdl', 'v_mp5.mdl',
    'v_ak47.mdl', 'v_m4a1.mdl', 'v_awp.mdl', 'v_xm1014.mdl', 'v_m249.mdl',
]

def copy_models():
    dst = os.path.join(MOD, 'models', 'cs2hl')
    os.makedirs(dst, exist_ok=True)
    total = 0
    for m in VIEWMODELS:
        src = os.path.join(CS, 'models', m)
        out = os.path.join(dst, m)
        shutil.copyfile(src, out)
        total += os.path.getsize(out)
    print('models: %d files, %d bytes' % (len(VIEWMODELS), total))

# ---------------------------------------------------------------------------
# 2. Sounds
# ---------------------------------------------------------------------------
def read_wav(name):
    p = os.path.join(CS, 'sound', name)
    w = wave.open(p, 'rb')
    params = w.getparams()
    data = w.readframes(w.getnframes())
    w.close()
    return params, data

def write_wav(path, params, data):
    w = wave.open(path, 'wb')
    w.setnchannels(params.nchannels)
    w.setsampwidth(params.sampwidth)
    w.setframerate(params.framerate)
    w.writeframes(data)
    w.close()

def make_sound(out_name, parts):
    """parts: list of sound-relative filenames (concatenated)."""
    params0 = None
    chunks = []
    for part in parts:
        params, data = read_wav(part)
        if params0 is None:
            params0 = params
        else:
            # all CS 1.6 weapon samples are 22050 Hz 8-bit mono
            if (params.nchannels, params.sampwidth, params.framerate) != (params0.nchannels, params0.sampwidth, params0.framerate):
                raise RuntimeError('format mismatch: %s' % part)
        chunks.append(data)
    out = os.path.join(MOD, 'sound', 'cs2hl', out_name)
    write_wav(out, params0, b''.join(chunks))
    return os.path.getsize(out)

SOUNDS = {
    'knife_deploy.wav': ['weapons/knife_deploy1.wav'],
    'knife_slash1.wav': ['weapons/knife_slash1.wav'],
    'knife_slash2.wav': ['weapons/knife_slash2.wav'],
    'knife_stab.wav': ['weapons/knife_stab.wav'],
    'knife_hit.wav': ['weapons/knife_hit1.wav'],

    'glock_fire1.wav': ['weapons/glock18-1.wav'],
    'glock_fire2.wav': ['weapons/glock18-2.wav'],
    'glock_draw.wav': ['weapons/usp_sliderelease.wav'],
    'glock_reload.wav': ['weapons/usp_clipout.wav', 'weapons/usp_clipin.wav'],

    'usp_fire1.wav': ['weapons/usp1.wav'],
    'usp_fire2.wav': ['weapons/usp2.wav'],
    'usp_draw.wav': ['weapons/usp_sliderelease.wav'],
    'usp_reload.wav': ['weapons/usp_clipout.wav', 'weapons/usp_clipin.wav'],

    'deagle_fire1.wav': ['weapons/deagle-1.wav'],
    'deagle_fire2.wav': ['weapons/deagle-2.wav'],
    'deagle_draw.wav': ['weapons/de_deploy.wav'],
    'deagle_reload.wav': ['weapons/de_clipout.wav', 'weapons/de_clipin.wav'],

    'mp7_fire1.wav': ['weapons/mp5-1.wav'],
    'mp7_fire2.wav': ['weapons/mp5-2.wav'],
    'mp7_draw.wav': ['weapons/mp5_slideback.wav'],
    'mp7_reload.wav': ['weapons/mp5_clipout.wav', 'weapons/mp5_clipin.wav'],

    'ak47_fire1.wav': ['weapons/ak47-1.wav'],
    'ak47_fire2.wav': ['weapons/ak47-2.wav'],
    'ak47_draw.wav': ['weapons/ak47_boltpull.wav'],
    'ak47_reload.wav': ['weapons/ak47_clipout.wav', 'weapons/ak47_clipin.wav', 'weapons/ak47_boltpull.wav'],

    'm4a1_fire1.wav': ['weapons/m4a1-1.wav'],
    'm4a1_draw.wav': ['weapons/m4a1_deploy.wav'],
    'm4a1_reload.wav': ['weapons/m4a1_clipout.wav', 'weapons/m4a1_clipin.wav', 'weapons/m4a1_boltpull.wav'],

    'awp_fire1.wav': ['weapons/awp1.wav'],
    'awp_draw.wav': ['weapons/awp_deploy.wav'],
    'awp_reload.wav': ['weapons/awp_clipout.wav', 'weapons/awp_clipin.wav', 'weapons/boltdown.wav'],

    'xm1014_fire1.wav': ['weapons/xm1014-1.wav'],
    'xm1014_draw.wav': ['weapons/m3_pump.wav'],
    'xm1014_reload.wav': ['weapons/m3_insertshell.wav'],

    'm249_fire1.wav': ['weapons/m249-1.wav'],
    'm249_fire2.wav': ['weapons/m249-2.wav'],
    'm249_draw.wav': ['weapons/m249_coverup.wav'],
    'm249_reload.wav': ['weapons/m249_coverup.wav', 'weapons/m249_boxout.wav', 'weapons/m249_boxin.wav', 'weapons/m249_coverdown.wav'],
}

def make_sounds():
    dst = os.path.join(MOD, 'sound', 'cs2hl')
    os.makedirs(dst, exist_ok=True)
    total = 0
    for name, parts in SOUNDS.items():
        total += make_sound(name, parts)
    # AWP zoom sound used by CWeaponCS2::Precache/SecondaryAttack ("weapons/zoom.wav")
    zoom_src = os.path.join(CS, 'sound', 'weapons', 'zoom.wav')
    zoom_dst = os.path.join(MOD, 'sound', 'weapons', 'zoom.wav')
    os.makedirs(os.path.dirname(zoom_dst), exist_ok=True)
    shutil.copyfile(zoom_src, zoom_dst)
    total += os.path.getsize(zoom_dst)
    print('sounds: %d files, %d bytes' % (len(SOUNDS) + 1, total))

# ---------------------------------------------------------------------------
# 3. Menu sprites (64x32, 8-bit palette, index 255 = transparent)
# ---------------------------------------------------------------------------
W, H = 64, 32
SCALE = 2  # draw at 128x64, downsample

PALETTE = [
    (255, 255, 255), (225, 229, 235), (180, 186, 196), (130, 136, 148),
    (85, 90, 100), (45, 48, 55), (20, 22, 26),
    (255, 180, 50), (235, 140, 35), (180, 95, 30),
    (160, 105, 55), (110, 70, 40),
    (95, 115, 70), (65, 85, 55),
    (90, 150, 220), (60, 105, 170),
    (230, 90, 45), (255, 120, 60),
    (150, 235, 160), (110, 200, 130),
]
# index 255 transparent
PAL = PALETTE + [(0, 0, 0)] * (255 - len(PALETTE)) + [(255, 0, 255)]
assert len(PAL) == 256

WHITE, LIGHT, GRAY, DGRAY, DARK, BLACK = 0, 1, 2, 3, 4, 5
AMBER, ORANGE, BROWN, WOOD, DWOOD = 7, 8, 9, 10, 11
OLIVE, DOLIVE, BLUE, DBLUE, RED, LRED, GREEN, DGREEN = 12, 13, 14, 15, 16, 17, 18, 19

def draw_icon(kind):
    S = SCALE
    img = Image.new('RGBA', (W * S, H * S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)

    def rect(x1, y1, x2, y2, c, outline=None):
        d.rectangle([x1 * S, y1 * S, x2 * S, y2 * S], fill=PALETTE[c] + (255,),
                    outline=(PALETTE[outline] + (255,)) if outline is not None else None)

    def poly(pts, c, outline=None):
        d.polygon([(x * S, y * S) for x, y in pts], fill=PALETTE[c] + (255,),
                  outline=(PALETTE[outline] + (255,)) if outline is not None else None)

    def ell(cx, cy, rx, ry, c, outline=None):
        d.ellipse([(cx - rx) * S, (cy - ry) * S, (cx + rx) * S, (cy + ry) * S],
                  fill=PALETTE[c] + (255,), outline=(PALETTE[outline] + (255,)) if outline is not None else None)

    def line(pts, c, w=2):
        d.line([(x * S, y * S) for x, y in pts], fill=PALETTE[c] + (255,), width=int(w * S))

    def rects(items):
        for it in items:
            rect(*it)

    if kind in ('glock', '9mm'):
        body, grip, acc = (LIGHT, DGRAY, AMBER) if kind == 'glock' else (GRAY, WOOD, AMBER)
        rect(17, 10, 46, 15, body, DARK)          # slide
        rect(46, 11, 52, 14, DGRAY)               # muzzle
        poly([(20, 15), (32, 15), (29, 27), (18, 28)], grip, DARK)
        rect(21, 16, 30, 18, DARK)                # slide serrations
        line([(32, 15), (36, 15), (36, 20), (30, 20)], DARK, 1.2)  # trigger guard
        rect(18, 27, 29, 28, acc)
        rect(20, 11, 32, 12, WHITE)
    elif kind == 'usp':
        rect(15, 10, 44, 15, LIGHT, DARK)
        rect(44, 11, 62, 14, DGRAY, DARK)         # suppressor
        rect(48, 12, 60, 12, GRAY)
        poly([(19, 15), (31, 15), (28, 27), (17, 28)], DGRAY, DARK)
        line([(31, 15), (35, 15), (35, 20), (29, 20)], DARK, 1.2)
        rect(17, 27, 28, 28, AMBER)
        rect(18, 11, 30, 12, WHITE)
    elif kind == 'deagle':
        rect(13, 9, 47, 16, LIGHT, DARK)
        rect(47, 10, 56, 15, GRAY, DARK)
        rect(14, 9, 46, 11, WHITE)
        poly([(20, 16), (34, 16), (30, 28), (17, 29)], DARK, BLACK)
        line([(34, 16), (39, 16), (39, 21), (32, 21)], DARK, 1.3)
        rect(18, 28, 29, 29, AMBER)
        rect(15, 12, 26, 13, GRAY)
    elif kind == '357':
        rect(20, 11, 52, 15, GRAY, DARK)          # barrel
        rect(52, 12, 57, 14, DGRAY)
        ell(27, 16, 6, 6, LIGHT, DARK)            # cylinder
        ell(27, 16, 2, 2, DGRAY)
        poly([(16, 17), (28, 17), (24, 28), (13, 29)], WOOD, DARK)  # grip
        line([(28, 17), (33, 17), (33, 22), (27, 22)], DARK, 1.2)
        rect(14, 28, 24, 29, AMBER)
        rect(21, 12, 40, 12, WHITE)
    elif kind in ('mp7', 'mp5'):
        if kind == 'mp7':
            rect(17, 11, 45, 17, DARK, BLACK)
            rect(45, 13, 55, 16, DGRAY)
            poly([(10, 12), (17, 12), (17, 17), (12, 18)], DGRAY)
            poly([(22, 17), (29, 17), (28, 26), (21, 27)], DGRAY, BLACK)
            rect(32, 17, 38, 26, AMBER, BLACK)     # mag
            rect(39, 17, 44, 24, DARK)
            rect(18, 12, 30, 13, LIGHT)
            rect(48, 14, 54, 14, GRAY)
        else:
            rect(14, 11, 43, 17, DARK, BLACK)
            rect(43, 13, 57, 15, DGRAY)
            poly([(4, 12), (14, 12), (14, 16), (6, 17)], DGRAY)
            poly([(28, 17), (35, 17), (37, 26), (30, 27)], AMBER, BLACK)
            poly([(20, 17), (26, 17), (25, 26), (19, 26)], DGRAY, BLACK)
            rect(15, 12, 26, 13, LIGHT)
    elif kind in ('ak47', 'm4a1'):
        if kind == 'ak47':
            poly([(2, 12), (15, 11), (16, 16), (5, 18)], WOOD, DARK)
            rect(15, 11, 42, 16, DARK, BLACK)
            rect(42, 11, 52, 15, WOOD, DARK)
            rect(52, 13, 62, 14, DGRAY)
            rect(48, 12, 52, 13, DGRAY)
            poly([(27, 16), (34, 16), (38, 26), (31, 28)], ORANGE, DARK)  # curved mag
            poly([(20, 16), (26, 16), (25, 25), (19, 25)], WOOD, DARK)
            rect(16, 12, 30, 12.5, LIGHT)
        else:
            poly([(2, 12), (15, 11), (16, 16), (5, 18)], DGRAY, BLACK)
            rect(15, 11, 43, 16, LIGHT, DARK)
            rect(43, 12, 62, 15, DGRAY, BLACK)     # suppressor
            rect(47, 13, 59, 13.5, GRAY)
            poly([(29, 16), (36, 16), (35, 26), (29, 27)], DARK, BLACK)
            poly([(21, 16), (27, 16), (26, 25), (20, 25)], DGRAY, BLACK)
            rect(18, 9, 34, 10.5, DGRAY)           # carry handle
            rect(17, 12, 30, 12.5, WHITE)
    elif kind == 'awp':
        poly([(3, 15), (14, 10), (17, 16), (6, 21)], OLIVE, DARK)       # stock
        rect(14, 12, 40, 17, OLIVE, DARK)                                # body
        rect(40, 13, 62, 15, DGRAY)                                      # barrel
        rect(20, 6, 44, 9, DGRAY, BLACK)                                 # scope
        rect(22, 9, 24, 12, BLACK)
        rect(38, 9, 40, 12, BLACK)
        ell(44, 7.5, 3, 2, LIGHT, DARK)
        poly([(28, 17), (35, 17), (34, 23), (28, 24)], AMBER, BLACK)     # mag
        poly([(20, 17), (25, 17), (24, 23), (19, 23)], DOLIVE, BLACK)
    elif kind == 'xm1014':
        poly([(3, 13), (14, 10), (17, 16), (6, 20)], DGRAY, BLACK)
        rect(15, 11, 46, 16, DARK, BLACK)
        rect(46, 13, 62, 15, DGRAY)
        rect(42, 15, 60, 17, AMBER, BLACK)       # tube
        rect(42, 16, 54, 19, ORANGE, BLACK)      # pump
        poly([(19, 16), (25, 16), (24, 25), (18, 25)], DGRAY, BLACK)
        rect(16, 12, 30, 12.5, LIGHT)
    elif kind == 'm249':
        poly([(2, 14), (14, 10), (17, 16), (5, 21)], DOLIVE, BLACK)
        rect(14, 11, 44, 18, DARK, BLACK)
        rect(44, 12, 62, 15, DGRAY)
        rect(44, 16, 58, 17, DGRAY)
        rect(24, 18, 39, 28, AMBER, BLACK)       # box mag
        rect(28, 20, 36, 21, ORANGE)
        poly([(18, 18), (24, 18), (23, 26), (17, 26)], DGRAY, BLACK)
        rect(30, 6, 42, 8, DGRAY, BLACK)         # carry handle
        read_ = None
        line([(48, 17), (44, 26)], DGRAY, 1.5)   # bipod
        line([(52, 17), (56, 26)], DGRAY, 1.5)
        rect(15, 12, 28, 12.5, LIGHT)
    elif kind == 'crowbar':
        line([(12, 27), (48, 8)], RED, 2.6)
        line([(12, 27), (48, 8)], ORANGE, 1.0)
        d.arc([42 * S, 1 * S, 58 * S, 15 * S], 200, 80, fill=PALETTE[RED] + (255,), width=int(2.6 * S))
        line([(52, 3), (58, 8), (55, 13)], ORANGE, 1.4)
    elif kind == 'shotgun':
        poly([(3, 14), (14, 11), (17, 16), (6, 20)], WOOD, DARK)
        rect(15, 12, 44, 16, DARK, BLACK)
        rect(44, 12, 62, 14, GRAY)
        rect(40, 15, 58, 17, DGRAY, BLACK)
        rect(40, 16, 52, 19, WOOD, DARK)
        poly([(19, 16), (25, 16), (24, 24), (18, 24)], WOOD, DARK)
        rect(16, 12.5, 30, 13, LIGHT)
    elif kind == 'crossbow':
        line([(4, 17), (42, 15)], WOOD, 2.4)
        d.arc([34 * S, 2 * S, 62 * S, 30 * S], 110, 250, fill=PALETTE[AMBER] + (255,), width=int(2.2 * S))
        line([(54, 5), (38, 16), (54, 27)], LIGHT, 1.0)
        line([(8, 16), (60, 16)], GRAY, 1.4)
        poly([(58, 14), (64, 16), (58, 18)], WHITE)
        line([(24, 16), (30, 25), (36, 16)], DGRAY, 1.2)
        rect(6, 15, 14, 19, DARK)
    elif kind == 'rpg':
        rect(12, 12, 56, 20, OLIVE, DARK)
        poly([(4, 14), (12, 11), (12, 21), (4, 20)], DGRAY, BLACK)
        poly([(56, 11), (63, 9), (63, 23), (56, 21)], AMBER, BLACK)
        line([(56, 12), (63, 10)], ORANGE, 1.0)
        poly([(24, 20), (31, 20), (30, 28), (23, 28)], DGRAY, BLACK)
        rect(28, 6, 36, 10, DGRAY, BLACK)
        rect(16, 13, 44, 13.5, LIGHT)
        rect(42, 11, 44, 21, DGRAY)
    elif kind == 'gauss':
        poly([(3, 15), (13, 10), (17, 16), (6, 21)], DGRAY, BLACK)
        rect(15, 12, 44, 18, BLUE, DBLUE)
        rect(44, 13, 62, 15, LIGHT)
        rect(44, 18, 60, 19.5, LIGHT)
        for x in (46, 51, 56):
            rect(x, 11, x + 2, 20, AMBER, DARK)
        rect(20, 7, 38, 10, DGRAY, BLACK)
        ell(40, 8.5, 4, 2.2, AMBER, DARK)
        poly([(21, 18), (27, 18), (26, 26), (20, 26)], DGRAY, BLACK)
        rect(16, 13, 30, 13.5, WHITE)
    elif kind == 'egon':
        rect(6, 14, 22, 18, DGRAY, BLACK)
        rect(18, 11, 44, 21, DARK, BLACK)
        poly([(22, 21), (30, 21), (29, 29), (21, 29)], DGRAY, BLACK)
        ell(50, 16, 11, 11, AMBER, DARK)
        ell(50, 16, 7, 7, ORANGE, DARK)
        ell(50, 16, 3, 3, WHITE)
        line([(40, 7), (56, 4)], DGRAY, 1.6)
        rect(24, 6, 42, 10, BLUE, DBLUE)
        rect(26, 7, 40, 7.5, LIGHT)
        rect(19, 12, 34, 12.5, LIGHT)
    else:
        rect(20, 12, 44, 20, GRAY, DARK)

    small = img.resize((W, H), Image.LANCZOS)
    px = small.load()
    idx = bytearray(W * H)
    for y in range(H):
        for x in range(W):
            r, g, b, a = px[x, y]
            if a < 110:
                idx[y * W + x] = 255
                continue
            # map to nearest palette colour
            best = 0
            bd = 1 << 30
            for i, (pr, pg, pb) in enumerate(PALETTE):
                dr, dg, db = r - pr, g - pg, b - pb
                dist = dr * dr + dg * dg + db * db
                if dist < bd:
                    bd = dist
                    best = i
            idx[y * W + x] = best
    return bytes(idx)

def make_spr(path, pixels):
    radius = math.sqrt((W / 2.0) ** 2 + (H / 2.0) ** 2)
    hdr = struct.pack('<iiiifiiifi', 0x50534449, 2, 2, 1, radius, W, H, 1, 0.0, 1)
    pal = b''.join(bytes(c) for c in PAL)
    frame = struct.pack('<iiiii', 0, -(W // 2), H // 2, W, H) + pixels
    with open(path, 'wb') as f:
        f.write(hdr + struct.pack('<h', 256) + pal + frame)

ICONS = {
    'glock': 'glock', 'usp': 'usp', 'deagle': 'deagle', 'mp7': 'mp7', 'ak47': 'ak47',
    'm4a1': 'm4a1', 'awp': 'awp', 'xm1014': 'xm1014', 'm249': 'm249',
    'crowbar': 'crowbar', '9mm': '9mm', '357': '357', 'mp5': 'mp5', 'shotgun': 'shotgun',
    'crossbow': 'crossbow', 'rpg': 'rpg', 'gauss': 'gauss', 'egon': 'egon',
}

def make_sprites():
    dst = os.path.join(MOD, 'sprites', 'cs2hl')
    os.makedirs(dst, exist_ok=True)
    total = 0
    for icon, kind in ICONS.items():
        out = os.path.join(dst, 'menu_%s.spr' % icon)
        make_spr(out, draw_icon(kind))
        total += os.path.getsize(out)
    print('sprites: %d files, %d bytes' % (len(ICONS), total))

# ---------------------------------------------------------------------------
# 4. liblist.gam
# ---------------------------------------------------------------------------
LIBLIST = '''// CS2HL Merge mod info
game "Merge"
startmap "c0a0"
trainmap "t0a0"
mpentity "info_player_deathmatch"
gamedll "dlls\\hl.dll"
gamedll_linux "dlls/hl.so"
fallback_dir "valve"
secure "0"
cldll "1"
type "singleplayer_only"
'''

def write_liblist():
    with open(os.path.join(MOD, 'liblist.gam'), 'w', encoding='ascii', newline='\r\n') as f:
        f.write(LIBLIST)

if __name__ == '__main__':
    os.makedirs(MOD, exist_ok=True)
    copy_models()
    make_sounds()
    make_sprites()
    write_liblist()
    print('resources done')
