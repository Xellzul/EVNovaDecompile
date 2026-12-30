/* the parse tree of a document: finding a tag, reading its attributes */

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"

#define HEX_VALUE(c)        ((c) >= 'a' && (c) <= 'f' ? (c) - 'a' + 10 : \
                             (c) >= 'A' && (c) <= 'F' ? (c) - 'A' + 10 : \
                             (c) >= '0' && (c) <= '9' ? (c) - '0' : 0)

/* past the subtree of `start' when `skip'; elements with a special tag are passed over */
// FUNCTION: EVNOVA 0x0054016a
ITElement *_IT_ParseTreeFindNextTag(ITElement *root, ITElement *start, const char *name, unsigned char skip)
{
    char wanted[256];
    int32_t err;

    err = 0;
    ASSERT(root != 0);

    ASSERT(name != 0 && *name != 0);

    ASSERT_STATE(gIT_Open);
    String2UpperCopySafe(wanted, name, sizeof(wanted));
    if (skip && start != 0)
        start = _IT_ParseTreeFindLastNode(root, start);
    if (start == 0)
        start = root;
    else
        start = PT_ParseTreeGetNext(root, start);
    while (start != 0) {
        if (start->name != 0 && NodeIsTag(start) && !NodeIsSpecial(start)) {
            if (StringCompare(start->name, wanted) == 0)
                break;
        }
        start = PT_ParseTreeGetNext(root, start);
    }
    return start;
}

/* `element' itself counts */
// FUNCTION: EVNOVA 0x0054021f
ITElement *_IT_ParseTreeFindParentTag(ITElement *root, ITElement *element, const char *tag)
{
    char tagName[256];
    int32_t err;

    err = 0;
    ASSERT(root != 0);

    ASSERT(tag != 0 && *tag != 0);

    ASSERT_STATE(gIT_Open);
    String2UpperCopySafe(tagName, tag, sizeof(tagName));
    do {
        ASSERT_STATE(NodeIsTag(element) || element->child == 0);

        ASSERT_STATE(!NodeIsTag(element) || element->attributes != 0);
        if (NodeIsTag(element) && !NodeIsSpecial(element) && element->name != 0) {
            if (StringCompare(element->name, tagName) == 0)
                break;
        }
    } while ((element = PT_ParseTreeGetParent(root, element)) != 0);
    return element;
}

/* in document order */
// FUNCTION: EVNOVA 0x005402c4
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
            ASSERT_STATE(NodeIsTag(element) || element->child == 0);

            ASSERT_STATE(!NodeIsTag(element) || element->attributes != 0);
        }
    }
    return element;
}

/* compares the pointer alone; `e' itself for no text */
// FUNCTION: EVNOVA 0x0054030c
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
ITElement *_IT_ParseTreeFindNextData(ITElement *root, ITElement *node)
{
    int32_t err;
    ULong len;

    err = 0;
    len = 0;
    ASSERT(root != 0);

    ASSERT_STATE(gIT_Open);
    while ((node = PT_ParseTreeGetNext(root, node)) != 0) {
        if (node->tag == kTagText && node->text != 0 &&
            (len = StringGetLength(node->text)) != 0)
            break;
    }
    return node;
}

/* `tag' limits it to elements of that name; `inherit' goes on to the enclosing elements */
// FUNCTION: EVNOVA 0x00540387
char *_IT_ParseTreeFindAttribute(ITElement *root, ITElement *element, const char *tag, const char *key,
                   unsigned char inherit)
{
    char *value;
    int32_t err;
    char tagName[256];
    char keyName[256];

    err = 0;
    value = 0;
    ASSERT(root != 0);
    ASSERT(element != 0);

    ASSERT(tag == 0 || *tag != 0);

    ASSERT(key != 0 && *key != 0);

    ASSERT_STATE(gIT_Open);
    if (tag != 0) {
        String2UpperCopySafe(tagName, tag, sizeof(tagName));
    }
    StringCopySafe(keyName, key, sizeof(keyName));
    do {
        ASSERT_STATE(NodeIsTag(element) || element->child == 0);

        ASSERT_STATE(!NodeIsTag(element) || element->attributes != 0);
        if (NodeIsTag(element) && !NodeIsSpecial(element) && element->name != 0) {
            if (tag == 0 || StringCompare(element->name, tagName) == 0)
                value = HashLookup(element->attributes, keyName, 0);
        }
    } while (inherit && value == 0 && (element = PT_ParseTreeGetParent(root, element)) != 0);
    return value;
}

// FUNCTION: EVNOVA 0x00540482
char *_IT_SimpleFindAttribute(ITElement *element, const char *key)
{
    char name[256];
    int32_t err;
    char *value;

    err = 0;
    value = 0;
    ASSERT(element != 0);

    ASSERT(key != 0 && *key != 0);

    ASSERT_STATE(gIT_Open);
    StringCopySafe(name, key, sizeof(name));

    ASSERT_STATE(NodeIsTag(element));

    ASSERT_STATE(element->attributes != 0);
    value = HashLookup(element->attributes, name, 0);
    return value;
}

