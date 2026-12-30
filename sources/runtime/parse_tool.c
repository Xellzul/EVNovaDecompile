// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* the markup tree: elements linked by next and first child, numbered in document order */

#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#include "ittoolkit.h"
#include "athashtbl.h"

#if NOVA_VER <= 10008
typedef struct ITParser {
    ITElement *root;
    ITElement *open;                /* the elements still open, innermost first */
    void **text;
    struct HashTable *raw;          /* tag names whose content is kept as it is */
    struct HashTable *empty;        /* tag names that take no end tag */
} ITParser;
#else
#if TARGET_OS_MAC && !TARGET_CPU_68K
#pragma options align=mac68k
#endif
typedef struct ITParser {
    ITElement *root;
    ITElement *open;                /* the elements still open, innermost first */
    void **text;
    ULong unk0c; /* stand-in: only the size and the place are known */
    const char *base;
    const char *end;
    struct HashTable *raw;          /* tag names whose content is kept as it is */
    struct HashTable *empty;        /* tag names that take no end tag */
    unsigned char wide;
} ITParser;
#if TARGET_OS_MAC && !TARGET_CPU_68K
#pragma options align=reset
#endif
#endif

typedef struct ITParseError {
    int32_t err; /* unused */
    int32_t unk04; /* stand-in: only stored */
    int32_t unk08; /* stand-in: only stored */
    ULong offset;
    ULong length;
    ULong line;
    ULong lineStart;
    ULong lineLength;
    char file[256];
    char message[256];
} ITParseError;

#define kClassOpener        0x08L   /* `<(', `<[', `<{', `<#' ... open a special tag */
#define kClassPunct         0x10L   /* an attribute with one of these is written in quotes */

/* UTF-16 text takes every character past ASCII as part of a name */
#define IS_SPACE(wide, c)   ((wide) ? ((c) <= 0x7f && (kCharClass[c] & kClassSpace)) \
                                    : (kCharClass[c] & kClassSpace))
#define IS_NAME(wide, c) ((wide) ? ((c) > 0x7f || (kCharClass[c] & kClassName)) \
                                    : (kCharClass[c] & kClassName))
/* an element that a special character opens has that character as its tag */
#define IS_ELEMENT(e)       AsByte((e)->tag > 0)
#define IS_SPECIAL(e)       AsByte((e)->tag > kTagEnd && (e)->tag < 0x7f)
#define IS_SLASH(wide, c)   ((wide) ? (c) == L'/' : (c) == '/')
#define IS_EQUALS(wide, c)  ((wide) ? (c) == L'=' : (c) == '=')
#define IS_QUOTE(wide, c)   ((wide) ? (c) == L'"' || (c) == L'\'' || (c) == L'`' \
                                    : (c) == '"' || (c) == '\'' || (c) == '`')

#if NOVA_VER <= 10008
#define kClassUrl       0x20L
#define kClassHtml      0x40L
#else
#define kClassQuote     0x20L
#define kClassUrl       0x40L
#define kClassHtml      0x80L
#endif
#define kFirstWide      0xff
#define kEscapeSize     256

#if NOVA_VER <= 10008
static unsigned char kCharClass[256] = {
    0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x26, 0x26, 0x70, 0x70, 0x26, 0x70, 0x70,
    0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70,
    0x16, 0x10, 0x10, 0x18, 0x18, 0x20, 0x50, 0x30, 0x18, 0x10, 0x18, 0x18, 0x10, 0x10, 0x10, 0x10,
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x10, 0x10, 0x50, 0x1c, 0x50, 0x18,
    0x18, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x18, 0x10, 0x10, 0x10, 0x01,
    0x10, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x18, 0x10, 0x10, 0x18, 0x70,
    0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70,
    0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70,
    0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70,
    0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70,
    0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70,
    0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70,
    0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70,
    0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70, 0x70
};
static int32_t _PT_ParseTreeLoadTag(ITParser *parser, void **errors, ULong start, ULong end,
                  char opener, unsigned char *raw);
static ULong _PT_ParseFindDelim(ITParser *parser, ULong start, ULong end, char close);
static int32_t _PT_ParseTreeLoadText(ITParser *parser, void **errors, ULong start, ULong end);
static int32_t _PT_ParseTreeLoadEmbed(ITParser *parser, void **errors, ULong start, ULong end);
static int32_t _PT_ParseTreeLoadComment(ITParser *parser, void **errors, ULong start, ULong end);
static void _PT_ParseTreeLoad(ITParser *parser, ITElement *node, void **errors, unsigned char open,
                  unsigned char close);
static int32_t _PT_ParseTreeSave(ITElement *node, unsigned char xml, void **h);
int32_t PT_ParseDecode(void **text, unsigned char escapes);
static int32_t _PT_ParseError(const char *text, void **errors, int32_t code, int32_t unk04, int32_t unk08,
                  ULong offset, ULong length, const char *file, const char *format,
                  const char *argument);
ITElement *PT_ParseTreeInsert(ITElement *root, ITElement *where, unsigned char before, int32_t tag,
                        const char *text, ULong length);
#else
/* 0x0057bef0 */
static unsigned char kCharClass[256] = {
    0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0x46, 0x46, 0xd0, 0xd0, 0x46, 0xd0, 0xd0,
    0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0,
    0x16, 0x10, 0x30, 0x18, 0x18, 0x40, 0x90, 0x70, 0x18, 0x10, 0x18, 0x18, 0x10, 0x10, 0x10, 0x10,
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x10, 0x10, 0x90, 0x1c, 0x90, 0x18,
    0x18, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x18, 0x10, 0x10, 0x10, 0x01,
    0x10, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x18, 0x10, 0x10, 0x18, 0xd0,
    0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0,
    0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0,
    0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0,
    0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0,
    0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0,
    0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0,
    0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0,
    0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0, 0xd0
};
static int32_t _PT_ParseTreeLoadTag(ITParser *parser, void **errors, const char *start, const char *end,
                  char opener, unsigned char *raw);
static const char *_PT_ParseFindDelim(ITParser *parser, const char *start, const char *end, char close);
static unsigned char _PT_ParseSkipSlash(ITParser *parser, const char **cursor, const char *end);
static int32_t _PT_ParseTreeLoadText(ITParser *parser, void **errors, const char *start, const char *end);
static int32_t _PT_ParseTreeLoadEmbed(ITParser *parser, void **errors, const char *start, const char *end);
static int32_t _PT_ParseTreeLoadComment(ITParser *parser, void **errors, const char *start,
                                        const char *end);
static ULong _PT_ParseAdvance(const unsigned char *s, ULong *ch, ULong *code);
static int32_t _PT_ParseHashAppend(struct HashTable *table, const void *key, ULong keyLength,
                                   const char *value, ULong valueLength);

static void _PT_ParseTreeLoad(ITParser *parser, ITElement *node, void **errors, unsigned char open,
                  unsigned char close);
static unsigned char _PT_ParseTreeUnicode(ITElement *node);
static int32_t _PT_ParseTreeSave(ITElement *node, unsigned char xml, unsigned char wide, void **h);
static int32_t _PT_IndirectAppendString(void **h, const void *text, ULong length, unsigned char fromWide,
                                        unsigned char toWide);
int32_t PT_ParseDecode(void **text, unsigned char wide, unsigned char escapes);
static int32_t _PT_ParseError(void **text, void **errors, int32_t code, int32_t unk04, int32_t unk08,
                              ULong offset, ULong length, const char *file, const char *format,
                              const void *argument, unsigned char wide);
#endif
ITElement *PT_ParseTreeCreate(int32_t tag, const char *text, ULong length);
ITElement *PT_ParseTreeCreateUnicode(int32_t tag, const unsigned short *text, ULong count);

static ULong _PT_ParseTreeRenumber(ITElement *e, ULong n);

#if NOVA_VER <= 10008
ITElement *PT_ParseTreeCreate(int32_t tag, const char *text, ULong length)
{
    return PT_ParseTreeInsert(0, 0, 1, tag, text, length);
}

/* NULL when out of memory */
#line 216
ITElement *PT_ParseTreeInsert(ITElement *root, ITElement *where, unsigned char before, int32_t tag,
                        const char *text, ULong length)
{
    int32_t err = 0;
    ITElement *node = 0;

    ASSERT_TEXT(root != 0 || where == 0, kATErrBadParameter, "An empty tree cannot have a parent");

    ASSERT(text != 0 || length == 0);
#line 229
    THROW_IF((node = MemoryAllocate(sizeof(ITElement))) == 0, kATErrNoMemory);
    MemoryClear(node, sizeof(ITElement));
    switch (node->tag = tag) {
    case kTagComment:
#line 238
        ASSERT_TEXT(text != 0 && text[0] == '<' && text[1] == '!' && text[2] == '-' && text[3] == '-' && text[length - 1] == '>',
                    kATErrBadParameter, "Comment tag must include brackets");
#line 243
        THROW_IF((node->text = MemoryAllocate(length + 1)) == 0, kATErrNoMemory);
        MemoryCopy(node->text, text, length);
        node->text[length] = 0;
        break;
    case kTagEmbed:
    case kTagText:
#line 252
        ASSERT_TEXT(!(text != 0 && (text[0] == '<' || text[length - 1] == '>')), kATErrBadParameter,
                    "Text data should not have brackets");
#line 257
        THROW_IF((node->text = MemoryAllocate(length + 1)) == 0, kATErrNoMemory);
        MemoryCopy(node->text, text, length);
        node->text[length] = 0;
        break;
    case 0:
        break;
    case kTagElement:
    case kTagEnd:
#line 269
        ASSERT(text != 0);
#ifdef AT_DEBUG
        {
            ULong i;

            for (i = 0; i < length; i++)
#line 273
                ASSERT_TEXT(kCharClass[(unsigned char)text[i]] & kClassName, kATErrBadParameter, "Invalid character in tag label");
        }


#endif
        THROW_IF((node->name = MemoryAllocate(length + 1)) == 0, kATErrNoMemory);
        MemoryCopy(node->name, text, length);
        node->name[length] = 0;
#line 284
        THROW_IF((node->attributes = HashCreate(0)) == 0, kATErrNoMemory);
        break;
    }
    PT_ParseTreeInsertNode(root, where, node, before);
done:
    if (err != 0 && node != 0) {
        PT_ParseTreeDispose(node);
        node = 0;
    }
    return node;
}
#else
/* UTF-16 when `wide'; NULL when out of memory */
// FUNCTION: EVNOVA 0x0052489d
ITElement *_PT_ParseTreeInsert(ITElement *root, ITElement *where, unsigned char before, int32_t tag,
                        const void *text, ULong length, ULong count, unsigned char wide)
{
    int32_t err;
    ITElement *node;
    ULong size;
    const unsigned short *wtext;
    const char *ctext;

    err = 0;
    wtext = text;
    ctext = text;
    node = 0;
    ASSERT_TEXT(root != 0 || where == 0, kATErrBadParameter, "An empty tree cannot have a parent");
    ASSERT(text != 0 || (length == 0 && count == 0));
    THROW_IF((node = MemoryAllocateClear(sizeof(ITElement))) == 0, kATErrNoMemory);
    node->wide = wide;
    switch (node->tag = tag) {
    case kTagComment:
        if (wide) {
            THROW_IF((node->text = MemoryAllocate(size = length + 2)) == 0, kATErrNoMemory);
            UnicodeCopySafe((unsigned short *)node->text, text, size, -1);
        } else {
            THROW_IF((node->text = MemoryAllocate(size = length + 1)) == 0, kATErrNoMemory);
            StringCopySafe(node->text, text, size);
        }
        break;
    case kTagEmbed:
    case kTagText:
        if (wide) {
            THROW_IF((node->text = MemoryAllocate(size = length + 2)) == 0, kATErrNoMemory);
            UnicodeCopySafe((unsigned short *)node->text, text, size, -1);
        } else {
            THROW_IF((node->text = MemoryAllocate(size = length + 1)) == 0, kATErrNoMemory);
            StringCopySafe(node->text, text, size);
        }
        break;
    case 0:
        break;
    case kTagElement:
    case kTagEnd:
        ASSERT(text != 0);
        if (wide) {
            THROW_IF((node->name = MemoryAllocate(size = length + 2)) == 0, kATErrNoMemory);
            Unicode2UpperCopySafe((unsigned short *)node->name, text, size, -1);
        } else {
            THROW_IF((node->name = MemoryAllocate(size = length + 1)) == 0, kATErrNoMemory);
            String2UpperCopySafe(node->name, text, size);
        }
        THROW_IF((node->attributes = HashCreate((wide ? kKindUTF16 : 0) | kKeyFold)) == 0, kATErrNoMemory);
        break;
    }
    PT_ParseTreeInsertNode(root, where, node, before);
done:
    if (err != 0 && node != 0) {
        PT_ParseTreeDispose(node);
        node = 0;
    }
    return node;
}

