#include "macport.h"

// FUNCTION: EVNOVA 0x0047b710
void CenterRect(Rect *rectA, Rect *rectB)
{
    short width = (rectA->right - rectA->left);
    short height = (rectA->bottom - rectA->top);

    rectA->left = rectB->left + (((rectB->right - rectB->left) / 2) - (width / 2));
    rectA->top = rectB->top + (((rectB->bottom - rectB->top) / 2) - (height / 2));
    rectA->right = rectA->left + width;
    rectA->bottom = rectA->top + height;
}
