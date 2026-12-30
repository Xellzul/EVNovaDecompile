/* is there a usable network? Open Transport first, else MacTCP and AppleTalk; a Carbon program has Open Transport alone */
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "atnetmac.h"
#include "atplatmac.h"

unsigned char gUseOpenTransportATalk;
unsigned char gUseOpenTransportTCPIP;
static ULong gStacks;

void NetworkStackUnload(void);
void NetworkStackTickle(void);

/* fails unless every wanted stack works, or with -1 any */
int32_t NetworkStackLoad(ULong wanted)
{
    int32_t err;

    err = 0;
    if (IsPlatformOpen() == 0)
        THROW_ERR(PlatformOpen());
    if ((wanted & kStackBitInet) != 0) {
        gUseOpenTransportTCPIP = _IsOpenTransportTCPIPAvail();
#if TARGET_API_MAC_CARBON
        THROW_ERR(_NetworkStackLoadOT(kStackBitInet));
        gStacks |= kStackBitInet;
#else
        TRACE_ERR(gUseOpenTransportTCPIP == 0 ? _NetworkStackLoadMacTCP() : _NetworkStackLoadOT(kStackBitInet));
        if (err == 0)
            gStacks |= kStackBitInet;
        else
            err = 0;
#endif
    }
    if ((wanted & kStackBitAppleTalk) != 0) {
        gUseOpenTransportATalk = _IsOpenTransportATalkAvail();
#if TARGET_API_MAC_CARBON
        THROW_ERR(_NetworkStackLoadOT(kStackBitAppleTalk));
        gStacks |= kStackBitAppleTalk;
#else
        TRACE_ERR(gUseOpenTransportATalk == 0 ? _NetworkStackLoadATalk() : _NetworkStackLoadOT(kStackBitAppleTalk));
        if (err == 0)
            gStacks |= kStackBitAppleTalk;
        else
            err = 0;
#endif
    }
    _MacOSRemovePatches();
    SystemSetQuitProc(NetworkStackUnload);
    SystemSetIdleProc(NetworkStackTickle);
    THROW_IF(gStacks == 0, kNetErrNoStack);
    wanted &= ~gStacks;
    THROW_IF(wanted != 0 && wanted != -1, kNetErrNoStack);
done:
    return err;
}

void NetworkStackUnload(void)
{
    if ((gStacks & kStackBitAppleTalk) != 0) {
#if !TARGET_API_MAC_CARBON
        if (gUseOpenTransportATalk == 0)
            _NetworkStackUnloadATalk();
        else
#endif
            _NetworkStackUnloadOT();
        gStacks = gStacks & ~kStackBitAppleTalk;
    }
    if ((gStacks & kStackBitInet) != 0) {
#if !TARGET_API_MAC_CARBON
        if (gUseOpenTransportTCPIP == 0)
            _NetworkStackUnloadMacTCP();
        else
#endif
            _NetworkStackUnloadOT();
        gStacks = gStacks & ~kStackBitInet;
    }
}

void NetworkStackTickle(void)
{
    unsigned char tickled;

    tickled = 0;
    /* BUG: tests the Inet bit, not AppleTalk's */
    if ((gStacks & kStackBitInet) != 0) {
#if !TARGET_API_MAC_CARBON
        if (gUseOpenTransportATalk == 0) {
            _NetworkStackTickleATalk();
        } else
#endif
        {
            _NetworkStackTickleOT();
            tickled = 1;
        }
    }
    if ((gStacks & kStackBitInet) != 0) {
#if !TARGET_API_MAC_CARBON
        if (gUseOpenTransportTCPIP == 0)
            _NetworkStackTickleMacTCP();
        else
#endif
        if (!tickled)
            _NetworkStackTickleOT();
    }
}

unsigned char NetworkStackGetActive(unsigned short mode)
{
    unsigned char available;

#if TARGET_API_MAC_CARBON
    if ((gStacks & (1 << mode)) != 0)
        available = 1;
    else
        available = _NetworkStackGetAvailOT(mode);
#else
    available = 0;
    if ((gStacks & (1 << mode)) != 0) {
        available = 1;
    } else {
        switch (mode) {
        case kStackInet:
            if (_IsOpenTransportTCPIPAvail())
                available = _NetworkStackGetAvailOT(mode);
            else
                available = _NetworkStackGetAvailMacTCP(mode);
            /* BUG: no break, the answer is AppleTalk's */
        case kStackAppleTalk:
            if (_IsOpenTransportATalkAvail())
                available = _NetworkStackGetAvailOT(mode);
            else
                available = _NetworkStackGetAvailATalk(mode);
            break;
        }
    }
#endif
    return available;
}

#if NOVA_VER <= 10006
short NetworkStackGetSelfAddress(unsigned short kind, NetAddress *out)
{
    int32_t err;
    ULong count;

    count = NetworkStackGetAddressList(kind, out, 1);
    err = kNetErrNoAddress;
    if (count != 0)
        err = 0;
    return err;
}
#endif

ULong NetworkStackGetAddressList(unsigned short kind, NetAddress *out, ULong max)
{
    NetAddress *p;
    ULong i;
    ULong count;

    p = out;
    count = 0;
    for (i = 0; i < max; i++) {
        AddressComposeEmpty(p);
        p++;
    }
    if ((gStacks & (1 << kind)) != 0) {
#if TARGET_API_MAC_CARBON
        count = _NetworkStackGetAddressListOT(kind, out, max);
#else
        if (kind == kStackInet) {
            count = gUseOpenTransportTCPIP ? _NetworkStackGetAddressListOT(kind, out, max)
                                           : _NetworkStackGetAddressListMacTCP(kind, out, max);
        } else if (kind == kStackAppleTalk) {
            count = gUseOpenTransportATalk ? _NetworkStackGetAddressListOT(kind, out, max)
                                           : _NetworkStackGetAddressListATalk(kind, out, max);
        }
#endif
    }
    return count;
}
