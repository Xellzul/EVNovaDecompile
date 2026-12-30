#ifndef GAMETYPES_H
#define GAMETYPES_H
#include "int32.h"
#include "gameconst.h"

/* the C++-linkage declarations of the win build's C++ files; the mac build is C only */
#if defined(__MWERKS__) && !TARGET_OS_MAC
#define EXTERN_CPP_BEGIN extern "C++" {
#define EXTERN_CPP_END }
#define EXTERN_C_BEGIN extern "C" {
#define EXTERN_C_END }
#else
#define EXTERN_CPP_BEGIN
#define EXTERN_CPP_END
#define EXTERN_C_BEGIN
#define EXTERN_C_END
#endif

/* the Toolbox flag type: the port's is signed, Carbon's unsigned char */
#if !TARGET_OS_MAC
typedef char Boolean;
#endif
/* what a yes-or-no helper returns: an int in the first Windows port, a byte everywhere else */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
typedef int Bool;
#else
typedef unsigned char Bool;
#endif

/* the calling convention of the Toolbox's own calls and callbacks: another one on the 68k alone */
#if !TARGET_OS_MAC
#define pascal
#endif
#define SW_FUNC pascal /* SpriteWorld's word for it */
#define SW_68K TARGET_CPU_68K

#ifdef __cplusplus
extern "C" {
#endif

/* points, strings, dates, colours and rectangles */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#pragma pack(push, 1)
#endif

typedef struct FloatPoint {
    float                  x;
    float                  y;
} FloatPoint;

#if !TARGET_OS_MAC && NOVA_VER <= 10006
#pragma pack(pop)
#endif

typedef struct ShortPoint {
    short                  h;
    short                  v;
} ShortPoint;

typedef ShortPoint MapScroll;

typedef struct AnimDelta {
    short                  width;
    short                  height;
} AnimDelta;

#if !TARGET_OS_MAC
typedef unsigned char Str255[256];
typedef unsigned char Str15[16];
#endif

typedef struct MStr63 {
    char c[63];
} MStr63;

typedef struct MStr64 {
    char c[64];
} MStr64;

typedef struct MStr252 {
    char c[252];
} MStr252;

typedef struct MStr254 {
    char c[254];
} MStr254;

typedef struct MStr255 {
    char c[0xff];
} MStr255;

typedef struct MStr256 {
    char c[256];
} MStr256;

typedef struct StringListRec {
    unsigned short count;
} StringListRec;

#if !TARGET_OS_MAC
typedef struct UnsignedWide {
    uint32_t          lo;
    uint32_t          hi;
} UnsignedWide;

typedef struct DateTimeRec {
    short                  year;
    short                  month;
    short                  day;
    short                  hour;
    short                  minute;
    short                  second;
    short                  dayOfWeek;
} DateTimeRec;
#endif

#if !TARGET_OS_MAC && NOVA_VER <= 10006
typedef struct IntRect {
    int left;
    int top;
    int right;
    int bottom;
} IntRect;

/* the game's clock: BurgerLib's TimeDate_t with DateTimeRec's names */
typedef struct GameDate {
    unsigned int   year;
    unsigned short milliseconds;
    unsigned char  month;
    unsigned char  day;
    unsigned char  dayOfWeek;
    unsigned char  hour;
    unsigned char  minute;
    unsigned char  second;
} GameDate;
#else
typedef DateTimeRec GameDate;
#endif

#if !TARGET_OS_MAC
#pragma options align=packed
typedef struct RGBColor {
    unsigned short         red;
    unsigned short         green;
    unsigned short         blue;
} RGBColor;

typedef struct Rect {
    short                  top;
    short                  left;
    short                  bottom;
    short                  right;
} Rect;
#pragma options align=reset
#endif

typedef struct UpdateRectStruct {
    Rect                   updateRect;
    struct UpdateRectStruct *nextRectStructP;
} UpdateRectStruct, *UpdateRectStructPtr;

#if !TARGET_OS_MAC
typedef struct DialogRecord *DialogPtr;
#endif

/* the resource files' tables */
typedef struct ResRecord {
    struct RezHeader_t     *rez;
    int32_t                index;
    uint32_t               type;
    short                  id;
    char                   name[256];
} ResRecord;

typedef struct RezTypeEntry {
    uint32_t          type;
    ResRecord         *first;
    uint32_t          count;
} RezTypeEntry;

/* BurgerLib's RezHeader_t, then the port's type table */
typedef struct RezHeader_t {
    void (*DecompPtrs[3])(unsigned char *dst, unsigned char *src,
                          uint32_t length, uint32_t packLength);
    uint32_t          Count;
    uint32_t          RezNameCount;
    void              *fp;
    struct RezGroup_t   **GroupHandle;
    struct RezName_t    **RezNames;
    uint32_t          Flags;
    RezTypeEntry      *types;
    uint32_t          typeCount;
} RezHeader_t;

#if !TARGET_OS_MAC
typedef struct Image_t *PicHandle;
#endif

typedef struct PictCacheSlot {
    short picID;
    uint32_t stamp;
} PictCacheSlot;

/* the game's records; win 1.0.6 packs them */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#pragma options align=packed
#endif

typedef struct StarSlot {
    struct SpriteRec       *sprite;
    Boolean                live;
    short                  frame;
    float                  depth;
    FloatPoint             pos;
} StarSlot;

/* a puff of smoke */
typedef struct SmokeSlot {
    struct SpriteRec      *sprite;
    FloatPoint             pos;
    short                  type;
    float                  timer;
    float                  angle;
} SmokeSlot;

typedef struct BoomSlot {
    struct SpriteRec      *sprite;
    FloatPoint             pos;
    short                  type;
    float                  timer;
    float                  delay;
} BoomSlot;

/* an escape pod */
typedef struct PodObj {
    struct SpriteRec      *sprite;
    FloatPoint             pos;
    FloatPoint             vel;
    float                  life;
} PodObj;

/* a cargo box adrift */
typedef struct BoxObj {
    struct SpriteRec      *sprite;
    FloatPoint             pos;
    FloatPoint             vel;
    float                  timer;     /* frames left */
    float                  angle;     /* the frame shown */
    short                  system;
    short                  pict;      /* index in masterBoxSprite[] */
    short                  spin;
    short                  cargoType; /* set in boxes from asteroids alone */
    Boolean                mining;    /* 1: from an asteroid, may be scooped up */
} BoxObj;

typedef struct AsteroidObj {
    struct SpriteRec      *sprite;
    FloatPoint             pos;
    FloatPoint             vel;
    float                  frame;
    float                  frameRate;
    short                  strength;
    short                  type;
    Boolean                active;
} AsteroidObj;

typedef struct BeamRecord {
    ShortPoint             head;
    ShortPoint             tail;
    ShortPoint             lastHead; /* the frame before, like lastTail */
    ShortPoint             lastTail;
    short                  state;    /* frames left; below -1: free */
    short                  frame;    /* of fading out */
    short                  weapType;
    short                  owner;    /* slot in shipData[] */
    short                  target;   /* a ship, or a shot: targetIsShot */
    short                  lane;     /* which barrel of the mount */
    short                  mount;    /* the weapon's exitType */
    short                  targetIsShot;
    unsigned char          disableOnly;
} BeamRecord;

/* a stellar: planet, station, hypergate or wormhole; the resource is a spob */
typedef struct SpobRecord {
    struct SpriteRec       *sprite;
    /* place, owner, looks */
    ShortPoint             pos;
    short                  index;
    short                  govt;
    short                  minStatus;                      /* the legal record that landing takes; kMinStatus... */
    short                  type;
    short                  deadType;                       /* the sprite when destroyed */
    /* trade and defence */
    short                  techLevel;
    short                  system;
    short                  specialTech[kSpecialTechs];
    short                  custPicID;
    short                  custSndID;                      /* of a gate: the heading of ships that come out */
    short                  daysDominated;
    short                  weapon;                         /* index in weaponStats[] */
    short                  burstShots;                     /* fired in this burst */
    uint32_t               flags;
    unsigned short         flags2;
    int32_t                   landingFee;
    int32_t                   strengthLeft;                /* -1: destroyed */
    int32_t                   strength;                    /* 0 or below: indestructible */
    Boolean                   loaded;                      /* it is in a system that exists now */
    Boolean                   prepared;
    Boolean                   dominated;
    Boolean                   defenseActive;               /* it sends out its defenders */
    char                      name[32];
    char                      onDominate[255];
    char                      onRelease[255];
    char                      onDestroy[255];
    char                      onRegen[255];
    short                     defenseDude;
    short                     defShipsLeft;                /* defenders still on the ground */
    short                     defCount;                    /* from kDefWaveEncoded on: two numbers in one */
    short                     tribute;
    /* animation, destruction, links */
    short                     gravity;
    short                     explodType;
    short                     animDelay;                   /* frames a picture stays */
    short                     frame0Bias;                  /* the first picture stays so many times longer */
    short                     numFrames;
    short                     curFrame;
    short                     nextFrame;
    short                     deadDays;                    /* until it is restored; below 0: gone for good */
    short                     deadDaysLeft;
    short                     hyperLinks[kSpobHyperLinks]; /* where a gate leads */
    float                  frameTimer;
    float                  reloadTimer;
} SpobRecord;

typedef struct GovtRecord {
    unsigned char          name[32];
    unsigned short         flags;
    unsigned short         flags2;
    unsigned short         scanMask;           /* what its inspectors object to, in cargo and outfits */
    short                  classes[kGovtClasses];
    short                  allies[kGovtClasses];
    short                  enemies[kGovtClasses];
    short                  voiceType;
    short                  voiceClass;         /* 1 or 0: only that half of the voices; -1: both */
    short                  interfaceID;        /* the status bar of its ships */
    short                  newsPict;
    short                  crimeTol;           /* how bad a record it puts up with */
    short                  penalties[kCrimes]; /* kCrime... */
    short                  initialRec;         /* the player's legal record at the start */
    short                  scanFine;           /* credits; below 0: a share of what the player has */
    short                  inhJam[kJamTypes];  /* percent */
    float                  maxOdds;            /* at worse odds its ships may flee */
    float                  skillMult;          /* factor on speed and acceleration */
    int32_t                requires[2];
    RGBColor               rgb;
    RGBColor               rgb2;
    RGBColor               rgbBytes;           /* rgb, 0 to 255 */
    Boolean                reinfInhibited;     /* by an outfit of the player's, like iffScrambled */
    Boolean                iffScrambled;
    unsigned char          blessesPlayer[2];   /* kBless... */
    Boolean                loaded;
} GovtRecord;

/* a weapon type; each ship's copy, weap[], keeps count, ammo and reload countdown here */
typedef struct WeapRecord {
    union { short lifetime; short count; };      /* frames; of a ship's copy: how many it has */
    short                  damage[kDamageTypes]; /* kMassDamage to armor, kEnergyDamage to shields */
    short                  guidance;             /* kGuidance... */
    union { short ammoType; short ammo; };       /* the weapon whose ammo it takes, or kWeapAmmoFuelBase; of a bay: the ship's ID */
    short                  graphic;
    short                  inaccuracy;
    short                  sound;
    short                  impact;               /* push on the target, by its mass; below 0 it pulls */
    short                  recoil;
    short                  explodType;
    short                  proxRadius;
    short                  blastRadius;
    short                  decay;                /* frames in which a shot loses a point of damage */
    short                  proxSafety;           /* frames before the proximity fuse works */
    short                  maxAmmo;
    unsigned short         flags;
    unsigned short         flags2;
    unsigned short         flags3;
    unsigned short         seeker;
    unsigned short         smokeSet;
    float speed100;                              /* pixels a frame */
    union { float reload; float reloadTimer; };  /* frames */
    float                  partVel[kPartShades];
    float                  hitPartVel;
    float                  guidedTurn;           /* degrees a frame */
#if NOVA_VER > 10004
    float                  totalRange;           /* pixels, submunitions included */
#endif
    short                  particles;
    short                  partLifeMin;
    short                  partLifeMax;
    short                  hitParticles;
    short                  hitPartLife;
    short                  ionization;
    short                  exitType;             /* which row of ShipRec.weapPos */
    short                  durability;           /* hits of point defence a shot stands */
    short                  beamLength;
    short                  beamWidth;            /* of a shot: frames each picture stays */
    short                  coronaFalloff;
    short                  lightningDensity;
    short                  lightningAmplitude;
    short                  subCount;
    short                  subType;
    short                  subTheta;
    short                  subLimit;             /* how many times shots may split */
    uint32_t          beamColor;
    uint32_t          coronaColor;
    uint32_t          partColor[kPartShades];
    uint32_t          hitPartColor;
    uint32_t          ionizeColor;
    short             burstCount;                /* shots, then burstReload frames */
    short             burstReload;
    short             fadeRate;                  /* above 0: fades out at its end; below 0: fades in */
    short             jamVuln[kJamTypes];        /* percent */
    RGBColor          rgbScratch;
} WeapRecord;

/* an explosion type */
typedef struct BoomRecord {
    float                  frameRate;
    short                  sound;
    short                  graphic;
} BoomRecord;

typedef struct RoidRecord {
    short                  strength;
    short                  yieldQty;
    short                  yieldType;
    short                  fragType[2];
    short                  fragCount;
    short                  partCount;
    short                  mass;
    short                  explodType;
    float                  frameRate;
    uint32_t               color;
} RoidRecord;

/* the live preferences; PrefsRecord is their file image */
typedef struct Settings {
#if NOVA_VER > 10010
    int32_t reserved; /* stand-in: only the size and the place are known */
#endif
    Boolean introMusic;
    Boolean voicesOn;
    Boolean clipping;
    Boolean noMovies;
    Boolean unused; /* stand-in: a switch that is only cleared */
    Boolean noSmokeTrails;
    Boolean yieldEvents;
    Boolean parallaxStars;
    Boolean windowed;
    Boolean windowedPending;
    unsigned char shipAnimations;
    unsigned char engineGlows;
    unsigned char weaponEffects;
    unsigned char runningLights;
    Boolean ambientSounds;
    unsigned char showMapBorders;
#if NOVA_VER > 10000
    Boolean noHyperGamma;
    Boolean noVersionCheck;
#endif
    short volume;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
    unsigned char gamma;
#elif !TARGET_OS_MAC || NOVA_VER > 10010
    short gamma;
#endif
} Settings;

#pragma options align=packed
typedef struct PrefsRecord {
    short sig;
    short musicEnabled;
    short voicesOn;
    short volume;
    short keys[kPrefsKeys];
    short speedPercent;
    DateTimeRec date;
    short showMMMWarning;
    short earlyOut;
    short yieldEvents;
    short noSmokeTrails;
    short windowed;
    short loadShipSets;
    short loadShipGlow;
    short loadShipWeapons;
    short loadShipLights;
    short parallaxStars;
    short planetSounds;
    short showInfluence;
#if NOVA_VER > 10000
    short noHyperGamma;
    short noVersionCheck;
#endif
#if !TARGET_OS_MAC
    short gamma;
    short reserved[7];
#else
    short reserved[8];
#endif
} PrefsRecord;
#pragma options align=reset

typedef struct MissionState {
    Boolean                active;
    Boolean                travelObjComplete;
    Boolean                shipObjComplete;
    Boolean                missionFailed;
    unsigned short         flags;
    DateTimeRec            dueDate;
} MissionState;

#if !TARGET_OS_MAC && NOVA_VER <= 10006
#pragma options align=reset
#endif

#if !TARGET_OS_MAC
#pragma options align=packed
#endif

/* an accepted mission, misnIndex says which; the pilot file holds sixteen */
typedef struct MissionRecord {
    short                  destStellar;
    short                  unk2; /* stand-in: only the size and the place are known */
    short                  returnStellar;
    short                  specialShipCount;
    short                  specialShipDude;
    short                  specialShipGoal;          /* kMissionGoal... */
    short                  specialShipBehavior;      /* kShipBehav... */
    short                  specialShipStart;         /* kShipStart... */
    short                  specialShipSyst;          /* kSystemWithPlayer: wherever the player is */
    short                  cargoType;
    short                  cargoQty;
    short                  pickupMode;               /* kPickup... */
    short                  dropoffMode;              /* kDropOff... */
    short                  scanMask;
    short                  compGovt;
    short                  compReward;
    short                  datePostIncrement;        /* days that pass when it is done */
    int32_t                pay;
    short                  specialShipsKilled;
    short                  specialShipsBoarded;
    short                  specialShipsDisabled;
    short                  specialShipsJumpedIn;
    short                  specialShipsJumpedOut;
    short                  initialShipCount;         /* specialShipCount at the start */
    Boolean                canAbort;
    Boolean                cargoLoaded;
    Boolean                unk34; /* stand-in: only the size and the place are known */
    short                  briefDesc;
    short                  quickBriefDesc;
    short                  loadCargoDesc;
    short                  dropCargoDesc;
    short                  compDesc;
    short                  failDesc;
    short                  refuseDesc;
    short                  shipDoneDesc;
    short                  timeLeft;                 /* days; kNoTimeLimit */
    short                  specialShipNameStrID;
    short                  specialShipNameIndex;
    short                  shipDelay;                /* frames until the special ships come; kShipDelayNever */
    short                  misnIndex;
    short                  specialShipSubtitleStrID;
    short                  specialShipSubtitleIndex;
    short                  specialShipPreselectType; /* with kMissionFixedShipType */
    unsigned short         flags;
    unsigned short         flags2;
    int32_t                unk59[2]; /* stand-in: only the size and the place are known */
    short                  auxShipCount;
    short                  auxShipDude;
    short                  auxShipSyst;
    short                  auxShipsSpawned;
    short                  auxShipDelay;             /* frames */
    short                  auxShipsLeft;
    char                   shipName[64];
    char                   shipSubtitle[64];
    char                   availBits[0xff];
    char                   beginSetString[0xff];
    char                   refuseSetString[0xff];
    char                   succSetString[0xff];
    char                   failSetString[0xff];
    char                   abortSetString[0xff];
    char                   shipDoneSetString[0xff];
    char                   name[256];
} MissionRecord;

#if !TARGET_OS_MAC
#pragma options align=reset
#endif

/* an offerable mission */
typedef struct MissionAvailRec {
    short                  availStel;
    short                  availLoc;    /* k...Venue; 0 is the mission computer */
    short                  availRecord; /* legal record: at least this, or below 0: at most */
    short                  availRating; /* kills it takes */
    short                  availRandom; /* percent, against missionRandom[] */
    short                  cargoQty;
    short                  cargoType;
    short                  availShipType;
    short                  travelStel;
    short                  returnStel;
    short                  timeLimit;
    Boolean                avail;
    unsigned short         flags;
    unsigned short         flags2;
    char                   availBits[256];
    uint32_t               requires[2];
    int32_t                payment;
    short                  dispWeight;
} MissionAvailRec;

typedef struct BriefMissionRec {
    short                  destStellar;
    short                  destSystem;
    short                  cargoType;
    short                  cargoUnits;
    short                  returnStellar;
    short                  returnSystem;
    int32_t                payment;
    DateTimeRec            dueDate;
} BriefMissionRec;

typedef struct PrefsFileRec {
    struct PrefFile_t *file;
    int32_t dirty;
} PrefsFileRec;

typedef struct KeyPrefs {
    short                  selectSecondary;
    short                  deselectSecondary;
    short                  firePrimary;
    short                  fireSecondary;
    short                  hail;
    short                  land;
    short                  dismiss;
    short                  faceTarget;
    short                  clearTarget;
    short                  map;
    short                  targetNext;
    short                  targetNearest;
    short                  hyperspace;
    short                  nextSystem;
    short                  jump;
    short                  jettison;
    short                  board;
    short                  eject;
    short                  selfDestruct;
    short                  turnLeft;
    short                  turnRight;
    short                  accelerate;
    short                  reverse;
    short                  pause;
    short                  afterburner;
    short                  playerInfo;
    short                  navPreset[kNavPresets];
    short                  cheatSpawn;
    short                  cheatKill;
    short                  cheatRevive;
    short                  cheatArmor;
    short                  cheatDamage;
    short                  cheatAmmo;
    short                  cheatCredits;
    short                  cheatSpare;
    short                  cheatShipNext;
    short                  cheatShipPrev;
    short                  missions;
    short                  cloak;
    short                  escortMenu;
    short                  quickKey[kEscortTypes + 1];
    short                  escortOrder[kEscortOrderKeys];
    short                  toggleFPS;
} KeyPrefs;

/* buttonLabel[] indices: STR# 150 (kButtonStrList) entry - 1 */
enum {
    kLeaveButtonLabel,
    kBuyButtonLabel,
    kSellButtonLabel,
    kBuyShipButtonLabel,
    kDoneButtonLabel,
    kRechargeButtonLabel,
    kTradeCenterButtonLabel,
    kOutfitterButtonLabel,
    kShipyardButtonLabel,
    kBarButtonLabel,
    kGambleButtonLabel,
    kHolovidButtonLabel,
    kHireEscortButtonLabel,
    kBet1000ButtonLabel,
    kBet5000ButtonLabel,
    kMissionBBSButtonLabel,
    kMinusButtonLabel,      /* "-" */
    kPlusButtonLabel,
    kScrollUpButtonLabel,      /* "^" */
    kScrollDownButtonLabel,      /* "&" */
    kCloseChannelButtonLabel,
    kGreetingsButtonLabel,
    kRequestAssistButtonLabel,
    kOfferBribeButtonLabel,
    kBegMercyButtonLabel,
    kAcceptButtonLabel,
    kOkButtonLabel,
    kAcceptPaymentButtonLabel,
    kDemandMoreButtonLabel,
    kAcceptPriceButtonLabel,
    kLowerPriceButtonLabel,
    kReleaseButtonLabel,
    kSelectButtonLabel,
    kCancelButtonLabel,
    kAbortButtonLabel,
    kGeneralButtonLabel,
    kCargoButtonLabel,
    kExtrasButtonLabel,
    kHonorsButtonLabel,
    kPlunderCargoButtonLabel,      /* "Cargo", the plunder dialog's */
    kCreditsButtonLabel,
    kAmmoButtonLabel,
    kEnergyButtonLabel,
    kCaptureShipButtonLabel,
    kDemandTributeButtonLabel,
    kUseAsEscortButtonLabel,
    kUseAsMyShipButtonLabel,
    kInfoButtonLabel,
    kClearRouteButtonLabel,
    kYesButtonLabel,
    kNoButtonLabel,
    kUpgradeEscortButtonLabel,
    kCancelUpgradeButtonLabel,
    kSellEscortButtonLabel,
    kCancelSaleButtonLabel,
    kShowBordersButtonLabel,
    kHideBordersButtonLabel,
    kHelpButtonLabel,
    kBetButtonLabel,
    kFindButtonLabel,
#if NOVA_VER > 10000
    kJettisonButtonLabel,
#endif
    kButtonLabelCount
};

/* DrawButton states */
#define kButtonDim                  (-1)
#define kButtonDisabled             (-2)
#define kButtonPicture              (-3)

/* the game's state */
#pragma cplusplus on
EXTERN_CPP_BEGIN
extern MapScroll mapScroll;
extern unsigned char hypergateMapMode;
extern ShortPoint menuButtonPos[];
extern short hyperRoute[kMaxHyperRoute];
extern BoomSlot *explodData;
extern SmokeSlot *smokeData;
extern PodObj *podData;
extern RoidRecord asteroidType[kMaxRoidTypes];
extern struct SpriteLayerRec *shotLayer;
extern struct SpriteLayerRec *guidedShotLayer;
extern struct SpriteLayerRec *pointDefenseLayer;
extern struct SpriteLayerRec *turretedShotLayer;
extern short prevParent[kMaxShips];
extern short playerEscortOrders[kEscortTypes];
extern unsigned char playerName[256];
extern unsigned char playerNickname[256];
extern Boolean *missionBit;
extern short missionRandom[kMaxMissions];
extern MissionState *currentMissionObjectives;
extern BriefMissionRec briefMissionInfo[kMaxMissions];
extern char briefingTextPtr[8192];
extern PicHandle missionBackgroundPic[kBackdropPicts];
extern short dockedPortMissions[kMissionLists][kMaxMissions];
extern DialogPtr alertDialog;
extern char parseBuffer[];
extern char creditsCString[32];
extern unsigned char creditString[256];
extern unsigned char creditsString[256];
extern unsigned char tonString[256];
extern unsigned char tonsString[256];
extern unsigned char fuelString[kFuelStrings][256];
extern unsigned char cargoName[kMaxCargo][256];
extern unsigned char lcCargoName[kMaxCargo][256];
extern unsigned char cargoAbbrev[kMaxCargo][256];
extern unsigned char statusCargoName[kCargoTypes][256];
extern unsigned char legalStatusStrings[kLegalLast + 1][256];
extern unsigned char ratingStrings[kRatingLast + 1][256];
extern unsigned char govtTargStrings[kMaxGovts][256];
extern unsigned char shipHelpRequests[kHelpCount][256];
extern unsigned char buttonLabel[kButtonLabelCount][256];
extern char datePrefix[16];
extern char dateSuffix[16];
EXTERN_CPP_END
#pragma cplusplus reset

#ifdef __cplusplus
}
#endif

#endif
