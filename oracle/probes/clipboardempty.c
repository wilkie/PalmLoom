/*
 * ClipboardGetItem before anything was added to the clipboard, of each
 * format: text, ink and bitmap; the handle answered, none or not, and the
 * length it writes, over 0xAAAA; then text added and got again, and ink
 * after that.
 */

#include "probe.h"

static void got(const Char *args, ClipboardFormatType format)
{
    UInt16 length = 0xAAAA;
    MemHandle h = ClipboardGetItem(format, &length);
    Char result[32], *p;

    p = probeNumber(result, h != 0);
    *p++ = ' ';
    probeNumber(p, length);
    probe("got", args, result);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    got("text", clipboardText);
    got("ink", clipboardInk);
    got("bitmap", clipboardBitmap);
    ClipboardAddItem(clipboardText, "abc", 3);
    got("text after", clipboardText);
    got("ink after", clipboardInk);
    probeEnd();
    return 0;
}
