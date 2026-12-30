/* the Windows program's entry */
#include <stdlib.h>
#include <stddef.h>
#include "burgerplat.h"
#include "win32.h"
#include "macport.h"
#include "gametypes.h"
#include "burger.h"
#include "game.h"
#include "player.h"
#include "render.h"
#include "sound.h"
#include "dialogs.h"

int32_t gRezOpenPending;
int32_t paintBlackFlag;
HHOOK gKeyboardHook;
int32_t gUseKeyboardHook;
OSVERSIONINFOA gOSVersionInfo;

#define kMinMemory 0x8000000    /* 128 MB */

#define kMainWindowStyle (WS_POPUP | WS_VISIBLE | WS_BORDER | WS_SYSMENU | WS_MINIMIZEBOX)

/* eats the two Windows keys */
// FUNCTION: EVNOVA 0x004d23f0
LRESULT __stdcall KeyboardHookProc(int code, WPARAM wParam, LPARAM lParam)
{
    int32_t *key;

    key = (int32_t *)lParam;
    if (code == HC_ACTION) {
        if (*key == VK_LWIN)
            return 1;
        if (*key == VK_RWIN)
            return 1;
    }
    return CallNextHookEx(gKeyboardHook, code, wParam, lParam);
}

// FUNCTION: EVNOVA 0x004d2440
LRESULT __stdcall WinGameWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    PAINTSTRUCT ps;
    RECT windowRect;
    RECT br;
    RECT lr;
    RECT maxRect;
    HDC dc;
    int32_t savedSuspend;
    MINMAXINFO *mmi;

    switch (msg) {
    case WM_ACTIVATEAPP:
        Win95ApplsActive = wParam;
        KeyboardFlush();
        if (Win95ApplsActive != 0 && gWind != NULL)
            gNeedUpdateFlag = 1;
        if (Win95ApplsActive != 0)
            RT3_Idle();
        if (Win95ApplsActive != 0)
            SwitchedIn(0);
        else
            SwitchedOut(0);
        break;
    case WM_GETMINMAXINFO:
        if (ScreenWidth == 0)
            break;
        maxRect.top = 0;
        maxRect.left = 0;
        maxRect.bottom = ScreenHeight;
        maxRect.right = ScreenWidth;
        AdjustWindowRectEx(&maxRect, GetWindowLongA((HWND)Win95MainWindow, GWL_STYLE),
                           GetMenu((HWND)Win95MainWindow) != NULL,
                           GetWindowLongA((HWND)Win95MainWindow, GWL_EXSTYLE));
        mmi = (MINMAXINFO *)lParam;
        mmi->ptMaxSize.x = ScreenWidth;
        mmi->ptMaxSize.y = ScreenHeight;
        mmi->ptMaxTrackSize.x = maxRect.right - maxRect.left;
        mmi->ptMaxTrackSize.y = maxRect.bottom - maxRect.top;
        mmi->ptMinTrackSize.x = mmi->ptMaxTrackSize.x;
        mmi->ptMinTrackSize.y = mmi->ptMaxTrackSize.y;
        return 0;
    case WM_MOVE:
    case WM_SIZE:
        if (IsIconic(hwnd) != 0)
            Win95ApplsActive = 0;
        if (Win95MainWindow != NULL) {
            GetWindowRect((HWND)Win95MainWindow, &windowRect);
            MoveWindow((HWND)Win95MainWindow, windowRect.left, windowRect.top,
                       windowRect.right - windowRect.left,
                       windowRect.bottom - windowRect.top, 1);
        }
        break;
    case WM_SETCURSOR:
        return 1;
    case WM_QUERYNEWPALETTE:
        PaletteSetPtr(0, 256, CurrentPalette);
        break;
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
        if ((unsigned char)wParam == VK_MENU)
            return 0;
        break;
    case WM_SYSCHAR:
        return 1;
    case WM_PAINT:
        dc = BeginPaint(hwnd, &ps);
        if (paintBlackFlag != 0) {
            GetWindowRect(hwnd, &br);
            FillRect(dc, &br, (HBRUSH)GetStockObject(BLACK_BRUSH));
            gNeedUpdateFlag = 1;
        } else if (gWind != NULL) {
            SWSetPortToWindow(gSpriteWorld);
            if (creatingPilotFile == 0) {
                savedSuspend = gDisableUpdatesMode;
                gDisableUpdatesMode = 1;
                if (gameInProgress != 0 && gameLoaded != 0) {
                    if (onPlanet != 0 || inBackground != 0) {
                        RedrawStatus(1);
                        RefreshSAT();
                        RedrawComm(1);
                    }
                } else {
                    if (loadPort.world != NULL)
                    {
                        CopyBits(GetGWCPixMap(&loadPort),
                                 GetPortBitMapForCopyBits(
                                     GetCWindowGrafPort(gWind)),
                                 GetCWindowPortRect(gWind),
                                 GetCWindowPortRect(gWind), srcCopy, NULL);
                    }
                    else {
                        GetWindowRect(hwnd, &lr);
                        FillRect(dc, &lr, (HBRUSH)GetStockObject(BLACK_BRUSH));
                    }
                }
                UpdateDialogWindow(1);
                gDisableUpdatesMode = savedSuspend;
                ScreenEndScene();
            }
            SWSetPortToWindow(gSpriteWorld);
        }
        EndPaint(hwnd, &ps);
        return 1;
    case WM_CHAR:
        return 1;
    case WM_CLOSE:
        if (gameLoaded != 0 && screenFaded == 0)
            gRequestQuit = 1;
        return 1;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    case WM_QUIT:
        exit(0);
    }
    HandleIntroMusic(0);
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// FUNCTION: EVNOVA 0x004d28b0
void ShutdownWinGame(void)
{
    int wasRunning;

    JoystickDestroy();
    KeyboardDestroy();
    MouseDestroy();
    KillSoundPlayer();
    DigitalMusicShutdown();
    if (VideoWidth != 0) {
        LockVideoPage();
        DrawARect16(0, 0, ScreenWidth, ScreenHeight, 0);
        UpdateAndPageFlip();
        ReleaseVideo();
    }
    if (gUseKeyboardHook != 0) {
        if (gKeyboardHook != NULL) {
            UnhookWindowsHookEx(gKeyboardHook);
            gKeyboardHook = NULL;
        }
    } else {
        SystemParametersInfoA(SPI_SCREENSAVERRUNNING, 0, &wasRunning, 0);
    }
}

