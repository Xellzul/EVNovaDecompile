/* BurgerLib DbDebugManager: the exit and the debug log */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include "burgertypes.h"
#include "burger.h"

extern "C" {

#define kFatalExitCode 0x37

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

}
