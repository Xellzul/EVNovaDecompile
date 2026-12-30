// COMPILE: -opt level=2,speed -inline auto,deferred -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: RT3's line: that of AmbrosiaTools' sound part with -inline auto,deferred
/* RT3's reminder to register: its dialog, and the start of the register program */

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#if TARGET_OS_MAC
#include <CFBundle.h>
#include <CFURL.h>
#else
#include "win32.h"
#endif

#include "../runtime/rt3badness.inc"
#include "aterrors.h"

/* mac 1.0.0 to 1.0.2 have this in reg_tool_3.c's object, the dialog and its caller in two places */
#ifndef RT3_NOTICE_DIALOG
#define RT3_NOTICE_DIALOG
struct FolderSpec;

#define kReminderChunk      950
#define kChunkType          'CHNK'
#define kSecondsPerLevel    5
#define kBeeps              5
#define kBeepGap            2000
#if TARGET_OS_MAC
#define kBeepLength         7
#define kRegisterType       'APPL'
#define kRegisterCreator    'Areg'
#define kMaxMatches         20
#else
#define kShellFailed        32
#endif

#if TARGET_API_MAC_CARBON
#define kReminderPage       0
extern unsigned char *PStringAppend(unsigned char *dst, const unsigned char *src);
extern Boolean CFURLGetFSRef(CFURLRef url, FSRef *fsRef);
#else
#define kReminderPage "classic.iml"
#endif

#if TARGET_OS_MAC
extern pascal OSErr NameFileSearch(const unsigned char *volName, short vRefNum, const unsigned char *fileName,
                            FSSpec *matches, int32_t reqMatchCount, int32_t *actMatchCount,
                            Boolean newSearch, Boolean partial);
#endif

static AT_FUNC int32_t _RT3_DisplayNoticeCallback(WindowNode *window, int32_t refcon, int32_t event,
                                                  void *where, int32_t item, const char *name);
static int32_t _RT3_LaunchRegisterApp(const char *name, unsigned char search);

#if NOVA_VER > 10008
static unsigned char gRT3_FirstCall;               /* 0x00867174 */
static ULong gRT3_StartTicks;                      /* 0x00867170 */
#endif

