/*
 * A form's title's "i", the form its program's own and not a dialog of
 * FrmDoDialog's: Expense's Show Options, its "i" tapped, pictured, Done,
 * pictured, the "i" again, and Applications tapped in the Tips. Screens by
 * hash only.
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

    app = DmFindDatabase(0, "Expense");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(100, 152, 1500);
    pictureLater("options", 2500);
    ask(150, 59, 3100);
    pictureLater("tips", 4300);
    ask(25, 147, 4900);
    pictureLater("back", 5900);
    ask(150, 59, 6500);
    pictureLater("tips again", 7700);
    ask(14, 175, 8300);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                 sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
