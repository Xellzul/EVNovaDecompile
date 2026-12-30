/* what the game adds to the Toolbox: ports of windows and dialogs, drawing into them, keys and events */
#ifndef TOOLBOX_H
#define TOOLBOX_H

/* EVCarbonHack.c: windows and ports by calls, where the game once read their fields */
extern void CarbonHackInit(void);
extern void CarbonHackCleanup(void);
extern void SetRetainedWindow(WindowRef window, Boolean retained);
extern RgnHandle GetPortVisRgn(CGrafPtr port);
extern PixMapHandle GetWindowPixMap(WindowRef window);
extern CGrafPtr GetCWindowGrafPort(WindowRef window);
extern Rect *GetWindowPortRect(WindowRef window);
extern Rect *GetCPortPortRect(CGrafPtr port);
extern Rect *GetCWindowPortRect(WindowRef window);
extern PixMapHandle GetCWindowPixMap(WindowRef window);
extern RgnHandle GetCWindowVisRgn(WindowRef window);
extern CGrafPtr GetWindowGrafPort(WindowPtr window);
extern RgnHandle GetWindowVisRgn(WindowRef window);
extern void ShowWindowNoFlash(WindowRef window);
extern void DisposeDialogNoFlash(DialogPtr dlg);
extern Rect *GetDialogPortRect(DialogPtr dlg);

/* private calls of the window server */
extern int _CGSDefaultConnection(void);
extern int CGSGetWindowCount(int cid, int owner, int *count);
extern int CGSGetWindowList(int cid, int owner, int size, int *list, int *count);
extern int CGSSetWindowLevel(int cid, int window, int level);
extern int CGSSetWindowDepthLimit(int cid, int window, int depth);
extern int CGSSetWindowDepth(int cid, int window, int depth);
extern long QDGetNativeWindowFromPort(CGrafPtr port);

#define SetRGB(color, r, g, b) \
    { \
        (color).red = r; \
        (color).green = g; \
        (color).blue = b; \
    }

#define kDepth16 16

#define TESetLineMetrics(te, info) (GetFontInfo(&(info)), (*(te))->fontAscent = (info).ascent, \
    (*(te))->lineHeight = (info).ascent + (info).descent + (info).leading)

/* a failed check stops the game with the file and the line; both are the original's, so the line is written out */
#define kEngineSourceDir "/Users/jerome/Ambrosia/ev_nova1.1.0/sources/3rdparty/ev_nova/source/"
#define EV_ASSERT_FAIL(file, line) SWAssertFail(kEngineSourceDir file, line)

/* dialogs */
#define PaintDialogBackground(dlg, pic) \
    { \
        PaintRect(GetDialogPortRect(dlg)); \
        if (pic != NULL) \
            DrawPicHandle(pic, GetDialogPortRect(dlg)); \
    }
#define CopyLoadPortToDialog(dlg, rgn) \
    CopyBits(GetPortBitMapForCopyBits(loadPort.world), GetPortBitMapForCopyBits(GetDialogPort(dlg)), \
             GetDialogPortRect(dlg), GetDialogPortRect(dlg), srcCopy, rgn)
#define GetDialogHalfSize(dlg, halfW, halfH) \
    { \
        halfW = (GetDialogPortRect(dlg)->right - GetDialogPortRect(dlg)->left) / 2; \
        halfH = (GetDialogPortRect(dlg)->bottom - GetDialogPortRect(dlg)->top) / 2; \
    }
#define OffsetRectToDialog(r, dlg) \
    OffsetRect(r, GetDialogPortRect(dlg)->left, GetDialogPortRect(dlg)->top)
#define OffsetRectToDialogBottom(r, dlg) \
    OffsetRect(r, GetDialogPortRect(dlg)->left, \
               GetDialogPortRect(dlg)->bottom - ((r)->bottom - (r)->top))
/* rect is filled with the item's rectangle; the macro takes the caller's own itemType and item */
#define InvalDialogItemTempRect(dlg, n, rect) (GetDialogItem(dlg, n, &itemType, &item, &rect), \
                                           InvalWindowRect(GetDialogWindow(dlg), &rect))