#if TARGET_OS_MAC
#line 754 "reg_tool_3.c"
static int32_t _RT3_LaunchRegisterApp(const char *name, unsigned char search)
{
    int32_t err = 0;
    short vRefNum;
    int32_t dirID;
    ProcessSerialNumber psn;
    LaunchParamBlockRec launch;
    ProcessInfoRec process;
#if TARGET_API_MAC_CARBON
    FSSpec spec;
#if NOVA_VER > 10006
    FSSpec bundleSpec;
#endif
    FSRef bundleRef;
    Str255 pname;
#if NOVA_VER > 10006
    Str255 tail;
#endif
#else
    Str255 pname;
    FSSpec spec;
#endif
    int32_t count;
    FInfo finfo;
    FSSpec matches[kMaxMatches];

    ASSERT(name != 0);
    ASSERT(name[0] != 0);
    if (search) {
        unsigned char found = 0;

        if (!found) {
            C2PStringCopy(pname, name);
            err = HGetVol(0, &vRefNum, &dirID);
            if (err == 0)
                err = FSMakeFSSpec(vRefNum, dirID, pname, &spec);
            if (err == 0)
                found = 1;
        }
        if (!found) {
            psn.highLongOfPSN = 0;
            psn.lowLongOfPSN = kCurrentProcess;
            process.processInfoLength = sizeof(ProcessInfoRec);
            process.processAppSpec = &spec;
            process.processName = pname;
            err = GetProcessInformation(&psn, &process);
            if (err == 0) {
                C2PStringCopy(pname, name);
                vRefNum = spec.vRefNum;
                dirID = spec.parID;
                err = FSMakeFSSpec(vRefNum, dirID, pname, &spec);
            }
            if (err == 0)
                found = 1;
        }
#if TARGET_API_MAC_CARBON
        if (!found) {
            CFBundleRef bundle = 0;
            CFURLRef url = 0;
            Boolean isFolder = 0;

            if ((bundle = CFBundleGetMainBundle()) != 0
                && (url = CFBundleCopyBundleURL(bundle)) != 0
                && CFURLGetFSRef(url, &bundleRef)) {
#if NOVA_VER <= 10006
                err = FSGetCatalogInfo(&bundleRef, 0, 0, 0, &spec, 0);
                if (err == 0) {
                    C2PStringCopy(pname, name);
                    vRefNum = spec.vRefNum;
                    dirID = spec.parID;
                    err = FSMakeFSSpec(vRefNum, dirID, pname, &spec);
                    found = 1;
                }
#else
                err = FSGetCatalogInfo(&bundleRef, 0, 0, 0, &bundleSpec, 0);
                if (err == 0) {
                    C2PStringCopy(pname, name);
                    vRefNum = bundleSpec.vRefNum;
                    dirID = bundleSpec.parID;
                    err = FSMakeFSSpec(bundleSpec.vRefNum, bundleSpec.parID, pname, &spec);
                    if (err == 0) {
                        found = 1;
                    } else {
                        C2PStringCopy(pname, ":");
                        PStringAppend(pname, bundleSpec.name);
                        PStringAppend(pname, C2PStringCopy(tail, ":Contents:Resources:"));
                        PStringAppend(pname, C2PStringCopy(tail, name));
                        vRefNum = bundleSpec.vRefNum;
                        dirID = bundleSpec.parID;
                        err = FSMakeFSSpec(bundleSpec.vRefNum, bundleSpec.parID, pname, &spec);
                        if (err == 0)
                            found = 1;
                    }
                }
#endif
            }
            if (url != 0)
                CFRelease(url);
        }
#endif
        if (found) {
            launch.launchBlockID = extendedBlock;
            launch.launchEPBLength = extendedBlockLen;
            launch.launchFileFlags = 0;
            launch.launchControlFlags = launchContinue | launchNoFileFlags;
            launch.launchAppSpec = &spec;
            launch.launchAppParameters = 0;
            err = LaunchApplication(&launch);
            if (err == 0)
                goto done;
        }
    }
    if (search && err == 0)
        goto done;
    count = 0;
    {
        CursHandle cursor = GetCursor(watchCursor);

        if (cursor != 0)
            SetCursor(*cursor);
    }
    C2PStringCopy(pname, name);
    err = NameFileSearch(0, -1, pname, matches, kMaxMatches, &count, 1, 0);
    InitCursor();
    if (count > 0) {
        short i;
        short best = -1;

        for (i = 0; i < count; i++) {
            FSpGetFInfo(&matches[i], &finfo);
            if (finfo.fdType == kRegisterType && finfo.fdCreator == kRegisterCreator
                && (finfo.fdFlags & kIsAlias) == 0)
                best = i;
        }
        if (best != -1) {
            launch.launchBlockID = extendedBlock;
            launch.launchEPBLength = extendedBlockLen;
            launch.launchFileFlags = 0;
            launch.launchControlFlags = launchContinue | launchNoFileFlags;
            launch.launchAppSpec = &matches[best];
            launch.launchAppParameters = 0;
            err = LaunchApplication(&launch);
        }
    }
done:
    return err;
}
#else
static int32_t _RT3_LaunchRegisterApp(const char *name, unsigned char search)
{
    ULong shell;
    int32_t err;
    char path[520];
    char *filePart;

    err = 0;
    shell = 0;
    shell = (ULong)ShellExecuteA(_PlatformGetWindow(), "open", name, 0, 0, SW_SHOWNORMAL);
    if (shell <= kShellFailed
        && SearchPathA(0, name, 0, sizeof(path), path, &filePart) != 0)
        shell = (ULong)ShellExecuteA(_PlatformGetWindow(), "open", path, 0, 0, SW_SHOWNORMAL);
    THROW_IF_TEXT(shell <= kShellFailed, shell, 0);
done:
    return err;
}
#endif

