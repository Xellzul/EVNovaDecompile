#ifndef GAMECONST_H
#define GAMECONST_H
/* the numbers of the game: sizes of tables, resource IDs, states */

#define kGameVersion          "1.1.1"
#define kBuildDate            "Dec  6 2011"
#define kBetaPilotVersion     107
#define kPilotVersion         300
#define kMacOSXSystemVersion  0x1000

/* table sizes */
#define kMaxShips             64  /* shipData slots; slot 0 is the player */
#define kMaxShipTypes         768
#define kMaxWeapTypes         256
#define kMaxOutfits           512
#define kMaxSystems           2048
#define kMaxStellars          2048
#define kMaxNebulae           32
#define kMaxGovts             256
#define kMaxDudes             512
#define kMaxFleets            256
#define kMaxPersons           1024
#define kMaxRanks             128
#define kMaxCrons             512
#define kMaxDisasters         256
#define kMaxJunks             128

#define kMaxCargo             256  /* junk included */

#define kMaxMissions          1000
#define kMaxActiveMissions    16
#define kMaxMissionSysts      32
#define kMaxMissionBits       10000
#define kMaxHyperRoute        32
#define kMaxNavTargets        4

#define kMaxShots             128
#define kMaxBeams             64
#define kMaxExplods           32
#define kMaxExplodTypes       64  /* bööm 128..191 */
#define kMaxSmoke             64
#define kMaxSmokeSets         8
#define kSmokeBig             0   /* SmokeSlot.type */
#define kSmokeSmall           1
#define kSmokePersistent      2   /* added to the size */
#define kMaxAsteroids         16
#define kMaxRoidTypes         16
#define kMaxBoxes             64
#define kMaxPods              32
#define kMaxStars             20

#define kMasterStellarSprites 256
#define kStellarSprites       16
#define kPictCacheSlots       128

/* lists in a resource */
#define kShipMounts           8
#define kShipSprites          6
#define kWeapExits            4  /* gun, turret, guided, beam */
#define kMassDamage           0  /* damage[] */
#define kEnergyDamage         1
#define kDamageTypes          2
#define kExitLanes            4
#define kBlinkValues          4
#define kDefaultOutfitSlots   8
#define kOutfMods             4
#define kJamTypes             4
#define kSpecialTechs         8
#define kSpobHyperLinks       8
#define kMaxSystemLinks       16
#define kSystemUnexplored     0  /* exploreLevel */
#define kSystemExplored       1
#define kSystemLandedIn       2
#define kNavSlots             16
#define kSystemDudes          8  /* düdes and flëts */
#define kSystemPersons        8
#define kDudeShipSlots        16
#define kFleetEscorts         4
#define kGovtSlots            4
#define kCronGovts            4
#define kGovtClasses          4
#define kStartSystSlots       4  /* chär */
#define kJunkPorts            8
#define kNavPresets           4
#define kMinHotRectSize       48
#define kHotRectInset         -16
#define kPartShades           8
#define kBoxSprites           5

/* time and angles */
#define kTicksPerSecond       60
#define kBackgroundSleep      30       /* ticks */
#define kExpandRate           60.0     /* units per second */
#define kFrameSeconds         0.03333  /* 1/30 */

#define kDailyRollRange       100
#define kGameYearOffset       250  /* the game opens this far after the host clock */

#define kQuarterCircle        90
#define kHalfCircle           180
#define kFullCircle           360
#define kHalfTurn             180.0f
#define kFullCircleF          360.0f
#define kStopped              0.0

/* ships */
/* ShipObj.aiState, as DrawHighGoalAbbreviation prints it. Stel: targetStellar; Sh: targetShip; Hyp: a jump;
   Pr, Par: the parentShip; Ast: an asteroid; HG: a hypergate or wormhole */
enum {
    kAIStateHiJack,    /* idle: the next one is chosen */
    kAIStateGoStel,
    kAIStateHypOut,
    kAIStateDefRet,    /* flee from targetShip */
    kAIStateFightSh,
    kAIStateGoHome,    /* a fighter returns to its parentShip */
    kAIStateWait,
    kAIStateInspect,
    kAIStateJumpIn,    /* arrive by a jump */
    kAIStateRefuel,
    kAIStateFlyPr,
    kAIStateHypPr,
    kAIStateProtect,   /* keep with the player */
    kAIStatePlunder,   /* disable targetShip and board it */
    kAIStateUnPlunder, /* draw off after that */
    kAIStateRepair,    /* board the disabled targetShip and repair it */
    kAIStateAtkAster,
    kAIStateScoop,     /* gather boxes from asteroids */
    kAIStateDestStel,
    kAIStateConfused,  /* its leader is gone: drift for a while */
    kAIStateGoHGate,
    kAIStateEmerge,
    kAIStateCountWait  /* wait until aiTimer has run out */
};

