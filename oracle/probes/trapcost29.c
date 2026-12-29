/*
 * As trapcost, of the floating-point arithmetic, 3,000 of each: a double
 * added, taken away, multiplied, divided and compared, of whole numbers,
 * of fractions with every bit used, of one of each, of nought, and of
 * two far apart; between doubles and integers, small and large; turned
 * over; and of single floats the same. A loop of nothing for the loop's
 * own time.
 */

#include "probe.h"
#include <FloatMgr.h>

#define TIMES 3000

#define TO(name, sel) FlpDouble *name(FlpDouble *, FlpDouble, FlpDouble) FLOAT_EM_TRAP(sel)
TO(dAdd, sysFloatEm_d_add);
TO(dSub, sysFloatEm_d_sub);
TO(dMul, sysFloatEm_d_mul);
TO(dDiv, sysFloatEm_d_div);
FlpDouble *dNeg(FlpDouble *, FlpDouble) FLOAT_EM_TRAP(sysFloatEm_d_neg);
FlpDouble *dItod(FlpDouble *, Int32) FLOAT_EM_TRAP(sysFloatEm_d_itod);
FlpDouble *dFtod(FlpDouble *, FlpFloat) FLOAT_EM_TRAP(sysFloatEm_f_ftod);

static FlpDouble r;
static volatile Int32 sink;

static void wait(void)
{
    UInt32 before = TimGetTicks();

    while (TimGetTicks() == before)
        ;
}

#define TIME(function, name, call)                                            \
    do {                                                                      \
        UInt32 before;                                                        \
        Int16 i;                                                              \
        wait();                                                               \
        before = TimGetTicks();                                               \
        for (i = 0; i < TIMES; i++)                                           \
            call;                                                             \
        probeNumber(probeResult, (Int32)(TimGetTicks() - before));            \
        probe(function, name, probeResult);                                   \
    } while (0)

static void doubles(const Char *name, UInt32 ah, UInt32 al, UInt32 bh, UInt32 bl)
{
    FlpDouble a, b;

    a.high = (Int32)ah;
    a.low = (Int32)al;
    b.high = (Int32)bh;
    b.low = (Int32)bl;
    TIME("d_add", name, dAdd(&r, a, b));
    TIME("d_sub", name, dSub(&r, a, b));
    TIME("d_mul", name, dMul(&r, a, b));
    TIME("d_div", name, dDiv(&r, a, b));
    TIME("d_flt", name, sink = _d_flt(a, b));
}

static void floats(const Char *name, FlpFloat a, FlpFloat b)
{
    TIME("f_add", name, sink = _f_add(a, b));
    TIME("f_sub", name, sink = _f_sub(a, b));
    TIME("f_mul", name, sink = _f_mul(a, b));
    TIME("f_div", name, sink = _f_div(a, b));
    TIME("f_flt", name, sink = _f_flt(a, b));
}

static void one(const Char *name, UInt32 h, UInt32 l)
{
    FlpDouble a;

    a.high = (Int32)h;
    a.low = (Int32)l;
    TIME("d_dtoi", name, sink = _d_dtoi(a));
    TIME("d_dtof", name, sink = _d_dtof(a));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FlpDouble a;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    TIME("nothing", "", sink = i);
    doubles("3, 5", 0x40080000UL, 0, 0x40140000UL, 0);
    doubles("pi, a third", 0x400921FBUL, 0x54442D18UL, 0x3FD55555UL, 0x55555555UL);
    doubles("a third, 5", 0x3FD55555UL, 0x55555555UL, 0x40140000UL, 0);
    doubles("0, pi", 0, 0, 0x400921FBUL, 0x54442D18UL);
    doubles("pi, 1e-9", 0x400921FBUL, 0x54442D18UL, 0x3E112E0BUL, 0xE826D695UL);
    doubles("pi, -pi's next", 0x400921FBUL, 0x54442D18UL, 0xC00921FBUL, 0x54442D19UL);
    floats("3, 5", 0x40400000L, 0x40A00000L);
    floats("pi, a third", 0x40490FDBL, 0x3EAAAAABL);
    floats("0, pi", 0, 0x40490FDBL);
    one("3", 0x40080000UL, 0);
    one("pi", 0x400921FBUL, 0x54442D18UL);
    one("1000000.5", 0x412E8481UL, 0);
    TIME("d_itod", "3", dItod(&r, 3));
    TIME("d_itod", "1000000", dItod(&r, 1000000L));
    TIME("d_itod", "-3", dItod(&r, -3));
    TIME("d_itod", "0", dItod(&r, 0));
    a.high = 0x400921FBL;
    a.low = 0x54442D18L;
    TIME("d_neg", "pi", dNeg(&r, a));
    TIME("f_ftod", "pi", dFtod(&r, 0x40490FDBL));
    TIME("f_itof", "1000", sink = _f_itof(1000));
    TIME("f_ftoi", "pi", sink = _f_ftoi(0x40490FDBL));
    probeEnd();
    return 0;
}
