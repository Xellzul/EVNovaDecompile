/* RT3, the registration toolkit: its records, the constants of a license code, its functions */
#ifndef RT3_H
#define RT3_H
#include "burgertypes.h"

#ifdef __cplusplus
extern "C" {
#endif

#define kTrialGraceDays     7       /* days before the reminder to register */
#define kTextSize           256
#define kCodeDigits         12
#define kCodeBits           5       /* of a digit */
#define kNoDigit            0xff
#define kCodeVersion3       3
#define kCodeVersion3Digits 0x8003  /* 1.1.1: the name may also be six digits */

/* a license for every login beside the user's own */
#if TARGET_API_MAC_CARBON && NOVA_VER > 10006
#define SYSTEM_LICENSE      1
#else
#define SYSTEM_LICENSE      0
#endif

typedef struct RT3License {
    char name[kTextSize];
    char code[kTextSize];
    int32_t copies;
    ULong machine;
    ULong level;
    ULong user;
    ULong reserved[2];
} RT3License;

typedef struct RT3LogEntry {
#if NOVA_VER > 10010
    char product[240];
    ULongLong tamper[2];
#else
    char product[kTextSize];
#endif
    ULong firstLaunch;
    ULong secondsUsed;
    ULong launches;
    ULong closeStamp;
    ULong saveStamp;
    ULong reserved[2];
} RT3LogEntry;

extern unsigned char gRT3_Open;
extern RT3License gRT3_License;
extern RT3LogEntry gLogEntry;
extern char gPrivateLicenseName[kTextSize];
extern char gPrivateProductName[kTextSize];
extern char gDisplayProductName[kTextSize];
extern const void *gRT3_IsRegisteredPtr1; /* license data */
extern unsigned char *gRT3_IsRegisteredPtr2;

extern AT_FUNC int32_t RT3_Open(unsigned char tracked, unsigned short mode, const char *product,
                                const char *displayName);
extern AT_FUNC void RT3_Close(void);
extern AT_FUNC void RT3_Idle(void);
extern AT_FUNC ULong RT3_IsRegistered(void);
extern AT_FUNC ULong RT3_GetDaysHad(void);
extern AT_FUNC ULong RT3_GetHoursUsed(void);
extern AT_FUNC ULong RT3_GetNumLaunches(void);
extern AT_FUNC char *RT3_GetDisplayName(void);
extern AT_FUNC char *RT3_GetLicenseName(void);
extern AT_FUNC ULongLong RT3_GetLicenseCode(void);
extern AT_FUNC ULong RT3_GetLicenseCopies(void);
#if NOVA_VER <= 10006
extern AT_FUNC int32_t RT3_DisplayNotice(unsigned char force);
#else
extern AT_FUNC int32_t RT3_DisplayNotice(unsigned char force, unsigned char *registered);
extern AT_FUNC int32_t RT3_LaunchRegisterApp(void);
#endif
#if SYSTEM_LICENSE
extern AT_FUNC int32_t RT3_SetLicenseInfo(const char *name, const char *code, int32_t copies, ULong level,
                                          ULong key, ULong when, unsigned char systemWide);
extern AT_FUNC unsigned char RT3_CanSetSystemLicense(void);
extern char *GetPathToSystemPreferences(const char *name);
extern int32_t WriteToFileAsSuperUser(char *path, const void *data, int32_t size);
#elif NOVA_VER > 10000
extern AT_FUNC int32_t RT3_SetLicenseInfo(const char *name, const char *code, int32_t copies, ULong level,
                                          ULong key, ULong when);
#else
extern AT_FUNC int32_t RT3_SetLicenseInfo(const char *name, const char *code, int32_t copies, ULong level,
                                          ULong key);
#endif

/* the arithmetic of the license codes */
#if NOVA_VER > 10010
extern unsigned short gRT3_CodeVersion;
extern unsigned char gRT3_EightBitToFiveBitChars[256];
extern void RT3_InitTables(void);
extern AT_FUNC unsigned char RT3_CalcTimePeriod(ULong seconds);
extern AT_FUNC void RT3_FixProductName(char *out, const char *src);
extern AT_FUNC void RT3_FixLicenseName(char *out, const char *src);
#else
extern AT_FUNC void RT3_FixLicenseName(char *out, char *src);
#endif
extern AT_FUNC ULongLong RT3_CalcMainHash(const char *product, const char *name, int32_t copies);
extern AT_FUNC void RT3_LicenseCodeToText(ULongLong code, char *text);
extern AT_FUNC void RT3_LicenseTextToCode(const char *text, ULongLong *code);
extern AT_FUNC ULong RT3_ExtractLicenseBlock1(ULongLong code);
extern AT_FUNC ULong RT3_ExtractLicenseBlock2(ULongLong code);

#ifdef __cplusplus
}
#endif

#endif
