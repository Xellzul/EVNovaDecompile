/* the statically linked BurgerLib and the C runtime calls it uses */
#ifndef BURGER_H
#define BURGER_H

#if TARGET_OS_MAC
typedef char **Handle;
#endif
#include "burgertypes.h"
#include "aterrors.h"
#include "rt3.h"

/* C++ (BurgerLib's own build) takes stdio from MSL and its FILE by name. */
#ifdef __cplusplus
#include <stdio.h>
using std::_FILE;

extern "C" {
#endif

/* the records, by name */
struct HashTable;
struct ITStream;
struct ITImage;
struct ITPort;
struct ITPixels;
struct ITDib;
struct ITDevice;
struct ITPalette;
struct ITRect;
struct ITPixelInfo;
struct ITTransparent;
struct ITBackground;
struct ITColor;
#if !TARGET_OS_MAC
struct RGBQUAD;
struct RECT;
struct HDC__;
struct HICON__;
struct HINSTANCE__;
struct HWND__;
struct ITImageBlock;
#endif
struct PictRect;
struct PictColorTable;
struct ITPoint;
struct VersionEntry;
struct MutexList;
struct MutexNode;
struct NetAddress;
struct NetPacket;
struct NetResolver;
struct NetLookup;
struct ZState;
struct RawSound_t;
struct DirectorySearch_t;
struct Image_t;
struct LinkedListEntry_t;
struct LinkedList_t;
struct PrefFile_t;
struct PrefFileSection_t;
struct RezHeader_t;
struct IDirectSound;
struct _FILE;
struct adpcm_state;
struct AdpcmVoice;
struct StreamHandle_t;
struct WindowNode;
struct FTFile;
struct ITElement;
struct ITKeyEvent;
struct ITInputEvent;
struct ITClick;
struct ITControl;
struct ITPage;
struct FolderSpec;
struct ITPageTable;
struct FTFileInfo;
struct FileTypeMap;
struct DigitalMusicReadState_t;
struct MACEState_t;
struct ADPCMUnpackState_t;
struct ReadFileStream_t;

/* byte order */
#if NOVA_VER <= 10006
#define Swap16(v)  ((ULong)((((v) & 0xff00) >> 8) | (((v) & 0xff) << 8)))
#define Swap32(v)  ((((v) & 0xff000000) >> 24) | (((v) & 0xff0000) >> 8) \
                    | (((v) & 0xff00) << 8) | (((v) & 0xff) << 24))
#else
#define Swap16(v)  ((((v) >> 8) & 0xff) | (((v) & 0xff) << 8))
#define Swap32(v)  ((((v) >> 24) & 0xff) | (((v) >> 8) & 0xff00) \
                    | (((v) & 0xff00) << 8) | (((v) & 0xff) << 24))
#endif
#if !TARGET_OS_MAC && NOVA_VER <= 10006
/* a four-character code read out of a string: "   'zlib'" from its fifth byte on */
#define TagCode(tag)  Swap32(*(ULong *)("   " #tag + 4))
#else
#define TagCode(tag)  (tag)
#endif
#define Swap64(v)  ((((ULongLong)(v) >> 56) & 0x00000000000000FFULL) | (((ULongLong)(v) >> 40) & 0x000000000000FF00ULL) \
                    | (((ULongLong)(v) >> 24) & 0x0000000000FF0000ULL) | (((ULongLong)(v) >> 8) & 0x00000000FF000000ULL) \
                    | (((ULongLong)(v) & 0x00000000FF000000ULL) << 8) | (((ULongLong)(v) & 0x0000000000FF0000ULL) << 24) \
                    | (((ULongLong)(v) & 0x000000000000FF00ULL) << 40) | (((ULongLong)(v) & 0x00000000000000FFULL) << 56))
/* a file's field, big- or little-endian: as a value, or in its place */
#if TARGET_RT_BIG_ENDIAN
#define FromBE16(v) (v)
#define FromBE32(v) (v)
#define FromBE64(v) (v)
#define FromLE16(v) ((((v) & 0xff00) >> 8) | (((v) & 0xff) << 8))
#define FromLE32(v) ((((v) & 0xff000000) >> 24) | (((v) & 0xff0000) >> 8) | (((v) & 0xff00) << 8) \
                     | (((v) & 0xff) << 24))
#define FixBE16(v)
#define FixBE32(v)
#define FixLE16(v) (v) = FromLE16(v)
#define FixLE32(v) (v) = FromLE32(v)
#else
#define FromBE16(v) Swap16(v)
#define FromBE32(v) Swap32(v)
#define FromBE64(v) Swap64(v)
#define FromLE16(v) (v)
#define FromLE32(v) (v)
#define FixBE16(v) (v) = Swap16(v)
#define FixBE32(v) (v) = Swap32(v)
#define FixLE16(v)
#define FixLE32(v)
#endif

/* the C library's, for units that leave its headers out */
#if defined(__MWERKS__) && !TARGET_OS_MAC && (!defined(__cplusplus) || !defined(_MSL_CSTRING))
extern void *memmove(void *dst, const void *src, unsigned int n);
extern void *memcpy(void *dst, const void *src, unsigned int n);
#endif
#if defined(__MWERKS__) && !TARGET_OS_MAC && !defined(__cplusplus)
extern int fclose(evn_FILE *file);
extern unsigned int fread(void *ptr, unsigned int size, unsigned int count,
                          evn_FILE *stream);
extern unsigned int fwrite(const void *ptr, unsigned int size, unsigned int count,
                           evn_FILE *stream);
#endif
#if defined(__MWERKS__) && !TARGET_OS_MAC && (!defined(__cplusplus) || !defined(_MSL_CSTDLIB))
extern int atexit(void (*fn)(void));
#endif
/* Burger.h maps strlen onto the library's word-at-a-time FastStrLen */
extern Word FastStrLen(const char *Input);
#if !TARGET_OS_MAC
#undef strlen
#define strlen(x) FastStrLen(x)
/* the guarded copy the file and sound tools inline */
static inline void BlockMoveData(const void *src, void *dst, ULong size)
{
    if (size != 0)
        memmove(dst, src, size);
}
#endif
extern int stricmp(const char *StrPtr1, const char *StrPtr2);
extern char **__argv;                            /* MSL's */

/* BurgerLib: pointers and handles */
typedef void (*MemPurgeProcPtr)(Word Stage);
#define HANDLELOCK          0x80
#define HANDLEFIXED         0x40                 /* fixed memory flag */
#define HANDLEMALLOC        0x20                 /* allocated outside the heap, safe from purging */
#if TARGET_OS_MAC
/* the mac engine allocates with the Memory Manager */
#define AllocAPointer(size) NewPtr(size)
#define DeallocAPointer(p) DisposePtr((Ptr)(p))
#define GetAPointerSize(p) GetPtrSize((Ptr)(p))
#else
extern void * AllocAPointer(Word32 MemSize);
extern void DeallocAPointer(void *MemPtr);
#endif
#if TARGET_OS_MAC
#define AllocAPointerClear(size) NewPtrClear(size)
#else
extern void * AllocAPointerClear(uint32_t MemSize);
#endif
#if !TARGET_OS_MAC
extern uint32_t GetAPointerSize(void *MemPtr);
#endif
extern void * ResizeAPointer(void *Mem, uint32_t Size);
extern Word PurgeHandles(Word32 MemSize);
extern void CompactHandles(void);
extern void DumpHandles(void);
extern void SetHandlePurgeFlag(void **MemHandle, Word Flag);
#if TARGET_OS_MAC
#define AllocAHandle2(size, flag) NewHandle(size)
#define DeallocAHandle(h) DisposeHandle((Handle)(h))
#define GetAHandleSize(h) GetHandleSize((Handle)(h))
#else
extern void **AllocAHandle2(Word32 MemSize, Word Flag);
extern void DeallocAHandle(void *MemHandle);
extern uint32_t GetAHandleSize(Handle MemHandle);
#endif
extern void **AllocAHandleClear(ULong MemSize);
#if TARGET_OS_MAC
#define ResizeAHandle(h, size) SetHandleSize((Handle)(h), size)
/* the mac engine locks with the Memory Manager */
#define LockAHandle(h) HLock((Handle)(h))
#define UnlockAHandle(h) HUnlock((Handle)(h))
#else
extern Handle ResizeAHandle(Handle Mem, uint32_t Size);
extern char * LockAHandle(Handle MemHandle);
extern void UnlockAHandle(Handle MemHandle);
#endif
extern void FastMemSet(void *DestPtr, Word Fill, Word32 Length);
extern void FastMemSet16(void *DestPtr, Word Fill, Word32 Length);
extern Word32 MaxMemSize;                        /* 0x00576c50 */

/* BurgerLib: numbers and strings */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
typedef struct Random_t {
    Word Seed;
    Word Index1;
    Word Index2;
    Word RndArray[17];
} Random_t;
#endif

