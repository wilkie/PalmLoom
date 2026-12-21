/*
 * WinClipRectangle of rectangles wholly outside the clip: the display's
 * clip set to 20,30 100 by 50, then rectangles left of it, right, above,
 * below, beyond a corner, touching its edges from outside, of no size
 * inside it, and of a negative size, each read back as left, top, width
 * and height.
 */

#include "probe.h"

static const Int16 rects[][4] = {
    { 0, 40, 10, 10 },     /* left */
    { 130, 40, 10, 10 },   /* right */
    { 40, 0, 10, 10 },     /* above */
    { 40, 90, 10, 10 },    /* below */
    { 0, 0, 10, 10 },      /* beyond the top left corner */
    { 130, 90, 10, 10 },   /* beyond the bottom right corner */
    { 10, 40, 10, 10 },    /* touching the left edge */
    { 120, 40, 10, 10 },   /* touching the right edge */
    { 40, 20, 10, 10 },    /* touching the top edge */
    { 40, 80, 10, 10 },    /* touching the bottom edge */
    { 40, 40, 0, 10 },     /* no width, inside */
    { 40, 40, 10, 0 },     /* no height, inside */
    { 40, 40, -5, 10 },    /* a negative width */
    { 0, 0, 160, 160 },    /* the display, over it */
};
#define RECTS (sizeof rects / sizeof rects[0])

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    RectangleType clip, r;
    Char args[16], *p;
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    RctSetRectangle(&clip, 20, 30, 100, 50);
    WinSetClip(&clip);
    for (i = 0; i < RECTS; i++) {
        RctSetRectangle(&r, rects[i][0], rects[i][1], rects[i][2], rects[i][3]);
        WinClipRectangle(&r);
        StrCopy(args, "rect ");
        probeNumber(args + 5, i);
        p = probeNumber(probeResult, r.topLeft.x);
        *p++ = ' ';
        p = probeNumber(p, r.topLeft.y);
        *p++ = ' ';
        p = probeNumber(p, r.extent.x);
        *p++ = ' ';
        probeNumber(p, r.extent.y);
        probe("clipped", args, probeResult);
    }
    WinResetClip();

    probeEnd();
    return 0;
}
