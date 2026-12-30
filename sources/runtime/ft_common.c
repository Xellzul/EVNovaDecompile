// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* the file tool: folder specs, path strings, the file type map */
#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "atfiletool.h"
#if TARGET_OS_MAC
#include <InternetConfig.h>
#include <CodeFragments.h>
#endif

int32_t _FT_PathString(FolderSpec **spec, const char *path, unsigned char create);
int32_t _FT_PathShorten(FolderSpec **spec, char *name);

// FUNCTION: EVNOVA 0x00508fbd
#line 60
int32_t _FT_PathModify(FolderSpec **base, const void *where, FolderSpec ***result, unsigned char create)
{
    int32_t err;
    FolderSpec **copy;
    ULong size;
    int32_t len;

    err = 0;
    copy = 0;
    len = 0;
    ASSERT(base != 0);
#line 74
    ASSERT_STATE(IndirectGetSize((void **)base) > sizeof(FolderSpec));


    ASSERT_STATE((*base)->file == 0 || (*base)->archive == 0);
    if (result != 0)
        *result = 0;
    if (!IS_FILE_SPEC(base))
#line 85
        THROW_ERR_AS(_FT_PathValidate(base), kFTErrPathNotFound);
    if (where == (void *)0) {
        if (result != 0) {
#line 92
            THROW_IF((*result = (FolderSpec **)IndirectDuplicate((void **)base)) == 0, kATErrNoMemory);
            if ((**result)->file != 0)
                _FT_FileUpdateRefCount((**result)->file, 1);
            (**result)->archive = 0;
        }
    } else if (_FT_PathLookup((FolderSpec **)where)) {
        if (result != 0) {
#line 107
            THROW_IF((*result = (FolderSpec **)IndirectDuplicate((void **)where)) == 0, kATErrNoMemory);
            (**result)->next = 0;
            if ((**result)->file != 0)
                _FT_FileUpdateRefCount((**result)->file, 1);
            (**result)->archive = 0;
        } else {
            copy = (*base)->next;
            size = IndirectGetSize((void **)where);
#line 120
            THROW_ERR(IndirectSetSize((void **)base, size));
            MemoryCopy(*base, *(FolderSpec **)where, size);
            (*base)->next = copy;
            copy = 0;
        }
    } else if (result != 0 || IsSpecID(where) || *(char *)where != 0) {
#line 136
        THROW_IF((copy = (FolderSpec **)IndirectDuplicate((void **)base)) == 0, kATErrNoMemory);
        if (result != 0)
            (*copy)->next = 0;
        if (where == (void *)kParentFolder) {


            THROW_IF(IS_FILE_SPEC(copy) && !HAS_NAMES(copy), kFTErrPathNotFound);
            if (HAS_NAMES(copy))
#line 143
                THROW_ERR(_FT_PathShorten(copy, 0));
            else
#line 144
                THROW_ERR(_FT_PathGoToParent(copy, 0));
        } else if ((int32_t)where <= kFolderApplication && (int32_t)where >= kFolderFirst) {
#line 149
            THROW_ERR(_FT_PathGoTo(copy, (int32_t)where));
        } else if ((ULong)where <= kVolumeIndexMax) {
            err = _FT_PathGoToVolume(copy, (ULong)where);
        } else {
            if ((err = _FT_PathString(copy, where, create)) != 0) {
#line 161
                THROW_IF_TEXT(!create || err != kFTErrFileNotFound, err, 0);
                goto done;
            }
        }
        if (result != 0) {
            *result = copy;
            copy = 0;
            if ((**result)->file != 0)
                _FT_FileUpdateRefCount((**result)->file, 1);
            (**result)->archive = 0;
        } else {
#line 180
            THROW_ERR(IndirectSetSize((void **)base, size = IndirectGetSize((void **)copy)));
            MemoryCopy(*base, *copy, size);
        }
    }
done:
    if (copy != 0)
        IndirectDeallocate((void **)copy);
    return err;
}

