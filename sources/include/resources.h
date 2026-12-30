/* the game's resources: their types, numbers and records, as they lie decrypted in memory */
#include "gametypes.h"
#include "gamestrs.h"

#ifndef RESOURCES_H
#define RESOURCES_H

/* the records, by name */
struct ShipObj;

/* the resources' types and numbers */
/* Nova's resource types, four Mac Roman characters each */
#define kBoomType        0x629a9a6d    /* 'bööm' */
#define kCharType        0x63688a72    /* 'chär' */
#define kColrType        0x639a6c72    /* 'cölr' */
#define kCronType        0x63729a6e    /* 'crön' */
#define kDescType        0x64917363    /* 'dësc' */
#define kDudeType        0x649f6465    /* 'düde' */
#define kEBugType        0x91627567    /* 'ëbug' */
#define kFletType        0x666c9174    /* 'flët' */
#define kGovtType        0x679a7674    /* 'gövt' */
#define kIntfType        0x956e7466    /* 'ïntf' */
#define kJunkType        0x6a9f6e6b    /* 'jünk' */
#define kLeetType        0x6c333374    /* 'l33t' */
#define kMisnType        0x6d95736eUL  /* 'mïsn' */
#define kNebuType        0x6e916275    /* 'nëbu' */
#define kOopsType        0x9a6f7073    /* 'öops' */
#define kOutfType        0x6f9f7466    /* 'oütf' */
#define kPersType        0x70917273    /* 'përs' */
#define kRankType        0x728a6e6b    /* 'ränk' */
#define kRoidType        0x729a6964    /* 'röid' */
#define kShanType        0x73688a6eUL  /* 'shän' */
#define kShipType        0x73689570    /* 'shïp' */
#define kSpinType        0x7370956eUL  /* 'spïn' */
#define kSpobType        0x73709a62    /* 'spöb' */
#define kSystType        0x73d87374    /* 'sÿst' */
#define kTtabType        0x54748a62    /* 'Ttäb' */
#define kWeapType        0x77916170    /* 'wëap' */
#define kYearType        0x79918aa8    /* 'yëä®' */
#define kChecksumResType 0x63739f6d    /* 'csüm' */
#define kPrefsResType    0x4d70a8c4    /* 'Mp®ƒ' */

/* the same types as strings */
#define kSpobResName "sp\xc3\xb6" "b"
#define kSystResName "s\xc3\xbf" "st"
#define kShipResName "sh\xc3\xaf" "p"
#define kOutfResName "o\xc3\xbc" "tf"
#define kDudeResName "d\xc3\xbc" "de"
#define kPersResName "p\xc3\xab" "rs"

#define kResAbsent       (-9999)
#define kResUnloaded     9999
#define kFirstResourceID 128
#define kPilotResID      128  /* the pilot file's player record */
#define kGalaxyResID     129
#define kFirstJunkItem   6

/* an ID field that also carries a class: 128 + 1000 * class + index */
#define kResClassStep       1000
#define ResClassBase(cls)   (kFirstResourceID + (cls) * kResClassStep)
#define InGovtClass(id, cls) ((id) >= ResClassBase(cls) \
                              && (id) < ResClassBase(cls) + kMaxGovts)
/* oütf RequireGovt: this one and its allies, the independent ones too, all but those */
#define kRestrictToGovt         0
#define kRestrictToGovtOrIndep  1
#define kRestrictNotGovt        2
#define kRestrictNotGovtOrIndep 3
/* shïp InherentGovt */
#define kInherentBoth       0
#define kInherentAttributes 1
#define kInherentCombat     2

/* dësc and PICT resources of an index */
#define kOutfitDescBase  3000
#define kBarDescBase     10000
#define kShipDescBase    13000
#define kHireDescBase    14000
#define kMissionDescBase 4000
#define kOutfitPictBase  6000
#define kLandingPictBase 10000

#define kFileMenu 128  /* a MENU */
#define kQuitItem 1

#define kGameStrList         2002
#define kButtonStrList       150
#define kKeyNameStrList      129
#define kDateNumberStrList   137  /* month names, ordinals, number words */
#define kStrJanuary          1
#define kNumberWordBase      28
#define kRuntimeErrorStrList 140
#define kErrorStrList        141  /* result codes in words */
#define kHintStrList         7000
#define kNagStrList          30000

#define kStrQuitConfirm     10
#define kAlertRegOpen       26
#define kSharewareGraceDays 30

/* the resources' flag bits and codes, named for the Nova Bible's meaning */
/* shïp Flags */
#define kShipSlowJump           0x0001
#define kShipSemiFastJump       0x0002
#define kShipFastJump           0x0004
#define kShipFuelRegen          0x0008  /* the player's ship uses FuelRegen */
#define kShipArmorDisableTenth  0x0010  /* disabled at 10% armor; else at 33% */
#define kShipAfterburnerIfRated 0x0020  /* afterburner once the player's combat rating is high */
#define kShipAlwaysAfterburner  0x0040  /* AI ships only */
#define kShipShowArmorPercent   0x0100  /* "% armor" on the target display; else "Shields Down" */
#define kShipHideStatus         0x0200  /* no armor or shield state on the status display */
#define kShipPlanetType         0x0400  /* hit only by planet-type weapons */
#define kShipTurretBlindFront   0x1000
#define kShipTurretBlindSide    0x2000
#define kShipTurretBlindRear    0x4000
#define kShipEscapeShip         0x8000  /* ejecting flies a carried ship of this type */

/* shïp Flags2 */
#define kShipSwarms             0x0001
#define kShipStandoff           0x0002  /* prefers standoff attacks */
#define kShipUntargetable       0x0004
#define kShipPDTarget           0x0008  /* point defence may fire on it */
#define kShipNoFighterVoice     0x0010
#define kShipJumpsAtSpeed       0x0020  /* jumps at full speed */
#define kShipInertialess        0x0040
#define kShipAmmoAware          0x0080  /* AI runs away or docks when out of ammo */
#define kShipCloaksToReload     0x0100
#define kShipCloaksToFlee       0x0200
#define kShipCloaksToJump       0x0400  /* AI cloaks when hyperspacing */
#define kShipCloaksCruising     0x0800
#define kShipStaysCloaked       0x1000  /* until close to its target */
#define kShipCloaksIdle         0x2000  /* meant for docking */
#define kShipCloaksWhenAttacked 0x4000  /* AI cloaks when preemptively attacked */

