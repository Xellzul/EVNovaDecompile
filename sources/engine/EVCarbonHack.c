/* windows and ports as the game wants them: a rectangle that starts at 0, a visible region, a pixmap */

Rect tempPortRect;
RgnHandle carbonTempRgn;
RgnHandle carbonDirtyRgn;
RgnHandle carbonEmptyRgn;

// i386 0x000a42cf ppc 0x000afd4c
void CarbonHackInit(void)
{
    carbonTempRgn = NewRgn();
}

// i386 0x000a42e4 ppc 0x000afd78
void CarbonHackCleanup(void)
{
    if (carbonTempRgn != NULL)
        DisposeRgn(carbonTempRgn);
}

// i386 0x000a42ff ppc 0x000afd90
Rect *GetWindowPortRect(WindowRef window)
{
    GetWindowBounds(window, kWindowContentRgn, &tempPortRect);
    OffsetRect(&tempPortRect, -tempPortRect.left, -tempPortRect.top);
    return &tempPortRect;
}

// i386 0x000a4348 ppc 0x000afdec
Rect *GetCWindowPortRect(WindowRef window)
{
    return GetWindowPortRect(window);
}

// i386 0x000a4351 ppc 0x000afdf0
Rect *GetPortPortRect(CGrafPtr port)
{
    GetPortBounds(port, &tempPortRect);
    return &tempPortRect;
}

// i386 0x000a4375 ppc 0x000afe28
CGrafPtr GetWindowGrafPort(WindowRef window)
{
    return GetWindowPort(window);
}

// i386 0x000a437e ppc 0x000afe2c
PixMapHandle GetWindowPixMap(WindowRef window)
{
    return GetPortPixMap(GetWindowPort(window));
}

// i386 0x000a4398 ppc 0x000afe54
Rect *GetDialogPortRect(DialogRef dialog)
{
    GetWindowBounds(GetDialogWindow(dialog), kWindowContentRgn, &tempPortRect);
    OffsetRect(&tempPortRect, -tempPortRect.left, -tempPortRect.top);
    return &tempPortRect;
}

// i386 0x000a43e9 ppc 0x000afeb4
RgnHandle GetCWindowVisRgn(WindowRef window)
{
    return GetPortVisibleRegion(GetWindowPort(window), carbonTempRgn);
}

// i386 0x000a4414 ppc 0x000afee8
RgnHandle GetWindowVisRgn(WindowRef window)
{
    return GetPortVisibleRegion(GetWindowPort(window), carbonTempRgn);
}

// i386 0x000a443f ppc 0x000aff1c
RgnHandle GetPortVisRgn(CGrafPtr port)
{
    return GetPortVisibleRegion(port, carbonTempRgn);
}

// i386 0x000a445d ppc 0x000aff2c
WindowRef GetDialogCWindow(DialogRef dialog)
{
    return GetDialogWindow(dialog);
}

// i386 0x000a4466 ppc 0x000aff30
Rect *GetRgnBBox(RgnHandle rgn)
{
    GetRegionBounds(rgn, &tempPortRect);
    return &tempPortRect;
}

// i386 0x000a448a ppc 0x000aff68
Rect *ScreenBitsBounds(void)
{
    BitMap screenBits;

    GetQDGlobalsScreenBits(&screenBits);
    tempPortRect = screenBits.bounds;
    return &tempPortRect;
}

// i386 0x000a44ad ppc 0x000affa4
void SetRetainedWindow(WindowRef window, Boolean retained)
{
}

// i386 0x000a44b2 ppc 0x000affa8
RgnHandle GetCPortVisRgn(CGrafPtr port)
{
    return GetPortVisibleRegion(port, carbonTempRgn);
}

// i386 0x000a44d0 ppc 0x000affb8
Rect *GetCPortPortRect(CGrafPtr port)
{
    GetPortBounds(port, &tempPortRect);
    return &tempPortRect;
}

// i386 0x000a44f4 ppc 0x000afff0
CGrafPtr GetCWindowGrafPort(WindowRef window)
{
    return GetWindowPort(window);
}

// i386 0x000a44fd ppc 0x000afff4
PixMapHandle GetCWindowPixMap(WindowRef window)
{
    return GetPortPixMap(GetWindowPort(window));
}
