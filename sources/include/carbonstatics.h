/* Main Screen.c and EVEventLoop.c have a set of these each */
#ifndef CARBONSTATICS_H
#define CARBONSTATICS_H

static IBNibRef sNibRef;
static AEEventHandlerUPP gOpenAppAEHandler;
static AEEventHandlerUPP gQuitAppAEHandler;
static EventHandlerUPP gAppEventHandler;
static EventHandlerUPP gPrefsWindowEventHandler;
static EventHandlerUPP gMainWindowEventHandler;
static EventHandlerUPP gKeyCaptureEventHandler;
static Boolean majorPrefsChange;

#endif
