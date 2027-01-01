/*
 * The device turning itself off while a call of the system's waits:
 * FrmHelp, a popup list, FrmAlert and FrmDoDialog; woken by the first hard
 * button, which is given no program but this one, then ended by a tap; with
 * that button masked by KeySetMask; and the button the Date Book's again.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

static UInt32 began, seconds;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* Off within eight seconds, on at nine and a half, ended at eleven. */
static void idle(const Char *name, const Char *at)
{
    Char args[40];

    StrCopy(args, name);
    StrCat(args, " off");
    pictureLater(args, 9000);
    probe("button", "press 1 after 9500", "300");
    StrCopy(args, name);
    StrCat(args, " on");
    pictureLater(args, 10500);
    StrCopy(args, "tap ");
    StrCat(args, at);
    StrCat(args, " after 11000");
    probe("pen", args, "200");
    EvtResetAutoOffTimer();
    began = TimGetTicks();
    seconds = TimGetSeconds();
}

static void left(const Char *name, Int32 answer)
{
    UInt32 took = TimGetTicks() - began;
    Char *p;
    EventType e;

    seconds = TimGetSeconds() - seconds;
    number("off a second or more", name, seconds * 100 > took + 100);
    number("answer", name, answer);
    p = probeResult;
    *p = 0;
    began = TimGetTicks();
    while (TimGetTicks() < began + 50) {
        EvtGetEvent(&e, 10);
        if (e.eType == nilEvent || e.eType == penUpEvent || e.eType == penMoveEvent)
            continue;
        p = probeNumber(p, e.eType);
        if (e.eType == keyDownEvent) {
            *p++ = ':';
            p = probeNumber(p, e.data.keyDown.chr);
            *p++ = ':';
            p = probeNumber(p, e.data.keyDown.modifiers);
        }
        *p++ = ' ';
        *p = 0;
    }
    probe("events", name, probeResult);
    picture(name);
}

static UInt32 own(void)
{
    UInt16 card;
    LocalID id;
    UInt32 creator = 0;

    SysCurAppDatabase(&card, &id);
    DmDatabaseInfo(card, id, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, &creator);
    return creator;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form, *dialog;
    UInt32 was;
    UInt16 answer;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    was = PrefGetPreference(prefHard1CharAppCreator);
    PrefSetPreference(prefHard1CharAppCreator, own());
    SysSetAutoOffTime(3);
    idle("help", "20 150");
    FrmHelp(1712);
    left("help", 0);
    idle("list", "40 40");
    left("list", LstPopupList(FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1200))));
    idle("alert", "20 145");
    left("alert", FrmAlert(1000));
    dialog = FrmInitForm(1300);
    idle("dialog", "28 146");
    answer = FrmDoDialog(dialog);
    FrmDeleteForm(dialog);
    left("dialog", answer);
    KeySetMask(~(UInt32)keyBitHard1);
    idle("masked", "20 145");
    left("masked", FrmAlert(1000));
    KeySetMask(keyBitsAll);
    PrefSetPreference(prefHard1CharAppCreator, was);
    idle("date book", "20 145");
    left("date book", FrmAlert(1000));
    probeEnd();
    return 0;
}
