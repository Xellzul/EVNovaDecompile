/* what the files of the registration library take from one another */
#ifndef RT3_PRIVATE_H
#define RT3_PRIVATE_H
#include "AmbrosiaTools.h"
#include "rt3.h"

extern void ClockQueryDispose(void);
extern long ClockQueryServer(char *server, unsigned long timeout, unsigned long long *sentTime, unsigned long long *receivedTime,
                                unsigned long long *response, long *errorOut);
extern long GetHTTPProxy(char *host, char *user, char *password);
extern long RenewLicenseTCP(char *server, char *proxy, char *product, char *name, char *copies, char *code,
                               char *newCode, char *message);
extern long RenewLicenseUDP(char *server, char *product, char *name, char *copies, char *code,
                               char *newCode, char *message);

struct FolderSpec;

/* calls of AmbrosiaTools that the registration library alone makes */
extern long PlatformOpen(void);
extern char *StringAppend(char *dst, const char *src);
extern long FT_PathCreate(void *where, const char *name, struct FolderSpec ***result);

/* the library's checks; the macros' names are ours. ASSERT names what must hold and goes on, a THROW sets the function's `err'
   and jumps to its `done', a TRACE sets `err' and goes on. A release build still evaluates an ASSERT's condition: where
   a call is all that is left of one, the test on its result is a stand-in. */
#define ASSERT(cond) \
    do { if (!(cond)) ; } while (0)
#define THROW(code) \
    do { err = (code); goto done; } while (0)
#define THROW_IF(cond, code) \
    do { if (cond) THROW(code); } while (0)
#define THROW_ERR(call) \
    do { long callErr = (call); if (callErr) THROW(callErr); } while (0)
#define TRACE_IF(cond, code) \
    do { if (cond) err = (code); } while (0)
#define TRACE_ERR(call) \
    do { long callErr = (call); if (callErr) err = callErr; } while (0)

/* a field of a big-endian record, as a value or in its place */
#if TARGET_RT_BIG_ENDIAN
#define FromBE16(v) (v)
#define FromBE32(v) (v)
#define FromBE64(v) (v)
#else
#define Swap16(v)  ((((v) >> 8) & 0xff) | (((v) & 0xff) << 8))
#define Swap32(v)  ((((v) >> 24) & 0xff) | (((v) >> 8) & 0xff00) \
                    | (((v) & 0xff00) << 8) | (((v) & 0xff) << 24))
#define Swap64(v)  ((((unsigned long long)(v) >> 56) & 0x00000000000000FFULL) | (((unsigned long long)(v) >> 40) & 0x000000000000FF00ULL) \
                    | (((unsigned long long)(v) >> 24) & 0x0000000000FF0000ULL) | (((unsigned long long)(v) >> 8) & 0x00000000FF000000ULL) \
                    | (((unsigned long long)(v) & 0x00000000FF000000ULL) << 8) | (((unsigned long long)(v) & 0x0000000000FF0000ULL) << 24) \
                    | (((unsigned long long)(v) & 0x000000000000FF00ULL) << 40) | (((unsigned long long)(v) & 0x00000000000000FFULL) << 56))
#define FromBE16(v) Swap16(v)
#define FromBE32(v) Swap32(v)
#define FromBE64(v) Swap64(v)
#endif

#endif
