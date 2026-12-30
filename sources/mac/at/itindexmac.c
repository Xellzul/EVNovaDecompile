/* Carbon: index.iml, a window's table of interface files by language */
#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "ambrosia.h"
#include "ittoolkit.h"

#ifdef IT_UNICODE

#define IsTag(e) ((e)->tag == kTagElement || (e)->tag == kTagEnd)
#define CompareName(e, wide) UnicodeCompare((unsigned short *)(e)->name, wide)

extern int32_t FT_FileIndex(int32_t where, ULong index, FTFileInfo *info, unsigned char flags);

#define kPopupW L"POPUP"
#define kLanguageW L"LANGUAGE"
#define kInterfaceW L"INTERFACE"
#define kStringTableW L"STRINGTABLE"
#define kIsoW L"ISO_639_1"
#define kHrefW L"HREF"
#define kSrcW L"SRC"
#define kSourceW L"SOURCE"
#define kTitleW L"TITLE"
#define kFourSpacesW L"    "
#define kCarriageW L"\r"
#define kSpaceW L" "
#define kPW L"P"
#define kNewlineW L"\n"
#define kBlankLineW L"\n\n"
#define kBrW L"BR"
#define kLiW L"LI"
#define kBulletW L"\n\xa5 "
#define kDtW L"DT"
#define kDdW L"DD"
#define kStringW L"STRING"
#define kNoNameA ""
#define kStringTableA "STRINGTABLE"
#define kStringA "STRING"
#define kNameA "NAME"

unsigned char _PT_LocalizationIsEmpty(ITElement *root)
{
    ITElement *e;
    const unsigned short *popup = kPopupW;
    const unsigned short *language = kLanguageW;

    for (e = root; e != 0; e = PT_ParseTreeGetNext(root, e)) {
        if (IsTag(e)) {
            if (CompareName(e, popup) != 0) {
                if (CompareName(e, language) == 0)
                    break;
                if (HashLookupUnicode(e->attributes, language, 0) != 0)
                    break;
            }
        }
    }
    return AsByte(e == 0);
}

void _PT_LocalizationPrepare(ITElement *root)
{
    ITElement *e;
    unsigned short *v;

    for (e = root; e != 0; e = PT_ParseTreeGetNext(root, e)) {
        if (IsTag(e) && (CompareName(e, kLanguageW) == 0 || CompareName(e, kInterfaceW) == 0 ||
                         CompareName(e, kStringTableW) == 0)) {
            if ((v = HashLookupUnicode(e->attributes, kNameW, 0)) != 0)
                Unicode2UpperCopySafe(v, v, -1, -1);
            if ((v = HashLookupUnicode(e->attributes, kLanguageW, 0)) != 0)
                Unicode2UpperCopySafe(v, v, -1, -1);
            if ((v = HashLookupUnicode(e->attributes, kIsoW, 0)) != 0)
                Unicode2UpperCopySafe(v, v, -1, -1);
        }
    }
}

int32_t _PT_LocalizationSetPath(ITElement *root, const char *prefix)
{
    ITElement *e;
    int32_t err;
    unsigned short *attr;
    unsigned short *v;
    unsigned short buffer[256];

    err = 0;
    for (e = root; e != 0; e = PT_ParseTreeGetNext(root, e)) {
        if (!IsTag(e))
            continue;
        if ((v = HashLookupUnicode(e->attributes, attr = kHrefW, 0)) != 0
            || (v = HashLookupUnicode(e->attributes, attr = kSrcW, 0)) != 0
            || (v = HashLookupUnicode(e->attributes, attr = kSourceW, 0)) != 0) {
            if (*prefix != 0) {
                C2UStringCopySafe(buffer, prefix, sizeof(buffer), -1);
                C2UStringAppendSafe(buffer, "/", sizeof(buffer), -1);
            } else {
                buffer[0] = 0;
            }
            if (UnicodePoint2Char8(*v) == '#')
                C2UStringAppendSafe(buffer, kIndexFile, sizeof(buffer), -1);
            UnicodeAppendSafe(buffer, v, sizeof(buffer), -1);
            while (HashRemoveUnicode(e->attributes, attr))
                ;
            THROW_ERR(HashAppendUnicode(e->attributes, attr, buffer));
        } else if (CompareName(e, kInterfaceW) == 0 || CompareName(e, kStringTableW) == 0) {
            if (*prefix != 0) {
                C2UStringCopySafe(buffer, prefix, sizeof(buffer), -1);
                C2UStringAppendSafe(buffer, "/", sizeof(buffer), -1);
            } else {
                buffer[0] = 0;
            }
            C2UStringAppendSafe(buffer, kIndexFile, sizeof(buffer), -1);
            v = HashLookupUnicode(e->attributes, kNameW, 0);
            if (v != 0) {
                C2UStringAppendSafe(buffer, "#", sizeof(buffer), -1);
                UnicodeAppendSafe(buffer, v, sizeof(buffer), -1);
            }
            THROW_ERR(HashAppendUnicode(e->attributes, kHrefW, buffer));
        }
    }
done:
    return err;
}

