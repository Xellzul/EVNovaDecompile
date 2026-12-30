/* strings, numbers, dates, randomness and resource plumbing */
#ifndef GAMEUTIL_H
#define GAMEUTIL_H
#include "burger.h"
#include "gametypes.h"
#include "shipobj.h"
#include "spriteworld.h"

#define StrcatNumberWord(dst, n) StrcatIndCString(dst, kDateNumberStrList, (n) + kNumberWordBase)
struct RLEPixelData;
#define kDescRankGovts  2       /* <PRK>'s and <SRK>'s */

struct _FILE;
struct DudeRecord;

/* blitpixierleclipped.c */
extern void FixupRLEPixelData(unsigned char *tokens, struct RLEPixelData *header);

/* commdlg.c */
extern void LoadAdvice(void);

/* engineutils.c */
extern void DrawCommaNumber(int32_t value);
extern void StrcatCommaNumber(int32_t value, char *dst);
extern void CenterPict(PicHandle pict, Rect *bounds);
extern void CullNameString(unsigned char *name);
extern short Rand(short range);
extern void DateToMedString(GameDate date, char *out);
extern void DateToLongString(GameDate date, char *out);
extern short SelectShipFieldFromDude(struct DudeRecord *dude,
                                     unsigned char allowAll);
extern void PutSpriteInLayer(struct SpriteRec *sprite,
                             struct SpriteLayerRec *layer);
extern void GetPlayerContributeBits(uint32_t *lo, uint32_t *hi);
extern Boolean ShipCanSelfRepair(ShipObj *ship);
extern short FindSystemFromStellar(short stellar);
extern void CheckLoMem(void);
extern short PlayerHasFightersOfOutfitType(short outfitIndex);
extern short StellarNumHyperLinks(SpobRecord *spob);
extern void pstrcpy(unsigned char *dst, unsigned char *src);
extern short pstrcmp(const unsigned char *a, const unsigned char *b);
extern void HideCursorSprite(void);
extern short WarpSoundDuration(void);
extern Boolean ShipIsDerelict(ShipObj *ship);

/* filescan.c */
extern short OpenEVPlugins(const char *path, const char *ext, struct _FILE *log);
extern short CountEVPlugins(const char *path, const char *ext, struct _FILE *log);

/* initevnova.c */
extern short SpecificDudeSpawn(short dude, short sys, short reserve,
                               unsigned char allowAll);
extern short GenericRandomShipSpawn(short sys, short reserve);
extern void ShowPersonHailQuote(short persID);

/* loaddata.c */
extern void LoadObjectData(void);
extern void LoadDescription(char *dst, short id);
extern void LoadStrings(void);
extern Boolean LoadPluginString(short id, char *dst);
extern Boolean EVBugResourceFieldTest(short field);
extern void AdjustHandleSize(Handle h, int32_t newSize);
extern void GetRandomIndString(unsigned char *str, short strListID);
extern void StrcatIndCString(char *dst, short strListID, short index);
extern void TrimResourceName(unsigned char *name);
extern void GetDefaultCharResourceName(unsigned char *name);
extern short GetCharResourceShipType(const unsigned char *name);
extern void GetCharResourceIntroIDs(const unsigned char *name, short *introText, short *pics,
                         short *delays);

/* mission.c */
extern void MungeForSymbol(char *needle, char *replacement);

/* parser.c */
extern void ParseTextDescription(void);
extern void *SaveBuffer(void);

/* resmgr.c */
extern ResRecord *FindResourceRecord(uint32_t type, short id);
extern Handle GetNamedResource(uint32_t type, const unsigned char *name);

/* resourceexists.c */
extern Boolean ResourceExists(uint32_t type, short id);

/* resourcerecordexists.c */
extern Boolean ResourceRecordExists(uint32_t type, short id);

/* rezfixup.c */
extern void FixupResourceByType(Handle h, uint32_t type);

/* tradedlg.c */
extern void PlayQTMovieFromDesc(short id);

/* the variables, by the file that defines them */

/* engineutils.c */
extern uint32_t randomSeed;

/* initevnova.c */
extern unsigned char outfitShortNames[kMaxOutfits][256];
extern unsigned char shipyardShortNames[kMaxShipTypes][256];
extern unsigned char shipMovieFilenames[kMaxShipTypes][256];
extern unsigned char descMovieName[256];
extern unsigned char shieldString[kShieldStrings][256];
extern unsigned char armorString[kArmorStrings][256];
extern unsigned char newbieString[kNewbieStrings][256];
extern short descFlags;
extern short descRankGovt[kDescRankGovts];
extern short jumpSoundLength[2];
extern RGBColor escortMenuColor;

/* loaddata.c */
extern struct SpobRes **stellarFileHand;
extern struct SystRes **systemFileHand;
extern struct ShipRes **shipClassFileHand;
extern struct WeapRes **weaponFileHand;
extern struct OutfRes **outfitSystemFileHand;
extern struct DudeRes **dudeFileHand;
extern struct GovtRes **govtFileHand;
extern struct PersRes **personFileHand;
extern struct OopsRes **disasterFileHand;
extern struct NebuRes **nebulaFileHand;
extern struct BoomRes **boomFileHand;
extern struct FletRes **fleetFileHand;
extern struct JunkRes **junkFileHand;
extern struct DescRes **textFileHand;
extern struct CronRes **cronFileHand;
extern struct RoidRes **asteroidFileHand;
extern struct RankRes **rankFileHand;
extern struct ColrRes **colorFileHand;

/* resmgr.c */
extern struct LinkedList_t *gResChain; /* the open RezFiles, BurgerLib's list */
extern int32_t gResourcesReleased;

#endif