// FUNCTION: EVNOVA 0x004d2950
void CreateGameWindow(HINSTANCE hInstance, int32_t nCmdShow)
{
    WNDCLASSA wc;
    int classAtom;
    int screenSaverWasRunning;

    FastMemSet(&wc, 0, sizeof(wc));
    wc.style = CS_OWNDC | CS_DBLCLKS;
    wc.lpfnWndProc = WinGameWndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "WinGameClass";
    classAtom = RegisterClassA(&wc);
    if (classAtom == 0)
        Fatal("Can't register my game class");
    Win95MainWindow = CreateWindowExA(WS_EX_APPWINDOW, "WinGameClass", "EV Nova",
                                  kMainWindowStyle, 0, 0, 640, 480,
                                  NULL, NULL, hInstance, NULL);
    if (Win95MainWindow == NULL)
        Fatal("Can't allocate my window");
    UpdateWindow((HWND)Win95MainWindow);
    SetFocus((HWND)Win95MainWindow);
    gOSVersionInfo.dwOSVersionInfoSize = sizeof(gOSVersionInfo);
    GetVersionExA(&gOSVersionInfo);
    if (gOSVersionInfo.dwPlatformId == VER_PLATFORM_WIN32_WINDOWS)
        gUseKeyboardHook = 0;
    else
        gUseKeyboardHook = 1;
    if (gUseKeyboardHook != 0) {
        if (gKeyboardHook == NULL)
            gKeyboardHook = SetWindowsHookExA(WH_KEYBOARD_LL, KeyboardHookProc, hInstance, 0);
    } else {
        SystemParametersInfoA(SPI_SCREENSAVERRUNNING, 1, &screenSaverWasRunning, 0);
    }

}

// FUNCTION: EVNOVA 0x004d2a80
extern "C" int __stdcall WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    MEMORYSTATUS ms;
    char buf[256];

    if (Win95Allow1Instance("Lock for EV Nova") == 0) {
        CreateGameWindow(hInstance, nCmdShow);
        ms.dwLength = sizeof(ms);
        GlobalMemoryStatus(&ms);
        MaxMemSize = ms.dwTotalPhys * 2 / 4; /* half */
        if (MaxMemSize < kMinMemory)
            MaxMemSize = kMinMemory;
        InitMemory();
        SetDefaultPrefixs();
        atexit(ShutdownWinGame);
        OSCursorReset();
        if (DoesFileExist("9:Nova Files:Nova Music.mp3") == 0) /* 9: the game's folder */
            OkAlertMessage("Nova Music.mp3 is missing",
                           "The file \"Nova Music.mp3\" is missing. Please make sure "
                           "that you've properly updated your copy of EV Nova for "
                           "Windows by copying this file into the \"Nova Files\" "
                           "folder.");
        InitializeQTML(2);
        gRezOpenPending = 1;
        EVOpenResourceFile("9:Nova.rez");
        /* none of the three texts is used */
        SetLastError(0);
        LoadStringA(hInstance, 950, buf, 256);
        GetLastError();
        LoadStringA(hInstance, 951, buf, 256);
        GetLastError();
        LoadStringA(hInstance, 952, buf, 256);
        GetLastError();
        InitFonts();
        InitEVNova();
        TerminateQTML();
    }
    return 0;
}
