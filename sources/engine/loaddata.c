// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* the data files, the object data and strings, the preferences and the pilot file */
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>

#include "gameconst.h"
#include "piratedcodes.h"
#include "gametypes.h"
#include "render.h"
#include "crashlog.h"
#include "player.h"
#include "dialogs.h"
#include "game.h"
#include "gameutil.h"
#include "stellar.h"
#include "burger.h"
#include "macport.h"
#include "resources.h"
#include "cefix.h"
#include "sound.h"
#include "ships.h"
#include "ai.h"
#include "shipobj.h"
#include "missions.h"
#include "space.h"
#include "pilotfile.h"
#include "endianswap.h"
#include "../mac/include/rt3_ev_nova.h"

/* each resource type's record as the file has it, and its handle */
SpobRes stellarFileData;
SpobRes **stellarFileHand;
SystRes systemFileData;
SystRes **systemFileHand;
ShipRes shipClassFileData;
ShipRes **shipClassFileHand;
WeapRes weaponFileData;
WeapRes **weaponFileHand;
OutfRes outfitSystemFileData;
OutfRes **outfitSystemFileHand;
DudeRes dudeFileData;
DudeRes **dudeFileHand;
GovtRes govtFileData;
GovtRes **govtFileHand;
PersRes personFileData;
PersRes **personFileHand;
OopsRes disasterFileData;
OopsRes **disasterFileHand;
NebuRes nebulaFileData;
NebuRes **nebulaFileHand;
BoomRes boomFileData;
BoomRes **boomFileHand;
FletRes fleetFileData;
FletRes **fleetFileHand;
JunkRes junkFileData;
JunkRes **junkFileHand;
unsigned char textFileData[8192];
DescRes **textFileHand;
CronRes cronFileData;
CronRes **cronFileHand;
RoidRes asteroidFileData;
RoidRes **asteroidFileHand;
RankRes rankFileData;
RankRes **rankFileHand;
CharRes charFileData;
CharRes **charFileHand;
IntfRes intfFileData;
IntfRes **intfFileHand;
ColrRes colorFileData;
ColrRes **colorFileHand;
Boolean verboseLoadSprites;
Boolean noSavePilotFiles;
Boolean noUpdatePilotData;
CGrafPtr newCGrafPortPtr;
Handle maskPortCTable;
#if TARGET_OS_MAC
Handle facePortCTable;
PicHandle facesPic;
PicHandle masksPic;
#endif
PilotRec **playerFileHand;
PilotRec2 **altPlayerFileHand;
PrefsRecord **prefsFileHand;
#if TARGET_OS_MAC && NOVA_VER <= 10010
short gPrefsRefNum;
#endif
short pilotResNum;
short dataFileIDCode;
short dataFileRef[3];
short musicFileRef;
short soundFileRef;
short spriteFileRef[2];
#if !TARGET_OS_MAC
char pilotsFolder[2048];
char prefsFolder[2048];
#elif NOVA_VER <= 10010
short prefsVRefNum;
short pilotsVRefNum;
int32_t prefsDirID;
int32_t pilotsDirID;
#else
FSRef pilotsFolder;
FSRef pluginsFolder;
FSRef novaFilesFolder;
FSRef prefsFolder;
short prefResNum;
short titleFileRef;
#endif

#define ClampRGB(c) \
    if ((c).red > 0xffff) (c).red = 0xffff; \
    if ((c).green > 0xffff) (c).green = 0xffff; \
    if ((c).blue > 0xffff) (c).blue = 0xffff

#define kGameStrCount  396 /* strings in STR# 2002 */

/* kFilenameStrList */
#define kStrPrefsFile        1
#define kStrPilotsFolder     3
#define kStrLastPilot        4

/* kRuntimeErrorStrList */
#define kStrBadChecksum      7
#define kAlertNoPilotsFolder 29
#define kAlertNoNovaFiles    30
#define kAlertNoPlugIns      31
#define kAlertOldPrefs       32      /* deleted, the defaults are taken */
#define kAlertOldPrefsStay   33
#define kAlertPilotVersion   34
#define kAlertPilotCorrupt   35

#define kLdefRed 0
#define kLdefGreen 1
#define kLdefBlue 2

#if TARGET_OS_MAC
#include "../mac/include/macengine.h"
/* a pilot file's type 'Np' 0x95 'L' and the game's creator 'N' 0x9a 'v' 0x8a (MacRoman) */
#define kPilotFileType 0x4e70954c
#define kNovaCreator 0x4e9a768a
extern OSErr MyOpenDocument(const FSSpec *defaultSpec, FSSpec *outSpec);
FSRef *novaSupportFolder = NULL;
#endif

#if TARGET_OS_MAC
#if NOVA_VER > 10010
/* asks for the EV Nova support folder, offering Application Support/EV Nova (created if missing) */
// MAC: _SelectNovaSupport i386 0x0007111e ppc 0x00079b80
void SelectNovaSupport(void)
{
    FSRef novaRef;
    FSRef asupRef;
    HFSUniStr255 uniName;
    NavDialogCreationOptions options;
    AEDesc defaultLocation;
    NavDialogRef dialog;
    Size actualSize;
    NavReplyRecord reply;
    OSErr err;
    DescType actualType;
    AEKeyword keyword;
    int32_t count;

    if (FSFindFolder(kUserDomain, kApplicationSupportFolderType, kCreateFolder, &asupRef) != noErr)
        return;
    HFSNameGetUnicodeName("\pEV Nova", kTextEncodingUnknown, &uniName);
    if (FSMakeFSRefUnicode(&asupRef, uniName.length, uniName.unicode, kTextEncodingUnknown,
                           &novaRef) != noErr)
        FSCreateDirectoryUnicode(&asupRef, uniName.length, uniName.unicode, kFSCatInfoNone, NULL,
                                 &novaRef, NULL, NULL);
    err = NavGetDefaultDialogCreationOptions(&options);
    if (err != noErr)
        return;
    options.optionFlags |= kNavNoTypePopup | kNavSelectDefaultLocation;
    if (AECreateDesc(typeFSRef, &novaRef, sizeof(FSRef), &defaultLocation) != noErr)
        return;
    err = NavCreateChooseFolderDialog(&options, NULL, NULL, NULL, &dialog);
    if (err == noErr) {
        NavCustomControl(dialog, kNavCtlSetLocation, &defaultLocation);
        NavDialogRun(dialog);
        err = NavDialogGetReply(dialog, &reply);
        if (err == noErr && reply.validRecord
            && AECountItems(&reply.selection, &count) == noErr && count == 1) {
            novaSupportFolder = malloc(sizeof(FSRef));
            AEGetNthPtr(&reply.selection, 1, typeFSRef, &keyword, &actualType, novaSupportFolder,
                        sizeof(FSRef), &actualSize);
        }
        NavDialogDispose(dialog);
    }
    AEDisposeDesc(&defaultLocation);
}
#endif
#endif

// FUNCTION: EVNOVA 0x004bd0c0
// MAC: _InitDataFiles i386 0x0007138b ppc 0x00079dc4
void InitDataFiles(void)
{
#if !TARGET_OS_MAC
    char name[kPrefStringMax];

#elif NOVA_VER <= 10010
    Str255 name;

    gARef = CurResFile();
#else
    FSRef asupRef;
    FSRef ref;
    Str255 unusedName;
    Str255 name;
    HFSUniStr255 uniName;
    CFURLRef url;
    CFURLRef filesURL;
    int32_t err;
    int32_t count;

    url = CFBundleCopyResourceURL(CFBundleGetMainBundle(), CFSTR("Nova-DF"), CFSTR("rsrc"), NULL);
    if (url != NULL) {
        CFURLGetFSRef(url, &ref);
        gARef = EVOpenResourceFile(&ref, 1);
        UseResFile(gARef);
        CFRelease(url);
    }
#endif
    noSavePilotFiles = EVBugResourceFieldTest(kEBugNoPilotFiles);
    noUpdatePilotData = EVBugResourceFieldTest(kEBugNoPilotUpdate);
#if !TARGET_OS_MAC
    GetIniIndString(name, kFilenameStrList, kStrPilotsFolder);
#ifdef CEFIX /* F07.07 */
    strcpy(pilotsFolder, "");
#else
    strcpy(pilotsFolder, "9:"); /* BurgerLib's folder numbers: 9: that of the game, @: the preferences */
#endif
    strcat(pilotsFolder, name);
    strcat(pilotsFolder, ":");
    strcpy(prefsFolder, "@:");
#elif NOVA_VER <= 10010
    GetIndString(name, kFilenameStrList, kStrPilotsFolder);
    GetSubfolderOfFile(gARef, name, &pilotsDirID, &pilotsVRefNum);
    FindFolder(kOnSystemDisk, kPreferencesFolderType, kCreateFolder, &prefsVRefNum, &prefsDirID);
#else
    if (novaSupportFolder == NULL) {
        GetIndString(unusedName, kFilenameStrList, kStrPilotsFolder);
        if (FSFindFolder(kUserDomain, kApplicationSupportFolderType, kCreateFolder, &asupRef) != noErr)
            return;
        novaSupportFolder = malloc(sizeof(FSRef));
        HFSNameGetUnicodeName("\pEV Nova", kTextEncodingUnknown, &uniName);
        if (FSMakeFSRefUnicode(&asupRef, uniName.length, uniName.unicode, kTextEncodingUnknown,
                               novaSupportFolder) != noErr)
            FSCreateDirectoryUnicode(&asupRef, uniName.length, uniName.unicode, kFSCatInfoNone, NULL,
                                     novaSupportFolder, NULL, NULL);
    }
    GetIndString(name, kFilenameStrList, kStrPilotsFolder);
    HFSNameGetUnicodeName(name, kTextEncodingUnknown, &uniName);
    if (FSMakeFSRefUnicode(novaSupportFolder, uniName.length, uniName.unicode, kTextEncodingUnknown,
                           &pilotsFolder) != noErr)
        FSCreateDirectoryUnicode(novaSupportFolder, uniName.length, uniName.unicode, kFSCatInfoNone,
                                 NULL, &pilotsFolder, NULL, NULL);
    HFSNameGetUnicodeName("\pPlug-Ins", kTextEncodingUnknown, &uniName);
    if (FSMakeFSRefUnicode(novaSupportFolder, uniName.length, uniName.unicode, kTextEncodingUnknown,
                           &pluginsFolder) != noErr)
        FSCreateDirectoryUnicode(novaSupportFolder, uniName.length, uniName.unicode, kFSCatInfoNone,
                                 NULL, &pluginsFolder, NULL, NULL);
    HFSNameGetUnicodeName("\pNova Files", kTextEncodingUnknown, &uniName);
    err = FSMakeFSRefUnicode(novaSupportFolder, uniName.length, uniName.unicode,
                             kTextEncodingUnknown, &novaFilesFolder);
    count = 0;
    if (shipClass[gameIsRegisteredIndex].registered != 0)
        count = CountEVPlugins(novaFilesFolder, kAnyPluginType);
    if (err != noErr || count == 0) {
        url = CFBundleCopyResourcesDirectoryURL(CFBundleGetMainBundle());
        if (url != NULL) {
            filesURL = CFURLCreateCopyAppendingPathComponent(kCFAllocatorDefault, url,
                                                             CFSTR("Nova Files"), true);
            if (filesURL != NULL) {
                if (CFURLGetFSRef(filesURL, &novaFilesFolder))
                    OpenEVPlugins(novaFilesFolder, kAnyPluginType);
                CFRelease(filesURL);
            }
            CFRelease(url);
        }
    } else
        OpenEVPlugins(novaFilesFolder, kAnyPluginType);
#endif
    lastIntfResourceID = -1;
}

#if TARGET_OS_MAC
#define kNovaFilesFolder "\pNova Files"
#if NOVA_VER > 10010
#define kPlugInsFolder   "\pPlug-Ins"
#else
#define kPlugInsFolder   "\pNova Plug-Ins"
#endif
#elif NOVA_VER <= 10006
#define kNovaFilesFolder "9:Nova Files"
#define kPlugInsFolder   "9:Nova Plug-Ins"
#else
#define kNovaFilesFolder "Nova Files"
#define kPlugInsFolder   "Nova Plug-Ins"
#endif