/* shïp Flags3 */
#define kShipDestroysAsteroids  0x0001
#define kShipScoopsDebris       0x0002
#define kShipMiner              (kShipDestroysAsteroids | kShipScoopsDebris)
#define kShipIgnoresDeadly      0x0020  /* ignores deadly stellars */
#define kShipTurretShotsAbove   0x0040
#define kShipHideIfUnavailable  0x0100  /* leaves the shipyard while Availability is false */
#define kShipHideIfRequireUnmet 0x0200
#define kShipSupersedes         0x4000  /* blocks higher-numbered ships of equal DispWeight */

#define kAITypeWimpyTrader 1  /* aiType: shïp inherentAI 1..4 */
#define kAITypeBraveTrader 2
#define kAITypeWarship     3
#define kAITypeInterceptor 4
#define kAITypeFighter     5  /* aiType: launched from a bay */
#define kAITypeEscort      6  /* aiType: a hired escort */

#define kTargetShip       1  /* targetKind: targetShip is a ship's slot; the only value */
#define kNavTargetStellar 2  /* navTargetKind: targetStellar is a stellar */
#define kNavTargetLink    3  /* navTargetKind: targetStellar is the destination system */
#define kNavTargetGate    4  /* navTargetKind: targetStellar is a hypergate's destination system */

/* shän Flags (ShipRec.shanFlags) */
#define kShanBanks              0x0001
#define kShanFoldingParts       0x0002
#define kShanKeyCarriedFrames   0x0004  /* second frame set while no KeyCarried ship is aboard */
#define kShanAnimatedBase       0x0008  /* extra base frames shown in sequence */
#define kShanStopAnimDisabled   0x0010
#define kShanHideAltDisabled    0x0020
#define kShanHideLightsDisabled 0x0040
#define kShanUnfoldsWhenFiring  0x0080
#define kShanSkewCorrect        0x0100  /* corrects off-axis rendering by UpCompressY/DnCompressY */

/* shän BlinkMode */
#define kBlinkSquare   1
#define kBlinkTriangle 2
#define kBlinkRandom   3

/* wëap Flags */
#define kWeapSpins               0x0001
#define kWeapSecondary           0x0002  /* fired by the second trigger */
#define kWeapCycleFromFirstFrame 0x0004
#define kWeapNoFastTargets       0x0008  /* guided: holds fire at fast ships */
#define kWeapLoopSound           0x0010
#define kWeapPassesShields       0x0020
#define kWeapFireSimultaneously  0x0040
#define kWeapNoPDTarget          0x0080  /* safe from point defence */
#define kWeapBlastSparesPlayer   0x0100
#define kWeapSmallSmoke          0x0200
#define kWeapBigSmoke            0x0400
#define kWeapPersistentSmoke     0x0800
#define kWeapTurretBlindFront    0x1000
#define kWeapTurretBlindSide     0x2000
#define kWeapTurretBlindRear     0x4000
#define kWeapDetonatesAtEnd      0x8000  /* detonates at the end of its lifespan */

/* wëap Seeker */
#define kWeapSeekPassesAsteroids        0x0001
#define kWeapSeekDecoyedByAsteroids     0x0002
#define kWeapSeekConfusedByInterference 0x0008  /* the system's interference throws it off */
#define kWeapSeekTurnsAwayJammed        0x0010
#define kWeapSeekNoFireIonized          0x0020
#define kWeapSeekLosesLock              0x4000  /* loses lock unless the target is ahead */
#define kWeapSeekAttacksParent          0x8000  /* may attack its parent ship if jammed */

/* wëap Flags2 */
#define kWeapHoldFirstFrame   0x0001  /* cycling: first frame until ProxSafety expires */
#define kWeapStopOnLastFrame  0x0002
#define kWeapProxHitsAnyShip  0x0008
#define kWeapSubsSeekNearest  0x0010
#define kWeapNoSubsOnExpire   0x0020
#define kWeapNoAmmoDisplay    0x0040
#define kWeapNeedsKeyCarried  0x0080
#define kWeapFlagAIRestricted 0x0100  /* for the player alone */
#define kWeapUsesShipSprite   0x0200
#define kWeapPlanetType       0x0400  /* hits only planet-type ships */
#define kWeapHideIfNoAmmo     0x0800  /* hidden when out of ammo */
#define kWeapNotDestroying    0x1000  /* disables at most */
#define kWeapBeamUnderShip    0x2000
#define kWeapFireWhileCloaked 0x4000
#define kWeapBigRockDamage    0x8000  /* x10 mass damage to asteroids */

/* wëap Flags3 */
#define kWeapAmmoAtBurstEnd 0x0001  /* uses ammo only at the end of a burst */
#define kWeapTranslucent    0x0002
#define kWeapOneShotAtATime 0x0004
#define kWeapClosestExit    0x0010
#define kWeapExclusive      0x0020

#define kWeapAmmoFuelBase     1000
#define kWeapAmmoSelfDestruct (-999)  /* firing it destroys the ship */
#define kWeapTypeTop          256

/* WeapRecord.guidance */
#define kGuidanceUnguided   (-1)
#define kGuidanceBeam       0
#define kGuidanceHoming     1
#define kGuidanceTurretBeam 3
#define kGuidanceTurret     4
#define kGuidanceFreefall   5
#define kGuidanceRocket     6
#define kGuidanceFrontQuad  7   /* front-quadrant turret */
#define kGuidanceRearQuad   8
#define kGuidancePointDef   9   /* point-defence turret */
#define kGuidancePDBeam     10
#define kGuidanceBay        99  /* a fighter bay */

