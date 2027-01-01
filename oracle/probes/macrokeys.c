/*
 * Shortcuts whose expansions hold more than text, as dotshortcuts draws
 * them: a byte 1 and a key in hexadecimal digits, its character, code and
 * modifiers, without the last, whole, of a digit more, and of what are no
 * digits; a byte 2, and what is after it; and a byte 3 of an act there is
 * not. Cut short, or after a letter, the device reads past its end.
 */

#include "probe.h"

#define SHORTCUT "35,190 65,190 50,172 50,208"
#define COMMAND "36,208 64,172"

static void stroke(const Char *points, Int32 after)
{
    Char args[120];

    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after ");
    probeNumber(args + StrLen(args), after);
    probe("pen", args, "1000");
}

static const Char *letter(Char c)
{
    switch (c) {
    case 't':
        return "35,172 65,172 65,208";
    case 's':
        return "64,174 40,175 38,186 62,194 60,206 36,207";
    case 'd':
        return "38,172 38,208 38,172 60,182 60,198 38,208";
    case '/':
        return COMMAND;
    default:
        return SHORTCUT;
    }
}

/* What is drawn, a stroke each, and the characters that come of it. */
static void draw(const Char *what)
{
    EventType event;
    UInt32 until;
    Int32 at = 300;
    const Char *c;
    Char *p = probeResult;
    static Char keys[200];

    for (c = what; *c; c++) {
        stroke(letter(*c), at);
        at += 1400;
    }
    until = TimGetTicks() + (at + 600) / 10;
    p = keys;
    while (TimGetTicks() < until) {
        EvtGetEvent(&event, 5);
        SysHandleEvent(&event);
        if (event.eType != keyDownEvent || p > keys + 180)
            continue;
        p = probeNumber(p, event.data.keyDown.chr);
        if (event.data.keyDown.keyCode) {
            *p++ = ':';
            p = probeNumber(p, event.data.keyDown.keyCode);
        }
        if (event.data.keyDown.modifiers) {
            *p++ = '+';
            p = probeNumber(p, event.data.keyDown.modifiers);
        }
        *p++ = ' ';
    }
    *p = 0;
    probe("keys", what, keys);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    GrfAddMacro("td", (UInt8 *)"\001" "00410000", 9);
    GrfAddMacro("tt", (UInt8 *)"\001" "0042001F0004", 13);
    GrfAddMacro("st", (UInt8 *)"\001" "00630000" "0000b", 14);
    GrfAddMacro("dd", (UInt8 *)"a\002\001b", 4);
    GrfAddMacro("sd", (UInt8 *)"\001" "0044000A0008", 13);
    GrfAddMacro("dt", (UInt8 *)"\001" "0z4/0000", 9);
    GrfAddMacro("ss", (UInt8 *)"x\003\007y", 4);
    draw("*td");
    draw("*tt");
    draw("*st");
    draw("*dd");
    draw("*sd");
    draw("*dt");
    draw("*ss");
    probeEnd();
    return 0;
}
