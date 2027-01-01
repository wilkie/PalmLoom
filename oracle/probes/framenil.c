/*
 * Frames with a shadow about rectangles too small for them: each of no
 * width or height, or one, two or three, drawn and then inverted, the popup
 * frame, the dialog's, and two of others' parts: the screen by hash
 * (picture.h) after each width, its four heights side by side.
 */

#include "probe.h"
#include "picture.h"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const UInt16 frames[] = {popupFrame, dialogFrame, 0x0305, 0x0109, 0x0005};
    RectangleType r;
    UInt16 f, w, h, k;
    Char name[20];

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    for (k = 0; k < 2; k++)
        for (f = 0; f < 5; f++)
            for (w = 0; w < 4; w++) {
                WinEraseWindow();
                for (h = 0; h < 4; h++) {
                    r.topLeft.x = 21 + 30 * h;
                    r.topLeft.y = 40;
                    r.extent.x = w;
                    r.extent.y = h;
                    if (k)
                        WinInvertRectangleFrame(frames[f], &r);
                    else
                        WinDrawRectangleFrame(frames[f], &r);
                }
                StrPrintF(name, "%s %x %d", k ? "invert" : "draw", frames[f], w);
                picture(name);
            }
    probeEnd();
    return 0;
}
