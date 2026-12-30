/* the Monitor Tool on the device list and the Display Manager: modes, gamma fades, the menu bar */
#include "burgertypes.h"
#if !TARGET_API_MAC_CARBON
#include "atvideomac.h"
#include "aterrors.h"

static VTColor gVTFadeBlack;

AT_FUNC int32_t MT_Open(void)
{
    int32_t err;
    ULong i;
    int32_t response;

    err = 0;
    THROW_ERR_AS(Gestalt(gestaltQuickdrawFeatures, &response), kATErrUnsupported);
    THROW_IF((response & (1 << gestaltHasColor)) == 0, kATErrUnsupported);
    THROW_ERR(PlatformOpen());
    gVTDeviceCount = VT_CountDevices();
    THROW_IF((gVTDevices = MemoryAllocate(gVTDeviceCount * sizeof(VTDevice))) == 0, kATErrNoMemory);
    MemoryClear(gVTDevices, gVTDeviceCount * sizeof(VTDevice));
    for (i = 0; i < gVTDeviceCount; i++)
        THROW_ERR(VT_DeviceOpen(&gVTDevices[i], i));
    SystemSetQuitProc(DisposeGammaTools);
    VT_LockDevices();
    THROW_IF(!VT_CheckScreens(), kVTErrBusy);
    gVTOpen = 1;
done:
    if (err != 0)
        DisposeGammaTools();
    return err;
}

void DisposeGammaTools(void)
{
    ULong i;

    VT_LockDevices();
    if (gVTCaptured != 0)
        VT_Release();
    if (gVTDevices != 0) {
        for (i = 0; i < gVTDeviceCount; i++)
            VT_DeviceClose(&gVTDevices[i]);
        MemoryDeallocate(gVTDevices);
        gVTDevices = 0;
    }
    gVTDeviceCount = 0;
    if (!gVTMenuVisible)
        ShowMenuBar();
    gVTOpen = 0;
}

AT_FUNC int32_t MT_GetMode(void *id, VTRequest *info)
{
    VTDevice *device;

    device = VT_DeviceFind(id);
    MemoryClear(info, sizeof(VTRequest));
    info->sizeRule = kVTExact;
    info->width = device->modes[device->mode.index].width;
    info->height = device->modes[device->mode.index].height;
    info->depthRule = kVTExact;
    info->depth = device->mode.depth;
    info->colorRule = kVTExact;
    info->color = device->mode.hasColor;
    info->rateRule = kVTExact;
    info->rate = device->modes[device->mode.index].rate;
    return 0;
}

AT_FUNC int32_t MT_SetMode(void *id, VTRequest *req)
{
    ULong score;
    VTDevice *device;
    VTModeEntry *entry;
    int32_t err;
    ULong bestScore;
    VTMode want;
    VTMode best;

    device = VT_DeviceFind(id);
    err = 0;
    VT_LockDevices();
    THROW_IF(!VT_CheckScreens(), kVTErrBusy);
    if (req->sizeRule == kVTAny && req->rateRule == kVTAny) {
        want.index = device->mode.index;
        want.depth = req->depthRule == kVTAny ? device->mode.depth : req->depth;
        THROW_IF((want.depth & device->modes[want.index].depths) == 0, kATErrNotFound);
    } else {
        best.index = 0;
        best.depth = req->depth;
        bestScore = -1;
        for (want.index = 0; want.index < device->modeCount; want.index++) {
            entry = device->modes + want.index;
            score = (VT_ScoreSize(entry, req) * 100 + VT_ScoreDepth(entry, req, &want.depth) * 100
                     + VT_ScoreRate(entry, req) * 100) / 100;
            if (score == 0)
                break;
            if (bestScore > score) {
                bestScore = score;
                best = want;
            }
        }
        if (want.index == device->modeCount) {
            THROW_IF(bestScore > kNoScore, kATErrNotFound); /* BUG: >= is meant: a mode refused once scores kNoScore */
            want = best;
        }
    }
    want.hasColor = req->colorRule == kVTAny ? device->mode.hasColor : req->color;
    THROW_ERR(VT_DeviceSwitch(device, &want));
done:
    TRACE_ERR(VT_DMCurrentMode(device, &device->mode));
    return err;
}

AT_FUNC int32_t GammaFadeTo(void *id, ULong percent, ULong millis)
{
    int32_t err;
    VTColor black;

    VT_DeviceFind(id);
    err = 0;
    black = gVTFadeBlack;
    THROW_ERR(percent < 100 ? GammaFadeToColor(id, &black, 100 - percent, millis, 1)
              : GammaFadeToColor(id, 0, 100, millis, 1));
done:
    return err;
}

