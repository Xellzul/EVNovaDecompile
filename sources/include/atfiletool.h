/* AmbrosiaTools' file tool: its records and the calls between its objects */
#ifndef ATFILETOOL_H
#define ATFILETOOL_H

#include <stddef.h>
#include "burgertypes.h"
#include "burgerplat.h"
#include "atfilestr.h"
#if !TARGET_OS_MAC
#include "win32.h"
#endif

struct FTFile;

typedef struct FTProcs {
    int32_t (*read)(struct FTFile *file, ULong count, void *buffer);
    int32_t (*write)(struct FTFile *file, ULong count, const void *buffer);
    int32_t (*getEOF)(struct FTFile *file, ULong *size);
    int32_t (*setEOF)(struct FTFile *file, ULong size);
    int32_t (*getMark)(struct FTFile *file, ULong *position);
    int32_t (*setMark)(struct FTFile *file, ULong position);
} FTProcs;

typedef struct FTLink {
    struct FTFile *next;
} FTLink;                                        /* a file's place in the list of open files, or its head */

typedef struct FTFile {
    FTLink link;                                 /* open-file list */
    ULong size;
    ULong position;
    int32_t refCount;
#ifdef AT_DEBUG
    unsigned char traced;                        /* the debug library's */
#endif
    unsigned char mode;
    FTProcs procs;                               /* one of the three FT_Open tables */
#ifdef AT_DEBUG
    char name[256];                              /* the debug library's */
#endif
#if TARGET_OS_MAC
    short refNum;
    short vRefNum;
    int32_t dirID;
#else
    void *hFile;                                 /* the native file, or -1 */
    char path[MAX_PATH];
#endif
    void **memHandle;                            /* a file over a memory handle */
    struct FTFile *parent;                       /* the open file this one is a member of */
    ULong index;                                 /* its place in the parent's table */
    void **archiveHeader;                        /* of a file of files: its FTArchiveHeader */
    void **archiveTable;                         /* and its FTArchiveEntry[] */
} FTFile;

typedef struct FolderSpec {
    struct FolderSpec **next;                    /* the registered-spec list */
    FTFile *archive;                             /* the open file of files the path leads into */
    FTFile *file;
#if TARGET_OS_MAC
    int32_t volumeDate;                          /* the volume's creation date */
    FSSpec spec;
#else
    char drive[4];                               /* "C:" */
    char path[MAX_PATH];                         /* the rest, from the root */
#endif
} FolderSpec;
#define kFolderSpecSize     (sizeof(FolderSpec) + 1) /* with an empty list of names */
#define kVolumeIndexMax     100
/* a file opened over memory or inside another */
#define IS_FILE_SPEC(spec)  ((*(spec))->file ? 1 : 0)
/* behind the record: Pascal names inside a file of files, 0-terminated */
#define FOLDER_NAMES(spec)  (*(unsigned char **)(spec) + sizeof(FolderSpec))
#define HAS_NAMES(spec)     (*FOLDER_NAMES(spec) ? 1 : 0)

/* The directory of a file that holds files; big-endian, as in archiveHeader and archiveTable. */
typedef struct FTArchiveHeader {
    char signature[4];                           /* "CHNK" */
    ULong headerSize;
    ULong tableOffset;
    ULong entrySize;
    ULong entryCount;
} FTArchiveHeader;

typedef struct FTArchiveEntry {
    char name[64];                               /* "" for a free slot */
    ULong flags;                                 /* 1 << kFTInfoReadable.. */
    ULong offset;
    ULong length;
    ULong type;
} FTArchiveEntry;

typedef struct FTMark {
    FTFile *file;
    ULong position;
} FTMark;

#define kArchiveHeaderSize sizeof(FTArchiveHeader)

#if TARGET_OS_MAC
typedef struct FTDirEntry {
    int32_t id;
    short vRefNum;
} FTDirEntry;
#else
typedef struct FTDirEntry {
    ULong id[3]; /* times and sizes, to tell files apart */
} FTDirEntry;

/* the special-folder lookups, resolved from shell32 / advapi32 / userenv at run time */
typedef int32_t (__stdcall *SHGetFolderPathProc)(HWND hwnd, int csidl, HANDLE token, DWORD flags, char *path);
typedef BOOL (__stdcall *OpenProcessTokenProc)(HANDLE process, DWORD access, HANDLE *token);
typedef BOOL (__stdcall *UserProfileDirProc)(HANDLE token, char *path, ULong *size);
typedef BOOL (__stdcall *AllUsersProfileDirProc)(char *path, ULong *size);

