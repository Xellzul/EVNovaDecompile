/* MacTCP: the driver and its addresses */
#include <Devices.h>
#include <MacTCP.h>

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "atnetmac.h"

#if !TARGET_API_MAC_CARBON

#define kMacTCPVersion      'mtcp'

short gMacTCPRefNum;

static short UnitCount(void)
{
    return *(short *)kUnitNtryCnt;
}

int32_t _NetworkStackLoadMacTCP(void)
{
    int32_t response;
    int32_t err;

    err = 0;
    response = 0;
    THROW_ERR_AS(Gestalt(kMacTCPVersion, &response), kNetErrNoStack);
    THROW_ERR_AS(OpenDriver("\p.ipp", &gMacTCPRefNum), kNetErrNoStack);
done:
    return err;
}

void _NetworkStackUnloadMacTCP(void)
{
    _EndpointDisposeAll();
}

void _NetworkStackTickleMacTCP(void)
{
    _EndpointTickleAll();
}

unsigned char _NetworkStackGetAvailMacTCP(unsigned short mode)
{
    unsigned char available;
    int32_t response;
    short refNum;
    DCtlHandle h;
    Str255 name;
    StringPtr driver;

    available = 0;
    if (Gestalt(kMacTCPVersion, &response) == 0) {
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
            if (EqualString(name, "\p.ipp", false, true)) {
                available = ((*h)->dCtlFlags & dOpenedMask) != 0;
                break;
            }
        }
    }
    return available;
}

ULong _NetworkStackGetAddressListMacTCP(unsigned short kind, NetAddress *out, ULong max)
{
    GetAddrParamBlock pb;
    NetAddress *p;
    ULong i;
    ULong count;

    p = out;
    count = 0;
    for (i = 0; i < max; i++) {
        AddressComposeEmpty(p);
        p++;
    }
    pb.ioCompletion = 0;
    pb.ioResult = 0;
    pb.ioCRefNum = gMacTCPRefNum;
    pb.csCode = ipctlGetAddr;
    pb.ourAddress = 0;
    pb.ourNetMask = 0;
    if (PBControlSync((ParmBlkPtr)&pb) == 0) {
        if (count < max)
            AddressComposeTCPIP(out++, 0, pb.ourAddress);
        if (count + 1 < max)
            AddressComposeTCPIP(out++, 0, kLoopback);
        count = 2;
    }
    return count;
}

#endif