#define ASCIILEADINGZEROS   0x8000               /* ToAscii flags */
#define ASCIINONULL         0x4000
#define kDigitMask          0xff                 /* the digits asked for */
#define kSawDigit           0x8000               /* ToAscii has written one: zeros count from here */
#define kMaxDigits          10
#define kMaxHexDigits       8
#define kPascalMaxLen       255
#define EXTRACTSTRDELIMITLF   1                  /* ExtractAString2: stop at the end of a line */
#define EXTRACTSTRNOTRANSLATE 2                  /* keep CR, and CR LF, as they are */
#define kFoldLow            'a'
#define kFoldHigh           'z'
#define kFixedShift         16                   /* Fixed32 is 16.16 */
#define kFixedMax           0x7fffffff
#define kFixedMin           0x80000000
extern Word32 PowerOf2(Word32 Input);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern char *longToAscii2(long Input, char *AsciiPtr, Word Printing);
#define longToAscii(Input, AsciiPtr) longToAscii2(Input, AsciiPtr, 0)
#endif
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern char *LongWordToAscii2(Word32 Input, char *AsciiPtr, Word Printing);
#define ToAscii(dst, value, flags) LongWordToAscii2(value, dst, flags)
#define LongWordToAscii(Input, AsciiPtr) LongWordToAscii2(Input, AsciiPtr, 0)
extern Word32 AsciiToLongWord2(const char *AsciiPtr, char **DestPtr);
extern char *LongWordToAsciiHex2(Word32 Input, char *AsciiPtr, Word Printing);
#else
extern char *ToAscii(char *dst, ULong value, ULong flags);
#endif
extern char *ToAsciiHex(char *dst, ULong value, ULong flags);
extern char *GetFileExtension(const char *name);
extern void ExtractAString2(const char *SrcPtr, ULong *BufSize, Word Flags, char *DestPtr, ULong DestSize);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern char *ParseQuotedString(const char *Input, char *Output, Word OutputLength);
#define ParseQuotedString(out, outSize, src) (ParseQuotedString)(src, out, outSize)
#else
extern char *ParseQuotedString(char *out, int32_t outSize, const char *src);
#endif
extern Handle StrCopyHandle(const char *Input);
extern char *StrCopy(const char *Input);
extern void CStr2PStr(char *DestPtr, const char *SrcPtr);
extern void StripLeadingAndTrailingWhiteSpace(char *text);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern Word RndGetRandom(Random_t *Input, Word Range);
#endif
extern const ULongLong XDouble_Inf;    /* the bits of a double or a float */
extern const ULongLong XDouble_Nan;
extern const ULongLong XDouble_Min;
extern const ULongLong XDouble_Max;
extern const Word32 XFloat_Inf;
extern const Word32 XFloat_Nan;
extern const Word32 XFloat_Min;
extern const Word32 XFloat_Max;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern Random_t RndMain;
#endif

/* BurgerLib: files, folders and paths */
#define PREFIXMAX           35
#define PREFIXBOOT          32                   /* "*:" */
#define PREFIXPREFS         33                   /* "@:" */
#define PREFIXSYSTEM        34                   /* "$:" */
#define kPrefixCurrent      8
#define kPrefixApp          9
#define kDriveCount         26
#define FULLPATHSIZE    0x800
extern Word GetADirectoryEntryExtension(struct DirectorySearch_t *Input,
                                        const char *ExtPtr);
extern void ExpandAPathToBuffer(char *BufferPtr, const char *FileName);   /* to a BurgerLib path */
extern Word FindAVolumeByName(const char *VolumeName);
extern unsigned int SetAPrefix(unsigned int PrefixNum, const char *PrefixName);
extern void PopAPrefix(unsigned int PrefixNum);
extern unsigned int DoesFileExist(const char *FileName);
extern Word CreateDirectoryPath(const char *FileName);
extern Word OpenADirectory(struct DirectorySearch_t *Input, const char *Name);
extern void CloseADirectory(struct DirectorySearch_t *Input);
extern void ExpandAPathToBufferNative(char *BufferPtr, const char *FileName);   /* to a Windows path */
extern Word DoesFileExistNative(const char *FileName);
extern Word GetFileModTimeNative(const char *FileName, struct TimeDate_t *Output);
extern Word GetFileCreateTimeNative(const char *FileName, struct TimeDate_t *Output);
extern Word ChangeADirectory(const char *DirName);
extern Word GetADirectoryEntry(struct DirectorySearch_t *Input);
extern Word DeleteAFileNative(const char *FileName);
extern char *GetAVolumeName(Word DriveNum);
extern void SetDefaultPrefixs(void);
extern Word CreateDirectoryPathNative(char *FileName);
extern char *ConvertNativePathToPath(const char *FileName);
extern void *LoadAFile(const char *FileName, uint32_t *Length);
extern void *LoadAFileFP(evn_FILE *Filefp, uint32_t *Length);
extern void **LoadAFileHandle(const char *FileName);
extern Word fgetstr(char *Input, Word Length, evn_FILE *fp);
extern void fwritelong(Word32 Val, evn_FILE *fp);
extern Word32 fgetlong(evn_FILE *fp);
extern void fwritestr(const char *ValPtr, evn_FILE *fp);
extern ULong fgetfilesize(evn_FILE *fp);
extern evn_FILE *OpenAFile(const char *FileName, const char *type);

/* BurgerLib: preferences, linked lists and a growing text */
extern struct PrefFile_t *PrefFileNewFromMemory(const char *Data, uint32_t Length);
extern void PrefFileDelete(struct PrefFile_t *Input);
extern struct PrefFile_t *PrefFileNewFromFile(const char *FileName);
extern struct PrefFileSection_t *PrefFileFindSection(struct PrefFile_t *Input, const char *SectionName);
extern void PrefFileSectionGetString(struct PrefFileSection_t *Input, const char *EntryName, const char *Default,
                                     char *Buffer, Word BufferSize);
extern Word PrefFileSaveFile(struct PrefFile_t *Input, const char *FileName);
extern void LinkedListInit(struct LinkedList_t *Input);
extern void LinkedListAddNewEntryEnd(struct LinkedList_t *Input, void *Data);
extern struct LinkedListEntry_t *LinkedListGetEntry(struct LinkedList_t *Input, Word EntryNum);
extern void LinkedListAddNewEntryBegin(struct LinkedList_t *Input, void *Data);
extern void StreamHandleInitPut(struct StreamHandle_t *Input);
extern void StreamHandleDestroy(struct StreamHandle_t *Input);
extern void StreamHandleEndSave(struct StreamHandle_t *Input);
extern void StreamHandlePutByte(struct StreamHandle_t *Input, Word Val);
extern void StreamHandlePutStringNoZero(struct StreamHandle_t *Input, const char *SrcPtr);

/* BurgerLib: resources */
extern Word ResourceGetRezNum(struct RezHeader_t *Input, const char *RezName);
extern Handle ResourceLoadHandle(struct RezHeader_t *Input, Word RezNum);
extern Handle ResourceLoadHandleByName(struct RezHeader_t *Input, const char *RezName);
extern void ResourceDestroy(struct RezHeader_t *Input);
extern Word8 ResourceJustLoaded;                 /* 0x00870e11 */

/* BurgerLib: errors, and the program's end */
extern Word SetErrBombFlag(Word Flag);
extern void Fatal(const char *FatalMsg, ...);
extern void NonFatal(const char *fmt, ...);
extern void DebugXString(const char *String);
extern void DebugXLongWord(Word32 i);
extern Word Win95Allow1Instance(const char *LockName);
extern Word BombFlag;
extern char ErrorMsg[512];
extern Word IAmExiting;

/* BurgerLib: time */
#define kMillisPerSecond 1000
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern Word32 ReadTickMicroseconds(void);
#endif
#if !TARGET_OS_MAC || NOVA_VER > 10010
extern Word32 ReadTick(void);
#endif
#define ResetLastTick() LastTick=ReadTick()
extern void WaitTicks(Word TickCount);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void TimeDateGetCurrentTime(struct TimeDate_t *Input);
#endif
extern Word32 LastTick;

/* BurgerLib: images and palettes (QuickDraw's rowBytes: bit 15 marks a PixMap) */
#define kPaletteEntries     0x100
#define kPaletteBytes       (kPaletteEntries * 3)
#define kPixMapFlag         0x8000
#define kPixMapFlagMask     0xc000
#define kRowBytesMask       0x3fff
#define kCtabIndexed        0x8000               /* ctFlags: entries in order, values ignored */
extern void ImageRemapIndexed(struct Image_t *ImagePtr, const Word8 *RemapPtr);
extern void ImageDestroy(struct Image_t *ImagePtr);
extern void ImageDelete(struct Image_t *ImagePtr);
extern Word ImageParseCicn(struct Image_t *Output, const Word8 *InputPtr);
extern Word ImageParsePict(struct Image_t *Output, const Word8 *InputPtr);
extern Word ImageParsePPat(struct Image_t *Output, const Word8 *InputPtr);
extern Word PaletteFindColorIndex(const Word8 *PalPtr, Word Red, Word Green,
                                  Word Blue, Word Count);

/* BurgerLib: the display */
/* a display gamma ramp, each entry 0.0 (black) to 1.0 (full) */
typedef struct GammaTable_t {
    float Red[256];
    float Green[256];
    float Blue[256];
} GammaTable_t;

typedef struct VideoSaveState_t {
    Word Width;
    Word Height;
    Word Depth;
    Word Flags;
} VideoSaveState_t;

#define SETDISPLAYFULLSCREEN       1
#define SETDISPLAYOFFSCREEN        2             /* the page is in system memory */
#define SETDISPLAYDOUBLEOK         4             /* pixel doubling for 320x200 */
#define SETDISPLAYD3D              0x10
#define SETDISPLAYNOWINDOWTWIDDLE  0x20          /* leaves the window's style and place alone */
extern Word SetDisplayToSize(uint32_t Width, uint32_t Height, uint32_t Depth, uint32_t Flags);
extern void ReleaseVideo(void);
extern void VideoSetWindowString(const char *Title);
extern void VideoOSGammaInit(void);
extern void VideoOSGammaDestroy(void);
extern void VideoOSGammaSet(const GammaTable_t *TablePtr);
extern void VideoOSGammaGet(GammaTable_t *TablePtr);
extern void Video555To565(void);
extern void VideoGetCurrentMode(VideoSaveState_t *Input);
extern Word VideoSetMode(const VideoSaveState_t *Input);
extern void OpenGLTextureDraw2DSubRect(Word TexNum, int x, int y, Word Width, Word Height,
                                       const float *UVPtr);