typedef struct BY_HANDLE_FILE_INFORMATION {
    uint32_t dwFileAttributes;
    FILETIME ftCreationTime;
    FILETIME ftLastAccessTime;
    FILETIME ftLastWriteTime;
    uint32_t dwVolumeSerialNumber;
    uint32_t nFileSizeHigh;
    uint32_t nFileSizeLow;
    uint32_t nNumberOfLinks;
    uint32_t nFileIndexHigh;
    uint32_t nFileIndexLow;
} BY_HANDLE_FILE_INFORMATION;
#endif

extern FolderSpec **gFT_PathList;                /* the registered specs */
extern FTLink gFT_FileList;                      /* the open files */
extern FolderSpec **gFT_Path;                    /* the base spec */
extern FTProcs gFT_FileHooks;                    /* the native procedures */
extern FTProcs gFT_ChunkHooks;                   /* the member procedures */
extern FTProcs gFT_BufferHooks;                  /* the memory procedures */

int32_t _FT_PathModify(FolderSpec **base, const void *where, FolderSpec ***result, unsigned char create);
void _FT_PathInsert(FolderSpec **spec);
unsigned char _FT_PathLookup(FolderSpec **spec);
void _FT_PathDispose(void *ref);
int32_t _FT_PathReset(FolderSpec **spec);
int32_t _FT_PathAppend(FolderSpec **spec, const unsigned char *name);
ULong _FT_PathWalk(FolderSpec **spec, ULong offset);
int32_t _FT_PathNameInput(unsigned char *out, const char *in, ULong length);
int32_t _FT_PathNameOutput(char *out, const unsigned char *name);
int32_t _FT_FileOpenWrapper(FolderSpec **spec, unsigned char write, FTFile **result);
void **_FT_FileTypesCreate(void);
unsigned char _FT_FileIsChunky(FolderSpec **spec, ULong *count);
unsigned char _FT_IndirectIsChunky(void **handle);
int32_t _FT_FileUpdateRefCount(FTFile *file, int32_t delta);

int32_t _FT_PathGoToVolume(FolderSpec **spec, ULong index);
int32_t _FT_PathGoToVolumeName(FolderSpec **spec, const unsigned char *volume);
int32_t _FT_PathGoToParent(FolderSpec **spec, unsigned char *leaf);
int32_t _FT_PathGoToChild(FolderSpec **spec, unsigned char *child, unsigned char last);
int32_t _FT_PathValidate(FolderSpec **spec);
unsigned char _FT_IsPathAFile(FolderSpec **spec);
int32_t _FT_FileCreate(FolderSpec **spec, FTFileInfo *info);
int32_t _FT_FileDelete(FolderSpec **spec);
int32_t _FT_FileGetDates(FolderSpec **spec, ULong *created, ULong *modified);
int32_t _FT_FileGetFlags(FolderSpec **spec, FTFileInfo *info, unsigned char checkArchive);
FTFile *_FT_IsFileOpen(FolderSpec **spec);
int32_t _FT_FileOpen(FolderSpec **spec, unsigned char write, FTFile *file);
int32_t _FT_FileClose(FTFile *file);
int32_t _FT_FileFlush(FTFile *file);
AT_FUNC int32_t FT_FileCreate(int32_t where, FTFileInfo *info);
AT_FUNC int32_t FT_FileOpen(int32_t where, const char *name, unsigned char write, FTFile **result);
AT_FUNC int32_t FT_FileClose(void *ref);
AT_FUNC int32_t FT_FileFlush(void *ref);
AT_FUNC int32_t FT_FileRead(void *ref, ULong count, void *buffer);
AT_FUNC int32_t FT_FileWrite(void *ref, ULong count, const void *buffer);
AT_FUNC int32_t FT_FileGetEOF(void *ref, ULong *size);
AT_FUNC int32_t FT_FileSetEOF(void *ref, ULong size);
int32_t FT_FileSetMark(void *ref, ULong position);
#if NOVA_VER > 10008
int32_t _FT_FileSaveAppend(int32_t where, const char *name, unsigned char replace, unsigned char append,
                  ULong type, ULong creator, void **handle);
#endif
AT_FUNC int32_t FT_VirtualFileOpen(void **handle, unsigned char mode, FTFile **result);
#if TARGET_OS_MAC
int32_t _FT_PathGoTo(FolderSpec **spec, int32_t folder);
int32_t _FT_PathGoToMacFSStub(FolderSpec **spec, short vRefNum, int32_t dirID);
int32_t _FT_FileSetFlags(FolderSpec **spec, FTFileInfo *info);
int32_t _FT_ChunkSetFlags(FTFile *archive, const char *name, FTFileInfo *info);
int32_t _FT_RemapError(int32_t err);
#if TARGET_API_MAC_CARBON
int32_t FT_FileIndex(int32_t where, ULong index, FTFileInfo *info, unsigned char flags);
int32_t _FT_GetIndexedChunk(FTFile *archive, ULong index, FTFileInfo *info, FolderSpec **spec);
int32_t _FT_FileIndex(FolderSpec **spec, ULong index, FTFileInfo *info, FTDirEntry *out,
                      unsigned char flags);
