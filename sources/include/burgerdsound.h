/* the DirectSound interfaces BurgerLib's sound driver calls */

#ifndef BURGERDSOUND_H
#define BURGERDSOUND_H

#include "burgertypes.h"
#include "burger.h"
#include "burgerddraw.h"
#include "win32.h"

struct IDirectSound;
struct IDirectSoundBuffer;

/* DSBUFFERDESC */
typedef struct DSBUFFERDESC {
    ULong dwSize;
    ULong dwFlags;
    ULong dwBufferBytes;
    ULong dwReserved;
    struct WAVEFORMATEX *lpwfxFormat;
    GUID guid3DAlgorithm;
} DSBUFFERDESC;

#ifdef __cplusplus

/* classes in C++, as the SDK's DECLARE_INTERFACE gives them: a method call loads `this' and then the vtable through it */
struct IDirectSound {
    virtual int32_t __stdcall QueryInterface(const void *iid, void **out) = 0;
    virtual ULong __stdcall AddRef(void) = 0;
    virtual ULong __stdcall Release(void) = 0;
    virtual int32_t __stdcall CreateSoundBuffer(const DSBUFFERDESC *desc, IDirectSoundBuffer **out,
                                             void *outer) = 0;
    virtual int32_t __stdcall GetCaps(void *caps) = 0;
    virtual int32_t __stdcall DuplicateSoundBuffer(IDirectSoundBuffer *in, IDirectSoundBuffer **out) = 0;
    virtual int32_t __stdcall SetCooperativeLevel(struct HWND__ *hwnd, ULong level) = 0;
};

struct IDirectSoundBuffer {
    virtual int32_t __stdcall QueryInterface(const void *iid, void **out) = 0;
    virtual ULong __stdcall AddRef(void) = 0;
    virtual ULong __stdcall Release(void) = 0;
    virtual int32_t __stdcall GetCaps(void *caps) = 0;
    virtual int32_t __stdcall GetCurrentPosition(ULong *play, ULong *write) = 0;
    virtual int32_t __stdcall GetFormat(struct WAVEFORMATEX *format, ULong size, ULong *written) = 0;
    virtual int32_t __stdcall GetVolume(int32_t *volume) = 0;
    virtual int32_t __stdcall GetPan(int32_t *pan) = 0;
    virtual int32_t __stdcall GetFrequency(ULong *freq) = 0;
    virtual int32_t __stdcall GetStatus(ULong *status) = 0;
    virtual int32_t __stdcall Initialize(IDirectSound *ds, const DSBUFFERDESC *desc) = 0;
    virtual int32_t __stdcall Lock(ULong offset, ULong bytes, void **p1, ULong *n1,
                                void **p2, ULong *n2, ULong flags) = 0;
    virtual int32_t __stdcall Play(ULong reserved1, ULong priority, ULong flags) = 0;
    virtual int32_t __stdcall SetCurrentPosition(ULong pos) = 0;
    virtual int32_t __stdcall SetFormat(const struct WAVEFORMATEX *format) = 0;
    virtual int32_t __stdcall SetVolume(int32_t volume) = 0;
    virtual int32_t __stdcall SetPan(int32_t pan) = 0;
    virtual int32_t __stdcall SetFrequency(ULong freq) = 0;
    virtual int32_t __stdcall Stop(void) = 0;
    virtual int32_t __stdcall Unlock(void *p1, ULong n1, void *p2, ULong n2) = 0;
    virtual int32_t __stdcall Restore(void) = 0;
};


#else

typedef struct DSoundVtbl {
    int32_t (__stdcall *QueryInterface)(struct IDirectSound *self, const void *iid, void **out);
    ULong (__stdcall *AddRef)(struct IDirectSound *self);
    ULong (__stdcall *Release)(struct IDirectSound *self);
    int32_t (__stdcall *CreateSoundBuffer)(struct IDirectSound *self, const DSBUFFERDESC *desc,
                                        struct IDirectSoundBuffer **out, void *outer);
    int32_t (__stdcall *GetCaps)(struct IDirectSound *self, void *caps);
    int32_t (__stdcall *DuplicateSoundBuffer)(struct IDirectSound *self, struct IDirectSoundBuffer *in,
                                           struct IDirectSoundBuffer **out);
    int32_t (__stdcall *SetCooperativeLevel)(struct IDirectSound *self, struct HWND__ *hwnd, ULong level);
} DSoundVtbl;

typedef struct IDirectSound {
    DSoundVtbl *vtbl;
} IDirectSound;