extern void DrawShapeLowLevel(Word x, Word y, Word Width, Word Height, Word Skip,
                              void *ShapePtr);
extern void DrawARect16(int x, int y, Word Width, Word Height, Word Color);
extern void LockVideoPage(void);
extern void UnlockVideoPage(void);
extern Word VideoColorDepth;
extern uint32_t VideoWidth;
extern Word8 *VideoPointer;
extern uint32_t ScreenWidth;
extern uint32_t ScreenHeight;
extern int32_t ScreenFlags;
extern void *Win95MainWindow;
extern Word Win95ApplsActive;
extern unsigned char Win95UseBackBuffer;
extern Word8 *VideoOffscreen;
extern int32_t VideoPageLocked;
extern unsigned char CurrentPalette[0x300];
extern void *BurgerHPalette;
extern void *BurgerHBitMap;
extern int32_t VideoFullScreen;
extern int32_t Win95DestScreenX;
extern int32_t Win95DestScreenY;

/* BurgerLib: the cursor, the mouse, the keyboard and the joystick */
#define kKeyTableSize   0x80
#define kKeyDownBit     1                        /* KeyArray: held now */
#define kKeyPressed     2                        /* pressed since the last read */
/* the characters KeyboardGetch gives for keys that have none */
#define ASCII_HOME        0x91
#define ASCII_UPARROW     0x0b
#define ASCII_PAGEUP      0x92
#define ASCII_LEFTARROW   0x96
#define ASCII_RIGHTARROW  0x15
#define ASCII_END         0x93
#define ASCII_DOWNARROW   0x0a
#define ASCII_PAGEDOWN    0x94
#define ASCII_INSERT      0x95
#define ASCII_DELETE      0x97
#define ASCII_PAUSE       0x80
#define ASCII_F1          0x81
#define ASCII_F2          0x82
#define ASCII_F3          0x83
#define ASCII_F4          0x84
#define ASCII_F5          0x85
#define ASCII_F6          0x86
#define ASCII_F7          0x87
#define ASCII_F8          0x88
#define ASCII_F9          0x89
#define ASCII_F10         0x8a
#define ASCII_F11         0x8b
#define ASCII_F12         0x8c
#define ASCII_SCROLLLOCK  0x8d
#define ASCII_PRINTSCREEN 0x8f
extern void OSCursorShow(void);
extern void OSCursorHide(void);
#if TARGET_OS_MAC
/* the mac engine resets the cursor through the Toolbox */
#define OSCursorReset() InitCursor()
#else
extern void OSCursorReset(void);
#endif
extern unsigned int OSCursorIsVisible(void);
extern void MouseDestroy(void);
extern void MouseSetRange(Word x, Word y);
extern void KeyboardInit(void);
extern void KeyboardDestroy(void);
extern void KeyboardFlush(void);
extern unsigned int KeyboardKbhit(void);
extern unsigned int KeyboardGetch(void);
extern void KeyboardCallPollingProcs(void);
typedef void (*KeyboardCallBack)(void *Data);
extern void KeyboardAddRoutine(KeyboardCallBack Proc, void *Data);
extern void KeyboardRemoveRoutine(KeyboardCallBack Proc, void *Data);
extern void JoystickDestroy(void);
extern void ProcessSystemEvents(void);
extern int32_t MouseClicked;
extern unsigned char OSCursorVisibleFlag;
extern int32_t Win95MouseX;
extern int32_t Win95MouseY;
extern Word JoystickPresent;
extern Word32 Win95MouseButton;
extern unsigned char KeyArray[128];

/* BurgerLib: sounds and songs */
#define kUnityRate          0x10000              /* a sound rate of 1.0 */
#define kMaxVoices          32
#define SOUND_COOKIE        0x40000000           /* a cookie naming a voice slot */
#define SOUNDTYPEBYTE       0                    /* WAVE's 8 bits */
#define SOUNDTYPECHAR       1                    /* AIFF's 8 bits */
#define SOUNDTYPELSHORT     2
#define SOUNDTYPEBSHORT     3
#define SOUNDTYPEADPCM      4                    /* Microsoft's */
#define SOUNDTYPEULAW       7
#define SOUNDTYPEALAW       8
#define SOUNDTYPEMACE3      9
#define SOUNDTYPEMACE6      10
#define SOUNDTYPEOGG        11
#define SOUNDTYPESTEREO     0x8000               /* a flag beside the type */
#define MUSICCODECINIT      0                    /* a song decoder's commands */
#define MUSICCODECDESTROY   1
#define MUSICCODECDECODE    2
#define MUSICCODECRESET     3
#define MusicActive         2                    /* a SystemState bit */
#define kDriverUserMusic    1                    /* BurgerSndExitIn: the music player */
#define kDriverUserSounds   2                    /* BurgerSndExitIn: the sound player */
extern void StopASound(ULong SoundCookie);
extern void KillSoundPlayer(void);
extern void KillDigitalDriver(void);
extern Word ParseSoundFileImage(struct RawSound_t *Output, Word8 *Input,
                                ULong Length);
extern void DigitalMusicPlay(Word SongNum);
extern void DigitalMusicShutdown(void);
extern Word DigitalMusicGetSilenceVal(Word Type);
extern Word32 DigitalMusicDecode(struct DigitalMusicReadState_t *Input, void *DestBuffer,
                                 Word32 Length);
extern Word8 DigitalMusicReadStateInit(struct DigitalMusicReadState_t *Output,
                                       struct RawSound_t *Input, const Word8 *ImagePtr,
                                       Word32 MaxSize,
                                       Word32 (*Proc)(void *, Word8 *, Word32),
                                       void *Parm);
extern void DigitalMusicReadStateDestroy(struct DigitalMusicReadState_t *Input);
extern void DigitalMusicReset(struct DigitalMusicReadState_t *Input);
extern void MACEExp1to6(const Word8 *InBufPtr, Word8 *OutBufPtr, Word32 Count,
                        struct MACEState_t *InStatePtr, struct MACEState_t *OutStatePtr,
                        Word NumChannels, Word WhichChannel);
extern void MACEExp1to3(const Word8 *InBufPtr, Word8 *OutBufPtr, Word32 Count,
                        struct MACEState_t *InStatePtr, struct MACEState_t *OutStatePtr,
                        Word NumChannels, Word WhichChannel);
extern Word ADPCMDecodeBlock(struct ADPCMUnpackState_t *StatePtr);
extern struct ReadFileStream_t *ReadFileStreamNew(const char *FileName, Word32 Count,
                                                  Word32 ChunkSize);
extern void ReadFileStreamDelete(struct ReadFileStream_t *Input);
extern Word ReadFileStreamActive(struct ReadFileStream_t *Input);
extern void ReadFileStreamStop(struct ReadFileStream_t *Input);
extern void ReadFileStreamStart(struct ReadFileStream_t *Input, Word32 Offset);
extern Word8 *ReadFileStreamGetData(struct ReadFileStream_t *Input, Word32 *ReadSizeOut,
                                    Word32 ReadSize);
extern void adpcm_coder(short indata[], char outdata[], int len,
                        struct adpcm_state *state);
extern short Win95DirectSoundVolumes[256];
extern struct IDirectSound *MyDirectSoundDevice;
extern Word MusicVolume;
extern Word SystemState;
extern ULong BurgerVoiceCount;
extern ULong BurgerSndExitIn;
extern int32_t BurgerSndKillProcs[3];
extern char *(*DigitalMusicNameCallback)(Word SongNum); /* a song's file */
extern const short UnpackULawTable[256];
extern const short UnpackALawTable[256];

/* the platform layer: memory and its handles */
typedef struct PackInfo {       /* the handle packers fill it if there is one */
    ULong magic;                /* 'sqsh' */
    ULong tag;                  /* 'zlib', 'pack', 'PACK' or 'none' */
    ULong size;                 /* unpacked size and checksum */
    ULong sum;
    ULong packedSize;
    ULong packedSum;
    ULong reserved[2]; /* stand-in: only the size and the place are known */
} PackInfo;
extern AT_FUNC void * MemoryAllocate(uint32_t size);
extern AT_FUNC void MemoryClear(void *p, uint32_t n);
extern AT_FUNC void MemoryDeallocate(void *p);
extern AT_FUNC void MemoryCopy(void *dst, const void *src, uint32_t n);
extern AT_FUNC void MemoryFill(void *p, char c, uint32_t n);
extern void * MemoryAllocateClear(uint32_t size);
extern AT_FUNC void MemoryMove(void *dst, const void *src, ULong n);
#if NOVA_VER <= 10008
extern AT_FUNC ULong MemoryGetSize(void *p);
#endif
extern AT_FUNC int32_t MemoryChecksum(void *data, uint32_t size);
extern AT_FUNC void IndirectDeallocate(void **p);
extern AT_FUNC void **IndirectInitialize(const void *src, uint32_t size);
extern AT_FUNC unsigned char IndirectSetLock(void **handle, unsigned char lock);
extern AT_FUNC ULong IndirectGetSize(void **handle);
extern AT_FUNC int32_t IndirectSetSize(void **handle, ULong size);
extern AT_FUNC unsigned char IndirectGetLock(void **handle);
extern unsigned char IndirectIsUnicode(void **handle, char *nameOut);
extern AT_FUNC int32_t IndirectAppendData(void **handle, const void *data, ULong length);
extern AT_FUNC int32_t IndirectReplaceData(void **handle, const void *data, ULong length);
extern AT_FUNC int32_t IndirectAppend(void **handle, void **from);
extern int32_t IndirectReplace(void **handle, void **from);
extern AT_FUNC int32_t IndirectInsertData(void **handle, const void *data, ULong length);
extern int32_t IndirectSpliceData(void **handle, ULong offset, ULong oldLength, const void *data,
                         ULong newLength);
