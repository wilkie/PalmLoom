/*
 * Bits saved and put back under clips in one window or another, among
 * drawing calls made in a pseudo-random order, seed 3: lines, rectangles,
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
    windows[2] = WinCreateOffscreenWindow(56, 77, screenFormat, &error);
    WinSetDrawWindow(windows[2]);
    WinEraseWindow();

    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinSetClip(box(4, 143, 7, 4));
    saved(3, 16, 32, 11, 1, 128, 109, 39, 60, -16, 13);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    WinSetDrawWindow(windows[1]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[1], windows[1], box(43, 3, 9, 78), 41, 52, 5);
    saved(18, 15, 5, 62, 2, 77, 98, 14, 92, 28, 0);
    WinDrawChars("gypsy quay", 7, -4, 40);
    saved(0, 9, 7, 5, 0, 30, 58, 18, 65, 6, 7);
    told(0);
    saved(96, 117, 48, 42, 2, 27, 164, 5, 5, 111, 103);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinInvertChars("gypsy quay", 8, 58, 31);
    WinInvertLine(33, 65, 35, 65);
    WinDrawChars("gypsy quay", 5, 34, 11);
    WinInvertChars("gypsy quay", 6, 22, 18);
    WinSetClip(box(16, 44, 11, 11));
    saved(21, 10, 16, 17, 1, 16, 88, 8, 3, 19, 23);
    told(1);
    WinFillRectangle(box(22, 47, 54, 38), 6);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[0], windows[0], box(116, 132, 19, 18), 110, 147, 2);
    WinSetClip(box(5, 138, 31, 63));
    WinCopyRectangle(windows[2], windows[0], box(1, 67, 35, 7), 135, 0, 0);
    saved(56, 50, 16, 69, 0, 144, 17, 65, 139, 46, 45);
    WinCopyRectangle(windows[1], windows[0], box(39, 67, 17, 28), 20, -11, 0);
    WinDrawRectangle(box(-12, 2, 12, 32), 3);
    saved(92, 67, 16, 43, 1, 113, 68, 1, 5, 79, 55);
    told(2);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    saved(26, 88, 16, 8, 0, 36, 69, 56, 7, 21, 81);
    saved(95, 143, 32, 4, 1, 165, 139, 6, 3, 82, 156);
    WinEraseLine(73, 1, 73, 6);
    WinSetDrawWindow(windows[0]);
    saved(31, 6, 16, 124, 2, 132, 13, 97, 46, 29, 23);
    WinCopyRectangle(windows[0], windows[2], box(141, 25, 18, 16), -1, -8, 4);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinEraseRectangleFrame(popupFrame, box(38, 20, 26, 45));
    told(3);
    behind(3, 56, 77);
    WinSetDrawWindow(windows[1]);
    saved(57, 19, 3, 13, 1, 8, 41, 67, 88, 67, 32);
    WinInvertChars("fjord", 2, 63, 80);
    saved(56, 27, 5, 3, 1, 56, 110, 53, 77, 66, 31);
    WinSetDrawWindow(windows[2]);
    WinSetClip(box(34, 18, 50, 19));
    saved(46, 5, 8, 30, 0, 59, -9, 47, 10, 30, -2);
    WinInvertRectangle(box(49, 36, 36, 48), 0);
    WinSetDrawWindow(windows[0]);
    WinInvertRectangle(box(68, 34, 22, 31), 4);
    WinDrawRectangleFrame(dialogFrame, box(160, 74, 5, 5));
    told(4);
    WinEraseRectangleFrame(simpleFrame, box(113, 88, 5, 1));
    saved(115, 75, 32, 84, 1, 123, 52, 11, 5, 101, 76);
    bitmap(10005, 56, 55);
    WinSetDrawWindow(windows[2]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    saved(22, 12, 16, 35, 1, 46, 49, 12, 9, 5, 0);
    WinSetDrawWindow(windows[2]);
    saved(28, 8, 12, 64, 0, 22, 19, 33, 46, 17, 5);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    bitmap(10005, 20, 139);
    told(5);
    WinSetDrawWindow(windows[1]);
    saved(20, 70, 32, 10, 2, 35, 88, 57, 53, 31, 83);
    WinDrawLine(26, 73, 1, 73);
    WinInvertChars("fjord", 2, 46, 13);
    WinSetDrawWindow(windows[0]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinDrawRectangle(box(70, 72, 35, 21), 0);
    WinCopyRectangle(windows[1], windows[0], box(20, 13, 3, 53), 75, 40, 0);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    saved(93, 94, 48, 47, 2, -7, 106, 103, 113, 98, 88);
    told(6);
    bitmap(10005, 14, 21);
    WinSetDrawWindow(windows[2]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    WinSetDrawWindow(windows[0]);
    saved(126, 6, 15, 62, 0, 91, 102, 9, 14, 130, 16);
    WinSetDrawWindow(windows[1]);
    saved(50, 59, 10, 32, 0, 67, 2, 16, 77, 65, 56);
    WinSetDrawWindow(windows[1]);
    WinInvertLine(68, 32, 1, 32);
    WinSetDrawWindow(windows[0]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    saved(22, 75, 48, 53, 0, 77, 156, 4, 9, 34, 79);
    saved(141, 91, 6, 47, 1, 125, 162, 104, 45, 149, 85);
    told(7);
    behind(7, 56, 77);
    saved(60, 62, 1, 10, 0, 77, 49, 22, 65, 41, 71);
    WinSetDrawWindow(windows[2]);
    WinFillRectangle(box(0, 28, 10, 0), 0);
    WinInvertChars("Rather a long text it is, too long", 8, 30, 35);
    WinDrawLine(14, 18, 14, 17);
    WinSetDrawWindow(windows[2]);
    WinSetClip(box(53, 41, 39, 41));
    WinDrawRectangleFrame(roundFrame, box(-7, 2, 55, 13));
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    told(8);
    saved(27, 8, 16, 67, 0, 31, 32, 1, 8, 22, 10);
    bitmap(10005, 3, 73);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinDrawLine(92, 108, 92, 12);
    saved(125, 110, 3, 23, 1, 120, 3, 11, 50, 117, 108);
    WinSetDrawWindow(windows[1]);
    saved(24, 81, 16, 6, 1, 26, 104, 10, 27, 23, 90);
    saved(51, 38, 8, 60, 2, 57, 16, 37, 37, 31, 18);
    WinSetDrawWindow(windows[2]);
    saved(23, 4, 32, 24, 0, 7, 56, 0, 0, 3, 1);
    told(9);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinFillRectangle(box(129, 22, 44, 12), 5);
    saved(46, 18, 80, 36, 2, 158, 142, 95, 133, 32, 24);
    WinInvertChars("fjord", 2, 44, 46);
    saved(1, 40, 32, 36, 0, 40, 50, 53, 59, 12, 28);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    WinInvertRectangle(box(34, 155, 102, 81), 3);
    told(10);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinSetDrawWindow(windows[0]);
    WinDrawGrayLine(166, 122, 166, 165);
    bitmap(10005, 106, 56);
    WinSetDrawWindow(windows[2]);
    WinDrawChars("12:30 pm", 3, 10, 76);
    WinResetClip();
    WinSetDrawWindow(windows[1]);
    saved(22, 77, 5, 7, 0, 11, -9, 17, 15, 25, 66);
    saved(121, 5, 16, 136, 2, 50, 4, 125, 27, 129, 21);
    WinSetClip(box(56, 56, 10, 69));
    told(11);
    behind(11, 56, 77);
    WinDrawChars("gypsy quay", 7, 10, 26);
    saved(33, 35, 3, 30, 2, 10, 2, 11, 16, 50, 43);
    saved(37, 45, 12, 22, 1, 63, 64, 7, 8, 36, 42);
    WinSetDrawWindow(windows[2]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    saved(3, 30, 16, 25, 0, 10, 67, 29, 7, -13, 33);
    saved(143, 92, 1, 39, 1, 2, 128, 31, 111, 155, 95);
    WinCopyRectangle(windows[0], windows[1], box(94, 16, 1, 36), 35, 104, 0);
    WinSetDrawWindow(windows[1]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    told(12);
    saved(14, 60, 9, 20, 1, 15, 44, 16, 66, 29, 52);
    WinSetDrawWindow(windows[0]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    WinDrawRectangleFrame(roundFrame, box(118, 150, 77, 112));
    WinEraseChars("Rather a long text it is, too long", 15, 70, 4);
    WinDrawLine(39, 153, 39, 122);
    WinSetDrawWindow(windows[1]);
    WinCopyRectangle(windows[0], windows[1], box(146, 76, 6, 76), 56, 38, 1);
    WinSetClip(box(34, 67, 41, 75));
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    told(13);
    WinSetDrawWindow(windows[0]);
    WinResetClip();
    WinEraseWindow();
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinEraseRectangle(box(89, 42, 10, 84), 3);
    saved(28, 53, 48, 39, 1, 87, 45, 4, 5, 19, 69);
    WinSetDrawWindow(windows[1]);
    bitmap(10007, 77, 14);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    saved(6, 44, 16, 55, 1, 49, 85, 11, 6, 16, 64);
    saved(37, 86, 16, 9, 1, 45, 35, 45, 82, 43, 84);
    bitmap(10005, 42, 74);
    told(14);
    saved(58, 62, 3, 35, 1, 12, 60, 15, 42, 67, 54);
    bitmap(10005, 58, 61);
    WinSetDrawWindow(windows[2]);
    WinEraseRectangleFrame(boldRoundFrame, box(56, 3, 36, 66));
    saved(23, 23, 16, 37, 2, 17, 21, 1, 7, 15, 17);
    WinSetDrawWindow(windows[1]);
    WinDrawChars("gypsy quay", 8, 32, 81);
    saved(32, 17, 16, 57, 2, 2, 29, 19, 22, 39, 29);
    saved(9, 5, 3, 22, 1, 61, 42, 28, 33, 29, -15);
    WinSetDrawWindow(windows[0]);
    saved(51, 30, 16, 56, 2, 117, 41, 96, 66, 35, 41);
    told(15);
    behind(15, 56, 77);
    bitmap(10006, 24, 7);
    WinSetDrawWindow(windows[2]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    bitmap(10004, 44, 21);
    WinSetDrawWindow(windows[2]);
    saved(40, 28, 15, 29, 0, 29, 34, 3, 6, 20, 30);
    WinSetDrawWindow(windows[0]);
    WinCopyRectangle(windows[1], windows[0], box(6, 3, 52, 4), 94, 88, 4);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    WinDrawChars("12:30 pm", 5, 33, 103);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    told(16);
    WinEraseLine(94, -7, 0, -7);
    WinDrawRectangle(box(66, 21, 145, 23), 10);
    WinDrawChars("W", 1, 37, 48);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[0]);
    saved(121, 65, 14, 46, 0, 88, 99, 155, 8, 117, 75);
    WinFillRectangle(box(110, 39, 154, 15), 0);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[0]);
    saved(69, 134, 16, 5, 0, 98, -2, 101, 94, 61, 152);
    told(17);
    WinSetDrawWindow(windows[1]);
    WinSetClip(box(81, 96, 6, 7));
    WinSetDrawWindow(windows[2]);
    saved(32, 14, 4, 7, 2, 8, -10, 10, 11, 25, 12);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    saved(35, 49, 7, 4, 1, 53, -9, 2, 76, 27, 34);
    WinSetDrawWindow(windows[1]);
    WinDrawGrayRectangleFrame(popupFrame, box(19, 97, 5, 3));
    saved(52, 30, 5, 36, 2, 15, 94, 51, 1, 36, 26);
    WinEraseChars("12:30 pm", 5, 25, 7);
    WinSetDrawWindow(windows[1]);
    saved(22, 85, 6, 3, 1, 21, 62, 68, 26, 27, 87);
    told(18);
    WinDrawLine(63, 18, 10, 99);
    saved(1, 62, 48, 29, 0, 2, 87, 9, 53, 11, 42);
    WinSetDrawWindow(windows[0]);
    saved(121, 92, 16, 3, 2, 82, 110, 133, 51, 122, 102);
    WinDrawChars("W", 1, 56, 45);
    WinFillRectangle(box(34, 57, 3, 5), 0);
    WinSetDrawWindow(windows[2]);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    saved(5, 42, 2, 14, 0, -2, 1, 6, 11, 13, 24);
    WinSetDrawWindow(windows[2]);
    WinDrawLine(15, 29, 12, 77);
    told(19);
    behind(19, 56, 77);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinSetDrawWindow(windows[2]);
    saved(28, 49, 8, 17, 2, 26, 68, 15, 22, 42, 49);
    saved(46, 38, 10, 30, 1, 32, 86, 11, 38, 58, 45);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    WinSetClip(box(20, 67, 69, 67));
    WinSetClip(box(-1, 96, 63, 57));
    WinCopyRectangle(windows[1], windows[1], box(43, 72, 4, 10), 59, 104, 2);
    WinInvertRectangle(box(54, 73, 5, 7), 2);
    told(20);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[1]);
    WinSetDrawWindow(windows[2]);
    bitmap(10004, -8, 34);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[2]);
    WinCopyRectangle(windows[1], windows[2], box(55, 44, 10, 25), -5, -11, 1);
    WinDrawGrayRectangleFrame(roundFrame, box(39, -5, 26, 3));
    saved(44, 54, 4, 22, 0, 3, -11, 1, 6, 51, 36);
    WinCopyRectangle(windows[2], windows[0], box(38, 45, 17, 15), 82, 35, 5);
    WinDrawGrayLine(86, 82, 86, 154);
    told(21);
    WinSetDrawWindow(windows[2]);
    bitmap(10007, 48, 85);
    WinSetClip(box(36, 85, 6, 27));
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    WinSetClip(box(-3, 24, 21, 36));
    saved(28, 31, 16, 8, 2, 15, 71, 34, 30, 15, 43);
    saved(19, 45, 9, 9, 1, -10, 72, 27, 5, 10, 55);
    FrmDrawForm(form);
    WinSetDrawWindow(windows[1]);
    saved(20, 52, 16, 23, 2, -11, 60, 8, 72, 37, 57);
    told(22);
    WinDrawChars("Rather a long text it is, too long", 16, 47, 12);
    saved(26, 6, 3, 3, 0, 32, 23, 53, 32, 18, 25);
    WinSetDrawWindow(windows[0]);
    WinEraseLine(39, 78, 39, 70);
    WinResetClip();
    WinSetDrawWindow(windows[2]);
    FrmEraseForm(form);
    WinSetDrawWindow(windows[2]);
    bitmap(10005, -5, 17);
    WinInvertChars("fjord", 2, -9, 45);
    WinCopyRectangle(windows[0], windows[2], box(103, 147, 41, 12), 42, -9, 4);
    told(23);
    behind(23, 56, 77);

    alertsClose();
    probeEnd();
    return 0;
}