// FUNCTION: EVNOVA 0x00509241
#line 197
void _FT_PathInsert(FolderSpec **spec)
{
    int32_t err;
    FTFile *archive;
    FTFileInfo info;

    err = 0;
    ASSERT(spec != 0);
#line 208
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    if (!IS_FILE_SPEC(spec) && !HAS_NAMES(spec) && _FT_IsPathAFile(spec)) {
        archive = 0;
        if ((*spec)->archive != 0) {
            _FT_FileUpdateRefCount((*spec)->archive, 1);
        } else {
#line 221
            TRACE_ERR(_FT_FileGetFlags(spec, &info, 0));
            if (err == 0)
#if NOVA_VER <= 10003
#line 223
                TRACE_ERR_TEXT(_FT_ChunkOpenPath(spec, info.flags[kFTInfoWritable], 0, 1, &archive, 0), "Unable to keep chunky path open");
#else
                TRACE_ERR_TEXT(_FT_ChunkOpenPath(spec, 0, 0, 1, &archive, 0),
                               "Unable to keep chunky path open");
#endif
            if (err == 0)
                (*spec)->archive = archive;
        }
    }
    (*spec)->next = gFT_PathList;
    gFT_PathList = spec;
}

// FUNCTION: EVNOVA 0x00509301
unsigned char _FT_PathLookup(FolderSpec **spec)
{
    int32_t err;
    unsigned char found;
    FolderSpec ***link;

    err = 0;
    found = 0;
    for (link = &gFT_PathList; *link != 0 && *link != spec; link = &(**link)->next)
        ;
    if (*link != 0)
        found = 1;
    return found;
}

// FUNCTION: EVNOVA 0x00509323
#line 263
void _FT_PathDispose(void *ref)
{
    FolderSpec **spec;
    int32_t err;
    FolderSpec ***link;

    spec = ref;
    err = 0;
    if (IsSpecID(ref))
        return;

    ASSERT_STATE((*spec)->file == 0 || (*spec)->archive == 0);
    if ((*spec)->file != 0)
        FT_FileClose((*spec)->file);
    if ((*spec)->archive != 0)
        FT_FileClose((*spec)->archive);

    for (link = &gFT_PathList; *link != 0 && *link != ref; link = &(**link)->next)
        ;
    if (*link != 0)
        *link = (*spec)->next;
    IndirectDeallocate(ref);
}

// FUNCTION: EVNOVA 0x00509382
int32_t _FT_PathString(FolderSpec **spec, const char *path, unsigned char create)
{
    unsigned char make;
    const char *slash;
    int32_t err;
    unsigned char absolute;
    ULong length;
    unsigned char name[256];

    err = 0;
#if NOVA_VER > 10000
    make = create; /* written over before it is read */
    absolute = path[0] == '/';
#else
    absolute = path[0] == '/';
    make = 0;
#endif
    slash = 0;
#line 312
    ASSERT(spec != 0);
#line 316
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    if (path != 0) {
        do {
            if (absolute)
                path++;
            length = (slash = StringFindDelimiter(path, "/")) ? (ULong)slash - (ULong)path : StringGetLength(path);
            make = create && !slash;
            if (length != 0) {
#line 328
                THROW_ERR(_FT_PathNameInput(name, path, length));


                if (absolute)
                    THROW_ERR(_FT_PathGoToVolumeName(spec, name));
                else if (IS_FILE_SPEC(spec))
                    THROW_ERR(_FT_PathAppend(spec, name));
                else if (HAS_NAMES(spec))
                    THROW_ERR(_FT_PathAppend(spec, name));
                else if ((err = _FT_PathGoToChild(spec, name, make)) != 0) {
#line 341
                    THROW_IF_TEXT(!make || err != kFTErrFileNotFound, err, 0);
                    goto done;
                }
            }
            path = slash + 1;
            absolute = 0;
        } while (slash != 0);
    }
done:
    return err;
}

#line 362
int32_t _FT_PathReset(FolderSpec **spec)
{
    int32_t err;

    err = 0;
    ASSERT(spec != 0);
#line 371
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));


    THROW_ERR(IndirectSetSize((void **)spec, kFolderSpecSize));
    *FOLDER_NAMES(spec) = 0;
done:
    return err;
}

