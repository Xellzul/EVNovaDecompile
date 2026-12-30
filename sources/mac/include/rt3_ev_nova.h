/* the registration library's license checks for EV Nova and the scramble steps they fold in; the names of the
   steps are ours */
#ifndef RT3_EV_NOVA_H
#define RT3_EV_NOVA_H

extern char *RT3_CheckLicenseName(const char *licenseName);

/* every unit that includes this file has a table of its own */
static unsigned char RegScramA(unsigned char x)
{
    return IsPlatformOpen() * x;
}

static void RegScramB(unsigned char x)
{
    static unsigned char table[256];

    table[x]++;
}

static short RegScramC(unsigned char x)
{
    return ((x >> (8 - x)) | (x << x)) & 0xff;
}

static void *RegScramF(void)
{
#if !TARGET_OS_MAC && NOVA_VER <= 10006 && NOVA_REV == 0
    static char buf[4]; /* V106 stand-in: the exe has four spare static bytes after table */
#else
    char buf[4]; /* BUG: the caller gets the address of a local */
#endif
#if NOVA_VER > 10009
    char *p = buf;

    return p;
#else
    return buf;
#endif
}

static unsigned char RegScramD(unsigned char *p)
{
    TimerGetSeconds();
    return *p;
}

static char RegScramE(void)
{
    return 0;
}

/* the name and code go through the scrambler, whose result must divide one
   block of the code; hacked: there is a license and its code is wrong */
#if NOVA_VER > 10010
#define LICENSE_NAME RT3_CheckLicenseName(shipData[kLicenseNameShip].licenseName)
#define LICENSE_NAME_IS_CODE(p, g) \
    if (p != 0 && *p >= '0' && *p <= '9') \
        g = 1;
#else
#define LICENSE_NAME (char *)shipData[kLicenseNameShip].licenseName
#define LICENSE_NAME_IS_CODE(p, g)
#endif
#if !TARGET_OS_MAC && NOVA_VER <= 10006
#define LICENSE_OK uint32_t
#else
#define LICENSE_OK Boolean
#endif

