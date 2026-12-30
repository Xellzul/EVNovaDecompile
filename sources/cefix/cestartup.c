// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0
/* startup, ddraw.ini, video mode, cnc-ddraw windowing, x2 key, window procedure */
#ifdef CEFIX

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <float.h>
#include "macport.h"
#include "burger.h"
#include "player.h"
#include "cefix.h"

#define kIniFileName          "ddraw.ini"
#define kDefaultX2Hotkey      "0x14"             /* VK_CAPITAL */
#define kVideoDepth           15
#define kWMToggleFullscreen   (0x8000 + 117)     /* WM_APP + 117, cnc-ddraw */
#define kCncSetFullscreen     1
#define kCncSetWindowed       2
#define kHTClient             1
#define kRegOptionNonVolatile 0
#define kKeyWrite             0x20006
#define kRegSZ                1
#define kSHCNEAssocChanged    0x08000000
#define kSHCNFIDList          0
#define kWineOverride         "native, builtin"
#define kGameIconGroup        202
#define kNplayIconGroup       203                /* CE's .nplay icon, linked by -CeRsrcExe */
#define kRTGroupIcon          ((const char *)14) /* RT_GROUP_ICON */

__declspec(dllimport) UINT __stdcall GetPrivateProfileIntA(LPCSTR app, LPCSTR key, int def, LPCSTR file);
__declspec(dllimport) DWORD __stdcall GetPrivateProfileStringA(LPCSTR app, LPCSTR key, LPCSTR def,
    LPSTR out, DWORD size, LPCSTR file);
__declspec(dllimport) void __stdcall SHChangeNotify(LONG eventId, UINT flags,
    const void *item1, const void *item2);

extern int __argc;                              /* MSL runtime */

char ceIniPath[kCEMaxPath];
int ceX2Hotkey;
unsigned char ceRunInAWindow;

static void SetRegValue(const char *key, const char *value)
{
    HKEY hkey;

    if (RegCreateKeyExA(HKEY_CURRENT_USER, key, 0, NULL, kRegOptionNonVolatile, kKeyWrite,
                        NULL, &hkey, NULL) != 0)
        return;
    RegSetValueExA(hkey, NULL, 0, kRegSZ, (const unsigned char *)value, strlen(value) + 1);
    RegCloseKey(hkey);
}

/* F06: Wine loads the ddraw.dll beside the exe once this entry stands in its registry,
   from the next start on; returns whether the entry is new */
