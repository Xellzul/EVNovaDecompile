// COMPILE: -opt level=2,intrinsics,space -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: AmbrosiaTools' line
/* the network of Windows: its start and end, its state, and this machine's addresses */

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "atfilestr.h"
#include "win32.h"

typedef SOCKET (__stdcall *WSASocketProc)(int af, int type, int protocol,
                                         void *info, ULong group, ULong flags);

WSADATA gWinsockLibInfo; /* 0x0086d4f0 */

#define kWinsock2Version        0x202

#define kWinsockVersion 0x101
#define kListBuffer     (12 * sizeof(InterfaceInfo))

/* iprtrmib.h's MIB_IPADDRROW */
typedef struct IpAddrRow {
    ULong addr;
    ULong index;
    ULong mask;
    ULong broadcast;
    ULong reasmSize;
    unsigned short unused1;
    unsigned short type;
} IpAddrRow;

typedef struct IpAddrTable {
    ULong count;
    IpAddrRow rows[1];
} IpAddrTable;

typedef ULong (__stdcall *GetIpAddrTableProc)(IpAddrTable *table, ULong *size, int order);

static GetIpAddrTableProc gGetIpAddrTableProc;          /* 0x00867498 */
static WSAIoctlProc gWSAIoctlProc;                      /* 0x00867494 */
static WSASocketProc gWSASocketProc;                    /* 0x00867490 */
ULong gStacks;                                          /* 0x0086ff98 a bit for each stack that works */

#define kSocketKinds    32
#define kRouteProbe     0x01000080 /* 128.0.0.1 */
#define kEchoPort       0x0700     /* 7 */
#define kInetAddrBytes  16
#define kPasses         2

void NetworkStackUnload(void);
void NetworkStackTickle(void);

/* fails unless every wanted stack works, or with -1 any */
// FUNCTION: EVNOVA 0x004f2a6a
int32_t NetworkStackLoad(ULong wanted)
{
    ULong kind;
    int32_t err;
    ULong version;

    err = 0;
    if (IsPlatformOpen() == 0)
        THROW_ERR(PlatformOpen());
#if NOVA_VER <= 10006
    THROW_ERR_AS(WSAStartup(kWinsockVersion, &gWinsockLibInfo), kNetErrNoStack);
#else
    version = kWinsockVersion;
    THROW_ERR_AS(WSAStartup(version, &gWinsockLibInfo), kNetErrNoStack);
#endif
    SystemSetQuitProc(NetworkStackUnload);
    SystemSetIdleProc(NetworkStackTickle);
    for (kind = 0; kind < kSocketKinds; kind++) {
        if (AtomicMaskTest(&gStacks, kind))
            continue;
        if (AtomicMaskTest(&wanted, kind) && NetworkStackGetAvail(kind))
            AtomicMaskApply(&gStacks, kind);
    }
    THROW_IF(gStacks == 0, kNetErrNoStack);
    THROW_IF(wanted != gStacks && wanted != -1, kNetErrNoStack);
done:
    return err;
}

// FUNCTION: EVNOVA 0x004f2b2a
void NetworkStackUnload(void)
{
    int32_t err;

    err = 0;
    _EndpointDisposeAll();
    gStacks = 0;
    TRACE_ERR(WSACleanup());
}

// FUNCTION: EVNOVA 0x004f2b44
void NetworkStackTickle(void)
{
    int32_t err;

    err = 0;
    _EndpointTickleAll();
}

#define kMaxInterfaces 10

typedef struct AddressGen { /* sockaddr_gen */
    short family;
    unsigned short port;
    ULong address;
    char zero[16];
} AddressGen;

typedef struct InterfaceInfo { /* INTERFACE_INFO */
    ULong flags;
    AddressGen address;
    AddressGen broadcast;
    AddressGen netmask;
} InterfaceInfo;

typedef struct InterfaceInfoOld { /* the WinSock 1 layout */
    ULong flags;
    SOCKADDR_IN address;
    SOCKADDR_IN broadcast;
    SOCKADDR_IN netmask;
} InterfaceInfoOld;

