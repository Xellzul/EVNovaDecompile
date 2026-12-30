/* the report of the debug libraries' checks: the system log on Mac OS X, the debugger before it */
#if TARGET_API_MAC_CARBON
#include <CFBundle.h>
#endif
#include <CodeFragments.h>
#include <MixedMode.h>
#include "burgerplat.h"

#define kFirstMacOSX 0x1000
#define kLogLocal5Debug 0xAF         /* syslog.h: LOG_LOCAL5 | LOG_DEBUG */

/* low memory: MacsBug's flags, and where they stand on a 24-bit Mac */
#define kMacJmpFlag (*(unsigned char *)0xBFF)
#define kMacJmpFlag24 (*(unsigned char *)0x123)
#define kDebuggerInstalled 0x20

/* Metrowerks' MetroNubUserInterface.h, API version 1 */
#define kMetroNubUserSignature 'MnUI'
#define kMetroNubUserAPIVersion 1

typedef struct MetroNubUserEntryBlock {
    long blockLength;
    short apiLowVersion;
    short apiHiVersion;
    Str31 nubVersion;
    UniversalProcPtr isDebuggerRunning;
    UniversalProcPtr amIBeingDebugged;
} MetroNubUserEntryBlock;

#if TARGET_API_MAC_CARBON
typedef pascal OSErr (*FSFindFolderProc)(short vRefNum, OSType folderType, Boolean createFolder,
                                         FSRef *foundRef);
typedef CFURLRef (*CFURLCreateFromFSRefProc)(CFAllocatorRef allocator, const FSRef *fsRef);
typedef CFURLRef (*CFURLCreateCopyAppendingPathComponentProc)(CFAllocatorRef allocator, CFURLRef url,
                                                              CFStringRef pathComponent, Boolean isDirectory);
typedef CFBundleRef (*CFBundleCreateProc)(CFAllocatorRef allocator, CFURLRef bundleURL);
typedef Boolean (*CFBundleLoadExecutableProc)(CFBundleRef bundle);
typedef void *(*CFBundleGetFunctionPointerForNameProc)(CFBundleRef bundle, CFStringRef functionName);
typedef void (*CFReleaseProc)(CFTypeRef cf);
typedef long (*CallUniversalProcProc)(UniversalProcPtr theProcPtr, ProcInfoType procInfo, ...);
typedef void (*SyslogProc)(int priority, const char *message, ...);

static SyslogProc syslogProc = NULL;
static CallUniversalProcProc callUniversalProc;

static OSStatus LoadSymbol(ConstStr255Param libraryName, ConstStr255Param symbolName, void *symbol)
{
    CFragSymbolClass symClass = 0;
    CFragConnectionID connID = 0;
    Ptr mainAddr = NULL;
    Str255 errMessage;
    OSStatus err;

    *(Ptr *)symbol = NULL;
    if ((err = GetSharedLibrary(libraryName, kPowerPCCFragArch, kReferenceCFrag, &connID, &mainAddr,
                                errMessage)) == noErr)
        err = FindSymbol(connID, symbolName, (Ptr *)symbol, &symClass);
    return err;
}

OSStatus LoadFrameworkFunction(CFStringRef frameworkName, CFStringRef functionName, void **function)
{
    static FSRef frameworksRef;
    static Boolean foundFolder = false;
    static FSFindFolderProc findFolder = NULL;
    static CFURLCreateFromFSRefProc createURL = NULL;
    static CFURLCreateCopyAppendingPathComponentProc appendComponent = NULL;
    static CFBundleCreateProc createBundle = NULL;
    static CFBundleLoadExecutableProc loadExecutable = NULL;
    static CFBundleGetFunctionPointerForNameProc getFunction = NULL;
    static CFReleaseProc release = NULL;
    OSStatus err = noErr;
    CFBundleRef bundle = NULL;
    CFURLRef bundleURL = NULL;
    CFURLRef folderURL = NULL;

    if (findFolder == NULL) {
        err = LoadSymbol("\pCarbonLib", "\pFSFindFolder", &findFolder);
        if (err != noErr)
            goto done;
    }
    if (createURL == NULL) {
        err = LoadSymbol("\pCarbonLib", "\pCFURLCreateFromFSRef", &createURL);
        if (err != noErr)
            goto done;
    }
    if (appendComponent == NULL) {
        err = LoadSymbol("\pCarbonLib", "\pCFURLCreateCopyAppendingPathComponent", &appendComponent);
        if (err != noErr)
            goto done;
    }
    if (createBundle == NULL) {
        err = LoadSymbol("\pCarbonLib", "\pCFBundleCreate", &createBundle);
        if (err != noErr)
            goto done;
    }
    if (loadExecutable == NULL) {
        err = LoadSymbol("\pCarbonLib", "\pCFBundleLoadExecutable", &loadExecutable);
        if (err != noErr)
            goto done;
    }
    if (getFunction == NULL) {
        err = LoadSymbol("\pCarbonLib", "\pCFBundleGetFunctionPointerForName", &getFunction);
        if (err != noErr)
            goto done;
    }
    if (release == NULL) {
        err = LoadSymbol("\pCarbonLib", "\pCFRelease", &release);
        if (err != noErr)
            goto done;
    }

    if (!foundFolder) {
        err = findFolder(kOnAppropriateDisk, kFrameworksFolderType, true, &frameworksRef);
        if (err != noErr)
            goto done;
        foundFolder = true;
    }

    folderURL = createURL(NULL, &frameworksRef);
    if (folderURL == NULL) {
        err = coreFoundationUnknownErr;
        goto done;
    }
    bundleURL = appendComponent(NULL, folderURL, frameworkName, false);
    if (bundleURL == NULL) {
        err = coreFoundationUnknownErr;
        goto done;
    }
    bundle = createBundle(NULL, bundleURL);
    if (bundle == NULL) {
        err = coreFoundationUnknownErr;
        goto done;
    }
    if (!loadExecutable(bundle)) {
        err = coreFoundationUnknownErr;
        goto done;
    }
    if ((*function = getFunction(bundle, functionName)) == NULL)
        err = cfragNoSymbolErr;

done:
    if (release != NULL) {
        if (folderURL != NULL)
            release(folderURL);
        if (bundleURL != NULL)
            release(bundleURL);
        if (err != noErr && bundle != NULL)
            release(bundle);
    }
    return err;
}
#else
typedef pascal Boolean (*AmIBeingDebuggedProc)(void);
#endif

