// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* the parse tree of a document: finding a tag, reading its attributes */

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#include "atcharset.h"

#define HEX_VALUE(c)        ((c) >= 'a' && (c) <= 'f' ? (c) - 'a' + 10 : \
                             (c) >= 'A' && (c) <= 'F' ? (c) - 'A' + 10 : \
                             (c) >= '0' && (c) <= '9' ? (c) - '0' : 0)

/* past the subtree of `start' when `skip'; elements with a special tag are passed over */
// FUNCTION: EVNOVA 0x0054016a
#line 24
ITElement *_IT_ParseTreeFindNextTag(ITElement *root, ITElement *start, const char *name, unsigned char skip)
{
#ifdef IT_UNICODE
    unsigned short wideName[256];
#endif
    char wanted[256];
    int32_t err;

    err = 0;
    ASSERT(root != 0);

    ASSERT(name != 0 && *name != 0);


    ASSERT_STATE(gIT_Open);
    String2UpperCopySafe(wanted, name, sizeof(wanted));
#ifdef IT_UNICODE
    if (root->wide)
        C2UStringCopySafe(wideName, wanted, sizeof(wideName), -1);
#endif
    if (skip && start != 0)
        start = _IT_ParseTreeFindLastNode(root, start);
    if (start == 0)
        start = root;
    else
        start = PT_ParseTreeGetNext(root, start);
    while (start != 0) {
        if (start->name != 0 && NodeIsTag(start) && !NodeIsSpecial(start)) {
#ifdef IT_UNICODE
            if (root->wide && UnicodeCompare((unsigned short *)start->name, wideName) == 0)
                break;
            if (!root->wide && StringCompare(start->name, wanted) == 0)
#else
            if (StringCompare(start->name, wanted) == 0)
#endif
                break;
        }
        start = PT_ParseTreeGetNext(root, start);
    }
    return start;
}

/* `element' itself counts */
// FUNCTION: EVNOVA 0x0054021f
#line 60
ITElement *_IT_ParseTreeFindParentTag(ITElement *root, ITElement *element, const char *tag)
{
#ifdef IT_UNICODE
    unsigned short wideName[256];
#endif
    char tagName[256];
    int32_t err;
#if NOVA_VER <= 10008
    ITElement *found;
#endif

    err = 0;
#if NOVA_VER <= 10008
    found = 0;
#endif
    ASSERT(root != 0);

    ASSERT(tag != 0 && *tag != 0);


    ASSERT_STATE(gIT_Open);
    String2UpperCopySafe(tagName, tag, sizeof(tagName));
#ifdef IT_UNICODE
    if (root->wide)
        C2UStringCopySafe(wideName, tagName, sizeof(wideName), -1);
#endif
    do {
#line 90
        ASSERT_STATE(NodeIsTag(element) || element->child == 0);


        ASSERT_STATE(!NodeIsTag(element) || element->attributes != 0);
        if (NodeIsTag(element) && !NodeIsSpecial(element) && element->name != 0) {
#ifdef IT_UNICODE
            if (root->wide && UnicodeCompare((unsigned short *)element->name, wideName) == 0)
                break;
            if (!root->wide && StringCompare(element->name, tagName) == 0)
#else
            if (StringCompare(element->name, tagName) == 0)
#endif
                break;
        }
    } while ((element = PT_ParseTreeGetParent(root, element)) != 0);
    return element;
}

/* in document order */
// FUNCTION: EVNOVA 0x005402c4
#line 111
ITElement *_IT_ParseTreeFindLastNode(ITElement *root, ITElement *element)
{
    int32_t err;

    err = 0;
    ASSERT(root != 0);
    ASSERT(element != 0);


    ASSERT_STATE(gIT_Open);
    if (element->child != 0) {
        for (element = element->child; element->next != 0 || element->child != 0;
             element = element->next != 0 ? element->next : element->child) {
#line 129
            ASSERT_STATE(NodeIsTag(element) || element->child == 0);


            ASSERT_STATE(!NodeIsTag(element) || element->attributes != 0);
        }
    }
    return element;
}

