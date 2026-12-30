// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0
/* data globals that no other file defines */
#include "macport.h"
#include "gametypes.h"
#include "shipobj.h"
#include "resources.h"
#include "burger.h"
#include "burgerchan.h"
#include "burgerddraw.h"
#include "reggiesession.h"
#include "crashlog.h"
#include "render.h"
#include "ships.h"
#include "game.h"
#include "dialogs.h"
#include "player.h"
#include "ai.h"
#include "gameutil.h"
#include "missions.h"
#include "stellar.h"
#include "cefix.h"

void *Win95MainWindow;
int gDisableUpdatesMode;
uint32_t ScreenWidth;
uint32_t ScreenHeight;
uint32_t VideoWidth;
SpriteRec *gSWCurrentSpriteBeingDrawn;
char gNeedUpdateFlag;

#if NOVA_VER <= 10006 /* no portcolors.c there: InitColors sets the two */
RGBColor rgbRed;
RGBColor rgbCyan;
#endif
Word8 ResourceJustLoaded;

/* COMMON data of BurgerLib members the exe links: no live code reads it, the link keeps it. */
#define kJoystickCount  4
#define kJoystickAxes   6
#define kAxisEntries    5
Word JoystickPercent[kJoystickCount][kJoystickAxes];
Word JoystickPresent;
Word32 JoystickLastButtons[kJoystickCount];
Word32 JoystickLastButtonsDown[kJoystickCount];
Word JoystickBoundaries[kJoystickCount][kAxisEntries * kJoystickAxes];
Word Table8To16[256];
Word VideoTextureTypesAllowed;
Word VideoTextureRules;
Word VideoTextureMinWidth;
Word VideoTextureMaxWidth;
Word VideoTextureMinHeight;
Word VideoTextureMaxHeight;
Word VideoVertexMaxCount;
Word VideoVertexCount;
Word VideoUseColorZero;
Word VideoAPIInUse;
Word VideoPixelDoubleMode;
void *Direct3DPtr;
void *Direct3DDevicePtr;
IDirect3DExecuteBuffer *Direct3DExecBufPtr;
Word8 *Direct3DExecDataBuf;
Word8 *Direct3DExecInstBuf;
Word8 *Direct3DExecDataPtr;
Word8 *Direct3DExecInstStartPtr;
Word32 Direct3DExecBuffSize;
void *Direct3DZBufferPtr;
Word Direct3DZBufferBitDepth;
Word BurgerPaletteDirty;
Word PaletteVSync;
void *PaletteFadeCallBack;
Word *SoundCookiePtr;
int SoundFrequencyAdjust;
void *MyDirectSoundBuffer;
Word DebugTraceFlag;
Word32 MasterRezHeader[9];

/* COMMON cells of the exe that no code reads */
#if NOVA_VER > 10006
void *gNT_LookupCache;
void *BurgerSndGameApp;
#endif

#if NOVA_VER <= 10006
unsigned char spareByte20; /* V106 stand-in: only the size and the place are known */
int32_t unused30; /* V106 stand-in: only the size and the place are known */
#endif
