/* the preferences in NSUserDefaults, and the Cocoa calls of the Carbon engine */
#include "player.h"
#include "evprefsdialog.h"
#include "game.h"

static EVPrefsDialogController *dialog;

// i386 0x000cd3f8 ppc 0x000d9140
void InitCocoa(void)
{
    NSApplicationLoad();
}

// i386 0x000cd401 ppc 0x000d9144
void RunPrefsDialog(void)
{
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];

    if (dialog == nil)
        dialog = [[EVPrefsDialogController alloc] initWithWindowNibName:@"Keys"];
    [dialog performSelector:@selector(bump:) withObject:nil afterDelay:1.0
                    inModes:[NSArray arrayWithObjects:NSModalPanelRunLoopMode, NSDefaultRunLoopMode, nil]];
    [NSApp runModalForWindow:[dialog window]];
    [dialog release];
    dialog = nil;
    [pool release];
}

// i386 0x000cd54b ppc 0x000d9294
BOOL checkForUpdates(void)
{
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
    BOOL check = YES;
    /* BUG: the default is registered as SUCheckOnStartup */
    id value = [[[NSUserDefaultsController sharedUserDefaultsController] defaults] objectForKey:@"SUCheckAtStartup"];

    if (value)
        check = [value boolValue];
    [pool release];
    return check;
}

void loadKeys(void);

// i386 0x000ce758 ppc 0x000da0bc
void LoadPrefs(Boolean loadMajor)
{
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
    NSDictionary *initial = [NSDictionary dictionaryWithObjectsAndKeys:
        [NSNumber numberWithBool:YES], @"ShipAnimations",
        [NSNumber numberWithBool:YES], @"EngineGlows",
        [NSNumber numberWithBool:YES], @"RunningLights",
        [NSNumber numberWithBool:YES], @"WeaponEffects",
        [NSNumber numberWithBool:NO], @"SmokeTrails",
        [NSNumber numberWithBool:YES], @"ParallaxStarfield",
        [NSNumber numberWithBool:YES], @"IntroMusic",
        [NSNumber numberWithBool:NO], @"RunInAWindow",
        [NSNumber numberWithBool:NO], @"QuickTimeMovies",
        [NSNumber numberWithBool:YES], @"AmbientSounds",
        [NSNumber numberWithBool:NO], @"HyperspaceEffects",
        [NSNumber numberWithBool:YES], @"SUAutomaticVersionCheckEnabled",
        [NSNumber numberWithBool:YES], @"SUCheckOnStartup",
        [NSNumber numberWithBool:NO], @"SteakKnives",
        [NSNumber numberWithBool:YES], @"ShowMapBorders",
        [NSNumber numberWithBool:NO], @"VoicesOn",
        [NSNumber numberWithBool:NO], @"Clipping",
        [NSNumber numberWithInt:4], @"Volume",
        nil];
    NSUserDefaults *defaults;
    id value;
    double speed;

    [[NSUserDefaultsController sharedUserDefaultsController] setInitialValues:initial];
    [[NSUserDefaultsController sharedUserDefaultsController] setAppliesImmediately:NO];
    defaults = [[NSUserDefaultsController sharedUserDefaultsController] defaults];

    value = [defaults objectForKey:@"IntroMusic"];
    settings.introMusic = value ? [value boolValue] : YES;
    value = [defaults objectForKey:@"VoicesOn"];
    settings.voicesOn = value ? [value boolValue] : NO;
    value = [defaults objectForKey:@"Clipping"];
    settings.clipping = value ? [value boolValue] : NO;
    value = [defaults objectForKey:@"QuickTimeMovies"];
    /* BUG: the setting is saved negated but read as saved, so after a restart it does the opposite of its
       check box */
    settings.noMovies = value ? [value boolValue] : NO;
    value = [defaults objectForKey:@"SmokeTrails"];
    settings.noSmokeTrails = value ? [value boolValue] : NO; /* BUG: as noMovies */
    value = [defaults objectForKey:@"ParallaxStarfield"];
    settings.parallaxStars = value ? [value boolValue] : YES;
    settings.yieldEvents = 0;
    value = [defaults objectForKey:@"AmbientSounds"];
    settings.ambientSounds = value ? [value boolValue] : YES;
    value = [defaults objectForKey:@"ShowMapBorders"];
    settings.showMapBorders = value ? [value boolValue] : YES;
    value = [defaults objectForKey:@"HyperspaceEffects"];
    settings.noHyperGamma = value ? [value boolValue] : NO; /* BUG: as noMovies */
    value = [defaults objectForKey:@"SUAutomaticVersionCheckEnabled"];
    settings.noVersionCheck = value ? [value boolValue] : YES; /* BUG: the negation is missing */
    if (loadMajor) {
        value = [defaults objectForKey:@"RunInAWindow"];
        settings.windowed = value ? [value boolValue] : NO;
        value = [defaults objectForKey:@"ShipAnimations"];
        settings.shipAnimations = value ? [value boolValue] : YES;
        value = [defaults objectForKey:@"EngineGlows"];
        settings.engineGlows = value ? [value boolValue] : YES;
        value = [defaults objectForKey:@"WeaponEffects"];
        settings.weaponEffects = value ? [value boolValue] : YES;
        value = [defaults objectForKey:@"RunningLights"];
        settings.runningLights = value ? [value boolValue] : YES;
    }
    value = [defaults objectForKey:@"Volume"];
    settings.volume = value ? [value intValue] : 4;
    value = [defaults objectForKey:@"UserSpeed"];
    speed = 1.0;
    if (value)
        speed = [value floatValue];
    userSpeedSetting = speed * 0.01;
    loadKeys();
    [defaults synchronize];
    [pool release];
}

