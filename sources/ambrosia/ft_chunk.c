/* the file tool: files of files, with a CHNK directory of their members */
#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "atfiletool.h"

// FUNCTION: EVNOVA 0x0050be45
int32_t _FT_ChunkFilePreflight(FTFile *file, FTMark *mark)
{
    int32_t err;

    err = 0;
    ASSERT(file != 0);
    ASSERT(mark != 0);
    ASSERT_STATE(file->refCount != 0);
    mark->file = file;
    mark->position = file->position;
    while (file->parent != 0) {
        ASSERT_STATE(file->parent->archiveHeader != 0);

        ASSERT_STATE(file->parent->archiveTable != 0);
        file = file->parent;
    }
    return err;
}

// FUNCTION: EVNOVA 0x0050be68
int32_t _FT_ChunkFilePostflight(FTFile *file, FTMark *mark)
{
    int32_t err;

    err = 0;
    ASSERT(file != 0);
    ASSERT(mark != 0);

    if (mark->file != 0)
        THROW_ERR(mark->file->procs.setMark(mark->file, mark->position));
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050be8a
FTFile *_FT_IsChunkOpen(FTFile *archive, const char *name)
{
    int32_t err;
    FTLink *link;
    ULong index;

    err = 0;
    link = 0;
    ASSERT(archive != 0);
    ASSERT(name != 0);
    ASSERT(name[0] != 0);

    ASSERT_STATE(archive->archiveHeader != 0);
    ASSERT_STATE(archive->archiveTable != 0);
    THROW_IF(!_FT_ChunkLookup(archive, name, &index, 0), kFTErrFileNotFound);
    for (link = &gFT_FileList; link->next != 0; link = &link->next->link) {
        if (link->next->parent == archive && link->next->index == index)
            break;
    }
done:
    return link != 0 ? link->next : 0;
}

// FUNCTION: EVNOVA 0x0050beeb
int32_t _FT_ChunkOpenPath(FolderSpec **spec, unsigned char write, unsigned char toLast,
                  unsigned char mustBeArchive, FTFile **result, char *leaf)
{
    int32_t err;
    FTFile *parent;
    unsigned char locked;
    ULong offset, limit;
    unsigned char *name;
    ULong saved;
    FTFile *root;
    char cname[256];
    ULong index;
    ULong flags;

    err = 0;
    locked = 0;
    saved = -1;
    parent = 0;
    root = 0;
    ASSERT(spec != 0);
    ASSERT(result != 0);

    ASSERT(!toLast || leaf != 0);
    *result = 0;
    if (leaf != 0)
        leaf[0] = 0;
    locked = IndirectSetLock((void **)spec, 1);
    THROW_ERR(_FT_FileOpenWrapper(spec, write, &root));
    if (root->archiveHeader == 0) {
        if (mustBeArchive && !_FT_FileIsChunky(spec, 0)) {
            err = kFTErrBadChunk;
            goto done;
        }
        THROW_ERR(_FT_ChunkLoad(root));
    }
    THROW_IF(write && root->mode == 0, kFTErrPermission);

    THROW_ERR(root->procs.getMark(root, &saved));
    limit = IndirectGetSize((void **)spec) - 2;
    *result = root;
    offset = 0;
    while ((offset = _FT_PathWalk(spec, offset)) != 0) {
        name = (unsigned char *)*spec + offset;
        FTP2CStringCopy(cname, name);
        parent = *result;
        *result = 0;
        if (toLast && offset + name[0] >= limit) {
            if (leaf != 0)
                _FT_PathNameOutput(leaf, name);
            *result = parent;
            break;
        } else if ((*result = _FT_IsChunkOpen(parent, cname)) != 0) {
            /* BUG: the reference the previous step took on the parent is never dropped */
            _FT_FileUpdateRefCount(*result, 1);
        } else {
            THROW_IF((*result = MemoryAllocate(sizeof(FTFile))) == 0, kATErrNoMemory);
            FTMemoryClear(*result, sizeof(FTFile));
            THROW_IF(!_FT_ChunkLookup(parent, cname, &index, 0), kFTErrFileNotFound);
            flags = ATSwap32(ArchiveEntry(parent, index)->flags);
            err = _FT_ChunkOpen(parent, *result, cname, write, flags & (1 << kFTInfoFolder));
            if (err != 0) {
                THROW_IF_AS(_FT_PathWalk(spec, offset) != 0, err, kFTErrPathNotFound);
                THROW_TEXT(err, 0);
            }

            ASSERT_STATE((*result)->procs.read != 0 && (*result)->procs.write != 0
                         && (*result)->procs.getMark != 0 && (*result)->procs.setMark != 0
                         && (*result)->procs.getEOF != 0 && (*result)->procs.setEOF != 0);
            (*result)->link.next = gFT_FileList.next;
            gFT_FileList.next = *result;
            _FT_FileUpdateRefCount(*result, 1);
        }
    }
done:
    if (root != 0 && saved != -1)
        root->procs.setMark(root, saved);
    IndirectSetLock((void **)spec, locked);
    if (err != 0) {
        if (*result != 0) {
            MemoryDeallocate(*result);
            *result = 0;
        }
        if (parent != 0)
            FT_FileClose(parent);
        else if (root != 0)
            FT_FileClose(root);
    }
    return err;
}

// FUNCTION: EVNOVA 0x0050c226
int32_t _FT_ChunkOpen(FTFile *archive, FTFile *file, const char *name, unsigned char write,
                  unsigned char nested)
{
    int32_t err;
    ULong index, flags;

    err = 0;
    ASSERT(archive != 0);
    ASSERT(file != 0);
    ASSERT(name != 0);
    ASSERT(name[0] != 0);

    ASSERT_STATE(archive->archiveHeader != 0);
    ASSERT_STATE(archive->archiveTable != 0);
    THROW_IF(!_FT_ChunkLookup(archive, name, &index, 0), kFTErrFileNotFound);
    flags = ATSwap32(ArchiveEntry(archive, index)->flags);
    THROW_IF(!AtomicMaskTest(&flags, kFTInfoReadable), kFTErrPermission);

    THROW_IF(write && archive->mode == 0, kFTErrPermission);

    THROW_IF(write && !AtomicMaskTest(&flags, kFTInfoWritable), kFTErrPermission);
    file->size = ATSwap32(ArchiveEntry(archive, index)->length);
    file->position = 0;
    file->mode = archive->mode;
    file->procs = gFT_ChunkHooks;
    file->parent = archive;
    file->index = index;
    /* BUG: checks the just-zeroed position, not the entry's offset, against the archive size */
    THROW_IF(archive->size < file->position, kFTErrBadChunk);

    THROW_IF(archive->size < file->position + file->size, kFTErrBadChunk);
    if (nested) {
        _FT_FileUpdateRefCount(file, 1);

        THROW_ERR(_FT_ChunkLoad(file));
        _FT_FileUpdateRefCount(file, -1);
    }
done:
    if (err != 0)
        _FT_FileUpdateRefCount(file, -file->refCount);
    return err;
}

// FUNCTION: EVNOVA 0x0050c433
int32_t _FT_ChunkClose(FTFile *file)
{
    int32_t err;

    err = 0;
    ASSERT(file != 0);
    if (file->archiveHeader != 0) {
        IndirectDeallocate(file->archiveHeader);
        file->archiveHeader = 0;
    }
    if (file->archiveTable != 0) {
        IndirectDeallocate(file->archiveTable);
        file->archiveTable = 0;
    }
    return err;
}

// FUNCTION: EVNOVA 0x0050c472
int32_t _FT_ChunkLoad(FTFile *file)
{
    const char *sig;
    int32_t err;
    FTMark mark;
    FTArchiveHeader h;

    sig = "CHNK";
    err = 0;
    ASSERT(file != 0);

    ASSERT_STATE(file->archiveHeader == 0);
    ASSERT_STATE(file->archiveTable == 0);

    THROW_ERR(_FT_ChunkFilePreflight(file, &mark));
    THROW_IF(file->size < kArchiveHeaderSize, kFTErrBadChunk);

    THROW_ERR(file->procs.setMark(file, 0));

    THROW_ERR(file->procs.read(file, kArchiveHeaderSize, &h));
    h.headerSize = ATSwap32(h.headerSize);
    h.tableOffset = ATSwap32(h.tableOffset);
    h.entrySize = ATSwap32(h.entrySize);
    h.entryCount = ATSwap32(h.entryCount);
    THROW_IF(h.signature[0] != sig[0], kFTErrBadChunk);

    THROW_IF(h.signature[1] != sig[1], kFTErrBadChunk);

    THROW_IF(h.signature[2] != sig[2], kFTErrBadChunk);

    THROW_IF(h.signature[3] != sig[3], kFTErrBadChunk);

    THROW_IF(kArchiveHeaderSize > h.headerSize, kFTErrBadChunk);

    THROW_IF(file->size < h.tableOffset, kFTErrBadChunk);

    THROW_IF(file->size < h.tableOffset + h.entrySize * h.entryCount, kFTErrBadChunk);
    THROW_IF((file->archiveHeader = IndirectAllocate(h.headerSize)) == 0, kATErrNoMemory);
    IndirectSetLock(file->archiveHeader, 1);

    THROW_ERR(file->procs.setMark(file, 0));

    THROW_ERR(file->procs.read(file, h.headerSize, *file->archiveHeader));
    IndirectSetLock(file->archiveHeader, 0);
    THROW_IF((file->archiveTable = IndirectAllocate(h.entrySize * h.entryCount)) == 0, kATErrNoMemory);
    IndirectSetLock(file->archiveTable, 1);

    THROW_ERR(file->procs.setMark(file, h.tableOffset));

    THROW_ERR(file->procs.read(file, h.entrySize * h.entryCount, *file->archiveTable));
    IndirectSetLock(file->archiveTable, 0);
done:
    if (err != 0) {
        if (file->archiveHeader != 0) {
            IndirectDeallocate(file->archiveHeader);
            file->archiveHeader = 0;
        }
        if (file->archiveTable != 0) {
            IndirectDeallocate(file->archiveTable);
            file->archiveTable = 0;
        }
    }
    if (err != 0) {
        _FT_ChunkFilePostflight(file, &mark);
    } else {
        TRACE_ERR(_FT_ChunkFilePostflight(file, &mark));
    }
    return err;
}

// FUNCTION: EVNOVA 0x0050c729
unsigned char _FT_ChunkLookup(FTFile *archive, const char *name, ULong *index,
                           FTArchiveEntry *entry)
{
    ULong i;
    unsigned char locked, locked2;
    FTArchiveEntry *e;
    unsigned char found;
    ULong count, size;
    int32_t err;

    err = 0;
    e = 0;
    locked = 0;
    locked2 = 0;
    found = 0;
    ASSERT(archive != 0);
    ASSERT(name != 0);

    ASSERT_STATE(archive->archiveHeader != 0);
    ASSERT_STATE(archive->archiveTable != 0);
    if (index != 0)
        *index = -1;
    if (entry != 0)
        FTMemoryClear(entry, sizeof(FTArchiveEntry));
    locked = IndirectSetLock(archive->archiveHeader, 1);
    locked2 = IndirectSetLock(archive->archiveTable, 1);
    count = ATSwap32(ArchiveHeader(archive)->entryCount);
    size = ATSwap32(ArchiveHeader(archive)->entrySize);
    for (i = 0; i < count; i++) {
        e = ArchiveEntry(archive, i);
        if (FTStringCompare(e->name, name) == 0) {
            if (entry != 0)
                FTMemoryCopy(entry, e, sizeof(FTArchiveEntry));
            if (index != 0)
                *index = i;
            found = 1;
            break;
        }
    }
    IndirectSetLock(archive->archiveHeader, locked);
    IndirectSetLock(archive->archiveTable, locked2);
    return found;
}

// FUNCTION: EVNOVA 0x0050c8b9
int32_t _FT_ChunkFormat(FTFile *file, ULong entries)
{
    int32_t err;
    char *table;
    FTArchiveHeader h;
    FTMark mark;

    err = 0;
    table = 0;
    ASSERT(file != 0);

    THROW_ERR(_FT_ChunkFilePreflight(file, &mark));

    THROW_IF(file->size != 0, kFTErrBadChunk);
    if (entries == 0 || entries > kArchiveMaxEntries)
        entries = kArchiveDefaultEntries;
    FTMemoryClear(&h, sizeof(h));
    FTMemoryCopy(h.signature, "CHNK", sizeof(h.signature));
    h.headerSize = ATSwap32(kArchiveHeaderSize);
    h.tableOffset = ATSwap32(kArchiveHeaderSize);
    h.entrySize = ATSwap32(kArchiveEntrySize);
    h.entryCount = ATSwap32(entries);
    THROW_IF((table = MemoryAllocate(entries * kArchiveEntrySize)) == 0, kATErrNoMemory);
    FTMemoryClear(table, entries * kArchiveEntrySize);
    THROW_ERR(file->procs.setEOF(file, entries * kArchiveEntrySize + kArchiveHeaderSize));

    THROW_ERR(file->procs.write(file, kArchiveHeaderSize, &h));

    THROW_ERR(file->procs.write(file, entries * kArchiveEntrySize, table));
done:
    if (table != 0)
        MemoryDeallocate(table);
    if (err != 0) {
        _FT_ChunkFilePostflight(file, &mark);
    } else {
        TRACE_ERR(_FT_ChunkFilePostflight(file, &mark));
    }
    return err;
}

// FUNCTION: EVNOVA 0x0050ca24
int32_t _FT_ChunkResize(FTFile *archive, ULong offset, ULong length, ULong newLength,
                  ULong *newOffset)
{
    FTMark mark;
    char *buffer;
    int32_t err;

    err = 0;
    buffer = 0;
    ASSERT(archive != 0);
    ASSERT(newOffset != 0);

    ASSERT_STATE(archive->archiveHeader != 0);
    ASSERT_STATE(archive->archiveTable != 0);
    *newOffset = newLength != 0 ? offset : 0;
    THROW_ERR(_FT_ChunkFilePreflight(archive, &mark));
    THROW_IF(offset == 0 && length != 0, kFTErrBadChunk);
    if (newLength == length)
        goto done;
    if (archive->size == offset + length) {
        THROW_ERR(archive->procs.setEOF(archive, offset + newLength));
    } else if (newLength > length) {
        ULong end = archive->size;
        ULong chunk = 0;
        ULong done = 0;

        THROW_ERR(archive->procs.setEOF(archive, end + newLength));
        chunk = newLength < kCopyChunk ? newLength : kCopyChunk;
        THROW_IF((buffer = MemoryAllocate(chunk)) == 0, kATErrNoMemory);
        while (done < length) {
            if (chunk > length - done)
                chunk = length - done;
            THROW_ERR(archive->procs.setMark(archive, offset + done));

            THROW_ERR(archive->procs.read(archive, chunk, buffer));
            THROW_ERR(archive->procs.setMark(archive, end + done));

            THROW_ERR(archive->procs.write(archive, chunk, buffer));
            done += chunk;
        }
        chunk = newLength < kCopyChunk ? newLength : kCopyChunk;
        FTMemoryClear(buffer, chunk);
        while (done < newLength) {
            if (chunk > newLength - done)
                chunk = newLength - done;
            THROW_ERR(archive->procs.setMark(archive, end + done));

            THROW_ERR(archive->procs.write(archive, chunk, buffer));
            done += chunk;
        }
        *newOffset = archive->size - newLength;
    }
done:
    if (buffer != 0)
        MemoryDeallocate(buffer);
    if (err != 0) {
        _FT_ChunkFilePostflight(archive, &mark);
    } else {
        TRACE_ERR(_FT_ChunkFilePostflight(archive, &mark));
    }
    return err;
}

// FUNCTION: EVNOVA 0x0050cc24
int32_t _FT_ChunkCreate(FTFile *archive, FTFileInfo *info)
{
    int32_t err;
    ULong entries;
    FTArchiveEntry *slot;
    FTFile *dir;
    char name[256];
    FTMark mark;
    FTArchiveHeader h;
    ULong index;

    err = 0;
    entries = kArchiveDefaultEntries;
    slot = 0;
    dir = 0;
    ASSERT(archive != 0);
    ASSERT(info != 0);

    ASSERT_STATE(archive->archiveHeader != 0);
    ASSERT_STATE(archive->archiveTable != 0);
    THROW_ERR(_FT_PathNameInput((unsigned char *)name, info->name, 0xff));
    FTP2CString((unsigned char *)name);
    IndirectSetLock(archive->archiveHeader, 1);
    IndirectSetLock(archive->archiveTable, 1);
    FTMemoryCopy(&h, *archive->archiveHeader, sizeof(h));
    h.headerSize = ATSwap32(h.headerSize);
    h.tableOffset = ATSwap32(h.tableOffset);
    h.entrySize = ATSwap32(h.entrySize);
    h.entryCount = ATSwap32(h.entryCount);
    THROW_ERR(_FT_ChunkFilePreflight(archive, &mark));
    THROW_IF(_FT_ChunkLookup(archive, name, 0, 0), kFTErrExists);
    if (_FT_ChunkLookup(archive, "", &index, 0)) {
        slot = ArchiveEntry(archive, index);
    } else {
        ULong size;
        ULong done;
        ULong total;
        ULong chunk;
        char *zeros;
        FTArchiveHeader old;

        size = 0;
        done = 0;
        total = 0;
        chunk = 0;
        zeros = 0;
        old = h;
        THROW_ERR(_FT_ChunkResize(archive, h.tableOffset, h.entrySize * h.entryCount,
                  h.entrySize * h.entryCount * 2, &h.tableOffset));
        ArchiveHeader(archive)->tableOffset = ATSwap32(h.tableOffset);
        THROW_ERR(archive->procs.setMark(archive, 0));

        THROW_ERR(archive->procs.write(archive, IndirectGetSize(archive->archiveHeader), *archive->archiveHeader));
        IndirectSetLock(archive->archiveTable, 0);
        THROW_ERR(IndirectSetSize(archive->archiveTable, h.entrySize * h.entryCount * 2));
        FTMemoryClear(ArchiveEntry(archive, h.entryCount), h.entrySize * h.entryCount);
        IndirectSetLock(archive->archiveTable, 1);
        slot = ArchiveEntry(archive, h.entryCount);

        THROW_ERR(archive->procs.setMark(archive, h.tableOffset));

        THROW_ERR(archive->procs.write(archive, IndirectGetSize(archive->archiveTable),
                  *archive->archiveTable));
        h.entryCount *= 2;
        ArchiveHeader(archive)->entryCount = ATSwap32(h.entryCount);

        THROW_ERR(archive->procs.setMark(archive, 0));

        THROW_ERR(archive->procs.write(archive, IndirectGetSize(archive->archiveHeader), *archive->archiveHeader));
        total = old.entryCount * old.entrySize;
        chunk = total < kCopyChunk ? total : kCopyChunk;
        /* BUG: the zero buffer is never freed */
        THROW_IF((zeros = MemoryAllocate(chunk)) == 0, kATErrNoMemory);
        FTMemoryClear(zeros, chunk);
        while (done < total) {
            if (chunk > total - done)
                chunk = total - done;
            THROW_ERR(archive->procs.setMark(archive, old.tableOffset + done));

            THROW_ERR(archive->procs.write(archive, chunk, zeros));
            done += chunk;
        }
    }
    StringCopySafe(slot->name, name, sizeof(slot->name));
    slot->flags = ATSwap32((info->flags[kFTInfoReadable] ? 1UL << kFTInfoReadable : 0)
                         | (info->flags[kFTInfoWritable] ? 1UL << kFTInfoWritable : 0)
                         | (info->flags[kFTInfoFolder] ? 1UL << kFTInfoFolder : 0)
                         | (info->flags[kFTInfoHidden] ? 1UL << kFTInfoHidden : 0));
    slot->offset = 0;
    slot->length = 0;
    slot->type = ATSwap32(info->type);
    THROW_ERR(archive->procs.setMark(archive,
              (char *)slot + h.tableOffset - *archive->archiveTable));
    THROW_ERR(archive->procs.write(archive, h.entrySize, slot));
    slot = 0;
    if (info->flags[kFTInfoFolder]) {
        FTFile *p;

        if (info->size != 0 && info->size <= kArchiveMaxEntries)
            entries = info->size;
        THROW_IF((dir = MemoryAllocate(sizeof(FTFile))) == 0, kATErrNoMemory);
        FTMemoryClear(dir, sizeof(FTFile));

        THROW_ERR(_FT_ChunkOpen(archive, dir, name, 1, 0));

        ASSERT_STATE(dir->procs.read != 0 && dir->procs.write != 0
                     && dir->procs.getMark != 0 && dir->procs.setMark != 0
                     && dir->procs.getEOF != 0 && dir->procs.setEOF != 0);
        for (p = dir; (p = p->parent) != 0; )
            _FT_FileUpdateRefCount(p, 1);
        dir->link.next = gFT_FileList.next;
        gFT_FileList.next = dir;
        _FT_FileUpdateRefCount(dir, 1);
        THROW_ERR(_FT_ChunkFormat(dir, entries));
    }
done:
    if (dir != 0)
        FT_FileClose(dir);
    if (slot != 0)
        FTMemoryClear(slot, sizeof(FTArchiveEntry));
    IndirectSetLock(archive->archiveHeader, 0);
    IndirectSetLock(archive->archiveTable, 0);
    if (err != 0) {
        /* BUG: after an early failure the mark was never taken */
        _FT_ChunkFilePostflight(archive, &mark);
    } else {
        TRACE_ERR(_FT_ChunkFilePostflight(archive, &mark));
    }
    return err;
}

// FUNCTION: EVNOVA 0x0050d53a
int32_t _FT_ChunkDelete(FTFile *archive, const char *name)
{
    int32_t err;
    char member[256];
    FTArchiveHeader h;
    FTMark mark;
    ULong offset;
    ULong index;
    FTArchiveEntry *entry;
    ULong length;

    err = 0;
    entry = 0;
    ASSERT(archive != 0);
    ASSERT(name != 0);
    ASSERT(name[0] != 0);

    ASSERT_STATE(archive->archiveHeader != 0);
    ASSERT_STATE(archive->archiveTable != 0);
    THROW_ERR(_FT_PathNameInput((unsigned char *)member, name, 0xff));
    FTP2CString((unsigned char *)member);
    IndirectSetLock(archive->archiveHeader, 1);
    IndirectSetLock(archive->archiveTable, 1);
    FTMemoryCopy(&h, *archive->archiveHeader, sizeof(h));
    h.headerSize = ATSwap32(h.headerSize);
    h.tableOffset = ATSwap32(h.tableOffset);
    h.entrySize = ATSwap32(h.entrySize);
    h.entryCount = ATSwap32(h.entryCount);
    THROW_ERR(_FT_ChunkFilePreflight(archive, &mark));
    THROW_IF(_FT_IsChunkOpen(archive, member) != 0, kFTErrBusy);
    THROW_IF(!_FT_ChunkLookup(archive, member, &index, 0), kFTErrFileNotFound);
    entry = ArchiveEntry(archive, index);
    offset = ATSwap32(entry->offset);
    length = ATSwap32(entry->length);
    FTMemoryClear(entry, h.entrySize);
    THROW_ERR(archive->procs.setMark(archive, h.tableOffset + index * h.entrySize));
    THROW_ERR(archive->procs.write(archive, h.entrySize, entry));
    THROW_ERR(_FT_ChunkResize(archive, offset, length, 0, &offset));
done:
    IndirectSetLock(archive->archiveHeader, 0);
    IndirectSetLock(archive->archiveTable, 0);
    if (err != 0) {
        _FT_ChunkFilePostflight(archive, &mark);
    } else {
        TRACE_ERR(_FT_ChunkFilePostflight(archive, &mark));
    }
    return err;
}

// FUNCTION: EVNOVA 0x0050d89f
int32_t _FT_ChunkGetFlags(FTFile *archive, const char *name, const char *member, FTFileInfo *info,
                  FolderSpec **spec)
{
    int32_t err;
    unsigned char pname[256];
    char cname[256];
    FileTypeMap map;
    FTArchiveHeader h;
    FTArchiveEntry entry;

    err = 0;
    ASSERT(archive != 0);

    ASSERT((name == 0 || member == 0) && (name != 0 || member != 0));

    ASSERT(name == 0 || name[0] != 0);

    ASSERT(member == 0 || member[0] != 0);
    ASSERT(spec != 0);

    ASSERT_STATE(archive->archiveHeader != 0);
    ASSERT_STATE(archive->archiveTable != 0);
    if (info != 0)
        FTMemoryClear(info, sizeof(FTFileInfo));
    if (name != 0) {
        THROW_ERR(_FT_PathNameInput(pname, name, 0xff));
        member = FTP2CStringCopy(cname, pname);
    } else
        FTC2PStringCopy(pname, member);
    /* BUG: both handles are locked here and never unlocked */
    IndirectSetLock(archive->archiveHeader, 1);
    IndirectSetLock(archive->archiveTable, 1);
    FTMemoryCopy(&h, *archive->archiveHeader, sizeof(h));
    h.headerSize = ATSwap32(h.headerSize);
    h.tableOffset = ATSwap32(h.tableOffset);
    h.entrySize = ATSwap32(h.entrySize);
    h.entryCount = ATSwap32(h.entryCount);
    if (!_FT_ChunkLookup(archive, member, 0, &entry)) {
        if (info == 0) {
            err = kFTErrFileNotFound;
            goto done;
        }

        THROW(kFTErrFileNotFound);
    }
    entry.flags = ATSwap32(entry.flags);
    entry.offset = ATSwap32(entry.offset);
    entry.length = ATSwap32(entry.length);
    entry.type = ATSwap32(entry.type);
    if (info != 0) {
        _FT_PathNameOutput(info->name, pname);
        info->flags[kFTInfoReadable] = AtomicMaskTest(&entry.flags, kFTInfoReadable);
        info->flags[kFTInfoWritable] = AtomicMaskTest(&entry.flags, kFTInfoWritable);
        info->flags[kFTInfoFolder] = AtomicMaskTest(&entry.flags, kFTInfoFolder);
        info->flags[kFTInfoHidden] = AtomicMaskTest(&entry.flags, kFTInfoHidden);
        info->flags[kFTInfoArchive] = AtomicMaskTest(&entry.flags, kFTInfoFolder);
        if (!IS_FILE_SPEC(spec)) {

            THROW_ERR(_FT_FileGetDates(spec, &info->created, &info->modified));
        } else
            info->created = info->modified = 0;
        if (info->flags[kFTInfoFolder]) {

            THROW_ERR(_FT_ChunkGetCount(archive, member, &info->size));
        } else {
            info->size = entry.length;
            info->type = entry.type;
            _FT_FileTypesLookup(info->name, entry.type, &map);
            info->creator = map.creator;
        }
    }
done:
    return err;
}

int32_t _FT_ChunkSetFlags(FTFile *archive, const char *name, FTFileInfo *info)
{
    int32_t err;
    FTMark mark;
    ULong index;
    FileTypeMap map;
    char member[256];
    FTArchiveHeader h;
    FTArchiveEntry entry;
    char newName[256];

    err = 0;
    ASSERT(archive != 0);
    ASSERT(name != 0);
    ASSERT(name[0] != 0);
    ASSERT(info != 0);
    ASSERT(info->name[0] != 0);

    ASSERT_STATE(archive->archiveHeader != 0);
    ASSERT_STATE(archive->archiveTable != 0);
    /* BUG: clears the very flags it is asked to set */
    FTMemoryClear(info, sizeof(FTFileInfo));
    THROW_ERR(_FT_PathNameInput((unsigned char *)member, name, 0xff));
    FTP2CString((unsigned char *)member);

    THROW_ERR(_FT_PathNameInput((unsigned char *)newName, info->name, 0xff));
    FTP2CString((unsigned char *)newName);
    IndirectSetLock(archive->archiveHeader, 1);
    IndirectSetLock(archive->archiveTable, 1);
    FTMemoryCopy(&h, *archive->archiveHeader, sizeof(h));
    h.headerSize = ATSwap32(h.headerSize);
    h.tableOffset = ATSwap32(h.tableOffset);
    h.entrySize = ATSwap32(h.entrySize);
    h.entryCount = ATSwap32(h.entryCount);
    THROW_ERR(_FT_ChunkFilePreflight(archive, &mark));
    THROW_IF(!_FT_ChunkLookup(archive, member, &index, &entry), kFTErrFileNotFound);
    if (FTStringCompare(member, newName) != 0)
        THROW_IF(_FT_ChunkLookup(archive, newName, 0, 0), kFTErrExists);
    entry.flags = ATSwap32(entry.flags);
    entry.offset = ATSwap32(entry.offset);
    entry.length = ATSwap32(entry.length);
    entry.type = ATSwap32(entry.type);
    FTStringCopy(entry.name, newName);
    entry.flags = ATSwap32((info->flags[kFTInfoReadable] ? 1UL << kFTInfoReadable : 0)
                         | (info->flags[kFTInfoWritable] ? 1UL << kFTInfoWritable : 0)
                         | (info->flags[kFTInfoHidden] ? 1UL << kFTInfoHidden : 0)
                         | (entry.flags & (1UL << kFTInfoFolder)));
    /* BUG: on a little-endian machine this tests the swapped word, and offset and length are never swapped back */
    if ((entry.flags & (1UL << kFTInfoFolder)) == 0) {
        if (info->type != 0) {
            entry.type = ATSwap32(info->type);
        } else {
            _FT_FileTypesLookup(info->name, 0, &map);
            entry.type = ATSwap32(map.type);
        }
    }
    THROW_ERR(archive->procs.setMark(archive, h.tableOffset + index * h.entrySize));
    THROW_ERR(archive->procs.write(archive, h.entrySize, &entry));
    FTMemoryCopy(ArchiveEntry(archive, index), &entry, h.entrySize);
done:
    if (err != 0) {
        _FT_ChunkFilePostflight(archive, &mark);
    } else {
        TRACE_ERR(_FT_ChunkFilePostflight(archive, &mark));
    }
    return err;
}

/* a name no member has: `prefix', four digits and `suffix' */
int32_t _FT_ChunkUniqueName(FTFile *archive, const char *prefix, const char *suffix, char *name)
{
    static ULong i;
    int32_t err;
    FTArchiveHeader h;
    char digits[5];
    ULong n, digit;

    err = 0;
    ASSERT(archive != 0);
    ASSERT(name != 0);
    ASSERT_STATE(archive->archiveHeader != 0);
    ASSERT_STATE(archive->archiveTable != 0);
    name[0] = 0;
    if (prefix == 0)
        prefix = "";
    if (suffix == 0)
        suffix = "";
    THROW_IF(FTStringGetLength(prefix) + FTStringGetLength(suffix) >= 256 - sizeof(digits), kFTErrBadName);
    THROW_IF(StringFindDelimiter(prefix, "/:\\%") != 0, kFTErrBadName);
    THROW_IF(StringFindDelimiter(suffix, "/:\\%") != 0, kFTErrBadName);
    /* BUG: both handles are locked here and never unlocked */
    IndirectSetLock(archive->archiveHeader, 1);
    IndirectSetLock(archive->archiveTable, 1);
    FTMemoryCopy(&h, *archive->archiveHeader, sizeof(h));
    h.headerSize = ATSwap32(h.headerSize);
    h.tableOffset = ATSwap32(h.tableOffset);
    h.entrySize = ATSwap32(h.entrySize);
    h.entryCount = ATSwap32(h.entryCount);
    do {
        n = ++i;
        digits[4] = 0;
        digit = n & 0xf;
        digits[0] = digit <= 9 ? digit + '0' : digit + 'A' - 10;
        n >>= 4;
        digit = n & 0xf;
        digits[1] = digit <= 9 ? digit + '0' : digit + 'A' - 10;
        n >>= 4;
        digit = n & 0xf;
        digits[2] = digit <= 9 ? digit + '0' : digit + 'A' - 10;
        n >>= 4;
        digit = n & 0xf;
        digits[3] = digit <= 9 ? digit + '0' : digit + 'A' - 10;
        FTStringCopy(name, prefix);
        FTStringAppend(name, digits);
        FTStringAppend(name, suffix);
    } while (_FT_ChunkLookup(archive, name, 0, 0));
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050dcf2
int32_t _FT_ChunkRead(FTFile *file, ULong count, void *buffer)
{
    FTMark mark;
    int32_t err;
    FTFile *parent;

    err = 0;
    parent = file->parent;
    ASSERT(file != 0);
    ASSERT_STATE(parent != 0);

    ASSERT_STATE(parent != 0);
    ASSERT_STATE(parent->archiveHeader != 0);
    ASSERT_STATE(parent->archiveTable != 0);

    ASSERT_STATE(file->index < ATSwap32(ArchiveHeader(parent)->entryCount));
    THROW_ERR(_FT_ChunkFilePreflight(parent, &mark));
    THROW_IF(file->position + count > file->size, kFTErrPastEnd);

    THROW_ERR(parent->procs.setMark(parent,
              (ULong)(file->position + ATSwap32(ArchiveEntry(parent, file->index)->offset))));
    THROW_ERR(parent->procs.read(parent, count, buffer));
    file->position += count;
done:
    if (err != 0) {
        _FT_ChunkFilePostflight(parent, &mark);
    } else {
        TRACE_ERR(_FT_ChunkFilePostflight(parent, &mark));
    }
    return err;
}

// FUNCTION: EVNOVA 0x0050de0c
int32_t _FT_ChunkWrite(FTFile *file, ULong count, const void *buffer)
{
    FTMark mark;
    int32_t err;
    FTFile *parent;

    err = 0;
    parent = file->parent;
    ASSERT(file != 0);
    ASSERT_STATE(parent != 0);

    ASSERT_STATE(parent != 0);
    ASSERT_STATE(parent->archiveHeader != 0);
    ASSERT_STATE(parent->archiveTable != 0);

    ASSERT_STATE(file->index < ATSwap32(ArchiveHeader(parent)->entryCount));

    ASSERT_STATE(file->mode != 0);
    THROW_ERR(_FT_ChunkFilePreflight(parent, &mark));
    THROW_IF(file->mode == 0, kFTErrPermission);
    if (file->position + count > file->size) {

        THROW_ERR(_FT_ChunkSetEOF(file, file->position + count));
    }

    THROW_ERR(parent->procs.setMark(parent,
              (ULong)(file->position + ATSwap32(ArchiveEntry(parent, file->index)->offset))));

    THROW_ERR(parent->procs.write(parent, count, buffer));
    file->position += count;
    if (file->size < file->position)
        file->size = file->position;
done:
    if (err != 0) {
        _FT_ChunkFilePostflight(parent, &mark);
    } else {
        TRACE_ERR(_FT_ChunkFilePostflight(parent, &mark));
    }
    return err;
}

// FUNCTION: EVNOVA 0x0050df49
int32_t _FT_ChunkGetEOF(FTFile *file, ULong *size)
{
    int32_t err;
    FTFile *parent;

    err = 0;
    parent = file->parent;
    ASSERT(file != 0);
    ASSERT(size != 0);
    ASSERT_STATE(file->position <= file->size);
    *size = file->size;
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050df65
int32_t _FT_ChunkSetEOF(FTFile *file, ULong size)
{
    FTArchiveHeader header;
    FTMark mark;
    int32_t err;
    FTFile *parent;
    FTArchiveEntry *entry;
    ULong offset;
    ULong length;

    err = 0;
    parent = file->parent;
    entry = 0;
    ASSERT(file != 0);
    ASSERT_STATE(parent != 0);

    ASSERT_STATE(parent != 0);
    ASSERT_STATE(parent->archiveHeader != 0);
    ASSERT_STATE(parent->archiveTable != 0);

    ASSERT_STATE(file->index < ATSwap32(ArchiveHeader(parent)->entryCount));
    IndirectSetLock(parent->archiveHeader, 1);
    IndirectSetLock(parent->archiveTable, 1);
    FTMemoryCopy(&header, *parent->archiveHeader, sizeof(header));
    header.headerSize = ATSwap32(header.headerSize);
    header.tableOffset = ATSwap32(header.tableOffset);
    header.entrySize = ATSwap32(header.entrySize);
    header.entryCount = ATSwap32(header.entryCount);
    THROW_ERR(_FT_ChunkFilePreflight(parent, &mark));
    entry = ArchiveEntry(parent, file->index);
    offset = ATSwap32(entry->offset);
    length = ATSwap32(entry->length);
    THROW_ERR(_FT_ChunkResize(parent, offset, length, size, &offset));
    entry->offset = ATSwap32(offset);
    entry->length = ATSwap32(size);

    THROW_ERR(parent->procs.setMark(parent,
              header.tableOffset + file->index * header.entrySize));

    THROW_ERR(parent->procs.write(parent, header.entrySize, entry));
    file->size = size;
    if (file->position > size)
        file->position = size;
done:
    IndirectSetLock(parent->archiveHeader, 0);
    IndirectSetLock(parent->archiveTable, 0);
    if (err != 0) {
        _FT_ChunkFilePostflight(parent, &mark);
    } else {
        TRACE_ERR(_FT_ChunkFilePostflight(parent, &mark));
    }
    return err;
}

// FUNCTION: EVNOVA 0x0050e2a9
int32_t _FT_ChunkGetMark(FTFile *file, ULong *position)
{
    int32_t err;
    FTFile *parent;

    err = 0;
    parent = file->parent;
    ASSERT(file != 0);
    ASSERT(position != 0);
    ASSERT_STATE(file->position <= file->size);
    *position = file->position;
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050e2c5
int32_t _FT_ChunkSetMark(FTFile *file, ULong position)
{
    int32_t err;
    FTFile *parent;

    err = 0;
    parent = file->parent;
    ASSERT(file != 0);
    ASSERT_STATE(file->position <= file->size);
    THROW_IF(position > file->size, kFTErrPastEnd);
    file->position = position;
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050e2e7
int32_t _FT_ChunkGetCount(FTFile *archive, const char *name, ULong *count)
{
    int32_t err;
    FTFile *dir;
    FTFile *p;
    ULong i;
    FTArchiveHeader h;

    err = 0;
    dir = 0;
    p = 0;
    ASSERT(archive != 0);
    ASSERT(count != 0);

    ASSERT_STATE(archive->archiveHeader != 0);
    ASSERT_STATE(archive->archiveTable != 0);
    *count = 0;
    if (name != 0 && name[0] != 0) {
        THROW_IF((dir = MemoryAllocate(sizeof(FTFile))) == 0, kATErrNoMemory);
        FTMemoryClear(dir, sizeof(FTFile));

        THROW_ERR(_FT_ChunkOpen(archive, dir, name, 0, 1));
        if (dir->archiveHeader == 0) THROW_ERR(_FT_ChunkLoad(dir));
        for (p = dir; (p = p->parent) != 0; )
            _FT_FileUpdateRefCount(p, 1);
        dir->link.next = gFT_FileList.next;
        gFT_FileList.next = dir;
        _FT_FileUpdateRefCount(dir, 1);
    } else {
        dir = archive;
        if (dir->archiveHeader == 0) THROW_ERR(_FT_ChunkLoad(dir));
    }
    IndirectSetLock(dir->archiveHeader, 1);
    IndirectSetLock(dir->archiveTable, 1);
    FTMemoryCopy(&h, *dir->archiveHeader, sizeof(h));
    h.headerSize = ATSwap32(h.headerSize);
    h.tableOffset = ATSwap32(h.tableOffset);
    h.entrySize = ATSwap32(h.entrySize);
    h.entryCount = ATSwap32(h.entryCount);
    for (i = 0; i < h.entryCount; i++) {
        if (ArchiveEntry(dir, i)->name[0] != 0)
            (*count)++;
    }
done:
    /* BUG: dir is NULL here when its allocation failed, and it is dereferenced before the test */
    IndirectSetLock(dir->archiveHeader, 0);
    IndirectSetLock(dir->archiveTable, 0);
    if (dir != 0 && dir != archive)
        FT_FileClose(dir);
    return err;
}
