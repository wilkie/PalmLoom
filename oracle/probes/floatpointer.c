/*
 * What A0 is after each floating-point routine that answers a double
 * through a pointer: whether it is that pointer, as CodeWarrior's code,
 * reading the answer through it, takes it to be. Specials too: NaN,
 * nought and infinity, which a routine may answer another way.
 */

#include "probe.h"
#include <FloatMgr.h>

#define TO(name, sel) FlpDouble *name(FlpDouble *, FlpDouble, FlpDouble) FLOAT_EM_TRAP(sel)
TO(dAdd, sysFloatEm_d_add);
TO(dSub, sysFloatEm_d_sub);
TO(dMul, sysFloatEm_d_mul);
TO(dDiv, sysFloatEm_d_div);
FlpDouble *dNeg(FlpDouble *, FlpDouble) FLOAT_EM_TRAP(sysFloatEm_d_neg);
FlpDouble *dItod(FlpDouble *, Int32) FLOAT_EM_TRAP(sysFloatEm_d_itod);
FlpDouble *dUtod(FlpDouble *, UInt32) FLOAT_EM_TRAP(sysFloatEm_d_utod);
FlpDouble *fFtod(FlpDouble *, FlpFloat) FLOAT_EM_TRAP(sysFloatEm_f_ftod);
FlpDouble *atofTo(FlpDouble *, const Char *) FLOAT_TRAP(sysFloatAToF);
FlpDouble *addTo(FlpDouble *, FlpDouble, FlpDouble, Int16) FLOAT_TRAP(sysFloatCorrectedAdd);
FlpDouble *subTo(FlpDouble *, FlpDouble, FlpDouble, Int16) FLOAT_TRAP(sysFloatCorrectedSub);

static FlpDouble r;

static void is(const Char *name, const Char *of, FlpDouble *answered)
{
    probeNumber(probeResult, answered == &r);
    probe(name, of, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char *const names[] = {"one", "nought", "infinity", "NaN"};
    static const UInt32 highs[] = {0x3FF00000UL, 0, 0x7FF00000UL, 0x7FF80000UL};
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    for (i = 0; i < 4; i++) {
        FlpDouble a, b;

        a.high = (Int32)highs[i];
        a.low = 0;
        b.high = 0x40080000L;
        b.low = 0;
        is("add", names[i], dAdd(&r, a, b));
        is("sub", names[i], dSub(&r, a, b));
        is("mul", names[i], dMul(&r, a, b));
        is("div", names[i], dDiv(&r, a, b));
        is("div by", names[i], dDiv(&r, b, a));
        is("neg", names[i], dNeg(&r, a));
        is("corrected add", names[i], addTo(&r, a, b, 2));
        is("corrected sub", names[i], subTo(&r, a, b, 2));
    }
    is("itod", "5", dItod(&r, 5));
    is("itod", "0", dItod(&r, 0));
    is("itod", "-5", dItod(&r, -5));
    is("utod", "5", dUtod(&r, 5));
    is("utod", "0", dUtod(&r, 0));
    is("ftod", "one", fFtod(&r, 0x3F800000L));
    is("ftod", "nought", fFtod(&r, 0));
    is("atof", "12.5", atofTo(&r, "12.5"));
    is("atof", "nothing", atofTo(&r, ""));
    probeEnd();
    return 0;
}
