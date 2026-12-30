/* the network layer's stacks: Open Transport, MacTCP and AppleTalk */
#ifndef ATNETMAC_H
#define ATNETMAC_H

#include "atplatform.h"

/* a socket's flags' bits (16 on: each kind's own), the rest is in ambrosia.h */
#define kFlagSocket         0
#define kFlagHasName        1
#define kFlagData           2
#define kFlagNoBuffer       4
#define kFlagBusy           6
#define kFlagSendBusy       7
#define kFlagSendRetry      8 /* Open Transport had no memory */
#define kFlagFlow           9

#define kStackBitInet       1
#define kStackBitAppleTalk  2
#define kNameRetries        4 /* unique names tried */

#define kUnitNtryCnt        0x1d2 /* low memory: the unit table's length */
#define kDriverNameOffset   18 /* in a driver's header */

#define kMachineNameResource -16413 /* 'STR ', File Sharing's name for this Mac */

extern unsigned char gUseOpenTransportTCPIP;
extern unsigned char gUseOpenTransportATalk;

/* the socket events' hooks: atnetsock.c has them, on Windows reggie.c */
extern unsigned char (*gReggieSendFailedProc)(NetSocket *s, const NetAddress *from);
#if NOVA_VER <= 10006
extern int32_t (*gNT_ProbePreJoin)(NetSocket *s, ULong wait, NetAddress *server,
                                   const NetAddress *address, NetAddress *out);
#else
extern unsigned char (*gReggieSharedProc)(NetSocket *s);
extern unsigned char (*gReggiePacketProc)(NetSocket *s, const char *data, ULong length,
                               const NetAddress *from);
extern unsigned char (*gReggiePrejoinProc)(NetSocket *s, const NetAddress *local,
                                  const NetAddress *from);
extern int32_t (*gNT_MatchedProc)(NetSocket *s, const NetAddress *peer);
extern int32_t (*gNT_InvitedProc)(NetSocket *s, const NetAddress *peer);
#endif

extern void AddressComposeATalk(NetAddress *a, unsigned short net, unsigned char node,
                                unsigned char socket, unsigned char type);
extern void AddressDecomposeATalk(const NetAddress *a, unsigned short *net, unsigned char *node,
                                  unsigned char *socket, unsigned char *type);
extern int32_t _NetworkStackLoadOT(ULong wanted);
extern void _NetworkStackUnloadOT(void);
extern void _NetworkStackTickleOT(void);
extern unsigned char _NetworkStackGetAvailOT(unsigned short mode);
extern ULong _NetworkStackGetAddressListOT(unsigned short kind, NetAddress *out, ULong max);
extern unsigned char _IsOpenTransportTCPIPAvail(void);
extern unsigned char _IsOpenTransportTCPIPEnabled(void);
extern unsigned char _IsOpenTransportTCPIPActive(void);
extern unsigned char _IsOpenTransportATalkAvail(void);
extern unsigned char _IsOpenTransportATalkEnabled(void);
extern unsigned char _IsOpenTransportATalkActive(void);
extern short gMacTCPRefNum;
extern int32_t _NetworkStackLoadMacTCP(void);
extern void _NetworkStackUnloadMacTCP(void);
extern void _NetworkStackTickleMacTCP(void);
extern unsigned char _NetworkStackGetAvailMacTCP(unsigned short mode);
extern ULong _NetworkStackGetAddressListMacTCP(unsigned short kind, NetAddress *out, ULong max);
extern int32_t _NetworkStackLoadATalk(void);
extern void _NetworkStackUnloadATalk(void);
extern void _NetworkStackTickleATalk(void);
extern unsigned char _NetworkStackGetAvailATalk(unsigned short mode);
extern ULong _NetworkStackGetAddressListATalk(unsigned short kind, NetAddress *out, ULong max);
extern void MakeUniqueNBPName(const char *name, char *out, ULong serial);

extern NetResolver *_ResolverCreateOT(NetStackID stack, void *refcon, NetProc proc, MutexList *doneList,
                                      MutexList *freeList);
extern NetResolver *_ResolverCreateMacTCP(NetStackID stack, void *refcon, NetProc proc, MutexList *doneList,
                                          MutexList *freeList);
extern NetResolver *_ResolverCreateNBP(NetStackID stack, void *refcon, NetProc proc, MutexList *doneList,
                                       MutexList *freeList);
extern void _ResolverTickleOT(NetSocket *s);
extern void _ResolverTickleMacTCP(struct DNRResolver *r);
extern void _ResolverTickleNBP(struct NBPResolver *r);
extern void _ResolverDisposeOT(struct OTResolver *r);
extern void _ResolverDisposeMacTCP(struct DNRResolver *r);
extern void _ResolverDisposeNBP(struct NBPResolver *r);
extern int32_t _ResolverOpenOT(void *ref);
extern int32_t _ResolverOpenMacTCP(struct DNRResolver *r);
extern int32_t _ResolverOpenNBP(struct NBPResolver *r);
extern int32_t _ResolveNameOT(void *ref, NetLookup *lookup);
extern int32_t _ResolveNameMacTCP(void *ref, NetLookup *lookup);
extern int32_t _ResolveNameNBP(void *ref, NetLookup *lookup);
extern void _ResolverCloseOT(void *ref);
extern void _ResolverCloseMacTCP(struct DNRResolver *r);
extern void _ResolverCloseNBP(struct NBPResolver *r);
extern NetSocket *_DatagramCreateOT(NetStackID stack, void *refcon, NetProc proc, MutexList *sentList,
                                    MutexList *freeList, MutexList *recvList, MutexList *expeditedList);
