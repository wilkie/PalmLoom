/*
 * A tap outside a modal form: in Mail, the host taps the ROM's Welcome
 * message, then Reply, which shows Reply Options; taps its title bar's
 * left, above the dialog, and on the message above it, none of which
 * does anything; then Cancel, and Applications. Pictured after each,
 * screens by hash only.
 */
#define PICTURE_LATER
#define PROBE_PICTURES
#include "probe.h"
#include "picture.h"

static void ask(Int16 x, Int16 y, Int32 after)
{
    Char args[40];
    Char *p;

    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    if (after) {
        StrCopy(p, " after ");
        probeNumber(p + 7, after);
    }
    probeNumber(probeResult, 200);
    probe("pen", args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    LocalID app;
    UInt32 result = 0;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    if (!cmdPBP && launchFlags == 0xFFFF)
        picture("never");
    app = DmFindDatabase(0, "Mail");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(31, 24, 1500);
    pictureLater("message", 2000);
    ask(72, 150, 2100);
    pictureLater("reply", 2600);
    ask(6, 12, 2700);
    pictureLater("title", 3200);
    ask(18, 84, 3300);
    pictureLater("above", 4200);
    ask(68, 146, 4500);
    pictureLater("cancel", 5400);
    ask(14, 175, 5700);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    probeEnd();
    return 0;
}