#define RT3_VERIFY_BLOCK2(ok) \
    do { \
        unsigned char blob[3] = { 0x49, 0x71, 0xad }; \
        char name[17] = "EV NovaEV NovaEV"; \
        char key[17] = "\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0"; \
        int32_t g = shipData[kLicenseCopiesShip].licenseCopies; \
        char *p = LICENSE_NAME; \
        unsigned long long mem = shipData[kLicenseCodeShip].licenseCode; \
        unsigned char v = 0; \
        unsigned short rem = 0; \
        unsigned char b = 0; \
        unsigned char x = 0; \
\
        LICENSE_NAME_IS_CODE(p, g) \
        if (p != 0 && *p != 0) { \
            while (StringGetLength(p) != 0 && StringGetLength(key) + 1 < 17) \
                StringAppendSafe(key, p, 17); \
        } \
        x ^= (unsigned char)g; \
        x += -0x6f; \
        x += 0x56; \
        x ^= (unsigned char)g; \
        x = ROTL(x, 3); \
        x ^= (unsigned char)name[5]; \
        x += 0x31; \
        x = ROTL(x, 7); \
        x ^= (unsigned char)key[0]; \
        x = ROTL(x, 4); \
        x = ROTL(x, 8); \
        x += 0x0b; \
        x ^= (unsigned char)name[2]; \
        x ^= (unsigned char)key[13]; \
        x ^= (unsigned char)name[13]; \
        x += -0x5a; \
        x ^= (unsigned char)g; \
        x ^= (unsigned char)name[12]; \
        x ^= (unsigned char)g; \
        x ^= (unsigned char)key[1]; \
        x ^= (unsigned char)g; \
        x ^= (unsigned char)key[0]; \
        x ^= (unsigned char)key[4]; \
        x += 0x67; \
        x ^= (unsigned char)name[6]; \
        x ^= (unsigned char)g; \
        x += 0x42; \
        x += -0x25; \
        x += 0x7c; \
        x += -0x41; \
        if (x > key[1]) \
            x ^= (unsigned char)g; \
        x = ROTL(x, 2); \
        x ^= RegScramE(); \
        x += -0x60; \
        x = ROTL(x, 0); \
        x += 0x7d; \
        x ^= (unsigned char)g; \
        x += 0x5a; \
        x = ROTL(x, 7); \
        x ^= (unsigned char)g; \
        x += -0x6d; \
        x ^= (unsigned char)g; \
        x = ROTL(x, 4); \
        x = ROTL(x, 2); \
        x ^= (unsigned char)name[9]; \
        x += 0x78; \
        rem = RT3_ExtractLicenseBlock2(mem); \
        x = ROTL(x, 2); \
        x ^= (unsigned char)key[2]; \
        x ^= (unsigned char)name[2]; \
        x ^= (unsigned char)g; \
        x ^= (unsigned char)g; \
        x = ROTL(x, 5); \
        x = ROTL(x, 5); \
        x ^= (unsigned char)g; \
        if (x < key[14]) \
            x ^= (unsigned char)g; \
        if (x > key[4]) \
            x ^= (unsigned char)name[4]; \
        x ^= (unsigned char)g; \
        x = ROTL(x, 4); \
        x ^= (unsigned char)key[15]; \
        x ^= (unsigned char)name[14]; \
        x = ROTL(x, 2); \
        x += 0x75; \
        RegScramC(x); \
        x = ROTL(x, 1); \
        x = ROTL(x, 4); \
        x = ROTL(x, 8); \
        x = ROTL(x, 1); \
        x += -0x65; \
        x = ROTL(x, 1); \
        x ^= (unsigned char)g; \
        x += 0x58; \
        x ^= (unsigned char)key[15]; \
        x = RegScramA(x); \
        x += -0x61; \
        RegScramB(x); \
        RegScramC(x); \
        x = ROTL(x, 5); \
        x ^= (unsigned char)key[3]; \
        b = x; \
        x = RegScramD(&b); \
        x += -0x37; \
        x += -0x25; \
        x ^= (unsigned char)key[1]; \
        x ^= (unsigned char)key[14]; \
        x += -0x10; \
        x += 0x39; \
        x = ROTL(x, 2); \
        x += -0x2f; \
        x ^= (unsigned char)g; \
        x += 0x73; \
        x += 0x0f; \
        x ^= (unsigned char)name[0]; \
        x ^= (unsigned char)name[1]; \
        x ^= (unsigned char)g; \
        x += -0x7c; \
        RegScramB(x); \
        x = ROTL(x, 0); \
        x = ROTL(x, 5); \
        x += -0x4e; \
        x = ROTL(x, 1); \
        x ^= (unsigned char)g; \
        x = ROTL(x, 5); \
        x += 0x5a; \
        x ^= (unsigned char)name[11]; \
        x ^= (unsigned char)g; \
        x = ROTL(x, 5); \
        x ^= (unsigned char)g; \
        x += -0x18; \
        x ^= (unsigned char)key[7]; \
        x += 0x35; \
        x += -0x58; \
        x ^= (unsigned char)key[2]; \
        x ^= (unsigned char)key[5]; \
        x = ROTL(x, 1); \
        x ^= (unsigned char)g; \
        x ^= (unsigned char)g; \
        x = ROTL(x, 7); \
        x = ROTL(x, 1); \
        x ^= (unsigned char)g; \
        x += 0x36; \
        x ^= (unsigned char)g; \
        if (x < 0x23) \
            x = ROTL(x, 4); \
        x ^= (unsigned char)g; \
        x ^= (unsigned char)g; \
        x ^= (unsigned char)key[11]; \
        if (x < 3) \
            x = blob[x]; \
        while (rem >= x) \
            rem -= x; \
        ok = (g != 0 && rem == 0); \
        x ^= (unsigned char)key[10]; \
        x += 0x4d; \
        x = ROTL(x, 3); \
        x = ROTL(x, 4); \
        x += -0x12; \
        x ^= (unsigned char)key[9]; \
        x ^= RegScramE(); \
        x += -0x4c; \
        x = ROTL(x, 4); \
        x = ROTL(x, 4); \
        x = ROTL(x, 8); \
        x ^= (unsigned char)key[8]; \
        x = ROTL(x, 6); \
        x ^= (unsigned char)key[2]; \
        x = ROTL(x, 7); \
        x += 0x57; \
        v = x; \
        if (v != 0) \
            RegScramC(v); \
    } while (0)

