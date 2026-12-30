// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* the file tool: its opening and closing, and its public calls */
#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#if !TARGET_OS_MAC
#include "macport.h"
#include "win32.h"
#endif
#include "atfiletool.h"

#define kArchiveType 'CHNK'
#if !TARGET_OS_MAC
#define IsVolumeID(spec) ((int32_t)(spec) >= 1 && (int32_t)(spec) <= kVolumeIndexMax)
#define kIterateArchives 4 /* FT_FileIterate: an archive counts as a file */
#endif

FTProcs gFT_FileHooks;                                 /* 0x0086e868 */
FTProcs gFT_ChunkHooks;                                /* 0x0086fa98 */
FTProcs gFT_BufferHooks;                               /* 0x0086dc70 */
#ifdef AT_DEBUG
unsigned char gFT_Closing;
#endif
FileTypeMap **gFT_FileTypes;                            /* 0x00870930 */
FTLink gFT_FileList;                                    /* 0x00870138 open files */
FolderSpec **gFT_PathList;                              /* 0x008701b4 registered specs */
FolderSpec **gFT_Path;                                  /* 0x008700f8 */
unsigned char gFT_Open;                                 /* 0x00870e08 */
#if NOVA_VER > 10008
static unsigned char gRT3_IsRegisteredData;
unsigned char *gRT3_IsRegisteredPtr2 = &gRT3_IsRegisteredData;
#endif
#if !TARGET_OS_MAC
void *gFT_CopyBuffer;
ULong gFT_CopyLength;
#endif

// FUNCTION: EVNOVA 0x004da12a
#line 61
AT_FUNC int32_t FT_Open(void)
{
    int32_t err;

    err = 0;
    if (!gFT_Open) {
        THROW_ERR_AS_TEXT(PlatformOpen(), err, "Error opening Platform library");
        if (gIndirectBusy == 0)
            gIndirectBusy = _FT_IsIndirectBusy;
        SystemSetQuitProc(FT_Close);

        gFT_FileHooks.read = _FT_FileRead;
        gFT_FileHooks.write = _FT_FileWrite;
        gFT_FileHooks.getEOF = _FT_FileGetEOF;
        gFT_FileHooks.setEOF = _FT_FileSetEOF;
        gFT_FileHooks.getMark = _FT_FileGetMark;
        gFT_FileHooks.setMark = _FT_FileSetMark;

        gFT_ChunkHooks.read = _FT_ChunkRead;
        gFT_ChunkHooks.write = _FT_ChunkWrite;
        gFT_ChunkHooks.getEOF = _FT_ChunkGetEOF;
        gFT_ChunkHooks.setEOF = _FT_ChunkSetEOF;
        gFT_ChunkHooks.getMark = _FT_ChunkGetMark;
        gFT_ChunkHooks.setMark = _FT_ChunkSetMark;

        gFT_BufferHooks.read = _FT_BufferRead;
        gFT_BufferHooks.write = _FT_BufferWrite;
        gFT_BufferHooks.getEOF = _FT_BufferGetEOF;
        gFT_BufferHooks.setEOF = _FT_BufferSetEOF;
        gFT_BufferHooks.getMark = _FT_BufferGetMark;
        gFT_BufferHooks.setMark = _FT_BufferSetMark;

#line 96
        THROW_IF((gFT_Path = (FolderSpec **)IndirectAllocate(kFolderSpecSize)) == 0, kATErrNoMemory);
        MemoryClear(*gFT_Path, kFolderSpecSize);
        THROW_ERR(_FT_PathGoTo(gFT_Path, kFolderApplication));



        THROW_IF((gFT_FileTypes = (FileTypeMap **)_FT_FileTypesCreate()) == 0, kATErrNoMemory);
#if NOVA_VER > 10008
        THROW_IF((gRT3_IsRegisteredPtr2 = MemoryAllocate(4)) == 0, kATErrNoMemory);
        gRT3_IsRegisteredPtr2 = gRT3_IsRegisteredPtr2 + 3; /* the last of the four; the others get noise */
        *gRT3_IsRegisteredPtr2 = gRT3_IsRegisteredData;
        gRT3_IsRegisteredData = 0;
#endif
        gFT_Open = 1;

    }
done:
    if (err != 0)
        FT_Close();
    return err;
}

/* nobody calls it; that it checks a state is known from 1.0.0's strings, gFT_Open is our reading */
#line 130
void FT_Idle(void)
{
    int32_t err;

    err = 0;
    ASSERT_STATE(gFT_Open);
}

// FUNCTION: EVNOVA 0x004da2ad
#line 138
void FT_Close(void)
{
    int32_t err;
    FTFile *file;
    FolderSpec **folder;

    err = 0;
    file = 0;
    folder = 0;
    if (gFT_Path != 0) {
        _FT_PathDispose(gFT_Path);
        gFT_Path = 0;
    }
    if (gFT_FileTypes != 0) {
        IndirectDeallocate((void **)gFT_FileTypes);
        gFT_FileTypes = 0;
    }

    while ((folder = gFT_PathList) != 0)
        _FT_PathDispose(folder);

#ifdef AT_DEBUG
    TRACE_IF_TEXT(gFT_FileList.next != 0, 0, "FT_Close shouldn't have to close files for your lazy punk ass");
    gFT_Closing = 1;
#endif
    while ((file = gFT_FileList.next) != 0)
        FT_FileClose(file);
#ifdef AT_DEBUG
    gFT_Closing = 0;
#endif

#if NOVA_VER > 10008
    if (gRT3_IsRegisteredPtr2 != 0 && gRT3_IsRegisteredPtr2 != &gRT3_IsRegisteredData) {
        gRT3_IsRegisteredData = *gRT3_IsRegisteredPtr2;
        gRT3_IsRegisteredPtr2 -= 3;
        MemoryDeallocate(gRT3_IsRegisteredPtr2);
        gRT3_IsRegisteredPtr2 = &gRT3_IsRegisteredData;
    }
#endif

    if (gIndirectBusy == _FT_IsIndirectBusy)
        gIndirectBusy = 0;
    gFT_Open = 0;
}

