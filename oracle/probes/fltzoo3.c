/*
 * 300 calls of the floating-point managers, their numbers made in a
 * pseudo-random order, seed 3, each in a rounding mode: the four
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
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 0, _f_add((FlpFloat)0x3DC00000UL, (FlpFloat)0x93F00000UL));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 1, _d_dtof(d(0xA69FFFFFUL, 0xFFFFFFFDUL)));
    _fp_set_fpscr(2UL << MODE);
    big("dDiv", 2, dDiv(d(0x917FFFFFUL, 0xFFFFFFFAUL), d(0x915FFFFFUL, 0xFFFFFFFAUL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("3", d(0xC78C9C82UL, 0x3B41DAA6UL));
    _fp_set_fpscr(0UL << MODE);
    big("correctedSub", 4, correctedSub(d(0xC1AF1FF0UL, 0x2C000000UL), d(0x41AF1FF0UL, 0x2C000000UL), 28));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 5, dAdd(d(0xB0680000UL, 0x00000000UL), d(0x30680000UL, 0x0000000FUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 6, dAdd(d(0x0DEFFFFFUL, 0xFFFFFFFEUL), d(0x0BAFFFFFUL, 0xFFFFFFFEUL)));
    _fp_set_fpscr(2UL << MODE);
    ftoa("7", d(0xC4B4252BUL, 0xD493EBD8UL));
    _fp_set_fpscr(3UL << MODE);
    ftoa("8", d(0xC2A1493DUL, 0xD8C06005UL));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 9, dMul(d(0x3E380000UL, 0x00000000UL), d(0x3C380000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("fFtod", 10, fFtod((FlpFloat)0x3D37B5C2UL));
    _fp_set_fpscr(2UL << MODE);
    big("dMul", 11, dMul(d(0xBEE00000UL, 0x00000000UL), d(0x3EE00000UL, 0x00000006UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 12, _f_add((FlpFloat)0xBC680000UL, (FlpFloat)0xC2FC488DUL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_cmpe", 13, _d_cmpe(d(0x435E6511UL, 0xE230FFBCUL), d(0xC35E6511UL, 0xE230FFBCUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 14, dMul(d(0x000F0651UL, 0x0DA19205UL), d(0x800F0651UL, 0x0DA19205UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 15, _f_mul((FlpFloat)0xBC75FC71UL, (FlpFloat)0x3C75FC71UL));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 16, dDiv(d(0xBC80CC1EUL, 0x1FE78154UL), d(0x3C80CC1EUL, 0x1FE78154UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 17, dMul(d(0x3CC60000UL, 0x00000000UL), d(0x3AD60000UL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 18, dMul(d(0xC0AB74E9UL, 0x00E4A64EUL), d(0x40AB74E9UL, 0x00E4A64EUL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_f_ftoi", 19, (Int32)_f_ftoi((FlpFloat)0x00000000UL));
}

static void part1(void)
{
    _fp_set_fpscr(2UL << MODE);
    ftoa("20", d(0x3C0368D8UL, 0x1B638598UL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_cmpe", 21, _d_cmpe(d(0xBD0BFBC2UL, 0x8DF13F02UL), d(0xBD0BFBC2UL, 0x8DF13F02UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 22, dDiv(d(0x3FDE0000UL, 0x00000000UL), d(0xC0A15508UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 23, dDiv(d(0x0009182FUL, 0xB0DAC43AUL), d(0x415E5BC1UL, 0x66AB56FAUL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_flt", 24, _d_flt(d(0xC080010AUL, 0x3D70A3D7UL), d(0x4080010AUL, 0x3D70A3D5UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtoi", 25, (Int32)_d_dtoi(d(0xC1880000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    little("_d_dtof", 26, _d_dtof(d(0xB81FFFFFUL, 0xFFFFFFFEUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 27, dMul(d(0x408B0800UL, 0x00000000UL), d(0xC08B0800UL, 0x0000000DUL)));
    _fp_set_fpscr(2UL << MODE);
    little("_f_div", 28, _f_div((FlpFloat)0x3CE64246UL, (FlpFloat)0xBCE64246UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("29", d(0x03D54DB3UL, 0x55B59469UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("30", d(0x46517E25UL, 0xB15D974FUL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 31, atof("74211288.514460"));
    _fp_set_fpscr(2UL << MODE);
    big("correctedAdd", 32, correctedAdd(d(0xBE240000UL, 0x00000000UL), d(0x40126666UL, 0x66666666UL), 52));
    _fp_set_fpscr(1UL << MODE);
    big("dSub", 33, dSub(d(0xC84BA2FAUL, 0x00000000UL), d(0x7FF00000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_div", 34, _f_div((FlpFloat)0xC0C00000UL, (FlpFloat)0xBE5D08E8UL));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_fgt", 35, _d_fgt(d(0xC0828800UL, 0x00000000UL), d(0xC0828800UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 36, dMul(d(0xAE23BC10UL, 0x9E4BB6D0UL), d(0xAD43BC10UL, 0x9E4BB6D0UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 37, dSub(d(0xEDE99E36UL, 0xD6CED6C9UL), d(0xF0E99E36UL, 0xD6CED6C9UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 38, _f_mul((FlpFloat)0x39500000UL, (FlpFloat)0xB9500005UL));
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 39, atof("+323029682.19E0"));
}

static void part2(void)
{
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 40, atof("+32591519.44747384055e+2"));
    _fp_set_fpscr(0UL << MODE);
    little("_f_utof", 41, _f_utof(0x4E0253D6UL));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_dtou", 42, (Int32)_d_dtou(d(0x000FFFFFUL, 0xFFFFFFFFUL)));
    _fp_set_fpscr(2UL << MODE);
    big("correctedAdd", 43, correctedAdd(d(0xBE5FFFFFUL, 0xFFFFFFF9UL), d(0x13CFFFFFUL, 0xFFFFFFF9UL), 30));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 44, dAdd(d(0xB9AA0000UL, 0x00000000UL), d(0xB63A0000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    base10("45", d(0x3C167FABUL, 0x2716FB7CUL));
    _fp_set_fpscr(1UL << MODE);
    little("_f_mul", 46, _f_mul((FlpFloat)0x05EDEFE2UL, (FlpFloat)0x85EDEFE7UL));
    _fp_set_fpscr(2UL << MODE);
    whole("_f_ftoi", 47, (Int32)_f_ftoi((FlpFloat)0x3E8AC6A5UL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 48, atof("-2e-265"));
    _fp_set_fpscr(0UL << MODE);
    big("correctedSub", 49, correctedSub(d(0x18F35141UL, 0xBEC47223UL), d(0xC2200000UL, 0x00000000UL), 48));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 50, dDiv(d(0x400D9999UL, 0x9999999AUL), d(0x3DDD9999UL, 0x9999999AUL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 51, atof("+543800.28020037E+3"));
    _fp_set_fpscr(2UL << MODE);
    little("_f_mul", 52, _f_mul((FlpFloat)0xC42B75D3UL, (FlpFloat)0x442B75D6UL));
    _fp_set_fpscr(2UL << MODE);
    big("dMul", 53, dMul(d(0xBC50B9CDUL, 0x2B3268EBUL), d(0x401F3333UL, 0x33333333UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 54, dDiv(d(0x3DAAF0CBUL, 0x12E0286AUL), d(0x3DBAF0CBUL, 0x12E0286AUL)));
    _fp_set_fpscr(3UL << MODE);
    little("_f_mul", 55, _f_mul((FlpFloat)0x7F7FFFFFUL, (FlpFloat)0xBFC98980UL));
    _fp_set_fpscr(1UL << MODE);
    little("_f_mul", 56, _f_mul((FlpFloat)0xFF800000UL, (FlpFloat)0x7F800001UL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 57, dAdd(d(0xC0809000UL, 0x00000000UL), d(0x40809000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 58, dSub(d(0x3FF00000UL, 0x00000000UL), d(0xBE8FFFFFUL, 0xFFFFFFFEUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 59, dSub(d(0x41B77A34UL, 0xFE2939BAUL), d(0x9722D184UL, 0x00000000UL)));
}

static void part3(void)
{
    _fp_set_fpscr(0UL << MODE);
    whole("_d_feq", 60, _d_feq(d(0x407FFFFFUL, 0xFFFFFFFCUL), d(0x407FFFFFUL, 0xFFFFFFFCUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 61, dMul(d(0xBE86232CUL, 0x207CFF69UL), d(0x3E86232CUL, 0x207CFF69UL)));
    _fp_set_fpscr(2UL << MODE);
    big("correctedAdd", 62, correctedAdd(d(0xBCB8BC90UL, 0x5AB817DFUL), d(0xBD08BC90UL, 0x5AB817DFUL), 52));
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 63, atof("763942425.209"));
    _fp_set_fpscr(0UL << MODE);
    whole("_f_ftoi", 64, (Int32)_f_ftoi((FlpFloat)0x41480000UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 65, _f_add((FlpFloat)0xB8C00000UL, (FlpFloat)0x007FFFFFUL));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_feq", 66, _d_feq(d(0xBCAFFFFFUL, 0xFFFFFFFCUL), d(0xB94FFFFFUL, 0xFFFFFFFCUL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("67", d(0x80000000UL, 0x00000000UL));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 68, atof("0560727.386946e28"));
    _fp_set_fpscr(2UL << MODE);
    ftoa("69", d(0xBE71C597UL, 0x8F1436BEUL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_flt", 70, _d_flt(d(0xC0CFFFFFUL, 0xFFFFFFF9UL), d(0x3EFA954BUL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 71, _d_dtof(d(0xB7A80000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 72, _f_add((FlpFloat)0x3F6AA023UL, (FlpFloat)0xBF6AA023UL));
    _fp_set_fpscr(2UL << MODE);
    little("_f_mul", 73, _f_mul((FlpFloat)0xBF450F7CUL, (FlpFloat)0x3CB80000UL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 74, atof("-951.47"));
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 75, atof("-4856406856.234396158E201"));
    _fp_set_fpscr(1UL << MODE);
    little("_f_mul", 76, _f_mul((FlpFloat)0xBD552F9BUL, (FlpFloat)0x3D552F9CUL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 77, _f_sub((FlpFloat)0x00000001UL, (FlpFloat)0x3E63DEAAUL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("78", d(0xC4AD4F50UL, 0x79232C88UL));
    _fp_set_fpscr(3UL << MODE);
    whole("_d_dtoi", 79, (Int32)_d_dtoi(d(0x40D2760BUL, 0x00000000UL)));
}

static void part4(void)
{
    _fp_set_fpscr(3UL << MODE);
    whole("_d_dtoi", 80, (Int32)_d_dtoi(d(0x3DC28907UL, 0x1E342FFDUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 81, dAdd(d(0x7FEFFFFFUL, 0xFFFFFFFFUL), d(0x3D9FFFFFUL, 0xFFFFFFFDUL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("82", d(0x44E5ACFCUL, 0xCFCCAC91UL));
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 83, atof("10609.798E+107"));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 84, _d_dtof(d(0x80000000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 85, _d_dtof(d(0x3FB4EF95UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("correctedAdd", 86, correctedAdd(d(0x3D7FFFFFUL, 0xFFFFFFF9UL), d(0xBD7FFFFFUL, 0xFFFFFFF9UL), 48));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_fne", 87, _d_fne(d(0xC08B52CCUL, 0xCCCCCCCDUL), d(0xC39B52CCUL, 0xCCCCCCCDUL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("88", d(0x3D82A682UL, 0xB830CA00UL));
    _fp_set_fpscr(0UL << MODE);
    big("correctedSub", 89, correctedSub(d(0x360FFFFFUL, 0xFFFFFFF9UL), d(0xC1040000UL, 0x00000000UL), 52));
    _fp_set_fpscr(0UL << MODE);
    ftoa("90", d(0xD35FFFFFUL, 0xFFFFFFFCUL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_fle", 91, _d_fle(d(0x405A3000UL, 0x00000000UL), d(0x00000000UL, 0x00000001UL)));
    _fp_set_fpscr(2UL << MODE);
    base10("92", d(0x399DE68CUL, 0xD1B4E0C5UL));
    _fp_set_fpscr(2UL << MODE);
    big("dMul", 93, dMul(d(0xBF58342AUL, 0xC6CEFE5AUL), d(0x3F58342AUL, 0xC6CEFE55UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dDiv", 94, dDiv(d(0x7FF00000UL, 0x00000000UL), d(0xFFF00000UL, 0x00000003UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("95", d(0x3EF68D70UL, 0xF2A3C7C1UL));
    _fp_set_fpscr(2UL << MODE);
    big("dMul", 96, dMul(d(0xC0A37407UL, 0x00000000UL), d(0xC10D0EDDUL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dAdd", 97, dAdd(d(0xBEF27A2BUL, 0x00000000UL), d(0x3EF27A2BUL, 0x0000000EUL)));
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 98, atof("51166"));
    _fp_set_fpscr(0UL << MODE);
    little("_f_div", 99, _f_div((FlpFloat)0x38CDBF21UL, (FlpFloat)0x40600000UL));
}

static void part5(void)
{
    _fp_set_fpscr(2UL << MODE);
    big("dAdd", 100, dAdd(d(0xBF27AB2CUL, 0x00000000UL), d(0x00000000UL, 0x00000001UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("101", d(0x40636000UL, 0x00000000UL));
    _fp_set_fpscr(3UL << MODE);
    base10("102", d(0x3BF52E04UL, 0x9B64C6B6UL));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 103, dDiv(d(0xC2D47D2DUL, 0x1AB38061UL), d(0x42D47D2DUL, 0x1AB38061UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 104, dAdd(d(0xBECE0000UL, 0x00000000UL), d(0xC0EE0000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtoi", 105, (Int32)_d_dtoi(d(0x41DCC7B8UL, 0x4C600000UL)));
    _fp_set_fpscr(3UL << MODE);
    whole("_d_cmpe", 106, _d_cmpe(d(0x3E8C426CUL, 0x00000000UL), d(0x3BAC426CUL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    ftoa("107", d(0xC9AC69A5UL, 0xA477036DUL));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_fgt", 108, _d_fgt(d(0x408D8B33UL, 0x33333333UL), d(0x408D8B33UL, 0x33333333UL)));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 109, atof("940233791.3810574790"));
    _fp_set_fpscr(2UL << MODE);
    ftoa("110", d(0xBD980000UL, 0x00000000UL));
    _fp_set_fpscr(3UL << MODE);
    whole("_d_dtoi", 111, (Int32)_d_dtoi(d(0xC1D3F29BUL, 0xED800000UL)));
    _fp_set_fpscr(3UL << MODE);
    base10("112", d(0xBB66729AUL, 0xEBC277F1UL));
    _fp_set_fpscr(1UL << MODE);
    big("dAdd", 113, dAdd(d(0x000FFFFFUL, 0xFFFFFFFFUL), d(0x800FFFFFUL, 0xFFFFFFF5UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dSub", 114, dSub(d(0xBF2FFFFFUL, 0xFFFFFFFDUL), d(0x3F2FFFFFUL, 0xFFFFFFFDUL)));
    _fp_set_fpscr(3UL << MODE);
    little("_f_itof", 115, _f_itof((Int32)0x31EBE6BEUL));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 116, dDiv(d(0x43240000UL, 0x00000000UL), d(0x46640000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtou", 117, (Int32)_d_dtou(d(0x00000000UL, 0x00000001UL)));
    _fp_set_fpscr(0UL << MODE);
    base10("118", d(0x41620000UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    whole("_f_ftou", 119, (Int32)_f_ftou((FlpFloat)0xC1500000UL));
}

static void part6(void)
{
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 120, atof("8543956019.931e+1"));
    _fp_set_fpscr(3UL << MODE);
    whole("_d_cmp", 121, _d_cmp(d(0x41CBB4F9UL, 0x6B800000UL), d(0x41CBB4F9UL, 0x6B800000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dDiv", 122, dDiv(d(0x41932713UL, 0x00000000UL), d(0x3EB32713UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dMul", 123, dMul(d(0xBE1A4F3EUL, 0x39B935CDUL), d(0x3E1A4F3EUL, 0x39B935C4UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("124", d(0xBB900548UL, 0x11B289A4UL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_flt", 125, _d_flt(d(0xC1C60E47UL, 0x72000000UL), d(0x41C60E47UL, 0x7200000AUL)));
    _fp_set_fpscr(2UL << MODE);
    big("dSub", 126, dSub(d(0x3FD99999UL, 0x9999999AUL), d(0xBFD99999UL, 0x9999999AUL)));
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 127, atof("-74115990.50124E+317"));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 128, dMul(d(0x000FFFFFUL, 0xFFFFFFFFUL), d(0x800FFFFFUL, 0xFFFFFFFFUL)));
    _fp_set_fpscr(1UL << MODE);
    big("dAdd", 129, dAdd(d(0xBDD40000UL, 0x00000000UL), d(0xBF4FFFFFUL, 0xFFFFFFFEUL)));
    _fp_set_fpscr(3UL << MODE);
    ftoa("130", d(0xCEB80000UL, 0x00000000UL));
    _fp_set_fpscr(3UL << MODE);
    little("_d_dtof", 131, _d_dtof(d(0x9EEFFFFFUL, 0xFFFFFFFDUL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_f_ftou", 132, (Int32)_f_ftou((FlpFloat)0xC3645EFBUL));
    _fp_set_fpscr(0UL << MODE);
    base10("133", d(0xC2539E4AUL, 0x67D80000UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("134", d(0x53296475UL, 0xD7EB43FEUL));
    _fp_set_fpscr(2UL << MODE);
    base10("135", d(0xBD6C1FFBUL, 0x6F5E3270UL));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 136, dDiv(d(0x80000000UL, 0x00000000UL), d(0x80100000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    little("_f_div", 137, _f_div((FlpFloat)0x307424E0UL, (FlpFloat)0xB07424E3UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("138", d(0x32F1A940UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    base10("139", d(0xC838223AUL, 0xED99D043UL));
}

static void part7(void)
{
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 140, _f_mul((FlpFloat)0x68416193UL, (FlpFloat)0xE8416191UL));
    _fp_set_fpscr(3UL << MODE);
    big("dItod", 141, dItod((Int32)0x4F7A60D3UL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 142, atof("6"));
    _fp_set_fpscr(2UL << MODE);
    little("_f_div", 143, _f_div((FlpFloat)0xC4780000UL, (FlpFloat)0x4741E2ABUL));
    _fp_set_fpscr(0UL << MODE);
    big("correctedAdd", 144, correctedAdd(d(0xDF776705UL, 0x00000000UL), d(0xE2076705UL, 0x00000000UL), 48));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 145, atof("74771.0564"));
    _fp_set_fpscr(1UL << MODE);
    ftoa("146", d(0xC058B05AUL, 0x16616B5CUL));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 147, _d_dtof(d(0x6B28090DUL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_flt", 148, _d_flt(d(0x00000000UL, 0x00000001UL), d(0x00000000UL, 0x00000001UL)));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 149, atof("1512299383.7438594559"));
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 150, _f_mul((FlpFloat)0x71000000UL, (FlpFloat)0x47F00000UL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 151, dAdd(d(0x8B1FFFFFUL, 0xFFFFFFFCUL), d(0x87AFFFFFUL, 0xFFFFFFFCUL)));
    _fp_set_fpscr(3UL << MODE);
    ftoa("152", d(0x4650BD45UL, 0xBF8AE2A6UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 153, _f_add((FlpFloat)0x5A05C1B5UL, (FlpFloat)0xDA05C1B3UL));
    _fp_set_fpscr(3UL << MODE);
    big("correctedAdd", 154, correctedAdd(d(0x408B4800UL, 0x00000000UL), d(0x3E0B4800UL, 0x00000000UL), 52));
    _fp_set_fpscr(2UL << MODE);
    little("_d_dtof", 155, _d_dtof(d(0xC4F00000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 156, dAdd(d(0x3FF00000UL, 0x00000000UL), d(0xBFF00000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("157", d(0x4316766EUL, 0x00000000UL));
    _fp_set_fpscr(2UL << MODE);
    little("_d_dtof", 158, _d_dtof(d(0xB87BC740UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    whole("_f_ftoi", 159, (Int32)_f_ftoi((FlpFloat)0xB8980000UL));
}

static void part8(void)
{
    _fp_set_fpscr(1UL << MODE);
    whole("_f_ftoi", 160, (Int32)_f_ftoi((FlpFloat)0x4222D745UL));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 161, _d_dtof(d(0x3B1FFFFFUL, 0xFFFFFFF8UL)));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_flt", 162, _d_flt(d(0x80000000UL, 0x00000000UL), d(0x80000000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("163", d(0x41DD3C90UL, 0xCC9176D8UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_div", 164, _f_div((FlpFloat)0x9A480000UL, (FlpFloat)0x1A480000UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 165, _f_add((FlpFloat)0x42F80000UL, (FlpFloat)0x33C00000UL));
    _fp_set_fpscr(2UL << MODE);
    little("_f_div", 166, _f_div((FlpFloat)0xBC25B97CUL, (FlpFloat)0x3C25B97EUL));
    _fp_set_fpscr(2UL << MODE);
    little("_f_mul", 167, _f_mul((FlpFloat)0x3926E29FUL, (FlpFloat)0xB926E29BUL));
    _fp_set_fpscr(0UL << MODE);
    whole("_f_ftoi", 168, (Int32)_f_ftoi((FlpFloat)0x3E8D1293UL));
    _fp_set_fpscr(1UL << MODE);
    little("_f_sub", 169, _f_sub((FlpFloat)0x40380000UL, (FlpFloat)0xBE7724A0UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 170, _f_add((FlpFloat)0xBF576504UL, (FlpFloat)0x3F576504UL));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 171, atof("44930620455.5843241E-289"));
    _fp_set_fpscr(0UL << MODE);
    ftoa("172", d(0xC35CD2D4UL, 0x3EB753D9UL));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 173, dMul(d(0xBDFC2AABUL, 0x00000000UL), d(0xC0FC2AABUL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dDiv", 174, dDiv(d(0xBD8C0000UL, 0x00000000UL), d(0x3D8C0000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtoi", 175, (Int32)_d_dtoi(d(0xC1A54B92UL, 0x7EDB6DB7UL)));
    _fp_set_fpscr(1UL << MODE);
    base10("176", d(0xC659821BUL, 0x79B300EAUL));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_dtou", 177, (Int32)_d_dtou(d(0x428F413DUL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_fle", 178, _d_fle(d(0x7FF00000UL, 0x00000000UL), d(0x7FE00000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 179, atof("510.2E9"));
}

static void part9(void)
{
    _fp_set_fpscr(2UL << MODE);
    whole("_d_fne", 180, _d_fne(d(0xBD48F776UL, 0x95F8EB07UL), d(0xBD48F776UL, 0x95F8EB07UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 181, dMul(d(0x41C0697CUL, 0xE5000000UL), d(0xC1C0697CUL, 0xE5000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 182, dMul(d(0x489CD102UL, 0x00000000UL), d(0xC89CD102UL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    little("_f_itof", 183, _f_itof((Int32)0x78B65EC8UL));
    _fp_set_fpscr(3UL << MODE);
    base10("184", d(0x407E7170UL, 0xA3D70A3DUL));
    _fp_set_fpscr(2UL << MODE);
    little("_f_add", 185, _f_add((FlpFloat)0xBC1F2A41UL, (FlpFloat)0x1D800000UL));
    _fp_set_fpscr(2UL << MODE);
    big("dAdd", 186, dAdd(d(0xC0FA0000UL, 0x00000000UL), d(0xC3FA0000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 187, dDiv(d(0x27980000UL, 0x00000000UL), d(0x28380000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    ftoa("188", d(0x3DDA3E5FUL, 0xEFA426F0UL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 189, atof("-166E168"));
    _fp_set_fpscr(0UL << MODE);
    big("correctedSub", 190, correctedSub(d(0x3F916CECUL, 0x00000000UL), d(0xBF916CECUL, 0x00000007UL), 8));
    _fp_set_fpscr(2UL << MODE);
    ftoa("191", d(0x451019D5UL, 0x63787418UL));
    _fp_set_fpscr(2UL << MODE);
    little("_f_add", 192, _f_add((FlpFloat)0x722CA893UL, (FlpFloat)0xF22CA896UL));
    _fp_set_fpscr(1UL << MODE);
    big("dDiv", 193, dDiv(d(0x40BA778FUL, 0xA36669D3UL), d(0x42EA778FUL, 0xA36669D3UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dDiv", 194, dDiv(d(0x41D60000UL, 0x00000000UL), d(0xC1D60000UL, 0x00000002UL)));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_fne", 195, _d_fne(d(0xC8BFFFFFUL, 0xFFFFFFF9UL), d(0x401CCCCCUL, 0xCCCCCCCDUL)));
    _fp_set_fpscr(3UL << MODE);
    little("_f_itof", 196, _f_itof((Int32)0x3DFE1EE1UL));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 197, dMul(d(0xC04BBF5AUL, 0xC9BBA7C8UL), d(0x404BBF5AUL, 0xC9BBA7CEUL)));
    _fp_set_fpscr(2UL << MODE);
    big("correctedSub", 198, correctedSub(d(0x40146666UL, 0x66666666UL), d(0xC0146666UL, 0x66666666UL), 10));
    _fp_set_fpscr(0UL << MODE);
    big("correctedAdd", 199, correctedAdd(d(0xC1730ADBUL, 0x0EC04152UL), d(0xC4430ADBUL, 0x0EC04152UL), 48));
}

static void part10(void)
{
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 200, dDiv(d(0x3DC3D000UL, 0x8718D8F0UL), d(0xBDC3D000UL, 0x8718D8F0UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 201, dMul(d(0x4189CE23UL, 0x00000000UL), d(0xC189CE23UL, 0x00000006UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 202, dSub(d(0x1D0471C8UL, 0x00000000UL), d(0xBE06BFCCUL, 0x5B6F8F3EUL)));
    _fp_set_fpscr(2UL << MODE);
    big("dAdd", 203, dAdd(d(0x40626000UL, 0x00000000UL), d(0x401CCCCCUL, 0xCCCCCCCDUL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_cmpe", 204, _d_cmpe(d(0xA8A01F1EUL, 0xB9BD9187UL), d(0xA6301F1EUL, 0xB9BD9187UL)));
    _fp_set_fpscr(2UL << MODE);
    little("_f_add", 205, _f_add((FlpFloat)0xD9340558UL, (FlpFloat)0x5934055FUL));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 206, dMul(d(0xBF0FFFFFUL, 0xFFFFFFFCUL), d(0xC0CFFFFFUL, 0xFFFFFFFCUL)));
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 207, atof("14657310020.2169E+209"));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 208, atof("014622595.58e+20"));
    _fp_set_fpscr(0UL << MODE);
    ftoa("209", d(0x3D063E45UL, 0x5F0966DDUL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 210, atof("3"));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 211, dSub(d(0x7FF00000UL, 0x00000000UL), d(0xFFF00000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 212, dMul(d(0x836C0000UL, 0x00000000UL), d(0x3ECD03EEUL, 0x931D0B5BUL)));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 213, dMul(d(0x40139999UL, 0x9999999AUL), d(0xC0139999UL, 0x9999999AUL)));
    _fp_set_fpscr(3UL << MODE);
    ftoa("214", d(0x45E70BC4UL, 0x2C629D58UL));
    _fp_set_fpscr(1UL << MODE);
    little("_f_div", 215, _f_div((FlpFloat)0xC2426CBFUL, (FlpFloat)0x42426CBCUL));
    _fp_set_fpscr(2UL << MODE);
    ftoa("216", d(0x4613B03EUL, 0xE415AFC3UL));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 217, dMul(d(0x416FFFFFUL, 0xFFFFFFFEUL), d(0x3F3FFFFFUL, 0xFFFFFFFEUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 218, dDiv(d(0xBE420000UL, 0x00000000UL), d(0xC1020000UL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dDiv", 219, dDiv(d(0x3F4FFFFFUL, 0xFFFFFFFEUL), d(0xBF4FFFFFUL, 0xFFFFFFFEUL)));
}

static void part11(void)
{
    _fp_set_fpscr(0UL << MODE);
    big("correctedAdd", 220, correctedAdd(d(0xBD597776UL, 0x00000000UL), d(0xBC897776UL, 0x00000000UL), 48));
    _fp_set_fpscr(3UL << MODE);
    big("fFtod", 221, fFtod((FlpFloat)0xC2A80000UL));
    _fp_set_fpscr(2UL << MODE);
    ftoa("222", d(0xB9742532UL, 0x6765F698UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("223", d(0x2EF40000UL, 0x00000000UL));
    _fp_set_fpscr(1UL << MODE);
    big("dAdd", 224, dAdd(d(0x40B00000UL, 0x00000000UL), d(0xC0B00000UL, 0x0000000EUL)));
    _fp_set_fpscr(3UL << MODE);
    little("_f_sub", 225, _f_sub((FlpFloat)0x42580000UL, (FlpFloat)0x44F80000UL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 226, atof("0149.69786"));
    _fp_set_fpscr(3UL << MODE);
    ftoa("227", d(0x4048F3D2UL, 0x4180D3D0UL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 228, dAdd(d(0xB1F40000UL, 0x00000000UL), d(0x31F40000UL, 0x00000009UL)));
    _fp_set_fpscr(2UL << MODE);
    ftoa("229", d(0xC003E2C3UL, 0x7966F42BUL));
    _fp_set_fpscr(2UL << MODE);
    big("dMul", 230, dMul(d(0xBCDD72A0UL, 0x00000000UL), d(0xBD3D72A0UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 231, dDiv(d(0xFDC00000UL, 0x00000000UL), d(0x7DC00000UL, 0x00000005UL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 232, atof("+097.08937731"));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 233, dDiv(d(0xBD840000UL, 0x00000000UL), d(0xBEB40000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 234, _d_dtof(d(0xC1DE86F0UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dSub", 235, dSub(d(0x3E880000UL, 0x00000000UL), d(0x87222ACDUL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    ftoa("236", d(0x3C67CAA7UL, 0xC4E07187UL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 237, atof("-84985.974112953e-1"));
    _fp_set_fpscr(2UL << MODE);
    big("dAdd", 238, dAdd(d(0xBE04B0C7UL, 0x00000000UL), d(0x3E04B0C7UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_itof", 239, _f_itof((Int32)0xB4B25851UL));
}

static void part12(void)
{
    _fp_set_fpscr(1UL << MODE);
    little("_f_sub", 240, _f_sub((FlpFloat)0x8B500000UL, (FlpFloat)0x3F1AA33AUL));
    _fp_set_fpscr(0UL << MODE);
    base10("241", d(0x7FF80000UL, 0x00000000UL));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_dtou", 242, (Int32)_d_dtou(d(0xC1E6C07EUL, 0xA7A00000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dSub", 243, dSub(d(0x00000000UL, 0x00000000UL), d(0x80000000UL, 0x00000007UL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 244, atof("+0592620e215"));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_fne", 245, _d_fne(d(0xC4FE0000UL, 0x00000000UL), d(0xC4FE0000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("246", d(0xAF2A2397UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 247, dDiv(d(0xD9C40000UL, 0x00000000UL), d(0x59C40000UL, 0x0000000FUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 248, dSub(d(0x000FFFFFUL, 0xFFFFFFFFUL), d(0x001FFFFFUL, 0xFFFFFFFFUL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 249, atof("848765832.8472e+20"));
    _fp_set_fpscr(1UL << MODE);
    little("_f_add", 250, _f_add((FlpFloat)0xC3780000UL, (FlpFloat)0x42080000UL));
    _fp_set_fpscr(2UL << MODE);
    base10("251", d(0xBF0B9C3AUL, 0xB2B9D0D6UL));
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 252, atof("141998"));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 253, atof("-895514.9462011"));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtou", 254, (Int32)_d_dtou(d(0xC1E2826FUL, 0x35600000UL)));
    _fp_set_fpscr(2UL << MODE);
    ftoa("255", d(0xBD288A92UL, 0x083B257BUL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 256, _f_sub((FlpFloat)0xBD580000UL, (FlpFloat)0xDDCEAE50UL));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 257, dSub(d(0xC28A0000UL, 0x00000000UL), d(0xC3DA0000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 258, atof("12.5240492E164"));
    _fp_set_fpscr(2UL << MODE);
    little("_f_sub", 259, _f_sub((FlpFloat)0xC06E3B1DUL, (FlpFloat)0x3DE3DBBEUL));
}

static void part13(void)
{
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 260, _f_add((FlpFloat)0x584F05CDUL, (FlpFloat)0xD84F05CAUL));
    _fp_set_fpscr(1UL << MODE);
    big("dAdd", 261, dAdd(d(0x2121C5FDUL, 0xA8708B5CUL), d(0x22F1C5FDUL, 0xA8708B5CUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 262, dSub(d(0x3FAB27ABUL, 0x00000000UL), d(0xC1AB8DFCUL, 0x5A000000UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dAdd", 263, dAdd(d(0xFFF00000UL, 0x00000000UL), d(0xFE400000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 264, dAdd(d(0xB830063FUL, 0xCF890D8AUL), d(0xB9C0063FUL, 0xCF890D8AUL)));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_cmp", 265, _d_cmp(d(0xC2EC0000UL, 0x00000000UL), d(0xC2EC0000UL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 266, dMul(d(0x41C0A562UL, 0xF4800000UL), d(0xC1C0A562UL, 0xF4800006UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtou", 267, (Int32)_d_dtou(d(0x3F30F876UL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    ftoa("268", d(0x3E3996F8UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 269, atof("-31906058608.77"));
    _fp_set_fpscr(0UL << MODE);
    big("correctedAdd", 270, correctedAdd(d(0x3E2CCC5BUL, 0x49A274F2UL), d(0xBE2CCC5BUL, 0x49A274F2UL), 52));
    _fp_set_fpscr(1UL << MODE);
    ftoa("271", d(0xC15130F8UL, 0xA3333329UL));
    _fp_set_fpscr(0UL << MODE);
    base10("272", d(0xC3A60000UL, 0x00000000UL));
    _fp_set_fpscr(1UL << MODE);
    little("_f_mul", 273, _f_mul((FlpFloat)0x3726C5A4UL, (FlpFloat)0xB726C5A5UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("274", d(0xBF780000UL, 0x00000000UL));
    _fp_set_fpscr(2UL << MODE);
    little("_f_sub", 275, _f_sub((FlpFloat)0x3D3C0768UL, (FlpFloat)0xC5280000UL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 276, dAdd(d(0xFA1FFFFFUL, 0xFFFFFFF8UL), d(0x7A1FFFFFUL, 0xFFFFFFF3UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 277, dMul(d(0x3CC80000UL, 0x00000000UL), d(0x3E40ABABUL, 0xC2A16B1BUL)));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 278, atof("9612521.346023943"));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 279, dMul(d(0x406B2000UL, 0x00000000UL), d(0xBD3FFFFFUL, 0xFFFFFFFAUL)));
}

static void part14(void)
{
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 280, dMul(d(0x3EBFFFFFUL, 0xFFFFFFFFUL), d(0xBEBFFFFFUL, 0xFFFFFFF6UL)));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_fle", 281, _d_fle(d(0x00013552UL, 0x23C193EBUL), d(0x80013552UL, 0x23C193EBUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 282, dMul(d(0x3C78FE71UL, 0x00000000UL), d(0xBC78FE71UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 283, atof("+40966933"));
    _fp_set_fpscr(3UL << MODE);
    little("_f_div", 284, _f_div((FlpFloat)0xC2B00000UL, (FlpFloat)0x42B00001UL));
    _fp_set_fpscr(1UL << MODE);
    big("dAdd", 285, dAdd(d(0x40B29D62UL, 0xDA675E32UL), d(0x3EFFFFFFUL, 0xFFFFFFFEUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 286, dMul(d(0x40073333UL, 0x33333333UL), d(0x42B73333UL, 0x33333333UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 287, dDiv(d(0xBDC37533UL, 0xCFF16AF0UL), d(0x3DC37533UL, 0xCFF16AF0UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 288, _d_dtof(d(0xC023A439UL, 0x64EA09CCUL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_cmp", 289, _d_cmp(d(0xDAC89FCDUL, 0x29264673UL), d(0x5AC89FCDUL, 0x29264673UL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 290, atof("341495042.497265"));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 291, atof("-8652500"));
    _fp_set_fpscr(0UL << MODE);
    big("dItod", 292, dItod((Int32)0x42E2D616UL));
    _fp_set_fpscr(2UL << MODE);
    ftoa("293", d(0xC2023197UL, 0x2523C479UL));
    _fp_set_fpscr(3UL << MODE);
    big("dMul", 294, dMul(d(0xBDF0D1BFUL, 0x00000000UL), d(0x3DF0D1BFUL, 0x0000000DUL)));
    _fp_set_fpscr(3UL << MODE);
    base10("295", d(0xBE8C9C8CUL, 0x375805A0UL));
    _fp_set_fpscr(3UL << MODE);
    little("_f_utof", 296, _f_utof(0xF61003C0UL));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 297, atof("-754293443.10e-0"));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 298, dDiv(d(0xC2320000UL, 0x00000000UL), d(0x7FF00000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 299, atof("12481475.10776247e172"));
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
