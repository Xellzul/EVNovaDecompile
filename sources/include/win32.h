/* the Win32 imports the port and the runtime call, as the Platform SDK declares them under STRICT: <windows.h> itself
   takes names that the Mac's types and BurgerLib's have */
#ifndef WIN32_H
#define WIN32_H
#include "int32.h"

#ifdef __cplusplus
extern "C" {
#endif

/* windef.h */
typedef int            BOOL;
typedef unsigned char  BYTE;
typedef unsigned short WORD;
typedef unsigned int   UINT;
typedef long           LONG;
typedef unsigned long  DWORD;
typedef unsigned int   UINT_PTR;
typedef unsigned long  DWORD_PTR;
typedef unsigned long  SIZE_T;
typedef char           *LPSTR;
typedef const char     *LPCSTR;
typedef const unsigned short *LPCWSTR;
typedef UINT_PTR       WPARAM;
typedef long           LPARAM;
typedef long           LRESULT;
typedef WORD           ATOM;
typedef DWORD          COLORREF;

/* a handle to anything, and those with a type of their own */
#define DECLARE_HANDLE(name) typedef struct name##__ *name
typedef void   *HANDLE;
typedef HANDLE HGLOBAL;
typedef void   *HGDIOBJ;
DECLARE_HANDLE(HBITMAP);
DECLARE_HANDLE(HBRUSH);
DECLARE_HANDLE(HDC);
DECLARE_HANDLE(HFONT);
DECLARE_HANDLE(HGLRC);
DECLARE_HANDLE(HHOOK);
DECLARE_HANDLE(HICON);
DECLARE_HANDLE(HINSTANCE);
DECLARE_HANDLE(HKEY);
DECLARE_HANDLE(HMENU);
DECLARE_HANDLE(HPALETTE);
DECLARE_HANDLE(HPEN);
DECLARE_HANDLE(HRGN);
DECLARE_HANDLE(HRSRC);
DECLARE_HANDLE(HWAVEOUT);
DECLARE_HANDLE(HWND);
typedef HINSTANCE HMODULE;
typedef HICON     HCURSOR;

typedef int (__stdcall *FARPROC)();
typedef LRESULT (__stdcall *WNDPROC)(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
typedef int (__stdcall *DLGPROC)(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
typedef LRESULT (__stdcall *HOOKPROC)(int code, WPARAM wParam, LPARAM lParam);
typedef void (__stdcall *TIMERPROC)(HWND hwnd, UINT msg, UINT_PTR id, DWORD time);
typedef BOOL (__stdcall *WNDENUMPROC)(HWND hwnd, LPARAM lParam);

/* burgerplat.h's */
struct BITMAPINFO;
struct PRINTDLG;
struct RGBQUAD;

/* the halves of a message's parameter */
#define LOWORD(l) ((unsigned short)((uint32_t)(l) & 0xffff))
#define HIWORD(l) ((unsigned short)((uint32_t)(l) >> 16))
#define LOBYTE(w) ((unsigned char)((uint32_t)(w) & 0xff))

/* user32 window messages */
#define WM_CREATE            0x0001
#define WM_DESTROY           0x0002
#define WM_MOVE              0x0003
#define WM_SIZE              0x0005
#define WM_ACTIVATE          0x0006
#define WM_SETFOCUS          0x0007
#define WM_KILLFOCUS         0x0008
#define WM_GETTEXTLENGTH     0x000e
#define WM_PAINT             0x000f
#define WM_CLOSE             0x0010
#define WM_QUIT              0x0012
#define WM_ERASEBKGND        0x0014
#define WM_ENDSESSION        0x0016
#define WM_ACTIVATEAPP       0x001c
#define WM_SETCURSOR         0x0020
#define WM_GETMINMAXINFO     0x0024
#define WM_SETFONT           0x0030
#define WM_KEYDOWN           0x0100
#define WM_KEYUP             0x0101
#define WM_CHAR              0x0102
#define WM_DEADCHAR          0x0103
#define WM_SYSKEYDOWN        0x0104
#define WM_SYSKEYUP          0x0105
#define WM_SYSCHAR           0x0106
#define WM_SYSDEADCHAR       0x0107
#define WM_INITDIALOG        0x0110
#define WM_COMMAND           0x0111
#define BN_CLICKED           0
#define CBN_SELCHANGE        1
#define EN_SETFOCUS          0x0100
#define EN_KILLFOCUS         0x0200
#define EN_CHANGE            0x0300
#define WM_SYSCOMMAND        0x0112
#define WM_TIMER             0x0113
#define WM_CTLCOLORMSGBOX    0x0132
#define WM_CTLCOLOREDIT      0x0133
#define WM_CTLCOLORLISTBOX   0x0134
#define WM_CTLCOLORBTN       0x0135
#define WM_CTLCOLORDLG       0x0136
#define WM_CTLCOLORSCROLLBAR 0x0137
#define WM_CTLCOLORSTATIC    0x0138
#define WM_MOUSEMOVE         0x0200
#define WM_LBUTTONDOWN       0x0201
#define WM_LBUTTONUP         0x0202
#define WM_LBUTTONDBLCLK     0x0203
#define WM_RBUTTONDOWN       0x0204
#define WM_RBUTTONUP         0x0205
#define WM_RBUTTONDBLCLK     0x0206
#define WM_MBUTTONDOWN       0x0207
#define WM_MBUTTONUP         0x0208
#define WM_MBUTTONDBLCLK     0x0209
#define WM_MOUSEWHEEL        0x020a
#define WM_PRINT             0x0317
#define WM_QUERYNEWPALETTE   0x030f
#define WM_USER              0x0400
#define EM_SETSEL            0x00b1
#define EM_GETLINECOUNT      0x00ba
#define EM_LINEINDEX         0x00bb
#define EM_REPLACESEL        0x00c2
#define EM_SETREADONLY       0x00cf
#define EM_POSFROMCHAR       0x00d6
#define EM_CHARFROMPOS       0x00d7
#define BM_GETCHECK          0x00f0
#define BM_SETCHECK          0x00f1
#define BM_SETSTATE          0x00f3
#define CB_ADDSTRING         0x0143
#define CB_GETCOUNT          0x0146
#define CB_GETCURSEL         0x0147
#define CB_SELECTSTRING      0x014d
#define CB_SETCURSEL         0x014e
#define CB_ERR               (-1)
#define DM_REPOSITION        0x0402
#define PRF_CHECKVISIBLE     0x00000001
#define PRF_CLIENT           0x00000004
#define PRF_ERASEBKGND       0x00000008

#define MAKEINTRESOURCEA(id) ((LPCSTR)(DWORD)(WORD)(id))

/* user32 window styles, virtual keys and other constants */
#define WS_POPUP            0x80000000UL
#define WS_CHILD            0x40000000UL
#define WS_VISIBLE          0x10000000UL
#define WS_CAPTION          0x00c00000UL
#define WS_THICKFRAME       0x00040000UL
#define WS_BORDER           0x00800000UL
#define WS_SYSMENU          0x00080000UL
#define WS_MINIMIZEBOX      0x00020000UL
#define WS_TABSTOP          0x00010000UL
#define WS_EX_TRANSPARENT   0x00000020
#define WS_EX_APPWINDOW     0x00040000
#define ES_CENTER           0x0001
#define ES_RIGHT            0x0002
#define ES_MULTILINE        0x0004
#define ES_AUTOVSCROLL      0x0040
#define ES_AUTOHSCROLL      0x0080
#define BS_DEFPUSHBUTTON    0x0001
#define BS_CHECKBOX         0x0002
#define BS_RADIOBUTTON      0x0004
#define BST_CHECKED         1
#define CBS_DROPDOWNLIST    0x0003
#define CS_DBLCLKS          0x0008
#define CS_OWNDC            0x0020
#define CS_NOCLOSE          0x0200
#define DS_MODALFRAME       0x0080
#define DS_CENTER           0x0800
#define SW_HIDE             0
#define SW_SHOWNORMAL       1
#define SW_SHOW             5
#define SC_CLOSE            0xf060
#define WA_ACTIVE           1
#define WA_CLICKACTIVE      2
#define MB_OK               0
#define GWL_HINSTANCE       (-6)
#define GWL_STYLE           (-16)
#define GWL_EXSTYLE         (-20)
#define HWND_NOTOPMOST      ((HWND)-2)
#define SWP_NOSIZE          0x0001
#define SWP_NOMOVE          0x0002
#define SWP_NOZORDER        0x0004
#define SWP_NOACTIVATE      0x0010
#define SPI_GETWORKAREA     0x0030
#define SPI_SCREENSAVERRUNNING 0x0061
#define WH_KEYBOARD_LL      13
#define HC_ACTION           0
#define DT_WORDBREAK        0x0010
#define DT_SINGLELINE       0x0020
#define DT_NOCLIP           0x0100
#define DT_CALCRECT         0x0400
#define DT_NOPREFIX         0x0800
#define SM_CXSCREEN         0
#define SM_CYSCREEN         1
#define SM_CYVTHUMB         9
#define SM_CXHTHUMB         10
#define SM_MOUSEPRESENT     19
#define SM_SWAPBUTTON       23
#define COLOR_WINDOW        5
#define COLOR_HIGHLIGHT     13
#define COLOR_HIGHLIGHTTEXT 14
#define PM_NOREMOVE         0
#define PM_REMOVE           1
#define PM_NOYIELD          2
#define HTCLIENT            1
#define IDC_ARROW           32512    /* numbers: MAKEINTRESOURCEA makes the name */
#define IDC_WAIT            32514
#define IDC_HAND            32649
#define VK_LBUTTON          0x01
#define VK_RBUTTON          0x02
#define VK_CANCEL           0x03
#define VK_MBUTTON          0x04
#define VK_TAB              0x09
#define VK_RETURN           0x0d
#define VK_SHIFT            0x10
#define VK_CONTROL          0x11
#define VK_MENU             0x12
#define VK_PAUSE            0x13
#define VK_CAPITAL          0x14
#define VK_ESCAPE           0x1b
#define VK_PRIOR            0x21
#define VK_NEXT             0x22
#define VK_END              0x23
#define VK_HOME             0x24
#define VK_LEFT             0x25
#define VK_UP               0x26
#define VK_RIGHT            0x27
#define VK_DOWN             0x28
#define VK_PRINT            0x2a
#define VK_INSERT           0x2d
#define VK_DELETE           0x2e
#define VK_LWIN             0x5b
#define VK_RWIN             0x5c
#define VK_F1               0x70
#define VK_F2               0x71
#define VK_F3               0x72
#define VK_F4               0x73
#define VK_F5               0x74
#define VK_F6               0x75
#define VK_F7               0x76
#define VK_F8               0x77
#define VK_F9               0x78
#define VK_F10              0x79
#define VK_F11              0x7a
#define VK_F12              0x7b
#define VK_NUMLOCK          0x90
#define VK_SCROLL           0x91

/* gdi32 */
#define CLR_INVALID         0xffffffffUL
#define BLACK_BRUSH         4
#define WHITE_BRUSH         0
#define GRAY_BRUSH          2
#define BLACK_PEN           7
#define OEM_FIXED_FONT      10
#define ANSI_FIXED_FONT     11
#define ANSI_VAR_FONT       12
#define SYSTEM_FONT         13
#define DEVICE_DEFAULT_FONT 14
#define SYSTEM_FIXED_FONT   16
#define OBJ_BRUSH           2
#define OBJ_MEMDC           10
#define RGN_AND             1
#define RGN_OR              2
#define RGN_COPY            5
#define NULLREGION          1
#define TRANSPARENT         1        /* the two background modes */
#define OPAQUE              2
#define MM_TEXT             1
#define R2_COPYPEN          13
#define TA_UPDATECP         1
#define TA_RIGHT            2
#define TA_CENTER           6
#define TA_BASELINE         24
#define GDI_ERROR           0xffffffffU
#define PS_SOLID            0
#define PS_GEOMETRIC        0x00010000
#define BI_RGB              0
#define BI_BITFIELDS        3
#define DIB_RGB_COLORS      0
#define BITSPIXEL           12
#define HORZSIZE            4        /* millimetres */
#define VERTSIZE            6
#define HORZRES             8
#define VERTRES             10
#define LOGPIXELSX          88
#define LOGPIXELSY          90
#define FW_NORMAL           400
#define FW_BOLD             700
#define FIXED_PITCH         1
#define OUT_TT_PRECIS       5
#define SRCCOPY             0x00cc0020UL
#define SRCAND              0x008800c6UL
#define SRCPAINT            0x00ee0086UL
#define ROP_DSNA            0x00220326UL /* dest AND ~source */

/* kernel32 files */
#define MAX_PATH                 260
#define CO_E_NOTINITIALIZED      0x800401f0UL    /* CoInitialize is missing */
#define GENERIC_READ             0x80000000UL
#define OPEN_EXISTING            3
#define HEAP_ZERO_MEMORY         0x00000008
#define FILE_ATTRIBUTE_NORMAL    0x00000080
#define FILE_BEGIN               0
#define INVALID_HANDLE_VALUE     ((HANDLE)-1)
#define INVALID_SET_FILE_POINTER ((uint32_t)-1)
#define FILE_CURRENT             1
#define GENERIC_WRITE            0x40000000UL
#define FILE_SHARE_READ          0x00000001
#define CREATE_NEW               1
#define FILE_ATTRIBUTE_READONLY  0x0001
#define FILE_ATTRIBUTE_HIDDEN    0x0002
#define FILE_ATTRIBUTE_SYSTEM    0x0004
#define FILE_ATTRIBUTE_DIRECTORY 0x0010
#define FILE_ATTRIBUTE_OFFLINE   0x1000
#define SEM_FAILCRITICALERRORS   0x0001
#define SEM_NOOPENFILEERRORBOX   0x8000
#define PAGE_READONLY            0x02
#define GMEM_NOT_BANKED          0x1000
#define VER_PLATFORM_WIN32_WINDOWS 1

/* kernel32: GetDriveTypeA's answers */
#define DRIVE_UNKNOWN            0
#define DRIVE_NO_ROOT_DIR        1
#define DRIVE_REMOVABLE          2
#define DRIVE_FIXED              3
#define DRIVE_REMOTE             4
#define DRIVE_CDROM              5
#define DRIVE_RAMDISK            6

/* kernel32 error codes (winerror.h) */
#define ERROR_SUCCESS                   0
#define ERROR_FILE_NOT_FOUND            2
#define ERROR_PATH_NOT_FOUND            3
#define ERROR_TOO_MANY_OPEN_FILES       4
#define ERROR_ACCESS_DENIED             5
#define ERROR_INVALID_HANDLE            6
#define ERROR_NOT_ENOUGH_MEMORY         8
#define ERROR_INVALID_ACCESS            12
#define ERROR_OUTOFMEMORY               14
#define ERROR_INVALID_DRIVE             15
#define ERROR_CURRENT_DIRECTORY         16
#define ERROR_NO_MORE_FILES             18
#define ERROR_WRITE_PROTECT             19
#define ERROR_BAD_UNIT                  20
#define ERROR_SEEK                      25
#define ERROR_SECTOR_NOT_FOUND          27
#define ERROR_SHARING_VIOLATION         32
#define ERROR_LOCK_VIOLATION            33
#define ERROR_HANDLE_EOF                38
#define ERROR_HANDLE_DISK_FULL          39
#define ERROR_REM_NOT_LIST              51
#define ERROR_DUP_NAME                  52
#define ERROR_BAD_NETPATH               53
#define ERROR_DEV_NOT_EXIST             55
#define ERROR_FILE_EXISTS               80
#define ERROR_CANNOT_MAKE               82
#define ERROR_OUT_OF_STRUCTURES         84
#define ERROR_DISK_CHANGE               107
#define ERROR_DRIVE_LOCKED              108
#define ERROR_OPEN_FAILED               110
#define ERROR_DISK_FULL                 112
#define ERROR_NO_MORE_SEARCH_HANDLES    113
#define ERROR_INVALID_NAME              123
#define ERROR_NO_VOLUME_LABEL           125
#define ERROR_NEGATIVE_SEEK             131
#define ERROR_SEEK_ON_DEVICE            132
#define ERROR_DIR_NOT_ROOT              144
#define ERROR_DIR_NOT_EMPTY             145
#define ERROR_PATH_BUSY                 148
#define ERROR_BAD_PATHNAME              161
#define ERROR_BUSY                      170
#define ERROR_ALREADY_EXISTS            183
#define ERROR_FILE_INVALID              1006
#define ERROR_TOO_MANY_DESCRIPTORS      1158
#define ERROR_NO_VOLUME_ID              1173
#define ERROR_CANCELLED                 1223
#define ERROR_CONNECTION_REFUSED        1225

/* shell32 special folders, advapi32 tokens */
#define CSIDL_PERSONAL          0x0005
#define CSIDL_APPDATA           0x001a
#define CSIDL_INTERNET_CACHE    0x0020
#define CSIDL_COMMON_APPDATA    0x0023
#define CSIDL_FLAG_CREATE       0x8000
#define TOKEN_QUERY             0x0008

/* kernel32 threads and waits, wsock32 */
#define CREATE_SUSPENDED              0x00000004
#define THREAD_PRIORITY_ABOVE_NORMAL  1
#define THREAD_PRIORITY_HIGHEST       2
#define THREAD_PRIORITY_TIME_CRITICAL 15
#define INFINITE                      0xffffffff
#define WAIT_FAILED                   0xffffffffUL
#define WAIT_OBJECT_0                 0
#define WAIT_ABANDONED                0x80
#define WAIT_TIMEOUT                  0x102
#define TLS_OUT_OF_INDEXES            0xffffffffUL
#define WAVE_MAPPER                   ((unsigned int)-1)
#define MK_LBUTTON                    0x0001
#define MK_RBUTTON                    0x0002
#define MK_SHIFT                      0x0004
#define MK_CONTROL                    0x0008
#define MK_MBUTTON                    0x0010
#define CWP_SKIPINVISIBLE             0x0001
#define CWP_SKIPTRANSPARENT           0x0004

#define SOL_SOCKET                    0xffff
#define SO_REUSEADDR                  0x0004
#define SO_LINGER                     0x0080
#define INVALID_SOCKET                (-1)
#define SOCKET_ERROR                  (-1)
#define AF_INET                       2
#define AF_APPLETALK                  16
#define SOCK_STREAM                   1
#define SOCK_DGRAM                    2
#define IPPROTO_IP                    0
#define IP_TTL                        7      /* winsock.h's; 4 in ws2tcpip.h */
#define IPPROTO_TCP                   6
#define IPPROTO_UDP                   17
#define DDPPROTO_NBP                  16002
#define SD_SEND                       1
#define SD_BOTH                       2
#define SIO_GET_INTERFACE_LIST        0x4004747f
#define SIO_UDP_CONNRESET             0x9800000c
#define IFF_UP                        1
#define IFF_LOOPBACK                  4
#define WSAEINTR                      10004
#define WSAEINVAL                     10022
#define WSAENOTSOCK                   10038
#define WSAECONNABORTED               10053
#define WSAECONNRESET                 10054
#define WSAECONNREFUSED               10061

typedef struct CRITICAL_SECTION {
    void     *DebugInfo;
    int32_t  LockCount;
    int32_t  RecursionCount;
    HANDLE   OwningThread;
    HANDLE   LockSemaphore;
    uint32_t SpinCount;
} CRITICAL_SECTION;

/* a console's signals, exception filters */
#define CTRL_C_EVENT                  0
#define CTRL_BREAK_EVENT              1
#define CTRL_CLOSE_EVENT              2
#define CTRL_LOGOFF_EVENT             5
#define CTRL_SHUTDOWN_EVENT           6
#define STATUS_CONTROL_C_EXIT         0xc000013a
typedef struct EXCEPTION_RECORD {
    uint32_t ExceptionCode;
    uint32_t ExceptionFlags;
    struct EXCEPTION_RECORD *ExceptionRecord;
    void *ExceptionAddress;
    uint32_t NumberParameters;
    uint32_t ExceptionInformation[15];
} EXCEPTION_RECORD;
#define EXCEPTION_EXECUTE_HANDLER     1
#define EXCEPTION_CONTINUE_EXECUTION  (-1)

/* Win32's RECT, of longs; the Mac's Rect has shorts */
typedef struct RECT {
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
} RECT;


typedef struct RGNDATAHEADER {
    uint32_t dwSize;
    uint32_t iType;
    uint32_t nCount;
    uint32_t nRgnSize;
    RECT rcBound;
} RGNDATAHEADER;

typedef struct RGNDATA {
    RGNDATAHEADER rdh;
    char Buffer[1];
} RGNDATA;

/* Win32's WNDCLASSA */
typedef struct WNDCLASSA {
    UINT      style;
    WNDPROC   lpfnWndProc;
    int       cbClsExtra;
    int       cbWndExtra;
    HINSTANCE hInstance;
    HICON     hIcon;
    HCURSOR   hCursor;
    HBRUSH    hbrBackground;
    LPCSTR    lpszMenuName;
    LPCSTR    lpszClassName;
} WNDCLASSA;

typedef UINT_PTR (__stdcall *LPOFNHOOKPROC)(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
typedef struct OPENFILENAMEA {
    uint32_t lStructSize;
    HWND hwndOwner;
    HINSTANCE hInstance;
    const char *lpstrFilter;
    char *lpstrCustomFilter;
    uint32_t nMaxCustFilter;
    uint32_t nFilterIndex;
    char *lpstrFile;
    uint32_t nMaxFile;
    char *lpstrFileTitle;
    uint32_t nMaxFileTitle;
    const char *lpstrInitialDir;
    const char *lpstrTitle;
    uint32_t Flags;
    unsigned short nFileOffset;
    unsigned short nFileExtension;
    const char *lpstrDefExt;
    LPARAM lCustData;
    LPOFNHOOKPROC lpfnHook;
    const char *lpTemplateName;
} OPENFILENAMEA;

#define OFN_OVERWRITEPROMPT  0x0002
#define OFN_HIDEREADONLY     0x0004
#define OFN_PATHMUSTEXIST    0x0800
#define OFN_FILEMUSTEXIST    0x1000
#define OFN_NOREADONLYRETURN 0x8000

typedef struct OSVERSIONINFOA {
    uint32_t dwOSVersionInfoSize;
    uint32_t dwMajorVersion;
    uint32_t dwMinorVersion;
    uint32_t dwBuildNumber;
    uint32_t dwPlatformId;
    char szCSDVersion[128];
} OSVERSIONINFOA;

typedef struct PAINTSTRUCT {
    HDC hdc;
    BOOL fErase;
    RECT rcPaint;
    BOOL fRestore;
    BOOL fIncUpdate;
    char rgbReserved[32];
} PAINTSTRUCT;

typedef struct MEMORYSTATUS {
    uint32_t dwLength;
    uint32_t dwMemoryLoad;
    uint32_t dwTotalPhys;
    uint32_t dwAvailPhys;
    uint32_t dwTotalPageFile;
    uint32_t dwAvailPageFile;
    uint32_t dwTotalVirtual;
    uint32_t dwAvailVirtual;
} MEMORYSTATUS;

/* gdi32 / user32 -- the port's drawing and window calls */
typedef struct PALETTEENTRY {
    BYTE peRed;
    BYTE peGreen;
    BYTE peBlue;
    BYTE peFlags;
} PALETTEENTRY;

typedef struct LOGPALETTE {
    WORD palVersion;
    WORD palNumEntries;
    PALETTEENTRY palPalEntry[1];
} LOGPALETTE;

struct XFORM;
__declspec(dllimport) HDC __stdcall GetDC(HWND hwnd);
__declspec(dllimport) int __stdcall ReleaseDC(HWND hwnd, HDC hdc);
__declspec(dllimport) BOOL __stdcall DeleteObject(HGDIOBJ obj);
__declspec(dllimport) BOOL __stdcall UpdateWindow(HWND hwnd);
__declspec(dllimport) BOOL __stdcall MoveWindow(HWND hwnd, int x, int y, int w, int h, BOOL repaint);
__declspec(dllimport) HWND __stdcall SetFocus(HWND hwnd);
__declspec(dllimport) BOOL __stdcall SetForegroundWindow(HWND hWnd);
__declspec(dllimport) ATOM __stdcall RegisterClassA(const WNDCLASSA *wc);
__declspec(dllimport) BOOL __stdcall GetWindowRect(HWND hwnd, RECT *r);
__declspec(dllimport) HMENU __stdcall GetMenu(HWND hwnd);
__declspec(dllimport) HGDIOBJ __stdcall GetStockObject(int which);
__declspec(dllimport) HGDIOBJ __stdcall SelectObject(HDC hdc, HGDIOBJ hobj);
__declspec(dllimport) HDC __stdcall CreateCompatibleDC(HDC hdc);
__declspec(dllimport) BOOL __stdcall DeleteDC(HDC hdc);
__declspec(dllimport) HPALETTE __stdcall SelectPalette(HDC hdc, HPALETTE hpal, BOOL background);
__declspec(dllimport) UINT __stdcall RealizePalette(HDC hdc);
__declspec(dllimport) BOOL __stdcall GetDeviceGammaRamp(HDC hdc, void *ramp);
__declspec(dllimport) BOOL __stdcall SetDeviceGammaRamp(HDC hdc, void *ramp);
__declspec(dllimport) UINT __stdcall SetPaletteEntries(HPALETTE hpal, UINT start, UINT count,
    const PALETTEENTRY *entries);
__declspec(dllimport) UINT __stdcall SetDIBColorTable(HDC hdc, UINT start, UINT count, const struct RGBQUAD *colors);
__declspec(dllimport) BOOL __stdcall RestoreDC(HDC hdc, int saved);
/* gdi32, printing */
#define MM_ISOTROPIC        7
#define SP_ERROR            (-1)
struct DEVMODEA;
typedef BOOL (__stdcall *ABORTPROC)(HDC hdc, int err);
typedef struct DOCINFOA {
    int cbSize;
    const char *lpszDocName;
    const char *lpszOutput;
    const char *lpszDatatype;
    uint32_t fwType;
} DOCINFOA;
__declspec(dllimport) int __stdcall SetAbortProc(HDC hdc, ABORTPROC proc);
__declspec(dllimport) int __stdcall StartDocA(HDC hdc, const DOCINFOA *info);
__declspec(dllimport) int __stdcall StartPage(HDC hdc);
__declspec(dllimport) int __stdcall EndPage(HDC hdc);
__declspec(dllimport) HDC __stdcall ResetDCA(HDC hdc, const struct DEVMODEA *devMode);
__declspec(dllimport) int __stdcall AbortDoc(HDC hdc);
__declspec(dllimport) int __stdcall EndDoc(HDC hdc);
__declspec(dllimport) BOOL __stdcall GdiFlush(void);
__declspec(dllimport) int __stdcall GetDIBits(HDC hdc, HBITMAP bitmap, UINT start, UINT lines, void *bits,
    struct BITMAPINFO *info, UINT usage);
__declspec(dllimport) int __stdcall SetDIBits(HDC hdc, HBITMAP bitmap, UINT start, UINT lines, const void *bits,
    const struct BITMAPINFO *info, UINT usage);
__declspec(dllimport) void * __stdcall GlobalLock(HGLOBAL mem);
__declspec(dllimport) BOOL __stdcall GlobalUnlock(HGLOBAL mem);
__declspec(dllimport) HBITMAP __stdcall CreateCompatibleBitmap(HDC hdc, int w, int h);
__declspec(dllimport) int __stdcall SaveDC(HDC hdc);
__declspec(dllimport) BOOL __stdcall GetClientRect(HWND hwnd, RECT *r);
__declspec(dllimport) UINT __stdcall GetDIBColorTable(HDC hdc, UINT start, UINT count, struct RGBQUAD *colors);
__declspec(dllimport) int __stdcall GetClipRgn(HDC hdc, HRGN rgn);
__declspec(dllimport) int __stdcall GetRgnBox(HRGN rgn, RECT *r);
__declspec(dllimport) BOOL __stdcall SetRectRgn(HRGN rgn, int left, int top, int right, int bottom);
__declspec(dllimport) int __stdcall OffsetRgn(HRGN rgn, int dx, int dy);
__declspec(dllimport) DWORD __stdcall GetRegionData(HRGN rgn, DWORD size, RGNDATA *data);
__declspec(dllimport) HRGN __stdcall ExtCreateRegion(const struct XFORM *xform, DWORD size, const RGNDATA *data);
__declspec(dllimport) int __stdcall CombineRgn(HRGN dst, HRGN src1, HRGN src2, int mode);
__declspec(dllimport) BOOL __stdcall FillRgn(HDC hdc, HRGN rgn, HBRUSH brush);
__declspec(dllimport) HWND __stdcall CreateWindowExA(DWORD exStyle, LPCSTR className, LPCSTR windowName, DWORD style,
    int x, int y, int w, int h, HWND parent, HMENU menu, HINSTANCE instance, void *param);
__declspec(dllimport) LRESULT __stdcall DefWindowProcA(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
__declspec(dllimport) LONG __stdcall GetWindowLongA(HWND hwnd, int index);
__declspec(dllimport) BOOL __stdcall AdjustWindowRectEx(RECT *r, DWORD style, BOOL menu, DWORD exStyle);
__declspec(dllimport) BOOL __stdcall SystemParametersInfoA(UINT action, UINT param, void *pv, UINT flags);
__declspec(dllimport) HCURSOR __stdcall LoadCursorA(HINSTANCE inst, LPCSTR name);
__declspec(dllimport) int __stdcall ShowCursor(BOOL show);
typedef union LARGE_INTEGER {
    struct {
        uint32_t LowPart;
        int32_t HighPart;
    } u;
    long long QuadPart;
} LARGE_INTEGER;

__declspec(dllimport) BOOL __stdcall QueryPerformanceCounter(LARGE_INTEGER *count);
__declspec(dllimport) BOOL __stdcall QueryPerformanceFrequency(LARGE_INTEGER *freq);
__declspec(dllimport) HBITMAP __stdcall CreateDIBSection(HDC hdc, const struct BITMAPINFO *pbmi, UINT usage,
    void **ppvBits, HANDLE hSection, DWORD offset);

/* kernel32 -- the runtime's process, module and synchronisation calls */
struct OVERLAPPED;

typedef struct FILETIME {
    uint32_t dwLowDateTime;
    uint32_t dwHighDateTime;
} FILETIME;

typedef struct SECURITY_ATTRIBUTES {
    uint32_t nLength;
    void *lpSecurityDescriptor;
    BOOL bInheritHandle;
} SECURITY_ATTRIBUTES;

__declspec(dllimport) void __stdcall Sleep(DWORD ms);
__declspec(dllimport) DWORD __stdcall GetLastError(void);
__declspec(dllimport) DWORD __stdcall GetFileAttributesA(LPCSTR path);
__declspec(dllimport) DWORD __stdcall GetLogicalDrives(void);
__declspec(dllimport) UINT __stdcall SetErrorMode(UINT mode);
__declspec(dllimport) UINT __stdcall GetDriveTypeA(LPCSTR root);
__declspec(dllimport) BOOL __stdcall GetVolumeInformationA(LPCSTR root, char *name, DWORD nameSize, DWORD *serial,
    DWORD *maxComponent, DWORD *fsFlags, char *fsName, DWORD fsNameSize);
__declspec(dllimport) BOOL __stdcall CloseHandle(HANDLE h);
__declspec(dllimport) BOOL __stdcall FlushFileBuffers(HANDLE h);
__declspec(dllimport) BOOL __stdcall ReadFile(HANDLE h, void *buffer, DWORD count, DWORD *read,
    struct OVERLAPPED *overlapped);
__declspec(dllimport) BOOL __stdcall WriteFile(HANDLE h, const void *buffer, DWORD count, DWORD *written,
    struct OVERLAPPED *overlapped);
__declspec(dllimport) DWORD __stdcall SetFilePointer(HANDLE h, LONG distance, LONG *distanceHigh, DWORD method);
__declspec(dllimport) BOOL __stdcall SetEndOfFile(HANDLE h);
__declspec(dllimport) HANDLE __stdcall CreateFileA(LPCSTR path, DWORD access, DWORD share, SECURITY_ATTRIBUTES *sa,
    DWORD disposition, DWORD attributes, HANDLE tmpl);
__declspec(dllimport) DWORD __stdcall GetFileSize(HANDLE h, DWORD *high);
__declspec(dllimport) BOOL __stdcall GetFileTime(HANDLE h, FILETIME *create, FILETIME *access, FILETIME *write);
__declspec(dllimport) HRSRC __stdcall FindResourceA(HMODULE module, LPCSTR name, LPCSTR type);
__declspec(dllimport) DWORD __stdcall SizeofResource(HMODULE module, HRSRC res);
__declspec(dllimport) HGLOBAL __stdcall LoadResource(HMODULE module, HRSRC res);
__declspec(dllimport) void * __stdcall LockResource(HGLOBAL data);
__declspec(dllimport) BOOL __stdcall DeleteFileA(LPCSTR path);
__declspec(dllimport) BOOL __stdcall RemoveDirectoryA(LPCSTR path);
__declspec(dllimport) HMODULE __stdcall GetModuleHandleA(LPCSTR name);
__declspec(dllimport) DWORD __stdcall WaitForSingleObject(HANDLE h, DWORD ms);
__declspec(dllimport) BOOL __stdcall ReleaseMutex(HANDLE h);
__declspec(dllimport) HMODULE __stdcall LoadLibraryA(LPCSTR name);
__declspec(dllimport) FARPROC __stdcall GetProcAddress(HMODULE module, LPCSTR name);
__declspec(dllimport) HANDLE __stdcall CreateMutexA(SECURITY_ATTRIBUTES *sa, BOOL owned, LPCSTR name);
__declspec(dllimport) UINT __stdcall GetSystemDirectoryA(char *buf, UINT size);
__declspec(dllimport) DWORD __stdcall GetModuleFileNameA(HMODULE module, char *out, DWORD size);
__declspec(dllimport) DWORD __stdcall SearchPathA(LPCSTR path, LPCSTR file, LPCSTR ext, DWORD size, char *out, char **filePart);
__declspec(dllimport) char * __stdcall GetCommandLineA(void);
__declspec(dllimport) DWORD __stdcall GetTickCount(void);
__declspec(dllimport) DWORD __stdcall GetCurrentThreadId(void);
__declspec(dllimport) void __stdcall InitializeCriticalSection(CRITICAL_SECTION *section);
__declspec(dllimport) void __stdcall EnterCriticalSection(CRITICAL_SECTION *section);
__declspec(dllimport) void __stdcall LeaveCriticalSection(CRITICAL_SECTION *section);
__declspec(dllimport) void __stdcall DeleteCriticalSection(CRITICAL_SECTION *section);
__declspec(dllimport) void __stdcall OutputDebugStringA(LPCSTR text);
__declspec(dllimport) void __stdcall DebugBreak(void);

/* kernel32 threads and events */
typedef DWORD (__stdcall *LPTHREAD_START_ROUTINE)(void *param);
__declspec(dllimport) HANDLE __stdcall CreateThread(SECURITY_ATTRIBUTES *sa, SIZE_T stack,
    LPTHREAD_START_ROUTINE start, void *param, DWORD flags, DWORD *threadId);
__declspec(dllimport) BOOL __stdcall SetThreadPriority(HANDLE thread, int priority);
__declspec(dllimport) HANDLE __stdcall GetCurrentThread(void);
__declspec(dllimport) DWORD __stdcall GetVersion(void);
__declspec(dllimport) DWORD __stdcall SuspendThread(HANDLE thread);
__declspec(dllimport) DWORD __stdcall ResumeThread(HANDLE thread);
__declspec(dllimport) BOOL __stdcall TerminateThread(HANDLE thread, DWORD code);
__declspec(dllimport) HANDLE __stdcall CreateEventA(SECURITY_ATTRIBUTES *sa, BOOL manual, BOOL initial, LPCSTR name);
__declspec(dllimport) BOOL __stdcall SetEvent(HANDLE event);
__declspec(dllimport) BOOL __stdcall ResetEvent(HANDLE event);

/* kernel32 clock, files and pointer probes */
typedef struct SYSTEMTIME {
    unsigned short wYear;
    unsigned short wMonth;
    unsigned short wDayOfWeek;
    unsigned short wDay;
    unsigned short wHour;
    unsigned short wMinute;
    unsigned short wSecond;
    unsigned short wMilliseconds;
} SYSTEMTIME;

__declspec(dllimport) BOOL __stdcall FileTimeToSystemTime(const FILETIME *ft, SYSTEMTIME *st);
__declspec(dllimport) BOOL __stdcall FileTimeToLocalFileTime(const FILETIME *ft, FILETIME *localTime);

typedef struct WIN32_FIND_DATAA {
    uint32_t dwFileAttributes;
    FILETIME ftCreationTime;
    FILETIME ftLastAccessTime;
    FILETIME ftLastWriteTime;
    uint32_t nFileSizeHigh;
    uint32_t nFileSizeLow;
    uint32_t dwReserved0;
    uint32_t dwReserved1;
    char cFileName[MAX_PATH];
    char cAlternateFileName[14];
} WIN32_FIND_DATAA;

__declspec(dllimport) HANDLE __stdcall FindFirstFileA(LPCSTR pattern, WIN32_FIND_DATAA *data);
__declspec(dllimport) BOOL __stdcall FindNextFileA(HANDLE find, WIN32_FIND_DATAA *data);
__declspec(dllimport) BOOL __stdcall FindClose(HANDLE find);
__declspec(dllimport) void __stdcall GetSystemTime(SYSTEMTIME *st);
__declspec(dllimport) void __stdcall GetLocalTime(SYSTEMTIME *st);

typedef struct TIME_ZONE_INFORMATION {
    int32_t Bias; /* minutes, UTC less the local time */
    unsigned short StandardName[32];
    SYSTEMTIME StandardDate;
    int32_t StandardBias;
    unsigned short DaylightName[32];
    SYSTEMTIME DaylightDate;
    int32_t DaylightBias;
} TIME_ZONE_INFORMATION;

#define TIME_ZONE_ID_UNKNOWN  0
#define TIME_ZONE_ID_STANDARD 1
#define TIME_ZONE_ID_DAYLIGHT 2

__declspec(dllimport) DWORD __stdcall GetTimeZoneInformation(TIME_ZONE_INFORMATION *zone);
#define CP_ACP                0
__declspec(dllimport) int __stdcall WideCharToMultiByte(UINT codePage, DWORD flags, LPCWSTR wide, int length,
    char *text, int size, LPCSTR missing, BOOL *anyMissing);
__declspec(dllimport) UINT __stdcall GetWindowsDirectoryA(char *buf, UINT size);
__declspec(dllimport) BOOL __stdcall CreateDirectoryA(LPCSTR path, SECURITY_ATTRIBUTES *sa);
__declspec(dllimport) BOOL __stdcall IsBadReadPtr(const void *p, UINT_PTR size);
__declspec(dllimport) BOOL __stdcall IsBadWritePtr(void *p, UINT_PTR size);

/* kernel32 thread-local storage */
__declspec(dllimport) DWORD __stdcall TlsAlloc(void);
__declspec(dllimport) void * __stdcall TlsGetValue(DWORD index);
__declspec(dllimport) BOOL __stdcall TlsSetValue(DWORD index, void *value);
__declspec(dllimport) BOOL __stdcall TlsFree(DWORD index);

/* kernel32 heap, file mapping, paths, processes and the console */
typedef BOOL (__stdcall *PHANDLER_ROUTINE)(DWORD ctrlType);
__declspec(dllimport) HANDLE __stdcall GetProcessHeap(void);
__declspec(dllimport) void * __stdcall HeapAlloc(HANDLE heap, DWORD flags, SIZE_T bytes);
__declspec(dllimport) BOOL __stdcall HeapFree(HANDLE heap, DWORD flags, void *mem);
#if NOVA_VER <= 10006
__declspec(dllimport) SIZE_T __stdcall HeapSize(HANDLE heap, DWORD flags, const void *mem);
#endif
__declspec(dllimport) SIZE_T __stdcall GlobalSize(HGLOBAL mem);
__declspec(dllimport) BOOL __stdcall VirtualUnlock(void *address, SIZE_T size);
__declspec(dllimport) HGLOBAL __stdcall GlobalFree(HGLOBAL mem);
__declspec(dllimport) HGLOBAL __stdcall GlobalAlloc(UINT flags, SIZE_T bytes);
__declspec(dllimport) BOOL __stdcall VirtualLock(void *address, SIZE_T size);
__declspec(dllimport) HANDLE __stdcall CreateFileMappingA(HANDLE file, SECURITY_ATTRIBUTES *sa, DWORD protect,
    DWORD sizeHigh, DWORD sizeLow, LPCSTR name);
__declspec(dllimport) DWORD __stdcall GetFullPathNameA(LPCSTR name, DWORD bufLen, char *buf, char **filePart);
__declspec(dllimport) DWORD __stdcall GetCurrentDirectoryA(DWORD bufLen, char *buf);
__declspec(dllimport) BOOL __stdcall SetCurrentDirectoryA(LPCSTR path);
__declspec(dllimport) DWORD __stdcall GetTempPathA(DWORD bufLen, char *buf);
__declspec(dllimport) DWORD __stdcall SleepEx(DWORD ms, BOOL alertable);
__declspec(dllimport) BOOL __stdcall FreeLibrary(HMODULE module);
__declspec(dllimport) BOOL __stdcall SetConsoleCtrlHandler(PHANDLER_ROUTINE handler, BOOL add);
__declspec(dllimport) DWORD __stdcall GetConsoleTitleA(char *title, DWORD size);
__declspec(dllimport) BOOL __stdcall SetConsoleTitleA(LPCSTR title);

/* user32 */
__declspec(dllimport) short __stdcall GetKeyState(int nVirtKey);
#define KEY_TOGGLED(key) (GetKeyState(key) & 1)
__declspec(dllimport) HWND __stdcall GetFocus(void);
__declspec(dllimport) HWND __stdcall GetNextDlgTabItem(HWND dialog, HWND control, BOOL previous);
__declspec(dllimport) BOOL __stdcall IsIconic(HWND hwnd);
__declspec(dllimport) BOOL __stdcall UnhookWindowsHookEx(HHOOK hook);
__declspec(dllimport) void __stdcall PostQuitMessage(int code);
__declspec(dllimport) int __stdcall GetSystemMetrics(int index);
__declspec(dllimport) DWORD __stdcall GetSysColor(int index);

typedef struct POINT {
    int32_t x;
    int32_t y;
} POINT;

typedef struct SIZE {
    int32_t cx;
    int32_t cy;
} SIZE;

typedef struct MINMAXINFO {
    POINT ptReserved;
    POINT ptMaxSize;
    POINT ptMaxPosition;
    POINT ptMinTrackSize;
    POINT ptMaxTrackSize;
} MINMAXINFO;

__declspec(dllimport) BOOL __stdcall ClientToScreen(HWND hwnd, POINT *point);

__declspec(dllimport) HHOOK __stdcall SetWindowsHookExA(int idHook, HOOKPROC proc, HINSTANCE hmod, DWORD threadId);
__declspec(dllimport) LRESULT __stdcall CallNextHookEx(HHOOK hook, int code, WPARAM wParam, LPARAM lParam);
__declspec(dllimport) int __stdcall FillRect(HDC hdc, const RECT *r, HBRUSH brush);
__declspec(dllimport) int __stdcall DrawTextA(HDC hdc, LPCSTR text, int count, RECT *r, UINT format);
__declspec(dllimport) UINT __stdcall RegisterWindowMessageA(LPCSTR name);
__declspec(dllimport) HWND __stdcall GetDesktopWindow(void);
__declspec(dllimport) HWND __stdcall GetForegroundWindow(void);
__declspec(dllimport) HWND __stdcall GetActiveWindow(void);
__declspec(dllimport) BOOL __stdcall PostMessageA(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
__declspec(dllimport) BOOL __stdcall WaitMessage(void);
__declspec(dllimport) HWND __stdcall SetCapture(HWND hwnd);
__declspec(dllimport) BOOL __stdcall ReleaseCapture(void);

/* Win32's MSG, the record PeekMessageA fills. */
typedef struct MSG {
    HWND hwnd;
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
    DWORD time;
    POINT pt;
} MSG;
__declspec(dllimport) BOOL __stdcall TranslateMessage(const MSG *msg);
__declspec(dllimport) LRESULT __stdcall DispatchMessageA(const MSG *msg);
__declspec(dllimport) HWND __stdcall FindWindowA(LPCSTR className, LPCSTR windowName);
__declspec(dllimport) LONG __stdcall SetWindowLongA(HWND hwnd, int index, LONG value);
__declspec(dllimport) BOOL __stdcall SetWindowPos(HWND hwnd, HWND insertAfter, int x, int y, int cx, int cy,
    UINT flags);
__declspec(dllimport) int __stdcall MessageBoxA(HWND hwnd, LPCSTR text, LPCSTR caption, UINT type);
__declspec(dllimport) BOOL __stdcall MessageBeep(UINT type);
__declspec(dllimport) BOOL __stdcall ClipCursor(const RECT *r);
__declspec(dllimport) HICON __stdcall LoadIconA(HINSTANCE inst, LPCSTR name);
__declspec(dllimport) HICON __stdcall CopyIcon(HICON icon);
__declspec(dllimport) BOOL __stdcall DestroyCursor(HCURSOR cursor);
__declspec(dllimport) HCURSOR __stdcall CreateCursor(HINSTANCE inst, int hotX, int hotY, int width, int height,
    const void *andPlane, const void *xorPlane);
__declspec(dllimport) HCURSOR __stdcall SetCursor(HCURSOR cursor);

/* gdi32 */
__declspec(dllimport) HFONT __stdcall CreateFontA(int height, int width, int escapement, int orientation, int weight,
    DWORD italic, DWORD underline, DWORD strikeOut, DWORD charSet, DWORD outPrecision, DWORD clipPrecision,
    DWORD quality, DWORD pitchAndFamily, LPCSTR faceName);
__declspec(dllimport) int __stdcall GetDeviceCaps(HDC hdc, int index);
__declspec(dllimport) int __stdcall SetBkMode(HDC hdc, int mode);
__declspec(dllimport) int __stdcall SetMapMode(HDC hdc, int mode);
__declspec(dllimport) BOOL __stdcall SetWindowExtEx(HDC hdc, int x, int y, SIZE *old);
__declspec(dllimport) BOOL __stdcall SetViewportExtEx(HDC hdc, int x, int y, SIZE *old);
__declspec(dllimport) int __stdcall SetROP2(HDC hdc, int mode);
__declspec(dllimport) UINT __stdcall SetTextAlign(HDC hdc, UINT align);
__declspec(dllimport) HGDIOBJ __stdcall GetCurrentObject(HDC hdc, UINT type);
__declspec(dllimport) HPEN __stdcall CreatePen(int style, int width, COLORREF color);
__declspec(dllimport) BOOL __stdcall MoveToEx(HDC hdc, int x, int y, POINT *old);

typedef struct TEXTMETRICA {
    int32_t tmHeight;
    int32_t tmAscent;
    int32_t tmDescent;
    int32_t tmInternalLeading;
    int32_t tmExternalLeading;
    int32_t tmAveCharWidth;
    int32_t tmMaxCharWidth;
    int32_t tmWeight;
    int32_t tmOverhang;
    int32_t tmDigitizedAspectX;
    int32_t tmDigitizedAspectY;
    unsigned char tmFirstChar;
    unsigned char tmLastChar;
    unsigned char tmDefaultChar;
    unsigned char tmBreakChar;
    unsigned char tmItalic;
    unsigned char tmUnderlined;
    unsigned char tmStruckOut;
    unsigned char tmPitchAndFamily;
    unsigned char tmCharSet;
} TEXTMETRICA;

__declspec(dllimport) BOOL __stdcall GetTextMetricsA(HDC hdc, TEXTMETRICA *tm);
__declspec(dllimport) COLORREF __stdcall SetTextColor(HDC hdc, COLORREF color);
__declspec(dllimport) HRGN __stdcall CreateRectRgn(int left, int top, int right, int bottom);
__declspec(dllimport) int __stdcall SelectClipRgn(HDC hdc, HRGN hrgn);
__declspec(dllimport) COLORREF __stdcall GetPixel(HDC hdc, int x, int y);
__declspec(dllimport) COLORREF __stdcall SetPixel(HDC hdc, int x, int y, COLORREF color);
__declspec(dllimport) HPALETTE __stdcall CreatePalette(const LOGPALETTE *logPalette);
#define RGB(r, g, b) \
    ((uint32_t)(((unsigned char)(r) | ((unsigned short)((unsigned char)(g)) << 8)) | \
                     (((uint32_t)(unsigned char)(b)) << 16)))
__declspec(dllimport) COLORREF __stdcall GetTextColor(HDC hdc);
__declspec(dllimport) COLORREF __stdcall GetBkColor(HDC hdc);
__declspec(dllimport) COLORREF __stdcall SetBkColor(HDC hdc, COLORREF color);
__declspec(dllimport) HBRUSH __stdcall CreateSolidBrush(COLORREF color);
__declspec(dllimport) HBITMAP __stdcall CreateBitmap(int width, int height, UINT planes, UINT bitCount,
    const void *bits);
__declspec(dllimport) HBRUSH __stdcall CreatePatternBrush(HBITMAP bitmap);
__declspec(dllimport) BOOL __stdcall DPtoLP(HDC hdc, POINT *points, int count);
__declspec(dllimport) BOOL __stdcall LPtoDP(HDC hdc, POINT *points, int count);
__declspec(dllimport) int __stdcall ExtSelectClipRgn(HDC hdc, HRGN hrgn, int mode);
__declspec(dllimport) BOOL __stdcall SetViewportOrgEx(HDC hdc, int x, int y, POINT *old);
__declspec(dllimport) int __stdcall GetMapMode(HDC hdc);
__declspec(dllimport) DWORD __stdcall GetObjectType(HGDIOBJ obj);
__declspec(dllimport) BOOL __stdcall BitBlt(HDC dst, int x, int y, int width, int height, HDC src, int srcX, int srcY,
    DWORD rop);
__declspec(dllimport) BOOL __stdcall StretchBlt(HDC dst, int x, int y, int width, int height, HDC src, int srcX,
    int srcY, int srcWidth, int srcHeight, DWORD rop);
__declspec(dllimport) int __stdcall StretchDIBits(HDC hdc, int x, int y, int width, int height, int srcX, int srcY,
    int srcWidth, int srcHeight, const void *bits, const struct BITMAPINFO *info, UINT usage, DWORD rop);
__declspec(dllimport) int __stdcall SetDIBitsToDevice(HDC hdc, int x, int y, DWORD width, DWORD height, int srcX,
    int srcY, UINT startScan, UINT lines, const void *bits, const struct BITMAPINFO *info, UINT usage);

/* user32, the interface tool */
struct DLGTEMPLATE;
__declspec(dllimport) BOOL __stdcall IsWindowVisible(HWND hwnd);
__declspec(dllimport) BOOL __stdcall InvalidateRect(HWND hwnd, const RECT *r, BOOL erase);
__declspec(dllimport) BOOL __stdcall ValidateRect(HWND hwnd, const RECT *r);
__declspec(dllimport) BOOL __stdcall AdjustWindowRect(RECT *r, DWORD style, BOOL menu);
__declspec(dllimport) HWND __stdcall ChildWindowFromPointEx(HWND hwnd, POINT pt, UINT flags);
__declspec(dllimport) HWND __stdcall WindowFromPoint(POINT pt);
__declspec(dllimport) BOOL __stdcall ScreenToClient(HWND hwnd, POINT *point);
__declspec(dllimport) BOOL __stdcall GetCursorPos(POINT *point);
#if NOVA_VER <= 10006
__declspec(dllimport) BOOL __stdcall (PtInRect)(const RECT *r, POINT pt);
#endif
__declspec(dllimport) BOOL __stdcall DestroyWindow(HWND hwnd);
__declspec(dllimport) BOOL __stdcall ShowWindow(HWND hwnd, int show);
__declspec(dllimport) HWND __stdcall GetParent(HWND hwnd);
__declspec(dllimport) int __stdcall GetWindowTextA(HWND hwnd, char *text, int size);
__declspec(dllimport) BOOL __stdcall SetWindowTextA(HWND hwnd, LPCSTR text);
__declspec(dllimport) int __stdcall GetClassNameA(HWND hwnd, char *name, int length);
__declspec(dllimport) int __stdcall GetWindowTextLengthA(HWND hwnd);
__declspec(dllimport) BOOL __stdcall EnableWindow(HWND hwnd, BOOL enable);
__declspec(dllimport) HWND __stdcall ChildWindowFromPoint(HWND hwnd, POINT point);
__declspec(dllimport) LRESULT __stdcall SendMessageA(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
__declspec(dllimport) BOOL __stdcall PeekMessageA(MSG *msg, HWND hwnd, UINT first, UINT last, UINT remove);
__declspec(dllimport) UINT_PTR __stdcall SetTimer(HWND hwnd, UINT_PTR id, UINT elapse, TIMERPROC proc);
__declspec(dllimport) short __stdcall GetAsyncKeyState(int key);
__declspec(dllimport) long __stdcall GetDialogBaseUnits(void);
__declspec(dllimport) BOOL __stdcall EnumWindows(WNDENUMPROC proc, LPARAM lParam);
__declspec(dllimport) BOOL __stdcall EnumChildWindows(HWND parent, WNDENUMPROC proc, LPARAM lParam);
__declspec(dllimport) int __stdcall DialogBoxIndirectParamA(HINSTANCE instance, const struct DLGTEMPLATE *dlg,
    HWND parent, DLGPROC proc, LPARAM lParam);
__declspec(dllimport) BOOL __stdcall EndDialog(HWND hwnd, int result);
__declspec(dllimport) int __stdcall GetDlgCtrlID(HWND hwnd);
__declspec(dllimport) int __stdcall MapWindowPoints(HWND from, HWND to, POINT *points, UINT count);
__declspec(dllimport) BOOL __stdcall EqualRect(const RECT *a, const RECT *b);

/* gdi32's LOGFONTA */
typedef struct LOGFONTA {
    int32_t lfHeight;
    int32_t lfWidth;
    int32_t lfEscapement;
    int32_t lfOrientation;
    int32_t lfWeight;
    unsigned char lfItalic;
    unsigned char lfUnderline;
    unsigned char lfStrikeOut;
    unsigned char lfCharSet;
    unsigned char lfOutPrecision;
    unsigned char lfClipPrecision;
    unsigned char lfQuality;
    unsigned char lfPitchAndFamily;
    char lfFaceName[32];
} LOGFONTA;

__declspec(dllimport) HFONT __stdcall CreateFontIndirectA(const LOGFONTA *font);
__declspec(dllimport) BOOL __stdcall SetPixelV(HDC hdc, int x, int y, COLORREF color);
__declspec(dllimport) BOOL __stdcall BeginPath(HDC hdc);
__declspec(dllimport) BOOL __stdcall EndPath(HDC hdc);
__declspec(dllimport) BOOL __stdcall WidenPath(HDC hdc);
__declspec(dllimport) BOOL __stdcall FillPath(HDC hdc);
__declspec(dllimport) HRGN __stdcall PathToRegion(HDC hdc);
__declspec(dllimport) BOOL __stdcall GetTextExtentPoint32A(HDC hdc, LPCSTR text, int length, SIZE *size);
__declspec(dllimport) BOOL __stdcall GetCurrentPositionEx(HDC hdc, POINT *point);
__declspec(dllimport) BOOL __stdcall TextOutA(HDC hdc, int x, int y, LPCSTR text, int length);
typedef int (__stdcall *FONTENUMPROCA)(const LOGFONTA *font, const TEXTMETRICA *metric, DWORD type, LPARAM lParam);
__declspec(dllimport) int __stdcall EnumFontFamiliesA(HDC hdc, LPCSTR family, FONTENUMPROCA proc, LPARAM lParam);

/* comctl32 */
__declspec(dllimport) void __stdcall InitCommonControls(void);

__declspec(dllimport) HDC __stdcall BeginPaint(HWND hwnd, PAINTSTRUCT *ps);
__declspec(dllimport) BOOL __stdcall EndPaint(HWND hwnd, const PAINTSTRUCT *ps);

/* comdlg32 */
#define PD_RETURNDC      0x0100
#define PD_RETURNDEFAULT 0x0400
BOOL __stdcall PrintDlgA(struct PRINTDLG *dialog);
BOOL __stdcall GetSaveFileNameA(OPENFILENAMEA *ofn);
#if NOVA_VER <= 10006 /* called through the import library */
DWORD __stdcall CommDlgExtendedError(void);
BOOL __stdcall GetOpenFileNameA(OPENFILENAMEA *ofn);
#else
__declspec(dllimport) DWORD __stdcall CommDlgExtendedError(void);
__declspec(dllimport) BOOL __stdcall GetOpenFileNameA(OPENFILENAMEA *ofn);
#endif

/* kernel32 */
__declspec(dllimport) int __stdcall MulDiv(int a, int b, int c);
__declspec(dllimport) void __stdcall SetLastError(DWORD err);
__declspec(dllimport) void __stdcall GlobalMemoryStatus(MEMORYSTATUS *ms);
__declspec(dllimport) BOOL __stdcall GetVersionExA(OSVERSIONINFOA *info);
__declspec(dllimport) int __stdcall LoadStringA(HINSTANCE hInstance, UINT id, char *buf, int bufMax);

/* shell32 */
__declspec(dllimport) HINSTANCE __stdcall ShellExecuteA(HWND hwnd, LPCSTR op, LPCSTR file, LPCSTR params, LPCSTR dir,
    int show);

/* advapi32 */
#define HKEY_CURRENT_USER   ((HKEY)0x80000001)
#define KEY_READ            0x20019
#define KEY_ALL_ACCESS      0xf003f
#define REG_BINARY          3
typedef DWORD REGSAM;
__declspec(dllimport) LONG __stdcall RegOpenKeyExA(HKEY key, LPCSTR subKey, DWORD options, REGSAM access,
    HKEY *result);
__declspec(dllimport) LONG __stdcall RegQueryValueExA(HKEY key, LPCSTR name, DWORD *reserved, DWORD *type, BYTE *data,
    DWORD *size);
__declspec(dllimport) LONG __stdcall RegCloseKey(HKEY key);
__declspec(dllimport) LONG __stdcall RegCreateKeyExA(HKEY key, LPCSTR subKey, DWORD reserved, char *className,
    DWORD options, REGSAM access, SECURITY_ATTRIBUTES *security, HKEY *result, DWORD *disposition);
__declspec(dllimport) LONG __stdcall RegSetValueExA(HKEY key, LPCSTR name, DWORD reserved, DWORD type,
    const BYTE *data, DWORD size);
__declspec(dllimport) LONG __stdcall RegFlushKey(HKEY key);
__declspec(dllimport) BOOL __stdcall GetUserNameA(char *buf, DWORD *size);

/* iconv */
__declspec(dllimport) void *libiconv_open(const char *tocode, const char *fromcode);
__declspec(dllimport) uint32_t libiconv(void *cd, char **inbuf, uint32_t *inbytesleft,
                                             char **outbuf, uint32_t *outbytesleft);

/* winmm */
typedef UINT MMRESULT;
__declspec(dllimport) DWORD __stdcall timeGetTime(void);

/* WAVEFORMATEX: 18 bytes, packed as the SDK packs it */
#pragma options align=packed
typedef struct WAVEFORMATEX {
    unsigned short wFormatTag;
    unsigned short nChannels;
    uint32_t nSamplesPerSec;
    uint32_t nAvgBytesPerSec;
    unsigned short nBlockAlign;
    unsigned short wBitsPerSample;
    unsigned short cbSize;
} WAVEFORMATEX;
#pragma options align=reset

typedef struct joyinfoex_tag {
    uint32_t dwSize;
    uint32_t dwFlags;
    uint32_t dwXpos;
    uint32_t dwYpos;
    uint32_t dwZpos;
    uint32_t dwRpos;
    uint32_t dwUpos;
    uint32_t dwVpos;
    uint32_t dwButtons;
    uint32_t dwButtonNumber;
    uint32_t dwPOV;
    uint32_t dwReserved1;
    uint32_t dwReserved2;
} JOYINFOEX;

#define WAVE_FORMAT_1S16         0x0008   /* a sound card's formats: 11, 22 and 44 kHz, stereo, 16 bits */
#define WAVE_FORMAT_2S16         0x0080
#define WAVE_FORMAT_4S16         0x0800
#define WAVECAPS_LRVOLUME        0x0008
#define CALLBACK_EVENT           0x00050000UL
#define WHDR_DONE                0x01
#define WHDR_PREPARED            0x02

/* WAVEHDR */
typedef struct WAVEHDR {
    char *lpData;
    uint32_t dwBufferLength;
    uint32_t dwBytesRecorded;
    uint32_t dwUser;
    uint32_t dwFlags;
    uint32_t dwLoops;
    struct WAVEHDR *lpNext;
    uint32_t reserved;
} WAVEHDR;

/* WAVEOUTCAPSA */
typedef struct WAVEOUTCAPSA {
    unsigned short wMid;
    unsigned short wPid;
    uint32_t vDriverVersion;
    char szPname[32];
    uint32_t dwFormats;
    unsigned short wChannels;
    unsigned short wReserved1;
    uint32_t dwSupport;
} WAVEOUTCAPSA;

__declspec(dllimport) UINT __stdcall waveOutGetNumDevs(void);
__declspec(dllimport) MMRESULT __stdcall waveOutOpen(HWAVEOUT *out, UINT device, const WAVEFORMATEX *format,
    DWORD_PTR callback, DWORD_PTR instance, DWORD flags);
__declspec(dllimport) MMRESULT __stdcall waveOutClose(HWAVEOUT wave);
__declspec(dllimport) MMRESULT __stdcall waveOutReset(HWAVEOUT wave);
__declspec(dllimport) MMRESULT __stdcall waveOutPrepareHeader(HWAVEOUT wave, WAVEHDR *hdr, UINT size);
__declspec(dllimport) MMRESULT __stdcall waveOutUnprepareHeader(HWAVEOUT wave, WAVEHDR *hdr, UINT size);
__declspec(dllimport) MMRESULT __stdcall waveOutWrite(HWAVEOUT wave, WAVEHDR *hdr, UINT size);
__declspec(dllimport) MMRESULT __stdcall waveOutGetDevCapsA(UINT_PTR device, WAVEOUTCAPSA *caps, UINT size);
__declspec(dllimport) MMRESULT __stdcall waveOutGetVolume(HWAVEOUT wave, DWORD *volume);
__declspec(dllimport) MMRESULT __stdcall waveOutSetVolume(HWAVEOUT wave, DWORD volume);

/* wsock32; 1.0.10 calls it through the linker's jump thunks: no dllimport */
typedef unsigned int SOCKET;
struct sockaddr;
typedef struct hostent {
    char *h_name;
    char **h_aliases;
    short h_addrtype;
    short h_length;
    char **h_addr_list;
} HOSTENT;

#if NOVA_VER <= 10006
#define WINSOCK_API __declspec(dllimport)
#else
#define WINSOCK_API extern
#endif
typedef struct WSADATA {
    unsigned short wVersion;
    unsigned short wHighVersion;
    char szDescription[257];
    char szSystemStatus[129];
    unsigned short iMaxSockets;
    unsigned short iMaxUdpDg;
    char *lpVendorInfo;
} WSADATA;

WINSOCK_API int __stdcall WSAStartup(WORD version, WSADATA *data);
WINSOCK_API int __stdcall WSACleanup(void);
WINSOCK_API int __stdcall WSAGetLastError(void);
WINSOCK_API SOCKET __stdcall socket(int af, int type, int protocol);
WINSOCK_API int __stdcall closesocket(SOCKET s);
WINSOCK_API int __stdcall bind(SOCKET s, const struct sockaddr *name, int nameLen);
WINSOCK_API int __stdcall getsockname(SOCKET s, struct sockaddr *name, int *nameLen);
WINSOCK_API int __stdcall getsockopt(SOCKET s, int level, int name, char *value, int *length);
WINSOCK_API int __stdcall setsockopt(SOCKET s, int level, int name, const char *value, int length);
WINSOCK_API int __stdcall recvfrom(SOCKET s, char *buf, int length, int flags, struct sockaddr *from, int *fromLen);
WINSOCK_API int __stdcall sendto(SOCKET s, const char *buf, int length, int flags, const struct sockaddr *to,
    int toLen);
WINSOCK_API struct hostent * __stdcall gethostbyname(const char *name);
WINSOCK_API int __stdcall gethostname(char *name, int length);
WINSOCK_API SOCKET __stdcall accept(SOCKET s, struct sockaddr *addr, int *addrLen);
WINSOCK_API int __stdcall connect(SOCKET s, const struct sockaddr *name, int nameLen);
WINSOCK_API int __stdcall recv(SOCKET s, char *buf, int length, int flags);
WINSOCK_API int __stdcall send(SOCKET s, const char *buf, int length, int flags);
WINSOCK_API int __stdcall shutdown(SOCKET s, int how);
WINSOCK_API struct hostent * __stdcall gethostbyaddr(const char *addr, int length, int type);

typedef struct sockaddr_in {
    short sin_family;
    unsigned short sin_port;
    uint32_t sin_addr;
    char sin_zero[8];
} SOCKADDR_IN;

typedef struct linger {
    unsigned short l_onoff;
    unsigned short l_linger;                     /* seconds */
} LINGER;

/* ws2_32's, found at run time */
typedef int (__stdcall *WSAIoctlProc)(SOCKET s, uint32_t code, void *in, uint32_t inSize,
                                      void *out, uint32_t outSize, uint32_t *returned,
                                      void *overlapped, void *completion);

/* version.dll's */
extern DWORD __stdcall GetFileVersionInfoSizeA(LPCSTR name, DWORD *handle);
extern BOOL __stdcall GetFileVersionInfoA(LPCSTR name, DWORD handle, DWORD size, void *data);
extern BOOL __stdcall VerQueryValueA(const void *block, char *subBlock, void **buffer, UINT *size);

#ifdef __cplusplus
}
#endif

#endif
