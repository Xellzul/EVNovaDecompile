// COMPILE: -opt level=2,speed -enum min -align 8 -Cpp_exceptions off
// COMPILER: mwccsym2 2.4.7 build 335 + MSL 2001
// COMPILE-WHY: the line of AmbrosiaTools' sound part
// LINK: after atadpcm; data EVNOVA 0x00579690
/* Apple's public routines between a double and the 80-bit number of an AIFF header (Malcolm Slaney,
   Ken Turkowski, 1988-1991) */

#ifdef __cplusplus
extern "C" {
#endif

extern double frexp(double x, int *exponent);
extern double ldexp(double x, int exponent);
extern double floor(double x);
#ifndef HUGE_VAL
extern long __double_huge[];

#define HUGE_VAL (*(double *)__double_huge)     /* MSL's */
#endif

#define FloatToUnsigned(f) ((unsigned long)(((long)((f) - 2147483648.0)) + 2147483647L) + 1)
#define UnsignedToFloat(u) (((double)((long)((u) - 2147483647L - 1))) + 2147483648.0)

void ConvertToIeeeExtended(double num, char *bytes)
{
    int sign;
    int expon;
    double fMant, fsMant;
    unsigned long hiMant, loMant;

    if (num < 0) {
        sign = 0x8000;
        num *= -1;
    } else {
        sign = 0;
    }
    if (num == 0) {
        expon = 0;
        hiMant = 0;
        loMant = 0;
    } else {
        fMant = frexp(num, &expon);
        if (expon > 16384 || !(fMant < 1)) {     /* infinity or NaN */
            expon = sign | 0x7fff;
            hiMant = 0;
            loMant = 0;
        } else {
            expon += 16382;
            if (expon < 0) {                     /* denormalized */
                fMant = ldexp(fMant, expon);
                expon = 0;
            }
            expon |= sign;
            fMant = ldexp(fMant, 32);
            fsMant = floor(fMant);
            hiMant = FloatToUnsigned(fsMant);
            fMant = ldexp(fMant - fsMant, 32);
            fsMant = floor(fMant);
            loMant = FloatToUnsigned(fsMant);
        }
    }
    bytes[0] = expon >> 8;
    bytes[1] = expon;
    bytes[2] = hiMant >> 24;
    bytes[3] = hiMant >> 16;
    bytes[4] = hiMant >> 8;
    bytes[5] = hiMant;
    bytes[6] = loMant >> 24;
    bytes[7] = loMant >> 16;
    bytes[8] = loMant >> 8;
    bytes[9] = loMant;
}

double ConvertFromIeeeExtended(unsigned char *bytes)
{
    double f;
    int expon;
    unsigned long hiMant, loMant;

    expon = ((bytes[0] & 0x7f) << 8) | (bytes[1] & 0xff);
    hiMant = ((unsigned long)(bytes[2] & 0xff) << 24) | ((unsigned long)(bytes[3] & 0xff) << 16)
             | ((unsigned long)(bytes[4] & 0xff) << 8) | ((unsigned long)(bytes[5] & 0xff));
    loMant = ((unsigned long)(bytes[6] & 0xff) << 24) | ((unsigned long)(bytes[7] & 0xff) << 16)
             | ((unsigned long)(bytes[8] & 0xff) << 8) | ((unsigned long)(bytes[9] & 0xff));

    if (expon == 0 && hiMant == 0 && loMant == 0) {
        f = 0;
    } else {
        if (expon == 0x7fff) {     /* infinity or NaN */
            f = HUGE_VAL;
        } else {
            expon -= 16383;
            f = ldexp(UnsignedToFloat(hiMant), expon -= 31);
            f += ldexp(UnsignedToFloat(loMant), expon -= 32);
        }
    }
    if (bytes[0] & 0x80)
        return -f;
    else
        return f;
}

#ifdef __cplusplus
}
#endif
