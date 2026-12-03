/*
 * The Rectangle functions, at their edges. The counterpart of WinLoom's and
 * MacLoom's rectops, which ask USER and QuickDraw the same questions.
 *
 * BUILT, AND NOT YET RUN (probe.h).
 *
 * A Palm rectangle is a corner and an extent, not two corners. Each record
 * is one call: its answer (or 0 where it has none), then the rectangle it
 * left, as `x:y:width:height`.
 *
 * * `set`: `RctSetRectangle`, ordinary, empty, and of negative extent.
 * * `copy`: `RctCopyRectangle`.
 * * `inset`: shrunk, grown, shrunk to exactly nothing and past it. (The Mac
 *   leaves a rectangle inset past nothing as it comes out; Windows does too.
 *   Palm's extent would go negative.)
 * * `offset`: moved, and moved past 32767.
 * * `ptin`: each corner, and just outside each edge; an empty rectangle.
 * * `sect`: `RctGetIntersection`, overlapping, touching at an edge, apart,
 *   one inside the other, and with an empty rectangle; the destination
 *   filled with 7s first, to see what is written where there is no
 *   intersection.
 */

#include "probe.h"

static RectangleType make(Coord x, Coord y, Coord width, Coord height)
{
    RectangleType r;

    r.topLeft.x = x;
    r.topLeft.y = y;
    r.extent.x = width;
    r.extent.y = height;
    return r;
}

static void result(const Char *function, const Char *args, Int32 answer, const RectangleType *r)
{
    Char *p = probeNumber(probeResult, answer);

    *p++ = ',';
    p = probeNumber(p, r->topLeft.x);
    *p++ = ':';
    p = probeNumber(p, r->topLeft.y);
    *p++ = ':';
    p = probeNumber(p, r->extent.x);
    *p++ = ':';
    p = probeNumber(p, r->extent.y);
    probe(function, args, probeResult);
}

static void set(const Char *args, Coord x, Coord y, Coord width, Coord height)
{
    RectangleType r = make(7, 7, 7, 7);

    RctSetRectangle(&r, x, y, width, height);
    result("set", args, 0, &r);
}

static void inset(const Char *args, RectangleType r, Coord amount)
{
    RctInsetRectangle(&r, amount);
    result("inset", args, 0, &r);
}

static void offset(const Char *args, RectangleType r, Coord dx, Coord dy)
{
    RctOffsetRectangle(&r, dx, dy);
    result("offset", args, 0, &r);
}

static void ptin(const Char *args, Coord x, Coord y, RectangleType r)
{
    Boolean answer = RctPtInRectangle(x, y, &r);

    result("ptin", args, answer, &r);
}

static void sect(const Char *args, RectangleType a, RectangleType b)
{
    RectangleType out = make(7, 7, 7, 7);

    RctGetIntersection(&a, &b, &out);
    result("sect", args, 0, &out);
}

static void run(void)
{
    RectangleType ten = make(10, 20, 10, 10);
    RectangleType copy = make(7, 7, 7, 7);

    probeNote("set");
    set("ordinary", 10, 20, 30, 40);
    set("empty", 10, 20, 0, 0);
    set("negative extent", 10, 20, -5, -5);

    probeNote("copy");
    RctCopyRectangle(&ten, &copy);
    result("copy", "ordinary", 0, &copy);

    probeNote("inset");
    inset("by 2", ten, 2);
    inset("by -2", ten, -2);
    inset("to nothing", ten, 5);
    inset("past nothing", ten, 6);
    inset("by 0", ten, 0);

    probeNote("offset");
    offset("by 5,-5", ten, 5, -5);
    offset("past 32767", make(32760, 32760, 10, 10), 10, 10);
    offset("past -32768", make(-32760, -32760, 10, 10), -10, -10);

    probeNote("ptin");
    ptin("top left", 10, 20, ten);
    ptin("last inside", 19, 29, ten);
    ptin("right edge", 20, 25, ten);
    ptin("bottom edge", 15, 30, ten);
    ptin("left of it", 9, 25, ten);
    ptin("above it", 15, 19, ten);
    ptin("in an empty one", 10, 20, make(10, 20, 0, 0));

    probeNote("sect");
    sect("overlap", make(0, 0, 10, 10), make(5, 5, 10, 10));
    sect("touching", make(0, 0, 10, 10), make(10, 0, 10, 10));
    sect("apart", make(0, 0, 10, 10), make(20, 20, 10, 10));
    sect("inside", make(0, 0, 10, 10), make(2, 2, 3, 3));
    sect("the same", make(0, 0, 10, 10), make(0, 0, 10, 10));
    sect("with empty", make(0, 0, 10, 10), make(5, 5, 0, 0));
    sect("two empty", make(5, 5, 0, 0), make(5, 5, 0, 0));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    run();
    probeEnd();
    return 0;
}
