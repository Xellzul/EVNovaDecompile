// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* the file tool on Win32: special folders, volumes, paths, files */

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "macport.h"
#include "win32.h"
#include "atfiletool.h"

#define kPathMax                 520 /* two MAX_PATHs */
#define kFirstDrive              2   /* C: first; A: last; B: left out */

/* to one of the special folders */
// FUNCTION: EVNOVA 0x00509fb7
int32_t _FT_PathGoTo(void *ref, int32_t folder)
{
    char path[kPathMax];
    char full[kPathMax];
    HANDLE token;
    char *filePart;
    ULong len;
    int32_t err;
    FolderSpec **spec = ref;
    ULong i;
    char *home;
    SHGetFolderPathProc getFolderPath;
    UserProfileDirProc userProfileDir;
    AllUsersProfileDirProc allUsersProfileDir;
    OpenProcessTokenProc openToken;

    err = 0;
    token = 0;
    filePart = 0;
    home = 0;
    ASSERT(spec != 0);
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    getFolderPath = (SHGetFolderPathProc)GetProcAddress(GetModuleHandleA("shell32.dll"),
                                                        "SHGetFolderPathA");
    switch (folder) {
    case kFolderDocuments:
        if (getFolderPath != 0 &&
            getFolderPath(0, CSIDL_PERSONAL | CSIDL_FLAG_CREATE, 0, 0, path) == 0)
            break;
        if (getFolderPath != 0)
            TRACE_TEXT(GetLastError(), 0);
        home = getenv("HOMEPATH");
        if (home != 0) {
            StringCopySafe(path, home, sizeof(path));
            break;
        }
        THROW_IF_REMAP((len = GetSystemDirectoryA(path, sizeof(path))) == 0, GetLastError());
        THROW_IF(len > sizeof(path), kFTErrUnexpected);
        break;

    case kFolderTemporary:
        if (getFolderPath != 0 &&
            getFolderPath(0, CSIDL_INTERNET_CACHE | CSIDL_FLAG_CREATE, 0, 0, path) == 0)
            break;
        if (getFolderPath != 0)
            TRACE_TEXT(GetLastError(), 0);
        THROW_IF_REMAP((len = GetTempPathA(sizeof(path), path)) == 0, GetLastError());
        THROW_IF(len > sizeof(path), kFTErrUnexpected);
        break;

    case kFolderAppData:
    case kFolderUserData:
        if (getFolderPath != 0 &&
            getFolderPath(0, CSIDL_APPDATA | CSIDL_FLAG_CREATE, 0, 0, path) == 0)
            break;
        if (getFolderPath != 0)
            TRACE_TEXT(GetLastError(), 0);
        openToken = (OpenProcessTokenProc)GetProcAddress(GetModuleHandleA("advapi32.dll"),
                                                         "OpenProcessToken");
        if (openToken != 0 &&
            (userProfileDir = (UserProfileDirProc)GetProcAddress(
                 GetModuleHandleA("userenv.dll"), "GetUserProfileDirectoryA")) != 0) {
            THROW_IF_REMAP(!openToken(GetModuleHandleA(0), TOKEN_QUERY, &token), GetLastError()); /* BUG: GetCurrentProcess() is meant */
            len = sizeof(path);
            THROW_IF_REMAP(!userProfileDir(token, path, &len), GetLastError());
            THROW_IF(len > sizeof(path), kFTErrUnexpected);
        } else {
            THROW_IF_REMAP((len = GetSystemDirectoryA(path, sizeof(path))) == 0, GetLastError());
            THROW_IF(len > sizeof(path), kFTErrUnexpected);
        }
        break;

    case kFolderApplication:
        THROW_IF_REMAP((len = GetModuleFileNameA(GetModuleHandleA(0), path, sizeof(path))) == 0,
                       GetLastError());
        THROW_IF(len > sizeof(path), kFTErrUnexpected);
        for (i = StringGetLength(path); i >= 3; i--) {
            if (path[i] == '\\') {
                path[i] = 0;
                break;
            }
        }
        if (i < 3)
            path[3] = 0;
        break;

#if NOVA_VER > 10006
    case kFolderShared:
        if (getFolderPath != 0 &&
            getFolderPath(0, CSIDL_COMMON_APPDATA | CSIDL_FLAG_CREATE, 0, 0, path) == 0)
            break;
        if (getFolderPath != 0)
            TRACE_TEXT(GetLastError(), 0);
        allUsersProfileDir = (AllUsersProfileDirProc)GetProcAddress(
            GetModuleHandleA("userenv.dll"), "GetAllUsersProfileDirectoryA");
        if (allUsersProfileDir != 0) {
            len = sizeof(path);
            THROW_IF_REMAP(!allUsersProfileDir(path, &len), GetLastError());
            THROW_IF(len > sizeof(path), kFTErrUnexpected);
            break;
        } else {
            THROW_IF_REMAP((len = GetSystemDirectoryA(path, sizeof(path))) == 0, GetLastError());
            THROW_IF(len > sizeof(path), kFTErrUnexpected);
        }
        break;
#endif

    default:
        break;
    }
    THROW_IF_REMAP(GetFullPathNameA(path, sizeof(full) - 1, full, &filePart) == 0, GetLastError());
    THROW_IF(!((full[0] >= 'A' && full[0] <= 'Z') || (full[0] >= 'a' && full[0] <= 'z')), kFTErrUnexpected);
    THROW_IF(full[1] != ':' || full[2] != '\\', kFTErrUnexpected);
    i = StringGetLength(full);
    if (i > 3 && full[i - 1] == '\\')
        full[i - 1] = 0;
    THROW_ERR(_FT_PathGoToDrive(spec, full[0], full + 2));

done:
    if (token != 0)
        CloseHandle(token);
    return err;
}

