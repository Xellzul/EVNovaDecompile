// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib ClWinCode */

#include <string.h>
#include "burgertypes.h"
#include "burger.h"
#include "burgerplat.h"
#include "win32.h"

#define kMaxCommand     516

static const char *ParseBeyondWhiteSpace(const char *Input)
{
    while (Input[0] == ' ' || Input[0] == '\t')
        ++Input;
    return Input;
}

/* Hand every file on the command line, the program's own name left out, to Proc; its folder becomes
   prefix 8. Returns FALSE if there was one. */
Word SystemProcessFilenames(Word (*Proc)(const char *FileName))
{
    WIN32_FIND_DATAA Data;
    char Name[kMaxCommand];
    const char *Command;
    const char *Next;
    char *Path;
    Word Result;
    Word First;
    Word i;

    Result = 1;
    First = 1;
    Command = GetCommandLineA();
    if (Command) {
        while (Command = ParseBeyondWhiteSpace(Command), Command[0]) {
            Next = ParseQuotedString(Name, sizeof(Name), Command);
            if (Next == Command) {
                i = 0;
                do {
                    Name[i] = Next[0];
                    ++Next;
                    ++i;
                } while (Next[0] && Next[0] != ' ' && Next[0] != '\t');
                Name[i] = 0;
            }
            Command = Next;
            if (First) {
                Path = GetFileExtension(Name);
                if (!Path || stricmp(Path, "exe"))
                    break;
                First = 0;
            } else {
                Path = ConvertNativePathToPath(Name);
                if (Path) {
                    SetAPrefix(kPrefixCurrent, Path);
                    DeallocAPointer(Path);
                    PopAPrefix(kPrefixCurrent);
                    FindClose(FindFirstFileA(Name, &Data));
                    Proc(Data.cFileName);
                    Result = 0;
                }
            }
        }
    }
    return Result;
}

/* QuickTime's version as 0xMMmf, 0 if it is missing: the 16 bit library first, then version 3's. */
Word GetQuickTimeVersion(void)
{
    char Path[MAX_PATH];
    char *Number;
    char *Entry;
    void *Info;
    Word32 Handle;
    Word32 Size;
    Word Length;
    Word Digit;
    Word Result;

    Result = 0;
    Handle = 0;
    if (GetSystemDirectoryA(Path, sizeof(Path))) {
        strcat(Path, "\\QTIM32.DLL");
        Entry = "\\StringFileInfo\\040904E4\\ProductVersion";
        Size = GetFileVersionInfoSizeA(Path, &Handle);
        if (!Size) {
            Handle = 0;
            GetSystemDirectoryA(Path, sizeof(Path));
            strcat(Path, "\\QuickTime.qts");
            Entry = "\\StringFileInfo\\040904B0\\FileVersion";
            Size = GetFileVersionInfoSizeA(Path, &Handle);
        }
        if (Size) {
            Info = AllocAPointer(Size);
            if (Info) {
                if (GetFileVersionInfoA(Path, 0, Size, Info) &&
                    VerQueryValueA(Info, Entry, (void **)&Number, &Length)) {
                    Result = AsciiToLongWord2(Number, &Number) << 8;
                    if (Number[0] == '.') {
                        Digit = AsciiToLongWord2(Number + 1, &Number);
                        if (Digit >= 16)
                            Digit = 15;
                        Result |= Digit << 4;
                        if (Number[0] == '.') {
                            Digit = AsciiToLongWord2(Number + 1, 0);
                            if (Digit >= 16)
                                Digit = 15;
                            Result |= Digit;
                        }
                    }
                }
                DeallocAPointer(Info);
            }
        }
    }
    return Result;
}

Word LaunchURL(const char *URLPtr)
{
    return ShellExecuteA(GetDesktopWindow(), "open", URLPtr, 0, 0, SW_SHOW) == 0; /* BUG: 32 or less is failure */
}