// FUNCTION: EVNOVA 0x004f2b4e
int32_t _NetworkStackQueryInterfaces(void *buf, uint32_t *size)
{
    WSADATA data;
    int32_t err;
    unsigned char started;
    SOCKET s;
#if NOVA_VER <= 10006
    ULong returned;
#else
    int32_t result;
#endif

    err = 0;
    started = 0;
#if NOVA_VER <= 10006
    returned = 0;
#else
    result = 0;
#endif
    s = 0;
    if (gWSASocketProc == 0)
        gWSASocketProc = (WSASocketProc)GetProcAddress(GetModuleHandleA("WS2_32.dll"),
                                                     "WSASocketA");
    if (gWSAIoctlProc == 0)
        gWSAIoctlProc = (WSAIoctlProc)GetProcAddress(GetModuleHandleA("WS2_32.dll"),
                                                    "WSAIoctl");
    if (gWSASocketProc == 0 || gWSAIoctlProc == 0)
        return kNetErrUnexpected;
    if (buf == 0 || size == 0)
        return 0;
    ASSERT(buf != 0);
    ASSERT(size != 0);
    ASSERT(*size != 0);

    THROW_ERR_AS(WSAStartup(kWinsock2Version, &data), kNetErrNoStack);
    started = 1;
    THROW_IF_AS((s = gWSASocketProc(AF_INET, SOCK_DGRAM, IPPROTO_UDP, 0, 0, 0)) == 0, WSAGetLastError(),
                kNetErrUnexpected);
#if NOVA_VER <= 10006
    THROW_ERR_AS(gWSAIoctlProc(s, SIO_GET_INTERFACE_LIST, 0, 0, buf,
                               *size * sizeof(InterfaceInfoOld), &returned, 0, 0),
                 kNetErrUnexpected);
#else
    THROW_ERR_AS(gWSAIoctlProc(s, SIO_GET_INTERFACE_LIST, 0, 0, buf, *size, size, 0, 0),
                 kNetErrUnexpected);
#endif

done:
    if (s != 0) /* BUG: true for INVALID_SOCKET */
        closesocket(s);
    if (started)
        WSACleanup();
#if NOVA_VER <= 10006
    *size = err != 0 ? 0 : returned / sizeof(InterfaceInfoOld);
#else
    if (err != 0)
        *size = 0;
#endif
    return err;
}

// FUNCTION: EVNOVA 0x004f2c78
unsigned char NetworkStackGetAvail(unsigned short mode)
{
    int32_t err;
    unsigned char available;
    SOCKET s;
    unsigned short version;

    err = 0;
    available = 0;
#if NOVA_VER <= 10006
    TRACE_ERR(WSAStartup(kWinsockVersion, &gWinsockLibInfo));
#else
    version = kWinsockVersion;
    TRACE_ERR(WSAStartup(version, &gWinsockLibInfo));
#endif
    if (err == 0) {
        switch (mode) {
        case kStackInet:
            s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
            if (s != 0 && (int32_t)s > 0) {
                TRACE_IF_TEXT(closesocket(s) < 0, WSAGetLastError(), 0);
                available = 1;
            }
            break;
        case kStackAppleTalk:
            s = socket(AF_APPLETALK, SOCK_DGRAM, DDPPROTO_NBP);
            if (s != 0 && (int32_t)s > 0) {
                TRACE_IF_TEXT(closesocket(s) < 0, WSAGetLastError(), 0);
                available = 1;
            }
            break;
        default:
            available = 0;
            break;
        }
        TRACE_ERR(WSACleanup());
    }
    return available;
}