// FUNCTION: EVNOVA 0x00524a2b
ITElement *PT_ParseTreeCreate(int32_t tag, const char *text, ULong length)
{
    return _PT_ParseTreeInsert(0, 0, 1, tag, text, length, length, 0);
}

// FUNCTION: EVNOVA 0x00524a4a
ITElement *PT_ParseTreeCreateUnicode(int32_t tag, const unsigned short *text, ULong count)
{
    return _PT_ParseTreeInsert(0, 0, 1, tag, text, UnicodeGetByteCountFromChars(text, count), count, 1);
}

#endif

/* with no `where' beside the root; else as the last of its children, or with `before' as the first */
// FUNCTION: EVNOVA 0x00524a75
ITElement *PT_ParseTreeInsertNode(ITElement *root, ITElement *where, ITElement *node,
                        unsigned char before)
{
    ITElement **link;

    if (root == 0) {
        root = node;
    } else if (where == 0) {
        if (before) {
            node->next = root;
            root = node;
        } else {
            root->next = node; /* BUG: the elements after root are lost */
        }
    } else if (before) {
        for (link = &node->next; *link != 0; link = &(*link)->next)
            ;
        *link = where->child;
        where->child = node;
    } else {
        for (link = &where->child; *link != 0; link = &(*link)->next)
            ;
        *link = node;
    }
    _PT_ParseTreeRenumber(root, 1);
    return node;
}

// FUNCTION: EVNOVA 0x00524ad5
#line 341
ITElement *PT_ParseTreeGetParent(ITElement *root, ITElement *node)
{
    ITElement *e;
    int32_t err;
    ITElement *parent;

    err = 0;
    e = 0;
    ASSERT(root != 0);
    ASSERT(node != 0);
    for (e = root, parent = 0; e != 0 && e != node; ) {
        if (e->next == 0) {
            parent = e;
            e = e->child;
        } else if (e->next->order > node->order) {
            parent = e;
            e = e->child;
        } else {
            e = e->next;
        }
    }

    ASSERT_STATE_TEXT(e != 0, "Unable to find node in tree");
    return e != 0 ? parent : 0;
}

/* in document order */
// FUNCTION: EVNOVA 0x00524b11
#line 372
ITElement *PT_ParseTreeGetNext(ITElement *root, ITElement *node)
{
    ITElement *e;
    int32_t err;

    err = 0;
    e = 0;
    ASSERT(root != 0);
    ASSERT(node != 0);
    for (e = root; e != 0 && e->order != node->order + 1;) {
        if (e->next == 0)
            e = e->child;
        else if (e->next->order > node->order + 1)
            e = e->child;
        else
            e = e->next;
    }
    return e;
}

/* unless `subtree', its children take its place; answers the root */
// FUNCTION: EVNOVA 0x00524b45
#line 398
ITElement *PT_ParseTreeRemove(ITElement *root, ITElement *node, unsigned char dispose,
                        unsigned char subtree)
{
    ITElement *parent;
    ITElement **link;
    int32_t err;

    err = 0;
    ASSERT(root != 0);
    ASSERT(node != 0);
    parent = PT_ParseTreeGetParent(root, node);
    for (link = parent != 0 ? &parent->child : &root; *link != 0 && *link != node; link = &(*link)->next)
        ;
#line 416
    ASSERT_STATE_TEXT(link != 0, "Unable to find node in tree");
    if (*link == node) {
        if (subtree) {
            *link = node->next;
            node->next = 0;
        } else {
            for (*link = node->child; *link != 0; link = &(*link)->next)
                ;
            *link = node->next;
            node->next = 0;
            node->child = 0;
        }
        if (dispose)
            PT_ParseTreeDispose(node);
    }
    _PT_ParseTreeRenumber(root, 1);
    return root;
}

#if NOVA_VER <= 10008
/* the content of a `raw' tag is kept as one node; an empty text gives a lone text node */
#line 445
int32_t PT_ParseTreeLoad(void **text, const char *rawTags, const char *emptyTags, void **errors,
                  ITElement **out)
{
    ULong start;
    ULong pos;
    int32_t err = 0;
    ULong size = 0;
    unsigned char locked = 0;
    unsigned char raw = 0;
    char *base = 0;
    ITElement *node = 0;
    ITParser parser;
    char name[256];

    ASSERT(text != 0);
    ASSERT(out != 0);
#line 465
    ASSERT_STATE(errors == 0 || IndirectGetSize(errors) % sizeof(ITParseError) == 0);
    *out = 0;
    MemoryClear(&parser, sizeof(parser));
    locked = IndirectSetLock(text, 1);
    size = IndirectGetSize(text);
    base = *text;
    parser.text = text;
    parser.raw = 0;
    parser.empty = 0;
    if (rawTags != 0 && *rawTags != 0) {
#line 484
        THROW_IF((parser.raw = HashInitialize(1, rawTags)) == 0, kATErrNoMemory);
    }
    if (emptyTags != 0 && *emptyTags != 0) {
        THROW_IF((parser.empty = HashInitialize(1, emptyTags)) == 0, kATErrNoMemory);
    }
    for (pos = 0; pos < size; pos++) {
        start = ((char *)*text)[pos];
        if (start == 0)
            ((char *)*text)[pos] = ' ';
    }
    for (pos = 0; pos < size; ) {
        pos = _PT_ParseFindDelim(&parser, start = pos, size, '<');
        if (start == 0 && pos != 0) {
#line 501
            THROW_ERR(_PT_ParseTreeLoadText(&parser, errors, start, pos - 1));
        } else if (pos - start > 1)
            THROW_ERR(_PT_ParseTreeLoadText(&parser, errors, start + 1, pos - 1));
        if (pos + 4 < size && base[pos] == '<' && base[pos + 1] == '!' && base[pos + 2] == '-'
            && base[pos + 3] == '-') {
            start = pos;
            for (pos += 3; pos + 1 < size; pos++)
                if (base[pos] == '-' && base[pos + 1] == '-')
                    break;
            for (; pos < size; pos++)
                if (base[pos] == '>')
                    break;
#line 519
            THROW_ERR(_PT_ParseTreeLoadComment(&parser, errors, start, pos));
        } else if (pos + 2 < size && (kCharClass[(unsigned char)base[pos + 1]] & kClassOpener)) {
            pos = _PT_ParseFindDelim(&parser, (start = pos) + 1, size, '>');
#if NOVA_VER <= 10003 /* BUG: the character after the tag, not its opener */
#line 529
            THROW_ERR(_PT_ParseTreeLoadTag(&parser, errors, start, pos, base[pos + 1], &raw));
#else
            THROW_ERR(_PT_ParseTreeLoadTag(&parser, errors, start, pos, base[start + 1], &raw));
#endif
            raw = 0;
        } else if (pos < size) {
            pos = _PT_ParseFindDelim(&parser, (start = pos) + 1, size, '>');
#line 539
            THROW_ERR(_PT_ParseTreeLoadTag(&parser, errors, start, pos, 0, &raw));
        }
        if (raw) {
#line 548
            ASSERT_STATE(IS_ELEMENT(parser.open));
            start = pos;
            while (raw && pos < size) {
                ULong mark;

                pos = _PT_ParseFindDelim(&parser, pos, size, '<');
                mark = pos++;
                while (kCharClass[(unsigned char)base[pos]] & kClassSpace)
                    pos++;
                if (base[pos] == '/') {
                    ULong word;
                    ULong n;

                    pos++;
                    while (kCharClass[(unsigned char)base[pos]] & kClassSpace)
                        pos++;
                    word = pos;
                    while (kCharClass[(unsigned char)base[pos]] & kClassName)
                        pos++;
                    n = MIN(pos - word, sizeof(name) - 1);
                    MemoryCopy(name, base + word, n);
                    name[n] = 0;
                    String2Upper(name);
                    if (StringCompare(parser.open->name, name) == 0) {
                        while (kCharClass[(unsigned char)base[pos]] & kClassSpace)
                            pos++;
                        if (base[pos] == '>') {
                            pos = mark;
                            raw = 0;
                        }
                    }
                }
            }
            raw = 0;
#line 581
            THROW_ERR(_PT_ParseTreeLoadEmbed(&parser, errors, start + 1, pos - 1));
        }
    }
    while (parser.open != 0) {
#line 588
        ASSERT_STATE(IS_ELEMENT(parser.open));

        ASSERT_STATE(!IS_SPECIAL(parser.open));
        node = parser.open;
        parser.open = node->next;
        node->next = 0;
#line 599
        THROW_ERR(_PT_ParseError(base, errors, 0, 1, 1, node->sourceOffset,
                         StringGetLength(node->name), 0,
                         "Unbalanced or badly nested tag <%s>", node->name));
        _PT_ParseTreeLoad(&parser, node, errors, 0, 0);
        node = 0;
    }
    if (parser.root == 0) {
#line 612
        THROW_IF((parser.root = MemoryAllocate(sizeof(ITElement))) == 0, kATErrNoMemory);
        MemoryClear(parser.root, sizeof(ITElement));
        parser.root->tag = kTagText;
#line 618
        THROW_IF((parser.root->text = MemoryAllocate(1)) == 0, kATErrNoMemory);
        *parser.root->text = 0;
    }
    _PT_ParseTreeRenumber(parser.root, 1);
    *out = parser.root;
    parser.root = 0;
done:
    IndirectSetLock(text, locked);
    if (parser.root != 0)
        PT_ParseTreeDispose(parser.root);
    if (parser.open != 0)
        PT_ParseTreeDispose(parser.open);
    if (parser.raw != 0)
        HashDispose(parser.raw);
    if (parser.empty != 0)
        HashDispose(parser.empty);
    return err;
}

#else

