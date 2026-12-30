#include "macport.h"
#include "spriteworld.h"

// MAC: _Randomize i386 0x000c9346 ppc 0x000d52e4
void Randomize( void )
{
#if TARGET_OS_MAC && !TARGET_API_MAC_CARBON
	GetDateTime( (uint32_t *)&qd.randSeed );
#else
	uint32_t	secs;

	GetDateTime( &secs );
	SetQDGlobalsRandomSeed( secs );
#endif
}

// MAC: _GetRandom i386 0x000c9364 ppc 0x000d5310
short GetRandom(short min, short max)
{
	unsigned short		random;
	int32_t				range, temp;

	random = Random();
	range = (max - min) + 1;
	temp = (random * range) / 65536;
	random = temp + min;

	return random;
}

// MAC: _GetUnsignedRandom i386 0x000c93a5 ppc 0x000d5360
unsigned short	GetUnsignedRandom(unsigned short min, unsigned short max)
{
	unsigned short	random;
	uint32_t	range, temp;

	random = Random();
	range = (max - min) + 1;
	temp = (random * range) / 65536;
	random = temp + min;

	return random;
}
