/*
 * Drawing calls made in a pseudo-random order, seed 3: lines, rectangles,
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
    windows[1] = WinCreateWindow(box(79, 32, 70, 99), roundFrame, false, false, &error);
    windows[2] = WinCreateOffscreenWindow(56, 77, screenFormat, &error);
    WinSetDrawWindow(windows[2]);
    WinEraseWindow();

    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinEraseRectangleFrame(popupFrame, box(4, 143, 7, 4));
    pattern(0x63D2E490, 0xBDC2AE99);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[1], windows[0], box(46, 73, 15, 5), 28, 139, 2);
    WinSetDrawWindow(windows[0]);
    bitmap(10007, 114, 43);
    told(0);
    WinInvertRectangle(box(74, 162, 8, 72), 0);
    WinDrawChars("Rather a long text it is, too long", 5, 134, 133);
    WinDrawLine(151, 111, 63, 97);
    WinDrawChars("fjord", 1, -1, 84);
    told(1);
    WinInvertChars("fjord", 2, 7, 15);
    WinCopyRectangle(windows[2], windows[0], box(38, 13, 17, 35), 74, 68, 3);
    WinSetUnderlineMode((UnderlineModeType)0);
    WinInvertChars("12:30 pm", 6, 68, -7);
    told(2);
    WinInvertChars("12:30 pm", 6, 59, 113);
    WinSetDrawWindow(windows[0]);
    WinDrawRectangle(box(68, 82, 68, 77), 0);
    WinCopyRectangle(windows[2], windows[0], box(44, 12, 2, 42), 163, 21, 2);
    WinInvertRectangleFrame(roundFrame, box(45, 100, 44, 21));
    told(3);
    behind(3, 56, 77);
    WinInvertRectangle(box(18, -4, 49, 81), 0);
    pattern(0xCB3A88F6, 0xD997C6F7);
    WinEraseRectangle(box(76, 150, 108, 146), 6);
    WinSetDrawWindow(windows[2]);
    pattern(0xF69F28D8, 0x49FEA54B);
    told(4);
    WinEraseLine(17, -4, -8, -4);
    WinInvertLine(-11, 49, 55, 56);
    WinSetDrawWindow(windows[0]);
    FntSetFont((FontID)0);
    WinDrawGrayRectangleFrame(popupFrame, box(20, -11, 147, 103));
    told(5);
    WinDrawLine(96, 1, 96, 0);
    WinCopyRectangle(windows[2], windows[0], box(24, 38, 24, 17), 10, 119, 1);
    WinEraseLine(97, 19, 97, 33);
    WinSetClip(box(126, 85, 12, 111));
    told(6);
    WinDrawGrayLine(165, 95, 96, 45);
    pattern(0xCADF4619, 0x605DAFD9);
    WinCopyRectangle(windows[0], windows[0], box(134, 23, 19, 26), 69, 132, 5);
    WinSetClip(box(33, -6, 32, 7));
    told(7);
    behind(7, 56, 77);
    WinDrawRectangleFrame(popupFrame, box(136, 64, 10, 145));
    WinDrawRectangleFrame(dialogFrame, box(129, 3, 145, 47));
    WinSetDrawWindow(windows[2]);
    WinEraseLine(38, 20, 38, 52);
    pattern(0xAF80D1CB, 0x7BD521E9);
    told(8);
    WinSetDrawWindow(windows[1]);
    pattern(0xF3608D48, 0x716BF4A3);
    WinInvertChars("W", 1, 11, 5);
    WinCopyRectangle(windows[0], windows[1], box(44, 145, 47, 4), 62, 62, 2);
    scroll(37, 83, 2, 16, winUp, 27);
    told(9);
    WinDrawLine(81, 100, 81, 97);
    WinEraseChars("W", 1, 5, 11);
    WinDrawLine(-2, 3, -9, 3);
    WinSetDrawWindow(windows[2]);
    WinDrawGrayLine(50, 38, 43, 2);
    told(10);
    WinSetDrawWindow(windows[2]);
    WinInvertChars("gypsy quay", 10, 35, 74);
    WinEraseRectangle(box(2, 73, 23, 8), 0);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[2], windows[2], box(19, 23, 30, 31), 46, 3, 2);
    WinCopyRectangle(windows[1], windows[2], box(6, 34, 35, 50), -4, 1, 0);
    told(11);
    behind(11, 56, 77);
    WinCopyRectangle(windows[1], windows[2], box(34, 8, 23, 64), -7, 49, 6);
    WinEraseRectangle(box(7, 22, 44, 15), 0);
    WinFillRectangle(box(60, 41, 26, 17), 0);
    bitmap(10006, 57, 55);
    told(12);
    WinSetDrawWindow(windows[1]);
    WinInvertChars("12:30 pm", 8, 40, 109);
    WinSetDrawWindow(windows[0]);
    WinDrawRectangleFrame(noFrame, box(150, -12, 10, 3));
    WinEraseRectangle(box(-3, 116, 114, 29), 0);
    pattern(0x13ED14BE, 0x7FA421EF);
    told(13);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinDrawLine(74, 70, 171, 70);
    WinCopyRectangle(windows[0], windows[0], box(51, 41, 51, 64), 39, 99, 3);
    WinCopyRectangle(windows[1], windows[0], box(11, 58, 58, 3), 125, 96, 5);
    WinDrawGrayRectangleFrame(noFrame, box(82, 102, 153, 103));
    told(14);
    pattern(0x2B141FA1, 0xA2FFEFAC);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[1], windows[0], box(20, 52, 3, 46), 143, 31, 5);
    WinSetDrawWindow(windows[1]);
    WinDrawRectangleFrame(boldRoundFrame, box(-7, 38, 29, 31));
    WinDrawChars("12:30 pm", 5, 32, 104);
    told(15);
    behind(15, 56, 77);
    WinSetDrawWindow(windows[1]);
    WinInvertLine(68, 32, 1, 32);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinCopyRectangle(windows[0], windows[0], box(75, 47, 53, 15), 77, 156, 4);
    WinCopyRectangle(windows[2], windows[0], box(22, 23, 24, 52), 73, 125, 3);
    told(16);
    WinCopyRectangle(windows[1], windows[0], box(2, 19, 22, 3), 101, 167, 6);
    WinFillLine(165, 161, 144, 0);
    WinFillRectangle(box(82, -12, 6, 1), 0);
    WinSetDrawWindow(windows[2]);
    WinDrawLine(14, 18, 14, 17);
    told(17);
    WinSetDrawWindow(windows[2]);
    FntSetFont((FontID)1);
    WinFillLine(-7, 2, 1, 47);
    scroll(7, 37, 39, 29, winRight, 6);
    WinSetDrawWindow(windows[0]);
    WinFillLine(106, 64, 129, 163);
    told(18);
    WinSetDrawWindow(windows[2]);
    WinDrawLine(15, 19, 20, 15);
    WinCopyRectangle(windows[1], windows[2], box(57, 52, 8, 38), 66, 47, 0);
    WinResetClip();
    WinDrawChars("W", 1, 23, 50);
    told(19);
    behind(19, 56, 77);
    WinInvertChars("12:30 pm", 3, 40, 44);
    WinEraseChars("gypsy quay", 6, 47, 48);
    FntSetFont((FontID)0);
    WinSetDrawWindow(windows[1]);
    WinInvertChars("12:30 pm", 1, 33, 88);
    told(20);
    WinCopyRectangle(windows[2], windows[1], box(16, 43, 3, 2), 0, 45, 3);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[2], windows[2], box(21, 17, 18, 2), 9, 85, 1);
    WinSetDrawWindow(windows[1]);
    pattern(0x6A17ECF7, 0x5EFD7111);
    WinSetUnderlineMode((UnderlineModeType)1);
    told(21);
    WinFillRectangle(box(23, 90, 37, 68), 5);
    WinSetDrawWindow(windows[1]);
    FntSetFont((FontID)0);
    bitmap(10004, 78, 84);
    WinCopyRectangle(windows[1], windows[1], box(3, 34, 28, 5), 70, 45, 2);
    told(22);
    WinResetClip();
    WinSetDrawWindow(windows[0]);
    WinDrawGrayLine(166, 122, 166, 165);
    WinEraseRectangle(box(106, 56, 144, 13), 3);
    WinSetDrawWindow(windows[2]);
    WinFillRectangle(box(10, 76, 44, 51), 0);
    told(23);
    behind(23, 56, 77);
    WinSetDrawWindow(windows[2]);
    FntSetFont((FontID)1);
    WinCopyRectangle(windows[1], windows[2], box(60, 77, 2, 7), 11, -9, 0);
    WinResetClip();
    scroll(34, 68, 10, 8, winDown, 17);
    told(24);
    WinDrawChars("Rather a long text it is, too long", 9, 37, 13);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[2], windows[0], box(43, 47, 9, 23), 92, 145, 6);
    WinDrawGrayRectangleFrame(roundFrame, box(106, 126, 84, 38));
    bitmap(10006, 83, 151);
    told(25);
    WinDrawGrayRectangleFrame(roundFrame, box(64, 57, 9, 8));
    pattern(0x856944C4, 0x7109C583);
    WinDrawGrayLine(1, 5, 48, 85);
    WinCopyRectangle(windows[2], windows[0], box(35, 46, 1, 10), 2, 128, 2);
    told(26);
    WinDrawRectangleFrame(boldRoundFrame, box(90, 100, 27, 150));
    WinSetDrawWindow(windows[0]);
    WinSetUnderlineMode((UnderlineModeType)2);
    WinCopyRectangle(windows[0], windows[0], box(121, 35, 20, 37), 42, 100, 4);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    told(27);
    behind(27, 56, 77);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinDrawGrayLine(118, 150, 4, 101);
    WinSetDrawWindow(windows[0]);
    WinDrawGrayRectangleFrame(rectangleFrame, box(71, 110, 25, 85));
    WinInvertLine(10, 1, 34, 47);
    WinDrawChars("fjord", 5, 76, 104);
    told(28);
    WinCopyRectangle(windows[1], windows[0], box(40, 24, 16, 28), 146, 120, 1);
    WinDrawChars("W", 1, 104, 18);
    WinDrawRectangleFrame(boldRoundFrame, box(86, 162, 15, 61));
    scroll(44, 144, 22, 8, winRight, 22);
    told(29);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[2], windows[2], box(11, 38, 29, 24), 34, 65, 0);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[2], windows[2], box(31, 28, 13, 33), 46, 50, 3);
    WinInvertChars("gypsy quay", 9, 67, 49);
    WinSetDrawWindow(windows[1]);
    bitmap(10005, 49, 68);
    told(30);
    WinInvertChars("fjord", 4, 77, 85);
    bitmap(10007, 71, 25);
    WinCopyRectangle(windows[2], windows[1], box(7, 41, 36, 11), 60, 11, 2);
    FntSetFont((FontID)2);
    told(31);
    behind(31, 56, 77);
    WinCopyRectangle(windows[2], windows[1], box(32, 40, 13, 18), 77, 13, 0);
    WinResetClip();
    WinSetDrawWindow(windows[1]);
    WinDrawGrayRectangleFrame(noFrame, box(75, 11, 66, 26));
    WinEraseRectangleFrame(boldRoundFrame, box(31, 103, 11, 2));
    told(32);
    WinDrawChars("fjord", 3, 29, 94);
    WinEraseChars("fjord", 2, 44, 83);
    WinSetDrawWindow(windows[0]);
    WinDrawGrayRectangleFrame(boldRoundFrame, box(98, 151, 2, 8));
    WinSetDrawWindow(windows[2]);
    WinInvertLine(60, 83, 50, 83);
    told(33);
    WinDrawRectangle(box(65, 81, 2, 1), 0);
    WinSetDrawWindow(windows[0]);
    scroll(67, 45, 90, 106, winUp, 2);
    WinDrawChars("Rather a long text it is, too long", 3, 166, 94);
    scroll(115, 60, 1, 45, winDown, 7);
    told(34);
    WinSetDrawWindow(windows[1]);
    WinDrawGrayRectangleFrame(simpleFrame, box(0, 38, 15, 70));
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[2], windows[0], box(47, 26, 9, 38), 138, 74, 3);
    WinFillRectangle(box(4, 33, 129, 136), 9);
    WinDrawRectangle(box(66, 121, 5, 8), 0);
    told(35);
    behind(35, 56, 77);
    WinDrawLine(110, 51, 2, 169);
    WinSetDrawWindow(windows[2]);
    WinInvertRectangle(box(25, 27, 32, 39), 0);
    WinDrawRectangleFrame(simpleFrame, box(-1, 39, 3, 15));
    WinSetDrawWindow(windows[1]);
    WinDrawLine(55, 83, 74, 26);
    told(36);
    WinEraseChars("fjord", 4, 34, 74);
    WinInvertChars("12:30 pm", 4, 65, 108);
    WinDrawChars("fjord", 2, 71, 21);
    WinFillRectangle(box(-6, 66, 50, 24), 10);
    told(37);
    bitmap(10007, 43, 101);
    WinEraseLine(80, 38, 70, 38);
    WinDrawLine(36, 52, 70, 59);
    WinDrawRectangle(box(75, 90, 13, 18), 4);
    told(38);
    WinSetDrawWindow(windows[0]);
    WinEraseRectangle(box(63, 128, 109, 112), 0);
    WinDrawChars("fjord", 5, 148, 96);
    WinCopyRectangle(windows[0], windows[0], box(56, 85, 30, 12), 69, 129, 2);
    WinDrawRectangleFrame(noFrame, box(43, 126, 11, 6));
    told(39);
    behind(39, 56, 77);
    WinDrawRectangleFrame(dialogFrame, box(137, 6, 89, 53));
    WinInvertChars("fjord", 5, 17, 104);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[2], windows[0], box(22, 30, 17, 8), 67, 77, 4);
    WinDrawGrayLine(-6, 32, 17, 32);
    told(40);
    WinInvertRectangle(box(-7, 112, 113, 44), 1);
    WinCopyRectangle(windows[1], windows[0], box(23, 89, 24, 1), 110, 59, 4);
    WinEraseRectangle(box(132, 114, 3, 121), 1);
    WinSetUnderlineMode((UnderlineModeType)0);
    told(41);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    pattern(0x7395947D, 0x59382FF3);
    WinFillLine(-10, 105, -10, 14);
    WinDrawGrayRectangleFrame(dialogFrame, box(41, 0, 10, 32));
    WinDrawGrayLine(146, 65, 43, 138);
    told(42);
    WinDrawChars("Rather a long text it is, too long", 15, 121, 93);
    WinSetUnderlineMode((UnderlineModeType)1);
    scroll(103, 130, 28, 27, winDown, 29);
    WinSetDrawWindow(windows[1]);
    scroll(33, 84, 17, 10, winRight, 17);
    told(43);
    behind(43, 56, 77);
    WinSetClip(box(50, 87, 25, 39));
    WinDrawChars("gypsy quay", 4, 9, 13);
    pattern(0xABD40CE3, 0x19E0DC57);
    WinSetDrawWindow(windows[1]);
    WinResetClip();
    told(44);
    bitmap(10004, 48, 31);
    WinSetDrawWindow(windows[1]);
    WinSetClip(box(8, 29, 5, 9));
    WinFillRectangle(box(-5, -11, 30, 87), 0);
    WinCopyRectangle(windows[2], windows[1], box(44, 51, 1, 15), 19, 32, 3);
    told(45);
    WinDrawRectangle(box(70, 77, 11, 35), 2);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[0], windows[0], box(67, 94, 24, 55), 92, -1, 5);
    WinEraseRectangleFrame(boldRoundFrame, box(93, -7, 154, 92));
    WinFillRectangle(box(61, 145, 5, 11), 2);
    told(46);
    scroll(42, 103, 107, 17, winRight, 24);
    bitmap(10006, 11, 40);
    pattern(0x135063E4, 0x491B3FDA);
    WinDrawRectangleFrame(popupFrame, box(70, 142, 72, 50));
    told(47);
    behind(47, 56, 77);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[0], windows[2], box(139, 149, 10, 5), 21, 45, 4);
    WinCopyRectangle(windows[1], windows[2], box(33, 30, 11, 62), 55, 4, 0);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[1], windows[1], box(26, 38, 23, 41), -11, 60, 4);
    WinInvertRectangle(box(-3, 47, 10, 88), 5);
    told(48);
    WinInvertRectangleFrame(dialogFrame, box(18, 63, 36, 98));
    WinDrawRectangleFrame(rectangleFrame, box(29, 98, 10, 74));
    WinEraseChars("W", 1, 56, 86);
    WinDrawRectangleFrame(roundFrame, box(1, -7, 1, 8));
    told(49);
    WinSetDrawWindow(windows[2]);
    WinResetClip();
    WinEraseRectangle(box(-5, 17, 53, 46), 0);
    WinFillRectangle(box(-9, 45, 3, 1), 0);
    WinInvertRectangleFrame(roundFrame, box(28, 77, 6, 0));
    told(50);
    WinSetDrawWindow(windows[1]);
    pattern(0x4478A175, 0x1905644B);
    WinSetDrawWindow(windows[1]);
    WinDrawLine(-9, 65, -3, 106);
    WinSetDrawWindow(windows[2]);
    bitmap(10004, 30, 48);
    WinSetDrawWindow(windows[1]);
    WinSetClip(box(28, -8, 4, 1));
    told(51);
    behind(51, 56, 77);
    WinDrawRectangleFrame(boldRoundFrame, box(41, 79, 7, 33));
    WinEraseRectangleFrame(dialogFrame, box(26, 57, 49, 20));
    pattern(0x8C109115, 0xC0B73FE1);
    WinEraseRectangle(box(19, 12, 11, 9), 2);
    told(52);
    bitmap(10007, 68, 72);
    WinInvertChars("gypsy quay", 2, 38, 83);
    WinSetDrawWindow(windows[1]);
    scroll(53, 72, 16, 6, winUp, 18);
    WinDrawChars("Rather a long text it is, too long", 9, 51, 15);
    told(53);
    WinCopyRectangle(windows[1], windows[1], box(50, 1, 5, 97), 12, 80, 0);
    bitmap(10004, 40, 45);
    WinDrawLine(33, 104, 71, 95);
    WinSetDrawWindow(windows[2]);
    WinResetClip();
    told(54);
    WinSetUnderlineMode((UnderlineModeType)2);
    WinSetDrawWindow(windows[1]);
    WinDrawGrayRectangleFrame(boldRoundFrame, box(52, 0, 1, 3));
    WinEraseRectangleFrame(rectangleFrame, box(58, -7, 10, 44));
    WinEraseRectangle(box(28, 9, 46, 48), 0);
    told(55);
    behind(55, 56, 77);

    probeEnd();
    return 0;
}
