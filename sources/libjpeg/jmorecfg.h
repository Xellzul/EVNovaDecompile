/* IJG libjpeg 6b jmorecfg.h, Copyright (C) 1991-1998, Thomas G. Lane; licence in jpeglib.h; altered:
   comments, other builds' #if branches and unlinked functions removed */
#define BITS_IN_JSAMPLE  8

#define MAX_COMPONENTS  10

typedef unsigned char JSAMPLE;
#define GETJSAMPLE(value)  ((int) (value))

#define MAXJSAMPLE	255
#define CENTERJSAMPLE	128

typedef short JCOEF;

typedef unsigned char JOCTET;
#define GETJOCTET(value)  (value)

typedef unsigned char UINT8;

typedef unsigned short UINT16;

typedef short INT16;

typedef int32_t INT32;

typedef unsigned int JDIMENSION;

#define JPEG_MAX_DIMENSION  65500L

#define METHODDEF(type)		static type

#define LOCAL(type)		static type

#define GLOBAL(type)		type

#define EXTERN(type)		extern type

#define JMETHOD(type,methodname,arglist)  type (*methodname) arglist

#define FAR

#define FALSE	0
#define TRUE	1

#ifdef JPEG_INTERNALS
#define JPEG_INTERNAL_OPTIONS
#endif

#ifdef JPEG_INTERNAL_OPTIONS

#define RGB_RED		0
#define RGB_GREEN	1
#define RGB_BLUE	2
#define RGB_PIXELSIZE	3

#define INLINE

#define MULTIPLIER  int

#define FAST_FLOAT  float

#endif