/* compares the pointer alone; `e' itself for no text */
// FUNCTION: EVNOVA 0x0054030c
#line 144
ITElement *_IT_ParseTreeFindThisData(ITElement *e, const char *text)
{
    ITElement *found;
    int32_t err;

    err = 0;
    found = 0;
    ASSERT(e != 0);


    ASSERT_STATE(gIT_Open);
    if (text == 0) {
        found = e;
    } else {
        for (; e != 0 && found == 0; e = e->next) {
            if (e->text == text)
                found = e;
            else if (e->child != 0)
                found = _IT_ParseTreeFindThisData(e->child, text);
        }
    }
    return found;
}

/* a text node that has characters */
// FUNCTION: EVNOVA 0x0054034a
#line 167
ITElement *_IT_ParseTreeFindNextData(ITElement *root, ITElement *node)
{
    int32_t err;
#if NOVA_VER > 10008
    ULong len;
#endif

    err = 0;
#if NOVA_VER > 10008
    len = 0;
#endif
    ASSERT(root != 0);


    ASSERT_STATE(gIT_Open);
    while ((node = PT_ParseTreeGetNext(root, node)) != 0) {
        if (node->tag == kTagText && node->text != 0 &&
#ifdef IT_UNICODE
            (len = node->wide ? UnicodeGetCharCount((unsigned short *)node->text)
             : StringGetLength(node->text)) != 0)
#elif NOVA_VER <= 10008
            *node->text != 0)
#else
            (len = StringGetLength(node->text)) != 0)
#endif
            break;
    }
    return node;
}

/* `tag' limits it to elements of that name; `inherit' goes on to the enclosing elements */
// FUNCTION: EVNOVA 0x00540387
#line 188
char *_IT_ParseTreeFindAttribute(ITElement *root, ITElement *element, const char *tag, const char *key,
                   unsigned char inherit)
{
    char *value;
    int32_t err;
#if NOVA_VER <= 10008
    char *found;
#endif
#ifdef IT_UNICODE
    unsigned short wideTag[256];
    unsigned short wideKey[256];
#endif
#if NOVA_VER > 10008
    char tagName[256];
    char keyName[256];
#endif

    err = 0;
#if NOVA_VER <= 10008
    found = 0;
#endif
    value = 0;
    ASSERT(root != 0);
    ASSERT(element != 0);

    ASSERT(tag == 0 || *tag != 0);

    ASSERT(key != 0 && *key != 0);


    ASSERT_STATE(gIT_Open);
#if NOVA_VER > 10008
    if (tag != 0) {
        String2UpperCopySafe(tagName, tag, sizeof(tagName));
#ifdef IT_UNICODE
        if (root->wide)
            C2UStringCopySafe(wideTag, tagName, sizeof(wideTag), -1);
#endif
    }
    StringCopySafe(keyName, key, sizeof(keyName));
#ifdef IT_UNICODE
    if (root->wide)
        C2UStringCopySafe(wideKey, keyName, sizeof(wideKey), -1);
#endif
#endif
    do {
#line 225
        ASSERT_STATE(NodeIsTag(element) || element->child == 0);


        ASSERT_STATE(!NodeIsTag(element) || element->attributes != 0);
        if (NodeIsTag(element) && !NodeIsSpecial(element) && element->name != 0) {
#if NOVA_VER <= 10008
            if (tag == 0 || StringCompare(tag, element->name) == 0)
                value = HashLookup(element->attributes, key, 0);
#elif !defined(IT_UNICODE)
            if (tag == 0 || StringCompare(element->name, tagName) == 0)
                value = HashLookup(element->attributes, keyName, 0);
#else
            if (tag != 0) {
                if (root->wide && UnicodeCompare((unsigned short *)element->name, wideTag) != 0)
                    continue;
                if (!root->wide && StringCompare(element->name, tagName) != 0)
                    continue;
            }
            if (root->wide)
                value = HashLookupUnicode(element->attributes, wideKey, 0);
            else
                value = HashLookup(element->attributes, keyName, 0);
#endif
        }
    } while (inherit && value == 0 && (element = PT_ParseTreeGetParent(root, element)) != 0);
    return value;
}

