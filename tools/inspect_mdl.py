import struct, sys, os, glob

def rd(fmt, data, off):
    return struct.unpack_from(fmt, data, off)

def inspect(path, verbose=True):
    d = open(path, 'rb').read()
    ident, ver = rd('<4si', d, 0)
    if ident != b'IDST':
        return None
    name = d[8:72].split(b'\0')[0].decode('latin1', 'replace')
    length = rd('<i', d, 72)[0]
    numbones, boneindex = rd('<ii', d, 140)
    numseq, seqindex = rd('<ii', d, 164)
    numtextures, textureindex, texturedataindex = rd('<iii', d, 180)
    numskinref, numskinfamilies, skinindex = rd('<iii', d, 192)
    numbodyparts, bodypartindex = rd('<ii', d, 204)
    numatt = rd('<i', d, 212)[0]
    tex = []
    for i in range(numtextures):
        o = textureindex + i * 80
        tname = d[o:o+64].split(b'\0')[0].decode('latin1', 'replace')
        flags, w, h, idx = rd('<iiii', d, o + 64)
        tex.append((tname, w, h, flags, idx))
    seqs = []
    for i in range(numseq):
        o = seqindex + i * 176
        label = d[o:o+32].split(b'\0')[0].decode('latin1', 'replace')
        fps, flags, activity, actweight, numevents, eventindex, numframes = rd('<fiiiiii', d, o + 32)
        numblends, animindex = rd('<ii', d, o + 120)
        seqs.append((i, label, fps, activity, actweight, numblends, animindex, numevents, numframes, flags))
    info = dict(name=name, size=len(d), ver=ver, bones=numbones, seqs=seqs, tex=tex, numskinref=numskinref, numskinfamilies=numskinfamilies, bodyparts=numbodyparts)
    if verbose:
        print(f"\n== {os.path.basename(path)} ({len(d)} bytes) name={name} ver={ver} bones={numbones} seqs={len(seqs)} tex={len(tex)} skins={numskinfamilies}x{numskinref}")
        for t in tex:
            print(f"  tex: {t[0]} {t[1]}x{t[2]} flags={t[3]}")
        for s in seqs:
            print(f"  seq {s[0]:2d}: {s[1]!r} fps={s[2]:.1f} act={s[3]} flags={s[9]} frames={s[8]} blends={s[5]} anim={s[6]} events={s[7]}")
    return info

if __name__ == '__main__':
    args = sys.argv[1:]
    if not args:
        base = r'C:\Users\Demid\AppData\Local\Temp\opencode\nyx\cstrike\models'
        args = sorted(glob.glob(os.path.join(base, '*.mdl')))
    for a in args:
        inspect(a, verbose='-q' not in sys.argv)

