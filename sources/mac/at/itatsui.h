/* ATSUI for Carbon's text box: what itatsuimac.c, itatsuportmac.c and it__text.c share */
#ifndef ITATSUI_H
#define ITATSUI_H

#include <ATSUnicode.h>
#include <Fonts.h>

/* a line of a broken text; a table of them hangs on a handle */
typedef struct ATSULine {
    UniCharArrayOffset start;
    UniCharArrayOffset end;
    ATSUTextMeasurement ascent;
    ATSUTextMeasurement descent;
    ATSUTextMeasurement offset;
} ATSULine;

extern OSStatus atsuFONDtoFontID(FMFontFamily family, FMFontStyle style, ATSUFontID *font,
                                 FMFontStyle *fontStyle);
extern OSStatus atsuGetOneLayoutControl(ATSUTextLayout layout, ATSUAttributeTag tag, ByteCount size,
                                        ATSUAttributeValuePtr value);
extern OSStatus atsuSetBooleanAttribute(ATSUStyle style, unsigned char value, ATSUAttributeTag tag);
extern OSStatus atsuSetFixedAttribute(ATSUStyle style, Fixed value, ATSUAttributeTag tag);
extern OSStatus atsuSetIntAttribute(ATSUStyle style, UInt32 value, ATSUAttributeTag tag);
extern OSStatus atsuSetQDStyleBits(ATSUStyle style, short face);
extern OSStatus atsuSetColor(ATSUStyle style, RGBColor color);
extern OSStatus atsuSetFixedLayoutControl(ATSUTextLayout layout, Fixed value, ATSUAttributeTag tag);
extern OSStatus atsuSetLayoutOptions(ATSUTextLayout layout, ATSLineLayoutOptions value);
extern OSStatus atsuDrawText(const UniChar *text, UniCharArrayOffset start, UniCharCount length);
extern OSStatus atsuTextWidth(const UniChar *text, UniCharArrayOffset start, UniCharCount length, float *width);
extern OSStatus atsuDrawTextInBoxAndRecordLineInfo(ATSUTextLayout layout, const Rect *box, Handle lines);

#endif