static int AddWineDllOverride(const char *exePath)
{
    char key[kCEMaxPath + 64];
    const char *exeName;
    HKEY hkey;
    int added;

    if (GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") == NULL)
        return 0;
    exeName = strrchr(exePath, '\\');
    exeName = exeName != NULL ? exeName + 1 : exePath;
    sprintf(key, "SOFTWARE\\Wine\\AppDefaults\\%s\\DllOverrides", exeName);
    if (RegCreateKeyExA(HKEY_CURRENT_USER, key, 0, NULL, kRegOptionNonVolatile,
                        kKeyWrite | KEY_READ, NULL, &hkey, NULL) != 0)
        return 0;
    added = 0;
    if (RegQueryValueExA(hkey, "ddraw", NULL, NULL, NULL, NULL) != 0
        && RegSetValueExA(hkey, "ddraw", 0, kRegSZ, (const unsigned char *)kWineOverride,
                          sizeof(kWineOverride)) == 0
        && RegQueryValueExA(hkey, "ddraw", NULL, NULL, NULL, NULL) == 0)
        added = 1;
    RegCloseKey(hkey);
    return added;
}

/* F06, F07: the first thing WinMain does. It finds ddraw.ini, registers the game's place and the .nplay files, and
   makes the folder in the first argument the current one. Nonzero: a second copy of the game has been
   started, and this one ends. */
int CE_Startup(char *cmdLine, int cmdShow)
{
    char exePath[kCEMaxPath];
    char command[kCEMaxPath + 16];
    char *slash;
    char *filePart;
    int icon;

    /* loaded here, cnc-ddraw sets the DPI awareness before the window exists, and it stays loaded when the
       game lets go of ddraw.dll */
    LoadLibraryA("ddraw.dll");
    /* CE bug: the game calculates with 64 bits of precision, 1.0.10 with 53: some results round differently */
    _controlfp(_PC_64, _MCW_PC);
    GetModuleFileNameA(NULL, exePath, sizeof(exePath));
    if (AddWineDllOverride(exePath)) {
        ShellExecuteA(NULL, "open", exePath, cmdLine, NULL, cmdShow);
        return 1;
    }

    strcpy(ceIniPath, exePath);
    slash = strrchr(ceIniPath, '\\');
    strcpy(slash != NULL ? slash + 1 : ceIniPath, kIniFileName);

    SetRegValue("Software\\Microsoft\\Windows\\CurrentVersion\\App Paths\\EV Nova.exe",
                exePath);
    SetRegValue("Software\\Classes\\.nplay", "EVNova.Play.1");
    SetRegValue("Software\\Classes\\EVNova.Play.1", "Play EV Nova");
    sprintf(command, "\"%s\" \"%%1\"", exePath);
    SetRegValue("Software\\Classes\\EVNova.Play.1\\shell\\open\\command", command);
    icon = FindResourceA(NULL, (const char *)kNplayIconGroup, kRTGroupIcon) != NULL
               ? kNplayIconGroup : kGameIconGroup;
    sprintf(command, "\"%s\",-%d", exePath, icon);
    SetRegValue("Software\\Classes\\EVNova.Play.1\\DefaultIcon", command);
    SHChangeNotify(kSHCNEAssocChanged, kSHCNFIDList, NULL, NULL);

    /* a folder, or a .nplay file: then the folder it is in */
    if (__argc > 1 && SetCurrentDirectoryA(__argv[1]) == 0
        && (int32_t)GetFullPathNameA(__argv[1], kCEMaxPath, command, &filePart) > 0) {
        /* CE bug: filePart is NULL when the path ends in a backslash (a folder that does not
           exist) and not set when the path is too long */
        *filePart = '\0';
        SetCurrentDirectoryA(command);
    }
    return 0;
}

/* F20: the key for double speed, key_x2mode in ddraw.ini */
void CE_ReadX2Hotkey(void)
{
    char buf[8];

    GetPrivateProfileStringA(kCEIniSection, "key_x2mode", kDefaultX2Hotkey, buf, sizeof(buf),
                             ceIniPath);
    ceX2Hotkey = strtol(buf, NULL, 0);
}

double CE_IniDouble(const char *key, const char *def)
{
    char buf[8];

    GetPrivateProfileStringA(kCEIniSection, key, def, buf, sizeof(buf), ceIniPath);
    return atof(buf);
}

/* F03: the screen has the size of game_width and game_height in ddraw.ini, else the desktop's */
void CE_InitializeMonitor(void)
{
    int32_t width;
    int32_t height;

    width = GetPrivateProfileIntA(kCEIniSection, "game_width", 0, ceIniPath);
    height = GetPrivateProfileIntA(kCEIniSection, "game_height", 0, ceIniPath);
    if (width == 0)
        width = GetSystemMetrics(SM_CXSCREEN);
    if (height == 0)
        height = GetSystemMetrics(SM_CYSCREEN);
    /* cnc-ddraw decides the real mode */
    SetDisplayToSize(width, height, kVideoDepth, SETDISPLAYFULLSCREEN | SETDISPLAYOFFSCREEN);
}

/* F04: "Run in a window" shows cnc-ddraw's state, asked by DDIsWindowed; under any
   other ddraw.dll the game's own setting */
unsigned char CE_IsWindowed(void)
{
    HMODULE ddraw;
    int32_t (__stdcall *isWindowed)(void);

    isWindowed = NULL;
    ddraw = GetModuleHandleA("ddraw.dll");
    if (ddraw != NULL)
        isWindowed = (int32_t (__stdcall *)(void))GetProcAddress(ddraw, "DDIsWindowed");
    if (isWindowed == NULL)
        return settings.windowedPending;
    return isWindowed() != 0;
}

/* F04: tells cnc-ddraw to change over */
void CE_ToggleFullscreen(void)
{
    PostMessageA((HWND)Win95MainWindow, kWMToggleFullscreen,
                 ceRunInAWindow ? kCncSetWindowed : kCncSetFullscreen, 0);
}

/* F05: over the game's window the mouse pointer is the game's again, after a resize too */
LRESULT __stdcall CE_WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_SETCURSOR && (lParam & 0xffff) == kHTClient)
        SetCursor(gIT_HandCursor != NULL ? gIT_HandCursor : LoadCursorA(NULL, MAKEINTRESOURCEA(IDC_ARROW)));
    return WinGameWndProc(hwnd, msg, wParam, lParam);
}

#endif
