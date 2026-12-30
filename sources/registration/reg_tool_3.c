/* RT3, the registration toolkit: the license file, the usage log (in the registry), the license code */

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "aterrors.h"
#include "atassert.h"
#include "win32.h"

#define kStrUnlicensedName   950
#define kStrUnlicensedCopies 951
#define kStrReserved         952
#define kLogGrace            (7 * kSecondsPerDay)
#define kLogStale            (28 * kSecondsPerDay)
#define kTamperedAge         (89 * kSecondsPerDay)
#define kTamperedSeconds     (100 * kSecondsPerHour)
#define kTamperedLaunches    100
#define kPortableMachine     0x86868686
#define kLicenseSuffix       " License.lcs"
#define kLicenseType         'Alic'
#define kLicenseCreator      'Areg'
#define kLicenseMaxSize      20480
/* a license in the system's folder, for every login */
#define kFolderCount        1

/* the log's place in the registry, XORed on use */
#define kLogKeyName          "rKA^ZQAS"
#define kLogValueName        "`@QKCSVR"

/* days the trial is taken to have run when the clock is before the first launch */
#define kDefaultDaysHad      90

unsigned char gRT3_Open = 0;                                  /* 0x00870e0e */
RT3License **gRT3_LicenseHdl = 0;                             /* 0x0086fff0 */
ULong gRT3_LicensePaths[kFolderCount] = { kFolderUserData };  /* 0x00576258 */
ULong gRT3_LicenseDates[kFolderCount] = { 0 };                /* 0x0057625c */
ULong gRT3_StartupTime = 0;                                   /* 0x0087016c */
unsigned short gRT3_CodeVersion = kCodeVersion3;              /* 0x00576260 the open mode */
ULong gSavedWhenFirstRun = 0xffffffff;                        /* 0x00576264 earliest first launch */
ULong gSavedNumLaunches = 0;                                  /* 0x008707b4 most launches seen */
ULong gSavedUsageClock = 0;                                   /* 0x00870134 most seconds seen */
char *gRT3_IsRegisteredPtr3 = gRT3_License.code;              /* 0x00576268 */
static ULong gLicenseFileReset = 1;                           /* 0x0057626c date of a missing file */

RT3License gRT3_License;                         /* 0x0086e118 */
char gDisplayProductName[kTextSize];             /* 0x0086db70 */
char gDisplayLicenseCopies[kTextSize];           /* 0x0086e768 */
char gPrivateProductName[kTextSize];             /* 0x0086d7b0 */
char gPrivateLicenseName[kTextSize];             /* 0x0086da60 */
char gDefaultLicenseName[kTextSize];             /* 0x0086d900 */
char gDefaultLicenseCode[kTextSize];             /* 0x0086d6a0 */
char gDefaultLicenseCopies[kTextSize];           /* 0x0086e668 */
RT3LogEntry gLogEntry;                           /* 0x00870800 this product's log */
unsigned char gLogStuff;                         /* 0x00870e0d usage tracked */
ULongLong gMainHash;                             /* 0x0086e8c0 */

static int32_t _RT3_WriteLogEntry(RT3LogEntry *entry);
static int32_t _RT3_ReadLogEntry(RT3LogEntry *entry);
static ULong _RT3_CalcLoginHash(void);

static ULong _RT3_CalcProductHash(void);
static ULong _RT3_CalcHashedStamp(void);
static ULong _RT3_CalcIdentifier(void *folder);

