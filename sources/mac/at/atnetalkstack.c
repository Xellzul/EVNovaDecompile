/* AppleTalk before Open Transport: the stack and the unique name */
#include <Devices.h>
#include <AppleTalk.h>

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "atnetmac.h"
#include "atfilestr.h"

#if !TARGET_API_MAC_CARBON

static short UnitCount(void)
{
    return *(short *)kUnitNtryCnt;
}

int32_t _NetworkStackLoadATalk(void)
{
    int32_t err;

    err = 0;
    THROW_ERR_AS(MPPOpen(), kNetErrNoStack);
done:
    return err;
}

void _NetworkStackUnloadATalk(void)
{
    _EndpointDisposeAll();
}

void _NetworkStackTickleATalk(void)
{
    _EndpointTickleAll();
}

unsigned char _NetworkStackGetAvailATalk(unsigned short mode)
{
    unsigned char mpp;
    unsigned char dsp;
    DCtlHandle h;
    Str255 name;
    short refNum;
    StringPtr driver;

    mpp = 0;
    dsp = 0;
    for (refNum = -UnitCount(); refNum < 0; refNum++) {
        h = GetDCtlEntry(refNum);
        if (h == 0)
            continue;
        if (((*h)->dCtlFlags & dRAMBasedMask) != 0)
            driver = *(StringHandle)(*h)->dCtlDriver;
        else
            driver = (StringPtr)(*h)->dCtlDriver;
        driver += kDriverNameOffset;
        BlockMoveData(driver, name, *driver + 1);
        if (EqualString(name, "\p.MPP", false, true))
            mpp = ((*h)->dCtlFlags & dOpenedMask) != 0;
        if (EqualString(name, "\p.DSP", false, true))
            dsp = ((*h)->dCtlFlags & dOpenedMask) != 0;
        if (mpp && dsp)
            break;
    }
    return mpp && dsp;
}

ULong _NetworkStackGetAddressListATalk(unsigned short kind, NetAddress *out, ULong max)
{
    unsigned short net;
    unsigned short node;
    NetAddress *p;
    ULong i;
    ULong count;

    count = 0;
    ASSERT_STATE(IsMPPOpen());
    p = out;
    for (i = 0; i < max; i++) {
        AddressComposeEmpty(p);
        p++;
    }
    if (GetNodeAddress((short *)&node, (short *)&net) == 0) {
        if (count < max)
            AddressComposeATalk(out, net, node, 0, 0);
        count = 1;
    }
    return count;
}

void MakeUniqueNBPName(const char *name, char *out, ULong serial)
{
    static const char *hex = kHexDigits;
    int32_t n;

    ASSERT_STATE(IsMPPOpen());
    StringCopy(out, name);
    n = name[0] + 1;
    if (n != 0)
        BlockMoveData(name, out, n);
    if (serial != 0) {
        ULong v;
        int32_t m;

        v = (serial * 2 + 1) * TickCount();
        out[n] = '-';
        m = n + 1;
        out[m++] = hex[(v >> 12) & 0xf];
        out[m++] = hex[(v >> 8) & 0xf];
        out[m++] = hex[(v >> 4) & 0xf];
        out[m++] = hex[v & 0xf];
        out[0] = m - 1;
        out[m] = 0;
    }
    StringAppend(out, name + n);
}
#endif