#if !TARGET_OS_MAC
/* `path' starts at the first folder; `percent' of the walk is done; `depth' folders lie above */
typedef int32_t (*FTIterateProc)(FolderSpec **where, const char *path, FTFileInfo *info, ULong percent,
                                 ULong depth, void *arg);

int32_t FT_FileIndex(FolderSpec **where, ULong index, FTFileInfo *info, unsigned char flags);
int32_t _FT_DynamicPreflight(void **name, const char *text, ULong *offset);
int32_t _FT_FileIterate(FolderSpec **spec, FolderSpec **copy, FTIterateProc proc, void *arg, ULong flags,
                        void **stack, void **name, ULong count, ULong *progress, ULong total);
#endif

// FUNCTION: EVNOVA 0x004da370
#line 191
AT_FUNC int32_t FT_PathCreate(void *where, const char *name, FolderSpec ***result)
{
    int32_t err;
    FolderSpec **spec;

    err = 0;
    spec = 0;
    ASSERT_STATE(result != 0);


    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(gFT_Path != 0);
    *result = 0;
#if NOVA_VER <= 10003
    if ((int32_t)where >= kFolderFirst && (int32_t)where <= kFolderApplication &&
        (name == 0 || *name == 0)) {
#else
    if ((int32_t)where >= kFolderFirst && (int32_t)where <= kFolderApplication &&
        (int32_t)name != kParentFolder && (name == 0 || *name == 0)) {
#endif
        *result = where;
    } else {
#line 214
        THROW_ERR(_FT_PathModify(gFT_Path, where, &spec, 0));

        THROW_ERR(_FT_PathModify(spec, name, 0, 0));
        _FT_PathInsert(spec);
        *result = spec;
        spec = 0;
    }
done:
    if (spec != 0)
        _FT_PathDispose(spec);
    return err;
}

// FUNCTION: EVNOVA 0x004da40f
#line 235
AT_FUNC int32_t FT_PathCurrent(const char *first, const char *second)
{
    int32_t err;

    err = 0;
    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(gFT_Path != 0);


    THROW_ERR(_FT_PathModify(gFT_Path, first, 0, 0));

    THROW_ERR(_FT_PathModify(gFT_Path, second, 0, 0));
done:
    return err;
}

// FUNCTION: EVNOVA 0x004da450
#line 256
AT_FUNC void FT_PathDispose(FolderSpec **spec)
{
    int32_t err;

    err = 0;
    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(gFT_Path != 0);
#line 266
    THROW_IF(!IsSpecID(spec) && !_FT_PathLookup(spec), kATErrNotFound);
    _FT_PathDispose(spec);
done:
    ;
}

#if !TARGET_OS_MAC
/* `where' or, if that is missing, `name' may be a volume's number */
int32_t FT_PathToString(FolderSpec **where, const char *name, char *out, ULong size)
{
    int32_t err;
    FolderSpec **spec;
    unsigned char append;

    err = 0;
    spec = 0;
    append = 0;
    ASSERT(out != 0);
    ASSERT(size != 0);
    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(gFT_Path != 0);
    if (IsVolumeID(where) && name == 0) {
        THROW_ERR(_FT_PathModify(gFT_Path, 0, &spec, 0));
        err = _FT_PathGoToVolume(spec, (ULong)where);
        if (err == 0)
            THROW_ERR(_FT_PathGetString(spec, out, size));
    } else if (where == 0 && IsVolumeID(name)) {
        THROW_ERR(_FT_PathModify(gFT_Path, 0, &spec, 0));
        err = _FT_PathGoToVolume(spec, (ULong)name);
        if (err == 0)
            THROW_ERR(_FT_PathGetString(spec, out, size));
    } else {
        THROW_ERR(_FT_PathModify(gFT_Path, where, &spec, 0));
        if (IsSpecID(name) || _FT_PathLookup((FolderSpec **)name))
            THROW_ERR(_FT_PathModify(spec, name, 0, 0));
        else
            append = 1;
        *out = 0;
        THROW_ERR(_FT_PathGetString(spec, out, size));
        if (append) {
            if (*name != '/')
                StringAppendSafe(out, "/", size);
            StringAppendSafe(out, name, size);
        }
    }
done:
    if (spec != 0)
        _FT_PathDispose(spec);
    if (err != 0)
        *out = 0;
    return err;
}
#endif

// FUNCTION: EVNOVA 0x004da480
#line 453
AT_FUNC int32_t FT_FileCreate(int32_t where, FTFileInfo *info)
{
    int32_t err;
    ULong entries;
    char leaf[256];
    FTFile *archive;
    FTFile *file;
    FolderSpec **spec;
    FTFileInfo copy;

    err = 0;
    entries = kArchiveDefaultEntries;
    archive = 0;
    file = 0;
    spec = 0;
    ASSERT(info != 0);
    ASSERT(info->name[0] != 0);


    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(gFT_Path != 0);
#line 477
    THROW_ERR(_FT_PathModify(gFT_Path, (void *)where, &spec, 0));
    if (IS_FILE_SPEC(spec) || HAS_NAMES(spec)) {
#line 483
        THROW_ERR(_FT_PathModify(spec, info, 0, 0));

        THROW_ERR(_FT_ChunkOpenPath(spec, 1, 1, 0, &archive, leaf));
        THROW_ERR(_FT_ChunkCreate(archive, info));
    } else if (_FT_IsPathAFile(spec)) {
#line 491
        THROW_ERR(_FT_ChunkOpenPath(spec, 1, 0, 0, &archive, 0));
        THROW_ERR(_FT_ChunkCreate(archive, info));
    } else if (info->flags[kFTInfoArchive]) {
        if (info->flags[kFTInfoFolder] && info->size != 0 && info->size <= kArchiveMaxEntries)
            entries = info->size;
        copy = *info;
        copy.flags[kFTInfoArchive] = 0;
        copy.flags[kFTInfoFolder] = 0;
        copy.size = 0;
        copy.type = kArchiveType;
#if TARGET_OS_MAC
        copy.creator = kArchiveType;
#endif
#line 513
        THROW_ERR(_FT_FileCreate(spec, &copy));
        if (HAS_NAMES(spec)) {
#line 518
            THROW_ERR(_FT_ChunkOpenPath(spec, 1, 0, 0, &archive, 0));
            THROW_ERR(_FT_ChunkFormat(archive, entries));
        } else {


            THROW_ERR(_FT_FileOpenWrapper(spec, 1, &file));
            THROW_ERR(_FT_ChunkFormat(file, entries));
        }
    } else {

        THROW_ERR(_FT_FileCreate(spec, info));
    }
done:
    if (archive != 0)
        FT_FileClose(archive);
    if (file != 0) {
        FT_FileFlush(file);
        FT_FileClose(file);
        if (err != 0)
            _FT_FileDelete(spec);
    }
    if (spec != 0)
        _FT_PathDispose(spec);
    return err;
}

// FUNCTION: EVNOVA 0x004da738
#line 548
AT_FUNC int32_t FT_FileDelete(int32_t where, const char *name)
{
    int32_t err;
    char leaf[256];
    FTFile *archive;
    FTFile *file;
    FolderSpec **spec;

    err = 0;
    archive = 0;
    file = 0;
    spec = 0;
    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(gFT_Path != 0);
#line 565
    THROW_ERR(_FT_PathModify(gFT_Path, (void *)where, &spec, 0));
    THROW_ERR(_FT_PathModify(spec, name, 0, 0));
#line 570
    THROW_IF_TEXT(IS_FILE_SPEC(spec) && !HAS_NAMES(spec), kFTErrIsRoot, "Can't delete root of virtual filesystem");
    if (HAS_NAMES(spec)) {
#line 576
        THROW_ERR(_FT_ChunkOpenPath(spec, 1, 1, 0, &archive, leaf));
        THROW_ERR(_FT_ChunkDelete(archive, leaf));
    } else {
#if NOVA_VER > 10003
        FTFile *open;
        FolderSpec **s;

        open = 0;
        s = 0;
        if ((open = _FT_IsFileOpen(spec)) != 0) {
            for (s = gFT_PathList; s != 0; s = (*s)->next) {
                if (open == (*s)->archive) {
                    FT_FileClose(open);
                    (*s)->archive = 0;
                }
            }
        }
#endif
#line 579
        THROW_ERR(_FT_FileDelete(spec));
    }
done:
    if (archive != 0)
        FT_FileClose(archive);
    if (file != 0) {
        FT_FileFlush(file);
        FT_FileClose(file);
    }
    if (spec != 0)
        _FT_PathDispose(spec);
    return err;
}

// FUNCTION: EVNOVA 0x004da8c8
#line 597
AT_FUNC int32_t FT_FileGetFlags(int32_t where, const char *name, FTFileInfo *info, unsigned char flags)
{
    int32_t err;
    unsigned char probe;
    char leaf[256];
    FTFile *archive;
    FTFile *file;
    FolderSpec **spec;

    err = 0;
    archive = 0;
    file = 0;
    spec = 0;
    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(gFT_Path != 0);
    if (info != 0)
        MemoryClear(info, sizeof(FTFileInfo));
    probe = info != 0 ? false : true;
    if ((err = _FT_PathModify(gFT_Path, (void *)where, &spec, probe)) != 0) {
#line 622
        THROW_IF_TEXT(!probe || err != kFTErrFileNotFound, err, 0);
        goto done;
    }
    if ((err = _FT_PathModify(spec, name, 0, probe)) != 0) {
        THROW_IF_TEXT(!probe || err != kFTErrFileNotFound, err, 0);
        goto done;
    }
    if (HAS_NAMES(spec)) {
#if NOVA_VER <= 10003
#line 634
        THROW_ERR(_FT_ChunkOpenPath(spec, 1, 1, 0, &archive, leaf));
#else
        THROW_ERR(_FT_ChunkOpenPath(spec, 0, 1, 0, &archive, leaf));
#endif
        err = _FT_ChunkGetFlags(archive, leaf, 0, info, spec);
    } else if (IS_FILE_SPEC(spec)) {
        if (info != 0) {
            StringCopy(info->name, "_Virtual_");
            info->flags[kFTInfoReadable] = 1;
            info->flags[kFTInfoWritable] = (*spec)->file->mode;
            info->flags[kFTInfoFolder] = 1;
            info->flags[kFTInfoHidden] = 0;
            info->flags[kFTInfoArchive] = 1;
            info->size = 0;
            info->created = 0;
            info->modified = 0;
#if NOVA_VER <= 10003
            THROW_ERR(_FT_ChunkOpenPath(spec, 1, 0, 0, &archive, 0));
#else
            THROW_ERR(_FT_ChunkOpenPath(spec, 0, 0, 0, &archive, 0));
#endif
#line 653
            THROW_ERR(_FT_ChunkGetCount(archive, 0, &info->size));
        }
    } else {
        err = _FT_FileGetFlags(spec, info, flags);
    }
#line 662
    THROW_IF_TEXT(info == 0 && err != 0 && err != kFTErrFileNotFound, err, 0);
    THROW_IF_TEXT(info != 0 && err != 0, err, 0);
done:
    if (archive != 0)
        FT_FileClose(archive);
    if (file != 0) {
        FT_FileFlush(file);
        FT_FileClose(file);
    }
    if (spec != 0)
        _FT_PathDispose(spec);
    return err;
}

#if TARGET_OS_MAC
#line 682
AT_FUNC int32_t FT_FileSetFlags(int32_t where, const char *name, FTFileInfo *info)
{
    int32_t err;
    FTFile *archive;
    FTFile *file;
    FolderSpec **spec;
    char leaf[256];

    err = 0;
    archive = 0;
    file = 0;
    spec = 0;
    ASSERT(info != 0);

    ASSERT(info->name[0] != 0);


    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(gFT_Path != 0);
#line 704
    THROW_ERR(_FT_PathModify(gFT_Path, (void *)where, &spec, 0));
    THROW_ERR(_FT_PathModify(spec, name, 0, 0));
#line 709
    THROW_IF_TEXT(IS_FILE_SPEC(spec) && !HAS_NAMES(spec), kFTErrIsRoot, "Can't modify root of virtual filesystem");
    if (HAS_NAMES(spec)) {
#line 715
        THROW_ERR(_FT_ChunkOpenPath(spec, 1, 1, 0, &archive, leaf));
        THROW_ERR(_FT_ChunkSetFlags(archive, leaf, info));
    } else {
        THROW_ERR(_FT_FileSetFlags(spec, info));
    }
done:
    if (archive != 0)
        FT_FileClose(archive);
    if (file != 0) {
        FT_FileFlush(file);
        FT_FileClose(file);
    }
    if (spec != 0)
        _FT_PathDispose(spec);
    return err;
}
#endif

#if TARGET_API_MAC_CARBON
int32_t FT_FileIndex(int32_t where, ULong index, FTFileInfo *info, unsigned char flags)
{
    int32_t err;
    FTFile *file;
    FolderSpec **spec;

    file = 0;
    spec = 0;
    THROW_ERR(_FT_PathModify(gFT_Path, (void *)where, &spec, 0));
    if (IS_FILE_SPEC(spec) || HAS_NAMES(spec) || _FT_IsPathAFile(spec)) {
        THROW_ERR(_FT_ChunkOpenPath(spec, 0, 0, 0, &file, 0));
        err = _FT_GetIndexedChunk(file, index, info, spec);
    } else {
        err = _FT_FileIndex(spec, index, info, 0, flags);
    }
done:
    if (file != 0)
        FT_FileClose(file);
    if (spec != 0)
        _FT_PathDispose(spec);
    return err;
}
#endif

#if !TARGET_OS_MAC
/* calls `proc' for the folder itself and for each file and folder in it */
int32_t FT_FileIterate(FolderSpec **where, FTIterateProc proc, void *arg, ULong flags)
{
    int32_t err;
    FolderSpec **spec;
    FolderSpec **copy;
    FolderSpec **saved;
    FolderSpec **base;
    void **name;
    void **stack;
    ULong offset;
    ULong progress;
    ULong count;
    ULong total;
    ULong i;
    FTFileInfo info;
    FTFileInfo entry;

    err = 0;
    spec = 0;
    copy = 0;
    saved = 0;
    base = 0;
    name = 0;
    stack = 0;
    progress = 0;
    total = 0;
    ASSERT(proc != 0);
    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(gFT_Path != 0);
    ASSERT_STATE(gFT_CopyBuffer == 0);
    THROW_ERR(FT_PathCreate(0, 0, &saved));
    THROW_ERR(FT_PathCreate(where, 0, &base));
    THROW_ERR(FT_FileGetFlags((int32_t)where, 0, &info, flags & kIterateArchives ? 0 : 1));
    if (info.flags[kFTInfoArchive] == 0 || !(flags & kIterateArchives)) {
        entry = info;
        THROW_ERR(proc(where, "", &entry, 0, 0, arg));
    }
    if (info.flags[kFTInfoFolder] != 0
        && (info.flags[kFTInfoArchive] == 0 || !(flags & kIterateArchives))) {
        THROW_ERR(_FT_PathModify(gFT_Path, where, &spec, 0));
        _FT_PathInsert(spec);
        THROW_ERR(_FT_PathModify(spec, 0, &copy, 0));
        _FT_PathInsert(copy);
        count = info.size;
        for (i = 0; i < count; i++) {
            entry = info;
            THROW_ERR(FT_FileIndex(spec, i, &entry, flags & kIterateArchives ? 0 : 1));
            /* BUG: reads the folder's own record, not the entry's */
            total += info.flags[kFTInfoFolder] != 0 ? info.size + 1 : 1;
        }
        THROW_IF((stack = IndirectAllocate(0)) == 0, kATErrNoMemory);
        THROW_IF((name = IndirectAllocate(0)) == 0, kATErrNoMemory);
        THROW_ERR(_FT_DynamicPreflight(name, "", &offset));
        THROW_ERR(_FT_FileIterate(spec, copy, proc, arg, flags, stack, name, count, &progress, total));
    }
done:
    if (spec != 0)
        _FT_PathDispose(spec);
    if (copy != 0)
        _FT_PathDispose(copy);
    if (base != 0)
        _FT_PathDispose(base);
    if (stack != 0)
        IndirectDeallocate(stack);
    if (name != 0)
        IndirectDeallocate(name);
    if (gFT_CopyBuffer != 0) {
        MemoryDeallocate(gFT_CopyBuffer);
        gFT_CopyBuffer = 0;
        gFT_CopyLength = 0;
    }
    if (saved != 0) {
        FT_PathCurrent((const char *)saved, 0);
        FT_PathDispose(saved);
    }
    return err;
}

int32_t FT_FileOpenConsole(const char *prompt, unsigned char folder, const ULong *types,
                           FolderSpec ***result, char *name)
{
    int32_t err;
    FolderSpec **spec;
    char leaf[256];

    err = 0;
    spec = 0;
    ASSERT(result != 0);
    ASSERT(folder || name != 0);
    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(gFT_Path != 0);
    *result = 0;
    if (name != 0)
        *name = 0;
    THROW_ERR(_FT_PathModify(gFT_Path, 0, &spec, 0));
    if ((err = _FT_PathOpenConsole(spec, prompt, folder, types, name != 0 ? name : leaf)) == kATErrCancelled)
        goto done;
    THROW_ERR(err);
    *result = spec;
    _FT_PathInsert(spec);
    spec = 0;
done:
    if (spec != 0)
        _FT_PathDispose(spec);
    return err;
}

int32_t FT_FileSaveConsole(const char *prompt, const char *defaultName, unsigned char *replace,
                           FolderSpec ***result, char *name)
{
    int32_t err;
    FolderSpec **spec;

    err = 0;
    spec = 0;
    ASSERT(replace != 0);
    ASSERT(result != 0);
    ASSERT(name != 0);
    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(gFT_Path != 0);
    *replace = 0;
    *result = 0;
    *name = 0;
    THROW_ERR(_FT_PathModify(gFT_Path, 0, &spec, 0));
    if ((err = _FT_PathSaveConsole(spec, prompt, defaultName, replace, name)) == kATErrCancelled)
        goto done;
    THROW_ERR(err);
    *result = spec;
    _FT_PathInsert(spec);
    spec = 0;
done:
    if (spec != 0)
        _FT_PathDispose(spec);
    return err;
}
#endif

// FUNCTION: EVNOVA 0x004daaf0
#line 1201
AT_FUNC int32_t FT_FileOpen(int32_t where, const char *name, unsigned char write, FTFile **result)
{
    int32_t err;
    FTFile *archive;
    FTFile *file;
    FolderSpec **spec;

    err = 0;
    archive = 0;
    file = 0;
    spec = 0;
    ASSERT(result != 0);


    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(gFT_Path != 0);
    *result = 0;
#line 1222
    THROW_ERR(_FT_PathModify(gFT_Path, (void *)where, &spec, 0));
    THROW_ERR(_FT_PathModify(spec, name, 0, 0));
#line 1227
    THROW_IF(IS_FILE_SPEC(spec) && !HAS_NAMES(spec), kFTErrIsRoot);
    if (HAS_NAMES(spec)) {
#line 1232
        THROW_ERR(_FT_ChunkOpenPath(spec, write, 0, 0, result, 0));
    } else {
        THROW_ERR(_FT_FileOpenWrapper(spec, write, result));
    }
done:
    if (spec != 0)
        _FT_PathDispose(spec);
    return err;
}

// FUNCTION: EVNOVA 0x004dabe9
#line 1243
AT_FUNC int32_t FT_FileClose(void *ref)
{
    FTFile *file;
    FTLink *link;
    int32_t err;
#ifdef AT_DEBUG
    char text[1024];
#endif

    file = ref;
    err = 0;
    ASSERT(ref != 0);


    ASSERT_STATE(gFT_Open);

    ASSERT_STATE(file->refCount != 0);
    if (_FT_FileUpdateRefCount(file, -1) == 0) {
        for (link = &gFT_FileList; link->next != 0 && link->next != file; link = &link->next->link)
            ;
#line 1268
        ASSERT_STATE_TEXT(link->next != 0, "No such open file");
        *link = file->link;
        file->link.next = 0;
#ifdef AT_DEBUG
        if (gFT_Closing)
#line 1276
            TRACE_MSG(StringFormatSafe(text, sizeof(text),
                      file->name[0] != 0 ? "Closing file \"%s\"" : "Closing file <unknown>", file->name));
#endif


        if (file->archiveHeader != 0)
            TRACE_ERR(_FT_ChunkClose(file));
        if (file->parent != 0)
#line 1283
            TRACE_ERR(FT_FileClose(file->parent));
        else if (file->memHandle != 0)
#line 1284
            TRACE_ERR(_FT_BufferClose(file));
        else
#line 1285
            TRACE_ERR(_FT_FileClose(file));

        if (err != 0) {
            file->link = gFT_FileList; /* BUG: refCount is 0 now: FT_Close never gets rid of it */
            gFT_FileList.next = file;
        } else {
            MemoryDeallocate(file);
        }
    }
    return err;
}

// FUNCTION: EVNOVA 0x004dac8a
#line 1303
AT_FUNC int32_t FT_FileFlush(void *ref)
{
    FTFile *file;
    int32_t err;

    file = ref;
    err = 0;
    ASSERT(ref != 0);


    ASSERT_STATE(gFT_Open);

    ASSERT_STATE(file->refCount != 0);

    ASSERT_STATE(file->mode != 0);
    if (file->parent != 0)
        THROW_ERR(FT_FileFlush(file->parent));
    else if (file->memHandle != 0)
#line 1320
        THROW_ERR(_FT_BufferFlush(file));
    else
#line 1321
        THROW_ERR(_FT_FileFlush(file));
done:
    return err;
}

// FUNCTION: EVNOVA 0x004daccc
#line 1333
AT_FUNC int32_t FT_FileRead(void *ref, ULong count, void *buffer)
{
    FTFile *file;
    int32_t err;

    file = ref;
    err = 0;
    ASSERT(ref != 0);

    ASSERT(count == 0 || buffer != 0);


    ASSERT_STATE(gFT_Open);

    ASSERT_STATE(file->procs.read != 0);

    ASSERT_STATE(file->refCount != 0);

    ASSERT_STATE(count <= file->size - file->position);


    THROW_IF(count > file->size - file->position, kFTErrPastEnd);


    THROW_ERR(file->procs.read(file, count, buffer));
done:
    return err;
}

// FUNCTION: EVNOVA 0x004dad00
#line 1367
AT_FUNC int32_t FT_FileWrite(void *ref, ULong count, const void *buffer)
{
    FTFile *file;
    int32_t err;
    int32_t result;

    file = ref;
    err = 0;
    result = -1;
    ASSERT(ref != 0);

    ASSERT(count == 0 || buffer != 0);


    ASSERT_STATE(gFT_Open);

    ASSERT_STATE(file->refCount != 0);

    ASSERT_STATE(file->mode != 0);

    ASSERT_STATE(file->procs.write != 0);
#line 1391
    THROW_ERR(file->procs.write(file, count, buffer));
done:
    return err;
}

// FUNCTION: EVNOVA 0x004dad25
#line 1401
AT_FUNC int32_t FT_FileGetEOF(void *ref, ULong *size)
{
    FTFile *file;
    int32_t err;

    file = ref;
    err = 0;
    ASSERT(ref != 0);
    ASSERT(size != 0);


    ASSERT_STATE(gFT_Open);

    ASSERT_STATE(file->refCount != 0);

    ASSERT_STATE(file->procs.getEOF != 0);
#line 1420
    THROW_ERR(file->procs.getEOF(file, size));
done:
    return err;
}

// FUNCTION: EVNOVA 0x004dad42
#line 1431
AT_FUNC int32_t FT_FileSetEOF(void *ref, ULong size)
{
    FTFile *file;
    int32_t err;

    file = ref;
    err = 0;
    ASSERT(ref != 0);


    ASSERT_STATE(gFT_Open);

    ASSERT_STATE(file->refCount != 0);

    ASSERT_STATE(file->mode != 0);

    ASSERT_STATE(file->procs.setEOF != 0);


    THROW_ERR(file->procs.setEOF(file, size));
done:
    return err;
}

// FUNCTION: EVNOVA 0x004dad5f
int32_t FT_FileSetMark(void *ref, ULong position)
{
    FTFile *file;
    int32_t err;

    file = ref;
    err = 0;
    ASSERT(ref != 0);
    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->position <= file->size);
    ASSERT_STATE(file->procs.setMark != 0);
    THROW_IF(file->position > file->size, kFTErrPastEnd); /* BUG: the old mark; position is meant */
    THROW_ERR(file->procs.setMark(file, position));
done:
    return err;
}

