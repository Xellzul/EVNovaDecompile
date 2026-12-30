/* Open Transport: the stack, its addresses and the names a socket registers */
#include <AppleTalk.h>

#include "atnetot.h"
#include "atplatmac.h"
#include "atfilestr.h"

#if TARGET_API_MAC_CARBON
#define kOTEndpointProc OTOpenEndpointInContext
#define kOTInetProc OTOpenInternetServicesInContext
#define kOTATalkProc OTOpenAppleTalkServicesInContext
#else
#define kOTEndpointProc OTOpenEndpoint
#define kOTInetProc OTOpenInternetServices
#define kOTATalkProc OTOpenAppleTalkServices
#endif

#define kOTVersion111 0x01110000
#define kOTVersion130 0x01300000

unsigned char gOTTCPIPLoaded = 0;
unsigned char gOTATalkLoaded = 0;
EndpointRef gOTTCPIPEndpoint = 0;
EndpointRef gOTATalkEndpoint = 0;
#if TARGET_API_MAC_CARBON
OTNotifyUPP gResolverNotifyUPP = 0;
OTNotifyUPP gDatagramNotifyUPP = 0;
OTNotifyUPP gStreamNotifyUPP = 0;
#endif

#line 32
int32_t _NetworkStackLoadOT(ULong wanted)
{
    OSStatus status;
    int32_t response;
    ULong wantInet;
    ULong wantAppleTalk;
    int32_t err;
    OTConfigurationRef config;

    err = 0;
    status = 0;
    response = 0;
    if (IsPlatformOpen() == 0)
        THROW_ERR(PlatformOpen());
    THROW_ERR_AS(Gestalt(gestaltOpenTpt, &response), kNetErrNoStack);
    THROW_IF((response & gestaltOpenTptPresentMask) == 0, kNetErrNoStack);
    THROW_ERR_AS(Gestalt(gestaltOpenTptVersions, &response), kNetErrNoStack);
    THROW_IF(response < kOTVersion111, kNetErrNoStack);
    wantInet = wanted & kStackBitInet;
    THROW_IF(wantInet != 0 && _IsOpenTransportTCPIPAvail() == 0, kNetErrNoStack);
    wantAppleTalk = wanted & kStackBitAppleTalk;
    THROW_IF(wantAppleTalk != 0 && _IsOpenTransportATalkAvail() == 0, kNetErrNoStack);
#if TARGET_API_MAC_CARBON
    THROW_IF(gOTInitialized == 0 && gOTContextOpen == 0 && InitOpenTransport() != 0, kNetErrNoStack);
    gOTContextOpen = 1;
    gOTInitialized = 1;
    THROW_IF(gResolverNotifyUPP == 0 && (gResolverNotifyUPP = NewOTNotifyUPP(_ResolverNotifyOT)) == 0, kATErrNoMemory);
    THROW_IF(gDatagramNotifyUPP == 0 && (gDatagramNotifyUPP = NewOTNotifyUPP(_DatagramNotifyOT)) == 0, kATErrNoMemory);
    THROW_IF(gStreamNotifyUPP == 0 && (gStreamNotifyUPP = NewOTNotifyUPP(_StreamNotifyOT)) == 0, kATErrNoMemory);
#else
    THROW_IF(kOTEndpointProc == 0, kNetErrNoStack);
    THROW_IF(gOTInitialized == 0 && InitOpenTransport() != 0, kNetErrNoStack);
    gOTInitialized = 1;
#endif
    if (wantInet != 0) {
        THROW_IF(_IsOpenTransportTCPIPEnabled() == 0, kNetErrNoStack);
#if TARGET_API_MAC_CARBON && NOVA_VER > 10008
        if (!SystemMacOSXOrLater()) {
#endif
        config = OTCreateConfiguration("udp");
        THROW_IF(config == 0, kNetErrUnexpected);
        gOTTCPIPEndpoint = OTOpenEndpoint(config, 0, 0, &status);
        THROW_IF(gOTTCPIPEndpoint == 0, kNetErrNoStack);
        THROW_ERR_AS(OTBind(gOTTCPIPEndpoint, 0, 0), kNetErrNoStack);
#if TARGET_API_MAC_CARBON && NOVA_VER > 10008
        }
#endif
        gOTTCPIPLoaded = 1;
    }
    if (wantAppleTalk != 0) {
        THROW_IF(_IsOpenTransportATalkEnabled() == 0, kNetErrNoStack);
#if TARGET_API_MAC_CARBON && NOVA_VER > 10008
        if (!SystemMacOSXOrLater()) {
#endif
        config = OTCreateConfiguration("ddp");
        THROW_IF(config == 0, kNetErrUnexpected);
        gOTATalkEndpoint = OTOpenEndpoint(config, 0, 0, &status);
        THROW_IF(gOTATalkEndpoint == 0, kNetErrNoStack);
        THROW_ERR_AS(OTBind(gOTATalkEndpoint, 0, 0), kNetErrNoStack);
#if TARGET_API_MAC_CARBON && NOVA_VER > 10008
        }
#endif
        gOTATalkLoaded = 1;
    }
done:
    return err;
}

