/*
 * The Tips dialog given a text of several pages: over a form of its own,
 * FrmHelp of forty-five numbered lines, pictured; the lower arrow tapped,
 * pictured; held, pictured as it is held and after; the upper arrow
 * dragged off and back, pictured after; the scroll button pressed up,
 * pictured, and down, pictured; a return written, pictured; a backspace,
 * pictured; the upper arrow held, pictured; Done. Then the screen. The
 * form and the text are in tipspages.rcp.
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
    Char args[240];

    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after ");
    probeNumber(args + StrLen(args), after);
    probe("pen", args, "1000");
}


UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1700);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    pictureLater("tips", 1500);
    ask(148, 153, 2000);
    pictureLater("page", 3200);
    stroke("148,153 148,153 148,153", 3800);
    pictureLater("held", 3980);
    pictureLater("held after", 5800);
    stroke("148,147 80,100 148,147", 6400);
    pictureLater("off and back", 8400);
    probe("button", "press down after 9000", "200");
    pictureLater("button down", 10000);
    probe("button", "press up after 10600", "200");
    pictureLater("button up", 11600);
    stroke("64,172 36,208", 12200);
    pictureLater("return", 13900);
    stroke("65,190 35,190", 14500);
    pictureLater("backspace", 16200);
    stroke("148,147 148,147 148,147", 16800);
    pictureLater("held up", 18800);
    ask(20, 147, 19400);
    FrmHelp(1712);
    picture("after");
    probeEnd();
    return 0;
}
