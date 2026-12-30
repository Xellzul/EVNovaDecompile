/* the license renewal: a request to the registration server over TCP, through an HTTP proxy, or over UDP */
#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "atassert.h"
#include "rt3_mac.h"

#define kMaxLine 1024
#define kMaxValue 256
#define kMaxCopies 32
#define kMinCode 12
#define kTimeoutMs 10000
#define kTCPWait 10
#define kUDPWait 5

// MAC: _EncodeParameterSafe i386 0x000d5537 ppc 0x000e07f0
static void EncodeParameterSafe(char *dst, const char *src, ULong size)
{
    unsigned char c;
    ULong hi;
    ULong lo;

    while (size > 3 && (c = *src++) != 0) {
        if (c <= ' ' || (c & 0x80) != 0 || c == '&' || c == '%' || c == '/') {
            hi = (c >> 4) & 0xf;
            lo = c & 0xf;
            *dst++ = '%';
            *dst++ = hi <= 9 ? hi + '0' : hi + 'A' - 10;
            *dst++ = lo <= 9 ? lo + '0' : lo + 'A' - 10;
            size -= 3;
        } else {
            *dst++ = c;
            size--;
        }
    }
    *dst = 0;
}

// MAC: _RenewLicenseTCP i386 0x000d55c8 ppc 0x000e08a0
int32_t RenewLicenseTCP(char *server, char *proxy, char *product, char *name, char *copies, char *code,
                        char *newCode, char *message)
{
    int32_t err = 0;
    char line[kMaxLine];
    char *eol = 0;
    char encProduct[kMaxValue];
    char encName[kMaxValue];
    char encCode[kMaxValue];
    char encCopies[kMaxCopies];
    NetAddress address;
    MutexList sentQueue;
    MutexList recvQueue;
    NetStream *stream = 0;
    char *p;
    NetChunk *chunk = 0;
    ULong length;

    ASSERT(server != 0);
    ASSERT(product != 0);
    ASSERT(name != 0);
    ASSERT(copies != 0);
    ASSERT(code != 0);
    ASSERT(newCode != 0);
    ASSERT(message != 0);
    ASSERT(code != newCode);
    *newCode = 0;
    *message = 0;
    THROW_IF(*product == 0, kATErrBadParameter);
    THROW_IF(*name == 0, kATErrBadParameter);
    THROW_IF(*copies == 0, kATErrBadParameter);
    THROW_IF(*code == 0, kATErrBadParameter);
    THROW_IF(StringGetLength(code) < kMinCode, kATErrBadParameter);
    p = copies;
    /* BUG: a character cannot be below '0' and above '9', so a field without digits is accepted */
    while (*p != 0 && *p < '0' && *p > '9')
        p++;
    THROW_IF(*p == 0, kATErrBadParameter);
    MemoryClear(&sentQueue, sizeof(sentQueue));
    MemoryClear(&recvQueue, sizeof(recvQueue));
    THROW_ERR(SimpleResolve(0, proxy != 0 && *proxy != 0 ? proxy : server, &address));
    THROW_ERR(QueueCreate(&sentQueue));
    THROW_ERR(QueueCreate(&recvQueue));
    THROW_ERR(NetworkQueueFill(&sentQueue, kListStream, 4, kMaxLine));
    stream = StreamCreate(0, 0, 0, &sentQueue, &sentQueue, &recvQueue, &recvQueue);
    THROW_IF(stream == 0, kATErrNoMemory);
    THROW_ERR(StreamOpenClient(stream, 0, &address, kTimeoutMs));
    EncodeParameterSafe(encProduct, product, sizeof(encProduct));
    EncodeParameterSafe(encName, name, sizeof(encName));
    EncodeParameterSafe(encCopies, copies, sizeof(encCopies));
    EncodeParameterSafe(encCode, code, sizeof(encCode));
    StringFormatSafe(line, kMaxLine, "GET http://%s/p=%s&n=%s&c=%s&l=%s HTTP/1.1\r\n"
                     "Connection: Close\r\nPragma: no-cache\r\n\r\n", server, encProduct, encName,
                     encCopies, encCode);
    THROW_IF((chunk = QueueRemove(&sentQueue)) == 0, kATErrNoMemory);
    StringCopy(chunk->data, line);
    chunk->length = StringGetLength(line);
    THROW_ERR(StreamSend(stream, chunk));
    chunk = 0;
    line[0] = 0;
    eol = 0;
    while (StringGetLength(line) + 1 < kMaxLine) {
        THROW_IF((chunk = NetworkQueueWait(&recvQueue, kTCPWait)) == 0, kATErrTimedOut);
        if (chunk->length >= chunk->size)
            chunk->length = chunk->size - 1;
        chunk->data[chunk->length] = 0;
        StringAppendSafe(line, chunk->data, kMaxLine);
        QueueInsert(&sentQueue, chunk);
        chunk = 0;
        p = StringFindString(line, "\r\n\r\n");
        if (p != 0) {
            eol = StringFindString(p += 4, "\r\n");
            if (eol != 0)
                break;
        }
    }
    StreamClose(stream, 1);
    if (eol == 0) {
        StringCopy(message, "Server response invalid or incomplete");
    } else if (*p == '<') {
        StringCopy(message, "Renewal blocked by web proxy or firewall");
    } else {
        *eol = 0;
        MemoryCopy(line, p, eol - p + 1);
        eol = 0;
        p = StringTokenize(line, '\t', &eol);
        if (p != 0)
            StringCopySafe(newCode, p, kMaxValue);
        p = StringTokenize(line, '\t', &eol);
        if (p != 0) {
            length = StringGetLength(p);
            if (*p == '<' && p[length - 1] == '>') {
                p[length - 1] = 0;
                p++;
            }
            StringCopySafe(message, p, kMaxValue);
        }
    }
done:
    if (stream != 0)
        StreamDispose(stream);
    QueueEmpty(&recvQueue);
    QueueDispose(&recvQueue);
    QueueEmpty(&sentQueue);
    QueueDispose(&sentQueue);
    return err;
}

