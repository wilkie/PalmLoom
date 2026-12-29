/*
 * Drawing in a pseudo-random order, seed 1: 55 calls that draw lines,
 * rectangles, frames and text, copy, scroll, clip and set the pattern, the
 * font and the underline, in the form's window, one off the screen and one
 * framed upon it; and after each the clip, the draw window's bounds and
 * what the call gives back; and the screen by hash (picture.h).
 */

#include "probe.h"
#include "picture.h"

static UInt32 seed = 1UL;

static UInt16 any(UInt16 below)
{
    seed = seed * 1103515245UL + 12345;
    return (UInt16)((seed >> 16) % below);
}

static Char *next(Char *p, Int32 value)
{
    p = probeNumber(p, value);
    *p++ = ' ';
    *p = 0;
    return p;
}

static Char *four(Char *p, const RectangleType *r)
{
    p = next(p, r->topLeft.x);
    p = next(p, r->topLeft.y);
    p = next(p, r->extent.x);
    return next(p, r->extent.y);
}

UInt32 PilotMain(UInt16 cmd, void *params, UInt16 flags)
{
    static Char args[60];
    static const FrameType frames[] = { simpleFrame, roundFrame, boldRoundFrame, popupFrame, dialogFrame, rectangleFrame };
    static const Char *const texts[] = { "a", "Words", "Two words", "gjpqy_|", "" };
    CustomPatternType patterns[3] = { { 0x88, 0x44, 0x22, 0x11, 0x88, 0x44, 0x22, 0x11 }, { 0xFF, 0xFF, 0, 0, 0xF0, 0xF0, 0x0F, 0x0F }, { 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55 } };
    FormType *form;
    WinHandle windows[3];
    RectangleType r;
    UInt16 step, error;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(4040);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    windows[0] = WinGetDrawWindow();
    windows[1] = WinCreateOffscreenWindow(90, 70, screenFormat, &error);
    RctSetRectangle(&r, 30, 60, 80, 50);
    windows[2] = WinCreateWindow(&r, dialogFrame, false, false, &error);
    WinSetDrawWindow(windows[1]);
    WinEraseWindow();
    WinSetDrawWindow(windows[0]);
    picture("drawn");
    for (step = 0; step < 55; step++) {
        UInt16 call = any(30), kind = any(7);
        Int16 x = (Int16)any(170) - 8, y = (Int16)any(150) + 10, w = any(90), h = any(70);
        const Char *text = texts[kind % 5], *name;
        RectangleType left;
        Int32 answer = 0;
        Char *p = args;

        if (WinGetDrawWindow() != windows[0]) {
            x /= 2;
            y /= 2;
        }
        RctSetRectangle(&r, x, y, w, h);
        RctSetRectangle(&left, 0, 0, 0, 0);
        p = next(p, step);
        p = next(p, kind);
        four(p, &r);
        switch (call) {
        case 0:
            name = "WinDrawLine";
            WinDrawLine(x, y, x + w - 40, y + h - 30);
            break;
        case 1:
            name = "WinDrawGrayLine";
            WinDrawGrayLine(x, y, x + w, kind & 1 ? y : y + h);
            break;
        case 2:
            name = "WinEraseLine";
            WinEraseLine(x, y, x + w, y + h - 30);
            break;
        case 3:
            name = "WinInvertLine";
            WinInvertLine(x, y, x + w - 40, y + h);
            break;
        case 4:
            name = "WinFillLine";
            WinFillLine(x, y, x + w, y + h);
            break;
        case 5:
        case 6:
            name = "WinDrawRectangle";
            WinDrawRectangle(&r, kind * 2);
            break;
        case 7:
            name = "WinEraseRectangle";
            WinEraseRectangle(&r, kind * 3);
            break;
        case 8:
        case 9:
            name = "WinInvertRectangle";
            WinInvertRectangle(&r, kind);
            break;
        case 10:
        case 11:
            name = "WinFillRectangle";
            WinFillRectangle(&r, kind);
            break;
        case 12:
            name = "WinDrawRectangleFrame";
            WinDrawRectangleFrame(frames[kind % 6], &r);
            break;
        case 13:
            name = "WinDrawGrayRectangleFrame";
            WinDrawGrayRectangleFrame(frames[kind % 6], &r);
            break;
        case 14:
            name = "WinEraseRectangleFrame";
            WinEraseRectangleFrame(frames[kind % 6], &r);
            break;
        case 15:
            name = "WinInvertRectangleFrame";
            WinInvertRectangleFrame(frames[kind % 6], &r);
            break;
        case 16:
            name = "WinDrawChars";
            WinDrawChars(text, StrLen(text), x, y);
            break;
        case 17:
            name = "WinInvertChars";
            WinInvertChars(text, StrLen(text), x, y);
            break;
        case 18:
            name = "WinEraseChars";
            WinEraseChars(text, StrLen(text), x, y);
            break;
        case 19:
        case 20:
        case 21: {
            UInt16 from = any(3), to = any(3);
            Coord toX = any(100), toY = any(80);

            name = "WinCopyRectangle";
            next(next(next(next(args + StrLen(args), from), to), toX), toY);
            WinCopyRectangle(windows[from], windows[to], &r, toX, toY, (WinDrawOperation)kind);
            break;
        }
        case 22:
            name = "WinScrollRectangle";
            WinScrollRectangle(&r, (WinDirectionType)(kind % 4), kind * 4, &left);
            break;
        case 23:
            name = "WinSetClip";
            WinSetClip(&r);
            break;
        case 24:
            name = "WinResetClip";
            WinResetClip();
            break;
        case 25:
            name = "WinClipRectangle";
            WinClipRectangle(&r);
            left = r;
            break;
        case 26:
            name = "WinSetDrawWindow";
            WinSetDrawWindow(windows[kind % 3]);
            break;
        case 27:
            name = "WinSetPattern";
            WinSetPattern((const CustomPatternType *)&patterns[kind % 3]);
            break;
        case 28:
            name = "WinSetUnderlineMode";
            answer = WinSetUnderlineMode((UnderlineModeType)(kind % 3));
            break;
        default:
            name = "FntSetFont";
            answer = FntSetFont((FontID)(kind % 4));
        }
        p = next(probeResult, answer);
        p = four(p, &left);
        WinGetClip(&r);
        p = four(p, &r);
        WinGetWindowBounds(&r);
        p = four(p, &r);
        next(p, FntGetFont());
        probe(name, args, probeResult);
        picture(args);
    }
    probeEnd();
    return 0;
}