// FUNCTION: EVNOVA 0x00540482
#line 240
char *_IT_SimpleFindAttribute(ITElement *element, const char *key)
{
#ifdef IT_UNICODE
    unsigned short wideName[256];
#endif
#if NOVA_VER > 10008
    char name[256];
#endif
    int32_t err;
    char *value;

    err = 0;
    value = 0;
    ASSERT(element != 0);

    ASSERT(key != 0 && *key != 0);


    ASSERT_STATE(gIT_Open);
#if NOVA_VER > 10008
    StringCopySafe(name, key, sizeof(name));
#endif
#ifdef IT_UNICODE
    if (element->wide)
        C2UStringCopySafe(wideName, name, sizeof(wideName), -1);
#endif

#line 262
    ASSERT_STATE(NodeIsTag(element));

    ASSERT_STATE(element->attributes != 0);
#if NOVA_VER <= 10008
    value = HashLookup(element->attributes, key, 0);
#else
#ifdef IT_UNICODE
    if (element->wide)
        value = HashLookupUnicode(element->attributes, wideName, 0);
    else
#endif
        value = HashLookup(element->attributes, name, 0);
#endif
    return value;
}

/* up to a comma */
// FUNCTION: EVNOVA 0x005404d9
int32_t _IT_ParseAttributeGetNumber(unsigned char wide, const char *s)
#if NOVA_VER <= 10008
#line 279
{
    int32_t err = 0;
    int32_t result = 0;
    unsigned char negative;
    int32_t value;

    ASSERT(s != 0);


    ASSERT_STATE(gIT_Open);
    value = 0;
    negative = 0;
    while (*s != 0 && *s != ',') {
        if (*s >= '0' && *s <= '9')
            value = value * 10 + (*s - '0');
        else if (*s == '-')
            negative = 1;
        s++;
    }
    result = negative ? -value : value;
    return result;
}
#else
{
    int32_t err = 0;
    int32_t result = 0;
    unsigned char negative;
    int32_t value;
    const char *p;
#ifdef IT_UNICODE
    const unsigned short *wp;
    ULong c;
#endif

    ASSERT(s != 0);

    ASSERT_STATE(gIT_Open);
#ifndef IT_UNICODE
    ASSERT(!wide);
#else
    if (wide) {
        wp = (const unsigned short *)s;
        value = 0;
        negative = 0;
        while (UnicodeAdvancePtr(&wp, &c) && c != ',') {
            if (c >= '0' && c <= '9')
                value = value * 10 + (c - '0');
            else if (value == 0 && c == '-')
                negative = 1;
            else
                break;
        }
    } else {
#endif
    for (p = s, value = 0, negative = 0; *p != 0 && *p != ','; p++) {
        if (*p >= '0' && *p <= '9')
            value = value * 10 + (*p - '0');
        else if (value == 0 && *p == '-')
            negative = 1;
        else
            break;
    }
#ifdef IT_UNICODE
    }
#endif
    result = negative ? -value : value;
    return result;
}
#endif

char *_IT_ParseAttributeSetNumber(char *out, int32_t value)
{
    int32_t err = 0;

    ASSERT(out != 0);
    ASSERT_STATE(gIT_Open);
    StringFormat(out, "%ld", value);
    return out;
}
#ifdef IT_UNICODE
#define kRightW L"RIGHT"
#define kLeftW L"LEFT"
#define kFalseW L"FALSE"
#define kNoneW L"NONE"
#endif

/* 1 RIGHT, -1 LEFT, 0 anything else */
// FUNCTION: EVNOVA 0x00540528
#line 320
int32_t _IT_ParseAttributeGetAlign(unsigned char wide, const char *s)
{
    int32_t align;
#ifdef IT_UNICODE
    unsigned short wideValue[256];
#endif
    char value[256];
    int32_t err;

    err = 0;
    align = 0;
    ASSERT(s != 0);


    ASSERT_STATE(gIT_Open);
#ifdef IT_UNICODE
    if (wide) {
        Unicode2UpperCopySafe(wideValue, (const unsigned short *)s, sizeof(wideValue), -1);
        if (UnicodeCompare(wideValue, kRightW) == 0)
            align = kAlignRight;
        else if (UnicodeCompare(wideValue, kLeftW) == 0)
            align = kAlignLeft;
    } else {
#endif
    String2UpperCopySafe(value, s, sizeof(value));
    if (StringCompare(value, "RIGHT") == 0)
        align = kAlignRight;
    else if (StringCompare(value, "LEFT") == 0)
        align = kAlignLeft;
#ifdef IT_UNICODE
    }
#endif
    return align;
}

