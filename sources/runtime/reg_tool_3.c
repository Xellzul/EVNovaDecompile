// COMPILE: -opt level=2,speed -inline auto,deferred -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: RT3's line: that of AmbrosiaTools' sound part with -inline auto,deferred
/* RT3, the registration toolkit: the license file, the usage log (a hidden file; on Windows in the registry),
   the license code */

#if NOVA_VER > 10010
#include <CoreFoundation/CoreFoundation.h>
#include <CoreServices/CoreServices.h>
#include <pwd.h>
#include <unistd.h>
#include <string.h>
#endif
#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "aterrors.h"
#include "atassert.h"
#if NOVA_VER > 10010
#include "../mac/rt3/rt3_mac.h"
#elif TARGET_OS_MAC
#include "../mac/at/atplatmac.h"
#else
#include "win32.h"
#endif

#if NOVA_VER > 10010
#define kStrUnlicensedName   "NOT REGISTERED"
#define kStrUnlicensedCopies "N/A"
#else
#define kStrUnlicensedName   950
#define kStrUnlicensedCopies 951
#define kStrReserved         952
#endif
#define kLogGrace            (7 * kSecondsPerDay)
#define kLogStale            (28 * kSecondsPerDay)
#define kTamperedAge         (89 * kSecondsPerDay)
#define kTamperedSeconds     (100 * kSecondsPerHour)
#define kTamperedLaunches    100
#if TARGET_OS_MAC
#define kPortableMachine     0xa5a5a5a5
#define kLicenseSuffix       " License"
#else
#define kPortableMachine     0x86868686
#define kLicenseSuffix       " License.lcs"
#endif
#define kLicenseType         'Alic'
#define kLicenseCreator      'Areg'
#define kLicenseMaxSize      20480
/* a license in the system's folder, for every login */
#if SYSTEM_LICENSE
#define kFolderCount        2
#else
#define kFolderCount        1
#endif

#if TARGET_OS_MAC
/* the log's file name, ".DS_Store ", XORed on use */
#define kLogName             { 0x54, 0x33, 0x27, 0x2e, 0x3d, 0x1f, 0x07, 0x17, 0x07, 0x7f }
#define kLogType             '????'
#define kLogCreator          '????'
#define kLogMaxSize          204800

typedef struct RT3LogName {
    char text[kTextSize];
} RT3LogName;
#else
/* the log's place in the registry, XORed on use */
#define kLogKeyName          "rKA^ZQAS"
#define kLogValueName        "`@QKCSVR"
#endif

/* days the trial is taken to have run when the clock is before the first launch */
#define kDefaultDaysHad      90

#if NOVA_VER > 10010
#define kTamperMask          0x07bdfef7fbdfef78ULL
#define kClockServers        4
#define kNTPToUnixSeconds    2208988800UL
#endif

/* up to mac 1.0.2 the toolkit is one object and its data static */
#if TARGET_OS_MAC && NOVA_VER <= 10003
#define RT3_DATA static
#else
#define RT3_DATA
#endif

RT3_DATA unsigned char gRT3_Open = 0;                     /* 0x00870e0e */
#if NOVA_VER <= 10006
/* V106 stand-in: the license file's date; of its name win 1.0.6's link order shows only the hash */
RT3_DATA ULong gRT3_LicenseMod = 0;
#endif
RT3_DATA RT3License **gRT3_LicenseHdl = 0;                /* 0x0086fff0 */
#if SYSTEM_LICENSE
ULong gRT3_LicensePaths[kFolderCount] = { kFolderUserData, kFolderShared };
ULong gRT3_LicenseDates[kFolderCount] = { 0, 0 };
#elif NOVA_VER > 10006
ULong gRT3_LicensePaths[kFolderCount] = { kFolderUserData }; /* 0x00576258 */
ULong gRT3_LicenseDates[kFolderCount] = { 0 };            /* 0x0057625c */
#endif
RT3_DATA ULong gRT3_StartupTime = 0;                      /* 0x0087016c */
#if NOVA_VER <= 10010
RT3_DATA unsigned short gRT3_CodeVersion = kCodeVersion3; /* 0x00576260 the open mode */
#endif
#if NOVA_VER > 10006
ULong gSavedWhenFirstRun = 0xffffffff;                    /* 0x00576264 earliest first launch */
ULong gSavedNumLaunches = 0;                              /* 0x008707b4 most launches seen */
ULong gSavedUsageClock = 0;                               /* 0x00870134 most seconds seen */
#endif
#if NOVA_VER > 10010
ULong gLicenseFileReset = 0;
char *gRT3_IsRegisteredPtr3 = gRT3_License.code;
ULong gRT3_ClockLastTick = 0;
ULong gRT3_ClockLastIndex = 0;
ULong gRT3_ClockCompleted = 0;
/* the time servers' names, each byte XORed with 0xc5 (even positions) or 0xa9 (odd) */
char gRT3_ClockString0[] = "\xb1\xc0\xa8\xcc\xeb\xc8\xb5\xd9\xa9\xcc\xeb\xca\xaa\xc4";
char gRT3_ClockString1[] = "\xb1\xc0\xa8\xcc\xeb\xc7\xac\xda\xb1\x87\xa2\xc6\xb3";
char gRT3_ClockString2[] = "\xb0\xdd\xa6\xc7\xac\xda\xb1\x87\xa6\xc6\xa9\xc6\xb7\xc8\xa1\xc6\xeb\xcc\xa1\xdc";
char gRT3_ClockString3[] = "\xb1\xc0\xa6\xc2\xeb\xdc\xb6\xc7\xaa\x87\xab\xc8\xb3\xd0\xeb\xc4\xac\xc5";
char *gRT3_ClockStrings[kClockServers] = {
    gRT3_ClockString0, gRT3_ClockString1, gRT3_ClockString2, gRT3_ClockString3
};
#elif NOVA_VER > 10006
#if !TARGET_OS_MAC
char *gRT3_IsRegisteredPtr3 = gRT3_License.code;          /* 0x00576268 */
#endif
static ULong gLicenseFileReset = 1;                       /* 0x0057626c date of a missing file */
#endif

RT3_DATA RT3License gRT3_License;                         /* 0x0086e118 */
RT3_DATA char gDisplayProductName[kTextSize];             /* 0x0086db70 */
RT3_DATA char gDisplayLicenseCopies[kTextSize];           /* 0x0086e768 */
RT3_DATA char gPrivateProductName[kTextSize];             /* 0x0086d7b0 */
RT3_DATA char gPrivateLicenseName[kTextSize];             /* 0x0086da60 */
RT3_DATA char gDefaultLicenseName[kTextSize];             /* 0x0086d900 */
RT3_DATA char gDefaultLicenseCode[kTextSize];             /* 0x0086d6a0 */
RT3_DATA char gDefaultLicenseCopies[kTextSize];           /* 0x0086e668 */
RT3_DATA RT3LogEntry gLogEntry;                           /* 0x00870800 this product's log */
RT3_DATA unsigned char gLogStuff;                         /* 0x00870e0d usage tracked */
RT3_DATA ULongLong gMainHash;                             /* 0x0086e8c0 */
#if TARGET_OS_MAC && NOVA_VER <= 10003
#define RT3_ONLY_TABLES
#include "rt3_common.c"
#endif
#if NOVA_VER > 10010
ULongLong gRT3_ClockResponses[kClockServers];
unsigned char gRT3_SystemWide;

/* FSEvents is in 10.5 and later: loaded by name */
typedef struct FSEventStreamRT3 *FSEventStreamRT3Ref;

static void (*gMyFSEventStreamRelease)(FSEventStreamRT3Ref) = 0;
static void (*gMyFSEventStreamInvalidate)(FSEventStreamRT3Ref) = 0;
static void (*gMyFSEventStreamStop)(FSEventStreamRT3Ref) = 0;
static FSEventStreamRT3Ref gRT3_FSEventStream = 0;
static void *gMyFSEventCallback = 0;
static Boolean (*gMyFSEventStreamStart)(FSEventStreamRT3Ref) = 0;
static void (*gMyFSEventStreamScheduleWithRunLoop)(FSEventStreamRT3Ref, CFRunLoopRef, CFStringRef) = 0;
static FSEventStreamRT3Ref (*gMyFSEventStreamCreate)(CFAllocatorRef, void *, void *, CFArrayRef, UInt64,
                                                     CFTimeInterval, UInt32) = 0;
#endif

static int32_t _RT3_WriteLogEntry(RT3LogEntry *entry);
static int32_t _RT3_ReadLogEntry(RT3LogEntry *entry);
#if NOVA_VER > 10006
static ULong _RT3_CalcLoginHash(void);
#endif
#if NOVA_VER > 10010
static int32_t _RT3_LoadCFPrefs(void ***handle, CFStringRef appID, CFStringRef key);
static void _RT3_SaveCFPrefs(void **handle, CFStringRef appID, CFStringRef key);
void _RT3_RemoveFSEventCallback(void);
#endif

static ULong _RT3_CalcProductHash(void);
static ULong _RT3_CalcHashedStamp(void);
static ULong _RT3_CalcIdentifier(void *folder);

#if NOVA_VER > 10010
// MAC: __RT3_LicenseSwap i386 0x000d0c76 ppc 0x000dca3c
extern void _RT3_LicenseSwap(RT3License **license);
inline void _RT3_LicenseSwap(RT3License **license)
{
    (*license)->copies = FromBE32((*license)->copies);
    (*license)->machine = FromBE32((*license)->machine);
    (*license)->level = FromBE32((*license)->level);
    (*license)->user = FromBE32((*license)->user);
    (*license)->reserved[0] = FromBE32((*license)->reserved[0]);
    (*license)->reserved[1] = FromBE32((*license)->reserved[1]);
}