ITElement *_PT_LocalizationLanguage(ITElement *root, ITElement *e)
{
    if (HashLookupUnicode(e->attributes, kLanguageW, 0) == 0) {
        do {
            if (e->tag > 0 && !AsByte(e->tag > 2 && e->tag < 0x7f) && e->name != 0 &&
                CompareName(e, kLanguageW) == 0 &&
                HashLookupUnicode(e->attributes, kNameW, 0) != 0)
                break;
        } while ((e = PT_ParseTreeGetParent(root, e)) != 0);
    }
    return e;
}

int32_t _PT_LocalizationCount(ITElement *root, const char *tag, const char *name)
{
    ITElement *e;
    unsigned char found;
    int32_t count;
    unsigned short *v;
    unsigned short wideTag[256];
    unsigned short wideName[256];

    count = 0;
    C2UStringCopySafe(wideTag, tag, sizeof(wideTag), -1);
    C2UStringCopySafe(wideName, name, sizeof(wideName), -1);
    Unicode2UpperCopySafe(wideName, wideName, -1, -1);
    for (e = root; e != 0; e = found ? e->next : PT_ParseTreeGetNext(root, e)) {
        found = 0;
        if (IsTag(e) && CompareName(e, wideTag) == 0) {
            v = HashLookupUnicode(e->attributes, kNameW, 0);
            if (v == 0)
                v = kEmptyW;
            if (wideName[0] == 0 || UnicodeCompare(v, wideName) == 0) {
                found = 1;
                count++;
            }
        }
    }
    return count;
}

int32_t _PT_LocalizationIndex(ITElement *root, const char *tag, const char *name, ULong n, char *href,
                              char *language, char *iso, unsigned short *title)
{
    int32_t err;
    ITElement *e;
    unsigned char found;
    unsigned short *v;
    struct HashTable *attrs;
    struct HashTable *other;
    ITElement *parent;
    unsigned short wideTag[256];
    unsigned short wideName[256];

    err = 0;
    if (href != 0)
        *href = 0;
    if (language != 0)
        *language = 0;
    if (iso != 0)
        *iso = 0;
    if (title != 0)
        *title = 0;
    C2UStringCopySafe(wideTag, tag, sizeof(wideTag), -1);
    C2UStringCopySafe(wideName, name, sizeof(wideName), -1);
    Unicode2UpperCopySafe(wideName, wideName, -1, -1);
    for (e = root; e != 0; e = found ? e->next : PT_ParseTreeGetNext(root, e)) {
        found = 0;
        if (IsTag(e) && CompareName(e, wideTag) == 0) {
            v = HashLookupUnicode(e->attributes, kNameW, 0);
            if (v == 0)
                v = kEmptyW;
            if (wideName[0] == 0 || UnicodeCompare(v, wideName) == 0) {
                if (n == 0)
                    break;
                found = 1;
                n--;
            }
        }
    }
    if (e != 0) {
        ASSERT_STATE(HashGetFlags(e->attributes) & kKindUTF16);
        parent = _PT_LocalizationLanguage(root, e);
        attrs = e->attributes;
        other = parent != 0 ? parent->attributes : attrs;
        if (href != 0) {
            v = HashLookupUnicode(attrs, kHrefW, 0);
            if (v != 0 || (v = HashLookupUnicode(other, kHrefW, 0)) != 0)
                U2CStringCopySafe(href, v, 256, -1);
        }
        if (language != 0) {
            v = HashLookupUnicode(attrs, kLanguageW, 0);
            if (v != 0 || (v = HashLookupUnicode(other, kNameW, 0)) != 0)
                U2CStringCopySafe(language, v, 256, -1);
        }
        if (iso != 0) {
            v = HashLookupUnicode(attrs, kIsoW, 0);
            if (v != 0 || (v = HashLookupUnicode(other, kIsoW, 0)) != 0)
                U2CStringCopySafe(iso, v, 256, -1);
        }
        if (title != 0) {
            v = HashLookupUnicode(other, kTitleW, 0);
            if (v != 0 || (v = HashLookupUnicode(attrs, kTitleW, 0)) != 0)
                UnicodeCopySafe(title, v, 256, -1);
        }
    } else if (n != 0) {
        THROW(kATErrNotFound);
    } else {
        THROW(kATErrNotFound);
    }
done:
    return err;
}

