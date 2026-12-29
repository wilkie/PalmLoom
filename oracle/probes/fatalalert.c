/*
 * SysFatalAlert: its answer, the font and whether the draw window is the
 * display after, and its dialog pictured, of a short text, one of several
 * lines, one with line breaks, one with a word too long for a line, and
 * none. Its button tapped; tapped after a tap beside it; and tapped after
 * the pen came down on it and lifted off it. Then the events the taps left.
 * The retail ROM's dialog; the debug one's has more in it.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void stroke(const Char *points, Int32 after)
{
    Char args[80];

    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after ");
    probeNumber(args + StrLen(args), after);
    probe("pen", args, "300");
}

static void fatal(const Char *name, const Char *text)
{
    FontID font = FntSetFont(largeFont);

    number("SysFatalAlert", name, SysFatalAlert(text));
    number("font", name, FntGetFont());
    number("draws in the display", name, WinGetDrawWindow() == WinGetDisplayWindow());
    picture(name);
    FntSetFont(font);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    for (i = 0; i < 160; i += 3)
        WinDrawLine(0, i, 159, i);
    pictureLater("short, up", 700);
    probe("pen", "tap 70 146 after 1000", "300");
    fatal("short", "Probe.c, Line:42, Out of luck");
    pictureLater("long, up", 700);
    probe("pen", "tap 20 146 after 1000", "300");
    pictureLater("long, beside", 1700);
    probe("pen", "tap 57 144 after 2000", "300");
    fatal("long", "A text of more words than there is room for in one line of the dialog, or in two lines, or three");
    pictureLater("breaks, up", 700);
    stroke("70,146 20,100", 1000);
    pictureLater("breaks, off it", 3500);
    probe("pen", "tap 98 149 after 4000", "300");
    fatal("breaks", "One\nTwo\n\nFour ");
    pictureLater("word, up", 700);
    probe("pen", "tap 70 146 after 1000", "300");
    fatal("word", "Awordlongerthanthereisroomforinonelineofthedialog and another");
    pictureLater("none, up", 700);
    probe("pen", "tap 70 146 after 1000", "300");
    fatal("none", "");
    for (i = 0; i < 18; i++) {
        EventType event;
        Char args[12], *p;

        EvtGetEvent(&event, 10);
        probeNumber(args, i);
        p = probeNumber(probeResult, event.eType);
        if (event.eType) {
            *p++ = ' ';
            p = probeNumber(p, event.penDown);
            *p++ = ' ';
            p = probeNumber(p, event.screenX);
            *p++ = ' ';
            p = probeNumber(p, event.screenY);
            if (event.eType == penUpEvent) {
                *p++ = ' ';
                probeHex(p, (UInt8 *)&event.data, 8);
            }
        }
        probe("event", args, probeResult);
    }
    probeEnd();
    return 0;
}
