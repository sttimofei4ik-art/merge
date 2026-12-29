import struct, collections, os

base = r"C:\Program Files (x86)\Steam\steamapps\common\Half-Life\valve\sprites"
for name in ["1280crosshairs.spr", "320hud1.spr", "640hud7.spr", "640_logo.spr", "320hud2.spr", "640hud1.spr"]:
    p = os.path.join(base, name)
    d = open(p, "rb").read()
    h = struct.unpack_from("<iiiifiiifi", d, 0)
    print(name, len(d), "hdr:", h)
    off = 40
    cnt = struct.unpack_from("<h", d, off)[0]
    pal = d[off + 2: off + 2 + cnt * 3]
    print("  palette cnt:", cnt, "first colors:", [tuple(pal[i * 3:i * 3 + 3]) for i in range(4)])
    off += 2 + cnt * 3
    for fi in range(min(h[6], 2)):
        typ, ox, oy, w, hh = struct.unpack_from("<iiiii", d, off)
        off += 20
        pix = d[off:off + w * hh]
        off += w * hh
        c = collections.Counter(pix)
        print("  frame", fi, "type", typ, ox, oy, w, hh, "top idx:", c.most_common(4), "next off", off)
