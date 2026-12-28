/*
 * The Date Book's event a line longer than the day view has room for: 3:00,
 * 4:00 and 5:00 tapped in turn and an i written in each, then 2:00, and an
 * i, pictured; a linefeed, pictured, for which the view leaves out empty
 * hours before the event, whose row moves up; an i, pictured; two
 * backspaces, pictured; then Applications. Screens by hash only.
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

static void stroke(const Char *points, Int32 after)
{
    Char args[80];

    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after ");
    probeNumber(args + StrLen(args), after);
    probe("pen", args, "1000");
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

    app = DmFindDatabase(0, "Date Book");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(80, 101, 1500);
    stroke("50,172 50,208", 2300);
    ask(80, 112, 3800);
    stroke("50,172 50,208", 4600);
    ask(80, 123, 6100);
    stroke("50,172 50,208", 6900);
    ask(80, 90, 8400);
    stroke("50,172 50,208", 9200);
    pictureLater("i", 10700);
    stroke("64,172 36,208", 11300);
    pictureLater("linefeed", 12800);
    stroke("50,172 50,208", 13400);
    pictureLater("second line", 14900);
    stroke("70,190 30,190", 15500);
    stroke("70,190 30,190", 16700);
    pictureLater("joined", 18200);
    ask(14, 175, 18800);
    SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals,
                 sysAppLaunchCmdNormalLaunch, 0, &result);
    picture("after");
    probeEnd();
    return 0;
}