/* up to a comma */
// FUNCTION: EVNOVA 0x005404d9
int32_t _IT_ParseAttributeGetNumber(unsigned char wide, const char *s)
{
    int32_t err = 0;
    int32_t result = 0;
    unsigned char negative;
    int32_t value;
    const char *p;

    ASSERT(s != 0);

    ASSERT_STATE(gIT_Open);
    ASSERT(!wide);
    for (p = s, value = 0, negative = 0; *p != 0 && *p != ','; p++) {
        if (*p >= '0' && *p <= '9')
            value = value * 10 + (*p - '0');
        else if (value == 0 && *p == '-')
            negative = 1;
        else
            break;
    }
    result = negative ? -value : value;
    return result;
}

char *_IT_ParseAttributeSetNumber(char *out, int32_t value)
{
    int32_t err = 0;

    ASSERT(out != 0);
    ASSERT_STATE(gIT_Open);
    StringFormat(out, "%ld", value);
    return out;
}

/* 1 RIGHT, -1 LEFT, 0 anything else */
// FUNCTION: EVNOVA 0x00540528
int32_t _IT_ParseAttributeGetAlign(unsigned char wide, const char *s)
{
    int32_t align;
    char value[256];
    int32_t err;

    err = 0;
    align = 0;
    ASSERT(s != 0);

    ASSERT_STATE(gIT_Open);
    String2UpperCopySafe(value, s, sizeof(value));
    if (StringCompare(value, "RIGHT") == 0)
        align = kAlignRight;
    else if (StringCompare(value, "LEFT") == 0)
        align = kAlignLeft;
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

/* `#rgb' or `#rrggbb' with any number of `#'; anything else is the default, opaque white */
// FUNCTION: EVNOVA 0x0054058a
ITColor _IT_ParseAttributeGetColor(unsigned char wide, const char *s)
{
    int32_t err = 0;
    ITColor color = { 0xff, 0xff, 0xff, 0xff };
    const char *p = s;
    ULong length;
    ULong i;
    ULong c;

    ASSERT(s != 0);

    ASSERT_STATE(gIT_Open);
    ASSERT(!wide);
    while ((c = *p) == '#')
        p++;
    length = StringGetLength(p);
    if (length == 3 || length == 6) {
        color.alpha = 0xff;
        color.red = 0;
        color.green = 0;
        color.blue = 0;
        for (i = 0; i < length; i += 3) {
            c = *p++;
            color.red = color.red << 4 | HEX_VALUE(c);
        }
        for (i = 0; i < length; i += 3) {
            c = *p++;
            color.green = color.green << 4 | HEX_VALUE(c);
        }
        for (i = 0; i < length; i += 3) {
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

    ASSERT(s != 0);

    ASSERT_STATE(gIT_Open);
    ASSERT(!wide);
    for (i = 0; i < sizeof(parsed) / sizeof(*field); i++) {
        value = 0;
        negative = 0;
        while ((c = *p++) != 0 && c != ',') {
            if (c >= '0' && c <= '9')
                value = value * 10 + (c - '0');
            else if (value == 0 && c == '-')
                negative = 1;
        }
        *field++ = negative ? -value : value;
    }
    return parsed;
}

/* anything but FALSE or NONE is true */
// FUNCTION: EVNOVA 0x005407b7
unsigned char _IT_ParseAttributeGetFlag(unsigned char wide, const char *s)
{
    char value[256];
    int32_t err;
    int32_t result;

    err = 0;
    result = 1;
    ASSERT(s != 0);

    ASSERT_STATE(gIT_Open);
    String2UpperCopySafe(value, s, sizeof(value));
    if (StringCompare(value, "FALSE") == 0 || StringCompare(value, "NONE") == 0)
        result = 0;
    return result;
}

/* each output only when asked for */
// FUNCTION: EVNOVA 0x00540814
void _IT_ParseTreeGetFontAttributes(ITElement *root, ITElement *element, char **face, int32_t *size,
                                    int32_t *style, ITColor *color, char **href)
{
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
        value = _IT_ParseTreeFindAttribute(root, element, 0, "FACE", 1);
        *face = value;
    }
    if (size != 0) {
        if ((value = _IT_ParseTreeFindAttribute(root, element, 0, "SIZE", 1)) != 0)
            *size = _IT_ParseAttributeGetNumber(0, value);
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
            *color = _IT_ParseAttributeGetColor(0, value);
            if (style != 0)
                *style |= kStyleColor;
        }
    }
    if (href != 0 || style != 0) {
        if ((value = _IT_ParseTreeFindAttribute(root, element, "A", "HREF", 1)) != 0) {
            if (style != 0)
                *style |= kStyleLink;
            if (href != 0)
                *href = value;
        }
    }
}
