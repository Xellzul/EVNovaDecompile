// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib PgPrefFile */

#include <stdio.h>
#include <string.h>

#include "burgertypes.h"
#include "burger.h"
#include "burgerplat.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { LINEENTRY_ROOT, LINEENTRY_SECTION, LINEENTRY_ENTRY, LINEENTRY_COMMENT };

/* a circular list of lines; the file's own record is the root */
typedef struct LineEntry_t {
    int32_t Type;
    struct LineEntry_t *Next;
    struct LineEntry_t *Prev;
} LineEntry_t;

typedef struct PrefFile_t {
    LineEntry_t Root;
} PrefFile_t;

typedef struct PrefFileSection_t {
    LineEntry_t Root;
    char SectionName[1];
} PrefFileSection_t;

typedef struct PrefFileEntry_t {
    LineEntry_t Root;
    char *ValueText;
    char KeyText[1];
} PrefFileEntry_t;

typedef struct PrefFileComment_t {
    LineEntry_t Root;
    char Text[1];
} PrefFileComment_t;

#define kLineSize    0x400

#define kOpenBracket  '['
#define kCloseBracket ']'
#define kNewline      '\n'
#define kEquals       '='
#define kSemicolon    ';'
#define kSlash        '/'

#if NOVA_VER <= 10006
static const char TrueWord[] = "TRUE";
static const char FalseWord[] = "FALSE";
#endif

static PrefFile_t *PrefFileNew(void)
{
    PrefFile_t *file;

    file = (PrefFile_t *)AllocAPointer(sizeof(PrefFile_t));
    if (file != 0) {
        file->Root.Type = LINEENTRY_ROOT;
        file->Root.Next = &file->Root;
        file->Root.Prev = &file->Root;
    }
    return file;
}

/* a verbatim line after last */
static void LineEntryAddComment(LineEntry_t *last, const char *text)
{
    PrefFileComment_t *node;
    Word length;

    length = strlen(text);
    node = (PrefFileComment_t *)AllocAPointer(length + sizeof(PrefFileComment_t));
    if (node != 0) {
        memcpy(node->Text, text, length + 1);
        node->Root.Type = LINEENTRY_COMMENT;
        node->Root.Next = last->Next;
        node->Root.Prev = last;
        node->Root.Next->Prev = &node->Root;
        node->Root.Prev->Next = &node->Root;
    }
}

extern PrefFileSection_t *PrefFileAddSection(PrefFile_t *Input, const char *SectionName);
extern void PrefFileSectionAddEntry(PrefFileSection_t *Input, const char *EntryName, const char *Default);

