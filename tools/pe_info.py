import struct, sys

def info(path, base=None):
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    optsize = struct.unpack_from('<H', d, pe + 20)[0]
    secoff = pe + 24 + optsize
    expdir_rva, expdir_size = struct.unpack_from('<II', d, pe + 24 + 96)
    print('==', path, 'size', hex(len(d)), 'pe', hex(pe), 'sections', nsec, 'exportdir rva %x size %x' % (expdir_rva, expdir_size))
    secs = []
    for i in range(nsec):
        o = secoff + i * 40
        name = d[o:o + 8].rstrip(b'\0').decode(errors='replace')
        vs, va, rs, rp = struct.unpack_from('<IIII', d, o + 8)
        secs.append((name, vs, va, rs, rp))
        print('  %-8s vsize=%08x vaddr=%08x rawsize=%08x rawptr=%08x' % (name, vs, va, rs, rp))
    def rva2off(rva):
        for n, vs, va, rs, rp in secs:
            if va <= rva < va + max(vs, rs):
                return rva - va + rp
        return None
    eo = rva2off(expdir_rva)
    (chars, ts, maj, min_, name_rva, base_ord, nfuncs, nnames, aof, aon, aono) = struct.unpack_from('<IIHHIIIIIII', d, eo)
    print('  export dir off %x: base=%d nfuncs=%d nnames=%d aof=%x aon=%x aono=%x' % (eo, base_ord, nfuncs, nnames, aof, aon, aono))
    foff = rva2off(aof); noff = rva2off(aon); ooff = rva2off(aono)
    print('  AddressOfFunctions raw off=%x; first 8 entries:' % foff, [hex(x) for x in struct.unpack_from('<8I', d, foff)])
    print('  AddressOfNames raw off=%x; first 8 names:' % noff)
    for i in range(min(8, nnames)):
        nr = struct.unpack_from('<I', d, noff + 4 * i)[0]
        no = rva2off(nr)
        print('    [%d] %s' % (i, d[no:d.index(b'\0', no)].decode(errors='replace')))
    # simulate engine 0x101e1240/0x101e1180 on raw-mapped file (LOAD_LIBRARY_AS_DATAFILE semantics)
    rd = [s for s in secs if s[0] == '.rdata']
    if rd:
        _, vs, va, rs, rp = rd[0]
        # export dir "raw pointer" = rp + (expdir_rva - va)
        raw_exp = rp + (expdir_rva - va)
        # read [raw_exp+0x20] (AddressOfFunctions RVA) from file bytes
        aof_from_raw = struct.unpack_from('<I', d, raw_exp + 0x20)[0]
        print('  raw_exp off=%x; [raw_exp+0x20]=%x' % (raw_exp, aof_from_raw))
        # then read dword at base + raw_exp + 0x20?? no: 0x101e1180 reads dword at module_base + (raw_exp+0x20)?? Actually from file: byte at raw_exp+0x20
        # eax = aof_rva - rdata.va + rdata.rp ; read dword at file offset eax
        eax = aof_from_raw - va + rp
        print('  eax(off)=%x' % eax)
        if 0 <= eax <= len(d) - 4:
            first = struct.unpack_from('<I', d, eax)[0]
            print('  dword at that off = %x; final = %x' % (first, first - va + rp))
    if base:
        print('  loaded base', hex(base))

if __name__ == '__main__':
    for p in sys.argv[1:]:
        try:
            info(p)
        except Exception as e:
            print('ERR', p, e)
