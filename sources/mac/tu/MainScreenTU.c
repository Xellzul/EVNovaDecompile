// WIN106 ORDER: MainScreenAnimIdle before MainScreenRolloverDraw
// WIN106 ORDER: KeyFilter before DoKeyDialog
#include "../include/carbonstatics.h"
#include "int32.h"
#if TARGET_OS_MAC && NOVA_VER <= 10010 /* Main Screen.c's head, ahead of every literal */
char reggieVersion[256] = "";
Boolean gUpdateFlag = 0;
#if NOVA_VER <= 10008
struct SessionContext *reggieConn = 0;
#endif
uint32_t reggieStarted = 0;
#if NOVA_VER > 10008
Boolean reggieSuccess = 0;
#endif
#endif
#if !TARGET_OS_MAC
#include "../../engine/dlgsound.c"
#include "../../engine/trackmainscreenhilite.c"
#include "../../engine/mainscreenpict.c"
#include "../../engine/mainscreenrollover.c"
#endif
#include "../../engine/mainscreen.c"
#include "../../engine/newpilotdlg.c"
#include "../../engine/showintroscreen.c"
#include "../../engine/keydlg.c"
#if TARGET_OS_MAC
#include "../../engine/dlgsound.c"
#include "../../engine/trackmainscreenhilite.c"
#include "../../engine/mainscreenpict.c"
#include "../../engine/mainscreenrollover.c"
#endif
Rect screenMinusDockRect;
