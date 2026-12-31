/*
 * 300 calls of the floating-point managers, their numbers made in a
 * pseudo-random order, seed 4, each in a rounding mode: the four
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
    little("_f_div", 0, _f_div((FlpFloat)0x8E500000UL, (FlpFloat)0x0E500000UL));
    _fp_set_fpscr(3UL << MODE);
    little("_f_div", 1, _f_div((FlpFloat)0x47480000UL, (FlpFloat)0xC7480005UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("2", d(0x419FFFFFUL, 0xFFFFFFFEUL));
    _fp_set_fpscr(3UL << MODE);
    big("dMul", 3, dMul(d(0xC3A00000UL, 0x00000000UL), d(0x43A00000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("4", d(0xBCC1CA94UL, 0x8821DEAFUL));
    _fp_set_fpscr(2UL << MODE);
    big("dSub", 5, dSub(d(0xC0846800UL, 0x00000000UL), d(0xBF9353A0UL, 0xEAA1B295UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 6, dDiv(d(0x45F95298UL, 0x7D9C649AUL), d(0x48B95298UL, 0x7D9C649AUL)));
    _fp_set_fpscr(1UL << MODE);
    little("_f_sub", 7, _f_sub((FlpFloat)0x203FD175UL, (FlpFloat)0x7FC00000UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 8, _f_sub((FlpFloat)0x41180000UL, (FlpFloat)0xC1180000UL));
    _fp_set_fpscr(1UL << MODE);
    big("dDiv", 9, dDiv(d(0xC1BFFFFFUL, 0xFFFFFFFAUL), d(0x42920000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_div", 10, _f_div((FlpFloat)0xBB0A3347UL, (FlpFloat)0x3B0A3341UL));
    _fp_set_fpscr(0UL << MODE);
    big("correctedSub", 11, correctedSub(d(0x80000000UL, 0x00000000UL), d(0x80A00000UL, 0x00000000UL), 27));
    _fp_set_fpscr(1UL << MODE);
    little("_f_sub", 12, _f_sub((FlpFloat)0x3E7CA42FUL, (FlpFloat)0x3CB80000UL));
    _fp_set_fpscr(1UL << MODE);
    ftoa("13", d(0xBE02E2F9UL, 0xC4447B04UL));
    _fp_set_fpscr(3UL << MODE);
    base10("14", d(0x3E3E0000UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 15, dAdd(d(0xC1653A0CUL, 0x5F346B34UL), d(0x41653A0CUL, 0x5F346B34UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dSub", 16, dSub(d(0xBDAFCAE7UL, 0x958C1623UL), d(0x3DAFCAE7UL, 0x958C1623UL)));
    _fp_set_fpscr(0UL << MODE);
    big("correctedSub", 17, correctedSub(d(0xC12FFFFFUL, 0xFFFFFFF9UL), d(0x412FFFFFUL, 0xFFFFFFF7UL), 30));
    _fp_set_fpscr(2UL << MODE);
    ftoa("18", d(0xC3C810B0UL, 0xE9DBD9F9UL));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 19, dMul(d(0xC04E0000UL, 0x00000000UL), d(0xBD8E0000UL, 0x00000000UL)));
}

static void part1(void)
{
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 20, _f_sub((FlpFloat)0xBF480000UL, (FlpFloat)0xFF800000UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("21", d(0x46873B0AUL, 0x9514B169UL));
    _fp_set_fpscr(1UL << MODE);
    little("_f_add", 22, _f_add((FlpFloat)0x00000000UL, (FlpFloat)0x946C9E8FUL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtoi", 23, (Int32)_d_dtoi(d(0x41C43EC9UL, 0x21B6DB6EUL)));
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 24, atof("09587512078.303159241"));
    _fp_set_fpscr(1UL << MODE);
    big("dAdd", 25, dAdd(d(0xEC19F94AUL, 0x39E3854CUL), d(0x6C19F94AUL, 0x39E3854CUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 26, dDiv(d(0xBF1A0000UL, 0x00000000UL), d(0x000FFFFFUL, 0xFFFFFFFFUL)));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_cmp", 27, _d_cmp(d(0x40AFFFFFUL, 0xFFFFFFFAUL), d(0xC0AFFFFFUL, 0xFFFFFFF9UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_div", 28, _f_div((FlpFloat)0x3E24C13AUL, (FlpFloat)0x0B980000UL));
    _fp_set_fpscr(3UL << MODE);
    ftoa("29", d(0xC81DBDDAUL, 0x4C4A9BD0UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 30, _f_mul((FlpFloat)0x3D784882UL, (FlpFloat)0xBD784881UL));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 31, atof("-4359"));
    _fp_set_fpscr(0UL << MODE);
    ftoa("32", d(0xC7706453UL, 0x3952ABB1UL));
    _fp_set_fpscr(2UL << MODE);
    ftoa("33", d(0x000FFFFFUL, 0xFFFFFFFFUL));
    _fp_set_fpscr(1UL << MODE);
    big("dDiv", 34, dDiv(d(0xC2D3DB55UL, 0x9D752EA0UL), d(0x42D3DB55UL, 0x9D752EA0UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 35, _f_add((FlpFloat)0x43400000UL, (FlpFloat)0xC3400003UL));
    _fp_set_fpscr(0UL << MODE);
    big("dItod", 36, dItod((Int32)0xB58D687EUL));
    _fp_set_fpscr(2UL << MODE);
    ftoa("37", d(0xBCCFFFFFUL, 0xFFFFFFF9UL));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_cmpe", 38, _d_cmpe(d(0x7FEFFFFFUL, 0xFFFFFFFFUL), d(0x7FEFFFFFUL, 0xFFFFFFFFUL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtou", 39, (Int32)_d_dtou(d(0x41B2C907UL, 0x946DB6DBUL)));
}

static void part2(void)
{
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 40, _d_dtof(d(0x3E79F8A6UL, 0xA422C0C1UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 41, _d_dtof(d(0xC815CCCCUL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 42, dSub(d(0xBD74CD6FUL, 0x00000000UL), d(0xBE5DC420UL, 0x5E541093UL)));
    _fp_set_fpscr(1UL << MODE);
    little("_f_add", 43, _f_add((FlpFloat)0xC7F80000UL, (FlpFloat)0xBE0B65D2UL));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 44, dSub(d(0x000FFFFFUL, 0xFFFFFFFFUL), d(0x800FFFFFUL, 0xFFFFFFFFUL)));
    _fp_set_fpscr(3UL << MODE);
    ftoa("45", d(0x45327F52UL, 0xD815E08EUL));
    _fp_set_fpscr(2UL << MODE);
    ftoa("46", d(0xBC658C37UL, 0x61596D4DUL));
    _fp_set_fpscr(3UL << MODE);
    big("dAdd", 47, dAdd(d(0xC1120000UL, 0x00000000UL), d(0x3FF99999UL, 0x9999999AUL)));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 48, atof("-979276759."));
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 49, atof("+94200352557.0107e25"));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 50, dDiv(d(0x3D9DA882UL, 0x00000000UL), d(0xBD9DA882UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("51", d(0xC0CA0000UL, 0x00000000UL));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 52, dDiv(d(0x407F5000UL, 0x00000000UL), d(0xC07F5000UL, 0x0000000BUL)));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 53, atof("788.5963449E+170"));
    _fp_set_fpscr(0UL << MODE);
    ftoa("54", d(0x40867446UL, 0x08F137BDUL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 55, _f_sub((FlpFloat)0xBC700000UL, (FlpFloat)0x98F93FE3UL));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_dtou", 56, (Int32)_d_dtou(d(0x41A05B6FUL, 0x0E000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("correctedSub", 57, correctedSub(d(0xBE4FFFFFUL, 0xFFFFFFFDUL), d(0xC089C800UL, 0x00000000UL), 48));
    _fp_set_fpscr(0UL << MODE);
    base10("58", d(0xC192DD4EUL, 0x00000000UL));
    _fp_set_fpscr(3UL << MODE);
    ftoa("59", d(0xC1FF5194UL, 0x7D000000UL));
}

static void part3(void)
{
    _fp_set_fpscr(1UL << MODE);
    base10("60", d(0xBC9112D3UL, 0x35959915UL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 61, atof("249"));
    _fp_set_fpscr(1UL << MODE);
    big("dAdd", 62, dAdd(d(0x407D4385UL, 0x1EB851ECUL), d(0xC07D4385UL, 0x1EB851E3UL)));
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 63, atof("+87154.72054446509"));
    _fp_set_fpscr(3UL << MODE);
    little("_f_mul", 64, _f_mul((FlpFloat)0x40395104UL, (FlpFloat)0x3CF00140UL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtou", 65, (Int32)_d_dtou(d(0x41B0E127UL, 0xC5B6DB6EUL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 66, _f_add((FlpFloat)0xA4E80000UL, (FlpFloat)0x24E80000UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("67", d(0x7FF00000UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtou", 68, (Int32)_d_dtou(d(0x401F3333UL, 0x33333333UL)));
    _fp_set_fpscr(3UL << MODE);
    little("_f_add", 69, _f_add((FlpFloat)0xBD180000UL, (FlpFloat)0x3D180001UL));
    _fp_set_fpscr(3UL << MODE);
    ftoa("70", d(0x4234522AUL, 0xB8FC0000UL));
    _fp_set_fpscr(1UL << MODE);
    little("_f_add", 71, _f_add((FlpFloat)0xBC400000UL, (FlpFloat)0x3C400005UL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 72, atof("392694957E215"));
    _fp_set_fpscr(3UL << MODE);
    big("dAdd", 73, dAdd(d(0x420FFFFFUL, 0xFFFFFFFBUL), d(0xC20FFFFFUL, 0xFFFFFFF6UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dSub", 74, dSub(d(0x40897800UL, 0x00000000UL), d(0xC0897800UL, 0x0000000FUL)));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_dtou", 75, (Int32)_d_dtou(d(0xC1E24425UL, 0x00400000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("76", d(0xBE356AF4UL, 0xD3539019UL));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_dtou", 77, (Int32)_d_dtou(d(0x43120000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    little("_f_mul", 78, _f_mul((FlpFloat)0x1DB68D70UL, (FlpFloat)0x3CE5C55FUL));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 79, _d_dtof(d(0x3CB00000UL, 0x00000000UL)));
}

static void part4(void)
{
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 80, dAdd(d(0x7FF00000UL, 0x00000000UL), d(0x7D700000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dMul", 81, dMul(d(0x3F5B9165UL, 0x00000000UL), d(0xBF5B9165UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_flt", 82, _d_flt(d(0xE9FA286AUL, 0x00000000UL), d(0xE9FA286AUL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 83, dMul(d(0x3FFB3333UL, 0x33333333UL), d(0xBFFB3333UL, 0x33333337UL)));
    _fp_set_fpscr(3UL << MODE);
    whole("_d_dtou", 84, (Int32)_d_dtou(d(0xC1DCFD74UL, 0xDF400000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("correctedAdd", 85, correctedAdd(d(0xBD0A6690UL, 0xD21C4DA5UL), d(0x54AFFFFFUL, 0xFFFFFFFDUL), 30));
    _fp_set_fpscr(3UL << MODE);
    little("_d_dtof", 86, _d_dtof(d(0x407333D7UL, 0x0A3D70A4UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 87, _f_add((FlpFloat)0xBDF582BCUL, (FlpFloat)0x3DF582BBUL));
    _fp_set_fpscr(1UL << MODE);
    big("dAdd", 88, dAdd(d(0x41C34693UL, 0x46000000UL), d(0xC1C34693UL, 0x46000003UL)));
    _fp_set_fpscr(2UL << MODE);
    little("_f_sub", 89, _f_sub((FlpFloat)0x00000001UL, (FlpFloat)0x80000006UL));
    _fp_set_fpscr(2UL << MODE);
    big("dDiv", 90, dDiv(d(0x00000000UL, 0x00000001UL), d(0x00100000UL, 0x00000001UL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 91, atof("37.508708586"));
    _fp_set_fpscr(2UL << MODE);
    little("_f_itof", 92, _f_itof((Int32)0x8695E79DUL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("93", d(0x7FEFFFFFUL, 0xFFFFFFFFUL));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 94, _d_dtof(d(0xBB60A25AUL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 95, _d_dtof(d(0xBF3FFFFFUL, 0xFFFFFFFFUL)));
    _fp_set_fpscr(1UL << MODE);
    big("dAdd", 96, dAdd(d(0xBC60AD3EUL, 0x00000000UL), d(0x3F0A2A85UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 97, _f_mul((FlpFloat)0x3D85BB3EUL, (FlpFloat)0x3FB00000UL));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 98, dMul(d(0xC31FFFFFUL, 0xFFFFFFFFUL), d(0xC190C6BCUL, 0x44000000UL)));
    _fp_set_fpscr(2UL << MODE);
    ftoa("99", d(0xBFE0C83CUL, 0xB262E926UL));
}

static void part5(void)
{
    _fp_set_fpscr(1UL << MODE);
    little("_f_add", 100, _f_add((FlpFloat)0x17166A2BUL, (FlpFloat)0xBC7798F6UL));
    _fp_set_fpscr(2UL << MODE);
    ftoa("101", d(0xBE480000UL, 0x00000000UL));
    _fp_set_fpscr(1UL << MODE);
    big("correctedSub", 102, correctedSub(d(0x3F9E0000UL, 0x00000000UL), d(0x40159999UL, 0x9999999AUL), 30));
    _fp_set_fpscr(2UL << MODE);
    big("correctedAdd", 103, correctedAdd(d(0xC1C22DDFUL, 0x1D800000UL), d(0xBE4D874EUL, 0xCF1D9606UL), 30));
    _fp_set_fpscr(3UL << MODE);
    ftoa("104", d(0x44DF467AUL, 0x73498A8BUL));
    _fp_set_fpscr(2UL << MODE);
    big("dAdd", 105, dAdd(d(0xC1000000UL, 0x00000000UL), d(0xC1E00000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 106, _f_sub((FlpFloat)0xC1780000UL, (FlpFloat)0x41780007UL));
    _fp_set_fpscr(2UL << MODE);
    big("dAdd", 107, dAdd(d(0x7FF00000UL, 0x00000000UL), d(0xFFF00000UL, 0x0000000CUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 108, dAdd(d(0x2A68CB8DUL, 0xC44D5B31UL), d(0xAA68CB8DUL, 0xC44D5B35UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dSub", 109, dSub(d(0xDF3FFFFFUL, 0xFFFFFFF8UL), d(0xE12FFFFFUL, 0xFFFFFFF8UL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 110, atof("440844517.307034735"));
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 111, atof("+9574507150.39867E+0"));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 112, _f_sub((FlpFloat)0xBAFEEE63UL, (FlpFloat)0xBE1EF7DAUL));
    _fp_set_fpscr(1UL << MODE);
    little("_f_div", 113, _f_div((FlpFloat)0x3D70D575UL, (FlpFloat)0xBD70D572UL));
    _fp_set_fpscr(3UL << MODE);
    whole("_d_flt", 114, _d_flt(d(0x3FE00000UL, 0x00000000UL), d(0xBFE00000UL, 0x00000004UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 115, dAdd(d(0xD9FE0000UL, 0x00000000UL), d(0xDB2E0000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 116, dMul(d(0xF3A91CC2UL, 0x00000000UL), d(0x73A91CC2UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_dtoi", 117, (Int32)_d_dtoi(d(0x8D2B41D8UL, 0x0CB86A80UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_f_ftoi", 118, (Int32)_f_ftoi((FlpFloat)0xBCA80000UL));
    _fp_set_fpscr(3UL << MODE);
    base10("119", d(0x419AA0EEUL, 0x73FFFFBCUL));
}

static void part6(void)
{
    _fp_set_fpscr(2UL << MODE);
    big("dSub", 120, dSub(d(0x7FF80000UL, 0x00000000UL), d(0x7D280000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 121, atof("11815"));
    _fp_set_fpscr(0UL << MODE);
    base10("122", d(0x421A1689UL, 0xD399545AUL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_flt", 123, _d_flt(d(0x434EFC0FUL, 0x00000000UL), d(0x434EFC0FUL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dSub", 124, dSub(d(0x41D929FEUL, 0x06DEFA98UL), d(0x448929FEUL, 0x06DEFA98UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("125", d(0xC2D28071UL, 0x367CD983UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 126, _f_sub((FlpFloat)0xFF800000UL, (FlpFloat)0xC26B425CUL));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 127, dMul(d(0x427FFFFFUL, 0xFFFFFFF8UL), d(0xC27FFFFFUL, 0xFFFFFFF8UL)));
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 128, atof("31712861362.5320471015"));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 129, dSub(d(0x420E0000UL, 0x00000000UL), d(0x425FFFFFUL, 0xFFFFFFFAUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 130, dMul(d(0xD2080000UL, 0x00000000UL), d(0xD2380000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 131, atof("-98.855034600E+2"));
    _fp_set_fpscr(0UL << MODE);
    ftoa("132", d(0x3D4B1CDFUL, 0x00000000UL));
    _fp_set_fpscr(2UL << MODE);
    big("dMul", 133, dMul(d(0x3F6FFFFFUL, 0xFFFFFFFAUL), d(0xBF6FFFFFUL, 0xFFFFFFFDUL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 134, atof("5407400.E+2"));
    _fp_set_fpscr(1UL << MODE);
    little("_f_sub", 135, _f_sub((FlpFloat)0x3CD730E0UL, (FlpFloat)0xBCD730E7UL));
    _fp_set_fpscr(3UL << MODE);
    base10("136", d(0x3FF33333UL, 0x33333333UL));
    _fp_set_fpscr(1UL << MODE);
    ftoa("137", d(0xC5F4209CUL, 0x3E0A132AUL));
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 138, atof("-5913773430.74E+3"));
    _fp_set_fpscr(3UL << MODE);
    ftoa("139", d(0x3E3FFFFFUL, 0xFFFFFFF8UL));
}

static void part7(void)
{
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 140, atof("5.48370822"));
    _fp_set_fpscr(3UL << MODE);
    big("correctedSub", 141, correctedSub(d(0x5DDFFFFFUL, 0xFFFFFFFCUL), d(0xDDDFFFFFUL, 0xFFFFFFFCUL), 30));
    _fp_set_fpscr(0UL << MODE);
    ftoa("142", d(0xBE417433UL, 0xB1320960UL));
    _fp_set_fpscr(1UL << MODE);
    little("_f_mul", 143, _f_mul((FlpFloat)0xC1900000UL, (FlpFloat)0x41900005UL));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 144, dDiv(d(0x00000000UL, 0x00000000UL), d(0x00100000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_fne", 145, _d_fne(d(0x00000000UL, 0x00000000UL), d(0x00000000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 146, _f_add((FlpFloat)0x437E8016UL, (FlpFloat)0xBEB80000UL));
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 147, atof("652883102.272927001E-25"));
    _fp_set_fpscr(3UL << MODE);
    big("dUtod", 148, dUtod(0x013B158FUL));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 149, dSub(d(0xC17FFFFFUL, 0xFFFFFFFCUL), d(0x417FFFFFUL, 0xFFFFFFFCUL)));
    _fp_set_fpscr(3UL << MODE);
    big("dMul", 150, dMul(d(0xC07A1000UL, 0x00000000UL), d(0x407A1000UL, 0x00000007UL)));
    _fp_set_fpscr(2UL << MODE);
    big("fFtod", 151, fFtod((FlpFloat)0x80000000UL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 152, dAdd(d(0x77B20000UL, 0x00000000UL), d(0x76520000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("153", d(0x401B9999UL, 0x9999999AUL));
    _fp_set_fpscr(2UL << MODE);
    whole("_f_ftou", 154, (Int32)_f_ftou((FlpFloat)0x41F39BA9UL));
    _fp_set_fpscr(1UL << MODE);
    little("_f_add", 155, _f_add((FlpFloat)0xBCD80000UL, (FlpFloat)0x3CD80001UL));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 156, dSub(d(0x3E500000UL, 0x00000000UL), d(0x41200000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 157, _d_dtof(d(0x3D44AB36UL, 0x52000000UL)));
    _fp_set_fpscr(2UL << MODE);
    little("_d_dtof", 158, _d_dtof(d(0x3831B6D3UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("159", d(0x3B1D348BUL, 0x90F7571DUL));
}

static void part8(void)
{
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 160, dSub(d(0x41CD4166UL, 0xF405203BUL), d(0x420D4166UL, 0xF405203BUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 161, dSub(d(0x1FDED422UL, 0x705897CAUL), d(0x1E2ED422UL, 0x705897CAUL)));
    _fp_set_fpscr(2UL << MODE);
    whole("_f_ftou", 162, (Int32)_f_ftou((FlpFloat)0x97035839UL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 163, atof("+111.7"));
    _fp_set_fpscr(3UL << MODE);
    whole("_d_cmp", 164, _d_cmp(d(0x00004DDBUL, 0xC3EE7D8EUL), d(0x00004DDBUL, 0xC3EE7D8EUL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtou", 165, (Int32)_d_dtou(d(0xBECFFFFFUL, 0xFFFFFFF9UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 166, dSub(d(0x260FFFFFUL, 0xFFFFFFFEUL), d(0xA60FFFFFUL, 0xFFFFFFFEUL)));
    _fp_set_fpscr(3UL << MODE);
    whole("_d_dtoi", 167, (Int32)_d_dtoi(d(0x944EB22CUL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    ftoa("168", d(0x3CE60000UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 169, _f_add((FlpFloat)0x3F980000UL, (FlpFloat)0x3F188D74UL));
    _fp_set_fpscr(1UL << MODE);
    big("correctedSub", 170, correctedSub(d(0x80000000UL, 0x00000000UL), d(0x00000000UL, 0x00000000UL), 30));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 171, dMul(d(0x57C81187UL, 0x00000000UL), d(0xD7C81187UL, 0x0000000EUL)));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_flt", 172, _d_flt(d(0xC2CFFFFFUL, 0xFFFFFFFEUL), d(0xC2CFFFFFUL, 0xFFFFFFFEUL)));
    _fp_set_fpscr(3UL << MODE);
    little("_f_sub", 173, _f_sub((FlpFloat)0x3A7CB511UL, (FlpFloat)0x1E400000UL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 174, atof("004526118.6"));
    _fp_set_fpscr(2UL << MODE);
    base10("175", d(0x41CA9D0FUL, 0xD8000000UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 176, _f_add((FlpFloat)0x3C800000UL, (FlpFloat)0xAC080000UL));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 177, dMul(d(0xC011D31EUL, 0xC26F6970UL), d(0x870FFFFFUL, 0xFFFFFFFEUL)));
    _fp_set_fpscr(2UL << MODE);
    big("correctedAdd", 178, correctedAdd(d(0x428FFFFFUL, 0xFFFFFFF8UL), d(0xC28FFFFFUL, 0xFFFFFFF8UL), 48));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 179, atof("0.137805"));
}

static void part9(void)
{
    _fp_set_fpscr(3UL << MODE);
    little("_f_div", 180, _f_div((FlpFloat)0x7F7FFFFFUL, (FlpFloat)0x7F800000UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("181", d(0x46284A45UL, 0xFA2D061CUL));
    _fp_set_fpscr(3UL << MODE);
    big("dDiv", 182, dDiv(d(0x7FF80000UL, 0x00000000UL), d(0x7CB80000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 183, dSub(d(0xBD680000UL, 0x00000000UL), d(0xC02FFFFFUL, 0xFFFFFFF8UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dAdd", 184, dAdd(d(0xC1742D80UL, 0x00000000UL), d(0xC2842D80UL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    ftoa("185", d(0x3C5CF693UL, 0x73D04BD7UL));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 186, atof("73.852448612"));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 187, atof("8e1"));
    _fp_set_fpscr(3UL << MODE);
    big("dMul", 188, dMul(d(0x407A85D7UL, 0x00000000UL), d(0xC07A85D7UL, 0x0000000EUL)));
    _fp_set_fpscr(1UL << MODE);
    little("_f_utof", 189, _f_utof(0x4EFEF6C5UL));
    _fp_set_fpscr(0UL << MODE);
    big("correctedSub", 190, correctedSub(d(0xBEDFFFFFUL, 0xFFFFFFFFUL), d(0x586B9589UL, 0x00000000UL), 52));
    _fp_set_fpscr(0UL << MODE);
    ftoa("191", d(0x5EABB34BUL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("192", d(0x40FA0000UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 193, dDiv(d(0xC2FFFFFFUL, 0xFFFFFFF9UL), d(0x42FFFFFFUL, 0xFFFFFFF9UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 194, dMul(d(0x537FFFFFUL, 0xFFFFFFFBUL), d(0xD37FFFFFUL, 0xFFFFFFF7UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 195, _f_mul((FlpFloat)0x71F80000UL, (FlpFloat)0xB1DF5AEEUL));
    _fp_set_fpscr(2UL << MODE);
    big("correctedSub", 196, correctedSub(d(0x40A06918UL, 0x53598B3EUL), d(0x3C6C60F0UL, 0x00000000UL), 61));
    _fp_set_fpscr(3UL << MODE);
    little("_f_utof", 197, _f_utof(0xE28AA462UL));
    _fp_set_fpscr(3UL << MODE);
    ftoa("198", d(0xBDD43489UL, 0xDF233A7CUL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("199", d(0xBE756345UL, 0x72856621UL));
}

static void part10(void)
{
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 200, dAdd(d(0xBDC20000UL, 0x00000000UL), d(0x3DC20000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 201, dSub(d(0xC2E6E8B3UL, 0x00000000UL), d(0x42E6E8B3UL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    ftoa("202", d(0xC18EC1B6UL, 0xE3EAA5B3UL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 203, dAdd(d(0x40200000UL, 0x00000000UL), d(0x41300000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 204, _f_mul((FlpFloat)0xA8200000UL, (FlpFloat)0x28200005UL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtou", 205, (Int32)_d_dtou(d(0x5EAE0000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("fFtod", 206, fFtod((FlpFloat)0x3F0F94BDUL));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 207, dMul(d(0xC22F5B5CUL, 0x00000000UL), d(0x422F5B5CUL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_feq", 208, _d_feq(d(0xFFF00000UL, 0x00000000UL), d(0xFFF00000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 209, atof("+97550140.67"));
    _fp_set_fpscr(1UL << MODE);
    big("dSub", 210, dSub(d(0xBD8FFFFFUL, 0xFFFFFFFEUL), d(0x3D8FFFFFUL, 0xFFFFFFFEUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 211, dDiv(d(0x7FF00000UL, 0x00000000UL), d(0x7FE00000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 212, _d_dtof(d(0x40BA0000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 213, dMul(d(0x3F5FFFFFUL, 0xFFFFFFFEUL), d(0x0004626BUL, 0x13267494UL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 214, atof("0067971.548723870e19"));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_fle", 215, _d_fle(d(0x1D98FF4BUL, 0xA2705839UL), d(0x3F16D51CUL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    little("_f_div", 216, _f_div((FlpFloat)0xBBE80000UL, (FlpFloat)0x3BE80003UL));
    _fp_set_fpscr(3UL << MODE);
    little("_f_sub", 217, _f_sub((FlpFloat)0x4461E9FBUL, (FlpFloat)0xC461E9FCUL));
    _fp_set_fpscr(1UL << MODE);
    base10("218", d(0xFFF00000UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 219, dSub(d(0xC12FFFFFUL, 0xFFFFFFFAUL), d(0xC2AB72B5UL, 0x28723EAAUL)));
}

static void part11(void)
{
    _fp_set_fpscr(1UL << MODE);
    big("dSub", 220, dSub(d(0x41877D93UL, 0x80000000UL), d(0xBE6BD2E8UL, 0x14FA4505UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 221, _d_dtof(d(0x3F52CCCCUL, 0xCCCCCCCDUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 222, dAdd(d(0xBDB33371UL, 0x00000000UL), d(0x3DB33371UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 223, _f_sub((FlpFloat)0x007FFFFFUL, (FlpFloat)0xC0500000UL));
    _fp_set_fpscr(3UL << MODE);
    big("correctedSub", 224, correctedSub(d(0xC03A0000UL, 0x00000000UL), d(0x403A0000UL, 0x0000000BUL), 38));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_dtou", 225, (Int32)_d_dtou(d(0x41B46F85UL, 0xCE6DB6DBUL)));
    _fp_set_fpscr(2UL << MODE);
    big("correctedSub", 226, correctedSub(d(0x3E4FFFFFUL, 0xFFFFFFFAUL), d(0xBE4FFFFFUL, 0xFFFFFFFFUL), 52));
    _fp_set_fpscr(0UL << MODE);
    little("_f_sub", 227, _f_sub((FlpFloat)0xC0F00000UL, (FlpFloat)0x40F00006UL));
    _fp_set_fpscr(0UL << MODE);
    base10("228", d(0x7FEFFFFFUL, 0xFFFFFFFFUL));
    _fp_set_fpscr(2UL << MODE);
    big("dSub", 229, dSub(d(0xE4760000UL, 0x00000000UL), d(0xE1D60000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 230, atof("-945829.945873"));
    _fp_set_fpscr(1UL << MODE);
    little("_f_utof", 231, _f_utof(0xAEA3F1AEUL));
    _fp_set_fpscr(3UL << MODE);
    little("_d_dtof", 232, _d_dtof(d(0x483D87BEUL, 0xE2D19520UL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 233, dSub(d(0x4238CB04UL, 0x00000000UL), d(0x4218CB04UL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 234, dMul(d(0x3FF80000UL, 0x00000000UL), d(0xBFF80000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 235, atof("+4"));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 236, atof("04"));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 237, dMul(d(0x7FF80000UL, 0x00000000UL), d(0x7FE80000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("238", d(0xC65338E0UL, 0xA1F3A428UL));
    _fp_set_fpscr(3UL << MODE);
    little("_f_sub", 239, _f_sub((FlpFloat)0x3FC80000UL, (FlpFloat)0xBFC80005UL));
}

static void part12(void)
{
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 240, atof("+42106E+67"));
    _fp_set_fpscr(0UL << MODE);
    base10("241", d(0x39492772UL, 0x9710BC17UL));
    _fp_set_fpscr(0UL << MODE);
    big("correctedAdd", 242, correctedAdd(d(0x9C1A0000UL, 0x00000000UL), d(0x9C0A0000UL, 0x00000000UL), 52));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 243, atof("+6490.10234E1"));
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 244, atof("-65.66015128e-2"));
    _fp_set_fpscr(0UL << MODE);
    big("correctedSub", 245, correctedSub(d(0x4296900BUL, 0x68C040A8UL), d(0x3F8FFFFFUL, 0xFFFFFFFFUL), 52));
    _fp_set_fpscr(2UL << MODE);
    big("dAdd", 246, dAdd(d(0xC0040000UL, 0x00000000UL), d(0xBD240000UL, 0x00000000UL)));
    _fp_set_fpscr(3UL << MODE);
    big("dSub", 247, dSub(d(0x2DFFFFFFUL, 0xFFFFFFFDUL), d(0xADFFFFFFUL, 0xFFFFFFFDUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 248, dSub(d(0x5F3FFFFFUL, 0xFFFFFFFFUL), d(0x600FFFFFUL, 0xFFFFFFFFUL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("249", d(0xC6C33FEEUL, 0x15640B05UL));
    _fp_set_fpscr(0UL << MODE);
    base10("250", d(0x00000000UL, 0x00000000UL));
    _fp_set_fpscr(0UL << MODE);
    little("_d_dtof", 251, _d_dtof(d(0xA6A80000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("correctedAdd", 252, correctedAdd(d(0xC15C0000UL, 0x00000000UL), d(0x415C0000UL, 0x0000000AUL), 49));
    _fp_set_fpscr(0UL << MODE);
    ftoa("253", d(0x43D10AA8UL, 0x394EC4C6UL));
    _fp_set_fpscr(3UL << MODE);
    little("_f_div", 254, _f_div((FlpFloat)0xE596BCD2UL, (FlpFloat)0xBF1E975CUL));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtoi", 255, (Int32)_d_dtoi(d(0xC1C7B059UL, 0x31000000UL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_fne", 256, _d_fne(d(0xC0AFFFFFUL, 0xFFFFFFFBUL), d(0xC0AFFFFFUL, 0xFFFFFFFBUL)));
    _fp_set_fpscr(3UL << MODE);
    little("_d_dtof", 257, _d_dtof(d(0xBEF1F7EBUL, 0x8EB9E9B4UL)));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_dtou", 258, (Int32)_d_dtou(d(0x41CC2BD3UL, 0x04400000UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dAdd", 259, dAdd(d(0x422FFFFFUL, 0xFFFFFFFDUL), d(0xC22FFFFFUL, 0xFFFFFFF2UL)));
}

static void part13(void)
{
    _fp_set_fpscr(1UL << MODE);
    little("_d_dtof", 260, _d_dtof(d(0xC0698000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 261, _f_mul((FlpFloat)0xBE200000UL, (FlpFloat)0x6E227C8BUL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("262", d(0x3B86B6DBUL, 0x49CC1790UL));
    _fp_set_fpscr(0UL << MODE);
    ftoa("263", d(0xC12869C0UL, 0xB0A3D713UL));
    _fp_set_fpscr(1UL << MODE);
    base10("264", d(0xBA58A750UL, 0x5C0F0C83UL));
    _fp_set_fpscr(1UL << MODE);
    big("dMul", 265, dMul(d(0x42E20000UL, 0x00000000UL), d(0x42B20000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 266, _f_add((FlpFloat)0x3D180000UL, (FlpFloat)0xBD180000UL));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 267, dSub(d(0x00000000UL, 0x00000001UL), d(0x00100000UL, 0x00000001UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dAdd", 268, dAdd(d(0x408BB1EBUL, 0x851EB852UL), d(0x418BB1EBUL, 0x851EB852UL)));
    _fp_set_fpscr(2UL << MODE);
    big("FlpAToF", 269, atof("63082017"));
    _fp_set_fpscr(1UL << MODE);
    little("_f_mul", 270, _f_mul((FlpFloat)0x45C26133UL, (FlpFloat)0xC5C26135UL));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 271, dAdd(d(0x79EBF4D0UL, 0x51C47CBFUL), d(0x7C2BF4D0UL, 0x51C47CBFUL)));
    _fp_set_fpscr(2UL << MODE);
    big("dAdd", 272, dAdd(d(0x41C3E399UL, 0x6A000000UL), d(0x4003E399UL, 0x6A000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 273, atof("+491178366.7832516891E+123"));
    _fp_set_fpscr(0UL << MODE);
    big("dDiv", 274, dDiv(d(0x0ADFFFFFUL, 0xFFFFFFFDUL), d(0x8ADFFFFFUL, 0xFFFFFFFEUL)));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtoi", 275, (Int32)_d_dtoi(d(0xBCF8D81CUL, 0x0BC5AAADUL)));
    _fp_set_fpscr(2UL << MODE);
    little("_f_add", 276, _f_add((FlpFloat)0x7F7FFFFFUL, (FlpFloat)0xFF7FFFFEUL));
    _fp_set_fpscr(1UL << MODE);
    whole("_d_fne", 277, _d_fne(d(0xDC4F9A66UL, 0x5CD1E2DAUL), d(0xDC4F9A66UL, 0x5CD1E2DAUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dAdd", 278, dAdd(d(0x9C1C0000UL, 0x00000000UL), d(0x3D2FFFFFUL, 0xFFFFFFFCUL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 279, atof("+18590851.6"));
}

static void part14(void)
{
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 280, dMul(d(0xFFF00000UL, 0x00000000UL), d(0xFEC00000UL, 0x00000000UL)));
    _fp_set_fpscr(0UL << MODE);
    big("FlpAToF", 281, atof("+279015.5E+20"));
    _fp_set_fpscr(3UL << MODE);
    big("dSub", 282, dSub(d(0xBF5FFFFFUL, 0xFFFFFFFAUL), d(0xBDEFFFFFUL, 0xFFFFFFFAUL)));
    _fp_set_fpscr(0UL << MODE);
    big("dMul", 283, dMul(d(0x42D40AFBUL, 0x29C07FCCUL), d(0x42740AFBUL, 0x29C07FCCUL)));
    _fp_set_fpscr(3UL << MODE);
    big("FlpAToF", 284, atof("4459.1248544022"));
    _fp_set_fpscr(2UL << MODE);
    whole("_d_fgt", 285, _d_fgt(d(0x73A502BBUL, 0x29B88A15UL), d(0xF3A502BBUL, 0x29B88A19UL)));
    _fp_set_fpscr(0UL << MODE);
    little("_f_mul", 286, _f_mul((FlpFloat)0x00000000UL, (FlpFloat)0x80000001UL));
    _fp_set_fpscr(1UL << MODE);
    big("FlpAToF", 287, atof("021.03293476e71"));
    _fp_set_fpscr(0UL << MODE);
    ftoa("288", d(0x4112D38FUL, 0xBD70A3C6UL));
    _fp_set_fpscr(0UL << MODE);
    big("correctedAdd", 289, correctedAdd(d(0x43140000UL, 0x00000000UL), d(0x3C2A2766UL, 0x5B3BA637UL), 48));
    _fp_set_fpscr(0UL << MODE);
    big("dSub", 290, dSub(d(0x41C045EBUL, 0xF5000000UL), d(0xC1C045EBUL, 0xF500000AUL)));
    _fp_set_fpscr(3UL << MODE);
    base10("291", d(0x40AAC886UL, 0xA161E4E2UL));
    _fp_set_fpscr(0UL << MODE);
    big("correctedAdd", 292, correctedAdd(d(0x000FFFFFUL, 0xFFFFFFFFUL), d(0x800FFFFFUL, 0xFFFFFFFFUL), 42));
    _fp_set_fpscr(0UL << MODE);
    whole("_d_dtou", 293, (Int32)_d_dtou(d(0x41DED152UL, 0xA6400000UL)));
    _fp_set_fpscr(2UL << MODE);
    big("dDiv", 294, dDiv(d(0xFFF00000UL, 0x00000000UL), d(0xFF100000UL, 0x00000000UL)));
    _fp_set_fpscr(2UL << MODE);
    little("_d_dtof", 295, _d_dtof(d(0x37520000UL, 0x00000000UL)));
    _fp_set_fpscr(1UL << MODE);
    big("dDiv", 296, dDiv(d(0x4381126FUL, 0x3EBD2F20UL), d(0xC381126FUL, 0x3EBD2F20UL)));
    _fp_set_fpscr(0UL << MODE);
    ftoa("297", d(0x392D7608UL, 0x6A1AA988UL));
    _fp_set_fpscr(0UL << MODE);
    little("_f_add", 298, _f_add((FlpFloat)0x65D1CFAEUL, (FlpFloat)0xE5D1CFABUL));
    _fp_set_fpscr(1UL << MODE);
    ftoa("299", d(0xC5EBB292UL, 0x08B94B38UL));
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
