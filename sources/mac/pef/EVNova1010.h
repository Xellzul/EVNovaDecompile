/* what the prefixes of the Classic and the CarbonLib fragment share */

/* C throughout: MWCPPC would obey the Windows files' cplusplus pragma */
#define cplusplus win_only

#include <ConditionalMacros.h>
#include <MacTypes.h>
#include "../../include/int32.h"
#define NDEBUG 1
#include <assert.h>
#include <Quickdraw.h>
#include <QDOffscreen.h>
#include <Events.h>
#include <Windows.h>
#include <Dialogs.h>
#include <DiskInit.h>
#include <Menus.h>
#include <Controls.h>
#include <Devices.h>
#include <Fonts.h>
#include <Resources.h>
#include <Files.h>
#include <Folders.h>
#include <MacMemory.h>
#include <OSUtils.h>
#include <TextUtils.h>
#include <ToolUtils.h>
#include <Sound.h>
#include <Gestalt.h>
#include <Movies.h>
#include <Lists.h>
#include <LowMem.h>
#include <Palettes.h>
#include <Processes.h>
#include <Timer.h>
#include <Appearance.h>
#include <Speech.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include <Navigation.h>
#include <AppleEvents.h>
#include <CFString.h>
#include <CFURL.h>

/* names later than these Interfaces */
#define kAEShowPreferences 'pref'
#define kHICommandPreferences 'pref'
#define kPlainWindowClass 13L
#define kUserDomain -32763
#define kLocalDomain -32765
#define kFSVolFlagHardwareLockedMask 0x0080
#define kFSVolFlagSoftwareLockedMask 0x8000
#define kFNDirectoryModifiedMessage 1
#define kFSIterateDelete 2
#define kHandleIsResourceMask 0x20
#define kHandleLockedMask 0x80
extern CFURLRef CFURLCreateFromFSRef(CFAllocatorRef allocator, const FSRef *fsRef);
extern CFURLRef CFURLCreateCopyAppendingPathComponent(CFAllocatorRef allocator, CFURLRef url,
                                                      CFStringRef pathComponent, Boolean isDirectory);
extern CFStringRef CFURLCopyFileSystemPath(CFURLRef anURL, CFURLPathStyle pathStyle);
extern pascal OSErr FSFindFolder(short vRefNum, OSType folderType, Boolean createFolder, FSRef *foundRef);
extern pascal OSErr FSOpenResourceFile(const FSRef *ref, UniCharCount forkNameLength, const UniChar *forkName,
                                       SInt8 permissions, SInt16 *refNum);
extern OSStatus FNNotify(const FSRef *ref, UInt32 message, OptionBits flags);

/* the win port's calling-convention keywords */
#define __stdcall
#define __cdecl
#define __declspec(x)

/* BurgerLib's on Windows */
#define ReadTick TickCount

/* gcc's spellings in the shared mac text */
#define __builtin_abs __abs
#define __builtin_expect(a, b) (a)

/* mwcc's __FILE__ is the bare file name */
#define kEngineSourceDir ""

/* 1.1.1 chooses its rendering pipeline at run time; 1.0.10 has the one */
#define useLegacyRenderingPipeline 1

/* the later SDK's name for no flag bits */
#define kNativeEndianPixMap 0

#include <classiccarbon.h>

/* the Picture record is open to both fragments; the accessor is the later SDK's */
#define QDGetPictureBounds(pic, r) (*(r) = (**(pic)).picFrame)
