/*
 * The stroke from the writing area up the display with a dialog up:
 * FrmDoDialog's, an alert's, the keyboard's and Graffiti Help's own, each
 * pictured after it, then Graffiti Help's Done tapped and the dialog's
 * own button; and the backlight's key for the stroke, in FrmDoDialog's.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void later(const Char *name, const Char *what, UInt32 after)
{
    Char label[40];

    StrCopy(label, name);
    StrCat(label, " ");
    StrCat(label, what);
    pictureLater(label, after);
}

static void ask(const Char *name)
{
    probe("pen", "stroke 60,200 60,30 after 1000", "1000");
    later(name, "stroked", 3500);
    probe("pen", "tap 22 150 after 4000", "200");
    later(name, "tapped", 5500);
    probe("pen", "tap 22 150 after 6000", "200");
}

static void left(const Char *name)
{
    EventType event;
    UInt32 until = TimGetTicks() + 550;
    Char *p = probeResult;

    while (TimGetTicks() < until) {
        EvtGetEvent(&event, 5);
        if (event.eType == keyDownEvent) {
            p = probeNumber(p, event.data.keyDown.chr);
            *p++ = ' ';
        }
        SysHandleEvent(&event);
    }
    *p = 0;
    probe("left", name, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form, *dialog;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    FrmSetFocus(form, FrmGetObjectIndex(form, 1001));
    InsPtEnable(false);

    dialog = FrmInitForm(1100);
    ask("dialog");
    number("FrmDoDialog", "no focus", FrmDoDialog(dialog));
    FrmDeleteForm(dialog);
    left("dialog");

    ask("alert");
    number("FrmAlert", "", FrmAlert(1200));
    left("alert");

    ask("keyboard");
    SysKeyboardDialog(kbdAlpha);
    InsPtEnable(false);
    left("keyboard");
    picture("after the keyboard");

    ask("help");
    SysGraffitiReferenceDialog(referenceDefault);
    InsPtEnable(false);
    left("help");
    picture("after help");

    PrefSetPreference(prefRonamaticChar, 0x0113);
    dialog = FrmInitForm(1100);
    ask("backlight");
    number("FrmDoDialog", "backlight", FrmDoDialog(dialog));
    FrmDeleteForm(dialog);
    left("backlight");
    picture("after");
    probeEnd();
    return 0;
}