extern int32_t IndirectInsertUnicodeTag(void **handle);
extern unsigned char IndirectIsNormalizedUnicode(void **handle);
extern AT_FUNC void **IndirectDuplicate(void **handle);
#define kTagZlib            TagCode('zlib')
extern AT_FUNC int32_t IndirectDecompress(void **handle, ULong tag, PackInfo *info);
extern AT_FUNC int32_t IndirectCompress(void **handle, ULong tag, PackInfo *info);
#if NOVA_VER <= 10006
extern int32_t IndirectShuffle(void **handle, ULong offset, ULong first, ULong second);
#endif
extern AT_FUNC void **IndirectAllocateTempMem(ULong size);
extern AT_FUNC void **IndirectAllocate(ULong size);
extern int32_t _IndirectValidate(void **handle);         /* the heap check */
extern void ProgressiveDispose(struct ZState *state);
extern int32_t ProgressiveDecompress(void **h, void *ref);
extern int32_t ProgressiveCompress(void **h, void *ref);
extern uint32_t crc32(uint32_t crc, const unsigned char *buf,
                           unsigned len);
extern unsigned char (*gIndirectBusy)(void *p);

/* the platform layer: the system, threads and time */
extern AT_FUNC unsigned char IsPlatformOpen(void);
extern AT_FUNC void SystemSetQuitProc(void (*fn)(void));
extern AT_FUNC void SystemSetIdleProc(void (*fn)(void));
extern AT_FUNC unsigned char SystemCheckCallback(void);
extern unsigned char SystemMacOSXOrLater(void);
extern AT_FUNC uint32_t SystemGetTime(void);
extern void SystemYield(void);
extern AT_FUNC void SystemWait(ULong ms);
extern void SystemIdle(void);
extern void _SystemQuitCallback(void);
#if !TARGET_OS_MAC || NOVA_VER <= 10010 /* 1.1.1's Escape Velocity.c calls it undeclared */
extern AT_FUNC int32_t PlatformOpen(void);
extern ULong _PlatformResumeThread(void *thread);
extern ULong _PlatformSuspendThread(void *thread);
extern struct HWND__ *_PlatformGetWindow(void);
extern void _PlatformSetWindow(struct HWND__ *window);
extern struct HWND__ *gPlatWindow;
extern struct HICON__ *gIT_HandCursor;           /* the game cursor */
#endif
extern void PlatformClose(void);
extern void SLDisable(void);
extern void SLEnable(void);
extern unsigned char _ThreadCheckCritical(void);
extern unsigned char _AtomicCheckCritical(void);
extern AT_FUNC unsigned char AtomicMaskApply(ULong *word, ULong bit);
extern AT_FUNC unsigned char AtomicMaskClear(ULong *word, ULong bit);
extern AT_FUNC int32_t AtomicIncrement(int32_t *value, int32_t delta);
extern AT_FUNC void AtomicEnterCritical(void *token);
extern AT_FUNC void AtomicLeaveCritical(void *token);
extern AT_FUNC unsigned char AtomicMaskTest(ULong *word, ULong bit);
extern AT_FUNC int32_t CriticalDispose(void *lock);
extern AT_FUNC int32_t CriticalCreate(void *lock);
extern AT_FUNC void CriticalEnter(void *lock);
extern AT_FUNC void CriticalLeave(void *lock);
extern ULong TimerGetLocalSeconds(void);
extern int32_t TimerGetUTCOffset(char *name);
extern int32_t TimerPrime(void *ref, int32_t period);
extern AT_FUNC ULong TimerGetTicks(void);                 /* milliseconds since boot */
extern AT_FUNC ULong TimerGetTickRate(void);
extern unsigned long long TimerGetMicroseconds(void);
extern ULongLong TimerGetMilliseconds(void);
extern ULong TimerGetUTCSeconds(void);
extern uint32_t TimerGetElapsedSeconds(void);
extern AT_FUNC int32_t TimerGetSeconds(void);
extern void TimerSeconds2Date(ULong seconds, ULong *year, ULong *month, ULong *day, ULong *hour,
    ULong *minute, ULong *second);
extern struct CRITICAL_SECTION gWinCritical;
extern unsigned char gPlatformOpen, gFT_Open, gIT_Open, gDT_Open;    /* what an ASSERT_STATE asks first */
extern unsigned char gClockTimerOpen;

/* the platform layer: strings */
extern AT_FUNC uint32_t StringGetLength(const char *s);
extern AT_FUNC char *StringAppendSafe(char *dst, const char *src, uint32_t n);
extern AT_FUNC int32_t StringCompare(const char *a, const char *b);
extern char *StringFormatSafe(char *out, int32_t size, const char *fmt, ...);
extern char *StringFormat(char *out, const char *fmt, ...);
#ifdef va_start                 /* <stdarg.h> included */
extern char *StringFormatVarg(char *out, ULong size, const char *fmt, va_list args);
#endif
extern int32_t StringCompareSafe(const char *a, const char *b, ULong n);
extern char *StringTokenize(char *s, int delim, char **next);
extern AT_FUNC ULong StringToNumber(const char *s);
extern AT_FUNC char *StringFindDelimiter(const char *s, const char *set);
extern AT_FUNC char *StringCopySafe(char *dst, const char *src, uint32_t size);
extern AT_FUNC char *StringFromNumber(char *out, ULong value);
extern AT_FUNC char *String2UpperCopySafe(char *dst, const char *src, ULong n);
extern char *String2LowerCopySafe(char *dst, const char *src, ULong n);
extern AT_FUNC char *StringDuplicate(const char *s);
extern AT_FUNC char *String2Upper(char *s);
extern char *String2Lower(char *s);
extern AT_FUNC char *StringFindString(const char *s, const char *sub);
extern AT_FUNC char *StringCopy(char *dst, const char *src);
extern AT_FUNC char *StringAppend(char *dst, const char *src);
extern AT_FUNC char *P2CStringCopy(char *dst, const unsigned char *src);
/* StringCopy's body, inline where a name is copied byte by byte */
static inline char *CopyString(char *dst, const char *src)
{
    char *start;

    start = dst;
    while ((*dst++ = *src++) != 0)
        ;
    dst = start;
    return dst;
}
#if TARGET_OS_MAC
extern AT_FUNC unsigned char *C2PStringCopy(unsigned char *dst, const char *src);
extern AT_FUNC unsigned char *C2PString(char *s);
extern AT_FUNC char *P2CString(unsigned char *s);
#endif

/* the platform layer: UTF-16 and UTF-8 */
extern int32_t UnicodeCompare(const unsigned short *a, const unsigned short *b);
extern unsigned short *Unicode2UpperCopySafe(unsigned short *dst, const unsigned short *src,
                                    ULong dstBytes, ULong maxChars);
extern ULong UnicodeGetCharCountFromBytes(const unsigned short *s, ULong bytes);
extern ULong UnicodeGetCharByIndex(const unsigned short *s, ULong index);
extern ULong UnicodeGetByteCount(const unsigned short *s);
extern ULong UnicodeGetCharCount(const unsigned short *s);
extern const unsigned short *UnicodeAdvance(const unsigned short *s, ULong *code);
extern unsigned char UnicodeAdvancePtr(const unsigned short **cursor, ULong *code);
extern unsigned short *UnicodeAppendSafe(unsigned short *dst, const unsigned short *src, ULong size, ULong count);
extern char UnicodePoint2Char8(ULong code);
extern ULong C2UStringByteCount(const char *s);
extern unsigned short *C2UStringCopySafe(unsigned short *dst, const char *src, ULong dstBytes,
                                         ULong maxChars);
extern ULong count_UTF8_to_UTF16(const unsigned char *s, ULong limit);
extern ULong count_UTF16_to_UTF8(const unsigned short *s, ULong limit);
extern unsigned short *convert_UTF8_to_UTF16(unsigned short *dst, const unsigned char *src,
                                    ULong dstBytes, ULong budget, int32_t terminate);
extern unsigned char *convert_UTF16_to_UTF8(unsigned char *dst, const unsigned short *src,
                                   ULong dstBytes, ULong budget, int32_t terminate);
extern ULong count_UTF32_to_UTF16(const ULong *s, ULong limit);
extern unsigned short *convert_UTF32_to_UTF16(unsigned short *dst, const ULong *src, ULong dstBytes,
                                   ULong budget, int32_t terminate);
extern int32_t ConvertUTF32toUTF16(const ULong **sourceStart, const ULong *sourceEnd,
                         unsigned short **targetStart, unsigned short *targetEnd,
                         ULong *budget, int32_t flags);
extern int32_t ConvertUTF16toUTF8(const unsigned short **sourceStart, const unsigned short *sourceEnd,
                         unsigned char **targetStart, unsigned char *targetEnd,
                         ULong *budget, int32_t flags);
extern int32_t ConvertUTF8toUTF16(const unsigned char **sourceStart, const unsigned char *sourceEnd,
                         unsigned short **targetStart, unsigned short *targetEnd,
                         ULong *budget, int32_t flags);
extern ULong unicode_toupper(ULong c);

/* the platform layer: the hash table and the queue */
/* flags of HashCreate */
#define kKeyFold          0x00000001
#define kLargeTable       0x00000002
#define kUnique           0x00000004
#define kLooseSyntax      0x00000008 /* keys with $, every separator */
#if NOVA_VER <= 10008
#define kAnyKey           0x00000010 /* no key-class check */
#endif
#define kKindUTF16        0x01000000 /* keys and values in UTF-16 */
#define kKindBinary       0x02000000
#define kKindMask         0xff000000
extern AT_FUNC struct HashTable * HashCreate(uint32_t flags);
extern AT_FUNC void HashDispose(void *ref);
extern AT_FUNC struct HashTable *HashLoad(ULong flags, void **text);
#if NOVA_VER <= 10008
extern int32_t _HashInsertAppend(void *ref, const char *key, ULong keyLen,
    const char *value, ULong valueLen, unsigned char tag, unsigned char front);