void _NetworkStackUnloadOT(void)
{
    int32_t err;

    err = 0;
    if (gOTATalkEndpoint != 0) {
        TRACE_ERR(OTSetSynchronous(gOTATalkEndpoint));
        if (err != kOTOutStateErr)
            TRACE_ERR(OTCloseProvider(gOTATalkEndpoint));
        gOTATalkEndpoint = 0;
    }
    gOTATalkLoaded = 0;
    if (gOTTCPIPEndpoint != 0) {
        TRACE_ERR(OTSetSynchronous(gOTTCPIPEndpoint));
        if (err != kOTOutStateErr)
            OTCloseProvider(gOTTCPIPEndpoint);
        gOTTCPIPEndpoint = 0;
    }
    gOTTCPIPLoaded = 0;
#if TARGET_API_MAC_CARBON
    if (!SystemMacOSXOrLater()) {
        if (gOTInitialized != 0)
            CloseOpenTransport();
        gOTContextOpen = 0;
    }
#else
    if (gOTInitialized != 0)
        CloseOpenTransport();
#endif
    gOTInitialized = 0;
}

void _NetworkStackTickleOT(void)
{
    _EndpointTickleAll();
}

unsigned char _NetworkStackGetAvailOT(unsigned short mode)
{
    unsigned char available;

    available = 0;
    switch (mode) {
    case kStackInet: {
        int32_t ok = 0;
        if (_IsOpenTransportTCPIPAvail() && _IsOpenTransportTCPIPEnabled() && _IsOpenTransportTCPIPActive())
            ok = 1;
        available = ok;
        break;
    }
    case kStackAppleTalk: {
        int32_t ok = 0;
        if (_IsOpenTransportATalkAvail() && _IsOpenTransportATalkEnabled() && _IsOpenTransportATalkActive())
            ok = 1;
        available = ok;
        break;
    }
    }
    return available;
}

