/* utility definitions */
#define	DUPMAX	255
#define	INFINITY	(DUPMAX + 1)
#define	NC		(CHAR_MAX - CHAR_MIN + 1)
typedef unsigned char uch;

/* switch off assertions (if not already off) if no REDEBUG */
#ifndef NDEBUG
#define	NDEBUG	/* no assertions please */
#endif
#include <assert.h>
