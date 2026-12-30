/* the Monitor Tool's shared types, Classic */
#ifndef ATVIDEOMAC_H
#define ATVIDEOMAC_H
#include "burgertypes.h"
#include "burger.h"
#include "burgerplat.h"
#include <Displays.h>
#include <Video.h>
#include <Gestalt.h>
#include <Devices.h>
#include <LowMem.h>
#include <Palettes.h>
#include <stddef.h>

#define kNoScore        0x3ffff /* a criterion refused: more than any mode that fits scores */
#define kFadeMillis     200
#define kGammaHead      offsetof(GammaTbl, gFormulaData)

typedef struct VTMode {
    ULong index;
    ULong depth;
    unsigned char hasColor;
} VTMode;

typedef struct VTModeEntry {
    char name[32];
    ULong width;
    ULong height;
    ULong rate;
    ULong depths;
    ULong depthMin;
    ULong depthMax;
    unsigned char unsafe;
    unsigned char excluded; /* left unset */
    VDSwitchInfoRec info;
    uint32_t displayMode;
} VTModeEntry;

typedef struct VTClut {
    ULong count;
    VTColor entries[1];
} VTClut;

/* the mode, the colour table and the gamma, each in use, saved and a third, spare time */
typedef struct VTDevice {
    VTMode mode;
    VTMode saved;
    VTMode mode18;
    VTClut *clutWork;
    VTClut *clutSaved;
    VTClut *clut2C;
    VTClut *clutFrom;
    VTClut *clutTo;
    GammaTblPtr gammaWork;
    GammaTblPtr gammaSaved;
    GammaTblPtr gamma40;
    GammaTblPtr fadeFrom;
    GammaTblPtr fadeTo;
    VTModeEntry *modes;
    ULong modeCount;
    unsigned char ready;
    unsigned char switched;
    unsigned char isMain;
    GDHandle gd;
    DisplayIDType displayID;
} VTDevice;

extern GDHandle gVTSavedDevice;
extern VTDevice *gVTCaptured;
extern ULong gVTDeviceCount;
extern VTDevice *gVTDevices;
extern unsigned char gVTOpen;
extern unsigned char gVTMenuVisible;
extern unsigned char gVTMenuWasShown;

int32_t VT_DeviceOpen(VTDevice *device, unsigned short index);
void VT_DeviceClose(VTDevice *device);
int32_t VT_DeviceSwitch(VTDevice *device, VTMode *mode);
AT_FUNC int32_t VT_Release(void);
unsigned short VT_CountDevices(void);
ULong VT_ScoreSize(VTModeEntry *entry, VTRequest *req);
ULong VT_ScoreRate(VTModeEntry *entry, VTRequest *req);
ULong VT_ScoreDepth(VTModeEntry *entry, VTRequest *req, ULong *depth);
unsigned char VT_DeviceHasGamma(VTDevice *device);
unsigned char VT_DeviceIsIndexed(VTDevice *device);
VTDevice *VT_DeviceFind(void *id);
int32_t _ShowMenuBar(void);
int32_t _HideMenuBar(void);
void VT_LockDevices(void);
unsigned char VT_CheckScreens(void);
VTClut *VT_ClutCopy(VTDevice *device);
int32_t VT_ClutSet(VTDevice *device, VTClut *clut);
GammaTblPtr VT_GammaGet(VTDevice *device);
int32_t VT_GammaSet(VTDevice *device, GammaTblPtr table);
GammaTblPtr VT_GammaCopy(VTDevice *device, void *ref);
void VT_GammaFree(VTDevice *device, GammaTblPtr table);
void VT_GammaBlend(VTDevice *device, void *outRef, void *fromRef, void *toRef, ULong num, ULong den);
void VT_GammaFill(VTDevice *device, void *ref, const VTColor *color);
int32_t VT_DeviceModes(VTDevice *device);
int32_t VT_DMCurrentMode(VTDevice *device, VTMode *mode);
int32_t VT_DMSetMode(VTDevice *device, VTMode *mode);

#endif
