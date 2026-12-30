// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib PfPrefsManager: a prefs file from a table of records */

#include <stdio.h>
#include <string.h>
#include "burgertypes.h"
#include "burger.h"

typedef enum {PREFREAD,PREFWRITE,PREFDEFAULT} PrefState_e;

struct PrefsRecord_t;
typedef char *(*PrefsRecordProc_t)(char *, struct PrefsRecord_t *, PrefState_e);

typedef struct PrefsRecord_t {                   /* one entry of the file */
    char *EntryName;
    PrefsRecordProc_t Proc;                      /* reads, writes or defaults it */
    void *DataPtr;
    void *Default;
    Word Count;                                  /* elements at DataPtr */
} PrefsRecord_t;

typedef struct PrefsTemplate_t {                 /* a section and its entries */
    char *Header;
    Word Count;
    PrefsRecord_t *ArrayPtr;
} PrefsTemplate_t;

#define kImageChunk  0x1000
#define kEntrySlack  100

/* StrCpy less its terminator; returns the end. */
static char *StoreAString(char *WorkPtr, const char *Input)
{
    Word Temp;

    Temp = ((const Word8 *)Input)[0];
    if (Temp) {
        do {
            WorkPtr[0] = (char)Temp;
            ++Input;
            Temp = ((const Word8 *)Input)[0];
            ++WorkPtr;
        } while (Temp);
    }
    return WorkPtr;
}

void *PrefsCreateFileImage(PrefsTemplate_t *MyTemplate, Word32 *LengthPtr)
{
    char *ImagePtr;
    char *WorkPtr;
    char *EndPtr;
    Word32 Size;
    Word Count;
    PrefsRecord_t *RecordPtr;

    ImagePtr = (char *)AllocAPointer(kImageChunk);
    WorkPtr = ImagePtr;
    if (ImagePtr) {
        Size = kImageChunk;
        EndPtr = ImagePtr + kImageChunk - kEntrySlack;
        WorkPtr = StoreAString(WorkPtr, MyTemplate->Header);
        WorkPtr[0] = '\n';
        ++WorkPtr;
        Count = MyTemplate->Count;
        if (Count) {
            RecordPtr = MyTemplate->ArrayPtr;
            do {
                if (WorkPtr >= EndPtr) {
                    Word32 Offset;

                    Size += kImageChunk;
                    Offset = WorkPtr - ImagePtr;
                    ImagePtr = (char *)ResizeAPointer(ImagePtr, Size);
                    if (!ImagePtr)
                        break;
                    WorkPtr = ImagePtr + Offset;
                    EndPtr = ImagePtr + Size - kEntrySlack;
                }
                WorkPtr = StoreAString(WorkPtr, RecordPtr->EntryName);
                WorkPtr = StoreAString(WorkPtr, " = ");
                WorkPtr = RecordPtr->Proc(WorkPtr, RecordPtr, PREFWRITE);
                WorkPtr[0] = '\n';
                ++WorkPtr;
                ++RecordPtr;
            } while (--Count);
        }
    }
    if (LengthPtr) {
        Size = 0;
        if (ImagePtr)
            Size = WorkPtr - ImagePtr;
        LengthPtr[0] = Size;
    }
    return ImagePtr;
}

/* Returns FALSE if the whole file was written. */
Word PrefsWriteFile(PrefsTemplate_t *MyTemplate, const char *FileName, Word AppendFlag)
{
    char *ImagePtr;
    Word32 Length;
    FILE *fp;
    Word Result;

    Result = 1;
    ImagePtr = (char *)PrefsCreateFileImage(MyTemplate, &Length);
    if (ImagePtr) {
        fp = OpenAFile(FileName, AppendFlag ? "a" : "w");
        if (fp) {
            if (fwrite(ImagePtr, 1, Length, fp) == Length)
                Result = 0;
            fclose(fp);
        }
        DeallocAPointer(ImagePtr);
    }
    return Result;
}

typedef struct IniIndex_t {                      /* a text file while it is scanned */
    const char *Header;
    const char *ImagePtr;
    Word32 ImageLength;
} IniIndex_t;

