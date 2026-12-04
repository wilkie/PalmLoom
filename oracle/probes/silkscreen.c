/*
 * The silkscreen's buttons, as EvtGetPenBtnList gives them: each one's
 * rectangle on the digitizer and the key it makes, its character, key code
 * and modifiers.
 */

#include "probe.h"

typedef struct {
    RectangleType bounds;
    UInt16 character;
    UInt16 keyCode;
    UInt16 modifiers;
} Button;

const Button *ButtonList(UInt16 *count) SYS_TRAP(sysTrapEvtGetPenBtnList);

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    const Button *list;
    UInt16 count = 0, i;
    Char args[16], *p;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    list = ButtonList(&count);
    probeNumber(probeResult, count);
    probe("buttons", "", probeResult);
    for (i = 0; i < count; i++) {
        StrCopy(args, "button ");
        probeNumber(args + 7, i);
        p = probeNumber(probeResult, list[i].bounds.topLeft.x);
        *p++ = ' ';
        p = probeNumber(p, list[i].bounds.topLeft.y);
        *p++ = ' ';
        p = probeNumber(p, list[i].bounds.extent.x);
        *p++ = ' ';
        p = probeNumber(p, list[i].bounds.extent.y);
        *p++ = ' ';
        p = probeNumber(p, list[i].character);
        *p++ = ' ';
        p = probeNumber(p, list[i].keyCode);
        *p++ = ' ';
        probeNumber(p, list[i].modifiers);
        probe("button", args, probeResult);
    }

    probeEnd();
    return 0;
}
