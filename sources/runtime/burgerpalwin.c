// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib PlWin95Code */

#include <string.h>

#include "burgertypes.h"
#include "burgerddraw.h"
#include "burger.h"
#include "win32.h"

#ifdef __cplusplus
extern "C" {
#endif

void (*PaletteChangedProc)(void);                /* 0x00870948 */

#define kLastEntry      255                      /* entries 0 and 255 stay black and white */
#define kRGBSize        3

// FUNCTION: EVNOVA 0x00502080
void PaletteSetPtr(Word Start, Word Count, const Word8 *PalettePtr)
{
    Word8 entries[kPaletteEntries][4];
    HDC memDC;
    HDC hdc;
    Word temp;
    Word8 *entry;
    Word i;

    if (PalettePtr == 0 || Start >= kPaletteEntries)
        return;
    if (Start + Count >= kPaletteEntries + 1)
        Count = kPaletteEntries - Start;
    if (Count == 0)
        return;
    if (Start < 1) {
        temp = 1 - Start;
        if (Count <= temp)
            return;
        Count -= temp;
        Start = 1;
        PalettePtr += temp * kRGBSize;
    }
    if (Start >= kLastEntry)
        return;
    if (Start + Count > kLastEntry)
        Count = kLastEntry - Start;
    if (Count != 0) {
        memcpy(&CurrentPalette[Start * kRGBSize], PalettePtr, Count * kRGBSize);
        if (PaletteChangedProc != 0)
            PaletteChangedProc();
        if (Win95WindowPalettePtr != 0 || BurgerHPalette != 0) {
            i = Count;
            entry = entries[0];
            do {
                entry[0] = PalettePtr[0];
                entry[1] = PalettePtr[1];
                entry[2] = PalettePtr[2];
                PalettePtr += kRGBSize;
                entry[3] = 0;
                entry += 4;
            } while (--i);
            temp = VideoPageLocked;
            if (temp != 0)
                UnlockVideoPage();
            if (Win95WindowPalettePtr != 0 &&
                Win95WindowPalettePtr->vtbl->SetEntries(Win95WindowPalettePtr, 0, Start,
                                                        Count, entries) == DDERR_SURFACELOST) {
                Win95FrontBuffer->vtbl->Restore(Win95FrontBuffer);
                Win95WindowPalettePtr->vtbl->SetEntries(Win95WindowPalettePtr, 0, Start,
                                                        Count, entries);
            }
            if (BurgerHPalette != 0) {
                SetPaletteEntries((HPALETTE)BurgerHPalette, Start, Count, (PALETTEENTRY *)entries);
                hdc = GetDC((HWND)Win95MainWindow);
                if (hdc != 0) {
                    if (BurgerHPalette != 0)
                        SelectPalette(hdc, (HPALETTE)BurgerHPalette, 0);
                    RealizePalette(hdc);
                    if (BurgerHBitMap != 0) {
                        memDC = CreateCompatibleDC(hdc);
                        if (memDC != 0) {
                            i = Count;
                            entry = entries[0];
                            do {
#if NOVA_VER <= 10006
                                Word red = entry[0];
#else
                                Word8 red = entry[0];
#endif
                                entry[0] = entry[2];
                                entry[2] = red;
                                entry += 4;
                            } while (--i);
                            SelectObject(memDC, BurgerHBitMap);
                            SetDIBColorTable(memDC, Start, Count, (struct RGBQUAD *)entries);
                            DeleteDC(memDC);
                        }
                    }
                    ReleaseDC((HWND)Win95MainWindow, hdc);
                }
                if (Win95MainWindow != 0)
                    InvalidateRect((HWND)Win95MainWindow, 0, 0);
            }
            if (temp != 0)
                LockVideoPage();
        }
    }
}

#ifdef __cplusplus
}
#endif