// FUNCTION: EVNOVA 0x004d5460
static int32_t _RT3_LicenseLoad(RT3License ***license, unsigned char *created)
{
    int32_t err = 0;
    RT3License **h = 0;
    unsigned char valid = 0;
    void *folder = 0;
    ULong productHash = 0;
    RT3License **best = 0;
    void *bestFolder = 0;
    char fileName[kTextSize];
    ULong machine;
    ULong hash;
    ULong pm;
    ULong user;
    ULong i;

    ASSERT(license != 0);
    ASSERT(created != 0);
    *license = 0;
    *created = 0;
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
            machine = (*h)->machine;
            hash = _RT3_CalcIdentifier((void *)gRT3_LicensePaths[i]);
            pm = productHash ^ kPortableMachine;
            if (machine != pm) {
                if (machine != hash) {
                    valid = 0;
                }
            }
            if (valid && (*h)->user != 0) {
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

    if (gLogStuff != 0 && valid && (*h)->copies != 0) {
        ULong closeStamp = 0;
        ULong saveStamp = 0;
        ULong now;
        int32_t sinceClose = 0;
        int32_t sinceSave = 0;
        unsigned char renew = 0;

        TRACE_ERR(_RT3_ReadLogEntry(&gLogEntry));
        closeStamp = gLogEntry.closeStamp;
        saveStamp = gLogEntry.saveStamp;
        now = TimerGetUTCSeconds();

        if (closeStamp != 0)
            closeStamp ^= productHash;
        if (saveStamp != 0)
            saveStamp ^= productHash;
        sinceClose = now - closeStamp;
        sinceSave = now - saveStamp;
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
        IndirectSetLock((void **)h, 1);
        gRT3_IsRegisteredPtr1 = *h;
    }
    return err;
}

// FUNCTION: EVNOVA 0x004d5180
static int32_t _RT3_LicenseSave(RT3License **license, ULong key, ULong when)
{
    int32_t err = 0;
    unsigned char licensed = 0;
    int32_t skew = 0;
    void *folder = (void *)kFolderUserData;
    RT3License **copy = 0;
    char fileName[kTextSize];

    ASSERT(license != 0);
    StringCopySafe(fileName, gPrivateProductName, kTextSize);
    StringAppendSafe(fileName, kLicenseSuffix, kTextSize);
    licensed = (*license)->copies ? true : false;
    THROW_IF((copy = (RT3License **)IndirectDuplicate((void **)license)) == 0, kATErrNoMemory);

    if (key != 0)
        (*copy)->machine = key ^ _RT3_CalcProductHash();
    else
        (*copy)->machine = _RT3_CalcIdentifier(folder);
    if (key != 0)
        (*copy)->user = 0;
    else
        (*copy)->user = _RT3_CalcLoginHash();

    THROW_ERR(IndirectCompress((void **)copy, kTagZlib, 0));
    THROW_ERR(FT_FileSave((int32_t)folder, fileName, 1, kLicenseType, kLicenseCreator, (void **)copy));
    gRT3_LicenseDates[0] = 0;

    TRACE_ERR(_RT3_ReadLogEntry(&gLogEntry));
    skew = when - TimerGetUTCSeconds();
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

// FUNCTION: EVNOVA 0x004d4f70
static int32_t _RT3_LicenseRefresh(void)
{
    int32_t err = 0;
    ULong dates[kFolderCount];
    unsigned char changed;
    unsigned char created;
    FTFileInfo info;
    char fileName[kTextSize];
    ULong i;

    dates[0] = gLicenseFileReset;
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
        THROW_ERR(_RT3_LicenseLoad(&gRT3_LicenseHdl, &created));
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
            err = _RT3_LicenseSave(gRT3_LicenseHdl, 0, 0);
            TRACE_ERR(err);
            err = 0;
        }
    }
done:
    return err;
}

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

static ULong _RT3_CalcHashedStamp(void)
{
    int32_t err = 0;
    ULong stamp = TimerGetUTCSeconds() ^ _RT3_CalcProductHash();

    if (stamp == 0)
        stamp = 1;
    return stamp;
}

static ULong _RT3_CalcLoginHash(void)
{
    int32_t err = 0;
    char *name = 0;
    ULong hash = 0;
    char user[kTextSize] = { 0 };
    ULong size = kTextSize;

    if (GetUserNameA(user, &size))
        name = user;
    if (name != 0) {
        hash = MemoryChecksum(name, StringGetLength(name));
        if (hash == 0)
            hash = 0xffffffff;
    }
    return hash;
}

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