// FUNCTION: EVNOVA 0x005094d9
#line 387
int32_t _FT_PathAppend(FolderSpec **spec, const unsigned char *name)
{
    int32_t err;
    ULong size;

    err = 0;
    ASSERT(spec != 0);
#line 397
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    size = IndirectGetSize((void **)spec);


    THROW_ERR(IndirectSetSize((void **)spec, size + name[0] + 1));
    MemoryCopy(*(char **)spec + size - 1, name, name[0] + 1);
    (*(unsigned char **)spec)[size + name[0]] = 0;
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050953f
#line 415
int32_t _FT_PathShorten(FolderSpec **spec, char *name)
{
    int32_t err;
    ULong last;
    ULong next;

    err = 0;
    ASSERT(spec != 0);
#line 426
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    next = 0;
    do {
        next = _FT_PathWalk(spec, last = next);
    } while (next != 0);
#line 430
    ASSERT_STATE(last != 0);
    if (name != 0)
        _FT_PathNameOutput(name, *(unsigned char **)spec + last);
#line 436
    THROW_ERR(IndirectSetSize((void **)spec, last + 1));
    (*(unsigned char **)spec)[last] = 0;
done:
    return err;
}

// FUNCTION: EVNOVA 0x00509598
#line 450
ULong _FT_PathWalk(FolderSpec **spec, ULong offset)
{
    int32_t err;

    err = 0;
    ASSERT(spec != 0);
#line 459
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));

    ASSERT(offset < IndirectGetSize((void **)spec));
    if (!offset)
        offset = sizeof(FolderSpec);
    else
        offset += (*(unsigned char **)spec)[offset] + 1;
#line 470
    ASSERT(offset < IndirectGetSize((void **)spec));
    if ((*(unsigned char **)spec)[offset] == 0) {
#line 475
        ASSERT(offset + 1 == IndirectGetSize((void **)spec));
        offset = 0;
    }
    return offset;
}

