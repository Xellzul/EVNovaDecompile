/* RT3, the registration toolkit: the license file, the usage log (a hidden file), the license code */
#include <pwd.h>
#include "rt3_private.h"

#define kStrUnlicensedName   "NOT REGISTERED"
#define kStrUnlicensedCopies "N/A"
#define kLogGrace            (7 * kSecondsPerDay)
#define kLogStale            (28 * kSecondsPerDay)
#define kTamperedAge         (89 * kSecondsPerDay)
#define kTamperedSeconds     (100 * kSecondsPerHour)
#define kTamperedLaunches    100
#define kPortableMachine     0xa5a5a5a5
#define kLicenseSuffix       " License"
#define kLicenseType         'Alic'
#define kLicenseCreator      'Areg'
#define kLicenseMaxSize      20480
/* a license in the system's folder, for every login */
#define kFolderCount        2

/* the log's file name, ".DS_Store ", XORed on use */
#define kLogName    { 0x54, 0x33, 0x27, 0x2e, 0x3d, 0x1f, 0x07, 0x17, 0x07, 0x7f }
#define kLogType    '????'
#define kLogCreator '????'
#define kLogMaxSize 204800

typedef struct RT3LogName {
    char text[kTextSize];
} RT3LogName;

/* days the trial is taken to have run when the clock is before the first launch */
#define kDefaultDaysHad      90

#define kTamperMask       0x07bdfef7fbdfef78ULL
#define kClockServers     4
#define kNTPToUnixSeconds 2208988800UL

unsigned char gRT3_Open = 0;
RT3License **gRT3_LicenseHdl = 0;
unsigned long gRT3_LicensePaths[kFolderCount] = { kFolderUserData, kFolderShared };
unsigned long gRT3_LicenseDates[kFolderCount] = { 0, 0 };
unsigned long gRT3_StartupTime = 0;
unsigned long gSavedWhenFirstRun = 0xffffffff;                    /* earliest first launch */
unsigned long gSavedNumLaunches = 0;                              /* most launches seen */
unsigned long gSavedUsageClock = 0;                               /* most seconds seen */
unsigned long gLicenseFileReset = 0;
char *gRT3_IsRegisteredPtr3 = gRT3_License.code;
unsigned long gRT3_ClockLastTick = 0;
unsigned long gRT3_ClockLastIndex = 0;
unsigned long gRT3_ClockCompleted = 0;
/* the time servers' names, each byte XORed with 0xc5 (even positions) or 0xa9 (odd) */
char gRT3_ClockString0[] = "\xb1\xc0\xa8\xcc\xeb\xc8\xb5\xd9\xa9\xcc\xeb\xca\xaa\xc4";
char gRT3_ClockString1[] = "\xb1\xc0\xa8\xcc\xeb\xc7\xac\xda\xb1\x87\xa2\xc6\xb3";
char gRT3_ClockString2[] = "\xb0\xdd\xa6\xc7\xac\xda\xb1\x87\xa6\xc6\xa9\xc6\xb7\xc8\xa1\xc6\xeb\xcc\xa1\xdc";
char gRT3_ClockString3[] = "\xb1\xc0\xa6\xc2\xeb\xdc\xb6\xc7\xaa\x87\xab\xc8\xb3\xd0\xeb\xc4\xac\xc5";
char *gRT3_ClockStrings[kClockServers] = {
    gRT3_ClockString0, gRT3_ClockString1, gRT3_ClockString2, gRT3_ClockString3
};

RT3License gRT3_License;
char gDisplayProductName[kTextSize];
char gDisplayLicenseCopies[kTextSize];
char gPrivateProductName[kTextSize];
char gPrivateLicenseName[kTextSize];
char gDefaultLicenseName[kTextSize];
char gDefaultLicenseCode[kTextSize];
char gDefaultLicenseCopies[kTextSize];
RT3LogEntry gLogEntry;                           /* this product's log */
unsigned char gLogStuff;                         /* usage tracked */
unsigned long long gMainHash;
unsigned long long gRT3_ClockResponses[kClockServers];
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

static long _RT3_WriteLogEntry(RT3LogEntry *entry);
static long _RT3_ReadLogEntry(RT3LogEntry *entry);
static unsigned long _RT3_CalcLoginHash(void);
static long _RT3_LoadCFPrefs(void ***handle, CFStringRef appID, CFStringRef key);
static void _RT3_SaveCFPrefs(void **handle, CFStringRef appID, CFStringRef key);
void _RT3_RemoveFSEventCallback(void);

static unsigned long _RT3_CalcProductHash(void);
static unsigned long _RT3_CalcHashedStamp(void);
static unsigned long _RT3_CalcIdentifier(long folder);

// i386 0x000d0c76 ppc 0x000dca3c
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

// i386 0x000d0da2 ppc 0x000dca40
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

