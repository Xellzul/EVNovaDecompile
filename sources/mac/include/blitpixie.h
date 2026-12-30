#ifndef __BLITPIXIE__
#define __BLITPIXIE__
/* from BlitPixie 1.0's own header */
#define BLITPIXIE_DEBUGGER(x)
#define BLITPIXIE_ASSERT(x) if (!(x)) { BLITPIXIE_DEBUGGER("Assertion failed: " #x " (" __FILE__ ")"); }

#define BLITPIXIE_VERSION_NUM		0x01008000
#define BLITPIXIE_VERSION_STRING	"1.0"
#define BLITPIXIE_VERSION_STRINGLEN	32

enum BlitPixieProcessorTypes
{
	kUnknownProcessor = 0,
	k68000, k68010, k68020, k68030, k68040,
	k601, k603, k604, kG3, kG4
};

#if TARGET_CPU_68K
/* the assembler of the 68020 blitters */
#define ASM_FUNC	asm
#define ASM_BEGIN	machine 68020; fralloc +
#define ASM_END		frfree; RTS
#define ASM_NUM(x)	%(x)
#define LONGINTS	__option(fourbyteints)

extern short gBlitPixieProcessorType;
#endif
#endif