/* to a volume by its name or its letter */
// FUNCTION: EVNOVA 0x0050a3b7
int32_t _FT_PathGoToVolumeName(FolderSpec **spec, const unsigned char *volume)
{
    int32_t err;
    ULong drives, bit, pass, drive;
    unsigned int oldMode, type;
    char want[MAX_PATH];
    char fsName[MAX_PATH];
    char name[MAX_PATH];
    uint32_t serial;
    uint32_t maxComponent;
    uint32_t fsFlags;
    char root[4];

    err = 0;
    ASSERT(spec != 0);
    ASSERT(volume != 0);
    ASSERT(volume[0] != 0);
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    String2Upper(P2CStringCopy(want, volume));
    THROW_IF_REMAP((drives = GetLogicalDrives()) == 0, GetLastError());
    oldMode = SetErrorMode(SEM_FAILCRITICALERRORS);
    if (((1UL << (want[0] - 'A')) & drives) != 0 && want[1] == 0) {
        root[0] = want[0];
        root[1] = ':';
        root[2] = '\\';
        root[3] = 0;
        if (GetVolumeInformationA(root, name, MAX_PATH, &serial, &maxComponent, &fsFlags,
                                  fsName, MAX_PATH) != 0) {
            drive = want[0] - 'A';
            drives = 0;
        }
    }
    for (pass = 0; drives != 0 && pass < 3; pass++) {
        for (drive = 0; drives != 0 && drive < kDriveCount - 1; drive++) {
            bit = 1UL << drive;
            if ((drives & bit) == 0)
                continue;
            drives &= ~bit; /* BUG: before the pass test, so only pass 0 ever matches */
            root[0] = 'A' + drive;
            root[1] = ':';
            root[2] = '\\';
            root[3] = 0;
            switch (type = GetDriveTypeA(root)) {
            case DRIVE_UNKNOWN:
                if (pass != 2)
                    continue;
                break;
            case DRIVE_NO_ROOT_DIR:
                continue;
            case DRIVE_REMOVABLE:
                if (pass != 2)
                    continue;
                break;
            case DRIVE_FIXED:
                if (pass != 0)
                    continue;
                break;
            case DRIVE_REMOTE:
            case DRIVE_CDROM:
                if (pass != 1)
                    continue;
                break;
            case DRIVE_RAMDISK:
                if (pass != 0)
                    continue;
                break;
            default:
                if (pass != 2)
                    continue;
                break;
            }
            if (GetVolumeInformationA(root, name, MAX_PATH, &serial, &maxComponent, &fsFlags,
                                      fsName, MAX_PATH) != 0 && fsName[0] != 0) {
                /* BUG: compares the file system's name, not the volume label */
                if (StringCompare(String2Upper(fsName), want) == 0)
                    break;
            }
        }
        if (drive < kDriveCount - 1)
            break;
    }
    SetErrorMode(oldMode);
    THROW_IF(drive == kDriveCount - 1, kFTErrPathNotFound); /* BUG: also when it is drive Z: */
    THROW_ERR(_FT_PathGoToDrive(spec, ('A' + drive), "\\"));
done:
    return err;
}

/* the volumes count from 1 */
// FUNCTION: EVNOVA 0x0050a646
int32_t _FT_PathGoToVolume(FolderSpec **spec, ULong index)
{
    int32_t err;
    ULong drives, i, drive;
    unsigned int oldMode;
    char fsName[MAX_PATH];
    char name[MAX_PATH];
    uint32_t serial;
    uint32_t maxComponent;
    uint32_t fsFlags;
    char root[4];

    err = 0;
    ASSERT(spec != 0);
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    THROW_IF_REMAP((drives = GetLogicalDrives()) == 0, GetLastError());
    oldMode = SetErrorMode(SEM_FAILCRITICALERRORS);
    for (i = 0; i < kDriveCount - 1; i++) {
        drive = (i + kFirstDrive) % kDriveCount;
        if ((1UL << drive) & drives) {
            root[0] = 'A' + drive;
            root[1] = ':';
            root[2] = '\\';
            root[3] = 0;
            if (GetDriveTypeA(root) != DRIVE_NO_ROOT_DIR &&
                GetVolumeInformationA(root, name, MAX_PATH, &serial, &maxComponent,
                                      &fsFlags, fsName, MAX_PATH) != 0 &&
                --index == 0)
                break;
        }
    }
    SetErrorMode(oldMode);
    THROW_IF(index > 1, kFTErrFileNotFound);
    if (index != 0) {
        err = kFTErrFileNotFound;
    } else {
        THROW_ERR(_FT_PathGoToDrive(spec, ('A' + drive), "\\"));
    }
done:
    return err;
}

/* `leaf' gets the name left, as a Pascal string */
// FUNCTION: EVNOVA 0x0050a798
int32_t _FT_PathGoToParent(FolderSpec **spec, unsigned char *leaf)
{
    int32_t err;
    char path[kPathMax];

    err = 0;
    ASSERT(spec != 0);
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    ASSERT_STATE(!(IS_FILE_SPEC(spec) || HAS_NAMES(spec)));
    ASSERT_STATE(IndirectGetSize((void **)spec) == sizeof(FolderSpec) + 1);
    ASSERT_STATE(StringFindString((*spec)->path, "\\\\") == 0);
    ASSERT_STATE(StringGetLength((*spec)->path) <= 1
                 || (*spec)->path[StringGetLength((*spec)->path) - 1] != '\\');
    if (leaf != 0)
        C2PStringCopy(leaf, "");
    THROW_IF(StringCompare((*spec)->path, "\\") == 0, kFTErrPathNotFound);
    StringCopy(path, (*spec)->drive);
    StringAppend(path, (*spec)->path);
    THROW_ERR(_FT_PathSplitLeaf(path, (char *)leaf));
    if (leaf != 0)
        C2PString((char *)leaf);
    StringCopy((*spec)->path, path + 2);
done:
    return err;
}

