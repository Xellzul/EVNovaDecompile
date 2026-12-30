/* what the Open Transport files share */
#ifndef ATNETOT_H
#define ATNETOT_H

#include <OpenTransport.h>
#include <OpenTptClient.h>
#include <OpenTptInternet.h>
#include <OpenTptAppleTalk.h>

#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "atnetmac.h"
#include "memorymac.h"
#if TARGET_API_MAC_CARBON
#include <Multiprocessing.h>
#endif

/* a Carbon client passes its context, 0 here, and its notifiers are UPPs */
#if TARGET_API_MAC_CARBON
#define InitOpenTransport() InitOpenTransportInContext(kInitOTForApplicationMask, 0)
#define CloseOpenTransport() CloseOpenTransportInContext(0)
#define OTOpenEndpoint(c, o, i, e) OTOpenEndpointInContext(c, o, i, e, 0)
#define OTOpenMapper(c, o, e) OTOpenMapperInContext(c, o, e, 0)
#define kResolverNotifier gResolverNotifyUPP
#define kDatagramNotifier gDatagramNotifyUPP
#define kStreamNotifier gStreamNotifyUPP
#else
#define kResolverNotifier _ResolverNotifyOT
#define kDatagramNotifier _DatagramNotifyOT
#define kStreamNotifier _StreamNotifyOT
#endif

#define kFlagReset          16 /* of a stream */

extern unsigned char gOTInitialized;
extern int32_t gOTSocketCount;
#if TARGET_API_MAC_CARBON
extern unsigned char gOTContextOpen;
extern OTNotifyUPP gResolverNotifyUPP;
extern OTNotifyUPP gDatagramNotifyUPP;
extern OTNotifyUPP gStreamNotifyUPP;
#endif
extern int32_t _GetOpenTransportFlagshipName(char *out);
extern void _GetOpenTransportATalkUniqueName(const char *name, char *out, ULong serial);
extern int32_t CriticalCreateFromOTProvider(void *lock, ProviderRef provider);
extern pascal void _ResolverNotifyOT(void *ref, OTEventCode code, OTResult result, void *cookie);
extern pascal void _DatagramNotifyOT(void *ref, OTEventCode code, OTResult result, void *cookie);
extern pascal void _StreamNotifyOT(void *ref, OTEventCode code, OTResult result, void *cookie);

/* the work of a notifier: no other one of the provider runs meanwhile */
#define EnterNotifier(provider, entered) \
    do { entered = OTEnterNotifier(provider); SystemEnterCallback(0); } while (0)
#define LeaveNotifier(provider, entered) \
    do { SystemLeaveCallback(0); if (entered) OTLeaveNotifier(provider); } while (0)

#endif
