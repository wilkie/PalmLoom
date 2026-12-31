/*
 * 300 calls of the floating-point managers, their numbers made in a
 * pseudo-random order, seed 2, each in a rounding mode: the four
 * operations, to text and back, comparisons and conversions. Each record is
 * the call's number, what it answered, in bits, and the flags it raised.
 */

#include "probe.h"
#include <FloatMgr.h>

/*
 * A routine that answers a double writes it through a pointer, the first
 * argument, as prc-tools' own glue (libnfm) calls them; the SDK declares
 * them answering it, which gcc cannot call. Each is declared here as it is
 * called, and wrapped to answer the double.
 */
#define EM2(name, sel)                                                        \
    void name##Into(FlpDouble *, FlpDouble, FlpDouble) FLOAT_EM_TRAP(sel);    \
    static __attribute__((unused)) FlpDouble name(FlpDouble a, FlpDouble b)                           \
    {                                                                         \
        FlpDouble r;                                                          \
        name##Into(&r, a, b);                                                 \
        return r;                                                             \
    }
EM2(dAdd, sysFloatEm_d_add)
EM2(dSub, sysFloatEm_d_sub)
EM2(dMul, sysFloatEm_d_mul)
EM2(dDiv, sysFloatEm_d_div)

void dNegInto(FlpDouble *, FlpDouble) FLOAT_EM_TRAP(sysFloatEm_d_neg);
void dItodInto(FlpDouble *, Int32) FLOAT_EM_TRAP(sysFloatEm_d_itod);
void dUtodInto(FlpDouble *, UInt32) FLOAT_EM_TRAP(sysFloatEm_d_utod);
void fFtodInto(FlpDouble *, FlpFloat) FLOAT_EM_TRAP(sysFloatEm_f_ftod);
void atofInto(FlpDouble *, const Char *) FLOAT_TRAP(sysFloatAToF);
void correctedAddInto(FlpDouble *, FlpDouble, FlpDouble, Int16) FLOAT_TRAP(sysFloatCorrectedAdd);
void correctedSubInto(FlpDouble *, FlpDouble, FlpDouble, Int16) FLOAT_TRAP(sysFloatCorrectedSub);

static __attribute__((unused)) FlpDouble dNeg(FlpDouble a) { FlpDouble r; dNegInto(&r, a); return r; }
static __attribute__((unused)) FlpDouble dItod(Int32 a) { FlpDouble r; dItodInto(&r, a); return r; }
static __attribute__((unused)) FlpDouble dUtod(UInt32 a) { FlpDouble r; dUtodInto(&r, a); return r; }
static __attribute__((unused)) FlpDouble fFtod(FlpFloat a) { FlpDouble r; fFtodInto(&r, a); return r; }
static __attribute__((unused)) FlpDouble atof(const Char *s) { FlpDouble r; atofInto(&r, s); return r; }
static __attribute__((unused)) FlpDouble correctedAdd(FlpDouble a, FlpDouble b, Int16 n) { FlpDouble r; correctedAddInto(&r, a, b, n); return r; }
static __attribute__((unused)) FlpDouble correctedSub(FlpDouble a, FlpDouble b, Int16 n) { FlpDouble r; correctedSubInto(&r, a, b, n); return r; }

static __attribute__((unused)) FlpDouble d(UInt32 high, UInt32 low)
{
    FlpDouble x;

    x.high = (Int32)high;
    x.low = (Int32)low;
    return x;
}

static Char *hex32(Char *out, UInt32 value)
{
    UInt8 bytes[4];

    bytes[0] = (UInt8)(value >> 24);
    bytes[1] = (UInt8)(value >> 16);
    bytes[2] = (UInt8)(value >> 8);
    bytes[3] = (UInt8)value;
    return probeHex(out, bytes, 4);
}

static __attribute__((unused)) void ftoa(const Char *args, FlpDouble x)
{
    Char text[64];
    Err err;
    Char *p;

    MemSet(text, sizeof text, '#');
    text[63] = 0;
    err = FlpFToA(x, text);
    p = probeNumber(probeResult, err);
    *p++ = ' ';
    StrCopy(p, text);
    probe("ftoa", args, probeResult);
}

static __attribute__((unused)) void base10(const Char *args, FlpDouble x)
{
    UInt32 mantissa = 0xFFFFFFFFUL;
    Int16 exponent = 0x5555, sign = 0x5555;
    Err err = FlpBase10Info(x, &mantissa, &exponent, &sign);
    Char *p = probeNumber(probeResult, err);

    *p++ = ' ';
    p = probeNumber(p, (Int32)mantissa);
    *p++ = ' ';
    p = probeNumber(p, exponent);
    *p++ = ' ';
    probeNumber(p, sign);
    probe("base10", args, probeResult);
}


/* Where the rounding mode is in the status. */
#define MODE 4

static void ended(const Char *function, Int16 n)
{
    Char args[8];
    Char *p = probeResult + StrLen(probeResult);

    *p++ = ' ';
    hex32(p, _fp_get_fpscr());
    StrIToA(args, n);
    probe(function, args, probeResult);
}

static __attribute__((unused)) void big(const Char *function, Int16 n, FlpDouble x)
{
    Char *p = hex32(probeResult, (UInt32)x.high);

    *p++ = ' ';
    hex32(p, (UInt32)x.low);
    ended(function, n);
}

static __attribute__((unused)) void little(const Char *function, Int16 n, FlpFloat x)
{
    hex32(probeResult, (UInt32)x);
    ended(function, n);
}