/* sections, "key = value" entries and verbatim lines */
// FUNCTION: EVNOVA 0x004ffa00
PrefFile_t *PrefFileNewFromMemory(const char *Data, uint32_t Length)
{
    char line[kLineSize];
    ULong used;
    PrefFile_t *file;
    char *mark;
    Word c;

    file = PrefFileNew();
    if (file != 0) {
        if (Length != 0) do {
            used = Length;
            ExtractAString2(Data, &used, EXTRACTSTRDELIMITLF, line, sizeof(line));
            Length -= used;
            Data += used;
            c = (Word8)line[0];
            if (c == kOpenBracket) {
                mark = strchr(line, kCloseBracket);
                if (mark != 0) {
                    *mark = 0;
                    PrefFileAddSection(file, line + 1);
                    continue;
                }
            }
            if (c != kEquals && c != kSemicolon && (c != kSlash || (Word8)line[1] != kSlash)) {
                mark = strchr(line, kEquals);
                if (mark != 0) {
                    *mark = 0;
                    StripLeadingAndTrailingWhiteSpace(line);
                    StripLeadingAndTrailingWhiteSpace(mark + 1);
                    if (line[0] != 0)
                        PrefFileSectionAddEntry((PrefFileSection_t *)file->Root.Prev, line, mark + 1);
                    continue;
                }
            }
            LineEntryAddComment(file->Root.Prev, line);
        } while (Length != 0);
        return file;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004ffc50
PrefFile_t *PrefFileNewFromFile(const char *FileName)
{
    void *text;
    uint32_t size;
    PrefFile_t *file;

    text = LoadAFile(FileName, &size);
    if (text != 0) {
        file = PrefFileNewFromMemory((const char *)text, size);
        DeallocAPointer(text);
        return file;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004ffcc0
void PrefFileDelete(PrefFile_t *Input)
{
    LineEntry_t *node;
    LineEntry_t *next;

    if (Input != 0) {
        node = Input->Root.Next;
        while (node != &Input->Root) {
            switch (node->Type) {
            case LINEENTRY_ENTRY:
                DeallocAPointer(((PrefFileEntry_t *)node)->ValueText);
                break;
            }
            next = node->Next;
            DeallocAPointer(node);
            node = next;
        }
        DeallocAPointer(Input);
    }
}

// FUNCTION: EVNOVA 0x004ffd30
Word PrefFileSaveFile(PrefFile_t *Input, const char *FileName)
{
    StreamHandle_t text;
    LineEntry_t *node;
    FILE *out;
    int32_t result;                                /* BUG: never set when the text or the file cannot be made */

    StreamHandleInitPut(&text);

    node = Input->Root.Next;
    while (node != &Input->Root) {
        switch (node->Type) {
        case LINEENTRY_COMMENT:
        default:
            StreamHandlePutStringNoZero(&text, ((PrefFileComment_t *)node)->Text);
            break;
        case LINEENTRY_SECTION:
            StreamHandlePutByte(&text, kOpenBracket);
            StreamHandlePutStringNoZero(&text, ((PrefFileSection_t *)node)->SectionName);
            StreamHandlePutByte(&text, kCloseBracket);
            break;
        case LINEENTRY_ENTRY:
            StreamHandlePutStringNoZero(&text, ((PrefFileEntry_t *)node)->KeyText);
            StreamHandlePutStringNoZero(&text, " = ");
            StreamHandlePutStringNoZero(&text, ((PrefFileEntry_t *)node)->ValueText);
            break;
        }
        StreamHandlePutByte(&text, kNewline);
        node = node->Next;
    }

    StreamHandleEndSave(&text);
    if (text.ErrorFlag == 0) {
        out = OpenAFile(FileName, "w");
        if (out != 0) {
            fwrite(LockAHandle(text.DataHandle), 1, text.EOFMark, out);
            fclose(out);
            result = 0;
        }
    }
    StreamHandleDestroy(&text);
    return result;
}

// FUNCTION: EVNOVA 0x004ffeb0
PrefFileSection_t *PrefFileFindSection(PrefFile_t *Input, const char *SectionName)
{
    LineEntry_t *node;

    node = Input->Root.Next;
    while (node != &Input->Root) {
        if (node->Type == LINEENTRY_SECTION && stricmp(((PrefFileSection_t *)node)->SectionName, SectionName) == 0)
            return (PrefFileSection_t *)node;
        node = node->Next;
    }
    return 0;
}

/* a "[name]" line at the end of the file */
// FUNCTION: EVNOVA 0x004fff10
PrefFileSection_t *PrefFileAddSection(PrefFile_t *Input, const char *SectionName)
{
    PrefFileSection_t *node;
    Word length;

    length = strlen(SectionName);
    node = (PrefFileSection_t *)AllocAPointer(length + sizeof(PrefFileSection_t));
    if (node != 0) {
        memcpy(node->SectionName, SectionName, length + 1);
        node->Root.Type = LINEENTRY_SECTION;
        node->Root.Next = &Input->Root;
        node->Root.Prev = Input->Root.Prev;
        node->Root.Next->Prev = &node->Root;
        node->Root.Prev->Next = &node->Root;
    }
    return node;
}

static PrefFileEntry_t *PrefFileSectionFindEntry(PrefFileSection_t *Input, const char *EntryName)
{
    LineEntry_t *node;

    node = Input->Root.Next;
    while (node->Type > LINEENTRY_SECTION) {
        if (node->Type == LINEENTRY_ENTRY) {
            if (stricmp(((PrefFileEntry_t *)node)->KeyText, EntryName) == 0)
                return (PrefFileEntry_t *)node;
        }
        node = node->Next;
    }
    return 0;
}

#if NOVA_VER <= 10006
/* TRUE, FALSE or a number */
Word PrefFileSectionGetBoolean(PrefFileSection_t *Input, const char *EntryName, Word Default)
{
    PrefFileEntry_t *node;
    char *value;
    char *end;
    Word32 result;

    node = PrefFileSectionFindEntry(Input, EntryName);
    value = node != 0 ? node->ValueText : 0;
    if (value) {
        if (!stricmp(TrueWord, value))
            return 1;
        if (!stricmp(FalseWord, value))
            return 0;
        result = AsciiToLongWord2(value, &end);
        if (end != value)
            return result != 0;
    }
    return Default;
}
#endif

/* kept inside Min and Max unless one of them is zero */
float PrefFileSectionGetFloat(PrefFileSection_t *Input, const char *EntryName, float Default, float Min,
                              float Max)
{
    PrefFileEntry_t *node;
    char *value;
    float result;

    node = PrefFileSectionFindEntry(Input, EntryName);
    value = node != 0 ? node->ValueText : 0;
    if (value == 0 || sscanf(value, "%f", &result) != 1)
        return Default;
    if (!Min || !Max)
        return result;
    if (result < Min)
        return Min;
    if (result > Max)
        return Max;
    return result;
}

double PrefFileSectionGetDouble(PrefFileSection_t *Input, const char *EntryName, double Default, double Min,
                                double Max)
{
    PrefFileEntry_t *node;
    char *value;
    double result;

    node = PrefFileSectionFindEntry(Input, EntryName);
    value = node != 0 ? node->ValueText : 0;
    if (value == 0 || sscanf(value, "%lf", &result) != 1)
        return Default;
    if (!Min || !Max)
        return result;
    if (result < Min)
        return Min;
    if (result > Max)
        return Max;
    return result;
}

/* a quoted value goes out unquoted, even an empty one; an empty plain value leaves the default */
// FUNCTION: EVNOVA 0x004fff90
void PrefFileSectionGetString(PrefFileSection_t *Input, const char *EntryName, const char *Default,
                              char *Buffer, Word BufferSize)
{
    PrefFileEntry_t *node;
    char *value;
    ULong len;

    node = PrefFileSectionFindEntry(Input, EntryName);
    value = node != 0 ? node->ValueText : 0;
    if (value != 0) {
        if (ParseQuotedString(Buffer, BufferSize, value) != value)
            return;
        if (*value != 0)
            Default = value;
    }
    if (BufferSize != 0) {
        if (Default == 0) {
            len = 0;
        } else {
            len = strlen(Default);
            if (len >= BufferSize)
                len = BufferSize - 1;
            memcpy(Buffer, Default, len);
        }
        Buffer[len] = 0;
    }
}

/* "key = value" as the last line of the section Input starts */
// FUNCTION: EVNOVA 0x00500080
void PrefFileSectionAddEntry(PrefFileSection_t *Input, const char *EntryName, const char *Default)
{
    PrefFileEntry_t *node;
    LineEntry_t *next;
    Word length;

    length = strlen(EntryName);
    node = (PrefFileEntry_t *)AllocAPointer(length + sizeof(PrefFileEntry_t));
    if (node != 0) {
        memcpy(node->KeyText, EntryName, length + 1);
        node->ValueText = StrCopy(Default);
        node->Root.Type = LINEENTRY_ENTRY;
        next = Input->Root.Next;
        while (next->Type > LINEENTRY_SECTION)
            next = next->Next;
        node->Root.Next = next;
        node->Root.Prev = next->Prev;
        node->Root.Next->Prev = &node->Root;
        node->Root.Prev->Next = &node->Root;
    }
}

void PrefFileSectionPutFloat(PrefFileSection_t *Input, const char *EntryName, float Data)
{
    char text[64];
    PrefFileEntry_t *node;

    sprintf(text, "%g", Data);
    node = PrefFileSectionFindEntry(Input, EntryName);
    if (node != 0) {
        DeallocAPointer(node->ValueText);
        node->ValueText = StrCopy(text);
    } else {
        PrefFileSectionAddEntry(Input, EntryName, text);
    }
}

#ifdef __cplusplus
}
#endif