/* oütf ModTypes, and what ModVal holds */
#define kOutfModWeapon           1
#define kOutfModCargo            2
#define kOutfModAmmo             3
#define kOutfModShield           4
#define kOutfModShieldRech       5
#define kOutfModArmor            6
#define kOutfModAccel            7
#define kOutfModSpeed            8
#define kOutfModTurn             9
#define kOutfModEscapePod        11
#define kOutfModFuel             12
#define kOutfModDensityScanner   13
#define kOutfModIFF              14
#define kOutfModAfterburner      15  /* units of fuel a second */
#define kOutfModMap              16
#define kOutfModCloak            17  /* kCloak* bits */
#define kOutfModFuelScoop        18  /* frames a unit of fuel; below 0 it takes fuel */
#define kOutfModAutoRefuel       19
#define kOutfModAutoEject        20
#define kOutfModFakeID           21
#define kOutfModJumpDays         22
#define kOutfModNoJumpZone       23  /* pixels */
#define kOutfModInterference     24
#define kOutfModPlunder          25  /* above 0: more marines; below 0: better capture odds */
#define kOutfModRaiseMax         27  /* of the outfit with this ID */
#define kOutfModMurk             28
#define kOutfModArmorRech        29
#define kOutfModCloakScanner     30  /* kCloakScan* bits */
#define kOutfModMiningScoop      31
#define kOutfModMultiJump        32
#define kOutfModJamming          33  /* to 36, one for each jamming type */
#define kOutfModFastJump         37
#define kOutfModInertialDamper   38
#define kOutfModDeionizer        39
#define kOutfModIonAbsorber      40
#define kOutfModGravityResist    41
#define kOutfModDeadlyResist     42  /* deadly stellars */
#define kOutfModPaint            43
#define kOutfModNoReinforcements 44  /* a govt class, or -1 for all */
#define kOutfModMaxGuns          45
#define kOutfModMaxTurrets       46
#define kOutfModBomb             47
#define kOutfModIFFScrambler     48  /* a govt class */
#define kOutfModRepair           49
#define kOutfModNonlethalBomb    50

#define kOutfTechAbsent 0x7fff

/* oütf Flags bits (Nova Bible) */
#define kOutfFixedGun          0x001
#define kOutfTurret            0x002
#define kOutfPersistent        0x004  /* survives ship trade */
#define kOutfCantSell          0x008
#define kOutfRemoveAfterBuy    0x010
#define kOutfMissionPersistent 0x020  /* survives a mission's ship change */
#define kOutfCheckRequire      0x100
#define kOutfCostScaled        0x200
#define kOutfMassScaled        0x400  /* mass scales with the player's ship */
#define kOutfSellAnywhere      0x800
#define kOutfSupersedes        0x1000
#define kOutfShowInRanks       0x2000
#define kOutfTestAvailability  0x4000

#define kCloakOnRadar      0x0002
#define kCloakDropsShields 0x0004
#define kCloakEndsWhenHit  0x0008
#define kCloakArea         0x1000

#define kCloakScanRadar        0x0001
#define kCloakScanScreen       0x0002
#define kCloakScanUntargetable 0x0004  /* targets untargetable ships */
#define kCloakScanTargets      0x0008  /* targets cloaked ships */

/* spöb Flags (SpobRecord.flags is unsigned long) */
#define kSpobCanLand               0x00000001UL
#define kSpobTradeCenter           0x00000002UL  /* commodity exchange */
#define kSpobHasOutfitter          0x00000004UL
#define kSpobHasShipyard           0x00000008UL
#define kSpobIsStation             0x00000010UL
#define kSpobUninhabited           0x00000020UL  /* no traffic control or refuelling */
#define kSpobHasBar                0x00000040UL
#define kSpobLandOnlyWhenDestroyed 0x00000080UL
#define kSpobPriceBits             0x77777700UL  /* the six commodities' price levels */
#define kSpobDemandLow0            0x10000000UL
#define kSpobDemandMedium0         0x20000000UL
#define kSpobDemandHigh0           0x40000000UL
#define kSpobDemandLow1            0x01000000UL
#define kSpobDemandMedium1         0x02000000UL
#define kSpobDemandHigh1           0x04000000UL
#define kSpobDemandLow2            0x00100000UL
#define kSpobDemandMedium2         0x00200000UL
#define kSpobDemandHigh2           0x00400000UL
#define kSpobDemandLow3            0x00010000UL
#define kSpobDemandMedium3         0x00020000UL
#define kSpobDemandHigh3           0x00040000UL
#define kSpobDemandLow4            0x00001000UL
#define kSpobDemandMedium4         0x00002000UL
#define kSpobDemandHigh4           0x00004000UL
#define kSpobDemandLow5            0x00000100UL
#define kSpobDemandMedium5         0x00000200UL
#define kSpobDemandHigh5           0x00000400UL

/* spöb Flags2 */
#define kSpobFrame0Between     0x0001  /* the first frame shows after each later one */
#define kSpobRandomFrames      0x0002
#define kSpobLoopSound         0x0010
#define kSpobAlwaysDominated   0x0020
#define kSpobStartsDestroyed   0x0040
#define kSpobAnimWhenDestroyed 0x0080
#define kSpobDeadly            0x0100  /* ships that touch it are destroyed */
#define kSpobFiresWhenProvoked 0x0200
#define kSpobBuysAnyOutfit     0x0400  /* buys any nonpermanent outfit, whatever the tech level */
#define kSpobHypergate         0x1000
#define kSpobWormhole          0x2000
#define kSpobGateOrWormhole    (kSpobHypergate | kSpobWormhole)

/* spöb MinStatus: the legal record landing takes */
#define kMinStatusAlways (-32767)
#define kMinStatusNever  32767

/* CalcPortDemand's answers */
#define kDemandLow    1
#define kDemandMedium 2
#define kDemandHigh   4