// FUNCTION: EVNOVA 0x005095e5
#line 483
int32_t _FT_PathNameInput(unsigned char *out, const char *in, ULong length)
{
    int32_t err;
    ULong i;
    ULong n;
    ULong c;
    ULong value;

    err = 0;
    i = n = 0;
    while (i < length && in[i] != 0 && n < 255) {
        switch (in[i]) {
        case '/':
        case ':':
        case '\\':
            THROW(kFTErrBadName);
        case '%':
            c = in[i + 1];
            if (c >= '0' && c <= '9')
                value = (c - '0') << 4;
            else if (c >= 'A' && c <= 'F')
                value = (c - 'A' + 10) << 4;
            else if (c >= 'a' && c <= 'f')
                value = (c - 'a' + 10) << 4;
            else {
                out[++n] = in[i++];
                break;
            }
            c = in[i + 2];
            if (c >= '0' && c <= '9')
                value |= c - '0';
            else if (c >= 'A' && c <= 'F')
                value |= c - 'A' + 10;
            else if (c >= 'a' && c <= 'f')
                value |= c - 'a' + 10;
            else {
                out[++n] = in[i++];
                break;
            }
#if TARGET_OS_MAC
            if (value == ':') {
#else
            if (value == ':' || value == '\\') {
#endif
                out[++n] = in[i++];
                break;
            }
            out[++n] = value;
            i += 3;
            break;
        default:
            out[++n] = in[i++];
            break;
        }
    }
done:
    out[0] = err != 0 ? 0 : n;
    return err;
}

// FUNCTION: EVNOVA 0x00509749
int32_t _FT_PathNameOutput(char *out, const unsigned char *name)
{
    int32_t err;
    char *hex;
    ULong i;
    ULong n;

    hex = kHexDigits;
    err = 0;
    i = 1;
    n = 0;
    while (i <= name[0] && n < 255) {
        switch (name[i]) {
        case 0:
        case '\t':
        case '\n':
        case '\r':
        case '%':
        case '/':
        case ':':
        case '\\':
            out[n++] = '%'; /* BUG: %xx can end two bytes past 255 */
            out[n++] = hex[(name[i] & 0xf0) >> 4];
            out[n++] = hex[name[i++] & 0xf];
            break;
        default:
            out[n++] = name[i++];
            break;
        }
    }
    out[err ? 0 : n] = 0;
    return err;
}

// FUNCTION: EVNOVA 0x005097f3
#if NOVA_VER <= 10003
#line 584
int32_t _FT_FileOpenWrapper(FolderSpec **spec, unsigned char write, FTFile **result)
{
    int32_t err;
    FTFile *file;
    FTFileInfo info;

    err = 0;
    ASSERT(spec != 0);
    ASSERT(result != 0);
    if (IS_FILE_SPEC(spec)) {
        *result = (*spec)->file;
        _FT_FileUpdateRefCount(*result, 1);
        goto done;
    }
    if ((file = _FT_IsFileOpen(spec)) != 0 && (file->mode != 0 || !write)) {
        *result = file;
        _FT_FileUpdateRefCount(*result, 1);
        goto done;
    }
#line 608
    THROW_IF((*result = MemoryAllocate(sizeof(FTFile))) == 0, kATErrNoMemory);
    MemoryClear(*result, sizeof(FTFile));
#line 616
    THROW_ERR(_FT_FileGetFlags(spec, &info, 0));

    THROW_IF(write && info.flags[kFTInfoWritable] == 0, kFTErrPermission);


    THROW_ERR(_FT_FileOpen(spec, info.flags[kFTInfoWritable], *result));

    ASSERT_STATE((*result)->procs.read != 0 && (*result)->procs.write != 0
                 && (*result)->procs.getMark != 0 && (*result)->procs.setMark != 0
                 && (*result)->procs.getEOF != 0 && (*result)->procs.setEOF != 0);
    (*result)->link.next = gFT_FileList.next;
    gFT_FileList.next = *result;
    _FT_FileUpdateRefCount(*result, 1);
done:
    if (err != 0 && *result != 0) {
        MemoryDeallocate(*result);
        *result = 0;
    }
    return err;
}
#else
int32_t _FT_FileOpenWrapper(FolderSpec **spec, unsigned char write, FTFile **result)
{
    int32_t err;
    FTFile *file;
    int32_t rw;
    int32_t refCount;
    FTFileInfo info;
    ULong position;

    err = 0;
    file = 0;
    ASSERT(spec != 0);
    ASSERT(result != 0);
    if (IS_FILE_SPEC(spec)) {
        *result = (*spec)->file;
        _FT_FileUpdateRefCount(*result, 1);
    } else {
        if ((file = _FT_IsFileOpen(spec)) != 0) {
            if (file->mode != 0 || !write) {
                *result = file;
                _FT_FileUpdateRefCount(*result, 1);
            } else {
                rw = 0;
                position = 0;
                refCount = 0;
                THROW_ERR(_FT_FileGetFlags(spec, &info, 0));
                THROW_IF(write && info.flags[kFTInfoWritable] == 0, kFTErrPermission);
                THROW_ERR(_FT_FileGetMark(file, &position));
                refCount = file->refCount;
                file->refCount = 0;
                THROW_ERR(_FT_FileClose(file));
                rw = _FT_FileOpen(spec, 1, file);
                if (rw != 0 && (err = _FT_FileOpen(spec, 0, file)) != 0) {
                    TRACE_TEXT(err, 0);
                    file->refCount = 1;
                    TRACE_ERR(FT_FileClose(file));
                } else {
                    file->refCount = refCount;
                    TRACE_ERR(_FT_FileSetMark(file, position));
                }
                THROW_ERR(rw);
                *result = file;
                _FT_FileUpdateRefCount(*result, 1);
            }
        } else {
            THROW_IF((*result = MemoryAllocate(sizeof(FTFile))) == 0, kATErrNoMemory);
            MemoryClear(*result, sizeof(FTFile));
#if !TARGET_OS_MAC
            (*result)->hFile = INVALID_HANDLE_VALUE;
#endif
            THROW_ERR(_FT_FileGetFlags(spec, &info, 0));
            THROW_IF(write && info.flags[kFTInfoWritable] == 0, kFTErrPermission);
            THROW_ERR(_FT_FileOpen(spec, write, *result));
            ASSERT_STATE((*result)->procs.read != 0 && (*result)->procs.write != 0
                         && (*result)->procs.getMark != 0 && (*result)->procs.setMark != 0
                         && (*result)->procs.getEOF != 0 && (*result)->procs.setEOF != 0);
            (*result)->link.next = gFT_FileList.next;
            gFT_FileList.next = *result;
            _FT_FileUpdateRefCount(*result, 1);
        }
    }
done:
    if (err != 0 && *result != 0) {
        MemoryDeallocate(*result);
        *result = 0;
    }
    return err;
}
#endif

// FUNCTION: EVNOVA 0x00509a06
#line 643
unsigned char _FT_FileIsChunky(FolderSpec **spec, ULong *count)
{
    int32_t err;
    const char *sig;
    unsigned char isArchive;
    FTFile *file;
    FTArchiveHeader h;
    ULong saved;

    err = 0;
    sig = "CHNK";
    isArchive = 0;
    file = 0;
    saved = -1;
    ASSERT(spec != 0);
    if (count != 0)
        *count = 0;
    if ((err = _FT_FileOpenWrapper(spec, 0, &file)) == 0 && file->size >= kArchiveHeaderSize
        && (err = file->procs.getMark(file, &saved)) == 0
        && (err = file->procs.setMark(file, 0)) == 0
        && (err = file->procs.read(file, kArchiveHeaderSize, &h)) == 0) {
        h.headerSize = ATFromBE32(h.headerSize);
        h.tableOffset = ATFromBE32(h.tableOffset);
        h.entrySize = ATFromBE32(h.entrySize);
        h.entryCount = ATFromBE32(h.entryCount);
        if (IsSignature(h.signature, sig) && h.headerSize >= kArchiveHeaderSize
            && !(file->size < h.tableOffset + h.entrySize * h.entryCount)) {
            isArchive = 1;
            if (count != 0)
                *count = h.entryCount;
        }
    }
    if (file != 0) {
        if (saved != -1)
            file->procs.setMark(file, saved);
        FT_FileClose(file);
    }
    return isArchive;
}

// FUNCTION: EVNOVA 0x00509bfb
#line 702
unsigned char _FT_IndirectIsChunky(void **handle)
{
    int32_t err;
    const char *sig;
    unsigned char isArchive;
    FTArchiveHeader h;

    err = 0;
    sig = "CHNK";
    isArchive = 0;
    ASSERT(handle != 0);
    if (IndirectGetSize(handle) >= kArchiveHeaderSize) {
        MemoryCopy(&h, *handle, sizeof(h));
        h.headerSize = ATFromBE32(h.headerSize);
        h.tableOffset = ATFromBE32(h.tableOffset);
        h.entrySize = ATFromBE32(h.entrySize);
        h.entryCount = ATFromBE32(h.entryCount);
        if (IsSignature(h.signature, sig) && h.headerSize >= kArchiveHeaderSize
            && !(IndirectGetSize(handle) < h.tableOffset + h.entrySize * h.entryCount))
            isArchive = 1;
    }
    return isArchive;
}

// FUNCTION: EVNOVA 0x00509d74
#line 740
int32_t _FT_FileUpdateRefCount(FTFile *file, int32_t delta)
{
    int32_t err;
#ifdef AT_DEBUG
    char text[256];
#endif

    err = 0;
    ASSERT(file != 0);

    ASSERT_STATE(file->refCount + delta >= 0);
#ifdef AT_DEBUG
    if (file->traced)
#line 761
        TRACE_MSG(StringFormatSafe(text, sizeof(text), "REFCOUNT: 0x%8.8lX %s%ld", file, delta > 0 ? "+" : "", delta));
#endif
    file->refCount += delta;
    return file->refCount;
}

#define kExt(a, b, c, d) (((ULong)(a) << 24) | ((ULong)(b) << 16) | \
                          ((ULong)(c) << 8) | (ULong)(d))

