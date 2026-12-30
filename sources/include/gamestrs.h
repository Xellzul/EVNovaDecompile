/* the indexes into STR# 2002 (kGameStrList) and STR# 30000. The numbers are 1.0.10's; the lists were
   shorter in 1.0.0 and 1.0.1 */
#ifndef GAMESTRS_H
#define GAMESTRS_H

#include "int32.h"

/* an index above a string that a later version added */
#if NOVA_VER <= 10000
#define PastUnregistered(n)     ((n) - 1)
#define PastFighterCaptured(n)  ((n) - 1)
#define PastJettisonQuestion(n) ((n) - 2)
#define PastWaiting(n)          ((n) - 3)
#elif NOVA_VER <= 10001
#define PastUnregistered(n)     (n)
#define PastFighterCaptured(n)  ((n) - 1)
#define PastJettisonQuestion(n) ((n) - 1)
#define PastWaiting(n)          ((n) - 2)
#else
#define PastUnregistered(n)     (n)
#define PastFighterCaptured(n)  (n)
#define PastJettisonQuestion(n) (n)
#define PastWaiting(n)          (n)
#endif

#define kStrTon                    1
#define kStrTons                   2
#define kStrFuelFirst              3       /* fuelString[] */
#define kStrShieldFirst            11      /* shieldString[] */
#define kStrArmorFirst             16      /* armorString[] */
#define kStrFree                   19
#define kStrSpecial                20
#define kStrMultiple               21
#define kStrWelcomeDockAt          22      /* the first launch: 7 lines */
#define kStrWelcomeLandOn          23
#define kStrLookAroundHit          24
#define kStrToRequestLanding       25
#define kStrNowHyperspaceHit       26
#define kStrToAccessMap            27
#define kStrToBeginJump            28
#define kStrSelectDestination      29
#define kStrBeyondSafeRange        30
#define kStrNothingToFindHere      31
/* indexes of the tables that LoadStrings cuts out of the list */
#define kFuelTransferComplete      0       /* fuelString[] */
#define kFuelReactorsFilled        1
#define kFuelAllTaken              2
#define kFuelCannotStore           3
#define kFuelEnergyLabel           4
#define kFuelEnergyStatus          5
#define kFuelManeuvering           6       /* "maneuvering energy" */
#define kFuelTooLowToJump          7
#define kShieldsLabel              0       /* shieldString[] */
#define kShieldStatusLabel         1
#define kShieldPercentLabel        2
#define kShieldsNone               3
#define kShieldsDown               4
#define kArmorLabel                0       /* armorString[] */
#define kArmorStatusLabel          1
#define kNewbieWelcomeDockAt       0       /* newbieString[] */
#define kNewbieWelcomeLandOn       1
#define kNewbieLookAround          2
#define kNewbieRequestLanding      3
#define kNewbieNowHyperspace       4
#define kNewbieAccessMap           5
#define kNewbieBeginJump           6
#define kNewbieSelectDestination   7
#define kNewbieBeyondSafeRange     8
#define kNewbieNothingHere         9
#define kStrCredit                 32
#define kStrCredits                33
#define kStrCr                     34
#define kStrShipDisabledInJump     35
#define kStrHeldByTractorBeam      36
#define kStrPropulsionRepaired     37
#define kStrBombExploded           38
#define kStrYour                   39
#define kStrHasExploded            40
#define kStrHaveExploded           41
#define kStrTooCloseToJump         42
#define kStrEnteringThe            43
#define kStrJumpingIntoThe         44
#define kStrArrivingInThe          45
#define kStrExitingHypergate       46
#define kStrThroughWormhole        47
#define kStrSystemOn               48
#define kStrNoStellars             49
#define kStrHypergateCancelled     50
#define kStrNoEscorts              51
#define kStrEscapingIn             52
#define kStrNoResponse             53
#define kStrUnableToHail           54
#define kStrLaunchingFrom          55
#define kStrBlastingOffFrom        56
#define kStrTakingOffFrom          57
#define kStrLeaving                58
#define kStrDeparting              59
#define kStrOn                     60
#define kStrNotEnough              61
#define kStrToPayHypergateFee      62
#define kStrToPayDockingFee        63
#define kStrToPayLandingFee        64
#define kStrTooFarForHypergate     65
#define kStrTooFarForWormhole      66
#define kStrTooFarToDock           67
#define kStrTooFarToLand           68
#define kStrTooFastForHypergate    69
#define kStrTooFastForWormhole     70
#define kStrTooFastToDock          71
#define kStrTooFastToLand          72
#define kStrDisengageCloak         73
#define kStrHypergateEnergized     74
#define kStrHypergateOnline        75
#define kStrDockmasterReadsYou     76
#define kStrDockingReceived        77
#define kStrTrafficReadsYou        78
#define kStrLandingReceived        79
#define kStrBeginApproach          80
#define kStrHypergateDenied        81
#define kStrDockingDenied          82
#define kStrLandingDenied          83
#define kStrShipIsUnableTo         84
#define kStrEnterOfflineHypergate  85
#define kStrEnterThisWormhole      86
#define kStrDockAt                 87
#define kStrLandOn                 88
#define kStrStationUnstable        89
#define kStrPlanetHostile          90
#define kStrClearedForHypergate    91      /* 3 wordings each: before the ship's name, after it, alone */
#define kStrClearedToDock          94
#define kStrClearedToLand          97
#define kStrFinalApproach          100
#define kStrWelcomeTo              101
#define kStrHypergateFeeIs         102
#define kStrDockingFeeIs           103
#define kStrLandingFeeIs           104
#define kStrFeeEnd                 105
#define kStrYouRetrieved           106
#define kStrThe                    107
#define kStrFromThisShip           108
#define kStrSelectPlunder          109
#define kStrCargoColon             110
#define kStrAmmoColon              111
#define kStrCaptureOdds            112
#define kStrPlunderSelfDestruct    113
#define kStrNoRoomForPlunder       114
#define kStrYouSalvaged            115
#define kStrYouStoleAllThe         116
#define kStrNoRoomForAmmo          117
#define kStrEscortOrOwnShip        118
#define kStrRenameCapturedShip     119
#define kStrNameYourNew            120
#define kStrChristenYourNew        121
#define kStrDecidedNotToCapture    122
#define kStrShipJoinedEscorts      123
#define kStrMaximumEscorts         124
#define kStrCaptureFailed          125
#define kStrShipBoarded            126
#define kStrEscortRepaired         127
#define kStrFighterRepaired        128
#define kStrFighterCaptured        129                        /* since 1.0.2 */
#define kStrCannotBoard            PastFighterCaptured(130)
#define kStrNotCloseEnough         PastFighterCaptured(131)
#define kStrTooFastToBoard         PastFighterCaptured(132)
#define kStrEscortCommands         PastFighterCaptured(133)
#define kStrNewEscortOrders        PastFighterCaptured(134)
#define kStrOrderFighters          PastFighterCaptured(135) /* the escort menu's five groups, in a message */
#define kStrOrderMediumShips       PastFighterCaptured(136)
#define kStrOrderWarships          PastFighterCaptured(137)
#define kStrOrderFreighters        PastFighterCaptured(138)
#define kStrOrderAllShips          PastFighterCaptured(139)
#define kStrMenuFighters           PastFighterCaptured(140)   /* the same five, in the menu */
#define kStrMenuMediumShips        PastFighterCaptured(141)
#define kStrMenuWarships           PastFighterCaptured(142)
#define kStrMenuFreighters         PastFighterCaptured(143)
#define kStrMenuAllShips           PastFighterCaptured(144)
#define kStrMenuDefend             PastFighterCaptured(145)
#define kStrMenuAttack             PastFighterCaptured(146)
#define kStrMenuHoldPosition       PastFighterCaptured(147)
#define kStrMenuReturnToHangar     PastFighterCaptured(148)
#define kStrMenuFormation          PastFighterCaptured(149)
#define kStrWillReturnToHangar     PastFighterCaptured(150)
#define kStrWillReturnToFormation  PastFighterCaptured(151)
#define kStrWillHold               PastFighterCaptured(152)
#define kStrWillDefend             PastFighterCaptured(153)
#define kStrWillAttack             PastFighterCaptured(154)
#define kStrReturningToHangar      PastFighterCaptured(155)
#define kStrReturningToFormation   PastFighterCaptured(156)
#define kStrHoldingPosition        PastFighterCaptured(157)
#define kStrDefending              PastFighterCaptured(158)
#define kStrAttackingTarget        PastFighterCaptured(159)
#define kStrWaitForMeFirst         PastFighterCaptured(160)   /* 2 lines, one fighter left behind */
#define kStrWaitForUsFirst         PastFighterCaptured(162)   /* 2 lines, several */
#define kStrFighterAbandoned       PastFighterCaptured(164)
#define kStrFightersAbandoned      PastFighterCaptured(165)
#define kStrHiredEscort            PastFighterCaptured(166)
#define kStrCapturedEscort         PastFighterCaptured(167)
#define kStrEscort                 PastFighterCaptured(168)
#define kStrFighter                PastFighterCaptured(169)
#define kStrUninhabited            PastFighterCaptured(170)
#define kStrOwned                  PastFighterCaptured(171)
#define kStrDominated              PastFighterCaptured(172)
#define kStrForbidden              PastFighterCaptured(173)
#define kStrHostile                PastFighterCaptured(174)
#define kStrGreetings              PastFighterCaptured(175)
#define kStrIsAGoodPlaceTo         PastFighterCaptured(176)
#define kStrBuy                    PastFighterCaptured(177)
#define kStrSell                   PastFighterCaptured(178)
#define kStrLastTimeIWas           PastFighterCaptured(179)
#define kStrAt                     PastFighterCaptured(180)
#define kStrThePriceOf             PastFighterCaptured(181)
#define kStrWasVeryFirst           PastFighterCaptured(182)   /* "was very", "was really", "was pretty" */
#define kStrPriceLow               PastFighterCaptured(185)
#define kStrPriceHigh              PastFighterCaptured(186)
#define kStrPayMe                  PastFighterCaptured(187)
#define kStrPayUs                  PastFighterCaptured(188)
#define kStrIllPayYou              PastFighterCaptured(189)
#define kStrTopNews                PastFighterCaptured(190)
#define kStrNoNews                 PastFighterCaptured(191)
#define kStrHas                    PastFighterCaptured(192)
#define kStrRaised                 PastFighterCaptured(193)
#define kStrLowered                PastFighterCaptured(194)
#define kStrClass                  PastFighterCaptured(195)
#define kStrStatus                 PastFighterCaptured(196)
#define kStrCommodity              PastFighterCaptured(197)
#define kStrInFleet                PastFighterCaptured(198)
#define kStrInHold                 PastFighterCaptured(199)
#define kStrPrice                  PastFighterCaptured(200)
#define kStrLow                    PastFighterCaptured(201)
#define kStrMed                    PastFighterCaptured(202)
#define kStrHigh                   PastFighterCaptured(203)
#define kStrHigher                 PastFighterCaptured(204)
#define kStrLower                  PastFighterCaptured(205)
#define kStrNoItemsForSale         PastFighterCaptured(206)
#define kStrItemMassNeeded         PastFighterCaptured(207)
#define kStrYouNeedToSell          PastFighterCaptured(208)
#define kStrUnit                   PastFighterCaptured(209)
#define kStrUnits                  PastFighterCaptured(210)
#define kStrOfAmmunition           PastFighterCaptured(211)
#define kStrBeforeYouCanSell       PastFighterCaptured(212)
#define kStrNoPicture              PastFighterCaptured(213)
#define kStrAvailable              PastFighterCaptured(214)
#define kStrItemPrice              PastFighterCaptured(215)
#define kStrItemMass               PastFighterCaptured(216)
#define kStrYouHave                PastFighterCaptured(217)
#define kStrAvailableCount         PastFighterCaptured(218)
#define kStrCannotHaveMore         PastFighterCaptured(219)
#define kStrCannotHaveAny          PastFighterCaptured(220)
#define kStrCannotHoldMore         PastFighterCaptured(221)
#define kStrCannotHoldAny          PastFighterCaptured(222)
#define kStrNoShipsForSale         PastFighterCaptured(223)
#define kStrNoShipsForHire         PastFighterCaptured(224)
#define kStrShipPrice              PastFighterCaptured(225)
#define kStrTradeIn                PastFighterCaptured(226)
#define kStrFinalPrice             PastFighterCaptured(227)
#define kStrHiringPrice            PastFighterCaptured(228)
#define kStrSpeed                  PastFighterCaptured(229)
#define kStrAccel                  PastFighterCaptured(230)
#define kStrTurn                   PastFighterCaptured(231)
#define kStrGuns                   PastFighterCaptured(232)
#define kStrTurrets                PastFighterCaptured(233)
#define kStrSpace                  PastFighterCaptured(234)
#define kStrLength                 PastFighterCaptured(235)
#define kStrMass                   PastFighterCaptured(236)
#define kStrCrew                   PastFighterCaptured(237)
#define kStrMaximumOf              PastFighterCaptured(238)
#define kStrJump                   PastFighterCaptured(239)
#define kStrJumps                  PastFighterCaptured(240)
#define kStrStandardWeapons        PastFighterCaptured(241)
#define kStrNoStandardWeapons      PastFighterCaptured(242)
#define kStrAmmo                   PastFighterCaptured(243)
#define kStrMeters                 PastFighterCaptured(244)
#define kStrExcellent              PastFighterCaptured(245)
#define kStrVeryGood               PastFighterCaptured(246)
#define kStrGood                   PastFighterCaptured(247)
#define kStrAverage                PastFighterCaptured(248)
#define kStrPoor                   PastFighterCaptured(249)
#define kStrTerrible               PastFighterCaptured(250)
#define kStrPilotName              PastFighterCaptured(251)
#define kStrCurrentDate            PastFighterCaptured(252)
#define kStrSystem                 PastFighterCaptured(253)
#define kStrCombatRating           PastFighterCaptured(254)
#define kStrShipName               PastFighterCaptured(255)
#define kStrShipClass              PastFighterCaptured(256)
#define kStrTurnRate               PastFighterCaptured(257)
#define kStrDegreesPerSec          PastFighterCaptured(258)
#define kStrAccelRate              PastFighterCaptured(259)
#define kStrMaxSpeed               PastFighterCaptured(260)
#define kStrFailed                 PastFighterCaptured(261)
#define kStrPlus                   PastFighterCaptured(262)
#define kStrOnly                   PastFighterCaptured(263)
#define kStrExpenses               PastFighterCaptured(264)
#define kStrIncome                 PastFighterCaptured(265)
#define kStrNet                    PastFighterCaptured(266)
#define kStrPerDay                 PastFighterCaptured(267)
#define kStrNoCargoInFleet         PastFighterCaptured(268)
#define kStrNoCargoInShip          PastFighterCaptured(269)
#define kStrNoExtras               PastFighterCaptured(270)
#define kStrNoRanks                PastFighterCaptured(271)
#define kStrCurrentExtras          PastFighterCaptured(272)
#define kStrTradeInValue           PastFighterCaptured(273)
#define kStrRanksAndHonors         PastFighterCaptured(274)
#define kStrCreatingPilot          PastFighterCaptured(275)
#define kStrNoPilotLoaded          PastFighterCaptured(276)
#define kStrHasBeenKilled          PastFighterCaptured(277)
#define kStrLegalStatusIn          PastFighterCaptured(278)
#define kStrCurrentSystemEnd       PastFighterCaptured(279)
#define kStrPreferences            PastFighterCaptured(280)
#define kStrUnknown                PastFighterCaptured(281)
#define kStrCalculatingFPS         PastFighterCaptured(282)
#define kStrFps                    PastFighterCaptured(283)
#define kStrMissionFailed          PastFighterCaptured(284)
#define kStrTimeLimitExceeded      PastFighterCaptured(285)
#define kStrShipScanned            PastFighterCaptured(286)
#define kStrShipDisabled           PastFighterCaptured(287)
#define kStrShipDestroyed          PastFighterCaptured(288)
#define kStrCargoJettisoned        PastFighterCaptured(289)
#define kStrOtherCargoJettisoned   PastFighterCaptured(290)
#define kStrJettisonQuestion       PastFighterCaptured(291)   /* since 1.0.1 */
#define kStrWillBeUpgraded         PastJettisonQuestion(292)
#define kStrUpgradeCost            PastJettisonQuestion(293)
#define kStrCannotBeUpgraded       PastJettisonQuestion(294)
#define kStrWillBeSold             PastJettisonQuestion(295)
#define kStrSellPrice              PastJettisonQuestion(296)
#define kStrPay                    PastJettisonQuestion(297)
#define kStrEscortWas              PastJettisonQuestion(298)
#define kStrEscortsWere            PastJettisonQuestion(299)
#define kStrSoldForProfit          PastJettisonQuestion(300)
#define kStrUpgradedAtCost         PastJettisonQuestion(301)
#define kStrEscortDefected         PastJettisonQuestion(302)
#define kStrEscortsDefected        PastJettisonQuestion(303)
#define kStrOldShipRetained        PastJettisonQuestion(304)
#define kStrOldShipNotRetained     PastJettisonQuestion(305)
#define kStrSensorsDetect          PastJettisonQuestion(306)
#define kStrReinforcementFleet     PastJettisonQuestion(307)
#define kStrSelectHypergate        PastJettisonQuestion(308)
#define kStrPorts                  PastJettisonQuestion(309)
#define kStrNotKnown               PastJettisonQuestion(310)  /* "<Unknown>" */
#define kStrNavHazards             PastJettisonQuestion(311)
#define kStrGravityShear           PastJettisonQuestion(312)
#define kStrAsteroidsSparse        PastJettisonQuestion(313)
#define kStrAsteroidsModerate      PastJettisonQuestion(314)
#define kStrAsteroidsDense         PastJettisonQuestion(315)
#define kStrAsteroidField          PastJettisonQuestion(316)
#define kStrInterferenceLight      PastJettisonQuestion(317)
#define kStrInterferenceModerate   PastJettisonQuestion(318)
#define kStrInterferenceHeavy      PastJettisonQuestion(319)
#define kStrInterference           PastJettisonQuestion(320)
#define kStrReduced                PastJettisonQuestion(321)
#define kStrSeverelyReduced        PastJettisonQuestion(322)
#define kStrGreatlyReduced         PastJettisonQuestion(323)
#define kStrVisibility             PastJettisonQuestion(324)
#define kStrGovernment             PastJettisonQuestion(325)
#define kStrLegalStatus            PastJettisonQuestion(326)
#define kStrGoodsTraded            PastJettisonQuestion(327)
#define kStrServices               PastJettisonQuestion(328)
#define kStrServiceFirst           PastJettisonQuestion(329)  /* trading, outfitting, shipyard */
#define kStrNoneAvailable          PastJettisonQuestion(332)
#define kStrIndependent            PastJettisonQuestion(333)
#define kStrUninhabitedSystem      PastJettisonQuestion(334)
#define kStrNone                   PastJettisonQuestion(335)  /* capital N */
#define kStrNoneLower              PastJettisonQuestion(336)  /* small n */
#define kStrCurrentSystem          PastJettisonQuestion(337)
#define kStrSelectedSystem         PastJettisonQuestion(338)
#define kStrDestinationSystem      PastJettisonQuestion(339)
#define kStrHypergateDest          PastJettisonQuestion(340)
#define kStrCaptain                PastJettisonQuestion(341)
#define kStrNavSystemOff           PastJettisonQuestion(342)
#define kStrStellarNavigation      PastJettisonQuestion(343)
#define kStrNoDestination          PastJettisonQuestion(344)
#define kStrHyperspace             PastJettisonQuestion(345)
#define kStrUnexploredSystem       PastJettisonQuestion(346)
#define kStrDisabled               PastJettisonQuestion(347)
#define kStrWaiting                PastJettisonQuestion(348)  /* since 1.0.2 */
#define kStrNoTarget               PastWaiting(349)
#define kStrNoSecondaryWeapon      PastWaiting(350)
#define kStrAlreadyOn              PastWaiting(351)
#define kStrTooManyMissions        PastWaiting(352)
#define kStrNoMissionsHere         PastWaiting(353)
#define kStrNoActiveMissions       PastWaiting(354)
#define kStrAcceptNoCargoSpace     PastWaiting(355)
#define kStrAcceptNoFreeSpace      PastWaiting(356)
#define kStrLoadNoCargoSpace       PastWaiting(357)
#define kStrLoadNoFreeSpace        PastWaiting(358)
#define kStrMissionsAvailable      PastWaiting(359)
#define kStrActiveMissions         PastWaiting(360)
#define kStrNotEnoughToBet         PastWaiting(361)
#define kStrCurrentCargo           PastWaiting(362)
#define kStrOtherCargo             PastWaiting(363)
#define kStrFreeCargoSpace         PastWaiting(364)
#define kStrInYourShip             PastWaiting(365)
#define kStrInYourFleet            PastWaiting(366)
#define kStrMissionCargo           PastWaiting(367)
#define kStrMiscGoods              PastWaiting(368)
#define kStrFreeInYourShip         PastWaiting(369)
#define kStrYourWinnings           PastWaiting(370)
#define kStrEnterQuantity          PastWaiting(371)
#define kStrAmountToBet            PastWaiting(372)
#define kStrCargo                  PastWaiting(373)
#define kStrStolen                 PastWaiting(374)
#define kStrYourPossessionOf       PastWaiting(375)
#define kStrAttemptToSmuggle       PastWaiting(376)
#define kStrIllegalCargo           PastWaiting(377)
#define kStrThroughThisSystem      PastWaiting(378)
#define kStrHasBeenDetected        PastWaiting(379)
#define kStrYouHaveBeenFined       PastWaiting(380)
#define kStrInspectionFirst        PastWaiting(381)           /* 3 lines of a ship about to scan */
#define kStrRepairsComplete        PastWaiting(384)
#define kStrSelfDestruct           PastWaiting(385)
#define kStrSequenceInitiated      PastWaiting(386)
#define kStrSequenceCancelled      PastWaiting(387)
#define kStrSeconds                PastWaiting(389)
#define kStrHaveANiceDay           PastWaiting(390)
#define kStrOf                     PastWaiting(391)
#define kStrAnd                    PastWaiting(392)
#define kStrA                      PastWaiting(393)
#define kStrAn                     PastWaiting(394)
#define kStrIn                     PastWaiting(395)
#define kStrNA                     PastWaiting(396)

#define kStrUnregistered           1
#define kHectorReminderFirst       PastUnregistered(2)   /* 3 lines */
#define kHectorAttackFirst         PastUnregistered(5)   /* 3 lines */
#define kHectorTauntBase           PastUnregistered(8)

#endif