#else
extern int32_t _HashInsertAppend(void *ref, const void *key, ULong keyLen,
    const void *value, ULong valueLen, unsigned char tag, unsigned char front, ULong kind);
#endif
extern AT_FUNC struct HashTable *HashInitialize(ULong flags, const char *text);
extern struct HashTable *HashInitializeUnicode(ULong flags, const unsigned short *text);
extern void *HashLookupUnicode(void *ref, const unsigned short *key, unsigned short *after);
extern char *HashIndex(void *ref, ULong index, char **key, char **value);
extern char *HashIndexUnicode(void *ref, ULong index, char **key, char **value);
extern void **HashSave(void *ref);
extern struct HashTable *HashClone(void *ref);
extern unsigned char HashIsEmpty(void *ref);
extern AT_FUNC char *HashLookup(void *ref, const char *key, char *after);
extern ULong HashGetFlags(void *ref);
extern AT_FUNC int32_t HashAppendData(struct HashTable *t, const char *key, const char *value,
                                      ULong valueLen);
extern int32_t HashInsertData(struct HashTable *t, const char *key, const void *value, ULong valueLen);
extern int32_t HashAppendUnicodeData(struct HashTable *t, const unsigned short *key, const void *value,
    ULong valueLen);
extern int32_t HashAppendUnicode(struct HashTable *t, const unsigned short *key, const unsigned short *value);
extern unsigned char HashRemoveUnicode(struct HashTable *t, const unsigned short *key);
extern int32_t HashInsert(struct HashTable *t, const char *key, const char *value);
extern AT_FUNC int32_t HashAppend(struct HashTable *t, const char *key, const char *value);
extern AT_FUNC unsigned char HashRemove(void *ref, const char *key);
extern AT_FUNC int32_t QueueCreate(void *ref);
extern AT_FUNC void QueueDispose(void *ref);
extern AT_FUNC void QueueInsert(void *ref, void *element);
extern AT_FUNC void *QueueRemove(void *ref);
extern AT_FUNC void *QueueExtract(void *ref, void *element);
extern AT_FUNC void QueueTransfer(void *dstRef, void *srcRef);
extern void QueueEmpty(struct MutexList *list);
extern AT_FUNC ULong QueueGetCount(void *ref);
extern AT_FUNC unsigned char QueueIsEmpty(void *ref);

/* the network; on the Mac the first argument of a Create names the stack */
#if TARGET_OS_MAC && NOVA_VER <= 10010
typedef unsigned short NetStackID;
#else
typedef void *NetStackID;
#endif
extern unsigned char AddressCompare(const void *refA, const void *refB);
extern unsigned short AddressToNetworkStack(const void *ref);
extern void AddressDuplicate(void *to, const struct NetAddress *src);
extern unsigned char AddressIsEmpty(const void *ref);
extern void AddressComposeEmpty(void *ref);
extern void AddressComposeTCPIP(void *ref, unsigned short port, ULong ip);
extern void AddressDecomposeTCPIP(const void *ref, unsigned short *port, ULong *ip);
extern void AddressTranscribe(const void *address, char *out);
extern unsigned char _AddressFromString(struct NetAddress *address, const char *text);
extern unsigned char NetworkStackGetAvail(unsigned short mode);
extern int32_t NetworkStackLoad(ULong wanted);
extern ULong NetworkStackGetAddressList(unsigned short kind, struct NetAddress *out, ULong max);
extern unsigned char NetworkStackGetActive(unsigned short mode);
#if TARGET_OS_MAC
extern short NetworkStackGetSelfAddress(unsigned short kind, struct NetAddress *out);
#else
extern int32_t NetworkStackGetSelfAddress(unsigned short kind, struct NetAddress *out);
#endif
extern void NetworkQueueEmpty(struct MutexList *list);
extern int32_t NetworkQueueFill(struct MutexList *list, unsigned short kind, ULong count, ULong size);
extern void *NetworkQueuePoll(struct MutexList *list);
extern void *NetworkQueueWait(struct MutexList *list, ULong seconds);
extern void NetworkMakeCallback(NetProc proc,
                         void *refcon, struct NetSocket *s, unsigned short event);
extern void _EndpointUnregister(struct NetSocket *s, unsigned short kind);
extern void _EndpointRegister(struct NetSocket *s, unsigned short kind);
extern int32_t _EndpointGetError(void *ref);
extern void _EndpointTickleAll(void);
extern void _EndpointDisposeAll(void);
extern unsigned short EndpointGetElem(void *ref);
extern unsigned short EndpointGetStack(void *ref);
extern unsigned short EndpointGetStatus(void *ref);
extern void EndpointGetCallback(void *handle,
    NetProc *proc, void **refcon);
extern void DatagramDispose(void *ref);
extern void DatagramClose(void *ref, unsigned char graceful);
extern struct NetSocket *DatagramCreate(NetStackID stack, void *refcon,
    NetProc proc,
    struct MutexList *sentList, struct MutexList *freeList, struct MutexList *recvList,
    struct MutexList *expeditedList);
extern void DatagramTickle(void *ref);
extern int32_t DatagramControl(void *ref, void *out, ULong option, ULong value);
extern int32_t DatagramOpen(void *ref, struct NetAddress *address);
extern int32_t DatagramSend(void *ref, struct NetPacket *packet);
extern int32_t DatagramGetAddress(void *ref, struct NetAddress *out);
extern void DatagramGetQueues(void *ref, struct MutexList **sentList,
    struct MutexList **freeList, struct MutexList **recvList, struct MutexList **expeditedList);
extern struct NetStream *StreamCreate(NetStackID stack, void *refcon,
    NetProc proc,
    struct MutexList *sentList, struct MutexList *freeList, struct MutexList *recvList,
    struct MutexList *expeditedList);
extern void StreamTickle(void *ref);
extern void StreamDispose(void *ref);
extern int32_t StreamFlush(struct NetSocket *sock);
extern void StreamClose(void *ref, unsigned char graceful);
extern int32_t StreamOpenServer(void *ref, struct NetAddress *local);
extern int32_t StreamAcceptServer(void *ref, void *other);
extern int32_t StreamOpenClient(void *ref, struct NetAddress *local,
    const struct NetAddress *remote, ULong timeout);
extern int32_t StreamSend(void *ref, struct NetChunk *chunk);
extern int32_t StreamGetAddress(void *ref, struct NetAddress *local,
    struct NetAddress *remote);
extern struct NetStream *StreamCreateBuffered(NetStackID stack, void *refcon,
    NetProc proc,
    FrameProc frame,
    struct MutexList *sentList, struct MutexList *freeList, struct MutexList *outList,
    struct MutexList *expeditedOut);
extern void StreamGetQueues(void *ref, struct MutexList **sentList,
    struct MutexList **freeList, struct MutexList **recvList, struct MutexList **expeditedList);
extern unsigned short BufferedStreamStatus(struct NetSocket *s, unsigned short state);
extern struct NetResolver *ResolverCreate(NetStackID stack, void *refcon,
    NetProc proc,
    struct MutexList *doneList, struct MutexList *freeList);
extern void ResolverTickle(void *ref);
extern void ResolverDispose(void *ref);
extern int32_t ResolverOpen(void *ref);
extern void ResolverClose(void *ref);
extern int32_t ResolveName(void *ref, struct NetLookup *lookup);
extern int32_t SimpleResolve(NetStackID stack, const char *host, struct NetAddress *out);
extern int32_t SimpleSend(struct NetSocket *s, const struct NetAddress *to, void **h);
#if !TARGET_OS_MAC
extern ULong gStacks;
#endif

/* the registration client */
extern int32_t ReggieVersionBegin(void *ref, const char *name);

/* the file tool: a spec from kSpecIDMin to kSpecIDMax is a folder number */
#define kSpecIDMin          -5 /* BUG: -6 (Documents) and -7 (Shared) are folder numbers too */
#define kSpecIDMax          100
#define IsSpecID(spec)      ((int32_t)(spec) >= kSpecIDMin && (int32_t)(spec) <= kSpecIDMax)
extern AT_FUNC int32_t FT_Open(void);
extern void FT_Close(void);
extern AT_FUNC void FT_PathDispose(struct FolderSpec **spec);
#if TARGET_OS_MAC && NOVA_VER <= 10008
extern AT_FUNC short FT_GetResFile(void);
extern AT_FUNC int32_t FT_ResourceLoad(short file, int32_t id, const char *resType, ULong macType,
                                 ULong maxSize, unsigned char temp, void ***handle);
#elif !TARGET_OS_MAC
extern AT_FUNC struct HINSTANCE__ *FT_GetResFile(void);
extern AT_FUNC int32_t FT_ResourceLoad(struct HINSTANCE__ *module, ULong id, const char *resType,
                                       ULong macType, ULong maxSize, int32_t temp, void ***handle);
#endif
extern AT_FUNC int32_t FT_VirtualPathMount(void **handle, unsigned char mode, struct FolderSpec ***result);
extern AT_FUNC int32_t FT_PathCreate(void *where, const char *name, struct FolderSpec ***result);
extern AT_FUNC int32_t FT_FileGetFlags(int32_t folder, const char *name, struct FTFileInfo *info,
                                       unsigned char flags);
extern AT_FUNC int32_t FT_FileSetFlags(int32_t folder, const char *name, struct FTFileInfo *info);
extern AT_FUNC int32_t FT_FileLoad(int32_t folder, const char *name, ULong maxSize, unsigned char temp,
                                 void ***handle);
