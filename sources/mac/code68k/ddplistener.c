/* the DDP socket listener: .MPP calls it with its arguments in registers, hence assembly; atnetatalk.c carries its words, sListenerCode */
#include <AppleTalk.h>
#include <Traps.h>

/* at A2, .MPP's variables: the frame's type and the DDP header behind it, which it has read */
#define kFrameType      3
#define kShortDDPFrame  1
#define kLength         4
#define kLengthMask     0x3ff
#define kHopMask        0x3c00
#define kShortToSocket  6
#define kShortFromSocket 7
#define kShortType      8
#define kLongFrom       10      /* network, the receiver's node, the sender's node */
#define kLongToNode     12
#define kLongFromSocket 15
#define kLongType       16
#define kShortHeader    5
#define kLongHeader     13

#define kReadRest       2       /* the entry at A4: reads D3 bytes to A3 and drops the rest */
#define kPageFaultFatal 5       /* _DebugUtil's selector */

/* DDPArrival and its packet */
#define kArrivalSocket  0
#define kArrivalType    1
#define kArrivalFrom    2
#define kArrivalHops    6
#define kArrivalUnused  8
#define kArrivalLength  10
#define kArrivalPacket  12

/* D1: the bytes still to read. The callback gives a DDPArrival for (socket, 0) and takes it back filled in. */
asm void ListenerDDP(void)
{
    bra.s   start
callback:
    dc.l    0
socket:
    dc.l    0
paged:
    dc.l    0
start:
    movem.l d1/a0-a4, -(a7)
    lea     paged, a0
    move.l  (a0), d0
    tst.l   d0
    beq.s   ask
    moveq   #kPageFaultFatal, d0
    dc.w    _DebugUtil
    tst.b   d0
    bne.s   drop            /* BUG: the registers stay on the stack */
ask:
    subq.w  #4, a7
    pea     0
    lea     socket, a0
    movea.l (a0), a0
    move.l  a0, -(a7)
    lea     callback, a0
    movea.l (a0), a0
    jsr     (a0)
    move.l  (a7)+, d0
    movem.l (a7)+, d1/a0-a4
    move.l  d0, d2
    bne.s   read
drop:
    clr.l   d3
    jsr     kReadRest(a4)
    bra.w   done
read:
    move.w  d1, d3
    movea.l d2, a3
    lea     kArrivalPacket(a3), a3
    movea.l (a3), a3
    jsr     kReadRest(a4)
    bne.w   done
    movea.l d2, a1
    clr.w   kArrivalSocket(a1)
    clr.w   kArrivalType(a1)
    clr.w   kArrivalUnused(a1)
    moveq   #0, d2
    move.w  kLength(a2), d0
    andi.w  #kHopMask, d0
    lsr.w   #2, d0
    lsr.w   #8, d0
    move.w  d0, kArrivalHops(a1)
    move.w  kLength(a2), d1
    andi.w  #kLengthMask, d1
    move.b  kFrameType(a2), d0
    cmpi.b  #kShortDDPFrame, d0
    beq.s   short_header
    move.b  kLongType(a2), kArrivalType(a1)
    move.b  kLongToNode(a2), kArrivalSocket(a1)
    move.l  kLongFrom(a2), d2
    lsl.w   #8, d2
    move.b  kLongFromSocket(a2), d2
    sub.w   #kLongHeader, d1
    bra.s   report
short_header:
    move.b  kShortType(a2), kArrivalType(a1)
    move.b  kShortToSocket(a2), kArrivalSocket(a1)
    move.b  kShortFromSocket(a2), d2
    lsl.w   #8, d2
    subq.w  #kShortHeader, d1
report:
    move.l  d2, kArrivalFrom(a1)
    move.w  d1, kArrivalLength(a1)
    subq.w  #4, a7
    move.l  a1, -(a7)
    lea     socket, a0
    movea.l (a0), a0
    move.l  a0, -(a7)
    lea     callback, a0
    movea.l (a0), a0
    jsr     (a0)
    addq.w  #4, a7
done:
    rts
    dc.w    0
}