// MAC: __RT3_LogInfoSwap i386 0x000d0da2 ppc 0x000dca40
extern void _RT3_LogInfoSwap(RT3LogEntry *entry);
inline void _RT3_LogInfoSwap(RT3LogEntry *entry)
{
    entry->tamper[0] = FromBE64(entry->tamper[0]);
    entry->tamper[1] = FromBE64(entry->tamper[1]);
    entry->firstLaunch = FromBE32(entry->firstLaunch);
    entry->secondsUsed = FromBE32(entry->secondsUsed);
    entry->launches = FromBE32(entry->launches);
    entry->closeStamp = FromBE32(entry->closeStamp);
    entry->saveStamp = FromBE32(entry->saveStamp);
    entry->reserved[0] = FromBE32(entry->reserved[0]);
    entry->reserved[1] = FromBE32(entry->reserved[1]);
}
#endif

// FUNCTION: EVNOVA 0x004d5460
// MAC: __RT3_LicenseLoad i386 0x000d35eb ppc 0x000de2f8
#if NOVA_VER > 10010
static int32_t _RT3_LicenseLoad(RT3License ***license, unsigned char *created, unsigned char *systemWide)
#else
static int32_t _RT3_LicenseLoad(RT3License ***license, unsigned char *created)
#endif
{
    int32_t err = 0;
    RT3License **h = 0;
#if NOVA_VER <= 10006
    unsigned char valid = 1;
#else
    unsigned char valid = 0;
#endif
    void *folder = 0;
#if NOVA_VER > 10000
    ULong productHash = 0;
#endif
#if NOVA_VER > 10006
    RT3License **best = 0;
    void *bestFolder = 0;
#endif
    char fileName[kTextSize];
#if NOVA_VER > 10000
    ULong machine;
    ULong hash;
    ULong pm;
#endif
#if NOVA_VER > 10006
    ULong user;
    ULong i;
#endif

#line 136
    ASSERT(license != 0);
    ASSERT(created != 0);
    *license = 0;
    *created = 0;
#if NOVA_VER > 10010
    if (systemWide != 0)
        *systemWide = 0;
#endif
#if NOVA_VER > 10000
    productHash = _RT3_CalcProductHash();
#endif
    StringCopySafe(fileName, gPrivateProductName, kTextSize);
    StringAppendSafe(fileName, kLicenseSuffix, kTextSize);

#if NOVA_VER <= 10006
    err = FT_FileGetFlags(kFolderUserData, fileName, 0, 0);
    if (err == 0)
        err = FT_FileLoad((int32_t)(folder = (void *)kFolderUserData), fileName, kLicenseMaxSize, 0, (void ***)&h);
#line 155
    THROW_IF_TEXT(err == kATErrNoMemory, err, 0);
    if (err == 0) {
        err = IndirectDecompress((void **)h, kTagZlib, 0);

        if (err != 0 && err != kATErrBadState)
            THROW_TEXT(err, 0);
        if (err == kATErrBadState)
            TRACE_MSG("Invalid license compression");
    }
    if (err != 0 || h == 0) {


        TRACE_MSG("Unable to load license file, initializing");
        valid = 0;
    }
    else if (IndirectGetSize((void **)h) < sizeof(RT3License)) {
        TRACE_MSG("Invalid license file length, reinitializing");
        valid = 0;
    }
    else if ((*h)->machine == 0) {
        valid = 0;
    }
#if NOVA_VER <= 10000
    /* BUG: != binds before ^, so a license without a machine never passes here */
    else if ((*h)->machine != _RT3_CalcIdentifier(folder)
             && (*h)->machine != _RT3_CalcProductHash() ^ kPortableMachine) {




        if ((*h)->machine != 0)
            TRACE_MSG("Invalid license identifier, reinitializing");
        valid = 0;
    }
#else
    else {
        machine = (*h)->machine;
        hash = _RT3_CalcIdentifier(folder);
        pm = productHash ^ kPortableMachine;
        if (machine != pm) {
            if (machine != hash) {
#if TARGET_API_MAC_CARBON
                int32_t diff = (machine ^ productHash) - (hash ^ productHash);

                if (diff < 0)
                    diff *= -1;
                if (diff > kSecondsPerDay || (diff % 15) * 60 != 0) /* BUG: seconds are compared: % (15 * 60) is meant */
#endif
                    valid = 0;
            }
        }
    }
#endif
    err = 0;
#else
    for (i = 0; i < kFolderCount; i++) {
        err = 0;
        valid = 1;
        err = FT_FileGetFlags(gRT3_LicensePaths[i], fileName, 0, 0);
        if (err == 0)
            err = FT_FileLoad(gRT3_LicensePaths[i], fileName, kLicenseMaxSize, 0, (void ***)&h); /* BUG: the last folder's h is lost */
        THROW_IF(err == kATErrNoMemory, err);
        if (err == 0) {
            err = IndirectDecompress((void **)h, kTagZlib, 0);
            if (err != 0 && err != kATErrBadState)
                THROW_TEXT(err, 0);
            if (err == kATErrBadState)
                TRACE_MSG("Invalid license compression");
        }
        if (err != 0 || h == 0) {
            if (err != kFTErrFileNotFound)
                TRACE_TEXT(err, 0);
            valid = 0;
        } else if (IndirectGetSize((void **)h) < sizeof(RT3License)) {
            TRACE_MSG("Invalid license file length, reinitializing");
            valid = 0;
        } else if ((*h)->machine == 0) {
            valid = 0;
        } else {
#if NOVA_VER > 10010
            _RT3_LicenseSwap(h);
#endif
            machine = (*h)->machine;
            hash = _RT3_CalcIdentifier((void *)gRT3_LicensePaths[i]);
            pm = productHash ^ kPortableMachine;
            if (machine != pm) {
                if (machine != hash) {
#if SYSTEM_LICENSE
                    int32_t diff = (machine ^ productHash) - (hash ^ productHash);

                    if (diff < 0)
                        diff *= -1;
                    if (diff > kSecondsPerDay || (diff % 15) * 60 != 0) /* BUG: seconds are compared: % (15 * 60) is meant */
#endif
                        valid = 0;
                }
            }
#if SYSTEM_LICENSE
            if (valid && gRT3_LicensePaths[i] != kFolderShared && (*h)->user != 0) {
#else
            if (valid && (*h)->user != 0) {
#endif
                user = _RT3_CalcLoginHash();
                if (user != 0 && user != (*h)->user)
                    valid = 0;
            }
        }
        if (valid) {
            if (best == 0
                || ((*best)->copies == 0 && (*h)->copies != 0)
                || (*best)->level < (*h)->level) {
                if (best != 0)
                    IndirectDeallocate((void **)best);
                bestFolder = (void *)gRT3_LicensePaths[i];
                best = h;
                h = 0;
            }
        }
    }

    err = 0;
    if (best != 0) {
        h = best;
        folder = bestFolder;
        valid = 1;
    } else {
        valid = 0;
    }
    if (folder == 0)
        TRACE_TEXT(err, 0);
#endif

#if NOVA_VER > 10010
    if (gLogStuff != 0 && valid && (*h)->copies != 0)
        TRACE_ERR(_RT3_ReadLogEntry(&gLogEntry));
#endif
#if NOVA_VER > 10000
    if (gLogStuff != 0 && valid && (*h)->copies != 0) {
#if NOVA_VER <= 10006
        ULong closeStamp = gLogEntry.closeStamp;
        ULong saveStamp = gLogEntry.saveStamp;
        ULong now = TimerGetSeconds();
#else
        ULong closeStamp = 0;
        ULong saveStamp = 0;
        ULong now;
#endif
        int32_t sinceClose = 0;
        int32_t sinceSave = 0;
        unsigned char renew = 0;

#if NOVA_VER > 10006
#if NOVA_VER <= 10010
        TRACE_ERR(_RT3_ReadLogEntry(&gLogEntry));
#endif
        closeStamp = gLogEntry.closeStamp;
        saveStamp = gLogEntry.saveStamp;
        now = TimerGetUTCSeconds();
#endif

        if (closeStamp != 0)
            closeStamp ^= productHash;
        if (saveStamp != 0)
            saveStamp ^= productHash;
        sinceClose = now - closeStamp;
        sinceSave = now - saveStamp;
#if SYSTEM_LICENSE
        if (folder == (void *)kFolderShared && (closeStamp != 0 || saveStamp != 0)) {
            renew = 1;
        } else
#endif
        if (closeStamp != 0 && saveStamp != 0) {
            if (sinceClose >= 0 && sinceClose <= kLogGrace
#if NOVA_VER <= 10006
                && (saveStamp < closeStamp || saveStamp > now))
#else
                && (saveStamp + kSecondsPerDay < closeStamp || saveStamp > now))
#endif
                valid = 0;
            else
                renew = sinceClose > kLogGrace ? true : false;
        } else if (closeStamp == 0 && saveStamp != 0) {
            if (sinceSave >= kLogStale)
                valid = 0;
            else
                renew = sinceSave > 0 ? true : false;
        }
        if (valid && renew) {
            gLogEntry.closeStamp = 0;
            gLogEntry.saveStamp = 0;
            TRACE_ERR(_RT3_WriteLogEntry(&gLogEntry));
        }
    }
#endif

#if NOVA_VER > 10010
    if (gLogStuff != 0 && valid && (*h)->copies != 0 && gLogEntry.launches != 0
        && gLogEntry.launches % 3 == 0) {
        ULongLong code;

        RT3_LicenseTextToCode((*h)->code, &code);
        valid = ((gLogEntry.tamper[0] ^ code) & kTamperMask) != 0
                && ((gLogEntry.tamper[1] ^ code) & kTamperMask) != 0;
    }
#endif

    if (!valid) {
        if (h == 0) {
#line 194
            THROW_IF((h = (RT3License **)IndirectAllocate(sizeof(RT3License))) == 0, kATErrNoMemory);
        } else {
#line 195
            THROW_ERR(IndirectSetSize((void **)h, sizeof(RT3License)));
        }
        MemoryClear(*h, sizeof(RT3License));
#if NOVA_VER <= 10008
        StringCopy((*h)->name, gDefaultLicenseName);
        StringCopy((*h)->code, gDefaultLicenseCode);
#endif
        (*h)->copies = 0;
        (*h)->level = 0;
#if NOVA_VER > 10006
        (*h)->user = 0;
#endif
        *created = 1;
    }
done:
    if (err != 0 && h != 0) {
        IndirectDeallocate((void **)h);
        h = 0;
    }
    if (h != 0) {
        *license = h;
#if NOVA_VER > 10010
        if (systemWide != 0 && folder == (void *)kFolderShared)
            *systemWide = 1;
#endif
#if NOVA_VER > 10008
        IndirectSetLock((void **)h, 1);
        gRT3_IsRegisteredPtr1 = *h;
#endif
    }
    return err;
}

