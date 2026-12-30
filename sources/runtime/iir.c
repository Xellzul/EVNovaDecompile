// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* libvorbis 1.0rc3 lib/iir.c, (C) COPYRIGHT 1994-2001 by the XIPHOPHORUS Company; licence in codec.h.
   BurgerLib's copy (IIR_clear renamed IIRStateDestroy, FastMemSet); altered: comments, the self-test and
   unlinked functions removed */

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "ogg.h"
#include "iir.h"

/* rc3 IIR_clear */
// FUNCTION: EVNOVA 0x0055bd10
void IIRStateDestroy(IIR_state *s){
  if(s){
    _ogg_free(s->coeff_A);
    _ogg_free(s->coeff_B);
    _ogg_free(s->z_A);
    FastMemSet(s,0,sizeof(*s));
  }
}
