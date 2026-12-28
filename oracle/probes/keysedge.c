/*
 * The on-screen keyboard tapped on the lines between its keys: in a new
 * memo, the host opens the letters and taps across the line between the r
 * and the t, down across the line below the t, and across the line above
 * it, pictured; then the numbers, and across the line between the @ and the
 * ~, that below the 2 and that above it, pictured; Done, pictured; and
 * Applications, which stops it.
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
    app = DmFindDatabase(0, "Memo Pad");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(20, 152, 1500);
    ask(38, 212, 3000);
    ask(50, 86, 4400);
    ask(51, 86, 5000);
    ask(52, 86, 5600);
    ask(53, 86, 6200);
    ask(58, 89, 6800);
    ask(58, 90, 7400);
    ask(58, 91, 8000);
    ask(58, 92, 8600);
    ask(58, 93, 9200);
    ask(58, 77, 9800);
    ask(58, 78, 10400);
    ask(58, 79, 11000);
    pictureLater("letters", 11900);
    ask(75, 146, 12500);
    ask(13, 124, 14000);
    ask(14, 124, 14600);
    ask(15, 124, 15200);
    ask(16, 124, 15800);
    ask(80, 102, 16400);
    ask(80, 103, 17000);
    ask(80, 104, 17600);
    ask(80, 105, 18200);
    ask(80, 72, 18800);
    ask(80, 73, 19400);
    ask(80, 74, 20000);
    ask(80, 75, 20600);
    pictureLater("numbers", 21500);
    ask(20, 146, 22100);
    pictureLater("done", 23300);
    ask(14, 175, 23900);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
