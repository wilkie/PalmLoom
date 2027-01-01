/*
 * Bits saved and put back under clips in one window or another, among
 * drawing calls made in a pseudo-random order, seed 5: lines, rectangles,
 * frames, text, bitmaps and copies, each in its kinds, with clips, in the
 * display, a dialog on it that is drawn, the bits behind it saved, and
 * erased among them, and a window off it. After every 8 of them the draw window's clip and pattern, what a
 * scroll said it vacated, and the screen by hash (picture.h), the window off
 * it copied there first.
 */

#include "probe.h"
#include "picture.h"
#include "alerts.h"

static WinHandle windows[3];
static FormPtr form;
static RectangleType boxed, vacated;

static RectangleType *box(Coord x, Coord y, Coord w, Coord h)
{
    boxed.topLeft.x = x;
    boxed.topLeft.y = y;
    boxed.extent.x = w;
    boxed.extent.y = h;
    return &boxed;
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
    form = FrmInitForm(2000);
    FrmSetActiveForm(form);
    windows[1] = FrmGetWindowHandle(form);
    windows[2] = WinCreateOffscreenWindow(141, 118, screenFormat, &error);
    WinSetDrawWindow(windows[2]);
    WinEraseWindow();

    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinSetDrawWindow(windows[1]);
    saved(13, 31, 1, 14, 1, 19, 71, 2, 1, 10, 22);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    saved(16, 84, 64, 76, 0, 38, 86, 93, 107, 34, 85);
    WinSetDrawWindow(windows[1]);
    WinInvertRectangle(box(27, 49, 24, 62), 2);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    WinResetClip();
    WinSetDrawWindow(windows[1]);
    WinInvertChars("fjord", 3, 32, 53);
    told(0);
    WinSetDrawWindow(windows[0]);
    WinDrawGrayRectangleFrame(dialogFrame, box(41, 75, 93, 38));
    WinInvertRectangleFrame(popupFrame, box(33, 8, 80, 124));
    WinDrawChars("gypsy quay", 8, -4, 48);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    bitmap(10007, 26, 3);
    WinDrawChars("12:30 pm", 8, 164, 69);
    saved(16, 91, 9, 40, 1, 34, 10, 132, 141, 31, 88);
    WinDrawGrayLine(21, 86, 48, 86);
    told(1);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    WinSetClip(box(76, 45, 43, 67));
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    bitmap(10005, 69, 22);
    WinDrawChars("Rather a long text it is, too long", 31, 11, 68);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[2], windows[0], box(95, 0, 23, 52), 94, 107, 2);
    saved(24, 75, 128, 44, 2, 17, 164, 96, 10, 22, 77);
    saved(122, 25, 5, 78, 0, 95, 92, 138, 48, 124, 5);
    told(2);
    saved(109, 110, 15, 32, 1, 71, 132, 139, 37, 119, 114);
    saved(39, 62, 16, 3, 1, 8, 64, 39, 64, 20, 49);
    saved(31, 60, 3, 4, 1, 44, 19, 18, 51, 28, 49);
    WinDrawChars("gypsy quay", 5, 24, 25);
    WinDrawChars("gypsy quay", 5, 78, 31);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    saved(0, 55, 32, 16, 1, 48, 38, 26, 38, -11, 45);
    WinDrawRectangle(box(58, 51, 69, 20), 8);
    told(3);
    behind(3, 141, 118);
    WinEraseRectangleFrame(dialogFrame, box(22, -2, 4, 43));
    WinEraseChars("Rather a long text it is, too long", 10, 3, 3);
    WinSetDrawWindow(windows[0]);
    saved(18, 71, 15, 74, 2, 93, 29, 3, 0, 5, 76);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    saved(56, 33, 9, 71, 0, 2, 23, 39, 73, 52, 31);
    saved(21, 146, 10, 3, 0, 22, 48, 117, 100, 33, 164);
    WinDrawLine(87, 106, 87, 86);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    told(4);
    WinSetDrawWindow(windows[2]);
    saved(98, 48, 9, 46, 2, 84, 78, 75, 43, 96, 68);
    saved(16, 12, 5, 5, 0, 80, 120, 9, 3, 8, 4);
    WinSetDrawWindow(windows[1]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    saved(47, 40, 2, 3, 2, 23, 8, 31, 5, 56, 50);
    bitmap(10004, 27, 18);
    WinSetDrawWindow(windows[0]);
    saved(79, 47, 48, 47, 1, 135, 47, 159, 103, 63, 56);
    WinSetDrawWindow(windows[0]);
    saved(1, 118, 16, 29, 2, 32, 160, 0, 10, 7, 108);
    told(5);
    WinSetDrawWindow(windows[2]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinSetDrawWindow(windows[0]);
    WinDrawGrayRectangleFrame(noFrame, box(37, 33, 104, 49));
    WinSetDrawWindow(windows[2]);
    saved(124, 54, 13, 17, 2, 29, 7, 55, 80, 104, 53);
    saved(80, 16, 9, 69, 0, 45, 129, 4, 7, 90, 11);
    WinEraseRectangle(box(97, 135, 71, 16), 3);
    WinDrawLine(83, 13, 61, 13);
    saved(27, 97, 32, 21, 0, 164, 155, 5, 13, 26, 87);
    told(6);
    WinSetDrawWindow(windows[1]);
    WinDrawLine(74, 29, 74, 3);
    WinDrawChars("Rather a long text it is, too long", 22, 43, 21);
    bitmap(10005, 8, 62);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    WinSetDrawWindow(windows[0]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinSetDrawWindow(windows[2]);
    WinFillRectangle(box(120, 79, 62, 47), 3);
    bitmap(10007, 77, 24);
    told(7);
    behind(7, 141, 118);
    WinSetDrawWindow(windows[2]);
    WinDrawRectangleFrame(roundFrame, box(60, 39, 83, 62));
    WinInvertLine(14, 119, 144, 67);
    saved(5, 86, 128, 14, 1, 90, 103, 16, 69, 3, 70);
    WinSetDrawWindow(windows[1]);
    WinDrawLine(66, 62, 66, 79);
    WinInvertChars("W", 1, 73, 26);
    saved(49, 41, 4, 24, 0, -12, 73, 23, 68, 35, 34);
    bitmap(10005, 56, 147);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    told(8);
    WinInvertChars("gypsy quay", 10, 65, 95);
    WinDrawRectangleFrame(roundFrame, box(132, 35, 84, 153));
    WinSetDrawWindow(windows[2]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinSetDrawWindow(windows[2]);
    WinEraseChars("fjord", 3, 28, 16);
    WinResetClip();
    saved(33, 87, 1, 16, 1, 105, 9, 8, 7, 34, 71);
    WinSetClip(box(80, 79, 15, 62));
    saved(8, 66, 48, 3, 0, 25, 51, 12, 74, 14, 61);
    told(9);
    saved(62, 23, 48, 92, 0, 6, 25, 25, 142, 47, 3);
    saved(132, 20, 2, 56, 0, 24, 80, 6, 65, 140, 0);
    saved(128, 111, 3, 14, 0, 9, 59, 121, 131, 134, 117);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinSetDrawWindow(windows[1]);
    WinDrawLine(15, 38, 15, 69);
    WinSetClip(box(-3, -3, 5, 53));
    WinDrawLine(51, 28, -11, 28);
    WinDrawGrayRectangleFrame(simpleFrame, box(35, 30, 20, 38));
    told(10);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[2], windows[1], box(35, 33, 3, 70), 35, 26, 0);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    saved(2, 38, 48, 29, 0, 18, 27, 8, 3, -11, 41);
    saved(42, 151, 80, 3, 2, 58, 170, 153, 100, 50, 134);
    saved(104, 17, 16, 45, 0, 123, 87, 8, 4, 115, -3);
    saved(87, 67, 32, 62, 0, 41, 133, 16, 23, 74, 63);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    WinFillRectangle(box(140, 23, 91, 144), 7);
    told(11);
    behind(11, 141, 118);
    WinCopyRectangle(windows[2], windows[0], box(28, 90, 9, 24), 154, -2, 5);
    WinDrawGrayRectangleFrame(simpleFrame, box(-2, 5, 78, 135));
    saved(132, 127, 15, 25, 0, 66, 54, 77, 1, 125, 123);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinSetClip(box(-8, 25, 145, 127));
    WinResetClip();
    WinDrawChars("Rather a long text it is, too long", 7, 120, 55);
    told(12);
    saved(25, 104, 80, 7, 1, 60, 137, 8, 6, 9, 102);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    saved(46, 9, 15, 49, 0, 16, 41, 9, 8, 36, 4);
    WinSetDrawWindow(windows[2]);
    saved(116, 105, 14, 3, 0, 12, 9, 139, 49, 128, 93);
    WinFillRectangle(box(150, 34, 84, 136), 4);
    saved(116, 120, 16, 39, 0, 129, 134, 66, 73, 104, 138);
    WinSetDrawWindow(windows[2]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    WinFillRectangle(box(29, 111, 9, 4), 0);
    told(13);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    saved(106, 94, 48, 17, 1, 142, 60, 15, 74, 98, 76);
    WinSetDrawWindow(windows[0]);
    saved(134, 129, 11, 23, 2, 67, 94, 108, 152, 153, 109);
    WinSetDrawWindow(windows[1]);
    WinEraseRectangle(box(71, -12, 62, 60), 0);
    WinCopyRectangle(windows[2], windows[1], box(102, 83, 7, 25), 49, 3, 3);
    WinInvertRectangleFrame(boldRoundFrame, box(17, 70, 2, 27));
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    WinSetClip(box(21, 55, 19, 55));
    told(14);
    WinSetDrawWindow(windows[1]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    WinSetClip(box(79, 67, 10, 7));
    WinFillRectangle(box(13, 0, 12, 23), 0);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinSetClip(box(25, 92, 71, 117));
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    WinEraseRectangle(box(131, 170, 49, 52), 4);
    saved(46, 1, 64, 39, 2, 29, 81, 156, 111, 53, -13);
    told(15);
    behind(15, 141, 118);
    WinEraseRectangleFrame(rectangleFrame, box(128, 107, 84, 93));
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[1], windows[2], box(37, 13, 33, 5), 125, 93, 6);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    WinDrawRectangleFrame(roundFrame, box(-2, 67, 32, 67));
    WinInvertRectangleFrame(rectangleFrame, box(108, 43, 39, 55));
    saved(108, 11, 16, 27, 1, 11, 65, 6, 4, 94, 20);
    WinFillRectangle(box(51, 29, 7, 11), 0);
    told(16);
    WinSetDrawWindow(windows[1]);
    WinInvertRectangleFrame(popupFrame, box(27, 21, 65, 68));
    WinDrawChars("W", 1, 40, 72);
    WinDrawChars("Rather a long text it is, too long", 7, -8, 27);
    saved(55, 29, 2, 28, 1, 77, -6, 1, 4, 53, 19);
    WinEraseRectangle(box(55, 76, 51, 60), 0);
    WinEraseChars("12:30 pm", 8, 28, 67);
    bitmap(10007, 4, 6);
    WinSetDrawWindow(windows[2]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    told(17);
    WinInvertLine(37, 37, 17, 37);
    WinEraseRectangle(box(-9, -1, 0, 4), 0);
    WinResetClip();
    saved(86, 32, 16, 22, 1, 18, 51, 29, 99, 85, 16);
    WinFillRectangle(box(18, 80, 2, 40), 0);
    WinSetDrawWindow(windows[2]);
    WinDrawChars("gypsy quay", 4, 134, 12);
    saved(90, 40, 16, 28, 2, 49, 112, 11, 11, 88, 48);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[0], windows[0], box(98, 149, 14, 5), 139, 137, 6);
    told(18);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinEraseChars("Rather a long text it is, too long", 34, 66, 164);
    saved(71, 120, 64, 39, 2, -9, 65, 2, 9, 72, 108);
    WinSetDrawWindow(windows[2]);
    WinDrawGrayLine(131, 37, 38, 37);
    WinSetDrawWindow(windows[1]);
    saved(48, 56, 9, 3, 1, 27, 76, 3, 0, 53, 67);
    WinEraseRectangle(box(39, 73, 62, 69), 6);
    bitmap(10007, 72, 21);
    WinCopyRectangle(windows[1], windows[1], box(62, 61, 9, 14), 78, 78, 5);
    told(19);
    behind(19, 141, 118);
    WinSetDrawWindow(windows[1]);
    WinDrawChars("gypsy quay", 8, 49, 50);
    WinDrawChars("gypsy quay", 7, 57, 71);
    saved(28, 20, 32, 33, 1, 11, 3, 43, 56, 43, 20);
    WinSetDrawWindow(windows[2]);
    saved(76, 29, 16, 57, 2, 69, -10, 11, 27, 60, 45);
    saved(30, 101, 16, 8, 1, 110, 47, 67, 28, 28, 96);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    WinDrawChars("fjord", 3, 68, 22);
    saved(11, 12, 1, 21, 1, 11, -7, 55, 50, 26, 21);
    told(20);
    WinSetDrawWindow(windows[2]);
    WinEraseLine(148, 26, 104, 110);
    WinSetDrawWindow(windows[2]);
    saved(49, 86, 80, 31, 2, 7, 50, 29, 14, 62, 89);
    WinSetDrawWindow(windows[2]);
    saved(59, 40, 64, 34, 0, -5, -6, 6, 6, 53, 51);
    WinFillRectangle(box(5, 56, 9, 8), 3);
    WinInvertChars("W", 1, 158, 32);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    saved(92, 62, 10, 66, 1, 111, 17, 77, 19, 95, 61);
    saved(52, 47, 16, 9, 1, -8, 83, 45, 22, 58, 41);
    told(21);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    WinDrawChars("fjord", 4, 48, 73);
    saved(63, 41, 3, 15, 0, 17, 32, 5, 4, 72, 41);
    WinSetDrawWindow(windows[2]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinFillLine(119, -7, -7, 159);
    saved(73, 52, 64, 51, 2, 17, 167, 48, 149, 63, 40);
    saved(84, 4, 16, 85, 1, 111, 61, 102, 95, 94, 22);
    told(22);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    saved(32, 15, 32, 51, 2, 34, 5, 54, 5, 52, 30);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[0], windows[2], box(99, 28, 9, 115), 17, 115, 6);
    WinSetDrawWindow(windows[2]);
    WinSetClip(box(100, 7, 1, 13));
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    saved(34, 87, 5, 13, 0, 142, 115, 2, 10, 40, 77);
    saved(89, 121, 48, 8, 2, 138, 163, 123, 126, 70, 135);
    saved(83, 85, 48, 27, 0, -7, 37, 137, 58, 84, 82);
    told(23);
    behind(23, 141, 118);

    alertsClose();
    probeEnd();
    return 0;
}