#define kPreferred 1
#define kTypeMapCount 19
#define kTypeMapResource 'FMap'

ULong _FT_Suffix2Value(const char *name);

// FUNCTION: EVNOVA 0x00509d87
void **_FT_FileTypesCreate(void)
{
    int32_t err = 0;
#if NOVA_VER > 10000
    void **h = 0;
#else
    void **h;
#endif
    FileTypeMap map[kTypeMapCount] = {
        { 'TEXT', 'ttxt', kExt('t', 'x', 't', 0), 1 },
        { 'TEXT', 'ttxt', kExt('t', 'e', 'x', 't'), 0 },
        { 'TEXT', 'CWIE', kExt('c', 0, 0, 0), 0 },
        { 'TEXT', 'CWIE', kExt('c', 'p', 0, 0), 0 },
        { 'TEXT', 'CWIE', kExt('c', 'p', 'p', 0), 0 },
        { 'TEXT', 'CWIE', kExt('h', 0, 0, 0), 0 },
        { 'TEXT', 'CWIE', kExt('h', 'p', 0, 0), 0 },
        { 'TEXT', 'CWIE', kExt('h', 'p', 'p', 0), 0 },
        { 'PNGf', 'ogle', kExt('p', 'n', 'g', 0), 1 },
        { 'PNG ', 'ogle', kExt('p', 'n', 'g', 0), 0 },
        { 'GIFf', 'ogle', kExt('g', 'i', 'f', 0), 1 },
        { 'GIF ', 'ogle', kExt('g', 'i', 'f', 0), 0 },
        { 'JPEG', 'ogle', kExt('j', 'p', 'g', 0), 1 },
        { 'JPEG', 'ogle', kExt('j', 'p', 'e', 'g'), 0 },
        { 'BMPf', 'ogle', kExt('b', 'm', 'p', 0), 1 },
        { 'BMP ', 'ogle', kExt('b', 'm', 'p', 0), 0 },
        { 'PICT', 'ttxt', kExt('p', 'c', 't', 0), 1 },
        { 'PICT', 'ttxt', kExt('p', 'i', 'c', 't'), 0 },
        { '????', '????', 0, 0 }
    };

#line 978
    THROW_IF((h = IndirectAllocate(sizeof(map))) == 0, kATErrNoMemory);
    MemoryCopy(*h, map, sizeof(map));
#if TARGET_OS_MAC
    {
        Handle prefs;
        unsigned char began;
        ICInstance instance;
        ICAttr attr;
        int32_t pos;
        int32_t count;
        int32_t index;
        FileTypeMap entry;
        ProcessInfoRec info;
        ProcessSerialNumber process = { 0, kCurrentProcess };
        Str255 name;
        FSSpec appSpec;
        Str255 key;
        ICMapEntry mapEntry;

        instance = 0;
        began = 0;
#line 1000
        THROW_IF((prefs = NewHandle(0)) == 0, kATErrNoMemory);
        MemoryClear(&info, sizeof(ProcessInfoRec));
        info.processInfoLength = sizeof(ProcessInfoRec);
        info.processName = name;
        info.processAppSpec = &appSpec;
        if (GetProcessInformation(&process, &info) != 0)
            info.processSignature = 'CWIE';

#if !TARGET_API_MAC_CARBON && TARGET_RT_MAC_CFM
        if (ICStart != (void *)kUnresolvedCFragSymbolAddress)
#endif
        {
            err = ICStart(&instance, info.processSignature);
            if (err != 0) {

                TRACE_TEXT(err, "Unable to load Internet Config -- ignoring");
                err = 0;
                goto closed;
            }
#if !TARGET_API_MAC_CARBON
            err = ICFindConfigFile(instance, 0, 0);
            if (err != 0) {
                err = 0;
                goto closed;
            }
#endif
            err = ICBegin(instance, icReadOnlyPerm);
            if (err != 0) {
#line 1025
                TRACE_TEXT(err, "Unable to begin Internet Config -- ignoring");
                err = 0;
                goto closed;
            }
            PStringCopy(key, kICMapping);
            began = 1;
            err = ICFindPrefHandle(instance, key, &attr, prefs);
            if (err != 0) {
#line 1040
                TRACE_TEXT(err, "Unable to load IC mappings -- ignoring");
                err = 0;
                goto closed;
            }
            if (ICCountMapEntries(instance, prefs, &count) == 0) {
                for (index = 1, pos = 0; index <= count && err == 0; index++) {
                    if (ICGetIndMapEntry(instance, prefs, index, &pos, &mapEntry) == 0) {
                        entry.type = mapEntry.fileType;
                        entry.creator = mapEntry.fileCreator;
                        entry.extension = _FT_Suffix2Value(P2CString(mapEntry.extension));
                        entry.preferred = 1;
                        err = IndirectInsertData(h, &entry, sizeof(FileTypeMap));
                    }
                }
            }
        }
closed:
        if (instance != 0) {
            if (began)
                ICEnd(instance);
            ICStop(instance);
            instance = 0;
        }
        if (prefs != 0)
            DisposeHandle(prefs);
#line 1077
        THROW_ERR(err);
        SLDisable();
        if ((prefs = Get1Resource(kTypeMapResource, 0)) != 0) {
            HLock(prefs);
            if (GetHandleSize(prefs) % sizeof(FileTypeMap) != 0)
#line 1087
                TRACE_MSG("Unexpected 'FMap' resource -- ignoring");
            else
                err = IndirectInsertData(h, *prefs, GetHandleSize(prefs));
            ReleaseResource(prefs);
        }
        SLEnable();
#line 1096
        THROW_ERR(err);
    }
#endif
done:
    if (err != 0) {
        IndirectDeallocate(h);
        h = 0;
    }
    return h;
}

