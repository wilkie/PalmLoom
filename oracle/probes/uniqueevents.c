/*
 * Events that take another's place in the queue, and the calls that queue
 * them: EvtAddUniqueEventToQueue with an id, in place and not, among
 * others of its type; FldSendChangeNotification of two fields, and a field
 * changed twice with another event between; CtlHitControl of a button and
 * a checkbox; then a form's user-modified state, as it is, after its field
 * and its checkbox change, with its bit set, and as FrmSetNotUserModified
 * leaves it; and a field's allocated size as it is set. The form is in
 * uniqueevents.rcp.
 */

#include "probe.h"

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

static FieldType *fields[2];
static ControlType *controls[2];

/* What a pointer in an event is of: a field, 1 or 2, a control, 3 or 4. */
static Int32 which(const void *p)
{
    if (p == fields[0])
        return 1;
    if (p == fields[1])
        return 2;
    if (p == controls[0])
        return 3;
    if (p == controls[1])
        return 4;
    return 0;
}

/* Takes events until a nil one, those the program waits for recorded. */
static void drain(const Char *name)
{
    EventType e;
    Char args[48];
    Char *p;
    Int16 i, n = 0;

    for (i = 0; i < 12; i++) {
        MemSet(&e, sizeof e, 0);
        EvtGetEvent(&e, 0);
        if (e.eType == nilEvent)
            break;
        if (!name)
            continue;
        StrCopy(args, name);
        p = args + StrLen(args);
        *p++ = ' ';
        probeNumber(p, n++);
        p = probeNumber(probeResult, (Int32)e.eType);
        *p++ = ' ';
        p = probeNumber(p, e.penDown);
        *p++ = ' ';
        p = probeNumber(p, e.screenX);
        *p++ = ' ';
        p = probeNumber(p, e.screenY);
        *p++ = ' ';
        p = probeNumber(p, e.data.fldChanged.fieldID);
        *p++ = ' ';
        p = probeNumber(p, which(e.data.fldChanged.pField));
        *p++ = ' ';
        probeNumber(p, e.eType == ctlSelectEvent ? e.data.ctlSelect.on : 0);
        probe("event", args, probeResult);
    }
}

static void add(Int16 kind, UInt16 data, UInt32 id, Int16 how)
{
    EventType e;

    MemSet(&e, sizeof e, 0);
    e.eType = (eventsEnum)(firstUserEvent + kind);
    e.data.fldChanged.fieldID = data;
    if (how < 0)
        EvtAddEventToQueue(&e);
    else
        EvtAddUniqueEventToQueue(&e, id, how);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    form = FrmInitForm(1700);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    fields[0] = (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1701));
    fields[1] = (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1702));
    controls[0] = (ControlType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1703));
    controls[1] = (ControlType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1704));
    number("modified", "drawn", FrmGetUserModifiedState(form));
    drain(0);

    probeNote("ids");
    add(1, 1, 7, false);
    add(1, 2, 8, false);
    add(1, 3, 0, -1);
    add(2, 4, 7, false);
    add(1, 5, 7, false);
    drain("moved");
    add(1, 1, 7, false);
    add(1, 2, 8, false);
    add(1, 3, 0, -1);
    add(1, 4, 8, true);
    add(1, 5, 9, true);
    drain("in place");
    add(1, 1, 7, false);
    add(1, 2, 8, false);
    add(1, 3, 0, false);
    add(1, 4, 8, true);
    drain("any id");
    add(1, 1, 0, -1);
    add(1, 2, 7, false);
    add(1, 3, 0, true);
    drain("the first");

    probeNote("fields");
    FldSendChangeNotification(fields[0]);
    FldSendChangeNotification(fields[1]);
    add(1, 9, 0, -1);
    FldSendChangeNotification(fields[0]);
    drain("sent");
    FldInsert(fields[0], "a", 1);
    add(1, 9, 0, -1);
    FldInsert(fields[1], "b", 1);
    FldInsert(fields[0], "c", 1);
    drain("inserted");
    number("modified", "inserted", FrmGetUserModifiedState(form));

    probeNote("controls");
    CtlHitControl(controls[0]);
    CtlHitControl(controls[1]);
    drain("hit");
    number("value", "checkbox hit", CtlGetValue(controls[1]));
    CtlSetValue(controls[1], 1);
    CtlHitControl(controls[1]);
    drain("hit on");
    number("modified", "checked", FrmGetUserModifiedState(form));

    probeNote("modified");
    ((UInt8 *)form)[42] |= 0x10;
    number("modified", "set", FrmGetUserModifiedState(form));
    FrmSetNotUserModified(form);
    number("modified", "not", FrmGetUserModifiedState(form));
    number("attributes", "not", ((UInt8 *)form)[42]);

    probeNote("size");
    number("size", "inserted", FldGetTextAllocatedSize(fields[0]));
    FldSetTextAllocatedSize(fields[0], 40);
    number("size", "set", FldGetTextAllocatedSize(fields[0]));

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
