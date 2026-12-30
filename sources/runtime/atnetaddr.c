// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* network addresses */

#include "burgertypes.h"
#include "burger.h"
#include "burgerplat.h"
#include "atfilestr.h"

/* 1 for AppleTalk, 0 for any other family */
// FUNCTION: EVNOVA 0x0052917a
Word16 AddressToNetworkStack(const void *ref)
{
    const NetAddress *a;
    int32_t err;
    Word16 result;

    a = ref;
    err = 0;
    result = 0;
    ASSERT(ref != 0);
    if ((a->family & kNetFamilyMask) == kNetFamilyInet)
        result = 0;
    else if ((a->family & kNetFamilyMask) == kNetFamilyAppleTalk)
        result = 1;
    return result;
}

// FUNCTION: EVNOVA 0x005291c5
void AddressDuplicate(void *to, const NetAddress *src)
{
    NetAddress *dst;
    int32_t err;

    dst = to;
    err = 0;
    ASSERT(to != 0);
    ASSERT(src != 0);
    MemoryCopy(dst, src, src->length + sizeof(src->length));
}

// FUNCTION: EVNOVA 0x005291e8
unsigned char AddressCompare(const void *refA, const void *refB)
{
    int32_t err;
    unsigned char same;
    const NetAddress *a;
    const NetAddress *b;

    err = 0;
    a = refA;
    b = refB;
    same = 0;
    ASSERT(refA != 0);
    ASSERT(refB != 0);
    if ((a->family & kNetFamilyMask) == (b->family & kNetFamilyMask)) {
        switch (a->family & kNetFamilyMask) {
        case kNetFamilyNone:
            same = 1;
            break;
        case kNetFamilyInet:
            same = a->u.ip == b->u.ip && a->port == b->port;
            break;
        case kNetFamilyAppleTalk:
            same = a->port == b->port && a->u.atalk.node == b->u.atalk.node
                && a->u.atalk.socket == b->u.atalk.socket;
            break;
        default:
            ASSERT_FAIL(kATErrBadParameter);
        }
    }
    return same;
}

// FUNCTION: EVNOVA 0x005292b2
unsigned char AddressIsEmpty(const void *ref)
{
    const NetAddress *a;
    int32_t err;

    a = ref;
    err = 0;
    ASSERT(ref != 0);
    return a->length < 2 || (a->family & kNetFamilyMask) == 0;
}

// FUNCTION: EVNOVA 0x005292db
void AddressComposeEmpty(void *ref)
{
    NetAddress *a;
    int32_t err;

    a = ref;
    err = 0;
    ASSERT(ref != 0);
    a->length = 0;
    MemoryClear(&a->family, sizeof(NetAddress) - sizeof(a->length));
}

#define kSockaddrInLen 16

/* port and address in network order */
// FUNCTION: EVNOVA 0x005292f6
void AddressComposeTCPIP(void *ref, unsigned short port, ULong ip)
{
    NetAddress *a;
    int32_t err;

    a = ref;
    err = 0;
    ASSERT(ref != 0);
    a->length = kSockaddrInLen;
    a->family = kNetFamilyInet;
    a->port = port;
    a->u.ip = ip;
    MemoryClear(&a->u.bytes[4], 8); /* sockaddr_in's sin_zero */
}

#if TARGET_OS_MAC
void AddressComposeATalk(NetAddress *a, unsigned short net, unsigned char node, unsigned char socket,
                         unsigned char type)
{
    int32_t err;

    err = 0;
    ASSERT(a != 0);
    a->length = kDDPAddressLen;
    a->family = kNetFamilyAppleTalk;
    a->port = net;
    a->u.atalk.node = node;
    a->u.atalk.socket = socket;
    a->u.atalk.type = type;
    a->u.atalk.pad = 0;
}
#endif

// FUNCTION: EVNOVA 0x00529323
void AddressDecomposeTCPIP(const void *ref, unsigned short *port, ULong *ip)
{
    const NetAddress *a;
    int32_t err;

    a = ref;
    err = 0;
    if (port != 0)
        *port = 0;
    if (ip != 0)
        *ip = 0;
    ASSERT(ref != 0);
    ASSERT((a->family & kNetFamilyMask) == kNetFamilyInet);
    ASSERT(a->length == kSockaddrInLen);
    if (port != 0)
        *port = a->port;
    if (ip != 0)
        *ip = a->u.ip;
}

#if TARGET_OS_MAC
void AddressDecomposeATalk(const NetAddress *a, unsigned short *net, unsigned char *node,
                           unsigned char *socket, unsigned char *type)
{
    int32_t err;

    err = 0;
    if (net != 0)
        *net = 0;
    if (node != 0)
        *node = 0;
    if (socket != 0)
        *socket = 0;
    if (type != 0)
        *type = 0;
    ASSERT(a != 0);
    ASSERT((a->family & kNetFamilyMask) == kNetFamilyAppleTalk);
    ASSERT(a->length >= kDDPAddressLen);
    if (net != 0)
        *net = a->port;
    if (node != 0)
        *node = a->u.atalk.node;
    if (socket != 0)
        *socket = a->u.atalk.socket;
    if (type != 0)
        *type = a->u.atalk.type;
}
#endif

#define HIGH_DIGIT(b)   (digits[((b) >> 4) & 0xf])
#define LOW_DIGIT(b)    (digits[(b) & 0xf])

/* "a.b.c.d[:port]" for IPv4, "net.node[:socket]" in hex for AppleTalk; else `out' is left alone */
// FUNCTION: EVNOVA 0x0052935b
void AddressTranscribe(const void *address, char *out)
{
    const NetAddress *a;
    char number[256];
    unsigned char bytes[256];
    const char *digits;
    ULong i;
    int32_t err;

    a = address;
    err = 0;
    ASSERT(address != 0);
    ASSERT(out != 0);
    switch (a->family & kNetFamilyMask) {
    case kNetFamilyInet:
        ASSERT(a->length == kSockaddrInLen);
        MemoryCopy(bytes, &a->u.ip, kOctets);
        out[0] = 0;
        for (i = 0; i < kOctets; i++) {
            if (i != 0)
                StringAppend(out, ".");
            StringFromNumber(number, bytes[i]);
            StringAppend(out, number);
        }
        i = FromBE16(a->port);
        if (i != 0) {
            StringAppend(out, ":");
            StringFromNumber(number, i);
            StringAppend(out, number);
        }
        break;
    case kNetFamilyAppleTalk:
        digits = "0123456789ABCDEF";
        ASSERT(a->length >= kDDPAddressLen - 1);
        if (FromBE16(a->port) != 0) {
            MemoryCopy(bytes, &a->port, sizeof(a->port));
            *out++ = HIGH_DIGIT(bytes[0]);
            *out++ = LOW_DIGIT(bytes[0]);
            *out++ = HIGH_DIGIT(bytes[1]);
            *out++ = LOW_DIGIT(bytes[1]);
        } else {
            *out++ = digits[0];
        }
        *out++ = '.';
        MemoryCopy(bytes, &a->u.atalk.node, 1);
        *out++ = HIGH_DIGIT(bytes[0]);
        *out++ = LOW_DIGIT(bytes[0]);
        if (a->u.atalk.socket != 0) {
            *out++ = ':';
            MemoryCopy(bytes, &a->u.atalk.socket, 1);
            *out++ = HIGH_DIGIT(bytes[0]);
            *out++ = LOW_DIGIT(bytes[0]);
        }
        *out++ = 0;
        break;
    default:
        ASSERT_FAIL(kATErrBadParameter);
    }
}
