/*
 * FrmSetEventHandler given a nil form, as Patience gives it before its
 * New Game dialog: where the handler is written, read back at the low
 * addresses a form's handler field would be at from nought, before and
 * after; then the probe goes on. On the retail ROM only: the debug ROM
 * stops at it.
 */

#include "probe.h"

static Boolean handler(EventType *e)
{
    return false;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    volatile UInt16 *low = (volatile UInt16 *)0x30;
    UInt32 h = (UInt32)handler;
    Char *p;
    Int16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    FrmSetEventHandler(0, handler);
    p = probeResult;
    for (i = 0; i < 4; i++) {
        UInt16 word = low[i];

        if (word == (UInt16)(h >> 16))
            *p++ = 'H';
        else if (word == (UInt16)h)
            *p++ = 'L';
        else
            *p++ = '.';
    }
    *p = 0;
    probe("words at 30 to 37", "the handler's high and low", probeResult);
    probe("after", "", "went on");
    probeEnd();
    return 0;
}