// FUNCTION: EVNOVA 0x004dad8b
#line 1523
AT_FUNC int32_t FT_FileLoad(int32_t where, const char *name, ULong maxSize, unsigned char temp,
                            void ***handle)
{
    int32_t err;
    FTFile *file;
    ULong size;

    err = 0;
    file = 0;
    ASSERT(handle != 0);


    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(gFT_Path != 0);
    *handle = 0;
#line 1542
    THROW_ERR(FT_FileOpen(where, name, 0, &file));
    THROW_ERR(FT_FileGetEOF(file, &size));


    THROW_IF(size > maxSize, kATErrNoMemory);


    THROW_IF((*handle = (temp ? IndirectAllocateTempMem : IndirectAllocate)(size)) == 0, kATErrNoMemory);
    IndirectSetLock(*handle, 1);

    THROW_ERR(FT_FileRead(file, size, **handle));
    IndirectSetLock(*handle, 0);
done:
    if (file != 0)
        FT_FileClose(file);
    if (err != 0 && *handle != 0) {
        IndirectDeallocate(*handle);
        *handle = 0;
    }
    return err;
}

#if NOVA_VER <= 10008
// WIN106: 0x004e7e97
AT_FUNC int32_t FT_FileSave(int32_t where, const char *name, unsigned char replace,
                          ULong type, ULong creator, void **handle)
