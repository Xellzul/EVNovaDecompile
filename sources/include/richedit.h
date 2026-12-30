/* what the rich edit control adds to winuser.h; for wingdi.h's RECT win32.h comes first */
#ifndef RICHEDIT_H
#define RICHEDIT_H

#define ES_SAVESEL          0x8000
#define EM_EXLINEFROMCHAR   0x0436
#define EM_FORMATRANGE      0x0439
#define EM_SETBKGNDCOLOR    0x0443
#define EM_SETCHARFORMAT    0x0444
#define EM_SETTARGETDEVICE  0x0448
#define EM_GETTEXTLENGTHEX  0x045f
#define GTL_PRECISE         2
#define SCF_SELECTION       1
#define CFM_BOLD            0x00000001UL
#define CFM_ITALIC          0x00000002UL
#define CFM_UNDERLINE       0x00000004UL
#define CFM_FACE            0x20000000UL
#define CFM_COLOR           0x40000000UL
#define CFM_SIZE            0x80000000UL
#define CFE_UNDERLINE       0x00000004UL

typedef struct CHARFORMATA {
    ULong cbSize;
    ULong dwMask;
    ULong dwEffects;
    int32_t yHeight;
    int32_t yOffset;
    ULong crTextColor;
    unsigned char bCharSet;
    unsigned char bPitchAndFamily;
    char szFaceName[32];
} CHARFORMATA;

typedef struct FORMATRANGE {
    HDC hdc;
    HDC hdcTarget;
    RECT rc;
    RECT rcPage;
    int32_t cpMin;
    int32_t cpMax;
} FORMATRANGE;

typedef struct GETTEXTLENGTHEX {
    ULong flags;
    ULong codepage;
} GETTEXTLENGTHEX;

#endif
