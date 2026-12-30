/* the Monitor Tool's devices: opened, closed, switched, their modes scored */
#include "burgertypes.h"
#if !TARGET_API_MAC_CARBON
#include "atvideomac.h"
#include "aterrors.h"

unsigned char gVTMenuVisible = 1;
unsigned char gVTMenuWasShown = 1;
static VTColor gVTSwitchBlack;
GDHandle gVTSavedDevice;
VTDevice *gVTCaptured;
ULong gVTDeviceCount;
VTDevice *gVTDevices;
unsigned char gVTOpen;

unsigned short VT_CountDevices(void)
{
    ULong count;
    GDHandle gd;

    count = 0;
    for (gd = GetDeviceList(); gd != 0; gd = GetNextDevice(gd)) {
        if (TestDeviceAttribute(gd, screenDevice) && TestDeviceAttribute(gd, screenActive))
            count++;
    }
    return count;
}

int32_t VT_DeviceOpen(VTDevice *device, unsigned short index)
{
    int32_t err;
    GDHandle gd;
    ULong i;
    ULong last;
    GDHandle saved;

    err = 0;
    if (index == 0) {
        gd = GetMainDevice();
    } else {
        for (gd = GetDeviceList(); gd != 0; gd = GetNextDevice(gd)) {
            if (TestDeviceAttribute(gd, screenDevice) && TestDeviceAttribute(gd, screenActive)
                && !TestDeviceAttribute(gd, mainScreen)) {
                if (--index == 0)
                    break;
            }
        }
    }
    THROW_IF(gd == 0, kATErrNotFound);
    device->gd = gd;
    saved = GetGDevice();
    SetGDevice(device->gd);
    last = (*(*(*device->gd)->gdPMap)->pmTable)->ctSize;
    for (i = 0; i <= last; i++) {
        ProtectEntry(i, 0);
        ReserveEntry(i, 0);
        ProtectEntry(i, 0);
    }
    SetGDevice(saved);
    device->isMain = index ? (unsigned char)0 : (unsigned char)1; /* BUG: index is 0 here for every screen found */
    THROW_ERR(VT_DeviceModes(device));
    TRACE_ERR(VT_DMCurrentMode(device, &device->saved));
    TRACE_ERR(VT_DMCurrentMode(device, &device->mode));
    device->ready = 1;
    if (VT_DeviceIsIndexed(device)) {
        THROW_IF((device->clutSaved = VT_ClutCopy(device)) == 0, kATErrNoMemory);
        THROW_IF((device->clutWork = VT_ClutCopy(device)) == 0, kATErrNoMemory);
    }
    if (VT_DeviceHasGamma(device)) {
        THROW_IF((device->gammaSaved = VT_GammaGet(device)) == 0, kATErrNoMemory);
        THROW_IF((device->gammaWork = VT_GammaCopy(device, device->gammaSaved)) == 0, kATErrNoMemory);
    }
done:
    return err;
}

void VT_DeviceClose(VTDevice *device)
{
    if (device->ready) {
        if (gVTOpen)
            VT_DeviceSwitch(device, &device->saved);
        device->ready = 0;
    }
    if (device->modes != 0) {
        MemoryDeallocate(device->modes);
        device->modes = 0;
    }
    if (device->clutSaved != 0) {
        if (gVTOpen)
            VT_ClutSet(device, device->clutSaved);
        MemoryDeallocate(device->clutSaved);
        device->clutSaved = 0;
    }
    if (device->clutWork != 0) {
        MemoryDeallocate(device->clutWork);
        device->clutWork = 0;
    }
    if (device->clutFrom != 0) {
        MemoryDeallocate(device->clutFrom);
        device->clutFrom = 0;
    }
    if (device->clutTo != 0) {
        MemoryDeallocate(device->clutTo);
        device->clutTo = 0;
    }
    if (device->gammaSaved != 0) {
        if (gVTOpen)
            VT_GammaSet(device, device->gammaSaved);
        VT_GammaFree(device, device->gammaSaved);
        device->gammaSaved = 0;
    }
    if (device->gammaWork != 0) {
        VT_GammaFree(device, device->gammaWork);
        device->gammaWork = 0;
    }
    if (device->fadeFrom != 0) {
        VT_GammaFree(device, device->fadeFrom);
        device->fadeFrom = 0;
    }
    if (device->fadeTo != 0) {
        VT_GammaFree(device, device->fadeTo);
        device->fadeTo = 0;
    }
}

int32_t VT_DeviceSwitch(VTDevice *device, VTMode *mode)
{
    int32_t err;
    unsigned char faded;
    VTColor black;

    err = 0;
    faded = 0;
    black = gVTSwitchBlack;
    if (mode->index != device->mode.index || mode->depth != device->mode.depth
        || mode->hasColor != device->mode.hasColor) {
        if (!device->switched) {
            THROW_ERR(GammaFadeToColor(device, &black, 100, kFadeMillis, 0));
            faded = 1;
        }
        THROW_ERR(VT_DMSetMode(device, mode));
        if (device->clutWork != 0) {
            MemoryDeallocate(device->clutWork);
            device->clutWork = 0;
        }
        if (VT_DeviceIsIndexed(device)) {
            THROW_IF((device->clutWork = VT_ClutCopy(device)) == 0, kATErrNoMemory);
        }
    }
done:
    if (faded) {
        TRACE_ERR(GammaFadeToColor(device, 0, 100, kFadeMillis, 0));
    }
    TRACE_ERR(VT_DMCurrentMode(device, &device->mode));
    return err;
}