#else
// FUNCTION: EVNOVA 0x004dae5f
int32_t _FT_FileSaveAppend(int32_t where, const char *name, unsigned char replace, unsigned char append,
                  ULong type, ULong creator, void **handle)
#endif
{
    int32_t err;
    unsigned char created;
    unsigned char create;
    unsigned char locked;
    FTFile *file;
#if NOVA_VER > 10008
    ULong size;
#endif
    FileTypeMap map;
    FTFileInfo info;

    err = 0;
    created = 0;
    create = 0;
    locked = 0;
    file = 0;
#if NOVA_VER > 10008
    size = 0;
#endif
#line 1584
    ASSERT(handle != 0);


    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(gFT_Path != 0);
    err = FT_FileGetFlags(where, name, 0, 0);
#line 1593
    THROW_IF_TEXT(err != 0 && err != kFTErrFileNotFound, err, 0);
    if (err == 0) {

#if NOVA_VER <= 10008
        THROW_IF(!replace, kFTErrExists);
#else
        THROW_IF(!replace && !append, kFTErrExists);
#endif
#line 1598
        THROW_ERR(FT_FileGetFlags(where, name, &info, 0));
        if (info.flags[kFTInfoFolder]) {

            THROW_ERR(FT_FileDelete(where, name));
            create = 1;
        }
    } else {
        create = 1;
    }
    if (create) {
        MemoryClear(&info, sizeof(info));
        StringCopy(info.name, name);
        info.flags[kFTInfoReadable] = 1;
        info.flags[kFTInfoWritable] = 1;
        info.flags[kFTInfoFolder] = 0;
        info.flags[kFTInfoHidden] = 0;
        info.flags[kFTInfoArchive] = 0;
        if (_FT_IndirectIsChunky(handle)) {
            info.flags[kFTInfoFolder] = info.flags[kFTInfoArchive] = 1;
            if (creator == 0)
                creator = kArchiveType;
            if (type == 0)
                type = kArchiveType;
        }
        if (type == 0 || creator == 0)
            _FT_FileTypesLookup(info.name, type, &map);
        info.type = type ? type : map.type;
        info.creator = creator ? creator : map.creator;


        THROW_ERR(FT_FileCreate(where, &info));
        created = 1;
    }


    THROW_ERR(FT_FileOpen(where, name, 1, &file));
#if NOVA_VER <= 10008
#line 1634
    THROW_ERR(FT_FileSetEOF(file, IndirectGetSize(handle)));
#else
    if (append) {
        THROW_ERR(FT_FileGetEOF(file, &size));
        THROW_ERR(FT_FileSetMark(file, size));
    }
    size += IndirectGetSize(handle);
    THROW_ERR(FT_FileSetEOF(file, size));
#endif
    locked = IndirectSetLock(handle, 1);
    err = FT_FileWrite(file, IndirectGetSize(handle), *handle);
    IndirectSetLock(handle, locked);
#line 1640
    THROW_ERR(err);
done:
    if (file != 0) {
        if (err != 0)
            FT_FileSetEOF(file, 0);
        FT_FileFlush(file);
        FT_FileClose(file);
    }
    if (err != 0 && created)
        FT_FileDelete(where, name);
    return err;
}

