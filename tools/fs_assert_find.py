import struct, re

d = open(r'D:\merge\BUILD\filesystem_stdio.dll', 'rb').read()
pe = struct.unpack_from('<I', d, 0x3c)[0]
nsec = struct.unpack_from('<H', d, pe + 6)[0]
optsize = struct.unpack_from('<H', d, pe + 20)[0]
secoff = pe + 24 + optsize
ib = struct.unpack_from('<I', d, pe + 24 + 28)[0]
secs = []
for i in range(nsec):
    o = secoff + i * 40
    nm = d[o:o + 8].rstrip(b'\0').decode(errors='replace')
    vs, va, rs, rp = struct.unpack_from('<IIII', d, o + 8)
    ch = struct.unpack_from('<I', d, o + 36)[0]
    secs.append((nm, vs, va, rs, rp, ch))
    print('sec %-8s va=%08x vs=%08x rp=%08x rs=%08x ch=%08x' % (nm, va, vs, rp, rs, ch))

def off2rva(off):
    for nm, vs, va, rs, rp, ch in secs:
        if rp <= off < rp + rs:
            return off - rp + va
    return None

def rva2off(rva):
    for nm, vs, va, rs, rp, ch in secs:
        if va <= rva < va + max(vs, rs):
            return rva - va + rp
    return None

# UTF-16 string at file offset
s_off = d.find('BaseFileSystem.cpp'.encode('utf-16le'))
# find start of string (back to double null)
st = s_off
while st >= 2 and d[st-2:st] != b'\x00\x00':
    st -= 2
rva = off2rva(st)
va = ib + rva
print('string file off %x rva %x va %x' % (st, rva, va))

# search all 4-byte little-endian occurrences of va in .text
refs = []
t = [s for s in secs if s[0] == '.text'][0]
nm, vs, tva, rs, rp, ch = t
text = d[rp:rp + rs]
for i in range(len(text) - 4):
    v = struct.unpack_from('<I', text, i)[0]
    if v == va:
        refs.append(tva + i)
print('refs to string VA:', [hex(x) for x in refs])
for ref in refs[:20]:
    o = rva2off(ref - 16)
    print('--- around ref %x ---' % ref)
    # print dwords around: look for 1057 (0x421) in the following 80 bytes
    for j in range(-8, 80, 4):
        vv = struct.unpack_from('<I', d, o + 16 + j)[0]
        if vv == 1057 or vv == 0x421:
            print('  line 1057 immediate at', hex(ref + j), 'offset in file', hex(o + 16 + j))