int32_t _PT_LocalizationLookup(ITElement *root, const char *tag, const char *name, const char *languages,
                               char *href, char *language, char *iso, unsigned short *title, ITElement **result,
                               int32_t *number)
{
    int32_t err;
    int32_t index;
    ITElement *e;
    unsigned char found;
    const char *p;
    const char *comma;
    unsigned short *v;
    struct HashTable *attrs;
    struct HashTable *other;
    ITElement *parent;
    ULong length;
    char one[256];
    unsigned short wideTag[256];
    unsigned short wideName[256];
    unsigned short wideLanguages[256];

    err = 0;
    index = -1;
    if (href != 0)
        *href = 0;
    if (language != 0)
        *language = 0;
    if (iso != 0)
        *iso = 0;
    if (title != 0)
        *title = 0;
    if (result != 0)
        *result = 0;
    if (number != 0)
        *number = -1;
    for (p = languages; p != 0 && *p == ' '; p++)
        ;
    while (p != 0 && (comma = StringFindDelimiter(p, ",")) != 0) {
        StringCopySafe(one, p, (length = comma - p + 1) > sizeof(one) ? sizeof(one) : length);
        for (p = comma + 1; *p == ' '; p++)
            ;
        err = _PT_LocalizationLookup(root, tag, name, one, href, language, iso, title, result, number);
        if (err == 0)
            goto done;
    }
    C2UStringCopySafe(wideTag, tag, sizeof(wideTag), -1);
    C2UStringCopySafe(wideName, name, sizeof(wideName), -1);
    Unicode2UpperCopySafe(wideName, wideName, -1, -1);
    C2UStringCopySafe(wideLanguages, p, sizeof(wideLanguages), -1);
    Unicode2UpperCopySafe(wideLanguages, wideLanguages, -1, -1);
    for (e = root; e != 0; e = found ? e->next : PT_ParseTreeGetNext(root, e)) {
        found = 0; /* and stays 0: here an entry inside an entry counts too */
        if (!IsTag(e) || CompareName(e, wideTag) != 0)
            continue;
        index++;
        v = HashLookupUnicode(e->attributes, kNameW, 0);
        if (v == 0)
            v = kEmptyW;
        if (wideName[0] != 0 && UnicodeCompare(v, wideName) != 0)
            continue;
        if ((v = HashLookupUnicode(e->attributes, kIsoW, 0)) != 0 &&
            (wideLanguages[0] == 0 || UnicodeCompare(v, wideLanguages) == 0))
            break;
        if ((v = HashLookupUnicode(e->attributes, kLanguageW, 0)) != 0) {
            if (wideLanguages[0] != 0 && UnicodeCompare(v, wideLanguages) != 0)
                continue;
            break;
        }
        if ((parent = _PT_LocalizationLanguage(root, e)) == 0)
            continue;
        if ((v = HashLookupUnicode(parent->attributes, kIsoW, 0)) != 0 &&
            (wideLanguages[0] == 0 || UnicodeCompare(v, wideLanguages) == 0))
            break;
        if ((v = HashLookupUnicode(parent->attributes, kNameW, 0)) != 0 &&
            (wideLanguages[0] == 0 || UnicodeCompare(v, wideLanguages) == 0))
            break;
    }
    if (e != 0) {
        ASSERT_STATE(HashGetFlags(e->attributes) & kKindUTF16);
        parent = _PT_LocalizationLanguage(root, e);
        attrs = e->attributes;
        other = parent != 0 ? parent->attributes : attrs;
        if (href != 0) {
            v = HashLookupUnicode(attrs, kHrefW, 0);
            if (v != 0 || (v = HashLookupUnicode(other, kHrefW, 0)) != 0)
                U2CStringCopySafe(href, v, 256, -1);
        }
        if (language != 0) {
            v = HashLookupUnicode(attrs, kLanguageW, 0);
            if (v != 0 || (v = HashLookupUnicode(other, kNameW, 0)) != 0)
                U2CStringCopySafe(language, v, 256, -1);
        }
        if (iso != 0) {
            v = HashLookupUnicode(attrs, kIsoW, 0);
            if (v != 0 || (v = HashLookupUnicode(other, kIsoW, 0)) != 0)
                U2CStringCopySafe(iso, v, 256, -1);
        }
        if (title != 0) {
            v = HashLookupUnicode(other, kTitleW, 0);
            if (v != 0 || (v = HashLookupUnicode(attrs, kTitleW, 0)) != 0)
                UnicodeCopySafe(title, v, 256, -1);
        }
        if (result != 0)
            *result = e;
        if (number != 0)
            *number = index;
    } else {
        THROW(kATErrNotFound);
    }
done:
    return err;
}