// FUNCTION: EVNOVA 0x004d4ba0
static int32_t _RT3_ReadLogEntry(RT3LogEntry *entry)
{
    int32_t err = 0;
    HKEY key = 0;
    char keyName[kTextSize] = kLogKeyName;
    char valueName[kTextSize] = kLogValueName;
    char product[kTextSize];
    unsigned char tampered = 0;
    unsigned char reset = 0;
    void **log = 0;
    ULong i;
    ULong size;

    ASSERT(entry != 0);
    for (i = 0; keyName[i] != 0; i++)
        keyName[i] ^= i * 3 + 33;
    for (i = 0; valueName[i] != 0; i++)
        valueName[i] ^= i * 3 + 33;

    TRACE_ERR(RegOpenKeyExA(HKEY_CURRENT_USER, keyName, 0, KEY_READ, &key));
    if (err == 0)
        TRACE_ERR(RegQueryValueExA(key, valueName, 0, 0, 0, &size));
    if (err == 0) {
        TRACE_IF((log = IndirectAllocate(size)) == 0, kATErrNoMemory);
    }
    if (err == 0)
        TRACE_ERR(RegQueryValueExA(key, valueName, 0, 0, *log, &size));
    if (err == 0) {
        err = IndirectDecompress(log, kTagZlib, 0);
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
        }
        IndirectDeallocate(log);
        log = 0;
    } else if (err == kFTErrPermission) {
        err = 0;
        tampered = 1;
    } else {
        err = 0;
        reset = 1;
    }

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
        THROW_ERR(_RT3_WriteLogEntry(entry));
    } else if (tampered) {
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
    if (key != 0)
        RegCloseKey(key);
    if (log != 0)
        IndirectDeallocate(log);
    return err;
}