/* ShipObj.aiSubstate, as DrawLowGoalAbbreviation prints it */
enum {
    kSubLoJack,     /* idle */
    kSubKillSpd,    /* brake */
    kSubFlyStel,
    kSubFlyHypD,    /* away from the centre, to where a jump is possible */
    kSubHypJmp,
    kSubRunAwy,
    kSubTF, /* "T+F" */
    kSubMissile,
    kSubDock,       /* into the parentShip's bay */
    kSubChase,      /* toward a ship at full speed */
    kSubZoom,       /* brake after a jump */
    kSubChasSlw,    /* like kSubChase, slower when near */
    kSubFormFly,    /* hold the place in the formation */
    kSubJmpPar,
    kSubWaitTarg,   /* stop and fire at targetShip */
    kSubBoard,      /* draw alongside a ship */
    kSubVeerOff,    /* turn away after a pass */
    kSubAfterBurn,
    kSubChaseSwarm,
    kSubChaseAst,
    kSubKillAst,    /* stay beside it and fire */
    kSubScoop,
    kSubAttkStel,
    kSubEnterHG
};

/* ShipObj.escortOrder, playerEscortOrders[] */
enum {
    kOrderFormation,
    kOrderDefend,
    kOrderAttack,
    kOrderRegroup,
    kOrderHold
};

#define kEscortOrderKeys      4  /* kOrderRegroup is alt + a key */

/* shïp EscortType */
#define kEscortFighter        0
#define kEscortMediumShip     1
#define kEscortWarship        2
#define kEscortFreighter      3
#define kEscortTypes          4

/* ShipObj.formerEscort */
#define kFormerNone           (-1)
#define kFormerFighter        0
#define kFormerHired          1
#define kFormerCaptured       2

/* the index in penalties[] */
#define kCrimeSmuggling       0
#define kCrimeDisabling       1
#define kCrimeBoarding        2
#define kCrimeKilling         3
#define kCrimeShooting        4
#define kCrimes               5

#define kLegalLast            17
#define kRatingLast           10
#define kMaxPlayerKills       10000000
#define kShipyardPictBase     5000  /* + the sprite index: the ship's picture */
#define kShipTypeEscapePod    767   /* the last shïp */
#define kMediumShipMass       100   /* tons */
#define kLargeShipMass        200
#define kSpawnReserve         8     /* ship slots a spawner leaves free */
#define kScanRangeStep        600   /* ShipObj.aggression units -> pixels */

#define kFullCloak            32.0f
#define kFullGlow             32.0f
#define kThrustGlow           24  /* engineGlow */
#define kHalfArmorFraction    0.5
#define kDisableArmorFraction 0.3333
#define kTenthArmorFraction   0.1
#define kArmorPoint           1.0
#define kDisableArmorPercent  33.333
#define kTenthArmorPercent    10.0
#define kVelocityScale        100.0

/* jumps and fuel */
#define kHyperFuelUnit        100.0  /* one jump */
#define kHyperFuelUnitF       100.0f
#define kJumpFuel             100
#define kFuelPerAmmoUnit      0.1

/* a ship that jumps in comes from where it can brake to a stop */
#define kJumpInSpeed          50.0f
#define kJumpInBrake          1.165
#define kJumpInDistance       1000.0f
#define kJumpingIn            (-999.0f)  /* ShipObj.jumpTimer */
#define kJumpingInLimit       (-900.0f)

/* shots, explosions and particles */
/* ShotObj.guidanceState */
#define kShotStateNormal      0
#define kShotStateRock        1    /* chasing an asteroid */
#define kShotStateHeld        998  /* no guidance */
#define kShotStateWobble      999
#define kShotSpentLife        -1.0f
#define kShotDeadLife         -2.0f

/* how much longer the shots of others live */
#define kAIShotLifeScale      1.0

#define kAnimDone             32000
#define kBigBoomBase          1000  /* + a type: with more explosions round it */
#define kParticleLifeScale    1.25
#define kParticleSpread       20

/* stellars, and the grids of the galaxy and the shops */
/* dockPermission: 0 asked for, then a count of frames */
#define kDockInRange          749
#define kDockGranted          750
#define kDockExpires          2048

#define kAvailStelSentinel    -32000  /* availStel: nowhere */