#if NOVA_VER > 10008
#if TARGET_API_MAC_CARBON
/* the word for a count: the window's language table has it wide or plain, else the English one */
#define SET_WORD(name, count, wide, wides, plain, plains, english, englishes)                  \
    if (IT_ViewGetUnicode(window)                                                              \
        && (w = HashLookupUnicode(                                                             \
                strings, (const unsigned short *)((count) == 1 ? wide : wides), 0)) != 0)      \
        THROW_ERR(IT_ViewParamUnicode(0, name, w != 0 ? w : kEmptyW));                         \
    else if (!IT_ViewGetUnicode(window)                                                        \
             && (s = HashLookup(strings, (count) == 1 ? plain : plains, 0)) != 0)              \
        THROW_ERR(IT_ViewParamText(0, name, s != 0 ? s : ""));                                 \
    else                                                                                       \
        THROW_ERR(IT_ViewParamText(0, name, (count) == 1 ? english : englishes));

#define kDayW L"DAY"
#define kDaysW L"DAYS"
#define kTimeW L"TIME"
#define kTimesW L"TIMES"

static int32_t _RT3_DisplayNoticeParameterize(void *window)
{
    int32_t err = 0;
    ULong days;
    ULong launches;
    ITElement *index;
    struct HashTable *strings;
    const unsigned short *w;
    const char *s;
    char text[256];

    index = 0;
    strings = 0;
    THROW_ERR(IT_ViewParamText(0, "RT3_PRODUCT", gDisplayProductName));
    THROW_ERR(IT_ViewGetPageNode(window, &index));
    THROW_ERR(PT_StringTableLoad(index, 0, &strings));
    ASSERT_STATE(!IT_ViewGetUnicode(window) || (HashGetFlags(strings) & kKindUTF16));
    ASSERT_STATE(IT_ViewGetUnicode(window) || !(HashGetFlags(strings) & kKindUTF16));
    days = RT3_GetDaysHad();
    StringFromNumber(text, days);
    THROW_ERR(IT_ViewParamText(0, "RT3_DAY_COUNT", text));
    SET_WORD("RT3_DAY_WORD", days, kDayW, kDaysW, "DAY", "DAYS", "day", "days")
    launches = RT3_GetNumLaunches();
    StringFromNumber(text, launches);
    THROW_ERR(IT_ViewParamText(0, "RT3_TIME_COUNT", text));
    SET_WORD("RT3_TIME_WORD", launches, kTimeW, kTimesW, "TIME", "TIMES", "time", "times")
done:
    if (strings != 0)
        HashDispose(strings);
    return err;
}
#else
// FUNCTION: EVNOVA 0x004eebe0
static int32_t _RT3_DisplayNoticeParameterize(void *window)
{
    int32_t err = 0;
    ULong days;
    ULong launches;
    char text[256];

    THROW_ERR(IT_ViewParamText(0, "RT3_PRODUCT", gDisplayProductName));
    StringFromNumber(text, days = RT3_GetDaysHad());
    THROW_ERR(IT_ViewParamText(0, "RT3_DAY_COUNT", text));
    THROW_ERR(IT_ViewParamText(0, "RT3_DAY_WORD", days == 1 ? "day" : "days"));
    StringFromNumber(text, launches = RT3_GetNumLaunches());
    THROW_ERR(IT_ViewParamText(0, "RT3_TIME_COUNT", text));
    THROW_ERR(IT_ViewParamText(0, "RT3_TIME_WORD", launches == 1 ? "time" : "times"));
done:
    return err;
}
#endif
#endif

#if NOVA_VER <= 10008
static int32_t gRT3_StartTicks = -1;
#endif

