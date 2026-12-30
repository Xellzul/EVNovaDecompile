// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
// LINK: after ft_buffer; data EVNOVA 0x00579980
/* the file tool's dialogs on a console */

#include <stdio.h>

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "win32.h"
#include "atfiletool.h"

#if NOVA_VER <= 10006
#define kPathEnd " \t\r\n"
#else
#define kPathEnd "\t\r\n"
#endif

#define kPathSize (2 * MAX_PATH)
#define kRetryMs  30

/* waits for a whole line; `size' counts the end's 0 */
static int32_t getline(char *line, int32_t size)
{
    int32_t length;
    int32_t got;

    length = 0;
    while (length < size - 1) {
        got = fread(line + length, 1, 1, stdin);
        if (got <= 0) {
            clearerr(stdin);
            SystemWait(kRetryMs);
        } else if (line[length] == '\n') {
            break;
        } else {
            length++;
        }
    }
    line[length] = 0;
    return length;
}

int32_t _FT_PathOpenConsole(FolderSpec **spec, const char *prompt, unsigned char folder, const ULong *types,
                            char *name)
{
    int32_t err;
    uint32_t attributes;
    unsigned char lock;
    unsigned char moved;
    unsigned char isFolder;
    uint32_t length;
    char *end;
    char path[kPathSize];
    char saved[kPathSize];

    err = 0;
    attributes = 0;
    lock = 0;
    moved = 0;
    ASSERT(spec != 0);
    ASSERT(!folder || name != 0);
    ASSERT_STATE(!IndirectGetLock((void **)spec));
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    *name = 0;
    StringCopy(path, (*spec)->drive);
    StringAppend(path, (*spec)->path);
    THROW_IF_REMAP((length = GetCurrentDirectoryA(sizeof(saved), saved)) == 0, GetLastError());
    THROW_IF_REMAP(length > sizeof(saved), GetLastError());
    THROW_IF_REMAP(!SetCurrentDirectoryA(path), GetLastError());
    moved = 1;
    do {
        if (prompt != 0 && *prompt != 0)
            printf("%s ", prompt);
        else
            printf("Select a %s: ", folder ? "folder" : "file");
        getline(path, sizeof(path));
        if ((end = StringFindDelimiter(path, kPathEnd)) != 0)
            *end = 0;
        THROW_IF(path[0] == 0, kATErrCancelled);
        attributes = GetFileAttributesA(path);
        if (attributes == -1) {
            printf("There is no such %s.\n\n", folder ? "folder" : "file");
            continue;
        }
        isFolder = AsByte(attributes & FILE_ATTRIBUTE_DIRECTORY);
        if (folder && !isFolder || !folder && isFolder) {
            printf("That is not a %s!\n\n", folder ? "folder" : "file");
            continue;
        }
        THROW_ERR(_FT_PathReset(spec));
        IndirectSetLock((void **)spec, lock = 1);
        THROW_ERR(_FT_PathFullPath((*spec)->path, path));
        if (!folder)
            THROW_ERR(_FT_PathSplitLeaf((*spec)->path, name));
        if ((*spec)->path[1] == ':')
            MemoryMove((*spec)->path, (*spec)->path + 2, sizeof((*spec)->path) - 2);
        IndirectSetLock((void **)spec, lock = 0);
        break;
    } while (1);
done:
    if (err != 0)
        *name = 0;
    if (lock)
        IndirectSetLock((void **)spec, 0);
    if (moved)
        TRACE_IF_TEXT(!SetCurrentDirectoryA(saved), GetLastError(), 0);
    return err;
}

int32_t _FT_PathSaveConsole(FolderSpec **spec, const char *prompt, const char *defaultName,
                            unsigned char *replace, char *name)
{
    int32_t err;
    uint32_t attributes;
    unsigned char lock;
    unsigned char answered;
    unsigned char moved;
    unsigned char isFolder;
    uint32_t length;
    ULong i;
    char *end;
    char path[kPathSize];
    char saved[kPathSize];

    err = 0;
    attributes = 0;
    lock = 0;
    answered = 0;
    moved = 0;
    ASSERT(spec != 0);
    ASSERT(replace != 0);
    ASSERT(name != 0);
    ASSERT_STATE(!IndirectGetLock((void **)spec));
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    *replace = 0;
    *name = 0;
    saved[0] = 0;
    StringCopy(path, (*spec)->drive);
    StringAppend(path, (*spec)->path);
    THROW_IF_REMAP((length = GetCurrentDirectoryA(sizeof(saved), saved)) == 0, GetLastError());
    THROW_IF_REMAP(length > sizeof(saved), GetLastError());
    THROW_IF_REMAP(!SetCurrentDirectoryA(path), GetLastError());
    moved = 1;
    do {
        if (prompt != 0 && *prompt != 0)
            printf("%s ", prompt);
        else
            printf("Enter a file name: ");
        getline(path, sizeof(path));
        if ((end = StringFindDelimiter(path, " \t\r\n")) != 0)
            *end = 0;
        THROW_IF(path[0] == 0, kATErrCancelled);
        attributes = GetFileAttributesA(path);
        if (attributes != -1) {
            isFolder = AsByte(attributes & FILE_ATTRIBUTE_DIRECTORY);
            for (i = 0, answered = 0; !answered; i++) {
                printf(i % 5 != 0 ? "[y/N] : " : "A %s with that name already exists. Replace it? [y/N] : ",
                       isFolder ? "folder" : "file");
                switch (getchar()) {
                case 'y':
                case 'Y':
                    answered = 1;
                    *replace = 1;
                    break;
                case 'n':
                case 'N':
                case '\n':
                case '\r':
                case ' ':
                    answered = 1;
                    *replace = 0;
                    break;
                }
            }
            while (!answered) /* the authors': it stands still */
                ;
            if (*replace != 1)
                continue;
        } else {
            THROW_IF_AS_TEXT(GetLastError() != ERROR_FILE_NOT_FOUND, GetLastError(),
                             _FT_RemapError(GetLastError()), 0);
        }
        THROW_ERR(_FT_PathReset(spec));
        IndirectSetLock((void **)spec, lock = 1);
        THROW_ERR(_FT_PathFullPath((*spec)->path, path));
        THROW_ERR(_FT_PathSplitLeaf((*spec)->path, name));
        if ((*spec)->path[1] == ':')
            MemoryMove((*spec)->path, (*spec)->path + 2, sizeof((*spec)->path) - 2);
        IndirectSetLock((void **)spec, lock = 0);
        break;
    } while (1);
done:
    if (err != 0) {
        *replace = 0;
        *name = 0;
    }
    if (lock)
        IndirectSetLock((void **)spec, 0);
    if (moved)
        TRACE_IF_TEXT(!SetCurrentDirectoryA(saved), GetLastError(), 0);
    return err;
}
