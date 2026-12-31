/*
 * Drawing calls made in a pseudo-random order, seed 6: lines, rectangles,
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
    windows[1] = WinCreateWindow(box(6, 2, 50, 92), boldRoundFrame, false, false, &error);
    windows[2] = WinCreateOffscreenWindow(137, 63, screenFormat, &error);
    WinSetDrawWindow(windows[2]);
    WinEraseWindow();

    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[2], windows[2], box(24, 12, 73, 36), 108, 35, 5);
    bitmap(10007, 55, 72);
    WinDrawGrayRectangleFrame(roundFrame, box(101, 0, 75, 7));
    WinInvertRectangleFrame(roundFrame, box(37, 53, 129, 59));
    told(0);
    WinDrawChars("Rather a long text it is, too long", 25, 138, 3);
    WinDrawGrayLine(23, 64, 73, 59);
    WinCopyRectangle(windows[0], windows[2], box(112, 62, 6, 78), 123, 37, 5);
    WinResetClip();
    told(1);
    WinInvertLine(9, 12, 9, 56);
    WinCopyRectangle(windows[1], windows[2], box(39, 62, 5, 20), 36, 20, 3);
    scroll(82, 23, 43, 11, winRight, 22);
    WinDrawChars("fjord", 5, 69, 70);
    told(2);
    bitmap(10006, 2, 11);
    WinDrawLine(115, 63, 96, 55);
    WinDrawRectangle(box(25, 68, 5, 2), 0);
    WinFillLine(106, -4, 29, -4);
    told(3);
    behind(3, 137, 63);
    scroll(70, 30, 9, 19, winLeft, 9);
    WinCopyRectangle(windows[1], windows[2], box(23, 4, 23, 11), -4, -2, 1);
    WinEraseRectangleFrame(boldRoundFrame, box(49, 56, 45, 22));
    WinDrawLine(28, 74, 20, -3);
    told(4);
    WinCopyRectangle(windows[0], windows[2], box(56, 144, 92, 5), 26, 11, 3);
    WinCopyRectangle(windows[0], windows[2], box(83, 97, 68, 29), 69, 18, 0);
    bitmap(10006, 123, 58);
    WinFillLine(26, 9, 26, -5);
    told(5);
    WinInvertRectangleFrame(dialogFrame, box(82, 64, 8, 3));
    scroll(30, 7, 90, 12, winUp, 21);
    FntSetFont((FontID)1);
    WinEraseRectangle(box(72, 54, 9, 10), 2);
    told(6);
    WinDrawGrayLine(-5, 34, -5, 5);
    WinSetDrawWindow(windows[0]);
    WinFillRectangle(box(106, 55, 9, 9), 1);
    WinSetClip(box(50, 157, 153, 110));
    WinDrawRectangle(box(64, -4, 7, 1), 0);
    told(7);
    behind(7, 137, 63);
    pattern(0xC469271D, 0xB1BB092C);
    scroll(2, 86, 107, 33, winLeft, 4);
    WinDrawRectangleFrame(rectangleFrame, box(138, 161, 2, 79));
    WinSetClip(box(20, 25, 13, 134));
    told(8);
    WinFillRectangle(box(72, 170, 70, 18), 0);
    WinEraseRectangle(box(27, 117, 23, 23), 0);
    WinSetClip(box(28, 50, 2, 3));
    WinDrawChars("Rather a long text it is, too long", 18, 16, 145);
    told(9);
    WinEraseChars("gypsy quay", 10, 3, 155);
    WinSetClip(box(83, 24, 38, 95));
    FntSetFont((FontID)7);
    WinSetUnderlineMode((UnderlineModeType)1);
    told(10);
    WinSetClip(box(171, -1, 64, 1));
    WinInvertChars("gypsy quay", 5, -3, 70);
    WinInvertRectangle(box(83, 43, 44, 153), 5);
    WinSetDrawWindow(windows[2]);
    WinInvertLine(44, 48, 98, -6);
    told(11);
    behind(11, 137, 63);
    pattern(0xD6437DA6, 0x86F55955);
    WinFillRectangle(box(56, 69, 77, 51), 5);
    pattern(0x0EB3AD7F, 0x140098A9);
    bitmap(10004, 3, 44);
    told(12);
    WinSetDrawWindow(windows[2]);
    scroll(65, 19, 31, 1, winUp, 24);
    WinDrawLine(85, 7, 15, 7);
    WinSetDrawWindow(windows[1]);
    WinDrawRectangle(box(50, 15, 4, 2), 0);
    WinSetClip(box(15, 64, 27, 89));
    told(13);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinCopyRectangle(windows[0], windows[1], box(150, 90, 8, 36), 46, 12, 4);
    WinDrawRectangle(box(12, 60, 48, 4), 1);
    pattern(0xB6739109, 0x966D7818);
    WinResetClip();
    told(14);
    WinEraseChars("gypsy quay", 7, 61, 8);
    WinDrawLine(-11, 97, 53, 97);
    WinInvertRectangleFrame(dialogFrame, box(-3, 39, 8, 4));
    bitmap(10007, 54, 100);
    told(15);
    behind(15, 137, 63);
    WinDrawRectangleFrame(noFrame, box(51, 96, 3, 3));
    WinSetDrawWindow(windows[0]);
    WinDrawRectangleFrame(boldRoundFrame, box(109, 153, 6, 7));
    WinResetClip();
    WinEraseRectangleFrame(popupFrame, box(151, 59, 144, 15));
    told(16);
    WinFillRectangle(box(-1, 160, 7, 20), 0);
    WinSetClip(box(37, 117, 26, 133));
    WinFillRectangle(box(35, 100, 0, 3), 0);
    WinSetDrawWindow(windows[1]);
    WinSetUnderlineMode((UnderlineModeType)0);
    told(17);
    WinInvertChars("12:30 pm", 7, 57, 102);
    WinInvertChars("Rather a long text it is, too long", 26, 44, 15);
    WinEraseChars("W", 1, 55, 40);
    WinInvertRectangleFrame(boldRoundFrame, box(-12, 7, 8, 4));
    told(18);
    WinSetDrawWindow(windows[2]);
    WinSetUnderlineMode((UnderlineModeType)2);
    bitmap(10004, 21, 22);
    bitmap(10006, -12, 19);
    WinInvertRectangleFrame(rectangleFrame, box(135, 40, 14, 4));
    told(19);
    behind(19, 137, 63);
    WinDrawRectangleFrame(simpleFrame, box(53, 10, 91, 19));
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[1], windows[2], box(33, 30, 14, 60), 103, -5, 4);
    WinInvertLine(71, 69, 96, 69);
    WinEraseRectangle(box(136, 66, 45, 7), 0);
    told(20);
    WinSetDrawWindow(windows[2]);
    WinEraseLine(50, 57, 50, -12);
    WinDrawRectangleFrame(roundFrame, box(144, 3, 2, 0));
    WinCopyRectangle(windows[1], windows[2], box(3, 27, 19, 35), 131, 18, 6);
    bitmap(10006, 15, 60);
    told(21);
    WinCopyRectangle(windows[1], windows[2], box(5, 29, 23, 33), 98, 69, 6);
    pattern(0x575EA72D, 0x04800A4C);
    WinDrawRectangleFrame(popupFrame, box(20, 12, 1, 4));
    WinSetDrawWindow(windows[2]);
    bitmap(10005, -10, 29);
    told(22);
    WinCopyRectangle(windows[1], windows[2], box(38, 60, 11, 1), 102, 6, 5);
    bitmap(10006, 62, 6);
    WinSetDrawWindow(windows[2]);
    WinDrawGrayRectangleFrame(noFrame, box(128, 13, 105, 53));
    WinSetDrawWindow(windows[2]);
    WinEraseRectangle(box(97, 3, 62, 1), 0);
    told(23);
    behind(23, 137, 63);
    WinSetDrawWindow(windows[2]);
    WinDrawGrayLine(-9, -11, -9, 23);
    WinSetDrawWindow(windows[0]);
    WinInvertLine(72, 123, 72, 107);
    WinFillLine(112, 86, 44, 86);
    WinEraseRectangle(box(33, 104, 1, 5), 0);
    told(24);
    WinSetDrawWindow(windows[0]);
    WinDrawLine(33, 111, 101, 104);
    FntSetFont((FontID)7);
    WinSetDrawWindow(windows[1]);
    WinDrawRectangle(box(-10, 48, 10, 3), 0);
    WinSetDrawWindow(windows[0]);
    pattern(0xC1E0937F, 0xD49B552C);
    told(25);
    WinDrawRectangleFrame(dialogFrame, box(154, 156, 28, 121));
    WinSetDrawWindow(windows[2]);
    WinDrawChars("gypsy quay", 7, 110, 20);
    WinSetDrawWindow(windows[2]);
    WinFillLine(8, 54, 8, 56);
    WinCopyRectangle(windows[2], windows[2], box(104, 5, 23, 5), 28, -9, 2);
    told(26);
    WinInvertChars("Rather a long text it is, too long", 8, 58, 42);
    WinCopyRectangle(windows[1], windows[2], box(0, 54, 19, 14), 145, 25, 5);
    WinCopyRectangle(windows[0], windows[2], box(114, 60, 28, 72), 60, 13, 2);
    WinDrawRectangleFrame(roundFrame, box(38, 14, 7, 8));
    told(27);
    behind(27, 137, 63);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinDrawRectangleFrame(boldRoundFrame, box(82, 23, 11, 7));
    WinSetUnderlineMode((UnderlineModeType)2);
    WinCopyRectangle(windows[1], windows[2], box(17, 80, 17, 9), 43, 51, 1);
    WinSetUnderlineMode((UnderlineModeType)2);
    told(28);
    FntSetFont((FontID)1);
    WinDrawGrayRectangleFrame(roundFrame, box(-1, 30, 87, 60));
    WinDrawLine(18, -1, 18, 70);
    scroll(74, 34, 33, 25, winLeft, 1);
    told(29);
    WinDrawLine(88, -11, 88, 12);
    WinInvertRectangleFrame(noFrame, box(31, 71, 3, 31));
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[0], windows[0], box(144, 141, 6, 16), 95, 28, 6);
    WinSetDrawWindow(windows[0]);
    WinDrawGrayRectangleFrame(rectangleFrame, box(59, 147, 129, 153));
    told(30);
    WinDrawChars("Rather a long text it is, too long", 26, 125, 83);
    WinCopyRectangle(windows[2], windows[0], box(5, 29, 16, 24), 85, 98, 0);
    WinSetDrawWindow(windows[2]);
    WinEraseLine(120, 48, 107, 48);
    WinInvertRectangle(box(132, 49, 108, 13), 0);
    told(31);
    behind(31, 137, 63);
    WinSetClip(box(86, 70, 121, 8));
    WinSetDrawWindow(windows[0]);
    WinInvertRectangle(box(158, 65, 85, 1), 0);
    WinFillLine(77, 169, 77, 168);
    WinDrawGrayRectangleFrame(roundFrame, box(41, 36, 7, 5));
    told(32);
    WinFillRectangle(box(77, 5, 8, 7), 1);
    WinCopyRectangle(windows[0], windows[0], box(25, 79, 23, 44), 118, 89, 5);
    WinFillRectangle(box(41, 155, 1, 8), 0);
    WinInvertChars("W", 1, 17, 120);
    told(33);
    WinSetDrawWindow(windows[1]);
    WinEraseChars("gypsy quay", 2, 53, 5);
    WinEraseRectangle(box(34, 44, 25, 31), 0);
    WinEraseLine(43, 10, 42, 10);
    WinInvertRectangle(box(-4, 71, 0, 8), 0);
    told(34);
    WinFillLine(-12, 71, 8, 51);
    WinSetDrawWindow(windows[1]);
    WinSetUnderlineMode((UnderlineModeType)0);
    bitmap(10007, 3, 22);
    WinEraseRectangle(box(32, 102, 42, 4), 0);
    told(35);
    behind(35, 137, 63);
    WinSetClip(box(23, 75, 34, 15));
    WinResetClip();
    WinFillRectangle(box(51, 93, 1, 11), 0);
    WinSetDrawWindow(windows[1]);
    WinEraseRectangle(box(53, 8, 41, 62), 0);
    told(36);
    WinDrawChars("gypsy quay", 8, 47, 19);
    WinDrawLine(53, 26, 32, 26);
    WinEraseRectangleFrame(simpleFrame, box(60, 74, 11, 5));
    WinCopyRectangle(windows[0], windows[1], box(92, 34, 27, 117), 40, 19, 2);
    told(37);
    WinCopyRectangle(windows[0], windows[1], box(48, 106, 100, 7), 17, 96, 1);
    WinDrawLine(58, 3, 58, 88);
    WinInvertChars("gypsy quay", 9, 38, 95);
    WinEraseRectangleFrame(noFrame, box(5, 69, 28, 37));
    told(38);
    pattern(0x5510644B, 0x690F8C7A);
    WinSetDrawWindow(windows[1]);
    WinDrawLine(51, 90, 1, 90);
    WinSetUnderlineMode((UnderlineModeType)0);
    bitmap(10006, 18, 36);
    told(39);
    behind(39, 137, 63);
    bitmap(10007, 35, 8);
    WinEraseRectangleFrame(boldRoundFrame, box(-6, 20, 2, 8));
    WinSetDrawWindow(windows[1]);
    WinInvertRectangle(box(-5, 81, 13, 77), 0);
    WinSetDrawWindow(windows[2]);
    WinEraseLine(-11, 11, 146, 11);
    told(40);
    WinFillRectangle(box(57, 10, 126, 50), 0);
    WinSetDrawWindow(windows[0]);
    scroll(89, 77, 61, 76, winLeft, 16);
    WinInvertRectangle(box(5, 28, 11, 10), 0);
    WinDrawLine(67, 27, 158, 27);
    told(41);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    WinDrawWindowFrameOf(1);
    WinFillRectangle(box(46, 26, 0, 4), 0);
    WinSetDrawWindow(windows[0]);
    bitmap(10005, 49, 101);
    WinDrawLine(90, 15, 90, 50);
    WinCopyRectangle(windows[1], windows[0], box(10, 81, 20, 1), 18, 167, 5);
    told(42);
    WinFillLine(126, 14, 138, 36);
    WinEraseRectangle(box(148, 18, 95, 127), 0);
    WinCopyRectangle(windows[0], windows[0], box(83, 9, 43, 11), 2, 10, 4);
    WinEraseChars("W", 1, 68, 18);
    told(43);
    behind(43, 137, 63);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[2], windows[1], box(93, 6, 31, 3), 54, 32, 0);
    WinSetDrawWindow(windows[0]);
    WinDrawRectangleFrame(popupFrame, box(0, 45, 83, 49));
    WinDrawRectangleFrame(popupFrame, box(-10, 20, 88, 57));
    WinDrawChars("12:30 pm", 1, 154, 119);
    told(44);
    WinDrawRectangle(box(113, 43, 114, 12), 0);
    WinDrawChars("Rather a long text it is, too long", 23, 84, 140);
    WinSetDrawWindow(windows[2]);
    WinEraseRectangle(box(60, 0, 5, 2), 0);
    WinCopyRectangle(windows[1], windows[2], box(26, 48, 3, 26), 0, 20, 1);
    told(45);
    WinSetDrawWindow(windows[0]);
    WinDrawLine(10, 66, 10, -4);
    bitmap(10007, 44, 48);
    WinDrawRectangleFrame(rectangleFrame, box(129, -12, 6, 25));
    bitmap(10007, 52, 25);
    told(46);
    WinFillRectangle(box(170, 86, 78, 63), 4);
    WinSetDrawWindow(windows[1]);
    WinDrawGrayRectangleFrame(rectangleFrame, box(7, 29, 30, 76));
    scroll(13, 82, 5, 8, winDown, 10);
    WinSetDrawWindow(windows[0]);
    WinInvertChars("fjord", 5, -7, 107);
    told(47);
    behind(47, 137, 63);
    scroll(133, 81, 22, 58, winRight, 28);
    WinCopyRectangle(windows[1], windows[0], box(17, 43, 20, 43), 10, 139, 4);
    WinDrawRectangle(box(53, 13, 0, 8), 0);
    WinEraseChars("fjord", 5, 3, 100);
    told(48);
    bitmap(10007, 96, 91);
    WinCopyRectangle(windows[1], windows[0], box(13, 36, 6, 18), 146, 77, 5);
    WinSetDrawWindow(windows[1]);
    WinDrawRectangleFrame(boldRoundFrame, box(2, 62, 1, 49));
    WinEraseChars("gypsy quay", 4, 16, 98);
    told(49);
    WinDrawGrayRectangleFrame(roundFrame, box(15, -7, 23, 39));
    WinFillRectangle(box(18, 65, 38, 17), 0);
    WinDrawChars("W", 1, -12, 75);
    WinCopyRectangle(windows[2], windows[1], box(37, 20, 30, 14), 8, 77, 2);
    told(50);
    WinSetDrawWindow(windows[2]);
    WinSetUnderlineMode((UnderlineModeType)1);
    WinEraseLine(79, 56, 83, 61);
    WinSetDrawWindow(windows[0]);
    WinSetUnderlineMode((UnderlineModeType)1);
    WinDrawRectangleFrame(simpleFrame, box(-3, 111, 145, 58));
    told(51);
    behind(51, 137, 63);
    WinSetDrawWindow(windows[0]);
    WinInvertChars("W", 1, 158, 108);
    WinEraseLine(171, 82, 171, 128);
    WinEraseChars("fjord", 2, 169, 100);
    WinSetDrawWindow(windows[2]);
    pattern(0xA86FE044, 0x0A9DB455);
    told(52);
    bitmap(10005, 126, 65);
    WinFillRectangle(box(78, -10, 10, 11), 0);
    scroll(33, 32, 56, 17, winRight, 8);
    bitmap(10006, 125, 47);
    told(53);
    WinFillRectangle(box(92, 58, 70, 57), 10);
    bitmap(10006, 98, 69);
    pattern(0x114AFA49, 0xF7206DEA);
    WinDrawLine(79, 40, 79, 44);
    told(54);
    WinDrawChars("gypsy quay", 7, 130, 61);
    WinSetDrawWindow(windows[2]);
    WinEraseRectangleFrame(dialogFrame, box(68, 25, 2, 22));
    WinCopyRectangle(windows[0], windows[2], box(138, 17, 15, 18), 102, 64, 2);
    WinSetDrawWindow(windows[0]);
    WinDrawChars("Rather a long text it is, too long", 12, 123, 140);
    told(55);
    behind(55, 137, 63);

    probeEnd();
    return 0;
}
