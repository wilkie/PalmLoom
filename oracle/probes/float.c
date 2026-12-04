/*
 * The floating-point managers: FlpDispatch's text and decimal routines, and
 * FlpEmDispatch's IEEE arithmetic, which a program reaches by calling it
 * (`_d_add`) or by linking the library that turns its own arithmetic into
 * those calls.
 *
 * Every number is recorded as its bits: a double as two longs in hex, a
 * float as one.
 *
 * * `version`: FlpVersion.
 * * `ftoa`, `atof`, `base10`: to text and back, and the decimal parts.
 * * `corrected`: FlpCorrectedAdd and Sub, which round a result near nought.
 * * `d`, `f`: the four operations at their edges: rounding, infinity,
 *   NaN, nought's signs, the smallest numbers.
 * * `convert`: between integers, floats and doubles, past their ranges.
 * * `compare`: _d_cmp, _d_cmpe and the predicates, NaN among them.
 * * `round`: the rounding modes, and the flags each operation raises.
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
    static FlpDouble name(FlpDouble a, FlpDouble b)                           \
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

static FlpDouble dNeg(FlpDouble a) { FlpDouble r; dNegInto(&r, a); return r; }
static FlpDouble dItod(Int32 a) { FlpDouble r; dItodInto(&r, a); return r; }
static FlpDouble dUtod(UInt32 a) { FlpDouble r; dUtodInto(&r, a); return r; }
static FlpDouble fFtod(FlpFloat a) { FlpDouble r; fFtodInto(&r, a); return r; }
static FlpDouble atof(const Char *s) { FlpDouble r; atofInto(&r, s); return r; }
static FlpDouble correctedAdd(FlpDouble a, FlpDouble b, Int16 n) { FlpDouble r; correctedAddInto(&r, a, b, n); return r; }
static FlpDouble correctedSub(FlpDouble a, FlpDouble b, Int16 n) { FlpDouble r; correctedSubInto(&r, a, b, n); return r; }

static FlpDouble d(UInt32 high, UInt32 low)
{
    FlpDouble x;

    x.high = (Int32)high;
    x.low = (Int32)low;
    return x;
}

#define ONE d(0x3FF00000UL, 0)
#define TWO d(0x40000000UL, 0)
#define THREE d(0x40080000UL, 0)
#define TENTH d(0x3FB99999UL, 0x9999999AUL)
#define FIFTH d(0x3FC99999UL, 0x9999999AUL)
#define ZERO d(0, 0)
#define NZERO d(0x80000000UL, 0)
#define INF d(0x7FF00000UL, 0)
#define NINF d(0xFFF00000UL, 0)
#define NAN_ d(0x7FF80000UL, 0)
#define MAXD d(0x7FEFFFFFUL, 0xFFFFFFFFUL)
#define MIND d(0x00100000UL, 0)
#define TINY d(0, 1)
#define BIG d(0x4202A05FUL, 0x20000000UL) /* 1e10 */

static Char *hex32(Char *out, UInt32 value)
{
    UInt8 bytes[4];

    bytes[0] = (UInt8)(value >> 24);
    bytes[1] = (UInt8)(value >> 16);
    bytes[2] = (UInt8)(value >> 8);
    bytes[3] = (UInt8)value;
    return probeHex(out, bytes, 4);
}

static void dbl(const Char *function, const Char *args, FlpDouble x)
{
    Char *p = hex32(probeResult, (UInt32)x.high);

    *p++ = ' ';
    hex32(p, (UInt32)x.low);
    probe(function, args, probeResult);
}

static void flt(const Char *function, const Char *args, FlpFloat x)
{
    hex32(probeResult, (UInt32)x);
    probe(function, args, probeResult);
}

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void ftoa(const Char *args, FlpDouble x)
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

static void base10(const Char *args, FlpDouble x)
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

/* Where FlpBase10Info stops answering: going up and down by twos, the
 * last power it answers for and the first it does not, and the same by
 * tens. */