int32_t PT_LocalizationLoad(int32_t where, const char *file, ITElement **index, ITElement **root)
{
    int32_t err;
    struct FolderSpec **folder;
    ITElement *tree;
    ITElement *sub;
    void **data;
    ULong i;
    FTFileInfo info;
    FTFileInfo inner;

    err = 0;
    folder = 0;
    tree = 0;
    sub = 0;
    data = 0;
    *index = 0;
    if (root != 0)
        *root = 0;
    THROW_ERR(FT_FileGetFlags(where, file, &info, 1));
    if (!info.flags[kFTInfoFolder]) {
        THROW_ERR(FT_FileLoad(where, file, kChunkMax, 1, &data));
        THROW_ERR(IndirectNormalizeEncoding(data, 0));
        THROW_ERR(PT_ParseTreeLoad(data, "SCRIPT", "LI BR P", 0, &tree));
        IndirectDeallocate(data);
        data = 0;
    } else {
        THROW_ERR(FT_PathCreate((void *)where, file, &folder));
        err = FT_FileGetFlags((int32_t)folder, kIndexFile, &inner, 1);
        if (err == 0 && !inner.flags[kFTInfoFolder]) {
            if (PT_LocalizationLoad((int32_t)folder, kIndexFile, &tree, root) == 0 && tree != 0)
                _PT_LocalizationSetPath(tree, "");
        } else if (!info.flags[kFTInfoArchive]) {
            for (i = 0; FT_FileIndex((int32_t)folder, i, &info, 1) == 0; i++) {
                if (info.flags[kFTInfoFolder] && PT_LocalizationLoad(where, info.name, &sub, 0) == 0 && sub != 0) { /* BUG: folder is meant */
                    _PT_LocalizationSetPath(sub, info.name);
                    if (tree == 0) {
                        tree = sub;
                        sub = 0;
                    } else {
                        THROW_IF(PT_ParseTreeInsertNode(tree, tree, sub, 0) == 0, kATErrNoMemory);
                        sub = 0;
                    }
                }
            }
        }
    }
    if (tree == 0)
        THROW_IF(root == 0 || *root == 0, kFTErrFileNotFound);
    if (tree != 0) {
        if (tree->wide && _PT_LocalizationIsEmpty(tree) == 0) {
            _PT_LocalizationPrepare(tree);
            *index = tree;
            tree = 0;
        } else if (root != 0) {
            *root = tree;
            tree = 0;
        } else {
            THROW(kATErrNotFound);
        }
    }
done:
    if (folder != 0)
        FT_PathDispose(folder);
    if (tree != 0)
        PT_ParseTreeDispose(tree);
    if (sub != 0)
        PT_ParseTreeDispose(sub);
    if (data != 0)
        IndirectDeallocate(data);
    return err;
}

