// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib DbDebugManager: the exit and the debug log */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include "burgertypes.h"
#include "burger.h"

#ifdef __cplusplus
extern "C" {
#endif

#define kFatalExitCode 0x37

#if NOVA_VER <= 10006
#define kJunkDigits 5

static Word JunkCount = 1;
static char SaveName[] = "8:Junk00000";
#endif

char ErrorMsg[512];                              /* 0x0086e420 */
Word BombFlag;                                   /* 0x008701bc */
Word IAmExiting;                                 /* 0x00870d98 */

// FUNCTION: EVNOVA 0x00503df0
void Fatal(const char *FatalMsg, ...)
{
    va_list args;

    if (FatalMsg != 0 && FatalMsg != ErrorMsg) {
        va_start(args, FatalMsg);
        vsprintf(ErrorMsg, FatalMsg, args);
        va_end(args);
    }

    if (IAmExiting == 0) {
        IAmExiting = 1;
        if (FatalMsg != 0)
            DebugXString(ErrorMsg);
        exit(kFatalExitCode);
    }
}

// FUNCTION: EVNOVA 0x00503e80
void NonFatal(const char *fmt, ...)
{
    va_list args;

    if (fmt != 0) {
        va_start(args, fmt);
        vsprintf(ErrorMsg, fmt, args);
        va_end(args);
        if (BombFlag != 0)
            Fatal(ErrorMsg);
    }
}

// FUNCTION: EVNOVA 0x00503ee0
Word SetErrBombFlag(Word Flag)
{
    Word old;

    old = BombFlag;
    BombFlag = Flag;
    return old;
}

// FUNCTION: EVNOVA 0x00503ef0
void DebugXLongWord(Word32 i)
{
    char text[16];

    ToAscii(text, i, 0);
    DebugXString(text);
}

#if NOVA_VER <= 10006
void DebugXDouble(double i)
{
    char text[32];

    sprintf(text, "%f", i);
    DebugXString(text);
}

void DebugXPointer(const void *i)
{
    char text[32];

    sprintf(text, "%p", i);
    DebugXString(text);
}

void SaveJunk(const void *Data, Word32 Length)
{
    Word old;

    old = SetErrBombFlag(0);
    LongWordToAscii2(JunkCount, &SaveName[sizeof(SaveName) - 1 - kJunkDigits], kJunkDigits);
    SaveAFile(SaveName, Data, Length);
    ++JunkCount;
    SetErrBombFlag(old);
}
#endif

#ifdef __cplusplus
}
#endif
