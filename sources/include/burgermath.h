/* BurgerLib's FloatAbs, the one definition every engine file uses */
#ifndef BURGERMATH_H
#define BURGERMATH_H

#include <math.h>

#if TARGET_OS_MAC
/* the mac engine calls the out-of-line FloatAbs */
extern float FloatAbs(float Input);
#else
/* Burger.h's own macro */
#define FloatAbs(x) (float)fabs(x)
#endif

#endif
