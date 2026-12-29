import os
base = r'D:\merge\src\cl_dll'

def patch(fn, old, new, count=1):
    p = os.path.join(base, fn)
    d = open(p, 'rb').read()
    o = old.encode('latin1'); n = new.encode('latin1')
    c = d.count(o)
    if c != count:
        print('WARN', fn, 'count', c, 'expected', count)
        return
    open(p, 'wb').write(d.replace(o, n))
    print('ok', fn)

VG = '#ifdef NO_VGUI\r\n#include "vgui_stub.h"\r\n#else\r\n#include "vgui_TeamFortressViewport.h"\r\n#endif'
files = ['ammo.cpp', 'cdll_int.cpp', 'death.cpp', 'hud.cpp', 'hud_redraw.cpp', 'hud_spectator.cpp',
         'input.cpp', 'menu.cpp', 'overview.cpp', 'saytext.cpp', 'text_message.cpp']
for f in files:
    patch(f, '#include "vgui_TeamFortressViewport.h"', VG)
patch('hud.cpp', '#include "vgui_ScorePanel.h"', '#ifndef NO_VGUI\r\n#include "vgui_ScorePanel.h"\r\n#endif')
patch('hud_spectator.cpp', '#include "vgui_SpectatorPanel.h"', '#ifndef NO_VGUI\r\n#include "vgui_SpectatorPanel.h"\r\n#endif')
patch('hud.h', '#include "voice_status.h" // base voice handling class', '#ifdef NO_VGUI\r\n#include "voice_status_stub.h"\r\n#else\r\n#include "voice_status.h" // base voice handling class\r\n#endif')
