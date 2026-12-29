"""Engine quirk workaround: hw.dll's module loader locates the export name
table by searching for the section literally named '.rdata' and assumes
export names are in it (MSVC links them into .rdata). GNU ld puts them into
a separate '.edata' section, so we swap the section names:
  .rdata -> .rodata
  .edata -> .rdata

Usage: python rename_sections.py in.dll out.dll
"""
import struct, sys

def patch(src, dst):
    d = bytearray(open(src, 'rb').read())
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    optsize = struct.unpack_from('<H', d, pe + 20)[0]
    secoff = pe + 24 + optsize
    done = 0
    for i in range(nsec):
        o = secoff + i * 40
        name = bytes(d[o:o + 8]).rstrip(b'\0')
        if name == b'.rdata':
            d[o:o + 8] = b'.rodata\0'
            done |= 1
        elif name == b'.edata':
            d[o:o + 8] = b'.rdata\0\0'
            done |= 2
    if done != 3:
        raise SystemExit('sections not found, mask=%d in %s' % (done, src))
    open(dst, 'wb').write(d)
    print('patched', src, '->', dst)

if __name__ == '__main__':
    patch(sys.argv[1], sys.argv[2])
