/*
 * When a dialog's insertion point turns after it opens, which tells how
 * long FrmDoDialog takes to draw it: Security's password dialog, pictured
 * before its first turn, after it, and after the second; Cancel, and again.
 * Screens by hash only.
 */

#define PICTURE_LATER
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

    app = DmFindDatabase(0, "Security");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(133, 63, 1500);
    pictureLater("lit", 2330);
    pictureLater("turned off", 2450);
    pictureLater("lit again", 3000);
    ask(65, 147, 3600);
    pictureLater("cancelled", 4600);
    ask(133, 63, 5200);
    pictureLater("second lit", 6030);
    pictureLater("second turned off", 6150);
    ask(65, 147, 6900);
    ask(14, 175, 8000);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                 sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