#if NOVA_VER <= 10006
#if NOVA_VER <= 10003
#define kInterface  0
#else
#define kInterface  kDefaultInetInterface
#endif
ULong _NetworkStackGetAddressListOT(unsigned short kind, NetAddress *out, ULong max)
{
    ULong k;
    ULong count;
    ULong *secondary;
    ATSvcRef services;
    ULong i;

    count = 0;
    secondary = 0;
    services = 0;
    for (i = 0; i < max; i++)
        AddressComposeEmpty(&out[i]);
    switch (kind) {
    case kStackInet: {
        int32_t response;
        unsigned char hasSecondary;
        unsigned char hasLoopback;
        InetInterfaceInfo info;

        hasSecondary = 0;
        hasLoopback = 0;
        if (OTInetGetInterfaceInfo(&info, kInterface) == 0) {
            if (max > count)
                AddressComposeTCPIP(out++, 0, info.fAddress);
            count++;
            if (Gestalt(gestaltOpenTptVersions, &response) == 0 && response >= kOTVersion130 && OTInetGetSecondaryAddresses != 0)
                hasSecondary = 1;
        }
        if (hasSecondary && info.fIPSecondaryCount != 0) {
            if ((secondary = MemoryAllocate(info.fIPSecondaryCount * sizeof(InetHost))) == 0)
                break;
            if (OTInetGetSecondaryAddresses(secondary, &info.fIPSecondaryCount, kInterface) != 0)
                break;
            for (k = 0; k < info.fIPSecondaryCount; k++) {
                if (secondary[k] == kLoopback)
                    hasLoopback = 1;
                if (max > count)
                    AddressComposeTCPIP(out++, 0, secondary[k]);
                count++;
            }
        }
        if (!hasLoopback) {
            if (max > count)
                AddressComposeTCPIP(out, 0, kLoopback);
            count++;
        }
        break;
    }
    case kStackAppleTalk: {
        OSStatus status;
        TNetbuf buffer;
        AppleTalkInfo info;

        status = 0;
        if ((services = OTOpenAppleTalkServices(kDefaultAppleTalkServicesPath, 0, &status)) == 0)
            break;
        buffer.maxlen = sizeof(info);
        buffer.len = sizeof(info);
        buffer.buf = (UInt8 *)&info;
        if (OTATalkGetInfo(services, &buffer) != 0)
            break;
        if (count < max)
            AddressComposeATalk(out, info.fOurAddress.fNetwork, info.fOurAddress.fNodeID, 0, 0);
        count = 1;
        break;
    }
    }
    if (secondary != 0)
        MemoryDeallocate(secondary);
    if (services != 0)
        OTCloseProvider(services);
    return count;
}
#else
ULong _NetworkStackGetAddressListOT(unsigned short kind, NetAddress *out, ULong max)
{
    ULong k;
    ULong count;
    void **list;
    ULong *secondary;
    ATSvcRef services;
    ULong i;

    count = 0;
    secondary = 0;
    services = 0;
    for (i = 0; i < max; i++)
        AddressComposeEmpty(&out[i]);
    switch (kind) {
    case kStackInet: {
        ULong loopback;
        int32_t response;
        int32_t interface;
        unsigned char hasSecondary;
        InetInterfaceInfo info;

        loopback = kLoopback;
        hasSecondary = 0;
        if (Gestalt(gestaltOpenTptVersions, &response) == 0 && response >= kOTVersion130 && OTInetGetSecondaryAddresses != 0)
            hasSecondary = 1;
        list = IndirectAllocate(0);
        if (list == 0)
            break;
        interface = kDefaultInetInterface;
        while (OTInetGetInterfaceInfo(&info, interface) == 0) {
            if (info.fAddress != 0) {
                ULong n;
                ULong j;

                j = 0;
                n = IndirectGetSize(list) / sizeof(InetHost);
                while (j < n && info.fAddress != ((ULong *)*list)[j])
                    j++;
                if (j == n && IndirectAppendData(list, &info.fAddress, sizeof(InetHost)) != 0)
                    goto done;
                if (hasSecondary && info.fIPSecondaryCount != 0) {
                    if ((secondary = MemoryAllocate(info.fIPSecondaryCount * sizeof(InetHost))) == 0)
                        goto done;
                    if (OTInetGetSecondaryAddresses(secondary, &info.fIPSecondaryCount, interface) != 0)
                        goto done;
                    for (k = 0; k < info.fIPSecondaryCount; k++) {
                        if (secondary[k] != kLoopback) {
                            j = 0;
                            n = IndirectGetSize(list) / sizeof(InetHost);
                            while (j < n && ((ULong *)*list)[j] != secondary[k])
                                j++;
                            if (j == n && IndirectAppendData(list, &secondary[k], sizeof(InetHost)) != 0)
                                goto done;
                        }
                    }
                    MemoryDeallocate(secondary);
                    secondary = 0;
                }
            }
            interface++;
        }
        if (IndirectAppendData(list, &loopback, sizeof(InetHost)) != 0)
            goto done;
        count = IndirectGetSize(list) / sizeof(InetHost);
        if (count < max)
            max = count;
        for (i = 0; i < max; i++)
            AddressComposeTCPIP(out++, 0, ((ULong *)*list)[i]);
        break;
    }
    case kStackAppleTalk: {
        OSStatus status;
        TNetbuf buffer;
        AppleTalkInfo info;

        status = 0;
        if ((services = OTOpenAppleTalkServices(kDefaultAppleTalkServicesPath, 0, &status)) == 0)
            break;
        buffer.maxlen = sizeof(info);
        buffer.len = sizeof(info);
        buffer.buf = (UInt8 *)&info;
        if (OTATalkGetInfo(services, &buffer) != 0)
            break;
        if (count < max)
            AddressComposeATalk(out, info.fOurAddress.fNetwork, info.fOurAddress.fNodeID, 0, 0);
        count = 1;
        break;
    }
    }
done: /* BUG: list is never released */
    if (secondary != 0)
        MemoryDeallocate(secondary);
    if (services != 0)
        OTCloseProvider(services);
    return count;
}
#endif

unsigned char _IsOpenTransportTCPIPAvail(void)
{
    int32_t response;
    unsigned char ok;

    ok = 1;
    if (Gestalt(gestaltOpenTpt, &response) != 0)
        ok = 0;
    if (ok && (response & gestaltOpenTptPresentMask) == 0)
        ok = 0;
    if (ok && (response & gestaltOpenTptTCPPresentMask) == 0)
        ok = 0;
    if (ok && kOTEndpointProc == 0)
        ok = 0;
    if (ok && kOTInetProc == 0)
        ok = 0;
    return ok;
}