// FUNCTION: EVNOVA 0x00509ded
void _FT_FileTypesLookup(const char *name, ULong type, FileTypeMap *entry)
{
    int32_t err;
    ULong extension;
    const char *suffix;
    ULong i;
    ULong count;

    err = 0;
#if NOVA_VER > 10000
    extension = 0;
#endif
    suffix = 0;
#line 1121
    ASSERT(entry != 0);


    ASSERT(name == 0 || !(IsSpecID(name) || _FT_PathLookup((FolderSpec **)name)));


    ASSERT_STATE(gFT_FileTypes != 0);

    ASSERT_STATE(IndirectGetSize((void **)gFT_FileTypes) != 0);
    extension = _FT_Suffix2Value(name);
    if (extension != 0) {
        count = IndirectGetSize((void **)gFT_FileTypes) / sizeof(FileTypeMap);
        for (i = 0; i < count; i++)
            if (extension == (*gFT_FileTypes)[i].extension && ((*gFT_FileTypes)[i].preferred & kPreferred))
                break;
        if (i == count)
            for (i = 0; i < count; i++)
                if (extension == (*gFT_FileTypes)[i].extension)
                    break;
        if (i == count)
            i = count - 1;
    } else {
        count = IndirectGetSize((void **)gFT_FileTypes) / sizeof(FileTypeMap);
        for (i = 0; i < count; i++)
            if (type == (*gFT_FileTypes)[i].type && ((*gFT_FileTypes)[i].preferred & kPreferred))
                break;
        if (i == count)
            for (i = 0; i < count; i++)
                if (type == (*gFT_FileTypes)[i].type)
                    break;
        if (i == count)
            i = count - 1;
    }
    *entry = (*gFT_FileTypes)[i];
}

// FUNCTION: EVNOVA 0x00509f08
#line 1164
ULong _FT_Suffix2Value(const char *name)
{
    int32_t err;
    ULong code;
    const char *s;
    ULong i;

    err = 0;
    code = 0;
    s = 0;
    ASSERT(name == 0 || !(IsSpecID(name) || _FT_PathLookup((FolderSpec **)name)));
    if (name != 0 && name[0] != 0) {
        for (s = name; (s = StringFindDelimiter(s, ".")) != 0; name = s++)
            ;
        if (*name == '.')
            name++;
        for (i = 0; i < 4 && name[i] != 0; i++) {
            ((char *)&code)[3 - i] = name[i] + (name[i] >= 'A' && name[i] <= 'Z' ? 0x20 : 0); /* BUG: right on a little-endian machine alone */
        }
    }
    return code;
}

// FUNCTION: EVNOVA 0x00509fa2
unsigned char _FT_IsIndirectBusy(void *handle)
{
    return AsByte(_FT_IsBufferOpen(handle));
}