/* gövt Flags */
#define kGovtXenophobic          0x0001
#define kGovtEnforcesAbroad      0x0002  /* attacks a criminal player outside its own systems */
#define kGovtAlwaysAttacksPlayer 0x0004
#define kGovtImmuneToPlayer      0x0008  /* the player's shots pass its ships */
#define kGovtRetreatsWhenHurt    0x0010  /* warships retreat below 25% shields */
#define kGovtIgnoredByNosy       0x0020  /* nosy non-allied ships ignore its ships under attack */
#define kGovtNeverAttacksPlayer  0x0040
#define kGovtFreighterHalfJam    0x0080  /* freighters get half the warships' jamming */
#define kGovtPersNoEscapePod     0x0100  /* përs ships act as if they used an escape pod */
#define kGovtWarshipsBribable    0x0200
#define kGovtNoComm              0x0400  /* its ships are deaf to hails */
#define kGovtAlwaysDisabled      0x0800  /* its ships start disabled (derelicts) */
#define kGovtPlunders            0x1000
#define kGovtFreightersBribable  0x2000
#define kGovtPlanetsBribable     0x4000
#define kGovtGreedy              0x8000  /* larger bribes; its planets always take one */

/* gövt Flags2 */
#define kGovtNotTalkative       0x0001  /* no request-assistance / beg-for-mercy button */
#define kGovtMinor              0x0002  /* its territory on the map is smaller */
#define kGovtNoInfluence        0x0004  /* the map's boundaries leave its systems out */
#define kGovtSilent             0x0008  /* no distress calls, no greetings */
#define kGovtRoadsideAssistance 0x0010
#define kGovtNoHypergates       0x0020
#define kGovtPrefersHypergates  0x0040
#define kGovtPrefersWormholes   0x0080

/* mïsn Flags (copied to MissionRecord, MissionState and MissionAvailRec .flags) */
#define kMissionAutoAbort        0x0001
#define kMissionNoDestArrows     0x0002
#define kMissionCantRefuse       0x0004
#define kMissionTakesFuel        0x0008  /* takes 100 units of fuel when it auto-aborts */
#define kMissionInfiniteAuxShips 0x0010
#define kMissionFailIfScanned    0x0020
#define kMissionAbortPenalty     0x0040  /* -5x CompReward on abort */
#define kMissionBriefingArrow    0x0100  /* green arrow on the briefing map */
#define kMissionExtraArrow       0x0200  /* also mark the mission's system */
#define kMissionHidden           0x0400
#define kMissionFixedShipType    0x0800  /* special ships' type picked once at start */
#define kMissionNotForFreighters 0x2000
#define kMissionNotForWarships   0x4000
#define kMissionFailIfBoarded    0x8000  /* by pirates */

/* mïsn Flags2 */
#define kMissionNeedsCargoSpace 0x0001
#define kMissionPaysOnAbort     0x0002
#define kMissionFailIfDisabled  0x0004  /* fails if the player is disabled or destroyed */

/* mïsn ShipGoal */
#define kMissionGoalNone     (-1)
#define kMissionGoalDestroy  0
#define kMissionGoalDisable  1
#define kMissionGoalBoard    2
#define kMissionGoalEscort   3
#define kMissionGoalObserve  4
#define kMissionGoalRescue   5
#define kMissionGoalChaseOff 6
/* mïsn PickupMode, DropOffMode */
#define kPickupAtStart       0
#define kPickupAtTravelStel  1
#define kPickupOnBoarding    2
#define kDropOffAtTravelStel 0
#define kDropOffAtMissionEnd 1
/* mïsn ShipStart; -1 to -16: at that nav default */
#define kShipStartNavFirst        (-1)
#define kShipStartNavLast         (-16)
#define kShipStartJumpIn          1
#define kShipStartCloaked         2
#define kShipBehavAttackPlayer    0  /* mïsn ShipBehav */
#define kShipBehavProtectPlayer   1
#define kShipBehavDestroyStellars 2  /* the system's stellars */

#define kPersCaptainHector 1023  /* the shareware enforcer */
#define kPersBountyHunter  1022

/* përs Flags */
#define kPersHoldsGrudge          0x0001
#define kPersEscapePod            0x0002  /* escape pod and afterburner */
#define kPersQuoteIfGrudge        0x0004
#define kPersQuoteIfLikes         0x0008
#define kPersQuoteOnAttack        0x0010
#define kPersQuoteIfDisabled      0x0020
#define kPersSwapsShip            0x0040  /* replaces the LinkMission's single special ship */
#define kPersQuoteOnce            0x0080
#define kPersDeactivateOnAccept   0x0100
#define kPersOfferWhenBoarded     0x0200  /* LinkMission offered on boarding; else on hailing */
#define kPersQuoteNeedsMission    0x0400
#define kPersLeavesOnAccept       0x0800
#define kPersNotForWimpyFreighter 0x1000
#define kPersNotForBeefyFreighter 0x2000
#define kPersNotForWarship        0x4000
#define kPersShowsDisasters       0x8000

/* përs Flags2 */
#define kPersStartsNoFuel       0x0001

/* düde Flags */
#define kDudeCarriesFood       0x0001
#define kDudeCarriesIndustrial 0x0002
#define kDudeCarriesMedical    0x0004
#define kDudeCarriesLuxury     0x0008
#define kDudeCarriesMetal      0x0010
#define kDudeCarriesEquipment  0x0020
#define kDudeCargoMask         0x003f  /* the six cargo-class bits */
#define kDudeCarriesMoney      0x0040  /* the amount depends on the ship's price */
#define kDudeUntouchable       0x0100  /* it and the player shoot through each other */

/* düde InfoTypes (DudeRecord.adviceFlags) */
#define kDudeInfoPrices    0x1000  /* good prices */
#define kDudeInfoDisasters 0x2000
#define kDudeInfoAdvice    0x4000  /* specific advice: STR# 7500 + the low 12 bits */
#define kDudeInfoGovtHail  0x8000
#define kDudeInfoAny       (kDudeInfoPrices | kDudeInfoDisasters | kDudeInfoAdvice | kDudeInfoGovtHail)

/* ränk Flags */
#define kRankGrantDropsSameGovt      0x0001
#define kRankDropsSameGovt           0x0002
#define kRankLostOnAttack            0x0004  /* lost on destroying or disabling the govt's ships */
#define kRankNeverDropped            0x0008
#define kRankGrantDropsLowerPriority 0x0010
#define kRankDropsLowerPriority      0x0020
#define kRankLostOnCrime             0x0040
#define kRankNotAttacked             0x0100
#define kRankCanAlwaysLand           0x0200
#define kRankCallsAssistance         0x0400
#define kRankFreeRepair              0x0800