void PT_LocalizationDispose(ITElement *index)
{
    PT_ParseTreeDispose(index);
}

int32_t PT_InterfaceCount(ITElement *index, const char *name)
{
    return _PT_LocalizationCount(index, "INTERFACE", name);
}

int32_t PT_InterfaceIndex(ITElement *index, const char *name, ULong n, char *href, char *language, char *iso,
                          unsigned short *title)
{
    return _PT_LocalizationIndex(index, "INTERFACE", name, n, href, language, iso, title);
}

int32_t PT_InterfaceLookup(ITElement *index, const char *name, const char *languages, char *href,
                           char *language, char *iso, unsigned short *title, int32_t *number)
{
    return _PT_LocalizationLookup(index, "INTERFACE", name, languages, href, language, iso, title, 0, number);
}

int32_t _PT_StringPretty(void **handle, const unsigned short *text, unsigned char squeeze, unsigned char atEdge)
{
    int32_t err;
    const unsigned short *from;
    const unsigned short *start;
    unsigned char space;
    ULong size;
    ULong n;
    ULong c;

    err = 0;
    do {
        start = text;
        from = start;
        space = 0;
        UnicodeAdvancePtr(&text, &c);
        size = 2; /* BUG: half of a surrogate pair */
        if (c == 0)
            break;
        switch (c) {
        case '\t':
            if (squeeze)
                space = 1;
            else
                from = kFourSpacesW;
            break;
        case '\r':
            if (UnicodeGetCharByIndex(text, 0) == '\n')
                continue;
            /* fall through */
        case '\n':
            if (squeeze)
                space = 1;
            else
                from = kCarriageW;
            break;
        case ' ':
            if (squeeze)
                space = 1;
            break;
        }
        if (space) {
            n = IndirectGetSize(handle);
            if (n != 0) {
                c = UnicodeGetCharByIndex(*handle, UnicodeGetCharCountFromBytes(*handle, n) - 1);
                if (c == ' ')
                    continue;
            } else if (atEdge) {
                continue;
            }
            from = kSpaceW;
        }
        if (from != start)
            size = UnicodeGetByteCount(from);
        THROW_ERR(IndirectAppendData(handle, from, size));
    } while (c != 0);
    THROW_ERR(IndirectAppendData(handle, kEmptyW, 2));
done:
    return err;
}