char *_IT_ParseAttributeSetAlign(char *out, int32_t align)
{
    int32_t err = 0;

    ASSERT(out != 0);
    ASSERT_STATE(gIT_Open);
    switch (align) {
    case kAlignLeft:
        StringCopy(out, "LEFT");
        break;
    case kAlignRight:
        StringCopy(out, "RIGHT");
        break;
    default:
        StringCopy(out, "CENTER");
        break;
    }
    return out;
}

#if NOVA_VER <= 10008
#line 379
ITColor _IT_ParseAttributeGetColor(unsigned char wide, const char *s)
{
    int32_t err = 0;
    ITColor color = { 0xff, 0xff, 0xff, 0xff };

    ASSERT(s != 0);


    ASSERT_STATE(gIT_Open);
    while (*s == '#')
        s++;
    if (StringGetLength(s) == 6) {
        color.alpha = 0xff;
        color.red = HEX_VALUE(*s);
        s++;
        color.red = color.red << 4 | HEX_VALUE(*s);
        s++;
        color.green = HEX_VALUE(*s);
        s++;
        color.green = color.green << 4 | HEX_VALUE(*s);
        s++;
        color.blue = HEX_VALUE(*s);
        s++;
        color.blue = color.blue << 4 | HEX_VALUE(*s);
    } else if (StringGetLength(s) == 3) {
        color.alpha = 0xff;
        color.red = HEX_VALUE(*s);
        s++;
        color.green = HEX_VALUE(*s);
        s++;
        color.blue = HEX_VALUE(*s);
        color.red |= color.red << 4;
        color.green |= color.green << 4;
        color.blue |= color.blue << 4;
    }
    return color;
}
#else

/* `#rgb' or `#rrggbb' with any number of `#'; anything else is the default, opaque white */
// FUNCTION: EVNOVA 0x0054058a
ITColor _IT_ParseAttributeGetColor(unsigned char wide, const char *s)
{
    int32_t err = 0;
    ITColor color = { 0xff, 0xff, 0xff, 0xff };
    const char *p = s;
    ULong length;
    ULong i;
#ifdef IT_UNICODE
    const unsigned short *wp;
#endif
    ULong c;

    ASSERT(s != 0);

    ASSERT_STATE(gIT_Open);
#ifndef IT_UNICODE
    ASSERT(!wide);
#endif
#ifdef IT_UNICODE
    wp = (const unsigned short *)s;
    if (wide) {
        while (UnicodeAdvancePtr(&wp, &c) && c != '#') /* BUG: a UTF-16 colour needs exactly one # */
            ;
        length = UnicodeGetCharCount(wp);
    } else {
#endif
    while ((c = *p) == '#')
        p++;
    length = StringGetLength(p);
#ifdef IT_UNICODE
    }
#endif
    if (length == 3 || length == 6) {
        color.alpha = 0xff;
        color.red = 0;
        color.green = 0;
        color.blue = 0;
        for (i = 0; i < length; i += 3) {
#ifdef IT_UNICODE
            if (wide)
                UnicodeAdvancePtr(&wp, &c);
            else
#endif
            c = *p++;
            color.red = color.red << 4 | HEX_VALUE(c);
        }
        for (i = 0; i < length; i += 3) {
#ifdef IT_UNICODE
            if (wide)
                UnicodeAdvancePtr(&wp, &c);
            else
#endif
            c = *p++;
            color.green = color.green << 4 | HEX_VALUE(c);
        }
        for (i = 0; i < length; i += 3) {
#ifdef IT_UNICODE
            if (wide)
                UnicodeAdvancePtr(&wp, &c);
            else
#endif
            c = *p++;
            color.blue = color.blue << 4 | HEX_VALUE(c);
        }
        if (length == 3) {
            color.red |= color.red << 4;
            color.green |= color.green << 4;
            color.blue |= color.blue << 4;
        }
    }
    return color;
}
#endif

