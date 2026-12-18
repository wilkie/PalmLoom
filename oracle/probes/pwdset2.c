/*
 * PwdSet in the cases pwdset leaves: with no password set, an empty new
 * one, and an old one given that is not; then, a password set, a new one
 * with the old NULL. After each, PwdExists and PwdVerify of each password
 * given so far.
 */

#include "probe.h"

static void after(const Char *args)
{
    Char result[40], *p;

    p = probeNumber(result, PwdExists());
    *p++ = ' ';
    p = probeNumber(p, PwdVerify("abc"));
    *p++ = ' ';
    p = probeNumber(p, PwdVerify("xyz"));
    *p++ = ' ';
    probeNumber(p, PwdVerify("wrong"));
    probe("after", args, result);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    after("start");
    PwdSet(NULL, "");
    after("none, empty new");
    PwdSet("wrong", "abc");
    after("none, an old given");
    if (!PwdExists())
        PwdSet(NULL, "abc");
    after("abc set");
    PwdSet(NULL, "xyz");
    after("over abc, old NULL");
    probeEnd();
    return 0;
}
