// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib FmFileManager */

#include <stdio.h>
#include <stdlib.h>

#include "burgertypes.h"
#include "burger.h"
#include "burgerplat.h"

#ifdef __cplusplus
extern "C" {
#endif

#define kFirstHardDrive 2                        /* C: */

Word SaveAFileFP(evn_FILE *Filefp, const void *DataPtr, uint32_t Length);
void **LoadAFileHandleFP(evn_FILE *Filefp);

Handle PrefixHandles[PREFIXMAX];                 /* 0x0087071c */
static Word8 SetPfxInited;                       /* 0x00867488 */

// FUNCTION: EVNOVA 0x004f1cb0
void ReleasePrefixs(void)
{
    Word i;
    Handle *p;

    for (i = 0, p = PrefixHandles; i < PREFIXMAX; i++) {
        DeallocAHandle(*p);
        *p = 0;
        p++;
    }
}

// FUNCTION: EVNOVA 0x004f1cf0
Word DoesFileExist(const char *FileName)
{
    char path[FULLPATHSIZE];

    ExpandAPathToBufferNative(path, FileName);
    return DoesFileExistNative(path);
}

// FUNCTION: EVNOVA 0x004f1d30
Word CreateDirectoryPath(const char *FileName)
{
    char expanded[FULLPATHSIZE];

    ExpandAPathToBufferNative(expanded, FileName);
    return CreateDirectoryPathNative(expanded);
}

/* passes over directories and empty files; 1 at the end */
// FUNCTION: EVNOVA 0x004f1d70
Word GetADirectoryEntryExtension(DirectorySearch_t *Input, const char *ExtPtr)
{
    char *found;

    while (GetADirectoryEntry(Input) == 0) {
        if (Input->Dir == 0 && Input->FileSize != 0) {
            found = GetFileExtension(Input->Name);
            if (found != 0 && stricmp(found, ExtPtr) == 0)
                return 0;
        }
    }
    return 1;
}

// FUNCTION: EVNOVA 0x004f1df0
FILE *OpenAFile(const char *FileName, const char *type)
{
    char expanded[FULLPATHSIZE];

    ExpandAPathToBufferNative(expanded, FileName);
    return fopen(expanded, type);
}

#define kCopyBuffer 0x10000

Word CopyAFile(const char *DestFile, const char *SrcFile)
{
    FILE *in;
    FILE *out;
    void *buffer;
    ULong size;
    ULong chunk;
    Word result;

    result = 1;
    buffer = AllocAPointer(kCopyBuffer);
    if (buffer != 0) {
        in = OpenAFile(SrcFile, "rb");
        if (in != 0) {
            out = OpenAFile(DestFile, "wb");
            if (out != 0) {
                result = 0;
                size = fgetfilesize(in);
                while (size != 0) {
                    chunk = size;
                    if (chunk > kCopyBuffer)
                        chunk = kCopyBuffer;
                    if (fread(buffer, 1, chunk, in) != chunk ||
                        fwrite(buffer, 1, chunk, out) != chunk) {
                        result = 1;
                        break;
                    }
                    size -= chunk;
                }
                if (fclose(out) != 0)
                    result = 1;
            }
            fclose(in);
        }
        DeallocAPointer(buffer);
    }
    return result;
}

// FUNCTION: EVNOVA 0x004f1e30
Word DeleteAFile(const char *FileName)
{
    char path[FULLPATHSIZE];

    ExpandAPathToBufferNative(path, FileName);
    return DeleteAFileNative(path);
}

/* the prefix ("8:" when none is given) expanded, "." and ".." resolved, one ':' at the end */
// FUNCTION: EVNOVA 0x004f1e70
void ExpandAPathToBuffer(char *BufferPtr, const char *FileName)
{
    Word length;
    Word index;
    Handle prefix;
    Word Temp;
    Word c;

    prefix = 0;
    if (FileName == 0)
        FileName = "";
    length = strlen(FileName);
    if (length != 0) {
        Temp = (Word8)FileName[0];
        index = 1;
        if (Temp == ':')
            goto Copy;
        if (Temp == '.' && ((Word8)FileName[1] == 'D' || (Word8)FileName[1] == 'd'))
            goto Copy;
        if (Temp == '$') {
            Temp = PREFIXSYSTEM;
            goto Skip;
        }
        if (Temp == '*') {
            Temp = PREFIXBOOT;
            goto Skip;
        }
        if (Temp == '@') {
            Temp = PREFIXPREFS;
            goto Skip;
        }
        if (Temp < '0' || Temp >= '9' + 1) {
Current:
            Temp = kPrefixCurrent;
            goto Lookup;
        }
        Temp &= 0xf;
        for (;;) {
            if (index == length || (c = ((Word8 *)FileName)[index]) == ':') {
                if (Temp >= PREFIXMAX)
                    goto Current;
                goto Skip;
            }
            if (c < '0' || c >= '9' + 1)
                goto Current;
            Temp = Temp * 10 + (c & 0xf);
            ++index;
        }
    }
    goto Current;
Skip:
    if (length != index && ((Word8 *)FileName)[index] == ':')
        ++index;
    length -= index;
    FileName += index;
Lookup:
    prefix = PrefixHandles[Temp];
    index = 1;
    if (prefix != 0)
        index = GetAHandleSize(prefix);
    if ((Word8)FileName[0] == '.') {
        ++FileName;
        --length;
        --index;
        while ((Word8)FileName[0] == '.') {
            if (index != 0) {
                Word8 *work;

                --index;
                work = (Word8 *)*prefix;
                do {
                    --index;
                } while (index != -1 && work[index] != ':');
                ++index;
            }
            ++FileName;
            --length;
        }
        if ((Word8)FileName[0] == ':') {
            ++FileName;
            --length;
        }
        ++index;
    }
Copy:
    --index;
    if (index != 0 && prefix != 0)
        memcpy(BufferPtr, *prefix, index);
    if (length != 0)
        memcpy(BufferPtr + index, FileName, length);
    index += length;
    if (index != 0 && ((Word8 *)BufferPtr)[index - 1] != ':') {
        BufferPtr[index] = ':';
        ++index;
    }
    BufferPtr[index] = 0;
}

/* 0, or -1 for a bad number or no memory */
// FUNCTION: EVNOVA 0x004f20b0
unsigned int SetAPrefix(unsigned int PrefixNum, const char *PrefixName)
{
    char path[FULLPATHSIZE];
    Handle handle;

    if (SetPfxInited == 0) {
        SetPfxInited = 1;
        atexit(ReleasePrefixs);
    }
    if (PrefixNum < PREFIXMAX) {
        handle = 0;
        /* no name, or one that expands to an empty one, clears the prefix */
        if (PrefixName != 0 && PrefixName[0] != 0) {
            ExpandAPathToBuffer(path, PrefixName);
            if (path[0] != 0) {
                handle = StrCopyHandle(path);
                if (handle == 0)
#if NOVA_VER <= 10006
                    goto Failed;
#else
                    return -1;
#endif
            }
        }
        DeallocAHandle(PrefixHandles[PrefixNum]);
        PrefixHandles[PrefixNum] = handle;
        return 0;
#if NOVA_VER <= 10006
Failed:
        return -1;
#endif
    }
    NonFatal("Invalid prefix number\n");
    return -1;
}

/* a copy in a new pointer, "" when unset */
static char *GetAPrefix(Word PrefixNum)
{
    Handle handle;
    Word length;
    char *result;

    if (PrefixNum < PREFIXMAX) {
        handle = PrefixHandles[PrefixNum];
        if (handle == 0)
            return (char *)AllocAPointerClear(1);
        length = GetAHandleSize(handle);
        result = (char *)AllocAPointer(length);
        if (result != 0)
            memcpy(result, *handle, length);
        return result;
    }
    NonFatal("Invalid prefix number\n");
    return 0;
}

/* drop the last directory from prefix PrefixNum */
// FUNCTION: EVNOVA 0x004f21b0
void PopAPrefix(unsigned int PrefixNum)
{
    char *path;
    char *end;
    Word length;

    path = GetAPrefix(PrefixNum);
    if (path != 0) {
        length = strlen(path);
        if (length < 3) {
            path[0] = 0;
        } else {
            end = path + (length - 2);
            do {
                if ((Word8)*end == ':')
                    break;
                --end;
            } while (end != path);
            *end = 0;
        }
        SetAPrefix(PrefixNum, path);
        DeallocAPointer(path);
    }
}

// FUNCTION: EVNOVA 0x004f22b0
void fwritelong(Word32 Val, evn_FILE *fp)
{
    fwrite(&Val, 1, 4, fp);
}

// FUNCTION: EVNOVA 0x004f22e0
void fwritestr(const char *ValPtr, evn_FILE *fp)
{
    fwrite(ValPtr, 1, strlen(ValPtr) + 1, fp);
}

// FUNCTION: EVNOVA 0x004f2310
Word32 fgetlong(evn_FILE *fp)
{
    int32_t value;

    fread(&value, 1, 4, fp);
    return value;
}

/* reads to the NUL even past a full buffer; 1 on the NUL, 0 at the end of the file */
// FUNCTION: EVNOVA 0x004f2350
Word fgetstr(char *Input, Word Length, FILE *fp)
{
    char *end;
    int32_t c;

    end = Input + Length;
    for (;;) {
        c = fgetc(fp);
        if (!c || c == -1)
            break;
        if (Input < end - 1)
            *Input++ = c;
    }
    if (Length != 0)
        *Input = 0;
    if (c != 0)
        return 0;
    return 1;
}

// FUNCTION: EVNOVA 0x004f23d0
Word SaveAFile(const char *FileName, const void *DataPtr, uint32_t Length)
{
    FILE *file;

    file = OpenAFile(FileName, "wb");
    if (file != 0)
        return SaveAFileFP(file, DataPtr, Length);
    NonFatal("Can't open the file to save to\n");
    return 0;
}

// FUNCTION: EVNOVA 0x004f2430
Word SaveAFileFP(evn_FILE *Filefp, const void *DataPtr, uint32_t Length)
{
    uint32_t written;
    int closed;

    if (Filefp != 0) {
        written = fwrite(DataPtr, 1, Length, Filefp);
        closed = fclose(Filefp);
        if (written == Length && closed == 0)
            return 1;
    }
    NonFatal("Error in saving file contents\n");
    return 0;
}

Word SaveATextFile(const char *FileName, const void *DataPtr, uint32_t Length)
{
    FILE *file;
    uint32_t written;
    int closed;

    file = OpenAFile(FileName, "w");
    if (file == 0) {
        NonFatal("Can't open the file to save to\n");
        return 0;
    }
    written = fwrite(DataPtr, 1, Length, file);
    closed = fclose(file);
    if (written == Length && closed == 0)
        return 1;
    NonFatal("Error in saving file contents\n");
    return 0;
}

// FUNCTION: EVNOVA 0x004f24c0
void *LoadAFile(const char *FileName, uint32_t *Length)
{
    FILE *fp;

    fp = OpenAFile(FileName, "rb");
    if (fp != 0)
        return LoadAFileFP(fp, Length);
    NonFatal("File %s was not found\n", FileName);
    if (Length != 0)
        *Length = 0;
    return 0;
}

/* for a name already expanded */
void *LoadAFileNative(const char *FileName, uint32_t *Length)
{
    FILE *fp;

    fp = fopen(FileName, "rb");
    if (fp != 0)
        return LoadAFileFP(fp, Length);
    NonFatal("File not found\n");
    if (Length != 0)
        *Length = 0;
    return 0;
}

/* closes the file */
// FUNCTION: EVNOVA 0x004f2530
void *LoadAFileFP(FILE *fp, uint32_t *length)
{
    ULong size;
    void *data;

    data = 0;
    size = 0;
    if (fp != 0) {
        size = fgetfilesize(fp);
        if (size == 0) {
            NonFatal("Empty file\n");
        } else {
            data = AllocAPointer(size);
            if (data != 0 && fread(data, 1, size, fp) != size) {
                DeallocAPointer(data);
                data = 0;
                size = 0;
                NonFatal("Error in loading file\n");
            }
        }
        fclose(fp);
    }
    if (length != 0)
        *length = size;
    return data;
}

// FUNCTION: EVNOVA 0x004f25f0
void **LoadAFileHandle(const char *FileName)
{
    FILE *file;

    file = OpenAFile(FileName, "rb");
    if (file != 0)
        return LoadAFileHandleFP(file);
    NonFatal("File %s was not found\n", FileName);
    return 0;
}

/* closes the file */
// FUNCTION: EVNOVA 0x004f2650
void **LoadAFileHandleFP(evn_FILE *Filefp)
{
    ULong size;
    ULong got;
    void **h;

    h = 0;
    if (Filefp != 0) {
        size = fgetfilesize(Filefp);
        if (size == 0) {
            NonFatal("Empty file\n");
        } else {
            h = AllocAHandle2(size, 0);
            if (h != 0) {
                got = fread(LockAHandle((Handle)h), 1, size, Filefp);
                UnlockAHandle((Handle)h);
                if (got != size) {
                    DeallocAHandle(h);
                    h = 0;
                    NonFatal("Error in loading file\n");
                }
            }
        }
        fclose(Filefp);
    }
    return h;
}

/* the drive number carrying ":name:", or -1 */
// FUNCTION: EVNOVA 0x004f2720
Word FindAVolumeByName(const char *VolumeName)
{
    Word drive;
    int differ;
    Word oldFlag;
    char *volume;

    drive = kFirstHardDrive;
    oldFlag = SetErrBombFlag(0);
    do {
        volume = GetAVolumeName(drive);
        if (volume != 0) {
            differ = stricmp(volume, VolumeName);
            DeallocAPointer(volume);
            if (differ == 0) {
                SetErrBombFlag(oldFlag);
                return drive;
            }
        }
    } while (++drive < kDriveCount);
    SetErrBombFlag(oldFlag);
    return -1;
}

#ifdef __cplusplus
}
#endif