/* jünk, flët, crön and chär Flags */
#define kJunkTribbles          0x0001
#define kJunkPerishable        0x0002
#define kFleetFlagRandomCargo  0x0001
#define kCronIterateOnActivate 0x0001
#define kCronIterateOnEnd      0x0002
#define kCharIsDefault         0x0001

#define kEBugLastField 31

/* the switches that are read */
#define kEBugNoObjects        0
#define kEBugNoMissions       1
#define kEBugShowStack        4
#define kEBugKeepMissionState 9
#define kEBugNoGame           10
#define kEBugNoPilotFiles     12
#define kEBugNoPilotUpdate    13
#define kEBugForceRandom      15

/* the resource records as stored (Nova Bible layouts); `reserved` is the spare words at a record's end */
#pragma options align=mac68k
typedef struct SpinRes {
    short spriteID;
    short maskID;
    short xSize;
    short ySize;
    short xTiles;
    short yTiles;
} SpinRes, **SpinHandle;

typedef struct ShanRes {
    short baseImageID;
    short baseMaskID;
    short baseSetCount;
    short baseXSize;
    short baseYSize;
    short baseTransparency;
    short altImageID;
    short altMaskID;
    short altSetCount;
    short altXSize;
    short altYSize;
    short glowImageID;
    short glowMaskID;
    short glowXSize;
    short glowYSize;
    short lightImageID;
    short lightMaskID;
    short lightXSize;
    short lightYSize;
    short weapImageID;
    short weapMaskID;
    short weapXSize;
    short weapYSize;
    short flags;
    short animDelay;
    short weapDecay;
    short framesPer;
    short blinkMode;
    short blinkValue[kBlinkValues];
    short shieldImageID;
    short shieldMaskID;
    short shieldXSize;
    short shieldYSize;
    struct {
        short x[kExitLanes];
        short y[kExitLanes];
    } mountPos[kWeapExits];
    short upCompressX;
    short upCompressY;
    short downCompressX;
    short downCompressY;
    short mountPosZ[kWeapExits][kExitLanes];
    short reserved[8];
} ShanRes;

/* the colours are 24-bit, 0xRRGGBB */
typedef struct IntfRes {
    unsigned long brightText;
    unsigned long dimText;
    Rect radarArea;
    unsigned long brightRadar;
    unsigned long dimRadar;
    Rect shieldArea;
    unsigned long shieldColor;
    Rect armorArea;
    unsigned long armorColor;
    Rect fuelArea;
    unsigned long fuelFull;
    unsigned long fuelPartial;
    Rect navArea;
    Rect weapArea;
    Rect targArea;
    Rect cargoArea;
    char statusFont[64];
    short statFontSize[2];
    short statusBkgnd;
} IntfRes;

/* a debug switch per word */
typedef struct EBugRes {
    short flag[kEBugLastField + 1];
} EBugRes;

typedef struct OopsRes {
    short stellar;
    short commodity;
    short priceDelta;
    short duration;
    short freq;
    char activateOn[256];
    short reserved[8];
} OopsRes;

typedef struct BoomRes {
    short frameAdvance;
    short soundIndex;
    short graphicIndex;
} BoomRes;

typedef struct NebuRes {
    short xPos;
    short yPos;
    short xSize;
    short ySize;
    char activeOn[255];
    char onExplore[255];
} NebuRes;

/* the six fields named ..BitSet, ..BitClr and failIfScan are EV Override's, unused in Nova */
typedef struct MisnRes {
    short availStel;
    short availBitSet;
    short availLoc;
    short availRecord;
    short availRating;
    short availRandom;
    short travelStel;
    short returnStel;
    short cargoType;
    short cargoQty;
    short pickupMode;
    short dropOffMode;
    short scanMask;
    short failIfScan;
    long payVal;
    short shipCount;
    short shipSyst;
    short shipDude;
    short shipGoal;
    short shipBehav;
    short shipNameID;
    short shipStart;
    short compGovt;
    short compReward;
    short shipSubtitle;
    short briefText;
    short quickBrief;
    short loadCargText;
    short dumpCargoText;
    short compText;
    short failText;
    short timeLimit;
    short canAbort;
    short shipDoneText;
    short availBitClr;
    short auxShipCount;
    short auxShipDude;
    short auxShipSyst;
    short compBitSet2;
    short flags;
    short flags2;
    short compBitSet4;
    short failBitSet2;
    short refuseText;
    short availShipType;
    char availBits[255];
    char onAccept[255];
    char onRefuse[255];
    char onSuccess[255];
    char onFailure[255];
    char onAbort[255];
    unsigned long require1;
    unsigned long require2;
    short datePostInc;
    char onShipDone[255];
    char acceptButton[32];
    char refuseButton[32];
    short dispWeight;
    short reserved[8];
} MisnRes;

typedef struct SpobRes {
    short xPos;
    short yPos;
    short type;
    unsigned long flags;
    short tribute;
    short techLevel;
    short specialTech[3];
    short govt;
    short minStatus;
    short custPicID;
    short custSndID;
    short defenseDude;
    short defCount;
    short flags2;
    short animDelay;
    short frame0Bias;
    short hyperLink[kSpobHyperLinks];
    char onDominate[255];
    char onRelease[255];
    long fee;
    short gravity;
    short weapon;
    long strength;
    short deadType;
    short deadTime;
    short explodType;
    char onDestroy[255];
    char onRegen[255];
    short specialTech2[5];
    short reserved[8];
} SpobRes;

typedef struct OutfRes {
    short dispWeight;
    short mass;
    short techLevel;
    short modType;
    short modVal;
    short max;
    short flags;
    long cost;
    short modType2;
    short modVal2;
    short modType3;
    short modVal3;
    short modType4;
    short modVal4;
    unsigned long contribute1;
    unsigned long contribute2;
    unsigned long require1;
    unsigned long require2;
    char availability[255];
    char onPurchase[255];
    char onSell[255];
    char shortName[64];
    char lcName[64];
    char lcPlural[64];
    short itemClass;
    short scanMask;
    short buyRandom;
    short require3;
    short reserved[8];
} OutfRes;

