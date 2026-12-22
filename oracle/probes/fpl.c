/*
 * The Palm OS 1.0 floating point calls, kept in 3.0 for old programs, as
 * Cannon calls them: a FloatType (a 32-bit mantissa, a 16-bit exponent, a
 * byte's sign, a byte unused) returned through a pointer the caller
 * passes first. FplInit; longs made floats; the four operations on them;
 * floats made longs and unsigned longs; FplFree. Each float recorded as
 * its first seven bytes: the eighth, after the sign, is what the system
 * leaves there, other from call to call.
 *
 * Then `pair N`: two floats, each a long divided by another, of a
 * sequence the probe makes; their product, sum, difference and quotient,
 * and those made longs. Then the edges: a quotient of two negatives;
 * sums and differences of floats whose exponents are more than 31 apart;
 * infinity, as a quotient by nought makes it, in each operation; and
 * floats made here, their mantissa and exponent chosen, made longs about
 * the shifts of 15, 16 and 17 and an exponent of nought. FplInit again,
 * and FplFree twice.
 */

#include "probe.h"

typedef struct {
    UInt32 man;
    Int16 exp;
    Int8 sign;
    Int8 unused;
} Fpl;

Err FplInit(void) SYS_TRAP(sysTrapFplInit);
void FplFree(void) SYS_TRAP(sysTrapFplFree);
void FplLong(Fpl *result, Int32 x) SYS_TRAP(sysTrapFplLongToFloat);
Int32 FplToLong(Fpl f) SYS_TRAP(sysTrapFplFloatToLong);
UInt32 FplToULong(Fpl f) SYS_TRAP(sysTrapFplFloatToULong);
void FplMulP(Fpl *result, Fpl a, Fpl b) SYS_TRAP(sysTrapFplMul);
void FplAddP(Fpl *result, Fpl a, Fpl b) SYS_TRAP(sysTrapFplAdd);
void FplSubP(Fpl *result, Fpl a, Fpl b) SYS_TRAP(sysTrapFplSub);
void FplDivP(Fpl *result, Fpl a, Fpl b) SYS_TRAP(sysTrapFplDiv);

static void hex(Char *p, const UInt8 *bytes, Int16 count)
{
    Int16 i;
    for (i = 0; i < count; i++) {
        *p++ = "0123456789ABCDEF"[bytes[i] >> 4];
        *p++ = "0123456789ABCDEF"[bytes[i] & 15];
    }
    *p = 0;
}

static void show(const Char *args, Fpl f)
{
    hex(probeResult, (const UInt8 *) &f, 7);
    probe("float", args, probeResult);
}

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static Fpl of(Int32 x)
{
    Fpl f;
    MemSet(&f, sizeof f, 0x55);
    FplLong(&f, x);
    return f;
}

static UInt32 seed = 12345;

static Int32 next(void)
{
    Int32 n;
    seed = seed * 1103515245UL + 12345UL;
    n = (Int32) (seed >> 8) & 0xFFFFF;
    switch ((seed >> 4) & 3) {
    case 0:
        return n & 0xFF;
    case 1:
        return -(n & 0xFFF);
    case 2:
        return n;
    default:
        return (n << 11) | (n & 0x7FF);
    }
}

static Int32 nonzero(void)
{
    Int32 n = next();
    return n ? n : 7;
}

static void one(const Char *what, Int16 i, Fpl f, Boolean asLong)
{
    Char args[24];
    StrCopy(args, what);
    StrCat(args, " ");
    probeNumber(args + StrLen(args), i);
    show(args, f);
    if (asLong)
        number("long", args, FplToLong(f));
}

static void pairs(void)
{
    Int16 i;
    Fpl a, b, r;

    for (i = 0; i < 48; i++) {
        FplDivP(&a, of(next()), of(nonzero()));
        FplDivP(&b, of(next()), of(nonzero()));
        one("a", i, a, true);
        one("b", i, b, false);
        FplMulP(&r, a, b);
        one("mul", i, r, true);
        FplAddP(&r, a, b);
        one("add", i, r, true);
        FplSubP(&r, a, b);
        one("sub", i, r, true);
        if (b.man != 0) {
            FplDivP(&r, a, b);
            one("div", i, r, true);
        }
    }
}

static Fpl made(UInt32 man, Int16 exp, Int8 sign)
{
    Fpl f;
    f.man = man;
    f.exp = exp;
    f.sign = sign;
    f.unused = 0;
    return f;
}