#endif
#else
int32_t _FT_PathGoTo(void *ref, int32_t folder);
int32_t _FT_PathGoToDrive(FolderSpec **spec, char drive, const char *dirPath);
int32_t _FT_PathOpenPicker(FolderSpec **spec, const char *title, unsigned char folder, const ULong *types,
                           char *name);
int32_t _FT_PathSavePicker(FolderSpec **spec, const char *title, const char *defaultName,
                           unsigned char *replace, char *name);
int32_t _FT_PathOpenConsole(FolderSpec **spec, const char *prompt, unsigned char folder, const ULong *types,
                            char *name);
int32_t _FT_PathSaveConsole(FolderSpec **spec, const char *prompt, const char *defaultName,
                            unsigned char *replace, char *name);
int32_t _FT_PathGetString(FolderSpec **spec, char *out, ULong size);
int32_t _FT_FileIndex(FolderSpec **spec, ULong index, FTFileInfo *info, FTDirEntry *out, unsigned char flags);
int32_t _FT_FileUniqueName(FolderSpec **spec, const char *prefix, const char *suffix, char *name);
int32_t _FT_PathFullPath(char *dir, const char *relPath);
int32_t _FT_PathSplitLeaf(char *path, char *leaf);
ULong _FT_FileTimeToSeconds(const FILETIME *time);
int32_t _FT_RemapError(ULong winError);
#endif

/* a system error is reported as it is and returned as the file tool's own */
#ifdef AT_DEBUG
#define THROW_REMAP(cause) \
    do { DEBUG_REPORT(0, cause, 1, 0); err = _FT_RemapError(err); goto done; } while (0)
#else
#define THROW_REMAP(cause) \
    do { err = (cause); err = _FT_RemapError(err); goto done; } while (0)
#endif
#define THROW_IF_REMAP(cond, cause) \
    do { if (cond) THROW_REMAP(cause); } while (0)
#define THROW_ERR_REMAP(call) \
    do { int32_t callErr = (call); if (callErr) THROW_REMAP(callErr); } while (0)

int32_t _FT_ChunkFilePreflight(FTFile *file, FTMark *mark);
int32_t _FT_ChunkFilePostflight(FTFile *file, FTMark *mark);
FTFile *_FT_IsChunkOpen(FTFile *archive, const char *name);
int32_t _FT_ChunkOpenPath(FolderSpec **spec, unsigned char write, unsigned char toLast,
                  unsigned char mustBeArchive, FTFile **result, char *leaf);
int32_t _FT_ChunkOpen(FTFile *archive, FTFile *file, const char *name, unsigned char write,
                  unsigned char nested);
int32_t _FT_ChunkClose(FTFile *file);
int32_t _FT_ChunkLoad(FTFile *file);
unsigned char _FT_ChunkLookup(FTFile *archive, const char *name, ULong *index,
                           FTArchiveEntry *entry);
int32_t _FT_ChunkFormat(FTFile *file, ULong entries);
int32_t _FT_ChunkResize(FTFile *archive, ULong offset, ULong length, ULong newLength,
                  ULong *newOffset);
int32_t _FT_ChunkCreate(FTFile *archive, FTFileInfo *info);
int32_t _FT_ChunkDelete(FTFile *archive, const char *name);
int32_t _FT_ChunkGetFlags(FTFile *archive, const char *name, const char *member, FTFileInfo *info,
                  FolderSpec **spec);
int32_t _FT_ChunkGetCount(FTFile *archive, const char *name, ULong *count);

int32_t _FT_BufferOpenWrapper(void **handle, unsigned char mode, FTFile **result);
FTFile *_FT_IsBufferOpen(void **handle);
int32_t _FT_BufferOpen(void **handle, unsigned char mode, FTFile *file);
int32_t _FT_BufferClose(FTFile *file);
int32_t _FT_BufferFlush(FTFile *file);

#define kCopyChunk          0x8000
#define kArchiveEntrySize   sizeof(FTArchiveEntry)
#define ArchiveHeader(f)    (*(FTArchiveHeader **)(f)->archiveHeader)
#define ArchiveEntry(f, i)  ((FTArchiveEntry *)((char *)*(f)->archiveTable \
                             + (i) * ATFromBE32(ArchiveHeader(f)->entrySize)))

#endif
