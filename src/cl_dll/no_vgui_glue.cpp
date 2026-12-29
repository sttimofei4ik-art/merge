// Extra glue for the VGUI-less client build (NO_VGUI).
// Replaces pieces that normally live in the excluded vgui_*.cpp files.
#include "cl_dll.h"
#include "Exports.h"

void DLLEXPORT HUD_ChatInputPosition(int* x, int* y)
{
	if (y)
		*y = 0;
}
