/*
 * Bits saved and put back under clips in one window or another, among
 * drawing calls made in a pseudo-random order, seed 2: lines, rectangles,
 * frames, text, bitmaps, copies and scrolls, each in its kinds, with clips,
 * patterns, fonts and underlines, in the display, a window on it and one
 * off it. After every 8 of them the draw window's clip and pattern, what a
 * scroll said it vacated, and the screen by hash (picture.h), the window off
 * it copied there first.
 */

#include "probe.h"
#include "picture.h"
#include "alerts.h"

static WinHandle windows[3];
static RectangleType boxed, vacated;

static RectangleType *box(Coord x, Coord y, Coord w, Coord h)
{
    boxed.topLeft.x = x;
    boxed.topLeft.y = y;
    boxed.extent.x = w;
    boxed.extent.y = h;
    return &boxed;
}

static void WinDrawWindowFrameOf(UInt16 which)
{
    WinHandle was = WinSetDrawWindow(windows[which]);

    WinDrawWindowFrame();
    WinSetDrawWindow(was);
}

static __attribute__((unused)) void bitmap(UInt16 id, Coord x, Coord y)
{
    MemHandle h = DmGetResource('Tbmp', id);

    WinDrawBitmap(MemHandleLock(h), x, y);
    MemHandleUnlock(h);
    DmReleaseResource(h);
}

static __attribute__((unused)) void scroll(Coord x, Coord y, Coord w, Coord h, WinDirectionType way, Coord by)
{
    WinScrollRectangle(box(x, y, w, h), way, by, &vacated);
}

static __attribute__((unused)) void pattern(UInt32 one, UInt32 two)
{
    UInt32 bits[2];

    bits[0] = one;
    bits[1] = two;
    WinSetPattern((const CustomPatternType *)bits);
}

/* Bits of the draw window saved, all of its clip: they are put back in
 * a window at a point, under a clip of its own. */
static void saved(Coord x, Coord y, Coord w, Coord h, UInt16 to, Coord cx, Coord cy, Coord cw, Coord ch, Coord tx, Coord ty)
{
    static WinHandle bits;
    UInt16 error;

    WinResetClip();
    bits = WinSaveBits(box(x, y, w, h), &error);
    WinInvertRectangle(box(x, y, w, h), 0);
    WinSetDrawWindow(windows[to]);
    WinSetClip(box(cx, cy, cw, ch));
    /* Kept compressed, they cannot be cut on the left or above. */
    ALERTS("WinRestoreBits", "", (WinRestoreBits(bits, tx, ty), bits = 0, 0));
    if (bits)
        WinDeleteWindow(bits, false);
}

static Char *put(Char *p, const RectangleType *r)
{
    const Coord *each = (const Coord *)r;
    UInt16 i;

    for (i = 0; i < 4; i++) {
        p = probeNumber(p, each[i]);
        *p++ = ' ';
        *p = 0;
    }
    return p;
}

static void told(UInt16 n)
{
    RectangleType r;
    UInt32 bits[2];
    Char *p;
    Char name[12];

    WinGetClip(&r);
    p = put(put(probeResult, &r), &vacated);
    WinGetPattern((CustomPatternType *)bits);
    StrIToH(p, bits[0]);
    StrIToH(p + 8, bits[1]);
    StrIToA(name, n);
    probe("state", name, probeResult);
    picture(name);
}

