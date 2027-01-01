/*
 * Bits saved and put back under clips in one window or another, among
 * drawing calls made in a pseudo-random order, seed 3: lines, rectangles,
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
    windows[1] = WinCreateWindow(box(79, 32, 70, 99), boldRoundFrame, false, false, &error);
    windows[2] = WinCreateOffscreenWindow(56, 77, screenFormat, &error);
    WinSetDrawWindow(windows[2]);
    WinEraseWindow();

    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinEraseChars("12:30 pm", 7, 4, 143);
    saved(16, 40, 11, 39, 0, 26, 47, 134, 100, 13, 50);
    saved(113, 34, 16, 13, 0, 87, 170, 110, 102, 101, 45);
    WinSetDrawWindow(windows[2]);
    WinSetClip(box(43, 87, 20, 54));
    WinDrawGrayLine(40, 62, 23, 62);
    saved(17, 36, 8, 5, 1, 61, 60, 10, 3, 37, 46);
    WinSetDrawWindow(windows[0]);
    WinInvertLine(93, 26, 142, 26);
    saved(137, 8, 7, 105, 1, 59, 117, 0, 4, 156, 4);
    told(0);
    WinSetDrawWindow(windows[0]);
    WinSetClip(box(74, 68, 36, 97));
    WinInvertChars("12:30 pm", 5, 131, 14);
    WinDrawGrayLine(-10, 94, 150, 94);
    WinInvertChars("12:30 pm", 6, 59, 113);
    WinSetDrawWindow(windows[0]);
    WinDrawRectangle(box(68, 82, 68, 77), 0);
    saved(111, 24, 7, 83, 1, 163, 21, 57, 69, 105, 32);
    saved(7, 4, 32, 25, 1, 9, -2, 28, 73, 23, -5);
    WinResetClip();
    told(1);
    WinEraseLine(22, 47, 22, 7);
    saved(42, 66, 10, 22, 0, 67, 53, 29, 5, 26, 83);
    WinSetClip(box(18, 50, 11, 8));
    WinSetDrawWindow(windows[2]);
    WinResetClip();
    WinInvertLine(2, 31, 2, 16);
    WinDrawGrayLine(3, 9, 50, 68);
    WinSetDrawWindow(windows[2]);
    WinDrawLine(55, 54, 55, 87);
    WinSetDrawWindow(windows[1]);
    bitmap(10004, -8, 97);
    told(2);
    WinResetClip();
    WinCopyRectangle(windows[2], windows[1], box(41, 48, 11, 26), 79, 80, 0);
    WinSetClip(box(43, -6, 64, 98));
    saved(27, 28, 16, 17, 0, -10, 19, 4, 11, 27, 31);
    saved(135, 96, 16, 14, 2, 131, 55, 11, 1, 135, 112);
    WinEraseLine(63, 79, 55, -1);
    WinSetDrawWindow(windows[0]);
    saved(76, 22, 5, 131, 2, 75, 19, 1, 10, 71, 8);
    WinDrawChars("W", 1, 0, 58);
    told(3);
    behind(3, 56, 77);
    WinFillRectangle(box(38, 20, 26, 45), 0);
    saved(33, 61, 5, 13, 0, 40, 83, 27, 73, 23, 47);
    WinDrawRectangleFrame(boldRoundFrame, box(111, 166, 114, 151));
    WinInvertChars("12:30 pm", 4, 25, 137);
    WinEraseChars("Rather a long text it is, too long", 10, 56, 110);
    saved(142, 7, 16, 19, 1, 166, 110, 53, 120, 124, 16);
    WinInvertChars("W", 1, 18, 70);
    WinSetDrawWindow(windows[2]);
    saved(5, 15, 6, 17, 1, -8, 20, 0, 5, -13, 17);
    told(4);
    WinCopyRectangle(windows[0], windows[1], box(53, 149, 96, 8), 81, 74, 3);
    WinSetDrawWindow(windows[1]);
    WinFillRectangle(box(3, 101, 56, 15), 4);
    saved(41, 33, 4, 44, 2, 35, 74, 58, 38, 57, 47);
    saved(47, 23, 3, 12, 1, 51, 53, 46, 38, 56, 10);
    WinSetDrawWindow(windows[2]);
    saved(11, 58, 16, 10, 0, 6, 30, 42, 54, -5, 44);
    WinResetClip();
    WinSetDrawWindow(windows[1]);
    WinSetClip(box(52, 22, 8, 5));
    saved(7, 72, 48, 24, 0, -4, 33, 15, 20, -2, 64);
    told(5);
    WinSetClip(box(159, 88, 33, 152));
    WinInvertLine(31, 133, 101, 133);
    saved(123, 7, 13, 2, 0, 67, 150, 136, 77, 117, 18);
    WinSetDrawWindow(windows[2]);
    WinFillRectangle(box(46, 13, 8, 3), 1);
    saved(4, 63, 32, 2, 1, 7, 5, 6, 7, 4, 64);
    saved(21, 26, 5, 26, 1, 76, 76, 9, 0, 15, 37);
    WinCopyRectangle(windows[2], windows[1], box(4, 68, 28, 4), -7, 40, 5);
    saved(16, 46, 16, 29, 2, -10, 47, 52, 57, 19, 64);
    told(6);
    saved(12, 20, 14, 2, 0, -12, 14, 24, 19, 29, 25);
    WinFillLine(150, -5, -7, 91);
    WinDrawChars("W", 1, 49, 91);
    saved(74, 70, 48, 39, 1, 30, 73, 89, 32, 69, 85);
    WinFillRectangle(box(31, 68, 41, 12), 3);
    WinCopyRectangle(windows[0], windows[1], box(48, 130, 43, 7), 1, -9, 6);
    saved(60, 50, 2, 19, 0, 49, 105, 5, 49, 66, 37);
    saved(98, 141, 16, 6, 1, 128, 73, 104, 45, 104, 149);
    told(7);
    behind(7, 56, 77);
    WinSetDrawWindow(windows[2]);
    saved(45, 49, 8, 2, 0, 49, 32, 11, 65, 35, 30);
    WinFillLine(11, 165, 144, 0);
    WinFillRectangle(box(82, -12, 6, 1), 0);
    WinSetDrawWindow(windows[2]);
    WinDrawLine(14, 18, 14, 17);
    WinSetDrawWindow(windows[2]);
    saved(12, 59, 12, 3, 0, 53, 41, 39, 41, -1, 77);
    WinSetDrawWindow(windows[0]);
    saved(124, 88, 16, 58, 0, 39, 53, 7, 6, 122, 106);
    bitmap(10006, 85, 40);
    WinSetDrawWindow(windows[0]);
    WinInvertChars("W", 1, 129, 163);
    told(8);
    saved(55, 118, 80, 35, 1, 98, 100, 3, 5, 58, 110);
    WinDrawLine(40, 49, 25, 49);
    WinSetDrawWindow(windows[0]);
    WinEraseChars("12:30 pm", 1, 63, 116);
    WinCopyRectangle(windows[0], windows[0], box(52, 39, 63, 98), 38, 61, 6);
    WinCopyRectangle(windows[2], windows[0], box(34, 28, 12, 19), 84, 150, 2);
    WinSetDrawWindow(windows[1]);
    saved(33, 19, 32, 3, 0, 33, 91, 32, 67, 16, -1);
    WinSetDrawWindow(windows[1]);
    WinInvertChars("12:30 pm", 1, 33, 88);
    WinSetClip(box(0, 45, 32, 87));
    told(9);
    saved(36, 31, 9, 53, 2, -9, 42, 10, 2, 37, 46);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[1], windows[0], box(33, 85, 33, 7), 31, -1, 2);
    saved(26, 104, 80, 29, 1, 31, 63, 10, 2, 23, 100);
    WinInvertChars("12:30 pm", 1, 55, 7);
    saved(58, 34, 2, 56, 2, 64, 58, 2, 4, 42, 37);
    WinSetDrawWindow(windows[1]);
    WinResetClip();
    WinResetClip();
    saved(40, 15, 16, 2, 1, -2, 51, 3, 11, 24, 22);
    told(10);
    WinDrawRectangleFrame(dialogFrame, box(49, 47, 7, 23));
    WinSetDrawWindow(windows[1]);
    WinDrawChars("W", 1, 74, 38);
    WinSetDrawWindow(windows[0]);
    WinDrawChars("gypsy quay", 2, 124, 42);
    WinSetDrawWindow(windows[0]);
    WinDrawGrayLine(86, 78, 82, 78);
    saved(113, 145, 16, 8, 2, 112, 14, 81, 122, 127, 144);
    saved(11, 38, 11, 21, 1, 56, 46, 13, 38, 3, 26);
    WinSetDrawWindow(windows[0]);
    saved(103, 145, 32, 6, 2, 92, 145, 30, 147, 100, 130);
    saved(23, 40, 16, 23, 2, 62, 44, 38, 28, 24, 38);
    told(11);
    behind(11, 56, 77);
    saved(41, 31, 5, 28, 1, 26, 22, 9, 8, 49, 19);
    WinDrawGrayLine(56, 88, -4, 41);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[0], windows[1], box(110, 99, 46, 36), 37, 15, 2);
    WinSetDrawWindow(windows[1]);
    WinFillRectangle(box(52, 35, 48, 84), 0);
    WinEraseChars("Rather a long text it is, too long", 19, 29, 16);
    WinSetDrawWindow(windows[0]);
    saved(30, 130, 96, 8, 1, 125, 68, 94, 55, 18, 129);
    WinResetClip();
    WinSetClip(box(11, 48, 50, 27));
    told(12);
    WinDrawRectangle(box(26, 43, 11, 9), 2);
    WinDrawChars("Rather a long text it is, too long", 26, 42, 68);
    WinDrawRectangleFrame(noFrame, box(-6, 70, 66, 68));
    WinInvertChars("W", 1, 56, 38);
    saved(47, 67, 7, 29, 0, 5, 62, 67, 46, 54, 66);
    WinDrawChars("Rather a long text it is, too long", 3, 114, 43);
    WinInvertChars("W", 1, 51, 86);
    WinInvertRectangleFrame(rectangleFrame, box(1, 165, 29, 54));
    told(13);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinSetDrawWindow(windows[2]);
    WinSetClip(box(14, 15, 24, 30));
    WinCopyRectangle(windows[1], windows[2], box(1, 74, 23, 9), 10, 68, 4);
    WinCopyRectangle(windows[0], windows[2], box(29, 107, 87, 47), 51, 16, 1);
    WinEraseRectangleFrame(boldRoundFrame, box(1, 32, 55, 39));
    saved(37, 38, 16, 19, 2, 62, 32, 13, 12, 37, 44);
    saved(11, 31, 16, 45, 0, 25, -11, 36, 45, 27, 35);
    WinCopyRectangle(windows[0], windows[0], box(104, 141, 37, 12), 70, 129, 0);
    WinDrawRectangle(box(143, 111, 43, 130), 0);
    told(14);
    WinCopyRectangle(windows[1], windows[0], box(43, 40, 8, 17), 18, 87, 0);
    WinSetDrawWindow(windows[0]);
    WinDrawGrayRectangleFrame(popupFrame, box(110, 83, 68, 95));
    WinDrawRectangle(box(39, 158, 4, 5), 0);
    bitmap(10005, 22, 9);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[2], windows[2], box(27, 64, 19, 11), 50, 22, 4);
    WinDrawRectangleFrame(simpleFrame, box(43, 20, 18, 75));
    WinSetDrawWindow(windows[2]);
    WinInvertChars("Rather a long text it is, too long", 3, -12, 15);
    saved(4, 62, 16, 12, 1, 60, 83, 23, 26, -7, 49);
    told(15);
    behind(15, 56, 77);
    WinEraseRectangle(box(73, 92, 21, 34), 9);
    WinSetDrawWindow(windows[2]);
    saved(39, 56, 9, 6, 2, -2, 68, 26, 59, 19, 40);
    bitmap(10004, 41, 9);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[1], windows[0], box(15, 0, 23, 28), 87, -10, 1);
    WinSetDrawWindow(windows[1]);
    WinDrawChars("Rather a long text it is, too long", 2, 0, 38);
    saved(48, 76, 13, 22, 2, 63, 31, 7, 9, 41, 89);
    WinDrawChars("fjord", 4, 27, -4);
    WinDrawRectangle(box(27, 54, 5, 8), 0);
    told(16);
    WinCopyRectangle(windows[2], windows[2], box(0, 7, 46, 66), 49, 19, 6);
    WinCopyRectangle(windows[1], windows[2], box(49, 39, 5, 20), -11, -6, 5);
    saved(25, 67, 16, 9, 0, 39, 71, 10, 3, 45, 57);
    WinSetDrawWindow(windows[2]);
    saved(31, 10, 14, 43, 2, 26, 53, 33, 1, 36, 17);
    saved(16, 26, 16, 7, 2, 65, -9, 31, 34, 12, 36);
    saved(3, 51, 16, 13, 0, 49, 84, 5, 9, 3, 37);
    WinSetClip(box(116, 103, 108, 145));
    WinSetDrawWindow(windows[2]);
    WinDrawRectangleFrame(rectangleFrame, box(38, 34, 26, 35));
    told(17);
    WinSetClip(box(-9, 70, 55, 14));
    saved(45, 20, 1, 13, 2, 52, 59, 13, 61, 31, 8);
    WinDrawChars("fjord", 4, 53, 2);
    saved(1, 32, 32, 2, 2, 6, 8, 10, 6, 2, 32);
    WinInvertChars("W", 1, 15, 3);
    WinEraseChars("fjord", 1, -1, 30);
    WinInvertRectangle(box(26, 18, 49, 36), 0);
    saved(7, 58, 16, 9, 0, 25, 7, 14, 26, 21, 63);
    told(18);
    WinFillRectangle(box(61, 122, 3, 4), 0);
    saved(147, 31, 1, 45, 1, 90, 171, 152, 61, 149, 49);
    WinSetDrawWindow(windows[1]);
    saved(18, 2, 32, 57, 2, -6, 2, 9, 53, 26, -8);
    WinEraseChars("12:30 pm", 8, 3, 88);
    saved(28, 1, 16, 10, 2, 34, 81, 8, 5, 27, -8);
    WinSetDrawWindow(windows[2]);
    saved(0, 28, 48, 22, 0, 2, 72, 12, 34, 19, 11);
    saved(2, 117, 112, 42, 2, 30, 15, 129, 116, -13, 103);
    WinInvertLine(-1, 73, 14, 73);
    told(19);
    behind(19, 56, 77);
    saved(0, 24, 32, 35, 2, 15, 29, 48, 39, -20, 17);
    WinSetClip(box(43, 4, 23, 57));
    WinSetDrawWindow(windows[2]);
    bitmap(10007, 26, 68);
    saved(10, 37, 16, 5, 0, 18, 54, 35, 41, 14, 36);
    WinFillLine(91, 118, 141, 118);
    WinCopyRectangle(windows[2], windows[0], box(12, 38, 6, 5), 157, 142, 6);
    saved(147, 67, 1, 23, 0, 101, 89, 52, 68, 167, 62);
    WinFillLine(132, 18, 71, 100);
    told(20);
    WinCopyRectangle(windows[1], windows[0], box(15, 8, 13, 71), 63, 33, 0);
    bitmap(10004, 125, 6);
    WinSetDrawWindow(windows[1]);
    WinDrawGrayLine(62, 93, -11, 84);
    WinSetDrawWindow(windows[1]);
    WinSetClip(box(59, 19, 45, 75));
    saved(5, 34, 48, 40, 1, 47, 105, 3, 83, -8, 14);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinInvertChars("fjord", 5, 82, 35);
    WinSetDrawWindow(windows[1]);
    WinEraseChars("W", 1, 35, 76);
    told(21);
    WinSetDrawWindow(windows[2]);
    WinEraseRectangleFrame(noFrame, box(48, 85, 38, 57));
    WinInvertChars("fjord", 3, 36, 85);
    saved(4, 36, 16, 39, 1, 36, 70, 28, 20, -4, 28);
    WinDrawChars("12:30 pm", 2, 38, 71);
    WinSetClip(box(2, 53, 3, 85));
    WinSetDrawWindow(windows[2]);
    WinDrawGrayRectangleFrame(rectangleFrame, box(57, 62, 20, 46));
    WinInvertRectangleFrame(noFrame, box(48, 86, 25, 34));
    saved(31, 7, 16, 54, 1, 49, -2, 5, 0, 18, 26);
    told(22);
    WinInvertRectangle(box(40, 92, 52, 10), 1);
    bitmap(10006, 81, 2);
    saved(0, 18, 16, 80, 0, 19, 62, 42, 53, -14, 10);
    bitmap(10005, 124, 10);
    saved(50, 46, 48, 24, 0, 94, 44, 1, 11, 52, 30);
    WinDrawChars("12:30 pm", 4, 116, 156);
    WinDrawLine(160, 78, 102, 78);
    WinSetClip(box(22, 130, 81, 55));
    told(23);
    behind(23, 56, 77);
    saved(41, 57, 80, 68, 1, 100, 51, 61, 31, 27, 45);
    saved(10, 11, 5, 61, 0, 40, -9, 15, 31, 1, 6);
    saved(91, 151, 8, 2, 1, 143, 73, 118, 75, 91, 133);
    WinSetDrawWindow(windows[1]);
    saved(57, 49, 1, 17, 1, 3, -9, 61, 81, 46, 64);
    saved(24, 19, 16, 33, 0, 71, 82, 9, 4, 41, 12);
    saved(134, 140, 16, 11, 2, 118, 11, 19, 158, 129, 132);
    WinSetDrawWindow(windows[2]);
    saved(9, 19, 32, 44, 2, 62, 38, 43, 38, 25, -1);
    WinSetDrawWindow(windows[2]);
    saved(28, 65, 16, 5, 1, 46, 35, 27, 76, 42, 69);
    told(24);
    saved(27, 33, 16, 39, 0, 26, -2, 41, 14, 21, 42);
    saved(126, 54, 16, 39, 0, 170, 144, 42, 28, 143, 52);
    WinSetClip(box(62, 6, 3, 11));
    WinCopyRectangle(windows[0], windows[0], box(62, 45, 90, 88), 84, 98, 1);
    saved(150, 71, 8, 43, 0, 16, 161, 89, 7, 143, 75);
    saved(121, 17, 16, 102, 0, -3, 52, 2, 22, 125, -2);
    WinDrawRectangle(box(130, 22, 64, 40), 8);
    WinSetDrawWindow(windows[0]);
    WinEraseLine(51, -8, 93, -8);
    told(25);
    bitmap(10006, 167, 50);
    WinEraseRectangleFrame(popupFrame, box(13, 33, 88, 46));
    WinFillRectangle(box(106, 121, 26, 102), 1);
    WinSetDrawWindow(windows[1]);
    saved(33, 14, 10, 26, 1, 70, 13, 10, 11, 53, 14);
    WinInvertChars("Rather a long text it is, too long", 4, 18, -3);
    bitmap(10005, 35, 30);
    saved(58, 46, 2, 31, 0, 21, 62, 29, 73, 70, 57);
    WinDrawChars("gypsy quay", 5, 74, 157);
    told(26);
    saved(137, 132, 7, 23, 1, 54, 33, 33, 39, 137, 139);
    saved(6, 17, 3, 63, 1, -2, 89, 16, 33, 2, 17);
    WinFillRectangle(box(24, 39, 10, 3), 1);
    saved(27, 89, 4, 7, 0, 80, 65, 8, 7, 7, 93);
    bitmap(10004, 130, 58);
    WinSetDrawWindow(windows[0]);
    WinSetClip(box(32, 20, 156, 20));
    WinFillLine(109, 49, 109, 137);
    WinCopyRectangle(windows[1], windows[0], box(43, 43, 6, 22), 139, 102, 6);
    told(27);
    behind(27, 56, 77);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinSetDrawWindow(windows[0]);
    WinInvertLine(52, 99, 52, 128);
    WinSetDrawWindow(windows[1]);
    WinResetClip();
    WinSetDrawWindow(windows[2]);
    WinDrawRectangle(box(31, 7, 31, 27), 0);
    WinSetDrawWindow(windows[1]);
    WinEraseChars("Rather a long text it is, too long", 4, 64, 42);
    bitmap(10004, 42, 52);
    WinSetDrawWindow(windows[1]);
    saved(13, 0, 32, 3, 2, 52, 54, 34, 45, 21, -15);
    bitmap(10004, 27, 43);
    WinSetDrawWindow(windows[0]);
    saved(124, 77, 14, 70, 1, 145, 150, 49, 143, 141, 76);
    told(28);
    WinDrawGrayRectangleFrame(dialogFrame, box(33, 75, 25, 48));
    WinCopyRectangle(windows[0], windows[1], box(20, 3, 110, 113), 81, 12, 3);
    WinDrawRectangleFrame(simpleFrame, box(65, 55, 38, 60));
    WinSetDrawWindow(windows[1]);
    WinFillLine(35, 45, 14, 27);
    WinDrawChars("12:30 pm", 4, 17, 65);
    WinEraseChars("W", 1, 15, 4);
    WinEraseRectangle(box(36, 77, 31, 6), 2);
    WinFillLine(-10, 83, 2, 78);
    told(29);
    WinDrawChars("W", 1, -8, 64);
    WinSetClip(box(78, 63, 10, 61));
    bitmap(10006, 72, -1);
    WinEraseRectangle(box(5, 26, 32, 93), 0);
    saved(13, 38, 48, 56, 0, 60, 19, 11, 73, 26, 27);
    WinSetDrawWindow(windows[0]);
    WinEraseLine(122, 131, 165, 40);
    WinResetClip();
    WinSetDrawWindow(windows[1]);
    WinFillLine(13, 85, -5, 85);
    told(30);
    saved(32, 85, 16, 3, 1, 22, 62, 47, 45, 28, 99);
    WinDrawRectangle(box(77, 67, 3, 10), 0);
    WinFillRectangle(box(35, 50, 35, 28), 0);
    saved(1, 1, 16, 31, 2, 62, 49, 65, 79, 8, 4);
    WinInvertChars("W", 1, 45, 77);
    saved(2, 5, 16, 32, 2, -1, -3, 25, 42, 21, -13);
    saved(21, 27, 16, 44, 0, 61, 57, 5, 37, 31, 24);
    WinResetClip();
    told(31);
    behind(31, 56, 77);
    saved(92, 113, 32, 30, 2, 14, -5, 7, 71, 89, 125);
    saved(23, 16, 2, 18, 0, 35, 40, 4, 52, 14, 1);
    saved(68, 31, 64, 44, 1, 55, 164, 7, 3, 87, 22);
    WinCopyRectangle(windows[2], windows[1], box(12, 33, 30, 5), -10, 64, 3);
    WinEraseRectangle(box(25, 86, 63, 68), 5);
    WinSetDrawWindow(windows[0]);
    WinDrawChars("W", 1, 119, 4);
    WinInvertLine(33, 60, 36, 145);
    WinEraseLine(146, 65, 146, 159);
    told(32);
    saved(26, 44, 112, 31, 2, 9, 32, 2, 2, 30, 30);
    WinDrawChars("fjord", 2, -7, 23);
    WinInvertRectangleFrame(rectangleFrame, box(46, 47, 12, 41));
    WinCopyRectangle(windows[1], windows[2], box(44, 20, 25, 29), 11, 42, 1);
    bitmap(10006, 48, 52);
    saved(34, 54, 13, 18, 2, -9, 24, 11, 8, 34, 48);
    saved(19, 8, 16, 60, 0, 39, 70, 11, 10, 6, 1);
    WinSetDrawWindow(windows[2]);
    WinDrawChars("fjord", 1, 31, 12);
    told(33);
    saved(28, 47, 16, 9, 2, 7, -7, 54, 40, 22, 67);
    WinSetDrawWindow(windows[0]);
    saved(111, 113, 32, 25, 2, 32, 115, 145, 95, 114, 114);
    WinEraseRectangle(box(-8, 36, 49, 39), 10);
    WinEraseRectangle(box(45, 82, 36, 7), 0);
    saved(38, 36, 12, 23, 0, 25, 16, 2, 4, 39, 26);
    WinCopyRectangle(windows[1], windows[0], box(52, 71, 15, 10), 167, 68, 5);
    saved(75, 30, 16, 32, 2, 33, -3, 42, 154, 69, 48);
    saved(12, 5, 32, 38, 1, 38, 41, 17, 20, 26, -9);
    told(34);
    saved(2, 74, 32, 9, 2, 21, 89, 8, 3, 0, 62);
    bitmap(10007, -10, 16);
    WinSetDrawWindow(windows[1]);
    saved(42, 27, 16, 13, 0, 76, 89, 10, 11, 32, 29);
    WinSetDrawWindow(windows[1]);
    WinResetClip();
    saved(59, 8, 8, 20, 2, 5, 62, 8, 14, 53, 16);
    WinSetDrawWindow(windows[0]);
    bitmap(10004, 125, 65);
    saved(29, 62, 96, 86, 0, -11, 145, 127, 113, 20, 67);
    WinInvertChars("W", 1, 10, 108);
    told(35);
    behind(35, 56, 77);
    WinSetClip(box(69, 162, 145, 140));
    bitmap(10005, 117, 146);
    bitmap(10007, 30, 108);
    WinDrawRectangleFrame(popupFrame, box(-6, 4, 8, 11));
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[2], windows[0], box(33, 31, 22, 8), 151, 18, 4);
    saved(80, 130, 32, 26, 0, 117, 51, 42, 45, 98, 115);
    WinSetDrawWindow(windows[0]);
    saved(119, 82, 16, 57, 0, 95, 117, 36, 67, 139, 76);
    saved(26, 138, 112, 16, 0, -5, 33, 7, 3, 29, 149);
    told(36);
    WinSetDrawWindow(windows[0]);
    saved(44, 20, 48, 103, 0, 33, 94, 2, 6, 46, 38);
    saved(1, 47, 96, 21, 1, 42, 124, 86, 128, 9, 34);
    WinInvertChars("gypsy quay", 9, 6, 86);
    WinCopyRectangle(windows[0], windows[1], box(24, 107, 89, 15), 74, 24, 4);
    WinDrawChars("gypsy quay", 5, 22, 83);
    bitmap(10004, 24, 101);
    saved(44, 5, 16, 86, 0, 75, 91, 10, 3, 45, 21);
    saved(123, 114, 6, 14, 2, 16, -1, 83, 70, 120, 124);
    told(37);
    saved(33, 10, 16, 35, 1, 26, 49, 47, 27, 42, 19);
    WinSetDrawWindow(windows[2]);
    WinDrawChars("Rather a long text it is, too long", 14, 59, 40);
    WinSetDrawWindow(windows[1]);
    WinDrawChars("gypsy quay", 2, -12, 77);
    WinResetClip();
    WinSetDrawWindow(windows[0]);
    WinEraseChars("gypsy quay", 8, 119, 140);
    WinEraseRectangleFrame(popupFrame, box(4, 89, 143, 155));
    saved(46, 108, 96, 16, 0, 157, 2, 8, 5, 62, 126);
    saved(101, 62, 11, 79, 0, 123, 49, 93, 30, 113, 55);
    told(38);
    WinDrawLine(29, 98, 17, 98);
    WinEraseLine(116, 21, -12, 21);
    WinFillRectangle(box(26, 58, 7, 0), 0);
    WinDrawRectangleFrame(noFrame, box(15, 69, 83, 29));
    saved(63, 30, 16, 105, 2, 41, 165, 87, 83, 48, 23);
    saved(47, 15, 3, 41, 0, -8, 78, 14, 6, 49, 21);
    WinCopyRectangle(windows[1], windows[0], box(59, 84, 6, 14), 85, 102, 0);
    saved(30, 65, 96, 43, 1, 26, 99, 130, 28, 23, 85);
    told(39);
    behind(39, 56, 77);
    WinDrawChars("W", 1, -6, 98);
    bitmap(10004, 27, 53);
    WinDrawRectangleFrame(boldRoundFrame, box(63, 26, 8, 0));
    bitmap(10004, 31, 25);
    saved(18, 53, 15, 30, 0, 69, 6, 1, 45, 4, 51);
    WinDrawLine(20, 169, 20, 92);
    WinSetDrawWindow(windows[0]);
    saved(24, 28, 11, 50, 1, 71, 36, 4, 5, 22, 16);
    WinDrawChars("gypsy quay", 5, 25, 60);
    told(40);
    WinDrawRectangleFrame(roundFrame, box(17, 29, 44, 73));
    WinResetClip();
    WinSetDrawWindow(windows[0]);
    bitmap(10006, 109, 162);
    saved(1, 78, 128, 73, 1, 95, 7, 71, 64, 15, 66);
    WinEraseChars("gypsy quay", 6, 5, 70);
    WinFillRectangle(box(76, 35, 54, 58), 3);
    WinSetDrawWindow(windows[1]);
    WinEraseRectangleFrame(simpleFrame, box(70, 54, 2, 8));
    WinCopyRectangle(windows[2], windows[1], box(9, 54, 18, 11), 50, 92, 1);
    told(41);

    alertsClose();
    probeEnd();
    return 0;
}