// FUNCTION: EVNOVA 0x004d5180
// MAC: __RT3_LicenseSave i386 0x000d3240 ppc 0x000de0a4
#if SYSTEM_LICENSE
static int32_t _RT3_LicenseSave(RT3License **license, ULong key, ULong when, unsigned char systemWide)
#elif NOVA_VER <= 10000
static int32_t _RT3_LicenseSave(RT3License **license, ULong key)
#else
static int32_t _RT3_LicenseSave(RT3License **license, ULong key, ULong when)
#endif
{
    int32_t err = 0;
#if NOVA_VER > 10000
    unsigned char licensed = 0;
    int32_t skew = 0;
#endif
#if NOVA_VER > 10006
    void *folder = (void *)kFolderUserData;
#endif
#if NOVA_VER <= 10000 && !TARGET_CPU_68K || NOVA_VER > 10006
    RT3License **copy = 0;
#endif
    char fileName[kTextSize];

#line 238
    ASSERT(license != 0);
    StringCopySafe(fileName, gPrivateProductName, kTextSize);
    StringAppendSafe(fileName, kLicenseSuffix, kTextSize);
#if NOVA_VER > 10000
    licensed = (*license)->copies ? true : false;
#endif
#if NOVA_VER <= 10006
    if (key != 0)
        (*license)->machine = key ^ _RT3_CalcProductHash();
    else
        (*license)->machine = _RT3_CalcIdentifier((void *)kFolderUserData);

#line 270
    THROW_ERR(IndirectCompress((void **)license, kTagZlib, 0));

    THROW_ERR(FT_FileSave(kFolderUserData, fileName, 1, kLicenseType, kLicenseCreator, (void **)license));
#else
#if SYSTEM_LICENSE
    if (systemWide)
        folder = (void *)kFolderShared;
#endif
#if NOVA_VER <= 10008
    copy = license;
#else
    THROW_IF((copy = (RT3License **)IndirectDuplicate((void **)license)) == 0, kATErrNoMemory);
#endif

    if (key != 0)
        (*copy)->machine = key ^ _RT3_CalcProductHash();
    else
        (*copy)->machine = _RT3_CalcIdentifier(folder);
    if (key != 0)
        (*copy)->user = 0;
#if SYSTEM_LICENSE
    else if (systemWide)
        (*copy)->user = 0;
#endif
    else
        (*copy)->user = _RT3_CalcLoginHash();

#if NOVA_VER > 10010
    _RT3_LicenseSwap(copy);
#endif
    THROW_ERR(IndirectCompress((void **)copy, kTagZlib, 0));
#if SYSTEM_LICENSE
#if NOVA_VER > 10010
    if (systemWide && !SystemRunningAsAdmin()) {
#else
    if (systemWide && !RT3_CanSetSystemLicense()) {
#endif
        char *path;

        IndirectSetLock((void **)copy, 1);
        path = GetPathToSystemPreferences(fileName);
        THROW_IF(path == 0, kATErrNoMemory);
        THROW_ERR(WriteToFileAsSuperUser(path, *copy, IndirectGetSize((void **)copy)));
    } else
#endif
        THROW_ERR(FT_FileSave((int32_t)folder, fileName, 1, kLicenseType, kLicenseCreator, (void **)copy));
#endif
#if NOVA_VER > 10010
    gLicenseFileReset++;
#endif
#if NOVA_VER > 10006
    gRT3_LicenseDates[0] = 0;
#else
    gRT3_LicenseMod = 0;
#endif

#if NOVA_VER > 10000
#if NOVA_VER <= 10006
    skew = when - TimerGetSeconds();
#else
    TRACE_ERR(_RT3_ReadLogEntry(&gLogEntry));
    skew = when - TimerGetUTCSeconds();
#endif
#if SYSTEM_LICENSE
    if (systemWide) {
        gLogEntry.saveStamp = 0;
        gLogEntry.closeStamp = 0;
    } else
#endif
    if (skew >= -kSecondsPerDay && skew < kSecondsPerDay) {
        gLogEntry.closeStamp = gLogEntry.saveStamp = 0;
    } else {
        gLogEntry.saveStamp = licensed ? _RT3_CalcHashedStamp() : 0;
    }
    TRACE_ERR(_RT3_WriteLogEntry(&gLogEntry));
    if (err != 0)
        err = 0;
#endif
done:
#if NOVA_VER <= 10000 && !TARGET_CPU_68K || NOVA_VER > 10008
    if (copy != 0)
        IndirectDeallocate((void **)copy);
#endif
    return err;
}

// FUNCTION: EVNOVA 0x004d4f70
// MAC: __RT3_LicenseRefresh i386 0x000d3dc4 ppc 0x000de8dc
#line 264
static int32_t _RT3_LicenseRefresh(void)
{
#if NOVA_VER > 10010
    OSStatus err = 0;
#else
    int32_t err = 0;
#endif
#if NOVA_VER <= 10006
    ULong date = 1;
#elif SYSTEM_LICENSE
    ULong dates[kFolderCount] = { 1, 1 };
#else
    ULong dates[kFolderCount];
#endif
    unsigned char changed;
    unsigned char created;
    FTFileInfo info;
    char fileName[kTextSize];
#if NOVA_VER > 10006
    ULong i;
#endif

#if !SYSTEM_LICENSE && NOVA_VER > 10006
    dates[0] = gLicenseFileReset;
#endif
    changed = 0;
    created = 0;
    StringCopySafe(fileName, gPrivateProductName, kTextSize);
    StringAppendSafe(fileName, kLicenseSuffix, kTextSize);
#if NOVA_VER <= 10006
    err = FT_FileGetFlags(kFolderUserData, fileName, 0, 0);
    if (err == 0) {
        err = FT_FileGetFlags(kFolderUserData, fileName, &info, 0);
        if (err == 0)
            date = info.modified;
    }
    err = 0;

    if (gRT3_LicenseHdl != 0 && gRT3_LicenseMod != date) {
#else
    for (i = 0; i < kFolderCount; i++) {
        if ((err = FT_FileGetFlags(gRT3_LicensePaths[i], fileName, 0, 0)) == 0) {
            if ((err = FT_FileGetFlags(gRT3_LicensePaths[i], fileName, &info, 0)) == 0)
                dates[i] = info.modified;
        }
        if (dates[i] != gRT3_LicenseDates[i])
            changed = 1;
    }
    err = 0;

    if (gRT3_LicenseHdl != 0 && changed) {
#endif
        IndirectDeallocate((void **)gRT3_LicenseHdl);
        gRT3_LicenseHdl = 0;
    }
    if (gRT3_LicenseHdl == 0) {
#if NOVA_VER <= 10006
        gRT3_LicenseMod = date;
#endif
#line 320
#if NOVA_VER <= 10010
        THROW_ERR(_RT3_LicenseLoad(&gRT3_LicenseHdl, &created));
#else
        err = _RT3_LicenseLoad(&gRT3_LicenseHdl, &created, &gRT3_SystemWide);
        THROW_ERR(err);
#endif
        MemoryCopy(&gRT3_License, *gRT3_LicenseHdl, sizeof(RT3License));
#if NOVA_VER > 10006
        MemoryCopy(gRT3_LicenseDates, dates, sizeof(dates));
#endif
        changed = 1;
    }
    if (changed) {
        if (gRT3_License.name[0] != 0)
            RT3_FixLicenseName(gPrivateLicenseName, gRT3_License.name);
        else
#if NOVA_VER <= 10008
            StringCopy(gPrivateLicenseName, gDefaultLicenseName);
#else
            StringCopy(gPrivateLicenseName, gRT3_License.name);
#endif
        if (gRT3_License.copies > 0)
            StringFromNumber(gDisplayLicenseCopies, gRT3_License.copies);
        else
            StringCopy(gDisplayLicenseCopies, gDefaultLicenseCopies);
#if NOVA_VER > 10008
        *gRT3_IsRegisteredPtr2 = gRT3_License.copies > 0 ? 1 : 0;
#endif
        gMainHash = RT3_CalcMainHash(gPrivateProductName, gPrivateLicenseName, gRT3_License.copies);
        if (created) {
#if SYSTEM_LICENSE
            _RT3_LicenseSave(gRT3_LicenseHdl, 0, 0, 0);
            err = 0;
#elif NOVA_VER <= 10000
#line 348
            THROW_ERR_TEXT(_RT3_LicenseSave(gRT3_LicenseHdl, 0), "Unable to initialize the license file");
#else
            err = _RT3_LicenseSave(gRT3_LicenseHdl, 0, 0);
            TRACE_ERR(err);
            err = 0;
#endif
        }
    }
done:
    return err;
}

#line 367
static ULong _RT3_CalcProductHash(void)
{
    int32_t err = 0;
    const char *p = gPrivateProductName;
    ULong hash;
    unsigned char c;

    ASSERT(*p != 0);
    hash = 0;
    while ((c = *(unsigned char *)p) != 0) {
        hash = (hash << 2) ^ (hash >> 29) ^ c;
        p++;
    }
    return hash;
}

// MAC: __RT3_CalcHashedStamp i386 0x000d1b82 ppc 0x000dd750
static ULong _RT3_CalcHashedStamp(void)
{
#if NOVA_VER > 10000
    int32_t err = 0;
#endif
#if NOVA_VER <= 10006
    ULong stamp = TimerGetSeconds() ^ _RT3_CalcProductHash();
#else
    ULong stamp = TimerGetUTCSeconds() ^ _RT3_CalcProductHash();
#endif

    if (stamp == 0)
        stamp = 1;
    return stamp;
}

// MAC: __RT3_CalcLoginHash i386 0x000d10c6 ppc 0x000dca44
#if NOVA_VER > 10006
static ULong _RT3_CalcLoginHash(void)
{
#if TARGET_API_MAC_CARBON && NOVA_VER <= 10010
    typedef uint32_t (*GetUidProc)(void);
    typedef char **(*GetPwUidProc)(uint32_t);
#endif
    int32_t err = 0;
    char *name = 0;
    ULong hash = 0;
#if NOVA_VER > 10010
    struct passwd *pw = getpwuid(getuid());

    if (pw != 0)
        name = pw->pw_name;
#elif TARGET_API_MAC_CARBON
    GetUidProc getUid;
    GetPwUidProc getPwUid;
    char **pw;

    if (SystemMacOSXOrLater()) {
        getUid = _MacOSLoadMachOSymbol(CFSTR("System.framework"), CFSTR("getuid"));
        getPwUid = _MacOSLoadMachOSymbol(CFSTR("System.framework"), CFSTR("getpwuid"));
        if (getUid != 0 && getPwUid != 0) {
            pw = getPwUid(getUid());
            if (pw != 0)
                name = *pw; /* pw_name */
        }
    }
#elif !TARGET_OS_MAC
    char user[kTextSize] = { 0 };
    ULong size = kTextSize;

    if (GetUserNameA(user, &size))
        name = user;
#endif
    if (name != 0) {
        hash = MemoryChecksum(name, StringGetLength(name));
        if (hash == 0)
            hash = 0xffffffff;
    }
    return hash;
}
#endif

// MAC: __RT3_CalcIdentifier i386 0x000d1bcf ppc 0x000dd7bc
#line 392
static ULong _RT3_CalcIdentifier(void *folder)
{
    int32_t err = 0;
    ULong hash = 0;
    FTFileInfo info;

    hash = _RT3_CalcProductHash();
    if (folder != 0) {
        THROW_ERR(FT_FileGetFlags((int32_t)folder, 0, &info, 0));
        hash ^= info.created;
    }
    if (hash == 0)
        hash = 0xffffffff;
done:
    return hash;
}

#if TARGET_OS_MAC && NOVA_VER <= 10003
#include "../runtime/rt3badness.inc"
#endif

// FUNCTION: EVNOVA 0x004d4ba0
// MAC: __RT3_ReadLogEntry i386 0x000d2a24 ppc 0x000ddc34
static int32_t _RT3_ReadLogEntry(RT3LogEntry *entry)
{
    int32_t err = 0;
#if NOVA_VER > 10010
    unsigned char fromPrefs = 0;
#endif
#if TARGET_OS_MAC
    ULong i;
    ULong size;
    FTFileInfo info;
    RT3LogName name = { kLogName };
#else
    HKEY key = 0;
    char keyName[kTextSize] = kLogKeyName;
    char valueName[kTextSize] = kLogValueName;
#endif
    char product[kTextSize];
#if NOVA_VER > 10000
    unsigned char tampered = 0;
#endif
    unsigned char reset = 0;
    void **log = 0;
#if !TARGET_OS_MAC
    ULong i;
    ULong size;
#endif

#line 481
    ASSERT(entry != 0);
#if TARGET_OS_MAC
    for (i = 0; name.text[i] != 0; i++)
        name.text[i] ^= 0x7a - i * 3;

    err = FT_FileLoad(kFolderUserData, name.text, kLogMaxSize, 0, &log);
#line 508
    TRACE_IF_TEXT(err != 0 && err != kFTErrFileNotFound, err, 0);
#if NOVA_VER > 10010
    if (err == kFTErrFileNotFound || IndirectGetSize(log) < 8) {
        if (log != 0) {
            IndirectDeallocate(log);
            log = 0;
        }
        err = _RT3_LoadCFPrefs(&log, CFSTR("com.ambrosiasw"), CFSTR("RT3"));
        if (log != 0)
            fromPrefs = 1;
    }
#endif
#else
    for (i = 0; keyName[i] != 0; i++)
        keyName[i] ^= i * 3 + 33;
    for (i = 0; valueName[i] != 0; i++)
        valueName[i] ^= i * 3 + 33;

#if NOVA_VER <= 10006
    TRACE_ERR(RegCreateKeyExA(HKEY_CURRENT_USER, keyName, 0, "", 0, KEY_ALL_ACCESS, 0, &key, 0));
#else
    TRACE_ERR(RegOpenKeyExA(HKEY_CURRENT_USER, keyName, 0, KEY_READ, &key));
#endif
    if (err == 0)
        TRACE_ERR(RegQueryValueExA(key, valueName, 0, 0, 0, &size));
    if (err == 0) {
        TRACE_IF((log = IndirectAllocate(size)) == 0, kATErrNoMemory);
    }
    if (err == 0)
        TRACE_ERR(RegQueryValueExA(key, valueName, 0, 0, *log, &size));
#endif
    if (err == 0) {
        err = IndirectDecompress(log, kTagZlib, 0);
#line 513
        if (err != 0 && err != kATErrBadState)
            THROW_TEXT(err, 0);
        if (err == kATErrBadState)
            TRACE_MSG("Invalid logfile compression");
    }

    if (err == 0) {
        size = IndirectGetSize(log) / sizeof(RT3LogEntry);
        for (i = 0; i < size; i++) {
            StringCopySafe(product, ((RT3LogEntry *)*log)[i].product, kTextSize);
            if (StringCompare(gPrivateProductName, product) == 0)
                break;
        }
        if (i == size) {
            reset = 1;
        } else {
            *entry = ((RT3LogEntry *)*log)[i];
#if NOVA_VER > 10010
            _RT3_LogInfoSwap(entry);
#endif
        }
        IndirectDeallocate(log);
        log = 0;
#if TARGET_OS_MAC
        if (FT_FileGetFlags(kFolderUserData, name.text, &info, 0) == 0 && !reset && info.flags[kFTInfoHidden] == 0) {
            info.flags[kFTInfoReadable] = 1;
            info.flags[kFTInfoWritable] = 1;
            info.flags[kFTInfoHidden] = 1;
            FT_FileSetFlags(kFolderUserData, name.text, &info);
        }
#endif
#if NOVA_VER > 10000
    } else if (err == kFTErrPermission) {
        err = 0;
        tampered = 1;
#endif
    } else {
        err = 0;
        reset = 1;
    }

#if NOVA_VER > 10010
    if (fromPrefs) {
        TRACE_ERR(_RT3_WriteLogEntry(entry));
        switch (err) {
        case kFTErrPermission:
        case kFTErrBusy:
        case kFTErrIsFolder:
            err = 0;
            tampered = 1;
            break;
        default:
            goto done;
        }
    } else
#endif
    if (reset) {
        StringCopySafe(entry->product, gPrivateProductName, sizeof(entry->product));
#if NOVA_VER <= 10006
        entry->firstLaunch = TimerGetSeconds();
#else
        entry->firstLaunch = TimerGetUTCSeconds();
#endif
        entry->secondsUsed = 0;
        entry->launches = 0;
#if NOVA_VER > 10006
        if (entry->firstLaunch > gSavedWhenFirstRun)
            entry->firstLaunch = gSavedWhenFirstRun;
        if (entry->launches < gSavedNumLaunches)
            entry->launches = gSavedNumLaunches;
        if (entry->secondsUsed < gSavedUsageClock)
            entry->secondsUsed = gSavedUsageClock;
#endif
        entry->closeStamp = 0;
        entry->saveStamp = 0;
        entry->reserved[0] = 0;
        entry->reserved[1] = 0;
#line 570
#if NOVA_VER <= 10010
        THROW_ERR(_RT3_WriteLogEntry(entry));
#if NOVA_VER > 10000
    } else if (tampered) {
#endif
#else
        TRACE_ERR(_RT3_WriteLogEntry(entry));
        switch (err) {
        case kFTErrPermission:
        case kFTErrBusy:
        case kFTErrIsFolder:
            err = 0;
            tampered = 1;
            break;
        default:
            goto done;
        }
    }
    if (tampered) {
#endif
#if NOVA_VER > 10000
        StringCopySafe(entry->product, gPrivateProductName, sizeof(entry->product));
#if NOVA_VER <= 10006
        entry->firstLaunch = TimerGetSeconds() - kTamperedAge;
#else
        entry->firstLaunch = TimerGetUTCSeconds() - kTamperedAge;
#endif
        entry->secondsUsed = kTamperedSeconds;
        entry->launches = kTamperedLaunches;
        entry->closeStamp = 0;
        entry->saveStamp = 0;
        entry->reserved[0] = 0;
        entry->reserved[1] = 0;
#endif
#if NOVA_VER > 10006
    } else {
        if (gSavedWhenFirstRun > entry->firstLaunch)
            gSavedWhenFirstRun = entry->firstLaunch;
        if (gSavedNumLaunches < entry->launches)
            gSavedNumLaunches = entry->launches;
        if (gSavedUsageClock < entry->secondsUsed)
            gSavedUsageClock = entry->secondsUsed;
#endif
    }
done:
#if !TARGET_OS_MAC
    if (key != 0)
        RegCloseKey(key);
#endif
    if (log != 0)
        IndirectDeallocate(log);
    return err;
}

// FUNCTION: EVNOVA 0x004d4900
// MAC: __RT3_WriteLogEntry i386 0x000d1ea5 ppc 0x000dd850
static int32_t _RT3_WriteLogEntry(RT3LogEntry *entry)
{
    int32_t err = 0;
#if TARGET_OS_MAC
    int32_t folder = kFolderUserData;
    ULong i;
    ULong size;
    RT3LogName name = { kLogName };
    FTFileInfo info;
#else
    HKEY key = 0;
    char keyName[kTextSize] = kLogKeyName;
    char valueName[kTextSize] = kLogValueName;
#endif
    char product[kTextSize];
    void **log = 0;
#if !TARGET_OS_MAC
    ULong i;
    ULong size;
#endif

#line 605
    ASSERT(entry != 0);
#if NOVA_VER > 10010
    _RT3_LogInfoSwap(entry);
#endif
#if TARGET_OS_MAC
    for (i = 0; name.text[i] != 0; i++)
        name.text[i] ^= 0x7a - i * 3;

    err = FT_FileLoad(kFolderUserData, name.text, kLogMaxSize, 0, &log);
#line 632
    TRACE_IF_TEXT(err != 0 && err != kFTErrFileNotFound, err, 0);
#if NOVA_VER > 10010
    if (err == kFTErrFileNotFound || IndirectGetSize(log) < 8) {
        if (log != 0) {
            IndirectDeallocate(log);
            log = 0;
        }
        err = _RT3_LoadCFPrefs(&log, CFSTR("com.ambrosiasw"), CFSTR("RT3"));
    }
#endif
#else
    for (i = 0; keyName[i] != 0; i++)
        keyName[i] ^= i * 3 + 33;
    for (i = 0; valueName[i] != 0; i++)
        valueName[i] ^= i * 3 + 33;

    TRACE_ERR(RegCreateKeyExA(HKEY_CURRENT_USER, keyName, 0, "", 0, KEY_ALL_ACCESS, 0, &key, 0));
    if (err == 0)
        TRACE_ERR(RegQueryValueExA(key, valueName, 0, 0, 0, &size));
    if (err == 0) {
        TRACE_IF((log = IndirectAllocate(size)) == 0, kATErrNoMemory);
    }
    if (err == 0)
        TRACE_ERR(RegQueryValueExA(key, valueName, 0, 0, *log, &size));
#endif
    if (err == 0) {
        err = IndirectDecompress(log, kTagZlib, 0);
#line 637
        if (err != 0 && err != kATErrBadState)
            THROW_TEXT(err, 0);
        if (err == kATErrBadState)
            TRACE_MSG("Invalid logfile compression - overwriting");
    }

    if (err == 0) {
        size = IndirectGetSize(log) / sizeof(RT3LogEntry);
        for (i = 0; i < size; i++) {
            StringCopySafe(product, ((RT3LogEntry *)*log)[i].product, kTextSize);
            if (StringCompare(gPrivateProductName, product) == 0)
                break;
        }
        if (i == size) {

            THROW_ERR(IndirectAppendData(log, entry, sizeof(RT3LogEntry)));
        } else {
            ((RT3LogEntry *)*log)[i] = *entry;
        }
    } else {
        err = 0;

        THROW_IF((log = IndirectInitialize(entry, sizeof(RT3LogEntry))) == 0, kATErrNoMemory);
    }


    THROW_ERR(IndirectCompress(log, kTagZlib, 0));
#if NOVA_VER > 10010
    _RT3_SaveCFPrefs(log, CFSTR("com.ambrosiasw"), CFSTR("RT3"));
#endif
#if TARGET_OS_MAC
#line 672
    THROW_ERR(FT_FileSave(kFolderUserData, name.text, 1, kLogType, kLogCreator, log));
#else
    if (err == 0)
        TRACE_ERR(RegSetValueExA(key, valueName, 0, REG_BINARY, *log, IndirectGetSize(log)));
#endif
#if NOVA_VER <= 10010
    IndirectDeallocate(log);
    log = 0;
#endif
#if TARGET_OS_MAC
    if (FT_FileGetFlags(kFolderUserData, name.text, &info, 0) == 0 && info.flags[kFTInfoHidden] == 0) {
        info.flags[kFTInfoReadable] = 1;
        info.flags[kFTInfoWritable] = 1;
        info.flags[kFTInfoHidden] = 1;
        FT_FileSetFlags(kFolderUserData, name.text, &info);
    }
#endif
done:
    if (log != 0)
        IndirectDeallocate(log);
#if !TARGET_OS_MAC
    if (key != 0) {
        RegFlushKey(key);
        RegCloseKey(key);
    }
#endif
#if NOVA_VER > 10010
    _RT3_LogInfoSwap(entry);
#endif
    return err;
}

#if NOVA_VER <= 10010
static int32_t _RT3_GetString(int32_t id, char *dst)
{
    int32_t err = 0;
#if TARGET_OS_MAC
    Handle h = 0;
#endif

#line 729
    ASSERT(dst != 0);


    ASSERT(id >= -0x8000 && id <= 0x7fff);
    dst[0] = 0;
#if TARGET_OS_MAC
#line 743
    THROW_IF_AS_TEXT((h = GetResource('STR ', id)) == 0, ResError(), kATErrBadState,
                     "Unable to load a necessary resource");
    P2CStringCopy(dst, (unsigned char *)*h);
#else
    THROW_IF_AS_TEXT(LoadStringA(GetModuleHandleA(0), id, dst, kTextSize) == 0, GetLastError(),
                     kATErrBadState, "Unable to load a necessary resource");
#endif
done:
#if TARGET_OS_MAC
    if (h != 0)
        ReleaseResource(h);
#endif
    return err;
}
#else
// MAC: __RT3_FSEventCallback i386 0x000d41fb ppc 0x000dece0
static void _RT3_FSEventCallback(void *stream, void *info, size_t count, void *paths, const void *flags,
                                 const void *ids)
{
    int32_t err = 0;

    THROW_ERR(_RT3_LicenseRefresh());
done:
    ;
}

// MAC: __RT3_InstallFSEventCallback i386 0x000d1159 ppc 0x000dcb34
int32_t _RT3_InstallFSEventCallback(void)
{
    CFStringRef paths[2] = { CFSTR(""), CFSTR("") };
    int32_t err = 0;
    CFArrayRef array = 0;
    FSRef folder;
    char path[1024];
    int32_t i;

    if (gMyFSEventStreamCreate == 0) {
        gMyFSEventStreamCreate = SystemLoadMachOSymbol(CFSTR("CoreServices.framework"),
                                                       CFSTR("FSEventStreamCreate"));
        THROW_IF(gMyFSEventStreamCreate == 0, kATErrUnsupported);
    }
    if (gMyFSEventStreamScheduleWithRunLoop == 0) {
        gMyFSEventStreamScheduleWithRunLoop =
            SystemLoadMachOSymbol(CFSTR("CoreServices.framework"), CFSTR("FSEventStreamScheduleWithRunLoop"));
        THROW_IF(gMyFSEventStreamScheduleWithRunLoop == 0, kATErrUnsupported);
    }
    if (gMyFSEventStreamStart == 0) {
        gMyFSEventStreamStart = SystemLoadMachOSymbol(CFSTR("CoreServices.framework"),
                                                      CFSTR("FSEventStreamStart"));
        THROW_IF(gMyFSEventStreamStart == 0, kATErrUnsupported);
    }
    if (gMyFSEventStreamStop == 0) {
        gMyFSEventStreamStop = SystemLoadMachOSymbol(CFSTR("CoreServices.framework"),
                                                     CFSTR("FSEventStreamStop"));
        THROW_IF(gMyFSEventStreamStop == 0, kATErrUnsupported);
    }
    if (gMyFSEventStreamInvalidate == 0) {
        gMyFSEventStreamInvalidate = SystemLoadMachOSymbol(CFSTR("CoreServices.framework"),
                                                           CFSTR("FSEventStreamInvalidate"));
        THROW_IF(gMyFSEventStreamInvalidate == 0, kATErrUnsupported);
    }
    if (gMyFSEventStreamRelease == 0) {
        gMyFSEventStreamRelease = SystemLoadMachOSymbol(CFSTR("CoreServices.framework"),
                                                        CFSTR("FSEventStreamRelease"));
        THROW_IF(gMyFSEventStreamRelease == 0, kATErrUnsupported);
    }
    if (gMyFSEventCallback == 0) {
        gMyFSEventCallback = SystemCreateMachOWrapper(_RT3_FSEventCallback);
        THROW_IF(gMyFSEventCallback == 0, kATErrNoMemory);
    }

    THROW_ERR(FSFindFolder(kUserDomain, kPreferencesFolderType, false, &folder));
    THROW_ERR(FSRefMakePath(&folder, (UInt8 *)path, sizeof(path)));
    paths[0] = CFStringCreateWithCString(0, path, kCFStringEncodingUTF8);
    THROW_IF(paths[0] == 0, kATErrNoMemory);
    THROW_ERR(FSFindFolder(kLocalDomain, kPreferencesFolderType, false, &folder));
    THROW_ERR(FSRefMakePath(&folder, (UInt8 *)path, sizeof(path)));
    paths[1] = CFStringCreateWithCString(0, path, kCFStringEncodingUTF8);
    THROW_IF(paths[1] == 0, kATErrNoMemory);
    array = CFArrayCreate(0, (const void **)paths, 2, 0);
    THROW_IF(array == 0, kATErrNoMemory);
    gRT3_FSEventStream = gMyFSEventStreamCreate(0, gMyFSEventCallback, 0, array,
                                                0xffffffffffffffffULL, 2.0, 0);
    THROW_IF(gRT3_FSEventStream == 0, kATErrNoMemory);
    gMyFSEventStreamScheduleWithRunLoop(gRT3_FSEventStream, CFRunLoopGetCurrent(), kCFRunLoopDefaultMode);
    gMyFSEventStreamStart(gRT3_FSEventStream);
done:
    for (i = 0; i < 2; i++) {
        if (paths[i] != 0)
            CFRelease(paths[i]);
    }
    if (array != 0)
        CFRelease(array);
    if (err != 0)
        _RT3_RemoveFSEventCallback();
    return err;
}

// MAC: __RT3_RemoveFSEventCallback i386 0x000d110b ppc 0x000dcaac
void _RT3_RemoveFSEventCallback(void)
{
    if (gRT3_FSEventStream != 0) {
        gMyFSEventStreamStop(gRT3_FSEventStream);
        gMyFSEventStreamInvalidate(gRT3_FSEventStream);
        gMyFSEventStreamRelease(gRT3_FSEventStream);
        gRT3_FSEventStream = 0;
    }
}
#endif

#if TARGET_OS_MAC && NOVA_VER <= 10003
#define RT3_ONLY_DIALOG
#include "rt3nag.c"
#endif

// FUNCTION: EVNOVA 0x004d4740
// MAC: _RT3_Open i386 0x000d45df ppc 0x000dee9c
#line 1036
AT_FUNC int32_t RT3_Open(unsigned char tracked, unsigned short mode, const char *product,
                         const char *displayName)
{
    int32_t err = 0;

    ASSERT(product != 0);
    ASSERT(displayName != 0);
    if (gRT3_Open != 0)
        goto done;

    THROW_ERR_TEXT(PlatformOpen(), "Error opening Platform library");
    THROW_ERR_TEXT(FT_Open(), "Error opening File_Tool library");
#if TARGET_OS_MAC && NOVA_VER <= 10003
    THROW_ERR_TEXT(DT_Open(), "Error opening Draw_Tool library");
    THROW_ERR_TEXT(IT_Open(), "Error opening Interface_Tool library");
#endif
#if NOVA_VER <= 10010
#line 1055
    ASSERT_STATE(mode == kCodeVersion3);

    THROW_IF(mode != kCodeVersion3, kATErrBadState);
#else
    ASSERT_STATE(mode == kCodeVersion3 || mode == kCodeVersion3Digits);
    THROW_IF(mode != kCodeVersion3 && mode != kCodeVersion3Digits, kATErrBadState);
    RT3_InitTables();
#endif
    if (tracked) {
#if NOVA_VER > 10010
        StringCopySafe(gDefaultLicenseName, kStrUnlicensedName, kTextSize);
        StringCopySafe(gDefaultLicenseCopies, kStrUnlicensedCopies, kTextSize);
        StringCopySafe(gDefaultLicenseCode, kStrUnlicensedCopies, kTextSize);
#else
#line 1065
        THROW_ERR(_RT3_GetString(kStrUnlicensedName, gDefaultLicenseName));
        THROW_ERR(_RT3_GetString(kStrUnlicensedCopies, gDefaultLicenseCopies));
        THROW_ERR(_RT3_GetString(kStrReserved, gDefaultLicenseCode));
#endif
    }
    gRT3_CodeVersion = mode;
    StringCopy(gDisplayProductName, displayName);
    StringCopy(gDisplayLicenseCopies, gDefaultLicenseCopies);
    StringCopy(gPrivateProductName, product);
#if NOVA_VER <= 10008
    StringCopy(gPrivateLicenseName, gDefaultLicenseName);
#else
    MemoryClear(gPrivateLicenseName, kTextSize);
#endif
#if TARGET_OS_MAC && NOVA_VER <= 10003
    _RT3_TableInit();
#endif
    gLogStuff = tracked;
#if NOVA_VER > 10010
    gLicenseFileReset = 0;
#endif
    if (tracked)
#if NOVA_VER <= 10006
        gRT3_StartupTime = TimerGetSeconds();
#else
        gRT3_StartupTime = TimerGetElapsedSeconds();
#endif
#line 1084
    THROW_ERR(_RT3_ReadLogEntry(&gLogEntry));
    THROW_ERR(_RT3_LicenseRefresh());
#if NOVA_VER > 10010
    if (_RT3_InstallFSEventCallback() != 0)
        SystemSetIdleProc(RT3_Idle);
#endif
    gRT3_Open = 1;
done:
    return err;
}

// FUNCTION: EVNOVA 0x004d46e0
// MAC: _RT3_Idle i386 0x000d4194 ppc 0x000dec50
#line 1090
AT_FUNC void RT3_Idle(void)
{
    int32_t err = 0;
#if NOVA_VER > 10006
    static ULong lastCheck;
    ULong elapsed;
#endif

    if (gRT3_Open != 0) {
#if NOVA_VER > 10006
        elapsed = TimerGetTicks() - lastCheck;
        if (lastCheck == 0 || elapsed > TimerGetTickRate() * 2)
#endif
        {
            TRACE_ERR(_RT3_LicenseRefresh());
#if NOVA_VER > 10008
            lastCheck = TimerGetTicks();
#endif
        }
#if NOVA_VER > 10008
#if TARGET_RT_BIG_ENDIAN
        *(ULong *)(gRT3_IsRegisteredPtr2 - 3) ^= lastCheck << 8;
#else
        *(ULong *)(gRT3_IsRegisteredPtr2 - 3) ^= lastCheck >> 8;
#endif
#endif
    }
}

// FUNCTION: EVNOVA 0x004d45c0
// MAC: _RT3_Close i386 0x000d44b5 ppc 0x000df044
AT_FUNC void RT3_Close(void)
{
    int32_t err = 0;

    if (gRT3_Open != 0) {
        if (gLogStuff != 0) {
#if NOVA_VER <= 10006
            gLogEntry.launches++;
            if (gRT3_StartupTime != 0)
                gLogEntry.secondsUsed += TimerGetSeconds() - gRT3_StartupTime;
#else
            TRACE_ERR(_RT3_ReadLogEntry(&gLogEntry));
            gLogEntry.launches++;
            gSavedNumLaunches++;
            if (gRT3_StartupTime != 0 && TimerGetElapsedSeconds() > gRT3_StartupTime) {
                gLogEntry.secondsUsed += TimerGetElapsedSeconds() - gRT3_StartupTime;
                gSavedUsageClock += TimerGetElapsedSeconds() - gRT3_StartupTime;
            }
#endif
#if NOVA_VER > 10000
#ifdef CEFIX /* F01.02-05: CE patched the function; this copy keeps the old code */
            if (gRT3_License.copies <= 0)
#else
            if (!RT3_GetLicenseCopies())
#endif
                gLogEntry.closeStamp = _RT3_CalcHashedStamp();
#endif
#line 1127
            TRACE_ERR(_RT3_WriteLogEntry(&gLogEntry));
        }
#if NOVA_VER > 10010
        _RT3_RemoveFSEventCallback();
#endif
#if NOVA_VER > 10008
        gRT3_IsRegisteredPtr1 = "";
#endif
        if (gRT3_LicenseHdl != 0) {
            IndirectDeallocate((void **)gRT3_LicenseHdl);
            gRT3_LicenseHdl = 0;
        }
#if NOVA_VER > 10008
        MemoryClear(gRT3_IsRegisteredPtr2, 1);
#endif
#if NOVA_VER > 10010
        MemoryClear(gRT3_LicenseDates, sizeof(gRT3_LicenseDates));
#endif
        gRT3_Open = 0;
    }
}

// MAC: _RT3_IsOpen i386 0x000d1505 ppc 0x000dcf00
unsigned char RT3_IsOpen(void)
{
    return gRT3_Open;
}

#if TARGET_OS_MAC && NOVA_VER <= 10003
#undef RT3_ONLY_DIALOG
#include "rt3nag.c"
#endif

// MAC: _RT3_IncNumLaunches i386 0x000d4480 ppc 0x000dee3c
#if NOVA_VER > 10006
void RT3_IncNumLaunches(void)
{
    int32_t err = 0;

    ASSERT_STATE(gRT3_Open);
    TRACE_ERR(_RT3_ReadLogEntry(&gLogEntry));
    gLogEntry.launches++;
    gSavedNumLaunches++;
    TRACE_ERR(_RT3_WriteLogEntry(&gLogEntry));
done:
    ;
}
#endif

/* an unlicensed copy takes this license when the file is on that disc */
static int32_t RT3_CDCheck(const char *volume, const char *file, const char *name, const char *code,
                           int32_t copies)
{
    int32_t err = 0;
    char path[kTextSize];
    struct FolderSpec **spec;
    FTFileInfo info;

    if (StringCompare(RT3_GetDisplayName(), gDefaultLicenseName) == 0) {
        StringCopy(path, "\\");
        StringAppend(path, volume);
        StringAppend(path, "\\");
        StringAppend(path, file);
        THROW_ERR(FT_PathCreate(0, path, &spec)); /* BUG: spec is never disposed */
        THROW_ERR(FT_FileGetFlags((int32_t)spec, 0, &info, 0));
#if SYSTEM_LICENSE
        THROW_ERR(RT3_SetLicenseInfo(name, code, copies, 0, 0, 0, 0));
#elif NOVA_VER > 10000
        THROW_ERR(RT3_SetLicenseInfo(name, code, copies, 0, 0, 0));
#else
        THROW_ERR(RT3_SetLicenseInfo(name, code, copies, 0, 0));
#endif
    }
done:
    return err;
}

// MAC: _RT3_EnableCrackDetection i386 0x000d4109 ppc 0x000debb0
#if NOVA_VER > 10008
void RT3_EnableCrackDetection(unsigned char enable)
{
    int32_t err = 0;

    ASSERT_STATE(gRT3_Open);
    if (enable) {
        gRT3_IsRegisteredPtr1 = "";
        MemoryClear(&gRT3_License, sizeof(RT3License));
        MemoryClear(gRT3_LicenseDates, sizeof(gRT3_LicenseDates));
        MemoryClear(gRT3_IsRegisteredPtr2, 1);
        MemoryClear(gPrivateLicenseName, kTextSize);
    } else {
        TRACE_ERR(_RT3_LicenseRefresh());
    }
done:
    ;
}
#endif

// MAC: _RT3_GetDisplayCode i386 0x000d1533 ppc 0x000dcf4c
char *RT3_GetDisplayCode(void)
{
    int32_t err = 0;
    char *result = 0;

    ASSERT_STATE(gRT3_Open);
    if (gRT3_License.code[0] != 0)
        result = gRT3_License.code;
    else
        result = gDefaultLicenseCode;
    return result;
}

// FUNCTION: EVNOVA 0x004d45a0
// MAC: _RT3_GetDisplayName i386 0x000d1517 ppc 0x000dcf1c
#line 1303
AT_FUNC char *RT3_GetDisplayName(void)
{
    int32_t err = 0;
    char *result = 0;

    ASSERT_STATE(gRT3_Open);
    if (gRT3_License.name[0] != 0)
        result = gRT3_License.name;
    else
#ifdef CEFIX /* F01.06 */
        result = "EV Nova Community";
#else
        result = gDefaultLicenseName;
#endif
    return result;
}

// MAC: _RT3_GetDisplayCopies i386 0x000d155b ppc 0x000dcf84
char *RT3_GetDisplayCopies(void)
{
    int32_t err = 0;
    char *result = 0;

    ASSERT_STATE(gRT3_Open);
    if (gRT3_License.copies > 0)
        result = StringFromNumber(gDisplayLicenseCopies, gRT3_License.copies);
    else
        result = StringCopy(gDisplayLicenseCopies, gDefaultLicenseCopies);
done:
    return result;
}

// FUNCTION: EVNOVA 0x004d4510
// MAC: _RT3_GetLicenseCode i386 0x000d15aa ppc 0x000dcfcc
#line 1345
AT_FUNC ULongLong RT3_GetLicenseCode(void)
{
    static ULongLong table[8] = { 0, 3, 5, 6, 9, 10, 12, 15 };
    int32_t err = 0;
    ULongLong code = 0;
    ULong tag;

    ASSERT_STATE(gRT3_Open);
    ASSERT_STATE(gMainHash != 0);
#if NOVA_VER <= 10008
    if (gRT3_License.code[0] != 0 && StringCompare(gRT3_License.code, gDefaultLicenseCode) != 0) {
#else
    if (gRT3_License.code[0] != 0) {
#endif
        RT3_LicenseTextToCode(gRT3_License.code, &code);
        tag = TimerGetMicroseconds() % 8;
        code = (code ^ gMainHash) | table[tag] << 60;
    } else {
        code = 0;
    }
    return code;
}

// FUNCTION: EVNOVA 0x004d4500
// MAC: _RT3_GetLicenseName i386 0x000d165a ppc 0x000dd08c
#line 1373
AT_FUNC char *RT3_GetLicenseName(void)
{
    int32_t err = 0;
    char *result = 0;

    ASSERT_STATE(gRT3_Open);
#if NOVA_VER <= 10008
    if (gRT3_License.name[0] != 0)
        RT3_FixLicenseName(gPrivateLicenseName, gRT3_License.name);
    else
        StringCopy(gPrivateLicenseName, gDefaultLicenseName);
#endif
    result = gPrivateLicenseName;
    return result;
}

// FUNCTION: EVNOVA 0x004d44e0
// MAC: _RT3_GetLicenseCopies i386 0x000d14e7 ppc 0x000dced0
#line 1395
AT_FUNC ULong RT3_GetLicenseCopies(void)
{
    int32_t err = 0;
    ULong copies = 0;

    ASSERT_STATE(gRT3_Open);
#ifdef CEFIX /* F01.02-05 */
    /* CE bug: the low byte alone becomes 1: a licence of 256 copies or
       more keeps a number above 1 */
    *(unsigned char *)&gRT3_License.copies = 1;
    return gRT3_License.copies;
#else
    if (gRT3_License.copies > 0)
        copies = gRT3_License.copies;
    else
        copies = 0;
    return copies;
#endif
}

// FUNCTION: EVNOVA 0x004d44c0
// MAC: _RT3_IsRegistered i386 0x000d166b ppc 0x000dd0a8
#line 1416
AT_FUNC ULong RT3_IsRegistered(void)
{
    int32_t err = 0;
    ULong result = 0;

    ASSERT_STATE(gRT3_Open);
    if (gRT3_License.copies > 0)
        result = 1 << gRT3_License.level;
    return result;
}

#if NOVA_VER > 10010
// MAC: _RT3_IsRetailLicense i386 0x000d1694 ppc 0x000dd0e0
unsigned char RT3_IsRetailLicense(void)
{
    int32_t err = 0;
    unsigned char result = 0;
    char name[kTextSize];

    ASSERT_STATE(gRT3_Open);
    RT3_FixLicenseName(name, gRT3_License.name);
    if (name[0] >= '0' && name[0] <= '9')
        result = 1;
    return result;
}

// MAC: _RT3_IsSystemLicense i386 0x000d16d7 ppc 0x000dd134
unsigned char RT3_IsSystemLicense(void)
{
    int32_t err = 0;
    unsigned char result = 0;

    ASSERT_STATE(gRT3_Open);
    result = gRT3_SystemWide;
    return result;
}

// MAC: _RT3_CanSetSystemLicense i386 0x000d16eb ppc 0x000dd154
AT_FUNC unsigned char RT3_CanSetSystemLicense(void)
{
    return SystemMacOSXOrLater() != 0;
}
#endif

// FUNCTION: EVNOVA 0x004d4480
// MAC: _RT3_GetDaysHad i386 0x000d1700 ppc 0x000dd17c
#line 1439
AT_FUNC ULong RT3_GetDaysHad(void)
{
    int32_t err = 0;
    ULong result = 0;
    ULong now;

    ASSERT_STATE(gRT3_Open);
#if NOVA_VER <= 10006
    now = TimerGetSeconds();
#else
    now = TimerGetUTCSeconds();
#endif
#if NOVA_VER > 10010
    if (gLicenseFileReset <= 1000)
        gLicenseFileReset = 0;
#endif
    if (now < gLogEntry.firstLaunch)
        result = kDefaultDaysHad;
    else
        result = (now - gLogEntry.firstLaunch) / kSecondsPerDay + 1;
    return result;
}

// FUNCTION: EVNOVA 0x004d4430
// MAC: _RT3_GetHoursUsed i386 0x000d1759 ppc 0x000dd1f8
#line 1462
AT_FUNC ULong RT3_GetHoursUsed(void)
{
    int32_t err = 0;
    ULong result = 0;
    ULong now;

    ASSERT_STATE(gRT3_Open);
#if NOVA_VER <= 10006
    now = TimerGetSeconds();
#else
    now = TimerGetElapsedSeconds();
#endif
    if (gRT3_StartupTime != 0)
        result = (gLogEntry.secondsUsed + now - gRT3_StartupTime) / kSecondsPerHour;
    else
        result = gLogEntry.secondsUsed / kSecondsPerHour;
    return result;
}

// FUNCTION: EVNOVA 0x004d4420
// MAC: _RT3_GetNumLaunches i386 0x000d17aa ppc 0x000dd280
#line 1486
AT_FUNC ULong RT3_GetNumLaunches(void)
{
    int32_t err = 0;
    ULong result = 0;

    ASSERT_STATE(gRT3_Open);
    result = gLogEntry.launches;
    return result;
}

#if NOVA_VER > 10010
// MAC: __RT3_IdleNetworkClock i386 0x000d17c1 ppc 0x000dd2a0
static void _RT3_IdleNetworkClock(void)
{
    char query[kTextSize];
    unsigned char due;
    ULong index;
    unsigned char gotResponse;
    int32_t i;
    char c;
    const unsigned char *src;

    if (gRT3_ClockCompleted != 0)
        return;
    i = 0;
    while (i < kClockServers && gRT3_ClockResponses[i] == 0)
        i++;
    if (i < kClockServers)
        gotResponse = 1;
    else
        gotResponse = 0;
    due = gRT3_ClockLastTick == 0;
    if (TimerGetTicks() - gRT3_ClockLastTick >= TimerGetTickRate())
        due = 1;
    if ((due && gRT3_ClockLastIndex == kClockServers) || gotResponse) {
        ClockQueryDispose();
        gRT3_ClockCompleted = TimerGetElapsedSeconds();
    } else if (due) {
        index = gRT3_ClockLastIndex;
        src = (const unsigned char *)gRT3_ClockStrings[index];
        for (i = 0; i < kTextSize && (query[i] = c = src[i]) != 0; i++)
            query[i] = c ^ ((i % 2) ? 0xa9 : 0xc5);
        ClockQueryServer(query, 0, 0, 0, &gRT3_ClockResponses[index], 0);
        gRT3_ClockLastTick = TimerGetTicks();
        gRT3_ClockLastIndex++;
    }
}

// MAC: _RT3_BeginNetworkClock i386 0x000d1919 ppc 0x000dd414
int32_t RT3_BeginNetworkClock(void)
{
    int32_t err = 0;

    THROW_IF(gRT3_Open == 0, kATErrBadState);
    if (NetworkStackGetActive(0)) {
        SystemSetIdleProc(_RT3_IdleNetworkClock);
        _RT3_IdleNetworkClock();
    }
done:
    return err;
}

// MAC: _RT3_GetNetworkClock i386 0x000d1963 ppc 0x000dd480
ULong RT3_GetNetworkClock(void)
{
    int32_t err = 0;
    ULong i;
    ULong ntp = 0;
    ULong seconds = 0;
    ULong result = 0;

    THROW_IF(gRT3_Open == 0, kATErrBadState);
    i = 0;
    while (i < kClockServers && gRT3_ClockResponses[i] == 0)
        i++;
    if (i < kClockServers) {
        seconds = TimerGetElapsedSeconds() - gRT3_ClockCompleted - TimerGetUTCOffset(0);
        ntp = (ULong)(gRT3_ClockResponses[i] >> 32) - kNTPToUnixSeconds;
        result = ntp + seconds;
    } else if (gRT3_ClockCompleted != 0) {
        result = TimerGetLocalSeconds();
    }
done:
    return result;
}

// MAC: _RT3_CheckLicenseName i386 0x000d19f0 ppc 0x000dd550
char *RT3_CheckLicenseName(const char *name)
{
    static char buffer[kTextSize];
    int32_t err = 0;
    char *result = 0;

    ASSERT_STATE(gRT3_CodeVersion != 0);
    if (name)
        RT3_FixLicenseName(buffer, name);
    if (buffer[0])
        result = buffer;
    return result;
}

// MAC: _RT3_CheckLicenseCode i386 0x000d1a2f ppc 0x000dd5b4
ULongLong RT3_CheckLicenseCode(const char *code)
{
    int32_t err = 0;
    ULongLong value = 0;
    ULong digits = 0;
    ULong i;
    char c;
    unsigned char idx;

    ASSERT(code != 0);
    ASSERT_STATE(gRT3_CodeVersion != 0);
    for (i = 0; (c = code[i], idx = c, c != 0); i++)
        if (gRT3_EightBitToFiveBitChars[idx] != kNoDigit)
            digits++;
    if (digits == kCodeDigits)
        RT3_LicenseTextToCode(code, &value);
    return value;
}

// MAC: __RT3_LoadCFPrefs i386 0x000d1a94 ppc 0x000dd64c
static int32_t _RT3_LoadCFPrefs(void ***handle, CFStringRef appID, CFStringRef key)
{
    int32_t err = 0;
    CFDictionaryRef dict;
    CFDataRef data = 0;

    THROW_IF(handle == 0, kATErrBadParameter);
    THROW_IF(appID == 0, kATErrBadParameter);
    THROW_IF(key == 0, kATErrBadParameter);
    *handle = 0;
    dict = CFPreferencesCopyValue(appID, kCFPreferencesAnyApplication, kCFPreferencesCurrentUser, /* BUG: never released */
                                  kCFPreferencesCurrentHost);
    THROW_IF(dict == 0 || !CFDictionaryGetValueIfPresent(dict, key, (const void **)&data)
             || CFDataGetBytePtr(data) == 0 || CFDataGetLength(data) == 0, kFTErrFileNotFound);
    THROW_IF((*handle = IndirectInitialize(CFDataGetBytePtr(data), CFDataGetLength(data))) == 0,
             kATErrNoMemory);
done:
    return err;
}

static void _RT3_SaveCFPrefs(void **handle, CFStringRef appID, CFStringRef key)
{
    unsigned char locked;
    CFMutableDictionaryRef dict;
    CFDataRef data;

    if (handle != 0) {
        locked = IndirectSetLock(handle, 1);
        data = CFDataCreate(0, *handle, IndirectGetSize(handle));
        if (!locked)
            IndirectSetLock(handle, 0);
        if (data != 0) {
            dict = CFDictionaryCreateMutable(0, 0, &kCFTypeDictionaryKeyCallBacks,
                                             &kCFTypeDictionaryValueCallBacks);
            if (dict != 0) {
                CFDictionarySetValue(dict, key, data);
                CFPreferencesSetValue(appID, dict, kCFPreferencesAnyApplication, kCFPreferencesCurrentUser,
                                      kCFPreferencesCurrentHost);
                CFPreferencesSynchronize(kCFPreferencesAnyApplication, kCFPreferencesCurrentUser,
                                         kCFPreferencesCurrentHost);
                CFRelease(dict);
            }
            CFRelease(data);
        }
    }
}
#endif

// MAC: _RT3_SetLicenseInfo i386 0x000d4205 ppc 0x000dece8
#if SYSTEM_LICENSE
AT_FUNC int32_t RT3_SetLicenseInfo(const char *name, const char *code, int32_t copies, ULong level, ULong key,
                                   ULong when, unsigned char systemWide)
#elif NOVA_VER > 10000
AT_FUNC int32_t RT3_SetLicenseInfo(const char *name, const char *code, int32_t copies, ULong level, ULong key,
                                   ULong when)
#else
AT_FUNC int32_t RT3_SetLicenseInfo(const char *name, const char *code, int32_t copies, ULong level, ULong key)
#endif
{
    int32_t err = 0;
    RT3License **license = 0;
    unsigned char created = 0;
    ULongLong value = 0;
    char text[kTextSize];

    ASSERT(name != 0);
    ASSERT(code != 0);
    THROW_IF(gRT3_Open == 0, kATErrBadState);
    RT3_LicenseTextToCode(code, &value);
    RT3_LicenseCodeToText(value, text);
#if NOVA_VER > 10010
    err = _RT3_LicenseLoad(&license, &created, 0);
    THROW_ERR(err);
#else
    THROW_ERR(_RT3_LicenseLoad(&license, &created));
#endif
    StringCopySafe((*license)->name, name, kTextSize);
    StringCopySafe((*license)->code, text, kTextSize);
    (*license)->copies = copies;
    (*license)->machine = _RT3_CalcIdentifier(0);
    (*license)->level = level;
#if NOVA_VER > 10006
    (*license)->user = _RT3_CalcLoginHash();
#endif
#if SYSTEM_LICENSE
    err = _RT3_LicenseSave(license, key, when, systemWide);
#elif NOVA_VER > 10000
    err = _RT3_LicenseSave(license, key, when);
#else
    err = _RT3_LicenseSave(license, key);
#endif
    THROW_ERR(err);
    TRACE_ERR(_RT3_LicenseRefresh());
done:
    if (license != 0)
        IndirectDeallocate((void **)license);
    return err;
}

#if NOVA_VER > 10010
// MAC: _RT3_CreateLicenseFile i386 0x000d4357 ppc 0x000df19c
int32_t RT3_CreateLicenseFile(const char *name, const char *code, int32_t copies, ULong level,
                              unsigned char systemWide)
{
    int32_t err = 0;
    char fixed[kTextSize];

    ASSERT(name != 0);
    ASSERT(code != 0);
    ASSERT(copies > 0);
    THROW_IF(gRT3_Open == 0, kATErrBadState);
    THROW_IF(RT3_CheckLicenseName(name) == 0, kATErrBadParameter);
    THROW_IF(RT3_CheckLicenseCode(code) == 0, kATErrBadParameter);
    RT3_FixLicenseName(fixed, name);
    if (fixed[0] >= '0' && fixed[0] <= '9')
        copies = 1;
    err = RT3_SetLicenseInfo(name, code, copies, level, 0, TimerGetUTCSeconds(), systemWide);
    THROW_ERR(err);
done:
    return err;
}

// MAC: _RT3_RenewLicenseCode i386 0x000d1c4a ppc 0x000df2e0
int32_t RT3_RenewLicenseCode(const char *name, const char *code, int32_t copies, char *newCode,
                             char *message)
{
    int32_t err = 0;
    char fixedName[kTextSize] = "";
    char codeText[kTextSize] = "";
    char copiesText[kTextSize] = "";
    char proxy[kTextSize] = "";
    ULongLong value2;

    ASSERT(name != 0);
    ASSERT(code != 0);
    ASSERT(copies != 0);
    ASSERT(newCode != 0);
    ASSERT(message != 0);
    THROW_IF(gRT3_Open == 0, kATErrBadState);
    *newCode = 0;
    *message = 0;
    THROW_IF(RT3_CheckLicenseName(name) == 0, kATErrBadParameter);
    THROW_IF(RT3_CheckLicenseCode(code) == 0, kATErrBadParameter);
    THROW_IF(copies == 0, kATErrBadParameter);
    RT3_LicenseTextToCode(code, &value2);
    RT3_LicenseCodeToText(value2, codeText);
    RT3_FixLicenseName(fixedName, name);
    StringFromNumber(copiesText, copies);
    THROW_IF(fixedName[0] >= '0' && fixedName[0] <= '9', kATErrBadParameter);
    TRACE_ERR(GetHTTPProxy(proxy, 0, 0));
    THROW_ERR(RenewLicenseTCP("register.ambrosiasw.com:80", proxy, gPrivateProductName, name, copiesText,
                              code, newCode, message));
    if (*newCode == 0)
        THROW(kATErrNoResult);
done:
    return err;
}
#endif

// MAC: _RT3_ResetLicenseInfo i386 0x000d408b ppc 0x000deb1c
int32_t RT3_ResetLicenseInfo(void)
{
    int32_t err = 0;
    RT3License **license = 0;

    THROW_IF(gRT3_Open == 0, kATErrBadState);
    THROW_IF((license = (RT3License **)IndirectAllocate(sizeof(RT3License))) == 0, kATErrNoMemory);
    MemoryClear(*license, sizeof(RT3License));
#if SYSTEM_LICENSE
    err = _RT3_LicenseSave(license, 0, 0, 0);
#elif NOVA_VER > 10000
    err = _RT3_LicenseSave(license, 0, 0);
#else
    err = _RT3_LicenseSave(license, 0);
#endif
    TRACE_ERR(err);
    TRACE_ERR(_RT3_LicenseRefresh());
done:
    if (license != 0)
        IndirectDeallocate((void **)license);
    return err;
}

#if TARGET_OS_MAC && NOVA_VER <= 10003
#undef RT3_ONLY_TABLES
#include "rt3_common.c"
#endif
