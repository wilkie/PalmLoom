/*
 * Forms made at run time: FrmNewForm, with a title and without, modal and
 * not; FrmNewLabel, FrmNewBitmap, FrmNewGadget, FldNewField, CtlNewControl
 * of each style, its size given or left to be found, and LstNewList, with a
 * popup trigger and without: what each answers, and the form's bytes
 * after, its own addresses as offsets into it; the form drawn; objects
 * removed, the last, the first and one between, and it drawn again.
 */

#include "alerts.h"
#include "picture.h"
#include <Form.h>

static FormType *form;

static void number(const Char *function, const Char *args, Int32 value)
{
    probeNumber(probeResult, value);
    probe(function, args, probeResult);
}

/* The form's bytes past its window's, an address in it as '@' and its
 * offset, eight words a record. */
static void dump(const Char *when)
{
    UInt32 size = MemPtrSize(form), at = 8, held;
    UInt8 *bytes = (UInt8 *)form;
    Char args[40], *p;
    UInt16 n;

    number("size", when, size);
    while (at + 1 < size) {
        StrCopy(args, when);
        StrCat(args, " ");
        probeNumber(args + StrLen(args), at);
        p = probeResult;
        for (n = 0; n < 8 && at + 1 < size; n++) {
            /* The window's bitmap, clip and next, and the bits behind it. */
            if (at == 18 || at == 26 || at == 32 || at == 36 || at == 46) {
                at += at == 18 ? 8 : 4;
                continue;
            }
            held = at + 3 < size ? *(UInt32 *)(bytes + at) - (UInt32)form : 0xFFFFFFFF;
            if (held < size && *(UInt32 *)(bytes + at) != 0) {
                *p++ = '@';
                p = probeNumber(p, held);
                at += 4;
            } else {
                p = probeHex(p, bytes + at, 2);
                at += 2;
            }
            *p++ = ' ';
        }
        *p = 0;
        probe("bytes", args, probeResult);
    }
}

static UInt32 within(const void *object)
{
    return object ? (UInt32)object - (UInt32)form : 0xFFFFFFFF;
}

static void controls(void)
{
    static const Char *const texts[] = {"Now", "P", "Check", "Pop", "Select it", "Rep"};
    UInt16 style;
    Char args[16];

    for (style = 0; style < 6; style++) {
        probeNumber(args, style);
        number("CtlNewControl", args,
               within(CtlNewControl((void **)&form, 2000 + style, style, texts[style],
                                    5, 20 + style * 16, 0, 0, style == 4 ? boldFont : stdFont,
                                    style == 1 ? 3 : 0, style != 3)));
    }
    number("CtlNewControl", "sized",
           within(CtlNewControl((void **)&form, 2010, buttonCtl, "A button of its own sizes", 70, 20,
                                80, 14, stdFont, 0, true)));
    number("CtlNewControl", "no text",
           within(CtlNewControl((void **)&form, 2011, checkboxCtl, 0, 70, 40, 0, 0, stdFont, 0, false)));
    number("CtlNewControl", "no text, a width",
           within(CtlNewControl((void **)&form, 2012, checkboxCtl, 0, 120, 40, 20, 0, stdFont, 0, true)));
    number("CtlNewControl", "a button of no text",
           within(CtlNewControl((void **)&form, 2013, buttonCtl, 0, 70, 142, 20, 0, stdFont, 0, true)));
}

static void objects(void)
{
    number("FrmNewLabel", "", within(FrmNewLabel(&form, 1001, "A label", 70, 60, boldFont)));
    number("FrmNewBitmap", "", within(FrmNewBitmap(&form, 1002, 10004, 140, 60)));
    number("FrmNewGadget", "", within(FrmNewGadget(&form, 1003, 100, 70, 10, 12)));
    number("FldNewField", "",
           within(FldNewField((void **)&form, 1004, 70, 75, 80, 12, stdFont, 70000, true, true, true,
                              false, leftAlign, true, false, true)));
    number("FldNewField", "of lines",
           within(FldNewField((void **)&form, 1005, 70, 90, 80, 24, largeFont, 50, false, false, false,
                              true, rightAlign, false, true, false)));
    number("LstNewList", "", LstNewList((void **)&form, 1006, 70, 120, 50, 99, stdFont, 2, 0));
    number("LstNewList", "of a trigger",
           LstNewList((void **)&form, 1007, 100, 100, 50, 0, boldFont, 3, 2003));
    dump("objects");
}

/* A form that a chunk after it keeps from growing where it is, the active
 * one and drawn, its field with text and the focus. */
static void moved(void)
{
    FormType *was;
    FieldType *field;
    MemHandle after;

    form = FrmNewForm(1200, "Moves", 0, 0, 160, 160, false, 0, 0, 0);
    FldNewField((void **)&form, 1201, 10, 20, 100, 12, stdFont, 20, true, true, true, false,
                leftAlign, false, false, false);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    field = FrmGetObjectPtr(form, 1);
    FldInsert(field, "Typed", 5);
    was = form;
    after = MemHandleNew(40);
    FrmNewLabel(&form, 1202, "After", 10, 50, stdFont);
    number("moved", "", form != was);
    number("moved", "active", FrmGetActiveForm() == form);
    number("moved", "draw window", WinGetDrawWindow() == FrmGetWindowHandle(form));
    number("moved", "by its id", FrmGetFormPtr(1200) == form);
    field = FrmGetObjectPtr(form, 1);
    number("moved", "insertion point", FldGetInsPtPosition(field));
    probe("moved", "text", FldGetTextPtr(field));
    FrmDrawForm(form);
    picture("moved");
    FrmEraseForm(form);
    FrmDeleteForm(form);
    MemHandleFree(after);
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *other;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;
    pictureOpen();
    alertsOpen();
    other = FrmNewForm(1100, 0, 10, 40, 100, 50, true, 7, 8, 9);
    form = other;
    dump("modal");
    number("FrmGetTitle", "none", (Int32)FrmGetTitle(other));
    FrmDrawForm(other);
    picture("modal");
    FrmEraseForm(other);
    FrmDeleteForm(other);

    form = FrmNewForm(1000, "Model", 0, 0, 160, 160, false, 0, 0, 0);
    number("FrmGetFormId", "", FrmGetFormId(form));
    number("FrmGetFormPtr", "", FrmGetFormPtr(1000) == form);
    dump("form");
    controls();
    objects();
    number("FrmGetFormPtr", "after", FrmGetFormPtr(1000) == form);
    ALERTS("FrmGetObjectIndex", "none of the id", FrmGetObjectIndex(form, 4444));
    FrmSetActiveForm(form);
    ALERTS("FrmDrawForm", "", (FrmDrawForm(form), 0));
    picture("drawn");
    number("FrmGetNumberOfObjects", "", FrmGetNumberOfObjects(form));

    number("FrmRemoveObject", "the last", FrmRemoveObject(&form, FrmGetNumberOfObjects(form) - 1));
    ALERTS("FrmGetObjectIndex", "a bitmap by its own id", FrmGetObjectIndex(form, 1002));
    number("FrmRemoveObject", "the bitmap", FrmRemoveObject(&form, FrmGetObjectIndex(form, 10004)));
    number("FrmRemoveObject", "the first", FrmRemoveObject(&form, 0));
    dump("removed");
    number("active", "", FrmGetActiveForm() == form);
    FrmDrawForm(form);
    picture("removed");
    FrmEraseForm(form);
    FrmDeleteForm(form);
    moved();
    alertsClose();
    probeEnd();
    return 0;
}