static void edges(void)
{
    Fpl r, big, inf, three, one;
    Int16 e;
    Char args[24];
    static const UInt32 mans[] = {0x80000000UL, 0xC0000000UL, 0x80007FFFUL, 0x80008000UL, 0xFFFFFFFFUL};
    Int16 m;

    three = of(3);
    one = of(1);
    FplDivP(&r, of(-10), of(-3));
    show("-10/-3", r);
    FplMulP(&big, of(0x40000000), of(0x40000000));
    show("big", big);
    FplSubP(&r, one, big);
    show("1-big", r);
    FplSubP(&r, big, one);
    show("big-1", r);
    FplAddP(&r, one, big);
    show("1+big", r);
    FplAddP(&r, big, one);
    show("big+1", r);
    FplSubP(&r, of(0), three);
    show("0-3", r);
    FplSubP(&r, three, of(0));
    show("3-0", r);
    FplAddP(&r, of(0), three);
    show("0+3", r);
    FplMulP(&r, of(0), three);
    show("0*3", r);
    FplMulP(&r, three, of(0));
    show("3*0", r);
    FplDivP(&r, of(0), three);
    show("0/3", r);
    FplDivP(&inf, three, of(0));
    show("inf", inf);
    FplDivP(&r, of(-3), of(0));
    show("-3/0", r);
    FplMulP(&r, inf, of(-3));
    show("inf*-3", r);
    FplMulP(&r, of(-3), inf);
    show("-3*inf", r);
    FplAddP(&r, inf, three);
    show("inf+3", r);
    FplAddP(&r, three, inf);
    show("3+inf", r);
    FplSubP(&r, inf, three);
    show("inf-3", r);
    FplSubP(&r, three, inf);
    show("3-inf", r);
    FplDivP(&r, inf, three);
    show("inf/3", r);
    FplDivP(&r, three, inf);
    show("3/inf", r);
    number("long", "inf", FplToLong(inf));
    number("long", "min", FplToLong(of((Int32) 0x80000000)));
    number("ulong", "min", (Int32) FplToULong(of((Int32) 0x80000000)));
    for (m = 0; m < 5; m++) {
        for (e = -33; e <= 1; e++) {
            if (e > -30 && e < -18 && e != -24)
                continue;
            StrIToH(args, mans[m]);
            StrCat(args, " ");
            probeNumber(args + StrLen(args), e);
            number("made", args, FplToLong(made(mans[m], e, -1)));
        }
    }
    number("FplInit", "again", FplInit());
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    Fpl ten, three, one, r, big;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    number("FplInit", "", FplInit());
    show("0", of(0));
    show("1", of(1));
    show("-1", of(-1));
    show("10", of(10));
    show("3", of(3));
    show("1000", of(1000));
    show("max", of(0x7FFFFFFF));
    show("min", of((Int32) 0x80000000));

    ten = of(10);
    three = of(3);
    one = of(1);
    FplMulP(&r, ten, three);
    show("10*3", r);
    FplAddP(&r, ten, three);
    show("10+3", r);
    FplSubP(&r, ten, three);
    show("10-3", r);
    FplSubP(&r, three, ten);
    show("3-10", r);
    FplSubP(&r, ten, ten);
    show("10-10", r);
    FplDivP(&r, ten, three);
    show("10/3", r);
    number("long", "10/3", FplToLong(r));
    FplDivP(&r, one, three);
    show("1/3", r);
    FplMulP(&r, r, three);
    show("1/3*3", r);
    number("long", "1/3*3", FplToLong(r));
    FplDivP(&r, of(2), three);
    number("long", "2/3", FplToLong(r));
    FplDivP(&r, of(-10), three);
    show("-10/3", r);
    number("long", "-10/3", FplToLong(r));
    FplDivP(&r, of(-2), three);
    number("long", "-2/3", FplToLong(r));
    number("ulong", "-1", (Int32) FplToULong(of(-1)));
    number("ulong", "10", (Int32) FplToULong(ten));
    FplDivP(&r, ten, of(0));
    show("10/0", r);
    big = of(0x7FFFFFFF);
    FplMulP(&r, big, big);
    show("max*max", r);
    number("long", "max*max", FplToLong(r));
    FplAddP(&r, big, big);
    number("long", "max+max", FplToLong(r));
    pairs();
    edges();
    FplFree();
    FplFree();

    probeEnd();
    return 0;
}
