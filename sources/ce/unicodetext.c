/* MacRoman text drawn as UTF-16, and the version text on the main menu */

#include <stddef.h>
#include "macport.h"
#include "render.h"
#include "ce.h"

#pragma cplusplus off

#define kCPMacCP            2           /* CP_MACCP: the system's Macintosh code page */
#define kVersionText        "EV Nova Community Edition r5"
#define kVersionGrey        0x8000
#define kVersionLeft        5
#define kVersionRaise       6           /* baseline above the backdrop's bottom edge */
#define kVersionTextSize    9

/* F08: one UTF-16 unit for each MacRoman byte, so the count stays the same */
int CE_MacRomanToWide(const void *text, uint32_t count, char *out, uint32_t outCount)
{
    return MultiByteToWideChar(kCPMacCP, 0, text, count,
                               (unsigned short *)out, outCount);
}

/* F08: count is in characters */
int CE_DrawTextW(HDC hdc, const char *text, int count, struct RECT *r, unsigned int format)
{
    return DrawTextW(hdc, (const unsigned short *)text, count, r, format);
}

/* F28: grey, in the lower left corner of the main menu's backdrop */
void CE_DrawVersion(void)
{
    static const char version[] = kVersionText;

    CurrentGrafPort->foreColor.red = kVersionGrey;
    CurrentGrafPort->foreColor.green = kVersionGrey;
    CurrentGrafPort->foreColor.blue = kVersionGrey;
    CurrentGrafPort->pnLoc.h = kVersionLeft;
    CurrentGrafPort->pnLoc.v = CurrentGrafPort->pix.bounds.bottom - kVersionRaise;
    CurrentGrafPort->txFont = smallTextFont;
    TextSize(kVersionTextSize);
    DrawTextRun(version, sizeof(version) - 1, NULL, 0, 0);
}
