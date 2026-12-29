/*
 * A form's objects drawn, erased and changed while drawing is set to
 * another window than the form's, one off the screen: a button, a check
 * box, a trigger, a list, a field and a label, by the Control, List,
 * Field and Form Managers' calls. After each, the display pictured
 * (picture.h), and the other window copied over it and pictured; the
 * form then drawn afresh. Before them, with no form active yet, the
 * button and the list drawn, on the display.
 */

#include "probe.h"
#include "picture.h"

static FormType *form;
static WinHandle other;

static void *object(UInt16 id)
{
    return FrmGetObjectPtr(form, FrmGetObjectIndex(form, id));
}

static UInt16 at(UInt16 id)
{
    return FrmGetObjectIndex(form, id);
}

/* The form as it is drawn, and drawing set to the other window, empty. */
static void begin(void)
{
    WinSetDrawWindow(FrmGetWindowHandle(form));
    FrmDrawForm(form);
    WinSetDrawWindow(other);
    WinEraseWindow();
}

static void end(const Char *name)
{
    RectangleType r;
    Char args[40];
    WinHandle drawing = WinGetDrawWindow();

    probe("draws in", name, drawing == other ? "the other" : "not the other");
    picture(name);
    StrCopy(args, name);
    StrCat(args, ", other");
    RctSetRectangle(&r, 0, 0, 160, 160);
    WinCopyRectangle(other, WinGetDisplayWindow(), &r, 0, 0, winPaint);
    picture(args);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    ControlType *button, *check, *trigger;
    ListType *list;
    FieldType *field;
    UInt16 error;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    form = FrmInitForm(3100);
    other = WinCreateOffscreenWindow(160, 160, screenFormat, &error);
    button = object(3101);
    check = object(3102);
    trigger = object(3103);
    list = object(3104);
    field = object(3105);

    probeNote("no form");
    CtlDrawControl(button);
    picture("button, no form");
    LstDrawList(list);
    picture("list, no form");
    CtlEraseControl(button);
    picture("button erased, no form");
    CtlSetLabel(button, "Again");
    CtlShowControl(button);
    picture("button shown, no form");
    CtlSetLabel(button, "Press");
    WinEraseWindow();

    FrmSetActiveForm(form);
    FldInsert(field, "Field", 5);
    InsPtEnable(false);

    probeNote("controls");
    begin();
    CtlDrawControl(button);
    end("CtlDrawControl");
    begin();
    CtlEraseControl(button);
    end("CtlEraseControl");
    begin();
    CtlHideControl(button);
    end("CtlHideControl");
    begin();
    CtlShowControl(button);
    end("CtlShowControl");
    begin();
    CtlSetLabel(button, "Other");
    end("CtlSetLabel button");
    begin();
    CtlSetLabel(trigger, "Picked");
    end("CtlSetLabel trigger");
    begin();
    CtlSetValue(check, 0);
    end("CtlSetValue");
    begin();
    CtlSetEnabled(button, false);
    end("CtlSetEnabled");
    CtlSetEnabled(button, true);

    probeNote("list");
    begin();
    LstDrawList(list);
    end("LstDrawList");
    begin();
    LstEraseList(list);
    end("LstEraseList");
    begin();
    LstSetSelection(list, 2);
    end("LstSetSelection");
    begin();
    LstScrollList(list, winDown, 1);
    end("LstScrollList");
    begin();
    LstMakeItemVisible(list, 4);
    end("LstMakeItemVisible");

    probeNote("field");
    begin();
    FldDrawField(field);
    end("FldDrawField");
    begin();
    FldEraseField(field);
    end("FldEraseField");
    begin();
    FldInsert(field, "s", 1);
    InsPtEnable(false);
    end("FldInsert");
    begin();
    FldSetSelection(field, 0, 3);
    end("FldSetSelection");

    probeNote("form");
    begin();
    FrmHideObject(form, at(3106));
    end("FrmHideObject");
    begin();
    FrmShowObject(form, at(3106));
    end("FrmShowObject");
    begin();
    FrmShowObject(form, at(3107));
    end("FrmShowObject button");
    begin();
    FrmHideObject(form, at(3104));
    end("FrmHideObject list");
    begin();
    FrmCopyLabel(form, 3106, "Tag");
    end("FrmCopyLabel");
    begin();
    FrmCopyTitle(form, "Title");
    end("FrmCopyTitle");
    begin();
    FrmSetControlValue(form, at(3102), 1);
    end("FrmSetControlValue");

    WinDeleteWindow(other, false);
    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