#if NOVA_VER > 10008
// FUNCTION: EVNOVA 0x004db160
AT_FUNC int32_t FT_FileSave(int32_t where, const char *name, unsigned char replace, ULong type, ULong creator,
                          void **handle)
{
    return _FT_FileSaveAppend(where, name, replace, 0, type, creator, handle);
}
#endif

#if !TARGET_OS_MAC
#define kCopyBytes 32768

/* FT_FileIterate's proc for a copy into the folder `to' */
int32_t FT_FileCopyIterator(FolderSpec **where, const char *path, FTFileInfo *info, ULong percent,
                            ULong depth, void *to)
{
    int32_t err;
    FTFile *in;
    FTFile *out;
    ULong size;
    ULong n;

    err = 0;
    in = 0;
    out = 0;
    if (gFT_CopyBuffer == 0) {
        gFT_CopyLength = kCopyBytes;
        THROW_IF((gFT_CopyBuffer = MemoryAllocate(gFT_CopyLength)) == 0, kATErrNoMemory);
    }
    if (info->flags[kFTInfoFolder] != 0 || info->size == 0) {
        THROW_ERR(FT_PathCurrent(to, ""));
        THROW_ERR(FT_FileCreate((int32_t)path, info));
    } else {
        THROW_ERR(FT_PathCurrent((const char *)where, ""));
        THROW_ERR(FT_FileOpen((int32_t)path, info->name, 0, &in));
        THROW_ERR(FT_PathCurrent(to, ""));
        THROW_ERR(FT_FileCreate((int32_t)path, info));
        THROW_ERR(FT_FileOpen((int32_t)path, info->name, 1, &out));
        THROW_ERR(FT_FileGetEOF(in, &size));
        THROW_ERR(FT_FileSetEOF(out, size));
        while (size != 0) {
            n = size > gFT_CopyLength ? gFT_CopyLength : size;
            THROW_ERR(FT_FileRead(in, n, gFT_CopyBuffer));
            THROW_ERR(FT_FileWrite(out, (size > gFT_CopyLength ? gFT_CopyLength : size), gFT_CopyBuffer));
            size -= (size > gFT_CopyLength ? gFT_CopyLength : size);
        }
        THROW_ERR(FT_FileClose(in));
        in = 0;
        THROW_ERR(FT_FileFlush(out));
        THROW_ERR(FT_FileClose(out));
        out = 0;
    }
done:
    if (in != 0)
        FT_FileClose(in);
    if (out != 0)
        FT_FileClose(out);
    return err;
}

