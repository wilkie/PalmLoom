/*
 * SysGraffitiReferenceDialog and SysKeyboardDialog called by a program,
 * over its form with a field with the focus: Graffiti Help of each of its
 * six pages and of the default, each pictured and Done tapped; an "i"
 * written in the default's, pictured; and the keyboard of the default, the
 * letters and the numbers, each pictured and Done, the events waiting after
 * each taken and recorded; called again before they are, the keyboard does
 * nothing. Screens by hash only.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static void ask(Int16 x, Int16 y, Int32 after)
{
    Char args[40];
    Char *p;

    StrCopy(args, "tap ");
    p = probeNumber(args + 4, x);
    *p++ = ' ';
    p = probeNumber(p, y);
    if (after) {
        StrCopy(p, " after ");
        probeNumber(p + 7, after);
    }
    probeNumber(probeResult, 200);
    probe("pen", args, probeResult);
}

static void stroke(const Char *points, Int32 after)
{
    Char args[60];
    Char *p;

    StrCopy(args, "stroke ");
    StrCat(args, points);
    StrCat(args, " after ");
    p = args + StrLen(args);
    probeNumber(p, after);
    probeNumber(probeResult, 1000);
    probe("pen", args, probeResult);
}

static void help(const Char *name, ReferenceType page)
{
    pictureLater(name, 1200);
    ask(25, 150, 1800);
    SysGraffitiReferenceDialog(page);
}

static void keys(const Char *name, KeyboardType kind)
{
    pictureLater(name, 1200);
    ask(25, 150, 1800);
    SysKeyboardDialog(kind);
}

/* The events waiting, taken, and what each is. */
static void taken(FormType *form, const Char *after)
{
    EventType event;

    for (;;) {
        EvtGetEvent(&event, 0);
        probeNumber(probeResult, event.eType);
        probe("event", after, probeResult);
        if (event.eType == nilEvent)
            break;
        FrmHandleEvent(form, &event);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1900);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    FrmSetFocus(form, FrmGetObjectIndex(form, 1901));

    picture("form");
    help("page 0", (ReferenceType)0);
    help("page 1", (ReferenceType)1);
    help("page 2", (ReferenceType)2);
    help("page 3", (ReferenceType)3);
    help("page 4", (ReferenceType)4);
    help("page 5", (ReferenceType)5);
    stroke("50,172 50,208", 1000);
    pictureLater("written", 2500);
    ask(25, 150, 3100);
    SysGraffitiReferenceDialog(referenceDefault);
    SysKeyboardDialog(kbdDefault);
    taken(form, "help");
    keys("keyboard, default", kbdDefault);
    SysKeyboardDialog(kbdDefault);
    taken(form, "keyboard");
    keys("keyboard, letters", kbdAlpha);
    taken(form, "keyboard letters");
    keys("keyboard, numbers", kbdNumbersAndPunc);
    taken(form, "keyboard numbers");
    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
