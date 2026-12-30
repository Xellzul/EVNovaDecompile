/* mainscreen.c and eveventloop.c each define these; gcc lays them out in this order */
#ifndef CARBONSTATICS_H
#define CARBONSTATICS_H

#if NOVA_VER > 10010
static IBNibRef sNibRef;
static AEEventHandlerUPP gOpenAppAEHandler;
static AEEventHandlerUPP gQuitAppAEHandler;
static EventHandlerUPP gAppEventHandler;
static EventHandlerUPP gPrefsWindowEventHandler;
static EventHandlerUPP gMainWindowEventHandler;
static EventHandlerUPP gKeyCaptureEventHandler;
static Boolean majorPrefsChange;
#endif

#endif