ULong VT_ScoreSize(VTModeEntry *entry, VTRequest *req)
{
    ULong result;
    ULong score;

    score = kNoScore;
    result = score;
    switch (req->sizeRule) {
    case kVTAny:
        result = 0;
        break;
    case kVTExact:
        if (entry->excluded) {
            result = score;
            break;
        }
        if (entry->unsafe) {
            result = score;
            break;
        }
        if (entry->width == req->width && entry->height == req->height) {
            result = 0;
            break;
        }
        result = kNoScore;
        break;
    case kVTAtMost:
        if (entry->excluded) {
            result = score;
            break;
        }
        if (entry->unsafe) {
            result = score;
            break;
        }
        if (entry->width == req->width && entry->height == req->height) {
            result = 0;
            break;
        }
        if (entry->width > req->width && entry->height > req->height) { /* BUG: || is meant */
            result = kNoScore;
            break;
        }
        result = (req->width - entry->width) + (req->height - entry->height);
        break;
    case kVTAtLeast:
        if (entry->excluded) {
            result = score;
            break;
        }
        if (entry->unsafe) {
            result = score;
            break;
        }
        if (entry->width == req->width && entry->height == req->height) {
            result = 0;
            break;
        }
        if (entry->width < req->width && entry->height < req->height) { /* BUG: || is meant */
            result = kNoScore;
            break;
        }
        result = (entry->width - req->width) + (entry->height - req->height);
        break;
    }
    return result;
}

ULong VT_ScoreRate(VTModeEntry *entry, VTRequest *req)
{
    ULong score;

    score = kNoScore;
    switch (req->rateRule) {
    case kVTAny:
        score = 0;
        break;
    case kVTExact:
        if (entry->rate == req->rate)
            score = 0;
        else
            score = kNoScore;
        break;
    case kVTAtMost:
        if (entry->rate == req->rate) {
            score = 0;
            break;
        }
        if (entry->rate > req->rate) {
            score = kNoScore;
            break;
        }
        score = req->rate - entry->rate;
        break;
    case kVTAtLeast:
        if (entry->rate == req->rate) {
            score = 0;
            break;
        }
        if (entry->rate < req->rate) {
            score = kNoScore;
            break;
        }
        score = entry->rate - req->rate;
        break;
    }
    return score;
}

ULong VT_ScoreDepth(VTModeEntry *entry, VTRequest *req, ULong *depth)
{
    ULong score;

    score = kNoScore;
    *depth = req->depth;
    switch (req->depthRule) {
    case kVTAny:
        score = 0;
        if (*depth < entry->depthMin)
            *depth = entry->depthMin;
        if (*depth > entry->depthMax)
            *depth = entry->depthMax;
        break;
    case kVTExact:
        if (entry->depths & req->depth) {
            score = 0;
            break;
        }
        score = kNoScore;
        if (*depth < entry->depthMin)
            *depth = entry->depthMin;
        if (*depth > entry->depthMax)
            *depth = entry->depthMax;
        break;
    case kVTAtMost:
        if (entry->depths & req->depth) {
            score = 0;
            break;
        }
        if (entry->depthMin > req->depth) {
            score = kNoScore;
            *depth = entry->depthMin;
            break;
        }
        score = kNoScore;
        *depth = entry->depthMin; /* BUG: the same limit on both arms; the larger depth was meant here */
        break;
    case kVTAtLeast:
        if (entry->depths & req->depth) {
            score = 0;
            break;
        }
        if (entry->depthMax < req->depth) {
            score = kNoScore;
            *depth = entry->depthMax;
            break;
        }
        score = kNoScore;
        *depth = entry->depthMax; /* BUG: the same limit on both arms; the smaller depth was meant here */
        break;
    }
    return score;
}

unsigned char VT_DeviceHasGamma(VTDevice *device)
{
    unsigned char has;

    has = 0;
    if ((*device->gd)->gdType != fixedType)
        has = 1;
    return has;
}

unsigned char VT_DeviceIsIndexed(VTDevice *device)
{
    GDPtr gd;
    unsigned char indexed;

    gd = *device->gd;
    indexed = 0;
    if ((*gd->gdPMap)->pixelSize <= 8 && gd->gdType <= 1) /* clutType or fixedType */
        indexed = 1;
    return indexed;
}

VTDevice *VT_DeviceFind(void *id)
{
    VTDevice *found;
    ULong i;

    found = 0;
    if (gVTDevices != 0) {
        for (i = 0; i < gVTDeviceCount; i++) {
            if (id == (void *)(i + 1))
                break;
        }
        if (i < gVTDeviceCount)
            found = gVTDevices + i;
    }
    if (found == 0 && gVTDevices != 0) {
        for (i = 0; i < gVTDeviceCount; i++) {
            if (id == &gVTDevices[i])
                break;
        }
        if (i < gVTDeviceCount)
            found = gVTDevices + i;
    }
    if (found == 0 && gVTDevices != 0) {
        for (i = 0; i < gVTDeviceCount; i++) {
            if (id == gVTDevices[i].gd)
                break;
        }
        if (i < gVTDeviceCount)
            found = gVTDevices + i;
    }
    return found;
}

#endif
