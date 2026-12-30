/* strings, numbers, dates, randomness and resource plumbing */
#ifndef GAMEUTIL_H
#define GAMEUTIL_H
#include "burger.h"
#include "gametypes.h"
#include "shipobj.h"

#ifdef __cplusplus
extern "C" {
#endif

extern void CenterPict(PicHandle pict, Rect *bounds);
extern void CheckLoMem(void);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void DateToLongString(GameDate *date, char *out);
extern void DateToMedString(GameDate *date, char *out);
extern void DueDateToLongString(DateTimeRec *date, char *out);
/* the old port takes the struct's address */
#define DateToLongString(date, out) (DateToLongString)(&(date), out)
#define DateToMedString(date, out) (DateToMedString)(&(date), out)
#define DueDateToLongString(date, out) (DueDateToLongString)(&(date), out)
#else
extern void DateToLongString(GameDate date, char *out);
extern void DateToMedString(GameDate date, char *out);
#define DueDateToLongString DateToLongString
#endif
extern void StrcatIndCString(char *dst, short strListID, short index);
/* 1.0.6's port reads the number words from the INI file */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void StrcatIniIndString(char *dst, short strListID, short index);
#define StrcatNumberWord(dst, n) StrcatIniIndString(dst, kDateNumberStrList, (n) + kNumberWordBase)
#else
#define StrcatNumberWord(dst, n) StrcatIndCString(dst, kDateNumberStrList, (n) + kNumberWordBase)
#endif
extern void DrawCommaNumber(int32_t value);
extern void StrcatCommaNumber(int32_t value, char *dst);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern unsigned char shieldString[kShieldStrings][256];
extern unsigned char armorString[kArmorStrings][256];
extern unsigned char newbieString[kNewbieStrings][256];
EXTERN_CPP_END
#pragma cplusplus reset
extern Boolean LoadPluginString(short id, char *dst);
extern void AdjustHandleSize(Handle h, int32_t newSize);
extern void PutSpriteInLayer(struct SpriteRec *sprite,
                             struct SpriteLayerRec *layer);
extern Boolean EVBugResourceFieldTest(short field);
extern Boolean ShipCanSelfRepair(ShipObj *ship);
struct RLEPixelData;
extern void FixupRLEPixelData(unsigned char *tokens, struct RLEPixelData *header);
extern void GetCharResourceIntroIDs(const unsigned char *name, short *introText, short *pics,
                         short *delays);
extern void FixupResourceByType(Handle h, uint32_t type);
extern struct LinkedList_t *LinkedListNew(void);
extern short FindSystemFromStellar(short stellar);
extern short GetCharResourceShipType(const unsigned char *name);
extern void GetPlayerContributeBits(uint32_t *lo, uint32_t *hi);
extern void GetDefaultCharResourceName(unsigned char *name);
#if !TARGET_OS_MAC || NOVA_VER > 10010
extern Handle GetNamedResource(uint32_t type, const unsigned char *name);
#endif
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern void GetRandomIndString(unsigned char *str, int strListID);
#else
extern void GetRandomIndString(unsigned char *str, short strListID);
#endif
extern void HideCursorSprite(void);
extern void LoadAdvice(void);
extern void LoadDescription(char *dst, short id);
extern void LoadObjectData(void);
extern void LoadStrings(void);
extern void ParseTextDescription(void);
extern void PlayQTMovieFromDesc(short id);
#if !TARGET_OS_MAC && NOVA_VER <= 10006
extern int PlayerHasFightersOfOutfitType(int outfitIndex);
#else
extern short PlayerHasFightersOfOutfitType(short outfitIndex);
#endif
extern short Rand(short range);
#if TARGET_OS_MAC
#ifndef IMPLICIT_RESOURCEEXISTS /* the 1.1.1 Setup.c calls it undeclared (implicit int) */
extern Boolean ResourceExists(uint32_t type, short id);
#endif
#else
extern Boolean ResourceExists(uint32_t type, short id);
#endif
extern Boolean ResourceRecordExists(uint32_t type, short id);
extern ResRecord *FindResourceRecord(uint32_t type, short id);
extern Boolean ShipIsDerelict(ShipObj *ship);
extern short StellarNumHyperLinks(SpobRecord *spob);
extern void TrimResourceName(unsigned char *name);
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern struct ColrRes **colorFileHand;
extern RGBColor escortMenuColor;
extern struct BoomRes **boomFileHand;
extern struct CronRes **cronFileHand;
extern unsigned char descMovieName[256];
extern short descFlags;
extern struct DescRes **textFileHand;
#if NOVA_VER > 10004
#define kDescRankGovts  2       /* <PRK>'s and <SRK>'s */
#else
#define kDescRankGovts  1       /* one for both */
#endif
extern short descRankGovt[kDescRankGovts];
extern struct DudeRes **dudeFileHand;
extern struct FletRes **fleetFileHand;
extern struct GovtRes **govtFileHand;
extern struct JunkRes **junkFileHand;
extern struct NebuRes **nebulaFileHand;
extern struct OopsRes **disasterFileHand;
extern struct OutfRes **outfitSystemFileHand;
extern unsigned char outfitShortNames[kMaxOutfits][256];
extern struct PersRes **personFileHand;
extern uint32_t randomSeed;
extern struct RankRes **rankFileHand;
extern int32_t gResourcesReleased;
extern struct LinkedList_t *gResChain; /* the open RezFiles, BurgerLib's list */
extern struct RoidRes **asteroidFileHand;
extern struct ShipRes **shipClassFileHand;
extern unsigned char shipMovieFilenames[kMaxShipTypes][256];
extern unsigned char shipyardShortNames[kMaxShipTypes][256];
extern struct SpobRes **stellarFileHand;
extern struct SystRes **systemFileHand;
extern struct WeapRes **weaponFileHand;
extern short jumpSoundLength[2];
EXTERN_CPP_END
#pragma cplusplus reset
extern short pstrcmp(const unsigned char *a, const unsigned char *b);

extern void pstrcpy(unsigned char *dst, unsigned char *src);
extern void CullNameString(unsigned char *name);
extern short WarpSoundDuration(void);

extern Word ResourceInit(RezHeader_t *rez, const char *path, uint32_t start);
extern void *ResourceLoadByName(RezHeader_t *rez, const char *name);
#if TARGET_OS_MAC || NOVA_VER > 10006
extern void *SaveBuffer(void);
#endif
struct _FILE;
#if TARGET_OS_MAC
/* the plug-in scan's file type: any */
#define kAnyPluginType '????'
/* a plug-in file's type, 'Np' 0x95 'f' (MacRoman) */
#define kPlugInFileType 0x4e709566
/* a data file's, 'ND' 0x8a 't' */
#define kNovaDataFileType 0x4e448a74
#if NOVA_VER <= 10010
#if NOVA_VER > 10004
extern short CountEVPlugins(short refNum, ConstStr255Param folderName, OSType type, evn_FILE *log);
extern short OpenEVPlugins(short refNum, ConstStr255Param folderName, OSType type, evn_FILE *log);
#else
extern short CountEVPlugins(short refNum, ConstStr255Param folderName, OSType type);
extern short OpenEVPlugins(short refNum, ConstStr255Param folderName, OSType type);
#endif
extern OSErr GetSubfolderOfFile(short refNum, ConstStr255Param name, int32_t *dirID, short *vRefNum);
extern OSErr GetPluginSubfolder(short refNum, ConstStr255Param name, int32_t *dirID, short *vRefNum);
#else
extern short CountEVPlugins(FSRef folder, OSType type);
extern short OpenEVPlugins(FSRef folder, OSType type);
#endif
extern short gARef;
#elif NOVA_VER <= 10006
extern short CountEVPlugins(const char *path, const char *ext);
extern short OpenEVPlugins(const char *path, const char *ext);
#else
extern short CountEVPlugins(const char *path, const char *ext, evn_FILE *log);
extern short OpenEVPlugins(const char *path, const char *ext, evn_FILE *log);
#endif
extern void ResourceDetach(RezHeader_t *rez, Word index);
extern Word ResourceGetIDFromHandle(RezHeader_t *rez, Handle h, int32_t *idFound,
                                    char *nameBuf, Word nameBufSize);
extern void ResourcePurgeCache(RezHeader_t *rez);
extern void ResourceRelease(RezHeader_t *rez, Word index);
extern void MungeForSymbol(char *needle, char *replacement);
struct DudeRecord;
extern short SelectShipFieldFromDude(struct DudeRecord *dude,
                                     unsigned char allowAll);
extern short GenericRandomShipSpawn(short sys, short reserve);
extern short SpecificDudeSpawn(short dude, short sys, short reserve,
                               unsigned char allowAll);
extern void ShowPersonHailQuote(short persID);

#ifdef __cplusplus
}
#endif

#endif