/* NOTYET is enabled only after `refcon' times 5 seconds */
// FUNCTION: EVNOVA 0x004eea80
#line 927 "reg_tool_3.c"
static AT_FUNC int32_t _RT3_DisplayNoticeCallback(WindowNode *window, int32_t refcon, int32_t event,
                                                  void *where, int32_t item, const char *name)
{
    int32_t err = 0;
    ULong delay = refcon;
    ULong index = -1;

    switch (event) {
#if NOVA_VER > 10008
    case kViewEventPageOpen:
        _RT3_DisplayNoticeParameterize(window);
        break;
#endif
    case kViewEventPageShown:
        index = IT_ViewGetNamedItem(window, "REGISTER");
        THROW_IF_TEXT(index == -1, kATErrBadState, "Dialog resource is missing or modified");
        index = IT_ViewGetNamedItem(window, "NOTYET");


        THROW_IF_TEXT(index == -1, kATErrBadState, "Dialog resource is missing or modified");
        THROW_ERR(IT_ViewSetItemEnabled(window, index, 0));
        THROW_ERR(IT_ViewSetItemVisible(window, index, 1));
        index = IT_ViewGetNamedItem(window, "HOWLONG");


        THROW_IF_TEXT(index == -1, kATErrBadState, "Dialog resource is missing or modified");

        THROW_ERR(IT_ViewSetItemVisible(window, index, delay != 0 ? true : false));
#if NOVA_VER <= 10008
        gRT3_StartTicks = TimerGetTicks();
        break;
    case kViewEventIdle:
        if (gRT3_StartTicks != 0
            && TimerGetTicks() - gRT3_StartTicks >= TimerGetTickRate() * ((int32_t)delay * kSecondsPerLevel)) {
            index = IT_ViewGetNamedItem(window, "NOTYET");


            THROW_IF_TEXT(index == -1, kATErrBadState, "Dialog resource is missing or modified");
            THROW_ERR(IT_ViewSetItemEnabled(window, index, 1));
            gRT3_StartTicks = 0;
        }
        break;
#else
        if (gRT3_FirstCall) {
            gRT3_FirstCall = 0;
            gRT3_StartTicks = TimerGetTicks();
        }
    case kViewEventIdle:
        if (gRT3_FirstCall == 0
            && TimerGetTicks() - gRT3_StartTicks >= TimerGetTickRate() * ((int32_t)delay * kSecondsPerLevel)) {
            index = IT_ViewGetNamedItem(window, "NOTYET");
            THROW_IF_TEXT(index == -1, kATErrBadState, "Dialog resource is missing or modified");
            THROW_ERR(IT_ViewSetItemEnabled(window, index, 1));
        }
        break;
#endif
    }
done:
    return err;
}

#if NOVA_VER <= 10008
#if NOVA_VER <= 10006
// WIN106: 0x004fb1c0
#line 981 "reg_tool_3.c"
static int32_t _RT3_DisplayNoticeDialog(struct FolderSpec **folder, const char *page)
#else
static int32_t _RT3_DisplayNoticeDialog(struct FolderSpec **folder, const char *page,
                                        unsigned char *registered)
#endif
{
    int32_t err = 0;
    int32_t level = 0; /* unused */
    ULong days;
    ULong hours;
    ULong launches;
    char text[256];

    THROW_ERR(IT_ViewParamText(0, "PRODUCT", gDisplayProductName));
    StringFromNumber(text, days = RT3_GetDaysHad());

    THROW_ERR(IT_ViewParamText(0, "DAYS", text));

    THROW_ERR(IT_ViewParamText(0, "DAYS_PLURAL", days == 1 ? "" : "s"));
    StringFromNumber(text, hours = RT3_GetHoursUsed());

    THROW_ERR(IT_ViewParamText(0, "HOURS", text));

    THROW_ERR(IT_ViewParamText(0, "HOURS_PLURAL", hours == 1 ? "" : "s"));
    StringFromNumber(text, launches = RT3_GetNumLaunches());

    THROW_ERR(IT_ViewParamText(0, "LAUNCHES", text));

    THROW_ERR(IT_ViewParamText(0, "LAUNCHES_PLURAL", launches == 1 ? "" : "s"));
#line 1014 "reg_tool_3.c"
    THROW_ERR(IT_ViewCreateModal(folder, page, 0, _RT3_DisplayNoticeCallback, _RT3_CalcBadness(), text));
    if (StringCompare(String2Upper(text), "NOTYET") != 0) {
#if NOVA_VER <= 10006
        StringCopySafe(text, "Register ", sizeof(text));
        StringAppendSafe(text, gPrivateProductName, sizeof(text));
#if !TARGET_OS_MAC
        StringAppendSafe(text, ".EXE", sizeof(text));
#endif
#line 1021 "reg_tool_3.c"
        THROW_ERR(_RT3_LaunchRegisterApp(text, 1));
#else
        THROW_ERR(RT3_LaunchRegisterApp());
        if (registered != 0)
            *registered = 1;
#endif
    }
done:
    return err;
}
#else
static int32_t _RT3_DisplayNoticeDialog(struct FolderSpec **folder, const char *page,
                                        unsigned char *registered)
{
    int32_t err = 0;
    int32_t level = 0; /* unused */
    char button[256];

    gRT3_FirstCall = 1;
    THROW_ERR(IT_ViewCreateModal(folder, page, 0, _RT3_DisplayNoticeCallback, _RT3_CalcBadness(), button));
    if (StringCompare(String2Upper(button), "NOTYET") != 0) {
        THROW_ERR(RT3_LaunchRegisterApp());
        if (registered != 0)
            *registered = 1;
    }
done:
    return err;
}
#endif
#endif

