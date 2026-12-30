// COMPILE: -opt level=4,intrinsics -enum min -Cpp_exceptions off -D_MSL_USE_INLINE=0 -lang c++ -bool off
/* makes the RLE form of a frame out of its pixels and mask */
#include "macport.h"
#include "shipobj.h"
#include "burger.h"

EXTERN_C_BEGIN

#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define kMemFullErr     notOpenErr  /* BUG: memFullErr is meant */
#else
#define kMemFullErr     memFullErr
#endif

#define kMinimumFillRun 32
#define BLITPIXIE_USE_DRAW_SPANS 0
enum RunFlags
{
	kRunNone = 0,
	kRunSkip,
	kRunDraw,
	kRunFill
};

// FUNCTION: EVNOVA 0x00472510
// MAC: _BlitPixieRLEParsePixels i386 0x000c2875 ppc 0x000cec48
OSErr BlitPixieRLEParsePixels(
	unsigned char *srcStartAddrP,
	unsigned char *maskStartAddrP,
	uint32_t rowBytes,
	unsigned short numBytesPerRow,
	unsigned short numberOfScanLines,
	unsigned short depth,
#if !TARGET_OS_MAC && NOVA_VER <= 10006
	void **newPixCode,
	int32_t *newPixCodeSize)
#else
	void ***newPixCode)
