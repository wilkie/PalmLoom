/*
 * FldMakeFullyVisible: of fields of dynamic size and not, of one line, and
 * as tall as ten lines and eleven, with text of more lines than they show
 * and of fewer, ended by a linefeed, and scrolled; what it answers, and the
 * fldHeightChangedEvent it queues. Then one tapped. The form is in
 * fieldvisible.rcp.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static FieldType *field(UInt16 id)
{
    FormType *form = FrmGetActiveForm();

    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

/* Events until all is quiet, given to the form where asked; those of a
 * field's height, of the pen up and of the pen in a field recorded. */
static void events(const Char *name, Boolean given)
{
    EventType e;
    Int16 quiet = 0, i, x, y;
    Boolean down;
    Char *p;

    for (i = 0; i < 400 && quiet < 10; i++) {
        EvtGetEvent(&e, 2);
        EvtGetPen(&x, &y, &down);
        if (e.eType == nilEvent) {
            if (!down)
                quiet++;
            continue;
        }
        quiet = 0;
        if (e.eType == fldHeightChangedEvent) {
            p = probeNumber(probeResult, e.data.fldHeightChanged.fieldID);
            *p++ = ' ';
            p = probeNumber(p, e.data.fldHeightChanged.newHeight);
            *p++ = ' ';
            probeNumber(p, e.data.fldHeightChanged.currentPos);
            probe("height", name, probeResult);
        } else if (e.eType == penUpEvent || e.eType == fldEnterEvent)
            number("event", name, e.eType);
        if (given)
            FrmHandleEvent(FrmGetActiveForm(), &e);
    }
}

static void visible(const Char *name, UInt16 id, const Char *text, UInt16 at, UInt16 scroll)
{
    FieldType *f = field(id);

    probeNote(name);
    FldDelete(f, 0, FldGetTextLength(f));
    if (*text)
        FldInsert(f, text, StrLen(text));
    FldSetScrollPosition(f, scroll);
    FldSetInsPtPosition(f, at);
    EvtFlushKeyQueue();
    events("before", false);
    number("scroll", name, FldGetScrollPosition(f));
    number("FldMakeFullyVisible", name, FldMakeFullyVisible(f));
    events(name, false);
}

#define LONG "one two three four five six seven eight nine ten"
#define LINES "1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11\n12\n13"

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(2300);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    visible("empty", 2301, "", 0, 0);
    visible("fits", 2301, "one", 1, 0);
    visible("linefeed", 2301, "one\n", 1, 0);
    visible("long", 2301, LONG, 5, 0);
    visible("not dynamic", 2302, LONG, 5, 0);
    visible("one line", 2303, "one two", 5, 0);
    visible("three shown", 2304, LONG, 0, 0);
    visible("at its end", 2304, LINES, 30, 26);
    visible("ten lines", 2305, LINES, 3, 0);
    visible("eleven lines", 2306, LINES, 3, 0);

    visible("to tap", 2301, LONG, 0, 0);
    probeNote("tapped");
    probe("pen", "tap 20 21 after 100", "100");
    events("tapped", true);
    number("insertion", "tapped", FldGetInsPtPosition(field(2301)));
    FrmSetFocus(form, noFocus);
    FrmEraseForm(form);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
