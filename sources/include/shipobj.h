/* the runtime ship object and the shot record */
#include "gametypes.h"

#ifndef SHIPOBJ_H
#define SHIPOBJ_H

#ifdef __cplusplus
extern "C" {
#endif

#if !TARGET_OS_MAC && NOVA_VER <= 10006
#pragma options align=packed
#endif
/* a ship. Angles: degrees, clockwise, 0 is up. Times: frames of 1/30 s, or ticks. Slots and indices: -1 is none */
typedef struct ShipObj {
    /* the sprites, one over the other */
    struct SpriteRec *sprite;
    struct SpriteRec *glowSprite;
    struct SpriteRec *lightSprite;
    struct SpriteRec *weapSprite;
    struct SpriteRec *altSprite;
    struct SpriteRec *shieldSprite;
    /* place and movement: pixels, pixels a frame */
    FloatPoint pos;
    FloatPoint vel;
    FloatPoint formPos;
    float thrust;
    float speedLimit;
    float fuel;                      /* kHyperFuelUnit is one jump */
    float deathTimer;                /* until the explosion; above 0: it is dying */
    float skill;                     /* factor on speed and acceleration, about 1 */
    float heading;
    float inertialessSpeed;          /* of an inertialess ship alone; vel is made of it */
    float aiTimer;
    float jumpTimer;                 /* above 0: jumping out; kJumpingIn: arriving */
    float shield;
    float armor;
    float ionization;
    float lightLevel;
    float cloak;
    /* course and targets */
    short desiredHeading;
    short navTargetKind;
    short targetStellar; /* or a ship slot, in kSubBoard, kSubDock, kSubFormFly, kSubChase; or a link: navTargetKind */
    short targetKind;                /* always kTargetShip */
    short targetShip;
    short selectedWeapon;
    short curSystem;
    /* who it is */
    short type;
    short dude;
    short cargo[kCargoTypes];        /* tons */
    short index;
    short aiType;
    short auxMission;                /* the mission whose auxiliary ship it is */
    short defenseStellar;
    short veerHeading;
    short lastInspected;
    short lastStellar; /* -2: none yet */
    short prevSystem;
    short grudge;                    /* above 0: it attacks targetShip whatever their governments */
    short govt;
    short parentShip;                /* whose escort or fighter it is */
    short unk9C; /* stand-in: only cleared; perhaps EVO's side of the last shot */
    int32_t credits;
    /* ticks of the last ... */
    uint32_t jumpTick;
    uint32_t fireTick;
    uint32_t hailTick;
    uint32_t ionColor;
    uint32_t tractorTick;
    /* yes or no */
    Boolean active;
    Boolean boarded;                 /* plundered already */
    Boolean fireQueued;
    Boolean hired;
    Boolean hailed;
    Boolean hasAfterburner;
    Boolean sellOnLanding;
    Boolean upgradeOnLanding;
    Boolean hasEscorts;
    Boolean hasSwarm;
    Boolean hasFormation;
    Boolean canScoop;
    Boolean escortMayAttack;
    /* weapons and AI */
    WeapRecord weap[kMaxWeapTypes];
    short aiState;
    short aiSubstate;
    short aggression;                /* times kScanRangeStep: how far it looks for a target */
    short incomingDamage;            /* of the shots under way to it */
    short persType;
    short specialMission;            /* the mission whose special ship it is */
    short engineGlow;
    short blinkCount;
    short cloakDir;                  /* 1 cloaking, -1 or -2 decloaking */
    short aimWeapon;
    short tractorShip;               /* who pulls it; its own slot: it pulls */
    short formerEscort;
    /* animation */
    float animTimer;
    float frameTimer;
    float weapGlow;
    float lightTimer;
    float shieldGlow;
    short altSet;
    short animSet;
    short bankDir;
    short foldDir;
    short foldSet;
    short weapGroupLane[kWeapExits];
    /* groups */
    short swarmLeader;
    short escapePods;                /* pods still to be launched; the player's: frames in the pod */
    short escortOrder;
    float searchTimer;
    float annoyance;                 /* by the player's hits; it wears off */
    float odds;                      /* strength of the enemies here by that of the friends */
    /* what type and outfits give, worked out once; below 0: still to do */
#if NOVA_VER > 10000
    float fuelRegenRate;
#endif
    short seesCloaked[2];            /* [0] on the screen, [1] on the radar */
    short decloaksWhenHit;
    short voiceClass;                /* 0 or 1: which half of the government's voices */
#if NOVA_VER > 10000
    short fuelRegenState;
#endif
    short jamming[kJamTypes];
    short formLeader;
    /* the licence, each in one slot alone: kLicense...Ship */
    unsigned char *licenseName;
    long long licenseCode;
    uint32_t licenseCopies;
} ShipObj;

typedef struct ShotObj {
    struct SpriteRec      *sprite;
    FloatPoint             pos;
    FloatPoint             vel;
    float                  life;
    float                  decayTimer;         /* runs up to WeapRecord.decay */
    float                  frameTimer;
    float                  angle;
    float                  fade;
    short                  weapType;
    short                  target;
    short                  owner;
    short                  curSystem;
    short                  guidanceState;
    short                  decayCount;
    short                  frame;
    short                  subDepth;
    short                  jamRoll[kJamTypes];
    short                  durabilityLeft;     /* points of point defence damage it still stands */
    short                  hitRoll;            /* it misses ships whose aiSkill is lower */
    unsigned char          disableOnly;
} ShotObj;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#pragma options align=reset
#endif

#pragma cplusplus on
EXTERN_CPP_BEGIN
extern ShipObj *shipData;              /* kMaxShips slots; the player is shipData[0], also written shipData-> */
extern short shipSystems[kMaxOutfits]; /* how many of each outfit the player has */
EXTERN_CPP_END
#pragma cplusplus reset

/* a licence flag's two values: int in 1.0.6's port */
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define LICENSE_YES 1
#define LICENSE_NO  0
#else
#define LICENSE_YES (unsigned char)1
#define LICENSE_NO  (unsigned char)0
#endif

/* the licence's values hide in the ships of these slots */
#define kLicenseCodeShip   5
#define kLicenseNameShip   17
#define kLicenseCopiesShip 36

#define SET_LICENSE_FLAG(flag, test) \
    do { \
        flag = (test) ? LICENSE_YES : LICENSE_NO; \
    } while (0)
#define LOAD_LICENSE_CODE() \
    (shipData[kLicenseCodeShip].licenseCode = RT3_GetLicenseCode())
#define LOAD_LICENSE_NAME() \
    do { \
        shipData[kLicenseNameShip].licenseName = (unsigned char *)RT3_GetLicenseName(); \
    } while (0)
#define LOAD_LICENSE_COPIES() \
    do { \
        shipData[kLicenseCopiesShip].licenseCopies = RT3_GetLicenseCopies(); \
    } while (0)

#if NOVA_VER <= 10001
#define UPDATE_REGISTERED() \
    SET_LICENSE_FLAG(gameIsRegistered, shipData[kLicenseCopiesShip].licenseCopies)
#define IS_REGISTERED() gameIsRegistered
#else
#define UPDATE_REGISTERED() \
    SET_LICENSE_FLAG(shipClass[gameIsRegisteredIndex].registered, shipData[kLicenseCopiesShip].licenseCopies)
#if NOVA_VER <= 10002
#define IS_REGISTERED() shipClass[gameIsRegisteredIndex].registered
#else
#define IS_REGISTERED() (shipClass[gameIsRegisteredIndex].registered != 0 ? 1 : 0)
#endif
#endif

#ifdef __cplusplus
}
#endif

#endif
