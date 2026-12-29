import sys, os, io, contextlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import inspect_mdl

names = ["v_knife", "v_glock18", "v_usp", "v_deagle", "v_mp5", "v_ak47", "v_m4a1", "v_awp", "v_xm1014", "v_m249"]
base = r"C:\Users\Demid\AppData\Local\Temp\opencode\nyx\cstrike\models"
for n in names:
    p = os.path.join(base, n + ".mdl")
    with contextlib.redirect_stdout(io.StringIO()):
        info = inspect_mdl.inspect(p)
    texs = ",".join("%s:%dx%d" % (t[0], t[1], t[2]) for t in info["tex"])
    print("== %s size=%d bones=%d tex=[%s]" % (n, info["size"], info["bones"], texs))
    print("   " + " | ".join("%d:%s(%df,e%d)" % (s[0], s[1], s[8], s[7]) for s in info["seqs"]))