// FUNCTION: EVNOVA 0x004db183
AT_FUNC HMODULE FT_GetResFile(void)
{
    return GetModuleHandleA(0);
}

/* macType, the Mac's resource type, and temp, its temporary memory, are ignored here */
// FUNCTION: EVNOVA 0x004db18c
AT_FUNC int32_t FT_ResourceLoad(HMODULE module, ULong id, const char *resType, ULong macType,
                          ULong maxSize, int32_t temp, void ***handle)
{
    int32_t err;
    HRSRC res;
    HGLOBAL data;
    void *bytes;
    ULong size;

    err = 0;
    res = 0;
    data = 0;
    bytes = 0;
    size = 0;
    ASSERT(handle != 0);
    ASSERT(id >> 16 == 0);
    ASSERT(resType != 0);
    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(gFT_Path != 0);
    *handle = 0;
    THROW_IF_AS((res = FindResourceA(module, MAKEINTRESOURCEA(id), resType)) == 0, GetLastError(),
                kFTErrFileNotFound);
    THROW_IF_AS((size = SizeofResource(module, res)) == 0, GetLastError(), kATErrNoMemory);
    THROW_IF(size > maxSize, kATErrNoMemory);
    THROW_IF_AS((data = LoadResource(module, res)) == 0, GetLastError(), kATErrNoMemory);
    THROW_IF_AS((bytes = LockResource(data)) == 0, GetLastError(), kFTErrUnexpected);
#if NOVA_VER <= 10006
    THROW_IF_AS((*handle = IndirectInitialize(bytes, size)) == 0, GetLastError(), kFTErrUnexpected);
#else
    THROW_IF((*handle = IndirectInitialize(bytes, size)) == 0, kATErrNoMemory);
#endif
done:
    return err;
}
#elif NOVA_VER <= 10008
#define kNoResFile          (-1)
#define kFCBWriteAccess     0x0100UL
#define kFCBResourceFork    0x0200UL