/* The window off the display, on it, which is as it was after. */
static void behind(UInt16 n, Coord w, Coord h)
{
    WinHandle was = WinGetDrawWindow();
    WinHandle saved;
    UInt16 error;
    Char name[16];

    WinSetDrawWindow(windows[0]);
    /* What the clip leaves out is not saved, and comes back as whatever the
     * memory had. */
    WinResetClip();
    saved = WinSaveBits(box(0, 0, 160, 160), &error);
    WinEraseWindow();
    WinCopyRectangle(windows[2], windows[0], box(0, 0, w, h), 0, 0, 0);
    StrPrintF(name, "behind %d", n);
    picture(name);
    WinRestoreBits(saved, 0, 0);
    WinSetDrawWindow(was);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 error;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    alertsOpen();
    windows[0] = WinGetDisplayWindow();
    windows[1] = WinCreateWindow(box(108, 23, 47, 41), rectangleFrame, false, false, &error);
    windows[2] = WinCreateOffscreenWindow(50, 76, screenFormat, &error);
    WinSetDrawWindow(windows[2]);
    WinEraseWindow();

    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinEraseRectangleFrame(dialogFrame, box(159, 66, 55, 156));
    WinEraseLine(118, 83, 81, 107);
    WinDrawRectangleFrame(popupFrame, box(122, 30, 61, 60));
    saved(93, 151, 32, 6, 1, 119, 160, 115, 107, 83, 156);
    saved(22, 29, 15, 6, 2, 47, 19, 32, 33, 37, 38);
    WinCopyRectangle(windows[1], windows[2], box(19, 32, 18, 9), 16, 29, 4);
    saved(4, 43, 1, 13, 2, 40, 27, 32, 66, -10, 26);
    WinDrawGrayRectangleFrame(rectangleFrame, box(-6, 22, 44, 14));
    told(0);
    WinDrawRectangleFrame(dialogFrame, box(-5, 42, 49, 5));
    WinSetDrawWindow(windows[0]);
    saved(47, 133, 80, 2, 1, 5, -6, 0, 5, 64, 115);
    saved(7, 18, 16, 16, 0, 19, 7, 1, 23, 6, 26);
    WinInvertRectangle(box(142, -1, 103, 40), 3);
    WinSetClip(box(-6, 102, 33, 133));
    WinDrawRectangleFrame(boldRoundFrame, box(75, 54, 108, 5));
    WinSetDrawWindow(windows[0]);
    saved(8, 63, 48, 92, 1, 31, 12, 60, 131, -8, 59);
    WinSetDrawWindow(windows[0]);
    WinDrawRectangleFrame(roundFrame, box(147, 147, 66, 109));
    told(1);
    saved(59, 26, 16, 7, 2, 16, 119, 62, 27, 68, 35);
    WinSetClip(box(36, 15, 49, 27));
    WinSetDrawWindow(windows[2]);
    saved(30, 46, 1, 17, 0, -6, 41, 38, 24, 49, 49);
    WinEraseChars("gypsy quay", 1, 83, 66);
    WinEraseLine(112, 106, 83, 106);
    WinSetDrawWindow(windows[2]);
    WinDrawChars("gypsy quay", 2, 35, 38);
    saved(2, 63, 16, 6, 1, 30, 70, 14, 14, -9, 66);
    WinDrawChars("12:30 pm", 3, 55, 49);
    told(2);
    saved(6, 4, 16, 12, 2, 21, 42, 45, 6, -5, 10);
    WinResetClip();
    WinInvertRectangle(box(30, 44, 4, 1), 0);
    WinInvertChars("12:30 pm", 3, 53, 20);
    WinCopyRectangle(windows[1], windows[2], box(25, 16, 14, 23), -9, 64, 5);
    saved(14, 24, 16, 43, 1, 58, 30, 43, 11, 34, 4);
    saved(36, 24, 4, 4, 1, 55, 47, 7, 2, 51, 16);
    WinSetClip(box(12, 50, 9, 1));
    told(3);
    behind(3, 50, 76);
    saved(4, 31, 16, 8, 1, 10, 47, 5, 23, 16, 40);
    WinSetDrawWindow(windows[0]);
    saved(34, 13, 16, 128, 1, 145, 76, 6, 4, 43, 11);
    WinSetDrawWindow(windows[1]);
    WinEraseChars("Rather a long text it is, too long", 9, 47, -12);
    saved(25, 5, 16, 14, 1, 56, 26, 5, 4, 43, 18);
    saved(14, 17, 4, 4, 0, 7, 52, 20, 3, 18, 20);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[0], windows[1], box(113, 55, 18, 42), -3, 30, 1);
    WinSetDrawWindow(windows[0]);
    WinEraseChars("Rather a long text it is, too long", 26, 108, 36);
    saved(82, 102, 32, 35, 2, 75, 59, 153, 129, 102, 86);
    told(4);
    bitmap(10007, 38, 49);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinCopyRectangle(windows[0], windows[0], box(36, 52, 43, 33), 140, 87, 1);
    WinDrawLine(52, 10, 74, 83);
    WinSetDrawWindow(windows[0]);
    WinInvertRectangle(box(98, 101, 34, 83), 0);
    WinCopyRectangle(windows[2], windows[0], box(20, 11, 19, 64), 169, 144, 3);
    WinCopyRectangle(windows[2], windows[0], box(8, 15, 33, 59), 104, 31, 1);
    WinSetDrawWindow(windows[1]);
    WinEraseRectangleFrame(dialogFrame, box(46, -11, 43, 23));
    told(5);
    saved(1, 8, 32, 33, 2, 31, 47, 7, 3, -16, -9);
    WinSetDrawWindow(windows[0]);
    WinInvertRectangleFrame(simpleFrame, box(121, 74, 62, 36));
    WinSetDrawWindow(windows[1]);
    WinSetClip(box(15, -6, 41, 25));
    WinEraseChars("Rather a long text it is, too long", 10, 52, 8);
    WinEraseChars("fjord", 3, 38, 28);
    WinSetDrawWindow(windows[2]);
    saved(12, 27, 13, 26, 2, 5, 77, 7, 4, -6, 15);
    WinInvertChars("W", 1, 21, 77);
    WinFillRectangle(box(1, 5, 35, 24), 0);
    told(6);
    saved(36, 8, 7, 54, 2, 14, 8, 45, 36, 18, 17);
    WinEraseChars("fjord", 5, 3, 69);
    WinCopyRectangle(windows[1], windows[2], box(22, 24, 16, 9), 13, 43, 4);
    WinSetDrawWindow(windows[1]);
    bitmap(10007, 44, 12);
    WinSetDrawWindow(windows[2]);
    WinDrawChars("gypsy quay", 1, 61, 4);
    WinSetDrawWindow(windows[1]);
    WinFillRectangle(box(-5, 28, 43, 22), 0);
    saved(24, 4, 16, 29, 1, -10, 24, 9, 14, 9, 15);
    bitmap(10007, 18, 7);
    told(7);
    behind(7, 50, 76);
    WinResetClip();
    saved(33, 5, 10, 35, 2, 38, 48, 19, 14, 13, -12);
    saved(31, 8, 15, 29, 1, 43, 39, 4, 1, 12, -11);
    saved(18, 6, 16, 35, 0, 4, 6, 3, 8, 6, 13);
    bitmap(10006, -4, 67);
    WinInvertChars("12:30 pm", 3, 12, 143);
    WinSetDrawWindow(windows[1]);
    WinFillRectangle(box(43, -11, 35, 4), 0);
    WinDrawLine(43, 42, 43, 11);
    told(8);
    WinEraseRectangle(box(16, 39, 5, 1), 0);
    WinSetDrawWindow(windows[0]);
    saved(56, 13, 64, 133, 2, 14, -11, 21, 129, 61, 20);
    WinInvertRectangleFrame(noFrame, box(4, 7, 30, 48));
    WinDrawGrayRectangleFrame(rectangleFrame, box(43, 64, 42, 58));
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[1], windows[2], box(12, 27, 28, 5), 11, 7, 6);
    WinSetDrawWindow(windows[2]);
    saved(30, 33, 9, 16, 1, -8, 38, 2, 55, 39, 36);
    WinResetClip();
    WinCopyRectangle(windows[0], windows[1], box(99, 115, 40, 45), 19, 37, 5);
    told(9);
    WinCopyRectangle(windows[2], windows[1], box(11, 52, 17, 11), 32, 9, 4);
    WinDrawChars("12:30 pm", 2, 26, 21);
    WinSetDrawWindow(windows[1]);
    saved(38, 30, 7, 10, 0, 29, 28, 12, 21, 46, 16);
    WinCopyRectangle(windows[2], windows[0], box(39, 0, 8, 74), 76, -5, 1);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[1], windows[2], box(17, 5, 17, 14), 29, 9, 4);
    saved(39, 28, 4, 38, 1, 34, 35, 12, 31, 34, 33);
    saved(12, 11, 32, 20, 0, 14, 8, 7, 11, 0, 4);
    WinDrawChars("12:30 pm", 1, 43, -12);
    told(10);
    WinCopyRectangle(windows[0], windows[0], box(36, 116, 117, 42), 17, 66, 0);
    WinDrawChars("gypsy quay", 2, 111, 125);
    saved(86, 117, 8, 10, 0, 20, 35, 119, 51, 105, 119);
    WinInvertChars("gypsy quay", 2, 167, 153);
    saved(50, 79, 64, 3, 0, 83, 6, 158, 35, 51, 99);
    WinSetDrawWindow(windows[0]);
    saved(91, 123, 32, 20, 0, 127, 0, 11, 7, 111, 112);
    saved(39, 76, 96, 73, 2, 17, -11, 37, 91, 53, 64);
    WinSetDrawWindow(windows[0]);
    WinDrawChars("12:30 pm", 6, 134, 46);
    told(11);
    behind(11, 50, 76);
    saved(10, 32, 96, 38, 1, 115, 155, 48, 135, 4, 52);
    WinDrawChars("fjord", 5, 57, 3);
    WinCopyRectangle(windows[0], windows[1], box(80, 59, 7, 45), 4, 52, 0);
    WinDrawRectangleFrame(rectangleFrame, box(2, 21, 16, 22));
    WinCopyRectangle(windows[0], windows[1], box(28, 108, 1, 45), 9, 38, 0);
    WinDrawGrayRectangleFrame(noFrame, box(12, 43, 6, 5));
    WinCopyRectangle(windows[1], windows[1], box(24, 18, 13, 6), 20, 17, 5);
    saved(0, 16, 16, 19, 1, 25, 46, 37, 21, -15, 28);
    told(12);
    saved(14, 13, 16, 5, 2, 55, 23, 3, 5, 6, 25);
    WinInvertRectangle(box(8, -3, 30, 19), 0);
    saved(19, 29, 6, 47, 1, 16, 58, 8, 0, 13, 21);
    WinDrawRectangleFrame(dialogFrame, box(17, 52, 36, 18));
    WinEraseChars("gypsy quay", 6, 39, -6);
    WinSetDrawWindow(windows[0]);
    WinInvertChars("gypsy quay", 1, 41, 82);
    WinEraseRectangle(box(45, 34, 124, 35), 4);
    WinFillLine(1, 95, 1, 81);
    told(13);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinEraseRectangle(box(125, 109, 157, 151), 0);
    WinSetDrawWindow(windows[2]);
    saved(1, 44, 16, 7, 1, 55, -9, 4, 4, 21, 35);
    WinDrawLine(18, 15, 18, 1);
    WinSetDrawWindow(windows[2]);
    saved(12, 30, 16, 22, 2, 18, 75, 40, 1, -3, 23);
    WinEraseChars("W", 1, 60, 19);
    WinSetDrawWindow(windows[0]);
    WinInvertChars("gypsy quay", 2, 132, 66);
    WinSetClip(box(116, 156, 9, 5));
    saved(33, 16, 48, 21, 2, 153, 13, 48, 155, 22, 26);
    told(14);
    WinSetDrawWindow(windows[1]);
    WinInvertRectangle(box(12, 49, 42, 9), 1);
    WinDrawGrayLine(43, 5, 43, -12);
    WinSetDrawWindow(windows[1]);
    WinFillRectangle(box(52, 16, 1, 0), 0);
    WinInvertChars("gypsy quay", 9, 42, -9);
    saved(5, 11, 2, 30, 0, 22, 2, 12, 39, -9, 20);
    WinDrawChars("Rather a long text it is, too long", 11, 152, 138);
    WinDrawChars("fjord", 3, 9, 96);
    saved(81, 15, 48, 11, 1, 138, 45, 7, 7, 90, 10);
    told(15);
    behind(15, 50, 76);
    WinEraseChars("Rather a long text it is, too long", 16, 40, -5);
    WinEraseRectangleFrame(roundFrame, box(9, 19, 2, 18));
    WinDrawGrayLine(-8, 5, -8, 11);
    saved(17, 3, 16, 15, 0, 43, 8, 4, 3, 27, 16);
    saved(55, 108, 13, 30, 1, 103, -8, 6, 8, 68, 98);
    saved(3, 17, 32, 13, 1, 26, 6, 8, 34, 21, 35);
    bitmap(10006, 4, -4);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[1], windows[0], box(38, 9, 1, 27), 140, 0, 0);
    told(16);
    saved(70, 119, 16, 22, 2, 123, 120, 4, 4, 50, 138);
    WinDrawChars("12:30 pm", 5, 0, 40);
    WinSetDrawWindow(windows[0]);
    saved(90, 75, 32, 7, 0, 143, 153, 56, 24, 91, 74);
    WinSetDrawWindow(windows[2]);
    saved(16, 37, 16, 34, 2, 6, 20, 33, 71, 31, 46);
    WinCopyRectangle(windows[2], windows[2], box(37, 10, 12, 53), 37, -2, 3);
    saved(12, 10, 1, 23, 2, 22, 49, 7, 8, 8, -9);
    saved(27, 64, 9, 10, 1, -8, 72, 20, 51, 32, 61);
    WinSetDrawWindow(windows[0]);
    saved(48, 86, 48, 17, 0, 61, -11, 3, 2, 31, 72);
    told(17);
    WinSetDrawWindow(windows[2]);
    WinDrawLine(3, 36, 41, 36);
    saved(31, 34, 7, 31, 1, 47, 39, 18, 29, 12, 30);
    WinDrawRectangleFrame(boldRoundFrame, box(26, 28, 10, 6));
    saved(28, 21, 16, 5, 0, 56, 16, 41, 5, 22, 8);
    WinCopyRectangle(windows[1], windows[0], box(1, 27, 34, 7), 112, 110, 1);
    bitmap(10007, 47, 140);
    saved(144, 55, 14, 44, 2, 162, 158, 5, 11, 137, 52);
    saved(31, 0, 16, 26, 0, 27, 62, 16, 74, 15, 15);
    told(18);
    bitmap(10005, 31, 89);
    WinDrawLine(149, -10, 85, -10);
    saved(24, 51, 96, 25, 1, 75, 45, 0, 1, 40, 46);
    WinEraseChars("Rather a long text it is, too long", 23, 15, -3);
    WinDrawRectangle(box(11, 45, 33, 18), 0);
    saved(27, 18, 5, 22, 1, 6, 30, 16, 15, 7, 25);
    WinEraseRectangle(box(46, 5, 22, 34), 0);
    saved(5, 5, 32, 30, 1, 39, 35, 6, 7, -13, -4);
    told(19);
    behind(19, 50, 76);
    saved(35, 29, 10, 7, 1, 32, 38, 44, 40, 23, 42);
    WinSetClip(box(12, 15, 7, 3));
    WinInvertRectangleFrame(boldRoundFrame, box(28, 36, 0, 0));
    WinFillLine(1, 2, 1, 31);
    WinDrawChars("W", 1, 56, 7);
    saved(2, 11, 32, 8, 0, 44, -6, 26, 20, 4, -8);
    saved(120, 26, 16, 119, 0, 140, -8, 31, 59, 138, 38);
    saved(79, 33, 64, 79, 1, 27, -6, 81, 158, 96, 44);
    told(20);
    WinDrawChars("gypsy quay", 10, -4, 0);
    WinEraseRectangle(box(33, 32, 10, 6), 0);
    WinResetClip();
    WinSetDrawWindow(windows[1]);
    WinInvertChars("12:30 pm", 6, 46, 9);
    WinSetDrawWindow(windows[2]);
    saved(30, 1, 5, 47, 1, 46, 31, 4, 3, 28, 11);
    WinDrawRectangleFrame(noFrame, box(6, 33, 38, 11));
    bitmap(10007, 39, 37);
    saved(30, 8, 6, 8, 1, 20, 28, 20, 26, 45, 4);
    told(21);
    WinCopyRectangle(windows[2], windows[1], box(31, 2, 8, 71), 36, -10, 5);
    WinDrawRectangleFrame(popupFrame, box(19, -4, 20, 38));
    WinEraseRectangle(box(47, 15, 19, 31), 0);
    saved(16, 24, 15, 17, 2, 19, 20, 2, 4, 36, 4);
    saved(15, 57, 8, 15, 0, 32, 16, 4, 45, 30, 65);
    saved(139, 143, 13, 10, 0, 101, 69, 76, 153, 136, 143);
    WinEraseRectangle(box(169, 130, 141, 74), 0);
    WinInvertChars("12:30 pm", 2, 91, 81);
    told(22);
    saved(26, 105, 12, 49, 0, 136, 166, 69, 77, 43, 111);
    WinCopyRectangle(windows[1], windows[0], box(23, 25, 11, 1), 70, 39, 4);
    saved(114, 52, 8, 51, 2, 156, 109, 11, 3, 103, 57);
    WinSetClip(box(8, 63, 26, 42));
    saved(2, 42, 2, 24, 1, 26, 1, 11, 4, 6, 49);
    WinSetDrawWindow(windows[2]);
    saved(11, 24, 16, 31, 2, -8, 70, 37, 58, 26, 7);
    saved(34, 55, 3, 21, 0, 0, -3, 28, 42, 26, 35);
    WinInvertRectangle(box(103, 10, 48, 157), 0);
    told(23);
    behind(23, 50, 76);
    WinEraseChars("gypsy quay", 9, 110, 145);
    WinSetDrawWindow(windows[2]);
    saved(18, 50, 16, 2, 1, 54, 38, 28, 47, 24, 42);
    saved(12, 21, 6, 12, 2, 53, 34, 9, 32, -6, 8);
    WinSetDrawWindow(windows[2]);
    bitmap(10004, 8, 47);
    WinCopyRectangle(windows[0], windows[2], box(48, 99, 93, 51), 27, 82, 2);
    WinCopyRectangle(windows[2], windows[2], box(22, 34, 7, 41), -5, 30, 4);
    WinCopyRectangle(windows[1], windows[2], box(8, 23, 35, 16), 9, 25, 0);
    WinSetDrawWindow(windows[2]);
    saved(8, 11, 1, 3, 0, 24, 60, 10, 0, -1, 23);
    told(24);
    saved(57, 104, 80, 18, 0, 78, 131, 22, 122, 76, 110);
    WinSetDrawWindow(windows[2]);
    WinEraseRectangleFrame(noFrame, box(32, 18, 26, 56));
    saved(26, 62, 4, 2, 0, 23, 10, 47, 50, 21, 73);
    WinSetDrawWindow(windows[0]);
    WinDrawChars("W", 1, 25, 81);
    saved(109, 40, 6, 5, 0, -6, 52, 135, 147, 113, 48);
    WinSetClip(box(8, 74, 18, 153));
    WinSetDrawWindow(windows[2]);
    WinSetClip(box(2, 56, 12, 46));
    WinDrawRectangleFrame(noFrame, box(3, 78, 38, 32));
    told(25);
    WinInvertChars("12:30 pm", 1, 36, 71);
    WinCopyRectangle(windows[0], windows[2], box(101, 48, 46, 12), 24, 22, 4);
    bitmap(10006, 28, 3);
    WinSetDrawWindow(windows[0]);
    WinSetClip(box(139, 127, 109, 40));
    WinFillRectangle(box(125, 6, 111, 86), 0);
    WinSetDrawWindow(windows[0]);
    saved(135, 127, 16, 16, 1, 93, 49, 87, 110, 146, 145);
    WinDrawChars("fjord", 3, -11, 23);
    WinSetDrawWindow(windows[1]);
    saved(13, 15, 32, 23, 2, -2, 34, 46, 39, 7, 23);
    told(26);
    WinFillLine(57, 82, 10, 82);
    bitmap(10005, 50, 11);
    saved(14, 62, 16, 10, 1, 22, 64, 8, 7, 15, 76);
    saved(16, 13, 16, 13, 0, 34, -12, 44, 28, 29, 6);
    WinSetDrawWindow(windows[2]);
    WinDrawLine(11, 35, 15, 19);
    saved(39, 4, 3, 2, 2, 17, 79, 4, 11, 48, 21);
    WinSetDrawWindow(windows[2]);
    saved(16, 25, 16, 16, 0, 18, 33, 24, 74, 17, 30);
    WinInvertChars("12:30 pm", 5, 45, 162);
    told(27);
    behind(27, 50, 76);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinSetDrawWindow(windows[1]);
    WinDrawGrayRectangleFrame(noFrame, box(15, 43, 5, 5));
    WinFillRectangle(box(44, 9, 30, 10), 3);
    saved(15, 31, 16, 4, 1, 10, 25, 11, 1, 31, 34);
    WinEraseLine(43, 15, 31, 25);
    WinSetDrawWindow(windows[1]);
    saved(33, 16, 14, 19, 1, 12, 45, 5, 3, 43, 29);
    WinDrawGrayLine(51, 17, 37, 17);
    saved(25, 13, 3, 15, 1, 58, 52, 22, 12, 25, 4);
    saved(6, 11, 16, 20, 0, 0, -12, 5, 6, 5, 9);
    told(28);
    saved(130, 88, 11, 15, 2, 85, 144, 119, 58, 115, 81);
    saved(40, 14, 3, 51, 0, 58, 23, 41, 59, 59, 1);
    saved(128, 69, 5, 36, 0, 100, 51, 28, 91, 128, 75);
    WinDrawLine(37, 108, 37, 112);
    bitmap(10005, -7, 64);
    bitmap(10007, 52, -10);
    saved(0, 74, 112, 49, 1, 96, 66, 63, 19, 10, 61);
    saved(22, 30, 2, 9, 1, 32, 16, 8, 9, 7, 20);
    told(29);
    WinDrawLine(11, 4, 11, 32);
    WinSetDrawWindow(windows[1]);
    WinEraseLine(31, 15, 50, 6);
    saved(0, 1, 32, 7, 2, 1, 16, 3, 23, -9, 12);
    WinFillRectangle(box(59, 43, 1, 32), 0);
    saved(15, 14, 13, 5, 0, -10, 23, 18, 32, 28, 31);
    WinFillLine(60, 19, -9, 52);
    WinSetClip(box(53, 43, 6, 0));
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[2], windows[0], box(31, 16, 19, 48), 61, 168, 5);
    told(30);
    WinSetDrawWindow(windows[2]);
    saved(23, 38, 3, 25, 2, 14, 78, 14, 20, 9, 26);
    WinFillRectangle(box(29, 38, 29, 39), 5);
    saved(40, 50, 2, 26, 2, 34, 65, 32, 51, 59, 54);
    saved(14, 16, 16, 24, 2, -3, 20, 11, 7, 29, 19);
    saved(0, 53, 32, 23, 0, 31, 8, 9, 12, 12, 50);
    WinSetClip(box(92, 62, 91, 142));
    WinDrawLine(19, 74, 19, 31);
    WinSetDrawWindow(windows[0]);
    saved(128, 142, 16, 15, 2, -8, 13, 7, 0, 115, 146);
    told(31);
    behind(31, 50, 76);
    WinDrawLine(15, 45, 18, 45);
    WinDrawChars("Rather a long text it is, too long", 9, -3, 34);
    WinSetDrawWindow(windows[0]);
    WinDrawChars("gypsy quay", 3, 98, 37);
    WinSetDrawWindow(windows[0]);
    bitmap(10005, -8, -9);
    saved(123, 26, 5, 62, 0, 163, 60, 3, 11, 130, 32);
    saved(112, 127, 13, 6, 2, 51, 7, 10, 8, 97, 118);
    saved(30, 2, 7, 11, 2, 34, 76, 3, 8, 49, -9);
    saved(40, 41, 3, 31, 0, 33, 46, 7, 7, 38, 53);
    told(32);
    WinSetDrawWindow(windows[2]);
    saved(6, 28, 15, 19, 0, 20, 14, 0, 10, -9, 32);
    WinSetDrawWindow(windows[2]);
    saved(14, 59, 2, 16, 2, 1, 27, 18, 6, 27, 68);
    WinSetDrawWindow(windows[2]);
    saved(16, 32, 7, 40, 0, 4, -9, 20, 43, 16, 44);
    WinDrawChars("gypsy quay", 2, 152, 85);
    WinEraseRectangle(box(46, -10, 28, 71), 4);
    WinSetDrawWindow(windows[0]);
    saved(104, 86, 48, 69, 2, 50, 45, 1, 156, 92, 85);
    WinCopyRectangle(windows[1], windows[2], box(27, 4, 16, 36), 51, 36, 0);
    WinSetDrawWindow(windows[0]);
    saved(64, 13, 80, 17, 1, 154, 117, 67, 144, 63, 20);
    told(33);
    saved(15, 10, 2, 8, 1, 21, -1, 9, 28, 22, 7);
    saved(12, 19, 16, 21, 2, 24, 52, 16, 10, 13, 21);
    WinDrawRectangle(box(-4, 47, 38, 36), 0);
    bitmap(10004, 7, 19);
    WinSetClip(box(15, 5, 33, 52));
    WinResetClip();
    saved(22, 52, 5, 6, 2, 52, -6, 10, 11, 14, 42);
    WinSetDrawWindow(windows[2]);
    saved(22, 36, 5, 24, 2, 54, 35, 24, 17, 3, 52);
    told(34);
    WinSetClip(box(0, 5, 3, 9));
    WinSetDrawWindow(windows[1]);
    saved(11, 10, 9, 21, 2, 33, 48, 7, 7, 31, 1);
    WinDrawChars("12:30 pm", 7, -1, 68);
    saved(5, 50, 16, 24, 1, -8, 61, 7, 9, -10, 68);
    saved(37, 7, 1, 2, 0, 27, 51, 6, 3, 47, 11);
    WinCopyRectangle(windows[2], windows[0], box(35, 28, 2, 42), 134, 9, 0);
    WinSetDrawWindow(windows[2]);
    WinSetClip(box(49, 77, 47, 75));
    WinSetClip(box(24, 20, 40, 10));
    told(35);
    behind(35, 50, 76);
    saved(4, 8, 16, 47, 0, 59, 71, 28, 29, -9, 1);
    WinSetDrawWindow(windows[2]);
    WinInvertRectangle(box(57, 50, 2, 6), 0);
    saved(27, 41, 12, 7, 2, 58, 76, 4, 9, 19, 22);
    WinSetClip(box(17, 22, 26, 1));
    WinDrawChars("gypsy quay", 1, 30, 64);
    WinDrawChars("gypsy quay", 8, 14, 1);
    WinSetDrawWindow(windows[2]);
    WinInvertChars("gypsy quay", 2, 47, -7);
    WinSetDrawWindow(windows[0]);
    WinInvertChars("gypsy quay", 6, 71, 17);
    told(36);
    WinEraseRectangleFrame(boldRoundFrame, box(-3, 28, 90, 42));
    WinEraseChars("fjord", 2, 167, 7);
    WinSetDrawWindow(windows[1]);
    saved(18, 29, 16, 5, 2, 54, 2, 46, 7, 3, 40);
    WinDrawLine(53, 70, -9, 9);
    WinSetDrawWindow(windows[1]);
    WinDrawGrayRectangleFrame(boldRoundFrame, box(33, 4, 25, 35));
    WinSetDrawWindow(windows[0]);
    saved(96, 18, 16, 63, 1, 65, 67, 64, 54, 93, 25);
    WinEraseChars("12:30 pm", 4, 6, -10);
    WinCopyRectangle(windows[2], windows[1], box(34, 56, 11, 16), 23, 18, 5);
    told(37);
    bitmap(10004, 25, 3);
    WinFillLine(48, -9, -7, -9);
    WinSetDrawWindow(windows[0]);
    WinSetClip(box(31, 17, 88, 18));
    saved(112, 15, 48, 12, 2, 80, 166, 10, 11, 101, 32);
    saved(26, 33, 7, 41, 2, 6, 56, 4, 43, 36, 28);
    saved(16, 51, 9, 18, 1, 24, 85, 7, 7, 7, 62);
    WinCopyRectangle(windows[2], windows[1], box(27, 22, 8, 42), 34, 15, 0);
    WinDrawRectangle(box(2, 40, 2, 11), 0);
    told(38);
    saved(7, 0, 16, 36, 1, 10, 33, 4, 4, 18, 4);
    WinCopyRectangle(windows[2], windows[1], box(4, 52, 3, 4), 25, 51, 6);
    WinDrawChars("W", 1, -1, 31);
    WinDrawChars("12:30 pm", 2, 2, 41);
    WinInvertRectangle(box(-7, 25, 46, 30), 7);
    saved(8, 20, 16, 20, 1, 41, 44, 14, 25, -1, 37);
    saved(19, 31, 1, 5, 2, 49, 43, 29, 29, 7, 20);
    WinSetDrawWindow(windows[2]);
    WinEraseChars("Rather a long text it is, too long", 1, 31, 27);
    told(39);
    behind(39, 50, 76);
    WinSetClip(box(39, 79, 9, 11));
    WinFillRectangle(box(19, 23, 9, 52), 3);
    saved(32, 64, 4, 9, 2, 54, 39, 7, 46, 38, 60);
    saved(31, 1, 1, 11, 1, -4, 80, 8, 43, 26, 11);
    bitmap(10006, 58, 41);
    WinCopyRectangle(windows[1], windows[1], box(34, 23, 4, 3), 51, 19, 6);
    WinResetClip();
    WinSetClip(box(31, 25, 6, 1));
    told(40);
    WinSetDrawWindow(windows[2]);
    WinEraseRectangle(box(53, -11, 14, 14), 0);
    WinSetDrawWindow(windows[1]);
    saved(25, 25, 16, 6, 0, 39, 14, 0, 8, 12, 23);
    saved(28, 134, 80, 7, 1, 37, 46, 71, 59, 25, 121);
    saved(34, 1, 3, 5, 1, 15, 7, 17, 7, 19, 11);
    saved(31, 12, 15, 23, 2, -3, 5, 9, 14, 38, 32);
    saved(3, 35, 32, 20, 0, 57, 87, 28, 8, 1, 18);
    saved(111, 98, 32, 30, 2, 114, 113, 75, 72, 130, 90);
    WinDrawGrayRectangleFrame(popupFrame, box(-7, 87, 7, 6));
    told(41);

    alertsClose();
    probeEnd();
    return 0;
}
