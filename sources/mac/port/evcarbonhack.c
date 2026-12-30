/* EVCarbonHack.c: accessors of windows and ports, on Classic for Carbon's own too */

Rect tempPortRect;
RgnHandle carbonTempRgn;
#if NOVA_VER > 10010
RgnHandle carbonDirtyRgn;
RgnHandle carbonEmptyRgn;
#endif

// MAC: _CarbonHackInit i386 0x000a42cf ppc 0x000afd4c
void CarbonHackInit(void)
{
    carbonTempRgn = NewRgn();
}

// MAC: _CarbonHackCleanup i386 0x000a42e4 ppc 0x000afd78
void CarbonHackCleanup(void)
{
    if (carbonTempRgn != NULL)
        DisposeRgn(carbonTempRgn);
}

#if TARGET_API_MAC_CARBON

// MAC: _GetWindowPortRect i386 0x000a42ff ppc 0x000afd90
Rect *GetWindowPortRect(WindowRef window)
{
    GetWindowBounds(window, kWindowContentRgn, &tempPortRect);
    OffsetRect(&tempPortRect, -tempPortRect.left, -tempPortRect.top);
    return &tempPortRect;
}

// MAC: _GetCWindowPortRect i386 0x000a4348 ppc 0x000afdec
Rect *GetCWindowPortRect(WindowRef window)
{
#if NOVA_VER > 10010
    return GetWindowPortRect(window);
#else
    GetWindowBounds(window, kWindowContentRgn, &tempPortRect);
    OffsetRect(&tempPortRect, -tempPortRect.left, -tempPortRect.top);
    return &tempPortRect;
#endif
}

#if NOVA_VER > 10010
// MAC: _GetPortPortRect i386 0x000a4351 ppc 0x000afdf0
Rect *GetPortPortRect(CGrafPtr port)
#else
Rect *GetCPortPortRect(CGrafPtr port)
#endif
{
    GetPortBounds(port, &tempPortRect);
    return &tempPortRect;
}

// MAC: _GetWindowGrafPort i386 0x000a4375 ppc 0x000afe28
CGrafPtr GetWindowGrafPort(WindowRef window)
{
    return GetWindowPort(window);
}

#if NOVA_VER > 10010
// MAC: _GetWindowPixMap i386 0x000a437e ppc 0x000afe2c
PixMapHandle GetWindowPixMap(WindowRef window)
{
    return GetPortPixMap(GetWindowPort(window));
}
#else
CGrafPtr GetCWindowGrafPort(WindowRef window)
{
    return GetWindowPort(window);
}
#endif

// MAC: _GetDialogPortRect i386 0x000a4398 ppc 0x000afe54
Rect *GetDialogPortRect(DialogRef dialog)
{
    GetWindowBounds(GetDialogWindow(dialog), kWindowContentRgn, &tempPortRect);
    OffsetRect(&tempPortRect, -tempPortRect.left, -tempPortRect.top);
    return &tempPortRect;
}

// MAC: _GetCWindowVisRgn i386 0x000a43e9 ppc 0x000afeb4
RgnHandle GetCWindowVisRgn(WindowRef window)
{
    return GetPortVisibleRegion(GetWindowPort(window), carbonTempRgn);
}

// MAC: _GetWindowVisRgn i386 0x000a4414 ppc 0x000afee8
RgnHandle GetWindowVisRgn(WindowRef window)
{
    return GetPortVisibleRegion(GetWindowPort(window), carbonTempRgn);
}

// MAC: _GetPortVisRgn i386 0x000a443f ppc 0x000aff1c
RgnHandle GetPortVisRgn(CGrafPtr port)
{
    return GetPortVisibleRegion(port, carbonTempRgn);
}

#if NOVA_VER > 10010
// MAC: _GetDialogCWindow i386 0x000a445d ppc 0x000aff2c
WindowRef GetDialogCWindow(DialogRef dialog)
{
    return GetDialogWindow(dialog);
}
#endif