typedef struct RankRes {
    short weight;
    short attachTo;
    short priceMod;
    long salary;
    long salaryCap;
    unsigned long contribute[2];
    short flags;
    char name[64];
    char shortName[64];
} RankRes;

typedef struct SystRes {
    short xPos;
    short yPos;
    short con[kMaxSystemLinks];
    short nav[kNavSlots];
    short dudeTypes[kSystemDudes];
    short probs[kSystemDudes];
    short avgShips;
    short govt;
    short message;
    short asteroids;
    short interference;
    short person[kSystemPersons];
    short personProb[kSystemPersons];
    unsigned long bkgndColor;
    short murk;
    short astTypes;
    char visibility[256];
    short reinfFleet;
    short reinfTime;
    short reinfInterval;
    short reserved[8];
} SystRes;

typedef struct WeapRes {
    short reload;
    short count;
    short massDmg[2];
    short guidance;
    short speed;
    short ammoType;
    short graphic;
    short inaccuracy;
    short sound;
    short impact;
    short explodType;
    short proxRadius;
    short blastRadius;
    short flags;
    short seeker;
    short smokeSet;
    short decay;
    short particles;
    short partVel;
    short partLifeMin;
    short partLifeMax;
    unsigned long partColor;
    short beamLength;
    short beamWidth;
    short falloff;
    unsigned long beamColor;
    unsigned long coronaColor;
    short subCount;
    short subType;
    short subTheta;
    short subLimit;
    short proxSafety;
    short flags2;
    short ionization;
    short hitParticles;
    short hitPartLife;
    short hitPartVel;
    unsigned long hitPartColor;
    short recoil;
    short exitType;
    short burstCount;
    short burstReload;
    short jamVuln[kJamTypes];
    short flags3;
    short durability;
    short guidedTurn;
    short maxAmmo;
    short liCohesive;
    short liAmplitude;
    unsigned long liColor;
    short reserved[8];
} WeapRes;

typedef struct DudeRes {
    short aiType;
    short govt;
    short booty;
    short infoTypes;
    short shipTypes[kDudeShipSlots];
    short probs[kDudeShipSlots];
    short reserved[8];
} DudeRes;

typedef struct GovtRes {
    short voiceType;
    short flags;
    short flags2;
    short scanFine;
    short crimeTol;
    short penalty[kCrimes];
    short initialRec;
    short maxOdds;
    short classes[kGovtClasses];
    short allies[kGovtClasses];
    short enemies[kGovtClasses];
    short skillMult;
    short scanMask;
    char commName[16];
    char targetCode[16];
    unsigned long require[2];
    short inhJam[kJamTypes];
    char mediumName[64];
    unsigned long color;
    unsigned long shipColor;
    short interfaceID;
    short newsPic;
    short reserved[8];
} GovtRes;

typedef struct FletRes {
    short leadShip;
    short escortShip[kFleetEscorts];
    short minCount[kFleetEscorts];
    short maxCount[kFleetEscorts];
    short govt;
    short linkSyst;
    char activateOn[256];
    short quote;
    short flags;
    short reserved[8];
} FletRes;

typedef struct JunkRes {
    short soldAt[kJunkPorts];
    short boughtAt[kJunkPorts];
    short basePrice;
    short flags;
    short scanMask;
    char lcName[64];
    char abbrev[64];
    char buyOn[255];
    char sellOn[255];
} JunkRes;

typedef struct CronRes {
    short firstDay;
    short firstMonth;
    short firstYear;
    short lastDay;
    short lastMonth;
    short lastYear;
    short random;
    short duration;
    short preHoldoff;
    short postHoldoff;
    short indNewsStr;
    short flags;
    char enableOn[255];
    char onStart[255];
    char onEnd[255];
    unsigned long contribute[2];
    unsigned long require[2];
    short newsGovt[kCronGovts];
    short govtNewsStr[kCronGovts];
} CronRes;

typedef struct RoidRes {
    short strength;
    short spinRate;
    short yieldType;
    short yieldQty;
    short partCount;
    unsigned long partColor;
    short fragType[2];
    short fragCount;
    short explodType;
    short mass;
    short reserved[8];
} RoidRes;

typedef struct ColrRes {
    unsigned long buttonColor[3];
    char menuFont[64];
    short menuFontSize;
    unsigned long menuColor[2];
    unsigned long gridColor[2];
    Rect progressBar;
    unsigned long progressColor[3];
    short buttonPos[12];
    unsigned long floatingMapColor;
    unsigned long listColor[3];
    unsigned long escortHiliteColor;
    char buttonFont[64];
    short buttonFontSize;
    short logoPos[2];
    short rolloverPos[2];
    short slidePos[kMainSlides * 2];
} ColrRes;

typedef struct ShipRes {
    short cargo;
    short shield;
    short accel;
    short speed;
    short turn;
    short energy;
    short freeSpace;
    short armor;
    short shieldRe;
    short wType[4];
    short wCount[4];
    short ammo[4];
    short maxGun;
    short maxTur;
    short techLevel;
    long cost;
    short deathDelay;
    short armorRe;
    short explode[2];
    short dispWeight;
    short mass;
    short length;
    short inherentAI;
    short crew;
    short strength;
    short inherentGovt;
    short flags;
    short podCount;
    short defaultItems[4];
    short itemCount[4];
    short fuelRegen;
    short skillVar;
    short flags2;
    unsigned long contribute1;
    unsigned long contribute2;
    char availability[255];
    char appearOn[255];
    char onPurchase[255];
    short deionize;
    short ionizeMax;
    short keyCarried;
    short defaultItems2[4];
    short itemCount2[4];
    unsigned long require1;
    unsigned long require2;
    short buyRandom;
    short hireRandom;
    short unused38C[34]; /* stand-in: only the size and the place are known */
    char onCapture[255];
    char onRetire[255];
    char shortName[64];
    char commName[32];
    char longName[128];
    char movieName[31];
    short wType2[4];
    short wCount2[4];
    short ammo2[4];
    char subtitle[64];
    short flags3;
    short upgradeTo;
    unsigned long escUpgrdCost;
    unsigned long escSellValue;
    short escortType;
    short reserved[8];
} ShipRes;