#define RT3_VERIFY_BLOCK1(ok) \
    do { \
        unsigned char blob[3] = { 0x49, 0x71, 0xad }; \
        char name[17] = "EV NovaEV NovaEV"; \
        char key[17] = "\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0"; \
        int32_t g = shipData[kLicenseCopiesShip].licenseCopies; \
        char *p = LICENSE_NAME; \
        unsigned long long mem = shipData[kLicenseCodeShip].licenseCode; \
        unsigned char v = 0; \
        unsigned short rem = 0; \
        unsigned char b = 0; \
        unsigned char x = 0; \
\
        LICENSE_NAME_IS_CODE(p, g) \
        if (p != 0) { \
            while (StringGetLength(key) + 1 < 17 && *p != 0) \
                StringAppendSafe(key, p, 17); \
        } \
        x ^= (unsigned char)key[3]; \
        x ^= (unsigned char)name[14]; \
        x += -0x7a; \
        x += 0x6b; \
        x ^= (unsigned char)key[10]; \
        x ^= (unsigned char)key[8]; \
        x = ROTL(x, 0); \
        x ^= (unsigned char)key[15]; \
        x = ROTL(x, 4); \
        x = ROTL(x, 2); \
        x = ROTL(x, 7); \
        x ^= (unsigned char)key[1]; \
        x = ROTL(x, 2); \
        x = ROTL(x, 1); \
        x += 0x5f; \
        x = ROTL(x, 4); \
        x ^= (unsigned char)name[13]; \
        x ^= (unsigned char)name[5]; \
        x = ROTL(x, 0); \
        x ^= (unsigned char)g; \
        x ^= (unsigned char)g; \
        x ^= (unsigned char)g; \
        x += 0x42; \
        if (x < key[11]) \
            x = ROTL(x, 8); \
        x ^= (unsigned char)name[13]; \
        x ^= (unsigned char)g; \
        x += -0x6b; \
        x = ROTL(x, 1); \
        x ^= (unsigned char)key[7]; \
        x += 0x1e; \
        x ^= (unsigned char)key[12]; \
        x = ROTL(x, 6); \
        x ^= (unsigned char)name[3]; \
        x += -0x54; \
        x ^= (unsigned char)key[3]; \
        x ^= (unsigned char)key[13]; \
        rem = RT3_ExtractLicenseBlock1(mem); \
        x = ROTL(x, 6); \
        x ^= (unsigned char)g; \
        x = ROTL(x, 2); \
        x ^= (unsigned char)key[4]; \
        x = ROTL(x, 3); \
        x = ROTL(x, 5); \
        x ^= (unsigned char)g; \
        b = x; \
        x = RegScramD(&b); \
        x += 0x19; \
        x = ROTL(x, 3); \
        x ^= (unsigned char)key[15]; \
        RegScramB(x); \
        x = ROTL(x, 6); \
        RegScramF(); \
        x = ROTL(x, 5); \
        x ^= (unsigned char)g; \
        x ^= (unsigned char)key[14]; \
        x ^= (unsigned char)name[0]; \
        x ^= (unsigned char)name[5]; \
        x += 0x6b; \
        x += -0x64; \
        x ^= (unsigned char)key[8]; \
        x += -0x60; \
        x = ROTL(x, 4); \
        x += -0x23; \
        x = ROTL(x, 1); \
        x ^= (unsigned char)key[13]; \
        RegScramB(x); \
        x += 0x3e; \
        x ^= (unsigned char)g; \
        x ^= (unsigned char)name[1]; \
        if (x < key[6]) \
            x = ROTL(x, 3); \
        x ^= (unsigned char)g; \
        x += -0x1f; \
        x ^= (unsigned char)name[7]; \
        x ^= RegScramE(); \
        x ^= (unsigned char)name[0]; \
        x ^= (unsigned char)key[8]; \
        x = ROTL(x, 8); \
        x ^= (unsigned char)name[13]; \
        x = ROTL(x, 3); \
        if (x > name[9]) \
            x = ROTL(x, 7); \
        x = ROTL(x, 5); \
        x ^= (unsigned char)name[8]; \
        x ^= (unsigned char)key[7]; \
        x ^= (unsigned char)g; \
        if (x > 0x5f) { \
            b = x; \
            x = RegScramD(&b); \
        } \
        x = ROTL(x, 6); \
        x += -0x53; \
        x = ROTL(x, 7); \
        x = ROTL(x, 0); \
        x ^= (unsigned char)key[2]; \
        x += -0x53; \
        x = ROTL(x, 0); \
        x += 0x39; \
        x += 0x75; \
        x ^= (unsigned char)name[0]; \
        x = ROTL(x, 6); \
        x += -0x3e; \
        x ^= (unsigned char)key[14]; \
        if (x < 0x94) \
            x = ROTL(x, 6); \
        x ^= (unsigned char)g; \
        x = ROTL(x, 1); \
        x = ROTL(x, 2); \
        x += 0x45; \
        x = ROTL(x, 4); \
        x = ROTL(x, 2); \
        x = ROTL(x, 0); \
        x += 0x62; \
        x ^= (unsigned char)key[10]; \
        if (x < key[1]) \
            x = ROTL(x, 5); \
        if (x > key[9]) \
            x ^= (unsigned char)key[9]; \
        x ^= (unsigned char)g; \
        x += 0x6c; \
        x = ROTL(x, 6); \
        x += 3; \
        x ^= (unsigned char)key[9]; \
        x += -0x6d; \
        x = ROTL(x, 3); \
        x = ROTL(x, 1); \
        x ^= (unsigned char)key[15]; \
        x ^= (unsigned char)key[4]; \
        x += -0x67; \
        if (x > 0x47) \
            x ^= (unsigned char)key[0]; \
        if (x < 3) \
            x = blob[x]; \
        while (rem >= x) \
            rem -= x; \
        ok = (g != 0 && rem == 0); \
        x ^= (unsigned char)g; \
        x += 0x3d; \
        x += -0x64; \
        RegScramC(x); \
        x ^= (unsigned char)name[5]; \
        x = ROTL(x, 6); \
        x += 0xa; \
        x ^= (unsigned char)g; \
        x ^= (unsigned char)name[1]; \
        x ^= (unsigned char)key[10]; \
        x += -0x6a; \
        x ^= (unsigned char)name[2]; \
        x ^= (unsigned char)name[4]; \
        x ^= (unsigned char)name[9]; \
        x += -0x26; \
        x += 0x31; \
        v = x; \
        if (v != 0) \
            RegScramA(v); \
    } while (0)

/* hacked: there is a license and its code is wrong */
#define RT3_CHECK_LICENSE(hacked, VERIFY) \
    do { \
        LICENSE_OK ok = 0; \
        VERIFY(ok); \
        hacked = (shipData[kLicenseCopiesShip].licenseCopies != 0 && !ok) ? LICENSE_YES : LICENSE_NO; \
    } while (0)
#define RT3_CHECK_LICENSE_BLOCK1(hacked) RT3_CHECK_LICENSE(hacked, RT3_VERIFY_BLOCK1)
#define RT3_CHECK_LICENSE_BLOCK2(hacked) RT3_CHECK_LICENSE(hacked, RT3_VERIFY_BLOCK2)

#endif