/* the content of a `raw' tag is kept as one node; an empty text gives a lone text node */
// FUNCTION: EVNOVA 0x00524bc7
int32_t PT_ParseTreeLoad(void **text, const char *rawTags, const char *emptyTags, void **errors,
                  ITElement **out)
{
    int32_t err;
    const char *base;
    unsigned char converted;
    unsigned char wide;
    const char *q;
    char name[256];
    unsigned short wideName[256];
    const char *p;
    const char *mark;
    const char *pos;
    const char *end;
    ITElement *node;
    ULong last;
    char c;
    unsigned char raw;
    ITParser parser;
    ULong ch;
    const char *cur;
    ULong code;

    err = 0;
    converted = 0;
    raw = 0;
    node = 0;
    ASSERT(text != 0);
    ASSERT(out != 0);
    ASSERT_STATE(errors == 0 || IndirectGetSize(errors) % sizeof(ITParseError) == 0);
    ASSERT_STATE(!IndirectGetLock(text));
    *out = 0;
    MemoryClear(&parser, sizeof(parser));
    parser.text = text;
    parser.raw = 0;
    parser.empty = 0;
    THROW_IF(IndirectIsUnicode(text, 0) && !IndirectIsNormalizedUnicode(text), kATErrBadEncoding);
    wide = parser.wide = IndirectIsUnicode(text, 0);
    if (wide) {
        converted = 1;
        THROW_IF((text = IndirectDuplicate(text)) == 0, kATErrNoMemory);
        THROW_ERR(IndirectRemoveUnicodeTag(text));
    }
    if (wide) {
        if (rawTags != 0 && *rawTags != 0) {
            THROW_IF((parser.raw = HashInitializeUnicode(1,
                                                         C2UStringCopySafe(wideName, rawTags,
                                                                sizeof(wideName), -1))) == 0, kATErrNoMemory);
        }
        if (emptyTags != 0 && *emptyTags != 0) {
            THROW_IF((parser.empty = HashInitializeUnicode(1, C2UStringCopySafe(wideName,
                                                                  emptyTags,
                                                                  sizeof(wideName), -1))) == 0, kATErrNoMemory);
        }
    } else {
        if (rawTags != 0 && *rawTags != 0) {
            THROW_IF((parser.raw = HashInitialize(1, rawTags)) == 0, kATErrNoMemory);
        }
        if (emptyTags != 0 && *emptyTags != 0) {
            THROW_IF((parser.empty = HashInitialize(1, emptyTags)) == 0, kATErrNoMemory);
        }
    }
    if (wide) {
        const unsigned short *next;
        ULong i;
        ULong size;
        const unsigned short *u;
        ULong step;

        next = *text;
        u = *text;
        size = IndirectGetSize(text);
        for (i = 0; i < size; i += step) {
            next = UnicodeAdvance(u = next, &ch);
            step = (const char *)next - (const char *)u;
            if (ch == 0) {
                THROW_ERR(IndirectSpliceData(text, i, step, L" ", 2));
                step = 2;
                next = (const unsigned short *)((char *)*text + i + 2);
            }
        }
    } else {
        char *s;
        ULong j;
        ULong len;

        s = *text;
        len = IndirectGetSize(text);
        for (j = 0; j < len; j++)
            if (s[j] == 0)
                s[j] = ' ';
    }
    IndirectSetLock(text, 1);
    base = parser.base = *text;
    parser.end = parser.base + IndirectGetSize(text);
    end = parser.end;
    wide = parser.wide;
    for (pos = base; pos < end; pos = q) {
        q = _PT_ParseFindDelim(&parser, pos, end, '<');
        if (pos == base && q != pos) {
            THROW_ERR(_PT_ParseTreeLoadText(&parser, errors, pos, q));
        } else if (q - pos != 0)
            THROW_ERR(_PT_ParseTreeLoadText(&parser, errors, pos, q));
        pos = q;
        if (pos == end)
            break;
        if ((wide && end - pos >= UnicodeGetByteCount(L"<!--")
             && UnicodeCompareSafe((const unsigned short *)pos, L"<!--", 4) == 0)
            || (!wide && end - pos >= sizeof("<!--") && StringCompareSafe(pos, "<!--", 4) == 0)) {
            if (wide) {
                cur = pos;
                code = 0;
                cur += UnicodeGetByteCount(L"<!--") / 2 * 2;
                while (cur < end) {
                    last = code;
                    UnicodeAdvancePtr((const unsigned short **)&cur, &code);
                    if (code == '-' && last == '-')
                        break;
                }
                while (cur < end) {
                    UnicodeAdvancePtr((const unsigned short **)&cur, &code);
                    if (code == '>')
                        break;
                }
                /* BUG: q is left past the `>', and the `q += 2' below steps it again */
                q = cur;
            } else {
                p = pos;
                for (p += StringGetLength("<!--"); p < end - 1; p++)
                    if (p[0] == '-' && p[1] == '-')
                        break;
                for (; p < end; p++)
                    if (*p == '>')
                        break;
                q = p;
            }
            THROW_ERR(_PT_ParseTreeLoadComment(&parser, errors, pos, q));
            if (q < end)
                q += wide ? 2 : 1;
        } else {
            c = 0;
            if (wide)
                q = (const char *)UnicodeAdvance((const unsigned short *)pos, 0);
            else
                q = pos + 1;
            q = _PT_ParseFindDelim(&parser, q, end, '>');
            if (q < end) {
                if (wide)
                    c = UnicodePoint2Char8(UnicodeGetCharByIndex((const unsigned short *)pos, 1));
                else
                    c = ((char *)pos)[1];
            }
            if (kCharClass[(unsigned char)c] & kClassOpener) {
                THROW_ERR(_PT_ParseTreeLoadTag(&parser, errors, pos, q, c, &raw));
                raw = 0;
            } else
                THROW_ERR(_PT_ParseTreeLoadTag(&parser, errors, pos, q, 0, &raw));
            if (q < end)
                q += wide ? 2 : 1;
        }
        pos = q;
        if (pos == end)
            break;
        if (raw) {
            ASSERT_STATE(IS_ELEMENT(parser.open));
            while (raw && q < end) {
                /* BUG: one byte past q, not one character: a `<' at q is missed, and a
                   UTF-16 text is read off its character boundary */
                q = _PT_ParseFindDelim(&parser, q + 1, end, '<');
                mark = q;
                if (q == end)
                    break;
                if (wide)
                    UnicodeAdvancePtr((const unsigned short **)&q, 0);
                else
                    q++;
                if (!_PT_ParseSkipSlash(&parser, &q, end))
                    continue;
                if (q == end)
                    break;
                if (wide) {
                    ULong n;

                    n = end - q + 1 <= sizeof(wideName) ? end - q + 1 : sizeof(wideName);
                    Unicode2UpperCopySafe(wideName, (const unsigned short *)q, n,
                                 UnicodeGetCharCount((unsigned short *)parser.open->name));
                    if (UnicodeCompare((unsigned short *)parser.open->name, wideName) != 0)
                        continue;
                    q += n;
                } else {
                    ULong n;

                    n = end - q + 1 <= sizeof(name) ? end - q + 1 : sizeof(name);
                    if (n > StringGetLength(parser.open->name) + 1)
                        n = StringGetLength(parser.open->name) + 1;
                    String2UpperCopySafe(name, q, n);
                    if (StringCompare(parser.open->name, name) != 0)
                        continue;
                    q += n;
                }
                q = mark;
                raw = 0;
            }
            raw = 0;
            THROW_ERR(_PT_ParseTreeLoadEmbed(&parser, errors, pos, q));
        }
    }
    while (parser.open != 0) {
        ASSERT_STATE(IS_ELEMENT(parser.open));
        ASSERT_STATE(!IS_SPECIAL(parser.open));
        node = parser.open;
        parser.open = node->next;
        node->next = 0;
        THROW_ERR(_PT_ParseError(text, errors, 0, 1, 1, node->sourceOffset,
                         NodeIsWide(node) ? UnicodeGetByteCount((unsigned short *)node->name)
                                 : StringGetLength(node->name),
                         0, "Unbalanced or badly nested tag <%s>", node->name, NodeIsWide(node)));
        _PT_ParseTreeLoad(&parser, node, errors, 0, 0);
        node = 0;
    }
    if (parser.root == 0) {
        THROW_IF((parser.root = MemoryAllocateClear(sizeof(ITElement))) == 0, kATErrNoMemory);
        parser.root->tag = kTagText;
        parser.root->wide = wide;
        if (wide) {
            THROW_IF((parser.root->text = (char *)UnicodeDuplicate(L"")) == 0,
                     kATErrNoMemory);
        } else {
            THROW_IF((parser.root->text = StringDuplicate("")) == 0,
                     kATErrNoMemory);
        }
    }
    _PT_ParseTreeRenumber(parser.root, 1);
    *out = parser.root;
    parser.root = 0;
done:
    if (text != 0)
        IndirectSetLock(text, 0);
    if (converted && text != 0)
        IndirectDeallocate(text);
    if (parser.root != 0)
        PT_ParseTreeDispose(parser.root);
    if (parser.open != 0)
        PT_ParseTreeDispose(parser.open);
    if (parser.raw != 0)
        HashDispose(parser.raw);
    if (parser.empty != 0)
        HashDispose(parser.empty);
    return err;
}

#endif

/* a tree as text again */
#line 640
int32_t PT_ParseTreeSave(ITElement *root, unsigned char xml, void ***out)
{
    int32_t err = 0;
    void **h = 0;
#if NOVA_VER > 10008
    unsigned char wide = 0;
#endif

    ASSERT(root != 0);
    ASSERT(out != 0);
    *out = 0;
#if NOVA_VER > 10008
    wide = _PT_ParseTreeUnicode(root);
    if (wide)
        THROW_ERR(IndirectInsertUnicodeTag(*out)); /* BUG: there is no handle yet */
#endif
    THROW_IF((h = IndirectAllocate(0)) == 0, kATErrNoMemory);
#if NOVA_VER <= 10008
    THROW_ERR(_PT_ParseTreeSave(root, xml, h));
#else
    THROW_ERR(_PT_ParseTreeSave(root, xml, wide, h));
#endif
    *out = h;
    h = 0;
done:
    if (h != 0)
        IndirectDeallocate(h);
    return err;
}

/* with everything under them */
// FUNCTION: EVNOVA 0x00525555
#line 677
void PT_ParseTreeDispose(ITElement *e)
{
    ITElement **link;
    int32_t err;
    ITElement *cur;

    err = 0;
    ASSERT(e != 0);
    link = &e;
    while (*link != 0) {
        cur = *link;
        *link = cur->next;
        if (cur->child != 0)
            PT_ParseTreeDispose(cur->child);
        if (cur->name != 0)
            MemoryDeallocate(cur->name);
        switch (cur->tag) {
        case kTagComment:
        case kTagEmbed:
        case kTagText:
            if (cur->text != 0)
                MemoryDeallocate(cur->text);
            break;
        case 0:
            break;
        case kTagElement:
        case kTagEnd:
            if (cur->attributes != 0)
                HashDispose(cur->attributes);
            break;
        }
        MemoryDeallocate(cur);
    }
}

#if NOVA_VER > 10008
/* whether one element of a tree is UTF-16 */
static unsigned char _PT_ParseTreeUnicode(ITElement *node)
{
    int32_t err = 0;

    ASSERT(node != 0);
    for (; node != 0; node = node->next) {
        if (NodeIsWide(node))
            return 1;
        if (node->child != 0 && _PT_ParseTreeUnicode(node->child))
            return 1;
    }
    return 0;
}
#endif

/* answers the next number */
// FUNCTION: EVNOVA 0x005255cd
#line 719
static ULong _PT_ParseTreeRenumber(ITElement *e, ULong n)
{
    int32_t err;

    err = 0;
    ASSERT(e != 0);
    for (; e != 0; e = e->next) {
        e->order = n++;
        if (e->child != 0)
            n = _PT_ParseTreeRenumber(e->child, n);
    }
    return n;
}

#if NOVA_VER <= 10008
/* `opener' is a special tag's second character, which becomes its
   tag; `raw' is set for a tag whose content is plain text */