static void bound(const Char *args, Int16 step)
{
    Int16 b, last = 0;
    UInt32 mantissa;
    Int16 exponent, sign;
    Char *p;

    for (b = 0; b * step < 1100; b++) {
        Int16 power = b * step;
        FlpDouble x = d((UInt32)(1023 + power) << 20, 0);

        if (power < -1022)
            break;
        if (FlpBase10Info(x, &mantissa, &exponent, &sign))
            break;
        last = power;
    }
    p = probeNumber(probeResult, last);
    *p++ = ' ';
    probeNumber(p, b * step);
    probe("bound, by twos", args, probeResult);
}

static void boundTen(const Char *args, Int16 step)
{
    Int16 n, last = 0;
    UInt32 mantissa;
    Int16 exponent, sign;
    Char text[8];
    Char *p;

    for (n = 0; n < 100; n++) {
        FlpDouble x;

        text[0] = '1';
        text[1] = 'e';
        p = text + 2;
        if (step < 0)
            *p++ = '-';
        *p++ = (Char)('0' + n / 10);
        *p++ = (Char)('0' + n % 10);
        *p = 0;
        x = atof(text);
        if (FlpBase10Info(x, &mantissa, &exponent, &sign))
            break;
        last = n * step;
    }
    p = probeNumber(probeResult, last);
    *p++ = ' ';
    probeNumber(p, n * step);
    probe("bound, by tens", args, probeResult);
}

/* The flags an operation raised, cleared before it. */
static Int32 flags;
static void clear(void)
{
    _fp_set_fpscr(0);
}