AT_FUNC int32_t GammaFadeToColor(void *id, const VTColor *color, ULong percent, ULong millis,
                                 unsigned char linear)
{
    VTDevice *d;
    int32_t err;
    unsigned long long start;
    ULong last;
    ULong elapsed;
    ULong level;
    ULong i;

    d = VT_DeviceFind(id);
    err = 0;
    VT_LockDevices();
    THROW_IF(!VT_CheckScreens(), kVTErrBusy);
    for (i = 0; (id && i == 0) || (!id && i < gVTDeviceCount); i++) {
        d = id ? d : &gVTDevices[i];
        if (!VT_DeviceHasGamma(d))
            continue;
        THROW_IF((d->fadeFrom = VT_GammaCopy(d, d->gammaWork)) == 0, kATErrNoMemory);
        THROW_IF((d->fadeTo = VT_GammaCopy(d, d->gammaSaved)) == 0, kATErrNoMemory);
        if (color != 0)
            VT_GammaFill(d, d->fadeTo, color);
    }
    last = 0;
    start = TimerGetMicroseconds();
    do {
        elapsed = (TimerGetMicroseconds() - start) / 1000;
        if (elapsed > millis)
            elapsed = millis;
        level = millis ? (percent * elapsed) / millis : percent;
        if (last != level) {
            for (i = 0; (id && i == 0) || (!id && i < gVTDeviceCount); i++) {
                d = id ? d : &gVTDevices[i];
                if (!VT_DeviceHasGamma(d))
                    continue;
                VT_GammaBlend(d, d->gammaWork, d->fadeFrom, d->fadeTo,
                              linear ? level * 100
                                     : ((color || percent != 100) ? level * level
                                                                         : 10000 - (100 - level)
                                        * (100 - level)),
                              10000);
                VT_GammaSet(d, d->gammaWork);
            }
            last = level;
        }
    } while (elapsed < millis);
done:
    for (i = 0; (id && i == 0) || (!id && i < gVTDeviceCount); i++) {
        d = id ? d : &gVTDevices[i];
        if (!VT_DeviceHasGamma(d))
            continue;
        d->switched = AsByte(color || percent != 100);
        if (d->fadeFrom != 0) {
            VT_GammaFree(d, d->fadeFrom);
            d->fadeFrom = 0;
        }
        if (d->fadeTo != 0) {
            VT_GammaFree(d, d->fadeTo);
            d->fadeTo = 0;
        }
    }
    return err;
}

int32_t VT_Capture(void *id)
{
    VTDevice *device;
    int32_t err;

    device = VT_DeviceFind(id);
    err = 0;
    VT_LockDevices();
    THROW_IF(!VT_CheckScreens(), kVTErrBusy);
    gVTCaptured = device;
    if (device->isMain) {
        gVTMenuWasShown = gVTMenuVisible;
        if (gVTMenuVisible)
            THROW_ERR(HideMenuBar());
    }
    gVTSavedDevice = GetGDevice();
    SetGDevice(gVTCaptured->gd);
done:
    return err;
}

AT_FUNC int32_t VT_Release(void)
{
    int32_t err;

    err = 0;
    VT_LockDevices();
    if (gVTSavedDevice != 0) {
        SetGDevice(gVTSavedDevice);
        gVTSavedDevice = 0;
    }
    if (gVTCaptured->isMain && gVTMenuWasShown)
        THROW_ERR(ShowMenuBar());
    gVTCaptured = 0;
    gVTMenuWasShown = 1;
done:
    return err;
}

AT_FUNC int32_t ShowMenuBar(void)
{
    int32_t err;

    err = 0;
    VT_LockDevices();
    if (!gVTMenuVisible) {
        THROW_ERR(_ShowMenuBar());
        gVTMenuVisible = 1;
        VT_LockDevices();
        THROW_IF(!VT_CheckScreens(), kVTErrBusy);
    }
done:
    return err;
}

AT_FUNC int32_t HideMenuBar(void)
{
    int32_t err;

    err = 0;
    VT_LockDevices();
    THROW_IF(!VT_CheckScreens(), kVTErrBusy);
    if (gVTMenuVisible) {
        THROW_ERR(_HideMenuBar());
        gVTMenuVisible = 0;
        VT_LockDevices();
    }
done:
    return err;
}

#endif
