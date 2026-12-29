import struct, sys, os

def probe(path):
    d = open(path, "rb").read()
    def U(fmt, off=0):
        return struct.unpack_from(fmt, d, off)
    length = U("<i", 72)[0]
    numbones, boneindex = U("<ii", 140)
    numseq, seqindex = U("<ii", 164)
    numseqgroups, seqgroupindex = U("<ii", 172)
    numtextures, textureindex, texturedataindex = U("<iii", 180)
    numskinref, numskinfamilies, skinindex = U("<iii", 192)
    numbodyparts, bodypartindex = U("<ii", 204)
    numatt, attachmentindex = U("<ii", 212)
    texs = []
    for i in range(numtextures):
        o = textureindex + i * 80
        tname = d[o:o + 64].split(b"\0")[0].decode("latin1")
        flags, w, h, idx = U("<iiii", o + 64)
        texs.append((tname, w, h, idx))
        print("   tex", i, tname, w, h, "off", idx, "flags", flags)
    for i, t in enumerate(texs):
        end = texs[i + 1][3] if i + 1 < len(texs) else len(d)
        print("      slot bytes:", end - t[3], "pixels:", t[1] * t[2], "extra:", end - t[3] - t[1] * t[2])
    print(os.path.basename(path), "len", len(d), "hdrlen", length, "texdata", texturedataindex, "textureindex", textureindex, "skinindex", skinindex, "bodypartindex", bodypartindex, "seqindex", seqindex, "boneindex", boneindex, "numtex", numtextures)

if __name__ == "__main__":
    base = r"C:\Users\Demid\AppData\Local\Temp\opencode\nyx\cstrike\models"
    for n in sys.argv[1:]:
        print("==", n)
        probe(os.path.join(base, n))