Boolean AmIBeingMWDebugged(void)
{
    static MetroNubUserEntryBlock metroNub;
    static Boolean checked = false;
    long value;

    if (!checked) {
        checked = true;
        metroNub.apiLowVersion = 0;
        metroNub.apiHiVersion = 0;
        if (Gestalt(gestaltSystemVersion, &value) != noErr)
            return false;
        if (value >= kFirstMacOSX)
            return false;
        if (Gestalt(kMetroNubUserSignature, &value) != noErr)
            return false;
#if TARGET_API_MAC_CARBON
        if (LoadSymbol("\pInterfaceLib", "\pCallUniversalProc", &callUniversalProc) != noErr)
            return false;
#endif
        BlockMoveData((void *)value, &metroNub, sizeof(metroNub));
    }
    if (metroNub.apiLowVersion <= kMetroNubUserAPIVersion && metroNub.apiHiVersion >= kMetroNubUserAPIVersion)
#if TARGET_API_MAC_CARBON
        return callUniversalProc != NULL
            && callUniversalProc(metroNub.amIBeingDebugged,
                                 kPascalStackBased | RESULT_SIZE(SIZE_CODE(sizeof(Boolean))));
#else
        return ((AmIBeingDebuggedProc)metroNub.amIBeingDebugged)();
#endif
    return false;
}

static Boolean IsMacsBugInstalled(void)
{
#if TARGET_API_MAC_CARBON
    static Boolean checked = false;
    static Boolean isMacOSX = true;
    long value;

    if (!checked) {
        checked = true;
        if (Gestalt(gestaltSystemVersion, &value) != noErr)
            return false;
        if (value >= kFirstMacOSX)
            return false;
        isMacOSX = false;
    }
    if (isMacOSX)
        return false;
#endif
    /* BUG: compares before it masks, never true */
    return kMacJmpFlag == (unsigned char)0xFF & kDebuggerInstalled ? kMacJmpFlag24 : kMacJmpFlag;
}

static void AppendCString(StringPtr s, const char *p)
{
    while (*p != '\0')
        s[++s[0]] = *p++;
}

static inline void AppendNumber(StringPtr s, long n)
{
    long i;
    long divisor;
    long started = false;

    if (n < 0) {
        s[++s[0]] = '-';
        n = -n;
    }
    for (i = 8, divisor = 100000000; i >= 0; i--, divisor /= 10) {
        if (started || n / divisor % 10 != 0 || i == 0) {
            s[++s[0]] = n / divisor % 10 + '0';
            started = true;
        }
    }
}

AT_FUNC void DebugReport(const char *message, long err, const char *file, const char *line, int isThrow, int isAssert)
{
#if TARGET_API_MAC_CARBON
    static long count = 0;
    long value;
#endif

    if (message == NULL || *message == '\0')
        message = isAssert ? "Assert" : isThrow ? "Throw" : "Trace";

#if TARGET_API_MAC_CARBON
    if (Gestalt(gestaltSystemVersion, &value) == noErr && value >= kFirstMacOSX
        && (syslogProc != NULL
            || (LoadFrameworkFunction(CFSTR("System.framework"), CFSTR("syslog"), (void **)&syslogProc)
                == noErr && syslogProc != NULL))) {
        const char *tail = count++ % 2 ? "" : " "; /* two equal lines running are one in the log */

        if (err == 0)
            syslogProc(kLogLocal5Debug, "%s @ %s:%s%s", message, file, line, tail);
        else
            syslogProc(kLogLocal5Debug, "%s : %ld @ %s:%s%s", message, err, file, line, tail);
    } else
#endif
    if (IsMacsBugInstalled() || AmIBeingMWDebugged()) {
        Str255 text = "\p";

        /* message has its word by now, but the original asks twice */
        if (message == NULL || *message == '\0')
            message = isAssert ? "Assert" : isThrow ? "Throw" : "Trace";
        AppendCString(text, message);
        if (err != 0) {
            AppendCString(text, " : ");
            AppendNumber(text, err);
        }
        AppendCString(text, " @ ");
        AppendCString(text, file);
        AppendCString(text, ":");
        AppendCString(text, line);
        if (!isAssert && !isThrow)
            AppendCString(text, ";g");
        DebugStr(text);
    }
    if (isAssert)
        ExitToShell();
}