static __attribute__((unused)) void whole(const Char *function, Int16 n, Int32 x)
{
    probeNumber(probeResult, x);
    ended(function, n);
}

static void part0(void)
{
    _fp_set_fpscr(2UL << MODE);
    big("dAdd", 0, dAdd(d(0x0AEA0000UL, 0x00000000UL), d(0x8AEA0000UL, 0x00000009UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dDiv", 1, dDiv(d(0x7FEFFFFFUL, 0xFFFFFFFFUL), d(0x7FEFFFFFUL, 0xFFFFFFFFUL)));
    _fp_set_fpscr(1UL << MODE);
    little("_f_mul", 2, _f_mul((FlpFloat)0x03C00000UL, (FlpFloat)0x83C00006UL));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 3, dMul(d(0x3FF00000UL, 0x00000000UL), d(0xBFF00000UL, 0x00000007UL)));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_flt", 4, _d_flt(d(0xC17E0000UL, 0x00000000UL), d(0xC1BF367CUL, 0x64000000UL)));
    _fp_set_fpscr(3UL << MODE);
    ftoa("5", d(0x429FFFFFUL, 0xFFFFFFFBUL));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 6, dSub(d(0xC0EE0203UL, 0x00000000UL), d(0xBF6E0203UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 7, atof("0E1"));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 8, dAdd(d(0xFFF00000UL, 0x00000000UL), d(0x7FF00000UL, 0x0000000FUL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("9", d(0x39C6DC88UL, 0x684D55A9UL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_feq", 10, _d_feq(d(0x00000000UL, 0x00000001UL), d(0x80000000UL, 0x0000000CUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dUtod", 11, dUtod(0x40C270B0UL));
    _fp_set_fpscr(0UL << MODE);
    base10("12", d(0x3F3BBD87UL, 0xE1BE7CFAUL));
    _fp_set_fpscr(3UL << MODE);
    big("dSub", 13, dSub(d(0x40209999UL, 0x9999999AUL), d(0xC0209999UL, 0x99999990UL)));
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 14, atof("+921750819.54061143070E-4"));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 15, dMul(d(0x2475F768UL, 0x062E2B10UL), d(0xBD1644BCUL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 16, dAdd(d(0xBD2FFFFFUL, 0xFFFFFFFDUL), d(0x3D2FFFFFUL, 0xFFFFFFF6UL)));
    _fp_set_fpscr(3UL << MODE);
    little("_f_utof", 17, _f_utof(0x7BF4A206UL));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 18, _d_dtof(d(0x892FFFFFUL, 0xFFFFFFFEUL)));
    _fp_set_fpscr(3UL << MODE);
    ftoa("19", d(0x00000000UL, 0x00000001UL));
}

static void part1(void)
{
    _fp_set_fpscr(1UL << MODE);
    big("dAdd", 20, dAdd(d(0x401ECCCCUL, 0xCCCCCCCDUL), d(0xC01ECCCCUL, 0xCCCCCCCBUL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 21, _f_add((FlpFloat)0x9D680000UL, (FlpFloat)0xB7580000UL));
    _fp_set_fpscr(1UL << MODE);
    base10("22", d(0x4209B3FEUL, 0x91BB840CUL));
    _fp_set_fpscr(3UL << MODE);
    little("_f_mul", 23, _f_mul((FlpFloat)0xC2700000UL, (FlpFloat)0x42700001UL));
    _fp_set_fpscr(2UL << MODE);
    big("dMul", 24, dMul(d(0x14D60000UL, 0x00000000UL), d(0x94D60000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 25, atof("84145454.818369"));
    _fp_set_fpscr(3UL << MODE);
    whole("_d_cmp", 26, _d_cmp(d(0xA77F317CUL, 0x00000000UL), d(0xA77F317CUL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    base10("27", d(0xBD70DCA0UL, 0x8288A2A3UL));
    _fp_set_fpscr(1UL << MODE);
    big("correctedSub", 28, correctedSub(d(0xC235FB09UL, 0x00000000UL), d(0x4235FB09UL, 0x00000003UL), 52));
    _fp_set_fpscr(0UL << MODE);
    ftoa("29", d(0xC5EE46D2UL, 0xC53EAE47UL));
    _fp_set_fpscr(2UL << MODE);
    big("dDiv", 30, dDiv(d(0x3D8FFFFFUL, 0xFFFFFFF8UL), d(0x3BFFFFFFUL, 0xFFFFFFF8UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("31", d(0xBB80810CUL, 0x374A87D3UL));
    _fp_set_fpscr(2UL << MODE);
    little("_f_add", 32, _f_add((FlpFloat)0x3FC2F156UL, (FlpFloat)0xBFC2F155UL));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_cmp", 33, _d_cmp(d(0x41C80221UL, 0x8F000000UL), d(0x00000000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 34, dAdd(d(0x780AE02BUL, 0xEBDACE28UL), d(0x783AE02BUL, 0xEBDACE28UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 35, dAdd(d(0x3DF06627UL, 0x2C52C981UL), d(0xEDE3DD4AUL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_feq", 36, _d_feq(d(0x86400000UL, 0x00000000UL), d(0x06400000UL, 0x00000002UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 37, dAdd(d(0x9FA36379UL, 0x00000000UL), d(0xC1264D28UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    little("_f_div", 38, _f_div((FlpFloat)0xBFD9FED2UL, (FlpFloat)0xFF800000UL));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 39, dSub(d(0xC13FFFFFUL, 0xFFFFFFFAUL), d(0x413FFFFFUL, 0xFFFFFFFAUL)));
}

static void part2(void)
{
    _fp_set_fpscr(2UL << MODE);
    big("fFtod", 40, fFtod((FlpFloat)0x51280000UL));
    _fp_set_fpscr(0UL << MODE);
    base10("41", d(0xC14B4DB4UL, 0xD677C540UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("42", d(0x41C3625BUL, 0xE3000000UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("43", d(0xC08AA800UL, 0x00000000UL));
    _fp_set_fpscr(2UL << MODE);
    big("correctedSub", 44, correctedSub(d(0xC0779385UL, 0x1EB851ECUL), d(0x40779385UL, 0x1EB851EFUL), 38));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 45, atof("+7643330.9"));
    _fp_set_fpscr(2UL << MODE);
    big("dMul", 46, dMul(d(0x31A20000UL, 0x00000000UL), d(0x32420000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("correctedAdd", 47, correctedAdd(d(0x5A4BC0A9UL, 0x75CF6475UL), d(0x909244BCUL, 0xA61E780DUL), 52));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtoi", 48, (Int32)_d_dtoi(d(0xC1C3B38DUL, 0x7A36DB6EUL)));
    _fp_set_fpscr(2UL << MODE);
    big("dUtod", 49, dUtod(0xF79DFC31UL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 50, dAdd(d(0x4BFB82F0UL, 0x00000000UL), d(0xCBFB82F0UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 51, _d_dtof(d(0x3F6E8BFCUL, 0x1034E268UL)));
    _fp_set_fpscr(2UL << MODE);
    base10("52", d(0xBA6E7A9EUL, 0x355DD238UL));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 53, atof("204226.7773E24"));
    _fp_set_fpscr(3UL << MODE);
    big("dMul", 54, dMul(d(0x00000000UL, 0x00000000UL), d(0xC3AFFFFFUL, 0xFFFFFFFBUL)));
    _fp_set_fpscr(2UL << MODE);
    little("_f_div", 55, _f_div((FlpFloat)0x4035BCADUL, (FlpFloat)0xC035BCADUL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("56", d(0xC014C840UL, 0x14C305AEUL));
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 57, atof("19050472E-20"));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 58, dMul(d(0x41CC3782UL, 0x2D000000UL), d(0x3FAC3782UL, 0x2D000000UL)));
    _fp_set_fpscr(0UL << MODE);
    base10("59", d(0x47919E1FUL, 0x02B13E12UL));
}

static void part3(void)
{
    _fp_set_fpscr(3UL << MODE);
    little("_d_dtof", 60, _d_dtof(d(0xC2B15697UL, 0x1A000000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("61", d(0x405757CAUL, 0x01ABD1AAUL));
    _fp_set_fpscr(2UL << MODE);
    big("dAdd", 62, dAdd(d(0x3FF137D2UL, 0x00000000UL), d(0x22380000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtoi", 63, (Int32)_d_dtoi(d(0x3CC20000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    little("_f_add", 64, _f_add((FlpFloat)0x0DC0976EUL, (FlpFloat)0xBE616736UL));
    _fp_set_fpscr(3UL << MODE);
    big("dAdd", 65, dAdd(d(0xC21FFFFFUL, 0xFFFFFFFDUL), d(0xC10FFFFFUL, 0xFFFFFFFDUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 66, dSub(d(0x80FE5D1EUL, 0x00000000UL), d(0x83BE5D1EUL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    little("_f_sub", 67, _f_sub((FlpFloat)0xBD79CFA0UL, (FlpFloat)0xBE4EC4C8UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_itof", 68, _f_itof((Int32)0x567A55F5UL));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 69, dSub(d(0x985FFFFFUL, 0xFFFFFFF9UL), d(0x9BAFFFFFUL, 0xFFFFFFF9UL)));
    _fp_set_fpscr(2UL << MODE);
    little("_f_add", 70, _f_add((FlpFloat)0xC2400000UL, (FlpFloat)0x42400007UL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtoi", 71, (Int32)_d_dtoi(d(0xC1D0FC6DUL, 0x5BC00000UL)));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_fgt", 72, _d_fgt(d(0x403E4635UL, 0x63D2B803UL), d(0x403E4635UL, 0x63D2B803UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtou", 73, (Int32)_d_dtou(d(0x41B4296EUL, 0x9EDB6DB7UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 74, dDiv(d(0x00000000UL, 0x00000000UL), d(0x80000000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtoi", 75, (Int32)_d_dtoi(d(0x41BA96B1UL, 0x08800000UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_fle", 76, _d_fle(d(0x3C902E13UL, 0x00000000UL), d(0x3C902E13UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 77, atof("-01.88020441090"));
    _fp_set_fpscr(2UL << MODE);
    big("dAdd", 78, dAdd(d(0x7FF00000UL, 0x00000000UL), d(0x9E5FFFFFUL, 0xFFFFFFFBUL)));
    _fp_set_fpscr(1UL << MODE);
    little("_f_mul", 79, _f_mul((FlpFloat)0x16180000UL, (FlpFloat)0x70C8F763UL));
}

static void part4(void)
{
    _fp_set_fpscr(3UL << MODE);
    big("dMul", 80, dMul(d(0xBDE00000UL, 0x00000000UL), d(0xBCC00000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dSub", 81, dSub(d(0x3CEA0000UL, 0x00000000UL), d(0x80000000UL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    whole("_f_ftou", 82, (Int32)_f_ftou((FlpFloat)0xF51A8004UL));
    _fp_set_fpscr(3UL << MODE);
    whole("_d_fne", 83, _d_fne(d(0x3DDD6DA9UL, 0x3E0C906CUL), d(0xBDDD6DA9UL, 0x3E0C906CUL)));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_fle", 84, _d_fle(d(0xE0506D3FUL, 0x00000000UL), d(0x60506D3FUL, 0x00000001UL)));
    _fp_set_fpscr(3UL << MODE);
    whole("_d_dtoi", 85, (Int32)_d_dtoi(d(0x3D120000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 86, _d_dtof(d(0xBD7C0000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dMul", 87, dMul(d(0xBCDFFFFFUL, 0xFFFFFFF9UL), d(0x3CDFFFFFUL, 0xFFFFFFF9UL)));
    _fp_set_fpscr(1UL << MODE);
    whole("_f_ftoi", 88, (Int32)_f_ftoi((FlpFloat)0xC2342B53UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 89, _f_sub((FlpFloat)0xC111689CUL, (FlpFloat)0x4111689CUL));
    _fp_set_fpscr(3UL << MODE);
    big("correctedAdd", 90, correctedAdd(d(0x4196EE49UL, 0x00000000UL), d(0xBE2A1952UL, 0x010ACC97UL), 30));
    _fp_set_fpscr(3UL << MODE);
    big("correctedAdd", 91, correctedAdd(d(0xC08DEC14UL, 0x7AE147AEUL), d(0xC2B745B9UL, 0x00000000UL), 30));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtou", 92, (Int32)_d_dtou(d(0xC22070C7UL, 0x2FD580B8UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 93, _d_dtof(d(0xBBDE4487UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 94, dMul(d(0xC0672000UL, 0x00000000UL), d(0xA9420000UL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    big("correctedAdd", 95, correctedAdd(d(0xBFEC9160UL, 0xBA793DE2UL), d(0x3FEC9160UL, 0xBA793DE2UL), 27));
    _fp_set_fpscr(1UL << MODE);
    little("_f_itof", 96, _f_itof((Int32)0x4B63C764UL));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 97, dMul(d(0x7FEFFFFFUL, 0xFFFFFFFFUL), d(0xFFEFFFFFUL, 0xFFFFFFFEUL)));
    _fp_set_fpscr(0UL << MODE);
    big("correctedAdd", 98, correctedAdd(d(0xDF680000UL, 0x00000000UL), d(0xC61FFFFFUL, 0xFFFFFFFAUL), 48));
    _fp_set_fpscr(1UL << MODE);
    big("dDiv", 99, dDiv(d(0xC1E4ABAEUL, 0x06B5E6F3UL), d(0xBF5A0000UL, 0x00000000UL)));
}

static void part5(void)
{
    _fp_set_fpscr(0UL << MODE);
    little("_f_div", 100, _f_div((FlpFloat)0xC1CB189CUL, (FlpFloat)0xFF800000UL));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 101, dDiv(d(0xBDCFFFFFUL, 0xFFFFFFFAUL), d(0x3CCFFFFFUL, 0xFFFFFFFAUL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 102, _f_mul((FlpFloat)0xC3200000UL, (FlpFloat)0xF60C07FFUL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtou", 103, (Int32)_d_dtou(d(0xC16C2A49UL, 0x3214BFEAUL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("104", d(0xC0B00E01UL, 0x8D203455UL));
    _fp_set_fpscr(2UL << MODE);
    little("_f_add", 105, _f_add((FlpFloat)0xC0B7551BUL, (FlpFloat)0x40B7551BUL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_div", 106, _f_div((FlpFloat)0x41600000UL, (FlpFloat)0xC215635AUL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("107", d(0xBCD0D262UL, 0x4E1660DCUL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("108", d(0x39E83357UL, 0xF824A870UL));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 109, atof("+724589128.950676"));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 110, dMul(d(0xBFDB25DFUL, 0x00000000UL), d(0x3FDB25DFUL, 0x0000000BUL)));
    _fp_set_fpscr(1UL << MODE);
    ftoa("111", d(0xC0FFFFFFUL, 0xFFFFFFFAUL));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 112, dMul(d(0xBF3FFFFFUL, 0xFFFFFFFCUL), d(0x3F3FFFFFUL, 0xFFFFFFFEUL)));
    _fp_set_fpscr(2UL << MODE);
    big("dAdd", 113, dAdd(d(0x18020000UL, 0x00000000UL), d(0x98020000UL, 0x00000005UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtoi", 114, (Int32)_d_dtoi(d(0x41FFCDDAUL, 0x32200000UL)));
    _fp_set_fpscr(1UL << MODE);
    big("correctedSub", 115, correctedSub(d(0x17692735UL, 0xD1E26666UL), d(0x97692735UL, 0xD1E26666UL), 30));
    _fp_set_fpscr(0UL << MODE);
    ftoa("116", d(0xC8A01869UL, 0x2C2BA3B6UL));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 117, dMul(d(0x030D0431UL, 0xD9A84D84UL), d(0x830D0431UL, 0xD9A84D84UL)));
    _fp_set_fpscr(3UL << MODE);
    little("_f_sub", 118, _f_sub((FlpFloat)0x80000000UL, (FlpFloat)0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 119, dDiv(d(0x80000000UL, 0x00000000UL), d(0x80800000UL, 0x00000000UL)));
}

static void part6(void)
{
    _fp_set_fpscr(2UL << MODE);
    little("_d_dtof", 120, _d_dtof(d(0x381A0000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("correctedAdd", 121, correctedAdd(d(0xD65FFFFFUL, 0xFFFFFFFDUL), d(0x565FFFFFUL, 0xFFFFFFFDUL), 52));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtou", 122, (Int32)_d_dtou(d(0xBE5E9F18UL, 0x40A87862UL)));
    _fp_set_fpscr(0UL << MODE);
    base10("123", d(0x3CBFFFFFUL, 0xFFFFFFFAUL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 124, atof("381492387.7127E-8"));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 125, _d_dtof(d(0x405613A5UL, 0x42ECB374UL)));
    _fp_set_fpscr(3UL << MODE);
    ftoa("126", d(0xC973CEACUL, 0xD19EEE39UL));
    _fp_set_fpscr(0UL << MODE);
    big("fFtod", 127, fFtod((FlpFloat)0xC366748AUL));
    _fp_set_fpscr(1UL << MODE);
    big("dItod", 128, dItod((Int32)0xF94E9C0EUL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtoi", 129, (Int32)_d_dtoi(d(0x41C95FE4UL, 0x6BA49249UL)));
    _fp_set_fpscr(2UL << MODE);
    ftoa("130", d(0x471E9F65UL, 0x79B4ED8BUL));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 131, atof("4654838e+0"));
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 132, atof("+9640307802.765234e-6"));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_flt", 133, _d_flt(d(0xC0A7C934UL, 0x00000000UL), d(0xC0A7C934UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    little("_d_dtof", 134, _d_dtof(d(0x7D6D2B71UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("135", d(0xBFD64C10UL, 0xD50F667AUL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("136", d(0x4579888EUL, 0x768E2451UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("137", d(0xC08D8000UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 138, dDiv(d(0xBCAFFFFFUL, 0xFFFFFFF9UL), d(0xBB1FFFFFUL, 0xFFFFFFF9UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 139, dSub(d(0x3E16723AUL, 0x00000000UL), d(0x40146666UL, 0x66666666UL)));
}

static void part7(void)
{
    _fp_set_fpscr(1UL << MODE);
    big("dSub", 140, dSub(d(0x00000000UL, 0x00000000UL), d(0x80000000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 141, dSub(d(0xBD55D54AUL, 0xEA51C646UL), d(0xBBD5D54AUL, 0xEA51C646UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 142, dDiv(d(0xA05FFFFFUL, 0xFFFFFFF8UL), d(0x205FFFFFUL, 0xFFFFFFF2UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dAdd", 143, dAdd(d(0x045633DFUL, 0x37FF1624UL), d(0x845633DFUL, 0x37FF1629UL)));
    _fp_set_fpscr(3UL << MODE);
    ftoa("144", d(0xBD37171DUL, 0x793EFFE0UL));
    _fp_set_fpscr(3UL << MODE);
    little("_f_mul", 145, _f_mul((FlpFloat)0xC1500000UL, (FlpFloat)0x41500002UL));
    _fp_set_fpscr(2UL << MODE);
    big("dAdd", 146, dAdd(d(0xBE5FFFFFUL, 0xFFFFFFFFUL), d(0x3E5FFFFFUL, 0xFFFFFFF4UL)));
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 147, atof("98e3"));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 148, _d_dtof(d(0x380FFFFFUL, 0xFFFFFFF8UL)));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 149, atof("-79048305948.e-20"));
    _fp_set_fpscr(2UL << MODE);
    whole("_f_ftou", 150, (Int32)_f_ftou((FlpFloat)0x3DC80000UL));
    _fp_set_fpscr(1UL << MODE);
    little("_f_add", 151, _f_add((FlpFloat)0xC8380000UL, (FlpFloat)0xBF66CBC8UL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 152, dAdd(d(0x3FEE74B9UL, 0x622B2A84UL), d(0xBFEE74B9UL, 0x622B2A81UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 153, dSub(d(0xC1E4F213UL, 0x00000000UL), d(0x41E4F213UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 154, atof("-3987325683"));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 155, dMul(d(0x414C0000UL, 0x00000000UL), d(0x3DED1AB6UL, 0x6E9E3357UL)));
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 156, atof("31183.3795E0"));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 157, dDiv(d(0x3E87ECD2UL, 0x00000000UL), d(0x3C97ECD2UL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 158, atof("3."));
    _fp_set_fpscr(2UL << MODE);
    ftoa("159", d(0x3B8AB335UL, 0x14ACF9E4UL));
}

static void part8(void)
{
    _fp_set_fpscr(0UL << MODE);
    big("fFtod", 160, fFtod((FlpFloat)0x40480000UL));
    _fp_set_fpscr(3UL << MODE);
    little("_d_dtof", 161, _d_dtof(d(0x179FFFFFUL, 0xFFFFFFF8UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("162", d(0xBC82EC01UL, 0x809E42ECUL));
    _fp_set_fpscr(3UL << MODE);
    little("_f_sub", 163, _f_sub((FlpFloat)0x3ED58C31UL, (FlpFloat)0xBED58C37UL));
    _fp_set_fpscr(2UL << MODE);
    ftoa("164", d(0x3930EC5FUL, 0xA07D322AUL));
    _fp_set_fpscr(3UL << MODE);
    ftoa("165", d(0xC39079F2UL, 0x095B66A3UL));
    _fp_set_fpscr(1UL << MODE);
    ftoa("166", d(0xC19B6D9FUL, 0x7748C2A7UL));
    _fp_set_fpscr(2UL << MODE);
    little("_f_mul", 167, _f_mul((FlpFloat)0x7FC00000UL, (FlpFloat)0x41C703EDUL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 168, dAdd(d(0x416EA6DFUL, 0x00000000UL), d(0xD6A00000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("169", d(0xC1C88F36UL, 0x65800000UL));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 170, dMul(d(0x7FF00000UL, 0x00000000UL), d(0x7D400000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("correctedSub", 171, correctedSub(d(0xC077B000UL, 0x00000000UL), d(0xAE4FFFFFUL, 0xFFFFFFF8UL), 6));
    _fp_set_fpscr(2UL << MODE);
    big("dMul", 172, dMul(d(0x3C4BBCC6UL, 0x00000000UL), d(0x3BBBBCC6UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dAdd", 173, dAdd(d(0xC2A20000UL, 0x00000000UL), d(0x42A20000UL, 0x0000000CUL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 174, atof("-547667115.08072253e1"));
    _fp_set_fpscr(0UL << MODE);
    big("correctedSub", 175, correctedSub(d(0xC1FFFFFFUL, 0xFFFFFFFBUL), d(0x320FFFFFUL, 0xFFFFFFFBUL), 48));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 176, atof("874441.16E-132"));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_dtou", 177, (Int32)_d_dtou(d(0x41ADEA0BUL, 0x12000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 178, dDiv(d(0x3D6E0000UL, 0x00000000UL), d(0xBD6E0000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dMul", 179, dMul(d(0x3CA6B9A5UL, 0x00000000UL), d(0xBCA6B9A5UL, 0x00000000UL)));
}

static void part9(void)
{
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtou", 180, (Int32)_d_dtou(d(0x40229999UL, 0x9999999AUL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtou", 181, (Int32)_d_dtou(d(0x41E42D3CUL, 0xEA200000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("182", d(0xBBC64048UL, 0x77BDD554UL));
    _fp_set_fpscr(3UL << MODE);
    base10("183", d(0xBD640000UL, 0x00000000UL));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_feq", 184, _d_feq(d(0xC0851800UL, 0x00000000UL), d(0xC0851800UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 185, dMul(d(0xC32E0000UL, 0x00000000UL), d(0xDFDA0000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_div", 186, _f_div((FlpFloat)0xC0480000UL, (FlpFloat)0x40480003UL));
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 187, atof("-028401746e-3"));
    _fp_set_fpscr(0UL << MODE);
    big("correctedAdd", 188, correctedAdd(d(0x407B72F0UL, 0x28E8012AUL), d(0x7FF80000UL, 0x00000000UL), 19));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 189, dMul(d(0xC2080000UL, 0x00000000UL), d(0xC3C80000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_fne", 190, _d_fne(d(0xC31FFFFFUL, 0xFFFFFFFDUL), d(0xC31FFFFFUL, 0xFFFFFFFDUL)));
    _fp_set_fpscr(3UL << MODE);
    big("dUtod", 191, dUtod(0x0CA24AADUL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("192", d(0xC4B8D219UL, 0x40DFAFB5UL));
    _fp_set_fpscr(2UL << MODE);
    big("dMul", 193, dMul(d(0x11680000UL, 0x00000000UL), d(0x0BFFFFFFUL, 0xFFFFFFFFUL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 194, atof("45537447364"));
    _fp_set_fpscr(3UL << MODE);
    big("correctedAdd", 195, correctedAdd(d(0x3297C6E5UL, 0x00000000UL), d(0x715416E2UL, 0x0BB0437DUL), 48));
    _fp_set_fpscr(0UL << MODE);
    big("correctedSub", 196, correctedSub(d(0x00077E21UL, 0xA3FD25EAUL), d(0x80077E21UL, 0xA3FD25EAUL), 52));
    _fp_set_fpscr(0UL << MODE);
    base10("197", d(0x3FBFC76BUL, 0xB2D0B3DCUL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 198, atof("+7.149483E220"));
    _fp_set_fpscr(3UL << MODE);
    ftoa("199", d(0x3BD106D1UL, 0xC21D5CF6UL));
}

static void part10(void)
{
    _fp_set_fpscr(2UL << MODE);
    ftoa("200", d(0xBAEB4024UL, 0xBC4D894DUL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 201, atof("521027541E3"));
    _fp_set_fpscr(2UL << MODE);
    little("_d_dtof", 202, _d_dtof(d(0xC083E800UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("203", d(0xC5877D49UL, 0xBC521A35UL));
    _fp_set_fpscr(0UL << MODE);
    base10("204", d(0x42320000UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("205", d(0x48431CDEUL, 0x166B57CCUL));
    _fp_set_fpscr(0UL << MODE);
    base10("206", d(0x4084FEA3UL, 0xD70A3D71UL));
    _fp_set_fpscr(0UL << MODE);
    big("correctedAdd", 207, correctedAdd(d(0x80000000UL, 0x00000000UL), d(0x70100000UL, 0x00000000UL), 37));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 208, dAdd(d(0xC0264B84UL, 0x19D12036UL), d(0x40264B84UL, 0x19D12036UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 209, dDiv(d(0x4175C65AUL, 0x2BC06A09UL), d(0x3E85C65AUL, 0x2BC06A09UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dSub", 210, dSub(d(0xBD400000UL, 0x00000000UL), d(0x5F020000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dMul", 211, dMul(d(0x418C0000UL, 0x00000000UL), d(0x42FFFFFFUL, 0xFFFFFFFFUL)));
    _fp_set_fpscr(3UL << MODE);
    base10("212", d(0xC35FFFFFUL, 0xFFFFFFFEUL));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 213, dMul(d(0x416FFFFFUL, 0xFFFFFFFFUL), d(0x15D00000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_fne", 214, _d_fne(d(0x3E8488D8UL, 0x44211AFCUL), d(0x3E8488D8UL, 0x44211AFCUL)));
    _fp_set_fpscr(2UL << MODE);
    big("correctedSub", 215, correctedSub(d(0x41A60000UL, 0x00000000UL), d(0xC1A60000UL, 0x00000000UL), 48));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 216, dAdd(d(0x3F140000UL, 0x00000000UL), d(0xBF140000UL, 0x00000002UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dSub", 217, dSub(d(0x6BDA0000UL, 0x00000000UL), d(0xE26A0000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 218, atof("+63616253.2972796767"));
    _fp_set_fpscr(3UL << MODE);
    ftoa("219", d(0xB9606AB8UL, 0xDADA9766UL));
}

static void part11(void)
{
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 220, dDiv(d(0x412C9168UL, 0x00000000UL), d(0xC12C9168UL, 0x0000000FUL)));
    _fp_set_fpscr(3UL << MODE);
    big("fFtod", 221, fFtod((FlpFloat)0xB9080000UL));
    _fp_set_fpscr(1UL << MODE);
    ftoa("222", d(0xBF9E7463UL, 0x29451DDFUL));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 223, dMul(d(0x438C0000UL, 0x00000000UL), d(0xC38C0000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dAdd", 224, dAdd(d(0xFFF00000UL, 0x00000000UL), d(0xFFE00000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    ftoa("225", d(0xC3DB31A9UL, 0xB049C711UL));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 226, dDiv(d(0xC25DC534UL, 0x00000000UL), d(0xC0BDC534UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dAdd", 227, dAdd(d(0xCF340000UL, 0x00000000UL), d(0xD1540000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 228, _f_mul((FlpFloat)0x00000001UL, (FlpFloat)0x00000001UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 229, _f_mul((FlpFloat)0x76D249FBUL, (FlpFloat)0xF6D249F8UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 230, _f_add((FlpFloat)0xF8380000UL, (FlpFloat)0x7E300000UL));
    _fp_set_fpscr(1UL << MODE);
    big("correctedAdd", 231, correctedAdd(d(0xC1280000UL, 0x00000000UL), d(0x41280000UL, 0x0000000EUL), 48));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 232, atof("41166260574.391"));
    _fp_set_fpscr(1UL << MODE);
    big("dSub", 233, dSub(d(0x7FF00000UL, 0x00000000UL), d(0xFFF00000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dUtod", 234, dUtod(0x4EEB05DAUL));
    _fp_set_fpscr(1UL << MODE);
    base10("235", d(0xC8695277UL, 0xC51DCDD4UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 236, _f_sub((FlpFloat)0x80000000UL, (FlpFloat)0x00000002UL));
    _fp_set_fpscr(3UL << MODE);
    ftoa("237", d(0x4860CA2DUL, 0x17D3921FUL));
    _fp_set_fpscr(1UL << MODE);
    big("dSub", 238, dSub(d(0x3ED3748BUL, 0xBB43A81BUL), d(0xBED3748BUL, 0xBB43A81BUL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("239", d(0xBE404A16UL, 0xA65FCC19UL));
}

static void part12(void)
{
    _fp_set_fpscr(2UL << MODE);
    ftoa("240", d(0x401EFE9DUL, 0x1BD30CB7UL));
    _fp_set_fpscr(2UL << MODE);
    big("dMul", 241, dMul(d(0xC0894C8FUL, 0x5C28F5C3UL), d(0x40894C8FUL, 0x5C28F5C3UL)));
    _fp_set_fpscr(3UL << MODE);
    whole("_d_dtoi", 242, (Int32)_d_dtoi(d(0x41B68626UL, 0x8CB6DB6EUL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtou", 243, (Int32)_d_dtou(d(0xC1E1291FUL, 0xBC900000UL)));
    _fp_set_fpscr(3UL << MODE);
    ftoa("244", d(0x405B98C5UL, 0x00000000UL));
    _fp_set_fpscr(1UL << MODE);
    little("_f_mul", 245, _f_mul((FlpFloat)0x3E880000UL, (FlpFloat)0xC0500000UL));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 246, dMul(d(0x40800000UL, 0x00000000UL), d(0xC0800000UL, 0x0000000EUL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_div", 247, _f_div((FlpFloat)0x1CD92682UL, (FlpFloat)0x9CD92681UL));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 248, dDiv(d(0x40180000UL, 0x00000000UL), d(0x42280000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    little("_f_utof", 249, _f_utof(0x78BB8EC7UL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_cmpe", 250, _d_cmpe(d(0x6503FE44UL, 0xA1F78C92UL), d(0xC0728000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 251, dDiv(d(0x423FFFFFUL, 0xFFFFFFFDUL), d(0x43AFFFFFUL, 0xFFFFFFFDUL)));
    _fp_set_fpscr(0UL << MODE);
    big("correctedSub", 252, correctedSub(d(0xBDE593DBUL, 0x00000000UL), d(0xBEB593DBUL, 0x00000000UL), 48));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 253, _f_add((FlpFloat)0x3FD00000UL, (FlpFloat)0xBFD00007UL));
    _fp_set_fpscr(1UL << MODE);
    big("correctedAdd", 254, correctedAdd(d(0x43700000UL, 0x00000000UL), d(0x44E00000UL, 0x00000000UL), 52));
    _fp_set_fpscr(3UL << MODE);
    ftoa("255", d(0x710A0000UL, 0x00000000UL));
    _fp_set_fpscr(1UL << MODE);
    base10("256", d(0x4444D966UL, 0x68BF8F6AUL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 257, dAdd(d(0xC3606CAEUL, 0xA930C3E5UL), d(0x27052F8EUL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    ftoa("258", d(0xDA5379BBUL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    big("correctedSub", 259, correctedSub(d(0x7FF00000UL, 0x00000000UL), d(0xFFF00000UL, 0x00000004UL), 52));
}

static void part13(void)
{
    _fp_set_fpscr(3UL << MODE);
    whole("_d_fgt", 260, _d_fgt(d(0x3F940000UL, 0x00000000UL), d(0x3F940000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    little("_f_mul", 261, _f_mul((FlpFloat)0x65A00000UL, (FlpFloat)0xE5A00002UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_div", 262, _f_div((FlpFloat)0x3B800000UL, (FlpFloat)0xBB800007UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("263", d(0x41832D22UL, 0x945DA8C5UL));
    _fp_set_fpscr(1UL << MODE);
    base10("264", d(0x22FE0000UL, 0x00000000UL));
    _fp_set_fpscr(3UL << MODE);
    little("_f_add", 265, _f_add((FlpFloat)0x76800000UL, (FlpFloat)0xF6800005UL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 266, dAdd(d(0x98DFFC8BUL, 0x00000000UL), d(0x9B0FFC8BUL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    little("_f_mul", 267, _f_mul((FlpFloat)0xF9E00000UL, (FlpFloat)0xC403A932UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("268", d(0xBEC7E26AUL, 0x4A1A0420UL));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 269, dSub(d(0x3EA74C68UL, 0x00000000UL), d(0x3B674C68UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("270", d(0xBC510E43UL, 0xFCD71A3BUL));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 271, dMul(d(0x400E6666UL, 0x66666666UL), d(0xE80FFFFFUL, 0xFFFFFFF8UL)));
    _fp_set_fpscr(1UL << MODE);
    base10("272", d(0x419FFFFFUL, 0xFFFFFFF9UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("273", d(0xC29C4C8EUL, 0xEB8E17FAUL));
    _fp_set_fpscr(1UL << MODE);
    little("_f_add", 274, _f_add((FlpFloat)0xC2F80000UL, (FlpFloat)0xC3300000UL));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_dtoi", 275, (Int32)_d_dtoi(d(0xC1FAE91BUL, 0xE0200000UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtoi", 276, (Int32)_d_dtoi(d(0x41E58E9CUL, 0x06300000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dMul", 277, dMul(d(0x93C88437UL, 0x3DBE02C2UL), d(0x13C88437UL, 0x3DBE02CCUL)));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 278, atof("-01."));
    _fp_set_fpscr(3UL << MODE);
    little("_f_sub", 279, _f_sub((FlpFloat)0x37F80000UL, (FlpFloat)0xB7F80002UL));
}

static void part14(void)
{
    _fp_set_fpscr(0UL << MODE);
    ftoa("280", d(0x417087E4UL, 0x87FFFFE5UL));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_cmpe", 281, _d_cmpe(d(0xCA1FFFFFUL, 0xFFFFFFF8UL), d(0xC6AFFFFFUL, 0xFFFFFFF8UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 282, dMul(d(0xD15E5D71UL, 0x9CA8E184UL), d(0x515E5D71UL, 0x9CA8E186UL)));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_flt", 283, _d_flt(d(0xC1BB9E81UL, 0xDD688081UL), d(0x433C0000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_utof", 284, _f_utof(0xC2CA886EUL));
    _fp_set_fpscr(3UL << MODE);
    little("_f_sub", 285, _f_sub((FlpFloat)0x40800000UL, (FlpFloat)0xC1498159UL));
    _fp_set_fpscr(3UL << MODE);
    base10("286", d(0x41380000UL, 0x00000000UL));
    _fp_set_fpscr(1UL << MODE);
    ftoa("287", d(0xC6640195UL, 0x443DA0C4UL));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 288, dMul(d(0xC0813800UL, 0x00000000UL), d(0x40813800UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    little("_d_dtof", 289, _d_dtof(d(0x3DAA2067UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 290, atof("0"));
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 291, atof("078473E+267"));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 292, atof("5.6e-19"));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 293, dMul(d(0x1D7FFFFFUL, 0xFFFFFFFCUL), d(0xC1CBC93EUL, 0x2C000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 294, dDiv(d(0x59260000UL, 0x00000000UL), d(0x3FF00000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dSub", 295, dSub(d(0x406661EBUL, 0x851EB852UL), d(0xC1FE0000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    ftoa("296", d(0x3C8CDB92UL, 0xC9C1EC62UL));
    _fp_set_fpscr(3UL << MODE);
    big("dMul", 297, dMul(d(0xC3200000UL, 0x00000000UL), d(0xC1000000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 298, atof("-782427.931187"));
    _fp_set_fpscr(1UL << MODE);
    big("dSub", 299, dSub(d(0x40C20000UL, 0x00000000UL), d(0xC0C20000UL, 0x0000000AUL)));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    part0();
    part1();
    part2();
    part3();
    part4();
    part5();
    part6();
    part7();
    part8();
    part9();
    part10();
    part11();
    part12();
    part13();
    part14();
    probeEnd();
    return 0;
}
