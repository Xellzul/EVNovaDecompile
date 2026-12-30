/* the runtime ship object and the shot record */
#include "gametypes.h"
#include "spriteworld.h"

#ifndef SHIPOBJ_H
#define SHIPOBJ_H

/* a ship. Angles: degrees, clockwise, 0 is up. Times: frames of 1/30 s, or ticks. Slots and indices: -1 is none */
typedef struct ShipObj {
    /* the sprites, one over the other */
    struct SpriteRec *sprite;
    struct SpriteRec *glowSprite;
    struct SpriteRec *lightSprite;
    struct SpriteRec *weapSprite;
    struct SpriteRec *altSprite;     /* the parts that move by themselves */
    struct SpriteRec *shieldSprite;
    /* place and movement: pixels, pixels a frame */
    FloatPoint pos;
    FloatPoint vel;
    FloatPoint formPos;              /* where the leader wants it */
    float thrust;
    float speedLimit;                /* 0: the type's own; below 0: coming out of a jump */
    /* state */
    float fuel;                      /* kHyperFuelUnit is one jump */
    float deathTimer;                /* until the explosion; above 0: it is dying */
    float skill;                     /* factor on speed and acceleration, about 1 */
    float heading;
    float inertialessSpeed;          /* of an inertialess ship alone; vel is made of it */
    float aiTimer;                   /* the AI waits until it is 0 */
    float jumpTimer;                 /* above 0: jumping out; kJumpingIn: arriving */
    float shield;
    float armor;
    float ionization;
    float lightLevel;                /* running lights, 0 to kFullGlow */
    float cloak;                     /* 0 to kFullCloak */
    /* course and targets */
    short desiredHeading;
    short navTargetKind;             /* kNavTarget... */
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
    short aiType;                    /* kAIType... */
    short auxMission;                /* the mission whose auxiliary ship it is */
    short defenseStellar;            /* the stellar that sent it out */
    short veerHeading;               /* for kSubVeerOff */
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
    Boolean hired;                   /* an escort for pay */
    Boolean hailed;
    Boolean hasAfterburner;
    Boolean sellOnLanding;
    Boolean upgradeOnLanding;
    Boolean hasEscorts;              /* like the next two set anew in each frame */
    Boolean hasSwarm;
    Boolean hasFormation;
    Boolean canScoop;
    Boolean escortMayAttack;
    /* weapons and AI */
    WeapRecord weap[kMaxWeapTypes];  /* by weapon type */
    short aiState;                   /* kAIState... */
    short aiSubstate;                /* kSub... */
    short aggression;                /* times kScanRangeStep: how far it looks for a target */
    short incomingDamage;            /* of the shots under way to it */
    short persType;
    short specialMission;            /* the mission whose special ship it is */
    short engineGlow;                /* 0 to kFullGlow */
    short blinkCount;                /* flashes done, or in kBlinkTriangle: getting darker */
    short cloakDir;                  /* 1 cloaking, -1 or -2 decloaking */
    short aimWeapon;                 /* the weapon whose lead angle the AI steers by */
    short tractorShip;               /* who pulls it; its own slot: it pulls */
    short formerEscort;              /* kFormer... */
    /* animation */
    float animTimer;                 /* for altSet and animSet */
    float frameTimer;                /* for foldSet */
    float weapGlow;
    float lightTimer;
    float shieldGlow;                /* the shield's bubble after a hit */
    short altSet;
    short animSet;
    short bankDir;                   /* -1 left, 1 right */
    short foldDir;                   /* 1: foldSet counts up, -1: down */
    short foldSet;                   /* the set of frames; 0 is folded, with kShanUnfoldsWhenFiring unfolded */
    short weapGroupLane[kWeapExits]; /* the barrel that fires next, for each kind of exit */
    /* groups */
    short swarmLeader;
    short escapePods;                /* pods still to be launched; the player's: frames in the pod */
    short escortOrder;               /* kOrder... */
    float searchTimer;               /* until it gives up a target out of its reach */
    float annoyance;                 /* by the player's hits; it wears off */
    float odds;                      /* strength of the enemies here by that of the friends */
    /* what type and outfits give, worked out once; below 0: still to do */
    float fuelRegenRate;             /* units a frame */
    short seesCloaked[2];            /* [0] on the screen, [1] on the radar */
    short decloaksWhenHit;
    short voiceClass;                /* 0 or 1: which half of the government's voices */
    short fuelRegenState;
    short jamming[kJamTypes];        /* percent, by kind of jamming */
    short formLeader;
    /* the licence, each in one slot alone: kLicense...Ship */
    unsigned char *licenseName;
    long long licenseCode;
    uint32_t licenseCopies;
} ShipObj;

/* a shot on its way; a beam is a BeamRecord */
typedef struct ShotObj {
    struct SpriteRec      *sprite;
    FloatPoint             pos;
    FloatPoint             vel;
    float                  life;               /* frames left; kShotSpentLife, kShotDeadLife */
    float                  decayTimer;         /* runs up to WeapRecord.decay */
    float                  frameTimer;
    float                  angle;
    float                  fade;               /* 0 to 32, fading in or out */
    short                  weapType;
    short                  target;
    short                  owner;              /* the ship that fired; -1: a stellar */
    short                  curSystem;
    short                  guidanceState;      /* kShotState... */
    short                  decayCount;         /* points of damage lost so far */
    short                  frame;
    short                  subDepth;
    short                  jamRoll[kJamTypes]; /* how easily each kind of jamming turns it off */
    short                  durabilityLeft;     /* points of point defence damage it still stands */
    short                  hitRoll;            /* it misses ships whose aiSkill is lower */
    unsigned char          disableOnly;        /* spares disabled ships */
} ShotObj;

extern ShipObj *shipData;              /* kMaxShips slots; the player is shipData[0], also written shipData-> */
extern short shipSystems[kMaxOutfits]; /* how many of each outfit the player has */

/* the licence's values hide in the ships of these slots */
#define kLicenseCodeShip   5
#define kLicenseNameShip   17
#define kLicenseCopiesShip 36

#define SET_LICENSE_FLAG(flag, test) \
    do { \
        flag = (test) ? (unsigned char)1 : (unsigned char)0; \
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

#define UPDATE_REGISTERED() \
    SET_LICENSE_FLAG(shipClass[gameIsRegisteredIndex].registered, shipData[kLicenseCopiesShip].licenseCopies)
#define IS_REGISTERED() (shipClass[gameIsRegisteredIndex].registered != 0 ? 1 : 0)

#endif