extern NetSocket *_DatagramCreateMacTCP(NetStackID stack, void *refcon, NetProc proc, MutexList *sentList,
                                        MutexList *freeList, MutexList *recvList, MutexList *expeditedList);
extern NetSocket *_DatagramCreateDDP(NetStackID stack, void *refcon, NetProc proc, MutexList *sentList,
                                     MutexList *freeList, MutexList *recvList, MutexList *expeditedList);
extern void _DatagramTickleOT(NetSocket *ref);
extern void _DatagramTickleMacTCP(NetSocket *ref);
extern void _DatagramTickleDDP(NetSocket *ref);
extern void _DatagramDisposeOT(struct OTSocket *s);
extern void _DatagramDisposeMacTCP(struct UDPMacTCP *s);
extern void _DatagramDisposeDDP(struct DDPSocket *s);
extern int32_t _DatagramControlOT(void *ref, void *out, ULong option, ULong value);
extern int32_t _DatagramControlMacTCP(struct UDPMacTCP *s, void *out, ULong option, ULong value);
extern int32_t _DatagramControlDDP(struct DDPSocket *s, void *out, ULong option, ULong value);
extern int32_t _DatagramOpenOT(void *ref, NetAddress *address);
extern int32_t _DatagramOpenMacTCP(void *ref, NetAddress *address);
extern int32_t _DatagramOpenDDP(void *ref, NetAddress *address);
extern int32_t _DatagramSendOT(struct OTSocket *s, NetPacket *packet);
extern int32_t _DatagramSendMacTCP(void *ref, NetPacket *packet);
extern int32_t _DatagramSendDDP(void *ref, NetPacket *packet);
extern void _DatagramCloseOT(void *ref, unsigned char graceful);
extern void _DatagramCloseMacTCP(struct UDPMacTCP *s, unsigned char graceful);
extern void _DatagramCloseDDP(struct DDPSocket *s, unsigned char graceful);
extern int32_t _DatagramGetAddressOT(struct OTSocket *s, NetAddress *out);
extern int32_t _DatagramGetAddressMacTCP(void *ref, NetAddress *out);
extern int32_t _DatagramGetAddressDDP(struct DDPSocket *s, NetAddress *out);
extern NetStream *_StreamCreateOT(NetStackID stack, void *refcon, NetProc proc, MutexList *sentList,
                                  MutexList *freeList, MutexList *recvList, MutexList *expeditedList);
extern NetStream *_StreamCreateMacTCP(NetStackID stack, void *refcon, NetProc proc, MutexList *sentList,
                                      MutexList *freeList, MutexList *recvList, MutexList *expeditedList);
extern NetStream *_StreamCreateADSP(NetStackID stack, void *refcon, NetProc proc, MutexList *sentList,
                                    MutexList *freeList, MutexList *recvList, MutexList *expeditedList);
extern void _StreamTickleOT(struct OTStream *s);
extern void _StreamTickleMacTCP(struct TCPMacTCP *s);
extern void _StreamTickleADSP(NetStream *s);
extern void _StreamDisposeOT(NetSocket *sock);
extern void _StreamDisposeMacTCP(NetSocket *sock);
extern void _StreamDisposeADSP(NetSocket *sock);
extern int32_t _StreamAcceptServerOT(struct OTStream *s, void *other);
extern int32_t _StreamAcceptServerMacTCP(void *ref, void *other);
extern int32_t _StreamAcceptServerADSP(void *ref, void *other);
extern int32_t _StreamOpenClientOT(void *ref, NetAddress *local, const NetAddress *remote, ULong timeout);
extern int32_t _StreamOpenClientMacTCP(struct TCPMacTCP *s, NetAddress *local, const NetAddress *remote,
                                       ULong timeout);
extern int32_t _StreamOpenClientADSP(void *ref, NetAddress *local, const NetAddress *remote, ULong timeout);
extern int32_t _StreamSendOT(struct OTStream *s, NetChunk *chunk);
extern int32_t _StreamSendMacTCP(void *ref, NetChunk *chunk);
extern int32_t _StreamSendADSP(void *ref, NetChunk *chunk);
extern int32_t _StreamFlushOT(NetSocket *sock);
extern int32_t _StreamFlushMacTCP(NetSocket *sock);
extern int32_t _StreamFlushADSP(NetSocket *sock);
extern void _StreamCloseOT(NetSocket *sock, unsigned char graceful);
extern void _StreamCloseMacTCP(NetSocket *sock, unsigned char graceful);
extern void _StreamCloseADSP(NetSocket *sock, unsigned char graceful);
extern int32_t _StreamGetAddressOT(struct OTStream *s, NetAddress *local, NetAddress *remote);
extern int32_t _StreamGetAddressMacTCP(struct TCPMacTCP *s, NetAddress *local, NetAddress *remote);
extern int32_t _StreamGetAddressADSP(void *ref, NetAddress *local, NetAddress *remote);

#endif
