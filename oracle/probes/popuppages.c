/*
 * The scroll buttons pressed while LstPopupList waits: a key as the button
 * goes down and another as it is let go, the list paged by each. Its first
 * row is tapped after, so that the answer tells where it was paged to; the
 * last, the tap comes while the button is still down.
 */

#include "probe.h"

static FormType *form;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static void pop(const Char *name, const Char *one, const Char *two, const Char *held, const Char *tap)
{
    ListType *list = (ListType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 3822));
    EventType e;
    Int16 quiet = 0, i;

    probeNote(name);
    LstSetSelection(list, 1);
    LstSetTopItem(list, 0);
    EvtFlushPenQueue();
    EvtFlushKeyQueue();
    probe("button", one, held);
    if (two)
        probe("button", two, held);
    probe("pen", tap, "200");
    number("LstPopupList", name, LstPopupList(list));
    for (i = 0; i < 300 && quiet < 30; i++) {
        EvtGetEvent(&e, 5);
        if (e.eType == nilEvent) {
            quiet++;
            continue;
        }
        quiet = 0;
        if (e.eType != keyDownEvent)
            continue;
        probeNumber(probeResult, e.data.keyDown.chr);
        probe("key after", name, probeResult);
    }
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(3820);
    FrmSetActiveForm(form);
    FrmDrawForm(form);

    pop("down", "press down after 500", 0, "200", "tap 60 35 after 2000");
    pop("up", "press up after 500", 0, "200", "tap 60 35 after 2000");
    pop("down twice", "press down after 500", "press down after 1500", "200", "tap 60 35 after 3000");
    pop("down, up", "press down after 500", "press up after 1500", "200", "tap 60 35 after 3000");
    pop("down, still held", "press down after 500", 0, "1500", "tap 60 35 after 1000");

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