#ifndef RT3_ONLY_DIALOG
#if NOVA_VER <= 10006
// WIN106: 0x004fb0a0
#line 1165 "reg_tool_3.c"
AT_FUNC int32_t RT3_DisplayNotice(unsigned char force)
#else
/* `registered': the user has started the register program */
// FUNCTION: EVNOVA 0x004ee7a0
AT_FUNC int32_t RT3_DisplayNotice(unsigned char force, unsigned char *registered)
#endif
{
    int32_t err = 0;
    void **chunk = 0;
    struct FolderSpec **folder = 0;
#if TARGET_OS_MAC && NOVA_VER > 10008
    Handle resource;
#endif
    ULong i;

#if NOVA_VER > 10006
    if (registered != 0)
        *registered = 0;
#endif
    ASSERT_STATE(gRT3_Open);
    if (!force && (RT3_GetDaysHad() < kTrialGraceDays || RT3_IsRegistered() != 0))
        goto done;
#if !TARGET_OS_MAC || NOVA_VER > 10003
    if (!DT_IsOpen())
        THROW_ERR(DT_Open());
    if (!IT_IsOpen())
        THROW_ERR(IT_Open());
#endif
#if !TARGET_OS_MAC || NOVA_VER <= 10008
#line 1189 "reg_tool_3.c"
    THROW_ERR(FT_ResourceLoad(FT_GetResFile(), kReminderChunk, "CHNK", kChunkType, kChunkMax, 0, &chunk));
#else
    THROW_IF_AS((resource = GetResource(kChunkType, kReminderChunk)) == 0, ResError(), kATErrNoMemory);
    chunk = IndirectDuplicate((void **)resource);
    ReleaseResource(resource);
    THROW_IF(chunk == 0, kATErrNoMemory);
#endif
#line 1190 "reg_tool_3.c"
    THROW_ERR(FT_VirtualPathMount(chunk, 1, &folder));

#if NOVA_VER <= 10006
    THROW_ERR(_RT3_DisplayNoticeDialog(folder, 0));
#elif NOVA_VER <= 10008
    THROW_ERR(_RT3_DisplayNoticeDialog(folder, 0, registered));
#else
    IT_SetCursor(0);
    THROW_ERR(_RT3_DisplayNoticeDialog(folder, kReminderPage, registered));
#endif
done:
    if (folder != 0)
        FT_PathDispose(folder);
    if (chunk != 0)
        IndirectDeallocate(chunk);
    if (err != 0) {
        for (i = 0; i < kBeeps; i++) {
            if (i != 0)
                SystemWait(kBeepGap);
#if TARGET_OS_MAC
            SysBeep(kBeepLength);
#else
            MessageBeep(0);
#endif
        }
    }
    return err;
}

#if NOVA_VER > 10006
AT_FUNC int32_t RT3_LaunchRegisterApp(void)
{
    int32_t err = 0;
    char command[256];

    StringCopySafe(command, "Register ", sizeof(command));
    StringAppendSafe(command, gPrivateProductName, sizeof(command));
#if !TARGET_OS_MAC
    StringAppendSafe(command, ".EXE", sizeof(command));
#endif
    THROW_ERR(_RT3_LaunchRegisterApp(command, 1));
done:
    return err;
}
#endif
#endif