// i386 0x000d35eb ppc 0x000de2f8
static long _RT3_LicenseLoad(RT3License ***license, unsigned char *created, unsigned char *systemWide)
{
    long err = 0;
    RT3License **h = 0;
    unsigned char valid = 0;
    long folder = 0;
    unsigned long productHash = 0;
    RT3License **best = 0;
    long bestFolder = 0;
    char fileName[kTextSize];
    unsigned long machine;
    unsigned long hash;
    unsigned long pm;
    unsigned long user;
    unsigned long i;

    ASSERT(license != 0);
    ASSERT(created != 0);
    *license = 0;
    *created = 0;
    if (systemWide != 0)
        *systemWide = 0;
    productHash = _RT3_CalcProductHash();
    StringCopySafe(fileName, gPrivateProductName, kTextSize);
    StringAppendSafe(fileName, kLicenseSuffix, kTextSize);

    for (i = 0; i < kFolderCount; i++) {
        err = 0;
        valid = 1;
        err = FT_FileGetFlags(gRT3_LicensePaths[i], fileName, 0, 0);
        if (err == 0)
            /* BUG: the last folder's h is lost */
            err = FT_FileLoad(gRT3_LicensePaths[i], fileName, kLicenseMaxSize, 0, (void ***)&h);
        THROW_IF(err == kATErrNoMemory, err);
        if (err == 0) {
            err = IndirectDecompress((void **)h, kTagZlib, 0);
            if (err != 0 && err != kATErrBadState)
                THROW(err);
        }
        if (err != 0 || h == 0) {
            valid = 0;
        } else if (IndirectGetSize((void **)h) < sizeof(RT3License)) {
            valid = 0;
        } else if ((*h)->machine == 0) {
            valid = 0;
        } else {
            _RT3_LicenseSwap(h);
            machine = (*h)->machine;
            hash = _RT3_CalcIdentifier(gRT3_LicensePaths[i]);
            pm = productHash ^ kPortableMachine;
            if (machine != pm) {
                if (machine != hash) {
                    long diff = (machine ^ productHash) - (hash ^ productHash);

                    if (diff < 0)
                        diff *= -1;
                    if (diff > kSecondsPerDay || (diff % 15) * 60 != 0) /* BUG: seconds are compared: % (15 * 60) is meant */
                        valid = 0;
                }
            }
            if (valid && gRT3_LicensePaths[i] != kFolderShared && (*h)->user != 0) {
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
                bestFolder = gRT3_LicensePaths[i];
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

    if (gLogStuff != 0 && valid && (*h)->copies != 0)
        TRACE_ERR(_RT3_ReadLogEntry(&gLogEntry));
    if (gLogStuff != 0 && valid && (*h)->copies != 0) {
        unsigned long closeStamp = 0;
        unsigned long saveStamp = 0;
        unsigned long now;
        long sinceClose = 0;
        long sinceSave = 0;
        unsigned char renew = 0;

        closeStamp = gLogEntry.closeStamp;
        saveStamp = gLogEntry.saveStamp;
        now = TimerGetUTCSeconds();

        if (closeStamp != 0)
            closeStamp ^= productHash;
        if (saveStamp != 0)
            saveStamp ^= productHash;
        sinceClose = now - closeStamp;
        sinceSave = now - saveStamp;
        if (folder == kFolderShared && (closeStamp != 0 || saveStamp != 0)) {
            renew = 1;
        } else
        if (closeStamp != 0 && saveStamp != 0) {
            if (sinceClose >= 0 && sinceClose <= kLogGrace
                && (saveStamp + kSecondsPerDay < closeStamp || saveStamp > now))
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

    if (gLogStuff != 0 && valid && (*h)->copies != 0 && gLogEntry.launches != 0
        && gLogEntry.launches % 3 == 0) {
        unsigned long long code;

        RT3_LicenseTextToCode((*h)->code, &code);
        valid = ((gLogEntry.tamper[0] ^ code) & kTamperMask) != 0
                && ((gLogEntry.tamper[1] ^ code) & kTamperMask) != 0;
    }

    if (!valid) {
        if (h == 0) {
            THROW_IF((h = (RT3License **)IndirectAllocate(sizeof(RT3License))) == 0, kATErrNoMemory);
        } else {
            THROW_ERR(IndirectSetSize((void **)h, sizeof(RT3License)));
        }
        MemoryClear(*h, sizeof(RT3License));
        (*h)->copies = 0;
        (*h)->level = 0;
        (*h)->user = 0;
        *created = 1;
    }
done:
    if (err != 0 && h != 0) {
        IndirectDeallocate((void **)h);
        h = 0;
    }
    if (h != 0) {
        *license = h;
        if (systemWide != 0 && folder == kFolderShared)
            *systemWide = 1;
        IndirectSetLock((void **)h, 1);
        gRT3_IsRegisteredPtr1 = *h;
    }
    return err;
}

// i386 0x000d3240 ppc 0x000de0a4
static long _RT3_LicenseSave(RT3License **license, unsigned long key, unsigned long when, unsigned char systemWide)
{
    long err = 0;
    unsigned char licensed = 0;
    long skew = 0;
    long folder = kFolderUserData;
    RT3License **copy = 0;
    char fileName[kTextSize];

    ASSERT(license != 0);
    StringCopySafe(fileName, gPrivateProductName, kTextSize);
    StringAppendSafe(fileName, kLicenseSuffix, kTextSize);
    licensed = (*license)->copies ? true : false;
    if (systemWide)
        folder = kFolderShared;
    THROW_IF((copy = (RT3License **)IndirectDuplicate((void **)license)) == 0, kATErrNoMemory);

    if (key != 0)
        (*copy)->machine = key ^ _RT3_CalcProductHash();
    else
        (*copy)->machine = _RT3_CalcIdentifier(folder);
    if (key != 0)
        (*copy)->user = 0;
    else if (systemWide)
        (*copy)->user = 0;
    else
        (*copy)->user = _RT3_CalcLoginHash();

    _RT3_LicenseSwap(copy);
    THROW_ERR(IndirectCompress((void **)copy, kTagZlib, 0));
    if (systemWide && !SystemRunningAsAdmin()) {
        char *path;

        IndirectSetLock((void **)copy, 1);
        path = GetPathToSystemPreferences(fileName);
        THROW_IF(path == 0, kATErrNoMemory);
        THROW_ERR(WriteToFileAsSuperUser(path, *copy, IndirectGetSize((void **)copy)));
    } else
        THROW_ERR(FT_FileSave(folder, fileName, 1, kLicenseType, kLicenseCreator, (void **)copy));
    gLicenseFileReset++;
    gRT3_LicenseDates[0] = 0;

    TRACE_ERR(_RT3_ReadLogEntry(&gLogEntry));
    skew = when - TimerGetUTCSeconds();
    if (systemWide) {
        gLogEntry.saveStamp = 0;
        gLogEntry.closeStamp = 0;
    } else
    if (skew >= -kSecondsPerDay && skew < kSecondsPerDay) {
        gLogEntry.closeStamp = gLogEntry.saveStamp = 0;
    } else {
        gLogEntry.saveStamp = licensed ? _RT3_CalcHashedStamp() : 0;
    }
    TRACE_ERR(_RT3_WriteLogEntry(&gLogEntry));
    if (err != 0)
        err = 0;
done:
    if (copy != 0)
        IndirectDeallocate((void **)copy);
    return err;
}

// i386 0x000d3dc4 ppc 0x000de8dc
static long _RT3_LicenseRefresh(void)
{
    OSStatus err = 0;
    unsigned long dates[kFolderCount] = { 1, 1 };
    unsigned char changed;
    unsigned char created;
    FTFileInfo info;
    char fileName[kTextSize];
    unsigned long i;

    changed = 0;
    created = 0;
    StringCopySafe(fileName, gPrivateProductName, kTextSize);
    StringAppendSafe(fileName, kLicenseSuffix, kTextSize);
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
        IndirectDeallocate((void **)gRT3_LicenseHdl);
        gRT3_LicenseHdl = 0;
    }
    if (gRT3_LicenseHdl == 0) {
        err = _RT3_LicenseLoad(&gRT3_LicenseHdl, &created, &gRT3_SystemWide);
        THROW_ERR(err);
        MemoryCopy(&gRT3_License, *gRT3_LicenseHdl, sizeof(RT3License));
        MemoryCopy(gRT3_LicenseDates, dates, sizeof(dates));
        changed = 1;
    }
    if (changed) {
        if (gRT3_License.name[0] != 0)
            RT3_FixLicenseName(gPrivateLicenseName, gRT3_License.name);
        else
            StringCopy(gPrivateLicenseName, gRT3_License.name);
        if (gRT3_License.copies > 0)
            StringFromNumber(gDisplayLicenseCopies, gRT3_License.copies);
        else
            StringCopy(gDisplayLicenseCopies, gDefaultLicenseCopies);
        *gRT3_IsRegisteredPtr2 = gRT3_License.copies > 0 ? 1 : 0;
        gMainHash = RT3_CalcMainHash(gPrivateProductName, gPrivateLicenseName, gRT3_License.copies);
        if (created) {
            _RT3_LicenseSave(gRT3_LicenseHdl, 0, 0, 0);
            err = 0;
        }
    }
done:
    return err;
}

static unsigned long _RT3_CalcProductHash(void)
{
    long err = 0;
    const char *p = gPrivateProductName;
    unsigned long hash;
    unsigned char c;

    ASSERT(*p != 0);
    hash = 0;
    while ((c = *(unsigned char *)p) != 0) {
        hash = (hash << 2) ^ (hash >> 29) ^ c;
        p++;
    }
    return hash;
}

// i386 0x000d1b82 ppc 0x000dd750
static unsigned long _RT3_CalcHashedStamp(void)
{
    long err = 0;
    unsigned long stamp = TimerGetUTCSeconds() ^ _RT3_CalcProductHash();

    if (stamp == 0)
        stamp = 1;
    return stamp;
}

// i386 0x000d10c6 ppc 0x000dca44
static unsigned long _RT3_CalcLoginHash(void)
{
    long err = 0;
    char *name = 0;
    unsigned long hash = 0;
    struct passwd *pw = getpwuid(getuid());

    if (pw != 0)
        name = pw->pw_name;
    if (name != 0) {
        hash = MemoryChecksum(name, StringGetLength(name));
        if (hash == 0)
            hash = 0xffffffff;
    }
    return hash;
}

// i386 0x000d1bcf ppc 0x000dd7bc
static unsigned long _RT3_CalcIdentifier(long folder)
{
    long err = 0;
    unsigned long hash = 0;
    FTFileInfo info;

    hash = _RT3_CalcProductHash();
    if (folder != 0) {
        THROW_ERR(FT_FileGetFlags(folder, 0, &info, 0));
        hash ^= info.created;
    }
    if (hash == 0)
        hash = 0xffffffff;
done:
    return hash;
}

// i386 0x000d2a24 ppc 0x000ddc34
static long _RT3_ReadLogEntry(RT3LogEntry *entry)
{
    long err = 0;
    unsigned char fromPrefs = 0;
    unsigned long i;
    unsigned long size;
    FTFileInfo info;
    RT3LogName name = { kLogName };
    char product[kTextSize];
    unsigned char tampered = 0;
    unsigned char reset = 0;
    void **log = 0;

    ASSERT(entry != 0);
    for (i = 0; name.text[i] != 0; i++)
        name.text[i] ^= 0x7a - i * 3;

    err = FT_FileLoad(kFolderUserData, name.text, kLogMaxSize, 0, &log);
    TRACE_IF(err != 0 && err != kFTErrFileNotFound, err);
    if (err == kFTErrFileNotFound || IndirectGetSize(log) < 8) {
        if (log != 0) {
            IndirectDeallocate(log);
            log = 0;
        }
        err = _RT3_LoadCFPrefs(&log, CFSTR("com.ambrosiasw"), CFSTR("RT3"));
        if (log != 0)
            fromPrefs = 1;
    }
    if (err == 0) {
        err = IndirectDecompress(log, kTagZlib, 0);
        if (err != 0 && err != kATErrBadState)
            THROW(err);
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
            _RT3_LogInfoSwap(entry);
        }
        IndirectDeallocate(log);
        log = 0;
        if (FT_FileGetFlags(kFolderUserData, name.text, &info, 0) == 0 && !reset && info.flags[kFTInfoHidden] == 0) {
            info.flags[kFTInfoReadable] = 1;
            info.flags[kFTInfoWritable] = 1;
            info.flags[kFTInfoHidden] = 1;
            FT_FileSetFlags(kFolderUserData, name.text, &info);
        }
    } else if (err == kFTErrPermission) {
        err = 0;
        tampered = 1;
    } else {
        err = 0;
        reset = 1;
    }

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
    if (reset) {
        StringCopySafe(entry->product, gPrivateProductName, sizeof(entry->product));
        entry->firstLaunch = TimerGetUTCSeconds();
        entry->secondsUsed = 0;
        entry->launches = 0;
        if (entry->firstLaunch > gSavedWhenFirstRun)
            entry->firstLaunch = gSavedWhenFirstRun;
        if (entry->launches < gSavedNumLaunches)
            entry->launches = gSavedNumLaunches;
        if (entry->secondsUsed < gSavedUsageClock)
            entry->secondsUsed = gSavedUsageClock;
        entry->closeStamp = 0;
        entry->saveStamp = 0;
        entry->reserved[0] = 0;
        entry->reserved[1] = 0;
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
        StringCopySafe(entry->product, gPrivateProductName, sizeof(entry->product));
        entry->firstLaunch = TimerGetUTCSeconds() - kTamperedAge;
        entry->secondsUsed = kTamperedSeconds;
        entry->launches = kTamperedLaunches;
        entry->closeStamp = 0;
        entry->saveStamp = 0;
        entry->reserved[0] = 0;
        entry->reserved[1] = 0;
    } else {
        if (gSavedWhenFirstRun > entry->firstLaunch)
            gSavedWhenFirstRun = entry->firstLaunch;
        if (gSavedNumLaunches < entry->launches)
            gSavedNumLaunches = entry->launches;
        if (gSavedUsageClock < entry->secondsUsed)
            gSavedUsageClock = entry->secondsUsed;
    }
done:
    if (log != 0)
        IndirectDeallocate(log);
    return err;
}

// i386 0x000d1ea5 ppc 0x000dd850
static long _RT3_WriteLogEntry(RT3LogEntry *entry)
{
    long err = 0;
    long folder = kFolderUserData;
    unsigned long i;
    unsigned long size;
    RT3LogName name = { kLogName };
    FTFileInfo info;
    char product[kTextSize];
    void **log = 0;

    ASSERT(entry != 0);
    _RT3_LogInfoSwap(entry);
    for (i = 0; name.text[i] != 0; i++)
        name.text[i] ^= 0x7a - i * 3;

    err = FT_FileLoad(kFolderUserData, name.text, kLogMaxSize, 0, &log);
    TRACE_IF(err != 0 && err != kFTErrFileNotFound, err);
    if (err == kFTErrFileNotFound || IndirectGetSize(log) < 8) {
        if (log != 0) {
            IndirectDeallocate(log);
            log = 0;
        }
        err = _RT3_LoadCFPrefs(&log, CFSTR("com.ambrosiasw"), CFSTR("RT3"));
    }
    if (err == 0) {
        err = IndirectDecompress(log, kTagZlib, 0);
        if (err != 0 && err != kATErrBadState)
            THROW(err);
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
    _RT3_SaveCFPrefs(log, CFSTR("com.ambrosiasw"), CFSTR("RT3"));
    THROW_ERR(FT_FileSave(kFolderUserData, name.text, 1, kLogType, kLogCreator, log));
    if (FT_FileGetFlags(kFolderUserData, name.text, &info, 0) == 0 && info.flags[kFTInfoHidden] == 0) {
        info.flags[kFTInfoReadable] = 1;
        info.flags[kFTInfoWritable] = 1;
        info.flags[kFTInfoHidden] = 1;
        FT_FileSetFlags(kFolderUserData, name.text, &info);
    }
done:
    if (log != 0)
        IndirectDeallocate(log);
    _RT3_LogInfoSwap(entry);
    return err;
}

// i386 0x000d41fb ppc 0x000dece0
static void _RT3_FSEventCallback(void *stream, void *info, size_t count, void *paths, const void *flags,
                                 const void *ids)
{
    long err = 0;

    THROW_ERR(_RT3_LicenseRefresh());
done:
    ;
}

// i386 0x000d1159 ppc 0x000dcb34
long _RT3_InstallFSEventCallback(void)
{
    CFStringRef paths[2] = { CFSTR(""), CFSTR("") };
    long err = 0;
    CFArrayRef array = 0;
    FSRef folder;
    char path[1024];
    long i;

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

// i386 0x000d110b ppc 0x000dcaac
void _RT3_RemoveFSEventCallback(void)
{
    if (gRT3_FSEventStream != 0) {
        gMyFSEventStreamStop(gRT3_FSEventStream);
        gMyFSEventStreamInvalidate(gRT3_FSEventStream);
        gMyFSEventStreamRelease(gRT3_FSEventStream);
        gRT3_FSEventStream = 0;
    }
}

// i386 0x000d45df ppc 0x000dee9c
long RT3_Open(unsigned char tracked, unsigned short mode, const char *product,
                         const char *displayName)
{
    long err = 0;

    ASSERT(product != 0);
    ASSERT(displayName != 0);
    if (gRT3_Open != 0)
        goto done;

    THROW_ERR(PlatformOpen());
    THROW_ERR(FT_Open());
    ASSERT(mode == kCodeVersion3 || mode == kCodeVersion3Digits);
    THROW_IF(mode != kCodeVersion3 && mode != kCodeVersion3Digits, kATErrBadState);
    RT3_InitTables();
    if (tracked) {
        StringCopySafe(gDefaultLicenseName, kStrUnlicensedName, kTextSize);
        StringCopySafe(gDefaultLicenseCopies, kStrUnlicensedCopies, kTextSize);
        StringCopySafe(gDefaultLicenseCode, kStrUnlicensedCopies, kTextSize);
    }
    gRT3_CodeVersion = mode;
    StringCopy(gDisplayProductName, displayName);
    StringCopy(gDisplayLicenseCopies, gDefaultLicenseCopies);
    StringCopy(gPrivateProductName, product);
    MemoryClear(gPrivateLicenseName, kTextSize);
    gLogStuff = tracked;
    gLicenseFileReset = 0;
    if (tracked)
        gRT3_StartupTime = TimerGetElapsedSeconds();
    THROW_ERR(_RT3_ReadLogEntry(&gLogEntry));
    THROW_ERR(_RT3_LicenseRefresh());
    if (_RT3_InstallFSEventCallback() != 0)
        SystemSetIdleProc(RT3_Idle);
    gRT3_Open = 1;
done:
    return err;
}

// i386 0x000d4194 ppc 0x000dec50
void RT3_Idle(void)
{
    long err = 0;
    static unsigned long lastCheck;
    unsigned long elapsed;

    if (gRT3_Open != 0) {
        elapsed = TimerGetTicks() - lastCheck;
        if (lastCheck == 0 || elapsed > TimerGetTickRate() * 2)
        {
            TRACE_ERR(_RT3_LicenseRefresh());
            lastCheck = TimerGetTicks();
        }
#if TARGET_RT_BIG_ENDIAN
        *(unsigned long *)(gRT3_IsRegisteredPtr2 - 3) ^= lastCheck << 8;
#else
        *(unsigned long *)(gRT3_IsRegisteredPtr2 - 3) ^= lastCheck >> 8;
#endif
    }
}

// i386 0x000d44b5 ppc 0x000df044
void RT3_Close(void)
{
    long err = 0;

    if (gRT3_Open != 0) {
        if (gLogStuff != 0) {
            TRACE_ERR(_RT3_ReadLogEntry(&gLogEntry));
            gLogEntry.launches++;
            gSavedNumLaunches++;
            if (gRT3_StartupTime != 0 && TimerGetElapsedSeconds() > gRT3_StartupTime) {
                gLogEntry.secondsUsed += TimerGetElapsedSeconds() - gRT3_StartupTime;
                gSavedUsageClock += TimerGetElapsedSeconds() - gRT3_StartupTime;
            }
            if (!RT3_GetLicenseCopies())
                gLogEntry.closeStamp = _RT3_CalcHashedStamp();
            TRACE_ERR(_RT3_WriteLogEntry(&gLogEntry));
        }
        _RT3_RemoveFSEventCallback();
        gRT3_IsRegisteredPtr1 = "";
        if (gRT3_LicenseHdl != 0) {
            IndirectDeallocate((void **)gRT3_LicenseHdl);
            gRT3_LicenseHdl = 0;
        }
        MemoryClear(gRT3_IsRegisteredPtr2, 1);
        MemoryClear(gRT3_LicenseDates, sizeof(gRT3_LicenseDates));
        gRT3_Open = 0;
    }
}

// i386 0x000d1505 ppc 0x000dcf00
unsigned char RT3_IsOpen(void)
{
    return gRT3_Open;
}

// i386 0x000d4480 ppc 0x000dee3c
void RT3_IncNumLaunches(void)
{
    long err = 0;

    ASSERT(gRT3_Open);
    TRACE_ERR(_RT3_ReadLogEntry(&gLogEntry));
    gLogEntry.launches++;
    gSavedNumLaunches++;
    TRACE_ERR(_RT3_WriteLogEntry(&gLogEntry));
done:
    ;
}

/* an unlicensed copy takes this license when the file is on that disc */
static long RT3_CDCheck(const char *volume, const char *file, const char *name, const char *code,
                           long copies)
{
    long err = 0;
    char path[kTextSize];
    struct FolderSpec **spec;
    FTFileInfo info;

    if (StringCompare(RT3_GetDisplayName(), gDefaultLicenseName) == 0) {
        StringCopy(path, "\\");
        StringAppend(path, volume);
        StringAppend(path, "\\");
        StringAppend(path, file);
        THROW_ERR(FT_PathCreate(0, path, &spec)); /* BUG: spec is never disposed */
        THROW_ERR(FT_FileGetFlags((long)spec, 0, &info, 0));
        THROW_ERR(RT3_SetLicenseInfo(name, code, copies, 0, 0, 0, 0));
    }
done:
    return err;
}

// i386 0x000d4109 ppc 0x000debb0
void RT3_EnableCrackDetection(unsigned char enable)
{
    long err = 0;

    ASSERT(gRT3_Open);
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

// i386 0x000d1533 ppc 0x000dcf4c
char *RT3_GetDisplayCode(void)
{
    long err = 0;
    char *result = 0;

    ASSERT(gRT3_Open);
    if (gRT3_License.code[0] != 0)
        result = gRT3_License.code;
    else
        result = gDefaultLicenseCode;
    return result;
}

// i386 0x000d1517 ppc 0x000dcf1c
char *RT3_GetDisplayName(void)
{
    long err = 0;
    char *result = 0;

    ASSERT(gRT3_Open);
    if (gRT3_License.name[0] != 0)
        result = gRT3_License.name;
    else
        result = gDefaultLicenseName;
    return result;
}

// i386 0x000d155b ppc 0x000dcf84
char *RT3_GetDisplayCopies(void)
{
    long err = 0;
    char *result = 0;

    ASSERT(gRT3_Open);
    if (gRT3_License.copies > 0)
        result = StringFromNumber(gDisplayLicenseCopies, gRT3_License.copies);
    else
        result = StringCopy(gDisplayLicenseCopies, gDefaultLicenseCopies);
done:
    return result;
}

// i386 0x000d15aa ppc 0x000dcfcc
unsigned long long RT3_GetLicenseCode(void)
{
    static unsigned long long table[8] = { 0, 3, 5, 6, 9, 10, 12, 15 };
    long err = 0;
    unsigned long long code = 0;
    unsigned long tag;

    ASSERT(gRT3_Open);
    ASSERT(gMainHash != 0);
    if (gRT3_License.code[0] != 0) {
        RT3_LicenseTextToCode(gRT3_License.code, &code);
        tag = TimerGetMicroseconds() % 8;
        code = (code ^ gMainHash) | table[tag] << 60;
    } else {
        code = 0;
    }
    return code;
}

// i386 0x000d165a ppc 0x000dd08c
char *RT3_GetLicenseName(void)
{
    long err = 0;
    char *result = 0;

    ASSERT(gRT3_Open);
    result = gPrivateLicenseName;
    return result;
}

// i386 0x000d14e7 ppc 0x000dced0
unsigned long RT3_GetLicenseCopies(void)
{
    long err = 0;
    unsigned long copies = 0;

    ASSERT(gRT3_Open);
    if (gRT3_License.copies > 0)
        copies = gRT3_License.copies;
    else
        copies = 0;
    return copies;
}

// i386 0x000d166b ppc 0x000dd0a8
unsigned long RT3_IsRegistered(void)
{
    long err = 0;
    unsigned long result = 0;

    ASSERT(gRT3_Open);
    if (gRT3_License.copies > 0)
        result = 1 << gRT3_License.level;
    return result;
}

// i386 0x000d1694 ppc 0x000dd0e0
unsigned char RT3_IsRetailLicense(void)
{
    long err = 0;
    unsigned char result = 0;
    char name[kTextSize];

    ASSERT(gRT3_Open);
    RT3_FixLicenseName(name, gRT3_License.name);
    if (name[0] >= '0' && name[0] <= '9')
        result = 1;
    return result;
}

// i386 0x000d16d7 ppc 0x000dd134
unsigned char RT3_IsSystemLicense(void)
{
    long err = 0;
    unsigned char result = 0;

    ASSERT(gRT3_Open);
    result = gRT3_SystemWide;
    return result;
}

// i386 0x000d16eb ppc 0x000dd154
unsigned char RT3_CanSetSystemLicense(void)
{
    return SystemMacOSXOrLater() != 0;
}

// i386 0x000d1700 ppc 0x000dd17c
unsigned long RT3_GetDaysHad(void)
{
    long err = 0;
    unsigned long result = 0;
    unsigned long now;

    ASSERT(gRT3_Open);
    now = TimerGetUTCSeconds();
    if (gLicenseFileReset <= 1000)
        gLicenseFileReset = 0;
    if (now < gLogEntry.firstLaunch)
        result = kDefaultDaysHad;
    else
        result = (now - gLogEntry.firstLaunch) / kSecondsPerDay + 1;
    return result;
}

// i386 0x000d1759 ppc 0x000dd1f8
unsigned long RT3_GetHoursUsed(void)
{
    long err = 0;
    unsigned long result = 0;
    unsigned long now;

    ASSERT(gRT3_Open);
    now = TimerGetElapsedSeconds();
    if (gRT3_StartupTime != 0)
        result = (gLogEntry.secondsUsed + now - gRT3_StartupTime) / kSecondsPerHour;
    else
        result = gLogEntry.secondsUsed / kSecondsPerHour;
    return result;
}

// i386 0x000d17aa ppc 0x000dd280
unsigned long RT3_GetNumLaunches(void)
{
    long err = 0;
    unsigned long result = 0;

    ASSERT(gRT3_Open);
    result = gLogEntry.launches;
    return result;
}

// i386 0x000d17c1 ppc 0x000dd2a0
static void _RT3_IdleNetworkClock(void)
{
    char query[kTextSize];
    unsigned char due;
    unsigned long index;
    unsigned char gotResponse;
    long i;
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
        src = (unsigned char *)gRT3_ClockStrings[index];
        for (i = 0; i < kTextSize && (query[i] = c = src[i]) != 0; i++)
            query[i] = c ^ ((i % 2) ? 0xa9 : 0xc5);
        ClockQueryServer(query, 0, 0, 0, &gRT3_ClockResponses[index], 0);
        gRT3_ClockLastTick = TimerGetTicks();
        gRT3_ClockLastIndex++;
    }
}

// i386 0x000d1919 ppc 0x000dd414
long RT3_BeginNetworkClock(void)
{
    long err = 0;

    THROW_IF(gRT3_Open == 0, kATErrBadState);
    if (NetworkStackGetActive(0)) {
        SystemSetIdleProc(_RT3_IdleNetworkClock);
        _RT3_IdleNetworkClock();
    }
done:
    return err;
}

// i386 0x000d1963 ppc 0x000dd480
unsigned long RT3_GetNetworkClock(void)
{
    long err = 0;
    unsigned long i;
    unsigned long ntp = 0;
    unsigned long seconds = 0;
    unsigned long result = 0;

    THROW_IF(gRT3_Open == 0, kATErrBadState);
    i = 0;
    while (i < kClockServers && gRT3_ClockResponses[i] == 0)
        i++;
    if (i < kClockServers) {
        seconds = TimerGetElapsedSeconds() - gRT3_ClockCompleted - TimerGetUTCOffset(0);
        ntp = (unsigned long)(gRT3_ClockResponses[i] >> 32) - kNTPToUnixSeconds;
        result = ntp + seconds;
    } else if (gRT3_ClockCompleted != 0) {
        result = TimerGetLocalSeconds();
    }
done:
    return result;
}

// i386 0x000d19f0 ppc 0x000dd550
char *RT3_CheckLicenseName(const char *name)
{
    static char buffer[kTextSize];
    long err = 0;
    char *result = 0;

    ASSERT(gRT3_CodeVersion != 0);
    if (name)
        RT3_FixLicenseName(buffer, name);
    if (buffer[0])
        result = buffer;
    return result;
}

// i386 0x000d1a2f ppc 0x000dd5b4
unsigned long long RT3_CheckLicenseCode(const char *code)
{
    long err = 0;
    unsigned long long value = 0;
    unsigned long digits = 0;
    unsigned long i;
    char c;
    unsigned char idx;

    ASSERT(code != 0);
    ASSERT(gRT3_CodeVersion != 0);
    for (i = 0; (c = code[i], idx = c, c != 0); i++)
        if (gRT3_EightBitToFiveBitChars[idx] != kNoDigit)
            digits++;
    if (digits == kCodeDigits)
        RT3_LicenseTextToCode(code, &value);
    return value;
}

// i386 0x000d1a94 ppc 0x000dd64c
static long _RT3_LoadCFPrefs(void ***handle, CFStringRef appID, CFStringRef key)
{
    long err = 0;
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

// i386 0x000d4205 ppc 0x000dece8
long RT3_SetLicenseInfo(const char *name, const char *code, long copies, unsigned long level, unsigned long key,
                                   unsigned long when, unsigned char systemWide)
{
    long err = 0;
    RT3License **license = 0;
    unsigned char created = 0;
    unsigned long long value = 0;
    char text[kTextSize];

    ASSERT(name != 0);
    ASSERT(code != 0);
    THROW_IF(gRT3_Open == 0, kATErrBadState);
    RT3_LicenseTextToCode(code, &value);
    RT3_LicenseCodeToText(value, text);
    err = _RT3_LicenseLoad(&license, &created, 0);
    THROW_ERR(err);
    StringCopySafe((*license)->name, name, kTextSize);
    StringCopySafe((*license)->code, text, kTextSize);
    (*license)->copies = copies;
    (*license)->machine = _RT3_CalcIdentifier(0);
    (*license)->level = level;
    (*license)->user = _RT3_CalcLoginHash();
    err = _RT3_LicenseSave(license, key, when, systemWide);
    THROW_ERR(err);
    TRACE_ERR(_RT3_LicenseRefresh());
done:
    if (license != 0)
        IndirectDeallocate((void **)license);
    return err;
}

// i386 0x000d4357 ppc 0x000df19c
long RT3_CreateLicenseFile(const char *name, const char *code, long copies, unsigned long level,
                              unsigned char systemWide)
{
    long err = 0;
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

// i386 0x000d1c4a ppc 0x000df2e0
long RT3_RenewLicenseCode(const char *name, const char *code, long copies, char *newCode,
                             char *message)
{
    long err = 0;
    char fixedName[kTextSize] = "";
    char codeText[kTextSize] = "";
    char copiesText[kTextSize] = "";
    char proxy[kTextSize] = "";
    unsigned long long value2;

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

// i386 0x000d408b ppc 0x000deb1c
long RT3_ResetLicenseInfo(void)
{
    long err = 0;
    RT3License **license = 0;

    THROW_IF(gRT3_Open == 0, kATErrBadState);
    THROW_IF((license = (RT3License **)IndirectAllocate(sizeof(RT3License))) == 0, kATErrNoMemory);
    MemoryClear(*license, sizeof(RT3License));
    err = _RT3_LicenseSave(license, 0, 0, 0);
    TRACE_ERR(err);
    TRACE_ERR(_RT3_LicenseRefresh());
done:
    if (license != 0)
        IndirectDeallocate((void **)license);
    return err;
}
