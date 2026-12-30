// COMPILE-WHY: level 4: six of 1.0.10's seven bodies need it
#pragma optimization_level 4
#define SW_FILE "SWBeams.c"
#define SW_LINE1010(n) ((n) - 1)
#include "macport.h"
#include "spriteworld.h"
#include "../include/swutils.h"
#include "../../lib/drawbeam.c"
