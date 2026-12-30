// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib RzResourceManager */

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "burgerplat.h"
#include "burgertypes.h"
#include "burger.h"
#include "win32.h"

#include "gametypes.h"
#include "burgerrez.h"
#include "endianswap.h"

#ifdef __cplusplus
extern "C" {
#endif

static Word8 OnceHit;

typedef struct RootHeader_t {
    char Name[4];                                /* "BRGR" */
    ULong GroupCount;
    ULong MemSize;
#if NOVA_VER > 10006
    unsigned char CodecID[3][4];                 /* the new format alone: the table begins here */
#endif
} RootHeader_t;

#define SWAPENDIAN 1
#define OLDFORMAT  2

#define REZ_MEM_ID        0xfff1
#define kMemIdShift       16                     /* a handle's id in its flags; a resource has its number there */
#define kOldSoundType     5
#define kOldSoundIdBias   5000
#define kFlagExternalOk   1                      /* RezHeader_t.flags: a named resource may be its own file */
#define kFlagDontCache    2                      /* RezHeader_t.flags: release frees at once */
#define kPurgeable        1
#define MAXBUFFER         0x10000

/* RezEntry_t.FileOffset in an old file */
#define REZOFFSETFIXED       0x80000000UL
#define REZOFFSETDECOMPMASK  0x60000000UL        /* 1-3: which decompressor */
#define REZOFFSETMASK        0x1fffffffUL
#define REZOFFSETDECOMPSHIFT 29

/* RezEntry_t.Flags */
#if NOVA_VER <= 10006
#define ENTRYFLAGSNAMEOFFSETMASK 0x003fffffUL
#else
#define ENTRYFLAGSNAMEOFFSETMASK 0x0007ffffUL
#define ENTRYFLAGSDECOMPMASK     0x00180000UL
#define ENTRYFLAGSDECOMPSHIFT    19
#define ENTRYFLAGSHIGHMEMORY     0x00200000UL
#endif
#define ENTRYFLAGSTESTED         0x00400000UL    /* looked for a file of the resource's name */
#define ENTRYFLAGSFILEFOUND      0x00800000UL
#define ENTRYFLAGSREFCOUNT       0xff000000UL    /* ResourceLoadHandle calls */
#define ENTRYFLAGSREFADD         0x01000000UL

#define kNextGroup(g)   ((RezGroup_t *)&(g)->Array[(g)->Count])

/* 1 and the match, or 0 and where the name would go; a leading "number:" is skipped */
// FUNCTION: EVNOVA 0x00500810
Word ResourceFindName(RezHeader_t *Input, const char *name, RezName_t **Result)
{
    RezName_t **NameHand;
    RezName_t *NamePtr;
    char *TextPtr;
    RezName_t *RezNamePtr;
    const char *AuxName;
    Word c;
    ULong MaxRec;
    ULong mid;
    ULong MinRec;
    int Test;

    RezNamePtr = 0;
    if (Input != 0 && (NameHand = Input->RezNames) != 0) {
        c = (Word8)name[0];
        if (c >= '0' && c < '9' + 1) {
            AuxName = strchr(name, ':');
            if (AuxName != 0)
                name = AuxName + 1;
        }
        NamePtr = *NameHand;
        MinRec = 0;
        MaxRec = Input->RezNameCount;
        TextPtr = *(char **)Input->GroupHandle;
        do {
            mid = ((MaxRec - MinRec) >> 1) + MinRec;
            RezNamePtr = NamePtr + mid;
            Test = stricmp(TextPtr + RezNamePtr->HashOffset, name);
            if (Test == 0) {
                *Result = RezNamePtr;
                return 1;
            }
            if (Test > 0)
                MaxRec = mid;
            else
                MinRec = mid + 1;
        } while (MinRec < MaxRec);
        if (Test < 0)
            ++RezNamePtr;
    }
    *Result = RezNamePtr;
    return 0;
}

/* the file's table expanded into one handle, the names behind it */
// FUNCTION: EVNOVA 0x00500910
RezGroup_t **RezGroupNew(void *table, RootHeader_t *header, int32_t flags, ULong base)
#if NOVA_VER <= 10006
{
    ULong extra;
    Word left;
    RezGroup_t *group;
    RezEntry_t *entry;
    ULong groups;
    ULong *in;
    ULong *scan;
    ULong i;

    left = header->GroupCount;
    i = left;
    in = table;
    if (left != 0) {
        Word n;
        void *h;
        Word remaining;

        scan = in;
        extra = 0;
        do {
            n = scan[2];
            if (flags)
                n = SwapULong(n);
            extra += n * 4 - 4;
            scan = (ULong *)((Word8 *)scan + n * 12 + 12);
        } while (--i);
        remaining = header->MemSize + extra;
        h = AllocAHandle2(remaining, (ULong)REZ_MEM_ID << kMemIdShift);
        if (h != 0) {
            group = (RezGroup_t *)LockAHandle((Handle)h);
            groups = header->GroupCount;
            do {
                ULong type;

                type = in[0];
                group->RezNum = in[1];
                group->Count = in[2];
                in += 3;
                remaining -= offsetof(RezGroup_t, Array);
                if (flags) {
                    group->RezNum = SwapULong(group->RezNum);
                    group->Count = SwapULong(group->Count);
                    type = SwapULong(type);
                }
                if (type == kOldSoundType)
                    group->RezNum += kOldSoundIdBias;
                left = group->Count;
                if (left != 0) {
                    entry = group->Array;
                    do {
                        entry->FileOffset = in[0];
                        entry->Length = in[1];
                        entry->Flags = in[2];
                        in += 3;
                        entry->MemHand = 0;
                        remaining -= sizeof(RezEntry_t);
                        if (flags) {
                            entry->FileOffset = SwapULong(entry->FileOffset);
                            entry->Length = SwapULong(entry->Length);
                            entry->Flags = SwapULong(entry->Flags);
                        }
                        if (entry->Flags != 0)
                            entry->Flags += extra;
                        entry->FileOffset += base;
                        entry++;
                    } while (--left);
                }
                group = kNextGroup(group);
            } while (--groups);
            if (remaining != 0)
                memcpy(group, in, remaining);
            UnlockAHandle((Handle)h);
            return (RezGroup_t **)h;
        }
    }
    return 0;
}
#else
{
    ULong *in = (ULong *)table;
    Word count;
    void *h;
    RezGroup_t *group;
    RezEntry_t *entry;
    ULong *scan;
    ULong groups;
    Word n;
    Word left;
    ULong type;
    ULong kind;
    ULong remaining;
    ULong extra;
    ULong i;

    i = header->GroupCount;
    if (header->GroupCount != 0) {
        extra = 0;
        scan = in;
        if (flags & OLDFORMAT) {
            do {
                n = scan[2];
                if (flags & SWAPENDIAN)
                    n = SwapULong(n);
                scan += 3;
                extra += n * 8 - 4;
                scan = (ULong *)((Word8 *)scan + n * 12);
            } while (--i);
        } else {
            do {
                n = scan[1];
                scan += 2;
                extra += n * 4;
                scan = (ULong *)((Word8 *)scan + n * 16);
            } while (--i);
        }

        remaining = header->MemSize + extra;
        h = AllocAHandle2(remaining, (ULong)REZ_MEM_ID << kMemIdShift);
        if (h != 0) {
            group = (RezGroup_t *)LockAHandle((Handle)h);

            groups = header->GroupCount;
            if (flags & OLDFORMAT) {
                do {
                    type = in[0];
                    remaining -= offsetof(RezGroup_t, Array);
                    group->RezNum = in[1];
                    group->Count = in[2];
                    in += 3;
                    if (flags & SWAPENDIAN) {
                        group->RezNum = SwapULong(group->RezNum);
                        group->Count = SwapULong(group->Count);
                        type = SwapULong(type);
                    }
                    if (type == kOldSoundType)
                        group->RezNum += kOldSoundIdBias;
                    left = group->Count;
                    if (left != 0) {
                        entry = group->Array;
                        do {
                            entry->FileOffset = in[0];
                            remaining -= sizeof(RezEntry_t);
                            entry->Length = in[1];
                            entry->Flags = in[2];
                            in += 3;
                            entry->MemHand = 0;
                            entry->CompressedLength = 0;
                            if (flags & SWAPENDIAN) {
                                entry->FileOffset = SwapULong(entry->FileOffset);
                                entry->Length = SwapULong(entry->Length);
                                entry->Flags = SwapULong(entry->Flags);
                            }
                            if (entry->Flags != 0)
                                entry->Flags += extra;
                            if (entry->FileOffset & REZOFFSETFIXED) {
                                entry->FileOffset &= ~REZOFFSETFIXED;
                                entry->Flags |= ENTRYFLAGSHIGHMEMORY;
                            }
                            entry->CompressedLength = entry->Length;
                            kind = entry->FileOffset & REZOFFSETDECOMPMASK;
                            if (kind != 0) {
                                entry->Flags |= kind >> (REZOFFSETDECOMPSHIFT - ENTRYFLAGSDECOMPSHIFT);
                                entry->FileOffset &= REZOFFSETMASK;
                                entry->Length = 0;
                            }
                            entry->FileOffset += base;
                            entry++;
                        } while (--left);
                    }
                    group = kNextGroup(group);
                } while (--groups);
            } else {
                do {
                    group->RezNum = in[0];
                    remaining -= offsetof(RezGroup_t, Array);
                    group->Count = in[1];
                    in += 2;
                    count = group->Count;
                    if (count != 0) {
                        entry = group->Array;
                        do {
                            entry->MemHand = 0;
                            remaining -= sizeof(RezEntry_t);
                            entry->FileOffset = in[0];
                            entry->Length = in[1];
                            entry->Flags = in[2];
                            entry->CompressedLength = in[3];
                            in += 4;
                            entry->Flags += extra;
                            entry->FileOffset += base;
                            entry++;
                        } while (--count);
                    }
                    group = kNextGroup(group);
                } while (--groups);
            }

            if (remaining != 0)
                memcpy(group, in, remaining);
            UnlockAHandle((Handle)h);
            return (RezGroup_t **)h;
        }
    }
    return 0;
}
#endif

// FUNCTION: EVNOVA 0x00500bd0
int RezSortNames(const void *a, const void *b)
{
    return stricmp((const char *)((const RezName_t *)a)->HashOffset,
                   (const char *)((const RezName_t *)b)->HashOffset);
}

/* one { offset, number } per named entry, sorted, upper case like lower */
// FUNCTION: EVNOVA 0x00500bf0
void ResourceHashNames(RezHeader_t *rez)
{
    void *names;
    char *table;
    RezGroup_t *group;
    ULong n;
    RezName_t *out;
    ULong i;
    ULong id;
    char *walk;
    RezEntry_t *entry;
    ULong temp;
    ULong groups;
    ULong count;

    DeallocAHandle(rez->RezNames);
    rez->RezNameCount = 0;
    rez->RezNames = 0;
    count = 0;
    groups = rez->Count;
    temp = groups;
    if (groups != 0) {
        walk = *(char **)rez->GroupHandle;
        do {
            n = ((RezGroup_t *)walk)->Count;
            walk += offsetof(RezGroup_t, Array);
            do {
                if ((((RezEntry_t *)walk)->Flags & ENTRYFLAGSNAMEOFFSETMASK) != 0)
                    count++;
                walk += sizeof(RezEntry_t);
            } while (--n);
        } while (--temp);
    }
    if (count != 0) {
        names = AllocAHandle2(count * sizeof(RezName_t), 0);
        if (names != 0) {
            rez->RezNameCount = count;
            rez->RezNames = (RezName_t **)names;
            groups = rez->Count;
            group = (RezGroup_t *)LockAHandle((Handle)rez->GroupHandle);
            out = *(RezName_t **)names;
            table = (char *)group;
            do {
                i = group->Count;
                entry = group->Array;
                id = group->RezNum;
                do {
                    temp = entry->Flags & ENTRYFLAGSNAMEOFFSETMASK;
                    if (temp != 0) {
                        out->HashOffset = (ULong)(table + temp);
                        out->RezNum = id;
                        out++;
                    }
                    entry++;
                    id++;
                } while (--i);
                group = (RezGroup_t *)entry;
            } while (--groups);
            qsort(LockAHandle((Handle)names), count, sizeof(RezName_t), RezSortNames);
            out = *(RezName_t **)names;
            do {
                out->HashOffset = out->HashOffset - (ULong)table;
                out++;
            } while (--count);
            UnlockAHandle((Handle)names);
            UnlockAHandle((Handle)rez->GroupHandle);
            return;
        }
    }
}

// FUNCTION: EVNOVA 0x00500d80
Word ResourceInit(RezHeader_t *Input, const char *FileName, ULong StartOffset)
{
    RootHeader_t header;
    FILE *file;
    ULong *table;
    RezGroup_t **groups;
    int32_t flags;

    if (Input != 0) {
        FastMemSet(Input, 0, offsetof(RezHeader_t, types));
        if (FileName != 0) {
            file = OpenAFile(FileName, "rb");
            if (file != 0) {
                if (StartOffset != 0)
                    fseek(file, StartOffset, SEEK_SET);
                fread(&header, 1, sizeof(header), file);
                if (memcmp(header.Name, "BRGR", sizeof(header.Name)) == 0) {
                    flags = 0;
#if NOVA_VER > 10006
                    if (header.CodecID[0][3] < 32) {
                        flags = OLDFORMAT;
                        if (header.MemSize >= SwapULong(header.MemSize)) {
                            header.MemSize = SwapULong(header.MemSize);
                            header.GroupCount = SwapULong(header.GroupCount);
                            flags |= SWAPENDIAN;
                        }
                        fseek(file, StartOffset + offsetof(RootHeader_t, CodecID), SEEK_SET);
                    }
#else
                    if (header.MemSize >= SwapULong(header.MemSize)) {
                        header.MemSize = SwapULong(header.MemSize);
                        header.GroupCount = SwapULong(header.GroupCount);
                        flags = SWAPENDIAN;
                    }
#endif
                    table = (ULong *)AllocAPointer(header.MemSize);
                    if (table != 0) {
                        if (fread(table, 1, header.MemSize, file) == header.MemSize) {
                            groups = RezGroupNew(table, &header, flags, StartOffset);
                            if (groups != 0) {
                                DeallocAPointer(table);
                                Input->fp = file;
                                Input->Count = header.GroupCount;
                                Input->GroupHandle = groups;
                                Input->Flags = kFlagExternalOk;
                                ResourceHashNames(Input);
                                return 0;
                            }
                        }
                        DeallocAPointer(table);
                    }
                }
                fclose(file);
            }
        }
    }
    return 1;
}

extern Word ResourceAddName(struct RezHeader_t *Input, const char *RezName);

typedef void (*ResourceDecompressorProcPtr)(unsigned char *dst, unsigned char *src, uint32_t length,
                                            uint32_t packLength);

/* 0 when there is no such resource */
static RezEntry_t *ResourceScan(RezHeader_t *rez, ULong rezNum)
{
    ULong count;
    RezEntry_t *entry;
    RezGroup_t *group;

    entry = 0;
    if (rez != 0) {
        count = rez->Count;
        if (count != 0) {
            group = *rez->GroupHandle;
            do {
                ULong index = rezNum - group->RezNum;
                ULong entries = group->Count;
                if (index < entries) {
                    entry = &group->Array[index];
                    break;
                }
                group = (RezGroup_t *)&group->Array[entries];
            } while (--count);
        }
    }
    return entry;
}

// FUNCTION: EVNOVA 0x00500f80
void ResourceDestroy(RezHeader_t *Input)
{
    int32_t groups;
    RezGroup_t *group;
    int32_t entries;
    RezEntry_t *entry;

    if (Input != 0) {
        if (Input->fp != 0) {
            fclose((FILE *)Input->fp);
            Input->fp = 0;
        }
        groups = Input->Count;
        if (groups != 0) {
            group = (RezGroup_t *)LockAHandle((Handle)Input->GroupHandle);
            do {
                entry = group->Array;
                entries = group->Count;
                do {
                    DeallocAHandle(entry->MemHand);
                    ++entry;
                } while (--entries);
                group = (RezGroup_t *)entry;
            } while (--groups);
        }
        DeallocAHandle(Input->GroupHandle);
        DeallocAHandle(Input->RezNames);
        Input->GroupHandle = 0;
        Input->RezNames = 0;
        Input->RezNameCount = 0;
        Input->Count = 0;
    }
}

/* free every loaded resource nobody holds */
// FUNCTION: EVNOVA 0x00501040
void ResourcePurgeCache(RezHeader_t *Input)
{
    ULong groups;
    RezGroup_t *group;
    ULong entries;
    RezEntry_t *entry;

    if (Input != 0) {
        groups = Input->Count;
        if (groups != 0) {
            group = (RezGroup_t *)LockAHandle((Handle)Input->GroupHandle);
            do {
                entries = group->Count;
                entry = group->Array;
                if (entries != 0) {
                    do {
                        if (entry->MemHand != 0 && !(entry->Flags & ENTRYFLAGSREFCOUNT)) {
                            DeallocAHandle(entry->MemHand);
                            entry->MemHand = 0;
                        }
                        ++entry;
                    } while (--entries);
                }
                group = kNextGroup(group);
            } while (--groups);
            UnlockAHandle((Handle)Input->GroupHandle);
        }
    }
}

/* a new number for the name, so that ResourceLoadHandle looks for a file of that name; -1: out of memory */
// FUNCTION: EVNOVA 0x005010f0
Word ResourceAddName(RezHeader_t *Input, const char *RezName)
{
    ULong tableSize;
    ULong growth;
    ULong nameLength;
    ULong oldSize;
    RezGroup_t **newHandle;
    ULong count;
    ULong i;
    ULong entries;
    ULong span;
    ULong rest;
    ULong id;
    ULong rezNum;
    RezName_t **nameHandle;
    RezGroup_t *group;
    RezGroup_t *newGroup;
    RezGroup_t *next;
    ULong left;
    RezEntry_t *entry;
    RezName_t *where;
    RezName_t *names;
    const char *colon;

    rezNum = ResourceGetRezNum(Input, RezName);
    if (rezNum == -1) {
        if ((Word8)RezName[0] >= '0' && (Word8)RezName[0] < (Word8)':') {
            colon = strchr(RezName, ':');
            if (colon != 0)
                RezName = colon + 1;
        }
        nameLength = strlen(RezName) + 1;
        if (Input->Count == 0) {
            RezGroup_t **firstHandle = (RezGroup_t **)AllocAHandle2(nameLength + sizeof(RezGroup_t), 0);

            if (firstHandle != 0) {
                RezName_t **handle;

                Input->Count = 1;
                Input->RezNameCount = 1;
                Input->GroupHandle = firstHandle;
                group = *firstHandle;
                group->Count = 1;
                group->RezNum = 1;
                group->Array[0].Length = 0;
                group->Array[0].MemHand = 0;
                group->Array[0].FileOffset = 0;
                group->Array[0].Flags = sizeof(RezGroup_t);
                memcpy(&group->Array[1], RezName, nameLength);
                handle = (RezName_t **)AllocAHandle2(sizeof(RezName_t), 0);
                Input->RezNames = handle;
                if (handle != 0) {
                    names = *handle;
                    names->RezNum = 1;
                    names->HashOffset = sizeof(RezGroup_t);
                    return 1;
                }
                DeallocAHandle(firstHandle);
                Input->GroupHandle = 0;
                Input->Count = 0;
                Input->RezNameCount = 0;
            }
            return -1;
        }
        /* the number: 1 when the first group starts above it, else one past the first group */
        count = Input->Count;
        growth = sizeof(RezEntry_t);
        group = *Input->GroupHandle;
        if (group->RezNum != 1) {
            if (group->RezNum >= 3) {
                growth += offsetof(RezGroup_t, Array);
                ++count;
            }
            rezNum = 1;
        } else {
            rezNum = group->Count + 1;
            if (count >= 2 && rezNum + 1 == kNextGroup(group)->RezNum) {
                growth -= offsetof(RezGroup_t, Array);
                --count;
            }
        }
        oldSize = GetAHandleSize((Handle)Input->GroupHandle);
        tableSize = oldSize + growth;
        newHandle = (RezGroup_t **)AllocAHandle2(tableSize + nameLength, 0);
        if (newHandle == 0)
            return -1;

        /* the first group, grown by one entry (and joined to the next when they now touch) */
        i = Input->Count;
        group = *Input->GroupHandle;
        newGroup = *newHandle;
        entries = group->Count;
        span = entries * sizeof(RezEntry_t);
        next = (RezGroup_t *)((char *)group + (span + offsetof(RezGroup_t, Array)));
        if (rezNum == 1) {
            newGroup->RezNum = 1;
            if (group->RezNum >= 3) {
                newGroup->Count = 1;
                next = group;
                newGroup = (RezGroup_t *)&newGroup->Array[1];
            } else {
                newGroup->Count = entries + 1;
                memcpy(&newGroup->Array[1], group->Array, span);
                newGroup = (RezGroup_t *)((char *)newGroup + span + sizeof(RezGroup_t));
            }
        } else {
            newGroup->Count = entries + 1;
            newGroup->RezNum = group->RezNum;
            memcpy(newGroup->Array, group->Array, span);
            if (i - 1 != 0 && next->RezNum == rezNum + 1) {
                newGroup->Count += next->Count;
                span = next->Count * sizeof(RezEntry_t);
                memcpy(&newGroup->Array[entries + 1], next->Array, span);
                next = (RezGroup_t *)((char *)next + span + offsetof(RezGroup_t, Array));
            }
            newGroup = (RezGroup_t *)((char *)newGroup + (newGroup->Count * sizeof(RezEntry_t) + offsetof(RezGroup_t, Array)));
        }

        /* the other groups and the old names as they were, the new name last */
        rest = oldSize - ((char *)next - *(char **)Input->GroupHandle);
        memcpy(newGroup, next, rest);
        newGroup = (RezGroup_t *)((char *)newGroup + rest);
        memcpy(newGroup, RezName, nameLength);

        /* every name offset moves by the growth; the new entry points at the new name */
        i = count;
        group = *newHandle;
        do {
            left = group->Count;
            entry = group->Array;
            id = group->RezNum;
            do {
                if (rezNum == id) {
                    entry->MemHand = 0;
                    entry->FileOffset = 0;
                    entry->Length = 0;
                    entry->Flags = tableSize;
                } else if (entry->Flags & ENTRYFLAGSNAMEOFFSETMASK) {
                    entry->Flags += growth;
                }
                ++id;
                ++entry;
            } while (--left);
            group = (RezGroup_t *)entry;
        } while (--i);
        DeallocAHandle(Input->GroupHandle);
        Input->GroupHandle = newHandle;
        Input->Count = count;

        /* the name index, kept sorted */
        nameHandle = Input->RezNames;
        if (nameHandle == 0) {
            nameHandle = (RezName_t **)AllocAHandle2(sizeof(RezName_t), 0);
            if (nameHandle != 0) {
                Input->RezNames = nameHandle;
                Input->RezNameCount = 1;
                names = *nameHandle;
                names->RezNum = rezNum;
                names->HashOffset = tableSize;
                return rezNum;
            }
            Input->RezNameCount = 0;
            return rezNum;
        }
        i = Input->RezNameCount;
        names = *nameHandle;
        do {
            names->HashOffset += growth;
            ++names;
        } while (--i);
        i = Input->RezNameCount + 1;
        nameHandle = (RezName_t **)ResizeAHandle((Handle)nameHandle, i * sizeof(RezName_t));
        Input->RezNames = nameHandle;
        if (nameHandle != 0) {
            ResourceFindName(Input, RezName, &where);
            names = where;
            memmove(where + 1, where, (i - 1) * sizeof(RezName_t) - ((char *)names - (char *)*nameHandle));
            names->RezNum = rezNum;
            names->HashOffset = tableSize;
            Input->RezNameCount = i;
        } else {
            Input->RezNameCount = 0;
        }
    }
    return rezNum;
}

// FUNCTION: EVNOVA 0x00501710
void *ResourceLoadByName(struct RezHeader_t *Input, const char *RezName)
{
    return LockAHandle(ResourceLoadHandleByName(Input, RezName));
}

/* from memory, from a file of the resource's name, or from the .rez; ResourceJustLoaded: it came off the disk */
// FUNCTION: EVNOVA 0x00501740
Handle ResourceLoadHandle(RezHeader_t *Input, Word RezNum)
{
    void **BufferHand;
    ULong memFlags;
    ULong Offset;
    ULong DataLength;
    ULong flags;
#if NOVA_VER <= 10006
    ULong left;
    ULong Unpacked;
#endif
    RezEntry_t *Entry;
    ULong PackedSize;
    unsigned char *PackedPtr;
    FILE *fp;
    ULong FileNameOffset;
    ULong ChunkSize;
    ULong size;
    ResourceDecompressorProcPtr decompress;
    char *FileName;

    ResourceJustLoaded = 0;
#if NOVA_VER <= 10006
    Entry = 0;
    if (Input != 0) {
        RezGroup_t *group;
        ULong index;
        ULong count;
        ULong entries;

        count = Input->Count;
        left = count;
        if (count != 0) {
            group = *Input->GroupHandle;
            do {
                index = RezNum - group->RezNum;
                entries = group->Count;
                if (index < entries) {
                    Entry = &group->Array[index];
                    break;
                }
                group = (RezGroup_t *)&group->Array[entries];
            } while (--left);
        }
    }
#else
    Entry = ResourceScan(Input, RezNum);
#endif
    if (Entry == 0)
        return 0;
    BufferHand = Entry->MemHand;
    Offset = Entry->FileOffset;
    DataLength = Entry->Length;
    flags = Entry->Flags;
#if NOVA_VER > 10006
    PackedSize = Entry->CompressedLength;
#endif
    Entry->Flags = flags + ENTRYFLAGSREFADD;
    if (BufferHand != 0) {
        if (*BufferHand) {
            SetHandlePurgeFlag(BufferHand, 0);
            return (Handle)BufferHand;
        }
        Entry->MemHand = 0;
        DeallocAHandle(BufferHand);
        BufferHand = 0;
    }
    memFlags = RezNum << kMemIdShift;
#if NOVA_VER <= 10006
    if (Offset & REZOFFSETFIXED)
#else
    if (flags & ENTRYFLAGSHIGHMEMORY)
#endif
        memFlags |= HANDLEFIXED;
    FileNameOffset = flags & ENTRYFLAGSNAMEOFFSETMASK;
    if (FileNameOffset != 0 && (Input->Flags & kFlagExternalOk) &&
        (!(flags & ENTRYFLAGSTESTED) || (flags & ENTRYFLAGSFILEFOUND))) {
        FileName = LockAHandle((Handle)Input->GroupHandle) + FileNameOffset;
        fp = OpenAFile(FileName, "rb");
        if (fp != 0) {
            size = fgetfilesize(fp);
            if (size != 0) {
                BufferHand = AllocAHandle2(size, memFlags);
                if (BufferHand != 0 &&
                    fread(LockAHandle((Handle)BufferHand), 1, size, fp) != size) {
                    DeallocAHandle(BufferHand);
                    BufferHand = 0;
                }
            }
            fclose(fp);
        }
        UnlockAHandle((Handle)Input->GroupHandle);
        Entry = ResourceScan(Input, RezNum);
        Entry->Flags |= ENTRYFLAGSTESTED | ENTRYFLAGSFILEFOUND;
        if (BufferHand != 0)
            goto Loaded;
        Entry->Flags &= ~ENTRYFLAGSFILEFOUND;
    }
    fp = (FILE *)Input->fp;
    if (fp != 0 && Offset != 0) {
#if NOVA_VER <= 10006
        fseek(fp, Offset & REZOFFSETMASK, SEEK_SET);
        if (Offset & REZOFFSETDECOMPMASK) {
            decompress = Input->DecompPtrs[((Offset >> REZOFFSETDECOMPSHIFT) & 3) - 1];
#else
        fseek(fp, Offset, SEEK_SET);
        if (flags & ENTRYFLAGSDECOMPMASK) {
            decompress = Input->DecompPtrs[((flags >> ENTRYFLAGSDECOMPSHIFT) & 3) - 1];
#endif
            if (decompress == 0)
                goto Fail;
#if NOVA_VER <= 10006
            Unpacked = fgetlong(fp);
            BufferHand = AllocAHandle2(Unpacked, memFlags);
            if (BufferHand == 0)
                goto Fail;
            PackedSize = DataLength - 4;
            DataLength = Unpacked;
#else
            if (DataLength == 0) {
                DataLength = fgetlong(fp);
                Entry->Length = DataLength;
                Entry->FileOffset += 4;
                Entry->CompressedLength -= 4;
            }
            BufferHand = AllocAHandle2(DataLength, memFlags);
            if (BufferHand == 0)
                goto Fail;
#endif
            ChunkSize = PackedSize < MAXBUFFER ? PackedSize : MAXBUFFER;
            PackedPtr = (unsigned char *)AllocAPointer(ChunkSize);
            if (PackedPtr == 0)
                goto FreeFail;
            do {
                size = ChunkSize < PackedSize ? ChunkSize : PackedSize;
                if (fread(PackedPtr, 1, size, fp) != size)
                    goto FreeFail; /* BUG: PackedPtr is not freed */
                decompress((unsigned char *)LockAHandle((Handle)BufferHand), PackedPtr, DataLength, size);
                DataLength = 0;
                PackedSize -= size;
            } while (PackedSize != 0);
            decompress(0, 0, 0, 0);
            DeallocAPointer(PackedPtr);
        } else {
            BufferHand = AllocAHandle2(DataLength, memFlags);
            if (BufferHand == 0 || fread(LockAHandle((Handle)BufferHand), 1, DataLength, fp) != DataLength)
                goto FreeFail;
        }
Loaded:
        UnlockAHandle((Handle)BufferHand);
        ResourceJustLoaded = 1;
        Entry = ResourceScan(Input, RezNum);
        Entry->MemHand = BufferHand;
        return (Handle)BufferHand;
    }
    goto Fail;
FreeFail:
    DeallocAHandle(BufferHand);
Fail:
    Entry = ResourceScan(Input, RezNum);
    Entry->Flags &= ~ENTRYFLAGSREFCOUNT;
    Entry->MemHand = 0;
    return 0;
}

// FUNCTION: EVNOVA 0x00501ce0
Handle ResourceLoadHandleByName(struct RezHeader_t *Input, const char *RezName)
{
    unsigned int num;

    num = ResourceGetRezNum(Input, RezName);
    if (num == -1) {
        num = ResourceAddName(Input, RezName);
        if (num == -1)
            return 0;
    }
    return ResourceLoadHandle(Input, num);
}

/* the last release makes the handle purgeable, or frees it when the file has no cache */
// FUNCTION: EVNOVA 0x00501d50
void ResourceRelease(RezHeader_t *Input, Word RezNum)
{
    RezEntry_t *entry;
    void **handle;
    ULong flags;

    entry = ResourceScan(Input, RezNum);
    if (entry != 0) {
        flags = entry->Flags;
        if (flags >= ENTRYFLAGSREFADD) {
            entry->Flags = flags - ENTRYFLAGSREFADD;
            if (((flags - ENTRYFLAGSREFADD) & ENTRYFLAGSREFCOUNT) == 0) {
                handle = entry->MemHand;
                if (handle != 0) {
                    UnlockAHandle((Handle)handle);
                    if (Input->Flags & kFlagDontCache) {
                        entry->MemHand = 0;
                        DeallocAHandle(handle);
                    } else {
                        SetHandlePurgeFlag(handle, kPurgeable);
                    }
                }
            }
        }
    }
}

/* the caller keeps the handle; the file forgets it */
// FUNCTION: EVNOVA 0x00501e30
void ResourceDetach(RezHeader_t *Input, Word RezNum)
{
    RezEntry_t *entry;

    entry = ResourceScan(Input, RezNum);
    if (entry != 0) {
        entry->MemHand = 0;
        entry->Flags &= ~ENTRYFLAGSREFCOUNT;
    }
}

/* -1 for an unknown name */
// FUNCTION: EVNOVA 0x00501eb0
Word ResourceGetRezNum(RezHeader_t *Input, const char *RezName)
{
    RezName_t *NamePtr;

    if (ResourceFindName(Input, RezName, &NamePtr) != 0)
        return NamePtr->RezNum;
    return -1;
}

/* 0 when the handle is found, else 1 */
// FUNCTION: EVNOVA 0x00501ef0
Word ResourceGetIDFromHandle(RezHeader_t *Input, Handle RezHand, int32_t *IDFound, char *NameBuffer,
                             Word NameBufferSize)
{
    RezGroup_t *group;
    ULong entries;
    char *text;
    ULong groups;
    ULong length;
    RezEntry_t *entry;
    char *src;

    if (Input != 0 && RezHand != 0) {
        groups = Input->Count;
        if (groups != 0) {
            group = *Input->GroupHandle;
            text = (char *)group;
            do {
                entries = group->Count;
                entry = group->Array;
                do {
                    if (entry->MemHand == RezHand) {
                        if (IDFound != 0)
                            *IDFound = group->RezNum + group->Count - entries;
                        if (NameBuffer != 0 && NameBufferSize != 0) {
                            if ((entry->Flags & ENTRYFLAGSNAMEOFFSETMASK) != 0) {
                                src = text + (entry->Flags & ENTRYFLAGSNAMEOFFSETMASK);
                                length = strlen(src);
                                if (length >= NameBufferSize)
                                    length = NameBufferSize - 1;
                                NameBuffer[length] = 0;
                                memcpy(NameBuffer, src, length);
                            } else {
                                NameBuffer[0] = 0;
                            }
                        }
                        return 0;
                    }
                    ++entry;
                } while (--entries);
                group = (RezGroup_t *)entry;
            } while (--groups);
        }
    }
    return 1;
}

#ifdef __cplusplus
}
#endif