#line 745
static int32_t _PT_ParseTreeLoadTag(ITParser *parser, void **errors, ULong start, ULong end,
                  char opener, unsigned char *raw)
{
    char *base = *parser->text;
    int32_t err = 0;
    void **value = 0;
    ITElement *node = 0;
    unsigned char empty = 0;
    unsigned char endTag = 0;
    unsigned char pending = 0;
    unsigned char unexpected = 0;
    char closer = 0;
    ULong pos;
    ULong n;
    ULong mark;
    ULong length;
    ULong state;
    ULong ch;
    char name[256];

    ASSERT(parser != 0);
    ASSERT(raw != 0);
    ASSERT(start < end);

    ASSERT(parser->text != 0 && *parser->text != 0);

    ASSERT(end <= IndirectGetSize(parser->text));

    ASSERT(opener == 0 || (kCharClass[(unsigned char)opener] & kClassOpener));
    *raw = 0;
    if (base[start] == '<')
        start++;
    if (base[end] == '>')
        end--;
    if (start > end)
        goto done;
    if (opener != 0) {
        switch (opener) {
        case '(':
            closer = ')';
            break;
        case '[':
            closer = ']';
            break;
        case '{':
            closer = '}';
            break;
        default:
            closer = opener;
            break;
        }
        start++;
        if (closer == base[end])
            end--;
        if (start > end)
            goto done;
    }
    pos = 0;
    length = end - start + 1;
    for (state = 0; pos <= length; pos++) {
        ch = (unsigned char)(pos < length) ? *(base + start + pos) : 0;
        switch (state) {
        case 0: /* before the tag name */
            if (ch == 0 || (kCharClass[(unsigned char)ch] & kClassSpace))
                break;
            if (ch == '/') {
                endTag = 1;
            } else if (kCharClass[(unsigned char)ch] & kClassName) {
                mark = pos;
                state = 1;
            } else if (!unexpected) {
                pending = unexpected = 1;
            }
            break;
        case 1: /* in the tag name */
            if (kCharClass[(unsigned char)ch] & kClassName)
                break;
            name[n = MIN(pos - mark, sizeof(name) - 1)] = 0;
            MemoryCopy(name, base + start + mark, n);
            String2Upper(name);
#line 829
            THROW_IF((node = PT_ParseTreeCreate(kTagEnd, name, StringGetLength(name))) == 0, kATErrNoMemory);
            node->sourceOffset = start;
            if (!unexpected && ch != 0 && ch != '/' && !(kCharClass[(unsigned char)ch] & kClassSpace))
                pending = unexpected = 1;
            name[0] = 0;
            if (ch == '/')
                empty = 1;
            if (endTag)
                pos = length;
            else
                state = 2;
            break;
        case 2: /* between attributes */
            if (ch == 0 || (kCharClass[(unsigned char)ch] & kClassSpace))
                break;
            if (ch == '/') {
                empty = 1;
            } else if (kCharClass[(unsigned char)ch] & kClassName) {
                mark = pos;
                empty = 0;
                state = 3;
            } else if (!unexpected) {
                pending = unexpected = 1;
            }
            break;
        case 3: /* in an attribute name */
            if (kCharClass[(unsigned char)ch] & kClassName)
                break;
            name[n = MIN(pos - mark, sizeof(name) - 1)] = 0;
            MemoryCopy(name, base + start + mark, n);
            String2Upper(name);
            if (!unexpected && ch != 0 && ch != '=' && ch != '/'
                && !(kCharClass[(unsigned char)ch] & kClassSpace))
                pending = unexpected = 1;
            if (ch == '/')
                empty = 1;
            state = ch == '=' ? 5 : 4;
            break;
        case 4: /* after an attribute name */
            if (ch == 0 || (kCharClass[(unsigned char)ch] & kClassSpace))
                break;
            if (ch == '=') {
                state = 5;
            } else if (kCharClass[(unsigned char)ch] & kClassName) {
                err = HashAppendData(node->attributes, name, 0, 0);
                if (err == kATErrDuplicate) {
#line 890
                    THROW_ERR(_PT_ParseError(base, errors, kATErrDuplicate, 1, 1, start, end, 0,
                                     "Ignoring duplicate '%s' parameter in tag", name));
                    err = 0;
                }
                THROW_ERR(err);
                mark = pos;
                name[0] = 0;
                state = 3;
            } else if (!unexpected) {
                pending = unexpected = 1;
            }
            break;
        case 5: /* after `=' */
            if (ch == 0 || (kCharClass[(unsigned char)ch] & kClassSpace))
                break;
            mark = pos;
            empty = 0;
            state = ch == '"' || ch == '\'' || ch == '`' ? 7 : 6;
            break;
        case 6:                         /* in an unquoted value */
        case 7:                         /* in a quoted value */
            if (state == 6 && ch != 0 && ch != '/' && !(kCharClass[(unsigned char)ch] & kClassSpace))
                break;
            if (state == 7 && ch != 0 && ch != *(base + start + mark))
                break;
            if (state == 7)
                mark++;
            if (value == 0) {
#line 936
                THROW_IF((value = IndirectAllocate(0)) == 0, kATErrNoMemory);
            }
#line 937
            THROW_ERR(IndirectSetSize(value, pos - mark));
            MemoryCopy(*value, base + start + mark, pos - mark);
            THROW_ERR(PT_ParseDecode(value, 1));
            IndirectSetLock(value, 1);
            err = HashAppendData(node->attributes, name, *value, IndirectGetSize(value));
            IndirectSetLock(value, 0);
            if (err == kATErrDuplicate) {
#line 951
                THROW_ERR(_PT_ParseError(base, errors, kATErrDuplicate, 1, 1, start, end, 0,
                                 "Ignoring duplicate '%s' parameter in tag", name));
                err = 0;
            }
            THROW_ERR(err);


            THROW_ERR(IndirectSetSize(value, 0));
            name[0] = 0;
            if (ch == '/')
                empty = 1;
            state = 2;
            break;
        }
        if (pending) {
            if (node != 0 && node->name != 0) {
#line 971
                THROW_ERR(_PT_ParseError(*parser->text, errors, 0, 1, 1, start, end - start, 0,
                                 "Unexpected character in <%s> tag", node->name));
            } else


                THROW_ERR(_PT_ParseError(*parser->text, errors, 0, 1, 1, start, end - start, 0,
                                 "Unexpected character in tag", 0));
            pending = 0;
        }
    }
    if (node == 0)
        goto done;
    if (name[0] != 0) {
        err = HashAppendData(node->attributes, name, 0, 0);
        if (err == kATErrDuplicate) {
            /* BUG: the tag's end is passed where its length is meant (here and above) */
#line 991
            THROW_ERR(_PT_ParseError(base, errors, kATErrDuplicate, 1, 1, start, end, 0,
                             "Ignoring duplicate '%s' parameter in tag", name));
            err = 0;
        }
        THROW_ERR(err);
    }
#if NOVA_VER <= 10003
    if (opener != 0 || (parser->empty != 0 && HashLookup(parser->empty, node->name, 0) != 0))
#else
    if (parser->empty != 0 && HashLookup(parser->empty, node->name, 0) != 0)
#endif
        empty = 1;
    if (!empty && !endTag && !unexpected && parser->raw != 0
        && HashLookup(parser->raw, node->name, 0) != 0)
        *raw = 1;
    if (opener != 0)
        node->tag = opener;
    else if (empty)
        node->tag = kTagElement;
    if (empty)
        endTag = 0;
    _PT_ParseTreeLoad(parser, node, errors, !endTag && !empty, endTag);
    node = 0;
done:
    if (node != 0)
        PT_ParseTreeDispose(node);
    if (value != 0)
        IndirectDeallocate(value);
    return err;
}

/* its entities decoded */
#line 1033
static int32_t _PT_ParseTreeLoadText(ITParser *parser, void **errors, ULong start, ULong end)
{
    char *base = *parser->text;
    int32_t err = 0;
    ITElement *node = 0;
    void **text = 0;

    ASSERT(parser != 0);
    ASSERT(start <= end);

    ASSERT(parser->text != 0 && *parser->text != 0);

    ASSERT(end <= IndirectGetSize(parser->text));
#line 1054
    THROW_IF((text = IndirectAllocate(end - start + 1)) == 0, kATErrNoMemory);
    MemoryCopy(*text, base + start, end - start + 1);
    THROW_ERR(PT_ParseDecode(text, 0));
    IndirectSetLock(text, 1);
#line 1062
    THROW_IF((node = PT_ParseTreeCreate(kTagText, *text, IndirectGetSize(text))) == 0, kATErrNoMemory);
#if NOVA_VER > 10003
    node->sourceOffset = start;
#endif
    _PT_ParseTreeLoad(parser, node, errors, 0, 0);
    node = 0;
done:
    if (node != 0)
        PT_ParseTreeDispose(node);
    if (text != 0)
        IndirectDeallocate(text);
    return err;
}

/* the content of a `raw' tag */
#line 1080
static int32_t _PT_ParseTreeLoadEmbed(ITParser *parser, void **errors, ULong start, ULong end)
{
    char *base = *parser->text;
    int32_t err = 0;
    ITElement *node = 0;

    ASSERT(parser != 0);
    ASSERT(start <= end);

    ASSERT(parser->text != 0 && *parser->text != 0);

    ASSERT(end <= IndirectGetSize(parser->text));
#line 1101
    THROW_IF((node = PT_ParseTreeCreate(kTagEmbed, base + start, end - start + 1)) == 0, kATErrNoMemory);
#if NOVA_VER > 10003
    node->sourceOffset = start;
#endif
    _PT_ParseTreeLoad(parser, node, errors, 0, 0);
    node = 0;
done:
    if (node != 0)
        PT_ParseTreeDispose(node);
    return err;
}

#line 1118
static int32_t _PT_ParseTreeLoadComment(ITParser *parser, void **errors, ULong start, ULong end)
{
    char *base = *parser->text;
    int32_t err = 0;
    ITElement *node = 0;

    ASSERT(parser != 0);
    ASSERT(start < end);

    ASSERT(parser->text != 0 && *parser->text != 0);

    ASSERT(end <= IndirectGetSize(parser->text));
#line 1139
    THROW_IF((node = PT_ParseTreeCreate(kTagComment, base + start, end - start + 1)) == 0, kATErrNoMemory);
#if NOVA_VER > 10003
    node->sourceOffset = start;
#endif
    _PT_ParseTreeLoad(parser, node, errors, 0, 0);
    node = 0;
done:
    if (node != 0)
        PT_ParseTreeDispose(node);
    return err;
}

/* an end tag closes its innermost open namesake, and first what
   was opened inside that; a lone one is reported and kept */
#line 1154
static void _PT_ParseTreeLoad(ITParser *parser, ITElement *node, void **errors, unsigned char open,
                  unsigned char close)
{
    int32_t err = 0;
    ITElement *e = 0;
    ITElement *last = 0;

    ASSERT(parser != 0);
    ASSERT(node != 0);
    if (close) {
#line 1173
        ASSERT_STATE(node->tag == kTagEnd);

        ASSERT_STATE(node->name != 0 && *node->name != 0);
        for (e = parser->open; e != 0; e = e->next) {
#line 1181
            ASSERT_STATE(e->tag == kTagEnd);

            ASSERT_STATE(e->name != 0 && *e->name != 0);
            if (StringCompare(node->name, e->name) == 0)
                break;
        }
        if (e != 0) {
            while (StringCompare(parser->open->name, node->name) != 0) {
                e = parser->open;
                parser->open = e->next;
                e->next = 0;
#line 1205
                THROW_ERR(_PT_ParseError(*parser->text, errors, 0, 1, 1, e->sourceOffset,
                                 StringGetLength(e->name), 0,
                                 "Unbalanced or badly nested tag <%s>", e->name));
                _PT_ParseTreeLoad(parser, e, errors, 0, 0);
                e = 0;
            }
            PT_ParseTreeDispose(node);
            node = 0;
            e = parser->open;
            parser->open = e->next;
            e->next = 0;
            _PT_ParseTreeLoad(parser, e, errors, 0, 0);
            e = 0;
        } else {
#line 1237
            THROW_ERR(_PT_ParseError(*parser->text, errors, 0, 1, 1, node->sourceOffset,
                             StringGetLength(node->name), 0,
                             "Unbalanced or badly nested tag </%s>", node->name));
            _PT_ParseTreeLoad(parser, node, errors, 0, 0);
            node = 0;
        }
    } else if (open) {
        node->next = parser->open;
        parser->open = node;
        node = 0;
    } else if (parser->open != 0) {
        for (last = (ITElement *)&parser->open->child; last->next != 0; last = last->next)
            ;
        last->next = node;
        node = 0;
    } else if (parser->root != 0) {
        for (last = parser->root; last->next != 0; last = last->next)
            ;
        last->next = node;
        node = 0;
    } else {
        parser->root = node;
        node = 0;
    }
done:
    ;
}

/* a text with its markup characters escaped, an attribute's as in a URL and in quotes
   where it needs them. Stand-in, with _PT_ParseTreeSave: the later text less UTF-16 */
static int32_t _PT_ParseTreeSaveString(const char *text, unsigned char attribute, void **h)
{
    int32_t err = 0;
    void **copy = 0;
    const void *start = 0;
    char quote = 0;
    ULong length;
    ULong i;

    THROW_IF((copy = IndirectAllocate(0)) == 0, kATErrNoMemory);
    if (attribute) {
        for (i = 0; text[i] != 0; i++)
            if (kCharClass[(unsigned char)text[i]] & kClassPunct) {
                quote = '"';
                break;
            }
        if (quote != 0)
            for (i = 0; text[i] != 0; i++)
                if (text[i] == quote) {
                    quote = '\'';
                    break;
                }
    }
    length = StringGetLength(text);
    THROW_ERR(IndirectSetSize(copy, length));
    MemoryCopy(*copy, text, length);
    THROW_ERR(PT_ParseEncode(copy, attribute, 0));
    IndirectSetLock(copy, 1);
    start = *copy;
    length = IndirectGetSize(copy);
    if (quote != 0) {
        THROW_ERR(IndirectAppendData(h, &quote, 1));
        THROW_ERR(IndirectAppendData(h, start, length));
        THROW_ERR(IndirectAppendData(h, &quote, 1));
    } else
        THROW_ERR(IndirectAppendData(h, start, length));
done:
    if (copy != 0)
        IndirectDeallocate(copy);
    return err;
}

