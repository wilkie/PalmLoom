/*
 * The system's dialogs called by a program already asked to stop: an
 * appStopEvent queued, then each called, nothing tapped; what it answers,
 * and how many appStopEvents wait after it.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void stop(void)
{
    EventType event;

    MemSet(&event, sizeof event, 0);
    event.eType = appStopEvent;
    EvtAddEventToQueue(&event);
}

static void stops(const Char *after)
{
    EventType event;
    Int16 count = 0;

    for (;;) {
        EvtGetEvent(&event, 0);
        if (event.eType == nilEvent)
            break;
        if (event.eType == appStopEvent)
            count++;
        else if (!SysHandleEvent(&event))
            FrmHandleEvent(FrmGetActiveForm(), &event);
    }
    number("stops", after, count);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form, *dialog;
    ListType *list;
    DmOpenRef db;
    TimeType start, end;
    UInt16 category = 1;
    Int16 month = 3, day = 17, year = 1998;

    if (cmd != sysAppLaunchCmdNormalLaunch || !probeOpen())
        return 0;
    form = FrmInitForm(1700);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    FrmSetFocus(form, FrmGetObjectIndex(form, 1704));
    stops("none");

    stop();
    FrmHelp(1700);
    stops("FrmHelp");

    stop();
    dialog = FrmInitForm(1800);
    number("FrmDoDialog", "", FrmDoDialog(dialog));
    FrmDeleteForm(dialog);
    stops("FrmDoDialog");

    stop();
    number("FrmAlert", "", FrmAlert(1700));
    stops("FrmAlert");

    stop();
    SysGraffitiReferenceDialog(referenceDefault);
    stops("SysGraffitiReferenceDialog");

    stop();
    SysKeyboardDialog(kbdDefault);
    stops("SysKeyboardDialog");

    start.hours = 9;
    start.minutes = 30;
    end.hours = 10;
    end.minutes = 30;
    stop();
    number("SelectTimeV33", "", SelectTimeV33(&start, &end, false, "Set Time", 8));
    number("start", "", start.hours * 100 + start.minutes);
    stops("SelectTimeV33");

    stop();
    number("SelectDay", "", SelectDay(selectDayByDay, &month, &day, &year, "Set Date"));
    number("day", "", day);
    stops("SelectDay");

    db = DmOpenDatabaseByTypeCreator('DATA', 'memo', dmModeReadWrite);
    stop();
    number("CategoryEdit", "", CategoryEdit(db, &category, 1701, 1));
    number("category", "", category);
    stops("CategoryEdit");
    DmCloseDatabase(db);

    list = FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1702));
    stop();
    number("LstPopupList", "", LstPopupList(list));
    stops("LstPopupList");

    probeEnd();
    return 0;
}