#endif
{
#if !TARGET_OS_MAC && NOVA_VER <= 10006
	int			err = noErr;
#else
	OSErr			err = noErr;
#endif
	uint32_t	newSize;
#if !TARGET_OS_MAC && NOVA_VER <= 10006
	unsigned char	*tempPixCodeP;
#else
	Handle			tempPixCodeH;
#endif

	unsigned char	runFlag;

	unsigned char	*lineStartPtr;
	unsigned char 	*runTokenPtr;
	unsigned char	*dataPtr;

	unsigned char	*sourcePtr;
	unsigned char	*maskPtr;
	unsigned char	*sourceStartPtr;
	unsigned char	*maskStartPtr;

	uint32_t	xCounter;
	uint32_t	yCounter;

	uint32_t	thisPixel;
	uint32_t	maskPixel;
	uint32_t	lastPixel;
	uint32_t	advance;

	uint32_t	runCounter;
	uint32_t	sameCounter;

	Boolean			useDrawSpans = BLITPIXIE_USE_DRAW_SPANS;

	*newPixCode = NULL;

	if ( depth != 8 && depth != 16 && depth != 32 )
		return paramErr;
	if ( numBytesPerRow <= 0 || numberOfScanLines <= 0 )
		return paramErr;

	newSize = 2 * sizeof(TokenDataType) * (  (int32_t) numberOfScanLines * (int32_t) numBytesPerRow) +
		 sizeof(TokenDataType) * numberOfScanLines + sizeof(TokenDataType);

	advance = depth >> 3;

#if !TARGET_OS_MAC && NOVA_VER <= 10006
	tempPixCodeP = AllocAPointer(newSize);
	if (tempPixCodeP != NULL)
	{
		dataPtr = tempPixCodeP;
#else
	tempPixCodeH = (Handle)AllocAHandle2(newSize, 0);
	if (tempPixCodeH != NULL)
	{
		LockAHandle(tempPixCodeH);
		dataPtr = (unsigned char *) ( *tempPixCodeH );
#endif

		sourceStartPtr =  srcStartAddrP;
		maskStartPtr =  maskStartAddrP;

		for( yCounter = 0; yCounter < numberOfScanLines; yCounter++ )
		{
			lineStartPtr = dataPtr;
			dataPtr += sizeof( TokenDataType );

			runFlag = kRunNone;
			runCounter = 0;
			sameCounter = 0;

			sourcePtr = sourceStartPtr;
			maskPtr = maskStartPtr;

			for( xCounter = 0; xCounter < numBytesPerRow; xCounter += advance)
			{
				switch ( depth )
				{
					case 8:
						maskPixel = *maskPtr;
						break;
					case 16:
						maskPixel = *((unsigned short *) maskPtr);
						break;
					case 32:
						maskPixel = *((uint32_t *) maskPtr);
						break;
				}

				if ( maskPixel != 0)
				{
					sameCounter = 0;

					switch ( runFlag )
					{
						case kRunSkip:

							runCounter += advance;
							break;
						case kRunDraw:

							*((TokenDataType *) runTokenPtr) = ( kDrawPixelsToken << kTokenShift ) + runCounter;
							PtrAddBytes(dataPtr, ALIGN_PTR(dataPtr));

							runTokenPtr = dataPtr;
							dataPtr += sizeof(TokenDataType);
							runFlag = kRunSkip;
							runCounter = advance;

							break;
						case kRunFill:

							*((TokenDataType *) runTokenPtr) = ( kSingleColorToken << kTokenShift ) + runCounter;
							runTokenPtr += sizeof(TokenDataType);
							if ( depth < 16 )	lastPixel |= lastPixel << 8;
							if ( depth < 32 )	lastPixel |= lastPixel << 16;
							*( ( uint32_t * )runTokenPtr ) = lastPixel;
							runTokenPtr += sizeof(uint32_t);

							runTokenPtr = dataPtr;
							dataPtr += sizeof(TokenDataType);
							runFlag = kRunSkip;
							runCounter = advance;
							break;
						case kRunNone:

							runTokenPtr = dataPtr;
							dataPtr += sizeof(TokenDataType);
							runFlag = kRunSkip;
							runCounter = advance;
							break;
					}
				}
				else
				{
					switch ( depth )
					{
						case 8:
							thisPixel = *sourcePtr;
							break;
						case 16:
							thisPixel = *((unsigned short *) sourcePtr);
							break;
						case 32:
							thisPixel = *((uint32_t *) sourcePtr);
							break;
					}

					if ( useDrawSpans && (thisPixel == lastPixel) && (sameCounter + advance >= kMinimumFillRun) )
					{
						switch (runFlag)
						{
							case kRunFill:

								runCounter += advance;
								break;
							case kRunDraw:
								if ( runCounter > sameCounter )
								{
									*((TokenDataType *) runTokenPtr) =
										( kDrawPixelsToken << kTokenShift ) + (runCounter - sameCounter);

									dataPtr -= sameCounter;
									PtrAddBytes(dataPtr, ALIGN_PTR(dataPtr));
								}
								else
								{
									dataPtr = runTokenPtr;
								}

								runTokenPtr = dataPtr;
								dataPtr += sizeof(TokenDataType) + sizeof(uint32_t);
								runFlag = kRunFill;
								runCounter = sameCounter + advance;
								break;
						}
					}
					else
					{
						if ( sameCounter > 0 && thisPixel == lastPixel )
							sameCounter += advance;
						else
							sameCounter = advance;

						switch ( runFlag )
						{
							case kRunDraw:

								runCounter += advance;
								break;
							case kRunFill:

								*((TokenDataType *) runTokenPtr) = ( kSingleColorToken << kTokenShift ) + runCounter;
								runTokenPtr += sizeof(TokenDataType);

								if ( depth < 16 )	lastPixel |= lastPixel << 8;
								if ( depth < 32 )	lastPixel |= lastPixel << 16;
								*( ( uint32_t * )runTokenPtr ) = lastPixel;
								runTokenPtr += sizeof(uint32_t);

								runTokenPtr = dataPtr;
								dataPtr += sizeof(TokenDataType);
								runFlag = kRunDraw;
								runCounter = advance;
								break;
						case kRunSkip:

								*((TokenDataType *) runTokenPtr) = ( kSkipPixelsToken << kTokenShift ) + runCounter;

								runTokenPtr = dataPtr;
								dataPtr += sizeof(TokenDataType);
								runFlag = kRunDraw;
								runCounter = advance;
								break;
						case kRunNone:

								runTokenPtr = dataPtr;
								dataPtr += sizeof(TokenDataType);
								runFlag = kRunDraw;
								runCounter = advance;
								break;
						}

						switch ( depth )
						{
							case 8:
								*dataPtr = thisPixel;
								dataPtr += 1;
								break;
							case 16:
								*((unsigned short *) dataPtr) = thisPixel;
								dataPtr += 2;
								break;
							case 32:
								*((uint32_t *) dataPtr) = thisPixel;
								dataPtr += 4;
								break;
						}

						lastPixel = thisPixel;
					}
				}

				sourcePtr += advance;
				maskPtr += advance;
			}

			switch ( runFlag )
			{
				case kRunSkip:

					dataPtr = runTokenPtr;
					break;
				case kRunDraw:

					*( (TokenDataType *) runTokenPtr ) = ( kDrawPixelsToken << kTokenShift ) + runCounter;
					PtrAddBytes(dataPtr, ALIGN_PTR(dataPtr));
					break;
				case kRunFill:

					*( ( TokenDataType *)runTokenPtr) = ( kSingleColorToken << kTokenShift ) + runCounter;
					runTokenPtr += sizeof(TokenDataType);

					if ( depth < 16 )	lastPixel |= lastPixel << 8;
					if ( depth < 32 )	lastPixel |= lastPixel << 16;
					*( ( uint32_t *) runTokenPtr) = lastPixel;
					runTokenPtr += sizeof(uint32_t);
					break;
			}

			*( ( TokenDataType * )lineStartPtr ) = ( kLineStartToken << kTokenShift ) +
								( (int32_t) dataPtr - sizeof(TokenDataType) - (int32_t) lineStartPtr);

			sourceStartPtr += rowBytes;
			maskStartPtr += rowBytes;
		}

		*( ( TokenDataType * )dataPtr ) = kEndShapeToken << kTokenShift;
		dataPtr += sizeof(TokenDataType);

#if !TARGET_OS_MAC && NOVA_VER <= 10006
		newSize = dataPtr - tempPixCodeP;

		tempPixCodeP = ResizeAPointer(tempPixCodeP, newSize);
		if (tempPixCodeP == NULL)
			err = kMemFullErr;

		if (err == noErr)
		{
			*newPixCode = tempPixCodeP;
			*newPixCodeSize = newSize;
		}
#else
		newSize = dataPtr - (unsigned char *) (*tempPixCodeH );

		UnlockAHandle(  tempPixCodeH );

		ResizeAHandle(  tempPixCodeH, newSize );
		err = MemError();

		if (err == noErr)
		{
			*newPixCode = (void **) tempPixCodeH;
		}
#endif
	}
	else
	{
		err = kMemFullErr;
	}

	return err;
}

EXTERN_C_END