/* the elements from this one on; stand-in, as _PT_ParseTreeSaveString */
static int32_t _PT_ParseTreeSave(ITElement *node, unsigned char xml, void **h)
{
    int32_t err = 0;
    struct HashEntry *a;
    void **copy = 0; /* unused */
    char open, close;

    ASSERT(node != 0);
    ASSERT(h != 0);
    for (; node != 0; node = node->next) {
        open = close = 0;
        switch (node->tag) {
        case kTagComment:
        case kTagEmbed:
            if (node->text != 0)
                THROW_ERR(IndirectAppendData(h, node->text, StringGetLength(node->text)));
            break;
        case kTagText:
            if (node->text != 0)
                THROW_ERR(_PT_ParseTreeSaveString(node->text, 0, h));
            break;
        case 0:
            if (node->child != 0)
                THROW_ERR(_PT_ParseTreeSave(node->child, xml, h));
            break;
        default:
            if (!IS_SPECIAL(node) || (kCharClass[(unsigned char)node->tag] & kClassOpener) == 0) {
                ASSERT_FAIL(kATErrBadState);
                break;
            }
            open = node->tag;
            switch (open) {
            case '(':
                close = ')';
                break;
            case '[':
                close = ']';
                break;
            case '{':
                close = '}';
                break;
            default:
                close = open;
                break;
            }
        case kTagElement:
        case kTagEnd:
            THROW_ERR(IndirectAppendData(h, "<", 1));
            if (open != 0)
                THROW_ERR(IndirectAppendData(h, &open, 1));
            if (node->name != 0)
                THROW_ERR(IndirectAppendData(h, node->name, StringGetLength(node->name)));
            if (node->attributes != 0)
                for (a = node->attributes->first; a != 0; a = a->next) {
                    THROW_ERR(IndirectAppendData(h, " ", 1));
                    THROW_ERR(IndirectAppendData(h, a->key, StringGetLength(a->key)));
                    if (a->valueLen != 0) {
                        THROW_ERR(IndirectAppendData(h, "=", 1));
                        THROW_ERR(_PT_ParseTreeSaveString(a->data, 1, h));
                    }
                }
            if (node->tag == kTagEnd || node->child != 0) {
                if (close != 0)
                    THROW_ERR(IndirectAppendData(h, &close, 1));
                THROW_ERR(IndirectAppendData(h, ">", 1));
                if (node->child != 0)
                    THROW_ERR(_PT_ParseTreeSave(node->child, xml, h));
                THROW_ERR(IndirectAppendData(h, "<", 1));
                if (open != 0)
                    THROW_ERR(IndirectAppendData(h, &open, 1));
                THROW_ERR(IndirectAppendData(h, "/", 1));
                if (node->name != 0)
                    THROW_ERR(IndirectAppendData(h, node->name,
                                                 StringGetLength(node->name)));
            } else if (xml)
                THROW_ERR(IndirectAppendData(h, "/", 1));
            if (close != 0)
                THROW_ERR(IndirectAppendData(h, &close, 1));
            THROW_ERR(IndirectAppendData(h, ">", 1));
            break;
        }
    }
done:
    if (copy != 0)
        IndirectDeallocate(copy);
    return err;
}

/* the first `close' outside quotes, or inside quotes that saw only plain text */
#line 1430
static ULong _PT_ParseFindDelim(ITParser *parser, ULong start, ULong end, char close)
{
    char *base = *parser->text;
    int32_t err = 0;
    char quote;
    unsigned char odd;
#if NOVA_VER > 10003
    ULong q;
    ULong count;
#endif
    char c;

    ASSERT(parser != 0);

    ASSERT(start < end);

    ASSERT(parser->text != 0 && *parser->text != 0);

    ASSERT(end <= IndirectGetSize(parser->text));
    odd = 0;
    quote = 0;
    for (; start < end; start++) {
        c = base[start];
        if (c == quote) {
            quote = 0;
            odd = 0;
            continue;
        }
        switch (c) {
        case '"':
        case '\'':
        case '`':
            if (quote == 0) {
                quote = c;
                odd = 0;
#if NOVA_VER > 10003
                /* its partners up to the end of the line, beyond the tag too */
                for (q = start + 1, count = 0; q < end && base[q] != '\r' && base[q] != '\n'; q++)
                    if (base[q] == c)
                        count++;
                if (count & 1)
                    odd = 1;
#endif
            } else if (quote != 0) {
                odd = 1;
            }
            break;
        case '#': case '$': case '&': case '(': case '*': case '+': case ',': case ';':
        case '=': case '@': case '[': case '{': case '|':
            odd = 1;
            break;
        case '<':
            if (c == close)
                return start;
            if (quote == 0) {
#line 1498
                TRACE_MSG("Unterminated tag");
                return start - 1;
            }
            break;
        case '>':
            if (c == close && quote == 0)
                return start;
            if (c == close && quote != 0 && !odd) {
#line 1512
                TRACE_MSG("Unterminated quote inside tag");
                return start;
            }
            break;
        }
    }
    return start;
}

#line 1527
int32_t PT_ParseEncode(void **h, unsigned char url, unsigned char spaces)
{
    static char hex[] = kHexDigits;
    int32_t err = 0;
    char **s = (char **)h;
    unsigned char digits = 1;
    ULong pos;
    ULong size;
    ULong mask;
    ULong n;
    char text[16];

    ASSERT(h != 0);
    size = IndirectGetSize(h);
    mask = url ? kClassUrl : kClassHtml;
    if (spaces)
        mask |= kClassSpace;
    for (pos = 0; pos < size; pos++) {
        if ((mask & kCharClass[n = (unsigned char)(*s)[pos]]) == 0)
            continue;
        if (url) {
            if (digits && pos + 1 == size && n == '%')
                continue;
            if (n < '0' || n > '9')
                digits = 0;
            text[0] = '%';
            text[1] = hex[(n >> 4) & 0xf];
            text[2] = hex[n & 0xf];
            n = 3;
        } else {
            switch (n) {
            case '&':
                StringCopy(text, "&amp;");
                break;
            case '<':
                StringCopy(text, "&lt;");
                break;
            case '>':
                StringCopy(text, "&gt;");
                break;
            case 160:
                StringCopy(text, "&nbsp;");
                break;
            case 169:
                StringCopy(text, "&copy;");
                break;
            case 174:
                StringCopy(text, "&reg;");
                break;
            default:
#if NOVA_VER <= 10003 /* BUG: an entity starts with `&' */
                text[0] = '%';
#else
                text[0] = '&';
#endif
                text[1] = '#';
                StringAppend(StringFromNumber(text + 2, n), ";");
                break;
            }
            n = StringGetLength(text);
        }
#line 1577
        THROW_ERR(IndirectSetSize(h, size += n - 1));
        MemoryMove(*s + pos + n, *s + pos + 1, size - pos - n);
        MemoryCopy(*s + pos, text, n);
        pos += n - 1;
    }
done:
    return err;
}

/* `&name;' entities, or with `escapes' `%xx' */
#if NOVA_VER <= 10003
#define HEX_LETTER(ch, a)   ((ch) - (a)) /* BUG: `A' counts as 0 */
#else
#define HEX_LETTER(ch, a)   ((ch) - (a) + 10)
#endif

#line 1588
int32_t PT_ParseDecode(void **text, unsigned char escapes)
{
    int32_t err = 0;
    char **s = (char **)text;
    ULong n;
    ULong value;
    ULong pos;
    ULong size;
    char name[16]; /* BUG: up to 19 are written */

    ASSERT(text != 0);
    size = IndirectGetSize(text);
    for (pos = 0; pos + 2 < size; pos++) {
        if (escapes && (*s)[pos] == '%') {
            n = (*s)[pos + 1];
            if (n >= '0' && n <= '9')
                value = (n - '0') << 4;
            else if (n >= 'a' && n <= 'f')
                value = HEX_LETTER(n, 'a') << 4;
            else if (n >= 'A' && n <= 'F')
                value = HEX_LETTER(n, 'A') << 4;
            else
                continue;
            n = (*s)[pos + 2];
            if (n >= '0' && n <= '9')
                value += n - '0';
            else if (n >= 'a' && n <= 'f')
                value += HEX_LETTER(n, 'a');
            else if (n >= 'A' && n <= 'F')
                value += HEX_LETTER(n, 'A');
            else
                continue;
            n = 3;
        } else if (!escapes && (*s)[pos] == '&') {
            n = value = 0;
            for (; pos + n + 1 < size && n < 17 && value != ';'; n++) {
                value = *(*s + pos + n);
                name[n] = value >= 'a' && value <= 'z' ? value - ('a' - 'A') : value;
            }
#if NOVA_VER > 10003
            /* BUG: the name read already ends in its `;': only an entity at the text's end compares */
            name[n++] = ';';
#endif
            name[n] = 0;
            if (name[1] == '#' && n <= 6) {
                name[n - 1] = 0;
                for (value = 2; name[value] >= '0' && name[value] <= '9'; value++)
                    ;
                if (value < n - 1)
                    continue;
                value = StringToNumber(name + 2);
            } else if (StringCompare(name, "&AMP;") == 0) {
                value = '&';
            } else if (StringCompare(name, "&LT;") == 0) {
                value = '<';
            } else if (StringCompare(name, "&GT;") == 0) {
                value = '>';
            } else if (StringCompare(name, "&QUOT;") == 0) {
                value = '"';
            } else if (StringCompare(name, "&NBSP;") == 0) {
                value = 0xa0;
            } else if (StringCompare(name, "&COPY;") == 0) {
                value = 0xa9;
            } else if (StringCompare(name, "&REG;") == 0) {
                value = 0xae;
            } else {
                continue;
            }
        } else {
            continue;
        }
        (*s)[pos] = value != 0 ? value : ' ';
        MemoryMove(*s + pos + 1, *s + pos + n, size - pos - n);
#line 1649
        THROW_ERR(IndirectSetSize(text, size -= n - 1));
    }
done:
    return err;
}

#line 1700
static int32_t _PT_ParseError(const char *text, void **errors, int32_t code, int32_t unk04, int32_t unk08,
                  ULong offset, ULong length, const char *file, const char *format,
                  const char *argument)
{
    int32_t err = 0;
    ITParseError record;
    char message[256] = "";
    char report[256] = "";
    ULong lineStart = -1;
    ULong lineLength = -1;
    ULong line = -1;
    ULong pos;

    if (text != 0 && offset != -1 && length != -1) {
        for (lineStart = offset; lineStart != 0; lineStart--)
            if (text[lineStart] == '\r' || text[lineStart] == '\n')
                break;
        for (lineLength = lineStart; text[lineLength] != 0; lineLength++)
            if (text[lineLength] == '\r' || text[lineLength] == '\n')
                break;
        lineLength -= lineStart;
        for (pos = 0, line = 1; pos <= lineStart; pos++)
            if (text[pos] == '\n' || (text[pos] == '\r' && text[pos + 1] != '\n'))
                line++;
    }
    if (format != 0) {
        StringFormatSafe(message, sizeof(message), format, argument);
        if (line == -1)
            TRACE_MSG(message);
        else
            TRACE_MSG(StringFormatSafe(report, sizeof(report), "%s at line %ld", message, line));
    } else
        TRACE_MSG("Unknown Parse Error");
    if (errors != 0) {
        MemoryClear(&record, sizeof(record));
        record.err = code;
        record.unk04 = unk04;
        record.unk08 = unk08;
        record.offset = offset;
        record.length = length;
        record.lineStart = lineStart;
        record.lineLength = lineLength;
        record.line = line;
        if (file != 0)
            StringCopySafe(record.file, file, sizeof(record.file));
        /* BUG: copies the text parsed, and the message formatted above is dropped */
        if (format != 0)
            StringCopySafe(record.message, text, sizeof(record.message));
#line 1752
        THROW_ERR(IndirectAppendData(errors, &record, sizeof(record)));
    }
done:
    return err;
}
#else

/* `opener' is a special tag's second character, which becomes its
   tag; `raw' is set for a tag whose content is plain text */
