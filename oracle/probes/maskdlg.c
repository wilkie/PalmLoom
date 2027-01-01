/*
 * The scroll button and the first hard button pressed while a call of the
 * system's waits for the pen, FrmHelp of three pages, a popup list longer
 * than it shows, FrmAlert and FrmDoDialog: with all the buttons taken,
 * then with them masked by KeySetMask, then the lower half alone. Pictured
 * after each press; then a tap that ends it, what the call answers, how
 * long it took, and the keys queued after. The forms and texts are in
 * maskdlg.rcp.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static UInt32 began;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void presses(const Char *name, const Char *at)
{
    Char args[40];

    probe("button", "press down after 800", "300");
    StrCopy(args, name);
    StrCat(args, " down");
    pictureLater(args, 1600);
    probe("button", "press up after 2200", "300");
    StrCopy(args, name);
    StrCat(args, " up");
    pictureLater(args, 3000);
    StrCopy(args, "tap ");
    StrCat(args, at);
    StrCat(args, " after 3600");
    probe("pen", args, "200");
    began = TimGetTicks();
}

static void left(const Char *name, Int32 answer)
{
    UInt32 took = TimGetTicks() - began;
    Char *p;
    EventType e;

    number("half seconds", name, (Int32)((took + 25) / 50));
    number("answer", name, answer);
    p = probeResult;
    *p = 0;
    began = TimGetTicks();
    while (TimGetTicks() < began + 50) {
        EvtGetEvent(&e, 10);
        if (e.eType == keyDownEvent && e.data.keyDown.chr != lowBatteryChr) {
            p = probeNumber(p, e.data.keyDown.chr);
            *p++ = ' ';
            p = probeNumber(p, e.data.keyDown.modifiers);
            *p++ = ' ';
            *p = 0;
        }
    }
    probe("keys", name, probeResult);
    picture(name);
}

static void all(UInt16 set, FormType *form)
{
    static const Char *const names[3][5] = {
        { "help", "list", "alert", "dialog", "hard" },
        { "help masked", "list masked", "alert masked", "dialog masked", "hard masked" },
        { "help half", "list half", "alert half", "dialog half", "hard half" },
    };
    const Char *const *name = names[set];
    FormType *dialog;
    UInt16 answer;

    presses(name[0], "20 150");
    FrmHelp(1712);
    left(name[0], 0);
    presses(name[1], "40 40");
    left(name[1], LstPopupList(FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1200))));
    presses(name[2], "20 145");
    left(name[2], FrmAlert(1000));
    dialog = FrmInitForm(1300);
    presses(name[3], "28 146");
    answer = FrmDoDialog(dialog);
    FrmDeleteForm(dialog);
    left(name[3], answer);
    if (set != 1)
        return;
    probe("button", "press 1 after 800", "300");
    pictureLater(name[4], 1600);
    probe("pen", "tap 20 145 after 2200", "200");
    began = TimGetTicks();
    left(name[4], FrmAlert(1000));
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    all(0, form);
    KeySetMask(~(keyBitHard1 | keyBitHard2 | keyBitHard3 | keyBitHard4 | keyBitPageUp | keyBitPageDown));
    all(1, form);
    KeySetMask(~keyBitPageDown);
    all(2, form);
    KeySetMask(keyBitsAll);
    probeEnd();
    return 0;
}
