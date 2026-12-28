/*
 * The clipboard as a program finds it: each format's item, its chunk's
 * length, size, locks and bytes, after text is added, added again, added
 * as ink and as a bitmap, and nothing added, by a length of nought and by
 * no pointer; the chunk's bytes changed by the program, and pasted into a
 * field; then what a field's own Copy and Cut leave, got by the program,
 * and Undo of the Cut after something else is added. The form is in
 * clipboardslots.rcp.
 */

#include "probe.h"

static void got(const Char *after, ClipboardFormatType format)
{
    static const Char *const names[] = {"text", "ink", "bitmap"};
    UInt16 length = 0xAAAA;
    MemHandle h = ClipboardGetItem(format, &length);
    Char args[40], *p;

    StrCopy(args, names[format]);
    StrCat(args, " after ");
    StrCat(args, after);
    p = probeNumber(probeResult, h != 0);
    *p++ = ' ';
    p = probeNumber(p, length);
    if (h) {
        *p++ = ' ';
        p = probeNumber(p, MemHandleSize(h));
        *p++ = ' ';
        p = probeNumber(p, MemHandleLockCount(h));
        *p++ = ' ';
        MemMove(p, MemHandleLock(h), length);
        p[length] = 0;
        MemHandleUnlock(h);
    }
    probe("item", args, probeResult);
}

static void text(const Char *after, FieldType *f)
{
    Char *held = FldGetTextPtr(f);

    probe("field", after, held ? held : "");
}

UInt32 PilotMain(UInt16 cmd, MemPtr cmdPBP, UInt16 launchFlags)
{
    FormType *form;
    FieldType *f;
    MemHandle h;
    UInt16 length;

    if (cmd != sysAppLaunchCmdNormalLaunch)
        return 0;
    if (!probeOpen())
        return 0;

    probeNote("a program's");
    ClipboardAddItem(clipboardText, "first", 5);
    got("first", clipboardText);
    ClipboardAddItem(clipboardText, "second one", 10);
    got("second", clipboardText);
    ClipboardAddItem(clipboardInk, "ink", 3);
    ClipboardAddItem(clipboardBitmap, "bits", 4);
    got("ink and bitmap", clipboardText);
    got("ink and bitmap", clipboardInk);
    got("ink and bitmap", clipboardBitmap);
    ClipboardAddItem(clipboardInk, "none", 0);
    got("ink of no length", clipboardInk);
    ClipboardAddItem(clipboardBitmap, 0, 4);
    got("bitmap of no pointer", clipboardBitmap);
    got("both emptied", clipboardText);

    form = FrmInitForm(1600);
    FrmSetActiveForm(form);
    FrmDrawForm(form);
    f = (FieldType *)FrmGetObjectPtr(form, FrmGetObjectIndex(form, 1601));

    probeNote("a field's");
    h = ClipboardGetItem(clipboardText, &length);
    StrNCopy(MemHandleLock(h), "SEC", 3);
    MemHandleUnlock(h);
    FldPaste(f);
    text("pasted", f);
    FldSetSelection(f, 3, 6);
    FldCopy(f);
    got("Copy", clipboardText);
    FldSetSelection(f, 0, 7);
    FldCut(f);
    text("cut", f);
    got("Cut", clipboardText);
    ClipboardAddItem(clipboardText, "new", 3);
    FldUndo(f);
    text("undone", f);
    ClipboardAddItem(clipboardText, "x", 0);
    got("emptied", clipboardText);
    FldPaste(f);
    text("pasted nothing", f);

    FrmDeleteForm(form);
    probeEnd();
    return 0;
}