// FUNCTION: EVNOVA 0x005255f8
static int32_t _PT_ParseTreeLoadTag(ITParser *parser, void **errors, const char *start, const char *end,
                  char opener, unsigned char *raw)
{
    int32_t err;
    unsigned char wide;
    const char *here;
    const char *p;
    void **value;
    ITElement *node;
    unsigned char empty;
    unsigned char endTag;
    unsigned char pending;
    unsigned char unexpected;
    char closer;
    const char *last;
    const char *name;
    const char *valueStart;
    ULong nameLength;
    ULong valueLength;
    ULong n;
    ULong state;
    ULong quote;
    ULong ch;
    ULong code;

    err = 0;
    wide = parser->wide;
    value = 0;
    node = 0;
    empty = 0;
    endTag = 0;
    pending = 0;
    unexpected = 0;
    closer = 0;
    ASSERT(parser != 0);
    ASSERT(start != 0);
    ASSERT(end != 0);
    ASSERT(parser->text != 0 && *parser->text != 0);
    ASSERT(start >= parser->base);
    ASSERT(end <= parser->end);
    ASSERT(start <= end);
    ASSERT(opener == 0 || (kCharClass[(unsigned char)opener] & kClassOpener));
    ASSERT(raw != 0);
    *raw = 0;
    switch (opener) {
    case '(':
        closer = ')';
        break;
    case '[':
        closer = ']';
        break;
    case '{':
        closer = '}';
        break;
    default:
        closer = opener;
        break;
    }
    if (wide) {
        UnicodeAdvancePtr((const unsigned short **)&start, 0);
        if (start >= end)
            goto done;
        if (opener != 0) {
            UnicodeAdvancePtr((const unsigned short **)&start, 0);
            if (start >= end)
                goto done;
            n = UnicodeGetCharCountFromBytes((const unsigned short *)start, end - start);
            if (n != 0) {
                last = (const char *)UnicodeAdvanceCount((const unsigned short *)start, n - 1);
                UnicodeAdvance((const unsigned short *)last, &code);
                if (UnicodePoint2Char8(code) == closer)
                    end = last;
            }
            if (start >= end)
                goto done;
        }
    } else {
        start++;
        if (start >= end)
            goto done;
        if (opener != 0) {
            start++;
            if (start >= end)
                goto done;
            if (end[-1] == closer)
                end--;
            if (start >= end)
                goto done;
        }
    }
    for (here = p = start, state = 0; here <= end; here = p) {
        if (wide)
            p = (const char *)UnicodeAdvance((const unsigned short *)here, &ch);
        else
            ch = *(const unsigned char *)p++;
        if (here == end)
            ch = 0;
        switch (state) {
        case 0: /* before the tag name */
            if (ch == 0 || IS_SPACE(wide, ch))
                break;
            if (IS_SLASH(wide, ch)) {
                endTag = 1;
            } else if (IS_NAME(wide, ch)) {
                state = 1;
                name = here;
                nameLength = 1;
            } else if (!unexpected) {
                pending = unexpected = 1;
            }
            break;
        case 1: /* in the tag name */
            if (IS_NAME(wide, ch)) {
                nameLength++;
                break;
            }
            if (wide) {
                THROW_IF((node = PT_ParseTreeCreateUnicode(kTagEnd, (const unsigned short *)name, nameLength))
                         == 0,
                    kATErrNoMemory);
            } else {
                THROW_IF((node = PT_ParseTreeCreate(kTagEnd, name, nameLength)) == 0, kATErrNoMemory);
            }
            node->sourceOffset = start - parser->base;
            name = 0;
            if (IS_SLASH(wide, ch))
                empty = 1;
            if (endTag) {
                p = end + 1;
                break;
            }
            state = 2;
            break;
        case 2: /* between attributes */
            if (ch == 0 || IS_SPACE(wide, ch))
                break;
            if (IS_SLASH(wide, ch)) {
                empty = 1;
            } else if (IS_NAME(wide, ch)) {
                empty = 0;
                state = 3;
                name = here;
                nameLength = 1;
            } else if (!unexpected) {
                pending = unexpected = 1;
            }
            break;
        case 3: /* in an attribute name */
            if (IS_NAME(wide, ch)) {
                nameLength++;
                break;
            }
            if (IS_SLASH(wide, ch))
                empty = 1;
            state = IS_EQUALS(wide, ch) ? 5 : 4;
            break;
        case 4: /* after an attribute name */
            if (ch == 0 || IS_SPACE(wide, ch))
                break;
            if (IS_EQUALS(wide, ch)) {
                state = 5;
            } else if (IS_NAME(wide, ch)) {
                err = _PT_ParseHashAppend(node->attributes, name, nameLength, 0, 0);
                if (err == kATErrDuplicate) {
                    THROW_ERR(_PT_ParseError(parser->text, errors, kATErrDuplicate, 1, 1,
                                     start - parser->base, end - start, 0,
                                     "Ignoring duplicate parameter in tag <%s>", node->name,
                                     NodeIsWide(node)));
                    err = 0;
                }
                THROW_ERR(err);
                state = 3;
                name = here;
                nameLength = 1;
            } else if (!unexpected) {
                pending = unexpected = 1;
            }
            break;
        case 5: /* after `=' */
            if (ch == 0 || IS_SPACE(wide, ch))
                break;
            empty = 0;
            if (IS_QUOTE(wide, ch)) {
                state = 7;
                quote = ch;
                valueStart = p;
                valueLength = 0;
            } else {
                state = 6;
                quote = 0;
                valueStart = here;
                valueLength = 1;
            }
            break;
        case 6:                         /* in an unquoted value */
        case 7:                         /* in a quoted value */
            if (state == 6 && ch != 0 && !IS_SLASH(wide, ch) && !IS_SPACE(wide, ch)) {
                valueLength++;
                break;
            }
            if (state == 7 && ch != quote) {
                valueLength++;
                break;
            }
            if (value == 0) {
                THROW_IF((value = IndirectAllocate(0)) == 0, kATErrNoMemory);
            }
            THROW_ERR(IndirectReplaceData(value, valueStart, here - valueStart));
            THROW_ERR(PT_ParseDecode(value, wide, 1));
            IndirectSetLock(value, 1);
            err = _PT_ParseHashAppend(node->attributes, name, nameLength, *value,
                               IndirectGetSize(value));
            IndirectSetLock(value, 0);
            if (err == kATErrDuplicate) {
                THROW_ERR(_PT_ParseError(parser->text, errors, kATErrDuplicate, 1, 1,
                                 start - parser->base, end - start, 0,
                                 "Ignoring duplicate parameter in tag <%s>", node->name,
                                 NodeIsWide(node)));
                err = 0;
            }
            THROW_ERR(err);
            THROW_ERR(IndirectSetSize(value, 0));
            name = 0;
            if (ch == '/')
                empty = 1;
            state = 2;
            break;
        }
        if (pending) {
            THROW_ERR(_PT_ParseError(parser->text, errors, 0, 1, 1, start - parser->base,
                             end - start, 0, "Unexpected character in tag", 0, 0));
            pending = 0;
        }
    }
    if (node == 0)
        goto done;
    if (name != 0) {
        err = _PT_ParseHashAppend(node->attributes, name, nameLength, 0, 0);
        if (err == kATErrDuplicate) {
            THROW_ERR(_PT_ParseError(parser->text, errors, kATErrDuplicate, 1, 1, start - parser->base,
                             end - start, 0, "Ignoring duplicate parameter in tag <%s>",
                             node->name, NodeIsWide(node)));
            err = 0;
        }
        THROW_ERR(err);
    }
    if (wide) {
        if (parser->empty != 0
            && HashLookupUnicode(parser->empty, (unsigned short *)node->name, 0) != 0)
            empty = 1;
        if (!empty && !endTag && !unexpected && parser->raw != 0
            && HashLookupUnicode(parser->raw, (unsigned short *)node->name, 0) != 0)
            *raw = 1;
    } else {
        if (parser->empty != 0 && HashLookup(parser->empty, node->name, 0) != 0)
            empty = 1;
        if (!empty && !endTag && !unexpected && parser->raw != 0
            && HashLookup(parser->raw, node->name, 0) != 0)
            *raw = 1;
    }
    if (opener != 0)
        node->tag = opener;
    else if (empty)
        node->tag = kTagElement;
    if (empty)
        endTag = 0;
    _PT_ParseTreeLoad(parser, node, errors, !endTag && !empty, endTag);
    node = 0;
done:
    if (node != 0)
        PT_ParseTreeDispose(node);
    if (value != 0)
        IndirectDeallocate(value);
    return err;
}

/* its entities decoded */
// FUNCTION: EVNOVA 0x00526076
static int32_t _PT_ParseTreeLoadText(ITParser *parser, void **errors, const char *start, const char *end)
{
    int32_t err;
    ITElement *node;
    void **text;
    ULong count;

    err = 0;
    node = 0;
    text = 0;
    ASSERT(parser != 0);
    ASSERT(start != 0);
    ASSERT(end != 0);
    ASSERT(parser->text != 0 && *parser->text != 0);
    ASSERT(start >= parser->base);
    ASSERT(end <= parser->end);
    ASSERT(start <= end);
    THROW_IF((text = IndirectInitialize(start, end - start)) == 0, kATErrNoMemory);
    THROW_ERR(PT_ParseDecode(text, parser->wide, 0));
    IndirectSetLock(text, 1);
    if (parser->wide) {
        count = UnicodeGetCharCountFromBytes(*text, IndirectGetSize(text));
        THROW_IF((node = PT_ParseTreeCreateUnicode(kTagText, *text, count)) == 0, kATErrNoMemory);
    } else {
        THROW_IF((node = PT_ParseTreeCreate(kTagText, *text, IndirectGetSize(text))) == 0, kATErrNoMemory);
    }
    node->sourceOffset = start - parser->base;
    _PT_ParseTreeLoad(parser, node, errors, 0, 0);
    node = 0;
done:
    if (node != 0)
        PT_ParseTreeDispose(node);
    if (text != 0)
        IndirectDeallocate(text);
    return err;
}

/* the content of a `raw' tag */
// FUNCTION: EVNOVA 0x0052614f
static int32_t _PT_ParseTreeLoadEmbed(ITParser *parser, void **errors, const char *start, const char *end)
{
    int32_t err;
    ITElement *node;
    ULong count;

    err = 0;
    node = 0;
    ASSERT(parser != 0);
    ASSERT(start != 0);
    ASSERT(end != 0);
    ASSERT(parser->text != 0 && *parser->text != 0);
    ASSERT(start >= parser->base);
    ASSERT(end <= parser->end);
    ASSERT(start <= end);
    if (parser->wide) {
        count = UnicodeGetCharCountFromBytes((const unsigned short *)start, end - start);
        THROW_IF((node = PT_ParseTreeCreateUnicode(kTagEmbed, (const unsigned short *)start, count)) == 0, kATErrNoMemory);
    } else {
        THROW_IF((node = PT_ParseTreeCreate(kTagEmbed, start, end - start)) == 0, kATErrNoMemory);
    }
    node->sourceOffset = start - parser->base;
    _PT_ParseTreeLoad(parser, node, errors, 0, 0);
    node = 0;
done:
    if (node != 0)
        PT_ParseTreeDispose(node);
    return err;
}

// FUNCTION: EVNOVA 0x005261cd
static int32_t _PT_ParseTreeLoadComment(ITParser *parser, void **errors, const char *start,
                                        const char *end)
{
    int32_t err;
    ITElement *node;
    ULong count;

    err = 0;
    node = 0;
    ASSERT(parser != 0);
    ASSERT(start != 0);
    ASSERT(end != 0);
    ASSERT(parser->text != 0 && *parser->text != 0);
    ASSERT(start >= parser->base);
    ASSERT(end <= parser->end);
    ASSERT(start <= end);
    if (parser->wide) {
        count = UnicodeGetCharCountFromBytes((const unsigned short *)start, end - start);
        THROW_IF((node = PT_ParseTreeCreateUnicode(kTagComment, (const unsigned short *)start, count)) == 0, kATErrNoMemory);
    } else {
        THROW_IF((node = PT_ParseTreeCreate(kTagComment, start, end - start)) == 0, kATErrNoMemory);
    }
    node->sourceOffset = start - parser->base;
    _PT_ParseTreeLoad(parser, node, errors, 0, 0);
    node = 0;
done:
    if (node != 0)
        PT_ParseTreeDispose(node);
    return err;
}

/* an end tag closes its innermost open namesake, and first what
   was opened inside that; a lone one is reported and kept */
// FUNCTION: EVNOVA 0x0052624b
static void _PT_ParseTreeLoad(ITParser *parser, ITElement *node, void **errors, unsigned char open,
                  unsigned char close)
{
    int32_t err;
    ITElement *e;
    ITElement *last;

    err = 0;
    e = 0;
    last = 0;
    ASSERT(parser != 0);
    ASSERT(node != 0);
    if (close) {
        ASSERT_STATE(node->tag >= kTagEnd);
        ASSERT_STATE(node->name != 0);
        if (NodeIsWide(node))
            ASSERT_STATE(node->name != 0 && UnicodeGetCharCount((unsigned short *)node->name) != 0);
        else
            ASSERT_STATE(node->name != 0 && StringGetLength(node->name) != 0);
        for (e = parser->open; e != 0; e = e->next) {
            ASSERT_STATE(e->tag >= kTagEnd);
            if (NodeIsWide(e))
                ASSERT_STATE(e->name != 0 && UnicodeGetCharCount((unsigned short *)e->name) != 0);
            else
                ASSERT_STATE(e->name != 0 && StringGetLength(e->name) != 0);
            if (NodeIsWide(node)) {
                if (UnicodeCompare((unsigned short *)node->name, (unsigned short *)e->name) == 0)
                    break;
            } else if (StringCompare(node->name, e->name) == 0) {
                break;
            }
        }
        if (e != 0) {
            while (NodeIsWide(node) ? UnicodeCompare((unsigned short *)parser->open->name,
                                             (unsigned short *)node->name)
                              : StringCompare(parser->open->name, node->name)) {
                e = parser->open;
                parser->open = e->next;
                e->next = 0;
                THROW_ERR(_PT_ParseError(parser->text, errors, 0, 1, 1, e->sourceOffset,
                                      NodeIsWide(e) ? UnicodeGetByteCount((unsigned short *)e->name)
                                              : StringGetLength(e->name),
                                      0, "Unbalanced or badly nested tag <%s>", e->name, NodeIsWide(e)));
                _PT_ParseTreeLoad(parser, e, errors, 0, 0);
                e = 0;
            }
            PT_ParseTreeDispose(node);
            node = 0;
            e = parser->open;
            parser->open = e->next;
            e->next = 0;
            _PT_ParseTreeLoad(parser, e, errors, 0, 0);
            e = 0;
        } else {
            THROW_ERR(_PT_ParseError(parser->text, errors, 0, 1, 1, node->sourceOffset,
                                  NodeIsWide(node) ? UnicodeGetByteCount((unsigned short *)node->name)
                                             : StringGetLength(node->name),
                                  0, "Unbalanced or badly nested tag </%s>", node->name, NodeIsWide(node)));
            _PT_ParseTreeLoad(parser, node, errors, 0, 0);
            node = 0;
        }
    } else if (open) {
        node->next = parser->open;
        parser->open = node;
        node = 0;
    } else if (parser->open != 0) {
        for (last = (ITElement *)&parser->open->child; last->next != 0; last = last->next)
            ;
        last->next = node;
        node = 0;
    } else if (parser->root != 0) {
        for (last = parser->root; last->next != 0; last = last->next)
            ;
        last->next = node;
        node = 0;
    } else {
        parser->root = node;
        node = 0;
    }
done:
    ;
}