unsigned char _IsOpenTransportTCPIPEnabled(void)
{
    unsigned char ok;

    ok = 1;
    if (_IsOpenTransportTCPIPAvail() == 0)
        ok = 0;
    if (ok && gOTInitialized == 0 && InitOpenTransport() != 0)
        ok = 0;
    else
        gOTInitialized = 1; /* BUG: also when Open Transport is not there */
    return ok;
}

unsigned char _IsOpenTransportTCPIPActive(void)
{
    InetInterfaceInfo info;
    int32_t response;
    unsigned char ok;

    ok = 1;
    if (Gestalt(gestaltOpenTpt, &response) != 0)
        ok = 0;
    if (ok && (response & gestaltOpenTptPresentMask) == 0)
        ok = 0;
    if (ok && (response & gestaltOpenTptTCPPresentMask) == 0)
        ok = 0;
    if (ok && (response & gestaltOpenTptTCPLoadedMask) == 0)
        ok = 0;
    if (ok && OTInetGetInterfaceInfo(&info, 0) != 0)
        ok = 0;
    return ok;
}

unsigned char _IsOpenTransportATalkAvail(void)
{
    int32_t response;
    unsigned char ok;

    ok = 1;
    if (Gestalt(gestaltOpenTpt, &response) != 0)
        ok = 0;
    if (ok && (response & gestaltOpenTptPresentMask) == 0)
        ok = 0;
    if (ok && (response & gestaltOpenTptAppleTalkPresentMask) == 0)
        ok = 0;
    if (ok && kOTEndpointProc == 0)
        ok = 0;
    if (ok && kOTATalkProc == 0)
        ok = 0;
#if TARGET_API_MAC_CARBON
    if (ok && SystemMacOSXOrLater() && (response & gestaltOpenTptAppleTalkLoadedMask) == 0)
        ok = 0;
#endif
    return ok;
}

unsigned char _IsOpenTransportATalkEnabled(void)
{
    unsigned char ok;

    ok = 1;
    if (_IsOpenTransportATalkAvail() == 0)
        ok = 0;
    return ok;
}

unsigned char _IsOpenTransportATalkActive(void)
{
    int32_t response;
    unsigned char ok;

    ok = 1;
    if (Gestalt(gestaltOpenTpt, &response) != 0)
        ok = 0;
    if (ok && (response & gestaltOpenTptPresentMask) == 0)
        ok = 0;
    if (ok && (response & gestaltOpenTptAppleTalkPresentMask) == 0)
        ok = 0;
    if (ok && (response & gestaltOpenTptAppleTalkLoadedMask) == 0)
        ok = 0;
    return ok;
}

void _GetOpenTransportATalkUniqueName(const char *name, char *out, ULong serial)
{
    static const char *hex = kHexDigits;
    char *mark;
    ULong len;
    int32_t n;

#if !TARGET_API_MAC_CARBON
    ASSERT_STATE(IsMPPOpen());
#endif
    mark = StringFindDelimiter(name, ":");
    len = mark != 0 ? mark - name : StringGetLength(name);
    n = len;
    if (len != 0)
        BlockMoveData(name, out, len);
    if (serial != 0) {
        ULong v;

        v = (serial * 2 + 1) * TickCount();
        out[n++] = '-';
        out[n++] = hex[(v >> 12) & 0xf];
        out[n++] = hex[(v >> 8) & 0xf];
        out[n++] = hex[(v >> 4) & 0xf];
        out[n++] = hex[v & 0xf];
    }
    if (mark != 0)
        StringCopy(out + n, mark);
    else
        out[n] = 0;
}

int32_t _GetOpenTransportFlagshipName(char *out)
{
    int32_t err;
    StringHandle h;
#if TARGET_API_MAC_CARBON
    static int32_t (*sGetHostName)(char *name, int32_t size);
    char name[kNameBytes];
#endif

    err = 0;
#if TARGET_API_MAC_CARBON
    h = 0;
    out[0] = 0;
    if (SystemMacOSXOrLater()) {
        THROW_IF(sGetHostName == 0 && (sGetHostName = _MacOSLoadMachOSymbol(CFSTR("System.framework"), CFSTR("gethostname"))) == 0, kNetErrNoAddress);
        THROW_IF(sGetHostName(name, kNameBytes) == -1, kNetErrNoAddress);
        StringCopySafe(out, name, kNameBytes);
        goto done;
    }
#else
    out[0] = 0;
#endif
    h = GetString(kMachineNameResource);
    THROW_IF_AS(h == 0, ResError(), kATErrNoMemory);
    P2CStringCopy(out, *h);
done:
    if (h != 0)
        ReleaseResource((Handle)h);
    return err;
}
