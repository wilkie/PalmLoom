/*
 * The pen on an alert's message, a field that cannot be edited: the pen
 * dragged along its first line, pictured; down from it to the last,
 * pictured; a tap on the text, pictured; a drag out of the field above it,
 * pictured; an i written, pictured. Then its buttons: the first dragged off
 * to nothing, and to the second, pictured; and the last tapped, the answer
 * recorded. Screens by hash only.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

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
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();

    pictureLater("alert", 700);
    stroke("40,81 70,81 100,81", 1000);
    pictureLater("along", 2600);
    stroke("60,81 60,125 60,125", 3200);
    pictureLater("down", 4800);
    probe("pen", "tap 70 81 after 5400", "200");
    pictureLater("tapped", 6200);
    stroke("90,125 90,81 90,20", 6800);
    pictureLater("above", 8400);
    stroke("50,172 50,208", 9000);
    pictureLater("written", 10600);
    stroke("20,146 20,130 20,125", 11200);
    pictureLater("off", 12800);
    stroke("20,146 40,146 65,146", 13400);
    pictureLater("across", 15000);
    probe("pen", "tap 105 146 after 15600", "200");
    probeNumber(probeResult, FrmAlert(1400));
    probe("answer", "", probeResult);
    picture("after");
    probeEnd();
    return 0;
}
