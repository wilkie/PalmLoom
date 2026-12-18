/*
 * The Calculator, the ROM's, given a seeded run of 45 taps and strokes
 * over its screen and the writing area (seed c3), each stroke given time
 * to end before the next step, then Applications. Pictured once midway
 * and at the end.
 */
#define PICTURE_LATER
#include "probe.h"
#include "picture.h"


static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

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
    app = DmFindDatabase(0, "Calculator");
    if (!app) {
        probeEnd();
        return 0;
    }
    ask(27, 116, 1500);
    ask(144, 96, 2100);
    ask(33, 214, 3000);
    ask(141, 104, 3900);
    ask(66, 55, 4800);
    ask(109, 116, 5200);
    ask(143, 80, 5600);
    ask(81, 92, 6200);
    ask(84, 8, 7100);
    ask(113, 70, 8000);
    ask(137, 128, 8900);
    ask(9, 132, 9800);
    ask(86, 111, 10200);
    ask(40, 140, 10800);
    ask(50, 19, 11700);
    ask(55, 114, 12300);
    stroke("30,190 70,190", 12900);
    stroke("50,172 50,208", 14800);
    ask(70, 47, 16900);
    ask(55, 155, 17800);
    ask(14, 119, 18400);
    ask(123, 57, 19000);
    ask(14, 200, 19600);
    ask(89, 128, 20200);
    ask(150, 135, 20800);
    stroke("40,208 40,170 70,208 70,170", 21400);
    ask(27, 151, 23800);
    ask(4, 140, 24400);
    ask(24, 101, 24800);
    stroke("40,208 40,170 70,208 70,170", 25700);
    ask(94, 135, 27600);
    stroke("40,208 40,170 70,208 70,170", 28000);
    ask(50, 30, 30400);
    ask(78, 146, 31300);
    stroke("100,172 100,208", 31900);
    ask(102, 54, 34300);
    ask(108, 53, 34900);
    ask(11, 110, 35300);
    ask(147, 86, 36200);
    stroke("70,190 30,190", 37100);
    stroke("70,190 30,190", 39200);
    stroke("40,208 40,170 70,208 70,170", 41100);
    ask(70, 147, 43000);
    stroke("100,172 100,208", 43600);
    ask(50, 190, 46000);
    ask(14, 175, 47500);
    pictureLater("mid", 9500);
    number("launched", "", SysAppLaunch(0, app, sysAppLaunchFlagNewGlobals, sysAppLaunchCmdNormalLaunch, 0, &result));
    picture("end");
    probeEnd();
    return 0;
}