typedef struct DSoundBufferVtbl {
    int32_t (__stdcall *QueryInterface)(struct IDirectSoundBuffer *self, const void *iid, void **out);
    ULong (__stdcall *AddRef)(struct IDirectSoundBuffer *self);
    ULong (__stdcall *Release)(struct IDirectSoundBuffer *self);
    int32_t (__stdcall *GetCaps)(struct IDirectSoundBuffer *self, void *caps);
    int32_t (__stdcall *GetCurrentPosition)(struct IDirectSoundBuffer *self, ULong *play,
                                         ULong *write);
    int32_t (__stdcall *GetFormat)(struct IDirectSoundBuffer *self, struct WAVEFORMATEX *format,
                                ULong size, ULong *written);
    int32_t (__stdcall *GetVolume)(struct IDirectSoundBuffer *self, int32_t *volume);
    int32_t (__stdcall *GetPan)(struct IDirectSoundBuffer *self, int32_t *pan);
    int32_t (__stdcall *GetFrequency)(struct IDirectSoundBuffer *self, ULong *freq);
    int32_t (__stdcall *GetStatus)(struct IDirectSoundBuffer *self, ULong *status);
    int32_t (__stdcall *Initialize)(struct IDirectSoundBuffer *self, IDirectSound *ds,
                                 const DSBUFFERDESC *desc);
    int32_t (__stdcall *Lock)(struct IDirectSoundBuffer *self, ULong offset, ULong bytes,
                           void **p1, ULong *n1, void **p2, ULong *n2, ULong flags);
    int32_t (__stdcall *Play)(struct IDirectSoundBuffer *self, ULong reserved1,
                           ULong priority, ULong flags);
    int32_t (__stdcall *SetCurrentPosition)(struct IDirectSoundBuffer *self, ULong pos);
    int32_t (__stdcall *SetFormat)(struct IDirectSoundBuffer *self, const struct WAVEFORMATEX *format);
    int32_t (__stdcall *SetVolume)(struct IDirectSoundBuffer *self, int32_t volume);
    int32_t (__stdcall *SetPan)(struct IDirectSoundBuffer *self, int32_t pan);
    int32_t (__stdcall *SetFrequency)(struct IDirectSoundBuffer *self, ULong freq);
    int32_t (__stdcall *Stop)(struct IDirectSoundBuffer *self);
    int32_t (__stdcall *Unlock)(struct IDirectSoundBuffer *self, void *p1, ULong n1,
                             void *p2, ULong n2);
    int32_t (__stdcall *Restore)(struct IDirectSoundBuffer *self);
} DSoundBufferVtbl;

typedef struct IDirectSoundBuffer {
    DSoundBufferVtbl *vtbl;
} IDirectSoundBuffer;

#endif

/* WAVEFORMATEX's format tags */
#define WAVE_FORMAT_PCM              1
#define WAVE_FORMAT_ADPCM            2
#define WAVE_FORMAT_ALAW             6
#define WAVE_FORMAT_MULAW            7

#define DSBCAPS_PRIMARYBUFFER        0x00000001
#define DSBCAPS_STATIC               0x00000002
#define DSBCAPS_LOCSOFTWARE          0x00000008
#define DSBCAPS_CTRLFREQUENCY        0x00000020
#define DSBCAPS_CTRLPAN              0x00000040
#define DSBCAPS_CTRLVOLUME           0x00000080
#define DSBCAPS_STICKYFOCUS          0x00004000
#define DSBCAPS_GETCURRENTPOSITION2  0x00010000
#define DSBPLAY_LOOPING              0x00000001
#define DSBSTATUS_PLAYING            0x00000001
#define DSBSTATUS_LOOPING            0x00000004
#define DSSCL_PRIORITY               2

typedef int32_t (__stdcall *DirectSoundCreateProc)(void *guid, IDirectSound **out,
                                                void *outer);

#ifdef __cplusplus
extern "C" {
#endif

/* one voice */
typedef struct PrivSound_t {
    Word8 *SoundPtr;
    Word32 SoundLength;        /* these three as in RawSound_t too; the driver reads none */
    Word32 LoopStart;
    Word32 LoopEnd;
    void (*Proc)(void *data);  /* called when the voice stops */
    void *Data;
    struct RezHeader_t *SampleRezHeader;
    ULong *CookiePtr;          /* the caller's cookie, reset on stop */
    int32_t SampleResource;    /* resource number, or -1 */
    Word DataType;
    Word32 SampleRate;
    Word Pan;
    Word Volume;
    int32_t unk34;             /* stand-in: unused in BurgerLib */
    struct IDirectSoundBuffer *SampleHandle;
    WAVEFORMATEX Format;
} PrivSound_t;

typedef int32_t (*SoundProc)(PrivSound_t *sound, void *data);

extern PrivSound_t BurgerSamples[kMaxVoices + 1];
extern int32_t SoundIterator(SoundProc proc, void *data, int32_t cookie, int32_t firstOnly);

#ifdef __cplusplus
}
#endif

#endif