/* The application's own resource file: the open resource fork of its file, a writable one first. */
#line 1726
AT_FUNC short FT_GetResFile(void)
{
    static short resFile = kNoResFile;
    ULong pass;
    int32_t err;
    Str255 name;
    FSSpec spec;
    CInfoPBRec pb;
    ProcessInfoRec info;
    FCBPBRec fcb;
    ProcessSerialNumber psn;

    err = 0;
    psn.highLongOfPSN = 0;
    psn.lowLongOfPSN = kCurrentProcess;
    info.processInfoLength = sizeof(ProcessInfoRec);
    info.processName = name;
    info.processAppSpec = &spec;
    THROW_ERR_AS(GetProcessInformation(&psn, &info), kFTErrUnexpected);
    pb.hFileInfo.ioCompletion = 0;
    pb.hFileInfo.ioNamePtr = spec.name;
    pb.hFileInfo.ioVRefNum = spec.vRefNum;
    pb.hFileInfo.ioFDirIndex = 0;
    pb.hFileInfo.ioDirID = spec.parID;
#line 1753
    THROW_ERR_AS(PBGetCatInfoSync(&pb), kFTErrUnexpected);
    if (resFile != kNoResFile) {
        fcb.ioCompletion = 0;
        fcb.ioVRefNum = 0;
        fcb.ioNamePtr = spec.name;
        fcb.ioRefNum = resFile;
        fcb.ioFCBIndx = 0;
        if (PBGetFCBInfoSync(&fcb) != 0 || fcb.ioVRefNum != spec.vRefNum
            || fcb.ioFCBFlNm != pb.hFileInfo.ioDirID)
            resFile = kNoResFile;
    }
    /* BUG: the current file is only tried when the saved one is still good */
    if (resFile != kNoResFile) {
        fcb.ioCompletion = 0;
        fcb.ioVRefNum = 0;
        fcb.ioNamePtr = spec.name;
        fcb.ioRefNum = CurResFile();
        fcb.ioFCBIndx = 0;
        if (PBGetFCBInfoSync(&fcb) == 0 && fcb.ioVRefNum == spec.vRefNum
            && fcb.ioFCBFlNm == pb.hFileInfo.ioDirID)
            resFile = fcb.ioRefNum;
    }
    for (pass = 0; resFile == kNoResFile && pass < 2; pass++) {
        fcb.ioCompletion = 0;
        fcb.ioVRefNum = spec.vRefNum;
        fcb.ioNamePtr = spec.name;
        fcb.ioRefNum = -1;
        fcb.ioFCBIndx = 1;
        while (resFile == kNoResFile && PBGetFCBInfoSync(&fcb) == 0) {
            if ((fcb.ioFCBFlags & kFCBResourceFork) != 0
                && ((fcb.ioFCBFlags & kFCBWriteAccess) != 0 || pass != 0)
                && fcb.ioFCBFlNm == pb.hFileInfo.ioDirID && fcb.ioVRefNum == spec.vRefNum)
                resFile = fcb.ioRefNum;
            fcb.ioFCBIndx++;
        }
    }
done:
    if (resFile == kNoResFile) {
#line 1803
        TRACE_TEXT(0, "Unable to access the default resfile");
        resFile = CurResFile();
    }
    return resFile;
}

