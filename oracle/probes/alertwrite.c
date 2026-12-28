/*
 * An alert written over: over a form with a field that has the focus, an
 * alert of two buttons, the second its default. An i, a 1 and the command
 * stroke and an i written, the page keys pressed, and the writing area
 * tapped, each pictured; "Yes" tapped. The same alert again, and Date
 * Book's hard button: the button it answers, and the picture after; the
 * field's text after both. Screens by hash only.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormPtr form;
    FieldPtr field;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    pictureOpen();
    form = FrmInitForm(1700);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    FrmSetFocus(form, FrmGetObjectIndex(form, 1705));
    field = (FieldPtr)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1705));

    pictureLater("alert", 1000);
    probe("pen", "stroke 50,172 50,208 after 1500", "1000");
    pictureLater("i", 3000);
    probe("pen", "stroke 120,172 120,208 after 3500", "1000");
    pictureLater("one", 5000);
    probe("pen", "stroke 40,208 65,172 after 5500", "1000");
    pictureLater("command", 7000);
    probe("pen", "stroke 50,172 50,208 after 7500", "1000");
    pictureLater("command i", 9000);
    probe("button", "press down after 9500", "200");
    pictureLater("down", 10500);
    probe("button", "press up after 11000", "200");
    pictureLater("up", 12000);
    probe("pen", "tap 50 190 after 12500", "200");
    pictureLater("tapped", 13500);
    probe("pen", "tap 20 148 after 14000", "200");
    number("FrmAlert", "written over, Yes tapped", FrmAlert(1702));
    picture("ended");
    number("FldGetTextLength", "after", FldGetTextLength(field));

    probe("button", "press 1 after 1000", "200");
    number("FrmAlert", "a hard button", FrmAlert(1702));
    picture("ended by a button");
    number("FldGetTextLength", "after a button", FldGetTextLength(field));

    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