static Word MemoryCaseCompare(const char *A, const char *B, Word Length)
{
    Word CharA;
    Word CharB;

    while (Length) {
        CharA = ((const Word8 *)A)[0];
        CharB = ((const Word8 *)B)[0];
        ++A;
        ++B;
        if (CharA >= 'a' && CharA <= 'z')
            CharA -= 'a' - 'A';
        if (CharB >= 'a' && CharB <= 'z')
            CharB -= 'a' - 'A';
        if (CharA != CharB)
            return 1;
        --Length;
    }
    return 0;
}

/* Find an entry in its section and hand its value to the record's Proc; FALSE if it took the default. */
Word ScanIniImage(IniIndex_t *IndexPtr, PrefsRecord_t *Record)
{
    const char *WorkPtr;
    Word32 Remaining;
    Word Length;
    Word Temp;

    WorkPtr = IndexPtr->ImagePtr;
    Remaining = IndexPtr->ImageLength;
    if (Remaining) {
        Length = strlen(IndexPtr->Header);
        while (Remaining > Length) {
            if (MemoryCaseCompare(IndexPtr->Header, WorkPtr, Length)) {
                do {
                    if (!Remaining)
                        goto Default;
                    Temp = ((const Word8 *)WorkPtr)[0];
                    --Remaining;
                    ++WorkPtr;
                } while (Temp != '\n' && Temp != '\r');
                continue;
            }
            WorkPtr += Length;
            Remaining -= Length;
            Length = strlen(Record->EntryName);
            for (;;) {
                do {
                    if (!Remaining)
                        goto Default;
                    Temp = ((const Word8 *)WorkPtr)[0];
                    --Remaining;
                    ++WorkPtr;
                } while (Temp != '\n' && Temp != '\r');
                if (WorkPtr[0] == '[' || Length >= Remaining)
                    goto Default;
                if (!MemoryCaseCompare(Record->EntryName, WorkPtr, Length)) {
                    Temp = ((const Word8 *)WorkPtr)[Length];
                    if (Temp == ' ' || Temp == '=' || Temp == '\t')
                        break;
                }
            }
            WorkPtr += Length;
            Remaining -= Length;
            do {
                if (!Remaining)
                    goto Default;
                Temp = ((const Word8 *)WorkPtr)[0];
                --Remaining;
                ++WorkPtr;
            } while (Temp == ' ' || Temp == '\t');
            if (Temp == '=') {
                do {
                    if (!Remaining)
                        goto Default;
                    Temp = ((const Word8 *)WorkPtr)[0];
                    --Remaining;
                    ++WorkPtr;
                } while (Temp == ' ' || Temp == '\t');
            }
            --WorkPtr;
            if (Record->Proc((char *)WorkPtr, Record, PREFREAD) == WorkPtr)
                break;
            return 1;
        }
    }
Default:
    Record->Proc((char *)WorkPtr, Record, PREFDEFAULT);
    return 0;
}

/* Returns FALSE if the file was read; every entry gets a value or its default. */
Word PrefsReadFile(PrefsTemplate_t *MyTemplate, const char *FileName)
{
    IniIndex_t Image;
    PrefsRecord_t *RecordPtr;
    char *ImagePtr;
    Word32 Length;
    Word Count;
    Word Result;
    FILE *fp;

    ImagePtr = 0;
    Length = 0;
    Result = 1;
    fp = OpenAFile(FileName, "r");
    if (fp) {
        Length = fgetfilesize(fp);
        if (Length) {
            ImagePtr = (char *)AllocAPointerClear(Length);
            if (ImagePtr) {
                fread(ImagePtr, 1, Length, fp);
                Result = 0;
            }
        }
        fclose(fp);
    }
    if (Result)
        Length = 0;
    Count = MyTemplate->Count;
    if (Count) {
        Image.Header = MyTemplate->Header;
        Image.ImagePtr = ImagePtr;
        Image.ImageLength = Length;
        RecordPtr = MyTemplate->ArrayPtr;
        do {
            ScanIniImage(&Image, RecordPtr);
            ++RecordPtr;
        } while (--Count);
    }
    DeallocAPointer(ImagePtr);
    return Result;
}