#line 1828
AT_FUNC int32_t FT_ResourceLoad(short file, int32_t id, const char *resType, ULong macType,
                          ULong maxSize, unsigned char temp, void ***handle)
{
    int32_t err;
    short saved;
    Handle resource;
    ULong size;

    err = 0;
    saved = kNoResFile;
    resource = 0;
    ASSERT(handle != 0);


    ASSERT(id >= -32768 && id <= 32767);
    ASSERT(macType != 0);
#line 1853
    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(gFT_Path != 0);
    *handle = 0;
    saved = CurResFile();
    UseResFile(file);
#line 1863
    THROW_ERR_AS_TEXT(ResError(), _FT_RemapError(ResError()), 0);
    SetResLoad(false);
    if ((resource = Get1Resource(macType, (short)id)) == 0) {


        THROW_ERR_AS_TEXT(ResError(), _FT_RemapError(ResError()), 0);
        THROW_AS_TEXT(resNotFound, _FT_RemapError(resNotFound), 0);
    }
    size = GetResourceSizeOnDisk(resource);

    THROW_IF(size > maxSize, kATErrNoMemory);
#line 1878
    THROW_IF((*handle = (temp ? IndirectAllocateTempMem : IndirectAllocate)(size)) == 0, kATErrNoMemory);
    IndirectSetLock(*handle, 1);
    ReadPartialResource(resource, 0, **handle, size);
    THROW_ERR_AS_TEXT(ResError(), _FT_RemapError(ResError()), 0);
    IndirectSetLock(*handle, 0);
done:
    if (resource != 0)
        ReleaseResource(resource);
    if (saved != kNoResFile) {
        SetResLoad(true);
        UseResFile(saved);
    }
    return err;
}
#endif

// FUNCTION: EVNOVA 0x004db23e
#line 2017
AT_FUNC int32_t FT_VirtualPathMount(void **handle, unsigned char mode, FolderSpec ***result)
{
    int32_t err;
    FTFile *archive;
    FTFile *file;
    FolderSpec **spec;

    err = 0;
    spec = 0;
    archive = 0;
    file = 0;
    ASSERT(handle != 0);
    ASSERT(result != 0);

    ASSERT(IndirectGetSize(handle) != 0 || mode != 0);


    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(gFT_Path != 0);
    *result = 0;
#line 2042
    THROW_ERR(FT_VirtualFileOpen(handle, mode, &archive));


    if (IndirectGetSize(handle) == 0)
        THROW_ERR(_FT_ChunkFormat(archive, 0));
#line 2051
    THROW_IF((spec = (FolderSpec **)IndirectAllocate(kFolderSpecSize)) == 0, kATErrNoMemory);
    MemoryClear(*spec, kFolderSpecSize);
    (*spec)->file = archive;
    _FT_PathInsert(spec);
    *result = spec;
    spec = 0;
done:
    if (err != 0 && archive != 0)
        FT_FileClose(archive);
    return err;
}

// FUNCTION: EVNOVA 0x004db2f5
#line 2073
AT_FUNC int32_t FT_VirtualFileOpen(void **handle, unsigned char mode, FTFile **result)
{
    int32_t err;

    err = 0;
    ASSERT(handle != 0);
    ASSERT(result != 0);


    ASSERT_STATE(gFT_Open);
    ASSERT_STATE(gFT_Path != 0);
    *result = 0;
#line 2090
    THROW_ERR(_FT_BufferOpenWrapper(handle, mode, result));
done:
    return err;
}