static void raised(const Char *args)
{
    flags = _fp_get_fpscr();
    hex32(probeResult, (UInt32)flags);
    probe("raised", args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FlpFloat fone = 0x3F800000L, fthree = 0x40400000L, ftenth = 0x3DCCCCCDL;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    probeNote("version");
    hex32(probeResult, FlpVersion());
    probe("version", "", probeResult);

    probeNote("ftoa");
    ftoa("0", ZERO);
    ftoa("-0", NZERO);
    ftoa("1", ONE);
    ftoa("-2", dNeg(TWO));
    ftoa("0.1", TENTH);
    ftoa("1/3", dDiv(ONE, THREE));
    ftoa("1e10", BIG);
    ftoa("123456789", dItod(123456789L));
    ftoa("1e-5", dDiv(ONE, dItod(100000L)));
    ftoa("2^31", dMul(dItod(65536L), dItod(32768L)));
    ftoa("largest", MAXD);
    ftoa("smallest normal", MIND);
    ftoa("smallest", TINY);
    ftoa("infinity", INF);
    ftoa("-infinity", NINF);
    ftoa("NaN", NAN_);
    ftoa("0.5", dDiv(ONE, TWO));
    ftoa("9.9999999", dDiv(dItod(99999999L), dItod(10000000L)));
    ftoa("9.99999995", atof("9.99999995"));
    ftoa("9.999999949", atof("9.999999949"));
    ftoa("1e99", atof("1e99"));
    ftoa("9.9999999e99", dMul(atof("9.9999999"), atof("1e99")));
    ftoa("1e100, by ten", dMul(atof("1e99"), d(0x40240000UL, 0)));
    ftoa("1e-99", atof("1e-99"));
    ftoa("1e-100, by a tenth", dMul(atof("1e-99"), TENTH));
    ftoa("-1e-5", dNeg(dDiv(ONE, dItod(100000L))));

    probeNote("atof");
    dbl("atof", "0", atof("0"));
    dbl("atof", "1.5", atof("1.5"));
    dbl("atof", "-2.25", atof("-2.25"));
    dbl("atof", "0.1", atof("0.1"));
    dbl("atof", "3.14159", atof("3.14159"));
    dbl("atof", "1e10", atof("1e10"));
    dbl("atof", "1.5e-3", atof("1.5e-3"));
    dbl("atof", "1E2", atof("1E2"));
    dbl("atof", "+7", atof("+7"));
    dbl("atof", " 7", atof(" 7"));
    dbl("atof", "7abc", atof("7abc"));
    dbl("atof", "abc", atof("abc"));
    dbl("atof", "empty", atof(""));
    dbl("atof", ".5", atof(".5"));
    dbl("atof", "5.", atof("5."));
    dbl("atof", "1e400", atof("1e400"));
    dbl("atof", "1e-400", atof("1e-400"));
    dbl("atof", "123456789012345678", atof("123456789012345678"));
    dbl("atof", "0.30000000000000004", atof("0.30000000000000004"));
    dbl("atof", "1e+5", atof("1e+5"));
    dbl("atof", "1e5x", atof("1e5x"));
    dbl("atof", "1e", atof("1e"));
    dbl("atof", "-", atof("-"));
    dbl("atof", "--1", atof("--1"));
    dbl("atof", "1.2.3", atof("1.2.3"));
    dbl("atof", "4294967296", atof("4294967296"));
    dbl("atof", "-0", atof("-0"));
    dbl("atof", "1e-5", atof("1e-5"));
    dbl("atof", "12.5e1", atof("12.5e1"));
    dbl("atof", "1e09", atof("1e09"));
    dbl("atof", "1e123", atof("1e123"));

    probeNote("base10");
    base10("0", ZERO);
    base10("1", ONE);
    base10("-2", dNeg(TWO));
    base10("0.1", TENTH);
    base10("1/3", dDiv(ONE, THREE));
    base10("1e10", BIG);
    base10("123456789", dItod(123456789L));
    base10("-0", NZERO);
    base10("1e99", atof("1e99"));
    base10("1e100", dMul(atof("1e99"), d(0x40240000UL, 0)));
    base10("1e-99", atof("1e-99"));
    base10("1e-100", dMul(atof("1e-99"), TENTH));
    base10("largest", MAXD);
    base10("smallest", TINY);
    base10("infinity", INF);
    base10("NaN", NAN_);

    probeNote("bound");
    bound("up", 1);
    bound("down", -1);
    boundTen("up", 1);
    boundTen("down", -1);

    probeNote("corrected");
    dbl("corrected", "add 0.1, 0.2, 48", correctedAdd(TENTH, FIFTH, 48));
    dbl("corrected", "add 1, -1+2^-52, 48", correctedAdd(ONE, dNeg(d(0x3FEFFFFFUL, 0xFFFFFFFFUL)), 48));
    dbl("corrected", "add 1, -1+2^-52, 30", correctedAdd(ONE, dNeg(d(0x3FEFFFFFUL, 0xFFFFFFFFUL)), 30));
    dbl("corrected", "sub 1, 1-2^-52, 48", correctedSub(ONE, d(0x3FEFFFFFUL, 0xFFFFFFFFUL), 48));
    dbl("corrected", "sub 1, 1-2^-52, 60", correctedSub(ONE, d(0x3FEFFFFFUL, 0xFFFFFFFFUL), 60));
    dbl("corrected", "sub 3, 1, 48", correctedSub(THREE, ONE, 48));

    probeNote("d");
    dbl("d", "add 0.1, 0.2", dAdd(TENTH, FIFTH));
    dbl("d", "add 1, 2^-53", dAdd(ONE, d(0x3CA00000UL, 0)));
    dbl("d", "add 1, 2^-53+", dAdd(ONE, d(0x3CA00000UL, 1)));
    dbl("d", "add 1+2^-52, 2^-53", dAdd(d(0x3FF00000UL, 1), d(0x3CA00000UL, 0)));
    dbl("d", "add 0, -0", dAdd(ZERO, NZERO));
    dbl("d", "add -0, -0", dAdd(NZERO, NZERO));
    dbl("d", "sub 1, 1", dSub(ONE, ONE));
    dbl("d", "add inf, -inf", dAdd(INF, NINF));
    dbl("d", "add largest, largest", dAdd(MAXD, MAXD));
    dbl("d", "add NaN, 1", dAdd(NAN_, ONE));
    dbl("d", "mul 0.1, 3", dMul(TENTH, THREE));
    dbl("d", "mul smallest normal, 0.5", dMul(MIND, dDiv(ONE, TWO)));
    dbl("d", "mul smallest, 0.5", dMul(TINY, dDiv(ONE, TWO)));
    dbl("d", "mul inf, 0", dMul(INF, ZERO));
    dbl("d", "mul -1, 0", dMul(dNeg(ONE), ZERO));
    dbl("d", "div 1, 3", dDiv(ONE, THREE));
    dbl("d", "div 1, 0", dDiv(ONE, ZERO));
    dbl("d", "div -1, 0", dDiv(dNeg(ONE), ZERO));
    dbl("d", "div 0, 0", dDiv(ZERO, ZERO));
    dbl("d", "div 1, -0", dDiv(ONE, NZERO));
    dbl("d", "div 2, 3", dDiv(TWO, THREE));
    dbl("d", "div smallest normal, 2^52", dDiv(MIND, d(0x43300000UL, 0)));
    dbl("d", "neg 0", dNeg(ZERO));
    dbl("d", "neg NaN", dNeg(NAN_));
    dbl("d", "add a signalling NaN, 1", dAdd(d(0x7FF00000UL, 1), ONE));
    dbl("d", "add a NaN with a payload, 1", dAdd(d(0xFFF81234UL, 5678), ONE));

    probeNote("f");
    flt("f", "add 0.1, 0.1", _f_add(ftenth, ftenth));
    flt("f", "mul 0.1, 3", _f_mul(ftenth, fthree));
    flt("f", "div 1, 3", _f_div(fone, fthree));
    flt("f", "sub 1, 1", _f_sub(fone, fone));
    flt("f", "div 1, 0", _f_div(fone, 0));
    flt("f", "div 0, 0", _f_div(0, 0));
    flt("f", "neg 1", _f_neg(fone));

    probeNote("convert");
    dbl("convert", "itod -7", dItod(-7));
    dbl("convert", "itod smallest", dItod((Int32)0x80000000UL));
    dbl("convert", "utod largest", dUtod(0xFFFFFFFFUL));
    number("convert", "dtoi 2.5", _d_dtoi(dDiv(dItod(5), TWO)));
    number("convert", "dtoi -2.5", _d_dtoi(dDiv(dItod(-5), TWO)));
    number("convert", "dtoi 0.9999", _d_dtoi(d(0x3FEFFFFFUL, 0)));
    number("convert", "dtoi 1e10", _d_dtoi(BIG));
    number("convert", "dtoi -1e10", _d_dtoi(dNeg(BIG)));
    number("convert", "dtoi NaN", _d_dtoi(NAN_));
    number("convert", "dtoi inf", _d_dtoi(INF));
    number("convert", "dtou 3e9", (Int32)_d_dtou(dMul(dItod(1000000000L), THREE)));
    number("convert", "dtou -1", (Int32)_d_dtou(dNeg(ONE)));
    number("convert", "dtou 1e10", (Int32)_d_dtou(BIG));
    flt("convert", "dtof 0.1", _d_dtof(TENTH));
    flt("convert", "dtof 1e10", _d_dtof(BIG));
    flt("convert", "dtof largest", _d_dtof(MAXD));
    flt("convert", "dtof smallest", _d_dtof(TINY));
    flt("convert", "dtof NaN", _d_dtof(NAN_));
    flt("convert", "dtof 1+2^-24", _d_dtof(d(0x3FF00000UL, 0x10000000UL)));
    flt("convert", "dtof 1+2^-24+", _d_dtof(d(0x3FF00000UL, 0x10000001UL)));
    dbl("convert", "ftod 0.1", fFtod(ftenth));
    dbl("convert", "ftod NaN", fFtod(0x7FC00000L));
    flt("convert", "itof 16777217", _f_itof(16777217L));
    flt("convert", "utof largest", _f_utof(0xFFFFFFFFUL));
    number("convert", "ftoi -1.5", _f_ftoi(0xBFC00000L));
    number("convert", "ftou 1e10", (Int32)_f_ftou(0x501502F9L));

    probeNote("compare");
    number("compare", "cmp 1, 2", _d_cmp(ONE, TWO));
    number("compare", "cmp 2, 1", _d_cmp(TWO, ONE));
    number("compare", "cmp 1, 1", _d_cmp(ONE, ONE));
    number("compare", "cmp 0, -0", _d_cmp(ZERO, NZERO));
    number("compare", "cmp NaN, 1", _d_cmp(NAN_, ONE));
    number("compare", "cmp NaN, NaN", _d_cmp(NAN_, NAN_));
    number("compare", "cmpe NaN, 1", _d_cmpe(NAN_, ONE));
    number("compare", "feq 1, 1", _d_feq(ONE, ONE));
    number("compare", "feq NaN, NaN", _d_feq(NAN_, NAN_));
    number("compare", "fne NaN, NaN", _d_fne(NAN_, NAN_));
    number("compare", "flt 1, 2", _d_flt(ONE, TWO));
    number("compare", "flt NaN, 2", _d_flt(NAN_, TWO));
    number("compare", "fle 2, 2", _d_fle(TWO, TWO));
    number("compare", "fgt 2, 1", _d_fgt(TWO, ONE));
    number("compare", "fge 1, 2", _d_fge(ONE, TWO));
    number("compare", "fun NaN, 1", _d_fun(NAN_, ONE));
    number("compare", "fun 1, 1", _d_fun(ONE, ONE));
    number("compare", "for NaN, 1", _d_for(NAN_, ONE));
    number("compare", "for 1, 1", _d_for(ONE, ONE));
    number("compare", "f cmp 1, 3", _f_cmp(fone, fthree));
    number("compare", "f cmp NaN, 1", _f_cmp(0x7FC00000L, fone));
    number("compare", "f flt 1, 3", _f_flt(fone, fthree));

    probeNote("round");
    hex32(probeResult, (UInt32)_fp_get_fpscr());
    probe("round", "fpscr at launch", probeResult);
    number("round", "to nearest", _fp_round(flpToNearest));
    dbl("round", "nearest, div 2, 3", dDiv(TWO, THREE));
    number("round", "toward zero", _fp_round(flpTowardZero));
    dbl("round", "toward zero, div 2, 3", dDiv(TWO, THREE));
    dbl("round", "toward zero, div -2, 3", dDiv(dNeg(TWO), THREE));
    dbl("round", "toward zero, add largest, largest", dAdd(MAXD, MAXD));
    number("round", "toward zero, dtoi 2.5", _d_dtoi(dDiv(dItod(5), TWO)));
    number("round", "upward", _fp_round(flpUpward));
    dbl("round", "upward, div 2, 3", dDiv(TWO, THREE));
    dbl("round", "upward, div -2, 3", dDiv(dNeg(TWO), THREE));
    dbl("round", "upward, sub 1, 1", dSub(ONE, ONE));
    number("round", "downward", _fp_round(flpDownward));
    dbl("round", "downward, div 2, 3", dDiv(TWO, THREE));
    dbl("round", "downward, sub 1, 1", dSub(ONE, ONE));
    dbl("round", "downward, add largest, largest", dAdd(MAXD, MAXD));
    number("round", "back to nearest", _fp_round(flpToNearest));
    number("round", "a mode of 7", _fp_round(7));
    number("round", "back to nearest again", _fp_round(flpToNearest));

    clear();
    raised("nothing");
    clear();
    dAdd(ONE, TWO);
    raised("add 1, 2");
    clear();
    dDiv(ONE, THREE);
    raised("div 1, 3");
    clear();
    dDiv(ONE, ZERO);
    raised("div 1, 0");
    clear();
    dDiv(ZERO, ZERO);
    raised("div 0, 0");
    clear();
    dAdd(MAXD, MAXD);
    raised("add largest, largest");
    clear();
    dMul(MIND, d(0x3FE00001UL, 0));
    raised("mul smallest normal, a half and a bit");
    clear();
    dAdd(NAN_, ONE);
    raised("add NaN, 1");
    clear();
    dAdd(d(0x7FF00000UL, 1), ONE);
    raised("add a signalling NaN, 1");
    clear();
    _d_cmpe(NAN_, ONE);
    raised("cmpe NaN, 1");
    clear();
    _d_cmp(NAN_, ONE);
    raised("cmp NaN, 1");
    clear();
    _d_dtoi(BIG);
    raised("dtoi 1e10");
    clear();
    _d_dtoi(dDiv(dItod(5), TWO));
    raised("dtoi 2.5");
    clear();
    dDiv(ONE, THREE);
    dDiv(ONE, ZERO);
    raised("div 1, 3 then 1, 0");
    _fp_set_fpscr(0xFFFFFFFFL);
    hex32(probeResult, (UInt32)_fp_get_fpscr());
    probe("raised", "all set", probeResult);
    number("round", "the mode, all set", _fp_round(flpToNearest));
    clear();

    probeEnd();
    return 0;
}
