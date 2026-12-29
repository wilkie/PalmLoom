/*
 * Graffiti's other shifts and strokes under caps lock: strokes and taps
 * the host makes in the letters' half of the writing area but where said,
 * the events that come of them, as case:capitals records them, and after
 * each what GrfGetState answers and the state indicator pictured
 * (picture.h). First with no lock the extended shift and a line down;
 * then, caps lock set by GrfSetState, a line down, i, after most:
 * the extended shift and i; a tap and i; two taps; the extended shift
 * and a tap; the command stroke; the next field's and the field before's;
 * a backspace; a line down among the numbers; the extended shift and the
 * shift's stroke; and a tap and the shift's stroke.
 */

#include "probe.h"
#include "picture.h"

#define EXTENDED "36,172 64,208"
#define DOWN "50,172 50,208"
#define UP "50,208 50,172"
#define TAP ""

static const Char *strokes[] = {
    EXTENDED, DOWN,
    /* caps lock set */
    EXTENDED, DOWN, DOWN,
    TAP, DOWN, DOWN,
    TAP, TAP,
    EXTENDED, TAP,
    "40,205 70,175", DOWN, /* command */
    "50,172 50,208 50,172", /* the next field */
    "50,208 50,172 50,208", /* the field before */
    "65,190 35,190", DOWN, /* backspace */
    "110,172 110,208", /* 1 */
    EXTENDED, UP, DOWN,
    TAP, UP, DOWN,
};
#define STROKES (sizeof strokes / sizeof strokes[0])
#define APART 1400
#define LOCKED 2

static void state(const Char *when)
{
    Boolean caps, num, automatic;
    UInt16 shift;
    Char *p;

    GrfGetState(&caps, &num, &shift, &automatic);
    p = probeNumber(probeResult, caps);
    *p++ = ' ';
    p = probeNumber(p, num);
    *p++ = ' ';
    p = probeNumber(p, shift);
    *p++ = ' ';
    probeNumber(p, automatic);
    probe("state", when, probeResult);
    picture(when);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    EventType event;
    FormType *form;
    UInt32 start, next;
    UInt16 i, n = 0, step = 0;
    Char args[80], *p;
    Boolean handled;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(3000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);

    for (i = 0; i < STROKES; i++) {
        StrCopy(args, *strokes[i] ? "stroke " : "tap 50 190");
        StrCat(args, strokes[i]);
        StrCat(args, " after ");
        probeNumber(args + StrLen(args), 500 + (Int32)i * APART);
        probe("pen", args, *strokes[i] ? "1000" : "100");
    }
    start = TimGetTicks();
    next = start + 40;
    while (step <= STROKES) {
        /* Just before each stroke, what the one before it left. */
        if (TimGetTicks() >= next) {
            StrCopy(args, "after ");
            probeNumber(args + 6, step);
            state(args);
            if (step == LOCKED) {
                GrfSetState(true, false, false);
                state("set");
            }
            step++;
            next = start + (400 + (UInt32)step * APART) / 10;
        }
        EvtGetEvent(&event, 5);
        if (event.eType == nilEvent || event.eType == penMoveEvent)
            continue;
        handled = SysHandleEvent(&event);
        StrCopy(args, "event ");
        probeNumber(args + 6, n++);
        p = probeNumber(probeResult, event.eType);
        *p++ = ' ';
        p = probeNumber(p, handled);
        if (event.eType == keyDownEvent) {
            *p++ = ' ';
            p = probeNumber(p, event.data.keyDown.chr);
            *p++ = ' ';
            p = probeNumber(p, event.data.keyDown.keyCode);
            *p++ = ' ';
            p = probeNumber(p, event.data.keyDown.modifiers);
        }
        probe("event", args, probeResult);
    }

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
