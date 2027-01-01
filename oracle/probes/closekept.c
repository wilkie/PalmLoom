/*
 * FrmCloseAllForms of three forms open, one over another, where the
 * handlers of some, each in turn, answer true to frmCloseEvent: which
 * forms are still open after, the active form and window, the window
 * events that come, and the screen by hash (picture.h); and FrmGotoForm
 * from a form that answers so.
 */

#include "probe.h"
#include "picture.h"

static UInt16 kept;
static Char seen[100];
static Char *end = seen;

static Boolean handled(EventType *e)
{
    if (e->eType != frmCloseEvent)
        return false;
    *end++ = '[';
    end = probeNumber(end, e->data.frmClose.formID);
    *end++ = ' ';
    end = probeNumber(end, FrmGetActiveFormID());
    *end++ = ']';
    *end = 0;
    return (kept >> (e->data.frmClose.formID - 2000) / 100) & 1;
}

static void open(UInt16 id)
{
    FormType *form = FrmInitForm(id);

    FrmSetActiveForm(form);
    FrmSetEventHandler(form, handled);
    FrmDrawForm(form);
}

static void drain(void)
{
    EventType e;
    UInt16 i;

    for (i = 0; i < 12; i++) {
        EvtGetEvent(&e, 0);
        if (e.eType == nilEvent)
            break;
        end = probeNumber(end, e.eType);
        *end++ = ' ';
        *end = 0;
        if (e.eType == frmCloseEvent)
            FrmDispatchEvent(&e);
    }
}

static void told(const Char *name)
{
    FormType *form;
    Char *p = probeResult;

    for (form = FrmGetFirstForm(); form; form = (FormType *)form->window.nextWindow) {
        /* Those kept for what is behind a form, and the display, are
           among them, and no larger than a window: no ID to read. */
        if (!form->window.windowFlags.dialog)
            continue;
        p = probeNumber(p, FrmGetFormId(form));
        *p++ = ' ';
    }
    *p++ = '|';
    p = probeNumber(p, FrmGetActiveForm() ? FrmGetActiveFormID() : 0);
    *p++ = ' ';
    p = probeNumber(p, WinGetActiveWindow() != 0);
    *p++ = ' ';
    p = probeNumber(p, WinGetDrawWindow() == WinGetDisplayWindow());
    *p++ = ' ';
    StrCopy(p, seen);
    probe("closed", name, probeResult);
    picture(name);
    end = seen;
    *end = 0;
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    static const Char *const names[4] = { "none kept", "the first kept", "the middle kept", "two kept" };
    static const UInt8 which[4] = { 0, 1, 2, 5 };
    UInt16 i;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    for (i = 0; i < 4; i++) {
        open(2000);
        open(2100);
        open(2200);
        drain();
        end = seen;
        *end = 0;
        kept = which[i];
        FrmCloseAllForms();
        told(names[i]);
        drain();
        told("its events");
        /* Those left, closed now. */
        kept = 0;
        FrmCloseAllForms();
        drain();
        told("closed again");
    }
    open(2000);
    drain();
    end = seen;
    *end = 0;
    kept = 1;
    FrmGotoForm(2100);
    drain();
    told("gone from, kept");
    kept = 0;
    FrmCloseAllForms();
    probeEnd();
    return 0;
}