/* BUG: _IT_ParseAttributeGetColor cannot read the second and the third `#' back */
char *_IT_ParseAttributeSetColor(char *out, const ITColor *color)
{
    int32_t err = 0;

    ASSERT(out != 0);
    ASSERT(color != 0);
    ASSERT_STATE(gIT_Open);
    StringFormat(out, "#%2.2lX#%2.2lX#%2.2lX", color->red, color->green, color->blue);
    return out;
}

char *_IT_ParseAttributeSetRect(char *out, const ITRect *rect)
{
    int32_t err = 0;

    ASSERT(out != 0);
    ASSERT(rect != 0);
    ASSERT_STATE(gIT_Open);
    StringFormat(out, "%ld,%ld,%ld,%ld", rect->left, rect->top, rect->right, rect->bottom);
    return out;
}

#if NOVA_VER <= 10008
#line 465
ITRect _IT_ParseAttributeGetRect(unsigned char wide, char *s)
{
    int32_t err = 0;
    ITRect parsed = {0, 0, 0, 0};
    unsigned char negative;
    int32_t value;

    ASSERT(s != 0);


    ASSERT_STATE(gIT_Open);
    value = 0;
    negative = 0;
    while (*s != 0 && *s != ',') {
        if (*s >= '0' && *s <= '9')
            value = value * 10 + (*s - '0');
        else if (*s == '-')
            negative = 1;
        s++;
    }
    parsed.left = negative ? -value : value;
    value = 0;
    negative = 0;
    s++; /* BUG: a list of fewer than four numbers is read past its end */
    while (*s != 0 && *s != ',') {
        if (*s >= '0' && *s <= '9')
            value = value * 10 + (*s - '0');
        else if (*s == '-')
            negative = 1;
        s++;
    }
    parsed.top = negative ? -value : value;
    value = 0;
    negative = 0;
    s++;
    while (*s != 0 && *s != ',') {
        if (*s >= '0' && *s <= '9')
            value = value * 10 + (*s - '0');
        else if (*s == '-')
            negative = 1;
        s++;
    }
    parsed.right = negative ? -value : value;
    value = 0;
    negative = 0;
    s++;
    while (*s != 0 && *s != ',') {
        if (*s >= '0' && *s <= '9')
            value = value * 10 + (*s - '0');
        else if (*s == '-')
            negative = 1;
        s++;
    }
    parsed.bottom = negative ? -value : value;
    return parsed;
}
#else

/* BUG: a list of fewer than four numbers is read past its end */
// FUNCTION: EVNOVA 0x0054072a
ITRect _IT_ParseAttributeGetRect(unsigned char wide, char *s)
{
    int32_t err = 0;
    char *p = s;
    ITRect parsed = {0, 0, 0, 0};
    unsigned char negative;
    int32_t value;
    int32_t *field = &parsed.left;
    int32_t i;
    char c;
#ifdef IT_UNICODE
    const unsigned short *wp;
    ULong wc;
#endif

    ASSERT(s != 0);

    ASSERT_STATE(gIT_Open);
#ifndef IT_UNICODE
    ASSERT(!wide);
#else
    wp = (const unsigned short *)s;
#endif
    for (i = 0; i < sizeof(parsed) / sizeof(*field); i++) {
#ifdef IT_UNICODE
        if (wide) {
            value = 0;
            negative = 0;
            while (UnicodeAdvancePtr(&wp, &wc) && wc != ',') {
                if (wc >= '0' && wc <= '9')
                    value = value * 10 + (wc - '0');
                else if (value == 0 && wc == '-')
                    negative = 1;
            }
        } else {
#endif
        value = 0;
        negative = 0;
        while ((c = *p++) != 0 && c != ',') {
            if (c >= '0' && c <= '9')
                value = value * 10 + (c - '0');
            else if (value == 0 && c == '-')
                negative = 1;
        }
#ifdef IT_UNICODE
        }
#endif
        *field++ = negative ? -value : value;
    }
    return parsed;
}
#endif

