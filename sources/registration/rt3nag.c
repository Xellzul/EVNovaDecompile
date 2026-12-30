/* RT3's reminder to register: its dialog, and the start of the register program */

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "win32.h"

#include "aterrors.h"

struct FolderSpec;

#define kReminderChunk      950
#define kChunkType          'CHNK'
#define kSecondsPerLevel    5
#define kBeeps              5
#define kBeepGap            2000
#define kShellFailed        32

#define kReminderPage "classic.iml"

static int32_t _RT3_DisplayNoticeCallback(WindowNode *window, int32_t refcon, int32_t event,
                                                  void *where, int32_t item, const char *name);
static int32_t _RT3_LaunchRegisterApp(const char *name, unsigned char search);

static unsigned char gRT3_FirstCall;               /* 0x00867174 */
static ULong gRT3_StartTicks;                      /* 0x00867170 */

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

#define kLevel2Days         30
#define kLevel2Hours        6
#define kLevel3Days         60
#define kLevel3Hours        12

/* how pressing the trial reminder is, 1 to 3 */
static int32_t _RT3_CalcBadness(void)
{
    int32_t level = 1;
    ULong days;
    ULong hours;

    days = RT3_GetDaysHad();
    hours = RT3_GetHoursUsed();
    if (days > kLevel2Days && hours > kLevel2Hours)
        level++;
    if (days > kLevel3Days && hours > kLevel3Hours)
        level++;
    return level;
}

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

/* NOTYET is enabled only after `refcon' times 5 seconds */
// FUNCTION: EVNOVA 0x004eea80
static int32_t _RT3_DisplayNoticeCallback(WindowNode *window, int32_t refcon, int32_t event,
                                                  void *where, int32_t item, const char *name)
{
    int32_t err = 0;
    ULong delay = refcon;
    ULong index = -1;

    switch (event) {
    case kViewEventPageOpen:
        _RT3_DisplayNoticeParameterize(window);
        break;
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
    }
done:
    return err;
}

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

/* `registered': the user has started the register program */
// FUNCTION: EVNOVA 0x004ee7a0
int32_t RT3_DisplayNotice(unsigned char force, unsigned char *registered)
{
    int32_t err = 0;
    void **chunk = 0;
    struct FolderSpec **folder = 0;
    ULong i;

    if (registered != 0)
        *registered = 0;
    ASSERT_STATE(gRT3_Open);
    if (!force && (RT3_GetDaysHad() < kTrialGraceDays || RT3_IsRegistered() != 0))
        goto done;
    if (!DT_IsOpen())
        THROW_ERR(DT_Open());
    if (!IT_IsOpen())
        THROW_ERR(IT_Open());
    THROW_ERR(FT_ResourceLoad(FT_GetResFile(), kReminderChunk, "CHNK", kChunkType, kChunkMax, 0, &chunk));
    THROW_ERR(FT_VirtualPathMount(chunk, 1, &folder));

    IT_SetCursor(0);
    THROW_ERR(_RT3_DisplayNoticeDialog(folder, kReminderPage, registered));
done:
    if (folder != 0)
        FT_PathDispose(folder);
    if (chunk != 0)
        IndirectDeallocate(chunk);
    if (err != 0) {
        for (i = 0; i < kBeeps; i++) {
            if (i != 0)
                SystemWait(kBeepGap);
            MessageBeep(0);
        }
    }
    return err;
}

int32_t RT3_LaunchRegisterApp(void)
{
    int32_t err = 0;
    char command[256];

    StringCopySafe(command, "Register ", sizeof(command));
    StringAppendSafe(command, gPrivateProductName, sizeof(command));
    StringAppendSafe(command, ".EXE", sizeof(command));
    THROW_ERR(_RT3_LaunchRegisterApp(command, 1));
done:
    return err;
}
