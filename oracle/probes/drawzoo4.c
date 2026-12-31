/*
 * Drawing calls made in a pseudo-random order, seed 4: lines, rectangles,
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
    windows[1] = WinCreateWindow(box(63, 21, 70, 68), roundFrame, false, false, &error);
    windows[2] = WinCreateOffscreenWindow(53, 80, screenFormat, &error);
    WinSetDrawWindow(windows[2]);
    WinEraseWindow();

    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinSetDrawWindow(windows[0]);
    bitmap(10006, 90, 128);
    WinDrawChars("W", 1, 15, 55);
    WinEraseRectangle(box(83, 10, 87, 100), 0);
    WinDrawChars("fjord", 4, 10, 128);
    told(0);
    WinInvertLine(61, 98, -1, 98);
    scroll(70, 47, 46, 56, winLeft, 20);
    WinDrawRectangleFrame(boldRoundFrame, box(70, 13, 59, 72));
    WinInvertChars("gypsy quay", 5, 62, 105);
    told(1);
    scroll(74, 34, 33, 49, winDown, 10);
    WinFillRectangle(box(81, -1, 94, 93), 0);
    WinFillRectangle(box(96, 41, 0, 0), 0);
    WinSetDrawWindow(windows[1]);
    WinDrawChars("12:30 pm", 8, 62, 19);
    told(2);
    WinSetDrawWindow(windows[1]);
    WinEraseRectangleFrame(rectangleFrame, box(40, 50, 6, 7));
    WinSetDrawWindow(windows[1]);
    WinInvertRectangle(box(20, 19, 30, 54), 0);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[0], windows[1], box(146, 42, 6, 38), 60, 2, 5);
    WinEraseChars("Rather a long text it is, too long", 32, 70, 28);
    told(3);
    behind(3, 53, 80);
    WinSetDrawWindow(windows[1]);
    WinFillLine(68, 73, 9, 76);
    WinFillRectangle(box(37, 15, 28, 21), 4);
    WinEraseChars("fjord", 5, 36, 16);
    WinDrawChars("fjord", 1, -2, -8);
    told(4);
    scroll(24, 13, 20, 25, winDown, 24);
    WinCopyRectangle(windows[1], windows[1], box(54, 45, 15, 3), 39, 0, 5);
    WinInvertRectangle(box(13, 69, 62, 55), 8);
    WinDrawRectangle(box(10, 78, 7, 5), 0);
    told(5);
    pattern(0x3ED53BA6, 0x6942E300);
    WinEraseChars("fjord", 5, 33, 17);
    bitmap(10006, 52, 44);
    WinSetDrawWindow(windows[0]);
    bitmap(10005, 143, 24);
    told(6);
    WinInvertChars("Rather a long text it is, too long", 12, 77, 160);
    WinEraseRectangle(box(-7, 142, 1, 5), 0);
    WinSetDrawWindow(windows[1]);
    WinInvertRectangleFrame(noFrame, box(72, 61, 10, 15));
    WinDrawChars("Rather a long text it is, too long", 21, 26, 76);
    told(7);
    behind(7, 53, 80);
    WinEraseChars("12:30 pm", 1, 55, 45);
    WinFillLine(57, 46, 57, 53);
    WinDrawLine(65, 27, 65, 18);
    WinDrawRectangle(box(8, 38, 69, 34), 3);
    told(8);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[0], windows[1], box(20, 143, 94, 1), -2, 3, 5);
    WinCopyRectangle(windows[0], windows[1], box(41, 65, 66, 51), 7, 52, 4);
    WinInvertChars("gypsy quay", 3, 39, 30);
    WinSetDrawWindow(windows[0]);
    scroll(97, 86, 55, 23, winDown, 3);
    told(9);
    WinDrawGrayRectangleFrame(popupFrame, box(79, 66, 106, 154));
    WinFillLine(157, 139, 48, 68);
    WinSetDrawWindow(windows[1]);
    WinSetClip(box(55, 48, 46, 11));
    WinDrawChars("gypsy quay", 2, 79, 19);
    told(10);
    WinDrawGrayRectangleFrame(rectangleFrame, box(67, 23, 3, 5));
    WinFillLine(32, 26, 32, 53);
    WinCopyRectangle(windows[1], windows[1], box(21, 48, 27, 14), 14, 78, 2);
    WinInvertChars("W", 1, 14, 20);
    told(11);
    behind(11, 53, 80);
    WinSetClip(box(9, 67, 3, 4));
    WinDrawRectangle(box(-11, 46, 27, 22), 8);
    WinDrawRectangle(box(28, 25, 20, 10), 0);
    bitmap(10005, 11, 74);
    told(12);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[0], windows[0], box(9, 46, 40, 46), 88, 110, 1);
    WinDrawRectangleFrame(boldRoundFrame, box(81, 134, 89, 99));
    WinSetDrawWindow(windows[2]);
    WinEraseChars("fjord", 1, 15, -10);
    told(13);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinDrawLine(38, 8, 38, 77);
    WinDrawLine(41, 15, 49, 8);
    WinFillRectangle(box(18, 64, 2, 3), 0);
    WinSetDrawWindow(windows[0]);
    bitmap(10005, 142, 61);
    told(14);
    FntSetFont((FontID)0);
    WinDrawRectangleFrame(rectangleFrame, box(38, 114, 31, 19));
    WinInvertLine(23, 140, 169, 0);
    WinSetDrawWindow(windows[2]);
    WinDrawChars("fjord", 2, -5, 25);
    told(15);
    behind(15, 53, 80);
    bitmap(10004, 41, -7);
    WinSetDrawWindow(windows[2]);
    WinEraseRectangle(box(-2, 90, 3, 37), 0);
    pattern(0x6C8F4ECE, 0x1097F1EE);
    WinSetDrawWindow(windows[2]);
    WinDrawLine(31, 73, 31, -4);
    told(16);
    WinFillRectangle(box(54, 29, 43, 36), 9);
    WinSetUnderlineMode((UnderlineModeType)1);
    scroll(10, 61, 42, 19, winUp, 18);
    scroll(21, 20, 20, 11, winLeft, 9);
    told(17);
    WinDrawChars("gypsy quay", 6, 14, 56);
    WinDrawLine(12, 10, -12, 10);
    WinDrawChars("gypsy quay", 3, 38, 37);
    WinSetDrawWindow(windows[0]);
    WinInvertChars("fjord", 2, 88, 29);
    told(18);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[2], windows[1], box(5, 50, 11, 3), 0, 36, 3);
    bitmap(10007, 14, -9);
    WinDrawChars("12:30 pm", 8, 73, 27);
    FntSetFont((FontID)0);
    told(19);
    behind(19, 53, 80);
    WinFillRectangle(box(49, 17, 46, 55), 8);
    WinDrawChars("W", 1, -11, 77);
    WinCopyRectangle(windows[2], windows[1], box(30, 44, 20, 33), 21, 57, 6);
    scroll(61, 43, 5, 5, winUp, 0);
    told(20);
    WinDrawChars("gypsy quay", 1, 31, 7);
    WinEraseRectangle(box(80, 69, 7, 8), 1);
    WinSetDrawWindow(windows[0]);
    WinEraseChars("fjord", 5, 119, 36);
    WinSetDrawWindow(windows[1]);
    WinDrawLine(72, 69, 72, -4);
    told(21);
    WinSetDrawWindow(windows[2]);
    WinFillRectangle(box(37, 34, 10, 11), 0);
    WinFillRectangle(box(42, 53, 45, 14), 0);
    WinDrawChars("Rather a long text it is, too long", 18, 55, 48);
    WinFillRectangle(box(60, 30, 19, 16), 3);
    told(22);
    FntSetFont((FontID)0);
    WinSetDrawWindow(windows[1]);
    WinDrawRectangleFrame(noFrame, box(74, 0, 1, 36));
    WinFillRectangle(box(39, 22, 35, 1), 0);
    WinEraseRectangle(box(80, 31, 25, 63), 0);
    told(23);
    behind(23, 53, 80);
    WinDrawChars("W", 1, -8, 14);
    WinDrawRectangle(box(43, 45, 10, 59), 2);
    scroll(5, 17, 48, 48, winUp, 19);
    WinDrawChars("W", 1, -11, 8);
    told(24);
    WinCopyRectangle(windows[0], windows[1], box(9, 146, 15, 13), 12, 48, 4);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[1], windows[0], box(15, 22, 29, 24), 123, 114, 3);
    scroll(135, 92, 12, 14, winDown, 4);
    WinSetUnderlineMode((UnderlineModeType)2);
    told(25);
    WinEraseRectangle(box(39, -12, 70, 128), 0);
    WinDrawRectangle(box(58, 130, 19, 84), 7);
    WinFillRectangle(box(52, 53, 88, 16), 0);
    WinCopyRectangle(windows[2], windows[0], box(7, 49, 28, 25), 132, 13, 3);
    told(26);
    WinInvertChars("Rather a long text it is, too long", 5, 102, 135);
    WinSetUnderlineMode((UnderlineModeType)1);
    WinEraseRectangle(box(73, 3, 159, 119), 5);
    WinSetDrawWindow(windows[1]);
    pattern(0x2B84673F, 0x966DD2DC);
    told(27);
    behind(27, 53, 80);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinDrawChars("12:30 pm", 4, 16, 37);
    WinDrawLine(70, 51, 7, 51);
    WinSetDrawWindow(windows[2]);
    WinEraseLine(-5, 47, 33, 53);
    WinDrawChars("12:30 pm", 5, 52, 65);
    told(28);
    WinFillRectangle(box(61, 9, 15, 57), 6);
    WinSetDrawWindow(windows[0]);
    WinDrawGrayRectangleFrame(dialogFrame, box(127, 49, 86, 40));
    WinDrawRectangleFrame(popupFrame, box(13, -2, 77, 44));
    WinSetDrawWindow(windows[2]);
    WinDrawLine(28, -1, 28, 61);
    told(29);
    WinSetDrawWindow(windows[1]);
    WinFillRectangle(box(28, 70, 61, 20), 0);
    WinSetUnderlineMode((UnderlineModeType)2);
    FntSetFont((FontID)7);
    pattern(0x366328F1, 0xAC9DC41B);
    told(30);
    WinEraseChars("W", 1, 9, 38);
    scroll(7, 11, 56, 8, winUp, 23);
    WinEraseRectangle(box(6, 39, 30, 30), 0);
    WinSetDrawWindow(windows[1]);
    WinInvertLine(4, 78, 42, 38);
    told(31);
    behind(31, 53, 80);
    pattern(0x7B9A260B, 0xB3C9BC59);
    WinInvertRectangleFrame(rectangleFrame, box(26, 33, 35, 25));
    WinEraseRectangleFrame(simpleFrame, box(29, 43, 5, 7));
    bitmap(10007, 64, 69);
    told(32);
    WinDrawRectangle(box(38, 54, 40, 30), 0);
    WinSetDrawWindow(windows[0]);
    pattern(0x35A3FB53, 0x5805627C);
    WinCopyRectangle(windows[1], windows[0], box(8, 27, 53, 11), 134, 85, 2);
    WinSetDrawWindow(windows[0]);
    WinInvertLine(48, 12, 53, 133);
    told(33);
    WinEraseRectangleFrame(dialogFrame, box(-5, 60, 117, 93));
    WinDrawGrayLine(62, 163, 20, -8);
    WinEraseRectangleFrame(simpleFrame, box(143, 143, 75, 93));
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    told(34);
    WinDrawGrayRectangleFrame(roundFrame, box(-10, 14, 1, 6));
    WinSetDrawWindow(windows[0]);
    WinDrawChars("12:30 pm", 8, 82, 158);
    WinSetDrawWindow(windows[2]);
    WinEraseChars("Rather a long text it is, too long", 12, 37, 68);
    WinSetDrawWindow(windows[0]);
    pattern(0x28E81B75, 0xF452E2DC);
    told(35);
    behind(35, 53, 80);
    WinCopyRectangle(windows[2], windows[0], box(18, 12, 21, 17), 124, 158, 3);
    WinCopyRectangle(windows[2], windows[0], box(16, 35, 7, 4), 162, 101, 2);
    WinCopyRectangle(windows[0], windows[0], box(144, 43, 14, 20), 151, -12, 5);
    WinSetClip(box(117, 116, 75, 154));
    told(36);
    WinInvertRectangle(box(148, 158, 42, 44), 7);
    pattern(0xDC7BCD2B, 0xB4D6B707);
    WinCopyRectangle(windows[2], windows[0], box(19, 18, 1, 56), 122, 97, 3);
    WinInvertLine(21, 12, 118, 12);
    told(37);
    WinFillRectangle(box(39, 18, 45, 61), 3);
    FntSetFont((FontID)1);
    WinFillRectangle(box(165, -2, 3, 9), 0);
    WinEraseChars("W", 1, 137, 29);
    told(38);
    WinDrawChars("gypsy quay", 1, -7, 41);
    WinFillRectangle(box(-2, 153, 39, 117), 5);
    WinInvertChars("Rather a long text it is, too long", 4, 23, 113);
    WinDrawRectangleFrame(rectangleFrame, box(170, 90, 3, 137));
    told(39);
    behind(39, 53, 80);
    WinEraseChars("12:30 pm", 1, -1, 110);
    WinCopyRectangle(windows[1], windows[0], box(4, 33, 56, 30), 117, 2, 5);
    scroll(47, 133, 112, 17, winDown, 3);
    WinInvertChars("fjord", 1, 83, 68);
    told(40);
    WinFillRectangle(box(9, 161, 148, 60), 10);
    WinFillRectangle(box(166, 24, 17, 73), 2);
    WinSetDrawWindow(windows[2]);
    WinInvertRectangle(box(14, 86, 6, 28), 2);
    WinFillLine(35, 60, 60, 67);
    told(41);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    bitmap(10007, -1, 80);
    WinFillRectangle(box(49, 3, 27, 79), 0);
    WinFillRectangle(box(57, 49, 12, 69), 0);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    told(42);
    WinDrawLine(70, 133, 70, 117);
    pattern(0x3B44DE36, 0x9AA2ED52);
    WinDrawGrayLine(132, 5, 125, 51);
    WinEraseLine(117, 88, 34, 150);
    told(43);
    behind(43, 53, 80);
    WinSetDrawWindow(windows[2]);
    WinEraseRectangle(box(20, 33, 20, 20), 0);
    WinDrawChars("gypsy quay", 4, 16, 85);
    WinEraseChars("W", 1, 13, 91);
    WinDrawLine(57, 29, 57, 25);
    told(44);
    WinSetClip(box(47, 29, 4, 57));
    pattern(0x3AEB561D, 0x60B52D53);
    scroll(36, 52, 11, 16, winLeft, 11);
    pattern(0xBC5514CD, 0x66F83E0B);
    told(45);
    WinDrawGrayLine(26, 55, 26, -4);
    WinDrawRectangleFrame(dialogFrame, box(3, 13, 26, 78));
    WinResetClip();
    WinInvertRectangleFrame(boldRoundFrame, box(5, 35, 18, 9));
    told(46);
    WinFillRectangle(box(22, 87, 26, 10), 0);
    WinCopyRectangle(windows[1], windows[2], box(32, 30, 32, 25), -1, 60, 0);
    WinSetDrawWindow(windows[2]);
    WinSetUnderlineMode((UnderlineModeType)2);
    WinDrawChars("Rather a long text it is, too long", 6, 33, 62);
    told(47);
    behind(47, 53, 80);
    WinDrawLine(10, 58, 64, 51);
    WinCopyRectangle(windows[2], windows[2], box(5, 20, 41, 42), 0, -4, 6);
    WinDrawLine(-8, 68, 58, 70);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[1], windows[2], box(0, 34, 35, 3), 29, 52, 3);
    told(48);
    WinSetDrawWindow(windows[0]);
    WinDrawRectangle(box(9, -7, 9, 0), 0);
    WinDrawLine(65, 22, 139, 22);
    WinSetDrawWindow(windows[1]);
    WinInvertRectangle(box(10, 64, 44, 39), 0);
    WinFillRectangle(box(1, 2, 11, 44), 0);
    told(49);
    WinEraseRectangleFrame(popupFrame, box(-3, 54, 50, 10));
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[0], windows[1], box(47, 108, 72, 15), 45, 24, 4);
    WinDrawGrayLine(5, 11, 5, 58);
    bitmap(10007, 18, 63);
    told(50);
    WinEraseLine(3, -12, 47, 67);
    WinResetClip();
    WinSetDrawWindow(windows[2]);
    FntSetFont((FontID)2);
    WinEraseLine(-6, 79, 43, 52);
    told(51);
    behind(51, 53, 80);
    WinSetDrawWindow(windows[1]);
    WinDrawChars("gypsy quay", 6, -12, 43);
    FntSetFont((FontID)7);
    WinDrawGrayLine(6, 74, 22, 74);
    WinEraseChars("gypsy quay", 3, 67, -7);
    told(52);
    WinDrawLine(54, -2, -9, -2);
    WinEraseChars("W", 1, 27, 67);
    WinInvertLine(5, 47, 5, 54);
    WinDrawLine(29, -6, 0, 6);
    told(53);
    WinEraseRectangleFrame(simpleFrame, box(16, 32, 13, 62));
    WinSetDrawWindow(windows[2]);
    FntSetFont((FontID)0);
    WinSetDrawWindow(windows[1]);
    WinEraseRectangleFrame(boldRoundFrame, box(74, 78, 52, 55));
    WinCopyRectangle(windows[1], windows[1], box(8, 36, 37, 23), 41, 54, 3);
    told(54);
    WinEraseChars("gypsy quay", 5, 77, 26);
    WinSetDrawWindow(windows[0]);
    WinEraseRectangle(box(85, -3, 83, 140), 5);
    WinFillRectangle(box(122, 95, 64, 102), 8);
    WinEraseLine(37, 140, 86, 26);
    told(55);
    behind(55, 53, 80);

    probeEnd();
    return 0;
}