/* anything but FALSE or NONE is true */
// FUNCTION: EVNOVA 0x005407b7
#line 523
unsigned char _IT_ParseAttributeGetFlag(unsigned char wide, const char *s)
{
#ifdef IT_UNICODE
    unsigned short wideValue[256];
#endif
    char value[256];
    int32_t err;
    int32_t result;

    err = 0;
    result = 1;
    ASSERT(s != 0);


    ASSERT_STATE(gIT_Open);
#ifdef IT_UNICODE
    if (wide) {
        Unicode2UpperCopySafe(wideValue, (const unsigned short *)s, sizeof(wideValue), -1);
        if (UnicodeCompare(wideValue, kFalseW) == 0 || UnicodeCompare(wideValue, kNoneW) == 0)
            result = 0;
    } else {
#endif
    String2UpperCopySafe(value, s, sizeof(value));
#if NOVA_VER <= 10008
    if (StringCompare(value, "FALSE") == 0)
        result = 0;
    else if (StringCompare(value, "NONE") == 0)
        result = 0;
#else
    if (StringCompare(value, "FALSE") == 0 || StringCompare(value, "NONE") == 0)
        result = 0;
#endif
#ifdef IT_UNICODE
    }
#endif
    return result;
}

/* each output only when asked for */
// FUNCTION: EVNOVA 0x00540814
#line 548
void _IT_ParseTreeGetFontAttributes(ITElement *root, ITElement *element, char **face, int32_t *size,
                                    int32_t *style, ITColor *color, char **href)
{
#ifdef IT_UNICODE
    static char fontBuffer[256];
    static char urlBuffer[256];
#endif
    char *value;
    int32_t err;

    err = 0;
    value = 0;
    ASSERT(root != 0);
    ASSERT(element != 0);


    ASSERT_STATE(gIT_Open);
    if (face != 0)
        *face = 0;
    if (size != 0)
        *size = 0;
    if (style != 0)
        *style = 0;
    if (href != 0)
        *href = 0;
    if (face != 0) {
#ifdef IT_UNICODE
        value = _IT_ParseTreeFindAttribute(root, element, 0, "FACE", 1);
        if (root->wide && value != 0)
            *face = U2CStringCopySafe(fontBuffer, (const unsigned short *)value, sizeof(fontBuffer), -1);
        else
            *face = value;
#elif NOVA_VER > 10008
        value = _IT_ParseTreeFindAttribute(root, element, 0, "FACE", 1);
        *face = value;
#else
        *face = _IT_ParseTreeFindAttribute(root, element, 0, "FACE", 1);
#endif
    }
    if (size != 0) {
        if ((value = _IT_ParseTreeFindAttribute(root, element, 0, "SIZE", 1)) != 0)
#ifdef IT_UNICODE
            *size = _IT_ParseAttributeGetNumber(root->wide, value);
#else
            *size = _IT_ParseAttributeGetNumber(0, value);
#endif
    }
    if (style != 0) {
        if (_IT_ParseTreeFindParentTag(root, element, "B") != 0
            || _IT_ParseTreeFindParentTag(root, element, "STRONG") != 0)
            *style |= kStyleBold;
        if (_IT_ParseTreeFindParentTag(root, element, "I") != 0
            || _IT_ParseTreeFindParentTag(root, element, "EM") != 0)
            *style |= kStyleItalic;
        if (_IT_ParseTreeFindParentTag(root, element, "U") != 0)
            *style |= kStyleUnderline;
        if (_IT_ParseTreeFindParentTag(root, element, "TT") != 0)
            *style |= kStyleTeletype;
        if (_IT_ParseTreeFindParentTag(root, element, "PRE") != 0)
            *style |= kStylePre;
    }
    if (color != 0) {
        if ((value = _IT_ParseTreeFindAttribute(root, element, 0, "FGCOLOR", 1)) != 0) {
#ifdef IT_UNICODE
            *color = _IT_ParseAttributeGetColor(root->wide, value);
#else
            *color = _IT_ParseAttributeGetColor(0, value);
#endif
            if (style != 0)
                *style |= kStyleColor;
        }
    }
    if (href != 0 || style != 0) {
        if ((value = _IT_ParseTreeFindAttribute(root, element, "A", "HREF", 1)) != 0) {
            if (style != 0)
                *style |= kStyleLink;
            if (href != 0)
#ifdef IT_UNICODE
                if (root->wide)
                    *href = U2CStringCopySafe(urlBuffer, (const unsigned short *)value, sizeof(urlBuffer), -1);
                else
#endif
                *href = value;
        }
    }
}