/* spöb DefCount from here on: 10 * (100, or 1000 + ships) + the ships at a time */
#define kDefWaveEncoded       1000
#define kDefWaveEncodedMany   10000
#define kDefWaveModulus       10

#define kPortPriceScale       0.01

#define kInfluenceGridSize    256
#define kInfluenceLayers      4
#define kNebulaPicFrames      7

#define kGridStepHigh         54
#define kGridStepWide         83
#define kGridCellHigh         55  /* a square with its frame: kGridStepHigh + 1 */
#define kGridCellWide         84  /* the same */
#define kGridCells            20
#define kGridCols             4
#define kGridItem             5

/* cargo */
#define kCargoFood            0
#define kCargoIndustrial      1
#define kCargoMedical         2
#define kCargoLuxury          3
#define kCargoMetal           4
#define kCargoEquipment       5
#define kCargoTypes           6
#define kLastCommodity        5
#define kJunkBase             1000  /* + a jünk: a cargo type */

/* missions */
#define kMissionLists         2
#define kComputerMissions     0  /* dockedPortMissions[] */
#define kOutsideMissions      1

/* mïsn AvailLoc; 0 is the mission computer */
#define kBarVenue             1
#define kShipVenue            2
#define kPortVenue            3
#define kTradeVenue           4
#define kShipyardVenue        5
#define kOutfitVenue          6

/* frames until a mission's auxiliary ships */
#define RollAuxShipDelay()    (Rand(70) + 70)

#define kShipDelayNever       0x7fff  /* a mission's shipDelay */
#define kNoTimeLimit          -32000  /* a mission's timeLeft */
#define kSystemWithPlayer     (-6)    /* a mission's shipSyst */

/* messages, voices, strings, hints */
#define kCommFrames           240
#define kCommFramesNotice     250
#define kCommFramesLong       360
#define kCommFramesHail       400
#define kCommFramesBuoy       480
#define kCommFramesNewbie     512

#define kCommTextSize         12
#define kVoiceMessages        3
#define kVoiceAcknowledge     0
#define kVoiceTargeting       1
#define kVoiceVictory         2

#define kVoiceSets            8
#define kVoiceSetStride       100
#define kVoiceMsgStride       10
#define kVoiceOddOnly         1000  /* + a set: gövt VoiceType */
#define kVoiceEvenOnly        2000

#define kFirstVoiceID         1000
#define kFilenameStrList      130
#define kHelpCount            20
#define kFuelStrings          8
#define kShieldStrings        6
#define kArmorStrings         3
#define kNewbieStrings        10
#define kAdviceRange          2048

/* newbieFlag */
#define kNewbieNotWelcomed    (-3)
#define kNewbieWelcomed       (-2)
#define kNewbieTakenOff       (-1)
#define kNewbieToldToJump     0
#define kNewbieToldRange      1
#define kNewbieToldAll        2
#define kNewbieHintsOff       0x7fff

/* sounds */

#define kShotSounds           256

#define kBeepSounds           5
#define kBeepSelect           0  /* beepSnd[] */
#define kBeepAttention        1
#define kBeepShort            2
#define kBeepDenied           3
#define kBeepMessage          4

#define kMainScreenSounds     4
#define kButtonDownSnd        0  /* mainScreenSnd[] */
#define kButtonUpSnd          1
#define kSlideStartSnd        2
#define kSlideEndSnd          3

/* the status bar */
#define kStatusBarWidth       194
#define kRadarStaticFrames    10
#define kBracketInset         16

#define kRadarRect            0  /* statusOffRect[] */
#define kShieldRect           1
#define kArmorRect            2
#define kFuelRect             3
#define kNavRect              4
#define kWeapRect             5
#define kTargRect             6
#define kCargoRect            7

/* the main screen and the dialogs */
#define kMainButtons          6
#define kMainSlides           3
#define kIntroSlides          4
#define kPortButtons          7
#define kBackdropPicts        3
#define kBackdropTop          0
#define kBackdropMiddle       1
#define kBackdropBottom       2

#define kHiliteFull           32

#define kItemAccept           1
#define kMapPictItem          3
#define kScrollToEnd          9999

/* the preferences and the pilot file */
#define kPrefsKeys            36
#define kBindingCount         34

#define kPilotCryptKey        0xb36a210fUL
#define ROTL(x, n)            (((unsigned char)(x) >> (8 - (n))) | ((x) << (n)))

#define kPilotOK              0
#define kPilotBetaFile        (-45)
#define kPilotHasJunk         (-46)
#define kPilotUnreadable      (-43)
#define kPilotWrongVersion    (-42)

#endif
