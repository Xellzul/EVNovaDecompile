// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib FmWin95Code */

#include <stdio.h>
#include <string.h>
#include "burgertypes.h"
#include "burger.h"
#include "burgerplat.h"
#include "win32.h"

#ifdef __cplusplus
extern "C" {
#endif

/* DirectorySearch_t holds the Win32 record as bytes */
#define FindData(dir) ((WIN32_FIND_DATAA *)(dir)->MyFindT)

#define kSearchOpen               1
#define kSearchStepping           2
#define kVolumeNameSize           0x40
#define kPathBuffer               0x2000

/* 1 and a cleared date when there is no such file */
Word GetFileModTimeNative(const char *FileName, TimeDate_t *Output)
{
    FILETIME time;
    SYSTEMTIME st;
    HANDLE file;

    file = CreateFileA(FileName, 0, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (file != INVALID_HANDLE_VALUE) {
        GetFileTime(file, 0, 0, &time);
        CloseHandle(file);
        FileTimeToLocalFileTime(&time, &time);
        FileTimeToSystemTime(&time, &st);
        Output->Milliseconds = st.wMilliseconds;
        Output->Second = st.wSecond;
        Output->Minute = st.wMinute;
        Output->Hour = st.wHour;
        Output->Day = st.wDay;
        Output->DayOfWeek = st.wDayOfWeek;
        Output->Month = st.wMonth;
        Output->Year = st.wYear;
        return 0;
    }
    FastMemSet(Output, 0, sizeof(TimeDate_t));
    return 1;
}

Word GetFileCreateTimeNative(const char *FileName, TimeDate_t *Output)
{
    FILETIME time;
    SYSTEMTIME st;
    HANDLE file;

    file = CreateFileA(FileName, 0, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (file != INVALID_HANDLE_VALUE) {
        GetFileTime(file, &time, 0, 0);
        CloseHandle(file);
        FileTimeToLocalFileTime(&time, &time);
        FileTimeToSystemTime(&time, &st);
        Output->Milliseconds = st.wMilliseconds;
        Output->Second = st.wSecond;
        Output->Minute = st.wMinute;
        Output->Hour = st.wHour;
        Output->Day = st.wDay;
        Output->DayOfWeek = st.wDayOfWeek;
        Output->Month = st.wMonth;
        Output->Year = st.wYear;
        return 0;
    }
    FastMemSet(Output, 0, sizeof(TimeDate_t));
    return 1;
}

/* 1 for a file, 0 for a directory or a missing one */
// FUNCTION: EVNOVA 0x004d9150
Word DoesFileExistNative(const char *FileName)
{
    if (GetFileAttributesA(FileName) & FILE_ATTRIBUTE_DIRECTORY)
        return 0;
    return 1;
}

// FUNCTION: EVNOVA 0x004d9180
Word OpenADirectory(DirectorySearch_t *Input, const char *Name)
{
    char path[FULLPATHSIZE];
    char pattern[FULLPATHSIZE];
    Word length;

    ExpandAPathToBufferNative(path, Name);
    length = strlen(path);
    strcpy(pattern, path);
    if (length != 0 && path[length - 1] != '\\')
        strcat(pattern, "\\");
    strcat(pattern, "*.*");
    Input->FindHandle = FindFirstFileA(pattern, (WIN32_FIND_DATAA *)Input->MyFindT);
    if (Input->FindHandle != INVALID_HANDLE_VALUE) {
        Input->HandleOk = kSearchOpen;
        return 0;
    }
    return 1;
}

static void ConvertDosDate(TimeDate_t *out, FILETIME *in)
{
    SYSTEMTIME st;

    FileTimeToLocalFileTime(in, in);
    FileTimeToSystemTime(in, &st);
    out->Milliseconds = st.wMilliseconds;
    out->Second = st.wSecond;
    out->Minute = st.wMinute;
    out->Hour = st.wHour;
    out->Day = st.wDay;
    out->DayOfWeek = st.wDayOfWeek;
    out->Month = st.wMonth;
    out->Year = st.wYear;
}

/* the next entry, skipping "." and ".."; 1 at the end */
// FUNCTION: EVNOVA 0x004d9280
Word GetADirectoryEntry(DirectorySearch_t *Input)
{
    Word32 flags;

    for (;;) {
        if (Input->HandleOk == kSearchStepping && FindNextFileA(Input->FindHandle, FindData(Input)) == 0)
            return 1;
        Input->HandleOk = kSearchStepping;
        strcpy(Input->Name, FindData(Input)->cFileName);
        flags = FindData(Input)->dwFileAttributes;
        Input->Dir = 0;
        Input->Hidden = 0;
        Input->System = 0;
        Input->Locked = 0;
        if (!(flags & FILE_ATTRIBUTE_DIRECTORY))
            break;
        Input->Dir = 1;
        if (strcmp(".", Input->Name) != 0 && strcmp("..", Input->Name) != 0)
            break;
    }
    if (flags & FILE_ATTRIBUTE_HIDDEN)
        Input->Hidden = 1;
    if (flags & FILE_ATTRIBUTE_SYSTEM)
        Input->System = 1;
    if (flags & FILE_ATTRIBUTE_READONLY)
        Input->Locked = 1;
    ConvertDosDate(&Input->Create, &FindData(Input)->ftCreationTime);
    ConvertDosDate(&Input->Modify, &FindData(Input)->ftLastWriteTime);
    /* BUG: the size halves are swapped: any file with a non-zero low word reads as 0xffffffff */
    if (FindData(Input)->nFileSizeLow != 0)
        Input->FileSize = 0xffffffff;
    else
        Input->FileSize = FindData(Input)->nFileSizeHigh;
    return 0;
}

// FUNCTION: EVNOVA 0x004d94b0
void CloseADirectory(struct DirectorySearch_t *Input)
{
    if (Input->HandleOk != 0) {
        FindClose(Input->FindHandle);
        Input->HandleOk = 0;
        Input->FindHandle = 0;
    }
}

/* an empty directory too; 0 on success */
// FUNCTION: EVNOVA 0x004d94f0
Word DeleteAFileNative(const char *FileName)
{
    if (DeleteFileA(FileName) == 0 && RemoveDirectoryA(FileName) == 0)
        return 1;
    return 0;
}

/* 0 when the directory is there afterwards */
static int32_t DirCreate(const char *path)
{
    SECURITY_ATTRIBUTES sa;

    sa.nLength = sizeof(sa);
    sa.lpSecurityDescriptor = 0;
    sa.bInheritHandle = 0;
    if (CreateDirectoryA(path, &sa) == 0 && GetLastError() != ERROR_ALREADY_EXISTS)
        return 1;
    return 0;
}

/* every directory along the path; 0 once the last exists */
// FUNCTION: EVNOVA 0x004d9530
Word CreateDirectoryPathNative(char *FileName)
{
    char *p;
    unsigned char saved;
    int32_t failed;

    if (DirCreate(FileName) == 0)
        return 0;
    if (FileName[0] != 0) {
        p = FileName;
        if (FileName[0] != 0 && FileName[1] == ':')
            p = p + 2;
        if (*p == '\\')
            ++p;
        do {
            if ((p = strchr(p, '\\')) == 0)
                p = strchr(FileName, 0);
            saved = *p;
            *p = 0;
            failed = DirCreate(FileName);
            *p = saved;
            ++p;
        } while (saved != 0);
        if (failed == 0)
            return 0;
    }
    return 1;
}

/* ":volume:dir:file" becomes "X:\dir\file", or "\\volume\dir\file" when no drive carries it; ".Dn:" is drive n */
// FUNCTION: EVNOVA 0x004d9680
void ExpandAPathToBufferNative(char *BufferPtr, const char *FileName)
{
    char path[FULLPATHSIZE];
    Word8 c;
    Word8 next;
    Word t;
    Word index;
    Word device;
    char *src;

    ExpandAPathToBuffer(path, FileName);
    device = -1;
    src = path;
    if ((Word8)path[0] == ':') {
        index = 0;
        do {
            ++index;
            c = ((Word8 *)src)[index];
        } while (c != ':' && c != 0);
        next = ((Word8 *)src)[index + 1];
        src[index] = ':';
        src[index + 1] = 0;
        device = FindAVolumeByName(src);
        src[index] = c;
        src[index + 1] = next;
        if (device == -1) {
            *BufferPtr++ = '\\';
        } else {
            src += index;
            if (c != 0)
                ++src;
        }
    } else if ((Word8)src[0] == '.') {
        t = (Word8)src[1];
        if (t >= 'a' && t < 'z' + 1)
            t &= 0xdf;
        if (t == 'D') {
            index = 2;
            device = 0;
            for (;;) {
                t = ((Word8 *)src)[index];
                if (t == ':') {
                    ++index;
                    break;
                }
                if (t < '0' || t >= '9' + 1) {
                    index = 0;
                    device = -1;
                    break;
                }
                ++index;
                device = device * 10 + (t - '0');
            }
            src += index;
        }
    }
    if (device != -1) {
        BufferPtr[0] = (device + 'A');
        BufferPtr[1] = ':';
        BufferPtr[2] = '\\';
        BufferPtr += 3;
    }
    if (*src != 0) {
        do {
            c = *src++;
            if (c == ':')
                c = '\\';
            *BufferPtr++ = c;
        } while (c != 0);
        BufferPtr -= 2;
        if ((Word8)*BufferPtr != '\\')
            ++BufferPtr;
    }
    *BufferPtr = 0;
}

Word ChangeADirectory(const char *DirName)
{
    if (SetCurrentDirectoryA(DirName))
        return 0;
    return -1;
}

/* ":label:" of the drive in a new pointer, or 0 */
// FUNCTION: EVNOVA 0x004d9820
char *GetAVolumeName(Word DriveNum)
{
    char label[kVolumeNameSize];
    char root[8];
    char *result;
    Word oldMode;
    Word length;

    root[0] = DriveNum + 'A';
    root[1] = ':';
    root[2] = '\\';
    root[3] = 0;
    oldMode = SetErrorMode(SEM_FAILCRITICALERRORS);
    result = 0;
    if (GetVolumeInformationA(root, label, sizeof(label), 0, 0, 0, 0, 0) != 0) {
        length = strlen(label);
        if (length != 0) {
            result = (char *)AllocAPointer(length + 3);
            if (result != 0) {
                result[0] = ':';
                memcpy(result + 1, label, length);
                result[length + 1] = ':';
                result[length + 2] = 0;
            }
        }
    }
    SetErrorMode(oldMode);
    return result;
}

/* leaves the file position where it was */
// FUNCTION: EVNOVA 0x004d9920
ULong fgetfilesize(FILE *fp)
{
    int32_t here;
    int32_t length;

    here = ftell(fp);
    fseek(fp, 0, SEEK_END);
    length = ftell(fp);
    fseek(fp, here, SEEK_SET);
    return length;
}

extern char *getenv(const char *name);

#define kVolumeNameLen  3

// FUNCTION: EVNOVA 0x004d9990
void SetDefaultPrefixs(void)
{
    char dir[MAX_PATH];
    char *path;
    char *env;

    path = ConvertNativePathToPath("");
    if (path != 0) {
        SetAPrefix(kPrefixCurrent, path);
        DeallocAPointer(path);
    }

    path = ConvertNativePathToPath(__argv[0]);
    if (path != 0) {
        SetAPrefix(kPrefixApp, path);
        DeallocAPointer(path);
        PopAPrefix(kPrefixApp);
    }

    GetSystemDirectoryA(dir, MAX_PATH);
    path = ConvertNativePathToPath(dir);
    if (path != 0) {
        SetAPrefix(PREFIXSYSTEM, path);
        path[kVolumeNameLen] = 0;
        SetAPrefix(PREFIXBOOT, path);
        DeallocAPointer(path);
    }

    env = getenv("APPDATA");
    if (env != 0) {
        path = ConvertNativePathToPath(env);
    } else {
        GetWindowsDirectoryA(dir, MAX_PATH);
        path = ConvertNativePathToPath(dir);
    }
    if (path != 0) {
        SetAPrefix(PREFIXPREFS, path);
        DeallocAPointer(path);
    }
}

// FUNCTION: EVNOVA 0x004d9b10
char *ConvertNativePathToPath(const char *FileName)
{
    char full[kPathBuffer];
    char out[kPathBuffer];
    char *filePart;
    char *dst;
    char *src;
    Word c;
    Word len;
    char *result;

    dst = out;
    src = full;
    if (*FileName == 0)
        FileName = ".";
    GetFullPathNameA(FileName, kPathBuffer, src, &filePart);
    if (src[0] == '\\' && src[1] == '\\') {
        *dst++ = ':';
        src += 2;
    } else {
        c = src[0];
        if (c >= 'a' && c < 'z' + 1)
            c &= 0xdf;
        src += 3;
        dst[0] = '.';
        dst[1] = 'D';
        ToAscii(dst + 2, c - 'A', 0);
        dst += strlen(dst);
        *dst++ = ':';
    }
    c = *src;
    while (c != 0) {
        if (c == '\\')
            c = ':';
        *dst = c;
        ++src;
        c = *src;
        ++dst;
    }
    len = dst - out;
    if (len != 0 && out[len - 1] != ':')
        out[len++] = ':';

    result = (char *)AllocAPointer(len + 1);
    if (result != 0) {
        if (len != 0)
            memcpy(result, out, len);
        result[len] = 0;
    }
    return result;
}

#ifdef __cplusplus
}
#endif