/* a text with its markup characters escaped, an attribute's as in a URL and in quotes where it needs
   them */
static int32_t _PT_ParseTreeSaveString(ITElement *node, const void *text, unsigned char attribute,
                                       unsigned char wide, void **h)
{
    int32_t err = 0;
    void **copy = 0;
    const void *start = 0;
    void *converted = 0;
    char quote = 0;
    ULong length;

    THROW_IF((copy = IndirectAllocate(0)) == 0, kATErrNoMemory);
    if (NodeIsWide(node)) {
        if (attribute) {
            const unsigned short *p;
            ULong code;

            for (p = text; UnicodeAdvancePtr(&p, &code);)
                if (code >= kAsciiMax
                    || kCharClass[(unsigned char)UnicodePoint2Char8(code)] & kClassPunct) {
                    quote = '"';
                    break;
                }
            if (quote != 0)
                for (p = text; UnicodeAdvancePtr(&p, &code);)
                    if (quote == UnicodePoint2Char8(code)) {
                        quote = '\'';
                        break;
                    }
            if (quote != 0)
                for (p = text; UnicodeAdvancePtr(&p, &code);)
                    if (quote == UnicodePoint2Char8(code)) {
                        quote = -1;
                        break;
                    }
        }
        length = UnicodeGetByteCount(text);
        THROW_ERR(IndirectSetSize(copy, length));
        MemoryCopy(*copy, text, length);
        THROW_ERR(PT_ParseEncode(copy, 1, attribute, 0, quote == -1));
        if (!wide) {
            THROW_ERR(IndirectAppendData(copy, L"", 1)); /* BUG: half a character */
            IndirectSetLock(copy, 1);
            length = UnicodeGetCharCount(*copy);
            THROW_IF((converted = MemoryAllocate(length + 1)) == 0, kATErrNoMemory);
            start = U2CStringCopySafe(converted, *copy, 1, -1); /* BUG: room for the final 0 alone */
        } else {
            IndirectSetLock(copy, 1);
            start = *copy;
            length = IndirectGetSize(copy);
        }
    } else {
        const char *s = text;
        ULong i;

        if (attribute) {
            for (i = 0; s[i] != 0; i++)
                if (kCharClass[(unsigned char)s[i]] & kClassPunct) {
                    quote = '"';
                    break;
                }
            if (quote != 0)
                for (i = 0; s[i] != 0; i++)
                    if (s[i] == quote) {
                        quote = '\'';
                        break;
                    }
            if (quote != 0)
                for (i = 0; s[i] != 0; i++)
                    if (s[i] == quote) {
                        quote = -1;
                        break;
                    }
        }
        length = StringGetLength(text);
        THROW_ERR(IndirectSetSize(copy, length));
        MemoryCopy(*copy, text, length);
        THROW_ERR(PT_ParseEncode(copy, 0, attribute, 0, quote == -1));
        if (wide) {
            THROW_ERR(IndirectAppendData(copy, "", 1));
            IndirectSetLock(copy, 1);
            length = C2UStringByteCount(*copy);
            THROW_IF((converted = MemoryAllocate(length + 2)) == 0, kATErrNoMemory);
            start = C2UStringCopySafe(converted, *copy, length + 2, -1);
        } else {
            IndirectSetLock(copy, 1);
            start = *copy;
            length = IndirectGetSize(copy);
        }
    }
    if (quote != 0) {
        if (quote == -1)
            quote = '"';
        THROW_ERR(_PT_IndirectAppendString(h, &quote, 1, 0, wide));
        THROW_ERR(IndirectAppendData(h, start, length));
        THROW_ERR(_PT_IndirectAppendString(h, &quote, 1, 0, wide));
    } else
        THROW_ERR(IndirectAppendData(h, start, length));
done:
    if (copy != 0)
        IndirectDeallocate(copy);
    if (converted != 0)
        MemoryDeallocate(converted);
    return err;
}

/* the elements from this one on */
static int32_t _PT_ParseTreeSave(ITElement *node, unsigned char xml, unsigned char wide, void **h)
{
    int32_t err = 0;
    struct HashEntry *a;
    void **copy = 0; /* unused */
    char open, close;

    ASSERT(node != 0);
    ASSERT(h != 0);
    for (; node != 0; node = node->next) {
        open = close = 0;
        switch (node->tag) {
        case kTagComment:
        case kTagEmbed:
            if (node->attributes != 0)
                THROW_ERR(_PT_IndirectAppendString(h, node->attributes, -1, NodeIsWide(node), wide));
            break;
        case kTagText:
            if (node->attributes != 0)
                THROW_ERR(_PT_ParseTreeSaveString(node, node->attributes, 0, wide, h));
            break;
        case 0:
            if (node->child != 0)
                THROW_ERR(_PT_ParseTreeSave(node->child, xml, wide, h));
            break;
        default:
            if (!IS_SPECIAL(node) || (kCharClass[(unsigned char)node->tag] & kClassOpener) == 0) {
                ASSERT_FAIL(kATErrBadState);
                break;
            }
            open = node->tag;
            switch (open) {
            case '(':
                close = ')';
                break;
            case '[':
                close = ']';
                break;
            case '{':
                close = '}';
                break;
            default:
                close = open;
                break;
            }
        case kTagElement:
        case kTagEnd:
            THROW_ERR(_PT_IndirectAppendString(h, "<", -1, 0, wide));
            if (open != 0)
                THROW_ERR(_PT_IndirectAppendString(h, &open, 1, 0, wide));
            if (node->name != 0)
                THROW_ERR(_PT_IndirectAppendString(h, node->name, -1, NodeIsWide(node), wide));
            if (node->attributes != 0)
                for (a = node->attributes->first; a != 0; a = a->next) {
                    THROW_ERR(_PT_IndirectAppendString(h, " ", -1, 0, wide));
                    THROW_ERR(_PT_IndirectAppendString(h, a->key, -1, NodeIsWide(node), wide));
                    if (a->valueLen != 0) {
                        THROW_ERR(_PT_IndirectAppendString(h, "=", 1, 0, wide));
                        THROW_ERR(_PT_ParseTreeSaveString(node, a->data, 1, wide, h));
                    }
                }
            if (node->tag == kTagEnd || node->child != 0) {
                if (close != 0)
                    THROW_ERR(_PT_IndirectAppendString(h, &close, 1, 0, wide));
                THROW_ERR(_PT_IndirectAppendString(h, ">", -1, 0, wide));
                if (node->child != 0)
                    THROW_ERR(_PT_ParseTreeSave(node->child, xml, wide, h));
                THROW_ERR(_PT_IndirectAppendString(h, "<", -1, 0, wide));
                if (open != 0)
                    THROW_ERR(_PT_IndirectAppendString(h, &open, 1, 0, wide));
                THROW_ERR(_PT_IndirectAppendString(h, "/", -1, 0, wide));
                if (node->name != 0)
                    THROW_ERR(_PT_IndirectAppendString(h, node->name, -1, NodeIsWide(node), wide));
            } else if (xml)
                THROW_ERR(_PT_IndirectAppendString(h, "/", -1, 0, wide));
            if (close != 0)
                THROW_ERR(_PT_IndirectAppendString(h, &close, 1, 0, wide));
            THROW_ERR(_PT_IndirectAppendString(h, ">", -1, 0, wide));
            break;
        }
    }
done:
    if (copy != 0)
        IndirectDeallocate(copy);
    return err;
}

/* the first `close' outside quotes, or inside quotes that saw only plain text */
// FUNCTION: EVNOVA 0x00526458
static const char *_PT_ParseFindDelim(ITParser *parser, const char *start, const char *end, char close)
{
    const char *here;
    int32_t err = 0;
    unsigned char wide = parser->wide;
    unsigned char odd;
    char c;
    const char *p;
    char quote;
    const char *last;
    const char *q;
    ULong count;
    ULong code;

    ASSERT(parser != 0);
    ASSERT(start != 0);
    ASSERT(end != 0);
    ASSERT(parser->text != 0 && *parser->text != 0);
    ASSERT(start >= parser->base);
    ASSERT(end <= parser->end);
    ASSERT(start <= end);
    odd = 0;
    quote = 0;
    p = here = start;
    while (p < end) {
        last = here;
        here = p;
        if (wide) {
            UnicodeAdvancePtr((const unsigned short **)&p, &code);
            c = UnicodePoint2Char8(code);
        } else {
            c = *p++;
        }
        if (c == quote) {
            quote = 0;
            odd = 0;
            continue;
        }
        switch (c) {
        case '"':
        case '\'':
        case '`':
            if (quote == 0) {
                /* its partners up to the end of the line, beyond the tag too */
                count = 0;
                quote = c;
                odd = 0;
                if (wide) {
                    q = p;
                    while (q < end) {
                        UnicodeAdvancePtr((const unsigned short **)&q, &code);
                        if (code == '\r' || code == '\n')
                            break;
                        if (c == UnicodePoint2Char8(code))
                            count++;
                    }
                } else {
                    for (q = p; q < end && *q != '\r' && *q != '\n'; q++)
                        if (*q == c)
                            count++;
                }
                if (count & 1)
                    odd = 1;
            } else if (quote != 0) {
                odd = 1;
            }
            break;
        case '#': case '$': case '&': case '(': case '*': case '+': case ',': case ';':
        case '=': case '@': case '[': case '{': case '|':
            odd = 1;
            break;
        case '<':
            if (c == close)
                return here;
            /* BUG: ends the tag before the character read last, not at the `<' */
            if (quote == 0) {
                TRACE_MSG("Unterminated tag");
                return last;
            }
            break;
        case '>':
            if (c == close && quote == 0)
                return here;
            if (c == close && quote != 0 && !odd) {
                TRACE_MSG("Unterminated quote inside tag");
                return here;
            }
            break;
        }
    }
    return p;
}

/* past white space, one `/' and white space again; answers whether there was a `/' */
// FUNCTION: EVNOVA 0x00526646
static unsigned char _PT_ParseSkipSlash(ITParser *parser, const char **cursor, const char *end)
{
    unsigned char slash;
    unsigned char wide;
    const char *p;
    ULong n;
    ULong ch;
    ULong code;
    int32_t err;

    err = 0;
    slash = 0;
    ASSERT(parser != 0);
    ASSERT(cursor != 0);
    ASSERT(end != 0);
    wide = parser->wide;
    for (p = *cursor; p < end; p += n) {
        n = _PT_ParseAdvance((const unsigned char *)p, &ch, wide ? &code : 0);
        if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n')
            break;
    }
    if (p < end) {
        n = _PT_ParseAdvance((const unsigned char *)p, &ch, wide ? &code : 0);
        if (ch == '/') {
            p += n;
            slash = 1;
        }
    }
    for (; p < end; p += n) {
        n = _PT_ParseAdvance((const unsigned char *)p, &ch, wide ? &code : 0);
        if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n')
            break;
    }
    *cursor = p;
    return slash;
}

