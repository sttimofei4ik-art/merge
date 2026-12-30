import struct, sys

def load(p):
    d = open(p, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    optsize = struct.unpack_from('<H', d, pe + 20)[0]
    secoff = pe + 24 + optsize
    ib = struct.unpack_from('<I', d, pe + 24 + 28)[0]
    secs = []
    for i in range(nsec):
        o = secoff + i * 40
        nm = d[o:o+8].rstrip(b'\0').decode(errors='replace')
        vs, va, rs, rp = struct.unpack_from('<IIII', d, o+8)
        secs.append((nm, va, vs, rp, rs))
    return d, ib, secs

def off2va(ib, secs, off):
    for nm, va, vs, rp, rs in secs:
        if rp <= off < rp + rs:
            return ib + va + (off - rp)
    return None

def va2off(ib, secs, va):
    rva = va - ib
    for nm, va0, vs, rp, rs in secs:
        if va0 <= rva < va0 + max(vs, rs):
            return rp + (rva - va0)
    return None

def find(d, ib, secs, s):
    b = s.encode() if isinstance(s, str) else s
    res = []
    pos = 0
    while True:
        i = d.find(b, pos)
        if i < 0: break
        res.append((i, off2va(ib, secs, i)))
        pos = i + 1
    return res

if __name__ == '__main__':
    p = sys.argv[1]
    d, ib, secs = load(p)
    print(p, 'ib=%x' % ib)
    for s in sys.argv[2:]:
        for off, va in find(d, ib, secs, s)[:5]:
            print('  %-28r file=%x va=%x' % (s, off, va if va else 0))
            if va:
                # search for little-endian va in .text
                t = [x for x in secs if x[0] == '.text'][0]
                nm, va0, vs, rp, rs = t
                pat = struct.pack('<I', va)
                pos = rp
                hits = []
                while True:
                    j = d.find(pat, pos, rp + rs)
                    if j < 0: break
                    hits.append(ib + va0 + (j - rp))
                    pos = j + 1
                print('     xrefs:', [hex(h) for h in hits[:10]])