extern AT_FUNC int32_t FT_FileSave(int32_t folder, const char *name, unsigned char replace, ULong type,
                                 ULong creator, void **handle);
extern AT_FUNC int32_t FT_FileDelete(int32_t folder, const char *name);
extern int32_t _FT_FileRead(struct FTFile *file, ULong count, void *buffer);
extern int32_t _FT_FileWrite(struct FTFile *file, ULong count, const void *buffer);
extern int32_t _FT_FileGetEOF(struct FTFile *file, ULong *size);
extern int32_t _FT_FileSetEOF(struct FTFile *file, ULong size);
extern int32_t _FT_FileGetMark(struct FTFile *file, ULong *position);
extern int32_t _FT_FileSetMark(struct FTFile *file, ULong position);
extern void _FT_FileTypesLookup(const char *name, ULong type, struct FileTypeMap *entry);
extern int32_t _FT_ChunkRead(struct FTFile *file, ULong count, void *buffer);
extern int32_t _FT_ChunkWrite(struct FTFile *file, ULong count, const void *buffer);
extern int32_t _FT_ChunkGetEOF(struct FTFile *file, ULong *size);
extern int32_t _FT_ChunkSetEOF(struct FTFile *file, ULong size);
extern int32_t _FT_ChunkGetMark(struct FTFile *file, ULong *position);
extern int32_t _FT_ChunkSetMark(struct FTFile *file, ULong position);
extern int32_t _FT_BufferRead(struct FTFile *file, ULong count, void *buffer);
extern int32_t _FT_BufferWrite(struct FTFile *file, ULong count, const void *buffer);
extern int32_t _FT_BufferGetEOF(struct FTFile *file, ULong *size);
extern int32_t _FT_BufferSetEOF(struct FTFile *file, ULong size);
extern int32_t _FT_BufferGetMark(struct FTFile *file, ULong *position);
extern int32_t _FT_BufferSetMark(struct FTFile *file, ULong position);
extern unsigned char _FT_IsIndirectBusy(void *p);
extern struct FileTypeMap **gFT_FileTypes;       /* the file-type map */

/* the drawing tool */
/* the system's window, drawing context, point, rectangle and colour */
#if TARGET_OS_MAC
typedef CGrafPtr DTSysContext;
typedef WindowRef DTSysWindow;
typedef struct Point DTSysPoint;
typedef struct Rect DTSysRect;
typedef struct RGBColor DTSysColor;
#else
typedef struct HWND__ *DTSysWindow;
typedef struct HDC__ *DTSysContext;
typedef struct POINT DTSysPoint;
typedef struct RECT DTSysRect;
typedef ULong DTSysColor;                        /* a COLORREF */
#endif
/* QuickDraw's Style bits */
#define kFontBold           0x01
#define kFontItalic         0x02
#define kFontUnderline      0x04
extern AT_FUNC int32_t DT_Open(void);
extern void DT_Close(void);
extern AT_FUNC unsigned char DT_IsOpen(void);
extern AT_FUNC int32_t DT_BufferRead(struct ITStream *stream, unsigned char *dst, ULong count);
#define DT_BufferRead(stream, dst, count) DT_BufferRead(stream, (unsigned char *)(dst), count)
extern int32_t DT_BufferWrite(struct ITStream *stream, const void *src, ULong count);
extern int32_t DT_BufferReset(struct ITStream *stream);
extern struct ITPort *_DT_SurfaceGetContext(void *image);
extern struct ITDevice *_DT_SurfaceGetPrinter(void *image);
extern struct ITPort *_DT_ContextGetContext(struct ITImage *image);
extern struct ITDevice *_DT_PrinterGetPrinter(struct ITImage *image);
extern struct ITPixels *_DT_SurfaceGetImage(void *image);
extern struct ITPixels *_DT_ImageGetImage(struct ITImage *image);
extern struct ITPixels *_DT_ImageGetAlpha(struct ITImage *image);
extern void _DT_ContextDispose(struct ITPort *port);
extern void _DT_PrinterDispose(struct ITDevice *device);
extern void _DT_ImageDispose(struct ITPixels *pixels);
extern void _DT_ImageUnlock(struct ITImage *image, void *other);
extern struct ITImage *_DT_SurfaceCreate(struct ITPort **portOut, struct ITDevice **deviceOut,
                                    struct ITPixels **pixelsOut);
extern int32_t _DT_SurfaceDispose(struct ITImage *image, unsigned char fromPort,
                         unsigned char fromDevice, unsigned char fromPixels);
extern void _DT_PaletteToInverse(unsigned char *table, const struct ITPalette *palette);
extern int32_t _DT_ImageCalcFormat(ULong format, unsigned char *flag, unsigned char *bits,
                         unsigned char *shift, unsigned char *mask, unsigned short *scale);
extern ULong _DT_ImageCalcStamp(const struct ITPixels *info);
extern int32_t _DT_ImageLock(struct ITImage *image, void *other,
                         unsigned char *rebuilt);
extern void _DT_ImageReplace(struct ITImage *a, struct ITImage *b);
extern void _DT_SurfaceReplace(struct ITImage *a, struct ITImage *b);
#if !TARGET_OS_MAC
extern struct ITImage *_DT_StuffMacPixMap(struct ITDib *dib, struct ITImageBlock *block);
#endif
extern int32_t _DT_ContextCreate(struct ITPort *port, DTSysWindow window, DTSysContext dc, unsigned char save);
extern char *_DT_GetFontByNameList(DTSysContext dc, const char *faces, char *out);
extern AT_FUNC int32_t DT_ImageLock(struct ITImage *image, void *other,
                                 struct ITPixelInfo *info, unsigned char *rebuilt);
extern AT_FUNC void DT_ImageUnlock(struct ITImage *image, void *other);
extern void DT_ImageGetRawColor(struct ITImage *image, void *mask, ULong x, ULong y,
    struct ITColor *color);
extern AT_FUNC void DT_ImageSetRawColors(struct ITImage *image, void *mask, ULong row,
                                 struct ITColor *src);
extern AT_FUNC struct ITImage *DT_ImageCreate(struct ITRect *bounds, ULong format,
                                            const struct ITPalette *palette);
extern AT_FUNC void DT_ImageDispose(struct ITImage *image);
extern AT_FUNC void DT_ImageSetRawPixels(struct ITImage *image, void *mask, ULong row,
                                 const unsigned char *src);
extern AT_FUNC struct ITRect *DT_ImageGetRect(struct ITImage *image, struct ITRect *bounds);
extern void *DT_ImageGetMask(struct ITImage *image, void *mask, const struct ITTransparent *trans,
                         unsigned char threshold);
extern int32_t DT_ImageBlend(struct ITImage *image, const struct ITRect *r, const struct ITColor *color);
extern AT_FUNC int32_t DT_ImageResize(struct ITImage *image, void *mask, struct ITRect *bounds);
extern AT_FUNC int32_t DT_ImageCopy(struct ITImage *dst, struct ITRect *dstRect, unsigned char copy,
                                 struct ITImage *src, void *srcMask,
                                 const struct ITTransparent *trans, const struct ITRect *srcRect);
extern AT_FUNC int32_t DT_ImageTile(struct ITImage *dst, struct ITRect *dstRect,
                                 const struct ITPoint *origin, unsigned char copy, struct ITImage *src,
                                 void *srcMask, const struct ITTransparent *trans);
extern AT_FUNC int32_t DT_ImagePreflightTile(struct ITImage *image, void *mask);
extern AT_FUNC int32_t DT_ImageFileLoad(void **handle, struct ITImage **imageOut, struct ITImage **maskOut,
                                 struct ITTransparent *trans, struct ITBackground *bg);
extern int32_t DT_SyncDib(struct ITDib *dib, unsigned char store, unsigned char load);
extern AT_FUNC struct ITRect *DT_SetRect(struct ITRect *r, int32_t left, int32_t top, int32_t right,
                                           int32_t bottom);
#if !TARGET_OS_MAC
extern AT_FUNC struct ITDib *DT_CreateMacPixMap(DTSysContext dc, const struct RECT *bounds, ULong format,
                                 const struct RGBQUAD *colors, int withBitmap);
extern AT_FUNC void DT_DisposeMacPixMap(struct ITDib *dib);
extern int32_t DT_DrawDib(DTSysContext dc, const struct RECT *dst, struct ITDib *src, struct ITDib *mask,
                         const struct ITTransparent *trans, const struct RECT *srcRect);
#endif
extern AT_FUNC void DT_AlphaInfoDefaults(struct ITTransparent *t);
extern AT_FUNC void DT_FileInfoDefaults(struct ITBackground *bg);
extern AT_FUNC struct ITRect *DT_RectOffset(struct ITRect *r, int32_t dh, int32_t dv);
extern AT_FUNC unsigned char DT_IsRectEqual(const struct ITRect *a, const struct ITRect *b);
extern AT_FUNC struct ITImage *DT_ContextCreateRaw(DTSysContext dc, unsigned char save);
extern AT_FUNC int32_t DT_ResetAttributes(struct ITImage *image, unsigned char pen, unsigned char brush,
                                 unsigned char font, unsigned char clip, unsigned char origin);
extern AT_FUNC int32_t DT_SetLineAttributes(struct ITImage *image, const struct ITColor *fore,
                                 const struct ITColor *back, const unsigned char *pattern, ULong width);
