/*
 * An alarm going off while a dialog of the system's is up: the probe's own
 * alarm, two seconds ahead of an alert, and then of SelectDay. Each launch
 * it gives is noted in features, its command, and its display shows an
 * alert of its own: pictured, then left by its button; the dialog under it
 * pictured, and left too.
 */

#define PICTURE_LATER
#include "probe.h"
#include "picture.h"

#define NOTE 'PrbA'

static void asked(const Char *name)
{
    Char label[40];

    StrCopy(label, name);
    StrCat(label, " alarm");
    pictureLater(label, 4000);
    probe("pen", "tap 22 150 after 4500", "200");
    StrCopy(label, name);
    StrCat(label, " under");
    pictureLater(label, 6000);
    probe("pen", "tap 22 150 after 6500", "200");
}

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void note(UInt16 cmd)
{
    UInt32 count = 0;
    FtrGet(NOTE, 0, &count);
    FtrSet(NOTE, (UInt16)(1 + 2 * count), cmd);
    FtrSet(NOTE, (UInt16)(2 + 2 * count), TimGetTicks());
    FtrSet(NOTE, 0, count + 1);
}

static void notes(const Char *of, UInt32 from)
{
    UInt32 count = 0, i, v;
    FtrGet(NOTE, 0, &count);
    number("launches", of, (Int32)count);
    for (i = 0; i < count; i++) {
        FtrGet(NOTE, (UInt16)(1 + 2 * i), &v);
        number("command", of, (Int32)v);
        FtrGet(NOTE, (UInt16)(2 + 2 * i), &v);
        number("a second or more after", of, (Int32)((v - from) / 100 > 0));
    }
    FtrSet(NOTE, 0, 0);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    UInt16 card;
    LocalID self;
    UInt32 from;
    FormType *form;
    Int16 month = 1, day = 1, year = 1998;

    if (cmd == sysAppLaunchCmdAlarmTriggered) {
        note(cmd);
        return 0;
    }
    if (cmd == sysAppLaunchCmdDisplayAlarm) {
        note(cmd);
        note(100 + FrmAlert(1200));
        return 0;
    }
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    FtrSet(NOTE, 0, 0);
    SysCurAppDatabase(&card, &self);
    pictureOpen();

    form = FrmInitForm(1100);
    from = TimGetTicks();
    number("AlmSetAlarm", "dialog", AlmSetAlarm(0, self, 0x77UL, TimGetSeconds() + 2, false));
    asked("dialog");
    number("FrmDoDialog", "", FrmDoDialog(form));
    number("over by", "dialog", (Int32)((TimGetTicks() - from) / 100));
    FrmDeleteForm(form);
    notes("dialog", from);

    from = TimGetTicks();
    number("AlmSetAlarm", "day", AlmSetAlarm(0, self, 0x77UL, TimGetSeconds() + 2, false));
    asked("day");
    probe("pen", "tap 80 80 after 7500", "200");
    number("SelectDay", "", SelectDay(selectDayByDay, &month, &day, &year, "Day"));
    number("over by", "day", (Int32)((TimGetTicks() - from) / 100));
    notes("day", from);

    from = TimGetTicks();
    AlmSetAlarm(0, self, 0x77UL, TimGetSeconds() + 2, false);
    asked("help");
    SysGraffitiReferenceDialog(referenceDefault);
    number("over by", "help", (Int32)((TimGetTicks() - from) / 100));
    notes("help", from);
    FtrUnregister(NOTE, 0);
    picture("after");
    probeEnd();
    return 0;
}