// FUNCTION: EVNOVA 0x004f2d0f
#if NOVA_VER <= 10006
unsigned char NetworkStackGetActive(unsigned short mode)
{
    InterfaceInfoOld list[kMaxInterfaces];
    uint32_t count;
    int32_t err;
    char available;
    SOCKET s;
    ULong i;

    err = 0;
    available = 0;
    TRACE_ERR(WSAStartup(kWinsockVersion, &gWinsockLibInfo));
    if (err == 0) {
        switch (mode) {
        case kStackInet:
            count = kMaxInterfaces;
            i = 0;
            TRACE_ERR(_NetworkStackQueryInterfaces(list, &count));
            if (err == 0) {
                ULong i;

                for (i = 0; i < count; i++) {
                    ULong flags = list[i].flags;
                    if ((flags & IFF_LOOPBACK) == 0 && (flags & IFF_UP) != 0)
                        available = 1;
                }
            }
            break;
        case kStackAppleTalk:
            s = 0;
            s = socket(AF_APPLETALK, SOCK_DGRAM, DDPPROTO_NBP);
            if (s != 0) { /* BUG: true for INVALID_SOCKET */
                TRACE_IF_TEXT(closesocket(s) < 0, WSAGetLastError(), 0);
                available = 1;
            }
            break;
        default:
            available = 0;
            break;
        }
        TRACE_ERR(WSACleanup());
    }
    return available;
}
#else
unsigned char NetworkStackGetActive(unsigned short mode)
{
    char list[kListBuffer];
    uint32_t size;
    int32_t err;
    char available;
    unsigned short version;
    SOCKET s;

    err = 0;
    available = 0;
    version = kWinsockVersion;
    TRACE_ERR(WSAStartup(version, &gWinsockLibInfo));
    if (err == 0) {
        switch (mode) {
        case kStackInet:
            size = kListBuffer;
            TRACE_ERR(_NetworkStackQueryInterfaces(list, &size));
            if (size % sizeof(InterfaceInfo) == 0) {
                ULong i;
                ULong count;
                InterfaceInfo *info;

                count = size / sizeof(*info);
                info = (InterfaceInfo *)list;
                for (i = 0; i < count && available == 0; i++) {
                    if (info[i].address.family == AF_INET && (info[i].flags & IFF_LOOPBACK) == 0
                        && (info[i].flags & IFF_UP) != 0)
                        available = 1;
                }
            } else if (size % sizeof(InterfaceInfoOld) == 0) {
                ULong i;
                ULong count;
                InterfaceInfoOld *info;

                count = size / sizeof(*info);
                info = (InterfaceInfoOld *)list;
                for (i = 0; i < count && available == 0; i++) {
                    if (info[i].address.sin_family == AF_INET && (info[i].flags & IFF_LOOPBACK) == 0
                        && (info[i].flags & IFF_UP) != 0)
                        available = 1;
                }
            }
            break;
        case kStackAppleTalk:
            s = 0;
            s = socket(AF_APPLETALK, SOCK_DGRAM, DDPPROTO_NBP);
            if (s != 0) { /* BUG: true for INVALID_SOCKET */
                TRACE_IF_TEXT(closesocket(s) < 0, WSAGetLastError(), 0);
                available = 1;
            }
            break;
        default:
            available = 0;
            break;
        }
        TRACE_ERR(WSACleanup());
    }
    return available;
}
#endif

#if NOVA_VER <= 10006
// WIN106: 0x004fdd8d
int32_t NetworkStackGetSelfAddress(unsigned short kind, NetAddress *out)
{
    short err;
    ULong count;

    count = NetworkStackGetAddressList(kind, out, 1);
    if (count != 0)
        err = 0;
    else
        THROW(kNetErrNoAddress);
done:
    return err;
}
#endif

/* loopback last; by GetIpAddrTable, the interface list, the host's name, or else the route to 128.0.0.1 */
// FUNCTION: EVNOVA 0x004f2e98
#if NOVA_VER <= 10006
#define kMaxListed 20