extern AT_FUNC DTSysContext DT_PeekAtSysContext(struct ITImage *image);
extern AT_FUNC void DT_ContextDispose(struct ITImage *image);
extern AT_FUNC int32_t DT_GetFillBackColor(struct ITImage *image, struct ITColor *back);
extern AT_FUNC int32_t DT_SetFillBackColor(struct ITImage *image, const struct ITColor *back);
extern AT_FUNC void *DT_GetClipRegion(struct ITImage *image);
extern AT_FUNC int32_t DT_SetClipRegion(struct ITImage *image, void *region);
extern AT_FUNC int32_t DT_SetClipRect(struct ITImage *image, const struct ITRect *r);
extern AT_FUNC int32_t DT_AddInvalidRect(struct ITImage *image, const struct ITRect *r);
extern AT_FUNC int32_t DT_DrawImageTile(struct ITImage *image, const struct ITRect *clip,
                                 const struct ITPoint *origin, struct ITImage *src,
                                 void *mask, const struct ITTransparent *trans,
                                 const struct ITRect *srcRect);
extern AT_FUNC int32_t DT_EraseRect(struct ITImage *image, const struct ITRect *r);
extern int32_t DT_BlendRect(struct ITImage *image, const struct ITRect *r, const struct ITColor *color);
extern int32_t DT_HiliteRectBegin(struct ITImage *image, const struct ITRect *r, unsigned char erase);
extern int32_t DT_HiliteRectEnd(struct ITImage *image, const struct ITRect *r);
extern int32_t DT_HiliteRegionBegin(struct ITImage *image, void *region, unsigned char erase);
extern int32_t DT_HiliteRegionEnd(struct ITImage *image, void *region);
extern int32_t DT_DefineRegionBegin(struct ITImage *image, void *region);
extern int32_t DT_DefineRegionEnd(struct ITImage *image, void *region);
extern AT_FUNC unsigned char DT_IsPointInRect(const struct ITPoint *pt, const struct ITRect *r);
extern AT_FUNC unsigned char DT_IsRectEmpty(const struct ITRect *r);
extern AT_FUNC struct ITRect *DT_RectInset(struct ITRect *r, int32_t dh, int32_t dv);
extern AT_FUNC struct ITRect *DT_RectIntersect(struct ITRect *r, const struct ITRect *a,
                                           const struct ITRect *b);
extern AT_FUNC void *DT_RegionCreate(void);
extern AT_FUNC void DT_RegionDispose(void *region);
extern AT_FUNC struct ITRect *DT_GetRegionRect(struct ITRect *box, void *region);
extern int32_t DT_SetRegionRect(void *region, const struct ITRect *r);
extern int32_t DT_RegionUnion(void *region, void *a, void *b);
extern unsigned char DT_IsRegionEmpty(void *region);
extern AT_FUNC DTSysColor DT_2SysColor(const struct ITColor *color);
#if TARGET_OS_MAC
extern DTSysRect DT_2SysRect(const struct ITRect *r);
#endif
extern AT_FUNC struct ITPoint *CopySys2DT_Point(struct ITPoint *dst, const DTSysPoint *src);
extern AT_FUNC struct ITRect *CopySys2DT_Rect(struct ITRect *dst, const DTSysRect *src);
extern AT_FUNC struct ITColor *CopySys2DT_Color(struct ITColor *color, const DTSysColor *ref);
extern AT_FUNC DTSysPoint *CopyDT_2SysPoint(DTSysPoint *dst, const struct ITPoint *src);
extern AT_FUNC DTSysRect *CopyDT_2SysRect(DTSysRect *dst, const struct ITRect *src);
extern AT_FUNC DTSysColor *CopyDT_2SysColor(DTSysColor *ref, const struct ITColor *color);
extern AT_FUNC struct ITPoint Sys2DT_Point(const DTSysPoint *pt);
#if TARGET_OS_MAC
extern struct ITRect Sys2DT_Rect(const DTSysRect *r);
#endif
extern struct ITPalette gDT_AlphaPalette;        /* the greyscale palette */
extern uint32_t gDT_Mults[9];            /* channel width to 16-bit factor */
extern uint32_t gDT_Printers;            /* open printer devices */
#if TARGET_OS_MAC
extern unsigned char gInTempMem;         /* the next GWorld goes into temporary memory */
#endif
extern struct ITColor gDT_ColorBlack;              /* the default text colour */
extern unsigned char gDT_PatternLtGray[];
extern unsigned char gDT_PatternMdGray[];           /* 50% grey */
extern unsigned char gDT_PatternBlack[];
extern struct ITColor gDT_ColorWhite;              /* the default background */

/* an image file's loader: the stream; the image, its mask, its transparency and its background are the answers */
extern int32_t BMP_Decode(struct ITStream *stream, struct ITImage **imageOut,
                         struct ITImage **maskOut, struct ITTransparent *trans,
                         struct ITBackground *bg);
extern int32_t GIF_Decode(struct ITStream *stream, struct ITImage **imageOut,
                         struct ITImage **maskOut, struct ITTransparent *trans,
                         struct ITBackground *bg);
extern int32_t JPEG_Decode(struct ITStream *stream, struct ITImage **imageOut,
                         struct ITImage **maskOut, struct ITTransparent *trans,
                         struct ITBackground *bg);
extern int32_t PNG_Decode(struct ITStream *stream, struct ITImage **imageOut,
                         struct ITImage **maskOut, struct ITTransparent *trans,
                         struct ITBackground *bg);
extern int32_t PICT_Decode(struct ITStream *stream, struct ITImage **imageOut,
                         struct ITImage **maskOut, struct ITTransparent *trans,
                         struct ITBackground *bg);
extern int32_t PPAT_Decode(struct ITStream *stream, struct ITImage **imageOut,
                         struct ITImage **maskOut, struct ITTransparent *trans,
                         struct ITBackground *bg);
extern int32_t TGA_Decode(struct ITStream *stream, struct ITImage **imageOut,
                         struct ITImage **maskOut, struct ITTransparent *trans,
                         struct ITBackground *bg);
extern int32_t _PICT_ReadRect(struct ITStream *stream, struct PictRect *rect);
extern int32_t _PICT_ReadColorTable(struct ITStream *stream, struct PictColorTable *table);

/* the interface tool */
extern AT_FUNC int32_t IT_Open(void);
extern void IT_Close(void);
extern AT_FUNC unsigned char IT_IsOpen(void);
extern AT_FUNC int32_t IT_OpenBrowser(const char *command);
#if NOVA_VER <= 10008    /* 1.0.8's page files hold one INTERFACE: no path picks among several */
#define IT_ViewChange(window, folder, file, path, anchor) IT_ViewChange(window, folder, file, anchor)
#define IT_ViewCreateParam(title, closeBox, show, bounds, spare, folder, file, path, anchor, proc, refcon, script, out) \
    IT_ViewCreateParam(title, closeBox, show, bounds, spare, folder, file, anchor, proc, refcon, script, out)
#define IT_ViewCreateModal(folder, file, path, proc, refcon, result) IT_ViewCreateModal(folder, file, proc, refcon, result)
#endif
extern AT_FUNC int32_t IT_ViewChange(void *window, struct FolderSpec **folder, const char *file,
                                 const char *path, const char *anchor);
extern AT_FUNC void IT_ViewDispose(void *windowRef);
extern AT_FUNC int32_t IT_ViewSetItemEnabled(void *windowRef, ULong index, unsigned char enable);
extern AT_FUNC int32_t IT_ViewCreateModal(void *folder, const char *file, const char *path,
                                 AT_FUNC int32_t (*proc)(struct WindowNode *window, int32_t refcon,
                                                         int32_t event, void *where, int32_t index,
                                                         const char *name),
                                 int32_t refcon, char *result);
extern AT_FUNC int32_t IT_ViewGetNamedItem(void *windowRef, const char *name);
extern AT_FUNC int32_t IT_ViewSetItemVisible(void *windowRef, ULong index, unsigned char show);
extern AT_FUNC int32_t IT_ViewParamText(void *windowRef, const char *key, const char *value);
#if TARGET_API_MAC_CARBON
extern int32_t IT_ViewParamUnicode(struct WindowNode *window, const char *key, const unsigned short *value);
extern int32_t IT_ViewGetPageNode(struct WindowNode *window, struct ITElement **element);
extern unsigned char IT_ViewGetUnicode(struct WindowNode *window);
#endif
extern int32_t _IT_ViewHandleIdle(struct WindowNode *window);
extern int32_t _IT_ViewHandleKey(struct WindowNode *window, struct ITKeyEvent *key,
                         struct ITClick *click);
extern int32_t _IT_ViewHandleClick(struct WindowNode *window, struct ITInputEvent *event,
                         struct ITClick *click);
extern int32_t _IT_ViewHandleActivate(struct WindowNode *window, unsigned char active);
extern int32_t _IT_ViewHandleEdit(struct WindowNode *window, short event, struct ITClick *click);
extern int32_t _IT_ViewHandleCursor(struct WindowNode *window, struct ITInputEvent *event,
                         short *cursor);
extern int32_t _IT_ViewHandleTest(struct WindowNode *window, void *item, unsigned char *hit);
extern int32_t _IT_ViewHandleDraw(struct WindowNode *window, const struct ITRect *area,
                         unsigned char noBlit);
extern int32_t _IT_ViewSetFocus(struct WindowNode *window, struct ITControl *control, void *item,
                         unsigned char keep);
extern int32_t _IT_ViewMoveFocus(struct WindowNode *window, unsigned char forward,
                         struct WindowNode *skipWindow, struct ITControl *skipControl,
                         void *only);
extern int32_t _IT_ViewQueryFocus(struct WindowNode *window, void **out);
extern int32_t _IT_ViewValidate(struct WindowNode *window);
extern int32_t _IT_ViewCallback(struct WindowNode *window, struct ITPage *page,
                         struct ITControl *control, ULong event);
extern int32_t _IT_ViewDissectLink(struct WindowNode *window, const char *link, char **file,
                         char **anchor);