// FUNCTION: EVNOVA 0x004d4900
static int32_t _RT3_WriteLogEntry(RT3LogEntry *entry)
{
    int32_t err = 0;
    HKEY key = 0;
    char keyName[kTextSize] = kLogKeyName;
    char valueName[kTextSize] = kLogValueName;
    char product[kTextSize];
    void **log = 0;
    ULong i;
    ULong size;

    ASSERT(entry != 0);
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
    if (err == 0) {
        err = IndirectDecompress(log, kTagZlib, 0);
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
    if (err == 0)
        TRACE_ERR(RegSetValueExA(key, valueName, 0, REG_BINARY, *log, IndirectGetSize(log)));
    IndirectDeallocate(log);
    log = 0;
done:
    if (log != 0)
        IndirectDeallocate(log);
    if (key != 0) {
        RegFlushKey(key);
        RegCloseKey(key);
    }
    return err;
}

static int32_t _RT3_GetString(int32_t id, char *dst)
{
    int32_t err = 0;

    ASSERT(dst != 0);

    ASSERT(id >= -0x8000 && id <= 0x7fff);
    dst[0] = 0;
    THROW_IF_AS_TEXT(LoadStringA(GetModuleHandleA(0), id, dst, kTextSize) == 0, GetLastError(),
                     kATErrBadState, "Unable to load a necessary resource");
done:
    return err;
}

// FUNCTION: EVNOVA 0x004d4740
int32_t RT3_Open(unsigned char tracked, unsigned short mode, const char *product,
                         const char *displayName)
{
    int32_t err = 0;

    ASSERT(product != 0);
    ASSERT(displayName != 0);
    if (gRT3_Open != 0)
        goto done;

    THROW_ERR_TEXT(PlatformOpen(), "Error opening Platform library");
    THROW_ERR_TEXT(FT_Open(), "Error opening File_Tool library");
    ASSERT_STATE(mode == kCodeVersion3);

    THROW_IF(mode != kCodeVersion3, kATErrBadState);
    if (tracked) {
        THROW_ERR(_RT3_GetString(kStrUnlicensedName, gDefaultLicenseName));
        THROW_ERR(_RT3_GetString(kStrUnlicensedCopies, gDefaultLicenseCopies));
        THROW_ERR(_RT3_GetString(kStrReserved, gDefaultLicenseCode));
    }
    gRT3_CodeVersion = mode;
    StringCopy(gDisplayProductName, displayName);
    StringCopy(gDisplayLicenseCopies, gDefaultLicenseCopies);
    StringCopy(gPrivateProductName, product);
    MemoryClear(gPrivateLicenseName, kTextSize);
    gLogStuff = tracked;
    if (tracked)
        gRT3_StartupTime = TimerGetElapsedSeconds();
    THROW_ERR(_RT3_ReadLogEntry(&gLogEntry));
    THROW_ERR(_RT3_LicenseRefresh());
    gRT3_Open = 1;
done:
    return err;
}

// FUNCTION: EVNOVA 0x004d46e0
void RT3_Idle(void)
{
    int32_t err = 0;
    static ULong lastCheck;
    ULong elapsed;

    if (gRT3_Open != 0) {
        elapsed = TimerGetTicks() - lastCheck;
        if (lastCheck == 0 || elapsed > TimerGetTickRate() * 2)
        {
            TRACE_ERR(_RT3_LicenseRefresh());
            lastCheck = TimerGetTicks();
        }
        *(ULong *)(gRT3_IsRegisteredPtr2 - 3) ^= lastCheck >> 8;
    }
}

// FUNCTION: EVNOVA 0x004d45c0
void RT3_Close(void)
{
    int32_t err = 0;

    if (gRT3_Open != 0) {
        if (gLogStuff != 0) {
            TRACE_ERR(_RT3_ReadLogEntry(&gLogEntry));
            gLogEntry.launches++;
            gSavedNumLaunches++;
            if (gRT3_StartupTime != 0 && TimerGetElapsedSeconds() > gRT3_StartupTime) {
                gLogEntry.secondsUsed += TimerGetElapsedSeconds() - gRT3_StartupTime;
                gSavedUsageClock += TimerGetElapsedSeconds() - gRT3_StartupTime;
            }
            if (gRT3_License.copies <= 0) /* F01.02-05: the licence's own number, which CE leaves alone */
                gLogEntry.closeStamp = _RT3_CalcHashedStamp();
            TRACE_ERR(_RT3_WriteLogEntry(&gLogEntry));
        }
        gRT3_IsRegisteredPtr1 = "";
        if (gRT3_LicenseHdl != 0) {
            IndirectDeallocate((void **)gRT3_LicenseHdl);
            gRT3_LicenseHdl = 0;
        }
        MemoryClear(gRT3_IsRegisteredPtr2, 1);
        gRT3_Open = 0;
    }
}

unsigned char RT3_IsOpen(void)
{
    return gRT3_Open;
}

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
        THROW_ERR(RT3_SetLicenseInfo(name, code, copies, 0, 0, 0));
    }
done:
    return err;
}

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
char *RT3_GetDisplayName(void)
{
    int32_t err = 0;
    char *result = 0;

    ASSERT_STATE(gRT3_Open);
    if (gRT3_License.name[0] != 0)
        result = gRT3_License.name;
    else
        result = "EV Nova Community"; /* F01.06 */
    return result;
}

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
ULongLong RT3_GetLicenseCode(void)
{
    static ULongLong table[8] = { 0, 3, 5, 6, 9, 10, 12, 15 };
    int32_t err = 0;
    ULongLong code = 0;
    ULong tag;

    ASSERT_STATE(gRT3_Open);
    ASSERT_STATE(gMainHash != 0);
    if (gRT3_License.code[0] != 0) {
        RT3_LicenseTextToCode(gRT3_License.code, &code);
        tag = TimerGetMicroseconds() % 8;
        code = (code ^ gMainHash) | table[tag] << 60;
    } else {
        code = 0;
    }
    return code;
}

