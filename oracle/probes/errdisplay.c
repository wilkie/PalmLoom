/*
 * ErrDisplayFileLineMsg with SysReset patched, so that it returns: the
 * dialog's text pictured, the system's word of flags at 0x270 before,
 * in the patch and after, the patch's calls, and that what follows the
 * call goes on.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static UInt16 calls;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void flags(const Char *when)
{
    number("flags", when, *(volatile UInt16 *)0x270);
}

static void reset(void)
{
    calls++;
    flags("in SysReset");
    picture("in SysReset");
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    void *old;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    old = SysGetTrapAddress(sysTrapSysReset);
    number("SysSetTrapAddress", "", SysSetTrapAddress(sysTrapSysReset, reset));
    flags("before");
    pictureLater("up", 700);
    probe("pen", "tap 78 147 after 1000", "300");
    ErrDisplayFileLineMsg("Probe.c", 65535, "No such thing");
    flags("after");
    number("calls", "", calls);
    probe("pen", "tap 78 147 after 1000", "300");
    ErrDisplayFileLineMsg("", 0, "");
    number("calls", "again", calls);
    SysSetTrapAddress(sysTrapSysReset, old);
    probeEnd();
    return 0;
}