#if NOVA_VER <= 10008    /* 1.0.8's attributes are always narrow */
#define _IT_ParamModify(window, index, value, wide) IT_ViewModifyParam(window, index, value)
#endif
extern void _IT_PageListDispose(struct ITPageTable *table);
extern AT_FUNC unsigned char IT_ItemCallbackIsViewEnabled(void);
extern AT_FUNC int32_t IT_ItemCallbackSoundEvent(int32_t event);
extern AT_FUNC char *IT_ItemCallbackGetParam(const char *key, unsigned char inherit);
extern AT_FUNC int32_t IT_ItemCallbackGetNumber(const char *s);
extern AT_FUNC struct ITColor IT_ItemCallbackGetColor(const char *s);
extern AT_FUNC unsigned char IT_ItemCallbackGetFlag(const char *s);
#if NOVA_VER <= 10008
extern AT_FUNC int32_t IT_ItemCallbackGetAlign(void);
extern AT_FUNC struct ITRect IT_ItemCallbackGetRect(char *s);
#else
extern AT_FUNC unsigned char IT_ItemCallbackGetAlign(int32_t *align);
#endif
extern int32_t _IT_ItemCallback(struct WindowNode *window, struct ITControl *control, ULong msg,
                         void *a, void *b);
extern AT_FUNC int32_t IT_ItemHandlerInstall(void *windowRef, const char *name,
                                 AT_FUNC int32_t (*proc)(void *hwnd, void *dc, struct ITElement *element,
                                                      void **data, ULong msg, void *a, void *b));
extern AT_FUNC int32_t IT_ButtonHandler(void *hwnd, void *dc, struct ITElement *element, void **data,
                                 ULong msg, void *a, void *b);       /* BUTTON, IMAGE, IMG */
extern AT_FUNC int32_t IT_BorderHandler(void *hwnd, void *dc, struct ITElement *element, void **data,
                                 ULong msg, void *a, void *b);
extern AT_FUNC int32_t IT_FrameHandler(void *hwnd, void *dc, struct ITElement *element, void **data,
                                 ULong msg, void *a, void *b);
extern AT_FUNC int32_t IT_PopupHandler(void *hwnd, void *dc, struct ITElement *element, void **data,
                                 ULong msg, void *a, void *b);
extern AT_FUNC int32_t IT_TextHandler(void *hwnd, void *dc, struct ITElement *element, void **data,
                                 ULong msg, void *a, void *b);       /* TEXTBOX */
extern AT_FUNC unsigned char InputReadMouseState(void *hwnd, struct ITInputEvent *event);
extern AT_FUNC int32_t IT_SetCursor(short cursorId);
extern struct ITElement *PT_ParseTreeInsertNode(struct ITElement *root, struct ITElement *where,
                                      struct ITElement *node, unsigned char before);
extern struct ITElement *PT_ParseTreeGetParent(struct ITElement *root, struct ITElement *node);
extern struct ITElement *PT_ParseTreeGetNext(struct ITElement *root, struct ITElement *node);
extern void PT_ParseTreeDispose(struct ITElement *e);
extern int32_t PT_InterfaceLookup(struct ITElement *index, const char *name, const char *languages, char *href,
                                  char *language, char *iso, unsigned short *title, int32_t *number);
#if TARGET_API_MAC_CARBON
extern int32_t PT_StringTableLoad(struct ITElement *root, unsigned char asChars, struct HashTable **out);
#endif
#if NOVA_VER <= 10008
extern int32_t PT_ParseEncode(void **h, unsigned char url, unsigned char spaces);
#else
extern int32_t PT_ParseEncode(void **h, unsigned char wide, unsigned char url,
                         unsigned char spaces, unsigned char quotes);
#endif
extern struct ITElement *_IT_ParseTreeFindNextTag(struct ITElement *root, struct ITElement *start,
                                      const char *name, unsigned char skip);
extern struct ITElement *_IT_ParseTreeFindLastNode(struct ITElement *root, struct ITElement *element);
extern char *_IT_ParseTreeFindAttribute(struct ITElement *root, struct ITElement *element, const char *tag,
                          const char *key, unsigned char inherit);
#if NOVA_VER <= 10008    /* 1.0.8's attributes are always narrow */
#define _IT_ParseAttributeGetNumber(wide, s) _IT_ParseAttributeGetNumber(s)
#define _IT_ParseAttributeGetAlign(wide, s) _IT_ParseAttributeGetAlign(s)
#define _IT_ParseAttributeGetColor(wide, s) _IT_ParseAttributeGetColor(s)
#define _IT_ParseAttributeGetFlag(wide, s) _IT_ParseAttributeGetFlag(s)
#define _IT_ParseAttributeGetRect(wide, s) _IT_ParseAttributeGetRect(s)
#endif
extern int32_t _IT_ParseAttributeGetNumber(unsigned char wide, const char *s);
extern struct ITColor _IT_ParseAttributeGetColor(unsigned char wide, const char *s);
extern struct ITRect _IT_ParseAttributeGetRect(unsigned char wide, char *s);
extern char *_IT_SimpleFindAttribute(struct ITElement *element, const char *key);
extern struct ITControl *gIT_CurrentItem;        /* the control a proc serves */
extern struct WindowNode *gIT_CurrentView;       /* the window a proc serves */
extern struct HashTable *gIT_DefaultHash;
extern struct WindowNode *gIT_ViewList;
extern struct ControlType *gIT_HandlerList;

/* the sound tool */
extern AT_FUNC void ST_DisposeSound(SoundRef snd);
extern AT_FUNC unsigned short ST_IsSoundPlaying(SoundRef snd);
extern AT_FUNC void ST_SetSysVolume(unsigned short level);
extern AT_FUNC unsigned short ST_GetSysVolume(void);
extern AT_FUNC void ST_HaltSound(SoundRef sound);
extern void ST_Close(void);
extern AT_FUNC int32_t ST_Open(unsigned short channels, ULong device);
extern AT_FUNC SoundRef ST_PlaySound(SoundRef snd, unsigned short priority, unsigned short level);
extern AT_FUNC SoundRef ST_PlaySoundParam(SoundRequest *req);
extern unsigned char _ST_SupportsSystemVolume(void);
extern int32_t _ST_GetSystemVolume(ULong *left, ULong *right, ULong *max);
extern ULong UFix32_Divide(ULong device, ULong rate);
extern ULong UFix32_Multiply(ULong ratio, ULong rate);
extern ULong UFix32_To_UInt32(ULong rate);
extern ULong UInt32_To_UFix32(ULong value);
extern int32_t SInt32_To_SFix32(int32_t value);
extern int32_t SFix32_To_SInt32(int32_t value);
#if NOVA_VER <= 10001
extern char ADPCM_Mixer(ULong *data, short **out, ULong frames, ULong step,
                                  struct AdpcmVoice *voice, unsigned short left,
                                  unsigned short right);
#else
extern unsigned char ADPCM_Mixer(ULong *data, short **out, ULong frames, ULong step,
                                  struct AdpcmVoice *voice, unsigned short left,
                                  unsigned short right);
#endif
#if NOVA_VER > 10000 /* statics of the sound tool before */
extern uint32_t gSaveLeftVolume;
extern uint32_t gSaveMaxVolume;
extern unsigned char gSoundToolOpen;
extern int32_t gNumVoices;
extern ULong gSaveRightVolume;
#endif
extern ULong gSampleRate;

/* the Memory Manager, resources, dates and QuickTime, where the system or qtmlClient.lib has them */
#if !TARGET_OS_MAC || NOVA_VER > 10010
extern void HLock(Handle h);
extern void HUnlock(Handle h);
extern void HPurge(Handle h);
extern void DetachResource(Handle h);
extern Handle GetResource(uint32_t type, short id);
#endif
#if !TARGET_OS_MAC
extern int32_t CountResources(uint32_t type);
#endif
#if !TARGET_OS_MAC || NOVA_VER > 10010
extern Handle GetIndResource(uint32_t type, short index);
extern void ReleaseResource(Handle h);
extern void GetResInfo(Handle h, short *id, uint32_t *type,
                       unsigned char *name);
extern void GetDateTime(uint32_t *seed);
#endif
#if !TARGET_OS_MAC
extern short Gestalt(uint32_t selector, int32_t *response);
#endif
#if !TARGET_OS_MAC || NOVA_VER > 10010
extern short EnterMovies(void);
extern void ExitMovies(void);
#endif
extern void QTDisposeGWorld(QTGWorldPtr gworld);
#if !TARGET_OS_MAC
extern void SetTrackGWorld(void *track, QTGWorldPtr port, void *gdh,
                           short (*proc)(void *track, int32_t refCon), int32_t refCon);
extern int32_t GetTimeBaseFlags(void *timeBase);
extern void SetTimeBaseFlags(void *timeBase, int32_t flags);
#endif

/* the language's booleans, and the checks */
/* MacTypes.h's booleans: byte-wide for C; the win port's C++ has plain ints from burgertypes.h */
#if !TARGET_OS_MAC && NOVA_VER <= 10006 && __MWERKS__ >= 0x3000
#define false 0
#define true  1
#elif !defined(__cplusplus)
#define false ((unsigned char)0)
#define true  ((unsigned char)1)
#endif
/* Apple's AssertMacros.h: the code is copied once, then tested */
#define require_noerr(errorCode, exceptionLabel) \
    do { int32_t evalOnceErrorCode = (errorCode); \
         if (0 != evalOnceErrorCode) goto exceptionLabel; } while (0)
#include "atassert.h"

#ifdef __cplusplus
}

/* read by OCWin95Code, set nowhere */
namespace Burger {
class Win32 {
public:
    static struct HINSTANCE__ *m_pInstance;
};
}
#elif !TARGET_OS_MAC && NOVA_VER <= 10006
extern void *Win95Instance;
#endif

#endif