// FUNCTION: EVNOVA 0x004d4500
char *RT3_GetLicenseName(void)
{
    int32_t err = 0;
    char *result = 0;

    ASSERT_STATE(gRT3_Open);
    result = gPrivateLicenseName;
    return result;
}

// FUNCTION: EVNOVA 0x004d44e0
ULong RT3_GetLicenseCopies(void)
{
    int32_t err = 0;
    ULong copies = 0;

    ASSERT_STATE(gRT3_Open);
    /* CE bug: the low byte alone becomes 1: a licence of 256 copies or
       more keeps a number above 1 */
    *(unsigned char *)&gRT3_License.copies = 1; /* F01.02-05 */
    copies = gRT3_License.copies;
    return copies;
}

// FUNCTION: EVNOVA 0x004d44c0
ULong RT3_IsRegistered(void)
{
    int32_t err = 0;
    ULong result = 0;

    ASSERT_STATE(gRT3_Open);
    if (gRT3_License.copies > 0)
        result = 1 << gRT3_License.level;
    return result;
}

// FUNCTION: EVNOVA 0x004d4480
ULong RT3_GetDaysHad(void)
{
    int32_t err = 0;
    ULong result = 0;
    ULong now;

    ASSERT_STATE(gRT3_Open);
    now = TimerGetUTCSeconds();
    if (now < gLogEntry.firstLaunch)
        result = kDefaultDaysHad;
    else
        result = (now - gLogEntry.firstLaunch) / kSecondsPerDay + 1;
    return result;
}

// FUNCTION: EVNOVA 0x004d4430
ULong RT3_GetHoursUsed(void)
{
    int32_t err = 0;
    ULong result = 0;
    ULong now;

    ASSERT_STATE(gRT3_Open);
    now = TimerGetElapsedSeconds();
    if (gRT3_StartupTime != 0)
        result = (gLogEntry.secondsUsed + now - gRT3_StartupTime) / kSecondsPerHour;
    else
        result = gLogEntry.secondsUsed / kSecondsPerHour;
    return result;
}

// FUNCTION: EVNOVA 0x004d4420
ULong RT3_GetNumLaunches(void)
{
    int32_t err = 0;
    ULong result = 0;

    ASSERT_STATE(gRT3_Open);
    result = gLogEntry.launches;
    return result;
}

int32_t RT3_SetLicenseInfo(const char *name, const char *code, int32_t copies, ULong level, ULong key,
                                   ULong when)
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
    THROW_ERR(_RT3_LicenseLoad(&license, &created));
    StringCopySafe((*license)->name, name, kTextSize);
    StringCopySafe((*license)->code, text, kTextSize);
    (*license)->copies = copies;
    (*license)->machine = _RT3_CalcIdentifier(0);
    (*license)->level = level;
    (*license)->user = _RT3_CalcLoginHash();
    err = _RT3_LicenseSave(license, key, when);
    THROW_ERR(err);
    TRACE_ERR(_RT3_LicenseRefresh());
done:
    if (license != 0)
        IndirectDeallocate((void **)license);
    return err;
}

int32_t RT3_ResetLicenseInfo(void)
{
    int32_t err = 0;
    RT3License **license = 0;

    THROW_IF(gRT3_Open == 0, kATErrBadState);
    THROW_IF((license = (RT3License **)IndirectAllocate(sizeof(RT3License))) == 0, kATErrNoMemory);
    MemoryClear(*license, sizeof(RT3License));
    err = _RT3_LicenseSave(license, 0, 0);
    TRACE_ERR(err);
    TRACE_ERR(_RT3_LicenseRefresh());
done:
    if (license != 0)
        IndirectDeallocate((void **)license);
    return err;
}
