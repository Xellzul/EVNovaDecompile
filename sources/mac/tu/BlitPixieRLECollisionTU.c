#if NOVA_VER <= 10009
// COMPILE-WHY: level 4: 1.0.9 counts the row loops in CTR, which only level 4 writes
#pragma optimization_level 4
#endif
#include "../../lib/blitpixierlecollision.c"
#include "../../lib/blitpixierlecollisionwithpoint.c"