// MAC: _RenewLicenseUDP i386 0x000d5b23 ppc 0x000e0ce4
int32_t RenewLicenseUDP(char *server, char *product, char *name, char *copies, char *code, char *newCode,
                        char *message)
{
    int32_t err = 0;
    char line[kMaxLine];
    char *next;
    NetAddress address;
    MutexList sentQueue;
    MutexList recvQueue;
    NetSocket *dgram = 0;
    char *p;
    NetPacket *packet = 0;

    ASSERT(server != 0);
    ASSERT(product != 0);
    ASSERT(name != 0);
    ASSERT(copies != 0);
    ASSERT(code != 0);
    ASSERT(newCode != 0);
    ASSERT(message != 0);
    ASSERT(code != newCode);
    *newCode = 0;
    *message = 0;
    THROW_IF(*product == 0, kATErrBadParameter);
    THROW_IF(*name == 0, kATErrBadParameter);
    THROW_IF(*copies == 0, kATErrBadParameter);
    THROW_IF(*code == 0, kATErrBadParameter);
    THROW_IF(StringGetLength(code) < kMinCode, kATErrBadParameter);
    p = copies;
    /* BUG: a character cannot be below '0' and above '9', so a field without digits is accepted */
    while (*p != 0 && *p < '0' && *p > '9')
        p++;
    THROW_IF(*p == 0, kATErrBadParameter);
    MemoryClear(&sentQueue, sizeof(sentQueue));
    MemoryClear(&recvQueue, sizeof(recvQueue));
    THROW_ERR(SimpleResolve(0, server, &address));
    THROW_ERR(QueueCreate(&sentQueue));
    THROW_ERR(QueueCreate(&recvQueue));
    THROW_ERR(NetworkQueueFill(&sentQueue, kListDatagram, 4, kMaxLine));
    dgram = DatagramCreate(0, 0, 0, &sentQueue, &sentQueue, &recvQueue, &recvQueue);
    THROW_IF(dgram == 0, kATErrNoMemory);
    THROW_ERR(DatagramOpen(dgram, 0));
    StringFormatSafe(line, kMaxLine, "%s\t%s\t%s\t%s", product, name, copies, code);
    THROW_IF((packet = QueueRemove(&sentQueue)) == 0, kATErrNoMemory);
    AddressDuplicate(&packet->address, &address);
    StringCopy(packet->data, line);
    packet->length = StringGetLength(line);
    THROW_ERR(DatagramSend(dgram, packet));
    packet = 0;
    THROW_IF((packet = NetworkQueueWait(&recvQueue, kUDPWait)) == 0, kATErrTimedOut);
    if (packet->length >= packet->capacity)
        packet->length = packet->capacity - 1;
    packet->data[packet->length] = 0;
    next = 0;
    p = StringTokenize(packet->data, '\t', &next);
    if (p != 0)
        StringCopySafe(newCode, p, kMaxValue);
    p = StringTokenize(packet->data, '\t', &next);
    if (p != 0)
        StringCopySafe(message, p, kMaxValue);
    QueueInsert(&sentQueue, packet);
    packet = 0;
done:
    if (dgram != 0)
        DatagramDispose(dgram);
    QueueEmpty(&recvQueue);
    QueueDispose(&recvQueue);
    QueueEmpty(&sentQueue);
    QueueDispose(&sentQueue);
    return err;
}
