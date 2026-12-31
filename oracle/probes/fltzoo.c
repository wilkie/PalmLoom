/*
 * 300 calls of the floating-point managers, their numbers made in a
 * pseudo-random order, seed 1, each in a rounding mode: the four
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
    big("dDiv", 0, dDiv(d(0xA0BFFFFFUL, 0xFFFFFFFCUL), d(0x20BFFFFFUL, 0xFFFFFFFDUL)));
    _fp_set_fpscr(1UL << MODE);
    base10("1", d(0x431277ECUL, 0xF65EAB29UL));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 2, dDiv(d(0x42480000UL, 0x00000000UL), d(0xC2480000UL, 0x0000000CUL)));
    _fp_set_fpscr(3UL << MODE);
    big("dSub", 3, dSub(d(0x7FEFFFFFUL, 0xFFFFFFFFUL), d(0xFFEFFFFFUL, 0xFFFFFFFFUL)));
    _fp_set_fpscr(2UL << MODE);
    ftoa("4", d(0xBDB01719UL, 0x482B6F7CUL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("5", d(0x383FFFFFUL, 0xFFFFFFFEUL));
    _fp_set_fpscr(1UL << MODE);
    little("_d_dtof", 6, _d_dtof(d(0x3FD44EF7UL, 0xE8E5B461UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 7, dMul(d(0xC1A9D63CUL, 0x94000000UL), d(0x4084C800UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("fFtod", 8, fFtod((FlpFloat)0xBC09049EUL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 9, dAdd(d(0x415FFFFFUL, 0xFFFFFFFDUL), d(0xC15FFFFFUL, 0xFFFFFFFDUL)));
    _fp_set_fpscr(0UL << MODE);
    base10("10", d(0xBF84227DUL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_cmpe", 11, _d_cmpe(d(0x329FFFFFUL, 0xFFFFFFFAUL), d(0x329FFFFFUL, 0xFFFFFFFAUL)));
    _fp_set_fpscr(2UL << MODE);
    big("dAdd", 12, dAdd(d(0xA7CFFFFFUL, 0xFFFFFFFEUL), d(0xA55FFFFFUL, 0xFFFFFFFEUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 13, dAdd(d(0x43675FA6UL, 0x91FDE85CUL), d(0xC3675FA6UL, 0x91FDE859UL)));
    _fp_set_fpscr(2UL << MODE);
    little("_d_dtof", 14, _d_dtof(d(0x42300000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("correctedSub", 15, correctedSub(d(0x29BDF229UL, 0x9CB471A5UL), d(0xA9BDF229UL, 0x9CB471A8UL), 30));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 16, atof("59845.4E282"));
    _fp_set_fpscr(2UL << MODE);
    ftoa("17", d(0xC2D31119UL, 0x1DB8B000UL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtoi", 18, (Int32)_d_dtoi(d(0x3AAC0000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    little("_d_dtof", 19, _d_dtof(d(0x3FF00000UL, 0x00000000UL)));
}

static void part1(void)
{
    _fp_set_fpscr(3UL << MODE);
    big("dMul", 20, dMul(d(0x000FFFFFUL, 0xFFFFFFFFUL), d(0x00FFFFFFUL, 0xFFFFFFFFUL)));
    _fp_set_fpscr(0UL << MODE);
    big("correctedSub", 21, correctedSub(d(0xBCFA6ECCUL, 0x35263B45UL), d(0xBF4A6ECCUL, 0x35263B45UL), 29));
    _fp_set_fpscr(0UL << MODE);
    base10("22", d(0x084FFFFFUL, 0xFFFFFFF8UL));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_dtou", 23, (Int32)_d_dtou(d(0x41A504CDUL, 0x2A000000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("24", d(0xC6304432UL, 0xD896CCCAUL));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 25, dMul(d(0xBCCAA4DAUL, 0x00000000UL), d(0x3CCAA4DAUL, 0x0000000DUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 26, dSub(d(0xBD334ECFUL, 0xE4CD6075UL), d(0xC0534ECFUL, 0xE4CD6075UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("27", d(0xB96C499FUL, 0x97DD2E43UL));
    _fp_set_fpscr(2UL << MODE);
    big("dSub", 28, dSub(d(0x401CB067UL, 0x063FA2B6UL), d(0x414CB067UL, 0x063FA2B6UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dSub", 29, dSub(d(0x3E4FFFFFUL, 0xFFFFFFFBUL), d(0xBE4FFFFFUL, 0xFFFFFFFBUL)));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 30, dMul(d(0xC06FFFFFUL, 0xFFFFFFF8UL), d(0x406FFFFFUL, 0xFFFFFFFBUL)));
    _fp_set_fpscr(0UL << MODE);
    big("correctedAdd", 31, correctedAdd(d(0xC1E80000UL, 0x00000000UL), d(0x41E80000UL, 0x00000000UL), 52));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_cmpe", 32, _d_cmpe(d(0x3EAC0000UL, 0x00000000UL), d(0x6DAFFFFFUL, 0xFFFFFFFBUL)));
    _fp_set_fpscr(1UL << MODE);
    little("_f_div", 33, _f_div((FlpFloat)0x39880000UL, (FlpFloat)0x426BC463UL));
    _fp_set_fpscr(0UL << MODE);
    base10("34", d(0xC37FFFFFUL, 0xFFFFFFF8UL));
    _fp_set_fpscr(0UL << MODE);
    base10("35", d(0x478B0D9FUL, 0x945334E6UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("36", d(0xC2DCA84EUL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtou", 37, (Int32)_d_dtou(d(0x41B8C4BAUL, 0x9B249249UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 38, dDiv(d(0x40100000UL, 0x00000000UL), d(0x42E00000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    base10("39", d(0x00000000UL, 0x00000000UL));
}

static void part2(void)
{
    _fp_set_fpscr(3UL << MODE);
    ftoa("40", d(0xBFCAB392UL, 0x9EBA8775UL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 41, dAdd(d(0x7FF00000UL, 0x00000000UL), d(0xFFF00000UL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    little("_f_add", 42, _f_add((FlpFloat)0x3F85CF46UL, (FlpFloat)0x3CB8A34CUL));
    _fp_set_fpscr(1UL << MODE);
    little("_f_sub", 43, _f_sub((FlpFloat)0xBFC7611BUL, (FlpFloat)0x3FC7611FUL));
    _fp_set_fpscr(2UL << MODE);
    little("_f_div", 44, _f_div((FlpFloat)0xC3F77099UL, (FlpFloat)0x43F7709DUL));
    _fp_set_fpscr(1UL << MODE);
    big("dSub", 45, dSub(d(0xC2660000UL, 0x00000000UL), d(0x3D134C8DUL, 0xB7D9365CUL)));
    _fp_set_fpscr(1UL << MODE);
    ftoa("46", d(0xC2223104UL, 0x7CC8000DUL));
    _fp_set_fpscr(1UL << MODE);
    little("_f_mul", 47, _f_mul((FlpFloat)0xC3200000UL, (FlpFloat)0x43200006UL));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 48, _d_dtof(d(0xB6328FA3UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtoi", 49, (Int32)_d_dtoi(d(0xC8500000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    little("_f_mul", 50, _f_mul((FlpFloat)0x45200000UL, (FlpFloat)0x40A80000UL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 51, atof("21203"));
    _fp_set_fpscr(1UL << MODE);
    big("dAdd", 52, dAdd(d(0x403A0000UL, 0x00000000UL), d(0xC03A0000UL, 0x00000008UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 53, dMul(d(0x3FF00000UL, 0x00000000UL), d(0xBFF00000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 54, _f_add((FlpFloat)0xC0EBB28CUL, (FlpFloat)0x40EBB289UL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 55, dAdd(d(0x3F200000UL, 0x00000000UL), d(0xBF200000UL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_dtoi", 56, (Int32)_d_dtoi(d(0xBF8519CDUL, 0x4C5EC38DUL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 57, _f_sub((FlpFloat)0xBC480000UL, (FlpFloat)0x3C480003UL));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 58, dMul(d(0xC1A2226FUL, 0x00000000UL), d(0x67FFA854UL, 0x1966A3BBUL)));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 59, _d_dtof(d(0xBC2D9C2BUL, 0x00000000UL)));
}

static void part3(void)
{
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 60, atof("-3086871.99605703"));
    _fp_set_fpscr(2UL << MODE);
    big("dDiv", 61, dDiv(d(0xE94E0000UL, 0x00000000UL), d(0xEA0E0000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_feq", 62, _d_feq(d(0x000A1456UL, 0x9A4F17B6UL), d(0x000A1456UL, 0x9A4F17B6UL)));
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 63, atof("06.5756e-4"));
    _fp_set_fpscr(2UL << MODE);
    big("dMul", 64, dMul(d(0xFF6429EAUL, 0x00000000UL), d(0xFF3429EAUL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("65", d(0x000FFFFFUL, 0xFFFFFFFFUL));
    _fp_set_fpscr(1UL << MODE);
    big("dAdd", 66, dAdd(d(0xBD6F3C15UL, 0x00000000UL), d(0x3D6F3C15UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    little("_f_utof", 67, _f_utof(0x64A11177UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 68, _f_sub((FlpFloat)0xC3000000UL, (FlpFloat)0xBDA324EFUL));
    _fp_set_fpscr(2UL << MODE);
    little("_f_div", 69, _f_div((FlpFloat)0xBBB80000UL, (FlpFloat)0x429EEECCUL));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 70, dSub(d(0x409B0AAEUL, 0x00000000UL), d(0xC084C547UL, 0xAE147AE1UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtou", 71, (Int32)_d_dtou(d(0xC821DBB2UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("72", d(0x42596A8CUL, 0xB54E0000UL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_fle", 73, _d_fle(d(0xAE5E0000UL, 0x00000000UL), d(0x2E5E0000UL, 0x00000001UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dAdd", 74, dAdd(d(0xBD1CDB64UL, 0x00000000UL), d(0xBCDCDB64UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 75, _d_dtof(d(0x4079475CUL, 0x28F5C28FUL)));
    _fp_set_fpscr(3UL << MODE);
    little("_f_itof", 76, _f_itof((Int32)0xBEB2CCA9UL));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 77, dMul(d(0x3CC24554UL, 0x00000000UL), d(0x3C324554UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 78, dSub(d(0x000FFFFFUL, 0xFFFFFFFFUL), d(0x800FFFFFUL, 0xFFFFFFFFUL)));
    _fp_set_fpscr(1UL << MODE);
    ftoa("79", d(0xC0866627UL, 0x2B020C53UL));
}

static void part4(void)
{
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 80, dMul(d(0xE8080000UL, 0x00000000UL), d(0xEAD80000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 81, _f_add((FlpFloat)0x3E501958UL, (FlpFloat)0x42387359UL));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 82, dDiv(d(0xC08A03B4UL, 0xA48AE5E0UL), d(0x408A03B4UL, 0xA48AE5E0UL)));
    _fp_set_fpscr(1UL << MODE);
    base10("83", d(0xBF520000UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    base10("84", d(0x49344368UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 85, dSub(d(0xF9476E4FUL, 0x00000000UL), d(0xC5BFB6EBUL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_div", 86, _f_div((FlpFloat)0x435CC081UL, (FlpFloat)0xC086303FUL));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_flt", 87, _d_flt(d(0x426FFFFFUL, 0xFFFFFFFDUL), d(0xC0FA0000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 88, atof("94291e-8"));
    _fp_set_fpscr(2UL << MODE);
    base10("89", d(0xBF81F912UL, 0x4777B032UL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 90, atof("00666299288.624E-91"));
    _fp_set_fpscr(2UL << MODE);
    ftoa("91", d(0x3EF00000UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_div", 92, _f_div((FlpFloat)0xC345C272UL, (FlpFloat)0x4345C271UL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 93, dAdd(d(0x40AC0F84UL, 0x00000000UL), d(0x3F2C0F84UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dSub", 94, dSub(d(0xFFF00000UL, 0x00000000UL), d(0x7FF00000UL, 0x00000009UL)));
    _fp_set_fpscr(1UL << MODE);
    base10("95", d(0x3DC5C175UL, 0x3B937128UL));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 96, dMul(d(0xFEDFFFFFUL, 0xFFFFFFFFUL), d(0xFE8FFFFFUL, 0xFFFFFFFFUL)));
    _fp_set_fpscr(0UL << MODE);
    big("correctedAdd", 97, correctedAdd(d(0x46BFFFFFUL, 0xFFFFFFFFUL), d(0x499FFFFFUL, 0xFFFFFFFFUL), 52));
    _fp_set_fpscr(0UL << MODE);
    big("dUtod", 98, dUtod(0xE6F7261BUL));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 99, _d_dtof(d(0xBE1FFFFFUL, 0xFFFFFFFBUL)));
}

static void part5(void)
{
    _fp_set_fpscr(3UL << MODE);
    big("dAdd", 100, dAdd(d(0xC2BE0000UL, 0x00000000UL), d(0x42BE0000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dMul", 101, dMul(d(0x3F780000UL, 0x00000000UL), d(0xBF780000UL, 0x00000001UL)));
    _fp_set_fpscr(2UL << MODE);
    big("correctedSub", 102, correctedSub(d(0xDE7C9930UL, 0x00000000UL), d(0x5E7C9930UL, 0x00000000UL), 52));
    _fp_set_fpscr(2UL << MODE);
    big("dSub", 103, dSub(d(0xB8A5D2B5UL, 0xD06AE587UL), d(0xB885D2B5UL, 0xD06AE587UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dSub", 104, dSub(d(0xFFF00000UL, 0x00000000UL), d(0x7FF00000UL, 0x00000001UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_fne", 105, _d_fne(d(0xDC6C0000UL, 0x00000000UL), d(0xDC6C0000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_div", 106, _f_div((FlpFloat)0x47322C67UL, (FlpFloat)0x43480000UL));
    _fp_set_fpscr(3UL << MODE);
    big("dAdd", 107, dAdd(d(0x000B529EUL, 0xD3CAEAFBUL), d(0x001B529EUL, 0xD3CAEAFBUL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 108, atof("+8444090775.3752660"));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 109, dAdd(d(0x423BDF6CUL, 0x8A85FEFFUL), d(0x413BDF6CUL, 0x8A85FEFFUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 110, dMul(d(0xBD2D22CDUL, 0x00000000UL), d(0xBCFD22CDUL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dDiv", 111, dDiv(d(0x423A0000UL, 0x00000000UL), d(0x41CA0000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 112, atof("6639.5047e13"));
    _fp_set_fpscr(0UL << MODE);
    ftoa("113", d(0xC4B05C70UL, 0x73C7D4FAUL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 114, dAdd(d(0xCC720000UL, 0x00000000UL), d(0x4C720000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 115, dMul(d(0x363B73FAUL, 0xBB52AF4FUL), d(0xB63B73FAUL, 0xBB52AF4FUL)));
    _fp_set_fpscr(1UL << MODE);
    big("dSub", 116, dSub(d(0xC7940000UL, 0x00000000UL), d(0x47940000UL, 0x00000002UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dSub", 117, dSub(d(0x40AFFFFFUL, 0xFFFFFFFDUL), d(0xC0AFFFFFUL, 0xFFFFFFFDUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 118, dSub(d(0x3DE2D310UL, 0x3992967BUL), d(0x4032D310UL, 0x3992967BUL)));
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 119, atof("+3210.11344863043E-315"));
}

static void part6(void)
{
    _fp_set_fpscr(0UL << MODE);
    base10("120", d(0xB69C0000UL, 0x00000000UL));
    _fp_set_fpscr(3UL << MODE);
    ftoa("121", d(0x3D8CA1C2UL, 0xFA163D24UL));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 122, dMul(d(0xBD740000UL, 0x00000000UL), d(0xBB540000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("123", d(0xB6E8CCA9UL, 0x276DCEE0UL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_fle", 124, _d_fle(d(0xBEE1ED38UL, 0xA7790C95UL), d(0xBEE1ED38UL, 0xA7790C95UL)));
    _fp_set_fpscr(1UL << MODE);
    little("_f_div", 125, _f_div((FlpFloat)0x3B700000UL, (FlpFloat)0xBB700000UL));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 126, _d_dtof(d(0x4004CCCCUL, 0xCCCCCCCDUL)));
    _fp_set_fpscr(3UL << MODE);
    big("dSub", 127, dSub(d(0x42529E14UL, 0x00000000UL), d(0x3F829E14UL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    little("_f_add", 128, _f_add((FlpFloat)0xBDA80000UL, (FlpFloat)0x3DA80004UL));
    _fp_set_fpscr(1UL << MODE);
    ftoa("129", d(0xC15494BDUL, 0x9666665CUL));
    _fp_set_fpscr(3UL << MODE);
    big("dMul", 130, dMul(d(0xBD7FFFFFUL, 0xFFFFFFFCUL), d(0x3D7FFFFFUL, 0xFFFFFFF8UL)));
    _fp_set_fpscr(1UL << MODE);
    little("_d_dtof", 131, _d_dtof(d(0xC1B79900UL, 0x25000000UL)));
    _fp_set_fpscr(1UL << MODE);
    ftoa("132", d(0x3F52669AUL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    base10("133", d(0x317FFFFFUL, 0xFFFFFFFAUL));
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 134, atof("-977.907"));
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 135, _f_mul((FlpFloat)0x7F800000UL, (FlpFloat)0xFF800003UL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_fgt", 136, _d_fgt(d(0xC0E34EC3UL, 0x00000000UL), d(0x40E34EC3UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 137, atof("+87530111.76E+18"));
    _fp_set_fpscr(1UL << MODE);
    little("_f_mul", 138, _f_mul((FlpFloat)0x42084F8BUL, (FlpFloat)0xC2084F8EUL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 139, atof("21160725.6067"));
}

static void part7(void)
{
    _fp_set_fpscr(2UL << MODE);
    ftoa("140", d(0x7FF80000UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("141", d(0x3A74F871UL, 0xF17211F0UL));
    _fp_set_fpscr(2UL << MODE);
    ftoa("142", d(0x3970E6D6UL, 0x022951C1UL));
    _fp_set_fpscr(1UL << MODE);
    ftoa("143", d(0xBCEB8870UL, 0x16A8DBCFUL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("144", d(0x39A63B6BUL, 0xEE77F2C4UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 145, _f_sub((FlpFloat)0x7F7FFFFFUL, (FlpFloat)0x7F7FFFFFUL));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 146, dDiv(d(0xBC8D1D6EUL, 0x44583B62UL), d(0x3C8D1D6EUL, 0x44583B62UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 147, dDiv(d(0x401ACCCCUL, 0xCCCCCCCDUL), d(0x3DCACCCCUL, 0xCCCCCCCDUL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("148", d(0x3F5EBDEBUL, 0xF4B5680FUL));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 149, dMul(d(0x85BC9253UL, 0x00000000UL), d(0x05BC9253UL, 0x0000000BUL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("150", d(0x3D20DE2EUL, 0x5305F4B5UL));
    _fp_set_fpscr(1UL << MODE);
    big("correctedSub", 151, correctedSub(d(0x3DEFFFFFUL, 0xFFFFFFF8UL), d(0x908FFFFFUL, 0xFFFFFFF8UL), 16));
    _fp_set_fpscr(1UL << MODE);
    ftoa("152", d(0x3B706E19UL, 0x8EF27123UL));
    _fp_set_fpscr(3UL << MODE);
    whole("_f_ftou", 153, (Int32)_f_ftou((FlpFloat)0x40A80000UL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 154, atof("715.8421"));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 155, atof("91740.80961159997E+18"));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 156, dSub(d(0xBD89DFCBUL, 0x0E383EEAUL), d(0xC019DFCBUL, 0x0E383EEAUL)));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_dtoi", 157, (Int32)_d_dtoi(d(0x3E0FFFFFUL, 0xFFFFFFFDUL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_f_ftou", 158, (Int32)_f_ftou((FlpFloat)0x68380000UL));
    _fp_set_fpscr(3UL << MODE);
    little("_f_mul", 159, _f_mul((FlpFloat)0x41B0B5D5UL, (FlpFloat)0x3B180000UL));
}

static void part8(void)
{
    _fp_set_fpscr(0UL << MODE);
    little("_f_utof", 160, _f_utof(0x8DBB9EC9UL));
    _fp_set_fpscr(3UL << MODE);
    big("correctedAdd", 161, correctedAdd(d(0x80000000UL, 0x00000000UL), d(0x82D00000UL, 0x00000000UL), 52));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 162, dDiv(d(0x62AC0000UL, 0x00000000UL), d(0xE2AC0000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    base10("163", d(0xC8E3C4FBUL, 0x8927DBF2UL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 164, dAdd(d(0x4082C933UL, 0x33333333UL), d(0xC082C933UL, 0x33333333UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dSub", 165, dSub(d(0xBF060000UL, 0x00000000UL), d(0xC2660000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("166", d(0x45F08E59UL, 0x24D76E50UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 167, _f_mul((FlpFloat)0xDA980000UL, (FlpFloat)0x5A980004UL));
    _fp_set_fpscr(2UL << MODE);
    big("dDiv", 168, dDiv(d(0x697FFFFFUL, 0xFFFFFFFAUL), d(0xE97FFFFFUL, 0xFFFFFFFDUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 169, dMul(d(0xBC480000UL, 0x00000000UL), d(0xBAE80000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    ftoa("170", d(0x03CFFFFFUL, 0xFFFFFFF9UL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 171, dAdd(d(0x40080000UL, 0x00000000UL), d(0xC0080000UL, 0x0000000DUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 172, dDiv(d(0x821231A8UL, 0xDF0B6BCCUL), d(0x802231A8UL, 0xDF0B6BCCUL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtoi", 173, (Int32)_d_dtoi(d(0xBF0FFFFFUL, 0xFFFFFFF9UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 174, dAdd(d(0xBEBFFFFFUL, 0xFFFFFFFAUL), d(0x3EBFFFFFUL, 0xFFFFFFFAUL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtoi", 175, (Int32)_d_dtoi(d(0xC1D90966UL, 0xC9600000UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_cmpe", 176, _d_cmpe(d(0x77630D2BUL, 0x00000000UL), d(0xF7630D2BUL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 177, dAdd(d(0x00000000UL, 0x00000000UL), d(0x80000000UL, 0x0000000CUL)));
    _fp_set_fpscr(3UL << MODE);
    little("_d_dtof", 178, _d_dtof(d(0x7FF00000UL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    base10("179", d(0xC36ED99FUL, 0x8B5D61ADUL));
}

static void part9(void)
{
    _fp_set_fpscr(3UL << MODE);
    little("_f_itof", 180, _f_itof((Int32)0x74647E94UL));
    _fp_set_fpscr(3UL << MODE);
    ftoa("181", d(0x3F1684A6UL, 0x55B960F4UL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 182, dAdd(d(0xBFDFFFFFUL, 0xFFFFFFF9UL), d(0x4819001BUL, 0x7D1FCD46UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dDiv", 183, dDiv(d(0x3EA80000UL, 0x00000000UL), d(0x3E1F7A92UL, 0xD90070CBUL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_div", 184, _f_div((FlpFloat)0x3FE87E81UL, (FlpFloat)0xBFE87E80UL));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 185, dDiv(d(0x7FEFFFFFUL, 0xFFFFFFFFUL), d(0xBFBFFFFFUL, 0xFFFFFFFFUL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 186, atof("+35888."));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 187, _f_add((FlpFloat)0x7F7FFFFFUL, (FlpFloat)0xFF7FFFFFUL));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 188, dDiv(d(0x3C0BAC36UL, 0x8C98C3A2UL), d(0x38FBAC36UL, 0x8C98C3A2UL)));
    _fp_set_fpscr(3UL << MODE);
    little("_f_sub", 189, _f_sub((FlpFloat)0xC497E3A8UL, (FlpFloat)0x3CE00000UL));
    _fp_set_fpscr(3UL << MODE);
    big("dSub", 190, dSub(d(0xC003BAF6UL, 0x00000000UL), d(0x4003BAF6UL, 0x00000004UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 191, dAdd(d(0x00000000UL, 0x00000001UL), d(0x80000000UL, 0x00000001UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("192", d(0x3CC413C3UL, 0x7814EF3CUL));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 193, dDiv(d(0xBDBA0000UL, 0x00000000UL), d(0xBEBA0000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    base10("194", d(0x408C4666UL, 0x66666666UL));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 195, dDiv(d(0xC08E6D99UL, 0x9999999AUL), d(0x4ACAEFF4UL, 0xD020A21CUL)));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 196, dDiv(d(0x818FFFFFUL, 0xFFFFFFFBUL), d(0x801FFFFFUL, 0xFFFFFFFBUL)));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 197, dDiv(d(0xC39FFFFFUL, 0xFFFFFFFAUL), d(0x439FFFFFUL, 0xFFFFFFF6UL)));
    _fp_set_fpscr(1UL << MODE);
    ftoa("198", d(0xC0233E21UL, 0xA402A40FUL));
    _fp_set_fpscr(3UL << MODE);
    big("dAdd", 199, dAdd(d(0x3D740000UL, 0x00000000UL), d(0x3A140000UL, 0x00000000UL)));
}

static void part10(void)
{
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 200, dSub(d(0xC1C41DC4UL, 0xFD000000UL), d(0x41C41DC4UL, 0xFD000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 201, dMul(d(0x5D300000UL, 0x00000000UL), d(0xDD300000UL, 0x0000000DUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 202, dDiv(d(0x000CB477UL, 0xF99D92CFUL), d(0x800CB477UL, 0xF99D92CDUL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("203", d(0x0008331BUL, 0xD3A4BE06UL));
    _fp_set_fpscr(3UL << MODE);
    whole("_d_dtoi", 204, (Int32)_d_dtoi(d(0x41FB59B2UL, 0x1EF00000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dSub", 205, dSub(d(0xBD1C0000UL, 0x00000000UL), d(0x3D1C0000UL, 0x00000008UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 206, dDiv(d(0xC1DFFFFFUL, 0xFFFFFFFEUL), d(0xC1CFFFFFUL, 0xFFFFFFFEUL)));
    _fp_set_fpscr(1UL << MODE);
    little("_f_add", 207, _f_add((FlpFloat)0xC2300000UL, (FlpFloat)0x7FC00000UL));
    _fp_set_fpscr(0UL << MODE);
    base10("208", d(0xBFE2E812UL, 0x7B2CC700UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 209, _f_sub((FlpFloat)0xE6A1396DUL, (FlpFloat)0x66A13968UL));
    _fp_set_fpscr(2UL << MODE);
    big("dMul", 210, dMul(d(0x00000000UL, 0x00000001UL), d(0xC0EE0000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dMul", 211, dMul(d(0x3FF00000UL, 0x00000000UL), d(0x42A00000UL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dSub", 212, dSub(d(0xCC20DC46UL, 0x00000000UL), d(0xBF9012B3UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    base10("213", d(0xC0E91ECFUL, 0xCED91687UL));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_feq", 214, _d_feq(d(0x3FF555D7UL, 0x00000000UL), d(0xBFF555D7UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    ftoa("215", d(0x418D5145UL, 0xE05108ECUL));
    _fp_set_fpscr(3UL << MODE);
    ftoa("216", d(0x4466193FUL, 0xC27FBE33UL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 217, dAdd(d(0x05063EFEUL, 0x7F499766UL), d(0x05063EFEUL, 0x7F499766UL)));
    _fp_set_fpscr(1UL << MODE);
    ftoa("218", d(0x3FF00000UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 219, _f_mul((FlpFloat)0x27900000UL, (FlpFloat)0xA7900000UL));
}

static void part11(void)
{
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 220, _f_sub((FlpFloat)0x57C38C7BUL, (FlpFloat)0xD7C38C7EUL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 221, _f_add((FlpFloat)0xC3580000UL, (FlpFloat)0xA3E2EB08UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 222, _f_mul((FlpFloat)0x51E24D15UL, (FlpFloat)0xC0E00000UL));
    _fp_set_fpscr(1UL << MODE);
    little("_f_div", 223, _f_div((FlpFloat)0x42C80000UL, (FlpFloat)0xC4C80000UL));
    _fp_set_fpscr(3UL << MODE);
    ftoa("224", d(0x3F263E76UL, 0xFB627611UL));
    _fp_set_fpscr(3UL << MODE);
    ftoa("225", d(0xC03FFFFFUL, 0xFFFFFFFEUL));
    _fp_set_fpscr(2UL << MODE);
    big("dSub", 226, dSub(d(0x3CB96E4BUL, 0x00000000UL), d(0xBCB96E4BUL, 0x0000000EUL)));
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 227, atof("419515842.6898328"));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 228, atof("972795.3878493e-0"));
    _fp_set_fpscr(3UL << MODE);
    little("_f_add", 229, _f_add((FlpFloat)0x459F3B2DUL, (FlpFloat)0xC59F3B2FUL));
    _fp_set_fpscr(0UL << MODE);
    whole("_f_ftoi", 230, (Int32)_f_ftoi((FlpFloat)0xBF96D85FUL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_flt", 231, _d_flt(d(0x092C0000UL, 0x00000000UL), d(0x892C0000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("correctedAdd", 232, correctedAdd(d(0xBD8E0000UL, 0x00000000UL), d(0xBDEE0000UL, 0x00000000UL), 30));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 233, dDiv(d(0x61350BD0UL, 0x00000000UL), d(0xE1350BD0UL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dDiv", 234, dDiv(d(0x65520000UL, 0x00000000UL), d(0xE5520000UL, 0x0000000EUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 235, dMul(d(0x7FF80000UL, 0x00000000UL), d(0xFFF80000UL, 0x00000009UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 236, dMul(d(0x391C24D0UL, 0x00000000UL), d(0xB91C24D0UL, 0x0000000BUL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_div", 237, _f_div((FlpFloat)0xBCD1FB17UL, (FlpFloat)0x3CD1FB15UL));
    _fp_set_fpscr(2UL << MODE);
    base10("238", d(0x42391AB0UL, 0xECE80042UL));
    _fp_set_fpscr(3UL << MODE);
    little("_f_mul", 239, _f_mul((FlpFloat)0xF0A00000UL, (FlpFloat)0x70A00005UL));
}

static void part12(void)
{
    _fp_set_fpscr(3UL << MODE);
    big("dSub", 240, dSub(d(0x00000000UL, 0x00000001UL), d(0x3E879A5FUL, 0xE2743F85UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 241, dSub(d(0x3FF19999UL, 0x9999999AUL), d(0xBFF19999UL, 0x9999999AUL)));
    _fp_set_fpscr(2UL << MODE);
    base10("242", d(0xBB7DAED5UL, 0x150D1911UL));
    _fp_set_fpscr(1UL << MODE);
    little("_f_sub", 243, _f_sub((FlpFloat)0x3C880000UL, (FlpFloat)0x3F280000UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("244", d(0xC085788FUL, 0x5C28F5C3UL));
    _fp_set_fpscr(1UL << MODE);
    big("dDiv", 245, dDiv(d(0xA21FFFFFUL, 0xFFFFFFFEUL), d(0x221FFFFFUL, 0xFFFFFFF0UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 246, dDiv(d(0xC02FFFFFUL, 0xFFFFFFFDUL), d(0x402FFFFFUL, 0xFFFFFFFDUL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_fle", 247, _d_fle(d(0xBF9A0000UL, 0x00000000UL), d(0xBF9A0000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dSub", 248, dSub(d(0xBE1FFFFFUL, 0xFFFFFFFAUL), d(0xC2700339UL, 0x3C1728CAUL)));
    _fp_set_fpscr(2UL << MODE);
    big("dMul", 249, dMul(d(0x1243AC6EUL, 0x00000000UL), d(0x1213AC6EUL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 250, dDiv(d(0x6D5A0000UL, 0x00000000UL), d(0x6F4A0000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    base10("251", d(0xC078D000UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 252, _f_sub((FlpFloat)0x37F80000UL, (FlpFloat)0xB7F80003UL));
    _fp_set_fpscr(1UL << MODE);
    big("correctedAdd", 253, correctedAdd(d(0xA58E0000UL, 0x00000000UL), d(0x258E0000UL, 0x00000000UL), 14));
    _fp_set_fpscr(3UL << MODE);
    little("_f_div", 254, _f_div((FlpFloat)0xBC180000UL, (FlpFloat)0x3C180007UL));
    _fp_set_fpscr(2UL << MODE);
    ftoa("255", d(0xBAF21E8DUL, 0xBDC2243EUL));
    _fp_set_fpscr(1UL << MODE);
    ftoa("256", d(0x3D6B5459UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 257, _f_mul((FlpFloat)0x55380000UL, (FlpFloat)0xD5380002UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("258", d(0x3C796D0FUL, 0x337D49DEUL));
    _fp_set_fpscr(2UL << MODE);
    ftoa("259", d(0x44467ABBUL, 0x578FA5B0UL));
}

static void part13(void)
{
    _fp_set_fpscr(2UL << MODE);
    little("_d_dtof", 260, _d_dtof(d(0xC2DC0000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    ftoa("261", d(0x45479DE2UL, 0xB2FAF740UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("262", d(0xC3200000UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 263, dDiv(d(0xBEAA3B21UL, 0x00000000UL), d(0x3EAA3B21UL, 0x0000000EUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 264, dDiv(d(0x40146666UL, 0x66666666UL), d(0x41783465UL, 0x70000000UL)));
    _fp_set_fpscr(2UL << MODE);
    little("_f_sub", 265, _f_sub((FlpFloat)0xC6939827UL, (FlpFloat)0xB2ED94E3UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 266, _f_sub((FlpFloat)0xC4300000UL, (FlpFloat)0xBC100000UL));
    _fp_set_fpscr(1UL << MODE);
    big("dSub", 267, dSub(d(0xC08D4EF5UL, 0xC28F5C29UL), d(0xC35D4EF5UL, 0xC28F5C29UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 268, dAdd(d(0x24F00000UL, 0x00000000UL), d(0xA4F00000UL, 0x00000004UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 269, _f_sub((FlpFloat)0x3DCEF777UL, (FlpFloat)0xBDCEF773UL));
    _fp_set_fpscr(2UL << MODE);
    big("dMul", 270, dMul(d(0xA68D366FUL, 0x00000000UL), d(0xA42D366FUL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dAdd", 271, dAdd(d(0xC05FFFFFUL, 0xFFFFFFFCUL), d(0x405FFFFFUL, 0xFFFFFFFCUL)));
    _fp_set_fpscr(1UL << MODE);
    big("correctedAdd", 272, correctedAdd(d(0x70378272UL, 0x00000000UL), d(0x40588CC7UL, 0x00000000UL), 52));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 273, _f_sub((FlpFloat)0x7FC00000UL, (FlpFloat)0xFFC00006UL));
    _fp_set_fpscr(3UL << MODE);
    big("dMul", 274, dMul(d(0x6F5FFFFFUL, 0xFFFFFFF8UL), d(0x726FFFFFUL, 0xFFFFFFF8UL)));
    _fp_set_fpscr(2UL << MODE);
    ftoa("275", d(0xBD3BF971UL, 0x2E1E541FUL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("276", d(0xC8460802UL, 0x8503480DUL));
    _fp_set_fpscr(0UL << MODE);
    base10("277", d(0xC8A17237UL, 0x5328F4B3UL));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_fne", 278, _d_fne(d(0xB36311DAUL, 0x41AA8EA0UL), d(0x336311DAUL, 0x41AA8EA6UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dDiv", 279, dDiv(d(0x211F6310UL, 0x00000000UL), d(0x12982A02UL, 0x4E27E6BFUL)));
}

static void part14(void)
{
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 280, dAdd(d(0x7FF80000UL, 0x00000000UL), d(0x40160000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dUtod", 281, dUtod(0x50E360BBUL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_utof", 282, _f_utof(0x4F61D6C2UL));
    _fp_set_fpscr(1UL << MODE);
    ftoa("283", d(0xBB5C0BC0UL, 0x8C792AACUL));
    _fp_set_fpscr(0UL << MODE);
    base10("284", d(0x400A6666UL, 0x66666666UL));
    _fp_set_fpscr(0UL << MODE);
    big("correctedAdd", 285, correctedAdd(d(0x40000000UL, 0x00000000UL), d(0xC0000000UL, 0x0000000DUL), 13));
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 286, _f_mul((FlpFloat)0x40300000UL, (FlpFloat)0xBC800000UL));
    _fp_set_fpscr(1UL << MODE);
    little("_f_sub", 287, _f_sub((FlpFloat)0x007FFFFFUL, (FlpFloat)0xB750888FUL));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 288, dDiv(d(0xBEFC4FBAUL, 0x00000000UL), d(0x3EFC4FBAUL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 289, atof("168752E-14"));
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 290, atof("+26.83208911151"));
    _fp_set_fpscr(0UL << MODE);
    ftoa("291", d(0x80000000UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 292, _f_sub((FlpFloat)0x007FFFFFUL, (FlpFloat)0xC0080000UL));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_flt", 293, _d_flt(d(0xC06624CCUL, 0xCCCCCCCDUL), d(0xC06624CCUL, 0xCCCCCCCDUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 294, dDiv(d(0xC0EB9FF5UL, 0x3CA8A172UL), d(0x40EB9FF5UL, 0x3CA8A175UL)));
    _fp_set_fpscr(2UL << MODE);
    big("correctedSub", 295, correctedSub(d(0x000FFFFFUL, 0xFFFFFFFFUL), d(0x800FFFFFUL, 0xFFFFFFF4UL), 52));
    _fp_set_fpscr(2UL << MODE);
    big("dDiv", 296, dDiv(d(0x3D0DB91AUL, 0x00000000UL), d(0x3A9DB91AUL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_dtou", 297, (Int32)_d_dtou(d(0x41C8F481UL, 0x85800000UL)));
    _fp_set_fpscr(0UL << MODE);
    base10("298", d(0xBC5A455AUL, 0x92984986UL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 299, atof("-78879430472.41e-300"));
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
