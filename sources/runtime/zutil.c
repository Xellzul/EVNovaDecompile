// COMPILE: -opt level=2,intrinsics,space -inline auto,deferred -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: zlib's line
/* zlib 1.2.1 zutil.c, Copyright (C) 1995-2003 Jean-loup Gailly; zlib licence in zlib.h; altered: comments
   removed (functions that the linker drops stay, marked so), the heap through zlibcrt.c */

#include "zutil.h"

struct internal_state      {int dummy;};

const char * const z_errmsg[10] = {
"need dictionary",
"stream end",
"",
"file error",
"stream error",
"data error",
"insufficient memory",
"buffer error",
"incompatible version",
""};

/* dropped by the linker */
const char * ZEXPORT zlibVersion(void)
{
    return ZLIB_VERSION;
}

/* dropped by the linker */
uLong ZEXPORT zlibCompileFlags(void)
{
    uLong flags;

    flags = 0;
    switch (sizeof(uInt)) {
    case 2:     break;
    case 4:     flags += 1;     break;
    case 8:     flags += 2;     break;
    default:    flags += 3;
    }
    switch (sizeof(uLong)) {
    case 2:     break;
    case 4:     flags += 1 << 2;        break;
    case 8:     flags += 2 << 2;        break;
    default:    flags += 3 << 2;
    }
    switch (sizeof(voidpf)) {
    case 2:     break;
    case 4:     flags += 1 << 4;        break;
    case 8:     flags += 2 << 4;        break;
    default:    flags += 3 << 4;
    }
    switch (sizeof(z_off_t)) {
    case 2:     break;
    case 4:     flags += 1 << 6;        break;
    case 8:     flags += 2 << 6;        break;
    default:    flags += 3 << 6;
    }
    return flags;
}

/* dropped by the linker */
const char * ZEXPORT zError(err)
    int err;
{
    return ERR_MSG(err);
}

// FUNCTION: EVNOVA 0x005433a6
voidpf zcalloc (opaque, items, size)
    voidpf opaque;
    unsigned items;
    unsigned size;
{
    if (opaque) items += size - size;
    return __zlib_malloc(items * size);
}

// FUNCTION: EVNOVA 0x00543393
void  zcfree (opaque, ptr)
    voidpf opaque;
    voidpf ptr;
{
    __zlib_free(ptr);
    if (opaque) return;
}