// FUNCTION: EVNOVA 0x004bd160
// MAC: _OpenDataFiles i386 0x00076a76 ppc 0x0007f85c
void OpenDataFiles(void)
{
#if !TARGET_OS_MAC
    char name[kPrefStringMax];
    char path[2048];
#if NOVA_VER > 10006
    unsigned char str[kPrefStringMax];
#endif
    Handle h;
    short count;
#elif NOVA_VER <= 10010
    Str255 alertText;
    Str255 name;
    short count;
    short vRefNum;
    int32_t dirID;
    FSSpec spec;
    OSErr err;
    Str255 path;
#if NOVA_VER > 10002
    Handle h;
#endif
#if !TARGET_API_MAC_CARBON
    SFTypeList types;
#endif
#else
    Handle h;
    short count;
#endif

#if !TARGET_OS_MAC
    GetIniIndString(name, kFilenameStrList, kStrPilotsFolder);
#ifdef CEFIX /* F07.08 */
    strcpy(path, "");
#else
    strcpy(path, "9:");
#endif
    strcat(path, name);
    if (CreateDirectoryPath(path) != 0) {
        FadeScreenIn();
        NoteRuntimeError(str, kAlertNoPilotsFolder);
        exit(0);
    }
#elif NOVA_VER <= 10010
    err = HGetVol(alertText, &vRefNum, &dirID);
    if (err == noErr) {
        GetIndString(name, kFilenameStrList, kStrPilotsFolder);
        path[1] = ':';
        path[0] = name[0] + 1;
        for (count = 1; count <= name[0]; count++)
            path[count + 1] = name[count];
        err = FSMakeFSSpec(vRefNum, 0, path, &spec);
        if (err != noErr) {
            DirCreate(0, 0, name, &dirID);
            err = FSMakeFSSpec(vRefNum, 0, path, &spec);
            if (err != noErr) {
                FadeScreenIn();
                NoteRuntimeError(alertText, kAlertNoPilotsFolder);
                ExitToShell();
            }
        }
    }
#endif

#if TARGET_OS_MAC && NOVA_VER <= 10010 && !TARGET_API_MAC_CARBON
    types[0] = kNovaDataFileType;
#endif
#if NOVA_VER > 10001
    crashlog_print("opening files in ");
#if TARGET_OS_MAC
    crashlog_print_pstr(kNovaFilesFolder);
#else
    crashlog_print(kNovaFilesFolder);
#endif
    crashlog_print(" folder:\n");
#endif
#if !TARGET_OS_MAC
#if NOVA_VER <= 10006
    if (OpenEVPlugins(kNovaFilesFolder, "rez") != 0) {
        CreateDirectoryPath(kNovaFilesFolder);
        if (OpenEVPlugins(kNovaFilesFolder, "rez") != 0) {
#else
    if (OpenEVPlugins(kNovaFilesFolder, ".rez", NULL) != 0) {
#ifdef CEFIX /* F07.09-10 */
        if (CE_OpenNovaFilesFallback(kNovaFilesFolder, ".rez", NULL) != 0) {
#else
        CreateDirectoryPath(kNovaFilesFolder);
        if (OpenEVPlugins(kNovaFilesFolder, ".rez", NULL) != 0) {
#endif
#endif
            FadeScreenIn();
            NoteRuntimeError(str, kAlertNoNovaFiles);
            exit(0);
        }
    }
#elif NOVA_VER <= 10010
#if NOVA_VER > 10004
    err = OpenEVPlugins(gARef, kNovaFilesFolder, kAnyPluginType, crashlog_get_file());
#else
    err = OpenEVPlugins(gARef, kNovaFilesFolder, kAnyPluginType);
#endif
    if (err != noErr) {
        DirCreate(0, 0, kNovaFilesFolder, &dirID);
#if NOVA_VER > 10004
        err = OpenEVPlugins(gARef, kNovaFilesFolder, kAnyPluginType, crashlog_get_file());
#else
        err = OpenEVPlugins(gARef, kNovaFilesFolder, kAnyPluginType);
#endif
        if (err != noErr) {
            FadeScreenIn();
            NoteRuntimeError(alertText, kAlertNoNovaFiles);
            ExitToShell();
        }
    }
#endif

    if (IS_REGISTERED()) {
#if NOVA_VER > 10001
        if (pluginCount > 0) {
            crashlog_print("opening files in ");
#if TARGET_OS_MAC
            crashlog_print_pstr(kPlugInsFolder);
#else
            crashlog_print(kPlugInsFolder);
#endif
            crashlog_print(" folder:\n");
        }
#endif
#if !TARGET_OS_MAC
#if NOVA_VER <= 10006
        if (OpenEVPlugins(kPlugInsFolder, "rez") != 0) {
            CreateDirectoryPath(kPlugInsFolder);
            if (OpenEVPlugins(kPlugInsFolder, "rez") != 0) {
#else
#ifdef CEFIX /* F07.11 */
        if (CE_OpenPlugInsFallback(kPlugInsFolder, ".rez", NULL) != 0) {
#else
        if (OpenEVPlugins(kPlugInsFolder, ".rez", NULL) != 0) {
#endif
            CreateDirectoryPath(kPlugInsFolder);
            if (OpenEVPlugins(kPlugInsFolder, ".rez", NULL) != 0) {
#endif
                FadeScreenIn();
                NoteRuntimeError(str, kAlertNoPlugIns);
                exit(0);
            }
        }
#elif NOVA_VER <= 10010
#if NOVA_VER > 10004
        err = OpenEVPlugins(gARef, kPlugInsFolder, kPlugInFileType, crashlog_get_file());
#else
        err = OpenEVPlugins(gARef, kPlugInsFolder, kPlugInFileType);
#endif
        if (err != noErr) {
            DirCreate(0, 0, kPlugInsFolder, &dirID);
#if NOVA_VER > 10004
            err = OpenEVPlugins(gARef, kPlugInsFolder, kPlugInFileType, crashlog_get_file());
#else
            err = OpenEVPlugins(gARef, kPlugInsFolder, kPlugInFileType);
#endif
            if (err != noErr) {
                FadeScreenIn();
                NoteRuntimeError(alertText, kAlertNoPlugIns);
                ExitToShell();
            }
        }
#else
        OpenEVPlugins(pluginsFolder, kPlugInFileType);
#endif
    }

#if NOVA_VER > 10002
    if (crashlog_isactive()) {
        h = GetResource(kStringListType, kGameStrList);
        if (h != NULL) {
#if TARGET_OS_MAC
            HLock(h);
            BlockMove(*h, &count, sizeof(short));
            HUnlock(h);
            HPurge(h);
#elif NOVA_VER <= 10006
            count = SwapShort(((StringListRec *)*h)->count);
#else
            count = SwapEndianShort(&((StringListRec *)*h)->count);
#endif
            ReleaseResource(h);
            if (count != kGameStrCount) {
                crashlog_print("warning: STR# resource ");
                crashlog_print_num(kGameStrList);
                crashlog_print(" is missing strings (");
                crashlog_print_num(kGameStrCount - count);
                crashlog_print(")\n");
            }
        }
    }
#endif
}

/* the port keeps its resources in memory */
#if TARGET_OS_MAC
#define ResourceNoPurge(h) HNoPurge(h)
#define ResourcePurge(h) HPurge(h)
#else
#define ResourceNoPurge(h)
#define ResourcePurge(h)
#endif
/* up to 1.0.10 the intro music is served between resource loads */
#if NOVA_VER > 10010
#define LoadingIntroMusic()
#else
#define LoadingIntroMusic() HandleIntroMusic(0)
#endif

#define UnpackColor(rgb, packed) \
    { \
        (rgb).red = (((packed) >> 16) & 0xff) * 256; \
        (rgb).green = (((packed) >> 8) & 0xff) * 256; \
        (rgb).blue = ((packed) & 0xff) * 256; \
    }

/* all of the game's resources into its tables */
// FUNCTION: EVNOVA 0x004bd3c0
// MAC: _LoadObjectData i386 0x000771b0 ppc 0x00080100
void LoadObjectData(void)
{
    short i;
    short j;
    short n;
    short m;
    short hits;
    short found;
    short count;
    short k;
    short gunTally, turretTally;
    short maxGuns, maxTurrets;
#if NOVA_VER <= 10006
    float factor, base;
#else
    float base, factor;
#endif
    int32_t mass, sum;
#if NOVA_VER > 10010
    ColorSearchUPP colorSearch;
#endif
    short mountID[kShipMounts];
    short mountCount[kShipMounts];
    Boolean used[kMaxStellars];
    unsigned char name[256];
    short resID;
    short mountAmmo[kShipMounts];
    uint32_t resType;
    RGBColor rgb;
    RGBColor shade;
#if NOVA_VER <= 10001
    short savedResFile;
#endif

    if (EVBugResourceFieldTest(kEBugNoObjects))
        return;
    SWSetPortToWindow(gSpriteWorld);

    /* spöb: stellar objects */
    found = 0;
    count = CountResources(kSpobType);
#if NOVA_VER > 10004
    if (count == 0)
        crashlog("warning: no " kSpobResName " resources found");
#endif
    for (i = 0; i < kMaxStellars; i++) {
        stellarData[i].loaded = 0;
        stellarFileHand = (SpobRes **)GetResource(kSpobType, i + kFirstResourceID);
        if (stellarFileHand != NULL) {
            LockAHandle((Handle)stellarFileHand);
            ResourceNoPurge((Handle)stellarFileHand);
            found++;
            GetResInfo((Handle)stellarFileHand, &resID, &resType, name);
            TrimResourceName(name);
            strncpy(stellarData[i].name, (char *)name, 31);
            stellarData[i].pos.h = (*stellarFileHand)->xPos;
            stellarData[i].pos.v = (*stellarFileHand)->yPos;
            stellarData[i].type = (*stellarFileHand)->type;
            stellarData[i].flags = (*stellarFileHand)->flags;
            stellarData[i].flags2 = (*stellarFileHand)->flags2;
            stellarData[i].govt = (*stellarFileHand)->govt;
            stellarData[i].minStatus = (*stellarFileHand)->minStatus;
            stellarData[i].techLevel = (*stellarFileHand)->techLevel;
            stellarData[i].custPicID = (*stellarFileHand)->custPicID;
            stellarData[i].custSndID = (*stellarFileHand)->custSndID;
            stellarData[i].landingFee = (*stellarFileHand)->fee;
            stellarData[i].gravity = (*stellarFileHand)->gravity;
            stellarData[i].weapon = (*stellarFileHand)->weapon;
            if (stellarData[i].govt >= kFirstResourceID)
                stellarData[i].govt -= kFirstResourceID;
            else
                stellarData[i].govt = -1;
            stellarData[i].strength = (*stellarFileHand)->strength;
            stellarData[i].strengthLeft = stellarData[i].strength;
            stellarData[i].deadType = (*stellarFileHand)->deadType;
            stellarData[i].deadDays = (*stellarFileHand)->deadTime;
            stellarData[i].deadDaysLeft = 0;
            stellarData[i].explodType = (*stellarFileHand)->explodType;
            if (stellarData[i].explodType < 0)
                stellarData[i].explodType = -1;
            if (stellarData[i].deadType < 0 || stellarData[i].deadType >= kMasterStellarSprites)
                stellarData[i].deadType = stellarData[i].type;
            strcpy(stellarData[i].onDestroy, (*stellarFileHand)->onDestroy);
            strcpy(stellarData[i].onRegen, (*stellarFileHand)->onRegen);
            for (j = 0; j < 3; j++)
                stellarData[i].specialTech[j] = (*stellarFileHand)->specialTech[j];
            for (j = 0; j < 5; j++)
                stellarData[i].specialTech[j + 3] = (*stellarFileHand)->specialTech2[j];
            stellarData[i].loaded = 1;
            stellarData[i].prepared = 1;
            stellarData[i].dominated = 0;
            stellarData[i].tribute = (*stellarFileHand)->tribute;
            if (stellarData[i].tribute <= 0)
                stellarData[i].tribute = stellarData[i].techLevel * 1000;
            stellarData[i].defCount = (*stellarFileHand)->defCount;
            stellarData[i].defenseDude = (*stellarFileHand)->defenseDude;
            stellarData[i].animDelay = (*stellarFileHand)->animDelay;
            stellarData[i].frame0Bias = (*stellarFileHand)->frame0Bias;
            for (j = 0; j < kSpobHyperLinks; j++) {
                stellarData[i].hyperLinks[j] = (*stellarFileHand)->hyperLink[j];
                if (stellarData[i].hyperLinks[j] >= kFirstResourceID)
                    stellarData[i].hyperLinks[j] -= kFirstResourceID;
                else
                    stellarData[i].hyperLinks[j] = -1;
            }
            if (stellarData[i].defCount > kDefWaveEncoded) {
                if (stellarData[i].defCount > kDefWaveEncodedMany)
                    stellarData[i].defShipsLeft = stellarData[i].defCount / kDefWaveModulus
                                                 - kDefWaveEncodedMany / kDefWaveModulus;
                else
                    stellarData[i].defShipsLeft = stellarData[i].defCount / kDefWaveModulus
                                                 - kDefWaveEncoded / kDefWaveModulus;
            } else
                stellarData[i].defShipsLeft = stellarData[i].defCount;
            if (stellarData[i].defenseDude >= kFirstResourceID)
                stellarData[i].defenseDude -= kFirstResourceID;
            else
                stellarData[i].defenseDude = -1;
            if (stellarData[i].techLevel < 0)
                stellarData[i].techLevel = 0;
            strcpy(stellarData[i].onDominate, (*stellarFileHand)->onDominate);
            strcpy(stellarData[i].onRelease, (*stellarFileHand)->onRelease);
            if (stellarData[i].weapon >= kFirstResourceID)
                stellarData[i].weapon -= kFirstResourceID;
            else
                stellarData[i].weapon = -1;
            AdjustHandleSize((Handle)stellarFileHand, sizeof(SpobRes));
            UnlockAHandle((Handle)stellarFileHand);
            ResourcePurge((Handle)stellarFileHand);
            ReleaseResource((Handle)stellarFileHand);
            if (SpobCanLand(&stellarData[i]) && !SpobIsHyperOrWorm(&stellarData[i]) &&
                crashlog_isactive()) {
                if (stellarData[i].custPicID >= kFirstResourceID) {
                    if (!ResourceExists(kPictType, stellarData[i].custPicID)) {
                        LogNamedWarning((StringPtr)stellarData[i].name, i,
                                        "custom landing picture not found\n");
                    }
                } else {
                    if (!ResourceExists(kPictType, stellarData[i].type + kLandingPictBase)) {
                        LogNamedWarning((StringPtr)stellarData[i].name, i,
                                        "lacks landing picture for stellar type\n");
                    }
                }
                if (!ResourceExists(kDescType, i + kFirstResourceID)) {
                    LogNamedWarning((StringPtr)stellarData[i].name, i, "lacks landing description\n");
                }
                if (SpobHasBar(&stellarData[i]) &&
                    !ResourceExists(kDescType, i + kBarDescBase)) {
                    LogNamedWarning((StringPtr)stellarData[i].name, i, "has a bar but no bar description\n");
                }
            }
            LoadingIntroMusic();
        } else {
            stellarData[i].loaded = 0;
            stellarData[i].prepared = 0;
        }
        if (found >= count)
            break;
    }
    if (!gameLoaded)
        IterateInGameEventLoop(10);

    /* sÿst: systems */
#if NOVA_VER <= 10001
    savedResFile = CurResFile(); /* unused */
#endif
    found = 0;
    count = CountResources(kSystType);
#if NOVA_VER > 10004
    if (count == 0)
        crashlog("warning: no " kSystResName " resources found");
#endif
    for (i = 0; i < kMaxSystems; i++) {
        systemData[i].loaded = 0;
        systemData[i].prepared = 0;
        systemData[i].govt = -32767;
        for (j = 0; j < kMaxSystemLinks; j++)
            systemData[i].links[j] = -1;
        systemFileHand = (SystRes **)GetResource(kSystType, i + kFirstResourceID);
        if (systemFileHand != NULL) {
            LockAHandle((Handle)systemFileHand);
            ResourceNoPurge((Handle)systemFileHand);
            found++;
            GetResInfo((Handle)systemFileHand, &resID, &resType, name);
            TrimResourceName(name);
            strncpy((char *)systemData[i].name, (char *)name, 31);
            systemData[i].loaded = 1;
            systemData[i].prepared = 1;
            for (j = 0; j < kSystemDudes; j++) {
                systemData[i].dudeTypes[j] = (*systemFileHand)->dudeTypes[j];
                systemData[i].dudeProbs[j] = (*systemFileHand)->probs[j];
            }
            systemData[i].avgShips = (*systemFileHand)->avgShips;
            systemData[i].govt = (*systemFileHand)->govt;
            systemData[i].message = (*systemFileHand)->message;
            systemData[i].asteroidCount = (*systemFileHand)->asteroids;
            systemData[i].interference = (*systemFileHand)->interference;
            if (systemData[i].asteroidCount > 0) {
                systemData[i].asteroidCount *=
                    (GetCWindowPortRect((WindowRef)gWind)->right -
                             GetCWindowPortRect((WindowRef)gWind)->left) / 640.0;
                if (systemData[i].asteroidCount > kMaxAsteroids)
                    systemData[i].asteroidCount = kMaxAsteroids;
            } else {
                systemData[i].asteroidCount = 0;
            }
            systemData[i].astTypes = (*systemFileHand)->astTypes;
            systemData[i].pos.h = (*systemFileHand)->xPos;
            systemData[i].pos.v = (*systemFileHand)->yPos;
            if (systemData[i].govt >= kFirstResourceID && systemData[i].govt < kFirstResourceID + kMaxGovts)
                systemData[i].govt -= kFirstResourceID;
            else
                systemData[i].govt = -1;
            UnpackColor(systemData[i].rgb, (*systemFileHand)->bkgndColor);
            if (gSpriteWorld->pixelDepth == 8) {
                systemData[i].mapPixel = Color2Index(&systemData[i].rgb);
            } else {
                systemData[i].rgb.red &= 0xfc00;
                systemData[i].rgb.green &= 0xfc00;
                systemData[i].rgb.blue &= 0xfc00;
                systemData[i].mapPixel = ((((systemData[i].rgb.red + 0x801) >> 11) << 10) & 0x7c00) |
                                ((((systemData[i].rgb.green + 0x801) >> 11) << 5) & 0x3e0) |
                                (((systemData[i].rgb.blue + 0x801) >> 11) & 0x1f);
            }
            systemData[i].murk = (*systemFileHand)->murk;
            if (systemData[i].murk > 100)
                systemData[i].murk = 100;
#if NOVA_VER <= 10001
            if (systemData[i].murk < 8)
                systemData[i].murk = 0;
#else
            else if (systemData[i].murk < 8 && systemData[i].murk > 0)
                systemData[i].murk = 0;
            else if (systemData[i].murk < 0)
                systemData[i].murk = -1;
#endif
            k = 0; /* valid dude prob total */
            systemData[i].fleetCount = 0;
            systemData[i].fleetProbTotal = 0;
            for (j = 0; j < kSystemDudes; j++) {
                if (systemData[i].dudeTypes[j] >= kFirstResourceID
                    && systemData[i].dudeTypes[j] < kFirstResourceID + kMaxDudes) {
                    systemData[i].dudeTypes[j] -= kFirstResourceID;
                    k += systemData[i].dudeProbs[j];
                } else {
                    if (systemData[i].dudeTypes[j] <= -kFirstResourceID
                        && systemData[i].dudeTypes[j] > -(kFirstResourceID + kMaxFleets)) {
                        /* negative dude entries reference fleets */
                        systemData[i].fleets[systemData[i].fleetCount] = abs(systemData[i].dudeTypes[j])
                            - kFirstResourceID;
                        systemData[i].fleetProbs[systemData[i].fleetCount] = systemData[i].dudeProbs[j];
                        systemData[i].fleetCount++;
                        systemData[i].fleetProbTotal += systemData[i].dudeProbs[j];
                    }
                    systemData[i].dudeTypes[j] = -1;
                    systemData[i].dudeProbs[j] = 0;
                }
            }
            if (k != 100 && k > 0) {
                for (j = 0; j < kSystemDudes; j++)
                    systemData[i].dudeProbs[j] *= 100.0 / (float)k;
            }
            for (j = 0; j < kMaxSystemLinks; j++) {
                if ((*systemFileHand)->con[j] >= kFirstResourceID
                    && (*systemFileHand)->con[j] < kFirstResourceID + kMaxSystems)
                    systemData[i].links[j] = (*systemFileHand)->con[j] - kFirstResourceID;
                else
                    systemData[i].links[j] = -1;
            }
            for (j = 0; j < kNavSlots; j++) {
                if ((*systemFileHand)->nav[j] >= kFirstResourceID
                    && (*systemFileHand)->nav[j] < kFirstResourceID + kMaxStellars) {
                    systemData[i].navDefault[j] = (*systemFileHand)->nav[j] - kFirstResourceID;
                    if (!stellarData[systemData[i].navDefault[j]].prepared) {
                        crashlog_print("warning: ignoring reference to nonexistent stellar ID ");
                        crashlog_print_num(systemData[i].navDefault[j] + kFirstResourceID);
                        LogResource(" in system ", systemData[i].name, i);
                        crashlog_print(")\n");
                        systemData[i].navDefault[j] = -1;
                    }
                } else {
                    systemData[i].navDefault[j] = -1;
                }
            }
            for (j = 0; j < kSystemPersons; j++) {
                systemData[i].persons[j] = (*systemFileHand)->person[j];
                systemData[i].persProbs[j] = (*systemFileHand)->personProb[j];
                if (systemData[i].persons[j] >= kFirstResourceID
#if NOVA_VER <= 10002
                    && systemData[i].persons[j] < kFirstResourceID + kMaxPersons)
#else
                    && systemData[i].persons[j] < kFirstResourceID + kMaxPersons - 1)
#endif
                    systemData[i].persons[j] -= kFirstResourceID;
                else
                    systemData[i].persons[j] = -1;
                if (systemData[i].persProbs[j] < 0)
                    systemData[i].persProbs[j] = 0;
                if (systemData[i].persProbs[j] > 100)
                    systemData[i].persProbs[j] = 100;
            }
            systemData[i].reinforceFleet = (*systemFileHand)->reinfFleet;
            systemData[i].reinforceTime = (*systemFileHand)->reinfTime;
            systemData[i].reinforceInterval = (*systemFileHand)->reinfInterval;
            if (systemData[i].reinforceFleet >= kFirstResourceID) {
                systemData[i].reinforceFleet -= kFirstResourceID;
                if (systemData[i].reinforceInterval < 1)
                    systemData[i].reinforceInterval = 1;
            } else {
                systemData[i].reinforceFleet = -1;
            }
            systemData[i].reinforceTimer = 0;
            systemData[i].reinforceDaysLeft = 0;
            strcpy(systemData[i].visibility, (*systemFileHand)->visibility);
            AdjustHandleSize((Handle)systemFileHand, sizeof(SystRes));
            UnlockAHandle((Handle)systemFileHand);
            ResourcePurge((Handle)systemFileHand);
            ReleaseResource((Handle)systemFileHand);
            LoadingIntroMusic();
        } else {
            strcpy(systemData[i].visibility, "");
        }
        if (found >= count)
            break;
    }
    if (!gameLoaded)
        IterateInGameEventLoop(10);

    /* co-location chains: systems sharing a map position form linked groups */
    for (i = 0; i < kMaxSystems; i++) {
        systemData[i].colocGroup = -1;
        systemData[i].colocNext = -1;
    }
    for (i = 0; i < kMaxSystems; i++) {
        if (systemData[i].loaded && systemData[i].colocGroup == -1) {
            n = i;
            systemData[i].colocGroup = i;
            for (j = 0; j < kMaxSystems; j++) {
                if (systemData[j].loaded &&
                    systemData[j].pos.h == systemData[i].pos.h &&
                    systemData[j].pos.v == systemData[i].pos.v &&
                    (systemData[j].colocGroup == -1 || j > i)) {
                    systemData[n].colocNext = j;
                    systemData[j].colocGroup = i;
                    n = j;
                }
            }
        }
    }

    /* drop links to nonexistent systems */
    for (i = 0; i < kMaxSystems; i++) {
        if (systemData[i].prepared) {
            for (j = 0; j < kMaxSystemLinks; j++) {
                if (systemData[i].links[j] != -1) {
                    k = systemData[i].links[j];
                    if (!systemData[k].prepared) {
                        systemData[i].links[j] = -1;
                        LogResource("warning: ignoring link from ", systemData[i].name, i);
                        LogNumber(") to nonexistent system ", k + kFirstResourceID);
                    }
                }
            }
        }
    }

    /* canonicalize links to group leaders, drop self- and duplicate links */
    for (i = 0; i < kMaxSystems; i++) {
        if (systemData[i].prepared) {
            for (j = 0; j < kMaxSystemLinks; j++) {
                if (systemData[i].links[j] != -1) {
                    systemData[i].links[j] = FindFirstCoLocatedSystem(systemData[i].links[j]);
                    if (systemData[i].links[j] == FindFirstCoLocatedSystem(i))
                        systemData[i].links[j] = -1;
                }
            }
            for (j = 0; j < kMaxSystemLinks; j++) {
                if (systemData[i].links[j] != -1) {
                    k = 0;
                    for (n = 0; n <= j; n++)
                        if (systemData[i].links[n] == systemData[i].links[j])
                            k++;
                    if (k > 1)
                        systemData[i].links[j] = -1;
                }
            }
        }
    }

    /* assume implicit reciprocal links */
    for (i = 0; i < kMaxSystems; i++) {
        if (systemData[i].prepared) {
            for (j = 0; j < kMaxSystemLinks; j++) {
                if (systemData[i].links[j] != -1) {
                    k = FindFirstCoLocatedSystem(systemData[i].links[j]);
                    if (k >= 0 && k < kMaxSystems && k != i) {
                        Boolean haveBack = 0;
                        for (n = 0; n < kMaxSystemLinks; n++) {
                            if (systemData[k].links[n] != -1 &&
                                FindFirstCoLocatedSystem(systemData[k].links[n]) ==
                                    FindFirstCoLocatedSystem(i)) {
                                haveBack = 1;
                                break;
                            }
                        }
                        if (!haveBack) {
                            LogResource("warning: assuming implicit reciprocal link from ", systemData[i].name, i);
                            LogResource(") to ", systemData[k].name, k);
                            crashlog_print(")\n");
                            for (n = 0; n < kMaxSystemLinks; n++) {
                                if (systemData[k].links[n] == -1) {
                                    systemData[k].links[n] = FindFirstCoLocatedSystem(i);
                                    break;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    /* orphan stellars: every prepared spob must appear in some navDefault */
    if (crashlog_isactive()) {
        for (i = 0; i < kMaxStellars; i++)
            used[i] = 0;
        for (i = 0; i < kMaxSystems; i++) {
            for (j = 0; j < kNavSlots; j++) {
                if (systemData[i].navDefault[j] >= 0 && systemData[i].navDefault[j] < kMaxStellars)
                    used[systemData[i].navDefault[j]] = 1;
            }
        }
        for (i = 0; i < kMaxStellars; i++) {
            if (stellarData[i].prepared && !used[i]) {
                stellarData[i].loaded = 0;
                stellarData[i].prepared = 0;
                crashlog_print("warning: stellar ");
                if (stellarData[i].name[0] == 0)
                    crashlog_print("\"\"");
                else
                    crashlog_print_pstr((StringPtr)stellarData[i].name);
                crashlog_print(" (");
                crashlog_print_num(i + kFirstResourceID);
                crashlog_print(") does not exist in any system\n");
            }
        }
    }
    if (!gameLoaded)
        IterateInGameEventLoop(10);

    /* oütf: outfit items */
    found = 0;
    count = CountResources(kOutfType);
    for (i = 0; i < kMaxOutfits; i++) {
        outfitSystemFileHand = (OutfRes **)GetResource(kOutfType, i + kFirstResourceID);
        if (outfitSystemFileHand != NULL) {
            found++;
            LockAHandle((Handle)outfitSystemFileHand);
            ResourceNoPurge((Handle)outfitSystemFileHand);
            outfitSystem[i].techLevel = (*outfitSystemFileHand)->techLevel;
            outfitSystem[i].cost = (*outfitSystemFileHand)->cost;
            outfitSystem[i].mass = (*outfitSystemFileHand)->mass;
            outfitSystem[i].modType[0] = (*outfitSystemFileHand)->modType;
            outfitSystem[i].modVal[0] = (*outfitSystemFileHand)->modVal;
            outfitSystem[i].maxCount = (*outfitSystemFileHand)->max;
            outfitSystem[i].itemClass = (*outfitSystemFileHand)->itemClass;
            outfitSystem[i].dispWeight = (*outfitSystemFileHand)->dispWeight;
            outfitSystem[i].scanMask = (*outfitSystemFileHand)->scanMask;
            outfitSystem[i].buyRandom = (*outfitSystemFileHand)->buyRandom;
            if (outfitSystem[i].buyRandom < 0)
                outfitSystem[i].buyRandom = 0;
            if (outfitSystem[i].buyRandom > 100)
                outfitSystem[i].buyRandom = 100;
            outfitSystem[i].govtRestrict = (*outfitSystemFileHand)->require3;
            if ((outfitSystem[i].govtRestrict < ResClassBase(kRestrictToGovt)
                    || outfitSystem[i].govtRestrict >= ResClassBase(kRestrictToGovt) + kMaxGovts) &&
                (outfitSystem[i].govtRestrict < ResClassBase(kRestrictToGovtOrIndep)
                    || outfitSystem[i].govtRestrict >= ResClassBase(kRestrictToGovtOrIndep) + kMaxGovts) &&
                (outfitSystem[i].govtRestrict < ResClassBase(kRestrictNotGovt)
                    || outfitSystem[i].govtRestrict >= ResClassBase(kRestrictNotGovt) + kMaxGovts) &&
                (outfitSystem[i].govtRestrict < ResClassBase(kRestrictNotGovtOrIndep)
                    || outfitSystem[i].govtRestrict >= ResClassBase(kRestrictNotGovtOrIndep) + kMaxGovts))
                outfitSystem[i].govtRestrict = -1;
            strcpy(outfitSystem[i].availability, (*outfitSystemFileHand)->availability);
            strcpy(outfitSystem[i].onPurchase, (*outfitSystemFileHand)->onPurchase);
            strcpy(outfitSystem[i].onSell, (*outfitSystemFileHand)->onSell);
            AdjustHandleSize((Handle)outfitSystemFileHand, sizeof(OutfRes));
            outfitSystem[i].persistent = 0;
            outfitSystem[i].flags = (*outfitSystemFileHand)->flags;
            if (OutfPersistent(&outfitSystem[i]))
                outfitSystem[i].persistent = 1;
            GetResInfo((Handle)outfitSystemFileHand, &resID, &resType, name);
            TrimResourceName(name);
            strncpy((char *)outfitSystem[i].name, (char *)name, 63);
            outfitSystem[i].modType[1] = (*outfitSystemFileHand)->modType2;
            outfitSystem[i].modVal[1] = (*outfitSystemFileHand)->modVal2;
            outfitSystem[i].modType[2] = (*outfitSystemFileHand)->modType3;
            outfitSystem[i].modVal[2] = (*outfitSystemFileHand)->modVal3;
            outfitSystem[i].modType[3] = (*outfitSystemFileHand)->modType4;
            outfitSystem[i].modVal[3] = (*outfitSystemFileHand)->modVal4;
            for (j = 0; j < kOutfMods; j++) {
                if ((outfitSystem[i].modType[j] == kOutfModWeapon ||
                     outfitSystem[i].modType[j] == kOutfModAmmo ||
                     outfitSystem[i].modType[j] == kOutfModFakeID)
                    && outfitSystem[i].modVal[j] >= kFirstResourceID)
                    outfitSystem[i].modVal[j] -= kFirstResourceID;
            }
            outfitSystem[i].contributes[0] = (*outfitSystemFileHand)->contribute1;
            outfitSystem[i].contributes[1] = (*outfitSystemFileHand)->contribute2;
            outfitSystem[i].requires[0] = (*outfitSystemFileHand)->require1;
            outfitSystem[i].requires[1] = (*outfitSystemFileHand)->require2;
            strcpy((char *)outfitShortNames[i], (*outfitSystemFileHand)->shortName);
            strcpy((char *)lcOutfitName[i], (*outfitSystemFileHand)->lcName);
            strcpy((char *)lcPluralOutfitName[i], (*outfitSystemFileHand)->lcPlural);
            CtoPstr((char *)outfitShortNames[i]);
            CtoPstr((char *)lcOutfitName[i]);
            CtoPstr((char *)lcPluralOutfitName[i]);
            UnlockAHandle((Handle)outfitSystemFileHand);
            ResourcePurge((Handle)outfitSystemFileHand);
            ReleaseResource((Handle)outfitSystemFileHand);
            if (outfitSystem[i].buyRandom > 0 && crashlog_isactive()) {
                if (!ResourceExists(kPictType, i + kOutfitPictBase)) {
                    LogNamedWarning(outfitSystem[i].name, i, "lacks outfit picture\n");
                }
                if (!ResourceExists(kDescType, i + kOutfitDescBase)) {
                    LogNamedWarning(outfitSystem[i].name, i, "lacks description\n");
                }
            }
            LoadingIntroMusic();
        } else {
            strcpy(outfitSystem[i].availability, "");
            strcpy(outfitSystem[i].onPurchase, "");
            strcpy(outfitSystem[i].onSell, "");
            outfitSystem[i].techLevel = kOutfTechAbsent;
            outfitSystem[i].mass = 0;
            for (j = 0; j < kOutfMods; j++) {
                outfitSystem[i].modType[j] = 0;
                outfitSystem[i].modVal[j] = 0;
            }
        }
        if (found >= count)
            break;
    }

    /* alias outfits that share a lowercase display name */
    for (i = 0; i < kMaxOutfits; i++) {
        outfitSystem[i].sameNameIndex = i;
        if (outfitSystem[i].techLevel < kOutfTechAbsent) {
            if (lcOutfitName[i][0] != 0) {
                for (j = 0; j < i; j++) {
                    if (outfitSystem[j].techLevel < kOutfTechAbsent &&
                        lcOutfitName[j][0] != 0 && lcOutfitName[i][0] == lcOutfitName[j][0]) {
                        n = 0;
                        while (n < lcOutfitName[i][0] &&
                               lcOutfitName[i][1 + n] == lcOutfitName[j][1 + n])
                            n++;
                        if (n == lcOutfitName[i][0]) {
                            outfitSystem[i].sameNameIndex = j;
                            break;
                        }
                    }
                }
            }
        }
    }
    if (!gameLoaded)
        IterateInGameEventLoop(10);

    /* wëap: weapons */
    found = 0;
    count = CountResources(kWeapType);
#if NOVA_VER > 10004
    for (i = 0; i < kMaxWeapTypes; i++)
        weaponStats[i].guidance = kResAbsent;
#endif
#if NOVA_VER > 10010
    colorSearch = NewColorSearchUPP(ColorSearchProc);
    AddSearch(colorSearch);
#endif
    for (i = 0; i < kMaxWeapTypes; i++) {
        weaponFileHand = (WeapRes **)GetResource(kWeapType, i + kFirstResourceID);
        if (weaponFileHand != NULL) {
            found++;
            LockAHandle((Handle)weaponFileHand);
            ResourceNoPurge((Handle)weaponFileHand);
            weaponStats[i].reload = (*weaponFileHand)->reload;
            weaponStats[i].lifetime = (*weaponFileHand)->count;
            weaponStats[i].damage[kMassDamage] = (*weaponFileHand)->massDmg[0];
            weaponStats[i].damage[kEnergyDamage] = (*weaponFileHand)->massDmg[1];
            weaponStats[i].guidance = (*weaponFileHand)->guidance;
            weaponStats[i].speed100 = (*weaponFileHand)->speed / 100.0;
            weaponStats[i].ammoType = (*weaponFileHand)->ammoType;
            weaponStats[i].graphic = (*weaponFileHand)->graphic;
            weaponStats[i].inaccuracy = (*weaponFileHand)->inaccuracy;
            weaponStats[i].sound = (*weaponFileHand)->sound;
            weaponStats[i].impact = (*weaponFileHand)->impact;
            weaponStats[i].recoil = (*weaponFileHand)->recoil;
            weaponStats[i].explodType = (*weaponFileHand)->explodType;
            weaponStats[i].proxRadius = (*weaponFileHand)->proxRadius;
            weaponStats[i].blastRadius = (*weaponFileHand)->blastRadius;
            weaponStats[i].flags = (*weaponFileHand)->flags;
            weaponStats[i].flags2 = (*weaponFileHand)->flags2;
            weaponStats[i].flags3 = (*weaponFileHand)->flags3;
            weaponStats[i].durability = (*weaponFileHand)->durability;
            weaponStats[i].maxAmmo = (*weaponFileHand)->maxAmmo;
            weaponStats[i].seeker = (*weaponFileHand)->seeker;
            weaponStats[i].ionization = (*weaponFileHand)->ionization;
            weaponStats[i].exitType = (*weaponFileHand)->exitType;
            weaponStats[i].burstCount = (*weaponFileHand)->burstCount;
            weaponStats[i].burstReload = (*weaponFileHand)->burstReload;
            weaponStats[i].guidedTurn = (*weaponFileHand)->guidedTurn * 0.1;
#if NOVA_VER > 10004
            if (weaponStats[i].inaccuracy == -1)
                weaponStats[i].inaccuracy = 0;
#endif
            for (j = 0; j < kJamTypes; j++) {
                weaponStats[i].jamVuln[j] = (*weaponFileHand)->jamVuln[j];
                if (weaponStats[i].jamVuln[j] < 0)
                    weaponStats[i].jamVuln[j] = 0;
                if (weaponStats[i].jamVuln[j] > 100)
                    weaponStats[i].jamVuln[j] = 100;
            }
            if ((*weaponFileHand)->liColor == 0) {
                rgb.red = rgb.green = 0x200;
                rgb.blue = 0xffff;
            } else {
                UnpackColor(rgb, (*weaponFileHand)->liColor);
            }
            ClampRGB(rgb);
            weaponStats[i].ionizeColor = Color2Index(&rgb);
            if (weaponStats[i].burstCount <= 0)
                weaponStats[i].burstCount = -1;
            weaponStats[i].beamLength = (*weaponFileHand)->beamLength;
            weaponStats[i].beamWidth = (*weaponFileHand)->beamWidth;
            weaponStats[i].coronaFalloff = (*weaponFileHand)->falloff;
            weaponStats[i].beamColor = (*weaponFileHand)->beamColor;
            weaponStats[i].coronaColor = (*weaponFileHand)->coronaColor;
            if (weaponStats[i].beamLength > 0 && weaponStats[i].coronaFalloff <= 0)
                weaponStats[i].coronaFalloff = 16;
            weaponStats[i].lightningDensity = (*weaponFileHand)->liCohesive;
            weaponStats[i].lightningAmplitude = (*weaponFileHand)->liAmplitude;
            if (weaponStats[i].lightningDensity > 0) {
                if (weaponStats[i].lightningDensity < 2)
                    weaponStats[i].lightningDensity = 2;
                weaponStats[i].coronaFalloff = 0;
                if (weaponStats[i].beamWidth < 1)
                    weaponStats[i].beamWidth = 1;
                if (weaponStats[i].lightningAmplitude < 1)
                    weaponStats[i].lightningAmplitude = 1;
            }
            weaponStats[i].subCount = (*weaponFileHand)->subCount;
            weaponStats[i].subType = (*weaponFileHand)->subType;
            weaponStats[i].subTheta = (*weaponFileHand)->subTheta;
            weaponStats[i].subLimit = (*weaponFileHand)->subLimit;
#if NOVA_VER > 10004
            if (weaponStats[i].subTheta == -1)
                weaponStats[i].subTheta = 0;
#endif
            if (weaponStats[i].subType >= kFirstResourceID && weaponStats[i].subType < kFirstResourceID
                + kMaxWeapTypes)
                weaponStats[i].subType -= kFirstResourceID;
            else
                weaponStats[i].subType = -1;
            if (weaponStats[i].guidance != kGuidanceBeam && weaponStats[i].guidance != kGuidanceTurretBeam
                && weaponStats[i].guidance != kGuidancePDBeam)
                weaponStats[i].fadeRate = weaponStats[i].coronaFalloff;
            else
                weaponStats[i].fadeRate = 0;
            weaponStats[i].proxSafety = (*weaponFileHand)->proxSafety;
            if (weaponStats[i].subCount <= 0 || weaponStats[i].subType < 0) {
                weaponStats[i].subCount = 0;
                weaponStats[i].subType = -1;
            }
            if (weaponStats[i].guidance == kGuidanceBeam || weaponStats[i].guidance == kGuidanceTurretBeam
                || weaponStats[i].guidance == kGuidancePDBeam) {
                UnpackColor(weaponStats[i].rgbScratch, weaponStats[i].beamColor);
                ClampRGB(weaponStats[i].rgbScratch);
                if (gSpriteWorld->pixelDepth == 16) {
                    weaponStats[i].beamColor = (weaponStats[i].beamColor >> 9) & 0x7c00 |
                                      (weaponStats[i].beamColor >> 6) & 0x3e0 |
                                      (weaponStats[i].beamColor >> 3) & 0x1f;
                    weaponStats[i].coronaColor = (weaponStats[i].coronaColor >> 9) & 0x7c00 |
                                        (weaponStats[i].coronaColor >> 6) & 0x3e0 |
                                        (weaponStats[i].coronaColor >> 3) & 0x1f;
                } else {
                    weaponStats[i].beamColor = Color2Index(&weaponStats[i].rgbScratch);
                    rgb.red = ((weaponStats[i].coronaColor >> 16) & 0xff) << 7;
                    rgb.green = ((weaponStats[i].coronaColor >> 8) & 0xff) << 7;
                    rgb.blue = (weaponStats[i].coronaColor & 0xff) << 7;
                    ClampRGB(rgb);
                    weaponStats[i].coronaColor = Color2Index(&rgb);
                }
            }
            weaponStats[i].hitParticles = (*weaponFileHand)->hitParticles;
            UnpackColor(rgb, (*weaponFileHand)->hitPartColor);
            weaponStats[i].hitPartColor = Color2Index(&rgb);
            weaponStats[i].hitPartLife = (*weaponFileHand)->hitPartLife;
            weaponStats[i].hitPartVel = (*weaponFileHand)->hitPartVel * 0.01;
#if NOVA_VER > 10010
            if (useLegacyRenderingPipeline) {
                if (gSpriteWorld->pixelDepth == 8)
                    weaponStats[i].hitPartLife /= 2;
                else
                    weaponStats[i].hitPartLife /= 2;
            }
#else
            if (gSpriteWorld->pixelDepth == 8)
                weaponStats[i].hitPartLife /= 2;
#endif
            GetResInfo((Handle)weaponFileHand, &resID, &resType, name);
            TrimResourceName(name);
            pstrcpy(weapName[i], name);
            weaponStats[i].smokeSet = (*weaponFileHand)->smokeSet;
            weaponStats[i].decay = (*weaponFileHand)->decay;
            weaponStats[i].particles = (*weaponFileHand)->particles;
            weaponStats[i].partLifeMin = (*weaponFileHand)->partLifeMin;
            weaponStats[i].partLifeMax = (*weaponFileHand)->partLifeMax;
            base = (*weaponFileHand)->partVel * 0.01;
            UnpackColor(rgb, (*weaponFileHand)->partColor);
            for (j = 0; j < kPartShades; j++) {
                factor = (Rand(81) + 60) * 0.01;
                shade.red = rgb.red * factor;
                shade.green = rgb.green * factor;
                shade.blue = rgb.blue * factor;
                ClampRGB(shade);
                weaponStats[i].partColor[j] = Color2Index(&shade);
                weaponStats[i].partVel[j] = base * factor;
            }
            if (weaponStats[i].smokeSet >= kMaxSmokeSets)
                weaponStats[i].smokeSet = 0;
            if (weaponStats[i].guidance == 2) { /* "unused" in the Bible; it becomes a homing missile */
                weaponStats[i].guidance = kGuidanceHoming;
                weaponStats[i].seeker = 0x30fe; /* the Bible has names for 0x003a of it */
            }
            UnlockAHandle((Handle)weaponFileHand);
            AdjustHandleSize((Handle)weaponFileHand, sizeof(WeapRes));
            ResourcePurge((Handle)weaponFileHand);
            ReleaseResource((Handle)weaponFileHand);
            LoadingIntroMusic();
#if NOVA_VER <= 10004
        } else {
            weaponStats[i].guidance = kResAbsent;
#endif
        }
        if (found >= count)
            break;
    }
#if NOVA_VER > 10010
    DelSearch(colorSearch);
#endif
    if (!gameLoaded)
        IterateInGameEventLoop(10);

    /* ammo-source sanity warnings */
    if (crashlog_isactive()) {
        for (i = 0; i < kMaxWeapTypes; i++) {
            if (weaponStats[i].guidance != kResAbsent) {
                if (weaponStats[i].ammoType >= 0 && weaponStats[i].ammoType < kMaxWeapTypes &&
                    weaponStats[i].guidance != kGuidanceBay) {
                    j = weaponStats[i].ammoType;
                    if (j != weaponStats[j].ammoType || weaponStats[j].guidance == kGuidanceBay) {
                        LogWarning("weapon", i, "probably shouldn't draw ammo from weapon ");
                        crashlog_print_num(j + kFirstResourceID);
                        crashlog_print("\n");
                    }
                }
            }
        }
        for (i = 0; i < kMaxOutfits; i++) {
            if (outfitSystem[i].techLevel < kOutfTechAbsent) {
                for (j = 0; j < kOutfMods; j++) {
                    if (outfitSystem[i].modType[j] == kOutfModAmmo) {
                        k = outfitSystem[i].modVal[j];
                        if (weaponStats[k].guidance != kResAbsent) {
                            if (weaponStats[k].guidance != kGuidanceBay && k != weaponStats[k].ammoType) {
                                LogWarning("outfit item", i, "grants ammo to weapon ");
                                crashlog_print_num(k + kFirstResourceID);
                                if (weaponStats[k].ammoType >= 0 &&
                                    weaponStats[k].ammoType < kMaxWeapTypes)
                                    crashlog_print(", which doesn't use its own ammo\n");
                                else
                                    crashlog_print(", which doesn't use ammo\n");
                            }
                        } else {
                            LogWarning("outfit item", i, "grants ammo to nonexisent weapon\n");
                        }
                    }
                }
            }
        }
    }

#if NOVA_VER > 10004
    /* total range: beams use beam length, shots walk the submunition chain */
    for (i = 0; i < kMaxWeapTypes; i++) {
        weaponStats[i].totalRange = 0;
        if (weaponStats[i].guidance == kGuidanceUnguided || weaponStats[i].guidance == kGuidanceHoming
                || weaponStats[i].guidance == kGuidanceTurret || weaponStats[i].guidance == kGuidanceRocket
                || weaponStats[i].guidance == kGuidanceFrontQuad
                || weaponStats[i].guidance == kGuidanceRearQuad
                || weaponStats[i].guidance == kGuidancePointDef) {
            j = i;
            hits = 0;
            do { /* BUG: never ends when two weapons are each other's submunition; hits is not read */
                weaponStats[i].totalRange += kAIShotLifeScale * (weaponStats[j].speed100 *
                    weaponStats[j].lifetime);
                hits++;
                if (weaponStats[j].subCount > 0) {
                    if (j == weaponStats[j].subType) {
                        if (weaponStats[j].subLimit > 0)
                            weaponStats[i].totalRange += kAIShotLifeScale * (weaponStats[j].subLimit *
                                weaponStats[j].speed100 * weaponStats[j].lifetime);
                        j = -1;
                    } else {
                        j = weaponStats[j].subType;
                    }
                } else {
                    j = -1;
                }
            } while (j != -1);
        } else if (weaponStats[i].guidance == kGuidanceBeam || weaponStats[i].guidance == kGuidanceTurretBeam
                || weaponStats[i].guidance == kGuidancePDBeam) {
            weaponStats[i].totalRange = weaponStats[i].beamLength;
        }
    }
#endif

    /* shïp: ship classes */
#if NOVA_VER > 10004
    count = CountResources(kShipType);
    if (count == 0)
        crashlog("warning: no " kShipResName " resources found");
#endif
    for (i = 0; i < kMaxShipTypes; i++) {
        shipClassFileHand = (ShipRes **)GetResource(kShipType, i + kFirstResourceID);
        if (shipClassFileHand != NULL) {
            LockAHandle((Handle)shipClassFileHand);
            ResourceNoPurge((Handle)shipClassFileHand);
            shipClass[i].cargo = (*shipClassFileHand)->cargo;
            shipClass[i].shield = (*shipClassFileHand)->shield;
            shipClass[i].accel = (*shipClassFileHand)->accel / 10000.0;
            shipClass[i].maxSpeed = (*shipClassFileHand)->speed / 100.0;
            shipClass[i].turnRate = (*shipClassFileHand)->turn * 0.1;
            shipClass[i].fuel = (*shipClassFileHand)->energy;
            shipClass[i].freeMass = (*shipClassFileHand)->freeSpace;
            shipClass[i].armor = (*shipClassFileHand)->armor;
            shipClass[i].maxGuns = (*shipClassFileHand)->maxGun;
            shipClass[i].maxTurrets = (*shipClassFileHand)->maxTur;
            shipClass[i].techLevel = (*shipClassFileHand)->techLevel;
            shipClass[i].cost = (*shipClassFileHand)->cost;
            shipClass[i].deathDelay = (*shipClassFileHand)->deathDelay;
            shipClass[i].mass = (*shipClassFileHand)->mass;
            shipClass[i].shipLength = (*shipClassFileHand)->length;
            shipClass[i].inherentAI = (*shipClassFileHand)->inherentAI;
            shipClass[i].crew = (*shipClassFileHand)->crew;
            shipClass[i].strength = (*shipClassFileHand)->strength;
            shipClass[i].flags = (*shipClassFileHand)->flags;
            shipClass[i].flags2 = (*shipClassFileHand)->flags2;
            shipClass[i].flags3 = (*shipClassFileHand)->flags3;
            shipClass[i].dispWeight = (*shipClassFileHand)->dispWeight;
            shipClass[i].podCount = (*shipClassFileHand)->podCount;
            shipClass[i].buyRandom = (*shipClassFileHand)->buyRandom;
            shipClass[i].hireRandom = (*shipClassFileHand)->hireRandom;
            if (InGovtClass((*shipClassFileHand)->inherentGovt, kInherentBoth)) {
                shipClass[i].inherentGovt = (*shipClassFileHand)->inherentGovt
                    - ResClassBase(kInherentBoth);
                shipClass[i].inherentGovtB = shipClass[i].inherentGovt;
            } else if (InGovtClass((*shipClassFileHand)->inherentGovt, kInherentAttributes)) {
                shipClass[i].inherentGovt = -1;
                shipClass[i].inherentGovtB = (*shipClassFileHand)->inherentGovt
                    - ResClassBase(kInherentAttributes);
            } else if (InGovtClass((*shipClassFileHand)->inherentGovt, kInherentCombat)) {
                shipClass[i].inherentGovt = (*shipClassFileHand)->inherentGovt
                    - ResClassBase(kInherentCombat);
                shipClass[i].inherentGovtB = -1;
            } else {
                shipClass[i].inherentGovt = -1;
                shipClass[i].inherentGovtB = -1;
            }
            if (shipClass[i].buyRandom > 100)
                shipClass[i].buyRandom = 100;
            if (shipClass[i].hireRandom > 100)
                shipClass[i].hireRandom = 100;
            if (shipClass[i].strength < 1)
                shipClass[i].strength = 1;
            shipClass[i].upgradeTo = (*shipClassFileHand)->upgradeTo;
            shipClass[i].escUpgradeCost = (*shipClassFileHand)->escUpgrdCost;
            shipClass[i].tradeIn = (*shipClassFileHand)->escSellValue;
            if (shipClass[i].upgradeTo >= kFirstResourceID)
                shipClass[i].upgradeTo -= kFirstResourceID;
            else
                shipClass[i].upgradeTo = -1;
            if (shipClass[i].escUpgradeCost < 0)
                shipClass[i].escUpgradeCost = 0;
            if (shipClass[i].tradeIn <= 0)
                shipClass[i].tradeIn = shipClass[i].cost * 0.1;
            shipClass[i].escortType = (*shipClassFileHand)->escortType;
            if (shipClass[i].escortType < 0 || shipClass[i].escortType > kEscortFreighter) {
                if (shipClass[i].inherentAI >= kAITypeWarship) {
                    if (shipClass[i].mass < 50)
                        shipClass[i].escortType = kEscortFighter;
                    else if (shipClass[i].mass < kLargeShipMass)
                        shipClass[i].escortType = kEscortMediumShip;
                    else
                        shipClass[i].escortType = kEscortWarship;
                } else {
                    shipClass[i].escortType = kEscortFreighter;
                }
            }
            if (shipClass[i].escortType == kEscortFighter)
                shipClass[i].aiSkill = 80;
            else if (shipClass[i].escortType == kEscortMediumShip)
                shipClass[i].aiSkill = 90;
            else
                shipClass[i].aiSkill = 100;
            shipClass[i].explode1 = (*shipClassFileHand)->explode[0];
            shipClass[i].explode2 = (*shipClassFileHand)->explode[1];
            shipClass[i].shieldRech = (*shipClassFileHand)->shieldRe;
            shipClass[i].armorRech = (*shipClassFileHand)->armorRe;
            if (shipClass[i].shieldRech > 0.0f)
                shipClass[i].shieldRech *= 0.001;
            else
                shipClass[i].shieldRech = 0;
            if (shipClass[i].armorRech > 0.0f)
                shipClass[i].armorRech *= 0.001;
            else
                shipClass[i].armorRech = 0;
            shipClass[i].deionize = (*shipClassFileHand)->deionize;
            shipClass[i].ionizeMax = (*shipClassFileHand)->ionizeMax;
            if (shipClass[i].deionize > 0.0f)
                shipClass[i].deionize *= 0.01;
            else
                shipClass[i].deionize = 1.0f;
            if (shipClass[i].ionizeMax <= 0)
                shipClass[i].ionizeMax = 0;
            shipClass[i].keyCarried = (*shipClassFileHand)->keyCarried;
            if (shipClass[i].keyCarried >= kFirstResourceID)
                shipClass[i].keyCarried -= kFirstResourceID;
            else
                shipClass[i].keyCarried = -1;
            if (shipClass[i].strength < 1)
                shipClass[i].strength = 1;
            if (shipClass[i].cargo < 0) {
                shipClass[i].cargo *= -1;
                shipClass[i].massExpansionsAllowed = 0;
            } else {
                shipClass[i].massExpansionsAllowed = 1;
            }
            if (shipClass[i].shield < 0)
                shipClass[i].shield *= -5;
            if (shipClass[i].crew < 0)
                shipClass[i].crew = 0;
            for (j = 0; j < 4; j++) {
                mountID[j] = mountID[j + 4] = -1;
                if ((*shipClassFileHand)->wType[j] >= kFirstResourceID
                    && (*shipClassFileHand)->wType[j] < kFirstResourceID + kMaxWeapTypes) {
                    mountID[j] = (*shipClassFileHand)->wType[j];
                    mountCount[j] = (*shipClassFileHand)->wCount[j];
                    mountAmmo[j] = (*shipClassFileHand)->ammo[j];
                } else {
                    mountID[j] = -1;
                }
                if ((*shipClassFileHand)->wType2[j] >= kFirstResourceID
                    && (*shipClassFileHand)->wType2[j] < kFirstResourceID + kMaxWeapTypes) {
                    mountID[j + 4] = (*shipClassFileHand)->wType2[j];
                    mountCount[j + 4] = (*shipClassFileHand)->wCount2[j];
                    mountAmmo[j + 4] = (*shipClassFileHand)->ammo2[j];
                } else {
                    mountID[j + 4] = -1;
                }
            }
            shipClass[i].defOutfID[0] = (*shipClassFileHand)->defaultItems[0];
            shipClass[i].defOutfID[1] = (*shipClassFileHand)->defaultItems[1];
            shipClass[i].defOutfID[2] = (*shipClassFileHand)->defaultItems[2];
            shipClass[i].defOutfID[3] = (*shipClassFileHand)->defaultItems[3];
            shipClass[i].defOutfID[4] = (*shipClassFileHand)->defaultItems2[0];
            shipClass[i].defOutfID[5] = (*shipClassFileHand)->defaultItems2[1];
            shipClass[i].defOutfID[6] = (*shipClassFileHand)->defaultItems2[2];
            shipClass[i].defOutfID[7] = (*shipClassFileHand)->defaultItems2[3];
            shipClass[i].defOutfCount[0] = (*shipClassFileHand)->itemCount[0];
            shipClass[i].defOutfCount[1] = (*shipClassFileHand)->itemCount[1];
            shipClass[i].defOutfCount[2] = (*shipClassFileHand)->itemCount[2];
            shipClass[i].defOutfCount[3] = (*shipClassFileHand)->itemCount[3];
            shipClass[i].defOutfCount[4] = (*shipClassFileHand)->itemCount2[0];
            shipClass[i].defOutfCount[5] = (*shipClassFileHand)->itemCount2[1];
            shipClass[i].defOutfCount[6] = (*shipClassFileHand)->itemCount2[2];
            shipClass[i].defOutfCount[7] = (*shipClassFileHand)->itemCount2[3];
            for (j = 0; j < kDefaultOutfitSlots; j++) {
                if (shipClass[i].defOutfID[j] >= kFirstResourceID
                    && shipClass[i].defOutfID[j] < kFirstResourceID + kMaxOutfits) {
                    shipClass[i].defOutfID[j] -= kFirstResourceID;
                    if (shipClass[i].defOutfCount[j] < 0)
                        shipClass[i].defOutfCount[j] = 0;
                } else {
                    shipClass[i].defOutfID[j] = -1;
                    shipClass[i].defOutfCount[j] = 0;
                }
            }
            shipClass[i].fuelRegen = (*shipClassFileHand)->fuelRegen;
            shipClass[i].skillVar = (*shipClassFileHand)->skillVar;
            if (shipClass[i].skillVar < 1)
                shipClass[i].skillVar = 1;
            if (shipClass[i].skillVar > 50)
                shipClass[i].skillVar = 50;
            shipClass[i].contributes[0] = (*shipClassFileHand)->contribute1;
            shipClass[i].contributes[1] = (*shipClassFileHand)->contribute2;
            shipClass[i].requires[0] = (*shipClassFileHand)->require1;
            shipClass[i].requires[1] = (*shipClassFileHand)->require2;
            sum = shipClass[i].cost * 0.25;
#if NOVA_VER > 10004
            gunTally = 0;
            turretTally = 0;
#endif
            for (j = 0; j < kShipMounts; j++) {
                if (mountID[j] >= kFirstResourceID && mountID[j] < kFirstResourceID + kMaxWeapTypes) {
                    shipClass[i].weapCount[mountID[j] - kFirstResourceID] = mountCount[j];
                    shipClass[i].weapAmmo[mountID[j] - kFirstResourceID] = mountAmmo[j];
                    if (mountCount[j] > 0) {
                        for (n = 0; n < kMaxOutfits; n++) {
                            if (outfitSystem[n].modType[0] == kOutfModWeapon &&
                                outfitSystem[n].modVal[0] == mountID[j] - kFirstResourceID &&
                                outfitSystem[n].techLevel < kOutfTechAbsent) {
                                mass = AdjustedItemMass(&outfitSystem[n], &shipClass[i]) * mountCount[j];
                                shipClass[i].freeMass += mass;
                                if (!outfitSystem[n].persistent)
                                    sum += (AdjustedItemCost(&outfitSystem[n], &shipClass[i]) * mountCount[j])
                                            * 0.5;
#if NOVA_VER > 10004
                                if (outfitSystem[n].flags & kOutfFixedGun)
                                    gunTally += mountCount[j];
                                if (outfitSystem[n].flags & kOutfTurret)
                                    turretTally += mountCount[j];
#endif
                                break;
                            }
                        }
                    }
                    if (mountAmmo[j] > 0) {
                        if (weaponStats[mountID[j] - kFirstResourceID].guidance == kGuidanceBay)
                            k = mountID[j] - kFirstResourceID;
                        else {
                            if (weaponStats[mountID[j] - kFirstResourceID].ammoType >= 0
                                && weaponStats[mountID[j] - kFirstResourceID].ammoType < kMaxWeapTypes)
                                k = weaponStats[mountID[j] - kFirstResourceID].ammoType;
                            else
                                k = -1;
                        }
                        if (k != -1) {
                            for (n = 0; n < kMaxOutfits; n++) {
                                if (outfitSystem[n].modType[0] == kOutfModAmmo &&
                                    outfitSystem[n].modVal[0] == k &&
                                    outfitSystem[n].techLevel < kOutfTechAbsent) {
                                    mass = AdjustedItemMass(&outfitSystem[n], &shipClass[i]) * mountAmmo[j];
                                    shipClass[i].freeMass += mass;
                                    if (!outfitSystem[n].persistent)
                                        sum += (AdjustedItemCost(&outfitSystem[n], &shipClass[i])
                                             * mountCount[j]) * 0.5; /* BUG: the weapons, not the ammunition */
                                    break;
                                }
                            }
                        }
                    }
                }
            }
#if NOVA_VER > 10004
            maxGuns = shipClass[i].maxGuns;
            maxTurrets = shipClass[i].maxTurrets;
#endif
            for (j = 0; j < kDefaultOutfitSlots; j++) {
                if (shipClass[i].defOutfID[j] != -1 && shipClass[i].defOutfCount[j] > 0 &&
                    outfitSystem[shipClass[i].defOutfID[j]].techLevel < kOutfTechAbsent) {
                    mass = AdjustedItemMass(&outfitSystem[shipClass[i].defOutfID[j]], &shipClass[i]);
                    mass *= shipClass[i].defOutfCount[j];
                    shipClass[i].freeMass += mass;
                    if (!outfitSystem[shipClass[i].defOutfID[j]].persistent)
                        sum += (AdjustedItemCost(&outfitSystem[shipClass[i].defOutfID[j]], &shipClass[i]) *
                             shipClass[i].defOutfCount[j]) * 0.5;
#if NOVA_VER > 10004
                    if (crashlog_isactive()) {
                        for (n = 0; n < kOutfMods; n++) {
                            if (outfitSystem[shipClass[i].defOutfID[j]].modType[n] == kOutfModMaxGuns)
                                maxGuns += outfitSystem[shipClass[i].defOutfID[j]].modVal[n];
                            if (outfitSystem[shipClass[i].defOutfID[j]].modType[n] == kOutfModMaxTurrets)
                                maxTurrets += outfitSystem[shipClass[i].defOutfID[j]].modVal[n];
                        }
                    }
#endif
                }
            }
            if (shipClass[i].flags & kShipSlowJump)
                shipClass[i].mobilityFactor = 0.7f;
            else if (shipClass[i].flags & kShipSemiFastJump)
                shipClass[i].mobilityFactor = 1.3f;
            else if (shipClass[i].flags & kShipFastJump)
                shipClass[i].mobilityFactor = 1.6f;
            else
                shipClass[i].mobilityFactor = 1.0f;
            shipClass[i].mobilityFactor *= 1.3;
            if (shipClass[i].mobilityFactor < 0.0f)
                shipClass[i].mobilityFactor = 0.5f;
            strcpy(shipClass[i].availability, (*shipClassFileHand)->availability);
            strcpy(shipClass[i].appearOn, (*shipClassFileHand)->appearOn);
            strcpy(shipClass[i].onPurchase, (*shipClassFileHand)->onPurchase);
            strcpy(shipClass[i].onCapture, (*shipClassFileHand)->onCapture);
            strcpy(shipClass[i].onRetire, (*shipClassFileHand)->onRetire);
            AdjustHandleSize((Handle)shipClassFileHand, sizeof(ShipRes));
            GetResInfo((Handle)shipClassFileHand, &resID, &resType, name);
            TrimResourceName(name);
            strncpy((char *)shipClass[i].name, (char *)name, 63);
            strcpy((char *)shipyardShortNames[i], (*shipClassFileHand)->shortName);
            strcpy((char *)shipyardLongNames[i], (*shipClassFileHand)->longName);
            strcpy((char *)shipCommNames[i], (*shipClassFileHand)->commName);
            strcpy((char *)shipMovieFilenames[i], (*shipClassFileHand)->movieName);
            strcpy((char *)shipClass[i].subtitle, (*shipClassFileHand)->subtitle);
            CtoPstr((char *)shipyardShortNames[i]);
            CtoPstr((char *)shipyardLongNames[i]);
            CtoPstr((char *)shipCommNames[i]);
            CtoPstr((char *)shipMovieFilenames[i]);
            CtoPstr((char *)shipClass[i].subtitle);
#if NOVA_VER > 10004
            if (crashlog_isactive()) {
                if (maxGuns < 0) {
                    LogNamedWarning(shipClass[i].name, i, "has a maximum gun count of ");
                    crashlog_print_num(maxGuns);
                    crashlog_print("\n");
                }
                if (maxTurrets < 0) {
                    LogNamedWarning(shipClass[i].name, i, "has a maximum turret count of ");
                    crashlog_print_num(maxTurrets);
                    crashlog_print("\n");
                }
                if (gunTally > maxGuns) {
                    LogNamedWarning(shipClass[i].name, i, "has ");
                    crashlog_print_num(gunTally);
                    crashlog_print(" gun-type weapon");
                    if (gunTally > 1)
                        crashlog_print("s");
                    LogNumber(" but its maximum is ", maxGuns);
                }
                if (turretTally > maxTurrets) {
                    LogNamedWarning(shipClass[i].name, i, "has ");
                    crashlog_print_num(turretTally);
                    crashlog_print(" turreted weapon");
                    if (turretTally > 1)
                        crashlog_print("s");
                    LogNumber(" but its maximum is ", maxTurrets);
                }
            }
#endif
            if (sum > shipClass[i].cost && shipClass[i].buyRandom != 0) {
                LogNamedWarning(shipClass[i].name, i, "has a trade-in value of ");
                crashlog_print_num(sum);
                LogNumber(" but costs only ", shipClass[i].cost);
            }
            UnlockAHandle((Handle)shipClassFileHand);
            ResourcePurge((Handle)shipClassFileHand);
            ReleaseResource((Handle)shipClassFileHand);
            if (crashlog_isactive()) {
                if (shipClass[i].buyRandom != 0) {
                    if (!ResourceExists(kDescType, i + kShipDescBase)) {
                        LogNamedWarning(shipClass[i].name, i, "lacks purchase description\n");
                    }
#if NOVA_VER > 10000
                    for (m = 0; m < kMaxWeapTypes; m++) {
                        if (shipClass[i].weapCount[m] > 0) {
#if !TARGET_OS_MAC
                            short hits;

#endif
                            hits = 0;
                            for (j = 0; j < kMaxOutfits; j++) {
                                for (n = 0; n < kOutfMods; n++) {
                                    if (outfitSystem[j].modType[n] == kOutfModWeapon &&
                                        outfitSystem[j].modVal[n] == m) {
                                        hits++;
                                        break;
                                    }
                                }
                                if (hits > 0)
                                    break;
                            }
                            if (hits == 0) {
                                LogWarning("weapon ID", m, "on ship type ");
                                crashlog_print_num(i + kFirstResourceID);
                                crashlog_print(" lacks corresponding " kOutfResName " resource\n");
                            }
                        }
                    }
#endif
                }
                if (shipClass[i].hireRandom != 0 &&
                    !ResourceExists(kDescType, i + kHireDescBase)) {
                    LogNamedWarning(shipClass[i].name, i, "lacks hiring description\n");
                }
            }
            LoadingIntroMusic();
        } else {
            strcpy(shipClass[i].availability, "");
            strcpy(shipClass[i].appearOn, "");
            strcpy(shipClass[i].onPurchase, "");
            strcpy(shipClass[i].onCapture, "");
            strcpy(shipClass[i].onRetire, "");
            shipClass[i].techLevel = kResAbsent;
            shipClass[i].shield = 1;
        }
    }
    if (!gameLoaded)
        IterateInGameEventLoop(10);

    /* düde: dudes */
    found = 0;
    count = CountResources(kDudeType);
    for (i = 0; i < kMaxDudes; i++) {
        dudeFileHand = (DudeRes **)GetResource(kDudeType, i + kFirstResourceID);
        if (dudeFileHand != NULL) {
            found++;
            LockAHandle((Handle)dudeFileHand);
            ResourceNoPurge((Handle)dudeFileHand);
            dudeData[i].aiType = (*dudeFileHand)->aiType;
            dudeData[i].govt = (*dudeFileHand)->govt;
            dudeData[i].flags = (*dudeFileHand)->booty;
            dudeData[i].adviceFlags = (*dudeFileHand)->infoTypes;
            if (dudeData[i].govt >= kFirstResourceID && dudeData[i].govt < kFirstResourceID + kMaxGovts)
                dudeData[i].govt -= kFirstResourceID;
            else
                dudeData[i].govt = -1;
            for (j = 0; j < kDudeShipSlots; j++) {
                dudeData[i].shipTypes[j] = (*dudeFileHand)->shipTypes[j];
                dudeData[i].shipProbs[j] = (*dudeFileHand)->probs[j];
                if (dudeData[i].shipTypes[j] >= kFirstResourceID
                    && dudeData[i].shipTypes[j] < kFirstResourceID + kMaxShipTypes) {
                    dudeData[i].shipTypes[j] -= kFirstResourceID;
                    if (shipClass[dudeData[i].shipTypes[j]].techLevel == kResAbsent) {
                        LogWarning(kDudeResName " resource", i, "refers to nonexistent ship type ");
                        crashlog_print_num(dudeData[i].shipTypes[j] + kFirstResourceID);
                        crashlog_print("\n");
                        dudeData[i].shipTypes[j] = -1;
                    }
                } else {
                    dudeData[i].shipTypes[j] = -1;
#if NOVA_VER > 10001
                    dudeData[i].shipProbs[j] = 0;
#endif
                }
            }
            UnlockAHandle((Handle)dudeFileHand);
            AdjustHandleSize((Handle)dudeFileHand, sizeof(DudeRes));
            ResourcePurge((Handle)dudeFileHand);
            ReleaseResource((Handle)dudeFileHand);
            dudeData[i].loaded = 1;
            LoadingIntroMusic();
        } else {
            dudeData[i].loaded = 0;
        }
        if (found >= count)
            break;
    }
    if (!gameLoaded)
        IterateInGameEventLoop(10);

    /* gövt: governments */
    found = 0;
    count = CountResources(kGovtType);
    for (i = 0; i < kMaxGovts; i++) {
        govtFileHand = (GovtRes **)GetResource(kGovtType, i + kFirstResourceID);
        if (govtFileHand != NULL) {
            found++;
            LockAHandle((Handle)govtFileHand);
            ResourceNoPurge((Handle)govtFileHand);
            govtData[i].loaded = 1;
            govtData[i].flags = (*govtFileHand)->flags;
            govtData[i].flags2 = (*govtFileHand)->flags2;
            govtData[i].crimeTol = (*govtFileHand)->crimeTol;
            govtData[i].scanFine = (*govtFileHand)->scanFine;
            govtData[i].initialRec = (*govtFileHand)->initialRec;
            govtData[i].voiceType = (*govtFileHand)->voiceType;
            if (govtData[i].voiceType >= 0 && govtData[i].voiceType < kVoiceSets) {
                govtData[i].voiceClass = -1;
            } else if (govtData[i].voiceType >= kVoiceOddOnly
                       && govtData[i].voiceType < kVoiceOddOnly + kVoiceSets) {
                govtData[i].voiceType -= kVoiceOddOnly;
                govtData[i].voiceClass = 1;
            } else if (govtData[i].voiceType >= kVoiceEvenOnly
                       && govtData[i].voiceType < kVoiceEvenOnly + kVoiceSets) {
                govtData[i].voiceType -= kVoiceEvenOnly;
                govtData[i].voiceClass = 0;
            } else {
                govtData[i].voiceType = -1;
                govtData[i].voiceClass = -1;
            }
            for (j = 0; j < kJamTypes; j++) {
                govtData[i].inhJam[j] = (*govtFileHand)->inhJam[j];
                if (govtData[i].inhJam[j] > 100)
                    govtData[i].inhJam[j] = 100;
                if (govtData[i].inhJam[j] < 0)
                    govtData[i].inhJam[j] = 0;
            }
            if ((*govtFileHand)->skillMult > 0)
                govtData[i].skillMult = (*govtFileHand)->skillMult * 0.01;
            else
                govtData[i].skillMult = 1.0f;
            govtData[i].maxOdds = (*govtFileHand)->maxOdds * 0.01;
            if (govtData[i].maxOdds < 0.01)
                govtData[i].maxOdds = 0.01f;
            for (j = 0; j <= kCrimes - 1; j++)
                govtData[i].penalties[j] = (*govtFileHand)->penalty[j];
            for (j = 0; j < kGovtClasses; j++) {
                govtData[i].classes[j] = (*govtFileHand)->classes[j];
                govtData[i].allies[j] = (*govtFileHand)->allies[j];
                govtData[i].enemies[j] = (*govtFileHand)->enemies[j];
            }
            govtData[i].scanMask = (*govtFileHand)->scanMask;
            govtData[i].requires[0] = (*govtFileHand)->require[0];
            govtData[i].requires[1] = (*govtFileHand)->require[1];
            UnpackColor(govtData[i].rgb, (*govtFileHand)->color);
#if !TARGET_OS_MAC || NOVA_VER <= 10006
            UnpackColor(govtData[i].rgb2, (*govtFileHand)->shipColor);
#else
#if NOVA_VER <= 10008
            govtData[i].rgb2.red = ((*govtFileHand)->shipColor >> 16) & 0x1f; /* BUG: the low five bits of eight, not the top */
            govtData[i].rgb2.green = ((*govtFileHand)->shipColor >> 8) & 0x1f;
#else
            govtData[i].rgb2.red = ((*govtFileHand)->shipColor >> 19) & 0x1f;
            govtData[i].rgb2.green = ((*govtFileHand)->shipColor >> 11) & 0x1f;
#endif
            govtData[i].rgb2.blue = ((*govtFileHand)->shipColor >> 3) & 0x1f;
#endif
            govtData[i].rgbBytes.red = govtData[i].rgb.red >> 8;
            govtData[i].rgbBytes.green = govtData[i].rgb.green >> 8;
            govtData[i].rgbBytes.blue = govtData[i].rgb.blue >> 8;
            govtData[i].interfaceID = (*govtFileHand)->interfaceID;
            if (govtData[i].interfaceID < kFirstResourceID)
                govtData[i].interfaceID = -1;
            govtData[i].newsPict = (*govtFileHand)->newsPic;
            if (govtData[i].newsPict < kFirstResourceID)
                govtData[i].newsPict = -1;
            GetResInfo((Handle)govtFileHand, &resID, &resType, name);
            TrimResourceName(name);
            strncpy((char *)govtData[i].name, (char *)name, 31);
            strcpy((char *)govtTargStrings[i], (*govtFileHand)->targetCode);
            strcpy((char *)govtShortNames[i], (*govtFileHand)->commName);
            strcpy((char *)govtMediumNames[i], (*govtFileHand)->mediumName);
            CtoPstr((char *)govtTargStrings[i]);
            CtoPstr((char *)govtShortNames[i]);
            CtoPstr((char *)govtMediumNames[i]);
            UnlockAHandle((Handle)govtFileHand);
            AdjustHandleSize((Handle)govtFileHand, sizeof(GovtRes));
            ResourcePurge((Handle)govtFileHand);
            ReleaseResource((Handle)govtFileHand);
            LoadingIntroMusic();
        } else {
            govtData[i].loaded = 0;
        }
        if (found >= count)
            break;
    }

    /* allies/enemies consistency check over all pairs */
    if (crashlog_isactive()) {
        for (i = 0; i < kMaxGovts; i++) {
            if (govtData[i].loaded) {
                for (j = i + 1; j < kMaxGovts; j++) {
                    if (govtData[j].loaded &&
                        GovtEnemies(i, j) && GovtAllies(i, j)) {
                        crashlog_print("warning: govts ");
                        crashlog_print_num(i + kFirstResourceID);
                        crashlog_print(" and ");
                        crashlog_print_num(j + kFirstResourceID);
                        crashlog_print(" are simultaneously allies and enemies\n");
                    }
                }
            }
        }
    }
    if (!gameLoaded)
        IterateInGameEventLoop(10);

    /* përs: persons */
    found = 0;
    count = CountResources(kPersType);
    for (i = 0; i < kMaxPersons; i++) {
        personData[i].loaded = 0;
        personData[i].aiType = -1;
        personFileHand = (PersRes **)GetResource(kPersType, i + kFirstResourceID);
        if (personFileHand != NULL) {
            found++;
            LockAHandle((Handle)personFileHand);
            ResourceNoPurge((Handle)personFileHand);
            personData[i].linkSyst = (*personFileHand)->linkSyst;
            personData[i].govt = (*personFileHand)->govt;
            personData[i].aiType = (*personFileHand)->aiType;
            personData[i].aggression = (*personFileHand)->aggress;
            personData[i].coward = (*personFileHand)->coward;
            personData[i].shipType = (*personFileHand)->shipType;
            if (personData[i].shipType >= kFirstResourceID && personData[i].shipType < kFirstResourceID
                + kMaxShipTypes) {
                personData[i].shipType -= kFirstResourceID;
                if (shipClass[personData[i].shipType].techLevel == kResAbsent) {
                    crashlog_print("warning: p\x91" "rs resource "); /* MacRoman in 1.1.1 too */
                    crashlog_print_num(i + kFirstResourceID);
                    LogNumber(" refers to nonexistent ship type ", personData[i].shipType + kFirstResourceID);
                    personData[i].shipType = -1;
                }
            } else {
                personData[i].shipType = 0;
            }
            personData[i].credits = (*personFileHand)->credits;
            personData[i].shieldMod = (*personFileHand)->shieldMod;
            personData[i].shieldMod = personData[i].shieldMod / 100.0;
            personData[i].commQuote = (*personFileHand)->commQuote;
            personData[i].hailQuote = (*personFileHand)->hailQuote;
            personData[i].linkMission = (*personFileHand)->linkMission;
            personData[i].flags = (*personFileHand)->flags;
            personData[i].flags2 = (*personFileHand)->flags2;
            personData[i].hailPict = (*personFileHand)->hailPict;
            personData[i].shipColor.red = ((*personFileHand)->shipColor >> 19) & 0x1f;
#if !TARGET_OS_MAC || NOVA_VER <= 10008
            personData[i].shipColor.green = ((*personFileHand)->shipColor >> 5) & 0x1f; /* BUG: takes bits 5-9, as win */
#else
            personData[i].shipColor.green = ((*personFileHand)->shipColor >> 11) & 0x1f;
#endif
            personData[i].shipColor.blue = ((*personFileHand)->shipColor >> 3) & 0x1f;
            if (personData[i].linkMission >= kFirstResourceID)
                personData[i].linkMission -= kFirstResourceID;
            else
                personData[i].linkMission = -1;
            if (personData[i].hailPict < kFirstResourceID)
                personData[i].hailPict = -1;
            if (personData[i].govt >= kFirstResourceID && personData[i].govt < kFirstResourceID + kMaxGovts)
                personData[i].govt -= kFirstResourceID;
            else
                personData[i].govt = -1;
            personData[i].grantClass = (*personFileHand)->grantClass;
            personData[i].grantCount = (*personFileHand)->grantCount;
            personData[i].grantProb = (*personFileHand)->grantProb;
            if (personData[i].grantClass <= 0) {
                personData[i].grantClass = -1;
                personData[i].grantCount = 0;
                personData[i].grantProb = 0;
            } else {
                if (personData[i].grantProb < 0)
                    personData[i].grantProb = 0;
                if (personData[i].grantCount < 0)
                    personData[i].grantCount = 0;
                if (personData[i].grantProb > 100)
                    personData[i].grantProb = 100;
            }
            mountID[1] = (*personFileHand)->weapType.left;
            mountID[0] = (*personFileHand)->weapType.top;
            mountID[3] = (*personFileHand)->weapType.right;
            mountID[2] = (*personFileHand)->weapType.bottom;
            mountCount[1] = (*personFileHand)->weapCount.left;
            mountCount[0] = (*personFileHand)->weapCount.top;
            mountCount[3] = (*personFileHand)->weapCount.right;
            mountCount[2] = (*personFileHand)->weapCount.bottom;
            mountAmmo[1] = (*personFileHand)->ammoLoad.left;
            mountAmmo[0] = (*personFileHand)->ammoLoad.top;
            mountAmmo[3] = (*personFileHand)->ammoLoad.right;
            mountAmmo[2] = (*personFileHand)->ammoLoad.bottom;
            for (j = 0; j < kMaxWeapTypes; j++) {
                personData[i].weapCount[j] = 0;
                personData[i].weapAmmo[j] = 0;
            }
            for (j = 0; j <= 3; j++) {
                if (mountID[j] >= kFirstResourceID) {
                    personData[i].weapCount[mountID[j] - kFirstResourceID] = mountCount[j];
                    personData[i].weapAmmo[mountID[j] - kFirstResourceID] = mountAmmo[j];
                }
            }
            strcpy(personData[i].subtitle, (*personFileHand)->subtitle);
            strcpy(personData[i].activeOn, (*personFileHand)->activateOn);
            CtoPstr(personData[i].subtitle);
            AdjustHandleSize((Handle)personFileHand, sizeof(PersRes));
            personData[i].loaded = 1;
            GetResInfo((Handle)personFileHand, &resID, &resType, name);
            TrimResourceName(name);
            strncpy(personData[i].name, (char *)name, 30);
            UnlockAHandle((Handle)personFileHand);
            ResourcePurge((Handle)personFileHand);
            ReleaseResource((Handle)personFileHand);
            personData[i].prepared = 1;
            LoadingIntroMusic();
        } else {
            strcpy(personData[i].activeOn, "");
            personData[i].name[0] = 0;
            personData[i].shipType = 0;
            personData[i].govt = -1;
            personData[i].prepared = 0;
        }
        if (found >= count)
            break;
    }

    /* Captain Hector, the shareware enforcer */
    i = kPersCaptainHector;
    personData[i].linkSyst = -1;
    personData[i].govt = -1;
    personData[i].aiType = kAITypeWarship;
    personData[i].aggression = 4;
    personData[i].coward = -1;
    personData[i].credits = 0;
    personData[i].shieldMod = -1.0f;
    personData[i].commQuote = 8;
    personData[i].hailQuote = -1;
    personData[i].linkMission = -1;
    personData[i].flags = kPersEscapePod;
    personData[i].shipColor.red = personData[i].shipColor.green = personData[i].shipColor.blue = 0;
    personData[i].loaded = 1;
#if !TARGET_OS_MAC
    CStr2PStr(personData[i].name, "Captain Hector");
    CStr2PStr(personData[i].subtitle, "Shareware Enforcer");
#else
    strncpy(personData[i].name, (char *)"\pCaptain Hector", 16);
    strncpy(personData[i].subtitle, (char *)"\pShareware Enforcer", 20);
#endif

    /* pick him a ship: sufficiently shielded and agile vs the fleet average */
#if NOVA_VER <= 10004
#define kHectorShieldShare 0.9
#else
#define kHectorShieldShare 0.88
#endif
    sum = 0;
    k = 0;
    for (j = 0; j < kMaxShipTypes; j++) {
        if (shipClass[j].techLevel != kResAbsent && shipClass[j].turnRate > 2.0f) {
            sum += shipClass[j].shield;
            k++;
        }
    }
    if (k > 0)
        sum /= k;
    else
        sum = 300;
    personData[i].shipType = -1;
    for (j = 0; j < kMaxShipTypes; j++) {
        /* BUG: kResAbsent is meant; an absent type still fails on its inherentAI of 0 */
        if (shipClass[j].techLevel != kResUnloaded && shipClass[j].inherentAI >= kAITypeBraveTrader &&
            shipClass[j].shield >= sum * kHectorShieldShare &&
            shipClass[j].turnRate > 2.0f) {
            personData[i].shipType = j;
            break;
        }
    }
    if (personData[i].shipType == -1)
        personData[i].shipType = 0;

    /* arm him: 3 weapons before day 35, one more every 5 days, no limit from day 55 */
    for (j = 0; j < kMaxWeapTypes; j++)
        personData[i].weapCount[j] = 0;
    n = 0;
    for (j = 0; j < kMaxWeapTypes; j++) {
        if (weaponStats[j].guidance >= kGuidanceUnguided &&
            weaponStats[j].damage[kMassDamage] > 0 && weaponStats[j].damage[kEnergyDamage] > 0 &&
            weaponStats[j].subCount <= 0 &&
            (weaponStats[j].damage[kMassDamage] >= sum / 40.0 ||
             weaponStats[j].damage[kEnergyDamage] >= sum / 40.0)) {
            personData[i].weapCount[j] = 10;
            personData[i].weapAmmo[j] = 1000;
            n++;
            if ((totalDaysPlayed < 35 && n > 2) ||
                (totalDaysPlayed < 40 && n > 3) ||
                (totalDaysPlayed < 45 && n > 4) ||
                (totalDaysPlayed < 50 && n > 5) ||
                (totalDaysPlayed < 55 && n > 6))
                break;
        }
    }

    /* alias persons that share a name prefix */
    for (i = 0; i < kMaxPersons; i++)
        personData[i].sameNameIndex = i;
    for (i = 0; i < kMaxPersons; i++) {
        if (personData[i].name[0] > 0) {
            for (j = 0; j < i; j++) {
                if (personData[j].name[0] > 0 &&
                    j == personData[j].sameNameIndex &&
                    strncmp(&personData[i].name[1],
                            &personData[j].name[1],
                            personData[i].name[0]) == 0) {
                    personData[i].sameNameIndex = j;
                    break;
                }
            }
        }
    }
    if (!gameLoaded)
        IterateInGameEventLoop(10);

    /* systems must reference existing dudes and persons */
    for (i = 0; i < kMaxSystems; i++) {
        if (systemData[i].prepared) {
            for (j = 0; j < kSystemDudes; j++) {
                if (systemData[i].dudeTypes[j] != -1 && !dudeData[systemData[i].dudeTypes[j]].loaded) {
                    LogBadReference("system", i, kDudeResName, systemData[i].dudeTypes[j] + kFirstResourceID);
                    systemData[i].dudeTypes[j] = -1;
                }
            }
            for (j = 0; j < kSystemPersons; j++) {
                if (systemData[i].persons[j] != -1 && !personData[systemData[i].persons[j]].prepared) {
                    LogBadReference("system", i, kPersResName, systemData[i].persons[j] + kFirstResourceID);
                    systemData[i].persons[j] = -1;
                }
            }
        }
    }

    /* öops: disasters */
    found = 0;
    count = CountResources(kOopsType);
    for (i = 0; i < kMaxDisasters; i++) {
        disasterData[i].freq = -1;
        disasterData[i].countdown = -1;
        disasterData[i].duration = -1;
        disasterData[i].stellarID = -1;
        disasterData[i].stellar = -32767;
        disasterData[i].loaded = 0;
#if NOVA_VER > 10004
    }
    for (i = 0; i < kMaxDisasters; i++) {
#endif
        disasterFileHand = (OopsRes **)GetResource(kOopsType, i + kFirstResourceID);
        if (disasterFileHand != NULL) {
            found++;
            LockAHandle((Handle)disasterFileHand);
            ResourceNoPurge((Handle)disasterFileHand);
            disasterData[i].stellar = (*disasterFileHand)->stellar;
            disasterData[i].commodity = (*disasterFileHand)->commodity;
            disasterData[i].amount = (*disasterFileHand)->priceDelta;
            disasterData[i].duration = (*disasterFileHand)->duration;
            disasterData[i].freq = (*disasterFileHand)->freq;
            disasterData[i].countdown = 0;
            if (disasterData[i].commodity > kLastCommodity)
                disasterData[i].commodity = kLastCommodity;
            if (disasterData[i].commodity < 0)
                disasterData[i].commodity = -1;
            strcpy(disasterData[i].activateOn, (*disasterFileHand)->activateOn);
            disasterData[i].loaded = 1;
            AdjustHandleSize((Handle)disasterFileHand, sizeof(OopsRes));
            GetResInfo((Handle)disasterFileHand, &resID, &resType, name);
            TrimResourceName(name);
            pstrcpy(disasterData[i].name, name);
            UnlockAHandle((Handle)disasterFileHand);
            ResourcePurge((Handle)disasterFileHand);
            ReleaseResource((Handle)disasterFileHand);
#if TARGET_OS_MAC && NOVA_VER > 10008
            if (disasterData[i].commodity != -1
                && abs(disasterData[i].amount) < basePrice[disasterData[i].commodity] * 0.5) {
                crashlog_print("warning: disaster ");
                crashlog_print_num(i + kFirstResourceID);
                crashlog_print(" (");
                crashlog_print_pstr(disasterData[i].name);
                crashlog_print(") has an unusually small price delta\n");
            }
#endif
            LoadingIntroMusic();
        } else {
            strcpy(disasterData[i].activateOn, "");
        }
        if (found >= count)
            break;
    }

    /* nëbu: nebulae */
    for (i = 0; i < kMaxNebulae; i++) {
        nebulaData[i].width = nebulaData[i].height = 0;
        nebulaData[i].explored = 0;
        nebulaFileHand = (NebuRes **)GetResource(kNebuType, i + kFirstResourceID);
        if (nebulaFileHand != NULL) {
            ResourceNoPurge((Handle)nebulaFileHand);
            nebulaData[i].xPos = (*nebulaFileHand)->xPos;
            nebulaData[i].yPos = (*nebulaFileHand)->yPos;
            nebulaData[i].width = (*nebulaFileHand)->xSize;
            nebulaData[i].height = (*nebulaFileHand)->ySize;
            strcpy(nebulaData[i].activeOn, (*nebulaFileHand)->activeOn);
            strcpy(nebulaData[i].onExplore, (*nebulaFileHand)->onExplore);
            ResourcePurge((Handle)nebulaFileHand);
            ReleaseResource((Handle)nebulaFileHand);
            LoadingIntroMusic();
        }
    }

    /* bööm: explosions */
    for (i = 0; i < kMaxExplodTypes; i++) {
        explodType[i].frameRate = 0.25f;
        explodType[i].sound = -1;
        explodType[i].graphic = i;
        boomFileHand = (BoomRes **)GetResource(kBoomType, i + kFirstResourceID);
        if (boomFileHand != NULL) {
            explodType[i].frameRate = (*boomFileHand)->frameAdvance;
            explodType[i].sound = (*boomFileHand)->soundIndex;
            explodType[i].graphic = (*boomFileHand)->graphicIndex;
            explodType[i].frameRate *= 0.01;
            ReleaseResource((Handle)boomFileHand);
            LoadingIntroMusic();
        }
    }
    if (!gameLoaded)
        IterateInGameEventLoop(10);

    /* flët: fleets */
    found = 0;
    count = CountResources(kFletType);
    for (i = 0; i < kMaxFleets; i++) {
        fleetData[i].leadShipType = -1;
        fleetFileHand = (FletRes **)GetResource(kFletType, i + kFirstResourceID);
        if (fleetFileHand != NULL) {
            found++;
            LockAHandle((Handle)fleetFileHand);
            ResourceNoPurge((Handle)fleetFileHand);
            fleetData[i].leadShipType = (*fleetFileHand)->leadShip;
            if (fleetData[i].leadShipType >= kFirstResourceID)
                fleetData[i].leadShipType -= kFirstResourceID;
            else
                fleetData[i].leadShipType = 0;
            fleetData[i].govt = (*fleetFileHand)->govt;
            fleetData[i].linkSyst = (*fleetFileHand)->linkSyst;
            fleetData[i].quoteStrList = (*fleetFileHand)->quote;
            fleetData[i].flags = (*fleetFileHand)->flags;
            if (fleetData[i].govt >= kFirstResourceID)
                fleetData[i].govt -= kFirstResourceID;
            else
                fleetData[i].govt = -1;
            for (j = 0; j <= kFleetEscorts - 1; j++) {
                fleetData[i].escortTypes[j] = (*fleetFileHand)->escortShip[j];
                if (fleetData[i].escortTypes[j] >= kFirstResourceID) {
                    fleetData[i].escortTypes[j] -= kFirstResourceID;
                    fleetData[i].escortMin[j] = (*fleetFileHand)->minCount[j];
                    fleetData[i].escortMax[j] = (*fleetFileHand)->maxCount[j];
                } else {
                    fleetData[i].escortTypes[j] = -1;
                    fleetData[i].escortMin[j] = 0;
                    fleetData[i].escortMax[j] = 0;
                }
            }
            strcpy(fleetData[i].activateOn, (*fleetFileHand)->activateOn);
            AdjustHandleSize((Handle)fleetFileHand, sizeof(FletRes));
            UnlockAHandle((Handle)fleetFileHand);
            ResourcePurge((Handle)fleetFileHand);
            ReleaseResource((Handle)fleetFileHand);
            LoadingIntroMusic();
        } else {
            strcpy(fleetData[i].activateOn, "");
        }
        if (found >= count)
            break;
    }
    if (!gameLoaded)
        IterateInGameEventLoop(10);

    /* jünk: junk commodities */
    found = 0;
    count = CountResources(kJunkType);
    for (i = 0; i < kMaxJunks; i++) {
        for (j = 0; j < kJunkPorts; j++) {
            junkData[i].boughtAt[j] = -1;
            junkData[i].soldAt[j] = -1;
        }
#if NOVA_VER > 10004
        junkData[i].basePrice = -1;
    }
    for (i = 0; i < kMaxJunks; i++) {
#endif
        junkData[i].held = 0;
        junkFileHand = (JunkRes **)GetResource(kJunkType, i + kFirstResourceID);
        if (junkFileHand != NULL) {
            found++;
            LockAHandle((Handle)junkFileHand);
            ResourceNoPurge((Handle)junkFileHand);
            junkData[i].basePrice = (*junkFileHand)->basePrice;
            junkData[i].flags = (*junkFileHand)->flags;
            junkData[i].scanMask = (*junkFileHand)->scanMask;
#if NOVA_VER > 10004
            if (junkData[i].basePrice < 0) {
                LogWarning("junk type", i, "has invalid base price\n");
                junkData[i].basePrice = 0;
            }
#endif
            for (j = 0; j < kJunkPorts; j++) {
                junkData[i].boughtAt[j] = (*junkFileHand)->boughtAt[j];
                junkData[i].soldAt[j] = (*junkFileHand)->soldAt[j];
                if (junkData[i].boughtAt[j] >= kFirstResourceID)
                    junkData[i].boughtAt[j] -= kFirstResourceID;
                else
                    junkData[i].boughtAt[j] = -1;
                if (junkData[i].soldAt[j] >= kFirstResourceID)
                    junkData[i].soldAt[j] -= kFirstResourceID;
                else
                    junkData[i].soldAt[j] = -1;
            }
            GetResInfo((Handle)junkFileHand, &resID, &resType, name);
            TrimResourceName(name);
            strncpy((char *)junkData[i].name, (char *)name, 63);
            strcpy(junkData[i].lcName, (*junkFileHand)->lcName);
            strcpy(junkData[i].abbrev, (*junkFileHand)->abbrev);
            strcpy(junkData[i].buyOn, (*junkFileHand)->buyOn);
            strcpy(junkData[i].sellOn, (*junkFileHand)->sellOn);
            UnlockAHandle((Handle)junkFileHand);
            ResourcePurge((Handle)junkFileHand);
            ReleaseResource((Handle)junkFileHand);
            LoadingIntroMusic();
        }
        if (found >= count)
            break;
    }

    /* trade centers must trade something */
    for (i = 0; i < kMaxStellars; i++) {
        if (stellarData[i].prepared &&
            (stellarData[i].flags & (kSpobCanLand | kSpobTradeCenter)) ==
                (kSpobCanLand | kSpobTradeCenter) &&
            !SpobIsHyperOrWorm(&stellarData[i]) &&
            (stellarData[i].flags & kSpobPriceBits) == 0) {
            k = 0;
            for (j = 0; j < kMaxJunks; j++) {
                for (n = 0; n < kJunkPorts; n++) {
#if NOVA_VER <= 10008
                    /* BUG: indexed by the finds so far, not by n: only the first port is looked at until
                       it matches */
                    if (i == junkData[j].boughtAt[k] || i == junkData[j].soldAt[k]) {
#else
                    if (i == junkData[j].boughtAt[n] || i == junkData[j].soldAt[n]) {
#endif
                        k++;
                        break;
                    }
                }
            }
            if (k == 0) {
                LogNamedWarning((StringPtr)stellarData[i].name, i, "has a trade center but trades no goods\n");
                stellarData[i].flags &= ~kSpobTradeCenter;
            }
        }
    }

    /* crön: cron events */
    found = 0; /* both are unused here: the loop walks every slot */
    count = CountResources(kCronType);
    for (i = 0; i < kMaxCrons; i++) {
        cronEvent[i].active = 0;
        cronEvent[i].loaded = 0;
        cronEvent[i].random = -1;
        cronEvent[i].duration = -1;
        cronEvent[i].durationCounter = 0;
        cronEvent[i].holdoffCounter = 0;
        cronFileHand = (CronRes **)GetResource(kCronType, i + kFirstResourceID);
        if (cronFileHand != NULL) {
            LockAHandle((Handle)cronFileHand);
            cronEvent[i].firstDate.day = (*cronFileHand)->firstDay;
            cronEvent[i].firstDate.month = (*cronFileHand)->firstMonth;
            cronEvent[i].firstDate.year = (*cronFileHand)->firstYear;
            cronEvent[i].lastDate.day = (*cronFileHand)->lastDay;
            cronEvent[i].lastDate.month = (*cronFileHand)->lastMonth;
            cronEvent[i].lastDate.year = (*cronFileHand)->lastYear;
            cronEvent[i].random = (*cronFileHand)->random;
            cronEvent[i].duration = (*cronFileHand)->duration;
            cronEvent[i].preHoldoff = (*cronFileHand)->preHoldoff;
            cronEvent[i].postHoldoff = (*cronFileHand)->postHoldoff;
            cronEvent[i].flags = (*cronFileHand)->flags;
            for (j = 0; j < kCronGovts; j++) {
                cronEvent[i].govts[j] = (*cronFileHand)->newsGovt[j];
                cronEvent[i].govtValues[j] = (*cronFileHand)->govtNewsStr[j];
                if (cronEvent[i].govts[j] >= kFirstResourceID) {
                    cronEvent[i].govts[j] -= kFirstResourceID;
                } else {
                    cronEvent[i].govts[j] = -1;
                    cronEvent[i].govtValues[j] = -1;
                }
                if (cronEvent[i].govtValues[j] < -1)
                    cronEvent[i].govtValues[j] = -1;
            }
            cronEvent[i].indNewsStr = (*cronFileHand)->indNewsStr;
            for (j = 0; j <= 1; j++) {
                cronEvent[i].contributes[j] = (*cronFileHand)->contribute[j];
                cronEvent[i].requires[j] = (*cronFileHand)->require[j];
            }
            strcpy(cronEvent[i].enableOn, (*cronFileHand)->enableOn);
            strcpy(cronEvent[i].onStart, (*cronFileHand)->onStart);
            strcpy(cronEvent[i].onEnd, (*cronFileHand)->onEnd);
            cronEvent[i].loaded = 1;
            UnlockAHandle((Handle)cronFileHand);
            AdjustHandleSize((Handle)cronFileHand, sizeof(CronRes));
            ResourcePurge((Handle)cronFileHand);
            ReleaseResource((Handle)cronFileHand);
            LoadingIntroMusic();
        }
    }

    /* ränk: ranks */
    for (i = 0; i < kMaxRanks; i++) {
        rankData[i].govt = -1;
        rankData[i].active = 0;
        rankFileHand = (RankRes **)GetResource(kRankType, i + kFirstResourceID);
        if (rankFileHand != NULL) {
            LockAHandle((Handle)rankFileHand);
            rankData[i].loaded = 1;
            rankData[i].govt = (*rankFileHand)->attachTo;
            if (rankData[i].govt >= kFirstResourceID)
                rankData[i].govt -= kFirstResourceID;
            else
                rankData[i].govt = -1;
            rankData[i].priority = (*rankFileHand)->weight;
            rankData[i].contributes[0] = (*rankFileHand)->contribute[0];
            rankData[i].contributes[1] = (*rankFileHand)->contribute[1];
            rankData[i].flags = (*rankFileHand)->flags;
            rankData[i].salary = (*rankFileHand)->salary;
            rankData[i].salaryCap = (*rankFileHand)->salaryCap;
            rankData[i].priceMod = (*rankFileHand)->priceMod;
            if (rankData[i].priceMod <= 0)
                rankData[i].priceMod = 100;
            GetResInfo((Handle)rankFileHand, &resID, &resType, name);
            TrimResourceName(name);
            PtoCstr(name);
            strncpy(rankData[i].name, (char *)name, 127);
            strcpy(rankData[i].convName, (*rankFileHand)->name);
            strcpy(rankData[i].shortName, (*rankFileHand)->shortName);
            UnlockAHandle((Handle)rankFileHand);
            AdjustHandleSize((Handle)rankFileHand, sizeof(RankRes));
            ResourcePurge((Handle)rankFileHand);
            ReleaseResource((Handle)rankFileHand);
            LoadingIntroMusic();
        } else {
            rankData[i].loaded = 0;
            strcpy(rankData[i].name, "");
            strcpy(rankData[i].convName, "");
            strcpy(rankData[i].shortName, "");
        }
    }

    /* röid: asteroids */
    for (i = 0; i < kMaxRoidTypes; i++) {
        asteroidFileHand = (RoidRes **)GetResource(kRoidType, i + kFirstResourceID);
        if (asteroidFileHand != NULL) {
            LockAHandle((Handle)asteroidFileHand);
            asteroidType[i].strength = (*asteroidFileHand)->strength;
            if (asteroidType[i].strength < 1)
                asteroidType[i].strength = 1;
            asteroidType[i].frameRate = (float)(*asteroidFileHand)->spinRate * 0.01;
            asteroidType[i].yieldType = (*asteroidFileHand)->yieldType;
            asteroidType[i].yieldQty = (*asteroidFileHand)->yieldQty;
            if (asteroidType[i].yieldQty < 0) {
                asteroidType[i].yieldQty = 0;
                asteroidType[i].yieldType = -1;
            }
            /* BUG: >= kCargoTypes is meant: the boxes of type kCargoTypes hold nothing */
            if (asteroidType[i].yieldType < 0 ||
                (asteroidType[i].yieldType > kCargoTypes && asteroidType[i].yieldType < kJunkBase) ||
                asteroidType[i].yieldType >= kJunkBase + kMaxJunks) {
                asteroidType[i].yieldType = -1;
                asteroidType[i].yieldQty = 0;
            }
            asteroidType[i].partCount = (*asteroidFileHand)->partCount;
            if (asteroidType[i].partCount < 0)
                asteroidType[i].partCount = 0;
            asteroidType[i].color = (*asteroidFileHand)->partColor;
            UnpackColor(rgb, asteroidType[i].color);
            if (gSpriteWorld->pixelDepth == 8) {
                asteroidType[i].color = Color2Index(&rgb);
            } else {
                asteroidType[i].color = (((rgb.red >> 11) << 10) & 0x7c00) |
                              (((rgb.green >> 11) << 5) & 0x3e0) |
                              ((rgb.blue >> 11) & 0x1f);
            }
            asteroidType[i].fragCount = (*asteroidFileHand)->fragCount;
            if (asteroidType[i].fragCount < 0)
                asteroidType[i].fragCount = 0;
            for (j = 0; j < 2; j++) {
                asteroidType[i].fragType[j] = (*asteroidFileHand)->fragType[j];
                if (asteroidType[i].fragType[j] >= kFirstResourceID
                    && asteroidType[i].fragType[j] < kFirstResourceID + kMaxRoidTypes)
                    asteroidType[i].fragType[j] -= kFirstResourceID;
                else if (asteroidType[i].fragType[j] < 0 || asteroidType[i].fragType[j] >= kMaxRoidTypes)
                    asteroidType[i].fragType[j] = -1;
            }
            asteroidType[i].explodType = (*asteroidFileHand)->explodType;
            if (asteroidType[i].explodType < 0 ||
                (asteroidType[i].explodType >= kMaxExplodTypes && asteroidType[i].explodType < kBigBoomBase) ||
                asteroidType[i].explodType >= kBigBoomBase + kMaxExplodTypes)
                asteroidType[i].explodType = -1;
            asteroidType[i].mass = (*asteroidFileHand)->mass;
            UnlockAHandle((Handle)asteroidFileHand);
            AdjustHandleSize((Handle)asteroidFileHand, sizeof(RoidRes));
            ResourcePurge((Handle)asteroidFileHand);
            ReleaseResource((Handle)asteroidFileHand);
            LoadingIntroMusic();
        }
    }

    /* cölr: interface colors */
    colorFileHand = (ColrRes **)GetIndResource(kColrType, 1);
    if (colorFileHand != NULL) {
        LockAHandle((Handle)colorFileHand);
        for (i = 0; i < 2; i++) {
            menuTextColor[i].blue = ((*colorFileHand)->menuColor[i] & 0xff) * 256;
            menuTextColor[i].green = (((*colorFileHand)->menuColor[i] >> 8) & 0xff) * 256;
            menuTextColor[i].red = (((*colorFileHand)->menuColor[i] >> 16) & 0xff) * 256;
        }
        for (i = 0; i < 2; i++) {
            shopGridColor[i].blue = ((*colorFileHand)->gridColor[i] & 0xff) * 256;
            shopGridColor[i].green = (((*colorFileHand)->gridColor[i] >> 8) & 0xff) * 256;
            shopGridColor[i].red = (((*colorFileHand)->gridColor[i] >> 16) & 0xff) * 256;
        }
        for (i = 0; i < 3; i++) {
            progressColor[i].blue = ((*colorFileHand)->progressColor[i] & 0xff) * 256;
            progressColor[i].green = (((*colorFileHand)->progressColor[i] >> 8) & 0xff) * 256;
            progressColor[i].red = (((*colorFileHand)->progressColor[i] >> 16) & 0xff) * 256;
        }
        for (i = 0; i < 3; i++) {
            buttonColor[i].blue = ((*colorFileHand)->buttonColor[i] & 0xff) * 256;
            buttonColor[i].green = (((*colorFileHand)->buttonColor[i] >> 8) & 0xff) * 256;
            buttonColor[i].red = (((*colorFileHand)->buttonColor[i] >> 16) & 0xff) * 256;
        }
        for (i = 0; i < kMainButtons; i++) {
            menuButtonPos[i].h = (*colorFileHand)->buttonPos[i * 2];
            menuButtonPos[i].v = (*colorFileHand)->buttonPos[i * 2 + 1];
        }
        floatingBorderColor.blue = ((*colorFileHand)->floatingMapColor & 0xff) * 256;
        floatingBorderColor.green = (((*colorFileHand)->floatingMapColor >> 8) & 0xff) * 256;
        floatingBorderColor.red = (((*colorFileHand)->floatingMapColor >> 16) & 0xff) * 256;
        escortMenuColor.blue = ((*colorFileHand)->escortHiliteColor & 0xff) * 256;
        escortMenuColor.green = (((*colorFileHand)->escortHiliteColor >> 8) & 0xff) * 256;
        escortMenuColor.red = (((*colorFileHand)->escortHiliteColor >> 16) & 0xff) * 256;
        ldefColors[0][kLdefBlue] = ((*colorFileHand)->listColor[0] & 0xff) * 256;
        ldefColors[0][kLdefGreen] = (((*colorFileHand)->listColor[0] >> 8) & 0xff) * 256;
        ldefColors[0][kLdefRed] = (((*colorFileHand)->listColor[0] >> 16) & 0xff) * 256;
        ldefColors[1][kLdefBlue] = ((*colorFileHand)->listColor[1] & 0xff) * 256;
        ldefColors[1][kLdefGreen] = (((*colorFileHand)->listColor[1] >> 8) & 0xff) * 256;
        ldefColors[1][kLdefRed] = (((*colorFileHand)->listColor[1] >> 16) & 0xff) * 256;
        ldefColors[2][kLdefBlue] = ((*colorFileHand)->listColor[2] & 0xff) * 256;
        ldefColors[2][kLdefGreen] = (((*colorFileHand)->listColor[2] >> 8) & 0xff) * 256;
        ldefColors[2][kLdefRed] = (((*colorFileHand)->listColor[2] >> 16) & 0xff) * 256;
#if !TARGET_OS_MAC
        progressDefRect.top = (*colorFileHand)->progressBar.top;
        progressDefRect.left = (*colorFileHand)->progressBar.left;
        progressDefRect.bottom = (*colorFileHand)->progressBar.bottom;
        progressDefRect.right = (*colorFileHand)->progressBar.right;
#else
        progressDefRect = (*colorFileHand)->progressBar;
#endif
        strcpy((char *)name, (*colorFileHand)->menuFont);
        CtoPstr((char *)name);
        GetFNum(name, &menuFontID);
        menuTextSize = (*colorFileHand)->menuFontSize;
        strcpy((char *)name, (*colorFileHand)->buttonFont);
        CtoPstr((char *)name);
        GetFNum(name, &buttonFontID);
        buttonFontSize = (*colorFileHand)->buttonFontSize;
        logoDestPoint.h = (*colorFileHand)->logoPos[0];
        logoDestPoint.v = (*colorFileHand)->logoPos[1];
        rolloverDestPoint.h = (*colorFileHand)->rolloverPos[0];
        rolloverDestPoint.v = (*colorFileHand)->rolloverPos[1];
        for (i = 0; i < kMainSlides; i++) {
            slideDestPoint[i].h = (*colorFileHand)->slidePos[i * 2];
            slideDestPoint[i].v = (*colorFileHand)->slidePos[i * 2 + 1];
        }
        AdjustHandleSize((Handle)colorFileHand, sizeof(ColrRes));
        UnlockAHandle((Handle)colorFileHand);
        ResourcePurge((Handle)colorFileHand);
        ReleaseResource((Handle)colorFileHand);
        LoadingIntroMusic();
    }

    /* l33t: easter egg */
    if (CountResources(kLeetType) > 0)
        leetMode = 1;
}

/* what follows the text's NUL */
#define kDescPictAt   1
#define kDescMovieAt  3
#define kDescMovieMax 32
#define kDescFlagsAt  35

/* also sets descResourcePictId, descMovieName and descFlags */
// FUNCTION: EVNOVA 0x004c6d50
// MAC: _LoadDescription i386 0x000717fe ppc 0x0007a284
void LoadDescription(char *dst, short id)
{
    short size;
    short count;

    textFileHand = (DescRes **)GetResource(kDescType, id);
    if (textFileHand != NULL) {
#if TARGET_OS_MAC
        HNoPurge((Handle)textFileHand);
#endif
        strcpy(parseBuffer, (*textFileHand)->text);
        size = strlen((*textFileHand)->text);
        /* BUG: always larger, by the NUL: a text without the picture and movie is read past its end */
        if (GetAHandleSize((Handle)textFileHand) > size) {
            descResourcePictId = (unsigned char)(*textFileHand)->text[size + kDescPictAt] << 8;
            descResourcePictId += (unsigned char)(*textFileHand)->text[size + kDescPictAt + 1];

            descMovieName[0] = 0;
            for (count = 0; count < kDescMovieMax; count++) {
                if ((*textFileHand)->text[size + kDescMovieAt + count] == 0)
                    break;
                descMovieName[0]++;
                descMovieName[count + 1] = (*textFileHand)->text[size + kDescMovieAt + count];
            }

            descFlags = (unsigned char)(*textFileHand)->text[size + kDescFlagsAt] << 8;
            descFlags += (unsigned char)(*textFileHand)->text[size + kDescFlagsAt + 1];
        } else {
#if TARGET_OS_MAC
            pstrcpy(descMovieName, "\p");
#else
            pstrcpy(descMovieName, (unsigned char *)"\0");
#endif
            descResourcePictId = 0;
            descFlags = 0;
        }

#if TARGET_OS_MAC
        HPurge((Handle)textFileHand);
#endif
        ReleaseResource((Handle)textFileHand);
        descRankGovt[0] = -1;
#if NOVA_VER > 10004
        descRankGovt[1] = -1;
#endif

        ParseTextDescription();
        strcpy(dst, parseBuffer);

        if (leetMode) {
            for (count = 0; count < size; count++) {
                if (dst[count] == 'a' || dst[count] == 'A') {
                    if (Rand(3) < 2)
                        dst[count] = '4';
                }
                if (dst[count] == 'e' || dst[count] == 'E') {
                    if (Rand(3) < 2)
                        dst[count] = '3';
                }
                if (dst[count] == 'i' || dst[count] == 'I') {
                    if (Rand(3) < 2)
                        dst[count] = '1';
                }
                if (dst[count] == 'o' || dst[count] == 'O') {
                    if (Rand(3) < 2)
                        dst[count] = '0';
                }
                if (count < size - 4 && (dst[count] == 'y' || dst[count] == 'Y')
                        && dst[count + 1] == 'o' && dst[count + 2] == 'u') {
                    dst[count] = 'j';
                    dst[count + 1] = '0';
                    dst[count + 2] = '0';
                }
            }
        }
    } else {
#if NOVA_VER > 10010
        memset(dst, 0, 4);
#else
        strcpy(dst, "");
#endif
#if NOVA_VER <= 10004
#elif TARGET_OS_MAC || NOVA_VER <= 10006
        pstrcpy(descMovieName, "\p");
#else
        pstrcpy(descMovieName, (unsigned char *)"");
#endif
        descResourcePictId = 0;
    }
}

/* a STR resource (base + index) replaces the string of the STR# list */
#define kCargoStringBase        9000
#define kCargoStrList           4000
#define kLcCargoStringBase      9100
#define kLcCargoStrList         4001
#define kCargoAbbrevStringBase  9200
#define kCargoAbbrevStrList     4002
#define kStatusCargoStringBase  9400
#define kStatusCargoStrList     4003

#define kHelpList               5003
#define kLegalList              134
#define kRatingList             138

// FUNCTION: EVNOVA 0x004c7040
// MAC: _LoadStrings i386 0x00071af5 ppc 0x0007a634
void LoadStrings(void)
{
    Str255 buf;
    short i;

    for (i = 0; i < kMaxCargo; i++)
        if (!LoadPluginString(i + kCargoStringBase, (char *)cargoName[i])) {
            GetIndString(buf, kCargoStrList, i + 1);
            pstrcpy(cargoName[i], buf);
        }

    for (i = 0; i <= kLastCommodity; i++)
        if (!LoadPluginString(i + kStatusCargoStringBase, (char *)statusCargoName[i])) {
            GetIndString(buf, kStatusCargoStrList, i + 1);
            pstrcpy(statusCargoName[i], buf);
        }

    for (i = 0; i < kMaxCargo; i++)
        if (!LoadPluginString(i + kLcCargoStringBase, (char *)lcCargoName[i])) {
            GetIndString(buf, kLcCargoStrList, i + 1);
            pstrcpy(lcCargoName[i], buf);
        }

    for (i = 0; i < kHelpCount; i++) {
        GetIndString(buf, kHelpList, i + 1);
        pstrcpy(shipHelpRequests[i], buf);
    }

    for (i = 0; i <= kLegalLast; i++) {
        GetIndString(buf, kLegalList, i + 1);
        pstrcpy(legalStatusStrings[i], buf);
    }

    for (i = 0; i <= kRatingLast; i++) {
        GetIndString(buf, kRatingList, i + 1);
        pstrcpy(ratingStrings[i], buf);
    }

    for (i = 0; i < kMaxCargo; i++)
        if (!LoadPluginString(i + kCargoAbbrevStringBase, (char *)cargoAbbrev[i])) {
            GetIndString(buf, kCargoAbbrevStrList, i + 1);
            pstrcpy(cargoAbbrev[i], buf);
        }

    GetIndString(tonString, kGameStrList, kStrTon);
    GetIndString(tonsString, kGameStrList, kStrTons);
    GetIndString(creditString, kGameStrList, kStrCredit);
    GetIndString(creditsString, kGameStrList, kStrCredits);
    strcpy(creditCString, (char *)creditString);
    strcpy(creditsCString, (char *)creditsString);
    PtoCstr((unsigned char *)creditCString);
    PtoCstr((unsigned char *)creditsCString);

    for (i = 0; i < kFuelStrings; i++)
        GetIndString(fuelString[i], kGameStrList, i + kStrFuelFirst);

    for (i = 0; i < kShieldStrings; i++)
        GetIndString(shieldString[i], kGameStrList, i + kStrShieldFirst);

    for (i = 0; i < kArmorStrings; i++)
        GetIndString(armorString[i], kGameStrList, i + kStrArmorFirst);

    for (i = 0; i < kNewbieStrings; i++)
        GetIndString(newbieString[i], kGameStrList, i + kStrWelcomeDockAt);
}

// FUNCTION: EVNOVA 0x004c73b0
// MAC: _LoadPluginString i386 0x00071a8e ppc 0x0007a5b0
Boolean LoadPluginString(short id, char *dst)
{
    Handle h = NULL;

    h = GetResource(kStringType, id);
    if (h != NULL) {
#if TARGET_OS_MAC
        HNoPurge(h);
        BlockMoveData(*h, dst, GetHandleSize(h));
        HPurge(h);
#else
        memcpy(dst, *h, GetAHandleSize(h));
#endif
        ReleaseResource(h);
        return 1;
    }
    return 0;
}

/* mac 1.1.1's are in EVPrefsDialogWrapper */
#if !TARGET_OS_MAC || NOVA_VER <= 10010
#define kPrefsFileType 0x4e70a8c4 /* 'Np' 0xa8 0xc4 */
#define kPrefsResID    128

// FUNCTION: EVNOVA 0x004c7400
void LoadPrefs(void)
{
    DateTimeRec dtr;
#if TARGET_OS_MAC
    FSSpec spec;
    Str255 name;
    OSErr err;
#else
    char text[256];
    char name[256];
    char path[2048];
#endif
    short sig;
    short i;

    GetTime(&dtr);
#if TARGET_OS_MAC
    GetIndString(name, kFilenameStrList, kStrPrefsFile);
    err = FSMakeFSSpec(prefsVRefNum, prefsDirID, name, &spec);
    if (err == fnfErr) {
        DefaultPrefs();
        DefaultKeys();
    } else if (err == noErr) {
        gPrefsRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
        if (gPrefsRefNum != -1) {
            prefsFileHand = NULL;
            prefsFileHand = (PrefsRecord **)GetResource(kPrefsResType, kPrefsResID);
#else
    GetIniIndString(name, kFilenameStrList, kStrPrefsFile);
    strcpy(path, prefsFolder);
    strcat(path, name);
    strcat(path, ".prf");
    prefsFileHand = (PrefsRecord **)LoadAFileHandle(path);
#endif
    if (prefsFileHand != NULL) {
#if TARGET_OS_MAC
        HNoPurge((Handle)prefsFileHand);
#endif
        LockAHandle((Handle)prefsFileHand);
#if NOVA_VER > 10000
        settings.introMusic = 0;
        settings.voicesOn = 0;
        settings.clipping = 0;
        settings.noMovies = 0;
        settings.noSmokeTrails = 0;
        settings.parallaxStars = 0;
        settings.yieldEvents = 0;
        settings.windowed = 0;
        settings.ambientSounds = 0;
        settings.showMapBorders = 0;
        settings.noHyperGamma = 0;
        settings.noVersionCheck = 0;
        settings.shipAnimations = 0;
        settings.engineGlows = 0;
        settings.weaponEffects = 0;
        settings.runningLights = 0;
#else
        settings.introMusic = settings.voicesOn = settings.clipping = 0;
        settings.noMovies = settings.noSmokeTrails = settings.parallaxStars = settings.yieldEvents = 0;
        settings.windowed = 0;
        settings.showMapBorders = settings.ambientSounds = 0;
        settings.shipAnimations = settings.engineGlows = settings.weaponEffects =
            settings.runningLights = 0;
#endif
        sig = (*prefsFileHand)->sig;
        if (sig == kPrefsSig) {
            if ((*prefsFileHand)->musicEnabled != 0)
                settings.introMusic = 1;
            if ((*prefsFileHand)->voicesOn != 0)
                settings.voicesOn = 1;
            if ((*prefsFileHand)->earlyOut != 0)
                settings.noMovies = 1;
            if ((*prefsFileHand)->noSmokeTrails != 0)
                settings.noSmokeTrails = 1;
#ifndef CEFIX /* F04.05 */
            if ((*prefsFileHand)->windowed != 0)
                settings.windowed = 1;
#endif
            if ((*prefsFileHand)->loadShipSets != 0)
                settings.shipAnimations = 1;
            if ((*prefsFileHand)->loadShipGlow != 0)
                settings.engineGlows = 1;
            if ((*prefsFileHand)->loadShipWeapons != 0)
                settings.weaponEffects = 1;
            if ((*prefsFileHand)->loadShipLights != 0)
                settings.runningLights = 1;
            if ((*prefsFileHand)->parallaxStars != 0)
                settings.parallaxStars = 1;
            if ((*prefsFileHand)->planetSounds != 0)
                settings.ambientSounds = 1;
            if ((*prefsFileHand)->showInfluence != 0)
                settings.showMapBorders = 1;
#if NOVA_VER > 10000
            if ((*prefsFileHand)->noHyperGamma != 0)
                settings.noHyperGamma = 1;
            if ((*prefsFileHand)->noVersionCheck != 0)
                settings.noVersionCheck = 1;
#endif
            if ((*prefsFileHand)->yieldEvents != 0)
                settings.yieldEvents = 1;
            settings.volume = (*prefsFileHand)->volume;
#if !TARGET_OS_MAC
            settings.gamma = (*prefsFileHand)->gamma;
            if (settings.gamma > kMaxGamma)
                settings.gamma = kDefaultGamma;
#endif
            if ((*prefsFileHand)->showMMMWarning == 0)
                showMMMWarning = 0;
            else
                showMMMWarning = 1;
            settings.windowedPending = settings.windowed;
            DefaultKeys();
            for (i = 0; i <= kPrefsKeys - 1; i++)
                newKeyPrefs[i] = (*prefsFileHand)->keys[i];
            PushKeyPrefs();
            userSpeedSetting = (*prefsFileHand)->speedPercent;
            userSpeedSetting *= 0.01;
        }
        UnlockAHandle((Handle)prefsFileHand);
#if TARGET_OS_MAC
        HPurge((Handle)prefsFileHand);
        CloseResFile(gPrefsRefNum);
        if (sig != kPrefsSig) {
            GetIndString(name, kFilenameStrList, kStrPrefsFile);
            err = FSMakeFSSpec(prefsVRefNum, prefsDirID, name, &spec);
            if (err == noErr) {
                err = FSpDelete(&spec);
                if (err == noErr) {
                    DefaultPrefs();
                    DefaultKeys();
                    FadeScreenIn();
                    NoteRuntimeError(name, kAlertOldPrefs);
                } else {
                    FadeScreenIn();
                    NoteRuntimeError(name, kAlertOldPrefsStay);
                    ShowTheMenuBar();
                    ST_Close();
                    ExitToShell();
                }
            } else {
                FadeScreenIn();
                NoteRuntimeError(name, kAlertOldPrefsStay);
                ShowTheMenuBar();
                ST_Close();
                ExitToShell();
            }
        }
#else
        DeallocAHandle(prefsFileHand);
        if (sig != kPrefsSig) {
            DefaultPrefs();
            DefaultKeys();
            GetIniIndString(text, kRuntimeErrorStrList, kAlertOldPrefs);
            OkAlertMessage("", text);
        }
#endif
    } else {
#if TARGET_OS_MAC
        CloseResFile(gPrefsRefNum);
#endif
        DefaultPrefs();
        DefaultKeys();
    }
#if TARGET_OS_MAC
        } else {
            DefaultPrefs();
            DefaultKeys();
        }
    } else {
        DefaultPrefs();
        DefaultKeys();
    }
#endif
}

// FUNCTION: EVNOVA 0x004c7820
void SavePrefs(void)
{
#if TARGET_OS_MAC
    FSSpec spec;
    Str255 name;
    OSErr err;
    short savedResFile;
#else
    char name[256];
    char path[2048];
#endif
    short i;

    prefsFileHand = NULL;
#if TARGET_OS_MAC
    savedResFile = CurResFile();
    GetIndString(name, kFilenameStrList, kStrPrefsFile);
    err = FSMakeFSSpec(prefsVRefNum, prefsDirID, name, &spec);
    if (err == fnfErr) {
        FSpCreateResFile(&spec, kNovaCreator, kPrefsFileType, smRoman);
        gPrefsRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
        if (gPrefsRefNum == -1)
            return;
    } else {
        err = FSpDelete(&spec);
        if (err == noErr) {
            FSpCreateResFile(&spec, kNovaCreator, kPrefsFileType, smRoman);
            gPrefsRefNum = FSpOpenResFile(&spec, fsRdWrPerm);
            if (gPrefsRefNum == -1)
                return;
        } else {
            return;
        }
    }
    prefsFileHand = (PrefsRecord **)NewHandle(sizeof(PrefsRecord));
#else
    GetIniIndString(name, kFilenameStrList, kStrPrefsFile);
    strcpy(path, prefsFolder);
    strcat(path, name);
    strcat(path, ".prf");
    prefsFileHand = (PrefsRecord **)AllocAHandleClear(sizeof(PrefsRecord));
#endif
    if (prefsFileHand != NULL) {
#if TARGET_OS_MAC
        HNoPurge((Handle)prefsFileHand);
#endif
        LockAHandle((Handle)prefsFileHand);
        (*prefsFileHand)->sig = kPrefsSig;
        if (settings.introMusic != 0)
            (*prefsFileHand)->musicEnabled = 1;
        else
            (*prefsFileHand)->musicEnabled = 0;
        if (settings.voicesOn != 0)
            (*prefsFileHand)->voicesOn = 1;
        else
            (*prefsFileHand)->voicesOn = 0;
        if (settings.noMovies != 0)
            (*prefsFileHand)->earlyOut = 1;
        else
            (*prefsFileHand)->earlyOut = 0;
        if (settings.noSmokeTrails != 0)
            (*prefsFileHand)->noSmokeTrails = 1;
        else
            (*prefsFileHand)->noSmokeTrails = 0;
        if (settings.windowedPending != 0)
            (*prefsFileHand)->windowed = 1;
        else
            (*prefsFileHand)->windowed = 0;
        if (settings.shipAnimations != 0)
            (*prefsFileHand)->loadShipSets = 1;
        else
            (*prefsFileHand)->loadShipSets = 0;
        if (settings.engineGlows != 0)
            (*prefsFileHand)->loadShipGlow = 1;
        else
            (*prefsFileHand)->loadShipGlow = 0;
        if (settings.weaponEffects != 0)
            (*prefsFileHand)->loadShipWeapons = 1;
        else
            (*prefsFileHand)->loadShipWeapons = 0;
        if (settings.runningLights != 0)
            (*prefsFileHand)->loadShipLights = 1;
        else
            (*prefsFileHand)->loadShipLights = 0;
        if (settings.yieldEvents != 0)
            (*prefsFileHand)->yieldEvents = 1;
        else
            (*prefsFileHand)->yieldEvents = 0;
        if (settings.parallaxStars != 0)
            (*prefsFileHand)->parallaxStars = 1;
        else
            (*prefsFileHand)->parallaxStars = 0;
        if (settings.ambientSounds != 0)
            (*prefsFileHand)->planetSounds = 1;
        else
            (*prefsFileHand)->planetSounds = 0;
        if (settings.showMapBorders != 0)
            (*prefsFileHand)->showInfluence = 1;
        else
            (*prefsFileHand)->showInfluence = 0;
#if NOVA_VER > 10000
        if (settings.noHyperGamma != 0)
            (*prefsFileHand)->noHyperGamma = 1;
        else
            (*prefsFileHand)->noHyperGamma = 0;
        if (settings.noVersionCheck != 0)
            (*prefsFileHand)->noVersionCheck = 1;
        else
            (*prefsFileHand)->noVersionCheck = 0;
#endif
        (*prefsFileHand)->volume = settings.volume;
#if !TARGET_OS_MAC
        (*prefsFileHand)->gamma = settings.gamma;
#endif
        PopKeyPrefs();
        for (i = 0; i <= kPrefsKeys - 1; i++)
            (*prefsFileHand)->keys[i] = newKeyPrefs[i];
        (*prefsFileHand)->speedPercent = 100.0 * userSpeedSetting;
        if (showMMMWarning != 0)
            (*prefsFileHand)->showMMMWarning = 1;
        else
            (*prefsFileHand)->showMMMWarning = 0;
        for (i = 0; i <= 5; i++)
            (*prefsFileHand)->reserved[i] = 0;
#if TARGET_OS_MAC
        UseResFile(gPrefsRefNum);
        AddResource((Handle)prefsFileHand, kPrefsResType, kPrefsResID, "\pEV Prefs");
        UseResFile(savedResFile);
#endif
        UnlockAHandle((Handle)prefsFileHand);
#if TARGET_OS_MAC
        HPurge((Handle)prefsFileHand);
#endif
    }
#if TARGET_OS_MAC
    UpdateResFile(gPrefsRefNum);
    CloseResFile(gPrefsRefNum);
    FlushVol(NULL, prefsVRefNum);
#else
    if (prefsFileHand != NULL) {
        LockAHandle((Handle)prefsFileHand);
        SaveAFile(path, *prefsFileHand, GetAHandleSize((Handle)prefsFileHand));
        UnlockAHandle((Handle)prefsFileHand);
        DeallocAHandle(prefsFileHand);
    } else {
        FILE *f;

        f = OpenAFile(path, "wb");
        if (f != NULL)
            fclose(f);
    }
#endif
}
#endif

// FUNCTION: EVNOVA 0x004c7d40
// MAC: _MakeAlias i386 0x00071e36 ppc 0x0007a9bc
#if NOVA_VER > 10010
void MakeAlias(const FSRef *target)
{
    AliasHandle alias;
    FinderInfo info;
    FSRef aliasRef;
    Str255 aliasName;
    HFSUniStr255 uniName;
    HFSUniStr255 forkName;
    short savedResFile;
    short refNum;

    savedResFile = CurResFile();
    GetIndString(aliasName, kFilenameStrList, kStrLastPilot);
    HFSNameGetUnicodeName(aliasName, kTextEncodingUnknown, &uniName);
    if (FSMakeFSRefUnicode(&pilotsFolder, uniName.length, uniName.unicode,
                           kTextEncodingUnknown, &aliasRef) == noErr)
        FSDeleteObject(&aliasRef);
    FSGetResourceForkName(&forkName);
    FSCreateResourceFile(&pilotsFolder, uniName.length, uniName.unicode, kFSCatInfoNone, NULL,
                         forkName.length, forkName.unicode, &aliasRef, NULL);
    FSNewAlias(NULL, target, &alias);
    if (alias != NULL) {
        FSGetFinderInfo(target, &info, NULL, NULL);
        refNum = EVOpenResourceFile(&aliasRef, 0);
        if (refNum != -1) {
            UseResFile(refNum);
            AddResource((Handle)alias, rAliasType, 0, aliasName);
            WriteResource((Handle)alias);
            CloseResFile(refNum);
            info.file.finderFlags = kIsAlias;
            FSSetFinderInfo(&aliasRef, &info, NULL);
        }
        UseResFile(savedResFile);
    }
}
#elif !TARGET_OS_MAC
void MakeAlias(char *name)
{
    char base[256];
    char path[2048];

    GetIniIndString(base, kFilenameStrList, kStrLastPilot);
    strcpy(path, pilotsFolder);
    strcat(path, base);
    SaveAFile(path, name, strlen(name) + 1);
}
#endif

// FUNCTION: EVNOVA 0x004c7db0
// MAC: _SavePilotFile i386 0x00076876 ppc 0x0007f6b4
short SavePilotFile(short stellar)
#if TARGET_OS_MAC && NOVA_VER <= 10010
{
    FSSpec spec;
    OSErr err;

    if (noSavePilotFiles)
        return 0;
    err = FSMakeFSSpec(pilotsVRefNum, pilotsDirID, playerName, &spec);
    if (err == noErr) {
        err = FSpDelete(&spec);
        if (err == noErr) {
            err = FSMakeFSSpec(pilotsVRefNum, pilotsDirID, playerName, &spec);
            if (err == fnfErr)
                err = WritePilotData(stellar);
        }
    } else if (err == fnfErr)
        err = WritePilotData(stellar);
    return err;
}
#elif TARGET_OS_MAC
{
    FSRef ref;
    FSRef tmpRef;
    UniChar tmpName[255];
    HFSUniStr255 uniName;
    CFStringRef name;
    CFMutableStringRef tmpNameStr;
    OSErr err;

    if (noSavePilotFiles)
        return 0;
    HFSNameGetUnicodeName(playerName, kTextEncodingUnknown, &uniName);
    err = FSMakeFSRefUnicode(&pilotsFolder, uniName.length, uniName.unicode, kTextEncodingUnknown,
                             &ref);
    if (err == noErr) {
        name = CFStringCreateWithCharacters(kCFAllocatorDefault, uniName.unicode, uniName.length);
        if (name == NULL)
            return -1;
        tmpNameStr = CFStringCreateMutableCopy(kCFAllocatorDefault, uniName.length + 10, name);
        CFStringAppend(tmpNameStr, CFSTR("-tmp"));
        CFStringGetCharacters(tmpNameStr, CFRangeMake(0, CFStringGetLength(tmpNameStr)), tmpName);
        FSMakeFSRefUnicode(&pilotsFolder, CFStringGetLength(tmpNameStr), tmpName,
                           kTextEncodingUnknown, &tmpRef);
        FSDeleteObject(&tmpRef);
        err = FSMakeFSRefUnicode(&pilotsFolder, CFStringGetLength(tmpNameStr), tmpName,
                                 kTextEncodingUnknown, &ref);
        if (err == fnfErr)
            err = WritePilotData(stellar);
        CFRelease(name);
        CFRelease(tmpNameStr);
    } else if (err == fnfErr)
        err = WritePilotData(stellar);
    return err;
}
#else
{
    if (noSavePilotFiles)
        return 0;
    return WritePilotData(stellar);
}
#endif

// FUNCTION: EVNOVA 0x004c7dd0
// MAC: _WritePilotData i386 0x00071ffb ppc 0x0007ab1c
short WritePilotData(short stellar)
{
#if TARGET_OS_MAC && NOVA_VER <= 10010
    FSSpec spec;
    short savedResFile;
    OSErr err;
#elif TARGET_OS_MAC
    HFSUniStr255 uniName;
    HFSUniStr255 forkName;
    FSRef tmpRef;
    UniChar tmpUni[265];
    short savedResFile;
    CFStringRef nameStr;
    CFMutableStringRef tmpNameStr;
#endif
    char name[256];
    char path[2048];
    FILE *f;
    Boolean mismatch[kPilotCodes];
    short j;
    unsigned long long key;
    short i;

    if (noUpdatePilotData)
#if NOVA_VER <= 10002
        return;
#else
        return 0;
#endif

    playerFileHand = NULL;
    altPlayerFileHand = NULL;
#if TARGET_OS_MAC
#if NOVA_VER <= 10010
#if NOVA_VER > 10001
    savedResFile = CurResFile();
#endif
    err = FSMakeFSSpec(pilotsVRefNum, pilotsDirID, playerName, &spec);
    FSpCreateResFile(&spec, kNovaCreator, kPilotFileType, smRoman);
    pilotResNum = FSpOpenResFile(&spec, fsRdWrPerm);
#if NOVA_VER <= 10001
    savedResFile = CurResFile();
#endif
#else
    HFSNameGetUnicodeName(playerName, kTextEncodingUnknown, &uniName);
    nameStr = CFStringCreateWithCharacters(kCFAllocatorDefault, uniName.unicode, uniName.length);
    if (nameStr == NULL)
        return -1;
    tmpNameStr = CFStringCreateMutableCopy(kCFAllocatorDefault, uniName.length + 10, nameStr);
    CFStringAppend(tmpNameStr, CFSTR("-tmp"));
    CFStringGetCharacters(tmpNameStr, CFRangeMake(0, CFStringGetLength(tmpNameStr)), tmpUni);
    savedResFile = CurResFile();
    FSGetResourceForkName(&forkName);
    FSCreateResourceFile(&pilotsFolder, CFStringGetLength(tmpNameStr), tmpUni, kFSCatInfoNone,
                         NULL, forkName.length, forkName.unicode, &tmpRef, NULL);
    FSChangeCreatorType(&tmpRef, kNovaCreator, kPilotFileType);
    pilotResNum = EVOpenResourceFile(&tmpRef, fsRdWrPerm);
#endif
    if (pilotResNum == -1)
        return kPilotUnreadable;
    playerFileHand = (PilotRec **)NewHandle(sizeof(PilotRec));
    altPlayerFileHand = (PilotRec2 **)NewHandle(sizeof(PilotRec2));
    if (playerFileHand != NULL && altPlayerFileHand != NULL) {
        HLock((Handle)playerFileHand);
        HLock((Handle)altPlayerFileHand);
        HNoPurge((Handle)playerFileHand);
        HNoPurge((Handle)altPlayerFileHand);
#else
    strcpy(path, pilotsFolder);
    PStr2CStr(name, playerName);
    strcat(path, name);
    strcat(path, ".plt");
    playerFileHand = (PilotRec **)AllocAHandle2(sizeof(PilotRec), 0);
    altPlayerFileHand = (PilotRec2 **)AllocAHandle2(sizeof(PilotRec2), 0);
    f = OpenAFile(path, "wb");
    if (f != NULL && playerFileHand != NULL && altPlayerFileHand != NULL) {
        LockAHandle((Handle)playerFileHand);
        LockAHandle((Handle)altPlayerFileHand);
#endif

        (*playerFileHand)->stellar = stellar;
        (*playerFileHand)->shipType = shipData[0].type;

        key = RT3_GetLicenseCode();
        CHECK_PILOT_CODES(mismatch, key);
        for (i = 0; i < kPilotCodes; i++) {
            if (mismatch[i] == 0)
                (*playerFileHand)->shipType = 0;
        }

#if TARGET_OS_MAC
        for (i = 0; i <= kLastCommodity; i++)
            (*playerFileHand)->cargo[i] = shipData[0].cargo[i];
#else
        i = 0;
        do {
            (*playerFileHand)->cargo[i] = shipData[0].cargo[i];
        } while (++i < kCargoTypes);
#endif
        (*playerFileHand)->shield = shipData[0].shield;
        (*playerFileHand)->fuel = shipData[0].fuel;
        (*playerFileHand)->month = gameTime.month;
        (*playerFileHand)->day = gameTime.day;
        (*playerFileHand)->year = gameTime.year;
        for (i = 0; i < kMaxSystems; i++)
            (*playerFileHand)->explore[i] = systemData[i].exploreLevel;
        for (i = 0; i < kMaxOutfits; i++)
            (*playerFileHand)->outfits[i] = shipSystems[i];
        for (i = 0; i < kMaxSystems; i++)
            (*playerFileHand)->legalStatus[i] = playerRecord[i];
        for (i = 0; i < kMaxWeapTypes; i++) {
            (*playerFileHand)->weapCount[i] = shipData[0].weap[i].count;
            (*playerFileHand)->weapAmmo[i] = shipData[0].weap[i].ammo;
        }
        (*playerFileHand)->credits = shipData[0].credits;
        for (j = 0; j < kMaxActiveMissions; j++) {
            (*playerFileHand)->objectives[j] = currentMissionObjectives[j];
            (*playerFileHand)->missions[j] = currentMissions[j];
        }
        for (i = 0; i < kMaxMissionBits; i++)
            (*playerFileHand)->missionBits[i] = missionBit[i];
        for (i = 0; i < kMaxStellars; i++) {
            if (stellarData[i].prepared)
                (*playerFileHand)->stellarDominated[i] = stellarData[i].dominated;
            else
                (*playerFileHand)->stellarDominated[i] = 0;
        }
        for (i = 0; i < kMaxShips; i++) {
            (*playerFileHand)->escortType[i] = -1;
            (*playerFileHand)->fighterType[i] = -1;
            (*playerFileHand)->fighterVoice[i] = -1;
            (*playerFileHand)->escortSell[i] = 0;
            (*playerFileHand)->escortUpgrade[i] = 0;
        }
        for (i = 0; i < kMaxShips; i++) {
            if (shipData[i].active && shipData[i].parentShip == 0
                && shipData[i].aiType == kAITypeFighter)
                (*playerFileHand)->fighterType[i] = shipData[i].type;
            else
                (*playerFileHand)->fighterType[i] = -1;
        }
        for (i = 0; i < kMaxShips; i++) {
            if (shipData[i].active && shipData[i].parentShip == 0
                && shipData[i].aiType == kAITypeEscort && shipData[i].specialMission == -1) {
                (*playerFileHand)->escortType[i] = shipData[i].type;
                if (shipData[i].hired)
                    (*playerFileHand)->escortType[i] += kPilotEscortHired;
                if (shipData[i].sellOnLanding)
                    (*playerFileHand)->escortSell[i] = 1;
                if (shipData[i].upgradeOnLanding)
                    (*playerFileHand)->escortUpgrade[i] = 1;
            } else {
                (*playerFileHand)->escortType[i] = -1;
            }
        }
        for (i = 0; i < kMaxShips; i++) {
            if (shipData[i].active && shipData[i].parentShip == 0
                && shipData[i].aiType >= kAITypeFighter && shipData[i].specialMission == -1)
                (*playerFileHand)->fighterVoice[i] = shipData[i].voiceClass;
        }
        (*playerFileHand)->kills = playerKills;

        (*altPlayerFileHand)->version = kPilotVersion;
        if (strictPlay != 0)
            (*altPlayerFileHand)->strict = 1;
        else
            (*altPlayerFileHand)->strict = 0;
        (*altPlayerFileHand)->gender = playerGender;
        strncpy((*altPlayerFileHand)->nickname, (char *)playerNickname, 64);
        (*altPlayerFileHand)->paint = playerPaint;
        for (i = 0; i < kMaxStellars; i++) {
            if (stellarData[i].loaded && stellarData[i].dominated != 0) {
                (*altPlayerFileHand)->defShipsLeft[i] = stellarData[i].defShipsLeft;
                (*altPlayerFileHand)->daysDominated[i] = stellarData[i].daysDominated;
            } else {
                (*altPlayerFileHand)->defShipsLeft[i] = stellarData[i].defShipsLeft;
                (*altPlayerFileHand)->daysDominated[i] = 0;
            }
        }
        for (i = 0; i < kMaxPersons; i++) {
            if (personData[i].loaded && personData[i].aiType >= 1) {
                (*altPlayerFileHand)->persActive[i] = 1;
                if (personData[i].grudge != 0)
                    (*altPlayerFileHand)->persGrudge[i] = 1;
                else
                    (*altPlayerFileHand)->persGrudge[i] = 0;
            } else {
                (*altPlayerFileHand)->persActive[i] = 0;
                (*altPlayerFileHand)->persGrudge[i] = 0;
            }
        }
        for (i = 0; i < kMaxRanks; i++) {
            if (rankData[i].active != 0)
                (*altPlayerFileHand)->rankOwned[i] = 1;
            else
                (*altPlayerFileHand)->rankOwned[i] = 0;
        }
        (*altPlayerFileHand)->seenIntro = seenIntroScreen;
        for (i = 0; i < kMaxDisasters; i++) {
            if (disasterData[i].loaded != 0) {
                (*altPlayerFileHand)->disasterCountdown[i] = disasterData[i].countdown;
                (*altPlayerFileHand)->disasterStellar[i] = disasterData[i].stellarID;
            } else {
                (*altPlayerFileHand)->disasterCountdown[i] = 0;
                (*altPlayerFileHand)->disasterStellar[i] = -1;
            }
        }
        for (i = 0; i < kMaxJunks; i++)
            (*altPlayerFileHand)->junkHeld[i] = junkData[i].held;
        for (i = 0; i < kMaxCrons; i++) {
            if (cronEvent[i].active != 0) {
                (*altPlayerFileHand)->cronDaysLeft[i] = cronEvent[i].durationCounter;
                (*altPlayerFileHand)->cronHoldoffLeft[i] = cronEvent[i].holdoffCounter;
            } else {
                (*altPlayerFileHand)->cronDaysLeft[i] = -1;
                (*altPlayerFileHand)->cronHoldoffLeft[i] = -1;
            }
        }
        for (i = 0; i < kMaxSystems; i++)
            (*altPlayerFileHand)->reinforceDaysLeft[i] = systemData[i].reinforceDaysLeft;
        for (i = 0; i < kMaxStellars; i++)
            (*altPlayerFileHand)->stellarDeadDays[i] = stellarData[i].deadDaysLeft;
        for (i = 0; i < kEscortTypes; i++)
            (*altPlayerFileHand)->escortOrders[i] = playerEscortOrders[i];
        for (i = 0; i <= 1; i++) {
            (*altPlayerFileHand)->priceFlux[0][i] = globalPriceFlux[i];
            (*altPlayerFileHand)->priceFlux[1][i] = localPriceFlux[i];
        }
        strncpy((*altPlayerFileHand)->datePrefix, datePrefix, 15);
        strncpy((*altPlayerFileHand)->dateSuffix, dateSuffix, 15);
        (*altPlayerFileHand)->datePrefix[15] = 0;
        (*altPlayerFileHand)->dateSuffix[15] = 0;
#if NOVA_VER > 10004
        for (i = 0; i < 64; i++)
            (*altPlayerFileHand)->reserved[i] = 0;
        for (i = 0; i < 1024; i++)
            (*altPlayerFileHand)->reserved2[i] = 0;
#endif

#if TARGET_OS_MAC
        strncpy(name, (char *)shipName, 32);
        UseResFile(pilotResNum);
#if TARGET_RT_LITTLE_ENDIAN
        FlipNpil(kPilotResID, *playerFileHand, GetHandleSize((Handle)playerFileHand), 1);
        FlipNpil(kGalaxyResID, *altPlayerFileHand, GetHandleSize((Handle)altPlayerFileHand), 1);
#endif
#if NOVA_VER <= 10010
        DoEncryption((Handle)playerFileHand, kPilotCryptKey);
        DoEncryption((Handle)altPlayerFileHand, kPilotCryptKey);
#else
        DoEncryption(*playerFileHand, GetHandleSize((Handle)playerFileHand), kPilotCryptKey);
        DoEncryption(*altPlayerFileHand, GetHandleSize((Handle)altPlayerFileHand), kPilotCryptKey);
#endif
        AddResource((Handle)playerFileHand, kPilotFileType, kPilotResID, "\pPilot Data");
        AddResource((Handle)altPlayerFileHand, kPilotFileType, kGalaxyResID, (unsigned char *)name);
        UseResFile(savedResFile);
        UpdateResFile(pilotResNum);
        HUnlock((Handle)playerFileHand);
        HUnlock((Handle)altPlayerFileHand);
        HPurge((Handle)playerFileHand);
        HPurge((Handle)altPlayerFileHand);
        CloseResFile(pilotResNum);
    }
#if NOVA_VER <= 10010
    MakeAlias(&spec);
    UseResFile(savedResFile);
    FlushVol(NULL, pilotsVRefNum);
#else
    FSMoveObjectSync(&tmpRef, &pilotsFolder, nameStr, NULL, kFSFileOperationOverwrite);
    CFRelease(tmpNameStr);
    CFRelease(nameStr);
    MakeAlias(&tmpRef);
    UseResFile(savedResFile);
#endif
    return 0;
#else
        PStr2CStr(name, shipName);
        LockAHandle((Handle)playerFileHand);
#ifndef CEFIX /* F02.01 */
        DoEncryption(*playerFileHand, GetAHandleSize((Handle)playerFileHand),
                     kPilotCryptKey);
#endif
        LockAHandle((Handle)altPlayerFileHand);
#ifndef CEFIX /* F02.02 */
        DoEncryption(*altPlayerFileHand, GetAHandleSize((Handle)altPlayerFileHand),
                     kPilotCryptKey);
#endif
        fwritelong(GetAHandleSize((Handle)playerFileHand), f);
        fwrite(*playerFileHand, GetAHandleSize((Handle)playerFileHand), 1, f);
        fwritelong(GetAHandleSize((Handle)altPlayerFileHand), f);
        fwrite(*altPlayerFileHand, GetAHandleSize((Handle)altPlayerFileHand), 1, f);
        fwritestr(name, f);
        UnlockAHandle((Handle)playerFileHand);
        UnlockAHandle((Handle)altPlayerFileHand);
        DeallocAHandle(playerFileHand);
        DeallocAHandle(altPlayerFileHand);
        fclose(f);
    }
    MakeAlias(path);
    return 0;
#endif
}

#if TARGET_OS_MAC && NOVA_VER <= 10010
void MakeAlias(const FSSpec *target)
{
    AliasHandle alias;
    FInfo info;
    FSSpec aliasSpec;
    short refNum;
    short savedResFile;
    OSErr err;

#if NOVA_VER > 10001
    savedResFile = CurResFile();
#endif
    aliasSpec.vRefNum = target->vRefNum;
    aliasSpec.parID = target->parID;
    GetIndString(aliasSpec.name, kFilenameStrList, kStrLastPilot);
    FSpDelete(&aliasSpec);
    err = NewAlias(NULL, target, &alias);
    if (alias != NULL) {
        FSpGetFInfo(target, &info);
#if NOVA_VER <= 10001
        savedResFile = CurResFile();
#endif
        FSpCreateResFile(&aliasSpec, info.fdCreator, info.fdType, smRoman);
        refNum = FSpOpenResFile(&aliasSpec, fsCurPerm);
        if (refNum != -1) {
            UseResFile(refNum);
            AddResource((Handle)alias, rAliasType, 0, aliasSpec.name);
            WriteResource((Handle)alias);
            CloseResFile(refNum);
            info.fdFlags = kIsAlias;
            FSpSetFInfo(&aliasSpec, &info);
        }
        UseResFile(savedResFile);
    }
}
#endif

// FUNCTION: EVNOVA 0x004c9e90
// MAC: _OpenPilotFile i386 0x00076644 ppc 0x0007f498
#if NOVA_VER <= 10004
Boolean OpenPilotFile(void)
#else
Boolean OpenPilotFile(char *missingResource)
#endif
{
#if !TARGET_OS_MAC
    OPENFILENAMEA ofn;
    VideoSaveState_t mode;
    char initDir[2048];
    char path[2048];
    unsigned char text[256];
    int32_t result;
    char *data;
    int good;
#elif NOVA_VER > 10010
    FSSpec spec;
    FSRef ref;
    unsigned char text[256];
    short result;
    Boolean good;
#elif TARGET_API_MAC_CARBON
    unsigned char text[256];
    Str255 name;
    Str255 path;
    FSSpec spec;
    short i;
    short result;
    Boolean good;
#else
    StandardFileReply reply;
    SFTypeList types;
    FSSpec spec;
    unsigned char text[256];
    Boolean good;
    short result;
#endif

#if TARGET_OS_MAC && NOVA_VER <= 10010 || TARGET_API_MAC_CARBON
    good = 0;
#endif
#if NOVA_VER > 10004
    *missingResource = 0;
#endif
#if !TARGET_OS_MAC
    memset(&ofn, 0, sizeof(ofn));

    path[0] = 0;
    ExpandAPathToBufferNative(initDir, pilotsFolder);

    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = (HWND)Win95MainWindow;
#if NOVA_VER <= 10006
    ofn.lpstrFilter = "EV Nova Pilot\0*.PLT\0\0\0";
#else
    ofn.lpstrFilter = "EV Nova Pilot\0*.PLT\0";
#endif
    ofn.lpstrFile = path;
    ofn.nMaxFile = sizeof(path);
    ofn.lpstrInitialDir = initDir;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
    ofn.lpstrDefExt = "PLT";

    VideoGetCurrentMode(&mode);
#ifndef CEFIX /* F24.01 */
    if ((mode.Flags & SETDISPLAYFULLSCREEN) != 0) {
        ReleaseScreenDC();
        SetDisplayToSize(mode.Width, mode.Height, mode.Depth, mode.Flags & ~SETDISPLAYFULLSCREEN);
        AcquireScreenDC();
        MainScreenUpdate(kUpdateWindow);
        ScreenEndScene();
    }
#endif

    good = GetOpenFileNameA(&ofn);

    while (Win95ApplsActive == 0) {
        Sleep(0);
        KeyboardKbhit();
    }

#ifndef CEFIX /* F24.02 */
    if ((mode.Flags & SETDISPLAYFULLSCREEN) != 0) {
        ReleaseScreenDC();
        VideoSetMode(&mode);
        AcquireScreenDC();
    }
#endif
#elif TARGET_API_MAC_CARBON
    crashlog("building file spec");
#if NOVA_VER <= 10010
    GetIndString(name, kFilenameStrList, kStrPilotsFolder);
    path[1] = ':';
    path[0] = name[0] + 1;
    for (i = 1; i <= name[0]; i++)
        path[i + 1] = name[i];
    FSMakeFSSpec(pilotsVRefNum, pilotsDirID, path, &spec);
#else
    FSRefMakeFSSpec(&pilotsFolder, &spec);
#endif
    crashlog("showing nav services dialog");
    if (MyOpenDocument(&spec, &spec) == noErr)
        good = 1;
#else
    LMSetCurDirStore(pilotsDirID);
    types[0] = kPilotFileType;
    StandardGetFile(NULL, 1, types, &reply);
    good = reply.sfGood;
    if (good) {
        result = FSMakeFSSpec(reply.sfFile.vRefNum, reply.sfFile.parID, reply.sfFile.name, &spec);
        if (result != noErr)
            good = 0;
    }
#endif

    if (good) {
        crashlog("open file setup 1");
        DeleteAllComputerShips(1, 1);
        ResetPlayer(1);
        ResetPlayerRecord(1);
        DeleteAllComputerShips(1, 1);
        crashlog("loading pilot data");
#if !TARGET_OS_MAC
        data = ConvertNativePathToPath(path);
        result = LoadPilotData(data);
        DeallocAPointer(data);
#elif NOVA_VER <= 10010
        result = LoadPilotData(&spec);
#else
        FSpMakeFSRef(&spec, &ref);
        result = LoadPilotData(&ref);
#endif
        OSCursorReset();
        ShowTheCursor();
        crashlog("open file setup 2");
        if (result == 0) {
            shipData[0].deathTimer = -1.0f;
            shipData[0].escapePods = -1;
            return 1;
        }
        if (result == kPilotWrongVersion) {
#if !TARGET_OS_MAC && NOVA_VER <= 10006
            GetIniIndString((char *)text, kRuntimeErrorStrList, kAlertPilotVersion);
            EVNoteAlertCString(text);
#else
            NoteRuntimeError(text, kAlertPilotVersion);
#endif
#if NOVA_VER > 10004
        } else if (result == kPilotHasJunk) {
            *missingResource = 1;
            return 1;
#endif
        }
        return 0;
    } else {
#if !TARGET_OS_MAC
        CommDlgExtendedError();
#endif
        OSCursorReset();
        ShowTheCursor();
        return 0;
    }
}

// FUNCTION: EVNOVA 0x004ca120
// MAC: _OpenLastPilotFile i386 0x000764ad ppc 0x0007f2fc
void OpenLastPilotFile(void)
{
#if !TARGET_OS_MAC
    char name[256];
    char path[2048];
    uint32_t len;
    char *data;
#else
#if NOVA_VER <= 10010
    FSSpec spec;
    OSErr err;
#else
    FSRef ref;
#endif
    Str255 name;
    HFSUniStr255 uniName;
#endif
    short i;
    short j;

#if !TARGET_OS_MAC
    GetIniIndString(name, kFilenameStrList, kStrLastPilot);
    strcpy(path, pilotsFolder);
    strcat(path, name);
    data = (char *)LoadAFile(path, &len);
    if (data != NULL && data[len - 1] != 0) {
        data = (char *)ResizeAPointer(data, len + 1);
        data[len] = 0;
    }
    if (data != NULL && DoesPilotExist(data)) {
#else
    GetIndString(name, kFilenameStrList, kStrLastPilot);
    if (DoesPilotExist(name)) {
#endif
        DeleteAllComputerShips(1, 1);
        ResetPlayer(1);
        ResetPlayerRecord(1);
#if !TARGET_OS_MAC
        if (LoadPilotData(data) == 0) {
#else
        GetIndString(name, kFilenameStrList, kStrLastPilot);
#if NOVA_VER <= 10010
        err = FSMakeFSSpec(pilotsVRefNum, pilotsDirID, name, &spec);
        if (err == noErr)
            err = LoadPilotData(&spec);
        if (err == noErr) {
#else
        HFSNameGetUnicodeName(name, kTextEncodingUnknown, &uniName);
        if (FSMakeFSRefUnicode(&pilotsFolder, uniName.length, uniName.unicode, kTextEncodingUnknown, &ref) == noErr
            && LoadPilotData(&ref) == 0) {
#endif
#endif
            gameInProgress = 1;
            for (i = 0; i < kMaxSystems; i++) {
                if (systemData[i].loaded != 0 && systemData[i].exploreLevel > kSystemUnexplored)
                    ExploreNebulaeFromSystem(i);
            }
            for (j = 0; j < kMaxActiveMissions; j++) {
                if (currentMissionObjectives[j].active != 0) {
                    if ((currentMissions[j].flags & kMissionInfiniteAuxShips) != 0)
                        currentMissions[j].auxShipsLeft = currentMissions[j].auxShipCount;
                    currentMissions[j].auxShipDelay = RollAuxShipDelay();
                    currentMissions[j].auxShipsSpawned = 0;
                }
            }
        }
    }
#if !TARGET_OS_MAC
    if (data != NULL)
        DeallocAPointer(data);
#endif
}

/* with a licence: what the pilot has, into pilotlog.txt, if there is such a file */
// FUNCTION: EVNOVA 0x004ca2c0
// MAC: _DumpPilotLog i386 0x000739dc ppc 0x0007c8b0
#if !TARGET_OS_MAC
void DumpPilotLog(void)
#include "../engine/dumppilotlog.inc"
#endif

// FUNCTION: EVNOVA 0x004cb260
// MAC: _LoadPilotData i386 0x000750b5 ppc 0x0007dd04
#if TARGET_OS_MAC && NOVA_VER <= 10010
short LoadPilotData(FSSpec *spec)
#elif TARGET_OS_MAC
short LoadPilotData(const FSRef *ref)
#else
short LoadPilotData(char *path)
#endif
{
#if TARGET_OS_MAC && NOVA_VER <= 10010
    Boolean targetIsFolder;
    Boolean keepAlt;
    short resID;
    ResType resType;
    Boolean wasAliased;
    Handle h;
#elif TARGET_OS_MAC
    Boolean wasAliased;
    Boolean targetIsFolder;
    HFSUniStr255 uniName;
    Str255 hfsName;
    short resID;
    ResType resType;
    Handle h;
#endif
    char buf[64];
    Str255 text;
    FILE *f;

    short i;
    short j;
    short k;
    short stellar;
    short n;
    short err;
    uint32_t len;
#if NOVA_VER > 10004
    Boolean junk;
#endif
    int32_t parID;

    playerFileHand = NULL;
    altPlayerFileHand = NULL;
#if TARGET_OS_MAC && NOVA_VER <= 10010
    keepAlt = 0;
#endif
#if NOVA_VER > 10004
    junk = 0;
#endif

#if TARGET_OS_MAC
#if NOVA_VER <= 10010
    parID = spec->parID;
    err = ResolveAliasFile(spec, true, &targetIsFolder, &wasAliased);
    if (err == noErr && !targetIsFolder && spec->parID == parID) {
    pilotResNum = FSpOpenResFile(spec, fsRdWrPerm);
#else
    if (FSResolveAliasFile((FSRef *)ref, true, &targetIsFolder, &wasAliased) == noErr
        && !targetIsFolder) {
    pilotResNum = EVOpenResourceFile(ref, fsRdWrPerm);
#endif
    if (pilotResNum != -1) {
    crashlog("load pilot data 1");
    playerFileHand = (PilotRec **)GetResource(kPilotFileType, kPilotResID);
    if (playerFileHand != NULL) {
        HNoPurge((Handle)playerFileHand);
#if NOVA_VER <= 10010
        err = DoEncryption((Handle)playerFileHand, kPilotCryptKey);
#else
        err = DoEncryption(*playerFileHand, GetHandleSize((Handle)playerFileHand), kPilotCryptKey);
#endif
        if (err == 0) {
#if TARGET_RT_LITTLE_ENDIAN
            FlipNpil(kPilotResID, *playerFileHand, GetHandleSize((Handle)playerFileHand), 0);
#endif
#else
    f = OpenAFile(path, "rb");
    if (f != NULL) {

    crashlog("load pilot data 1");
    len = fgetlong(f);
    if (len > 0) {
        playerFileHand = (PilotRec **)AllocAHandle2(len, 0);
        LockAHandle((Handle)playerFileHand);
        fread(*playerFileHand, len, 1, f);
        UnlockAHandle((Handle)playerFileHand);
    }
    if (playerFileHand != NULL) {
        LockAHandle((Handle)playerFileHand);
#ifdef CEFIX /* F02.03 */
        err = CE_DecryptIfNecessary(*playerFileHand, GetAHandleSize((Handle)playerFileHand),
                                    kPilotCryptKey);
#else
        err = DoEncryption(*playerFileHand, GetAHandleSize((Handle)playerFileHand),
                           kPilotCryptKey);
#endif
        UnlockAHandle((Handle)playerFileHand);

        if (err == 0) {
#endif
            crashlog("load pilot data 2");
            PropagateMissionBitEffects();
            HandleStellarSystemVisibility();

            stellar = (*playerFileHand)->stellar;
            shipData[0].lastStellar = stellar;
            if (stellar == -1) {
#if NOVA_VER > 10004
                junk = 1;
                crashlog("warning: pilot file stellar ID out of range");
#endif
                stellar = 0;
#if NOVA_VER > 10004
                for (i = 0; i < kMaxStellars; i++) {
                    if (stellarData[i].prepared) {
                        stellar = i;
                        break;
                    }
                }
#endif
            }
            shipData[0].curSystem = stellarData[stellar].system;
            if (shipData[0].curSystem < 0 || shipData[0].curSystem >= kMaxSystems)
                shipData[0].curSystem = FindSystemFromStellar(stellar);
#if NOVA_VER > 10004
            else if (systemData[shipData[0].curSystem].prepared == 0)
                shipData[0].curSystem = -1;
#endif
            if (shipData[0].curSystem < 0 || shipData[0].curSystem > kMaxSystems) {
#if NOVA_VER <= 10004
                FadeScreenIn();
                NoteRuntimeError(text, kAlertPilotCorrupt);
                crashlog("error: player system ID out of range");
                ExitToShell();
#else
                junk = 1;
                crashlog("warning: pilot file system ID out of range");
                shipData[0].curSystem = 0;
                for (i = 0; i < kMaxSystems; i++) {
                    if (systemData[i].prepared) {
                        shipData[0].curSystem = i;
                        break;
                    }
                }
#endif
            }
            PropagateMissionBitEffects();
            HandleStellarSystemVisibility();

            shipData[0].pos.x = stellarData[stellar].pos.h;
            shipData[0].pos.y = stellarData[stellar].pos.v;
            shipData[0].heading = Rand(kFullCircle);
            mapScroll.h = systemData[shipData[0].curSystem].pos.h;
            mapScroll.v = systemData[shipData[0].curSystem].pos.v;

            shipData[0].type = (*playerFileHand)->shipType;
#if NOVA_VER > 10004
            if (shipClass[shipData[0].type].techLevel == kResAbsent) {
                junk = 1;
                crashlog("warning: pilot file ship class out of range");
                shipData[0].type = 0;
                for (i = 0; i < kMaxShipTypes; i++) {
                    if (shipClass[i].techLevel != kResAbsent) {
                        shipData[0].type = i;
                        break;
                    }
                }
            }
#endif

            for (i = 0; i <= kLastCommodity; i++)
                shipData[0].cargo[i] = (*playerFileHand)->cargo[i];

            for (i = 0; i < kMaxOutfits; i++) {
                shipSystems[i] = (*playerFileHand)->outfits[i];
#if NOVA_VER > 10004
                if (shipSystems[i] > 0 && outfitSystem[i].techLevel == kOutfTechAbsent) {
                    junk = 1;
                    LogNumber("warning: pilot file has invalid outfit item ID ", i + kFirstResourceID);
                    shipSystems[i] = 0;
                }
#endif
            }

            shipData[0].shield = ShipShieldCapacity(shipData);
            shipData[0].armor = ShipArmorCapacity(shipData);
            shipData[0].fuel = (*playerFileHand)->fuel;
            gameTime.month = (*playerFileHand)->month;
            gameTime.day = (*playerFileHand)->day;
            gameTime.year = (*playerFileHand)->year;

            for (i = 0; i < kMaxSystems; i++)
                systemData[i].exploreLevel = (*playerFileHand)->explore[i];
            for (i = 0; i < kMaxSystems; i++)
                playerRecord[i] = (*playerFileHand)->legalStatus[i];

            for (i = 0; i < kMaxWeapTypes; i++) {
                shipData[0].weap[i].count = (*playerFileHand)->weapCount[i];
                shipData[0].weap[i].ammo = (*playerFileHand)->weapAmmo[i];
#if NOVA_VER > 10004
                if (shipData[0].weap[i].count > 0 && weaponStats[i].guidance == kResAbsent) {
                    junk = 1;
                    LogNumber("warning: pilot file has invalid weapon ID ", i + kFirstResourceID);
                    shipData[0].weap[i].count = 0;
                }
                if (shipData[0].weap[i].ammo > 0 && weaponStats[i].guidance == kResAbsent) {
                    junk = 1;
                    LogNumber("warning: pilot file has invalid weapon ammo ID ", i + kFirstResourceID);
                    shipData[0].weap[i].ammo = 0;
                }
#endif
            }

            shipData[0].credits = (*playerFileHand)->credits;
            playerKills = (*playerFileHand)->kills;

            crashlog("load pilot data 3");
            for (k = 0; k < kMaxActiveMissions; k++) {
                currentMissionObjectives[k] = (*playerFileHand)->objectives[k];
                currentMissions[k] = (*playerFileHand)->missions[k];
                if (currentMissionObjectives[k].active != 0) {
                    SetMissionDeadline(&currentMissionObjectives[k].dueDate,
                                  currentMissions[k].timeLeft);
                    currentMissions[k].shipName[0] = 0;
                    currentMissions[k].shipSubtitle[0] = 0;
                    if (currentMissions[k].specialShipNameStrID >= kFirstResourceID &&
                        currentMissions[k].specialShipNameIndex >= 1) {
                        GetIndString(text, currentMissions[k].specialShipNameStrID,
                                     currentMissions[k].specialShipNameIndex);
                        strncpy(currentMissions[k].shipName, (char *)text, 63);
                    }
                    if (currentMissions[k].specialShipSubtitleStrID >= kFirstResourceID &&
                        currentMissions[k].specialShipSubtitleIndex >= 1) {
                        GetIndString(text, currentMissions[k].specialShipSubtitleStrID,
                                     currentMissions[k].specialShipSubtitleIndex);
                        strncpy(currentMissions[k].shipSubtitle, (char *)text, 63);
                    }
                    if ((currentMissions[k].flags & kMissionInfiniteAuxShips) != 0)
                        currentMissions[k].auxShipsLeft = currentMissions[k].auxShipCount;
                    currentMissions[k].auxShipDelay = RollAuxShipDelay();
                    currentMissions[k].auxShipsSpawned = 0;
                }
            }

#if TARGET_OS_MAC
            for (i = 0; i < kMaxMissionBits; i++) {
                missionBit[i] = (*playerFileHand)->missionBits[i];
            }
#else
            i = 0;
            do {
                missionBit[i] = (*playerFileHand)->missionBits[i];
            } while (++i < kMaxMissionBits);
#endif

            for (i = 0; i < kMaxStellars; i++) {
                if (stellarData[i].prepared)
                    stellarData[i].dominated = (*playerFileHand)->stellarDominated[i];
                else
                    stellarData[i].dominated = 0;
            }

            DeleteAllComputerShips(1, 1);

            for (i = 0; i < kMaxShips; i++) {
                j = -1;
#if NOVA_VER <= 10004
                if ((*playerFileHand)->escortType[i] >= 0) {
                    if ((*playerFileHand)->escortType[i] < kPilotEscortHired) {
                        j = SpawnEscort((*playerFileHand)->escortType[i], -1);
                        if (j != -1) {
                            shipData[j].hired = 0;
                            if ((*playerFileHand)->escortSell[i] != 0)
                                shipData[j].sellOnLanding = 1;
                        }
                    } else {
                        j = SpawnEscort((*playerFileHand)->escortType[i] - kPilotEscortHired, -1);
                        if (j != -1)
                            shipData[j].hired = 1;
                    }
                    if (j != -1 && (*playerFileHand)->escortUpgrade[i] != 0)
                        shipData[j].upgradeOnLanding = 1;
                }
#else
                if ((*playerFileHand)->escortType[i] >= 0) {
                    n = (*playerFileHand)->escortType[i] % kPilotEscortHired;
                    if (shipClass[n].techLevel == kResAbsent) {
                        junk = 1;
                        crashlog("warning: pilot file has invalid escort ship type");
                    } else {
                        j = SpawnEscort(n, -1);
                        if (j != -1) {
                            if ((*playerFileHand)->escortType[i] < kPilotEscortHired) {
                                shipData[j].hired = 0;
                                if ((*playerFileHand)->escortSell[i] != 0)
                                    shipData[j].sellOnLanding = 1;
                            } else {
                                shipData[j].hired = 1;
                            }
                            if ((*playerFileHand)->escortUpgrade[i] != 0)
                                shipData[j].upgradeOnLanding = 1;
                        }
                    }
                }
#endif
                if ((*playerFileHand)->fighterType[i] >= 0 &&
                    (*playerFileHand)->fighterType[i] < kMaxShipTypes) {
#if NOVA_VER <= 10004
                    j = SpawnEscort((*playerFileHand)->fighterType[i], -1);
                    if (j != -1) {
                        shipData[j].aiType = kAITypeFighter;
                        shipData[j].hired = 0;
                        AISetup(&shipData[j]);
                    }
#else
                    if (shipClass[(*playerFileHand)->fighterType[i]].techLevel == kResAbsent) {
                        junk = 1;
                        crashlog("warning: pilot file has invalid fighter ship type");
                    } else {
                        j = SpawnEscort((*playerFileHand)->fighterType[i], -1);
                        if (j != -1) {
                            shipData[j].aiType = kAITypeFighter;
                            shipData[j].hired = 0;
                            AISetup(&shipData[j]);
                            if ((*playerFileHand)->fighterVoice[i] != -1)
                                shipData[j].voiceClass = (*playerFileHand)->fighterVoice[i];
                        }
                    }
#endif
                }
#if NOVA_VER <= 10004
                if ((*playerFileHand)->fighterVoice[i] != -1 && j != -1)
                    shipData[j].voiceClass = (*playerFileHand)->fighterVoice[i];
#endif
            }

#if TARGET_OS_MAC
            HPurge((Handle)playerFileHand);
            ReleaseResource((Handle)playerFileHand);
#else
            DeallocAHandle(playerFileHand);
#endif
            crashlog("load pilot data 4");
        }
    } else {
#if TARGET_OS_MAC
        CloseResFile(pilotResNum);
#else
        fclose(f);
#endif
        return kPilotUnreadable;
    }

    crashlog("load pilot data 5");
#if TARGET_OS_MAC
    altPlayerFileHand = (PilotRec2 **)GetResource(kPilotFileType, kGalaxyResID);
    if (altPlayerFileHand != NULL) {
        HNoPurge((Handle)altPlayerFileHand);
#if NOVA_VER <= 10010
        err = DoEncryption((Handle)altPlayerFileHand, kPilotCryptKey);
#else
        err = DoEncryption(*altPlayerFileHand, GetHandleSize((Handle)altPlayerFileHand),
                           kPilotCryptKey);
#endif
        if (err == 0) {
#if TARGET_RT_LITTLE_ENDIAN
            FlipNpil(kGalaxyResID, *altPlayerFileHand,
                     GetHandleSize((Handle)altPlayerFileHand), 0);
#endif
            crashlog("load pilot data 6");
            if ((*altPlayerFileHand)->version == kBetaPilotVersion) {
                HUnlock((Handle)altPlayerFileHand);
                HPurge((Handle)altPlayerFileHand);
                CloseResFile(pilotResNum);
                return kPilotBetaFile;
            }
            if ((*altPlayerFileHand)->version < kPilotVersion) {
                HUnlock((Handle)altPlayerFileHand);
                HPurge((Handle)altPlayerFileHand);
                CloseResFile(pilotResNum);
                return kPilotWrongVersion;
            }
#else
    len = fgetlong(f);
    if (len > 0) {
        altPlayerFileHand = (PilotRec2 **)AllocAHandle2(len, 0);
        LockAHandle((Handle)altPlayerFileHand);
        fread(*altPlayerFileHand, len, 1, f);
        UnlockAHandle((Handle)altPlayerFileHand);
    }
    if (altPlayerFileHand != NULL) {
        LockAHandle((Handle)altPlayerFileHand);
#ifdef CEFIX /* F02.04 */
        err = CE_DecryptIfNecessary(*altPlayerFileHand,
                                    GetAHandleSize((Handle)altPlayerFileHand), kPilotCryptKey);
#else
        err = DoEncryption(*altPlayerFileHand, GetAHandleSize((Handle)altPlayerFileHand),
                           kPilotCryptKey);
#endif
        UnlockAHandle((Handle)altPlayerFileHand);

        if (err == 0) {
            crashlog("load pilot data 6");
            if ((*altPlayerFileHand)->version == kBetaPilotVersion) {
                UnlockAHandle((Handle)altPlayerFileHand);
                DeallocAHandle(altPlayerFileHand);
                fclose(f);
                return kPilotBetaFile;
            }
            if ((*altPlayerFileHand)->version < kPilotVersion) {
                UnlockAHandle((Handle)altPlayerFileHand);
                DeallocAHandle(altPlayerFileHand);
                fclose(f);
                return kPilotWrongVersion;
            }
#endif

            if ((*altPlayerFileHand)->strict == 1)
                strictPlay = 1;
            else
                strictPlay = 0;
            if ((*altPlayerFileHand)->gender == 1)
                playerGender = 1;
            else
                playerGender = 0;

            strncpy((char *)playerNickname, (*altPlayerFileHand)->nickname, 64);
            playerPaint = (*altPlayerFileHand)->paint;

            for (i = 0; i < kMaxStellars; i++) {
#if NOVA_VER <= 10004
                if (stellarData[i].dominated == 0) {
#else
                if (stellarData[i].prepared && stellarData[i].dominated == 0) {
#endif
                    stellarData[i].defShipsLeft = (*altPlayerFileHand)->defShipsLeft[i];
                    stellarData[i].daysDominated = (*altPlayerFileHand)->daysDominated[i];
                } else {
                    stellarData[i].defShipsLeft = 0;
                    stellarData[i].daysDominated = 0;
                }
            }

            for (i = 0; i < kMaxPersons; i++) {
                if (personData[i].aiType >= 1) {
#if NOVA_VER <= 10004
                    if ((*altPlayerFileHand)->persActive[i] != 0) {
#else
                    if (personData[i].prepared &&
                        (*altPlayerFileHand)->persActive[i] != 0) {
#endif
                        personData[i].loaded = 1;
                        if ((*altPlayerFileHand)->persGrudge[i] != 0)
                            personData[i].grudge = 1;
                        else
                            personData[i].grudge = 0;
                    } else {
                        personData[i].loaded = 0;
                        personData[i].grudge = 0;
                    }
                } else {
                    personData[i].loaded = 0;
                }
            }

            for (i = 0; i < kMaxRanks; i++) {
                if ((*altPlayerFileHand)->rankOwned[i] == 0) {
                    rankData[i].active = 0;
#if NOVA_VER <= 10004
                } else {
                    rankData[i].active = 1;
                }
#else
                } else if (rankData[i].loaded) {
                    rankData[i].active = 1;
                } else {
                    junk = 1;
                    crashlog("warning: pilot file contains invalid rank");
                    rankData[i].active = 0;
                }
#endif
            }

            crashlog("load pilot data 7");
            seenIntroScreen = (*altPlayerFileHand)->seenIntro;
            lastMissionStellar = -1;

            for (i = 0; i < kMaxDisasters; i++) {
                if (disasterData[i].loaded != 0) {
                    disasterData[i].countdown = (*altPlayerFileHand)->disasterCountdown[i];
                    disasterData[i].stellarID = (*altPlayerFileHand)->disasterStellar[i];
                } else {
                    disasterData[i].countdown = 0;
                    disasterData[i].stellarID = -1;
                }
            }

            for (i = 0; i < kMaxJunks; i++) {
                junkData[i].held = (*altPlayerFileHand)->junkHeld[i];
#if NOVA_VER > 10004
                if (junkData[i].held > 0 && junkData[i].basePrice < 0) {
                    junk = 1;
                    crashlog("warning: pilot file contains invalid junk type");
                    junkData[i].held = 0;
                }
#endif
            }

            for (i = 0; i < kMaxCrons; i++) {
#if NOVA_VER > 10004
                if (cronEvent[i].loaded != 0) {
#endif
                    cronEvent[i].durationCounter = (*altPlayerFileHand)->cronDaysLeft[i];
                    cronEvent[i].holdoffCounter = (*altPlayerFileHand)->cronHoldoffLeft[i];
                    if (cronEvent[i].durationCounter >= 0 || cronEvent[i].holdoffCounter >= 0)
                        cronEvent[i].active = 1;
                    else
                        cronEvent[i].active = 0;
#if NOVA_VER > 10004
                } else {
                    cronEvent[i].active = 0;
                }
#endif
            }

#if TARGET_OS_MAC
            for (i = 0; i < kMaxSystems; i++) {
                systemData[i].reinforceDaysLeft = (*altPlayerFileHand)->reinforceDaysLeft[i];
            }
#else
            i = 0;
            do {
                systemData[i].reinforceDaysLeft = (*altPlayerFileHand)->reinforceDaysLeft[i];
            } while (++i < kMaxSystems);
#endif

            for (i = 0; i < kMaxStellars; i++) {
                if ((*altPlayerFileHand)->stellarDeadDays[i] > 0) {
                    stellarData[i].deadDaysLeft = (*altPlayerFileHand)->stellarDeadDays[i];
                    stellarData[i].strengthLeft = -1;
                } else {
                    stellarData[i].deadDaysLeft = -1;
                    stellarData[i].strengthLeft = stellarData[i].strength;
                }
            }

            for (i = 0; i < kEscortTypes; i++) {
                playerEscortOrders[i] = -1;
                if ((*altPlayerFileHand)->escortOrders[i] >= 0)
                    playerEscortOrders[i] = (*altPlayerFileHand)->escortOrders[i];
            }

            for (i = 1; i < kMaxShips; i++) {
                if (shipData[i].active && shipData[i].parentShip == 0)
                    shipData[i].escortOrder =
                        playerEscortOrders[shipClass[shipData[i].type].escortType];
            }

#if TARGET_OS_MAC
            for (i = 0; i <= 1; i++) {
                globalPriceFlux[i] = (*altPlayerFileHand)->priceFlux[0][i];
                localPriceFlux[i] = (*altPlayerFileHand)->priceFlux[1][i];
            }
#else
            i = 0;
            do {
                globalPriceFlux[i] = (*altPlayerFileHand)->priceFlux[0][i];
                localPriceFlux[i] = (*altPlayerFileHand)->priceFlux[1][i];
            } while (++i < 2);
#endif

            strncpy(datePrefix, (*altPlayerFileHand)->datePrefix, 15);
            strncpy(dateSuffix, (*altPlayerFileHand)->dateSuffix, 15);
            datePrefix[15] = 0;
            dateSuffix[15] = 0;

#if TARGET_OS_MAC
            HPurge((Handle)altPlayerFileHand);
#if NOVA_VER <= 10010
            if (!keepAlt)
#endif
                ReleaseResource((Handle)altPlayerFileHand);
#else
            DeallocAHandle(altPlayerFileHand);
#endif
            crashlog("load pilot data 8");
        }
    } else {
#if TARGET_OS_MAC
        CloseResFile(pilotResNum);
#else
        fclose(f);
#endif
        return kPilotUnreadable;
    }

    crashlog("load pilot data 9");
#if TARGET_OS_MAC
    h = GetResource(kPilotFileType, kGalaxyResID);
    if (h != NULL) {
        HNoPurge(h);
        GetResInfo(h, &resID, &resType, text);
        strncpy((char *)shipName, (char *)text, 64);
        HPurge(h);
        ReleaseResource(h);
    }
#if NOVA_VER <= 10010
    strncpy((char *)playerName, (char *)spec->name, 31);
    CloseResFile(pilotResNum);

    crashlog("making alias");
    MakeAlias(spec);
#else
    FSGetCatalogInfo(ref, kFSCatInfoNone, NULL, &uniName, NULL, NULL);
    UnicodeNameGetHFSName(uniName.length, uniName.unicode, kTextEncodingUnknown, false, hfsName);
    strncpy((char *)playerName, (char *)hfsName, 31);
    CloseResFile(pilotResNum);

    crashlog("making alias");
    MakeAlias(ref);
#endif
#else
    fgetstr(buf, 64, f);
    CStr2PStr((char *)shipName, buf);

    if (path[strlen(path) - 1] == ':')
        path[strlen(path) - 1] = 0;
    strncpy((char *)playerName, strrchr(path, ':') + 1, 31);
    if (strrchr((char *)playerName, '.'))
        *strrchr((char *)playerName, '.') = 0;
    CStr2PStr((char *)playerName, (char *)playerName);

    crashlog("making alias");
    MakeAlias(path);
#endif

    shipData[0].foldDir = 0;
    shipData[0].frameTimer = 0;
    shipData[0].foldSet = shipClass[shipData[0].type].baseSets - 1;
    shipData[0].shieldGlow = 0;
    shipData[0].weapGlow = 0;
    shipData[0].annoyance = 0;

    for (i = 1; i < kMaxShips; i++) {
        if (shipData[i].active && shipData[i].parentShip == 0) {
            if ((shipClass[shipData[i].type].shanFlags & kShanUnfoldsWhenFiring) != 0)
                shipData[i].foldSet =
                    shipClass[shipData[0].type].baseSets - 1; /* BUG: the player's class, not the escort's */
            else
                shipData[i].foldSet = 0;
        }
    }

    for (i = 0; i < kMaxShipTypes; i++) {
        shipClass[i].dailyHireRoll = Rand(kDailyRollRange) + 1;
        shipClass[i].dailySaleRoll = Rand(kDailyRollRange) + 1;
    }
    for (i = 0; i < kMaxOutfits; i++)
        outfitSystem[i].dailyRoll = Rand(kDailyRollRange) + 1;

    crashlog("dumping pilot log");
    DumpPilotLog();

#if TARGET_OS_MAC
    } else
        return kPilotUnreadable;
#endif
    } else
        return kPilotUnreadable;
#if NOVA_VER > 10004
    if (junk)
        return kPilotHasJunk; /* BUG: Windows leaves f open here */
#endif
#if !TARGET_OS_MAC
    fclose(f);
#endif
    return kPilotOK;
}

// FUNCTION: EVNOVA 0x004cd030
// MAC: _DoesPilotExist i386 0x00072def ppc 0x0007bc7c
#if TARGET_OS_MAC && NOVA_VER <= 10010
Boolean DoesPilotExist(ConstStr255Param name)
{
    short vRefNum;
    int32_t dirID;
    FSSpec spec;
    Str255 pname;
    OSErr err;

    err = HGetVol(pname, &vRefNum, &dirID); /* only its error counts */
    if (err == noErr) {
        pstrcpy(pname, (unsigned char *)name);
        err = FSMakeFSSpec(pilotsVRefNum, pilotsDirID, pname, &spec);
        if (err == fnfErr)
            return 0;
        if (err == noErr)
            return 1;
    }
    return 0;
}
#elif TARGET_OS_MAC
Boolean DoesPilotExist(ConstStr255Param name)
{
    FSRef ref;
    Str255 pname;
    HFSUniStr255 uniName;

    pstrcpy(pname, (unsigned char *)name);
    HFSNameGetUnicodeName(pname, kTextEncodingUnknown, &uniName);
    return FSMakeFSRefUnicode(&pilotsFolder, uniName.length, uniName.unicode,
                              kTextEncodingUnknown, &ref) == noErr;
}
#else
Boolean DoesPilotExist(const char *path)
{
    return DoesFileExist(path);
}
#endif

// FUNCTION: EVNOVA 0x004cd040
// MAC: _DeletePilotFile i386 0x00072e6b ppc 0x0007bcec
#if TARGET_OS_MAC && NOVA_VER <= 10010
void DeletePilotFile(ConstStr255Param name)
{
    FSSpec spec;
    Str255 pname;
    OSErr err;

    if (!DoesPilotExist(name))
        return;
    pstrcpy(pname, (unsigned char *)name);
    err = FSMakeFSSpec(pilotsVRefNum, pilotsDirID, pname, &spec);
    if (err == noErr)
        err = FSpDelete(&spec);
}
#elif TARGET_OS_MAC
void DeletePilotFile(ConstStr255Param name)
{
    FSRef ref;
    Str255 pname;
    HFSUniStr255 uniName;

    if (!DoesPilotExist(name))
        return;
    pstrcpy(pname, (unsigned char *)name);
    HFSNameGetUnicodeName(pname, kTextEncodingUnknown, &uniName);
    if (FSMakeFSRefUnicode(&pilotsFolder, uniName.length, uniName.unicode,
                           kTextEncodingUnknown, &ref) == noErr)
        FSDeleteObject(&ref);
}
#else
#if NOVA_VER <= 10006
void DeletePilotFile(const unsigned char *name)
#else
void DeletePilotFile(const char *name)
#endif
{
    char path[2048];
#if NOVA_VER <= 10006
    char fileName[256];
#endif

    strcpy(path, pilotsFolder);
#if NOVA_VER <= 10006
    PStr2CStr(fileName, name);
    strcat(path, fileName);
#else
    strcat(path, name);
#endif
    strcat(path, ".plt");
    if (!DoesPilotExist(path))
        return;
    DeleteAFile(path);
}
#endif

#if NOVA_VER > 10010
/* the ëbug resource of the last EVBugResourceFieldTest */
EBugRes **bugHandle;
#endif

/* one debug switch per field index; absent resource or out-of-range index = off */
// FUNCTION: EVNOVA 0x004cd0b0
// MAC: _EVBugResourceFieldTest i386 0x0007132c ppc 0x00079d48
Boolean EVBugResourceFieldTest(short field)
{
#if NOVA_VER <= 10010
    EBugRes **bugHandle;
#endif
    Boolean on;

    on = 0;
    if (field < 0 || field > kEBugLastField)
        return 0;
    bugHandle = (EBugRes **)GetResource(kEBugType, kFirstResourceID);
    if (bugHandle != NULL) {
        if ((*bugHandle)->flag[field] != 0)
            on = 1;
        ReleaseResource((Handle)bugHandle);
    }
    return on;
}

#if TARGET_OS_MAC && NOVA_VER <= 10010
OSErr GetSubfolderOfFile(short refNum, ConstStr255Param name, int32_t *dirID, short *vRefNum)
{
    FCBPBRec fcb;
    FSSpec spec;
    Boolean wasAliased;
    Boolean isFolder;
    Str255 fileName;
    CInfoPBRec *pb;
    OSErr err;

    fcb.ioRefNum = refNum;
    fcb.ioNamePtr = fileName;
    fcb.ioFCBIndx = 0;
    err = PBGetFCBInfoSync(&fcb);
    if (err == noErr) {
        fileName[0] = 0;
        pb = (CInfoPBRec *)NewPtrClear(sizeof(CInfoPBRec));
        if (pb != NULL) {
            spec.vRefNum = fcb.ioFCBVRefNum;
            spec.parID = fcb.ioFCBParID;
            BlockMove(name, spec.name, name[0] + 1);
            BlockMove(name, fileName, name[0] + 1);
            err = ResolveAliasFile(&spec, true, &isFolder, &wasAliased);
            if (err == noErr && wasAliased) {
                pb->dirInfo.ioNamePtr = spec.name;
                pb->dirInfo.ioVRefNum = spec.vRefNum;
                pb->dirInfo.ioDrDirID = spec.parID;
            } else {
                pb->dirInfo.ioNamePtr = fileName;
                pb->dirInfo.ioVRefNum = fcb.ioFCBVRefNum;
                pb->dirInfo.ioDrDirID = fcb.ioFCBParID;
            }
            pb->dirInfo.ioFDirIndex = 0;
            pb->dirInfo.ioCompletion = NULL;
            err = PBGetCatInfoSync(pb);
            if (err == noErr) {
                *dirID = pb->dirInfo.ioDrDirID;
                *vRefNum = pb->dirInfo.ioVRefNum;
            }
            DisposePtr((Ptr)pb);
        }
    }
    return err;
}
#endif

/* fills up a resource that was made for an older version */
// FUNCTION: EVNOVA 0x004cd100
// MAC: _AdjustHandleSize i386 0x00076bca ppc 0x0007f9fc
void AdjustHandleSize(Handle h, int32_t newSize)
#if TARGET_OS_MAC
{
    int32_t oldSize;
    Handle temp;

    if (h == NULL)
        return;
    if (GetHandleSize(h) == newSize)
        return;
    oldSize = GetHandleSize(h);
    temp = NewHandleClear(newSize);
    if (temp == NULL)
        return;
    HLock(temp);
    HLock(h);
    BlockMove(*h, *temp, oldSize < newSize ? oldSize : newSize);
    HUnlock(h);
    SetHandleSize(h, newSize);
    HLock(h);
    BlockMove(*temp, *h, newSize);
    HUnlock(h);
    HUnlock(temp);
    DisposeHandle(temp);
    ChangedResource(h);
    WriteResource(h);
}
#else
{
#if NOVA_VER > 10006
    int32_t size;
#endif

    if (h == NULL)
        return;
#if NOVA_VER <= 10006
    if (GetAHandleSize(h) != newSize)
        ResizeAHandle(h, newSize);
#else
    size = GetAHandleSize(h);
    if (size != newSize) {
        ResizeAHandle(h, newSize);
        if (size < newSize)
            memset(*h + size, 0, newSize - size);
    }
#endif
}
#endif

/* leaves the buffer empty if the list is missing or has no entries */
// FUNCTION: EVNOVA 0x004cd140
// MAC: _GetRandomIndString i386 0x00072ef7 ppc 0x0007bd74
#if !TARGET_OS_MAC && NOVA_VER <= 10006
void GetRandomIndString(unsigned char *str, int strListID)
#else
void GetRandomIndString(unsigned char *str, short strListID)
#endif
{
    Handle h;
    short count;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    Str255 text;
#endif

    str[0] = 0;
    h = GetResource(kStringListType, strListID);
    if (h != NULL) {
#if TARGET_OS_MAC
        HLock(h);
        BlockMove(*h, &count, sizeof(short));
        HUnlock(h);
        HPurge(h);
#else
        count = SwapEndianShort(&((StringListRec *)*h)->count);
#endif
        ReleaseResource(h);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        if (count > 0) {
            GetIndString(text, strListID, Rand(count) + 1);
            PStr2CStr((char *)str, text);
        }
#else
        if (count > 0)
            GetIndString(str, strListID, Rand(count) + 1);
#endif
    }
}

// FUNCTION: EVNOVA 0x004cd1a0
// MAC: _StrcatIndCString i386 0x00072f90 ppc 0x0007be0c
void StrcatIndCString(char *dst, short strListID, short index)
{
    unsigned char str[256];

    GetIndString(str, strListID, index);
    PtoCstr(str);
    strcat(dst, (char *)str);
}

#if !TARGET_OS_MAC && NOVA_VER <= 10006
// WIN106: 0x004d4b30
void StrcatIniIndString(char *dst, short strListID, short index)
{
    char str[256];

    GetIniIndString(str, strListID, index);
    strcat(dst, str);
}
#endif

// FUNCTION: EVNOVA 0x004cd1f0
// MAC: _DrawIndString i386 0x00072fd8 ppc 0x0007be50
void DrawIndString(short strListID, short index)
{
    unsigned char str[256];

    GetIndString(str, strListID, index);
    DrawString(str);
}

#if !TARGET_OS_MAC && NOVA_VER <= 10006
// WIN106: 0x004d4bc0
void DrawIniIndString(short strListID, short index)
{
    char text[256];

    GetIniIndString(text, strListID, index);
    DrawCString(text);
}
#endif

#if TARGET_OS_MAC
/* unused */
// MAC: _DeleteResourceByID i386 0x00073011 ppc 0x0007be84
OSErr DeleteResourceByID(ResType type, short id)
{
    short savedResFile;
    short homeFile;
    Handle h;

    savedResFile = CurResFile();
    h = GetResource(type, id);
    if (h != NULL) {
        homeFile = HomeResFile(h);
        UseResFile(homeFile);
        RemoveResource(h);
        UpdateResFile(homeFile);
        UseResFile(savedResFile);
    }
    return ResError();
}

/* unused */
// MAC: _DeleteResourceType i386 0x0007307f ppc 0x0007bef4
void DeleteResourceType(ResType type)
{
    short i;
    short savedResFile;
    short curFile;
    short homeFile;
    Handle h;

    curFile = savedResFile = CurResFile();
    /* BUG: i grows while the list shrinks: every other resource waits until i has wrapped */
    for (i = 1; CountResources(type) > 0; i++) {
        h = GetIndResource(type, i);
        if (h != NULL) {
            homeFile = HomeResFile(h);
            if (curFile != homeFile) {
                UpdateResFile(curFile);
                curFile = homeFile;
                UseResFile(homeFile);
            }
            RemoveResource(h);
            DisposeHandle(h);
        }
    }
    UpdateResFile(curFile);
    UseResFile(savedResFile);
}

#if NOVA_VER > 10010
/* lifts every window to the shielding level while the navigation dialog runs */
// MAC: _navEventHandler i386 0x00073123 ppc 0x0007bf9c
void navEventHandler(NavEventCallbackMessage selector, NavCBRecPtr parms, void *userData)
{
    int count;
    int *windows;
    int i;

    CGSGetWindowCount(_CGSDefaultConnection(), _CGSDefaultConnection(), &count);
    windows = malloc(count * sizeof(int));
    CGSGetWindowList(_CGSDefaultConnection(), _CGSDefaultConnection(), count, windows, &count);
    for (i = 0; i < count; i++)
        CGSSetWindowLevel(_CGSDefaultConnection(), windows[i], CGShieldingWindowLevel());
    free(windows);
}

// MAC: _MyOpenDocument i386 0x000731c5 ppc 0x0007c058
OSErr MyOpenDocument(const FSSpec *defaultSpec, FSSpec *outSpec)
{
    NavDialogCreationOptions options;
    AEDesc defaultLocation;
    NavTypeListHandle typeList;
    int32_t count;
    NavReplyRecord reply;
    DescType actualType;
    int32_t index;
    Size actualSize;
    NavDialogRef dialog;
    AEKeyword keyword;
    FSSpec spec;
    OSErr err;

    err = NavGetDefaultDialogCreationOptions(&options);
    if (err == noErr) {
        options.optionFlags |= kNavNoTypePopup | kNavSelectDefaultLocation;
        options.optionFlags ^= kNavAllowPreviews | kNavAllowMultipleFiles;
        err = AECreateDesc(typeFSS, defaultSpec, sizeof(FSSpec), &defaultLocation);
        if (err == noErr) {
            typeList = (NavTypeListHandle)NewHandleClear(sizeof(NavTypeList) + sizeof(OSType));
            HLock((Handle)typeList);
            (*typeList)->componentSignature = kNovaCreator;
            (*typeList)->osTypeCount = 1;
            (*typeList)->osType[0] = kPilotFileType;
            HUnlock((Handle)typeList);
            err = NavCreateGetFileDialog(&options, typeList, NULL, NULL, NULL, NULL, &dialog);
            NavCustomControl(dialog, kNavCtlSetLocation, &defaultLocation);
            NavDialogRun(dialog);
            NavDialogGetReply(dialog, &reply);
            DisposeHandle((Handle)typeList);
            if (err == noErr && reply.validRecord) {
                err = AECountItems(&reply.selection, &count);
                if (err == noErr) {
                    for (index = 1; index <= count; index++) {
                        if (AEGetNthPtr(&reply.selection, index, typeFSS, &keyword, &actualType,
                                        &spec, sizeof(FSSpec), &actualSize) == noErr)
                            memcpy(outSpec, &spec, sizeof(FSSpec));
                    }
                }
                err = NavDisposeReply(&reply);
            } else
                err = fnfErr;
            NavDialogDispose(dialog);
            ReleaseResource((Handle)typeList); /* BUG: the handle was disposed above */
            AEDisposeDesc(&defaultLocation);
        }
    }
    return err;
}
#endif
#endif

/* a resource's name ends at the last ';', a comment follows; the spaces before it go too */
// FUNCTION: EVNOVA 0x004cd230
// MAC: _TrimResourceName i386 0x000717ac ppc 0x0007a208
void TrimResourceName(unsigned char *name)
{
    short i;
    short len;
    Boolean seen;

    seen = 0;
    len = name[0];
    for (i = name[0]; i >= 1; i--) {
        if (!seen) {
            if (name[i] == ';') {
                seen = 1;
                len = i - 1;
            }
        } else if (name[i] == ' ') {
            len = i - 1;
        } else if (name[i] != ';') {
            len = i;
            break;
        }
    }
    name[0] = len;
}

/* the New Pilot screen starts on whichever character carries the flag */
// FUNCTION: EVNOVA 0x004cd290
// MAC: _GetDefaultCharResourceName i386 0x00077100 ppc 0x00080030
void GetDefaultCharResourceName(unsigned char *name)
{
    short i;
    short count;
    short id;
    uint32_t type;

    count = CountResources(kCharType);
#if TARGET_OS_MAC
    pstrcpy(name, "\p");
#else
    pstrcpy(name, (unsigned char *)"\0");
#endif
    for (i = 0; i < count; i++) {
        if (name[0] == 0) {
            charFileHand = NULL;
            charFileHand = (CharRes **)GetIndResource(kCharType, i + 1);
            if (charFileHand != NULL) {
                if (((*charFileHand)->flags & kCharIsDefault) != 0)
                    GetResInfo((Handle)charFileHand, &id, &type, name);
                AdjustHandleSize((Handle)charFileHand, sizeof(CharRes));
                ReleaseResource((Handle)charFileHand);
            }
        }
    }
}

#define kMaxIntroDelay       300
/* for a scenario that lacks a chär */
#define kDefaultIntroDesc    32765
#define kDefaultIntroPictID  8200

/* 0 if there is none */
// FUNCTION: EVNOVA 0x004cd350
// MAC: _GetCharResourceShipType i386 0x000770a1 ppc 0x0007ffb4
short GetCharResourceShipType(const unsigned char *name)
{
    short index;

    charFileHand = (CharRes **)GetNamedResource(kCharType, name);
    if (charFileHand != NULL) {
        index = (*charFileHand)->shipType;
        if (index >= kFirstResourceID)
            index -= kFirstResourceID;
        else
            index = 0;
        AdjustHandleSize((Handle)charFileHand, sizeof(CharRes));
        ReleaseResource((Handle)charFileHand);
    } else {
        index = 0;
    }
    return index;
}

// FUNCTION: EVNOVA 0x004cd3b0
// MAC: _GetCharResourceIntroIDs i386 0x00076fa9 ppc 0x0007fe5c
void GetCharResourceIntroIDs(const unsigned char *name, short *introText, short *pics,
                  short *delays)
{
    short i;

    charFileHand = (CharRes **)GetNamedResource(kCharType, name);
    if (charFileHand != NULL) {
        *introText = (*charFileHand)->introTextID;
        for (i = 0; i < kIntroSlides; i++) {
            pics[i] = (*charFileHand)->introPICT[i];
            delays[i] = (*charFileHand)->introDelay[i];
            if (pics[i] >= kFirstResourceID) {
                if (delays[i] < 0)
                    delays[i] = 0;
                if (delays[i] > kMaxIntroDelay)
                    delays[i] = kMaxIntroDelay;
            } else {
                pics[i] = -1;
                delays[i] = 0;
            }
        }
        AdjustHandleSize((Handle)charFileHand, sizeof(CharRes));
        ReleaseResource((Handle)charFileHand);
    } else {
        *introText = kDefaultIntroDesc;
        pics[0] = kDefaultIntroPictID;
        delays[0] = 10;
        for (i = 1; i < kIntroSlides; i++) {
            pics[i] = -1;
            delays[i] = 0;
        }
    }
}

#define kFallbackCredits      10000
#define kFallbackDate         2250

/* begins a pilot by this scenario; applyStats: ship, credits and records too */
// FUNCTION: EVNOVA 0x004cd4b0
// MAC: _ActivateCharResource i386 0x00076cb6 ppc 0x0007faf0
void ActivateCharResource(const unsigned char *name, Boolean applyStats)
{
    short i;
    short n;
    short govt;
    short filled;

    charFileHand = (CharRes **)GetNamedResource(kCharType, name);
    if (charFileHand != NULL) {
        LockAHandle((Handle)charFileHand);
        if (applyStats) {
            shipData->credits = (*charFileHand)->cash;
            if (shipData->credits < 0)
                shipData->credits = 0;
            shipData->type = (*charFileHand)->shipType;
            if (shipData->type >= kFirstResourceID)
                shipData->type -= kFirstResourceID;
            else
                shipData->type = 0;
            playerKills = (*charFileHand)->kills;

            filled = 0;
            for (i = 0; i < kStartSystSlots; i++)
                if ((*charFileHand)->startSyst[i] >= kFirstResourceID)
                    filled++;
            if (filled > 0) {
                do {
                    i = Rand(kStartSystSlots);
                } while ((*charFileHand)->startSyst[i] < kFirstResourceID);
                shipData->curSystem =
                    ((*charFileHand)->startSyst[i] - kFirstResourceID);
            } else {
                shipData->curSystem = 0;
            }

            for (i = 0; i < kGovtSlots; i++) {
                govt = (*charFileHand)->govt[i];
                if (govt >= kFirstResourceID) {
                    govt -= kFirstResourceID;
                    for (n = 0; n < kMaxSystems; n++) {
                        if (GovtAllies(systemData[n].govt, govt))
                            playerRecord[n] =
                                (*charFileHand)->standing[i];
                        else if (GovtEnemies(systemData[n].govt, govt))
                            playerRecord[n] =
                                -(*charFileHand)->standing[i];
                    }
                }
            }

            scenarioStartDate.day = (*charFileHand)->startDay;
            scenarioStartDate.month = (*charFileHand)->startMonth;
            scenarioStartDate.year = (*charFileHand)->startYear;
            strcpy(datePrefix, (*charFileHand)->prefix);
            strcpy(dateSuffix, (*charFileHand)->suffix);
        } else {
            crashlog_mission_bit_set("starting character", (char *)name, 1, -1,
                                     (*charFileHand)->onStart);
            EvalMissionBitSetString((*charFileHand)->onStart);
        }

        UnlockAHandle((Handle)charFileHand);
        AdjustHandleSize((Handle)charFileHand, sizeof(CharRes));
        ReleaseResource((Handle)charFileHand);
    } else {
        shipData->credits = kFallbackCredits;
        shipData->type = 0;
        shipData->curSystem = 0;
        playerKills = 0;
        scenarioStartDate.day = 1;
        scenarioStartDate.month = 1;
        scenarioStartDate.year = kFallbackDate;
        strcpy(datePrefix, "");
        strcpy(dateSuffix, "");
    }
}

#if TARGET_API_MAC_CARBON && NOVA_VER <= 10010
OSErr MyOpenDocument(const FSSpec *defaultSpec, FSSpec *outSpec)
{
    NavDialogOptions options;
    AEDesc defaultLocation;
    OSErr err;
    int32_t index;
    NavReplyRecord reply;
    int32_t count;
    AEKeyword keyword;
    DescType actualType;
    Size actualSize;
    FSSpec spec;
    NavTypeListHandle typeList;

    err = NavGetDefaultDialogOptions(&options);
    if (err == noErr) {
        options.dialogOptionFlags |= kNavSelectDefaultLocation;
        options.dialogOptionFlags |= kNavNoTypePopup;
        options.dialogOptionFlags ^= kNavAllowPreviews;
        options.dialogOptionFlags ^= kNavAllowMultipleFiles;
        err = AECreateDesc(typeFSS, defaultSpec, sizeof(FSSpec), &defaultLocation);
        if (err == noErr) {
            typeList = (NavTypeListHandle)GetResource('open', 128);
            if (NavGetFile(&defaultLocation, &reply, &options, NULL, NULL, NULL, typeList, NULL) == noErr
                && reply.validRecord) {
                if (AECountItems(&reply.selection, &count) == noErr) {
                    for (index = 1; index <= count; index++) {
                        if (AEGetNthPtr(&reply.selection, index, typeFSS, &keyword, &actualType,
                                        &spec, sizeof(FSSpec), &actualSize) == noErr)
                            *outSpec = spec;
                    }
                }
                err = NavDisposeReply(&reply);
            } else
                err = fnfErr;
            if (typeList != NULL)
                ReleaseResource((Handle)typeList);
            AEDisposeDesc(&defaultLocation);
        }
    }
    return err;
}
#endif

#define kCheckedTypes        23

/* changed game data end an unlicensed game */
// FUNCTION: EVNOVA 0x004cd7e0
// MAC: _VerifyResourceChecksums i386 0x000733f8 ppc 0x0007c224
#if NOVA_VER <= 10002
short VerifyResourceChecksums(void)
#else
void VerifyResourceChecksums(void)
#endif
{
    unsigned char alert[256];
    uint32_t resType[kCheckedTypes];
    short t;
    short i;
    Handle h;
    short n;
    int32_t sum;
    uint32_t expected;

    resType[0] = kBoomType;
    resType[1] = kCharType;
    resType[2] = kColrType;
    resType[3] = kCronType;
    resType[4] = kDudeType;
    resType[5] = kFletType;
    resType[6] = kGovtType;
    resType[7] = kIntfType;
    resType[8] = kJunkType;
    resType[9] = kMisnType;
    resType[10] = kNebuType;
    resType[11] = kOutfType;
    resType[12] = kOopsType;
    resType[13] = kPersType;
    resType[14] = kRankType;
    resType[15] = kRoidType;
    resType[16] = kShipType;
    resType[17] = kSpinType;
    resType[18] = kSpobType;
    resType[19] = kSystType;
    resType[20] = kWeapType;
    resType[21] = kYearType;
    resType[22] = kIntfType; /* a second time: counted twice */

    if (IS_REGISTERED())
        return;

    sum = 0;
    expected = 0;
    for (t = 0; t < kCheckedTypes; t++) {
        IterateInGameEventLoop(1);
        n = CountResources(resType[t]);
        if (n > 0) {
            for (i = 0; i < n; i++) {
                h = NULL;
                h = GetIndResource(resType[t], i + 1);
                if (h != NULL) {
                    LockAHandle(h);
                    sum += MemoryChecksum(*h, GetAHandleSize(h));
                    UnlockAHandle(h);
                    ReleaseResource(h);
                    h = NULL;
                }
            }
        }
    }

    h = GetIndResource(kChecksumResType, 1);
    if (h != NULL) {
        LockAHandle(h);
#if TARGET_OS_MAC
        expected = EndianU32_BtoN(**(uint32_t **)h);
#else
        expected = **(uint32_t **)h;
#endif
        UnlockAHandle(h);
        ReleaseResource(h);
    }
    if (sum != expected) {
        ShowTheCursor();
#if !TARGET_OS_MAC && NOVA_VER <= 10006
        GetIniIndString((char *)alert, kRuntimeErrorStrList, kStrBadChecksum);
        EVNoteAlertCString(alert);
#else
        NoteRuntimeError(alert, kStrBadChecksum);
#endif
        ExitToShell();
    }
}
