/* Spielarchiv mit den Textkorrekturen des Hauptprojekts (Nativ/SCHICK.DAT.ndp), wie dsa_platform_archive() in dsa_platform_sdl2.cpp */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "schick_ndp.h"

extern "C" const char *dsa_platform_archive(int stufe)
{
	static const char *gewaehlt = NULL;
	if (gewaehlt) return gewaehlt;
	gewaehlt = "/spiel/SCHICK.DAT";
	if (stufe && !schick_ndp::prepare(gewaehlt, "/SCHICK.DAT.ndp", "/SCHICK_FIX.DAT")) gewaehlt = "/SCHICK_FIX.DAT";
	return gewaehlt;
}
