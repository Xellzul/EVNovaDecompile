// MAC-CFLAGS: -mno-dynamic-no-pic -fvisibility=default -DRT3_LIBRARY -std=gnu89
/* librt3_nonag.a, 1.1.1's registration library, position independent and with its symbols extern: what its
   files take from one another, and what they alone take from the framework */
#ifndef RT3_MAC_H
#define RT3_MAC_H
#include "rt3.h"

extern void ClockQueryDispose(void);
extern int32_t ClockQueryServer(char *server, ULong timeout, ULongLong *sentTime, ULongLong *receivedTime,
                                ULongLong *response, int32_t *errorOut);
extern int32_t GetHTTPProxy(char *host, char *user, char *password);
extern int32_t RenewLicenseTCP(char *server, char *proxy, char *product, char *name, char *copies, char *code,
                               char *newCode, char *message);
extern int32_t RenewLicenseUDP(char *server, char *product, char *name, char *copies, char *code,
                               char *newCode, char *message);

extern AT_FUNC int32_t PlatformOpen(void); /* burger.h has it for Windows alone */
extern void *SystemCreateMachOWrapper(void *function);
extern void *SystemLoadMachOSymbol(const void *framework, const void *name);
extern unsigned char SystemRunningAsAdmin(void);

#endif