// i386 0x000cd5f8 ppc 0x000d9340
void loadKeys(void)
{
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
    NSUserDefaults *defaults = [[NSUserDefaultsController sharedUserDefaultsController] defaults];
    id value;

#define LOADKEY(name, field, dflt) \
    value = [[defaults objectForKey:[NSString stringWithFormat:@"ShortcutRecorder %@", \
                                     @name]] valueForKey:@"keyCode"]; \
    keyPrefs.field = value ? [value intValue] : dflt;

    LOADKEY("accelKey", accelerate, kUpArrowKeyCode)
    LOADKEY("reverseKey", reverse, kDownArrowKeyCode)
    LOADKEY("rightTurn", turnRight, kRightArrowKeyCode)
    LOADKEY("leftTurn", turnLeft, kLeftArrowKeyCode)
    LOADKEY("afterburner", afterburner, kZKeyCode)
    LOADKEY("autopilot", faceTarget, kAKeyCode)
    LOADKEY("hyperMode", hyperspace, kHKeyCode)
    LOADKEY("hyperSel", nextSystem, kBackslashKeyCode)
    LOADKEY("jumpKey", jump, kJKeyCode)
    LOADKEY("navOff", clearTarget, kTildeKeyCode)
    LOADKEY("hailKey", hail, kYKeyCode)
    LOADKEY("landReq", land, kLKeyCode)
    LOADKEY("fireKey0", firePrimary, kSpaceKeyCode)
    LOADKEY("fireKey1", fireSecondary, kControlKeyCode)
    LOADKEY("weapSelect", selectSecondary, kWKeyCode)
    LOADKEY("weapSafe", deselectSecondary, kSKeyCode)
    LOADKEY("targSel", targetNext, kTabKeyCode)
    LOADKEY("closeTarg", targetNearest, kRKeyCode)
    LOADKEY("escortMenuKey", escortMenu, kEKeyCode)
    LOADKEY("escortCmdKey0", escortOrder[0], kFKeyCode)
    LOADKEY("escortCmdKey1", escortOrder[1], kDKeyCode)
    LOADKEY("escortCmdKey2", escortOrder[2], kVKeyCode)
    LOADKEY("escortCmdKey3", escortOrder[3], kCKeyCode)
    LOADKEY("pauseKey", pause, kEscapeKeyCode)
    LOADKEY("ackComm", dismiss, kReturnKeyCode)
    LOADKEY("boardKey", board, kBKeyCode)
    LOADKEY("dumpCargo", jettison, kKKeyCode)
    LOADKEY("ejectKey", eject, kXKeyCode)
    LOADKEY("destructKey", selfDestruct, kMinusKeyCode)
    LOADKEY("cloakKey", cloak, kUKeyCode)
    LOADKEY("mapKey", map, kMKeyCode)
    LOADKEY("playerInfoKey", playerInfo, kPKeyCode)
    LOADKEY("missionInfoKey", missions, kIKeyCode)
    LOADKEY("framerateKey", toggleFPS, kF12KeyCode)
    keyPrefs.navPreset[0] = kF1KeyCode;
    keyPrefs.navPreset[1] = kF2KeyCode;
    keyPrefs.navPreset[2] = kF3KeyCode;
    keyPrefs.navPreset[3] = kF4KeyCode;
    keyPrefs.cheatSpawn = kHelpKeyCode;
    keyPrefs.cheatKill = kForwardDeleteKeyCode;
    keyPrefs.cheatRevive = kHomeKeyCode;
    keyPrefs.cheatArmor = kPageUpKeyCode;
    keyPrefs.cheatDamage = kPageDownKeyCode;
    keyPrefs.cheatAmmo = kPadAsteriskKeyCode;
    keyPrefs.cheatCredits = k4KeyCode;
    keyPrefs.cheatSpare = kEndKeyCode;
    keyPrefs.cheatShipNext = kPadPlusKeyCode;
    keyPrefs.cheatShipPrev = kPadMinusKeyCode;
    /* BUG: overwrites the key just read with minus, so a self-destruct key of your own is lost at every
       start */
    keyPrefs.selfDestruct = kMinusKeyCode;
    keyPrefs.quickKey[0] = k1KeyCode;
    keyPrefs.quickKey[1] = k2KeyCode;
    keyPrefs.quickKey[2] = k3KeyCode;
    keyPrefs.quickKey[3] = k4KeyCode;
    keyPrefs.quickKey[4] = k5KeyCode;
    [pool release];
}

// i386 0x000cf01b ppc 0x000da858
void SteakKnivesAndSuch(void)
{
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
    id value = [[[NSUserDefaultsController sharedUserDefaultsController] defaults] objectForKey:@"SteakKnives"];

    if (value && [value boolValue])
        [[NSAlert alertWithMessageText:@"Steak Knives, 3D, Multiplayer, OMGWTFBBQ!?!?" defaultButton:@"OK"
                       alternateButton:nil otherButton:nil
             informativeTextWithFormat:@"Please email pr@ambrosiasw.com for further information about EV4, EV for iPhone "
                                       @"and the entire EV Series for Nintendo Wii and the Xbox Live Arcade"] runModal];
    [pool release];
}

// i386 0x000cf110 ppc 0x000da940
void SaveMapBordersState(void)
{
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
    NSUserDefaults *defaults = [[NSUserDefaultsController sharedUserDefaultsController] defaults];

    [defaults setObject:[NSNumber numberWithBool:settings.showMapBorders] forKey:@"ShowMapBorders"];
    [[NSUserDefaultsController sharedUserDefaultsController] save:nil];
    [pool release];
}

// i386 0x000cf1f4 ppc 0x000daa20
NSString *relative2absolute(NSString *path)
{
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
    NSString *absolute = [[path stringByExpandingTildeInPath] retain];

    [pool release];
    return absolute;
}