/* a folder joins the path, anything else is kept as a Pascal name */
// FUNCTION: EVNOVA 0x0050a94b
int32_t _FT_PathGoToChild(FolderSpec **spec, unsigned char *name, unsigned char last)
{
    int32_t err;
    char path[kPathMax];
    uint32_t attributes;

    err = 0;
    attributes = 0;
    ASSERT(spec != 0);
    ASSERT(name != 0);
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    ASSERT_STATE(!(IS_FILE_SPEC(spec) || HAS_NAMES(spec)));
    ASSERT_STATE(IndirectGetSize((void **)spec) == sizeof(FolderSpec) + 1);
    ASSERT_STATE(StringFindString((*spec)->path, "\\\\") == 0);
    ASSERT_STATE(StringGetLength((*spec)->path) <= 1
                 || (*spec)->path[StringGetLength((*spec)->path) - 1] != '\\');
    StringCopy(path, (*spec)->drive);
    StringAppend(path, (*spec)->path);
    THROW_IF_REMAP((attributes = GetFileAttributesA(path)) == -1, GetLastError());
    if ((attributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
        if ((*spec)->path[1] != 0)
            StringAppend((*spec)->path, "\\");
        P2CStringCopy(path, name);
        StringAppendSafe((*spec)->path, path, MAX_PATH);
    } else {
        THROW_ERR(_FT_PathAppend(spec, name));
    }
done:
    return err;
}

int32_t _FT_PathOpenPicker(FolderSpec **spec, const char *title, unsigned char folder, const ULong *types,
                           char *name)
{
    int32_t err;
    HMODULE module;
    HWND owner;
    char file[MAX_PATH + 1];
    char full[MAX_PATH + 1];
    char *leaf;
    OPENFILENAMEA ofn;

    err = 0;
    module = 0;
    owner = 0;
    leaf = 0;
    ASSERT(spec != 0);
    ASSERT(!folder || name != 0);
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    if (name != 0)
        *name = 0;
    THROW_IF((module = GetModuleHandleA(0)) == 0, kATErrUnsupported);
    file[0] = full[0] = 0;
    MemoryClear(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.hInstance = module;
    ofn.lpstrFilter = "All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrFile = file;
    ofn.nMaxFile = sizeof(file);
    ofn.lpstrTitle = title != 0 && *title != 0 ? title : folder ? "Select a folder" : "Select a file";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    THROW_IF(!GetOpenFileNameA(&ofn), kATErrCancelled);
    THROW_IF_REMAP(GetFullPathNameA(file, MAX_PATH, full, &leaf) == 0, GetLastError());
    if (!folder && name != 0)
        StringCopySafe(name, leaf, 256);
    *leaf = 0;
    THROW_ERR(_FT_PathGoToDrive(spec, full[0], full + 2));
done:
    return err;
}

int32_t _FT_PathSavePicker(FolderSpec **spec, const char *title, const char *defaultName,
                           unsigned char *replace, char *name)
{
    int32_t err;
    HMODULE module;
    HWND owner;
    char file[MAX_PATH + 1];
    char full[MAX_PATH + 1];
    char *leaf;
    OPENFILENAMEA ofn;

    err = 0;
    module = 0;
    owner = 0;
    leaf = 0;
    ASSERT(spec != 0);
    ASSERT(replace != 0);
    ASSERT(name != 0);
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    *replace = 0;
    *name = 0;
    THROW_IF((module = GetModuleHandleA(0)) == 0, kATErrUnsupported);
    StringCopy(file, defaultName != 0 && *defaultName != 0 ? defaultName : "");
    full[0] = 0;
    MemoryClear(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.hInstance = module;
    ofn.lpstrFilter = "All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrFile = file;
    ofn.nMaxFile = sizeof(file);
    ofn.lpstrFileTitle = 0;
    ofn.lpstrInitialDir = 0;
    ofn.lpstrTitle = title != 0 && *title != 0 ? title : "Save As";
    ofn.Flags = OFN_NOREADONLYRETURN | OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;
    THROW_IF(!GetSaveFileNameA(&ofn), kATErrCancelled);
    *replace = AsByte(GetFileAttributesA(file) != -1 || GetLastError() != ERROR_FILE_NOT_FOUND);
    THROW_IF_REMAP(GetFullPathNameA(file, MAX_PATH, full, &leaf) == 0, GetLastError());
    if (name != 0)
        StringCopySafe(name, leaf, 256);
    *leaf = 0;
    THROW_ERR(_FT_PathGoToDrive(spec, full[0], full + 2));
done:
    return err;
}

/* false for a missing file as well */
// FUNCTION: EVNOVA 0x0050aad6
unsigned char _FT_IsPathAFile(FolderSpec **spec)
{
    int32_t err;
    unsigned char isFile;
    char path[kPathMax];
    uint32_t attributes;

    err = 0;
    attributes = 0;
    isFile = 0;
    ASSERT(spec != 0);
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    ASSERT_STATE(StringFindString((*spec)->path, "\\\\") == 0);
    ASSERT_STATE(StringGetLength((*spec)->path) <= 1
                 || (*spec)->path[StringGetLength((*spec)->path) - 1] != '\\');
    StringCopy(path, (*spec)->drive);
    StringAppend(path, (*spec)->path);
    THROW_IF_REMAP((attributes = GetFileAttributesA(path)) == -1, GetLastError());
    isFile = (attributes & FILE_ATTRIBUTE_DIRECTORY) ? false : true;
done:
    return isFile;
}

// FUNCTION: EVNOVA 0x0050aba9
int32_t _FT_PathValidate(FolderSpec **spec)
{
    int32_t err;
    uint32_t attributes;
    char path[kPathMax];

    err = 0;
    attributes = 0;
    ASSERT(spec != 0);
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    ASSERT_STATE(StringFindString((*spec)->path, "\\\\") == 0);
    ASSERT_STATE(StringGetLength((*spec)->path) <= 1
                 || (*spec)->path[StringGetLength((*spec)->path) - 1] != '\\');
    StringCopy(path, (*spec)->drive);
    StringAppend(path, (*spec)->path);
    THROW_IF_REMAP((attributes = GetFileAttributesA(path)) == -1, GetLastError());
done:
    return err;
}

/* with '/' between the folders */
int32_t _FT_PathGetString(FolderSpec **spec, char *out, ULong size)
{
    int32_t err;
    ULong offset;
    char *p;
    char path[kPathMax];

    err = 0;
    ASSERT(spec != 0);
    ASSERT(out != 0);
    ASSERT(size != 0);
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    ASSERT_STATE(StringFindString((*spec)->path, "\\\\") == 0);
    *out = 0;
    offset = 0;
    while ((offset = _FT_PathWalk(spec, offset)) != 0) {
        _FT_PathNameOutput(path, *(unsigned char **)spec + offset);
        StringAppendSafe(out, path, size);
        /* BUG: this name's first letter, not the next name, so the last one gets a '/', too */
        if ((*(unsigned char **)spec)[offset + 1] != 0)
            StringAppendSafe(out, "/", size);
    }
    StringCopy(path, (*spec)->drive);
    StringAppend(path, (*spec)->path);
    for (p = path; (p = StringFindDelimiter(p, "\\")) != 0; *p = '/')
        ;
    offset = StringGetLength(path);
    if (offset != 0 && *out != 0 && path[offset - 1] != '/')
        StringAppendSafe(path, "/", size);
    StringAppendSafe(path, out, size);
    StringCopySafe(out, path, size);
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050ac6d
int32_t _FT_PathGoToDrive(FolderSpec **spec, char drive, const char *dirPath)
{
    char root[kPathMax];
    int32_t err;

    err = 0;
    ASSERT(spec != 0);
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    if (drive >= 'a' && drive <= 'z')
        drive = drive - ('a' - 'A');

    (*spec)->drive[0] = drive;
    (*spec)->drive[1] = ':';
    (*spec)->drive[2] = '\\';
    (*spec)->drive[3] = 0;
    StringCopy(root, (*spec)->drive);

    THROW_ERR(_FT_PathFullPath(root, dirPath));
    StringCopy((*spec)->path, root + 2);
    (*spec)->drive[0] = drive;
    (*spec)->drive[1] = ':';
    (*spec)->drive[2] = 0;
    (*spec)->drive[3] = 0;
done:
    return err;
}

/* in the spec's folder; the spec then names the new file */
// FUNCTION: EVNOVA 0x0050ad3a
int32_t _FT_FileCreate(FolderSpec **spec, FTFileInfo *info)
{
    int32_t err;
    HANDLE h;
    unsigned int oldMode;
    char path[kPathMax];

    err = 0;
    h = INVALID_HANDLE_VALUE;
    ASSERT(spec != 0);
    ASSERT(info != 0);
    ASSERT(info->name[0] != 0);
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    ASSERT_STATE(StringFindString((*spec)->path, "\\\\") == 0);
    ASSERT_STATE(StringGetLength((*spec)->path) <= 1
                 || (*spec)->path[StringGetLength((*spec)->path) - 1] != '\\');
    StringCopy(path, (*spec)->drive);
    StringAppend(path, (*spec)->path);
    StringAppend(path, "\\");
    StringAppend(path, info->name);
    if (info->flags[kFTInfoFolder]) {
        THROW_IF_REMAP(!CreateDirectoryA(path, 0), GetLastError());
    } else {
        oldMode = SetErrorMode(SEM_FAILCRITICALERRORS);
        h = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, 0, 0, CREATE_NEW,
                        info->flags[kFTInfoHidden] ? FILE_ATTRIBUTE_HIDDEN
                                                   : FILE_ATTRIBUTE_NORMAL, 0);
        SetErrorMode(oldMode);
        THROW_IF_REMAP(h == INVALID_HANDLE_VALUE, GetLastError());
        THROW_IF_REMAP(SetFilePointer(h, info->size, 0, FILE_BEGIN) == INVALID_SET_FILE_POINTER
                       && GetLastError() != 0, GetLastError());
        THROW_IF_REMAP(!SetEndOfFile(h), GetLastError());
    }
    StringCopySafe((*spec)->path, path + 2, MAX_PATH);
done:
    if (h != INVALID_HANDLE_VALUE)
        CloseHandle(h);
    /* BUG: passes the Windows path as the folder, so a half-made file is not deleted */
    if (err != 0)
        FT_FileDelete((int32_t)path, info->name);
    return err;
}

// FUNCTION: EVNOVA 0x0050af31
int32_t _FT_FileDelete(FolderSpec **spec)
{
    int32_t err;
    char path[kPathMax];
    uint32_t attributes;

    err = 0;
    attributes = 0;
    ASSERT(spec != 0);
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    ASSERT_STATE(StringFindString((*spec)->path, "\\\\") == 0);
    ASSERT_STATE(StringGetLength((*spec)->path) <= 1
                 || (*spec)->path[StringGetLength((*spec)->path) - 1] != '\\');
    StringCopy(path, (*spec)->drive);
    StringAppend(path, (*spec)->path);
    THROW_IF_REMAP((attributes = GetFileAttributesA(path)) == -1, GetLastError());
    if ((attributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
        THROW_IF_REMAP(!RemoveDirectoryA(path), GetLastError());
    } else {
        THROW_IF_REMAP(!DeleteFileA(path), GetLastError());
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050b029
int32_t _FT_FileGetDates(FolderSpec **spec, ULong *created, ULong *modified)
{
    int32_t err;
    HANDLE find;
    char path[kPathMax];
    WIN32_FIND_DATAA data;

    err = 0;
    find = INVALID_HANDLE_VALUE;
    ASSERT(spec != 0);
    ASSERT(created != 0);
    ASSERT(modified != 0);
    *created = *modified = 0;
    StringCopy(path, (*spec)->drive);
    StringAppend(path, (*spec)->path);
    find = FindFirstFileA(path, &data);
    THROW_IF_REMAP(find == INVALID_HANDLE_VALUE, GetLastError());
    FindClose(find);
    find = INVALID_HANDLE_VALUE;
    *created = _FT_FileTimeToSeconds(&data.ftCreationTime);
    *modified = _FT_FileTimeToSeconds(&data.ftLastWriteTime);
done:
    return err;
}

/* a folder's size is its entry count; with checkArchive a file of files reads as a folder */
// FUNCTION: EVNOVA 0x0050b109
int32_t _FT_FileGetFlags(FolderSpec **spec, FTFileInfo *info, unsigned char checkArchive)
{
    int32_t err;
    uint32_t attributes;
    HANDLE find;
    char path[kPathMax];
    WIN32_FIND_DATAA data;
    FileTypeMap map;
    ULong count;

    err = 0;
    find = INVALID_HANDLE_VALUE;
    attributes = -1;
    ASSERT(spec != 0);
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    ASSERT_STATE(StringFindString((*spec)->path, "\\\\") == 0);
    ASSERT_STATE(StringGetLength((*spec)->path) <= 1
                 || (*spec)->path[StringGetLength((*spec)->path) - 1] != '\\');
    if (info != 0)
        MemoryClear(info, sizeof(FTFileInfo));
    StringCopy(path, (*spec)->drive);
    StringAppend(path, (*spec)->path);
    find = FindFirstFileA(path, &data);
    if (find != INVALID_HANDLE_VALUE) {
        FindClose(find);
        find = INVALID_HANDLE_VALUE;
    } else {
        attributes = GetFileAttributesA(path);
        if (attributes != -1) {
            MemoryClear(&data, sizeof(data));
            data.dwFileAttributes = attributes;
            StringCopy(data.cFileName, (*spec)->drive);
            if (StringFindDelimiter(data.cFileName, "\\") != 0)
                *StringFindDelimiter(data.cFileName, "\\") = 0;
        } else {
            if (info == 0) {
                err = _FT_RemapError(GetLastError());
                goto done;
            }
            THROW_REMAP(GetLastError());
        }
    }
    if (info != 0) {
        StringCopy(info->name, data.cFileName);
        info->flags[kFTInfoReadable] = (data.dwFileAttributes & FILE_ATTRIBUTE_OFFLINE) ? false : true;
        info->flags[kFTInfoWritable] = (data.dwFileAttributes & FILE_ATTRIBUTE_READONLY) ? false : true;
        info->flags[kFTInfoFolder] = AsByte(data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY);
        info->flags[kFTInfoHidden] = AsByte(data.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN);
        if (checkArchive && !info->flags[kFTInfoFolder] && _FT_FileIsChunky(spec, &count))
            info->flags[kFTInfoArchive] = 1;
        if (info->flags[kFTInfoArchive]) {
            info->flags[kFTInfoFolder] = 1;
            info->size = count;
            info->created = _FT_FileTimeToSeconds(&data.ftCreationTime);
            info->modified = _FT_FileTimeToSeconds(&data.ftLastWriteTime);
        } else if (!info->flags[kFTInfoFolder]) {
            info->size = data.nFileSizeHigh != 0 ? 0xffffffff : data.nFileSizeLow;
            info->created = _FT_FileTimeToSeconds(&data.ftCreationTime);
            info->modified = _FT_FileTimeToSeconds(&data.ftLastWriteTime);
            _FT_FileTypesLookup(info->name, 0, &map);
            info->type = map.type;
            info->creator = map.creator;
        } else {
            if (attributes == -1) {
                info->created = _FT_FileTimeToSeconds(&data.ftCreationTime);
                info->modified = _FT_FileTimeToSeconds(&data.ftLastWriteTime);
            }
            StringAppend(path, "\\*.*");
            find = FindFirstFileA(path, &data);
            if (find != INVALID_HANDLE_VALUE) {
                do
                    info->size++;
                while (FindNextFileA(find, &data));
                ASSERT_STATE(info->size >= 2);
                info->size -= 2;
                FindClose(find);
                find = INVALID_HANDLE_VALUE;
            }
        }
    }
done:
    return err;
}

/* the files of a folder count from 0 */
int32_t _FT_FileIndex(FolderSpec **spec, ULong index, FTFileInfo *info, FTDirEntry *out, unsigned char flags)
{
    static ULong serial = 1; /* 0x00579908 */
    unsigned char lock = spec != 0 && IndirectSetLock((void **)spec, 1);
    int32_t err;
    HANDLE find;
    FolderSpec **child;
    unsigned char more;
    char path[kPathMax];
    WIN32_FIND_DATAA data;

    err = 0;
    find = INVALID_HANDLE_VALUE;
    child = 0;
    more = 1;
    ASSERT(spec != 0);
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    ASSERT_STATE(StringFindString((*spec)->path, "\\\\") == 0);
    ASSERT_STATE(StringGetLength((*spec)->path) <= 1
                 || (*spec)->path[StringGetLength((*spec)->path) - 1] != '\\');
    if (info != 0)
        MemoryClear(info, sizeof(FTFileInfo));
    if (out != 0)
        MemoryClear(out, sizeof(FTDirEntry));
    StringCopy(path, (*spec)->drive);
    StringAppend(path, (*spec)->path);
    StringAppend(path, "\\*.*");
    find = FindFirstFileA(path, &data);
    if (find == INVALID_HANDLE_VALUE) {
        more = 0;
    } else {
        do {
            if (StringCompare(data.cFileName, ".") == 0)
                continue;
            if (StringCompare(data.cFileName, "..") == 0)
                continue;
            if (index == 0)
                break;
            index--;
        } while ((more = FindNextFileA(find, &data)) != 0);
    }
    if (!more) {
        THROW_IF(index >= 1, kFTErrFileNotFound);
        err = kFTErrFileNotFound;
    } else {
        if (info != 0) {
            THROW_ERR(_FT_PathModify(spec, 0, &child, 0));
            StringAppendSafe((*child)->path, "\\", MAX_PATH);
            StringAppendSafe((*child)->path, data.cFileName, MAX_PATH);
            THROW_ERR(_FT_FileGetFlags(child, info, flags));
        }
        if (out != 0) {
            if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
                out->id[0] = data.ftCreationTime.dwLowDateTime;
                out->id[1] = data.ftCreationTime.dwHighDateTime;
                out->id[2] = serial++;
            } else {
                out->id[0] = data.ftCreationTime.dwLowDateTime;
                out->id[1] = data.nFileSizeHigh;
                out->id[2] = data.nFileSizeHigh; /* BUG: not the low half */
            }
        }
    }
done:
    if (find != INVALID_HANDLE_VALUE)
        FindClose(find);
    if (child != 0)
        _FT_PathDispose(child);
    IndirectSetLock((void **)spec, lock);
    return err;
}

/* prefix, four hex digits, suffix */
int32_t _FT_FileUniqueName(FolderSpec **spec, const char *prefix, const char *suffix, char *name)
{
    int32_t err;
    uint32_t attributes;
    ULong count;
    ULong length;
    ULong n, digit;
    char digits[5];
    char path[kPathMax];

    err = 0;
    attributes = 0;
    count = 0;
    ASSERT(spec != 0);
    ASSERT(name != 0);
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    ASSERT_STATE(StringFindString((*spec)->path, "\\\\") == 0);
    ASSERT_STATE(StringGetLength((*spec)->path) <= 1
                 || (*spec)->path[StringGetLength((*spec)->path) - 1] != '\\');
    *name = 0;
    if (prefix == 0)
        prefix = "";
    if (suffix == 0)
        suffix = "";
    /* a Mac's names are at most 31 long */
    THROW_IF(StringGetLength(prefix) + StringGetLength(suffix) >= 31 - sizeof(digits), kFTErrBadName);
    THROW_IF(StringFindDelimiter(prefix, "/:\\%") != 0, kFTErrBadName);
    THROW_IF(StringFindDelimiter(suffix, "/:\\%") != 0, kFTErrBadName);
    StringCopy(path, (*spec)->drive);
    StringAppend(path, (*spec)->path);
    length = StringGetLength(path);
    THROW_IF_REMAP((attributes = GetFileAttributesA(path)) == -1, GetLastError());
    ASSERT_STATE((attributes & FILE_ATTRIBUTE_DIRECTORY) != 0);
    do {
        digits[4] = 0;
        count++;
        n = GetTickCount() + count;
        digit = n & 0xf;
        digits[3] = digit <= 9 ? digit + '0' : digit + 'A' - 10;
        n >>= 4;
        digit = n & 0xf;
        digits[2] = digit <= 9 ? digit + '0' : digit + 'A' - 10;
        n >>= 4;
        digit = n & 0xf;
        digits[1] = digit <= 9 ? digit + '0' : digit + 'A' - 10;
        n >>= 4;
        digit = n & 0xf;
        digits[0] = digit <= 9 ? digit + '0' : digit + 'A' - 10;
        StringCopy(path + length, "\\");
        StringAppend(path, prefix);
        StringAppend(path, digits);
        StringAppend(path, suffix);
    } while (GetFileAttributesA(path) != -1);
    err = GetLastError() == ERROR_FILE_NOT_FOUND ? 0 : GetLastError();
    THROW_ERR_REMAP(err);
    StringCopy(name, prefix);
    StringAppend(name, digits);
    StringAppend(name, suffix);
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050b4af
FTFile *_FT_IsFileOpen(FolderSpec **spec)
{
    char path[kPathMax];
    int32_t err;
    HANDLE hFile;
    FTLink *link;

    err = 0;
    hFile = INVALID_HANDLE_VALUE;
    link = 0;
    ASSERT(spec != 0);
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    StringCopy(path, (*spec)->drive);
    StringAppend(path, (*spec)->path);
    for (link = &gFT_FileList; link->next != 0; link = &link->next->link) {
        if (StringCompare(link->next->path, path) == 0)
            break;
    }
    if (hFile != INVALID_HANDLE_VALUE)
        TRACE_IF_TEXT(!CloseHandle(hFile), _FT_RemapError(GetLastError()), 0);
    return link != 0 ? link->next : 0;
}

// FUNCTION: EVNOVA 0x0050b56a
int32_t _FT_FileOpen(FolderSpec **spec, unsigned char write, FTFile *file)
{
    int32_t err;
    unsigned int oldMode;
    BY_HANDLE_FILE_INFORMATION info;
    char path[kPathMax];

    err = 0;
    ASSERT(spec != 0);
    ASSERT(file != 0);
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    ASSERT_STATE(StringFindString((*spec)->path, "\\\\") == 0);
    ASSERT_STATE(StringGetLength((*spec)->path) <= 1
                 || (*spec)->path[StringGetLength((*spec)->path) - 1] != '\\');
    StringCopy(path, (*spec)->drive);
    StringAppend(path, (*spec)->path);
    if (!write)
        oldMode = SetErrorMode(SEM_NOOPENFILEERRORBOX);
    file->hFile = CreateFileA(path, (write ? GENERIC_WRITE : 0) | GENERIC_READ,
                              FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    if (!write)
        SetErrorMode(oldMode);
    THROW_IF_REMAP(file->hFile == INVALID_HANDLE_VALUE, GetLastError());
    info.nFileSizeHigh = 0;
    info.nFileSizeLow = GetFileSize(file->hFile, 0);
    THROW_IF_REMAP(info.nFileSizeLow == 0xffffffff && GetLastError() != 0, GetLastError());
    StringCopy(file->path, path);
    file->position = 0;
    file->size = info.nFileSizeHigh != 0 ? 0xffffffff : info.nFileSizeLow;
    file->mode = write;
    file->procs = gFT_FileHooks;
done:
    if (err != 0 && file->hFile != INVALID_HANDLE_VALUE)
        _FT_FileClose(file);
    return err;
}

// FUNCTION: EVNOVA 0x0050b722
int32_t _FT_FileClose(FTFile *file)
{
    int32_t err;

    err = 0;
    ASSERT(file != 0);
    ASSERT_STATE(file->refCount == 0);
    if (file->hFile != INVALID_HANDLE_VALUE) {
        if (!CloseHandle(file->hFile)) {
            TRACE_TEXT(GetLastError(), 0);
            TRACE_TEXT(_FT_RemapError(GetLastError()), 0);
        }
        file->hFile = INVALID_HANDLE_VALUE;
    }
    return err;
}

// FUNCTION: EVNOVA 0x0050b75d
int32_t _FT_FileFlush(FTFile *file)
{
    int32_t err;

    err = 0;
    ASSERT(file != 0);
    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->hFile != INVALID_HANDLE_VALUE);
    TRACE_IF_TEXT(!FlushFileBuffers(file->hFile), _FT_RemapError(GetLastError()), 0);
    return err;
}

// FUNCTION: EVNOVA 0x0050b784
int32_t _FT_FileRead(FTFile *file, ULong count, void *buffer)
{
    ULong got;
    int32_t err;

    err = 0;
    got = 0;
    ASSERT(file != 0);
    ASSERT(count == 0 || buffer != 0);
    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->hFile != INVALID_HANDLE_VALUE);
    if (!ReadFile(file->hFile, buffer, count, &got, 0) || got != count) {
        err = GetLastError();
        SetFilePointer(file->hFile, file->position, 0, FILE_BEGIN);
        THROW_REMAP(err);
    }
    file->position += count;
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050b7e8
int32_t _FT_FileWrite(FTFile *file, ULong count, const void *buffer)
{
    ULong got;
    int32_t err;

    err = 0;
    got = 0;
    ASSERT(file != 0);
    ASSERT(count == 0 || buffer != 0);
    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->hFile != INVALID_HANDLE_VALUE);
    ASSERT_STATE(file->mode != 0);
    if (file->size < file->position + count) {
        got = SetFilePointer(file->hFile, count, 0, FILE_CURRENT);
        THROW_IF_REMAP(got == INVALID_SET_FILE_POINTER && GetLastError() != 0, GetLastError());
        /* BUG: the test is inverted: a failure passes, a success returns an old GetLastError */
        err = SetEndOfFile(file->hFile) ? GetLastError() : 0;
        SetFilePointer(file->hFile, file->position, 0, FILE_BEGIN);
        THROW_ERR_REMAP(err);
    }
    if (!WriteFile(file->hFile, buffer, count, &got, 0) || got != count) {
        err = GetLastError();
        SetFilePointer(file->hFile, file->size, 0, FILE_BEGIN);
        SetEndOfFile(file->hFile);
        SetFilePointer(file->hFile, file->position, 0, FILE_BEGIN);
        THROW_REMAP(err);
    }
    if (file->size < file->position + count)
        file->size = file->position + count;
    file->position += count;
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050b8d6
int32_t _FT_FileGetEOF(FTFile *file, ULong *size)
{
    int32_t err;
    ULong eof;

    err = 0;
    eof = 0;
    ASSERT(file != 0);
    ASSERT(size != 0);
    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->hFile != INVALID_HANDLE_VALUE);
    *size = file->size;
    return err;
}

// FUNCTION: EVNOVA 0x0050b8f0
int32_t _FT_FileSetEOF(FTFile *file, ULong size)
{
    int32_t err;
    ULong pos;

    err = 0;
    pos = 0;
    ASSERT(file != 0);
    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->hFile != INVALID_HANDLE_VALUE);
    ASSERT_STATE(file->mode != 0);
    pos = SetFilePointer(file->hFile, size, 0, FILE_BEGIN);
    THROW_IF_REMAP(pos == INVALID_SET_FILE_POINTER && GetLastError() != 0, GetLastError());
    /* BUG: inverted as in _FT_FileWrite */
    err = SetEndOfFile(file->hFile) ? GetLastError() : 0;
    if (err != 0) {
        SetFilePointer(file->hFile, file->position, 0, FILE_BEGIN);
        THROW_REMAP(err);
    }
    file->size = size;
    if (file->position > file->size) {
        pos = SetFilePointer(file->hFile, file->size, 0, FILE_BEGIN);
        THROW_IF_REMAP(pos == INVALID_SET_FILE_POINTER && GetLastError() != 0, GetLastError());
        file->position = file->size;
    } else {
        pos = SetFilePointer(file->hFile, file->position, 0, FILE_BEGIN);
        THROW_IF_REMAP(pos == INVALID_SET_FILE_POINTER && GetLastError() != 0, GetLastError());
    }
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050b9c8
int32_t _FT_FileGetMark(FTFile *file, ULong *position)
{
    int32_t err;
    ULong pos;

    err = 0;
    pos = 0;
    ASSERT(file != 0);
    ASSERT(position != 0);
    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->hFile != INVALID_HANDLE_VALUE);
    *position = file->position;
    return err;
}

// FUNCTION: EVNOVA 0x0050b9e2
int32_t _FT_FileSetMark(FTFile *file, ULong position)
{
    int32_t err;
    ULong pos;

    err = 0;
    pos = 0;
    ASSERT(file != 0);
    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->hFile != INVALID_HANDLE_VALUE);
    ASSERT_STATE(file->position <= file->size);
    pos = SetFilePointer(file->hFile, position, 0, FILE_BEGIN);
    THROW_IF_REMAP(pos == INVALID_SET_FILE_POINTER && GetLastError() != 0, GetLastError());
    file->position = position;
done:
    return err;
}

// FUNCTION: EVNOVA 0x0050ba2c
int32_t _FT_RemapError(ULong winError)
{
    int32_t err;

    err = winError;
    switch (err) {
    case ERROR_SUCCESS:
        err = 0;
        break;
    case ERROR_CANCELLED:
        err = kATErrCancelled;
        break;
    case ERROR_FILE_NOT_FOUND:
        err = kFTErrFileNotFound;
        break;
    case ERROR_PATH_NOT_FOUND:
        err = kFTErrPathNotFound;
        break;
    case ERROR_TOO_MANY_OPEN_FILES:
    case ERROR_NO_MORE_FILES:
    case ERROR_NO_MORE_SEARCH_HANDLES:
    case ERROR_TOO_MANY_DESCRIPTORS:
        err = kFTErrTooManyFiles;
        break;
    case ERROR_ACCESS_DENIED:
    case ERROR_INVALID_ACCESS:
    case ERROR_WRITE_PROTECT:
    case ERROR_LOCK_VIOLATION:
    case ERROR_CANNOT_MAKE:
    case ERROR_OPEN_FAILED:
        err = kFTErrPermission;
        break;
    case ERROR_INVALID_HANDLE:
        err = kFTErrUnexpected;
        break;
    case ERROR_NOT_ENOUGH_MEMORY:
    case ERROR_OUTOFMEMORY:
    case ERROR_OUT_OF_STRUCTURES:
        err = kATErrNoMemory;
        break;
    case ERROR_INVALID_DRIVE:
    case ERROR_BAD_UNIT:
    case ERROR_REM_NOT_LIST:
    case ERROR_DEV_NOT_EXIST:
    case ERROR_DISK_CHANGE:
    case ERROR_FILE_INVALID:
    case ERROR_NO_VOLUME_ID:
        err = kFTErrNoVolume;
        break;
    case ERROR_CURRENT_DIRECTORY:
    case ERROR_SHARING_VIOLATION:
    case ERROR_DRIVE_LOCKED:
    case ERROR_DIR_NOT_EMPTY:
    case ERROR_PATH_BUSY:
    case ERROR_BUSY:
        err = kFTErrBusy;
        break;
    case ERROR_SEEK:
    case ERROR_SECTOR_NOT_FOUND:
    case ERROR_HANDLE_EOF:
    case ERROR_NEGATIVE_SEEK:
    case ERROR_SEEK_ON_DEVICE:
        err = kFTErrPastEnd;
        break;
    case ERROR_HANDLE_DISK_FULL:
    case ERROR_DISK_FULL:
        err = kFTErrDiskFull;
        break;
    case ERROR_DUP_NAME:
    case ERROR_FILE_EXISTS:
    case ERROR_ALREADY_EXISTS:
        err = kFTErrExists;
        break;
    case ERROR_BAD_NETPATH:
    case ERROR_DIR_NOT_ROOT:
    case ERROR_BAD_PATHNAME:
        err = kFTErrPathNotFound;
        break;
    case ERROR_INVALID_NAME:
    case ERROR_NO_VOLUME_LABEL:
        err = kFTErrBadName;
        break;
    default:
        err = kFTErrUnexpected;
        break;
    }
    return err;
}

/* since 1970; every fourth year is a leap year, 2100 too */
// FUNCTION: EVNOVA 0x0050bc01
ULong _FT_FileTimeToSeconds(const FILETIME *time)
{
    static const short monthDays[12] = { /* 0x0057991c */
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    SYSTEMTIME st;
    ULong seconds;
    int32_t years, days;
    int month;

    seconds = 0;
    FileTimeToSystemTime(time, &st);
    years = st.wYear - kEpochYear;
    days = (years + 1 + (st.wMonth > kFebruary ? 1 : 0)) / 4 + years * kDaysPerYear;
    for (month = 1; month < st.wMonth; month++)
        days += monthDays[month - 1];
    days += st.wDay - 1;
    seconds = ((days * 24 + st.wHour) * 60 + st.wMinute) * 60 + st.wSecond;
    return seconds;
}

/* relPath as seen from `dir', into `dir' */
// FUNCTION: EVNOVA 0x0050bc90
int32_t _FT_PathFullPath(char *dir, const char *relPath)
{
    char saved[kPathMax];
    char *filePart;
    int32_t len;
    int32_t err;
    unsigned char restore;

    err = 0;
    restore = 0;
    filePart = 0;
    ASSERT(dir != 0);
    ASSERT(relPath != 0);
    THROW_IF_REMAP((len = GetCurrentDirectoryA(sizeof(saved), saved)) == 0, GetLastError());
    THROW_IF(len > sizeof(saved), kFTErrUnexpected);
    restore = 1;
    THROW_IF_REMAP(!SetCurrentDirectoryA(dir), GetLastError());
    THROW_IF_REMAP((len = GetFullPathNameA(relPath, MAX_PATH, dir, &filePart)) == 0, GetLastError());
    THROW_IF(len > MAX_PATH, kFTErrUnexpected);
    len = StringGetLength(dir);
    if (len > 3 && dir[len - 1] == '\\')
        dir[len - 1] = 0;
    ASSERT_STATE(StringFindString(dir, "\\\\") == 0);
    ASSERT_STATE(StringGetLength(dir) <= 3 || dir[StringGetLength(dir) - 1] != '\\');
done:
    if (restore) /* BUG: the code is not turned into a kFTErr one */
        TRACE_IF_TEXT(!SetCurrentDirectoryA(saved), GetLastError(), 0);
    return err;
}

/* cuts the last name off the path and copies it to `leaf' */
// FUNCTION: EVNOVA 0x0050bd8e
int32_t _FT_PathSplitLeaf(char *path, char *leaf)
{
    int32_t err;
    unsigned char restore;
    char *last;
    char *start;
    char saved[kPathMax];

    err = 0;
    restore = 0;
    last = 0;
    start = path;
    ASSERT(path != 0);
    ASSERT_STATE(StringFindString(path, "\\\\") == 0);
    ASSERT_STATE(StringGetLength(path) <= 1 || path[StringGetLength(path) - 1] != '\\');
    for (last = path; (path = StringFindDelimiter(path, "\\")) != 0; last = path++)
        ;
    if (leaf != 0)
        StringCopySafe(leaf, last + 1, MAX_PATH);
    *last = 0;
    ASSERT_STATE(StringFindString(start, "\\\\") == 0);
    ASSERT_STATE(StringGetLength(start) <= 3 || start[StringGetLength(start) - 1] != '\\');
    if (restore) /* as in _FT_PathFullPath, left unset here */
        TRACE_IF_TEXT(!SetCurrentDirectoryA(saved), GetLastError(), 0);
    return err;
}
