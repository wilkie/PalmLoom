/*
 * Drawing calls made in a pseudo-random order, seed 5: lines, rectangles,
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
    windows[1] = WinCreateWindow(box(85, 69, 72, 75), boldRoundFrame, false, false, &error);
    windows[2] = WinCreateOffscreenWindow(141, 118, screenFormat, &error);
    WinSetDrawWindow(windows[2]);
    WinEraseWindow();

    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[2], windows[1], box(26, 73, 32, 1), 19, 71, 5);
    WinSetDrawWindow(windows[1]);
    scroll(16, 16, 1, 56, winUp, 6);
    WinDrawRectangleFrame(dialogFrame, box(9, 9, 26, 70));
    WinSetDrawWindow(windows[1]);
    WinDrawChars("fjord", 5, 26, -10);
    told(0);
    WinFillRectangle(box(31, -4, 40, 62), 0);
    WinDrawLine(10, -5, 58, 41);
    scroll(44, 65, 12, 9, winLeft, 24);
    WinDrawGrayRectangleFrame(popupFrame, box(63, 83, 48, 38));
    told(1);
    WinDrawChars("W", 1, 6, 31);
    FntSetFont((FontID)7);
    WinResetClip();
    WinSetDrawWindow(windows[2]);
    WinDrawRectangle(box(132, 21, 106, 14), 5);
    told(2);
    WinInvertChars("12:30 pm", 5, 63, 24);
    WinSetClip(box(25, 16, 137, 23));
    WinSetDrawWindow(windows[1]);
    WinEraseLine(22, 53, 27, 34);
    WinDrawGrayLine(76, 79, 48, 79);
    told(3);
    behind(3, 141, 118);
    WinCopyRectangle(windows[1], windows[1], box(22, 57, 24, 11), 52, 70, 4);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[0], windows[0], box(148, 132, 11, 14), 38, 80, 2);
    WinEraseRectangle(box(151, 57, 8, 51), 3);
    WinInvertRectangle(box(34, 149, 121, 58), 2);
    told(4);
    WinDrawGrayLine(111, 37, 111, 40);
    WinSetDrawWindow(windows[1]);
    WinSetUnderlineMode((UnderlineModeType)0);
    bitmap(10007, 31, 62);
    WinSetDrawWindow(windows[2]);
    WinInvertLine(85, 110, 85, 15);
    told(5);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[0], windows[2], box(66, 77, 64, 33), 132, 84, 3);
    WinSetDrawWindow(windows[1]);
    scroll(31, 37, 3, 9, winRight, 0);
    WinInvertRectangle(box(59, 23, 7, 0), 0);
    WinInvertChars("Rather a long text it is, too long", 19, 65, 48);
    told(6);
    scroll(13, 24, 1, 28, winRight, 19);
    WinDrawChars("12:30 pm", 5, 78, 68);
    FntSetFont((FontID)7);
    WinDrawLine(57, -6, 72, -9);
    told(7);
    behind(7, 141, 118);
    WinEraseRectangle(box(77, 50, 1, 3), 0);
    WinDrawLine(78, 44, 78, 15);
    WinDrawRectangle(box(83, -3, 16, 52), 0);
    bitmap(10004, 28, 75);
    told(8);
    WinSetDrawWindow(windows[1]);
    FntSetFont((FontID)1);
    scroll(49, 22, 5, 46, winUp, 20);
    WinEraseRectangleFrame(roundFrame, box(61, 73, 1, 8));
    WinDrawLine(29, 1, 7, 1);
    told(9);
    WinSetDrawWindow(windows[2]);
    WinInvertChars("Rather a long text it is, too long", 25, 113, 42);
    WinDrawRectangleFrame(roundFrame, box(79, 63, 111, 110));
    WinSetDrawWindow(windows[0]);
    WinSetClip(box(-4, 35, 0, 7));
    WinEraseRectangle(box(97, 108, 159, 110), 7);
    told(10);
    WinSetDrawWindow(windows[0]);
    WinInvertRectangle(box(6, 83, 121, 39), 0);
    WinDrawChars("gypsy quay", 8, 61, 160);
    WinDrawRectangle(box(27, 18, 84, 75), 3);
    WinSetDrawWindow(windows[0]);
    bitmap(10006, 135, 47);
    told(11);
    behind(11, 141, 118);
    WinSetDrawWindow(windows[1]);
    WinEraseRectangle(box(24, -4, 60, 21), 0);
    WinCopyRectangle(windows[0], windows[1], box(11, 8, 141, 133), 70, 65, 4);
    WinDrawLine(0, 79, 75, 19);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[0], windows[1], box(136, 59, 3, 41), 45, 27, 6);
    told(12);
    WinSetDrawWindow(windows[2]);
    bitmap(10007, 29, 7);
    scroll(57, 70, 15, 9, winLeft, 15);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[2], windows[1], box(62, 35, 8, 64), 39, 28, 5);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[2], windows[2], box(0, 36, 34, 74), 39, 61, 0);
    told(13);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinCopyRectangle(windows[2], windows[2], box(33, 41, 9, 40), -8, 0, 1);
    WinSetDrawWindow(windows[1]);
    FntSetFont((FontID)0);
    WinSetDrawWindow(windows[0]);
    WinInvertRectangle(box(79, 99, 157, 5), 1);
    WinSetDrawWindow(windows[1]);
    WinEraseRectangle(box(-11, 8, 21, 13), 4);
    told(14);
    scroll(55, 21, 15, 4, winDown, 17);
    WinDrawRectangleFrame(simpleFrame, box(50, 64, 2, 6));
    WinInvertChars("W", 1, 18, 49);
    WinCopyRectangle(windows[1], windows[1], box(18, 18, 54, 16), 18, 34, 3);
    told(15);
    behind(15, 141, 118);
    WinEraseChars("12:30 pm", 2, 0, 9);
    WinFillRectangle(box(36, 76, 8, 9), 0);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[1], windows[2], box(7, 18, 54, 24), -6, 67, 4);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[1], windows[2], box(1, 35, 31, 5), 40, 60, 0);
    told(16);
    WinEraseRectangle(box(64, 77, 54, 62), 0);
    pattern(0xE6480750, 0x3509EABB);
    FntSetFont((FontID)2);
    WinSetDrawWindow(windows[1]);
    WinEraseRectangle(box(22, 67, 2, 1), 0);
    told(17);
    WinSetClip(box(60, 60, 70, 53));
    WinInvertRectangle(box(26, 41, 43, 24), 2);
    WinDrawChars("gypsy quay", 8, 65, 60);
    WinSetDrawWindow(windows[2]);
    WinSetClip(box(6, 69, 7, 10));
    told(18);
    WinSetDrawWindow(windows[2]);
    WinFillRectangle(box(28, 16, 2, 5), 0);
    WinDrawRectangleFrame(boldRoundFrame, box(70, 34, 27, 47));
    bitmap(10005, 105, 9);
    WinDrawChars("gypsy quay", 8, 114, 85);
    told(19);
    behind(19, 141, 118);
    WinInvertRectangle(box(38, 75, 75, 116), 1);
    WinDrawChars("gypsy quay", 5, 4, 120);
    WinDrawRectangleFrame(roundFrame, box(129, 110, 47, 70));
    WinDrawLine(9, -11, 52, 105);
    told(20);
    WinSetDrawWindow(windows[0]);
    WinSetClip(box(37, 101, 8, 1));
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[1], windows[1], box(48, 1, 6, 44), 52, 43, 1);
    WinDrawGrayRectangleFrame(rectangleFrame, box(12, 42, 10, 48));
    WinDrawLine(24, -12, -3, 75);
    told(21);
    WinSetDrawWindow(windows[0]);
    WinDrawLine(114, 69, -9, 69);
    FntSetFont((FontID)0);
    WinSetDrawWindow(windows[1]);
    WinInvertRectangleFrame(rectangleFrame, box(35, 26, 62, 71));
    WinDrawLine(57, -11, 57, 86);
    told(22);
    bitmap(10004, 66, 18);
    WinEraseChars("fjord", 4, 44, 45);
    pattern(0x9E8848F7, 0x6384C1FB);
    WinSetDrawWindow(windows[2]);
    WinResetClip();
    told(23);
    behind(23, 141, 118);
    bitmap(10006, 133, 104);
    WinDrawChars("12:30 pm", 4, 58, 111);
    bitmap(10004, 139, 100);
    WinSetDrawWindow(windows[0]);
    WinFillRectangle(box(165, 144, 11, 7), 0);
    told(24);
    WinDrawRectangle(box(144, 101, 57, 138), 0);
    WinEraseChars("gypsy quay", 5, 139, 11);
    WinSetClip(box(64, 64, 5, 8));
    WinSetDrawWindow(windows[0]);
    WinEraseLine(55, 68, 151, 96);
    told(25);
    WinSetDrawWindow(windows[0]);
    WinFillRectangle(box(113, 31, 115, 147), 0);
    WinCopyRectangle(windows[2], windows[0], box(64, 106, 41, 5), 114, 116, 4);
    WinSetDrawWindow(windows[1]);
    WinDrawLine(42, 33, 2, 33);
    WinEraseChars("gypsy quay", 6, 24, 84);
    told(26);
    WinCopyRectangle(windows[0], windows[1], box(16, 77, 18, 24), 27, -4, 0);
    WinDrawLine(82, 52, 82, 57);
    WinFillRectangle(box(29, 34, 60, 49), 3);
    WinEraseChars("fjord", 4, -2, 71);
    told(27);
    behind(27, 141, 118);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinSetDrawWindow(windows[2]);
    WinFillLine(22, 85, 22, 66);
    WinEraseChars("12:30 pm", 7, 101, 129);
    WinFillRectangle(box(142, 13, 3, 7), 0);
    WinFillRectangle(box(22, 51, 1, 11), 0);
    told(28);
    WinSetDrawWindow(windows[2]);
    WinDrawRectangleFrame(boldRoundFrame, box(52, 79, 139, 93));
    WinDrawGrayLine(111, 113, 61, 113);
    WinInvertChars("12:30 pm", 7, 20, 62);
    WinEraseLine(139, 106, 28, 114);
    told(29);
    WinDrawRectangleFrame(rectangleFrame, box(83, -1, 0, 7));
    WinDrawGrayRectangleFrame(simpleFrame, box(48, 90, 99, 54));
    WinSetDrawWindow(windows[0]);
    WinDrawRectangleFrame(boldRoundFrame, box(136, 5, 129, 96));
    WinDrawLine(129, 101, 129, 96);
    told(30);
    WinSetDrawWindow(windows[0]);
    WinInvertLine(15, 32, -6, 166);
    WinDrawRectangleFrame(dialogFrame, box(171, 146, 10, 7));
    WinEraseLine(13, 124, 97, 2);
    WinFillRectangle(box(17, 86, 56, 34), 7);
    told(31);
    behind(31, 141, 118);
    WinEraseRectangleFrame(noFrame, box(58, 104, 52, 69));
    WinDrawChars("gypsy quay", 9, 156, 156);
    WinDrawChars("W", 1, 29, 81);
    WinFillLine(14, -11, 112, 26);
    told(32);
    WinSetUnderlineMode((UnderlineModeType)0);
    WinFillLine(100, -8, 100, 111);
    WinInvertLine(68, 12, 67, 12);
    WinResetClip();
    told(33);
    pattern(0x3E594A4A, 0xE189573A);
    bitmap(10007, 11, 139);
    WinSetDrawWindow(windows[1]);
    WinEraseChars("gypsy quay", 1, 14, 33);
    WinDrawLine(24, 27, 53, 60);
    told(34);
    WinEraseChars("Rather a long text it is, too long", 7, 39, 42);
    WinSetDrawWindow(windows[1]);
    WinInvertChars("Rather a long text it is, too long", 28, 6, 81);
    pattern(0x905F768C, 0xDA795943);
    WinDrawGrayLine(47, 67, 2, 67);
    told(35);
    behind(35, 141, 118);
    scroll(45, 35, 6, 12, winRight, 0);
    pattern(0x7459B1C0, 0x1E4EAD43);
    pattern(0x06BB7DD4, 0xE6A39A46);
    WinSetDrawWindow(windows[2]);
    WinInvertLine(66, 13, -1, 13);
    told(36);
    WinSetDrawWindow(windows[0]);
    WinDrawRectangleFrame(dialogFrame, box(72, 68, 7, 0));
    WinDrawChars("12:30 pm", 5, 51, 4);
    WinSetClip(box(88, 32, 7, 0));
    WinEraseChars("gypsy quay", 3, 130, 43);
    told(37);
    WinSetDrawWindow(windows[0]);
    WinEraseChars("fjord", 3, 51, 69);
    WinDrawLine(150, 43, 150, 137);
    WinDrawGrayRectangleFrame(noFrame, box(10, 46, 6, 10));
    WinResetClip();
    told(38);
    WinSetUnderlineMode((UnderlineModeType)2);
    WinInvertChars("12:30 pm", 8, 121, -9);
    WinDrawRectangleFrame(popupFrame, box(143, 153, 50, 115));
    WinInvertChars("12:30 pm", 2, -7, 115);
    told(39);
    behind(39, 141, 118);
    WinEraseChars("12:30 pm", 5, 67, 165);
    WinSetDrawWindow(windows[1]);
    WinInvertLine(50, 7, 13, 7);
    WinInvertRectangleFrame(popupFrame, box(35, 43, 21, 50));
    WinFillRectangle(box(72, -5, 30, 54), 8);
    told(40);
    WinDrawRectangle(box(50, 44, 31, 31), 3);
    WinSetDrawWindow(windows[1]);
    WinDrawRectangle(box(71, 47, 2, 19), 0);
    WinInvertChars("12:30 pm", 4, -4, 42);
    WinEraseChars("gypsy quay", 1, 51, 53);
    told(41);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinSetDrawWindow(windows[2]);
    scroll(17, 72, 64, 31, winDown, 10);
    WinDrawGrayRectangleFrame(boldRoundFrame, box(43, 81, 81, 16));
    WinInvertChars("gypsy quay", 1, 78, 51);
    WinSetDrawWindow(windows[0]);
    WinDrawGrayRectangleFrame(boldRoundFrame, box(13, 100, 38, 139));
    told(42);
    pattern(0xB7603D83, 0x642C3AD7);
    WinInvertRectangle(box(12, -11, 144, 120), 10);
    WinEraseLine(129, 65, 104, 110);
    WinSetDrawWindow(windows[2]);
    pattern(0x9F0BCB4A, 0x63B92235);
    told(43);
    behind(43, 141, 118);
    WinEraseLine(109, 121, 18, 91);
    WinResetClip();
    scroll(13, 85, 45, 4, winDown, 13);
    WinEraseRectangle(box(139, 26, 3, 10), 1);
    told(44);
    scroll(76, 9, 60, 42, winLeft, 26);
    WinDrawLine(50, 6, 76, 6);
    WinInvertRectangleFrame(rectangleFrame, box(93, 83, 108, 53));
    pattern(0x9D642BA7, 0xE3491D70);
    told(45);
    WinEraseLine(17, 97, 84, 97);
    WinFillLine(67, 114, 67, 71);
    WinFillRectangle(box(64, 10, 85, 65), 0);
    WinSetDrawWindow(windows[1]);
    pattern(0x0564D2EF, 0xB50FA9FD);
    told(46);
    FntSetFont((FontID)2);
    WinCopyRectangle(windows[2], windows[1], box(41, 17, 78, 62), 16, 73, 2);
    WinCopyRectangle(windows[1], windows[1], box(30, 33, 5, 7), 38, 82, 0);
    WinSetClip(box(64, 40, 14, 47));
    told(47);
    behind(47, 141, 118);
    WinSetDrawWindow(windows[2]);
    pattern(0xC9C1A071, 0xBFABCD8F);
    WinDrawRectangleFrame(roundFrame, box(37, 17, 18, 45));
    WinSetDrawWindow(windows[1]);
    WinFillRectangle(box(-3, 15, 57, 10), 0);
    WinResetClip();
    told(48);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[2], windows[2], box(68, 17, 5, 50), 112, 82, 6);
    WinSetDrawWindow(windows[0]);
    WinEraseChars("Rather a long text it is, too long", 28, 79, 138);
    WinSetDrawWindow(windows[2]);
    WinSetUnderlineMode((UnderlineModeType)0);
    WinDrawLine(152, 93, 6, 6);
    told(49);
    WinSetDrawWindow(windows[1]);
    WinDrawRectangleFrame(simpleFrame, box(43, 84, 49, 32));
    WinDrawChars("W", 1, 75, 27);
    WinSetDrawWindow(windows[2]);
    WinResetClip();
    WinDrawLine(69, 32, 151, -7);
    told(50);
    WinEraseRectangleFrame(boldRoundFrame, box(109, -10, 61, 78));
    WinSetDrawWindow(windows[0]);
    scroll(150, 53, 4, 25, winDown, 28);
    WinSetDrawWindow(windows[2]);
    WinResetClip();
    WinSetDrawWindow(windows[2]);
    WinDrawChars("Rather a long text it is, too long", 24, 97, 27);
    told(51);
    behind(51, 141, 118);
    WinDrawChars("gypsy quay", 9, 126, 83);
    WinInvertChars("Rather a long text it is, too long", 4, 53, 24);
    WinDrawChars("Rather a long text it is, too long", 28, 46, 108);
    scroll(82, 88, 33, 22, winUp, 10);
    told(52);
    WinSetClip(box(105, 114, 21, 77));
    WinSetDrawWindow(windows[1]);
    FntSetFont((FontID)2);
    bitmap(10004, 4, 21);
    WinSetDrawWindow(windows[2]);
    WinEraseChars("12:30 pm", 7, 142, 54);
    told(53);
    WinSetDrawWindow(windows[2]);
    WinInvertRectangleFrame(rectangleFrame, box(9, 21, 9, 5));
    WinEraseLine(29, 105, 29, 73);
    WinSetClip(box(149, 86, 8, 4));
    WinSetDrawWindow(windows[1]);
    scroll(1, 38, 21, 31, winUp, 13);
    told(54);
    WinDrawChars("W", 1, 32, 67);
    WinDrawRectangleFrame(roundFrame, box(6, 77, 34, 55));
    WinEraseRectangleFrame(popupFrame, box(-8, 6, 5, 9));
    WinDrawChars("W", 1, 64, 66);
    told(55);
    behind(55, 141, 118);

    probeEnd();
    return 0;
}
