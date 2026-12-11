/*
 * The password changed and taken away: PwdSet with none set, then over
 * it with the right old password and with a wrong one, each followed by
 * PwdExists and PwdVerify of the old and the new; PwdVerify of the
 * password in capitals and of another; PwdSet of an empty new password,
 * then with none new, each followed by PwdExists and PwdVerify of the
 * empty string. None is left set.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

#define state(when, a, b)                                             \
    do {                                                              \
        number("PwdExists", when, PwdExists());                       \
        number("PwdVerify", when " " a, PwdVerify(a));                \
        number("PwdVerify", when " " b, PwdVerify(b));                \
    } while (0)

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    number("PwdExists", "start", PwdExists());
    PwdSet(NULL, "abc");
    state("set", "abc", "def");
    PwdSet("abc", "def");
    state("changed", "abc", "def");
    PwdSet("xyz", "ghi");
    state("wrong old", "def", "ghi");
    number("PwdVerify", "capitals DEF", PwdVerify("DEF"));
    number("PwdVerify", "other", PwdVerify("zzz"));
    PwdSet("def", "");
    state("empty new", "", "def");
    PwdSet(NULL, "abc");
    state("set again", "abc", "");
    PwdSet("abc", NULL);
    state("none new", "", "abc");
    if (PwdExists())
        PwdSet("abc", "");
    number("PwdExists", "end", PwdExists());
    probeEnd();
    return 0;
}
