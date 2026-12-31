/*
 * Drawing calls made in a pseudo-random order, seed 7: lines, rectangles,
 * frames, text, bitmaps, copies and scrolls, each in its kinds, with clips,
 * patterns, fonts and underlines, in the display, a window on it and one
 * off it. After every 4 of them the draw window's clip and pattern, what a
 * scroll said it vacated, and the screen by hash (picture.h), the window off
 * it copied there first.
 */

#include "probe.h"
#include "picture.h"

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
    windows[0] = WinGetDisplayWindow();
    windows[1] = WinCreateWindow(box(8, 11, 81, 49), simpleFrame, false, false, &error);
    windows[2] = WinCreateOffscreenWindow(90, 113, screenFormat, &error);
    WinSetDrawWindow(windows[2]);
    WinEraseWindow();

    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinCopyRectangle(windows[0], windows[0], box(61, 23, 71, 109), 12, 81, 0);
    WinCopyRectangle(windows[0], windows[0], box(56, 11, 72, 35), 19, 45, 2);
    WinDrawGrayRectangleFrame(simpleFrame, box(126, 18, 144, 47));
    WinCopyRectangle(windows[1], windows[0], box(59, 37, 15, 6), 4, 132, 2);
    told(0);
    WinSetDrawWindow(windows[0]);
    scroll(73, 18, 16, 132, winRight, 5);
    WinInvertChars("Rather a long text it is, too long", 32, 26, 113);
    WinFillLine(104, 5, 3, 167);
    bitmap(10005, 60, 171);
    told(1);
    WinCopyRectangle(windows[1], windows[0], box(63, 5, 6, 29), 114, 3, 3);
    WinCopyRectangle(windows[0], windows[0], box(38, 21, 23, 39), 23, 98, 1);
    WinCopyRectangle(windows[2], windows[0], box(47, 78, 37, 21), -9, 112, 1);
    WinSetUnderlineMode((UnderlineModeType)1);
    told(2);
    scroll(41, 28, 44, 14, winUp, 0);
    WinCopyRectangle(windows[0], windows[0], box(64, 88, 78, 47), 125, 13, 3);
    WinSetDrawWindow(windows[1]);
    WinDrawChars("12:30 pm", 1, 47, 49);
    WinSetDrawWindow(windows[2]);
    WinDrawGrayLine(34, 25, 77, 54);
    told(3);
    behind(3, 90, 113);
    WinDrawRectangleFrame(noFrame, box(56, 116, 29, 79));
    WinInvertLine(90, 46, 89, 46);
    WinResetClip();
    WinSetDrawWindow(windows[2]);
    WinDrawLine(66, -12, 94, 18);
    told(4);
    WinCopyRectangle(windows[1], windows[2], box(51, 5, 24, 11), 10, 99, 1);
    WinSetClip(box(-9, 26, 60, 104));
    WinFillRectangle(box(58, 21, 11, 10), 5);
    WinEraseChars("Rather a long text it is, too long", 9, 12, 42);
    told(5);
    WinSetDrawWindow(windows[2]);
    pattern(0x2179B37D, 0x8825AE56);
    WinSetDrawWindow(windows[2]);
    WinEraseRectangle(box(-10, 100, 78, 1), 0);
    WinSetDrawWindow(windows[2]);
    FntSetFont((FontID)7);
    WinSetDrawWindow(windows[1]);
    WinInvertLine(-7, 0, 44, 29);
    told(6);
    WinSetDrawWindow(windows[1]);
    pattern(0xE064A114, 0xE040015C);
    WinCopyRectangle(windows[1], windows[1], box(40, 4, 16, 28), 21, 59, 0);
    WinSetDrawWindow(windows[1]);
    bitmap(10005, 88, 3);
    WinEraseRectangle(box(5, 47, 1, 6), 0);
    told(7);
    behind(7, 90, 113);
    WinSetDrawWindow(windows[1]);
    WinEraseLine(53, 39, 31, 58);
    WinDrawRectangleFrame(simpleFrame, box(67, 25, 9, 8));
    WinDrawChars("12:30 pm", 8, -7, 11);
    WinDrawChars("gypsy quay", 5, -1, 23);
    told(8);
    WinSetDrawWindow(windows[0]);
    WinDrawChars("fjord", 1, 5, 55);
    WinDrawChars("fjord", 3, 49, 16);
    pattern(0x8D118E37, 0xFA619774);
    WinSetDrawWindow(windows[1]);
    WinSetUnderlineMode((UnderlineModeType)2);
    told(9);
    WinCopyRectangle(windows[1], windows[1], box(6, 8, 2, 5), 17, 31, 5);
    pattern(0xABA8B9B3, 0xF88EDE10);
    WinInvertChars("Rather a long text it is, too long", 21, 19, 25);
    WinSetDrawWindow(windows[1]);
    pattern(0xA7F0C99E, 0x33736DCC);
    told(10);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[0], windows[0], box(76, 77, 81, 30), 11, 55, 0);
    WinResetClip();
    pattern(0x23A9A9DA, 0xE8EE65A1);
    WinDrawRectangleFrame(simpleFrame, box(117, 133, 5, 150));
    told(11);
    behind(11, 90, 113);
    WinSetDrawWindow(windows[2]);
    WinSetUnderlineMode((UnderlineModeType)1);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinSetDrawWindow(windows[1]);
    WinFillLine(18, 14, 49, 24);
    WinSetDrawWindow(windows[2]);
    WinDrawRectangle(box(6, 72, 89, 39), 0);
    told(12);
    WinInvertChars("fjord", 4, 50, 56);
    WinResetClip();
    WinInvertLine(92, 117, 92, 11);
    bitmap(10005, 34, 21);
    told(13);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    scroll(51, 38, 10, 54, winLeft, 12);
    WinDrawLine(95, 72, 95, 62);
    WinDrawChars("gypsy quay", 5, 99, 7);
    WinCopyRectangle(windows[0], windows[2], box(102, 141, 36, 7), 7, 51, 5);
    told(14);
    WinSetDrawWindow(windows[2]);
    WinResetClip();
    WinDrawChars("12:30 pm", 5, 4, 31);
    WinSetUnderlineMode((UnderlineModeType)1);
    FntSetFont((FontID)0);
    told(15);
    behind(15, 90, 113);
    WinEraseRectangleFrame(boldRoundFrame, box(91, 39, 53, 50));
    pattern(0xA12F3A94, 0xCA51E152);
    WinCopyRectangle(windows[1], windows[2], box(2, 8, 5, 28), 15, 11, 5);
    scroll(31, 100, 7, 4, winDown, 4);
    told(16);
    scroll(10, 70, 6, 1, winDown, 7);
    WinCopyRectangle(windows[2], windows[2], box(14, 12, 10, 39), -8, 65, 4);
    scroll(35, 40, 42, 32, winRight, 16);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[0], windows[0], box(65, 58, 86, 55), -5, 93, 2);
    told(17);
    WinSetDrawWindow(windows[0]);
    pattern(0x114340FF, 0x34893498);
    WinEraseChars("gypsy quay", 10, 39, 67);
    WinSetDrawWindow(windows[0]);
    WinDrawLine(112, 94, 42, 94);
    WinInvertRectangle(box(35, 88, 81, 29), 0);
    told(18);
    WinSetDrawWindow(windows[2]);
    WinDrawChars("12:30 pm", 2, 55, 107);
    WinSetDrawWindow(windows[1]);
    WinEraseRectangleFrame(boldRoundFrame, box(-2, 32, 16, 36));
    WinDrawGrayRectangleFrame(boldRoundFrame, box(27, 43, 11, 7));
    WinDrawLine(48, -9, 36, -8);
    told(19);
    behind(19, 90, 113);
    WinFillLine(83, -4, 21, -4);
    WinCopyRectangle(windows[1], windows[1], box(55, 31, 5, 16), 91, -4, 1);
    WinSetDrawWindow(windows[2]);
    WinEraseLine(26, 26, 53, 26);
    WinSetDrawWindow(windows[0]);
    WinDrawLine(111, 129, 111, 147);
    told(20);
    WinSetUnderlineMode((UnderlineModeType)1);
    WinDrawRectangleFrame(rectangleFrame, box(56, 83, 67, 51));
    pattern(0x86BC2B99, 0x3B3BC813);
    scroll(95, 10, 38, 60, winUp, 1);
    told(21);
    WinSetDrawWindow(windows[2]);
    WinDrawGrayLine(12, 7, 12, 77);
    WinDrawRectangleFrame(noFrame, box(-7, 40, 5, 77));
    WinSetUnderlineMode((UnderlineModeType)0);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[2], windows[1], box(34, 52, 19, 43), 72, 58, 2);
    told(22);
    WinEraseRectangleFrame(dialogFrame, box(-6, 27, 46, 27));
    WinCopyRectangle(windows[2], windows[1], box(46, 58, 11, 9), -12, 43, 0);
    WinSetDrawWindow(windows[0]);
    WinEraseRectangle(box(152, 89, 9, 5), 0);
    WinDrawChars("W", 1, 29, 121);
    told(23);
    behind(23, 90, 113);
    WinInvertRectangleFrame(roundFrame, box(143, 150, 159, 42));
    WinCopyRectangle(windows[1], windows[0], box(15, 9, 32, 13), 38, 109, 0);
    WinSetUnderlineMode((UnderlineModeType)2);
    WinDrawRectangle(box(51, 96, 95, 115), 0);
    told(24);
    WinSetDrawWindow(windows[1]);
    WinSetClip(box(47, 18, 80, 30));
    WinSetDrawWindow(windows[1]);
    WinFillLine(43, 34, 43, 4);
    WinDrawRectangle(box(80, 53, 8, 6), 0);
    WinEraseRectangle(box(66, 2, 7, 4), 0);
    told(25);
    WinSetDrawWindow(windows[1]);
    scroll(18, 16, 33, 31, winDown, 18);
    WinEraseChars("Rather a long text it is, too long", 11, 52, 18);
    scroll(71, 33, 10, 4, winLeft, 17);
    WinFillLine(38, 35, 38, 17);
    told(26);
    WinDrawGrayLine(25, 54, 25, -8);
    WinInvertLine(43, 41, -6, 41);
    WinResetClip();
    WinSetDrawWindow(windows[0]);
    WinInvertChars("12:30 pm", 1, 169, 26);
    told(27);
    behind(27, 90, 113);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinSetDrawWindow(windows[2]);
    WinDrawLine(32, 101, -7, 3);
    WinSetDrawWindow(windows[0]);
    pattern(0xA5C8E5C5, 0xA43DEDE7);
    WinSetClip(box(144, 32, 17, 77));
    WinSetDrawWindow(windows[1]);
    WinDrawChars("W", 1, 83, 47);
    told(28);
    WinCopyRectangle(windows[2], windows[1], box(66, 33, 10, 28), 83, 21, 0);
    WinEraseChars("W", 1, -11, 9);
    WinCopyRectangle(windows[2], windows[1], box(29, 73, 57, 20), 36, 56, 6);
    WinSetDrawWindow(windows[2]);
    WinFillRectangle(box(62, 7, 22, 19), 1);
    told(29);
    WinInvertLine(32, 24, 77, 24);
    WinCopyRectangle(windows[0], windows[2], box(63, 52, 27, 15), 13, 124, 0);
    WinSetDrawWindow(windows[2]);
    WinDrawGrayRectangleFrame(boldRoundFrame, box(-1, 61, 17, 13));
    bitmap(10006, 21, -7);
    told(30);
    WinCopyRectangle(windows[0], windows[2], box(111, 132, 7, 12), 65, 116, 3);
    WinFillRectangle(box(56, 43, 12, 74), 0);
    WinSetDrawWindow(windows[0]);
    WinSetClip(box(61, 1, 7, 1));
    WinEraseRectangleFrame(rectangleFrame, box(119, 54, 41, 73));
    told(31);
    behind(31, 90, 113);
    WinSetDrawWindow(windows[2]);
    bitmap(10004, 86, 8);
    WinDrawChars("12:30 pm", 7, 38, 10);
    WinEraseLine(68, 47, 32, 71);
    WinDrawRectangleFrame(boldRoundFrame, box(82, 70, 7, 11));
    told(32);
    WinEraseRectangle(box(101, 48, 35, 39), 0);
    WinDrawChars("gypsy quay", 2, 80, 71);
    WinSetDrawWindow(windows[0]);
    WinInvertRectangle(box(25, 65, 112, 71), 10);
    WinSetDrawWindow(windows[1]);
    scroll(2, 9, 33, 39, winRight, 0);
    told(33);
    WinFillRectangle(box(43, 41, 75, 15), 0);
    WinInvertRectangle(box(21, 0, 32, 26), 0);
    WinInvertRectangle(box(49, 46, 6, 8), 0);
    WinEraseRectangle(box(37, 50, 14, 3), 0);
    told(34);
    pattern(0x57C52302, 0x690C9BF8);
    WinFillRectangle(box(46, 14, 24, 26), 0);
    WinCopyRectangle(windows[2], windows[1], box(45, 74, 17, 7), -5, 20, 1);
    WinDrawLine(39, 55, 91, 12);
    told(35);
    behind(35, 90, 113);
    WinSetUnderlineMode((UnderlineModeType)1);
    WinResetClip();
    WinDrawGrayLine(23, 33, 23, 34);
    bitmap(10004, -5, -2);
    told(36);
    WinDrawRectangleFrame(noFrame, box(14, -3, 33, 39));
    WinSetUnderlineMode((UnderlineModeType)0);
    WinSetUnderlineMode((UnderlineModeType)1);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    told(37);
    WinSetDrawWindow(windows[2]);
    WinSetClip(box(98, -11, 5, 7));
    WinDrawGrayLine(35, 97, -10, -1);
    WinInvertRectangle(box(0, 118, 19, 5), 1);
    WinSetDrawWindow(windows[2]);
    WinDrawGrayRectangleFrame(roundFrame, box(34, 75, 68, 71));
    told(38);
    WinCopyRectangle(windows[1], windows[2], box(64, 17, 17, 23), 20, 1, 1);
    WinEraseLine(89, 18, 88, -2);
    WinInvertLine(-6, 90, 88, 116);
    WinSetDrawWindow(windows[2]);
    WinEraseRectangle(box(77, 9, 10, 10), 1);
    told(39);
    behind(39, 90, 113);
    WinInvertChars("fjord", 3, 41, 13);
    WinSetDrawWindow(windows[0]);
    WinFillRectangle(box(69, -7, 149, 14), 0);
    WinFillRectangle(box(91, 102, 10, 6), 0);
    WinFillLine(128, 14, 128, -11);
    told(40);
    WinSetDrawWindow(windows[0]);
    WinEraseRectangleFrame(dialogFrame, box(43, 19, 0, 4));
    WinSetClip(box(0, 81, 38, 22));
    WinCopyRectangle(windows[1], windows[0], box(39, 38, 11, 8), 53, 1, 4);
    WinSetDrawWindow(windows[1]);
    WinInvertRectangle(box(61, 44, 22, 10), 0);
    told(41);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinInvertChars("Rather a long text it is, too long", 4, 8, 41);
    WinEraseChars("fjord", 2, 71, 30);
    WinInvertChars("Rather a long text it is, too long", 28, 75, 36);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    told(42);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[1], windows[2], box(26, 16, 38, 1), 50, 85, 6);
    pattern(0xE59D2552, 0x42715046);
    WinEraseLine(54, 70, 11, 62);
    bitmap(10007, 97, 26);
    told(43);
    behind(43, 90, 113);
    WinInvertLine(7, 68, 7, -4);
    WinInvertRectangle(box(60, 42, 36, 55), 7);
    WinSetUnderlineMode((UnderlineModeType)2);
    WinFillLine(96, 4, 20, 69);
    told(44);
    WinDrawRectangleFrame(simpleFrame, box(11, 102, 48, 31));
    WinEraseChars("fjord", 1, 33, 3);
    WinSetDrawWindow(windows[1]);
    WinFillRectangle(box(84, -12, 39, 38), 0);
    WinDrawRectangle(box(20, 37, 7, 6), 1);
    told(45);
    bitmap(10005, 12, -8);
    WinEraseChars("W", 1, 0, 37);
    FntSetFont((FontID)1);
    WinInvertChars("W", 1, 40, 19);
    told(46);
    WinSetDrawWindow(windows[1]);
    WinInvertRectangleFrame(roundFrame, box(49, 2, 8, 0));
    WinDrawRectangleFrame(simpleFrame, box(3, 20, 47, 28));
    WinDrawLine(41, 8, 44, 8);
    WinDrawGrayRectangleFrame(popupFrame, box(55, 24, 6, 0));
    told(47);
    behind(47, 90, 113);
    WinSetDrawWindow(windows[0]);
    WinSetClip(box(121, 46, 51, 154));
    WinSetDrawWindow(windows[0]);
    WinDrawLine(144, 159, 165, 121);
    WinInvertRectangle(box(76, 73, 127, 24), 7);
    WinSetDrawWindow(windows[2]);
    WinDrawLine(94, 81, 33, 121);
    told(48);
    WinSetDrawWindow(windows[2]);
    WinInvertLine(19, 70, 25, 15);
    WinSetDrawWindow(windows[2]);
    WinDrawRectangle(box(5, -7, 1, 3), 0);
    scroll(66, 30, 23, 57, winUp, 11);
    WinDrawRectangle(box(79, 33, 1, 7), 0);
    told(49);
    WinSetDrawWindow(windows[0]);
    scroll(101, 42, 53, 3, winRight, 22);
    WinInvertChars("12:30 pm", 7, 142, 122);
    WinEraseLine(1, 71, 81, 71);
    WinSetDrawWindow(windows[2]);
    WinFillLine(-10, 45, -8, 56);
    told(50);
    WinInvertChars("gypsy quay", 6, -8, 13);
    FntSetFont((FontID)1);
    FntSetFont((FontID)2);
    WinSetClip(box(13, 81, 71, 39));
    told(51);
    behind(51, 90, 113);
    WinSetDrawWindow(windows[1]);
    WinEraseRectangle(box(16, 12, 50, 38), 5);
    WinFillRectangle(box(29, 50, 28, 19), 0);
    WinSetDrawWindow(windows[1]);
    WinFillRectangle(box(44, -5, 57, 23), 0);
    WinSetDrawWindow(windows[2]);
    WinDrawChars("fjord", 4, 82, 27);
    told(52);
    WinResetClip();
    WinFillRectangle(box(7, 94, 36, 112), 0);
    WinSetUnderlineMode((UnderlineModeType)2);
    WinSetDrawWindow(windows[2]);
    WinFillRectangle(box(96, 115, 39, 24), 0);
    told(53);
    WinDrawGrayRectangleFrame(rectangleFrame, box(62, 47, 5, 5));
    WinSetUnderlineMode((UnderlineModeType)2);
    WinDrawGrayLine(33, -2, 33, 46);
    WinDrawChars("fjord", 2, 71, 27);
    told(54);
    WinEraseChars("fjord", 2, 34, 7);
    bitmap(10004, 92, 118);
    WinCopyRectangle(windows[0], windows[2], box(150, 3, 1, 51), -11, -12, 1);
    WinEraseRectangleFrame(popupFrame, box(58, 56, 69, 66));
    told(55);
    behind(55, 90, 113);

    probeEnd();
    return 0;
}