ULong NetworkStackGetAddressList(unsigned short kind, NetAddress *out, ULong max)
{
    int32_t err;
    ULong count;
    SOCKET s;
    ULong i;
    IpAddrTable *table;
    struct hostent *host;
    char name[kNameBytes];
    SOCKADDR_IN local;
    SOCKADDR_IN probe;
    InterfaceInfoOld list[kMaxListed];
    uint32_t entries;
    int length;

    err = 0;
    count = 0;
    table = 0;
    host = 0;
    s = 0;
    ASSERT(max == 0 || out != 0);
    ASSERT_STATE(gStacks != 0);
    ASSERT_STATE(AtomicMaskTest(&gStacks, kind));
    for (i = 0; i < max; i++)
        AddressComposeEmpty(&out[i]);
    THROW_IF(kind != kStackInet, kNetErrUnexpected);
    if (gGetIpAddrTableProc == 0)
        gGetIpAddrTableProc = (GetIpAddrTableProc)GetProcAddress(GetModuleHandleA("Iphlpapi.dll"),
                                                          "GetIpAddrTable");
    if (gGetIpAddrTableProc != 0) {
        i = 0;
        gGetIpAddrTableProc(0, &i, 0);
        THROW_IF((table = MemoryAllocate(i)) == 0, kATErrNoMemory);
        THROW_ERR_AS(gGetIpAddrTableProc(table, &i, 0), kNetErrUnexpected);
        for (i = 0; i < table->count; i++) {
            ULong addr = table->rows[i].addr;
            if (addr != 0 && addr != kLoopback) {
                if (max > count)
                    AddressComposeTCPIP(out++, 0, addr);
                count++;
            }
        }
        for (i = 0; i < table->count; i++) {
            ULong addr = table->rows[i].addr;
            if (addr != 0 && addr == kLoopback) {
                if (max > count)
                    AddressComposeTCPIP(out++, 0, addr);
                count++;
            }
        }
    } else {
        err = _NetworkStackQueryInterfaces(0, 0);
        if (err == 0) {
            entries = kMaxListed;
            THROW_ERR_AS(_NetworkStackQueryInterfaces(list, &entries), kNetErrUnexpected);
            for (i = 0; i < entries && count < max; i++) {
                SOCKADDR_IN *address;
                ULong flags = list[i].flags;

                if ((flags & IFF_UP) != 0 && (flags & IFF_LOOPBACK) == 0 &&
                    list[i].address.sin_family == AF_INET && (address = &list[i].address)->sin_addr != 0) {
                    if (max > count) {
                        out->length = kInetAddrBytes;
                        MemoryCopy(&out->family, &list[i].address, out->length);
                        out++;
                    }
                    count++;
                }
            }
            for (i = 0; i < entries && count < max; i++) {
                SOCKADDR_IN *address;
                ULong flags = list[i].flags;

                if ((flags & IFF_UP) != 0 && (flags & IFF_LOOPBACK) != 0 &&
                    list[i].address.sin_family == AF_INET && (address = &list[i].address)->sin_addr != 0) {
                    if (max > count) {
                        out->length = kInetAddrBytes;
                        MemoryCopy(&out->family, &list[i].address, out->length);
                        out++;
                    }
                    count++;
                }
            }
        } else {
        if (gethostname(name, kNameBytes) != SOCKET_ERROR &&
            (host = gethostbyname(name)) != 0) {
            for (i = 0; max > count && host->h_addr_list[i] != 0; i++) {
                /* BUG: h_addr_list[i][0] is meant */
                AddressComposeTCPIP(out++, 0, ((ULong *)host->h_addr_list[0])[i]);
                count++;
            }
            if (max > count)
                AddressComposeTCPIP(out++, 0, kLoopback);
            count++; /* BUG: also when out is full */
        } else {
            MemoryClear(&local, sizeof(local));
            MemoryClear(&probe, sizeof(probe));
            probe.sin_family = AF_INET;
            probe.sin_port = kEchoPort;
            probe.sin_addr = kRouteProbe;
            s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
            if (s != INVALID_SOCKET) {
                length = sizeof(local);
                if (connect(s, (struct sockaddr *)&probe, sizeof(probe)) != SOCKET_ERROR)
                    getsockname(s, (struct sockaddr *)&local, &length);
                if (length == 0)
                    MemoryClear(&local, sizeof(local));
                closesocket(s);
                s = 0;
            }
            if (local.sin_addr != 0) {
                if (max > count)
                    AddressComposeTCPIP(out++, 0, local.sin_addr);
                if (max > count + 1)
                    AddressComposeTCPIP(out++, 0, kLoopback);
                count += 2;
            }
        }
        }
    }
done:
    if (table != 0)
        MemoryDeallocate(table);
    return count;
}
#else
ULong NetworkStackGetAddressList(unsigned short kind, NetAddress *out, ULong max)
{
    char name[kNameBytes];
    SOCKADDR_IN local;
    SOCKADDR_IN probe;
    IpAddrTable *table;
    ULong count;
    AddressGen *addrGen;
    SOCKADDR_IN *addrIn;
    ULong j;
    ULong i;
    SOCKET s;
    int32_t err;
    struct hostent *host;

    err = 0;
    count = 0;
    table = 0;
    host = 0;
    s = 0;
    ASSERT(max == 0 || out != 0);
    ASSERT_STATE(gStacks != 0);
    ASSERT_STATE(AtomicMaskTest(&gStacks, kind));
    for (i = 0; i < max; i++)
        AddressComposeEmpty(&out[i]);
    THROW_IF(kind != kStackInet, kNetErrUnexpected);
    if (gGetIpAddrTableProc == 0)
        gGetIpAddrTableProc = (GetIpAddrTableProc)GetProcAddress(GetModuleHandleA("Iphlpapi.dll"),
                                                          "GetIpAddrTable");
    if (gGetIpAddrTableProc != 0) {
        uint32_t size;

        size = 0;
        gGetIpAddrTableProc(0, &size, 0);
        THROW_IF((table = MemoryAllocate(size)) == 0, kATErrNoMemory);
        THROW_ERR_AS(gGetIpAddrTableProc(table, &size, 0), kNetErrUnexpected);
        for (i = 0; i < kPasses && count < max; i++) {
            for (j = 0; j < table->count && count < max; j++) {
                if (table->rows[j].addr == 0)
                    continue;
                if (i == 0 && table->rows[j].addr == kLoopback)
                    continue;
                if (i != 0 && table->rows[j].addr != kLoopback)
                    continue;
                AddressComposeTCPIP(out++, 0, table->rows[j].addr);
                count++;
            }
        }
    } else {
        err = _NetworkStackQueryInterfaces(0, 0);
        if (err == 0) {
            char list[kListBuffer];
            uint32_t size;

            size = kListBuffer;
            TRACE_ERR(_NetworkStackQueryInterfaces(list, &size));
            if (size % sizeof(InterfaceInfo) == 0) {
                InterfaceInfo *info;
                ULong entries;

                entries = size / sizeof(InterfaceInfo);
                info = (InterfaceInfo *)list;
                for (i = 0; i < kPasses && count < max; i++) {
                    for (j = 0; j < entries && count < max; j++) {
                        if ((info[j].flags & IFF_UP) == 0)
                            continue;
                        if (i == 0 && (info[j].flags & IFF_LOOPBACK) != 0)
                            continue;
                        if (i != 0 && (info[j].flags & IFF_LOOPBACK) == 0)
                            continue;
                        if (info[j].address.family != AF_INET)
                            continue;
                        if ((addrGen = &info[j].address)->address == 0)
                            continue;
                        out->length = kInetAddrBytes;
                        MemoryCopy(&out->family, addrGen, out->length);
                        out++;
                        count++;
                    }
                }
            } else if (size % sizeof(InterfaceInfoOld) == 0) {
                InterfaceInfoOld *info;
                ULong entries;

                entries = size / sizeof(InterfaceInfoOld);
                info = (InterfaceInfoOld *)list;
                for (i = 0; i < kPasses && count < max; i++) {
                    for (j = 0; j < entries && count < max; j++) {
                        if ((info[j].flags & IFF_UP) == 0)
                            continue;
                        if (i == 0 && (info[j].flags & IFF_LOOPBACK) != 0)
                            continue;
                        if (i != 0 && (info[j].flags & IFF_LOOPBACK) == 0)
                            continue;
                        if (info[j].address.sin_family != AF_INET)
                            continue;
                        if ((addrIn = &info[j].address)->sin_addr == 0)
                            continue;
                        out->length = kInetAddrBytes;
                        MemoryCopy(&out->family, addrIn, out->length);
                        out++;
                        count++;
                    }
                }
            }
        } else {
        if (gethostname(name, kNameBytes) != SOCKET_ERROR &&
            (host = gethostbyname(name)) != 0) {
            for (i = 0; max > count && host->h_addr_list[i] != 0; i++) {
                /* BUG: h_addr_list[i][0] is meant */
                AddressComposeTCPIP(out++, 0, ((ULong *)host->h_addr_list[0])[i]);
                count++;
            }
            if (max > count)
                AddressComposeTCPIP(out++, 0, kLoopback);
            count++; /* BUG: also when out is full */
        } else {
            int length;

            MemoryClear(&local, sizeof(local));
            MemoryClear(&probe, sizeof(probe));
            probe.sin_family = AF_INET;
            probe.sin_port = kEchoPort;
            probe.sin_addr = kRouteProbe;
            s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
            if (s != INVALID_SOCKET) {
                length = sizeof(local);
                if (connect(s, (struct sockaddr *)&probe, sizeof(probe)) != SOCKET_ERROR)
                    getsockname(s, (struct sockaddr *)&local, &length);
                if (length == 0)
                    MemoryClear(&local, sizeof(local));
                closesocket(s);
                s = 0;
            }
            if (local.sin_addr != 0) {
                if (count < max)
                    AddressComposeTCPIP(out++, 0, local.sin_addr);
                if (count + 1 < max)
                    AddressComposeTCPIP(out++, 0, kLoopback);
                count += 2;
            }
        }
        }
    }
done:
    if (table != 0)
        MemoryDeallocate(table);
    return count;
}
#endif