static void **_PT_StringLoad(ITElement *root)
{
    int32_t err;
    void **text;
    void **piece;
    ITElement *node;
    const unsigned short *from;
    ULong size;
    ULong c;
    unsigned char raw;
    unsigned char edge;

    err = 0;
    piece = 0;
    raw = 0;
    edge = 1;
    THROW_IF((text = IndirectAllocate(0)) == 0, kATErrNoMemory);
    THROW_IF((piece = IndirectAllocate(0)) == 0, kATErrNoMemory);
    for (node = root; node != 0; node = PT_ParseTreeGetNext(root, node)) {
        switch (node->tag) {
        case kTagComment:
            from = 0;
            raw = 0;
            break;
        case kTagText:
            from = (const unsigned short *)node->text;
            raw = 0;
            break;
        case kTagRoot:
            from = 0;
            raw = 0;
            break;
        case kTagElement:
        case kTagEnd:
            if (CompareName(node, kPW) == 0) { /* BUG: a narrow tree is read as wide */
                from = kBlankLineW;
                raw = 1;
            } else if (CompareName(node, kBrW) == 0) {
                from = kNewlineW;
                raw = 1;
            } else if (CompareName(node, kLiW) == 0) {
                from = kBulletW;
                raw = 1;
            } else if (CompareName(node, kDtW) == 0) {
                from = kNewlineW;
                raw = 1;
            } else if (CompareName(node, kDdW) == 0) {
                from = kNewlineW;
                raw = 1;
            } else {
                from = 0;
            }
            break;
        default:
            from = 0;
            raw = 0;
            break;
        }
        if (from != 0) {
            IndirectSetLock(piece, 0);
            IndirectSetSize(piece, 0);
            THROW_ERR(_PT_StringPretty(piece, from, AsByte(raw == 0), edge));
            IndirectSetLock(piece, 1);
            from = *piece;
        }
        if (from != 0 && (size = UnicodeGetByteCount(from)) != 0) {
            THROW_ERR(IndirectAppendData(text, from, size));
            c = UnicodeGetCharByIndex(from, size - 1); /* BUG: size is in bytes: past the last character */
            edge = AsByte(c == '\t' || c == '\n' || c == '\r' || c == ' ');
        }
    }
    THROW_ERR(IndirectAppendData(text, kEmptyW, 2));
done:
    if (piece != 0)
        IndirectDeallocate(piece);
    if (err != 0 && text != 0) {
        IndirectDeallocate(text);
        text = 0;
    }
    return text;
}

int32_t PT_StringTableLoad(ITElement *root, unsigned char asChars, struct HashTable **out)
{
    void **text;
    char *narrow;
    struct HashTable *table;
    ITElement *e1;
    ITElement *node;
    ITElement *top;
    const void *name;
    int32_t err;
    unsigned char handled;
    char key[256];

    err = 0;
    narrow = 0;
    text = 0;
    *out = 0;
    table = HashCreate((!root->wide || asChars) ? 0 : kKindUTF16);
    THROW_IF(table == 0, kATErrNoMemory);
    for (e1 = root; e1 != 0; e1 = PT_ParseTreeGetNext(root, e1)) {
        if (IsTag(e1)) {
            if (!root->wide && StringCompare(e1->name, kStringTableA) == 0)
                break;
            if (root->wide && CompareName(e1, kStringTableW) == 0)
                break;
        }
    }
    top = e1 != 0 ? e1->child : 0;
    for (node = top; node != 0; node = handled ? node->next : PT_ParseTreeGetNext(top, node)) {
        handled = 0;
        if (!IsTag(node))
            continue;
        if (!top->wide && StringCompare(node->name, kStringA) != 0)
            continue;
        if (top->wide && CompareName(node, kStringW) != 0)
            continue;
        if (!top->wide) {
            name = HashLookup(node->attributes, kNameA, 0);
            if (name == 0)
                name = kNoNameA;
        } else {
            name = HashLookupUnicode(node->attributes, kNameW, 0);
            if (name == 0)
                name = kEmptyW;
        }
        text = _PT_StringLoad(node->child);
        THROW_IF(text == 0, kATErrNoMemory);
        IndirectSetLock(text, 1);
        if (!top->wide) {
            THROW_ERR(HashAppend(table, name, *text));
        } else if (!asChars) {
            THROW_ERR(HashAppendUnicode(table, name, *text));
        } else {
            narrow = MemoryAllocate(UnicodeGetCharCount(*text) + 1);
            THROW_IF(narrow == 0, kATErrNoMemory);
            U2CStringCopySafe(key, name, sizeof(key), -1);
            U2CStringCopySafe(narrow, *text, -1, -1);
            THROW_ERR(HashAppend(table, key, narrow));
            MemoryDeallocate(narrow);
            narrow = 0;
        }
        IndirectDeallocate(text);
        text = 0;
        handled = 1;
    }
    *out = table;
    table = 0;
done:
    if (narrow != 0)
        MemoryDeallocate(narrow);
    if (text != 0)
        IndirectDeallocate(text);
    if (table != 0)
        HashDispose(table);
    return err;
}

#endif
