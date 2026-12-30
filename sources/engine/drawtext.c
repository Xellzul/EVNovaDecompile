/* text centred in a rectangle */
#include "macport.h"
#include "ce.h"

// FUNCTION: EVNOVA 0x004622f0
void DrawCenteredText(const unsigned char *str, short left, short right, short v)
{
    short width;

    width = StringWidth(str);
    CE_SetPen((left + right) / 2 - width / 2, v); /* F12.39 */
    DrawString(str);
}
