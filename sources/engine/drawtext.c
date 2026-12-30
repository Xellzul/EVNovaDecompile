/* text centred in a rectangle */
#include "macport.h"

// FUNCTION: EVNOVA 0x004622f0
void DrawCenteredText(const unsigned char *str, short left, short right, short v)
{
    short width;

    width = StringWidth(str);
    MoveTo((left + right) / 2 - width / 2, v);
    DrawString(str);
}