// MAC: _GetRgnBBox i386 0x000a4466 ppc 0x000aff30
Rect *GetRgnBBox(RgnHandle rgn)
{
    GetRegionBounds(rgn, &tempPortRect);
    return &tempPortRect;
}

#if NOVA_VER > 10010
// MAC: _ScreenBitsBounds i386 0x000a448a ppc 0x000aff68
Rect *ScreenBitsBounds(void)
{
    BitMap screenBits;

    GetQDGlobalsScreenBits(&screenBits);
    tempPortRect = screenBits.bounds;
    return &tempPortRect;
}
#else
PixMapHandle GetCWindowPixMap(WindowRef window)
{
    return GetPortPixMap(GetWindowPort(window));
}
#endif

// MAC: _SetRetainedWindow i386 0x000a44ad ppc 0x000affa4
void SetRetainedWindow(WindowRef window, Boolean retained)
{
}

#if NOVA_VER > 10010
// MAC: _GetCPortVisRgn i386 0x000a44b2 ppc 0x000affa8
RgnHandle GetCPortVisRgn(CGrafPtr port)
{
    return GetPortVisibleRegion(port, carbonTempRgn);
}

// MAC: _GetCPortPortRect i386 0x000a44d0 ppc 0x000affb8
Rect *GetCPortPortRect(CGrafPtr port)
{
    GetPortBounds(port, &tempPortRect);
    return &tempPortRect;
}

// MAC: _GetCWindowGrafPort i386 0x000a44f4 ppc 0x000afff0
CGrafPtr GetCWindowGrafPort(WindowRef window)
{
    return GetWindowPort(window);
}

// MAC: _GetCWindowPixMap i386 0x000a44fd ppc 0x000afff4
PixMapHandle GetCWindowPixMap(WindowRef window)
{
    return GetPortPixMap(GetWindowPort(window));
}
#endif

#else

Rect *GetWindowPortRect(WindowRef window)
{
    tempPortRect = window->portRect;
    return &tempPortRect;
}

Rect *GetCWindowPortRect(WindowRef window)
{
    tempPortRect = window->portRect;
    return &tempPortRect;
}

CGrafPtr GetWindowGrafPort(WindowRef window)
{
    return (CGrafPtr)window;
}

CGrafPtr GetCWindowGrafPort(WindowRef window)
{
    return (CGrafPtr)window;
}

PixMapHandle GetPortPixMap(CGrafPtr port)
{
    return port->portPixMap;
}

PixMapHandle GetCWindowPixMap(WindowRef window)
{
    return ((CGrafPtr)window)->portPixMap;
}

CGrafPtr GetDialogPort(DialogRef dialog)
{
    return (CGrafPtr)dialog;
}

Rect *GetDialogPortRect(DialogRef dialog)
{
    tempPortRect = dialog->portRect;
    return &tempPortRect;
}

RgnHandle GetCWindowVisRgn(WindowRef window)
{
    return window->visRgn;
}

RgnHandle GetWindowVisRgn(WindowRef window)
{
    return window->visRgn;
}

RgnHandle GetPortVisRgn(CGrafPtr port)
{
    return port->visRgn;
}

const BitMap *GetPortBitMapForCopyBits(CGrafPtr port)
{
    return &((GrafPtr)port)->portBits;
}

Rect *GetRgnBBox(RgnHandle rgn)
{
    tempPortRect = (*rgn)->rgnBBox;
    return &tempPortRect;
}

Rect *GetCPortPortRect(CGrafPtr port)
{
    tempPortRect = port->portRect;
    return &tempPortRect;
}

pascal OSStatus InvalWindowRect(WindowRef window, const Rect *bounds)
{
    GrafPtr savePort;

    GetPort(&savePort);
    SetPort(window);
    InvalRect(bounds);
    SetPort(savePort);
    return noErr;
}

void SetRetainedWindow(WindowRef window, Boolean retained)
{
}

#endif
