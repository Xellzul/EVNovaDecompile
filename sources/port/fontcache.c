// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the port's fonts: each family by its Mac name, with the GDI fonts made for it so far */
#include <stddef.h>

#include "macport.h"
#include "dialogs.h"

#include "burgerplat.h"
#include "burger.h"
#include "win32.h"
#include "cefix.h"

/* a GDI font at one size and style */
typedef struct FontEntry {
    short size;
    short style;
    HFONT hfont;
} FontEntry;

typedef struct FontFamily {
    char name[256];
    LinkedList_t fonts;
} FontFamily;

short systemFont;
short timesFont;
NOVA_STATIC LinkedList_t gFontFamilies;
NOVA_STATIC void *gMacRomanToCP1252;

/* the Windows faces that stand for the Mac's */
typedef struct FontMap {
    const char *macName;
    const char *faceName;
    int charSet;
    int boldWeight;
    int normalWeight;
    int pitchAndFamily;
    char sizeInPoints;
} FontMap;

#define kFontMapCount 7

#define iconv_open libiconv_open /* as GNU iconv.h does */

static FontEntry *MakeFontEntry(FontFamily *family, int size, int style);
static FontFamily *AddFontFamily(const char *name);

// FUNCTION: EVNOVA 0x004bc3e0
void InitFonts(void)
{
    short scratch;

    LinkedListInit(&gFontFamilies);
    GetFNum(PStrLiteral("Chicago"), &systemFont);
    GetFNum(PStrLiteral("Times"), &timesFont);
    GetFNum(PStrLiteral("NewYork"), &scratch);
    GetFNum(PStrLiteral("Geneva"), &scratch);
#ifndef CEFIX /* F08.01 */
    gMacRomanToCP1252 = iconv_open("CP1252", "MacRoman");
#endif
}

FontMap gFontMap[kFontMapCount] = { /* 0x00575d80 */
    { "Times",     "Times New Roman", 0, FW_BOLD, FW_NORMAL, 0, 0 },
    { "Helvetica", "Arial",           0, FW_BOLD, FW_NORMAL, 0, 0 },
    { "Geneva",    "Arial",           0, FW_BOLD, FW_NORMAL, 0, 0 },
    { "Courier",   "Courier New",     0, FW_BOLD, FW_NORMAL, 0, 0 },
    { "Chicago",   "Arial",           0, FW_BOLD, FW_NORMAL, 0, 0 },
    { "Charcoal",  "Arial",           0, FW_BOLD, FW_NORMAL, 0, 0 },
    { "New York",  "Georgia",         0, FW_BOLD, FW_NORMAL, 0, 0 }
};

// FUNCTION: EVNOVA 0x004bc450
static FontEntry *MakeFontEntry(FontFamily *family, int size, int style)
{
    const char *faceName;
    int charSet;
    char sizeInPoints;
    HDC hdc;
    FontEntry *entry;
    int height;
    int italic;
    int weight;
    int pitchAndFamily;
    int i;

    sizeInPoints = 0;
#ifdef CEFIX /* F09.01 */
    for (i = 0; i < kCEFontMapCount; i++) {
#else
    for (i = 0; i < kFontMapCount; i++) {
#endif
        if (stricmp(family->name, gFontMap[i].macName) == 0) {
            if ((style & kFontBold) != 0)
                weight = gFontMap[i].boldWeight;
            else
                weight = gFontMap[i].normalWeight;
            charSet = gFontMap[i].charSet;
            pitchAndFamily = gFontMap[i].pitchAndFamily;
            faceName = gFontMap[i].faceName;
            sizeInPoints = gFontMap[i].sizeInPoints;
            break;
        }
    }
#ifdef CEFIX /* F09.02 */
    if (i == kCEFontMapCount) {
#else
    if (i == kFontMapCount) {
#endif
        if ((style & kFontBold) != 0)
            weight = FW_BOLD;
        else
            weight = FW_NORMAL;
        charSet = 0;
        pitchAndFamily = 0;
        faceName = family->name;
    }
    if (sizeInPoints != 0) {
        hdc = GetDC((HWND)Win95MainWindow);
        height = -MulDiv(size, GetDeviceCaps(hdc, LOGPIXELSY), 72);
        ReleaseDC((HWND)Win95MainWindow, hdc);
    } else {
        height = -size;
    }
    entry = (FontEntry *)AllocAPointerClear(sizeof(FontEntry));
    entry->size = size;
    entry->style = style;
    if ((style & kFontItalic) != 0)
        italic = 1;
    else
        italic = 0;
    entry->hfont = CreateFontA(height, 0, 0, 0, weight, italic, 0, 0, charSet,
                               OUT_TT_PRECIS, 0, 0, pitchAndFamily, faceName);
    LinkedListAddNewEntryEnd(&family->fonts, entry);
    return entry;
}

// FUNCTION: EVNOVA 0x004bc5c0
static FontFamily *AddFontFamily(const char *name)
{
    FontFamily *family;

    family = (FontFamily *)AllocAPointer(sizeof(FontFamily));
    strcpy(family->name, name);
    LinkedListInit(&family->fonts);
    LinkedListAddNewEntryEnd(&gFontFamilies, family);
    return family;
}

// FUNCTION: EVNOVA 0x004bc600
FontEntry *FindFontEntry(FontFamily *family, short size, short style)
{
    LinkedListEntry_t *node;
    FontEntry *entry;

    node = family->fonts.First;
    while (node != NULL) {
        entry = (FontEntry *)node->Data;
        if (entry->size == size && entry->style == style)
            return entry;
        node = node->Next;
    }
    return NULL;
}

// FUNCTION: EVNOVA 0x004bc640
FontFamily *GetFontFamily(short familyID)
{
    LinkedListEntry_t *node;

    node = LinkedListGetEntry(&gFontFamilies, familyID);
    return node ? (FontFamily *)node->Data : NULL;
}

// FUNCTION: EVNOVA 0x004bc670
HFONT GetFont(short familyID, short size, short style)
{
    FontFamily *family;
    FontEntry *entry;

    family = GetFontFamily(familyID);
    if (family == NULL)
        return NULL;
    entry = FindFontEntry(family, size, style);
    if (entry == NULL)
        entry = MakeFontEntry(family, size, style);
    if (entry == NULL)
        return NULL;
    return entry->hfont;
}

// FUNCTION: EVNOVA 0x004bc6e0
void GetFNum(const unsigned char *name, short *familyID)
{
    LinkedListEntry_t *node;
    int index;
    char cname[256];

    index = 0;
    PStr2CStr(cname, name);
    node = gFontFamilies.First;
    while (node != NULL) {
        if (strcmp((char *)node->Data, cname) == 0) {
            *familyID = index;
            return;
        }
        node = node->Next;
        index = index + 1;
    }
    if (AddFontFamily(cname) != NULL)
        *familyID = gFontFamilies.Count - 1;
}