typedef struct PersRes {
    short linkSyst;
    short govt;
    short aiType;
    short aggress;
    short coward;
    short shipType;
    Rect weapType;
    Rect weapCount;
    Rect ammoLoad;
    long credits;
    short shieldMod;
    short hailPict;
    short commQuote;
    short hailQuote;
    short linkMission;
    short flags;
    char activateOn[256];
    short grantClass;
    short grantCount;
    short grantProb;
    char subtitle[64];
    unsigned long shipColor;
    short flags2;
    short reserved[8];
} PersRes;

/* the text, then (when the resource is longer) the PICT id, the movie name and the flags */
typedef struct DescRes {
    char text[1];
} DescRes;

/* read in place through charFileHand */
typedef struct CharRes {
    long cash;
    short shipType;
    short startSyst[kStartSystSlots];
    short govt[kGovtSlots];
    short standing[kGovtSlots];
    short kills;
    short introPICT[kIntroSlides];
    short introDelay[kIntroSlides];
    short introTextID;
    char onStart[256];
    unsigned short flags;
    short startDay;
    short startMonth;
    short startYear;
    char prefix[16];
    char suffix[16];
    short reserved[8];
} CharRes;
#pragma options align=reset

typedef struct OutfRecord {
    short techLevel;
    short mass;
    short modType[kOutfMods]; /* kOutfMod..., each with its modVal */
    short modVal[kOutfMods];
    short maxCount;
    short flags;
    short itemClass;
    short dispWeight;
    short buyRandom;          /* percent, against dailyRoll */
    short dailyRoll;
    short sameNameIndex;      /* the first outfit with this name */
    short govtRestrict;       /* kRestrict... */
    long cost;
    unsigned short scanMask;
    unsigned char name[64];
    char availability[255];
    char onPurchase[255];
    char onSell[255];
    long contributes[2];
    long requires[2];
    Boolean persistent;
} OutfRecord;

typedef struct ShipRec {
    short cargo;
    short fuel;                                 /* kHyperFuelUnit is one jump */
    short freeMass;
    short maxGuns;
    short maxTurrets;
    short techLevel;
    short strength;
    short escortType;                           /* kEscort... */
    short deathDelay;                           /* frames from the last hit to the explosion */
    short inherentAI;                           /* kAIType... */
    short defOutfID[kDefaultOutfitSlots];
    short defOutfCount[kDefaultOutfitSlots];
    short fuelRegen;                            /* frames a unit */
    float turnRate;                             /* degrees a frame */
    float accel;
    float maxSpeed;                             /* pixels a frame */
    float mobilityFactor;                       /* how fast it winds up for a jump */
    float deionize;
    float weapDecay;
    float shieldRech;                           /* points a frame, like armorRech */
    float armorRech;
    long cost;
    long shield;
    long armor;
    long escUpgradeCost;
    long tradeIn;
    unsigned char name[64];
    unsigned char subtitle[64];
    char availability[255];
    char onPurchase[255];
    char appearOn[255];
    char onCapture[255];
    char onRetire[255];
    short weapCount[kMaxWeapTypes];
    short weapAmmo[kMaxWeapTypes];
    short flags;
    short flags2;
    short flags3;
    short mass;
    short shipLength;
    short crew;
    short inherentGovt;                         /* whose side it is on in a fight; -1: none */
    short inherentGovtB;                        /* whose voice, status bar and jamming it has; -1: none */
    short skillVar;                             /* percent by which ships of the type differ */
    short ionizeMax;
    short altSets;
    short animDelay;
    short baseSets;
    unsigned short transparency;
    short keyCarried;                           /* the ship type that changes its looks when aboard */
    short framesPer;                            /* headings in a set of frames */
    short spriteIndex;                          /* the type whose sprite it shares, or its own */
    short shipyardPictID;
    short targetPictID;
    short dispWeight;
    short aiSkill;                              /* 80 to 100, by escortType: see ShotObj.hitRoll */
    short blinkMode;                            /* kBlink... */
    short blinkValue[kBlinkValues];
    short explode1;
    short explode2;
    short podCount;
    short upgradeTo;
    unsigned short shanFlags;
    unsigned short hireRandom;
    unsigned short buyRandom;
    unsigned short dailyHireRoll;
    unsigned short dailySaleRoll;
    long contributes[2];
    long requires[2];
    Boolean massExpansionsAllowed;
    unsigned char canAppear;
    ShortPoint weapPos[kWeapExits][kExitLanes]; /* where the shots leave, by exitType and barrel */
    short weapPosZ[kWeapExits][kExitLanes];
    FloatPoint compress[2];
    short *frameAngles;                         /* heading of each frame, for kShanSkewCorrect */
    short registered;
    short hacked;
} ShipRec;

/* an event of the calendar */
typedef struct CronRecord {
    Boolean active;
    Boolean loaded;
    DateTimeRec firstDate;
    DateTimeRec lastDate;
    short random;            /* percent, each day */
    short duration;          /* days */
    short preHoldoff;
    short postHoldoff;
    short durationCounter;   /* days left */
    short holdoffCounter;    /* days until it begins, or may begin again */
    short govts[kCronGovts]; /* whose news has govtValues[] */
    short govtValues[kCronGovts];
    short indNewsStr;        /* the news anywhere else */
    unsigned short flags;
    long contributes[2];
    long requires[2];
    char enableOn[255];
    char onStart[255];
    char onEnd[255];
} CronRecord;

typedef struct PersRecord {
    short linkSyst;    /* where he may appear: a system, or systems of a government */
    short govt;
    short aiType;
    short aggression;
    short coward;      /* percent of shield at which he flees */
    short shipType;
    short commQuote;
    short hailQuote;
    short linkMission; /* index of the mission he offers; -1: none */
    short hailPict;
    unsigned short flags;
    unsigned short flags2;
    short weapCount[kMaxWeapTypes];
    short unk218[256]; /* stand-in: only the size and the place are known */
    short weapAmmo[kMaxWeapTypes];
    long credits;
    float shieldMod;   /* factor on shield and armor; below 0: invulnerable */
    Boolean loaded;    /* alive */
    Boolean grudge;    /* against the player */
    Boolean canAppear;
    Boolean prepared;
    char name[32];
    char activeOn[255];
    char subtitle[64];
    short grantClass;  /* the itemClass of outfits he gives */
    short grantProb;   /* percent */
    short grantCount;
    short sameNameIndex;
    RGBColor shipColor;
} PersRecord;

