/*
 * What the floating-point calls raise of a NaN compared, what the corrected
 * ones make of an answer just at their limit, and what the resource
 * semaphores answer used out of turn.
 *
 * * `raised`: the flags after _d_cmp, _d_cmpe and each predicate of a NaN
 *   and one, cleared before.
 * * `corrected`: one less a thousandth-odd short of it, whose answer is
 *   2^-10, to 8, 9, 10, 11 and 12 powers of two; one and a half times that;
 *   and of two both one and over, both less, and turned about; and
 *   2^-49 and 2^-50 to 0, which is 48.
 * * `semaphore`: reserved again by the task that has it, with ten
 *   milliseconds to wait, and released once; another deleted while
 *   reserved. (Released while free, or deleted twice, the device stops.)
 */

#include "probe.h"
#include <FloatMgr.h>

void correctedAddInto(FlpDouble *, FlpDouble, FlpDouble, Int16) FLOAT_TRAP(sysFloatCorrectedAdd);

static FlpDouble d(UInt32 high, UInt32 low)
{
    FlpDouble x;

    x.high = (Int32)high;
    x.low = (Int32)low;
    return x;
}

#define ONE d(0x3FF00000UL, 0)
#define TWO d(0x40000000UL, 0)
#define NAN_ d(0x7FF80000UL, 0)

static Char *hex32(Char *out, UInt32 value)
{
    UInt8 bytes[4];

    bytes[0] = (UInt8)(value >> 24);
    bytes[1] = (UInt8)(value >> 16);
    bytes[2] = (UInt8)(value >> 8);
    bytes[3] = (UInt8)value;
    return probeHex(out, bytes, 4);
}

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void raised(const Char *args, Int32 answer)
{
    Int32 flags = _fp_get_fpscr();

    hex32(probeResult, (UInt32) flags);
    probe("raised", args, probeResult);
    number("answered", args, answer);
    _fp_set_fpscr(0);
}

/* The lower half of the second operand. */
static UInt32 low;

static void corrected(const Char *args, UInt32 a, UInt32 b, Int16 most)
{
    FlpDouble r;
    FlpCompDouble c;
    Char *p = probeArgs;

    correctedAddInto(&r, d(a, 0), d(b, low), most);
    c.fd = r;
    StrCopy(p, args);
    p += StrLen(p);
    *p++ = ' ';
    probeNumber(p, most);
    hex32(hex32(probeResult, c.ul[0]), c.ul[1]);
    probe("corrected", probeArgs, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt32 one = 0, two = 0;
    Int16 most;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    _fp_set_fpscr(0);
    raised("cmp NaN, 1", _d_cmp(NAN_, ONE));
    raised("cmpe NaN, 1", _d_cmpe(NAN_, ONE));
    raised("feq NaN, 1", _d_feq(NAN_, ONE));
    raised("fne NaN, 1", _d_fne(NAN_, ONE));
    raised("flt NaN, 1", _d_flt(NAN_, ONE));
    raised("fle NaN, 1", _d_fle(NAN_, ONE));
    raised("fgt NaN, 1", _d_fgt(NAN_, ONE));
    raised("fge NaN, 1", _d_fge(NAN_, ONE));
    raised("fun NaN, 1", _d_fun(NAN_, ONE));
    raised("for NaN, 1", _d_for(NAN_, ONE));
    raised("flt 1, 2", _d_flt(ONE, TWO));

    for (most = 8; most <= 12; most++) {
        corrected("2^-10,", 0x3FF00000UL, 0xBFEFF800UL, most);
        corrected("1.5 2^-10,", 0x3FF00000UL, 0xBFEFF400UL, most);
        corrected("2^-10 of ones,", 0x3FF00400UL, 0xBFF00000UL, most);
        corrected("2^-10 of less,", 0x3FEFF800UL, 0xBFEFF000UL, most);
        corrected("2^-10, turned,", 0xBFEFF800UL, 0x3FF00000UL, most);
    }

    low = 0xFFFFFFF0UL; /* The answer 2^-49. */
    corrected("2^-49, most", 0x3FF00000UL, 0xBFEFFFFFUL, 0);
    corrected("2^-49, most", 0x3FF00000UL, 0xBFEFFFFFUL, 47);
    low = 0xFFFFFFF8UL; /* 2^-50. */
    corrected("2^-50, most", 0x3FF00000UL, 0xBFEFFFFFUL, 0);
    corrected("2^-50, most", 0x3FF00000UL, 0xBFEFFFFFUL, 49);

    SysResSemaphoreCreate(&one, 0);
    SysResSemaphoreCreate(&two, 0);
    number("semaphore", "reserved", SysResSemaphoreReserve(one, 0, -1));
    number("semaphore", "reserved again", SysResSemaphoreReserve(one, 10, 0));
    number("semaphore", "released", SysResSemaphoreRelease(one));
    number("semaphore", "deleted", SysResSemaphoreDelete(one));
    number("semaphore", "two reserved", SysResSemaphoreReserve(two, 0, -1));
    number("semaphore", "two deleted while reserved", SysResSemaphoreDelete(two));
    probeEnd();
    return 0;
}
