// COMPILE: -opt level=4,intrinsics,noieeefp -inline auto -align 4 -Cpp_exceptions off -proc pentium4 -lang c++ -bool off -str pool
// COMPILE-WHY: BurgerLib's line
/* BurgerLib SnDigitalSong: the song file names, and a decoder for each sound type */

#include "burgertypes.h"
#include "burger.h"
#include "burgerplat.h"
#include "codec.h"

#ifdef __cplusplus
extern "C" {
#endif

#define kSongDigits         2
#define kSongNumberAt       12                   /* the "00" in "9:Music:Song00.Wav" */
#define kDecoderCount       12
#define kSilence8Bit        0x80
#define kSoundTypeMask      0xFF                 /* the type below the flag bits */

#include "endianswap.h"

#define kLawChunk           4096
#define kMaceBuffer         4096
#define kMaceSamples        6                    /* bytes out per packed unit */
#define kADPCMMinBuffer     0x2000
#define kOggChunk           0x2000               /* bytes read per pull, and the int16 output area */

#define kOggNeedData        0                    /* OggState_t.State */
#define kOggFirstPage       1
#define kOggHeaders         2
#define kOggDecoding        3
#define kOggPCMWaiting      4
#define kOggDead            666

typedef struct MaceCodec_t {
    MACEState_t MaceData[2];
    Word32 LeftOver;                             /* packed bytes carried over */
    Word32 Stale;                                /* samples left in StaleBuffer */
    Word8 *StalePtr;
    Word8 DecodeBuffer[kMaceBuffer];
    Word8 StaleBuffer[8];
} MaceCodec_t;

typedef struct ADPCMCodec_t {
    Word LeftOver;
    Word Stale;
    Word8 *StalePtr;
    Word8 *DecodeBuffer;
    Word8 *StaleBuffer;                          /* one decoded block */
    Word DecodeBufferSize;
    Word PackChunkSize;
    Word SampleCount;
    Word UnpackChunkSize;
} ADPCMCodec_t;

typedef struct OggState_t {
    ogg_sync_state OggSyncState;
    ogg_stream_state OggStreamState;
    ogg_page OggPage;
    ogg_packet OggPacket;
    vorbis_info VorbisInfo;
    vorbis_comment VorbisComment;
    vorbis_dsp_state VorbisDspState;
    vorbis_block VorbisBlock;
    int convsize;
    Word32 State;
    int Tempi;
    Word8 LoadBuffer[kOggChunk];
} OggState_t;

// FUNCTION: EVNOVA 0x005024a0
Word32 DigitalMusicByte(DigitalMusicReadState_t *Input, Word Command, Word8 *DestPtr,
    Word32 Length)
{
    Word32 Remaining;
    Word32 Result;

    if (Command == MUSICCODECINIT) {
        Result = SOUNDTYPEBYTE;
    } else if (Command == MUSICCODECDECODE) {
        Remaining = Input->SoundLength - Input->BytesPlayed;
        if (!Remaining) {
            Result = -1;
        } else {
            if (Length > Remaining)
                Length = Remaining;
            Result = Input->ReadProc(Input->CallBackParm, DestPtr, Length);
            if (Result != -1)
                Input->BytesPlayed += Result;
        }
    } else {
        Result = 0;
    }
    return Result;
}

// FUNCTION: EVNOVA 0x00502510
Word32 DigitalMusicChar(DigitalMusicReadState_t *Input, Word Command, Word8 *DestPtr,
    Word32 Length)
{
    Word32 Remaining;
    Word32 Result;
    Word32 Count;

    if (Command == MUSICCODECINIT) {
        Result = SOUNDTYPEBYTE;
    } else if (Command == MUSICCODECDECODE) {
        Remaining = Input->SoundLength - Input->BytesPlayed;
        if (!Remaining) {
            Result = -1;
        } else {
            if (Length > Remaining)
                Length = Remaining;
            Result = Input->ReadProc(Input->CallBackParm, DestPtr, Length);
            if (Result != -1) {
                Input->BytesPlayed += Result;
                Count = Result >> 2;
                if (Count) {
                    do {
                        ((Word32 *)DestPtr)[0] ^= 0x80808080;
                        DestPtr += 4;
                    } while (--Count);
                }
                Count = Result & 3;
                if (Count) {
                    do {
                        DestPtr[0] = DestPtr[0] ^ 0x80;
                        ++DestPtr;
                    } while (--Count);
                }
            }
        }
    } else {
        Result = 0;
    }
    return Result;
}

// FUNCTION: EVNOVA 0x005025c0
Word32 DigitalMusicULaw(DigitalMusicReadState_t *Input, Word Command, Word8 *DestPtr,
    Word32 Length)
{
    Word8 Packed[kLawChunk];
    Word32 Result;
    Word32 Remaining;
    Word32 Chunk;
    int32_t Got;
    const short *Table;
    Word8 *Src;

    switch (Command) {
    case MUSICCODECINIT:
        Result = SOUNDTYPELSHORT;
        break;
    default:
        Result = 0;
        break;
    case MUSICCODECDECODE:
        Remaining = Input->SoundLength - Input->BytesPlayed;
        if (Remaining < 2) {
            Result = -1;
            break;
        }
        Result = 0;
        if (Length < 2)
            break;
        Length &= ~1;
        if (Length > Remaining)
            Length = Remaining;
        do {
            Chunk = Length >> 1;
            if (Chunk > kLawChunk)
                Chunk = kLawChunk;
            Got = Input->ReadProc(Input->CallBackParm, Packed, Chunk);
            if (!Got)
                break;
            if (Got == -1) {
                Input->BytesPlayed = Input->SoundLength;
                return Result;
            }
            Result += Got * 2;
            Length -= Got * 2;
            Table = UnpackULawTable;
            Src = Packed;
            do {
                ((short *)DestPtr)[0] = Table[Src[0]];
                ++Src;
                DestPtr += 2;
            } while (--Got);
        } while (Length);
        Input->BytesPlayed += Result;
        break;
    }
    return Result;
}

// FUNCTION: EVNOVA 0x00502710
Word32 DigitalMusicALaw(DigitalMusicReadState_t *Input, Word Command, Word8 *DestPtr,
    Word32 Length)
{
    Word8 Packed[kLawChunk];
    Word32 Result;
    Word32 Remaining;
    Word32 Chunk;
    int32_t Got;
    const short *Table;
    Word8 *Src;

    switch (Command) {
    case MUSICCODECINIT:
        Result = SOUNDTYPELSHORT;
        break;
    default:
        Result = 0;
        break;
    case MUSICCODECDECODE:
        Remaining = Input->SoundLength - Input->BytesPlayed;
        if (Remaining < 2) {
            Result = -1;
            break;
        }
        Result = 0;
        if (Length < 2)
            break;
        Length &= ~1;
        if (Length > Remaining)
            Length = Remaining;
        do {
            Chunk = Length >> 1;
            if (Chunk > kLawChunk)
                Chunk = kLawChunk;
            Got = Input->ReadProc(Input->CallBackParm, Packed, Chunk);
            if (!Got)
                break;
            if (Got == -1) {
                Input->BytesPlayed = Input->SoundLength;
                return Result;
            }
            Result += Got * 2;
            Length -= Got * 2;
            Table = UnpackALawTable;
            Src = Packed;
            do {
                ((short *)DestPtr)[0] = Table[Src[0]];
                ++Src;
                DestPtr += 2;
            } while (--Got);
        } while (Length);
        Input->BytesPlayed += Result;
        break;
    }
    return Result;
}

// FUNCTION: EVNOVA 0x00502860
Word32 DigitalMusicLShort(DigitalMusicReadState_t *Input, Word Command, Word8 *DestPtr,
    Word32 Length)
{
    Word32 Remaining;
    Word32 Result;

    switch (Command) {
    case MUSICCODECINIT:
        Result = SOUNDTYPELSHORT;
        break;
    default:
        Result = 0;
        break;
    case MUSICCODECDECODE:
        Remaining = Input->SoundLength - Input->BytesPlayed;
        if (Remaining < 2) {
            Result = -1;
            break;
        }
        Result = 0;
        if (Length >= 2) {
            Length &= ~1;
            if (Length > Remaining)
                Length = Remaining;
            Result = Input->ReadProc(Input->CallBackParm, DestPtr, Length);
            if (Result != -1)
                Input->BytesPlayed += Result;
        }
        break;
    }
    return Result;
}

// FUNCTION: EVNOVA 0x005028d0
Word32 DigitalMusicBShort(DigitalMusicReadState_t *Input, Word Command, Word8 *DestPtr,
    Word32 Length)
{
    Word32 Remaining;
    Word32 Result;
    Word32 Count;

    switch (Command) {
    case MUSICCODECINIT:
        Result = SOUNDTYPELSHORT;
        break;
    default:
        Result = 0;
        break;
    case MUSICCODECDECODE:
        Remaining = Input->SoundLength - Input->BytesPlayed;
        if (Remaining < 2) {
            Result = -1;
            break;
        }
        Result = 0;
        if (Length >= 2) {
            Length &= ~1;
            if (Length > Remaining)
                Length = Remaining;
            Result = Input->ReadProc(Input->CallBackParm, DestPtr, Length);
            if (Result != -1) {
                Input->BytesPlayed += Result;
                Count = Result >> 1;
                if (Count) {
                    do {
                        ((Word16 *)DestPtr)[0] = SwapUShort(((Word16 *)DestPtr)[0]);
                        DestPtr += 2;
                    } while (--Count);
                }
            }
        }
        break;
    }
    return Result;
}

// FUNCTION: EVNOVA 0x00502970
Word32 DigitalMusicMace3(DigitalMusicReadState_t *Input, Word Command, Word8 *DestPtr,
    Word32 Length)
{
    MaceCodec_t *Mace;
    Word32 Result;
    Word8 *Src;
    Word32 Count;
    Word Blocks;
    Word32 Want;
    Word InLength;
    Word32 Remaining;
    Word32 Bytes;
    Word32 Got;

    switch (Command) {
    case MUSICCODECINIT:
        Input->CompressStatePtr = AllocAPointerClear(sizeof(MaceCodec_t));
        Result = SOUNDTYPEBYTE;
        break;
    case MUSICCODECRESET:
        if (Input->CompressStatePtr)
            FastMemSet(Input->CompressStatePtr, 0, sizeof(MaceCodec_t));
    default:
        Result = 0;
        break;
    case MUSICCODECDECODE:
        Remaining = Input->SoundLength - Input->BytesPlayed;
        if (!Remaining) {
            Result = -1;
            break;
        }
        Mace = (MaceCodec_t *)Input->CompressStatePtr;
        if (Length > Remaining)
            Length = Remaining;
        Result = 0;
        Count = Mace->Stale;
        if (Count) {
            if (Count >= Length) {
                memcpy(DestPtr, Mace->StalePtr, Length);
                Mace->Stale = Count - Length;
                Mace->StalePtr += Length;
                Input->BytesPlayed += Length;
                return Length;
            }
            Result = Count;
            memcpy(DestPtr, Mace->StalePtr, Count);
            DestPtr += Count;
            Length -= Count;
            Mace->Stale = 0;
        }
        if (Length) {
            do {
                Want = Length / kMaceSamples;
                Blocks = Want;
                if (Length != Want * kMaceSamples)
                    ++Want;
                Got = Want * 2;
                if (Got >= kMaceBuffer)
                    Got = kMaceBuffer;
                InLength = Mace->LeftOver;
                Got = Input->ReadProc(Input->CallBackParm, Mace->DecodeBuffer + InLength, Got - InLength);
                if (!Got)
                    break;
                if (Got == -1) {
                    Input->BytesPlayed = Input->SoundLength;
                    return Result;
                }
                Got += InLength;
                Mace->LeftOver = 0;
                if (Blocks > Got >> 1)
                    Blocks = Got >> 1;
                Src = Mace->DecodeBuffer;
                if (Blocks) {
                    MACEExp1to3(Src, DestPtr, Blocks, &Mace->MaceData[0], &Mace->MaceData[0], 1, 1);
                    Want = Blocks * 2;
                    Got -= Want;
                    Src += Want;
                    Bytes = Blocks * kMaceSamples;
                    Length -= Bytes;
                    DestPtr += Blocks * kMaceSamples;
                    Result += Bytes;
                }
                if (Length < kMaceSamples && Length && Got >= 2) {
                    Result += Length;
                    MACEExp1to3(Src, Mace->StaleBuffer, 1, &Mace->MaceData[0], &Mace->MaceData[0], 1, 1);
                    Got -= 2;
                    Src += 2;
                    memcpy(DestPtr, Mace->StaleBuffer, Length);
                    Mace->StalePtr = Mace->StaleBuffer + Length;
                    Mace->Stale = kMaceSamples - Length;
                    Length = 0;
                }
                if (Got) {
                    Mace->LeftOver = Got;
                    memcpy(Mace->DecodeBuffer, Src, Got);
                }
            } while (Length);
        }
        Input->BytesPlayed += Result;
        break;
    }
    return Result;
}

// FUNCTION: EVNOVA 0x00502cb0
Word32 DigitalMusicMace6(DigitalMusicReadState_t *Input, Word Command, Word8 *DestPtr,
    Word32 Length)
{
    MaceCodec_t *Mace;
    Word32 Result;
    Word8 *Src;
    Word32 Count;
    Word Blocks;
    Word32 Want;
    Word InLength;
    Word32 Remaining;
    Word32 Bytes;
    Word32 Got;

    switch (Command) {
    case MUSICCODECINIT:
        Input->CompressStatePtr = AllocAPointerClear(sizeof(MaceCodec_t));
        Result = SOUNDTYPEBYTE;
        break;
    case MUSICCODECRESET:
        if (Input->CompressStatePtr)
            FastMemSet(Input->CompressStatePtr, 0, sizeof(MaceCodec_t));
    default:
        Result = 0;
        break;
    case MUSICCODECDECODE:
        Remaining = Input->SoundLength - Input->BytesPlayed;
        if (!Remaining) {
            Result = -1;
            break;
        }
        Mace = (MaceCodec_t *)Input->CompressStatePtr;
        if (Length > Remaining)
            Length = Remaining;
        Result = 0;
        Count = Mace->Stale;
        if (Count) {
            if (Count >= Length) {
                memcpy(DestPtr, Mace->StalePtr, Length);
                Mace->Stale = Count - Length;
                Mace->StalePtr += Length;
                Input->BytesPlayed += Length;
                return Length;
            }
            Result = Count;
            memcpy(DestPtr, Mace->StalePtr, Count);
            DestPtr += Count;
            Length -= Count;
            Mace->Stale = 0;
        }
        if (Length) {
            do {
                Want = Length / kMaceSamples;
                Blocks = Want;
                if (Length != Want * kMaceSamples)
                    ++Want;
                if (Want >= kMaceBuffer)
                    Want = kMaceBuffer;
                InLength = Mace->LeftOver;
                Got = Input->ReadProc(Input->CallBackParm, Mace->DecodeBuffer + InLength, Want - InLength);
                if (!Got)
                    break;
                if (Got == -1) {
                    Input->BytesPlayed = Input->SoundLength;
                    return Result;
                }
                Got += InLength;
                Mace->LeftOver = 0;
                if (Blocks > (Word)Got)
                    Blocks = Got;
                Src = Mace->DecodeBuffer;
                if (Blocks) {
                    MACEExp1to6(Src, DestPtr, Blocks, &Mace->MaceData[0], &Mace->MaceData[0], 1, 1);
                    Got -= Blocks;
                    Src += Blocks;
                    Bytes = Blocks * kMaceSamples;
                    Length -= Bytes;
                    DestPtr += Blocks * kMaceSamples;
                    Result += Bytes;
                }
                if (Length < kMaceSamples && Length && Got >= 1) {
                    Result += Length;
                    MACEExp1to6(Src, Mace->StaleBuffer, 1, &Mace->MaceData[0], &Mace->MaceData[0], 1, 1);
                    Got -= 1;
                    Src += 1;
                    memcpy(DestPtr, Mace->StaleBuffer, Length);
                    Mace->StalePtr = Mace->StaleBuffer + Length;
                    Mace->Stale = kMaceSamples - Length;
                    Length = 0;
                }
                if (Got) {
                    Mace->LeftOver = Got;
                    memcpy(Mace->DecodeBuffer, Src, Got);
                }
            } while (Length);
        }
        Input->BytesPlayed += Result;
        break;
    }
    return Result;
}

// FUNCTION: EVNOVA 0x00502fe0
Word32 DigitalMusicADPCM(DigitalMusicReadState_t *Input, Word Command, Word8 *DestPtr,
    Word32 Length)
{
    ADPCMUnpackState_t Unpack;
    ADPCMCodec_t *Adpcm;
    Word32 Result;
    Word32 Remaining;
    Word32 Count;
    Word8 *Src;
    Word32 Want;
    Word InLength;
    Word32 Got;
    Word32 Blocks;
    Word Channels;
    Word Step;
    Word BlockSize;

    switch (Command) {
    case MUSICCODECINIT: {
        RawSound_t *Desc;
        Word32 InSize;
        Word32 OutSize;

        Desc = (RawSound_t *)DestPtr;
        OutSize = Desc->Extra2 * 2;
        InSize = Desc->Extra3;
        if (Desc->DataType & SOUNDTYPESTEREO) {
            OutSize += OutSize;
            InSize += InSize;
        }
        if (InSize < kADPCMMinBuffer)
            InSize = kADPCMMinBuffer;
        Adpcm = (ADPCMCodec_t *)AllocAPointerClear(OutSize + InSize + sizeof(ADPCMCodec_t));
        if (Adpcm) {
            Adpcm->DecodeBufferSize = InSize;
            Input->CompressStatePtr = Adpcm;
            Adpcm->PackChunkSize = Desc->Extra3;
            Adpcm->SampleCount = Desc->Extra2;
            Adpcm->UnpackChunkSize = Desc->Extra2 * 2;
            if (Desc->DataType & SOUNDTYPESTEREO)
                Adpcm->UnpackChunkSize <<= 1;
            Adpcm->StaleBuffer = (Word8 *)(Adpcm + 1);
            Adpcm->DecodeBuffer = Adpcm->StaleBuffer + OutSize;
        }
        Result = SOUNDTYPELSHORT;
        break;
    }
    case MUSICCODECRESET:
        Adpcm = (ADPCMCodec_t *)Input->CompressStatePtr;
        if (Adpcm) {
            Adpcm->LeftOver = 0;
            Adpcm->Stale = 0;
            Adpcm->StalePtr = 0;
        }
    default:
        Result = 0;
        break;
    case MUSICCODECDECODE:
        Remaining = Input->SoundLength - Input->BytesPlayed;
        if (!Remaining) {
            Result = -1;
            break;
        }
        Adpcm = (ADPCMCodec_t *)Input->CompressStatePtr;
        if (Length > Remaining)
            Length = Remaining;
        Result = 0;
        Count = Adpcm->Stale;
        if (Count) {
            if (Count >= Length) {
                memcpy(DestPtr, Adpcm->StalePtr, Length);
                Adpcm->Stale = Count - Length;
                Adpcm->StalePtr += Length;
                Input->BytesPlayed += Length;
                return Length;
            }
            Result = Count;
            memcpy(DestPtr, Adpcm->StalePtr, Count);
            DestPtr += Count;
            Length -= Count;
            Adpcm->Stale = 0;
        }
        if (Length) {
            do {
                Channels = 1;
                if (Input->DataType & SOUNDTYPESTEREO)
                    ++Channels;
                Unpack.Channels = Channels;
                Unpack.BlockSize = Adpcm->PackChunkSize;
                Unpack.SamplesPerBlock = Adpcm->SampleCount;
                Want = Length / Adpcm->UnpackChunkSize;
                Blocks = Want;
                if (Length != Want * Adpcm->UnpackChunkSize)
                    ++Want;
                Got = Want * Adpcm->PackChunkSize;
                if (Got >= Adpcm->DecodeBufferSize)
                    Got = Adpcm->DecodeBufferSize;
                InLength = Adpcm->LeftOver;
                Got = Input->ReadProc(Input->CallBackParm, Adpcm->DecodeBuffer + InLength, Got - InLength);
                if (!Got)
                    break;
                if (Got == -1) {
                    Input->BytesPlayed = Input->SoundLength;
                    return Result;
                }
                Got += InLength;
                Adpcm->LeftOver = 0;
                if (Blocks > Got / Adpcm->PackChunkSize)
                    Blocks = Got / Adpcm->PackChunkSize;
                Src = Adpcm->DecodeBuffer;
                if (Blocks) {
                    Unpack.SrcPtr = Src;
                    Unpack.SrcLength = Adpcm->PackChunkSize * Blocks;
                    Unpack.OutputPtr = (short *)DestPtr;
                    Got -= Unpack.SrcLength;
                    do {
                        Step = ADPCMDecodeBlock(&Unpack);
                        Result += Step;
                        Length -= Step;
                        DestPtr += Step;
                    } while (--Blocks);
                    Src = Unpack.SrcPtr;
                }
                if (Length < Adpcm->UnpackChunkSize && Length && Got >= Adpcm->PackChunkSize) {
                    BlockSize = Adpcm->PackChunkSize;
                    Unpack.SrcPtr = Src;
                    Unpack.SrcLength = BlockSize;
                    Unpack.OutputPtr = (short *)Adpcm->StaleBuffer;
                    ADPCMDecodeBlock(&Unpack);
                    Result += Length;
                    Src += BlockSize;
                    Got -= BlockSize;
                    memcpy(DestPtr, Adpcm->StaleBuffer, Length);
                    Adpcm->StalePtr = Adpcm->StaleBuffer + Length;
                    Adpcm->Stale = Adpcm->UnpackChunkSize - Length;
                    Length = 0;
                }
                if (Got) {
                    Adpcm->LeftOver = Got;
                    memcpy(Adpcm->DecodeBuffer, Src, Got);
                }
            } while (Length);
        }
        Input->BytesPlayed += Result;
        break;
    }
    return Result;
}

/* libvorbis' decoder_example as a resumable state machine */
// FUNCTION: EVNOVA 0x00503390
Word32 DigitalMusicOgg(DigitalMusicReadState_t *Input, Word Command, Word8 *DestPtr,
    Word32 Length)
{
    OggState_t *Ogg;
    Word32 Result;
    Word32 Remaining;
    char *Data;
    int i;
    int Eos;
    int32_t Got;
    float **Pcm;
    int Samples;
    int Bout;
    int Frames;
    int j;
    ogg_int16_t *Ptr;
    float *Mono;
    int Val;

    switch (Command) {
    case MUSICCODECINIT:
        Input->CompressStatePtr = AllocAPointerClear(sizeof(OggState_t));
        Result = SOUNDTYPELSHORT;
        break;
    case MUSICCODECRESET:
        Ogg = (OggState_t *)Input->CompressStatePtr;
        if (Ogg) {
            ogg_stream_clear(&Ogg->OggStreamState);
            vorbis_block_clear(&Ogg->VorbisBlock);
            vorbis_dsp_clear(&Ogg->VorbisDspState);
            vorbis_comment_clear(&Ogg->VorbisComment);
            vorbis_info_clear(&Ogg->VorbisInfo);
            ogg_sync_clear(&Ogg->OggSyncState);
            ogg_sync_init(&Ogg->OggSyncState);
            Ogg->State = kOggNeedData;
        }
        Result = 0;
        break;
    case MUSICCODECDESTROY:
        Ogg = (OggState_t *)Input->CompressStatePtr;
        if (Ogg) {
            ogg_stream_clear(&Ogg->OggStreamState);
            vorbis_block_clear(&Ogg->VorbisBlock);
            vorbis_dsp_clear(&Ogg->VorbisDspState);
            vorbis_comment_clear(&Ogg->VorbisComment);
            vorbis_info_clear(&Ogg->VorbisInfo);
            ogg_sync_clear(&Ogg->OggSyncState);
        }
    default:
        Result = 0;
        break;
    case MUSICCODECDECODE:
        Ogg = (OggState_t *)Input->CompressStatePtr;
        Remaining = Input->SoundLength - Input->BytesPlayed;
        if (!Remaining || Ogg->State == kOggDead) {
            Result = -1;
            break;
        }
        if (Length > Remaining)
            Length = Remaining;
        Result = 0;
        if (Ogg->State == kOggNeedData) {
            Data = ogg_sync_buffer(&Ogg->OggSyncState, kOggChunk);
            i = Input->ReadProc(Input->CallBackParm, (Word8 *)Data, kOggChunk);
            if (i == 0 || i == -1)
                return i;
            ogg_sync_wrote(&Ogg->OggSyncState, i);
            Ogg->State = kOggFirstPage;
        }
        if (Ogg->State == kOggHeaders)
            goto ReadHeaders;
        if (Ogg->State == kOggFirstPage) {
            if (ogg_sync_pageout(&Ogg->OggSyncState, &Ogg->OggPage) == 1) {
                ogg_stream_init(&Ogg->OggStreamState, ogg_page_serialno(&Ogg->OggPage));
                vorbis_info_init(&Ogg->VorbisInfo);
                vorbis_comment_init(&Ogg->VorbisComment);
                if (ogg_stream_pagein(&Ogg->OggStreamState, &Ogg->OggPage) >= 0) {
                    if (ogg_stream_packetout(&Ogg->OggStreamState, &Ogg->OggPacket) == 1 &&
                        vorbis_synthesis_headerin(&Ogg->VorbisInfo, &Ogg->VorbisComment, &Ogg->OggPacket) >= 0) {
                        i = 0;
                        do {
                            do {
                                Got = ogg_sync_pageout(&Ogg->OggSyncState, &Ogg->OggPage);
                                if (!Got)
                                    break;
                                if (Got == 1) {
                                    ogg_stream_pagein(&Ogg->OggStreamState, &Ogg->OggPage);
                                    do {
                                        Got = ogg_stream_packetout(&Ogg->OggStreamState, &Ogg->OggPacket);
                                        if (!Got)
                                            break;
                                        if (Got < 0) {
                                            Ogg->State = kOggDead;
                                            return -1;
                                        }
                                        vorbis_synthesis_headerin(&Ogg->VorbisInfo, &Ogg->VorbisComment, &Ogg->OggPacket);
                                        ++i;
                                    } while (i < 2);
                                }
                            } while (i < 2);
                            Ogg->Tempi = i;
ReadHeaders:
                            i = Ogg->Tempi;
                            Data = ogg_sync_buffer(&Ogg->OggSyncState, kOggChunk);
                            Got = Input->ReadProc(Input->CallBackParm, (Word8 *)Data, kOggChunk);
                            if (Got == -1) {
                                Ogg->State = kOggDead;
                                return -1;
                            }
                            if (!Got && i < 2) {
                                Ogg->State = kOggHeaders;
                                return 0;
                            }
                            ogg_sync_wrote(&Ogg->OggSyncState, Got);
                        } while (i < 2);
                        Ogg->convsize = kOggChunk / Ogg->VorbisInfo.channels;
                        vorbis_synthesis_init(&Ogg->VorbisDspState, &Ogg->VorbisInfo);
                        vorbis_block_init(&Ogg->VorbisDspState, &Ogg->VorbisBlock);
                        Ogg->State = kOggDecoding;
                    }
                } else {
                    Ogg->State = kOggDead;
                    return -1;
                }
            } else {
                Ogg->State = kOggDead;
                return -1;
            }
        }
        if (Ogg->State >= kOggDecoding) {
            Eos = 0;
            if (Ogg->State == kOggPCMWaiting)
                goto PCMOut;
            do {
                do {
                    Got = ogg_sync_pageout(&Ogg->OggSyncState, &Ogg->OggPage);
                    if (!Got)
                        break;
                    if (Got >= 0) {
                        ogg_stream_pagein(&Ogg->OggStreamState, &Ogg->OggPage);
                        for (;;) {
                            Got = ogg_stream_packetout(&Ogg->OggStreamState, &Ogg->OggPacket);
                            if (!Got)
                                break;
                            if (Got >= 0) {
                                if (!vorbis_synthesis(&Ogg->VorbisBlock, &Ogg->OggPacket))
                                    vorbis_synthesis_blockin(&Ogg->VorbisDspState, &Ogg->VorbisBlock);
PCMOut:
                                while ((Samples = vorbis_synthesis_pcmout(&Ogg->VorbisDspState, &Pcm)) > 0) {
                                    Bout = Samples;
                                    if (Samples > Ogg->convsize)
                                        Bout = Ogg->convsize;
                                    Frames = Length / Ogg->VorbisInfo.channels;
                                    Frames >>= 1;
                                    if (Bout > Frames)
                                        Bout = Frames;
                                    for (i = 0; i < Ogg->VorbisInfo.channels; i++) {
                                        Ptr = (ogg_int16_t *)DestPtr + i;
                                        Mono = Pcm[i];
                                        for (j = 0; j < Bout; j++) {
                                            Val = Mono[j] * 32767.f;
                                            if (Val > 32767)
                                                Val = 32767;
                                            if (Val < -32768)
                                                Val = -32768;
                                            *Ptr = Val;
                                            Ptr += Ogg->VorbisInfo.channels;
                                        }
                                    }
                                    vorbis_synthesis_read(&Ogg->VorbisDspState, Bout);
                                    Bout *= Ogg->VorbisInfo.channels * 2;
                                    Length -= Bout;
                                    DestPtr += Bout;
                                    Result += Bout;
                                    if (!Length) {
                                        Input->BytesPlayed += Result;
                                        Ogg->State = kOggPCMWaiting;
                                        return Result;
                                    }
                                }
                            }
                        }
                        if (ogg_page_eos(&Ogg->OggPage))
                            Eos = 1;
                    }
                } while (!Eos);
                if (!Eos) {
                    Data = ogg_sync_buffer(&Ogg->OggSyncState, kOggChunk);
                    i = Input->ReadProc(Input->CallBackParm, (Word8 *)Data, kOggChunk);
                    if (i == -1 || i == 0)
                        Eos = 1;
                    else
                        ogg_sync_wrote(&Ogg->OggSyncState, i);
                }
            } while (!Eos);
            Ogg->State = kOggNeedData;
        }
        Input->BytesPlayed += Result;
        break;
    }
    return Result;
}

/* indexed by the sound's type; the three unsupported types play as unsigned bytes */
static DecodeCodecProc Codecs[kDecoderCount] = {
    DigitalMusicByte, DigitalMusicChar, DigitalMusicLShort, DigitalMusicBShort,
    DigitalMusicADPCM, DigitalMusicByte, DigitalMusicByte, DigitalMusicULaw,
    DigitalMusicALaw, DigitalMusicMace3, DigitalMusicMace6, DigitalMusicOgg
};

static char SongName[] = "9:Music:Song00.Wav";

// FUNCTION: EVNOVA 0x00503be0
char *MakeSongFileName(Word SongNum)
{
    ToAscii(SongName + kSongNumberAt, SongNum,
        ASCIILEADINGZEROS | ASCIINONULL | kSongDigits);
    return SongName;
}

char *(*DigitalMusicNameCallback)(Word SongNum) = MakeSongFileName;

// FUNCTION: EVNOVA 0x00503c10
void DigitalMusicShutdown(void)
{
    DigitalMusicPlay(0);
    BurgerSndKillProcs[1] = 0;
    BurgerSndExitIn = BurgerSndExitIn & ~kDriverUserMusic;
    KillDigitalDriver();
}

// FUNCTION: EVNOVA 0x00503c40
Word DigitalMusicGetSilenceVal(Word Type)
{
    if ((Type & kSoundTypeMask) == SOUNDTYPEBYTE)
        return kSilence8Bit;
    return 0;
}

// FUNCTION: EVNOVA 0x00503c60
Word32 DigitalMusicDecode(DigitalMusicReadState_t *Input, void *DestBuffer, Word32 Length)
{
    DecodeCodecProc Proc;

    Proc = Input->CodecProc;
    if (Proc)
        return Proc(Input, MUSICCODECDECODE, (Word8 *)DestBuffer, Length);
    return -1;
}

// FUNCTION: EVNOVA 0x00503ca0
Word8 DigitalMusicReadStateInit(DigitalMusicReadState_t *Output, RawSound_t *Input,
    const Word8 *ImagePtr, Word32 MaxSize, DecodeCallbackProc Proc, void *Parm)
{
    Word Index;

    FastMemSet(Output, 0, sizeof(DigitalMusicReadState_t));
    Output->ReadProc = Proc;
    Output->CallBackParm = Parm;
    Output->FileOffset = Input->SoundPtr - ImagePtr;
    Output->SoundLength = Input->SoundLength;
    Index = Input->DataType;
    Output->DataType = Index;
    Index &= kSoundTypeMask;
    if (Index > kDecoderCount - 1)
        Index = 0;
    Output->CodecProc = Codecs[Index];
    return Output->CodecProc(Output, MUSICCODECINIT, (Word8 *)Input, MaxSize);
}

// FUNCTION: EVNOVA 0x00503d30
void DigitalMusicReadStateDestroy(DigitalMusicReadState_t *Input)
{
    DecodeCodecProc Proc;

    Proc = Input->CodecProc;
    if (Proc) {
        Proc(Input, MUSICCODECDESTROY, 0, 0);
        Input->CodecProc = 0;
    }
    DeallocAPointer(Input->CompressStatePtr);
    Input->CompressStatePtr = 0;
}

// FUNCTION: EVNOVA 0x00503d90
void DigitalMusicReset(DigitalMusicReadState_t *Input)
{
    DecodeCodecProc Proc;

    Input->BytesPlayed = 0;
    Proc = Input->CodecProc;
    if (Proc)
        Proc(Input, MUSICCODECRESET, 0, 0);
}

#ifdef __cplusplus
}
#endif