#define InvalDialogItem(dlg, n) InvalDialogItemTempRect(dlg, n, box)

#define kScrollBarWidth 15

/* events */
/* BUG: event kinds passed as masks: no key event is flushed */
#define FlushInput() \
    (FlushEvents(keyDown, 0), \
     FlushEvents(autoKey, 0), \
     FlushEvents(mouseDown, 0), \
     FlushEvents(mouseUp, 0))
#define FlushAllInput() \
    (FlushEvents(mouseDown, 0), \
     FlushEvents(mouseUp, 0), \
     FlushEvents(keyDown, 0), \
     FlushEvents(keyUp, 0), \
     FlushEvents(autoKey, 0))
#define kClickEvents       0x0007  /* with bit 0, the null event, for which Apple has no mask */
#define kClickAndKeyEvents 0x000f

/* the characters of keys */
#define kHomeChar      0x01
#define kEnterChar     0x03
#define kEndChar       0x04
#define kPageUpChar    0x0b
#define kPageDownChar  0x0c
#define kReturnChar    0x0d
#define kUpArrowChar   0x1e
#define kDownArrowChar 0x1f

/* the virtual key codes */
#define kAKeyCode             0x00
#define kSKeyCode             0x01
#define kDKeyCode             0x02
#define kFKeyCode             0x03
#define kHKeyCode             0x04
#define kGKeyCode             0x05
#define kZKeyCode             0x06
#define kXKeyCode             0x07
#define kCKeyCode             0x08
#define kVKeyCode             0x09
#define kBKeyCode             0x0b
#define kQKeyCode             0x0c
#define kWKeyCode             0x0d
#define kEKeyCode             0x0e
#define kRKeyCode             0x0f
#define kYKeyCode             0x10
#define kTKeyCode             0x11
#define k1KeyCode             0x12
#define k2KeyCode             0x13
#define k3KeyCode             0x14
#define k4KeyCode             0x15
#define k5KeyCode             0x17
#define kEqualKeyCode         0x18
#define kMinusKeyCode         0x1b
#define kOKeyCode             0x1f
#define kUKeyCode             0x20
#define kIKeyCode             0x22
#define kPKeyCode             0x23
#define kReturnKeyCode        0x24
#define kLKeyCode             0x25
#define kJKeyCode             0x26
#define kKKeyCode             0x28
#define kBackslashKeyCode     0x2a
#define kNKeyCode             0x2d
#define kMKeyCode             0x2e
#define kTabKeyCode           0x30
#define kSpaceKeyCode         0x31
#define kTildeKeyCode         0x32
#define kEscapeKeyCode        0x35
#define kCommandKeyCode       0x37
#define kShiftKeyCode         0x38
#define kCapsLockKeyCode      0x39
#define kOptionKeyCode        0x3a
#define kControlKeyCode       0x3b
#define kPadAsteriskKeyCode   0x43
#define kPadPlusKeyCode       0x45
#define kEnterKeyCode         0x4c
#define kPadMinusKeyCode      0x4e
#define kF5KeyCode            0x60
#define kF3KeyCode            0x63
#define kF12KeyCode           0x6f
#define kHelpKeyCode          0x72
#define kHomeKeyCode          0x73
#define kPageUpKeyCode        0x74
#define kForwardDeleteKeyCode 0x75
#define kF4KeyCode            0x76
#define kEndKeyCode           0x77
#define kF2KeyCode            0x78
#define kPageDownKeyCode      0x79
#define kF1KeyCode            0x7a
#define kLeftArrowKeyCode     0x7b
#define kRightArrowKeyCode    0x7c
#define kDownArrowKeyCode     0x7d
#define kUpArrowKeyCode       0x7e

extern unsigned char KeyCheck(short scanCode);

#define TicksReached(since, ticks) (TickCount() >= (since) + (ticks))
#define TicksPassed(since, ticks)  (TickCount() > (since) + (ticks))

#endif