typedef struct SystRecord {
    ShortPoint pos;
    short influenceX;
    short influenceY;
    short govt;
    short links[kMaxSystemLinks];
    short navDefault[kNavSlots];     /* its stellars */
    short dudeTypes[kSystemDudes];
    short dudeProbs[kSystemDudes];
    short fleets[kSystemDudes];
    short fleetProbs[kSystemDudes];
    short fleetCount;
    short fleetProbTotal;
    short avgShips;
    short exploreLevel;              /* kSystem... */
    short message;
    short asteroidCount;             /* how many at a time */
    short interference;              /* percent of static on the radar */
    short persons[kSystemPersons];
    short persProbs[kSystemPersons]; /* percent */
    short colocNext;                 /* the next system at the same place on the map */
    short colocGroup;                /* the first system there */
    short murk;                      /* percent; -1: the stars vanish too */
    short reinforceFleet;
    short reinforceTime;             /* frames until it comes */
    short reinforceInterval;         /* days until it may be called again */
    short reinforceDaysLeft;
    float reinforceTimer;
    unsigned char name[32];
    char visibility[255];
    Boolean loaded;                  /* exists now: visibility is true */
    Boolean known;                   /* shown on the map */
    Boolean prepared;
    RGBColor rgb;
    unsigned short astTypes;
    unsigned long mapPixel;
} SystRecord;

typedef struct NebuRecord {
    short xPos;
    short yPos;
    short width;
    short height;
    Boolean loaded;
    Boolean explored;
    char activeOn[255];
    char onExplore[255];
} NebuRecord;

typedef struct DudeRecord {
    short aiType;
    short govt;
    short shipTypes[kDudeShipSlots];
    short shipProbs[kDudeShipSlots];
    unsigned short flags;
    unsigned short adviceFlags;
    Boolean loaded;
} DudeRecord;

typedef struct JunkRecord {
    short soldAt[kJunkPorts];
    short boughtAt[kJunkPorts];
    short basePrice;
    short held;
    unsigned short flags;
    unsigned short scanMask;
    unsigned char name[256];
    char abbrev[256];
    char lcName[256];
    char buyOn[255];
    char sellOn[255];
} JunkRecord;

/* a rank at run time */
typedef struct RankRecord {
    Boolean active;
    Boolean loaded;
    short index;
    short priority;
    short govt;
    short priceMod;
    long salary;
    long salaryCap;
    long contributes[2];
    unsigned short flags;
    char name[128];
    char convName[64];
    char shortName[64];
} RankRecord;

/* a disaster: the price of a commodity changes for some days */
typedef struct OopsRecord {
    short stellar;   /* resource ID; -1 any, -2 all */
    short stellarID; /* the index it struck */
    short commodity;
    short amount;    /* added to the price */
    short duration;
    short freq;      /* percent, each day */
    short countdown; /* days left */
    char activateOn[255];
    unsigned char name[256];
    Boolean active;
    Boolean loaded;
} OopsRecord;

typedef struct FletRecord {
    short leadShipType;
    short govt;
    short escortTypes[kFleetEscorts];
    short escortMin[kFleetEscorts];
    short escortMax[kFleetEscorts];
    short linkSyst;
    short quoteStrList;
    char activateOn[255];
    unsigned short flags;
    Boolean usable;
} FletRecord;

/* flag tests */
#define OutfCostScaled(o)  ((o)->flags & kOutfCostScaled)
#define OutfMassScaled(o)  ((o)->flags & kOutfMassScaled)
#define OutfPersistent(o)  ((o)->flags & kOutfPersistent)
#define SpobCanLand(s)               ((s)->flags & kSpobCanLand)
#define SpobHasBar(s)                ((s)->flags & kSpobHasBar)
#define SpobIsHyperOrWorm(s)         ((s)->flags2 & kSpobGateOrWormhole)
#define SpobUninhabited(s)           ((s)->flags & kSpobUninhabited)
#define SpobLandOnlyWhenDestroyed(s) ((s)->flags & kSpobLandOnlyWhenDestroyed)
#define SpobHasShipyard(s)   ((s)->flags & kSpobHasShipyard)

/* the calls that take a record */
extern long AdjustedItemCost(OutfRecord *outf, struct ShipRec *ship);
extern long AdjustedItemMass(OutfRecord *outf, struct ShipRec *ship);
extern void GetShipPaintColor(struct ShipObj *ship, unsigned short *red,
                         unsigned short *green, unsigned short *blue);
extern void MungeBriefing(Boolean briefing, short which);
extern unsigned char LaunchFighter(struct ShipObj *parent, short weapType);
extern void SpawnSmoke(FloatPoint pos, short type, short sprite);
extern Boolean StellarIsDestroyed(SpobRecord *spob);
extern Boolean StellarIsLandable(SpobRecord *spob);
extern Boolean StellarIsNormalLandable(SpobRecord *spob);
#define kBlessNotAttacked 0  /* blessesPlayer[] */
#define kBlessCanLand     1
extern unsigned char PlayerBlessedByGovt(short govt, short which);

/* the tables */

extern NebuRecord *nebulaData;
extern DudeRecord *dudeData;
extern JunkRecord *junkData;
extern BoomRecord *explodType;
extern RankRecord *rankData;
extern OopsRecord *disasterData;
extern FletRecord *fleetData;
extern SpobRecord *stellarData; /* the planets, stations and gates */
extern SystRecord *systemData;  /* the star systems */
extern GovtRecord *govtData;
extern ShipRec *shipClass;
extern OutfRecord *outfitSystem; /* the outfits; how many the player has: shipSystems[] */
extern PersRecord *personData;
extern WeapRecord *weaponStats;
extern CronRecord *cronEvent;

#endif
