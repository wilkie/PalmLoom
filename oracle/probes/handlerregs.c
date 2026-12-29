/*
 * What a form's handler finds in the registers as it is called: whether A2
 * and D0 are the form, A3 the event and A0 the handler, by FrmDispatchEvent
 * of an open event, of a nil one and of a control's, by FrmSaveAllForms and
 * by FrmCloseAllForms. The program Form 1.2b reads the form from A2 in its
 * handler, which never sets it.
 */

#include "probe.h"

static UInt32 found[4];
static UInt32 given;
static FormType *form;

/* The handler: keeps what it finds, and calls on. */
Boolean kept(EventType *e) __asm__("kept");

__asm__(
    ".text\n.even\nhandler:\n"
    "movem.l %d0/%a0/%a2/%a3,-(%sp)\n"
    "move.l 20(%sp),-(%sp)\n"
    "bsr kept\n"
    "lea 20(%sp),%sp\n"
    "rts\n");
Boolean handler(EventType *e) __asm__("handler");

Boolean kept(EventType *e)
{
    UInt32 *registers = (UInt32 *)&e + 1;
    Int16 i;

    for (i = 0; i < 4; i++)
        found[i] = registers[i];
    given = (UInt32)e;
    return true;
}

static void tell(const Char *args)
{
    Char *p = probeResult;

    p = StrCopy(p, "d0 ") + 3;
    StrCopy(p, found[0] == (UInt32)form ? "form" : "other");
    p += StrLen(p);
    p = StrCopy(p, " a0 ") + 4;
    StrCopy(p, found[1] == (UInt32)handler ? "handler" : "other");
    p += StrLen(p);
    p = StrCopy(p, " a2 ") + 4;
    StrCopy(p, found[2] == (UInt32)form ? "form" : "other");
    p += StrLen(p);
    p = StrCopy(p, " a3 ") + 4;
    StrCopy(p, found[3] == given ? "event" : "other");
    probe("handler", args, probeResult);
    found[0] = found[1] = found[2] = found[3] = given = 0;
}

static void dispatch(const Char *args, UInt16 type)
{
    EventType e;

    MemSet(&e, sizeof e, 0);
    e.eType = type;
    if (type == frmOpenEvent)
        e.data.frmOpen.formID = 1000;
    else if (type == ctlSelectEvent)
        e.data.ctlSelect.controlID = 1001;
    FrmDispatchEvent(&e);
    tell(args);
}

UInt32 PilotMain(UInt16 cmd, void *pbp, UInt16 flags)
{
    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    form = FrmInitForm(1000);
    FrmSetActiveForm(form);
    FrmSetEventHandler(form, handler);
    dispatch("open", frmOpenEvent);
    FrmDrawForm(form);
    dispatch("nil", nilEvent);
    dispatch("control", ctlSelectEvent);
    FrmSaveAllForms();
    tell("save");
    FrmCloseAllForms();
    tell("close");
    probeEnd();
    return 0;
}
