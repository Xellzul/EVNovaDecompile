/* strings, numbers, dates, randomness and resource plumbing */
#ifndef GAMEUTIL_H
#define GAMEUTIL_H
#include "AmbrosiaTools.h"
#include "gametypes.h"
#include "shipobj.h"

#define kDescRankGovts  2       /* <PRK>'s and <SRK>'s */

/* the plug-in scan's file type: any */
#define kAnyPluginType '????'
/* a plug-in file's type, 'Np' 0x95 'f' (MacRoman) */
#define kPlugInFileType 0x4e709566
struct DudeRecord;

/* Communications.c */
extern void LoadAdvice(void);

/* EV Plugins.c */
extern short OpenEVPlugins(FSRef folder, OSType type);
/* a data file's, 'ND' 0x8a 't' */
extern short CountEVPlugins(FSRef folder, OSType type);

/* Escape Velocity.c */
extern short SpecificDudeSpawn(short dude, short sys, short reserve,
                               unsigned char allowAll);
extern short GenericRandomShipSpawn(short sys, short reserve);
extern void ShowPersonHailQuote(short persID);

/* FastRandom.c */
extern short Rand(short range);

/* Files.c */
extern void LoadObjectData(void);
extern void LoadDescription(char *dst, short id);
extern void LoadStrings(void);
extern Boolean LoadPluginString(short id, char *dst);
extern Boolean EVBugResourceFieldTest(short field);
extern void AdjustHandleSize(Handle h, long newSize);
extern void GetRandomIndString(unsigned char *str, short strListID);
extern void StrcatIndCString(char *dst, short strListID, short index);
extern void TrimResourceName(unsigned char *name);
extern void GetDefaultCharResourceName(unsigned char *name);
extern short GetCharResourceShipType(const unsigned char *name);
extern void GetCharResourceIntroIDs(const unsigned char *name, short *introText, short *pics,
                         short *delays);

/* Interface.c */
extern void PlayQTMovieFromDesc(short id);

/* MathUtil.c */
extern float FloatAbs(float x);

/* Missions.c */
extern void MungeForSymbol(char *needle, char *replacement);

/* Parser.c */
extern void ParseTextDescription(void);
extern void *SaveBuffer(void);

/* Util.c */
extern void PointToXYShort(Point pt, ShortPoint *xy);
extern void XYShortToPoint(ShortPoint xy, Point *pt);
extern void DrawCommaNumber(long value);
extern void StrcatCommaNumber(long value, char *dst);
extern void StrcatOrdinalNumber(short n, char *dst, Boolean capitalize);
extern void CullNameString(unsigned char *name);
extern void DateToMedString(DateTimeRec date, char *out);
extern void DateToLongString(DateTimeRec date, char *out);
extern short SelectShipFieldFromDude(struct DudeRecord *dude,
                                     unsigned char allowAll);
extern void PutSpriteInLayer(struct SpriteRec *sprite,
                             struct SpriteLayerRec *layer);
extern void GetPlayerContributeBits(unsigned long *lo, unsigned long *hi);
extern void PtoCstr(unsigned char *str);
extern void CtoPstr(char *str);
extern Boolean ShipCanSelfRepair(ShipObj *ship);
extern unsigned char SplitTwoLineString(const unsigned char *src, unsigned char *first,
                                        unsigned char *second);
extern short FindSystemFromStellar(short stellar);
extern void CheckLoMem(void);
extern short PlayerHasFightersOfOutfitType(short outfitIndex);
extern short StellarNumHyperLinks(SpobRecord *spob);
extern void pstrcpy(unsigned char *dst, unsigned char *src);
extern void HideCursorSprite(void);
extern short WarpSoundDuration(void);
extern Boolean ShipIsDerelict(ShipObj *ship);
extern short pstrcmp(const unsigned char *a, const unsigned char *b);
extern void CenterPict(PicHandle pict, Rect *bounds);

/* the Toolbox */
extern Handle GetNamedResource(unsigned long type, const unsigned char *name);

/* the variables, by the file that defines them */

/* FastRandom.c */
extern unsigned long randomSeed;

/* Files.c */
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

/* Globals.c */
extern short gARef;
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

#endif
