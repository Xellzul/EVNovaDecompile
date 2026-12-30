/* RT3, the registration toolkit: its records, the constants of a license code, its functions */
#ifndef RT3_H
#define RT3_H
#include "AmbrosiaTools.h"

#define kTextSize 256

enum {
    kCodeDigits = 12,
    kCodeBits = 5, /* of a digit */
    kNoDigit = 0xff,
    kCodeVersion3 = 3,
    kCodeVersion3Digits = 0x8003 /* the name may also be six digits */
};

typedef struct RT3License {
    char name[kTextSize];
    char code[kTextSize];
    long copies;
    unsigned long machine;
    unsigned long level;
    unsigned long user;
    unsigned long reserved[2];
} RT3License;

typedef struct RT3LogEntry {
    char product[240];
    unsigned long long tamper[2];
    unsigned long firstLaunch;
    unsigned long secondsUsed;
    unsigned long launches;
    unsigned long closeStamp;
    unsigned long saveStamp;
    unsigned long reserved[2];
} RT3LogEntry;

extern unsigned char gRT3_Open;
extern RT3License gRT3_License;
extern RT3LogEntry gLogEntry;
extern char gPrivateLicenseName[kTextSize];
extern char gPrivateProductName[kTextSize];
extern char gDisplayProductName[kTextSize];
extern const void *gRT3_IsRegisteredPtr1; /* license data */
extern unsigned char *gRT3_IsRegisteredPtr2;

extern long RT3_Open(unsigned char tracked, unsigned short mode, const char *product,
                                const char *displayName);
extern void RT3_Close(void);
extern void RT3_Idle(void);
extern unsigned long RT3_IsRegistered(void);
extern unsigned long RT3_GetDaysHad(void);
extern unsigned long RT3_GetHoursUsed(void);
extern unsigned long RT3_GetNumLaunches(void);
extern char *RT3_GetDisplayName(void);
extern char *RT3_GetLicenseName(void);
extern unsigned long long RT3_GetLicenseCode(void);
extern unsigned long RT3_GetLicenseCopies(void);
extern long RT3_SetLicenseInfo(const char *name, const char *code, long copies, unsigned long level,
                                          unsigned long key, unsigned long when, unsigned char systemWide);
extern unsigned char RT3_CanSetSystemLicense(void);
extern char *GetPathToSystemPreferences(const char *name);
extern long WriteToFileAsSuperUser(char *path, const void *data, long size);

/* the arithmetic of the license codes */
extern unsigned short gRT3_CodeVersion;
extern unsigned char gRT3_EightBitToFiveBitChars[256];
extern void RT3_InitTables(void);
extern unsigned char RT3_CalcTimePeriod(unsigned long seconds);
extern void RT3_FixProductName(char *out, const char *src);
extern void RT3_FixLicenseName(char *out, const char *src);
extern unsigned long long RT3_CalcMainHash(const char *product, const char *name, long copies);
extern void RT3_LicenseCodeToText(unsigned long long code, char *text);
extern void RT3_LicenseTextToCode(const char *text, unsigned long long *code);
extern unsigned long RT3_ExtractLicenseBlock1(unsigned long long code);
extern unsigned long RT3_ExtractLicenseBlock2(unsigned long long code);

#endif