// FUNCTION: EVNOVA 0x00526725
static int32_t _PT_ParseHashAppend(struct HashTable *table, const void *key, ULong keyLength,
                                   const char *value, ULong valueLength)
{
    int32_t err;
    char *name;
    unsigned short *wideName;
    ULong size;

    err = 0;
    name = 0;
    wideName = 0;
    if (HashGetFlags(table) & kKindUTF16) {
        size = UnicodeGetByteCountFromChars(key, keyLength) + 2;
        THROW_IF((wideName = MemoryAllocate(size)) == 0, kATErrNoMemory);
        UnicodeCopySafe(wideName, key, size, keyLength);
        THROW_ERR(HashAppendUnicodeData(table, wideName, value, valueLength));
    } else {
        size = keyLength + 1;
        THROW_IF((name = MemoryAllocate(size)) == 0, kATErrNoMemory);
        StringCopySafe(name, key, size);
        THROW_ERR(HashAppendData(table, name, value, valueLength));
    }
done:
    if (name != 0)
        MemoryDeallocate(name);
    if (wideName != 0)
        MemoryDeallocate(wideName);
    return err;
}

/* append a text to a handle, each of the two narrow or UTF-16 */
static int32_t _PT_IndirectAppendString(void **h, const void *text, ULong length, unsigned char fromWide,
                                        unsigned char toWide)
{
    int32_t err = 0;
    char *narrow = 0;
    unsigned short *wide = 0;
    ULong size;

    if (fromWide == toWide) {
        if (length == -1)
            /* BUG: measures the -1, not the text */
            length = fromWide ? UnicodeGetByteCount((const unsigned short *)length)
                              : StringGetLength((const char *)length);
        THROW_ERR(IndirectAppendData(h, text, length));
    } else if (fromWide) {
        size = UnicodeGetCharCountFromBytes(text, length);
        THROW_IF((narrow = MemoryAllocate(size + 1)) == 0, kATErrNoMemory);
        U2CStringCopySafe(narrow, text, -1, size);
        THROW_ERR(IndirectAppendData(h, narrow, length));
    } else {
        if (length == -1)
            length = StringGetLength(text); /* BUG: and `narrow' stays 0 */
        else {
            THROW_IF((narrow = MemoryAllocate(length + 1)) == 0, kATErrNoMemory);
            StringCopySafe(narrow, text, length + 1);
        }
        size = C2UStringByteCount(narrow);
        THROW_IF((wide = MemoryAllocate(size + 2)) == 0, kATErrNoMemory);
        C2UStringCopySafe(wide, narrow, -1, length);
        THROW_ERR(IndirectAppendData(h, wide, size));
    }
done:
    if (narrow != 0)
        MemoryDeallocate(narrow);
    if (wide != 0)
        MemoryDeallocate(wide);
    return err;
}

/* answers the bytes used; the text is UTF-16 when `code' is given */

// FUNCTION: EVNOVA 0x005267ef
static ULong _PT_ParseAdvance(const unsigned char *s, ULong *ch, ULong *code)
{
    const unsigned short *next;

    if (code != 0) {
        next = UnicodeAdvance((const unsigned short *)s, code);
        *ch = (unsigned char)UnicodePoint2Char8(*code);
        return (const unsigned char *)next - s;
    }
    *ch = *s;
    return 1;
}

// FUNCTION: EVNOVA 0x0052682e
int32_t PT_ParseEncode(void **h, unsigned char wide, unsigned char url,
                  unsigned char spaces, unsigned char quotes)
{
    static char hex[] = kHexDigits;
    int32_t err = 0;
    unsigned char digits;
    ULong mask;
    ULong size;
    ULong pos;
    ULong used;
    ULong ch;
    char text[kEscapeSize];
    unsigned short wideText[kEscapeSize];
    ULong code;
    const void *out;
    ULong length;
    const unsigned char *start;
    const unsigned char *p;

    digits = 1;
    ASSERT(h != 0);
    size = IndirectGetSize(h);
    mask = url ? kClassUrl : kClassHtml;
    if (spaces)
        mask |= kClassSpace;
    if (quotes)
        mask |= kClassQuote;

    for (pos = 0; pos < size; pos += used) {
        start = *h;
        p = start + pos;
        used = _PT_ParseAdvance(p, &ch, wide ? &code : 0);
        if (ch < kAsciiMax && (kCharClass[ch] & mask) == 0)
            continue;

        if (url) {
            if (digits && ch == '%' && pos + used == size)
                continue;
            if (ch < '0' || ch > '9')
                digits = 0;
            if (wide && code >= kFirstWide) {
                StringFormatSafe(text, kEscapeSize, "%%u%4.4lX", code);
            } else {
                text[0] = '%';
                text[1] = hex[(ch >> 4) & 0xf];
                text[2] = hex[ch & 0xf];
                text[3] = 0;
            }
        } else if (wide && code >= kFirstWide) {
            StringFormatSafe(text, kEscapeSize, "&#u%4.4lX;", code);
        } else {
            switch (ch) {
            case '&':
                StringCopy(text, "&amp;");
                break;
            case '<':
                StringCopy(text, "&lt;");
                break;
            case '>':
                StringCopy(text, "&gt;");
                break;
            case 0xa0:
                StringCopy(text, "&nbsp;");
                break;
            case 0xa9:
                StringCopy(text, "&copy;");
                break;
            case 0xae:
                StringCopy(text, "&reg;");
                break;
            default:
                StringFormatSafe(text, kEscapeSize, "&#%lu;", ch);
                break;
            }
        }

        if (wide) {
            C2UStringCopySafe(wideText, text, sizeof(wideText), -1);
            out = wideText;
            length = UnicodeGetByteCount(wideText);
        } else {
            out = text;
            length = StringGetLength(text);
        }
        THROW_ERR(IndirectSpliceData(h, pos, used, out, length));
        used = length;
    }
done:
    return err;
}

/* `&name;' entities, or with `escapes' `%xx' and `%uxxxx' */
// FUNCTION: EVNOVA 0x00526abd
int32_t PT_ParseDecode(void **text, unsigned char wide, unsigned char escapes)
{
    int32_t err;
    ULong size;
    ULong pos;
    ULong n;
    ULong len;
    ULong digits;
    ULong count;
    ULong value;
    const void *data;
    ULong dataLength;
    const char *p;
    const char *base;
    ULong ch;
    ULong code;
    unsigned short utf16[256];
    char name[256];
    unsigned char byte;

    err = 0;
    ASSERT(text != 0);
    size = IndirectGetSize(text);
    for (pos = 0; pos < size; pos += len) {
        base = *text;
        p = base + pos;
        n = _PT_ParseAdvance((const unsigned char *)p, &ch, wide ? &code : 0);
        len = n;
        if (escapes && ch == '%') {
            digits = 2;
            n = _PT_ParseAdvance((const unsigned char *)p + n, &ch, wide ? &code : 0);
            if (ch == 'u') {
                digits = 4;
                len += n;
            }
            /* BUG: count is never advanced (here and below), so no numeric form ever replaces */
            count = value = 0;
            for (; count < digits && pos + len < size; len += n) {
                n = _PT_ParseAdvance((const unsigned char *)p + len, &ch, wide ? &code : 0);
                if (ch >= '0' && ch <= '9')
                    value = value << 4 | (ch - '0');
                else if (ch >= 'a' && ch <= 'f')
                    value = value << 4 | (ch - 'a' + 10);
                else if (ch >= 'A' && ch <= 'F')
                    value = value << 4 | (ch - 'A' + 10);
                else
                    break;
            }
            if (count < digits)
                continue;
        } else if (!escapes && ch == '&') {
            n = _PT_ParseAdvance((const unsigned char *)p + n, &ch, wide ? &code : 0);
            if (ch == '#') {
                digits = 2;
                len += n;
                n = _PT_ParseAdvance((const unsigned char *)p + len, &ch, wide ? &code : 0);
                if (ch == 'u') {
                    digits = 4;
                    len += n;
                }
                count = value = 0;
                for (; count < digits && pos + len < size; len += n) {
                    n = _PT_ParseAdvance((const unsigned char *)p + len, &ch, wide ? &code : 0);
                    if (ch < '0' || ch > '9')
                        break;
                    value = value * 10 | (ch - '0'); /* BUG: + is meant */
                }
                if (count < digits)
                    continue;
                n = _PT_ParseAdvance((const unsigned char *)p + len, &ch, wide ? &code : 0);
                if (ch != ';')
                    continue;
                len += n;
            } else {
                n = 0;
                count = 0;
                for (; count < 7 && ch != '&' && ch != ';' && pos + len + n < size; count++)
                    n += _PT_ParseAdvance((const unsigned char *)p + len + n, &ch, wide ? &code : 0);
                if (ch != ';')
                    continue;
                if (wide) {
                    count++;
                    U2CStringCopySafe(name, (const unsigned short *)p, 256, count);
                    value = UnicodeLookupTag(name);
                    if (value == 0)
                        continue;
                } else {
                    StringCopySafe(name, p, count + 2);
                    value = EncodingLookupTag(name);
                    if (value == 0)
                        continue;
                }
                len += n;
            }
        } else {
            continue;
        }
        if (wide) {
            code = value;
            UTF32_2UStringCopySafe(utf16, &code, sizeof(utf16), 1);
            data = utf16;
            dataLength = UnicodeGetByteCount(utf16);
        } else {
            byte = value;
            data = &byte;
            dataLength = 1;
        }
        THROW_ERR(IndirectSpliceData(text, pos, len, data, dataLength));
        len = dataLength;
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x00526eac
static int32_t _PT_ParseError(void **text, void **errors, int32_t code, int32_t unk04, int32_t unk08,
                              ULong offset, ULong length, const char *file, const char *format,
                              const void *argument, unsigned char wide)
{
    int32_t err = 0;
    ULong lineStart;
    ULong lineLength;
    ULong line;
    const char *s;
    const unsigned short *u;
    unsigned char cr;
    unsigned char lf;
    unsigned char lastCR;
    unsigned char lastLF;
    unsigned char isCR;
    unsigned char isLF;
    ITParseError record;
    char message[256] = "";
    char buffer[256] = "";
    ULong ch;
    ULong pos;

    lineStart = -1;
    lineLength = -1;
    line = -1;
    if (text != 0 && offset != -1 && length != -1) {
        ASSERT(offset <= IndirectGetSize(text));
        ASSERT(offset + length <= IndirectGetSize(text));
        if (wide) {
            u = *text;
            lastCR = lastLF = 0;
            lineStart = lineLength = 0;
            line = 1;
            pos = 0;
            while (pos < offset + length) {
                u = UnicodeAdvance(u, &ch);
                pos = (const char *)u - (const char *)*text;
                if (ch == '\r')
                    isCR = 1;
                else
                    isCR = 0;
                cr = isCR;
                if (ch == '\n')
                    isLF = 1;
                else
                    isLF = 0;
                lf = isLF;
                if (pos < offset) {
                    if (cr || (lf && !lastCR))
                        line++;
                    if ((lastCR && !lf) || lastLF)
                        lineStart = pos;
                } else if (pos == offset) {
                    if (cr || lf)
                        break;
                    lineLength = pos - lineStart;
                /* BUG: compares with length where offset + length is meant */
                } else if (pos < length) {
                    if (cr || lf)
                        break;
                    lineLength++;
                }
                lastCR = cr;
                lastLF = lf;
            }
        } else {
            s = *text;
            for (lineStart = offset; lineStart > 0; lineStart--)
                if (s[lineStart] == '\r' || s[lineStart] == '\n')
                    break;
            for (lineLength = lineStart; s[lineLength] != 0; lineLength++)
                if (s[lineLength] == '\r' || s[lineLength] == '\n')
                    break;
            lineLength -= lineStart;
            pos = 0;
            line = 1;
            for (; pos <= lineStart; pos++)
                if (s[pos] == '\n' || (s[pos] == '\r' && s[pos + 1] != '\n'))
                    line++;
        }
    }
    if (format != 0) {
        if (wide && argument != 0)
            argument = U2CStringCopySafe(buffer, argument, sizeof(buffer), -1);
        StringFormatSafe(message, sizeof(message), format, argument);
        if (line == -1)
            TRACE_MSG(message);
        else
            TRACE_MSG(StringFormatSafe(buffer, sizeof(buffer), "%s at line %ld", message, line));
    } else
        TRACE_MSG("Unknown Parse Error");
    if (errors != 0) {
        MemoryClear(&record, sizeof(record));
        record.err = code;
        record.unk04 = unk04;
        record.unk08 = unk08;
        record.offset = offset;
        record.length = length;
        record.lineStart = lineStart;
        record.lineLength = lineLength;
        record.line = line;
        if (file != 0)
            StringCopySafe(record.file, file, sizeof(record.file));
        /* BUG: copies the format, and the message formatted above is dropped */
        if (format != 0)
            StringCopySafe(record.message, format, sizeof(record.message));
        THROW_ERR(IndirectAppendData(errors, &record, sizeof(record)));
    }
done:
    return err;
}
#endif
