// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib InKeyboard */

#include "burgertypes.h"
#include "burger.h"
#include "macport.h"

#ifdef __cplusplus
extern "C" {
#endif

/* run on every KeyboardKbhit; the list is of handles */
typedef struct PollProcs_t {
    struct PollProcs_t **Next;
    void (*Proc)(void *);
    void *Data;
} PollProcs_t;

unsigned char KeyArray[128];                     /* 0x0086e098 */

static Word PollingRecurse;                      /* 0x00867480 */
static PollProcs_t **MasterKbHitProcList;        /* 0x00867484 */

// FUNCTION: EVNOVA 0x004f1800
void KeyboardCallPollingProcs(void)
{
    PollProcs_t **handle;
    PollProcs_t **next;
    PollProcs_t *entry;

    if (PollingRecurse == 0) {
        PollingRecurse = 1;
        handle = MasterKbHitProcList;
        if (handle != 0) {
            do {
                entry = *handle;
                next = entry->Next;
                entry->Proc(entry->Data);
                handle = next;
            } while (handle != 0);
        }
        PollingRecurse = 0;
    }
}

// FUNCTION: EVNOVA 0x004f1850
void KeyboardAddRoutine(KeyboardCallBack Proc, void *Data)
{
    PollProcs_t **handle;
    PollProcs_t *entry;

    handle = (PollProcs_t **)AllocAHandle2(sizeof(PollProcs_t), 0);
    if (handle != 0) {
        entry = *handle;
        entry->Proc = Proc;
        entry->Data = Data;
        entry->Next = MasterKbHitProcList;
        MasterKbHitProcList = handle;
    }
}

// FUNCTION: EVNOVA 0x004f18a0
void KeyboardRemoveRoutine(KeyboardCallBack Proc, void *Data)
{
    PollProcs_t **handle;
    PollProcs_t **prev;
    PollProcs_t *entry;

    handle = MasterKbHitProcList;
    if (handle != 0) {
        prev = 0;
        do {
            entry = *handle;
            if (entry->Proc == Proc && entry->Data == Data) {
                if (prev != 0)
                    (*prev)->Next = entry->Next;
                else
                    MasterKbHitProcList = entry->Next;
                DeallocAHandle(handle);
                break;
            }
            prev = handle;
            handle = entry->Next;
        } while (handle != 0);
    }
}

// FUNCTION: EVNOVA 0x004f1900
unsigned int KeyboardIsPressed(unsigned int ScanCode)
{
    if (ScanCode < kKeyTableSize)
        return KeyArray[ScanCode] & kKeyDownBit;
    return 0;
}

// FUNCTION: EVNOVA 0x004f1920
Word KeyboardGet(void)
{
    if (KeyboardKbhit() == 0)
        return 0;
    return KeyboardGetch();
}

// FUNCTION: EVNOVA 0x004f1940
void KeyboardFlush(void)
{
    while (KeyboardKbhit() != 0)
        KeyboardGetch();
    FastMemSet(KeyArray, 0, kKeyTableSize);
    MouseClicked = 0;
}

typedef struct ScanEntry_t {
    const char *name;
    int32_t code;
} ScanEntry_t;

/* 0x005776dc */
static ScanEntry_t ScanCodeNames[] = {
    { "Escape",     SC_ESCAPE },
    { "Esc",        SC_ESCAPE },
    { "0",          SC_0 },
    { "1",          SC_1 },
    { "2",          SC_2 },
    { "3",          SC_3 },
    { "4",          SC_4 },
    { "5",          SC_5 },
    { "6",          SC_6 },
    { "7",          SC_7 },
    { "8",          SC_8 },
    { "9",          SC_9 },
    { "A",          SC_A },
    { "B",          SC_B },
    { "C",          SC_C },
    { "D",          SC_D },
    { "E",          SC_E },
    { "F",          SC_F },
    { "G",          SC_G },
    { "H",          SC_H },
    { "I",          SC_I },
    { "J",          SC_J },
    { "K",          SC_K },
    { "L",          SC_L },
    { "M",          SC_M },
    { "N",          SC_N },
    { "O",          SC_O },
    { "P",          SC_P },
    { "Q",          SC_Q },
    { "R",          SC_R },
    { "S",          SC_S },
    { "T",          SC_T },
    { "U",          SC_U },
    { "V",          SC_V },
    { "W",          SC_W },
    { "X",          SC_X },
    { "Y",          SC_Y },
    { "Z",          SC_Z },
    { "F1",         SC_F1 },
    { "F2",         SC_F2 },
    { "F3",         SC_F3 },
    { "F4",         SC_F4 },
    { "F5",         SC_F5 },
    { "F6",         SC_F6 },
    { "F7",         SC_F7 },
    { "F8",         SC_F8 },
    { "F9",         SC_F9 },
    { "F10",        SC_F10 },
    { "F11",        SC_F11 },
    { "F12",        SC_F12 },
    { "-",          SC_MINUS },
    { "=",          SC_EQUALS },
    { "BakSpc",     SC_BACKSPACE },
    { "Tab",        SC_TAB },
    { "[",          SC_LEFTBRACKET },
    { "]",          SC_RIGHTBRACKET },
    { ";",          SC_SEMICOLON },
    { "'",          SC_QUOTE },
    { "`",          SC_TILDE },
    { "\\",         SC_BACKSLASH },
    { ",",          SC_COMMA },
    { ".",          SC_PERIOD },
    { "/",          SC_SLASH },
    { "Enter",      SC_RETURN },
    { "LCtrl",      SC_LEFTCONTROL },
    { "RCtrl",      SC_RIGHTCONTROL },
    { "LShift",     SC_LEFTSHIFT },
    { "RShift",     SC_RIGHTSHIFT },
    { "LAlt",       SC_LEFTALT },
    { "RAlt",       SC_RIGHTALT },
    { "Space",      SC_SPACE },
    { "CapLck",     SC_CAPSLOCK },
    { "NumLck",     SC_NUMLOCK },
    { "ScrLck",     SC_SCROLLLOCK },
    { "Pause",      SC_PAUSE },
    { "Up",         SC_UPARROW },
    { "Down",       SC_DOWNARROW },
    { "Left",       SC_LEFTARROW },
    { "Right",      SC_RIGHTARROW },
    { "Insert",     SC_INSERT },
    { "Delete",     SC_DELETE },
    { "Home",       SC_HOME },
    { "End",        SC_END },
    { "PgUp",       SC_PAGEUP },
    { "PgDn",       SC_PAGEDOWN },
    { "PrtScn",     SC_PRINTSCREEN },
    { "KPad0",      SC_KEYPAD0 },
    { "KPad1",      SC_KEYPAD1 },
    { "KPad2",      SC_KEYPAD2 },
    { "KPad3",      SC_KEYPAD3 },
    { "KPad4",      SC_KEYPAD4 },
    { "KPad5",      SC_KEYPAD5 },
    { "KPad6",      SC_KEYPAD6 },
    { "KPad7",      SC_KEYPAD7 },
    { "KPad8",      SC_KEYPAD8 },
    { "KPad9",      SC_KEYPAD9 },
    { "KPad*",      SC_KEYPADASTERISK },
    { "KPad-",      SC_KEYPADMINUS },
    { "KPad+",      SC_KEYPADPLUS },
    { "KPad.",      SC_KEYPADPERIOD },
    { "KPad/",      SC_KEYPADSLASH },
    { "KPdEnt",     SC_KEYPADENTER },
    { "KPadEnt",    SC_KEYPADENTER },
    { "KPadEnter",  SC_KEYPADENTER },
    { 0, -1 }
};

// FUNCTION: EVNOVA 0x004f1990
void KeyboardScanCodeToString(char *StringPtr, Word StringSize, ULong ScanCode)
{
    const ScanEntry_t *entry;

    if (StringSize != 0) {
        entry = ScanCodeNames;
        do {
            if (entry->code == ScanCode) {
                ScanCode = strlen(entry->name);
                if (ScanCode >= StringSize)
                    ScanCode = StringSize - 1;
                memcpy(StringPtr, entry->name, ScanCode);
                StringPtr[ScanCode] = 0;
                return;
            }
            ++entry;
        } while (entry->name != 0);
        StringPtr[0] = 0;
    }
}

#ifdef __cplusplus
}
#endif
