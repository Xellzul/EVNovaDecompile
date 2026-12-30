// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* a socket's properties, its last error, and an address from text */

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#if !TARGET_OS_MAC
#include "win32.h"
#endif

// FUNCTION: EVNOVA 0x004f339b
unsigned short EndpointGetElem(void *ref)
{
    int32_t err;
    NetSocket *s;

    err = 0;
    s = ref;
    ASSERT(ref != 0);
    return s->kind;
}

// FUNCTION: EVNOVA 0x004f33aa
unsigned short EndpointGetStack(void *ref)
{
    int32_t err;
    NetSocket *s;

    err = 0;
    s = ref;
    ASSERT(ref != 0);
    return s->stack;
}

// FUNCTION: EVNOVA 0x004f33b9
unsigned short EndpointGetStatus(void *ref)
{
    int32_t err;
    NetSocket *s;

    err = 0;
    s = ref;
    ASSERT(ref != 0);
    return BufferedStreamStatus(ref, s->state);
}

// FUNCTION: EVNOVA 0x004f33d1
void EndpointGetCallback(void *handle, NetProc *proc, void **refcon)
{
    LockData token;
    NetSocket *s;
    int32_t err;

    err = 0;
    s = handle;
    ASSERT(handle != 0);
    AtomicEnterCritical(token);
    *proc = s->proc;
    *refcon = s->refcon;
    AtomicLeaveCritical(token);
}

// FUNCTION: EVNOVA 0x004f340c
#if !TARGET_OS_MAC
int32_t _EndpointGetError(void *ref)
{
    int32_t err;
    NetSocket *s;

    err = 0;
    s = ref;
    ASSERT(ref != 0);
    err = WSAGetLastError();
    return err;
}
#endif

#define kOctetDigits    3
#define kPortDigits     5
#define kMaxOctet       0xff
#define kMaxPort        0xffff

/* steps over the last field and its separator, and reads the next octet
   BUG: the no-digit test can never be true, so an empty field reads as 0 */
#define ReadNumber() \
    text = text + n + 1; \
    n = 0; \
    i++; \
    if (*text < '0' && *text > '9') \
        valid = 0; \
    else \
        for (; text[n] >= '0' && text[n] <= '9'; value[i] = value[i] * 10 + (text[n] - '0'), n++) \
            ;

/* "a.b.c.d", then perhaps ":port", ",port" or " port"; any other text gives the empty address */
// FUNCTION: EVNOVA 0x004f341a
unsigned char _AddressFromString(NetAddress *address, const char *text)
{
    int32_t err;
    unsigned char valid;
    ULong value[kOctets + 1];
    unsigned char ip[kOctets];
    int32_t i;
    ULong n;
    unsigned short port;
    char sep;

    err = 0;
    valid = 1;
    sep = 0;
    ASSERT(text != 0);
    ASSERT(*text != 0);
    ASSERT(address != 0);
    value[0] = value[1] = value[2] = value[3] = value[4] = 0;
    n = i = -1;
    if (valid) {
        ReadNumber();
        if (n > kOctetDigits || text[n] != '.' || value[i] > kMaxOctet)
            valid = 0;
    }
    if (valid) {
        ReadNumber();
        if (n > kOctetDigits || text[n] != '.' || value[i] > kMaxOctet)
            valid = 0;
    }
    if (valid) {
        ReadNumber();
        if (n > kOctetDigits || text[n] != '.' || value[i] > kMaxOctet)
            valid = 0;
    }
    if (valid) {
        ReadNumber();
        if (n > kOctetDigits || value[i] > kMaxOctet)
            valid = 0;
        if (text[n] != 0 && text[n] != ':' && text[n] != ',' && text[n] != ' ')
            valid = 0;
    }
    if (valid && (text[n] == ':' || text[n] == ',' || text[n] == ' ')) {
        ReadNumber();
        if (n > kPortDigits || value[i] > kMaxPort)
            valid = 0;
        if (text[n] != 0)
            valid = 0;
    }
    if (!valid) {
        AddressComposeEmpty(address);
    } else {
        ip[0] = value[0];
        ip[1] = value[1];
        ip[2] = value[2];
        ip[3] = value[3];
        port = value[4];
        AddressComposeTCPIP(address, ATFromBE16(port), *(ULong *)ip);
    }
    return valid;
}

// FUNCTION: EVNOVA 0x004f36c3
void DatagramGetQueues(void *ref, MutexList **sentList, MutexList **freeList,
                  MutexList **recvList, MutexList **expeditedList)
{
    NetSocket *s;
    int32_t err;

    s = ref;
    err = 0;
    ASSERT(ref != 0);
    ASSERT_STATE(s->kind == kListDatagram);
    if (sentList != 0)
        *sentList = s->sentList;
    if (freeList != 0)
        *freeList = s->freeList;
    if (recvList != 0)
        *recvList = s->recvList;
    if (expeditedList != 0)
        *expeditedList = s->expeditedList;
}

// FUNCTION: EVNOVA 0x004f3709
void StreamGetQueues(void *ref, MutexList **sentList, MutexList **freeList,
                  MutexList **recvList, MutexList **expeditedList)
{
    NetStream *s;
    int32_t err;

    s = ref;
    err = 0;
    ASSERT(ref != 0);
    ASSERT_STATE(s->kind == kListStream);
    if (sentList != 0)
        *sentList = s->sentList;
    if (freeList != 0)
        *freeList = s->freeList;
    if (recvList != 0)
        *recvList = s->recvList;
    if (expeditedList != 0)
        *expeditedList = s->expeditedList;
}
