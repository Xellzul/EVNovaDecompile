/* the preferences in NSUserDefaults, and the Cocoa calls of the Carbon engine */
#import <Cocoa/Cocoa.h>
#include "macport.h"
#include "player.h"
#include "evprefsdialog.h"

static EVPrefsDialogController *dialog;

// MAC: _InitCocoa i386 0x000cd3f8 ppc 0x000d9140
void InitCocoa(void)
{
    NSApplicationLoad();
}

// MAC: _RunPrefsDialog i386 0x000cd401 ppc 0x000d9144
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

// MAC: _checkForUpdates i386 0x000cd54b ppc 0x000d9294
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

// MAC: _LoadPrefs i386 0x000ce758 ppc 0x000da0bc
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

// MAC: _loadKeys i386 0x000cd5f8 ppc 0x000d9340
void loadKeys(void)
{
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
    NSUserDefaults *defaults = [[NSUserDefaultsController sharedUserDefaultsController] defaults];
    id value;

#define LOADKEY(name, field, dflt) \
    value = [[defaults objectForKey:[NSString stringWithFormat:@"ShortcutRecorder %@", \
                                     @name]] valueForKey:@"keyCode"]; \
    keyPrefs.field = value ? [value intValue] : dflt;

    LOADKEY("accelKey", accelerate, SC_UPARROW)
    LOADKEY("reverseKey", reverse, SC_DOWNARROW)
    LOADKEY("rightTurn", turnRight, SC_RIGHTARROW)
    LOADKEY("leftTurn", turnLeft, SC_LEFTARROW)
    LOADKEY("afterburner", afterburner, SC_Z)
    LOADKEY("autopilot", faceTarget, SC_A)
    LOADKEY("hyperMode", hyperspace, SC_H)
    LOADKEY("hyperSel", nextSystem, SC_BACKSLASH)
    LOADKEY("jumpKey", jump, SC_J)
    LOADKEY("navOff", clearTarget, SC_TILDE)
    LOADKEY("hailKey", hail, SC_Y)
    LOADKEY("landReq", land, SC_L)
    LOADKEY("fireKey0", firePrimary, SC_SPACE)
    LOADKEY("fireKey1", fireSecondary, SC_LEFTCONTROL)
    LOADKEY("weapSelect", selectSecondary, SC_W)
    LOADKEY("weapSafe", deselectSecondary, SC_S)
    LOADKEY("targSel", targetNext, SC_TAB)
    LOADKEY("closeTarg", targetNearest, SC_R)
    LOADKEY("escortMenuKey", escortMenu, SC_E)
    LOADKEY("escortCmdKey0", escortOrder[0], SC_F)
    LOADKEY("escortCmdKey1", escortOrder[1], SC_D)
    LOADKEY("escortCmdKey2", escortOrder[2], SC_V)
    LOADKEY("escortCmdKey3", escortOrder[3], SC_C)
    LOADKEY("pauseKey", pause, SC_ESCAPE)
    LOADKEY("ackComm", dismiss, SC_RETURN)
    LOADKEY("boardKey", board, SC_B)
    LOADKEY("dumpCargo", jettison, SC_K)
    LOADKEY("ejectKey", eject, SC_X)
    LOADKEY("destructKey", selfDestruct, SC_MINUS)
    LOADKEY("cloakKey", cloak, SC_U)
    LOADKEY("mapKey", map, SC_M)
    LOADKEY("playerInfoKey", playerInfo, SC_P)
    LOADKEY("missionInfoKey", missions, SC_I)
    LOADKEY("framerateKey", toggleFPS, SC_F12)
    keyPrefs.navPreset[0] = SC_F1;
    keyPrefs.navPreset[1] = SC_F2;
    keyPrefs.navPreset[2] = SC_F3;
    keyPrefs.navPreset[3] = SC_F4;
    keyPrefs.cheatSpawn = SC_INSERT;
    keyPrefs.cheatKill = SC_DELETE;
    keyPrefs.cheatRevive = SC_HOME;
    keyPrefs.cheatArmor = SC_PAGEUP;
    keyPrefs.cheatDamage = SC_PAGEDOWN;
    keyPrefs.cheatAmmo = SC_KEYPADASTERISK;
    keyPrefs.cheatCredits = SC_4;
    keyPrefs.cheatSpare = SC_END;
    keyPrefs.cheatShipNext = SC_KEYPADPLUS;
    keyPrefs.cheatShipPrev = SC_KEYPADMINUS;
    /* BUG: overwrites the key just read with minus, so a self-destruct key of your own is lost at every
       start */
    keyPrefs.selfDestruct = SC_MINUS;
    keyPrefs.quickKey[0] = SC_1;
    keyPrefs.quickKey[1] = SC_2;
    keyPrefs.quickKey[2] = SC_3;
    keyPrefs.quickKey[3] = SC_4;
    keyPrefs.quickKey[4] = SC_5;
    [pool release];
}

// MAC: _SteakKnivesAndSuch i386 0x000cf01b ppc 0x000da858
void SteakKnivesAndSuch(void)
{
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
    id value = [[[NSUserDefaultsController sharedUserDefaultsController] defaults] objectForKey:@"SteakKnives"];

    if (value && [value boolValue])
        [[NSAlert alertWithMessageText:@"Steak Knives, 3D, Multiplayer, OMGWTFBBQ!?!?" defaultButton:@"OK"
                       alternateButton:nil otherButton:nil
             informativeTextWithFormat:@"Please email pr@ambrosiasw.com for further information about EV4, EV for iPhone and the entire EV Series for Nintendo Wii and the Xbox Live Arcade"] runModal];
    [pool release];
}

// MAC: _SaveMapBordersState i386 0x000cf110 ppc 0x000da940
void SaveMapBordersState(void)
{
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
    NSUserDefaults *defaults = [[NSUserDefaultsController sharedUserDefaultsController] defaults];

    [defaults setObject:[NSNumber numberWithBool:settings.showMapBorders] forKey:@"ShowMapBorders"];
    [[NSUserDefaultsController sharedUserDefaultsController] save:nil];
    [pool release];
}

// MAC: _relative2absolute i386 0x000cf1f4 ppc 0x000daa20
NSString *relative2absolute(NSString *path)
{
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
    NSString *absolute = [[path stringByExpandingTildeInPath] retain];

    [pool release];
    return absolute;
}
