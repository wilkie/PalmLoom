/*
 * WinInvertRectangleFrame of each kind of frame, over white and over a
 * black patch, then again, which should leave what was there; and of one
 * partly past the clip.
 */

#include "probe.h"
#include "picture.h"

static void frame(UInt16 type, const Char *name)
{
    RectangleType r;

    WinEraseWindow();
    RctSetRectangle(&r, 40, 0, 50, 160);
    WinDrawRectangle(&r, 0);
    RctSetRectangle(&r, 20, 50, 41, 30);
    WinInvertRectangleFrame((FrameType)type, &r);
    picture(name);
    WinInvertRectangleFrame((FrameType)type, &r);
    picture("again");
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    RectangleType r;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    frame(noFrame, "none");
    frame(simpleFrame, "simple");
    frame(rectangleFrame, "rectangle");
    frame(boldRoundFrame, "bold round");
    frame(roundFrame, "round");
    frame(popupFrame, "popup");
    frame(dialogFrame, "dialog");
    frame(menuFrame, "menu");
    frame(0x0002, "two wide");
    frame(0x0003, "three wide");
    WinEraseWindow();
    RctSetRectangle(&r, 25, 55, 30, 40);
    WinSetClip(&r);
    RctSetRectangle(&r, 20, 50, 41, 30);
    WinInvertRectangleFrame(popupFrame, &r);
    WinResetClip();
    picture("clipped");
    probeEnd();
    return 0;
}
