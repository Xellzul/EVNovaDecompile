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
    char product[kTextSize];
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

extern int32_t RT3_Open(unsigned char tracked, unsigned short mode, const char *product,
                                const char *displayName);
extern void RT3_Close(void);
extern void RT3_Idle(void);
extern ULong RT3_IsRegistered(void);
extern ULong RT3_GetDaysHad(void);
extern ULong RT3_GetHoursUsed(void);
extern ULong RT3_GetNumLaunches(void);
extern char *RT3_GetDisplayName(void);
extern char *RT3_GetLicenseName(void);
extern ULongLong RT3_GetLicenseCode(void);
extern ULong RT3_GetLicenseCopies(void);
extern int32_t RT3_DisplayNotice(unsigned char force, unsigned char *registered);
extern int32_t RT3_LaunchRegisterApp(void);
extern int32_t RT3_SetLicenseInfo(const char *name, const char *code, int32_t copies, ULong level,
                                          ULong key, ULong when);

/* the arithmetic of the license codes */
extern void RT3_FixLicenseName(char *out, char *src);
extern ULongLong RT3_CalcMainHash(const char *product, const char *name, int32_t copies);
extern void RT3_LicenseCodeToText(ULongLong code, char *text);
extern void RT3_LicenseTextToCode(const char *text, ULongLong *code);
extern ULong RT3_ExtractLicenseBlock1(ULongLong code);
extern ULong RT3_ExtractLicenseBlock2(ULongLong code);

#ifdef __cplusplus
}
#endif

#endif
